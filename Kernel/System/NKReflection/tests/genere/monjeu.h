// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
//
// Banc E1b (agent scripts, 25/11/2026) : le composant tel que le créateur l'écrit, SANS AUCUNE MACRO.
// Copie de l'exemple Vie/Poison (Engine/Noge/tests/test_cycle_de_vie.cpp:113-124), NK_COMPONENT retiré, plus une
// méthode pour la liaison de classe. monjeu.reflet.gen.inl, à côté, est GÉNÉRÉ depuis ce fichier par
// Tests/agents_14-10/scripts/preuve/generer_reflet.py ; le banc banc_generer_reflet.py vérifie qu'il est à jour.
#pragma once

#ifndef __NKENTSEU_NKREFLECTION_MONJEU_H__
#define __NKENTSEU_NKREFLECTION_MONJEU_H__

namespace monjeu {
	using float32 = float;

	/// La vie d'une entité : elle remonte toute seule jusqu'au maximum.
	struct Vie {
			float32 points = 100.f;	 ///< points de vie actuels
			float32 maximum = 100.f; ///< plafond des points de vie
			float32 regenParS = 5.f; ///< regagne 5 points par seconde

			/// Rend des points de vie, sans dépasser le maximum.
			void Soigner(float32 quantite) {
				points = points + quantite > maximum ? maximum : points + quantite;
			}

			/// Ce qui manque pour être au maximum.
			float32 Manque() const {
				return maximum - points;
			}
	};

	/// Un poison : il retire des points pendant un temps donné.
	struct Poison {
			float32 degatsParS = 12.f; ///< perd 12 points par seconde
			float32 resteS = 3.f;	   ///< pendant 3 secondes
	};
} // namespace monjeu

#endif // __NKENTSEU_NKREFLECTION_MONJEU_H__
