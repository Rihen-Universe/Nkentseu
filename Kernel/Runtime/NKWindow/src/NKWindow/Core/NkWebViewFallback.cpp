// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWebViewFallback.cpp — LA VUE WEB, SANS WEBVIEW2 : Linux, macOS, Android, Web, UWP, Xbox (05/11).
//   Windows desktop : Platform/Win32/NkWin32WebView.cpp. Ici, Available rend faux avec sa raison et Create rend nullptr
//   : l'application ouvre le NAVIGATEUR du systeme (le repli). Aucune compilation ne depend de WebView2 hors de Windows
//   desktop.
// =============================================================================
#include "NKWindow/Core/NkWebView.h"
#include "NKPlatform/NkPlatformDetect.h"

#if !(defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX))

namespace nkentseu {

	struct NkWebView::Impl {
			NkString empty;
	};

	NkWebView::NkWebView() : mImpl(new Impl()) {
	}

	NkWebView::~NkWebView() {
		delete mImpl;
	}

	bool NkWebView::Available(NkString &reason) {
		reason =
			NkString("l'apercu integre n'existe que sous Windows (WebView2) : le navigateur du systeme est utilise");
		return false;
	}

	NkWebView *NkWebView::Create(NkWindow &, int32, int32, int32, int32, const NkString &, NkString &reason) {
		Available(reason);
		return nullptr;
	}

	NkWebView::State NkWebView::GetState() const {
		return State::NK_State_Failed;
	}

	const NkString &NkWebView::Reason() const {
		return mImpl->empty;
	}

	void NkWebView::Navigate(const NkString &) {
	}

	void NkWebView::Reload() {
	}

	void NkWebView::Previous() {
	}

	void NkWebView::Next() {
	}

	void NkWebView::Position(int32, int32, int32, int32) {
	}

	void NkWebView::Show(bool) {
	}

	bool NkWebView::IsVisible() const {
		return false;
	}

	const NkString &NkWebView::Address() const {
		return mImpl->empty;
	}

	const NkString &NkWebView::Title() const {
		return mImpl->empty;
	}

	bool NkWebView::CanGoBack() const {
		return false;
	}

	bool NkWebView::CanGoForward() const {
		return false;
	}

	bool NkWebView::Loaded() const {
		return false;
	}

	bool NkWebView::OnError() const {
		return false;
	}

	int32 NkWebView::NavigationCount() const {
		return 0;
	}

	void NkWebView::RequestTitle() {
	}

	bool NkWebView::CapturePng(const NkString &) {
		return false;
	}

	long NkWebView::CaptureCode() const {
		return 1;
	}

	bool NkWebView::CaptureDone() const {
		return false;
	}

	void NkWebView::Close() {
	}

} // namespace nkentseu

#endif
