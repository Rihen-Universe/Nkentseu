<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkAssert.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/Assert/NkAssert.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit les macros principales pour assertions runtime et compile-time.

## Exemple 1 : Assertions basiques pour validation de préconditions

**Compilés le 25/12/2026 : `../assertions.cpp`** (sortie vérifiée par `../assertions.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Une assertion qui échoue avec le gestionnaire PAR DÉFAUT arrête le programme : l'exemple installe un gestionnaire qui capture l'échec et rend « continuer ». `MAX_BUFFER_SIZE`, `HW_SUCCESS`, `std::is_trivially_copyable`, `memcpy`, `NKCore/NkResult.h` et `NK_FOUNDATION_LOG_*` des fragments n'existent pas ou sont interdits ; `NKENTSEU_STATIC_ASSERT` prend DEUX arguments (condition, message), la définition à trois de NkAssert.h étant masquée par celle de NkMacros.h (code mort).
`NKENTSEU_VERIFY(expression)` évalue toujours son expression et, en débogage, déclenche l'assertion si elle est fausse ; en production il ne fait qu'évaluer. `NKENTSEU_ASSERT` n'évalue pas sa condition en production.
`NkAssert.h` inclut `NkDebugBreak.h` AVANT `NkConfig.h` : `NKENTSEU_DEBUGBREAK_IF` y est donc vide (voir la note de NkDebugBreak). `m_size >= 0` sur un entier non signé (fragment 4) est toujours vrai : ne l'écris pas. CORRIGÉ le 26/12/2026 : `NkDebugBreak.h` inclut `NkConfig.h`, `NKENTSEU_DEBUGBREAK_IF` n'est plus vide.
Exemple complet partagé avec les pages NkAssertHandler et NkAssertion : `assertions.cpp`.

```cpp fragment
#include "NKCore/Assert/NkAssert.h"

void ProcessData(void* buffer, size_t size, int flags) {
	// Préconditions de base
	NKENTSEU_ASSERT(buffer != nullptr);
	NKENTSEU_ASSERT_MSG(size > 0, "Buffer size must be positive");
	NKENTSEU_ASSERT_MSG(size <= MAX_BUFFER_SIZE, "Buffer exceeds maximum allowed size");

	// Validation de flags avec message explicite
	NKENTSEU_ASSERT_MSG(
		(flags & ~(VALID_FLAG_MASK)) == 0,
		"Invalid flags provided: only bits 0-3 are supported"
	);

	// ... traitement des données ...
}
```

## Exemple 2 : NKENTSEU_VERIFY pour expressions avec effets de bord

```cpp fragment
#include "NKCore/Assert/NkAssert.h"
#include "NKCore/NkResult.h"

bool InitializeSubsystem() {
	// Initialisation critique : toujours exécutée, même en release
	// En debug : échec → breakpoint pour inspection
	// En release : échec → log ignoré, retourne false pour gestion gracieuse
	NKENTSEU_VERIFY(ConfigureHardware() == HW_SUCCESS);
	NKENTSEU_VERIFY(AllocateResources() == RES_SUCCESS);

	// Assertion normale : désactivée en release
	NKENTSEU_ASSERT(m_resourceCount > 0);

	return true;
}

void CleanupSubsystem() {
	// Libération avec vérification : toujours exécutée
	NKENTSEU_VERIFY(ReleaseResources() == RES_SUCCESS);
	NKENTSEU_VERIFY(DeconfigureHardware() == HW_SUCCESS);

	// Post-condition : seulement vérifiée en debug
	NKENTSEU_ASSERT(m_resourceCount == 0);
}
```

## Exemple 3 : Assertions compile-time pour validation de types

```cpp fragment
#include "NKCore/Assert/NkAssert.h"
#include "NKCore/NkTypes.h"
#include <type_traits>

// Template avec contraintes de type vérifiées à la compilation
template <typename T>
class SerializedBuffer {
	// Validation compile-time des propriétés requises
	NKENTSEU_STATIC_ASSERT(std::is_trivially_copyable<T>::value,
		"T must be trivially copyable for serialization");
	NKENTSEU_STATIC_ASSERT(!std::is_pointer<T>::value,
		"T cannot be a pointer type (use smart pointers or values)");
	NKENTSEU_STATIC_ASSERT(sizeof(T) <= MAX_SERIALIZED_SIZE,
		"T exceeds maximum serialized size limit");

public:
	void Serialize(uint8_t* output) const {
		// Safe memcpy grâce aux assertions statiques ci-dessus
		memcpy(output, &m_value, sizeof(T));
	}

private:
	T m_value;
};

// Usage : ces lignes compileront ou échoueront selon les contraintes
SerializedBuffer<int> intBuffer;        // ✓ OK : int est trivially copyable
SerializedBuffer<float> floatBuffer;    // ✓ OK
// SerializedBuffer<std::string> strBuffer; // ✗ Échec : std::string n'est pas trivially copyable
```

## Exemple 4 : Invariants de classe avec assertions debug-only

```cpp fragment
#include "NKCore/Assert/NkAssert.h"

class CircularQueue {
public:
	void Push(int value) {
		// Préconditions
		NKENTSEU_ASSERT(!IsFull());
		NKENTSEU_ASSERT(m_writeIndex < m_capacity);

		// Opération
		m_buffer[m_writeIndex] = value;
		m_writeIndex = (m_writeIndex + 1) % m_capacity;
		++m_size;

		// Invariants post-opération (debug only)
		NKENTSEU_ASSERT(m_size <= m_capacity);
		NKENTSEU_ASSERT(m_writeIndex < m_capacity);
		NKENTSEU_ASSERT(m_readIndex < m_capacity);
	}

	int Pop() {
		NKENTSEU_ASSERT(!IsEmpty());

		int value = m_buffer[m_readIndex];
		m_readIndex = (m_readIndex + 1) % m_capacity;
		--m_size;

		// Invariants post-opération
		NKENTSEU_ASSERT(m_size >= 0);
		NKENTSEU_ASSERT(m_readIndex < m_capacity);

		return value;
	}

	// Méthode de vérification d'invariants (appelable manuellement en debug)
	void ValidateInvariants() const {
		NKENTSEU_ASSERT(m_buffer != nullptr);
		NKENTSEU_ASSERT(m_capacity > 0);
		NKENTSEU_ASSERT(m_size >= 0 && m_size <= static_cast<int>(m_capacity));
		NKENTSEU_ASSERT(m_readIndex < m_capacity);
		NKENTSEU_ASSERT(m_writeIndex < m_capacity);
	}

private:
	int* m_buffer = nullptr;
	size_t m_capacity = 0;
	int m_size = 0;
	size_t m_readIndex = 0;
	size_t m_writeIndex = 0;
};
```

## Exemple 5 : Configuration du système d'assertions au démarrage

```cpp fragment
#include "NKCore/Assert/NkAssert.h"
#include "NKCore/Assert/NkAssertHandler.h"
#include "NKCore/NkFoundationLog.h"

// Handler personnalisé pour environnement de développement
nkentseu::NkAssertAction DevEnvironmentCallback(const nkentseu::NkAssertionInfo& info) {
	// Logging structuré avec contexte complet
	NK_FOUNDATION_LOG_ERROR(
		"ASSERT: %s\n  Location: %s:%d in %s\n  Details: %s",
		info.expression,
		info.file,
		info.line,
		info.function,
		info.message && info.message[0] ? info.message : "(no details)"
	);

	// En développement : breakpoint pour inspection interactive
	return nkentseu::NkAssertAction::NK_AssertAction_Break;
}

// Handler pour tests automatisés : capture sans interruption
nkentseu::NkAssertAction TestEnvironmentCallback(const nkentseu::NkAssertionInfo& info) {
	// Enregistrer l'assertion pour rapport de test
	TestReporter::RecordAssertionFailure(info);

	// Continuer l'exécution du test
	return nkentseu::NkAssertAction::NK_AssertAction_Continue;
}

// Configuration conditionnelle au démarrage
void ConfigureAssertionSystem() {
	#if defined(NKENTSEU_DEBUG)
		#if defined(RUNNING_TESTS)
			nkentseu::NkAssertHandler::SetCallback(TestEnvironmentCallback);
			NK_FOUNDATION_LOG_INFO("Assertions: Test mode with capture handler");
		#else
			nkentseu::NkAssertHandler::SetCallback(DevEnvironmentCallback);
			NK_FOUNDATION_LOG_INFO("Assertions: Dev mode with breakpoint handler");
		#endif
	#else
		// En release : utiliser le handler par défaut (abort sur échec)
		nkentseu::NkAssertHandler::SetCallback(nullptr);
		NK_FOUNDATION_LOG_INFO("Assertions: Release mode with default abort handler");
	#endif
}
```
