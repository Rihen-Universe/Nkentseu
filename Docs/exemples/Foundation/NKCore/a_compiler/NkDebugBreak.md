<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkDebugBreak.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/Assert/NkDebugBreak.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des macros portables pour points d'arrêt débogueur.

## Exemple 1 : Assertions de débogage avec point d'arrêt automatique

**Compilés le 25/12/2026 : `../point_arret.cpp`** (sortie vérifiée par `../point_arret.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Un point d'arrêt déclenché SANS débogueur arrête le processus : l'exemple n'exécute jamais un `NKENTSEU_DEBUGBREAK_IF` dont la condition est vraie, et ses assertions ne cassent que si un drapeau est levé (il ne l'est pas).
`NKCore/NkFoundationLog.h`, `NKENTSEU_MAX_INT64` et `NKCore/NkBuiltin.h` pour `NKENTSEU_BUILTIN_*` du fragment sont inexacts : le journal est `NKPlatform/NkFoundationLog.h` (sortie instable), les contextes `NKENTSEU_BUILTIN_FILE/LINE/FUNCTION` sont dans `NKCore/NkPlatform.h`, et le maximum s'écrit `NkNumericLimits<nk_int64>::max()`.
Défaut du code : `Assert/NkDebugBreak.h` teste `NKENTSEU_DEBUG` sans inclure `NkConfig.h`, qui la définit : inclus seul, `NKENTSEU_DEBUGBREAK_IF` est VIDE même en débogage. Inclus `NKCore/NkConfig.h` avant. Banc : `banc_defaut_debugbreak_config.cpp` (le macro se développe en `((void)0)`, code 1). CORRIGÉ le 26/12/2026 : `NkDebugBreak.h` inclut `NkConfig.h` ; l'inclure avant n'est plus nécessaire.
En version de production, `NKENTSEU_DEBUGBREAK_IF` est vide : sa condition n'est même pas évaluée.

**Compilés le 25/12/2026 : `../point_arret.cpp`** (sortie vérifiée par `../point_arret.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Un point d'arrêt déclenché SANS débogueur arrête le processus : l'exemple n'exécute jamais un `NKENTSEU_DEBUGBREAK_IF` dont la condition est vraie, et ses assertions ne cassent que si un drapeau est levé (il ne l'est pas).
`NKCore/NkFoundationLog.h`, `NKENTSEU_MAX_INT64` et `NKCore/NkBuiltin.h` pour `NKENTSEU_BUILTIN_*` du fragment sont inexacts : le journal est `NKPlatform/NkFoundationLog.h` (sortie instable), les contextes `NKENTSEU_BUILTIN_FILE/LINE/FUNCTION` sont dans `NKCore/NkPlatform.h`, et le maximum s'écrit `NkNumericLimits<nk_int64>::max()`.
Défaut du code : `Assert/NkDebugBreak.h` teste `NKENTSEU_DEBUG` sans inclure `NkConfig.h`, qui la définit : inclus seul, `NKENTSEU_DEBUGBREAK_IF` est VIDE même en débogage. Inclus `NKCore/NkConfig.h` avant. Banc : `banc_defaut_debugbreak_config.cpp` (le macro se développe en `((void)0)`, code 1). CORRIGÉ le 26/12/2026 : `NkDebugBreak.h` inclut `NkConfig.h` ; l'inclure avant n'est plus nécessaire.
En version de production, `NKENTSEU_DEBUGBREAK_IF` est vide : sa condition n'est même pas évaluée.

```cpp fragment
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkFoundationLog.h"

// Macro d'assertion personnalisée avec break debugger
#define NK_DEBUG_ASSERT(condition, msg) \
do { \
	if (!(condition)) { \
		NK_FOUNDATION_LOG_ERROR("Assertion failed: %s at %s:%d", \
			msg, __FILE__, __LINE__); \
		NKENTSEU_DEBUGBREAK_IF(true); \
	} \
} while (0)

void ProcessBuffer(void* buffer, size_t size) {
	// Vérifications de préconditions en debug
	NK_DEBUG_ASSERT(buffer != nullptr, "Buffer pointer is null");
	NK_DEBUG_ASSERT(size > 0, "Buffer size must be positive");
	NK_DEBUG_ASSERT(size <= MAX_BUFFER_SIZE, "Buffer size exceeds limit");

	// ... traitement du buffer ...
}

// En mode debug : si une assertion échoue, le débogueur s'arrête ici
// En mode release : les checks sont compilés mais NKENTSEU_DEBUGBREAK_IF est no-op
```

## Exemple 2 : Validation d'invariants avec break conditionnel

```cpp fragment
#include "NKCore/Assert/NkDebugBreak.h"

class DataStructure {
public:
	void AddItem(int value) {
		// Invariant : la taille ne doit pas dépasser la capacité
		NKENTSEU_DEBUGBREAK_IF(m_size >= m_capacity);

		// Invariant : pas de doublons si mode strict
		#if defined(ENABLE_STRICT_MODE)
			NKENTSEU_DEBUGBREAK_IF(Contains(value));
		#endif

		// ... ajout effectif ...
		m_items[m_size++] = value;
	}

	void RemoveItem(int index) {
		// Invariant : index dans les bornes valides
		NKENTSEU_DEBUGBREAK_IF(index < 0 || index >= static_cast<int>(m_size));

		// ... suppression effective ...
	}

	// Méthode de vérification d'intégrité (debug only)
	void ValidateIntegrity() const {
		NKENTSEU_DEBUGBREAK_IF(m_size > m_capacity);
		NKENTSEU_DEBUGBREAK_IF(m_capacity > MAX_CAPACITY);
		NKENTSEU_DEBUGBREAK_IF(m_items == nullptr && m_capacity > 0);
	}

private:
	int* m_items = nullptr;
	size_t m_size = 0;
	size_t m_capacity = 0;
};
```

## Exemple 3 : Points d'arrêt stratégiques pour débogage pas-à-pas

```cpp fragment
#include "NKCore/Assert/NkDebugBreak.h"

void ComplexAlgorithm(InputData* input, OutputData* output) {
	// Point d'arrêt à l'entrée pour inspection initiale
	// (à activer manuellement en commentant/décommentant)
	// NKENTSEU_DEBUGBREAK();

	// Validation des paramètres
	NKENTSEU_DEBUGBREAK_IF(input == nullptr);
	NKENTSEU_DEBUGBREAK_IF(output == nullptr);

	// Phase 1 : Pré-traitement
	{
		// Point d'arrêt optionnel après pré-traitement
		// NKENTSEU_DEBUGBREAK_IF(input->flags & DEBUG_BREAK_AFTER_PREPROCESS);

		Preprocess(input);
	}

	// Phase 2 : Calcul principal
	{
		// Break si les données intermédiaires sont incohérentes
		NKENTSEU_DEBUGBREAK_IF(!ValidateIntermediateState());

		auto result = ComputeCore(input);

		// Break si le résultat est hors limites attendues
		NKENTSEU_DEBUGBREAK_IF(result.value < MIN_EXPECTED);
		NKENTSEU_DEBUGBREAK_IF(result.value > MAX_EXPECTED);

		*output = result;
	}

	// Phase 3 : Post-traitement
	{
		NKENTSEU_DEBUGBREAK_IF(!ValidateOutputConsistency(output));
		Postprocess(output);
	}

	// Point d'arrêt final pour inspection du résultat
	// NKENTSEU_DEBUGBREAK_IF(input->flags & DEBUG_BREAK_AT_END);
}
```

## Exemple 4 : Intégration avec système d'assertions du framework

```cpp fragment
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkBuiltin.h"  // Pour NKENTSEU_BUILTIN_*

// Macro d'assertion complète avec contexte et break debugger
#define NK_CORE_ASSERT(condition, msg) \
do { \
	if (!(condition)) { \
		/\* Log l'erreur avec contexte automatique *\/ \
		NKENTSEU_LOG_ERROR_CONTEXT( \
			"Assertion failed: " msg, \
			NKENTSEU_BUILTIN_FILE, \
			NKENTSEU_BUILTIN_LINE, \
			NKENTSEU_BUILTIN_FUNCTION \
		); \
		/\* Point d'arrêt pour inspection immédiate *\/ \
		NKENTSEU_DEBUGBREAK(); \
		/\* Optionnel : abort pour éviter la continuation en état invalide *\/ \
		/\* abort(); *\/ \
	} \
} while (0)

// Version "soft" qui ne break pas mais logge uniquement
#define NK_CORE_VERIFY(condition, msg) \
do { \
	if (!(condition)) { \
		NKENTSEU_LOG_WARNING_CONTEXT( \
			"Verification failed: " msg, \
			NKENTSEU_BUILTIN_FILE, \
			NKENTSEU_BUILTIN_LINE, \
			NKENTSEU_BUILTIN_FUNCTION \
		); \
		/\* Pas de break : continue l'exécution *\/ \
	} \
} while (0)

// Usage dans du code critique
nk_bool InitializeSubsystem(Config* config) {
	NK_CORE_ASSERT(config != nullptr, "Config cannot be null");
	NK_CORE_ASSERT(config->IsValid(), "Config validation failed");

	// Vérification non-fatale : log mais continue
	NK_CORE_VERIFY(config->GetVersion() >= MIN_VERSION,
		"Config version may be outdated");

	// ... initialisation ...
	return true;
}
```

## Exemple 5 : Débogage de code multithread avec breaks conditionnels

```cpp fragment
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkAtomic.h"  // Pour compteurs thread-safe

class ThreadSafeCounter {
public:
	void Increment() {
		auto prev = m_counter.FetchAdd(1);

		// Break si overflow détecté (debug only)
		NKENTSEU_DEBUGBREAK_IF(prev == NKENTSEU_MAX_INT64);

		// Break si le compteur atteint une valeur de débogage spécifique
		#if defined(DEBUG_BREAK_AT_COUNT)
			NKENTSEU_DEBUGBREAK_IF(m_counter.Load() == DEBUG_BREAK_AT_COUNT);
		#endif
	}

	void Decrement() {
		auto prev = m_counter.FetchSub(1);

		// Break si underflow (négatif pour compteur non-signé)
		NKENTSEU_DEBUGBREAK_IF(prev == 0);
	}

	int64_t Get() const {
		auto value = m_counter.Load();

		// Break si valeur incohérente (ex: négative pour compteur)
		NKENTSEU_DEBUGBREAK_IF(value < 0);

		return value;
	}

	void Reset() {
		// Break si reset inattendu en production (debug only)
		NKENTSEU_DEBUGBREAK_IF(m_counter.Load() != 0);

		m_counter.Store(0);
	}

private:
	nkentseu::NkAtomicInt64 m_counter{0};
};

// Usage dans un contexte multithread
void WorkerThread(ThreadSafeCounter* counter, int iterations) {
	for (int i = 0; i < iterations; ++i) {
		counter->Increment();

		// Break si progression anormale (ex: trop rapide)
		// NKENTSEU_DEBUGBREAK_IF(i % 1000 == 0 && GetTimestamp() < expectedTime);

		ProcessItem(i);
	}
}
```
