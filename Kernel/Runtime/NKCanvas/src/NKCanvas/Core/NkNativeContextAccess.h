// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKNATIVECONTEXTACCESS_H__
#define __NKENTSEU_NKCANVAS_NKNATIVECONTEXTACCESS_H__
/**
 * @file NkNativeContextAccess.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'accès typé aux objets natifs d'un contexte graphique, vérifié selon son API.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkNativeContextAccess.h
// Accès typé et sécurisé aux données natives de chaque contexte.
// Remplace les casts void* manuels partout dans le code.
//
// Usage :
//   auto* glData = NkNativeContext::OpenGL(ctx);
//   HGLRC hglrc  = NkNativeContext::GetWGLContext(ctx);
//   VkDevice dev = NkNativeContext::GetVkDevice(ctx);
// =============================================================================
#include "NkIGraphicsContext.h"
#include "NKCanvas/Backend/OpenGL/NkOpenGLContextData.h"
#include "NKCanvas/Backend/Vulkan/NkVulkanContextData.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include "NKCanvas/Backend/DirectX/NkDirectXContextData.h"
#endif
#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)
#include "NKCanvas/Backend/Metal/NkMetalContext.h"
#endif
#include "NKCanvas/Backend/Software/NkSoftwareContext.h"

namespace nkentseu {

	// -------------------------------------------------------------------------
	// Helpers internes — retournent nullptr si l'API ne correspond pas
	// -------------------------------------------------------------------------
	/**
	 * @fn NkGetNativeAs
	 * @brief Convertit les données natives d'un contexte (GetNativeContextData) vers le type T, si et seulement si le
	 *        contexte est de l'API attendue.
	 * @param ctx Le contexte graphique (nul accepté).
	 * @param expected L'API que doit avoir le contexte.
	 * @return Les données natives vues comme T, ou nullptr si ctx est nul ou d'une autre API.
	 */
	template <typename T> static inline T *NkGetNativeAs(NkIGraphicsContext *ctx, NkGraphicsApi expected) {
		if (!ctx || ctx->GetApi() != expected)
			return nullptr;
		return static_cast<T *>(ctx->GetNativeContextData());
	}

	// =========================================================================
	/**
	 * @struct NkNativeContext
	 * @brief Accès typé aux données natives de chaque contexte graphique (OpenGL, Vulkan, DirectX 11 et 12, Metal,
	 *        logiciel), à la place des conversions de void* à la main. Chaque fonction vérifie l'API du contexte et
	 *        rend nullptr (ou un objet nul de l'API) sinon.
	 * @ingroup CanvasModule
	 */
	struct NkNativeContext {
			// ── OpenGL ────────────────────────────────────────────────────────────
			/**
			 * @fn OpenGL
			 * @brief Donne les données natives d'un contexte OpenGL, OpenGL ES ou WebGL.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Les données NkOpenGLContextData, ou nullptr si ctx est nul ou d'une autre API.
			 */
			static NkOpenGLContextData *OpenGL(NkIGraphicsContext *ctx) {
				if (!ctx) {
					return nullptr;
				}
				const NkGraphicsApi api = ctx->GetApi();
				if (api != NkGraphicsApi::NK_GraphicsApi_OpenGL && api != NkGraphicsApi::NK_GraphicsApi_OpenGLES &&
					api != NkGraphicsApi::NK_GraphicsApi_WebGL) {
					return nullptr;
				}
				return static_cast<NkOpenGLContextData *>(ctx->GetNativeContextData());
			}

			/**
			 * @fn GetOpenGLProcAddressLoader
			 * @brief Donne la fonction de chargement des fonctions OpenGL du contexte (getProcAddress) ; sous
			 *        Emscripten et pour WebGL, à défaut, celle d'emscripten_webgl_get_proc_address.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La fonction de chargement, ou nullptr s'il n'y en a pas.
			 */
			static NkOpenGLContextData::ProcAddressFn GetOpenGLProcAddressLoader(NkIGraphicsContext *ctx) {
				auto *d = OpenGL(ctx);
				if (d && d->getProcAddress) {
					return d->getProcAddress;
				}
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
				if (ctx && ctx->GetApi() == NkGraphicsApi::NK_GraphicsApi_WebGL) {
					static auto kWebGLFallbackLoader = +[](const char *name) -> void * {
						return reinterpret_cast<void *>(emscripten_webgl_get_proc_address(name));
					};
					return kWebGLFallbackLoader;
				}
#endif
				return nullptr;
			}

			/**
			 * @fn GetOpenGLProcAddress
			 * @brief Cherche l'adresse d'une fonction OpenGL par son nom, par la fonction de chargement du contexte.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @param name Le nom de la fonction (par exemple glGenBuffers).
			 * @return L'adresse, ou nullptr sans fonction de chargement, pour un nom nul ou vide, ou si la fonction est
			 *         inconnue.
			 */
			static void *GetOpenGLProcAddress(NkIGraphicsContext *ctx, const char *name) {
				auto fn = GetOpenGLProcAddressLoader(ctx);
				return (fn && name && *name) ? fn(name) : nullptr;
			}

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			/**
			 * @fn GetWGLContext
			 * @brief Donne le contexte WGL (HGLRC) d'un contexte OpenGL sous Windows.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le HGLRC, ou nullptr si ctx est nul ou n'est pas OpenGL (OpenGL ES exclu).
			 */
			static HGLRC GetWGLContext(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGL);
				return d ? d->hglrc : nullptr;
			}

			/**
			 * @fn GetWGLDC
			 * @brief Donne le contexte de périphérique (HDC) de la fenêtre d'un contexte OpenGL sous Windows.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le HDC, ou nullptr si ctx est nul ou n'est pas OpenGL.
			 */
			static HDC GetWGLDC(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGL);
				return d ? d->hdc : nullptr;
			}
#endif

#if defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
			static GLXContext GetGLXContext(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGL);
				return d ? d->context : nullptr;
			}

			static Display *GetGLXDisplay(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGL);
				return d ? static_cast<Display *>(d->display) : nullptr;
			}
#endif

#if defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID)
			static EGLContext GetEGLContext(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGLES);
				return d ? d->eglContext : EGL_NO_CONTEXT;
			}

			static EGLDisplay GetEGLDisplay(NkIGraphicsContext *ctx) {
				auto *d = NkGetNativeAs<NkOpenGLContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_OpenGLES);
				return d ? d->eglDisplay : EGL_NO_DISPLAY;
			}
#endif

// ── Vulkan ────────────────────────────────────────────────────────────
#if NKENTSEU_HAS_VULKAN_HEADERS
			/**
			 * @fn Vulkan
			 * @brief Donne les données natives d'un contexte Vulkan.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Les données NkVulkanContextData, ou nullptr si ctx est nul ou d'une autre API.
			 */
			static NkVulkanContextData *Vulkan(NkIGraphicsContext *ctx) {
				return NkGetNativeAs<NkVulkanContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_Vulkan);
			}

			/**
			 * @fn GetVkDevice
			 * @brief Donne le périphérique logique Vulkan.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkDevice, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkDevice GetVkDevice(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->device : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkCurrentCommandBuffer
			 * @brief Donne le tampon de commandes de l'image en cours (commandBuffers[currentFrame]), sans vérifier
			 *        qu'il existe.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkCommandBuffer, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkCommandBuffer GetVkCurrentCommandBuffer(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->commandBuffers[d->currentFrame] : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkRenderPass
			 * @brief Donne la passe de rendu du contexte.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkRenderPass, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkRenderPass GetVkRenderPass(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->renderPass : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkCurrentFramebuffer
			 * @brief Donne le framebuffer de l'image de la chaîne d'échange en cours (framebuffers[currentImageIndex]),
			 *        sans vérifier qu'il existe.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkFramebuffer, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkFramebuffer GetVkCurrentFramebuffer(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->framebuffers[d->currentImageIndex] : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkGraphicsQueue
			 * @brief Donne la file graphique.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La VkQueue, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkQueue GetVkGraphicsQueue(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->graphicsQueue : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkComputeQueue
			 * @brief Donne la file de calcul.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La VkQueue (VK_NULL_HANDLE si le contexte n'en a pas, si ctx est nul ou n'est pas Vulkan).
			 */
			static VkQueue GetVkComputeQueue(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->computeQueue : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkInstance
			 * @brief Donne l'instance Vulkan.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La VkInstance, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkInstance GetVkInstance(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->instance : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkPhysicalDevice
			 * @brief Donne le périphérique physique choisi.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkPhysicalDevice, ou VK_NULL_HANDLE si ctx est nul ou n'est pas Vulkan.
			 */
			static VkPhysicalDevice GetVkPhysicalDevice(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->physicalDevice : VK_NULL_HANDLE;
			}

			/**
			 * @fn GetVkComputePool
			 * @brief Donne la réserve de tampons de commandes de calcul.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le VkCommandPool (VK_NULL_HANDLE si le contexte n'en a pas, si ctx est nul ou n'est pas Vulkan).
			 */
			static VkCommandPool GetVkComputePool(NkIGraphicsContext *ctx) {
				auto *d = Vulkan(ctx);
				return d ? d->computePool : VK_NULL_HANDLE;
			}
#endif

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			// ── DirectX 11 ────────────────────────────────────────────────────────
			/**
			 * @fn DX11
			 * @brief Donne les données natives d'un contexte DirectX 11.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Les données NkDX11ContextData, ou nullptr si ctx est nul ou d'une autre API.
			 */
			static NkDX11ContextData *DX11(NkIGraphicsContext *ctx) {
				return NkGetNativeAs<NkDX11ContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_DX11);
			}

			/**
			 * @fn GetDX11Device
			 * @brief Donne le périphérique DirectX 11, sans en prendre de référence.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le ID3D11Device1, ou nullptr si ctx est nul ou n'est pas DirectX 11.
			 */
			static ID3D11Device1 *GetDX11Device(NkIGraphicsContext *ctx) {
				auto *d = DX11(ctx);
				return d ? d->device.Get() : nullptr;
			}

			/**
			 * @fn GetDX11Context
			 * @brief Donne le contexte immédiat DirectX 11, sans en prendre de référence.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le ID3D11DeviceContext1, ou nullptr si ctx est nul ou n'est pas DirectX 11.
			 */
			static ID3D11DeviceContext1 *GetDX11Context(NkIGraphicsContext *ctx) {
				auto *d = DX11(ctx);
				return d ? d->context.Get() : nullptr;
			}

			/**
			 * @fn GetDX11Swapchain
			 * @brief Donne la chaîne d'échange DirectX 11, sans en prendre de référence.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le IDXGISwapChain1, ou nullptr si ctx est nul ou n'est pas DirectX 11.
			 */
			static IDXGISwapChain1 *GetDX11Swapchain(NkIGraphicsContext *ctx) {
				auto *d = DX11(ctx);
				return d ? d->swapchain.Get() : nullptr;
			}

			/**
			 * @fn GetDX11RTV
			 * @brief Donne la vue de la cible de rendu de l'image d'arrière-plan.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le ID3D11RenderTargetView, ou nullptr si ctx est nul ou n'est pas DirectX 11.
			 */
			static ID3D11RenderTargetView *GetDX11RTV(NkIGraphicsContext *ctx) {
				auto *d = DX11(ctx);
				return d ? d->rtv.Get() : nullptr;
			}

			/**
			 * @fn GetDX11DSV
			 * @brief Donne la vue de profondeur et de gabarit.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le ID3D11DepthStencilView, ou nullptr si ctx est nul, n'est pas DirectX 11 ou n'a pas de
			 *         profondeur.
			 */
			static ID3D11DepthStencilView *GetDX11DSV(NkIGraphicsContext *ctx) {
				auto *d = DX11(ctx);
				return d ? d->dsv.Get() : nullptr;
			}

			// ── DirectX 12 ────────────────────────────────────────────────────────
			/**
			 * @fn DX12
			 * @brief Donne les données natives d'un contexte DirectX 12.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Les données NkDX12ContextData, ou nullptr si ctx est nul ou d'une autre API.
			 */
			static NkDX12ContextData *DX12(NkIGraphicsContext *ctx) {
				return NkGetNativeAs<NkDX12ContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_DX12);
			}

			/**
			 * @fn GetDX12Device
			 * @brief Donne le périphérique DirectX 12, sans en prendre de référence.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le ID3D12Device5, ou nullptr si ctx est nul ou n'est pas DirectX 12.
			 */
			static ID3D12Device5 *GetDX12Device(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->device.Get() : nullptr;
			}

			/**
			 * @fn GetDX12CommandQueue
			 * @brief Donne la file de commandes graphique (directe).
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La ID3D12CommandQueue, ou nullptr si ctx est nul ou n'est pas DirectX 12.
			 */
			static ID3D12CommandQueue *GetDX12CommandQueue(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->commandQueue.Get() : nullptr;
			}

			/**
			 * @fn GetDX12ComputeQueue
			 * @brief Donne la file de commandes de calcul.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La ID3D12CommandQueue (nullptr si le contexte n'en a pas, si ctx est nul ou n'est pas DirectX
			 *         12).
			 */
			static ID3D12CommandQueue *GetDX12ComputeQueue(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->computeCommandQueue.Get() : nullptr;
			}

			/**
			 * @fn GetDX12CommandList
			 * @brief Donne la liste de commandes graphique.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La ID3D12GraphicsCommandList4, ou nullptr si ctx est nul ou n'est pas DirectX 12.
			 */
			static ID3D12GraphicsCommandList4 *GetDX12CommandList(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->cmdList.Get() : nullptr;
			}

			/**
			 * @fn GetDX12ComputeCmdList
			 * @brief Donne la liste de commandes de calcul.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La ID3D12GraphicsCommandList4 (nullptr si le contexte n'en a pas, si ctx est nul ou n'est pas
			 *         DirectX 12).
			 */
			static ID3D12GraphicsCommandList4 *GetDX12ComputeCmdList(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->computeCmdList.Get() : nullptr;
			}

			/**
			 * @fn GetDX12CurrentBackBuffer
			 * @brief Donne la ressource de l'image d'arrière-plan en cours (backBuffers[currentBackBuffer]).
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return La ID3D12Resource, ou nullptr si ctx est nul ou n'est pas DirectX 12.
			 */
			static ID3D12Resource *GetDX12CurrentBackBuffer(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				return d ? d->backBuffers[d->currentBackBuffer].Get() : nullptr;
			}

			/**
			 * @fn GetDX12CurrentRTV
			 * @brief Donne le descripteur de la vue de cible de rendu de l'image en cours
			 *        (rtvHandles[currentBackBuffer]).
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le D3D12_CPU_DESCRIPTOR_HANDLE, ou un descripteur nul (ptr = 0) si ctx est nul ou n'est pas
			 *         DirectX 12.
			 */
			static D3D12_CPU_DESCRIPTOR_HANDLE GetDX12CurrentRTV(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				D3D12_CPU_DESCRIPTOR_HANDLE h{0};
				return d ? d->rtvHandles[d->currentBackBuffer] : h;
			}

			/**
			 * @fn GetDX12DSV
			 * @brief Donne le descripteur de la vue de profondeur et de gabarit.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Le D3D12_CPU_DESCRIPTOR_HANDLE, ou un descripteur nul (ptr = 0) si ctx est nul ou n'est pas
			 *         DirectX 12.
			 */
			static D3D12_CPU_DESCRIPTOR_HANDLE GetDX12DSV(NkIGraphicsContext *ctx) {
				auto *d = DX12(ctx);
				D3D12_CPU_DESCRIPTOR_HANDLE h{0};
				return d ? d->dsvHandle : h;
			}
#endif // WINDOWS

#if defined(NKENTSEU_PLATFORM_MACOS) || defined(NKENTSEU_PLATFORM_IOS)
			// ── Metal ─────────────────────────────────────────────────────────────
			static NkMetalContextData *Metal(NkIGraphicsContext *ctx) {
				return NkGetNativeAs<NkMetalContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_Metal);
			}

			// Retourne id<MTLDevice> — le caller doit caster : (__bridge id<MTLDevice>)ptr
			static void *GetMetalDevice(NkIGraphicsContext *ctx) {
				auto *d = Metal(ctx);
				return d ? d->device : nullptr;
			}

			// Retourne id<MTLRenderCommandEncoder>
			static void *GetMetalCommandEncoder(NkIGraphicsContext *ctx) {
				auto *d = Metal(ctx);
				return d ? d->currentEncoder : nullptr;
			}

			static void *GetMetalCommandBuffer(NkIGraphicsContext *ctx) {
				auto *d = Metal(ctx);
				return d ? d->commandBuffer : nullptr;
			}

			static void *GetMetalLayer(NkIGraphicsContext *ctx) {
				auto *d = Metal(ctx);
				return d ? d->layer : nullptr;
			}
#endif

			// ── Software ──────────────────────────────────────────────────────────
			/**
			 * @fn Software
			 * @brief Donne les données natives d'un contexte logiciel.
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return Les données NkSoftwareContextData, ou nullptr si ctx est nul ou d'une autre API.
			 */
			static NkSoftwareContextData *Software(NkIGraphicsContext *ctx) {
				return NkGetNativeAs<NkSoftwareContextData>(ctx, NkGraphicsApi::NK_GraphicsApi_Software);
			}

			/**
			 * @fn GetSoftwareBackBuffer
			 * @brief Donne l'image d'arrière-plan du contexte logiciel, celle où l'on dessine (conversion dynamic_cast
			 *        vers NkSoftwareContext).
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return L'image d'arrière-plan, ou nullptr si ctx est nul, n'est pas logiciel ou n'est pas un
			 *         NkSoftwareContext.
			 */
			static NkSoftwareFramebuffer *GetSoftwareBackBuffer(NkIGraphicsContext *ctx) {
				if (!ctx || ctx->GetApi() != NkGraphicsApi::NK_GraphicsApi_Software)
					return nullptr;
				auto *sw = dynamic_cast<NkSoftwareContext *>(ctx);
				return sw ? &sw->GetBackBuffer() : nullptr;
			}

			/**
			 * @fn GetSoftwareFrontBuffer
			 * @brief Donne l'image affichée du contexte logiciel (conversion dynamic_cast vers NkSoftwareContext).
			 * @param ctx Le contexte graphique (nul accepté).
			 * @return L'image affichée, ou nullptr si ctx est nul, n'est pas logiciel ou n'est pas un
			 *         NkSoftwareContext.
			 */
			static NkSoftwareFramebuffer *GetSoftwareFrontBuffer(NkIGraphicsContext *ctx) {
				if (!ctx || ctx->GetApi() != NkGraphicsApi::NK_GraphicsApi_Software)
					return nullptr;
				auto *sw = dynamic_cast<NkSoftwareContext *>(ctx);
				return sw ? &sw->GetFrontBuffer() : nullptr;
			}
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKNATIVECONTEXTACCESS_H__
