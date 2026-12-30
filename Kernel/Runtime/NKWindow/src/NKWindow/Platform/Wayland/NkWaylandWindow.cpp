// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWaylandWindow.cpp - NkWindow implementation for Wayland
//
// Toutes les méthodes sont fonctionnelles :
//   - Create()         : connexion, globals, shell, décorations SSD, SHM buffer
//   - Close()          : nettoyage complet ordonné
//   - SetSize()        : suggestion au compositeur via contraintes min/max
//   - SetVisible()     : attach/detach buffer
//   - SetFullscreen()  : set/unset fullscreen
//   - Minimize()       : set_minimized
//   - Maximize()       : set_maximized / unset_maximized
//   - Restore()        : unset_maximized + unset_fullscreen si nécessaire
//   - SetTitle()       : xdg_toplevel_set_title
//   - SetMousePosition(): mémorisation (warp non standard sur Wayland)
//   - ShowMouse()      : mémorisation — curseur appliqué dans EventSystem
//   - CaptureMouse()   : mémorisation best-effort
//   - GetDpiScale()    : depuis wl_output scale ou DPI physique
//   - GetDisplaySize() : depuis wl_output mode courant
//   - GetSurfaceDesc() : surface descriptor pour le renderer
//   - Synchronisation complète entre mData et mConfig (v2)
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/Core/NkWindowAudit.h" // refus NOMME (curseur, 26/09)

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_WAYLAND)

#include "NKWindow/Platform/Wayland/NkWaylandWindow.h"
#include "NKWindow/Platform/Wayland/NkWaylandDropTarget.h"
#include "NKWindow/Platform/Wayland/NkWaylandEventSystem.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkSystemEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkUtils.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)

#include <wayland-client.h>
#include <wayland-cursor.h>

// wl_egl_window_resize : necessaire pour redimensionner la surface EGL DES la
// reception du configure (cf. NkWindowData::mEglWindow).
//
// ATTENTION au nom de la macro : NKENTSEU_HAS_WAYLAND_EGL n'est defini QUE
// dans NkContext.cpp. L'employer ici la ferait valoir 0, et tout le bloc
// deviendrait du code mort compilant sans broncher — un correctif inerte,
// exactement le piege deja rencontre avec les defines de backend.
#if __has_include(<wayland-egl.h>)
#include <wayland-egl.h>
#define NKENTSEU_WL_WINDOW_HAS_EGL 1
#else
#define NKENTSEU_WL_WINDOW_HAS_EGL 0
#endif

#if __has_include("xdg-decoration-client-protocol.h")
#include "xdg-decoration-client-protocol.h"
#elif __has_include(<xdg-decoration-client-protocol.h>)
#include <xdg-decoration-client-protocol.h>
#endif

#if __has_include("xdg-shell-client-protocol.h")
#include "xdg-shell-client-protocol.h"
#elif __has_include(<xdg-shell-client-protocol.h>)
#include <xdg-shell-client-protocol.h>
#elif __has_include(<wayland-xdg-shell-client-protocol.h>)
#include <wayland-xdg-shell-client-protocol.h>
#else
#error "Missing xdg-shell client protocol header. Generate it with wayland-scanner."
#endif

#if defined(NKENTSEU_WAYLAND_LIBDECOR) && __has_include("libdecor.h")
#include "libdecor.h"
#define NKENTSEU_HAS_LIBDECOR 1
#elif defined(NKENTSEU_WAYLAND_LIBDECOR) && __has_include(<libdecor.h>)
#include <libdecor.h>
#define NKENTSEU_HAS_LIBDECOR 1
#elif defined(NKENTSEU_WAYLAND_LIBDECOR) && __has_include(<libdecor-0/libdecor.h>)
#include <libdecor-0/libdecor.h>
#define NKENTSEU_HAS_LIBDECOR 1
#else
#define NKENTSEU_HAS_LIBDECOR 0
#endif

#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace nkentseu {

	// Diagnostic protocole Wayland, SILENCIEUX par defaut.
	//
	// Active par NK_WAYLAND_TRACE=1. Passe par fprintf/fflush et NON par le
	// logger : celui-ci cesse d'emettre apres l'initialisation, ce qui a fait
	// croire pendant trois correctifs que les gestionnaires de configure ne
	// tournaient pas — alors qu'ils tournaient. Garde ici pour la session
	// dediee qui reste a faire sur l'erreur xdg_wm_base 4.
	static bool NkWlTrace() {
		static const bool on = (::getenv("NK_WAYLAND_TRACE") != nullptr);
		return on;
	}

	using namespace math;

	// =========================================================================
	// wl_output info (DPI, résolution display) — suivi multi-écrans
	//
	// Wayland expose un wl_output par moniteur physique. Le registry les annonce
	// via global/global_remove. Chaque wl_output fournit via son listener :
	//   - geometry : x/y (position dans l'espace global), physWidth/physHeight
	//                (millimètres), make/model (→ nom lisible)
	//   - mode     : width/height (pixels) + refresh (mHz → /1000 pour Hz)
	//   - scale    : facteur entier (→ dpiScale ; dpiX/Y = scale * 96)
	//
	// Wayland n'a pas de notion stricte de moniteur « primaire » : on considère
	// primaire le premier output énuméré ou celui positionné à (0,0).
	// =========================================================================

	struct NkWaylandOutputInfo {
			::wl_output *output = nullptr;
			uint32_t registryName = 0; // identifiant global wl_registry (pour remove)
			int32_t posX = 0;
			int32_t posY = 0;
			int32_t width = 1920;		// pixels (mode courant)
			int32_t height = 1080;		// pixels (mode courant)
			int32_t physWidth = 0;		// millimètres
			int32_t physHeight = 0;		// millimètres
			int32_t scale = 1;			// facteur d'échelle entier
			int32_t refreshMHz = 60000; // mHz (millihertz) — /1000 pour Hz
			char name[64] = {};			// "make model"
			bool announced = false;		// ADDED déjà émis (après 1er done)
	};

	// Vrai une fois la 1re fenêtre créée : distingue les outputs présents au
	// démarrage (énumération initiale, pas d'event) des hot-plugs ultérieurs.
	static bool gOutputsBootstrapped = false;

	// Déclarations anticipées (définies plus bas).
	static int32 IndexOfOutput(const NkWaylandOutputInfo *o);

	// List des outputs connus. Pointeurs stables (alloués via NKMemory) car le
	// listener wl_output capture l'adresse via le pointeur `data`.
	static NkVector<NkWaylandOutputInfo *> &WaylandOutputs() {
		static NkVector<NkWaylandOutputInfo *> sOutputs;
		return sOutputs;
	}

	// Output « courant » suivi via wl_surface.enter / leave (la surface peut
	// chevaucher plusieurs écrans ; on retient le dernier entré).
	static NkWaylandOutputInfo *gCurrentOutput = nullptr;

	// Accès au premier output (compat GetDpiScale / GetDisplaySize historiques).
	static const NkWaylandOutputInfo *PrimaryOutput() {
		auto &outs = WaylandOutputs();
		if (outs.Empty())
			return nullptr;
		// Priorité à l'output positionné à (0,0) s'il existe.
		for (usize i = 0; i < outs.Size(); ++i) {
			if (outs[i]->posX == 0 && outs[i]->posY == 0)
				return outs[i];
		}
		return outs[0];
	}

	// Remplit un NkDisplayInfo depuis un output suivi.
	static NkDisplayInfo WaylandFillDisplayInfo(const NkWaylandOutputInfo *o, uint32 index) {
		NkDisplayInfo info;
		info.index = index;
		if (!o)
			return info;

		const int32 scale = o->scale > 0 ? o->scale : 1;
		// Le mode wl_output donne la résolution en pixels physiques réels.
		const uint32 px = static_cast<uint32>(o->width > 0 ? o->width : 1920);
		const uint32 py = static_cast<uint32>(o->height > 0 ? o->height : 1080);

		info.posX = o->posX;
		info.posY = o->posY;
		info.physWidth = px; // pixels physiques (mode)
		info.physHeight = py;
		info.width = px / static_cast<uint32>(scale); // pixels logiques
		info.height = py / static_cast<uint32>(scale);
		info.refreshRate = static_cast<uint32>(o->refreshMHz > 0 ? (o->refreshMHz + 500) / 1000 : 60);
		info.dpiScale = static_cast<float32>(scale);
		info.dpiX = info.dpiScale * 96.0f;
		info.dpiY = info.dpiScale * 96.0f;
		// Primaire : output à l'origine (0,0). Heuristique Wayland.
		info.isPrimary = (o->posX == 0 && o->posY == 0);

		usize n = 0;
		while (n < sizeof(info.name) - 1 && o->name[n] != '\0') {
			info.name[n] = o->name[n];
			++n;
		}
		info.name[n] = '\0';
		return info;
	}

	// Émet un NkSystemDisplayEvent (hot-plug). Sans-effet si l'event system
	// n'est pas initialisé (ex. énumération initiale pendant Create()).
	static void EmitDisplayEvent(NkDisplayChange change, const NkWaylandOutputInfo *o, uint32 index) {
		if (!NkWESystem::Instance().IsInitialised())
			return;
		NkDisplayInfo info = WaylandFillDisplayInfo(o, index);
		NkSystemDisplayEvent evt(change, info, 0);
		NkWESystem::Events().Enqueue_Public(evt, 0);
	}

	static void OnOutputGeometry(void *data, ::wl_output * /*output*/, int32_t x, int32_t y, int32_t physWidth,
								 int32_t physHeight, int32_t /*subpixel*/, const char *make, const char *model,
								 int32_t /*transform*/) {
		auto *info = static_cast<NkWaylandOutputInfo *>(data);
		info->posX = x;
		info->posY = y;
		info->physWidth = physWidth;
		info->physHeight = physHeight;

		// Nom lisible : "make model" (tronqué au buffer).
		memory::NkMemSet(info->name, 0, sizeof(info->name));
		usize w = 0;
		const auto append = [&](const char *s) {
			if (!s)
				return;
			while (*s && w < sizeof(info->name) - 1)
				info->name[w++] = *s++;
		};
		append(make);
		if (w > 0 && w < sizeof(info->name) - 1 && model && *model) {
			info->name[w++] = ' ';
		}
		append(model);
		info->name[w] = '\0';
	}

	static void OnOutputMode(void *data, ::wl_output * /*output*/, uint32_t flags, int32_t width, int32_t height,
							 int32_t refresh) {
		auto *info = static_cast<NkWaylandOutputInfo *>(data);
		if (flags & WL_OUTPUT_MODE_CURRENT) {
			info->width = width;
			info->height = height;
			info->refreshMHz = refresh; // déjà en mHz
		}
	}

	static void OnOutputDone(void *data, ::wl_output *) {
		auto *info = static_cast<NkWaylandOutputInfo *>(data);
		// done = toutes les propriétés (geometry/mode/scale) sont à jour.
		// On émet ADDED ici (info complète) uniquement pour les hot-plugs
		// survenus après le bootstrap initial.
		if (!info->announced) {
			info->announced = true;
			if (gOutputsBootstrapped) {
				const int32 idx = IndexOfOutput(info);
				EmitDisplayEvent(NkDisplayChange::NK_DisplayChange_Added, info,
								 idx >= 0 ? static_cast<uint32>(idx) : 0u);
			}
		}
	}

	static void OnOutputScale(void *data, ::wl_output * /*output*/, int32_t scale) {
		static_cast<NkWaylandOutputInfo *>(data)->scale = scale > 0 ? scale : 1;
	}

	static const ::wl_output_listener kOutputListener = {
		OnOutputGeometry,
		OnOutputMode,
		OnOutputDone,
		OnOutputScale,
	};

	// Recherche d'un output suivi par son pointeur wl_output natif.
	static NkWaylandOutputInfo *FindOutput(::wl_output *output) {
		auto &outs = WaylandOutputs();
		for (usize i = 0; i < outs.Size(); ++i) {
			if (outs[i]->output == output)
				return outs[i];
		}
		return nullptr;
	}

	// Index d'un output suivi (dans WaylandOutputs), -1 si introuvable.
	static int32 IndexOfOutput(const NkWaylandOutputInfo *o) {
		auto &outs = WaylandOutputs();
		for (usize i = 0; i < outs.Size(); ++i) {
			if (outs[i] == o)
				return static_cast<int32>(i);
		}
		return -1;
	}

	// =========================================================================
	// wl_surface listener (enter / leave) — suivi de l'output courant
	//
	// Le compositeur signale via surface.enter/leave sur quel(s) wl_output la
	// surface est affichée. On retient le dernier output entré pour
	// GetCurrentMonitor.
	// =========================================================================

	static void OnSurfaceEnter(void * /*data*/, ::wl_surface * /*surface*/, ::wl_output *output) {
		if (auto *info = FindOutput(output)) {
			gCurrentOutput = info;
		}
	}

	static void OnSurfaceLeave(void * /*data*/, ::wl_surface * /*surface*/, ::wl_output *output) {
		if (gCurrentOutput && gCurrentOutput->output == output) {
			gCurrentOutput = nullptr;
		}
	}

	static const ::wl_surface_listener kSurfaceListener = {
		OnSurfaceEnter,
		OnSurfaceLeave,
	};

	// =========================================================================
	// Surface registry : wl_surface -> NkWindow*
	// =========================================================================

	static NkWindow *sLastWindow = nullptr;

	static NkUnorderedMap<::wl_surface *, NkWindow *> &WaylandSurfaceMap() {
		static NkUnorderedMap<::wl_surface *, NkWindow *> sMap;
		if (sMap.BucketCount() == 0) {
			sMap.Rehash(32);
		}
		return sMap;
	}

	NkWindow *NkWaylandFindWindow(::wl_surface *surface) {
		auto *win = WaylandSurfaceMap().Find(surface);
		return win ? *win : nullptr;
	}

	void NkWaylandRegisterWindow(::wl_surface *surface, NkWindow *win) {
		if (!surface || !win)
			return;
		WaylandSurfaceMap()[surface] = win;
		sLastWindow = win;
	}

	void NkWaylandSetEglWindow(::wl_surface *surface, void *eglWindow) {
		if (NkWindow *win = NkWaylandFindWindow(surface))
			win->mData.mEglWindow = eglWindow;
	}

	void NkWaylandClearEglWindow(void *eglWindow) {
		if (!eglWindow)
			return;
		// ForEach : l'API d'iteration de NkUnorderedMap (pas de for-range).
		WaylandSurfaceMap().ForEach([eglWindow](::wl_surface *, NkWindow *win) {
			if (win && win->mData.mEglWindow == eglWindow)
				win->mData.mEglWindow = nullptr;
		});
	}

	void NkWaylandUnregisterWindow(::wl_surface *surface) {
		auto &map = WaylandSurfaceMap();
		auto *win = map.Find(surface);
		if (!win)
			return;

		NkWindow *w = *win;
		map.Erase(surface);

		if (sLastWindow == w) {
			NkWindow *first = nullptr;
			map.ForEach([&](::wl_surface *const &, NkWindow *&v) {
				if (!first)
					first = v;
			});
			sLastWindow = first;
		}
	}

	NkWindow *NkWaylandGetLastWindow() {
		return sLastWindow;
	}

	// =========================================================================
	// Registry listener
	// =========================================================================

	static void OnRegistryGlobal(void *data, ::wl_registry *registry, uint32_t name, const char *iface,
								 uint32_t version) {
		NkWindow *window = static_cast<NkWindow *>(data);

		if (::strcmp(iface, wl_compositor_interface.name) == 0) {
			const uint32_t bindVersion = version < 4u ? version : 4u;
			if (bindVersion > 0u) {
				window->mData.mCompositor = static_cast<::wl_compositor *>(
					wl_registry_bind(registry, name, &wl_compositor_interface, bindVersion));
			}

		} else if (::strcmp(iface, xdg_wm_base_interface.name) == 0) {
			const uint32_t bindVersion = version < 1u ? version : 1u;
			if (bindVersion > 0u) {
				window->mData.mWmBase =
					static_cast<::xdg_wm_base *>(wl_registry_bind(registry, name, &xdg_wm_base_interface, bindVersion));
			}

		} else if (::strcmp(iface, wl_shm_interface.name) == 0) {
			const uint32_t bindVersion = version < 1u ? version : 1u;
			if (bindVersion > 0u) {
				window->mData.mShm =
					static_cast<::wl_shm *>(wl_registry_bind(registry, name, &wl_shm_interface, bindVersion));
			}

		} else if (::strcmp(iface, wl_seat_interface.name) == 0) {
			const uint32_t bindVersion = version < 7u ? version : 7u;
			if (bindVersion > 0u) {
				window->mData.mSeat =
					static_cast<::wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, bindVersion));
			}
			if (window->mData.mSeat && NkWESystem::Instance().IsInitialised()) {
				NkWaylandAttachSeatListener(&NkWESystem::Events(), window->mData.mSeat);
			}

		} else if (::strcmp(iface, wl_data_device_manager_interface.name) == 0) {
			const uint32_t bindVersion = version < 3u ? version : 3u;
			if (bindVersion > 0u) {
				window->mData.mDataDeviceManager = static_cast<::wl_data_device_manager *>(
					wl_registry_bind(registry, name, &wl_data_device_manager_interface, bindVersion));
			}

		} else if (::strcmp(iface, wl_output_interface.name) == 0) {
			// Wayland expose un wl_output par moniteur : on les bind tous afin
			// de pouvoir énumérer l'ensemble des écrans.
			// Dédoublonnage par registryName : si une 2e fenêtre (donc une 2e
			// connexion display) ré-énumère les mêmes globals, on ne crée pas
			// de doublon dans WaylandOutputs().
			bool alreadyTracked = false;
			{
				auto &outs = WaylandOutputs();
				for (usize i = 0; i < outs.Size(); ++i) {
					if (outs[i]->registryName == name) {
						alreadyTracked = true;
						break;
					}
				}
			}
			const uint32_t bindVersion = version < 3u ? version : 3u;
			if (!alreadyTracked && bindVersion > 0u) {
				auto *info = memory::NkGetDefaultAllocator().New<NkWaylandOutputInfo>();
				info->registryName = name;
				info->output =
					static_cast<::wl_output *>(wl_registry_bind(registry, name, &wl_output_interface, bindVersion));
				if (info->output) {
					wl_output_add_listener(info->output, &kOutputListener, info);
					WaylandOutputs().PushBack(info);
					// L'event ADDED (hot-plug) est émis dans OnOutputDone, une
					// fois geometry/mode/scale renseignés (info complète).
				} else {
					memory::NkGetDefaultAllocator().Delete(info);
				}
			}

#if __has_include("xdg-decoration-client-protocol.h") || __has_include(<xdg-decoration-client-protocol.h>)
		} else if (::strcmp(iface, zxdg_decoration_manager_v1_interface.name) == 0) {
			const uint32_t bindVersion = version < 1u ? version : 1u;
			if (bindVersion > 0u) {
				window->mData.mDecorationManager = static_cast<::zxdg_decoration_manager_v1 *>(
					wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface, bindVersion));
			}
#endif
		}
	}

	static void OnRegistryGlobalRemove(void *, ::wl_registry *, uint32_t name) {
		// Hot-unplug : un global disparaît. Si c'est un wl_output suivi, on
		// l'enlève de la liste et on émet NK_DisplayChange_Removed.
		auto &outs = WaylandOutputs();
		for (usize i = 0; i < outs.Size(); ++i) {
			NkWaylandOutputInfo *info = outs[i];
			if (info->registryName != name)
				continue;

			EmitDisplayEvent(NkDisplayChange::NK_DisplayChange_Removed, info, static_cast<uint32>(i));

			if (gCurrentOutput == info)
				gCurrentOutput = nullptr;
			if (info->output) {
				wl_output_destroy(info->output);
			}
			memory::NkGetDefaultAllocator().Delete(info);
			outs.Erase(outs.Begin() + i);
			break;
		}
	}

	static const ::wl_registry_listener kRegistryListener = {
		OnRegistryGlobal,
		OnRegistryGlobalRemove,
	};

	// =========================================================================
	// xdg_wm_base listener (keepalive ping/pong)
	// =========================================================================

	static void OnWmBasePing(void *, ::xdg_wm_base *base, uint32_t serial) {
		xdg_wm_base_pong(base, serial);
	}

	static const ::xdg_wm_base_listener kWmBaseListener = {OnWmBasePing};

	// =========================================================================
	// xdg_surface listener
	// =========================================================================

	static void OnXdgSurfaceConfigure(void *data, ::xdg_surface *surface, uint32_t serial) {
		NkWindow *window = static_cast<NkWindow *>(data);

		// ── Acquitter TOUT DE SUITE, ou DIFFERER d'une frame ? ──────────────
		//
		// La contrainte de taille d'xdg_surface ne s'applique qu'A PARTIR de
		// l'acquittement. Or eglSwapBuffers attache le tampon DEJA RENDU,
		// valide, puis seulement realloue pour la frame suivante — verifie a
		// la trace : attach(vieux 1440x900) -> commit -> create_buffer(1920x1032).
		// Acquitter immediatement rendait donc ILLEGALE une presentation deja
		// en vol : « xdg_surface buffer does not match the configured
		// maximized state », fatale.
		//
		// On differe donc d'une frame quand la taille a change et que la
		// fenetre est deja mappee. Le PREMIER configure, lui, doit etre
		// acquitte sur-le-champ : sans cela la surface n'est jamais mappee et
		// la fenetre n'apparait pas.
		const bool firstConfigure = !window || !window->mData.mConfigured;
		const bool pendingSize = window && window->mData.mPendingResize;

		if (firstConfigure || !pendingSize) {
			if (NkWlTrace())
				std::fprintf(stderr, "[RAW] xdg_surface.configure serial=%u -> ack immediat\n", serial);
			xdg_surface_ack_configure(surface, serial);
			if (window) {
				window->mData.mPendingAckSerial = 0;
				window->mData.mPendingAckDelay = 0;
			}
		} else {
			// Un configure plus recent remplace le precedent : on n'acquitte
			// que le dernier, ce que le protocole autorise.
			window->mData.mPendingAckSerial = serial;
			window->mData.mPendingAckDelay = 1; // une frame de sursis
			if (NkWlTrace())
				std::fprintf(stderr, "[RAW] xdg_surface.configure serial=%u -> ack DIFFERE\n", serial);
		}

		if (window) {
			window->mData.mConfigured = true;
		}
	}

	static const ::xdg_surface_listener kXdgSurfaceListener = {
		OnXdgSurfaceConfigure,
	};

	static void ApplyConfiguredSize(NkWindow *window, uint32_t width, uint32_t height);

	// =========================================================================
	// xdg_toplevel listener
	// =========================================================================

	static void OnToplevelConfigure(void *data, ::xdg_toplevel * /*toplevel*/, int32_t width, int32_t height,
									::wl_array *states) {
		NkWindow *window = static_cast<NkWindow *>(data);
		logger.Warnf("[NkWayland][DBG] toplevel.configure: window=%p w=%d h=%d states=%p", static_cast<void *>(window),
					 width, height, static_cast<void *>(states));
		// Diagnostic BRUT, hors logger : ce dernier cesse d'emettre apres
		// l'initialisation, ce qui empeche de savoir si ce gestionnaire tourne.
		if (NkWlTrace())
			std::fprintf(stderr, "[RAW] toplevel.configure w=%d h=%d\n", width, height);

		// Lecture des états
		bool isFullscreen = false;
		bool isMaximized = false;
		if (states) {
			const uint32_t *s = static_cast<const uint32_t *>(states->data);
			const uint32 count = static_cast<uint32>(states->size / sizeof(uint32_t));
			for (uint32 i = 0; i < count; ++i) {
				if (s[i] == XDG_TOPLEVEL_STATE_FULLSCREEN)
					isFullscreen = true;
				if (s[i] == XDG_TOPLEVEL_STATE_MAXIMIZED)
					isMaximized = true;
			}
		}
		window->mData.mFullscreen = isFullscreen;
		// L'etat maximise etait LU puis JETE. Consequences : l'icone de la barre
		// de titre ne changeait jamais (elle doit montrer « restaurer » une fois
		// maximisee), et Maximize() — qui BASCULE — ne pouvait plus restaurer,
		// puisque IsMaximized() repondait toujours « non ». Sous Wayland c'est le
		// compositeur qui fait autorite sur cet etat.
		window->mData.mMaximized = isMaximized;

		// Mise à jour des dimensions si le compositeur en impose
		if (width > 0 && height > 0) {
			ApplyConfiguredSize(window, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
		}
		logger.Warn("[NkWayland][DBG] toplevel.configure done");
	}

	static void OnToplevelClose(void *data, ::xdg_toplevel * /*toplevel*/) {
		logger.Warn("[NkWayland][DBG] toplevel.close");
		static_cast<NkWindow *>(data)->mData.mWantsClose = true;
	}

	static void OnToplevelConfigureBounds(void * /*data*/, ::xdg_toplevel * /*toplevel*/, int32_t /*width*/,
										  int32_t /*height*/) {
		logger.Warn("[NkWayland][DBG] toplevel.configure_bounds");
		// Optional hint (xdg-shell v4+). We keep geometry control in
		// configure/apply path, so this is intentionally a no-op.
	}

	static const ::xdg_toplevel_listener kToplevelListener = {
		OnToplevelConfigure,
		OnToplevelClose,
		OnToplevelConfigureBounds,
	};

	static void ApplyConfiguredSize(NkWindow *window, uint32_t width, uint32_t height) {
		if (!window || width == 0 || height == 0)
			return;
		if (window->mData.mWidth != width || window->mData.mHeight != height) {
			window->mData.mPrevWidth = window->mData.mWidth;
			window->mData.mPrevHeight = window->mData.mHeight;
			window->mData.mPendingResize = true;
		}
		window->mData.mWidth = width;
		window->mData.mHeight = height;

		// Synchroniser la config (accesseur backend)
		window->ConfigData().width = width;
		window->ConfigData().height = height;

		// ── Redimensionner le wl_egl_window IMMEDIATEMENT ───────────────────
		//
		// Et non a la frame suivante, via le OnResize de l'application. Mesa
		// acquiert son tampon arriere PENDANT le rendu : un redimensionnement
		// arrive apres coup ne vaut donc que pour la frame d'APRES. Entre les
		// deux, eglSwapBuffers presente un tampon a l'ancienne taille alors
		// que le compositeur a deja configure la nouvelle.
		//
		// Trace observee (WAYLAND_DEBUG=1) apres une maximisation :
		//   xdg_toplevel.configure(1920, 1032) ... ack_configure
		//   -> wl_surface.attach(wl_buffer@22 = 1440x900) ; commit   [Mesa]
		//   -> wl_shm_pool.create_buffer(@27 = 1920x1032)            [trop tard]
		//   <- error 4 « buffer (1440 x 900) does not match the configured
		//      maximized state (1920 x 1032) »  -> FATALE, fenetre tuee.
		//
		// En redimensionnant ici, le prochain tampon acquis par Mesa a deja la
		// bonne taille. L'appel est sans effet si aucun contexte EGL n'a pris
		// la surface (mEglWindow nul) — cas des backends logiciel et X11.
#if NKENTSEU_WL_WINDOW_HAS_EGL
		if (window->mData.mEglWindow) {
			wl_egl_window_resize(static_cast<::wl_egl_window *>(window->mData.mEglWindow), static_cast<int>(width),
								 static_cast<int>(height), 0, 0);
			logger.Warnf("[NkWayland][DBG] wl_egl_window_resize %ux%u", width, height);
			if (NkWlTrace())
				std::fprintf(stderr, "[RAW] wl_egl_window_resize %ux%u\n", width, height);
		} else {
			// Trace explicite : sans elle, un enregistrement manque passerait
			// pour un correctif qui « ne marche pas », alors que le code n'est
			// simplement jamais atteint.
			logger.Warnf("[NkWayland][DBG] configure %ux%u SANS wl_egl_window enregistre", width, height);
		}
#else
		logger.Warn("[NkWayland][DBG] wayland-egl absent a la compilation : pas de resize EGL");
#endif
	}

	// =========================================================================
	// Decoration listener (SSD — server-side decorations)
	// =========================================================================

#if __has_include("xdg-decoration-client-protocol.h") || __has_include(<xdg-decoration-client-protocol.h>)
	static void OnToplevelDecorationConfigure(void * /*data*/, ::zxdg_toplevel_decoration_v1 * /*deco*/,
											  uint32_t mode) {
		if (mode == ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE) {
			logger.Warn("[NkWindow] Wayland: SSD refusees par le compositeur (CSD requis).");
		}
	}

	static const ::zxdg_toplevel_decoration_v1_listener kToplevelDecorationListener = {
		OnToplevelDecorationConfigure,
	};
#endif

#if NKENTSEU_HAS_LIBDECOR
	static void OnLibdecorError(::libdecor * /*context*/, enum libdecor_error /*error*/, const char *message) {
		if (message && *message) {
			logger.Warn("[NkWindow] Wayland/libdecor: {}", message);
		}
	}

	static libdecor_interface kLibdecorInterface = {OnLibdecorError};

	static void OnLibdecorConfigure(::libdecor_frame *frame, ::libdecor_configuration *configuration, void *userData) {
		auto *window = static_cast<NkWindow *>(userData);
		if (!window || !frame)
			return;

		int width = static_cast<int>(window->mData.mWidth ? window->mData.mWidth : 800u);
		int height = static_cast<int>(window->mData.mHeight ? window->mData.mHeight : 600u);

		if (configuration) {
			int cfgW = width;
			int cfgH = height;
			if (libdecor_configuration_get_content_size(configuration, frame, &cfgW, &cfgH)) {
				width = cfgW;
				height = cfgH;
			}
		}

		if (width > 0 && height > 0) {
			ApplyConfiguredSize(window, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
		}

		if (auto *state = libdecor_state_new(width, height)) {
			libdecor_frame_commit(frame, state, configuration);
			libdecor_state_free(state);
		}

		window->mData.mConfigured = true;
	}

	static void OnLibdecorClose(::libdecor_frame * /*frame*/, void *userData) {
		auto *window = static_cast<NkWindow *>(userData);
		if (!window)
			return;
		window->mData.mWantsClose = true;
	}

	static void OnLibdecorCommit(::libdecor_frame * /*frame*/, void * /*userData*/) {
	}

	static void OnLibdecorDismissPopup(::libdecor_frame * /*frame*/, const char * /*seatName*/, void * /*userData*/) {
	}

	static libdecor_frame_interface kLibdecorFrameInterface = {OnLibdecorConfigure, OnLibdecorClose, OnLibdecorCommit,
															   OnLibdecorDismissPopup};
#endif

	// =========================================================================
	// Shared-memory buffer helper
	// =========================================================================

	static ::wl_buffer *CreateShmBuffer(::wl_shm *shm, uint32_t width, uint32_t height, uint32_t stride,
										void **pixels) {
		if (pixels) {
			*pixels = nullptr;
		}

		const size_t size = static_cast<size_t>(stride) * height;

		char path[] = "/tmp/nk-wl-shm-XXXXXX";
		const int fd = mkstemp(path);
		if (fd < 0)
			return nullptr;
		unlink(path);

		if (ftruncate(fd, static_cast<off_t>(size)) < 0) {
			close(fd);
			return nullptr;
		}

		void *data = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		if (data == MAP_FAILED) {
			close(fd);
			return nullptr;
		}

		::wl_shm_pool *pool = wl_shm_create_pool(shm, fd, static_cast<int32_t>(size));
		if (!pool) {
			munmap(data, size);
			close(fd);
			return nullptr;
		}

		::wl_buffer *buf = wl_shm_pool_create_buffer(pool, 0, static_cast<int32_t>(width), static_cast<int32_t>(height),
													 static_cast<int32_t>(stride), WL_SHM_FORMAT_ARGB8888);
		wl_shm_pool_destroy(pool);
		close(fd);

		if (!buf) {
			munmap(data, size);
			return nullptr;
		}

		*pixels = data;
		return buf;
	}

	// =========================================================================
	// Nettoyage complet des ressources Wayland (ordre inverse de la création)
	// =========================================================================

	static void DestroyWaylandResources(NkWindowData &d) {
		const bool wasUsingLibdecor = d.mUsingLibdecor;

		// Buffer software
		if (d.mPixels && d.mBuffer) {
			munmap(d.mPixels, static_cast<size_t>(d.mStride) * d.mHeight);
			d.mPixels = nullptr;
		}
		if (d.mBuffer) {
			wl_buffer_destroy(d.mBuffer);
			d.mBuffer = nullptr;
		}

		// Curseur
		if (d.mCursorTheme) {
			wl_cursor_theme_destroy(d.mCursorTheme);
			d.mCursorTheme = nullptr;
		}
		if (d.mCursorSurface) {
			wl_surface_destroy(d.mCursorSurface);
			d.mCursorSurface = nullptr;
		}

		// Décorations SSD
#if __has_include("xdg-decoration-client-protocol.h") || __has_include(<xdg-decoration-client-protocol.h>)
		if (d.mToplevelDecoration) {
			zxdg_toplevel_decoration_v1_destroy(d.mToplevelDecoration);
			d.mToplevelDecoration = nullptr;
		}
		if (d.mDecorationManager) {
			zxdg_decoration_manager_v1_destroy(d.mDecorationManager);
			d.mDecorationManager = nullptr;
		}
#endif
#if NKENTSEU_HAS_LIBDECOR
		if (d.mLibdecorFrame) {
			libdecor_frame_unref(d.mLibdecorFrame);
			d.mLibdecorFrame = nullptr;
		}
		if (d.mLibdecor) {
			libdecor_unref(d.mLibdecor);
			d.mLibdecor = nullptr;
		}
		d.mUsingLibdecor = false;
#endif
		// Shell (ordre : toplevel → xdg_surface → surface → wm_base)
		if (!wasUsingLibdecor && d.mXdgToplevel) {
			xdg_toplevel_destroy(d.mXdgToplevel);
		}
		if (!wasUsingLibdecor && d.mXdgSurface) {
			xdg_surface_destroy(d.mXdgSurface);
		}
		d.mXdgToplevel = nullptr;
		d.mXdgSurface = nullptr;
		if (d.mSurface) {
			wl_surface_destroy(d.mSurface);
			d.mSurface = nullptr;
		}
		if (d.mWmBase) {
			xdg_wm_base_destroy(d.mWmBase);
			d.mWmBase = nullptr;
		}

		// Globals
		if (d.mDataDeviceManager) {
			wl_data_device_manager_destroy(d.mDataDeviceManager);
			d.mDataDeviceManager = nullptr;
		}
		if (d.mSeat) {
			NkWaylandNotifySeatDestroy(d.mSeat);
			wl_seat_destroy(d.mSeat);
			d.mSeat = nullptr;
		}
		if (d.mShm) {
			wl_shm_destroy(d.mShm);
			d.mShm = nullptr;
		}
		if (d.mCompositor) {
			wl_compositor_destroy(d.mCompositor);
			d.mCompositor = nullptr;
		}

		// Outputs : les wl_output sont liés à cette connexion display.
		// On les libère avant de fermer le registry/display pour éviter des
		// proxies pendants dans WaylandOutputs().
		if (d.mDisplay) {
			auto &outs = WaylandOutputs();
			for (usize i = 0; i < outs.Size(); ++i) {
				if (outs[i]->output)
					wl_output_destroy(outs[i]->output);
				memory::NkGetDefaultAllocator().Delete(outs[i]);
			}
			outs.Clear();
			gCurrentOutput = nullptr;
			gOutputsBootstrapped = false;
		}

		if (d.mRegistry) {
			wl_registry_destroy(d.mRegistry);
			d.mRegistry = nullptr;
		}
		if (d.mDisplay) {
			wl_display_disconnect(d.mDisplay);
			d.mDisplay = nullptr;
		}
	}

	// =========================================================================
	// Applique les contraintes de taille depuis mConfig
	// =========================================================================

	static void ApplySizeConstraints(NkWindowData &d, const NkWindowConfig &cfg) {
#if NKENTSEU_HAS_LIBDECOR
		if (d.mUsingLibdecor && d.mLibdecorFrame) {
			const int32_t minW = static_cast<int32_t>(cfg.minWidth);
			const int32_t minH = static_cast<int32_t>(cfg.minHeight);
			const int32_t maxW = (cfg.maxWidth >= 0xFFFF) ? 0 : static_cast<int32_t>(cfg.maxWidth);
			const int32_t maxH = (cfg.maxHeight >= 0xFFFF) ? 0 : static_cast<int32_t>(cfg.maxHeight);
			libdecor_frame_set_min_content_size(d.mLibdecorFrame, minW, minH);
			libdecor_frame_set_max_content_size(d.mLibdecorFrame, maxW, maxH);
			return;
		}
#endif
		if (!d.mXdgToplevel)
			return;
		const int32_t minW = static_cast<int32_t>(cfg.minWidth);
		const int32_t minH = static_cast<int32_t>(cfg.minHeight);
		const int32_t maxW = (cfg.maxWidth >= 0xFFFF) ? 0 : static_cast<int32_t>(cfg.maxWidth);
		const int32_t maxH = (cfg.maxHeight >= 0xFFFF) ? 0 : static_cast<int32_t>(cfg.maxHeight);
		xdg_toplevel_set_min_size(d.mXdgToplevel, minW, minH);
		xdg_toplevel_set_max_size(d.mXdgToplevel, maxW, maxH);
	}

	// =========================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =========================================================================

	static void SyncConfigFromWindow(const NkWindowData &data, NkWindowConfig &config) {
		// Taille depuis mData (mise à jour par les callbacks configure)
		config.width = data.mWidth;
		config.height = data.mHeight;

		// État plein écran
		config.fullscreen = data.mFullscreen;

		// Visibilité
		config.visible = data.mVisible;

		// Le titre n'est pas récupérable depuis Wayland, on garde config.title
		// La position n'est pas récupérable, on garde config.x/config.y
	}

	// =========================================================================
	// NkWindow — constructeurs / destructeur
	// =========================================================================

	NkWindow::NkWindow() = default;

	NkWindow::NkWindow(const NkWindowConfig &config) {
		Create(config);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen)
			Close();
	}

	// =========================================================================
	// Create
	// =========================================================================

	bool NkWindow::Create(const NkWindowConfig &config) {
		mConfig = config;
		mData.mAppliedHints = config.surfaceHints;
		if (config.native.useExternalWindow && config.native.externalWindowHandle != 0) {
			mLastError = NkError(100, "Wayland external window attach is not supported.");
			return false;
		}
		if (config.transparent) {
			logger.Warn("[NkWindow] Wayland: transparent top-level is compositor-dependent (best effort).");
		}
		::xdg_toplevel *requestedParent = reinterpret_cast<::xdg_toplevel *>(config.native.parentWindowHandle);
		if (config.native.utilityWindow && !requestedParent) {
			logger.Warn("[NkWindow] Wayland: utility window needs parent xdg_toplevel (ignored).");
		}

		// ------------------------------------------------------------------
		// 1. Connexion Wayland
		// ------------------------------------------------------------------
		mData.mDisplay = wl_display_connect(nullptr);
		if (!mData.mDisplay) {
			const char *waylandDisplay = ::getenv("WAYLAND_DISPLAY");
			const char *runtimeDir = ::getenv("XDG_RUNTIME_DIR");
			const int err = errno;
			const char *errMsg = ::strerror(err);
			mLastError = NkError(
				1, NkString::Fmtf(
					   "Wayland: wl_display_connect failed (WAYLAND_DISPLAY='%s', XDG_RUNTIME_DIR='%s', errno=%d '%s')",
					   waylandDisplay ? waylandDisplay : "", runtimeDir ? runtimeDir : "", err, errMsg ? errMsg : ""));
			return false;
		}

		mData.mRegistry = wl_display_get_registry(mData.mDisplay);
		wl_registry_add_listener(mData.mRegistry, &kRegistryListener, this);

		// Deux roundtrips : 1er pour les globals, 2e pour les événements
		// initiaux de chaque global (notamment wl_output geometry/mode).
		wl_display_roundtrip(mData.mDisplay);
		if (mData.mSeat) {
			NkWaylandAttachSeatListener(&NkWESystem::Events(), mData.mSeat);
		}
		wl_display_roundtrip(mData.mDisplay);

		// Les outputs présents au démarrage sont désormais énumérés : on passe
		// en mode « hot-plug » (les wl_output suivants émettront NK_DisplayChange_Added).
		gOutputsBootstrapped = true;

		if (!mData.mCompositor || !mData.mWmBase) {
			DestroyWaylandResources(mData);
			mLastError = NkError(2, "Wayland: missing wl_compositor or xdg_wm_base");
			return false;
		}

		// ------------------------------------------------------------------
		// 2. Thème de curseur et surface curseur
		// ------------------------------------------------------------------
		const bool enableCursorTheme = (::getenv("NK_WAYLAND_NO_CURSOR_THEME") == nullptr);
		if (enableCursorTheme && mData.mShm && mData.mCompositor) {
			mData.mCursorTheme = wl_cursor_theme_load(nullptr, 24, mData.mShm);
			mData.mCursorSurface = wl_compositor_create_surface(mData.mCompositor);
		}

		// ------------------------------------------------------------------
		// 3. Shell : surface + toplevel (libdecor fallback sinon xdg classique)
		// ------------------------------------------------------------------
		xdg_wm_base_add_listener(mData.mWmBase, &kWmBaseListener, nullptr);

		mData.mSurface = wl_compositor_create_surface(mData.mCompositor);
		mData.mWidth = config.width;
		mData.mHeight = config.height;

		// Suivi de l'output courant (surface.enter / leave) pour GetCurrentMonitor.
		if (mData.mSurface) {
			wl_surface_add_listener(mData.mSurface, &kSurfaceListener, this);
		}

		bool usedLibdecor = false;

#if NKENTSEU_HAS_LIBDECOR
		const bool requestDecorations = config.frame;
		const bool forceLibdecor = (::getenv("NK_WAYLAND_LIBDECOR") != nullptr);
		const bool disableLibdecor = (::getenv("NK_WAYLAND_NO_LIBDECOR") != nullptr);
		const bool enableLibdecor = (forceLibdecor || requestDecorations) && !disableLibdecor;
		if (enableLibdecor) {
			mData.mLibdecor = libdecor_new(mData.mDisplay, &kLibdecorInterface);
			if (mData.mLibdecor) {
				mData.mLibdecorFrame =
					libdecor_decorate(mData.mLibdecor, mData.mSurface, &kLibdecorFrameInterface, this);
				if (mData.mLibdecorFrame) {
					usedLibdecor = true;
					mData.mUsingLibdecor = true;
					mData.mXdgSurface = libdecor_frame_get_xdg_surface(mData.mLibdecorFrame);
					mData.mXdgToplevel = libdecor_frame_get_xdg_toplevel(mData.mLibdecorFrame);

					libdecor_frame_set_title(mData.mLibdecorFrame, config.title.CStr());
					libdecor_frame_set_app_id(mData.mLibdecorFrame, config.name.CStr());
					if (requestedParent && mData.mXdgToplevel) {
						xdg_toplevel_set_parent(mData.mXdgToplevel, requestedParent);
					}

					if (!config.resizable) {
						libdecor_frame_set_min_content_size(mData.mLibdecorFrame, static_cast<int32_t>(config.width),
															static_cast<int32_t>(config.height));
						libdecor_frame_set_max_content_size(mData.mLibdecorFrame, static_cast<int32_t>(config.width),
															static_cast<int32_t>(config.height));
					} else {
						ApplySizeConstraints(mData, config);
					}

					if (config.fullscreen && mData.mXdgToplevel) {
						xdg_toplevel_set_fullscreen(mData.mXdgToplevel, nullptr);
						mData.mFullscreen = true;
					}

					libdecor_frame_map(mData.mLibdecorFrame);
					wl_display_roundtrip(mData.mDisplay);
				} else {
					logger.Warn("[NkWindow] Wayland: libdecor_decorate failed, fallback xdg-shell.");
					libdecor_unref(mData.mLibdecor);
					mData.mLibdecor = nullptr;
				}
			} else {
				logger.Warn("[NkWindow] Wayland: libdecor unavailable, fallback xdg-shell.");
			}
		}
#endif

		if (!usedLibdecor) {
			mData.mUsingLibdecor = false;
			mData.mXdgSurface = xdg_wm_base_get_xdg_surface(mData.mWmBase, mData.mSurface);
			xdg_surface_add_listener(mData.mXdgSurface, &kXdgSurfaceListener, this);

			mData.mXdgToplevel = xdg_surface_get_toplevel(mData.mXdgSurface);
			xdg_toplevel_add_listener(mData.mXdgToplevel, &kToplevelListener, this);

			// Titre (barre de titre) + app_id (identifiant D-Bus / .desktop)
			xdg_toplevel_set_title(mData.mXdgToplevel, config.title.CStr());
			xdg_toplevel_set_app_id(mData.mXdgToplevel, config.name.CStr());
			if (requestedParent) {
				xdg_toplevel_set_parent(mData.mXdgToplevel, requestedParent);
			}

			// Contraintes de taille initiales
			if (!config.resizable) {
				xdg_toplevel_set_min_size(mData.mXdgToplevel, static_cast<int32_t>(config.width),
										  static_cast<int32_t>(config.height));
				xdg_toplevel_set_max_size(mData.mXdgToplevel, static_cast<int32_t>(config.width),
										  static_cast<int32_t>(config.height));
			} else {
				ApplySizeConstraints(mData, config);
			}

			if (config.fullscreen) {
				xdg_toplevel_set_fullscreen(mData.mXdgToplevel, nullptr);
				mData.mFullscreen = true;
			}

			// ------------------------------------------------------------------
			// 4. Décorations serveur (SSD) — AVANT le premier wl_surface_commit
			// ------------------------------------------------------------------
#if __has_include("xdg-decoration-client-protocol.h") || __has_include(<xdg-decoration-client-protocol.h>)
			if (mData.mDecorationManager) {
				mData.mToplevelDecoration =
					zxdg_decoration_manager_v1_get_toplevel_decoration(mData.mDecorationManager, mData.mXdgToplevel);
				if (mData.mToplevelDecoration) {
					zxdg_toplevel_decoration_v1_add_listener(mData.mToplevelDecoration, &kToplevelDecorationListener,
															 this);
					zxdg_toplevel_decoration_v1_set_mode(mData.mToplevelDecoration,
														 config.frame ? ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE
																	  : ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
				}
			} else if (config.frame) {
				logger.Warn("[NkWindow] Wayland: zxdg_decoration_manager_v1 absent - SSD non disponibles.");
			}
#endif

			// ------------------------------------------------------------------
			// 5. Premier commit vide — déclenche le configure du compositeur
			// ------------------------------------------------------------------
			logger.Warn("[NkWayland][DBG] pre-initial-roundtrip commit");
			wl_surface_commit(mData.mSurface);
			logger.Warn("[NkWayland][DBG] pre-initial-roundtrip dispatch begin");
			wl_display_roundtrip(mData.mDisplay);
			logger.Warn("[NkWayland][DBG] pre-initial-roundtrip dispatch end");
		}

		// Ensure xdg_surface is configured before any buffer attach/commit.
		if (!mData.mConfigured && mData.mDisplay) {
			for (int tries = 0; tries < 8 && !mData.mConfigured; ++tries) {
#if NKENTSEU_HAS_LIBDECOR
				if (mData.mUsingLibdecor && mData.mLibdecor) {
					(void)libdecor_dispatch(mData.mLibdecor, 0);
				}
#endif
				if (wl_display_roundtrip(mData.mDisplay) < 0) {
					break;
				}
			}
		}

		if (!mData.mConfigured) {
			logger.Error("[NkWindow] Wayland: xdg_surface configure not received.");
			mLastError = NkError(2, "Wayland surface was never configured.");
			DestroyWaylandResources(mData);
			return false;
		}

		// ------------------------------------------------------------------
		// 6. Dimensions finales (le compositeur peut avoir imposé les siennes)
		// ------------------------------------------------------------------
		if (mData.mWidth == 0)
			mData.mWidth = config.width;
		if (mData.mHeight == 0)
			mData.mHeight = config.height;

		// Synchroniser mConfig avec les dimensions finales
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;

		// ------------------------------------------------------------------
		// 7. Buffer logiciel initial
		// ------------------------------------------------------------------
		const bool enableShmBootstrap = (::getenv("NK_WAYLAND_DISABLE_SHM") == nullptr);
		if (enableShmBootstrap && mData.mShm) {
			mData.mStride = mData.mWidth * 4;
			mData.mBuffer = CreateShmBuffer(mData.mShm, mData.mWidth, mData.mHeight, mData.mStride, &mData.mPixels);

			if (mData.mBuffer && config.visible && mData.mConfigured) {
				memory::NkMemSet(mData.mPixels, 0, static_cast<size_t>(mData.mStride) * mData.mHeight);
				wl_surface_attach(mData.mSurface, mData.mBuffer, 0, 0);
				wl_surface_damage(mData.mSurface, 0, 0, static_cast<int32_t>(mData.mWidth),
								  static_cast<int32_t>(mData.mHeight));
				wl_surface_commit(mData.mSurface);
			}
		}

		mData.mPrevWidth = mData.mWidth;
		mData.mPrevHeight = mData.mHeight;
		mData.mPendingResize = false;
		mData.mVisible = config.visible;

		// ------------------------------------------------------------------
		// 8. Enregistrement système
		// ------------------------------------------------------------------
		NkWaylandRegisterWindow(mData.mSurface, this);
		mId = NkWESystem::Instance().RegisterWindow(this);

		// ------------------------------------------------------------------
		// 9. Drag & drop (optionnel)
		// ------------------------------------------------------------------
		logger.Warn("[NkWayland][DBG] before drop init");
		if (config.dropEnabled) {
			mData.mDropTarget =
				memory::NkGetDefaultAllocator().New<NkWaylandDropTarget>(mData.mDisplay, mData.mSeat, mData.mSurface);
			if (mData.mDropTarget) {
				mData.mDropTarget->SetDataDeviceManager(mData.mDataDeviceManager);

				mData.mDropTarget->SetDropEnterCallback(
					NkWaylandDropTarget::DropEnterCallback([this](const NkDropEnterEvent &e) {
						NkDropEnterEvent copy(e);
						NkWESystem::Events().Enqueue_Public(copy, mId);
					}));
				mData.mDropTarget->SetDropLeaveCallback(
					NkWaylandDropTarget::DropLeaveCallback([this](const NkDropLeaveEvent &e) {
						NkDropLeaveEvent copy(e);
						NkWESystem::Events().Enqueue_Public(copy, mId);
					}));
				mData.mDropTarget->SetDropFileCallback(
					NkWaylandDropTarget::DropFileCallback([this](const NkDropFileEvent &e) {
						NkDropFileEvent copy(e);
						NkWESystem::Events().Enqueue_Public(copy, mId);
					}));
				mData.mDropTarget->SetDropTextCallback(
					NkWaylandDropTarget::DropTextCallback([this](const NkDropTextEvent &e) {
						NkDropTextEvent copy(e);
						NkWESystem::Events().Enqueue_Public(copy, mId);
					}));
			}
		}
		logger.Warn("[NkWayland][DBG] after drop init");

		// Fenêtre discrète demandée à la création : seul le click-through a un
		// effet réel sur Wayland (région d'entrée) — cf. les setters plus bas.
		if (config.clickThrough)
			SetClickThrough(true);

		logger.Warn("[NkWayland][DBG] before mIsOpen=true");
		mIsOpen = true;
		return true;
	}

	// =========================================================================
	// Close
	// =========================================================================

	void NkWindow::Close() {
		if (!mIsOpen)
			return;
		mIsOpen = false;

		NkWaylandUnregisterWindow(mData.mSurface);
		NkWESystem::Instance().UnregisterWindow(mId);
		mId = NK_INVALID_WINDOW_ID;

		if (mData.mDropTarget) {
			memory::NkGetDefaultAllocator().Delete(mData.mDropTarget);
			mData.mDropTarget = nullptr;
		}

		DestroyWaylandResources(mData);
	}

	// =========================================================================
	// Getters
	// =========================================================================

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen && mData.mSurface != nullptr;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen) {
			// Appel à la fonction libre
			SyncConfigFromWindow(mData, const_cast<NkWindow *>(this)->mConfig);
		}
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		return mConfig.title;
	}

	NkVec2u NkWindow::GetSize() const {
		// Synchroniser mConfig avant de retourner
		if (mIsOpen) {
			const_cast<NkWindow *>(this)->mConfig.width = mData.mWidth;
			const_cast<NkWindow *>(this)->mConfig.height = mData.mHeight;
		}
		return {
			mData.mWidth ? mData.mWidth : mConfig.width,
			mData.mHeight ? mData.mHeight : mConfig.height,
		};
	}

	// Wayland ne communique pas la position de la fenêtre au client.
	NkVec2u NkWindow::GetPosition() const {
		return {0, 0};
	}

	float NkWindow::GetDpiScale() const {
		// Output de référence : celui sur lequel la fenêtre est affichée
		// (surface.enter), sinon l'output primaire.
		const NkWaylandOutputInfo *o = gCurrentOutput ? gCurrentOutput : PrimaryOutput();
		if (!o)
			return 1.0f;

		// Priorité 1 : échelle entière fournie par wl_output::scale
		if (o->scale > 1) {
			return static_cast<float>(o->scale);
		}
		// Priorité 2 : calcul depuis les dimensions physiques de l'écran
		if (o->physWidth > 0 && o->width > 0) {
			const float dpi = static_cast<float>(o->width) / (static_cast<float>(o->physWidth) / 25.4f);
			return math::NkMax(1.0f, dpi / 96.0f); // 96 DPI = 1.0 (référence)
		}
		return 1.0f;
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		const NkWaylandOutputInfo *o = gCurrentOutput ? gCurrentOutput : PrimaryOutput();
		if (!o)
			return {1920u, 1080u};
		return {
			static_cast<uint32>(o->width > 0 ? o->width : 1920),
			static_cast<uint32>(o->height > 0 ? o->height : 1080),
		};
	}

	// =========================================================================
	// Énumération moniteurs / DPI (wl_output)
	// =========================================================================

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		auto &outs = WaylandOutputs();
		for (usize i = 0; i < outs.Size(); ++i) {
			out.PushBack(WaylandFillDisplayInfo(outs[i], static_cast<uint32>(i)));
		}
		// Fallback mono-écran si aucun wl_output n'a été annoncé (compositeur
		// exotique) : on construit un descripteur depuis les getters existants.
		if (out.Empty()) {
			NkDisplayInfo info;
			info.index = 0;
			const NkVec2u sz = GetDisplaySize();
			info.width = sz.x;
			info.height = sz.y;
			info.physWidth = sz.x;
			info.physHeight = sz.y;
			info.dpiScale = GetDpiScale();
			info.dpiX = info.dpiScale * 96.0f;
			info.dpiY = info.dpiScale * 96.0f;
			info.isPrimary = true;
			out.PushBack(info);
		}
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		// Output suivi via surface.enter, sinon primaire, sinon fallback.
		const NkWaylandOutputInfo *o = gCurrentOutput ? gCurrentOutput : PrimaryOutput();
		if (o) {
			const int32 idx = IndexOfOutput(o);
			return WaylandFillDisplayInfo(o, idx >= 0 ? static_cast<uint32>(idx) : 0u);
		}
		// Aucun output : réutilise le fallback mono-écran d'EnumerateMonitors.
		NkVector<NkDisplayInfo> all = EnumerateMonitors();
		return all.Empty() ? NkDisplayInfo{} : all[0];
	}

	uint32 NkWindow::GetMonitorCount() const {
		const usize n = WaylandOutputs().Size();
		return n > 0 ? static_cast<uint32>(n) : 1u;
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0, 0};
	}

	// =========================================================================
	// SetTitle
	// =========================================================================

	void NkWindow::SetTitle(const NkString &title) {
		mConfig.title = title;
#if NKENTSEU_HAS_LIBDECOR
		if (mData.mUsingLibdecor && mData.mLibdecorFrame) {
			libdecor_frame_set_title(mData.mLibdecorFrame, title.CStr());
		}
#endif
		if (mData.mXdgToplevel && mData.mDisplay) {
			xdg_toplevel_set_title(mData.mXdgToplevel, title.CStr());
			wl_display_flush(mData.mDisplay);
		}
	}

	// =========================================================================
	// SetSize — suggestion de taille au compositeur
	//
	// Wayland ne permet pas au client d'imposer sa taille directement.
	// On contraint temporairement min == max == taille souhaitée pour forcer
	// le compositeur à émettre un configure avec ces dimensions.
	// Si la fenêtre est redimensionnable, PumpOS relâche les contraintes
	// une fois le configure reçu et acquitté (mPendingSizeRelease).
	// =========================================================================

	void NkWindow::SetSize(uint32 width, uint32 height) {
		mConfig.width = width;
		mConfig.height = height;

		if (!mData.mXdgToplevel || !mData.mSurface || !mData.mDisplay)
			return;

		const int32_t w = static_cast<int32_t>(width);
		const int32_t h = static_cast<int32_t>(height);

		// Contraint min == max == taille souhaitée
#if NKENTSEU_HAS_LIBDECOR
		if (mData.mUsingLibdecor && mData.mLibdecorFrame) {
			libdecor_frame_set_min_content_size(mData.mLibdecorFrame, w, h);
			libdecor_frame_set_max_content_size(mData.mLibdecorFrame, w, h);
		} else
#endif
		{
			xdg_toplevel_set_min_size(mData.mXdgToplevel, w, h);
			xdg_toplevel_set_max_size(mData.mXdgToplevel, w, h);
		}
		wl_surface_commit(mData.mSurface);
		wl_display_flush(mData.mDisplay);

		if (mConfig.resizable) {
			// Prépare le relâchement des contraintes après le configure
			mData.mPendingSizeRelease = true;
			mData.mPendingMinW = mConfig.minWidth;
			mData.mPendingMinH = mConfig.minHeight;
			mData.mPendingMaxW = (mConfig.maxWidth >= 0xFFFF) ? 0 : mConfig.maxWidth;
			mData.mPendingMaxH = (mConfig.maxHeight >= 0xFFFF) ? 0 : mConfig.maxHeight;
		}
		// Si non redimensionnable : min == max == taille reste fixe définitivement.
	}

	// =========================================================================
	// SetPosition — non supporté nativement par xdg-shell
	// =========================================================================

	void NkWindow::SetPosition(int32 /*x*/, int32 /*y*/) {
		// xdg-shell n'expose pas de requête de positionnement client.
		// Des protocoles étendus (wlr-layer-shell, xdg-activation) existent
		// sur certains compositeurs mais ne sont pas standard.
	}

	// =========================================================================
	// SetVisible — attach / detach buffer
	// =========================================================================

	void NkWindow::SetVisible(bool visible) {
		if (mData.mVisible == visible)
			return;
		mData.mVisible = visible;
		mConfig.visible = visible;

		if (!mData.mSurface || !mData.mDisplay)
			return;
		if (!mData.mConfigured)
			return;

		if (visible) {
			if (mData.mBuffer) {
				wl_surface_attach(mData.mSurface, mData.mBuffer, 0, 0);
				wl_surface_damage(mData.mSurface, 0, 0, static_cast<int32_t>(mData.mWidth),
								  static_cast<int32_t>(mData.mHeight));
			}
		} else {
			// Buffer null = surface non affichée
			wl_surface_attach(mData.mSurface, nullptr, 0, 0);
		}
		wl_surface_commit(mData.mSurface);
		wl_display_flush(mData.mDisplay);
	}

	// =========================================================================
	// Minimize / Maximize / Restore / SetFullscreen
	// =========================================================================

	void NkWindow::Minimize() {
		if (!mData.mXdgToplevel || !mData.mDisplay)
			return;
		xdg_toplevel_set_minimized(mData.mXdgToplevel);
		wl_display_flush(mData.mDisplay);
		// L'état de visibilité change
		mData.mVisible = false;
		mConfig.visible = false;
	}

	void NkWindow::Maximize() {
		if (!mData.mXdgToplevel || !mData.mDisplay)
			return;
		if (mData.mFullscreen) {
			xdg_toplevel_unset_fullscreen(mData.mXdgToplevel);
			mData.mFullscreen = false;
			mConfig.fullscreen = false;
		}
		xdg_toplevel_set_maximized(mData.mXdgToplevel);
		wl_display_flush(mData.mDisplay);

		// La taille sera mise à jour via le callback configure
		mData.mVisible = true;
		mConfig.visible = true;
	}

	// Wayland : la decoration se NEGOCIE avec le compositeur via
	// zxdg_toplevel_decoration_v1. On demande le mode voulu ; le compositeur
	// peut refuser (cf. OnToplevelDecorationConfigure, qui journalise alors un
	// repli en decorations cote client).
	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
		if (!mData.mToplevelDecoration)
			return;
		zxdg_toplevel_decoration_v1_set_mode(mData.mToplevelDecoration,
											 decorated ? ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE
													   : ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE);
		if (mData.mSurface)
			wl_surface_commit(mData.mSurface);
		if (mData.mDisplay)
			wl_display_flush(mData.mDisplay);
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	// ── Fenêtre discrète ─────────────────────────────────────────────────────────

	// Opacité : AUCUN protocole Wayland côté client ne règle l'opacité d'un
	// toplevel (choix du compositeur). Intention mémorisée sans effet — la doc
	// du header dit le support réel. Un rendu avec alpha (surface ARGB) reste
	// possible côté application, mais c'est un autre mécanisme.
	void NkWindow::SetOpacity(float32 opacity) {
		if (opacity < 0.0f)
			opacity = 0.0f;
		if (opacity > 1.0f)
			opacity = 1.0f;
		mConfig.opacity = opacity;
	}

	float32 NkWindow::GetOpacity() const {
		// ARBITRAGE DU 25/09 : un accesseur decrit le monde. Ce dorsal n'applique
		// pas l'opacite ; la fenetre est donc OPAQUE. Cf. IsAlwaysOnTop.
		return 1.0f;
	}

	// ── LA COULEUR DE FOND APRES LA CREATION — non tenue sur ce dorsal ─────
	//
	// La couleur est RANGEE (un accesseur doit rendre ce que l'appelant a
	// demande), mais rien ne la repeint : ce dorsal n'a pas de chemin equivalent
	// a la brosse de fenetre Win32. Le refus est donc NOMME, une fois, plutot
	// que laisse en silence — un reglage muet se prend pour un reglage tenu.
	void NkWindow::SetBackgroundColor(uint32 rgba) {
		mConfig.bgColor = rgba;
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Wayland",
						   "changer la couleur de fond APRES la creation n'est pas implemente sur ce "
						   "dorsal : la valeur est conservee et relue, mais rien n'est repeint. "
						   "Posez `bgColor` dans NkWindowConfig avant Create()");
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}

	// Toujours-devant : pas de protocole xdg pour un toplevel « above » (le
	// compositeur décide de l'empilement). Intention mémorisée sans effet.
	void NkWindow::SetAlwaysOnTop(bool onTop) {
		mConfig.alwaysOnTop = onTop;
	}

	bool NkWindow::IsAlwaysOnTop() const {
		// ARBITRAGE DU 25/09 — UN ACCESSEUR DECRIT LE MONDE, PAS NOTRE MEMOIRE.
		// Ce dorsal n'applique PAS le toujours-devant. La fenetre n'est donc PAS
		// au-dessus, et c'est la seule reponse dont l'appelant puisse faire
		// quelque chose. Rendre `mConfig.alwaysOnTop` lui ferait croire l'inverse
		// de ce qu'il voit a l'ecran.
		// L'information « ta demande a ete ignoree » n'est pas perdue : le refus
		// nomme la donne UNE fois, AU MOMENT DE LA DEMANDE (NkWindowAudit.h).
		// Si un jour il faut distinguer « non applique » de « applique et faux »,
		// cela s'ecrira `NkWindowSupporte(propriete)` — pas en changeant celui-ci.
		return false;
	}

	// Click-through : ICI Wayland sait faire proprement — une région d'entrée
	// VIDE sur la surface, et le compositeur route pointeur/tactile vers ce qui
	// est dessous. Région nulle (NULL) = toute la surface redevient sensible.
	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
		if (!mData.mSurface || !mData.mCompositor)
			return;
		if (clickThrough) {
			::wl_region *empty = wl_compositor_create_region(mData.mCompositor);
			if (!empty)
				return;
			wl_surface_set_input_region(mData.mSurface, empty); // vide = rien n'est cliquable
			wl_region_destroy(empty);							// la surface a copié la région
		} else {
			wl_surface_set_input_region(mData.mSurface, nullptr); // NULL = surface entière
		}
		wl_surface_commit(mData.mSurface); // la région d'entrée est double-bufferisée
		if (mData.mDisplay)
			wl_display_flush(mData.mDisplay);
	}

	bool NkWindow::IsClickThrough() const {
		return mConfig.clickThrough;
	}

	bool NkWindow::IsMaximized() const {
		// Etat annonce par le compositeur dans xdg_toplevel.configure (cf.
		// OnToplevelConfigure). Renvoyait `false` en dur : l'icone de la barre
		// de titre restait figee et le bouton ne pouvait plus restaurer.
		return mData.mMaximized;
	}

	bool NkWindow::IsMinimized() const {
		return false; // etat iconifie non suivi sur cette plateforme (v1)
	}

	// Hand-off natif Wayland : le compositeur gere le drag jusqu'au relachement.
	// Necessite le seat + le serial du dernier event pointeur (grab implicite).
	void NkWindow::BeginDragMove() {
		if (!mData.mXdgToplevel || !mData.mSeat)
			return;
		xdg_toplevel_move(mData.mXdgToplevel, mData.mSeat, NkWaylandLastInputSerial());
	}

	void NkWindow::BeginResize(NkResizeEdge edge) {
		if (!mData.mXdgToplevel || !mData.mSeat)
			return;
		uint32_t e = XDG_TOPLEVEL_RESIZE_EDGE_NONE;
		switch (edge) {
			case NkResizeEdge::NK_ResizeEdge_Left:
				e = XDG_TOPLEVEL_RESIZE_EDGE_LEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Right:
				e = XDG_TOPLEVEL_RESIZE_EDGE_RIGHT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top:
				e = XDG_TOPLEVEL_RESIZE_EDGE_TOP;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom:
				e = XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top_Left:
				e = XDG_TOPLEVEL_RESIZE_EDGE_TOP_LEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top_Right:
				e = XDG_TOPLEVEL_RESIZE_EDGE_TOP_RIGHT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Left:
				e = XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM_LEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Right:
				e = XDG_TOPLEVEL_RESIZE_EDGE_BOTTOM_RIGHT;
				break;
		}
		xdg_toplevel_resize(mData.mXdgToplevel, mData.mSeat, NkWaylandLastInputSerial(), e);
	}

	void NkWindow::Restore() {
		if (!mData.mXdgToplevel || !mData.mDisplay)
			return;
		if (mData.mFullscreen) {
			xdg_toplevel_unset_fullscreen(mData.mXdgToplevel);
			mData.mFullscreen = false;
			mConfig.fullscreen = false;
		}
		xdg_toplevel_unset_maximized(mData.mXdgToplevel);
		wl_display_flush(mData.mDisplay);

		// La taille sera mise à jour via le callback configure
		mData.mVisible = true;
		mConfig.visible = true;
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		if (!mData.mXdgToplevel || !mData.mDisplay)
			return;
		mConfig.fullscreen = fullscreen;
		if (fullscreen) {
			xdg_toplevel_set_fullscreen(mData.mXdgToplevel, nullptr);
		} else {
			xdg_toplevel_unset_fullscreen(mData.mXdgToplevel);
		}
		mData.mFullscreen = fullscreen;
		wl_display_flush(mData.mDisplay);
	}

	// =========================================================================
	// Orientation (desktop Wayland ne supporte pas la rotation)
	// =========================================================================

	bool NkWindow::SupportsOrientationControl() const {
		return false;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation) {
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return NkScreenOrientation::NK_ScreenOrientation_Landscape;
	}

	void NkWindow::SetAutoRotateEnabled(bool) {
	}

	bool NkWindow::IsAutoRotateEnabled() const {
		return false;
	}

	void NkWindow::SetHideSystemUI(bool) {
	}

	bool NkWindow::GetHideSystemUI() const {
		return false;
	}

	void NkWindow::SetLockOrientation(bool) {
	}

	bool NkWindow::GetLockOrientation() const {
		return false;
	}

	// =========================================================================
	// Souris
	// =========================================================================

	// COORDONNEES CLIENT : NON IMPLEMENTE sur Wayland. On le DIT et on rend
	// FAUX -- un repli silencieux ferait croire a l'appelant que le curseur a
	// bouge, et le rebouclage de la vue 3D corrigerait alors un deplacement qui
	// n'a jamais eu lieu. Une absence annoncee se repare ; une absence muette se
	// decouvre par un defaut incomprehensible, des mois plus tard.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		(void)x;
		(void)y;
		NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : NON IMPLEMENTE sur Wayland.");
		return false;
	}

	void NkWindow::SetMousePosition(uint32 x, uint32 y) {
		// Wayland interdit le warp de curseur sans zwp_pointer_constraints_v1.
		// On mémorise la position cible pour usage interne (ex. FPS camera).
		mData.mMouseX = static_cast<int32_t>(x);
		mData.mMouseY = static_cast<int32_t>(y);
	}

	void NkWindow::ShowMouse(bool show) {
		// L'état est mémorisé ici. L'application effective du curseur
		// (visible ou transparent) est faite dans NkWaylandEventSystem.cpp
		// dans OnPointerEnter / OnPointerMotion via UpdateCursor().
		mData.mMouseHidden = !show;
	}

	void NkWindow::CaptureMouse(bool capture) {
		// Mémorisé pour PumpOS / EventSystem.
		// Le confinement réel nécessite zwp_pointer_constraints_v1 (non standard).
		// ⚠️ IL RANGE, ET PERSONNE NE LIT. `mMouseCaptured` est ecrit ici et dans
		//    ClipMouseToClient, et relu NULLE PART -- le commentaire du fichier le
		//    disait lui-meme : « pour usage futur ». Memoriser n'est pas agir.
		//    Comparaison qui tranche : `mMouseHidden`, lui, EST lu par
		//    l'EventSystem -- c'est pourquoi ShowMouse agit et pas celle-ci.
		mData.mMouseCaptured = capture;
		NkWindowRefuseMethod("CaptureMouse", "Wayland",
							 "Wayland n'expose pas de capture de pointeur simple (il faudrait "
							 "zwp_pointer_constraints) ; l'etat est memorise mais rien ne le lit.");
	}

	void NkWindow::ClipMouseToClient(bool clip) {
		// Wayland : confinement strict via zwp_pointer_constraints_v1 (lock /
		// confined region). Non implem actuellement — on memorise juste l'etat
		// dans mMouseCaptured pour usage futur.
		mData.mMouseCaptured = clip;
		NkWindowRefuseMethod("ClipMouseToClient", "Wayland",
							 "Le confinement demande zwp_pointer_constraints (locked/confined "
							 "pointer), non cable ; l'etat est memorise mais rien ne le lit.");
	}

	// =========================================================================
	// Web / WASM (no-op sur Wayland)
	// =========================================================================

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &) {
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return {};
	}

	// =========================================================================
	// OS extras / Safe Area (no-op sur Wayland desktop)
	// =========================================================================

	void NkWindow::SetProgress(float) {
	}

	// Desktop Wayland : clavier physique, pas de clavier logiciel. No-op.
	void NkWindow::ShowSoftKeyboard(const NkSoftKeyboardConfig &) {
	}

	void NkWindow::HideSoftKeyboard() {
	}

	bool NkWindow::IsSoftKeyboardVisible() const {
		return false;
	}

	NkSafeAreaInsets NkWindow::GetSafeAreaInsets() const {
		return {};
	}

	// =========================================================================
	// Surface descriptor (pour le renderer)
	// =========================================================================

	NkSurfaceDesc NkWindow::GetSurfaceDesc() const {
		NkSurfaceDesc desc;
		const auto size = GetSize(); // GetSize synchronise déjà mConfig
		desc.width = size.x;
		desc.height = size.y;
		desc.dpi = GetDpiScale();
		desc.display = mData.mDisplay;
		desc.surface = mData.mSurface;
		desc.waylandConfigured = mData.mConfigured;
		desc.shmPixels = mData.mPixels;
		desc.shmBuffer = mData.mBuffer;
		desc.shmStride = mData.mStride;
		desc.appliedHints = mData.mAppliedHints;
		return desc;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_WAYLAND
