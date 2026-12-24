#pragma once
// =============================================================================
// NkIComputeContext.h — Interface abstraite Compute (GPGPU)
//
// Deux modes d'utilisation :
//   A) Via le contexte graphique existant (partagé device/queue) :
//         auto compute = NkComputeFromGraphics(graphicsCtx);
//      → Vulkan  : compute queue dédiée si dispo, sinon graphics queue
//      → DX11    : même device, ID3D11ComputeShader
//      → DX12    : même device, D3D12_COMMAND_LIST_TYPE_COMPUTE
//      → OpenGL  : même contexte, glDispatchCompute (GL 4.3+)
//      → Metal   : même device, MTLComputeCommandEncoder
//
//   B) Standalone (sans rendu) :
//         auto compute = NkContextFactory::CreateCompute(desc);
//      → Utile pour GPGPU pur : ML inference, simulation, physique, etc.
//      → Pas de swapchain/surface nécessaire
//
// Backends :
//   Vulkan  ✓ queue COMPUTE_BIT dédiée
//   DX11    ✓ CS_5_0 compute shaders
//   DX12    ✓ CommandQueue COMPUTE
//   OpenGL  ✓ glDispatchCompute (GL 4.3+)
//   Metal   ✓ MTLComputeCommandEncoder
//   Software ✓ fallback CPU (pipeline sans GPU, activable par backend software)
// =============================================================================
#include "NKCanvas/Core/NkGraphicsApi.h"
#include "NKMemory/NkUniquePtr.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && defined(MemoryBarrier)
#undef MemoryBarrier
#endif

namespace nkentseu {

	// -----------------------------------------------------------------------
	// Descripteurs
	// -----------------------------------------------------------------------
	/**
	 * @brief À ÉCRIRE
	 */
	struct NkComputeBufferDesc {
			uint64 sizeBytes = 0;
			bool cpuReadable = false; // Readback GPU→CPU
			bool cpuWritable = true;  // Upload CPU→GPU
			bool atomics = false;	  // Accès atomique (UAV / SSBO)
			const void *initialData = nullptr;
	};

	// Handles opaques (pas de templates pour rester compatible C linkage)
	/**
	 * @brief À ÉCRIRE
	 */
	struct NkComputeBuffer {
			void *handle = nullptr;
			uint64 sizeBytes = 0;
			bool valid = false;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkComputeShader {
			void *handle = nullptr;
			bool valid = false;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	struct NkComputePipeline {
			void *handle = nullptr;
			bool valid = false;
	};

	// -----------------------------------------------------------------------
	// NkIComputeContext
	// -----------------------------------------------------------------------
	/**
	 * @brief À ÉCRIRE
	 */
	class NkIComputeContext {
		public:
			virtual ~NkIComputeContext() = default;

			// Cycle de vie
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool IsValid() const = 0;
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void Shutdown() = 0;

			// --- Buffers ---
			/**
			 * @brief À ÉCRIRE
			 * @param desc À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkComputeBuffer CreateBuffer(const NkComputeBufferDesc &desc) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param buf À ÉCRIRE
			 */
			virtual void DestroyBuffer(NkComputeBuffer &buf) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param buf À ÉCRIRE
			 * @param data À ÉCRIRE
			 * @param bytes À ÉCRIRE
			 * @param offset À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool WriteBuffer(NkComputeBuffer &buf, const void *data, uint64 bytes, uint64 offset = 0) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param buf À ÉCRIRE
			 * @param outData À ÉCRIRE
			 * @param bytes À ÉCRIRE
			 * @param offset À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool ReadBuffer(const NkComputeBuffer &buf, void *outData, uint64 bytes, uint64 offset = 0) = 0;

			// --- Shaders ---
			// source : GLSL (OpenGL), HLSL (DX), MSL (Metal), chemin vers .spv (Vulkan)
			// entry  : nom du kernel (ex: "CSMain" pour HLSL, "main" pour GLSL)
			/**
			 * @brief À ÉCRIRE
			 * @param source À ÉCRIRE
			 * @param entry À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkComputeShader CreateShaderFromSource(const char *source, const char *entry = "main") = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param path À ÉCRIRE
			 * @param entry À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkComputeShader CreateShaderFromFile(const char *path, const char *entry = "main") = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param shader À ÉCRIRE
			 */
			virtual void DestroyShader(NkComputeShader &shader) = 0;

			// --- Pipelines ---
			/**
			 * @brief À ÉCRIRE
			 * @param shader À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkComputePipeline CreatePipeline(const NkComputeShader &shader) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param pipeline À ÉCRIRE
			 */
			virtual void DestroyPipeline(NkComputePipeline &pipeline) = 0;

			// --- Dispatch ---
			/**
			 * @brief À ÉCRIRE
			 * @param slot À ÉCRIRE
			 * @param buf À ÉCRIRE
			 */
			virtual void BindBuffer(uint32 slot, NkComputeBuffer &buf) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param pipeline À ÉCRIRE
			 */
			virtual void BindPipeline(const NkComputePipeline &pipeline) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @param groupX À ÉCRIRE
			 * @param groupY À ÉCRIRE
			 * @param groupZ À ÉCRIRE
			 */
			virtual void Dispatch(uint32 groupX, uint32 groupY = 1, uint32 groupZ = 1) = 0;

			// --- Synchronisation ---
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void WaitIdle() = 0;	  // GPU idle — bloquant
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void MemoryBarrier() = 0; // Barrière entre dispatches GPU→GPU

			// --- Capacités ---
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkGraphicsApi GetApi() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual uint32 GetMaxGroupSizeX() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual uint32 GetMaxGroupSizeY() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual uint32 GetMaxGroupSizeZ() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual uint64 GetSharedMemoryBytes() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool SupportsAtomics() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool SupportsFloat64() const = 0;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	using NkComputeContextPtr = memory::NkUniquePtr<NkIComputeContext>;

} // namespace nkentseu
