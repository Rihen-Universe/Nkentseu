/**
 * @file NkExpliqueMutation.h
 * @brief les contre-épreuves du banc, dans le même binaire.
 * @details `NK_EXPLIQUE_MUTATION=<nom>` casse volontairement UN geste de l'outil ; le banc (NkExplique --banc=<dossier>) doit
 *          alors rougir. Les noms : mot-fige, camera-marches, decalage-non-garde, projection-sans-aspect, cadre-muet,
 *          liste-sans-decaler, une-image-de-moins, film-a-cote-du-gabarit, fond-uni, trait-entier, commentaire-bloc-muet.
 *          Sans la variable, rien ne change.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEMUTATION_H__
#define __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEMUTATION_H__

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace explique {

		/// Vrai si la mutation `nom` est demandée par NK_EXPLIQUE_MUTATION.
		inline bool Mute(const char *nom) {
			const char *m = env::GetEnvVar("NK_EXPLIQUE_MUTATION");
			if (!m)
				return false;
			while (*m && *m == *nom) {
				++m;
				++nom;
			}
			return *m == 0 && *nom == 0;
		}

	} // namespace explique
} // namespace nkentseu

#endif // __NKENTSEU_NKEXPLIQUE_NKEXPLIQUEMUTATION_H__
