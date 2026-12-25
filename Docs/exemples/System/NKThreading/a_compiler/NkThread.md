<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkThread.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkThread.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../fil_execution.cpp`** (sortie vérifiée par `../fil_execution.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- TOUT le fichier : la fonction d'un `NkThread` est un `NkFunction<void(void *userData)>` : une lambda SANS paramètre
  (`[]() { ... }`, partout dans la page) ne compile pas (mesuré : « no matching function for call to object of type
  lambda »), alors que le commentaire de l'en-tête disait « type callable compatible avec void() » (corrigé le 25/12/2026). Les lambdas de
  l'exemple prennent `(void *)` ; l'en-tête reste à corriger (signalé, non corrigé) ;
- `std::vector`, `std::function`, `std::move`, `std::forward`, `std::atomic`, `std::this_thread`, `std::chrono`,
  `gtest`, `NK_LOG_INFO`, `NkFormat(...).CStr()` : la bibliothèque standard n'entre pas dans le code Nkentseu et
  `NKCore/NkLogger.h` n'existe pas ; `NkVector<NkThread>`, `NkAtomic`, `traits::NkMove`, `traits::NkForward`,
  `NkSemaphore` (pour attendre un fil détaché) à la place ; `NkThread::Yield()` (« hypothétique ») n'existe pas ;
- exemples 5 et 6 : l'affinité sur le cœur 2 et la priorité `+2` « temps réel » sont posées après le démarrage du fil
  et risquent de priver le système : l'exemple épingle sur le cœur 0 et reste sur la priorité 0 ;
- exemple 7 et 11 : le journal passe par `NkPrintln` ; `GetCurrentThreadId()` n'est pas « hypothétique » (il existe) ;
- exemple 9 : le constructeur de `NkThread` ne rend aucune erreur : un échec se lit par `Joinable()` ; `outThread =
  NkThread(std::move(task))` devient `sortie = NkThread(lambda)` (affectation par déplacement, qui détache l'ancien
  fil s'il est joignable) ; exemple 10 : le destructeur détache (confirmé dans NkThread.cpp), `self->Join()` d'un fil
  sur lui-même n'est pas écrit (« hypothétique : passage de self », la fonction ne reçoit pas le fil) ; exemple 12
  est du CMake (écarté) ;
- `DoWork`, `ProcessItems`, `RunBackgroundService`, `LoadData`, `ComputeSum`, `LogResult`, `GetLocalData`,
  `ExternalData`, `TryDequeueTask`, `FlushLogBuffer` : noms non définis, remplacés par de petits corps réels.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Création basique de thread avec lambda
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>
using namespace nkentseu::threading;

void SimpleThreadExample()
{
	// Création et démarrage immédiat d'un thread
	NkThread worker([]() {
		for (int i = 0; i < 10; ++i) {
			DoWork(i);
		}
	});

	// Attendre la fin du thread avant de continuer
	worker.Join();

	// Le thread est terminé : ressources libérées
}

// ---------------------------------------------------------------------
// Exemple 2 : Transfert de données via capture de lambda
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>

void DataProcessingExample()
{
	std::vector<int> data = LoadData();
	int result = 0;

	// Capture par référence : attention à la durée de vie !
	NkThread processor([&data, &result]() {
		result = ComputeSum(data);  // data et result doivent rester valides
	});

	processor.Join();  // Attendre avant d'utiliser result
	LogResult(result);
}

// ---------------------------------------------------------------------
// Exemple 3 : Transfert de propriété avec move semantics
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>

NkThread CreateBackgroundTask()
{
	// Retourner un thread par valeur : move semantics
	return NkThread([]() {
		RunBackgroundService();
	});
}

void ManagerFunction()
{
	// Le thread est déplacé dans 'task'
	NkThread task = CreateBackgroundTask();

	// ... faire autre chose ...

	task.Join();  // Attendre la completion
}

// ---------------------------------------------------------------------
// Exemple 4 : Nommage des threads pour debugging/profiling
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>

void NamedThreadExample()
{
	NkThread worker([]() {
		ProcessItems();
	});

	// Nommer le thread pour identification dans les outils de profiling
	worker.SetName("ItemProcessor-Worker");

	// Sur Windows : visible dans Visual Studio Debugger, PerfView
	// Sur Linux  : visible dans 'top -H', 'htop', /proc/[pid]/task/[tid]/comm
	// Sur macOS : visible dans Instruments, Activity Monitor

	worker.Join();
}

// ---------------------------------------------------------------------
// Exemple 5 : Affinité CPU pour optimisation cache/performance
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>

void PinnedThreadExample()
{
	// Créer un thread et le pinner sur le core 2
	NkThread compute([]() {
		RunComputeIntensiveTask();
	});

	// Pinning sur core spécifique : réduit les migrations de cache
	compute.SetAffinity(2);

	// Attention : ne pas pinner trop de threads sur le même core !
	// Utiliser pour :
	//   - Threads temps-réel avec contraintes de latence
	//   - Workloads compute-intensive avec localité de données
	//   - Isolation de tâches critiques du reste du système

	compute.Join();
}

// ---------------------------------------------------------------------
// Exemple 6 : Priorité de scheduling pour tâches critiques
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>

void PriorityThreadExample()
{
	// Thread avec priorité élevée pour traitement temps-réel
	NkThread realtime([]() {
		while (running) {
			ProcessRealtimeData();
		}
	});

	// Priorité +2 = highest : exécuté en priorité par le scheduler
	realtime.SetPriority(2);

	// ⚠️ Attention : priorités élevées peuvent affamer d'autres threads
	// ⚠️ Sur Linux : peut nécessiter CAP_SYS_NICE ou exécution root
	// ⚠️ Toujours tester l'impact sur le système global

	// Pour arrêter proprement :
	running = false;
	realtime.Join();
}

// ---------------------------------------------------------------------
// Exemple 7 : Auto-détection et logging avec GetCurrentThreadId
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>
#include <NKCore/NkLogger.h>

void LoggingThreadExample()
{
	NkThread logger([]() {
		// Récupérer l'ID du thread courant pour le logging
		auto tid = NkThread::GetCurrentThreadId();
		NK_LOG_INFO("Logger thread started [ID={}]", tid);

		while (logging) {
			FlushLogBuffer();
			// ...
		}

		NK_LOG_INFO("Logger thread stopped [ID={}]", tid);
	});

	logger.SetName("LogFlusher");
	logger.Join();
}

// ---------------------------------------------------------------------
// Exemple 8 : Pattern worker pool avec multiple threads
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>
#include <vector>

class SimpleWorkerPool {
public:
	explicit SimpleWorkerPool(nk_uint32 threadCount)
	{
		for (nk_uint32 i = 0; i < threadCount; ++i) {
			mWorkers.emplace_back([this, i]() {
				WorkerLoop(i);
			});
			mWorkers.back().SetName(NkFormat("Worker-{}", i).CStr());
		}
	}

	~SimpleWorkerPool()
	{
		mShutdown = true;
		for (auto& worker : mWorkers) {
			if (worker.Joinable()) {
				worker.Join();
			}
		}
	}

private:
	void WorkerLoop(nk_uint32 workerId)
	{
		while (!mShutdown) {
			if (auto task = TryDequeueTask()) {
				task->Execute();
			} else {
				// Pas de tâche : attendre ou yield
				NkThread::Yield();  // Hypothétique
			}
		}
	}

	std::vector<NkThread> mWorkers;
	volatile nk_bool mShutdown = false;
};

// ---------------------------------------------------------------------
// Exemple 9 : Gestion d'erreur et fallback en cas d'échec de création
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>
#include <NKCore/NkLogger.h>

bool TrySpawnWorker(std::function<void()> task, NkThread& outThread)
{
	// Construction noexcept : les échecs sont gérés en interne
	outThread = NkThread(std::move(task));

	// Vérifier si le thread a été créé avec succès
	if (!outThread.Joinable()) {
		NK_LOG_ERROR("Failed to create worker thread");
		return false;
	}

	// Optionnel : configurer le thread après création
	outThread.SetPriority(1);  // Above normal
	outThread.SetName("FallbackWorker");

	return true;
}

// ---------------------------------------------------------------------
// Exemple 10 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Toujours Join() ou Detach() avant destruction
void SafeThreadUsage()
{
	NkThread t([]() { DoWork(); });
	t.Join();  // ✅ Attendre explicitement
}  // Destructeur : thread déjà joint, rien à faire

// ❌ MAUVAIS : Laisser le destructeur Detach() implicitement
void RiskyThreadUsage()
{
	NkThread t([]() {
		// Accès à des données locales du scope parent = UB !
		ExternalData* data = GetLocalData();  // ❌ data peut être détruite !
		data->Process();
	});
	// Destructeur appelle Detach() : thread continue avec données potentiellement invalides
}

// ✅ BON : Capturer par valeur ou utiliser des données thread-local
void SafeCaptureExample()
{
	int localValue = 42;
	NkThread t([value = localValue]() {  // Capture par copie
		ProcessValue(value);  // ✅ value est copié, safe
	});
	t.Join();
}

// ✅ BON : Utiliser Joinable() pour vérifier avant Join/Detach
void ConditionalJoin(NkThread& t)
{
	if (t.Joinable()) {
		t.Join();  // ✅ Safe : thread valide et joinable
	}
	// Sinon : thread déjà joint/détaché ou non-initialisé
}

// ❌ MAUVAIS : Appeler Join() depuis le thread lui-même (deadlock)
void DeadlockExample()
{
	NkThread t([](NkThread* self) {  // Hypothétique : passage de self
		self->Join();  // ❌ Deadlock : thread s'attend lui-même !
	});
	// Ne jamais faire ça !
}

// ✅ BON : Pattern RAII pour gestion automatique des threads
class ScopedThread {
	NkThread mThread;
public:
	template<typename Func>
	explicit ScopedThread(Func&& f) : mThread(std::forward<Func>(f)) {}
	~ScopedThread() { if (mThread.Joinable()) mThread.Join(); }
	// Non-copiable, non-déplaçable pour simplifier
	ScopedThread(const ScopedThread&) = delete;
	ScopedThread& operator=(const ScopedThread&) = delete;
};

// Usage :
void AutoJoinExample()
{
	ScopedThread t([]() { DoWork(); });
	// Join() appelé automatiquement à la sortie de portée
}

// ---------------------------------------------------------------------
// Exemple 11 : Intégration avec système de logging thread-safe
// ---------------------------------------------------------------------
#include <NKThreading/NkThread.h>
#include <NKCore/NkLogger.h>

class ThreadSafeLogger {
public:
	void LogAsync(const nk_char* message)
	{
		// Créer un thread éphémère pour logging asynchrone
		NkThread logger([msg = NkString(message)]() mutable {
			NK_LOG_INFO("[Async] {}", msg.CStr());
		});
		logger.SetName("AsyncLogger");
		logger.Detach();  // Logging en fire-and-forget
	}
};

// ---------------------------------------------------------------------
// Exemple 12 : Configuration CMake pour threading natif
// ---------------------------------------------------------------------
# CMakeLists.txt - Configuration pour NkThread

# Liaison avec les bibliothèques système requises pour pthread
if(UNIX AND NOT APPLE)
	target_link_libraries(your_target PRIVATE pthread)
endif()

# Options de compilation pour optimisation threading
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
	target_compile_options(your_target PRIVATE
		-pthread              # Requis pour pthread sur GCC/Clang
		-ftls-model=global-dynamic  # Optimisation thread-local storage
	)
endif()

# Définir les macros de plateforme si non détectées automatiquement
if(WIN32)
	target_compile_definitions(your_target PRIVATE
		NKENTSEU_PLATFORM_WINDOWS
		WIN32_LEAN_AND_MEAN
	)
elseif(UNIX)
	target_compile_definitions(your_target PRIVATE
		NKENTSEU_PLATFORM_POSIX
	)
	if(LINUX)
		target_compile_definitions(your_target PRIVATE
			NKENTSEU_PLATFORM_LINUX
		)
	elseif(APPLE)
		target_compile_definitions(your_target PRIVATE
			NKENTSEU_PLATFORM_MACOS
		)
	endif()
endif()

// ---------------------------------------------------------------------
// Exemple 13 : Testing unitaire avec NkThread
// ---------------------------------------------------------------------
#include <gtest/gtest.h>
#include <NKThreading/NkThread.h>
#include <atomic>

TEST(NkThreadTest, BasicCreationAndJoin)
{
	std::atomic<bool> executed{false};

	{
		nkentseu::threading::NkThread t([&executed]() {
			executed.store(true);
		});

		EXPECT_TRUE(t.Joinable());
		t.Join();
		EXPECT_FALSE(t.Joinable());
	}

	EXPECT_TRUE(executed.load());
}

TEST(NkThreadTest, MoveSemantics)
{
	std::atomic<int> counter{0};

	nkentseu::threading::NkThread t1([&counter]() {
		counter.fetch_add(1);
	});

	// Déplacement vers t2
	nkentseu::threading::NkThread t2(std::move(t1));

	EXPECT_FALSE(t1.Joinable());  // t1 vidé après move
	EXPECT_TRUE(t2.Joinable());   // t2 détient le thread

	t2.Join();
	EXPECT_EQ(counter.load(), 1);
}

TEST(NkThreadTest, ThreadIdUniqueness)
{
	using ThreadId = nkentseu::threading::NkThread::ThreadId;

	ThreadId mainId = nkentseu::threading::NkThread::GetCurrentThreadId();
	ThreadId childId = 0;

	nkentseu::threading::NkThread t([&childId]() {
		childId = nkentseu::threading::NkThread::GetCurrentThreadId();
	});

	t.Join();

	// Les IDs doivent être différents (thread principal vs worker)
	EXPECT_NE(mainId, 0u);
	EXPECT_NE(childId, 0u);
	EXPECT_NE(mainId, childId);
}

TEST(NkThreadTest, DetachPreventsJoin)
{
	std::atomic<bool> executed{false};

	{
		nkentseu::threading::NkThread t([&executed]() {
			executed.store(true);
		});

		EXPECT_TRUE(t.Joinable());
		t.Detach();
		EXPECT_FALSE(t.Joinable());  // Plus joinable après detach
	}  // Destructeur : rien à faire car déjà détaché

	// Attendre un peu pour laisser le thread détaché terminer
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_TRUE(executed.load());
}
```
