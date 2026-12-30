/**
 * @file NkDXContext.h
 * @brief Les contextes graphiques Direct3D 11 et Direct3D 12 (Windows seulement).
 * @details Déclarations DX11 et DX12
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKDXCONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKDXCONTEXT_H__
#if defined(NKENTSEU_PLATFORM_WINDOWS)

#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NkDirectXContextData.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {

	// =========================================================================
	// DX11
	// =========================================================================
	/**
	 * @class NkDX11Context
	 * @brief Le contexte DirectX 11 de NKCanvas (Windows seulement) : périphérique, contexte immédiat et chaîne
	 *        d'échange de la fenêtre, cibles de rendu, redimensionnement, synchronisation verticale, changement du
	 *        nombre d'échantillons et reprise après perte du périphérique.
	 * @ingroup CanvasModule
	 */
	class NkDX11Context final : public NkIGraphicsContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkDX11Context() = default;
			/// @brief Détruit l'objet et libère ses ressources.
			~NkDX11Context() override;

			/// @brief Initialise l'objet ; rend vrai en cas de succès.
			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			/// @brief Libère les ressources.
			void Shutdown() override;
			/// @brief Dit si l'objet est initialisé et utilisable.
			bool IsValid() const override;
			/// @brief Commence une trame ; rend faux si on ne peut pas dessiner.
			bool BeginFrame() override;
			/// @brief Termine la trame en cours.
			void EndFrame() override;
			/// @brief Présente l'image à l'écran.
			void Present() override;
			/// @brief Redimensionne les tampons de rendu ; rend vrai en cas de succès.
			bool OnResize(uint32 w, uint32 h) override;
			/// @brief Change le nombre d'échantillons d'anticrénelage et rend le nombre retenu.
			int32 ChangeSamples(uint32 samples) override; // (03/12/2026)
			/// @brief Active ou coupe la synchronisation verticale.
			void SetVSync(bool enabled) override;
			/// @brief Dit si la synchronisation verticale est active.
			bool GetVSync() const override;
			/// @brief Rend l'interface graphique de ce contexte.
			NkGraphicsApi GetApi() const override;
			/// @brief Rend les informations sur le contexte.
			NkContextInfo GetInfo() const override;
			/// @brief Rend la description utilisée à l'initialisation.
			NkContextDesc GetDesc() const override;
			/// @brief Rend les données natives du contexte.
			void *GetNativeContextData() override;
			/// @brief Dit si le calcul est pris en charge.
			bool SupportsCompute() const override;

			/**
			 * @fn GetDevice
			 * @brief Le périphérique DirectX 11.1.
			 * @return L'ID3D11Device1, ou nullptr avant l'initialisation ; la référence reste au contexte.
			 */
			ID3D11Device1 *GetDevice() {
				return mData.device.Get();
			}

			/**
			 * @fn GetContext
			 * @brief Le contexte immédiat DirectX 11.1.
			 * @return L'ID3D11DeviceContext1, ou nullptr avant l'initialisation ; la référence reste au contexte.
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
	 * @class NkDX12Context
	 * @brief Le contexte DirectX 12 de NKCanvas (Windows seulement) : périphérique, files de commandes, chaîne
	 *        d'échange, tas de descripteurs, cibles de rendu et tampon de profondeur, un allocateur de commandes par
	 *        trame, une liste de commandes et une barrière (fence) pour attendre le GPU ; rappels de recréation de la
	 *        chaîne, messages de débogage du GPU renvoyés vers NkLogger, et capture de la dernière image.
	 * @ingroup CanvasModule
	 */
	class NkDX12Context final : public NkIGraphicsContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkDX12Context() = default;
			/// @brief Détruit l'objet et libère ses ressources.
			~NkDX12Context() override;

			/// @brief Initialise l'objet ; rend vrai en cas de succès.
			bool Initialize(const NkWindow &w, const NkContextDesc &d) override;
			/// @brief Libère les ressources.
			void Shutdown() override;
			/// @brief Dit si l'objet est initialisé et utilisable.
			bool IsValid() const override;
			/// @brief Commence une trame ; rend faux si on ne peut pas dessiner.
			bool BeginFrame() override;
			/// @brief Termine la trame en cours.
			void EndFrame() override;
			/// @brief Présente l'image à l'écran.
			void Present() override;
			/// @brief Redimensionne les tampons de rendu ; rend vrai en cas de succès.
			bool OnResize(uint32 w, uint32 h) override;
			/// @brief Active ou coupe la synchronisation verticale.
			void SetVSync(bool enabled) override;
			/// @brief Dit si la synchronisation verticale est active.
			bool GetVSync() const override;
			/// @brief Rend l'interface graphique de ce contexte.
			NkGraphicsApi GetApi() const override;
			/// @brief Rend les informations sur le contexte.
			NkContextInfo GetInfo() const override;
			/// @brief Rend la description utilisée à l'initialisation.
			NkContextDesc GetDesc() const override;
			/// @brief Rend les données natives du contexte.
			void *GetNativeContextData() override;
			/// @brief Dit si le calcul est pris en charge.
			bool SupportsCompute() const override;

			/**
			 * @fn GetDevice
			 * @brief Le périphérique DirectX 12.
			 * @return L'ID3D12Device5, ou nullptr avant l'initialisation ; la référence reste au contexte.
			 */
			ID3D12Device5 *GetDevice() {
				return mData.device.Get();
			}

			/**
			 * @fn GetCommandQueue
			 * @brief La file de commandes graphiques (type DIRECT).
			 * @return L'ID3D12CommandQueue, ou nullptr avant l'initialisation.
			 */
			ID3D12CommandQueue *GetCommandQueue() {
				return mData.commandQueue.Get();
			}

			/**
			 * @fn GetCommandList
			 * @brief La liste de commandes de la trame.
			 * @return L'ID3D12GraphicsCommandList4, ou nullptr avant l'initialisation.
			 */
			ID3D12GraphicsCommandList4 *GetCommandList() {
				return mData.cmdList.Get();
			}

			/**
			 * @fn FlushGPU
			 * @brief Attend que le GPU ait fini tout le travail envoyé (un signal sur la barrière, puis l'attente). À
			 *        appeler avant Shutdown ou un redimensionnement fait à la main.
			 */
			void FlushGPU(); // WaitIdle : appeler avant Shutdown ou resize manuel

			/**
			 * @fn KeepLastFrame
			 * @brief (03/12/2026) LA CAPTURE en DX12 (NkRenderWindow::PrepareCapture puis
			 * CaptureToImage) : la chaine FLIP_DISCARD jette le contenu d'une image presentee ; avec
			 * `KeepLastFrame(true)`, EndFrame copie le back buffer dans un tampon de relecture JUSTE AVANT de le
			 * presenter. Meme contrat que NkOpenGLContext::KeepLastFrame. `ReadLastImage` attend le GPU puis rend
			 * l'image en RGBA (w x h x 4). Contre-epreuve : NK_LISSAGE_MUTATION=dx12-capture-ignoree (rien n'est garde
			 * : la capture echoue).
			 * @param keep Vrai pour copier chaque image avant sa présentation, faux pour arrêter (et oublier l'image
			 *               gardée). Ignoré si NK_LISSAGE_MUTATION vaut « dx12-capture-ignoree » ; une chaîne
			 *               multiéchantillonnée n'est pas copiée.
			 */
			void KeepLastFrame(bool keep);
			/**
			 * @fn ReadLastImage
			 * @brief Rend la dernière image gardée, convertie en RGBA (w x h x 4) ; attend d'abord le GPU (FlushGPU).
			 * @param rgba Reçoit les pixels, 4 octets par pixel.
			 * @param w Reçoit la largeur de l'image, en pixels.
			 * @param h Reçoit la hauteur de l'image, en pixels.
			 * @return Vrai si une image a été lue ; faux si le contexte n'est pas valide, si aucune image n'est gardée,
			 *         si la chaîne n'est pas en 8 bits RGBA ou BGRA, ou si le tampon de relecture ne se projette pas.
			 */
			bool ReadLastImage(NkVector<uint8> &rgba, uint32 &w, uint32 &h);

			// Callback ID3D12InfoQueue1 : forwarde les messages debug GPU vers
			// NkLogger (sans ca, les messages partent vers OutputDebugString et
			// sont invisibles hors debugger). Signature stdcall imposee par DX12.
			/**
			 * @fn DebugMessageCallback
			 * @brief Le rappel donné à ID3D12InfoQueue1 : il renvoie chaque message de débogage du GPU vers NkLogger
			 *        (erreur pour CORRUPTION et ERROR, avertissement pour WARNING, information sinon), au lieu
			 *        d'OutputDebugString. Convention d'appel __stdcall imposée par DirectX 12.
			 * @param category La catégorie du message (ignorée).
			 * @param severity La gravité, qui choisit le niveau du journal.
			 * @param id L'identifiant du message, écrit dans le journal.
			 * @param description Le texte du message ; nul s'écrit « (null) ».
			 * @param context Le pointeur donné à l'inscription (ignoré).
			 */
			static void __stdcall DebugMessageCallback(D3D12_MESSAGE_CATEGORY category, D3D12_MESSAGE_SEVERITY severity,
													   D3D12_MESSAGE_ID id, LPCSTR description, void *context);

			/// @brief Callbacks de recréation de swapchain
			NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) override;
			/// @brief Ajoute un rappel de recréation de la chaîne d'affichage et rend sa poignée.
			NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) override;
			/// @brief Retire le rappel de nettoyage désigné par sa poignée.
			void RemoveCleanUpCallback(NkSwapchainCallbackHandle h) override;
			/// @brief Retire le rappel de recréation désigné par sa poignée.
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
			/**
			 * la copie du back buffer `frame` vers le tampon de relecture (dans la liste de EndFrame).
			 */
			void CopyForCapture(uint32 frame);

			// La capture : le tampon de relecture (tas READBACK) et l'empreinte de la derniere copie.
			bool mKeepImage = false;
			bool mKeptImage = false;
			ComPtr<ID3D12Resource> mReadback;
			uint64 mReadbackSize = 0;
			D3D12_PLACED_SUBRESOURCE_FOOTPRINT mFootprint = {};
			DXGI_FORMAT mReadbackFormat = DXGI_FORMAT_UNKNOWN;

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

#endif // __NKENTSEU_NKCANVAS_NKDXCONTEXT_H__
