# NKPhysics : la dynamique des corps rigides 2D et 3D, et ce qui s'y couple

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref

NKPhysics fait BOUGER les corps : vitesses, impulsions, contacts, frottement, repos, articulations. Il pose sa
dynamique sur NKCollision, qui dit qui se touche, où et de combien. C'est une bibliothèque de simulation pure : elle
manipule des corps, pas des entités ECS (Noge fait le pont). Espace de noms `nkentseu::physics`, aucune STL.

État : livré et enregistré dans `Nkentseu.jenga` (`include("Kernel/Runtime/NKPhysics/NKPhysics.jenga")`). Moteur de
corps rigides complet, jalons M0 à M13 (contacts, frottement, sommeil, articulations, ragdoll actif, détection
continue, requêtes), plus des briques posées par-dessus : tissu et vêtements, particules 2D, champ de distance du
corps, surface de route et véhicule. Onze bancs sous `tests/`. Environ 9 700 lignes de `.cpp` et 6 100 de `.h`
(documentation comprise). Les jalons et leurs preuves : [ROADMAP.md](ROADMAP.md).

## Ce qu'il contient

Chaque en-tête porte sa documentation (`@brief`, `@param`, `@return`, `@note`) au-dessus de chaque symbole public,
relue contre le code ; le groupe Doxygen du module est `PhysicsModule`.

| Fichier | Rôle |
| --- | --- |
| `NKPhysics.jenga` | Le module, bibliothèque statique ; dépend de NKCollision. |
| `src/NKPhysics/NKPhysics.h` | L'en-tête unique : inclut les en-têtes publics, sauf `NkVehicle.h`, `NkVehicleSpec.h`, `NkRoadSurface.h` et `NkSpatialHash.h` (à inclure eux-mêmes). |
| `src/NKPhysics/NkPhysicsTypes.h` | Types de base : vecteurs, identifiant et nature d'un corps, drapeaux, réglages du monde. |
| `src/NKPhysics/NkPhysicsMaterial.h` | Matériau d'un corps (densité, frottement, restitution) et combinaison de deux matériaux. |
| `src/NKPhysics/NkRigidBody.h` | Corps rigide : description de création, état dynamique, forces, inertie, forme tirée de la pose. |
| `src/NKPhysics/NkIntegrator.h` | Intégration d'un corps sur un pas : forces vers vitesses, vitesses vers pose. |
| `src/NKPhysics/NkContactSolver.h` | Interface prévue d'un solveur de contacts, non branchée : `NkPhysicsWorld` résout lui-même. |
| `src/NKPhysics/NkJoint.h` | Articulations entre deux corps (distance, rotule, charnière, soudure). |
| `src/NKPhysics/NkPhysicsWorld.h` | Le monde : corps, articulations, pas fixe, requêtes, événements de contact, véhicules inscrits. |
| `src/NKPhysics/NkRagdoll.h` | Corps articulé construit depuis un squelette et des attributs physiques par os. |
| `src/NKPhysics/NkCloth.h` | Tissu XPBD sur le processeur : épingles, collisions avec des formes et avec le corps, vent, mouillage. |
| `src/NKPhysics/NkSpatialHash.h` | Voisinage de points 3D par hachage spatial (auto-collision du tissu). |
| `src/NKPhysics/NkMannequin.h` | Le corps d'un personnage vu par le tissu : rôles, capsules par os, point dans un maillage. |
| `src/NKPhysics/NkBodySDF.h` | Distance au corps skinné : champ de distance signé et distance exacte par particule. |
| `src/NKPhysics/NkGarment.h` | Vêtements procéduraux en panneaux cousus et épinglés aux os. |
| `src/NKPhysics/NkParticules2D.h` | Solveur unifié de particules 2D (corps mous, fluides, sable, cristaux, tissus, cordes), couplé aux rigides. |
| `src/NKPhysics/NkParticules2DFabrique.h` | Préréglages mesurés et géométries des corps de particules 2D. |
| `src/NKPhysics/NkRoadSurface.h` | La chaussée telle que la roue la sent : relief, eau, matières, route dégradée. |
| `src/NKPhysics/NkVehicle.h` | Véhicule à roues par rayons, avancé par le monde dans son sous-pas fixe. |
| `src/NKPhysics/NkVehicleSpec.h` | Fiche technique d'un véhicule et chaîne de traction. |
| `tests/` | Onze bancs : rigides 3D et 2D, tissu, vêtements, particules 2D (et leur jeu), eau, relief, route. |
| `ROADMAP.md` | Les jalons M0 à M13, leurs preuves et ce qui reste possible. |

Le texte long de la référence (pages `Docs/reference/fr/NKPhysics/`), l'exemple compilé (`Docs/exemples/Runtime/NKPhysics/`)
et l'anglais (`Docs/traductions/en/NKPhysics.json`) viennent APRÈS le renommage anglais du module : ils citent les
noms, et la clé d'une traduction dépend du symbole.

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

## Dépendances

Lues dans `NKPhysics.jenga` : NKPlatform, NKCore, NKMemory, NKMath, NKContainers, NKLogger, NKCollision.

## Esquisse d'usage

Fragment, non compilé (l'exemple compilé viendra après le renommage) :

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

## Ce que la lecture du code a appris (24/12/2026)

Écrit dans les blocs de documentation, à savoir avant de s'en servir :

- `NkJointType::PRISMATIC` est déclaré mais jamais créé ni résolu ; seuls les moteurs des charnières (REVOLUTE) sont
  résolus, même si un ragdoll en règle sur toutes ses articulations.
- `NkPhysicsConfig::positionIters` et `baumgarte`, `NkPhysicsMaterial::staticFriction` ne sont lus nulle part ;
  `NK_BODY_FIXED_ROT` n'est lu que par les particules 2D ; la combinaison MULTIPLY vaut a × b, sans racine.
- `DestroyJoint` décale les identifiants des articulations suivantes ; les pointeurs rendus par `GetBody` ne
  survivent pas à `CreateBody` ni à `DestroyBody`.
- Les événements de contact sont vidés à chaque sous-pas : un événement d'un sous-pas antérieur est perdu ;
  `BodyContacts` (forme NkVector) plafonne à 32 contacts.
- Particules 2D : une compaction (corps supprimé, gomme, chute hors du monde) change les INDEX de corps et de
  particules ; `ContactPartie` rend le rigide de la dernière particule en contact, pas du plus touché.

## Conception

Voir la section « Principes » de [ROADMAP.md](ROADMAP.md) : zéro-STL, ECS-free,
inspiration Box2D/Bullet *puis amélioration*, 2D **et** 3D, testé par vague.

---

**Historique.** Le texte d'origine (juin 2026) disait « scaffold (structure + specs) » et son arbre « Structure » ne
listait que sept en-têtes, marqués « (spec) » ; ils sont implémentés, et le tableau « Ce qu'il contient » les remplace
tous (24/12/2026, refonte de la documentation).

Mis à jour le 24/12/2026 d'après le code (liste de `src/NKPhysics/`, `tests/`, `NKPhysics.jenga`, `Nkentseu.jenga`).
