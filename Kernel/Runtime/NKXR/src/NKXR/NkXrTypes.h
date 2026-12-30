/**
 * @file NkXrTypes.h
 * @brief Les types de base du runtime XR : temps, yeux, espaces, états de session, champ de vision, vues, et la
 *        projection asymétrique.
 * @details Types fondamentaux du runtime XR de Nkentseu : temps XR, yeux, champs de
 *            vision asymétriques, vues par œil, état de frame, états de session.
 *
 *          Caractéristiques :
 *            - ZÉRO STL : repose sur NKMath/NKCore uniquement.
 *            - Conventions spatiales : MAIN DROITE, l'avant regarde -Z, +Y vers le
 *              haut, +X vers la droite (mêmes conventions qu'OpenXR ET que la matrice
 *              de vue du moteur : NkMat4::LookAt regarde -Z). Attention : le +Z de
 *              NkQuat::Forward() est l'ARRIÈRE d'une pose XR, d'où les helpers
 *              NkXrForward/NkXrUp/NkXrRight qui fixent la convention une fois pour
 *              toutes au lieu de la laisser se redécider à chaque appelant.
 *            - Les angles de FOV sont en RADIANS signés (left/down négatifs), comme
 *              XrFovf : c'est la seule représentation qui décrit un frustum décentré
 *              sans perte, et elle rend la symétrie testable (left == -right).
 *
 *          Algorithmes implémentés :
 *            - Projection perspective ASYMÉTRIQUE depuis 4 demi-angles (l'équivalent
 *              de xrCreateProjectionFov) : absente de NKMath, écrite ici pour ne pas
 *              toucher un module partagé par tout le moteur.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKXRTYPES_H__
#define __NKENTSEU_XR_NKXRTYPES_H__

#include "NKMath/NKMath.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace xr {

		// clang-format off
		using nkentseu::float32;
		using nkentseu::float64;
		using nkentseu::int64;
		using nkentseu::int32;
		using nkentseu::uint32;
		using nkentseu::uint64;
		using nkentseu::uint8;
		using nkentseu::math::NkVec2f;
		using nkentseu::math::NkVec3f;
		using nkentseu::math::NkVec4f;
		using nkentseu::math::NkMat4f;
		using nkentseu::math::NkQuatf;
		// clang-format on

		// ── Temps XR ─────────────────────────────────────────────────────────
		// Nanosecondes monotones, origine arbitraire (celle de NkChrono).
		// Entier signé et non flottant : les horodatages servent à des
		// SOUSTRACTIONS (prédiction) où l'erreur d'un float32 serait déjà
		// visible, et OpenXR (XrTime) impose de toute façon l'entier 64 bits
		// autant que l'étage 2 n'ait aucune conversion à inventer.
		/**
		 * @typedef NkXrTime
		 * @brief Horodatage XR : nanosecondes monotones sur 64 bits signés, origine arbitraire (celle de NkChrono).
		 */
		using NkXrTime = int64;

		// ── Yeux ─────────────────────────────────────────────────────────────
		/**
		 * @enum NkXrEye
		 * @brief L'œil d'une vue stéréo : gauche (0) ou droit (1), sert d'indice dans les tableaux de NK_XR_EYE_COUNT
		 * vues.
		 * @ingroup NKXR
		 */
		enum class NkXrEye : uint8 {
			NK_XrEye_Left = 0, ///< Œil gauche.
			NK_XrEye_Right = 1, ///< Œil droit.
		};

		/** @brief Le nombre d'yeux d'une vue stéréo (2), taille des tableaux de vues. */
		inline constexpr uint32 NK_XR_EYE_COUNT = 2u;

		// ── Types d'espace de référence ──────────────────────────────────────
		// Les trois espaces d'OpenXR, car ce sont les trois besoins réels :
		//   VIEW  = solidaire de la tête (HUD, réticule) ;
		//   LOCAL = origine à la pose initiale de la tête (expérience assise) ;
		//   STAGE = origine au SOL, au centre de la zone de jeu (roomscale).
		/**
		 * @enum NkXrSpaceType
		 * @brief Les trois espaces de référence d'OpenXR : VIEW (tête), LOCAL (pose initiale, assis), STAGE (sol,
		 * roomscale).
		 * @ingroup NKXR
		 */
		enum class NkXrSpaceType : uint8 {
			NK_XrSpaceType_View = 0, ///< Solidaire de la tête.
			NK_XrSpaceType_Local = 1, ///< Origine à la pose initiale de la tête.
			NK_XrSpaceType_Stage = 2, ///< Origine au sol, au centre de la zone de jeu.
		};

		// ── Cycle de vie de session ──────────────────────────────────────────
		// Machine d'états d'OpenXR, conservée telle quelle DÈS le simulateur :
		// c'est en la vivant à l'étage 0 que la démo sera déjà correcte quand
		// le backend Quest arrivera (une app qui ignore STOPPING est tuée par
		// le runtime du casque, autant l'apprendre sur desktop).
		/**
		 * @enum NkXrSessionState
		 * @brief Les états d'une session XR, la machine d'états d'OpenXR gardée telle quelle (IDLE à EXITING).
		 * @ingroup NKXR
		 */
		enum class NkXrSessionState : uint8 {
			NK_XrSessionState_Idle = 0,			///< Créée, système pas encore prêt.
			NK_XrSessionState_Ready = 1,		///< Le système accepte Begin().
			NK_XrSessionState_Synchronized = 2, ///< La boucle de frame est calée.
			NK_XrSessionState_Visible = 3,		///< Rendu affiché, entrées PAS routées.
			NK_XrSessionState_Focused = 4,		///< Affiché + entrées routées à l'app.
			NK_XrSessionState_Stopping = 5,		///< L'app DOIT appeler End().
			NK_XrSessionState_Exiting = 6,		///< Fin définitive demandée.
		};

		// ── Événements de session ────────────────────────────────────────────
		/**
		 * @enum NkXrEventType
		 * @brief Le genre d'un événement de session : aucun, ou changement d'état.
		 * @ingroup NKXR
		 */
		enum class NkXrEventType : uint8 {
			NK_XrEventType_None = 0, ///< Aucun événement.
			NK_XrEventType_State_Changed = 1, ///< L'état de la session a changé.
		};

		/**
		 * @struct NkXrEvent
		 * @brief Un événement de session : son genre, le nouvel état et l'instant (NkXrTime) où il s'est produit.
		 * @ingroup NKXR
		 */
		struct NkXrEvent {
				NkXrEventType type = NkXrEventType::NK_XrEventType_None; ///< Genre de l'événement.
				NkXrSessionState state = NkXrSessionState::NK_XrSessionState_Idle; ///< Le nouvel état.
				NkXrTime time = 0; ///< Instant de l'événement.
		};

		// ── Champ de vision asymétrique (radians signés) ─────────────────────
		// angleLeft/angleDown sont NÉGATIFS pour un frustum qui s'étend à
		// gauche/en bas : la convention XrFovf, gardée à l'identique pour que
		// l'étage 2 recopie les valeurs du runtime sans transformation.
		/**
		 * @struct NkXrFov
		 * @brief Le champ de vision d'un œil : quatre demi-angles en radians signés (gauche et bas négatifs), comme
		 * XrFovf.
		 * @ingroup NKXR
		 */
		struct NkXrFov {
				float32 angleLeft = 0.f; ///< Demi-angle gauche, négatif.
				float32 angleRight = 0.f; ///< Demi-angle droit.
				float32 angleUp = 0.f; ///< Demi-angle haut.
				float32 angleDown = 0.f; ///< Demi-angle bas, négatif.

				// Frustum symétrique depuis deux demi-angles positifs (radians).
				/**
				 * @fn Symmetric
				 * @brief Construit un champ symétrique à partir de deux demi-angles positifs.
				 * @param halfHorizontal Demi-angle horizontal, en radians, positif.
				 * @param halfVertical Demi-angle vertical, en radians, positif.
				 * @return Le champ { -halfHorizontal, halfHorizontal, halfVertical, -halfVertical }.
				 */
				static constexpr NkXrFov Symmetric(float32 halfHorizontal, float32 halfVertical) noexcept {
					return NkXrFov{-halfHorizontal, halfHorizontal, halfVertical, -halfVertical};
				}

				/**
				 * @fn IsSymmetric
				 * @brief Dit si le champ est symétrique (gauche = -droite et bas = -haut, égalité exacte).
				 * @return true si les deux paires d'angles sont opposées.
				 */
				constexpr bool IsSymmetric() const noexcept {
					return angleLeft == -angleRight && angleDown == -angleUp;
				}
		};

		// ── Vue d'un œil : pose + FOV ────────────────────────────────────────
		// Ce que LocateViews rend pour chaque œil, l'équivalent de XrView.
		/**
		 * @struct NkXrView
		 * @brief La vue d'un œil rendue par LocateViews : position, orientation et champ de vision, l'équivalent de
		 * XrView.
		 * @ingroup NKXR
		 */
		struct NkXrView {
				/// @brief Pose de l'œil DANS l'espace de référence demandé.
				NkVec3f position{0.f, 0.f, 0.f};
				NkQuatf orientation{}; ///< Orientation de l'œil.
				NkXrFov fov{}; ///< Champ de vision de l'œil.
		};

		// ── État de frame (WaitFrame) ────────────────────────────────────────
		/**
		 * @struct NkXrFrameState
		 * @brief L'état d'une frame rendu par WaitFrame : instant d'affichage prédit, période, et s'il faut rendre.
		 * @ingroup NKXR
		 */
		struct NkXrFrameState {
				/// @brief Instant PRÉDIT d'affichage : c'est pour CET instant que les poses
				/// doivent être demandées, pas pour « maintenant » : sinon l'image
				/// est en retard d'une frame sur la tête (la nausée vient de là).
				NkXrTime predictedDisplayTime = 0;
				NkXrTime predictedDisplayPeriod = 0; ///< Période d'affichage prédite.

				/// @brief false = ne pas rendre (fenêtre réduite, casque posé) : soumettre
				/// quand même EndFrame pour garder la boucle synchronisée.
				bool shouldRender = false;
		};

		// ── Configuration recommandée d'une vue ──────────────────────────────
		/**
		 * @struct NkXrViewConfigView
		 * @brief La taille d'image recommandée pour une vue, en pixels.
		 * @ingroup NKXR
		 */
		struct NkXrViewConfigView {
				uint32 recommendedWidth = 0; ///< Largeur recommandée, en pixels.
				uint32 recommendedHeight = 0; ///< Hauteur recommandée, en pixels.
		};

		// ── Description du système XR ────────────────────────────────────────
		/**
		 * @struct NkXrSystemInfo
		 * @brief La description du système XR : nom lisible, taille recommandée par œil, écart des pupilles en mètres.
		 * @ingroup NKXR
		 */
		struct NkXrSystemInfo {
				/// @brief Nom lisible du « matériel » (simulateur : « NKXR Simulator »).
				const char *systemName = "";
				NkXrViewConfigView views[NK_XR_EYE_COUNT]{}; ///< Taille recommandée, par œil.
				float32 ipdMeters = 0.063f; ///< Écart interpupillaire, en mètres.
		};

		// ── Conventions directionnelles d'une orientation XR ─────────────────
		// L'avant XR est -Z ; NkQuat::Forward() du moteur rend +Z. Ces trois
		// fonctions sont l'UNIQUE endroit où cette réconciliation existe.
		/**
		 * @fn NkXrForward
		 * @brief L'avant d'une orientation XR : l'axe -Z tourné (NkQuat::Forward() rend +Z, l'arrière d'une pose XR).
		 * @param orientation L'orientation de la pose.
		 * @return Le vecteur unitaire de l'avant, dans le même espace que l'orientation.
		 */
		NK_FORCE_INLINE NkVec3f NkXrForward(const NkQuatf &orientation) noexcept {
			return orientation * NkVec3f(0.f, 0.f, -1.f);
		}

		/**
		 * @fn NkXrUp
		 * @brief Le haut d'une orientation XR : l'axe +Y tourné.
		 * @param orientation L'orientation de la pose.
		 * @return Le vecteur unitaire du haut.
		 */
		NK_FORCE_INLINE NkVec3f NkXrUp(const NkQuatf &orientation) noexcept {
			return orientation * NkVec3f(0.f, 1.f, 0.f);
		}

		/**
		 * @fn NkXrRight
		 * @brief La droite d'une orientation XR : l'axe +X tourné.
		 * @param orientation L'orientation de la pose.
		 * @return Le vecteur unitaire de la droite.
		 */
		NK_FORCE_INLINE NkVec3f NkXrRight(const NkQuatf &orientation) noexcept {
			return orientation * NkVec3f(1.f, 0.f, 0.f);
		}

		// ── Projection perspective asymétrique ───────────────────────────────
		// L'équivalent de xrCreateProjectionFov : matrice colonne-majeure,
		// main droite (w_clip = -z_vue), profondeur [-1,1] (GL) ou [0,1]
		// (Vulkan/DX) selon depthZeroToOne : le même interrupteur que
		// NkMat4::Perspective pour que les deux se substituent sans surprise.
		// Vit dans NKXR et pas dans NKMath : un HMD est le seul consommateur
		// de frustums décentrés aujourd'hui, et NKMath est partagé par tout.
		/**
		 * @fn NkXrProjectionFromFov
		 * @brief La projection perspective asymétrique d'un champ de vision, l'équivalent de xrCreateProjectionFov.
		 *   Matrice colonne-majeure, main droite (w_clip = -z_vue).
		 * @param fov Le champ de vision de l'œil (radians signés).
		 * @param nearPlane Distance du plan proche, en mètres, positive.
		 * @param farPlane Distance du plan lointain, en mètres, plus grande que nearPlane.
		 * @param depthZeroToOne true : profondeur [0, 1] (Vulkan, DX) ; false : [-1, 1] (OpenGL).
		 * @return La matrice de projection.
		 */
		inline NkMat4f NkXrProjectionFromFov(const NkXrFov &fov, float32 nearPlane, float32 farPlane,
											 bool depthZeroToOne) noexcept {
			const float32 tanLeft = math::NkTan(fov.angleLeft);
			const float32 tanRight = math::NkTan(fov.angleRight);
			const float32 tanUp = math::NkTan(fov.angleUp);
			const float32 tanDown = math::NkTan(fov.angleDown);
			const float32 tanWidth = tanRight - tanLeft;
			const float32 tanHeight = tanUp - tanDown;

			// NkMat4f() est la matrice NULLE (pas l'identité) : exactement la
			// base voulue ici, on ne pose que les 8 coefficients non nuls.
			NkMat4f result;
			result.mat[0][0] = 2.f / tanWidth;
			result.mat[1][1] = 2.f / tanHeight;

			// Le décentrage vit dans la 3e colonne : il se multiplie par z_vue
			// et déplace le centre du frustum sans cisailler l'image.
			result.mat[2][0] = (tanRight + tanLeft) / tanWidth;
			result.mat[2][1] = (tanUp + tanDown) / tanHeight;
			result.mat[2][3] = -1.f;
			if (depthZeroToOne) {
				result.mat[2][2] = farPlane / (nearPlane - farPlane);
				result.mat[3][2] = (farPlane * nearPlane) / (nearPlane - farPlane);
			} else {
				result.mat[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);
				result.mat[3][2] = (2.f * farPlane * nearPlane) / (nearPlane - farPlane);
			}

			return result;
		}

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRTYPES_H__
