// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanRules.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les règles d'un plan vérifiées comme un banc : un plan qui viole une règle est rouge, avec la raison et
 * l'endroit (recouvrements, trous, surfaces minimales, largeur des circulations).
 * @note Le trou se mesure dans la boîte de CHAQUE BLOC de pièces qui se touchent : deux bâtisses séparées d'un même
 * niveau ne font pas un trou (24/12/2026).
 * @note Les règles une à une, et leur origine : Docs/reference/fr/NKPlan/NkPlanRules.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANRULES_H__
#define __NKENTSEU_NKPLAN_NKPLANRULES_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @struct NkPlanDeviation
		 * @brief Un écart à une règle : le nom de la règle et la phrase qui dit où, quoi et combien.
		 */
		struct NkPlanDeviation {
				// Le nom de la règle (« pieces » pour toutes celles de NkPlanCheckRooms).
				NkString rule;

				// La phrase lisible, en français : le niveau, la pièce, la valeur trouvée et le minimum.
				NkString sentence;
		};

		/**
		 * @fn NkPlanCheckRooms
		 * @brief Le contrôle « pieces » sur tous les niveaux de tous les bâtiments : aucun recouvrement, aucun trou,
		 * chambres et pièces d'eau à leur surface minimale, circulations à leur largeur minimale.
		 * @param doc        Le plan lu. Une règle dont la valeur n'y est pas écrite (« regle chambre_min 10 ») n'est
		 *                   pas vérifiée.
		 * @param deviations Les écarts trouvés y sont AJOUTÉS (le vecteur n'est pas vidé).
		 * @param summary    Remplacé par une phrase qui dit ce qui a été vérifié, et ce qui ne l'a pas été faute de
		 *                   valeur.
		 * @return Le nombre de pièces vues.
		 * @note Fonction pure : elle ne lit que le document et la mutation de banc (NK_PLAN_MUTATION). Les règles en
		 *       détail : Docs/reference/fr/NKPlan/NkPlanRules.md
		 */
		nk_int32 NkPlanCheckRooms(const NkPlanDocument &doc, NkVector<NkPlanDeviation> &deviations, NkString &summary);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANRULES_H__
