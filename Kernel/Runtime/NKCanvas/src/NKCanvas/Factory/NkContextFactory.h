// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCONTEXTFACTORY_H__
#define __NKENTSEU_NKCANVAS_NKCONTEXTFACTORY_H__
/**
 * @file NkContextFactory.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La fabrique des contextes graphiques et de calcul.
 * @ingroup CanvasModule
 */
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
	 * @class NkContextFactory
	 * @brief La fabrique des contextes graphiques et de calcul : elle alloue le contexte de l'API demandée par
	 *        l'allocateur de NKMemory, l'initialise, et le détruit avec le même allocateur. Plusieurs contextes peuvent
	 *        coexister ; un contexte de calcul peut être autonome ou partager le périphérique d'un contexte graphique.
	 * @ingroup CanvasModule
	 */
	class NkContextFactory {
		public:
			// ── Contexte graphique ────────────────────────────────────────────────
			// Crée et retourne un contexte graphique complet (avec surface/swapchain).
			// L'appelant est propriétaire : détruire via Destroy(), jamais delete.
			/**
			 * @fn Create
			 * @brief Crée et initialise le contexte graphique de desc.api sur la fenêtre, après avoir posé les
			 *        indications de choix de carte (NkGpuPolicy::ApplyPreContext). Le contexte se libère par Destroy,
			 *        jamais par delete.
			 * @param window La fenêtre dont le contexte prend la surface.
			 * @param desc La description du contexte : l'API et ses réglages.
			 * @return Le contexte initialisé, dont l'appelant devient propriétaire ; nullptr si l'API est inconnue ou
			 *         absente de cette plateforme, ou si l'initialisation échoue. Défaut : sous iOS, OpenGL laisse le
			 *         pointeur nul puis l'initialise quand même (accès nul).
			 */
			static NkIGraphicsContext *Create(const NkWindow &window, const NkContextDesc &desc);

			// Detruit un contexte cree par Create()/CreateWithFallback : Shutdown() +
			// liberation via NKMemory (symetrique de Create). No-op si nullptr.
			// REGLE : ne JAMAIS faire `delete` (objet alloue par NKMemory).
			/**
			 * @fn Destroy
			 * @brief Arrête (Shutdown) puis libère un contexte créé par Create ou CreateWithFallback. Ne fait rien si
			 *        le pointeur est nul.
			 * @param ctx Le contexte à détruire.
			 */
			static void Destroy(NkIGraphicsContext *ctx);

			// Vérifie si une API est disponible sur la plateforme courante
			/**
			 * @fn IsApiSupported
			 * @brief Dit si une API est disponible sur la plateforme compilée (NkGraphicsApiIsAvailable).
			 * @param api L'API à tester.
			 * @return Vrai si l'API est disponible.
			 */
			static bool IsApiSupported(NkGraphicsApi api);

			// Chaîne de fallback : essaie les APIs dans l'ordre jusqu'au premier succès.
			// Ordre conseillé : {DX12, DX11, Metal, Vulkan, OpenGL, Software}
			/**
			 * @fn CreateWithFallback
			 * @brief Essaie les API dans l'ordre donné, chacune avec sa description par défaut
			 *        (NkContextDesc::MakeOpenGL, MakeVulkan...), et rend le premier contexte créé. Les API absentes de
			 *        la plateforme sont sautées.
			 * @param window La fenêtre dont le contexte prend la surface.
			 * @param preferenceOrder Les API, de la préférée à la dernière.
			 * @param preferenceCount Le nombre d'API du tableau.
			 * @return Le premier contexte créé, dont l'appelant devient propriétaire ; nullptr si la liste est vide ou
			 *         si toutes les API échouent.
			 */
			static NkIGraphicsContext *CreateWithFallback(const NkWindow &window, const NkGraphicsApi *preferenceOrder,
														  uint32 preferenceCount);

			// ── Contexte compute standalone ───────────────────────────────────────
			// Crée un contexte compute SANS surface/swapchain.
			// Idéal pour GPGPU pur (ML inference, simulation, etc.).
			// `desc.compute.enable` et le backend ciblé doivent être activés.
			// L'appelant est propriétaire.
			/**
			 * @fn CreateCompute
			 * @brief Crée un contexte de calcul autonome, sans surface ni chaîne d'échange, et l'initialise (Init).
			 *        Seul le contexte logiciel s'initialise vraiment ainsi aujourd'hui : l'Init autonome de Vulkan,
			 *        DirectX 11, DirectX 12 et OpenGL rend toujours faux.
			 * @param api L'API du contexte de calcul.
			 * @param desc La description ; le calcul doit y être activé pour cette API (IsComputeEnabledForApi).
			 * @return Le contexte de calcul, dont l'appelant devient propriétaire ; nullptr si le calcul n'est pas
			 *         activé, si l'API n'a pas de contexte de calcul sur cette plateforme, ou si l'initialisation
			 *         échoue.
			 */
			static NkIComputeContext *CreateCompute(NkGraphicsApi api, const NkContextDesc &desc = {});

			// Obtient un contexte compute depuis un contexte graphique existant.
			// Partage le device/queue — pas de création de device supplémentaire.
			// Nécessite `gfx->GetDesc().compute.enable == true`.
			/**
			 * @fn ComputeFromGraphics
			 * @brief Crée un contexte de calcul qui partage le périphérique et la file d'un contexte graphique
			 *        existant, sans nouveau périphérique.
			 * @param gfx Le contexte graphique valide ; le calcul doit être activé dans sa description et pris en
			 *            charge par lui (le logiciel est toujours accepté).
			 * @return Le contexte de calcul, dont l'appelant devient propriétaire ; nullptr si le contexte graphique
			 *         est nul ou invalide, si le calcul n'est pas activé ou pas pris en charge, ou si la liaison
			 *         échoue.
			 */
			static NkIComputeContext *ComputeFromGraphics(NkIGraphicsContext *gfx);

			// Detruit un contexte compute cree par CreateCompute()/ComputeFromGraphics :
			// liberation via NKMemory. No-op si nullptr.
			/**
			 * @fn DestroyCompute
			 * @brief Libère un contexte de calcul créé par CreateCompute ou ComputeFromGraphics, avec l'allocateur de
			 *        NKMemory. Ne fait rien si le pointeur est nul.
			 * @param ctx Le contexte de calcul à détruire.
			 */
			static void DestroyCompute(NkIComputeContext *ctx);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCONTEXTFACTORY_H__
