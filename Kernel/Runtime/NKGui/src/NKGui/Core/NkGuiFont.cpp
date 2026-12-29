// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkGuiFont.cpp — chargement police + atlas (Phase 3).
// =============================================================================
#include "NKGui/Core/NkGuiFont.h"
#include "NKPlatform/NkEnv.h"	  // (21/10) env::GetEnvVar : la contre-epreuve des cadres
#include "NKCore/Text/NkOutput.h" // (26/10) NkPrintfOutput, pas printf (garde std)
#include <cstdio>
#include <cstring>

namespace nkentseu {
	namespace nkgui {

		// Plage de glyphes ETENDUE (au-dela du Latin-1) pour l'Unicode courant :
		// Latin etendu, ponctuation generale, fleches, box-drawing, blocs, formes
		// geometriques. L'atlas saute les glyphes absents de la police.
		static const uint32 *NkGlyphRanges() noexcept {
			static const uint32 kRanges[] = {0x0020, 0x00FF, // Latin + Latin-1
											 0x0100, 0x024F, // Latin etendu-A/B
											 0x0250, 0x02AF, // API (phonetique)
											 0x0300, 0x036F, // diacritiques
											 0x0370, 0x03FF, // grec
											 0x0400, 0x04FF, // cyrillique
											 0x2000, 0x206F, // ponctuation generale (tirets, guillemets, puces...)
											 0x2070, 0x209F, // exposants / indices
											 0x20A0, 0x20CF, // symboles monetaires (€, £, ¥...)
											 0x2100, 0x214F, // symboles type-lettre (™, №, Ω...)
											 0x2150, 0x218F, // formes numeriques (fractions, chiffres romains)
											 0x2190, 0x21FF, // fleches
											 0x2200, 0x22FF, // operateurs mathematiques
											 0x2300, 0x23FF, // technique divers (symboles, fleches retour...)
											 0x2460, 0x24FF, // alphanumeriques encercles (①, Ⓐ...)
											 0x2500, 0x257F, // box-drawing
											 0x2580, 0x259F, // blocs
											 0x25A0, 0x25FF, // formes geometriques
											 0x2600, 0x26FF, // symboles divers (☀, ⚠, ★...)
											 0x2700, 0x27BF, // dingbats (✓, ✗, ✔, ✦...)
											 0x2B00, 0x2BFF, // fleches & symboles divers
											 0xFB00, 0xFB06, // ligatures latines (ﬀ, ﬁ, ﬂ...)
											 0};
			return kRanges;
		}

		// Plages couvertes par la police de REPLI « broad » (large couverture).
		static const uint32 *NkBroadRanges() noexcept {
			static const uint32 r[] = {
				0x0020, 0x024F, 0x0250, 0x02FF, 0x0300, 0x036F, // Latin, API, diacritiques
				0x0370, 0x052F, 0x0590, 0x05FF, 0x0600, 0x06FF, // grec, cyrillique, hebreu, arabe
				0x1E00, 0x1EFF, 0x1F00, 0x1FFF,					// latin etendu add., grec etendu
				0x2000, 0x2BFF, 0xFB00, 0xFB4F, 0};
			return r;
		}

		static const uint32 *NkCjkRanges() noexcept {
			static const uint32 r[] = {
				0x2E80, 0x2EFF, 0x3000, 0x303F, 0x3040, 0x30FF,	  // radicaux, ponctuation, kana
				0x3100, 0x312F, 0x3130, 0x318F, 0x31A0, 0x31FF,	  // bopomofo, jamo, ext bopomofo
				0x3400, 0x4DBF, 0x4E00, 0x9FFF,					  // ext-A + unified (ideogrammes)
				0xAC00, 0xD7A3, 0xF900, 0xFAFF, 0xFF00, 0xFFEF, 0 // hangul, compat, pleine chasse
			};

			return r;
		}

		static const uint32 *NkEmojiRanges() noexcept {
			static const uint32 r[] = {
				0x2600,	 0x27BF,  0x2B00, 0x2BFF, // symboles divers, dingbats
				0x1F000, 0x1FAFF, 0				  // emoji (mahjong, pictogrammes, emoticones...)
			};

			return r;
		}

		// Chemins des polices de repli EXTERNES (poses par l'app via NkSetFallbackFontPaths).
		static char gFbBroad[600] = {}, gFbCjk[600] = {}, gFbEmoji[600] = {};

		static void NkCopyPath(char *dst, const char *src) {
			dst[0] = '\0';
			if (src) {
				usize i = 0;
				for (; src[i] && i + 1 < 600; ++i)
					dst[i] = src[i];
				dst[i] = '\0';
			}
		}

		void NkSetFallbackFontPaths(const char *broad, const char *cjk, const char *emoji) noexcept {
			NkCopyPath(gFbBroad, broad);
			NkCopyPath(gFbCjk, cjk);
			NkCopyPath(gFbEmoji, emoji);
		}

		static bool NkFileExists(const char *p) noexcept {
			if (!p || !*p)
				return false;
			std::FILE *f = std::fopen(p, "rb");
			if (f) {
				std::fclose(f);
				return true;
			}

			return false;
		}

		// ── (26/10) LES IDEOGRAMMES A LA DEMANDE (voir NkGuiFont.h) ─────────────────────
		static int32 gCjkOnDemand = -1; // -1 : pas encore lu (NK_POLICE_CJK)
		static NkGuiFont *gDeferredFonts[32] = {};

		void NkSetCjkOnDemand(bool aTheRequest) noexcept {
			gCjkOnDemand = aTheRequest ? 1 : 0;
		}

		bool NkCjkOnDemand() noexcept {
			if (gCjkOnDemand < 0) {
				const char *v = env::GetEnvVar("NK_POLICE_CJK");
				const char *imm = "immediat";
				bool immediate = v != nullptr;
				for (usize k = 0; immediate && (v[k] || imm[k]); ++k)
					immediate = v[k] == imm[k];
				gCjkOnDemand = immediate ? 0 : 1;
			}

			return gCjkOnDemand == 1;
		}

		static void NkRegisterDeferred(NkGuiFont *f) noexcept {
			for (NkGuiFont *&e : gDeferredFonts)
				if (e == f)
					return;
			for (NkGuiFont *&e : gDeferredFonts)
				if (!e) {
					e = f;
					return;
				}
		}

		NkGuiFont::~NkGuiFont() {
			for (NkGuiFont *&e : gDeferredFonts)
				if (e == this)
					e = nullptr;
		}

		static bool NkIsIdeogram(uint32 c) noexcept {
			const uint32 *r = NkCjkRanges();
			for (usize i = 0; r[i]; i += 2u)
				if (c >= r[i] && c <= r[i + 1u])
					return true;
			return false;
		}

		void NkGuiFontsReportText(const NkFont *face, const char *start, const char *end) noexcept {
			if (!face || !start)
				return;
			NkGuiFont *f = nullptr;
			for (NkGuiFont *e : gDeferredFonts)
				if (e && e->face == face && !e->cjkLoaded && !e->cjkRequest) {
					f = e;
					break;
				}
			if (!f)
				return; // la face n'attend aucun ideogramme : rien a lire
			const char *p = start;
			const char *e = end;

			if (!e) {
				e = start;
				while (*e)
					++e;
			}
			while (p < e) {
				if ((unsigned char)*p < 0xE2u) { // ASCII, latin, grec, cyrillique... : pas d'ideogramme possible
					++p;
					continue;
				}

				const NkFontCodepoint c = NkFontDecodeUTF8(&p, e);
				if (c == 0u)
					break;
				if (NkIsIdeogram((uint32)c) && !face->FindGlyphNoFallback(c)) {
					f->cjkRequest = true;
					if (env::GetEnvVar("NK_TRACE_POLICE"))
						NkPrintfOutput("[police] ideogramme U+%04X demande : l'atlas se refait a l'image suivante\n",
									   (unsigned)c);
					return;
				}
			}
		}

		uint32 NkGuiFontsApplyRequests(NkGuiUploadFont upload, void *user) noexcept {
			// `NK_POLICE_CJK=sans-repli` : la CONTRE-EPREUVE du banc (la demande n'est jamais servie : le texte
			// chinois reste en glyphes de repli)
			{
				const char *v = env::GetEnvVar("NK_POLICE_CJK");
				const char *sr = "sans-repli";
				bool without = v != nullptr;
				for (usize k = 0; without && (v[k] || sr[k]); ++k)
					without = v[k] == sr[k];
				if (without)
					return 0u;
			}

			uint32 n = 0u;
			for (NkGuiFont *f : gDeferredFonts) {
				if (!f || !f->cjkRequest || f->cjkLoaded)
					continue;
				const uint32 tex = f->texId;
				const bool ok = f->fromFile ? f->LoadFromFile(f->pathLoaded, f->sizeLoaded, f->externalFallbacks)
											: f->LoadEmbedded(f->idLoaded, f->sizeLoaded, f->externalFallbacks);
				f->texId = tex;
				if (ok && upload)
					(void)upload(f->texId, f->pixels, f->atlasW, f->atlasH, user);
				if (env::GetEnvVar("NK_TRACE_POLICE"))
					NkPrintfOutput("[police] atlas refait avec les ideogrammes : %d x %d (%s)\n", (int)f->atlasW,
								   (int)f->atlasH, ok ? "ok" : "ECHEC");
				++n;
			}

			return n;
		}

		// Fusionne les polices de repli externes presentes (merge -> comble les manquants).
		// ext=false : n'incorpore AUCUN repli externe (broad/CJK/emoji = plusieurs milliers
		// de glyphes) -> atlas MINUSCULE + build tres rapide. Reserve aux polices MONOSPACE
		// (code) : leur police embarquee couvre deja Latin-1/etendu, box-drawing, fleches...
		// (26/10) `withCjk` faux : les ideogrammes attendent d'etre demandes (NkGuiFont.h).
		static void NkMergeFallback(NkFontAtlas &atlas, float32 sizePx, bool ext, bool withCjk = true,
									const NkFontConfig *templateDoc = nullptr) noexcept {
			if (!ext)
				return;
			// (19/11/2026) un repli fusionne recoit le meme traitement que la face (sous le pixel, contour)
			const auto asTheFace = [templateDoc](NkFontConfig &c) {
				if (templateDoc) {
					c.oversampleH = templateDoc->oversampleH;
					c.subpixelH = templateDoc->subpixelH;
					c.contourPx = templateDoc->contourPx;
					c.coverageGamma = templateDoc->coverageGamma; // (scripts-22)
					c.sharp = templateDoc->sharp;
					c.verticalSnapping = templateDoc->verticalSnapping; // (scripts-23)
					c.stemSnapping = templateDoc->stemSnapping;
					c.coverageContrast = templateDoc->coverageContrast;
				}
			};

			// (21/10) LES CADRES ET LES BLOCS (U+2500-U+259F) : « ╔═╗ », « █ ». Rodolf : « l'affichage dans
			// l'assistant n'est pas correct » -- la banniere de `jenga build --verbose`, collee dans
			// l'Assistant IA de NKCode, s'y dessinait en « ? » : ni la police d'interface (Karla, Inter)
			// ni le repli « broad » (Noto Sans) n'ont ces glyphes, et le glyphe de repli de NKFont est
			// « ? ». La police monospace embarquee (DejaVu Sans Mono, celle du code et du terminal) les a
			// tous : elle les PRETE, en fusion, AVANT les replis externes (le premier glyphe gagne, et
			// l'atlas a un plafond de glyphes que les ideogrammes atteignent). Ses traits occupent toute
			// la hauteur de la ligne : les cadres se joignent. Contre-epreuve du banc de NKCode
			// (tools/banc_cadres.sh) : NK_POLICE_MUTATION=sans-cadres, l'etat d'avant.
			{
				const char *mut = env::GetEnvVar("NK_POLICE_MUTATION");
				const char *name = "sans-cadres";
				bool without = mut != nullptr;
				for (usize k = 0; without && (mut[k] || name[k]); ++k)
					without = mut[k] == name[k];
				if (!without) {
					static const uint32 kFrames[] = {0x2500, 0x259F, 0};
					NkFontConfig frames;
					frames.glyphRanges = kFrames;
					frames.mergeMode = true;
					asTheFace(frames);
					(void)NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono,
													 sizePx > 0.f ? sizePx : 16.f, &frames);
				}
			}

			auto add = [&](const char *path, const uint32 *ranges) {
				const bool present = path && path[0] && NkFileExists(path);
				if (!present) {
					if (path && path[0] && std::getenv("NK_TRACE_POLICE"))
						std::printf("[police] repli ABSENT du disque : %s\n", path);
					return;
				}

				NkFontConfig fb;
				fb.glyphRanges = ranges;
				fb.mergeMode = true;
				asTheFace(fb);
				const bool ok = atlas.AddFontFromFile(path, sizePx > 0.f ? sizePx : 16.f, &fb) != nullptr;
				if (std::getenv("NK_TRACE_POLICE"))
					std::printf("[police] repli %s : %s\n", ok ? "FUSIONNE" : "REFUSE PAR L'ATLAS", path);
			};

			add(gFbBroad, NkBroadRanges());
			if (withCjk)
				add(gFbCjk, NkCjkRanges());
			add(gFbEmoji, NkEmojiRanges());
		}

		// (19/11/2026) Les reglages que la police porte (NkGuiFont.h) : plages, position sous le pixel, contour.
		static void NkFaceSettings(const NkGuiFont &f, NkFontConfig &cfg) noexcept {
			cfg.glyphRanges = f.ranges ? f.ranges : NkGlyphRanges();
			if (f.subPixel >= 2) {
				cfg.oversampleH = f.subPixel;
				cfg.subpixelH = true;
			} else if (f.sharp) {
				cfg.oversampleH = 1; // (27/11/2026, scripts-22) un texel par pixel
				cfg.sharp = true;	 // (le detecteur de NkFontEmbedded ne le remplace pas)
			}

			cfg.contourPx = f.contourPx > 0.f ? f.contourPx : 0.f;
			cfg.coverageGamma = f.coverageGamma > 0.f ? f.coverageGamma : 1.f;
			cfg.verticalSnapping = f.verticalAlignment; // (27/11/2026, scripts-23)
			cfg.stemSnapping = f.stemAlignment;
			cfg.coverageContrast = f.coverageContrast > 0.f ? f.coverageContrast : 0.f;
		}

		bool NkGuiFont::LoadEmbedded(NkEmbeddedFontId id, float32 sizePx, bool extFallback) noexcept {
			atlas.Clear();
			face = nullptr;
			pixels = nullptr; // rechargeable
			NkFontConfig cfg;
			NkFaceSettings(*this, cfg);
			face = NkFontEmbedded::AddToAtlas(atlas, id, sizePx, &cfg);
			if (!face)
				return false;
			// (26/10) LES IDEOGRAMMES A LA DEMANDE : sans demande, l'atlas ne les porte pas ; la police s'inscrit pour
			// se refaire a l'identique quand un texte les demandera
			fromFile = false;
			idLoaded = id;
			sizeLoaded = sizePx;
			externalFallbacks = extFallback;
			const bool deferred = extFallback && gFbCjk[0] && NkCjkOnDemand() && !cjkRequest;
			cjkLoaded = extFallback && gFbCjk[0] && !deferred;
			if (deferred)
				NkRegisterDeferred(this);
			NkMergeFallback(atlas, sizePx, extFallback, !deferred, &cfg); // repli pour les glyphes manquants
			if (!atlas.Build())
				return false;
			int32 bpp = 0;
			atlas.GetTexDataAsAlpha8(&pixels, &atlasW, &atlasH, &bpp);
			dirty = (pixels != nullptr && atlasW > 0 && atlasH > 0);
			if (std::getenv("NK_TRACE_POLICE"))
				std::printf("[police] atlas %d x %d apres fusion (sans ideogrammes il tient en quelques centaines de "
							"px de cote ; avec, plusieurs milliers)\n",
							(int)atlasW, (int)atlasH);
			return dirty;
		}

		bool NkGuiFont::LoadFromFile(const char *path, float32 sizePx, bool extFallback) noexcept {
			if (!path || !*path)
				return false;
			atlas.Clear();
			face = nullptr;
			pixels = nullptr; // rechargeable
			NkFontConfig cfg;
			NkFaceSettings(*this, cfg);
			face = atlas.AddFontFromFile(path, sizePx > 0.f ? sizePx : 16.f, &cfg);
			if (!face)
				return false;
			// (26/10) les ideogrammes a la demande, comme LoadEmbedded
			if (path != pathLoaded) {
				usize i = 0;
				for (; path[i] && i + 1u < sizeof(pathLoaded); ++i)
					pathLoaded[i] = path[i];
				pathLoaded[i] = 0;
			}

			fromFile = true;
			sizeLoaded = sizePx;
			externalFallbacks = extFallback;
			const bool deferred = extFallback && gFbCjk[0] && NkCjkOnDemand() && !cjkRequest;
			cjkLoaded = extFallback && gFbCjk[0] && !deferred;
			if (deferred)
				NkRegisterDeferred(this);
			NkMergeFallback(atlas, sizePx > 0.f ? sizePx : 16.f, extFallback, !deferred, &cfg);
			if (!atlas.Build())
				return false;
			int32 bpp = 0;
			atlas.GetTexDataAsAlpha8(&pixels, &atlasW, &atlasH, &bpp);
			dirty = (pixels != nullptr && atlasW > 0 && atlasH > 0);
			return dirty;
		}

	} // namespace nkgui
} // namespace nkentseu
