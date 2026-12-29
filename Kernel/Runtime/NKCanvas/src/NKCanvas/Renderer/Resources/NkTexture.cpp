// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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
		// (28/11/2026) les textures vivantes du dorsal courant (NkTexture::LiveOnGPU)
		static int32 gAliveGPU = 0;

		void NkTextureSetBackend(const NkTextureBackend &backend) {
			gTextureBackend = backend;
			gAliveGPU = 0; // un dorsal neuf a un registre vide ; un dorsal qui part emporte le sien
		}

		int32 NkTexture::LiveOnGPU() {
			return gAliveGPU;
		}

		// White texture singleton
		NkTexture *NkTexture::sWhiteTexture = nullptr;

		// =============================================================================
		NkTexture::NkTexture(NkTexture &&other) noexcept
			: mWidth(other.mWidth), mHeight(other.mHeight), mHandle(other.mHandle), mGPUId(other.mGPUId),
			  mFilter(other.mFilter), mWrap(other.mWrap), mRenderer(other.mRenderer),
			  mCPUPixels(static_cast<NkVector<uint8> &&>(other.mCPUPixels)), // transfere les pixels CPU
			  mWantMips(other.mWantMips), mMipLevels(other.mMipLevels), mMips(static_cast<NkMipChain &&>(other.mMips)) {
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
				mWantMips = other.mWantMips;
				mMipLevels = other.mMipLevels;
				mMips = static_cast<NkMipChain &&>(other.mMips);
				other.mHandle = nullptr;
				other.mGPUId = 0;
				other.mRenderer = nullptr;
			}
			return *this;
		}

		// =============================================================================
		void NkTexture::Destroy() {
			mCPUPixels.Clear();
			mMips.pixels.Clear();
			mMips.levels = 1;
			mMipLevels = 1; // le reglage mWantMips survit : il se relit au prochain chargement
			if (mGPUId && gTextureBackend.Destroy) {
				gTextureBackend.Destroy(mGPUId);
				mGPUId = 0;
				gAliveGPU = gAliveGPU > 0 ? gAliveGPU - 1 : 0;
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
				const bool compactRgba8 =
					!image.IsHDR() && image.Channels() == 4 && image.Stride() == image.Width() * 4;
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
					if (!rgba.Create((uint32)image.Width(), (uint32)image.Height(), math::NkColor(0, 0, 0, 255), 4))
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
			mGPUId = CreateOnBackend(image.Pixels());
			if (!mGPUId) {
				logger.Errorf("[NkTexture] Backend Create returned 0");
				return false;
			}
			++gAliveGPU;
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
			// (28/11/2026) JAMAIS HORS DE LA TEXTURE : la boite d'UpdateSubresource (DirectX 11)
			// sortait de la texture quand on y ecrivait une image plus grande (NkGuiCanvasBackend::UploadImageRGBA,
			// corrige) : comportement indefini, et chez Rodolf « Device lost ». Refuse, et dit pourquoi.
			if (static_cast<uint64>(destX) + width > mWidth || static_cast<uint64>(destY) + height > mHeight) {
				logger.Errorf("[NkTexture] Update hors de la texture refuse : %ux%u en (%u, %u) dans %ux%u", width,
							  height, destX, destY, mWidth, mHeight);
				return false;
			}

			// Une texture a niveaux : la mise a jour de la texture ENTIERE refait tous les niveaux (et recree
			// la texture du dorsal : le GPUId change) ; une mise a jour PARTIELLE est refusee, jamais de niveaux
			// perimes.
			if (mMipLevels > 1) {
				if (!(destX == 0 && destY == 0 && width == mWidth && height == mHeight)) {
					logger.Errorf(
						"[NkTexture] Update partielle refusee : la texture a des niveaux reduits (%ux%u en (%u, %u) "
						"dans %ux%u) ; mettre a jour la texture entiere ou eteindre SetMipmaps",
						width, height, destX, destY, mWidth, mHeight);
					return false;
				}
				if (!mCPUPixels.Empty())
					memcpy(mCPUPixels.Data(), pixels, (usize)width * height * 4);
				const uint32 oldId = mGPUId;
				const uint32 oldLevels = mMipLevels;
				const uint32 newId = CreateOnBackend(pixels);
				if (!newId) {
					mMipLevels = oldLevels;
					return false;
				}
				if (gTextureBackend.Destroy)
					gTextureBackend.Destroy(oldId);
				mGPUId = newId;
				if (mFilter != NkTextureFilter::NK_TextureFilter_Linear && gTextureBackend.SetFilter)
					gTextureBackend.SetFilter(mGPUId, mFilter);
				if (mWrap != NkTextureWrap::NK_TextureWrap_Clamp && gTextureBackend.SetWrap)
					gTextureBackend.SetWrap(mGPUId, mWrap);
				return true;
			}

			if (!mCPUPixels.Empty() && destX == 0 && destY == 0 && width == mWidth && height == mHeight) {
				memcpy(mCPUPixels.Data(), pixels, (usize)width * height * 4);
			}

			// UNE BANDE : la copie CPU suit aussi (le dorsal logiciel et RecreateGPU la relisent) ; avant,
			// seule la mise a jour de la texture entiere la gardait a jour.
			if (!mCPUPixels.Empty() && !(destX == 0 && destY == 0 && width == mWidth && height == mHeight)) {
				for (uint32 y = 0; y < height; ++y)
					memcpy(mCPUPixels.Data() + ((usize)(destY + y) * mWidth + destX) * 4u,
						   pixels + (usize)y * width * 4u, (usize)width * 4u);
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
			// Etait un no-op. Allume le reglage et, si la texture existe deja, la recree avec ses niveaux
			// a partir de ses pixels CPU (le GPUId change). Rien a faire si elle en a deja.
			mWantMips = true;
			if (!IsValid() || mMipLevels > 1 || mCPUPixels.Empty() || !gTextureBackend.Destroy)
				return;
			const uint32 oldId = mGPUId;
			const uint32 newId = CreateOnBackend(mCPUPixels.Data());
			if (!newId) {
				mMipLevels = 1;
				return;
			}
			gTextureBackend.Destroy(oldId);
			mGPUId = newId;
			if (mFilter != NkTextureFilter::NK_TextureFilter_Linear && gTextureBackend.SetFilter)
				gTextureBackend.SetFilter(mGPUId, mFilter);
			if (mWrap != NkTextureWrap::NK_TextureWrap_Clamp && gTextureBackend.SetWrap)
				gTextureBackend.SetWrap(mGPUId, mWrap);
		}

		// =============================================================================
		uint32 NkTexture::CreateOnBackend(const uint8 *rgba) {
			mMipLevels = 1;
			mMips.pixels.Clear();
			mMips.levels = 1;
			if (mWantMips && rgba && (mWidth > 1u || mHeight > 1u)) {
				if (!gTextureBackend.CreateMips) {
					logger.Warnf(
						"[NkTexture] Ce dorsal ne sait pas creer de niveaux reduits : texture creee au niveau 0");
				} else if (NkBuildMipChain(rgba, mWidth, mHeight, mMips) && mMips.levels > 1u) {
					const uint8 *levels[32] = {};
					const uint32 n = mMips.levels < 32u ? mMips.levels : 32u;
					for (uint32 l = 0; l < n; ++l)
						levels[l] = mMips.Level(rgba, l);
					const uint32 id = gTextureBackend.CreateMips(mWidth, mHeight, n, levels);
					if (id) {
						mMipLevels = n;
						if (!gTextureBackend.CPUSampling) {
							mMips.pixels.Clear(); // seul le dorsal logiciel relit ces niveaux
							mMips.pixels.ShrinkToFit();
						}
						return id;
					}
					logger.Warnf("[NkTexture] CreateMips a echoue : texture creee au niveau 0");
					mMips.pixels.Clear();
					mMips.levels = 1;
				}
			}
			return gTextureBackend.Create(mWidth, mHeight, rgba);
		}

		// =============================================================================
		bool NkTexture::Reserve(NkIRenderer2D &renderer, uint32 width, uint32 height) {
			if (width == 0 || height == 0)
				return false;
			Destroy();
			mRenderer = &renderer;
			mCPUPixels.Resize(static_cast<usize>(width) * height * 4u, 0);
			mWidth = width;
			mHeight = height;
			if (!gTextureBackend.Create) {
				logger.Warnf("[NkTexture] No backend registered, texture will be invalid for rendering");
				return false;
			}
			mGPUId = CreateOnBackend(mCPUPixels.Data());
			if (!mGPUId) {
				logger.Errorf("[NkTexture] Backend Create returned 0");
				return false;
			}
			++gAliveGPU;
			return true;
		}

		// =============================================================================
		bool NkTexture::LoadFromRGBA(NkIRenderer2D &renderer, const uint8 *rgba, uint32 width, uint32 height) {
			if (!rgba || width == 0 || height == 0)
				return false;
			// DIRECT : plus d'image intermediaire (un remplissage et une copie de moins sur toute la
			// texture). Meme resultat que LoadFromImage sur du RGBA8 compact : une copie CPU, puis UN seul envoi au
			// dorsal.
			Destroy(); // libere l'ancien etat AVANT de remplir mCPUPixels
			mRenderer = &renderer;
			const usize bytes = static_cast<usize>(width) * height * 4u;
			mCPUPixels.Resize(bytes, 0);
			memcpy(mCPUPixels.Data(), rgba, bytes);
			mWidth = width;
			mHeight = height;
			if (!gTextureBackend.Create) {
				logger.Warnf("[NkTexture] No backend registered, texture will be invalid for rendering");
				return false;
			}
			mGPUId = CreateOnBackend(mCPUPixels.Data());
			if (!mGPUId) {
				logger.Errorf("[NkTexture] Backend Create returned 0");
				return false;
			}
			++gAliveGPU;
			return true;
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