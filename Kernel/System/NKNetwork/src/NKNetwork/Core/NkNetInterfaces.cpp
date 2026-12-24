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
			bool Commence(const char *name, const char *start) noexcept {
				uint32 i = 0u;
				while (start[i] != '\0') {
					if (name[i] != start[i]) {
						return false;
					}
					++i;
				}
				return true;
			}

			/// Range `c` à sa place : le rang d'abord, l'ordre du système ensuite.
			void Ranger(NkVector<NkNetInterface> &output, const NkNetInterface &c) {
				for (usize i = 0u; i < output.Size(); ++i) {
					bool pareille = true;
					for (uint32 k = 0u; k < 4u; ++k) {
						pareille = pareille && output[i].address[k] == c.address[k];
					}
					if (pareille) {
						return;
					}
				}
				output.PushBack(c);
				for (usize i = output.Size() - 1u; i > 0u && output[i].rank < output[i - 1u].rank; --i) {
					const NkNetInterface t = output[i];
					output[i] = output[i - 1u];
					output[i - 1u] = t;
				}
			}

			/// L'adresse de diffusion : l'adresse, et des 1 là où le masque a des 0.
			void Broadcast(NkNetInterface &c, const uint8 *masque) noexcept {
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
			static const char *const kDiscarded[] = {"rmnet", "r_rmnet", "v4-", "ccmni", "pdp", "wwan", "clat", "tun", "tap", "ppp", "ipsec",
													"utun", "wg", "dummy", "docker", "veth", "br-", "virbr", "vmnet", "awdl", "llw", "lo"};
			for (const char *d : kDiscarded) {
				if (Commence(name, d)) {
					return -1;
				}
			}
			static const char *const kShared[] = {"ap", "swlan", "softap", "bridge"};
			for (const char *d : kShared) {
				if (Commence(name, d)) {
					return 0;
				}
			}
			static const char *const kLocals[] = {"wl", "wifi", "en", "eth"};
			for (const char *d : kLocals) {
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
			INTERFACE_INFO cards[32] = {};
			DWORD octets = 0u;
			if (::WSAIoctl(s, SIO_GET_INTERFACE_LIST, nullptr, 0u, cards, static_cast<DWORD>(sizeof(cards)), &octets, nullptr, nullptr) != 0) {
				(void)::closesocket(s);
				return false;
			}
			// La carte de la route par défaut. Relier une prise UDP n'envoie rien ; 192.0.2.1 n'est à personne (RFC 5737).
			uint8 defaut[4] = {};
			sockaddr_in remote = {};
			remote.sin_family = AF_INET;
			remote.sin_port = htons(9u);
			remote.sin_addr.s_addr = htonl(0xC0000201u);
			sockaddr_in here = {};
			int size = static_cast<int>(sizeof(here));
			if (::connect(s, reinterpret_cast<const sockaddr *>(&remote), static_cast<int>(sizeof(remote))) == 0 &&
				::getsockname(s, reinterpret_cast<sockaddr *>(&here), &size) == 0) {
				const uint8 *o = reinterpret_cast<const uint8 *>(&here.sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					defaut[k] = o[k];
				}
			}
			(void)::closesocket(s);
			const uint32 n = static_cast<uint32>(octets / sizeof(INTERFACE_INFO));
			for (uint32 i = 0u; i < n && i < 32u; ++i) {
				const INTERFACE_INFO &c = cards[i];
				if ((c.iiFlags & IFF_UP) == 0 || (c.iiFlags & IFF_LOOPBACK) != 0 || c.iiAddress.Address.sa_family != AF_INET) {
					continue;
				}
				NkNetInterface one;
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&c.iiAddress.AddressIn.sin_addr);
				const uint8 *masque = reinterpret_cast<const uint8 *>(&c.iiNetmask.AddressIn.sin_addr);
				bool byDefault = true;
				for (uint32 k = 0u; k < 4u; ++k) {
					one.address[k] = adresse[k];
					byDefault = byDefault && adresse[k] == defaut[k];
				}
				Broadcast(one, masque);
				one.rank = byDefault ? 0 : 1;
				Ranger(out, one);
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
			ifreq cards[32] = {};
			ifconf liste = {};
			liste.ifc_len = static_cast<int>(sizeof(cards));
			liste.ifc_req = cards;
			if (::ioctl(s, SIOCGIFCONF, &liste) != 0) {
				(void)::close(s);
				return false;
			}
			const uint32 n = static_cast<uint32>(liste.ifc_len) / static_cast<uint32>(sizeof(ifreq));
			for (uint32 i = 0u; i < n && i < 32u; ++i) {
				const ifreq &c = cards[i];
				if (c.ifr_addr.sa_family != AF_INET) {
					continue;
				}
				ifreq drapeaux = c;
				if (::ioctl(s, SIOCGIFFLAGS, &drapeaux) != 0 || (drapeaux.ifr_flags & IFF_UP) == 0 || (drapeaux.ifr_flags & IFF_LOOPBACK) != 0) {
					continue;
				}
				NkNetInterface one;
				one.name = c.ifr_name;
				one.rank = NkNetInterfaceRank(c.ifr_name);
				if (one.rank < 0) {
					continue;
				}
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(&c.ifr_addr)->sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					one.address[k] = adresse[k];
				}
				ifreq masque = c;
				if (::ioctl(s, SIOCGIFNETMASK, &masque) == 0) {
					Broadcast(one, reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(&masque.ifr_netmask)->sin_addr));
				}
				Ranger(out, one);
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
				NkNetInterface one;
				one.name = c->ifa_name;
				one.rank = NkNetInterfaceRank(c->ifa_name);
				if (one.rank < 0) {
					continue;
				}
				const uint8 *adresse = reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(c->ifa_addr)->sin_addr);
				for (uint32 k = 0u; k < 4u; ++k) {
					one.address[k] = adresse[k];
				}
				if (c->ifa_netmask != nullptr) {
					Broadcast(one, reinterpret_cast<const uint8 *>(&reinterpret_cast<const sockaddr_in *>(c->ifa_netmask)->sin_addr));
				}
				Ranger(out, one);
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
