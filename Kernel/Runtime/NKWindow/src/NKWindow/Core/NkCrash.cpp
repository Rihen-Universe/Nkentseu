// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkCrash.cpp
// -----------------------------------------------------------------------------
// Voir NkCrash.h. Le cote APPLICATION : lancer le compagnon, installer la capture, deposer le malheur dans
// la section partagee. Le compagnon (la lecture de la pile, le rapport, la fenetre) est dans NkCrashSentinel.cpp.
// Dans le processus malade : AUCUNE allocation, aucun verrou, rien que des appels systeme simples.
// Windows : ce fichier. Ailleurs : des replis vides qui compilent.
// =============================================================================

#include "NKWindow/Core/NkCrash.h"
#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

// Declarations minimales : on n'inclut pas les en-tetes de la bibliotheque C pour si peu.
extern "C" void abort(void) __attribute__((noreturn));
extern "C" void (*signal(int, void (*)(int)))(int);

namespace nkentseu {

	namespace {
		// Portee de fichier, initialisation constante : une statique DE FONCTION demanderait __cxa_guard_acquire
		// (libstdc++), et l'edition de liens de certaines applications ne tire pas cette bibliotheque (voir
		// NkSession.cpp).
		NkCrashShared *gP = nullptr;
		HANDLE gSection = nullptr;
		HANDLE gRequest = nullptr;
		HANDLE gRead = nullptr;
		HANDLE gSentinel = nullptr; // le processus du compagnon
		HANDLE gReady = nullptr;	// signale : le lancement du compagnon est termine (reussi ou non)
		volatile LONG gAbandon = 0;
		volatile LONG gInProgress = 0;
		volatile LONG gActive = 0;
		CONTEXT gCtxAbort;
		EXCEPTION_RECORD gRecAbort;
		EXCEPTION_POINTERS gPtrAbort;
		constexpr DWORD kCodeAbort =
			0xE0000006u; // SIGABRT (6) dans un code client : le signal n'a pas de code NTSTATUS
		constexpr DWORD kWaitMs = 5000;
		constexpr int kSigAbrt = 22;
		volatile int *volatile gNull = nullptr;

		bool ReadEnv(const wchar_t *name, wchar_t *output, DWORD cap) {
			const DWORD n = GetEnvironmentVariableW(name, output, cap);
			return n > 0 && n < cap;
		}

		bool EnvEquals(const wchar_t *name, wchar_t v) {
			wchar_t t[8];
			return ReadEnv(name, t, 8) && t[0] == v && t[1] == 0;
		}

		bool EnvIsSet(const wchar_t *name) {
			wchar_t t[4];
			return GetEnvironmentVariableW(name, t, 4) > 0;
		}

		bool Equal(const wchar_t *a, const wchar_t *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

		bool Mutation(const wchar_t *name) {
			wchar_t t[64];
			return EnvIsSet(L"NK_PLANTAGES_DOSSIER") && ReadEnv(L"NK_PLANTAGE_MUTATION", t, 64) && Equal(t, name);
		}

		void CopyChar(char *dst, const char *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}

		void CopyWide(wchar_t *dst, const wchar_t *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}

		/// Le malheur est connu : code, fil, adresses ; le compagnon lit la pile de l'exterieur pendant qu'on attend.
		void Signal(DWORD code, EXCEPTION_POINTERS *ep) {
			if (!gP || !gRequest || !ep)
				return;
			if (InterlockedCompareExchange(&gInProgress, 1, 0) != 0)
				return;
			if (gReady)
				WaitForSingleObject(gReady, 3000); // le compagnon est peut-etre encore en train de naitre
			if (gAbandon || !gSentinel)
				return; // pas de compagnon : rien a attendre
			gP->code = code;
			gP->thread = GetCurrentThreadId();
			gP->context = static_cast<unsigned long long>(reinterpret_cast<ULONG_PTR>(ep->ContextRecord));
			gP->exception = static_cast<unsigned long long>(reinterpret_cast<ULONG_PTR>(ep->ExceptionRecord));
			InterlockedExchange(&gP->request, 1);
			SetEvent(gRequest);
			HANDLE h[2] = {gRead, gSentinel};
			WaitForMultipleObjects(gSentinel ? 2u : 1u, h, FALSE, kWaitMs); // le compagnon a lu, ou il est mort, ou 5 s
			if (gP->trial)
				TerminateProcess(GetCurrentProcess(), code); // un essai : pas de fenetre de Windows, pas de vidage
		}

		LONG WINAPI Filter(EXCEPTION_POINTERS *ep) {
			if (ep && ep->ExceptionRecord)
				Signal(ep->ExceptionRecord->ExceptionCode, ep);
			return EXCEPTION_CONTINUE_SEARCH;
		}

		LONG CALLBACK Veh(EXCEPTION_POINTERS *ep) {
			if (ep && ep->ExceptionRecord && ep->ExceptionRecord->ExceptionCode == 0xC0000374u) // corruption du tas
				Signal(0xC0000374u, ep);
			return EXCEPTION_CONTINUE_SEARCH;
		}

		void OnAbort(int) {
			RtlCaptureContext(&gCtxAbort);
			gRecAbort.ExceptionCode = kCodeAbort;
			gRecAbort.ExceptionAddress = reinterpret_cast<PVOID>(static_cast<ULONG_PTR>(gCtxAbort.Rip));
			gPtrAbort.ExceptionRecord = &gRecAbort;
			gPtrAbort.ContextRecord = &gCtxAbort;
			Signal(kCodeAbort, &gPtrAbort);
		}

		// --- Les essais (--essai-plantage=...), seulement avec NK_PLANTAGES_DOSSIER --------------------------
		__attribute__((noinline, used)) void NkCrashTrialNull() {
			*gNull = 1;
		}

		__attribute__((noinline, used)) int NkCrashTrialStack(int n) {
			volatile char buffer[4096];
			buffer[0] = static_cast<char>(n);
			const int r =
				(gNull == nullptr) ? NkCrashTrialStack(n + 1) : 0; // gNul reste nul : la recursion ne finit pas
			return r + buffer[0];
		}

		__attribute__((noinline, used)) void NkCrashTrialHeap() {
			HANDLE heap = GetProcessHeap();
			char *p = static_cast<char *>(HeapAlloc(heap, 0, 32));
			char *q = static_cast<char *>(HeapAlloc(heap, 0, 32));
			for (int i = -16; i < 512 && p; ++i)
				p[i] = static_cast<char>(0xCC); // deborde sur l'en-tete du bloc, et sur le suivant
			if (q)
				HeapFree(heap, 0, q);
			if (p) {
				HeapFree(heap, 0, p);
				HeapFree(heap, 0, p); // et une liberation double
			}
		}

		__attribute__((noinline, used)) void NkCrashTrialAbort() {
			// EXCEPTION A LA GARDE std (08/12/2026, motivee) : l'essai `abort` doit passer par le VRAI abort() de la
			// bibliotheque C (c'est lui qui leve SIGABRT) ; la garde n'a pas de mecanisme d'exception, d'ou ce
			// commentaire.
			abort();
		}

		__attribute__((noinline, used)) void NkCrashTrialFastfail() {
#if defined(__x86_64__)
			__asm__ __volatile__("int $0x29" : : "c"(7) : "memory");
#else
			RaiseFailFastException(nullptr, nullptr, 0);
#endif
		}

		__attribute__((noinline, used)) DWORD WINAPI NkCrashTrialThread(LPVOID) {
			NkCrashTrialNull(); // le meme essai, mais sur un fil de travail
			return 0;
		}

		struct NkTrial {
				wchar_t name[24];
		};

		NkTrial gTrial;

		DWORD WINAPI TrialThread(LPVOID) {
			Sleep(800); // l'application a le temps d'ouvrir sa fenetre
			ULONG guaranteed = 64 * 1024;
			SetThreadStackGuarantee(&guaranteed);
			const wchar_t *e = gTrial.name;
			if (Equal(e, L"nul"))
				NkCrashTrialNull();
			else if (Equal(e, L"pile"))
				NkCrashTrialStack(0);
			else if (Equal(e, L"tas"))
				NkCrashTrialHeap();
			else if (Equal(e, L"abort"))
				NkCrashTrialAbort();
			else if (Equal(e, L"fastfail"))
				NkCrashTrialFastfail();
			else if (Equal(e, L"fil")) {
				HANDLE t = CreateThread(nullptr, 0, NkCrashTrialThread, nullptr, 0, nullptr);
				if (t)
					WaitForSingleObject(t, 20000);
			} else if (Equal(e, L"sortie0"))
				ExitProcess(0);
			else if (Equal(e, L"sortie1"))
				TerminateProcess(GetCurrentProcess(), 1);
			else if (Equal(e, L"sortie3"))
				ExitProcess(3);
			else if (Equal(e, L"sortie-1"))
				ExitProcess(0xFFFFFFFFu);
			else if (Equal(e, L"console"))
				TerminateProcess(GetCurrentProcess(), 0xC000013Au); // STATUS_CONTROL_C_EXIT : console fermee
			else if (Equal(e, L"fin-session")) {
				NkCrash::SessionEnd();
				NkCrashTrialNull();
			} else if (Equal(e, L"fermeture")) {
				NkCrash::ClosingInProgress();
				NkCrashTrialNull();
			}
			return 0;
		}

		/// Cherche `--essai-plantage=xxx` dans la ligne de commande ; copie xxx.
		bool ReadTrial(const wchar_t *line, wchar_t *output, int cap) {
			const wchar_t *key = L"--essai-plantage=";
			for (const wchar_t *p = line; *p; ++p) {
				int k = 0;
				while (key[k] && p[k] == key[k])
					++k;
				if (!key[k]) {
					const wchar_t *v = p + k;
					int i = 0;
					while (v[i] && v[i] != L' ' && v[i] != L'"' && i < cap - 1) {
						output[i] = v[i];
						++i;
					}
					output[i] = 0;
					return i > 0;
				}
			}
			return false;
		}

		void HexAppend(wchar_t *dst, int &n, ULONG_PTR v) {
			const wchar_t *h = L"0123456789abcdef";
			dst[n++] = L' ';
			bool start = false;
			for (int s = static_cast<int>(sizeof(ULONG_PTR)) * 8 - 4; s >= 0; s -= 4) {
				const int d = static_cast<int>((v >> s) & 0xF);
				if (d || start || s == 0) {
					dst[n++] = h[d];
					start = true;
				}
			}
		}

		/// Sur un fil a part : donne ses poignees au compagnon (et a lui seul) et le lance.
		DWORD WINAPI LaunchThread(LPVOID) {
			HANDLE me = nullptr;
			DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &me,
							PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE, FALSE, 0);
			wchar_t exe[MAX_PATH * 2];
			const DWORD ne = GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
			if (!me || ne == 0 || ne >= MAX_PATH * 2) {
				InterlockedExchange(&gAbandon, 1);
				SetEvent(gReady);
				return 0;
			}
			HANDLE hs[4] = {gSection, gRequest, gRead, me};
			const bool inheritsAll =
				Mutation(L"herite-tout"); // temoin negatif : tout ce qui est heritable est donne au compagnon
			for (int i = 0; i < 4; ++i)
				SetHandleInformation(hs[i], HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
			wchar_t line[MAX_PATH * 2 + 200];
			int n = 0;
			line[n++] = L'"';
			for (DWORD i = 0; i < ne; ++i)
				line[n++] = exe[i];
			line[n++] = L'"';
			const wchar_t *opt = L" --nk-vigie";
			for (int i = 0; opt[i]; ++i)
				line[n++] = opt[i];
			HexAppend(line, n, static_cast<ULONG_PTR>(gP->pid));
			for (int i = 0; i < 4; ++i)
				HexAppend(line, n, reinterpret_cast<ULONG_PTR>(hs[i]));
			line[n] = 0;

			alignas(16) char list[256];
			SIZE_T size = 0;
			InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
			STARTUPINFOEXW si;
			for (SIZE_T i = 0; i < sizeof(si); ++i)
				reinterpret_cast<char *>(&si)[i] = 0;
			si.StartupInfo.cb = sizeof(si);
			bool list_ok = false;
			if (!inheritsAll && size > 0 && size <= sizeof(list)) {
				si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list);
				list_ok = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &size) &&
						  UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, hs,
													sizeof(hs), nullptr, nullptr);
			}
			PROCESS_INFORMATION pi;
			for (SIZE_T i = 0; i < sizeof(pi); ++i)
				reinterpret_cast<char *>(&pi)[i] = 0;
			bool launched = false;
			if (list_ok) {
				// DETACHED_PROCESS : ni console ni fenetre ; CREATE_DEFAULT_ERROR_MODE : le compagnon n'herite pas de
				// nos reglages
				launched = CreateProcessW(exe, line, nullptr, nullptr, TRUE,
										  EXTENDED_STARTUPINFO_PRESENT | DETACHED_PROCESS | CREATE_DEFAULT_ERROR_MODE,
										  nullptr, nullptr, &si.StartupInfo, &pi) != 0;
				DeleteProcThreadAttributeList(si.lpAttributeList);
			} else if (inheritsAll) {
				si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
				si.StartupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
				si.StartupInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
				si.StartupInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
				launched = CreateProcessW(exe, line, nullptr, nullptr, TRUE, DETACHED_PROCESS, nullptr, nullptr,
										  &si.StartupInfo, &pi) != 0;
			}
			for (int i = 0; i < 4; ++i)
				SetHandleInformation(hs[i], HANDLE_FLAG_INHERIT,
									 0); // jamais donnes a un autre processus enfant de l'application
			CloseHandle(me);
			if (launched) {
				CloseHandle(pi.hThread);
				gSentinel = pi.hProcess;
			} else
				InterlockedExchange(&gAbandon, 1);
			SetEvent(gReady);
			return 0;
		}
	} // namespace

	bool NkCrash::IsCompanion(int *code) {
		return NkCrashSentinel(code);
	}

	void NkCrash::Enable(const char *name, const char *version, const wchar_t *sentence) {
		if (gP || EnvEquals(L"NK_SANS_VIGIE", L'1'))
			return;
		const bool test = EnvIsSet(L"NK_PLANTAGES_DOSSIER");
		if (!test && EnvEquals(L"NK_FENETRE_CACHEE", L'1'))
			return; // les bancs et les rendus sans fenetre n'ont pas de compagnon
		if (IsDebuggerPresent() || Mutation(L"sans-vigie"))
			return; // sous debogueur : le debogueur voit le plantage ; la mutation « sans-vigie » est le temoin negatif
					// du banc
		LARGE_INTEGER f, t0, t1;
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&t0);

		gSection = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 16384, nullptr);
		if (!gSection)
			return;
		gP = static_cast<NkCrashShared *>(MapViewOfFile(gSection, FILE_MAP_ALL_ACCESS, 0, 0, 0));
		if (!gP) {
			CloseHandle(gSection);
			gSection = nullptr;
			return;
		}
		gP->magic = 0x4B4E504Cu;
		gP->pid = GetCurrentProcessId();
		CopyChar(gP->name, name ? name : "application", 64);
		CopyChar(gP->version, version ? version : "", 32);
		CopyWide(gP->command, GetCommandLineW(), 1024);
		CopyWide(gP->sentence, sentence ? sentence : L"", 256);
		wchar_t trial[24];
		trial[0] = 0;
		if (test && ReadTrial(GetCommandLineW(), trial, 24)) {
			gP->trial = 1;
			CopyWide(gTrial.name, trial, 24);
		}

		gRequest = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		gRead = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		gReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		if (!gRequest || !gRead || !gReady) {
			gP = nullptr; // la section reste ouverte : un coup de memoire perdu, sans importance
			return;
		}
		// Le lancement du compagnon (CreateProcess d'un gros exe : 5 a 12 ms) se fait sur un fil a part : l'application
		// ne paie que la section, les evenements et la capture. Un malheur avant la fin du lancement attend `gPret`.
		HANDLE fl = CreateThread(nullptr, 0, LaunchThread, nullptr, 0, nullptr);
		if (!fl) {
			gP = nullptr;
			return;
		}
		CloseHandle(fl);

		SetUnhandledExceptionFilter(Filter);
		AddVectoredExceptionHandler(1, Veh);
		// EXCEPTION A LA GARDE std (08/12/2026, motivee) : signal(SIGABRT) est le SEUL moyen de voir un abort() de la
		// bibliotheque C ; le plan l'exige et la garde n'a pas de mecanisme d'exception, d'ou ce commentaire.
		signal(kSigAbrt, OnAbort);
		ULONG guaranteed = 64 * 1024;
		SetThreadStackGuarantee(&guaranteed); // le filtre doit pouvoir tourner apres un debordement de pile
		InterlockedExchange(&gActive, 1);

		if (gP->trial && gTrial.name[0]) {
			HANDLE h = CreateThread(nullptr, 0, TrialThread, nullptr, 0, nullptr);
			if (h)
				CloseHandle(h);
		}
		QueryPerformanceCounter(&t1);
		gP->durationActivateUs = static_cast<unsigned int>(((t1.QuadPart - t0.QuadPart) * 1000000LL) / f.QuadPart);
	}

	void NkCrash::SetRelaunch(const char *args) {
		if (!gP)
			return;
		wchar_t w[512];
		w[0] = 0;
		if (args && *args)
			MultiByteToWideChar(CP_UTF8, 0, args, -1, w, 512);
		w[511] = 0;
		CopyWide(gP->relaunch, w, 512);
	}

	void NkCrash::Record(const char *labelConstant) {
		if (!gP)
			return;
		const long n = InterlockedIncrement(&gP->notesN) - 1;
		CopyChar(gP->notes[static_cast<unsigned long>(n) & 7u], labelConstant, 64);
	}

	void NkCrash::ClosingInProgress() {
		if (gP)
			InterlockedExchange(&gP->closing, 1);
	}

	void NkCrash::SessionEnd() {
		if (gP)
			InterlockedExchange(&gP->sessionEnd, 1);
	}

} // namespace nkentseu

#else // hors Windows : des replis vides

namespace nkentseu {

	bool NkCrash::IsCompanion(int *) {
		return false;
	}

	void NkCrash::Enable(const char *, const char *, const wchar_t *) {
	}

	void NkCrash::SetRelaunch(const char *) {
	}

	void NkCrash::Record(const char *) {
	}

	void NkCrash::ClosingInProgress() {
	}

	void NkCrash::SessionEnd() {
	}

} // namespace nkentseu

#endif
