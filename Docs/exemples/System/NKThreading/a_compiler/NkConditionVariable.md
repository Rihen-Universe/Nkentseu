<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkConditionVariable.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkConditionVariable.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../variable_condition.cpp`** (sortie vérifiée par `../variable_condition.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `std::queue` : la bibliothèque standard n'entre pas dans le code Nkentseu ; `NkVector` lu par un indice de tête
  (`NkVector` n'a pas de retrait en tête) ;
- exemple 1 : `ProcessItem` n'existe pas, le traitement est écrit ; l'exemple 7 écrit lui aussi `NkVector<Tache *>` ;
- exemple 2 : `WaitFor(lock, timeoutMs)` seul ne garde pas la mémoire d'une ressource rendue AVANT le début de
  l'attente (la notification est perdue : mesuré, « repli » alors que la ressource était libre). L'exemple attend
  l'état par `WaitUntil(lock, échéance, prédicat)` ; `PerformAlternativeOperation` est remplacé par un compteur ;
- exemple 3 : le drapeau `configChanged` remis à faux par le premier fil réveillé privait les autres fils de la
  nouvelle configuration malgré `NotifyAll` ; l'exemple compare un numéro de version que chaque fil retient ;
  `Config`, `running`, `ProcessWithConfig` n'existaient pas : un petit `Config` réel, boucle supprimée ;
- exemple 4 : `conditionA` et `conditionB` n'étaient pas déclarées ; elles sont dans une structure ;
- exemple 5 : `mCount` n'était jamais lu (avertissement du compilateur) ; l'exemple l'expose par `Fils()` ;
- exemple 6 : `UnsafeNotify` (modifier sans mutex) est une course de données, pas un exemple : écarté, seul le
  bon patron `NotificationSure` est compilé ; `MauvaiseAttente` est écrite mais appelée seulement quand la
  condition est déjà vraie ;
- exemple 7 : `Task`, `TryDequeue` privée sans boucle de travailleur : une classe `Tache` réelle et une méthode
  publique `Travailler` complètent le fragment.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Pattern producteur-consommateur basique
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>
#include <NKThreading/NkConditionVariable.h>
#include <queue>

using namespace nkentseu::threading;

NkMutex queueMutex;
NkConditionVariable queueCond;
std::queue<int> workQueue;
bool shutdown = false;

void Producer(int item)
{
	{
		NkScopedLockMutex lock(queueMutex);
		workQueue.push(item);
	}
	queueCond.NotifyOne();  // Réveille un consommateur
}

void Consumer()
{
	while (true) {
		int item;
		{
			NkScopedLockMutex lock(queueMutex);
			queueCond.WaitUntil(lock, []() {
				return !workQueue.empty() || shutdown;
			});

			if (shutdown && workQueue.empty()) {
				return;  // Exit propre
			}

			item = workQueue.front();
			workQueue.pop();
		}
		ProcessItem(item);  // Traitement hors section critique
	}
}

// ---------------------------------------------------------------------
// Exemple 2 : Timeout avec fallback sur opération alternative
// ---------------------------------------------------------------------
#include <NKThreading/NkMutex.h>
#include <NKThreading/NkConditionVariable.h>

NkMutex resourceMutex;
NkConditionVariable resourceCond;
bool resourceAvailable = false;

bool TryAcquireResourceWithFallback(nk_uint32 timeoutMs)
{
	NkScopedLockMutex lock(resourceMutex);

	// Attend la disponibilité OU le timeout
	bool acquired = resourceCond.WaitFor(lock, timeoutMs);

	if (acquired && resourceAvailable) {
		resourceAvailable = false;
		return true;  // Ressource acquise
	}

	// Fallback : opération alternative sans la ressource
	PerformAlternativeOperation();
	return false;
}

// ---------------------------------------------------------------------
// Exemple 3 : Broadcast pour reconfiguration globale
// ---------------------------------------------------------------------
#include <NKThreading/NkConditionVariable.h>

NkMutex configMutex;
NkConditionVariable configCond;
Config currentConfig;
bool configChanged = false;

void UpdateGlobalConfig(const Config& newConfig)
{
	{
		NkScopedLockMutex lock(configMutex);
		currentConfig = newConfig;
		configChanged = true;
	}
	// NotifyAll : tous les threads doivent recharger la config
	configCond.NotifyAll();
}

void WorkerThread()
{
	while (running) {
		Config localConfig;
		{
			NkScopedLockMutex lock(configMutex);
			configCond.WaitUntil(lock, []() { return configChanged; });
			localConfig = currentConfig;
			configChanged = false;
		}
		ProcessWithConfig(localConfig);
	}
}

// ---------------------------------------------------------------------
// Exemple 4 : Deadline absolue pour timeout cumulatif
// ---------------------------------------------------------------------
#include <NKThreading/NkConditionVariable.h>

bool WaitForMultipleConditions(
	NkConditionVariable& cond,
	NkScopedLockMutex& lock,
	nk_uint32 totalTimeoutMs
) {
	// Deadline absolue pour l'opération globale
	const nk_uint64 deadline = NkConditionVariable::GetMonotonicTimeMs()
							 + static_cast<nk_uint64>(totalTimeoutMs);

	// Attente condition A
	if (!cond.WaitUntil(lock, deadline, []() { return conditionA; })) {
		return false;  // Timeout global
	}

	// Attente condition B (avec le temps restant)
	if (!cond.WaitUntil(lock, deadline, []() { return conditionB; })) {
		return false;  // Timeout global
	}

	return true;  // Les deux conditions satisfaites dans le délai
}

// ---------------------------------------------------------------------
// Exemple 5 : Pattern "latch" pour synchronisation de phase
// ---------------------------------------------------------------------
class PhaseBarrier {
public:
	explicit PhaseBarrier(nk_uint32 threadCount)
		: mCount(threadCount), mGeneration(0) {}

	void AwaitPhase(nk_uint32 expectedGeneration)
	{
		NkScopedLockMutex lock(mMutex);
		mCond.WaitUntil(lock, [this, expectedGeneration]() {
			return mGeneration != expectedGeneration;
		});
	}

	void AdvancePhase()
	{
		NkScopedLockMutex lock(mMutex);
		++mGeneration;
		mCond.NotifyAll();  // Réveille tous les threads pour la phase suivante
	}

private:
	NkMutex mMutex;
	NkConditionVariable mCond;
	nk_uint32 mCount;
	nk_uint32 mGeneration;
};

// ---------------------------------------------------------------------
// Exemple 6 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Toujours vérifier la condition après Wait()
void GoodWait(NkConditionVariable& cond, NkScopedLockMutex& lock, bool& ready)
{
	while (!ready) {  // Boucle pour spurious wakeups
		cond.Wait(lock);
	}
}

// ❌ MAUVAIS : if au lieu de while (risque de spurious wakeup)
void BadWait(NkConditionVariable& cond, NkScopedLockMutex& lock, bool& ready)
{
	if (!ready) {  // ❌ Peut retourner avec ready==false !
		cond.Wait(lock);
	}
}

// ✅ BON : Utiliser WaitUntil avec prédicat (plus sûr et lisible)
void BetterWait(NkConditionVariable& cond, NkScopedLockMutex& lock, bool& ready)
{
	cond.WaitUntil(lock, [&ready]() { return ready; });
}

// ✅ BON : NotifyOne quand un seul thread peut progresser
void SignalSingleConsumer(NkConditionVariable& cond)
{
	cond.NotifyOne();  // Plus efficace que NotifyAll
}

// ✅ BON : NotifyAll pour broadcast global
void SignalAllWorkers(NkConditionVariable& cond)
{
	cond.NotifyAll();  // Tous les threads doivent réagir
}

// ❌ MAUVAIS : Appeler Notify sans mutex détenu (race condition)
void UnsafeNotify(NkConditionVariable& cond, bool& flag)
{
	flag = true;
	cond.NotifyOne();  // ❌ Thread peut manquer la notification !
}

// ✅ BON : Modifier la condition ET notifier avec mutex détenu
void SafeNotify(NkConditionVariable& cond, NkMutex& mutex, bool& flag)
{
	NkScopedLockMutex lock(mutex);
	flag = true;
	cond.NotifyOne();  // ✅ Notification garantie visible
}

// ---------------------------------------------------------------------
// Exemple 7 : Intégration avec système de tâches asynchrones
// ---------------------------------------------------------------------
class TaskScheduler {
public:
	void Submit(Task* task)
	{
		{
			NkScopedLockMutex lock(mQueueMutex);
			mPendingTasks.push(task);
		}
		mTaskAvailable.NotifyOne();
	}

	void Shutdown()
	{
		{
			NkScopedLockMutex lock(mQueueMutex);
			mShutdown = true;
		}
		mTaskAvailable.NotifyAll();  // Réveille tous les workers pour exit
	}

private:
	Task* TryDequeue()
	{
		NkScopedLockMutex lock(mQueueMutex);
		mTaskAvailable.WaitUntil(lock, [this]() {
			return !mPendingTasks.empty() || mShutdown;
		});

		if (mShutdown && mPendingTasks.empty()) {
			return nullptr;
		}

		Task* task = mPendingTasks.front();
		mPendingTasks.pop();
		return task;
	}

	NkMutex mQueueMutex;
	NkConditionVariable mTaskAvailable;
	std::queue<Task*> mPendingTasks;
	bool mShutdown;
};
```
