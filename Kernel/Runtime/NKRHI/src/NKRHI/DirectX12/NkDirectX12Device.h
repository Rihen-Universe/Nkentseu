// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRHI_NKDIRECTX12DEVICE_H__
#define __NKENTSEU_NKRHI_NKDIRECTX12DEVICE_H__
// =============================================================================
// NkRHI_Device_DX12.h : Backend DirectX 12
// D3D12 avec descriptor heaps, command allocators par frame,
// resource barriers explicites et pipeline state objects.
// =============================================================================
/**
 * @file NkDirectX12Device.h
 * @brief Le dorsal DirectX 12 de NkIDevice : tas de descripteurs, anneau visible des nuanceurs, barrières explicites.
 * @note Compilé seulement avec NK_RHI_DX12_ENABLED (Windows). On ne crée pas ce périphérique à la main :
 *       NkDeviceFactory::CreateForApi(NK_GraphicsApi_DX12, init). Les méthodes publiques hors de NkIDevice servent
 *       à NkDirectX12CommandBuffer (accès interne) et aux bancs ; elles ne sont pas une API stable.
 * @ingroup RHIModule
 */
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkRecursiveMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
#include <queue>
#include "NKContainers/Functional/NkFunction.h"

#ifdef NK_RHI_DX12_ENABLED
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace nkentseu {

	class NkDirectX12CommandBuffer;

	// =============================================================================
	// Descriptor Heap Manager (CPU + GPU ranges)
	// =============================================================================
	/**
	 * @struct NkDX12DescHeap
	 * @brief Un tas de descripteurs D3D12 alloué en pile : on avance `allocated`, on ne rend rien un à un.
	 * @note Sert aux tas STAGING (CPU) et aux anneaux visibles des nuanceurs. Pas de verrou propre : le
	 *       périphérique le protège.
	 */
	struct NkDX12DescHeap {
			ComPtr<ID3D12DescriptorHeap> heap; ///< tas natif
			D3D12_CPU_DESCRIPTOR_HANDLE cpuBase{}; ///< première poignée côté processeur
			D3D12_GPU_DESCRIPTOR_HANDLE gpuBase{}; ///< première poignée côté carte
			UINT incrementSize = 0; ///< écart entre deux descripteurs
			UINT capacity = 0; ///< nombre de descripteurs du tas
			UINT allocated = 0; ///< nombre de descripteurs déjà pris

			bool overflowed = false; ///< passé à true dès qu'AllocCPU dépasse capacity.

			/**
			 * @fn AllocCPU
			 * @brief Prend l'emplacement suivant du tas.
			 * @return Le descripteur CPU de l'emplacement. Tas plein : le DERNIER emplacement (partagé, donc rendu
			 *         faux) et `overflowed` passe à vrai, pour éviter un retrait du périphérique.
			 */
			D3D12_CPU_DESCRIPTOR_HANDLE AllocCPU() {
				// Garde-fou anti-OOB : un handle hors-limites passé à Create*View provoque
				// un "Removing Device" silencieux. Si le heap est plein, on clamp sur le
				// dernier slot (rendu faux par aliasing mais pas de device-removal) et on
				// marque overflowed pour diagnostic / agrandissement futur du heap.
				UINT slot = (capacity > 0 && allocated >= capacity) ? (capacity - 1) : allocated;
				if (capacity > 0 && allocated >= capacity)
					overflowed = true;
				D3D12_CPU_DESCRIPTOR_HANDLE h = cpuBase;
				h.ptr += (SIZE_T)slot * incrementSize;
				if (allocated < capacity)
					allocated++;
				return h;
			}

			/**
			 * @fn GPUFrom
			 * @brief Le descripteur GPU de l'emplacement `idx`.
			 * @param idx Indice dans le tas ; aucune borne vérifiée.
			 * @return gpuBase + idx * incrementSize (n'a de sens que pour un tas visible des nuanceurs).
			 */
			D3D12_GPU_DESCRIPTOR_HANDLE GPUFrom(UINT idx) const {
				D3D12_GPU_DESCRIPTOR_HANDLE h = gpuBase;
				h.ptr += (UINT64)idx * incrementSize;
				return h;
			}

			/**
			 * @fn CPUFrom
			 * @brief Le descripteur CPU de l'emplacement `idx`.
			 * @param idx Indice dans le tas ; aucune borne vérifiée.
			 * @return cpuBase + idx * incrementSize.
			 */
			D3D12_CPU_DESCRIPTOR_HANDLE CPUFrom(UINT idx) const {
				D3D12_CPU_DESCRIPTOR_HANDLE h = cpuBase;
				h.ptr += (SIZE_T)idx * incrementSize;
				return h;
			}

			/**
			 * @fn IndexOf
			 * @brief L'indice d'un descripteur CPU de ce tas (l'inverse de CPUFrom).
			 * @param h Un descripteur pris dans ce tas.
			 * @return (h - cpuBase) / incrementSize ; incrementSize doit être non nul (tas créé).
			 */
			UINT IndexOf(D3D12_CPU_DESCRIPTOR_HANDLE h) const {
				return (UINT)((h.ptr - cpuBase.ptr) / incrementSize);
			}
	};

	// =============================================================================
	// Layout de la root signature : UNE table de descripteurs PAR registre.
	// Une table d'1 seul descripteur peut pointer sur n'importe quel slot du heap
	// (meme non contigu) -> resout le bug ou un shader lisant t1/t2 ne tombait pas
	// sur les bons SRV (la table t0..t15 offsetait par numero de registre depuis
	// une base individuelle ecrasee par la derniere texture liee).
	// Budget DWORD (max 64) : 16 (constants) + 8*2 (CBV root descriptors) +
	//                         16+8+4 tables = 16+16+28 = 60. OK.
	// Les shaders NKRenderer utilisent PLUSIEURS cbuffers (b0,b1,…) → b0..b7 en root CBV
	// indexés par le numéro de registre (b.slot). SRV/Sampler/UAV = une table d'1 descripteur
	// par registre (slot heap potentiellement non contigu), comme avant mais étendu.
	// =============================================================================
	// REFONTE TABLES LARGES (2026-06-11) : le générateur NkSL assigne via un COMPTEUR PARTAGÉ
	// → registres hauts/épars (jusqu'à ~50 pour le PBR), impossible « 1 param par registre »
	// dans 64 DWORDs. → 2 tables de descripteurs à PLAGE LARGE + root constants. Par draw, on
	// COPIE les descripteurs des ressources bindées depuis les heaps STAGING (CPU) vers une
	// région contiguë d'un RING shader-visible, puis on binde la table. Root sig 1.1 + flag
	// DESCRIPTORS_VOLATILE : seuls les descripteurs réellement accédés doivent être valides.
	namespace NkDX12RootLayout {
		constexpr uint32 ROOT_CONSTANTS = 0; ///< b0 space1 (PushConstants)
		/// @brief 32 DWORDs = 128 o : aligné sur la garantie minimale Vulkan
		/// (maxPushConstantsSize >= 128) pour que tout PC légal VK passe sur DX12.
		/// 16 (64 o) était TROP PETIT : la grille infinie (GridPC 96 o) et Glow2D
		/// (96 o) débordaient → SetGraphicsRoot32BitConstants hors bornes →
		/// root arguments corrompus (table de descripteurs) → DEVICE REMOVED
		/// 0x887A0001 aléatoire (cause racine du hang DX12, diag debug layer
		/// 2026-07-22). Coût root sig : 32 + 2 tables = 34/64 DWORDs, OK.
		constexpr uint32 NUM_ROOT_CONSTANT_DWORDS = 32;
		constexpr uint32 TABLE_CBV_SRV_UAV = 1; ///< table : CBV b0-31, SRV t0-31, UAV u0-7 (space0)
		constexpr uint32 TABLE_SAMPLER = 2;		///< table : SAMPLER s0-31 (space0)
		/// @brief Nombre de paramètres de la signature racine.
		constexpr uint32 NUM_PARAMS = 3;

		/// @brief Plages couvertes + disposition dans le bloc contigu du ring CBV/SRV/UAV.
		/// NUM_CBV élargi 16→32 (2026-06-23) : le générateur NkSL émet le Material Parameter
		/// Collection (MPC_UBO) en register(b25) : au-delà de b15. Mapping DIRECT par numéro de
		/// binding (cohérent avec SRV t16..t27 qui marche déjà). Tables de descripteurs → la
		/// limite Tier 1 des 14 CBV en root descriptor NE s'applique PAS (OK tout GPU Tier 2+).
		constexpr uint32 NUM_CBV = 32;
		constexpr uint32 OFF_CBV = 0; ///< b0..b31 → bloc[0..31]
		/// @brief (01/12/2026) NUM_SRV et NUM_SAMP 32 -> 40 : les reflets dans l'ecran lisent t32-t35 / s32-s35 (jeu
		/// global de NkRender3D) ; hors de la signature racine, le pipeline les refusait. Bloc par dessin 72 -> 80
		/// (anneau agrandi d'autant : NkDirectX12Device.cpp). Avant : NUM_SRV = 32, NUM_SAMP = 32.
		constexpr uint32 NUM_SRV = 40;
		constexpr uint32 OFF_SRV = OFF_CBV + NUM_CBV; ///< t0..t39 → bloc[32..71]
		/// @brief Nombre d'emplacements d'accès en lecture et en écriture.
		constexpr uint32 NUM_UAV = 8;
		constexpr uint32 OFF_UAV = OFF_SRV + NUM_SRV;			///< u0..u7  → bloc[64..71]
		constexpr uint32 BLOCK_CBV_SRV_UAV = OFF_UAV + NUM_UAV; ///< 72 descripteurs / draw
		// Les samplers combinés suivent le numéro de leur texture (tN/sN) → couvrir s0..s31.
		constexpr uint32 NUM_SAMP = 40;			   ///< 32 -> 40
		constexpr uint32 BLOCK_SAMPLER = NUM_SAMP; ///< 32 samplers / draw
	} // namespace NkDX12RootLayout

	// =============================================================================
	// Internal resource structs
	// =============================================================================
	/**
	 * @struct NkDX12Buffer
	 * @brief Un tampon D3D12 tenu par le périphérique (derrière un NkBufferHandle).
	 * @note `mapped` reste projeté pour les tampons UPLOAD et READBACK. `state` est l'état suivi des barrières.
	 *       Les indices de vues valent UINT_MAX tant que la vue n'existe pas.
	 */
	struct NkDX12Buffer {
			ComPtr<ID3D12Resource> resource; ///< ressource native
			D3D12_GPU_VIRTUAL_ADDRESS gpuAddr = 0; ///< adresse du tampon côté carte
			void *mapped = nullptr; ///< persistently mapped si upload/readback
			NkBufferDesc desc; ///< description donnée à la création
			D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON; ///< état courant de la ressource
			UINT cbvIdx = UINT_MAX; ///< index dans le descriptor heap CBV/SRV/UAV
			UINT srvIdx = UINT_MAX; ///< indice de la vue de lecture dans son tas ; UINT_MAX : aucune
			UINT uavIdx = UINT_MAX; ///< indice de la vue de lecture et d'écriture dans son tas ; UINT_MAX : aucune
	};

	/**
	 * @struct NkDX12Texture
	 * @brief Une texture D3D12 tenue par le périphérique : ressource, vues RTV/DSV/SRV/UAV, état suivi.
	 * @note Les indices de vues valent UINT_MAX tant que la vue n'existe pas. `isSwapchain` marque les images de
	 *       la chaîne de présentation : DestroyTexture les relâche tout de suite, sans le délai des autres textures
	 *       (DXGI l'exige avant un redimensionnement).
	 */
	struct NkDX12Texture {
			ComPtr<ID3D12Resource> resource; ///< ressource native
			NkTextureDesc desc; ///< description donnée à la création
			UINT rtvIdx = UINT_MAX; ///< indice de la vue de cible de couleur dans son tas ; UINT_MAX : aucune
			UINT dsvIdx = UINT_MAX; ///< indice de la vue de profondeur dans son tas ; UINT_MAX : aucune
			UINT srvIdx = UINT_MAX; ///< indice de la vue de lecture dans son tas ; UINT_MAX : aucune
			UINT uavIdx = UINT_MAX; ///< indice de la vue de lecture et d'écriture dans son tas ; UINT_MAX : aucune
			D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON; ///< état courant de la ressource
			bool isSwapchain = false; ///< vrai : image de la chaîne de présentation, que le device ne détruit pas
			DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM; ///< format natif
	};

	/**
	 * @struct NkDX12Sampler
	 * @brief Un échantillonneur D3D12 : son indice dans le tas STAGING des échantillonneurs (UINT_MAX : aucun).
	 */
	struct NkDX12Sampler {
			UINT heapIdx = UINT_MAX; ///< indice de l'échantillonneur dans son tas ; UINT_MAX : aucun
	};

	/**
	 * @struct NkDX12ShaderStage
	 * @brief Le code compilé d'un étage de nuanceur (DXBC ou DXIL) ; vide si l'étage est absent.
	 */
	struct NkDX12ShaderStage {
			NkVector<uint8> bytecode; ///< DXBC ou DXIL

			/**
			 * @fn bc
			 * @brief La vue D3D12 du code de l'étage, pour remplir une description de PSO.
			 * @return Pointeur et taille de `bytecode` (non copiés : valables tant que l'étage vit).
			 */
			D3D12_SHADER_BYTECODE Bc() const {
				return {bytecode.Data(), static_cast<SIZE_T>(bytecode.Size())};
			}
	};

	/**
	 * @struct NkDX12Shader
	 * @brief Un nuanceur D3D12 : un étage par type (sommets, pixels, calcul, géométrie, coque, domaine).
	 */
	struct NkDX12Shader {
			/// @brief le code de chaque étage : sommets, pixels, calcul, géométrie, coque, domaine
			NkDX12ShaderStage vs, ps, cs, gs, hs, ds;
			ComPtr<ID3DBlob> vsBlob; ///< pour InputLayout
	};

	/**
	 * @struct NkDX12Pipeline
	 * @brief Un pipeline D3D12 : PSO de base, signature racine, et variantes de PSO par formats de passe.
	 * @note En D3D12 les formats RTV/DSV sont figés dans le PSO : un même pipeline dessiné dans une passe d'autres
	 *       formats reçoit une variante, construite au premier usage (ResolvePipelineForRenderPass).
	 */
	struct NkDX12Pipeline {
			ComPtr<ID3D12PipelineState> pso; ///< état de pipeline natif
			ComPtr<ID3D12RootSignature> rootSig; ///< signature racine
			bool isCompute = false; ///< vrai : pipeline (ou nuanceur) de calcul
			D3D12_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST; ///< sorte de primitive
			/// @brief octets d'un sommet à l'autre, par flux
			uint32 vertexStrides[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT] = {};

			// ── Fix #613 (RENDER_TARGET_FORMAT_MISMATCH) : variantes PSO par formats de RP ──
			// En D3D12 le format RTV/DSV est figé dans le PSO. Un même pipeline NKRenderer
			// (ex. 2D_Alpha, PP_Tonemap, Skybox…) est dessiné dans des passes de formats
			// DIFFÉRENTS selon la config (HDR R16F vs swapchain BGRA vs LDR RGBA8). On garde
			// donc le desc d'origine + une table {signature formats → PSO} pour reconstruire/
			// cacher la bonne variante au 1er bind dans une passe (cf. ResolvePipelineForRenderPass).
			NkGraphicsPipelineDesc desc; ///< desc d'origine (graphics only)
			uint64 baseFmtSig = 0;		 ///< signature du PSO de base (.pso)

			// Variantes additionnelles : signature formats -> PSO. Le PSO de base (baseFmtSig)
			// reste dans .pso ; on ne stocke ici que les formats DIFFÉRENTS rencontrés au bind.
			// NkVector volontairement (2-4 variantes max, scan linéaire) : l'ancien
			// NkUnorderedMap<uint64, ComPtr> PERDAIT la valeur stockée
			// (variants[sig]=pso puis Find(sig) → ComPtr NULL, diag 2026-07-22) →
			// la variante était reconstruite CHAQUE frame et l'ancienne relâchée en
			// plein enregistrement → 921 + DEVICE REMOVED en mode NK_CAPTURE.
			// Bug conteneur à isoler côté NKContainers (map imbriquée move + ComPtr).
			/**
			 * @struct NkPsoVariant
			 * @brief Une variante du PSO : la signature des formats de passe et le PSO construit pour eux.
			 */
			struct NkPsoVariant {
					uint64 sig = 0; ///< signature des formats de la passe
					ComPtr<ID3D12PipelineState> pso; ///< état de pipeline natif
			};

			NkVector<NkPsoVariant> variants; ///< variantes du pipeline, par formats de passe
	};

	/**
	 * @struct NkDX12RenderPass
	 * @brief Une passe de rendu D3D12 : D3D12 n'a pas d'objet passe, seule la description est gardée.
	 */
	struct NkDX12RenderPass {
			NkRenderPassDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkDX12Framebuffer
	 * @brief Un framebuffer D3D12 : les indices RTV/DSV de ses cibles et les textures qu'elles désignent.
	 * @note `renderPassHandle` est une passe synthétisée depuis les formats des cibles (GetFramebufferRenderPass),
	 *       pour que les PSO créés contre ce framebuffer aient les bons formats.
	 */
	struct NkDX12Framebuffer {
			UINT rtvIdxs[8] = {}; ///< indices des vues de cible de couleur
			uint64 colorTexIds[8] = {}; ///< identifiants des textures de couleur
			UINT rtvCount = 0; ///< nombre de cibles de couleur
			UINT dsvIdx = UINT_MAX; ///< indice de la vue de profondeur dans son tas ; UINT_MAX : aucune
			uint64 depthTexId = 0; ///< identifiant de la texture de profondeur ; 0 : aucune
			uint32 w = 0, h = 0; ///< taille, en pixels
			/// @brief RP synthetise depuis les formats des attachments (cause A ecran noir DX12) :
			/// permet a GetFramebufferRenderPass() de renvoyer un RP dont les formats RTV/DSV
			/// correspondent au FB. Sinon le renderer cree ses PSO sans format => fallback
			/// swapchain B8G8R8A8 => RENDER_TARGET_FORMAT_MISMATCH_PIPELINE_STATE (#613).
			NkRenderPassHandle renderPassHandle{};
	};

	/**
	 * @struct NkDX12DescSetLayout
	 * @brief Une disposition de jeu de descripteurs D3D12 : seule la description est gardée.
	 */
	struct NkDX12DescSetLayout {
			NkDescriptorSetLayoutDesc desc; ///< description donnée à la création
	};

	/**
	 * @struct NkDX12DescSet
	 * @brief Un jeu de descripteurs D3D12 : la liste de ce qu'il lie, par identifiant de ressource.
	 * @note Rien n'est écrit dans un tas à la création : au dessin, les descripteurs sont copiés du STAGING vers
	 *       l'anneau visible des nuanceurs (CopyCbvSrvUavToRing).
	 */
	struct NkDX12DescSet {
			/**
			 * @struct Binding
			 * @brief Une liaison du jeu : le registre, le type, et l'identifiant du tampon, de la texture ou de
			 * l'échantillonneur.
			 */
			struct Binding {
					uint32 slot = 0; ///< numéro de la liaison
					NkDescriptorType type{}; ///< sorte de descripteur
					uint64 bufId = 0; ///< identifiant du tampon lié ; 0 : aucun
					uint64 texId = 0; ///< identifiant de la texture liée ; 0 : aucune
					uint64 sampId = 0; ///< identifiant de l'échantillonneur lié ; 0 : aucun
			};

			NkVector<Binding> bindings; ///< les liaisons écrites dans le jeu
			uint64 layoutId = 0; ///< identifiant de la disposition du jeu
	};

	// =============================================================================
	// Frame data (triple buffering avec command allocators séparés)
	// =============================================================================
	/**
	 * @struct NkDX12FrameData
	 * @brief Ce qui appartient à une image en vol : son allocateur de commandes, sa barrière et la valeur attendue.
	 */
	struct NkDX12FrameData {
			ComPtr<ID3D12CommandAllocator> allocator; ///< allocateur de commandes de l'image
			ComPtr<ID3D12Fence> fence; ///< barrière de l'image
			UINT64 fenceValue = 0; ///< valeur attendue de la barrière
			HANDLE fenceEvent = nullptr; ///< événement du système signalé par la barrière

			/**
			 * @fn WaitAndReset
			 * @brief Attend que le GPU ait fini cette image, puis remet l'allocateur à zéro.
			 * @param queue Inutilisé (la barrière suffit).
			 * @note Bloque le fil appelant sans délai maximal (INFINITE).
			 */
			void WaitAndReset(ID3D12CommandQueue *queue) {
				if (fence->GetCompletedValue() < fenceValue) {
					fence->SetEventOnCompletion(fenceValue, fenceEvent);
					WaitForSingleObject(fenceEvent, INFINITE);
				}
				allocator->Reset();
			}

			/**
			 * @fn Signal
			 * @brief Demande à la file de lever la barrière de l'image à `val` une fois ses commandes finies.
			 * @param queue La file qui signale.
			 * @param val La valeur attendue ensuite par WaitAndReset.
			 */
			void Signal(ID3D12CommandQueue *queue, UINT64 val) {
				fenceValue = val;
				queue->Signal(fence.Get(), val);
			}
	};

	// =============================================================================
	// NkDirectX12Device
	// =============================================================================
	/**
	 * @class NkDirectX12Device
	 * @brief Le périphérique DirectX 12 : l'implantation de NkIDevice sur D3D12 et DXGI.
	 * @note Fil : les créations et destructions prennent le verrou du périphérique ; l'enregistrement des commandes
	 *       passe par NkDirectX12CommandBuffer. Les descripteurs vivent dans des tas STAGING (CPU) et sont copiés
	 *       à chaque dessin dans un anneau visible des nuanceurs, une région par image en vol. Créé par
	 *       NkDeviceFactory ; MAX_FRAMES images en vol.
	 */
	class NkDirectX12Device final : public NkIDevice {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkDirectX12Device() = default;
			/// @brief Détruit le device (dorsal DirectX12).
			~NkDirectX12Device() override;

			/// @brief Initialise le périphérique à partir d'un bloc d'initialisation commun à tous les dorsaux (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::Initialize
			bool Initialize(const NkDeviceInitInfo &init) override;
			/// @brief Libère toutes les ressources du périphérique ; il n'est plus utilisable ensuite (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::Shutdown
			void Shutdown() override;

			/// @brief Dit si le périphérique est initialisé et utilisable (dorsal DirectX12).
			/// @copydetails NkIDevice::IsValid
			bool IsValid() const override {
				return mIsValid;
			}

			/// @brief Donne l'API graphique du dorsal (dorsal DirectX12).
			/// @copydetails NkIDevice::GetApi
			NkGraphicsApi GetApi() const override {
				return NkGraphicsApi::NK_GraphicsApi_DX12;
			}

			/// @brief Donne les capacités du périphérique (dorsal DirectX12).
			/// @copydetails NkIDevice::GetCaps
			const NkDeviceCaps &GetCaps() const override {
				return mCaps;
			}

			/// @brief Crée un tampon GPU (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateBuffer
			NkBufferHandle CreateBuffer(const NkBufferDesc &d) override;
			/// @brief Détruit un tampon (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyBuffer
			void DestroyBuffer(NkBufferHandle &h) override;
			/// @brief Copie des octets du CPU dans un tampon et attend la fin de la copie (dorsal DirectX12).
			/// @copydetails NkIDevice::WriteBuffer
			bool WriteBuffer(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Copie des octets du CPU dans un tampon par un tampon de transit, sans attendre (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::WriteBufferAsync
			bool WriteBufferAsync(NkBufferHandle, const void *, uint64, uint64) override;
			/// @brief Relit le contenu d'un tampon vers le CPU, en attendant le GPU (dorsal DirectX12).
			/// @copydetails NkIDevice::ReadBuffer
			bool ReadBuffer(NkBufferHandle, void *, uint64, uint64) override;
			/// @brief Projette une partie d'un tampon dans la mémoire du CPU (tampons d'envoi ou de relecture) (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::MapBuffer
			NkMappedMemory MapBuffer(NkBufferHandle, uint64, uint64) override;
			/// @brief Termine la projection ouverte par MapBuffer (dorsal DirectX12).
			/// @copydetails NkIDevice::UnmapBuffer
			void UnmapBuffer(NkBufferHandle) override;

			/// @brief Crée une texture (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateTexture
			NkTextureHandle CreateTexture(const NkTextureDesc &d) override;
			/// @brief Détruit une texture (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyTexture
			void DestroyTexture(NkTextureHandle &h) override;
			/// @brief Remplit le mip 0, couche 0, d'une texture 2D entière et attend la fin de la copie (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::WriteTexture
			bool WriteTexture(NkTextureHandle, const void *, uint32) override;
			/// @brief Remplit une boîte d'un mip et d'une couche d'une texture, et attend la fin de la copie (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::WriteTextureRegion
			bool WriteTextureRegion(NkTextureHandle, const void *, uint32, uint32, uint32, uint32, uint32, uint32,
									uint32, uint32, uint32) override;
			/// @brief Calcule tous les niveaux de mip d'une texture à partir du niveau 0, en attendant la fin (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::GenerateMipmaps
			bool GenerateMipmaps(NkTextureHandle, NkFilter) override;

			/// @brief Crée un échantillonneur (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateSampler
			NkSamplerHandle CreateSampler(const NkSamplerDesc &d) override;
			/// @brief Détruit un échantillonneur (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroySampler
			void DestroySampler(NkSamplerHandle &h) override;

			/// @brief Crée un nuanceur à partir de ses étapes (le dorsal lit la source ou le binaire qui le concerne)
			///        (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateShader
			NkShaderHandle CreateShader(const NkShaderDesc &d) override;
			/// @brief Détruit un nuanceur (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyShader
			void DestroyShader(NkShaderHandle &h) override;

			/// @brief Crée un pipeline graphique (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateGraphicsPipeline
			NkPipelineHandle CreateGraphicsPipeline(const NkGraphicsPipelineDesc &d) override;
			/// @brief Crée un pipeline de calcul (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateComputePipeline
			NkPipelineHandle CreateComputePipeline(const NkComputePipelineDesc &d) override;
			/// @brief Détruit un pipeline, graphique ou de calcul (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyPipeline
			void DestroyPipeline(NkPipelineHandle &h) override;

			/// @brief Crée une passe de rendu (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateRenderPass
			NkRenderPassHandle CreateRenderPass(const NkRenderPassDesc &d) override;
			/// @brief Détruit une passe de rendu (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyRenderPass
			void DestroyRenderPass(NkRenderPassHandle &h) override;
			/// @brief Crée un framebuffer qui relie une passe à des textures réelles (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateFramebuffer
			NkFramebufferHandle CreateFramebuffer(const NkFramebufferDesc &d) override;
			/// @brief Détruit un framebuffer (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyFramebuffer
			void DestroyFramebuffer(NkFramebufferHandle &h) override;

			/// @brief Donne le framebuffer de la chaîne d'échange pour l'image courante (fenêtre principale) (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::GetSwapchainFramebuffer
			NkFramebufferHandle GetSwapchainFramebuffer() const override {
				return mSwapchainFBs[mBackBufferIdx];
			}

			/// @brief Donne la passe de rendu de la chaîne d'échange (dorsal DirectX12).
			/// @copydetails NkIDevice::GetSwapchainRenderPass
			NkRenderPassHandle GetSwapchainRenderPass() const override {
				return mSwapchainRP;
			}

			/// @brief Cause A : renvoie le RP synthetise au CreateFramebuffer (formats RTV/DSV reels
			/// du FB) pour que les PSO offscreen ne tombent pas sur le fallback swapchain.
			NkRenderPassHandle GetFramebufferRenderPass(NkFramebufferHandle fb) const override;

			/// @brief Format REEL du backbuffer (cf. CreateSwapchain : B8G8R8A8_UNORM + RTV sans desc).
			/// Doit matcher, sinon les PSO des passes qui ecrivent le swapchain sont bakes en
			/// SRGB et D3D12 rejette le draw (#613 format mismatch).
			NkGPUFormat GetSwapchainFormat() const override {
				return NkGPUFormat::NK_GPUFormat_BGRA8_Unorm;
			}

			/// @brief Donne le format de profondeur de la chaîne d'échange (dorsal DirectX12).
			/// @copydetails NkIDevice::GetSwapchainDepthFormat
			NkGPUFormat GetSwapchainDepthFormat() const override {
				return NkGPUFormat::NK_GPUFormat_D32_Float;
			}

			/// @brief Donne la largeur de la chaîne d'échange (dorsal DirectX12).
			/// @copydetails NkIDevice::GetSwapchainWidth
			uint32 GetSwapchainWidth() const override {
				return mWidth;
			}

			/// @brief Donne la hauteur de la chaîne d'échange (dorsal DirectX12).
			/// @copydetails NkIDevice::GetSwapchainHeight
			uint32 GetSwapchainHeight() const override {
				return mHeight;
			}

			/// @brief Crée une disposition de jeu de descripteurs, partageable entre plusieurs jeux (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateDescriptorSetLayout
			NkDescSetHandle CreateDescriptorSetLayout(const NkDescriptorSetLayoutDesc &d) override;
			/// @brief Détruit une disposition de jeu de descripteurs (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyDescriptorSetLayout
			void DestroyDescriptorSetLayout(NkDescSetHandle &h) override;
			/// @brief Alloue un jeu de descripteurs d'après une disposition (dorsal DirectX12).
			/// @copydetails NkIDevice::AllocateDescriptorSet
			NkDescSetHandle AllocateDescriptorSet(NkDescSetHandle layoutHandle) override;
			/// @brief Libère un jeu de descripteurs (dorsal DirectX12).
			/// @copydetails NkIDevice::FreeDescriptorSet
			void FreeDescriptorSet(NkDescSetHandle &h) override;
			/// @brief Écrit des ressources dans des jeux de descripteurs (dorsal DirectX12).
			/// @copydetails NkIDevice::UpdateDescriptorSets
			void UpdateDescriptorSets(const NkDescriptorWrite *w, uint32 n) override;

			/// @brief Crée un tampon de commandes (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateCommandBuffer
			NkICommandBuffer *CreateCommandBuffer(NkCommandBufferType t) override;
			/// @brief Détruit un tampon de commandes (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyCommandBuffer
			void DestroyCommandBuffer(NkICommandBuffer *&cb) override;

			/// @brief Soumet des tampons de commandes à la file graphique (dorsal DirectX12).
			/// @copydetails NkIDevice::Submit
			void Submit(NkICommandBuffer *const *cbs, uint32 n, NkFenceHandle fence) override;
			/// @brief Soumet un tampon de commandes puis présente l'image de la chaîne d'échange (le cas courant)
			///        (dorsal DirectX12).
			/// @copydetails NkIDevice::SubmitAndPresent
			void SubmitAndPresent(NkICommandBuffer *cb) override;
			/// @brief Crée une barrière que le CPU peut attendre (dorsal DirectX12).
			/// @copydetails NkIDevice::CreateFence
			NkFenceHandle CreateFence(bool signaled) override;
			/// @brief Détruit une barrière (dorsal DirectX12).
			/// @copydetails NkIDevice::DestroyFence
			void DestroyFence(NkFenceHandle &h) override;
			/// @brief Attend qu'une barrière soit signalée (dorsal DirectX12).
			/// @copydetails NkIDevice::WaitFence
			bool WaitFence(NkFenceHandle f, uint64 to) override;
			/// @brief Dit, sans attendre, si une barrière est signalée (dorsal DirectX12).
			/// @copydetails NkIDevice::IsFenceSignaled
			bool IsFenceSignaled(NkFenceHandle f) override;
			/// @brief Remet une barrière à l'état non signalé (dorsal DirectX12).
			/// @copydetails NkIDevice::ResetFence
			void ResetFence(NkFenceHandle f) override;
			/// @brief Attend que le GPU ait fini tout le travail soumis ; coûteux, à réserver aux fermetures et
			///        rechargements (dorsal DirectX12).
			/// @copydetails NkIDevice::WaitIdle
			void WaitIdle() override;

			/// @brief Commence une image : attend que son emplacement dans l'anneau soit libre et acquiert l'image de
			///        la chaîne d'échange (dorsal DirectX12).
			/// @copydetails NkIDevice::BeginFrame
			bool BeginFrame(NkFrameContext &frame) override;
			/// @brief Termine l'image ouverte par BeginFrame et passe à l'emplacement suivant (dorsal DirectX12).
			/// @copydetails NkIDevice::EndFrame
			void EndFrame(NkFrameContext &frame) override;

			/// @brief Donne l'indice de l'image courante dans l'anneau des images en vol (dorsal DirectX12).
			/// @copydetails NkIDevice::GetFrameIndex
			uint32 GetFrameIndex() const override {
				return mFrameIndex;
			}

			/// @brief Donne le nombre d'images que le CPU peut préparer d'avance (dorsal DirectX12).
			/// @copydetails NkIDevice::GetMaxFramesInFlight
			uint32 GetMaxFramesInFlight() const override {
				return MAX_FRAMES;
			}

			/// @brief Donne le numéro global de l'image courante (dorsal DirectX12).
			/// @copydetails NkIDevice::GetFrameNumber
			uint64 GetFrameNumber() const override {
				return mFrameNumber;
			}

			/// @brief (15/12/2026, A3) LE CHRONO GPU DX12, le contrat de NkVulkanDevice : le tampon de commandes
			/// ecrit WriteTimestamp(2k) puis (2k + 1) ; GetTimestampResult(k) rend, en NANOSECONDES, le plus ancien
			/// resultat disponible du chrono k et le consomme. Un tas de requetes TIMESTAMP (une tranche par image en
			/// vol) ; chaque tampon de commandes RESOUT ses propres requetes a sa fermeture (ResolveQueryData vers un
			/// tampon de relecture) ; la tranche est lue dans BeginFrame, apres l'attente de la barriere de l'image
			/// (frequence de la file graphique). Rien n'est cree tant que personne ne mesure. Avant : aucun horodatage
			/// sous DX12.
			bool GetTimestampResult(uint32 index, uint64 &t0, uint64 &t1) override;

			/// @brief Donne la durée d'un tic d'horodatage GPU (dorsal DirectX12).
			/// @copydetails NkIDevice::GetTimestampPeriodNs
			float32 GetTimestampPeriodNs() override {
				return 1.f; // les resultats sont deja convertis en nanosecondes (GetTimestampFrequency)
			}

			/**
			 * @fn Dx12ChronoWrite
			 * @brief Écrit l'horodatage `idx` (chrono idx >> 1, début si pair, fin si impair) ; appelé par
			 *        NkDirectX12CommandBuffer::WriteTimestamp.
			 * @param cl La liste de commandes qui enregistre.
			 * @param idx L'indice de requête (2k ou 2k + 1).
			 * @param slice Reçoit la tranche (l'image en vol) où la requête est écrite.
			 * @return Vrai si la requête est écrite ; faux si le chrono est hors bornes ou refusé par la carte, si
			 *         cette demande vient de créer le tas de requêtes (la mesure commence aux images suivantes), si
			 *         la tranche n'est pas encore armée, ou pour un début en double et une fin sans début.
			 */
			bool Dx12ChronoWrite(ID3D12GraphicsCommandList *cl, uint32 idx, uint32 *slice);
			/**
			 * @fn Dx12ChronoResolve
			 * @brief Résout les requêtes écrites par un tampon de commandes ; appelé par NkDirectX12CommandBuffer::End.
			 * @param cl La liste de commandes, avant sa fermeture.
			 * @param slice La tranche rendue par Dx12ChronoWrite.
			 * @param mask Les requêtes écrites (128 bits, deux mots de 64).
			 */
			void Dx12ChronoResolve(ID3D12GraphicsCommandList *cl, uint32 slice, const uint64 mask[2]);

			/// @brief Adapte la chaîne d'échange à une nouvelle taille de fenêtre (dorsal DirectX12).
			/// @copydetails NkIDevice::OnResize
			void OnResize(uint32 w, uint32 h) override;

			/// @brief Donne l'objet natif du périphérique (VkDevice, ID3D12Device*...), pour l'interopérabilité (dorsal
			///        DirectX12).
			/// @copydetails NkIDevice::GetNativeDevice
			void *GetNativeDevice() const override {
				return mDevice.Get();
			}

			/// @brief Donne la file de commandes native (VkQueue, ID3D12CommandQueue*...) (dorsal DirectX12).
			/// @copydetails NkIDevice::GetNativeCommandQueue
			void *GetNativeCommandQueue() const override {
				return mGraphicsQueue.Get();
			}

			// ── Accès interne pour NkDirectX12CommandBuffer ──────────────────────────────
			/**
			 * @fn Dev
			 * @brief Le périphérique D3D12 natif (non possédé par l'appelant).
			 * @return ID3D12Device, nul avant Initialize.
			 */
			ID3D12Device *Dev() const {
				return mDevice.Get();
			}

			/**
			 * @fn Queue
			 * @brief La file graphique native (non possédée).
			 * @return ID3D12CommandQueue, nulle avant Initialize.
			 */
			ID3D12CommandQueue *Queue() const {
				return mGraphicsQueue.Get();
			}

			/**
			 * @fn FrameAlloc
			 * @brief L'allocateur de commandes de l'image en vol courante.
			 * @return L'allocateur de mFrameData[mFrameIndex].
			 */
			ID3D12CommandAllocator *FrameAlloc() const {
				return mFrameData[mFrameIndex].allocator.Get();
			}

			/**
			 * @fn GetDX12Buffer
			 * @brief La ressource D3D12 d'un tampon.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return La ressource (non possédée), nullptr si l'identifiant est inconnu.
			 */
			ID3D12Resource *GetDX12Buffer(uint64 id) const;
			/**
			 * @fn GetDX12Texture
			 * @brief La ressource D3D12 d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return La ressource (non possédée), nullptr si l'identifiant est inconnu.
			 */
			ID3D12Resource *GetDX12Texture(uint64 id) const;
			/**
			 * @fn GetTextureDXGIFormat
			 * @brief Le format DXGI d'une texture.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return Son format ; DXGI_FORMAT_R8G8B8A8_UNORM si l'identifiant est inconnu.
			 */
			DXGI_FORMAT GetTextureDXGIFormat(uint64 id) const;
			/**
			 * @fn GetBufferGPUAddr
			 * @brief L'adresse GPU virtuelle d'un tampon.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return L'adresse, 0 si l'identifiant est inconnu.
			 */
			D3D12_GPU_VIRTUAL_ADDRESS GetBufferGPUAddr(uint64 id) const;
			/**
			 * @fn GetBufferCbvIndex
			 * @brief L'indice de la vue CBV d'un tampon dans le tas STAGING.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return L'indice, UINT_MAX si le tampon ou sa vue n'existe pas.
			 */
			UINT GetBufferCbvIndex(uint64 id) const;
			/**
			 * @fn GetBufferSrvIndex
			 * @brief L'indice de la vue SRV d'un tampon dans le tas STAGING.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return L'indice, UINT_MAX si le tampon ou sa vue n'existe pas.
			 */
			UINT GetBufferSrvIndex(uint64 id) const;
			/**
			 * @fn GetBufferUavIndex
			 * @brief L'indice de la vue UAV d'un tampon dans le tas STAGING.
			 * @param id L'identifiant du NkBufferHandle.
			 * @return L'indice, UINT_MAX si le tampon ou sa vue n'existe pas.
			 */
			UINT GetBufferUavIndex(uint64 id) const;
			/**
			 * @fn GetTextureSrvIndex
			 * @brief L'indice de la vue SRV d'une texture dans le tas STAGING.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return L'indice, UINT_MAX si la texture ou sa vue n'existe pas.
			 */
			UINT GetTextureSrvIndex(uint64 id) const;
			/**
			 * @fn GetTextureUavIndex
			 * @brief L'indice de la vue UAV d'une texture dans le tas STAGING.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return L'indice, UINT_MAX si la texture ou sa vue n'existe pas.
			 */
			UINT GetTextureUavIndex(uint64 id) const;
			/**
			 * @fn GetSamplerHeapIndex
			 * @brief L'indice d'un échantillonneur dans le tas STAGING des échantillonneurs.
			 * @param id L'identifiant du NkSamplerHandle.
			 * @return L'indice, UINT_MAX si l'identifiant est inconnu.
			 */
			UINT GetSamplerHeapIndex(uint64 id) const;
			/**
			 * @fn IsSwapchainTexture
			 * @brief Dit si une texture est une image de la chaîne de présentation.
			 * @param id L'identifiant du NkTextureHandle.
			 * @return Vrai pour une image de la chaîne ; faux sinon, et si l'identifiant est inconnu.
			 */
			bool IsSwapchainTexture(uint64 id) const;

			// (02/12/2026) LES LIAISONS ORPHELINES (NkOrphanBindings.h) : l'indice d'un objet vivant, sinon
			// (objet detruit encore lie) le descripteur NUL, compte et journalise. Avant : UINT_MAX, non copie, et le
			// bloc de l'anneau gardait le descripteur PERIME d'une ressource liberee.
			/**
			 * @fn SrvBoundTexture
			 * @brief L'indice SRV d'une texture à copier dans l'anneau, même si elle a été détruite entre-temps.
			 * @param id L'identifiant de la texture liée.
			 * @return L'indice de la vue si la texture vit ; sinon l'indice du descripteur NUL, et la liaison
			 *         orpheline est comptée et journalisée (NkOrphanBindings.h).
			 */
			UINT SrvBoundTexture(uint64 id);
			/**
			 * @fn UavBoundTexture
			 * @brief L'indice UAV d'une texture liée, ou le descripteur NUL si elle est détruite (voir
			 * SrvBoundTexture).
			 * @param id L'identifiant de la texture liée.
			 * @return L'indice de la vue, ou celui du descripteur nul (liaison orpheline comptée et journalisée).
			 */
			UINT UavBoundTexture(uint64 id);
			/**
			 * @fn CbvBoundBuffer
			 * @brief L'indice CBV d'un tampon lié, ou le CBV par défaut s'il est détruit (voir SrvBoundTexture).
			 * @param id L'identifiant du tampon lié.
			 * @return L'indice de la vue, ou celui du remplaçant (liaison orpheline comptée et journalisée).
			 */
			UINT CbvBoundBuffer(uint64 id);
			/**
			 * @fn SrvBoundBuffer
			 * @brief L'indice SRV d'un tampon lié, ou le descripteur NUL s'il est détruit (voir SrvBoundTexture).
			 * @param id L'identifiant du tampon lié.
			 * @return L'indice de la vue, ou celui du descripteur nul (liaison orpheline comptée et journalisée).
			 */
			UINT SrvBoundBuffer(uint64 id);
			/**
			 * @fn UavBoundBuffer
			 * @brief L'indice UAV d'un tampon lié, ou le descripteur NUL s'il est détruit (voir SrvBoundTexture).
			 * @param id L'identifiant du tampon lié.
			 * @return L'indice de la vue, ou celui du descripteur nul (liaison orpheline comptée et journalisée).
			 */
			UINT UavBoundBuffer(uint64 id);
			/**
			 * @fn FramebufferUsable
			 * @brief Dit si un framebuffer peut servir à une passe.
			 * @param fbId L'identifiant du framebuffer.
			 * @return Faux si le framebuffer est inconnu ou si une de ses cibles couleur est détruite (la passe est
			 *         alors refusée) ; toujours vrai sous la contre-épreuve NkRhiBindingMutation.
			 */
			bool FramebufferUsable(uint64 fbId);

			/**
			 * @fn OrphanBindings
			 * @brief Le nombre de liaisons orphelines vues depuis la création.
			 * @return Le compteur, jamais remis à zéro.
			 */
			uint64 OrphanBindings() const {
				return mOrphanBindings;
			}

			/**
			 * @fn LiveObjects
			 * @brief Le nombre d'objets vivants, pour les bancs de fuite.
			 * @return Textures + tampons + échantillonneurs + pipelines + jeux + framebuffers.
			 */
			uint64 LiveObjects() const {
				return (uint64)mTextures.Size() + (uint64)mBuffers.Size() + (uint64)mSamplers.Size() +
					   (uint64)mPipelines.Size() + (uint64)mDescSets.Size() + (uint64)mFramebuffers.Size();
			}

			/**
			 * @fn CheckRemoval
			 * @brief Le retour lu, jamais ignoré : un HRESULT d'échec ou un retrait devient l'erreur nommée de
			 *        NkIDevice (la première est gardée et journalisée).
			 * @param ou Le nom de l'appel vérifié (texte journalisé).
			 * @param hr Le retour de l'appel ; DXGI_STATUS_OCCLUDED et DXGI_ERROR_WAS_STILL_DRAWING ne sont pas des
			 * erreurs.
			 */
			void CheckRemoval(const char *ou, HRESULT hr);

			/**
			 * @fn ClearSlotCPU
			 * @brief (02/12/2026) Un emplacement de la réserve CPU (non visible des nuanceurs) gardé pour
			 *        ClearBuffer : ClearUnorderedAccessViewUint y lit la vue à l'enregistrement.
			 * @return Le descripteur CPU, réservé au premier appel ; réserve pleine (un emplacement déjà pris serait
			 *         écrasé) : ptr 0, et ClearBuffer refuse.
			 */
			D3D12_CPU_DESCRIPTOR_HANDLE ClearSlotCPU() {
				if (mClearIdx == UINT_MAX) {
					if (mCbvSrvUavHeap.allocated >= mCbvSrvUavHeap.capacity) {
						D3D12_CPU_DESCRIPTOR_HANDLE isNull{};
						return isNull;
					}
					mClearIdx = mCbvSrvUavHeap.IndexOf(mCbvSrvUavHeap.AllocCPU());
				}
				return mCbvSrvUavHeap.CPUFrom(mClearIdx);
			}

			/**
			 * @fn BenchSimulateReadback
			 * @brief Le banc des erreurs : le MÊME chemin que Submit et Present, sans rien soumettre.
			 * @param ou Le nom de l'appel simulé.
			 * @param hr Le retour simulé, passé à CheckRemoval.
			 */
			void BenchSimulateReadback(const char *ou, HRESULT hr) {
				CheckRemoval(ou, hr);
			}

			/**
			 * @fn GetPipeline
			 * @brief L'état interne d'un pipeline.
			 * @param id L'identifiant du NkPipelineHandle.
			 * @return Un pointeur dans la table du périphérique (invalidé par une création ou une destruction), nullptr
			 *         si l'identifiant est inconnu.
			 */
			const NkDX12Pipeline *GetPipeline(uint64 id) const;
			/**
			 * @fn GetDescSet
			 * @brief L'état interne d'un jeu de descripteurs.
			 * @param id L'identifiant du NkDescSetHandle.
			 * @return Un pointeur dans la table du périphérique, nullptr si l'identifiant est inconnu.
			 */
			const NkDX12DescSet *GetDescSet(uint64 id) const;
			/**
			 * @fn GetFBO
			 * @brief L'état interne d'un framebuffer.
			 * @param id L'identifiant du NkFramebufferHandle.
			 * @return Un pointeur dans la table du périphérique, nullptr si l'identifiant est inconnu.
			 */
			const NkDX12Framebuffer *GetFBO(uint64 id) const;

			// ── Fix #613 : résolution PSO ↔ render pass actif (par formats RTV/DSV) ──────
			// Appelé par NkDirectX12CommandBuffer::BindGraphicsPipeline avec le RP de la passe
			// courante (le renderPassHandle du framebuffer lié). Retourne le PSO de CE pipeline
			// dont les formats RTV/DSV matchent ce RP : en réutilisant le PSO de base s'il
			// correspond déjà, sinon en construisant/cachant une variante. Ne touche PAS la
			// root sig / topology / strides (identiques pour toutes les variantes).
			// Retourne nullptr si le pipeline est invalide ou compute.
			/**
			 * @fn ResolvePipelineForRenderPass
			 * @brief Le PSO d'un pipeline qui convient aux formats RTV/DSV d'une passe ; appelé par
			 *        NkDirectX12CommandBuffer::BindGraphicsPipeline.
			 * @param pipelineId L'identifiant du pipeline graphique.
			 * @param rp La passe courante (celle du framebuffer lié).
			 * @return Le PSO de base s'il convient, sinon une variante construite puis gardée ; nullptr si le
			 *         pipeline est inconnu ou de calcul.
			 * @note La signature racine, la topologie et les pas de sommets ne changent pas d'une variante à l'autre.
			 */
			ID3D12PipelineState *ResolvePipelineForRenderPass(uint64 pipelineId, NkRenderPassHandle rp);

			/**
			 * @fn RtvHeap
			 * @brief Le tas des vues de cibles de rendu (RTV).
			 * @return Une référence vers le tas du périphérique.
			 */
			NkDX12DescHeap &RtvHeap() {
				return mRtvHeap;
			}

			/**
			 * @fn DsvHeap
			 * @brief Le tas des vues de profondeur (DSV).
			 * @return Une référence vers le tas du périphérique.
			 */
			NkDX12DescHeap &DsvHeap() {
				return mDsvHeap;
			}

			/**
			 * @fn CbvSrvUavHeap
			 * @brief Le tas STAGING (CPU) des vues CBV/SRV/UAV, source des copies.
			 * @return Une référence vers ce tas.
			 */
			NkDX12DescHeap &CbvSrvUavHeap() {
				return mCbvSrvUavHeap;
			} // STAGING (CPU) : source des copies

			/**
			 * @fn SamplerHeap
			 * @brief Le tas STAGING (CPU) des échantillonneurs.
			 * @return Une référence vers ce tas.
			 */
			NkDX12DescHeap &SamplerHeap() {
				return mSamplerHeap;
			} // STAGING (CPU)

			/**
			 * @fn CbvSrvUavRing
			 * @brief L'anneau CBV/SRV/UAV visible des nuanceurs, destination des copies.
			 * @return Une référence vers l'anneau.
			 */
			NkDX12DescHeap &CbvSrvUavRing() {
				return mCbvSrvUavRing;
			} // shader-visible : destination/draw

			/**
			 * @fn SamplerRing
			 * @brief L'anneau des échantillonneurs visible des nuanceurs.
			 * @return Une référence vers l'anneau.
			 */
			NkDX12DescHeap &SamplerRing() {
				return mSamplerRing;
			} // shader-visible

			// Ring de descripteurs shader-visible (1 région par frame, reset à BeginFrame).
			// AllocCbvSrvUavRing/AllocSamplerRing : réservent un bloc CONTIGU dans la région
			// courante et renvoient l'index de base (UINT_MAX si plus de place).
			/**
			 * @fn ResetDescriptorRingForFrame
			 * @brief Remet les têtes des deux anneaux à zéro au début d'une image.
			 * @param frameIdx Inutilisé : la présentation étant sérialisée, tout l'anneau est repris à chaque image.
			 */
			void ResetDescriptorRingForFrame(uint32 frameIdx);
			/**
			 * @fn AllocCbvSrvUavRing
			 * @brief Réserve un bloc CONTIGU de `count` descripteurs dans l'anneau CBV/SRV/UAV.
			 * @param count Le nombre de descripteurs (NkDX12RootLayout::BLOCK_CBV_SRV_UAV par dessin).
			 * @return L'indice de base du bloc, UINT_MAX si l'anneau n'a plus la place.
			 */
			UINT AllocCbvSrvUavRing(UINT count);
			/**
			 * @fn AllocSamplerRing
			 * @brief Réserve un bloc CONTIGU de `count` descripteurs dans l'anneau des échantillonneurs.
			 * @param count Le nombre de descripteurs (NkDX12RootLayout::BLOCK_SAMPLER par dessin).
			 * @return L'indice de base du bloc, UINT_MAX si l'anneau n'a plus la place.
			 */
			UINT AllocSamplerRing(UINT count);
			// Copie 1 descripteur du STAGING (CPU) vers le RING shader-visible (no-op si idx invalide).
			/**
			 * @fn CopyCbvSrvUavToRing
			 * @brief Copie un descripteur CBV/SRV/UAV du tas STAGING vers l'anneau.
			 * @param destRingIdx L'emplacement d'arrivée dans l'anneau.
			 * @param srcStagingIdx L'emplacement de départ dans le tas STAGING.
			 * @note Ne fait rien si l'un des deux indices vaut UINT_MAX ou si l'anneau n'existe pas ; aucune autre
			 *       borne n'est vérifiée.
			 */
			void CopyCbvSrvUavToRing(UINT destRingIdx, UINT srcStagingIdx);
			/**
			 * @fn CopySamplerToRing
			 * @brief Copie un descripteur d'échantillonneur du tas STAGING vers l'anneau.
			 * @param destRingIdx L'emplacement d'arrivée dans l'anneau.
			 * @param srcStagingIdx L'emplacement de départ dans le tas STAGING.
			 * @note Ne fait rien si l'un des deux indices vaut UINT_MAX ou si l'anneau n'existe pas ; aucune autre
			 *       borne n'est vérifiée.
			 */
			void CopySamplerToRing(UINT destRingIdx, UINT srcStagingIdx);
			/**
			 * @fn FillRingBlockDefaults
			 * @brief Remplit un bloc de dessin avec des descripteurs valides par défaut, avant les vraies liaisons.
			 * @param csuBase La base du bloc CBV/SRV/UAV : CBV par défaut, SRV et UAV nuls (UINT_MAX : sauté).
			 * @param sampBase La base du bloc des échantillonneurs : l'échantillonneur par défaut (UINT_MAX : sauté).
			 */
			void FillRingBlockDefaults(UINT csuBase, UINT sampBase); // remplit un bloc avec les défauts valides

			/**
			 * @fn GetRTV
			 * @brief Le descripteur CPU d'une vue RTV.
			 * @param idx L'indice dans le tas RTV ; aucune borne vérifiée.
			 * @return cpuBase + idx * incrementSize du tas RTV.
			 */
			D3D12_CPU_DESCRIPTOR_HANDLE GetRTV(UINT idx) const;
			/**
			 * @fn GetDSV
			 * @brief Le descripteur CPU d'une vue DSV.
			 * @param idx L'indice dans le tas DSV ; aucune borne vérifiée.
			 * @return cpuBase + idx * incrementSize du tas DSV.
			 */
			D3D12_CPU_DESCRIPTOR_HANDLE GetDSV(UINT idx) const;
			/**
			 * @fn TransitionResource
			 * @brief Enregistre une barrière de transition sur toute la ressource.
			 * @param cmd La liste de commandes.
			 * @param res La ressource.
			 * @param from L'état actuel.
			 * @param to L'état voulu ; rien n'est enregistré si from == to.
			 * @note N'actualise aucun état suivi : pour une texture du périphérique, préférer TransitionTextureState.
			 */
			void TransitionResource(ID3D12GraphicsCommandList *cmd, ID3D12Resource *res, D3D12_RESOURCE_STATES from,
									D3D12_RESOURCE_STATES to);
			/**
			 * @fn TransitionTextureState
			 * @brief Fait passer une texture du périphérique dans l'état `to`, depuis son état suivi, et le note.
			 * @param cmd La liste de commandes (nulle : rien n'est fait).
			 * @param textureId L'identifiant de la texture (inconnu : rien n'est fait).
			 * @param to L'état voulu.
			 */
			void TransitionTextureState(ID3D12GraphicsCommandList *cmd, uint64 textureId, D3D12_RESOURCE_STATES to);

			// Execute one-shot (pour uploads)
			/**
			 * @fn ExecuteOneShot
			 * @brief Enregistre des commandes ponctuelles (envois de données) et attend leur fin.
			 * @param fn Reçoit une liste de commandes ouverte et y enregistre.
			 * @note Crée un allocateur et une liste, ferme, exécute sur la file graphique, puis bloque le fil appelant
			 *       jusqu'à la fin sur une barrière neuve.
			 */
			void ExecuteOneShot(NkFunction<void(ID3D12GraphicsCommandList *)> fn);

			// DIAGNOSTIC (gate env NK_DX12_READBACK) : copie le pixel central du backbuffer
			// courant dans un staging READBACK et logue sa valeur BGRA. No-op si la variable
			// d'environnement NK_DX12_READBACK n'est pas définie. Appelé juste avant Present.
			/**
			 * @fn ReadbackBackbufferCenterDiag
			 * @brief Diagnostic : journalise la valeur BGRA du pixel central de l'image de présentation courante.
			 * @note Ne fait rien si la variable d'environnement NK_DX12_READBACK est absente ou vaut 0 (lue une fois).
			 *       Au niveau 2, une seule fois à l'image 3, lit aussi le centre de toutes les cibles hors écran et
			 *       les grilles HDR et de profondeur. Appelé juste avant Present.
			 */
			void ReadbackBackbufferCenterDiag();
			// DIAGNOSTIC (NK_DX12_READBACK>=2) : grille 16x16 sur le HDR RT plein écran.
			/**
			 * @fn ReadbackHDRGridDiag
			 * @brief Diagnostic : journalise une grille 16 x 16 de la cible HDR plein écran (RGBA16F) ; appelé par
			 *        ReadbackBackbufferCenterDiag au niveau 2.
			 * @param res La cible lue (nulle : rien n'est fait).
			 * @param prev Son état avant la lecture.
			 * @param tw Sa largeur en pixels.
			 * @param th Sa hauteur en pixels.
			 */
			void ReadbackHDRGridDiag(ID3D12Resource *res, D3D12_RESOURCE_STATES prev, uint32 tw, uint32 th);
			// DIAGNOSTIC (NK_DX12_READBACK>=2) : grille de profondeur sur l'atlas d'ombre.
			/**
			 * @fn ReadbackDepthGridDiag
			 * @brief Diagnostic : journalise une grille de profondeurs (R32_FLOAT) de l'atlas d'ombre ; appelé par
			 *        ReadbackBackbufferCenterDiag au niveau 2.
			 * @param res La texture de profondeur lue (nulle : rien n'est fait).
			 * @param prev Son état avant la lecture.
			 * @param tw Sa largeur en pixels.
			 * @param th Sa hauteur en pixels.
			 * @param tid Son identifiant de texture (pour le journal).
			 */
			void ReadbackDepthGridDiag(ID3D12Resource *res, D3D12_RESOURCE_STATES prev, uint32 tw, uint32 th,
									   uint64 tid);
			// DIAGNOSTIC : lit n floats depuis la donnée mappée d'un buffer UPLOAD (UBO). false si
			// buffer introuvable / non mappé. Utilisé pour vérifier que la matrice caméra est non-nulle.
			/**
			 * @fn PeekBufferFloats
			 * @brief Diagnostic : copie `n` flottants depuis la mémoire projetée d'un tampon UPLOAD.
			 * @param bufId L'identifiant du tampon.
			 * @param out Reçoit les `n` flottants.
			 * @param n Le nombre de flottants.
			 * @param floatOffset Le décalage de départ, en flottants.
			 * @return Faux si le tampon est inconnu, non projeté, ou si la lecture dépasse sa taille.
			 */
			bool PeekBufferFloats(uint64 bufId, float *out, uint32 n, uint32 floatOffset = 0) const;

		private:
			// ── Fix #613 : helpers PSO graphics paramétrés par formats RTV/DSV ──────────
			// BuildGraphicsPSO construit un ID3D12PipelineState à partir du desc + d'un set
			// explicite de formats (numRT, RTVFormats[8], dsvFormat). Utilisé à la fois par
			// CreateGraphicsPipeline (PSO de base) et ResolvePipelineForRenderPass (variantes).
			ComPtr<ID3D12PipelineState> BuildGraphicsPSO(const NkGraphicsPipelineDesc &d, ID3D12RootSignature *rootSig,
														 UINT numRT, const DXGI_FORMAT *rtvFormats,
														 DXGI_FORMAT dsvFormat);
			// RenderPassFormats : extrait (numRT, RTVFormats[8], dsvFormat) d'un RP enregistré.
			// rp invalide -> formats swapchain par défaut (1×B8G8R8A8_UNORM + D32_FLOAT).
			void RenderPassFormats(NkRenderPassHandle rp, UINT &numRT, DXGI_FORMAT rtvFormats[8],
								   DXGI_FORMAT &dsvFormat) const;
			// FmtSignature : hash compact des formats (pour clé de cache des variantes).
			static uint64 FmtSignature(UINT numRT, const DXGI_FORMAT *rtvFormats, DXGI_FORMAT dsvFormat);

			void CreateSwapchain(uint32 w, uint32 h);
			void DestroySwapchain();
			void ResizeSwapchain(uint32 w, uint32 h);
			void QueryCaps();
			void InitDescriptorHeaps();
			ComPtr<ID3D12RootSignature> CreateDefaultRootSignature(bool compute);

			static DXGI_FORMAT ToDXGIFormat(NkGPUFormat f);
			static DXGI_FORMAT ToDXGIVertexFormat(NkVertexFormat f);
			static D3D12_COMPARISON_FUNC ToDX12Compare(NkCompareOp op);
			static D3D12_BLEND ToDX12Blend(NkBlendFactor f);
			static D3D12_BLEND_OP ToDX12BlendOp(NkBlendOp op);
			static D3D12_STENCIL_OP ToDX12StencilOp(NkStencilOp op);
			static D3D12_PRIMITIVE_TOPOLOGY ToDX12Topology(NkPrimitiveTopology t);
			static D3D12_PRIMITIVE_TOPOLOGY_TYPE ToDX12TopologyType(NkPrimitiveTopology t);
			static D3D12_FILTER ToDX12Filter(NkFilter mag, NkFilter min, NkMipFilter mip, bool cmp);
			static D3D12_TEXTURE_ADDRESS_MODE ToDX12Address(NkAddressMode a);
			static D3D12_RESOURCE_STATES ToDX12State(NkResourceState s);

			uint64 NextId() {
				return ++mNextId;
			}

			NkAtomic<uint64> mNextId{0};

			ComPtr<ID3D12Device> mDevice;
			ComPtr<ID3D12CommandQueue> mGraphicsQueue;
			ComPtr<ID3D12CommandQueue> mComputeQueue;
			ComPtr<IDXGISwapChain4> mSwapchain;
			ComPtr<IDXGIFactory6> mFactory;

			// Debug InfoQueue : routage validation -> NkLog.
			// mInfoQueue1 = callback live (Win10 2004+ / SDK Agility). mInfoQueue = polling fallback.
			ComPtr<struct ID3D12InfoQueue> mInfoQueue;
			ComPtr<struct ID3D12InfoQueue1> mInfoQueue1;
			DWORD mInfoQueueCookie = 0;

			// Descriptor heaps. mCbvSrvUavHeap/mSamplerHeap = STAGING (CPU, non shader-visible) :
			// les descripteurs persistants (SRV/CBV/UAV/sampler) y sont créés. mCbvSrvUavRing/
			// mSamplerRing = shader-visible, divisés en MAX_FRAMES régions ; par draw on copie les
			// descripteurs bindés depuis le staging vers une région contiguë du ring.
			NkDX12DescHeap mRtvHeap;
			NkDX12DescHeap mDsvHeap;
			NkDX12DescHeap mCbvSrvUavHeap; // staging
			NkDX12DescHeap mSamplerHeap;   // staging
			NkDX12DescHeap mCbvSrvUavRing; // shader-visible (ring linéaire, reset/frame)
			UINT mClearIdx = UINT_MAX;	   // l'emplacement CPU de ClearBuffer (ClearSlotCPU)
			NkDX12DescHeap mSamplerRing;   // shader-visible (ring linéaire, reset/frame)
			// Tête linéaire remise à 0 à chaque frame. Sûr car le présent est SÉRIALISÉ
			// (SubmitAndPresent attend la fence → GPU idle entre frames). Si on pipeline les
			// frames plus tard, repasser à des régions par frame.
			UINT mCbvSrvUavRingHead = 0;
			UINT mSamplerRingHead = 0;
			// Descripteurs DÉFAUT (staging) pour remplir les slots NON bindés d'un bloc de ring :
			// sans ça, un shader accédant à un registre déclaré-mais-non-bindé lit un descripteur
			// GARBAGE → le GPU déréférence de la mémoire invalide → HANG (DXGI_ERROR_DEVICE_HUNG).
			// SRV/UAV = descripteurs NULL (lecture = 0), CBV = petit buffer dummy, sampler = défaut.
			UINT mNullSrvIdx = UINT_MAX, mNullUavIdx = UINT_MAX, mDefaultCbvIdx = UINT_MAX,
				 mDefaultSamplerIdx = UINT_MAX;
			// (02/12/2026) les liaisons orphelines
			UINT OrphanBinding(const char *what, uint64 id, UINT isNull);
			uint64 mOrphanBindings = 0;
			ComPtr<ID3D12Resource> mDummyCbvBuffer;
			void InitNullDescriptors();
			void LogDREDOutput(); // dump les auto-breadcrumbs + page fault sur device removed
			bool mDredLogged = false;

			// Swapchain
			NkVector<NkFramebufferHandle> mSwapchainFBs;
			NkRenderPassHandle mSwapchainRP;
			UINT mBackBufferIdx = 0;
			uint64 mDepthTexId = 0;

			// Frame data
			static constexpr uint32 MAX_FRAMES = 3;
			NkDX12FrameData mFrameData[MAX_FRAMES];
			uint32 mFrameIndex = 0;
			uint64 mFrameNumber = 0;
			UINT64 mFenceValue = 0;

			// (15/12/2026, A3) le chrono GPU : une tranche de requetes par image en vol
			static constexpr uint32 kNkDx12Chronos = 64;   ///< chronos (2 requetes chacun) par tranche
			static constexpr uint32 kNkDx12ChronoRing = 8; ///< resultats gardes par chrono entre deux lectures
			ComPtr<ID3D12QueryHeap> mChronoHeap;
			ComPtr<ID3D12Resource> mChronoReadback; ///< MAX_FRAMES x 128 x 8 octets, tas READBACK
			bool mChronoRefuse = false;
			float64 mChronoNsParTic = 1.0;
			bool mChronoArmed[MAX_FRAMES] = {};									 ///< tranche ouverte dans cette image
			uint64 mChronoBegins[MAX_FRAMES] = {}, mChronoEnds[MAX_FRAMES] = {}; ///< requetes ecrites, par tranche
			uint64 mChronoResolved[MAX_FRAMES][2] = {};							 ///< requetes resolues, par tranche
			uint64 mChronoRes[kNkDx12Chronos][kNkDx12ChronoRing][2] = {};
			uint32 mChronoResN[kNkDx12Chronos] = {}, mChronoResLu[kNkDx12Chronos] = {};
			void ChronoCollect(uint32 slice);

			// Resources
			NkUnorderedMap<uint64, NkDX12Buffer> mBuffers;
			NkUnorderedMap<uint64, NkDX12Texture> mTextures;
			NkUnorderedMap<uint64, NkDX12Sampler> mSamplers;
			NkUnorderedMap<uint64, NkDX12Shader> mShaders;
			NkUnorderedMap<uint64, NkDX12Pipeline> mPipelines;
			NkUnorderedMap<uint64, NkDX12RenderPass> mRenderPasses;
			NkUnorderedMap<uint64, NkDX12Framebuffer> mFramebuffers;
			NkUnorderedMap<uint64, NkDX12DescSetLayout> mDescLayouts;
			NkUnorderedMap<uint64, NkDX12DescSet> mDescSets;

			struct DX12Fence {
					ComPtr<ID3D12Fence> fence;
					UINT64 value = 0;
					HANDLE event = nullptr;
			};

			NkUnorderedMap<uint64, DX12Fence> mFences;

			// ── Destruction différée (fix DEVICE REMOVED 0x887A0001, 2026-07-22) ──
			// Un PSO/root sig/resource détruit par l'appelant peut être référencé
			// par la command list de la frame COURANTE (recréation de pipeline en
			// plein enregistrement : grille/debug quand le render pass cible change
			// entre passe miroir et passe principale) ou d'une frame en vol. Le
			// release immédiat déclenchait « PipelineState deleted prior to
			// executing the command list » (validation msg 921) → DEVICE REMOVED
			// INVALID_CALL (cause racine du crash DX12 headless, diag debug layer).
			// Chaque objet est daté avec la fence de FIN de frame courante
			// (mFenceValue+1) et release seulement une fois cette valeur complétée.
			struct NkDeferredRelease {
					ComPtr<IUnknown> obj;
					UINT64 fenceValue = 0;
			};

			NkVector<NkDeferredRelease> mDeferredReleases;
			void DeferRelease(const ComPtr<IUnknown> &obj);
			void DrainDeferredReleases(UINT64 completedFence);

			// Mutex RÉCURSIF : certaines méthodes verrouillées appellent d'autres méthodes
			// verrouillées sur le même thread (ex. CreateTexture → CreateBuffer pour le
			// staging) : un mutex non-récursif provoquerait un auto-deadlock.
			mutable threading::NkRecursiveMutex mMutex;
			NkDeviceInitInfo mInit{};
			NkDeviceCaps mCaps{};
			bool mIsValid = false;
			uint32 mWidth = 0, mHeight = 0;
			HWND mHwnd = nullptr;
			bool mVsync = true;
			bool mAllowTearing = true;
			bool mTearingSupported = false;
			bool mEnableComputeQueue = true;
			uint32 mSwapchainBufferCount = MAX_FRAMES;
			uint32 mRtvHeapCapacity = 256;
			uint32 mDsvHeapCapacity = 64;
			uint32 mSrvHeapCapacity = 1024;
			uint32 mSamplerHeapCapacity = 64;
	};

} // namespace nkentseu
#endif // NK_RHI_DX12_ENABLED

#endif // __NKENTSEU_NKRHI_NKDIRECTX12DEVICE_H__
