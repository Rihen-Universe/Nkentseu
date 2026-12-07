#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    NkGuiDrawList.h
// @Brief   Liste de commandes de dessin NKGui — sortie indépendante du backend.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Géométrie (sommets + indices) + commandes (clip + texture). Un backend
// (NKCanvas 2D / NKRHI 3D) consomme ce flux. Mémoire via NKMemory (NkVector).
// Réécriture PROPRE (s'inspire du modèle prouvé NkUIDrawList, noms neufs).
// -----------------------------------------------------------------------------

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	struct NkFont; // NKFont (forward) — AddText émet des glyphes texturés

	namespace nkgui {

		// Sommet minimal pour le GPU. col = RGBA empaqueté (a<<24|b<<16|g<<8|r).
		struct NkGuiVertex {
				NkVec2 pos;
				NkVec2 uv; ///< (0,0) = couleur unie (pas de texture)
				uint32 col;
		};

		enum class NkGuiDrawCmdType : uint8 {
			Triangles,		  ///< triangles unis
			TexturedTriangles ///< triangles texturés (texte/atlas/image)
		};

		/// ── AJOUT ADDITIF DU 2026-09-04 : LE MODE DE MELANGE PAR COMMANDE ──────
		/// Ce que l'etat de melange du GPU donne EXACTEMENT (sans lire la destination) :
		/// Alpha (le defaut, celui de toujours), Multiply, Screen, Darken, Lighten,
		/// PlusLighter. Le dorsal traduit chaque valeur en son etat ; un dorsal qui
		/// ne connait pas une valeur peint en alpha.
		enum class NkGuiBlend : uint8 {
			Alpha = 0,
			Multiply,
			Screen,
			Darken,
			Lighten,
			PlusLighter
		};

		struct NkGuiDrawCmd {
				NkGuiDrawCmdType type = NkGuiDrawCmdType::Triangles;
				uint32 idxOffset = 0;
				uint32 idxCount = 0;
				uint32 texId = 0;
				NkRect clipRect = {0.f, 0.f, 1.0e9f, 1.0e9f};
				NkGuiBlend blend = NkGuiBlend::Alpha; ///< 2026-09-04 : additif, defaut alpha
		};

		// Empaquetage couleur (cohérent avec le dépaquetage côté backend).
		NKENTSEU_NKGUI_API_INLINE uint32 NkGuiPackColor(const NkColor &c) noexcept {
			return (static_cast<uint32>(c.a) << 24) | (static_cast<uint32>(c.b) << 16) |
				   (static_cast<uint32>(c.g) << 8) | static_cast<uint32>(c.r);
		}

		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiDrawList {
				NkVector<NkGuiVertex> vtx;
				NkVector<uint32> idx;
				NkVector<NkGuiDrawCmd> cmds;
				NkRect clipStack[32] = {};
				int32 clipDepth = 0;
				// 2026-09-04 : la pile des modes de melange (meme patron que la decoupe)
				NkGuiBlend blendStack[16] = {};
				int32 blendDepth = 0;
				float32 thickScale = 1.f; ///< échelle DPI des épaisseurs de traits/bordures (préservée par Reset)

				// ── Cycle de frame ────────────────────────────────────────────────
				void Reset() noexcept;
				// Concatène `other` à la fin (décale les indices) — fusion des draw-lists
				// de fenêtres triées par z-order à EndFrame.
				void Append(const NkGuiDrawList &other) noexcept;
				NkRect CurrentClip() const noexcept;
				void PushClipRect(const NkRect &r, bool intersect = true) noexcept;
				void PopClipRect() noexcept;
				// ── 2026-09-04 : le mode de melange en vigueur (additif) ──────────
				NkGuiBlend CurrentBlend() const noexcept {
					return blendDepth > 0 ? blendStack[blendDepth - 1] : NkGuiBlend::Alpha;
				}
				void PushBlend(NkGuiBlend b) noexcept {
					if (blendDepth < 16)
						blendStack[blendDepth] = b;
					++blendDepth; // au-dela : on compte, on n'applique pas
				}
				void PopBlend() noexcept {
					if (blendDepth > 0)
						--blendDepth;
				}

				// ── Primitives ────────────────────────────────────────────────────
				void AddRectFilled(const NkRect &r, const NkColor &col, float32 rounding = 0.f) noexcept;
				// Contour de rectangle, DROIT ou ARRONDI. Le trait est trace STRICTEMENT
				// A L'INTERIEUR de `r` (le scissor est exclusif a droite/bas : un trait
				// centre sur l'arete perdrait sa moitie exterieure). `rounding` = rayon
				// des coins, borne a min(w,h)/2 ; 0 = coins droits (chemin historique,
				// inchange). Existe parce que AddRectFilled arrondit depuis toujours et
				// que son contour ne le pouvait pas : 29 des 41 AddRect de NKGui meme
				// bordent un fond arrondi d'un cadre carre.
				void AddRect(const NkRect &r, const NkColor &col, float32 thickness = 1.f,
							 float32 rounding = 0.f) noexcept;
				// Rectangle à DÉGRADÉ (4 couleurs de coin) — carré SV / barres du color picker.
				void AddRectFilledMultiColor(const NkRect &r, const NkColor &tl, const NkColor &tr, const NkColor &br,
											 const NkColor &bl) noexcept;
				// Quad TEXTURÉ (image/icône) : `texId` = texture backend, `uv0/uv1` = coins
				// UV, `tint` multiplie l'échantillon (blanc = telle quelle).
				void AddImage(uint32 texId, const NkRect &r, const NkVec2 &uv0, const NkVec2 &uv1,
							  const NkColor &tint) noexcept;
				// Polygone CONVEXE texturé, un uv PAR SOMMET : l'image d'un remplissage qui
				// suit un contour arrondi, ou tournée (2026-09-05, chaîne de l'image de
				// NkUIDesign). Éventail depuis pts[0], `texId` résolu par le backend comme
				// AddImage ; `tint` multiplie l'échantillon (l'alpha porte l'opacité).
				void AddImagePolygon(uint32 texId, const NkVec2 *pts, const NkVec2 *uvs, int32 n,
									 const NkColor &tint) noexcept;
				// MAILLAGE INDEXE (2026-10-02, le maillage 2D d'Unkeny, R31) : `nVtx`
				// sommets, un uv ET une couleur PAR SOMMET (la couleur multiplie
				// l'echantillon et s'interpole sur le triangle), `nIdx` indices (trois
				// par triangle). `texId` 0 = triangles unis (degrade des couleurs de
				// sommet) ; `uvs` nul = (0,0) ; `cols` nul = blanc. Un triangle dont un
				// indice sort des sommets est saute. AJOUT : rien d'autre ne change.
				void AddMesh(uint32 texId, const NkVec2 *pts, const NkVec2 *uvs, const NkColor *cols, int32 nVtx,
							 const uint32 *indices, int32 nIdx) noexcept;
				void AddLine(const NkVec2 &a, const NkVec2 &b, const NkColor &col, float32 thickness = 1.f) noexcept;
				// TRAIT EFFILE (04/11/2026) : un quadrilatere de `a` a `b` dont la largeur passe
				// de `epaisseurA` (au point a) a `epaisseurB` (au point b), interpolee
				// lineairement. Sert aux pattes, antennes, cornes, traits de pinceau : tout
				// ce qui s'amincit. Meme geometrie que AddLine (normale au segment, demi-
				// largeur de part et d'autre) ; AddLine(a, b, c, e) == AddTaperedLine(a, b, c, e, e).
				void AddTaperedLine(const NkVec2 &a, const NkVec2 &b, const NkColor &col, float32 epaisseurA,
									float32 epaisseurB) noexcept;
				void AddTriangleFilled(const NkVec2 &a, const NkVec2 &b, const NkVec2 &c, const NkColor &col) noexcept;
				// Triangle à DÉGRADÉ (3 couleurs de sommet) — roue de teinte + triangle SV.
				void AddTriangleMultiColor(const NkVec2 &a, const NkVec2 &b, const NkVec2 &c, const NkColor &ca,
										   const NkColor &cb, const NkColor &cc) noexcept;
				void AddCircleFilled(const NkVec2 &center, float32 r, const NkColor &col, int32 segs = 0) noexcept;
				// Ellipse pleine (rx/ry) — même éventail qu'AddCircleFilled, deux rayons.
				// Ajoutée le 2026-08-30 : l'outil Formes de NkUIDesign trace des
				// ellipses (Lunacy §7.2) et le cercle seul l'aurait fait mentir.
				void AddEllipseFilled(const NkVec2 &center, float32 rx, float32 ry, const NkColor &col,
									  int32 segs = 0) noexcept;
				// Contour de cercle (anneau). `r` est le rayon de la LIGNE MEDIANE : le
				// trait occupe [r - th/2, r + th/2] — meme convention que les emulations
				// qu'il remplace (Mou/Nkoung `CircleOutline`, ConquerorLab `NkcRing`),
				// donc leur migration est un simple renommage. `segs` <= 0 : meme regle
				// automatique que AddCircleFilled.
				void AddCircle(const NkVec2 &center, float32 r, const NkColor &col, float32 thickness = 1.f,
							   int32 segs = 0) noexcept;
				// Polygone CONVEXE plein (eventail depuis le 1er sommet). Non convexe :
				// le resultat est faux, ce n'est pas verifie (cout).
				void AddConvexPolyFilled(const NkVec2 *pts, int32 n, const NkColor &col) noexcept;
				// Ligne brisee. `closed` relie le dernier point au premier. Le trait est
				// centre sur le chemin (contrairement a AddRect, qui rentre a l'interieur).
				void AddPolyline(const NkVec2 *pts, int32 n, const NkColor &col, float32 thickness = 1.f,
								 bool closed = false) noexcept;

				// ── 2026-10-02 : les TRAITS LISSES (anticrenelage par FRANGE) ───────
				// Un trait OBLIQUE ou COURBE recoit une frange alpha d'un pixel de
				// chaque cote : le coeur est plein, puis l'alpha descend a 0 (le geste
				// des lignes AA d'ImGui). La frange est dans la GEOMETRIE (couleur de
				// sommet interpolee) : le rasteriseur logiciel des captures, les
				// dorsaux sans MSAA (OpenGL, Vulkan, logiciel) et DX11 (MSAA 4x)
				// rendent donc le MEME bord adouci. Avant, seul DX11 adoucissait (par
				// son MSAA) ; les captures et les autres dorsaux montraient des fils
				// en ESCALIER. Les traits HORIZONTAUX et VERTICAUX d'AddLine et
				// d'AddPolyline gardent le quad net d'avant : une frange etalerait un
				// filet de 1 px pose sur une coordonnee entiere sur deux rangees.
				// `false` : le chemin d'avant partout (contre-epreuve des bancs).
				bool traitsLisses = true;
				/// Ligne brisee LISSEE : raccords en onglet borne, frange de 1 px ;
				/// `boutsRonds` arrondit les deux extremites (demi-disques). Epaisseur
				/// en px (x thickScale) ; sous 1 px, l'alpha porte l'epaisseur.
				void AddPolylineLisse(const NkVec2 *pts, int32 n, const NkColor &col, float32 thickness = 1.f,
									  bool closed = false, bool boutsRonds = false) noexcept;
				/// Courbe de BEZIER cubique (p0, c0, c1, p1), lissee. `segs` <= 0 : le
				/// nombre de segments SUIT la longueur a l'ecran (`SegmentsBezier`) --
				/// aucune courbe anguleuse, quel que soit le zoom.
				void AddBezierCubic(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1, const NkVec2 &p1,
									const NkColor &col, float32 thickness = 1.f, int32 segs = 0,
									bool boutsRonds = true) noexcept;
				/// Le nombre de segments adaptatif d'une cubique : un tous les ~4 px de
				/// son polygone de controle (majorant de sa longueur), borne a [8, 256].
				static int32 SegmentsBezier(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1,
											const NkVec2 &p1) noexcept;
				/// Polygone CONVEXE plein LISSE (frange d'un demi-pixel de part et
				/// d'autre du bord). A DEMANDER : `AddConvexPolyFilled` et
				/// `AddTriangleFilled` restent nets, parce que des appelants pavent une
				/// forme de plusieurs morceaux (anneaux, maillages) et qu'une frange
				/// sur leurs aretes COMMUNES y dessinerait des coutures.
				void AddConvexPolyLisse(const NkVec2 *pts, int32 n, const NkColor &col) noexcept;
				/// Le point de parametre `t` (0..1) de la cubique.
				static NkVec2 PointBezier(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1, const NkVec2 &p1,
										  float32 t) noexcept;

				// Texte : émet des quads texturés (atlas `texId`) à partir de la
				// face NKFont. `baseline` = ligne de base du 1er glyphe. `maxWidth`
				// >= 0 tronque (coupe au glyphe qui déborde).
				// `skew` > 0 : italique factice (penche les glyphes, décalage horizontal
				// proportionnel à la hauteur au-dessus de la ligne de base ; 0 = normal).
				// `textEnd` (optionnel) borne la partie DESSINEE — support de la
				// convention `##id` des libelles (cf. LabelEnd, NkGuiWidgets.h) :
				// nullptr = jusqu'au NUL, comportement historique inchange.
				void AddText(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
							 const NkColor &col, float32 maxWidth = -1.f, float32 skew = 0.f,
							 const char *textEnd = nullptr) noexcept;
				/// Texte TOURNE de `angleDeg` (degres, sens horaire ecran) autour de
				/// `pivot`. C'est LA boucle de glyphes ; `AddText` n'en est qu'une porte
				/// a angle nul. Chaque glyphe reste un quad : ses quatre sommets
				/// passent par la rotation, comme un contour. Le calage au pixel se
				/// fait AVANT la rotation, sur la ligne droite -- un texte tourne ne
				/// se cale pas au pixel, et le caler apres aurait tordu les glyphes.
				void AddTextTourne(const NkFont *face, uint32 texId, const NkVec2 &baseline,
								   const char *text, const NkColor &col, float32 angleDeg,
								   const NkVec2 &pivot, float32 maxWidth = -1.f, float32 skew = 0.f,
								   const char *textEnd = nullptr) noexcept;
				/// Texte sous une TRANSFORMEE AFFINE 2x3 (colonnes (x,y,1) ; |a c e| |b d f|).
				/// C'est LA boucle de glyphes ; `AddText` (identite) et `AddTextTourne`
				/// (rotation autour d'un pivot) n'en sont que des portes. Rotation,
				/// miroir et ECHELLE passent par la meme matrice que les formes.
				void AddTextTransforme(const NkFont *face, uint32 texId, const NkVec2 &baseline,
									   const char *text, const NkColor &col, float32 ta, float32 tb,
									   float32 tc, float32 td, float32 te, float32 tf,
									   float32 maxWidth = -1.f, float32 skew = 0.f,
									   const char *textEnd = nullptr) noexcept;
				// Texte à l'ÉCHELLE : quads et avances multipliés par `scale`
				// (géométrie `NkFontScaleRenderer`, NKFont — la couche du dessous
				// la portait déjà). Sert au texte d'un DOCUMENT zoomé : palier
				// d'atlas le plus proche + échelle résiduelle, jamais un atlas par
				// cran de zoom. À ~1, retombe sur AddText (pixel-snap).
				void AddTextScaled(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
								   const NkColor &col, float32 scale, float32 maxWidth = -1.f) noexcept;
				// (05/12/2026, hud-code-23) Vrai : un glyphe mis a l'echelle garde au moins un pixel de large et de haut
				// (sinon un glyphe d'un texel, a 0,84, peut tomber entre deux centres de pixel et disparaitre). Faux
				// seulement pour la contre-epreuve d'un banc (NK_WS_MUTATION=hud-texte-glyphe-etroit).
				static bool sTexteLargeurMinimale;
				// Dessine la sous-chaîne [begin, end) (sans troncature) — brique du
				// retour à la ligne (TextWrapped) qui passe des plages de ligne.
				void AddTextRange(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *begin,
								  const char *end, const NkColor &col) noexcept;

			private:
				NkGuiDrawCmd &CurCmd(uint32 texId) noexcept;
				uint32 Vtx(const NkVec2 &p, const NkVec2 &uv, uint32 col) noexcept;
				void Tri(uint32 a, uint32 b, uint32 c, uint32 texId) noexcept;
		};

	} // namespace nkgui
} // namespace nkentseu
