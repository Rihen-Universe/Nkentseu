/**
 * @file NkWin32DropTarget.h
 * @brief Cible de glisser-déposer OLE (IDropTarget) pour Win32 : fichiers et texte.
 * @details Point 6 appliqué :
 *            OleInitialize / OleUninitialize sont retirés de cette classe.
 *            Ils sont désormais gérés une seule fois par NkSystem::Initialise()
 *            et NkSystem::Close(), avant/après toute création de fenêtre.
 *
 *            Le constructeur appelle uniquement RegisterDragDrop.
 *            Le destructeur appelle uniquement RevokeDragDrop.
 *
 *          Usage :
 *            // NkSystem::Initialise() a déjà appelé OleInitialize
 *            auto* dt = new NkWin32DropTarget(hwnd);
 *            dt->SetDropFileCallback(...);
 *            // ...
 *            // NkSystem::Close() appellera OleUninitialize
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWIN32DROPTARGET_H__
#define __NKENTSEU_NKWINDOW_NKWIN32DROPTARGET_H__

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <ole2.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <functional>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")

#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/String/NkWString.h"
#include "NKEvent/NkDropEvent.h"

namespace nkentseu {

	/**
	 * @class NkWin32DropTarget
	 * @brief Cible de glisser-déposer OLE d'une fenêtre Win32 : rend les fichiers et le texte déposés par des rappels.
	 * Le constructeur enregistre la fenêtre (RegisterDragDrop), le destructeur la retire (RevokeDragDrop) ; l'objet
	 * compte ses références à la façon COM (départ à 1).
	 * @note OLE doit déjà être initialisé sur le fil de la fenêtre : NkWESystem::Initialise appelle OleInitialize,
	 *       cette classe ne le fait pas. Le résultat de RegisterDragDrop est ignoré.
	 */
	class NkWin32DropTarget : public IDropTarget {
		public:
			/**
			 * @typedef DropFileCallback
			 * @brief Rappel appelé quand des fichiers sont déposés sur la fenêtre.
			 */
			using DropFileCallback = NkFunction<void(const NkDropFileEvent &)>;
			/**
			 * @typedef DropTextCallback
			 * @brief Rappel appelé quand du texte est déposé sur la fenêtre.
			 */
			using DropTextCallback = NkFunction<void(const NkDropTextEvent &)>;
			/**
			 * @typedef DropEnterCallback
			 * @brief Rappel appelé quand un glisser entre dans la fenêtre.
			 */
			using DropEnterCallback = NkFunction<void(const NkDropEnterEvent &)>;
			/**
			 * @typedef DropLeaveCallback
			 * @brief Rappel appelé quand un glisser quitte la fenêtre.
			 */
			using DropLeaveCallback = NkFunction<void(const NkDropLeaveEvent &)>;

			/// @brief Point 6 : le constructeur ne touche plus à OLE.
			/// OleInitialize a déjà été appelé par NkSystem::Initialise().
			/// On enregistre simplement la fenêtre comme cible de drag & drop.
			explicit NkWin32DropTarget(HWND hwnd) : mHwnd(hwnd), mRefCount(1) {
				// RegisterDragDrop requiert que OLE soit initialisé sur ce thread.
				// C'est garanti par NkSystem::Initialise() qui appelle OleInitialize
				// avant toute création de DropTarget.
				HRESULT hr = RegisterDragDrop(mHwnd, this);
				// hr == S_OK si tout va bien.
				// hr == DRAGDROP_E_ALREADYREGISTERED si la fenêtre est déjà enregistrée.
				(void)hr;
			}

			/// @brief Point 6 : le destructeur ne touche plus à OLE.
			/// OleUninitialize est appelé par NkSystem::Close().
			~NkWin32DropTarget() {
				RevokeDragDrop(mHwnd);
			}

			// --- Callbacks ---
			/**
			 * @fn SetDropFileCallback
			 * @brief Pose le rappel des dépôts de fichiers.
			 * @param cb Le rappel, déplacé dans la cible.
			 */
			void SetDropFileCallback(DropFileCallback cb) {
				mDropFile = traits::NkMove(cb);
			}

			/**
			 * @fn SetDropTextCallback
			 * @brief Pose le rappel des dépôts de texte.
			 * @param cb Le rappel, déplacé dans la cible.
			 */
			void SetDropTextCallback(DropTextCallback cb) {
				mDropText = traits::NkMove(cb);
			}

			/**
			 * @fn SetDropEnterCallback
			 * @brief Pose le rappel d'entrée d'un glisser.
			 * @param cb Le rappel, déplacé dans la cible.
			 */
			void SetDropEnterCallback(DropEnterCallback cb) {
				mDropEnter = traits::NkMove(cb);
			}

			/**
			 * @fn SetDropLeaveCallback
			 * @brief Pose le rappel de sortie d'un glisser.
			 * @param cb Le rappel, déplacé dans la cible.
			 */
			void SetDropLeaveCallback(DropLeaveCallback cb) {
				mDropLeave = traits::NkMove(cb);
			}

			// =====================================================================
			// IUnknown
			// =====================================================================

			/// @brief Compte une référence de plus (contrat COM).
			/// @return Le nouveau compte.
			ULONG STDMETHODCALLTYPE AddRef() override {
				return ++mRefCount;
			}

			/// @brief Rend une référence (contrat COM).
			/// @return Le nouveau compte.
			ULONG STDMETHODCALLTYPE Release() override {
				ULONG r = --mRefCount;
				if (r == 0)
					delete this;
				return r;
			}

			/// @brief Donne l'interface demandée si la cible la porte (contrat COM).
			/// @param riid Interface demandée.
			/// @param ppv Reçoit le pointeur, ou nullptr.
			/// @return S_OK, ou E_NOINTERFACE.
			HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
				if (riid == IID_IUnknown || riid == IID_IDropTarget) {
					*ppv = static_cast<IDropTarget *>(this);
					AddRef();
					return S_OK;
				}
				*ppv = nullptr;
				return E_NOINTERFACE;
			}

			// =====================================================================
			// IDropTarget
			// =====================================================================

			// (05/11) L'EFFET D'UN DEPOT DE FICHIERS : Ctrl = copier ; Maj = deplacer ; sinon, une source NKCode (le
			// format prive « NKCode.FichiersInterne ») DEPLACE (glisser d'une instance a l'autre = deplacer) et toute
			// autre source COPIE (l'Explorateur Windows : VS Code copie aussi). Toujours borne par ce que la source
			// autorise.
			/**
			 * @fn FormatNk
			 * @brief Le format de presse-papiers privé « NKCode.FichiersInterne », enregistré une seule fois, qui
			 * marque une source NKCode.
			 * @return L'identifiant du format enregistré.
			 */
			static UINT FormatNk() {
				static UINT f = RegisterClipboardFormatW(L"NKCode.FichiersInterne");
				return f;
			}

			/**
			 * @fn FileEffect
			 * @brief L'effet d'un dépôt de fichiers : Ctrl copie, Maj déplace, une source NKCode déplace, toute autre
			 * copie ; toujours borné par ce que la source autorise.
			 * @param pData L'objet de données déposé (nul accepté : alors rien ne marque une source NKCode).
			 * @param keys L'état des touches et boutons (MK_CONTROL, MK_SHIFT).
			 * @param allowed Les effets que la source autorise (DROPEFFECT_*).
			 * @return L'effet retenu : DROPEFFECT_COPY, DROPEFFECT_MOVE ou DROPEFFECT_NONE.
			 */
			static DWORD FileEffect(IDataObject *pData, DWORD keys, DWORD allowed) {
				FORMATETC fmt = {static_cast<CLIPFORMAT>(FormatNk()), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
				const bool deNk = pData && SUCCEEDED(pData->QueryGetData(&fmt));
				DWORD e = DROPEFFECT_COPY;
				if (keys & MK_CONTROL)
					e = DROPEFFECT_COPY;
				else if ((keys & MK_SHIFT) || deNk)
					e = DROPEFFECT_MOVE;
				if (!(allowed & e))
					e = (allowed & DROPEFFECT_COPY)	  ? DROPEFFECT_COPY
						: (allowed & DROPEFFECT_MOVE) ? DROPEFFECT_MOVE
													  : DROPEFFECT_NONE;
				return e;
			}

			/// @brief Un glisser entre dans la fenêtre : appelle le rappel d'entrée et dit si le dépôt est accepté.
			/// @param pData Données glissées.
			/// @param grfKeyState État des touches et des boutons.
			/// @param pt Position à l'écran.
			/// @param pdwEffect Reçoit l'effet accepté.
			/// @return S_OK.
			HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *pData, DWORD grfKeyState, POINTL pt,
												DWORD *pdwEffect) override {
				mData = pData;
				POINT cp = {pt.x, pt.y};
				ScreenToClient(mHwnd, &cp);

				uint32 numFiles = CountFiles(pData);
				bool hasText = HasText(pData);

				NkDropEnterData data{};
				data.x = static_cast<int32>(cp.x);
				data.y = static_cast<int32>(cp.y);
				data.numFiles = numFiles;
				data.hasText = hasText;
				data.hasImage = false;

				NkDropEnterEvent event(data);

				if (mDropEnter)
					mDropEnter(event);

				*pdwEffect = numFiles > 0 ? FileEffect(pData, grfKeyState, *pdwEffect) : DROPEFFECT_COPY;
				return S_OK;
			}

			/// @brief Un glisser survole la fenêtre : confirme l'effet accepté.
			/// @param grfKeyState État des touches et des boutons.
			/// @param pdwEffect Reçoit l'effet accepté.
			/// @return S_OK.
			HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL /*pt*/, DWORD *pdwEffect) override {
				*pdwEffect =
					(mData && CountFiles(mData) > 0) ? FileEffect(mData, grfKeyState, *pdwEffect) : DROPEFFECT_COPY;
				return S_OK;
			}

			/// @brief Le glisser quitte la fenêtre : appelle le rappel de sortie.
			/// @return S_OK.
			HRESULT STDMETHODCALLTYPE DragLeave() override {
				mData = nullptr;
				NkDropLeaveEvent event;
				if (mDropLeave)
					mDropLeave(event);
				return S_OK;
			}

			/// @brief Les données sont déposées : appelle le rappel de dépôt (fichiers ou texte).
			/// @param pData Données déposées.
			/// @param grfKeyState État des touches et des boutons.
			/// @param pt Position à l'écran.
			/// @param pdwEffect Reçoit l'effet appliqué.
			/// @return S_OK.
			HRESULT STDMETHODCALLTYPE Drop(IDataObject *pData, DWORD grfKeyState, POINTL pt,
										   DWORD *pdwEffect) override {
				mData = nullptr;
				const DWORD effectFiles = FileEffect(pData, grfKeyState, *pdwEffect);
				POINT cp = {pt.x, pt.y};
				ScreenToClient(mHwnd, &cp);
				const int32 dropX = static_cast<int32>(cp.x);
				const int32 dropY = static_cast<int32>(cp.y);

				// --- Fichiers ---
				NkVector<NkString> files = ExtractFiles(pData);
				const bool hasFiles = !files.Empty();
				if (!files.Empty() && mDropFile) {
					NkDropFileData data{};
					data.x = dropX;
					data.y = dropY;
					data.paths = traits::NkMove(files);
					data.move = (effectFiles == DROPEFFECT_MOVE);
					NkDropFileEvent event(data);
					mDropFile(event);
				}

				// --- Texte ---
				NkString text = ExtractText(pData);
				if (!text.Empty() && mDropText) {
					NkDropTextData data{};
					data.x = dropX;
					data.y = dropY;
					data.text = traits::NkMove(text);
					data.mimeType = "text/plain";
					NkDropTextEvent event(data);
					mDropText(event);
				}

				*pdwEffect = hasFiles ? effectFiles : DROPEFFECT_COPY;
				return S_OK;
			}

		private:
			IDataObject *mData = nullptr; ///< (05/11) la source en cours de survol (DragEnter -> Drop / DragLeave)
			HWND mHwnd;
			NkAtomic<ULONG> mRefCount;

			DropFileCallback mDropFile;
			DropTextCallback mDropText;
			DropEnterCallback mDropEnter;
			DropLeaveCallback mDropLeave;

			// =====================================================================
			// Helpers extraction
			// =====================================================================

			static uint32 CountFiles(IDataObject *pData) {
				FORMATETC fmt = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
				STGMEDIUM stg = {};
				if (FAILED(pData->GetData(&fmt, &stg)))
					return 0;
				HDROP hDrop = static_cast<HDROP>(GlobalLock(stg.hGlobal));
				uint32 n = hDrop ? DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0) : 0;
				GlobalUnlock(stg.hGlobal);
				ReleaseStgMedium(&stg);
				return n;
			}

			static NkVector<NkString> ExtractFiles(IDataObject *pData) {
				NkVector<NkString> result;
				FORMATETC fmt = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
				STGMEDIUM stg = {};
				if (FAILED(pData->GetData(&fmt, &stg)))
					return result;

				HDROP hDrop = static_cast<HDROP>(GlobalLock(stg.hGlobal));
				if (hDrop) {
					UINT n = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
					for (UINT i = 0; i < n; ++i) {
						UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
						NkWString ws(len + 1, L'\0');
						DragQueryFileW(hDrop, i, ws.Data(), len + 1);
						ws.Resize(len);
						int sz = WideCharToMultiByte(CP_UTF8, 0, ws.CStr(), -1, nullptr, 0, nullptr, nullptr);
						NkString s(sz, '\0');
						WideCharToMultiByte(CP_UTF8, 0, ws.CStr(), -1, s.Data(), sz, nullptr, nullptr);
						if (!s.Empty() && s.Back() == '\0')
							s.PopBack();
						result.PushBack(NkString(s.CStr()));
					}
				}
				GlobalUnlock(stg.hGlobal);
				ReleaseStgMedium(&stg);
				return result;
			}

			static bool HasText(IDataObject *pData) {
				FORMATETC fmt = {CF_UNICODETEXT, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
				STGMEDIUM stg = {};
				if (FAILED(pData->GetData(&fmt, &stg)))
					return false;
				ReleaseStgMedium(&stg);
				return true;
			}

			static NkString ExtractText(IDataObject *pData) {
				FORMATETC fmt = {CF_UNICODETEXT, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
				STGMEDIUM stg = {};
				if (FAILED(pData->GetData(&fmt, &stg)))
					return {};

				const wchar_t *ws = static_cast<const wchar_t *>(GlobalLock(stg.hGlobal));
				NkString result;
				if (ws) {
					int sz = WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
					NkString s(sz, '\0');
					WideCharToMultiByte(CP_UTF8, 0, ws, -1, s.Data(), sz, nullptr, nullptr);
					if (!s.Empty() && s.Back() == '\0')
						s.PopBack();
					result = NkString(s.CStr());
				}
				GlobalUnlock(stg.hGlobal);
				ReleaseStgMedium(&stg);
				return result;
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_PLATFORM_WINDOWS && !NKENTSEU_PLATFORM_UWP && !NKENTSEU_PLATFORM_XBOX

#endif // __NKENTSEU_NKWINDOW_NKWIN32DROPTARGET_H__
