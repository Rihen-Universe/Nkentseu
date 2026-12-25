<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkBits.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkBits.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des utilitaires optimisés pour manipulation de bits.

## Exemple 1 : Comptage de bits pour gestion de ressources

**Compilés le 25/12/2026 : `../bits_complet.cpp`** (sortie vérifiée par `../bits_complet.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`printf`, `std::memcpy`, `malloc`/`free`, `<cstring>`, `<cstdlib>` et `NKENTSEU_ASSERT_MSG` des fragments sont remplacés (bibliothèque standard interdite ; l'assertion est le sujet de la page NkAssert). `#pragma pack` n'est plus nécessaire : l'en-tête est écrit octet par octet.
`FindFirstSet` rend un indice à partir de 0 et -1 si aucun bit n'est à 1 ; `ByteSwap16/32` échangent toujours les octets (ils ne dépendent pas de l'endianness de la machine, contrairement à `NkToBigEndianXX`).
Le fragment 5 gardait le pointeur d'origine avant l'adresse alignée pour `free` : sans `malloc`, l'exemple utilise un tampon fixe.

```cpp fragment
#include "NKCore/NkBits.h"

// Gestionnaire de slots avec bitmask
class SlotAllocator {
public:
	static constexpr int MAX_SLOTS = 32;

	SlotAllocator() : m_freeSlots(0xFFFFFFFFu) {}  // Tous libres initialement

	// Allouer le premier slot libre
	int Allocate() {
		int slot = nkentseu::NkBits::FindFirstSet(m_freeSlots);
		if (slot < 0) {
			return -1;  // Aucun slot libre
		}
		// Marquer comme utilisé (clear le bit)
		m_freeSlots &= ~(1u << slot);
		return slot;
	}

	// Libérer un slot
	void Free(int slot) {
		NKENTSEU_ASSERT_MSG(slot >= 0 && slot < MAX_SLOTS, "Invalid slot index");
		m_freeSlots |= (1u << slot);  // Set le bit = libre
	}

	// Compter les slots libres
	int CountFree() const {
		return nkentseu::NkBits::CountBits(m_freeSlots);
	}

	// Vérifier si un slot est libre
	bool IsFree(int slot) const {
		return (m_freeSlots & (1u << slot)) != 0;
	}

private:
	nkentseu::nk_uint32 m_freeSlots;  // Bit i = 1 → slot i libre
};

// Usage
void Example1() {
	SlotAllocator allocator;

	int s1 = allocator.Allocate();  // s1 == 0
	int s2 = allocator.Allocate();  // s2 == 1

	printf("Free slots: %d/%d\n",
		allocator.CountFree(),
		SlotAllocator::MAX_SLOTS);  // "Free slots: 30/32"

	allocator.Free(s1);
	printf("Slot 0 is %s\n",
		allocator.IsFree(0) ? "free" : "used");  // "free"
}
```

## Exemple 2 : Conversion endianness pour protocoles réseau

```cpp fragment
#include "NKCore/NkBits.h"
#include <cstring>  // Pour memcpy

// En-tête de paquet réseau (format big-endian)
#pragma pack(push, 1)
struct NetworkHeader {
	nkentseu::nk_uint16 magic;      // 0xABCD en big-endian
	nkentseu::nk_uint16 version;    // Version du protocole
	nkentseu::nk_uint32 payloadSize;// Taille des données suivantes
	nkentseu::nk_uint32 checksum;   // CRC32 du payload
};
#pragma pack(pop)

// Sérialisation : hôte → réseau (big-endian)
void SerializeHeader(const NetworkHeader& host, void* buffer) {
	NetworkHeader net;
	net.magic = nkentseu::NkBits::ByteSwap16(host.magic);
	net.version = nkentseu::NkBits::ByteSwap16(host.version);
	net.payloadSize = nkentseu::NkBits::ByteSwap32(host.payloadSize);
	net.checksum = nkentseu::NkBits::ByteSwap32(host.checksum);

	std::memcpy(buffer, &net, sizeof(NetworkHeader));
}

// Désérialisation : réseau (big-endian) → hôte
bool DeserializeHeader(const void* buffer, NetworkHeader& host) {
	NetworkHeader net;
	std::memcpy(&net, buffer, sizeof(NetworkHeader));

	// Validation du magic number après conversion
	host.magic = nkentseu::NkBits::ByteSwap16(net.magic);
	if (host.magic != 0xABCD) {
		return false;  // Magic incorrect : paquet corrompu ou mauvais protocole
	}

	host.version = nkentseu::NkBits::ByteSwap16(net.version);
	host.payloadSize = nkentseu::NkBits::ByteSwap32(net.payloadSize);
	host.checksum = nkentseu::NkBits::ByteSwap32(net.checksum);

	return true;
}

// Usage
void Example2() {
	NetworkHeader hostHeader;
	hostHeader.magic = 0xABCD;
	hostHeader.version = 0x0002;
	hostHeader.payloadSize = 1024;
	hostHeader.checksum = 0xDEADBEEF;

	// Sérialiser pour envoi réseau
	uint8_t buffer[sizeof(NetworkHeader)];
	SerializeHeader(hostHeader, buffer);

	// ... envoyer buffer sur le réseau ...

	// Désérialiser à la réception
	NetworkHeader received;
	if (DeserializeHeader(buffer, received)) {
		printf("Received v%d, payload %u bytes\n",
			received.version,
			received.payloadSize);
	}
}
```

## Exemple 3 : Rotation de bits pour algorithmes cryptographiques simples

```cpp fragment
#include "NKCore/NkBits.h"

// Chiffrement/déchiffrement XOR + rotation (toy example, pas pour production)
class SimpleCipher {
public:
	explicit SimpleCipher(nkentseu::nk_uint32 key) : m_key(key) {}

	// Chiffrer un bloc 32-bit
	nkentseu::nk_uint32 Encrypt(nkentseu::nk_uint32 plaintext) {
		nkentseu::nk_uint32 state = plaintext ^ m_key;
		state = nkentseu::NkBits::RotateLeft(state, 7);
		state ^= nkentseu::NkBits::RotateLeft(m_key, 3);
		return state;
	}

	// Déchiffrer (opération inverse)
	nkentseu::nk_uint32 Decrypt(nkentseu::nk_uint32 ciphertext) {
		nkentseu::nk_uint32 state = ciphertext;
		state ^= nkentseu::NkBits::RotateLeft(m_key, 3);
		state = nkentseu::NkBits::RotateRight(state, 7);  // Inverse de RotateLeft
		return state ^ m_key;
	}

	// Vérifier l'intégrité via checksum bit-count based
	static nkentseu::nk_uint8 ComputeChecksum(nkentseu::nk_uint32 data) {
		// Checksum simple : popcount modulo 256
		return static_cast<nkentseu::nk_uint8>(
			nkentseu::NkBits::CountBits(data) & 0xFF
		);
	}

private:
	nkentseu::nk_uint32 m_key;
};

// Usage
void Example3() {
	SimpleCipher cipher(0x12345678);

	nkentseu::nk_uint32 original = 0xDEADBEEF;
	nkentseu::nk_uint32 encrypted = cipher.Encrypt(original);
	nkentseu::nk_uint32 decrypted = cipher.Decrypt(encrypted);

	printf("Original:  0x%08X\n", original);
	printf("Encrypted: 0x%08X\n", encrypted);
	printf("Decrypted: 0x%08X\n", decrypted);
	// decrypted == original si la clé est correcte

	// Vérification d'intégrité
	nkentseu::nk_uint8 checksum = SimpleCipher::ComputeChecksum(original);
	printf("Checksum: 0x%02X (%d bits set)\n",
		checksum,
		nkentseu::NkBits::CountBits(original));
}
```

## Exemple 4 : Extraction/insertion de champs pour parsing binaire

```cpp fragment
#include "NKCore/NkBits.h"

// Format de paquet personnalisé : [flags:4][type:4][length:16][payload:*]
struct CustomPacket {
	nkentseu::nk_uint8 flags;    // Bits 0-3: version, 4-7: options
	nkentseu::nk_uint8 type;     // Type de payload
	nkentseu::nk_uint16 length;  // Taille du payload
	// ... payload suit ...

	// Extraire la version (bits 0-3 de flags)
	nkentseu::nk_uint8 GetVersion() const {
		return nkentseu::NkBits::ExtractBits(flags, 0, 4);
	}

	// Définir la version (bits 0-3 de flags)
	void SetVersion(nkentseu::nk_uint8 version) {
		NKENTSEU_ASSERT_MSG(version < 16, "Version must fit in 4 bits");
		flags = nkentseu::NkBits::InsertBits(flags, version, 0, 4);
	}

	// Extraire les options (bits 4-7 de flags)
	nkentseu::nk_uint8 GetOptions() const {
		return nkentseu::NkBits::ExtractBits(flags, 4, 4);
	}

	// Définir les options
	void SetOptions(nkentseu::nk_uint8 options) {
		NKENTSEU_ASSERT_MSG(options < 16, "Options must fit in 4 bits");
		flags = nkentseu::NkBits::InsertBits(flags, options, 4, 4);
	}
};

// Usage
void Example4() {
	CustomPacket pkt;
	pkt.flags = 0;  // Init à zéro

	// Construire un paquet : version=3, options=0b1010, type=7, length=256
	pkt.SetVersion(3);
	pkt.SetOptions(0b1010);
	pkt.type = 7;
	pkt.length = 256;

	printf("Flags byte: 0x%02X (binary: ", pkt.flags);
	for (int i = 7; i >= 0; --i) {
		printf("%d", (pkt.flags >> i) & 1);
	}
	printf(")\n");
	// Output: Flags byte: 0xA3 (binary: 10100011)
	//         ^^^^ options=1010, ^^^^ version=0011

	// Parser un paquet reçu
	nkentseu::nk_uint8 receivedFlags = 0xE5;  // 11100101
	nkentseu::nk_uint8 version = nkentseu::NkBits::ExtractBits(receivedFlags, 0, 4);  // 0101 = 5
	nkentseu::nk_uint8 options = nkentseu::NkBits::ExtractBits(receivedFlags, 4, 4);  // 1110 = 14

	printf("Parsed: version=%d, options=0b%04b\n", version, options);
}
```

## Exemple 5 : Alignement mémoire via NextPowerOfTwo

```cpp fragment
#include "NKCore/NkBits.h"
#include <cstdlib>  // Pour malloc/free

// Allocateur avec alignement puissance de 2
class AlignedAllocator {
public:
	// Allouer size bytes alignés sur alignement (doit être puissance de 2)
	static void* Allocate(nkentseu::nk_size size, nkentseu::nk_size alignment) {
		NKENTSEU_ASSERT_MSG(
			nkentseu::NkBits::IsPowerOfTwo(alignment),
			"Alignment must be power of two"
		);

		// Arrondir la taille à la prochaine puissance de 2 si demandée
		nkentseu::nk_size alignedSize = nkentseu::NkBits::NextPowerOfTwo(
			static_cast<nkentseu::nk_uint32>(size)
		);

		// Allocation avec sur-allocation pour alignement
		void* raw = std::malloc(alignedSize + alignment);
		if (!raw) {
			return nullptr;
		}

		// Calcul de l'adresse alignée
		uintptr_t addr = reinterpret_cast<uintptr_t>(raw);
		uintptr_t aligned = (addr + alignment - 1) & ~(alignment - 1);

		// Stocker le pointeur original juste avant l'adresse alignée pour free()
		reinterpret_cast<void**>(aligned)[-1] = raw;

		return reinterpret_cast<void*>(aligned);
	}

	// Libérer une mémoire allouée par Allocate()
	static void Free(void* ptr) {
		if (!ptr) {
			return;
		}
		// Récupérer le pointeur original stocké avant l'adresse alignée
		void* raw = reinterpret_cast<void**>(ptr)[-1];
		std::free(raw);
	}
};

// Usage
void Example5() {
	// Allouer 1000 bytes alignés sur 64 bytes
	void* buffer = AlignedAllocator::Allocate(1000, 64);
	if (buffer) {
		printf("Allocated at %p (aligned to 64 bytes)\n", buffer);

		// Vérifier l'alignement
		uintptr_t addr = reinterpret_cast<uintptr_t>(buffer);
		printf("Address mod 64: %zu (should be 0)\n", addr % 64);

		// ... utiliser buffer ...

		AlignedAllocator::Free(buffer);
	}
}
```
