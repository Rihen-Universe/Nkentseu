/**
 * @file NkComputeContext.h
 * @brief Couche de calcul (compute) au-dessus du RHI : cache de pipelines, liaisons différées, répartitions 1D, 2D
 *        et 3D, barrières, soumission sur la file de calcul.
 * @details Couche compute RHI de haut niveau : calculs massifs, IA, simulations.
 *
 *          NkComputeContext est la pièce manquante entre le RHI bas-niveau (Dispatch,
 *          BindComputePipeline) et les systèmes utilisateurs (NkMLContext, particules,
 *          physique, pathfinding, etc.).
 *
 *          Ce qu'il apporte :
 *            • Cache de pipelines compute (clé string → NkPipelineHandle)
 *              Évite de recompiler le même shader depuis NkML, les particules ET la physique.
 *            • Dispatch helpers dimensionnels (1D, 2D, 3D) avec calcul auto des groupes.
 *            • Descriptor helpers : BindBuffer / BindTexture → flush automatique avant Dispatch.
 *            • Push constants typés (template).
 *            • Barrières UAV et transitions de layout simplifiées.
 *            • Soumission asynchrone sur queue compute dédiée (Vulkan / DX12).
 *            • Statistiques par passe (nb dispatches, éléments traités, temps GPU).
 *
 *          Hiérarchie d'utilisation :
 *
 *            NkComputeContext       ← cette classe (couche intermédiaire)
 *                ↑ utilise
 *            NkIDevice + NkICommandBuffer   ← RHI bas-niveau
 *                ↑ utilisé par
 *            NkMLContext            ← intelligence artificielle / réseaux de neurones
 *            NkParticleCompute      ← VFX GPU-driven
 *            NkPhysicsGPU           ← simulation physique
 *            NkPathfindingGPU       ← navigation massive
 *
 *          Usage typique :
 *
 *            // Initialisation (une fois)
 *            NkComputeContext compute;
 *            compute.Init(device);
 *
 *            // Chaque frame :
 *            auto* cmd = device->CreateCommandBuffer(NK_COMPUTE);
 *            cmd->Begin();
 *            compute.BeginPass(cmd, {"Update Particles"});
 *              compute.SetPipeline(compute.GetOrCreatePipeline("ptcl_update", shaderHandle));
 *              compute.BindBuffer(0, particleBuffer);  // binding=0 → SSBO
 *              compute.BindBuffer(1, deadListBuffer);  // binding=1 → SSBO
 *              compute.PushConstants(NkParticleParams{dt, gravity, count});
 *              compute.Dispatch1D(count, 256);
 *              compute.UAVBarrier(particleBuffer);
 *            compute.EndPass();
 *            cmd->End();
 *            NkFenceHandle fence = compute.SubmitAsync(cmd);
 *            // ... rendu graphics ...
 *            compute.WaitForFence(fence); // si besoin de lire les résultats CPU
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKCOMPUTECONTEXT_H__
#define __NKENTSEU_NKRHI_NKCOMPUTECONTEXT_H__

#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	// =========================================================================
	// NkComputePassStats : statistiques collectées pour une passe compute
	// =========================================================================
	/**
	 * @struct NkComputePassStats
	 * @brief Statistiques d'une passe de calcul : nombre de répartitions et somme des groupes sur X, Y et Z.
	 * @note gpuMilliseconds n'est jamais rempli aujourd'hui : aucun code n'y écrit.
	 */
	struct NkComputePassStats {
			uint32 dispatchCount = 0; ///< nombre de Dispatch() émis dans la passe
			uint64 totalGroupsX = 0;  ///< somme des groupsX sur tous les dispatches
			uint64 totalGroupsY = 0; ///< somme des groupes en Y sur toutes les répartitions
			uint64 totalGroupsZ = 0; ///< somme des groupes en Z sur toutes les répartitions
			float64 gpuMilliseconds = 0.0; ///< temps GPU mesuré (si enableTimestamp=true)
	};

	// =========================================================================
	// NkComputePipelineCacheEntry : entrée interne du cache de pipelines
	// =========================================================================
	/**
	 * @struct NkComputePipelineCacheEntry
	 * @brief Entrée du cache de pipelines de NkComputeContext : le nuanceur et le pipeline créé à partir de lui.
	 */
	struct NkComputePipelineCacheEntry {
			NkShaderHandle shader; ///< nuanceur de calcul compilé
			NkPipelineHandle pipeline; ///< pipeline de calcul bâti sur ce nuanceur
	};

	// =========================================================================
	// NkBoundResource : binding en attente (flush avant le prochain Dispatch)
	// =========================================================================
	/**
	 * @struct NkBoundResource
	 * @brief Liaison en attente (tampon, texture ou échantillonneur), appliquée juste avant la prochaine répartition.
	 */
	struct NkBoundResource {
			uint32 binding = 0; ///< numéro de la liaison
			NkDescriptorType type = NkDescriptorType::NK_DescriptorType_Storage_Buffer; ///< sorte de descripteur
			NkBufferHandle buffer; ///< tampon lié, si la liaison est un tampon
			NkTextureHandle texture; ///< texture liée, si la liaison est une texture
			NkSamplerHandle sampler; ///< échantillonneur lié, si la liaison en demande un
			uint64 bufOffset = 0; ///< décalage dans le tampon, en octets
			uint64 bufRange = 0; ///< 0 = taille entière du buffer
	};

	// =========================================================================
	// NkComputeContext
	// =========================================================================
	/**
	 * @class NkComputeContext
	 * @brief Contexte de calcul : ouvre des passes sur un tampon de commandes, garde un cache de pipelines par clé,
	 *        accumule les liaisons et les applique avant chaque répartition, soumet sur la file de calcul.
	 * @ingroup RHIModule
	 * @note Non copiable. Une passe à la fois (BeginPass refuse l'imbrication par assertion).
	 */
	class NkComputeContext {
		public:
			/** @brief Contexte vide ; Init le relie à un périphérique. */
			NkComputeContext() = default;

			/** @brief Appelle Shutdown si le contexte est prêt. */
			~NkComputeContext() {
				if (mReady)
					Shutdown();
			}

			/// @brief Non copiable : ressource unique (pipeline cache, descriptor sets).
			NkComputeContext(const NkComputeContext &) = delete;
			/// @brief Affectation par copie interdite.
			NkComputeContext &operator=(const NkComputeContext &) = delete;

			// ── Cycle de vie ──────────────────────────────────────────────────
			/**
			 * @fn Init
			 * @brief Relie le contexte à un périphérique.
			 * @param device Périphérique, non possédé ; il doit vivre plus longtemps que le contexte.
			 * @return Faux si device est nul ou si ses capacités n'annoncent pas le calcul (caps.computeShaders).
			 */
			bool Init(NkIDevice *device);
			/**
			 * @fn Shutdown
			 * @brief Détruit les pipelines et les nuanceurs du cache, le jeu de descripteurs de travail, puis délie.
			 */
			void Shutdown();

			/**
			 * @fn IsReady
			 * @brief Dit si Init a réussi.
			 * @return Vrai si le contexte est prêt.
			 */
			bool IsReady() const {
				return mReady;
			}

			// ═════════════════════════════════════════════════════════════════
			// PASSE COMPUTE : délimite une région de travail
			// ═════════════════════════════════════════════════════════════════

			/**
			 * @fn BeginPass
			 * @brief Ouvre une passe de calcul sur un tampon de commandes (cmd->BeginComputePass).
			 * @param cmd  Tampon de commandes, déjà ouvert par cmd->Begin().
			 * @param desc Description de la passe (nom, horodatage).
			 * @note Aucun horodatage de début n'est écrit, même avec desc.enableTimestamp.
			 */
			void BeginPass(NkICommandBuffer *cmd, const NkComputePassDesc &desc = {});

			/**
			 * @fn EndPass
			 * @brief Ferme la passe : applique les liaisons restantes, ferme la passe du tampon, garde les statistiques
			 *        et oublie le pipeline lié.
			 * @note Avec desc.enableTimestamp, l'horodatage de fin est écrit à l'indice UINT32_MAX : aucun indice de
			 *       requête n'est jamais réservé (défaut connu).
			 */
			void EndPass();

			/**
			 * @fn InPass
			 * @brief Dit si une passe est ouverte.
			 * @return Vrai entre BeginPass et EndPass.
			 */
			bool InPass() const {
				return mInPass;
			}

			/**
			 * @fn GetCurrentCmd
			 * @brief Tampon de commandes de la passe ouverte.
			 * @return Le tampon, ou nullptr hors d'une passe.
			 */
			NkICommandBuffer *GetCurrentCmd() const {
				return mCmd;
			}

			// ═════════════════════════════════════════════════════════════════
			// CACHE DE PIPELINES
			// ═════════════════════════════════════════════════════════════════

			/**
			 * @fn GetOrCreatePipeline
			 * @brief Rend le pipeline de calcul rangé sous une clé, ou le crée la première fois à partir du nuanceur.
			 * @param key       Clé unique (par exemple "nkml_matmul").
			 * @param shader    Nuanceur de calcul déjà créé ; ignoré si la clé est déjà en cache.
			 * @param debugName Nom de débogage (nul : la clé).
			 * @return Le pipeline, ou un handle nul si la création échoue.
			 * @note Le cache PREND le nuanceur : EvictPipeline, ClearPipelineCache et Shutdown le détruisent.
			 */
			NkPipelineHandle GetOrCreatePipeline(const char *key, NkShaderHandle shader,
												 const char *debugName = nullptr);

			/**
			 * @fn GetOrCompileGLSL
			 * @brief Comme GetOrCreatePipeline, mais crée d'abord le nuanceur à partir d'une source GLSL de calcul.
			 * @param key       Clé unique.
			 * @param glslSrc   Source GLSL du nuanceur de calcul.
			 * @param debugName Nom de débogage (nul : la clé).
			 * @return Le pipeline, ou un handle nul si la compilation ou la création échoue.
			 */
			NkPipelineHandle GetOrCompileGLSL(const char *key, const char *glslSrc, const char *debugName = nullptr);

			/**
			 * @fn EvictPipeline
			 * @brief Retire une clé du cache et détruit son pipeline et son nuanceur ; sans effet si la clé manque.
			 * @param key Clé.
			 */
			void EvictPipeline(const char *key);

			/**
			 * @fn ClearPipelineCache
			 * @brief Vide le cache : détruit chaque pipeline et chaque nuanceur.
			 */
			void ClearPipelineCache();

			/**
			 * @fn SetPipeline
			 * @brief Lie un pipeline de calcul ; sans effet hors d'une passe ou s'il est déjà lié.
			 * @param pipeline Pipeline.
			 */
			void SetPipeline(NkPipelineHandle pipeline);

			// ═════════════════════════════════════════════════════════════════
			// DESCRIPTORS : BINDING DE RESSOURCES
			// ═════════════════════════════════════════════════════════════════
			// Ces méthodes accumulent les bindings et les appliquent juste avant
			// le prochain Dispatch (lazy flush). Elles couvrent les cas usuels.
			// Pour les descriptor sets complexes, utilisez BindDescriptorSet().

			/**
			 * @fn BindBuffer
			 * @brief Ajoute une liaison de tampon de stockage (lecture et écriture), appliquée avant la répartition.
			 * @param binding Numéro de liaison du nuanceur.
			 * @param buf     Tampon.
			 * @param offset  Décalage en octets.
			 * @param range   Longueur en octets (0 : tout le tampon).
			 */
			void BindBuffer(uint32 binding, NkBufferHandle buf, uint64 offset = 0, uint64 range = 0);

			/**
			 * @fn BindUniformBuffer
			 * @brief Ajoute une liaison de tampon uniforme (lecture seule), appliquée avant la répartition.
			 * @param binding Numéro de liaison du nuanceur.
			 * @param buf     Tampon.
			 * @param offset  Décalage en octets.
			 * @param range   Longueur en octets (0 : tout le tampon).
			 */
			void BindUniformBuffer(uint32 binding, NkBufferHandle buf, uint64 offset = 0, uint64 range = 0);

			/**
			 * @fn BindStorageTexture
			 * @brief Ajoute une liaison de texture de stockage (image lue et écrite), appliquée avant la répartition.
			 * @param binding Numéro de liaison du nuanceur.
			 * @param tex     Texture.
			 */
			void BindStorageTexture(uint32 binding, NkTextureHandle tex);

			/**
			 * @fn BindSampledTexture
			 * @brief Ajoute une liaison de texture échantillonnée (lecture seule), appliquée avant la répartition.
			 * @param binding Numéro de liaison du nuanceur.
			 * @param tex     Texture.
			 * @param sampler Échantillonneur.
			 */
			void BindSampledTexture(uint32 binding, NkTextureHandle tex, NkSamplerHandle sampler);

			/**
			 * @fn BindDescriptorSet
			 * @brief Lie tout de suite un jeu de descripteurs déjà construit et abandonne les liaisons en attente.
			 * @param set                Jeu de descripteurs.
			 * @param setIndex           Indice du jeu dans le pipeline.
			 * @param dynamicOffsets     Décalages dynamiques (peut être nul).
			 * @param dynamicOffsetCount Nombre de décalages dynamiques.
			 */
			void BindDescriptorSet(NkDescSetHandle set, uint32 setIndex = 0, uint32 *dynamicOffsets = nullptr,
								   uint32 dynamicOffsetCount = 0);

			/**
			 * @fn ClearBindings
			 * @brief Abandonne les liaisons en attente sans les appliquer.
			 */
			void ClearBindings();

			// ═════════════════════════════════════════════════════════════════
			// PUSH CONSTANTS
			// ═════════════════════════════════════════════════════════════════

			/**
			 * @fn PushConstants
			 * @brief Envoie une structure en constantes poussées au nuanceur de calcul ; la taille vient du type.
			 * @tparam T Type de la structure.
			 * @param data   Structure.
			 * @param offset Décalage en octets.
			 */
			template <typename T> void PushConstants(const T &data, uint32 offset = 0) {
				PushConstantsRaw(&data, static_cast<uint32>(sizeof(T)), offset);
			}

			/**
			 * @fn PushConstantsRaw
			 * @brief Envoie des octets en constantes poussées au nuanceur de calcul ; sans effet hors d'une passe.
			 * @param data   Octets.
			 * @param size   Taille en octets.
			 * @param offset Décalage en octets.
			 */
			void PushConstantsRaw(const void *data, uint32 size, uint32 offset = 0);

			// ═════════════════════════════════════════════════════════════════
			// DISPATCH
			// ═════════════════════════════════════════════════════════════════
			// Tous les Dispatch* flushent automatiquement les bindings en attente.

			/**
			 * @fn Dispatch
			 * @brief Applique les liaisons en attente puis répartit un nombre donné de groupes ; sans effet hors d'une
			 *        passe.
			 * @param groupsX Groupes sur X.
			 * @param groupsY Groupes sur Y.
			 * @param groupsZ Groupes sur Z.
			 */
			void Dispatch(uint32 groupsX, uint32 groupsY = 1, uint32 groupsZ = 1);

			/**
			 * @fn Dispatch1D
			 * @brief Couvre count éléments avec des groupes de groupSize fils (groupes = arrondi supérieur).
			 * @param count     Nombre d'éléments.
			 * @param groupSize Fils par groupe, égal au local_size_x du nuanceur.
			 */
			void Dispatch1D(uint32 count, uint32 groupSize = 256);

			/**
			 * @fn Dispatch2D
			 * @brief Couvre une image width x height par tuiles de tileX x tileY fils.
			 * @param width  Largeur en éléments.
			 * @param height Hauteur en éléments.
			 * @param tileX  Fils par groupe sur X.
			 * @param tileY  Fils par groupe sur Y.
			 */
			void Dispatch2D(uint32 width, uint32 height, uint32 tileX = 16, uint32 tileY = 16);

			/**
			 * @fn Dispatch3D
			 * @brief Couvre un volume width x height x depth par tuiles de tileX x tileY x tileZ fils.
			 * @param width  Largeur en éléments.
			 * @param height Hauteur en éléments.
			 * @param depth  Profondeur en éléments.
			 * @param tileX  Fils par groupe sur X.
			 * @param tileY  Fils par groupe sur Y.
			 * @param tileZ  Fils par groupe sur Z.
			 */
			void Dispatch3D(uint32 width, uint32 height, uint32 depth, uint32 tileX = 8, uint32 tileY = 8,
							uint32 tileZ = 8);

			/**
			 * @fn DispatchIndirect
			 * @brief Applique les liaisons puis répartit des groupes dont le nombre est lu dans un tampon du GPU.
			 * @param argsBuffer Tampon des trois nombres de groupes.
			 * @param offset     Décalage en octets dans ce tampon.
			 * @note Seul dispatchCount des statistiques avance : les groupes ne sont pas connus du CPU.
			 */
			void DispatchIndirect(NkBufferHandle argsBuffer, uint64 offset = 0);

			// ═════════════════════════════════════════════════════════════════
			// BARRIÈRES & SYNCHRONISATION
			// ═════════════════════════════════════════════════════════════════
			// À appeler entre deux dispatches qui lisent/écrivent les mêmes ressources.
			// Oubli d'une barrière → données corrompues ou race condition GPU.

			/**
			 * @fn UAVBarrier
			 * @brief Barrière d'accès non ordonné sur un tampon : entre une écriture et une lecture du même tampon.
			 * @param buf Tampon.
			 */
			void UAVBarrier(NkBufferHandle buf);

			/**
			 * @fn UAVBarrier
			 * @brief Barrière d'accès non ordonné sur une texture, de calcul à calcul.
			 * @param tex Texture.
			 */
			void UAVBarrier(NkTextureHandle tex);

			/**
			 * @fn TransitionForCompute
			 * @brief Fait passer une texture en accès non ordonné avant qu'un nuanceur de calcul l'écrive.
			 * @param tex    Texture.
			 * @param before État d'où elle vient.
			 */
			void TransitionForCompute(NkTextureHandle tex,
									  NkResourceState before = NkResourceState::NK_ResourceState_Shader_Read);

			/**
			 * @fn TransitionForGraphics
			 * @brief Fait passer une texture écrite par le calcul vers un état lisible par le rendu.
			 * @param tex   Texture.
			 * @param after État visé.
			 */
			void TransitionForGraphics(NkTextureHandle tex,
									   NkResourceState after = NkResourceState::NK_ResourceState_Shader_Read);

			/**
			 * @fn FullBarrier
			 * @brief Barrière sans ressource nommée (Barrier vide), que les dorsaux traduisent en barrière mémoire
			 *        globale ; coûteuse.
			 */
			void FullBarrier();

			// ═════════════════════════════════════════════════════════════════
			// SOUMISSION ASYNCHRONE
			// ═════════════════════════════════════════════════════════════════
			// Sur Vulkan et DX12, soumet sur la queue compute dédiée.
			// Sur OpenGL / DX11, soumet sur la queue principale (synchrone).
			//
			// Le compute et le rendu graphics s'exécutent alors en PARALLÈLE sur
			// le GPU (sur les architectures qui ont une queue compute séparée).
			// Exemple : NkML tourne pendant que la scène 3D est rendue.

			/**
			 * @fn SubmitAsync
			 * @brief Soumet un tampon de commandes de calcul : sur la file de calcul dédiée si le périphérique en a
			 *        une, sinon par Submit sur la file principale.
			 * @param cmd             Tampon fermé.
			 * @param waitSemaphore   Sémaphore à attendre avant le calcul (nul : aucun) ; ignoré sans file dédiée.
			 * @param signalSemaphore Sémaphore signalé à la fin du calcul (nul : aucun) ; ignoré sans file dédiée.
			 * @return Une barrière neuve, à passer à WaitForFence qui la détruit ; nulle si cmd est nul.
			 */
			NkFenceHandle SubmitAsync(NkICommandBuffer *cmd, NkSemaphoreHandle waitSemaphore = {},
									  NkSemaphoreHandle signalSemaphore = {});

			/**
			 * @fn WaitForFence
			 * @brief Attend côté CPU qu'une barrière soit signalée, puis la DÉTRUIT.
			 * @param fence        Barrière rendue par SubmitAsync.
			 * @param timeoutNanos Délai en nanosecondes (UINT64_MAX : sans limite).
			 */
			void WaitForFence(NkFenceHandle fence, uint64 timeoutNanos = UINT64_MAX);

			/**
			 * @fn SyncComputeToGraphics
			 * @brief Point d'extension, sans effet aujourd'hui : la dépendance entre files se règle au Submit par
			 *        les sémaphores.
			 * @param computeSignal Sémaphore signalé par le calcul.
			 * @param graphicsCmd   Tampon de rendu qui lira les résultats.
			 */
			void SyncComputeToGraphics(NkSemaphoreHandle computeSignal, NkICommandBuffer *graphicsCmd);

			// ═════════════════════════════════════════════════════════════════
			// CAPACITÉS & LIMITES
			// ═════════════════════════════════════════════════════════════════

			/**
			 * @fn SupportsAsyncCompute
			 * @brief Dit si le périphérique a une file de calcul dédiée.
			 * @return Vrai si caps.computeShaders et HasDedicatedComputeQueue() ; faux sans périphérique.
			 */
			bool SupportsAsyncCompute() const;
			/**
			 * @fn SupportsIndirectDispatch
			 * @brief Dit si DispatchIndirect est disponible.
			 * @return caps.indirectDispatch ; faux sans périphérique.
			 */
			bool SupportsIndirectDispatch() const;
			/**
			 * @fn MaxGroupSizeX
			 * @brief Taille maximale d'un groupe sur X.
			 * @return caps.maxComputeGroupSizeX ; 0 sans périphérique.
			 */
			uint32 MaxGroupSizeX() const;
			/**
			 * @fn MaxGroupSizeY
			 * @brief Taille maximale d'un groupe sur Y.
			 * @return caps.maxComputeGroupSizeY ; 0 sans périphérique.
			 */
			uint32 MaxGroupSizeY() const;
			/**
			 * @fn MaxGroupSizeZ
			 * @brief Taille maximale d'un groupe sur Z.
			 * @return caps.maxComputeGroupSizeZ ; 0 sans périphérique.
			 */
			uint32 MaxGroupSizeZ() const;
			/**
			 * @fn MaxSharedMemoryBytes
			 * @brief Mémoire partagée maximale d'un groupe.
			 * @return caps.maxComputeSharedMemory en octets ; 0 sans périphérique.
			 */
			uint32 MaxSharedMemoryBytes() const;

			/**
			 * @fn OptimalGroupSize1D
			 * @brief Taille de groupe conseillée pour Dispatch1D.
			 * @return 256 si la carte l'accepte sur X (ou sans périphérique), sinon 128, sinon le maximum sur X.
			 */
			uint32 OptimalGroupSize1D() const;

			// ═════════════════════════════════════════════════════════════════
			// STATISTIQUES
			// ═════════════════════════════════════════════════════════════════

			/**
			 * @fn GetLastPassStats
			 * @brief Statistiques de la dernière passe fermée par EndPass.
			 * @return Une référence vers elles, valable tant que le contexte vit.
			 */
			const NkComputePassStats &GetLastPassStats() const {
				return mLastStats;
			}

			/**
			 * @fn ResetPassStats
			 * @brief Remet à zéro les statistiques de la dernière passe.
			 */
			void ResetPassStats() {
				mLastStats = {};
			}

		private:
			// Applique les bindings accumulés avant un Dispatch.
			// Crée/met à jour le descriptor set de travail si nécessaire.
			void FlushBindings();

			// Met à jour mCurrentStats avec le dispatch en cours.
			void TrackDispatch(uint32 gx, uint32 gy, uint32 gz);

			// ── État interne ──────────────────────────────────────────────────

			NkIDevice *mDevice = nullptr;
			NkICommandBuffer *mCmd = nullptr;
			bool mReady = false;
			bool mInPass = false;

			NkPipelineHandle mBoundPipeline; // pipeline courant
			bool mPipelineBound = false;

			// Cache de pipelines compute (partagé avec NkML, particules, physique...)
			NkUnorderedMap<NkString, NkComputePipelineCacheEntry> mPipelineCache;

			// Bindings accumulés (flush lazy avant Dispatch)
			NkVector<NkBoundResource> mPendingBindings;
			bool mBindingsDirty = false;

			// Descriptor set de travail (géré en interne, reconstruit si dirty)
			NkDescSetHandle mWorkingSet;
			NkDescSetHandle mWorkingLayout;
			bool mWorkingSetValid = false;

			// Statistiques de la passe courante
			NkComputePassStats mCurrentStats;
			NkComputePassStats mLastStats;

			// Timestamp GPU (index dans le query pool)
			uint32 mTimestampBeginIdx = UINT32_MAX;
			uint32 mTimestampEndIdx = UINT32_MAX;
			bool mTimestampEnabled = false;
	};

	// =========================================================================
	// Helpers statiques : calcul des dimensions de dispatch
	// =========================================================================
	/**
	 * @fn NkComputeGroups
	 * @brief Nombre de groupes pour couvrir count éléments : arrondi supérieur de count / groupSize.
	 * @param count     Nombre d'éléments.
	 * @param groupSize Éléments par groupe (non nul).
	 * @return (count + groupSize - 1) / groupSize.
	 * @note Le calcul déborde si count + groupSize - 1 dépasse 2^32 - 1 (l'ancien commentaire disait le contraire).
	 */
	inline uint32 NkComputeGroups(uint32 count, uint32 groupSize) {
		return (count + groupSize - 1) / groupSize;
	}

	/**
	 * @fn NkComputeAlignUp
	 * @brief Arrondit une valeur au multiple supérieur d'un alignement.
	 * @param value     Valeur.
	 * @param alignment Alignement, une puissance de deux.
	 * @return Le plus petit multiple de alignment supérieur ou égal à value.
	 */
	inline uint32 NkComputeAlignUp(uint32 value, uint32 alignment) {
		return (value + alignment - 1) & ~(alignment - 1);
	}

	// =========================================================================
	// NkComputeBuilder : API fluide pour construire un dispatch en une expression
	// =========================================================================
	// Usage :
	//   NkComputeBuilder(ctx)
	//     .Pipeline(pipeHandle)
	//     .Buffer(0, inputBuf)
	//     .Buffer(1, outputBuf)
	//     .Push(myParams)
	//     .Dispatch1D(count, 256);
	// =========================================================================
	/**
	 * @class NkComputeBuilder
	 * @brief Écriture enchaînée d'une répartition sur un NkComputeContext : chaque méthode appelle celle du contexte
	 *        et rend le constructeur.
	 * @ingroup RHIModule
	 */
	class NkComputeBuilder {
		public:
			/**
			 * @brief Constructeur relié à un contexte.
			 * @param ctx Contexte, non possédé ; il doit vivre plus longtemps que le constructeur.
			 */
			explicit NkComputeBuilder(NkComputeContext &ctx) : mCtx(ctx) {
			}

			/**
			 * @fn Pipeline
			 * @brief Lie un pipeline (NkComputeContext::SetPipeline).
			 * @param pipe Pipeline.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Pipeline(NkPipelineHandle pipe) {
				mCtx.SetPipeline(pipe);
				return *this;
			}

			/**
			 * @fn Buffer
			 * @brief Lie un tampon de stockage (NkComputeContext::BindBuffer).
			 * @param binding Numéro de liaison.
			 * @param buf     Tampon.
			 * @param offset  Décalage en octets.
			 * @param range   Longueur en octets (0 : tout).
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Buffer(uint32 binding, NkBufferHandle buf, uint64 offset = 0, uint64 range = 0) {
				mCtx.BindBuffer(binding, buf, offset, range);
				return *this;
			}

			/**
			 * @fn Uniform
			 * @brief Lie un tampon uniforme (NkComputeContext::BindUniformBuffer).
			 * @param binding Numéro de liaison.
			 * @param buf     Tampon.
			 * @param offset  Décalage en octets.
			 * @param range   Longueur en octets (0 : tout).
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Uniform(uint32 binding, NkBufferHandle buf, uint64 offset = 0, uint64 range = 0) {
				mCtx.BindUniformBuffer(binding, buf, offset, range);
				return *this;
			}

			/**
			 * @fn StorageTex
			 * @brief Lie une texture de stockage (NkComputeContext::BindStorageTexture).
			 * @param binding Numéro de liaison.
			 * @param tex     Texture.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &StorageTex(uint32 binding, NkTextureHandle tex) {
				mCtx.BindStorageTexture(binding, tex);
				return *this;
			}

			/**
			 * @fn SampledTex
			 * @brief Lie une texture échantillonnée (NkComputeContext::BindSampledTexture).
			 * @param binding Numéro de liaison.
			 * @param tex     Texture.
			 * @param sampler Échantillonneur.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &SampledTex(uint32 binding, NkTextureHandle tex, NkSamplerHandle sampler) {
				mCtx.BindSampledTexture(binding, tex, sampler);
				return *this;
			}

			/**
			 * @fn Push
			 * @brief Envoie des constantes poussées (NkComputeContext::PushConstants).
			 * @tparam T Type de la structure.
			 * @param data   Structure.
			 * @param offset Décalage en octets.
			 * @return Le constructeur.
			 */
			template <typename T> NkComputeBuilder &Push(const T &data, uint32 offset = 0) {
				mCtx.PushConstants(data, offset);
				return *this;
			}

			// Terminateurs : émettent le Dispatch et retournent le builder pour
			// éventuellement chaîner un second dispatch (avec UAVBarrier entre).
			/**
			 * @fn Dispatch
			 * @brief Répartit des groupes (NkComputeContext::Dispatch).
			 * @param gx Groupes sur X.
			 * @param gy Groupes sur Y.
			 * @param gz Groupes sur Z.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Dispatch(uint32 gx, uint32 gy = 1, uint32 gz = 1) {
				mCtx.Dispatch(gx, gy, gz);
				return *this;
			}

			/**
			 * @fn Dispatch1D
			 * @brief Répartit sur count éléments (NkComputeContext::Dispatch1D).
			 * @param count     Nombre d'éléments.
			 * @param groupSize Fils par groupe.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Dispatch1D(uint32 count, uint32 groupSize = 256) {
				mCtx.Dispatch1D(count, groupSize);
				return *this;
			}

			/**
			 * @fn Dispatch2D
			 * @brief Répartit sur une image (NkComputeContext::Dispatch2D).
			 * @param w  Largeur.
			 * @param h  Hauteur.
			 * @param tx Fils par groupe sur X.
			 * @param ty Fils par groupe sur Y.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Dispatch2D(uint32 w, uint32 h, uint32 tx = 16, uint32 ty = 16) {
				mCtx.Dispatch2D(w, h, tx, ty);
				return *this;
			}

			/**
			 * @fn Dispatch3D
			 * @brief Répartit sur un volume (NkComputeContext::Dispatch3D).
			 * @param w  Largeur.
			 * @param h  Hauteur.
			 * @param d  Profondeur.
			 * @param tx Fils par groupe sur X.
			 * @param ty Fils par groupe sur Y.
			 * @param tz Fils par groupe sur Z.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &Dispatch3D(uint32 w, uint32 h, uint32 d, uint32 tx = 8, uint32 ty = 8, uint32 tz = 8) {
				mCtx.Dispatch3D(w, h, d, tx, ty, tz);
				return *this;
			}

			/**
			 * @fn UAVBarrier
			 * @brief Barrière sur un tampon (NkComputeContext::UAVBarrier).
			 * @param buf Tampon.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &UAVBarrier(NkBufferHandle buf) {
				mCtx.UAVBarrier(buf);
				return *this;
			}

			/**
			 * @fn UAVBarrier
			 * @brief Barrière sur une texture (NkComputeContext::UAVBarrier).
			 * @param tex Texture.
			 * @return Le constructeur.
			 */
			NkComputeBuilder &UAVBarrier(NkTextureHandle tex) {
				mCtx.UAVBarrier(tex);
				return *this;
			}

		private:
			NkComputeContext &mCtx;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKCOMPUTECONTEXT_H__
