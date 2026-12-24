// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKECS/NKECS.h
// =============================================================================
// Point d'entrée unique pour le moteur ECS (Entity-Component-System) de Nkentseu.
// Ce fichier inclut tous les composants, systèmes et utilitaires de base de l'ECS.
// Les projets utilisant l'ECS peuvent simplement inclure ce fichier pour accéder à l'ensemble des fonctionnalités de
// l'ECS.
// =============================================================================
// Note : pour les projets qui souhaitent une compilation plus rapide, il est possible d'inclure uniquement les
// sous-modules nécessaires
// =============================================================================
#pragma once

/**
 * @file NKECS.h
 * @defgroup ECSModule Module NKECS
 * @brief Le moteur entités-composants-systèmes : entités, composants rangés par archétypes, requêtes, systèmes
 *        ordonnancés, événements, hiérarchie et sérialisation.
 * @ingroup FrameworkModules
 * @note Cet en-tête inclut tout le module ; chaque sous-dossier peut aussi s'inclure seul. Référence longue :
 *       Docs/reference/fr/NKECS/.
 */

/**
 * @defgroup ECSCore Cœur
 * @brief Types de base (NkEntityId, numéros, constantes) et registre des types de composants.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSStorage Stockage
 * @brief Pools de composants, archétypes, table des entités et graphe des archétypes.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSWorld Monde
 * @brief NkWorld, ses constructeurs d'entités, ses tampons de commandes et son bus d'événements.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSQuery Requêtes
 * @brief Parcours des entités qui portent une combinaison de composants.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSSystems Systèmes
 * @brief Systèmes, leurs descriptions et l'ordonnanceur qui les joue par phases.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSHierarchy Hiérarchie
 * @brief Liens parent-enfants entre entités.
 * @ingroup ECSModule
 */

/**
 * @defgroup ECSReflection Réflexion et sérialisation
 * @brief Pont vers NKReflection, sérialisation des composants, des entités et du monde.
 * @ingroup ECSModule
 */

// =============================================================================
// 1. Définitions fondamentales et utilitaires
// =============================================================================
#include "NkECSDefines.h" // Macros, constantes et types de base (kMaxComponentTypes, etc.)

// =============================================================================
// 2. Cœur du moteur ECS (gestion des types, stockage, archétypes)
// =============================================================================
#include "Core/NkTypeRegistry.h"	  // Registre global des types de composants
#include "Storage/NkComponentPool.h"  // Stockage dense des données de composants
#include "Storage/NkArchetype.h"	  // Définition des archétypes (combinaisons de composants)
#include "Storage/NkArchetypeGraph.h" // Graphe de transition entre archétypes

// =============================================================================
// 3. Systèmes et exécution
// =============================================================================
#include "System/NkSystem.h"	// Interface de base pour les systèmes ECS
#include "System/NkScheduler.h" // Ordonnanceur pour l'exécution des systèmes

// =============================================================================
// 4. Monde, Scène et Interrogation
// =============================================================================
#include "World/NkWorld.h" // Conteneur principal des entités et systèmes
// NkScene/NkSceneGraph are part of Nkentseu layer, not NKECS core
#include "Query/NkQuery.h" // Mécanisme d'interrogation des entités par composants

// =============================================================================
// 5. Communication et Événements
// =============================================================================
#include "Events/NkGameplayEventBus.h" // Bus d'événements gameplay

// =============================================================================
// 6. Réflexion et Sérialisation
// =============================================================================
#include "Reflect/NkReflect.h" // Introspection des composants pour éditeur/sérialisation

// =============================================================================
// Vérifications de compilation statiques
// =============================================================================
// S'assure que l'identifiant d'entité tient bien sur 64 bits (pratique pour le packing)
static_assert(sizeof(nkentseu::ecs::NkEntityId) == 8,
			  "NkEntityId doit occuper 8 octets (64 bits) pour assurer l'unicité et les flags.");

// Vérifie que le masque de composants est assez grand pour représenter tous les types possibles
static_assert(sizeof(nkentseu::ecs::NkComponentMask) == nkentseu::ecs::kMaxComponentTypes / 8,
			  "La taille du masque de composants ne correspond pas à kMaxComponentTypes.");

// =============================================================================
// Alias de commodité dans le namespace nkentseu (si les macros ne sont pas désactivées)
// =============================================================================
#ifndef NK_ECS_NO_ALIASES
namespace nkentseu {
	// --- Types fondamentaux de l'ECS ---
	/**
	 * @brief Raccourci de ecs::NkEntityId : l'identifiant d'une entité (index et génération).
	 */
	using NkEntityId = ecs::NkEntityId;			  // Identifiant unique d'une entité
	/**
	 * @brief Raccourci de ecs::NkComponentId : le numéro d'un type de composant dans le registre.
	 */
	using NkComponentId = ecs::NkComponentId;	  // Identifiant unique d'un type de composant
	/**
	 * @brief Raccourci de ecs::NkComponentMask : un bit par type de composant présent.
	 */
	using NkComponentMask = ecs::NkComponentMask; // Masque de bits représentant un ensemble de composants

	// --- Conteneurs principaux ---
	/**
	 * @brief Raccourci de ecs::NkWorld : le monde qui possède les entités et leurs composants.
	 */
	using NkWorld = ecs::NkWorld; // Le monde ECS global
	// NkScene/NkSceneGraph: Defined in Nkentseu (engine layer), not NKECS

	// --- Gestion des systèmes ---
	/**
	 * @brief Raccourci de ecs::NkSystem : la classe de base d'un système.
	 */
	using NkSystem = ecs::NkSystem;			  // Système de base
	/**
	 * @brief Raccourci de ecs::NkSystemDesc : la description d'un système (nom, groupe, priorité, accès).
	 */
	using NkSystemDesc = ecs::NkSystemDesc;	  // Descripteur pour la configuration d'un système
	/**
	 * @brief Raccourci de ecs::NkSystemGroup : la phase de l'image où un système tourne (PreUpdate, Update...).
	 */
	using NkSystemGroup = ecs::NkSystemGroup; // Phase de l'image où tourne un système
	/**
	 * @brief Raccourci de ecs::NkScheduler : l'ordonnanceur qui fait tourner les systèmes groupe par groupe.
	 */
	using NkScheduler = ecs::NkScheduler;	  // Ordonnanceur gérant les dépendances entre systèmes

	// --- Communication et utilitaires ---
	/**
	 * @brief Raccourci de ecs::NkGameplayEventBus : le bus des événements de jeu.
	 */
	using NkGameplayEventBus = ecs::NkGameplayEventBus; // Bus d'événements gameplay
	/**
	 * @brief Raccourci de ecs::NkTypeRegistry : le registre des métadonnées de chaque type de composant.
	 */
	using NkTypeRegistry = ecs::NkTypeRegistry;			// Registre de métadonnées des composants

	// --- Fonction utilitaire pour obtenir l'ID d'un type de composant ---
	/**
	 * @brief Le numéro de composant du type T, enregistré au premier appel ; relaie ecs::NkIdOf<T>().
	 * @tparam T Type du composant.
	 * @return L'identifiant de T dans le registre global (le même à chaque appel).
	 */
	template <typename T> NkComponentId NkIdOf() noexcept {
		// Délégation à la fonction interne de l'ECS
		return ecs::NkIdOf<T>();
	}

} // namespace nkentseu
#endif // NK_ECS_NO_ALIASES

// =============================================================================
// 15. Extensions de Scripting (optionnelles - décommenter si besoin)
// =============================================================================
// Ces inclusions requièrent les dépendances Python ou Mono/.NET.
// Décommentez la ligne correspondante après avoir intégré la bibliothèque.
//
// #include "Scripting/Python/NkScriptPython.h"   // Intégration Python
// #include "Scripting/CSharp/NkScriptCSharp.h"   // Intégration C# (Mono)

// =============================================================================
// EXEMPLES D'UTILISATION DE NKECS.H
// =============================================================================
//
// Ce fichier est le point d'entrée unique de la bibliothèque. Il suffit de
// l'inclure pour avoir accès à l'intégralité de l'ECS.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Création d'un monde et d'une entité simple
// -----------------------------------------------------------------------------
/*
	#include "NKECS/NKECS.h"

	int main() {
		// Création d'un monde ECS.
		nkentseu::NkWorld world;

		// Création d'une entité avec un composant Transform.
		nkentseu::NkEntityId entity = world.CreateEntity();
		world.AddComponent<nkentseu::NkTransform>(entity, {.position = {0,0,0}});

		// Ajout d'un tag.
		world.AddComponent<nkentseu::NkTag>(entity, {"Player"});

		// Exécution des systèmes.
		nkentseu::NkScheduler scheduler;
		scheduler.AddSystem([](nkentseu::NkWorld& w) {
			// Itération sur toutes les entités ayant Transform et Tag.
			w.ForEach<nkentseu::NkTransform, nkentseu::NkTag>(
				[](nkentseu::NkEntityId id, nkentseu::NkTransform& t, nkentseu::NkTag& tag) {
					// Logique de mise à jour...
				});
		});
		scheduler.Run(world);

		return 0;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Utilisation des alias et de la fonction NkIdOf
// -----------------------------------------------------------------------------
/*
	#include "NKECS/NKECS.h"

	struct Health { float value; };
	struct Mana   { float value; };

	// Enregistrement manuel des composants (si on n'utilise pas NK_COMPONENT).
	namespace nkentseu::ecs {
		template<> NkComponentId NkIdOf<Health>() { return NkTypeRegistry::Global().IdOf<Health>(); }
		template<> NkComponentId NkIdOf<Mana>()   { return NkTypeRegistry::Global().IdOf<Mana>(); }
	}

	void ExampleAliases() {
		using namespace nkentseu; // grâce aux alias dans nkentseu::

		NkWorld world;
		NkEntityId e = world.CreateEntity();

		// Ajout de composants avec les types aliasés.
		world.AddComponent<Health>(e, {100.0f});
		world.AddComponent<Mana>(e,   {50.0f});

		// Récupération d'un ID de composant.
		NkComponentId healthId = NkIdOf<Health>();
		NkComponentId manaId   = NkIdOf<Mana>();
	}
*/

// =============================================================================