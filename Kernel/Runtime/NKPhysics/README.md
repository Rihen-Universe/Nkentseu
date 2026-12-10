# NKPhysics

**Dynamique du corps rigide 2D + 3D** pour Nkentseu — **zéro-STL**, posée sur
**NKCollision**. Bibliothèque de simulation **pure** (manipule des *bodies*, pas
d'entités ECS). Namespace `nkentseu::physics`.

> État : **livré et enregistré** dans `Nkentseu.jenga` (vérifié le 11/12/2026 : `include("Kernel/Runtime/NKPhysics/NKPhysics.jenga")`).
> Moteur de corps rigides complet, jalons M0 à M13 (contacts, frottement, sommeil, articulations, ragdoll actif,
> CCD, requêtes), plus des briques posées par-dessus : tissu et vêtements (`NkCloth`, `NkGarment`, `NkMannequin`),
> particules 2D (`NkParticules2D*`), champ de distance du corps (`NkBodySDF`), surface de route
> (`NkRoadSurface`) et véhicule (`NkVehicle`, `NkVehicleSpec`). Onze bancs sous `tests/`. Environ 9 700 lignes de `.cpp`
> et 3 700 de `.h`. Voir [ROADMAP.md](ROADMAP.md) pour les jalons et leurs preuves.

## Place dans l'architecture

```
            Noge  (GameObject/Actor + NkRigidBodyComponent/NkColliderComponent)  <-- intégration ECS ICI
              │            (pont : Transform ECS  <->  body NKPhysics/NKCollision)
   ┌──────────┴───────────┐
NKPhysics  ───utilise──►  NKCollision        (deux libs de simulation pures, sans ECS)
   │                          │
   └──────────┬───────────────┘
        NKMath · NKContainers · NKMemory · NKLogger · NKCore · NKPlatform
```

- **NKCollision** répond à « *qui se touche, où, de combien ?* » (manifolds).
- **NKPhysics** répond à « *comment ça bouge en réaction ?* » (vitesses, impulses, repos).
- **NKECS** reste l'ECS générique bas niveau ; **Noge** crée les composants gameplay et
  fait le pont avec ces deux modules.

## Structure

```
NKPhysics/
  ROADMAP.md                 # jalons M0..M10 (format hybride)
  README.md                  # ce fichier
  NKPhysics.jenga            # module staticlib (dep NKCollision), enregistré dans Nkentseu.jenga
  src/NKPhysics/
    NKPhysics.h              # umbrella
    NkPhysicsTypes.h         # NkBodyType, flags, ids, NkPhysicsConfig
    NkPhysicsMaterial.h      # densité, friction, restitution + combinaison
    NkRigidBody.h            # masse/inertie, vitesses, état (données)
    NkPhysicsWorld.h         # monde : CreateBody/DestroyBody/Step + requêtes (spec)
    NkIntegrator.h           # intégration semi-implicite (spec)
    NkContactSolver.h        # solveur d'impulses séquentiel + warm-start (spec)
  tests/                     # self-tests par jalon (à venir)
```

## Esquisse d'usage (cible M2)

```cpp
#include "NKPhysics/NKPhysics.h"
using namespace nkentseu::physics;

NkPhysicsWorld world(NkPhysicsConfig{ /*gravity*/ {0,-9.81f,0} });

// sol statique
NkBodyDef ground; ground.type = NkBodyType::STATIC;
world.CreateBody(ground, collision::NkShape::Box3D({0,-1,0}, {50,1,50}));

// caisse dynamique qui va tomber et reposer
NkBodyDef box; box.type = NkBodyType::DYNAMIC; box.material.restitution = 0.2f;
NkBodyId id = world.CreateBody(box, collision::NkShape::Box3D({0,5,0}, {0.5f,0.5f,0.5f}));

for (int i = 0; i < 300; ++i) world.Step(1.f/60.f);   // ~5 s
NkVec3f rest = world.GetBody(id)->position;            // ~ posée sur le sol
```

## Conception

Voir la section « Principes » de [ROADMAP.md](ROADMAP.md) : zéro-STL, ECS-free,
inspiration Box2D/Bullet *puis amélioration*, 2D **et** 3D, testé par vague.

---

**Historique.** Le texte d'origine (juin 2026) disait « scaffold (structure + specs) » ; les en-têtes marqués « (spec) » dans l'arbre ci-dessus sont aujourd'hui implémentés.

Mis à jour le 11/12/2026 d'après le code (liste de `src/NKPhysics/`, `tests/`, ROADMAP). L'arbre « Structure » ne liste pas tous les fichiers : lire `src/NKPhysics/`.
