// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKAnimPhysics/NkBalance.h
// -----------------------------------------------------------------------------
// M3.2 (NkAnima — physique d'animation façon Cascadeur) : SOLVEUR D'ÉQUILIBRE.
// Brique 2/6 de M3 (après masse/COM). Test STATIQUE : le centre de masse (COM,
// cf. NkPoseMass) projeté sur le sol tombe-t-il dans le POLYGONE DE SUPPORT
// (enveloppe convexe des points de contact au sol : pieds, mains si quadrupède) ?
//   équilibré  ⇔  proj(COM) ∈ polygone de support.
// Fournit aussi une MARGE signée (distance COM→bord : >0 dedans, <0 dehors) →
// mesure de stabilité, et le début du déséquilibre DYNAMIQUE (vitesse du COM
// projetée : vers où il « bascule »).
//
// Pure Foundation (NKMath + NKContainers) : AUCUN GPU, testable headless. Le
// rendu (polygone + point COM) est laissé au consommateur (démo/éditeur).
//
// ⚠️ Des points de contact PONCTUELS (2 pieds = 1 segment) donnent un polygone
// dégénéré : pour un vrai équilibre latéral, fournir les COINS de chaque appui
// (≥3 points formant une aire). Le module gère 0/1/2/≥3 points proprement.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKBALANCE_H__
#define __NKENTSEU_NKANIMA_NKBALANCE_H__

/**
 * @file NkBalance.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le solveur d'équilibre : le centre de masse projeté tombe-t-il dans le polygone de support, avec quelle
 *        marge, et vers où bascule-t-il ?
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le résultat d'un test d'équilibre statique : équilibré ou non, la marge signée, le centre de masse
		 * dans le plan du sol.
		 * @ingroup NKAnima
		 */
		struct NkBalanceResult {
				bool balanced = false;				// proj(COM) dans le polygone de support
				float32 margin = -1.0f;				// distance signée COM→bord (>0 dedans, <0 dehors), en mètres
				math::NkVec2f comOnPlane{0.f, 0.f}; // COM projeté dans le repère du plan (u,v)
				int32 supportCount = 0;				// nb de points de l'enveloppe de support
		};

		/**
		 * @brief Le test d'équilibre d'une pose : statique (centre de masse et appuis) et début du déséquilibre
		 * dynamique.
		 * @note Des contacts ponctuels (deux pieds = un segment) donnent un polygone dégénéré : pour l'équilibre
		 * latéral, fournir les coins de chaque appui.
		 * @ingroup NKAnima
		 */
		struct NkBalance {
			public:
				/**
				 * @brief Le test d'équilibre statique : projette le centre de masse et les appuis sur le plan du sol,
				 * construit l'enveloppe convexe des appuis et mesure la marge signée.
				 * @param com Le centre de masse, dans le monde (NkPoseMass::ComputeCOM).
				 * @param supportPts Les points de contact au sol, dans le monde.
				 * @param count Le nombre de points de contact.
				 * @param groundNormal La normale du sol (+Y par défaut).
				 * @return Le résultat ; sans appui, déséquilibré avec une marge de -1e30 ; avec un ou deux appuis,
				 * équilibré seulement si le centre de masse est sur le point ou le segment (à 1e-4 près).
				 */
				static NkBalanceResult EvaluateStatic(const math::NkVec3f &com, const math::NkVec3f *supportPts,
													  int32 count,
													  const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief La direction de bascule : la vitesse du centre de masse dans le plan du sol, normalisée.
				 * @param comVelocity La vitesse du centre de masse, dans le monde.
				 * @param groundNormal La normale du sol (+Y par défaut).
				 * @return La direction dans le repère (u, v) du plan ; {0, 0} si la vitesse est presque nulle.
				 */
				static math::NkVec2f TipDirection(const math::NkVec3f &comVelocity,
												  const math::NkVec3f &groundNormal = math::NkVec3f{0.f, 1.f, 0.f});

				/**
				 * @brief L'auto-test du module, sans carte graphique.
				 * @return true si tous les cas passent.
				 */
				static bool SelfTest();
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKBALANCE_H__
