/**
 * @file NkDirectXContextData.h
 * @brief Les objets natifs des contextes Direct3D 11 et Direct3D 12.
 * @details Données internes DX11 et DX12
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKDIRECTXCONTEXTDATA_H__
#define __NKENTSEU_NKCANVAS_NKDIRECTXCONTEXTDATA_H__
#if defined(NKENTSEU_PLATFORM_WINDOWS)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wrl/client.h>
using Microsoft::WRL::ComPtr;

// --- DX11 ---
#include <d3d11_1.h>
#include <dxgi1_2.h>

// --- DX12 ---
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>

#include "NKCore/NkTypes.h"

namespace nkentseu {

	/// @brief Nombre d'images en vol en Direct3D 12.
	static constexpr uint32 kNkDX12MaxFrames = 3;

	// =========================================================================
	// DX11
	// =========================================================================
	/**
	 * @struct NkDX11ContextData
	 * @brief Les objets Direct3D 11 d'un contexte : appareil, contexte immédiat, chaîne d'échange, cibles de rendu et
	 *        de profondeur, cible multi-échantillon résolue vers le tampon arrière avant Present (vide si msaaCount
	 *        vaut 1), fenêtre, taille, infos de la carte. Le calcul passe par le même appareil et le même contexte.
	 * @ingroup CanvasModule
	 */
	struct NkDX11ContextData {
			ComPtr<ID3D11Device1> device; ///< Appareil Direct3D 11.
			ComPtr<ID3D11DeviceContext1> context; ///< Contexte immédiat.
			ComPtr<IDXGISwapChain1> swapchain; ///< Chaîne d'échange.
			ComPtr<ID3D11RenderTargetView> rtv; ///< RTV de RENDU (= cible MSAA si activé, sinon backbuffer)
			ComPtr<ID3D11DepthStencilView> dsv; ///< Vue de profondeur.
			ComPtr<ID3D11Texture2D> depthTex; ///< Texture de profondeur.
			// MSAA (flip-model : rendu dans une cible multi-échantillon puis ResolveSubresource
			// vers le backbuffer avant Present). Vides si MSAA désactivé (msaaSamples <= 1).
			ComPtr<ID3D11Texture2D> msaaTex; ///< cible couleur multi-échantillon
			ComPtr<ID3D11Texture2D> backTex; ///< buffer du swapchain (cible du resolve)
			uint32 msaaCount = 1; ///< Nombre d'échantillons d'anticrénelage.
			HWND hwnd = nullptr; ///< Fenêtre Windows.
			uint32 width = 0; ///< Largeur de la surface.
			uint32 height = 0; ///< Hauteur de la surface.
			const char *renderer = "DirectX 11"; ///< Nom du moteur de rendu.
			const char *vendor = ""; ///< Nom du fabricant.
			uint32 vramMB = 0; ///< Mémoire vidéo, en mégaoctets.

			// Compute : même device, même context
			// Utiliser context->Dispatch() après avoir lié les ressources CS
	};

	// =========================================================================
	// DX12
	// =========================================================================
	/**
	 * @struct NkDX12ContextData
	 * @brief Les objets Direct3D 12 d'un contexte : fabrique, adaptateur, appareil, files graphique et de calcul,
	 *        chaîne d'échange, tas de descripteurs, tampons arrière et de profondeur, allocateurs de commandes par
	 *        image, listes de commandes (rendu et calcul), une fence et sa valeur par image, synchronisation verticale.
	 * @ingroup CanvasModule
	 */
	struct NkDX12ContextData {
			ComPtr<IDXGIFactory6> factory; ///< Fabrique DXGI.
			ComPtr<IDXGIAdapter4> adapter; ///< Adaptateur choisi.
			ComPtr<ID3D12Device5> device; ///< Appareil Direct3D 12.

			// Queues
			ComPtr<ID3D12CommandQueue> commandQueue;		///< DIRECT (graphics+copy)
			ComPtr<ID3D12CommandQueue> computeCommandQueue; ///< COMPUTE dédiée

			/// @brief Swapchain
			ComPtr<IDXGISwapChain4> swapchain;
			uint32 backBufferCount = kNkDX12MaxFrames; ///< Nombre de tampons arrière.
			uint32 currentBackBuffer = 0; ///< Indice du tampon arrière courant.

			/// @brief RTV heap
			ComPtr<ID3D12DescriptorHeap> rtvHeap;
			uint32 rtvDescSize = 0; ///< Taille d'un descripteur de cible de rendu.
			D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles[kNkDX12MaxFrames] = {}; ///< Descripteurs des cibles de rendu.
			ComPtr<ID3D12Resource> backBuffers[kNkDX12MaxFrames]; ///< Tampons arrière.

			/// @brief DSV heap
			ComPtr<ID3D12DescriptorHeap> dsvHeap;
			ComPtr<ID3D12Resource> depthBuffer; ///< Tampon de profondeur.
			D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = {}; ///< Descripteur de profondeur.

			/// @brief SRV heap (CBV/SRV/UAV : pour les ressources shader)
			ComPtr<ID3D12DescriptorHeap> srvHeap;
			uint32 srvDescSize = 0; ///< Taille d'un descripteur de ressource.

			/// @brief Sampler heap
			ComPtr<ID3D12DescriptorHeap> samplerHeap;

			/// @brief Command allocators & list
			ComPtr<ID3D12CommandAllocator> cmdAllocators[kNkDX12MaxFrames];
			ComPtr<ID3D12GraphicsCommandList4> cmdList; ///< Liste de commandes graphiques.

			/// @brief Compute command list
			ComPtr<ID3D12CommandAllocator> computeAllocator;
			ComPtr<ID3D12GraphicsCommandList4> computeCmdList; ///< Liste de commandes de calcul.

			/// @brief Synchronisation
			ComPtr<ID3D12Fence> fence;
			uint64 fenceValues[kNkDX12MaxFrames] = {}; ///< Valeur de barrière de chaque image en vol.
			HANDLE fenceEvent = nullptr; ///< Événement d'attente de la barrière.

			/// @brief ID3D12InfoQueue1::RegisterMessageCallback cookie (pour Unregister
			/// au Shutdown). 0 si pas branche (Windows < 10 2004 ou debugDevice=false).
			DWORD dbgCallbackCookie = 0;

			/// @brief Infos
			HWND hwnd = nullptr;
			uint32 width = 0; ///< Largeur de la surface.
			uint32 height = 0; ///< Hauteur de la surface.
			const char *renderer = "DirectX 12"; ///< Nom du moteur de rendu.
			const char *vendor = ""; ///< Nom du fabricant.
			uint32 vramMB = 0; ///< Mémoire vidéo, en mégaoctets.
			bool vsync = true; ///< Synchronisation verticale.
			bool tearingSupported = false; ///< Vrai si l'affichage sans attente est pris en charge.

			uint32 lastWidth = 0; ///< Largeur à la dernière configuration.
			uint32 lastHeight = 0; ///< Hauteur à la dernière configuration.
			bool viewportDirty = true; ///< Vrai si la zone d'affichage doit être reposée.

			/// @brief Compteur de fence global strictement monotone
			/// Toujours utiliser ++globalFenceValue avant chaque Signal()
			uint64 globalFenceValue = 0;
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS

#endif // __NKENTSEU_NKCANVAS_NKDIRECTXCONTEXTDATA_H__
