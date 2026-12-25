<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkFuture.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkFuture.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../futur_pool.cpp`** (sortie vérifiée par `../futur_pool.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `std::thread`, `std::string`, `std::move`, `std::forward`, `std::is_same_v`, `std::function`, `try/catch` : la
  bibliothèque standard et les exceptions n'entrent pas dans le code Nkentseu ; `NkThread`, `NkString`,
  `traits::NkMove`, des paramètres de modèle à la place ;
- exemples 2 et 9 : `NkThreadPool::Enqueue(tâche)` rend `void`, pas un `NkFuture` (`NkFuture<std::string> future =
  pool.Enqueue(...)` ne compile pas) ; l'exemple fabrique la promesse et le futur, et la tâche du pool écrit le
  résultat (la classe `LanceurDeTaches` de l'exemple 9 fait ce travail) ;
- exemple 3 : `CaptureCurrentException` n'existe pas ; `SetException` prend un `NkExceptionHandle` qui est un
  `void *` opaque, et le futur n'a AUCUN accesseur pour le relire : « check exception handle » n'a pas de
  contrepartie dans l'interface (voir le rapport du chantier : manque de l'API) ; l'exemple prouve seulement que le
  futur devient prêt. Le commentaire `/\* ... */` du fragment était une faute de frappe ;
- exemple 6 : `decltype(Func{}(T{}))` demande des types construisibles par défaut et un fil détaché : l'exemple écrit
  `Enchainer<T, TResultat, TSuite>` joué dans un `NkThread` joint ;
- `ExpensiveComputation`, `FetchDataFromNetwork`, `RiskyOperation`, `Consumer1`, `Consumer2`, `UseValue` et les
  autres noms non définis sont remplacés par de petits corps réels ; `AsyncTask` (exemple 9, jamais utilisée) est
  écartée.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Pattern async basique avec retour de valeur
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>
#include <NKThreading/NkThreadPool.h>
using namespace nkentseu::threading;

// Création d'un promise/future pair
NkPromise<int> promise;
NkFuture<int> future = promise.GetFuture();

// Thread producteur : calcule et définit le résultat
std::thread producer([&promise]() {
	int result = ExpensiveComputation();
	promise.SetValue(result);  // Notifie les consommateurs
});

// Thread consommateur : attend et récupère le résultat
std::thread consumer([&future]() {
	// Option 1 : attente bloquante
	int value = future.Get();

	// Option 2 : attente avec timeout
	// if (future.WaitFor(5000)) {
	//     int value = future.Get();
	// } else {
	//     HandleTimeout();
	// }
});

producer.join();
consumer.join();

// ---------------------------------------------------------------------
// Exemple 2 : Intégration avec NkThreadPool (cas d'usage principal)
// ---------------------------------------------------------------------
#include <NKThreading/NkThreadPool.h>

NkThreadPool pool(4);  // Pool avec 4 threads workers

// Soumission d'une tâche avec futur
NkFuture<std::string> future = pool.Enqueue([]() -> std::string {
	// Travail exécuté sur un thread du pool
	return FetchDataFromNetwork();
});

// Le thread submitter peut faire autre chose...
DoOtherWork();

// ...puis récupérer le résultat quand nécessaire
std::string data = future.Get();  // Bloque si pas encore prêt
ProcessData(data);

// ---------------------------------------------------------------------
// Exemple 3 : Gestion d'exceptions entre threads
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>

NkPromise<void> promise;
NkFuture<void> future = promise.GetFuture();

// Thread worker : capture et propage une erreur
std::thread worker([&promise]() {
	try {
		RiskyOperation();
		promise.SetValue();  // Succès : pas de valeur pour void
	} catch (...) {
		// Capture l'exception de manière opaque
		promise.SetException(CaptureCurrentException());
	}
});

// Thread principal : attend et vérifie le statut
future.Wait();
if (/\* check exception handle */) {
	HandleError();
}

// ---------------------------------------------------------------------
// Exemple 4 : Synchronisation de fin de tâche (void future)
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>

// Signal de completion pour une tâche de background
NkPromise<void> doneSignal;
NkFuture<void> doneFuture = doneSignal.GetFuture();

// Thread background
std::thread background([&doneSignal]() {
	PerformBackgroundTask();
	doneSignal.SetValue();  // Notifie la completion
});

// Thread principal : attend la fin sans valeur de retour
doneFuture.Wait();
// La tâche est terminée, on peut continuer
CleanupAfterBackground();

// ---------------------------------------------------------------------
// Exemple 5 : Multiple consumers sur le même futur
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>

NkPromise<int> promise;
NkFuture<int> future = promise.GetFuture();

// Plusieurs threads peuvent lire le même futur
std::thread reader1([&future]() {
	int val = future.Get();  // Bloque jusqu'à disponibilité
	UseValue(val);
});

std::thread reader2([&future]() {
	// IsReady permet du polling non-bloquant si nécessaire
	while (!future.IsReady()) {
		DoLightWork();
	}
	int val = future.Get();  // Ne bloque pas ici
	UseValue(val);
});

// Producteur : satisfait le futur une seule fois
promise.SetValue(42);  // Tous les readers sont notifiés

reader1.join();
reader2.join();

// ---------------------------------------------------------------------
// Exemple 6 : Chaînage de futures (pattern avancé)
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>

// Fonction utilitaire pour chaîner des opérations async
template<typename T, typename Func>
NkFuture<decltype(Func{}(T{}))> Then(
	NkFuture<T> input,
	Func&& continuation
) {
	using ResultType = decltype(Func{}(T{}));
	NkPromise<ResultType> promise;
	NkFuture<ResultType> output = promise.GetFuture();

	// Thread dédié pour exécuter la continuation
	std::thread([input = std::move(input),
				 promise = std::move(promise),
				 continuation = std::forward<Func>(continuation)]() mutable {
		input.Wait();  // Attend le résultat d'entrée
		try {
			ResultType result = continuation(input.Get());
			promise.SetValue(std::move(result));
		} catch (...) {
			promise.SetException(CaptureCurrentException());
		}
	}).detach();

	return output;
}

// Usage :
// auto finalFuture = Then(
//     pool.Enqueue(FetchUser),
//     [](User u) { return ProcessUser(u); }
// );
// auto result = finalFuture.Get();

// ---------------------------------------------------------------------
// Exemple 7 : Timeout avec fallback
// ---------------------------------------------------------------------
#include <NKThreading/NkFuture.h>

bool TryGetWithFallback(
	NkFuture<int>& future,
	int defaultValue,
	nk_uint32 timeoutMs,
	int& outValue
) {
	if (future.WaitFor(timeoutMs)) {
		outValue = future.Get();
		return true;  // Succès dans le délai
	}
	outValue = defaultValue;
	return false;  // Timeout : fallback utilisé
}

// Usage :
// int result;
// if (TryGetWithFallback(future, -1, 1000, result)) {
//     UseResult(result);
// } else {
//     UseFallback(-1);
// }

// ---------------------------------------------------------------------
// Exemple 8 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Toujours vérifier IsReady() avant Get() si non-bloquant requis
void NonBlockingCheck(NkFuture<int>& future)
{
	if (future.IsReady()) {
		int val = future.Get();  // Ne bloquera pas
		Process(val);
	}
}

// ❌ MAUVAIS : Appeler Get() sans savoir si c'est acceptable de bloquer
void RiskyGet(NkFuture<int>& future)
{
	int val = future.Get();  // Peut bloquer indéfiniment !
}

// ✅ BON : Utiliser WaitFor() avec timeout pour éviter les hangs
bool SafeGet(NkFuture<int>& future, int& out, nk_uint32 timeout)
{
	if (future.WaitFor(timeout)) {
		out = future.Get();
		return true;
	}
	return false;  // Gérer le timeout proprement
}

// ✅ BON : Déplacer les promises pour transférer la responsabilité
void TransferResponsibility(NkPromise<int>&& promise)
{
	// 'promise' est maintenant responsable de la satisfaction
	// L'appelant ne peut plus l'utiliser (move semantics)
	std::thread([p = std::move(promise)]() mutable {
		p.SetValue(ComputeResult());
	}).detach();
}

// ❌ MAUVAIS : Copier un promise (interdit par design)
// NkPromise<int> p1;
// NkPromise<int> p2 = p1;  // ❌ Compilation error : copy deleted

// ✅ BON : Partager un future entre multiple consumers
void BroadcastResult(NkFuture<int> future)
{
	// Le futur peut être copié : tous partagent le même état
	std::thread([f = future]() { Consumer1(f.Get()); }).detach();
	std::thread([f = future]() { Consumer2(f.Get()); }).detach();
	// Note : Get() peut être appelé multiple fois après IsReady()
}

// ---------------------------------------------------------------------
// Exemple 9 : Intégration avec système de tâches hiérarchique
// ---------------------------------------------------------------------
class AsyncTask {
public:
	virtual ~AsyncTask() = default;
	virtual void Execute() = 0;
};

class TaskRunner {
public:
	template<typename Func>
	NkFuture<decltype(Func{}())> Submit(Func&& func)
	{
		using ResultType = decltype(func());
		NkPromise<ResultType> promise;
		auto future = promise.GetFuture();

		mPool.Enqueue([func = std::forward<Func>(func),
					  promise = std::move(promise)]() mutable {
			try {
				if constexpr (std::is_same_v<ResultType, void>) {
					func();
					promise.SetValue();
				} else {
					promise.SetValue(func());
				}
			} catch (...) {
				promise.SetException(CaptureCurrentException());
			}
		});

		return future;
	}

private:
	NkThreadPool mPool;
};

// Usage :
// TaskRunner runner;
// auto future = runner.Submit([]() { return HeavyComputation(); });
// auto result = future.Get();
```
