// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWindowFiles.cpp — Fichiers du presse-papiers et glisser vers l'exterieur : REPLI des plateformes sans dorsal dedie.
//   Win32 desktop : Platform/Win32/NkWin32Files.cpp (CF_HDROP, DoDragDrop). Ici, une liste INTERNE a l'application
//   (copier / couper / coller de fichiers dans l'application) ; le glisser vers l'exterieur n'existe pas (rend faux,
//   l'appelant le dit).
// =============================================================================
#include "NKWindow/Core/NkWindow.h"

#if !(defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX))

namespace nkentseu {

	namespace {
		struct NkFileList {
				NkVector<NkString> paths;
				bool cut = false;
		};

		NkFileList &List() {
			static NkFileList l;
			return l;
		}
	} // namespace

	bool NkWindow::SetClipboardFiles(const NkVector<NkString> &paths, bool cut) {
		List().paths = paths;
		List().cut = cut;
		SetClipboardText(NkString("")); // un seul presse-papiers : poser des fichiers remplace le texte
		return !paths.Empty();
	}

	bool NkWindow::GetClipboardFiles(NkVector<NkString> &paths, bool &cut) const {
		paths = List().paths;
		cut = List().cut;
		return !paths.Empty();
	}

	bool NkWindow::BeginFileDrag(const NkVector<NkString> &, bool, int32 &effect) {
		effect = 0;
		return false;
	}

	void NkWindow::SetMaxButtonRect(int32, int32, int32, int32) {
	}

	int32 NkWindow::NativeHitTest(int32, int32) const {
		return 1;
	}

	void *NkWindow::NativeWindowHandle() const {
		return nullptr;
	}

	void NkWindow::NativeMouse(NkBenchMouse, int32, int32) {
	}

	int32 NkWindow::NativeFrameHeight() const {
		return 0;
	}

} // namespace nkentseu

#endif
