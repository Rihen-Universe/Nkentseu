<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NKThreading.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NKThreading.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../module_threading.cpp`** (sortie vérifiée par `../module_threading.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- Tout le code de la bibliothèque standard (`std::vector`, `std::function`, `std::unordered_map`, `std::atomic`, `std::max`, `std::this_thread`, chrono, gtest) est remplacé par `NkVector`, `NkAtomic`, des fonctions de l'exemple ; `NKCore/NkLogger.h`, `NK_LOG_*` et `Optional`/`nullopt` n'existent pas : `NkPrintln("{}")` et un booléen avec paramètre de sortie.
- Les fonctions des fils s'écrivent avec un paramètre `(void *)` (`NkThread([&](void *) { ... })`) ; `NkBarrier` n'est ni copiable ni déplaçable, donc `emplace_back` dans un vecteur de barrières est impossible (exemple 2 : une seule barrière réutilisée).
- `NkThread::Yield()` n'existe pas ; `threading::Yield()` existe (exemple 6). `Wait`, `IsReady` et `Wait` du loquet sont `[[nodiscard]]` : `(void)` ou test du résultat.
- Les alias de compatibilité de `nkentseu::` rendent `NkScopedLock`, `NkSpinLock`, `NkThreadLocal`, `NkSharedMutex` ambigus quand `using namespace nkentseu;` et `using namespace nkentseu::threading;` sont écrits ensemble : l'exemple importe seulement `threading` et des using-déclarations (défaut du code signalé, non corrigé).
- Le test de lecteurs simultanés (sommeil de 10 ms) est refait sans mesure de temps, par un rendez-vous sur un loquet ; les 8 lecteurs tiennent bien le verrou ensemble. Le test d'événement ManualReset attend la mise en attente des 4 fils par un loquet au lieu d'un sommeil.
- Exemple 8 (CMake, cibles `NKThreading::NKThreadingStatic`, `find_package`) et exemple 7 (guides de migration) non compilables ; exemple 12 (aide-mémoire en arbre) et 13 (guide de choix) sont du texte, conservés tels quels ; « pool avec work-stealing » est inexact (file unique).

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Include unique + usage basique complet
// ---------------------------------------------------------------------
// Fichier : main.cpp
#include <NKThreading/NKThreading.h>  // ✅ Un seul include pour tout le module
using namespace nkentseu::threading;   // ✅ Namespace moderne recommandé

int main()
{
	// 1. Mutex + RAII guard
	NkMutex mutex;
	int counter = 0;
	auto increment = [&mutex, &counter]() {
		NkScopedLock guard(mutex);
		++counter;
	};

	// 2. Thread pool pour parallélisation
	NkThreadPool pool(4);
	pool.ParallelFor(1000, [](size_t i) {
		ProcessData(i);
	}, 100);
	pool.Join();

	// 3. Latch pour synchronisation de completion
	NkLatch initLatch(3);
	// ... threads appellent initLatch.CountDown() ...
	initLatch.Wait();  // Attendre que les 3 initialisations soient terminées

	// 4. Reader-writer lock pour cache
	NkReaderWriterLock cacheLock;
	auto readCache = [&cacheLock]() {
		NkReadLock lock(cacheLock);  // Multiple readers OK
		return LookupCache();
	};
	auto writeCache = [&cacheLock](const Value& v) {
		NkWriteLock lock(cacheLock);  // Exclusive access
		UpdateCache(v);
	};

	// 5. Event pour signal de shutdown
	NkEvent shutdownEvent(true);  // ManualReset
	// ... threads vérifient shutdownEvent.IsSignaled() ...
	shutdownEvent.Set();  // Signaler l'arrêt à tous

	return 0;
}

// ---------------------------------------------------------------------
// Exemple 2 : Pattern producteur-consommateur avec Barrier
// ---------------------------------------------------------------------
#include <NKThreading/NKThreading.h>
#include <queue>

using namespace nkentseu::threading;

class BarrieredPipeline {
public:
	explicit BarrieredPipeline(nk_uint32 numStages, nk_uint32 workersPerStage)
		: mNumStages(numStages)
	{
		// Une barrière par transition entre stages
		for (nk_uint32 i = 0; i < numStages - 1; ++i) {
			mBarriers.emplace_back(workersPerStage);
		}
	}

	void RunStage(nk_uint32 stageId, std::function<void(Data&)> processor)
	{
		Data data;
		InitializeData(data);

		for (nk_uint32 iteration = 0; iteration < mNumIterations; ++iteration) {
			processor(data);  // Traitement du stage courant

			// Synchroniser avant de passer au stage suivant
			if (stageId < mNumStages - 1) {
				mBarriers[stageId].Wait();
			}
		}
	}

private:
	nk_uint32 mNumStages;
	nk_uint32 mNumIterations = 100;
	std::vector<NkBarrier> mBarriers;
};

// ---------------------------------------------------------------------
// Exemple 3 : Synchronisation d'initialisation avec Latch
// ---------------------------------------------------------------------
#include <NKThreading/NKThreading.h>

void ParallelServiceStartup()
{
	constexpr nk_uint32 kNumServices = 5;
	NkLatch startupLatch(kNumServices);  // Attendre 5 initialisations
	std::vector<NkThread> workers;

	// Lancer l'initialisation parallèle des services
	for (nk_uint32 i = 0; i < kNumServices; ++i) {
		workers.emplace_back([&startupLatch, i]() {
			if (InitializeService(i)) {
				startupLatch.CountDown();  // Signaler la completion
			}
		});
	}

	// Attendre que tous les services soient initialisés (avec timeout)
	if (!startupLatch.Wait(30000)) {  // 30 secondes max
		NK_LOG_ERROR("Service startup timeout - {} services pending",
					startupLatch.GetCount());
		// Gérer l'erreur : fallback ou abort
	}

	// Tous les services sont prêts
	NK_LOG_INFO("All {} services initialized", kNumServices);

	for (auto& t : workers) {
		t.Join();
	}
}

// ---------------------------------------------------------------------
// Exemple 4 : Signal d'événement avec timeout
// ---------------------------------------------------------------------
#include <NKThreading/NKThreading.h>

bool WaitForInitialization(NkEvent& initEvent, nk_uint32 timeoutMs)
{
	if (initEvent.Wait(timeoutMs)) {
		return true;  // Initialisation complétée dans le délai
	} else {
		NK_LOG_WARNING("Initialization timeout after {}ms", timeoutMs);
		return false;  // Timeout : gérer l'erreur ou fallback
	}
}

// Usage avec ManualReset (persistant) :
// NkEvent initComplete(true);  // ManualReset
// initComplete.Reset();  // Commencer non-signalé
// // ... thread d'initialisation ...
// initComplete.Set();  // Signal persistant pour tous les waiters

// Usage avec AutoReset (consommable) :
// NkEvent dataReady(false);  // AutoReset (défaut)
// // ... producteur ...
// dataReady.Set();  // Réveille un seul consommateur

// ---------------------------------------------------------------------
// Exemple 5 : Cache thread-safe avec ReaderWriterLock
// ---------------------------------------------------------------------
#include <NKThreading/NKThreading.h>
#include <unordered_map>

using namespace nkentseu::threading;

template<typename Key, typename Value>
class ConcurrentCache {
public:
	Optional<Value> Get(const Key& key) const
	{
		NkReadLock readLock(mRwLock);  // Multiple readers OK
		auto it = mCache.find(key);
		return (it != mCache.end()) ? Optional<Value>(it->second) : nullopt;
	}

	bool Insert(const Key& key, const Value& value)
	{
		NkWriteLock writeLock(mRwLock);  // Exclusive access
		auto [it, inserted] = mCache.emplace(key, value);
		return inserted;
	}

	void Clear()
	{
		NkWriteLock lock(mRwLock);
		mCache.clear();
	}

	size_t Size() const
	{
		NkReadLock lock(mRwLock);
		return mCache.size();
	}

private:
	mutable NkReaderWriterLock mRwLock;
	mutable std::unordered_map<Key, Value> mCache;
};

// ---------------------------------------------------------------------
// Exemple 6 : Monitoring et métriques de performance
// ---------------------------------------------------------------------
#include <NKThreading/NKThreading.h>
#include <NKCore/NkLogger.h>

void MonitorThreadPool(NkThreadPool& pool, const char* poolName)
{
	nk_uint32 workers = pool.GetNumWorkers();
	nk_size queued = pool.GetQueueSize();
	nk_uint64 completed = pool.GetTasksCompleted();

	NK_LOG_INFO("[{}] Workers: {}, Queued: {}, Completed: {}",
			   poolName, workers, queued, completed);

	// Détection de goulot d'étranglement
	if (queued > workers * 10) {
		NK_LOG_WARNING("[{}] High queue depth: consider adding workers", poolName);
	}
}

void MonitorLatch(NkLatch& latch, const char* operationName)
{
	while (!latch.IsReady()) {
		nk_uint32 remaining = latch.GetCount();
		NK_LOG_DEBUG("{}: {} units remaining", operationName, remaining);
		NkThread::Yield();  // Céder le CPU pendant le polling
	}
	NK_LOG_INFO("{}: completed", operationName);
}

// ---------------------------------------------------------------------
// Exemple 7 : Migration depuis l'ancien namespace legacy
// ---------------------------------------------------------------------
// AVANT (code utilisant les aliases legacy) :
// (22/10/2026 : un second « slash etoile » s'ouvrait ici, dans le commentaire des exemples : -Wcomment)
#include <NKThreading/NKThreading.h>
using namespace nkentseu;  // ❌ Ancien namespace (déprécié)

void LegacyCode() {
	NkMutex mutex;
	NkThreadPool pool(4);
	NkLatch latch(3);  // Résolu via alias vers threading::NkLatch
}
*/

// APRÈS (code moderne recommandé) :
/\*
#include <NKThreading/NKThreading.h>
using namespace nkentseu::threading;  // ✅ Nouveau namespace

void ModernCode() {
	NkMutex mutex;
	NkThreadPool pool(4);
	NkLatch latch(3);  // Accès direct, pas d'alias
}
*/

// Les deux fonctionnent grâce aux alias de compatibilité,
// mais le nouveau code doit utiliser nkentseu::threading directement.

// ---------------------------------------------------------------------
// Exemple 8 : Configuration CMake pour le module complet
// ---------------------------------------------------------------------
# CMakeLists.txt - Projet utilisant NKThreading

cmake_minimum_required(VERSION 3.15)
project(MyApp VERSION 1.0.0 LANGUAGES CXX)

# Options de build
option(USE_SHARED_THREADING "Link against shared NKThreading library" ON)
option(ENABLE_THREADING_DEBUG "Enable debug logging in threading module" OFF)

# Trouver le package NKThreading (via config ou submodule)
find_package(NKThreading REQUIRED CONFIG)

# Créer l'exécutable
add_executable(myapp
	src/main.cpp
	src/worker.cpp
)

# Lier avec NKThreading
if(USE_SHARED_THREADING)
	target_link_libraries(myapp PRIVATE NKThreading::NKThreading)
else()
	target_link_libraries(myapp PRIVATE NKThreading::NKThreadingStatic)
endif()

# Options de compilation
target_compile_features(myapp PRIVATE cxx_std_17)

if(ENABLE_THREADING_DEBUG)
	target_compile_definitions(myapp PRIVATE NKENTSEU_THREADING_DEBUG)
	target_compile_options(myapp PRIVATE -g -O0)
else()
	target_compile_options(myapp PRIVATE -O3 -DNDEBUG)
endif()

# Optimisations plateforme-spécifiques
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(myapp PRIVATE
		-pthread
		-ftls-model=global-dynamic
	)
endif()

// ---------------------------------------------------------------------
// Exemple 9 : Testing unitaire avec le module complet
// ---------------------------------------------------------------------
#include <gtest/gtest.h>
#include <NKThreading/NKThreading.h>
#include <atomic>
#include <vector>

using namespace nkentseu::threading;

TEST(NKThreadingModule, LatchSynchronization)
{
	constexpr nk_uint32 kCount = 4;
	NkLatch latch(kCount);
	std::atomic<nk_uint32> signaled{0};

	std::vector<NkThread> workers;
	for (nk_uint32 i = 0; i < kCount; ++i) {
		workers.emplace_back([&latch, &signaled]() {
			signaled.fetch_add(1);
			latch.CountDown();
		});
	}

	NkThread waiter([&latch]() {
		EXPECT_TRUE(latch.Wait(5000));  // Doit retourner dans le délai
	});

	for (auto& t : workers) t.Join();
	waiter.Join();

	EXPECT_EQ(signaled.load(), kCount);
	EXPECT_TRUE(latch.IsReady());
}

TEST(NKThreadingModule, ReaderWriterLockConcurrentReads)
{
	NkReaderWriterLock rwlock;
	std::atomic<nk_uint32> activeReaders{0};
	std::atomic<nk_uint32> maxConcurrent{0};

	constexpr nk_uint32 kNumReaders = 8;
	std::vector<NkThread> readers;

	for (nk_uint32 i = 0; i < kNumReaders; ++i) {
		readers.emplace_back([&rwlock, &activeReaders, &maxConcurrent]() {
			NkReadLock lock(rwlock);
			nk_uint32 current = activeReaders.fetch_add(1) + 1;
			maxConcurrent = std::max(maxConcurrent.load(), current);
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			activeReaders.fetch_sub(1);
		});
	}

	for (auto& t : readers) t.Join();

	// Tous les readers ont pu s'exécuter concurrentiellement
	EXPECT_EQ(maxConcurrent.load(), kNumReaders);
}

TEST(NKThreadingModule, EventManualResetPersistence)
{
	NkEvent event(true);  // ManualReset
	event.Reset();

	std::atomic<nk_uint32> signaledCount{0};
	std::vector<NkThread> waiters;

	for (int i = 0; i < 4; ++i) {
		waiters.emplace_back([&event, &signaledCount]() {
			if (event.Wait(1000)) {
				signaledCount.fetch_add(1);
			}
		});
	}

	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	event.Set();  // ManualReset = persistant

	for (auto& t : waiters) t.Join();

	EXPECT_EQ(signaledCount.load(), 4u);  // Tous ont vu le signal persistant
}

// ---------------------------------------------------------------------
// Exemple 10 : Bonnes pratiques récapitulatives
// ---------------------------------------------------------------------
// ✅ Checklist avant de soumettre du code utilisant NKThreading :

// 1. Synchronisation de base
// □ Utiliser NkScopedLock plutôt que Lock()/Unlock() manuels
// □ Choisir NkSpinLock uniquement pour sections <100 cycles
// □ Utiliser WaitUntil avec prédicat pour éviter les spurious wakeups

// 2. Synchronisation de phase
// □ NkBarrier pour phases itératives réutilisables
// □ NkLatch pour completion unique de N tâches
// □ NkEvent pour signaux booléens persistants ou consommables

// 3. Accès concurrent
// □ NkReadLock pour lectures (partagé avec autres readers)
// □ NkWriteLock pour écritures (exclusif, exclut tous)
// □ Éviter les conversions read→write sur le même lock

// 4. Parallélisme
// □ Choisir un grainSize adapté dans ParallelFor (100-1000 typiquement)
// □ Vérifier que la fonction parallélisée est thread-safe
// □ Utiliser Join() avant d'accéder aux résultats partagés

// 5. Gestion des threads
// □ Toujours Join() ou Detach() avant destruction d'un NkThread
// □ Ne pas appeler Join() depuis le thread lui-même (deadlock)
// □ Utiliser NkThreadLocal pour données thread-specific

// ❌ Anti-patterns à éviter absolument :
// □ Lock nested sans mutex réentrant = deadlock garanti
// □ ParallelFor avec grainSize=1 sur grande boucle = overhead massif
// □ Thread-local pour communication inter-threads = bug garanti
// □ Oublier de libérer un lock sur exception = deadlock potentiel
// □ Wait() infini sans garantie de signal = hang potentiel

// ---------------------------------------------------------------------
// Exemple 11 : Debugging et instrumentation en mode développement
// ---------------------------------------------------------------------
#ifdef NK_DEBUG
#include <NKThreading/NKThreading.h>
#include <NKCore/NkLogger.h>

// Wrapper instrumenté pour logging des opérations de synchronisation
class DebugLatch : public NkLatch {
public:
	explicit DebugLatch(nk_uint32 initialCount, const nk_char* name = nullptr)
		: NkLatch(initialCount), mName(name ? name : "Unnamed") {}

	void CountDown(nk_uint32 count = 1) noexcept
	{
		NK_LOG_DEBUG("Latch[{}]: CountDown({}) called, remaining={}",
					mName, count, GetCount());
		NkLatch::CountDown(count);
	}

	nk_bool Wait(nk_int32 timeoutMs = -1) noexcept
	{
		auto tid = NkThread::GetCurrentThreadId();
		NK_LOG_DEBUG("Latch[{}]: Thread {} calling Wait(timeout={}ms)",
					mName, tid, timeoutMs);
		bool result = NkLatch::Wait(timeoutMs);
		NK_LOG_DEBUG("Latch[{}]: Thread {} Wait() returned {}",
					mName, tid, result ? "true" : "false");
		return result;
	}

private:
	const nk_char* mName;
};

// Usage conditionnel :
#ifdef NK_DEBUG
	using ProductionLatch = DebugLatch;
#else
	using ProductionLatch = NkLatch;
#endif
#endif  // NK_DEBUG

// ---------------------------------------------------------------------
// Exemple 12 : Référence rapide des types principaux
// ---------------------------------------------------------------------
/\*
🔹 PRIMITIVES DE BASE
├─ NkMutex              : exclusion mutuelle simple
├─ NkRecursiveMutex     : mutex réentrant (usage spécifique)
└─ NkSpinLock           : spin-lock haute performance

🔹 SYNCHRONISATION AVANCÉE
├─ NkConditionVariable  : attente sur prédicat
├─ NkSemaphore          : compteur de ressources
└─ NkSharedMutex        : reader-writer lock (alias)

🔹 SYNCHRONISATION DE PHASE
├─ NkBarrier            : synchronisation de phase itérative (réutilisable)
├─ NkLatch              : completion de N tâches (usage unique)
└─ NkEvent              : signal booléen (ManualReset/AutoReset)

🔹 ACCÈS CONCURRENT
├─ NkReaderWriterLock   : verrou lecteur-rédacteur principal
├─ NkReadLock           : guard RAII pour lecture (partagé)
└─ NkWriteLock          : guard RAII pour écriture (exclusif)

🔹 GESTION DE THREADS
├─ NkThread             : wrapper thread natif
├─ NkThreadLocal<T>     : stockage isolé par thread
└─ NkThreadPool         : pool avec work-stealing

🔹 PATTERNS ASYNC
├─ NkPromise<T>         : producteur de résultat
├─ NkFuture<T>          : consommateur de résultat
└─ NkScopedLock<T>      : guard RAII générique

🔹 UTILITAIRES
├─ Yield()              : céder le CPU au scheduler
├─ Pause()              : hint d'optimisation pour spin
└─ GetHardwareConcurrency() : détection du nombre de cores

🔹 CONSTANTES
├─ kVersionMajor/Minor/Patch : version du module
├─ kVersionEncoded      : version encodée 0xMMmmpp
└─ GetVersionString()   : version lisible "M.m.p"
*/

// ---------------------------------------------------------------------
// Exemple 13 : Guide de choix entre primitives de synchronisation
// ---------------------------------------------------------------------
/\*
┌─────────────────────────────────────────────────────────────┐
│ QUELLE PRIMITIVE CHOISIR ?                                   │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│ Problème                          → Solution recommandée   │
│ ─────────────────────────────────────────────────────     │
│                                                             │
│ Protéger une variable partagée   → NkMutex + NkScopedLock  │
│ Section critique <100 cycles     → NkSpinLock              │
│ API imbriquée avec re-lock       → NkRecursiveMutex        │
│ Attendre sur condition complexe  → NkConditionVariable     │
│ Pool de N ressources             → NkSemaphore             │
│ Lectures fréquentes, écritures   → NkReaderWriterLock      │
│   rares                                                    │
│                                                             │
│ Synchroniser N threads sur       → NkBarrier (réutilisable)│
│   un point de phase              → NkLatch (usage unique)  │
│ Attendre completion de tâches    → NkLatch                 │
│ Signal booléen persistant        → NkEvent (ManualReset)   │
│ Signal booléen consommable       → NkEvent (AutoReset)     │
│                                                             │
│ Thread natif avec API C++        → NkThread                │
│ Données isolées par thread       → NkThreadLocal<T>        │
│ Parallélisme automatique         → NkThreadPool            │
│ Résultat asynchrone              → NkFuture/NkPromise      │
│                                                             │
└─────────────────────────────────────────────────────────────┘

Règles empiriques :
• Commencer simple : NkMutex + NkScopedLock couvre 80% des cas
• Optimiser seulement si profiling montre un goulot
• Documenter clairement les invariants de thread-safety
• Tester avec ThreadSanitizer en mode debug
*/
```
