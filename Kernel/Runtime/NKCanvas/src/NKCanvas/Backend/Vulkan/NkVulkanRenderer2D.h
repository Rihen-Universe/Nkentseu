/**
 * @file NkVulkanRenderer2D.h
 * @brief Le moteur de rendu 2D du backend Vulkan, construit sur NkBatchRenderer2D.
 * @details Vulkan 2D renderer backend
 *          Uses push constants for the projection matrix (no UBO needed for 2D).
 *          One descriptor set layout: binding 0 = combined image sampler.
 *          One pipeline per blend mode (4 pipelines max).
 *          Dynamic VBO/IBO via host-visible buffer (re-mapped each frame).
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKVULKANRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_NKVULKANRENDERER2D_H__
#include "NKCanvas/Renderer/Batch/NkBatchRenderer2D.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h" // NkTextureFilter / NkTextureWrap enums
#include "NkVulkanContextData.h"
#include "NKLogger/NkLog.h"

#if NKENTSEU_HAS_VULKAN_HEADERS
#include <vulkan/vulkan.h>
#endif

namespace nkentseu {
	namespace renderer {

#if NKENTSEU_HAS_VULKAN_HEADERS

		/**
		 * @class NkVulkanRenderer2D
		 * @brief Le moteur 2D Vulkan, construit sur NkBatchRenderer2D : la projection passe en constantes poussées,
		 *        chaque texture a son jeu de descripteurs (image et échantillonneur combinés, gardés en cache), les
		 *        tampons de sommets et d'indices sont visibles de l'hôte et réécrits à chaque trame. À Initialize, il
		 *        installe ses tables NkTextureBackend et NkRenderTextureBackend, et la table « non prise en charge » de
		 *        NkShaderBackend (pas de nuanceur utilisateur en Vulkan). Sans les en-têtes Vulkan, la classe n'est pas
		 *        compilée.
		 * @ingroup CanvasModule
		 */
		class NkVulkanRenderer2D final : public NkBatchRenderer2D {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkVulkanRenderer2D() = default;

				/// @brief Détruit l'objet et libère ses ressources.
				~NkVulkanRenderer2D() override {
					if (IsValid())
						Shutdown();
				}

				/// @brief Initialise l'objet ; rend vrai en cas de succès.
				bool Initialize(NkIGraphicsContext *ctx) override;
				/// @brief Libère les ressources.
				void Shutdown() override;

				/// @brief Dit si l'objet est initialisé et utilisable.
				bool IsValid() const override {
					return mIsValid;
				}

				/// @brief Efface la cible avec une couleur.
				void Clear(const NkColor2D &col) override;

				// Texture ops (called by NkTexture integration)
				/**
				 * @fn GetDefaultSampler
				 * @brief L'échantillonneur partagé par toutes les textures (filtre linéaire, bords prolongés :
				 *        CLAMP_TO_EDGE) ; immuable dans la disposition des descripteurs.
				 * @return Le VkSampler partagé ; VK_NULL_HANDLE avant l'initialisation d'un moteur Vulkan.
				 */
				static VkSampler GetDefaultSampler() {
					return mSampler;
				}

				// GPU texture ops (called by NkTexture via NkTextureBackend
				// dispatch table : see NkTextureBackend.h).
				// Les callbacks sont statiques : ils s'appuient sur une registry
				// globale (gVkTexRegistry dans le .cpp) capturee a Initialize().
				/**
				 * @fn CreateVulkanTexture
				 * @brief Crée une texture Vulkan d'un seul niveau à partir de pixels RGBA (entrée Create de
				 *        NkTextureBackend).
				 * @param w Largeur, en pixels.
				 * @param h Hauteur, en pixels.
				 * @param rgba Les pixels, 4 octets par pixel, w x h.
				 * @return L'identifiant de la texture dans le registre (indice, jamais 0) ; 0 si le périphérique
				 *         manque, si une taille est nulle ou si la création échoue.
				 */
				static uint32 CreateVulkanTexture(uint32 w, uint32 h, const uint8 *rgba);
				/**
				 * @fn UpdateVulkanTexture
				 * @brief Remplace une région d'une texture existante (entrée Update de NkTextureBackend). Ne fait rien
				 *        si l'identifiant est inconnu, si les pixels manquent ou si la région déborde de l'image.
				 * @param id L'identifiant rendu par CreateVulkanTexture.
				 * @param x Le bord gauche de la région, en pixels.
				 * @param y Le bord haut de la région, en pixels.
				 * @param w La largeur de la région, en pixels.
				 * @param h La hauteur de la région, en pixels.
				 * @param rgba Les pixels de la région, RGBA, w x h.
				 */
				static void UpdateVulkanTexture(uint32 id, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba);
				/**
				 * @fn DeleteVulkanTexture
				 * @brief Libère l'image, sa mémoire et son jeu de descripteurs (entrée Destroy de NkTextureBackend),
				 *        sans attendre le GPU : la texture ne doit plus servir dans une trame en cours.
				 * @param id L'identifiant à libérer ; 0 ou un identifiant inconnu ne fait rien.
				 */
				static void DeleteVulkanTexture(uint32 id);
				/**
				 * @fn SetVulkanTextureFilter
				 * @brief Ne fait rien : l'échantillonneur est partagé et immuable, le filtre ne se règle pas par
				 *        texture en Vulkan.
				 * @param id L'identifiant de la texture (ignoré).
				 * @param f Le filtre demandé (ignoré).
				 */
				static void SetVulkanTextureFilter(uint32 id, NkTextureFilter f);
				/**
				 * @fn SetVulkanTextureWrap
				 * @brief Ne fait rien, pour la même raison que SetVulkanTextureFilter.
				 * @param id L'identifiant de la texture (ignoré).
				 * @param w Le mode de répétition demandé (ignoré).
				 */
				static void SetVulkanTextureWrap(uint32 id, NkTextureWrap w);

			protected:
				void BeginBackend() override;
				void EndBackend() override;
				void SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *verts,
								   uint32 vCount, const uint32 *idx, uint32 iCount) override;
				void UploadProjection(const float32 proj[16]) override;

			private:
				// Pipeline creation
				bool CreateDescriptorPool();
				bool CreateDescriptorSetLayout();
				bool CreatePipelineLayout();
				bool CreatePipelines();
				bool CreateBuffers();
				bool CreateWhiteTexture();
				bool CreateSampler();

				VkPipeline GetPipelineForBlend(NkBlendMode mode);

				void DestroyBuffers();

				// Helpers
				bool FindMemoryType(uint32 filter, VkMemoryPropertyFlags props, uint32 &out);
				bool CreateBufferInternal(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
										   VkBuffer &buf, VkDeviceMemory &mem);

				NkIGraphicsContext *mCtx = nullptr;
				NkVulkanContextData *mVkData = nullptr;
				bool mIsValid = false;

				// Descriptor resources
				VkDescriptorPool mDescPool = VK_NULL_HANDLE;
				VkDescriptorSetLayout mSetLayout = VK_NULL_HANDLE;
				VkPipelineLayout mPipeLayout = VK_NULL_HANDLE;

				// One pipeline per blend mode
				VkPipeline mPipeAlpha = VK_NULL_HANDLE;
				VkPipeline mPipeAdd = VK_NULL_HANDLE;
				VkPipeline mPipeMul = VK_NULL_HANDLE;
				VkPipeline mPipeNone = VK_NULL_HANDLE;
				// 2026-09-04 : Screen, Darken (MIN), Lighten (MAX), Plus Lighter -- exacts
				VkPipeline mPipeScreen = VK_NULL_HANDLE;
				VkPipeline mPipeDarken = VK_NULL_HANDLE;
				VkPipeline mPipeLighten = VK_NULL_HANDLE;
				VkPipeline mPipePlus = VK_NULL_HANDLE;

				// Vertex / index buffers (host-visible, persistent map), utilisés en
				// RING par frame : chaque SubmitBatches écrit à un offset qui AVANCE
				// (mVBHead/mIBHead, reset en BeginBackend). Indispensable : le command
				// buffer Vulkan est ENREGISTRÉ puis exécuté au submit/present, donc
				// plusieurs SubmitBatches écrivant tous à l'offset 0 s'écraseraient
				// mutuellement (tous les draws liraient la dernière copie → fantômes).
				VkBuffer mVB = VK_NULL_HANDLE;
				VkDeviceMemory mVBMem = VK_NULL_HANDLE;
				VkBuffer mIB = VK_NULL_HANDLE;
				VkDeviceMemory mIBMem = VK_NULL_HANDLE;
				void *mVBMap = nullptr;
				void *mIBMap = nullptr;
				VkDeviceSize mVBSize = 0; // capacité ring VB (octets)
				VkDeviceSize mIBSize = 0; // capacité ring IB (octets)
				VkDeviceSize mVBHead = 0; // tête d'écriture VB (octets) : reset/frame
				VkDeviceSize mIBHead = 0; // tête d'écriture IB (octets) : reset/frame

				// White 1x1 texture
				VkImage mWhiteImage = VK_NULL_HANDLE;
				VkDeviceMemory mWhiteMem = VK_NULL_HANDLE;
				VkImageView mWhiteView = VK_NULL_HANDLE;
				VkDescriptorSet mWhiteSet = VK_NULL_HANDLE;

				static VkSampler mSampler; // shared sampler for all textures

				// Per-texture descriptor set cache. Cle = (pointeur, gpuId) : si le
				// gpuId change (ex. render-texture recreee au resize → nouvelle vue), le
				// cache rate et recree un set frais (evite d'echantillonner une vue morte).
				struct TexDescEntry {
						const NkTexture *texture = nullptr;
						uint32 gpuId = 0;
						VkDescriptorSet set = VK_NULL_HANDLE;
				};

				NkVector<TexDescEntry> mTexDescCache;

				VkDescriptorSet GetOrCreateDescSet(const NkTexture *tex);

				// ── Dispatch NkRenderTexture (offscreen : image color + framebuffer sur
				// le render pass swapchain + barrier vers SHADER_READ pour sampler) ──────
				static uint32 CreateVulkanRenderTexture(uint32 w, uint32 h);
				static void DestroyVulkanRenderTexture(uint32 handle);
				static void BindVulkanRenderTexture(uint32 handle);
				static void UnbindVulkanRenderTexture();
				static uint32 GetVulkanRenderTextureColorId(uint32 handle);

				// Push constants layout (projection = 64 bytes at offset 0)
				float32 mProjection[16] = {};
		};

#else

		// Stub when Vulkan headers are not available
		/**
		 * @brief Le remplaçant de NkVulkanRenderer2D quand les en-têtes Vulkan manquent à la construction :
		 *        Initialize journalise une erreur et rend false, IsValid rend false, le reste ne fait rien.
		 * @ingroup CanvasModule
		 */
		class NkVulkanRenderer2D final : public NkBatchRenderer2D {
			public:
				/// @brief Initialise l'objet ; rend vrai en cas de succès.
				bool Initialize(NkIGraphicsContext *) override {
					logger.Errorf("[NkVkRenderer2D] Vulkan headers not available at build time");
					return false;
				}

				/// @brief Libère les ressources.
				void Shutdown() override {
				}

				/// @brief Dit si l'objet est initialisé et utilisable.
				bool IsValid() const override {
					return false;
				}

				/// @brief Efface la cible avec une couleur.
				void Clear(const NkColor2D &) override {
				}

			protected:
				void SubmitBatches(const NkBatchGroup *, uint32, const NkVertex2D *, uint32, const uint32 *,
								   uint32) override {
				}

				void UploadProjection(const float32 *) override {
				}
		};

#endif // NKENTSEU_HAS_VULKAN_HEADERS

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKVULKANRENDERER2D_H__
