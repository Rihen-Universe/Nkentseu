/**
 * @file NkNetRandom.h
 * @brief Des octets tirés par le générateur du SYSTÈME : clés, masques, secrets.
 * @details Caractéristiques :
 *          - Jamais de repli sur un générateur ordinaire : si le système refuse, la
 *            fonction rend false et l'appelant s'arrête.
 *          - Même source que NKEditorKit (Packages/NkRandom.cpp). NKNetwork est un
 *            module du Kernel et ne peut pas dépendre de NKEditorKit, qui est au-dessus.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NETWORK_NKNETRANDOM_H__
#define __NKENTSEU_NETWORK_NKNETRANDOM_H__

#include "NKCore/NkTypes.h"
#include "NKNetwork/NkNetworkApi.h"

namespace nkentseu {
	namespace net {

		/**
		 * @fn NkNetRandomBytes
		 * @brief Remplit `octets` avec l'aléa du système (Windows : RtlGenRandom ; ailleurs : /dev/urandom).
		 * @return false si le système n'en donne pas ; le contenu de `octets` ne doit alors pas servir.
		 * @param octets les octets
		 * @param size le nombre d'octets
		 */
		[[nodiscard]] NKENTSEU_NETWORK_API bool NkNetRandomBytes(uint8 *bytes, usize size) noexcept;

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKNETRANDOM_H__
