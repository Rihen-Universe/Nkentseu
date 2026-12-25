<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkSpinLock.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkSpinLock.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../verrou_actif.cpp`** (sortie vérifiée par `../verrou_actif.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkSpinLock` est AUSSI le nom d'une autre classe, dans `NKCore/NkAtomic.h` (`nkentseu::NkSpinLock`) : avec
  `using namespace nkentseu;` et `using namespace nkentseu::memory;` ensemble le nom est ambigu (le compilateur
  le dit). Le fragment n'écrit que `using namespace nkentseu::memory;` : c'est la bonne forme, mais elle
  casse dès qu'un fichier utilise aussi `using namespace nkentseu;` (cas général de l'exemple compilé, qui importe
  donc seulement les noms dont il a besoin). Double nom signalé au rapport, non corrigé ;
- `std::move`, `std::atomic`, `std::memory_order_*`, `std::vector`, `std::thread`, `<gtest/gtest.h>`, les
  exceptions : la bibliothèque standard n'entre pas dans le code Nkentseu ; `traits::NkMove`, `NkAtomic`, `NkVector`,
  `NkThread` à la place ; les tests (exemple 12) deviennent des vérifications affichées ;
- exemple 3 : `ContinueProcessing` était appelée avant sa déclaration (erreur de compilation) ;
- exemple 5 : la « pile lock-free » prend un verrou : elle n'est pas sans verrou ; l'exemple la nomme pile
  protégée, la tête est un pointeur simple sous le verrou ;
- exemple 6 : `NkScopedLock` sans qualification est ambigu (voir NkScopedLock) : `threading::NkScopedLock` ;
- exemple 7 : le backoff « adaptatif » (phase de 32 tours puis `ThreadYield`) est décrit en commentaire, pas
  montré ; exemple 8 : la macro s'appelle `NKENTSEU_CACHE_LINE_SIZE` (et non `NK_CACHE_LINE_SIZE`) ; l'exemple
  vérifie que `alignof(NkSpinLock)` vaut la ligne de cache (64 octets ici) ; « jusqu'à 10x plus rapide » n'est pas
  mesuré ;
- exemple 10 : `NKCore/NkTimer.h`, `nkentseu::core::NkTimer`, `ElapsedNanoseconds()` et `NK_LOG_WARNING`
  n'existent pas (le chronomètre est `NkChrono`, dans NKTime, un autre module) ; l'exemple détecte la contention par
  un `TryLock` raté avant le `Lock` bloquant ;
- exemple 11 est du CMake (écarté) ; `RiskyOperation`, `Compute`, `someCondition`, `QueueForLaterProcessing`,
  `ProcessData`, `PerformExtendedOperation`, `UpdateSharedState` : noms non définis, remplacés par de petits
  corps réels ; `volatile bool dataReady` n'est pas un drapeau inter-fils sûr : l'exemple l'écrit simple.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Protection d'un compteur partagé (cas d'usage typique)
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>
using namespace nkentseu::memory;

NkSpinLock counterLock;
uint64_t sharedCounter = 0;

void IncrementCounter()
{
	NkScopedSpinLock guard(counterLock);  // Acquisition RAII
	++sharedCounter;                       // Section critique ultra-courte
	// Déverrouillage automatique à la sortie de portée
}

uint64_t GetCounter()
{
	NkScopedSpinLock guard(counterLock);
	return sharedCounter;  // Lecture protégée
}

// ---------------------------------------------------------------------
// Exemple 2 : TryLock avec fallback non-bloquant
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>

NkSpinLock fastLock;
volatile bool dataReady = false;

bool TryProcessFast()
{
	// Tentative non-bloquante : retour immédiat si lock occupé
	if (!fastLock.TryLock()) {
		// Fallback : traitement différé ou autre stratégie
		QueueForLaterProcessing();
		return false;
	}

	// Section critique protégée (lock acquis)
	if (dataReady) {
		ProcessData();
	}
	fastLock.Unlock();  // Libération explicite
	return true;
}

// ---------------------------------------------------------------------
// Exemple 3 : Transfert de propriété de guard (move semantics)
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>

void ExtendedCriticalSection(NkSpinLock& lock)
{
	NkScopedSpinLock guard(lock);  // Acquisition initiale

	if (NeedsExtendedProcessing()) {
		// Transfert du guard à une fonction externe
		ContinueProcessing(std::move(guard));  // 'guard' devient invalide
		return;
	}

	// Traitement standard...
}

void ContinueProcessing(NkScopedSpinLock&& guard)
{
	// 'guard' détient maintenant le lock transféré
	PerformExtendedOperation();
	// Destruction automatique : Unlock() appelé à la sortie
}

// ---------------------------------------------------------------------
// Exemple 4 : Unlock manuel pour étendre la portée dynamiquement
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>

void ConditionalCriticalSection(NkSpinLock& lock, bool condition)
{
	NkScopedSpinLock guard(lock);

	// Section critique conditionnelle courte
	UpdateSharedState();

	if (condition) {
		// Libération anticipée si la suite n'a pas besoin du lock
		guard.Unlock();  // Déverrouillage manuel
		DoUnprotectedWork();  // Hors section critique
	}
	// Si !condition : déverrouillage automatique par destructeur
}

// ---------------------------------------------------------------------
// Exemple 5 : Pattern lock-free avec spin-lock comme building block
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>

template<typename T>
class LockFreeStack {
public:
	void Push(T* node)
	{
		// Spin-lock pour protéger la tête de liste pendant l'update
		mLock.Lock();
		node->next = mHead.load(std::memory_order_relaxed);
		mHead.store(node, std::memory_order_release);
		mLock.Unlock();
	}

	T* Pop()
	{
		mLock.Lock();
		T* oldHead = mHead.load(std::memory_order_relaxed);
		if (oldHead) {
			mHead.store(oldHead->next, std::memory_order_release);
		}
		mLock.Unlock();
		return oldHead;
	}

private:
	std::atomic<T*> mHead{nullptr};
	NkSpinLock mLock;  // Protège uniquement les updates de mHead
};

// ---------------------------------------------------------------------
// Exemple 6 : Comparaison performance : SpinLock vs Mutex
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>
#include <NKThreading/NkMutex.h>

// ✅ CAS IDÉAL POUR SPINLOCK : section <100 cycles, faible contention
void FastCounter_Increment(NkSpinLock& lock, uint64_t& counter)
{
	NkScopedSpinLock guard(lock);  // Overhead minimal
	++counter;                      // Opération ultra-rapide
}  // ~10-20 cycles totaux

// ❌ CAS INAPPROPRIÉ : section longue, contention élevée
void SlowOperation_Increment(NkSpinLock& lock, std::vector<int>& buffer)
{
	NkScopedSpinLock guard(lock);
	// ❌ Spin pendant 1000+ cycles = waste CPU massif !
	ExpensiveComputation(buffer);
}

// ✅ SOLUTION : utiliser NkMutex pour sections longues
void SlowOperation_Increment_Fixed(NkMutex& mutex, std::vector<int>& buffer)
{
	NkScopedLock guard(mutex);  // Bloque efficacement sans waste CPU
	ExpensiveComputation(buffer);
}  // Thread suspendu, pas de consommation CPU pendant l'attente

// ---------------------------------------------------------------------
// Exemple 7 : Backoff adaptatif en action (comportement interne)
// ---------------------------------------------------------------------
// NkSpinLock implémente un backoff adaptatif dans LockSlow() :
//
// Phase 1 (spins 0-31) :
//   - PauseInstruction() à chaque itération
//   - Réduit la contention mémoire et power consumption
//   - Idéal pour contention courte/transitoire
//
// Phase 2 (spins >= 32) :
//   - ThreadYield() appelé pour céder le CPU au scheduler
//   - Réduit la consommation CPU mais augmente la latence
//   - Évite de "brûler" le CPU en contention prolongée
//
// Ce comportement est transparent pour l'utilisateur :
NkSpinLock lock;
// L'appelant fait simplement :
lock.Lock();  // Gère automatiquement fast-path + slow-path + backoff

// ---------------------------------------------------------------------
// Exemple 8 : Alignement cache-line pour éviter false sharing
// ---------------------------------------------------------------------
// NkSpinLock utilise alignas(NK_CACHE_LINE_SIZE) sur mLocked :
//
// Problème du false sharing :
//   - Deux variables fréquemment écrites sur la même ligne de cache
//   - Chaque écriture invalide le cache de l'autre core → performance dégradée
//
// Solution :
//   - alignas(64) sur x86/x64, alignas(128) sur ARM selon NK_CACHE_LINE_SIZE
//   - Garantit que mLocked occupe sa propre ligne de cache
//   - Évite les invalidations inutiles entre cores
//
// Impact performance :
//   - Jusqu'à 10x plus rapide en environnement multi-core avec contention
//   - Transparent pour l'utilisateur : géré automatiquement par la classe

// ---------------------------------------------------------------------
// Exemple 9 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Utiliser NkSpinLock uniquement pour sections ultra-courtes
void GoodSpinUsage(NkSpinLock& lock, int& counter)
{
	NkScopedSpinLock guard(lock);
	++counter;  // ✅ 1-2 instructions : idéal pour spin-lock
}

// ❌ MAUVAIS : Utiliser spin-lock pour section longue (waste CPU)
void BadSpinUsage(NkSpinLock& lock, std::vector<int>& buffer)
{
	NkScopedSpinLock guard(lock);
	for (int i = 0; i < 1000000; ++i) {  // ❌ 1M itérations = waste CPU !
		buffer[i] = Compute(buffer[i]);
	}
}

// ✅ BON : Vérifier TryLock() avant fallback pour éviter le blocage
bool SafeTryOperation(NkSpinLock& lock)
{
	if (!lock.TryLock()) {
		return false;  // Échec immédiat : pas de blocage
	}
	DoQuickWork();
	lock.Unlock();
	return true;
}

// ❌ MAUVAIS : Appeler Unlock() sans avoir acquis le lock (UB)
void RiskyUnlock(NkSpinLock& lock)
{
	if (someCondition) {
		return;  // ❌ Retour sans Lock() → Unlock() suivant = UB !
	}
	lock.Lock();
	DoWork();
	lock.Unlock();
}

// ✅ BON : Toujours utiliser RAII pour garantir Unlock() même sur exception
void SafeExceptionHandling(NkSpinLock& lock)
{
	NkScopedSpinLock guard(lock);  // Acquisition
	RiskyOperation();               // Peut lancer une exception
	// ✅ Unlock() appelé automatiquement même si exception lancée
}

// ---------------------------------------------------------------------
// Exemple 10 : Intégration avec système de profiling/performance
// ---------------------------------------------------------------------
#include <NKThreading/NkSpinLock.h>
#include <NKCore/NkTimer.h>

class ProfiledSpinLock {
public:
	void Lock()
	{
		nkentseu::core::NkTimer timer;
		mSpinLock.Lock();
		nk_uint64 elapsed = timer.ElapsedNanoseconds();

		// Logging des acquisitions lentes (>1000ns = contention détectée)
		if (elapsed > 1000) {
			NK_LOG_WARNING("SpinLock contention: {}ns wait time", elapsed);
		}
	}

	void Unlock() { mSpinLock.Unlock(); }
	bool TryLock() { return mSpinLock.TryLock(); }

private:
	NkSpinLock mSpinLock;
};

// ---------------------------------------------------------------------
// Exemple 11 : Configuration CMake pour optimisation architecture
// ---------------------------------------------------------------------
# CMakeLists.txt - Optimisations pour NkSpinLock

# Activer les optimisations spécifiques à l'architecture pour PAUSE/YIELD
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
	target_compile_options(your_target PRIVATE -march=native)
	# Ou plus précis : -march=haswell pour AVX2 + PAUSE optimisé
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64")
	target_compile_options(your_target PRIVATE -march=armv8-a+crc)
	# Active les instructions YIELD sur ARM64
endif()

# Définir NK_CACHE_LINE_SIZE si non détecté automatiquement
if(NOT DEFINED NK_CACHE_LINE_SIZE)
	if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
		target_compile_definitions(your_target PRIVATE NK_CACHE_LINE_SIZE=64)
	elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
		target_compile_definitions(your_target PRIVATE NK_CACHE_LINE_SIZE=128)
	endif()
endif()

// ---------------------------------------------------------------------
// Exemple 12 : Testing de performance et validation fonctionnelle
// ---------------------------------------------------------------------
#include <gtest/gtest.h>
#include <NKThreading/NkSpinLock.h>
#include <thread>
#include <vector>

TEST(NkSpinLockTest, BasicLockUnlock)
{
	nkentseu::memory::NkSpinLock lock;

	EXPECT_FALSE(lock.IsLocked());

	lock.Lock();
	EXPECT_TRUE(lock.IsLocked());

	lock.Unlock();
	EXPECT_FALSE(lock.IsLocked());
}

TEST(NkSpinLockTest, TryLockSuccess)
{
	nkentseu::memory::NkSpinLock lock;

	EXPECT_TRUE(lock.TryLock());   // Doit réussir : lock libre
	EXPECT_FALSE(lock.TryLock());  // Doit échouer : déjà verrouillé

	lock.Unlock();
	EXPECT_TRUE(lock.TryLock());   // Doit réussir après Unlock()
}

TEST(NkSpinLockTest, MultiThreadedContention)
{
	nkentseu::memory::NkSpinLock lock;
	std::atomic<uint64_t> counter{0};
	constexpr int kIterations = 10000;
	constexpr int kThreads = 8;

	std::vector<std::thread> workers;
	for (int i = 0; i < kThreads; ++i) {
		workers.emplace_back([&]() {
			for (int j = 0; j < kIterations; ++j) {
				NkScopedSpinLock guard(lock);
				++counter;  // Section critique protégée
			}
		});
	}

	for (auto& t : workers) {
		t.join();
	}

	// Vérification : toutes les incréments ont été comptés
	EXPECT_EQ(counter.load(), static_cast<uint64_t>(kThreads * kIterations));
}

TEST(NkScopedSpinLockTest, MoveSemantics)
{
	nkentseu::memory::NkSpinLock lock;
	bool unlocked = false;

	{
		nkentseu::memory::NkScopedSpinLock guard1(lock);
		EXPECT_TRUE(lock.IsLocked());

		// Transfert de propriété
		nkentseu::memory::NkScopedSpinLock guard2(std::move(guard1));
		EXPECT_FALSE(guard1.GetLock());  // guard1 invalide après move
		EXPECT_TRUE(lock.IsLocked());     // lock toujours détenu
	}
	// guard2 destructeur : Unlock() appelé
	EXPECT_FALSE(lock.IsLocked());
}
```
