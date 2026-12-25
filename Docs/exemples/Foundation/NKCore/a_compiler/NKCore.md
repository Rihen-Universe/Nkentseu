<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NKCore.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NKCore.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier est le point d'entrée unique pour le module NKCore.

## Exemple 1 : Inclusion minimale pour utilisation des types et utilitaires

**Compilés le 25/12/2026 : `../noyau.cpp`** (sortie vérifiée par `../noyau.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Exemple `noyau.cpp` (sections `inclusion`, `bits`, `configuration`, `assertion`, `assertion_usage`). `NkIsPowerOfTwo` n'existe pas : c'est `NkBits::IsPowerOfTwo`. `NkVector`, `nk_string`, `NkHashMap`, `NkToString` et `"..."_nkstr` viennent de NKContainers, pas de NKCore ; `NKENTSEU_CHECK_RETURN`, `MAX_BUFFER_SIZE`, `NKENTSEU_PROFILE_SCOPE` et `NKENTSEU_ENABLE_PROFILING` n'existent pas dans NKCore.
`std::decay_t`, `std::is_same_v`, `std::move`, `printf` des fragments sont remplacés (bibliothèque standard interdite). Le variant se lit par `HoldsAlternative` et `Get<T>` (`GetIf`, `Visit` et `GetChecked` : voir NkVariant).
Les valeurs de `NkAssertAction` s'écrivent `NK_AssertAction_Continue`, etc.

```cpp fragment
// Fichier : app.cpp
#include "NKCore/NKCore.h"  // Seul include nécessaire pour NKCore

int main() {
	// Types portables
	nkentseu::nk_int32 count = 100;
	nkentseu::nk_float64 ratio = 3.14159;
	nkentseu::nk_string message = "Hello, NKCore!"_nkstr;

	// Utilitaires
	if (nkentseu::NkIsPowerOfTwo(count)) {
		NK_FOUNDATION_LOG_INFO("Count is power of two");
	}

	// Conteneurs
	nkentseu::NkVector<nkentseu::nk_string> items;
	items.Reserve(10);
	items.PushBack("Item 1"_nkstr);
	items.PushBack("Item 2"_nkstr);

	// Variant pour valeurs hétérogènes
	nkentseu::NkVariant<nkentseu::nk_int32, nkentseu::nk_float64, nkentseu::nk_string> value;
	value = 42;  // Stocke un int
	value.Visit([](auto&& v) {
		using T = std::decay_t<decltype(v)>;
		if constexpr (std::is_same_v<T, nkentseu::nk_int32>) {
			printf("Integer: %d\n", v);
		}
	});

	return 0;
}
```

## Exemple 2 : Assertions et logging avec contexte automatique

```cpp fragment
#include "NKCore/NKCore.h"

bool ProcessData(nkentseu::nk_ptr buffer, nkentseu::nk_size size) {
	// Assertions avec message personnalisé
	NKENTSEU_ASSERT_MSG(buffer != nullptr, "Buffer pointer cannot be null");
	NKENTSEU_ASSERT_MSG(size > 0, "Buffer size must be positive");
	NKENTSEU_ASSERT_MSG(size <= MAX_BUFFER_SIZE, "Buffer exceeds maximum size");

	// Logging avec niveau et contexte source automatique
	NK_FOUNDATION_LOG_DEBUG("Processing %zu bytes at %p", size, buffer);

	// Vérification conditionnelle avec retour automatique
	NKENTSEU_CHECK_RETURN(InitializeProcessor(), false);

	// ... traitement des données ...

	NK_FOUNDATION_LOG_INFO("Processing completed successfully");
	return true;
}
```

## Exemple 3 : Utilisation de NkVariant pour configuration polymorphique

```cpp fragment
#include "NKCore/NKCore.h"

// Configuration pouvant être bool, int, float ou string
using ConfigValue = nkentseu::NkVariant<
	nkentseu::nk_bool,
	nkentseu::nk_int32,
	nkentseu::nk_float64,
	nkentseu::nk_string
>;

class ConfigManager {
public:
	void Set(const nkentseu::nk_string& key, ConfigValue value) {
		m_config[key] = std::move(value);
	}

	template <typename T>
	nkentseu::nk_bool Get(const nkentseu::nk_string& key, T& out) const {
		auto it = m_config.find(key);
		if (it == m_config.end()) {
			return false;
		}

		// Accès type-safe avec vérification
		if (const T* value = it->second.template GetIf<T>()) {
			out = *value;
			return true;
		}
		return false;
	}

	// Visiteur pour affichage/debug
	void Print(const nkentseu::nk_string& key) const {
		auto it = m_config.find(key);
		if (it != m_config.end()) {
			it->second.Visit([&](auto&& value) {
				using ValueType = std::decay_t<decltype(value)>;
				printf("%s = ", key.c_str());
				if constexpr (std::is_same_v<ValueType, nkentseu::nk_string>) {
					printf("\"%s\"", value.c_str());
				} else {
					printf("%s", nkentseu::NkToString(value).c_str());
				}
				printf("\n");
			});
		}
	}

private:
	nkentseu::NkHashMap<nkentseu::nk_string, ConfigValue> m_config;
};
```

## Exemple 4 : Algorithmes et manipulation de bits

```cpp fragment
#include "NKCore/NKCore.h"

void BitManipulationExample() {
	// Comptage de bits
	nkentseu::nk_uint32 flags = 0b10110100;
	nkentseu::nk_int32 activeBits = nkentseu::NkBits::CountBits(flags);
	printf("Active flags: %d\n", activeBits);  // 3

	// Rotation de bits
	nkentseu::nk_uint32 value = 0x12345678;
	nkentseu::nk_uint32 rotated = nkentseu::NkBits::RotateLeft(value, 8);
	printf("Rotated: 0x%08X\n", rotated);  // 0x34567812

	// Extraction de champ de bits
	nkentseu::nk_uint32 packet = 0xABCD1234;
	nkentseu::nk_uint32 header = nkentseu::NkBits::ExtractBits(packet, 28, 4);
	printf("Header: 0x%X\n", header);  // 0xA (bits 28-31)

	// Changement d'endianness pour réseau
	nkentseu::nk_uint32 hostValue = 0x12345678;
	nkentseu::nk_uint32 netValue = nkentseu::NkBits::ByteSwap32(hostValue);
	printf("Network order: 0x%08X\n", netValue);  // 0x78563412
}
```

## Exemple 5 : Configuration du framework via NKCore/NkConfig.h

```cpp fragment
// Avant d'inclure NKCore.h, configurer les options du framework
#define NKENTSEU_DEBUG              // Activer le mode debug
#define NKENTSEU_ENABLE_PROFILING   // Activer le profiling
#define NKENTSEU_MATH_USE_DOUBLE    // Utiliser double précision pour les maths

#include "NKCore/NKCore.h"  // Les options ci-dessus seront prises en compte

void ConfiguredApplication() {
	// Vérification du mode de build
	#if NKENTSEU_IS_DEBUG
		NK_FOUNDATION_LOG_INFO("Running in Debug mode");
		NKENTSEU_DEBUG_ONLY(EnableDebugOverlays());
	#else
		NK_FOUNDATION_LOG_INFO("Running in Release mode");
	#endif

	// Précision mathématique configurée
	#if defined(NKENTSEU_MATH_PRECISION_DOUBLE)
		using Real = nkentseu::nk_float64;
	#else
		using Real = nkentseu::nk_float32;
	#endif

	Real pi = NKENTSEU_PI_DOUBLE;  // Constante avec précision adaptée
	printf("Pi = %.15f\n", static_cast<double>(pi));

	// Profiling scope (actif seulement si NKENTSEU_ENABLE_PROFILING)
	NKENTSEU_PROFILE_SCOPE("ConfiguredApplication");
	// ... code à profiler ...
}
```

## Ancien exemple du bloc du module (retiré de NKCore.h le 24/12/2026)

Faux pour NKCore seul : NkVector et nk_string viennent de NKContainers, et NK_FOUNDATION_LOG_INFO de NKPlatform.
Gardé ici tel qu'il était.

```cpp fragment
// Inclusion unique du module Core
#include "NKCore/NKCore.h"

void Example() {
    // Types portables
    nkentseu::nk_int32 count = 42;
    nkentseu::nk_string name = "Example"_nkstr;

    // Conteneurs
    nkentseu::NkVector<nkentseu::nk_int32> numbers;
    numbers.PushBack(1);
    numbers.PushBack(2);

    // Utilitaires
    if (nkentseu::NkIsPowerOfTwo(count)) {
        NK_FOUNDATION_LOG_INFO("Count is power of two");
    }
}
```
