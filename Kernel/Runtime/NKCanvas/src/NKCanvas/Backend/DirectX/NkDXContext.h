#pragma once
// =============================================================================
// NkDXContext.h — Déclarations DX11 et DX12
// =============================================================================
#if defined(NKENTSEU_PLATFORM_WINDOWS)

#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkDirectXContextData.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	// =========================================================================
	// DX11
	// =========================================================================
	/**
	 * @brief À ÉCRIRE
	 */
	class NkDX11Context final : public NkIGraphicsContext {
		public:
			NkDX11Context() = default;
			~NkDX11Context() override;

			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			void Shutdown() override;
			bool IsValid() const override;
			bool BeginFrame() override;
			void EndFrame() override;
			void Present() override;
			bool OnResize(uint32 w, uint32 h) override;
			int32 ChangerEchantillons(uint32 echantillons) override; // (03/12/2026, antialiasing-1)
			void SetVSync(bool enabled) override;
			bool GetVSync() const override;
			NkGraphicsApi GetApi() const override;
			NkContextInfo GetInfo() const override;
			NkContextDesc GetDesc() const override;
			void *GetNativeContextData() override;
			bool SupportsCompute() const override;

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			ID3D11Device1 *GetDevice() {
				return mData.device.Get();
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			ID3D11DeviceContext1 *GetContext() {
				return mData.context.Get();
			}

		private:
			bool CreateDeviceAndSwapchain(const NkContextDesc &d, HWND hwnd);
			bool CreateRenderTargets();
			void DestroyRenderTargets();
			void HandleDeviceLost();

			NkDX11ContextData mData;
			NkContextDesc mDesc;
			bool mIsValid = false;
			bool mVSync = true;
	};

	// =========================================================================
	// DX12
	// =========================================================================
	/**
	 * @brief À ÉCRIRE
	 */
	class NkDX12Context final : public NkIGraphicsContext {
		public:
			NkDX12Context() = default;
			~NkDX12Context() override;

			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			void Shutdown() override;
			bool IsValid() const override;
			bool BeginFrame() override;
			void EndFrame() override;
			void Present() override;
			bool OnResize(uint32 w, uint32 h) override;
			void SetVSync(bool enabled) override;
			bool GetVSync() const override;
			NkGraphicsApi GetApi() const override;
			NkContextInfo GetInfo() const override;
			NkContextDesc GetDesc() const override;
			void *GetNativeContextData() override;
			bool SupportsCompute() const override;

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			ID3D12Device5 *GetDevice() {
				return mData.device.Get();
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			ID3D12CommandQueue *GetCommandQueue() {
				return mData.commandQueue.Get();
			}

			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			ID3D12GraphicsCommandList4 *GetCommandList() {
				return mData.cmdList.Get();
			}

			/**
			 * @brief À ÉCRIRE
			 */
			void FlushGPU(); // WaitIdle — appeler avant Shutdown ou resize manuel

			/**
			 * @brief (03/12/2026, antialiasing-4) LA CAPTURE en DX12 (NkRenderWindow::PrepareCapture puis CaptureToImage) : la
			 * chaine FLIP_DISCARD jette le contenu d'une image presentee ; avec `KeepLastFrame(true)`, EndFrame copie le
			 * back buffer dans un tampon de relecture JUSTE AVANT de le presenter. Meme contrat que
			 * NkOpenGLContext::KeepLastFrame. `LireDerniereImage` attend le GPU puis rend l'image en RGBA (w x h x 4).
			 * Contre-epreuve : NK_LISSAGE_MUTATION=dx12-capture-ignoree (rien n'est garde : la capture echoue).
			 * @param garder À ÉCRIRE
			 */
			void KeepLastFrame(bool garder);
			/**
			 * @brief À ÉCRIRE
			 * @param rgba À ÉCRIRE
			 * @param w À ÉCRIRE
			 * @param h À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			bool LireDerniereImage(NkVector<uint8> &rgba, uint32 &w, uint32 &h);

			// Callback ID3D12InfoQueue1 : forwarde les messages debug GPU vers
			// NkLogger (sans ca, les messages partent vers OutputDebugString et
			// sont invisibles hors debugger). Signature stdcall imposee par DX12.
			/**
			 * @brief À ÉCRIRE
			 * @param category À ÉCRIRE
			 * @param severity À ÉCRIRE
			 * @param id À ÉCRIRE
			 * @param description À ÉCRIRE
			 * @param context À ÉCRIRE
			 */
			static void __stdcall DebugMessageCallback(D3D12_MESSAGE_CATEGORY category, D3D12_MESSAGE_SEVERITY severity,
													   D3D12_MESSAGE_ID id, LPCSTR description, void *context);

			// Callbacks de recréation de swapchain
			NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) override;
			NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) override;
			void RemoveCleanUpCallback(NkSwapchainCallbackHandle h) override;
			void RemoveRecreateCallback(NkSwapchainCallbackHandle h) override;

		private:
			bool CreateDevice(const NkDirectX12Desc &d);
			bool CreateCommandQueues(const NkDirectX12Desc &d);
			bool CreateSwapchain(uint32 w, uint32 h, const NkDirectX12Desc &d);
			bool CreateDescriptorHeaps(const NkDirectX12Desc &d);
			bool CreateRenderTargets();
			bool CreateDepthBuffer(uint32 w, uint32 h);
			bool CreateCommandObjects();
			bool CreateSyncObjects();

			void DestroySwapchainDependents();
			bool RecreateSwapchainDependents(uint32 w, uint32 h);
			void WaitForFence(uint32 frameIndex);
			/// (antialiasing-4) la copie du back buffer `frame` vers le tampon de relecture (dans la liste de EndFrame).
			void CopierPourCapture(uint32 frame);

			// (antialiasing-4) La capture : le tampon de relecture (tas READBACK) et l'empreinte de la derniere copie.
			bool mGarderImage = false;
			bool mImageGardee = false;
			ComPtr<ID3D12Resource> mRelecture;
			uint64 mRelectureTaille = 0;
			D3D12_PLACED_SUBRESOURCE_FOOTPRINT mEmpreinte = {};
			DXGI_FORMAT mRelectureFormat = DXGI_FORMAT_UNKNOWN;

			// Stockage des callbacks clean/recreate
			struct NkDX12CbEntry {
					NkSwapchainCallbackHandle handle;
					NkSwapchainCleanFn fn;
			};

			NkVector<NkDX12CbEntry> mCleanCallbacks;
			NkVector<NkDX12CbEntry> mRecreateCallbacks;
			uint32 mNextCbHandle = 1;

			NkDX12ContextData mData;
			NkContextDesc mDesc;
			bool mIsValid = false;
			bool mVSync = true;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS
