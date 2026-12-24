// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkOpenGLContext.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le contexte graphique OpenGL, sur WGL, GLX, EGL, NSOpenGL ou WebGL selon la plateforme.
 * @ingroup CanvasModule
 */
// =============================================================================
// NkOpenGLContext.h
// Contexte OpenGL cross-plateforme.
// Aucun loader OpenGL n'est imposé; le runtime peut utiliser un loader externe.
// =============================================================================
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Core/NkSurfaceDesc.h"
#include "NkOpenGLContextData.h"
#include "NKContainers/Sequential/NkVector.h" // (03/12/2026, antialiasing-1) l'image gardee pour la capture

namespace nkentseu {

	/**
	 * @brief Le contexte OpenGL de NKCanvas : il crée le contexte du système (WGL sous Windows, GLX sous Xlib et XCB,
	 *        EGL sous Wayland, Android et HarmonyOS, NSOpenGL sous macOS, WebGL sous Emscripten ; sous iOS, InitEAGL
	 *        n'est pas écrit : il journalise une erreur et échoue), charge les fonctions, présente l'image et peut
	 *        garder la dernière image pour une capture.
	 * @ingroup CanvasModule
	 */
	class NkOpenGLContext final : public NkIGraphicsContext {
		public:
			NkOpenGLContext() = default;
			~NkOpenGLContext() override;

			// Interface NkIGraphicsContext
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

			// Multi-contexte : rendre courant pour le thread appelant
			bool MakeCurrent() override;
			void ReleaseCurrent() override;

			/**
			 * Recree la surface graphique a partir du native window courant de
			 * la fenetre. Utilise quand la surface OS a ete detruite/recreee
			 * sans que le contexte GL soit perdu — typiquement sur Android
			 * (APP_CMD_TERM_WINDOW puis APP_CMD_INIT_WINDOW au retour de
			 * foreground). Sur PC c'est un no-op (la surface n'est pas perdue).
			 * Le contexte/display/config EGL sont conserves, seul l'eglSurface
			 * est detruit puis re-cree avec le nouveau ANativeWindow.
			 * @return true si la surface a ete recreee avec succes.
			 */
			bool RecreateSurface(const NkWindow &window) override;

			// Crée un contexte fils partageant les textures/buffers (asset loader thread)
			// Caller prend ownership — nullptr si partage non supporté
			/**
			 * @brief Crée un second contexte qui partage les textures et les tampons de celui-ci (pour un fil de
			 *        chargement) : il est initialisé sur la fenêtre donnée avec la même description.
			 * @param window La fenêtre sur laquelle le contexte partagé est créé.
			 * @return Le contexte partagé, alloué par l'allocateur par défaut, dont l'appelant devient propriétaire ;
			 *         nullptr si ce contexte n'est pas valide ou si l'initialisation échoue.
			 */
			NkOpenGLContext *CreateSharedContext(const NkWindow &window);

			/**
			 * @brief (03/12/2026, antialiasing-1) LA CAPTURE EN OPENGL : avant, NkRenderWindow::Capture rendait false sur
			 * OpenGL, OpenGL ES et WebGL (la note « la capture du kit ne marche que sur DX11 »), et le lissage de ces
			 * dorsaux ne se mesurait pas. `KeepLastFrame(true)` lit l'image JUSTE AVANT sa presentation
			 * (glReadPixels sur le tampon arriere : apres l'echange, son contenu n'est plus defini), resolue si la
			 * surface est multi-echantillonnee. Le cout (une synchronisation) n'est paye qu'apres la demande :
			 * --capture, ou un banc. Meme contrat que NkMetalContext::KeepLastFrame.
			 * @param keep Vrai pour lire l'image avant chaque présentation (glReadPixels), faux pour arrêter.
			 */
			void KeepLastFrame(bool keep);
			/**
			 * @brief L'image gardee, en RGBA8, rangee de HAUT en bas. Faux tant qu'aucune image n'a ete lue.
			 * @param rgba Reçoit une copie des pixels, 4 octets par pixel, rangée du haut vers le bas.
			 * @param width Reçoit la largeur de l'image gardée, en pixels.
			 * @param height Reçoit la hauteur de l'image gardée, en pixels.
			 * @return Vrai si une image a été gardée ; faux sinon, et les trois sorties ne sont pas touchées.
			 */
			bool ReadLastFrame(NkVector<uint8> &rgba, uint32 &width, uint32 &height) const;
			/**
			 * @brief Les echantillons du tampon par defaut, tels que le pilote les a donnes (GL_SAMPLES) : 0 ou 1 sans MSAA.
			 * @return Le nombre d'échantillons rapporté par le pilote ; 0 tant qu'il n'a pas été lu.
			 */
			int32 EchantillonsObtenus() const noexcept {
				return mEchantillonsObtenus;
			}

		private:
			void GarderImageAvantPresentation();
			bool mGarderImage = false;
			NkVector<uint8> mDerniereImage;
			uint32 mDerniereLargeur = 0;
			uint32 mDerniereHauteur = 0;
			int32 mEchantillonsObtenus = 0;
			bool LoadOpenGLEntryPoints(const NkOpenGLDesc &gl);
			void FillInfo();

#if defined(NKENTSEU_PLATFORM_WINDOWS)
			bool InitWGL(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownWGL();
			void SwapWGL();
			void SetVSyncWGL(bool);
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)
			bool InitGLX(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownGLX();
			void SwapGLX();
			void SetVSyncGLX(bool);
#elif defined(NKENTSEU_WINDOWING_WAYLAND) || defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_HARMONYOS)
			bool InitEGL(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownEGL();
			void SwapEGL();
			void SetVSyncEGL(bool);
#elif defined(NKENTSEU_PLATFORM_MACOS)
			bool InitNSGL(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownNSGL();
			void SwapNSGL();
#elif defined(NKENTSEU_PLATFORM_IOS)
			bool InitEAGL(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownEAGL();
			void SwapEAGL();
#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			bool InitWebGL(const NkSurfaceDesc &s, const NkOpenGLDesc &gl);
			void ShutdownWebGL();
			void SwapWebGL();
#endif

			NkOpenGLContextData mData;
			NkContextDesc mDesc;
			bool mIsValid = false;
			bool mVSync = true;
			// Wayland : sauter la PRESENTATION suivant un redimensionnement.
			//
			// Mesa acquiert son tampon arriere au debut du rendu. Quand un
			// configure change la taille en cours de frame, wl_egl_window_resize
			// ne vaut que pour l'acquisition SUIVANTE : la frame en vol porte
			// encore l'ancienne taille. La presenter apres avoir acquitte le
			// configure viole le contrat xdg_surface, et le compositeur TUE la
			// fenetre (xdg_wm_base error 4 « buffer does not match the
			// configured maximized state »).
			//
			// On saute donc cette presentation : pas de commit = pas de
			// violation. La frame suivante, rendue a la bonne taille, est
			// presentee normalement — un saut invisible a l'oeil.
			bool mSkipNextPresent = false;
			NkOpenGLContext *mSharedParent = nullptr; // nullptr = contexte primaire
	};

} // namespace nkentseu
