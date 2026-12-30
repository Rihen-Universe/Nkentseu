// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
/**
 * @file NkXrSession.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La session XR, le point d'entrée unique de l'application.
 * @ingroup NKXR
 */
//
// NkXrSession.h
// =============================================================================
// Description :
//   La session XR : le point d'entrée unique de l'application. Cycle de vie,
//   boucle de frame (WaitFrame → BeginFrame → LocateViews → rendu →
//   EndFrame), espaces, swapchains, actions — tout passe par elle.
//
// Caractéristiques :
//   - Enveloppe mince et VIGILANTE autour du backend : c'est ici que les
//     transitions d'état illégales et les frames mal imbriquées sont
//     refusées ET DITES (journal), pour que la démo se comporte déjà comme
//     l'exigera un runtime de casque — qui, lui, sanctionnera en silence.
//   - Possède les swapchains (création/destruction par NKMemory) ; le
//     backend, lui, ne possède que le tracking et le matériel.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_XR_NKXRSESSION_H__
#define __NKENTSEU_XR_NKXRSESSION_H__

#include "NKXR/NkIXrBackend.h"
#include "NKXR/NkXrSpace.h"
#include "NKXR/NkXrSwapchain.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace xr {

		/**
		 * @class NkXrSession
		 * @brief La session XR, le point d'entrée unique de l'application : cycle de vie, boucle de frame, espaces,
		 * swapchains, actions. Enveloppe vigilante du backend : les transitions illégales et les frames mal imbriquées
		 * sont refusées et journalisées.
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrSession.md
		 * @ingroup NKXR
		 */
		class NkXrSession {
			public:
				/**
				 * @fn Create
				 * @brief Crée une session : crée et initialise le backend choisi par desc, puis la session qui le
				 * possède.
				 * @param desc La description de la session.
				 * @return La session, à rendre par Destroy, ou nullptr si le backend n'a pas pu démarrer.
				 */
				static NkXrSession *Create(const NkXrSessionDesc &desc);

				/**
				 * @fn Destroy
				 * @brief Détruit une session : libère les swapchains oubliées (avec un avertissement au journal), le
				 * backend, puis remet le pointeur à nullptr.
				 * @param session Le pointeur de la session, remis à nullptr ; sans effet sur nullptr.
				 */
				static void Destroy(NkXrSession *&session);

				// ── Liaison graphique (étape 2b, backend casque) ─────────────
				// À appeler dans cet ordre : requirements AVANT la création du
				// device NKRHI, physical device PENDANT (via le crochet
				// NkVulkanDesc.pickPhysicalDevice), Bind APRÈS.
				/**
				 * @fn GetVulkanRequirements
				 * @brief Les extensions Vulkan qu'exige le runtime (à demander AVANT la création du device NKRHI) ;
				 * délégué au backend.
				 * @param outRequirements Reçoit les listes d'extensions d'instance et de device.
				 * @return false si le backend exige une liaison et ne peut pas rendre ses exigences.
				 */
				bool GetVulkanRequirements(NkXrVulkanRequirements &outRequirements);

				/**
				 * @fn GetVulkanPhysicalDevice
				 * @brief Le VkPhysicalDevice qu'impose le runtime (à utiliser PENDANT la création du device, par
				 * NkVulkanDesc.pickPhysicalDevice).
				 * @param vkInstance La VkInstance de l'application, en void*.
				 * @return Le VkPhysicalDevice imposé en void*, ou nullptr si aucun n'est imposé.
				 */
				void *GetVulkanPhysicalDevice(void *vkInstance);

				/**
				 * @fn BindVulkan
				 * @brief Remet au backend les handles Vulkan créés par l'application (APRÈS la création du device).
				 * @param binding L'instance, le device physique, le device et la file graphique.
				 * @return false si la liaison est refusée.
				 */
				bool BindVulkan(const NkXrVulkanBinding &binding);

				/**
				 * @fn CreateHmdSwapchains
				 * @brief Crée les swapchains du casque, possédées par le backend (sans effet sur le simulateur).
				 * @param width La largeur d'image par œil, en pixels.
				 * @param height La hauteur d'image par œil, en pixels.
				 * @return false si le runtime refuse la création.
				 */
				bool CreateHmdSwapchains(uint32 width, uint32 height);

				/**
				 * @fn SubmitEyes
				 * @brief Remet au compositeur les images d'œil rendues par l'application, composées au prochain
				 * EndFrame ; délégué au backend.
				 * @param views Les vues (pose et champ) utilisées au rendu, une par œil.
				 * @param nativeImageLeft L'image de l'œil gauche, handle natif opaque (VkImage sous Vulkan).
				 * @param nativeImageRight L'image de l'œil droit, handle natif opaque.
				 * @param width La largeur des images, en pixels.
				 * @param height La hauteur des images, en pixels.
				 * @param depthLeft La profondeur de l'œil gauche ; 0 = pas de profondeur soumise.
				 * @param depthRight La profondeur de l'œil droit ; 0 = pas de profondeur soumise.
				 * @param nearZ La distance du plan proche du rendu (avec la profondeur).
				 * @param farZ La distance du plan lointain du rendu (avec la profondeur).
				 * @return false si la soumission est refusée.
				 */
				bool SubmitEyes(const NkXrView views[NK_XR_EYE_COUNT], uint64 nativeImageLeft, uint64 nativeImageRight,
								uint32 width, uint32 height, uint64 depthLeft = 0, uint64 depthRight = 0,
								float32 nearZ = 0.f, float32 farZ = 0.f);

				// ── Système ──────────────────────────────────────────────────
				/**
				 * @fn GetSystemInfo
				 * @brief La description du système XR servi.
				 * @return Le nom, la taille recommandée par œil et l'écart des pupilles.
				 */
				NkXrSystemInfo GetSystemInfo() const;

				/**
				 * @fn GetState
				 * @brief L'état courant de la session.
				 * @return L'état de IDLE à EXITING.
				 */
				NkXrSessionState GetState() const;

				/**
				 * @fn PollEvent
				 * @brief Retire l'événement de session le plus ancien ; à appeler à chaque tour de boucle jusqu'à
				 * false.
				 * @param outEvent Reçoit l'événement (inchangé si la file est vide).
				 * @return true si un événement a été retiré.
				 */
				bool PollEvent(NkXrEvent &outEvent);

				// ── Cycle de vie ─────────────────────────────────────────────
				/**
				 * @fn Begin
				 * @brief Démarre la session ; refusé (et journalisé) si l'état n'est pas READY.
				 * @return false si la session n'est pas READY ou si le backend refuse.
				 */
				bool Begin();

				/**
				 * @fn End
				 * @brief Termine la session ; refusé (et journalisé) hors de l'état STOPPING.
				 * @return false si la session n'est pas STOPPING ou si le backend refuse.
				 */
				bool End();

				/**
				 * @fn RequestExit
				 * @brief Demande la fin définitive de la session ; les états STOPPING puis EXITING arrivent par
				 * PollEvent.
				 */
				void RequestExit();

				// ── Boucle de frame ──────────────────────────────────────────
				/**
				 * @fn WaitFrame
				 * @brief Attend la prochaine frame ; refusé (et journalisé) si la frame précédente n'a pas été soumise
				 * par EndFrame.
				 * @param outState Reçoit l'instant d'affichage prédit, la période et s'il faut rendre.
				 * @return false si une frame est encore ouverte ou si le backend refuse.
				 */
				bool WaitFrame(NkXrFrameState &outState);

				/**
				 * @fn BeginFrame
				 * @brief Ouvre la frame courante ; refusé (et journalisé) si une frame est déjà ouverte.
				 * @return false si une frame est déjà ouverte ou si le backend refuse.
				 */
				bool BeginFrame();

				/**
				 * @fn EndFrame
				 * @brief Soumet les couches et ferme la frame ; refusé si aucune frame n'est ouverte ou si une
				 * swapchain de la projection est encore acquise. Dans ce dernier cas, la frame est fermée sans
				 * soumission et le refus est journalisé.
				 * @param info L'instant d'affichage de la frame et ses couches (lues pendant l'appel seulement).
				 * @return false en cas de refus, sinon le résultat du backend.
				 */
				bool EndFrame(const NkXrFrameEndInfo &info);

				// ── Vues et espaces ──────────────────────────────────────────
				/**
				 * @fn LocateViews
				 * @brief Les poses et champs des deux yeux, PRÉDITS pour displayTime, exprimés dans space.
				 * @param space L'espace de référence des poses rendues.
				 * @param displayTime L'instant d'affichage prédit par le WaitFrame de la frame en cours.
				 * @param outViews Reçoit une vue par œil.
				 * @return false si le tracking n'a encore aucune pose à rendre.
				 */
				bool LocateViews(const NkXrSpace &space, NkXrTime displayTime, NkXrView outViews[NK_XR_EYE_COUNT]);

				/**
				 * @fn LocateSpace
				 * @brief La pose de l'origine de space exprimée dans base, à l'instant time.
				 * @param space L'espace à localiser.
				 * @param base L'espace dans lequel la pose est exprimée.
				 * @param time L'instant de la localisation.
				 * @param outPose Reçoit la pose.
				 * @return false si l'un des deux espaces ne peut pas être localisé.
				 */
				bool LocateSpace(const NkXrSpace &space, const NkXrSpace &base, NkXrTime time, NkXrPose &outPose);

				// ── Swapchains ───────────────────────────────────────────────
				/**
				 * @fn CreateSwapchain
				 * @brief Crée une swapchain possédée par la session ; une description refusée est journalisée.
				 * @param desc La description (taille non nulle, 1 à 4 images).
				 * @return La swapchain, à rendre par DestroySwapchain, ou nullptr si la description est refusée.
				 */
				NkXrSwapchain *CreateSwapchain(const NkXrSwapchainDesc &desc);

				/**
				 * @fn DestroySwapchain
				 * @brief Détruit une swapchain de la session et remet le pointeur à nullptr ; sans effet sur nullptr.
				 * @param swapchain Le pointeur de la swapchain, remis à nullptr.
				 */
				void DestroySwapchain(NkXrSwapchain *&swapchain);

				// ── Actions ──────────────────────────────────────────────────
				// Attacher fige le jeu d'actions (comme xrAttachSessionActionSets) :
				// le backend construit ses liaisons une fois, pas à chaque sync.
				/**
				 * @fn AttachActionSet
				 * @brief Attache le jeu d'actions au backend ; attacher FIGE le jeu, un second appel est refusé (et
				 * journalisé).
				 * @param set Le jeu d'actions ; ses déclarations sont copiées par le backend.
				 * @return false si un jeu est déjà attaché.
				 */
				bool AttachActionSet(const NkXrActionSet &set);

				/**
				 * @fn SyncActions
				 * @brief Relit le matériel et met à jour l'état des actions ; les entrées ne sont routées qu'en état
				 * FOCUSED.
				 * @return false si aucun jeu n'est attaché, si la session n'est pas FOCUSED, ou si le backend échoue.
				 */
				bool SyncActions();

				/**
				 * @fn GetActionStateBool
				 * @brief L'état d'une action booléenne, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				bool GetActionStateBool(NkXrActionHandle handle, NkXrActionStateBool &outState);

				/**
				 * @fn GetActionStateFloat
				 * @brief L'état d'une action flottante, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				bool GetActionStateFloat(NkXrActionHandle handle, NkXrActionStateFloat &outState);

				/**
				 * @fn GetActionStateVec2
				 * @brief L'état d'une action 2D, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				bool GetActionStateVec2(NkXrActionHandle handle, NkXrActionStateVec2 &outState);

				/**
				 * @fn LocateActionPose
				 * @brief La pose d'une action de type pose (visée ou paume), exprimée dans space, à l'instant time.
				 * @param handle L'action, de type NK_XrActionType_Pose.
				 * @param space L'espace de référence de la pose rendue.
				 * @param time L'instant de la localisation.
				 * @param outPose Reçoit la pose.
				 * @return false si le handle est invalide, si l'action n'est pas une pose, ou si le tracking n'a aucune
				 * pose.
				 */
				bool LocateActionPose(NkXrActionHandle handle, const NkXrSpace &space, NkXrTime time,
									  NkXrPose &outPose);

				/**
				 * @fn ApplyHaptic
				 * @brief Fait vibrer la manette liée à une action NK_XrActionType_Haptic (sans effet sur le
				 * simulateur).
				 * @param handle L'action de vibration.
				 * @param amplitude L'amplitude, de 0 à 1.
				 * @param durationSeconds La durée, en secondes.
				 * @param frequencyHz La fréquence en Hz ; 0 = au choix du runtime.
				 * @return false si la vibration est refusée.
				 */
				bool ApplyHaptic(NkXrActionHandle handle, float32 amplitude, float32 durationSeconds,
								 float32 frequencyHz = 0.f);

				// Vraies mains (sans manettes) — false si le tracking des mains
				// n'existe pas ou ne voit pas la main : retomber sur les manettes.
				/**
				 * @fn LocateHand
				 * @brief Les articulations d'une vraie main suivie, sans manette.
				 * @param side La main voulue.
				 * @param space L'espace de référence des articulations rendues.
				 * @param time L'instant de la localisation.
				 * @param outHand Reçoit la main.
				 * @return false si le tracking des mains n'existe pas ou ne voit pas la main : retomber sur les
				 * manettes.
				 */
				bool LocateHand(NkXrHandSide side, const NkXrSpace &space, NkXrTime time, NkXrHand &outHand);

				// ── Mesure et réglage de la restitution ──────────────────────
				/**
				 * @fn GetPerfMetrics
				 * @brief Les mesures de performance du compositeur, prises par le runtime.
				 * @param outMetrics Reçoit les mesures (-1 = compteur non servi).
				 * @return true si le runtime sert ces mesures.
				 */
				bool GetPerfMetrics(NkXrPerfMetrics &outMetrics);

				/**
				 * @fn GetDisplayRefreshRates
				 * @brief Les cadences d'affichage que propose le runtime.
				 * @param outRates Reçoit les cadences, en Hz.
				 * @param capacity La place disponible dans outRates.
				 * @return Le nombre de cadences proposées (0 si le runtime n'en propose pas).
				 */
				uint32 GetDisplayRefreshRates(float32 *outRates, uint32 capacity);

				/**
				 * @fn GetDisplayRefreshRate
				 * @brief La cadence d'affichage courante.
				 * @return La cadence en Hz, ou 0 si elle est inconnue.
				 */
				float32 GetDisplayRefreshRate();

				/**
				 * @fn RequestDisplayRefreshRate
				 * @brief Demande une cadence d'affichage au runtime.
				 * @param hz La cadence voulue, en Hz.
				 * @return true si le runtime a accepté la demande.
				 */
				bool RequestDisplayRefreshRate(float32 hz);

				/**
				 * @fn GetVisibilityMask
				 * @brief Le masque de visibilité d'un œil (zones jamais vues à travers la lentille).
				 * @param eye L'œil.
				 * @param outMask Reçoit le maillage ; outMask.valid dit s'il est servi.
				 * @return true si le runtime sert le masque.
				 */
				bool GetVisibilityMask(NkXrEye eye, NkXrVisibilityMask &outMask);

				// Temps XR « maintenant » (l'horloge que datent poses et frames).
				/**
				 * @fn Now
				 * @brief Le temps XR « maintenant », l'horloge qui date poses et frames (NkChrono, en nanosecondes).
				 * @return L'instant courant.
				 */
				static NkXrTime Now();

				// Constructeurs publics pour l'allocateur (New<T> fait le
				// placement new hors de la classe) — mais le chemin documenté
				// reste Create/Destroy, qui seuls gèrent backend et swapchains.
				/** @brief Constructeur public pour l'allocateur seulement : passer par Create. */
				NkXrSession() = default;

				/** @brief Destructeur public pour l'allocateur seulement : passer par Destroy. */
				~NkXrSession() = default;

			private:
				NkIXrBackend *mBackend = nullptr;
				NkVector<NkXrSwapchain *> mSwapchains;
				bool mFrameOpen = false;
				bool mActionsAttached = false;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRSESSION_H__
