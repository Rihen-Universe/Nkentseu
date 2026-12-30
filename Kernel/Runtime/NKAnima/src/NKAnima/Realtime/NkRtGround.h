/**
 * @file NkRtGround.h
 * @brief Le sol, fourni par l'hôte : un lancer de rayon (une fonction et un pointeur d'utilisateur), ou à défaut un
 *        plan horizontal.
 * @details LE SOL, FOURNI PAR L'HOTE.
 *
 *          NKAnima ne connait ni le monde, ni la physique, ni les maillages : c'est la
 *          condition pour que Noge, NKScena et PV3DE l'appellent sans le tirer vers leur
 *          moteur. L'IK des pieds et le ragdoll demandent donc le sol a l'HOTE, par un
 *          lancer de rayon : une fonction et un pointeur d'utilisateur. Noge peut y brancher
 *          NkPhysicsWorld::Raycast, une demo ses boites, un banc un escalier analytique.
 *
 *          Sans lancer (raycast nul) : un plan horizontal a `planeY`, normal +Y.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTGROUND_H__
#define __NKENTSEU_NKANIMA_NKRTGROUND_H__

#include "NKAnima/Realtime/NkRtMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief Le résultat d'un lancer de rayon sur le sol : le point touché, la normale et la distance.
			 * @ingroup NKAnima
			 */
			struct NkRtRayHit {
					NkVec3f point = {0.f, 0.f, 0.f}; ///< Point touché.
					NkVec3f normal = {0.f, 1.f, 0.f}; ///< Normale de la surface au point touché.
					float32 distance = 0.f; ///< Distance depuis l'origine du rayon.
			};

			/**
			 * @brief Le lancer de l'hote : depuis `origin`, le long de `dir` (unitaire), jusqu'a
			 * `maxDistance`. Rend vrai et remplit `hit` s'il touche.
			 */
			using NkRtRaycastFn = bool (*)(void *user, const NkVec3f &origin, const NkVec3f &dir, float32 maxDistance,
										   NkRtRayHit &hit);

			/**
			 * @brief Le sol vu par l'IK des pieds et le ragdoll : le lancer de rayon de l'hôte, ou le plan y = planeY
			 * s'il n'y en a pas.
			 * @note NKAnima ne connaît ni le monde ni la physique : Noge y branche NkPhysicsWorld::Raycast, un banc un
			 *       escalier analytique.
			 * @ingroup NKAnima
			 */
			struct NkRtGround {
					NkRtRaycastFn raycast = nullptr; ///< Lancer de rayon de l'hôte ; nullptr : le plan y = planeY.
					void *user = nullptr; ///< Donnée de l'hôte, rendue telle quelle à raycast.
					float32 planeY = 0.f; ///< le plan de repli, sans lancer

					/**
					 * @brief Lance un rayon sur le sol.
					 * Avec un lancer de l'hôte, rend sa réponse telle quelle ; sinon, coupe le plan y = planeY (normale
					 * +Y).
					 * @param origin Le départ du rayon, dans le monde.
					 * @param dir La direction du rayon (non nulle ; sa longueur règle l'unité de distance).
					 * @param maxDistance La distance au-delà de laquelle le rayon ne touche plus.
					 * @param hit Rempli quand le rayon touche.
					 * @return true si le rayon touche le sol à une distance comprise entre 0 et maxDistance.
					 */
					bool Cast(const NkVec3f &origin, const NkVec3f &dir, float32 maxDistance, NkRtRayHit &hit) const {
						if (raycast != nullptr)
							return raycast(user, origin, dir, maxDistance, hit);
						// Le plan y = planeY.
						if (std::fabs(dir.y) < 1e-6f)
							return false;
						const float32 t = (planeY - origin.y) / dir.y;
						if (t < 0.f || t > maxDistance)
							return false;
						hit.point = Madd(origin, dir, t);
						hit.normal = V3(0.f, 1.f, 0.f);
						hit.distance = t;
						return true;
					}
			};

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTGROUND_H__
