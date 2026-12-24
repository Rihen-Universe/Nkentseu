// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// NkShoulderRhythm.h -- le rythme de l'epaule (rythme scapulo-humeral, Inman 2:1)
//
// (08/12/2026, etude-rig-tripo-27, CRITERES_27 section 2) Quand le bras s'eleve au-dela du repos (et au moins de
// 30 deg depuis la verticale), la clavicule suit environ un tiers de l'elevation ; le bras fait le reste. Regle de
// pose : l'appelant tourne la clavicule de NkShoulderClavicleRhythm(...) autour de sa tete, puis le bras du reste
// autour de la sienne, le meme axe. Etude : le banc --banc-torsion-rig la lit derriere NK_RIG27_RY=1 seulement.
// -----------------------------------------------------------------------------
#pragma once

#include "NKAnima/Rig/NkArmature.h"

namespace nkentseu {
	namespace anim {
		/// La rotation de la clavicule (deg) pour une elevation du bras visee `eVise` (deg, depuis la verticale), le bras
		/// etant au repos a `elevationRest`. `fraction` : la part de la clavicule au-dela du seuil (1/3 : Inman 2:1).
		/// La rotation du bras est (eVise - elevationRest) - la valeur rendue.
		inline float32 NkShoulderClavicleRhythm(float32 elevationRest, float32 elevationTarget, float32 fraction = 1.f / 3.f) {
			const float32 threshold = elevationRest > 30.f ? elevationRest : 30.f;
			const float32 au = elevationTarget - threshold;
			return au > 0.f ? au * fraction : 0.f;
		}
	} // namespace anim
} // namespace nkentseu
