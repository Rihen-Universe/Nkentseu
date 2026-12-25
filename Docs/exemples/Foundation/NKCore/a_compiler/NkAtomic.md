<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkAtomic.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkAtomic.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit des primitives atomiques thread-safe pour le développement
concurrent avec NKCore.

## Exemple 1 : Compteur atomique thread-safe

**Compilés le 25/12/2026 : `../atomiques_complet.cpp`** (sortie vérifiée par `../atomiques_complet.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`memcpy`/`<cstring>`, `PlatformAllocate`, `GetAllocationSize` et le journal `NK_FOUNDATION_LOG_DEBUG` (sortie instable) des fragments sont remplacés ; l'écriture `NkAtomicUInt64::operator++(m_hitCount)` du fragment 6 ne compile pas : écris `m_hitCount++`.
`NkAtomicIncrement` rend la valeur d'AVANT l'incrément, comme `FetchAdd(1)` (alors que `++x` rend la valeur d'après).
`NkSpinLock` existe aussi dans `nkentseu::threading` (NKThreading) : importer les deux espaces de noms à la fois le rend ambigu (voir la proposition du défaut 3 dans l'état de l'agent).

```cpp fragment
#include "NKCore/NkAtomic.h"

// Compteur global partagé entre threads
static nkentseu::NkAtomicUInt32 g_frameCounter{0};

void RenderThread() {
	// Incrémentation atomique sans verrou
	nk_uint32 frame = nkentseu::NkAtomicIncrement(g_frameCounter);

	// Lecture avec ordre relaxé (plus rapide, cohérence éventuellement retardée)
	nk_uint32 current = g_frameCounter.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Relaxed);

	// Utilisation de l'opérateur d'incrémentation
	g_frameCounter++;  // Équivalent à FetchAdd(1) + 1

	// Lecture implicite via conversion operator
	nk_uint32 value = g_frameCounter;  // Appel Load() automatiquement
}
```

## Exemple 2 : Pattern producteur-consommateur avec Acquire/Release

```cpp fragment
#include "NKCore/NkAtomic.h"

struct SharedData {
	nkentseu::NkAtomic<bool> ready{false};
	int payload = 0;  // Non-atomique, protégé par la synchronisation
};

void Producer(SharedData& data, int value) {
	// Écriture des données (non-atomique, safe car pas encore visible)
	data.payload = value;

	// Publication avec barrière Release : garantit que payload est visible
	// avant que ready ne soit vu comme true par les consommateurs
	data.ready.Store(true, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
}

void Consumer(SharedData& data) {
	// Attente avec barrière Acquire : garantit de voir les écritures
	// faites avant le Store(Release) dans le producteur
	while (!data.ready.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire)) {
		// Optionnel : yield ou sleep pour réduire la consommation CPU
		#if defined(NKENTSEU_COMPILER_MSVC)
			YieldProcessor();
		#elif defined(__GNUC__) || defined(__clang__)
			__builtin_ia32_pause();
		#endif
	}

	// Lecture safe de payload grâce à la synchronisation Acquire/Release
	int value = data.payload;
	ProcessValue(value);
}
```

## Exemple 3 : Compare-and-Swap pour mise à jour conditionnelle

```cpp fragment
#include "NKCore/NkAtomic.h"

// Mise à jour atomique d'un maximum sans verrou
void UpdateMax(nkentseu::NkAtomicInt32& currentMax, nk_int32 newValue) {
	nk_int32 expected = currentMax.Load();

	// Boucle CAS : réessayer si la valeur a changé entre temps
	while (newValue > expected) {
		// Tenter de remplacer expected par newValue si currentMax == expected
		if (currentMax.CompareExchangeWeak(expected, newValue)) {
			break;  // Succès : maximum mis à jour
		}
		// Échec : expected contient maintenant la nouvelle valeur courante
		// La boucle continue avec la nouvelle valeur pour réessayer
	}
}

// Version avec Strong CAS (garanti pas d'échec spurieux)
bool TrySetFlag(nkentseu::NkAtomicBool& flag, bool expected, bool desired) {
	return flag.CompareExchangeStrong(expected, desired);
	// Retourne true si flag == expected et a été remplacé par desired
	// Retourne false sinon, avec expected mis à jour vers la valeur courante
}
```

## Exemple 4 : Spinlock pour section critique courte

```cpp fragment
#include "NKCore/NkAtomic.h"

// Ressource partagée protégée par spinlock
struct SharedBuffer {
	nkentseu::NkSpinLock lock;
	char data[256];
	nk_size size = 0;
};

void WriteToBuffer(SharedBuffer& buffer, const char* src, nk_size len) {
	// Acquisition avec backoff exponentiel
	buffer.lock.Lock();

	// Section critique : accès exclusif garanti
	if (len <= sizeof(buffer.data)) {
		memcpy(buffer.data, src, len);
		buffer.size = len;
	}

	// Libération explicite
	buffer.lock.Unlock();
}

// Version RAII avec NkScopedSpinLock (recommandée)
void SafeWrite(SharedBuffer& buffer, const char* src, nk_size len) {
	nkentseu::NkScopedSpinLock guard(buffer.lock);  // Lock acquis

	// Section critique : lock libéré automatiquement à la sortie
	if (len <= sizeof(buffer.data)) {
		memcpy(buffer.data, src, len);
		buffer.size = len;
	}
	// Pas de risque d'oublier Unlock(), même avec return ou exception
}

// Version non-bloquante avec TryLock
bool TryWrite(SharedBuffer& buffer, const char* src, nk_size len) {
	if (!buffer.lock.TryLock()) {
		return false;  // Lock déjà pris, traitement différé ou ignoré
	}

	// Section critique
	if (len <= sizeof(buffer.data)) {
		memcpy(buffer.data, src, len);
		buffer.size = len;
	}

	buffer.lock.Unlock();  // Libération manuelle requise avec TryLock
	return true;
}
```

## Exemple 5 : Barrières mémoire pour synchronisation manuelle

```cpp fragment
#include "NKCore/NkAtomic.h"

// Structure pour communication inter-threads sans verrou
struct LockFreeQueue {
	nkentseu::NkAtomic<nk_size> writeIndex{0};
	nkentseu::NkAtomic<nk_size> readIndex{0};
	int buffer[1024];  // Tableau circulaire
};

void Producer(LockFreeQueue& queue, int value) {
	nk_size index = queue.writeIndex.Load();

	// Écriture des données (non-atomique)
	queue.buffer[index % 1024] = value;

	// Barrière pour garantir que l'écriture dans buffer est visible
	// avant la mise à jour de writeIndex
	nkentseu::NkAtomicReleaseFence();

	// Publication de la nouvelle position d'écriture
	queue.writeIndex.Store(index + 1, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
}

void Consumer(LockFreeQueue& queue, int& outValue) {
	nk_size readIdx = queue.readIndex.Load();
	nk_size writeIdx = queue.writeIndex.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire);

	if (readIdx >= writeIdx) {
		return;  // Queue vide
	}

	// Barrière pour garantir de voir les données écrites avant writeIndex
	nkentseu::NkAtomicAcquireFence();

	// Lecture safe des données
	outValue = queue.buffer[readIdx % 1024];
	queue.readIndex.Store(readIdx + 1, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
}
```

## Exemple 6 : Utilisation des typedefs prédéfinis

```cpp fragment
#include "NKCore/NkAtomic.h"

class ThreadSafeStats {
public:
	ThreadSafeStats()
		: m_hitCount(0)
		, m_missCount(0)
		, m_enabled(true)
	{
	}

	void RecordHit() {
		// Utilisation des typedefs pour plus de lisibilité
		nkentseu::NkAtomicUInt64::operator++(m_hitCount);  // Ou simplement : m_hitCount++
	}

	void RecordMiss() {
		m_missCount++;  // Incrémentation atomique via operator++
	}

	void SetEnabled(bool value) {
		// Store atomique sur booléen
		m_enabled.Store(value, nkentseu::NkMemoryOrder::NK_MemoryOrder_Release);
	}

	bool IsEnabled() const {
		// Load atomique avec conversion implicite
		return m_enabled;  // Équivalent à m_enabled.Load()
	}

	StatsSnapshot GetSnapshot() const {
		// Lecture cohérente des deux compteurs avec barrière
		nk_uint64 hits = m_hitCount.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire);
		nk_uint64 misses = m_missCount.Load(nkentseu::NkMemoryOrder::NK_MemoryOrder_Acquire);
		return {hits, misses};
	}

private:
	// Typedefs prédéfinis pour code plus concis
	nkentseu::NkAtomicUInt64 m_hitCount;
	nkentseu::NkAtomicUInt64 m_missCount;
	nkentseu::NkAtomicBool m_enabled;
};
```

## Exemple 7 : Combinaison avec autres modules NKCore

```cpp fragment
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"
#include "NKPlatform/NkFoundationLog.h"

// Allocation thread-safe avec comptage statistique
class TrackingAllocator {
public:
	void* Allocate(nkentseu::nk_size size, nkentseu::nk_size alignment) {
		void* ptr = PlatformAllocate(size, alignment);

		if (ptr != NK_NULL) {
			// Mise à jour atomique des statistiques
			m_totalAllocated += size;
			m_allocationCount++;

			#if !defined(NDEBUG)
				NK_FOUNDATION_LOG_DEBUG(
					"Allocated %zu bytes (total: %zu, count: %u)",
					size,
					m_totalAllocated.Load(),
					m_allocationCount.Load()
				);
			#endif
		}

		return ptr;
	}

	void Deallocate(void* ptr) {
		if (ptr != NK_NULL) {
			nk_size size = GetAllocationSize(ptr);  // Fonction interne
			PlatformDeallocate(ptr);

			m_totalAllocated -= size;
			m_deallocationCount++;
		}
	}

	AllocationStats GetStats() const {
		return {
			.totalAllocated = m_totalAllocated.Load(),
			.allocationCount = m_allocationCount.Load(),
			.deallocationCount = m_deallocationCount.Load(),
			.activeAllocations = m_allocationCount.Load() - m_deallocationCount.Load()
		};
	}

private:
	// Compteurs atomiques pour accès concurrent sans verrou
	nkentseu::NkAtomicSize m_totalAllocated{0};
	nkentseu::NkAtomicUInt32 m_allocationCount{0};
	nkentseu::NkAtomicUInt32 m_deallocationCount{0};

	nk_size GetAllocationSize(void* ptr);  // Implémentation interne
	void* PlatformAllocate(nk_size, nk_size);
	void PlatformDeallocate(void*);
};
```
