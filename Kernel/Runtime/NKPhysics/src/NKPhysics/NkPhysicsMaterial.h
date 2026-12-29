// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKPHYSICSMATERIAL_H__
#define __NKENTSEU_NKPHYSICS_NKPHYSICSMATERIAL_H__
// =============================================================================
// NkPhysicsMaterial.h — Matériau physique (friction/restitution). [SCAFFOLD]
// =============================================================================
/**
 * @file NkPhysicsMaterial.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Matériau physique d'un corps (densité, frottement, restitution) et combinaison de deux matériaux en contact.
 * @ingroup PhysicsModule
 */
#include "NKPhysics/NkPhysicsTypes.h"

namespace nkentseu {
	namespace physics {

		// Propriétés de surface d'un corps. La densité sert à calculer masse+inertie
		// depuis la forme (volume/aire). friction = coefficient de Coulomb.
		/**
		 * @brief Matériau d'un corps : densité (pour la masse et l'inertie tirées de la forme), frottements statique et
		 *        dynamique, restitution, et la règle de combinaison de chacun. staticFriction n'est lu par aucun code
		 *        du module à ce jour : le contact utilise dynamicFriction.
		 * @ingroup PhysicsModule
		 */
		struct NkPhysicsMaterial {
				float32 density = 1.0f;
				float32 staticFriction = 0.6f;
				float32 dynamicFriction = 0.4f;
				float32 restitution = 0.0f; // 0 = pas de rebond, 1 = rebond parfait
				NkCombine frictionMode =
					NkCombine::NK_Combine_Multiply; // sqrt(a*b) usuel -> NK_Combine_Multiply puis sqrt
				NkCombine restitutionMode = NkCombine::NK_Combine_Max;
		};

		/**
		 * @brief Combine deux coefficients selon une règle : minimum, maximum, produit (a×b, sans racine carrée), ou
		 *        moyenne pour NK_Combine_Average et toute valeur inconnue.
		 * @param a Coefficient du premier matériau.
		 * @param b Coefficient du second matériau.
		 * @param mode Règle de combinaison.
		 * @return Le coefficient combiné.
		 */
		NK_FORCE_INLINE float32 NkCombineValue(float32 a, float32 b, NkCombine mode) noexcept {
			switch (mode) {
				case NkCombine::NK_Combine_Min:
					return a < b ? a : b;
				case NkCombine::NK_Combine_Max:
					return a > b ? a : b;
				case NkCombine::NK_Combine_Multiply:
					return a * b;
				case NkCombine::NK_Combine_Average:
				default:
					return 0.5f * (a + b);
			}
		}

		// Coefficients effectifs d'une paire de matériaux en contact.
		/**
		 * @brief Frottement effectif d'une paire en contact : combine les dynamicFriction des deux matériaux selon le
		 *        frictionMode du premier (a) seulement.
		 * @param a Matériau du premier corps ; sa règle frictionMode est celle appliquée.
		 * @param b Matériau du second corps.
		 * @return Le coefficient de frottement de Coulomb de la paire.
		 */
		NK_FORCE_INLINE float32 NkMixFriction(const NkPhysicsMaterial &a, const NkPhysicsMaterial &b) noexcept {
			return NkCombineValue(a.dynamicFriction, b.dynamicFriction, a.frictionMode);
		}

		/**
		 * @brief Restitution effective d'une paire en contact : combine les restitution des deux matériaux selon le
		 *        restitutionMode du premier (a) seulement.
		 * @param a Matériau du premier corps ; sa règle restitutionMode est celle appliquée.
		 * @param b Matériau du second corps.
		 * @return La restitution de la paire (0 : pas de rebond, 1 : rebond parfait).
		 */
		NK_FORCE_INLINE float32 NkMixRestitution(const NkPhysicsMaterial &a, const NkPhysicsMaterial &b) noexcept {
			return NkCombineValue(a.restitution, b.restitution, a.restitutionMode);
		}

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKPHYSICSMATERIAL_H__
