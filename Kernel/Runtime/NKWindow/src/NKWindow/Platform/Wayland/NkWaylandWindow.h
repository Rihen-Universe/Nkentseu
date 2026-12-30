/**
 * @file NkWaylandWindow.h
 * @brief Données Wayland de la fenêtre (NkWindow) : des données seulement.
 * @details Wayland platform data for NkWindow (data only)
 *
 *          Nouveaux champs ajoutés :
 *            - mPendingSizeRelease / mPendingMin* / mPendingMax* : gestion SetSize manuel
 *            - mVisible   : état de visibilité (attach/detach buffer)
 *            - mMouseX/Y  : position courante de la souris (SetMousePosition)
 *            - mMouseHidden / mMouseCaptured : état curseur
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWAYLANDWINDOW_H__
#define __NKENTSEU_NKWINDOW_NKWAYLANDWINDOW_H__

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/Core/NkSurfaceHint.h"
#include <cstdint>

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_WAYLAND)

struct wl_display;
struct wl_registry;
struct wl_compositor;
struct wl_shm;
struct wl_seat;
struct wl_data_device_manager;
struct wl_surface;
struct wl_pointer;
struct wl_cursor_theme;
struct wl_cursor;
struct wl_buffer;
struct xdg_wm_base;
struct xdg_surface;
struct xdg_toplevel;
struct zxdg_decoration_manager_v1;
struct zxdg_toplevel_decoration_v1;
struct libdecor;
struct libdecor_frame;

namespace nkentseu {

	class NkWaylandDropTarget;

	/// @brief Données de la fenêtre propres à cette plateforme.
	struct NkWindowData {
			// ----------------------------------------------------------------
			// Wayland globals
			// ----------------------------------------------------------------
			::wl_display *mDisplay = nullptr; ///< Connexion au compositeur.
			::wl_registry *mRegistry = nullptr; ///< Registre des objets globaux du compositeur.
			::wl_compositor *mCompositor = nullptr; ///< Compositeur : crée les surfaces.
			::wl_shm *mShm = nullptr; ///< Mémoire partagée, pour les tampons du rendu logiciel.
			::wl_seat *mSeat = nullptr; ///< Siège : clavier, souris, tactile.
			/// @brief Gestionnaire du glisser-déposer et du presse-papiers.
			::wl_data_device_manager *mDataDeviceManager = nullptr;

			// ----------------------------------------------------------------
			// Shell objects
			// ----------------------------------------------------------------
			::wl_surface *mSurface = nullptr; ///< Surface de la fenêtre.
			::xdg_wm_base *mWmBase = nullptr; ///< Base xdg-shell : donne le rôle de fenêtre à la surface.
			::xdg_surface *mXdgSurface = nullptr; ///< Rôle xdg de la surface.
			::xdg_toplevel *mXdgToplevel = nullptr; ///< Fenêtre de premier niveau (titre, taille, états).
			::libdecor *mLibdecor = nullptr; ///< Contexte libdecor ; nullptr si les décorations ne passent pas par lui.
			::libdecor_frame *mLibdecorFrame = nullptr; ///< Cadre libdecor de la fenêtre.
			bool mUsingLibdecor = false; ///< Vrai si les décorations sont dessinées par libdecor.

			// ----------------------------------------------------------------
			// Server-side decorations (xdg-decoration-unstable-v1)
			// ----------------------------------------------------------------
			/// @brief Gestionnaire des décorations côté serveur ; nullptr si le compositeur ne l'offre pas.
			::zxdg_decoration_manager_v1 *mDecorationManager = nullptr;
			::zxdg_toplevel_decoration_v1 *mToplevelDecoration = nullptr; ///< Décoration côté serveur de cette fenêtre.

			// ----------------------------------------------------------------
			// Curseur (wl_pointer vient de NkWaylandEventSystem)
			// On stocke ici une surface dédiée au curseur pour ShowMouse / curseur custom.
			// ----------------------------------------------------------------
			::wl_surface *mCursorSurface = nullptr; ///< Surface dédiée au curseur.
			::wl_cursor_theme *mCursorTheme = nullptr; ///< Thème de curseurs chargé.

			// ----------------------------------------------------------------
			// Software framebuffer (renderer software / buffer initial)
			// ----------------------------------------------------------------
			::wl_buffer *mBuffer = nullptr; ///< Tampon du rendu logiciel.
			void *mPixels = nullptr; ///< Pixels du tampon, projetés en mémoire.
			uint32_t mStride = 0; ///< Octets par ligne du tampon.

			// ----------------------------------------------------------------
			// wl_egl_window du contexte graphique (type opaque : on n'impose
			// pas <wayland-egl.h> a tout NKWindow).
			//
			// Il DOIT etre redimensionne DES LA RECEPTION du configure, pas a
			// la frame suivante : Mesa acquiert son tampon arriere pendant le
			// rendu, donc un redimensionnement arrive apres coup ne vaut que
			// pour la frame d'APRES. Entre les deux, eglSwapBuffers presente un
			// tampon a l'ANCIENNE taille alors que le compositeur en attend
			// une nouvelle -> xdg_wm_base error 4, fatale.
			// ----------------------------------------------------------------
			void *mEglWindow = nullptr; ///< Fenêtre EGL de la surface, opaque ici ; nullptr en rendu logiciel.

			// ----------------------------------------------------------------
			// Acquittement DIFFERE d'un configure qui change la taille.
			//
			// La contrainte de taille d'xdg_surface ne s'applique qu'A PARTIR
			// de l'acquittement. Or eglSwapBuffers attache le tampon DEJA
			// RENDU, valide, PUIS seulement reallouer pour la frame suivante
			// (verifie a la trace : attach(vieux) -> commit -> create_buffer).
			// Acquitter tout de suite rendait donc illegale une presentation
			// deja en vol, et le compositeur tuait la fenetre.
			//
			// En differant d'une frame : la presentation perimee a lieu sous
			// l'ANCIENNE configuration (legale), Mesa realloue apres ce commit,
			// puis on acquitte : la frame suivante part a la bonne taille.
			//
			// Le PREMIER configure (avant mappage) doit rester acquitte tout de
			// suite, sinon la fenetre n'apparait jamais.
			// ----------------------------------------------------------------
			uint32_t mPendingAckSerial = 0; ///< Numéro du configure à acquitter plus tard ; 0 : aucun en attente.
			int32_t mPendingAckDelay = 0; ///< Images à attendre avant d'acquitter.

			// ----------------------------------------------------------------
			// Dimensions courantes
			// ----------------------------------------------------------------
			uint32_t mWidth = 0; ///< Largeur courante, en pixels.
			uint32_t mHeight = 0; ///< Hauteur courante, en pixels.
			uint32_t mPrevWidth = 0; ///< Largeur précédente, pour détecter un changement de taille.
			uint32_t mPrevHeight = 0; ///< Hauteur précédente, pour détecter un changement de taille.

			// ----------------------------------------------------------------
			// Flags d'état
			// ----------------------------------------------------------------
			bool mConfigured = false; ///< Vrai une fois le premier configure reçu.
			bool mWantsClose = false; ///< Vrai si le compositeur a demandé la fermeture.
			bool mFullscreen = false; ///< Vrai si la fenêtre est en plein écran.
			/// @brief Etat MAXIMISE annonce par le compositeur (xdg_toplevel.configure).
			/// Il etait lu puis jete : IsMaximized() renvoyait `false` en dur, si
			/// bien que l'icone de la barre de titre ne changeait jamais et que
			/// Maximize() : qui BASCULE, ne pouvait plus restaurer la fenetre.
			bool mMaximized = false;
			/// @brief Vrai si un configure a changé la taille et que le redimensionnement reste à traiter.
			bool mPendingResize = false;
			bool mVisible = true; ///< Vrai si la fenêtre est visible.

			// ----------------------------------------------------------------
			// SetSize manuel : suggestion de taille au compositeur
			//
			// Flux :
			//   SetSize() → set_min=set_max=taille → commit
			//   OnToplevelConfigure() → mPendingResize = true
			//   PumpOS détecte mPendingSizeRelease → relâche les contraintes
			// ----------------------------------------------------------------
			bool mPendingSizeRelease = false; ///< Vrai si les contraintes posées par SetSize restent à relâcher.
			uint32_t mPendingMinW = 0; ///< Largeur minimale à rétablir au relâchement.
			uint32_t mPendingMinH = 0; ///< Hauteur minimale à rétablir au relâchement.
			uint32_t mPendingMaxW = 0; ///< Largeur maximale à rétablir au relâchement.
			uint32_t mPendingMaxH = 0; ///< Hauteur maximale à rétablir au relâchement.

			// ----------------------------------------------------------------
			// Souris
			// ----------------------------------------------------------------
			bool mMouseHidden = false; ///< Vrai si le curseur est masqué.
			bool mMouseCaptured = false; ///< Vrai si la souris est capturée.
			int32_t mMouseX = 0; ///< Dernière abscisse connue de la souris.
			int32_t mMouseY = 0; ///< Dernière ordonnée connue de la souris.

			// ----------------------------------------------------------------
			// Drag & drop
			// ----------------------------------------------------------------
			/// @brief Cible de dépôt de la fenêtre ; nullptr si le dépôt n'est pas activé.
			NkWaylandDropTarget *mDropTarget = nullptr;

			// ----------------------------------------------------------------
			// Surface hints applied at create-time (forwarded in NkSurfaceDesc)
			// ----------------------------------------------------------------
			NkSurfaceHints mAppliedHints{}; ///< Hints de surface appliqués à la création.
	};

	// Backend registry accessors
	class NkWindow;
	NkWindow *NkWaylandFindWindow(::wl_surface *surface);
	void NkWaylandRegisterWindow(::wl_surface *surface, NkWindow *win);
	// Confie le wl_egl_window a la fenetre proprietaire de `surface`, pour
	// qu'elle le redimensionne des la reception du configure (cf. mEglWindow).
	// Appele par le contexte OpenGL/EGL a la creation de la surface EGL.
	void NkWaylandSetEglWindow(::wl_surface *surface, void *eglWindow);
	// Retire ce wl_egl_window de TOUTE fenetre qui le reference, avant sa
	// destruction. Par valeur et non par surface : le contexte graphique ne
	// memorise pas la wl_surface, et laisser une reference pendante ferait
	// planter le prochain configure recu.
	void NkWaylandClearEglWindow(void *eglWindow);
	void NkWaylandUnregisterWindow(::wl_surface *surface);
	/// @brief Dernière fenêtre inscrite.
	/// @return La fenêtre, ou nullptr si aucune n'est inscrite.
	NkWindow *NkWaylandGetLastWindow();

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_WAYLAND

#endif // __NKENTSEU_NKWINDOW_NKWAYLANDWINDOW_H__
