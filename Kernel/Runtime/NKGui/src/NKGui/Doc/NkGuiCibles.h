#pragma once
// -----------------------------------------------------------------------------
// @File    NkGuiCibles.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiCibles.h
 * @brief La cible : un même document porte le design de plusieurs plateformes, et la cible courante choisit.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-cibles.md
 * @ingroup NKGui
 */

#ifndef NK_GUI_DOC_NKGUICIBLES_H
#define NK_GUI_DOC_NKGUICIBLES_H

#include "NKContainers/String/NkString.h"
#include "NKCore/NkPlatform.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @brief Les familles de plateformes que le FORMAT nomme. Elles sont le miroir des
		 * prédicats de `NkPlatform.h`, jamais une seconde liste.
		 */
		enum class NkGuiCible : uint8 {
			Toutes = 0, ///< aucun `platform` écrit : le document vaut partout
			Bureau,		///< `NkIsDesktop` — Windows, Linux, macOS, BSD
			Mobile,		///< `NkIsMobile` — Android, iOS
			Web,		///< `NkIsWeb` — Emscripten
			Console,	///< `NkIsConsole`
			Embarque	///< `NkIsEmbedded`
		};

		/**
		 * @brief Le nom d'une cible, pour les traces et les relevés.
		 *
		 * ⚠️ JAMAIS POUR LA LECTURE. La lecture se fait par comparaison explicite
		 *    (`NkGuiCibleDepuisNom`), pas en parcourant cette table à l'envers : une
		 *    table employée dans les deux sens finit par accepter ce qu'elle ne
		 *    devrait pas, et l'erreur ne se voit que sur une faute de frappe.
		 * @param c La cible.
		 * @return Son nom, une chaîne statique.
		 */
		inline const char *NkGuiNomCible(NkGuiCible c) noexcept {
			switch (c) {
				case NkGuiCible::Bureau: return "Bureau";
				case NkGuiCible::Mobile: return "Mobile";
				case NkGuiCible::Web: return "Web";
				case NkGuiCible::Console: return "Console";
				case NkGuiCible::Embarque: return "Embarque";
				default: return "Toutes";
			}
		}

		/**
		 * @brief Lit un nom de cible. Rend faux sur un lexème inconnu — et l'appelant le
		 * COMPTE au lieu d'écarter le widget.
		 *
		 * ⚠️ DEUX GRAPHIES POUR LE BUREAU (`Bureau` et `Desktop`) ET C'EST DÉLIBÉRÉ.
		 *    Le dépôt écrit ses interfaces en français, et ses macros en anglais
		 *    (`NKENTSEU_PLATFORM_DESKTOP`). Refuser l'une des deux aurait fait échouer
		 *    un document sur un mot que le moteur emploie lui-même. `PC` est admis
		 *    pour la même raison : c'est le mot de la demande.
		 * @param n Le nom, non terminé par zéro.
		 * @param taille Sa longueur, en octets ; 0 : refusé.
		 * @param out Reçoit la cible reconnue.
		 * @return Vrai si le nom est connu (« Bureau » et « Desktop » sont acceptés tous deux).
		 */
		inline bool NkGuiCibleDepuisNom(const char *n, uint32 taille, NkGuiCible &out) noexcept {
			if (!n || taille == 0u)
				return false;
			struct Paire {
					const char *mot;
					NkGuiCible cible;
			};
			static const Paire kTable[] = {
				{"Toutes", NkGuiCible::Toutes},	  {"All", NkGuiCible::Toutes},
				{"Bureau", NkGuiCible::Bureau},	  {"Desktop", NkGuiCible::Bureau},
				{"PC", NkGuiCible::Bureau},		  {"Mobile", NkGuiCible::Mobile},
				{"Web", NkGuiCible::Web},		  {"Console", NkGuiCible::Console},
				{"Embarque", NkGuiCible::Embarque}, {"Embedded", NkGuiCible::Embarque},
			};
			for (uint32 k = 0; k < (uint32)(sizeof(kTable) / sizeof(kTable[0])); ++k) {
				const char *m = kTable[k].mot;
				uint32 i = 0;
				for (; i < taille; ++i) {
					if (m[i] == '\0' || m[i] != n[i])
						break;
				}
				if (i == taille && m[i] == '\0') {
					out = kTable[k].cible;
					return true;
				}
			}
			return false;
		}

		/**
		 * @brief La cible que la COMPILATION donne. C'est le défaut, et il est juste sans
		 * que personne n'ait rien à déclarer.
		 * @return La cible de la plateforme de compilation (Web, Mobile ou Bureau).
		 */
		inline NkGuiCible NkGuiCibleCompilee() noexcept {
			if (NkIsWeb())
				return NkGuiCible::Web;
			if (NkIsMobile())
				return NkGuiCible::Mobile;
			if (NkIsConsole())
				return NkGuiCible::Console;
			if (NkIsEmbedded())
				return NkGuiCible::Embarque;
			if (NkIsDesktop())
				return NkGuiCible::Bureau;
			// ⚠️ PAS DE REPLI SILENCIEUX SUR `Bureau`. Une plateforme que
			//    `NkPlatform.h` ne classe dans aucune famille ne doit pas se faire
			//    passer pour un PC : `Toutes` laisse TOUT monter, ce qui est le
			//    comportement d'avant ce fichier, donc sans régression.
			return NkGuiCible::Toutes;
		}

		/**
		 * @brief La cible COURANTE, et sa surcharge par l'hôte (l'aperçu).
		 *
		 * ⚠️ MÊME FORME QUE LE REGISTRE DES JETONS, ET POUR LA MÊME RAISON : la cible
		 *    se lit au fond du monteur, dans un `case` qui ne reçoit qu'un bloc
		 *    d'archive. La faire descendre en paramètre aurait changé la signature de
		 *    tout le monteur pour une valeur globale à l'image.
		 * @return La cible posée par NkGuiPoserCible, ou la cible compilée par défaut.
		 */
		NkGuiCible NkGuiCibleCourante() noexcept;

		/**
		 * @brief Remplace la cible courante — c'est l'aperçu de NKUIDesign. `Toutes` remet
		 * le défaut compilé.
		 * @param c La cible ; NkGuiCible::Toutes remet le défaut compilé.
		 */
		void NkGuiPoserCible(NkGuiCible c) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#include "NKGui/Doc/NkGuiCibles.inl"

#endif // NK_GUI_DOC_NKGUICIBLES_H

// =============================================================================
// Copyright (c) 2024-2026 Rihen. Tous droits reserves.
// =============================================================================
