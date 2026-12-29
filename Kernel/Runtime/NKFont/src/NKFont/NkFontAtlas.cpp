// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontAtlas.cpp
// =============================================================================
// Description :
//   NkFontAtlas + NkFont — Pipeline de construction de l'atlas.
//
// CORRECTIONS V2.1 :
//  #A1 CRITIQUE — advanceX et les UV étaient calculés sans corriger l'oversample.
//  #A2 — Les UV u0/u1 pointaient vers un glyphe 2× trop large dans l'atlas.
//  #SDF — Mode SDF optionnel.
//  #OUTLINE — Exposition des contours vectoriels via GetGlyphOutline.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFont/NkFont.h"
#include "NKFont/Core/NkFontParser.h"
#include "NKFont/Core/NkFontLock.h"
#include "NKFont/Core/NkUtils.h"
#include "NKLogger/NkLog.h"
#include "NKMemory/NkAllocator.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h" // (23/12/2026) NK_FONT_MUTATION, la contre-epreuve du quad entier
#include "Core/NkUtils.h"
// (27/11/2026) AddFontFromFile lit par NkFile : il lit aussi les assets d'un APK (Android) et d'un HAP.
#include "NKFileSystem/NkFile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// #include <fstream>  (27/11/2026) : ne servait qu'au std::ifstream d'AddFontFromFile, qui lit par NkFile.

namespace nkentseu {

	using namespace math;

	// ============================================================
	// Shelf Rect Packer (inchangé)
	// ============================================================

	namespace {

		/// (23/12/2026) La contre-epreuve du quad de largeur entiere (Build, branche oversampleH > 1) :
		/// NK_FONT_MUTATION=quad-demi remet le quad d'avant (bw / oversampleH pixels, son dernier demi-pixel jete par
		/// la regle des GPU). Banc : NKCanvas_Tests, test_software_glyphs.cpp. Lue une seule fois.
		bool NkFontMutationQuadHalf() {
			static int read = -1;
			if (read < 0) {
				const char *m = env::GetEnvVar("NK_FONT_MUTATION");
				const char *expected = "quad-demi";
				int i = 0;
				while (m && m[i] != 0 && m[i] == expected[i])
					++i;
				read = (m && m[i] == 0 && expected[i] == 0) ? 1 : 0;
			}
			return read == 1;
		}

		struct NkPackRect {
				nkft_int32 w = 0, h = 0, x = 0, y = 0;
				bool packed = false;
				nkft_uint32 userIdx = 0;
		};

		struct NkShelfPacker {
				nkft_int32 atlasW = 0, atlasH = 0;
				nkft_int32 curX = 0, curY = 0;
				nkft_int32 shelfH = 0, padding = 1;

				void Init(nkft_int32 w, nkft_int32 h, nkft_int32 pad = 1) {
					atlasW = w;
					atlasH = h;
					curX = pad;
					curY = pad;
					shelfH = 0;
					padding = pad;
				}

				bool Pack(NkPackRect &r) {
					nkft_int32 rw = r.w + padding;
					nkft_int32 rh = r.h + padding;
					if (curX + rw > atlasW - padding) {
						curX = padding;
						curY += shelfH + padding;
						shelfH = 0;
					}

					if (curY + rh > atlasH - padding)
						return false;
					r.x = curX;
					r.y = curY;
					r.packed = true;
					curX += rw;
					if (rh > shelfH)
						shelfH = rh;
					return true;
				}
		};

		static void CalcMultiplyLookup(nkft_uint8 out[256], nkft_float32 f) {
			for (nkft_int32 i = 0; i < 256; ++i) {
				nkft_int32 v = (nkft_int32)(i * f + 0.5f);
				out[i] = (nkft_uint8)((v > 255) ? 255 : (v < 0) ? 0 : v);
			}
		}

		// (27/11/2026) La courbe de couverture (NkFontConfig::coverageGamma), en table.
		static void CalcGammaLookup(nkft_uint8 out[256], nkft_float32 g) {
			for (nkft_int32 i = 0; i < 256; ++i) {
				const nkft_float32 a = static_cast<nkft_float32>(i) / 255.f;
				const nkft_int32 v = static_cast<nkft_int32>(math::NkPow(a, 1.f / g) * 255.f + 0.5f);
				out[i] = static_cast<nkft_uint8>(v > 255 ? 255 : (v < 0 ? 0 : v));
			}
		}

		// (27/11/2026) La courbe (coverageGamma) PUIS le contraste (NkFontConfig::coverageContrast, k) en
		// UNE table (un seul arrondi) : c -> (1 - k) c + k c^2 (3 - 2 c), le melange avec la courbe en S (smoothstep).
		static void CalcContrastCurveLookup(nkft_uint8 out[256], nkft_float32 g, nkft_float32 k) {
			const nkft_float32 kk = k < 0.f ? 0.f : (k > 1.f ? 1.f : k);
			for (nkft_int32 i = 0; i < 256; ++i) {
				const nkft_float32 a = static_cast<nkft_float32>(i) / 255.f;
				const nkft_float32 c = (g > 0.f && g != 1.f) ? math::NkPow(a, 1.f / g) : a;
				const nkft_float32 s = c * c * (3.f - 2.f * c);
				const nkft_int32 v = static_cast<nkft_int32>(((1.f - kk) * c + kk * s) * 255.f + 0.5f);
				out[i] = static_cast<nkft_uint8>(v > 255 ? 255 : (v < 0 ? 0 : v));
			}
		}

		static void ApplyMultiplyRect(const nkft_uint8 t[256], nkft_uint8 *px, nkft_int32 x, nkft_int32 y, nkft_int32 w,
									  nkft_int32 h, nkft_int32 stride) {
			nkft_uint8 *base = px + y * stride + x;
			for (nkft_int32 r = 0; r < h; ++r) {
				nkft_uint8 *p = base + r * stride;
				for (nkft_int32 c = 0; c < w; ++c, ++p) {
					*p = t[*p];
				}
			}
		}

		// ── Fonctions d'aplatissement pour les courbes (utilisées par GetGlyphOutline) ──

		static void FlattenQuadratic(const NkVec2f &p0, const NkVec2f &p1, const NkVec2f &p2, float flatness_sq,
									 int depth, NkVector<NkVec2f> &outPoints) {
			NkVec2f mx = {(p0.x + 2 * p1.x + p2.x) / 4, (p0.y + 2 * p1.y + p2.y) / 4};
			NkVec2f mid = {(p0.x + p2.x) / 2, (p0.y + p2.y) / 2};
			NkVec2f d = {mid.x - mx.x, mid.y - mx.y};
			if (depth > 16 || (d.x * d.x + d.y * d.y) <= flatness_sq) {
				outPoints.PushBack(p2);
				return;
			}

			NkVec2f m01 = {(p0.x + p1.x) / 2, (p0.y + p1.y) / 2};
			NkVec2f m12 = {(p1.x + p2.x) / 2, (p1.y + p2.y) / 2};
			NkVec2f mm = {(m01.x + m12.x) / 2, (m01.y + m12.y) / 2};
			FlattenQuadratic(p0, m01, mm, flatness_sq, depth + 1, outPoints);
			FlattenQuadratic(mm, m12, p2, flatness_sq, depth + 1, outPoints);
		}

		static void FlattenCubic(const NkVec2f &p0, const NkVec2f &p1, const NkVec2f &p2, const NkVec2f &p3,
								 float flatness_sq, int depth, NkVector<NkVec2f> &outPoints) {
			NkVec2f d1 = {p1.x - p0.x, p1.y - p0.y};
			NkVec2f d2 = {p2.x - p1.x, p2.y - p1.y};
			NkVec2f d3 = {p3.x - p2.x, p3.y - p2.y};
			NkVec2f d = {p3.x - p0.x, p3.y - p0.y};
			float ll =
				sqrtf(d1.x * d1.x + d1.y * d1.y) + sqrtf(d2.x * d2.x + d2.y * d2.y) + sqrtf(d3.x * d3.x + d3.y * d3.y);
			float sl = sqrtf(d.x * d.x + d.y * d.y);
			float flat = ll * ll - sl * sl;
			if (depth > 16 || flat <= flatness_sq) {
				outPoints.PushBack(p3);
				return;
			}

			NkVec2f m01 = {(p0.x + p1.x) / 2, (p0.y + p1.y) / 2};
			NkVec2f m12 = {(p1.x + p2.x) / 2, (p1.y + p2.y) / 2};
			NkVec2f m23 = {(p2.x + p3.x) / 2, (p2.y + p3.y) / 2};
			NkVec2f m012 = {(m01.x + m12.x) / 2, (m01.y + m12.y) / 2};
			NkVec2f m123 = {(m12.x + m23.x) / 2, (m12.y + m23.y) / 2};
			NkVec2f m = {(m012.x + m123.x) / 2, (m012.y + m123.y) / 2};
			FlattenCubic(p0, m01, m012, m, flatness_sq, depth + 1, outPoints);
			FlattenCubic(m, m123, m23, p3, flatness_sq, depth + 1, outPoints);
		}

	} // anonymous namespace

	// ============================================================
	// Plages Unicode (inchangées)
	// ============================================================

	static const nkft_uint32 sRangesDefault[] = {0x0020, 0x00FF, 0};
	static const nkft_uint32 sRangesLatinExtA[] = {0x0100, 0x024F, 0};
	static const nkft_uint32 sRangesCyrillic[] = {0x0020, 0x00FF, 0x0400, 0x052F, 0x2DE0, 0x2DFF, 0xA640, 0xA69F, 0};
	static const nkft_uint32 sRangesGreek[] = {0x0020, 0x00FF, 0x0370, 0x03FF, 0};
	static const nkft_uint32 sRangesChineseFull[] = {0x0020, 0x00FF, 0x2000, 0x206F, 0x3000, 0x30FF, 0x31F0,
													 0x31FF, 0xFF00, 0xFFEF, 0x4E00, 0x9FAF, 0};

	const nkft_uint32 *NkFontAtlas::GetGlyphRangesDefault() {
		return sRangesDefault;
	}

	const nkft_uint32 *NkFontAtlas::GetGlyphRangesLatinExtA() {
		return sRangesLatinExtA;
	}

	const nkft_uint32 *NkFontAtlas::GetGlyphRangesCyrillic() {
		return sRangesCyrillic;
	}

	const nkft_uint32 *NkFontAtlas::GetGlyphRangesGreek() {
		return sRangesGreek;
	}

	const nkft_uint32 *NkFontAtlas::GetGlyphRangesChineseFull() {
		return sRangesChineseFull;
	}

	// ============================================================
	// NkFontAtlas (constructeur, destructeur, Clear, etc. inchangés)
	// ============================================================

	NkFontAtlas::NkFontAtlas() {
		memset(fonts, 0, sizeof(fonts));
		memset(fontDataBufs, 0, sizeof(fontDataBufs));
		memset(customRects, 0, sizeof(customRects));

		// (13/10) ⚠️ PLUS DE `memset(configs, 0, sizeof(configs));` ICI. `NkFontConfig` DECLARE ses valeurs par
		// defaut (rasterizerMultiply = 1, glyphMaxAdvanceX = 1e9, glyphFallback = '?', oversampleH = 2) et
		// `configs[]` les porte deja en entrant ici. Le memset les EFFACAIT : une police ajoutee sans
		// configuration -- `AddFontFromFile(chemin, taille)`, ce que l'en-tete propose -- etait dessinee puis
		// multipliee par zero. Atlas entierement transparent, avances nulles, et pas une erreur.
		// Vu une premiere fois le 11/08 (NkRef) et contourne alors dans NKCanvas, qui passe toujours une
		// configuration ; la cause est retiree ici. Banc : tests/TestAtlasWithoutConfig.cpp.
	}

	NkFontAtlas::~NkFontAtlas() {
		Clear();
	}

	void NkFontAtlas::Clear() {
		ClearTexData();

		// Les polices FUSIONNÉES (mergeMode) partagent le MÊME NkFont* que leur police de
		// base (cf. AddFontFromMemoryOwned) : fonts[] contient donc des pointeurs DUPLIQUÉS.
		// Il faut ne détruire chaque pointeur unique QU'UNE fois — sinon double-free / tas
		// corrompu au rechargement (crash zoom). On annule tous les slots partageant le
		// pointeur avant de le libérer.
		for (nkft_uint32 i = 0; i < fontCount; ++i) {
			NkFont *p = fonts[i];
			if (!p)
				continue;
			for (nkft_uint32 j = i; j < fontCount; ++j)
				if (fonts[j] == p)
					fonts[j] = nullptr;
			nkentseu::memory::NkGetDefaultAllocator().Delete(p);
		}

		fontCount = 0;
		for (nkft_uint32 i = 0; i < NK_FONT_ATLAS_MAX_FONTS; ++i) {
			if (fontDataBufs[i]) {
				nkentseu::memory::NkFree(fontDataBufs[i]);
				fontDataBufs[i] = nullptr;
			}
		}

		customRectCount = 0;
		texReady = false;
	}

	void NkFontAtlas::ClearTexData() {
		if (texPixels) {
			nkentseu::memory::NkFree(texPixels);
			texPixels = nullptr;
		}

		if (mTexPixelsRGBA) {
			nkentseu::memory::NkFree(mTexPixelsRGBA);
			mTexPixelsRGBA = nullptr;
		}

		texWidth = 0;
		texHeight = 0;
		texReady = false;
	}

	// (27/11/2026) La lecture passe par NkFile (NKFileSystem). Avant : std::ifstream pour tester la presence,
	// puis fopen/fseek/ftell/fread. Ni l'un ni l'autre ne lit un fichier range dans l'APK (Android) ou le HAP
	// (HarmonyOS) : les polices de NKORA (Lilita One, Nunito, dans assets/Fonts/) n'etaient jamais lues sur Android, et
	// le jeu se rabattait sur Inter embarquee. NkFile::Open essaie le disque, puis l'AAssetManager (ou le rawfile du
	// HAP) ; Read et GetSize lisent l'un comme l'autre. Sur le bureau, NkFile ouvre par le meme fopen : rien ne change.
	// Ce sont aussi deux usages de la bibliotheque standard de moins (l'ancien corps est garde en commentaire plus
	// bas).
	NkFont *NkFontAtlas::AddFontFromFile(const char *path, nkft_float32 sp, const NkFontConfig *cfg) {
		if (!path || !path[0])
			return nullptr;
		// Binaire : NK_READ seul ouvre en « r », qui sous Windows traduit les CRLF et s'arrete au 0x1A d'un TTF.
		NkFile file;
		if (!file.Open(path, NkFileMode::NK_READ_BINARY) || !file.IsOpen()) {
			logger.Info("[NkFontAtlas] Fichier introuvable:{0}\n", path);
			return nullptr;
		}

		const nk_int64 sz = file.GetSize();
		if (sz <= 0) {
			file.Close();
			return nullptr;
		}

		nkft_uint8 *d = (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)sz);
		if (!d) {
			file.Close();
			return nullptr;
		}

		// Un AAsset peut rendre moins que demande en un appel : on lit jusqu'au bout, ou jusqu'a un appel vide.
		nk_int64 read = 0;
		while (read < sz) {
			const usize n = file.Read(d + read, (usize)(sz - read));
			if (n == 0)
				break;
			read += (nk_int64)n;
		}

		file.Close();
		if (read != sz) {
			nkentseu::memory::NkFree(d);
			return nullptr;
		}

		logger.Info("[NkFontAtlas] TTF lu:{0}({1}o)\n", path, (long long)sz);
		return AddFontFromMemoryOwned(d, (nkft_size)sz, sp, cfg);
	}

	// L'ancien corps (jusqu'au 27/11/2026), garde pour memoire : il ne lisait pas les assets d'un APK.
	//	{
	//		std::ifstream f(path);
	//		if (!f.good()) {
	//			logger.Info("[NkFontAtlas] Fichier introuvable:{0}\n", path);
	//			return nullptr;
	//		}
	//	}
	//	FILE *f = fopen(path, "rb");
	//	if (!f)
	//		return nullptr;
	//	fseek(f, 0, SEEK_END);
	//	long sz = ftell(f);
	//	fseek(f, 0, SEEK_SET);
	//	if (sz <= 0) {
	//		fclose(f);
	//		return nullptr;
	//	}
	//	nkft_uint8 *d = (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)sz);
	//	if (!d) {
	//		fclose(f);
	//		return nullptr;
	//	}
	//	if ((long)fread(d, 1, (nkft_size)sz, f) != sz) {
	//		fclose(f);
	//		nkentseu::memory::NkFree(d);
	//		return nullptr;
	//	}
	//	fclose(f);
	//	logger.Info("[NkFontAtlas] TTF lu:{0}({1}o)\n", path, sz);
	//	return AddFontFromMemoryOwned(d, (nkft_size)sz, sp, cfg);

	NkFont *NkFontAtlas::AddFontFromMemory(const nkft_uint8 *d, nkft_size ds, nkft_float32 sp,
										   const NkFontConfig *cfg) {
		nkft_uint8 *c = (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)ds);
		if (!c)
			return nullptr;
		memcpy(c, d, ds);
		return AddFontFromMemoryOwned(c, ds, sp, cfg);
	}

	NkFont *NkFontAtlas::AddFontFromMemoryOwned(nkft_uint8 *d, nkft_size ds, nkft_float32 sp,
												const NkFontConfig *inCfg) {
		if (fontCount >= NK_FONT_ATLAS_MAX_FONTS) {
			logger.Info("[NkFontAtlas] Limite atteinte\n");
			return nullptr;
		}

		NkFontConfig &cfg = configs[fontCount];

		// (13/10) Sans configuration, l'emplacement recoit les VALEURS PAR DEFAUT, pas ce qu'il contenait :
		// apres Clear(), il gardait le reglage de la police d'avant (multiplicateur, avance maximale, repli).
		// Avant : `if (inCfg) cfg = *inCfg;`
		cfg = inCfg ? *inCfg : NkFontConfig();
		cfg.fontData = d;
		cfg.fontDataSize = ds;
		cfg.fontDataOwned = true;
		cfg.sizePixels = sp;
		if (!cfg.glyphRanges)
			cfg.glyphRanges = GetGlyphRangesDefault();
		if (cfg.oversampleH < 1)
			cfg.oversampleH = 2;
		if (cfg.oversampleV < 1)
			cfg.oversampleV = 1;
		fontDataBufs[fontCount] = d;

		NkFont *font = nullptr;
		if (cfg.mergeMode && fontCount > 0) {
			for (nkft_int32 fi = (nkft_int32)fontCount - 1; fi >= 0; --fi) {
				if (!configs[fi].mergeMode && fonts[fi]) {
					font = fonts[fi];
					break;
				}
			}

			if (!font)
				font = fonts[fontCount - 1];
		} else {
			font = nkentseu::memory::NkGetDefaultAllocator().New<NkFont>();
			font->containerAtlas = this;
			font->config = cfg;
		}

		fonts[fontCount] = font;
		++fontCount;
		texReady = false;
		return font;
	}

	nkft_int32 NkFontAtlas::AddCustomRect(nkft_uint16 w, nkft_uint16 h) {
		if (customRectCount >= NK_FONT_ATLAS_MAX_CUSTOM_RECTS)
			return -1;
		auto &r = customRects[customRectCount];
		r.width = w;
		r.height = h;
		r.isPacked = false;
		texReady = false;
		return (nkft_int32)customRectCount++;
	}

	const NkFontAtlasCustomRect *NkFontAtlas::GetCustomRect(nkft_int32 idx) const {
		if (idx < 0 || (nkft_uint32)idx >= customRectCount)
			return nullptr;
		return &customRects[idx];
	}

	// ============================================================
	// Build() — avec stockage du NkFontFaceInfo dans NkFont
	// ============================================================

	bool NkFontAtlas::Build() {
		if (fontCount == 0) {
			logger.Info("[NkFontAtlas] Build():aucune fonte\n");
			return false;
		}

		threading::NkScopedLock<threading::NkRecursiveMutex> lock(
			nkfont::NkFontLock()); // tampons statiques : un fil a la fois
		ClearTexData();

		static nkfont::NkFontFaceInfo faceInfos[NK_FONT_ATLAS_MAX_FONTS];
		static nkft_float32 scales[NK_FONT_ATLAS_MAX_FONTS];
		static nkfont::NkVerticalSnapping snappings[NK_FONT_ATLAS_MAX_FONTS]; //
		static const nkfont::NkVerticalSnapping *snappingOf[NK_FONT_ATLAS_MAX_FONTS];

		// Libère les anciens buffers WOFF si nécessaire
		for (nkft_uint32 i = 0; i < NK_FONT_ATLAS_MAX_FONTS; ++i) {
			nkfont::NkFreeFontFace(&faceInfos[i]);
		}

		nkft_uint32 fontForConfig[NK_FONT_ATLAS_MAX_FONTS];
		{
			nkft_uint32 last = 0;
			for (nkft_uint32 i = 0; i < fontCount; ++i) {
				if (!configs[i].mergeMode)
					last = i;
				fontForConfig[i] = last;
			}
		}

		for (nkft_uint32 i = 0; i < fontCount; ++i) {
			const NkFontConfig &cfg = configs[i];
			if (!cfg.fontData || !cfg.fontDataSize) {
				logger.Info("[NkFontAtlas] Config{0} sans donnees\n", i);
				return false;
			}

			if (!nkfont::NkInitFontFace(&faceInfos[i], cfg.fontData, cfg.fontDataSize, cfg.fontIndex)) {
				logger.Info("[NkFontAtlas] InitFontFace echec config{0}\n", i);
				return false;
			}

			scales[i] = nkfont::NkScaleForPixelHeight(&faceInfos[i], cfg.sizePixels);

			// (27/11/2026) Le calage vertical de cette configuration (NkFontConfig::verticalSnapping) :
			// nul sans l'option, avec un contour ou en SDF (le contour se dilate sur la forme d'origine).
			snappingOf[i] = nullptr;
			const bool stems = cfg.stemSnapping && cfg.oversampleH == 1 && !cfg.subpixelH; // (les hampes : au pixel)
			if ((cfg.verticalSnapping || stems) && cfg.contourPx <= 0.f && !sdfMode &&
				nkfont::NkPrepareVerticalSnapping(&faceInfos[i],
												  scales[i] * (nkft_float32)(cfg.oversampleV < 1 ? 1 : cfg.oversampleV),
												  &snappings[i])) {
				if (!cfg.verticalSnapping) {
					snappings[i].n = 0; // les hampes seules : y d'origine
				}

				snappings[i].stems = stems;
				snappingOf[i] = &snappings[i];
			}

			if (!cfg.mergeMode) {
				NkFont *font = fonts[i];
				if (!font)
					continue;
				nkft_int32 asc, desc, lg;
				nkfont::NkGetFontVMetrics(&faceInfos[i], &asc, &desc, &lg);
				font->scale = scales[i];
				font->fontSize = cfg.sizePixels;
				font->ascent = (nkft_float32)asc * scales[i];
				font->descent = (nkft_float32)desc * scales[i];
				font->lineAdvance = (nkft_float32)(asc - desc + lg) * scales[i];

				// Stockage du faceInfo pour l'extraction des contours
				font->m_FaceInfo = &faceInfos[i];
			}
		}

		static NkPackRect packRects[NK_FONT_ATLAS_MAX_FONTS * 8192];
		static nkft_uint32 packCfgIdx[NK_FONT_ATLAS_MAX_FONTS * 8192];
		static NkFontCodepoint packCp[NK_FONT_ATLAS_MAX_FONTS * 8192];
		static NkGlyphId packGlyphId[NK_FONT_ATLAS_MAX_FONTS * 8192];
		static bool packIsSpace[NK_FONT_ATLAS_MAX_FONTS * 8192];
		nkft_uint32 totalRects = 0;
		static constexpr nkft_uint32 MAX_RECTS = NK_FONT_ATLAS_MAX_FONTS * 8192 - 1;

		// (19/11/2026) Les marges d'un glyphe, en texels : le contour par distance (contourPx, plus un pixel de rampe)
		// des deux cotes, et le filtre sous le pixel (subpixelH : oversampleH - 1 texels a droite). Zero pour une
		// configuration sans l'un ni l'autre : son atlas est celui d'avant, a l'identique.
		const auto marginX = [](const NkFontConfig &c) -> nkft_int32 {
			return c.contourPx > 0.f ? static_cast<nkft_int32>(
										   math::NkCeil((c.contourPx + 1.f) * static_cast<nkft_float32>(c.oversampleH)))
									 : 0;
		};

		const auto marginY = [](const NkFontConfig &c) -> nkft_int32 {
			return c.contourPx > 0.f ? static_cast<nkft_int32>(
										   math::NkCeil((c.contourPx + 1.f) * static_cast<nkft_float32>(c.oversampleV)))
									 : 0;
		};

		const auto filterX = [](const NkFontConfig &c) -> nkft_int32 {
			return (c.subpixelH && c.oversampleH > 1) ? c.oversampleH - 1 : 0;
		};

		for (nkft_uint32 ci = 0; ci < fontCount; ++ci) {
			const NkFontConfig &cfg = configs[ci];
			const nkfont::NkFontFaceInfo &fi = faceInfos[ci];
			nkft_float32 sc = scales[ci];
			const nkft_int32 mx = marginX(cfg), my = marginY(cfg), fx = filterX(cfg);
			const nkft_uint32 *ranges = cfg.glyphRanges ? cfg.glyphRanges : GetGlyphRangesDefault();

			for (nkft_uint32 ri = 0; ranges[ri] && ranges[ri + 1]; ri += 2) {
				for (nkft_uint32 cp = ranges[ri]; cp <= ranges[ri + 1] && totalRects < MAX_RECTS; ++cp) {
					NkGlyphId gid = nkfont::NkFindGlyphIndex(&fi, cp);
					if (gid == 0 && cp != cfg.glyphFallback && cp != 0x0020u)
						continue;
					nkft_int32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
					nkfont::NkGetGlyphBitmapBoxSnapped(&fi, gid, sc * cfg.oversampleH, sc * cfg.oversampleV, 0, 0, &x0,
													   &y0, &x1, &y1, snappingOf[ci]); // nul : NkGetGlyphBitmapBox
					nkft_int32 gw = x1 - x0, gh = y1 - y0;
					bool isSpace = (gw <= 0 || gh <= 0);
					NkPackRect &r = packRects[totalRects];
					r.w = isSpace ? 1 : (gw + 1 + 2 * mx + fx);
					r.h = isSpace ? 1 : (gh + 1 + 2 * my);
					packCfgIdx[totalRects] = ci;
					packCp[totalRects] = cp;
					packGlyphId[totalRects] = gid;
					packIsSpace[totalRects] = isSpace;
					++totalRects;
				}
			}

			if (totalRects < MAX_RECTS) {
				NkGlyphId gid = nkfont::NkFindGlyphIndex(&fi, cfg.glyphFallback);
				if (gid) {
					nkft_int32 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
					nkfont::NkGetGlyphBitmapBoxSnapped(&fi, gid, sc * cfg.oversampleH, sc * cfg.oversampleV, 0, 0, &x0,
													   &y0, &x1, &y1, snappingOf[ci]); //
					nkft_int32 gw = x1 - x0, gh = y1 - y0;
					bool isSpace = (gw <= 0 || gh <= 0);
					NkPackRect &r = packRects[totalRects];
					r.w = isSpace ? 1 : gw + 1 + 2 * mx + fx;
					r.h = isSpace ? 1 : gh + cfg.oversampleV + 2 * my;
					packCfgIdx[totalRects] = ci;
					packCp[totalRects] = cfg.glyphFallback;
					packGlyphId[totalRects] = gid;
					packIsSpace[totalRects] = isSpace;
					++totalRects;
				}
			}
		}

		nkft_uint32 crs = totalRects;
		for (nkft_uint32 i = 0; i < customRectCount && totalRects < MAX_RECTS; ++i) {
			NkPackRect &r = packRects[totalRects];
			r.w = customRects[i].width;
			r.h = customRects[i].height;
			packCfgIdx[totalRects] = 0;
			packCp[totalRects] = 0;
			packGlyphId[totalRects] = 0;
			packIsSpace[totalRects] = false;
			++totalRects;
		}

		if (totalRects == 0) {
			logger.Info("[NkFontAtlas] Build():aucun glyphe\n");
			return false;
		}

		nkft_int32 atlasW = texDesiredWidth;
		if (atlasW == 0) {
			atlasW = 512;
			nkft_int32 needed = 0;
			for (nkft_uint32 i = 0; i < totalRects; ++i) {
				needed += (packRects[i].w + texGlyphPadding) * (packRects[i].h + texGlyphPadding);
			}
			while (atlasW * atlasW < needed * 2 && atlasW < 4096) {
				atlasW *= 2;
			}
		}

		nkft_int32 atlasH = atlasW;

		bool packOk = false;
		for (nkft_int32 at = 0; at < 8 && !packOk; ++at) {
			NkShelfPacker p;
			p.Init(atlasW, atlasH, texGlyphPadding);
			packOk = true;
			for (nkft_uint32 i = 0; i < totalRects; ++i) {
				packRects[i].packed = false;
				if (!p.Pack(packRects[i])) {
					packOk = false;
					break;
				}
			}

			if (!packOk) {
				if (atlasW == atlasH)
					atlasW *= 2;
				else
					atlasH = atlasW;
			}
		}

		if (!packOk) {
			logger.Info("[NkFontAtlas] Build():packing echec\n");
			return false;
		}

		if (texAdjustedHeight) { // la hauteur des rangees utilisees, au multiple de 4 : les glyphes ne bougent pas
			nkft_int32 useful = 0;
			for (nkft_uint32 i = 0; i < totalRects; ++i)
				if (packRects[i].packed && packRects[i].y + packRects[i].h > useful)
					useful = packRects[i].y + packRects[i].h;
			useful += texGlyphPadding;
			useful = (useful + 3) & ~3;
			if (useful > 0 && useful < atlasH)
				atlasH = useful;
		}

		texWidth = atlasW;
		texHeight = atlasH;
		texPixels = (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)(atlasW * atlasH));
		if (!texPixels)
			return false;
		memset(texPixels, 0, (nkft_size)(atlasW * atlasH));

		nkft_uint8 *sdfTemp = sdfMode ? (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)(atlasW * atlasH)) : nullptr;
		if (sdfMode && sdfTemp)
			memset(sdfTemp, 0, (nkft_size)(atlasW * atlasH));

		nkft_uint32 glyphsRast = 0;
		for (nkft_uint32 ri = 0; ri < crs; ++ri) {
			const NkPackRect &r = packRects[ri];
			if (!r.packed)
				continue;
			nkft_uint32 ci = packCfgIdx[ri];
			nkft_uint32 fi = fontForConfig[ci];
			const NkFontConfig &cfg = configs[ci];
			const nkfont::NkFontFaceInfo &face = faceInfos[ci];
			nkft_float32 sc = scales[ci];
			NkGlyphId gid = packGlyphId[ri];
			NkFontCodepoint cp = packCp[ri];
			bool isSpace = packIsSpace[ri];

			nkft_int32 bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
			nkfont::NkGetGlyphBitmapBoxSnapped(&face, gid, sc * cfg.oversampleH, sc * cfg.oversampleV, 0, 0, &bx0, &by0,
											   &bx1, &by1, snappingOf[ci]); // nul : NkGetGlyphBitmapBox
			nkft_int32 bw = bx1 - bx0, bh = by1 - by0;
			const nkft_int32 mx = marginX(cfg), my = marginY(cfg), fx = filterX(cfg);
			const bool widenedFrame = (mx > 0 || my > 0 || fx > 0);

			if (!isSpace && bw > 0 && bh > 0 && widenedFrame) {
				// (19/11/2026) Le cadre complet : marges du contour des deux cotes, filtre sous le pixel a droite. Le
				// glyphe se rasterise a (mx, my) dans ce cadre, puis se filtre, puis se dilate.
				nkft_int32 frameW = bw + 2 * mx + fx, frameH = bh + 2 * my;
				if (frameW > atlasW - r.x)
					frameW = atlasW - r.x;
				if (frameH > atlasH - r.y)
					frameH = atlasH - r.y;
				nkft_int32 drawW = bw < frameW - mx ? bw : frameW - mx;
				nkft_int32 drawH = bh < frameH - my ? bh : frameH - my;
				if (drawW > 0 && drawH > 0) {
					nkft_uint8 *frame = texPixels + r.y * atlasW + r.x;
					nkfont::NkMakeGlyphBitmapSnapped(&face, frame + my * atlasW + mx, drawW, drawH, atlasW,
													 sc * cfg.oversampleH, sc * cfg.oversampleV, 0, 0, gid,
													 snappingOf[ci]); //
					if (cfg.rasterizerMultiply != 1.f) {
						nkft_uint8 mt[256];
						CalcMultiplyLookup(mt, cfg.rasterizerMultiply);
						ApplyMultiplyRect(mt, texPixels, r.x + mx, r.y + my, drawW, drawH, atlasW);
					}

					if (cfg.coverageContrast > 0.f) { // la courbe et le contraste, en une table
						nkft_uint8 gt[256];
						CalcContrastCurveLookup(gt, cfg.coverageGamma, cfg.coverageContrast);
						ApplyMultiplyRect(gt, texPixels, r.x + mx, r.y + my, drawW, drawH, atlasW);
					} else if (cfg.coverageGamma > 0.f && cfg.coverageGamma != 1.f) { //
						nkft_uint8 gt[256];
						CalcGammaLookup(gt, cfg.coverageGamma);
						ApplyMultiplyRect(gt, texPixels, r.x + mx, r.y + my, drawW, drawH, atlasW);
					}

					if (fx > 0) {
						nkfont::NkFilterSubpixel(frame, frameW, frameH, atlasW, cfg.oversampleH);
					}

					if (cfg.contourPx > 0.f) {
						// Un sommet (x, y) est au texel (x sc osH - bx0 + mx, -y sc osV - by0 + my) du glyphe brut ;
						// apres le filtre, le texel i represente le pixel centre (osH - 1) / 2 texels plus a gauche :
						// le trace se decale d'autant vers la droite pour que la distance se mesure la ou le texel
						// s'affiche.
						const nkft_float32 offset =
							fx > 0 ? 0.5f * static_cast<nkft_float32>(cfg.oversampleH - 1) : 0.f;
						nkfont::NkDilateGlyph(&face, gid, sc * cfg.oversampleH, sc * cfg.oversampleV,
											  static_cast<nkft_float32>(mx - bx0) + offset,
											  static_cast<nkft_float32>(my - by0), frame, frameW, frameH, atlasW,
											  1.f / static_cast<nkft_float32>(cfg.oversampleH),
											  1.f / static_cast<nkft_float32>(cfg.oversampleV), cfg.contourPx);
					}

					++glyphsRast;
				}
			} else if (!isSpace && bw > 0 && bh > 0) {
				nkft_int32 drawW = bw;
				nkft_int32 drawH = bh;
				if (drawW > atlasW - r.x)
					drawW = atlasW - r.x;
				if (drawH > atlasH - r.y)
					drawH = atlasH - r.y;
				if (drawW <= 0 || drawH <= 0)
					continue;

				nkft_uint8 *dst = texPixels + r.y * atlasW + r.x;
				nkfont::NkMakeGlyphBitmapSnapped(&face, dst, drawW, drawH, atlasW, sc * cfg.oversampleH,
												 sc * cfg.oversampleV, 0, 0, gid,
												 snappingOf[ci]); // nul : NkMakeGlyphBitmap

				if (sdfMode && sdfTemp) {
					nkft_uint8 *sdfDst = sdfTemp + r.y * atlasW + r.x;

					// (14/10/2026) le glyphe est dans l'atlas : une ligne y fait atlasW octets, pas drawW. Sans le pas,
					// la fonction lisait et ecrivait au mauvais endroit (atlas SDF corrompu, trouve par un apprenant).
					// Banc : tests/TestAtlasSdf.cpp (s2).
					nkfont::NkMakeSDFFromBitmapStride(dst, drawW, drawH, atlasW, sdfDst, atlasW, sdfSpread);
					for (nkft_int32 row = 0; row < drawH; ++row) {
						memcpy(dst + row * atlasW, sdfDst + row * atlasW, (nkft_size)drawW);
					}
				}

				if (cfg.rasterizerMultiply != 1.f) {
					nkft_uint8 mt[256];
					CalcMultiplyLookup(mt, cfg.rasterizerMultiply);
					ApplyMultiplyRect(mt, texPixels, r.x, r.y, drawW, drawH, atlasW);
				}

				if (cfg.coverageContrast > 0.f) { // la courbe et le contraste, en une table
					nkft_uint8 gt[256];
					CalcContrastCurveLookup(gt, cfg.coverageGamma, cfg.coverageContrast);
					ApplyMultiplyRect(gt, texPixels, r.x, r.y, drawW, drawH, atlasW);
				} else if (cfg.coverageGamma > 0.f && cfg.coverageGamma != 1.f) { // la courbe de couverture
					nkft_uint8 gt[256];
					CalcGammaLookup(gt, cfg.coverageGamma);
					ApplyMultiplyRect(gt, texPixels, r.x, r.y, drawW, drawH, atlasW);
				}

				++glyphsRast;
			}

			nkft_int32 advW = 0;
			nkfont::NkGetGlyphHMetrics(&face, gid, &advW, nullptr);
			nkft_float32 advX = (nkft_float32)advW * sc;
			if (advX < cfg.glyphMinAdvanceX)
				advX = cfg.glyphMinAdvanceX;
			if (advX > cfg.glyphMaxAdvanceX)
				advX = cfg.glyphMaxAdvanceX;
			if (cfg.pixelSnapH)
				advX = (nkft_float32)(nkft_int32)(advX + 0.5f);
			// (27/11/2026) Avec les HAMPES, l'avance aussi est ENTIERE (ce que fait Windows : les avances
			// calees). Sans elle, la plume fractionnaire se cale au pixel glyphe par glyphe, les fûts se calent dans
			// le glyphe : les deux arrondis s'ajoutent et l'espace entre deux lettres varie de deux pixels (capture
			// 01 d'un agent : « Zo ne », « Ot her » a 70 %).
			else if (snappingOf[ci] && snappingOf[ci]->stems)
				advX = (nkft_float32)(nkft_int32)(advX + 0.5f);
			advX += cfg.glyphExtraSpacing;

			NkFont *font = fonts[fi];
			if (!font)
				continue;

			NkFontGlyph g;
			g.codepoint = cp;
			g.advanceX = advX;

			nkft_float32 osH = (nkft_float32)cfg.oversampleH;
			nkft_float32 osV = (nkft_float32)cfg.oversampleV;
			g.x0 = (nkft_float32)bx0 / osH + cfg.glyphOffset.x;
			g.y0 = (nkft_float32)by0 / osV + cfg.glyphOffset.y;
			g.x1 = (nkft_float32)bx1 / osH + cfg.glyphOffset.x;
			g.y1 = (nkft_float32)by1 / osV + cfg.glyphOffset.y;

			g.u0 = (nkft_float32)r.x / (nkft_float32)atlasW;
			g.v0 = (nkft_float32)r.y / (nkft_float32)atlasH;
			g.u1 = (nkft_float32)(r.x + (isSpace ? 0 : bw)) / (nkft_float32)atlasW;
			g.v1 = (nkft_float32)(r.y + (isSpace ? 0 : bh)) / (nkft_float32)atlasH;
			g.visible = (!isSpace && bw > 0 && bh > 0);

			if (!isSpace && widenedFrame) {
				// (19/11/2026) Le quad couvre le cadre complet. Avec le filtre sous le pixel, il se decale de
				// -(osH - 1) / (2 osH) pixel (NkFilterSubpixel) et garde ses texels entiers : un texel = 1/osH pixel.
				const nkft_int32 frameW = bw + 2 * mx + fx, frameH = bh + 2 * my;
				const nkft_float32 offset = fx > 0 ? -0.5f * (osH - 1.f) / osH : 0.f;
				g.x0 = (nkft_float32)(bx0 - mx) / osH + offset + cfg.glyphOffset.x;
				g.x1 = g.x0 + (nkft_float32)frameW / osH;
				g.y0 = (nkft_float32)(by0 - my) / osV + cfg.glyphOffset.y;
				g.y1 = g.y0 + (nkft_float32)frameH / osV;
				g.u1 = (nkft_float32)(r.x + frameW) / (nkft_float32)atlasW;
				g.v1 = (nkft_float32)(r.y + frameH) / (nkft_float32)atlasH;
			}

			if (!isSpace && cfg.oversampleH > 1 && fx == 0) {
				nkft_float32 hpx = 0.5f / (nkft_float32)atlasW;
				g.u0 += hpx;
				g.u1 -= hpx;
				// (23/12/2026) LE QUAD FAIT UN NOMBRE ENTIER DE PIXELS DE LARGE. Suréchantillonné, un
				// glyphe de bw texels fait bw / oversampleH pixels : la moitié d'un pixel quand bw est impair. Le bord
				// gauche se cale au pixel (NkGuiPixelSnap) : le bord DROIT tombe alors sur le CENTRE d'un pixel, et la
				// regle des GPU (centre sur un bord droit : non couvert) jette ce demi-pixel, qui porte l'encre du
				// dernier texel. Le DX11 le gardait par son multi-echantillonnage (MSAA 4x : la moitie des
				// echantillons) ; le dorsal logiciel, sans MSAA, le jetait : la hampe du « d » d'Inter y vit, et dans
				// TAIM `--backend=software` chaque « d » se dessinait en « c ». Le quad s'allonge donc jusqu'au pixel
				// entier suivant, dans la marge transparente de l'atlas (texGlyphPadding >= 1 : au plus 0,5 pixel, soit
				// un texel), la correspondance texel / pixel inchangee. Banc : NKCanvas_Tests,
				// test_software_glyphs.cpp.
				const nkft_float32 width = g.x1 - g.x0;
				const nkft_float32 whole = math::NkCeil(width - 1e-4f);
				if (texGlyphPadding >= 1 && width > 0.f && whole > width + 1e-4f && !NkFontMutationQuadHalf()) {
					g.u1 += (whole - width) * (g.u1 - g.u0) / width;
					g.x1 = g.x0 + whole;
				}
			}

			if (!isSpace && cfg.oversampleV > 1) {
				nkft_float32 hpy = 0.5f / (nkft_float32)atlasH;
				g.v0 += hpy;
				g.v1 -= hpy;
			}

			font->AddGlyph(g);
		}

		// Compter ce qui a REELLEMENT ete ecrit dans l'atlas, et non le nombre
		// de glyphes traites.
		//
		// Les deux ne disent pas la meme chose : sur HarmonyOS, l'atlas ressort
		// entierement a zero alors que la rasterisation annonce son travail fait.
		// Un atlas vide rend tout le texte invisible — une interface complete se
		// reduit alors a des silhouettes sur fond sombre, sans qu'aucune erreur
		// ne soit signalee nulle part.
		{
			nkft_uint32 nonZero = 0;
			const nkft_int32 total = atlasW * atlasH;
			for (nkft_int32 i = 0; i < total; i += 97) { // pas premier : balayage reparti
				if (texPixels[i] != 0) {
					++nonZero;
				}
			}

			logger.Info("[NkFontAtlas] Build():{0} glyphes rasterises, atlas {1}x{2}, {3} points non nuls\n",
						glyphsRast, atlasW, atlasH, nonZero);
		}

		if (sdfTemp)
			nkentseu::memory::NkFree(sdfTemp);

		for (nkft_uint32 i = 0; i < customRectCount; ++i) {
			nkft_uint32 ri = crs + i;
			if (ri >= totalRects || !packRects[ri].packed)
				continue;
			const NkPackRect &r = packRects[ri];
			customRects[i].x = (nkft_uint16)r.x;
			customRects[i].y = (nkft_uint16)r.y;
			customRects[i].u0 = (nkft_float32)r.x / (nkft_float32)atlasW;
			customRects[i].v0 = (nkft_float32)r.y / (nkft_float32)atlasH;
			customRects[i].u1 = (nkft_float32)(r.x + r.w) / (nkft_float32)atlasW;
			customRects[i].v1 = (nkft_float32)(r.y + r.h) / (nkft_float32)atlasH;
			customRects[i].isPacked = true;
		}

		for (nkft_uint32 fi = 0; fi < fontCount; ++fi) {
			NkFont *font = fonts[fi];
			if (!font)
				continue;
			if (font->glyphCount == 0) {
				logger.Info("[NkFontAtlas] Font{0}:0 glyphes\n", fi);
				continue;
			}

			// (13/10) LA TABLE D'ABORD : FindGlyphNoFallback lit `indexLookup`, que BuildLookupTable remplit.
			// Appelee APRES la recherche du repli, elle laissait `fallbackGlyph` nul pour TOUTE police :
			// `glyphFallback` n'etait jamais honore, seul le '?' ecrit en dur dans FindGlyph tenait.
			font->BuildLookupTable();

			// Une police FUSIONNEE (mergeMode) partage le NkFont de sa base : le repli est celui de la BASE,
			// deja pose a son tour de boucle. La configuration fusionnee ne le remplace pas.
			if (configs[fi].mergeMode && font->fallbackGlyph)
				continue;
			NkFontCodepoint fb = configs[fi].glyphFallback;
			font->fallbackGlyph = font->FindGlyphNoFallback(fb);
			if (!font->fallbackGlyph && fb != 0x003Fu) {
				font->fallbackGlyph = font->FindGlyphNoFallback(0x003Fu);
			}

			if (font->fallbackGlyph) {
				font->fallbackAdvanceX = font->fallbackGlyph->advanceX;
			}

			// font->BuildLookupTable();  -- deplacee AVANT la recherche du repli (13/10), voir plus haut.
		}

		texReady = true;
		return true;
	}

	// ============================================================
	// GetTexData (inchangé)
	// ============================================================

	void NkFontAtlas::GetTexDataAsAlpha8(nkft_uint8 **op, nkft_int32 *ow, nkft_int32 *oh, nkft_int32 *ob) {
		if (!texReady || !texPixels) {
			if (op)
				*op = nullptr;
			if (ow)
				*ow = 0;
			if (oh)
				*oh = 0;
			if (ob)
				*ob = 0;
			return;
		}

		if (op)
			*op = texPixels;
		if (ow)
			*ow = texWidth;
		if (oh)
			*oh = texHeight;
		if (ob)
			*ob = 1;
	}

	void NkFontAtlas::GetTexDataAsRGBA32(nkft_uint8 **op, nkft_int32 *ow, nkft_int32 *oh, nkft_int32 *ob) {
		if (!texPixels) {
			if (op)
				*op = nullptr;
			return;
		}

		if (!mTexPixelsRGBA) {
			mTexPixelsRGBA = (nkft_uint8 *)nkentseu::memory::NkAlloc((nk_size)(texWidth * texHeight * 4));
			if (!mTexPixelsRGBA) {
				if (op)
					*op = nullptr;
				return;
			}

			const nkft_uint8 *src = texPixels;
			nkft_uint8 *dst = mTexPixelsRGBA;
			for (nkft_int32 i = 0; i < texWidth * texHeight; ++i) {
				nkft_uint8 a = *src++;
				*dst++ = 255;
				*dst++ = 255;
				*dst++ = 255;
				*dst++ = a;
			}
		}

		if (op)
			*op = mTexPixelsRGBA;
		if (ow)
			*ow = texWidth;
		if (oh)
			*oh = texHeight;
		if (ob)
			*ob = 4;
	}

	// ============================================================
	// NkFont (constructeur, méthodes existantes inchangées)
	// ============================================================

	NkFont::NkFont() {
		glyphCount = 0;
		sortedCount = 0;
		fallbackGlyph = nullptr;
		fallbackAdvanceX = 0;
		memset(indexLookup, 0xFF, sizeof(indexLookup));
		memset(glyphSortedCodepoints, 0, sizeof(glyphSortedCodepoints));
		memset(glyphSortedIndices, 0, sizeof(glyphSortedIndices));
	}

	void NkFont::AddGlyph(const NkFontGlyph &g) {
		if (glyphCount >= NK_FONT_MAX_GLYPHS)
			return;
		// Anti-doublon (fallback de police) : si ce codepoint existe deja, on GARDE
		// le 1er (la police primaire est rasterisee avant les polices de repli) ->
		// pas de melange de design pour les glyphes communs (ex. 'A').
		for (nkft_uint32 i = 0; i < sortedCount; ++i) {
			if (glyphSortedCodepoints[i] == g.codepoint)
				return;
			if (glyphSortedCodepoints[i] > g.codepoint)
				break; // tri croissant -> absent
		}

		glyphs[glyphCount] = g;
		AddGlyphSorted(g);
		++glyphCount;
	}

	void NkFont::AddGlyphSorted(const NkFontGlyph &g) {
		if (sortedCount >= NK_FONT_MAX_GLYPHS)
			return;
		NkFontCodepoint cp = g.codepoint;
		nkft_uint16 idx = (nkft_uint16)glyphCount;
		nkft_uint32 pos = sortedCount;
		for (nkft_uint32 i = 0; i < sortedCount; ++i) {
			if (glyphSortedCodepoints[i] > cp) {
				pos = i;
				break;
			}
		}

		for (nkft_uint32 i = sortedCount; i > pos; --i) {
			glyphSortedCodepoints[i] = glyphSortedCodepoints[i - 1];
			glyphSortedIndices[i] = glyphSortedIndices[i - 1];
		}

		glyphSortedCodepoints[pos] = cp;
		glyphSortedIndices[pos] = idx;
		++sortedCount;
	}

	void NkFont::BuildLookupTable() {
		memset(indexLookup, 0xFF, sizeof(indexLookup));
		for (nkft_uint32 i = 0; i < glyphCount; ++i) {
			NkFontCodepoint cp = glyphs[i].codepoint;
			if (cp < NK_FONT_INDEX_SIZE) {
				indexLookup[cp] = (nkft_uint16)i;
			}
		}
	}

	nkft_int32 NkFont::FindGlyphIndex(NkFontCodepoint c) const {
		if (c < NK_FONT_INDEX_SIZE) {
			nkft_uint16 idx = indexLookup[c];
			return (idx != 0xFFFF) ? (nkft_int32)idx : -1;
		}

		nkft_uint32 lo = 0, hi = sortedCount;
		while (lo < hi) {
			nkft_uint32 mid = (lo + hi) >> 1;
			if (glyphSortedCodepoints[mid] < c) {
				lo = mid + 1;
			} else if (glyphSortedCodepoints[mid] > c) {
				hi = mid;
			} else {
				return (nkft_int32)glyphSortedIndices[mid];
			}
		}

		return -1;
	}

	const NkFontGlyph *NkFont::FindGlyph(NkFontCodepoint c) const {
		nkft_int32 idx = FindGlyphIndex(c);
		if (idx >= 0)
			return &glyphs[idx];
		if (fallbackGlyph)
			return fallbackGlyph;
		idx = FindGlyphIndex(0x003F);
		return (idx >= 0) ? &glyphs[idx] : nullptr;
	}

	const NkFontGlyph *NkFont::FindGlyphNoFallback(NkFontCodepoint c) const {
		nkft_int32 i = FindGlyphIndex(c);
		return (i >= 0) ? &glyphs[i] : nullptr;
	}

	nkft_float32 NkFont::CalcTextSizeX(const char *text, const char *textEnd) const {
		nkft_float32 w = 0;
		const char *p = text;
		while (p < textEnd || (!textEnd && *p)) {
			NkFontCodepoint cp = DecodeUTF8(&p, textEnd);
			if (!cp)
				break;
			const NkFontGlyph *g = FindGlyph(cp);
			w += g ? g->advanceX : fallbackAdvanceX;
		}

		return w;
	}

	NkFontCodepoint NkFont::DecodeUTF8(const char **t, const char *e) {
		return NkFontDecodeUTF8(t, e);
	}

	// (07/11/2026) LE DECODAGE S'ARRETE AU TERMINATEUR ET A LA BORNE. Rodolf : « le text dans quel image choisir
	// clignote ». La cause : l'ancien decodage (garde plus bas, sous #if 0) ne regardait pas les octets de suite. Sur
	// une chaine coupee au milieu d'un caractere (« R\xC3 » puis le zero), sans borne, il prenait le ZERO pour la suite
	// de « é », avancait APRES le terminateur et continuait dans la memoire du tas : une lecture hors limites, et une
	// largeur au hasard d'une image a l'autre. Il avalait aussi l'octet qui suit un premier octet orphelin (« \xC3A »
	// perdait le A). Desormais : chaque octet de suite est lu SEULEMENT si le precedent en etait un (jamais apres un
	// zero, jamais a partir de `end`) ; une suite tronquee ou invalide rend U+FFFD et le curseur s'arrete sur l'octet
	// fautif (le zero, la borne, ou le caractere qui reprend) ; les formes trop longues, les demi-codets (D800-DFFF) et
	// ce qui depasse U+10FFFF rendent U+FFFD. Banc : tests/TestUtf8Decoding.cpp (NKFont_Tests), son negatif dans le
	// meme binaire.
	NkFontCodepoint NkFontDecodeUTF8(const char **str, const char *end) {
		if (!str)
			return 0;
		const nkft_uint8 *s = (const nkft_uint8 *)*str;
		const nkft_uint8 *e = (const nkft_uint8 *)end;
		if (!s || (e && s >= e) || !*s)
			return 0;
		const nkft_uint8 b0 = *s;
		if (b0 < 0x80) {
			*str = (const char *)(s + 1);
			return b0;
		}

		nkft_int32 n = 0;
		NkFontCodepoint cp = 0, minimum = 0;
		if (b0 >= 0xC2 && b0 <= 0xDF) {
			n = 2;
			cp = b0 & 0x1F;
			minimum = 0x80;
		} else if ((b0 & 0xF0) == 0xE0) {
			n = 3;
			cp = b0 & 0x0F;
			minimum = 0x800;
		} else if (b0 >= 0xF0 && b0 <= 0xF4) {
			n = 4;
			cp = b0 & 0x07;
			minimum = 0x10000;
		} else { // un octet de suite isole, C0, C1, F5..FF : jamais un debut de caractere
			*str = (const char *)(s + 1);
			return NKFONT_CODEPOINT_REPLACEMENT;
		}

		for (nkft_int32 k = 1; k < n; ++k) {
			// la borne AVANT la lecture ; un zero (le terminateur) n'est pas un octet de suite : on s'arrete dessus
			if ((e && s + k >= e) || (s[k] & 0xC0) != 0x80) {
				*str = (const char *)(s + k);
				return NKFONT_CODEPOINT_REPLACEMENT;
			}

			cp = (cp << 6) | (NkFontCodepoint)(s[k] & 0x3F);
		}

		*str = (const char *)(s + n);
		if (cp < minimum || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
			return NKFONT_CODEPOINT_REPLACEMENT;
		return cp;
	}

#if 0 // (07/11/2026) L'ANCIEN DECODAGE, garde pour memoire : il lisait apres le terminateur (voir l'en-tete ci-dessus).
	NkFontCodepoint NkFontDecodeUTF8(const char **str, const char *end) {
		const nkft_uint8 *s = (const nkft_uint8 *)*str;
		const nkft_uint8 *e = (const nkft_uint8 *)end;
		if (!s || (e && s >= e) || !*s)
			return 0;

		NkFontCodepoint cp;
		nkft_uint8 b0 = *s;

		if (b0 < 0x80) {
			cp = b0;
			*str = (const char *)(s + 1);
			return cp;
		} else if ((b0 & 0xE0) == 0xC0) {
			if (e && s + 2 > e) {
				++*str;
				return NKFONT_CODEPOINT_REPLACEMENT;
			}

			cp = ((nkft_uint32)(b0 & 0x1F) << 6) | (s[1] & 0x3F);
			*str = (const char *)(s + 2);
		} else if ((b0 & 0xF0) == 0xE0) {
			if (e && s + 3 > e) {
				++*str;
				return NKFONT_CODEPOINT_REPLACEMENT;
			}

			cp = ((nkft_uint32)(b0 & 0x0F) << 12) | ((nkft_uint32)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
			*str = (const char *)(s + 3);
		} else if ((b0 & 0xF8) == 0xF0) {
			if (e && s + 4 > e) {
				++*str;
				return NKFONT_CODEPOINT_REPLACEMENT;
			}

			cp = ((nkft_uint32)(b0 & 0x07) << 18) | ((nkft_uint32)(s[1] & 0x3F) << 12) |
				 ((nkft_uint32)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
			*str = (const char *)(s + 4);
		} else {
			++*str;
			return NKFONT_CODEPOINT_REPLACEMENT;
		}

		return cp;
	}
#endif

	nkft_int32 NkFontEncodeUTF8(NkFontCodepoint c, char *out, nkft_int32 sz) {
		if (c < 0x80 && sz >= 1) {
			out[0] = (char)c;
			return 1;
		} else if (c < 0x800 && sz >= 2) {
			out[0] = (char)(0xC0 | (c >> 6));
			out[1] = (char)(0x80 | (c & 0x3F));
			return 2;
		} else if (c < 0x10000 && sz >= 3) {
			out[0] = (char)(0xE0 | (c >> 12));
			out[1] = (char)(0x80 | ((c >> 6) & 0x3F));
			out[2] = (char)(0x80 | (c & 0x3F));
			return 3;
		} else if (c < 0x110000 && sz >= 4) {
			out[0] = (char)(0xF0 | (c >> 18));
			out[1] = (char)(0x80 | ((c >> 12) & 0x3F));
			out[2] = (char)(0x80 | ((c >> 6) & 0x3F));
			out[3] = (char)(0x80 | (c & 0x3F));
			return 4;
		}

		return 0;
	}

	// ============================================================
	// GetGlyphOutline — IMPLÉMENTATION COMPLÈTE ET ROBUSTE
	// ============================================================
	bool NkFont::GetGlyphOutlinePoints(NkFontCodepoint cp, NkVector<NkFontOutlineVertex> &outVertices) const {
		outVertices.Clear();
		if (!containerAtlas || !m_FaceInfo)
			return false;

		NkGlyphId gid = nkfont::NkFindGlyphIndex(m_FaceInfo, cp);
		if (gid == 0)
			return false;

		// Récupération des courbes du glyphe
		nkfont::NkFontVertexBuffer vb;
		if (!nkfont::NkGetGlyphShape(m_FaceInfo, gid, &vb))
			return false;

		// Appliquer l'échelle et le flip Y (car les contours sont en coordonnées TrueType Y-up)
		// On applique la même transformation que dans le rastériseur.
		const float sx = scale;
		const float sy = scale;
		const float ox = 0.0f; // offset X (on peut utiliser les métriques si besoin)
		const float oy = 0.0f; // offset Y

		// Reconstruction des contours à partir des vertices
		NkVector<NkVector<NkVec2f>> outlines;
		NkVector<NkVec2f> currentContour;
		bool started = false;
		const float flatness_sq = 0.35f * 0.35f; // tolérance d'aplatissement

		for (nkft_uint32 i = 0; i < vb.count; ++i) {
			const nkfont::NkFontVertex &v = vb.verts[i];

			// Transformation : flip Y (car TrueType a Y vers le haut, l'écran a Y vers le bas)
			NkVec2f pt(v.x * sx + ox, -v.y * sy + oy);

			switch (v.type) {
				case nkfont::NK_FONT_VERTEX_MOVE:
					if (started && currentContour.Size() > 0) {
						outlines.PushBack(currentContour);
						currentContour.Clear();
					}

					started = true;
					currentContour.PushBack(pt);
					break;

				case nkfont::NK_FONT_VERTEX_LINE:
					currentContour.PushBack(pt);
					break;

				case nkfont::NK_FONT_VERTEX_CURVE: {
					NkVec2f ctrl(v.cx * sx + ox, -v.cy * sy + oy);
					NkVector<NkVec2f> tmp;
					FlattenQuadratic(currentContour.Back(), ctrl, pt, flatness_sq, 0, tmp);
					for (const auto &p : tmp)
						currentContour.PushBack(p);
					break;
				}

				case nkfont::NK_FONT_VERTEX_CUBIC: {
					NkVec2f c0(v.cx * sx + ox, -v.cy * sy + oy);
					NkVec2f c1(v.cx1 * sx + ox, -v.cy1 * sy + oy);
					NkVector<NkVec2f> tmp;
					FlattenCubic(currentContour.Back(), c0, c1, pt, flatness_sq, 0, tmp);
					for (const auto &p : tmp)
						currentContour.PushBack(p);
					break;
				}
			}
		}

		if (started && currentContour.Size() > 0) {
			outlines.PushBack(currentContour);
		}

		// Convertir les contours en sommets plats avec marqueur de fin de contour
		for (const auto &contour : outlines) {
			for (size_t i = 0; i < contour.Size(); ++i) {
				NkFontOutlineVertex vtx;
				vtx.x = contour[i].x;
				vtx.y = contour[i].y;
				vtx.isEndOfContour = (i == contour.Size() - 1);
				outVertices.PushBack(vtx);
			}
		}

		return outVertices.Size() > 0;
	}

} // namespace nkentseu

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
// Tous droits réservés.
// ============================================================