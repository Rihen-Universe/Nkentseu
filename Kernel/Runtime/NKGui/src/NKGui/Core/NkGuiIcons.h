// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIICONS_H__
#define __NKENTSEU_NKGUI_NKGUIICONS_H__
// -----------------------------------------------------------------------------
// @File    NkGuiIcons.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiIcons.h
 * @brief Le jeu d'icônes : le mécanisme de dessin, jamais le vocabulaire, qui appartient à chaque application.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-icones.md
 * @ingroup NKGui
 */

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiDrawList;

		/// Longueur maximale d'un nom de glyphe, copie DANS le jeu. Bornee pour
		/// ne dependre d'aucune duree de vie cote appelant : l'application peut
		/// construire ses noms sur la pile.
		static constexpr int32 NkGuiIconNameMax = 48;

		// ── POIGNEE OPAQUE ───────────────────────────────────────────────────
		// Sa valeur n'a AUCUN sens hors du jeu qui l'a rendue, et c'est
		// volontaire. Elle embarque l'identifiant du jeu : une poignee presentee
		// au mauvais jeu est REJETEE au lieu de dessiner silencieusement le
		// mauvais glyphe (le defaut le plus penible a diagnostiquer).
		/**
		 * @struct NkGuiIconHandle
		 * @brief Poignée opaque d'un glyphe d'icône, valable seulement dans le jeu qui l'a rendue.
		 * @note Elle embarque l'identifiant du jeu : présentée à un autre jeu, elle est rejetée au lieu de dessiner
		 *       le mauvais glyphe.
		 */
		struct NkGuiIconHandle {
				uint32 v = 0; ///< 0 = invalide

				/**
				 * @fn Valid
				 * @brief Indique si la poignée désigne un glyphe.
				 * @return Faux pour la poignée nulle (valeur 0).
				 */
				bool Valid() const noexcept {
					return v != 0u;
				}
		};

		/**
		 * @fn operator==
		 * @brief Compare deux poignées.
		 * @param a Première poignée.
		 * @param b Seconde poignée.
		 * @return Vrai si elles ont la même valeur.
		 */
		NKENTSEU_NKGUI_API_INLINE bool operator==(const NkGuiIconHandle &a, const NkGuiIconHandle &b) noexcept {
			return a.v == b.v;
		}

		/**
		 * @fn operator!=
		 * @brief Compare deux poignées.
		 * @param a Première poignée.
		 * @param b Seconde poignée.
		 * @return Vrai si leurs valeurs diffèrent.
		 */
		NKENTSEU_NKGUI_API_INLINE bool operator!=(const NkGuiIconHandle &a, const NkGuiIconHandle &b) noexcept {
			return a.v != b.v;
		}

		/**
		 * @enum NkGuiIconDraw
		 * @brief Ce qu'un appel de dessin a REELLEMENT fait. Rendu explicite parce
		 * qu'un glyphe manquant doit se CONSTATER, pas se deviner : un carre
		 * muet a la place d'une icone est exactement le defaut qu'on corrige.
		 */
		enum class NkGuiIconDraw : uint8 {
			NK_GuiIconDraw_None = 0, ///< rien dessine (poignee invalide, etrangere, ou rect nul)
			NK_GuiIconDraw_Glyph,	 ///< le glyphe demande
			NK_GuiIconDraw_Fallback	 ///< le glyphe de SECOURS — la demande n'a pas abouti, et on le dit
		};

		/**
		 * @enum NkGuiIconKind
		 * @brief Source d'un glyphe d'icône : découpe d'un atlas (`Bitmap`) ou contours vectoriels (`Path`).
		 */
		enum class NkGuiIconKind : uint8 {
			NK_GuiIconKind_Bitmap = 0, ///< decoupe d'un atlas rasterise
			NK_GuiIconKind_Path		   ///< contours vectoriels (boite unite), mis a l'echelle au dessin
		};

		/**
		 * @struct NkGuiIconContour
		 * @brief Un contour d'un glyphe vectoriel. Les points vivent dans le tampon du
		 * jeu ; ceux-ci sont exprimes dans la **boite unite [0,1]^2**, y vers le
		 * bas — donc independants de la taille finale et du DPI.
		 */
		struct NkGuiIconContour {
				int32 first = 0; ///< 1er point dans le tampon du jeu
				int32 count = 0;
				bool filled = true;		   ///< true : rempli (convexe) ; false : trait
				bool closed = true;		   ///< trait : relie le dernier point au premier
				float32 thickness = 0.08f; ///< trait : epaisseur en UNITES DE BOITE
										   ///< (x min(w,h) au dessin -> suit l'echelle)
		};

		/**
		 * @struct NkGuiIconGlyph
		 * @brief Un glyphe. `name` n'est lu que par `Find` ; passe ce point, tout est
		 * poignee.
		 */
		struct NkGuiIconGlyph {
				char name[NkGuiIconNameMax] = {};
				NkGuiIconKind kind = NkGuiIconKind::NK_GuiIconKind_Bitmap;
				// ── Bitmap ──
				int32 x = 0, y = 0, w = 0, h = 0; ///< pixels dans l'atlas
				uint32 texId = 0;				  ///< 0 = la texture du jeu
				// ── Path ──
				int32 firstContour = 0, contourCount = 0;
		};

		// ── LE JEU D'ICONES ──────────────────────────────────────────────────
		// L'application le remplit au demarrage, resout ses poignees UNE fois,
		// puis ne manipule plus que des poignees.
		/**
		 * @class NkGuiIconSet
		 * @brief Jeu d'icônes de l'application : des glyphes nommés (découpes d'atlas ou contours vectoriels),
		 * résolus en poignées.
		 * @note L'application le remplit au démarrage, résout ses poignées une fois, puis ne manipule plus que des
		 *       poignées.
		 */
		class NKENTSEU_NKGUI_CLASS_EXPORT NkGuiIconSet {
			public:
				/**
				 * @fn Reset
				 * @brief Vide le jeu et lui attribue un identifiant NEUF : les poignees
				 * rendues avant deviennent etrangeres, donc rejetees — jamais
				 * reinterpretees. `texId`/`atlasW`/`atlasH` ne servent qu'aux
				 * glyphes `Bitmap` ; un jeu 100 % vectoriel passe `Reset(0,0,0)`.
				 * @param texId Texture de l'atlas des glyphes `Bitmap` ; 0 pour un jeu tout vectoriel.
				 * @param atlasW Largeur de l'atlas, en pixels.
				 * @param atlasH Hauteur de l'atlas, en pixels.
				 */
				void Reset(uint32 texId = 0u, int32 atlasW = 0, int32 atlasH = 0) noexcept;

				// ── Source 1 : atlas rasterise (ce qui existe deja) ──────────
				/**
				 * @fn AddBitmap
				 * @brief Ajoute une decoupe et rend sa poignee. Poignee invalide si le nom
				 * est vide, la region degeneree, ou hors de l'atlas.
				 * `texId` = 0 : la region utilise la texture du jeu. Une texture
				 * par region est permise — c'est le modele « une texture par
				 * icone » de NKCraft, qui passe donc sans rien changer.
				 * Un nom deja present est REMPLACE, poignee conservee : recharger
				 * un jeu n'invalide pas ce que l'application tient.
				 * @param name Nom du glyphe, au plus NkGuiIconNameMax - 1 octets ; vide : refusé.
				 * @param x Colonne de la région dans l'atlas, en pixels.
				 * @param y Rangée de la région dans l'atlas, en pixels.
				 * @param w Largeur de la région, en pixels.
				 * @param h Hauteur de la région, en pixels.
				 * @param texId Texture propre à la région ; 0 : celle du jeu.
				 * @return La poignée du glyphe, ou une poignée invalide si le nom est vide ou la région dégénérée ou
				 *         hors de l'atlas.
				 */
				NkGuiIconHandle AddBitmap(const char *name, int32 x, int32 y, int32 w, int32 h,
										  uint32 texId = 0u) noexcept;

				// ── Source 2 : contours vectoriels (la source a terme) ───────
				/**
				 * @fn AddPath
				 * @brief Ouvre un glyphe vectoriel VIDE et rend sa poignee. Les contours
				 * s'ajoutent ensuite par `AddContour`, qui n'agit que sur le
				 * DERNIER glyphe vectoriel ouvert (les contours d'un glyphe sont
				 * contigus) — `AddContour` le refuse autrement plutot que de
				 * melanger deux dessins en silence.
				 * @param name Nom du glyphe ; vide : refusé.
				 * @return La poignée du glyphe ouvert, ou une poignée invalide.
				 */
				NkGuiIconHandle AddPath(const char *name) noexcept;
				/**
				 * @fn AddContour
				 * @brief Ajoute un contour au glyphe vectoriel ouvert. Points dans la
				 * BOITE UNITE [0,1]^2. `filled` : rempli (le contour doit etre
				 * convexe) ou trait d'epaisseur `thickness` (unites de boite).
				 * @param h La poignée du DERNIER glyphe vectoriel ouvert ; toute autre est refusée.
				 * @param pts Les points du contour, dans la boîte unité [0,1]².
				 * @param n Nombre de points : au moins 2, au moins 3 pour un remplissage.
				 * @param filled Vrai : contour rempli (convexe) ; faux : trait.
				 * @param thickness Épaisseur du trait, en unités de la boîte.
				 * @param closed Vrai pour fermer le trait.
				 * @return Faux si le contour est refusé (points absents ou trop peu nombreux, glyphe qui n'est pas le
				 *         dernier ouvert).
				 */
				bool AddContour(NkGuiIconHandle h, const NkVec2 *pts, int32 n, bool filled = true,
								float32 thickness = 0.08f, bool closed = true) noexcept;

				/**
				 * @fn Find
				 * @brief Resout un nom. Poignee invalide si inconnu. C'est le SEUL
				 * endroit ou un nom de glyphe circule.
				 * @param name Le nom du glyphe.
				 * @return Sa poignée, ou une poignée invalide si le nom est inconnu.
				 */
				NkGuiIconHandle Find(const char *name) const noexcept;

				/**
				 * @fn SetFallback
				 * @brief Glyphe de secours, choisi par l'APPLICATION (elle seule sait
				 * lequel de ses dessins veut dire « manquant »). Non defini : une
				 * demande qui echoue ne dessine RIEN.
				 * @param h La poignée du glyphe de secours.
				 */
				void SetFallback(NkGuiIconHandle h) noexcept;

				/**
				 * @fn Fallback
				 * @brief Le glyphe de secours choisi par l'application.
				 * @return Sa poignée ; invalide s'il n'est pas défini.
				 */
				NkGuiIconHandle Fallback() const noexcept {
					return mFallback;
				}

				/**
				 * @fn Count
				 * @brief Nombre de glyphes du jeu.
				 * @return Le nombre de glyphes, bitmaps et vectoriels.
				 */
				int32 Count() const noexcept {
					return static_cast<int32>(mGlyphs.Size());
				}

				/**
				 * @fn TexId
				 * @brief Texture de l'atlas du jeu.
				 * @return L'identifiant posé par NkGuiIconSet::Reset.
				 */
				uint32 TexId() const noexcept {
					return mTexId;
				}

				/**
				 * @fn AtlasW
				 * @brief Dimensions de l'atlas, en pixels — necessaires pour normaliser
				 * les UV d'un glyphe `Bitmap`. 0 pour un jeu purement vectoriel.
				 * @return La largeur posée par NkGuiIconSet::Reset.
				 */
				int32 AtlasW() const noexcept {
					return mAtlasW;
				}

				/**
				 * @fn AtlasH
				 * @brief Hauteur de l'atlas, en pixels.
				 * @return La hauteur posée par NkGuiIconSet::Reset.
				 */
				int32 AtlasH() const noexcept {
					return mAtlasH;
				}

				/**
				 * @fn Glyph
				 * @brief Glyphe derriere une poignee, ou nullptr si la poignee est
				 * invalide ou ETRANGERE a ce jeu.
				 * @param h La poignée.
				 * @return Le glyphe, possédé par le jeu, ou nul si la poignée est invalide ou étrangère.
				 */
				const NkGuiIconGlyph *Glyph(NkGuiIconHandle h) const noexcept;
				/**
				 * @fn GlyphAt
				 * @brief Enumeration par indice — pour un inspecteur, un serialiseur ou
				 * le futur NkUIDesign, qui doit pouvoir LISTER et EDITER ce que
				 * l'application a declare.
				 * @param index Indice du glyphe, de 0 à Count() - 1.
				 * @return Le glyphe, ou nul hors des bornes.
				 */
				const NkGuiIconGlyph *GlyphAt(int32 index) const noexcept;
				/**
				 * @fn ContourAt
				 * @brief Énumération des contours vectoriels par indice (inspecteur, sérialiseur).
				 * @param index Indice du contour.
				 * @return Le contour, ou nul hors des bornes.
				 */
				const NkGuiIconContour *ContourAt(int32 index) const noexcept;

				/**
				 * @fn Points
				 * @brief Les points de tous les contours, contigus, dans la boîte unité.
				 * @return Le premier point, ou nul si le jeu n'en a aucun.
				 */
				const NkVec2 *Points() const noexcept {
					return mPoints.Size() ? &mPoints[0] : nullptr;
				}

				/**
				 * @fn PointCount
				 * @brief Nombre total de points des contours.
				 * @return Le nombre de points.
				 */
				int32 PointCount() const noexcept {
					return static_cast<int32>(mPoints.Size());
				}

			private:
				NkVector<NkGuiIconGlyph> mGlyphs;
				NkVector<NkGuiIconContour> mOutlines;
				NkVector<NkVec2> mPoints;
				NkGuiIconHandle mFallback;
				uint32 mTexId = 0;
				uint32 mSetId = 0;	  ///< distingue deux jeux — voir NkGuiIconHandle
				int32 mOpenPath = -1; ///< indice du dernier glyphe vectoriel ouvert
				int32 mAtlasW = 0, mAtlasH = 0;
		};

		// ── DESSIN ───────────────────────────────────────────────────────────
		// `Bitmap` : emet un quad dont les UV echantillonnent EXACTEMENT la
		// region declaree. `Path` : emet la geometrie des contours mise a
		// l'echelle de `r` — aucun echantillonnage, donc net a tout facteur DPI.
		//
		// `tint` multiplie l'echantillon (Bitmap) ou colore les contours (Path) :
		// les glyphes se teintent par un JETON DE THEME. Aucune couleur en dur
		// ici — c'est l'appelant qui passe le jeton, volontairement : la
		// bibliotheque ne devine pas le role d'une icone.
		//
		// Le retour dit ce qui s'est passe. Ne pas l'ignorer : c'est lui qui
		// transforme « mon icone n'apparait pas » en fait constatable.
		/**
		 * @fn AddIcon
		 * @brief Dessine une icône dans une liste de dessin : découpe texturée (`Bitmap`) ou géométrie des contours
		 * (`Path`).
		 * @param dl La liste de dessin qui reçoit l'icône.
		 * @param set Le jeu d'icônes.
		 * @param h La poignée du glyphe ; invalide ou étrangère : le glyphe de secours, s'il est défini.
		 * @param r Le rectangle de destination, en pixels.
		 * @param tint Teinte qui multiplie l'échantillon (`Bitmap`) ou colore les contours (`Path`) ; un jeton du
		 *        thème.
		 * @return Ce qui a été dessiné : rien, le glyphe demandé, ou le glyphe de secours.
		 */
		NKENTSEU_NKGUI_API NkGuiIconDraw AddIcon(NkGuiDrawList &dl, const NkGuiIconSet &set, NkGuiIconHandle h,
												 const NkRect &r, const NkColor &tint) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIICONS_H__
