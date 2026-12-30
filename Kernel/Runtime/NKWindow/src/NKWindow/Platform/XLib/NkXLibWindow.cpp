// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkXLibWindow.cpp - implementation XLib de NkWindow (sans PIMPL)
//
// Pattern identique a Win32/XCB:
// - donnees natives dans NkWindow::mData
// - Display global partage entre fenetres
// - registre backend xid -> NkWindow* expose via helpers
// - Synchronisation complète entre mData et mConfig (v2)
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB)

#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowAudit.h" // refus NOMME
#include "NKWindow/Core/NkWindowPlace.h" // (21/12/2026) la place retenue, voie generique
#include "NKLogger/NkLog.h"				 // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKWindow/Platform/XLib/NkXLibWindow.h"
#include "NKWindow/Platform/XLib/NkXLibDropTarget.h"
#include "NKWindow/Platform/Common/NkSystemMemory.h" // NkX11Free (wrappe XFree)
#include "NKWindow/Platform/Common/NkX11Icon.h"		 // NkX11WrapIcons (_NET_WM_ICON)
#include "NKMemory/NkAllocator.h"					 // NkGetDefaultAllocator().New/Delete
#include "NKCore/NkAtomic.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrandr.h>
#include <unordered_map>
#include <cstring>

namespace nkentseu {
	using namespace math;

	// =============================================================================
	// Globals partages (backend registry)
	// =============================================================================

	static Display *sDisplay = nullptr;
	static bool sDisplayOwned = false;
	static int sWindowCount = 0;
	static NkSpinLock sDisplayMutex;
	static NkWindow *sXLibLastWindow = nullptr;

	// Function-local static avoids static init order fiasco with NkAllocator.
	static NkUnorderedMap<::Window, NkWindow *> &XLibWindowMap() {
		static NkUnorderedMap<::Window, NkWindow *> sMap;
		if (sMap.BucketCount() == 0) {
			sMap.Rehash(32);
		}
		return sMap;
	}

	Display *NkXLibGetDisplay() {
		return sDisplay;
	}

	NkWindow *NkXLibFindWindow(::Window xid) {
		auto *win = XLibWindowMap().Find(xid);
		return win ? *win : nullptr;
	}

	// ── (21/10) LA METHODE DE SAISIE (accents, touches mortes) : une par connexion, voir NkXLibInput.h ──
	XIM NkXLibIm(::Display *d) {
		static XIM sIm = nullptr;
		static ::Display *sForDisplay = nullptr;
		if (d && sForDisplay != d) {
			sIm = xlibinput::NkXsOpen(d);
			sForDisplay = d;
		}
		return sIm;
	}

	// ── (21/10) LE PRESSE-PAPIERS SYSTEME (CLIPBOARD) : voir NkXLibClipboard.h ───────────────
	NkString &NkXLibTextOwned() {
		static NkString sText;
		return sText;
	}

	const xlibpp::NkPpAtoms &NkXLibPpAtoms(::Display *d) {
		static xlibpp::NkPpAtoms sAtoms;
		static ::Display *sForDisplay = nullptr;
		if (d && sForDisplay != d) {
			xlibpp::NkPpInit(d, sAtoms);
			sForDisplay = d;
		}
		return sAtoms;
	}

	// Copier : NKWindow garde le texte et devient PROPRIETAIRE de CLIPBOARD ; les autres
	// applications le demandent ensuite par SelectionRequest (NkXLibEventSystem.cpp). Avant :
	// une chaine interne au processus (Core/NkWindowClipboard.cpp), que personne d'autre ne voyait.
	void NkWindow::SetClipboardText(const NkString &text) {
		NkXLibTextOwned() = text;
		::Display *d = mData.mDisplay;
		if (d && mData.mXid)
			(void)xlibpp::NkPpTake(d, mData.mXid, NkXLibPpAtoms(d));
	}

	// Coller : si une fenetre de CE processus possede CLIPBOARD, son texte ; sinon on le demande au
	// proprietaire (500 ms au plus). Personne, un refus, un silence : vide, comme un presse-papiers vide.
	NkString NkWindow::GetClipboardText() const {
		::Display *d = mData.mDisplay;
		if (!d || !mData.mXid)
			return NkXLibTextOwned();
		const xlibpp::NkPpAtoms &a = NkXLibPpAtoms(d);
		const ::Window owner = XGetSelectionOwner(d, a.clipboard);
		if (owner != None && NkXLibFindWindow(owner))
			return NkXLibTextOwned();
		NkString lu;
		const bool ok = xlibpp::NkPpRead(
			d, mData.mXid, a, 500,
			[](void *ctx, const unsigned char *bytes, unsigned long n) {
				static_cast<NkString *>(ctx)->Append(reinterpret_cast<const char *>(bytes),
													 static_cast<NkString::SizeType>(n));
			},
			&lu);
		return ok ? lu : NkString();
	}

	// L'image du presse-papiers : non lue sous X11 (deplace de Core/NkWindowClipboard.cpp, inchange).
	bool NkWindow::GetClipboardImage(NkVector<uint8> &, int32 &w, int32 &h, NkString &reason) const {
		w = h = 0;
		reason = NkString("presse-papiers image non pris en charge sur cette plateforme (seul Win32 le lit)");
		return false;
	}

	void NkXLibRegisterWindow(::Window xid, NkWindow *win) {
		XLibWindowMap()[xid] = win;
		sXLibLastWindow = win;
	}

	void NkXLibUnregisterWindow(::Window xid) {
		auto &map = XLibWindowMap();
		auto *win = map.Find(xid);
		if (!win)
			return;

		NkWindow *w = *win;
		map.Erase(xid);

		if (sXLibLastWindow == w) {
			NkWindow *first = nullptr;
			map.ForEach([&](::Window, NkWindow *v) {
				if (!first)
					first = v;
			});
			sXLibLastWindow = first;
		}
	}

	NkWindow *NkXLibGetLastWindow() {
		return sXLibLastWindow;
	}

	// =============================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =============================================================================

	static void SyncConfigFromWindow(Display *display, ::Window xid, NkWindowConfig &config, const NkWindowData &data) {
		if (!display || !xid)
			return;

		// Récupérer la position
		::Window child;
		int x = 0, y = 0;
		if (XTranslateCoordinates(display, xid, DefaultRootWindow(display), 0, 0, &x, &y, &child)) {
			config.x = x;
			config.y = y;
		}

		// Récupérer la taille
		XWindowAttributes attrs;
		if (XGetWindowAttributes(display, xid, &attrs)) {
			config.width = attrs.width;
			config.height = attrs.height;
		}

		// Récupérer le titre
		char *title = nullptr;
		if (XFetchName(display, xid, &title) && title) {
			config.title = title;
			platform::NkX11Free(title);
		}

		// Visibilité (approximative)
		XWindowAttributes rootAttrs;
		if (XGetWindowAttributes(display, xid, &rootAttrs)) {
			config.visible = (rootAttrs.map_state == IsViewable);
		}

		// État plein écran (via _NET_WM_STATE)
		Atom wmState = XInternAtom(display, "_NET_WM_STATE", True);
		if (wmState != None) {
			Atom actualType;
			int actualFormat;
			unsigned long numItems, bytesAfter;
			unsigned char *data = nullptr;

			if (XGetWindowProperty(display, xid, wmState, 0, 1024, False, XA_ATOM, &actualType, &actualFormat,
								   &numItems, &bytesAfter, &data) == Success) {
				if (actualType == XA_ATOM && actualFormat == 32) {
					Atom *atoms = reinterpret_cast<Atom *>(data);
					Atom wmFs = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", True);
					config.fullscreen = false;

					for (unsigned long i = 0; i < numItems; ++i) {
						if (atoms[i] == wmFs) {
							config.fullscreen = true;
							break;
						}
					}
				}
				platform::NkX11Free(data);
			}
		}
	}

	static void SyncWindowFromConfig(Display *display, ::Window xid, const NkWindowConfig &config) {
		if (!display || !xid)
			return;

		// Titre
		XStoreName(display, xid, config.title.CStr());

		// Taille
		XWindowAttributes currentAttrs;
		if (XGetWindowAttributes(display, xid, &currentAttrs)) {
			if (currentAttrs.width != (int)config.width || currentAttrs.height != (int)config.height) {
				XResizeWindow(display, xid, config.width, config.height);
			}
		}

		// Position
		::Window child;
		int currentX = 0, currentY = 0;
		if (XTranslateCoordinates(display, xid, DefaultRootWindow(display), 0, 0, &currentX, &currentY, &child)) {
			if (currentX != config.x || currentY != config.y) {
				XMoveWindow(display, xid, config.x, config.y);
			}
		}

		// Visibilité
		XWindowAttributes rootAttrs;
		if (XGetWindowAttributes(display, xid, &rootAttrs)) {
			bool isVisible = (rootAttrs.map_state == IsViewable);
			if (isVisible != config.visible) {
				if (config.visible) {
					XMapWindow(display, xid);
				} else {
					XUnmapWindow(display, xid);
				}
			}
		}

		XFlush(display);
	}

	// =============================================================================
	// Constructors / Destructor
	// =============================================================================

	NkWindow::NkWindow() = default;

	NkWindow::NkWindow(const NkWindowConfig &c) {
		Create(c);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen) {
			Close();
		}
	}

	// =============================================================================
	// L'icone de la fenetre : _NET_WM_ICON (08/10)
	// =============================================================================
	//
	// Rien ne la posait : la fenetre n'avait pas d'icone dans la barre des taches
	// ni dans Alt+Tab. Le format et la permutation RGBA -> ARGB vivent dans
	// Platform/Common/NkX11Icon.h, communs avec XCB.
	//
	// ⚠️ UN FORMAT « 32 » SE PASSE A XLIB EN `long`, PAS EN uint32. Xlib lit un
	//    `long` par element (8 octets sous LP64) et n'en envoie que les 32 bits de
	//    poids faible. Lui donner le tableau de uint32 lirait un mot sur deux, et
	//    la moitie de l'image au-dela du tampon.
	//
	// ⚠️ `iconPath` SEUL EST REFUSE A VOIX HAUTE : X11 n'a pas d'icone « par
	//    fichier » et NKWindow ne decode pas d'image (il ne depend pas de NKImage).
	static void NkXLibSetIcon(::Display *display, ::Window xid, const NkWindowConfig &config) {
		if (!display || !xid)
			return;
		if (config.iconImages.Empty()) {
			if (!config.iconPath.Empty())
				NkX11RefuseIcon("XLib", config.iconPath.CStr());
			return;
		}
		// Plafond : la plus grande requete du serveur, en mots de 4 octets, moins
		// l'en-tete de ChangeProperty et une marge.
		long maxRequest = XExtendedMaxRequestSize(display);
		if (maxRequest <= 0)
			maxRequest = XMaxRequestSize(display);
		const usize ceiling = maxRequest > 64 ? static_cast<usize>(maxRequest - 64) : 0u;

		NkVector<uint32> cardinals;
		if (NkX11WrapIcons(config.iconImages, ceiling, cardinals) == 0u) {
			NkX11RefuseIcon("XLib", nullptr);
			return;
		}
		NkVector<unsigned long> words;
		words.Reserve(cardinals.Size());
		for (usize i = 0; i < cardinals.Size(); ++i)
			words.PushBack(static_cast<unsigned long>(cardinals[i]));

		const Atom atom = XInternAtom(display, "_NET_WM_ICON", False);
		XChangeProperty(display, xid, atom, XA_CARDINAL, 32, PropModeReplace,
						reinterpret_cast<const unsigned char *>(words.Data()), static_cast<int>(words.Size()));
	}

	// =============================================================================
	// Create
	// =============================================================================

	bool NkWindow::Create(const NkWindowConfig &config) {
		mConfig = config;

		NkScopedSpinLock lock(sDisplayMutex);

		if (!sDisplay) {
			if (config.native.externalDisplayHandle != 0) {
				sDisplay = reinterpret_cast<Display *>(config.native.externalDisplayHandle);
				sDisplayOwned = false;
			} else {
				sDisplay = XOpenDisplay(nullptr);
				sDisplayOwned = true;
			}
			if (!sDisplay) {
				mLastError = NkError(1, "XOpenDisplay failed");
				return false;
			}
		}
		++sWindowCount;

		mData.mDisplay = sDisplay;
		mData.mScreen = DefaultScreen(sDisplay);
		mData.mAppliedHints = config.surfaceHints;
		mData.mParentXid = static_cast<::Window>(config.native.parentWindowHandle);

		const bool useExternal = config.native.useExternalWindow && config.native.externalWindowHandle != 0;
		if (useExternal) {
			mData.mXid = static_cast<::Window>(config.native.externalWindowHandle);
			mData.mExternal = true;
			XWindowAttributes attrs = {};
			if (XGetWindowAttributes(sDisplay, mData.mXid, &attrs) == 0) {
				--sWindowCount;
				if (sWindowCount <= 0) {
					if (sDisplayOwned)
						XCloseDisplay(sDisplay);
					sDisplay = nullptr;
					sDisplayOwned = false;
					sWindowCount = 0;
				}
				mLastError = NkError(2, "Invalid external X11 window.");
				return false;
			}
			NkXLibRegisterWindow(mData.mXid, this);
			mId = NkWESystem::Instance().RegisterWindow(this);

			// Synchroniser mConfig depuis l'état réel de la fenêtre externe
			SyncConfigFromWindow(sDisplay, mData.mXid, mConfig, mData);

			mIsOpen = true;
			return true;
		}

		int x =
			config.centered ? (DisplayWidth(sDisplay, mData.mScreen) - static_cast<int>(config.width)) / 2 : config.x;
		int y =
			config.centered ? (DisplayHeight(sDisplay, mData.mScreen) - static_cast<int>(config.height)) / 2 : config.y;

		// Mettre à jour mConfig avec les coordonnées calculées si centré
		if (config.centered) {
			mConfig.x = x;
			mConfig.y = y;
		}

		// Valeurs par défaut (sans hint)
		Visual *visual = DefaultVisual(sDisplay, mData.mScreen);
		int depth = DefaultDepth(sDisplay, mData.mScreen);
		unsigned long vmask = CWBackPixel | CWBorderPixel | CWEventMask;

		XSetWindowAttributes attrs = {};
		attrs.background_pixel = BlackPixel(sDisplay, mData.mScreen);
		attrs.border_pixel = BlackPixel(sDisplay, mData.mScreen);
		attrs.event_mask = ExposureMask | StructureNotifyMask | KeyPressMask | KeyReleaseMask | ButtonPressMask |
						   ButtonReleaseMask | PointerMotionMask | FocusChangeMask | EnterWindowMask | LeaveWindowMask;

		// ── Consommation du hint GLX VisualId ───────────────────────────────
		// NkWindow ne sait pas que c'est pour OpenGL.
		// Il applique mécaniquement : si le hint GlxVisualId est présent,
		// utiliser la Visual correspondante plutôt que la default.
		if (config.surfaceHints.Has(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID)) {
			VisualID vid =
				static_cast<VisualID>(config.surfaceHints.Get(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID));

			XVisualInfo tmpl{};
			tmpl.visualid = vid;
			int n = 0;
			XVisualInfo *vi = XGetVisualInfo(sDisplay, VisualIDMask, &tmpl, &n);

			if (vi && n > 0) {
				visual = vi->visual;
				depth = vi->depth;
				// Une visual non-default nécessite un colormap dédié
				attrs.colormap = XCreateColormap(sDisplay, DefaultRootWindow(sDisplay), visual, AllocNone);
				vmask |= CWColormap;
				// background_pixel doit être 0 avec une visual RGBA
				attrs.background_pixel = 0;
				platform::NkX11Free(vi);
			}
			// Si XGetVisualInfo échoue : on reste sur la visual par défaut.
			// Le contexte OpenGL échouera plus tard avec un message clair.
		}
		// ── Fin consommation hint ────────────────────────────────────────────

		mData.mXid = XCreateWindow(sDisplay, mData.mParentXid ? mData.mParentXid : DefaultRootWindow(sDisplay), x, y,
								   config.width, config.height, 0,
								   depth, // ← depth éventuellement issu du hint
								   InputOutput,
								   visual, // ← visual éventuellement issue du hint
								   vmask, &attrs);

		if (!mData.mXid) {
			mLastError = NkError(2, "XCreateWindow failed");
			--sWindowCount;
			if (sWindowCount <= 0) {
				if (sDisplayOwned)
					XCloseDisplay(sDisplay);
				sDisplay = nullptr;
				sDisplayOwned = false;
				sWindowCount = 0;
			}
			return false;
		}

		// WM_DELETE_WINDOW
		mData.mWmDeleteWindow = XInternAtom(sDisplay, "WM_DELETE_WINDOW", False);
		XSetWMProtocols(sDisplay, mData.mXid, &mData.mWmDeleteWindow, 1);

		// ── Fenetre SANS bordure (config.frame == false) ─────────────────────
		//
		// config.frame etait purement IGNORE ici : le gestionnaire de fenetres
		// decorait donc toujours. Une application a barre de titre custom — comme
		// NKCode, qui dessine ses propres boutons reduire/agrandir/fermer — se
		// retrouvait avec DEUX jeux de boutons : les siens et ceux du WM.
		//
		// _MOTIF_WM_HINTS est le mecanisme que tous les WM modernes respectent
		// pour cela. La structure fait 5 champs de 32 bits ; seul `decorations`
		// nous interesse, d'ou le drapeau MWM_HINTS_DECORATIONS (1 << 1) seul.
		// Decoration : une seule implementation, partagee avec SetDecorated()
		// pour que creation et execution ne puissent pas diverger.
		SetDecorated(config.frame);

		if (config.native.utilityWindow) {
			Atom wmWindowType = XInternAtom(sDisplay, "_NET_WM_WINDOW_TYPE", False);
			Atom wmWindowTypeUtility = XInternAtom(sDisplay, "_NET_WM_WINDOW_TYPE_UTILITY", False);
			XChangeProperty(sDisplay, mData.mXid, wmWindowType, XA_ATOM, 32, PropModeReplace,
							reinterpret_cast<unsigned char *>(&wmWindowTypeUtility), 1);
		}

		if (config.transparent) {
			Atom opacityAtom = XInternAtom(sDisplay, "_NET_WM_WINDOW_OPACITY", False);
			unsigned long alpha = static_cast<unsigned long>(config.bgColor & 0xFFu);
			if (alpha == 0xFFu)
				alpha = 230u;
			unsigned long opacity = (alpha * 0xFFFFFFFFul) / 255ul;
			XChangeProperty(sDisplay, mData.mXid, opacityAtom, XA_CARDINAL, 32, PropModeReplace,
							reinterpret_cast<unsigned char *>(&opacity), 1);
		}

		// Title
		XStoreName(sDisplay, mData.mXid, config.title.CStr());

		// Icone (_NET_WM_ICON) : avant XMapWindow, pour que le gestionnaire de
		// fenetres la trouve des la premiere apparition.
		NkXLibSetIcon(sDisplay, mData.mXid, config);

		// Size constraints : non-resizable -> taille fixe ; resizable -> taille MINI.
		{
			XSizeHints hints = {};
			if (!config.resizable) {
				hints.flags = PMinSize | PMaxSize;
				hints.min_width = hints.max_width = static_cast<int>(config.width);
				hints.min_height = hints.max_height = static_cast<int>(config.height);
			} else {
				hints.flags = PMinSize;
				hints.min_width = static_cast<int>(config.minWidth);
				hints.min_height = static_cast<int>(config.minHeight);
			}
			XSetWMNormalHints(sDisplay, mData.mXid, &hints);
		}

		if (config.visible) {
			XMapWindow(sDisplay, mData.mXid);
			XFlush(sDisplay);
		}

		NkXLibRegisterWindow(mData.mXid, this);
		mId = NkWESystem::Instance().RegisterWindow(this);

		// (21/10) le contexte de saisie : accents, touches mortes, Compose (NkXLibInput.h)
		mData.mXic = xlibinput::NkXsContext(NkXLibIm(mData.mDisplay), mData.mXid);

		// XDND drop target integration (events are forwarded to NkEventSystem queue).
		mData.mDropTarget = memory::NkGetDefaultAllocator().New<NkXLibDropTarget>(mData.mDisplay, mData.mXid);
		if (mData.mDropTarget) {
			mData.mDropTarget->SetDropEnterCallback(
				NkXLibDropTarget::DropEnterCallback([this](const NkDropEnterEvent &ev) {
					NkDropEnterEvent copy(ev);
					NkWESystem::Events().Enqueue_Public(copy, mId);
				}));
			mData.mDropTarget->SetDropLeaveCallback(
				NkXLibDropTarget::DropLeaveCallback([this](const NkDropLeaveEvent &ev) {
					NkDropLeaveEvent copy(ev);
					NkWESystem::Events().Enqueue_Public(copy, mId);
				}));
			mData.mDropTarget->SetDropFileCallback(
				NkXLibDropTarget::DropFileCallback([this](const NkDropFileEvent &ev) {
					NkDropFileEvent copy(ev);
					NkWESystem::Events().Enqueue_Public(copy, mId);
				}));
			mData.mDropTarget->SetDropTextCallback(
				NkXLibDropTarget::DropTextCallback([this](const NkDropTextEvent &ev) {
					NkDropTextEvent copy(ev);
					NkWESystem::Events().Enqueue_Public(copy, mId);
				}));
		}

		// Synchronisation initiale : mConfig reflète l'état réel
		SyncConfigFromWindow(sDisplay, mData.mXid, mConfig, mData);

		// Fenêtre discrète demandée à la création : appliquer via les setters
		// runtime (ils vérifient les handles et centralisent la mécanique).
		if (config.alwaysOnTop)
			SetAlwaysOnTop(true);
		if (config.opacity < 1.0f)
			SetOpacity(config.opacity);
		if (config.clickThrough)
			SetClickThrough(true);

		mIsOpen = true;
		// (21/12/2026) la place retenue (Core/NkWindowPlace.h, voie generique). Construite, NON PROUVEE
		// sous X11 : le gestionnaire de fenetres peut decaler la position de son cadre.
		NkPlaceReturnGeneric(*this, config);
		return true;
	}

	// =============================================================================
	// Close
	// =============================================================================

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}
		NkPlaceRetainGeneric(*this, mConfig); // (21/12/2026) avant toute destruction
		mIsOpen = false;

		NkXLibUnregisterWindow(mData.mXid);
		NkWESystem::Instance().UnregisterWindow(mId);
		mId = NK_INVALID_WINDOW_ID;

		if (mData.mDropTarget) {
			memory::NkGetDefaultAllocator().Delete(mData.mDropTarget);
			mData.mDropTarget = nullptr;
		}
		if (mData.mXic) { // (21/10) le contexte de saisie, avant la fenetre qu'il sert
			XDestroyIC(mData.mXic);
			mData.mXic = nullptr;
		}

		if (mData.mXid && mData.mDisplay) {
			if (!mData.mExternal) {
				XDestroyWindow(mData.mDisplay, mData.mXid);
				XFlush(mData.mDisplay);
			}
			mData.mXid = 0;
		}

		{
			NkScopedSpinLock lock(sDisplayMutex);
			--sWindowCount;
			if (sWindowCount <= 0 && sDisplay) {
				if (sDisplayOwned)
					XCloseDisplay(sDisplay);
				sDisplay = nullptr;
				sDisplayOwned = false;
				sWindowCount = 0;
			}
		}
		mData.mDisplay = nullptr;
		mData.mExternal = false;
	}

	// =============================================================================
	// Queries
	// =============================================================================

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen && mData.mXid != 0;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen && mData.mDisplay && mData.mXid) {
			// Appel à la fonction libre, pas à une méthode de classe
			SyncConfigFromWindow(mData.mDisplay, mData.mXid, const_cast<NkWindow *>(this)->mConfig, mData);
		}
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		if (!mData.mDisplay || !mData.mXid) {
			return mConfig.title;
		}
		char *title = nullptr;
		if (XFetchName(mData.mDisplay, mData.mXid, &title) && title) {
			NkString result = title;
			platform::NkX11Free(title);

			// Synchroniser mConfig
			const_cast<NkWindow *>(this)->mConfig.title = result;

			return result;
		}
		return mConfig.title;
	}

	NkVec2u NkWindow::GetSize() const {
		if (!mData.mDisplay || !mData.mXid) {
			return {mConfig.width, mConfig.height};
		}
		XWindowAttributes a;
		XGetWindowAttributes(mData.mDisplay, mData.mXid, &a);
		NkVec2u size = {static_cast<uint32>(a.width), static_cast<uint32>(a.height)};

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.width = size.x;
		const_cast<NkWindow *>(this)->mConfig.height = size.y;

		return size;
	}

	NkVec2u NkWindow::GetPosition() const {
		if (!mData.mDisplay || !mData.mXid) {
			return {static_cast<uint32>(mConfig.x), static_cast<uint32>(mConfig.y)};
		}
		::Window child;
		int x = 0, y = 0;
		XTranslateCoordinates(mData.mDisplay, mData.mXid, DefaultRootWindow(mData.mDisplay), 0, 0, &x, &y, &child);
		NkVec2u pos = {static_cast<uint32>(x), static_cast<uint32>(y)};

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.x = pos.x;
		const_cast<NkWindow *>(this)->mConfig.y = pos.y;

		return pos;
	}

	// =============================================================================
	// Moniteurs / Display (XRandR + DPI runtime)
	// =============================================================================

	// Remplit un NkDisplayInfo depuis un CRTC XRandR actif. Calcule le DPI a
	// partir de la taille physique (mm) de l'output relie, et le refresh depuis
	// le mode courant. Retourne false si le CRTC est inactif (pas de mode).
	static bool XLibFillDisplayInfoFromCrtc(Display *display, XRRScreenResources *res, RRCrtc crtc,
											RROutput primaryOutput, uint32 index, NkDisplayInfo &info) {
		XRRCrtcInfo *ci = XRRGetCrtcInfo(display, res, crtc);
		if (!ci)
			return false;

		// Un CRTC sans mode ou sans output est inactif : on l'ignore.
		if (ci->mode == None || ci->noutput == 0) {
			XRRFreeCrtcInfo(ci);
			return false;
		}

		info.index = index;
		info.posX = (int32)ci->x;
		info.posY = (int32)ci->y;
		info.width = (uint32)ci->width;
		info.height = (uint32)ci->height;
		// La resolution physique = resolution logique sous X11 (pas de scaling natif).
		info.physWidth = (uint32)ci->width;
		info.physHeight = (uint32)ci->height;

		// Refresh rate : retrouver le mode courant dans la liste des modes.
		for (int m = 0; m < res->nmode; ++m) {
			const XRRModeInfo &mi = res->modes[m];
			if (mi.id == ci->mode) {
				if (mi.hTotal != 0 && mi.vTotal != 0) {
					double vrefresh = (double)mi.dotClock / ((double)mi.hTotal * (double)mi.vTotal);
					info.refreshRate = (uint32)(vrefresh + 0.5);
				}
				break;
			}
		}

		// Premier output relie a ce CRTC : nom + taille physique (mm) + primaire.
		RROutput out = ci->outputs[0];
		XRROutputInfo *oi = XRRGetOutputInfo(display, res, out);
		if (oi) {
			// Nom lisible (ex. "HDMI-1", "eDP-1").
			if (oi->name && oi->nameLen > 0) {
				usize n = (usize)oi->nameLen;
				if (n > sizeof(info.name) - 1)
					n = sizeof(info.name) - 1;
				for (usize i = 0; i < n; ++i)
					info.name[i] = oi->name[i];
				info.name[n] = '\0';
			}

			// DPI calcule depuis la taille physique (mm). dpi = px * 25.4 / mm.
			float32 dpiX = 96.f, dpiY = 96.f;
			if (oi->mm_width > 0)
				dpiX = (float32)info.width * 25.4f / (float32)oi->mm_width;
			if (oi->mm_height > 0)
				dpiY = (float32)info.height * 25.4f / (float32)oi->mm_height;
			info.dpiX = dpiX;
			info.dpiY = dpiY;
			info.dpiScale = dpiX / 96.f;
			if (info.dpiScale < 0.5f)
				info.dpiScale = 1.f; // garde-fou valeurs aberrantes

			XRRFreeOutputInfo(oi);
		}

		info.isPrimary = (primaryOutput != None && out == primaryOutput);

		XRRFreeCrtcInfo(ci);
		return true;
	}

	// Fallback link-safe : un seul moniteur derive de l'ecran X11 par defaut.
	static NkDisplayInfo XLibFallbackDisplayInfo(Display *display, int screen) {
		NkDisplayInfo info;
		info.index = 0;
		if (display) {
			info.width = info.physWidth = (uint32)DisplayWidth(display, screen);
			info.height = info.physHeight = (uint32)DisplayHeight(display, screen);
			int mmW = DisplayWidthMM(display, screen);
			int mmH = DisplayHeightMM(display, screen);
			float32 dpiX = 96.f, dpiY = 96.f;
			if (mmW > 0)
				dpiX = (float32)info.width * 25.4f / (float32)mmW;
			if (mmH > 0)
				dpiY = (float32)info.height * 25.4f / (float32)mmH;
			info.dpiX = dpiX;
			info.dpiY = dpiY;
			info.dpiScale = dpiX / 96.f;
			if (info.dpiScale < 0.5f)
				info.dpiScale = 1.f;
		} else {
			info.width = info.physWidth = 1920;
			info.height = info.physHeight = 1080;
		}
		info.isPrimary = true;
		const char *nm = "DISPLAY1";
		std::strncpy(info.name, nm, sizeof(info.name) - 1);
		return info;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		Display *display = mData.mDisplay ? mData.mDisplay : sDisplay;
		if (!display) {
			out.PushBack(XLibFallbackDisplayInfo(nullptr, 0));
			return out;
		}

		::Window root = DefaultRootWindow(display);

		// Verifier la disponibilite de l'extension XRandR.
		int eventBase = 0, errorBase = 0;
		if (!XRRQueryExtension(display, &eventBase, &errorBase)) {
			out.PushBack(XLibFallbackDisplayInfo(display, DefaultScreen(display)));
			return out;
		}

		XRRScreenResources *res = XRRGetScreenResources(display, root);
		if (!res) {
			out.PushBack(XLibFallbackDisplayInfo(display, DefaultScreen(display)));
			return out;
		}

		RROutput primary = XRRGetOutputPrimary(display, root);

		uint32 idx = 0;
		for (int i = 0; i < res->ncrtc; ++i) {
			NkDisplayInfo info;
			if (XLibFillDisplayInfoFromCrtc(display, res, res->crtcs[i], primary, idx, info)) {
				out.PushBack(info);
				++idx;
			}
		}

		XRRFreeScreenResources(res);

		// Aucun CRTC actif (cas rare) : fallback.
		if (out.Size() == 0) {
			out.PushBack(XLibFallbackDisplayInfo(display, DefaultScreen(display)));
		}
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		NkVector<NkDisplayInfo> mons = EnumerateMonitors();
		if (mons.Size() == 0) {
			return XLibFallbackDisplayInfo(mData.mDisplay ? mData.mDisplay : sDisplay, mData.mScreen);
		}

		// Determiner le centre de la fenetre dans l'espace ecran virtuel.
		Display *display = mData.mDisplay ? mData.mDisplay : sDisplay;
		int cx = 0, cy = 0;
		bool haveWin = false;
		if (display && mData.mXid) {
			::Window child;
			int wx = 0, wy = 0;
			if (XTranslateCoordinates(display, mData.mXid, DefaultRootWindow(display), 0, 0, &wx, &wy, &child)) {
				XWindowAttributes a;
				if (XGetWindowAttributes(display, mData.mXid, &a)) {
					cx = wx + a.width / 2;
					cy = wy + a.height / 2;
					haveWin = true;
				}
			}
		}

		if (haveWin) {
			// Moniteur dont le rectangle contient le centre de la fenetre.
			for (usize i = 0; i < mons.Size(); ++i) {
				const NkDisplayInfo &d = mons[i];
				if (cx >= d.posX && cx < d.posX + (int32)d.width && cy >= d.posY && cy < d.posY + (int32)d.height) {
					return d;
				}
			}
		}

		// A defaut, le moniteur primaire, sinon le premier.
		for (usize i = 0; i < mons.Size(); ++i) {
			if (mons[i].isPrimary)
				return mons[i];
		}
		return mons[0];
	}

	uint32 NkWindow::GetMonitorCount() const {
		return (uint32)EnumerateMonitors().Size();
	}

	float NkWindow::GetDpiScale() const {
		// Echelle DPI reelle du moniteur portant la fenetre.
		NkDisplayInfo cur = GetCurrentMonitor();
		float scale = cur.dpiScale;
		return (scale > 0.f) ? scale : 1.0f;
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		if (!mData.mDisplay) {
			return {1920, 1080};
		}
		return {static_cast<uint32>(DisplayWidth(mData.mDisplay, mData.mScreen)),
				static_cast<uint32>(DisplayHeight(mData.mDisplay, mData.mScreen))};
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0, 0};
	}

	// =============================================================================
	// Setters
	// =============================================================================

	void NkWindow::SetTitle(const NkString &title) {
		mConfig.title = title;
		if (mData.mDisplay && mData.mXid) {
			XStoreName(mData.mDisplay, mData.mXid, title.CStr());
		}
	}

	void NkWindow::SetSize(uint32 w, uint32 h) {
		mConfig.width = w;
		mConfig.height = h;
		if (mData.mDisplay && mData.mXid) {
			XResizeWindow(mData.mDisplay, mData.mXid, w, h);
		}
	}

	void NkWindow::SetPosition(int32 x, int32 y) {
		mConfig.x = x;
		mConfig.y = y;
		if (mData.mDisplay && mData.mXid) {
			XMoveWindow(mData.mDisplay, mData.mXid, x, y);
		}
	}

	void NkWindow::SetVisible(bool visible) {
		mConfig.visible = visible;
		if (!mData.mDisplay || !mData.mXid) {
			return;
		}
		if (visible) {
			XMapWindow(mData.mDisplay, mData.mXid);
		} else {
			XUnmapWindow(mData.mDisplay, mData.mXid);
		}
		XFlush(mData.mDisplay);
	}

	void NkWindow::Minimize() {
		if (mData.mDisplay && mData.mXid) {
			XIconifyWindow(mData.mDisplay, mData.mXid, mData.mScreen);
		}
		// L'état de visibilité change
		mConfig.visible = false;
	}

	void NkWindow::Maximize() {
		if (!mData.mDisplay || !mData.mXid) {
			return;
		}
		Atom wmState = XInternAtom(mData.mDisplay, "_NET_WM_STATE", False);
		Atom maxH = XInternAtom(mData.mDisplay, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
		Atom maxV = XInternAtom(mData.mDisplay, "_NET_WM_STATE_MAXIMIZED_VERT", False);
		XEvent ev = {};
		ev.type = ClientMessage;
		ev.xclient.window = mData.mXid;
		ev.xclient.message_type = wmState;
		ev.xclient.format = 32;
		ev.xclient.data.l[0] = 1; // _NET_WM_STATE_ADD
		ev.xclient.data.l[1] = static_cast<long>(maxH);
		ev.xclient.data.l[2] = static_cast<long>(maxV);
		XSendEvent(mData.mDisplay, DefaultRootWindow(mData.mDisplay), False,
				   SubstructureNotifyMask | SubstructureRedirectMask, &ev);
		XFlush(mData.mDisplay);

		// Mettre à jour la taille après maximisation
		XWindowAttributes attrs;
		XGetWindowAttributes(mData.mDisplay, mData.mXid, &attrs);
		mConfig.width = attrs.width;
		mConfig.height = attrs.height;
		mConfig.visible = true;
	}

	// Decoration geree par la PROPRIETE _MOTIF_WM_HINTS, que tous les WM
	// modernes respectent. La structure fait 5 champs de 32 bits ; seul
	// `decorations` nous interesse, d'ou le drapeau MWM_HINTS_DECORATIONS seul.
	// Le type de la propriete est l'atome lui-meme : convention Motif.
	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
		if (!mData.mDisplay || !mData.mXid)
			return;

		struct NkMotifWmHints {
				unsigned long flags;
				unsigned long functions;
				unsigned long decorations;
				long inputMode;
				unsigned long status;
		};

		const Atom reason = XInternAtom(mData.mDisplay, "_MOTIF_WM_HINTS", False);
		if (reason == None)
			return;
		NkMotifWmHints hints = {};
		hints.flags = (1UL << 1); // MWM_HINTS_DECORATIONS
		hints.decorations = decorated ? 1UL : 0UL;
		XChangeProperty(mData.mDisplay, mData.mXid, reason, reason, 32, PropModeReplace,
						reinterpret_cast<unsigned char *>(&hints), 5);
		XFlush(mData.mDisplay);
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	// ── Fenêtre discrète ─────────────────────────────────────────────────────────

	// Opacité : propriété _NET_WM_WINDOW_OPACITY (cardinal 0..0xFFFFFFFF), que
	// les compositeurs courants (picom, KWin, Mutter…) appliquent à toute la
	// fenêtre. Sans compositeur actif la propriété est ignorée — l'intention
	// reste mémorisée et s'appliquera dès qu'un compositeur tourne.
	void NkWindow::SetOpacity(float32 opacity) {
		if (opacity < 0.0f)
			opacity = 0.0f;
		if (opacity > 1.0f)
			opacity = 1.0f;
		mConfig.opacity = opacity;
		if (!mData.mDisplay || !mData.mXid)
			return;
		const Atom prop = XInternAtom(mData.mDisplay, "_NET_WM_WINDOW_OPACITY", False);
		if (prop == None)
			return;
		if (opacity >= 1.0f) {
			// Pleinement opaque = absence de propriété (état par défaut propre).
			XDeleteProperty(mData.mDisplay, mData.mXid, prop);
		} else {
			const unsigned long value = static_cast<unsigned long>(opacity * static_cast<float32>(0xFFFFFFFFu) + 0.5f);
			XChangeProperty(mData.mDisplay, mData.mXid, prop, XA_CARDINAL, 32, PropModeReplace,
							reinterpret_cast<const unsigned char *>(&value), 1);
		}
		XFlush(mData.mDisplay);
	}

	float32 NkWindow::GetOpacity() const {
		return mConfig.opacity;
	}

	// ── LA COULEUR DE FOND APRES LA CREATION — non tenue sur ce dorsal ─────
	//
	// La couleur est RANGEE (un accesseur doit rendre ce que l'appelant a
	// demande), mais rien ne la repeint : ce dorsal n'a pas de chemin equivalent
	// a la brosse de fenetre Win32. Le refus est donc NOMME, une fois, plutot
	// que laisse en silence — un reglage muet se prend pour un reglage tenu.
	void NkWindow::SetBackgroundColor(uint32 rgba) {
		mConfig.bgColor = rgba;
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "XLib",
						   "changer la couleur de fond APRES la creation n'est pas implemente sur ce "
						   "dorsal : la valeur est conservee et relue, mais rien n'est repeint. "
						   "Posez `bgColor` dans NkWindowConfig avant Create()");
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}

	// Toujours-devant : _NET_WM_STATE_ABOVE par ClientMessage — même mécanique
	// EWMH que Maximize() ci-dessus, le gestionnaire de fenêtres fait autorité.
	void NkWindow::SetAlwaysOnTop(bool onTop) {
		mConfig.alwaysOnTop = onTop;
		if (!mData.mDisplay || !mData.mXid)
			return;
		const Atom wmState = XInternAtom(mData.mDisplay, "_NET_WM_STATE", False);
		const Atom above = XInternAtom(mData.mDisplay, "_NET_WM_STATE_ABOVE", False);
		if (wmState == None || above == None)
			return;
		XEvent ev = {};
		ev.type = ClientMessage;
		ev.xclient.window = mData.mXid;
		ev.xclient.message_type = wmState;
		ev.xclient.format = 32;
		ev.xclient.data.l[0] = onTop ? 1 : 0; // _NET_WM_STATE_ADD / _NET_WM_STATE_REMOVE
		ev.xclient.data.l[1] = static_cast<long>(above);
		XSendEvent(mData.mDisplay, DefaultRootWindow(mData.mDisplay), False,
				   SubstructureNotifyMask | SubstructureRedirectMask, &ev);
		XFlush(mData.mDisplay);
	}

	bool NkWindow::IsAlwaysOnTop() const {
		// Le WM fait autorité (l'utilisateur peut basculer l'état hors app) :
		// on lit _NET_WM_STATE, comme IsMaximized().
		if (!mData.mDisplay || !mData.mXid)
			// Pas de fenetre native : rien n'a ete applique, donc rien n'est vrai.
			// Meme regle que l'arbitrage du 25/09 — un accesseur decrit le monde.
			return false;
		const Atom wmState = XInternAtom(mData.mDisplay, "_NET_WM_STATE", True);
		const Atom above = XInternAtom(mData.mDisplay, "_NET_WM_STATE_ABOVE", True);
		if (wmState == None || above == None)
			return mConfig.alwaysOnTop;
		Atom actualType = None;
		int actualFormat = 0;
		unsigned long numItems = 0, bytesAfter = 0;
		unsigned char *data = nullptr;
		bool found = false;
		if (XGetWindowProperty(mData.mDisplay, mData.mXid, wmState, 0, 1024, False, XA_ATOM, &actualType, &actualFormat,
							   &numItems, &bytesAfter, &data) == Success) {
			if (actualType == XA_ATOM && actualFormat == 32 && data) {
				const Atom *atoms = reinterpret_cast<const Atom *>(data);
				for (unsigned long i = 0; i < numItems; ++i) {
					if (atoms[i] == above) {
						found = true;
						break;
					}
				}
			}
			platform::NkX11Free(data);
		}
		return found;
	}

	// Click-through : exigerait l'extension Shape (XShapeCombineRectangles sur
	// ShapeInput, lib Xext) que NKWindow ne lie pas encore. On mémorise
	// l'intention sans l'appliquer — chantier noté dans la ROADMAP (« Fenêtre
	// discrète — restes par plateforme »). Pas de demi-mesure silencieuse :
	// IsClickThrough() reflète la DEMANDE, la doc du header dit le support réel.
	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
	}

	bool NkWindow::IsClickThrough() const {
		return mConfig.clickThrough;
	}

	bool NkWindow::IsMaximized() const {
		// Renvoyait `false` en dur : l'icone de la barre de titre restait figee
		// sur « maximiser » meme fenetre maximisee, et Maximize() — qui BASCULE —
		// ne pouvait plus restaurer.
		//
		// Sous X11 c'est le gestionnaire de fenetres qui fait autorite : on lit
		// _NET_WM_STATE. Maximise = les DEUX axes (HORZ et VERT) ; un seul des
		// deux correspond a un demi-ecran, que l'utilisateur ne considere pas
		// comme maximise.
		if (!mData.mDisplay || !mData.mXid)
			return false;
		Atom wmState = XInternAtom(mData.mDisplay, "_NET_WM_STATE", True);
		Atom maxH = XInternAtom(mData.mDisplay, "_NET_WM_STATE_MAXIMIZED_HORZ", True);
		Atom maxV = XInternAtom(mData.mDisplay, "_NET_WM_STATE_MAXIMIZED_VERT", True);
		if (wmState == None || maxH == None || maxV == None)
			return false;

		Atom actualType = None;
		int actualFormat = 0;
		unsigned long numItems = 0, bytesAfter = 0;
		unsigned char *data = nullptr;
		bool horz = false, vert = false;
		if (XGetWindowProperty(mData.mDisplay, mData.mXid, wmState, 0, 1024, False, XA_ATOM, &actualType, &actualFormat,
							   &numItems, &bytesAfter, &data) == Success) {
			if (actualType == XA_ATOM && actualFormat == 32 && data) {
				Atom *atoms = reinterpret_cast<Atom *>(data);
				for (unsigned long i = 0; i < numItems; ++i) {
					if (atoms[i] == maxH)
						horz = true;
					else if (atoms[i] == maxV)
						vert = true;
				}
			}
			platform::NkX11Free(data);
		}
		return horz && vert;
	}

	bool NkWindow::IsMinimized() const {
		return false; // etat iconifie non suivi sur cette plateforme (v1)
	}

	// Hand-off natif (deplacement/redimensionnement) via _NET_WM_MOVERESIZE : le WM
	// prend la main jusqu'au relachement du bouton. direction = enum EWMH.
	static void NkXlibMoveResize(Display *dpy, Window xid, int direction) {
		if (!dpy || !xid)
			return;
		Window root = DefaultRootWindow(dpy);
		Window rr = 0, cr = 0;
		int rx = 0, ry = 0, wx = 0, wy = 0;
		unsigned int mask = 0;
		XQueryPointer(dpy, xid, &rr, &cr, &rx, &ry, &wx, &wy, &mask);
		XUngrabPointer(dpy, CurrentTime);
		XEvent xev;
		memset(&xev, 0, sizeof(xev));
		xev.type = ClientMessage;
		xev.xclient.window = xid;
		xev.xclient.message_type = XInternAtom(dpy, "_NET_WM_MOVERESIZE", False);
		xev.xclient.format = 32;
		xev.xclient.data.l[0] = rx; // souris (coords racine)
		xev.xclient.data.l[1] = ry;
		xev.xclient.data.l[2] = direction; // 0..7 = bords/coins, 8 = move
		xev.xclient.data.l[3] = 1;		   // bouton gauche
		xev.xclient.data.l[4] = 1;		   // source = application
		XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &xev);
		XFlush(dpy);
	}

	void NkWindow::BeginDragMove() {
		NkXlibMoveResize(mData.mDisplay, mData.mXid, 8 /*_NET_WM_MOVERESIZE_MOVE*/);
	}

	void NkWindow::BeginResize(NkResizeEdge edge) {
		int dir = 8;
		switch (edge) { // EWMH _NET_WM_MOVERESIZE_SIZE_*
			case NkResizeEdge::NK_ResizeEdge_Top_Left:
				dir = 0;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top:
				dir = 1;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top_Right:
				dir = 2;
				break;
			case NkResizeEdge::NK_ResizeEdge_Right:
				dir = 3;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Right:
				dir = 4;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom:
				dir = 5;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Left:
				dir = 6;
				break;
			case NkResizeEdge::NK_ResizeEdge_Left:
				dir = 7;
				break;
		}
		NkXlibMoveResize(mData.mDisplay, mData.mXid, dir);
	}

	void NkWindow::Restore() {
		if (mData.mDisplay && mData.mXid) {
			XMapWindow(mData.mDisplay, mData.mXid);
			XFlush(mData.mDisplay);
		}
		// Mettre à jour après restauration
		XWindowAttributes attrs;
		XGetWindowAttributes(mData.mDisplay, mData.mXid, &attrs);
		mConfig.width = attrs.width;
		mConfig.height = attrs.height;
		mConfig.visible = true;
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		if (!mData.mDisplay || !mData.mXid) {
			return;
		}
		mConfig.fullscreen = fullscreen;

		Atom wmState = XInternAtom(mData.mDisplay, "_NET_WM_STATE", False);
		Atom wmFs = XInternAtom(mData.mDisplay, "_NET_WM_STATE_FULLSCREEN", False);
		XEvent ev = {};
		ev.type = ClientMessage;
		ev.xclient.window = mData.mXid;
		ev.xclient.message_type = wmState;
		ev.xclient.format = 32;
		ev.xclient.data.l[0] = fullscreen ? 1 : 0;
		ev.xclient.data.l[1] = static_cast<long>(wmFs);
		XSendEvent(mData.mDisplay, DefaultRootWindow(mData.mDisplay), False,
				   SubstructureNotifyMask | SubstructureRedirectMask, &ev);
		XFlush(mData.mDisplay);

		// Mettre à jour la taille
		if (fullscreen) {
			mConfig.width = DisplayWidth(mData.mDisplay, mData.mScreen);
			mConfig.height = DisplayHeight(mData.mDisplay, mData.mScreen);
		} else {
			XWindowAttributes attrs;
			XGetWindowAttributes(mData.mDisplay, mData.mXid, &attrs);
			mConfig.width = attrs.width;
			mConfig.height = attrs.height;
		}
	}

	// =============================================================================
	// Orientation (desktop no-op)
	// =============================================================================

	bool NkWindow::SupportsOrientationControl() const {
		return false;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation) {
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return NkScreenOrientation::NK_ScreenOrientation_Auto;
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

	// =============================================================================
	// Mouse
	// =============================================================================

	// COORDONNEES CLIENT : ici le warp est DEJA relatif a la fenetre, donc le
	// contrat demande coincide avec l'appel natif. C'est Win32 qui differe, pas
	// X11 -- et c'est pour cela que la nouvelle methode existe : le contrat
	// commun se choisit, il ne se devine pas au cas par cas.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		if (!mData.mDisplay || !mData.mXid) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient refuse : aucune fenetre X11.");
			return false;
		}
		XWarpPointer(mData.mDisplay, None, mData.mXid, 0, 0, 0, 0, (int)x, (int)y);
		XFlush(mData.mDisplay);
		return true;
	}

	void NkWindow::SetMousePosition(uint32 x, uint32 y) {
		if (mData.mDisplay && mData.mXid) {
			XWarpPointer(mData.mDisplay, None, mData.mXid, 0, 0, 0, 0, static_cast<int>(x), static_cast<int>(y));
		}
	}

	void NkWindow::ShowMouse(bool show) {
		if (!mData.mDisplay || !mData.mXid) {
			return;
		}
		if (show) {
			XUndefineCursor(mData.mDisplay, mData.mXid);
		} else {
			static Cursor blankCursor = 0;
			if (!blankCursor) {
				XColor dummy = {};
				char data[1] = {};
				Pixmap blank = XCreateBitmapFromData(mData.mDisplay, mData.mXid, data, 1, 1);
				blankCursor = XCreatePixmapCursor(mData.mDisplay, blank, blank, &dummy, &dummy, 0, 0);
				XFreePixmap(mData.mDisplay, blank);
			}
			XDefineCursor(mData.mDisplay, mData.mXid, blankCursor);
		}
		XFlush(mData.mDisplay);
	}

	void NkWindow::CaptureMouse(bool capture) {
		// ⚠️ CE CORPS ETAIT ENTIEREMENT VIDE -- pas meme un `(void)capture;`.
		//    Et il l'etait sur ce dorsal SEUL : `ShowMouse` et
		//    `ClipMouseToClient` y sont, eux, implementes. C'est pourquoi
		//    « les methodes curseur ne marchent pas » etait a la fois vrai et
		//    faux chez l'utilisateur du 26/09 : sur X11, deux agissent et une
		//    est muette. *Ne jamais juger une famille de methodes en bloc.*
		//
		//    La capture (XGrabPointer) n'est pas cablee ici. Tant qu'elle ne
		//    l'est pas, l'appel le DIT au lieu de ne rien faire.
		(void)capture;
		NkWindowRefuseMethod("CaptureMouse", "XLib",
							 "La capture du pointeur (XGrabPointer) n'est pas cablee sur ce "
							 "dorsal ; ShowMouse et ClipMouseToClient, eux, agissent.");
	}

	void NkWindow::ClipMouseToClient(bool clip) {
		if (!mData.mDisplay || !mData.mXid)
			return;
		if (clip) {
			// XGrabPointer avec confine_to=window restreint le pointeur
			// a la zone client de la fenetre. owner_events=True propage
			// les events normalement.
			XGrabPointer(mData.mDisplay, mData.mXid, True, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
						 GrabModeAsync, GrabModeAsync,
						 mData.mXid, // confine_to = la fenetre elle-meme
						 None,		 // cursor (None = default)
						 CurrentTime);
		} else {
			XUngrabPointer(mData.mDisplay, CurrentTime);
		}
		XFlush(mData.mDisplay);
	}

	// =============================================================================
	// Web / extras (desktop no-op)
	// =============================================================================

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &) {
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return {};
	}

	void NkWindow::SetProgress(float) {
	}

	// Desktop X11 : clavier physique, pas de clavier logiciel. No-op.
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

	// =============================================================================
	// Surface
	// =============================================================================

	NkSurfaceDesc NkWindow::GetSurfaceDesc() const {
		NkSurfaceDesc sd;
		auto sz = GetSize(); // GetSize synchronise déjà mConfig
		sd.width = sz.x;
		sd.height = sz.y;
		sd.dpi = GetDpiScale();
		sd.display = mData.mDisplay;
		sd.window = mData.mXid;
		sd.screen = mData.mScreen;
		sd.appliedHints = mData.mAppliedHints;
		return sd;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB
