#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKPHYSICS_H__
#define __NKENTSEU_NKPHYSICS_NKPHYSICS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPhysics.h — Include unique du module de dynamique du corps rigide. [SCAFFOLD]
//
//   #include "NKPhysics/NKPhysics.h"
//   nkentseu::physics::NkPhysicsWorld world({ /*gravity*/ {0,-9.81f,0} });
//   auto id = world.CreateBody(def, nkentseu::collision::NkShape::Box3D({0,5,0},{.5f,.5f,.5f}));
//   world.Step(1.f/60.f);
//
// Posé sur NKCollision (détection). Bibliothèque de simulation PURE (sans ECS) :
// l'intégration gameplay (composants) se fait dans Noge. Voir ROADMAP.md.
// =============================================================================
/**
 * @file NKPhysics.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief En-tête unique du module NKPhysics : inclut les en-têtes publics de la dynamique.
 * @ingroup PhysicsModule
 */

/**
 * @defgroup PhysicsModule Module NKPhysics
 * @brief Dynamique pour le jeu et la simulation : corps rigides et articulations, ragdoll, tissu, corps skinné et
 *        vêtements, particules 2D (corps mous, fluides), véhicule et surface de route.
 * @ingroup FrameworkModules
 * @note Bibliothèque sans ECS, posée sur NKCollision. NkVehicle.h, NkVehicleSpec.h, NkRoadSurface.h et
 *       NkSpatialHash.h ne sont pas inclus ici : ils s'incluent à part.
 */
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKPhysics/NkPhysicsMaterial.h"
#include "NKPhysics/NkRigidBody.h"
#include "NKPhysics/NkIntegrator.h"
#include "NKPhysics/NkContactSolver.h"
#include "NKPhysics/NkJoint.h"
#include "NKPhysics/NkPhysicsWorld.h"
#include "NKPhysics/NkRagdoll.h"
#include "NKPhysics/NkCloth.h"				// tissu XPBD (2026-09-05)
#include "NKPhysics/NkMannequin.h"			// corps skinne : capsules par os, point-dans-maillage (2026-09-05)
#include "NKPhysics/NkBodySDF.h"			// champ de distance signe du corps skinne (2026-09-05, lot 2)
#include "NKPhysics/NkGarment.h"			// vetements proceduraux sur squelette (2026-09-05)
#include "NKPhysics/NkParticles2D.h"		// solveur unifie 2D : corps mous, fluides, couplage rigide (2026-09-29)
#include "NKPhysics/NkParticles2DFactory.h" // presets mesures et geometries

#endif // __NKENTSEU_NKPHYSICS_NKPHYSICS_H__
