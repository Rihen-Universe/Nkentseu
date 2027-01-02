/**
 * @file NkSfxMutation.h
 * @brief Les contre-épreuves des bancs : une faute demandée par son nom, pour prouver qu'un critère la voit.
 * @details Interne au module. La variable d'environnement NK_WS_MUTATION est celle de tous les bancs ; absente, le
 *          calcul est le calcul normal.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXMUTATION_H__
#define __NKENTSEU_NKSFXCORE_NKSFXMUTATION_H__

#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace sfx {

		/// @brief Dit si une contre-épreuve est demandée.
		/// @param name Le nom de la faute, terminé par un zéro.
		/// @return Vrai si NK_WS_MUTATION vaut exactement ce nom.
		inline bool NkSfxMutationRequested(const char *name) noexcept {
			const char *asked = env::GetEnvVar("NK_WS_MUTATION");
			if (asked == nullptr || name == nullptr) {
				return false;
			}
			while (*asked != '\0' && *asked == *name) {
				++asked;
				++name;
			}
			return *asked == '\0' && *name == '\0';
		}

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXMUTATION_H__
