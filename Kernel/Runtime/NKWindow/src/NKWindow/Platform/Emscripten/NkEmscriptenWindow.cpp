// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkEmscriptenWindow.cpp - NkWindow implementation for WASM/Emscripten
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)

#include "NKWindow/Platform/Emscripten/NkEmscriptenWindow.h"
#include "NKWindow/Platform/Emscripten/NkEmscriptenCanvas.h"
#include "NKWindow/Platform/Emscripten/NkEmscriptenDropTarget.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKLogger/NkLog.h"				 // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWindowAudit.h" // refus NOMME (NK_WindowProp_Bg_Color)
#include "NKWindow/Core/NkWESystem.h"
#include "NKEvent/NkEventSystem.h"
#include "NKMemory/NkAllocator.h" // NkGetDefaultAllocator().New/Delete (regle maison : pas de new/delete)
#include "NKCore/NkAtomic.h"
#include "NKMath/NkFunctions.h"

#include <emscripten.h>
#include <emscripten/html5.h>

namespace nkentseu {
	using namespace math;

	static NkSpinLock sWasmWindowsMutex;
	static NkWindow *sWasmLastWindow = nullptr;
	static NkWindowId sWasmActiveWindowId = NK_INVALID_WINDOW_ID;

	// Function-local statics avoid static init order fiasco with NkAllocator.
	static NkVector<NkWindow *> &WasmWindows() {
		static NkVector<NkWindow *> sVec;
		return sVec;
	}

	static NkUnorderedMap<NkWindowId, NkWindow *> &WasmWindowById() {
		static NkUnorderedMap<NkWindowId, NkWindow *> sMap;
		if (sMap.BucketCount() == 0) {
			sMap.Rehash(32);
		}
		return sMap;
	}

	static const char *NormalizeCanvasSelector(const NkString &canvasId) {
		return canvasId.Empty() ? "#canvas" : canvasId.CStr();
	}

	static NkVec2u QueryViewportFallback() {
		// clang-format off
		const int width = EM_ASM_INT({
			var w = window.innerWidth || 0;
			if (w <= 0 && document && document.documentElement) {
				w = document.documentElement.clientWidth || 0;
			}
			return w > 0 ? (w | 0) : 1;
		});
		// clang-format on

		// clang-format off
		const int height = EM_ASM_INT({
			var h = window.innerHeight || 0;
			if (h <= 0 && document && document.documentElement) {
				h = document.documentElement.clientHeight || 0;
			}
			return h > 0 ? (h | 0) : 1;
		});
		// clang-format on

		return {
			static_cast<uint32>(math::NkMax(1, width)),
			static_cast<uint32>(math::NkMax(1, height)),
		};
	}

	static NkVec2u QueryCanvasSizeSafe(const char *selector) {
		const char *canvasSelector = (selector && *selector) ? selector : "#canvas";

		int width = 0;
		int height = 0;
		if (emscripten_get_canvas_element_size(canvasSelector, &width, &height) == EMSCRIPTEN_RESULT_SUCCESS &&
			width > 0 && height > 0) {
			return {static_cast<uint32>(width), static_cast<uint32>(height)};
		}

		double cssWidth = 0.0;
		double cssHeight = 0.0;
		if (emscripten_get_element_css_size(canvasSelector, &cssWidth, &cssHeight) == EMSCRIPTEN_RESULT_SUCCESS) {
			width = static_cast<int>(math::NkRound(cssWidth));
			height = static_cast<int>(math::NkRound(cssHeight));
		}

		if (width <= 0 || height <= 0) {
			const NkVec2u viewport = QueryViewportFallback();
			width = static_cast<int>(viewport.x);
			height = static_cast<int>(viewport.y);
		}

		if (width <= 0) {
			width = 1;
		}
		if (height <= 0) {
			height = 1;
		}

		emscripten_set_canvas_element_size(canvasSelector, width, height);
		return {static_cast<uint32>(width), static_cast<uint32>(height)};
	}

	static void SetDocumentTitle(const NkString &title) {
		// clang-format off
		EM_ASM({ document.title = UTF8ToString($0); }, title.CStr());
		// clang-format on
	}

	static void ApplyDocumentIcon(const NkString &iconPath) {
		if (iconPath.Empty()) {
			return;
		}
		// clang-format off
		EM_ASM(
			{
				var href = UTF8ToString($0);
				if (!href) {
					return;
				}
				var head = document.head || document.getElementsByTagName('head')[0];
				if (!head) {
					return;
				}
				var link = document.querySelector("link[rel~='icon']");
				if (!link) {
					link = document.createElement('link');
					link.rel = 'icon';
					head.appendChild(link);
				}
				link.href = href;
			},
			iconPath.CStr());
		// clang-format on
	}

	static void ApplyCanvasTransparency(const char *selector, bool transparent) {
		const char *canvasSelector = (selector && *selector) ? selector : "#canvas";
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target) {
					return;
				}
				target.style.backgroundColor = $1 ? "transparent" : "";
			},
			canvasSelector, transparent ? 1 : 0);
		// clang-format on
	}

	static void ApplyContextMenuPolicy(const char *selector, bool preventContextMenu) {
		const char *canvasSelector = (selector && *selector) ? selector : "#canvas";
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target) {
					return;
				}

				if (!target.__nkContextMenuHandler) {
					target.__nkContextMenuHandler = function(ev) {
						ev.preventDefault();
					};
				}

				target.removeEventListener('contextmenu', target.__nkContextMenuHandler);
				if ($1) {
					target.addEventListener('contextmenu', target.__nkContextMenuHandler);
				}
			},
			canvasSelector, preventContextMenu ? 1 : 0);
		// clang-format on
	}

	static void InstallCanvasKeyboardFocus(const char *selector) {
		const char *canvasSelector = (selector && *selector) ? selector : "#canvas";
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target) {
					return;
				}

				if (!target.hasAttribute('tabindex')) {
					target.setAttribute('tabindex', '0');
				}

				if (!target.__nkFocusHandler) {
					target.__nkFocusHandler = function() {
						try {
							target.focus({preventScroll : true});
						} catch (e) {
							try {
								target.focus();
							} catch (_) {
							}
						}
					};
				}

				target.removeEventListener('pointerdown', target.__nkFocusHandler);
				target.removeEventListener('mousedown', target.__nkFocusHandler);
				target.removeEventListener('touchstart', target.__nkFocusHandler);

				target.addEventListener('pointerdown', target.__nkFocusHandler);
				target.addEventListener('mousedown', target.__nkFocusHandler);
				target.addEventListener('touchstart', target.__nkFocusHandler, {passive : true});

				setTimeout(target.__nkFocusHandler, 0);
			},
			canvasSelector);
		// clang-format on
	}

	static void RemoveCanvasKeyboardFocus(const char *selector) {
		const char *canvasSelector = (selector && *selector) ? selector : "#canvas";
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target || !target.__nkFocusHandler) {
					return;
				}

				target.removeEventListener('pointerdown', target.__nkFocusHandler);
				target.removeEventListener('mousedown', target.__nkFocusHandler);
				target.removeEventListener('touchstart', target.__nkFocusHandler);
			},
			canvasSelector);
		// clang-format on
	}

	static void ApplyScreenOrientation(NkScreenOrientation orientation) {
		// clang-format off
		EM_ASM(
			{
				var o = $0;
				var orientationApi = (typeof screen !== 'undefined') ? screen.orientation : null;
				if (!orientationApi) {
					return;
				}

				if (o === 0) {
					if (orientationApi.unlock) {
						orientationApi.unlock();
					}
					return;
				}

				var mode = (o === 1) ? 'portrait' : 'landscape';
				if (orientationApi.lock) {
					orientationApi.lock(mode).catch(function(){});
				}
			},
			static_cast<int>(orientation));
		// clang-format on
	}

	// =========================================================================
	// Fonctions de synchronisation mData ↔ mConfig
	// =========================================================================

	static void SyncConfigFromWindow(const NkWindowData &data, NkWindowConfig &config) {
		config.width = data.mWidth;
		config.height = data.mHeight;
		config.visible = data.mVisible;
		config.fullscreen = data.mFullscreen;
		// Le titre n'est pas récupérable depuis JavaScript facilement, on garde config.title
		// La position n'est pas pertinente en WASM, on garde config.x/config.y
	}

	static void SyncWindowFromConfig(NkWindowData &data, const NkWindowConfig &config) {
		data.mVisible = config.visible;
		data.mFullscreen = config.fullscreen;

		const char *canvasSelector = NormalizeCanvasSelector(data.mCanvasId);

		// Appliquer la visibilité
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target)
					return;
				target.style.display = $1 ? "" : "none";
			},
			canvasSelector, config.visible ? 1 : 0);
		// clang-format on

		// Appliquer le plein écran si nécessaire
		if (data.mFullscreen != config.fullscreen) {
			if (config.fullscreen) {
				EmscriptenFullscreenStrategy strategy{};
				strategy.scaleMode = EMSCRIPTEN_FULLSCREEN_SCALE_STRETCH;
				strategy.canvasResolutionScaleMode = EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_NONE;
				strategy.filteringMode = EMSCRIPTEN_FULLSCREEN_FILTERING_DEFAULT;
				emscripten_enter_soft_fullscreen(canvasSelector, &strategy);
			} else {
				emscripten_exit_soft_fullscreen();
			}
			data.mFullscreen = config.fullscreen;
		}
	}

	NkWindow *NkEmscriptenFindWindowById(NkWindowId id) {
		NkScopedSpinLock lock(sWasmWindowsMutex);
		NkWindow **found = WasmWindowById().Find(id);
		return found ? *found : nullptr;
	}

	NkVector<NkWindow *> NkEmscriptenGetWindowsSnapshot() {
		NkScopedSpinLock lock(sWasmWindowsMutex);
		return WasmWindows();
	}

	NkWindow *NkEmscriptenGetLastWindow() {
		NkScopedSpinLock lock(sWasmWindowsMutex);
		return sWasmLastWindow;
	}

	void NkEmscriptenRegisterWindow(NkWindow *window) {
		if (!window) {
			return;
		}

		const NkWindowId id = window->GetId();
		if (id == NK_INVALID_WINDOW_ID) {
			return;
		}

		NkScopedSpinLock lock(sWasmWindowsMutex);

		bool found = false;
		for (uint32 i = 0; i < WasmWindows().Size(); ++i) {
			if (WasmWindows()[i] == window) {
				found = true;
				break;
			}
		}
		if (!found) {
			WasmWindows().PushBack(window);
		}

		WasmWindowById()[id] = window;
		sWasmLastWindow = window;

		if (sWasmActiveWindowId == NK_INVALID_WINDOW_ID) {
			sWasmActiveWindowId = id;
		}
	}

	void NkEmscriptenUnregisterWindow(NkWindow *window) {
		if (!window) {
			return;
		}

		NkScopedSpinLock lock(sWasmWindowsMutex);

		for (uint32 i = 0; i < WasmWindows().Size(); ++i) {
			if (WasmWindows()[i] == window) {
				WasmWindows().Erase(WasmWindows().begin() + i);
				break;
			}
		}

		NkWindowId staleId = NK_INVALID_WINDOW_ID;
		WasmWindowById().ForEach([&](const NkWindowId &k, NkWindow *&v) {
			if (v == window) {
				staleId = k;
			}
		});

		if (staleId != NK_INVALID_WINDOW_ID) {
			WasmWindowById().Erase(staleId);
			if (sWasmActiveWindowId == staleId) {
				sWasmActiveWindowId = NK_INVALID_WINDOW_ID;
			}
		}

		if (sWasmLastWindow == window) {
			sWasmLastWindow = WasmWindows().Empty() ? nullptr : WasmWindows().Back();
		}

		if (sWasmActiveWindowId == NK_INVALID_WINDOW_ID && sWasmLastWindow) {
			sWasmActiveWindowId = sWasmLastWindow->GetId();
		}
	}

	NkWindowId NkEmscriptenGetActiveWindowId() {
		NkScopedSpinLock lock(sWasmWindowsMutex);
		return sWasmActiveWindowId;
	}

	void NkEmscriptenSetActiveWindowId(NkWindowId id) {
		NkScopedSpinLock lock(sWasmWindowsMutex);
		if (id != NK_INVALID_WINDOW_ID && !WasmWindowById().Contains(id)) {
			return;
		}
		sWasmActiveWindowId = id;
	}

	NkWindow::NkWindow() = default;

	NkWindow::NkWindow(const NkWindowConfig &config) {
		Create(config);
	}

	NkWindow::~NkWindow() {
		if (mIsOpen) {
			Close();
		}
	}

	bool NkWindow::Create(const NkWindowConfig &config) {
		mConfig = config;
		mData.mAppliedHints = config.surfaceHints;
		mData.mCanvasId = "#canvas";
		mData.mExternal = false;

		const bool wantsExternal = config.native.useExternalWindow;
		const bool hasExternalHandle = (config.native.externalWindowHandle != 0);
		if (wantsExternal && !hasExternalHandle) {
			mLastError = NkError(1, "WASM: useExternalWindow=true but externalWindowHandle is null");
			return false;
		}

		if (wantsExternal && hasExternalHandle) {
			const char *externalSelector = reinterpret_cast<const char *>(config.native.externalWindowHandle);
			if (!externalSelector || !externalSelector[0]) {
				mLastError = NkError(1, "WASM: externalWindowHandle must point to a non-empty canvas selector string");
				return false;
			}
			mData.mCanvasId = externalSelector;
			mData.mExternal = true;
		} else if (config.native.externalDisplayHandle != 0) {
			const char *externalSelector = reinterpret_cast<const char *>(config.native.externalDisplayHandle);
			if (externalSelector && externalSelector[0]) {
				mData.mCanvasId = externalSelector;
			}
		}

		// ⚠️ SUR LE WEB, LA TAILLE DEMANDEE N'EST QU'UN SECOURS.
		// La coquille HTML pose `canvas { width:100%; height:100% }` : c'est le
		// CSS qui decide de la place, pas le programme. Forcer le tampon de
		// dessin a la taille demandee — ce que faisait cette fonction — donne un
		// tampon d'un rapport et un affichage d'un autre, donc une image ETIREE.
		// Le tampon suit desormais TAILLE CSS x devicePixelRatio : meme rapport
		// que l'affichage (plus de deformation) et net sur un ecran dense.
		// Defaut signale par Rodolf le 2026-09-01. Voir NkEmscriptenCanvas.h.
		const uint32 fallbackWidth = config.width ? config.width : 1280u;
		const uint32 fallbackHeight = config.height ? config.height : 720u;

		const char *canvasSelector = NormalizeCanvasSelector(mData.mCanvasId);
		uint32 bufferL = 0;
		uint32 bufferH = 0;
		emscripten_canvas::MatchBuffer(canvasSelector, fallbackWidth, fallbackHeight, bufferL, bufferH);

		if (bufferL == 0 || bufferH == 0) {
			mLastError = NkError(1, "WASM: unable to determine canvas size");
			return false;
		}

		mData.mWidth = bufferL;
		mData.mHeight = bufferH;
		mData.mPrevWidth = mData.mWidth;
		mData.mPrevHeight = mData.mHeight;
		mData.mVisible = config.visible;
		mData.mFullscreen = config.fullscreen;

		// Synchroniser mConfig avec les dimensions réelles
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;

		SetDocumentTitle(config.title);
		ApplyDocumentIcon(config.iconPath);
		InstallCanvasKeyboardFocus(canvasSelector);
		ApplyContextMenuPolicy(canvasSelector, config.webInput.preventContextMenu);
		ApplyCanvasTransparency(canvasSelector, config.transparent);
		ApplyScreenOrientation(config.screenOrientation);

		mId = NkWESystem::Instance().RegisterWindow(this);
		NkEmscriptenRegisterWindow(this);
		NkEmscriptenSetActiveWindowId(mId);

		mData.mDropTarget = memory::NkGetDefaultAllocator().New<NkEmscriptenDropTarget>(mId, mData.mCanvasId);
		if (mData.mDropTarget) {
			mData.mDropTarget->SetDropEnterCallback([this](const NkDropEnterEvent &event) {
				NkDropEnterEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropOverCallback([this](const NkDropOverEvent &event) {
				NkDropOverEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropLeaveCallback([this](const NkDropLeaveEvent &event) {
				NkDropLeaveEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropFileCallback([this](const NkDropFileEvent &event) {
				NkDropFileEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
			mData.mDropTarget->SetDropTextCallback([this](const NkDropTextEvent &event) {
				NkDropTextEvent copy(event);
				NkWESystem::Events().Enqueue_Public(copy, mId);
			});
		}

		SetVisible(config.visible);
		SetWebInputOptions(config.webInput);
		if (config.fullscreen) {
			SetFullscreen(true);
		}

		mIsOpen = true;

		NkWindowCreateEvent event(mData.mWidth, mData.mHeight);
		NkWESystem::Events().Enqueue_Public(event, mId);
		return true;
	}

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}

		mIsOpen = false;

		RemoveCanvasKeyboardFocus(NormalizeCanvasSelector(mData.mCanvasId));

		if (mData.mDropTarget) {
			memory::NkGetDefaultAllocator().Delete(mData.mDropTarget);
			mData.mDropTarget = nullptr;
		}

		NkEmscriptenUnregisterWindow(this);
		NkWESystem::Instance().UnregisterWindow(mId);
		mId = NK_INVALID_WINDOW_ID;

		mData.mWidth = 0;
		mData.mHeight = 0;
		mData.mPrevWidth = 0;
		mData.mPrevHeight = 0;
		mData.mVisible = false;
		mData.mFullscreen = false;
		mData.mExternal = false;
	}

	bool NkWindow::IsOpen() const {
		return mIsOpen;
	}

	bool NkWindow::IsValid() const {
		return mIsOpen;
	}

	NkError NkWindow::GetLastError() const {
		return mLastError;
	}

	NkWindowConfig NkWindow::GetConfig() const {
		// Synchroniser avant de retourner
		if (mIsOpen) {
			SyncConfigFromWindow(mData, const_cast<NkWindow *>(this)->mConfig);
		}
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		return mConfig.title;
	}

	NkVec2u NkWindow::GetSize() const {
		NkVec2u size = QueryCanvasSizeSafe(NormalizeCanvasSelector(mData.mCanvasId));

		// Synchroniser mConfig
		const_cast<NkWindow *>(this)->mData.mWidth = size.x;
		const_cast<NkWindow *>(this)->mData.mHeight = size.y;
		const_cast<NkWindow *>(this)->mConfig.width = size.x;
		const_cast<NkWindow *>(this)->mConfig.height = size.y;

		return size;
	}

	NkVec2u NkWindow::GetPosition() const {
		return {0u, 0u};
	}

	float NkWindow::GetDpiScale() const {
		return static_cast<float>(emscripten_get_device_pixel_ratio());
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		const int width =
			// clang-format off
			EM_ASM_INT({ return (window.screen && window.screen.width) ? (window.screen.width | 0) : 0; });
		// clang-format on
		const int height =
			// clang-format off
			EM_ASM_INT({ return (window.screen && window.screen.height) ? (window.screen.height | 0) : 0; });
		// clang-format on

		if (width > 0 && height > 0) {
			return {static_cast<uint32>(width), static_cast<uint32>(height)};
		}

		return QueryViewportFallback();
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0u, 0u};
	}

	// =========================================================================
	// Énumération des moniteurs / DPI
	//
	// Le Web n'expose qu'un seul « écran » du point de vue de l'application : le
	// canvas. On synthétise un unique NkDisplayInfo dont la taille correspond à
	// l'écran (window.screen via GetDisplaySize) et dont le facteur d'échelle
	// est le device pixel ratio (emscripten_get_device_pixel_ratio).
	// =========================================================================

	static NkDisplayInfo NkEmscriptenFillDisplayInfo(const NkWindow &window) {
		NkDisplayInfo info;
		info.index = 0;
		info.isPrimary = true;

		const NkVec2u size = window.GetDisplaySize();
		info.width = size.x;
		info.height = size.y;
		info.physWidth = size.x;
		info.physHeight = size.y;

		const float32 ratio = window.GetDpiScale();
		info.dpiScale = ratio > 0.0f ? ratio : 1.0f;
		info.dpiX = info.dpiScale * 96.0f;
		info.dpiY = info.dpiScale * 96.0f;

		info.refreshRate = 60u;

		const char *name = "Web Canvas";
		usize i = 0;
		for (; name[i] != '\0' && i < sizeof(info.name) - 1; ++i)
			info.name[i] = name[i];
		info.name[i] = '\0';
		return info;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		out.PushBack(NkEmscriptenFillDisplayInfo(*this));
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		return NkEmscriptenFillDisplayInfo(*this);
	}

	uint32 NkWindow::GetMonitorCount() const {
		return 1u;
	}

	// Decoration : notion INEXISTANTE sur cette plateforme (pas de gestionnaire
	// de fenetres avec bordure ni barre de titre). On memorise l'intention pour
	// que IsDecorated() reste coherent, sans rien appliquer.
	void NkWindow::SetDecorated(bool decorated) {
		mConfig.frame = decorated;
	}

	bool NkWindow::IsDecorated() const {
		return mConfig.frame;
	}

	// ── Fenêtre discrète : notions de BUREAU (opacité de fenêtre, toujours-
	// devant, click-through) sans équivalent pour un canvas dans une page. Même
	// règle que SetDecorated ci-dessus : intention mémorisée, rien d'appliqué.
	// (Une opacité CSS du canvas serait possible mais serait un AUTRE contrat :
	// elle n'estompe pas la fenêtre au-dessus des autres applications.)
	void NkWindow::SetOpacity(float32 opacity) {
		mConfig.opacity = opacity < 0.0f ? 0.0f : (opacity > 1.0f ? 1.0f : opacity);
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
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Emscripten",
						   "changer la couleur de fond APRES la creation n'est pas implemente sur ce "
						   "dorsal : la valeur est conservee et relue, mais rien n'est repeint. "
						   "Posez `bgColor` dans NkWindowConfig avant Create()");
	}

	uint32 NkWindow::GetBackgroundColor() const {
		return mConfig.bgColor;
	}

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

	void NkWindow::SetClickThrough(bool clickThrough) {
		mConfig.clickThrough = clickThrough;
	}

	bool NkWindow::IsClickThrough() const {
		// ARBITRAGE DU 25/09 : un accesseur decrit le monde. Ce dorsal ne rend pas
		// la fenetre transparente aux clics ; elle les recoit donc. Cf. IsAlwaysOnTop.
		return false;
	}

	void NkWindow::SetTitle(const NkString &title) {
		mConfig.title = title;
		SetDocumentTitle(title);
	}

	void NkWindow::SetSize(uint32 width, uint32 height) {
		mConfig.width = width;
		mConfig.height = height;

		mData.mPrevWidth = mData.mWidth;
		mData.mPrevHeight = mData.mHeight;

		// ⚠️ SUR LE WEB, UNE TAILLE DEMANDEE N'EST PAS HONOREE — et c'est
		// normal : la page decide de la place du canvas par son CSS. On
		// re-accorde donc le tampon a l'affichage, en ne gardant la taille
		// demandee que comme secours.
		// Forcer `width x height` ici redonnerait l'image etiree que ce
		// correctif supprime : la fonction accepterait la demande et
		// produirait un resultat faux, ce qui est pire que de la refuser.
		uint32 bufferL = 0;
		uint32 bufferH = 0;
		emscripten_canvas::MatchBuffer(NormalizeCanvasSelector(mData.mCanvasId), width, height, bufferL, bufferH);
		mData.mWidth = bufferL;
		mData.mHeight = bufferH;

		// S'assurer que mConfig est à jour
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;
	}

	void NkWindow::SetPosition(int32, int32) {
	}

	void NkWindow::SetVisible(bool visible) {
		mData.mVisible = visible;
		mConfig.visible = visible;

		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target) {
					return;
				}
				target.style.display = $1 ? "" : "none";
			},
			NormalizeCanvasSelector(mData.mCanvasId), visible ? 1 : 0);
		// clang-format on
	}

	void NkWindow::Minimize() {
	}

	void NkWindow::Maximize() {
	}

	bool NkWindow::IsMaximized() const {
		return false;
	}

	bool NkWindow::IsMinimized() const {
		return false; // un canvas web ne s'iconifie pas
	}

	void NkWindow::BeginDragMove() {
	}

	void NkWindow::BeginResize(NkResizeEdge) {
	}

	void NkWindow::Restore() {
		if (mData.mFullscreen) {
			SetFullscreen(false);
		}
		SetVisible(true);
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		mData.mFullscreen = fullscreen;
		mConfig.fullscreen = fullscreen;

		const char *canvasSelector = NormalizeCanvasSelector(mData.mCanvasId);
		if (fullscreen) {
			EmscriptenFullscreenStrategy strategy{};
			strategy.scaleMode = EMSCRIPTEN_FULLSCREEN_SCALE_STRETCH;
			strategy.canvasResolutionScaleMode = EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_NONE;
			strategy.filteringMode = EMSCRIPTEN_FULLSCREEN_FILTERING_DEFAULT;
			emscripten_enter_soft_fullscreen(canvasSelector, &strategy);
		} else {
			emscripten_exit_soft_fullscreen();
		}

		// La taille peut changer en plein écran, on la met à jour
		const NkVec2u size = QueryCanvasSizeSafe(canvasSelector);
		mData.mWidth = size.x;
		mData.mHeight = size.y;
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;
	}

	bool NkWindow::SupportsOrientationControl() const {
		return true;
	}

	void NkWindow::SetScreenOrientation(NkScreenOrientation orientation) {
		mConfig.screenOrientation = orientation;
		ApplyScreenOrientation(orientation);
	}

	NkScreenOrientation NkWindow::GetScreenOrientation() const {
		return mConfig.screenOrientation;
	}

	void NkWindow::SetAutoRotateEnabled(bool enabled) {
		if (enabled) {
			SetScreenOrientation(NkScreenOrientation::NK_ScreenOrientation_Auto);
			return;
		}

		const NkVec2u size = GetSize();
		SetScreenOrientation(size.x >= size.y ? NkScreenOrientation::NK_ScreenOrientation_Landscape
											  : NkScreenOrientation::NK_ScreenOrientation_Portrait);
	}

	bool NkWindow::IsAutoRotateEnabled() const {
		return mConfig.screenOrientation == NkScreenOrientation::NK_ScreenOrientation_Auto;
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

	// COORDONNEES CLIENT : NON IMPLEMENTE sur Web. On le DIT et on rend
	// FAUX -- un repli silencieux ferait croire a l'appelant que le curseur a
	// bouge, et le rebouclage de la vue 3D corrigerait alors un deplacement qui
	// n'a jamais eu lieu. Une absence annoncee se repare ; une absence muette se
	// decouvre par un defaut incomprehensible, des mois plus tard.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		(void)x;
		(void)y;
		NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : NON IMPLEMENTE sur Web.");
		return false;
	}

	void NkWindow::SetMousePosition(uint32, uint32) {
	}

	void NkWindow::ShowMouse(bool show) {
		// clang-format off
		EM_ASM(
			{
				var sel = UTF8ToString($0);
				var target = document.querySelector(sel);
				if (!target &&typeof Module !== 'undefined' && Module['canvas']) {
					target = Module['canvas'];
				}
				if (!target) {
					return;
				}
				target.style.cursor = $1 ? 'auto' : 'none';
			},
			NormalizeCanvasSelector(mData.mCanvasId), show ? 1 : 0);
		// clang-format on
	}

	void NkWindow::CaptureMouse(bool capture) {
		const char *canvasSelector = NormalizeCanvasSelector(mData.mCanvasId);
		if (capture) {
			emscripten_request_pointerlock(canvasSelector, 1);
		} else {
			emscripten_exit_pointerlock();
		}
	}

	// Web : pas d'API clip indépendante. La pointer lock seule garantit que
	// les events souris restent dans le canvas, donc on alias dessus.
	void NkWindow::ClipMouseToClient(bool clip) {
		const char *canvasSelector = NormalizeCanvasSelector(mData.mCanvasId);
		if (clip) {
			emscripten_request_pointerlock(canvasSelector, 1);
		} else {
			emscripten_exit_pointerlock();
		}
	}

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &options) {
		mConfig.webInput = options;
		ApplyContextMenuPolicy(NormalizeCanvasSelector(mData.mCanvasId), options.preventContextMenu);
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return mConfig.webInput;
	}

	void NkWindow::SetProgress(float) {
	}

	// Clavier logiciel : géré côté HTML/JS (input caché), non branché ici. No-op.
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

	NkSurfaceDesc NkWindow::GetSurfaceDesc() const {
		NkSurfaceDesc desc;
		const NkVec2u size = GetSize(); // GetSize synchronise déjà mConfig
		desc.width = size.x;
		desc.height = size.y;
		desc.dpi = GetDpiScale();
		desc.canvasId = mData.mCanvasId.CStr();
		desc.appliedHints = mData.mAppliedHints;
		return desc;
	}

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_EMSCRIPTEN || __EMSCRIPTEN__