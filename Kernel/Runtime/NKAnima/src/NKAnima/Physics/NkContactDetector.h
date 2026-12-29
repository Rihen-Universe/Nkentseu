// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnimPhysics/NkContactDetector.h
// -----------------------------------------------------------------------------
// M3.3 (NkAnima — physique d'animation façon Cascadeur) : SOLVEUR DE CONTACTS.
// Brique 3/6 de M3. Détecte quelles EXTRÉMITÉS (pieds, mains) touchent le sol,
// produit les POINTS DE SUPPORT (extrémités en contact, projetées au sol) qui
// alimentent le polygone de support de NkBalance (M3.2). Ferme la boucle :
//     pose → COM (M3.1)  +  contacts au sol (M3.3)  →  équilibre (M3.2).
//
// V1 = sol PLAN (point + normale). Le raycast dans une heightfield/collision
// (pentes, escaliers) et le foot-locking temporel (anti-glissement, stateful)
// sont des raffinements ultérieurs. Pure Foundation (NKMath + NKContainers) :
// AUCUN GPU, testable headless.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKCONTACTDETECTOR_H__
#define __NKENTSEU_NKANIMA_NKCONTACTDETECTOR_H__

/**
 * @file NkContactDetector.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le solveur de contacts : quelles extrémités (pieds, mains) touchent le sol, et les points de support
 *        qu'elles donnent à NkBalance.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le contact d'une extrémité avec le sol : en contact ou non, le point projeté au sol, la pénétration.
		 * @ingroup NKAnima
		 */
		struct NkGroundContact {
				bool inContact = false;				// extrémité au niveau du sol (à `threshold` près)
				math::NkVec3f point{0.f, 0.f, 0.f}; // extrémité projetée sur le plan du sol
				float32 penetration = 0.f;			// >0 sous le sol, <0 au-dessus (distance signée inversée)
		};

		/**
		 * @brief La détection des contacts au sol d'une pose, sur un sol plan.
		 * @ingroup NKAnima
		 */
		struct NkContactDetector {
			public:
				/**
				 * @brief Le contact d'une extrémité avec un sol plan.
				 * L'extrémité est en contact si sa distance signée au plan est au plus `threshold` (un peu au-dessus du
				 * sol compte encore).
				 * @param footWorld L'extrémité, dans le monde.
				 * @param planePoint Un point du plan du sol.
				 * @param planeNormal La normale du plan, unitaire.
				 * @param threshold La tolérance de contact, en mètres.
				 * @return Le contact ; `point` est l'extrémité projetée orthogonalement sur le plan.
				 */
				static NkGroundContact DetectPlane(const math::NkVec3f &footWorld, const math::NkVec3f &planePoint,
												   const math::NkVec3f &planeNormal, float32 threshold);

				/**
				 * @brief Détecte les contacts de plusieurs extrémités et rend les points de support (les extrémités en
				 * contact, projetées au sol), prêts pour NkBalance::EvaluateStatic.
				 * @param footWorld Les extrémités, dans le monde.
				 * @param footCount Le nombre d'extrémités.
				 * @param planePoint Un point du plan du sol.
				 * @param planeNormal La normale du plan, unitaire.
				 * @param threshold La tolérance de contact, en mètres.
				 * @param outSupport Vidé, puis reçoit les points de support.
				 * @param outContacts Vidé, puis reçoit le contact de chaque extrémité ; nullptr si le détail n'est pas
				 * voulu.
				 * @return Le nombre d'extrémités en contact.
				 */
				static int32 DetectSupportPoints(const math::NkVec3f *footWorld, int32 footCount,
												 const math::NkVec3f &planePoint, const math::NkVec3f &planeNormal,
												 float32 threshold, NkVector<math::NkVec3f> &outSupport,
												 NkVector<NkGroundContact> *outContacts = nullptr);

				/**
				 * @brief L'auto-test du module, sans carte graphique, avec un test d'intégration masse, équilibre et
				 * contacts.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKCONTACTDETECTOR_H__
