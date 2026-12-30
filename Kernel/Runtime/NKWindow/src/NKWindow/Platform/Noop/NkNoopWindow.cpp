// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkNoopWindow.cpp
// Headless/fallback implementation of NkWindow without PIMPL.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY) ||                                                                     \
	(!defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX) &&     \
	 !defined(NKENTSEU_PLATFORM_ANDROID) && !defined(NKENTSEU_PLATFORM_MACOS) && !defined(NKENTSEU_PLATFORM_IOS) &&    \
	 !defined(NKENTSEU_PLATFORM_EMSCRIPTEN) && !defined(__EMSCRIPTEN__) &&                                             \
	 !(defined(NKENTSEU_PLATFORM_LINUX) &&                                                                             \
	   (defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB) || defined(NKENTSEU_WINDOWING_WAYLAND))))

#include "NKWindow/Platform/Noop/NkNoopWindow.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKLogger/NkLog.h" // SetMousePositionClient DIT ses refus : jamais un repli muet
#include "NKWindow/Core/NkWESystem.h"
#include "NKWindow/Core/NkWindowAudit.h" // NkWindowProp, NkWindowRefuseOnce (15/12/2026 : manquait)
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	using namespace math;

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
		if (mIsOpen) {
			Close();
		}

		mConfig = config;
		mData.mAppliedHints = config.surfaceHints;
		mData.mExternal = false;

		const bool wantsExternal = config.native.useExternalWindow;
		const bool hasExternalHandle = (config.native.externalWindowHandle != 0);
		if (wantsExternal && !hasExternalHandle) {
			mLastError = NkError(1, "Noop: useExternalWindow=true but externalWindowHandle is null");
			return false;
		}

		if (wantsExternal && hasExternalHandle) {
			mData.mNativeHandle = reinterpret_cast<void *>(config.native.externalWindowHandle);
			mData.mExternal = true;
		} else {
			mData.mNativeHandle = nullptr;
		}

		mData.mTitle = config.title;
		mData.mWidth = config.width > 0 ? config.width : 1280u;
		mData.mHeight = config.height > 0 ? config.height : 720u;
		mData.mVisible = config.visible;
		mData.mFullscreen = config.fullscreen;

		mId = NkWESystem::Instance().RegisterWindow(this);
		if (mId == NK_INVALID_WINDOW_ID) {
			mLastError = NkError(1, "Noop: failed to register window");
			return false;
		}

		mIsOpen = true;

		NkWindowCreateEvent createEvent(mData.mWidth, mData.mHeight);
		NkWESystem::Events().Enqueue_Public(createEvent, mId);

		if (mData.mVisible) {
			NkWindowShownEvent shownEvent;
			NkWESystem::Events().Enqueue_Public(shownEvent, mId);
		}

		return true;
	}

	void NkWindow::Close() {
		if (!mIsOpen) {
			return;
		}

		const NkWindowId closingId = mId;

		NkWindowCloseEvent closeEvent(false);
		NkWESystem::Events().Enqueue_Public(closeEvent, closingId);

		NkWindowDestroyEvent destroyEvent;
		NkWESystem::Events().Enqueue_Public(destroyEvent, closingId);

		NkWESystem::Instance().UnregisterWindow(closingId);

		mId = NK_INVALID_WINDOW_ID;
		mIsOpen = false;
		mData.mNativeHandle = nullptr;
		mData.mWidth = 0;
		mData.mHeight = 0;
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
		return mConfig;
	}

	NkString NkWindow::GetTitle() const {
		return mData.mTitle;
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

	// ── Fenêtre discrète : backend factice — intention mémorisée seulement.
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
		NkWindowRefuseOnce(NkWindowProp::NK_WindowProp_Bg_Color, "Noop",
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
		mData.mTitle = title;
		mConfig.title = title;
	}

	NkVec2u NkWindow::GetSize() const {
		return {mData.mWidth, mData.mHeight};
	}

	NkVec2u NkWindow::GetPosition() const {
		return {0u, 0u};
	}

	float NkWindow::GetDpiScale() const {
		return 1.0f;
	}

	NkVec2u NkWindow::GetDisplaySize() const {
		return {mData.mWidth, mData.mHeight};
	}

	NkVec2u NkWindow::GetDisplayPosition() const {
		return {0u, 0u};
	}

	// =========================================================================
	// Énumération des moniteurs / DPI
	//
	// Backend headless : on expose un unique moniteur factice 1920x1080 @60Hz,
	// DPI 96 (scale 1.0). Suffisant pour que le code appelant ne casse pas.
	// =========================================================================

	static NkDisplayInfo NkNoopFillDisplayInfo() {
		NkDisplayInfo info;
		info.index = 0;
		info.width = 1920u;
		info.height = 1080u;
		info.physWidth = 1920u;
		info.physHeight = 1080u;
		info.refreshRate = 60u;
		info.dpiScale = 1.0f;
		info.dpiX = 96.0f;
		info.dpiY = 96.0f;
		info.posX = 0;
		info.posY = 0;
		info.isPrimary = true;

		const char *name = "Noop Display";
		usize i = 0;
		for (; name[i] != '\0' && i < sizeof(info.name) - 1; ++i)
			info.name[i] = name[i];
		info.name[i] = '\0';
		return info;
	}

	NkVector<NkDisplayInfo> NkWindow::EnumerateMonitors() const {
		NkVector<NkDisplayInfo> out;
		out.PushBack(NkNoopFillDisplayInfo());
		return out;
	}

	NkDisplayInfo NkWindow::GetCurrentMonitor() const {
		return NkNoopFillDisplayInfo();
	}

	uint32 NkWindow::GetMonitorCount() const {
		return 1u;
	}

	void NkWindow::SetSize(uint32 width, uint32 height) {
		const uint32 oldW = mData.mWidth;
		const uint32 oldH = mData.mHeight;

		mData.mWidth = math::NkMax(width, 1u);
		mData.mHeight = math::NkMax(height, 1u);
		mConfig.width = mData.mWidth;
		mConfig.height = mData.mHeight;

		NkWindowResizeEvent resizeEvent(mData.mWidth, mData.mHeight, oldW, oldH);
		NkWESystem::Events().Enqueue_Public(resizeEvent, mId);
	}

	void NkWindow::SetPosition(int32, int32) {
	}

	void NkWindow::SetVisible(bool visible) {
		if (mData.mVisible == visible) {
			return;
		}
		mData.mVisible = visible;
		mConfig.visible = visible;

		if (visible) {
			NkWindowShownEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		} else {
			NkWindowHiddenEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		}
	}

	void NkWindow::Minimize() {
	}

	void NkWindow::Maximize() {
	}

	bool NkWindow::IsMaximized() const {
		return false;
	}

	bool NkWindow::IsMinimized() const {
		return false;
	}

	void NkWindow::BeginDragMove() {
	}

	void NkWindow::BeginResize(NkResizeEdge) {
	}

	void NkWindow::Restore() {
	}

	void NkWindow::SetFullscreen(bool fullscreen) {
		if (mData.mFullscreen == fullscreen) {
			return;
		}
		mData.mFullscreen = fullscreen;
		mConfig.fullscreen = fullscreen;

		if (fullscreen) {
			NkWindowFullscreenEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		} else {
			NkWindowWindowedEvent event;
			NkWESystem::Events().Enqueue_Public(event, mId);
		}
	}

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

	// COORDONNEES CLIENT : NON IMPLEMENTE sur Noop. On le DIT et on rend
	// FAUX -- un repli silencieux ferait croire a l'appelant que le curseur a
	// bouge, et le rebouclage de la vue 3D corrigerait alors un deplacement qui
	// n'a jamais eu lieu. Une absence annoncee se repare ; une absence muette se
	// decouvre par un defaut incomprehensible, des mois plus tard.
	bool NkWindow::SetMousePositionClient(int32 x, int32 y) {
		(void)x;
		(void)y;
		NkLog::Instance().Warnf("[NkWindow] SetMousePositionClient : NON IMPLEMENTE sur Noop.");
		return false;
	}

	void NkWindow::SetMousePosition(uint32, uint32) {
	}

	void NkWindow::ShowMouse(bool) {
	}

	void NkWindow::CaptureMouse(bool) {
	}

	void NkWindow::ClipMouseToClient(bool) {
	}

	void NkWindow::SetWebInputOptions(const NkWebInputOptions &) {
	}

	NkWebInputOptions NkWindow::GetWebInputOptions() const {
		return {};
	}

	void NkWindow::SetProgress(float) {
	}

	// Backend headless : aucun clavier logiciel. No-op.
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
		desc.width = mData.mWidth;
		desc.height = mData.mHeight;
		desc.dpi = 1.0f;
		desc.dummy = mData.mNativeHandle;
		desc.appliedHints = mData.mAppliedHints;
		return desc;
	}

} // namespace nkentseu

#endif
