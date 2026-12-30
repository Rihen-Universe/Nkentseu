/**
 * @file NkOpenGLContext.h
 * @brief Le contexte graphique OpenGL, sur WGL, GLX, EGL, NSOpenGL ou WebGL selon la plateforme.
 * @details Contexte OpenGL cross-plateforme.
 *          Aucun loader OpenGL n'est imposé; le runtime peut utiliser un loader externe.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLCONTEXT_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLCONTEXT_H__
#include "NKCanvas/Core/NkIGraphicsContext.h"
#include "NKCanvas/Core/NkSurfaceDesc.h"
#include "NkOpenGLContextData.h"
#include "NKContainers/Sequential/NkVector.h" // (03/12/2026) l'image gardee pour la capture

namespace nkentseu {

	/**
	 * @class NkOpenGLContext
	 * @brief Le contexte OpenGL de NKCanvas : il crée le contexte du système (WGL sous Windows, GLX sous Xlib et XCB,
	 *        EGL sous Wayland, Android et HarmonyOS, NSOpenGL sous macOS, WebGL sous Emscripten ; sous iOS, InitEAGL
	 *        n'est pas écrit : il journalise une erreur et échoue), charge les fonctions, présente l'image et peut
	 *        garder la dernière image pour une capture.
	 * @ingroup CanvasModule
	 */
	class NkOpenGLContext final : public NkIGraphicsContext {
		public:
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkOpenGLContext() = default;
			/// @brief Détruit l'objet et libère ses ressources.
			~NkOpenGLContext() override;

			/// @brief Interface NkIGraphicsContext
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

			/// @brief Multi-contexte : rendre courant pour le thread appelant
			bool MakeCurrent() override;
			/// @brief Détache le contexte du fil appelant.
			void ReleaseCurrent() override;

			/**
			 * @brief Recree la surface graphique a partir du native window courant de
			 * la fenetre. Utilise quand la surface OS a ete detruite/recreee
			 * sans que le contexte GL soit perdu : typiquement sur Android
			 * (APP_CMD_TERM_WINDOW puis APP_CMD_INIT_WINDOW au retour de
			 * foreground). Sur PC c'est un no-op (la surface n'est pas perdue).
			 * Le contexte/display/config EGL sont conserves, seul l'eglSurface
			 * est detruit puis re-cree avec le nouveau ANativeWindow.
			 * @return true si la surface a ete recreee avec succes.
			 */
			bool RecreateSurface(const NkWindow &window) override;

			// Crée un contexte fils partageant les textures/buffers (asset loader thread)
			// Caller prend ownership : nullptr si partage non supporté
			/**
			 * @fn CreateSharedContext
			 * @brief Crée un second contexte qui partage les textures et les tampons de celui-ci (pour un fil de
			 *        chargement) : il est initialisé sur la fenêtre donnée avec la même description.
			 * @param window La fenêtre sur laquelle le contexte partagé est créé.
			 * @return Le contexte partagé, alloué par l'allocateur par défaut, dont l'appelant devient propriétaire ;
			 *         nullptr si ce contexte n'est pas valide ou si l'initialisation échoue.
			 */
			NkOpenGLContext *CreateSharedContext(const NkWindow &window);

			/**
			 * @fn KeepLastFrame
			 * @brief (03/12/2026) LA CAPTURE EN OPENGL : avant, NkRenderWindow::Capture rendait false
			 * sur OpenGL, OpenGL ES et WebGL (la note « la capture du kit ne marche que sur DX11 »), et le lissage de
			 * ces dorsaux ne se mesurait pas. `KeepLastFrame(true)` lit l'image JUSTE AVANT sa presentation
			 * (glReadPixels sur le tampon arriere : apres l'echange, son contenu n'est plus defini), resolue si la
			 * surface est multi-echantillonnee. Le cout (une synchronisation) n'est paye qu'apres la demande :
			 * --capture, ou un banc. Meme contrat que NkMetalContext::KeepLastFrame.
			 * @param keep Vrai pour lire l'image avant chaque présentation (glReadPixels), faux pour arrêter.
			 */
			void KeepLastFrame(bool keep);
			/**
			 * @fn ReadLastFrame
			 * @brief L'image gardee, en RGBA8, rangee de HAUT en bas. Faux tant qu'aucune image n'a ete lue.
			 * @param rgba Reçoit une copie des pixels, 4 octets par pixel, rangée du haut vers le bas.
			 * @param width Reçoit la largeur de l'image gardée, en pixels.
			 * @param height Reçoit la hauteur de l'image gardée, en pixels.
			 * @return Vrai si une image a été gardée ; faux sinon, et les trois sorties ne sont pas touchées.
			 */
			bool ReadLastFrame(NkVector<uint8> &rgba, uint32 &width, uint32 &height) const;

			/**
			 * @fn ObtainedSamples
			 * @brief Les echantillons du tampon par defaut, tels que le pilote les a donnes (GL_SAMPLES) : 0 ou 1 sans
			 * MSAA.
			 * @return Le nombre d'échantillons rapporté par le pilote ; 0 tant qu'il n'a pas été lu.
			 */
			int32 ObtainedSamples() const noexcept {
				return mObtainedSamples;
			}

		private:
			void KeepImageBeforePresent();
			bool mKeepImage = false;
			NkVector<uint8> mLastImage;
			uint32 mLastWidth = 0;
			uint32 mLastHeight = 0;
			int32 mObtainedSamples = 0;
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
			// presentee normalement : un saut invisible a l'oeil.
			bool mSkipNextPresent = false;
			NkOpenGLContext *mSharedParent = nullptr; // nullptr = contexte primaire
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLCONTEXT_H__
