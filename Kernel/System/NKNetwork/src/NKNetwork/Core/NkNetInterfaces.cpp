// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// NkNetInterfaces.cpp
// =============================================================================
// Description :
//   Les adresses de cet appareil sur ses réseaux locaux (voir l'en-tête).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKNetwork/Core/NkNetInterfaces.h"

#include "NKNetwork/Transport/NkSocket.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#define NK_NET_CARTES_WIN32 1
#elif defined(NKENTSEU_PLATFORM_ANDROID)
#define NK_NET_CARTES_ANDROID 1
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#elif defined(NKENTSEU_PLATFORM_POSIX) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN) && !defined(__EMSCRIPTEN__)
#define NK_NET_CARTES_POSIX 1
#include <ifaddrs.h>
#include <net/if.h>
#endif

namespace nkentseu {
	namespace net {

		namespace {
			bool Commence(const char *nom, const char *debut) noexcept {
				uint32 i = 0u;
				while (debut[i] != '\0') {
					if (nom[i] != debut[i]) {
						return false;
					}
					++i;
				}
				return true;
			}

			/// Range `c` à sa place : le rang d'abord, l'ordre du système ensuite.
			void Ranger(NkVector<NkNetInterface> &sortie, const NkNetInterface &c) {
				for (usize i = 0u; i < sortie.Size(); ++i) {
					bool pareille = true;
					for (uint32 k = 0u; k < 4u; ++k) {
						pareille = pareille && sortie[i].address[k] == c.address[k];
					}
					if (pareille) {
						return;
					}
				}
				sortie.PushBack(c);
				for (usize i = sortie.Size() - 1u; i > 0u && sortie[i].rank < sortie[i - 1u].rank; --i) {
					const NkNetInterface t = sortie[i];
					sortie[i] = sortie[i - 1u];
					sortie[i - 1u] = t;
				}
			}

			/// L'adresse de diffusion : l'adresse, et des 1 là où le masque a des 0.
			void Diffusion(NkNetInterface &c, const uint8 *masque) noexcept {
				for (uint32 k = 0u; k < 4u; ++k) {
					c.broadcast[k] = static_cast<uint8>(c.address[k] | static_cast<uint8>(~masque[k]));
				}
			}
		} // namespace

		int32 NkNetInterfaceRank(const char *name) noexcept {
			if (name == nullptr || name[0] == '\0') {
				return 1;
			}
			// Le réseau mobile, les VPN, les cartes virtuelles : un voisin ne peut pas les joindre.
			static const char *const kEcartees[] = {"rmnet", "r_rmnet", "v4-", "ccmni", "pdp", "wwan", "clat", "tun", "tap", "ppp", "ipsec",
													"utun", "wg", "dummy", "docker", "veth", "br-", "virbr", "vmnet", "awdl", "llw", "lo"};
			for (const char *d : kEcartees) {
				if (Commence(name, d)) {
					return -1;
				}
			}
			static const char *const kPartage[] = {"ap", "swlan", "softap", "bridge"};
			for (const char *d : kPartage) {
				if (Commence(name, d)) {
					return 0;
				}
			}
			static const char *const kLocales[] = {"wl", "wifi", "en", "eth"};
			for (const char *d : kLocales) {
				if (Commence(name, d)) {
					return 1;
				}
			}
			return 2;
		}

#if defined(NK_NET_CARTES_WIN32)

		bool NkNetLocalInterfaces(NkVector<NkNetInterface> &out) noexcept {
			out.Clear();
			const SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
			if (s == INVALID_SOCKET) {
				return false;
			}
			INTERFACE_INFO cartes[32] = {};
			DWORD octets = 0u;
			if (::WSAIoctl(s, SIO_GET_INTERFACE_LIST, nullptr, 0u, cartes, static_cast<DWORD>(sizeof(cartes)), &octets, nullptr, nullptr) != 0) {
				(void)::closesocket(s);
				return false;
			}
			// La carte de la route par défaut. Relier une prise UDP n'envoie rien ; 192.0.2.1 n'est à personne (RFC 5737).
			uint8 defaut[4] = {};
			sockaddr_in loin = {};
			loin.sin_family = AF_INET;
			loin.sin_port = htons(9u);
			loin.sin_addr.s_addr = htonl(0xC0000201u);
			sockaddr_in ici = {};
			int taille = static_cast<int>(sizeof(ici));
			if (::connect(s, reinterpret_cast<const sockaddr *>(&loin), static_cast<int>(sizeof(loin))) == 0 &&
				::getsockname(s, reinterpret_cast<sockaddr *>(&ici), &taille) == 0) {
				const uint8 *o = reinterpret_cast<const uint8 *>(&ici.sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					defaut[k] = o[k];
				}
			}
			(void)::closesocket(s);
			const uint32 n = static_cast<uint32>(octets / sizeof(INTERFACE_INFO));
			for (uint32 i = 0u; i < n && i < 32u; ++i) {
				const INTERFACE_INFO &c = cartes[i];
				if ((c.iiFlags & IFF_UP) == 0 || (c.iiFlags & IFF_LOOPBACK) != 0 || c.iiAddress.Address.sa_family != AF_INET) {
					continue;
				}
				NkNetInterface une;
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&c.iiAddress.AddressIn.sin_addr);
				const uint8 *masque = reinterpret_cast<const uint8 *>(&c.iiNetmask.AddressIn.sin_addr);
				bool parDefaut = true;
				for (uint32 k = 0u; k < 4u; ++k) {
					une.address[k] = adresse[k];
					parDefaut = parDefaut && adresse[k] == defaut[k];
				}
				Diffusion(une, masque);
				une.rank = parDefaut ? 0 : 1;
				Ranger(out, une);
			}
			return !out.Empty();
		}

#elif defined(NK_NET_CARTES_ANDROID)

		// (21/12/2026, nkora-enligne-7) La bibliothèque C d'Android n'a getifaddrs qu'à partir du niveau 24, et nos APK se compilent pour le 21 :
		// plus aucun APK ne se construisait. Les demandes SIOCGIF* existent partout et sont permises à toute application ; SIOCGIFCONF ne rend
		// que les cartes qui ont une adresse IPv4.
		bool NkNetLocalInterfaces(NkVector<NkNetInterface> &out) noexcept {
			out.Clear();
			const int s = ::socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
			if (s < 0) {
				return false;
			}
			ifreq cartes[32] = {};
			ifconf liste = {};
			liste.ifc_len = static_cast<int>(sizeof(cartes));
			liste.ifc_req = cartes;
			if (::ioctl(s, SIOCGIFCONF, &liste) != 0) {
				(void)::close(s);
				return false;
			}
			const uint32 n = static_cast<uint32>(liste.ifc_len) / static_cast<uint32>(sizeof(ifreq));
			for (uint32 i = 0u; i < n && i < 32u; ++i) {
				const ifreq &c = cartes[i];
				if (c.ifr_addr.sa_family != AF_INET) {
					continue;
				}
				ifreq drapeaux = c;
				if (::ioctl(s, SIOCGIFFLAGS, &drapeaux) != 0 || (drapeaux.ifr_flags & IFF_UP) == 0 || (drapeaux.ifr_flags & IFF_LOOPBACK) != 0) {
					continue;
				}
				NkNetInterface une;
				une.name = c.ifr_name;
				une.rank = NkNetInterfaceRank(c.ifr_name);
				if (une.rank < 0) {
					continue;
				}
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(&c.ifr_addr)->sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					une.address[k] = adresse[k];
				}
				ifreq masque = c;
				if (::ioctl(s, SIOCGIFNETMASK, &masque) == 0) {
					Diffusion(une, reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(&masque.ifr_netmask)->sin_addr));
				}
				Ranger(out, une);
			}
			(void)::close(s);
			return !out.Empty();
		}

#elif defined(NK_NET_CARTES_POSIX)

		bool NkNetLocalInterfaces(NkVector<NkNetInterface> &out) noexcept {
			out.Clear();
			ifaddrs *liste = nullptr;
			if (::getifaddrs(&liste) != 0) {
				return false;
			}
			for (const ifaddrs *c = liste; c != nullptr; c = c->ifa_next) {
				if (c->ifa_addr == nullptr || c->ifa_addr->sa_family != AF_INET || (c->ifa_flags & IFF_UP) == 0u || (c->ifa_flags & IFF_LOOPBACK) != 0u) {
					continue;
				}
				NkNetInterface une;
				une.name = c->ifa_name;
				une.rank = NkNetInterfaceRank(c->ifa_name);
				if (une.rank < 0) {
					continue;
				}
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(c->ifa_addr)->sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					une.address[k] = adresse[k];
				}
				if (c->ifa_netmask != nullptr) {
					Diffusion(une, reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(c->ifa_netmask)->sin_addr));
				}
				Ranger(out, une);
			}
			::freeifaddrs(liste);
			return !out.Empty();
		}

#else

		bool NkNetLocalInterfaces(NkVector<NkNetInterface> &out) noexcept {
			out.Clear(); // un navigateur ne dit pas ses adresses
			return false;
		}

#endif

	} // namespace net
} // namespace nkentseu
