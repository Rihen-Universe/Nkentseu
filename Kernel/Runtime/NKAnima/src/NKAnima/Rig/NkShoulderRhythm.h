// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// NkShoulderRhythm.h -- le rythme de l'epaule (rythme scapulo-humeral, Inman 2:1)
//
// (08/12/2026, CRITERES_27 section 2) Quand le bras s'eleve au-dela du repos (et au moins de
// 30 deg depuis la verticale), la clavicule suit environ un tiers de l'elevation ; le bras fait le reste. Regle de
// pose : l'appelant tourne la clavicule de NkShoulderClavicleRhythm(...) autour de sa tete, puis le bras du reste
// autour de la sienne, le meme axe. Etude : le banc --banc-torsion-rig la lit derriere NK_RIG27_RY=1 seulement.
// -----------------------------------------------------------------------------
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSHOULDERRHYTHM_H__
#define __NKENTSEU_NKANIMA_NKSHOULDERRHYTHM_H__

/**
 * @file NkShoulderRhythm.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le rythme de l'épaule (rythme scapulo-huméral, Inman 2:1) : la part de la clavicule dans une élévation du
 *        bras.
 * @ingroup NKAnima
 */

#include "NKAnima/Rig/NkArmature.h"

namespace nkentseu {
	namespace anim {
		/**
		 * @brief La rotation de la clavicule, en degrés, pour une élévation du bras visée.
		 * Au-delà d'un seuil (le repos du bras, et au moins 30 degrés depuis la verticale), la clavicule prend
		 * `fraction` de l'élévation ; le bras fait le reste : sa rotation vaut (elevationTarget - elevationRest) moins
		 * la valeur rendue.
		 * @param elevationRest L'élévation du bras au repos, en degrés depuis la verticale.
		 * @param elevationTarget L'élévation visée, en degrés depuis la verticale.
		 * @param fraction La part de la clavicule au-delà du seuil (1/3 par défaut : le rapport 2:1 d'Inman).
		 * @return La rotation de la clavicule en degrés ; 0 tant que l'élévation visée ne dépasse pas le seuil.
		 * @note L'appelant tourne la clavicule de cette valeur autour de sa tête, puis le bras du reste autour de la
		 *       sienne, sur le même axe.
		 * @ingroup NKAnima
		 */
		inline float32 NkShoulderClavicleRhythm(float32 elevationRest, float32 elevationTarget,
												float32 fraction = 1.f / 3.f) {
			const float32 threshold = elevationRest > 30.f ? elevationRest : 30.f;
			const float32 au = elevationTarget - threshold;
			return au > 0.f ? au * fraction : 0.f;
		}
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSHOULDERRHYTHM_H__
