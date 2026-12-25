<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkTypes.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkTypes.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des types portables et des utilitaires pour le développement
multiplateforme avec NKCore.

## Exemple 1 : Utilisation des types entiers fixes

**Compilés le 25/12/2026 : `../types.cpp`** (sortie vérifiée par `../types.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`NkFoundationLog.h`, `NK_FOUNDATION_LOG_*`, `send`/`recv`/`memcpy`/`<cstring>`, `sqrt` et `GenerateUniqueId` des fragments ne sont pas disponibles : l'exemple n'utilise pas la bibliothèque standard.
`NkReal`, `NkRadians` et `NkDegrees` sont dans `nkentseu::math` (et non `nkentseu::core`), alors que `NkHandle`, `NkID64` et `INVALID_HANDLE` sont dans `nkentseu::core`.
`NkToBigEndianXX` échange les octets sur une machine little-endian ; `NkToLittleEndianXX` est alors le MÊME échange (et ne fait rien en big-endian) : le nom induit en erreur pour relire un paquet réseau, mieux vaut relire avec `NkToBigEndianXX`.
`Byte` tronque sans avertir : `Byte::from(1000L)` vaut 232, et `0x8F << 2` donne 60 (0x3C).

```cpp fragment
#include "NKCore/NkTypes.h"

void ProcessData() {
	// Types avec taille garantie
	nkentseu::int8 smallValue = -128;
	nkentseu::uint32 counter = 0;
	nkentseu::int64 largeNumber = 9223372036854775807LL;

	// Alias courts pour code interne (déconseillé en API publique)
	using namespace nkentseu;
	u32 fastCounter = 0;  // Équivalent à uint32

	// Alias avec préfixe nk_ pour API publique
	nk_uint64 uniqueId = GenerateUniqueId();
}
```

## Exemple 2 : Utilisation du wrapper Byte pour opérations bitwise

```cpp fragment
#include "NKCore/NkTypes.h"

constexpr nkentseu::Byte ComputeFlags() {
	using namespace nkentseu;

	// Construction constexpr
	Byte flags = Byte::from(0xFF);

	// Opérations bitwise constexpr
	flags = flags & Byte::from(0x0F);  // Masquage bas nibble
	flags = flags | Byte::from(0x80);  // Set bit 7

	// Décalages constexpr
	flags = flags << 2;  // Décalage gauche

	return flags;
}

void UseByte() {
	constexpr Byte result = ComputeFlags();

	// Conversion explicite vers uint8
	uint8 value = static_cast<uint8>(result);

	// Conversion depuis d'autres types
	Byte fromInt = Byte::from(42);
	Byte fromLong = Byte::from(1000L);  // Tronqué à 0xE8 (232)
}
```

## Exemple 3 : Gestion des identifiants et handles

```cpp fragment
#include "NKCore/NkTypes.h"

class ResourceManager {
public:
	using ResourceHandle = nkentseu::core::NkHandle;
	using ResourceId = nkentseu::core::NkID64;

	ResourceHandle CreateResource(const char* name) {
		ResourceId id = GenerateResourceId(name);
		ResourceHandle handle = static_cast<ResourceHandle>(id);

		if (handle != nkentseu::core::INVALID_HANDLE) {
			m_resources[handle] = LoadResource(id);
		}
		return handle;
	}

	bool IsValid(ResourceHandle handle) const {
		return handle != nkentseu::core::INVALID_HANDLE;
	}

private:
	nkentseu::core::NkID64 GenerateResourceId(const char* name) {
		// Génération d'ID unique (hash, compteur, etc.)
		return static_cast<nkentseu::core::NkID64>(ComputeHash(name));
	}

	nkentseu::core::NkID64 ComputeHash(const char* str);
	// ... autres membres ...
};
```

## Exemple 4 : Conversion d'endianness pour protocole réseau

```cpp fragment
#include "NKCore/NkTypes.h"
#include <cstring>

struct NetworkHeader {
	nkentseu::uint16 magic;      // 0xABCD en big-endian
	nkentseu::uint32 payloadSize;
	nkentseu::uint64 timestamp;
};

void SendPacket(int socket, const void* payload, nkentseu::usize size) {
	using namespace nkentseu;

	NetworkHeader header;
	header.magic = NkToBigEndian16(0xABCD);
	header.payloadSize = NkToBigEndian32(static_cast<uint32>(size));
	header.timestamp = NkToBigEndian64(GetTimestamp());

	// Envoi : header en big-endian + payload
	send(socket, &header, sizeof(header), 0);
	send(socket, payload, static_cast<size_t>(size), 0);
}

bool ReceiveHeader(int socket, NetworkHeader& outHeader) {
	using namespace nkentseu;

	if (recv(socket, &outHeader, sizeof(outHeader), MSG_WAITALL) != sizeof(outHeader)) {
		return false;
	}

	// Conversion depuis big-endian vers host order
	outHeader.magic = NkToLittleEndian16(outHeader.magic);
	outHeader.payloadSize = NkToLittleEndian32(outHeader.payloadSize);
	outHeader.timestamp = NkToLittleEndian64(outHeader.timestamp);

	return true;
}
```

## Exemple 5 : Types mathématiques avec précision configurable

```cpp fragment
#include "NKCore/NkTypes.h"

// Définir avant inclusion pour utiliser double précision
// #define NKENTSEU_MATH_USE_DOUBLE
#include "NKCore/NkTypes.h"

namespace nkentseu::math {

	// Fonction utilisant NkReal (précision configurable)
	NkReal ComputeDistance(NkReal x1, NkReal y1, NkReal x2, NkReal y2) {
		NkReal dx = x2 - x1;
		NkReal dy = y2 - y1;
		return sqrt(dx * dx + dy * dy);
	}

	// Conversion degrés <-> radians avec types explicites
	NkRadians DegreesToRadians(NkDegrees degrees) {
		constexpr NkReal DegToRad = static_cast<NkReal>(3.14159265358979323846 / 180.0);
		return degrees * DegToRad;
	}

	NkDegrees RadiansToDegrees(NkRadians radians) {
		constexpr NkReal RadToDeg = static_cast<NkReal>(180.0 / 3.14159265358979323846);
		return radians * RadToDeg;
	}

} // namespace nkentseu::math
```

## Exemple 6 : Utilisation des constantes de limites et valeurs spéciales

```cpp fragment
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkFoundationLog.h"

void ValidateInputs(nkentseu::int32 value, nkentseu::usize index) {
	using namespace nkentseu;

	// Vérification des limites
	if (value < NKENTSEU_INT32_MIN || value > NKENTSEU_INT32_MAX) {
		NK_FOUNDATION_LOG_ERROR("Value out of int32 range");
		return;
	}

	// Vérification d'index valide
	if (index == NKENTSEU_INVALID_INDEX) {
		NK_FOUNDATION_LOG_ERROR("Invalid index provided");
		return;
	}

	// Utilisation de NK_NULL pour les pointeurs
	void* ptr = NK_NULL;
	if (ptr == NK_NULL) {
		NK_FOUNDATION_LOG_DEBUG("Pointer is null as expected");
	}
}
```

## Exemple 7 : Combinaison avec d'autres modules NKCore/NKPlatform

```cpp fragment
#include "NKPlatform/NkPlatformDetect.h"   // NKENTSEU_PLATFORM_*
#include "NKPlatform/NkArchDetect.h"       // NKENTSEU_ARCH_*
#include "NKCore/NkTypes.h"                // Types portables
#include "NKCore/NkCoreApi.h"              // NKENTSEU_CORE_API

// Fonction utilisant types NKCore avec export API
NKENTSEU_CORE_API nkentseu::uint64 ComputeChecksum(
	const nkentseu::uint8* data,
	nkentseu::usize size
) {
	using namespace nkentseu;

	uint64 hash = 0;

	// Boucle optimisée selon l'architecture
	#if defined(NKENTSEU_ARCH_64BIT)
		// Traitement par blocs de 8 bytes sur 64-bit
		for (usize i = 0; i + 8 <= size; i += 8) {
			uint64 block;
			memcpy(&block, data + i, sizeof(block));
			hash ^= NkToLittleEndian64(block);
			hash = (hash << 5) | (hash >> 59);  // Rotation
		}
	#else
		// Traitement byte-à-byte sur 32-bit
		for (usize i = 0; i < size; ++i) {
			hash ^= data[i];
			hash = (hash << 3) | (hash >> 61);
		}
	#endif

	return hash;
}
```
