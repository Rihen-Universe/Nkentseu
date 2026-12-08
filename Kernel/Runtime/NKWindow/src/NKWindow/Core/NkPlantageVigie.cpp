// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPlantageVigie.cpp
// -----------------------------------------------------------------------------
// Le COMPAGNON (`--nk-vigie`) : le meme executable, lance d'avance par NkPlantage::Activer. Il attend la fin
// du processus, lit son code de sortie, et lit la pile de l'EXTERIEUR quand le processus malade le demande
// (la section partagee dit le code et l'adresse du contexte). Puis il ecrit un rapport et ouvre une petite
// fenetre. Rien ne part par le reseau, aucun vidage memoire, dbghelp est charge a la demande (aucun lien).
// Windows : ce fichier. Ailleurs : un repli qui rend faux.
// =============================================================================

#include "NKWindow/Core/NkPlantage.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <dbghelp.h>
#include <shellapi.h>

namespace nkentseu {

	namespace {
		using ull = unsigned long long;
		constexpr int kCadresMax = 48;
		constexpr int kTamponTaille = 65536;

		struct Cadre {
				ull pc;
				ull base;
				bool principal;
				wchar_t module[64];
				char nom[200];
		};

		// Etat du compagnon : portee de fichier, initialisation constante (pas de statique de fonction).
		NkPlantagePartage *gP = nullptr;
		HANDLE gProc = nullptr;
		HANDLE gDemande = nullptr;
		HANDLE gLu = nullptr;
		Cadre gCadres[kCadresMax];
		int gNCadres = 0;
		wchar_t gExe[MAX_PATH * 2];
		wchar_t gHome[MAX_PATH];
		wchar_t gDossier[MAX_PATH * 2];
		wchar_t gRapport[MAX_PATH * 2];
		wchar_t gRelanceCmd[1700];
		wchar_t gTitre[160];
		wchar_t gHeading[200];
		wchar_t gCorps[1500];
		wchar_t *gTexteRapport = nullptr;
		wchar_t gCause[256];
		bool gMutationChemin = false;
		int gEchelle = 100;
		HFONT gPolice = nullptr;
		HFONT gPoliceGrasse = nullptr;
		unsigned long gCode = 0;
		bool gFenetreOuverte = false;
		ull gInfos[2];
		bool gInfosLues = false;

		// --- dbghelp, a la demande ---------------------------------------------------------------------
		using FnSymInit = BOOL(WINAPI *)(HANDLE, PCSTR, BOOL);
		using FnSymClean = BOOL(WINAPI *)(HANDLE);
		using FnSymOpt = DWORD(WINAPI *)(DWORD);
		using FnWalk = BOOL(WINAPI *)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID, PREAD_PROCESS_MEMORY_ROUTINE64,
									   PFUNCTION_TABLE_ACCESS_ROUTINE64, PGET_MODULE_BASE_ROUTINE64, PTRANSLATE_ADDRESS_ROUTINE64);
		using FnModInfo = BOOL(WINAPI *)(HANDLE, DWORD64, PIMAGEHLP_MODULEW64);

		int Longueur(const wchar_t *s) {
			int n = 0;
			while (s && s[n])
				++n;
			return n;
		}
		bool Egal(const wchar_t *a, const wchar_t *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}
		wchar_t Bas(wchar_t c) {
			return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c + 32) : c;
		}
		bool CommenceParI(const wchar_t *s, const wchar_t *prefixe) { // sans casse, ASCII
			for (; *prefixe; ++s, ++prefixe)
				if (Bas(*s) != Bas(*prefixe))
					return false;
			return true;
		}
		bool LireEnv(const wchar_t *nom, wchar_t *sortie, DWORD cap) {
			const DWORD n = GetEnvironmentVariableW(nom, sortie, cap);
			return n > 0 && n < cap;
		}
		bool EnvPosee(const wchar_t *nom) {
			wchar_t t[4];
			return GetEnvironmentVariableW(nom, t, 4) > 0;
		}
		bool EnvVaut1(const wchar_t *nom) {
			wchar_t t[4];
			return LireEnv(nom, t, 4) && t[0] == L'1' && t[1] == 0;
		}
		bool Mutation(const wchar_t *nom) {
			wchar_t t[64];
			return EnvPosee(L"NK_PLANTAGES_DOSSIER") && LireEnv(L"NK_PLANTAGE_MUTATION", t, 64) && Egal(t, nom);
		}
		void CopierWide(wchar_t *dst, const wchar_t *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}

		// --- Le tampon du rapport ----------------------------------------------------------------------
		struct Tampon {
				wchar_t *d;
				int n;
				int cap;
		};
		void AjouteW(Tampon &t, const wchar_t *s) {
			for (int i = 0; s && s[i] && t.n < t.cap - 1; ++i)
				t.d[t.n++] = s[i];
			t.d[t.n] = 0;
		}
		void AjouteC(Tampon &t, const char *s) {
			for (int i = 0; s && s[i] && t.n < t.cap - 1; ++i)
				t.d[t.n++] = static_cast<wchar_t>(static_cast<unsigned char>(s[i]));
			t.d[t.n] = 0;
		}
		void AjouteU8(Tampon &t, const char *s) {
			if (!s || t.n >= t.cap - 2)
				return;
			const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, t.d + t.n, t.cap - t.n - 1);
			if (n > 0)
				t.n += n - 1;
			t.d[t.n] = 0;
		}
		void AjouteNum(Tampon &t, ull v, int chiffresMin = 1) {
			wchar_t tmp[24];
			int k = 0;
			do {
				tmp[k++] = static_cast<wchar_t>(L'0' + (v % 10));
				v /= 10;
			} while (v && k < 23);
			while (k < chiffresMin && k < 23)
				tmp[k++] = L'0';
			while (k > 0 && t.n < t.cap - 1)
				t.d[t.n++] = tmp[--k];
			t.d[t.n] = 0;
		}
		void AjouteHex(Tampon &t, ull v, int chiffres) {
			const wchar_t *h = L"0123456789ABCDEF";
			for (int s = (chiffres - 1) * 4; s >= 0 && t.n < t.cap - 1; s -= 4)
				t.d[t.n++] = h[(v >> s) & 0xF];
			t.d[t.n] = 0;
		}
		/// Un chemin : le dossier personnel devient « ~ » (le rapport peut etre montre sans devoiler la personne).
		void AjouteChemin(Tampon &t, const wchar_t *s) {
			const int h = Longueur(gHome);
			if (!gMutationChemin && h > 3 && CommenceParI(s, gHome) && (s[h] == L'\\' || s[h] == 0)) {
				AjouteW(t, L"~");
				AjouteW(t, s + h);
			} else
				AjouteW(t, s);
		}
		void AjouteDate(Tampon &t, const SYSTEMTIME &st, bool heure) {
			AjouteNum(t, st.wYear, 4);
			AjouteW(t, L"-");
			AjouteNum(t, st.wMonth, 2);
			AjouteW(t, L"-");
			AjouteNum(t, st.wDay, 2);
			if (heure) {
				AjouteW(t, L" ");
				AjouteNum(t, st.wHour, 2);
				AjouteW(t, L":");
				AjouteNum(t, st.wMinute, 2);
				AjouteW(t, L":");
				AjouteNum(t, st.wSecond, 2);
			}
		}

		bool LireHex(const wchar_t *&p, ull &v) {
			while (*p == L' ')
				++p;
			if (!*p)
				return false;
			v = 0;
			int n = 0;
			for (;; ++p, ++n) {
				const wchar_t c = *p;
				int d;
				if (c >= L'0' && c <= L'9')
					d = c - L'0';
				else if (c >= L'a' && c <= L'f')
					d = c - L'a' + 10;
				else
					break;
				v = (v << 4) | static_cast<ull>(d);
			}
			return n > 0;
		}

		// --- La pile, lue de l'exterieur ---------------------------------------------------------------
		void CapturerPile(HANDLE hp) {
#if defined(__x86_64__)
			wchar_t sys[MAX_PATH];
			const UINT ns = GetSystemDirectoryW(sys, MAX_PATH);
			if (ns == 0 || ns > MAX_PATH - 20)
				return;
			CopierWide(sys + ns, L"\\dbghelp.dll", 20);
			HMODULE dbg = LoadLibraryW(sys); // celle du systeme, jamais celle du dossier de l'application
			if (!dbg)
				return;
			FnSymInit init = reinterpret_cast<FnSymInit>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymInitialize")));
			FnSymClean clean = reinterpret_cast<FnSymClean>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymCleanup")));
			FnSymOpt opt = reinterpret_cast<FnSymOpt>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymSetOptions")));
			FnWalk walk = reinterpret_cast<FnWalk>(reinterpret_cast<void *>(GetProcAddress(dbg, "StackWalk64")));
			PFUNCTION_TABLE_ACCESS_ROUTINE64 acces =
				reinterpret_cast<PFUNCTION_TABLE_ACCESS_ROUTINE64>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymFunctionTableAccess64")));
			PGET_MODULE_BASE_ROUTINE64 baseDe =
				reinterpret_cast<PGET_MODULE_BASE_ROUTINE64>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymGetModuleBase64")));
			FnModInfo info = reinterpret_cast<FnModInfo>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymGetModuleInfoW64")));
			if (!init || !clean || !opt || !walk || !acces || !baseDe || !info || gP->contexte == 0) {
				FreeLibrary(dbg);
				return;
			}
			alignas(16) CONTEXT ctx;
			for (SIZE_T i = 0; i < sizeof(ctx); ++i)
				reinterpret_cast<char *>(&ctx)[i] = 0;
			SIZE_T lus = 0;
			if (!ReadProcessMemory(hp, reinterpret_cast<LPCVOID>(static_cast<ULONG_PTR>(gP->contexte)), &ctx, sizeof(ctx), &lus) ||
				lus != sizeof(ctx)) {
				FreeLibrary(dbg);
				return;
			}
			opt(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_NO_PROMPTS);
			if (!init(hp, nullptr, TRUE)) {
				FreeLibrary(dbg);
				return;
			}
			STACKFRAME64 sf;
			for (SIZE_T i = 0; i < sizeof(sf); ++i)
				reinterpret_cast<char *>(&sf)[i] = 0;
			sf.AddrPC.Offset = ctx.Rip;
			sf.AddrFrame.Offset = ctx.Rbp;
			sf.AddrStack.Offset = ctx.Rsp;
			sf.AddrPC.Mode = sf.AddrFrame.Mode = sf.AddrStack.Mode = AddrModeFlat;
			HANDLE ht = OpenThread(THREAD_QUERY_INFORMATION | THREAD_GET_CONTEXT, FALSE, gP->fil);
			const unsigned long long limite = static_cast<ull>(GetTickCount64()) + 3000; // la pile se lit en 3 s au plus
			while (gNCadres < kCadresMax && static_cast<ull>(GetTickCount64()) < limite) {
				if (!walk(IMAGE_FILE_MACHINE_AMD64, hp, ht ? ht : GetCurrentThread(), &sf, &ctx, nullptr, acces, baseDe, nullptr))
					break;
				if (sf.AddrPC.Offset == 0)
					break;
				Cadre &c = gCadres[gNCadres++];
				c.pc = sf.AddrPC.Offset;
				c.base = static_cast<ull>(baseDe(hp, static_cast<DWORD64>(c.pc)));
				c.principal = false;
				c.module[0] = 0;
				c.nom[0] = 0;
				IMAGEHLP_MODULEW64 m;
				for (SIZE_T i = 0; i < sizeof(m); ++i)
					reinterpret_cast<char *>(&m)[i] = 0;
				m.SizeOfStruct = sizeof(m);
				if (c.base && info(hp, static_cast<DWORD64>(c.pc), &m)) {
					const wchar_t *nomMod = m.ImageName;
					int dernier = 0;
					for (int i = 0; nomMod[i]; ++i)
						if (nomMod[i] == L'\\' || nomMod[i] == L'/')
							dernier = i + 1;
					CopierWide(c.module, nomMod + dernier, 64);
					c.principal = CommenceParI(nomMod, gExe) && Longueur(nomMod) == Longueur(gExe);
				}
			}
			if (ht)
				CloseHandle(ht);
			clean(hp);
			FreeLibrary(dbg);
#else
			(void)hp;
#endif
		}

		// --- Les noms, par la table COFF de l'executable (les symboles DWARF ne servent pas en Release) -------
		/// Demele un nom `_ZN...E` (cas simples) ; sinon rend le nom tel quel.
		void Demeler(const char *in, char *out, int cap) {
			int o = 0;
			const auto pose = [&](char c) {
				if (o < cap - 1)
					out[o++] = c;
			};
			int i = 0;
			bool ok = in[0] == '_' && in[1] == 'Z';
			bool imbrique = false;
			if (ok) {
				i = 2;
				if (in[i] == 'L')
					++i;
				if (in[i] == 'N') {
					imbrique = true;
					++i;
					while (in[i] == 'K' || in[i] == 'V' || in[i] == 'r')
						++i;
				}
			}
			char dernier[80];
			dernier[0] = 0;
			bool premier = true;
			while (ok) {
				if (in[i] >= '0' && in[i] <= '9') {
					int len = 0;
					while (in[i] >= '0' && in[i] <= '9')
						len = len * 10 + (in[i++] - '0');
					if (len <= 0 || len > 190) {
						ok = false;
						break;
					}
					for (int k = 0; k < len; ++k)
						if (!in[i + k]) {
							ok = false;
							break;
						}
					if (!ok)
						break;
					if (!premier) {
						pose(':');
						pose(':');
					}
					premier = false;
					if (len >= 12 && in[i] == '_' && in[i + 1] == 'G' && in[i + 2] == 'L' && in[i + 3] == 'O' && in[i + 4] == 'B') {
						for (const char *a = "(anonyme)"; *a; ++a)
							pose(*a);
					} else {
						int d = 0;
						for (int k = 0; k < len; ++k) {
							pose(in[i + k]);
							if (k < 79 && d < 79)
								dernier[d++] = in[i + k];
						}
						dernier[d] = 0;
					}
					i += len;
					if (!imbrique)
						break;
				} else if (imbrique && in[i] == 'C' && (in[i + 1] >= '0' && in[i + 1] <= '5')) {
					pose(':');
					pose(':');
					for (int k = 0; dernier[k]; ++k)
						pose(dernier[k]);
					i += 2;
				} else if (imbrique && in[i] == 'D' && (in[i + 1] >= '0' && in[i + 1] <= '5')) {
					pose(':');
					pose(':');
					pose('~');
					for (int k = 0; dernier[k]; ++k)
						pose(dernier[k]);
					i += 2;
				} else if (imbrique && in[i] == 'E') {
					break;
				} else if (in[i] == 'I') {
					for (const char *a = "<...>"; *a; ++a)
						pose(*a);
					break;
				} else {
					ok = false;
				}
			}
			if (!ok || o == 0) {
				o = 0;
				for (int k = 0; in[k]; ++k)
					pose(in[k]);
			}
			out[o] = 0;
		}

		/// Resout les cadres du module principal : le symbole de code dont l'RVA est la plus proche au-dessous.
		void NommerCadres() {
			bool besoin = false;
			for (int i = 0; i < gNCadres; ++i)
				besoin = besoin || gCadres[i].principal;
			if (!besoin)
				return;
			HANDLE f = CreateFileW(gExe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
			if (f == INVALID_HANDLE_VALUE)
				return;
			IMAGE_DOS_HEADER dos;
			IMAGE_NT_HEADERS64 nt;
			DWORD lu = 0;
			bool ok = ReadFile(f, &dos, sizeof(dos), &lu, nullptr) && lu == sizeof(dos) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
					  SetFilePointer(f, dos.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
					  ReadFile(f, &nt, sizeof(nt), &lu, nullptr) && lu == sizeof(nt) && nt.Signature == IMAGE_NT_SIGNATURE;
			if (!ok || nt.FileHeader.NumberOfSections > 96 || nt.FileHeader.PointerToSymbolTable == 0 || nt.FileHeader.NumberOfSymbols == 0 ||
				nt.FileHeader.NumberOfSymbols > 4000000) {
				CloseHandle(f);
				return;
			}
			IMAGE_SECTION_HEADER sec[96];
			const LONG posSec = static_cast<LONG>(dos.e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER) + nt.FileHeader.SizeOfOptionalHeader);
			const DWORD nsec = nt.FileHeader.NumberOfSections;
			ok = SetFilePointer(f, posSec, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
				 ReadFile(f, sec, static_cast<DWORD>(nsec * sizeof(IMAGE_SECTION_HEADER)), &lu, nullptr) && lu == nsec * sizeof(IMAGE_SECTION_HEADER);
			const DWORD nsym = nt.FileHeader.NumberOfSymbols;
			const DWORD tailleSym = nsym * 18u;
			unsigned char *tab = ok ? static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(), 0, tailleSym + 4)) : nullptr;
			if (!tab) {
				CloseHandle(f);
				return;
			}
			ok = SetFilePointer(f, static_cast<LONG>(nt.FileHeader.PointerToSymbolTable), nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
				 ReadFile(f, tab, tailleSym, &lu, nullptr) && lu == tailleSym;
			DWORD tailleChaines = 0;
			unsigned char *chaines = nullptr;
			if (ok && ReadFile(f, &tailleChaines, 4, &lu, nullptr) && lu == 4 && tailleChaines > 4 && tailleChaines < (128u << 20)) {
				chaines = static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(), 0, tailleChaines));
				if (chaines) {
					DWORD l2 = 0;
					if (!ReadFile(f, chaines + 4, tailleChaines - 4, &l2, nullptr) || l2 != tailleChaines - 4) {
						HeapFree(GetProcessHeap(), 0, chaines);
						chaines = nullptr;
					}
				}
			}
			CloseHandle(f);
			if (ok) {
				ull cible[kCadresMax];
				ull meilleur[kCadresMax];
				DWORD quel[kCadresMax];
				for (int c = 0; c < gNCadres; ++c) {
					cible[c] = (gCadres[c].principal && gCadres[c].pc >= gCadres[c].base) ? (gCadres[c].pc - gCadres[c].base - (c > 0 ? 1 : 0)) : 0;
					meilleur[c] = ~0ull;
					quel[c] = 0xFFFFFFFFu;
				}
				for (DWORD i = 0; i < nsym;) {
					const unsigned char *s = tab + i * 18u;
					const unsigned short sn = static_cast<unsigned short>(s[12] | (s[13] << 8));
					const unsigned char classe = s[16];
					const unsigned char aux = s[17];
					const DWORD valeur = static_cast<DWORD>(s[8] | (s[9] << 8) | (s[10] << 16) | (static_cast<DWORD>(s[11]) << 24));
					if (sn >= 1 && sn <= nsec && (classe == 2 || classe == 3) && (sec[sn - 1].Characteristics & IMAGE_SCN_CNT_CODE) &&
						!(s[0] == '.' && s[1] != '_')) {
						const ull rva = static_cast<ull>(sec[sn - 1].VirtualAddress) + valeur;
						for (int c = 0; c < gNCadres; ++c)
							if (cible[c] && rva <= cible[c] && cible[c] - rva < meilleur[c]) {
								meilleur[c] = cible[c] - rva;
								quel[c] = i;
							}
					}
					i += 1u + aux;
				}
				for (int c = 0; c < gNCadres; ++c) {
					if (quel[c] == 0xFFFFFFFFu || meilleur[c] > 0x400000)
						continue;
					const unsigned char *s = tab + quel[c] * 18u;
					char brut[300];
					int n = 0;
					if (s[0] == 0 && s[1] == 0 && s[2] == 0 && s[3] == 0) {
						const DWORD off = static_cast<DWORD>(s[4] | (s[5] << 8) | (s[6] << 16) | (static_cast<DWORD>(s[7]) << 24));
						if (chaines && off >= 4 && off < tailleChaines)
							for (DWORD k = off; k < tailleChaines && chaines[k] && n < 299; ++k)
								brut[n++] = static_cast<char>(chaines[k]);
					} else
						for (int k = 0; k < 8 && s[k]; ++k)
							brut[n++] = static_cast<char>(s[k]);
					brut[n] = 0;
					if (n > 0)
						Demeler(brut, gCadres[c].nom, 200);
				}
			}
			if (chaines)
				HeapFree(GetProcessHeap(), 0, chaines);
			HeapFree(GetProcessHeap(), 0, tab);
		}

		// --- Les mots --------------------------------------------------------------------------------
		void DireCause(Tampon &t, unsigned long code, bool avecContexte, const ull *infos) {
			switch (code) {
				case 0xC0000005u:
					AjouteW(t, L"accès à une adresse mémoire invalide");
					if (avecContexte && infos) {
						AjouteW(t, infos[0] == 0 ? L" (lecture à l'adresse 0x" : (infos[0] == 8 ? L" (exécution à l'adresse 0x" : L" (écriture à l'adresse 0x"));
						AjouteHex(t, infos[1], (infos[1] >> 32) ? 16 : 8);
						AjouteW(t, L")");
					}
					break;
				case 0xC00000FDu:
					AjouteW(t, L"débordement de la pile (récursion trop profonde)");
					break;
				case 0xC0000374u:
					AjouteW(t, L"corruption de la mémoire dynamique (tas)");
					break;
				case 0xC0000409u:
					AjouteW(t, L"arrêt de sécurité demandé par le programme (fast fail)");
					break;
				case 0xE0000006u:
					AjouteW(t, L"arrêt volontaire du programme après une erreur interne (abort)");
					break;
				case 0xC0000094u:
					AjouteW(t, L"division entière par zéro");
					break;
				case 0xC000001Du:
					AjouteW(t, L"instruction illégale");
					break;
				case 0xC0000096u:
					AjouteW(t, L"instruction privilégiée");
					break;
				case 0xC0000017u:
					AjouteW(t, L"mémoire insuffisante");
					break;
				case 0x80000003u:
					AjouteW(t, L"point d'arrêt atteint sans débogueur");
					break;
				default:
					AjouteW(t, L"erreur fatale du système");
					break;
			}
			AjouteW(t, L" [code 0x");
			AjouteHex(t, code, 8);
			AjouteW(t, L"]");
		}

		void MkdirRec(const wchar_t *chemin) {
			wchar_t t[MAX_PATH * 2];
			CopierWide(t, chemin, MAX_PATH * 2);
			for (int i = 3; t[i]; ++i)
				if (t[i] == L'\\' || t[i] == L'/') {
					const wchar_t c = t[i];
					t[i] = 0;
					CreateDirectoryW(t, nullptr);
					t[i] = c;
				}
			CreateDirectoryW(t, nullptr);
		}

		bool EcrireUtf8(const wchar_t *chemin, const wchar_t *texte, int n) {
			const int octets = WideCharToMultiByte(CP_UTF8, 0, texte, n, nullptr, 0, nullptr, nullptr);
			if (octets <= 0)
				return false;
			char *buf = static_cast<char *>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(octets)));
			if (!buf)
				return false;
			WideCharToMultiByte(CP_UTF8, 0, texte, n, buf, octets, nullptr, nullptr);
			wchar_t tmp[MAX_PATH * 2 + 8];
			CopierWide(tmp, chemin, MAX_PATH * 2);
			CopierWide(tmp + Longueur(tmp), L".tmp", 8);
			HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			bool ok = false;
			if (f != INVALID_HANDLE_VALUE) {
				DWORD ecrit = 0;
				ok = WriteFile(f, buf, static_cast<DWORD>(octets), &ecrit, nullptr) && ecrit == static_cast<DWORD>(octets);
				CloseHandle(f);
				if (ok)
					ok = MoveFileExW(tmp, chemin, MOVEFILE_REPLACE_EXISTING) != 0; // le .tmp n'est jamais lu : le rapport apparait d'un bloc
			}
			HeapFree(GetProcessHeap(), 0, buf);
			return ok;
		}

		// --- La fenetre --------------------------------------------------------------------------------
		int S(int x) {
			return x * gEchelle / 100;
		}

		void ComposerRelance() {
			// « "exe" » + les arguments poses par PoserRelance, sinon ceux d'origine moins --essai-plantage
			Tampon t = {gRelanceCmd, 0, 1700};
			AjouteW(t, L"\"");
			AjouteW(t, gExe);
			AjouteW(t, L"\"");
			if (gP->relance[0]) {
				AjouteW(t, L" ");
				AjouteW(t, gP->relance);
				return;
			}
			const wchar_t *p = gP->commande;
			if (*p == L'"') {
				++p;
				while (*p && *p != L'"')
					++p;
				if (*p)
					++p;
			} else
				while (*p && *p != L' ')
					++p;
			while (*p) {
				if (CommenceParI(p, L"--essai-plantage")) {
					while (*p && *p != L' ')
						++p;
					continue;
				}
				if (t.n < t.cap - 1)
					t.d[t.n++] = *p;
				++p;
			}
			t.d[t.n] = 0;
		}

		void Copier() {
			if (!gTexteRapport)
				return;
			const int n = Longueur(gTexteRapport);
			HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(n + 1) * sizeof(wchar_t));
			if (!g)
				return;
			wchar_t *d = static_cast<wchar_t *>(GlobalLock(g));
			if (!d) {
				GlobalFree(g);
				return;
			}
			for (int i = 0; i <= n; ++i)
				d[i] = gTexteRapport[i];
			GlobalUnlock(g);
			if (OpenClipboard(nullptr)) {
				EmptyClipboard();
				if (!SetClipboardData(CF_UNICODETEXT, g))
					GlobalFree(g);
				CloseClipboard();
			} else
				GlobalFree(g);
		}

		LRESULT CALLBACK ProcFenetre(HWND h, UINT m, WPARAM w, LPARAM l) {
			if (m == WM_COMMAND) {
				switch (LOWORD(w)) {
					case 1: { // Rouvrir : le processus est deja mort (le compagnon l'a attendu)
						STARTUPINFOW si;
						PROCESS_INFORMATION pi;
						for (SIZE_T i = 0; i < sizeof(si); ++i)
							reinterpret_cast<char *>(&si)[i] = 0;
						for (SIZE_T i = 0; i < sizeof(pi); ++i)
							reinterpret_cast<char *>(&pi)[i] = 0;
						si.cb = sizeof(si);
						ComposerRelance();
						if (CreateProcessW(gExe, gRelanceCmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
							CloseHandle(pi.hThread);
							CloseHandle(pi.hProcess);
						}
						DestroyWindow(h);
						return 0;
					}
					case 2:
						Copier();
						return 0;
					case 3:
						ShellExecuteW(nullptr, L"open", gDossier, nullptr, nullptr, SW_SHOWNORMAL);
						return 0;
					case 4:
						DestroyWindow(h);
						return 0;
					default:
						break;
				}
			} else if (m == WM_CLOSE) {
				DestroyWindow(h);
				return 0;
			} else if (m == WM_DESTROY) {
				PostQuitMessage(0);
				return 0;
			}
			return DefWindowProcW(h, m, w, l);
		}

		bool EcrireBmp(const wchar_t *chemin, int larg, int haut, const void *pixels) {
			BITMAPFILEHEADER fh;
			BITMAPINFOHEADER ih;
			for (SIZE_T i = 0; i < sizeof(fh); ++i)
				reinterpret_cast<char *>(&fh)[i] = 0;
			for (SIZE_T i = 0; i < sizeof(ih); ++i)
				reinterpret_cast<char *>(&ih)[i] = 0;
			const DWORD octets = static_cast<DWORD>(larg * haut * 4);
			fh.bfType = 0x4D42;
			fh.bfOffBits = sizeof(fh) + sizeof(ih);
			fh.bfSize = fh.bfOffBits + octets;
			ih.biSize = sizeof(ih);
			ih.biWidth = larg;
			ih.biHeight = -haut;
			ih.biPlanes = 1;
			ih.biBitCount = 32;
			ih.biCompression = BI_RGB;
			HANDLE f = CreateFileW(chemin, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (f == INVALID_HANDLE_VALUE)
				return false;
			DWORD e = 0;
			const bool ok = WriteFile(f, &fh, sizeof(fh), &e, nullptr) && WriteFile(f, &ih, sizeof(ih), &e, nullptr) &&
							WriteFile(f, pixels, octets, &e, nullptr);
			CloseHandle(f);
			return ok;
		}

		/// Une photo de la fenetre, hors ecran : la fenetre n'est jamais montrée ni activee (NK_PLANTAGES_PHOTO).
		void Photographier(HWND h, const wchar_t *chemin) {
			RECT r;
			GetWindowRect(h, &r);
			const int larg = r.right - r.left, haut = r.bottom - r.top;
			HDC ecran = GetDC(nullptr);
			HDC dc = CreateCompatibleDC(ecran);
			BITMAPINFO bi;
			for (SIZE_T i = 0; i < sizeof(bi); ++i)
				reinterpret_cast<char *>(&bi)[i] = 0;
			bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
			bi.bmiHeader.biWidth = larg;
			bi.bmiHeader.biHeight = -haut;
			bi.bmiHeader.biPlanes = 1;
			bi.bmiHeader.biBitCount = 32;
			bi.bmiHeader.biCompression = BI_RGB;
			void *pixels = nullptr;
			HBITMAP bmp = CreateDIBSection(ecran, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
			if (bmp && pixels) {
				HGDIOBJ ancien = SelectObject(dc, bmp);
				// WM_PRINT d'abord : une fenetre jamais montree n'a rien a faire peindre par PrintWindow
				SendMessageW(h, WM_PRINT, reinterpret_cast<WPARAM>(dc), PRF_CLIENT | PRF_NONCLIENT | PRF_CHILDREN | PRF_ERASEBKGND);
				EcrireBmp(chemin, larg, haut, pixels);
				SelectObject(dc, ancien);
			}
			if (bmp)
				DeleteObject(bmp);
			DeleteDC(dc);
			ReleaseDC(nullptr, ecran);
		}

		void OuvrirFenetre() {
			using FnCtx = BOOL(WINAPI *)(HANDLE);
			HMODULE u = GetModuleHandleW(L"user32.dll");
			FnCtx ctxDpi = u ? reinterpret_cast<FnCtx>(reinterpret_cast<void *>(GetProcAddress(u, "SetProcessDpiAwarenessContext"))) : nullptr;
			if (ctxDpi)
				ctxDpi(reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-4))); // per-monitor v2 : un texte net sur tout ecran
			HDC ecran = GetDC(nullptr);
			gEchelle = GetDeviceCaps(ecran, LOGPIXELSX) * 100 / 96;
			ReleaseDC(nullptr, ecran);
			if (gEchelle < 100)
				gEchelle = 100;
			gPolice = CreateFontW(-S(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
								  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
			gPoliceGrasse = CreateFontW(-S(20), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
										CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
			WNDCLASSEXW wc;
			for (SIZE_T i = 0; i < sizeof(wc); ++i)
				reinterpret_cast<char *>(&wc)[i] = 0;
			wc.cbSize = sizeof(wc);
			wc.lpfnWndProc = ProcFenetre;
			wc.hInstance = GetModuleHandleW(nullptr);
			wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
			wc.hbrBackground = reinterpret_cast<HBRUSH>(static_cast<ULONG_PTR>(COLOR_BTNFACE + 1));
			wc.lpszClassName = L"NkPlantageFenetre";
			wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(1));
			RegisterClassExW(&wc);
			const DWORD style = WS_CAPTION | WS_SYSMENU;
			RECT r = {0, 0, S(610), S(344)};
			AdjustWindowRectEx(&r, style, FALSE, WS_EX_TOPMOST);
			RECT zone;
			SystemParametersInfoW(SPI_GETWORKAREA, 0, &zone, 0);
			const int w = r.right - r.left, hh = r.bottom - r.top;
			const int x = zone.left + ((zone.right - zone.left) - w) / 2, y = zone.top + ((zone.bottom - zone.top) - hh) / 3;
			HWND f = CreateWindowExW(WS_EX_TOPMOST, L"NkPlantageFenetre", gTitre, style, x, y, w, hh, nullptr, nullptr, wc.hInstance, nullptr);
			if (!f)
				return;
			const auto control = [&](const wchar_t *classe, const wchar_t *texte, DWORD st, int cx, int cy, int cw, int ch, int id, HFONT pol) {
				HWND c = CreateWindowExW(0, classe, texte, WS_CHILD | WS_VISIBLE | st, S(cx), S(cy), S(cw), S(ch), f,
										 reinterpret_cast<HMENU>(static_cast<ULONG_PTR>(id)), wc.hInstance, nullptr);
				if (c && pol)
					SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(pol), TRUE);
				return c;
			};
			control(L"STATIC", gHeading, SS_LEFT, 20, 16, 570, 30, 10, gPoliceGrasse);
			control(L"STATIC", gCorps, SS_LEFT, 20, 52, 570, 226, 11, gPolice);
			control(L"BUTTON", L"Rouvrir", BS_DEFPUSHBUTTON | WS_TABSTOP, 20, 292, 120, 34, 1, gPolice);
			control(L"BUTTON", L"Copier le rapport", BS_PUSHBUTTON | WS_TABSTOP, 150, 292, 170, 34, 2, gPolice);
			control(L"BUTTON", L"Ouvrir le dossier", BS_PUSHBUTTON | WS_TABSTOP, 330, 292, 150, 34, 3, gPolice);
			control(L"BUTTON", L"Fermer", BS_PUSHBUTTON | WS_TABSTOP, 490, 292, 100, 34, 4, gPolice);
			gFenetreOuverte = true;
			wchar_t photo[MAX_PATH * 2];
			if (LireEnv(L"NK_PLANTAGES_PHOTO", photo, MAX_PATH * 2)) {
				Photographier(f, photo); // jamais montree, jamais activee
				// (08/12/2026, gels-7) le texte REEL de la fenetre (titre, titre de page, corps), a cote de la photo : le banc le compare
				// au caractere pres a la phrase donnee par l'application.
				{
					wchar_t nomTxt[MAX_PATH * 2 + 8];
					Tampon tn = {nomTxt, 0, MAX_PATH * 2 + 4};
					AjouteW(tn, photo);
					AjouteW(tn, L".txt");
					wchar_t lu[2200];
					Tampon tt = {lu, 0, 2190};
					AjouteW(tt, L"TITRE=");
					AjouteW(tt, gTitre);
					AjouteW(tt, L"\r\nENTETE=");
					AjouteW(tt, gHeading);
					AjouteW(tt, L"\r\nCORPS=\r\n");
					AjouteW(tt, gCorps);
					EcrireUtf8(nomTxt, lu, tt.n);
				}
				// NK_PLANTAGES_BOUTON=rouvrir : le meme gestionnaire que le clic (jamais la vraie souris) ; il relance l'application
				// et detruit la fenetre.
				wchar_t bouton[16];
				if (LireEnv(L"NK_PLANTAGES_BOUTON", bouton, 16) && bouton[0] == L'r')
					ProcFenetre(f, WM_COMMAND, 1, 0);
				else
					DestroyWindow(f);
				return;
			}
			ShowWindow(f, SW_SHOW);
			SetForegroundWindow(f);
			MSG msg;
			while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
				if (!IsDialogMessageW(f, &msg)) {
					TranslateMessage(&msg);
					DispatchMessageW(&msg);
				}
			}
		}

		// --- Le rapport ------------------------------------------------------------------------------
		void Rapporter(const FILETIME &fin, ull dureeMs, bool avecPile, ull *infos, bool sansFenetre) {
			wchar_t *mem = static_cast<wchar_t *>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, kTamponTaille * sizeof(wchar_t)));
			if (!mem)
				return;
			Tampon t = {mem, 0, kTamponTaille};
			FILETIME loc;
			SYSTEMTIME st;
			FileTimeToLocalFileTime(&fin, &loc);
			FileTimeToSystemTime(&loc, &st);

			wchar_t nomApp[64];
			{
				Tampon n = {nomApp, 0, 64};
				AjouteC(n, gP->nom);
			}
			AjouteW(t, L"RAPPORT DE PLANTAGE\r\n\r\n");
			AjouteW(t, L"Application : ");
			AjouteC(t, gP->nom);
			AjouteW(t, L"\r\nVersion : ");
			AjouteC(t, gP->version);
			AjouteW(t, L"\r\nSystème : ");
			{
				using FnVer = LONG(WINAPI *)(OSVERSIONINFOW *);
				HMODULE nt = GetModuleHandleW(L"ntdll.dll");
				FnVer ver = nt ? reinterpret_cast<FnVer>(reinterpret_cast<void *>(GetProcAddress(nt, "RtlGetVersion"))) : nullptr;
				OSVERSIONINFOW vi;
				for (SIZE_T i = 0; i < sizeof(vi); ++i)
					reinterpret_cast<char *>(&vi)[i] = 0;
				vi.dwOSVersionInfoSize = sizeof(vi);
				AjouteW(t, L"Windows ");
				if (ver && ver(&vi) == 0) {
					AjouteNum(t, vi.dwMajorVersion);
					AjouteW(t, L".");
					AjouteNum(t, vi.dwMinorVersion);
					AjouteW(t, L".");
					AjouteNum(t, vi.dwBuildNumber);
				} else
					AjouteW(t, L"(version inconnue)");
			}
			AjouteW(t, L"\r\nDate : ");
			AjouteDate(t, st, true);
			AjouteW(t, L"\r\nDurée de la session : ");
			{
				const ull s = dureeMs / 1000;
				if (s >= 3600) {
					AjouteNum(t, s / 3600);
					AjouteW(t, L" h ");
				}
				AjouteNum(t, (s / 60) % 60);
				AjouteW(t, L" min ");
				AjouteNum(t, s % 60);
				AjouteW(t, L" s");
			}
			AjouteW(t, L"\r\nCause : ");
			gCause[0] = 0;
			{
				Tampon c = {gCause, 0, 256};
				DireCause(c, gCode, avecPile, infos);
			}
			AjouteW(t, gCause);
			AjouteW(t, L"\r\nActivation du compagnon : ");
			AjouteNum(t, gP->dureeActiverUs);
			AjouteW(t, L" µs\r\n\r\nPile :\r\n");
			if (gNCadres == 0)
				AjouteW(t, L"  Pile indisponible : l'arrêt ne passe pas par le filtre d'exceptions (arrêt de sécurité, corruption du tas ou arrêt venu de l'extérieur).\r\n");
			for (int i = 0; i < gNCadres; ++i) {
				AjouteW(t, L"  #");
				AjouteNum(t, static_cast<ull>(i), 2);
				AjouteW(t, L" ");
				if (gCadres[i].module[0]) {
					AjouteW(t, gCadres[i].module);
					AjouteW(t, L"+0x");
					AjouteHex(t, gCadres[i].pc - gCadres[i].base, 8);
				} else {
					AjouteW(t, L"0x");
					AjouteHex(t, gCadres[i].pc, 16);
				}
				if (gCadres[i].nom[0]) {
					AjouteW(t, L"  ");
					AjouteU8(t, gCadres[i].nom);
				}
				AjouteW(t, L"\r\n");
			}
			// L'identite de l'executable : permet de savoir si un .debug ou un autre exe correspond
			AjouteW(t, L"\r\nExécutable : ");
			{
				int dernier = 0;
				for (int i = 0; gExe[i]; ++i)
					if (gExe[i] == L'\\')
						dernier = i + 1;
				AjouteW(t, gExe + dernier);
				HANDLE f = CreateFileW(gExe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
				if (f != INVALID_HANDLE_VALUE) {
					IMAGE_DOS_HEADER dos;
					IMAGE_NT_HEADERS64 nt;
					DWORD lu = 0;
					LARGE_INTEGER taille;
					taille.QuadPart = 0;
					GetFileSizeEx(f, &taille);
					if (ReadFile(f, &dos, sizeof(dos), &lu, nullptr) && lu == sizeof(dos) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
						SetFilePointer(f, dos.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
						ReadFile(f, &nt, sizeof(nt), &lu, nullptr) && lu == sizeof(nt) && nt.Signature == IMAGE_NT_SIGNATURE) {
						FILETIME ft;
						const ull v = static_cast<ull>(nt.FileHeader.TimeDateStamp) * 10000000ull + 116444736000000000ull;
						ft.dwLowDateTime = static_cast<DWORD>(v & 0xFFFFFFFFu);
						ft.dwHighDateTime = static_cast<DWORD>(v >> 32);
						SYSTEMTIME ps;
						FileTimeToSystemTime(&ft, &ps);
						AjouteW(t, L", date du PE ");
						AjouteDate(t, ps, true);
						AjouteW(t, L" UTC, somme de contrôle 0x");
						AjouteHex(t, nt.OptionalHeader.CheckSum, 8);
					}
					AjouteW(t, L", taille ");
					AjouteNum(t, static_cast<ull>(taille.QuadPart));
					AjouteW(t, L" octets");
					CloseHandle(f);
				}
			}
			AjouteW(t, L"\r\nDerniers repères : ");
			{
				const long n = gP->notesN;
				const long debut = n > 8 ? n - 8 : 0;
				if (n == 0)
					AjouteW(t, L"(aucun)");
				for (long i = debut; i < n; ++i) {
					if (i > debut)
						AjouteW(t, L" ; ");
					char e[64];
					const char *src = gP->notes[static_cast<unsigned long>(i) & 7u];
					int k = 0;
					for (; src[k] && k < 63; ++k)
						e[k] = src[k];
					e[k] = 0;
					AjouteU8(t, e);
				}
			}
			AjouteW(t, L"\r\nJournal : ");
			{
				wchar_t j[MAX_PATH * 2];
				CopierWide(j, gExe, MAX_PATH * 2);
				int dernier = 0;
				for (int i = 0; j[i]; ++i)
					if (j[i] == L'\\')
						dernier = i + 1;
				CopierWide(j + dernier, L"logs", 8);
				if (GetFileAttributesW(j) != INVALID_FILE_ATTRIBUTES)
					AjouteChemin(t, j);
				else
					AjouteW(t, L"(aucun dossier de journal à côté de l'exécutable)");
			}
			AjouteW(t, L"\r\n\r\nCe rapport reste sur cet ordinateur : rien n'a été envoyé.\r\n");

			// Le fichier : AAAA-MM-JJ_HHMMSS_<app>_<pid>.txt, ecrit en .tmp puis renomme, AVANT la fenetre
			Tampon nf = {gRapport, 0, MAX_PATH * 2};
			AjouteW(nf, gDossier);
			if (nf.n > 0 && gRapport[nf.n - 1] != L'\\')
				AjouteW(nf, L"\\");
			AjouteNum(nf, st.wYear, 4);
			AjouteW(nf, L"-");
			AjouteNum(nf, st.wMonth, 2);
			AjouteW(nf, L"-");
			AjouteNum(nf, st.wDay, 2);
			AjouteW(nf, L"_");
			AjouteNum(nf, st.wHour, 2);
			AjouteNum(nf, st.wMinute, 2);
			AjouteNum(nf, st.wSecond, 2);
			AjouteW(nf, L"_");
			for (int i = 0; nomApp[i]; ++i) {
				const wchar_t c = nomApp[i];
				const bool bon = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || c == L'-' || c == L'_';
				if (nf.n < nf.cap - 40)
					nf.d[nf.n++] = bon ? c : L'_';
			}
			AjouteW(nf, L"_");
			AjouteNum(nf, gP->pid);
			AjouteW(nf, L".txt");
			MkdirRec(gDossier);
			const bool ecrit = EcrireUtf8(gRapport, t.d, t.n);
			gTexteRapport = t.d;

			// La fenetre : application, heure, cause, quatre boutons
			if (sansFenetre && !EnvPosee(L"NK_PLANTAGES_PHOTO"))
				return;
			Tampon ti = {gTitre, 0, 160};
			AjouteC(ti, gP->nom);
			AjouteW(ti, L" : arrêt inattendu");
			Tampon th = {gHeading, 0, 200};
			AjouteC(th, gP->nom);
			AjouteW(th, L" s'est arrêté de façon inattendue.");
			Tampon tc = {gCorps, 0, 1500};
			AjouteW(tc, L"Application : ");
			AjouteC(tc, gP->nom);
			if (gP->version[0]) {
				AjouteW(tc, L" ");
				AjouteC(tc, gP->version);
			}
			AjouteW(tc, L"\r\nHeure : ");
			AjouteNum(tc, st.wHour, 2);
			AjouteW(tc, L":");
			AjouteNum(tc, st.wMinute, 2);
			AjouteW(tc, L":");
			AjouteNum(tc, st.wSecond, 2);
			AjouteW(tc, L"\r\nCause : ");
			AjouteW(tc, gCause);
			AjouteW(tc, L"\r\n\r\n");
			if (ecrit) {
				AjouteW(tc, L"Le rapport est enregistré ici :\r\n");
				// (08/12/2026, gels-7) un chemin sans espace ne passe pas a la ligne : la photo montrait « 2026- » coupe. Le dossier sur
				// une ligne, le nom du fichier sur la suivante.
				wchar_t cheminTmp[700];
				Tampon tp = {cheminTmp, 0, 700};
				AjouteChemin(tp, gRapport);
				int dernier = -1;
				for (int i = 0; i < tp.n; ++i)
					if (cheminTmp[i] == L'\\' || cheminTmp[i] == L'/')
						dernier = i;
				if (dernier > 0 && tp.n - dernier > 12) {
					for (int i = 0; i <= dernier; ++i) {
						wchar_t un[2] = {cheminTmp[i], 0};
						AjouteW(tc, un);
					}
					AjouteW(tc, L"\r\n");
					AjouteW(tc, cheminTmp + dernier + 1);
				} else
					AjouteW(tc, cheminTmp);
			} else
				AjouteW(tc, L"Le rapport n'a pas pu être enregistré ; « Copier le rapport » le garde dans le presse-papiers.");
			AjouteW(tc, L"\r\n\r\n");
			// (08/12/2026) la phrase est celle que l'application a donnee a l'installation (le noyau ne connait aucune application)
			if (gP->phrase[0])
				AjouteW(tc, gP->phrase);
			else
				AjouteW(tc, L"Rien n'a été envoyé : le rapport reste sur cet ordinateur.");
			OuvrirFenetre();
		}

		void Verdict(HANDLE hp) {
			DWORD sortie = 0;
			GetExitCodeProcess(hp, &sortie);
			FILETIME creation, fin, k, u;
			GetProcessTimes(hp, &creation, &fin, &k, &u);
			const ull a = (static_cast<ull>(creation.dwHighDateTime) << 32) | creation.dwLowDateTime;
			const ull b = (static_cast<ull>(fin.dwHighDateTime) << 32) | fin.dwLowDateTime;
			const ull dureeMs = b > a ? (b - a) / 10000 : 0;
			const bool demande = gP->demande != 0;
			gCode = demande ? gP->code : sortie;
			bool plantage;
			if (Mutation(L"tout-code-est-plantage"))
				plantage = true; // temoin negatif : tout arret est declare plantage
			else if (gP->finSession)
				plantage = false; // la fin de session n'est pas un plantage
			else
				plantage = demande || sortie == 0x80000003u || ((sortie & 0xF0000000u) == 0xC0000000u && sortie != 0xC000013Au);
			if (!plantage)
				return;
			if (gDossier[0] == 0)
				return; // nulle part ou ecrire
			NommerCadres();
			const bool sansFenetre = gP->fermeture != 0 || (EnvVaut1(L"NK_FENETRE_CACHEE") && EnvPosee(L"NK_PLANTAGES_DOSSIER"));
			Rapporter(fin, dureeMs, gInfosLues, gInfos, sansFenetre);
		}

		/// Lit, pendant que le processus malade attend, l'enregistrement d'exception (type d'acces, adresse).
		void LireInfos(HANDLE hp) {
			if (gP->exception == 0)
				return;
			EXCEPTION_RECORD er;
			SIZE_T lus = 0;
			if (ReadProcessMemory(hp, reinterpret_cast<LPCVOID>(static_cast<ULONG_PTR>(gP->exception)), &er, sizeof(er), &lus) && lus == sizeof(er)) {
				gInfos[0] = static_cast<ull>(er.ExceptionInformation[0]);
				gInfos[1] = static_cast<ull>(er.ExceptionInformation[1]);
				gInfosLues = er.NumberParameters >= 2;
			}
		}
	} // namespace

	bool NkPlantageVigie(int *code) {
		const wchar_t *p = GetCommandLineW();
		const wchar_t *cle = L" --nk-vigie";
		bool trouve = false;
		for (; *p && !trouve; ++p) {
			int k = 0;
			while (cle[k] && p[k] == cle[k])
				++k;
			if (!cle[k] && (p[k] == L' ' || p[k] == 0)) {
				p += k;
				trouve = true;
				break;
			}
		}
		if (!trouve)
			return false;
		if (code)
			*code = 0;
		ull pid = 0, hs = 0, hd = 0, hl = 0, hpr = 0;
		if (!LireHex(p, pid) || !LireHex(p, hs) || !LireHex(p, hd) || !LireHex(p, hl) || !LireHex(p, hpr))
			return true;
		gP = static_cast<NkPlantagePartage *>(MapViewOfFile(reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hs)), FILE_MAP_ALL_ACCESS, 0, 0, 0));
		gDemande = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hd));
		gLu = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hl));
		gProc = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hpr));
		if (!gP || gP->magie != 0x4B4E504Cu || gP->pid != pid)
			return true;

		DWORD n = MAX_PATH * 2;
		if (!QueryFullProcessImageNameW(gProc, 0, gExe, &n))
			CopierWide(gExe, L"", 2);
		if (!LireEnv(L"USERPROFILE", gHome, MAX_PATH))
			gHome[0] = 0;
		gMutationChemin = Mutation(L"chemin-en-clair");
		if (!LireEnv(L"NK_PLANTAGES_DOSSIER", gDossier, MAX_PATH * 2)) {
			wchar_t local[MAX_PATH];
			if (LireEnv(L"LOCALAPPDATA", local, MAX_PATH)) {
				Tampon d = {gDossier, 0, MAX_PATH * 2};
				AjouteW(d, local);
				AjouteW(d, L"\\Rihen\\plantages");
			} else
				gDossier[0] = 0;
		}

		// L'attente : la fin du processus, ou sa demande de lecture de pile
		HANDLE h[2] = {gProc, gDemande};
		for (;;) {
			const DWORD r = WaitForMultipleObjects(2, h, FALSE, INFINITE);
			if (r == WAIT_OBJECT_0 + 1 && gP->demande) {
				LireInfos(gProc);
				CapturerPile(gProc);
				SetEvent(gLu);
				WaitForSingleObject(gProc, INFINITE);
				break;
			}
			if (r == WAIT_OBJECT_0)
				break;
			if (r == WAIT_FAILED)
				return true;
		}
		Verdict(gProc);
		wchar_t garder[16];
		if (EnvPosee(L"NK_PLANTAGES_DOSSIER") && LireEnv(L"NK_PLANTAGES_GARDER_MS", garder, 16)) { // banc : garde le compagnon vivant un peu
			ull ms = 0;
			for (int i = 0; garder[i] >= L'0' && garder[i] <= L'9'; ++i)
				ms = ms * 10 + static_cast<ull>(garder[i] - L'0');
			if (ms > 0 && ms <= 20000)
				Sleep(static_cast<DWORD>(ms));
		}
		return true;
	}

} // namespace nkentseu

#endif
