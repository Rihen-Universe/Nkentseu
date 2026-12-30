/**
 * @file NkPlanAppIA.h
 * @brief LA PARTIE IA DES DISPOSITIONS DE NKPLAN (25/12/2026).
 * @details Rodolf, 25/12 : « sans oublier d'ajouter la partie IA ». Dans les quatre dispositions, une barre où l'on écrit en
 *          mots (« pose une porte entre le bureau et le séjour », « ajoute une chambre de 4 x 4 au nord du rangement » ; (26/12)
 *          une pièce n'est créée que si un verbe le demande, « ajoute », « crée », « mets »… ou « une nouvelle ») :
 *            1. la phrase devient UNE PROPOSITION, dans le vocabulaire des VERBES de NKPlan (ajouter une pièce, poser une porte
 *               ou une fenêtre, coter une pièce) : ce sont les verbes que le chef des IA appellera (IA_CREATION_JEUX.md § 2) ;
 *            2. la proposition est ESSAYÉE sur une copie du document, par les mêmes portes que la souris : admise ou refusée
 *               (et pourquoi), et les règles du plan après le changement (celles qui casseraient sont nommées) ;
 *            3. le plan la montre en APERÇU ; rien ne change avant « Accepter » ; « Refuser » l'oublie.
 *          La compréhension de cette première version est faite de règles (déterministe, testable par un banc) : elle couvre les
 *          verbes ci-dessus. Une phrase qu'elle ne comprend pas est à porter au panneau IA du kit (Ilyana par NKConverse),
 *          qui devra rendre la même forme : une ligne de verbe (« porte ch esc », « piece chambre 40000 40000 nord rang »),
 *          relue par NkPlanAppParseVerb : le reste de la chaîne (essai, aperçu, Accepter) ne change pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlanApp/NkPlanAppDispositions.h"

namespace nkentseu {
	namespace planapp {

		// (l'énumération des verbes et la proposition sont dans NkPlanAppDispositions.h : la disposition les garde)

		/// Comprend une phrase en français (les verbes de NKPlan) sur le niveau montré. Faux : rien de compris (« raison »).
		bool NkPlanAppComprendre(const NkPlanAppState &e, const char *phrase, NkPlanAppProposition &p);
		/// Lit une ligne de verbe (ce que rendra le chef des IA) : « porte <id> <id> », « fenetre <id> <nord|sud|est|ouest> »,
		/// « piece <type> <largeur> <profondeur> <nord|sud|est|ouest> <id> », « cote <id> <largeur|profondeur> <unités> ».
		bool NkPlanAppParseVerb(const NkPlanAppState &e, const char *ligne, NkPlanAppProposition &p);
		/// Essaie la proposition sur une copie du document : « admise », et les règles après.
		void NkPlanAppEssayer(const NkPlanAppState &e, NkPlanAppProposition &p);
		/// Applique la proposition par les mêmes portes ; vrai si le document a changé.
		bool NkPlanAppApply(NkPlanAppState &e, const NkPlanAppProposition &p);

	} // namespace planapp
} // namespace nkentseu
