//
// NKCollision.h
// =============================================================================
// Description :
//   L'en-tête unique du module de collision 2D et 3D : l'inclure suffit pour
//   tout le module (formes, tests, SAT, GJK/EPA, formes concaves, lancers,
//   découpage des contacts, DBVH et monde de collision).
//
// Caractéristiques :
//   - Aucune bibliothèque standard ; conteneurs NKContainers, calcul NKMath.
//   - Les en-têtes s'incluent dans l'ordre de leurs dépendances.
//   - L'exemple de premiers pas, compilé et exécuté :
//     Docs/exemples/Runtime/NKCollision/premiers_pas.cpp.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NKCollision.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'en-tête unique du module de collision 2D et 3D.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLLISION_H__
#define __NKENTSEU_NKCOLLISION_NKCOLLISION_H__

/**
 * @defgroup CollisionModule Module NKCollision
 * @brief La détection de collision 2D et 3D : formes, tests de contact, lancers de rayons et de formes,
 *        phase large persistante (DBVH) et monde de collision avec ses événements.
 * @ingroup FrameworkModules
 * @note La physique (NKPhysics) se pose au-dessus et résout les contacts trouvés ici. Exemples compilés :
 *       Docs/exemples/Runtime/NKCollision/. Le guide : Docs/reference/fr/NKCollision/.
 */
/** @{ */

#include "NKCollision/NkColTypes.h"
#include "NKCollision/NkColShapes.h"
#include "NKCollision/NkColTests.h"
#include "NKCollision/NkColSAT.h"
#include "NKCollision/NkColGJK.h"
#include "NKCollision/NkColConcave.h"
#include "NKCollision/NkColCast.h"
#include "NKCollision/NkColClip.h"
#include "NKCollision/NkDbvh.h"
#include "NKCollision/NkCollisionWorld.h"

/** @} */

#endif // __NKENTSEU_NKCOLLISION_NKCOLLISION_H__
