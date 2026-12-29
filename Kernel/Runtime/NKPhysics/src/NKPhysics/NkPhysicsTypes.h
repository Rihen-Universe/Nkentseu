// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKPHYSICSTYPES_H__
#define __NKENTSEU_NKPHYSICS_NKPHYSICSTYPES_H__
// =============================================================================
// NkPhysicsTypes.h — Types de base de la dynamique (ZÉRO STL). [SCAFFOLD]
// =============================================================================
/**
 * @file NkPhysicsTypes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Types de base de la dynamique : vecteurs, identifiant et nature d'un corps, drapeaux, réglages du monde.
 * @ingroup PhysicsModule
 */
#include "NKMath/NkVec.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Vecteur 2D de réels 32 bits, repris de NKMath (nkentseu::math::NkVec2f).
		 */
		using NkVec2f = nkentseu::math::NkVec2f;
		/**
		 * @brief Vecteur 3D de réels 32 bits, repris de NKMath (nkentseu::math::NkVec3f).
		 */
		using NkVec3f = nkentseu::math::NkVec3f;
		/**
		 * @brief Identifiant d'un corps rigide dans un NkPhysicsWorld ; 0 (NK_INVALID_BODY) veut dire « aucun ».
		 */
		using NkBodyId = uint32;
		/** @brief L'identifiant de corps qui veut dire « aucun » (0). */
		static constexpr NkBodyId NK_INVALID_BODY = 0u;

		// Nature d'un corps (détermine sa masse inverse et sa réponse).
		/**
		 * @brief Nature d'un corps : NK_BodyType_Static (immobile, masse infinie), NK_BodyType_Kinematic (déplacé par
		 *        le code, insensible aux forces, pousse les corps dynamiques), NK_BodyType_Dynamic (entièrement
		 *        simulé).
		 * @ingroup PhysicsModule
		 */
		enum class NkBodyType : uint8 {
			NK_BodyType_Static = 0, // immobile, masse infinie (sol, murs)
			NK_BodyType_Kinematic,	// piloté à la main, ignore les forces, pousse les dynamiques
			NK_BodyType_Dynamic		// simulé entièrement (forces, contacts)
		};

		// Drapeaux d'un corps (bitmask).
		/**
		 * @brief Drapeaux d'un corps, combinables en masque de bits (champ flags). NK_BodyFlags_Fixed_Rot n'est lu, à
		 *        ce jour, que par les particules 2D (NkParticles2D) : le monde 3D ne le lit pas.
		 * @ingroup PhysicsModule
		 */
		enum NkBodyFlags : uint32 {
			NK_BodyFlags_None = 0u,
			NK_BodyFlags_Fixed_Rot = 1u << 0,  // bloque la rotation (personnage 2D, etc.)
			NK_BodyFlags_No_Gravity = 1u << 1, // ignore la gravité du monde
			NK_BodyFlags_Trigger = 1u << 2,	   // détecte mais ne résout pas (zone)
			NK_BodyFlags_CCD = 1u << 3,		   // détection continue (corps rapide)
			NK_BodyFlags_Sleeping = 1u << 4,   // endormi (hors solveur jusqu'au réveil)
		};

		// Comment combiner deux matériaux en contact.
		/**
		 * @brief Règle qui combine les coefficients de deux matériaux en contact : moyenne, minimum, maximum ou produit
		 *        (voir NkCombineValue).
		 */
		enum class NkCombine : uint8 { NK_Combine_Average = 0, NK_Combine_Min, NK_Combine_Max, NK_Combine_Multiply };

		// Configuration globale du monde physique.
		/**
		 * @brief Réglages globaux d'un NkPhysicsWorld : gravité, itérations du solveur de vitesse, mise en sommeil,
		 *        pénétration tolérée, contrainte au plan XY, sous-pas de Step et pas fixe d'Advance. positionIters et
		 *        baumgarte ne sont lus par aucun code du module à ce jour : la correction de position se fait en une
		 *        passe à facteur fixe (NkPhysicsWorld::CorrectPositions).
		 * @ingroup PhysicsModule
		 */
		struct NkPhysicsConfig {
				NkVec3f gravity = {0.f, -9.81f, 0.f};
				int32 velocityIters = 8;		 // itérations du solveur de vitesse
				int32 positionIters = 3;		 // itérations de correction positionnelle
				float32 linearSleepTol = 0.01f;	 // seuil de mise en sommeil (vitesse lin.)
				float32 angularSleepTol = 0.02f; // seuil (vitesse ang.)
				float32 sleepTime = 0.5f;		 // durée sous seuil avant sommeil (s)
				float32 baumgarte = 0.2f;		 // facteur de correction positionnelle
				float32 slop = 0.005f;			 // pénétration tolérée (anti-jitter)
				// true => simulation contrainte au plan XY. ⚠️ LU depuis le 2026-09-29
				// seulement (NkPhysicsWorld::ConstrainPlane) : avant, rien ne le lisait,
				// et un corps pousse hors du plan en sortait (1 m en 1 s a 1 m/s).
				bool enable2D = false;
				int32 subSteps = 1;					// sous-pas internes par Step (chaînes de joints raides)
				float32 fixedTimeStep = 1.f / 60.f; // pas fixe pour Advance() (déterminisme)
				int32 maxSubSteps = 8;				// garde-fou Advance (anti spirale de la mort)
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKPHYSICSTYPES_H__
