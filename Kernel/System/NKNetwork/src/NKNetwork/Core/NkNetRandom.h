// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkNetRandom.h
// =============================================================================
// Description :
//   Des octets tirés par le générateur du SYSTÈME : clés, masques, secrets.
//
// Caractéristiques :
//   - Jamais de repli sur un générateur ordinaire : si le système refuse, la
//     fonction rend false et l'appelant s'arrête.
//   - Même source que NKEditorKit (Paquets/NkAleatoire.cpp). NKNetwork est un
//     module du Kernel et ne peut pas dépendre de NKEditorKit, qui est au-dessus.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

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
		[[nodiscard]] NKENTSEU_NETWORK_API bool NkNetRandomBytes(uint8 *octets, usize size) noexcept;

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKNETRANDOM_H__
