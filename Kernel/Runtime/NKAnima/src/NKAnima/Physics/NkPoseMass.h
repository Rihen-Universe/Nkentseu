// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Physics/ — la physique de POSE (masse, equilibre, appuis, auto-pose) : cinematique, zero GPU, ex-NKAnimPhysics.
// =============================================================================
// NKAnimPhysics/NkPoseMass.h
// -----------------------------------------------------------------------------
// M3.1 (NkAnima — physique d'animation façon Cascadeur) : DISTRIBUTION DE MASSE
// + CENTRE DE MASSE (COM) d'une pose de squelette.
//
// Modèle : une masse (relative) par JOINT. Le centre de masse monde d'une pose =
//     COM = Σ_j  masse[j] · positionMonde[j]   /   Σ_j masse[j]
// où positionMonde[j] = colonne translation de la matrice monde du joint.
//
// C'est la 1re brique (ordre M3 strict : masse → équilibre → contacts → optim →
// auto-pose). Pure Foundation (NKMath + NKContainers) : AUCUN GPU, testable en
// headless. Le rendu du COM (sphère/croix debug) est laissé au consommateur
// (démo/éditeur) via NkRender3D::DrawDebug* — le module reste pur et réutilisable
// jeu (Noge) + app (NkAnima).
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKPOSEMASS_H__
#define __NKENTSEU_NKANIMA_NKPOSEMASS_H__

/**
 * @file NkPoseMass.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le modèle de masse d'un squelette : une masse relative par articulation, et le centre de masse d'une pose.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le modèle de masse d'un squelette : une masse relative par articulation.
		 * @ingroup NKAnima
		 */
		struct NkPoseMass {
			public:
				NkVector<float32> jointMass; // masse relative par joint (défaut uniforme = 1)

				/**
				 * @brief Pose une masse de 1 sur chaque articulation : le centre de masse devient le barycentre.
				 * @param jointCount Le nombre d'articulations.
				 */
				void SetUniform(int32 jointCount);

				/**
				 * @brief Pose les fractions anthropométriques (Dempster), déduites du nom de chaque articulation.
				 * Mots reconnus : head, neck, spine, chest, torso, hip, pelvis, arm, shoulder, elbow, hand, wrist, leg,
				 * thigh, knee, shin, foot, ankle... Une articulation non reconnue reçoit une petite masse résiduelle.
				 * La masse d'un segment est portée par son articulation proximale, ce qui suffit pour le centre de
				 * masse global.
				 * @param jointNames Le nom de chaque articulation.
				 */
				void SetAnthropometric(const NkVector<NkString> &jointNames);

				/**
				 * @brief La somme des masses.
				 * @return La masse totale (relative).
				 */
				float32 TotalMass() const;

				/**
				 * @brief Le centre de masse de la pose, dans le monde.
				 * @param jointWorld La matrice monde de chaque articulation (sa colonne de translation est la
				 * position).
				 * @param count Le nombre d'articulations ; doit égaler la taille de jointMass.
				 * @return Le centre de masse ; {0, 0, 0} si la masse totale est nulle ou si `count` ne correspond pas.
				 */
				math::NkVec3f ComputeCOM(const math::NkMat4f *jointWorld, int32 count) const;

				/**
				 * @brief Le centre de masse de la pose, depuis des positions monde déjà extraites.
				 * @param worldPos La position monde de chaque articulation.
				 * @param count Le nombre d'articulations ; doit égaler la taille de jointMass.
				 * @return Le centre de masse ; {0, 0, 0} si la masse totale est nulle ou si `count` ne correspond pas.
				 */
				math::NkVec3f ComputeCOMFromPositions(const math::NkVec3f *worldPos, int32 count) const;

				/**
				 * @brief L'auto-test du module, sans carte graphique : la formule du centre de masse sur des cas
				 * connus.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKPOSEMASS_H__
