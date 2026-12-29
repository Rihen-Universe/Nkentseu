// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnimPhysics/NkClipBalancePass.h
// -----------------------------------------------------------------------------
// M3.6 (NkAnima — physique d'animation façon Cascadeur) : PASSE D'ÉQUILIBRE SUR
// UN CLIP. Brique 6/6 (capstone M3). Applique la correction d'équilibre (M3.4)
// en POST-TRAITEMENT NON DESTRUCTIF sur une SÉQUENCE de poses (un clip) : chaque
// frame est ramenée en équilibre, avec LISSAGE TEMPOREL (NkBalanceSmoother) pour
// éviter les à-coups. L'entrée n'est pas modifiée (on écrit une copie corrigée) →
// toggle par personnage/scène, ré-éditable. Pure Foundation : AUCUN GPU, headless.
//
// ⚠️ RENOMMÉ LE 2026-08-14 — s'appelait `NkPhysAnimBridge`, et ce nom mentait
// deux fois : ce n'est NI un pont, NI de la physique. Aucune dynamique de corps
// rigide ici, aucune force, aucune intégration — uniquement de la CINÉMATIQUE
// (on déplace des positions de joints pour ramener le centre de masse au-dessus
// du polygone de support). Le module n'inclut ni NKPhysics ni NKCollision.
// Le vrai pont physique↔animation existe ailleurs et s'appelle `NkRagdoll`
// (`NKPhysics/NkRagdoll.h` : Build / ReadPose / SetActive / SetPoseTargets).
// Si un jour ce fichier doit parler à la physique, il passe PAR LUI.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKCLIPBALANCEPASS_H__
#define __NKENTSEU_NKANIMA_NKCLIPBALANCEPASS_H__

/**
 * @file NkClipBalancePass.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La passe d'équilibre d'un clip : chaque image est corrigée pour l'équilibre, avec un décalage lissé d'une
 *        image à l'autre.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKAnima/Physics/NkPoseMass.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief La correction d'équilibre d'un clip entier (séquence de poses en positions monde), non destructive.
		 * @ingroup NKAnima
		 */
		struct NkClipBalancePass {
			public:
				/**
				 * @brief Corrige un clip pour l'équilibre, image par image, sans toucher à l'entrée.
				 * @param posesIn Les poses : frameCount x jointCount positions monde, rangées image par image (frame *
				 * jointCount
				 *                + j).
				 * @param frameCount Le nombre d'images.
				 * @param jointCount Le nombre d'articulations par image.
				 * @param mass Les masses des articulations (NkPoseMass), pour le centre de masse.
				 * @param plantedMask Les appuis fixes, jamais déplacés (`jointCount` booléens).
				 * @param supportPts Les points d'appui au sol, dans le monde.
				 * @param supportCount Le nombre de points d'appui.
				 * @param strength Le dosage, de 0 (l'intention, rien ne bouge) à 1 (le réalisme, équilibre complet).
				 * @param smoothMaxDeltaPerFrame La variation maximale du décalage d'une image à l'autre, en mètres
				 * (grand : pas de lissage).
				 * @param posesOut Reçoit les poses corrigées (redimensionné à frameCount * jointCount).
				 * @param groundNormal La normale du sol (+Y par défaut).
				 * @return Le nombre d'images devenues équilibrées.
				 */
				static int32 Correct(const math::NkVec3f *posesIn, int32 frameCount, int32 jointCount,
									 const NkPoseMass &mass, const bool *plantedMask, const math::NkVec3f *supportPts,
									 int32 supportCount, float32 strength, float32 smoothMaxDeltaPerFrame,
									 NkVector<math::NkVec3f> &posesOut,
									 const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief L'auto-test du module, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKCLIPBALANCEPASS_H__
