// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKMETALDEVICE_H__
#define __NKENTSEU_NKRHI_NKMETALDEVICE_H__
// =============================================================================
// NkRHI_Device_Metal.h : Backend Apple Metal (macOS / iOS)
// Utilise l'API Metal via Objective-C++ (.mm)
// =============================================================================
/**
 * @file NkMetalDevice.h
 * @brief Le dorsal Apple Metal de NkIDevice (macOS, iOS), implanté en Objective-C++.
 * @note Compilé seulement avec NK_RHI_METAL_ENABLED. Hors Objective-C++, les objets Metal sont vus comme des
 *       pointeurs opaques (void*). Créé par NkDeviceFactory::CreateForApi(NK_GraphicsApi_Metal, init).
 * @ingroup RHIModule
 */
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
// Ou vont tampons, textures, samplers, sommets et push constants en MSL : la
// convention que NKSL ecrit et que ce device lie (2026-09-30).
#include "NKSL/ShaderConvert/NkMslConventions.h"

#ifdef NK_RHI_METAL_ENABLED
#ifdef __OBJC__
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#endif

namespace nkentseu {

	class NkMetalCommandBuffer;

// Wrappers opaques (compatibles C++ pur si pas en .mm)
#ifdef __OBJC__
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLDevice = id<MTLDevice>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLCommandQueue = id<MTLCommandQueue>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLBuffer = id<MTLBuffer>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLTexture = id<MTLTexture>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLSamplerState = id<MTLSamplerState>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLRenderPipelineState = id<MTLRenderPipelineState>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLComputePipelineState = id<MTLComputePipelineState>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLDepthStencilState = id<MTLDepthStencilState>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLFunction = id<MTLFunction>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkMTLLibrary = id<MTLLibrary>;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkCAMetalLayer = CAMetalLayer *;
	/// @brief Nom de ce type natif, en Objective-C.
	using NkCAMetalDrawable = id<CAMetalDrawable>;
#else
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLDevice = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLCommandQueue = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLBuffer = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLTexture = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLSamplerState = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLRenderPipelineState = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLComputePipelineState = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLDepthStencilState = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLFunction = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkMTLLibrary = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkCAMetalLayer = void *;
	/// @brief Ce type natif vu comme opaque, hors Objective-C.
	using NkCAMetalDrawable = void *;
#endif

	/// @brief NB: les handles de ressources sont stockes en void* opaque et geres a la main
	/// (__bridge_retained / CFRelease) : c'est le style du .mm. On n'utilise PAS les
	/// typedefs id<> ici (ceux-ci servent aux variables ObjC directes : mDevice, mQueue).
	struct NkMetalBuffer {
			void *buf = nullptr; ///< id<MTLBuffer>
			NkBufferDesc desc; ///< description donnée à la création
	};

	/// @brief Une texture du dorsal : son objet natif et sa description.
	struct NkMetalTexture {
			void *tex = nullptr; ///< id<MTLTexture>
			NkTextureDesc desc; ///< description donnée à la création
			bool isSwapchain = false; ///< vrai : image de la chaîne de présentation, que le device ne détruit pas
	};

	/// @brief Un échantillonneur du dorsal.
	struct NkMetalSampler {
			void *ss = nullptr; ///< échantillonneur natif, opaque ici
	}; // id<MTLSamplerState>

	/// @brief Un nuanceur du dorsal : ses fonctions de sommets, de fragments et de calcul.
	struct NkMetalShader {
			void *vert = nullptr; ///< id<MTLFunction>
			void *frag = nullptr; ///< fonction de fragments, opaque ici
			void *comp = nullptr; ///< fonction de calcul, opaque ici
			/// @brief Taille de groupe du compute, lue dans le MSL (gl_WorkGroupSize de
			/// SPIRV-Cross) : Metal la demande a CHAQUE dispatch, le shader ne
			/// l'impose pas. Dispatcher en 1x1x1 ne calculait qu'un fil par groupe.
			uint32 tgX = 1, tgY = 1, tgZ = 1;
			/// @brief (ensemble << 16 | binding) lus par le nuanceur (« // nk_rsrc » du
			/// MSL). Vide : MSL ecrit a la main (NKGui), tout est lie comme avant.
			NkVector<uint32> ressources;
	};

	/// @brief Formats des attachements de la passe en cours (MTLPixelFormat en uint32,
	/// 0 = aucun). Un etat de pipeline Metal est FIGE pour eux : le renderer cree
	/// ses pipelines sans toujours connaitre la cible (HDR RGBA16F, ombre sans
	/// couleur...) ; le device en construit une variante par jeu de formats, au
	/// moment de la liaison -- comme le PSO de DX12 (ResolvePipelineForRenderPass).
	struct NkMetalPassFormats {
			uint32 color[8] = {}; ///< format de chaque cible de couleur
			uint32 colorCount = 0; ///< nombre de cibles de couleur
			uint32 depth = 0; ///< format de la profondeur ; 0 : aucune
			uint32 stencil = 0; ///< format du pochoir ; 0 : aucun
			uint32 samples = 1; ///< échantillons par pixel

			/// @brief Résume les formats de la passe en un nombre, pour retrouver une variante de pipeline.
			/// @return La signature.
			uint64 Signature() const {
				uint64 h = 1469598103934665603ull;
				auto mix = [&h](uint32 v) {
					for (int b = 0; b < 4; ++b) {
						h ^= (uint8)(v >> (b * 8));
						h *= 1099511628211ull;
					}
				};
				mix(colorCount);
				for (uint32 i = 0; i < colorCount && i < 8; ++i)
					mix(color[i]);
				mix(depth);
				mix(stencil);
				mix(samples);
				return h;
			}
	};

	/// @brief Un pipeline du dorsal : ses états natifs et ses variantes par formats de passe.
	struct NkMetalPipeline {
			void *rpso = nullptr; ///< id<MTLRenderPipelineState>
			void *cpso = nullptr; ///< id<MTLComputePipelineState>
			void *dss = nullptr;  ///< id<MTLDepthStencilState>
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
			/// @brief Rasterizer state (Metal n'a pas d'objet RS, stocker pour application manuelle)
			bool frontFaceCCW = true;
			int cullMode = 0; ///< 0=none,1=front,2=back
			bool depthClip = true; ///< vrai : découpage en profondeur actif
			/// @brief biais de profondeur : constant, selon la pente, borne
			float depthBiasConst = 0, depthBiasSlope = 0, depthBiasClamp = 0;
			// MTLPrimitiveType du pipeline (NkGraphicsPipelineDesc::topology) : le
			// command buffer dessinait TOUT en triangles, lignes de debug comprises.
			uint32 primitive = 3;			  ///< MTLPrimitiveTypeTriangle
			uint32 tgX = 1, tgY = 1, tgZ = 1; ///< compute
			/// @brief Variantes par formats de passe (rpso = celle de baseSig).
			NkGraphicsPipelineDesc desc;
			void *vert = nullptr; ///< id<MTLFunction> retenues : le shader peut etre detruit
			void *frag = nullptr; ///< fonction de fragments, opaque ici
			uint64 baseSig = 0; ///< signature des formats du pipeline de base
			NkVector<uint32> ressources; ///< copie de NkMetalShader::ressources

			/// @brief Une variante du pipeline, pour d'autres formats de passe.
			struct Variant {
					uint64 sig = 0; ///< signature des formats de la passe
					void *rpso = nullptr; ///< état de pipeline natif de la variante, opaque ici
			};

			NkVector<Variant> variants; ///< variantes du pipeline
	};

	/// @brief Une passe de rendu du dorsal : sa description.
	struct NkMetalRenderPass {
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/// @brief Une cible de rendu du dorsal : ses textures et sa taille.
	struct NkMetalFramebuffer {
			NkTextureHandle colorAttachments[8]; ///< textures de couleur
			uint32 colorCount = 0; ///< nombre de textures de couleur
			NkTextureHandle depthAttachment; ///< texture de profondeur
			uint32 w = 0, h = 0; ///< taille, en pixels
			/// @brief Passe de rendu donnee a la creation : BeginRenderPass(rp nul, fb) la
			/// reprend (convention Vulkan de NKRHI), ses load/store ops aussi.
			uint64 renderPassId = 0;
	};

	/// @brief La disposition d'un jeu de descripteurs du dorsal.
	struct NkMetalDescSetLayout {
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/// @brief Un jeu de descripteurs du dorsal : ses liaisons.
	struct NkMetalDescSet {
			/// @brief Une liaison du jeu.
			struct Binding {
					uint32 slot = 0; ///< numéro de la liaison
					NkDescriptorType type{}; ///< sorte de descripteur
					uint64 bufId = 0; ///< identifiant du tampon lié ; 0 : aucun
					uint64 texId = 0; ///< identifiant de la texture liée ; 0 : aucune
					uint64 sampId = 0; ///< identifiant de l'échantillonneur lié ; 0 : aucun
					uint64 offset = 0; ///< NkDescriptorWrite::bufferOffset (etait ignore)
			};

			NkVector<Binding> bindings; ///< les liaisons écrites dans le jeu
			uint64 layoutId = 0; ///< identifiant de la disposition du jeu
	};

	/// @brief Une barrière du dorsal.
	struct NkMetalFence {
			bool signaled = false; ///< vrai une fois la barrière signalée
	};

	// =============================================================================
	/// @brief Le dorsal Metal de cette interface.
	class NkMetalDevice final : public NkIDevice {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkMetalDevice() = default;
			/// @brief Détruit le device (dorsal Metal).
			~NkMetalDevice() override;

			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        Metal).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &init) override;
			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal Metal).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override;

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal Metal).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return mIsValid;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal Metal).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_Metal;
			}

			/// @brief Donne les capacités du périphérique (dorsal Metal).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			/// @brief Crée un tampon GPU (dorsal Metal).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			/// @brief Détruit un tampon (dorsal Metal).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &h) override;
			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal Metal).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal Metal).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal Metal).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override;
			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        Metal).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override;
			/// @brief Termine la projection ouverte par MapBuffer (dorsal Metal).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle) override;

			/// @brief Crée une texture (dorsal Metal).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			/// @brief Détruit une texture (dorsal Metal).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &h) override;
			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal Metal).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle, const void *, uint32) override;
			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        Metal).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override;
			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        Metal).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override;

			/// @brief Crée un échantillonneur (dorsal Metal).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			/// @brief Détruit un échantillonneur (dorsal Metal).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &h) override;

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal Metal).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			/// @brief Détruit un nuanceur (dorsal Metal).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &h) override;

			/// @brief Crée un pipeline graphique (dorsal Metal).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			/// @brief Crée un pipeline de calcul (dorsal Metal).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal Metal).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &h) override;

			/// @brief Crée une passe de rendu (dorsal Metal).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			/// @brief Détruit une passe de rendu (dorsal Metal).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal Metal).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			/// @brief Détruit un framebuffer (dorsal Metal).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &h) override;

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        Metal).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFB;
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// @brief Donne le format couleur de la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::GetSwapchainFormat
			NkGPUFormat GetSwapchainFormat() const override {
				// Le format REEL de la CAMetalLayer (UNORM par defaut). Rendre sRGB en
				// dur faisait creer au renderer des pipelines d'un autre format que la
				// passe qui les execute.
				return mSwapFormat;
			}

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal Metal).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			/// @brief Détruit une disposition de jeu de descripteurs (dorsal Metal).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal Metal).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			/// @brief Libère un jeu de descripteurs (dorsal Metal).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal Metal).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			/// @brief Crée un tampon de commandes (dorsal Metal).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			/// @brief Détruit un tampon de commandes (dorsal Metal).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal Metal).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal Metal).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			/// @brief Crée une barrière que le CPU peut attendre (dorsal Metal).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool signaled) override;
			/// @brief Détruit une barrière (dorsal Metal).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &h) override;
			/// @brief Attend qu'une barrière soit signalée (dorsal Metal).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle f, uint64 to) override;
			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal Metal).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle f) override;
			/// @brief Remet une barrière à l'état non signalé (dorsal Metal).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle f) override;
			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal Metal).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override;

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal Metal).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &frame) override;
			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal Metal).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &frame) override;

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal Metal).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal Metal).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal Metal).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal Metal).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32 w, uint32 h) override;

			/// @brief Hors ligne (NkMetalDevice.mm) : en Objective-C++ sous ARC, rendre un
			/// id<MTLDevice> en void* demande un __bridge, que le C++ ne connait pas.
			void *GetNativeDevice() const override;
			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal Metal).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override;

			/// @brief Accès interne
			NkMTLDevice MtlDevice() const {
				return mDevice;
			}

			/// @brief File de commandes native.
			/// @return La file.
			NkMTLCommandQueue MtlQueue() const {
				return mQueue;
			}

			/// @brief Handles natifs opaques (void*) : le caller bridge en id<...> cote ObjC.
			void *GetMTLBuffer(uint64 id) const;
			/// @brief Texture native d'un identifiant.
			/// @param id Identifiant de la texture.
			/// @return L'objet natif, ou nullptr.
			void *GetMTLTexture(uint64 id) const;
			/// @brief Échantillonneur natif d'un identifiant.
			/// @param id Identifiant de l'échantillonneur.
			/// @return L'objet natif, ou nullptr.
			void *GetMTLSampler(uint64 id) const;
			/// @brief Pipeline d'un identifiant.
			/// @param id Identifiant du pipeline.
			/// @return Le pipeline, ou nullptr.
			const NkMetalPipeline *GetPipeline(uint64 id) const;
			/// @brief Jeu de descripteurs d'un identifiant.
			/// @param id Identifiant du jeu.
			/// @return Le jeu, ou nullptr.
			const NkMetalDescSet *GetDescSet(uint64 id) const;
			/// @brief Cible de rendu d'un identifiant.
			/// @param id Identifiant de la cible.
			/// @return La cible, ou nullptr.
			const NkMetalFramebuffer *GetFBO(uint64 id) const;
			/// @brief Passe de rendu d'un identifiant.
			/// @param id Identifiant de la passe.
			/// @return La passe, ou nullptr.
			const NkMetalRenderPass *GetRenderPass(uint64 id) const;
			/// @brief Octets par pixel d'une texture (pas de ligne implicite des copies).
			uint32 GetTextureBytesPerPixel(uint64 id) const;
			/// @brief Etat de pipeline de `id` pour les formats de la passe en cours :
			/// celui de base s'il convient, sinon une variante (construite une fois).
			void *ResolveRenderPipeline(uint64 id, const NkMetalPassFormats &f);

			/// @brief Image de présentation en cours.
			/// @return L'image acquise pour cette image, ou nil.
			NkCAMetalDrawable CurrentDrawable() const {
				return mCurrentDrawable;
			}

		private:
			void CreateSwapchainObjects();
			void QueryCaps();
			void *BuildRenderPipeline(const NkGraphicsPipelineDesc &d, void *vert, void *frag,
									  const NkMetalPassFormats &f);
			NkMetalPassFormats FormatsDeLaPasse(NkRenderPassHandle rp) const;

			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};

			NkMTLDevice mDevice = nullptr;
			NkMTLCommandQueue mQueue = nullptr;
			NkCAMetalLayer mLayer = nullptr;
			NkCAMetalDrawable mCurrentDrawable = nullptr;

			NkFramebufferHandle mSwapchainFB;
			NkRenderPassHandle mSwapchainRP;
			NkTextureHandle mDepthTex;
			// Entree UNIQUE de mTextures pour la texture du drawable courant. Avant,
			// chaque image en ajoutait une (retenue, jamais liberee) : la table et
			// les textures des drawables grossissaient a chaque image.
			uint64 mSwapColorId = 0;
			// Format de la chaine d'echange, lu dans init.context.swapchainFormat
			// (UNORM par defaut, comme GL/DX/VK) : il etait code en dur en sRGB.
			NkGPUFormat mSwapFormat = NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;

			// Tables de ressources GPU (handle -> objet natif), API NkUnorderedMap du
			// moteur (Find()/Erase()/Insert()/ForEach()), cohérent avec NkVulkanDevice.
			NkUnorderedMap<uint64, NkMetalBuffer> mBuffers;
			NkUnorderedMap<uint64, NkMetalTexture> mTextures;
			NkUnorderedMap<uint64, NkMetalSampler> mSamplers;
			NkUnorderedMap<uint64, NkMetalShader> mShaders;
			NkUnorderedMap<uint64, NkMetalPipeline> mPipelines;
			NkUnorderedMap<uint64, NkMetalRenderPass> mRenderPasses;
			NkUnorderedMap<uint64, NkMetalFramebuffer> mFramebuffers;
			NkUnorderedMap<uint64, NkMetalDescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, NkMetalDescSet> mDescSets;
			NkUnorderedMap<uint64, NkMetalFence> mFences;

			mutable threading::NkMutex mMutex;
			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			uint32 mWidth = 0, mHeight = 0;
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			static constexpr uint32 MAX_FRAMES = 3;
	};

} // namespace nkentseu
#endif // NK_RHI_METAL_ENABLED

#endif // __NKENTSEU_NKRHI_NKMETALDEVICE_H__
