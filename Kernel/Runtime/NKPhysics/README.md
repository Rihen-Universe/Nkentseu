# NKPhysics : la dynamique des corps rigides 2D et 3D, et ce qui s'y couple

> Les en-têtes sont entièrement documentés en français (30/12/2026).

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
| `src/NKPhysics/NkParticles2D.h` | Solveur unifié de particules 2D (corps mous, fluides, sable, cristaux, tissus, cordes), couplé aux rigides. |
| `src/NKPhysics/NkParticles2DFactory.h` | Préréglages mesurés et géométries des corps de particules 2D. |
| `src/NKPhysics/NkRoadSurface.h` | La chaussée telle que la roue la sent : relief, eau, matières, route dégradée. |
| `src/NKPhysics/NkVehicle.h` | Véhicule à roues par rayons, avancé par le monde dans son sous-pas fixe. |
| `src/NKPhysics/NkVehicleSpec.h` | Fiche technique d'un véhicule et chaîne de traction. |
| `tests/` | Onze bancs : rigides 3D et 2D, tissu, vêtements, particules 2D (et leur jeu), eau, relief, route. |
| `ROADMAP.md` | Les jalons M0 à M13, leurs preuves et ce qui reste possible. |

Après le renommage anglais (24/12/2026) : l'exemple compilé est `Docs/exemples/Runtime/NKPhysics/premiers_pas.cpp`
(sa sortie attendue à côté), et l'anglais des `@brief` est `Docs/traductions/en/NKPhysics.json`.

**Renommage anglais (24/12/2026).** Les noms suivent `CONVENTIONS_CODE.md`, et les valeurs d'énumération la forme
`NK_<Type>_<Mots>` (par exemple `NkBodyType::NK_BodyType_Static`, `NkJointType::NK_JointType_Revolute`). Les tables
rejouables sont dans `Tools/EnglishNaming/tables/` : `rename_NKPhysics.tsv` (les noms), `rename_NKPhysics_enum.tsv`
(les valeurs) et `files_NKPhysics.tsv` (les fichiers). Fichiers renommés : `NkParticules2D.h` devient
`NkParticles2D.h`, `NkParticules2DFabrique.h` devient `NkParticles2DFactory.h` (les deux anciens noms restent, le temps
de la transition, comme simples renvois), `NkParticules2DJeu.cpp` devient `NkParticles2DGame.cpp` ; bancs :
`test_particles2d`, `test_particles2d_game`, `test_water`, `test_water_coupling`, `test_rigid2d`, `test_road`.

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

## Exemple

L'exemple compilé `Docs/exemples/Runtime/NKPhysics/premiers_pas.cpp` montre une bille qui tombe et repose sur un sol
statique (le cas M1 de `tests/test_physics.cpp`), la combinaison du frottement et de la restitution de deux
matériaux, puis les matériaux des particules 2D ; sa sortie attendue est `premiers_pas.attendu`. L'essentiel :

```cpp
#include "NKPhysics/NKPhysics.h"
using namespace nkentseu;
using namespace nkentseu::physics;

NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
NkBodyDef sol;
sol.type = NkBodyType::NK_BodyType_Static;
world.CreateBody(sol, collision::NkShape::Box3D({0.f, 0.f, 0.f}, {10.f, 1.f, 10.f})); // dessus à y = 1
NkBodyDef bille;
bille.type = NkBodyType::NK_BodyType_Dynamic;
bille.position = {0.f, 5.f, 0.f};
const NkBodyId id = world.CreateBody(bille, collision::NkShape::Sphere({0.f, 5.f, 0.f}, 0.5f));
for (int32 i = 0; i < 240; ++i) {
    world.Step(1.f / 60.f); // 4 s : la bille repose, centre vers y = 1,5
}
```

L'ancienne esquisse de ce fichier (juin 2026), non compilée, est remplacée par cet exemple.

## Ce que la lecture du code a appris (24/12/2026)

Écrit dans les blocs de documentation, à savoir avant de s'en servir :

- `NkJointType::NK_JointType_Prismatic` est déclaré mais jamais créé ni résolu ; seuls les moteurs des charnières
  (`NK_JointType_Revolute`) sont résolus, même si un ragdoll en règle sur toutes ses articulations.
- `NkPhysicsConfig::positionIters` et `baumgarte`, `NkPhysicsMaterial::staticFriction` ne sont lus nulle part ;
  `NK_BodyFlags_Fixed_Rot` n'est lu que par les particules 2D ; la combinaison `NK_Combine_Multiply` vaut a × b, sans
  racine.
- `DestroyJoint` décale les identifiants des articulations suivantes ; les pointeurs rendus par `GetBody` ne
  survivent pas à `CreateBody` ni à `DestroyBody`.
- Les événements de contact sont vidés à chaque sous-pas : un événement d'un sous-pas antérieur est perdu ;
  `BodyContacts` (forme NkVector) plafonne à 32 contacts.
- Particules 2D : une compaction (corps supprimé, gomme, chute hors du monde) change les INDEX de corps et de
  particules ; `PartContact` rend le rigide de la dernière particule en contact, pas du plus touché.

## Conception

Voir la section « Principes » de [ROADMAP.md](ROADMAP.md) : zéro-STL, ECS-free,
inspiration Box2D/Bullet *puis amélioration*, 2D **et** 3D, testé par vague.

---

**Historique.** Le texte d'origine (juin 2026) disait « scaffold (structure + specs) » et son arbre « Structure » ne
listait que sept en-têtes, marqués « (spec) » ; ils sont implémentés, et le tableau « Ce qu'il contient » les remplace
tous (24/12/2026, refonte de la documentation).

Mis à jour le 24/12/2026 d'après le code (liste de `src/NKPhysics/`, `tests/`, `NKPhysics.jenga`, `Nkentseu.jenga`).
