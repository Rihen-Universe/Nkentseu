// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkXrPose.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les poses XR (position et orientation), leurs vitesses, et leur prédiction dans le temps.
 * @ingroup NKXR
 */
//
// NkXrPose.h
// =============================================================================
// Description :
//   La pose XR : position + orientation (quaternion unitaire), horodatée, et
//   son outillage — matrices monde/vue, composition, vitesses, extrapolation.
//
// Caractéristiques :
//   - Une pose LOCALISE une entité dans un espace de base :
//     p_espace = orientation * p_entité + position (rotation PUIS translation,
//     la convention XrPosef). La matrice de VUE est donc l'INVERSE de la pose
//     de l'œil — écrite ici une seule fois pour que personne ne la re-dérive.
//   - Prédiction par extrapolation à vitesses constantes (linéaire +
//     angulaire). C'est le modèle honnête d'un étage 0 : les vrais runtimes
//     filtrent l'IMU en plus, mais l'API — « donne-moi la pose à l'instant
//     T futur » — est déjà la bonne, et c'est elle qui structure l'appelant.
//
// Algorithmes implémentés :
//   - Vitesse angulaire depuis deux quaternions horodatés (log du delta,
//     via axe-angle) et intégration inverse (exp) pour extrapoler.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKXRPOSE_H__
#define __NKENTSEU_XR_NKXRPOSE_H__

#include "NKXR/NkXrTypes.h"

namespace nkentseu {
	namespace xr {

		// ── Pose : position + orientation, dans un espace de base ────────────
		/**
		 * @struct NkXrPose
		 * @brief Une pose : position (mètres) et orientation, exprimées dans un espace de base.
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrPose.md
		 * @ingroup NKXR
		 */
		struct NkXrPose {
				NkVec3f position{0.f, 0.f, 0.f};
				NkQuatf orientation{};

				/**
				 * @fn Identity
				 * @brief La pose neutre : position nulle, orientation identité.
				 * @return Une pose identité.
				 */
				static NkXrPose Identity() noexcept {
					return NkXrPose{};
				}

				// Matrice MONDE de la pose (place l'entité dans l'espace de base).
				/**
				 * @fn ToMat4
				 * @brief La matrice MONDE de la pose : place l'entité dans l'espace de base (translation × rotation).
				 * @return La matrice 4 × 4 de la pose.
				 */
				NkMat4f ToMat4() const noexcept {
					return NkMat4f::Translation(position) * orientation.ToMat4();
				}

				// Matrice de VUE si cette pose est celle d'un œil : l'inverse
				// analytique (conjugué + translation opposée) plutôt que
				// NkMat4::Inverse() — exacte, et sans le garde-fou « singulière »
				// qui rendrait silencieusement l'identité en cas de bug amont.
				/**
				 * @fn ToViewMatrix
				 * @brief La matrice de VUE quand cette pose est celle d'un œil : l'inverse analytique (conjugué,
				 * translation opposée).
				 * @return La matrice de vue.
				 */
				NkMat4f ToViewMatrix() const noexcept {
					return orientation.Conjugate().ToMat4() * NkMat4f::Translation(-position);
				}

				// Applique la pose à un point de l'entité (rotation PUIS translation).
				/**
				 * @fn Transform
				 * @brief Applique la pose à un point de l'entité : rotation, PUIS translation.
				 * @param point Le point, dans le repère de l'entité.
				 * @return Le point dans l'espace de base.
				 */
				NkVec3f Transform(const NkVec3f &point) const noexcept {
					return orientation * point + position;
				}

				// Composition : le résultat localise « other » exprimée dans CETTE
				// pose, dans l'espace de base de celle-ci (this ∘ other).
				/**
				 * @fn operator*
				 * @brief Compose deux poses (this ∘ other) : localise « other », exprimée dans cette pose, dans
				 * l'espace de base.
				 * @param other La pose exprimée dans le repère de cette pose.
				 * @return La pose composée, orientation renormalisée.
				 */
				NkXrPose operator*(const NkXrPose &other) const noexcept {
					NkXrPose result;
					result.position = Transform(other.position);
					result.orientation = (orientation * other.orientation).Normalized();
					return result;
				}

				// Pose inverse : exprime l'espace de base dans l'espace de l'entité.
				/**
				 * @fn Inverted
				 * @brief La pose inverse : exprime l'espace de base dans le repère de l'entité.
				 * @return La pose inverse.
				 */
				NkXrPose Inverted() const noexcept {
					NkXrPose result;
					result.orientation = orientation.Conjugate();
					result.orientation = result.orientation.Normalized();
					result.position = result.orientation * (position * -1.f);
					return result;
				}
		};

		// ── Vitesses d'une pose ──────────────────────────────────────────────
		/**
		 * @struct NkXrVelocity
		 * @brief Les vitesses d'une pose : linéaire (m/s) et angulaire (axe × rad/s), dans l'espace de base.
		 * @ingroup NKXR
		 */
		struct NkXrVelocity {
				NkVec3f linear{0.f, 0.f, 0.f};	///< m/s dans l'espace de base.
				NkVec3f angular{0.f, 0.f, 0.f}; ///< rad/s, axe*vitesse, espace de base.
		};

		// Vitesse angulaire moyenne entre deux orientations séparées de dt
		// secondes : axe-angle du delta (to * from^-1, delta dans l'espace de
		// BASE — cohérent avec l'extrapolation ci-dessous), divisé par dt.
		/**
		 * @fn NkXrAngularVelocity
		 * @brief La vitesse angulaire moyenne entre deux orientations séparées de dtSeconds (axe-angle du delta, chemin
		 * court).
		 * @param from L'orientation de départ.
		 * @param to L'orientation d'arrivée.
		 * @param dtSeconds L'écart de temps, en secondes.
		 * @return Le vecteur axe × vitesse (rad/s) dans l'espace de base ; nul si dtSeconds <= 0 ou si l'angle est
		 * négligeable.
		 */
		inline NkVec3f NkXrAngularVelocity(const NkQuatf &from, const NkQuatf &to, float32 dtSeconds) noexcept {
			if (dtSeconds <= 0.f) {
				return NkVec3f(0.f, 0.f, 0.f);
			}

			NkQuatf delta = (to * from.Conjugate()).Normalized();

			// Les deux hémisphères du quaternion codent la même rotation ; on
			// force le chemin court, sinon un delta minuscule peut se lire
			// comme un tour presque complet dans l'autre sens.
			if (delta.w < 0.f) {
				delta = NkQuatf(-delta.x, -delta.y, -delta.z, -delta.w);
			}

			const float32 angleRad = delta.Angle().Rad();
			if (angleRad <= 1e-6f) {
				return NkVec3f(0.f, 0.f, 0.f);
			}

			return delta.Axis() * (angleRad / dtSeconds);
		}

		// Extrapole une pose de dt secondes avec des vitesses constantes.
		/**
		 * @fn NkXrExtrapolate
		 * @brief Extrapole une pose de dtSeconds, à vitesses constantes.
		 * @param pose La pose de départ.
		 * @param velocity Les vitesses linéaire et angulaire, dans l'espace de base.
		 * @param dtSeconds La durée d'extrapolation, en secondes (négative : vers le passé).
		 * @return La pose extrapolée, orientation renormalisée.
		 */
		inline NkXrPose NkXrExtrapolate(const NkXrPose &pose, const NkXrVelocity &velocity,
										float32 dtSeconds) noexcept {
			NkXrPose result = pose;
			result.position = pose.position + velocity.linear * dtSeconds;
			const float32 speedRad = velocity.angular.Len();
			if (speedRad > 1e-6f) {
				const NkVec3f axis = velocity.angular * (1.f / speedRad);

				// Delta en espace de BASE : il se compose à GAUCHE de
				// l'orientation courante (même convention que la mesure).
				const NkQuatf delta(math::NkAngle::FromRad(speedRad * dtSeconds), axis);
				result.orientation = (delta * pose.orientation).Normalized();
			}

			return result;
		}

		// ── Pose horodatée : l'unité de tracking ─────────────────────────────
		/**
		 * @struct NkXrTimedPose
		 * @brief Une pose horodatée avec ses vitesses : l'unité de tracking que rendent les backends.
		 * @ingroup NKXR
		 */
		struct NkXrTimedPose {
				NkXrPose pose{};
				NkXrVelocity velocity{};
				NkXrTime time = 0;

				// Pose prédite à l'instant demandé. La fenêtre d'extrapolation est
				// bornée : au-delà de 100 ms le modèle « vitesses constantes » ment
				// plus qu'il n'aide (et OpenXR borne pareil côté runtimes).
				/**
				 * @fn PredictAt
				 * @brief La pose prédite à l'instant when, extrapolée depuis time ; l'écart est borné à ± 100 ms.
				 * @param when L'instant voulu (en général predictedDisplayTime).
				 * @return La pose prédite.
				 */
				NkXrPose PredictAt(NkXrTime when) const noexcept {
					float32 dt = float32(float64(when - time) * 1e-9);
					dt = math::NkClamp(dt, -0.1f, 0.1f);
					return NkXrExtrapolate(pose, velocity, dt);
				}
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRPOSE_H__
