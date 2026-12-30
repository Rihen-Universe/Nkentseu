// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWin32WebView.cpp — WEBVIEW2 SOUS WINDOWS, derriere NkWebView (05/11).
//
// Le SDK (en-tete WebView2.h, BSD-3, third_party/WebView2) donne les interfaces COM ; la BIBLIOTHEQUE n'est PAS liee :
// WebView2Loader.dll se charge par LoadLibrary (a cote de l'executable, ou par NK_WEBVIEW2_LOADER). Rien de Windows ni
// de COM ne sort de ce fichier.
//
// UN ETAT PARTAGE COMPTE (Impl) : chaque rappel COM tient une reference. Fermer() le marque mort et relache la vue ; un
// rappel qui arrive apres ne touche plus rien.
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#include "NKWindow/Core/NkWebView.h"
#include "NKWindow/Core/NkWindow.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objbase.h>
#include <shlwapi.h>
// L'en-tete du SDK (MIDL) porte des « #pragma warning » que Clang ne connait pas : zero avertissement, sans toucher a
// l'en-tete livre.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunknown-pragmas"
#endif
#include "../../../../third_party/WebView2/WebView2.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

namespace nkentseu {

	namespace {

		/// Un pointeur COM minimal (WRL tire des classes de la bibliotheque standard qui se heurtent a la liaison
		/// statique de libstdc++).
		template <typename T> class NkComPtr {
			public:
				NkComPtr() = default;
				NkComPtr(const NkComPtr &) = delete;
				NkComPtr &operator=(const NkComPtr &) = delete;

				~NkComPtr() {
					Reset();
				}

				NkComPtr &operator=(T *p) { // prend UNE reference de plus
					if (p)
						p->AddRef();
					Reset();
					mP = p;
					return *this;
				}

				void Attach(T *p) { // prend possession (sans AddRef)
					Reset();
					mP = p;
				}

				void Reset() {
					if (mP) {
						mP->Release();
						mP = nullptr;
					}
				}

				T **operator&() { // pour les get_xxx(T **) : relache l'ancien
					Reset();
					return &mP;
				}

				T *operator->() const {
					return mP;
				}

				explicit operator bool() const {
					return mP != nullptr;
				}

				T *Get() const {
					return mP;
				}

			private:
				T *mP = nullptr;
		};

		using FnCreateEnv = HRESULT(STDAPICALLTYPE *)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *,
													  ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
		using FnVersion = HRESULT(STDAPICALLTYPE *)(PCWSTR, LPWSTR *);

		NkString ToLocal(const wchar_t *w) {
			if (!w)
				return NkString();
			const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
			if (n <= 1)
				return NkString();
			NkVector<char> t;
			t.Resize(static_cast<usize>(n));
			WideCharToMultiByte(CP_UTF8, 0, w, -1, t.Data(), n, nullptr, nullptr);
			return NkString(t.Data());
		}

		NkVector<wchar_t> ToWide(const NkString &s) {
			NkVector<wchar_t> w;
			const int n = MultiByteToWideChar(CP_UTF8, 0, s.CStr(), -1, nullptr, 0);
			if (n <= 0) {
				w.PushBack(L'\0');
				return w;
			}
			w.Resize(static_cast<usize>(n));
			MultiByteToWideChar(CP_UTF8, 0, s.CStr(), -1, w.Data(), n);
			return w;
		}

		/// Le chargeur : NK_WEBVIEW2_LOADER (meme invalide : c'est ce que le banc exige), sinon a cote de l'executable,
		/// et RIEN d'autre. Jamais un nom nu : LoadLibrary suivrait l'ordre de recherche de Windows (dossier courant,
		/// PATH), et dans un projet recu ce serait la DLL DU PROJET qui se chargerait (execution de code). La DLL n'est
		/// pas du systeme : ce repli n'a aucun usage legitime.
		HMODULE LoadLoader(NkString &reason) {
			wchar_t env[1024] = {};
			if (GetEnvironmentVariableW(L"NK_WEBVIEW2_LOADER", env, 1024) > 0) {
				HMODULE h = LoadLibraryW(env);
				if (!h)
					reason =
						NkString("WebView2Loader.dll introuvable (NK_WEBVIEW2_LOADER : ") + ToLocal(env).CStr() + ")";
				return h;
			}
			wchar_t exe[MAX_PATH] = {};
			if (GetModuleFileNameW(nullptr, exe, MAX_PATH) > 0) {
				wchar_t *p = wcsrchr(exe, L'\\');
				if (p) {
					*(p + 1) = L'\0';
					wcscat_s(exe, L"WebView2Loader.dll");
					HMODULE h = LoadLibraryW(exe);
					if (h)
						return h;
				}
			}
			// Contre-epreuve du banc (NK_NKCODE_MUTATION=chargeur-nom-nu) : l'ancien repli par nom nu, pour prouver que
			// le banc le voit.
			wchar_t mut[64] = {};
			HMODULE h = nullptr;
			if (GetEnvironmentVariableW(L"NK_NKCODE_MUTATION", mut, 64) > 0 && wcscmp(mut, L"chargeur-nom-nu") == 0)
				h = LoadLibraryW(L"WebView2Loader.dll");
			if (!h)
				reason = NkString("WebView2Loader.dll est introuvable (elle doit etre a cote de NKCode.exe)");
			return h;
		}

	} // namespace

	// ── l'etat partage ──────────────────────────────────────────────────────────────
	struct NkWebView::Impl {
			LONG ref = 1;
			bool alive = true;
			HWND parent = nullptr;
			HMODULE loader = nullptr;
			NkComPtr<ICoreWebView2Environment> env;
			NkComPtr<ICoreWebView2Controller> controller;
			NkComPtr<ICoreWebView2> view;
			EventRegistrationToken tokenNav = {}, tokenSource = {}, tokenTitle = {};
			State state = State::NK_State_Creating;
			NkString reason, address, title, pendingUrl, capturePath;
			RECT bounds = {0, 0, 0, 0};
			bool visible = true, load = false, error = false, back = false, forward = false, captureDone = false;
			long captureCode = 1; // HRESULT rendu par la capture (1 : pas encore de reponse)
			int32 navigationCount = 0;
			NkComPtr<IStream> stream; ///< la capture en cours

			void AddRef() {
				InterlockedIncrement(&ref);
			}

			void Release() {
				if (InterlockedDecrement(&ref) == 0)
					delete this;
			}

			void Uppercase() { // met a jour ce qui se lit apres une navigation
				if (!view)
					return;
				BOOL b = FALSE;
				if (SUCCEEDED(view->get_CanGoBack(&b)))
					back = b != FALSE;
				if (SUCCEEDED(view->get_CanGoForward(&b)))
					forward = b != FALSE;
				LPWSTR s = nullptr;
				if (SUCCEEDED(view->get_Source(&s)) && s) {
					address = ToLocal(s);
					CoTaskMemFree(s);
				}
			}

			void Apply() {
				if (!controller)
					return;
				controller->put_Bounds(bounds);
				controller->put_IsVisible(visible ? TRUE : FALSE);
			}
	};

	namespace {

		// ── les rappels COM : IUnknown minimal, une reference a l'etat partage ───────────
		// MinGW : MIDL_INTERFACE n'attache aucun uuid (pas de __uuidof) et les IID_* ne sont definis nulle part : les
		// IID des rappels viennent de WebView2.h (MIDL_INTERFACE("...")), ecrits ici.
		const GUID kIidController = {0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}};
		const GUID kIidEnvironment = {0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}};
		const GUID kIidNavigation = {0xd33a35bf, 0x1c49, 0x4f98, {0x93, 0xab, 0x00, 0x6e, 0x05, 0x33, 0xfe, 0x1c}};
		const GUID kIidSource = {0x3c067f9f, 0x5388, 0x4772, {0x8b, 0x48, 0x79, 0xf7, 0xef, 0x1a, 0xb3, 0x7c}};
		const GUID kIidTitle = {0xf5f2b923, 0x953e, 0x4042, {0x9f, 0x95, 0xf3, 0xa1, 0x18, 0xe1, 0xaf, 0xd4}};
		const GUID kIidScript = {0x49511172, 0xcc67, 0x4bca, {0x99, 0x23, 0x13, 0x71, 0x12, 0xf4, 0xc4, 0xcc}};
		const GUID kIidCapture = {0x697e05e9, 0x3d8f, 0x45fa, {0x96, 0xf4, 0x8f, 0xfe, 0x1e, 0xde, 0xda, 0xf5}};

#define NK_WV_UNKNOWN(Interface, iid)                                                                                  \
	ULONG STDMETHODCALLTYPE AddRef() override {                                                                        \
		return static_cast<ULONG>(InterlockedIncrement(&mRef));                                                        \
	}                                                                                                                  \
	ULONG STDMETHODCALLTYPE Release() override {                                                                       \
		const LONG r = InterlockedDecrement(&mRef);                                                                    \
		if (r == 0)                                                                                                    \
			delete this;                                                                                               \
		return static_cast<ULONG>(r);                                                                                  \
	}                                                                                                                  \
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {                                       \
		if (IsEqualGUID(riid, IID_IUnknown) || IsEqualGUID(riid, iid)) {                                               \
			*ppv = static_cast<Interface *>(this);                                                                     \
			AddRef();                                                                                                  \
			return S_OK;                                                                                               \
		}                                                                                                              \
		*ppv = nullptr;                                                                                                \
		return E_NOINTERFACE;                                                                                          \
	}

		using ImplT = NkWebView::Impl;

		class NkControllerCallback final : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler {
			public:
				explicit NkControllerCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkControllerCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, kIidController)
				HRESULT STDMETHODCALLTYPE Invoke(HRESULT code, ICoreWebView2Controller *c) override;

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkEnvironmentCallback final : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler {
			public:
				explicit NkEnvironmentCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkEnvironmentCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, kIidEnvironment)

				HRESULT STDMETHODCALLTYPE Invoke(HRESULT code, ICoreWebView2Environment *e) override {
					if (!mI->alive)
						return S_OK;
					if (FAILED(code) || !e) {
						mI->state = NkWebView::State::NK_State_Failed;
						mI->reason = NkString("Le runtime WebView2 n'a pas pu demarrer (environnement refuse)");
						return S_OK;
					}
					mI->env = e;
					NkControllerCallback *h = new NkControllerCallback(mI);
					const HRESULT hr = e->CreateCoreWebView2Controller(mI->parent, h);
					h->Release();
					if (FAILED(hr)) {
						mI->state = NkWebView::State::NK_State_Failed;
						mI->reason = NkString("La vue WebView2 n'a pas pu etre creee");
					}
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkNavigationCallback final : public ICoreWebView2NavigationCompletedEventHandler {
			public:
				explicit NkNavigationCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkNavigationCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2NavigationCompletedEventHandler, kIidNavigation)

				HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *,
												 ICoreWebView2NavigationCompletedEventArgs *a) override {
					if (!mI->alive)
						return S_OK;
					BOOL ok = FALSE;
					if (a)
						a->get_IsSuccess(&ok);
					mI->load = true;
					mI->error = (ok == FALSE);
					++mI->navigationCount;
					mI->Uppercase();
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkSourceCallback final : public ICoreWebView2SourceChangedEventHandler {
			public:
				explicit NkSourceCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkSourceCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2SourceChangedEventHandler, kIidSource)

				HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *, ICoreWebView2SourceChangedEventArgs *) override {
					if (mI->alive)
						mI->Uppercase();
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkTitleCallback final : public ICoreWebView2DocumentTitleChangedEventHandler {
			public:
				explicit NkTitleCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkTitleCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2DocumentTitleChangedEventHandler, kIidTitle)

				HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *v, IUnknown *) override {
					if (!mI->alive || !v)
						return S_OK;
					LPWSTR t = nullptr;
					if (SUCCEEDED(v->get_DocumentTitle(&t)) && t) {
						mI->title = ToLocal(t);
						CoTaskMemFree(t);
					}
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkScriptCallback final : public ICoreWebView2ExecuteScriptCompletedHandler {
			public:
				explicit NkScriptCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkScriptCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2ExecuteScriptCompletedHandler, kIidScript)

				HRESULT STDMETHODCALLTYPE Invoke(HRESULT code, LPCWSTR json) override {
					if (!mI->alive || FAILED(code) || !json)
						return S_OK;
					NkString s = ToLocal(json); // le resultat est du JSON : « "titre" »
					if (s.Length() >= 2 && s.CStr()[0] == '"' && s.CStr()[s.Length() - 1] == '"')
						s = s.SubStr(1, s.Length() - 2);
					mI->title = s;
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		class NkCaptureCallback final : public ICoreWebView2CapturePreviewCompletedHandler {
			public:
				explicit NkCaptureCallback(ImplT *i) : mI(i) {
					mI->AddRef();
				}

				~NkCaptureCallback() {
					mI->Release();
				}
				NK_WV_UNKNOWN(ICoreWebView2CapturePreviewCompletedHandler, kIidCapture)

				HRESULT STDMETHODCALLTYPE Invoke(HRESULT code) override {
					mI->captureCode = (long)code;
					if (mI->alive && SUCCEEDED(code) && mI->stream) {
						LARGE_INTEGER zero = {};
						mI->stream->Seek(zero, STREAM_SEEK_SET, nullptr);
						const NkVector<wchar_t> path = ToWide(mI->capturePath);
						HANDLE f = CreateFileW(path.Data(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
											   FILE_ATTRIBUTE_NORMAL, nullptr);
						if (f != INVALID_HANDLE_VALUE) {
							char buffer[8192];
							ULONG read = 0;
							while (SUCCEEDED(mI->stream->Read(buffer, sizeof(buffer), &read)) && read > 0) {
								DWORD written = 0;
								WriteFile(f, buffer, read, &written, nullptr);
							}
							CloseHandle(f);
							mI->captureDone = true;
						}
					}
					if (mI->alive)
						mI->stream.Reset();
					return S_OK;
				}

			private:
				LONG mRef = 1;
				ImplT *mI;
		};

		HRESULT STDMETHODCALLTYPE NkControllerCallback::Invoke(HRESULT code, ICoreWebView2Controller *c) {
			if (!mI->alive)
				return S_OK;
			if (FAILED(code) || !c) {
				mI->state = NkWebView::State::NK_State_Failed;
				mI->reason = NkString("La vue WebView2 n'a pas pu etre creee (controleur refuse)");
				return S_OK;
			}
			mI->controller = c;
			c->get_CoreWebView2(&mI->view);
			mI->Apply();
			if (mI->view) {
				NkNavigationCallback *n = new NkNavigationCallback(mI);
				mI->view->add_NavigationCompleted(n, &mI->tokenNav);
				n->Release();
				NkSourceCallback *s = new NkSourceCallback(mI);
				mI->view->add_SourceChanged(s, &mI->tokenSource);
				s->Release();
				NkTitleCallback *t = new NkTitleCallback(mI);
				mI->view->add_DocumentTitleChanged(t, &mI->tokenTitle);
				t->Release();
			}
			mI->state = NkWebView::State::NK_State_Ready;
			if (!mI->pendingUrl.Empty() && mI->view) {
				const NkVector<wchar_t> u = ToWide(mI->pendingUrl);
				mI->load = false;
				mI->view->Navigate(u.Data());
				mI->pendingUrl = NkString();
			}
			return S_OK;
		}

	} // namespace

	// ── l'interface ─────────────────────────────────────────────────────────────────
	NkWebView::NkWebView() : mImpl(new Impl()) {
	}

	NkWebView::~NkWebView() {
		Close();
		if (mImpl) {
			mImpl->Release();
			mImpl = nullptr;
		}
	}

	bool NkWebView::Available(NkString &reason) {
		NkString m;
		HMODULE h = LoadLoader(m);
		if (!h) {
			reason = m;
			return false;
		}
		FnVersion fn = reinterpret_cast<FnVersion>(GetProcAddress(h, "GetAvailableCoreWebView2BrowserVersionString"));
		bool ok = false;
		if (fn) {
			LPWSTR v = nullptr;
			if (SUCCEEDED(fn(nullptr, &v)) && v) {
				ok = true;
				CoTaskMemFree(v);
			}
		}
		FreeLibrary(h);
		if (!ok)
			reason = NkString("Le runtime WebView2 d'Edge n'est pas installe (Evergreen)");
		return ok;
	}

	NkWebView *NkWebView::Create(NkWindow &window, int32 x, int32 y, int32 w, int32 h, const NkString &folderData,
								 NkString &reason) {
		NkString m;
		HMODULE loader = LoadLoader(m);
		if (!loader) {
			reason = m;
			return nullptr;
		}
		FnCreateEnv create =
			reinterpret_cast<FnCreateEnv>(GetProcAddress(loader, "CreateCoreWebView2EnvironmentWithOptions"));
		HWND parent = static_cast<HWND>(window.NativeWindowHandle());
		if (!create || !parent) {
			FreeLibrary(loader);
			reason = NkString("WebView2Loader.dll ne porte pas CreateCoreWebView2EnvironmentWithOptions, ou la fenetre "
							  "n'a pas de poignee");
			return nullptr;
		}
		NkWebView *v = new NkWebView();
		v->mImpl->parent = parent;
		v->mImpl->loader = loader;
		v->mImpl->bounds = {x, y, x + w, y + h};
		const NkVector<wchar_t> folder = ToWide(folderData);
		if (folder.Size() > 1)
			CreateDirectoryW(folder.Data(), nullptr);
		NkEnvironmentCallback *r = new NkEnvironmentCallback(v->mImpl);
		const HRESULT hr = create(nullptr, folder.Size() > 1 ? folder.Data() : nullptr, nullptr, r);
		r->Release();
		if (FAILED(hr)) {
			reason = NkString("Le runtime WebView2 d'Edge est absent ou refuse de demarrer");
			delete v;
			return nullptr;
		}
		return v;
	}

	NkWebView::State NkWebView::GetState() const {
		return mImpl->state;
	}

	const NkString &NkWebView::Reason() const {
		return mImpl->reason;
	}

	const NkString &NkWebView::Address() const {
		return mImpl->address;
	}

	const NkString &NkWebView::Title() const {
		return mImpl->title;
	}

	bool NkWebView::CanGoBack() const {
		return mImpl->back;
	}

	bool NkWebView::CanGoForward() const {
		return mImpl->forward;
	}

	bool NkWebView::Loaded() const {
		return mImpl->load;
	}

	bool NkWebView::OnError() const {
		return mImpl->error;
	}

	int32 NkWebView::NavigationCount() const {
		return mImpl->navigationCount;
	}

	bool NkWebView::IsVisible() const {
		return mImpl->visible;
	}

	long NkWebView::CaptureCode() const {
		return mImpl->captureCode;
	}

	bool NkWebView::CaptureDone() const {
		return mImpl->captureDone;
	}

	void NkWebView::Navigate(const NkString &url) {
		mImpl->address = url;
		mImpl->load = false;
		mImpl->error = false;
		if (mImpl->view) {
			const NkVector<wchar_t> u = ToWide(url);
			mImpl->view->Navigate(u.Data());
		} else
			mImpl->pendingUrl = url;
	}

	void NkWebView::Reload() {
		if (mImpl->view) {
			mImpl->load = false;
			mImpl->view->Reload();
		}
	}

	void NkWebView::Previous() {
		if (mImpl->view && mImpl->back)
			mImpl->view->GoBack();
	}

	void NkWebView::Next() {
		if (mImpl->view && mImpl->forward)
			mImpl->view->GoForward();
	}

	void NkWebView::Position(int32 x, int32 y, int32 w, int32 h) {
		mImpl->bounds = {x, y, x + w, y + h};
		mImpl->Apply();
	}

	void NkWebView::Show(bool visible) {
		mImpl->visible = visible;
		mImpl->Apply();
	}

	void NkWebView::RequestTitle() {
		if (!mImpl->view)
			return;
		NkScriptCallback *s = new NkScriptCallback(mImpl);
		mImpl->view->ExecuteScript(L"document.title", s);
		s->Release();
	}

	bool NkWebView::CapturePng(const NkString &path) {
		if (!mImpl->view)
			return false;
		mImpl->capturePath = path;
		mImpl->captureDone = false;
		IStream *stream = SHCreateMemStream(nullptr, 0);
		if (!stream)
			return false;
		mImpl->stream.Attach(stream);
		NkCaptureCallback *c = new NkCaptureCallback(mImpl);
		const HRESULT hr = mImpl->view->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, stream, c);
		c->Release();
		return SUCCEEDED(hr);
	}

	void NkWebView::Close() {
		if (!mImpl || !mImpl->alive)
			return;
		mImpl->alive = false; // plus aucun rappel ne touche cette vue
		if (mImpl->view) {
			mImpl->view->remove_NavigationCompleted(mImpl->tokenNav);
			mImpl->view->remove_SourceChanged(mImpl->tokenSource);
			mImpl->view->remove_DocumentTitleChanged(mImpl->tokenTitle);
		}
		if (mImpl->controller)
			mImpl->controller->Close();
		mImpl->view.Reset();
		mImpl->controller.Reset();
		mImpl->env.Reset();
		mImpl->stream.Reset();
		// le chargeur reste charge : le runtime peut avoir encore des fils a terminer ; il part avec le processus
		mImpl->loader = nullptr;
	}

} // namespace nkentseu

#endif // desktop Win32
