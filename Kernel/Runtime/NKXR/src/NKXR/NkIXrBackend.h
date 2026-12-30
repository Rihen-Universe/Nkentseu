/**
 * @file NkIXrBackend.h
 * @brief Le contrat d'un backend XR, la description de session, la liaison Vulkan et la fabrique des backends.
 * @details Le contrat qu'un backend XR doit remplir. Deux implémentations prévues :
 *            le SIMULATEUR desktop (étage 0, aucun matériel) et OpenXR (étage 2,
 *            Quest/Pico). L'API publique de NKXR ne doit RIEN laisser transparaître
 *            du backend : c'est cette interface qui tient la frontière.
 *
 *          Caractéristiques :
 *            - Les espaces sont passés par TYPE (pas par objet) à cette frontière :
 *              le backend est le seul à savoir ce qu'un espace « est » chez lui.
 *            - Convention moteur : préfixe NKI pour les interfaces, destruction via
 *              la fabrique (NkXrBackendFactory) qui remet le pointeur à nullptr
 *              même geste que NkDeviceFactory de NKRHI.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
		/**
		 * @enum NkXrBackendType
		 * @brief Le backend XR choisi : le simulateur de bureau (aucun matériel) ou OpenXR (casque réel).
		 * @ingroup NKXR
		 */
		enum class NkXrBackendType : uint8 {
			NK_XrBackendType_Simulator = 0, ///< Casque simulé dans une fenêtre.
			NK_XrBackendType_OpenXR = 1, ///< Étage 2 : pas encore implémenté.
		};

		// ── Description de session ───────────────────────────────────────────
		// ── Réglages du casque SIMULÉ ────────────────────────────────────────
		/**
		 * @struct NkXrSimulatorConfig
		 * @brief Les réglages du casque SIMULÉ : pose figée (captures reproductibles), champ imposé, taille, vitesse,
		 * latence, cadence. Angles en degrés, positions en mètres, vitesse en m/s, latence en secondes, cadence en Hz.
		 * @ingroup NKXR
		 */
		struct NkXrSimulatorConfig {
				/// @brief Pose figée : pour les captures reproductibles (les entrées sont
				/// alors ignorées). Angles en DEGRÉS, position en mètres.
				bool poseFixed = false;
				float32 yawDegrees = 0.f; ///< Lacet de la pose figée, en degrés.
				float32 pitchDegrees = 0.f; ///< Tangage de la pose figée, en degrés.
				NkVec3f position{0.f, 1.70f, 0.f}; ///< Position de la pose figée, en mètres.

				/// @brief FOV imposé (sinon symétrique, dérivé de l'aspect de la fenêtre).
				bool fovOverride = false;
				NkXrFov fov{}; ///< Champ imposé si `fovOverride`.
				float32 eyeHeightMeters = 1.70f; ///< Hauteur des yeux, en mètres.
				float32 moveSpeed = 2.5f;	  ///< m/s
				float32 latencySeconds = 0.f; ///< latence de tracking simulée
				float32 displayHz = 72.f; ///< Cadence d'affichage simulée, en Hz.
		};

		/**
		 * @struct NkXrSessionDesc
		 * @brief La description d'une session XR : backend, fenêtre hôte (nullptr = sans tête), écart des pupilles,
		 * réglages de restitution. Tout se règle par le code ; NkXrApplyEnvOverrides n'est qu'une couche de
		 * développement par-dessus.
		 * @ingroup NKXR
		 */
		struct NkXrSessionDesc {
				NkXrBackendType backend = NkXrBackendType::NK_XrBackendType_Simulator; ///< Le backend demandé.

				/// @brief Fenêtre hôte du simulateur (stéréo côte à côte + souris/clavier).
				/// nullptr accepté : mode « sans tête » pour les tests numériques
				/// le simulateur tourne alors sur sa pose scriptée, sans entrées.
				NkWindow *window = nullptr;
				float32 ipdMeters = 0.063f; ///< Écart interpupillaire.

				/// @brief Profondeur de la projection recommandée par GetSystemInfo : le
				/// backend n'impose rien, il mémorise pour qui la lui demande.
				bool depthZeroToOne = false;

				// ── Réglages de restitution ──────────────────────────────────────
				// TOUT est un champ : une application (ou son interface de
				// réglages) doit pouvoir tout piloter par le code. Les variables
				// d'environnement ne sont qu'une COUCHE optionnelle par-dessus
				// (NkXrApplyEnvOverrides) réservée au développement.
				float32 renderScale = 0.85f;		  ///< × la taille recommandée par œil
				bool halfRate = true;				  ///< verrou demi-cadence (régularité)
				bool submitDepthLayer = true;		  ///< profondeur au compositeur
				float32 requestedRefreshRateHz = 0.f; ///< 0 = laisser le runtime décider

				/// @brief Chemin d'un loader OpenXR à charger en priorité (nullptr = auto).
				const char *openXrLoaderPath = nullptr;
				bool listExtensions = false; ///< journaliser les extensions du runtime

				NkXrSimulatorConfig simulator; ///< Réglages du casque simulé.
		};

		// Applique par-dessus une description les variables d'environnement de
		// développement (NK_XR_*). EXPLICITE et OPTIONNEL : une application de
		// production ne l'appelle pas et garde le contrôle total par le code ;
		// un développeur l'appelle pour régler sans recompiler.
		/**
		 * @fn NkXrApplyEnvOverrides
		 * @brief Applique par-dessus une description les variables d'environnement de développement NK_XR_* (explicite
		 * et optionnel). Une application de production ne l'appelle pas ; une variable absente ou vide laisse le champ
		 * tel quel.
		 * @param desc La description à compléter, modifiée en place.
		 */
		void NkXrApplyEnvOverrides(NkXrSessionDesc &desc);

		// ── Liaison graphique Vulkan (étape 2b) ──────────────────────────────
		// Le runtime d'un casque impose ses conditions au device Vulkan : des
		// extensions d'instance et de device, et LE VkPhysicalDevice à
		// utiliser. L'application interroge le backend AVANT de créer son
		// device NKRHI, puis lui remet les handles créés. void* partout : ces
		// headers restent agnostiques, seuls les .cpp parlent Vulkan.

		/**
		 * @struct NkXrVulkanRequirements
		 * @brief Les extensions Vulkan qu'exige le runtime : listes d'instance et de device, noms séparés par des
		 * espaces.
		 * @ingroup NKXR
		 */
		struct NkXrVulkanRequirements {
				/// @brief Listes d'extensions au format OpenXR : noms séparés par des
				/// espaces (c'est ce que rendent les fonctions xrGetVulkan*).
				char instanceExtensions[1024] = {};
				char deviceExtensions[1024] = {}; ///< Extensions de device, séparées par des espaces.
		};

		/**
		 * @struct NkXrVulkanBinding
		 * @brief Les handles Vulkan que l'application remet au backend après la création de son device (void* :
		 * en-têtes sans Vulkan).
		 * @ingroup NKXR
		 */
		struct NkXrVulkanBinding {
				void *instance = nullptr;		///< VkInstance
				void *physicalDevice = nullptr; ///< VkPhysicalDevice
				void *device = nullptr;			///< VkDevice
				uint32 queueFamilyIndex = 0; ///< Indice de la famille de files.
				uint32 queueIndex = 0; ///< Indice de la file dans sa famille.
		};

		// ── Métriques de performance du compositeur ──────────────────────────
		// Ce que le RUNTIME mesure lui-même : mesurer d'où vient le coût au
		// lieu de le supposer (leçon des déchirures, 2026-08-12). Une valeur
		// négative = ce compteur n'est pas servi par ce runtime.
		/**
		 * @struct NkXrPerfMetrics
		 * @brief Les mesures de performance du compositeur, prises par le runtime lui-même ; -1 = compteur non servi.
		 *   Temps en millisecondes ; staleFrames = frames réaffichées par le compositeur.
		 * @ingroup NKXR
		 */
		struct NkXrPerfMetrics {
				float32 appCpuMs = -1.f; ///< Temps CPU de l'application, en ms.
				float32 appGpuMs = -1.f; ///< Temps GPU de l'application, en ms.
				float32 compositorCpuMs = -1.f; ///< Temps CPU du compositeur, en ms.
				float32 compositorGpuMs = -1.f; ///< Temps GPU du compositeur, en ms.
				float32 appMotionToPhotonMs = -1.f; ///< Délai du mouvement à l'image, en ms.
				int32 staleFrames = -1; ///< Frames que le compositeur a dû réafficher.
				bool available = false; ///< Le runtime a servi des mesures.
		};

		// ── Masque de visibilité (zones invisibles à travers la lentille) ────
		// Maillage 2D en coordonnées de TANGENTE d'angle (x = tan(angle
		// horizontal), y = tan(angle vertical)) : c'est la forme que rend
		// OpenXR, et elle se projette telle quelle sur le plan near.
		/**
		 * @struct NkXrVisibilityMask
		 * @brief Le masque de visibilité d'un œil : un maillage 2D en tangentes d'angle des zones jamais vues à travers
		 * la lentille.
		 * @ingroup NKXR
		 */
		struct NkXrVisibilityMask {
				NkVector<NkVec2f> vertices; ///< Sommets du masque, en tangentes d'angle.
				NkVector<uint32> indices; ///< Indices des triangles.
				bool valid = false; ///< Le masque est renseigné.
		};

		// ── Le contrat backend ───────────────────────────────────────────────
		/**
		 * @class NkIXrBackend
		 * @brief Le contrat d'un backend XR (simulateur ou OpenXR) : rien du backend ne doit transparaître dans l'API
		 * publique. Préfixe NKI des interfaces ; création et destruction par NkXrBackendFactory.
		 * @ingroup NKXR
		 */
		class NkIXrBackend {
			public:
				/** @brief Destructeur virtuel : un backend se détruit par NkXrBackendFactory::Destroy. */
				virtual ~NkIXrBackend() = default;

				/**
				 * @fn Initialize
				 * @brief Démarre le backend : instance, système et état initial selon la description.
				 * @param desc La description de la session.
				 * @return false si le backend ne peut pas servir (pas de runtime, pas de casque) ; la fabrique le
				 * détruit alors.
				 */
				virtual bool Initialize(const NkXrSessionDesc &desc) = 0;

				/**
				 * @fn Shutdown
				 * @brief Arrête le backend et libère ses ressources ; appelé par NkXrBackendFactory::Destroy.
				 */
				virtual void Shutdown() = 0;

				// Liaison graphique : défauts NEUTRES : le simulateur rend des
				// exigences vides et accepte la liaison sans rien en faire, si
				// bien qu'une app écrite pour le casque tourne telle quelle
				// sur lui. false = le backend EXIGE la liaison et ne l'a pas.
				/**
				 * @fn GetVulkanRequirements
				 * @brief Les extensions Vulkan qu'exige le runtime, à demander AVANT la création du device NKRHI.
				 *   Par défaut : listes vides et true (le simulateur n'exige rien).
				 * @param outRequirements Reçoit les deux listes d'extensions.
				 * @return false si le backend exige une liaison Vulkan et ne peut pas rendre ses exigences.
				 */
				virtual bool GetVulkanRequirements(NkXrVulkanRequirements &outRequirements) {
					outRequirements = NkXrVulkanRequirements{};
					return true;
				}

				/**
				 * @fn GetVulkanPhysicalDevice
				 * @brief Le VkPhysicalDevice qu'impose le runtime, à utiliser PENDANT la création du device NKRHI.
				 *   Par défaut : nullptr (aucune contrainte).
				 * @param vkInstance La VkInstance de l'application, en void*.
				 * @return Le VkPhysicalDevice imposé en void*, ou nullptr si le backend n'en impose aucun.
				 */
				virtual void *GetVulkanPhysicalDevice(void *vkInstance) {
					(void)vkInstance;
					return nullptr;
				}

				/**
				 * @fn BindVulkan
				 * @brief Remet au backend les handles Vulkan créés par l'application, APRÈS la création du device. Par
				 * défaut : accepté sans effet.
				 * @param binding L'instance, le device physique, le device et la file graphique.
				 * @return false si la liaison est refusée par le runtime.
				 */
				virtual bool BindVulkan(const NkXrVulkanBinding &binding) {
					(void)binding;
					return true;
				}

				// Swapchains du CASQUE (2b.2) : le backend possède les images
				// du compositeur ; l'app rend chez elle puis lui REMET ses
				// images d'œil (handles natifs opaques : VkImage sous Vulkan)
				// et il compose : copie vers l'image acquise + couche de
				// projection au prochain EndFrame. Le simulateur accepte tout
				// sans rien faire : son « casque » est la fenêtre, déjà servie.
				/**
				 * @fn CreateHmdSwapchains
				 * @brief Crée les swapchains du CASQUE, possédées par le backend. Par défaut (simulateur) : accepté
				 * sans effet.
				 * @param width La largeur d'image par œil, en pixels.
				 * @param height La hauteur d'image par œil, en pixels.
				 * @return false si le runtime refuse la création.
				 */
				virtual bool CreateHmdSwapchains(uint32 width, uint32 height) {
					(void)width;
					(void)height;
					return true;
				}

				// depthLeft/Right = 0 : pas de profondeur soumise. La fournir
				// permet au compositeur une reprojection POSITIONNELLE (et
				// pas seulement en rotation) : une frame manquée se voit
				// alors à peine : c'est le remède aux « sauts ».
				/**
				 * @fn SubmitEyes
				 * @brief Remet au compositeur les images d'œil rendues par l'application ; il les copie et les compose
				 * au prochain EndFrame. Par défaut (simulateur) : accepté sans effet. Une profondeur fournie permet la
				 * reprojection positionnelle.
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
				virtual bool SubmitEyes(const NkXrView views[NK_XR_EYE_COUNT], uint64 nativeImageLeft,
										uint64 nativeImageRight, uint32 width, uint32 height, uint64 depthLeft = 0,
										uint64 depthRight = 0, float32 nearZ = 0.f, float32 farZ = 0.f) {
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

				/**
				 * @fn GetSystemInfo
				 * @brief La description du système XR servi par ce backend.
				 * @return Le nom, la taille recommandée par œil et l'écart des pupilles.
				 */
				virtual NkXrSystemInfo GetSystemInfo() const = 0;

				/**
				 * @fn GetState
				 * @brief L'état courant de la session, selon la machine d'états d'OpenXR.
				 * @return L'état de IDLE à EXITING.
				 */
				virtual NkXrSessionState GetState() const = 0;

				/**
				 * @fn PollEvent
				 * @brief Retire l'événement de session le plus ancien de la file.
				 * @param outEvent Reçoit l'événement (inchangé si la file est vide).
				 * @return true si un événement a été retiré, false si la file est vide.
				 */
				virtual bool PollEvent(NkXrEvent &outEvent) = 0;

				/**
				 * @fn BeginSession
				 * @brief Démarre la session ; l'état doit être READY. Les changements d'état suivants arrivent par
				 * PollEvent.
				 * @return false si la session n'est pas READY ou si le runtime refuse.
				 */
				virtual bool BeginSession() = 0;

				/**
				 * @fn EndSession
				 * @brief Termine la session ; l'état doit être STOPPING.
				 * @return false si la session n'est pas STOPPING ou si le runtime refuse.
				 */
				virtual bool EndSession() = 0;

				/**
				 * @fn RequestExit
				 * @brief Demande la fin définitive de la session ; l'état passe ensuite à STOPPING puis EXITING, par
				 * événements.
				 */
				virtual void RequestExit() = 0;

				/**
				 * @fn WaitFrame
				 * @brief Attend la prochaine frame et rend son instant d'affichage prédit.
				 * @param outState Reçoit l'instant prédit, la période d'affichage et s'il faut rendre.
				 * @return false si la session n'est pas dans un état où la boucle de frame tourne.
				 */
				virtual bool WaitFrame(NkXrFrameState &outState) = 0;

				/**
				 * @fn BeginFrame
				 * @brief Ouvre la frame courante, après WaitFrame.
				 * @return false si le runtime refuse l'ouverture.
				 */
				virtual bool BeginFrame() = 0;

				/**
				 * @fn EndFrame
				 * @brief Soumet les couches de la frame ouverte au compositeur et la ferme.
				 * @param info L'instant d'affichage de la frame et ses couches (lues pendant l'appel seulement).
				 * @return false si aucune frame n'est ouverte ou si le runtime refuse la soumission.
				 */
				virtual bool EndFrame(const NkXrFrameEndInfo &info) = 0;

				// Poses des deux yeux dans l'espace demandé, PRÉDITES pour
				// displayTime (celui du WaitFrame de la frame en cours).
				/**
				 * @fn LocateViews
				 * @brief Les poses et champs des deux yeux, PRÉDITS pour displayTime, exprimés dans l'espace demandé.
				 * @param space L'espace de référence des poses rendues.
				 * @param displayTime L'instant d'affichage prédit par le WaitFrame de la frame en cours.
				 * @param outViews Reçoit une vue par œil.
				 * @return false si le tracking n'a encore aucune pose à rendre.
				 */
				virtual bool LocateViews(NkXrSpaceType space, NkXrTime displayTime,
										 NkXrView outViews[NK_XR_EYE_COUNT]) = 0;

				// Pose de l'origine de « space » exprimée dans « base ».
				/**
				 * @fn LocateSpace
				 * @brief La pose de l'origine de space exprimée dans base, à l'instant time.
				 * @param space L'espace à localiser.
				 * @param base L'espace dans lequel la pose est exprimée.
				 * @param time L'instant de la localisation.
				 * @param outPose Reçoit la pose.
				 * @return false si l'un des deux espaces ne peut pas être localisé.
				 */
				virtual bool LocateSpace(NkXrSpaceType space, NkXrSpaceType base, NkXrTime time, NkXrPose &outPose) = 0;

				/**
				 * @fn AttachActions
				 * @brief Attache les actions déclarées par l'application ; leurs handles sont leurs indices + 1 dans ce
				 * tableau.
				 * @param actions Les déclarations d'actions (copiées).
				 * @param count Le nombre de déclarations.
				 */
				virtual void AttachActions(const NkXrActionDesc *actions, uint32 count) = 0;

				/**
				 * @fn SyncActions
				 * @brief Relit le matériel et met à jour l'état de toutes les actions attachées.
				 * @param now L'instant de la synchronisation.
				 * @return false si la synchronisation échoue.
				 */
				virtual bool SyncActions(NkXrTime now) = 0;

				// Vibration (action NK_XrActionType_Haptic). amplitude [0,1],
				// durée en secondes, fréquence 0 = au choix du runtime.
				// Défaut neutre : le simulateur n'a rien à faire vibrer.
				/**
				 * @fn ApplyHaptic
				 * @brief Fait vibrer la manette liée à une action NK_XrActionType_Haptic. Par défaut (simulateur) :
				 * accepté sans effet.
				 * @param handle L'action de vibration.
				 * @param amplitude L'amplitude, de 0 à 1.
				 * @param durationSeconds La durée, en secondes.
				 * @param frequencyHz La fréquence en Hz ; 0 = au choix du runtime.
				 * @return false si la vibration est refusée.
				 */
				virtual bool ApplyHaptic(NkXrActionHandle handle, float32 amplitude, float32 durationSeconds,
										 float32 frequencyHz) {
					(void)handle;
					(void)amplitude;
					(void)durationSeconds;
					(void)frequencyHz;
					return true;
				}

				/**
				 * @fn GetActionStateBool
				 * @brief L'état d'une action booléenne, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				virtual bool GetActionStateBool(NkXrActionHandle handle, NkXrActionStateBool &outState) = 0;

				/**
				 * @fn GetActionStateFloat
				 * @brief L'état d'une action flottante, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				virtual bool GetActionStateFloat(NkXrActionHandle handle, NkXrActionStateFloat &outState) = 0;

				/**
				 * @fn GetActionStateVec2
				 * @brief L'état d'une action 2D, après le dernier SyncActions.
				 * @param handle L'action.
				 * @param outState Reçoit l'état (inchangé en cas d'échec).
				 * @return false si le handle est invalide.
				 */
				virtual bool GetActionStateVec2(NkXrActionHandle handle, NkXrActionStateVec2 &outState) = 0;

				/**
				 * @fn LocateActionPose
				 * @brief La pose d'une action de type pose (visée ou paume), exprimée dans l'espace demandé, à
				 * l'instant time.
				 * @param handle L'action, de type NK_XrActionType_Pose.
				 * @param space L'espace de référence de la pose rendue.
				 * @param time L'instant de la localisation.
				 * @param outPose Reçoit la pose.
				 * @return false si le handle est invalide, si l'action n'est pas une pose, ou si le tracking n'a aucune
				 * pose.
				 */
				virtual bool LocateActionPose(NkXrActionHandle handle, NkXrSpaceType space, NkXrTime time,
											  NkXrPose &outPose) = 0;

				// Vraies mains (XR_EXT_hand_tracking). Défaut : pas de mains
				// le simulateur et les runtimes sans l'extension répondent
				// false, l'app retombe sur les manettes.
				// Métriques du compositeur : défaut : indisponibles.
				/**
				 * @fn GetPerfMetrics
				 * @brief Les mesures de performance du compositeur. Par défaut : indisponibles.
				 * @param outMetrics Reçoit les mesures (-1 = compteur non servi).
				 * @return true si le runtime sert ces mesures, false sinon.
				 */
				virtual bool GetPerfMetrics(NkXrPerfMetrics &outMetrics) {
					outMetrics = NkXrPerfMetrics{};
					return false;
				}

				// Cadences d'affichage proposées / courante / demandée.
				/**
				 * @fn GetDisplayRefreshRates
				 * @brief Les cadences d'affichage que propose le runtime. Par défaut : aucune.
				 * @param outRates Reçoit les cadences, en Hz ; peut être nullptr pour ne demander que le nombre.
				 * @param capacity La place disponible dans outRates.
				 * @return Le nombre de cadences proposées (0 si le runtime n'en propose pas).
				 */
				virtual uint32 GetDisplayRefreshRates(float32 *outRates, uint32 capacity) {
					(void)outRates;
					(void)capacity;
					return 0;
				}

				/**
				 * @fn GetDisplayRefreshRate
				 * @brief La cadence d'affichage courante. Par défaut : 0.
				 * @return La cadence en Hz, ou 0 si elle est inconnue.
				 */
				virtual float32 GetDisplayRefreshRate() {
					return 0.f;
				}

				/**
				 * @fn RequestDisplayRefreshRate
				 * @brief Demande une cadence d'affichage au runtime. Par défaut : refusé.
				 * @param hz La cadence voulue, en Hz, parmi celles que rend GetDisplayRefreshRates.
				 * @return true si le runtime a accepté la demande.
				 */
				virtual bool RequestDisplayRefreshRate(float32 hz) {
					(void)hz;
					return false;
				}

				// Masque de visibilité d'un œil (zones jamais vues).
				/**
				 * @fn GetVisibilityMask
				 * @brief Le masque de visibilité d'un œil (zones jamais vues à travers la lentille). Par défaut :
				 * aucun.
				 * @param eye L'œil.
				 * @param outMask Reçoit le maillage ; outMask.valid dit s'il est servi.
				 * @return true si le runtime sert le masque.
				 */
				virtual bool GetVisibilityMask(NkXrEye eye, NkXrVisibilityMask &outMask) {
					(void)eye;
					outMask.valid = false;
					return false;
				}

				/**
				 * @fn LocateHand
				 * @brief Les articulations d'une vraie main suivie (XR_EXT_hand_tracking). Par défaut : pas de mains,
				 * l'application retombe sur les manettes.
				 * @param side La main voulue.
				 * @param space L'espace de référence des articulations rendues.
				 * @param time L'instant de la localisation.
				 * @param outHand Reçoit la main (remise à vide par défaut).
				 * @return true si la main est suivie.
				 */
				virtual bool LocateHand(NkXrHandSide side, NkXrSpaceType space, NkXrTime time, NkXrHand &outHand) {
					(void)side;
					(void)space;
					(void)time;
					outHand = NkXrHand{};
					return false;
				}
		};

		// ── Fabrique (pattern NkDeviceFactory de NKRHI) ──────────────────────
		/**
		 * @class NkXrBackendFactory
		 * @brief La fabrique des backends XR, au modèle de NkDeviceFactory de NKRHI.
		 * @ingroup NKXR
		 */
		class NkXrBackendFactory {
			public:
				/**
				 * @fn Create
				 * @brief Crée le backend demandé par la description et l'initialise.
				 * @param desc La description ; desc.backend choisit le simulateur ou OpenXR.
				 * @return Le backend prêt, possédé par l'appelant (à rendre par Destroy), ou nullptr si Initialize a
				 * échoué.
				 */
				static NkIXrBackend *Create(const NkXrSessionDesc &desc);

				// Référence de pointeur : Shutdown + libération + nullptr, pour
				// qu'un backend détruit ne puisse pas survivre par une copie
				// oubliée du pointeur.
				/**
				 * @fn Destroy
				 * @brief Arrête et libère un backend (Shutdown, libération), puis remet le pointeur à nullptr. Sans
				 * effet sur nullptr.
				 * @param backend Le pointeur du backend, remis à nullptr.
				 */
				static void Destroy(NkIXrBackend *&backend);
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKIXRBACKEND_H__
