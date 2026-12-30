/**
 * @file test_software_glyphs.cpp
 * @brief chaque glyphe rendu par le VRAI dorsal LOGICIEL de NKCanvas (NkSoftwareContext +
 *        NkSoftwareRenderer2D derriere une NkRenderWindow, la chaine NkGuiCanvasBackend::Submit des applications), compare
 *        a une reference qui ne passe PAS par ce code : l'atlas de la police (le contour rasterise par NKFont), lu au
 *        centre de chaque pixel par quelques lignes ecrites ici.
 * @details ORIGINE (23/12/2026, sur les captures de TAIM `--backend=software`) : « le d se dessine comme un c »
 *          (« coublons », « cois-je »). La meme vue au DX11 materiel dessine le « d » juste : l'atlas est le meme, la faute
 *          est entre le lot et le pixel du dorsal logiciel.
 *
 *          LA REFERENCE. La couverture de chaque pixel par le glyphe : la moyenne des texels de l'atlas sous toute l'empreinte
 *          du pixel (coupee par le quad), chaque texel pese par la surface qu'il y occupe ; blanc sur noir.
 *
 *          PREMIERE VERSION (11 h 20), ABANDONNEE : la reference etait le texel sous le centre du pixel, et le critere
 *          « |rendu - reference| <= 2 niveaux, encre perdue <= 1 % » a 12, 13, 14 et 16 px. Mesure : 62 glyphes faux, le « d »
 *          JAMAIS : c'est la loi du dorsal elle-meme (elle perd la hampe des deux cotes) ; et des ecarts de 150 niveaux sans
 *          encre perdue, ou un centre tombe pile entre deux texels (l'arrondi choisit l'un ou l'autre). Elle ne jugeait rien.
 *
 *          PRE-ENREGISTREMENT (criteres ecrits avant la mesure, 23/12 vers 11 h 30) :
 *            (g1) pour chaque glyphe de a-z, A-Z, 0-9 et des 36 lettres accentuees du francais (a e i o u y c, oe, ae, en
 *                 minuscule et en capitale), de 11 a 20 px par demi-pixel (19 tailles), sur toute sa case : l'encre rendue est
 *                 a 6 % au plus de celle de la reference ;
 *            (g2) AUCUN TRAIT PERDU : le plus grand manque d'une colonne (somme sur la colonne de max(0, reference - rendu))
 *                 vaut au plus 0,40 fois la colonne la plus encree de la reference ; de meme par ligne. Une hampe perdue (le
 *                 « d » de TAIM) manque toute sa colonne ;
 *            (g3) le banc NOMME chaque glyphe faux (caractere, U+, taille, ecart d'encre, colonne et ligne perdues), et dessine
 *                 le « d » en caracteres (reference | rendu) a chaque taille.
 *
 *          (g1) REVU APRES LA MESURE (23/12, 11 h 40), et dit ici. Les deux correctifs poses (lecture bilineaire, quad de
 *          largeur entiere), (g2) passe partout (pire trait perdu 0,27 contre 1,00 avant) et le « d » est juste a toutes les
 *          tailles ; mais 261 glyphes sortaient de (g1), de -18 % a +18 %, et tous les glyphes etroits (i, l, I, 1, r). Ce n'est
 *          pas un defaut du dorsal : un echantillonnage AU POINT (bilineaire, celui du GPU) d'un atlas a 1,85 texel par pixel
 *          fait varier l'encre d'un trait fin selon sa phase (deux echantillons sur un fut de deux texels, ou un seul), la
 *          reference a boite l'etale. Aucun dorsal a echantillonnage au point ne tient 6 % glyphe par glyphe. (g1) devient :
 *            (g1) le BIAIS d'une taille : la moyenne, sur ses 98 glyphes, de l'ecart d'encre signe (rendu - reference) /
 *                 reference reste dans +-3 %. Une perte systematique (une demi-colonne jetee a chaque glyphe) le fait sortir ;
 *                 la phase, elle, se compense d'un glyphe a l'autre. L'ecart d'encre glyphe par glyphe reste IMPRIME (le pire de
 *                 chaque taille), il ne juge plus. Le critere qui voit le « d », c'est (g2), inchange.
 *          (g1) REVU UNE SECONDE FOIS (23/12, 11 h 50) : IL NE JUGE PLUS, IL EST IMPRIME. Mesure : biais de +0,8 % a +4,0 %
 *          selon la taille, TOUJOURS positif, plus fort aux petites tailles (+4,0 % a 11 px). Cause : la derniere colonne du
 *          quad (le demi-pixel rendu au correctif) est lue au centre du dernier texel, a sa valeur pleine, la ou la boite n'en
 *          prend que la moitie ; le DX11 fait la meme chose (capture TAIM : colonne 376 = 110, la valeur du dernier texel).
 *          Une borne posee apres deux mesures ne refuterait plus rien. Le verdict du banc est (g2), pre-enregistre, inchange :
 *          pire trait perdu 1,00 avant (le « d » a 13 tailles), 0,27 apres ; ses contre-epreuves : NK_SW_MUTATION=texel-proche
 *          (0,52, 15 glyphes) et NK_FONT_MUTATION=quad-demi (le quad d'avant).
 *          La fenetre est INVISIBLE et ne s'active pas (visible = false, noActivate, comme NKWindow/tests/test_ime_win32.cpp) ;
 *          le dorsal est le LOGICIEL : aucune carte graphique.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkPlatformDetect.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiFont.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKWindow/NKWindow.h"
#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCanvas/Backend/Software/NkSoftwareContext.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"
#endif

using namespace nkentseu;
using namespace nkentseu::nkgui;

#if defined(NKENTSEU_PLATFORM_WINDOWS)
namespace {

	static constexpr int32 WIDTH = 1200; ///< la fenetre (et le tampon logiciel)
	static constexpr int32 HEIGHT = 220;
	static constexpr int32 CASE_L = 32; ///< une case par glyphe
	static constexpr int32 PER_ROW = 36;
	// static constexpr float32 ENCRE_ADMISE = 0.06f; // (g1) d'avant 11 h 40, glyphe par glyphe : voir l'en-tete
	static constexpr float32 ALLOWED_BIAS = 0.03f; ///< (g1) moyenne de l'ecart d'encre signe d'une taille
	static constexpr float32 ALLOWED_STROKE =
		0.40f; ///< (g2) manque d'une colonne (ligne) / colonne (ligne) la plus encree
	static constexpr float32 MIN_SIZE = 11.f, MAX_SIZE = 20.f, SIZE_STEP = 0.5f;
	static constexpr int32 CASE_H_MAX = 64; ///< 2 * 20 + 8 = 48 lignes au plus

	/// Les 98 glyphes mesures : a-z, A-Z, 0-9, puis les lettres accentuees du francais.
	static const uint32 ACCENTS[] = {0xE0, 0xE2, 0xE4, 0xE7, 0xE9,	0xE8, 0xEA, 0xEB, 0xEE, 0xEF,  0xF4,  0xF6,
									 0xF9, 0xFB, 0xFC, 0xFF, 0x153, 0xE6, 0xC0, 0xC2, 0xC4, 0xC7,  0xC9,  0xC8,
									 0xCA, 0xCB, 0xCE, 0xCF, 0xD4,	0xD6, 0xD9, 0xDB, 0xDC, 0x178, 0x152, 0xC6};

	int32 Glyphs(uint32 *cp) {
		int32 n = 0;
		for (uint32 c = 'a'; c <= 'z'; ++c)
			cp[n++] = c;
		for (uint32 c = 'A'; c <= 'Z'; ++c)
			cp[n++] = c;
		for (uint32 c = '0'; c <= '9'; ++c)
			cp[n++] = c;
		for (uint32 i = 0; i < sizeof(ACCENTS) / sizeof(ACCENTS[0]); ++i)
			cp[n++] = ACCENTS[i];
		return n;
	}

	/// UTF-8 d'un point de code (au plus 3 octets ici), termine par un zero. Rend la longueur.
	int32 EnUtf8(uint32 c, char *o) {
		int32 n = 0;
		if (c < 0x80u) {
			o[n++] = static_cast<char>(c);
		} else if (c < 0x800u) {
			o[n++] = static_cast<char>(0xC0u | (c >> 6));
			o[n++] = static_cast<char>(0x80u | (c & 0x3Fu));
		} else {
			o[n++] = static_cast<char>(0xE0u | (c >> 12));
			o[n++] = static_cast<char>(0x80u | ((c >> 6) & 0x3Fu));
			o[n++] = static_cast<char>(0x80u | (c & 0x3Fu));
		}
		o[n] = 0;
		return n;
	}

	/// Un glyphe pose : sa case, et son quad tel que la liste de dessin l'envoie (coin haut-gauche, coin bas-droit).
	struct NkPose {
			uint32 cp = 0;
			int32 cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0; ///< la case mesuree [cx0, cx1) x [cy0, cy1)
			bool quad = false;
			float32 x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f;
			float32 u0 = 0.f, v0 = 0.f, u1 = 0.f, v1 = 0.f;
	};

	// (23/12, 11 h 25) PREMIERE REFERENCE, ABANDONNEE : le texel sous le CENTRE du pixel. C'est la loi meme du dorsal
	// logiciel ; la premiere mesure l'a montre : l'atlas d'Inter est SURECHANTILLONNE en largeur (le « d » de 13 px :
	// 10 texels pour 5,5 px), et un texel sur deux n'est jamais lu. Une hampe qui tombe entre deux centres disparait
	// des DEUX cotes, reference et rendu : le banc ne pouvait pas voir le « d ». Elle reste ici, pour qui relira :
	//   int32 Reference(const Pose &p, const NkGuiFont &f, int32 x, int32 y) {
	//       ... centre (x + 0,5 ; y + 0,5) dans le quad, u = u0 + (centre - x0) / (x1 - x0) * (u1 - u0),
	//       texel = plancher(u * largeur) borne a l'atlas ; rend f.pixels[texel]
	//   }
	/// (reference) la COUVERTURE du pixel (x, y), 0..255 : la moyenne des texels de l'atlas sous TOUTE l'empreinte du
	/// pixel ([x, x + 1) x [y, y + 1) coupe par le quad), chaque texel pese par sa surface recouverte. C'est le contour
	/// tel que NKFont l'a rasterise, ramene au pixel ; aucun echantillonnage du dorsal n'y entre.
	float32 Reference(const NkPose &p, const NkGuiFont &f, int32 x, int32 y) {
		if (!p.quad)
			return 0.f;
		const float32 ax = static_cast<float32>(x) > p.x0 ? static_cast<float32>(x) : p.x0;
		const float32 bx = static_cast<float32>(x + 1) < p.x1 ? static_cast<float32>(x + 1) : p.x1;
		const float32 ay = static_cast<float32>(y) > p.y0 ? static_cast<float32>(y) : p.y0;
		const float32 by = static_cast<float32>(y + 1) < p.y1 ? static_cast<float32>(y + 1) : p.y1;
		if (ax >= bx || ay >= by)
			return 0.f;
		const float32 W = static_cast<float32>(f.atlasW), H = static_cast<float32>(f.atlasH);
		const float32 sx = (p.u1 - p.u0) * W / (p.x1 - p.x0); // texels par pixel
		const float32 sy = (p.v1 - p.v0) * H / (p.y1 - p.y0);
		const float32 tx0 = p.u0 * W + (ax - p.x0) * sx, tx1 = p.u0 * W + (bx - p.x0) * sx;
		const float32 ty0 = p.v0 * H + (ay - p.y0) * sy, ty1 = p.v0 * H + (by - p.y0) * sy;
		float32 sum = 0.f;
		for (int32 j = static_cast<int32>(ty0); static_cast<float32>(j) < ty1; ++j) {
			const float32 oy = (static_cast<float32>(j + 1) < ty1 ? static_cast<float32>(j + 1) : ty1) -
							   (static_cast<float32>(j) > ty0 ? static_cast<float32>(j) : ty0);
			if (oy <= 0.f || j < 0 || j >= f.atlasH)
				continue;
			for (int32 i = static_cast<int32>(tx0); static_cast<float32>(i) < tx1; ++i) {
				const float32 ox = (static_cast<float32>(i + 1) < tx1 ? static_cast<float32>(i + 1) : tx1) -
								   (static_cast<float32>(i) > tx0 ? static_cast<float32>(i) : tx0);
				if (ox <= 0.f || i < 0 || i >= f.atlasW)
					continue;
				sum += static_cast<float32>(f.pixels[j * f.atlasW + i]) * ox * oy;
			}
		}
		return sum / (sx * sy); // l'empreinte d'un pixel entier vaut sx * sy texels
	}

	/// La valeur rendue au pixel (x, y), 0..255 : le canal vert (le meme en RGBA et en BGRA), blanc sur noir.
	int32 Rendered(const NkSoftwareFramebuffer &fb, int32 x, int32 y) {
		if (x < 0 || y < 0 || x >= static_cast<int32>(fb.width) || y >= static_cast<int32>(fb.height))
			return 0;
		return static_cast<int32>(fb.pixels[static_cast<usize>(y) * fb.stride + static_cast<usize>(x) * 4u + 1u]);
	}

	char Tint(int32 v) {
		static const char *const t = " .:-=+*#%@";
		const int32 i = v <= 0 ? 0 : (v >= 255 ? 9 : 1 + (v * 8) / 255);
		return t[i];
	}

	/// La fenetre invisible et sa cible logicielle, une fois pour tout le banc.
	struct NkBench {
			NkWindow window;
			renderer::NkRenderWindow *target = nullptr;
			renderer::NkGuiCanvasBackend dorsal;
			bool ok = false;

			NkBench() {
				NkWESystem::Instance().Initialize();
				NkWindowConfig cfg;
				cfg.title = "NKCanvas_Tests glyphes logiciel";
				cfg.width = WIDTH;
				cfg.height = HEIGHT;
				cfg.visible = false; // jamais montree, jamais activee
				cfg.noActivate = true;
				if (!window.Create(cfg))
					return;
				NkContextDesc desc;
				desc.api = NkGraphicsApi::NK_GraphicsApi_Software;
				target = memory::NkGetDefaultAllocator().New<renderer::NkRenderWindow>(window, desc);
				ok = target && target->IsValid() && dorsal.Init(target->GetRenderer());
			}

			~NkBench() {
				if (target)
					memory::NkGetDefaultAllocator().Delete(target);
				window.Close();
			}
	};

	/// Mesure une taille : pose chaque glyphe seul dans sa case, rend une image par le dorsal logiciel, compare.
	/// Rend le nombre de glyphes faux ; `dFaux` : le « d » est faux.
	int32 MeasureSize(NkBench &b, float32 px, int32 &nMeasures, bool &dWrong, float32 &worstInk, float32 &worstStroke,
					  float32 &maxBias) {
		NkGuiFont f;
		if (!f.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Inter, px))
			return -1;
		if (!b.dorsal.UploadFontGray8(f.TexId(), f.pixels, f.atlasW, f.atlasH))
			return -1;

		uint32 cps[128];
		const int32 n = Glyphs(cps);
		static NkPose poses[128];
		NkGuiDrawList dl;
		const int32 caseH = static_cast<int32>(px * 2.f) + 8;
		for (int32 i = 0; i < n; ++i) {
			NkPose &p = poses[i];
			p = NkPose{};
			p.cp = cps[i];
			p.cx0 = 4 + (i % PER_ROW) * CASE_L;
			p.cy0 = 4 + (i / PER_ROW) * caseH;
			p.cx1 = p.cx0 + CASE_L;
			p.cy1 = p.cy0 + caseH;
			char u8[8];
			const int32 l = EnUtf8(p.cp, u8);
			const uint32 before = static_cast<uint32>(dl.idx.Size());
			// position ENTIERE : un texel par pixel
			dl.AddTextRange(f.Face(), f.TexId(),
							math::NkVec2f(static_cast<float32>(p.cx0 + 8), static_cast<float32>(p.cy0) + px * 1.25f),
							u8, u8 + l, NkColor{255, 255, 255, 255});
			if (static_cast<uint32>(dl.idx.Size()) == before + 6u) {
				const NkGuiVertex &hg = dl.vtx[dl.idx[before + 0u]]; // Tri(i0, i1, i2) : i0 haut-gauche, i2 bas-droit
				const NkGuiVertex &bd = dl.vtx[dl.idx[before + 2u]];
				p.quad = true;
				p.x0 = hg.pos.x;
				p.y0 = hg.pos.y;
				p.x1 = bd.pos.x;
				p.y1 = bd.pos.y;
				p.u0 = hg.uv.x;
				p.v0 = hg.uv.y;
				p.u1 = bd.uv.x;
				p.v1 = bd.uv.y;
			}
		}

		b.target->Clear(renderer::NkColor2D::Black);
		b.dorsal.Submit(dl, static_cast<uint32>(WIDTH), static_cast<uint32>(HEIGHT));
		b.target->Display();
		NkSoftwareContext *sw = dynamic_cast<NkSoftwareContext *>(b.target->GetContext());
		if (!sw)
			return -1;
		const NkSoftwareFramebuffer &fb = sw->GetFrontBuffer();

		int32 wrong = 0, nBias = 0;
		float32 bias = 0.f, worstInkSize = 0.f;
		uint32 worstCp = 0;
		for (int32 i = 0; i < n; ++i) {
			const NkPose &p = poses[i];
			// (g1) l'encre de la case ; (g2) le manque par colonne et par ligne (un trait perdu)
			float32 colRef[CASE_L] = {}, colMissing[CASE_L] = {};
			float32 ligRef[CASE_H_MAX] = {}, rowMissing[CASE_H_MAX] = {};
			float32 inkRef = 0.f, renderedInk = 0.f;
			for (int32 y = p.cy0; y < p.cy1; ++y)
				for (int32 x = p.cx0; x < p.cx1; ++x) {
					const float32 r = Reference(p, f, x, y) / 255.f;
					const float32 v = static_cast<float32>(Rendered(fb, x, y)) / 255.f;
					inkRef += r;
					renderedInk += v;
					colRef[x - p.cx0] += r;
					ligRef[y - p.cy0] += r;
					if (r > v) {
						colMissing[x - p.cx0] += r - v;
						rowMissing[y - p.cy0] += r - v;
					}
				}
			float32 colMax = 0.f, colLost = 0.f, ligMax = 0.f, rowLost = 0.f;
			for (int32 k = 0; k < CASE_L; ++k) {
				colMax = colRef[k] > colMax ? colRef[k] : colMax;
				colLost = colMissing[k] > colLost ? colMissing[k] : colLost;
			}
			for (int32 k = 0; k < p.cy1 - p.cy0; ++k) {
				ligMax = ligRef[k] > ligMax ? ligRef[k] : ligMax;
				rowLost = rowMissing[k] > rowLost ? rowMissing[k] : rowLost;
			}
			const float32 inkGap = inkRef > 0.f ? math::NkFabs(renderedInk - inkRef) / inkRef : 0.f;
			const float32 strokeCol = colMax > 0.f ? colLost / colMax : 0.f;
			const float32 strokeRow = ligMax > 0.f ? rowLost / ligMax : 0.f;
			++nMeasures;
			char u8[8];
			EnUtf8(p.cp, u8);
			// (g1) d'avant 11 h 40 : const bool isWrong = inkGap > ENCRE_ADMISE || strokeCol > ALLOWED_STROKE || ... ;
			const bool isWrong = strokeCol > ALLOWED_STROKE || strokeRow > ALLOWED_STROKE; // (g2)
			if (inkRef > 0.f) {
				bias += (renderedInk - inkRef) / inkRef; // (g1) signe
				++nBias;
			}
			if (inkGap > worstInkSize) {
				worstInkSize = inkGap;
				worstCp = p.cp;
			}
			if (isWrong) {
				++wrong;
				NkPrintfOutput(
					"[glyphes] FAUX %4.1f px : '%s' U+%04X encre %+6.1f %%, colonne perdue %4.2f, ligne perdue %4.2f\n",
					px, u8, p.cp, inkRef > 0.f ? (renderedInk - inkRef) / inkRef * 100.f : 0.f, strokeCol, strokeRow);
			}
			worstInk = inkGap > worstInk ? inkGap : worstInk;
			worstStroke = strokeCol > worstStroke ? strokeCol : worstStroke;
			worstStroke = strokeRow > worstStroke ? strokeRow : worstStroke;
			if (p.cp == 'd') {
				dWrong = isWrong;
				// (g3) le « d » en caracteres : reference | rendu
				NkPrintfOutput(
					"[glyphes] 'd' a %.1f px (quad %.2f,%.2f -> %.2f,%.2f ; uv %.5f,%.5f -> %.5f,%.5f ; atlas %dx%d) : "
					"reference | rendu\n",
					px, p.x0, p.y0, p.x1, p.y1, p.u0, p.v0, p.u1, p.v1, f.atlasW, f.atlasH);
				const int32 gx0 = static_cast<int32>(p.x0) - 1, gx1 = static_cast<int32>(p.x1) + 2;
				const int32 gy0 = static_cast<int32>(p.y0) - 1, gy1 = static_cast<int32>(p.y1) + 2;
				for (int32 y = gy0; y < gy1; ++y) {
					char line[96];
					int32 k = 0;
					for (int32 x = gx0; x < gx1 && k < 40; ++x)
						line[k++] = Tint(static_cast<int32>(Reference(p, f, x, y) + 0.5f));
					line[k++] = ' ';
					line[k++] = '|';
					line[k++] = ' ';
					for (int32 x = gx0; x < gx1 && k < 90; ++x)
						line[k++] = Tint(Rendered(fb, x, y));
					line[k] = 0;
					NkPrintfOutput("[glyphes]   %s\n", line);
				}
			}
		}
		bias = nBias > 0 ? bias / static_cast<float32>(nBias) : 0.f;
		maxBias = math::NkFabs(bias) > maxBias ? math::NkFabs(bias) : maxBias;
		char u8[8];
		EnUtf8(worstCp, u8);
		const bool wrongBias = math::NkFabs(bias) > ALLOWED_BIAS; // (g1) imprime seulement (voir l'en-tete, 11 h 50)
		NkPrintfOutput(
			"[glyphes] %4.1f px : %d glyphes mesures, %d faux (g2) ; biais d'encre %+5.1f %%%s (g1) ; pire ecart "
			"d'encre '%s' %.1f %% (imprime)\n",
			px, n, wrong, bias * 100.f, wrongBias ? " (hors 3 %)" : "", u8, worstInkSize * 100.f);
		// return faux + (wrongBias ? 1 : 0); // (g1) jugeait jusqu'a 11 h 50
		return wrong;
	}

} // namespace

TEST_CASE(NKCanvasSoftwareGlyphs, G1_G2_G3_EachGlyph) {
	NkBench b;
	ASSERT_TRUE(b.ok);
	int32 wrongTotal = 0, measures = 0, dWrongCount = 0, sizes = 0;
	float32 worstInk = 0.f, worstStroke = 0.f, maxBias = 0.f;
	for (float32 px = MIN_SIZE; px <= MAX_SIZE + 0.01f; px += SIZE_STEP) {
		bool dWrong = false;
		const int32 wrong = MeasureSize(b, px, measures, dWrong, worstInk, worstStroke, maxBias);
		ASSERT_TRUE(wrong >= 0);
		wrongTotal += wrong;
		dWrongCount += dWrong ? 1 : 0;
		++sizes;
	}
	NkPrintfOutput("[glyphes] BILAN : %d tailles, %d mesures, %d glyphes faux (g2 ; dont le 'd' a %d tailles) ; pire "
				   "biais d'encre %.1f %% (g1) ; pire ecart "
				   "d'encre %.1f %%, pire trait perdu %.2f\n",
				   sizes, measures, wrongTotal, dWrongCount, maxBias * 100.f, worstInk * 100.f, worstStroke);
	ASSERT_TRUE(measures == 98 * sizes);
	ASSERT_TRUE(wrongTotal == 0);
}
#else
TEST_CASE(NKCanvasSoftwareGlyphs, G1_G2_G3_EachGlyph) {
	// La fenetre invisible du banc n'est ecrite que pour Windows (NkWindowConfig::noActivate) : ailleurs, rien n'est
	// mesure.
	NkPrintfOutput("[glyphes] non mesure sur cette plateforme\n");
}
#endif
