// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKINTEGRATOR_H__
#define __NKENTSEU_NKPHYSICS_NKINTEGRATOR_H__
// =============================================================================
// NkIntegrator.h — Intégration semi-implicite (Euler symplectique). [SCAFFOLD]
//   v += (gravity*gravityScale + force*invMass) * dt ; v *= 1/(1+damping*dt)
//   x += v * dt ; orientation += 0.5 * w * orientation * dt (normalisée)
// À implémenter au jalon M0.
// =============================================================================
/**
 * @file NkIntegrator.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Intégration d'un corps rigide sur un pas : forces vers vitesses, puis vitesses vers position et orientation.
 * @ingroup PhysicsModule
 * @note Ces trois fonctions sont définies (NkIntegrator.cpp) ; la mention « À implémenter » du bandeau est ancienne.
 */
#include "NKPhysics/NkRigidBody.h"

namespace nkentseu {
	namespace physics {

		// Intègre les forces -> vitesses (gravité + amortissement). [spec]
		/**
		 * @brief Intègre les forces accumulées en vitesses (Euler semi-implicite) : ajoute force×invMass et la gravité
		 *        pondérée par gravityScale (sauf drapeau NK_BodyFlags_No_Gravity), ajoute le couple par l'inertie
		 *        inverse, amortit les deux vitesses par 1/(1 + amortissement×dt), puis remet force et couple à zéro.
		 *        Sans effet sur un corps de masse inverse nulle (statique ou cinématique).
		 * @param b Corps intégré : ses vitesses changent, sa force et son couple accumulés reviennent à zéro.
		 * @param gravity Gravité du monde en m/s², multipliée par le gravityScale du corps.
		 * @param dt Pas de temps, en secondes.
		 */
		void NkIntegrateVelocity(NkRigidBody &b, const NkVec3f &gravity, float32 dt) noexcept;
		// Intègre les vitesses -> pose (position + orientation). [spec]
		/**
		 * @brief Avance la position par la vitesse linéaire (position += vitesse×dt), puis l'orientation par
		 *        NkIntegrateOrientation.
		 * @param b Corps déplacé.
		 * @param dt Pas de temps, en secondes.
		 */
		void NkIntegratePosition(NkRigidBody &b, float32 dt) noexcept;
		// Intègre seulement l'orientation (la position est gérée à part pour le CCD).
		/**
		 * @brief Tourne l'orientation par la vitesse angulaire (q += 0,5×w×q×dt, puis normalisation) ; ne fait rien si
		 *        la vitesse angulaire est quasi nulle. La position n'est pas touchée : le monde l'avance à part, pour
		 *        la détection continue.
		 * @param b Corps tourné.
		 * @param dt Pas de temps, en secondes.
		 */
		void NkIntegrateOrientation(NkRigidBody &b, float32 dt) noexcept;

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKINTEGRATOR_H__
