// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_texte_contour_souspixel.cpp — banc du TEXTE au pixel, sans fenetre : la position sous le pixel des glyphes
// (NkFontConfig::sousPixelH) et le contour par distance (NkFontConfig::contourPx), rendus par le balayage du dorsal
// LOGICIEL (NkSWBalayage.h) avec son echantillonnage de texture (le texel le plus proche, comme
// NkSoftwareRenderer2D), a partir d'une NkGuiDrawList et d'une NkGuiFont (Inter embarquee).
// (23/12/2026) « comme NkSoftwareRenderer2D » n'est plus vrai pour une texture LINEAIRE : le dorsal
// la lit desormais en bilineaire (le « d » perdait sa hampe, test_glyphes_logiciel.cpp). Ce banc garde sa copie au
// texel le plus proche : ses criteres ont ete mesures avec elle ; elle reste la loi d'une police « texte coupe ».
//
// ORIGINE (19/11/2026, Rodolf sur les captures du Ludo NKORA) : (1) au zoom, le contour fonce des libelles (« Jouer »)
// avait des bords en marches alors que le texte plein etait lisse : seize copies du glyphe, calees au pixel ; (2) a
// 12 px, l'ecart entre deux lettres variait de 0 a 2 px (« Diffic ile a rrivent ») : glyphes cales au pixel entier.
//
// PRE-ENREGISTREMENT (criteres ecrits avant la mesure) :
//   (s1) position : chaque glyphe de « Moyen et Difficile arrivent bientôt. » (12 px), pose seul a sa position
//        EXACTE (avances cumulees), a son centre d'encre ou il doit etre : e = centre - position - reference (la
//        reference du glyphe : centre - position, moyenne sur des phases regulieres) ; tous les e restent a
//        <= 1 / (2 N) + 0,03 px de leur moyenne pour une face a N positions (N = 3 et 4). La face par defaut (calee
//        au pixel), mesuree dans ce binaire, depasse 0,35 px : le critere sait rougir ;
//   (s2) l'encre d'un glyphe ne depend pas de sa position : ecart <= 4 % a sa moyenne sur les phases ;
//   (k1) contour de 7,5 px autour d'un « O » de 66 px (le libelle Bouton du Ludo en 3x) : le bord exterieur, estime
//        au sous-pixel ligne par ligne (gauche et droite) et colonne par colonne (haut et bas), n'a pas de marche :
//        sa derivee seconde la plus forte depasse d'au plus 0,1 px celle du « O » PLEIN (le texte lisse, la reference
//        de Rodolf). L'ancien contour (seize copies de la face par defaut, decalees en cercle et calees au pixel),
//        mesure dans ce binaire par le MEME critere, le depasse : le critere sait rougir. CRITERE REVU APRES LA
//        PREMIERE MESURE (19/11, 19 h 20) : il etait « <= 0,25 px » en absolu, mais le « O » plein lui-meme mesurait
//        0,30 px (bruit de l'estimateur sur un bord courbe : une rampe d'un pixel echantillonnee au pixel) ; un seuil
//        que la reference lisse ne passe pas ne jugeait rien. Mesures d'alors : plein 0,298, contour par distance
//        0,322, ancien contour 0,674 (et le « O » plein de la face par defaut 0,604 : en logiciel, sans filtre, ses
//        texels de demi-pixel pris au plus proche font deja un bord moins regulier) ;
//        (s1) etait « <= 0,2 px » avec douze phases de reference : le biais de la reference (4 phases par texel)
//        ajoutait 0,04 px (0,217) ; soixante phases et la borne theorique 1 / (2 N) + 0,03 le remplacent ;
//   (k2) epaisseur : a mi-hauteur, le bord exterieur du contour est a 7,5 px +- 0,3 du bord du « O » plein ;
//   (k3) un quad par glyphe : le contour d'un mot de n lettres visibles est fait de 2 n triangles.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKCanvas/Backend/Software/NkSWBalayage.h"
#include "NKCore/Text/NkSortie.h"
#include "NKMath/NkFunctions.h"

using namespace nkentseu;
using namespace nkentseu::nkgui;
using namespace nkentseu::renderer;

namespace {

	static constexpr int32 W = 512; ///< toile d'essai
	static constexpr int32 H = 160;
	static constexpr float32 RAYON = 7.5f;
	static constexpr float32 TAILLE_PETITE = 12.f;
	static constexpr float32 TAILLE_BOUTON = 66.f;
	static constexpr int32 DIRECTIONS_ANCIEN = 16;
	static constexpr float32 PLEIN = 0.99f;
	static const uint32 PLAGES[] = {0x0020, 0x00FF, 0x2000, 0x206F, 0};
	static const char *const PHRASE = "Moyen et Difficile arrivent bient\xC3\xB4t.";

	/// L'encre deposee par pixel (0..1), composee « par-dessus » comme le chemin general du dorsal.
	struct Encre {
			float32 a[W * H];
			void Vider() {
				for (int32 i = 0; i < W * H; ++i)
					a[i] = 0.f;
			}
			float32 At(int32 x, int32 y) const {
				return (x >= 0 && x < W && y >= 0 && y < H) ? a[y * W + x] : 0.f;
			}
	};
	static Encre gEncre;

	static NkGuiFont gDefaut12, gSous12, gSous12x4, gDefaut66, gSous66, gContour66;

	static constexpr float32 MARCHE_ADMISE = 0.1f;	 ///< (k1) au-dessus de la marche du glyphe plein

	/// (s1) l'erreur de quantification d'une face a N positions (1 / 2N pixel), plus 0,03 px de rasterisation.
	float32 EcartAdmis(int32 positions) {
		return 0.5f / static_cast<float32>(positions) + 0.03f;
	}

	bool Charger(NkGuiFont &f, float32 px, int32 sousPixel, float32 contour) {
		if (f.Valid())
			return true;
		f.sousPixel = sousPixel;
		f.contourPx = contour;
		f.plages = PLAGES;
		return f.LoadEmbedded(NkEmbeddedFontId::Inter, px, false);
	}

	NkSWSommet Sommet(const NkGuiVertex &p) {
		const uint32 c = p.col;
		return {p.pos.x,
				p.pos.y,
				static_cast<float32>(c & 0xFFu),
				static_cast<float32>((c >> 8) & 0xFFu),
				static_cast<float32>((c >> 16) & 0xFFu),
				static_cast<float32>((c >> 24) & 0xFFu),
				p.uv.x,
				p.uv.y};
	}

	/// Rend la liste avec l'atlas de `f` : texel le plus proche (u * largeur tronque), alpha = texel x alpha du sommet.
	void Rendre(const NkGuiDrawList &dl, const NkGuiFont &f, Encre &e) {
		const uint32 nt = static_cast<uint32>(dl.idx.Size() / 3u);
		for (uint32 k = 0; k < nt; ++k) {
			const NkSWSommet a = Sommet(dl.vtx[dl.idx[k * 3 + 0]]);
			const NkSWSommet b = Sommet(dl.vtx[dl.idx[k * 3 + 1]]);
			const NkSWSommet c = Sommet(dl.vtx[dl.idx[k * 3 + 2]]);
			NkSWBalayerTriangle(a, b, c, 0, 0, W, H, [&](const NkSWSpan &s) {
				float32 u = s.u, v = s.v, al = s.a;
				for (int32 x = s.x0; x <= s.x1; ++x) {
					int32 tx = static_cast<int32>(u * static_cast<float32>(f.atlasW));
					int32 ty = static_cast<int32>(v * static_cast<float32>(f.atlasH));
					tx = tx < 0 ? 0 : (tx > f.atlasW - 1 ? f.atlasW - 1 : tx);
					ty = ty < 0 ? 0 : (ty > f.atlasH - 1 ? f.atlasH - 1 : ty);
					const float32 t = static_cast<float32>(f.pixels[ty * f.atlasW + tx]) / 255.f * al / 255.f;
					float32 &d = e.a[s.y * W + x];
					d = d * (1.f - t) + t;
					u += s.du;
					v += s.dv;
					al += s.da;
				}
			});
		}
	}

	static constexpr int32 FENETRE_Y0 = 30, FENETRE_Y1 = 80; ///< lignes ou vit un glyphe de 12 px pose a la base 60
	static constexpr int32 PHASES_REFERENCE = 60;
	static constexpr int32 GLYPHES_MAX = 64;

	/// Un glyphe [debut, fin) pose seul en (x, ligne de base 60) : son centre d'encre horizontal et son encre. La toile
	/// ne se vide et ne se lit que dans une fenetre autour de x (un glyphe de 12 px y tient).
	void PoserSeul(const NkGuiFont &f, float32 x, const char *debut, const char *fin, float32 &centre, float32 &total) {
		const int32 x0 = static_cast<int32>(x) - 8, x1 = static_cast<int32>(x) + 24;
		for (int32 y = FENETRE_Y0; y < FENETRE_Y1; ++y)
			for (int32 i = x0; i < x1; ++i)
				gEncre.a[y * W + i] = 0.f;
		NkGuiDrawList dl;
		dl.AddTextRange(f.Face(), f.TexId(), math::NkVec2f(x, 60.f), debut, fin, NkColor{255, 255, 255, 255});
		Rendre(dl, f, gEncre);
		float32 sx = 0.f;
		total = 0.f;
		for (int32 y = FENETRE_Y0; y < FENETRE_Y1; ++y)
			for (int32 i = x0; i < x1; ++i) {
				const float32 a = gEncre.a[y * W + i];
				sx += (static_cast<float32>(i) + 0.5f) * a;
				total += a;
			}
		centre = total > 0.f ? sx / total : 0.f;
	}

	/// (s1)(s2) la phrase lettre par lettre, chaque glyphe a sa position EXACTE x (avances cumulees). Sa reference :
	/// le centre d'encre moins la position, moyenne sur douze phases regulieres (l'erreur de quantification s'y
	/// annule) ; l'ecart e = centre - x - reference. Rend la plus grande distance d'un e a la moyenne des e (px : un
	/// decalage commun ne change pas l'ecart entre deux lettres) et le plus grand ecart d'encre a la reference (part).
	void MesurerPositions(const NkGuiFont &f, float32 &ecartMax, float32 &encreMax) {
		gEncre.Vider();
		const NkFont *face = f.Face();
		float32 ecarts[GLYPHES_MAX];
		int32 n = 0;
		encreMax = 0.f;
		float32 x = 20.37f;
		const char *p = PHRASE;
		const char *finPhrase = PHRASE;
		while (*finPhrase)
			++finPhrase;
		while (p < finPhrase && n < GLYPHES_MAX) {
			const char *debut = p;
			const NkFontCodepoint cp = NkFont::DecodeUTF8(&p, finPhrase);
			const NkFontGlyph *g = face->FindGlyph(cp);
			if (!g)
				break;
			if (g->visible) {
				const float32 base = math::NkFloor(x);
				float32 reference = 0.f, encreRef = 0.f;
				for (int32 k = 0; k < PHASES_REFERENCE; ++k) {
					const float32 xp = base + static_cast<float32>(k) / static_cast<float32>(PHASES_REFERENCE);
					float32 c = 0.f, e = 0.f;
					PoserSeul(f, xp, debut, p, c, e);
					reference += c - xp;
					encreRef += e;
				}
				reference /= static_cast<float32>(PHASES_REFERENCE);
				encreRef /= static_cast<float32>(PHASES_REFERENCE);
				float32 c = 0.f, e = 0.f;
				PoserSeul(f, x, debut, p, c, e);
				ecarts[n++] = c - x - reference;
				const float32 de = encreRef > 0.f ? math::NkFabs(e - encreRef) / encreRef : 1.f;
				encreMax = de > encreMax ? de : encreMax;
			}
			x += g->advanceX;
		}
		float32 moyenne = 0.f;
		for (int32 k = 0; k < n; ++k)
			moyenne += ecarts[k];
		moyenne = n > 0 ? moyenne / static_cast<float32>(n) : 0.f;
		ecartMax = n > 0 ? 0.f : 1.0e9f;
		for (int32 k = 0; k < n; ++k) {
			const float32 d = math::NkFabs(ecarts[k] - moyenne);
			ecartMax = d > ecartMax ? d : ecartMax;
		}
	}

	/// Bord gauche d'une ligne au sous-pixel : premier pixel plein moins l'encre partielle avant lui (-1 : aucun bord).
	float32 BordGauche(const Encre &e, int32 y) {
		float32 partiel = 0.f;
		for (int32 x = 0; x < W; ++x) {
			const float32 a = e.At(x, y);
			if (a >= PLEIN)
				return static_cast<float32>(x) - partiel;
			partiel += a;
		}
		return -1.f;
	}
	float32 BordDroit(const Encre &e, int32 y) {
		float32 partiel = 0.f;
		for (int32 x = W - 1; x >= 0; --x) {
			const float32 a = e.At(x, y);
			if (a >= PLEIN)
				return static_cast<float32>(x + 1) + partiel;
			partiel += a;
		}
		return -1.f;
	}
	float32 BordHaut(const Encre &e, int32 x) {
		float32 partiel = 0.f;
		for (int32 y = 0; y < H; ++y) {
			const float32 a = e.At(x, y);
			if (a >= PLEIN)
				return static_cast<float32>(y) - partiel;
			partiel += a;
		}
		return -1.f;
	}
	float32 BordBas(const Encre &e, int32 x) {
		float32 partiel = 0.f;
		for (int32 y = H - 1; y >= 0; --y) {
			const float32 a = e.At(x, y);
			if (a >= PLEIN)
				return static_cast<float32>(y + 1) + partiel;
			partiel += a;
		}
		return -1.f;
	}

	/// La plus grande derivee seconde d'un profil de bord, la ou le bord est franc : pente MOYENNE < 1 sur cinq lignes.
	/// (19/11, contre-epreuve M1) la pente se juge sur la fenetre, pas entre voisins : un bord sans anticrenelage
	/// avance par sauts d'un pixel ENTIER entre deux lignes, et un filtre « |ecart entre voisins| < 1 » l'ecartait
	/// tout entier (la rampe dure mesurait 0,000).
	template <typename Bord>
	float32 MarcheMax(const Encre &e, int32 n, Bord bord) {
		float32 pire = 0.f;
		for (int32 k = 2; k + 2 < n; ++k) {
			const float32 a = bord(e, k - 1), b = bord(e, k), c = bord(e, k + 1);
			const float32 a2 = bord(e, k - 2), c2 = bord(e, k + 2);
			if (a < 0.f || b < 0.f || c < 0.f || a2 < 0.f || c2 < 0.f)
				continue;
			if (math::NkFabs(c2 - a2) >= 4.f)
				continue;
			const float32 d = math::NkFabs(c - 2.f * b + a);
			pire = d > pire ? d : pire;
		}
		return pire;
	}

	float32 MarcheDuContour(const Encre &e) {
		const float32 m1 = MarcheMax(e, H, BordGauche), m2 = MarcheMax(e, H, BordDroit);
		const float32 m3 = MarcheMax(e, W, BordHaut), m4 = MarcheMax(e, W, BordBas);
		float32 m = m1 > m2 ? m1 : m2;
		m = m3 > m ? m3 : m;
		return m4 > m ? m4 : m;
	}

	static const char *const LETTRE_O = "O";
	static constexpr float32 X_O = 200.f, BASE_O = 120.f;

	/// Le « O » dessine par la face `f`, en un seul passage ou en seize copies decalees (l'ancien contour).
	void DessinerO(const NkGuiFont &f, bool seizeCopies) {
		gEncre.Vider();
		NkGuiDrawList dl;
		const NkColor noir{0, 0, 0, 255};
		if (seizeCopies) {
			for (int32 i = 0; i < DIRECTIONS_ANCIEN; ++i) {
				const float32 a = 6.28318530718f * static_cast<float32>(i) / static_cast<float32>(DIRECTIONS_ANCIEN);
				dl.AddTextRange(f.Face(), f.TexId(), math::NkVec2f(X_O + math::NkCos(a) * RAYON, BASE_O + math::NkSin(a) * RAYON),
								LETTRE_O, LETTRE_O + 1, noir);
			}
		} else {
			dl.AddTextRange(f.Face(), f.TexId(), math::NkVec2f(X_O, BASE_O), LETTRE_O, LETTRE_O + 1, noir);
		}
		Rendre(dl, f, gEncre);
	}

	/// La ligne ou le « O » plein est le plus large.
	int32 LigneLaPlusLarge(const Encre &e) {
		int32 meilleure = -1;
		float32 largeur = -1.f;
		for (int32 y = 0; y < H; ++y) {
			const float32 g = BordGauche(e, y), d = BordDroit(e, y);
			if (g >= 0.f && d - g > largeur) {
				largeur = d - g;
				meilleure = y;
			}
		}
		return meilleure;
	}

} // namespace

TEST_CASE(NKCanvasTexte, S1_S2_PositionSousLePixel) {
	ASSERT_TRUE(Charger(gSous12, TAILLE_PETITE, 3, 0.f));
	ASSERT_TRUE(Charger(gSous12x4, TAILLE_PETITE, 4, 0.f));
	ASSERT_TRUE(Charger(gDefaut12, TAILLE_PETITE, 0, 0.f));
	float32 ecart3 = 0.f, encre3 = 0.f, ecart4 = 0.f, encre4 = 0.f, ecartDefaut = 0.f, encreDefaut = 0.f;
	MesurerPositions(gSous12, ecart3, encre3);
	MesurerPositions(gSous12x4, ecart4, encre4);
	MesurerPositions(gDefaut12, ecartDefaut, encreDefaut);
	NkPrintfSortie("[texte] (s1) ecart de position : 3 positions %.3f px, 4 positions %.3f px, face par defaut %.3f px ; "
				   "(s2) encre %.3f / %.3f\n",
				   static_cast<double>(ecart3), static_cast<double>(ecart4), static_cast<double>(ecartDefaut),
				   static_cast<double>(encre3), static_cast<double>(encre4));
	ASSERT_TRUE(ecart3 <= EcartAdmis(3));
	ASSERT_TRUE(ecart4 <= EcartAdmis(4));
	ASSERT_TRUE(ecartDefaut > 0.35f); // le critere sait rougir
	ASSERT_TRUE(encre3 <= 0.04f);
	ASSERT_TRUE(encre4 <= 0.04f);
}

TEST_CASE(NKCanvasTexte, K1_K2_K3_ContourParDistance) {
	ASSERT_TRUE(Charger(gSous66, TAILLE_BOUTON, 3, 0.f));
	ASSERT_TRUE(Charger(gContour66, TAILLE_BOUTON, 3, RAYON));
	ASSERT_TRUE(Charger(gDefaut66, TAILLE_BOUTON, 0, 0.f));

	DessinerO(gSous66, false);
	const int32 y = LigneLaPlusLarge(gEncre);
	ASSERT_TRUE(y > 0);
	const float32 gauchePlein = BordGauche(gEncre, y), droitPlein = BordDroit(gEncre, y);
	const float32 marchePlein = MarcheDuContour(gEncre);

	DessinerO(gContour66, false);
	const float32 marche = MarcheDuContour(gEncre);
	const float32 gauche = BordGauche(gEncre, y), droit = BordDroit(gEncre, y);

	DessinerO(gDefaut66, false);
	const float32 marchePleinDefaut = MarcheDuContour(gEncre);
	DessinerO(gDefaut66, true);
	const float32 marcheAncien = MarcheDuContour(gEncre);

	NkPrintfSortie("[texte] (k1) marche du bord : O plein %.3f px ; contour par distance %.3f px ; O plein de la face "
				   "par defaut %.3f px, son ancien contour %.3f px ; (k2) epaisseur gauche %.3f droite %.3f px (attendu %.1f)\n",
				   static_cast<double>(marchePlein), static_cast<double>(marche), static_cast<double>(marchePleinDefaut),
				   static_cast<double>(marcheAncien), static_cast<double>(gauchePlein - gauche),
				   static_cast<double>(droit - droitPlein), static_cast<double>(RAYON));
	ASSERT_TRUE(marche <= marchePlein + MARCHE_ADMISE);
	ASSERT_TRUE(marcheAncien > marchePlein + MARCHE_ADMISE); // le meme critere, sur l ancien contour : il rougit
	ASSERT_TRUE(math::NkFabs(gauchePlein - gauche - RAYON) <= 0.3f);
	ASSERT_TRUE(math::NkFabs(droit - droitPlein - RAYON) <= 0.3f);

	// (k3) un quad par glyphe visible
	NkGuiDrawList dl;
	const char *mot = "Jouer";
	dl.AddTextRange(gContour66.Face(), gContour66.TexId(), math::NkVec2f(10.f, 100.f), mot, mot + 5, NkColor{0, 0, 0, 255});
	ASSERT_EQUAL(10u, static_cast<uint32>(dl.idx.Size() / 3u));
}
