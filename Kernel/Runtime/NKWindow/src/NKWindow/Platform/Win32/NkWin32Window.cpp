// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWin32Window.cpp
// Implémentation Win32 de NkWindow sans PIMPL.
//
// Points appliqués :
//   Point 2 : sWin32WindowMap et sWin32LastWindow sont static dans ce .cpp
//   Point 4 : WM_DESTROY conditionne PostQuitMessage à la dernière fenêtre
//   Point 6 : OleInitialize/OleUninitialize retirés — gérés par NkSystem
//   Point 7 : Synchronisation complète entre mData et mConfig
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#include "NkWin32Window.h"
#include "NKWindow/Platform/Win32/NkWin32DropTarget.h"
#include "NKWindow/Platform/Win32/NkWin32Maximized.h" // (17/12/2026, W1) Maximize idempotent, plein ecran sur SON ecran
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowAudit.h"	// ce que Win32 ne tient pas, il le DIT
#include "NKWindow/Core/NkWindowIdentity.h" // (19/11) l'AUMID : une identite par executable
#include "NKWindow/Core/NkWindowPlace.h"	// (21/12/2026) la place retenue de chaque fenetre
#include "NKPlatform/NkEnv.h"				// (19/11) NK_DIRE_AUMID
#include <stdio.h>							// (19/11) NK_DIRE_AUMID : une ligne sur la sortie standard
#include <stdlib.h>							// (12/12) getenv : NK_ENTREE_MUTATION
#include "NKLogger/NkLog.h"					// SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKWindow/Platform/Win32/NkWin32EventSystem.h"
#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKContainers/String/NkWString.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dwmapi.h>
#include <shobjidl.h> // SetCurrentProcessExplicitAppUserModelID
#include <string>
#include <unordered_map>
#include <vector>
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")

// Dynamic loading of DPI-aware APIs (Windows 10 1607+)
#ifndef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((DPI_AWARENESS_CONTEXT) - 4)
#endif

typedef DPI_AWARENESS_CONTEXT(WINAPI *SetThreadDpiAwarenessContextProc)(DPI_AWARENESS_CONTEXT);
typedef UINT(WINAPI *GetDpiForWindowProc)(HWND);
// GetDpiForMonitor : shcore.dll (Windows 8.1+). MONITOR_DPI_TYPE passé en int
// (0 = MDT_EFFECTIVE_DPI) pour éviter d'inclure <shellscalingapi.h>.
typedef HRESULT(WINAPI *GetDpiForMonitorProc)(HMONITOR, int, UINT *, UINT *);

namespace {

	SetThreadDpiAwarenessContextProc pSetThreadDpiAwarenessContext = nullptr;
	GetDpiForWindowProc pGetDpiForWindow = nullptr;
	GetDpiForMonitorProc pGetDpiForMonitor = nullptr;
	bool sDpiAPIsInitialized = false;

	const IID kIIDTaskbarList3 = {0xEA1AFB91, 0x9E28, 0x4B86, {0x90, 0xE9, 0x9E, 0x9F, 0x8A, 0x5E, 0xEA, 0x84}};

	typedef BOOL(WINAPI *SetProcessDpiAwarenessContextProc)(DPI_AWARENESS_CONTEXT);

	void InitializeDpiAPIs() {
		if (sDpiAPIsInitialized)
			return;
		sDpiAPIsInitialized = true;
		HMODULE user32 = GetModuleHandleA("user32.dll");
		if (user32) {
			pSetThreadDpiAwarenessContext =
				(SetThreadDpiAwarenessContextProc)GetProcAddress(user32, "SetThreadDpiAwarenessContext");
			pGetDpiForWindow = (GetDpiForWindowProc)GetProcAddress(user32, "GetDpiForWindow");
			// DPI-awareness au niveau PROCESS (per-monitor v2) : sans ça, sur un moniteur >100 %
			// Windows fait rendre l'app en résolution LOGIQUE puis l'UPSCALE vers le physique
			// -> tout est flou (icônes ET texte). Avec, on rend en pixels PHYSIQUES = net.
			// Doit être appelé AVANT toute fenêtre (ici : à la 1re création). Échoue sans effet
			// si un manifeste a déjà fixé l'awareness — acceptable.
			SetProcessDpiAwarenessContextProc pSetProcessDpiAwarenessContext =
				(SetProcessDpiAwarenessContextProc)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
			if (pSetProcessDpiAwarenessContext)
				pSetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
		}
		// shcore.dll (Win 8.1+) pour le DPI par moniteur. Chargée une fois,
		// jamais libérée (vit toute la durée du process) — acceptable.
		HMODULE shcore = LoadLibraryA("shcore.dll");
		if (shcore) {
			pGetDpiForMonitor = (GetDpiForMonitorProc)GetProcAddress(shcore, "GetDpiForMonitor");
		}
	}

	DPI_AWARENESS_CONTEXT NkSetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT ctx) {
		return pSetThreadDpiAwarenessContext ? pSetThreadDpiAwarenessContext(ctx) : nullptr;
	}

	UINT NkGetDpiForWindow(HWND hwnd) {
		return pGetDpiForWindow ? pGetDpiForWindow(hwnd) : USER_DEFAULT_SCREEN_DPI;
	}

} // anonymous namespace

namespace nkentseu {
	using namespace math;

	// =============================================================================
	// Point 2 : registre backend — static dans ce .cpp, invisible à l'extérieur
	// =============================================================================

	// Function-local statics to avoid SIOF with the custom allocator
	static NkUnorderedMap<HWND, NkWindow *> &Win32WindowMap() {
		static NkUnorderedMap<HWND, NkWindow *> sMap;
		return sMap;
	}

	static NkWindow *&Win32LastWindow() {
		static NkWindow *sLast = nullptr;
		return sLast;
	}

	NkWindow *NkWin32FindWindow(HWND hwnd) {
		auto *win = Win32WindowMap().Find(hwnd);
		return win ? *win : nullptr;
	}

	void NkWin32RegisterWindow(HWND hwnd, NkWindow *win) {
		Win32WindowMap()[hwnd] = win;
		Win32LastWindow() = win;
	}

	void NkWin32UnregisterWindow(HWND hwnd) {
		auto &map = Win32WindowMap();
		auto *win = map.Find(hwnd);
		if (!win)
			return;

		NkWindow *w = *win;
		map.Erase(hwnd);

		if (Win32LastWindow() == w) {
			NkWindow *first = nullptr;
			map.ForEach([&](HWND, NkWindow *v) {
				if (!first)
					first = v;
			});
			Win32LastWindow() = first;
		}
	}

	NkWindow *NkWin32GetLastWindow() {
		return Win32LastWindow();
	}

	// =============================================================================
	// Helpers UTF-8 ↔ Wide
	// =============================================================================

	static NkWString NkUtf8ToWide(const NkString &s) {
		if (s.Empty())
			return {};
		int len = MultiByteToWideChar(CP_UTF8, 0, s.CStr(), (int)s.Size(), nullptr, 0);
		NkWString ws((size_t)len, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, s.CStr(), (int)s.Size(), ws.Data(), len);
		return ws;
	}

	static NkString NkWideToUtf8(const NkWString &ws) {
		if (ws.Empty())
			return {};
		int len = WideCharToMultiByte(CP_UTF8, 0, ws.CStr(), (int)ws.Size(), nullptr, 0, nullptr, nullptr);
		NkString s((size_t)len, '\0');
		WideCharToMultiByte(CP_UTF8, 0, ws.CStr(), (int)ws.Size(), s.Data(), len, nullptr, nullptr);
		return NkString(s.CStr());
	}

	static void DestroyWindowIcons(NkWindowData &data) {
		if (data.mIconBig && data.mIconBig != data.mIconSmall) {
			DestroyIcon(data.mIconBig);
		}
		if (data.mIconSmall) {
			DestroyIcon(data.mIconSmall);
		}
		data.mIconSmall = nullptr;
		data.mIconBig = nullptr;
	}

	static void ApplyWindowIcons(HWND hwnd, NkWindowData &data, const NkString &iconPath) {
		if (!hwnd || iconPath.Empty())
			return;

		DestroyWindowIcons(data);

		const NkWString wPath = NkUtf8ToWide(iconPath);
		const int smallW = GetSystemMetrics(SM_CXSMICON);
		const int smallH = GetSystemMetrics(SM_CYSMICON);
		const int bigW = GetSystemMetrics(SM_CXICON);
		const int bigH = GetSystemMetrics(SM_CYICON);

		HICON smallIcon =
			reinterpret_cast<HICON>(LoadImageW(nullptr, wPath.CStr(), IMAGE_ICON, smallW, smallH, LR_LOADFROMFILE));
		HICON bigIcon =
			reinterpret_cast<HICON>(LoadImageW(nullptr, wPath.CStr(), IMAGE_ICON, bigW, bigH, LR_LOADFROMFILE));

		if (!smallIcon && !bigIcon)
			return;

		data.mIconSmall = smallIcon ? smallIcon : bigIcon;
		data.mIconBig = bigIcon ? bigIcon : smallIcon;

		if (data.mIconSmall) {
			SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(data.mIconSmall));
		}
		if (data.mIconBig) {
			SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(data.mIconBig));
		}
	}

	static void ApplyTransparency(HWND hwnd) {
		if (!hwnd)
			return;
		SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);

		DWM_BLURBEHIND bb = {};
		bb.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION;
		bb.fEnable = TRUE;
		bb.fTransitionOnMaximized = FALSE;
		HRGN region = CreateRectRgn(-1, -1, 0, 0);
		bb.hRgnBlur = region;
		DwmEnableBlurBehindWindow(hwnd, &bb);
		if (region)
			DeleteObject(region);
	}

	static void ApplyShadow(HWND hwnd) {
		if (!hwnd)
			return;
		BOOL ncr = TRUE;
		DwmSetWindowAttribute(hwnd, DWMWA_NCRENDERING_ENABLED, &ncr, sizeof(ncr));
		const MARGINS shadow = {1, 1, 1, 1};
		DwmExtendFrameIntoClientArea(hwnd, &shadow);
	}

	// =============================================================================
	// LE FOND DE LA FENETRE — `bgColor`, enfin lu (25/09)
	//
	// AVANT : `wc.hbrBackground = BLACK_BRUSH`, en dur. C'est CETTE brosse que
	// Windows etale sur la zone nouvellement decouverte pendant un
	// redimensionnement, avant que l'application ait eu sa chance de peindre.
	// D'ou le clignotement NOIR au redimensionnement, sur toutes les
	// applications — pendant que `bgColor` valait `0x141414FF` et n'etait lu
	// nulle part.
	//
	// ⚠️ CHANGEMENT VISIBLE, ASSUME : le clignotement passe du NOIR PUR au
	//    `0x141414` par defaut. Ce n'est pas une regression — c'est la valeur que
	//    `NkWindowConfig` annonce depuis le debut, et elle est plus proche du
	//    theme sombre des editeurs que le noir qu'elle n'a jamais remplace.
	//
	// ⚠️ LA BROSSE APPARTIENT A LA CLASSE, PAS A LA FENETRE, et la classe est
	//    nommee par `config.name`. Deux fenetres de MEME `name` et de `bgColor`
	//    DIFFERENTS partagent donc la brosse de la premiere enregistree. Ce n'est
	//    pas rattrapable sans repeindre nous-memes a chaque WM_ERASEBKGND — ce qui
	//    rendrait le clignotement que le code actuel evite en ne peignant RIEN
	//    (WM_ERASEBKGND rend 1 sans toucher au HDC). Le second appelant recoit
	//    donc un REFUS NOMME au lieu d'une couleur silencieusement ignoree.
	//
	// ⚠️ DUREE DE VIE — ET UN PIEGE PAYE LE 25/09. `NkWindow::Close()` appelle
	//    `UnregisterClassW`, et `UnregisterClass` DETRUIT la brosse de fond de la
	//    classe. Une premiere version gardait un cache de brosses par couleur
	//    pour le processus : la deuxieme fenetre recevait donc un HBRUSH MORT,
	//    et `CreateWindowExW` echouait. Le banc l'a vu parce qu'il ouvre
	//    plusieurs fenetres dans un seul processus ; un banc a une fenetre
	//    serait reste vert.
	//    Regle : la brosse est creee UNIQUEMENT quand la classe ne l'est pas
	//    encore, et c'est `UnregisterClass` qui la detruit. Si la classe existe
	//    deja, on reprend LA SIENNE — jamais une copie, jamais un cache.
	// =============================================================================
	static COLORREF NkWin32BackgroundColor(uint32 rgba) {
		// `bgColor` est 0xRRGGBBAA ; COLORREF est 0x00BBGGRR. L'alpha n'a pas de
		// sens pour une brosse GDI : il est ignore, et c'est dit ici plutot que
		// laisse deviner.
		return RGB((rgba >> 24) & 0xFF, (rgba >> 16) & 0xFF, (rgba >> 8) & 0xFF);
	}

	// =============================================================================
	// LE STYLE VIENT DE LA CONFIGURATION — il ne la contredit plus
	//
	// AVANT (jusqu'au 25/09/2026) : `mDwStyle = WS_OVERLAPPEDWINDOW` quoi qu'il
	// arrive. Ce seul mot contient WS_THICKFRAME, WS_MINIMIZEBOX et
	// WS_MAXIMIZEBOX : `resizable = false` etait accepte puis jete. Un
	// utilisateur a perdu du temps a chercher l'erreur chez lui.
	//
	// ⚠️ EQUIVALENCE AUX DEFAUTS. Avec la configuration par defaut (frame,
	//    resizable, minimizable, maximizable tous vrais) cette fonction rend
	//    EXACTEMENT WS_OVERLAPPEDWINDOW (= WS_OVERLAPPED | WS_CAPTION |
	//    WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX), et pour
	//    `frame = false` exactement l'ancien WS_POPUP | WS_THICKFRAME |
	//    WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX. NKWindow est
	//    partage par TOUTES les applications : aucune d'elles ne doit voir sa
	//    fenetre changer parce qu'on a corrige celles qui demandaient autre
	//    chose.
	//
	// ⚠️ `maximizable` est SUBORDONNE a `resizable` : maximiser, c'est
	//    redimensionner. Laisser WS_MAXIMIZEBOX sur une fenetre declaree non
	//    redimensionnable offrirait un bouton qui fait precisement ce qui vient
	//    d'etre interdit.
	//
	// ⚠️ FENETRE SANS CADRE (`frame = false`). WS_THICKFRAME y etait garde
	//    EXPRES : sa bordure invisible donne l'accrochage Aero et le
	//    redimensionnement natif que `BeginResize` relaie depuis notre propre
	//    decoration. DECISION : `resizable = false` l'emporte. Le style tombe,
	//    l'accrochage Aero est perdu, `BeginResize` refuse au journal — et c'est
	//    juste : une fenetre declaree non redimensionnable n'a aucun bord a
	//    accrocher. WS_CAPTION et WS_SYSMENU restent (animation de reduction et
	//    menu systeme ; ils ne peignent aucun pixel puisque WM_NCCALCSIZE rend
	//    toute la fenetre cliente).
	// =============================================================================
	static DWORD NkWin32ComposeStyle(const NkWindowConfig &c) {
		// (05/11) LIMITE CONNUE : le panneau des dispositions de Windows 11 n'apparait que fenetre agrandie. Essais de
		// Rodolf a la main, sans effet sur la fenetre non agrandie : WS_OVERLAPPED au lieu de WS_POPUP,
		// DwmDefWindowProc avant nos messages, un pixel de cadre en bas. La cause n'est pas trouvee. Le lever demande
		// un autre essai que ces trois-la.
		DWORD style = (c.frame ? WS_OVERLAPPED : WS_POPUP) | WS_CAPTION | WS_SYSMENU;
		if (c.resizable)
			style |= WS_THICKFRAME;
		if (c.minimizable)
			style |= WS_MINIMIZEBOX;
		if (c.maximizable && c.resizable)
			style |= WS_MAXIMIZEBOX;
		return style;
	}

	// =============================================================================
	// Menu systeme : griser ce qui est interdit
	//
	// Le style suffit pour `resizable`/`minimizable`/`maximizable` (Windows grise
	// les boutons correspondants tout seul), mais PAS pour `closable` ni
	// `movable` : il n'existe aucun style « pas de bouton X » ni « pas de
	// deplacement ». Ces deux-la passent par le menu systeme — et griser SC_CLOSE
	// eteint AUSSI le bouton X de la barre de titre, c'est le meme item.
	//
	// ⚠️ Griser ne suffit pas non plus a lui seul : le double-clic sur la barre de
	//    titre, Alt+F4 et le glisser de titre n'ouvrent pas le menu, ils envoient
	//    directement le WM_SYSCOMMAND. Le filtre qui les arrete vit dans
	//    NkWin32EventSystem.cpp. Les deux moities sont necessaires ; aucune ne
	//    tient seule.
	// =============================================================================
	static void NkWin32ApplySystemMenu(HWND hwnd, const NkWindowConfig &c) {
		if (!hwnd)
			return;
		if (c.closable && c.movable && c.resizable && c.minimizable && c.maximizable)
			return; // rien d'interdit : ne pas toucher au menu du systeme
		HMENU menu = GetSystemMenu(hwnd, FALSE);
		if (!menu)
			return;
		const UINT off = MF_BYCOMMAND | MF_GRAYED | MF_DISABLED;
		if (!c.closable)
			EnableMenuItem(menu, SC_CLOSE, off);
		if (!c.movable)
			EnableMenuItem(menu, SC_MOVE, off);
		if (!c.resizable)
			EnableMenuItem(menu, SC_SIZE, off);
		if (!c.minimizable)
			EnableMenuItem(menu, SC_MINIMIZE, off);
		if (!c.maximizable || !c.resizable)
			EnableMenuItem(menu, SC_MAXIMIZE, off);
	}

	// =============================================================================
	// CLIENT -> FENETRE : UN SEUL CALCUL, UNE SEULE GARDE
	//
	// LE DEFAUT DU 20/09, CORRIGE ICI LE 25/09 : `SetSize(GetSize())` n'etait PAS
	// l'identite. La fenetre grossissait de +16 px en largeur et +39 en hauteur
	// A CHAQUE LANCEMENT des editeurs, parce qu'ils sauvent leur geometrie a la
	// fermeture et la restaurent au demarrage.
	//
	// LA CAUSE : `Create` portait la garde
	//     if (!mData.mBorderless) AdjustWindowRectEx(...)
	// et `SetSize` comme `SyncWindowFromConfig` appliquaient `AdjustWindowRectEx`
	// SANS ELLE. Or une fenetre sans cadre garde WS_CAPTION | WS_THICKFRAME dans
	// son STYLE (ils portent le menu systeme et l'accrochage) pendant que
	// WM_NCCALCSIZE rend TOUTE la fenetre cliente. `AdjustWindowRectEx` ajoutait
	// donc un cadre qui n'existe pas, et ce cadre devenait du CLIENT au message
	// suivant. Exactement +16/+39 : la taille du cadre que le style annonce.
	//
	// LE MEME CALCUL A TROIS SITES, GARDE A UN SEUL. La garde manquante etait a
	// dix lignes de celle qui existait. Il n'y a donc plus trois calculs : il y a
	// CETTE fonction, et les trois sites l'appellent.
	//
	// ⚠️ Le style est lu VIVANT (`GetWindowLongW`) et non dans `mData.mDwStyle` :
	//    `SetDecorated` peut l'avoir change depuis la creation, et calculer un
	//    cadre avec un style perime est la meme faute sous un autre nom.
	// =============================================================================
	static void NkWin32WindowSizeFromClient(HWND hwnd, bool borderless, LONG clientW, LONG clientH, LONG &windowW,
											LONG &windowH) {
		RECT rc = {0, 0, clientW, clientH};
		// Fenetre SANS cadre : WM_NCCALCSIZE rend toute la fenetre cliente, donc
		// fenetre == client et il n'y a RIEN a ajouter.
		if (!borderless && hwnd) {
			const DWORD st = static_cast<DWORD>(GetWindowLongW(hwnd, GWL_STYLE));
			const DWORD ex = static_cast<DWORD>(GetWindowLongW(hwnd, GWL_EXSTYLE));
			AdjustWindowRectEx(&rc, st, FALSE, ex);
		}
		windowW = rc.right - rc.left;
		windowH = rc.bottom - rc.top;
	}

	// =============================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =============================================================================

	// (17/12/2026, fenetres-natives, W4) La place d'avant le plein ecran, gardee sur la fenetre par SetFullscreen(true)
	// le temps du plein ecran (voir NkWin32BeforeFullscreen, plus bas) : definie ICI pour que SyncConfigFromWindow la
	// lise.
	static const wchar_t *const kNkPropertyBeforeFullscreen = L"NkAvantPleinEcran";

	static void SyncConfigFromWindow(HWND hwnd, NkWindowConfig &config, const NkWindowData &data) {
		if (!hwnd)
			return;

		// Récupérer la position
		RECT winRect;
		GetWindowRect(hwnd, &winRect);
		config.x = winRect.left;
		config.y = winRect.top;

		// Récupérer la taille client
		RECT clientRect;
		GetClientRect(hwnd, &clientRect);
		config.width = clientRect.right - clientRect.left;
		config.height = clientRect.bottom - clientRect.top;

		// État fenêtré / plein écran
		// (17/12/2026, fenetres-natives, W4) LE STYLE WS_POPUP NE DIT PAS LE PLEIN ECRAN : une fenetre SANS CADRE
		// (frame = false) est WS_POPUP aussi, et GetConfig().fullscreen etait VRAI pour toute la famille sans cadre
		// (NKCode, Nogee, NKLettering...) : sa barre de titre se serait crue en plein ecran (le banc de la famille l'a
		// montre). Une fenetre sans cadre est en plein ecran quand SetFullscreen(true) a garde sa place d'avant ; une
		// fenetre AVEC cadre garde la regle du style (elle n'est WS_POPUP qu'en plein ecran). Contre-epreuve
		// NK_WIN32_MUTATION=plein-ecran-style : l'ancien calcul, ci-dessous.
		//     config.fullscreen = (GetWindowLongW(hwnd, GWL_STYLE) & WS_POPUP) != 0;
		const bool styleSingle = (GetWindowLongW(hwnd, GWL_STYLE) & WS_POPUP) != 0;
		if (NkWin32Mutation("plein-ecran-style")) {
			config.fullscreen = styleSingle;
		} else {
			config.fullscreen =
				GetPropW(hwnd, kNkPropertyBeforeFullscreen) != nullptr || (!data.mBorderless && styleSingle);
		}

		// Visibilité
		config.visible = IsWindowVisible(hwnd) != 0;

		// Titre
		int len = GetWindowTextLengthW(hwnd);
		if (len > 0) {
			NkWString ws((size_t)len + 1, L'\0');
			GetWindowTextW(hwnd, ws.Data(), len + 1);
			ws.Resize((size_t)len);
			config.title = NkWideToUtf8(ws);
		}
	}

	// (24/12/2026) PLACER OU DIMENSIONNER N'ACTIVE JAMAIS. `SetWindowPos` sans `SWP_NOACTIVATE` ACTIVE la
	// fenetre, meme CACHEE : elle devient la fenetre active de son fil et, si le processus en a le droit (lance depuis
	// l'arbre du processus de premier plan), le PREMIER PLAN. Le 24/12, un jeu de banc lance `--fenetre-cachee`
	// (MockST2) a ainsi pris le clavier a une demonstration de NKCode : invisible, mais au premier plan (ses journaux
	// notaient des « perte de focus », que Windows n'envoie qu'a une fenetre qui a ete active). L'activation d'une
	// fenetre visible reste le travail du bloc explicite de `Create` (SW_SHOWNORMAL, SetForegroundWindow, SetFocus).
	// Banc : essai M de NkWindowSonde (`--seul-m`, sur un bureau Windows isole). Contre-epreuve :
	// NK_WIN32_MUTATION=active-cachee rend les anciens drapeaux (sans SWP_NOACTIVATE) : m1 a m3 rougissent.
	static UINT NkWin32ShowWithoutActivating() {
		return NkWin32Mutation("active-cachee") ? 0u : static_cast<UINT>(SWP_NOACTIVATE);
	}

	static void SyncWindowFromConfig(HWND hwnd, const NkWindowConfig &config, bool borderless) {
		if (!hwnd)
			return;

		// Titre
		SetWindowTextW(hwnd, NkUtf8ToWide(config.title).CStr());

		// Redimensionner si nécessaire
		RECT currentRect;
		GetClientRect(hwnd, &currentRect);
		uint32 currentW = currentRect.right - currentRect.left;
		uint32 currentH = currentRect.bottom - currentRect.top;

		if (currentW != config.width || currentH != config.height) {
			// `config.width/height` sont une taille CLIENT (cf. le contrat en tete
			// de NkWindowConfig.h) : la conversion passe par le calcul unique.
			LONG fw = 0, fh = 0;
			NkWin32WindowSizeFromClient(hwnd, borderless, (LONG)config.width, (LONG)config.height, fw, fh);
			SetWindowPos(hwnd, nullptr, 0, 0, fw, fh, SWP_NOMOVE | SWP_NOZORDER);
		}

		// Position
		RECT winRect;
		GetWindowRect(hwnd, &winRect);
		if (winRect.left != config.x || winRect.top != config.y) {
			SetWindowPos(hwnd, nullptr, config.x, config.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		}

		// Visibilité
		bool isVisible = IsWindowVisible(hwnd) != 0;
		if (isVisible != config.visible) {
			ShowWindow(hwnd, config.visible ? SW_SHOW : SW_HIDE);
		}
	}

	// =============================================================================
	// NkWindow — constructeurs / destructeur
	// =============================================================================

	NkWindow::NkWindow() {
	}

	// =============================================================================
	// (21/12/2026) LA PLACE RETENUE — le pourquoi est dans Core/NkWindowPlace.h
	// =============================================================================
	// Rodolf, 20/12 : « retienne la position et la taille, maximiser ou non ». Close retient (NkWin32RetainPlace, plus
	// bas, apres NkWin32BeforeFullscreen qu'elle lit), Create rend (NkWin32ReturnPlace).
	// L'AGRANDI EN ATTENTE d'une fenetre nee cachee : une propriete de la fenetre, pas un champ de NkWindowData (son
	// en-tete est lu par tout le depot), comme la place d'avant le plein ecran. SetVisible(true) la consomme.
	static const wchar_t *const kNkPropertyPlaceMaximized = L"NkPlaceAgrandie";

	static bool NkWin32ReportPlace() {
		const char *v = env::GetEnvVar("NK_DIRE_PLACE");
		return v != nullptr && v[0] == '1';
	}

	static void NkWin32FillScreen(HMONITOR hmon, NkPlaceScreen &e) {
		MONITORINFOEXW mi{};
		mi.cbSize = sizeof(mi);
		if (!hmon || !GetMonitorInfoW(hmon, &mi))
			return;
		e.x = (int32)mi.rcMonitor.left;
		e.y = (int32)mi.rcMonitor.top;
		e.width = (int32)(mi.rcMonitor.right - mi.rcMonitor.left);
		e.height = (int32)(mi.rcMonitor.bottom - mi.rcMonitor.top);
		e.tx = (int32)mi.rcWork.left;
		e.ty = (int32)mi.rcWork.top;
		e.twidth = (int32)(mi.rcWork.right - mi.rcWork.left);
		e.theight = (int32)(mi.rcWork.bottom - mi.rcWork.top);
		e.main = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
		const NkString name = NkWideToUtf8(NkWString(mi.szDevice));
		usize i = 0;
		for (; i < name.Size() && i + 1 < sizeof(e.name); ++i)
			e.name[i] = name.CStr()[i];
		e.name[i] = 0;
	}

	struct NkWin32ScreenList {
			NkPlaceScreen *screens;
			uint32 cap;
			uint32 n;
	};

	static BOOL CALLBACK NkWin32PlaceScreenProc(HMONITOR hmon, HDC, LPRECT, LPARAM lp) {
		auto *l = reinterpret_cast<NkWin32ScreenList *>(lp);
		if (l->n < l->cap) {
			l->screens[l->n] = NkPlaceScreen{};
			NkWin32FillScreen(hmon, l->screens[l->n]);
			++l->n;
		}
		return TRUE;
	}

	/// Les ecrans branches, leur zone de travail comprise (EnumDisplayMonitors reflete le branchement REEL).
	static uint32 NkWin32ListScreens(NkPlaceScreen *screens, uint32 cap) {
		NkWin32ScreenList l{screens, cap, 0u};
		EnumDisplayMonitors(nullptr, nullptr, NkWin32PlaceScreenProc, reinterpret_cast<LPARAM>(&l));
		return l.n;
	}

	/// Rend la place retenue a une fenetre qui vient d'etre creee, AVANT sa premiere apparition. Vrai si une place a
	/// ete posee ; `agrandie` dit si la fenetre doit apparaitre agrandie.
	static bool NkWin32ReturnPlace(HWND hwnd, const NkWindowConfig &config, bool &maximized) {
		maximized = false;
		NkPlaceRecordVerdict(NkPlaceVerdict::NK_PlaceVerdict_None);
		const char *reason = nullptr;
		if (!hwnd || !NkPlaceAllowed(config, &reason)) {
			if (NkWin32ReportPlace())
				::printf("[nkwindow] place NON LUE (%s) : %s\n", config.name.CStr(), reason ? reason : "?");
			return false;
		}
		NkPlaceWindow retained;
		if (!NkPlaceLoad(config, retained)) {
			if (NkWin32ReportPlace())
				::printf("[nkwindow] place AUCUNE (%s) : %s\n", config.name.CStr(), NkPlacePath(config).CStr());
			return false;
		}
		NkPlaceScreen screens[16];
		const uint32 n = NkWin32ListScreens(screens, 16);
		NkPlaceWindow returned;
		const NkPlaceVerdict v = NkPlaceRestore(retained, screens, n, returned);
		NkPlaceRecordVerdict(v);
		if (v == NkPlaceVerdict::NK_PlaceVerdict_None)
			return false;
		// ⚠️ DEUX FOIS. Le premier deplacement peut changer d'ecran, donc de DPI : WM_DPICHANGED pose alors la taille
		// que
		//    Windows propose (mise a l'echelle). Le second pose la taille retenue, deja sur l'ecran d'arrivee.
		for (int32 k = 0; k < 2; ++k)
			SetWindowPos(hwnd, nullptr, returned.x, returned.y, returned.width, returned.height,
						 SWP_NOZORDER | SWP_NOACTIVATE);
		maximized = returned.maximized;
		if (NkWin32ReportPlace())
			::printf("[nkwindow] place RENDUE (%s, %s) : %d,%d %dx%d agrandie=%d ecran=%s\n", config.name.CStr(),
					 NkPlaceVerdictName(v), (int)returned.x, (int)returned.y, (int)returned.width, (int)returned.height,
					 returned.maximized ? 1 : 0, returned.screen);
		return true;
	}

	// Definie apres NkWin32BeforeFullscreen (la place d'avant un plein ecran pris en cours de route).
	static void NkWin32RetainPlace(HWND hwnd, const NkWindowConfig &config, bool external);

	NkWindow::NkWindow(const NkWindowConfig &config) {
		Create(config);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen)
			Close();
	}

	// =============================================================================
	// Create
	// =============================================================================

	bool NkWindow::Create(const NkWindowConfig &config) {
		mConfig = config;
		mData = {};
		mData.mHInstance = GetModuleHandleW(nullptr);
		mData.mAppliedHints = config.surfaceHints;

		if (config.native.win32PixelFormatShareWindowHandle != 0) {
			mData.mAppliedHints.Set(NkSurfaceHintKey::NK_SurfaceHintKey_WGL_Share_Pixel_Format_Hwnd,
									config.native.win32PixelFormatShareWindowHandle);
		}

		const bool useExternal = config.native.useExternalWindow && config.native.externalWindowHandle != 0;

		mId = NkWESystem::Instance().RegisterWindow(this);
		if (mId == NK_INVALID_WINDOW_ID) {
			mLastError = NkError(1, "RegisterWindow failed");
			return false;
		}

		auto setupDropTarget = [&]() {
			if (!config.dropEnabled || !mData.mHwnd)
				return;
			mData.mDropTarget = new NkWin32DropTarget(mData.mHwnd);
			if (!mData.mDropTarget)
				return;
			mData.mDropTarget->SetDropEnterCallback([this](const NkDropEnterEvent &ev) {
				NkDropEnterEvent copy(ev);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropLeaveCallback([this](const NkDropLeaveEvent &ev) {
				NkDropLeaveEvent copy(ev);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropFileCallback([this](const NkDropFileEvent &ev) {
				NkDropFileEvent copy(ev);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropTextCallback([this](const NkDropTextEvent &ev) {
				NkDropTextEvent copy(ev);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
		};

		if (useExternal) {
			HWND hwnd = reinterpret_cast<HWND>(config.native.externalWindowHandle);
			if (!hwnd || !IsWindow(hwnd)) {
				mLastError = NkError(1, "External HWND is invalid.");
				NkWESystem::Instance().UnregisterWindow(mId);
				mId = NK_INVALID_WINDOW_ID;
				return false;
			}

			mData.mHwnd = hwnd;
			mData.mExternal = true;
			mData.mHInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));
			mData.mDwStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
			mData.mDwExStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
			mData.mParentHwnd = GetParent(hwnd);
			mData.mPrevUserData = GetWindowLongPtrW(hwnd, GWLP_USERDATA);

			::SetLastError(0);
			mData.mPrevWndProc = reinterpret_cast<WNDPROC>(
				SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(NkWin32WndProc)));
			if (!mData.mPrevWndProc && ::GetLastError() != 0) {
				mLastError = NkError(2, NkString::Fmtf("Subclass external HWND failed (%lu)", ::GetLastError()));
				NkWESystem::Instance().UnregisterWindow(mId);
				mId = NK_INVALID_WINDOW_ID;
				mData = {};
				return false;
			}

			SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
			NkWin32RegisterWindow(hwnd, this);
			setupDropTarget();

			CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, kIIDTaskbarList3,
							 reinterpret_cast<void **>(&mData.mTaskbarList));

			// Synchroniser mConfig depuis l'état réel de la fenêtre externe
			SyncConfigFromWindow(hwnd, mConfig, mData);

			mIsOpen = true;
			return true;
		}

		NkWString wClassName = NkUtf8ToWide(config.name);
		NkWString wTitle = NkUtf8ToWide(config.title);

		if (config.fullscreen) {
			// [FIX 2026-07-25] DEVMODEW explicite (cf. NkWindowData::mDmScreen) —
			// le macro DEVMODE dépend de UNICODE et cassait le layout partagé.
			DEVMODEW dm = {};
			dm.dmSize = sizeof(DEVMODEW);
			dm.dmPelsWidth = GetSystemMetrics(SM_CXSCREEN);
			dm.dmPelsHeight = GetSystemMetrics(SM_CYSCREEN);
			dm.dmBitsPerPel = 32;
			dm.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;
			mData.mDmScreen = dm;
			ChangeDisplaySettingsW(&mData.mDmScreen, CDS_FULLSCREEN);
			mData.mDwExStyle = WS_EX_APPWINDOW;
			mData.mDwStyle = WS_POPUP | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
		} else {
			mData.mDwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
			// Le style DESCEND de la configuration (cf. NkWin32ComposeStyle) : il ne
			// vaut plus WS_OVERLAPPEDWINDOW quoi qu'on demande.
			mData.mDwStyle = NkWin32ComposeStyle(config);
			// frame=false : on SUPPRIME visuellement la zone non-cliente (titre +
			// bordure OS) via WM_NCCALCSIZE -> seule notre deco s'affiche.
			mData.mBorderless = !config.frame;
		}

		mData.mParentHwnd = reinterpret_cast<HWND>(config.native.parentWindowHandle);

		if (config.native.utilityWindow) {
			mData.mDwExStyle |= WS_EX_TOOLWINDOW;
			mData.mDwExStyle &= ~WS_EX_APPWINDOW;
		}
		if (config.transparent) {
			mData.mDwExStyle |= WS_EX_LAYERED;
		}
		// Fenêtre discrète : poser les styles DÈS la création évite le
		// clignotement d'une fenêtre normale corrigée une frame plus tard.
		// WS_EX_TRANSPARENT (click-through) n'agit que sur une fenêtre layered.
		if (config.alwaysOnTop) {
			mData.mDwExStyle |= WS_EX_TOPMOST;
		}
		if (config.clickThrough) {
			mData.mDwExStyle |= WS_EX_LAYERED | WS_EX_TRANSPARENT;
		}
		if (config.opacity < 1.0f) {
			mData.mDwExStyle |= WS_EX_LAYERED;
		}
		// (25/09) NE PAS VOLER LE FOCUS. `WS_EX_NOACTIVATE` empeche la fenetre de
		// devenir active au clic comme a l'affichage ; `SW_SHOWNOACTIVATE` plus bas
		// empeche l'activation initiale. Les deux sont necessaires : le style seul
		// laisse passer l'activation de la PREMIERE apparition.
		if (config.noActivate) {
			mData.mDwExStyle |= WS_EX_NOACTIVATE;
		}

		if (config.native.utilityWindow && !mData.mParentHwnd) {
			mData.mUtilityOwner =
				CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, mData.mHInstance, nullptr);
			mData.mParentHwnd = mData.mUtilityOwner;
		}

		RECT rc = {config.x, config.y, config.x + static_cast<LONG>(config.width),
				   config.y + static_cast<LONG>(config.height)};
		// Fenetre SANS decoration : WM_NCCALCSIZE rend TOUTE la fenetre cliente,
		// donc la taille exterieure EST la taille client — appliquer
		// AdjustWindowRectEx (calcule pour les styles caches WS_CAPTION/THICKFRAME
		// conserves) creait une fenetre 1296x839 pour un client demande 1280x800 :
		// swapchain et fenetre desaccordees, bande morte a droite/en bas (vecu
		// dans NkRef borderless, 2026-08-11).
		if (!mData.mBorderless) {
			AdjustWindowRectEx(&rc, mData.mDwStyle, FALSE, mData.mDwExStyle);
		}

		// AppUserModelID : indispensable pour que Windows associe correctement
		// l'icone de la fenetre runtime avec celle de l'exe quand l'app est
		// installee via MSI/EXE installer. Sans AUMID explicite, Windows
		// generee un AUMID base sur le ProductCode MSI ce qui casse le
		// lookup d'icone (la fenetre apparait dans la taskbar avec une icone
		// generique). Avec un AUMID stable, Windows utilise les icones
		// embarquees dans l'exe pour TOUS les contextes (taskbar, titre
		// fenetre, Alt+Tab, jump list).
		// ⚠️ (2026-10-02, Rihen : « je lance NKCode et Unkeny mais les deux
		//    icones se superposent » ; 19/11 : NKCraft se range sous l'icone
		//    epinglee de NKCode) L'IDENTIFIANT ETAIT LE MEME POUR TOUS LES
		//    PROCESSUS (`Rihen.Nkentseu.Pong`, ecrit en dur) : Windows regroupe
		//    par AUMID. Chaque executable a desormais le sien
		//    (`Rihen.Nkentseu.<exe>`, ou celui que l'application declare, ou la
		//    variable NkAppUserModelID) : NkWindowIdentity.h. Pose une fois par
		//    processus. (Repris de c17d825d le 19/11, partie identite seule.)
		{
			static bool s_aumidSaid = false;
			const bool set = NkWindowApplyIdentity();
			if (!s_aumidSaid && env::GetEnvVar("NK_DIRE_AUMID")) { // (19/11, bancs) l'identifiant que Windows tient
				s_aumidSaid = true;
				::printf("[nkwindow] AUMID=%s (pose %d)\n", NkWindowSetIdentity().CStr(), set ? 1 : 0);
				::fflush(stdout);
			}
		}

		WNDCLASSEXW wc = {};
		wc.cbSize = sizeof(WNDCLASSEXW);
		wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
		wc.lpfnWndProc = NkWin32WndProc;
		wc.hInstance = mData.mHInstance;
		// Tente de charger l'icone embarquee dans le .exe via les ressources
		// PE/COFF (jenga genere IDI_ICON1 via app_icon.rc -> app_icon.res
		// lors du link). On utilise LoadImage avec les tailles SM/Big pour
		// que la barre des taches (qui consomme ICON_BIG via WM_SETICON)
		// recoive la bonne resolution.
		HINSTANCE hExeInst = GetModuleHandleW(nullptr);
		const int smCX = GetSystemMetrics(SM_CXSMICON); // 16 generalement
		const int smCY = GetSystemMetrics(SM_CYSMICON);
		const int bgCX = GetSystemMetrics(SM_CXICON); // 32 generalement
		const int bgCY = GetSystemMetrics(SM_CYICON);
		HICON hExeIconSmall = static_cast<HICON>(
			LoadImageW(hExeInst, MAKEINTRESOURCEW(1), IMAGE_ICON, smCX, smCY, LR_DEFAULTCOLOR | LR_SHARED));
		HICON hExeIconBig = static_cast<HICON>(
			LoadImageW(hExeInst, MAKEINTRESOURCEW(1), IMAGE_ICON, bgCX, bgCY, LR_DEFAULTCOLOR | LR_SHARED));
		wc.hIcon = hExeIconBig ? hExeIconBig : LoadIconW(nullptr, IDI_APPLICATION);
		wc.hIconSm = hExeIconSmall ? hExeIconSmall : LoadIconW(nullptr, IDI_WINLOGO);
		// Memorise pour WM_SETICON apres CreateWindowEx (la barre des taches
		// utilise specifiquement WM_SETICON ICON_BIG, pas WNDCLASSEX seul).
		mData.mIconBig = wc.hIcon;
		mData.mIconSmall = wc.hIconSm;
		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		// `bgColor` : la brosse est posee plus bas, une fois su si la classe
		// existe deja (elle en possede alors une, qu'il ne faut pas doubler).
		wc.hbrBackground = nullptr;
		wc.lpszClassName = wClassName.CStr();
		// ── LE FOND : `bgColor` agit, et sa reserve se dit ────────────────────
		{
			const COLORREF wanted = NkWin32BackgroundColor(config.bgColor);
			WNDCLASSEXW existing = {};
			existing.cbSize = sizeof(WNDCLASSEXW);
			if (GetClassInfoExW(mData.mHInstance, wClassName.CStr(), &existing)) {
				// La classe existe : elle POSSEDE deja sa brosse et la detruira a
				// son desenregistrement. On reprend la sienne, on n'en cree pas une
				// seconde — et si la couleur demandee n'est pas la sienne, on le DIT.
				wc.hbrBackground = existing.hbrBackground;
				LOGBRUSH lb = {};
				if (GetObjectW(existing.hbrBackground, sizeof(lb), &lb) && lb.lbColor != wanted) {
					NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Win32",
									   "la brosse de fond appartient a la CLASSE de fenetre, nommee par config.name : "
									   "une classe deja enregistree garde la couleur de la premiere fenetre. Donnez un "
									   "`name` distinct pour une couleur distincte");
				}
			} else {
				// Classe neuve : la brosse lui appartient des l'enregistrement, et
				// `UnregisterClassW` (dans Close) la detruira. Rien a liberer ici.
				wc.hbrBackground = CreateSolidBrush(wanted);
				if (!wc.hbrBackground)
					wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
			}
		}
		RegisterClassExW(&wc);

		InitializeDpiAPIs();
		DPI_AWARENESS_CONTEXT prev = NkSetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

		mData.mHwnd =
			CreateWindowExW(mData.mDwExStyle, wClassName.CStr(), wTitle.CStr(), mData.mDwStyle, 0, 0,
							rc.right - rc.left, rc.bottom - rc.top, mData.mParentHwnd, nullptr, mData.mHInstance, this);

		NkSetThreadDpiAwarenessContext(prev);

		if (!mData.mHwnd) {
			mLastError = NkError(3, NkString::Fmtf("CreateWindowExW failed (%lu)", ::GetLastError()));
			NkWESystem::Instance().UnregisterWindow(mId);
			mId = NK_INVALID_WINDOW_ID;
			if (mData.mUtilityOwner) {
				DestroyWindow(mData.mUtilityOwner);
				mData.mUtilityOwner = nullptr;
			}
			return false;
		}

		// Force l'icone de la fenetre via WM_SETICON. WNDCLASSEX::hIcon ne
		// suffit pas pour la BARRE DES TACHES sur certains Windows : il faut
		// explicitement passer ICON_BIG (taskbar) et ICON_SMALL (titre +
		// Alt+Tab) via SendMessage. Sans ca, Windows affiche son icone
		// generique "Application" meme si l'exe embarque IDI_ICON1.
		if (mData.mIconBig) {
			SendMessageW(mData.mHwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(mData.mIconBig));
		}
		if (mData.mIconSmall) {
			SendMessageW(mData.mHwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(mData.mIconSmall));
		}

		// Fenetre sans decoration : force le recalcul du cadre DES LA CREATION
		// (sinon WM_NCCALCSIZE ne s'applique qu'au 1er redimensionnement -> la barre
		// de titre OS reste visible au lancement).
		if (mData.mBorderless) {
			SetWindowPos(mData.mHwnd, nullptr, 0, 0, 0, 0,
						 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}

		if (!config.fullscreen) {
			const int sw = GetSystemMetrics(SM_CXSCREEN);
			const int sh = GetSystemMetrics(SM_CYSCREEN);
			const int ww = rc.right - rc.left;
			const int wh = rc.bottom - rc.top;
			// (24/12/2026) SWP_NOACTIVATE : une fenetre cachee ne prend plus le premier plan en naissant
			// (voir NkWin32ShowWithoutActivating). ANCIEN (activait la fenetre, cachee ou non) :
			//   SetWindowPos(mData.mHwnd, nullptr, (sw - ww) / 2, (sh - wh) / 2, ww, wh, SWP_NOZORDER);
			//   SetWindowPos(mData.mHwnd, nullptr, config.x, config.y, ww, wh, SWP_NOZORDER);
			if (config.centered) {
				SetWindowPos(mData.mHwnd, nullptr, (sw - ww) / 2, (sh - wh) / 2, ww, wh,
							 SWP_NOZORDER | NkWin32ShowWithoutActivating());
			} else {
				SetWindowPos(mData.mHwnd, nullptr, config.x, config.y, ww, wh,
							 SWP_NOZORDER | NkWin32ShowWithoutActivating());
			}
		}

		// (21/12/2026) LA PLACE RETENUE l'emporte sur la place de la configuration (centree ou x, y) :
		// meme ecran, meme position, meme taille, agrandie si elle l'etait, ramenee sur un ecran visible au besoin.
		// Rien pour une fenetre secondaire, un banc, une sonde ou une taille imposee (NkPlaceAllowed).
		bool placeMaximized = false;
		if (!config.fullscreen && NkWin32ReturnPlace(mData.mHwnd, config, placeMaximized) && placeMaximized &&
			!config.visible)
			SetPropW(mData.mHwnd, kNkPropertyPlaceMaximized, reinterpret_cast<HANDLE>(static_cast<uintptr_t>(1)));

		if (config.transparent) {
			ApplyTransparency(mData.mHwnd);
		} else if (config.hasShadow) {
			ApplyShadow(mData.mHwnd);
		}

		// Une fenêtre WS_EX_LAYERED qui n'a JAMAIS reçu SetLayeredWindowAttributes
		// ne peint rien (piège Win32 classique) : si le style a été posé pour le
		// click-through ou l'opacité — et pas par ApplyTransparency qui le fait
		// déjà — armer l'alpha maintenant, même à 255.
		if ((config.clickThrough || config.opacity < 1.0f) && !config.transparent) {
			const float32 a = config.opacity < 0.0f ? 0.0f : (config.opacity > 1.0f ? 1.0f : config.opacity);
			SetLayeredWindowAttributes(mData.mHwnd, 0, static_cast<BYTE>(a * 255.0f + 0.5f), LWA_ALPHA);
		} else if (config.transparent && config.opacity < 1.0f) {
			SetOpacity(config.opacity); // ré-applique l'alpha par-dessus les 255 d'ApplyTransparency
		}

		ApplyWindowIcons(mData.mHwnd, mData, config.iconPath);

		// `closable` et `movable` n'ont pas de style : ils vivent dans le menu
		// systeme (et dans le filtre WM_SYSCOMMAND de NkWin32EventSystem.cpp).
		NkWin32ApplySystemMenu(mData.mHwnd, config);

		// ── `modal` : le parent cesse de repondre tant que celle-ci vit ───────
		// Win32 n'a PAS de fenetre modale native : « modal » s'obtient en
		// DESACTIVANT la fenetre parent (`EnableWindow(parent, FALSE)`), ce qui
		// lui retire clavier et souris sans la cacher.
		// ⚠️ SANS PARENT, IL N'Y A RIEN A DESACTIVER, et desactiver « toutes les
		//    fenetres de l'application » serait une invention dangereuse : on ne
		//    sait pas lesquelles appartiennent a l'appelant. Refus nomme.
		// ⚠️ LA REACTIVATION EST OBLIGATOIRE ET DOIT SURVIVRE A TOUT : un parent
		//    laisse desactive est une application morte a l'ecran, sans message
		//    d'erreur. Elle vit dans `Close()`, qui passe aussi par le chemin de
		//    destruction, et `mModalOwner` est remis a zero pour qu'une double
		//    fermeture ne reactive pas deux fois.
		if (config.modal) {
			if (mData.mParentHwnd && IsWindow(mData.mParentHwnd)) {
				mData.mModalOwner = mData.mParentHwnd;
				EnableWindow(mData.mModalOwner, FALSE);
			} else {
				NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Modal, "Win32",
								   "aucune fenetre parent : renseignez native.parentWindowHandle. "
								   "Win32 rend une fenetre modale en DESACTIVANT son parent ; sans "
								   "parent il n'y a rien a desactiver");
			}
		}

		// (L'audit de ce que Win32 ne tient pas est declenche pour TOUS les dorsaux
		//  depuis NkWESystem::RegisterWindow — un seul endroit, une seule verite.)

		CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_INPROC_SERVER, kIIDTaskbarList3,
						 reinterpret_cast<void **>(&mData.mTaskbarList));

		setupDropTarget();

		if (config.visible) {
			if (config.noActivate) {
				// ⚠️ NI `SetForegroundWindow` NI `SetFocus` : les appeler ici
				//    annulerait `WS_EX_NOACTIVATE` d'une ligne. Le style dit « ne
				//    m'active pas » ; ces deux appels disent « active-moi ». Le
				//    dernier qui parle gagne, et ce serait eux.
				ShowWindow(mData.mHwnd, SW_SHOWNOACTIVATE);
			} else {
				// (21/12/2026) agrandie si sa place l'etait. ANCIEN : ShowWindow(mData.mHwnd, SW_SHOWNORMAL);
				ShowWindow(mData.mHwnd, placeMaximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
				SetForegroundWindow(mData.mHwnd);
				SetFocus(mData.mHwnd);
			}
		}

		// Synchronisation initiale : mConfig reflète l'état réel
		SyncConfigFromWindow(mData.mHwnd, mConfig, mData);

		mIsOpen = true;
		return true;
	}

	// =============================================================================
	// Close
	// =============================================================================

	void NkWindow::Close() {
		if (!mIsOpen)
			return;

		// ── `modal` : RENDRE LA MAIN AU PARENT, avant toute autre chose ──────
		// Un parent laisse desactive est une application morte a l'ecran, sans
		// message d'erreur. On le reactive AVANT `DestroyWindow` pour que le
		// focus lui revienne, et on oublie la poignee pour qu'une seconde
		// fermeture ne la reactive pas une seconde fois.
		if (mData.mModalOwner) {
			if (IsWindow(mData.mModalOwner)) {
				EnableWindow(mData.mModalOwner, TRUE);
				SetActiveWindow(mData.mModalOwner);
			}
			mData.mModalOwner = nullptr;
		}

		const HWND hwnd = mData.mHwnd;

		// (21/12/2026) LA PLACE, retenue AVANT toute destruction : l'ecran, la position et la taille
		// normales, l'etat agrandi (Core/NkWindowPlace.h). Puis la propriete de l'agrandi en attente est retiree.
		if (hwnd) {
			NkWin32RetainPlace(hwnd, mConfig, mData.mExternal);
			RemovePropW(hwnd, kNkPropertyPlaceMaximized);
		}

		NkWin32UnregisterWindow(hwnd);
		NkWESystem::Instance().UnregisterWindow(mId);

		// Le fond propre a CETTE fenetre, s'il a ete pose par
		// SetBackgroundColor. La brosse de la CLASSE n'est pas touchee ici :
		// c'est `UnregisterClassW`, plus bas, qui la detruit.
		NkWin32ReleaseWindowBackground(hwnd);

		if (mData.mDropTarget) {
			delete mData.mDropTarget;
			mData.mDropTarget = nullptr;
		}

		if (mData.mTaskbarList) {
			mData.mTaskbarList->Release();
			mData.mTaskbarList = nullptr;
		}

		if (hwnd) {
			if (mData.mExternal) {
				if (mData.mPrevWndProc && mData.mPrevWndProc != NkWin32WndProc) {
					SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(mData.mPrevWndProc));
				}
				SetWindowLongPtrW(hwnd, GWLP_USERDATA, mData.mPrevUserData);
			} else {
				DestroyWindow(hwnd);
			}
		}

		if (!mData.mExternal && mData.mHInstance) {
			UnregisterClassW(NkUtf8ToWide(mConfig.name).CStr(), mData.mHInstance);
		}

		if (mData.mUtilityOwner) {
			DestroyWindow(mData.mUtilityOwner);
			mData.mUtilityOwner = nullptr;
		}

		DestroyWindowIcons(mData);

		mData.mHwnd = nullptr;
		mData.mPrevWndProc = nullptr;
		mData.mPrevUserData = 0;
		mData.mExternal = false;

		mId = NK_INVALID_WINDOW_ID;
		mIsOpen = false;
	}

	// =============================================================================
	// State
	// =============================================================================

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen && mData.mHwnd != nullptr;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen && mData.mHwnd) {
			NkWindowConfig updatedConfig = mConfig;
			SyncConfigFromWindow(mData.mHwnd, updatedConfig, mData);
			const_cast<NkWindow *>(this)->mConfig = updatedConfig;
		}
		return mConfig;
	}

	// =============================================================================
	// Title
	// =============================================================================

	NkString NkWindow::GetTitle() const {
		if (!mData.mHwnd)
			return {};
		int len = GetWindowTextLengthW(mData.mHwnd);
		if (len <= 0)
			return {};
		NkWString ws((size_t)len + 1, L'\0');
		GetWindowTextW(mData.mHwnd, ws.Data(), len + 1);
		ws.Resize((size_t)len);
		NkString title = NkWideToUtf8(ws);

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.title = title;

		return title;
	}

	void NkWindow::SetTitle(const NkString &t) {
		mConfig.title = t;
		if (mData.mHwnd) {
			SetWindowTextW(mData.mHwnd, NkUtf8ToWide(t).CStr());
			// La synchronisation est déjà faite via la modification de mConfig
		}
	}

	// =============================================================================
	// Size / Position
	// =============================================================================

	NkVec2u NkWindow::GetSize() const {
		RECT rc = {};
		if (mData.mHwnd)
			GetClientRect(mData.mHwnd, &rc);
		NkVec2u size = {(uint32)(rc.right - rc.left), (uint32)(rc.bottom - rc.top)};

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.width = size.x;
		const_cast<NkWindow *>(this)->mConfig.height = size.y;

		return size;
	}

	NkVec2u NkWindow::GetPosition() const {
		RECT rc = {};
		if (mData.mHwnd)
			GetWindowRect(mData.mHwnd, &rc);
		NkVec2u pos = {(uint32)rc.left, (uint32)rc.top};

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mConfig.x = pos.x;
		const_cast<NkWindow *>(this)->mConfig.y = pos.y;

		return pos;
	}

	float NkWindow::GetDpiScale() const {
		return mData.mHwnd ? (float)NkGetDpiForWindow(mData.mHwnd) / USER_DEFAULT_SCREEN_DPI : 1.f;
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		return {(uint32)GetSystemMetrics(SM_CXSCREEN), (uint32)GetSystemMetrics(SM_CYSCREEN)};
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0, 0};
	}

	// =============================================================================
	// Moniteurs / Display (hot-plug + DPI runtime)
	// =============================================================================

	// Remplit un NkDisplayInfo depuis un HMONITOR : géométrie (rcMonitor),
	// primaire, résolution physique + refresh (EnumDisplaySettings), DPI
	// effectif (GetDpiForMonitor shcore, fallback 96), nom du device.
	static NkDisplayInfo Win32FillDisplayInfo(HMONITOR hmon, uint32 index) {
		InitializeDpiAPIs();
		NkDisplayInfo info;
		info.index = index;

		MONITORINFOEXW mi{};
		mi.cbSize = sizeof(mi);
		if (GetMonitorInfoW(hmon, &mi)) {
			info.posX = (int32)mi.rcMonitor.left;
			info.posY = (int32)mi.rcMonitor.top;
			info.width = (uint32)(mi.rcMonitor.right - mi.rcMonitor.left);
			info.height = (uint32)(mi.rcMonitor.bottom - mi.rcMonitor.top);
			info.isPrimary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;

			// Résolution physique + fréquence de rafraîchissement.
			DEVMODEW dm{};
			dm.dmSize = sizeof(dm);
			if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm)) {
				info.physWidth = (uint32)dm.dmPelsWidth;
				info.physHeight = (uint32)dm.dmPelsHeight;
				info.refreshRate = (uint32)dm.dmDisplayFrequency;
			}

			// Nom lisible (device path, ex. "\\.\DISPLAY1").
			NkString dev = NkWideToUtf8(NkWString(mi.szDevice));
			usize n = dev.Size() < (sizeof(info.name) - 1) ? dev.Size() : (sizeof(info.name) - 1);
			for (usize i = 0; i < n; ++i)
				info.name[i] = dev.CStr()[i];
			info.name[n] = '\0';
		}

		// DPI effectif par moniteur (shcore). Fallback : DPI système (96).
		UINT dx = USER_DEFAULT_SCREEN_DPI, dy = USER_DEFAULT_SCREEN_DPI;
		if (pGetDpiForMonitor && pGetDpiForMonitor(hmon, 0 /* MDT_EFFECTIVE_DPI */, &dx, &dy) == S_OK) {
			// ok
		}
		info.dpiX = (float32)dx;
		info.dpiY = (float32)dy;
		info.dpiScale = (float32)dx / (float32)USER_DEFAULT_SCREEN_DPI;
		return info;
	}

	static BOOL CALLBACK Win32MonitorEnumProc(HMONITOR hmon, HDC, LPRECT, LPARAM lparam) {
		auto *vec = reinterpret_cast<NkVector<HMONITOR> *>(lparam);
		vec->PushBack(hmon);
		return TRUE;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<HMONITOR> mons;
		EnumDisplayMonitors(nullptr, nullptr, Win32MonitorEnumProc, reinterpret_cast<LPARAM>(&mons));
		NkVector<NkDisplayInfo> out;
		for (usize i = 0; i < mons.Size(); ++i)
			out.PushBack(Win32FillDisplayInfo(mons[i], (uint32)i));
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		HMONITOR hmon = mData.mHwnd ? MonitorFromWindow(mData.mHwnd, MONITOR_DEFAULTTONEAREST)
									: MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
		return Win32FillDisplayInfo(hmon, 0);
	}

	uint32 NkWindow::GetMonitorCount() const {
		int n = GetSystemMetrics(SM_CMONITORS);
		return n > 0 ? (uint32)n : 1u;
	}

	// `w`/`h` sont une taille CLIENT — comme `GetSize`, comme `config.width`.
	// C'est ce qui fait de `SetSize(GetSize())` une IDENTITE, et ce qui ne
	// l'etait pas avant le 25/09 : cette fonction appliquait
	// `AdjustWindowRectEx` sans la garde `mBorderless` que `Create` portait,
	// et chaque appel ajoutait +16/+39 sur une fenetre sans cadre.
	void NkWindow::SetSize(uint32 w, uint32 h) {
		mConfig.width = w;
		mConfig.height = h;
		if (!mData.mHwnd)
			return;
		LONG fw = 0, fh = 0;
		NkWin32WindowSizeFromClient(mData.mHwnd, mData.mBorderless, (LONG)w, (LONG)h, fw, fh);
		// (24/12/2026) dimensionner n'active jamais (voir NkWin32ShowWithoutActivating). ANCIEN (activait la fenetre) :
		//   SetWindowPos(mData.mHwnd, nullptr, 0, 0, fw, fh, SWP_NOMOVE | SWP_NOZORDER);
		SetWindowPos(mData.mHwnd, nullptr, 0, 0, fw, fh, SWP_NOMOVE | SWP_NOZORDER | NkWin32ShowWithoutActivating());
	}

	void NkWindow::SetPosition(int32 x, int32 y) {
		mConfig.x = x;
		mConfig.y = y;

		// (24/12/2026) placer n'active jamais (voir NkWin32ShowWithoutActivating). ANCIEN (activait la fenetre) :
		//   SetWindowPos(mData.mHwnd, nullptr, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
		SetWindowPos(mData.mHwnd, nullptr, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | NkWin32ShowWithoutActivating());
	}

	void NkWindow::SetVisible(bool v) {
		mConfig.visible = v;
		// (21/12/2026) une fenetre nee cachee dont la place etait agrandie apparait agrandie.
		// ANCIEN : ShowWindow(mData.mHwnd, v ? SW_SHOW : SW_HIDE);
		const bool maximize = v && mData.mHwnd && RemovePropW(mData.mHwnd, kNkPropertyPlaceMaximized) != nullptr;
		ShowWindow(mData.mHwnd, v ? (maximize ? SW_SHOWMAXIMIZED : SW_SHOW) : SW_HIDE);
	}

	void NkWindow::Minimize() {
		ShowWindow(mData.mHwnd, SW_MINIMIZE);
		// L'état de visibilité change, mais pas la taille/position
		mConfig.visible = IsWindowVisible(mData.mHwnd) != 0;
	}

	// (17/12/2026, W1) UN SEUL CONTRAT SUR LES TROIS SYSTEMES : `Maximize()` AGRANDIT, il ne restaure
	// jamais. Il BASCULAIT ici (`IsZoomed ? SW_RESTORE : SW_MAXIMIZE`) alors qu'il AJOUTE l'etat agrandi sous X11 et
	// Wayland et qu'il est idempotent sous macOS depuis le 14/12 : un appelant qui comptait sur la bascule (le
	// double-clic de la barre du kit) restaurait sous Windows et jamais sous Linux. Les appelants disent maintenant ce
	// qu'ils veulent
	// (`IsMaximized() ? Restore() : Maximize()`). Contre-epreuve : NK_WIN32_MUTATION=bascule (essai K, k1).
	// ANCIEN : ShowWindow(mData.mHwnd, IsZoomed(mData.mHwnd) ? SW_RESTORE : SW_MAXIMIZE);
	void NkWindow::Maximize() {
		if (mData.mHwnd)
			RemovePropW(mData.mHwnd, kNkPropertyPlaceMaximized); // (21/12, place) l'attente est servie
		const bool toggle = NkWin32Mutation("bascule") && IsZoomed(mData.mHwnd);
		ShowWindow(mData.mHwnd, toggle ? SW_RESTORE : SW_MAXIMIZE);
		// Mettre à jour la taille après maximisation
		RECT rc;
		GetClientRect(mData.mHwnd, &rc);
		mConfig.width = rc.right - rc.left;
		mConfig.height = rc.bottom - rc.top;
		mConfig.visible = true;
	}

	void NkWindow::Restore() {
		if (mData.mHwnd)
			RemovePropW(mData.mHwnd, kNkPropertyPlaceMaximized); // (21/12, place) restaurer annule l'agrandi en attente
		ShowWindow(mData.mHwnd, SW_RESTORE);
		// Mettre à jour après restauration
		RECT rc;
		GetClientRect(mData.mHwnd, &rc);
		mConfig.width = rc.right - rc.left;
		mConfig.height = rc.bottom - rc.top;
		mConfig.visible = true;
	}

	// Win32 : la decoration est un STYLE de fenetre. WS_OVERLAPPEDWINDOW porte
	// bordure + barre de titre ; WS_POPUP n'en a aucune. SetWindowPos avec
	// SWP_FRAMECHANGED est indispensable pour que le nouveau style soit
	// reellement applique — sans lui, le changement reste invisible jusqu'au
	// prochain redimensionnement.
	// ⚠️ 25/09 — CE SETTER DEFAISAIT LE CORRECTIF. Il remettait
	//    `WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX` SANS CONDITION : une
	//    fenetre creee `resizable = false` redevenait redimensionnable des le
	//    premier passage par une barre de titre personnalisee. Corriger la
	//    creation sans corriger ceci n'aurait tenu que jusqu'au premier appel.
	//    Il repasse donc par la MEME fonction que la creation.
	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
		if (!mData.mHwnd)
			return;
		// mBorderless commande WM_NCCALCSIZE : sans cette ligne, SetDecorated(false)
		// retirait la barre de titre du STYLE mais laissait l'OS peindre son cadre.
		mData.mBorderless = !decorated;
		LONG_PTR style = GetWindowLongPtrW(mData.mHwnd, GWL_STYLE);
		style &= ~(LONG_PTR)(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_POPUP);
		style |= (LONG_PTR)NkWin32ComposeStyle(mConfig);
		mData.mDwStyle = (DWORD)style;
		SetWindowLongPtrW(mData.mHwnd, GWL_STYLE, style);
		// Le menu systeme est reconstruit avec le style : re-griser ce qui reste interdit.
		NkWin32ApplySystemMenu(mData.mHwnd, mConfig);
		SetWindowPos(mData.mHwnd, nullptr, 0, 0, 0, 0,
					 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	bool NkWindow::IsMaximized() const {
		return mData.mHwnd && IsZoomed(mData.mHwnd) != 0;
	}

	bool NkWindow::IsMinimized() const {
		// Une fenetre REDUITE n'a plus de surface de rendu utile, mais Windows
		// lui laisse un rect de placeholder (~160x28) : tester la taille ne
		// detecte donc JAMAIS la minimisation. C'est ce rect qui partait en
		// ResizeSwapchain et tuait NKCraft a la restauration (defaut 4.3).
		return mData.mHwnd && IsIconic(mData.mHwnd) != 0;
	}

	// (12/12/2026) LE BOUTON EST-IL ENCORE TENU ? La boucle de deplacement ou de redimensionnement du
	// systeme attend le RELACHEMENT pour finir. Entree bouton deja leve (un clic bref sur un bord, dont
	// l'appui et le relachement sont arrives ensemble), elle attendait un relachement deja passe : la
	// fenetre restait collee au curseur, figee pour l'utilisateur, jusqu'au clic suivant.
	// `GetAsyncKeyState` lit l'etat physique ; les boutons inverses (gaucher) sont pris en compte.
	// Contre-epreuve : NK_ENTREE_MUTATION=perdu (on entre dans la boucle quoi qu'il arrive).
	static bool NkWin32_LeftButtonHeld() {
		static const bool mutation = []() {
			const char *v = getenv("NK_ENTREE_MUTATION");
			return v && v[0] == 'p';
		}();
		if (mutation)
			return true;
		const int key = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}

	void NkWindow::BeginDragMove() {
		// Hand-off natif : l'OS prend la main sur le deplacement (snap Aero inclus).
		// Indispensable pour une barre de titre custom (fenetre sans bordure).
		if (!mData.mHwnd)
			return;
		if (!mConfig.movable) {
			NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Movable, "Win32",
							   "BeginDragMove appele sur une fenetre creee movable=false : ignore");
			return;
		}
		if (!NkWin32_LeftButtonHeld())
			return;
		POINT mouse;
		GetCursorPos(&mouse);
		// (05/11) Rodolf : la fenetre agrandie ne se deplace pas. Comme VS Code : tirer sa barre de titre la restaure
		// sous le pointeur, au meme endroit relatif de la largeur, et le deplacement continue.
		if (IsZoomed(mData.mHwnd)) {
			RECT maximized;
			GetWindowRect(mData.mHwnd, &maximized);
			WINDOWPLACEMENT place{};
			place.length = sizeof(place);
			GetWindowPlacement(mData.mHwnd, &place);
			const int32 widthMaximized = maximized.right - maximized.left;
			const int32 normalWidth = place.rcNormalPosition.right - place.rcNormalPosition.left;
			const int32 grab =
				widthMaximized > 0 ? MulDiv(mouse.x - maximized.left, normalWidth, widthMaximized) : normalWidth / 2;
			Restore();
			SetWindowPos(mData.mHwnd, nullptr, mouse.x - grab, mouse.y - 12, 0, 0,
						 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
		ReleaseCapture();
		SendMessageW(mData.mHwnd, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM((short)mouse.x, (short)mouse.y));
	}

	// ── Presse-papiers OS (CF_UNICODETEXT, conversion UTF-8 <-> UTF-16) ──────────
	void NkWindow::SetClipboardText(const NkString &text) {
		if (!OpenClipboard(mData.mHwnd))
			return;
		EmptyClipboard();
		const int wlen = MultiByteToWideChar(CP_UTF8, 0, text.CStr(), -1, nullptr, 0);
		if (wlen > 0) {
			HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(wlen) * sizeof(wchar_t));
			if (hg) {
				wchar_t *dst = static_cast<wchar_t *>(GlobalLock(hg));
				if (dst) {
					MultiByteToWideChar(CP_UTF8, 0, text.CStr(), -1, dst, wlen);
					GlobalUnlock(hg);
					SetClipboardData(CF_UNICODETEXT, hg);
				} else
					GlobalFree(hg);
			}
		}
		CloseClipboard();
	}

	NkString NkWindow::GetClipboardText() const {
		NkString out;
		if (!OpenClipboard(mData.mHwnd))
			return out;
		HANDLE h = GetClipboardData(CF_UNICODETEXT);
		if (h) {
			const wchar_t *w = static_cast<const wchar_t *>(GlobalLock(h));
			if (w) {
				const int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
				if (len > 0) {
					NkVector<char> buf;
					buf.Resize(static_cast<usize>(len));
					WideCharToMultiByte(CP_UTF8, 0, w, -1, buf.Data(), len, nullptr, nullptr);
					out = NkString(buf.Data());
				}
				GlobalUnlock(h);
			}
		}
		CloseClipboard();
		return out;
	}

	// ── (Q9) L'IMAGE DU PRESSE-PAPIERS : CF_DIBV5 / CF_DIB -> RGBA ───────────────
	// ⚠️ UN DIB EST RANGE DU BAS VERS LE HAUT quand biHeight > 0 ; en BGR(A) ;
	//    avec des lignes alignees sur 4 octets ; et BI_BITFIELDS pose 3 masques
	//    apres l'en-tete d'un BITMAPINFOHEADER (pas d'un V5, qui les porte). Chacun
	//    de ces quatre details, oublie, donne une image a l'envers, bleue, cisaillee
	//    ou decalee de 12 octets.
	bool NkWindow::GetClipboardImage(NkVector<uint8> &rgba, int32 &w, int32 &h, NkString &reason) const {
		w = h = 0;
		rgba.Clear();
		if (!IsClipboardFormatAvailable(CF_DIB) && !IsClipboardFormatAvailable(CF_DIBV5)) {
			reason = NkString("le presse-papiers ne contient pas d'image");
			return false;
		}
		if (!OpenClipboard(mData.mHwnd)) {
			reason = NkString("presse-papiers occupe par une autre application");
			return false;
		}
		HANDLE hd = GetClipboardData(IsClipboardFormatAvailable(CF_DIBV5) ? CF_DIBV5 : CF_DIB);
		bool ok = false;
		if (hd) {
			const uint8 *p = static_cast<const uint8 *>(GlobalLock(hd));
			const SIZE_T size = GlobalSize(hd);
			if (p && size >= sizeof(BITMAPINFOHEADER)) {
				const BITMAPINFOHEADER *bi = reinterpret_cast<const BITMAPINFOHEADER *>(p);
				const int32 bw = (int32)bi->biWidth;
				const int32 bh = bi->biHeight < 0 ? -(int32)bi->biHeight : (int32)bi->biHeight;
				const bool bottomEnTop = bi->biHeight > 0;
				const int32 bpp = (int32)bi->biBitCount;
				usize offset = bi->biSize;
				if (bi->biCompression == BI_BITFIELDS && bi->biSize == sizeof(BITMAPINFOHEADER))
					offset += 12u;
				offset += (usize)bi->biClrUsed * 4u;
				const usize line = (((usize)bw * (usize)bpp + 31u) / 32u) * 4u;
				if (bw > 0 && bh > 0 && bw <= 16384 && bh <= 16384 && (bpp == 24 || bpp == 32) &&
					(bi->biCompression == BI_RGB || bi->biCompression == BI_BITFIELDS) &&
					offset + line * (usize)bh <= (usize)size) {
					rgba.Resize((usize)bw * (usize)bh * 4u);
					// un 32 bits dont l'alpha vaut 0 partout : l'alpha n'est pas porte
					bool alphaNull = bpp == 32;
					for (int32 y = 0; y < bh && alphaNull; ++y) {
						const uint8 *s = p + offset + (usize)y * line;
						for (int32 x = 0; x < bw; ++x)
							if (s[x * 4 + 3] != 0) {
								alphaNull = false;
								break;
							}
					}
					for (int32 y = 0; y < bh; ++y) {
						const int32 sy = bottomEnTop ? (bh - 1 - y) : y;
						const uint8 *s = p + offset + (usize)sy * line;
						uint8 *d = rgba.Data() + (usize)y * (usize)bw * 4u;
						for (int32 x = 0; x < bw; ++x) {
							const uint8 *px = s + x * (bpp / 8);
							d[x * 4 + 0] = px[2];
							d[x * 4 + 1] = px[1];
							d[x * 4 + 2] = px[0];
							d[x * 4 + 3] = (bpp == 32 && !alphaNull) ? px[3] : 255u;
						}
					}
					w = bw;
					h = bh;
					ok = true;
				} else
					reason = NkString(
						"format d'image du presse-papiers non pris en charge (ni 24 ni 32 bits non compresses)");
				GlobalUnlock(hd);
			}
		}
		CloseClipboard();
		if (!ok && reason.Length() == 0)
			reason = NkString("image du presse-papiers illisible");
		return ok;
	}

	// ── Fenêtre discrète : opacité / toujours-devant / click-through ─────────────
	//
	// Les trois reposent sur les styles étendus. Règle WS_EX_LAYERED : il reste
	// posé tant qu'UN consommateur en a besoin (transparent, opacité < 1 ou
	// click-through) et n'est retiré que quand plus personne ne s'en sert — le
	// retirer trop tôt casserait la transparence du fond, le garder pour rien
	// coûte une composition d'écran inutile.

	void NkWindow::SetOpacity(float32 opacity) {
		if (opacity < 0.0f)
			opacity = 0.0f;
		if (opacity > 1.0f)
			opacity = 1.0f;
		mConfig.opacity = opacity;
		if (!mData.mHwnd)
			return;
		LONG_PTR ex = GetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE);
		if (opacity >= 1.0f && !mConfig.transparent && !mConfig.clickThrough) {
			// Plus personne n'a besoin du layering : fenêtre redevenue ordinaire.
			if (ex & WS_EX_LAYERED)
				SetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
			return;
		}
		if (!(ex & WS_EX_LAYERED))
			SetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
		SetLayeredWindowAttributes(mData.mHwnd, 0, static_cast<BYTE>(opacity * 255.0f + 0.5f), LWA_ALPHA);
	}

	float32 NkWindow::GetOpacity() const {
		return mConfig.opacity;
	}

	// =========================================================================
	// LA COULEUR DE FOND APRES LA CREATION — une brosse PAR FENETRE
	//
	// POURQUOI PAS LA BROSSE DE LA CLASSE. `SetClassLongPtr(GCLP_HBRBACKGROUND)`
	// changerait le fond de TOUTES les fenetres de la meme classe — donc de
	// toutes celles qui partagent `config.name`. Un appelant qui repeint UNE
	// fenetre repeindrait les autres sans l'avoir demande.
	//
	// POURQUOI UNE PROPRIETE ATTACHEE AU HWND, ET PAS UN CHAMP DE NkWindowData.
	// `NkWindowData` est embarque PAR VALEUR dans NkWindow, donc dans
	// NkApplication : son agencement doit rester identique pour toutes les
	// unites de compilation. Le depot a deja paye ce piege (DEVMODE contre
	// DEVMODEW : 64 octets de decalage, GetDevice() lisant au mauvais offset,
	// plantage aleatoire au demarrage de Nogee). Une propriete Win32 ne touche
	// a aucun agencement.
	//
	// ⚠️ LA PROPRIETE POSSEDE SA BROSSE. Elle est detruite quand on la remplace
	//    et quand la fenetre se ferme. La brosse de la CLASSE, elle, ne doit
	//    jamais etre detruite ici : c'est UnregisterClass qui s'en charge, et un
	//    HBRUSH mort a deja fait echouer CreateWindowExW le 25/09.
	// =========================================================================
	const wchar_t *kNkWin32PropBackground = L"NkWin32FondFenetre";

	void NkWin32ReleaseWindowBackground(HWND hwnd) {
		if (!hwnd)
			return;
		HBRUSH old = reinterpret_cast<HBRUSH>(GetPropW(hwnd, kNkWin32PropBackground));
		if (old) {
			RemovePropW(hwnd, kNkWin32PropBackground);
			DeleteObject(old);
		}
	}

	void NkWindow::SetBackgroundColor(uint32 rgba) {
		mConfig.bgColor = rgba;
		if (!mData.mHwnd)
			return; // avant Create : la config suffit, elle sera lue a la creation

		HBRUSH newBrush = CreateSolidBrush(NkWin32BackgroundColor(rgba));
		if (!newBrush) {
			NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Win32",
							   "CreateSolidBrush a echoue : le fond garde sa couleur precedente "
							   "plutot que de tomber sur une couleur de repli qui mentirait");
			return;
		}

		// On libere l'ancienne APRES avoir obtenu la nouvelle : si la creation
		// avait echoue, la fenetre serait restee sans fond du tout.
		NkWin32ReleaseWindowBackground(mData.mHwnd);
		SetPropW(mData.mHwnd, kNkWin32PropBackground, newBrush);

		// Sans invalidation, la couleur n'apparaitrait qu'au prochain
		// redimensionnement — c'est-a-dire JAMAIS pour une fenetre non
		// redimensionnable, le cas exact ou le defaut du 26/09 se voyait.
		InvalidateRect(mData.mHwnd, nullptr, TRUE);
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}

	void NkWindow::SetAlwaysOnTop(bool onTop) {
		mConfig.alwaysOnTop = onTop;
		if (!mData.mHwnd)
			return;
		SetWindowPos(mData.mHwnd, onTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
					 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	}

	bool NkWindow::IsAlwaysOnTop() const {
		// L'OS fait autorité : un autre process peut retirer le topmost.
		if (mData.mHwnd)
			return (GetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
		// Pas de fenetre native : rien n'a ete applique, donc rien n'est vrai.
		// Meme regle que l'arbitrage du 25/09 — un accesseur decrit le monde.
		return false;
	}

	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
		if (!mData.mHwnd)
			return;
		LONG_PTR ex = GetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE);
		const bool hadLayered = (ex & WS_EX_LAYERED) != 0;
		if (clickThrough) {
			ex |= WS_EX_LAYERED | WS_EX_TRANSPARENT; // TRANSPARENT n'agit que layered
		} else {
			ex &= ~WS_EX_TRANSPARENT;
			if (!mConfig.transparent && mConfig.opacity >= 1.0f)
				ex &= ~WS_EX_LAYERED; // cf. règle en tête de section
		}
		SetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE, ex);
		// Layered fraîchement posé sans alpha armé = fenêtre qui ne peint plus.
		if (clickThrough && !hadLayered)
			SetLayeredWindowAttributes(mData.mHwnd, 0, static_cast<BYTE>(mConfig.opacity * 255.0f + 0.5f), LWA_ALPHA);
	}

	bool NkWindow::IsClickThrough() const {
		if (mData.mHwnd)
			return (GetWindowLongPtrW(mData.mHwnd, GWL_EXSTYLE) & WS_EX_TRANSPARENT) != 0;
		// Pas de fenetre native : rien n'a ete applique, donc rien n'est vrai.
		// Meme regle que l'arbitrage du 25/09 — un accesseur decrit le monde.
		return false;
	}

	// ── Presse-papiers OS image (CF_DIBV5 / CF_DIB ↔ RGBA8) ─────────────────────
	//
	// Écriture : on pose CF_DIBV5 (masques BGRA explicites, alpha réel) ET
	// CF_DIB 32 bpp (les consommateurs anciens ne lisent que lui). Lecture :
	// CF_DIBV5 d'abord (alpha fiable), sinon CF_DIB — que Windows synthétise
	// au besoin depuis CF_BITMAP, donc une capture d'écran est toujours lisible.
	// Pas de PNG : le décoder exigerait NKImage, que NKWindow ne tire pas.

	namespace {
		// Lignes DIB : alignées 32 bits, ordre BAS → HAUT quand height > 0.
		inline uint32 NkDibStride(uint32 width, uint32 bitCount) {
			return ((width * bitCount + 31u) / 32u) * 4u;
		}

		// Position du bit le plus bas d'un masque (0 si masque nul) — pour
		// décoder les BI_BITFIELDS quel que soit l'agencement des canaux.
		inline uint32 NkMaskShift(uint32 mask) {
			if (!mask)
				return 0;
			uint32 shift = 0;
			while (!(mask & 1u)) {
				mask >>= 1;
				++shift;
			}
			return shift;
		}

		// Ramène un canal masqué sur 8 bits (les masques usuels sont déjà 8 bits).
		inline uint8 NkMaskedChannel(uint32 px, uint32 mask, uint32 shift) {
			if (!mask)
				return 0;
			uint32 v = (px & mask) >> shift;
			uint32 span = mask >> shift; // ex. 0xFF
			if (span == 0)
				return 0;
			if (span != 0xFFu)
				v = (v * 255u) / span;
			return static_cast<uint8>(v);
		}
	} // namespace

	bool NkWindow::SetClipboardImage(const NkClipboardImage &image) {
		if (!image.IsValid())
			return false;
		if (!OpenClipboard(mData.mHwnd))
			return false;
		EmptyClipboard();

		const uint32 w = image.width, h = image.height;
		const SIZE_T pixelBytes = static_cast<SIZE_T>(w) * h * 4u;
		bool ok = false;

		// CF_DIBV5 — alpha réel via masques explicites.
		if (HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPV5HEADER) + pixelBytes)) {
			if (uint8 *dst = static_cast<uint8 *>(GlobalLock(hg))) {
				BITMAPV5HEADER hdr = {};
				hdr.bV5Size = sizeof(BITMAPV5HEADER);
				hdr.bV5Width = static_cast<LONG>(w);
				hdr.bV5Height = static_cast<LONG>(h); // positif = bottom-up
				hdr.bV5Planes = 1;
				hdr.bV5BitCount = 32;
				hdr.bV5Compression = BI_BITFIELDS;
				hdr.bV5RedMask = 0x00FF0000u;
				hdr.bV5GreenMask = 0x0000FF00u;
				hdr.bV5BlueMask = 0x000000FFu;
				hdr.bV5AlphaMask = 0xFF000000u;
				hdr.bV5CSType = 0x73524742; // 'sRGB'
				hdr.bV5Intent = LCS_GM_IMAGES;
				const uint8 *hdrBytes = reinterpret_cast<const uint8 *>(&hdr);
				for (usize i = 0; i < sizeof(hdr); ++i)
					dst[i] = hdrBytes[i];
				uint8 *px = dst + sizeof(hdr);
				for (uint32 y = 0; y < h; ++y) {
					const uint8 *src =
						image.pixels.Data() + static_cast<usize>(h - 1 - y) * w * 4u; // inversion bottom-up
					uint8 *row = px + static_cast<usize>(y) * w * 4u;
					for (uint32 x = 0; x < w; ++x) { // RGBA → BGRA
						row[x * 4 + 0] = src[x * 4 + 2];
						row[x * 4 + 1] = src[x * 4 + 1];
						row[x * 4 + 2] = src[x * 4 + 0];
						row[x * 4 + 3] = src[x * 4 + 3];
					}
				}
				GlobalUnlock(hg);
				if (SetClipboardData(CF_DIBV5, hg))
					ok = true;
				else
					GlobalFree(hg);
			} else {
				GlobalFree(hg);
			}
		}

		// CF_DIB 32 bpp BI_RGB — pour les consommateurs qui ignorent V5.
		if (HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + pixelBytes)) {
			if (uint8 *dst = static_cast<uint8 *>(GlobalLock(hg))) {
				BITMAPINFOHEADER hdr = {};
				hdr.biSize = sizeof(BITMAPINFOHEADER);
				hdr.biWidth = static_cast<LONG>(w);
				hdr.biHeight = static_cast<LONG>(h);
				hdr.biPlanes = 1;
				hdr.biBitCount = 32;
				hdr.biCompression = BI_RGB;
				const uint8 *hdrBytes = reinterpret_cast<const uint8 *>(&hdr);
				for (usize i = 0; i < sizeof(hdr); ++i)
					dst[i] = hdrBytes[i];
				uint8 *px = dst + sizeof(hdr);
				for (uint32 y = 0; y < h; ++y) {
					const uint8 *src = image.pixels.Data() + static_cast<usize>(h - 1 - y) * w * 4u;
					uint8 *row = px + static_cast<usize>(y) * w * 4u;
					for (uint32 x = 0; x < w; ++x) {
						row[x * 4 + 0] = src[x * 4 + 2];
						row[x * 4 + 1] = src[x * 4 + 1];
						row[x * 4 + 2] = src[x * 4 + 0];
						row[x * 4 + 3] = src[x * 4 + 3];
					}
				}
				GlobalUnlock(hg);
				if (SetClipboardData(CF_DIB, hg))
					ok = true;
				else
					GlobalFree(hg);
			} else {
				GlobalFree(hg);
			}
		}

		CloseClipboard();
		return ok;
	}

	namespace {
		// Décode un bloc DIB (BITMAPINFOHEADER/V4/V5, 24 ou 32 bpp, BI_RGB ou
		// BI_BITFIELDS) vers RGBA8 top-down. Partagé par CF_DIBV5 et CF_DIB.
		bool NkDecodeDibToRgba(const uint8 *dib, SIZE_T dibSize, NkClipboardImage &out) {
			if (!dib || dibSize < sizeof(BITMAPINFOHEADER))
				return false;
			const BITMAPINFOHEADER *bih = reinterpret_cast<const BITMAPINFOHEADER *>(dib);
			const uint32 hdrSize = bih->biSize;
			if (hdrSize < sizeof(BITMAPINFOHEADER) || hdrSize > dibSize)
				return false;
			const uint32 bpp = bih->biBitCount;
			const uint32 comp = bih->biCompression;
			if ((bpp != 24 && bpp != 32) || (comp != BI_RGB && comp != BI_BITFIELDS))
				return false; // paletisés/compressés : hors périmètre (sources image réelles = 24/32 bpp)
			const LONG rawH = bih->biHeight;
			const bool bottomUp = rawH > 0; // convention DIB : hauteur positive = lignes bas → haut
			const uint32 w = static_cast<uint32>(bih->biWidth);
			const uint32 h = static_cast<uint32>(bottomUp ? rawH : -rawH);
			if (w == 0 || h == 0 || w > 32768u || h > 32768u)
				return false;

			// Masques : dans l'en-tête à partir de V4/V5, sinon 3 DWORD APRÈS
			// un BITMAPINFOHEADER en BI_BITFIELDS (convention CF_DIB).
			uint32 maskR = 0x00FF0000u, maskG = 0x0000FF00u, maskB = 0x000000FFu, maskA = 0;
			SIZE_T pixelOffset = hdrSize;
			if (comp == BI_BITFIELDS) {
				if (hdrSize >= 108) { // BITMAPV4HEADER et au-delà
					const BITMAPV5HEADER *v5 = reinterpret_cast<const BITMAPV5HEADER *>(dib);
					maskR = v5->bV5RedMask;
					maskG = v5->bV5GreenMask;
					maskB = v5->bV5BlueMask;
					maskA = v5->bV5AlphaMask;
				} else {
					if (dibSize < hdrSize + 12)
						return false;
					const uint32 *m = reinterpret_cast<const uint32 *>(dib + hdrSize);
					maskR = m[0];
					maskG = m[1];
					maskB = m[2];
					pixelOffset += 12;
				}
			} else if (bpp == 32 && hdrSize >= 108) {
				// V4/V5 en BI_RGB : l'alpha peut quand même être déclaré.
				maskA = reinterpret_cast<const BITMAPV5HEADER *>(dib)->bV5AlphaMask;
			}
			if (bpp == 32 && comp == BI_RGB)
				maskA = maskA ? maskA : 0xFF000000u; // BGRX : on lira l'octet, heuristique alpha plus bas

			const uint32 stride = NkDibStride(w, bpp);
			if (pixelOffset + static_cast<SIZE_T>(stride) * h > dibSize)
				return false;
			const uint8 *px = dib + pixelOffset;

			out.width = w;
			out.height = h;
			out.pixels.Resize(static_cast<usize>(w) * h * 4u);
			const uint32 shR = NkMaskShift(maskR), shG = NkMaskShift(maskG), shB = NkMaskShift(maskB),
						 shA = NkMaskShift(maskA);
			bool anyAlpha = false;
			for (uint32 y = 0; y < h; ++y) {
				const uint8 *row = px + static_cast<usize>(bottomUp ? (h - 1 - y) : y) * stride;
				uint8 *dst = out.pixels.Data() + static_cast<usize>(y) * w * 4u;
				if (bpp == 24) { // BGR → RGBA opaque
					for (uint32 x = 0; x < w; ++x) {
						dst[x * 4 + 0] = row[x * 3 + 2];
						dst[x * 4 + 1] = row[x * 3 + 1];
						dst[x * 4 + 2] = row[x * 3 + 0];
						dst[x * 4 + 3] = 255;
					}
				} else {
					for (uint32 x = 0; x < w; ++x) {
						uint32 v;
						const uint8 *s = row + x * 4;
						v = static_cast<uint32>(s[0]) | (static_cast<uint32>(s[1]) << 8) |
							(static_cast<uint32>(s[2]) << 16) | (static_cast<uint32>(s[3]) << 24);
						const uint8 a = maskA ? NkMaskedChannel(v, maskA, shA) : 255;
						dst[x * 4 + 0] = NkMaskedChannel(v, maskR, shR);
						dst[x * 4 + 1] = NkMaskedChannel(v, maskG, shG);
						dst[x * 4 + 2] = NkMaskedChannel(v, maskB, shB);
						dst[x * 4 + 3] = a;
						if (a != 0)
							anyAlpha = true;
					}
				}
			}
			// Heuristique alpha : beaucoup de producteurs posent du 32 bpp avec
			// TOUS les alphas à 0 en voulant dire « opaque » (BGRX). Une image
			// intégralement invisible n'a aucun sens pour un coller.
			if (bpp == 32 && !anyAlpha) {
				for (usize i = 3; i < out.pixels.Size(); i += 4)
					out.pixels[i] = 255;
			}
			return true;
		}
	} // namespace

	bool NkWindow::GetClipboardImage(NkClipboardImage &out) const {
		out = NkClipboardImage{};
		if (!OpenClipboard(mData.mHwnd))
			return false;
		bool ok = false;
		// V5 d'abord (alpha fiable), sinon DIB — synthétisé depuis CF_BITMAP au besoin.
		const UINT formats[2] = {CF_DIBV5, CF_DIB};
		for (int i = 0; i < 2 && !ok; ++i) {
			HANDLE h = GetClipboardData(formats[i]);
			if (!h)
				continue;
			const SIZE_T size = GlobalSize(h);
			if (const uint8 *dib = static_cast<const uint8 *>(GlobalLock(h))) {
				ok = NkDecodeDibToRgba(dib, size, out);
				GlobalUnlock(h);
			}
		}
		CloseClipboard();
		if (!ok)
			out = NkClipboardImage{};
		return ok;
	}

	bool NkWindow::HasClipboardImage() const {
		// Sans OpenClipboard : test léger. CF_DIB couvre aussi CF_BITMAP (synthèse OS).
		return IsClipboardFormatAvailable(CF_DIBV5) || IsClipboardFormatAvailable(CF_DIB) ||
			   IsClipboardFormatAvailable(CF_BITMAP);
	}

	void NkWindow::BeginResize(NkResizeEdge edge) {
		if (!mData.mHwnd)
			return;
		// Une fenetre declaree non redimensionnable ne se redimensionne pas non plus
		// par la porte de service : `BeginResize` est le hand-off natif qu'une
		// decoration personnalisee appelle depuis ses bords. Le refus est NOMME —
		// une decoration qui croit encore gerer le redimensionnement doit l'apprendre.
		if (!mConfig.resizable) {
			NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Resizable, "Win32",
							   "BeginResize appele sur une fenetre creee resizable=false : ignore");
			return;
		}
		if (!NkWin32_LeftButtonHeld())
			return;
		WPARAM ht = HTCAPTION;
		switch (edge) {
			case NkResizeEdge::NK_ResizeEdge_Left:
				ht = HTLEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Right:
				ht = HTRIGHT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top:
				ht = HTTOP;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom:
				ht = HTBOTTOM;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top_Left:
				ht = HTTOPLEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Top_Right:
				ht = HTTOPRIGHT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Left:
				ht = HTBOTTOMLEFT;
				break;
			case NkResizeEdge::NK_ResizeEdge_Bottom_Right:
				ht = HTBOTTOMRIGHT;
				break;
		}
		ReleaseCapture();
		SendMessageW(mData.mHwnd, WM_NCLBUTTONDOWN, ht, 0);
	}

	// ⚠️ `canFullscreen` N'EST PAS CONSULTE ICI, ET C'EST VOULU — meme regle que
	//    `Minimize()`/`Maximize()` : `canFullscreen = false` decrit ce que
	//    l'UTILISATEUR peut faire de la fenetre, pas ce que le programme
	//    s'interdit. Un appel explicite est un ordre, il est obei.
	//    Le raccourci systeme, lui, est refuse dans NkWin32EventSystem.cpp.
	// ── (17/12/2026, W1) LE PLEIN ECRAN SUR L'ECRAN DE LA FENETRE, ET LE RETOUR A LA PLACE D'AVANT ──
	// Trois defauts d'avant, mesures par l'essai K de NkWindowSonde (k3) :
	//   1. l'ecran PRINCIPAL (`SM_CXSCREEN` en 0,0) quel que soit l'ecran de la fenetre ;
	//   2. le retour a `mConfig.x/y/width/height` -- que l'entree venait d'ECRASER avec la taille de l'ecran : la
	//   fenetre
	//      restait grande comme l'ecran, et une fenetre agrandie revenait « normale » ;
	//   3. `WS_VISIBLE` pose a l'entree et PERDU a la sortie (`mDwStyle` ne le porte pas) : le plein ecran montrait une
	//      fenetre cachee, et la sortie cachait une fenetre montree.
	// Ce qu'il faut rendre est garde sur la fenetre (propriete Win32), pas dans NkWindowData : son en-tete est lu par
	// tout le depot (NkWin32Maximized.h). Contre-epreuve : NK_WIN32_MUTATION=plein-ecran-ancien (la geometrie d'avant,
	// la visibilite gardee -- une sonde ne doit jamais montrer de fenetre).
	struct NkWin32BeforeFullscreen {
			WINDOWPLACEMENT place; // dont le rectangle « normal » d'une fenetre agrandie
			RECT rect;			   // le rectangle de fenetre d'avant
			LONG_PTR style;		   // le style d'avant (WS_MAXIMIZE compris)
	};

	// (17/12/2026, W4) kNkPropertyBeforeFullscreen est maintenant definie plus haut (SyncConfigFromWindow la lit). Ici
	// avant :
	//     static const wchar_t *const kNkPropertyBeforeFullscreen = L"NkAvantPleinEcran";

	void NkWin32ForgetBeforeFullscreen(HWND hwnd) {
		if (!hwnd)
			return;
		HANDLE before = RemovePropW(hwnd, kNkPropertyBeforeFullscreen);
		if (before)
			LocalFree(before);
	}

	// (21/12/2026) RETENIR LA PLACE, a la fermeture (voir NkWin32ReturnPlace et Core/NkWindowPlace.h).
	// ⚠️ LE RECTANGLE NORMAL D'UNE FENETRE AGRANDIE OU REDUITE vient de GetWindowPlacement, en coordonnees de l'ESPACE
	//    DE TRAVAIL (decalees de la barre des taches quand elle est en haut ou a gauche) : on le ramene en coordonnees
	//    d'ecran par le decalage de la zone de travail de son ecran. Une fenetre normale donne son rectangle d'ecran
	//    exact par GetWindowRect : rien a convertir.
	// ⚠️ UN PLEIN ECRAN PRIS EN COURS DE ROUTE retient la place d'AVANT (NkWin32BeforeFullscreen) ; une fenetre CREEE
	//    plein ecran (un jeu) n'a pas de place.
	static void NkWin32RetainPlace(HWND hwnd, const NkWindowConfig &configWindow, bool external) {
		if (!hwnd || external)
			return;
		const auto *before = static_cast<const NkWin32BeforeFullscreen *>(GetPropW(hwnd, kNkPropertyBeforeFullscreen));
		if (configWindow.fullscreen && before == nullptr)
			return;
		NkWindowConfig config = configWindow;
		config.fullscreen = false;
		const char *reason = nullptr;
		if (!NkPlaceAllowed(config, &reason)) {
			if (NkWin32ReportPlace())
				::printf("[nkwindow] place NON RETENUE (%s) : %s\n", config.name.CStr(), reason ? reason : "?");
			return;
		}
		WINDOWPLACEMENT wp{};
		wp.length = sizeof(wp);
		if (before != nullptr)
			wp = before->place;
		else if (!GetWindowPlacement(hwnd, &wp))
			return;
		const bool zoomed = before != nullptr ? (before->style & WS_MAXIMIZE) != 0 : IsZoomed(hwnd) != 0;
		const bool reduced = before == nullptr && IsIconic(hwnd) != 0;
		const bool enWait = GetPropW(hwnd, kNkPropertyPlaceMaximized) != nullptr; // nee cachee, jamais montree
		const bool maximized = zoomed || enWait || (reduced && (wp.flags & WPF_RESTORETOMAXIMIZED) != 0);
		const HMONITOR screenWindow = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
		RECT r{};
		if (before == nullptr && !zoomed && !reduced) {
			GetWindowRect(hwnd, &r);
		} else if (before != nullptr && !zoomed) {
			r = before->rect; // le rectangle d'ecran d'avant le plein ecran, exact
		} else {
			r = wp.rcNormalPosition;
			MONITORINFO mi{};
			mi.cbSize = sizeof(mi);
			if ((GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) == 0 && GetMonitorInfoW(screenWindow, &mi))
				OffsetRect(&r, mi.rcWork.left - mi.rcMonitor.left, mi.rcWork.top - mi.rcMonitor.top);
		}
		// L'ECRAN : celui ou la fenetre est agrandie, sinon celui de son rectangle normal. Une fenetre agrandie sur un
		// autre ecran que son rectangle normal (Win+Maj+fleche) y emporte ce rectangle : elle s'y rouvrira agrandie.
		HMONITOR screen = MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST);
		if (zoomed && screen != screenWindow) {
			MONITORINFO a{}, b{};
			a.cbSize = b.cbSize = sizeof(MONITORINFO);
			if (GetMonitorInfoW(screen, &a) && GetMonitorInfoW(screenWindow, &b))
				OffsetRect(&r, b.rcMonitor.left - a.rcMonitor.left, b.rcMonitor.top - a.rcMonitor.top);
			screen = screenWindow;
		}
		NkPlaceScreen e;
		NkWin32FillScreen(screen, e);
		NkPlaceWindow p;
		p.valid = true;
		for (usize i = 0; i < sizeof(p.screen); ++i)
			p.screen[i] = e.name[i];
		p.ex = e.x;
		p.ey = e.y;
		p.ewidth = e.width;
		p.eheight = e.height;
		p.x = (int32)r.left;
		p.y = (int32)r.top;
		p.width = (int32)(r.right - r.left);
		p.height = (int32)(r.bottom - r.top);
		p.maximized = maximized;
		const bool written = NkPlaceSave(config, p);
		if (NkWin32ReportPlace())
			::printf("[nkwindow] place %s (%s) : %d,%d %dx%d agrandie=%d ecran=%s -> %s\n",
					 written ? "RETENUE" : "NON ECRITE", config.name.CStr(), (int)p.x, (int)p.y, (int)p.width,
					 (int)p.height, maximized ? 1 : 0, p.screen, NkPlacePath(config).CStr());
	}

	void NkWindow::SetFullscreen(bool fs) {
		mConfig.fullscreen = fs;
		HWND h = mData.mHwnd;
		if (!h)
			return;
		const bool old = NkWin32Mutation("plein-ecran-ancien");
		const LONG_PTR visible = GetWindowLongPtrW(h, GWL_STYLE) & WS_VISIBLE; // le plein ecran ne montre ni ne cache
		if (fs)
			RemovePropW(h,
						kNkPropertyPlaceMaximized); // (21/12, place) un plein ecran ne s'agrandit pas a son apparition
		if (fs) {
			if (!GetPropW(
					h,
					kNkPropertyBeforeFullscreen)) { // deja plein ecran : on garde la place d'avant la PREMIERE entree
				auto *before =
					static_cast<NkWin32BeforeFullscreen *>(LocalAlloc(LPTR, sizeof(NkWin32BeforeFullscreen)));
				if (before) {
					before->place.length = sizeof(WINDOWPLACEMENT);
					GetWindowPlacement(h, &before->place);
					GetWindowRect(h, &before->rect);
					before->style = GetWindowLongPtrW(h, GWL_STYLE);
					if (!SetPropW(h, kNkPropertyBeforeFullscreen, before))
						LocalFree(before);
				}
			}
			RECT screen = {0, 0, GetSystemMetrics(SM_CXSCREEN),
						   GetSystemMetrics(SM_CYSCREEN)}; // l'ancien : le principal
			if (!old) {
				const HMONITOR m = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
				MONITORINFO info{};
				info.cbSize = sizeof(info);
				if (m && GetMonitorInfoW(m, &info))
					screen = info.rcMonitor;
			}
			SetWindowLongPtrW(h, GWL_STYLE, WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | visible);
			SetWindowPos(h, HWND_TOP, screen.left, screen.top, screen.right - screen.left, screen.bottom - screen.top,
						 SWP_FRAMECHANGED);
			mConfig.width = static_cast<uint32>(screen.right - screen.left);
			mConfig.height = static_cast<uint32>(screen.bottom - screen.top);
		} else {
			auto *before = static_cast<NkWin32BeforeFullscreen *>(GetPropW(h, kNkPropertyBeforeFullscreen));
			if (before && !old) {
				SetWindowLongPtrW(h, GWL_STYLE, (before->style & ~static_cast<LONG_PTR>(WS_VISIBLE)) | visible);
				WINDOWPLACEMENT place = before->place;
				if (!visible)
					place.showCmd = SW_HIDE; // une fenetre cachee le reste
				SetWindowPlacement(h, &place);
				SetWindowPos(h, nullptr, before->rect.left, before->rect.top, before->rect.right - before->rect.left,
							 before->rect.bottom - before->rect.top, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_NOACTIVATE);
				RECT rc;
				GetClientRect(h, &rc);
				mConfig.width = static_cast<uint32>(rc.right - rc.left);
				mConfig.height = static_cast<uint32>(rc.bottom - rc.top);
			} else {
				// Le retour d'avant le 17/12 (contre-epreuve, ou rien de garde) : le style de la creation, la place de
				// la configuration. ANCIEN : SetWindowLongW(mData.mHwnd, GWL_STYLE, (LONG)mData.mDwStyle); (perdait
				// WS_VISIBLE)
				SetWindowLongPtrW(h, GWL_STYLE, static_cast<LONG_PTR>(mData.mDwStyle) | visible);
				SetWindowPos(h, nullptr, mConfig.x, mConfig.y, (int)mConfig.width, (int)mConfig.height,
							 SWP_FRAMECHANGED | SWP_NOZORDER);
			}
			NkWin32ForgetBeforeFullscreen(h);
		}
		// ANCIEN (jusqu'au 17/12), garde pour memoire :
		//   if (fs) { SetWindowLongW(h, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN);
		//             SetWindowPos(h, HWND_TOP, 0, 0, SM_CXSCREEN, SM_CYSCREEN, SWP_FRAMECHANGED);
		//             mConfig.width = SM_CXSCREEN; mConfig.height = SM_CYSCREEN; }
		//   else    { SetWindowLongW(h, GWL_STYLE, (LONG)mData.mDwStyle);
		//             SetWindowPos(h, nullptr, mConfig.x, mConfig.y, mConfig.width, mConfig.height, SWP_FRAMECHANGED |
		//             SWP_NOZORDER); }
	}

	// =============================================================================
	// Mouse
	// =============================================================================

	// ── COORDONNEES CLIENT -> ECRAN, PAR L'API QUI SAIT ─────────────────────
	// `ClientToScreen` fait la conversion ; on ne la REFAIT PAS a la main a
	// partir de `GetWindowRect`, qui rend le coin du CADRE et non celui de la
	// zone client -- juste sur une fenetre sans cadre, faux des qu'on en met un.
	//
	// ⚠ ON BORNE. Une conversion fausse enverrait le curseur de l'utilisateur
	// n'importe ou sur son ecran, et rien ne le lui dirait. On refuse donc une
	// destination qui tombe HORS de la zone client : le pire cas devient « rien
	// ne bouge et le journal le dit », au lieu de « le curseur a saute ».
	//
	// ⚠ CE QUI N'EST PAS TRAITE ICI, ET C'EST NOMME PLUTOT QUE TU : quand le
	// curseur sort par un bord qui est AUSSI le bord de la fenetre et qu'aucun
	// bouton n'est tenu (une modale lancee au clavier), Windows cesse d'envoyer
	// des `WM_MOUSEMOVE` -- la position hors bornes n'est alors JAMAIS vue, et
	// le rebouclage ne se declenche pas. La parade identifiee est d'appeler
	// `ClipMouseToClient(true)` pendant la modale (elle existe deja, juste en
	// dessous) et de la relacher a la sortie. Elle n'est PAS posee ici parce
	// qu'elle change le curseur physique de l'utilisateur d'une facon qui se
	// juge a l'oeil et non au chiffre : c'est une decision, pas une correction.
	// CONDITION DE RETRAIT DE CE COMMENTAIRE : le jour ou la modale prend et
	// relache le clip, ce paragraphe disparait avec lui.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		if (!mData.mHwnd) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient refuse : aucune fenetre native.");
			return false;
		}
		RECT cr;
		if (!::GetClientRect(mData.mHwnd, &cr)) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient refuse : GetClientRect a echoue.");
			return false;
		}
		if (x < cr.left || y < cr.top || x >= cr.right || y >= cr.bottom) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient refuse : (%d, %d) est hors de la "
									"zone client (%d x %d). Rien n'a bouge.",
									(int)x, (int)y, (int)(cr.right - cr.left), (int)(cr.bottom - cr.top));
			return false;
		}
		POINT pt = {(LONG)x, (LONG)y};
		if (!::ClientToScreen(mData.mHwnd, &pt)) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient refuse : ClientToScreen a echoue.");
			return false;
		}
		if (!::SetCursorPos(pt.x, pt.y)) {
			NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : SetCursorPos a echoue (%d, %d).", (int)pt.x,
									(int)pt.y);
			return false;
		}
		return true;
	}

	void NkWindow::SetMousePosition(uint32 x, uint32 y) {
		SetCursorPos((int)x, (int)y);
	}

	void NkWindow::ShowMouse(bool show) {
		ShowCursor(show ? TRUE : FALSE);
	}

	void NkWindow::CaptureMouse(bool cap) {
		if (cap)
			SetCapture(mData.mHwnd);
		else
			ReleaseCapture();
	}

	void NkWindow::ClipMouseToClient(bool clip) {
		if (!mData.mHwnd)
			return;
		if (clip) {
			RECT cr;
			if (!::GetClientRect(mData.mHwnd, &cr))
				return;
			POINT lt = {cr.left, cr.top};
			POINT rb = {cr.right, cr.bottom};
			::ClientToScreen(mData.mHwnd, &lt);
			::ClientToScreen(mData.mHwnd, &rb);
			RECT clipR = {lt.x, lt.y, rb.x, rb.y};
			::ClipCursor(&clipR);
		} else {
			::ClipCursor(nullptr);
		}
	}

	// =============================================================================
	// OS extras
	// =============================================================================

	void NkWindow::SetProgress(float progress) {
		if (mData.mTaskbarList) {
			const uint32 kMax = 10000;
			mData.mTaskbarList->SetProgressValue(mData.mHwnd, (ULONGLONG)(progress * kMax), kMax);
		}
	}

	// Desktop Windows : clavier physique, pas de clavier logiciel. No-op.
	void NkWindow::ShowSoftKeyboard(const NkSoftKeyboardConfig &) {
	}

	void NkWindow::HideSoftKeyboard() {
	}

	bool NkWindow::IsSoftKeyboardVisible() const {
		return false;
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
		sd.hwnd = mData.mHwnd;
		sd.hinstance = mData.mHInstance;
		sd.appliedHints = mData.mAppliedHints;
		return sd;
	}

	// =============================================================================
	// Safe Area (desktop = zero insets)
	// =============================================================================

	NkSafeAreaInsets NkWindow::GetSafeAreaInsets() const {
		return {};
	}

	// =============================================================================
	// Orientation (N/A on Win32)
	// =============================================================================

	bool NkWindow::SupportsOrientationControl() const {
		return false;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation) {
		// Un bureau Windows ne tourne pas sur commande d'une application. Le corps
		// etait VIDE : l'appelant croyait avoir agi.
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Screen_Orientation, "Win32",
						   "un bureau Windows n'a pas d'orientation pilotable par l'application");
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return NkScreenOrientation::NK_ScreenOrientation_Landscape;
	}

	void NkWindow::SetAutoRotateEnabled(bool) {
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Lock_Orientation, "Win32",
						   "la rotation automatique n'existe pas sur un bureau Windows");
	}

	bool NkWindow::IsAutoRotateEnabled() const {
		return false;
	}

	// =============================================================================
	// Web input (N/A on Win32)
	// =============================================================================

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &) {
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return {};
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !NKENTSEU_PLATFORM_UWP && !NKENTSEU_PLATFORM_XBOX