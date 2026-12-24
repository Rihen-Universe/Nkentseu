/**
 * @file NkXrOpenXRBackend.h
 * @brief Le backend des vrais casques, par OpenXR, chargé à l'exécution.
 * @ingroup NKXR
 */
//
// NkXrOpenXRBackend.h
// =============================================================================
// Description :
//   Le backend n°2 de NKXR : les VRAIS casques, via le protocole OpenXR
//   (Quest, Pico, runtimes PC). Étape 2a livrée ici : chargement DYNAMIQUE,
//   négociation, instance, système, tailles recommandées — le « bonjour » au
//   casque. Étape 2b (liaison Vulkan : session, swapchains, boucle de frame)
//   viendra ensuite ; chaque appel non couvert le DIT au journal au lieu de
//   faire semblant.
//
// Caractéristiques :
//   - AUCUN link statique : le loader (openxr_loader.dll / libopenxr_loader.so
//     de Meta sur Quest) est chargé à l'exécution — le pattern XInput du
//     moteur, qui évite qu'une DLL absente empêche l'exe de DÉMARRER.
//   - À défaut de loader, sur Windows, DÉCOUVERTE DIRECTE du runtime actif
//     (registre Khronos → manifeste json → bibliothèque → négociation) :
//     code Nkentseu, ce qui permet de tester sans expédier de loader.
//   - Ce header n'expose AUCUN type OpenXR : l'état vit dans un struct opaque
//     alloué par le .cpp — les consommateurs de NKXR ne voient jamais
//     l'API C d'OpenXR, c'est la frontière promise par la mission.
//
// Crochets d'environnement :
//   NK_XR_OPENXR_LOADER=<chemin>   bibliothèque loader à charger en priorité
//
// Auteur   : Rihen
// Copyright: (c) 2024-2026 Rihen. Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKXROPENXRBACKEND_H__
#define __NKENTSEU_XR_NKXROPENXRBACKEND_H__

#include "NKXR/NKIXrBackend.h"

namespace nkentseu {
	namespace xr {

		/**
		 * @brief Le backend des VRAIS casques, par le protocole OpenXR (Quest, Pico, runtimes PC), chargé dynamiquement.
		 *   Aucun type OpenXR n'est exposé : l'état vit dans une structure opaque du .cpp.
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrOpenXRBackend.md
		 * @ingroup NKXR
		 */
		class NkXrOpenXRBackend final : public NKIXrBackend {
			public:
				/** @brief Construit un backend OpenXR inactif ; la fabrique l'initialise. */
				NkXrOpenXRBackend() = default;

				/** @brief Détruit le backend OpenXR ; appelle Shutdown, qui libère ce qui reste de son état. */
				~NkXrOpenXRBackend() override;

				/** @brief Version OpenXR de NKIXrBackend::Initialize (le contrat y est décrit). */
				bool Initialize(const NkXrSessionDesc &desc) override;

				/** @brief Version OpenXR de NKIXrBackend::Shutdown (le contrat y est décrit). */
				void Shutdown() override;

				// Liaison Vulkan (étape 2b) : le runtime dicte, NKRHI exécute.
				/** @brief Version OpenXR de NKIXrBackend::GetVulkanRequirements (le contrat y est décrit). */
				bool GetVulkanRequirements(NkXrVulkanRequirements &outRequirements) override;

				/** @brief Version OpenXR de NKIXrBackend::GetVulkanPhysicalDevice (le contrat y est décrit). */
				void *GetVulkanPhysicalDevice(void *vkInstance) override;

				/** @brief Version OpenXR de NKIXrBackend::BindVulkan (le contrat y est décrit). */
				bool BindVulkan(const NkXrVulkanBinding &binding) override;

				// 2b.2 : les images du compositeur + la copie de nos yeux vers
				// elles + la couche de projection au EndFrame.
				/** @brief Version OpenXR de NKIXrBackend::CreateHmdSwapchains (le contrat y est décrit). */
				bool CreateHmdSwapchains(uint32 width, uint32 height) override;

				/** @brief Version OpenXR de NKIXrBackend::SubmitEyes (le contrat y est décrit). */
				bool SubmitEyes(const NkXrView views[NK_XR_EYE_COUNT], uint64 nativeImageLeft,
								uint64 nativeImageRight, uint32 width, uint32 height, uint64 depthLeft,
								uint64 depthRight, float32 nearZ, float32 farZ) override;

				/** @brief Version OpenXR de NKIXrBackend::GetSystemInfo (le contrat y est décrit). */
				NkXrSystemInfo GetSystemInfo() const override;

				/** @brief Version OpenXR de NKIXrBackend::GetState (le contrat y est décrit). */
				NkXrSessionState GetState() const override;

				/** @brief Version OpenXR de NKIXrBackend::PollEvent (le contrat y est décrit). */
				bool PollEvent(NkXrEvent &outEvent) override;

				/** @brief Version OpenXR de NKIXrBackend::BeginSession (le contrat y est décrit). */
				bool BeginSession() override;

				/** @brief Version OpenXR de NKIXrBackend::EndSession (le contrat y est décrit). */
				bool EndSession() override;

				/** @brief Version OpenXR de NKIXrBackend::RequestExit (le contrat y est décrit). */
				void RequestExit() override;

				/** @brief Version OpenXR de NKIXrBackend::WaitFrame (le contrat y est décrit). */
				bool WaitFrame(NkXrFrameState &outState) override;

				/** @brief Version OpenXR de NKIXrBackend::BeginFrame (le contrat y est décrit). */
				bool BeginFrame() override;

				/** @brief Version OpenXR de NKIXrBackend::EndFrame (le contrat y est décrit). */
				bool EndFrame(const NkXrFrameEndInfo &info) override;

				/** @brief Version OpenXR de NKIXrBackend::LocateViews (le contrat y est décrit). */
				bool LocateViews(NkXrSpaceType space, NkXrTime displayTime, NkXrView outViews[NK_XR_EYE_COUNT]) override;

				/** @brief Version OpenXR de NKIXrBackend::LocateSpace (le contrat y est décrit). */
				bool LocateSpace(NkXrSpaceType space, NkXrSpaceType base, NkXrTime time, NkXrPose &outPose) override;

				/** @brief Version OpenXR de NKIXrBackend::AttachActions (le contrat y est décrit). */
				void AttachActions(const NkXrActionDesc *actions, uint32 count) override;

				/** @brief Version OpenXR de NKIXrBackend::SyncActions (le contrat y est décrit). */
				bool SyncActions(NkXrTime now) override;

				/** @brief Version OpenXR de NKIXrBackend::ApplyHaptic (le contrat y est décrit). */
				bool ApplyHaptic(NkXrActionHandle handle, float32 amplitude, float32 durationSeconds,
								 float32 frequencyHz) override;
				/** @brief Version OpenXR de NKIXrBackend::LocateHand (le contrat y est décrit). */
				bool LocateHand(NkXrHandSide side, NkXrSpaceType space, NkXrTime time, NkXrHand &outHand) override;

				/** @brief Version OpenXR de NKIXrBackend::GetPerfMetrics (le contrat y est décrit). */
				bool GetPerfMetrics(NkXrPerfMetrics &outMetrics) override;

				/** @brief Version OpenXR de NKIXrBackend::GetDisplayRefreshRates (le contrat y est décrit). */
				uint32 GetDisplayRefreshRates(float32 *outRates, uint32 capacity) override;

				/** @brief Version OpenXR de NKIXrBackend::GetDisplayRefreshRate (le contrat y est décrit). */
				float32 GetDisplayRefreshRate() override;

				/** @brief Version OpenXR de NKIXrBackend::RequestDisplayRefreshRate (le contrat y est décrit). */
				bool RequestDisplayRefreshRate(float32 hz) override;

				/** @brief Version OpenXR de NKIXrBackend::GetVisibilityMask (le contrat y est décrit). */
				bool GetVisibilityMask(NkXrEye eye, NkXrVisibilityMask &outMask) override;

				/** @brief Version OpenXR de NKIXrBackend::GetActionStateBool (le contrat y est décrit). */
				bool GetActionStateBool(NkXrActionHandle handle, NkXrActionStateBool &outState) override;

				/** @brief Version OpenXR de NKIXrBackend::GetActionStateFloat (le contrat y est décrit). */
				bool GetActionStateFloat(NkXrActionHandle handle, NkXrActionStateFloat &outState) override;

				/** @brief Version OpenXR de NKIXrBackend::GetActionStateVec2 (le contrat y est décrit). */
				bool GetActionStateVec2(NkXrActionHandle handle, NkXrActionStateVec2 &outState) override;

				/** @brief Version OpenXR de NKIXrBackend::LocateActionPose (le contrat y est décrit). */
				bool LocateActionPose(NkXrActionHandle handle, NkXrSpaceType space, NkXrTime time, NkXrPose &outPose) override;

			private:
				// Tout l'état OpenXR (handles, pointeurs de fonctions) vit dans
				// ce struct opaque défini par le .cpp — voir « frontière ».
				struct OxrState;
				OxrState *mOxr = nullptr;

				// Crée jeu d'actions + liaisons (profils Touch et simple) puis
				// attache — appelé dès que session ET descriptions existent.
				void SetupActions();

				NkXrSessionDesc mDesc{};
				NkXrSessionState mState = NkXrSessionState::NK_XR_STATE_IDLE;
				NkXrSystemInfo mSystemInfo{};
				char mSystemName[256] = "OpenXR (non initialisé)";
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXROPENXRBACKEND_H__
