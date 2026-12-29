// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUICIBLES_H__
#define __NKENTSEU_NKGUI_NKGUICIBLES_H__
// -----------------------------------------------------------------------------
// @File    NkGuiCibles.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiCibles.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La cible : un même document porte le design de plusieurs plateformes, et la cible courante choisit.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-cibles.md
 * @ingroup NKGui
 */


#include "NKContainers/String/NkString.h"
#include "NKCore/NkPlatform.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @enum NkGuiTarget
		 * @brief Les familles de plateformes que le FORMAT nomme. Elles sont le miroir des
		 * prédicats de `NkPlatform.h`, jamais une seconde liste.
		 */
		enum class NkGuiTarget : uint8 {
			NK_GuiTarget_All = 0, ///< aucun `platform` écrit : le document vaut partout
			NK_GuiTarget_Desktop, ///< `NkIsDesktop` — Windows, Linux, macOS, BSD
			NK_GuiTarget_Mobile,  ///< `NkIsMobile` — Android, iOS
			NK_GuiTarget_Web,	  ///< `NkIsWeb` — Emscripten
			NK_GuiTarget_Console, ///< `NkIsConsole`
			NK_GuiTarget_Embedded ///< `NkIsEmbedded`
		};

		/**
		 * @fn NkGuiTargetName
		 * @brief Le nom d'une cible, pour les traces et les relevés.
		 *
		 * ⚠️ JAMAIS POUR LA LECTURE. La lecture se fait par comparaison explicite
		 *    (`NkGuiTargetFromName`), pas en parcourant cette table à l'envers : une
		 *    table employée dans les deux sens finit par accepter ce qu'elle ne
		 *    devrait pas, et l'erreur ne se voit que sur une faute de frappe.
		 * @param c La cible.
		 * @return Son nom, une chaîne statique.
		 */
		inline const char *NkGuiTargetName(NkGuiTarget c) noexcept {
			switch (c) {
				case NkGuiTarget::NK_GuiTarget_Desktop:
					return "Bureau";
				case NkGuiTarget::NK_GuiTarget_Mobile:
					return "Mobile";
				case NkGuiTarget::NK_GuiTarget_Web:
					return "Web";
				case NkGuiTarget::NK_GuiTarget_Console:
					return "Console";
				case NkGuiTarget::NK_GuiTarget_Embedded:
					return "Embarque";
				default:
					return "Toutes";
			}
		}

		/**
		 * @fn NkGuiTargetFromName
		 * @brief Lit un nom de cible. Rend faux sur un lexème inconnu — et l'appelant le
		 * COMPTE au lieu d'écarter le widget.
		 *
		 * ⚠️ DEUX GRAPHIES POUR LE BUREAU (`Bureau` et `Desktop`) ET C'EST DÉLIBÉRÉ.
		 *    Le dépôt écrit ses interfaces en français, et ses macros en anglais
		 *    (`NKENTSEU_PLATFORM_DESKTOP`). Refuser l'une des deux aurait fait échouer
		 *    un document sur un mot que le moteur emploie lui-même. `PC` est admis
		 *    pour la même raison : c'est le mot de la demande.
		 * @param n Le nom, non terminé par zéro.
		 * @param size Sa longueur, en octets ; 0 : refusé.
		 * @param out Reçoit la cible reconnue.
		 * @return Vrai si le nom est connu (« Bureau » et « Desktop » sont acceptés tous deux).
		 */
		inline bool NkGuiTargetFromName(const char *n, uint32 size, NkGuiTarget &out) noexcept {
			if (!n || size == 0u)
				return false;

			struct Pair {
					const char *word;
					NkGuiTarget target;
			};

			static const Pair kTable[] = {
				{"Toutes", NkGuiTarget::NK_GuiTarget_All},		  {"All", NkGuiTarget::NK_GuiTarget_All},
				{"Bureau", NkGuiTarget::NK_GuiTarget_Desktop},	  {"Desktop", NkGuiTarget::NK_GuiTarget_Desktop},
				{"PC", NkGuiTarget::NK_GuiTarget_Desktop},		  {"Mobile", NkGuiTarget::NK_GuiTarget_Mobile},
				{"Web", NkGuiTarget::NK_GuiTarget_Web},			  {"Console", NkGuiTarget::NK_GuiTarget_Console},
				{"Embarque", NkGuiTarget::NK_GuiTarget_Embedded}, {"Embedded", NkGuiTarget::NK_GuiTarget_Embedded},
			};
			for (uint32 k = 0; k < (uint32)(sizeof(kTable) / sizeof(kTable[0])); ++k) {
				const char *m = kTable[k].word;
				uint32 i = 0;
				for (; i < size; ++i) {
					if (m[i] == '\0' || m[i] != n[i])
						break;
				}
				if (i == size && m[i] == '\0') {
					out = kTable[k].target;
					return true;
				}
			}
			return false;
		}

		/**
		 * @fn NkGuiCompiledTarget
		 * @brief La cible que la COMPILATION donne. C'est le défaut, et il est juste sans
		 * que personne n'ait rien à déclarer.
		 * @return La cible de la plateforme de compilation (Web, Mobile ou Bureau).
		 */
		inline NkGuiTarget NkGuiCompiledTarget() noexcept {
			if (NkIsWeb())
				return NkGuiTarget::NK_GuiTarget_Web;
			if (NkIsMobile())
				return NkGuiTarget::NK_GuiTarget_Mobile;
			if (NkIsConsole())
				return NkGuiTarget::NK_GuiTarget_Console;
			if (NkIsEmbedded())
				return NkGuiTarget::NK_GuiTarget_Embedded;
			if (NkIsDesktop())
				return NkGuiTarget::NK_GuiTarget_Desktop;
			// ⚠️ PAS DE REPLI SILENCIEUX SUR `Bureau`. Une plateforme que
			//    `NkPlatform.h` ne classe dans aucune famille ne doit pas se faire
			//    passer pour un PC : `Toutes` laisse TOUT monter, ce qui est le
			//    comportement d'avant ce fichier, donc sans régression.
			return NkGuiTarget::NK_GuiTarget_All;
		}

		/**
		 * @fn NkGuiCurrentTarget
		 * @brief La cible COURANTE, et sa surcharge par l'hôte (l'aperçu).
		 *
		 * ⚠️ MÊME FORME QUE LE REGISTRE DES JETONS, ET POUR LA MÊME RAISON : la cible
		 *    se lit au fond du monteur, dans un `case` qui ne reçoit qu'un bloc
		 *    d'archive. La faire descendre en paramètre aurait changé la signature de
		 *    tout le monteur pour une valeur globale à l'image.
		 * @return La cible posée par NkGuiSetTarget, ou la cible compilée par défaut.
		 */
		NkGuiTarget NkGuiCurrentTarget() noexcept;

		/**
		 * @fn NkGuiSetTarget
		 * @brief Remplace la cible courante — c'est l'aperçu de NKUIDesign. `Toutes` remet
		 * le défaut compilé.
		 * @param c La cible ; NkGuiTarget::NK_GuiTarget_All remet le défaut compilé.
		 */
		void NkGuiSetTarget(NkGuiTarget c) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NKGui/Doc/NkGuiCibles.inl"


// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#endif // __NKENTSEU_NKGUI_NKGUICIBLES_H__
