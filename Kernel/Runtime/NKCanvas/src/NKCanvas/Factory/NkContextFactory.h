#pragma once
// =============================================================================
// NkContextFactory.h
// Crée et gère les contextes graphiques et compute.
//
// Multi-contexte :
//   - Plusieurs contextes par application : entièrement supporté.
//     Chaque appel à Create() retourne un contexte indépendant.
//     Usage : un contexte de rendu principal + un contexte de chargement
//             + un contexte de preview dans un panneau secondaire.
//
//   - Plusieurs contextes par fenêtre :
//     OpenGL : possible via wglCreateContextAttribsARB avec hShareContext
//              → partage textures/buffers entre contextes (NkOpenGLContext::CreateSharedContext)
//     Vulkan : une surface par fenêtre, plusieurs command buffers OK
//     DX11/12: un swap chain par HWND, plusieurs device contexts OK
//     Metal  : un CAMetalLayer par NSView/UIView, plusieurs command queues OK
//     Cas d'usage : rendu principal + compute async + UI overlay (ImGui séparé)
//
//   - Compute standalone : CreateCompute(api) retourne un NkIComputeContext*
//     sans surface/swapchain (utile pour GPGPU pur).
// =============================================================================
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Compute/NkIComputeContext.h"

namespace nkentseu {

	class NkWindow;

	/**
	 * @brief À ÉCRIRE
	 */
	class NkContextFactory {
		public:
			// ── Contexte graphique ────────────────────────────────────────────────
			// Crée et retourne un contexte graphique complet (avec surface/swapchain).
			// L'appelant est propriétaire — d\u00E9truire via delete.
			/**
			 * @brief À ÉCRIRE
			 * @param window À ÉCRIRE
			 * @param desc À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkIGraphicsContext *Create(const NkWindow &window, const NkContextDesc &desc);

			// Detruit un contexte cree par Create()/CreateWithFallback : Shutdown() +
			// liberation via NKMemory (symetrique de Create). No-op si nullptr.
			// REGLE : ne JAMAIS faire `delete` (objet alloue par NKMemory).
			/**
			 * @brief À ÉCRIRE
			 * @param ctx À ÉCRIRE
			 */
			static void Destroy(NkIGraphicsContext *ctx);

			// Vérifie si une API est disponible sur la plateforme courante
			/**
			 * @brief À ÉCRIRE
			 * @param api À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static bool IsApiSupported(NkGraphicsApi api);

			// Chaîne de fallback : essaie les APIs dans l'ordre jusqu'au premier succès.
			// Ordre conseillé : {DX12, DX11, Metal, Vulkan, OpenGL, Software}
			/**
			 * @brief À ÉCRIRE
			 * @param window À ÉCRIRE
			 * @param preferenceOrder À ÉCRIRE
			 * @param preferenceCount À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkIGraphicsContext *CreateWithFallback(const NkWindow &window, const NkGraphicsApi *preferenceOrder,
														  uint32 preferenceCount);

			// ── Contexte compute standalone ───────────────────────────────────────
			// Crée un contexte compute SANS surface/swapchain.
			// Idéal pour GPGPU pur (ML inference, simulation, etc.).
			// `desc.compute.enable` et le backend ciblé doivent être activés.
			// L'appelant est propriétaire.
			/**
			 * @brief À ÉCRIRE
			 * @param api À ÉCRIRE
			 * @param desc À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkIComputeContext *CreateCompute(NkGraphicsApi api, const NkContextDesc &desc = {});

			// Obtient un contexte compute depuis un contexte graphique existant.
			// Partage le device/queue — pas de création de device supplémentaire.
			// Nécessite `gfx->GetDesc().compute.enable == true`.
			/**
			 * @brief À ÉCRIRE
			 * @param gfx À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			static NkIComputeContext *ComputeFromGraphics(NkIGraphicsContext *gfx);

			// Detruit un contexte compute cree par CreateCompute()/ComputeFromGraphics :
			// liberation via NKMemory. No-op si nullptr.
			/**
			 * @brief À ÉCRIRE
			 * @param ctx À ÉCRIRE
			 */
			static void DestroyCompute(NkIComputeContext *ctx);
	};

} // namespace nkentseu
