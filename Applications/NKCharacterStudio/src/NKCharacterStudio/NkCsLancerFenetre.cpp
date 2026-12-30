// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsLancerFenetre.cpp
 * @brief Lancer la fenetre du studio depuis l'outil en ligne de commande : voir NkCsLancerFenetre.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/NkCsLancerFenetre.h"
#include "NKCore/Text/NkOutput.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace nkentseu {
	namespace studio {

#if defined(NKENTSEU_PLATFORM_WINDOWS)

		namespace {

			/// Le nom de la fenetre, celui que NKCharacterStudioFenetre.jenga donne a son executable.
			const wchar_t kNomFenetre[] = L"NKCharacterStudioFenetre.exe";

			/// Vrai si la poignee est un fichier ou un tube (sortie redirigee par un script) ; faux pour une console,
			/// une poignee absente ou invalide.
			bool Redirigee(HANDLE h) noexcept {
				if (h == nullptr || h == INVALID_HANDLE_VALUE)
					return false;
				const DWORD t = GetFileType(h);
				return t == FILE_TYPE_DISK || t == FILE_TYPE_PIPE;
			}

		} // namespace

		bool NkCsLancerFenetre(int32 &code) noexcept {
			code = 0;
			// 1. le chemin de la fenetre. Deux places, dans cet ordre : le dossier de l'executable courant (une
			// livraison ou tout est range ensemble), puis le dossier voisin NKCharacterStudioFenetre\ (la sortie de
			// Jenga : chaque projet a son dossier, Build/Bin/<config>/<projet>/). Premiere version : le meme dossier
			// seulement ; le banc L1 etait ROUGE (banc_lanceur2 : l'aide s'affichait, la fenetre est dans le dossier
			// voisin).
			const DWORD cap = 1024u;
			wchar_t chemin[1024];
			const DWORD n = GetModuleFileNameW(nullptr, chemin, cap);
			if (n == 0u || n >= cap)
				return false;
			DWORD fin = n;
			while (fin > 0u && chemin[fin - 1u] != L'\\' && chemin[fin - 1u] != L'/')
				--fin;
			const DWORD dossier = fin; // la longueur du dossier de l'exe, separateur compris
			static const wchar_t kVoisin[] = L"..\\NKCharacterStudioFenetre\\";
			bool trouve = false;
			for (uint32 essai = 0u; essai < 2u && !trouve; ++essai) {
				DWORD o = dossier;
				if (essai == 1u) {
					const DWORD lv = (DWORD)(sizeof(kVoisin) / sizeof(kVoisin[0])) - 1u;
					if (o + lv >= cap)
						return false;
					for (DWORD k = 0u; k < lv; ++k)
						chemin[o++] = kVoisin[k];
				}
				const DWORD lnom = (DWORD)(sizeof(kNomFenetre) / sizeof(kNomFenetre[0])); // zero final compris
				if (o + lnom > cap)
					return false;
				for (DWORD k = 0u; k < lnom; ++k)
					chemin[o + k] = kNomFenetre[k];
				const DWORD attributs = GetFileAttributesW(chemin);
				trouve = attributs != INVALID_FILE_ATTRIBUTES && (attributs & FILE_ATTRIBUTE_DIRECTORY) == 0u;
			}
			if (!trouve)
				return false;

			// 2. la ligne de commande : le chemin entre guillemets (CreateProcessW peut ecrire dans ce tampon)
			wchar_t ligne[1024 + 3];
			DWORD l = 0u;
			ligne[l++] = L'"';
			for (DWORD k = 0u; chemin[k] != 0; ++k)
				ligne[l++] = chemin[k];
			ligne[l++] = L'"';
			ligne[l] = 0;

			// 3. sortie redirigee (un script) : la fenetre ecrit dans la meme sortie, et on l'attend. Console : rien
			// n'est herite (une poignee de console tenue par la fenetre garderait la console ouverte derriere elle).
			STARTUPINFOW si = {};
			si.cb = sizeof(si);
			HANDLE sortie = GetStdHandle(STD_OUTPUT_HANDLE);
			HANDLE erreur = GetStdHandle(STD_ERROR_HANDLE);
			const bool script = Redirigee(sortie);
			if (script) {
				if (!Redirigee(erreur))
					erreur = sortie;
				SetHandleInformation(sortie, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
				SetHandleInformation(erreur, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
				si.dwFlags = STARTF_USESTDHANDLES;
				si.hStdInput = nullptr;
				si.hStdOutput = sortie;
				si.hStdError = erreur;
			}
			NkPrintfOutput("[studio] fenetre lancee : NKCharacterStudioFenetre.exe%s\n",
						   script ? " (sortie redirigee : on attend sa fermeture)" : "");
			NkFflushAll(); // la ligne avant celles de la fenetre, qui ecrit dans le meme fichier
			PROCESS_INFORMATION pi = {};
			if (!CreateProcessW(chemin, ligne, nullptr, nullptr, script ? TRUE : FALSE, 0, nullptr, nullptr, &si,
								&pi)) {
				NkPrintfOutput("[studio] ECHEC du lancement de la fenetre (erreur %u)\n", (unsigned)GetLastError());
				return false;
			}
			CloseHandle(pi.hThread);
			if (script) {
				WaitForSingleObject(pi.hProcess, INFINITE);
				DWORD c = 0u;
				if (GetExitCodeProcess(pi.hProcess, &c))
					code = (int32)c;
			}
			CloseHandle(pi.hProcess);
			return true;
		}

#else

		bool NkCsLancerFenetre(int32 &code) noexcept {
			code = 0;
			return false;
		}

#endif

	} // namespace studio
} // namespace nkentseu
