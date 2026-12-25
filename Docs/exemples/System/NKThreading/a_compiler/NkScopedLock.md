<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkScopedLock.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkScopedLock.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../verrou_portee.cpp`** (sortie vérifiée par `../verrou_portee.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkScopedLock<T>` sans qualification est ambigu après `using namespace nkentseu::threading;` (NKCore a le même
  nom, en alias) : l'exemple écrit `threading::NkScopedLock<T>` (le compilateur refuse sinon : mesuré) ;
- `NkSpinLock.h` n'est pas « hypothétique » : il existe, avec `Lock()` et `Unlock()` ;
- exemple 4 : `std::runtime_error`, `std::vector`, `at()` : la bibliothèque standard n'entre pas dans le code
  Nkentseu, qui ne lève pas d'exceptions ; l'exemple compilé montre la même garantie (verrou rendu à chaque sortie
  de fonction) par les retours anticipés de l'exemple 3 et par l'exemple 7 ;
- exemple 6 : `std::function` remplacée par un paramètre de modèle appelable ;
- exemple 7 : la version manuelle oubliant `Unlock()` est réellement exécutée : le mutex reste pris (mesuré), puis
  rendu à la main pour finir proprement ;
- exemple 8 : `NkConditionVariable::WaitUntil` prend un `NkScopedLockMutex`, pas un `NkLockGuard` (le compilateur
  refuse : « no matching member function ») ; `std::queue` et `std::move` : `NkVector` à la place ;
- exemples 9 et 10 : `std::vector`, `ProcessItem`, `GetSharedData`, `UpdateData` et les autres noms non définis sont
  remplacés par de petits corps réels ; `NkLockGuard _(mutex)` non reproduit (le nom `_` seul n'est pas un défaut).

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Usage basique avec NkMutex (alias NkLockGuard)
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>
#include <NKThreading/NkMutex.h>
using namespace nkentseu::threading;

NkMutex dataMutex;
int sharedCounter = 0;

void SafeIncrement()
{
	NkLockGuard lock(dataMutex);  // Lock acquis ici
	++sharedCounter;              // Section critique protégée
	// Unlock automatique à la sortie de portée (même si exception)
}

// ---------------------------------------------------------------------
// Exemple 2 : Usage générique avec NkSpinLock (duck typing)
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>
#include <NKThreading/NkSpinLock.h>  // Hypothétique, implémente Lock/Unlock

NkSpinLock fastMutex;  // Mutex léger pour sections très courtes

void FastOperation()
{
	// NkScopedLock fonctionne avec tout type ayant Lock()/Unlock()
	NkScopedLock<NkSpinLock> lock(fastMutex);
	PerformQuickUpdate();  // Section critique ultra-courte (<100ns)
}

// ---------------------------------------------------------------------
// Exemple 3 : Protection avec early return (avantage RAII)
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>

bool ProcessWithValidation(NkMutex& mutex, Data& data)
{
	NkLockGuard lock(mutex);  // Lock acquis

	if (!data.IsValid()) {
		return false;  // ✅ Unlock automatique avant return
	}

	if (data.IsExpired()) {
		return false;  // ✅ Unlock automatique avant return
	}

	data.Transform();  // Section critique principale
	return true;       // ✅ Unlock automatique avant return
	// Aucun risque d'oubli d'Unlock() avec RAII
}

// ---------------------------------------------------------------------
// Exemple 4 : Sécurité exceptionnelle garantie
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>
#include <stdexcept>

void RiskyOperation(NkMutex& mutex, std::vector<int>& buffer)
{
	NkLockGuard lock(mutex);  // Lock acquis

	// Même si une exception est levée ici...
	if (buffer.empty()) {
		throw std::runtime_error("Buffer vide");
	}

	// ... ou ici...
	buffer.at(1000) = 42;  // Peut lancer std::out_of_range

	// ... le mutex sera TOUJOURS déverrouillé à la destruction du guard
	// Évite les deadlocks par exception non gérée
}

// ---------------------------------------------------------------------
// Exemple 5 : Scope imbriqué pour granularité fine
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>

void GranularLocking(NkMutex& mutex1, NkMutex& mutex2)
{
	{
		NkLockGuard lock1(mutex1);  // Scope 1 : mutex1 uniquement
		UpdateResourceA();
	}  // mutex1 libéré ici

	DoUnprotectedWork();  // Section non protégée (performance)

	{
		NkLockGuard lock2(mutex2);  // Scope 2 : mutex2 uniquement
		UpdateResourceB();
	}  // mutex2 libéré ici

	// Évite de garder les locks plus longtemps que nécessaire
}

// ---------------------------------------------------------------------
// Exemple 6 : Template générique acceptant tout mutex compatible
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>

// Fonction générique : fonctionne avec NkMutex, NkSpinLock, NkRecursiveMutex...
template<typename MutexType>
void ProtectedExecute(MutexType& mutex, std::function<void()> operation)
{
	// NkScopedLock<T> fonctionne grâce au duck typing sur Lock()/Unlock()
	NkScopedLock<MutexType> lock(mutex);
	operation();  // Exécuté dans la section critique
}

// Usage avec différents types de mutex :
NkMutex standardMutex;
ProtectedExecute(standardMutex, []() { DoStandardWork(); });

NkRecursiveMutex recursiveMutex;
ProtectedExecute(recursiveMutex, []() { DoRecursiveWork(); });

// ---------------------------------------------------------------------
// Exemple 7 : Comparaison avec gestion manuelle (anti-pattern)
// ---------------------------------------------------------------------
// ❌ MAUVAIS : Gestion manuelle risque d'oubli
void ManualLocking(NkMutex& mutex)
{
	mutex.Lock();
	// ... code ...
	if (errorCondition) {
		return;  // ❌ Oubli d'Unlock() = deadlock potentiel !
	}
	mutex.Unlock();  // Peut ne jamais être atteint
}

// ✅ BON : RAII avec NkScopedLock
void SafeLocking(NkMutex& mutex)
{
	NkLockGuard lock(mutex);  // Acquisition
	// ... code ...
	if (errorCondition) {
		return;  // ✅ Unlock automatique par destructeur
	}
	// ✅ Unlock automatique à la sortie normale aussi
}

// ---------------------------------------------------------------------
// Exemple 8 : Intégration avec NkConditionVariable (pattern classique)
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>
#include <NKThreading/NkConditionVariable.h>

class ThreadSafeQueue {
public:
	void Push(Item item)
	{
		NkLockGuard lock(mMutex);  // Protection de l'accès
		mQueue.push(std::move(item));
		// Lock libéré avant notification (optimisation)
	}  // Unlock automatique ici

	Item Pop()
	{
		NkLockGuard lock(mMutex);
		mCond.WaitUntil(lock, [this]() { return !mQueue.empty(); });
		Item item = std::move(mQueue.front());
		mQueue.pop();
		return item;  // Lock libéré automatiquement au return
	}

private:
	NkMutex mMutex;
	NkConditionVariable mCond;
	std::queue<Item> mQueue;
};

// ---------------------------------------------------------------------
// Exemple 9 : Performance : éviter les copies inutiles
// ---------------------------------------------------------------------
#include <NKThreading/NkScopedLock.h>

// ❌ MAUVAIS : Créer un guard dans une boucle (overhead inutile)
void BadLoopLocking(NkMutex& mutex, const std::vector<int>& items)
{
	for (int item : items) {
		NkLockGuard lock(mutex);  // Lock/Unlock à chaque itération !
		ProcessItem(item);
	}  // Très coûteux si beaucoup d'itérations
}

// ✅ BON : Verrouiller une fois pour toute la boucle si possible
void GoodLoopLocking(NkMutex& mutex, const std::vector<int>& items)
{
	NkLockGuard lock(mutex);  // Lock une seule fois
	for (int item : items) {
		ProcessItem(item);  // Toute la boucle dans la section critique
	}
	// Plus efficace, mais attention à ne pas bloquer trop longtemps
}

// ✅ ALTERNATIVE : Granularité fine si ProcessItem est long
void BalancedLoopLocking(NkMutex& mutex, const std::vector<int>& items)
{
	for (int item : items) {
		{
			NkLockGuard lock(mutex);  // Scope court pour accès partagé
			SharedData& data = GetSharedData();
			data.Update(item);
		}  // Libération immédiate
		ProcessItem(item);  // Travail long hors section critique
	}
}

// ---------------------------------------------------------------------
// Exemple 10 : Bonnes pratiques et anti-patterns récapitulatifs
// ---------------------------------------------------------------------
// ✅ BON : Nommer le guard pour clarté et debugging
void ClearNaming(NkMutex& mutex)
{
	NkLockGuard dataLock(mutex);  // Nom explicite : "dataLock"
	UpdateData();
}

// ❌ MAUVAIS : Variable sans nom ou nom générique
void UnclearNaming(NkMutex& mutex)
{
	NkLockGuard _(mutex);  // ❌ Nom "_" peu explicite
	UpdateData();
}

// ✅ BON : Scope minimal pour réduire le temps de lock
void MinimalScope(NkMutex& mutex)
{
	{
		NkLockGuard lock(mutex);
		criticalValue = ComputeCriticalValue();
	}  // Libération immédiate
	UseNonCriticalValue(criticalValue);  // Hors section critique
}

// ❌ MAUVAIS : Scope trop large (bloque inutilement)
void ExcessiveScope(NkMutex& mutex)
{
	NkLockGuard lock(mutex);
	criticalValue = ComputeCriticalValue();
	UseNonCriticalValue(criticalValue);  // ❌ Lock maintenu inutilement
}

// ✅ BON : Utiliser l'alias NkLockGuard pour NkMutex (plus lisible)
void PreferAlias(NkMutex& mutex)
{
	NkLockGuard lock(mutex);  // ✅ Clair et concis
}

// ❌ MAUVAIS : Qualification complète inutile pour le cas courant
void VerboseUsage(NkMutex& mutex)
{
	nkentseu::threading::NkScopedLock<NkMutex> lock(mutex);  // ❌ Trop verbeux
}

// ✅ BON : Template générique quand le type de mutex est paramétrique
template<typename MutexType>
void GenericFunction(MutexType& mutex)
{
	NkScopedLock<MutexType> lock(mutex);  // ✅ Adaptatif au type
}
```
