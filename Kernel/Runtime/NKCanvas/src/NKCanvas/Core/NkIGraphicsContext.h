/**
 * @file NkIGraphicsContext.h
 * @brief L'interface des contextes graphiques, commune aux backends : image, présentation, redimensionnement,
 *        synchronisation verticale, informations.
 * @details Interface abstraite contexte graphique + compute
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKIGRAPHICSCONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKIGRAPHICSCONTEXT_H__
#include "NkContextDesc.h"
#include "NkContextInfo.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Functional/NkFunction.h"

namespace nkentseu {

	class NkWindow;

	// =========================================================================
	// Callbacks de recréation de swapchain : inspirés de l'ancien VulkanContext
	// (m_CleanList / m_RecreateList). Utilise NkFunction (custom, sans STL).
	//   AddCleanUpCallback  → appelé AVANT la destruction (détruire pipelines, etc.)
	//   AddRecreateCallback → appelé APRÈS la recréation (reconstruire pipelines, etc.)
	// Retourne un handle pour pouvoir supprimer le callback plus tard.
	// =========================================================================
	/**
	 * @typedef NkSwapchainCallbackHandle
	 * @brief L'identifiant d'un rappel de recréation de la chaîne d'échange, pour le retirer ensuite ;
	 *        NK_INVALID_CALLBACK_HANDLE (0) quand rien n'a été inscrit.
	 */
	using NkSwapchainCallbackHandle = uint32;
	/// @brief Poignée de rappel qui ne désigne rien.
	static constexpr NkSwapchainCallbackHandle NK_INVALID_CALLBACK_HANDLE = 0;
	/**
	 * @typedef NkSwapchainCleanFn
	 * @brief Le rappel appelé AVANT la destruction de la chaîne d'échange (pour détruire pipelines et cibles qui en
	 *        dépendent) ; sans argument, il accepte les lambdas avec captures.
	 */
	using NkSwapchainCleanFn = NkFunction<void()>; // appel sans argument : supporte lambdas et captures
	/**
	 * @typedef NkSwapchainRecreateFn
	 * @brief Le rappel appelé APRÈS la recréation de la chaîne d'échange (pour reconstruire ce qui en dépend) ; sans
	 *        argument.
	 */
	using NkSwapchainRecreateFn = NkFunction<void()>;

	/**
	 * @class NkIGraphicsContext
	 * @brief L'interface d'un contexte graphique de NKCanvas : création sur une fenêtre, trame (BeginFrame, EndFrame,
	 *        Present), redimensionnement et recréation de surface, synchronisation verticale, rappels de recréation de
	 *        la chaîne d'échange, informations, accès natif et calcul. Implémentée par les contextes OpenGL, Vulkan,
	 *        DirectX 11 et 12, Metal et logiciel ; créée par NkContextFactory.
	 * @ingroup CanvasModule
	 */
	class NkIGraphicsContext {
		public:
			/// @brief Détruit l'objet et libère ses ressources.
			virtual ~NkIGraphicsContext() = default;

			// Cycle de vie
			/**
			 * @fn Initialize
			 * @brief Crée le contexte sur la fenêtre donnée.
			 * @param window La fenêtre dont le contexte prend la surface.
			 * @param desc La description du contexte ; seuls les réglages de son API servent.
			 * @return Vrai si le contexte est prêt.
			 */
			virtual bool Initialize(const NkWindow &window, const NkContextDesc &desc) = 0;
			/**
			 * @fn Shutdown
			 * @brief Détruit le contexte et ses ressources ; IsValid devient faux.
			 */
			virtual void Shutdown() = 0;
			/**
			 * @fn IsValid
			 * @brief Dit si le contexte est prêt à rendre.
			 * @return Vrai après un Initialize réussi et avant Shutdown.
			 */
			virtual bool IsValid() const = 0;

			// Boucle de rendu
			/**
			 * @fn BeginFrame
			 * @brief Ouvre une trame : acquiert l'image de la chaîne et prépare l'enregistrement.
			 * @return Vrai si la trame peut être dessinée ; faux si l'image n'a pu être acquise (fenêtre réduite,
			 *         surface perdue...), et rien ne doit alors être dessiné.
			 */
			virtual bool BeginFrame() = 0;
			/**
			 * @fn EndFrame
			 * @brief Ferme l'enregistrement de la trame et l'envoie au GPU.
			 */
			virtual void EndFrame() = 0;
			/**
			 * @fn Present
			 * @brief Présente l'image de la trame à l'écran.
			 */
			virtual void Present() = 0;

			// Couleur de clear (0..1) utilisee par BeginFrame pour le render pass.
			// No-op par defaut : OpenGL/DX clearent via le renderer (glClearColor /
			// ClearRenderTargetView). Vulkan/Software, eux, clearent dans BeginFrame
			// (render pass loadOp / back-buffer CPU) et ont besoin de cette couleur
			// AVANT BeginFrame -> NkRenderWindow::Clear l'appelle. Sans ca, leur fond
			// reste une couleur en dur (gris) au lieu de celle demandee par la scene.
			/**
			 * @fn SetClearColor
			 * @brief La couleur de fond (0..1) que BeginFrame utilise pour vider l'image. Sans effet par défaut :
			 *        OpenGL et DirectX vident par le moteur 2D ; Vulkan et le logiciel vident dans BeginFrame et ont
			 *        besoin de cette couleur avant (NkRenderWindow::Clear l'appelle).
			 */
			virtual void SetClearColor(float /*r*/, float /*g*/, float /*b*/, float /*a*/) {
			}

			// Rend le contexte courant pour le thread appelant (no-op sur les backends non-GL)
			/**
			 * @fn MakeCurrent
			 * @brief Rend le contexte courant pour le fil appelant (OpenGL) ; sans effet ailleurs.
			 * @return Vrai si le contexte est courant ; toujours vrai par défaut.
			 */
			virtual bool MakeCurrent() {
				return true;
			}

			/**
			 * @fn ReleaseCurrent
			 * @brief Libère le contexte courant du fil appelant (OpenGL) ; sans effet ailleurs.
			 */
			virtual void ReleaseCurrent() {
			}

			// Surface
			/**
			 * @fn OnResize
			 * @brief Suit le changement de taille de la fenêtre : recrée ou redimensionne la chaîne d'échange.
			 * @param width La nouvelle largeur, en pixels physiques.
			 * @param height La nouvelle hauteur, en pixels physiques.
			 * @return Vrai si la surface suit la nouvelle taille.
			 */
			virtual bool OnResize(uint32 width, uint32 height) = 0;

			/**
			 * @fn ChangeSamples
			 * @brief (03/12/2026) LE LISSAGE CHANGE EN COURS DE ROUTE (un menu du jeu, un script) : les
			 * echantillons du MSAA de la fenetre, 0 ou 1 = coupe. Rend les echantillons OBTENUS (1 = sans MSAA), ou -1
			 * quand ce dorsal ne sait pas les changer sans recreer la fenetre (le reglage vaut alors au prochain
			 * demarrage, et l'application le dit). DX11 recree sa cible ; OpenGL de bureau coupe ou rallume le MSAA de
			 * son tampon (GL_MULTISAMPLE), sans pouvoir depasser les echantillons obtenus a la creation.
			 * @return Le nombre d'échantillons obtenu (1 : sans MSAA), ou -1 si ce contexte ne sait pas le changer sans
			 *         recréer la fenêtre ; -1 par défaut.
			 */
			virtual int32 ChangeSamples(uint32 /*echantillons*/) {
				return -1;
			}

			// Recrée la surface de présentation à partir du native window courant.
			// Indispensable sur Android : au retour d'arrière-plan, l'ANativeWindow
			// est détruite puis recréée -> l'ancienne surface EGL devient invalide
			// (écran noir). Défaut : no-op (backends desktop sans ce besoin).
			/**
			 * @fn RecreateSurface
			 * @brief Recrée la surface de présentation depuis la fenêtre native actuelle, sans perdre le contexte
			 *        (Android : retour d'arrière-plan ; Wayland : redimensionnement). Sans effet par défaut.
			 * @return Vrai si la surface est recréée ; toujours vrai par défaut.
			 */
			virtual bool RecreateSurface(const NkWindow & /*window*/) {
				return true;
			}

			/**
			 * @fn SetVSync
			 * @brief Active ou coupe la synchronisation verticale.
			 * @param enabled Vrai pour la synchronisation verticale.
			 */
			virtual void SetVSync(bool enabled) = 0;
			/**
			 * @fn GetVSync
			 * @brief Dit si la synchronisation verticale est active.
			 * @return Vrai si elle est active.
			 */
			virtual bool GetVSync() const = 0;

			// Callbacks de recréation de swapchain (défaut : no-op pour les backends sans swapchain)
			/**
			 * @fn AddCleanUpCallback
			 * @brief Inscrit un rappel appelé avant chaque destruction de la chaîne d'échange. Seuls Vulkan et DirectX
			 *        12 en appellent ; ailleurs, rien n'est inscrit.
			 * @param fn Le rappel.
			 * @return L'identifiant du rappel ; NK_INVALID_CALLBACK_HANDLE si le contexte ne prend pas en charge les
			 *         rappels.
			 */
			virtual NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) {
				return NK_INVALID_CALLBACK_HANDLE;
			}

			/**
			 * @fn AddRecreateCallback
			 * @brief Inscrit un rappel appelé après chaque recréation de la chaîne d'échange. Seuls Vulkan et DirectX
			 *        12 en appellent ; ailleurs, rien n'est inscrit.
			 * @param fn Le rappel.
			 * @return L'identifiant du rappel ; NK_INVALID_CALLBACK_HANDLE si le contexte ne prend pas en charge les
			 *         rappels.
			 */
			virtual NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) {
				return NK_INVALID_CALLBACK_HANDLE;
			}

			/**
			 * @fn RemoveCleanUpCallback
			 * @brief Retire un rappel de destruction par son identifiant ; sans effet par défaut.
			 */
			virtual void RemoveCleanUpCallback(NkSwapchainCallbackHandle) {
			}

			/**
			 * @fn RemoveRecreateCallback
			 * @brief Retire un rappel de recréation par son identifiant ; sans effet par défaut.
			 */
			virtual void RemoveRecreateCallback(NkSwapchainCallbackHandle) {
			}

			// Infos
			/**
			 * @fn GetApi
			 * @brief L'API graphique du contexte.
			 * @return L'API, par exemple NK_GraphicsApi_Vulkan.
			 */
			virtual NkGraphicsApi GetApi() const = 0;
			/**
			 * @fn GetInfo
			 * @brief Les informations sur le contexte et la carte.
			 * @return Une copie de NkContextInfo (nom de la carte, version, mémoire...).
			 */
			virtual NkContextInfo GetInfo() const = 0;
			/**
			 * @fn GetDesc
			 * @brief La description donnée à Initialize.
			 * @return Une copie de la description.
			 */
			virtual NkContextDesc GetDesc() const = 0;

			// Accès natif opaque : caster via NkNativeContext::XXX()
			/**
			 * @fn GetNativeContextData
			 * @brief Les données natives du contexte, à convertir par les fonctions de NkNativeContextAccess.h.
			 * @return Un pointeur vers la structure de données propre à l'API (NkOpenGLContextData,
			 *         NkVulkanContextData...), gardée par le contexte.
			 */
			virtual void *GetNativeContextData() = 0;

			// Compute
			/**
			 * @fn SupportsCompute
			 * @brief Dit si ce contexte sait faire du calcul (compute) partagé.
			 * @return Vrai si un contexte de calcul peut être tiré de celui-ci (NkContextFactory::ComputeFromGraphics).
			 */
			virtual bool SupportsCompute() const = 0;
	};

	/**
	 * @typedef NkGraphicsContextPtr
	 * @brief Le pointeur unique d'un contexte graphique : il le libère par l'allocateur par défaut, celui de
	 *        NkContextFactory ; le destructeur du contexte appelle Shutdown s'il est encore valide.
	 */
	using NkGraphicsContextPtr = memory::NkUniquePtr<NkIGraphicsContext>;

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKIGRAPHICSCONTEXT_H__
