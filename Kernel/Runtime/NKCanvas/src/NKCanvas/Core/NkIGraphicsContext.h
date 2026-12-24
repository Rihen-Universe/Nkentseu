#pragma once
// NkIGraphicsContext.h — Interface abstraite contexte graphique + compute
#include "NkContextDesc.h"
#include "NkContextInfo.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Functional/NkFunction.h"

namespace nkentseu {

	class NkWindow;

	// =========================================================================
	// Callbacks de recréation de swapchain — inspirés de l'ancien VulkanContext
	// (m_CleanList / m_RecreateList). Utilise NkFunction (custom, sans STL).
	//   AddCleanUpCallback  → appelé AVANT la destruction (détruire pipelines, etc.)
	//   AddRecreateCallback → appelé APRÈS la recréation (reconstruire pipelines, etc.)
	// Retourne un handle pour pouvoir supprimer le callback plus tard.
	// =========================================================================
	/**
	 * @brief À ÉCRIRE
	 */
	using NkSwapchainCallbackHandle = uint32;
	static constexpr NkSwapchainCallbackHandle NK_INVALID_CALLBACK_HANDLE = 0;
	/**
	 * @brief À ÉCRIRE
	 */
	using NkSwapchainCleanFn = NkFunction<void()>; // appel sans argument — supporte lambdas et captures
	/**
	 * @brief À ÉCRIRE
	 */
	using NkSwapchainRecreateFn = NkFunction<void()>;

	/**
	 * @brief À ÉCRIRE
	 */
	class NkIGraphicsContext {
		public:
			virtual ~NkIGraphicsContext() = default;

			// Cycle de vie
			/**
			 * @brief À ÉCRIRE
			 * @param window À ÉCRIRE
			 * @param desc À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool Initialize(const NkWindow &window, const NkContextDesc &desc) = 0;
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void Shutdown() = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool IsValid() const = 0;

			// Boucle de rendu
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool BeginFrame() = 0;
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void EndFrame() = 0;
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void Present() = 0;

			// Couleur de clear (0..1) utilisee par BeginFrame pour le render pass.
			// No-op par defaut : OpenGL/DX clearent via le renderer (glClearColor /
			// ClearRenderTargetView). Vulkan/Software, eux, clearent dans BeginFrame
			// (render pass loadOp / back-buffer CPU) et ont besoin de cette couleur
			// AVANT BeginFrame -> NkRenderWindow::Clear l'appelle. Sans ca, leur fond
			// reste une couleur en dur (gris) au lieu de celle demandee par la scene.
			/**
			 * @brief À ÉCRIRE
			 */
			virtual void SetClearColor(float /*r*/, float /*g*/, float /*b*/, float /*a*/) {
			}

			// Rend le contexte courant pour le thread appelant (no-op sur les backends non-GL)
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool MakeCurrent() {
				return true;
			}

			/**
			 * @brief À ÉCRIRE
			 */
			virtual void ReleaseCurrent() {
			}

			// Surface
			/**
			 * @brief À ÉCRIRE
			 * @param width À ÉCRIRE
			 * @param height À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool OnResize(uint32 width, uint32 height) = 0;
			/**
			 * @brief (03/12/2026, antialiasing-1) LE LISSAGE CHANGE EN COURS DE ROUTE (un menu du jeu, un script) : les
			 * echantillons du MSAA de la fenetre, 0 ou 1 = coupe. Rend les echantillons OBTENUS (1 = sans MSAA), ou -1
			 * quand ce dorsal ne sait pas les changer sans recreer la fenetre (le reglage vaut alors au prochain
			 * demarrage, et l'application le dit). DX11 recree sa cible ; OpenGL de bureau coupe ou rallume le MSAA de
			 * son tampon (GL_MULTISAMPLE), sans pouvoir depasser les echantillons obtenus a la creation.
			 * @return À ÉCRIRE
			 */
			virtual int32 ChangerEchantillons(uint32 /*echantillons*/) {
				return -1;
			}

			// Recrée la surface de présentation à partir du native window courant.
			// Indispensable sur Android : au retour d'arrière-plan, l'ANativeWindow
			// est détruite puis recréée -> l'ancienne surface EGL devient invalide
			// (écran noir). Défaut : no-op (backends desktop sans ce besoin).
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool RecreateSurface(const NkWindow & /*window*/) {
				return true;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param enabled À ÉCRIRE
			 */
			virtual void SetVSync(bool enabled) = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool GetVSync() const = 0;

			// Callbacks de recréation de swapchain (défaut : no-op pour les backends sans swapchain)
			/**
			 * @brief À ÉCRIRE
			 * @param fn À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkSwapchainCallbackHandle AddCleanUpCallback(NkSwapchainCleanFn fn) {
				return NK_INVALID_CALLBACK_HANDLE;
			}

			/**
			 * @brief À ÉCRIRE
			 * @param fn À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkSwapchainCallbackHandle AddRecreateCallback(NkSwapchainRecreateFn fn) {
				return NK_INVALID_CALLBACK_HANDLE;
			}

			/**
			 * @brief À ÉCRIRE
			 */
			virtual void RemoveCleanUpCallback(NkSwapchainCallbackHandle) {
			}

			/**
			 * @brief À ÉCRIRE
			 */
			virtual void RemoveRecreateCallback(NkSwapchainCallbackHandle) {
			}

			// Infos
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkGraphicsApi GetApi() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkContextInfo GetInfo() const = 0;
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual NkContextDesc GetDesc() const = 0;

			// Accès natif opaque — caster via NkNativeContext::XXX()
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual void *GetNativeContextData() = 0;

			// Compute
			/**
			 * @brief À ÉCRIRE
			 * @return À ÉCRIRE
			 */
			virtual bool SupportsCompute() const = 0;
	};

	/**
	 * @brief À ÉCRIRE
	 */
	using NkGraphicsContextPtr = memory::NkUniquePtr<NkIGraphicsContext>;

} // namespace nkentseu
