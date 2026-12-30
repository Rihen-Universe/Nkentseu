// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#include "NkDialogs.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKPlatform/NkPlatformDetect.h"

#include <cstdio>  // la boite refusee s'ecrit sur la sortie standard
#include <cstdlib> // std::getenv : NK_FENETRE_CACHEE

// ---------------------------------------------------------------------------
// ImplÃ©mentations spÃ©cifiques aux plateformes
// ---------------------------------------------------------------------------

// Inclusions nÃ©cessaires selon la plateforme
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) &&                                           \
	!defined(NKENTSEU_PLATFORM_XBOX) // Windows classique
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <cstring>
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#elif defined(NKENTSEU_PLATFORM_UWP) || defined(NKENTSEU_PLATFORM_XBOX)
// UWP et Xbox n'ont pas de dialogues Win32 classiques ; on utilisera des stubs
#elif defined(NKENTSEU_PLATFORM_MACOS)									  // macOS
// Pour macOS, on utilisera des commandes via osascript
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB) // Linux
// Pour Linux, on utilisera Zenity (outil GTK en ligne de commande)

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
// HarmonyOS : les dialogues système passent par ArkTS (showDialog, picker).
// Il n'existe pas d'API NDK C++ directe pour les file pickers ou color pickers.
//
// Pour afficher un dialog depuis C++ sur HarmonyOS, il faut :
//   1. Exposer une fonction N-API : nkNative.showDialog({type, message, title})
//   2. Côté ArkTS : promptAction.showDialog() ou picker.DocumentSelectOptions()
//   3. Le résultat revient via un callback N-API asynchrone
//
// Voir la documentation officielle :
//   developer.huawei.com → ArkTS APIs → @ohos.promptAction (showDialog)
//   developer.huawei.com → ArkTS APIs → @ohos.file.picker (DocumentSelectOptions)
//   gitee.com/openharmony/docs → application-dev/reference/apis-basic-services-kit
//
// Les stubs ci-dessous retournent des résultats vides.
// Pour une implémentation complète, utiliser NkHarmonyBridge.ts comme
// intermédiaire : C++ → N-API → ArkTS picker/dialog → callback → C++.

#elif defined(NKENTSEU_PLATFORM_ANDROID) || defined(NKENTSEU_PLATFORM_IOS) || defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
// Plateformes mobiles/Web : stubs
#endif

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	// ===========================================================================
	// (07/10/2026) FENETRE CACHEE = AUCUNE BOITE DU SYSTEME (voir NkDialogs.h)
	// ===========================================================================
	namespace {
		bool gNkBlockedDialogs = false;
		uint32 gNkRefusedDialogs = 0;

		/// Vrai = la boite est REFUSEE : on ecrit laquelle, on ne montre rien.
		/// C'est la PREMIERE ligne de chaque fonction qui ouvre une boite.
		bool NkDialogRefused(const char *what, const NkString &title, const char *message = nullptr) {
			if (!NkDialogs::Blocked())
				return false;
			++gNkRefusedDialogs;
			std::printf("[dialogues] BOITE DU SYSTEME REFUSEE (fenetre cachee) : %s \"%s\"%s%s\n", what, title.CStr(),
						message ? " : " : "", message ? message : "");
			std::fflush(stdout);
			return true;
		}
	} // namespace

	bool NkDialogs::Blocked() {
		if (gNkBlockedDialogs)
			return true;
		// la meme lecture que la coquille du kit (NkFenetreCacheeDemandee)
		const char *hidden = std::getenv("NK_FENETRE_CACHEE");
		return hidden && hidden[0] && hidden[0] != '0';
	}

	void NkDialogs::SetBlocked(bool blocked) {
		gNkBlockedDialogs = blocked;
	}

	uint32 NkDialogs::RefusedCount() {
		return gNkRefusedDialogs;
	}

// ===========================================================================
// Windows (Win32)
// ===========================================================================
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

	// Fonction utilitaire pour convertir un filtre utilisateur (ex: "*.png;*.jpg")
	// en chaÃ®ne pour OPENFILENAME (double null-terminated avec des paires description|pattern)
	static NkString Win32PrepareFilter(const NkString &userFilter) {
		// ⚠️ (2026-09-30, UnkenyEditor lot 1) LES ZEROS SONT POSES UN PAR UN.
		//    L'ancien corps ecrivait `result += ")\0"` : un litteral C s'arrete au
		//    premier zero, le separateur n'etait jamais ecrit, et OPENFILENAME
		//    recevait une description SANS motif -- un selecteur qui ne montrait
		//    rien des qu'on passait un vrai filtre (NKCraft s'en gardait en
		//    passant « *.* », cf. NkModelerWelcome.h). Meme defaut pour le cas
		//    « *.* » : `return "All Files\0*.*\0"` ne gardait que « All Files ».
		//    Append(char) garde les zeros (la longueur compte, pas strlen).
		//    Forme rendue : « description \0 motif \0 » + le zero final de la
		//    chaine = la double terminaison attendue. Les « ; » du motif restent :
		//    OPENFILENAME les accepte dans UN motif (« *.png;*.jpg »).
		const bool all = userFilter.Empty() || userFilter == "*.*";
		NkString result;
		result.Reserve(userFilter.Size() * 2u + 32u);
		const char *description = all ? "Tous les fichiers (*.*)" : "Fichiers (";
		for (const char *c = description; *c != '\0'; ++c)
			result.Append(*c);
		if (!all) {
			for (usize k = 0; k < userFilter.Size(); ++k)
				result.Append(userFilter[k]);
			result.Append(')');
		}
		result.Append('\0');
		const char *pattern = all ? "*.*" : userFilter.CStr();
		for (const char *c = pattern; *c != '\0'; ++c)
			result.Append(*c);
		result.Append('\0');
		return result;
	}

	NkDialogResult NkDialogs::OpenFileDialog(const NkString &filter, const NkString &title) {
		if (NkDialogRefused("OpenFileDialog", title))
			return NkDialogResult{};
		char buf[MAX_PATH] = {};
		OPENFILENAMEA ofn = {};
		ofn.lStructSize = sizeof(ofn);
		NkString winFilter = Win32PrepareFilter(filter);
		ofn.lpstrFilter = winFilter.CStr();
		ofn.lpstrFile = buf;
		ofn.nMaxFile = MAX_PATH;
		ofn.lpstrTitle = title.Empty() ? nullptr : title.CStr();
		ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

		NkDialogResult r;
		r.confirmed = (GetOpenFileNameA(&ofn) == TRUE);
		r.path = buf;
		return r;
	}

	NkDialogResult NkDialogs::OpenFolderDialog(const NkString &title) {
		if (NkDialogRefused("OpenFolderDialog", title))
			return NkDialogResult{};
		NkDialogResult r;
		char path[MAX_PATH] = {};
		const HRESULT hrInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
		BROWSEINFOA bi = {};
		bi.lpszTitle = title.Empty() ? "Selectionner un dossier" : title.CStr();
		bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_EDITBOX;
		LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
		if (pidl) {
			if (SHGetPathFromIDListA(pidl, path)) {
				r.confirmed = true;
				r.path = path;
			}
			CoTaskMemFree(pidl);
		}
		if (SUCCEEDED(hrInit))
			CoUninitialize();
		return r;
	}

	NkDialogResult NkDialogs::SaveFileDialog(const NkString &defaultExt, const NkString &title,
											 const NkString &initialDir) {
		if (NkDialogRefused("SaveFileDialog", title))
			return NkDialogResult{};
		char buf[MAX_PATH] = {};
		OPENFILENAMEA ofn = {};
		ofn.lStructSize = sizeof(ofn);
		ofn.lpstrFile = buf;
		ofn.nMaxFile = MAX_PATH;
		ofn.lpstrTitle = title.Empty() ? nullptr : title.CStr();
		ofn.lpstrDefExt = defaultExt.Empty() ? nullptr : defaultExt.CStr();
		ofn.lpstrInitialDir = initialDir.Empty() ? nullptr : initialDir.CStr();
		ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;

		NkDialogResult r;
		r.confirmed = (GetSaveFileNameA(&ofn) == TRUE);
		r.path = buf;
		return r;
	}

	void NkDialogs::OpenMessageBox(const NkString &message, const NkString &title, int type) {
		if (NkDialogRefused("OpenMessageBox", title, message.CStr()))
			return;
		UINT flags = MB_OK;
		switch (type) {
			case 1:
				flags |= MB_ICONWARNING;
				break;
			case 2:
				flags |= MB_ICONERROR;
				break;
			default:
				flags |= MB_ICONINFORMATION;
				break;
		}
		MessageBoxA(nullptr, message.CStr(), title.Empty() ? nullptr : title.CStr(), flags);
	}

	NkDialogResult NkDialogs::ColorPicker(uint32 initial) {
		if (NkDialogRefused("ColorPicker", NkString()))
			return NkDialogResult{};
		static COLORREF customColors[16] = {};
		CHOOSECOLORA cc = {};
		cc.lStructSize = sizeof(cc);
		// initial est RGBA, Windows utilise BGR
		cc.rgbResult = RGB((initial >> 16) & 0xFF, (initial >> 8) & 0xFF, initial & 0xFF);
		cc.lpCustColors = customColors;
		cc.Flags = CC_FULLOPEN | CC_RGBINIT;

		NkDialogResult res;
		res.confirmed = (ChooseColorA(&cc) == TRUE);
		COLORREF c = cc.rgbResult;
		res.color = (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c) | 0xFF000000; // RGBA
		return res;
	}

// ===========================================================================
// Linux (via Zenity)
// ===========================================================================
#elif defined(NKENTSEU_WINDOWING_XLIB) || defined(NKENTSEU_WINDOWING_XCB)

	static NkString ExecCommand(const char *cmd) {
		NkString result;
		FILE *pipe = popen(cmd, "r");
		if (!pipe)
			return result;
		char buffer[128];
		while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
			result += buffer;
		}
		pclose(pipe);
		// Enlever le saut de ligne final
		if (!result.Empty() && result.Back() == '\n')
			result.PopBack();
		return result;
	}

	NkDialogResult NkDialogs::OpenFileDialog(const NkString &filter, const NkString &title) {
		if (NkDialogRefused("OpenFileDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		// Construction de la commande zenity
		NkString cmd = "zenity --file-selection --title=\"";
		cmd += title;
		cmd += "\"";
		if (!filter.Empty() && filter != NkString("*.*")) {
			// Zenity accepte --file-filter='Nom *.extension'
			cmd += " --file-filter=\"";
			cmd += filter;
			cmd += "\"";
		}
		NkString path = ExecCommand(cmd.CStr());
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	NkDialogResult NkDialogs::OpenFolderDialog(const NkString &title) {
		if (NkDialogRefused("OpenFolderDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		NkString cmd = "zenity --file-selection --directory --title=\"";
		cmd += title;
		cmd += "\"";
		NkString path = ExecCommand(cmd.CStr());
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	NkDialogResult NkDialogs::SaveFileDialog(const NkString &defaultExt, const NkString &title,
											 const NkString &initialDir) {
		if (NkDialogRefused("SaveFileDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		NkString cmd = "zenity --file-selection --save --confirm-overwrite --title=\"";
		cmd += title;
		cmd += "\"";
		if (!initialDir.Empty()) {
			cmd += " --filename=\"";
			cmd += initialDir;
			cmd += "/\"";
		}
		if (!defaultExt.Empty()) {
			cmd += " --file-filter=\"*.";
			cmd += defaultExt;
			cmd += "\"";
		}
		NkString path = ExecCommand(cmd.CStr());
		// Zenity rend EXACTEMENT ce que l'utilisateur a tapé : contrairement à
		// GetSaveFileNameA, qui applique `lpstrDefExt`, il n'ajoute jamais
		// l'extension par défaut. La même application enregistrait donc
		// « croquis.nkref » sous Windows et « croquis » sous Linux ; le fichier
		// Linux devenait ensuite invisible au dialogue d'ouverture, filtré sur
		// « *.nkref », et l'utilisateur en concluait que l'enregistrement ne
		// marchait pas. Le paramètre s'appelle `defaultExt` : on le tient.
		if (!path.Empty() && !defaultExt.Empty()) {
			const char *s = path.CStr();
			const char *base = s;
			for (const char *c = s; *c; ++c)
				if (*c == '/')
					base = c + 1;
			bool hasExtension = false;
			for (const char *c = base; *c; ++c)
				if (*c == '.')
					hasExtension = true;
			// Un point dans le NOM suffit : on n'impose rien à qui a choisi son
			// extension, on complète seulement qui n'en a mis aucune.
			if (!hasExtension) {
				path += ".";
				path += defaultExt;
			}
		}
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	void NkDialogs::OpenMessageBox(const NkString &message, const NkString &title, int type) {
		if (NkDialogRefused("OpenMessageBox", title, message.CStr()))
			return;
		NkString cmd = "zenity --";
		switch (type) {
			case 1:
				cmd += "warning";
				break;
			case 2:
				cmd += "error";
				break;
			default:
				cmd += "info";
				break;
		}
		cmd += " --text=\"";
		cmd += message;
		cmd += "\" --title=\"";
		cmd += title;
		cmd += "\"";
		system(cmd.CStr());
	}

	NkDialogResult NkDialogs::ColorPicker(uint32 initial) {
		if (NkDialogRefused("ColorPicker", NkString()))
			return NkDialogResult{};
		NkDialogResult res;
		// Convertir initial en #RRGGBB pour zenity
		char hex[8];
		nkentseu::NkSnprintf(hex, sizeof(hex), "#%02X%02X%02X", (initial >> 16) & 0xFF, (initial >> 8) & 0xFF,
							 initial & 0xFF);
		NkString cmd = "zenity --color-selection --color=";
		cmd += hex;
		NkString output = ExecCommand(cmd.CStr());
		// Le format de sortie est gÃ©nÃ©ralement #RRGGBB
		if (output.Empty() || output[0] != '#') {
			res.confirmed = false;
		} else {
			res.confirmed = true;
			unsigned int r, g, b;
			if (sscanf(output.CStr(), "#%02x%02x%02x", &r, &g, &b) == 3) {
				res.color = (r << 24) | (g << 16) | (b << 8) | 0xFF;
			}
		}
		return res;
	}

// ===========================================================================
// macOS (via osascript)
// ===========================================================================
#elif defined(NKENTSEU_PLATFORM_MACOS)

	static NkString ExecCommand(const char *cmd) {
		NkString result;
		FILE *pipe = popen(cmd, "r");
		if (!pipe)
			return result;
		char buffer[128];
		while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
			result += buffer;
		}
		pclose(pipe);
		if (!result.Empty() && result.Back() == '\n')
			result.PopBack();
		return result;
	}

	// Pour les dialogues de fichiers, on utilise osascript (AppleScript)
	NkDialogResult NkDialogs::OpenFileDialog(const NkString &filter, const NkString &title) {
		if (NkDialogRefused("OpenFileDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		// Construction d'un script AppleScript pour choisir un fichier
		NkString script = "osascript -e 'POSIX path of (choose file with prompt \"" + title + "\"";
		if (!filter.Empty() && filter != "*.*") {
			// Transformer le filtre "*.png;*.jpg" en liste pour AppleScript
			// AppleScript attend des types comme {"png","jpg"}
			// Découpe MANUELLE sur ';' : NkString n'a ni find/substr/erase (API
			// std retirée au passage zero-STL) — ce bloc n'avait jamais été
			// compilé, la première CI macOS (2026-08-11) l'a révélé.
			script += " of type {";
			const char *s = filter.CStr();
			const usize n = filter.Size();
			bool first = true;
			usize start = 0;
			for (usize i = 0; i <= n; ++i) {
				if (i == n || s[i] == ';') {
					usize b = start, e = i;
					if (e > b + 1 && s[b] == '*' && s[b + 1] == '.')
						b += 2; // enlever le "*."
					if (e > b) {
						if (!first)
							script += ",";
						script += "\"";
						for (usize k = b; k < e; ++k) {
							const char one[2] = {s[k], '\0'};
							script += one;
						}
						script += "\"";
						first = false;
					}
					start = i + 1;
				}
			}
			script += "}";
		}
		script += ")'";
		NkString path = ExecCommand(script.CStr());
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	NkDialogResult NkDialogs::OpenFolderDialog(const NkString &title) {
		if (NkDialogRefused("OpenFolderDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		NkString script = "osascript -e 'POSIX path of (choose folder with prompt \"" + title + "\")'";
		NkString path = ExecCommand(script.CStr());
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	NkDialogResult NkDialogs::SaveFileDialog(const NkString &defaultExt, const NkString &title,
											 const NkString &initialDir) {
		if (NkDialogRefused("SaveFileDialog", title))
			return NkDialogResult{};
		NkDialogResult res;
		NkString script = "osascript -e 'POSIX path of (choose file name with prompt \"" + title + "\"";
		if (!initialDir.Empty()) {
			script += " default location POSIX file \"" + initialDir + "\"";
		}
		if (!defaultExt.Empty()) {
			script += " default name \"untitled." + defaultExt + "\"";
		}
		script += ")'";
		NkString path = ExecCommand(script.CStr());
		res.confirmed = !path.Empty();
		res.path = path;
		return res;
	}

	void NkDialogs::OpenMessageBox(const NkString &message, const NkString &title, int type) {
		if (NkDialogRefused("OpenMessageBox", title, message.CStr()))
			return;
		NkString script = "osascript -e 'display dialog \"" + message + "\" with title \"" + title + "\"";
		switch (type) {
			case 1:
				script += " with icon caution";
				break;
			case 2:
				script += " with icon stop";
				break;
			default:
				script += " with icon note";
				break;
		}
		script += "'";
		system(script.CStr());
	}

	NkDialogResult NkDialogs::ColorPicker(uint32 initial) {
		if (NkDialogRefused("ColorPicker", NkString()))
			return NkDialogResult{};
		// Pas de color picker simple en ligne de commande sur macOS, on peut utiliser un script plus complexe.
		// Pour simplifier, on renvoie un stub.
		(void)initial;
		return {};
	}

// ===========================================================================
// HarmonyOS — stubs (dialogues via ArkTS N-API)
// ===========================================================================
// Les dialogues système HarmonyOS utilisent l'API ArkTS promptAction /
// picker. Il n'existe pas d'équivalent NDK C++ direct.
//
// Pour implémenter, exposer des fonctions N-API depuis NkHarmonyOS.h :
//
//   // Côté C++ (N-API)
//   static napi_value NkShowMessageBox(napi_env env, napi_callback_info info) {
//       // Appeler ArkTS via napi_call_function sur un callback stocké
//   }
//
//   // Côté ArkTS (NkHarmonyBridge.ts)
//   import promptAction from '@ohos.promptAction';
//   nkNative.showMessageBox = async (msg, title, type) => {
//       await promptAction.showDialog({
//           title: title, message: msg,
//           buttons: [{ text: 'OK', color: '#000000' }]
//       });
//   };
//
//   // Pour les file pickers :
//   import picker from '@ohos.file.picker';
//   const docPicker = new picker.DocumentSelectOptions();
//   docPicker.selectMode = picker.DocumentSelectMode.FILE;
//   new picker.DocumentViewPicker().select(docPicker).then(result => {
//       nkNative.onFileSelected?.(result[0]); // callback vers C++
//   });
//
// Documentation officielle :
//   https://developer.huawei.com/consumer/en/doc/harmonyos-references/js-apis-promptaction
//   https://developer.huawei.com/consumer/en/doc/harmonyos-references/js-apis-file-picker
//   https://gitee.com/openharmony/docs/tree/master/zh-cn/application-dev/reference/apis-basic-services-kit
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)

	NkDialogResult NkDialogs::OpenFileDialog(const NkString &, const NkString &) {
		// Non implémenté : utiliser NkHarmonyBridge.ts + @ohos.file.picker
		return {};
	}

	NkDialogResult NkDialogs::SaveFileDialog(const NkString &, const NkString &, const NkString &) {
		// Non implémenté : utiliser NkHarmonyBridge.ts + @ohos.file.picker
		return {};
	}

	NkDialogResult NkDialogs::OpenFolderDialog(const NkString &) {
		// Non implémenté : utiliser NkHarmonyBridge.ts + @ohos.file.picker
		return {};
	}

	void NkDialogs::OpenMessageBox(const NkString &, const NkString &, int) {
		// Non implémenté : utiliser NkHarmonyBridge.ts + @ohos.promptAction
	}

	NkDialogResult NkDialogs::ColorPicker(uint32) {
		// Non implémenté : pas d'équivalent système HarmonyOS
		return {};
	}

// ===========================================================================
// Autres plateformes (UWP, Xbox, Android, iOS, WASM) : stubs
// ===========================================================================
#else

	NkDialogResult NkDialogs::OpenFileDialog(const NkString &, const NkString &) {
		return {};
	}

	NkDialogResult NkDialogs::SaveFileDialog(const NkString &, const NkString &, const NkString &) {
		return {};
	}

	NkDialogResult NkDialogs::OpenFolderDialog(const NkString &) {
		return {};
	}

// iOS : OpenMessageBox est implemente en UIKit dans NkDialogs_iOS.mm.
#if !defined(NKENTSEU_PLATFORM_IOS)
	void NkDialogs::OpenMessageBox(const NkString &, const NkString &, int) {
	}
#endif
	NkDialogResult NkDialogs::ColorPicker(uint32) {
		return {};
	}

#endif

// ===========================================================================
// Variantes ASYNCHRONES — implementation generique (desktop + stubs).
// Sur iOS elles sont implementees en UIKit (NkDialogs_iOS.mm) ; ailleurs on
// enveloppe l'API synchrone et on invoque le callback immediatement.
// ===========================================================================
#if !defined(NKENTSEU_PLATFORM_IOS)
	void NkDialogs::OpenFileDialogAsync(const Callback &cb, const NkString &filter, const NkString &title) {
		NkDialogResult r = OpenFileDialog(filter, title);
		if (cb)
			cb(r);
	}

	void NkDialogs::SaveFileDialogAsync(const Callback &cb, const NkString &defaultExt, const NkString &title) {
		NkDialogResult r = SaveFileDialog(defaultExt, title);
		if (cb)
			cb(r);
	}

	void NkDialogs::OpenFolderDialogAsync(const Callback &cb, const NkString &title) {
		NkDialogResult r = OpenFolderDialog(title);
		if (cb)
			cb(r);
	}
#endif

} // namespace nkentseu