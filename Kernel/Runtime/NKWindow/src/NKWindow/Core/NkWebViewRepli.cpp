// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkWebViewRepli.cpp — LA VUE WEB, SANS WEBVIEW2 : Linux, macOS, Android, Web, UWP, Xbox (05/11).
//   Windows desktop : Platform/Win32/NkWin32WebView.cpp. Ici, Disponible rend faux avec son motif et Creer rend nullptr : l'application
//   ouvre le NAVIGATEUR du systeme (le repli). Aucune compilation ne depend de WebView2 hors de Windows desktop.
// =============================================================================
#include "NKWindow/Core/NkWebView.h"
#include "NKPlatform/NkPlatformDetect.h"

#if !(defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX))

namespace nkentseu {

	struct NkWebView::Impl {
			NkString vide;
	};

	NkWebView::NkWebView() : mImpl(new Impl()) {
	}
	NkWebView::~NkWebView() {
		delete mImpl;
	}

	bool NkWebView::Available(NkString &motif) {
		motif = NkString("l'apercu integre n'existe que sous Windows (WebView2) : le navigateur du systeme est utilise");
		return false;
	}
	NkWebView *NkWebView::Create(NkWindow &, int32, int32, int32, int32, const NkString &, NkString &motif) {
		Disponible(motif);
		return nullptr;
	}
	NkWebView::Etat NkWebView::GetState() const {
		return Etat::NK_WebViewState_Failed;
	}
	const NkString &NkWebView::Reason() const {
		return mImpl->vide;
	}
	void NkWebView::Navigate(const NkString &) {
	}
	void NkWebView::Reload() {
	}
	void NkWebView::Previous() {
	}
	void NkWebView::Next() {
	}
	void NkWebView::Positionner(int32, int32, int32, int32) {
	}
	void NkWebView::Show(bool) {
	}
	bool NkWebView::IsVisible() const {
		return false;
	}
	const NkString &NkWebView::Address() const {
		return mImpl->vide;
	}
	const NkString &NkWebView::Title() const {
		return mImpl->vide;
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
	int32 NkWebView::Navigations() const {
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
