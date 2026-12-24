#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiIcons.h
// @Brief   Jeu d'icones NKGui — le MECANISME, jamais le vocabulaire.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// ── POURQUOI CE FICHIER EXISTE ───────────────────────────────────────────────
// Mesure du 2026-08-18 : il n'existait AUCUN moyen de dessiner un pictogramme
// dans NKGui. Consequences payees deux fois :
//   - NKCraft tient 102 glyphes (`NkIcon`, une texture PAR icone) ;
//   - NKCode en tient 91 autres, de son cote ;
//   - `Nogee/Panels/AssetBrowser.cpp` dessine `AddRectFilled(iconRect, ...)` —
//     un rectangle colore LA OU LA PLANCHE MONTRE UN PICTOGRAMME.
// Soit 193 glyphes definis deux fois, et une application qui s'en passe. C'est
// le meme motif que MouDraw.h / NkoungDraw.h, une couche plus haut.
//
// ── LA REGLE QUI COMMANDE LA CONCEPTION ──────────────────────────────────────
// **NKGui ne connait AUCUN nom d'icone, et n'en connaitra jamais.** Pas
// d'`enum NkGuiIcon`, pas de « dossier », pas de « engrenage ». Le vocabulaire
// appartient au projet, et devra survivre a la declaration de NkUIDesign
// (qui portera aussi le ROLE et l'ARBRE DE SOUS-ELEMENTS, et qui DESSINERA les
// icones). Figer une enumeration ici, ce serait ecrire du code a defaire.
//
// Donc : l'application fournit son jeu ET sa table de noms ; la bibliotheque
// rend une **POIGNEE OPAQUE** dont la valeur n'a aucun sens en dehors du jeu qui
// l'a produite. On dessine par poignee, jamais par enumeration.
//
// ── DEUX SOURCES, UNE SEULE POIGNEE ──────────────────────────────────────────
// Un glyphe est de l'une ou l'autre nature, et l'appelant ne s'en occupe pas :
//
//   Bitmap  une decoupe d'un atlas deja rasterise. C'est ce qui EXISTE
//           aujourd'hui (NKCraft, NKCode) — le mecanisme doit l'accepter,
//           sinon rien ne migre.
//   Path    des CONTOURS vectoriels, exprimes dans une boite unite [0,1]^2 et
//           mis a l'echelle du rect demande au moment du dessin.
//
// **Le vectoriel est la source, la rasterisation une etape de SORTIE** (Rodolf,
// 2026-08-18). Un glyphe `Path` se recolore par jeton de theme sans qu'on
// livre un atlas par couleur, suit le facteur DPI **sans flou** (il n'y a aucun
// echantillonnage : on emet la geometrie a la taille finale), et **reste
// editable** dans NkUIDesign — c'est la demande. Les deux primitives qui le
// rendent possible existent deja : `AddConvexPolyFilled` et `AddPolyline`.
// -----------------------------------------------------------------------------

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
		 * @brief Poignée opaque d'un glyphe d'icône, valable seulement dans le jeu qui l'a rendue.
		 * @note Elle embarque l'identifiant du jeu : présentée à un autre jeu, elle est rejetée au lieu de dessiner
		 *       le mauvais glyphe.
		 */
		struct NkGuiIconHandle {
				uint32 v = 0; ///< 0 = invalide

				/**
				 * @brief Indique si la poignée désigne un glyphe.
				 * @return Faux pour la poignée nulle (valeur 0).
				 */
				bool Valid() const noexcept {
					return v != 0u;
				}
		};

		/**
		 * @brief Compare deux poignées.
		 * @param a Première poignée.
		 * @param b Seconde poignée.
		 * @return Vrai si elles ont la même valeur.
		 */
		NKENTSEU_NKGUI_API_INLINE bool operator==(const NkGuiIconHandle &a, const NkGuiIconHandle &b) noexcept {
			return a.v == b.v;
		}
		/**
		 * @brief Compare deux poignées.
		 * @param a Première poignée.
		 * @param b Seconde poignée.
		 * @return Vrai si leurs valeurs diffèrent.
		 */
		NKENTSEU_NKGUI_API_INLINE bool operator!=(const NkGuiIconHandle &a, const NkGuiIconHandle &b) noexcept {
			return a.v != b.v;
		}

		/**
		 * @brief Ce qu'un appel de dessin a REELLEMENT fait. Rendu explicite parce
		 * qu'un glyphe manquant doit se CONSTATER, pas se deviner : un carre
		 * muet a la place d'une icone est exactement le defaut qu'on corrige.
		 */
		enum class NkGuiIconDraw : uint8 {
			None = 0, ///< rien dessine (poignee invalide, etrangere, ou rect nul)
			Glyph,	  ///< le glyphe demande
			Fallback  ///< le glyphe de SECOURS — la demande n'a pas abouti, et on le dit
		};

		/**
		 * @brief Source d'un glyphe d'icône : découpe d'un atlas (`Bitmap`) ou contours vectoriels (`Path`).
		 */
		enum class NkGuiIconKind : uint8 {
			Bitmap = 0, ///< decoupe d'un atlas rasterise
			Path		///< contours vectoriels (boite unite), mis a l'echelle au dessin
		};

		/**
		 * @brief Un contour d'un glyphe vectoriel. Les points vivent dans le tampon du
		 * jeu ; ceux-ci sont exprimes dans la **boite unite [0,1]^2**, y vers le
		 * bas — donc independants de la taille finale et du DPI.
		 */
		struct NkGuiIconContour {
				int32 first = 0; ///< 1er point dans le tampon du jeu
				int32 count = 0;
				bool filled = true;		 ///< true : rempli (convexe) ; false : trait
				bool closed = true;		 ///< trait : relie le dernier point au premier
				float32 thickness = 0.08f; ///< trait : epaisseur en UNITES DE BOITE
										   ///< (x min(w,h) au dessin -> suit l'echelle)
		};

		/**
		 * @brief Un glyphe. `name` n'est lu que par `Find` ; passe ce point, tout est
		 * poignee.
		 */
		struct NkGuiIconGlyph {
				char name[NkGuiIconNameMax] = {};
				NkGuiIconKind kind = NkGuiIconKind::Bitmap;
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
		 * @brief Jeu d'icônes de l'application : des glyphes nommés (découpes d'atlas ou contours vectoriels),
		 * résolus en poignées.
		 * @note L'application le remplit au démarrage, résout ses poignées une fois, puis ne manipule plus que des
		 *       poignées.
		 */
		class NKENTSEU_NKGUI_CLASS_EXPORT NkGuiIconSet {
			public:
				/**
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
				 * @brief Resout un nom. Poignee invalide si inconnu. C'est le SEUL
				 * endroit ou un nom de glyphe circule.
				 * @param name Le nom du glyphe.
				 * @return Sa poignée, ou une poignée invalide si le nom est inconnu.
				 */
				NkGuiIconHandle Find(const char *name) const noexcept;

				/**
				 * @brief Glyphe de secours, choisi par l'APPLICATION (elle seule sait
				 * lequel de ses dessins veut dire « manquant »). Non defini : une
				 * demande qui echoue ne dessine RIEN.
				 * @param h La poignée du glyphe de secours.
				 */
				void SetFallback(NkGuiIconHandle h) noexcept;
				/**
				 * @brief Le glyphe de secours choisi par l'application.
				 * @return Sa poignée ; invalide s'il n'est pas défini.
				 */
				NkGuiIconHandle Fallback() const noexcept {
					return mFallback;
				}

				/**
				 * @brief Nombre de glyphes du jeu.
				 * @return Le nombre de glyphes, bitmaps et vectoriels.
				 */
				int32 Count() const noexcept {
					return static_cast<int32>(mGlyphs.Size());
				}
				/**
				 * @brief Texture de l'atlas du jeu.
				 * @return L'identifiant posé par NkGuiIconSet::Reset.
				 */
				uint32 TexId() const noexcept {
					return mTexId;
				}
				/**
				 * @brief Dimensions de l'atlas, en pixels — necessaires pour normaliser
				 * les UV d'un glyphe `Bitmap`. 0 pour un jeu purement vectoriel.
				 * @return La largeur posée par NkGuiIconSet::Reset.
				 */
				int32 AtlasW() const noexcept {
					return mAtlasW;
				}
				/**
				 * @brief Hauteur de l'atlas, en pixels.
				 * @return La hauteur posée par NkGuiIconSet::Reset.
				 */
				int32 AtlasH() const noexcept {
					return mAtlasH;
				}
				/**
				 * @brief Glyphe derriere une poignee, ou nullptr si la poignee est
				 * invalide ou ETRANGERE a ce jeu.
				 * @param h La poignée.
				 * @return Le glyphe, possédé par le jeu, ou nul si la poignée est invalide ou étrangère.
				 */
				const NkGuiIconGlyph *Glyph(NkGuiIconHandle h) const noexcept;
				/**
				 * @brief Enumeration par indice — pour un inspecteur, un serialiseur ou
				 * le futur NkUIDesign, qui doit pouvoir LISTER et EDITER ce que
				 * l'application a declare.
				 * @param index Indice du glyphe, de 0 à Count() - 1.
				 * @return Le glyphe, ou nul hors des bornes.
				 */
				const NkGuiIconGlyph *GlyphAt(int32 index) const noexcept;
				/**
				 * @brief Énumération des contours vectoriels par indice (inspecteur, sérialiseur).
				 * @param index Indice du contour.
				 * @return Le contour, ou nul hors des bornes.
				 */
				const NkGuiIconContour *ContourAt(int32 index) const noexcept;
				/**
				 * @brief Les points de tous les contours, contigus, dans la boîte unité.
				 * @return Le premier point, ou nul si le jeu n'en a aucun.
				 */
				const NkVec2 *Points() const noexcept {
					return mPoints.Size() ? &mPoints[0] : nullptr;
				}
				/**
				 * @brief Nombre total de points des contours.
				 * @return Le nombre de points.
				 */
				int32 PointCount() const noexcept {
					return static_cast<int32>(mPoints.Size());
				}

			private:
				NkVector<NkGuiIconGlyph> mGlyphs;
				NkVector<NkGuiIconContour> mContours;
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
