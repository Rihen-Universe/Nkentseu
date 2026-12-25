<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkThreadLocal.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkThreadLocal.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../local_au_fil.cpp`** (sortie vérifiée par `../local_au_fil.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- DÉFAUT DU CODE (signalé, non corrigé) : deux `NkThreadLocal<T>` du MÊME type `T` partagent la même valeur dans un
  fil, car `Get()` déclare `thread_local T value` à l'intérieur de la fonction : une variable par type `T`, pas par
  instance (`NkThreadLocal<int> a(100); NkThreadLocal<int> b(5); *a = 7;` donne `*b == 7`, mesuré). Les exemples 1,
  2, 8 et 9 de la page déclarent plusieurs `NkThreadLocal<int>` : ils se marchent dessus. L'exemple compilé donne à
  chaque variable un type `T` distinct (`Entier<N>`, ou une structure) ; banc : `doc_exemples/banc_defaut_threadlocal_instances.cpp` ;
- `NkThreadLocal` sans qualification est ambigu quand `using namespace nkentseu;` et
  `using namespace nkentseu::threading;` sont écrits ensemble (`nkentseu::NkThreadLocal` est un alias) : l'exemple
  garde le seul namespace `threading` et importe ses noms un à un ;
- `std::string`, `std::vector`, `std::unordered_map`, `std::unique_ptr`, `std::make_unique`, `std::mutex`,
  `std::atomic`, `std::thread`, `typeid`, `gtest`, `printf`, `try/catch` : la bibliothèque standard et les exceptions
  n'entrent pas dans le code Nkentseu ; `NkString`, `NkVector` (une table de couples cherchée à la main),
  `NkThread`, `NkAtomic`, `NkMutex` à la place ;
- exemple 3 : le constructeur « move-only » du titre n'a pas lieu d'être : `NkThreadLocal(T &&)` existe, mais la
  valeur initiale est COPIÉE dans chaque fil ; exemple 5 : `AggregateStats` ne peut pas lire la valeur d'un autre
  fil (elle est détruite avec lui) : chaque fil copie ses compteurs dans un emplacement du résultat avant de finir ;
- exemple 8 : `ThreadId` et `std::lock_guard` inexistants ici : le compteur global sous mutex est comparé à la
  copie par fil ; exemple 10 : `Reset()` est une méthode de l'objet, écrite dans l'exemple ;
- exemple 11 : l'ancien nom `nkentseu::NkThreadLocal<T>` existe (alias) ; l'exemple le vérifie par un `static_assert` ;
- exemple 13 est du CMake (écarté) ; exemple 14 : `NkThread::GetCurrentThreadId()` n'est pas « hypothétique » (il
  existe), mais `NKCore/NkLogger.h` n'existe pas (le journal est dans le module NKLogger) ;
  l'enveloppe qui cache `Get()` (non virtuel) compte les accès et n'agit que si l'on appelle `Get()` sur l'enveloppe.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Usage basique avec type primitif
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
using namespace nkentseu::threading;

// Déclaration globale : partagée par tous les threads mais valeur isolée
NkThreadLocal<int> threadCounter;

void IncrementCounter()
{
	// Chaque thread a sa propre copie de threadCounter
	++(*threadCounter);  // Syntaxe via operator*
	// ou : threadCounter.Get()++
	// ou : *threadCounter += 1
}

// ---------------------------------------------------------------------
// Exemple 2 : Valeur initiale personnalisée
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>

// Chaque thread commence avec counter = 100
NkThreadLocal<int> threadCounter(100);

void ProcessWithOffset()
{
	int current = *threadCounter;  // 100 au premier appel dans ce thread
	*threadCounter = current + 1;  // Incrémentation thread-local
}

// ---------------------------------------------------------------------
// Exemple 3 : Types complexes avec initialisation move-only
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <string>

// Buffer thread-local réutilisable : évite les allocations répétées
NkThreadLocal<std::string> threadBuffer(std::string(4096, '\0'));

void FormatMessage(const char* format, ...)
{
	// Réutilise le même buffer dans ce thread
	std::string& buffer = threadBuffer.Get();
	buffer.clear();
	// ... formatage dans buffer ...
}

// ---------------------------------------------------------------------
// Exemple 4 : Syntaxe pointer-like avec operator->
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <vector>

NkThreadLocal<std::vector<int>> threadWorkQueue;

void QueueWork(int item)
{
	// Syntaxe intuitive : threadWorkQueue->push_back(item)
	threadWorkQueue->push_back(item);

	// Équivalent à : threadWorkQueue.Get().push_back(item)
	// Mais plus lisible et familier pour les utilisateurs de pointeurs
}

void ProcessQueue()
{
	// Accès aux méthodes const via operator-> const
	const auto& queue = *threadWorkQueue;  // ou threadWorkQueue.Get()
	for (int item : queue) {
		ProcessItem(item);
	}
	threadWorkQueue->clear();  // Réinitialisation thread-local
}

// ---------------------------------------------------------------------
// Exemple 5 : Pattern de statistiques par thread (agrégation finale)
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <atomic>
#include <vector>

struct ThreadStats {
	uint64_t processed = 0;
	uint64_t errors = 0;
	double totalTime = 0.0;
};

// Stats thread-local : chaque thread maintient ses propres compteurs
NkThreadLocal<ThreadStats> threadStats;

void WorkerThread()
{
	for (auto& task : GetTasks()) {
		try {
			ProcessTask(task);
			threadStats->processed++;  // Incrémentation thread-local
		} catch (...) {
			threadStats->errors++;
		}
	}
}

// Agrégation des stats de tous les threads (à appeler après join)
ThreadStats AggregateStats(const std::vector<NkThread*>& threads)
{
	ThreadStats total{};
	// Note : nécessite un mécanisme pour accéder aux stats des autres threads
	// (par exemple, un registre global de pointeurs vers ThreadStats)
	return total;
}

// ---------------------------------------------------------------------
// Exemple 6 : Contexte de logging thread-local
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <string>

struct LogContext {
	std::string requestId;
	std::string userId;
	int severity = 0;
};

NkThreadLocal<LogContext> currentLogContext;

void SetLogContext(const std::string& requestId, const std::string& userId)
{
	currentLogContext->requestId = requestId;  // Thread-local assignment
	currentLogContext->userId = userId;
}

void LogMessage(int severity, const char* message)
{
	const auto& ctx = *currentLogContext;  // Lecture thread-local
	if (severity >= ctx.severity) {
		printf("[req=%s user=%s] %s\n",
			   ctx.requestId.c_str(),
			   ctx.userId.c_str(),
			   message);
	}
}

// ---------------------------------------------------------------------
// Exemple 7 : Cache de résultats intermédiaires (mémoization thread-local)
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <unordered_map>

using CacheType = std::unordered_map<std::string, int>;

// Cache thread-local : évite la contention d'un cache global
NkThreadLocal<CacheType> threadCache;

int ExpensiveLookup(const std::string& key)
{
	auto& cache = *threadCache;  // Accès thread-local

	auto it = cache.find(key);
	if (it != cache.end()) {
		return it->second;  // Cache hit : retour rapide
	}

	// Cache miss : calcul coûteux
	int result = PerformExpensiveComputation(key);
	cache[key] = result;  // Stockage thread-local uniquement
	return result;
}

// ---------------------------------------------------------------------
// Exemple 8 : Comparaison avec alternatives (mutex, std::map, etc.)
// ---------------------------------------------------------------------
// ❌ APPROCHE NAÏVE : mutex-protected global (contention élevée)
std::mutex globalMutex;
std::unordered_map<ThreadId, int> globalCounter;

void BadIncrement(ThreadId tid)
{
	std::lock_guard<std::mutex> lock(globalMutex);  // ❌ Contention !
	globalCounter[tid]++;
}

// ✅ APPROCHE OPTIMISÉE : thread-local (zero contention)
NkThreadLocal<int> threadCounter;

void GoodIncrement()
{
	++(*threadCounter);  // ✅ Lock-free, isolation garantie
}

// ---------------------------------------------------------------------
// Exemple 9 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Utiliser thread-local pour données thread-specific
void GoodUsage()
{
	static NkThreadLocal<std::string> buffer;
	buffer->clear();  // Réinitialisation thread-local
	// ... utilisation ...
}

// ❌ MAUVAIS : Attendre de la visibilité entre threads via thread-local
void BadCrossThreadUsage()
{
	static NkThreadLocal<int> value;
	*value = 42;  // ❌ Cette modification n'est visible QUE dans ce thread !

	// Un autre thread verra sa propre copie (non-initialisée ou avec sa propre valeur)
	// Ne jamais utiliser thread-local pour la communication inter-threads !
}

// ✅ BON : Initialiser avec une valeur significative pour éviter les surprises
NkThreadLocal<int> safeCounter(0);  // ✅ Clair : commence à 0

// ❌ MAUVAIS : Compter sur default-construction implicite pour les types complexes
struct Complex { std::vector<int> data; };
NkThreadLocal<Complex> riskyLocal;  // ❌ data sera vide, mais pas explicite

// ✅ MIEUX : Initialisation explicite même pour default-constructible
NkThreadLocal<Complex> safeLocal(Complex{});  // ✅ Intention claire

// ✅ BON : Libérer les ressources si nécessaire (destruction thread-local)
// Note : les destructeurs thread_local sont appelés automatiquement
// à la fin du thread, mais l'ordre est non-spécifié entre différents
// thread_locals. Éviter les dépendances circulaires.

// ---------------------------------------------------------------------
// Exemple 10 : Intégration avec système de pooling d'objets
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <memory>

template<typename T>
class ThreadLocalObjectPool {
public:
	// Récupère un objet du pool thread-local (ou en crée un nouveau)
	std::unique_ptr<T> Acquire()
	{
		auto& pool = *mPool;  // thread_local std::vector<std::unique_ptr<T>>
		if (!pool.empty()) {
			auto obj = std::move(pool.back());
			pool.pop_back();
			return obj;
		}
		return std::make_unique<T>();  // Fallback : nouvelle allocation
	}

	// Retourne un objet au pool thread-local pour réutilisation
	void Release(std::unique_ptr<T> obj)
	{
		if (obj) {
			obj->Reset();  // Optionnel : réinitialiser l'état
			mPool->push_back(std::move(obj));
		}
	}

private:
	NkThreadLocal<std::vector<std::unique_ptr<T>>> mPool;
};

// Usage :
// ThreadLocalObjectPool<DatabaseConnection> connPool;
// auto conn = connPool.Acquire();
// ... utilisation ...
// connPool.Release(std::move(conn));

// ---------------------------------------------------------------------
// Exemple 11 : Migration depuis l'ancien namespace legacy
// ---------------------------------------------------------------------
// AVANT (code utilisant l'alias legacy) :
// #include <NKThreading/NkThreadLocal.h>
// using namespace nkentseu;
// NkThreadLocal<int> legacyLocal;

// APRÈS (code moderne recommandé) :
// #include <NKThreading/NkThreadLocal.h>
// using namespace nkentseu::threading;
// NkThreadLocal<int> modernLocal;

// Les deux fonctionnent grâce à l'alias de compatibilité,
// mais le nouveau code doit utiliser nkentseu::threading directement.

// ---------------------------------------------------------------------
// Exemple 12 : Testing de thread-local behavior
// ---------------------------------------------------------------------
#include <gtest/gtest.h>
#include <NKThreading/NkThreadLocal.h>
#include <thread>
#include <vector>

TEST(NkThreadLocalTest, IsolationBetweenThreads)
{
	nkentseu::threading::NkThreadLocal<int> localValue(10);

	std::vector<std::thread> workers;
	std::atomic<int> completed{0};

	// Lance plusieurs threads qui modifient leur copie locale
	for (int i = 0; i < 4; ++i) {
		workers.emplace_back([i, &localValue, &completed]() {
			// Chaque thread voit sa propre copie
			int initial = *localValue;  // 10 pour tous
			*localValue = initial + i;  // Modification thread-local
			completed.fetch_add(1);
		});
	}

	for (auto& t : workers) {
		t.join();
	}

	// Le thread principal voit toujours sa propre valeur (non modifiée)
	EXPECT_EQ(*localValue, 10);  // Valeur initiale, pas affectée par les workers
	EXPECT_EQ(completed.load(), 4);
}

TEST(NkThreadLocalTest, PointerLikeOperators)
{
	struct TestStruct {
		int value = 0;
		void Increment() { ++value; }
		int GetValue() const { return value; }
	};

	nkentseu::threading::NkThreadLocal<TestStruct> localStruct;

	// Test operator->
	localStruct->Increment();
	EXPECT_EQ(localStruct->GetValue(), 1);

	// Test operator*
	(*localStruct).value = 42;
	EXPECT_EQ(localStruct->GetValue(), 42);

	// Test const access
	const auto& constLocal = localStruct;
	EXPECT_EQ(constLocal->GetValue(), 42);
	EXPECT_EQ((*constLocal).value, 42);
}

// ---------------------------------------------------------------------
// Exemple 13 : Configuration CMake pour thread-local storage
// ---------------------------------------------------------------------
# CMakeLists.txt - Options pour thread-local

# thread_local est supporté en C++11+, mais certains compilateurs
# anciens peuvent nécessiter des flags spécifiques

if(CMAKE_CXX_STANDARD LESS 11)
	message(FATAL_ERROR "NkThreadLocal requires C++11 or higher for thread_local")
endif()

# GCC/Clang : s'assurer que -ftls-model est approprié
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	# global-dynamic : bon compromis performance/flexibilité
	target_compile_options(your_target PRIVATE -ftls-model=global-dynamic)
endif()

# MSVC : thread_local est supporté nativement depuis VS2015
if(MSVC AND MSVC_VERSION LESS 1900)
	message(WARNING "NkThreadLocal may have limited support on MSVC < 2015")
endif()

// ---------------------------------------------------------------------
// Exemple 14 : Debugging et instrumentation des thread-locals
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadLocal.h>
#include <NKCore/NkLogger.h>

// Wrapper instrumenté pour debugging des accès thread-local
template<typename T>
class DebugThreadLocal : public NkThreadLocal<T> {
public:
	using NkThreadLocal<T>::NkThreadLocal;  // Hériter des constructeurs

	T& Get() const noexcept
	{
		auto tid = NkThread::GetCurrentThreadId();  // Hypothétique
		NK_LOG_DEBUG("ThreadLocal<{}>::Get() called from thread {}",
					typeid(T).name(), tid);
		return NkThreadLocal<T>::Get();
	}
};

// Usage en mode debug uniquement :
#ifdef NK_DEBUG
	using DebugCounter = DebugThreadLocal<int>;
#else
	using DebugCounter = NkThreadLocal<int>;
#endif
```
