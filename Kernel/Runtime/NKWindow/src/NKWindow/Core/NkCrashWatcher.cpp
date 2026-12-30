// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkCrashSentinel.cpp
// -----------------------------------------------------------------------------
// Le COMPAGNON (`--nk-vigie`) : le meme executable, lance d'avance par NkCrash::Activer. Il attend la fin
// du processus, lit son code de sortie, et lit la pile de l'EXTERIEUR quand le processus malade le demande
// (la section partagee dit le code et l'adresse du contexte). Puis il ecrit un rapport et ouvre une petite
// fenetre. Rien ne part par le reseau, aucun vidage memoire, dbghelp est charge a la demande (aucun lien).
// Windows : ce fichier. Ailleurs : un repli qui rend faux.
// =============================================================================

#include "NKWindow/Core/NkCrash.h"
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
		constexpr int kFramesMax = 48;
		constexpr int kBufferSize = 65536;

		struct NkFrame {
				ull pc;
				ull base;
				bool main;
				wchar_t module[64];
				char name[200];
		};

		// Etat du compagnon : portee de fichier, initialisation constante (pas de statique de fonction).
		NkCrashShared *gP = nullptr;
		HANDLE gProc = nullptr;
		HANDLE gRequest = nullptr;
		HANDLE gRead = nullptr;
		NkFrame gFrames[kFramesMax];
		int gNFrames = 0;
		wchar_t gExe[MAX_PATH * 2];
		wchar_t gHome[MAX_PATH];
		wchar_t gFolder[MAX_PATH * 2];
		wchar_t gReport[MAX_PATH * 2];
		wchar_t gRelaunchCmd[1700];
		wchar_t gTitle[160];
		wchar_t gHeading[200];
		wchar_t gBody[1500];
		wchar_t *gReportText = nullptr;
		wchar_t gCause[256];
		bool gMutationPath = false;
		int gScale = 100;
		HFONT gFont = nullptr;
		HFONT gFontBold = nullptr;
		unsigned long gCode = 0;
		bool gWindowOpen = false;
		ull gInfos[2];
		bool gInfosRead = false;

		// --- dbghelp, a la demande ---------------------------------------------------------------------
		using FnSymInit = BOOL(WINAPI *)(HANDLE, PCSTR, BOOL);
		using FnSymClean = BOOL(WINAPI *)(HANDLE);
		using FnSymOpt = DWORD(WINAPI *)(DWORD);
		using FnWalk = BOOL(WINAPI *)(DWORD, HANDLE, HANDLE, LPSTACKFRAME64, PVOID, PREAD_PROCESS_MEMORY_ROUTINE64,
									  PFUNCTION_TABLE_ACCESS_ROUTINE64, PGET_MODULE_BASE_ROUTINE64,
									  PTRANSLATE_ADDRESS_ROUTINE64);
		using FnModInfo = BOOL(WINAPI *)(HANDLE, DWORD64, PIMAGEHLP_MODULEW64);

		int Length(const wchar_t *s) {
			int n = 0;
			while (s && s[n])
				++n;
			return n;
		}

		bool Equal(const wchar_t *a, const wchar_t *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		wchar_t Bottom(wchar_t c) {
			return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c + 32) : c;
		}

		bool StartsWithI(const wchar_t *s, const wchar_t *prefix) { // sans casse, ASCII
			for (; *prefix; ++s, ++prefix)
				if (Bottom(*s) != Bottom(*prefix))
					return false;
			return true;
		}

		bool ReadEnv(const wchar_t *name, wchar_t *output, DWORD cap) {
			const DWORD n = GetEnvironmentVariableW(name, output, cap);
			return n > 0 && n < cap;
		}

		bool EnvIsSet(const wchar_t *name) {
			wchar_t t[4];
			return GetEnvironmentVariableW(name, t, 4) > 0;
		}

		bool EnvEquals1(const wchar_t *name) {
			wchar_t t[4];
			return ReadEnv(name, t, 4) && t[0] == L'1' && t[1] == 0;
		}

		bool Mutation(const wchar_t *name) {
			wchar_t t[64];
			return EnvIsSet(L"NK_PLANTAGES_DOSSIER") && ReadEnv(L"NK_PLANTAGE_MUTATION", t, 64) && Equal(t, name);
		}

		void CopyWide(wchar_t *dst, const wchar_t *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}

		// --- Le tampon du rapport ----------------------------------------------------------------------
		struct NkBuffer {
				wchar_t *d;
				int n;
				int cap;
		};

		void AppendW(NkBuffer &t, const wchar_t *s) {
			for (int i = 0; s && s[i] && t.n < t.cap - 1; ++i)
				t.d[t.n++] = s[i];
			t.d[t.n] = 0;
		}

		void AppendC(NkBuffer &t, const char *s) {
			for (int i = 0; s && s[i] && t.n < t.cap - 1; ++i)
				t.d[t.n++] = static_cast<wchar_t>(static_cast<unsigned char>(s[i]));
			t.d[t.n] = 0;
		}

		void AppendU8(NkBuffer &t, const char *s) {
			if (!s || t.n >= t.cap - 2)
				return;
			const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, t.d + t.n, t.cap - t.n - 1);
			if (n > 0)
				t.n += n - 1;
			t.d[t.n] = 0;
		}

		void AppendNum(NkBuffer &t, ull v, int digitsMin = 1) {
			wchar_t tmp[24];
			int k = 0;
			do {
				tmp[k++] = static_cast<wchar_t>(L'0' + (v % 10));
				v /= 10;
			} while (v && k < 23);
			while (k < digitsMin && k < 23)
				tmp[k++] = L'0';
			while (k > 0 && t.n < t.cap - 1)
				t.d[t.n++] = tmp[--k];
			t.d[t.n] = 0;
		}

		void AppendHex(NkBuffer &t, ull v, int digits) {
			const wchar_t *h = L"0123456789ABCDEF";
			for (int s = (digits - 1) * 4; s >= 0 && t.n < t.cap - 1; s -= 4)
				t.d[t.n++] = h[(v >> s) & 0xF];
			t.d[t.n] = 0;
		}

		/// Un chemin : le dossier personnel devient « ~ » (le rapport peut etre montre sans devoiler la personne).
		void AppendPath(NkBuffer &t, const wchar_t *s) {
			const int h = Length(gHome);
			if (!gMutationPath && h > 3 && StartsWithI(s, gHome) && (s[h] == L'\\' || s[h] == 0)) {
				AppendW(t, L"~");
				AppendW(t, s + h);
			} else
				AppendW(t, s);
		}

		void AppendDate(NkBuffer &t, const SYSTEMTIME &st, bool time) {
			AppendNum(t, st.wYear, 4);
			AppendW(t, L"-");
			AppendNum(t, st.wMonth, 2);
			AppendW(t, L"-");
			AppendNum(t, st.wDay, 2);
			if (time) {
				AppendW(t, L" ");
				AppendNum(t, st.wHour, 2);
				AppendW(t, L":");
				AppendNum(t, st.wMinute, 2);
				AppendW(t, L":");
				AppendNum(t, st.wSecond, 2);
			}
		}

		bool ReadHex(const wchar_t *&p, ull &v) {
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
		void CaptureStack(HANDLE hp) {
#if defined(__x86_64__)
			wchar_t sys[MAX_PATH];
			const UINT ns = GetSystemDirectoryW(sys, MAX_PATH);
			if (ns == 0 || ns > MAX_PATH - 20)
				return;
			CopyWide(sys + ns, L"\\dbghelp.dll", 20);
			HMODULE dbg = LoadLibraryW(sys); // celle du systeme, jamais celle du dossier de l'application
			if (!dbg)
				return;
			FnSymInit init =
				reinterpret_cast<FnSymInit>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymInitialize")));
			FnSymClean clean =
				reinterpret_cast<FnSymClean>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymCleanup")));
			FnSymOpt opt = reinterpret_cast<FnSymOpt>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymSetOptions")));
			FnWalk walk = reinterpret_cast<FnWalk>(reinterpret_cast<void *>(GetProcAddress(dbg, "StackWalk64")));
			PFUNCTION_TABLE_ACCESS_ROUTINE64 access = reinterpret_cast<PFUNCTION_TABLE_ACCESS_ROUTINE64>(
				reinterpret_cast<void *>(GetProcAddress(dbg, "SymFunctionTableAccess64")));
			PGET_MODULE_BASE_ROUTINE64 baseDe = reinterpret_cast<PGET_MODULE_BASE_ROUTINE64>(
				reinterpret_cast<void *>(GetProcAddress(dbg, "SymGetModuleBase64")));
			FnModInfo info =
				reinterpret_cast<FnModInfo>(reinterpret_cast<void *>(GetProcAddress(dbg, "SymGetModuleInfoW64")));
			if (!init || !clean || !opt || !walk || !access || !baseDe || !info || gP->context == 0) {
				FreeLibrary(dbg);
				return;
			}
			alignas(16) CONTEXT ctx;
			for (SIZE_T i = 0; i < sizeof(ctx); ++i)
				reinterpret_cast<char *>(&ctx)[i] = 0;
			SIZE_T read = 0;
			if (!ReadProcessMemory(hp, reinterpret_cast<LPCVOID>(static_cast<ULONG_PTR>(gP->context)), &ctx,
								   sizeof(ctx), &read) ||
				read != sizeof(ctx)) {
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
			HANDLE ht = OpenThread(THREAD_QUERY_INFORMATION | THREAD_GET_CONTEXT, FALSE, gP->thread);
			const unsigned long long limit = static_cast<ull>(GetTickCount64()) + 3000; // la pile se lit en 3 s au plus
			while (gNFrames < kFramesMax && static_cast<ull>(GetTickCount64()) < limit) {
				if (!walk(IMAGE_FILE_MACHINE_AMD64, hp, ht ? ht : GetCurrentThread(), &sf, &ctx, nullptr, access,
						  baseDe, nullptr))
					break;
				if (sf.AddrPC.Offset == 0)
					break;
				NkFrame &c = gFrames[gNFrames++];
				c.pc = sf.AddrPC.Offset;
				c.base = static_cast<ull>(baseDe(hp, static_cast<DWORD64>(c.pc)));
				c.main = false;
				c.module[0] = 0;
				c.name[0] = 0;
				IMAGEHLP_MODULEW64 m;
				for (SIZE_T i = 0; i < sizeof(m); ++i)
					reinterpret_cast<char *>(&m)[i] = 0;
				m.SizeOfStruct = sizeof(m);
				if (c.base && info(hp, static_cast<DWORD64>(c.pc), &m)) {
					const wchar_t *nameMod = m.ImageName;
					int last = 0;
					for (int i = 0; nameMod[i]; ++i)
						if (nameMod[i] == L'\\' || nameMod[i] == L'/')
							last = i + 1;
					CopyWide(c.module, nameMod + last, 64);
					c.main = StartsWithI(nameMod, gExe) && Length(nameMod) == Length(gExe);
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
		void Untangle(const char *in, char *out, int cap) {
			int o = 0;
			const auto set = [&](char c) {
				if (o < cap - 1)
					out[o++] = c;
			};
			int i = 0;
			bool ok = in[0] == '_' && in[1] == 'Z';
			bool nested = false;
			if (ok) {
				i = 2;
				if (in[i] == 'L')
					++i;
				if (in[i] == 'N') {
					nested = true;
					++i;
					while (in[i] == 'K' || in[i] == 'V' || in[i] == 'r')
						++i;
				}
			}
			char last[80];
			last[0] = 0;
			bool first = true;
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
					if (!first) {
						set(':');
						set(':');
					}
					first = false;
					if (len >= 12 && in[i] == '_' && in[i + 1] == 'G' && in[i + 2] == 'L' && in[i + 3] == 'O' &&
						in[i + 4] == 'B') {
						for (const char *a = "(anonyme)"; *a; ++a)
							set(*a);
					} else {
						int d = 0;
						for (int k = 0; k < len; ++k) {
							set(in[i + k]);
							if (k < 79 && d < 79)
								last[d++] = in[i + k];
						}
						last[d] = 0;
					}
					i += len;
					if (!nested)
						break;
				} else if (nested && in[i] == 'C' && (in[i + 1] >= '0' && in[i + 1] <= '5')) {
					set(':');
					set(':');
					for (int k = 0; last[k]; ++k)
						set(last[k]);
					i += 2;
				} else if (nested && in[i] == 'D' && (in[i + 1] >= '0' && in[i + 1] <= '5')) {
					set(':');
					set(':');
					set('~');
					for (int k = 0; last[k]; ++k)
						set(last[k]);
					i += 2;
				} else if (nested && in[i] == 'E') {
					break;
				} else if (in[i] == 'I') {
					for (const char *a = "<...>"; *a; ++a)
						set(*a);
					break;
				} else {
					ok = false;
				}
			}
			if (!ok || o == 0) {
				o = 0;
				for (int k = 0; in[k]; ++k)
					set(in[k]);
			}
			out[o] = 0;
		}

		/// Resout les cadres du module principal : le symbole de code dont l'RVA est la plus proche au-dessous.
		void NameFrames() {
			bool need = false;
			for (int i = 0; i < gNFrames; ++i)
				need = need || gFrames[i].main;
			if (!need)
				return;
			HANDLE f = CreateFileW(gExe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
								   OPEN_EXISTING, 0, nullptr);
			if (f == INVALID_HANDLE_VALUE)
				return;
			IMAGE_DOS_HEADER back;
			IMAGE_NT_HEADERS64 nt;
			DWORD read = 0;
			bool ok = ReadFile(f, &back, sizeof(back), &read, nullptr) && read == sizeof(back) &&
					  back.e_magic == IMAGE_DOS_SIGNATURE &&
					  SetFilePointer(f, back.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
					  ReadFile(f, &nt, sizeof(nt), &read, nullptr) && read == sizeof(nt) &&
					  nt.Signature == IMAGE_NT_SIGNATURE;
			if (!ok || nt.FileHeader.NumberOfSections > 96 || nt.FileHeader.PointerToSymbolTable == 0 ||
				nt.FileHeader.NumberOfSymbols == 0 || nt.FileHeader.NumberOfSymbols > 4000000) {
				CloseHandle(f);
				return;
			}
			IMAGE_SECTION_HEADER sec[96];
			const LONG posSec =
				static_cast<LONG>(back.e_lfanew + 4 + sizeof(IMAGE_FILE_HEADER) + nt.FileHeader.SizeOfOptionalHeader);
			const DWORD nsec = nt.FileHeader.NumberOfSections;
			ok = SetFilePointer(f, posSec, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
				 ReadFile(f, sec, static_cast<DWORD>(nsec * sizeof(IMAGE_SECTION_HEADER)), &read, nullptr) &&
				 read == nsec * sizeof(IMAGE_SECTION_HEADER);
			const DWORD nsym = nt.FileHeader.NumberOfSymbols;
			const DWORD sizeSym = nsym * 18u;
			unsigned char *tab =
				ok ? static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(), 0, sizeSym + 4)) : nullptr;
			if (!tab) {
				CloseHandle(f);
				return;
			}
			ok = SetFilePointer(f, static_cast<LONG>(nt.FileHeader.PointerToSymbolTable), nullptr, FILE_BEGIN) !=
					 INVALID_SET_FILE_POINTER &&
				 ReadFile(f, tab, sizeSym, &read, nullptr) && read == sizeSym;
			DWORD sizeStrings = 0;
			unsigned char *strings = nullptr;
			if (ok && ReadFile(f, &sizeStrings, 4, &read, nullptr) && read == 4 && sizeStrings > 4 &&
				sizeStrings < (128u << 20)) {
				strings = static_cast<unsigned char *>(HeapAlloc(GetProcessHeap(), 0, sizeStrings));
				if (strings) {
					DWORD l2 = 0;
					if (!ReadFile(f, strings + 4, sizeStrings - 4, &l2, nullptr) || l2 != sizeStrings - 4) {
						HeapFree(GetProcessHeap(), 0, strings);
						strings = nullptr;
					}
				}
			}
			CloseHandle(f);
			if (ok) {
				ull target[kFramesMax];
				ull best[kFramesMax];
				DWORD which[kFramesMax];
				for (int c = 0; c < gNFrames; ++c) {
					target[c] = (gFrames[c].main && gFrames[c].pc >= gFrames[c].base)
									? (gFrames[c].pc - gFrames[c].base - (c > 0 ? 1 : 0))
									: 0;
					best[c] = ~0ull;
					which[c] = 0xFFFFFFFFu;
				}
				for (DWORD i = 0; i < nsym;) {
					const unsigned char *s = tab + i * 18u;
					const unsigned short sn = static_cast<unsigned short>(s[12] | (s[13] << 8));
					const unsigned char className = s[16];
					const unsigned char aux = s[17];
					const DWORD value =
						static_cast<DWORD>(s[8] | (s[9] << 8) | (s[10] << 16) | (static_cast<DWORD>(s[11]) << 24));
					if (sn >= 1 && sn <= nsec && (className == 2 || className == 3) &&
						(sec[sn - 1].Characteristics & IMAGE_SCN_CNT_CODE) && !(s[0] == '.' && s[1] != '_')) {
						const ull rva = static_cast<ull>(sec[sn - 1].VirtualAddress) + value;
						for (int c = 0; c < gNFrames; ++c)
							if (target[c] && rva <= target[c] && target[c] - rva < best[c]) {
								best[c] = target[c] - rva;
								which[c] = i;
							}
					}
					i += 1u + aux;
				}
				for (int c = 0; c < gNFrames; ++c) {
					if (which[c] == 0xFFFFFFFFu || best[c] > 0x400000)
						continue;
					const unsigned char *s = tab + which[c] * 18u;
					char raw[300];
					int n = 0;
					if (s[0] == 0 && s[1] == 0 && s[2] == 0 && s[3] == 0) {
						const DWORD off =
							static_cast<DWORD>(s[4] | (s[5] << 8) | (s[6] << 16) | (static_cast<DWORD>(s[7]) << 24));
						if (strings && off >= 4 && off < sizeStrings)
							for (DWORD k = off; k < sizeStrings && strings[k] && n < 299; ++k)
								raw[n++] = static_cast<char>(strings[k]);
					} else
						for (int k = 0; k < 8 && s[k]; ++k)
							raw[n++] = static_cast<char>(s[k]);
					raw[n] = 0;
					if (n > 0)
						Untangle(raw, gFrames[c].name, 200);
				}
			}
			if (strings)
				HeapFree(GetProcessHeap(), 0, strings);
			HeapFree(GetProcessHeap(), 0, tab);
		}

		// --- Les mots --------------------------------------------------------------------------------
		void ReportCause(NkBuffer &t, unsigned long code, bool withContext, const ull *infos) {
			switch (code) {
				case 0xC0000005u:
					AppendW(t, L"accès à une adresse mémoire invalide");
					if (withContext && infos) {
						AppendW(t, infos[0] == 0 ? L" (lecture à l'adresse 0x"
												 : (infos[0] == 8 ? L" (exécution à l'adresse 0x"
																  : L" (écriture à l'adresse 0x"));
						AppendHex(t, infos[1], (infos[1] >> 32) ? 16 : 8);
						AppendW(t, L")");
					}
					break;
				case 0xC00000FDu:
					AppendW(t, L"débordement de la pile (récursion trop profonde)");
					break;
				case 0xC0000374u:
					AppendW(t, L"corruption de la mémoire dynamique (tas)");
					break;
				case 0xC0000409u:
					AppendW(t, L"arrêt de sécurité demandé par le programme (fast fail)");
					break;
				case 0xE0000006u:
					AppendW(t, L"arrêt volontaire du programme après une erreur interne (abort)");
					break;
				case 0xC0000094u:
					AppendW(t, L"division entière par zéro");
					break;
				case 0xC000001Du:
					AppendW(t, L"instruction illégale");
					break;
				case 0xC0000096u:
					AppendW(t, L"instruction privilégiée");
					break;
				case 0xC0000017u:
					AppendW(t, L"mémoire insuffisante");
					break;
				case 0x80000003u:
					AppendW(t, L"point d'arrêt atteint sans débogueur");
					break;
				default:
					AppendW(t, L"erreur fatale du système");
					break;
			}
			AppendW(t, L" [code 0x");
			AppendHex(t, code, 8);
			AppendW(t, L"]");
		}

		void MkdirRec(const wchar_t *path) {
			wchar_t t[MAX_PATH * 2];
			CopyWide(t, path, MAX_PATH * 2);
			for (int i = 3; t[i]; ++i)
				if (t[i] == L'\\' || t[i] == L'/') {
					const wchar_t c = t[i];
					t[i] = 0;
					CreateDirectoryW(t, nullptr);
					t[i] = c;
				}
			CreateDirectoryW(t, nullptr);
		}

		bool WriteUtf8(const wchar_t *path, const wchar_t *text, int n) {
			const int bytes = WideCharToMultiByte(CP_UTF8, 0, text, n, nullptr, 0, nullptr, nullptr);
			if (bytes <= 0)
				return false;
			char *buf = static_cast<char *>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(bytes)));
			if (!buf)
				return false;
			WideCharToMultiByte(CP_UTF8, 0, text, n, buf, bytes, nullptr, nullptr);
			wchar_t tmp[MAX_PATH * 2 + 8];
			CopyWide(tmp, path, MAX_PATH * 2);
			CopyWide(tmp + Length(tmp), L".tmp", 8);
			HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			bool ok = false;
			if (f != INVALID_HANDLE_VALUE) {
				DWORD written = 0;
				ok = WriteFile(f, buf, static_cast<DWORD>(bytes), &written, nullptr) &&
					 written == static_cast<DWORD>(bytes);
				CloseHandle(f);
				if (ok)
					ok = MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING) !=
						 0; // le .tmp n'est jamais lu : le rapport apparait d'un bloc
			}
			HeapFree(GetProcessHeap(), 0, buf);
			return ok;
		}

		// --- La fenetre --------------------------------------------------------------------------------
		int S(int x) {
			return x * gScale / 100;
		}

		void ComposeRelaunch() {
			// « "exe" » + les arguments poses par SetRelaunch, sinon ceux d'origine moins --essai-plantage
			NkBuffer t = {gRelaunchCmd, 0, 1700};
			AppendW(t, L"\"");
			AppendW(t, gExe);
			AppendW(t, L"\"");
			if (gP->relaunch[0]) {
				AppendW(t, L" ");
				AppendW(t, gP->relaunch);
				return;
			}
			const wchar_t *p = gP->command;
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
				if (StartsWithI(p, L"--essai-plantage")) {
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

		void Copy() {
			if (!gReportText)
				return;
			const int n = Length(gReportText);
			HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(n + 1) * sizeof(wchar_t));
			if (!g)
				return;
			wchar_t *d = static_cast<wchar_t *>(GlobalLock(g));
			if (!d) {
				GlobalFree(g);
				return;
			}
			for (int i = 0; i <= n; ++i)
				d[i] = gReportText[i];
			GlobalUnlock(g);
			if (OpenClipboard(nullptr)) {
				EmptyClipboard();
				if (!SetClipboardData(CF_UNICODETEXT, g))
					GlobalFree(g);
				CloseClipboard();
			} else
				GlobalFree(g);
		}

		LRESULT CALLBACK WindowProc(HWND h, UINT m, WPARAM w, LPARAM l) {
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
						ComposeRelaunch();
						if (CreateProcessW(gExe, gRelaunchCmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si,
										   &pi)) {
							CloseHandle(pi.hThread);
							CloseHandle(pi.hProcess);
						}
						DestroyWindow(h);
						return 0;
					}
					case 2:
						Copy();
						return 0;
					case 3:
						ShellExecuteW(nullptr, L"open", gFolder, nullptr, nullptr, SW_SHOWNORMAL);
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

		bool WriteBmp(const wchar_t *path, int width, int top, const void *pixels) {
			BITMAPFILEHEADER fh;
			BITMAPINFOHEADER ih;
			for (SIZE_T i = 0; i < sizeof(fh); ++i)
				reinterpret_cast<char *>(&fh)[i] = 0;
			for (SIZE_T i = 0; i < sizeof(ih); ++i)
				reinterpret_cast<char *>(&ih)[i] = 0;
			const DWORD bytes = static_cast<DWORD>(width * top * 4);
			fh.bfType = 0x4D42;
			fh.bfOffBits = sizeof(fh) + sizeof(ih);
			fh.bfSize = fh.bfOffBits + bytes;
			ih.biSize = sizeof(ih);
			ih.biWidth = width;
			ih.biHeight = -top;
			ih.biPlanes = 1;
			ih.biBitCount = 32;
			ih.biCompression = BI_RGB;
			HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (f == INVALID_HANDLE_VALUE)
				return false;
			DWORD e = 0;
			const bool ok = WriteFile(f, &fh, sizeof(fh), &e, nullptr) && WriteFile(f, &ih, sizeof(ih), &e, nullptr) &&
							WriteFile(f, pixels, bytes, &e, nullptr);
			CloseHandle(f);
			return ok;
		}

		/// Une photo de la fenetre, hors ecran : la fenetre n'est jamais montrée ni activee (NK_PLANTAGES_PHOTO).
		void Snapshot(HWND h, const wchar_t *path) {
			RECT r;
			GetWindowRect(h, &r);
			const int width = r.right - r.left, top = r.bottom - r.top;
			HDC screen = GetDC(nullptr);
			HDC dc = CreateCompatibleDC(screen);
			BITMAPINFO bi;
			for (SIZE_T i = 0; i < sizeof(bi); ++i)
				reinterpret_cast<char *>(&bi)[i] = 0;
			bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
			bi.bmiHeader.biWidth = width;
			bi.bmiHeader.biHeight = -top;
			bi.bmiHeader.biPlanes = 1;
			bi.bmiHeader.biBitCount = 32;
			bi.bmiHeader.biCompression = BI_RGB;
			void *pixels = nullptr;
			HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
			if (bmp && pixels) {
				HGDIOBJ old = SelectObject(dc, bmp);
				// WM_PRINT d'abord : une fenetre jamais montree n'a rien a faire peindre par PrintWindow
				SendMessageW(h, WM_PRINT, reinterpret_cast<WPARAM>(dc),
							 PRF_CLIENT | PRF_NONCLIENT | PRF_CHILDREN | PRF_ERASEBKGND);
				WriteBmp(path, width, top, pixels);
				SelectObject(dc, old);
			}
			if (bmp)
				DeleteObject(bmp);
			DeleteDC(dc);
			ReleaseDC(nullptr, screen);
		}

		void OpenWindow() {
			using FnCtx = BOOL(WINAPI *)(HANDLE);
			HMODULE u = GetModuleHandleW(L"user32.dll");
			FnCtx ctxDpi = u ? reinterpret_cast<FnCtx>(
								   reinterpret_cast<void *>(GetProcAddress(u, "SetProcessDpiAwarenessContext")))
							 : nullptr;
			if (ctxDpi)
				ctxDpi(reinterpret_cast<HANDLE>(
					static_cast<LONG_PTR>(-4))); // per-monitor v2 : un texte net sur tout ecran
			HDC screen = GetDC(nullptr);
			gScale = GetDeviceCaps(screen, LOGPIXELSX) * 100 / 96;
			ReleaseDC(nullptr, screen);
			if (gScale < 100)
				gScale = 100;
			gFont = CreateFontW(-S(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
								CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
			gFontBold =
				CreateFontW(-S(20), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
							CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
			WNDCLASSEXW wc;
			for (SIZE_T i = 0; i < sizeof(wc); ++i)
				reinterpret_cast<char *>(&wc)[i] = 0;
			wc.cbSize = sizeof(wc);
			wc.lpfnWndProc = WindowProc;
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
			const int x = zone.left + ((zone.right - zone.left) - w) / 2,
					  y = zone.top + ((zone.bottom - zone.top) - hh) / 3;
			HWND f = CreateWindowExW(WS_EX_TOPMOST, L"NkPlantageFenetre", gTitle, style, x, y, w, hh, nullptr, nullptr,
									 wc.hInstance, nullptr);
			if (!f)
				return;
			const auto control = [&](const wchar_t *className, const wchar_t *text, DWORD st, int cx, int cy, int cw,
									 int ch, int id, HFONT pol) {
				HWND c = CreateWindowExW(0, className, text, WS_CHILD | WS_VISIBLE | st, S(cx), S(cy), S(cw), S(ch), f,
										 reinterpret_cast<HMENU>(static_cast<ULONG_PTR>(id)), wc.hInstance, nullptr);
				if (c && pol)
					SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(pol), TRUE);
				return c;
			};
			control(L"STATIC", gHeading, SS_LEFT, 20, 16, 570, 30, 10, gFontBold);
			control(L"STATIC", gBody, SS_LEFT, 20, 52, 570, 226, 11, gFont);
			control(L"BUTTON", L"Rouvrir", BS_DEFPUSHBUTTON | WS_TABSTOP, 20, 292, 120, 34, 1, gFont);
			control(L"BUTTON", L"Copier le rapport", BS_PUSHBUTTON | WS_TABSTOP, 150, 292, 170, 34, 2, gFont);
			control(L"BUTTON", L"Ouvrir le dossier", BS_PUSHBUTTON | WS_TABSTOP, 330, 292, 150, 34, 3, gFont);
			control(L"BUTTON", L"Fermer", BS_PUSHBUTTON | WS_TABSTOP, 490, 292, 100, 34, 4, gFont);
			gWindowOpen = true;
			wchar_t photo[MAX_PATH * 2];
			if (ReadEnv(L"NK_PLANTAGES_PHOTO", photo, MAX_PATH * 2)) {
				Snapshot(f, photo); // jamais montree, jamais activee
				// (08/12/2026) le texte REEL de la fenetre (titre, titre de page, corps), a cote de la photo :
				// le banc le compare au caractere pres a la phrase donnee par l'application.
				{
					wchar_t nameTxt[MAX_PATH * 2 + 8];
					NkBuffer tn = {nameTxt, 0, MAX_PATH * 2 + 4};
					AppendW(tn, photo);
					AppendW(tn, L".txt");
					wchar_t read[2200];
					NkBuffer tt = {read, 0, 2190};
					AppendW(tt, L"TITRE=");
					AppendW(tt, gTitle);
					AppendW(tt, L"\r\nENTETE=");
					AppendW(tt, gHeading);
					AppendW(tt, L"\r\nCORPS=\r\n");
					AppendW(tt, gBody);
					WriteUtf8(nameTxt, read, tt.n);
				}
				// NK_PLANTAGES_BOUTON=rouvrir : le meme gestionnaire que le clic (jamais la vraie souris) ; il relance
				// l'application et detruit la fenetre.
				wchar_t button[16];
				if (ReadEnv(L"NK_PLANTAGES_BOUTON", button, 16) && button[0] == L'r')
					WindowProc(f, WM_COMMAND, 1, 0);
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
		void Report(const FILETIME &end, ull durationMs, bool withStack, ull *infos, bool withoutWindow) {
			wchar_t *mem =
				static_cast<wchar_t *>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, kBufferSize * sizeof(wchar_t)));
			if (!mem)
				return;
			NkBuffer t = {mem, 0, kBufferSize};
			FILETIME loc;
			SYSTEMTIME st;
			FileTimeToLocalFileTime(&end, &loc);
			FileTimeToSystemTime(&loc, &st);

			wchar_t nameApp[64];
			{
				NkBuffer n = {nameApp, 0, 64};
				AppendC(n, gP->name);
			}
			AppendW(t, L"RAPPORT DE PLANTAGE\r\n\r\n");
			AppendW(t, L"Application : ");
			AppendC(t, gP->name);
			AppendW(t, L"\r\nVersion : ");
			AppendC(t, gP->version);
			AppendW(t, L"\r\nSystème : ");
			{
				using FnVer = LONG(WINAPI *)(OSVERSIONINFOW *);
				HMODULE nt = GetModuleHandleW(L"ntdll.dll");
				FnVer ver = nt ? reinterpret_cast<FnVer>(reinterpret_cast<void *>(GetProcAddress(nt, "RtlGetVersion")))
							   : nullptr;
				OSVERSIONINFOW vi;
				for (SIZE_T i = 0; i < sizeof(vi); ++i)
					reinterpret_cast<char *>(&vi)[i] = 0;
				vi.dwOSVersionInfoSize = sizeof(vi);
				AppendW(t, L"Windows ");
				if (ver && ver(&vi) == 0) {
					AppendNum(t, vi.dwMajorVersion);
					AppendW(t, L".");
					AppendNum(t, vi.dwMinorVersion);
					AppendW(t, L".");
					AppendNum(t, vi.dwBuildNumber);
				} else
					AppendW(t, L"(version inconnue)");
			}
			AppendW(t, L"\r\nDate : ");
			AppendDate(t, st, true);
			AppendW(t, L"\r\nDurée de la session : ");
			{
				const ull s = durationMs / 1000;
				if (s >= 3600) {
					AppendNum(t, s / 3600);
					AppendW(t, L" h ");
				}
				AppendNum(t, (s / 60) % 60);
				AppendW(t, L" min ");
				AppendNum(t, s % 60);
				AppendW(t, L" s");
			}
			AppendW(t, L"\r\nCause : ");
			gCause[0] = 0;
			{
				NkBuffer c = {gCause, 0, 256};
				ReportCause(c, gCode, withStack, infos);
			}
			AppendW(t, gCause);
			AppendW(t, L"\r\nActivation du compagnon : ");
			AppendNum(t, gP->durationActivateUs);
			AppendW(t, L" µs\r\n\r\nPile :\r\n");
			if (gNFrames == 0)
				// clang-format off
				AppendW(t, L"  Pile indisponible : l'arrêt ne passe pas par le filtre d'exceptions (arrêt de sécurité, corruption du tas ou arrêt venu de l'extérieur).\r\n");
				// clang-format on
			for (int i = 0; i < gNFrames; ++i) {
				AppendW(t, L"  #");
				AppendNum(t, static_cast<ull>(i), 2);
				AppendW(t, L" ");
				if (gFrames[i].module[0]) {
					AppendW(t, gFrames[i].module);
					AppendW(t, L"+0x");
					AppendHex(t, gFrames[i].pc - gFrames[i].base, 8);
				} else {
					AppendW(t, L"0x");
					AppendHex(t, gFrames[i].pc, 16);
				}
				if (gFrames[i].name[0]) {
					AppendW(t, L"  ");
					AppendU8(t, gFrames[i].name);
				}
				AppendW(t, L"\r\n");
			}
			// L'identite de l'executable : permet de savoir si un .debug ou un autre exe correspond
			AppendW(t, L"\r\nExécutable : ");
			{
				int last = 0;
				for (int i = 0; gExe[i]; ++i)
					if (gExe[i] == L'\\')
						last = i + 1;
				AppendW(t, gExe + last);
				HANDLE f = CreateFileW(gExe, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
									   nullptr, OPEN_EXISTING, 0, nullptr);
				if (f != INVALID_HANDLE_VALUE) {
					IMAGE_DOS_HEADER back;
					IMAGE_NT_HEADERS64 nt;
					DWORD read = 0;
					LARGE_INTEGER size;
					size.QuadPart = 0;
					GetFileSizeEx(f, &size);
					if (ReadFile(f, &back, sizeof(back), &read, nullptr) && read == sizeof(back) &&
						back.e_magic == IMAGE_DOS_SIGNATURE &&
						SetFilePointer(f, back.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
						ReadFile(f, &nt, sizeof(nt), &read, nullptr) && read == sizeof(nt) &&
						nt.Signature == IMAGE_NT_SIGNATURE) {
						FILETIME ft;
						const ull v =
							static_cast<ull>(nt.FileHeader.TimeDateStamp) * 10000000ull + 116444736000000000ull;
						ft.dwLowDateTime = static_cast<DWORD>(v & 0xFFFFFFFFu);
						ft.dwHighDateTime = static_cast<DWORD>(v >> 32);
						SYSTEMTIME ps;
						FileTimeToSystemTime(&ft, &ps);
						AppendW(t, L", date du PE ");
						AppendDate(t, ps, true);
						AppendW(t, L" UTC, somme de contrôle 0x");
						AppendHex(t, nt.OptionalHeader.CheckSum, 8);
					}
					AppendW(t, L", taille ");
					AppendNum(t, static_cast<ull>(size.QuadPart));
					AppendW(t, L" octets");
					CloseHandle(f);
				}
			}
			AppendW(t, L"\r\nDerniers repères : ");
			{
				const long n = gP->notesN;
				const long start = n > 8 ? n - 8 : 0;
				if (n == 0)
					AppendW(t, L"(aucun)");
				for (long i = start; i < n; ++i) {
					if (i > start)
						AppendW(t, L" ; ");
					char e[64];
					const char *src = gP->notes[static_cast<unsigned long>(i) & 7u];
					int k = 0;
					for (; src[k] && k < 63; ++k)
						e[k] = src[k];
					e[k] = 0;
					AppendU8(t, e);
				}
			}
			AppendW(t, L"\r\nJournal : ");
			{
				wchar_t j[MAX_PATH * 2];
				CopyWide(j, gExe, MAX_PATH * 2);
				int last = 0;
				for (int i = 0; j[i]; ++i)
					if (j[i] == L'\\')
						last = i + 1;
				CopyWide(j + last, L"logs", 8);
				if (GetFileAttributesW(j) != INVALID_FILE_ATTRIBUTES)
					AppendPath(t, j);
				else
					AppendW(t, L"(aucun dossier de journal à côté de l'exécutable)");
			}
			AppendW(t, L"\r\n\r\nCe rapport reste sur cet ordinateur : rien n'a été envoyé.\r\n");

			// Le fichier : AAAA-MM-JJ_HHMMSS_<app>_<pid>.txt, ecrit en .tmp puis renomme, AVANT la fenetre
			NkBuffer nf = {gReport, 0, MAX_PATH * 2};
			AppendW(nf, gFolder);
			if (nf.n > 0 && gReport[nf.n - 1] != L'\\')
				AppendW(nf, L"\\");
			AppendNum(nf, st.wYear, 4);
			AppendW(nf, L"-");
			AppendNum(nf, st.wMonth, 2);
			AppendW(nf, L"-");
			AppendNum(nf, st.wDay, 2);
			AppendW(nf, L"_");
			AppendNum(nf, st.wHour, 2);
			AppendNum(nf, st.wMinute, 2);
			AppendNum(nf, st.wSecond, 2);
			AppendW(nf, L"_");
			for (int i = 0; nameApp[i]; ++i) {
				const wchar_t c = nameApp[i];
				const bool valid = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') ||
								   c == L'-' || c == L'_';
				if (nf.n < nf.cap - 40)
					nf.d[nf.n++] = valid ? c : L'_';
			}
			AppendW(nf, L"_");
			AppendNum(nf, gP->pid);
			AppendW(nf, L".txt");
			MkdirRec(gFolder);
			const bool written = WriteUtf8(gReport, t.d, t.n);
			gReportText = t.d;

			// La fenetre : application, heure, cause, quatre boutons
			if (withoutWindow && !EnvIsSet(L"NK_PLANTAGES_PHOTO"))
				return;
			NkBuffer ti = {gTitle, 0, 160};
			AppendC(ti, gP->name);
			AppendW(ti, L" : arrêt inattendu");
			NkBuffer th = {gHeading, 0, 200};
			AppendC(th, gP->name);
			AppendW(th, L" s'est arrêté de façon inattendue.");
			NkBuffer tc = {gBody, 0, 1500};
			AppendW(tc, L"Application : ");
			AppendC(tc, gP->name);
			if (gP->version[0]) {
				AppendW(tc, L" ");
				AppendC(tc, gP->version);
			}
			AppendW(tc, L"\r\nHeure : ");
			AppendNum(tc, st.wHour, 2);
			AppendW(tc, L":");
			AppendNum(tc, st.wMinute, 2);
			AppendW(tc, L":");
			AppendNum(tc, st.wSecond, 2);
			AppendW(tc, L"\r\nCause : ");
			AppendW(tc, gCause);
			AppendW(tc, L"\r\n\r\n");
			if (written) {
				AppendW(tc, L"Le rapport est enregistré ici :\r\n");
				// (08/12/2026) un chemin sans espace ne passe pas a la ligne : la photo montrait « 2026- »
				// coupe. Le dossier sur une ligne, le nom du fichier sur la suivante.
				wchar_t pathTmp[700];
				NkBuffer tp = {pathTmp, 0, 700};
				AppendPath(tp, gReport);
				int last = -1;
				for (int i = 0; i < tp.n; ++i)
					if (pathTmp[i] == L'\\' || pathTmp[i] == L'/')
						last = i;
				if (last > 0 && tp.n - last > 12) {
					for (int i = 0; i <= last; ++i) {
						wchar_t un[2] = {pathTmp[i], 0};
						AppendW(tc, un);
					}
					AppendW(tc, L"\r\n");
					AppendW(tc, pathTmp + last + 1);
				} else
					AppendW(tc, pathTmp);
			} else
				AppendW(
					tc,
					L"Le rapport n'a pas pu être enregistré ; « Copier le rapport » le garde dans le presse-papiers.");
			AppendW(tc, L"\r\n\r\n");
			// (08/12/2026) la phrase est celle que l'application a donnee a l'installation (le noyau ne connait aucune
			// application)
			if (gP->sentence[0])
				AppendW(tc, gP->sentence);
			else
				AppendW(tc, L"Rien n'a été envoyé : le rapport reste sur cet ordinateur.");
			OpenWindow();
		}

		void Verdict(HANDLE hp) {
			DWORD output = 0;
			GetExitCodeProcess(hp, &output);
			FILETIME creation, end, k, u;
			GetProcessTimes(hp, &creation, &end, &k, &u);
			const ull a = (static_cast<ull>(creation.dwHighDateTime) << 32) | creation.dwLowDateTime;
			const ull b = (static_cast<ull>(end.dwHighDateTime) << 32) | end.dwLowDateTime;
			const ull durationMs = b > a ? (b - a) / 10000 : 0;
			const bool request = gP->request != 0;
			gCode = request ? gP->code : output;
			bool crash;
			if (Mutation(L"tout-code-est-plantage"))
				crash = true; // temoin negatif : tout arret est declare plantage
			else if (gP->sessionEnd)
				crash = false; // la fin de session n'est pas un plantage
			else
				crash = request || output == 0x80000003u ||
						((output & 0xF0000000u) == 0xC0000000u && output != 0xC000013Au);
			if (!crash)
				return;
			if (gFolder[0] == 0)
				return; // nulle part ou ecrire
			NameFrames();
			const bool withoutWindow =
				gP->closing != 0 || (EnvEquals1(L"NK_FENETRE_CACHEE") && EnvIsSet(L"NK_PLANTAGES_DOSSIER"));
			Report(end, durationMs, gInfosRead, gInfos, withoutWindow);
		}

		/// Lit, pendant que le processus malade attend, l'enregistrement d'exception (type d'acces, adresse).
		void ReadInfos(HANDLE hp) {
			if (gP->exception == 0)
				return;
			EXCEPTION_RECORD er;
			SIZE_T read = 0;
			if (ReadProcessMemory(hp, reinterpret_cast<LPCVOID>(static_cast<ULONG_PTR>(gP->exception)), &er, sizeof(er),
								  &read) &&
				read == sizeof(er)) {
				gInfos[0] = static_cast<ull>(er.ExceptionInformation[0]);
				gInfos[1] = static_cast<ull>(er.ExceptionInformation[1]);
				gInfosRead = er.NumberParameters >= 2;
			}
		}
	} // namespace

	bool NkCrashSentinel(int *code) {
		const wchar_t *p = GetCommandLineW();
		const wchar_t *key = L" --nk-vigie";
		bool found = false;
		for (; *p && !found; ++p) {
			int k = 0;
			while (key[k] && p[k] == key[k])
				++k;
			if (!key[k] && (p[k] == L' ' || p[k] == 0)) {
				p += k;
				found = true;
				break;
			}
		}
		if (!found)
			return false;
		if (code)
			*code = 0;
		ull pid = 0, hs = 0, hd = 0, hl = 0, hpr = 0;
		if (!ReadHex(p, pid) || !ReadHex(p, hs) || !ReadHex(p, hd) || !ReadHex(p, hl) || !ReadHex(p, hpr))
			return true;
		gP = static_cast<NkCrashShared *>(
			MapViewOfFile(reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hs)), FILE_MAP_ALL_ACCESS, 0, 0, 0));
		gRequest = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hd));
		gRead = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hl));
		gProc = reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(hpr));
		if (!gP || gP->magic != 0x4B4E504Cu || gP->pid != pid)
			return true;

		DWORD n = MAX_PATH * 2;
		if (!QueryFullProcessImageNameW(gProc, 0, gExe, &n))
			CopyWide(gExe, L"", 2);
		if (!ReadEnv(L"USERPROFILE", gHome, MAX_PATH))
			gHome[0] = 0;
		gMutationPath = Mutation(L"chemin-en-clair");
		if (!ReadEnv(L"NK_PLANTAGES_DOSSIER", gFolder, MAX_PATH * 2)) {
			wchar_t local[MAX_PATH];
			if (ReadEnv(L"LOCALAPPDATA", local, MAX_PATH)) {
				NkBuffer d = {gFolder, 0, MAX_PATH * 2};
				AppendW(d, local);
				AppendW(d, L"\\Rihen\\plantages");
			} else
				gFolder[0] = 0;
		}

		// L'attente : la fin du processus, ou sa demande de lecture de pile
		HANDLE h[2] = {gProc, gRequest};
		for (;;) {
			const DWORD r = WaitForMultipleObjects(2, h, FALSE, INFINITE);
			if (r == WAIT_OBJECT_0 + 1 && gP->request) {
				ReadInfos(gProc);
				CaptureStack(gProc);
				SetEvent(gRead);
				WaitForSingleObject(gProc, INFINITE);
				break;
			}
			if (r == WAIT_OBJECT_0)
				break;
			if (r == WAIT_FAILED)
				return true;
		}
		Verdict(gProc);
		wchar_t keep[16];
		if (EnvIsSet(L"NK_PLANTAGES_DOSSIER") &&
			ReadEnv(L"NK_PLANTAGES_GARDER_MS", keep, 16)) { // banc : garde le compagnon vivant un peu
			ull ms = 0;
			for (int i = 0; keep[i] >= L'0' && keep[i] <= L'9'; ++i)
				ms = ms * 10 + static_cast<ull>(keep[i] - L'0');
			if (ms > 0 && ms <= 20000)
				Sleep(static_cast<DWORD>(ms));
		}
		return true;
	}

} // namespace nkentseu

#endif
