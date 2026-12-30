/**
 * @file NkGuiLayouts.h
 * @brief La section `layout` : les dispositions d'amarrage, écrites dans le document.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-coquille.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUILAYOUTS_H__
#define __NKENTSEU_NKGUI_NKGUILAYOUTS_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGui/Doc/NkGuiTargets.h" // P27 : la cible d'une disposition
#include "NKSerialization/NkGui/NkGuiArchive.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @enum NkGuiSide
		 * @brief Les cinq côtés d'un amarrage. `Centre` n'en est pas un : c'est la
		 * zone qui reste quand les quatre autres ont pris leur part.
		 */
		enum class NkGuiSide : uint8 {
			NK_GuiSide_Center = 0, ///< Au centre.
			NK_GuiSide_Left, ///< À gauche.
			NK_GuiSide_Right, ///< À droite.
			NK_GuiSide_Top, ///< En haut.
			NK_GuiSide_Bottom ///< En bas.
		};

		/**
		 * @struct NkGuiDocking
		 * @brief Un panneau et la place qu'il demande.
		 */
		struct NkGuiDocking {
				NkString panel; ///< le nom que l'hôte connaît
				NkGuiSide side = NkGuiSide::NK_GuiSide_Center; ///< Côté d'ancrage.
				/// @brief La fraction de la zone parente, entre 0 et 1. ⚠️ ABSENTE pour
				/// `center` : le centre prend ce qui reste, il ne se dimensionne
				/// pas. Lui donner une fraction serait lui faire dire deux choses.
				float32 fraction = 0.f;
				bool aFraction = false; ///< Vrai si une fraction est donnée.
		};

		/**
		 * @struct NkGuiLayoutRule
		 * @brief Une disposition nommée : un espace de travail.
		 */
		struct NkGuiLayoutRule {
				NkString name; ///< Nom de la disposition.
				NkVector<NkGuiDocking> dockings; ///< Ancrages de la disposition.
				/// @brief P27 : LA CIBLE DE CETTE DISPOSITION (27/09). `Toutes` = elle vaut
				/// partout, et c'est le défaut.
				///
				/// ⚠️ ELLE EST ICI PARCE QUE L'AMARRAGE EST CE QUI CHANGE LE PLUS D'UNE
				///    PLATEFORME À L'AUTRE. Une colonne d'outils à gauche sur un PC
				///    devient une barre en bas sur un téléphone : ce n'est pas une
				///    question de TAILLE : `sizeRel` ne sait pas déplacer un panneau d'un
				///    bord à l'autre : c'est une question de STRUCTURE. Deux `layout` de
				///    même nom et de cibles différentes cohabitent donc dans un seul
				///    document :
				///
				///     layout "defaut" {                    dock "outils" left 0.16   }
				///     layout "defaut" { platform = Mobile  dock "outils" bottom 0.3  }
				NkGuiTarget target = NkGuiTarget::NK_GuiTarget_All;
		};

		/**
		 * @struct NkGuiLayoutsReport
		 * @brief Ce qu'une lecture a trouvé, et ce qu'elle a REFUSÉ.
		 *
		 * ⚠️ TROIS REFUS DISTINCTS, PARCE QU'ILS N'ONT PAS LA MÊME CAUSE. Un
		 *    côté mal orthographié est une faute d'écriture ; une fraction hors
		 *    de [0,1] est une faute de valeur ; deux centres sont une faute de
		 *    conception. Les confondre rendrait le diagnostic inutile.
		 */
		struct NkGuiLayoutsReport {
				uint32 layouts = 0; ///< Nombre de dispositions lues.
				uint32 dockings = 0; ///< Nombre d'ancrages lus.
				uint32 unknownSides = 0; ///< Nombre de côtés inconnus.
				uint32 fractionsOutOfBounds = 0; ///< Nombre de fractions hors bornes.
				uint32 multipleCenters = 0; ///< Nombre de centres en trop.
				NkVector<NkString> rejected; ///< Éléments refusés.

				/**
				 * @fn Own
				 * @brief Indique si la lecture des dispositions n'a rien refusé.
				 * @return Vrai sans côté inconnu, fraction hors de [0,1] ni centre multiple.
				 */
				bool Own() const noexcept {
					return unknownSides == 0u && fractionsOutOfBounds == 0u && multipleCenters == 0u;
				}
		};

		/**
		 * @fn NkGuiReadLayouts
		 * @brief Lit toutes les sections `layout` d'un document.
		 *
		 * ⚠️ ELLE N'EFFACE PAS `out`. Un espace de travail peut se composer de
		 *    plusieurs documents : celui de l'application et un commun. Effacer
		 *    d'office interdirait la composition.
		 * @param doc Le document, une archive .nkgui lue.
		 * @param out Reçoit les dispositions lues, ajoutées à la suite (jamais effacé).
		 * @param report Le rapport, complété des comptes et des refus nommés.
		 * @return Vrai si au moins une section `layout` a été lue ; faux sans corps de document ou sans section.
		 */
		bool NkGuiReadLayouts(const NkArchive &doc, NkVector<NkGuiLayoutRule> &out, NkGuiLayoutsReport &report) noexcept;

		/**
		 * @fn NkGuiSideName
		 * @brief Le nom d'un côté, pour les traces et les messages. Jamais l'inverse :
		 * la lecture se fait par comparaison, pas par cette table.
		 * @param c Le côté.
		 * @return Son nom, une chaîne statique.
		 */
		const char *NkGuiSideName(NkGuiSide c) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NKGui/Doc/NkGuiLayouts.inl"

#endif // __NKENTSEU_NKGUI_NKGUILAYOUTS_H__
