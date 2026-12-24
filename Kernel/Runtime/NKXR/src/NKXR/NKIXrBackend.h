//
// NKIXrBackend.h
// =============================================================================
// Description :
//   Le contrat qu'un backend XR doit remplir. Deux implémentations prévues :
//   le SIMULATEUR desktop (étage 0, aucun matériel) et OpenXR (étage 2,
//   Quest/Pico). L'API publique de NKXR ne doit RIEN laisser transparaître
//   du backend — c'est cette interface qui tient la frontière.
//
// Caractéristiques :
//   - Les espaces sont passés par TYPE (pas par objet) à cette frontière :
//     le backend est le seul à savoir ce qu'un espace « est » chez lui.
//   - Convention moteur : préfixe NKI pour les interfaces, destruction via
//     la fabrique (NkXrBackendFactory) qui remet le pointeur à nullptr —
//     même geste que NkDeviceFactory de NKRHI.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Copyright: (c) 2024-2026 Rihen. Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKIXRBACKEND_H__
#define __NKENTSEU_XR_NKIXRBACKEND_H__

#include "NKXR/NkXrTypes.h"
#include "NKXR/NkXrPose.h"
#include "NKXR/NkXrLayer.h"
#include "NKXR/NkXrInput.h"

namespace nkentseu {

	class NkWindow;

	namespace xr {

		// ── Choix du backend ─────────────────────────────────────────────────
		enum class NkXrBackendType : uint8 {
			NK_XR_BACKEND_SIMULATOR = 0,
			NK_XR_BACKEND_OPENXR = 1,    ///< Étage 2 — pas encore implémenté.
		};

		// ── Description de session ───────────────────────────────────────────
		// ── Réglages du casque SIMULÉ ────────────────────────────────────────
		struct NkXrSimulatorConfig {
			// Pose figée : pour les captures reproductibles (les entrées sont
			// alors ignorées). Angles en DEGRÉS, position en mètres.
			bool poseFixed = false;
			float32 yawDegrees = 0.f;
			float32 pitchDegrees = 0.f;
			NkVec3f position{ 0.f, 1.70f, 0.f };
			// FOV imposé (sinon symétrique, dérivé de l'aspect de la fenêtre).
			bool fovOverride = false;
			NkXrFov fov{};
			float32 eyeHeightMeters = 1.70f;
			float32 moveSpeed = 2.5f;      ///< m/s
			float32 latencySeconds = 0.f;  ///< latence de tracking simulée
			float32 displayHz = 72.f;
		};

		struct NkXrSessionDesc {
			NkXrBackendType backend = NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
			// Fenêtre hôte du simulateur (stéréo côte à côte + souris/clavier).
			// nullptr accepté : mode « sans tête » pour les tests numériques —
			// le simulateur tourne alors sur sa pose scriptée, sans entrées.
			NkWindow *window = nullptr;
			float32 ipdMeters = 0.063f;  ///< Écart interpupillaire.
			// Profondeur de la projection recommandée par GetSystemInfo — le
			// backend n'impose rien, il mémorise pour qui la lui demande.
			bool depthZeroToOne = false;

			// ── Réglages de restitution ──────────────────────────────────────
			// TOUT est un champ : une application (ou son interface de
			// réglages) doit pouvoir tout piloter par le code. Les variables
			// d'environnement ne sont qu'une COUCHE optionnelle par-dessus
			// (NkXrApplyEnvOverrides) réservée au développement.
			float32 renderScale = 0.85f;         ///< × la taille recommandée par œil
			bool halfRate = true;                ///< verrou demi-cadence (régularité)
			bool submitDepthLayer = true;        ///< profondeur au compositeur
			float32 requestedRefreshRateHz = 0.f;///< 0 = laisser le runtime décider
			// Chemin d'un loader OpenXR à charger en priorité (nullptr = auto).
			const char *openXrLoaderPath = nullptr;
			bool listExtensions = false;         ///< journaliser les extensions du runtime

			NkXrSimulatorConfig simulator;
		};

		// Applique par-dessus une description les variables d'environnement de
		// développement (NK_XR_*). EXPLICITE et OPTIONNEL : une application de
		// production ne l'appelle pas et garde le contrôle total par le code ;
		// un développeur l'appelle pour régler sans recompiler.
		void NkXrApplyEnvOverrides(NkXrSessionDesc &desc);

		// ── Liaison graphique Vulkan (étape 2b) ──────────────────────────────
		// Le runtime d'un casque impose ses conditions au device Vulkan : des
		// extensions d'instance et de device, et LE VkPhysicalDevice à
		// utiliser. L'application interroge le backend AVANT de créer son
		// device NKRHI, puis lui remet les handles créés. void* partout : ces
		// headers restent agnostiques, seuls les .cpp parlent Vulkan.

		struct NkXrVulkanRequirements {
			// Listes d'extensions au format OpenXR : noms séparés par des
			// espaces (c'est ce que rendent les fonctions xrGetVulkan*).
			char instanceExtensions[1024] = {};
			char deviceExtensions[1024] = {};
		};

		struct NkXrVulkanBinding {
			void *instance = nullptr;        ///< VkInstance
			void *physicalDevice = nullptr;  ///< VkPhysicalDevice
			void *device = nullptr;          ///< VkDevice
			uint32 queueFamilyIndex = 0;
			uint32 queueIndex = 0;
		};

		// ── Métriques de performance du compositeur ──────────────────────────
		// Ce que le RUNTIME mesure lui-même : mesurer d'où vient le coût au
		// lieu de le supposer (leçon des déchirures, 2026-08-12). Une valeur
		// négative = ce compteur n'est pas servi par ce runtime.
		struct NkXrPerfMetrics {
			float32 appCpuMs = -1.f;
			float32 appGpuMs = -1.f;
			float32 compositorCpuMs = -1.f;
			float32 compositorGpuMs = -1.f;
			float32 appMotionToPhotonMs = -1.f;
			int32 staleFrames = -1;   ///< Frames que le compositeur a dû réafficher.
			bool available = false;
		};

		// ── Masque de visibilité (zones invisibles à travers la lentille) ────
		// Maillage 2D en coordonnées de TANGENTE d'angle (x = tan(angle
		// horizontal), y = tan(angle vertical)) : c'est la forme que rend
		// OpenXR, et elle se projette telle quelle sur le plan near.
		struct NkXrVisibilityMask {
			NkVector<NkVec2f> vertices;
			NkVector<uint32> indices;
			bool valid = false;
		};

		// ── Le contrat backend ───────────────────────────────────────────────
		class NKIXrBackend {
			public:
				virtual ~NKIXrBackend() = default;

				virtual bool Initialize(const NkXrSessionDesc &desc) = 0;
				virtual void Shutdown() = 0;

				// Liaison graphique — défauts NEUTRES : le simulateur rend des
				// exigences vides et accepte la liaison sans rien en faire, si
				// bien qu'une app écrite pour le casque tourne telle quelle
				// sur lui. false = le backend EXIGE la liaison et ne l'a pas.
				virtual bool GetVulkanRequirements(NkXrVulkanRequirements &outRequirements) {
					outRequirements = NkXrVulkanRequirements{};
					return true;
				}
				virtual void *GetVulkanPhysicalDevice(void *vkInstance) {
					(void)vkInstance;
					return nullptr;
				}
				virtual bool BindVulkan(const NkXrVulkanBinding &binding) {
					(void)binding;
					return true;
				}

				// Swapchains du CASQUE (2b.2) — le backend possède les images
				// du compositeur ; l'app rend chez elle puis lui REMET ses
				// images d'œil (handles natifs opaques — VkImage sous Vulkan)
				// et il compose : copie vers l'image acquise + couche de
				// projection au prochain EndFrame. Le simulateur accepte tout
				// sans rien faire : son « casque » est la fenêtre, déjà servie.
				virtual bool CreateHmdSwapchains(uint32 width, uint32 height) {
					(void)width;
					(void)height;
					return true;
				}
				// depthLeft/Right = 0 : pas de profondeur soumise. La fournir
				// permet au compositeur une reprojection POSITIONNELLE (et
				// pas seulement en rotation) : une frame manquée se voit
				// alors à peine — c'est le remède aux « sauts ».
				virtual bool SubmitEyes(const NkXrView views[NK_XR_EYE_COUNT], uint64 nativeImageLeft,
										uint64 nativeImageRight, uint32 width, uint32 height,
										uint64 depthLeft = 0, uint64 depthRight = 0, float32 nearZ = 0.f,
										float32 farZ = 0.f) {
					(void)views;
					(void)nativeImageLeft;
					(void)nativeImageRight;
					(void)width;
					(void)height;
					(void)depthLeft;
					(void)depthRight;
					(void)nearZ;
					(void)farZ;
					return true;
				}

				virtual NkXrSystemInfo GetSystemInfo() const = 0;
				virtual NkXrSessionState GetState() const = 0;
				virtual bool PollEvent(NkXrEvent &outEvent) = 0;

				virtual bool BeginSession() = 0;
				virtual bool EndSession() = 0;
				virtual void RequestExit() = 0;

				virtual bool WaitFrame(NkXrFrameState &outState) = 0;
				virtual bool BeginFrame() = 0;
				virtual bool EndFrame(const NkXrFrameEndInfo &info) = 0;

				// Poses des deux yeux dans l'espace demandé, PRÉDITES pour
				// displayTime (celui du WaitFrame de la frame en cours).
				virtual bool LocateViews(NkXrSpaceType space, NkXrTime displayTime, NkXrView outViews[NK_XR_EYE_COUNT]) = 0;

				// Pose de l'origine de « space » exprimée dans « base ».
				virtual bool LocateSpace(NkXrSpaceType space, NkXrSpaceType base, NkXrTime time, NkXrPose &outPose) = 0;

				virtual void AttachActions(const NkXrActionDesc *actions, uint32 count) = 0;
				virtual bool SyncActions(NkXrTime now) = 0;
				// Vibration (action NK_XR_ACTION_HAPTIC). amplitude [0,1],
				// durée en secondes, fréquence 0 = au choix du runtime.
				// Défaut neutre : le simulateur n'a rien à faire vibrer.
				virtual bool ApplyHaptic(NkXrActionHandle handle, float32 amplitude, float32 durationSeconds,
										 float32 frequencyHz) {
					(void)handle;
					(void)amplitude;
					(void)durationSeconds;
					(void)frequencyHz;
					return true;
				}
				virtual bool GetActionStateBool(NkXrActionHandle handle, NkXrActionStateBool &outState) = 0;
				virtual bool GetActionStateFloat(NkXrActionHandle handle, NkXrActionStateFloat &outState) = 0;
				virtual bool GetActionStateVec2(NkXrActionHandle handle, NkXrActionStateVec2 &outState) = 0;
				virtual bool LocateActionPose(NkXrActionHandle handle, NkXrSpaceType space, NkXrTime time, NkXrPose &outPose) = 0;

				// Vraies mains (XR_EXT_hand_tracking). Défaut : pas de mains —
				// le simulateur et les runtimes sans l'extension répondent
				// false, l'app retombe sur les manettes.
				// Métriques du compositeur — défaut : indisponibles.
				virtual bool GetPerfMetrics(NkXrPerfMetrics &outMetrics) {
					outMetrics = NkXrPerfMetrics{};
					return false;
				}
				// Cadences d'affichage proposées / courante / demandée.
				virtual uint32 GetDisplayRefreshRates(float32 *outRates, uint32 capacity) {
					(void)outRates;
					(void)capacity;
					return 0;
				}
				virtual float32 GetDisplayRefreshRate() {
					return 0.f;
				}
				virtual bool RequestDisplayRefreshRate(float32 hz) {
					(void)hz;
					return false;
				}
				// Masque de visibilité d'un œil (zones jamais vues).
				virtual bool GetVisibilityMask(NkXrEye eye, NkXrVisibilityMask &outMask) {
					(void)eye;
					outMask.valid = false;
					return false;
				}

				virtual bool LocateHand(NkXrHandSide side, NkXrSpaceType space, NkXrTime time, NkXrHand &outHand) {
					(void)side;
					(void)space;
					(void)time;
					outHand = NkXrHand{};
					return false;
				}
		};

		// ── Fabrique (pattern NkDeviceFactory de NKRHI) ──────────────────────
		class NkXrBackendFactory {
			public:
				static NKIXrBackend *Create(const NkXrSessionDesc &desc);
				// Référence de pointeur : Shutdown + libération + nullptr, pour
				// qu'un backend détruit ne puisse pas survivre par une copie
				// oubliée du pointeur.
				static void Destroy(NKIXrBackend *&backend);
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKIXRBACKEND_H__
