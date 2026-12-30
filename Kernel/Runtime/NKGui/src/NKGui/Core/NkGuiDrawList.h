/**
 * @file NkGuiDrawList.h
 * @brief La liste de commandes de dessin (sommets, indices, découpes), indépendante du dorsal graphique.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIDRAWLIST_H__
#define __NKENTSEU_NKGUI_NKGUIDRAWLIST_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	struct NkFont; // NKFont (forward) : AddText émet des glyphes texturés

	namespace nkgui {

		// Sommet minimal pour le GPU. col = RGBA empaqueté (a<<24|b<<16|g<<8|r).
		/**
		 * @struct NkGuiVertex
		 * @brief Sommet envoyé au GPU : position en pixels de vue, uv de texture ((0,0) : couleur unie), couleur RGBA
		 * empaquetée (a<<24|b<<16|g<<8|r).
		 */
		struct NkGuiVertex {
				NkVec2 pos; ///< Position du sommet, en pixels.
				NkVec2 uv; ///< (0,0) = couleur unie (pas de texture)
				uint32 col; ///< Couleur du sommet, empaquetée.
		};

		/**
		 * @enum NkGuiDrawCmdType
		 * @brief Nature d'une commande de dessin : triangles unis ou triangles texturés (texte, atlas, image).
		 */
		enum class NkGuiDrawCmdType : uint8 {
			NK_GuiDrawCmdType_Triangles,		 ///< triangles unis
			NK_GuiDrawCmdType_Textured_Triangles ///< triangles texturés (texte/atlas/image)
		};

		/**
		 * @enum NkGuiBlend
		 * @brief ── AJOUT ADDITIF DU 2026-09-04 : LE MODE DE MELANGE PAR COMMANDE ──────
		 * Ce que l'etat de melange du GPU donne EXACTEMENT (sans lire la destination) :
		 * Alpha (le defaut, celui de toujours), Multiply, Screen, Darken, Lighten,
		 * PlusLighter. Le dorsal traduit chaque valeur en son etat ; un dorsal qui
		 * ne connait pas une valeur peint en alpha.
		 */
		enum class NkGuiBlend : uint8 {
			NK_GuiBlend_Alpha = 0, ///< Mélange par transparence ordinaire.
			NK_GuiBlend_Multiply, ///< Mélange multiplié.
			NK_GuiBlend_Screen, ///< Mélange en écran.
			NK_GuiBlend_Darken, ///< Garde la couleur la plus sombre.
			NK_GuiBlend_Lighten, ///< Garde la couleur la plus claire.
			NK_GuiBlend_Plus_Lighter ///< Addition des couleurs.
		};

		/**
		 * @struct NkGuiDrawCmd
		 * @brief Une commande de dessin : une plage d'indices, sa texture, son rectangle de découpe et son mode de
		 * mélange.
		 */
		struct NkGuiDrawCmd {
				/// @brief Genre de la commande de dessin.
				NkGuiDrawCmdType type = NkGuiDrawCmdType::NK_GuiDrawCmdType_Triangles;
				uint32 idxOffset = 0; ///< Premier indice utilisé.
				uint32 idxCount = 0; ///< Nombre d'indices.
				uint32 texId = 0; ///< Texture liée, 0 pour aucune.
				NkRect clipRect = {0.f, 0.f, 1.0e9f, 1.0e9f}; ///< Rectangle de découpe.
				NkGuiBlend blend = NkGuiBlend::NK_GuiBlend_Alpha; ///< 2026-09-04 : additif, defaut alpha
		};

		// Empaquetage couleur (cohérent avec le dépaquetage côté backend).
		/**
		 * @fn NkGuiPackColor
		 * @brief Empaquette une couleur dans le format des sommets (a<<24|b<<16|g<<8|r), celui que le dorsal
		 * dépaquette.
		 * @param c La couleur.
		 * @return La couleur empaquetée.
		 */
		NKENTSEU_NKGUI_API_INLINE uint32 NkGuiPackColor(const NkColor &c) noexcept {
			return (static_cast<uint32>(c.a) << 24) | (static_cast<uint32>(c.b) << 16) |
				   (static_cast<uint32>(c.g) << 8) | static_cast<uint32>(c.r);
		}

		/**
		 * @struct NkGuiDrawList
		 * @brief Liste de dessin d'une image : sommets, indices et commandes, avec une pile de découpe et une pile de
		 * mélange.
		 * @note Indépendante du dorsal : le GPU, ou le rastériseur logiciel NkGuiDrawListRaster, la rendent telle
		 *       quelle.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiDrawList {
				NkVector<NkGuiVertex> vtx; ///< Sommets.
				NkVector<uint32> idx; ///< Indices des triangles.
				NkVector<NkGuiDrawCmd> cmds; ///< Commandes de dessin, dans l'ordre.
				NkRect clipStack[32] = {}; ///< Pile des rectangles de découpe.
				int32 clipDepth = 0; ///< Profondeur de la pile de découpe.
				int32 clipOverflow = 0; ///< Push au-delà du 32e niveau, non empilés : leurs Pop ne dépilent rien
				/// @brief 2026-09-04 : la pile des modes de melange (meme patron que la decoupe)
				NkGuiBlend blendStack[16] = {};
				int32 blendDepth = 0; ///< Profondeur de la pile des modes de mélange.
				float32 thickScale = 1.f; ///< échelle DPI des épaisseurs de traits/bordures (préservée par Reset)

				// ── Cycle de frame ────────────────────────────────────────────────
				/**
				 * @fn Reset
				 * @brief Vide la liste (sommets, indices, commandes) et ses piles de découpe et de mélange, au début
				 * de l'image.
				 */
				void Reset() noexcept;
				// Concatène `other` à la fin (décale les indices) : fusion des draw-lists
				// de fenêtres triées par z-order à EndFrame.
				/**
				 * @fn Append
				 * @brief Concatène une autre liste à la fin de celle-ci, indices décalés (fusion des listes des
				 * fenêtres triées à EndFrame).
				 * @param other La liste ajoutée, lue seulement.
				 */
				void Append(const NkGuiDrawList &other) noexcept;
				/**
				 * @fn CurrentClip
				 * @brief Le rectangle de découpe en vigueur.
				 * @return Le sommet de la pile de découpe, ou un rectangle immense (1e9 de côté) si la pile est vide.
				 */
				NkRect CurrentClip() const noexcept;
				/**
				 * @fn PushClipRect
				 * @brief Empile un rectangle de découpe ; les primitives suivantes sont coupées à ce rectangle.
				 * @param r Le rectangle, en pixels.
				 * @param intersect Vrai : coupé au rectangle en vigueur ; faux : le remplace tel quel.
				 * @note Au-delà de 32 niveaux, le Push est compté mais la découpe n'est pas empilée.
				 */
				void PushClipRect(const NkRect &r, bool intersect = true) noexcept;
				/**
				 * @fn PopClipRect
				 * @brief Dépile le dernier rectangle de découpe. Le Pop qui répond à un Push non empilé (au-delà du
				 *        32e) ne dépile rien ; sur une pile vide, rien non plus.
				 */
				void PopClipRect() noexcept;

				// ── 2026-09-04 : le mode de melange en vigueur (additif) ──────────
				/**
				 * @fn CurrentBlend
				 * @brief Le mode de mélange en vigueur.
				 * @return Le sommet de la pile de mélange (au-delà de 16 niveaux, celui du 16e), ou
				 *         NkGuiBlend::NK_GuiBlend_Alpha si elle est vide.
				 */
				NkGuiBlend CurrentBlend() const noexcept {
					// (25/12/2026) PushBlend compte au-delà de 16 sans appliquer, mais l'ancienne lecture prenait
					// blendStack[blendDepth - 1], HORS du tableau (banc Applications/NKGuiDrawTest, « 6 bis »).
					// Ancien code :
					//     return blendDepth > 0 ? blendStack[blendDepth - 1] : NkGuiBlend::NK_GuiBlend_Alpha;
					const int32 d = blendDepth < 16 ? blendDepth : 16;
					return d > 0 ? blendStack[d - 1] : NkGuiBlend::NK_GuiBlend_Alpha;
				}

				/**
				 * @fn PushBlend
				 * @brief Empile un mode de mélange pour les primitives suivantes.
				 * @param b Le mode de mélange.
				 * @note Au-delà de 16 niveaux, l'appel est compté mais le mode n'est pas appliqué.
				 */
				void PushBlend(NkGuiBlend b) noexcept {
					if (blendDepth < 16)
						blendStack[blendDepth] = b;
					++blendDepth; // au-dela : on compte, on n'applique pas
				}

				/**
				 * @fn PopBlend
				 * @brief Dépile le dernier mode de mélange.
				 */
				void PopBlend() noexcept {
					if (blendDepth > 0)
						--blendDepth;
				}

				// ── Primitives ────────────────────────────────────────────────────
				/**
				 * @fn AddRectFilled
				 * @brief Rectangle plein, droit ou arrondi.
				 * @param r Le rectangle, en pixels.
				 * @param col La couleur.
				 * @param rounding Rayon des coins, en pixels ; 0 : coins droits.
				 */
				void AddRectFilled(const NkRect &r, const NkColor &col, float32 rounding = 0.f) noexcept;
				// Contour de rectangle, DROIT ou ARRONDI. Le trait est trace STRICTEMENT
				// A L'INTERIEUR de `r` (le scissor est exclusif a droite/bas : un trait
				// centre sur l'arete perdrait sa moitie exterieure). `rounding` = rayon
				// des coins, borne a min(w,h)/2 ; 0 = coins droits (chemin historique,
				// inchange). Existe parce que AddRectFilled arrondit depuis toujours et
				// que son contour ne le pouvait pas : 29 des 41 AddRect de NKGui meme
				// bordent un fond arrondi d'un cadre carre.
				/**
				 * @fn AddRect
				 * @brief Contour de rectangle, droit ou arrondi, tracé strictement à l'intérieur de `r`.
				 * @param r Le rectangle, en pixels.
				 * @param col La couleur.
				 * @param thickness Épaisseur du trait, en pixels.
				 * @param rounding Rayon des coins, en pixels, borné à min(w, h)/2 ; 0 : coins droits.
				 */
				void AddRect(const NkRect &r, const NkColor &col, float32 thickness = 1.f,
							 float32 rounding = 0.f) noexcept;
				// Rectangle à DÉGRADÉ (4 couleurs de coin) : carré SV / barres du color picker.
				/**
				 * @fn AddRectFilledMultiColor
				 * @brief Rectangle plein à dégradé, une couleur par coin (carré saturation-valeur, barres du
				 * sélecteur de couleur).
				 * @param r Le rectangle, en pixels.
				 * @param tl Couleur du coin haut gauche.
				 * @param tr Couleur du coin haut droit.
				 * @param br Couleur du coin bas droit.
				 * @param bl Couleur du coin bas gauche.
				 */
				void AddRectFilledMultiColor(const NkRect &r, const NkColor &tl, const NkColor &tr, const NkColor &br,
											 const NkColor &bl) noexcept;
				// Quad TEXTURÉ (image/icône) : `texId` = texture backend, `uv0/uv1` = coins
				// UV, `tint` multiplie l'échantillon (blanc = telle quelle).
				/**
				 * @fn AddImage
				 * @brief Quad texturé (image, icône).
				 * @param texId La texture, résolue par le dorsal.
				 * @param r Le rectangle de destination, en pixels.
				 * @param uv0 Coordonnées de texture du coin haut gauche.
				 * @param uv1 Coordonnées de texture du coin bas droit.
				 * @param tint Teinte qui multiplie l'échantillon ; blanc : l'image telle quelle.
				 */
				void AddImage(uint32 texId, const NkRect &r, const NkVec2 &uv0, const NkVec2 &uv1,
							  const NkColor &tint) noexcept;
				// Polygone CONVEXE texturé, un uv PAR SOMMET : l'image d'un remplissage qui
				// suit un contour arrondi, ou tournée (2026-09-05, chaîne de l'image de
				// NkUIDesign). Éventail depuis pts[0], `texId` résolu par le backend comme
				// AddImage ; `tint` multiplie l'échantillon (l'alpha porte l'opacité).
				/**
				 * @fn AddImagePolygon
				 * @brief Polygone convexe texturé, un uv par sommet (remplissage qui suit un contour arrondi, image
				 * tournée).
				 * @param texId La texture, résolue par le dorsal comme pour AddImage.
				 * @param pts Les sommets, en pixels, en éventail depuis le premier.
				 * @param uvs Un uv par sommet.
				 * @param n Nombre de sommets.
				 * @param tint Teinte qui multiplie l'échantillon ; son alpha porte l'opacité.
				 */
				void AddImagePolygon(uint32 texId, const NkVec2 *pts, const NkVec2 *uvs, int32 n,
									 const NkColor &tint) noexcept;
				// MAILLAGE INDEXE (2026-10-02, le maillage 2D d'Unkeny, R31) : `nVtx`
				// sommets, un uv ET une couleur PAR SOMMET (la couleur multiplie
				// l'echantillon et s'interpole sur le triangle), `nIdx` indices (trois
				// par triangle). `texId` 0 = triangles unis (degrade des couleurs de
				// sommet) ; `uvs` nul = (0,0) ; `cols` nul = blanc. Un triangle dont un
				// indice sort des sommets est saute. AJOUT : rien d'autre ne change.
				/**
				 * @fn AddMesh
				 * @brief Maillage indexé : un uv et une couleur par sommet, trois indices par triangle.
				 * @param texId La texture ; 0 : triangles unis (dégradé des couleurs de sommet).
				 * @param pts Les sommets, en pixels.
				 * @param uvs Un uv par sommet ; nul : (0, 0).
				 * @param cols Une couleur par sommet, qui multiplie l'échantillon ; nul : blanc.
				 * @param nVtx Nombre de sommets.
				 * @param indices Les indices, trois par triangle ; un triangle dont un indice sort des sommets est
				 *        sauté.
				 * @param nIdx Nombre d'indices.
				 */
				void AddMesh(uint32 texId, const NkVec2 *pts, const NkVec2 *uvs, const NkColor *cols, int32 nVtx,
							 const uint32 *indices, int32 nIdx) noexcept;
				/**
				 * @fn AddLine
				 * @brief Segment de droite d'épaisseur donnée.
				 * @param a Premier point, en pixels.
				 * @param b Second point, en pixels.
				 * @param col La couleur.
				 * @param thickness Épaisseur, en pixels, centrée sur le segment.
				 */
				void AddLine(const NkVec2 &a, const NkVec2 &b, const NkColor &col, float32 thickness = 1.f) noexcept;
				// TRAIT EFFILE (04/11/2026) : un quadrilatere de `a` a `b` dont la largeur passe
				// de `thicknessA` (au point a) a `thicknessB` (au point b), interpolee
				// lineairement. Sert aux pattes, antennes, cornes, traits de pinceau : tout
				// ce qui s'amincit. Meme geometrie que AddLine (normale au segment, demi-
				// largeur de part et d'autre) ; AddLine(a, b, c, e) == AddTaperedLine(a, b, c, e, e).
				/**
				 * @fn AddTaperedLine
				 * @brief Trait effilé : un quadrilatère de `a` à `b` dont la largeur passe linéairement de
				 * `thicknessA` à `thicknessB`.
				 * @param a Premier point, en pixels.
				 * @param b Second point, en pixels.
				 * @param col La couleur.
				 * @param thicknessA Épaisseur au point `a`, en pixels.
				 * @param thicknessB Épaisseur au point `b`, en pixels.
				 */
				void AddTaperedLine(const NkVec2 &a, const NkVec2 &b, const NkColor &col, float32 thicknessA,
									float32 thicknessB) noexcept;
				/**
				 * @fn AddTriangleFilled
				 * @brief Triangle plein, net (sans frange).
				 * @param a Premier sommet, en pixels.
				 * @param b Deuxième sommet, en pixels.
				 * @param c Troisième sommet, en pixels.
				 * @param col La couleur.
				 */
				void AddTriangleFilled(const NkVec2 &a, const NkVec2 &b, const NkVec2 &c, const NkColor &col) noexcept;
				// Triangle à DÉGRADÉ (3 couleurs de sommet) : roue de teinte + triangle SV.
				/**
				 * @fn AddTriangleMultiColor
				 * @brief Triangle à dégradé, une couleur par sommet (roue de teinte, triangle saturation-valeur).
				 * @param a Premier sommet, en pixels.
				 * @param b Deuxième sommet, en pixels.
				 * @param c Troisième sommet, en pixels.
				 * @param ca Couleur du sommet `a`.
				 * @param cb Couleur du sommet `b`.
				 * @param cc Couleur du sommet `c`.
				 */
				void AddTriangleMultiColor(const NkVec2 &a, const NkVec2 &b, const NkVec2 &c, const NkColor &ca,
										   const NkColor &cb, const NkColor &cc) noexcept;
				/**
				 * @fn AddCircleFilled
				 * @brief Disque plein, en éventail.
				 * @param center Le centre, en pixels.
				 * @param r Le rayon, en pixels.
				 * @param col La couleur.
				 * @param segs Nombre de segments ; 0 ou moins : automatique (2 r + 8, borné à [12, 128]).
				 */
				void AddCircleFilled(const NkVec2 &center, float32 r, const NkColor &col, int32 segs = 0) noexcept;
				// Ellipse pleine (rx/ry) : même éventail qu'AddCircleFilled, deux rayons.
				// Ajoutée le 2026-08-30 : l'outil Formes de NkUIDesign trace des
				// ellipses (Lunacy §7.2) et le cercle seul l'aurait fait mentir.
				/**
				 * @fn AddEllipseFilled
				 * @brief Ellipse pleine, même éventail que AddCircleFilled avec deux rayons.
				 * @param center Le centre, en pixels.
				 * @param rx Rayon horizontal, en pixels.
				 * @param ry Rayon vertical, en pixels.
				 * @param col La couleur.
				 * @param segs Nombre de segments ; 0 ou moins : automatique.
				 */
				void AddEllipseFilled(const NkVec2 &center, float32 rx, float32 ry, const NkColor &col,
									  int32 segs = 0) noexcept;
				// Contour de cercle (anneau). `r` est le rayon de la LIGNE MEDIANE : le
				// trait occupe [r - th/2, r + th/2] : meme convention que les emulations
				// qu'il remplace (Mou/Nkoung `CircleOutline`, ConquerorLab `NkcRing`),
				// donc leur migration est un simple renommage. `segs` <= 0 : meme regle
				// automatique que AddCircleFilled.
				/**
				 * @fn AddCircle
				 * @brief Contour de cercle (anneau) ; `r` est le rayon de la ligne médiane du trait.
				 * @param center Le centre, en pixels.
				 * @param r Rayon de la ligne médiane, en pixels : le trait occupe [r - thickness/2, r + thickness/2].
				 * @param col La couleur.
				 * @param thickness Épaisseur du trait, en pixels.
				 * @param segs Nombre de segments ; 0 ou moins : même règle automatique que AddCircleFilled.
				 */
				void AddCircle(const NkVec2 &center, float32 r, const NkColor &col, float32 thickness = 1.f,
							   int32 segs = 0) noexcept;
				// Polygone CONVEXE plein (eventail depuis le 1er sommet). Non convexe :
				// le resultat est faux, ce n'est pas verifie (cout).
				/**
				 * @fn AddConvexPolyFilled
				 * @brief Polygone convexe plein, en éventail depuis le premier sommet ; un polygone non convexe donne
				 * un résultat faux, sans contrôle.
				 * @param pts Les sommets, en pixels.
				 * @param n Nombre de sommets.
				 * @param col La couleur.
				 */
				void AddConvexPolyFilled(const NkVec2 *pts, int32 n, const NkColor &col) noexcept;
				// Ligne brisee. `closed` relie le dernier point au premier. Le trait est
				// centre sur le chemin (contrairement a AddRect, qui rentre a l'interieur).
				/**
				 * @fn AddPolyline
				 * @brief Ligne brisée, trait centré sur le chemin.
				 * @param pts Les points, en pixels.
				 * @param n Nombre de points.
				 * @param col La couleur.
				 * @param thickness Épaisseur, en pixels.
				 * @param closed Vrai : relie le dernier point au premier.
				 */
				void AddPolyline(const NkVec2 *pts, int32 n, const NkColor &col, float32 thickness = 1.f,
								 bool closed = false) noexcept;

				// ── 2026-10-02 : les TRAITS LISSES (anticrenelage par FRANGE) ───────
				/// @brief Un trait OBLIQUE ou COURBE recoit une frange alpha d'un pixel de
				/// chaque cote : le coeur est plein, puis l'alpha descend a 0 (le geste
				/// des lignes AA d'ImGui). La frange est dans la GEOMETRIE (couleur de
				/// sommet interpolee) : le rasteriseur logiciel des captures, les
				/// dorsaux sans MSAA (OpenGL, Vulkan, logiciel) et DX11 (MSAA 4x)
				/// rendent donc le MEME bord adouci. Avant, seul DX11 adoucissait (par
				/// son MSAA) ; les captures et les autres dorsaux montraient des fils
				/// en ESCALIER. Les traits HORIZONTAUX et VERTICAUX d'AddLine et
				/// d'AddPolyline gardent le quad net d'avant : une frange etalerait un
				/// filet de 1 px pose sur une coordonnee entiere sur deux rangees.
				/// `false` : le chemin d'avant partout (contre-epreuve des bancs).
				bool smoothLines = true;
				/**
				 * @fn AddPolylineSmooth
				 * @brief Ligne brisee LISSEE : raccords en onglet borne, frange de 1 px ;
				 * `roundEnds` arrondit les deux extremites (demi-disques). Epaisseur
				 * en px (x thickScale) ; sous 1 px, l'alpha porte l'epaisseur.
				 * @param pts Les points, en pixels.
				 * @param n Nombre de points.
				 * @param col La couleur.
				 * @param thickness Épaisseur, en pixels.
				 * @param closed Vrai : relie le dernier point au premier.
				 * @param roundEnds Vrai : extrémités en demi-disques.
				 */
				void AddPolylineSmooth(const NkVec2 *pts, int32 n, const NkColor &col, float32 thickness = 1.f,
									   bool closed = false, bool roundEnds = false) noexcept;
				/**
				 * @fn AddBezierCubic
				 * @brief Courbe de BEZIER cubique (p0, c0, c1, p1), lissee. `segs` <= 0 : le
				 * nombre de segments SUIT la longueur a l'ecran (`SegmentsBezier`) --
				 * aucune courbe anguleuse, quel que soit le zoom.
				 * @param p0 Point de départ, en pixels.
				 * @param c0 Premier point de contrôle.
				 * @param c1 Second point de contrôle.
				 * @param p1 Point d'arrivée.
				 * @param col La couleur.
				 * @param thickness Épaisseur, en pixels.
				 * @param segs Nombre de segments ; 0 ou moins : NkGuiDrawList::SegmentsBezier.
				 * @param roundEnds Vrai : extrémités en demi-disques.
				 */
				void AddBezierCubic(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1, const NkVec2 &p1,
									const NkColor &col, float32 thickness = 1.f, int32 segs = 0,
									bool roundEnds = true) noexcept;
				/**
				 * @fn SegmentsBezier
				 * @brief Le nombre de segments adaptatif d'une cubique : un tous les ~4 px de
				 * son polygone de controle (majorant de sa longueur), borne a [8, 256].
				 * @param p0 Point de départ.
				 * @param c0 Premier point de contrôle.
				 * @param c1 Second point de contrôle.
				 * @param p1 Point d'arrivée.
				 * @return Le nombre de segments, entre 8 et 256.
				 */
				static int32 SegmentsBezier(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1,
											const NkVec2 &p1) noexcept;
				/**
				 * @fn AddConvexPolySmooth
				 * @brief Polygone CONVEXE plein LISSE (frange d'un demi-pixel de part et
				 * d'autre du bord). A DEMANDER : `AddConvexPolyFilled` et
				 * `AddTriangleFilled` restent nets, parce que des appelants pavent une
				 * forme de plusieurs morceaux (anneaux, maillages) et qu'une frange
				 * sur leurs aretes COMMUNES y dessinerait des coutures.
				 * @param pts Les sommets, en pixels.
				 * @param n Nombre de sommets.
				 * @param col La couleur.
				 */
				void AddConvexPolySmooth(const NkVec2 *pts, int32 n, const NkColor &col) noexcept;
				/**
				 * @fn PointBezier
				 * @brief Le point de parametre `t` (0..1) de la cubique.
				 * @param p0 Point de départ.
				 * @param c0 Premier point de contrôle.
				 * @param c1 Second point de contrôle.
				 * @param p1 Point d'arrivée.
				 * @param t Le paramètre, de 0 (p0) à 1 (p1).
				 * @return Le point de la courbe.
				 */
				static NkVec2 PointBezier(const NkVec2 &p0, const NkVec2 &c0, const NkVec2 &c1, const NkVec2 &p1,
										  float32 t) noexcept;

				// Texte : émet des quads texturés (atlas `texId`) à partir de la
				// face NKFont. `baseline` = ligne de base du 1er glyphe. `maxWidth`
				// >= 0 tronque (coupe au glyphe qui déborde).
				// `skew` > 0 : italique factice (penche les glyphes, décalage horizontal
				// proportionnel à la hauteur au-dessus de la ligne de base ; 0 = normal).
				// `textEnd` (optionnel) borne la partie DESSINEE : support de la
				// convention `##id` des libelles (cf. LabelEnd, NkGuiWidgets.h) :
				// nullptr = jusqu'au NUL, comportement historique inchange.
				/**
				 * @fn AddText
				 * @brief Texte UTF-8 en quads texturés tirés de l'atlas de la face.
				 * @param face La face NKFont.
				 * @param texId La texture de l'atlas de la face.
				 * @param baseline Ligne de base du premier glyphe, en pixels.
				 * @param text Le texte UTF-8.
				 * @param col La couleur.
				 * @param maxWidth Largeur maximale, en pixels ; coupe au glyphe qui déborde ; négatif : aucune
				 *        limite.
				 * @param skew Italique factice (penche les glyphes) ; 0 : droit.
				 * @param textEnd Fin exclue de la partie dessinée (convention `##id` des libellés) ; nul : jusqu'au
				 *        zéro final.
				 */
				void AddText(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
							 const NkColor &col, float32 maxWidth = -1.f, float32 skew = 0.f,
							 const char *textEnd = nullptr) noexcept;
				/**
				 * @fn AddTextRotated
				 * @brief Texte TOURNE de `angleDeg` (degres, sens horaire ecran) autour de
				 * `pivot`. C'est LA boucle de glyphes ; `AddText` n'en est qu'une porte
				 * a angle nul. Chaque glyphe reste un quad : ses quatre sommets
				 * passent par la rotation, comme un contour. Le calage au pixel se
				 * fait AVANT la rotation, sur la ligne droite -- un texte tourne ne
				 * se cale pas au pixel, et le caler apres aurait tordu les glyphes.
				 * @param face La face NKFont.
				 * @param texId La texture de l'atlas de la face.
				 * @param baseline Ligne de base du premier glyphe avant rotation, en pixels.
				 * @param text Le texte UTF-8.
				 * @param col La couleur.
				 * @param angleDeg Angle, en degrés, sens horaire à l'écran.
				 * @param pivot Centre de la rotation, en pixels.
				 * @param maxWidth Largeur maximale, en pixels ; négatif : aucune limite.
				 * @param skew Italique factice ; 0 : droit.
				 * @param textEnd Fin exclue de la partie dessinée ; nul : jusqu'au zéro final.
				 */
				void AddTextRotated(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
									const NkColor &col, float32 angleDeg, const NkVec2 &pivot, float32 maxWidth = -1.f,
									float32 skew = 0.f, const char *textEnd = nullptr) noexcept;
				/**
				 * @fn AddTextTransformed
				 * @brief Texte sous une TRANSFORMEE AFFINE 2x3 (colonnes (x,y,1) ; |a c e| |b d f|).
				 * C'est LA boucle de glyphes ; `AddText` (identite) et `AddTextRotated`
				 * (rotation autour d'un pivot) n'en sont que des portes. Rotation,
				 * miroir et ECHELLE passent par la meme matrice que les formes.
				 * @param face La face NKFont.
				 * @param texId La texture de l'atlas de la face.
				 * @param baseline Ligne de base du premier glyphe avant transformation, en pixels.
				 * @param text Le texte UTF-8.
				 * @param col La couleur.
				 * @param ta Coefficient a de la matrice |a c e| |b d f|.
				 * @param tb Coefficient b.
				 * @param tc Coefficient c.
				 * @param td Coefficient d.
				 * @param te Coefficient e (translation x, en pixels).
				 * @param tf Coefficient f (translation y, en pixels).
				 * @param maxWidth Largeur maximale, en pixels ; négatif : aucune limite.
				 * @param skew Italique factice ; 0 : droit.
				 * @param textEnd Fin exclue de la partie dessinée ; nul : jusqu'au zéro final.
				 */
				void AddTextTransformed(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
										const NkColor &col, float32 ta, float32 tb, float32 tc, float32 td, float32 te,
										float32 tf, float32 maxWidth = -1.f, float32 skew = 0.f,
										const char *textEnd = nullptr) noexcept;
				// Texte à l'ÉCHELLE : quads et avances multipliés par `scale`
				// (géométrie `NkFontScaleRenderer`, NKFont : la couche du dessous
				// la portait déjà). Sert au texte d'un DOCUMENT zoomé : palier
				// d'atlas le plus proche + échelle résiduelle, jamais un atlas par
				// cran de zoom. À ~1, retombe sur AddText (pixel-snap).
				/**
				 * @fn AddTextScaled
				 * @brief Texte à l'échelle (document zoomé) : palier d'atlas le plus proche et échelle résiduelle ;
				 * vers 1, retombe sur AddText.
				 * @param face La face NKFont.
				 * @param texId La texture de l'atlas de la face.
				 * @param baseline Ligne de base du premier glyphe, en pixels.
				 * @param text Le texte UTF-8.
				 * @param col La couleur.
				 * @param scale Le facteur d'échelle des quads et des avances.
				 * @param maxWidth Largeur maximale, en pixels ; négatif : aucune limite.
				 */
				void AddTextScaled(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *text,
								   const NkColor &col, float32 scale, float32 maxWidth = -1.f) noexcept;
				/// @brief (05/12/2026) Vrai : un glyphe mis a l'echelle garde au moins un pixel de large et de
				/// haut (sinon un glyphe d'un texel, a 0,84, peut tomber entre deux centres de pixel et disparaitre).
				/// Faux seulement pour la contre-epreuve d'un banc (NK_WS_MUTATION=hud-texte-glyphe-etroit).
				static bool sTextMinWidth;
				// Dessine la sous-chaîne [begin, end) (sans troncature) : brique du
				// retour à la ligne (TextWrapped) qui passe des plages de ligne.
				/**
				 * @fn AddTextRange
				 * @brief Dessine la sous-chaîne [begin, end) sans troncature (brique du retour à la ligne de
				 * TextWrapped).
				 * @param face La face NKFont.
				 * @param texId La texture de l'atlas de la face.
				 * @param baseline Ligne de base du premier glyphe, en pixels.
				 * @param begin Début du texte UTF-8.
				 * @param end Fin exclue.
				 * @param col La couleur.
				 */
				void AddTextRange(const NkFont *face, uint32 texId, const NkVec2 &baseline, const char *begin,
								  const char *end, const NkColor &col) noexcept;

			private:
				NkGuiDrawCmd &CurCmd(uint32 texId) noexcept;
				uint32 Vtx(const NkVec2 &p, const NkVec2 &uv, uint32 col) noexcept;
				void Sort(uint32 a, uint32 b, uint32 c, uint32 texId) noexcept;
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIDRAWLIST_H__
