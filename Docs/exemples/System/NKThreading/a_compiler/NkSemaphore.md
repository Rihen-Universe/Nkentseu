<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkSemaphore.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkSemaphore.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../semaphore.cpp`** (sortie vérifiée par `../semaphore.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `std::vector`, `std::queue`, `std::thread`, `std::forward`, `std::move`, `try/catch` : la bibliothèque standard et
  les exceptions n'entrent pas dans le code Nkentseu ; `NkVector` lu par un indice de tête, `NkThread`, un type
  appelable en paramètre de modèle à la place ;
- `Release()`, `TryAcquire()` et `TryAcquireFor()` sont `[[nodiscard]]` : les fragments qui appellent
  `sem.Release();` sans lire le résultat provoquent un avertissement du compilateur ; l'exemple écrit `(void)` quand
  le retour est volontairement ignoré, et lit le retour quand il compte (exemples 6 et 9) ;
- exemple 8 : `NkSemaphore::TryAcquire(tokens)` n'existe pas (`TryAcquire()` ne prend pas de nombre) ; l'exemple
  prend les jetons un par un et rend ce qu'il a pris en cas d'échec (tout ou rien). `NkSemaphore(capacité)` seul
  laisse le maximum à `0xFFFFFFFF` : l'exemple écrit `NkSemaphore(capacité, capacité)` ;
- exemple 4 : `std::vector<std::thread>`, `t.start()` et `Release(workers.size())` (conversion `size_t` vers
  `nk_uint32`) : remplacés par un tableau de `NkThread` et `Release(5)` ;
- exemple 10 : `pool.Enqueue(std::move(wrapped))` : `NkThreadPool::Enqueue` prend un `NkFunction<void()>` copiable,
  un type appelable copié convient ; le `try/catch` n'a pas de contrepartie (pas d'exceptions) ;
- exemple 9 : `NK_ASSERT(false && ...)` écarté (assertion qui arrête le programme) ; `LeakUsage` est réellement
  exécutée (une unité perdue, mesuré) ; `UnbalancedUsage` : `Release()` sans `Acquire()` n'est refusée que sous un
  maximum (sinon le compte grimpe sans erreur) ;
- `LogWarning`, `LogError`, `LogInfo`, `DatabaseConnection`, `Request`, `ProcessRequest`, `QueueForLater`, `DoWork`,
  `PerformExpensiveWork` : noms non définis, remplacés par de petits corps réels. NKThreading n'a pas de fonction
  de sommeil : l'exemple se sert de `TryAcquireFor` sur un sémaphore jamais libéré comme pause.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Pool de ressources limitées (pattern classique)
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>
#include <NKThreading/NkMutex.h>
using namespace nkentseu::threading;

// Sémaphore pour gérer un pool de 5 connexions database
NkSemaphore dbPoolSemaphore(5);  // 5 ressources disponibles au départ
NkMutex dbPoolMutex;
std::vector<DatabaseConnection*> dbPool;

DatabaseConnection* AcquireConnection()
{
	// Attendre qu'une connexion soit disponible (bloquant)
	dbPoolSemaphore.Acquire();

	// Accéder au pool protégé par mutex
	NkScopedLock lock(dbPoolMutex);
	DatabaseConnection* conn = dbPool.back();
	dbPool.pop_back();
	return conn;
}

void ReleaseConnection(DatabaseConnection* conn)
{
	{
		NkScopedLock lock(dbPoolMutex);
		dbPool.push_back(conn);
	}
	// Libérer une unité du sémaphore après avoir rendu la connexion
	dbPoolSemaphore.Release();
}

// ---------------------------------------------------------------------
// Exemple 2 : Contrôle de concurrence (max N threads dans une section)
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

// Limiter à 4 threads simultanés dans une section critique coûteuse
NkSemaphore concurrencyLimit(4);

void ExpensiveOperation(int threadId)
{
	// Attendre une "place" dans la section critique
	if (!concurrencyLimit.TryAcquireFor(5000)) {  // Timeout 5s
		LogWarning("Thread {} timeout waiting for slot", threadId);
		return;
	}

	// Section critique : max 4 threads simultanés ici
	PerformExpensiveWork();

	// Libérer la place pour un autre thread
	concurrencyLimit.Release();
}

// ---------------------------------------------------------------------
// Exemple 3 : Synchronisation producteur-consommateur avec capacité
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>
#include <NKThreading/NkMutex.h>
#include <queue>

template<typename T>
class BoundedQueue {
public:
	explicit BoundedQueue(size_t capacity)
		: mSemaphore(capacity), mEmptySemaphore(0)
		, mCapacity(capacity) {}

	bool Enqueue(const T& item, nk_uint32 timeoutMs = 0)
	{
		// Attendre qu'il y ait de la place dans le buffer borné
		if (timeoutMs > 0) {
			if (!mSemaphore.TryAcquireFor(timeoutMs)) {
				return false;  // Timeout : buffer plein
			}
		} else {
			mSemaphore.Acquire();  // Bloquant indéfiniment
		}

		{
			NkScopedLock lock(mMutex);
			mQueue.push(item);
		}
		mEmptySemaphore.Release();  // Notifier qu'un item est disponible
		return true;
	}

	bool Dequeue(T& outItem, nk_uint32 timeoutMs = 0)
	{
		// Attendre qu'un item soit disponible
		if (timeoutMs > 0) {
			if (!mEmptySemaphore.TryAcquireFor(timeoutMs)) {
				return false;  // Timeout : buffer vide
			}
		} else {
			mEmptySemaphore.Acquire();
		}

		{
			NkScopedLock lock(mMutex);
			outItem = std::move(mQueue.front());
			mQueue.pop();
		}
		mSemaphore.Release();  // Libérer une place dans le buffer
		return true;
	}

private:
	NkSemaphore mSemaphore;       // Places disponibles dans le buffer
	NkSemaphore mEmptySemaphore;  // Items disponibles dans le buffer
	NkMutex mMutex;
	std::queue<T> mQueue;
	size_t mCapacity;
};

// ---------------------------------------------------------------------
// Exemple 4 : Barrière de synchronisation implicite (initialCount = 0)
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

// Sémaphore utilisé comme barrière : threads attendent un signal
NkSemaphore startSignal(0);  // Initialement indisponible

void WorkerThread(int id)
{
	// Attendre le signal de démarrage
	startSignal.Acquire();  // Bloque jusqu'à Release() depuis le main

	// Tous les threads démarrent simultanément après le signal
	DoWork(id);
}

void StartAllWorkers(std::vector<std::thread>& workers)
{
	// Lancer tous les threads (ils se bloquent sur Acquire())
	for (auto& t : workers) {
		t.start();
	}

	// Libérer le signal : tous les threads repartent simultanément
	startSignal.Release(workers.size());
}

// ---------------------------------------------------------------------
// Exemple 5 : TryAcquire pour fallback non-bloquant
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

NkSemaphore rateLimit(10);  // Max 10 requêtes simultanées

bool TryProcessRequest(Request& req)
{
	// Tenter d'acquérir sans bloquer
	if (!rateLimit.TryAcquire()) {
		// Resource busy : mettre en file d'attente ou rejeter
		QueueForLater(req);
		return false;
	}

	// Traitement avec garantie de limite de concurrence
	ProcessRequest(req);
	rateLimit.Release();
	return true;
}

// ---------------------------------------------------------------------
// Exemple 6 : Gestion d'erreur sur Release (overflow protection)
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

NkSemaphore limitedSem(0, 10);  // Max 10 unités

void SafeRelease(NkSemaphore& sem, nk_uint32 count)
{
	if (!sem.Release(count)) {
		// Échec : overflow détecté (mCount + count > mMaxCount)
		LogError("Semaphore overflow: cannot release {} units", count);
		// Stratégie de récupération : libérer partiellement ou ignorer
	}
}

// ---------------------------------------------------------------------
// Exemple 7 : Requêtes d'état pour monitoring/debugging
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

void MonitorSemaphore(const NkSemaphore& sem, const char* name)
{
	nk_uint32 available = sem.GetCount();
	nk_uint32 maxCap = sem.GetMaxCount();
	nk_uint32 inUse = maxCap - available;

	LogInfo("{}: {}/{} units in use", name, inUse, maxCap);

	// Note : ces valeurs sont instantanées et peuvent changer
	// immédiatement après la lecture à cause de la concurrence
}

// ---------------------------------------------------------------------
// Exemple 8 : Pattern "token bucket" pour rate limiting
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>

class TokenBucket {
public:
	TokenBucket(nk_uint32 capacity, nk_uint32 refillRate)
		: mSemaphore(capacity), mCapacity(capacity)
		, mRefillRate(refillRate) {}

	bool TryConsume(nk_uint32 tokens = 1)
	{
		return mSemaphore.TryAcquire(tokens);
	}

	void Refill()
	{
		// Ajouter des tokens jusqu'à la capacité max
		nk_uint32 current = mSemaphore.GetCount();
		nk_uint32 toAdd = mCapacity - current;
		if (toAdd > 0) {
			mSemaphore.Release(toAdd);
		}
	}

private:
	NkSemaphore mSemaphore;
	nk_uint32 mCapacity;
	nk_uint32 mRefillRate;  // Tokens par seconde (à gérer via timer externe)
};

// ---------------------------------------------------------------------
// Exemple 9 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Toujours libérer dans le même thread (ou via RAII wrapper)
class ScopedSemaphoreAcquire {
	NkSemaphore& mSem;
	nk_bool mAcquired;
public:
	explicit ScopedSemaphoreAcquire(NkSemaphore& sem)
		: mSem(sem), mAcquired(sem.TryAcquire()) {}
	~ScopedSemaphoreAcquire() { if (mAcquired) mSem.Release(); }
	[[nodiscard]] nk_bool Acquired() const { return mAcquired; }
};

// Usage :
void SafeUsage(NkSemaphore& sem)
{
	ScopedSemaphoreAcquire guard(sem);
	if (!guard.Acquired()) {
		return;  // Échec : pas de Release() à faire
	}
	DoWork();  // Release() automatique à la sortie
}

// ❌ MAUVAIS : Oublier de libérer après acquisition
void LeakUsage(NkSemaphore& sem)
{
	sem.Acquire();
	if (errorCondition) {
		return;  // ❌ Fuite : sem jamais libéré !
	}
	sem.Release();  // Peut ne jamais être atteint
}

// ✅ BON : Vérifier le retour de Release() en production
void CheckedRelease(NkSemaphore& sem, nk_uint32 count)
{
	if (!sem.Release(count)) {
		// Gérer l'erreur : logging, fallback, ou assertion en debug
		NK_ASSERT(false && "Semaphore overflow in Release()");
	}
}

// ❌ MAUVAIS : Appeler Release() sans avoir acquis (déséquilibre)
void UnbalancedUsage(NkSemaphore& sem)
{
	// ... code sans Acquire() ...
	sem.Release();  // ❌ Peut faire dépasser mMaxCount ou corrompre l'état
}

// ---------------------------------------------------------------------
// Exemple 10 : Intégration avec système de tâches asynchrones
// ---------------------------------------------------------------------
#include <NKThreading/NkSemaphore.h>
#include <NKThreading/NkThreadPool.h>

class TaskLimiter {
public:
	explicit TaskLimiter(nk_uint32 maxConcurrent)
		: mSemaphore(maxConcurrent) {}

	template<typename Func>
	void SubmitLimited(NkThreadPool& pool, Func&& task)
	{
		// Wrapper qui acquiert/libère automatiquement
		auto wrapped = [this, f = std::forward<Func>(task)]() mutable {
			// Acquire est déjà fait avant soumission au pool
			try {
				f();
			} catch (...) {
				// Gérer les exceptions sans fuir le Release()
			}
			mSemaphore.Release();  // Toujours libérer à la fin
		};

		// Acquérir avant de soumettre : bloque si limite atteinte
		mSemaphore.Acquire();
		pool.Enqueue(std::move(wrapped));
	}

private:
	NkSemaphore mSemaphore;
};

// Usage :
// TaskLimiter limiter(8);  // Max 8 tâches simultanées
// limiter.SubmitLimited(pool, []() { ExpensiveTask(); });
```
