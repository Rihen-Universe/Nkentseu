<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkPromise.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKThreading/src/NKThreading/NkPromise.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

**Compilés le 25/12/2026 : `../promesse_alias.cpp`** (sortie vérifiée par `../promesse_alias.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `std::thread`, `std::string`, `std::is_same_v`, `std::move`, `<type_traits>` : la bibliothèque standard n'entre
  pas dans le code Nkentseu ; `NkThread`, `NkString`, `traits::NkIsSame`, `traits::NkMove` à la place ;
- les macros `NKENTSEU_DISABLE_LEGACY_ALIASES` et `NKENTSEU_WARN_ON_LEGACY_USAGE` n'existent PAS dans le code :
  les alias de `NkPromise.h` sont inconditionnels et sans avertissement de dépréciation (cherché dans tout
  `Kernel`). Dans l'exemple 3, `NKENTSEU_USE_LEGACY_ASYNC` est un macro du projet client, défini par le fragment
  lui-même ; l'exemple le compile tel quel, sans rien promettre du côté de NKThreading ;
- exemples 6, 7 et 10 ne sont pas du code C++ (CMake, pseudo-code d'un script, texte du guide) et ne se compilent
  pas ; `docs/migration-async.md` et `scripts/migrate_async_namespace.py`, cités par le guide, n'existent pas ;
  l'exemple 6 cite aussi `NKENTSEU_WARN_ON_LEGACY_USAGE` (absent) et CMake (NKThreading se construit par Jenga) ;
  « entseu::NkPromise » de l'étape 4 du guide est une coquille pour `nkentseu::NkPromise` ;
- exemple 8 : `template<typename T> using NkPromise = ...;` est un schéma, pas du code ; le vrai alias est dans
  `NkPromise.h` : `template <typename T> using NkPromise = ::nkentseu::threading::NkPromise<T>;` ;
- exemple 9 : `gtest` et `EXPECT_TRUE` n'existent pas dans le code Nkentseu ; les deux vérifications deviennent des
  `static_assert` et un contrôle affiché ; `using NkThread` : le type est dans `nkentseu::threading`, pas
  dans `nkentseu` (`nkentseu::NkThread` n'existe pas, le compilateur le dit) ; `ModernPromise modern =
  std::move(legacy)` devient `traits::NkMove(ancienne)` (une `NkPromise` ne se copie pas).

```cpp fragment
// ---------------------------------------------------------------------
// Exemple 1 : Code legacy utilisant les anciens aliases
// ---------------------------------------------------------------------
// Ce code fonctionne toujours grâce aux alias de compatibilité,
// mais générera un warning de dépréciation si configuré.

#include <NKThreading/NkPromise.h>  // Inclut les aliases legacy
using namespace nkentseu;    // Ancien namespace (déprécié)

void LegacyFunction()
{
	NkPromise<int> promise;          // Résolu vers threading::NkPromise<int>
	NkFuture<int> future = promise.GetFuture();

	std::thread worker([&promise]() {
		promise.SetValue(42);
	});

	int result = future.Get();
	worker.join();
}

// ---------------------------------------------------------------------
// Exemple 2 : Nouveau code recommandé (sans alias)
// ---------------------------------------------------------------------
// Code moderne utilisant directement le namespace cible.

#include <NKThreading/NkFuture.h>    // Header principal recommandé
using namespace nkentseu::threading; // Nouveau namespace (recommandé)

void ModernFunction()
{
	NkPromise<std::string> promise;  // Usage direct, pas d'alias
	NkFuture<std::string> future = promise.GetFuture();

	std::thread worker([&promise]() {
		promise.SetValue("Hello, World!");
	});

	std::string result = future.Get();
	worker.join();
}

// ---------------------------------------------------------------------
// Exemple 3 : Migration progressive dans un projet existant
// ---------------------------------------------------------------------
// Stratégie pour migrer un codebase sans breaking change.

// Étape 1 : Ajouter un macro de contrôle de migration
// Dans un header commun du projet :
#ifndef NKENTSEU_DISABLE_LEGACY_ALIASES
	#define NKENTSEU_USE_LEGACY_ASYNC 1
#endif

// Étape 2 : Utiliser un namespace alias conditionnel dans le code client
#if NKENTSEU_USE_LEGACY_ASYNC
	namespace async = nkentseu;   // Legacy pendant la transition
#else
	namespace async = nkentseu::threading;  // Moderne après migration
#endif

// Étape 3 : Code agnostique au namespace réel
void AgnosticFunction()
{
	async::NkPromise<double> promise;  // Fonctionne dans les deux cas
	auto future = promise.GetFuture();
	// ... reste du code inchangé ...
}

// Étape 4 : Une fois toute la codebase migrée, désactiver les aliases
// Dans CMakeLists.txt ou config du projet :
// add_definitions(-DNKENTSEU_DISABLE_LEGACY_ALIASES)

// ---------------------------------------------------------------------
// Exemple 4 : Vérification de type pour debugging de migration
// ---------------------------------------------------------------------
// Utiliser static_assert pour s'assurer que les alias pointent bien
// vers les types cibles attendus pendant la phase de transition.

#include <NKThreading/NkPromise.h>
#include <NKThreading/NkFuture.h>
#include <type_traits>

static_assert(
	std::is_same_v<
		nkentseu::NkPromise<int>,
		nkentseu::threading::NkPromise<int>
	>,
	"Legacy alias NkPromise<int> doit pointer vers threading::NkPromise<int>"
);

static_assert(
	std::is_same_v<
		nkentseu::NkFuture<void>,
		nkentseu::threading::NkFuture<void>
	>,
	"Legacy alias NkFuture<void> doit pointer vers threading::NkFuture<void>"
);

// ---------------------------------------------------------------------
// Exemple 5 : Template générique fonctionnant avec les deux namespaces
// ---------------------------------------------------------------------
// Écrire du code template qui accepte les types des deux namespaces
// pour faciliter la transition progressive.

template<typename PromiseType>
void ProcessAsync(PromiseType&& promise, int value)
{
	// Fonctionne avec nkentseu::NkPromise<T>
	// ET avec nkentseu::threading::NkPromise<T>
	// grâce à l'interface commune et aux alias compatibles
	promise.SetValue(value);
}

// Usage avec legacy alias :
nkentseu::NkPromise<int> legacyPromise;
ProcessAsync(legacyPromise, 100);  // OK

// Usage avec type moderne :
nkentseu::threading::NkPromise<int> modernPromise;
ProcessAsync(modernPromise, 200);  // OK également

// ---------------------------------------------------------------------
// Exemple 6 : Configuration CMake pour gérer la dépréciation
// ---------------------------------------------------------------------
# CMakeLists.txt - Gestion des warnings de dépréciation

# Option pour activer/désactiver les warnings de migration
option(NKENTSEU_WARN_ON_LEGACY_USAGE
	   "Emit warnings when using legacy namespace aliases"
	   ON)

if(NKENTSEU_WARN_ON_LEGACY_USAGE)
	# GCC/Clang : warning personnalisé via pragma ou attribute
	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		target_compile_options(your_target PRIVATE
			-Wno-deprecated-declarations  # Si vous gérez la dépréciation manuellement
		)
	endif()

	# MSVC : warning level personnalisé
	if(MSVC)
		target_compile_options(your_target PRIVATE
			/wd4996  # Désactive warning C4996 si géré autrement
		)
	endif()
endif()

# Définir un macro pour marquer l'usage legacy dans le code
target_compile_definitions(your_target PRIVATE
	NKENTSEU_LEGACY_ASYNC_ALIAS_USED
)

// ---------------------------------------------------------------------
// Exemple 7 : Script de migration automatique (conceptuel)
// ---------------------------------------------------------------------
// Pseudo-code pour un outil de refactoring automatique.

/\*
# migrate_async_namespace.py --dry-run src/

Règles de remplacement :
1. nkentseu::NkPromise< → nkentseu::threading::NkPromise<
2. nkentseu::NkFuture<  → nkentseu::threading::NkFuture<
3. using namespace nkentseu; → using namespace nkentseu::threading;
4. #include <NKThreading/NkPromise.h> → #include <NKThreading/NkFuture.h>

Exclusions (ne pas modifier) :
- Commentaires contenant les anciens noms
- Strings littérales contenant les anciens noms
- Code dans des blocs #if NKENTSEU_USE_LEGACY_ASYNC

Exécution :
$ python migrate_async_namespace.py --apply src/ include/
[INFO] 42 fichiers analysés
[INFO] 156 occurrences remplacées
[INFO] 3 fichiers exclus (guard legacy)
[SUCCESS] Migration complète. Vérifiez manuellement avant commit.
*/

// ---------------------------------------------------------------------
// Exemple 8 : Bonnes pratiques pour la gestion des aliases legacy
// ---------------------------------------------------------------------
// ✅ BON : Documenter clairement la dépréciation
/// @deprecated Utiliser nkentseu::threading::NkPromise<T> à la place
template<typename T> using NkPromise = ...;

// ✅ BON : Fournir un chemin de migration clair dans la doc
// Voir guide/migration-async.md pour les étapes de transition

// ✅ BON : Permettre de désactiver les aliases via macro de build
#ifndef NKENTSEU_DISABLE_LEGACY_ALIASES
	// ... définitions des aliases ...
#endif

// ❌ MAUVAIS : Supprimer brutalement les aliases sans préavis
// Cela casse la compilation des projets dépendants sans avertissement

// ❌ MAUVAIS : Dupliquer le code au lieu d'utiliser des alias
// Cela augmente la maintenance et le risque d'incohérences

// ❌ MAUVAIS : Oublier de rediriger les spécialisations (ex: void)
// template<> using NkFuture<void> = ...;  // Nécessaire aussi !

// ---------------------------------------------------------------------
// Exemple 9 : Testing de compatibilité legacy
// ---------------------------------------------------------------------
// Tests unitaires pour vérifier que les aliases fonctionnent correctement.

#include <gtest/gtest.h>
#include <NKThreading/NkPromise.h>

TEST(LegacyAliasTest, NkPromiseTypeEquivalence)
{
	// Vérifie que l'alias legacy produit le même type que le target
	using LegacyPromise = nkentseu::NkPromise<int>;
	using ModernPromise = nkentseu::threading::NkPromise<int>;

	static_assert(std::is_same_v<LegacyPromise, ModernPromise>,
				  "Alias legacy doit être équivalent au type moderne");

	// Test fonctionnel : les deux doivent être utilisables interchangeably
	LegacyPromise legacy;
	ModernPromise modern = std::move(legacy);  // Move doit fonctionner
	EXPECT_TRUE(modern.GetFuture().IsReady() == false);
}

TEST(LegacyAliasTest, NkFutureVoidSpecialization)
{
	// Vérifie que la spécialisation void est également redirigée
	using LegacyFutureVoid = nkentseu::NkFuture<void>;
	using ModernFutureVoid = nkentseu::threading::NkFuture<void>;

	static_assert(std::is_same_v<LegacyFutureVoid, ModernFutureVoid>,
				  "Alias legacy void doit pointer vers la spécialisation moderne");
}

// ---------------------------------------------------------------------
// Exemple 10 : Documentation de migration pour les utilisateurs
// ---------------------------------------------------------------------
// (22/10/2026) ici s'ouvrait un second commentaire « slash etoile » DANS celui des exemples (l. 72) :
// avertissement -Wcomment chez quiconque incluait NKThreading.h. Le guide reste dans le meme commentaire.
============================================================================
GUIDE DE MIGRATION : nkentseu → nkentseu::threading
============================================================================

Contexte :
----------
Les primitives async (Future/Promise) ont été déplacées du namespace
nkentseu vers nkentseu::threading pour une meilleure organisation
et cohérence avec les autres modules de threading.

Impact :
--------
- Code existant : continue de fonctionner via aliases de compatibilité
- Nouveaux projets : doivent utiliser directement nkentseu::threading
- Warning optionnel : configurable via NKENTSEU_WARN_ON_LEGACY_USAGE

Étapes de migration :
---------------------
1. [Optionnel] Activer les warnings pour identifier les usages legacy :
   add_definitions(-DNKENTSEU_WARN_ON_LEGACY_USAGE)

2. Remplacer les includes :
   AVANT : #include <NKThreading/NkPromise.h>
   APRÈS : #include <NKThreading/NkFuture.h>

3. Mettre à jour les using namespace :
   AVANT : using namespace nkentseu;
   APRÈS : using namespace nkentseu::threading;

4. Ou utiliser des qualifications complètes :
   AVANT : entseu::NkPromise<T>
   APRÈS : threading::NkPromise<T>

5. Tester la compilation et l'exécution
6. [Optionnel] Désactiver les aliases legacy une fois la migration complète :
   add_definitions(-DNKENTSEU_DISABLE_LEGACY_ALIASES)

Support :
---------
- Voir : docs/migration-async.md pour le guide détaillé
- Outil : scripts/migrate_async_namespace.py pour l'automatisation
- Help  : ouvrir un ticket si problème de migration

Calendrier :
------------
- v2.x : Aliases disponibles avec warnings optionnels
- v3.0 : Aliases marqués comme deprecated (warnings par défaut)
- v4.0 : Aliases supprimés (breaking change)

============================================================================
```
