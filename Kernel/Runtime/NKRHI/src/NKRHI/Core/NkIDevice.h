/**
 * @file NkIDevice.h
 * @brief Interface abstraite du périphérique RHI (NkIDevice), la porte d'entrée de toutes les opérations GPU.
 * @details Interface abstraite du device RHI : le coeur de la couche 1.
 *
 *          Le NkIDevice est LA porte d'entrée de toutes les opérations GPU :
 *            - Création/destruction de toutes les ressources
 *            - Création des command buffers
 *            - Soumission et synchronisation
 *            - Upload/Download de données
 *            - Informations sur les capacités GPU
 *
 *          Architecture :
 *            NkIGraphicsContext (couche 0)  →  NkIDevice (couche 1)
 *
 *          Un NkIDevice est créé depuis un NkIGraphicsContext existant.
 *          Il partage le même device natif (VkDevice, ID3D12Device, etc.)
 *          sans en créer un nouveau : zéro overhead de création.
 *
 *          Thread safety :
 *            - CreateXxx / DestroyXxx : thread-safe (mutex interne par défaut)
 *            - CreateCommandBuffer     : thread-safe
 *            - Submit                  : sérialisé par queue interne
 *            - Map/Unmap               : thread-safe
 * @ingroup RHIModule
 * @note Exemple compilé : Docs/exemples/Runtime/NKRHI/premier_rendu_logiciel.cpp
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKIDEVICE_H__
#define __NKENTSEU_NKRHI_NKIDEVICE_H__
#include "NkDescs.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NkDeviceInitInfo.h"
#include "NkContextInfo.h"

namespace nkentseu {
	class NkISwapchain;
}

namespace nkentseu {

	// =============================================================================
	// Capacités du device
	// =============================================================================
	/**
	 * @struct NkDeviceCaps
	 * @brief Capacités du périphérique : limites, fonctions prises en charge, échantillons MSAA, mémoire vidéo.
	 */
	struct NkDeviceCaps {
			/// @brief Limites
			uint32 maxTextureDim2D = 0;
			uint32 maxTextureDim3D = 0; ///< côté maximal d'une texture 3D, en texels
			uint32 maxTextureCubeSize = 0; ///< côté maximal d'une face de texture cube
			uint32 maxTextureArrayLayers = 0; ///< nombre maximal de couches d'un tableau de textures
			uint32 maxColorAttachments = 8; ///< nombre maximal de cibles de couleur d'une passe
			uint32 maxUniformBufferRange = 65536; ///< taille maximale liée d'un tampon d'uniformes, en octets
			uint32 maxStorageBufferRange = 0; ///< taille maximale liée d'un tampon de stockage, en octets
			uint32 maxPushConstantBytes = 128; ///< taille maximale des constantes poussées, en octets
			uint32 maxVertexAttributes = 16; ///< nombre maximal d'attributs de sommet
			uint32 maxVertexBindings = 16; ///< nombre maximal de flux de sommets
			uint32 maxComputeGroupSizeX = 1024; ///< taille maximale d'un groupe de calcul, en X
			uint32 maxComputeGroupSizeY = 1024; ///< taille maximale d'un groupe de calcul, en Y
			uint32 maxComputeGroupSizeZ = 64; ///< taille maximale d'un groupe de calcul, en Z
			uint32 maxComputeSharedMemory = 32768; ///< mémoire partagée maximale d'un nuanceur de calcul, en octets
			/// @brief (02/12/2026) le nombre MAXIMAL de groupes d'un Dispatch, par axe
			/// (Vulkan : maxComputeWorkGroupCount ; DX11 et DX12 : 65535 par axe, D3D11_CS_DISPATCH_MAX_THREAD_GROUPS_
			/// PER_DIMENSION ; OpenGL : GL_MAX_COMPUTE_WORK_GROUP_COUNT ; Metal et logiciel : la valeur par defaut).
			uint32 maxComputeWorkGroupCountX = 65535;
			uint32 maxComputeWorkGroupCountY = 65535; ///< nombre maximal de groupes d'un Dispatch, en Y
			uint32 maxComputeWorkGroupCountZ = 65535; ///< nombre maximal de groupes d'un Dispatch, en Z
			uint32 maxDescriptorSets = 4; ///< nombre maximal de jeux de descripteurs liés
			uint32 maxSamplerAnisotropy = 16; ///< anisotropie maximale d'un échantillonneur
			/// @brief Combien d'echantillonneurs l'etage FRAGMENT peut adresser.
			/// AJOUTE LE 2026-09-02, et c'est le champ qui manquait : cette
			/// structure portait 16 limites, aucune n'etait celle-ci -- donc le
			/// moteur ne POUVAIT PAS s'adapter a la seule limite qui ait casse une
			/// cible (PBR : 17 demandes, WebGL2 en accorde 16, ecran vide).
			/// Une capacite qu'on n'interroge pas ne peut porter aucune doublure.
			/// Defaut = 16 : ce n'est pas un zero par defaut, c'est une valeur
			/// DECIDEE -- le minimum garanti par WebGL2/GLES 3.0. Un backend qui
			/// echoue a repondre laisse donc la valeur la plus CONTRAIGNANTE, pas
			/// la plus optimiste.
			uint32 maxFragmentTextureUnits = 16;
			/// @brief alignement minimal d'un décalage dans un tampon d'uniformes, en octets
			uint32 minUniformBufferAlign = 256;
			/// @brief alignement minimal d'un décalage dans un tampon de stockage, en octets
			uint32 minStorageBufferAlign = 16;
			uint64 vramBytes = 0; ///< mémoire vidéo dédiée, en octets ; 0 si inconnue

			/// @brief Fonctionnalités
			bool tessellationShaders = false;
			bool geometryShaders = false; ///< nuanceurs de géométrie
			bool meshShaders = false; ///< DX12/VK 1.2+/Metal 3
			bool computeShaders = false; ///< nuanceurs de calcul
			bool drawIndirect = false; ///< dessin indirect
			bool drawIndirectCount = false; ///< DX12/VK 1.2+
			bool multiDrawIndirect = false; ///< dessin indirect multiple
			bool indirectDispatch = false; ///< compute DispatchIndirect
			bool bindlessTextures = false; ///< DX12/VK descriptor indexing
			bool rayTracing = false;	   ///< DX12 DXR / VK KHR_ray_tracing
			/// @brief (13/11/2026, plan RTX etape 1) les structures d'acceleration (BLAS, TLAS) se construisent et un
			///        nuanceur
			/// de calcul les traverse par rayQuery. Rempli par Vulkan quand NkVulkanDesc.rayTracing est demande et que
			/// la carte a VK_KHR_acceleration_structure + VK_KHR_ray_query ; faux partout ailleurs. rayTracing le suit.
			bool rayQuery = false;
			bool variableRateShading = false; ///< taux d'ombrage variable
			bool conservativeRasterization = false; ///< rastérisation conservative
			bool depthClipControl = false; ///< contrôle de la plage de profondeur du découpage
			bool shaderFloat16 = false; ///< flottants 16 bits dans les nuanceurs
			bool shaderInt16 = false; ///< entiers 16 bits dans les nuanceurs
			bool shaderAtomicInt64 = false; ///< opérations atomiques sur entiers 64 bits dans les nuanceurs
			bool shaderAtomicFloat = false; ///< opérations atomiques sur flottants dans les nuanceurs
			bool timestampQueries = false; ///< requêtes d'horodatage
			bool pipelineStats = false; ///< statistiques de pipeline
			bool multiViewport = false; ///< plusieurs zones d'affichage
			bool independentBlend = false; ///< mélange indépendant par cible de couleur
			bool logicOp = false; ///< opérations logiques sur la couleur
			bool textureCompressionBC = false; ///< compression de textures BC
			bool textureCompressionETC2 = false; ///< compression de textures ETC2
			bool textureCompressionASTC = false; ///< compression de textures ASTC
			bool nonPowerOfTwoTextures = true; ///< textures dont les côtés ne sont pas des puissances de deux
			bool mipGenInShader = true; ///< génération des niveaux de détail par nuanceur

			/// @brief MSAA supportés
			bool msaa2x = false;
			bool msaa4x = false; ///< anticrénelage à 4 échantillons
			bool msaa8x = false; ///< anticrénelage à 8 échantillons
			bool msaa16x = false; ///< anticrénelage à 16 échantillons

			// =====================================================================
			// LE CONTRAT D'ECHANTILLONNAGE : deux questions, et elles sont DISTINCTES
			// =====================================================================
			// EXPRIMABLE : la valeur existe dans l'enum NkSampleCount.
			// HONORABLE  : ce peripherique sait reellement la rendre.
			//
			// Les confondre est un mensonge a echeance, et il est DEJA la :
			//   - NkSampleCount declare NK_SampleCount_S32 et NK_SampleCount_S64. Ils sont EXPRIMABLES.
			//     AUCUN backend ne les honore.
			//   - NkVulkanDevice::ToVkSamples() est un switch dont le default: rend
			//     VK_SAMPLE_COUNT_1_BIT. Demander 32, 64 : ou 3 par un cast depuis un
			//     entier de configuration, ce que permet NkRendererConfig::msaaSamples
			//     donne donc UN echantillon : sans erreur, sans journal, sans retour.
			//     L'appelant croit avoir du MSAA et n'en a pas. C'est exactement
			//     « un repli qui preserve success n'est pas un repli, c'est un mensonge ».
			//     (25/12/2026) Fermé pour les textures : NkVulkanDevice::CreateTexture refuse (journal,
			//     handle nul) tout nombre que SupportsSamples refuse, et QueryCaps lit les drapeaux sur la
			//     carte au lieu de les fabriquer (banc NkMsaaVulkanCheck : 9 OK / 0 FAIL).
			//
			// Cette fonction rend la question DICIBLE avant quelle atteigne un backend.
			// Elle ne corrige pas ToVkSamples : elle permet de ne jamais l'appeler avec
			// une valeur quil va trahir en silence.
			//
			// ⚠️ C'est une REGLE, pas une liste : « puissance de deux » et « le drapeau
			// correspondant » se verifient par calcul. Le banc NkMsaaContractCheck
			// enumere les 16 combinaisons de drapeaux, donc un drapeau ajoute sans
			// case correspondant est DIT, il ne passe pas.
			/**
			 * @fn SupportsSamples
			 * @brief Dit si le périphérique honore un nombre d'échantillons, avant qu'un dorsal ne le reçoive.
			 * @param s Nombre d'échantillons demandé.
			 * @return Vrai pour 1, et pour 2, 4, 8 ou 16 si le drapeau msaa correspondant est posé ; faux sinon.
			 */
			bool SupportsSamples(NkSampleCount s) const {
				// UNE SEULE REGLE, EXPRIMEE UNE SEULE FOIS.
				// ⚠️ La premiere version portait EN PLUS une garde explicite
				// « n est-il une puissance de deux ? ». Elle etait REDONDANTE : le
				// default: ci-dessous refuse deja 0, 3, 5, 6, 7, 32, 64, 100...
				// MESURE : retirer cette garde ne faisait tomber AUCUN cas du banc
				// NkMsaaContractCheck : ni en build incremental, ni en table rase.
				// Deux protections pour le meme cas rendent le banc incapable de dire
				// LAQUELLE tient, et laissent une des deux etre du code que rien ne
				// peut prouver juste.
				switch (static_cast<uint32>(s)) {
					case 1:
						return true; // pas de MSAA : toujours honorable
					case 2:
						return msaa2x;
					case 4:
						return msaa4x;
					case 8:
						return msaa8x;
					case 16:
						return msaa16x;
					// 0, 3, 5, 7... : inexprimables. 32, 64 : exprimables, jamais honorables.
					default:
						return false;
				}
			}

			// Le plus grand nombre d'echantillons que ce peripherique honore.
			// ⚠️ Etait recopie a la main dans GetContextInfo() : une seule source
			// desormais, sinon les deux divergent le jour ou un drapeau s'ajoute.
			/**
			 * @fn MaxSamples
			 * @brief Donne le plus grand nombre d'échantillons que le périphérique honore.
			 * @return 16, 8, 4, 2 ou 1, d'après les drapeaux msaa.
			 */
			uint32 MaxSamples() const {
				if (msaa16x)
					return 16u;
				if (msaa8x)
					return 8u;
				if (msaa4x)
					return 4u;
				if (msaa2x)
					return 2u;
				return 1u;
			}
	};

	// =============================================================================
	// Infos d'upload (pour NkIDevice::WriteBuffer/WriteTexture)
	// =============================================================================
	/**
	 * @struct NkMappedMemory
	 * @brief Mémoire d'un tampon projetée côté CPU : adresse, taille, et pas des rangées et des tranches.
	 */
	struct NkMappedMemory {
			void *ptr = nullptr; ///< adresse de la mémoire projetée ; nullptr si la projection a échoué
			uint64 size = 0; ///< taille projetée, en octets
			uint32 rowPitch = 0; ///< octets par rangée (textures)
			uint32 depthPitch = 0; ///< octets par tranche (textures 3D)

			/**
			 * @fn IsValid
			 * @brief Dit si la projection a réussi.
			 * @return Vrai si l'adresse n'est pas nulle.
			 */
			bool IsValid() const {
				return ptr != nullptr;
			}
	};

	// =============================================================================
	// Frame context (synchronisation par frame en vol)
	// =============================================================================
	/**
	 * @struct NkFrameContext
	 * @brief Contexte d'une image en vol : son indice dans l'anneau, son numéro global et sa barrière de fin.
	 */
	struct NkFrameContext {
			uint32 frameIndex = 0;	  ///< 0..maxFramesInFlight-1
			uint64 frameNumber = 0;	  ///< compteur global croissant
			NkFenceHandle frameFence; ///< signalé quand le GPU a fini ce frame
	};

	// NkISwapchain : esquissée dans NkISwapchain.h (interface multi-fenêtre optionnelle), rangé le 25/12/2026 dans
	// NKRHI/hors_service/ : il ne compilait pas et personne ne l'incluait (voir son LISEZMOI.md).
	// Pour le cas standard mono-fenêtre, le device gère son swapchain en interne
	// via BeginFrame / SubmitAndPresent / EndFrame / OnResize.

	// =============================================================================
	// NkIDevice : interface abstraite complète
	// =============================================================================
	/**
	 * @class NkIDevice
	 * @brief Interface abstraite d'un périphérique GPU : création des ressources, commandes, soumission, images.
	 * @ingroup RHIModule
	 * @note Chaque dorsal (OpenGL, Vulkan, DirectX 11 et 12, Metal, logiciel) l'implémente ; on l'obtient par
	 *       NkDeviceFactory. Les Destroy* remettent la poignée reçue à zéro.
	 */
	class NkIDevice {
		public:
			/// @brief Destructeur virtuel : un device se détruit par son interface.
			virtual ~NkIDevice() = default;

			// ── Cycle de vie ─────────────────────────────────────────────────────────
			// Créer depuis un bloc d'init backend-agnostic.
			/**
			 * @fn Initialize
			 * @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux.
			 * @param init Fenêtre, API voulue et options.
			 * @return Vrai si le périphérique est prêt.
			 */
			virtual bool Initialize(const NkDeviceInitInfo &init) = 0;
			/**
			 * @fn Shutdown
			 * @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite.
			 */
			virtual void Shutdown() = 0;
			/**
			 * @fn IsValid
			 * @brief Dit si le périphérique est initialisé et utilisable.
			 * @return Vrai entre un Initialize réussi et Shutdown.
			 */
			virtual bool IsValid() const = 0;
			/**
			 * @fn GetApi
			 * @brief Donne l'API graphique du dorsal.
			 * @return L'API (OpenGL, Vulkan, DirectX 11, DirectX 12, Metal, logiciel).
			 */
			virtual NkGraphicsApi GetApi() const = 0;

			// Le swapchain applique-t-il l'encodage gamma sRGB à la présentation ?
			// (dépend de NkContextDesc::swapchainFormat, cf. NkSwapchainFormat). Sert au
			// tonemap : si true → gamma=1.0 (le swapchain encode), sinon gamma manuel.
			// Défaut false (UNORM, comportement par défaut Nkentseu).
			/**
			 * @fn IsSwapchainSrgb
			 * @brief Dit si la chaîne d'échange encode elle-même le gamma sRGB à la présentation.
			 * @return Vrai si le format de la chaîne est sRGB (le tonemap garde alors gamma = 1) ; faux par défaut.
			 */
			virtual bool IsSwapchainSrgb() const {
				return false;
			}

			/**
			 * @fn GetCaps
			 * @brief Donne les capacités du périphérique.
			 * @return Une référence valable tant que le périphérique vit.
			 */
			virtual const NkDeviceCaps &GetCaps() const = 0;

			/**
			 * @fn GetContextInfo
			 * @brief Résume le contexte : API, mémoire vidéo, calcul, taille de texture et MSAA maximaux, taille de
			 * fenêtre.
			 * @return Les informations, tirées de GetCaps et de la chaîne d'échange.
			 */
			virtual NkContextInfo GetContextInfo() const {
				NkContextInfo info{};
				info.api = GetApi();
				const NkDeviceCaps &caps = GetCaps();
				info.vramMB = static_cast<uint32>(caps.vramBytes / (1024ull * 1024ull));
				info.computeSupported = caps.computeShaders;
				info.maxTextureSize = caps.maxTextureDim2D;
				info.maxMSAASamples = caps.MaxSamples();
				info.windowWidth = GetSwapchainWidth();
				info.windowHeight = GetSwapchainHeight();
				return info;
			}

			// =========================================================================
			// Buffers
			// =========================================================================
			/**
			 * @fn CreateBuffer
			 * @brief Crée un tampon GPU.
			 * @param desc Description du tampon.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkBufferHandle CreateBuffer(const NkBufferDesc &desc) = 0;
			/**
			 * @fn DestroyBuffer
			 * @brief Détruit un tampon.
			 * @param handle Poignée du tampon ; remise à zéro.
			 */
			virtual void DestroyBuffer(NkBufferHandle &handle) = 0;

			// Upload synchrone depuis CPU (bloque jusqu'à completion)
			/**
			 * @fn WriteBuffer
			 * @brief Copie des octets du CPU dans un tampon et attend la fin de la copie.
			 * @param buf    Tampon destination.
			 * @param data   Octets à copier.
			 * @param size   Nombre d'octets.
			 * @param offset Décalage dans le tampon.
			 * @return Vrai si la copie a eu lieu.
			 */
			virtual bool WriteBuffer(NkBufferHandle buf, const void *data, uint64 size, uint64 offset = 0) = 0;

			// Upload via staging buffer (async, non-bloquant)
			/**
			 * @fn WriteBufferAsync
			 * @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre.
			 * @param buf    Tampon destination.
			 * @param data   Octets à copier (recopiés avant le retour).
			 * @param size   Nombre d'octets.
			 * @param offset Décalage dans le tampon.
			 * @return Vrai si la copie est programmée.
			 */
			virtual bool WriteBufferAsync(NkBufferHandle buf, const void *data, uint64 size, uint64 offset = 0) = 0;

			// Readback synchrone (bloque)
			/**
			 * @fn ReadBuffer
			 * @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU.
			 * @param buf    Tampon source.
			 * @param out    Zone qui reçoit les octets.
			 * @param size   Nombre d'octets.
			 * @param offset Décalage dans le tampon.
			 * @return Vrai si la lecture a eu lieu.
			 */
			virtual bool ReadBuffer(NkBufferHandle buf, void *out, uint64 size, uint64 offset = 0) = 0;

			// Map/Unmap (pour Upload/Readback buffers)
			/**
			 * @fn MapBuffer
			 * @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture).
			 * @param buf    Tampon.
			 * @param offset Décalage en octets.
			 * @param size   Nombre d'octets (0 : jusqu'à la fin).
			 * @return La mémoire projetée ; IsValid() est faux en cas d'échec.
			 */
			virtual NkMappedMemory MapBuffer(NkBufferHandle buf, uint64 offset = 0, uint64 size = 0) = 0;
			/**
			 * @fn UnmapBuffer
			 * @brief Termine la projection ouverte par MapBuffer.
			 * @param buf Tampon.
			 */
			virtual void UnmapBuffer(NkBufferHandle buf) = 0;

			// =========================================================================
			// Textures
			// =========================================================================
			/**
			 * @fn CreateTexture
			 * @brief Crée une texture.
			 * @param desc Description de la texture.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkTextureHandle CreateTexture(const NkTextureDesc &desc) = 0;
			/**
			 * @fn DestroyTexture
			 * @brief Détruit une texture.
			 * @param handle Poignée de la texture ; remise à zéro.
			 */
			virtual void DestroyTexture(NkTextureHandle &handle) = 0;

			// Upload d'une texture 2D entière (mip 0, layer 0)
			/**
			 * @fn WriteTexture
			 * @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie.
			 * @param tex      Texture destination.
			 * @param pixels   Pixels à copier.
			 * @param rowPitch Pas d'une rangée source en octets (0 : rangées serrées).
			 * @return Vrai si la copie a eu lieu.
			 */
			virtual bool WriteTexture(NkTextureHandle tex, const void *pixels, uint32 rowPitch = 0) = 0;

			// Upload d'un mip/layer spécifique
			/**
			 * @fn WriteTextureRegion
			 * @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie.
			 * @param tex        Texture destination.
			 * @param pixels     Pixels à copier.
			 * @param x          Origine X de la boîte.
			 * @param y          Origine Y de la boîte.
			 * @param z          Origine Z de la boîte (textures 3D).
			 * @param width      Largeur de la boîte.
			 * @param height     Hauteur de la boîte.
			 * @param depth      Profondeur de la boîte.
			 * @param mipLevel   Niveau de mip.
			 * @param arrayLayer Couche (face d'un cube, élément d'un tableau).
			 * @param rowPitch   Pas d'une rangée source en octets (0 : rangées serrées).
			 * @return Vrai si la copie a eu lieu.
			 */
			virtual bool WriteTextureRegion(NkTextureHandle tex, const void *pixels, uint32 x, uint32 y, uint32 z,
											uint32 width, uint32 height, uint32 depth, uint32 mipLevel = 0,
											uint32 arrayLayer = 0, uint32 rowPitch = 0) = 0;

			// (19/11/2026) La meme ecriture, SANS ATTENDRE que la carte l'ait faite : les pixels
			// sont recopies avant le retour, la copie part sur la file de l'image, et ce qui est soumis apres la voit.
			// Vulkan l'implemente (tampon de transit libere quand sa barriere de fin est passee) ; par defaut, les
			// autres dorsaux font l'ecriture ordinaire.
			/**
			 * @fn WriteTextureRegionAsync
			 * @brief Comme WriteTextureRegion, sans attendre la carte : les pixels sont recopiés avant le retour, et ce
			 *        qui est soumis ensuite voit l'écriture.
			 * @param tex        Texture destination.
			 * @param pixels     Pixels à copier.
			 * @param x          Origine X de la boîte.
			 * @param y          Origine Y de la boîte.
			 * @param z          Origine Z de la boîte.
			 * @param width      Largeur de la boîte.
			 * @param height     Hauteur de la boîte.
			 * @param depth      Profondeur de la boîte.
			 * @param mipLevel   Niveau de mip.
			 * @param arrayLayer Couche.
			 * @param rowPitch   Pas d'une rangée source (0 : rangées serrées).
			 * @return Vrai si l'écriture est faite ou programmée.
			 * @note Seul Vulkan l'implémente sans attente ; par défaut, les autres dorsaux appellent
			 * WriteTextureRegion.
			 */
			virtual bool WriteTextureRegionAsync(NkTextureHandle tex, const void *pixels, uint32 x, uint32 y, uint32 z,
												 uint32 width, uint32 height, uint32 depth, uint32 mipLevel = 0,
												 uint32 arrayLayer = 0, uint32 rowPitch = 0) {
				return WriteTextureRegion(tex, pixels, x, y, z, width, height, depth, mipLevel, arrayLayer, rowPitch);
			}

			// Génération automatique des mip-maps (synchrone)
			/**
			 * @fn GenerateMipmaps
			 * @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin.
			 * @param tex    Texture.
			 * @param filter Filtre de réduction.
			 * @return Vrai si les mips sont produits.
			 */
			virtual bool GenerateMipmaps(NkTextureHandle tex, NkFilter filter = NkFilter::NK_Filter_Linear) = 0;

			// Combien de televersements de texture COMPRESSEE le pilote a refuses
			// depuis le debut. Zero par defaut : un dorsal qui ne compte pas rend
			// zero, et c'est honnete tant qu'il ne pretend pas le contraire.
			//
			// 🔴 Existe parce que le 2026-09-05, vingt-cinq refus consecutifs sont
			// passes inaperçus : le chiffre de chargement s'ameliorait, l'image
			// etait noire, et rien ne comptait. Un appel qui echoue sans compteur
			// est un appel qui reussit, du point de vue de celui qui mesure.
			/**
			 * @fn GetCompressedUploadErrors
			 * @brief Compte les envois de textures compressées que le pilote a refusés depuis le début.
			 * @return Le nombre de refus ; 0 pour un dorsal qui ne compte pas.
			 */
			[[nodiscard]] virtual uint32 GetCompressedUploadErrors() const {
				return 0u;
			}

			// =========================================================================
			// Samplers
			// =========================================================================
			/**
			 * @fn CreateSampler
			 * @brief Crée un échantillonneur.
			 * @param desc Description de l'échantillonneur.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkSamplerHandle CreateSampler(const NkSamplerDesc &desc) = 0;
			/**
			 * @fn DestroySampler
			 * @brief Détruit un échantillonneur.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroySampler(NkSamplerHandle &handle) = 0;

			// =========================================================================
			// Shaders
			// =========================================================================
			/**
			 * @fn CreateShader
			 * @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne).
			 * @param desc Description du nuanceur.
			 * @return Sa poignée, invalide si la compilation échoue.
			 */
			virtual NkShaderHandle CreateShader(const NkShaderDesc &desc) = 0;
			/**
			 * @fn DestroyShader
			 * @brief Détruit un nuanceur.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyShader(NkShaderHandle &handle) = 0;

			// =========================================================================
			// Pipelines (compilés et cachés)
			// =========================================================================
			/**
			 * @fn CreateGraphicsPipeline
			 * @brief Crée un pipeline graphique.
			 * @param desc Description du pipeline.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &desc) = 0;
			/**
			 * @fn CreateComputePipeline
			 * @brief Crée un pipeline de calcul.
			 * @param desc Description du pipeline.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &desc) = 0;
			/**
			 * @fn DestroyPipeline
			 * @brief Détruit un pipeline, graphique ou de calcul.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyPipeline(NkPipelineHandle &handle) = 0;

			// Pipeline cache : sérialise/désérialise le cache compilé sur disque
			// Permet de sauter la recompilation au prochain lancement
			/**
			 * @fn SavePipelineCache
			 * @brief Écrit sur disque le cache des pipelines compilés, pour sauter la compilation au lancement suivant.
			 * @param path Chemin du fichier.
			 * @return Vrai si le cache est écrit ; faux par défaut (dorsal sans cache).
			 */
			virtual bool SavePipelineCache(const char *path) {
				(void)path;
				return false;
			}

			/**
			 * @fn LoadPipelineCache
			 * @brief Relit un cache de pipelines écrit par SavePipelineCache.
			 * @param path Chemin du fichier.
			 * @return Vrai si le cache est chargé ; faux par défaut (dorsal sans cache).
			 */
			virtual bool LoadPipelineCache(const char *path) {
				(void)path;
				return false;
			}

			// =========================================================================
			// Render Passes & Framebuffers
			// =========================================================================
			/**
			 * @fn CreateRenderPass
			 * @brief Crée une passe de rendu.
			 * @param desc Description de la passe.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &desc) = 0;
			/**
			 * @fn DestroyRenderPass
			 * @brief Détruit une passe de rendu.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyRenderPass(NkRenderPassHandle &handle) = 0;

			/**
			 * @fn CreateFramebuffer
			 * @brief Crée un framebuffer qui relie une passe à des textures réelles.
			 * @param desc Description du framebuffer.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &desc) = 0;
			/**
			 * @fn DestroyFramebuffer
			 * @brief Détruit un framebuffer.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyFramebuffer(NkFramebufferHandle &handle) = 0;

			// Recupere le RP associe a un fb. En Vulkan : retourne le RP utilise
			// pour creer ce fb (soit fourni par fbd.renderPass, soit auto-cree par
			// CreateFramebuffer si rp.id==0). Permet aux sous-systemes ecrits
			// GL-style (NkShadowSystem) de recuperer le RP implicite et de le
			// passer aux pipelines qui rendent dans ce fb. En GL/Software :
			// retourne {} (concept inutile, GL n'a pas de renderPass concret).
			// Defaut non-pur pour ne pas obliger tous les backends a override.
			/**
			 * @fn GetFramebufferRenderPass
			 * @brief Donne la passe de rendu associée à un framebuffer (celle que Vulkan a fournie ou créée pour lui).
			 * @return La poignée de la passe ; une poignée nulle par défaut et sous OpenGL ou le dorsal logiciel.
			 */
			virtual NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle /*fb*/) const {
				return {};
			}

			// DEPRECATED : utiliser NkISwapchain::GetCurrentFramebuffer() / Resize() etc.
			// Conservé pour compatibilité arrière des backends existants.

			// Framebuffer du swapchain (fenêtre principale) pour le frame courant
			/**
			 * @fn GetSwapchainFramebuffer
			 * @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale).
			 * @return La poignée du framebuffer.
			 * @note Ancienne voie, gardée pour les dorsaux existants : NkISwapchain::GetCurrentFramebuffer la remplace.
			 */
			virtual NkFramebufferHandle GetSwapchainFramebuffer() const = 0;
			/**
			 * @fn GetSwapchainRenderPass
			 * @brief Donne la passe de rendu de la chaîne d'échange.
			 * @return La poignée de la passe.
			 */
			virtual NkRenderPassHandle GetSwapchainRenderPass() const = 0;
			/**
			 * @fn GetSwapchainFormat
			 * @brief Donne le format couleur de la chaîne d'échange.
			 * @return Le format.
			 */
			virtual NkGPUFormat GetSwapchainFormat() const = 0;
			/**
			 * @fn GetSwapchainDepthFormat
			 * @brief Donne le format de profondeur de la chaîne d'échange.
			 * @return Le format.
			 */
			virtual NkGPUFormat GetSwapchainDepthFormat() const = 0;
			/**
			 * @fn GetSwapchainWidth
			 * @brief Donne la largeur de la chaîne d'échange.
			 * @return Largeur en pixels.
			 */
			virtual uint32 GetSwapchainWidth() const = 0;
			/**
			 * @fn GetSwapchainHeight
			 * @brief Donne la hauteur de la chaîne d'échange.
			 * @return Hauteur en pixels.
			 */
			virtual uint32 GetSwapchainHeight() const = 0;

			// =========================================================================
			// Descriptor Sets
			// =========================================================================
			// Layout (schéma de binding : partagé entre plusieurs sets)
			/**
			 * @fn CreateDescriptorSetLayout
			 * @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux.
			 * @param desc Liste des liaisons.
			 * @return Sa poignée, invalide en cas d'échec.
			 */
			virtual NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &desc) = 0;
			/**
			 * @fn DestroyDescriptorSetLayout
			 * @brief Détruit une disposition de jeu de descripteurs.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyDescriptorSetLayout(NkDescSetHandle &handle) = 0;

			// Set (instance concrète d'un layout, mise à jour avec les vraies ressources)
			/**
			 * @fn AllocateDescriptorSet
			 * @brief Alloue un jeu de descripteurs d'après une disposition.
			 * @param layoutHandle Disposition du jeu.
			 * @return La poignée du jeu, invalide en cas d'échec.
			 */
			virtual NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) = 0;
			/**
			 * @fn FreeDescriptorSet
			 * @brief Libère un jeu de descripteurs.
			 * @param handle Poignée du jeu ; remise à zéro.
			 */
			virtual void FreeDescriptorSet(NkDescSetHandle &handle) = 0;

			// Écrire les ressources dans le set
			/**
			 * @fn UpdateDescriptorSets
			 * @brief Écrit des ressources dans des jeux de descripteurs.
			 * @param writes Tableau des écritures.
			 * @param count  Nombre d'écritures.
			 */
			virtual void UpdateDescriptorSets(const NkDescriptorWrite *writes, uint32 count) = 0;

			// Shortcut pour un seul buffer uniform
			/**
			 * @fn BindUniformBuffer
			 * @brief Raccourci : relie un tampon d'uniformes à une liaison d'un jeu.
			 * @param set     Jeu de descripteurs.
			 * @param binding Numéro de la liaison.
			 * @param buf     Tampon d'uniformes.
			 * @param range   Octets visibles (0 : tout le tampon).
			 */
			void BindUniformBuffer(NkDescSetHandle set, uint32 binding, NkBufferHandle buf, uint64 range = 0) {
				NkDescriptorWrite w{};
				w.set = set;
				w.binding = binding;
				w.type = NkDescriptorType::NK_DescriptorType_Uniform_Buffer;
				w.buffer = buf;
				w.bufferRange = range;
				UpdateDescriptorSets(&w, 1);
			}

			// Shortcut texture + sampler
			/**
			 * @fn BindTextureSampler
			 * @brief Raccourci : relie une texture et son échantillonneur combinés à une liaison d'un jeu.
			 * @param set     Jeu de descripteurs.
			 * @param binding Numéro de la liaison.
			 * @param tex     Texture.
			 * @param samp    Échantillonneur.
			 */
			void BindTextureSampler(NkDescSetHandle set, uint32 binding, NkTextureHandle tex, NkSamplerHandle samp) {
				NkDescriptorWrite w{};
				w.set = set;
				w.binding = binding;
				w.type = NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler;
				w.texture = tex;
				w.sampler = samp;
				UpdateDescriptorSets(&w, 1);
			}

			// =========================================================================
			// Command Buffers
			// =========================================================================
			/**
			 * @fn CreateCommandBuffer
			 * @brief Crée un tampon de commandes.
			 * @param type Sorte de file visée (graphique, calcul, copie).
			 * @return Le tampon, possédé par le périphérique ; nullptr en cas d'échec.
			 */
			virtual NkICommandBuffer *
			CreateCommandBuffer(NkCommandBufferType type = NkCommandBufferType::NK_CommandBufferType_Graphics) = 0;
			/**
			 * @fn DestroyCommandBuffer
			 * @brief Détruit un tampon de commandes.
			 * @param cb Pointeur vers le tampon ; remis à nullptr.
			 */
			virtual void DestroyCommandBuffer(NkICommandBuffer *&cb) = 0;

			// =========================================================================
			// Soumission & Synchronisation
			// =========================================================================
			// Soumettre un ou plusieurs command buffers
			/**
			 * @fn Submit
			 * @brief Soumet des tampons de commandes à la file graphique.
			 * @param cbs         Tableau des tampons.
			 * @param count       Nombre de tampons.
			 * @param signalFence Barrière signalée quand le GPU a fini (nulle : aucune).
			 */
			virtual void Submit(NkICommandBuffer *const *cbs, uint32 count,
								NkFenceHandle signalFence = NkFenceHandle::Null()) = 0;

			// Soumettre et présenter en une seule opération (cas le plus courant)
			/**
			 * @fn SubmitAndPresent
			 * @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant).
			 * @param cb Tampon de commandes de l'image.
			 */
			virtual void SubmitAndPresent(NkICommandBuffer *cb) = 0;

			// Synchronisation CPU/GPU
			/**
			 * @fn CreateFence
			 * @brief Crée une barrière que le CPU peut attendre.
			 * @param signaled Vrai pour la créer déjà signalée.
			 * @return Sa poignée.
			 */
			virtual NkFenceHandle CreateFence(bool signaled = false) = 0;
			/**
			 * @fn DestroyFence
			 * @brief Détruit une barrière.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyFence(NkFenceHandle &handle) = 0;
			/**
			 * @fn WaitFence
			 * @brief Attend qu'une barrière soit signalée.
			 * @param fence     Barrière.
			 * @param timeoutNs Délai maximal en nanosecondes (UINT64_MAX : sans limite).
			 * @return Vrai si la barrière est signalée, faux si le délai a expiré.
			 */
			virtual bool WaitFence(NkFenceHandle fence, uint64 timeoutNs = UINT64_MAX) = 0;
			/**
			 * @fn IsFenceSignaled
			 * @brief Dit, sans attendre, si une barrière est signalée.
			 * @param fence Barrière.
			 * @return Vrai si elle l'est.
			 */
			virtual bool IsFenceSignaled(NkFenceHandle fence) = 0;
			/**
			 * @fn ResetFence
			 * @brief Remet une barrière à l'état non signalé.
			 * @param fence Barrière.
			 */
			virtual void ResetFence(NkFenceHandle fence) = 0;

			// Attendre que TOUT le GPU soit idle (flush complet : utiliser avec parcimonie)
			/**
			 * @fn WaitIdle
			 * @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			 * rechargements.
			 */
			virtual void WaitIdle() = 0;

			// =========================================================================
			// Frame management (triple buffering, frame index, etc.)
			// =========================================================================
			/**
			 * @fn BeginFrame
			 * @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de la
			 *        chaîne d'échange.
			 * @param frame Reçoit l'indice, le numéro et la barrière de l'image.
			 * @return Faux si l'image ne peut pas être rendue (fenêtre réduite, chaîne à recréer) : ne rien dessiner.
			 */
			virtual bool BeginFrame(NkFrameContext &frame) = 0;
			/**
			 * @fn EndFrame
			 * @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant.
			 * @param frame Contexte rendu par BeginFrame.
			 */
			virtual void EndFrame(NkFrameContext &frame) = 0;
			/**
			 * @fn GetFrameIndex
			 * @brief Donne l'indice de l'image courante dans l'anneau des images en vol.
			 * @return Un indice entre 0 et GetMaxFramesInFlight() - 1.
			 */
			virtual uint32 GetFrameIndex() const = 0;
			/**
			 * @fn GetMaxFramesInFlight
			 * @brief Donne le nombre d'images que le CPU peut préparer d'avance.
			 * @return La taille de l'anneau.
			 */
			virtual uint32 GetMaxFramesInFlight() const = 0;
			/**
			 * @fn GetFrameNumber
			 * @brief Donne le numéro global de l'image courante.
			 * @return Un compteur qui ne fait que croître.
			 */
			virtual uint64 GetFrameNumber() const = 0;

			// =========================================================================
			// Resize (fenêtre redimensionnée)
			// =========================================================================
			/**
			 * @fn OnResize
			 * @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre.
			 * @param width  Nouvelle largeur en pixels.
			 * @param height Nouvelle hauteur en pixels.
			 */
			virtual void OnResize(uint32 width, uint32 height) = 0;

			// Mobile (Android/HarmonyOS) : l'OS peut DETRUIRE et RECREER la fenetre
			// native (mise en arriere-plan, relayout plein ecran/immersif, splash).
			// La surface de presentation du device (surface EGL, swapchain) pointe
			// alors sur une fenetre morte : le rendu continue "avec succes" mais
			// plus rien n'atteint l'ecran. L'application doit rappeler cette
			// methode avec le NkSurfaceDesc COURANT (window.GetSurfaceDesc()) a
			// chaque NkWindowShownEvent ; le device re-attache sa surface si la
			// fenetre native a change (no-op sinon, et no-op sur desktop ou la
			// surface ne change jamais).
			/**
			 * @fn RecreateSurface
			 * @brief Rattache la surface de présentation à la fenêtre native courante, que le système mobile a pu
			 *        détruire et recréer.
			 * @param surf Description de la surface courante (window.GetSurfaceDesc()).
			 * @return Vrai si la surface est utilisable ; vrai par défaut (sans effet sur ordinateur).
			 * @note À rappeler à chaque NkWindowShownEvent sur Android et HarmonyOS : sinon le rendu « réussit » mais
			 *       n'atteint plus l'écran.
			 */
			virtual bool RecreateSurface(const NkSurfaceDesc &surf) {
				(void)surf;
				return true;
			}

			// =========================================================================
			// Queries GPU (timing, stats pipeline)
			// =========================================================================
			/**
			 * @fn BeginTimestampQuery
			 * @brief Pose un horodatage GPU de début (sans effet par défaut).
			 * @param index Numéro de la requête.
			 */
			virtual void BeginTimestampQuery(uint32 index) {
			}

			/**
			 * @fn EndTimestampQuery
			 * @brief Pose un horodatage GPU de fin (sans effet par défaut).
			 * @param index Numéro de la requête.
			 */
			virtual void EndTimestampQuery(uint32 index) {
			}

			/**
			 * @fn GetTimestampResults
			 * @brief Relit des horodatages GPU.
			 * @param outNs Reçoit les temps en nanosecondes.
			 * @param count Nombre de temps à lire.
			 * @return Vrai si les résultats sont lus ; faux par défaut.
			 */
			virtual bool GetTimestampResults(uint64 *outNs, uint32 count) {
				return false;
			}

			/**
			 * @fn GetTimestampPeriodNs
			 * @brief Donne la durée d'un tic d'horodatage GPU.
			 * @return Nanosecondes par tic ; 1 par défaut.
			 */
			virtual float32 GetTimestampPeriodNs() {
				return 1.f;
			}

			// =========================================================================
			// (13/11/2026, plan RTX etape 1) LES STRUCTURES D'ACCELERATION (lancer de rayons materiel)
			// =========================================================================
			// Par defaut : NON PRIS EN CHARGE -- poignee nulle, taille et adresse 0 (DX11, DX12 avant DXR, OpenGL,
			// Metal, logiciel, et Vulkan sans NkVulkanDesc.rayTracing). La construction est SYNCHRONE (le dispositif
			// attend la fin) ; une TLAS reference ses BLAS par adresse : detruire une BLAS avant la TLAS qui l'emploie
			// est une faute.
			/**
			 * @fn CreateBottomLevelAS
			 * @brief Construit une BLAS (triangles) et attend la fin de la construction.
			 * @return Sa poignée ; nulle par défaut (dorsal sans lancer de rayons matériel).
			 */
			virtual NkAccelStructHandle CreateBottomLevelAS(const NkBlasDesc & /*desc*/) {
				return NkAccelStructHandle::Null();
			}

			/**
			 * @fn CreateTopLevelAS
			 * @brief Construit une TLAS à partir d'instances de BLAS, et attend la fin de la construction.
			 * @return Sa poignée ; nulle par défaut.
			 * @note La TLAS désigne ses BLAS par adresse : détruire une BLAS avant la TLAS qui l'emploie est une faute.
			 */
			virtual NkAccelStructHandle CreateTopLevelAS(const NkTlasDesc & /*desc*/) {
				return NkAccelStructHandle::Null();
			}

			/**
			 * @fn DestroyAccelStruct
			 * @brief Détruit une structure d'accélération.
			 * @param handle Poignée ; remise à zéro.
			 */
			virtual void DestroyAccelStruct(NkAccelStructHandle &handle) {
				handle = NkAccelStructHandle::Null();
			}

			/**
			 * @fn GetAccelStructSize
			 * @brief Donne la taille d'une structure d'accélération dans la mémoire de la carte.
			 * @return Taille en octets ; 0 par défaut.
			 */
			virtual uint64 GetAccelStructSize(NkAccelStructHandle /*handle*/) const {
				return 0;
			}

			/**
			 * @fn GetAccelStructDeviceAddress
			 * @brief Donne l'adresse d'une structure sur la carte (ce qu'une instance de TLAS désigne).
			 * @return L'adresse GPU ; 0 par défaut.
			 */
			virtual uint64 GetAccelStructDeviceAddress(NkAccelStructHandle /*handle*/) const {
				return 0;
			}

			// =========================================================================
			// Accès natif (pour interop, extensions, débogage)
			// =========================================================================
			/**
			 * @fn GetNativeDevice
			 * @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité.
			 * @return Un pointeur opaque, à convertir selon GetApi().
			 */
			virtual void *GetNativeDevice() const = 0; // VkDevice, ID3D12Device*, etc.
			/**
			 * @fn GetNativeCommandQueue
			 * @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...).
			 * @return Un pointeur opaque, ou nullptr si l'API n'en a pas.
			 */
			virtual void *GetNativeCommandQueue() const = 0;

			/**
			 * @fn GetNativePhysicalDevice
			 * @brief Donne la carte physique native (VkPhysicalDevice, adaptateur DXGI...).
			 * @return Un pointeur opaque ; nullptr par défaut.
			 */
			virtual void *GetNativePhysicalDevice() const {
				return nullptr;
			}

			/**
			 * @fn DestroyGpuSemaphore
			 * @brief Détruit un sémaphore GPU créé par CreateGpuSemaphore.
			 * @param h Poignée ; remise à zéro (seul effet par défaut).
			 */
			virtual void DestroyGpuSemaphore(NkSemaphoreHandle &h) {
				h.id = 0;
			}

			// =========================================================================
			// Statistiques et débogage
			// =========================================================================
			/**
			 * @struct FrameStats
			 * @brief Statistiques d'une image : appels de dessin et de calcul, primitives, changements d'état, temps.
			 */
			struct FrameStats {
					uint32 drawCalls = 0, dispatchCalls = 0; ///< appels de dessin et de calcul de l'image
					uint32 triangles = 0, vertices = 0; ///< triangles et sommets envoyés
					/// @brief changements de pipeline et de jeu de descripteurs
					uint32 pipelineChanges = 0, descriptorSetChanges = 0;
					uint64 gpuMemoryUsedBytes = 0; ///< mémoire de la carte utilisée, en octets
					float32 gpuTimeMs = 0.f; ///< temps de la carte pour l'image, en millisecondes
					float32 cpuSubmitTimeMs = 0.f; ///< temps de soumission côté processeur, en millisecondes
			};

			/**
			 * @fn GetLastFrameStats
			 * @brief Donne les statistiques de la dernière image.
			 * @return Une référence ; par défaut, une structure statique à zéro.
			 */
			virtual const FrameStats &GetLastFrameStats() const {
				static FrameStats s;
				return s;
			}

			/**
			 * @fn ResetFrameStats
			 * @brief Remet les statistiques à zéro (sans effet par défaut).
			 */
			virtual void ResetFrameStats() {
			}

			// =========================================================================
			// (02/12/2026) LES ERREURS DU PERIPHERIQUE, jamais un silence : le retour
			// d'une soumission (vkQueueSubmit, la presentation, l'attente d'une barriere, le retrait DX11/DX12) est lu
			// ; la PREMIERE erreur est gardee, nommee, et journalisee au niveau erreur (une fois). Un appareil perdu le
			// reste : l'application le lit ici au lieu de deviner.
			// =========================================================================
			/**
			 * @enum NkDeviceError
			 * @brief Première erreur grave rendue par le périphérique (appareil perdu, mémoire épuisée, soumission
			 * refusée).
			 */
			enum class NkDeviceError : uint32 {
				NK_DeviceError_None = 0,		  ///< tout va bien
				NK_DeviceError_Device_Lost = 1,	  ///< VK_ERROR_DEVICE_LOST, DXGI_ERROR_DEVICE_REMOVED / HUNG / RESET
				NK_DeviceError_Out_Of_Memory = 2, ///< VK_ERROR_OUT_OF_*_MEMORY, E_OUTOFMEMORY
				NK_DeviceError_Submit_Refused = 3 ///< tout autre echec d'une soumission
			};

			/**
			 * @fn GetDeviceError
			 * @brief Donne la première erreur du périphérique ; un appareil perdu le reste.
			 * @return NK_AUCUNE tant que tout va bien, sinon la première erreur notée.
			 */
			NkDeviceError GetDeviceError() const {
				return mDeviceError;
			}

			/**
			 * @fn GetDeviceErrorText
			 * @brief Donne le texte de la première erreur : son nom, l'appel du dorsal qui l'a rendue et son code.
			 * @return Une chaîne de la forme « <nom> (<appel>, code 0x<hex>) », vide s'il n'y a pas d'erreur.
			 */
			const char *GetDeviceErrorText() const {
				return mDeviceErrorText;
			}

			/**
			 * @fn DeviceErrorName
			 * @brief Donne le nom court d'une erreur du périphérique.
			 * @param e Erreur.
			 * @return « aucune », « peripherique perdu », « memoire epuisee » ou « soumission refusee ».
			 */
			static const char *DeviceErrorName(NkDeviceError e) {
				switch (e) {
					case NkDeviceError::NK_DeviceError_None:
						return "aucune";
					case NkDeviceError::NK_DeviceError_Device_Lost:
						return "peripherique perdu";
					case NkDeviceError::NK_DeviceError_Out_Of_Memory:
						return "memoire epuisee";
					default:
						return "soumission refusee";
				}
			}

		protected:
			/**
			 * @brief Garde la PREMIÈRE erreur (les suivantes ne l'écrasent pas) et compose son texte.
			 * @param e    Erreur.
			 * @param ou   Appel du dorsal qui l'a rendue (« vkQueueSubmit »...).
			 * @param code Code brut du dorsal.
			 * @return Vrai si cette erreur est la première, donc gardée.
			 */
			bool RecordDeviceError(NkDeviceError e, const char *ou, int64 code) {
				if (e == NkDeviceError::NK_DeviceError_None || mDeviceError != NkDeviceError::NK_DeviceError_None)
					return false;
				mDeviceError = e;
				// le texte, sans la bibliotheque du C : « <nom> (<ou>, code 0x<hex>) »
				uint32 n = 0;
				auto add = [&](const char *s) {
					while (s && *s && n + 1 < sizeof(mDeviceErrorText))
						mDeviceErrorText[n++] = *s++;
				};
				add(DeviceErrorName(e));
				add(" (");
				add(ou);
				add(", code 0x");
				const uint64 v = (uint64)code;
				for (int32 k = 15; k >= 0; --k) {
					const uint32 h = (uint32)((v >> (k * 4)) & 0xF);
					if (n + 1 < sizeof(mDeviceErrorText) && (h != 0 || k < 8))
						mDeviceErrorText[n++] = (char)(h < 10 ? '0' + h : 'A' + (h - 10));
				}
				add(")");
				mDeviceErrorText[n] = 0;
				return true;
			}

			NkDeviceError mDeviceError = NkDeviceError::NK_DeviceError_None;
			char mDeviceErrorText[128] = {};

		public:
			// Nommage des ressources pour les outils de débogage
			/**
			 * @fn SetDebugName
			 * @brief Nomme un tampon pour les outils de débogage (RenderDoc, PIX) ; sans effet par défaut.
			 * @param buf  Tampon.
			 * @param name Nom affiché.
			 */
			virtual void SetDebugName(NkBufferHandle buf, const char *name) {
			}

			/**
			 * @fn SetDebugName
			 * @brief Nomme une texture pour les outils de débogage ; sans effet par défaut.
			 * @param tex  Texture.
			 * @param name Nom affiché.
			 */
			virtual void SetDebugName(NkTextureHandle tex, const char *name) {
			}

			/**
			 * @fn SetDebugName
			 * @brief Nomme un pipeline pour les outils de débogage ; sans effet par défaut.
			 * @param pipe Pipeline.
			 * @param name Nom affiché.
			 */
			virtual void SetDebugName(NkPipelineHandle pipe, const char *name) {
			}

			// =========================================================================
			// Swapchain : surface de présentation (cycle de vie séparé du device)
			// =========================================================================
			// Créer un swapchain lié à ce device et à la surface fournie.
			// Le device ne possède pas de swapchain interne : l'application en crée
			// autant qu'elle veut (ex: multi-fenêtre).
			/**
			 * @fn CreateSwapchain
			 * @brief Crée une chaîne d'échange liée à ce périphérique et à une surface ; on peut en créer plusieurs
			 *        (une par fenêtre).
			 * @param init Initialisation qui porte la surface de la fenêtre.
			 * @param desc Description de la chaîne.
			 * @return La chaîne, possédée par l'appelant jusqu'à DestroySwapchain ; nullptr par défaut.
			 */
			virtual NkISwapchain *CreateSwapchain(const NkDeviceInitInfo &init, const NkSwapchainDesc &desc) {
				(void)init;
				(void)desc;
				return nullptr;
			}

			/**
			 * @fn DestroySwapchain
			 * @brief Détruit une chaîne d'échange.
			 * @param sc Pointeur vers la chaîne ; remis à nullptr.
			 */
			virtual void DestroySwapchain(NkISwapchain *&sc) {
				sc = nullptr;
			}

			// =========================================================================
			// Semaphores : synchronisation GPU-GPU (sans retour CPU)
			// =========================================================================
#ifdef CreateGpuSemaphore
#undef CreateGpuSemaphore
#endif
			/**
			 * @fn CreateGpuSemaphore
			 * @brief Crée un sémaphore qui synchronise deux soumissions GPU sans repasser par le CPU.
			 * @return Sa poignée ; nulle par défaut.
			 */
			virtual NkSemaphoreHandle CreateGpuSemaphore() {
				return {};
			}

			/**
			 * @fn DestroySemaphore
			 * @brief Détruit un sémaphore.
			 * @param handle Poignée ; remise à zéro (seul effet par défaut).
			 */
			virtual void DestroySemaphore(NkSemaphoreHandle &handle) {
				handle.id = 0;
			}

			// =========================================================================
			// Submit avec queues et semaphores
			// =========================================================================
			// Indique si le device expose une queue compute dédiée (séparée de la queue graphics).
			// Sur Vulkan/DX12 modernes, oui. Sur OpenGL/DX11, non (tout passe par la queue unique).
			/**
			 * @fn HasDedicatedComputeQueue
			 * @brief Dit si le périphérique a une file de calcul distincte de la file graphique.
			 * @return Vrai sur les Vulkan et DirectX 12 qui en ont une ; faux par défaut (OpenGL, DirectX 11).
			 */
			virtual bool HasDedicatedComputeQueue() const {
				return false;
			}

			// Submit complet avec contrôle du type de queue et des semaphores.
			// Par défaut, délègue à Submit() pour la compatibilité des backends simples.
			/**
			 * @fn SubmitOnQueue
			 * @brief Soumet sur une file donnée, avec sémaphores attendus et signalés.
			 * @param queue File visée.
			 * @param info  Tampons, sémaphores et barrière.
			 * @note Par défaut, la file et les sémaphores sont ignorés : l'appel revient à Submit sur la file
			 * principale.
			 */
			virtual void SubmitOnQueue(NkQueueType queue, const NkSubmitInfo &info) {
				// Implémentation par défaut : ignore les semaphores, soumet sur la queue principale
				Submit(info.commandBuffers, info.commandBufferCount, info.fence);
			}

			// Submit en attendant un semaphore et en en signalant un autre
			// (helper courant pour le rendu : attendre imageAvailable, signaler renderFinished)
			/**
			 * @fn SubmitGraphics
			 * @brief Raccourci : soumet un tampon sur la file graphique en attendant un sémaphore et en signalant un
			 * autre.
			 * @param cmd       Tampon de commandes.
			 * @param waitSem   Sémaphore attendu (invalide : aucun).
			 * @param waitStage Étape qui attend ce sémaphore.
			 * @param signalSem Sémaphore signalé à la fin (invalide : aucun).
			 * @param fence     Barrière signalée à la fin.
			 */
			void SubmitGraphics(NkICommandBuffer *cmd, NkSemaphoreHandle waitSem, NkPipelineStage waitStage,
								NkSemaphoreHandle signalSem, NkFenceHandle fence) {
				NkSubmitInfo info{};
				info.commandBuffers = &cmd;
				info.commandBufferCount = 1;
				info.waitSemaphores = &waitSem;
				info.waitStages = &waitStage;
				info.waitSemaphoreCount = waitSem.IsValid() ? 1 : 0;
				info.signalSemaphores = &signalSem;
				info.signalSemaphoreCount = signalSem.IsValid() ? 1 : 0;
				info.fence = fence;
				SubmitOnQueue(NkQueueType::NK_QueueType_Graphics, info);
			}

			// =========================================================================
			// Bindless descriptor heap
			// =========================================================================
			// Crée un heap de descripteurs massif pour le bindless rendering.
			// Le bindless permet d'indexer les textures/buffers directement dans le
			// shader sans binding explicite : élimine les state changes.
			/**
			 * @fn CreateBindlessHeap
			 * @brief Crée un grand tas de descripteurs que les nuanceurs indexent directement (rendu sans liaison).
			 * @param desc Capacités du tas.
			 * @return Sa poignée ; nulle par défaut (non pris en charge).
			 */
			virtual NkBindlessHeapHandle CreateBindlessHeap(const NkBindlessHeapDesc &desc) {
				(void)desc;
				return {}; // non supporté par défaut
			}

			/**
			 * @fn DestroyBindlessHeap
			 * @brief Détruit un tas sans liaison.
			 * @param handle Poignée du tas (non modifiée par défaut).
			 */
			virtual void DestroyBindlessHeap(NkBindlessHeapHandle &handle) {
				(void)handle;
			}

			// Écrire une texture dans le heap bindless à l'index donné
			/**
			 * @fn WriteBindlessTexture
			 * @brief Place une texture dans le tas sans liaison (sans effet par défaut).
			 * @param heap  Tas.
			 * @param index Case du tas, que le nuanceur utilisera.
			 * @param tex   Texture.
			 */
			virtual void WriteBindlessTexture(NkBindlessHeapHandle heap, uint32 index, NkTextureHandle tex) {
				(void)heap;
				(void)index;
				(void)tex;
			}

			// Écrire un buffer dans le heap bindless
			/**
			 * @fn WriteBindlessBuffer
			 * @brief Place un tampon dans le tas sans liaison (sans effet par défaut).
			 * @param heap  Tas.
			 * @param index Case du tas.
			 * @param buf   Tampon.
			 */
			virtual void WriteBindlessBuffer(NkBindlessHeapHandle heap, uint32 index, NkBufferHandle buf) {
				(void)heap;
				(void)index;
				(void)buf;
			}

			// Lier le heap bindless (une seule fois par frame, remplace tous les DescriptorSets)
			/**
			 * @fn BindBindlessHeap
			 * @brief Lie le tas sans liaison pour un tampon de commandes ; une fois par image, à la place des jeux
			 *        de descripteurs (sans effet par défaut).
			 * @param cmd  Tampon de commandes.
			 * @param heap Tas.
			 */
			virtual void BindBindlessHeap(NkICommandBuffer *cmd, NkBindlessHeapHandle heap) {
				(void)cmd;
				(void)heap;
			}

			// ── AJOUTS EN FIN DE CLASSE (2026-09-05) : une virtuelle inseree au milieu decale toutes les
			// entrees de vtable suivantes, et un objet compile contre l'ancien en-tete (construction concurrente
			// dans le meme Build/) appelle alors un pointeur nul -- mesure : SIGSEGV en #0 0x0.
			// Un chrono PAR INDEX (profil du SPH par passe) : rend le plus ancien resultat disponible de ce
			// chrono et le consomme ; faux s'il n'y en a pas (ne bloque jamais).
			/**
			 * @fn GetTimestampResult
			 * @brief Rend et consomme le plus ancien résultat disponible d'un chrono GPU, sans jamais bloquer.
			 * @param index Numéro du chrono.
			 * @param t0    Reçoit l'horodatage de début.
			 * @param t1    Reçoit l'horodatage de fin.
			 * @return Vrai si un résultat était disponible ; faux par défaut.
			 */
			virtual bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) {
				(void)index;
				(void)t0;
				(void)t1;
				return false;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKIDEVICE_H__
