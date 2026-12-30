/**
 * @file NkICommandBuffer.h
 * @brief Interface abstraite du tampon de commandes : passes, états, dessins, calculs, copies et barrières.
 * @details Interface abstraite du command buffer RHI.
 *
 *          Le command buffer est l'objet central du RHI :
 *            - Enregistre toutes les commandes GPU (draw, dispatch, copy, barriers)
 *            - Thread-safe à l'enregistrement : plusieurs threads peuvent enregistrer
 *              des command buffers différents en parallèle
 *            - Soumis au device via NkIDevice::Submit()
 *
 *          Cycle de vie :
 *            Begin() → [commandes] → End() → Submit() → [WaitFence si besoin]
 *            Reset() → Begin() → ...
 *
 *          Types :
 *            Graphics : draw calls, render passes, copy
 *            Compute : dispatch compute, copy, barriers
 *            Transfer : copy uniquement (DMA engine dédié sur certains GPU)
 * @ingroup RHIModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRHI_NKICOMMANDBUFFER_H__
#define __NKENTSEU_NKRHI_NKICOMMANDBUFFER_H__
#include "NKRHI/Core/NkTypes.h"
#include "NKRHI/Core/NkDescs.h"

namespace nkentseu {

	/**
	 * @enum NkCommandBufferType
	 * @brief Sorte de tampon de commandes : graphique (fait aussi calcul et copie), calcul et copie, ou copie seule.
	 */
	enum class NkCommandBufferType : uint32 {
		NK_CommandBufferType_Graphics, ///< peut aussi faire compute et copy
		NK_CommandBufferType_Compute,  ///< compute + copy uniquement (queue dédiée)
		NK_CommandBufferType_Transfer, ///< copy uniquement (DMA engine)
	};

	/**
	 * @class NkICommandBuffer
	 * @brief Tampon de commandes : enregistre les commandes GPU, soumises ensuite par NkIDevice::Submit.
	 * @ingroup RHIModule
	 * @note Cycle : Begin, commandes, End, Submit ; puis Reset avant un nouveau Begin. Plusieurs fils peuvent
	 *       enregistrer en parallèle des tampons DIFFÉRENTS.
	 */
	class NkICommandBuffer {
		public:
			/// @brief Destructeur virtuel : un tampon se détruit par son interface.
			virtual ~NkICommandBuffer() = default;

			// ── Cycle de vie ─────────────────────────────────────────────────────────
			/**
			 * @fn Begin
			 * @brief Ouvre l'enregistrement.
			 * @return Vrai si le tampon est prêt à recevoir des commandes.
			 */
			virtual bool Begin() = 0;
			/**
			 * @fn End
			 * @brief Ferme l'enregistrement ; le tampon peut alors être soumis.
			 */
			virtual void End() = 0;
			/**
			 * @fn Reset
			 * @brief Vide le tampon pour un nouvel enregistrement.
			 */
			virtual void Reset() = 0;
			/**
			 * @fn IsValid
			 * @brief Dit si le tampon est utilisable.
			 * @return Vrai si sa création a réussi.
			 */
			virtual bool IsValid() const = 0;
			/**
			 * @fn GetType
			 * @brief Donne la sorte du tampon.
			 * @return Graphique, calcul ou copie.
			 */
			virtual NkCommandBufferType GetType() const = 0;

			// =========================================================================
			// Render Pass
			// =========================================================================
			/**
			 * @fn BeginRenderPass
			 * @brief Ouvre une passe de rendu sur un framebuffer.
			 * @param rp   Passe de rendu.
			 * @param fb   Framebuffer cible.
			 * @param area Zone rendue, en pixels.
			 * @return Vrai si la passe est ouverte.
			 */
			virtual bool BeginRenderPass(NkRenderPassHandle rp, NkFramebufferHandle fb, const NkRect2D &area) = 0;
			/**
			 * @fn EndRenderPass
			 * @brief Ferme la passe de rendu ouverte.
			 */
			virtual void EndRenderPass() = 0;

			// ── Sous-passes (Vulkan subpasses / Metal render encoder chains) ──
			/**
			 * @fn NextSubpass
			 * @brief Passe à la sous-passe suivante (Vulkan, Metal) ; sans effet par défaut, sous DirectX et OpenGL.
			 */
			virtual void NextSubpass() {
			} // optionnel : no-op sur DX/GL

			// =========================================================================
			// Compute Pass
			// Délimite une région de travail compute dans le command buffer.
			// Sur les backends qui le supportent (Vulkan, Metal, DX12), insère des
			// debug markers et des timestamps GPU autour des dispatches.
			// Sur OpenGL / DX11, les implémentations par défaut (no-op) sont suffisantes.
			//
			// Usage :
			//   cmd->BeginComputePass({"Particles"});
			//     cmd->BindComputePipeline(pipe);
			//     cmd->BindDescriptorSet(set, 0);
			//     cmd->Dispatch(groups, 1, 1);
			//     cmd->UAVBarrier(outputBuf);
			//   cmd->EndComputePass();
			// =========================================================================
			/**
			 * @fn BeginComputePass
			 * @brief Ouvre une passe de calcul : par défaut, un groupe de débogage nommé et, si demandé, un horodatage.
			 * @param desc Nom, horodatage, nombre de dispatchs prévu.
			 * @note Fermer par EndComputePass.
			 */
			virtual void BeginComputePass(const NkComputePassDesc &desc) {
				// Défaut : debug marker si disponible
				if (desc.debugName && desc.debugName[0])
					BeginDebugGroup(desc.debugName, 0.4f, 0.8f, 1.f);
				if (desc.enableTimestamp)
					WriteTimestamp(0); // les backends avancés surchargeront ceci
			}

			/**
			 * @fn EndComputePass
			 * @brief Ferme la passe de calcul (par défaut, ferme le groupe de débogage).
			 */
			virtual void EndComputePass() {
				EndDebugGroup();
			}

			// =========================================================================
			// Viewport & Scissor
			// =========================================================================
			/**
			 * @fn SetViewport
			 * @brief Fixe la fenêtre de projection.
			 * @param vp Fenêtre de projection.
			 */
			virtual void SetViewport(const NkViewport &vp) = 0;
			/**
			 * @fn SetViewports
			 * @brief Fixe plusieurs fenêtres de projection.
			 * @param vps Tableau des fenêtres.
			 * @param n   Nombre de fenêtres.
			 */
			virtual void SetViewports(const NkViewport *vps, uint32 n) = 0;
			/**
			 * @fn SetScissor
			 * @brief Fixe le rectangle de découpe.
			 * @param rect Rectangle en pixels.
			 */
			virtual void SetScissor(const NkRect2D &rect) = 0;
			/**
			 * @fn SetScissors
			 * @brief Fixe plusieurs rectangles de découpe.
			 * @param rects Tableau des rectangles.
			 * @param n     Nombre de rectangles.
			 */
			virtual void SetScissors(const NkRect2D *rects, uint32 n) = 0;

			// =========================================================================
			// Clear dynamique (analogues à glClearColor + glClearDepth + glClear)
			// À appeler avant BeginRenderPass pour surcharger la couleur/profondeur
			// de clear définie dans le NkRenderPassDesc.
			// La valeur reste active jusqu'au prochain appel (persistante par frame).
			//   SetClearColor(0.1f, 0.2f, 0.4f) → fond bleu nuit
			//   SetClearDepth(1.0f)             → buffer depth remis à 1.0 (loin)
			// =========================================================================
			/**
			 * @fn SetClearColor
			 * @brief Remplace la couleur d'effacement de la passe suivante ; à appeler avant BeginRenderPass.
			 * @param r Rouge.
			 * @param g Vert.
			 * @param b Bleu.
			 * @param a Alpha.
			 * @note La valeur reste active jusqu'au prochain appel. Sans effet par défaut.
			 */
			virtual void SetClearColor(float32 r, float32 g, float32 b, float32 a = 1.f) {
			}

			/**
			 * @fn SetClearColor
			 * @brief Remplace la couleur d'effacement (couleur en flottants).
			 * @param color Couleur.
			 */
			void SetClearColor(const math::NkColorF &color) {
				SetClearColor(color.r, color.g, color.b, color.a);
			}

			/**
			 * @fn SetClearColor
			 * @brief Remplace la couleur d'effacement (couleur en octets, convertie en flottants).
			 * @param color Couleur.
			 */
			void SetClearColor(const math::NkColor &color) {
				SetClearColor(color.ToColorF());
			}

			/**
			 * @fn SetClearDepth
			 * @brief Remplace les valeurs d'effacement de profondeur et de gabarit ; à appeler avant BeginRenderPass.
			 * @param depth   Profondeur (1 : le plus loin).
			 * @param stencil Gabarit.
			 */
			virtual void SetClearDepth(float32 depth = 1.f, uint32 stencil = 0) {
			}

			// =========================================================================
			// Pipeline & Descriptors
			// =========================================================================
			/**
			 * @fn BindGraphicsPipeline
			 * @brief Lie un pipeline graphique pour les dessins qui suivent.
			 * @param pipeline Pipeline.
			 */
			virtual void BindGraphicsPipeline(NkPipelineHandle pipeline) = 0;
			/**
			 * @fn BindComputePipeline
			 * @brief Lie un pipeline de calcul pour les dispatchs qui suivent.
			 * @param pipeline Pipeline.
			 */
			virtual void BindComputePipeline(NkPipelineHandle pipeline) = 0;

			// Descriptor sets : binding uniforms, textures, storage buffers
			// set     : numéro de set (0=par frame, 1=par pass, 2=par material, 3=par objet)
			// offsets : pour les descriptors dynamiques (UniformBufferDynamic)
			/**
			 * @fn BindDescriptorSet
			 * @brief Lie un jeu de descripteurs (uniformes, textures, tampons de stockage).
			 * @param set                Jeu de descripteurs.
			 * @param setIndex           Numéro du jeu (usage courant : 0 image, 1 passe, 2 matériau, 3 objet).
			 * @param dynamicOffsets     Décalages des descripteurs dynamiques, ou nullptr.
			 * @param dynamicOffsetCount Nombre de décalages.
			 */
			virtual void BindDescriptorSet(NkDescSetHandle set, uint32 setIndex, uint32 *dynamicOffsets = nullptr,
										   uint32 dynamicOffsetCount = 0) = 0;

			// Push constants : données petites passées directement dans le command buffer
			// Plus rapide que les uniform buffers pour les données qui changent par draw call
			/**
			 * @fn PushConstants
			 * @brief Pousse quelques octets de constantes directement dans le tampon de commandes.
			 * @param stages Étapes qui les lisent.
			 * @param offset Décalage en octets.
			 * @param size   Nombre d'octets.
			 * @param data   Octets à copier.
			 */
			virtual void PushConstants(NkShaderStage stages, uint32 offset, uint32 size, const void *data) = 0;

			// Update buffer enqueued : copie 'data' (de taille size) dans 'buf' a l'offset
			// 'dstOffset', mais l'ecriture est differee jusqu'a Execute() du command buffer.
			// Utile pour les UBOs per-draw : on capture la valeur courante par copie, et le
			// WriteBuffer s'execute dans l'ordre avec les BindDescriptorSet/Draw qui suivent
			// (sinon l'ecriture immediate ecrase pour tous les drawcalls de la frame).
			/**
			 * @fn UpdateBuffer
			 * @brief Programme l'écriture d'octets dans un tampon, dans l'ordre des commandes enregistrées.
			 * @param buf       Tampon destination.
			 * @param dstOffset Décalage dans le tampon.
			 * @param size      Nombre d'octets.
			 * @param data      Octets, copiés au moment de l'appel.
			 * @note Sert aux uniformes par dessin : une écriture immédiate écraserait la valeur pour tous les dessins
			 *       de l'image.
			 */
			virtual void UpdateBuffer(NkBufferHandle buf, uint64 dstOffset, uint64 size, const void *data) = 0;

			// =========================================================================
			// Vertex & Index Buffers
			// =========================================================================
			/**
			 * @fn BindVertexBuffer
			 * @brief Lie un tampon de sommets à un flux.
			 * @param binding Numéro du flux.
			 * @param buf     Tampon de sommets.
			 * @param offset  Décalage en octets.
			 */
			virtual void BindVertexBuffer(uint32 binding, NkBufferHandle buf, uint64 offset = 0) = 0;
			/**
			 * @fn BindVertexBuffers
			 * @brief Lie plusieurs tampons de sommets à des flux consécutifs.
			 * @param firstBinding Numéro du premier flux.
			 * @param bufs         Tableau des tampons.
			 * @param offsets      Tableau des décalages.
			 * @param count        Nombre de tampons.
			 */
			virtual void BindVertexBuffers(uint32 firstBinding, const NkBufferHandle *bufs, const uint64 *offsets,
										   uint32 count) = 0;
			/**
			 * @fn BindIndexBuffer
			 * @brief Lie le tampon d'indices.
			 * @param buf    Tampon d'indices.
			 * @param fmt    Largeur des indices (16 ou 32 bits).
			 * @param offset Décalage en octets.
			 */
			virtual void BindIndexBuffer(NkBufferHandle buf, NkIndexFormat fmt, uint64 offset = 0) = 0;

			// =========================================================================
			// Draw calls
			// =========================================================================
			// POINT DE PASSAGE UNIQUE DES STATISTIQUES. Chaque appel de dessin
			// du moteur, quel que soit le backend, passe par ces quatre
			// methodes : c'est donc ICI qu'on compte, et nulle part ailleurs.
			// Les compteurs de NkRendererStats etaient affiches depuis toujours
			// mais jamais alimentes -- les poser dans chaque backend les aurait
			// fait diverger, les poser a chaque site d'appel en aurait oublie.
			// Patron NVI : Draw() compte puis delegue a DrawImpl(), virtuelle,
			// que les backends implementent. Les triangles sont ESTIMES en
			// supposant des listes de triangles -- c'est ce que le moteur
			// soumet ; des lignes ou des points gonfleraient un peu le compte.
			/**
			 * @fn Draw
			 * @brief Dessine des sommets non indexés, et compte l'appel dans Stats().
			 * @param vertexCount   Nombre de sommets.
			 * @param instanceCount Nombre d'instances.
			 * @param firstVertex   Premier sommet.
			 * @param firstInstance Première instance.
			 * @note Les triangles comptés supposent des listes de triangles (sommets / 3).
			 */
			void Draw(uint32 vertexCount, uint32 instanceCount = 1, uint32 firstVertex = 0, uint32 firstInstance = 0) {
				++mCbStats.drawCalls;
				mCbStats.vertices += vertexCount * instanceCount;
				mCbStats.triangles += (vertexCount / 3u) * instanceCount;
				DrawImpl(vertexCount, instanceCount, firstVertex, firstInstance);
			}

			/**
			 * @fn DrawIndexed
			 * @brief Dessine des sommets indexés, et compte l'appel dans Stats().
			 * @param indexCount    Nombre d'indices.
			 * @param instanceCount Nombre d'instances.
			 * @param firstIndex    Premier indice lu.
			 * @param vertexOffset  Valeur ajoutée à chaque indice.
			 * @param firstInstance Première instance.
			 */
			void DrawIndexed(uint32 indexCount, uint32 instanceCount = 1, uint32 firstIndex = 0, int32 vertexOffset = 0,
							 uint32 firstInstance = 0) {
				++mCbStats.drawCalls;
				mCbStats.vertices += indexCount * instanceCount;
				mCbStats.triangles += (indexCount / 3u) * instanceCount;
				DrawIndexedImpl(indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
			}

			// Indirect : args dans un buffer GPU (occlusion culling, etc.).
			// Les arguments vivent sur le GPU : le CPU ne connait ni les
			// sommets ni les triangles, on ne compte que les appels.
			/**
			 * @fn DrawIndirect
			 * @brief Dessine avec des arguments lus par le GPU dans un tampon (NkDrawIndirectArgs).
			 * @param argsBuffer Tampon des arguments.
			 * @param offset     Décalage du premier jeu d'arguments.
			 * @param drawCount  Nombre de dessins.
			 * @param stride     Pas entre deux jeux d'arguments.
			 * @note Seuls les appels sont comptés : le CPU ne connaît pas les sommets.
			 */
			void DrawIndirect(NkBufferHandle argsBuffer, uint64 offset, uint32 drawCount,
							  uint32 stride = sizeof(NkDrawIndirectArgs)) {
				mCbStats.drawCalls += drawCount;
				DrawIndirectImpl(argsBuffer, offset, drawCount, stride);
			}

			/**
			 * @fn DrawIndexedIndirect
			 * @brief Dessine des sommets indexés avec des arguments lus par le GPU (NkDrawIndexedIndirectArgs).
			 * @param argsBuffer Tampon des arguments.
			 * @param offset     Décalage du premier jeu d'arguments.
			 * @param drawCount  Nombre de dessins.
			 * @param stride     Pas entre deux jeux d'arguments.
			 */
			void DrawIndexedIndirect(NkBufferHandle argsBuffer, uint64 offset, uint32 drawCount,
									 uint32 stride = sizeof(NkDrawIndexedIndirectArgs)) {
				mCbStats.drawCalls += drawCount;
				DrawIndexedIndirectImpl(argsBuffer, offset, drawCount, stride);
			}

			// Compteurs de la frame en cours d'enregistrement. Remis a zero par
			// le proprietaire du command buffer (NkRendererImpl::BeginFrame),
			// lus a la fin de la frame pour remplir NkRendererStats.
			/**
			 * @struct NkCbStats
			 * @brief Compteurs de l'image en cours d'enregistrement : appels de dessin, triangles, sommets.
			 */
			struct NkCbStats {
					uint32 drawCalls = 0; ///< appels de dessin enregistrés
					uint32 triangles = 0; ///< triangles envoyés
					uint32 vertices = 0; ///< sommets envoyés

					/**
					 * @fn Reset
					 * @brief Remet les trois compteurs à zéro.
					 */
					void Reset() {
						drawCalls = triangles = vertices = 0;
					}
			};

			/**
			 * @fn Stats
			 * @brief Donne les compteurs de dessin accumulés depuis le dernier ResetStats.
			 * @return Une référence aux compteurs.
			 * @note Le propriétaire du tampon les remet à zéro (NkRendererImpl::BeginFrame) et les lit en fin d'image.
			 */
			const NkCbStats &Stats() const {
				return mCbStats;
			}

			/**
			 * @fn ResetStats
			 * @brief Remet les compteurs de dessin à zéro.
			 */
			void ResetStats() {
				mCbStats.Reset();
			}

			// Multi-draw indirect avec count GPU (DX12/Vulkan/Metal)
			/**
			 * @fn DrawIndirectCount
			 * @brief Dessins indirects dont le nombre est lui aussi lu par le GPU (sans effet par défaut).
			 * @param argsBuffer   Tampon des arguments.
			 * @param argsOffset   Décalage des arguments.
			 * @param countBuffer  Tampon qui contient le nombre de dessins.
			 * @param countOffset  Décalage du nombre.
			 * @param maxDrawCount Nombre maximal de dessins.
			 */
			virtual void DrawIndirectCount(NkBufferHandle argsBuffer, uint64 argsOffset, NkBufferHandle countBuffer,
										   uint64 countOffset, uint32 maxDrawCount) {
			}

			// =========================================================================
			// Compute dispatch
			// =========================================================================
			/**
			 * @fn Dispatch
			 * @brief Lance le pipeline de calcul lié sur une grille de groupes.
			 * @param groupsX Nombre de groupes sur X.
			 * @param groupsY Nombre de groupes sur Y.
			 * @param groupsZ Nombre de groupes sur Z.
			 */
			virtual void Dispatch(uint32 groupsX, uint32 groupsY = 1, uint32 groupsZ = 1) = 0;

			/**
			 * @fn DispatchIndirect
			 * @brief Lance le calcul avec un nombre de groupes lu par le GPU (NkDispatchIndirectArgs).
			 * @param argsBuffer Tampon des arguments.
			 * @param offset     Décalage des arguments.
			 */
			virtual void DispatchIndirect(NkBufferHandle argsBuffer, uint64 offset) = 0;

			// =========================================================================
			// Copies
			// =========================================================================
			/**
			 * @fn CopyBuffer
			 * @brief Copie une plage d'un tampon dans un autre.
			 * @param src    Tampon source.
			 * @param dst    Tampon destination.
			 * @param region Décalages et taille.
			 */
			virtual void CopyBuffer(NkBufferHandle src, NkBufferHandle dst, const NkBufferCopyRegion &region) = 0;

			/**
			 * @fn CopyBufferToTexture
			 * @brief Copie des pixels d'un tampon dans une texture.
			 * @param src    Tampon source.
			 * @param dst    Texture destination.
			 * @param region Décalage du tampon, mip, couche et boîte.
			 */
			virtual void CopyBufferToTexture(NkBufferHandle src, NkTextureHandle dst,
											 const NkBufferTextureCopyRegion &region) = 0;

			/**
			 * @fn CopyTextureToBuffer
			 * @brief Copie des pixels d'une texture dans un tampon.
			 * @param src    Texture source.
			 * @param dst    Tampon destination.
			 * @param region Décalage du tampon, mip, couche et boîte.
			 */
			virtual void CopyTextureToBuffer(NkTextureHandle src, NkBufferHandle dst,
											 const NkBufferTextureCopyRegion &region) = 0;

			/**
			 * @fn CopyTexture
			 * @brief Copie une boîte d'une texture dans une autre, sans filtrage.
			 * @param src    Texture source.
			 * @param dst    Texture destination.
			 * @param region Mips, couches, origines et taille.
			 */
			virtual void CopyTexture(NkTextureHandle src, NkTextureHandle dst, const NkTextureCopyRegion &region) = 0;

			// Blit avec filtrage (resize, mip generation)
			/**
			 * @fn BlitTexture
			 * @brief Copie une boîte d'une texture dans une autre avec filtrage (changement de taille, mips).
			 * @param src    Texture source.
			 * @param dst    Texture destination.
			 * @param region Mips, couches, origines et taille.
			 * @param filter Filtre.
			 */
			virtual void BlitTexture(NkTextureHandle src, NkTextureHandle dst, const NkTextureCopyRegion &region,
									 NkFilter filter = NkFilter::NK_Filter_Linear) = 0;

			// =========================================================================
			// Resource barriers (transitions d'état)
			// =========================================================================
			/**
			 * @fn Barrier
			 * @brief Pose des barrières : fait passer tampons et textures d'un état à l'autre.
			 * @param bufBarriers Barrières de tampons, ou nullptr.
			 * @param bufCount    Nombre de barrières de tampons.
			 * @param texBarriers Barrières de textures, ou nullptr.
			 * @param texCount    Nombre de barrières de textures.
			 */
			virtual void Barrier(const NkBufferBarrier *bufBarriers, uint32 bufCount,
								 const NkTextureBarrier *texBarriers, uint32 texCount) = 0;

			// Shortcut : une seule texture
			/**
			 * @fn TextureBarrier
			 * @brief Raccourci : une barrière sur toute une texture.
			 * @param tex    Texture.
			 * @param before État avant.
			 * @param after  État après.
			 * @param src    Étapes qui doivent finir.
			 * @param dst    Étapes qui attendent.
			 */
			void TextureBarrier(NkTextureHandle tex, NkResourceState before, NkResourceState after,
								NkPipelineStage src = NkPipelineStage::NK_PipelineStage_All_Commands,
								NkPipelineStage dst = NkPipelineStage::NK_PipelineStage_All_Commands) {
				NkTextureBarrier b{tex, before, after, src, dst};
				Barrier(nullptr, 0, &b, 1);
			}

			// Shortcut : une seule barrière UAV (après compute write)
			/**
			 * @fn UAVBarrier
			 * @brief Raccourci : barrière d'accès non ordonné sur un tampon, entre deux écritures de calcul.
			 * @param buf Tampon.
			 */
			void UAVBarrier(NkBufferHandle buf) {
				NkBufferBarrier b{buf, NkResourceState::NK_ResourceState_Unordered_Access,
								  NkResourceState::NK_ResourceState_Unordered_Access};
				Barrier(&b, 1, nullptr, 0);
			}

			// =========================================================================
			// Génération de mip-maps GPU
			// =========================================================================
			/**
			 * @fn GenerateMipmaps
			 * @brief Enregistre le calcul des mips d'une texture à partir du niveau 0.
			 * @param texture Texture.
			 * @param filter  Filtre de réduction.
			 */
			virtual void GenerateMipmaps(NkTextureHandle texture, NkFilter filter = NkFilter::NK_Filter_Linear) = 0;

			// =========================================================================
			// Debug markers (RenderDoc, PIX, Xcode GPU Frame Capture)
			// =========================================================================
			/**
			 * @fn BeginDebugGroup
			 * @brief Ouvre un groupe nommé et coloré, visible dans les outils de capture (sans effet par défaut).
			 * @param name Nom du groupe.
			 * @param r    Rouge de l'étiquette.
			 * @param g    Vert de l'étiquette.
			 * @param b    Bleu de l'étiquette.
			 */
			virtual void BeginDebugGroup(const nk_char *name, float32 r = 1, float32 g = 1, float32 b = 1) {
			}

			/**
			 * @fn EndDebugGroup
			 * @brief Ferme le groupe ouvert par BeginDebugGroup (sans effet par défaut).
			 */
			virtual void EndDebugGroup() {
			}

			/**
			 * @fn InsertDebugLabel
			 * @brief Pose une étiquette ponctuelle dans les outils de capture (sans effet par défaut).
			 * @param name Texte de l'étiquette.
			 */
			virtual void InsertDebugLabel(const nk_char *name) {
			}

			// =========================================================================
			// Clear explicite (hors render pass : pour les textures storage)
			// =========================================================================
			// ⚠️ MEME MALADIE QUE `ClearBuffer`, DESAMORCEE AVANT SA PREMIERE VICTIME
			// (2026-08-16). Corps VIDE, **0 surcharge sur les six backends**, et : a la
			// difference de `ClearBuffer` : **0 appelant a ce jour** : c'etait un piege
			// arme, pas encore un defaut actif. Mesure faite avant correction :
			// `ClearTexture` n'apparaissait qu'UNE fois dans tout le depot, ici meme.
			//
			// C'est le seul cas ou la reparation est gratuite : le prochain appelant
			// croira mettre une texture a zero et verra un avertissement au lieu de
			// devenir une victime silencieuse. Le corps est defini hors ligne
			// (NkICommandBuffer.cpp), comme celui de `ClearBuffer`, pour ne pas tirer
			// NKLogger dans un en-tete inclus par une trentaine d'applications.
			/**
			 * @fn ClearTexture
			 * @brief Efface une texture hors passe de rendu (textures de stockage).
			 * @param texture    Texture.
			 * @param value      Valeur d'effacement.
			 * @param baseMip    Premier mip.
			 * @param mipCount   Nombre de mips (UINT32_MAX : tous).
			 * @param baseLayer  Première couche.
			 * @param layerCount Nombre de couches (UINT32_MAX : toutes).
			 * @note Aucun dorsal ne l'implémente : le corps de base journalise un avertissement et n'efface RIEN.
			 */
			virtual void ClearTexture(NkTextureHandle texture, const NkClearValue &value, uint32 baseMip = 0,
									  uint32 mipCount = UINT32_MAX, uint32 baseLayer = 0,
									  uint32 layerCount = UINT32_MAX);

			// ⚠️ CORPS DE BASE NON SILENCIEUX (2026-08-16). Ce virtuel avait un corps
			// VIDE, et AUCUN des six backends ne le surchargeait : tout appel etait
			// un no-op *silencieux*, sur toutes les plateformes. `Core/NkML.cpp:77`
			// (commentaire « Init gradient a zero ») et `:106` comptaient dessus
			// ces tampons n'etaient mis a zero nulle part. Un virtuel a corps vide ne
			// se distingue pas d'un virtuel implemente, ni au point d'appel ni a la
			// lecture ; la seule protection est qu'il PARLE. Le corps par defaut est
			// donc defini hors ligne (NkICommandBuffer.cpp) et journalise « non
			// implemente sur ce backend » au lieu de ne rien faire.
			//
			// Surcharge existante a ce jour : **Vulkan seul** (vkCmdFillBuffer).
			// DX11, DX12, OpenGL, Metal, Software tombent sur l'avertissement : c'est
			// le comportement voulu : bruyamment incomplet plutot que silencieusement
			// faux. Un appelant qui a besoin de la garantie doit VERIFIER (temoin
			// ecriture/relecture), pas se fier a la presence de la signature.
			/**
			 * @fn ClearBuffer
			 * @brief Remplit une plage d'un tampon avec une valeur de 32 bits répétée.
			 * @param buffer Tampon.
			 * @param value  Valeur répétée.
			 * @param offset Décalage en octets.
			 * @param size   Nombre d'octets (UINT64_MAX : jusqu'à la fin).
			 * @note Vulkan, DirectX 11 et DirectX 12 l'implémentent ; sous OpenGL, Metal et le dorsal logiciel, le
			 * corps de base journalise un avertissement et n'écrit RIEN : un appelant qui a besoin de la garantie la
			 *       vérifie par relecture.
			 */
			virtual void ClearBuffer(NkBufferHandle buffer, uint32 value = 0, uint64 offset = 0,
									 uint64 size = UINT64_MAX);

			// =========================================================================
			// Timestamp queries (GPU timing)
			// =========================================================================
			/**
			 * @fn WriteTimestamp
			 * @brief Écrit un horodatage GPU dans une requête (sans effet par défaut).
			 * @param queryIndex Numéro de la requête.
			 */
			virtual void WriteTimestamp(uint32 queryIndex) {
			}

			/**
			 * @fn ResetQueryPool
			 * @brief Remet à zéro une plage de requêtes (sans effet par défaut).
			 * @param firstQuery Première requête.
			 * @param count      Nombre de requêtes.
			 */
			virtual void ResetQueryPool(uint32 firstQuery, uint32 count) {
			}

		protected:
			// =========================================================================
			// Implementations des draw calls (cf. le patron NVI en tete de la
			// section « Draw calls » : les publiques comptent, celles-ci font).
			// =========================================================================
			virtual void DrawImpl(uint32 vertexCount, uint32 instanceCount, uint32 firstVertex,
								  uint32 firstInstance) = 0;

			virtual void DrawIndexedImpl(uint32 indexCount, uint32 instanceCount, uint32 firstIndex, int32 vertexOffset,
										 uint32 firstInstance) = 0;

			virtual void DrawIndirectImpl(NkBufferHandle argsBuffer, uint64 offset, uint32 drawCount,
										  uint32 stride) = 0;

			virtual void DrawIndexedIndirectImpl(NkBufferHandle argsBuffer, uint64 offset, uint32 drawCount,
												 uint32 stride) = 0;

		private:
			NkCbStats mCbStats;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKICOMMANDBUFFER_H__
