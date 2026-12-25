// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkNetInterfaces.h
// =============================================================================
// Description :
//   (21/12/2026, nkora-enligne-4) Les adresses de cet appareil sur ses réseaux locaux (IPv4), la meilleure d'abord : celle qu'un
//   téléphone voisin peut joindre.
//
// Caractéristiques :
//   - Écartées : la boucle locale, les cartes éteintes, le réseau mobile, les VPN et les cartes virtuelles (reconnus à leur
//     nom ; Windows ne donne pas les noms : la carte de la route par défaut y passe devant).
//   - Un téléphone qui PARTAGE sa connexion : la carte du partage passe devant (« ap0 », « swlan0 », « bridge100 »).
//   - Aucune permission de plus sur Android ; rien n'est envoyé.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NETWORK_NKNETINTERFACES_H__
#define __NKENTSEU_NETWORK_NKNETINTERFACES_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKNetwork/NkNetworkApi.h"

namespace nkentseu {
	namespace net {

		/**
		 * @struct NkNetInterface
		 * @brief Une carte réseau de cet appareil, avec son adresse IPv4.
		 */
		struct NkNetInterface {
				NkString name;						   ///< « wlan0 »... ; vide sous Windows
				uint8 address[4] = {};				   ///< a.b.c.d
				uint8 broadcast[4] = {255u, 255u, 255u, 255u}; ///< l'adresse de diffusion de son réseau
				int32 rank = 0;						   ///< l'ordre de préférence, 0 d'abord
		};

		/**
		 * @fn NkNetInterfaceRank
		 * @brief Le rang d'une carte d'après son nom : 0 un partage de connexion, 1 le Wi-Fi ou un câble, 2 une autre ; négatif : à
		 *        ne pas proposer (réseau mobile, VPN, carte virtuelle).
		 * @param name le nom de l'en-tete, du protocole ou de l'interface
		 * @return le rang (0, 1 ou 2), ou un nombre negatif si la carte ne doit pas etre proposee
		 */
		[[nodiscard]] NKENTSEU_NETWORK_API int32 NkNetInterfaceRank(const char *name) noexcept;

		/**
		 * @fn NkNetLocalInterfaces
		 * @brief Les cartes de cet appareil, la meilleure d'abord. PlatformInit (NkSocket) doit être fait avant.
		 * @return false : le système ne répond pas, ou aucune carte ne convient.
		 * @param out recoit le resultat
		 */
		[[nodiscard]] NKENTSEU_NETWORK_API bool NkNetLocalInterfaces(NkVector<NkNetInterface> &out) noexcept;

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NETWORK_NKNETINTERFACES_H__
