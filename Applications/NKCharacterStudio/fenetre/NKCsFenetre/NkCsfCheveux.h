// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsfCheveux.h
 * @brief LES CHEVEUX DANS LA FENETRE DU STUDIO (24/12/2026)
 * @details La coiffure du personnage : un style (aucun, raide et longue, ondulee, bouclee, crepue : les fichiers
 *          donnees/coiffures/<style>.nkcoiffure), et trois reglages par-dessus (longueur, eumelanine, pheomelanine).
 * Les meches poussent sur le corps COURANT par le coeur de `NKCsCreateur --meches` (NkCsPushStrands,
 * createur/NKCsCreateur), a une densite d'apercu (le dessin de la vue passe par la liste de dessin du kit : quelques
 * milliers de meches).
 *
 *          LE .nkchar : une ligne « cheveux <style> longueur <m> eumelanine <c> pheomelanine <c> », gardee par le
 * lecteur parmi les lignes qu'il ne comprend pas (NkGeoPersonnage::inconnues, recopiees a l'ecriture) : le format ne
 * change pas, un ancien lecteur la conserve, `NKCharacterStudio --visage` l'ignore.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKCsCreateur/NkCsMeches.h"
#include "NKCsFenetre/NkCsfPersonnage.h"

namespace nkentseu {
	namespace studio {

		class NkCsfCheveux {
			public:
				/// Les styles connus ; 0 = aucun.
				static constexpr uint32 kNbStyles = 5u;
				static const char *NomStyle(uint32 i);	   ///< le nom du fichier (sans extension), « aucun » pour 0
				static const char *LibelleStyle(uint32 i); ///< le libelle de l'interface

				/// Choisit un style : relit son .nkcoiffure (les trois reglages repartent de ses valeurs). Faux si
				/// illisible.
				bool Choisir(uint32 style, char *pq, uint32 cap);
				/// Fait pousser les meches sur le corps courant (rien si le style est « aucun »). Faux, avec le motif.
				bool Pousser(const NkCsfMaillage &corps, char *pq, uint32 cap);
				/// Lit la ligne « cheveux » du personnage (style aucun si elle manque).
				void LireDepuis(const geometry::NkGeoCharacter &p, char *pq, uint32 cap);
				/// Ecrit (ou retire) la ligne « cheveux » dans les lignes gardees du personnage.
				void EcrireDans(geometry::NkGeoCharacter &p) const;

				uint32 style = 0u;
				NkCsCoiffure coiffure;		///< les reglages du style, longueur et couleurs compris
				NkCsMechesCalculees meches; ///< le dernier resultat (vide si aucun)
				uint32 version = 0u;		///< +1 a chaque pousse reussie
				float32 dureeMs = 0.f;
				bool sale = false; ///< un reglage a change depuis la derniere pousse
				/// (densite d'apercu) racines par cm2 dans la fenetre ; le .nkcoiffure garde la sienne pour l'export
				float32 densiteApercu = 25.f;
		};

	} // namespace studio
} // namespace nkentseu
