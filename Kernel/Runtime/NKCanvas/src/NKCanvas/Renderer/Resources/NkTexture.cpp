// =============================================================================
// NkTexture.cpp — GPU texture lifecycle (backend dispatch)
// The renderer backend sets the GPU ID / handle after creation.
// NkTexture only manages the CPU-side metadata; the actual GPU object
// is owned by the backend that created it.
// =============================================================================
#include "NkTexture.h"
#include "NkTextureBackend.h"
#include "NKCanvas/Renderer/Core/NkIRenderer2D.h"
#include "NKLogger/NkLog.h"
#include <cstring>

namespace nkentseu {
	namespace renderer {

		// Active backend dispatch table. Initialement vide (callbacks null) :
		// les operations sur NkTexture sont des no-ops tant qu'aucun renderer
		// n'a appele NkTextureSetBackend() a la fin de son Initialize().
		static NkTextureBackend gTextureBackend{};
		// (28/11/2026, nkora-plantage-07) les textures vivantes du dorsal courant (NkTexture::VivantesGPU)
		static int32 gVivantesGPU = 0;

		void NkTextureSetBackend(const NkTextureBackend &backend) {
			gTextureBackend = backend;
			gVivantesGPU = 0; // un dorsal neuf a un registre vide ; un dorsal qui part emporte le sien
		}

		int32 NkTexture::VivantesGPU() {
			return gVivantesGPU;
		}

		// White texture singleton
		NkTexture *NkTexture::sWhiteTexture = nullptr;

		// =============================================================================
		NkTexture::NkTexture(NkTexture &&other) noexcept
			: mWidth(other.mWidth), mHeight(other.mHeight), mHandle(other.mHandle), mGPUId(other.mGPUId),
			  mFilter(other.mFilter), mWrap(other.mWrap), mRenderer(other.mRenderer),
			  mCPUPixels(static_cast<NkVector<uint8> &&>(other.mCPUPixels)) // transfere les pixels CPU
		{
			other.mHandle = nullptr;
			other.mGPUId = 0;
			other.mRenderer = nullptr;
		}

		NkTexture &NkTexture::operator=(NkTexture &&other) noexcept {
			if (this != &other) {
				Destroy();
				mWidth = other.mWidth;
				mHeight = other.mHeight;
				mHandle = other.mHandle;
				mGPUId = other.mGPUId;
				mFilter = other.mFilter;
				mWrap = other.mWrap;
				mRenderer = other.mRenderer;
				mCPUPixels = static_cast<NkVector<uint8> &&>(other.mCPUPixels); // transfere les pixels CPU
				other.mHandle = nullptr;
				other.mGPUId = 0;
				other.mRenderer = nullptr;
			}
			return *this;
		}

		// =============================================================================
		void NkTexture::Destroy() {
			mCPUPixels.Clear();
			if (mGPUId && gTextureBackend.Destroy) {
				gTextureBackend.Destroy(mGPUId);
				mGPUId = 0;
				gVivantesGPU = gVivantesGPU > 0 ? gVivantesGPU - 1 : 0;
			}
			mHandle = nullptr;
			mWidth = 0;
			mHeight = 0;
			mRenderer = nullptr;
		}

		// =============================================================================
		bool NkTexture::Create(NkIRenderer2D &renderer, uint32 width, uint32 height, const NkColor2D &fillColor) {
			if (width == 0 || height == 0)
				return false;
			NkImage img;
			// NkImage::Create(w, h, NkColor color, int32 channels=4) : la COULEUR
			// d'abord, les canaux ensuite. (Avant : args inverses -> channels=0
			// pour un fill transparent -> Create echouait -> texture jamais creee.)
			if (!img.Create(width, height, fillColor, 4))
				return false;
			return LoadFromImage(renderer, img);
		}

		// =============================================================================
		bool NkTexture::LoadFromFile(NkIRenderer2D &renderer, const char *path) {
			NkImage img;
			if (!img.Load(path))
				return false;
			return LoadFromImage(renderer, img);
		}

		// =============================================================================
		bool NkTexture::LoadFromImage(NkIRenderer2D &renderer, const NkImage &image, const NkRect2i &area) {
			if (!image.IsValid())
				return false;
			mRenderer = &renderer;

			// If area is given, extract sub-region (recurse sur l'image recadree).
			if (area.width > 0 && area.height > 0) {
				NkImage sub;
				sub.Create((uint32)area.width, (uint32)area.height);
				sub.Copy(image, 0, 0, area, false);
				return LoadFromImage(renderer, sub);
			}

			// La copie CPU ci-dessous et le backend GPU supposent du RGBA8
			// COMPACT (w*h*4, sans padding de ligne). Or NkImage livre ce que le
			// codec a decode : un JPEG sort en RGB 3 canaux (le memcpy w*h*4
			// lisait alors w*h octets AU-DELA du tampon — crash au premier
			// glisser-deposer d'une photo, vecu dans NkRef le 2026-08-11), un
			// PNG gris sort en 1 canal, et mStride est aligne a 4 (padding
			// possible). On normalise TOUT ce qui n'est pas deja conforme.
			{
				const bool compactRgba8 = !image.IsHDR() && image.Channels() == 4 &&
										  image.Stride() == image.Width() * 4;
				if (!compactRgba8) {
					if (image.IsHDR()) {
						// HDR -> tone-mapping standard, puis on repasse ici en LDR.
						// NkImage est desormais move-only et ConvertToTexture rend une VALEUR
						// (plus de pointeur ni de Free() : le destructeur libere les pixels).
						NkImage ldr = NkImage::ConvertToTexture(image, 1.0f);
						if (!ldr.IsValid())
							return false;
						return LoadFromImage(renderer, ldr);
					}
					NkImage rgba;
					if (!rgba.Create((uint32)image.Width(), (uint32)image.Height(),
									 math::NkColor(0, 0, 0, 255), 4))
						return false;
					// GetPixel complete les canaux manquants (gris -> RGB, alpha 255).
					for (int32 y = 0; y < image.Height(); ++y)
						for (int32 x = 0; x < image.Width(); ++x)
							rgba.SetPixel(x, y, image.GetPixel(x, y));
					return LoadFromImage(renderer, rgba);
				}
			}

			Destroy(); // libere l'ancien etat AVANT de (re)remplir mCPUPixels

			// Copie CPU des pixels — DOIT etre APRES Destroy() : Destroy() appelle
			// mCPUPixels.Clear(), donc faire la copie avant l'effacait aussitot
			// (=> GetCPUPixels()==null). Le rasterizer Software echantillonne
			// directement mCPUPixels ; sans cette copie -> textures/texte
			// INVISIBLES en Software. Fix bug 2026-06-05.
			{
				const uint32 w = image.Width();
				const uint32 h = image.Height();
				const uint8 *src = image.Pixels();
				if (src && w > 0 && h > 0) {
					const usize byteCount = (usize)w * h * 4;
					mCPUPixels.Resize(byteCount, 0);
					memcpy(mCPUPixels.Data(), src, byteCount);
				}
			}

			mWidth = image.Width();
			mHeight = image.Height();

			if (!gTextureBackend.Create) {
				// No backend registered yet — store as placeholder
				logger.Warnf("[NkTexture] No backend registered, texture will be invalid for rendering");
				return false;
			}
			mGPUId = gTextureBackend.Create(mWidth, mHeight, image.Pixels());
			if (!mGPUId) {
				logger.Errorf("[NkTexture] Backend Create returned 0");
				return false;
			}
			++gVivantesGPU;
			return true;
		}

		// =============================================================================
		bool NkTexture::LoadFromMemory(NkIRenderer2D &renderer, const void *data, usize sizeBytes) {
			NkImage img;
			if (!img.LoadFromMemory(data, sizeBytes))
				return false;
			return LoadFromImage(renderer, img);
		}

		// =============================================================================
		bool NkTexture::Update(const uint8 *pixels, uint32 width, uint32 height, uint32 destX, uint32 destY) {
			if (!IsValid() || !pixels || !gTextureBackend.Update)
				return false;
			// (28/11/2026, nkora-plantage-07) JAMAIS HORS DE LA TEXTURE : la boite d'UpdateSubresource (DirectX 11)
			// sortait de la texture quand on y ecrivait une image plus grande (NkGuiCanvasBackend::UploadImageRGBA,
			// corrige) : comportement indefini, et chez Rodolf « Device lost ». Refuse, et dit pourquoi.
			if (static_cast<uint64>(destX) + width > mWidth || static_cast<uint64>(destY) + height > mHeight) {
				logger.Errorf("[NkTexture] Update hors de la texture refuse : %ux%u en (%u, %u) dans %ux%u", width, height, destX,
							  destY, mWidth, mHeight);
				return false;
			}

			if (!mCPUPixels.Empty() && destX == 0 && destY == 0 && width == mWidth && height == mHeight) {
				memcpy(mCPUPixels.Data(), pixels, (usize)width * height * 4);
			}

			gTextureBackend.Update(mGPUId, destX, destY, width, height, pixels);
			return true;
		}

		bool NkTexture::Update(const NkImage &image, uint32 destX, uint32 destY) {
			if (!image.IsValid())
				return false;
			return Update(image.Pixels(), image.Width(), image.Height(), destX, destY);
		}

		// =============================================================================
		NkImage NkTexture::CopyToImage() const {
			// GPU readback — not implemented in the base layer.
			// Backends can override this if they need it.
			logger.Warnf("[NkTexture] CopyToImage not implemented for this backend");
			return {};
		}

		// =============================================================================
		void NkTexture::SetFilter(NkTextureFilter filter) {
			mFilter = filter;
			if (mGPUId && gTextureBackend.SetFilter)
				gTextureBackend.SetFilter(mGPUId, filter);
		}

		void NkTexture::SetWrap(NkTextureWrap wrap) {
			mWrap = wrap;
			if (mGPUId && gTextureBackend.SetWrap)
				gTextureBackend.SetWrap(mGPUId, wrap);
		}

		void NkTexture::GenerateMipmap() {
			// Backend-specific — no-op in the base layer
		}

		// =============================================================================
		NkRect2f NkTexture::GetTexCoords(const NkRect2i &rect) const {
			if (mWidth == 0 || mHeight == 0)
				return {0, 0, 1, 1};

			if (rect.width == 0 && rect.height == 0)
				return {0, 0, 1, 1};

			return {
				(float32)rect.left / (float32)mWidth,
				(float32)rect.top / (float32)mHeight,
				(float32)rect.width / (float32)mWidth,
				(float32)rect.height / (float32)mHeight,
			};
		}

		// =============================================================================
		NkTexture *NkTexture::GetWhiteTexture(NkIRenderer2D &renderer) {
			// The white texture is owned by the backend (NkOpenGLRenderer2D etc.)
			// and accessed via a static singleton per renderer.
			// For now return nullptr — the batch renderer substitutes mWhiteTexId directly.
			(void)renderer;
			return nullptr;
		}

		// =============================================================================
		// Backend registration helper (called from NkOpenGLRenderer2D::Initialize etc.)
		void NkTexture_RegisterOpenGLBackend(); // defined in NkOpenGLRenderer2D.cpp
		void NkTexture_RegisterDX11Backend();	// defined in NkDX11Renderer2D.cpp
		void NkTexture_RegisterDX12Backend();	// defined in NkDX12Renderer2D.cpp
		void NkTexture_RegisterVulkanBackend(); // defined in NkVulkanRenderer2D.cpp

	} // namespace renderer
} // namespace nkentseu