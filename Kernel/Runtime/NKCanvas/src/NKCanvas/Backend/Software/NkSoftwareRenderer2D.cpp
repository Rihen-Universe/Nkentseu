// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkSoftwareRenderer2D.cpp — Rasteriseur CPU SIMD
//
// OPTIMISATIONS :
//   • Écriture directe BGRA (Windows) / RGBA (autres) → zéro conversion
//   • FillSpanOpaque SIMD : 4 pixels/cycle (SSE2), 4 pixels/cycle (NEON)
//   • BlendSpanAlpha SIMD : 2 pixels/cycle (SSE2)
//   • Scan-line rasterizer : parcourt uniquement les pixels dans le triangle
//   • Clip précoce des triangles hors viewport
//   • Pas d'allocation mémoire dans la boucle de rendu (tout sur la pile)
//   • Correction des artefacts : initialisation correcte de l'interpolation
//     et gestion des cas dégénérés (triangles très minces)
// =============================================================================
#include "NkSoftwareRenderer2D.h"
#include "NkSWPixel.h"
#include "NkSWScan.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Renderer/Resources/NkTextureBackend.h"
#include "NKCanvas/Renderer/Resources/NkShaderBackend.h"
#include "NKCanvas/Renderer/Targets/NkRenderTextureBackend.h"
#include "NKMemory/NkAllocator.h"
#include "NKCanvas/Renderer/Resources/NkSprite.h"
#include "NKCanvas/Core/NkNativeContextAccess.h"
#include "NKLogger/NkLog.h"

#include <cmath>
#include <cstring>

using namespace nkentseu::sw_detail;

#define NK_SW2D_ERR(...) logger.Errorf("[NkSW2D] " __VA_ARGS__)
#define NK_SW2D_LOG(...) logger.Infof("[NkSW2D] " __VA_ARGS__)

namespace nkentseu {

	// Helpers locaux
	static NK_FORCE_INLINE int32 nk_clampi(int32 v, int32 lo, int32 hi) {
		return v < lo ? lo : (v > hi ? hi : v);
	}

	static NK_FORCE_INLINE float32 nk_clampf(float32 v, float32 lo, float32 hi) {
		return v < lo ? lo : (v > hi ? hi : v);
	}

	static NK_FORCE_INLINE uint8 nk_f2b(float32 v) {
		int32 i = (int32)(v + 0.5f);
		return (uint8)(i < 0 ? 0 : (i > 255 ? 255 : i));
	}

	namespace renderer {

		// =============================================================================
		// Dispatch table NkTexture pour le backend Software.
		//
		// Le software rasterizer echantillonne directement les pixels CPU de
		// NkTexture (mCPUPixels, copies a LoadFromImage). Il n'y a donc PAS
		// de ressource GPU a allouer/maj/detruire ici — les callbacks ne font
		// que renvoyer un ID factice non-nul pour satisfaire le contrat (un
		// mGPUId = 0 invalide la texture cote NkTexture).
		//
		// L'ID retourne est un compteur monotone (1, 2, 3, …) — l'unicite par
		// session suffit, et les Set/Filter/Wrap sont stockes dans NkTexture
		// (mFilter/mWrap) que le sampler software peut consulter directement
		// via NkTexture::GetFilter/GetWrap si besoin (pour l'instant, le path
		// BlitTexture utilise du nearest-neighbor clampe — voir ligne ~136).
		// =============================================================================
		namespace {
			static uint32 gSWNextTextureId{1};

			static uint32 NkSW_CreateTexture(uint32 /*w*/, uint32 /*h*/, const uint8 * /*rgba*/) {
				return gSWNextTextureId++;
			}

			static void NkSW_UpdateTexture(uint32 /*id*/, uint32 /*x*/, uint32 /*y*/, uint32 /*w*/, uint32 /*h*/,
										   const uint8 * /*rgba*/) {
				// No-op : NkTexture::Update a deja mis a jour mCPUPixels.
			}

			static void NkSW_DeleteTexture(uint32 /*id*/) {
				// No-op : pas de ressource GPU a liberer.
			}

			static void NkSW_SetTextureFilter(uint32 /*id*/, NkTextureFilter /*f*/) {
				// No-op : le sampling software est nearest-neighbor pour l'instant.
			}

			static void NkSW_SetTextureWrap(uint32 /*id*/, NkTextureWrap /*w*/) {
				// No-op : le sampling software est clampe pour l'instant.
			}

			// (mips-1) NkTextureBackend::CreateMips : rien a envoyer, NkTexture garde la chaine (CPUSampling).
			static uint32 NkSW_CreateTextureMips(uint32 /*w*/, uint32 /*h*/, uint32 /*n*/, const uint8 *const * /*niv*/) {
				return gSWNextTextureId++;
			}

			/// (mips-1) log2 approche (lineaire dans l'octave) : suffit a choisir et melanger deux niveaux.
			static float32 NkSW_Log2Approx(float32 x) {
				if (x <= 1.f)
					return 0.f;
				float32 l = 0.f;
				while (x >= 2.f && l < 32.f) {
					x *= 0.5f;
					l += 1.f;
				}
				return l + (x - 1.f);
			}

			/// (mips-1) Echantillon BILINEAIRE d'un niveau (centres de texels, bords clampes), RGBA 0..255.
			static void NkSW_SampleLevel(const uint8 *px, int32 lw, int32 lh, float32 u, float32 v, float32 out[4]) {
				const float32 fx = u * (float32)lw - 0.5f;
				const float32 fy = v * (float32)lh - 0.5f;
				int32 x0 = (int32)(fx < 0.f ? fx - 1.f : fx); // plancher
				int32 y0 = (int32)(fy < 0.f ? fy - 1.f : fy);
				const float32 tx = fx - (float32)x0;
				const float32 ty = fy - (float32)y0;
				const int32 x1 = nk_clampi(x0 + 1, 0, lw - 1);
				const int32 y1 = nk_clampi(y0 + 1, 0, lh - 1);
				x0 = nk_clampi(x0, 0, lw - 1);
				y0 = nk_clampi(y0, 0, lh - 1);
				const uint8 *p00 = px + ((usize)y0 * lw + x0) * 4u;
				const uint8 *p10 = px + ((usize)y0 * lw + x1) * 4u;
				const uint8 *p01 = px + ((usize)y1 * lw + x0) * 4u;
				const uint8 *p11 = px + ((usize)y1 * lw + x1) * 4u;
				for (int32 c = 0; c < 4; ++c) {
					const float32 a = (float32)p00[c] + ((float32)p10[c] - (float32)p00[c]) * tx;
					const float32 b = (float32)p01[c] + ((float32)p11[c] - (float32)p01[c]) * tx;
					out[c] = a + (b - a) * ty;
				}
			}

			/// (mips-1) Echantillon TRILINEAIRE : deux niveaux voisins du `lod`, bilineaires, melanges. Sert le
			/// dorsal logiciel quand la texture a des niveaux et que le filtre n'est pas « au plus proche ».
			static void NkSW_SampleMip(const NkTexture *tex, float32 u, float32 v, float32 lod, float32 out[4]) {
				const uint32 n = tex->GetMipLevelCount();
				const float32 maxLod = (float32)(n - 1u);
				lod = lod < 0.f ? 0.f : (lod > maxLod ? maxLod : lod);
				const uint32 l0 = (uint32)lod;
				const uint32 l1 = l0 + 1u < n ? l0 + 1u : l0;
				const float32 f = lod - (float32)l0;
				uint32 w0 = 0, h0 = 0, w1 = 0, h1 = 0;
				NkMipLevelSize(tex->GetWidth(), tex->GetHeight(), l0, w0, h0);
				NkMipLevelSize(tex->GetWidth(), tex->GetHeight(), l1, w1, h1);
				const uint8 *p0 = tex->GetMipPixels(l0);
				const uint8 *p1 = tex->GetMipPixels(l1);
				if (!p0 || !p1) {
					out[0] = out[1] = out[2] = out[3] = 0.f;
					return;
				}
				float32 a[4], b[4];
				NkSW_SampleLevel(p0, (int32)w0, (int32)h0, u, v, a);
				if (l1 == l0 || f <= 0.f) {
					for (int32 c = 0; c < 4; ++c)
						out[c] = a[c];
					return;
				}
				NkSW_SampleLevel(p1, (int32)w1, (int32)h1, u, v, b);
				for (int32 c = 0; c < 4; ++c)
					out[c] = a[c] + (b[c] - a[c]) * f;
			}

			/// (mips-1) La texture echantillonne-t-elle ses niveaux ? (reglage allume, niveaux presents, filtre != plus proche)
			static bool NkSW_UsesLevels(const NkTexture *tex) {
				return tex && tex->GetMipLevelCount() > 1u && tex->GetFilter() != NkTextureFilter::NK_TextureFilter_Nearest &&
					   tex->GetMipPixels(1u) != nullptr;
			}

			} // namespace

		// ── Render-texture offscreen (framebuffer CPU dedie, echantillonne direct) ──
		struct NkSWRTEntry {
				NkSoftwareFramebuffer *fb = nullptr;
				uint32 colorId = 0;
				uint32 width = 0, height = 0;
		};
		static struct {
				NkVector<NkSWRTEntry *> entries;
				NkSoftwareFramebuffer *target = nullptr; // cible courante (nullptr = back buffer)
		} gSWRT;

		static NkSWRTEntry *SW_GetRT(uint32 handle) {
			if (handle == 0 || handle > gSWRT.entries.Size())
				return nullptr;
			return gSWRT.entries[handle - 1];
		}
		// Framebuffer d'une RT depuis son colorId (pour le sampling). nullptr sinon.
		static const NkSoftwareFramebuffer *SW_RTByColorId(uint32 colorId) {
			if (colorId == 0)
				return nullptr;
			for (nkentseu::uint32 i = 0; i < gSWRT.entries.Size(); ++i)
				if (gSWRT.entries[i] && gSWRT.entries[i]->colorId == colorId)
					return gSWRT.entries[i]->fb;
			return nullptr;
		}

		// =============================================================================
		bool NkSoftwareRenderer2D::Initialize(NkIGraphicsContext *ctx) {
			if (mIsValid)
				return false;
			if (!ctx || !ctx->IsValid()) {
				NK_SW2D_ERR("Invalid context");
				return false;
			}
			if (ctx->GetApi() != NkGraphicsApi::NK_GFX_API_SOFTWARE) {
				NK_SW2D_ERR("Requires Software context");
				return false;
			}
			mCtx = ctx;
			mSWCtx = dynamic_cast<NkSoftwareContext *>(ctx);
			if (!mSWCtx) {
				NK_SW2D_ERR("Cast to NkSoftwareContext failed");
				return false;
			}

			NkContextInfo info = ctx->GetInfo();
			const uint32 W = info.windowWidth > 0 ? info.windowWidth : 800;
			const uint32 H = info.windowHeight > 0 ? info.windowHeight : 600;
			mDefaultView.center = {W * 0.5f, H * 0.5f};
			mDefaultView.size = {(float32)W, (float32)H};
			mCurrentView = mDefaultView;
			mViewport = {0, 0, (int32)W, (int32)H};

			// Enregistre la dispatch table NkTexture (callbacks software no-op).
			{
				NkTextureBackend backend{};
				backend.Create = &NkSW_CreateTexture;
				backend.CreateMips = &NkSW_CreateTextureMips; // (mips-1)
				backend.CPUSampling = true;					  // (mips-1) NkTexture garde la chaine pour NkSW_SampleMip
				backend.Update = &NkSW_UpdateTexture;
				backend.Destroy = &NkSW_DeleteTexture;
				backend.SetFilter = &NkSW_SetTextureFilter;
				backend.SetWrap = &NkSW_SetTextureWrap;
				NkTextureSetBackend(backend);
			}

			// Le rasterizer Software n'a pas de pipeline programmable (les
			// fragments sont produits cote CPU avec un sampler bilineaire fixe).
			// On installe un stub NkShader « non supporte » pour que l'API
			// utilisateur reste consistante (NkShader::Compile renverra false).
			NkShaderInstallUnsupportedBackend("Software");
			{
				NkRenderTextureBackend rtb{};
				rtb.Create = &NkSoftwareRenderer2D::CreateSWRenderTexture;
				rtb.Destroy = &NkSoftwareRenderer2D::DestroySWRenderTexture;
				rtb.Bind = &NkSoftwareRenderer2D::BindSWRenderTexture;
				rtb.Unbind = &NkSoftwareRenderer2D::UnbindSWRenderTexture;
				rtb.GetColorTextureGPUId = &NkSoftwareRenderer2D::GetSWRenderTextureColorId;
				NkRenderTextureSetBackend(rtb);
			}

			mIsValid = true;
			NK_SW2D_LOG("Initialized (%ux%u)", W, H);
			return true;
		}

		// =============================================================================
		void NkSoftwareRenderer2D::Shutdown() {
			mIsValid = false;
			mCtx = nullptr;
			mSWCtx = nullptr;
		}

		// =============================================================================
		void NkSoftwareRenderer2D::Clear(const NkColor2D &col) {
			if (!mSWCtx)
				return;
			NkSoftwareFramebuffer &fb = gSWRT.target ? *gSWRT.target : mSWCtx->GetBackBuffer();
			if (!fb.IsValid())
				return;

			// Clear SIMD : chaque ligne avec FillSpanOpaque (4 pixels/cycle SSE2)
			const uint32 w = fb.width;
			uint8 *pixels = fb.pixels.Data();
			for (uint32 y = 0; y < fb.height; ++y) {
				ClearRow(pixels + y * fb.stride, w, col.r, col.g, col.b, col.a);
			}
		}

		// Meme principe que Vulkan : le cycle de frame du contexte doit etre pilote
		// ici. BeginFrame() efface le back-buffer CPU (Clear 25,25,25) et EndFrame()
		// le finalise ; sans ca, le buffer reste noir, les draws ne landent pas et
		// Present() BitBlt une image noire -> ECRAN NOIR.
		void NkSoftwareRenderer2D::BeginBackend() {
			if (mCtx)
				mCtx->BeginFrame();
		}

		void NkSoftwareRenderer2D::EndBackend() {
			if (mCtx)
				mCtx->EndFrame();
		}

		// =============================================================================
		// Draw sprite — blit direct sans passer par le batch
		// =============================================================================
		void NkSoftwareRenderer2D::Draw(const NkSprite &sprite) {
			if (!mSWCtx)
				return;
			NkSoftwareFramebuffer &fb = mSWCtx->GetBackBuffer();
			if (!fb.IsValid())
				return;

			const NkColor2D &col = sprite.GetColor();
			const NkRect2i &src = sprite.GetTextureRect();
			const NkTexture *tex = sprite.GetTexture();

			// Le sprite tient sa transformation de NkTransformable comme toute autre
			// chose dessinable, et son angle est un NkAngle.
			const NkVec2f pos = sprite.GetPosition();
			const NkVec2f sca = sprite.GetScale();
			const NkVec2f org = sprite.GetOrigin();
			const float32 rot = sprite.GetRotation().Rad();

			// Le chemin rapide blitte en pixels, donc il court-circuite la camera.
			// Il n'est exact que si aucune vue ni aucun viewport ne s'interpose ;
			// sinon on repasse par le batch, qui projette dans SubmitBatches.
			const bool isSimple = (fabsf(rot) < 1e-4f) && InScreenSpace(fb);
			if (isSimple) {
				const int32 dstW = (int32)((float32)src.width * sca.x + 0.5f);
				const int32 dstH = (int32)((float32)src.height * sca.y + 0.5f);
				const int32 dstX = (int32)(pos.x - org.x * sca.x);
				const int32 dstY = (int32)(pos.y - org.y * sca.y);

				if (tex && tex->IsValid() && tex->GetCPUPixels()) {
					BlitTexture(fb, tex, src, dstX, dstY, dstW, dstH, col);
				} else {
					// Rectangle coloré SIMD
					const int32 x0 = nk_clampi(dstX, 0, (int32)fb.width);
					const int32 x1 = nk_clampi(dstX + dstW, 0, (int32)fb.width);
					const int32 y0 = nk_clampi(dstY, 0, (int32)fb.height);
					const int32 y1 = nk_clampi(dstY + dstH, 0, (int32)fb.height);
					for (int32 y = y0; y < y1; ++y) {
						uint8 *row = fb.pixels.Data() + y * fb.stride;
						if (col.a == 255u)
							FillSpanOpaque(row, x0, x1, col.r, col.g, col.b);
						else
							BlendSpanAlpha(row, x0, x1, col.r, col.g, col.b, col.a);
					}
				}
				return;
			}
			NkBatchRenderer2D::Draw(sprite);
		}

		// =============================================================================
		// BlitTexture — nearest-neighbor avec tint et SIMD sur les spans opaques
		// =============================================================================
		void NkSoftwareRenderer2D::BlitTexture(NkSoftwareFramebuffer &fb, const NkTexture *tex, const NkRect2i &srcRect,
											   int32 dstX, int32 dstY, int32 dstW, int32 dstH, const NkColor2D &tint) {
			if (dstW <= 0 || dstH <= 0)
				return;
			const uint8 *pixels = tex->GetCPUPixels();
			const int32 texW = (int32)tex->GetWidth();
			const int32 texH = (int32)tex->GetHeight();
			if (!pixels || texW <= 0 || texH <= 0)
				return;

			int32 x0 = nk_clampi(dstX, 0, (int32)fb.width);
			int32 y0 = nk_clampi(dstY, 0, (int32)fb.height);
			int32 x1 = nk_clampi(dstX + dstW, 0, (int32)fb.width);
			int32 y1 = nk_clampi(dstY + dstH, 0, (int32)fb.height);
			// Clip / scissor (origine haut-gauche, idem framebuffer CPU).
			if (mHasClip) {
				const int32 cx0 = nk_clampi(mClipRect.x, 0, (int32)fb.width);
				const int32 cy0 = nk_clampi(mClipRect.y, 0, (int32)fb.height);
				const int32 cx1 = nk_clampi(mClipRect.x + mClipRect.width, 0, (int32)fb.width);
				const int32 cy1 = nk_clampi(mClipRect.y + mClipRect.height, 0, (int32)fb.height);
				if (x0 < cx0)
					x0 = cx0;
				if (y0 < cy0)
					y0 = cy0;
				if (x1 > cx1)
					x1 = cx1;
				if (y1 > cy1)
					y1 = cy1;
			}
			if (x0 >= x1 || y0 >= y1)
				return;

			// (mips-1) Texture a niveaux reduits : niveau choisi par le rapport d'echelle du quad (texels par pixel ecran),
			// echantillonnage trilineaire. Sans niveaux (le cas d'avant) : le chemin « au plus proche » ci-dessous.
			if (NkSW_UsesLevels(tex)) {
				const float32 scale = (float32)srcRect.width / (float32)dstW; // texels par pixel ecran, en x
				const float32 vScale = (float32)srcRect.height / (float32)dstH;
				const float32 lod = NkSW_Log2Approx(scale > vScale ? scale : vScale);
				for (int32 py = y0; py < y1; ++py) {
					uint8 *dstRow = fb.pixels.Data() + py * fb.stride;
					const float32 v = ((float32)srcRect.top + ((float32)(py - dstY) + 0.5f) * vScale) / (float32)texH;
					for (int32 px = x0; px < x1; ++px) {
						const float32 u = ((float32)srcRect.left + ((float32)(px - dstX) + 0.5f) * scale) / (float32)texW;
						float32 t[4];
						NkSW_SampleMip(tex, u, v, lod, t);
						const uint8 sa = nk_f2b(t[3] * (float32)tint.a / 255.f);
						if (sa == 0u)
							continue;
						const uint8 sr = nk_f2b(t[0] * (float32)tint.r / 255.f);
						const uint8 sg = nk_f2b(t[1] * (float32)tint.g / 255.f);
						const uint8 sb = nk_f2b(t[2] * (float32)tint.b / 255.f);
						BlendPixel(dstRow + px * 4, sr, sg, sb, sa);
					}
				}
				return;
			}

			// Facteurs de scale en virgule fixe (Q16.16)
			const uint32 scaleU = (uint32)((float32)srcRect.width / (float32)dstW * 65536.f + 0.5f);
			const uint32 scaleV = (uint32)((float32)srcRect.height / (float32)dstH * 65536.f + 0.5f);

			for (int32 py = y0; py < y1; ++py) {
				// Y source en virgule fixe
				const uint32 sy = (uint32)((py - dstY) * scaleV >> 16) + srcRect.top;
				if ((int32)sy < 0 || (int32)sy >= texH)
					continue;

				uint8 *dstRow = fb.pixels.Data() + py * fb.stride;
				const uint8 *srcRowBase = pixels + sy * texW * 4;

				for (int32 px = x0; px < x1; ++px) {
					const uint32 sx = (uint32)((px - dstX) * scaleU >> 16) + srcRect.left;
					if ((int32)sx >= texW)
						continue;

					// La texture est stockée en RGBA (format CPU natif NkEngine)
					const uint8 *s = srcRowBase + sx * 4;
					// Appliquer tint
					const uint8 sa = (uint8)((uint32)s[3] * tint.a / 255u);
					if (sa == 0u)
						continue;
					const uint8 sr = (uint8)((uint32)s[0] * tint.r / 255u);
					const uint8 sg = (uint8)((uint32)s[1] * tint.g / 255u);
					const uint8 sb = (uint8)((uint32)s[2] * tint.b / 255u);

					// Écrire dans l'ordre natif (BGRA Windows / RGBA autres)
					BlendPixel(dstRow + px * 4, sr, sg, sb, sa);
				}
			}
		}

		// =============================================================================
		// SubmitBatches
		// =============================================================================
		void NkSoftwareRenderer2D::SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *verts,
												 uint32 vCount, const uint32 *idx, uint32 iCount) {
			if (!mSWCtx || !verts || !idx || vCount == 0 || iCount == 0)
				return;
			NkSoftwareFramebuffer &fb = gSWRT.target ? *gSWRT.target : mSWCtx->GetBackBuffer();
			if (!fb.IsValid())
				return;

			// ── Camera et viewport ────────────────────────────────────────────────
			// Le rasteriseur travaille en pixels. C'est ICI, et seulement ici, que la
			// vue devient reelle sur le backend logiciel : on projette chaque sommet
			// vers l'espace normalise, puis on l'etale sur le viewport.
			//
			// Avec la vue par defaut et un viewport plein-cadre, la transformation est
			// l'identite au flottant pres : x = 0 retombe sur la colonne 0, y = H sur
			// la ligne H. Aucun rendu existant ne bouge donc d'un pixel.
			const NkVertex2D *vertices = verts;
			if (mHasProj) {
				mProjected.Resize(vCount);
				const float32 vx = static_cast<float32>(mViewport.left);
				const float32 vy = static_cast<float32>(mViewport.top);
				const float32 vw = static_cast<float32>(mViewport.width);
				const float32 vh = static_cast<float32>(mViewport.height);
				for (uint32 v = 0; v < vCount; ++v) {
					const NkVertex2D &s = verts[v];
					// Colonne-majeure : x' = m0*x + m4*y + m12, y' = m1*x + m5*y + m13.
					const float32 nx = mProj[0] * s.x + mProj[4] * s.y + mProj[12];
					const float32 ny = mProj[1] * s.x + mProj[5] * s.y + mProj[13];
					NkVertex2D d = s;
					// L'espace normalise a son Y vers le HAUT (convention DX) alors que
					// le framebuffer a son Y vers le bas : d'ou le 1 - ny.
					d.x = vx + (nx + 1.f) * 0.5f * vw;
					d.y = vy + (1.f - ny) * 0.5f * vh;
					mProjected[v] = d;
				}
				vertices = mProjected.Data();
			}

			for (uint32 g = 0; g < groupCount; ++g) {
				const NkBatchGroup &group = groups[g];
				const uint32 end = group.indexStart + group.indexCount;

				for (uint32 i = group.indexStart + 2; i < end; i += 3) {
					if (idx[i - 2] >= vCount || idx[i - 1] >= vCount || idx[i] >= vCount)
						continue;
					RasterizeTriangle(fb, vertices[idx[i - 2]], vertices[idx[i - 1]], vertices[idx[i]], group.texture,
									  group.blendMode);
				}
			}
		}

		// =============================================================================
		// InScreenSpace — la projection et le viewport se ramenent-ils a l'identite ?
		//
		// Le chemin rapide des sprites blitte directement en pixels, sans passer par le
		// batch : il n'est exact que si aucune camera ne s'interpose. Sinon il faut
		// repasser par le batch, donc par la projection de SubmitBatches.
		// =============================================================================
		bool NkSoftwareRenderer2D::InScreenSpace(const NkSoftwareFramebuffer &fb) const noexcept {
			if (!mHasProj)
				return true;
			if (mViewport.left != 0 || mViewport.top != 0 || mViewport.width != static_cast<int32>(fb.width) ||
				mViewport.height != static_cast<int32>(fb.height))
				return false;
			if (mCurrentView.rotation != 0.f)
				return false;
			const float32 eps = 0.01f;
			return math::NkFabs(mCurrentView.size.x - static_cast<float32>(fb.width)) < eps &&
				   math::NkFabs(mCurrentView.size.y - static_cast<float32>(fb.height)) < eps &&
				   math::NkFabs(mCurrentView.center.x - static_cast<float32>(fb.width) * 0.5f) < eps &&
				   math::NkFabs(mCurrentView.center.y - static_cast<float32>(fb.height) * 0.5f) < eps;
		}

		// =============================================================================
		// Scan-line rasterizer — corrigé + SIMD
		//
		// CORRECTIONS vs version précédente :
		//   • Tri stable des sommets (pas de swap des pointeurs de couleur)
		//   • Epsilon correct sur xL/xR pour éviter les artefacts de bord
		//   • Pas de goto (comportement indéfini en C++)
		//   • Delta initialisé avant la boucle de span (pas après)
		//   • Texture sampling clampé [0, texW-1] × [0, texH-1]
		// =============================================================================

		// Le balayage (quelles lignes, quels pixels) vit dans NkSWScan.h, avec sa regle : celle des GPU, centre du
		// pixel dans le triangle, arete gauche/haute incluse, droite/basse exclue (19/11/2026 : une arete partagee
		// etait peinte deux fois, d'ou des fissures claires dans les formes translucides). Ici : la couleur.
		static NK_FORCE_INLINE NkSWVertex MakeSV(const NkVertex2D &v) noexcept {
			return {v.x, v.y, (float32)v.r, (float32)v.g, (float32)v.b, (float32)v.a, v.u, v.v};
		}

		void NkSoftwareRenderer2D::RasterizeTriangle(NkSoftwareFramebuffer &fb, const NkVertex2D &v0,
													 const NkVertex2D &v1, const NkVertex2D &v2, const NkTexture *tex,
													 NkBlendMode blendMode) {
			// Zone autorisee = le VIEWPORT, puis le clip s'il y en a un.
			//
			// Le viewport etait ignore : il etait pose a l'initialisation et au
			// redimensionnement, et plus rien ne le lisait. Sans lui, une politique
			// d'ajustement ne peut pas exister — les bandes noires ne sont rien
			// d'autre qu'un viewport plus petit que le framebuffer.
			int32 clipX0 = 0, clipY0 = 0, clipX1 = (int32)fb.width, clipY1 = (int32)fb.height;
			if (mHasProj && mViewport.width > 0 && mViewport.height > 0) {
				clipX0 = nk_clampi(mViewport.left, 0, (int32)fb.width);
				clipY0 = nk_clampi(mViewport.top, 0, (int32)fb.height);
				clipX1 = nk_clampi(mViewport.left + mViewport.width, 0, (int32)fb.width);
				clipY1 = nk_clampi(mViewport.top + mViewport.height, 0, (int32)fb.height);
			}
			// Clip / scissor (origine haut-gauche, identique au framebuffer CPU) :
			// il s'INTERSECTE avec le viewport, il ne le remplace pas.
			if (mHasClip) {
				const int32 cx0 = nk_clampi(mClipRect.x, 0, (int32)fb.width);
				const int32 cy0 = nk_clampi(mClipRect.y, 0, (int32)fb.height);
				const int32 cx1 = nk_clampi(mClipRect.x + mClipRect.width, 0, (int32)fb.width);
				const int32 cy1 = nk_clampi(mClipRect.y + mClipRect.height, 0, (int32)fb.height);
				if (cx0 > clipX0)
					clipX0 = cx0;
				if (cy0 > clipY0)
					clipY0 = cy0;
				if (cx1 < clipX1)
					clipX1 = cx1;
				if (cy1 < clipY1)
					clipY1 = cy1;
			}
			if (clipX0 >= clipX1 || clipY0 >= clipY1)
				return;

			// Texture CPU
			const uint8 *texPix = nullptr;
			int32 texW = 0, texH = 0;
			bool texBGRA = false; // une render-texture stocke ses pixels dans l'ordre du
								  // framebuffer (BGRA sous Windows) → R/B à échanger au sampling.
			if (tex && tex->IsValid()) {
				if (const NkSoftwareFramebuffer *rtfb = SW_RTByColorId(tex->GetGPUId())) {
					texPix = rtfb->pixels.Data();
					texW = (int32)rtfb->width;
					texH = (int32)rtfb->height;
#if NK_SW_PIXEL_BGRA
					texBGRA = true;
#endif
				} else if (tex->GetCPUPixels()) {
					texPix = tex->GetCPUPixels();
					texW = (int32)tex->GetWidth();
					texH = (int32)tex->GetHeight();
				}
			}

			// (mips-1) Texture a niveaux : niveau choisi par le rapport d'echelle du triangle (racine de l'aire en
			// texels sur l'aire ecran), constant sur le triangle ; trilineaire. Sinon le chemin d'avant, inchange.
			const NkTexture *texMip = (texPix && NkSW_UsesLevels(tex) && texPix == tex->GetCPUPixels()) ? tex : nullptr;
			float32 lodMip = 0.f;
			if (texMip) {
				const float32 screenArea = (v1.x - v0.x) * (v2.y - v0.y) - (v2.x - v0.x) * (v1.y - v0.y);
				const float32 areaUv = ((v1.u - v0.u) * (v2.v - v0.v) - (v2.u - v0.u) * (v1.v - v0.v)) * (float32)texW * (float32)texH;
				const float32 ae = screenArea < 0.f ? -screenArea : screenArea;
				const float32 to = areaUv < 0.f ? -areaUv : areaUv;
				if (ae > 1e-6f && to > 0.f)
					lodMip = 0.5f * NkSW_Log2Approx(to / ae); // 0,5 * log2(rapport d'aires) = log2(rapport d'echelle)
				else
					texMip = nullptr;
			}

			NkSWScanTriangle(MakeSV(v0), MakeSV(v1), MakeSV(v2), clipX0, clipY0, clipX1, clipY1,
								[&](const NkSWSpan &s) {
				uint8 *row = fb.pixels.Data() + s.y * fb.stride;
				const int32 count = s.x1 - s.x0 + 1;
				float32 cr = s.r, cg = s.g, cb = s.b, ca = s.a, cu = s.u, cv = s.v;

				// ── Cas optimisé : span uni sans texture → remplissage SIMD ──────────
				// Uni = chaque canal varie de moins d'un demi-niveau sur TOUT le span
				// (NkSWUniformChannel) ; sinon le degrade est interpole pixel par pixel.
				const bool uniformColor = NkSWUniformChannel(s.dr, count) && NkSWUniformChannel(s.dg, count) &&
										  NkSWUniformChannel(s.db, count) && NkSWUniformChannel(s.da, count);
				const uint8 ca8 = nk_f2b(ca);

				if (!texPix && uniformColor && ca8 == 255u) {
					FillSpanOpaque(row, s.x0, s.x1 + 1, nk_f2b(cr), nk_f2b(cg), nk_f2b(cb));
					return;
				}
				if (!texPix && uniformColor && blendMode == NkBlendMode::NK_BlendMode_Alpha) {
					BlendSpanAlpha(row, s.x0, s.x1 + 1, nk_f2b(cr), nk_f2b(cg), nk_f2b(cb), ca8);
					return;
				}
				if (!texPix && uniformColor && blendMode == NkBlendMode::NK_BlendMode_Add) {
					BlendSpanAdd(row, s.x0, s.x1 + 1, nk_f2b(cr), nk_f2b(cg), nk_f2b(cb), ca8);
					return;
				}

				// ── Chemin général pixel par pixel ────────────────────────────────────
				for (int32 x = s.x0; x <= s.x1; ++x) {
					uint8 sr, sg, sb, sa_out;

					if (texMip) {
						// (mips-1) trilineaire (pixels RGBA du CPU : jamais une render-texture)
						float32 t[4];
						NkSW_SampleMip(texMip, cu, cv, lodMip, t);
						sr = nk_f2b(t[0] * cr / 255.f);
						sg = nk_f2b(t[1] * cg / 255.f);
						sb = nk_f2b(t[2] * cb / 255.f);
						sa_out = nk_f2b(t[3] * ca / 255.f);
					} else if (texPix) {
						const int32 tx = nk_clampi((int32)(cu * texW), 0, texW - 1);
						const int32 ty = nk_clampi((int32)(cv * texH), 0, texH - 1);
						// Texture CPU en RGBA ; render-texture en BGRA (échange R/B).
						const uint8 *tp = texPix + (ty * texW + tx) * 4;
						const int32 ri = texBGRA ? 2 : 0;
						const int32 bi = texBGRA ? 0 : 2;
						sr = nk_f2b(tp[ri] * cr / 255.f);
						sg = nk_f2b(tp[1] * cg / 255.f);
						sb = nk_f2b(tp[bi] * cb / 255.f);
						sa_out = nk_f2b(tp[3] * ca / 255.f);
					} else {
						sr = nk_f2b(cr);
						sg = nk_f2b(cg);
						sb = nk_f2b(cb);
						sa_out = nk_f2b(ca);
					}

					uint8 *d = row + x * 4;

					if (blendMode == NkBlendMode::NK_BlendMode_Add) {
						if (sa_out > 0u) {
#if NK_SW_PIXEL_BGRA
							uint32 nb = (uint32)d[0] + (uint32)sb * sa_out / 255u;
							uint32 ng = (uint32)d[1] + (uint32)sg * sa_out / 255u;
							uint32 nr = (uint32)d[2] + (uint32)sr * sa_out / 255u;
							d[0] = nb > 255u ? 255u : (uint8)nb;
							d[1] = ng > 255u ? 255u : (uint8)ng;
							d[2] = nr > 255u ? 255u : (uint8)nr;
#else
							uint32 nr = (uint32)d[0] + (uint32)sr * sa_out / 255u;
							uint32 ng = (uint32)d[1] + (uint32)sg * sa_out / 255u;
							uint32 nb = (uint32)d[2] + (uint32)sb * sa_out / 255u;
							d[0] = nr > 255u ? 255u : (uint8)nr;
							d[1] = ng > 255u ? 255u : (uint8)ng;
							d[2] = nb > 255u ? 255u : (uint8)nb;
#endif
							d[3] = 255u;
						}
					} else if (blendMode == NkBlendMode::NK_BlendMode_Multiply) {
						if (sa_out > 0u) {
#if NK_SW_PIXEL_BGRA
							d[0] = (uint8)((uint32)d[0] * sb / 255u);
							d[1] = (uint8)((uint32)d[1] * sg / 255u);
							d[2] = (uint8)((uint32)d[2] * sr / 255u);
#else
							d[0] = (uint8)((uint32)d[0] * sr / 255u);
							d[1] = (uint8)((uint32)d[1] * sg / 255u);
							d[2] = (uint8)((uint32)d[2] * sb / 255u);
#endif
							d[3] = 255u;
						}
					} else {
						// Alpha blend standard (cas le plus fréquent)
						BlendPixel(d, sr, sg, sb, sa_out);
					}

					cr += s.dr;
					cg += s.dg;
					cb += s.db;
					ca += s.da;
					cu += s.du;
					cv += s.dv;
				}
			});
		}


		// =============================================================================
		// Dispatch NkRenderTexture (Software) : framebuffer CPU offscreen.
		// =============================================================================
		uint32 NkSoftwareRenderer2D::CreateSWRenderTexture(uint32 w, uint32 h) {
			if (w == 0 || h == 0)
				return 0;
			NkSoftwareFramebuffer *fb = nkentseu::memory::NkGetDefaultAllocator().New<NkSoftwareFramebuffer>();
			if (!fb)
				return 0;
			fb->Resize(w, h);
			NkSWRTEntry *rt = nkentseu::memory::NkGetDefaultAllocator().New<NkSWRTEntry>();
			rt->fb = fb;
			rt->colorId = gSWNextTextureId++;
			rt->width = w;
			rt->height = h;
			gSWRT.entries.PushBack(rt);
			return (uint32)gSWRT.entries.Size();
		}

		void NkSoftwareRenderer2D::DestroySWRenderTexture(uint32 handle) {
			NkSWRTEntry *rt = SW_GetRT(handle);
			if (!rt)
				return;
			if (gSWRT.target == rt->fb)
				gSWRT.target = nullptr;
			if (rt->fb)
				nkentseu::memory::NkGetDefaultAllocator().Delete(rt->fb);
			nkentseu::memory::NkGetDefaultAllocator().Delete(rt);
			gSWRT.entries[handle - 1] = nullptr;
		}

		void NkSoftwareRenderer2D::BindSWRenderTexture(uint32 handle) {
			NkSWRTEntry *rt = SW_GetRT(handle);
			if (rt && rt->fb)
				gSWRT.target = rt->fb;
		}

		void NkSoftwareRenderer2D::UnbindSWRenderTexture() {
			gSWRT.target = nullptr;
		}

		uint32 NkSoftwareRenderer2D::GetSWRenderTextureColorId(uint32 handle) {
			NkSWRTEntry *rt = SW_GetRT(handle);
			return rt ? rt->colorId : 0;
		}

	} // namespace renderer
} // namespace nkentseu