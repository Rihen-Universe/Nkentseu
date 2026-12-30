/**
 * @file NkContactSolver.h
 * @brief Interface prévue d'un solveur de contacts séquentiel, non branchée : les contacts sont résolus par
 *        NkPhysicsWorld::SolveContacts.
 * @details Solveur de contacts par impulses séquentielles. [SCAFFOLD]
 *          Consomme les NkManifold3D de NKCollision (multi-points) ; warm-starting via
 *          NkContactPoint::id (matché contre GetPreviousManifold). À implémenter (M1..M4).
 *
 *          ⚠️ LES CONTACTS SONT BEL ET BIEN RÉSOLUS : MAIS PAS ICI.
 *             Cette classe est une COQUILLE : ses quatre méthodes n'ont pas de corps et
 *             le membre `NkPhysicsWorld::mSolver` n'est appelé nulle part. Le solveur
 *             qui tourne est `NkPhysicsWorld::SolveContacts` (NkPhysicsWorld.cpp) :
 *             impulses séquentielles, frottement de Coulomb, warm-start par `mWarm`.
 *             Mesuré le 2026-09-26 : une bille lâchée de 6 m s'arrête à 0,9999 m pour
 *             un attendu de 1,0 m (`NkDemoContact --mesure`).
 *
 *             Sans cette phrase, qui ouvre ce fichier pour savoir si les contacts sont
 *             résolus conclut que non. Le code ne se lit pas dans l'ordre où il tourne.
 *
 *             CONDITION DE RETRAIT de cet avertissement : le jour où le solveur
 *             migrera ici (M1..M4) et où `mSolver` sera réellement appelé par
 *             `Substep`, cette phrase doit partir avec la coquille.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKCONTACTSOLVER_H__
#define __NKENTSEU_NKPHYSICS_NKCONTACTSOLVER_H__
#include "NKPhysics/NkRigidBody.h"
#include "NKCollision/NkColTypes.h"

namespace nkentseu {
	namespace physics {

		// Un point de contact prêt pour le solveur (masse effective + accumulateurs).
		/**
		 * @brief Point de contact préparé pour un solveur par impulsions : bras de levier, masses effectives (normale,
		 *        deux tangentes), biais, impulsions accumulées et identifiant de NKCollision. Seul NkContactConstraint
		 *        le contient, et aucun code ne le remplit à ce jour.
		 * @ingroup PhysicsModule
		 */
		struct NkContactConstraintPoint {
				NkVec3f rA{}, rB{};		  ///< bras de levier (contact - centre de masse)
				float32 normalMass = 0.f; ///< masse effective le long de la normale
				float32 tangentMass[2] = {0.f, 0.f}; ///< Masses effectives selon les deux tangentes.
				float32 bias = 0.f;			 ///< biais de restitution / Baumgarte
				float32 normalImpulse = 0.f; ///< accumulé (warm-start)
				float32 tangentImpulse[2] = {0.f, 0.f}; ///< Impulsions de frottement accumulées.
				uint32 id = 0; ///< feature-id NKCollision (matching)
		};

		// Contrainte de contact entre deux corps (1 à 4 points).
		/**
		 * @brief Contrainte de contact entre deux corps, de 1 à 4 points, avec la normale (de A vers B), deux
		 *        tangentes, le frottement et la restitution. Déclarée pour NkContactSolver, que rien n'appelle à ce
		 *        jour.
		 * @ingroup PhysicsModule
		 */
		struct NkContactConstraint {
				NkBodyId a = 0, b = 0; ///< Les deux corps en contact.
				NkVec3f normal{}; ///< A -> B
				NkVec3f tangent[2]; ///< Les deux directions tangentes.
				float32 friction = 0.f, restitution = 0.f; ///< Frottement et restitution du couple.
				NkContactConstraintPoint points[4]; ///< Points de contact.
				int32 count = 0; ///< Nombre de points utilisés.
		};

		// Solveur séquentiel (Box2D-like) : INTERFACE (impl jalons M1..M4) :
		//   Prepare()      : construit les contraintes depuis les manifolds + warm-start
		//   WarmStart()    : ré-applique les impulses accumulées de la frame précédente
		//   SolveVelocity(): N itérations (normale puis frottement, cône de Coulomb)
		//   SolvePosition(): correction positionnelle (Baumgarte / split-impulse)
		/**
		 * @brief Coquille d'un solveur de contacts séquentiel : ses quatre méthodes sont déclarées sans définition, et
		 *        le membre NkPhysicsWorld::mSolver n'est jamais appelé. Le solveur qui tourne est
		 *        NkPhysicsWorld::SolveContacts (voir l'en-tête de ce fichier).
		 * @ingroup PhysicsModule
		 */
		class NkContactSolver {
			public:
				// (signatures indicatives : à figer à l'implémentation)
				/**
				 * @brief Prévue pour construire les contraintes depuis les paires de NKCollision ; déclarée sans
				 *        définition, signature provisoire.
				 */
				void Prepare(/* world, pairs, dt, config */) noexcept;
				/**
				 * @brief Prévue pour réappliquer les impulsions accumulées du pas précédent ; déclarée sans définition.
				 */
				void WarmStart() noexcept;
				/**
				 * @brief Prévue pour les itérations de vitesse (normale puis frottement de Coulomb) ; déclarée sans
				 *        définition.
				 * @return Prévu : true si les itérations ont convergé (aucune définition ne le fixe à ce jour).
				 */
				bool SolveVelocity() noexcept; // renvoie true si convergé
				/**
				 * @brief Prévue pour la correction de position ; déclarée sans définition.
				 * @return Prévu : true si la correction a convergé (aucune définition ne le fixe à ce jour).
				 */
				bool SolvePosition() noexcept;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKCONTACTSOLVER_H__
