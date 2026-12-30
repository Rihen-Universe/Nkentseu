// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkXrSimulatorBackend.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le backend du casque simulé sur ordinateur, sur lequel tournent tous les tests.
 * @ingroup NKXR
 */
//
// NkXrSimulatorBackend.h
// =============================================================================
// Description :
//   Le backend n°1 de NKXR : un casque SIMULÉ sur desktop. Souris = tête
//   (delta brut, sans accélération OS), ZQSD/WASD = déplacement, stéréo côte
//   à côte à charge de l'application. Aucun matériel requis : c'est lui qui
//   force la bonne abstraction et c'est sur lui que tournent tous les tests.
//
// Caractéristiques :
//   - Tête = yaw/pitch NON bornés par NkAngle (stockés en radians bruts :
//     le wrap (-180,180] de NkAngle casserait un yaw cumulé) ; pitch clampé
//     à ±89° AVANT construction des angles.
//   - Orientation construite par MATRICES (RotY * RotX) puis convertie en
//     quaternion : l'ordre de composition matriciel est sans ambiguïté,
//     contrairement au sens de lecture de l'operator* des quaternions.
//   - Tracking horodaté avec vitesses → la prédiction à predictedDisplayTime
//     est RÉELLE (extrapolation), et une latence simulée peut être injectée
//     pour vérifier qu'elle compense (NK_XR_SIM_LATENCY_MS).
//   - Pose scriptable par variable d'environnement pour les captures
//     déterministes de la boucle d'agent (NK_XR_SIM_POSE).
//
// Crochets d'environnement (tous optionnels) :
//   NK_XR_SIM_POSE="yaw,pitch,x,y,z"  pose FIGÉE (degrés, mètres) — entrées ignorées
//   NK_XR_SIM_LATENCY_MS=<f>          latence de tracking simulée (défaut 0)
//   NK_XR_SIM_HZ=<f>                  cadence d'affichage simulée (défaut 72)
//   NK_XR_SIM_FOV="l,r,u,d"           FOV œil GAUCHE en degrés signés (défaut :
//                                     symétrique, dérivé de l'aspect fenêtre)
//   NK_XR_SIM_IPD=<f>                 écart interpupillaire en mètres
//   NK_XR_SIM_EYE_HEIGHT=<f>          hauteur des yeux au départ (défaut 1,70 m)
//   NK_XR_SIM_SPEED=<f>               vitesse de déplacement m/s (défaut 2,5)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKXRSIMULATORBACKEND_H__
#define __NKENTSEU_XR_NKXRSIMULATORBACKEND_H__

#include "NKXR/NkIXrBackend.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKEvent/NkEventSystem.h"

namespace nkentseu {
	namespace xr {

		/**
		 * @class NkXrSimulatorBackend
		 * @brief Le backend du casque SIMULÉ sur ordinateur : souris = tête, ZQSD/WASD = déplacement, stéréo côte à
		 * côte rendue par l'application. Aucun matériel : tous les tests tournent sur lui ; tracking horodaté avec
		 * vitesses et latence simulée.
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrSimulatorBackend.md
		 * @ingroup NKXR
		 */
		class NkXrSimulatorBackend final : public NkIXrBackend {
			public:
				/** @brief Construit un casque simulé inactif ; la fabrique l'initialise. */
				NkXrSimulatorBackend() = default;

				/** @brief Détruit le casque simulé ; la fabrique appelle Shutdown avant. */
				~NkXrSimulatorBackend() override = default;

				/** @brief Version simulateur de NkIXrBackend::Initialize (le contrat y est décrit). */
				bool Initialize(const NkXrSessionDesc &desc) override;

				/** @brief Version simulateur de NkIXrBackend::Shutdown (le contrat y est décrit). */
				void Shutdown() override;

				/** @brief Version simulateur de NkIXrBackend::GetSystemInfo (le contrat y est décrit). */
				NkXrSystemInfo GetSystemInfo() const override;

				/** @brief Version simulateur de NkIXrBackend::GetState (le contrat y est décrit). */
				NkXrSessionState GetState() const override;

				/** @brief Version simulateur de NkIXrBackend::PollEvent (le contrat y est décrit). */
				bool PollEvent(NkXrEvent &outEvent) override;

				/** @brief Version simulateur de NkIXrBackend::BeginSession (le contrat y est décrit). */
				bool BeginSession() override;

				/** @brief Version simulateur de NkIXrBackend::EndSession (le contrat y est décrit). */
				bool EndSession() override;

				/** @brief Version simulateur de NkIXrBackend::RequestExit (le contrat y est décrit). */
				void RequestExit() override;

				/** @brief Version simulateur de NkIXrBackend::WaitFrame (le contrat y est décrit). */
				bool WaitFrame(NkXrFrameState &outState) override;

				/** @brief Version simulateur de NkIXrBackend::BeginFrame (le contrat y est décrit). */
				bool BeginFrame() override;

				/** @brief Version simulateur de NkIXrBackend::EndFrame (le contrat y est décrit). */
				bool EndFrame(const NkXrFrameEndInfo &info) override;

				/** @brief Version simulateur de NkIXrBackend::LocateViews (le contrat y est décrit). */
				bool LocateViews(NkXrSpaceType space, NkXrTime displayTime,
								 NkXrView outViews[NK_XR_EYE_COUNT]) override;

				/** @brief Version simulateur de NkIXrBackend::LocateSpace (le contrat y est décrit). */
				bool LocateSpace(NkXrSpaceType space, NkXrSpaceType base, NkXrTime time, NkXrPose &outPose) override;

				/** @brief Version simulateur de NkIXrBackend::AttachActions (le contrat y est décrit). */
				void AttachActions(const NkXrActionDesc *actions, uint32 count) override;

				/** @brief Version simulateur de NkIXrBackend::SyncActions (le contrat y est décrit). */
				bool SyncActions(NkXrTime now) override;

				/** @brief Version simulateur de NkIXrBackend::GetActionStateBool (le contrat y est décrit). */
				bool GetActionStateBool(NkXrActionHandle handle, NkXrActionStateBool &outState) override;

				/** @brief Version simulateur de NkIXrBackend::GetActionStateFloat (le contrat y est décrit). */
				bool GetActionStateFloat(NkXrActionHandle handle, NkXrActionStateFloat &outState) override;

				/** @brief Version simulateur de NkIXrBackend::GetActionStateVec2 (le contrat y est décrit). */
				bool GetActionStateVec2(NkXrActionHandle handle, NkXrActionStateVec2 &outState) override;

				/** @brief Version simulateur de NkIXrBackend::LocateActionPose (le contrat y est décrit). */
				bool LocateActionPose(NkXrActionHandle handle, NkXrSpaceType space, NkXrTime time,
									  NkXrPose &outPose) override;

				// ── Crochets de test (déterministes, sans fenêtre) ───────────
				// Poser la tête directement — ce que fait NK_XR_SIM_POSE, mais
				// pilotable depuis un test numérique sans environnement.
				/**
				 * @fn DebugSetHead
				 * @brief Crochet de test : pose la tête directement (téléportation), sans fenêtre ni environnement ; la
				 * vitesse est remise à zéro.
				 * @param yawRad Le lacet, en radians, non borné.
				 * @param pitchRad Le tangage, en radians, borné à ± 89°.
				 * @param positionStage La position de la tête dans l'espace STAGE, en mètres.
				 */
				void DebugSetHead(float32 yawRad, float32 pitchRad, const NkVec3f &positionStage);

				// Injecter un échantillon de tracking horodaté (pour tester la
				// prédiction sans dépendre de l'horloge réelle).
				/**
				 * @fn DebugPushSample
				 * @brief Crochet de test : injecte un échantillon de tracking horodaté ; les vitesses se déduisent de
				 * l'échantillon précédent.
				 * @param poseStage La pose de la tête dans l'espace STAGE.
				 * @param time L'instant de l'échantillon.
				 */
				void DebugPushSample(const NkXrPose &poseStage, NkXrTime time);

			private:
				// Recalcule la pose de tête depuis yaw/pitch/position et pousse
				// l'échantillon horodaté (vitesses déduites du précédent).
				void PushHeadSample(NkXrTime now);

				// Échantillon de tracking effectif à « now » compte tenu de la
				// latence simulée.
				const NkXrTimedPose &SampleAt(NkXrTime now) const;

				// Pose de l'origine de « space » exprimée en STAGE, à « time ».
				bool SpaceInStage(NkXrSpaceType space, NkXrTime time, NkXrPose &outPose) const;
				void QueueStateChange(NkXrSessionState newState, NkXrTime now);
				NkXrFov EyeFov(NkXrEye eye) const;

				NkXrSessionDesc mDesc{};
				NkXrSessionState mState = NkXrSessionState::NK_XrSessionState_Idle;

				// File d'événements : anneau fixe — le producteur (nous) et le
				// consommateur (l'app) vivent sur le même thread, 16 suffisent.
				static constexpr uint32 kMaxEvents = 16u;
				NkXrEvent mEvents[kMaxEvents]{};
				uint32 mEventHead = 0u;
				uint32 mEventCount = 0u;

				// ── Souris brute ACCUMULÉE ───────────────────────────────────
				// NkInput.MouseRawDeltaX/Y garde le delta du DERNIER événement
				// sans jamais le remettre à zéro (constaté dans NkEventState :
				// OnRaw écrase, personne ne consomme) : l'intégrer chaque
				// frame fait dériver la tête toute seule dès que la souris
				// s'arrête. On s'abonne donc aux NkMouseRawEvent et on
				// accumule NOUS-MÊMES, consommé une fois par WaitFrame.
				NkCallbackGuard mRawMouseGuard;
				int32 mAccumRawDX = 0;
				int32 mAccumRawDY = 0;

				// ── Tête simulée ─────────────────────────────────────────────
				float32 mYawRad = 0.f;
				float32 mPitchRad = 0.f;
				NkVec3f mPositionStage{0.f, 1.70f, 0.f};
				bool mFixedPose = false;

				// Historique de tracking (anneau) : nécessaire dès qu'une
				// latence est simulée, et c'est lui qui porte les vitesses.
				static constexpr uint32 kMaxSamples = 64u;
				NkXrTimedPose mSamples[kMaxSamples]{};
				uint32 mSampleHead = 0u; ///< Index du plus récent.
				uint32 mSampleCount = 0u;

				// Ancre LOCAL : pose de tête (yaw seul) capturée à Begin().
				NkXrPose mLocalAnchor{};

				// ── Cadence et frame ─────────────────────────────────────────
				NkXrTime mDisplayPeriod = 0;
				NkXrTime mLastWaitTime = 0;
				NkXrTime mPredictedDisplayTime = 0;
				bool mFrameBegun = false;
				uint64 mFrameIndex = 0u;

				// ── Réglages ─────────────────────────────────────────────────
				float32 mIpdMeters = 0.063f;
				float32 mEyeHeight = 1.70f;
				float32 mMoveSpeed = 2.5f;
				float32 mLatencySeconds = 0.f;
				bool mFovFromEnv = false;
				NkXrFov mLeftFov{}; ///< Valide si mFovFromEnv.

				// ── Actions attachées ────────────────────────────────────────
				NkVector<NkXrActionDesc> mActions;
				NkVector<NkXrActionStateBool> mBoolStates;
				NkVector<NkXrActionStateFloat> mFloatStates;
				NkVector<NkXrActionStateVec2> mVec2States;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRSIMULATORBACKEND_H__
