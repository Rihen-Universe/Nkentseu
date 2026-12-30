/**
 * @file NkGuiFont.h
 * @brief La police de NKGui : une enveloppe mince sur NKFont (atlas, glyphes, mesures).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIFONT_H__
#define __NKENTSEU_NKGUI_NKGUIFONT_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiFont
		 * @brief Police de NKGui : une face NKFont et son atlas alpha8, à téléverser par le dorsal sous un
		 * identifiant stable.
		 * @note Ni copiable ni affectable : l'atlas possède la face et les pixels.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiFont {
				NkFontAtlas atlas;			///< possède la texture + les glyphes
				NkFont *face = nullptr;		///< face produite (détenue par l'atlas)
				uint32 texId = 0x4E4B4654u; ///< 'NKFT' : id stable pour le backend
				uint8 *pixels = nullptr;	///< atlas alpha8 (détenu par l'atlas)
				int32 atlasW = 0; ///< Largeur de l'atlas, en pixels.
				int32 atlasH = 0; ///< Hauteur de l'atlas, en pixels.
				bool dirty = false; ///< à (ré)uploader côté backend

				/// @brief (26/10) LES IDEOGRAMMES A LA DEMANDE : ce que la police a charge (pour se refaire a
				///        l'identique,
				/// ideogrammes compris), et l'etat de son repli CJK
				bool fromFile = false;
				NkEmbeddedFontId idLoaded = NkEmbeddedFontId::NK_EmbeddedFontId_Inter; ///< Police embarquée chargée.
				char pathLoaded[600] = {}; ///< Chemin de la police chargée depuis un fichier.
				float32 sizeLoaded = 0.f; ///< Taille de la police chargée, en pixels.
				bool externalFallbacks = false; ///< Vrai si les polices de repli externes sont chargées.
				bool cjkLoaded = false;	 ///< l'atlas porte les ideogrammes
				bool cjkRequest = false; ///< un texte affiche en a demande (NkGuiFontsReportText)

				// (19/11/2026) CE QUE LE CHARGEMENT APPLIQUE A L'ATLAS : a poser AVANT LoadEmbedded / LoadFromFile ; un
				// rechargement (ideogrammes a la demande) les garde. Par defaut : l'atlas d'avant, a l'identique.
				/// @brief Position sous le pixel : 0 = non ; N >= 2 = N positions par pixel (NkFontConfig::subpixelH).
				int32 subPixel = 0;
				/// @brief Contour par distance, en pixels : la face dessine le glyphe DILATE (NkFontConfig::contourPx).
				float32 contourPx = 0.f;
				/// @brief Plages de glyphes (paires debut, fin, terminees par 0) ; nullptr = celles de l'interface.
				const uint32 *ranges = nullptr;
				/// @brief (27/11/2026, scripts-22, la nettete du texte) Le texte NET : rasterise au pixel (oversampleH
				///        = 1 :
				/// un texel par pixel, calé par AddText ; avant : deux texels par pixel, que le filtre du GPU melange),
				/// sans effet avec `subPixel`. Faux (defaut) : l'atlas d'avant, a l'identique.
				bool sharp = false;
				/// @brief La courbe de couverture (NkFontConfig::coverageGamma) ; 1 (defaut) : aucune.
				float32 coverageGamma = 1.f;
				/// @brief (27/11/2026) Le CALAGE VERTICAL sur la grille des pixels (NkFontConfig::verticalSnapping
				/// : la ligne de base, la hauteur d'x, les capitales sur des rangees entieres). Faux (defaut) : l'atlas
				/// d'avant, a l'identique.
				bool verticalAlignment = false;
				/// @brief Les HAMPES sur la grille (NkFontConfig::stemSnapping : les fûts verticaux sur des
				/// colonnes entieres) ; ne vaut qu'avec `nette`. Faux (defaut) : l'atlas d'avant, a l'identique.
				bool stemAlignment = false;
				/// @brief Le CONTRASTE de couverture (NkFontConfig::coverageContrast, k dans [0, 1]) ; 0
				/// (defaut) : aucun.
				float32 coverageContrast = 0.f;

				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkGuiFont() = default;
				/// @brief Libère la police.
				~NkGuiFont();
				/// @brief Copie interdite : la police possède ses ressources.
				NkGuiFont(const NkGuiFont &) = delete;
				/// @brief Affectation interdite, pour la même raison.
				NkGuiFont &operator=(const NkGuiFont &) = delete;

				// Charge une police embarquée à la taille donnée + construit l'atlas.
				// extFallback=false : n'incorpore AUCUN repli externe (broad/CJK/emoji = plusieurs
				// milliers de glyphes) : pour les polices MONOSPACE (code) : atlas minuscule =>
				// reconstruction RAPIDE au zoom (l'interface, elle, garde les replis complets).
				/**
				 * @fn LoadEmbedded
				 * @brief Charge une police embarquée à la taille donnée et construit l'atlas.
				 * @param id La police embarquée à charger.
				 * @param sizePx Taille de la police, en pixels.
				 * @param extFallback Vrai : fusionne les polices de repli externes (NkSetFallbackFontPaths) ; faux :
				 *        aucune, pour un atlas minuscule et vite reconstruit (polices à chasse fixe du code).
				 * @return Vrai si l'atlas est construit et porte des pixels (`dirty` passe alors à vrai).
				 * @note Rechargeable : l'atlas est vidé avant ; `texId` ne change pas.
				 */
				bool LoadEmbedded(NkEmbeddedFontId id, float32 sizePx, bool extFallback = true) noexcept;

				// Charge une police depuis un fichier TTF/OTF (ex. police système Windows).
				// Rechargeable : réinitialise l'atlas avant. Conserve `texId` (ré-upload).
				/**
				 * @fn LoadFromFile
				 * @brief Charge une police depuis un fichier TTF ou OTF et construit l'atlas.
				 * @param path Chemin du fichier ; nul ou vide : échec.
				 * @param sizePx Taille de la police, en pixels ; 16 si elle n'est pas positive.
				 * @param extFallback Vrai : fusionne les polices de repli externes ; faux : aucune.
				 * @return Vrai si l'atlas est construit et porte des pixels (`dirty` passe alors à vrai).
				 * @note Rechargeable : l'atlas est vidé avant ; `texId` ne change pas, le dorsal téléverse de
				 *       nouveau.
				 */
				bool LoadFromFile(const char *path, float32 sizePx, bool extFallback = true) noexcept;

				/**
				 * @fn Face
				 * @brief La face NKFont chargée, possédée par l'atlas.
				 * @return La face, ou nul si aucune police n'est chargée.
				 */
				const NkFont *Face() const noexcept {
					return face;
				}

				/**
				 * @fn TexId
				 * @brief L'identifiant de texture de l'atlas, stable d'un chargement à l'autre.
				 * @return L'identifiant que le dorsal associe à la texture téléversée.
				 */
				uint32 TexId() const noexcept {
					return texId;
				}

				/**
				 * @fn Valid
				 * @brief Indique si une face est chargée.
				 * @return Vrai si `Face()` n'est pas nul.
				 */
				bool Valid() const noexcept {
					return face != nullptr;
				}

				/**
				 * @fn Ascent
				 * @brief Hauteur au-dessus de la ligne de base, en pixels.
				 * @return L'ascendante de la face, ou 0 sans police.
				 */
				float32 Ascent() const noexcept {
					return face ? face->ascent : 0.f;
				}

				/**
				 * @fn Descent
				 * @brief Descendante de la face, en pixels : la valeur `NkFont::descent` telle quelle.
				 * @return La descendante de la face, ou 0 sans police.
				 */
				float32 Descent() const noexcept {
					return face ? face->descent : 0.f;
				}

				/**
				 * @fn LineHeight
				 * @brief Avance d'une ligne à la suivante, en pixels.
				 * @return L'interligne de la face, ou 0 sans police.
				 */
				float32 LineHeight() const noexcept {
					return face ? face->lineAdvance : 0.f;
				}

				/**
				 * @fn MeasureWidth
				 * @brief Mesure la largeur d'un texte UTF-8 terminé par zéro.
				 * @param s Le texte ; nul rend 0.
				 * @return La largeur en pixels, ou 0 sans police.
				 */
				float32 MeasureWidth(const char *s) const noexcept {
					return (face && s) ? face->CalcTextSizeX(s) : 0.f;
				}

				/**
				 * @fn MeasureWidth
				 * @brief Mesure la sous-chaine [s, end) : meme moteur, `CalcTextSizeX`
				 * accepte deja une borne. Sert a la convention `##id` des
				 * libelles : on mesure la partie AFFICHEE, jamais l'identifiant.
				 * @param s Début du texte UTF-8 ; nul rend 0.
				 * @param end Fin exclue du texte.
				 * @return La largeur en pixels de [s, end), ou 0 sans police.
				 */
				float32 MeasureWidth(const char *s, const char *end) const noexcept {
					return (face && s) ? face->CalcTextSizeX(s, end) : 0.f;
				}
		};

		// Polices de REPLI EXTERNES (fichiers .ttf charges au runtime) : tout glyphe
		// absent des polices principales (Inter/DejaVu) y est cherche. Roles :
		//   broad : large couverture (latin etendu, grec, cyrillique, hebreu, arabe, symboles)
		//   cjk   : ideogrammes (中文/日本語/한국어), volumineux, opt-in
		//   emoji : emoji monochrome
		// A poser par l'APPLICATION (ex. NKCode, depuis son dossier data/fonts) AVANT
		// de charger les polices. Un chemin nullptr/vide = role desactive.
		/**
		 * @fn NkSetFallbackFontPaths
		 * @brief Pose les polices de repli externes, cherchées pour tout glyphe absent des polices principales.
		 * @param broad Fichier de large couverture (latin étendu, grec, cyrillique, hébreu, arabe, symboles) ; nul ou
		 *        vide : rôle désactivé.
		 * @param cjk Fichier des idéogrammes chinois, japonais et coréens ; nul ou vide : rôle désactivé.
		 * @param emoji Fichier des emoji monochromes ; nul ou vide : rôle désactivé.
		 * @note À appeler par l'application AVANT de charger les polices.
		 */
		NKENTSEU_NKGUI_API void NkSetFallbackFontPaths(const char *broad, const char *cjk, const char *emoji) noexcept;

		// ── (26/10) LES IDEOGRAMMES (CJK) A LA DEMANDE ─────────────────────────────
		// Mesure du 26/10 (NKCraft, tests/sonde_demarrage.py) : l'atlas d'Inter avec le repli CJK coutait ~570 ms
		// avant la premiere image, pour des ideogrammes que l'interface affiche rarement (un nom de fichier chinois).
		// Desormais, une police a replis externes se construit SANS les ideogrammes ; le premier texte AFFICHE qui en
		// contient (NkGuiDrawList, NkGuiFontsReportText) les demande, et l'atlas se refait ENTRE deux images
		// (NkGuiFontsApplyRequests, appele en debut d'image par le rendu) : le texte s'affiche juste des
		// l'image suivante. Le texte latin est rendu a l'identique (memes glyphes, meme rasterisation).
		// `NK_POLICE_CJK=immediat` : l'ancien chemin (les ideogrammes des le chargement).
		/**
		 * @fn NkSetCjkOnDemand
		 * @brief Choisit si les idéogrammes se chargent à la demande (premier texte affiché qui en porte) ou dès le
		 * chargement.
		 * @param aTheRequest Vrai : à la demande ; faux : dès le chargement (l'ancien chemin).
		 * @note Sans cet appel, la variable NK_POLICE_CJK décide au premier usage (« immediat » : dès le chargement).
		 */
		NKENTSEU_NKGUI_API void NkSetCjkOnDemand(bool aTheRequest) noexcept;
		/**
		 * @fn NkCjkOnDemand
		 * @brief Indique si les idéogrammes se chargent à la demande.
		 * @return Vrai à la demande ; lu dans NK_POLICE_CJK au premier appel si NkSetCjkOnDemand n'a rien posé.
		 */
		NKENTSEU_NKGUI_API bool NkCjkOnDemand() noexcept;
		/**
		 * @fn NkGuiFontsReportText
		 * @brief Un texte va etre affiche avec `face` : s'il porte un ideogramme absent de la face, la police qui la
		 * possede le demande. Cout : un passage sur les octets du texte, rien sans octet >= 0xE2.
		 * @param face La face qui va afficher le texte.
		 * @param start Début du texte UTF-8.
		 * @param end Fin exclue du texte.
		 */
		NKENTSEU_NKGUI_API void NkGuiFontsReportText(const NkFont *face, const char *start, const char *end) noexcept;
		/**
		 * @typedef NkGuiUploadFont
		 * @brief Refait les polices qui ont demande les ideogrammes ; `televerser` renvoie chaque atlas refait au GPU
		 * (meme texId). Rend le nombre de polices refaites. A appeler hors d'une image (aucune face n'est en usage).
		 */
		using NkGuiUploadFont = bool (*)(uint32 texId, const uint8 *pixels, int32 w, int32 h, void *user);
		/**
		 * @fn NkGuiFontsApplyRequests
		 * @brief Refait, avec les idéogrammes, l'atlas des polices qui les ont demandés.
		 * @param upload Rappel qui renvoie chaque atlas refait au GPU sous le même `texId` ; nul : aucun envoi.
		 * @param user Donnée passée telle quelle au rappel.
		 * @return Le nombre de polices refaites, réussies ou non ; 0 sous la contre-épreuve NK_POLICE_CJK=sans-repli.
		 * @note À appeler hors d'une image, quand aucune face n'est en usage.
		 */
		NKENTSEU_NKGUI_API uint32 NkGuiFontsApplyRequests(NkGuiUploadFont upload, void *user) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIFONT_H__
