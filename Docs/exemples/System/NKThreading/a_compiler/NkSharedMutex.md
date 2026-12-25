<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkSharedMutex.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkSharedMutex.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../verrou_partage.cpp`** (sortie vérifiée par `../verrou_partage.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkSharedLock` et `NkUniqueLock` sont des alias de `NkReadLock` et `NkWriteLock` (NkReaderWriterLock.h) : ils n'ont
  que le constructeur et le destructeur. Il n'y a NI `Unlock()` (exemple 2), NI constructeur de déplacement
  (exemple 6), NI `AdoptLockTag` (exemple 7), NI constructeur par défaut ni `TryLockFor(garde, délai)` (exemple 5) :
  l'exemple compilé n'utilise que ce qui existe (`LockRead`, `TryLockRead`, `UnlockRead`, `LockWrite`,
  `TryLockWrite`, `UnlockWrite`, sans délai) et lit puis écrit en deux portées pour l'« upgrade » ;
- exemple 4 : la politique de NkReaderWriterLock n'est PAS « lecture préférentielle » : dès qu'un écrivain attend,
  les nouveaux lecteurs sont bloqués (prévention de la famine des écrivains, mesuré : `TryLockRead` échoue pendant
  qu'un écrivain attend) ; il n'y a pas de « paramètres de politique » ;
- exemple 8 : `HasReaders`, `GetReaderCount`, `HasWriter` n'existent pas dans l'interface ;
- exemple 9 : `Optional` et `nullopt` n'existent pas dans le code Nkentseu ; `std::map`, `std::unordered_map`,
  `std::string`, `std::move`, `std::is_same_v`, `<type_traits>`, `gtest` : la bibliothèque standard n'entre pas dans le
  code Nkentseu ; `NkVector`, `NkString`, `traits::NkIsSame` à la place ;
- exemple 12 : `NKENTSEU_DISABLE_LEGACY_ALIASES` et `NKENTSEU_WARN_ON_LEGACY_THREADING` n'existent pas dans le code,
  `docs/migration-threading.md` et `scripts/migrate_threading_aliases.py` non plus ; les avantages « métriques et
  instrumentation natives », « politiques configurables » ne sont pas dans l'interface ; exemple 10 : CMake (écarté) ;
- `using namespace nkentseu;` et `using namespace nkentseu::threading;` ensemble rendent les noms ambigus (les alias
  de `nkentseu::` désignent les mêmes types) : l'exemple garde `threading` et importe les noms de `nkentseu` un à un.

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Usage basique avec NkSharedMutex (lecture/écriture)
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>
using namespace nkentseu::threading;

NkSharedMutex dataMutex;
std::map<std::string, int> sharedData;

// Lecture concurrente : multiple threads peuvent lire simultanément
int LookupValue(const std::string& key)
{
	NkSharedLock lock(dataMutex);  // Verrouillage partagé (lecture)
	auto it = sharedData.find(key);
	return (it != sharedData.end()) ? it->second : -1;
	// Déverrouillage automatique à la sortie de portée
}

// Écriture exclusive : un seul thread peut modifier à la fois
void UpdateValue(const std::string& key, int value)
{
	NkUniqueLock lock(dataMutex);  // Verrouillage exclusif (écriture)
	sharedData[key] = value;
	// Déverrouillage automatique à la sortie de portée
}

// ---------------------------------------------------------------------
// Exemple 2 : Pattern copy-on-write avec upgrade de lock
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

class CachedConfig {
public:
	std::string GetValue(const std::string& key) const
	{
		NkSharedLock readLock(mMutex);  // Lecture partagée
		auto it = mCache.find(key);
		if (it != mCache.end()) {
			return it->second;  // Cache hit : retour rapide
		}

		// Cache miss : besoin d'écrire → upgrade vers write lock
		readLock.Unlock();  // Libérer le read lock avant d'acquérir write

		NkUniqueLock writeLock(mMutex);  // Verrouillage exclusif
		// Re-vérifier après acquisition (autre thread a pu écrire)
		it = mCache.find(key);
		if (it != mCache.end()) {
			return it->second;
		}

		// Calculer et insérer la nouvelle valeur
		std::string computed = ComputeExpensiveValue(key);
		mCache[key] = computed;
		return computed;
	}

private:
	mutable NkSharedMutex mMutex;
	mutable std::map<std::string, std::string> mCache;
};

// ---------------------------------------------------------------------
// Exemple 3 : Migration depuis std::shared_mutex (code legacy)
// ---------------------------------------------------------------------
// Avant (code utilisant la STL) :
// #include <shared_mutex>
// std::shared_mutex legacyMutex;
// std::shared_lock<std::shared_mutex> readLock(legacyMutex);
// std::unique_lock<std::shared_mutex> writeLock(legacyMutex);

// Après (migration vers NKThreading) :
#include <NKThreading/NkSharedMutex.h>
nkentseu::threading::NkSharedMutex nkMutex;  // Remplace std::shared_mutex
nkentseu::threading::NkSharedLock readLock(nkMutex);   // Remplace std::shared_lock
nkentseu::threading::NkUniqueLock writeLock(nkMutex);  // Remplace std::unique_lock

// Avantages de la migration :
// - Meilleures performances sur certaines plateformes (implémentation optimisée)
// - Garantie noexcept sur toutes les opérations
// - Intégration avec le reste de l'écosystème NK (logging, debugging, etc.)
// - Support uniforme multiplateforme sans dépendance à la STL

// ---------------------------------------------------------------------
// Exemple 4 : Lecture préférentielle vs écriture préférentielle
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

// NkReaderWriterLock (sous-jacent à NkSharedMutex) implémente
// une politique de lecture préférentielle par défaut :
// - Les nouveaux lecteurs peuvent acquérir même si des writers attendent
// - Évite la starvation des lecteurs dans les workloads read-heavy
//
// Pour un comportement écriture-préférentiel (si nécessaire) :
// → Utiliser directement NkReaderWriterLock avec paramètres de politique
// → Ou implémenter une file d'attente personnalisée côté application

void ReadHeavyWorkload()
{
	static NkSharedMutex mutex;

	// Thread lecteur (nombreux) :
	auto reader = []() {
		while (running) {
			NkSharedLock lock(mutex);  // Acquisition rapide si pas de writer actif
			ReadSharedData();
		}
	};

	// Thread writer (rare) :
	auto writer = []() {
		while (running) {
			NkUniqueLock lock(mutex);  // Attend que tous les readers terminent
			UpdateSharedData();
		}
	};
}

// ---------------------------------------------------------------------
// Exemple 5 : Timeout sur acquisition de lock
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

bool TryUpdateWithTimeout(NkSharedMutex& mutex, nk_uint32 timeoutMs)
{
	// NkUniqueLock (alias de NkWriteLock) supporte TryLockFor
	NkUniqueLock lock;
	if (!mutex.TryLockFor(lock, timeoutMs)) {
		// Timeout : fallback ou erreur
		LogWarning("Failed to acquire write lock within {}ms", timeoutMs);
		return false;
	}

	// Section critique protégée
	PerformUpdate();
	return true;
	// Déverrouillage automatique par destructeur
}

// ---------------------------------------------------------------------
// Exemple 6 : Transfert de propriété de lock (move semantics)
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

void ExtendedCriticalSection(NkSharedMutex& mutex)
{
	NkUniqueLock lock(mutex);  // Acquisition initiale

	if (NeedsExtendedProcessing()) {
		// Transférer le lock à une fonction externe
		ContinueProcessing(std::move(lock));  // 'lock' devient invalide ici
		return;
	}

	// Traitement standard...
}

void ContinueProcessing(NkUniqueLock&& lock)
{
	// 'lock' détient maintenant le mutex transféré
	PerformExtendedOperation();
	// Destruction automatique : Unlock() appelé à la sortie
}

// ---------------------------------------------------------------------
// Exemple 7 : Adoption de lock existant (deferred locking)
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

void ManualLockingPattern(NkSharedMutex& mutex)
{
	// Acquisition manuelle (pour logique complexe)
	mutex.LockShared();  // ou LockExclusive() pour écriture

	// Création d'un guard qui "adopte" le lock déjà acquis
	NkSharedLock guard(mutex, nkentseu::threading::AdoptLockTag{});

	// Maintenant RAII s'applique : déverrouillage automatique
	DoProtectedWork();
	// guard.Unlock() appelé automatiquement à la sortie
}

// ---------------------------------------------------------------------
// Exemple 8 : Bonnes pratiques et anti-patterns
// ---------------------------------------------------------------------
// ✅ BON : Utiliser NkSharedLock pour les lectures (concurrence maximale)
int SafeRead(NkSharedMutex& mutex, const Data& key)
{
	NkSharedLock lock(mutex);  // Multiple readers OK
	return Lookup(key);
}

// ❌ MAUVAIS : Utiliser NkUniqueLock pour une lecture (exclusion inutile)
int InefficientRead(NkSharedMutex& mutex, const Data& key)
{
	NkUniqueLock lock(mutex);  // ❌ Bloque tous les autres readers !
	return Lookup(key);
}

// ✅ BON : Minimiser la durée des write locks
void EfficientWrite(NkSharedMutex& mutex)
{
	// Pré-calculer hors section critique
	auto newData = ExpensiveComputation();

	{
		NkUniqueLock lock(mutex);  // Scope minimal pour write lock
		ApplyUpdate(newData);      // Opération rapide protégée
	}  // Libération immédiate

	ContinueWithUnprotectedWork();  // Hors section critique
}

// ❌ MAUVAIS : Garder un write lock pendant un traitement long
void InefficientWrite(NkSharedMutex& mutex)
{
	NkUniqueLock lock(mutex);  // ❌ Lock acquis trop tôt
	auto newData = ExpensiveComputation();  // Lock maintenu inutilement !
	ApplyUpdate(newData);
}

// ✅ BON : Vérifier IsLocked() pour debugging (pas pour logique métier)
void DebugLockState(const NkSharedMutex& mutex)
{
	if (mutex.HasReaders()) {
		LogDebug("Mutex has {} active readers", mutex.GetReaderCount());
	}
	if (mutex.HasWriter()) {
		LogDebug("Mutex has active writer");
	}
}

// ❌ MAUVAIS : Utiliser GetCount() pour prendre des décisions de sync
void RiskyLogic(NkSharedMutex& mutex)
{
	if (mutex.GetReaderCount() == 0) {  // ❌ Valeur peut changer immédiatement !
		// Race condition : un reader peut acquérir entre le check et l'action
		PerformExclusiveAction();
	}
}

// ---------------------------------------------------------------------
// Exemple 9 : Intégration avec conteneurs thread-safe
// ---------------------------------------------------------------------
#include <NKThreading/NkSharedMutex.h>

template<typename Key, typename Value>
class ConcurrentMap {
public:
	Optional<Value> Get(const Key& key) const
	{
		NkSharedLock lock(mMutex);  // Lecture partagée
		auto it = mMap.find(key);
		return (it != mMap.end()) ? Optional<Value>(it->second) : nullopt;
	}

	bool Insert(const Key& key, const Value& value)
	{
		NkUniqueLock lock(mMutex);  // Écriture exclusive
		return mMap.emplace(key, value).second;
	}

	size_t Size() const
	{
		NkSharedLock lock(mMutex);
		return mMap.size();
	}

private:
	mutable NkSharedMutex mMutex;
	std::unordered_map<Key, Value> mMap;
};

// ---------------------------------------------------------------------
// Exemple 10 : Configuration CMake pour migration progressive
// ---------------------------------------------------------------------
# CMakeLists.txt - Gestion des aliases legacy

# Option pour activer/désactiver les warnings de dépréciation
option(NKENTSEU_WARN_ON_LEGACY_THREADING
	   "Emit warnings when using nkentseu namespace"
	   ON)

if(NKENTSEU_WARN_ON_LEGACY_THREADING)
	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		target_compile_options(your_target PRIVATE
			-Wdeprecated-declarations
		)
	endif()
	if(MSVC)
		target_compile_options(your_target PRIVATE
			/wd4996
		)
	endif()
endif()

# Macro pour tracer l'usage legacy dans le code
target_compile_definitions(your_target PRIVATE
	NKENTSEU_LEGACY_SHARED_MUTEX_USED
)

# Guide de migration dans les commentaires du code :
// AVANT : #include <NKThreading/NkSharedMutex.h> + using namespace nkentseu;
// APRÈS : #include <NKThreading/NkSharedMutex.h> + using namespace nkentseu::threading;

// ---------------------------------------------------------------------
// Exemple 11 : Testing de compatibilité des aliases
// ---------------------------------------------------------------------
#include <gtest/gtest.h>
#include <NKThreading/NkSharedMutex.h>
#include <type_traits>

TEST(SharedMutexAliasTest, TypeEquivalence)
{
	// Vérifie que les aliases pointent vers les types cibles
	static_assert(std::is_same_v<
		nkentseu::threading::NkSharedMutex,
		nkentseu::threading::NkReaderWriterLock
	>, "NkSharedMutex doit être alias de NkReaderWriterLock");

	static_assert(std::is_same_v<
		nkentseu::threading::NkSharedLock,
		nkentseu::threading::NkReadLock
	>, "NkSharedLock doit être alias de NkReadLock");

	static_assert(std::is_same_v<
		nkentseu::threading::NkUniqueLock,
		nkentseu::threading::NkWriteLock
	>, "NkUniqueLock doit être alias de NkWriteLock");
}

TEST(SharedMutexAliasTest, LegacyCompatibility)
{
	// Vérifie que les aliases legacy fonctionnent aussi
	static_assert(std::is_same_v<
		nkentseu::NkSharedMutex,
		nkentseu::threading::NkSharedMutex
	>, "Legacy alias doit pointer vers moderne");

	// Test fonctionnel : les deux namespaces sont interchangeables
	nkentseu::NkSharedMutex legacyMutex;
	nkentseu::threading::NkSharedLock readLock(legacyMutex);  // OK
}

// ---------------------------------------------------------------------
// Exemple 12 : Documentation de migration pour les utilisateurs
// ---------------------------------------------------------------------
/\*
============================================================================
GUIDE DE MIGRATION : NkSharedMutex Aliases
============================================================================

Contexte :
----------
Les aliases NkSharedMutex/NkSharedLock/NkUniqueLock ont été introduits
pour faciliter la migration depuis std::shared_mutex et fournir une API
familière tout en utilisant l'implémentation optimisée NkReaderWriterLock.

Impact :
--------
- Code legacy nkentseu : continue via aliases de compatibilité
- Nouveau code : utiliser directement nkentseu::threading
- Warning optionnel : configurable via NKENTSEU_WARN_ON_LEGACY_THREADING

Étapes de migration :
---------------------
1. Remplacer les includes si nécessaire :
   // Aucun changement requis : NkSharedMutex.h inclut déjà l'implémentation

2. Mettre à jour les using namespace :
   AVANT : using namespace nkentseu;
   APRÈS : using namespace nkentseu::threading;

3. Ou utiliser des qualifications complètes :
   AVANT : entseu::NkSharedMutex
   APRÈS : threading::NkSharedMutex

4. Tester la compilation et les tests de concurrence

5. [Optionnel] Désactiver les aliases legacy une fois la migration complète :
   add_definitions(-DNKENTSEU_DISABLE_LEGACY_ALIASES)

Avantages de l'implémentation NK vs std::shared_mutex :
-------------------------------------------------------
✓ Garantie noexcept sur toutes les opérations publiques
✓ Meilleure intégration avec le logging/debugging NK
✓ Comportement uniforme multiplateforme (pas de dépendance STL)
✓ Politiques de scheduling configurables (lecture/écriture préférentielle)
✓ Métriques et instrumentation natives pour le profiling

Support :
---------
- Voir : docs/migration-threading.md pour le guide complet
- Outil : scripts/migrate_threading_aliases.py pour l'automatisation
- Help  : ouvrir un ticket si problème de migration

Calendrier :
------------
- v2.x : Aliases disponibles avec warnings optionnels
- v3.0 : Aliases legacy marqués deprecated (warnings par défaut)
- v4.0 : Aliases legacy supprimés (breaking change planifié)

============================================================================
*/
```
