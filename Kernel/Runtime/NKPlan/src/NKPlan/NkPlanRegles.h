// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanRegles.h — LES RÈGLES VÉRIFIÉES COMME UN BANC (premières règles, reprises du vérificateur Python).
//
// Un plan qui viole une règle est ROUGE, avec la raison et l'endroit. Première règle reprise du prototype
// (verif.py, contrôle « pieces », 22/12/2026), avec les valeurs écrites dans le plan (« regle ... ») :
//   - deux rectangles du même niveau ne se recouvrent pas ;
//   - pas de trou entre les pièces (la boîte englobante des pièces, loggias exceptées, est remplie) ; (24/12, nkplan-2)
//     la boîte de CHAQUE BLOC de pièces qui se touchent : deux bâtisses séparées d'un même niveau ne font plus un trou ;
//   - une chambre fait au moins « chambre_min » m² nets ;
//   - une pièce d'eau fait au moins « douche_min » m² nets (« wc_min » pour un WC seul) ;
//   - une circulation a au moins « couloir » m de large, murs déduits.
// Une règle dont la valeur n'est pas écrite dans le plan n'est pas vérifiée, et le résumé le dit.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/// Un écart à une règle : le nom de la règle et la phrase (où, quoi, combien).
		struct NkPlanEcart {
			NkString regle;
			NkString phrase;
		};

		/// Le contrôle « pieces » sur tous les niveaux. Rend le nombre de pièces vues ; les écarts s'ajoutent à
		/// « ecarts » ; « resume » dit ce qui a été vérifié (et ce qui ne l'a pas été, faute de valeur).
		nk_int32 NkPlanVerifierPieces(const NkPlanDocument &doc, NkVector<NkPlanEcart> &ecarts, NkString &resume);

	} // namespace plan
} // namespace nkentseu
