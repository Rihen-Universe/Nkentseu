// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPlantage.cpp
// -----------------------------------------------------------------------------
// Voir NkPlantage.h. Le cote APPLICATION : lancer le compagnon, installer la capture, deposer le malheur dans
// la section partagee. Le compagnon (la lecture de la pile, le rapport, la fenetre) est dans NkPlantageVigie.cpp.
// Dans le processus malade : AUCUNE allocation, aucun verrou, rien que des appels systeme simples.
// Windows : ce fichier. Ailleurs : des replis vides qui compilent.
// =============================================================================

#include "NKWindow/Core/NkPlantage.h"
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
		// (libstdc++), et l'edition de liens de certaines applications ne tire pas cette bibliotheque (voir NkSession.cpp).
		NkPlantagePartage *gP = nullptr;
		HANDLE gSection = nullptr;
		HANDLE gDemande = nullptr;
		HANDLE gLu = nullptr;
		HANDLE gVigie = nullptr; // le processus du compagnon
		HANDLE gPret = nullptr; // signale : le lancement du compagnon est termine (reussi ou non)
		volatile LONG gAbandon = 0;
		volatile LONG gEnCours = 0;
		volatile LONG gActif = 0;
		CONTEXT gCtxAbort;
		EXCEPTION_RECORD gRecAbort;
		EXCEPTION_POINTERS gPtrAbort;
		constexpr DWORD kCodeAbort = 0xE0000006u; // SIGABRT (6) dans un code client : le signal n'a pas de code NTSTATUS
		constexpr DWORD kAttenteMs = 5000;
		constexpr int kSigAbrt = 22;
		volatile int *volatile gNul = nullptr;

		bool LireEnv(const wchar_t *nom, wchar_t *sortie, DWORD cap) {
			const DWORD n = GetEnvironmentVariableW(nom, sortie, cap);
			return n > 0 && n < cap;
		}
		bool EnvVaut(const wchar_t *nom, wchar_t v) {
			wchar_t t[8];
			return LireEnv(nom, t, 8) && t[0] == v && t[1] == 0;
		}
		bool EnvPosee(const wchar_t *nom) {
			wchar_t t[4];
			return GetEnvironmentVariableW(nom, t, 4) > 0;
		}
		bool Egal(const wchar_t *a, const wchar_t *b) {
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}
		bool Mutation(const wchar_t *nom) {
			wchar_t t[64];
			return EnvPosee(L"NK_PLANTAGES_DOSSIER") && LireEnv(L"NK_PLANTAGE_MUTATION", t, 64) && Egal(t, nom);
		}
		void CopierChar(char *dst, const char *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}
		void CopierWide(wchar_t *dst, const wchar_t *src, int cap) {
			int i = 0;
			if (src)
				for (; src[i] && i < cap - 1; ++i)
					dst[i] = src[i];
			dst[i] = 0;
		}

		/// Le malheur est connu : code, fil, adresses ; le compagnon lit la pile de l'exterieur pendant qu'on attend.
		void Signaler(DWORD code, EXCEPTION_POINTERS *ep) {
			if (!gP || !gDemande || !ep)
				return;
			if (InterlockedCompareExchange(&gEnCours, 1, 0) != 0)
				return;
			if (gPret)
				WaitForSingleObject(gPret, 3000); // le compagnon est peut-etre encore en train de naitre
			if (gAbandon || !gVigie)
				return; // pas de compagnon : rien a attendre
			gP->code = code;
			gP->fil = GetCurrentThreadId();
			gP->contexte = static_cast<unsigned long long>(reinterpret_cast<ULONG_PTR>(ep->ContextRecord));
			gP->exception = static_cast<unsigned long long>(reinterpret_cast<ULONG_PTR>(ep->ExceptionRecord));
			InterlockedExchange(&gP->demande, 1);
			SetEvent(gDemande);
			HANDLE h[2] = {gLu, gVigie};
			WaitForMultipleObjects(gVigie ? 2u : 1u, h, FALSE, kAttenteMs); // le compagnon a lu, ou il est mort, ou 5 s
			if (gP->essai)
				TerminateProcess(GetCurrentProcess(), code); // un essai : pas de fenetre de Windows, pas de vidage
		}

		LONG WINAPI Filtre(EXCEPTION_POINTERS *ep) {
			if (ep && ep->ExceptionRecord)
				Signaler(ep->ExceptionRecord->ExceptionCode, ep);
			return EXCEPTION_CONTINUE_SEARCH;
		}

		LONG CALLBACK Veh(EXCEPTION_POINTERS *ep) {
			if (ep && ep->ExceptionRecord && ep->ExceptionRecord->ExceptionCode == 0xC0000374u) // corruption du tas
				Signaler(0xC0000374u, ep);
			return EXCEPTION_CONTINUE_SEARCH;
		}

		void SurAbort(int) {
			RtlCaptureContext(&gCtxAbort);
			gRecAbort.ExceptionCode = kCodeAbort;
			gRecAbort.ExceptionAddress = reinterpret_cast<PVOID>(static_cast<ULONG_PTR>(gCtxAbort.Rip));
			gPtrAbort.ExceptionRecord = &gRecAbort;
			gPtrAbort.ContextRecord = &gCtxAbort;
			Signaler(kCodeAbort, &gPtrAbort);
		}

		// --- Les essais (--essai-plantage=...), seulement avec NK_PLANTAGES_DOSSIER --------------------------
		__attribute__((noinline, used)) void NkPlantageEssaiNul() {
			*gNul = 1;
		}
		__attribute__((noinline, used)) int NkPlantageEssaiPile(int n) {
			volatile char tampon[4096];
			tampon[0] = static_cast<char>(n);
			const int r = (gNul == nullptr) ? NkPlantageEssaiPile(n + 1) : 0; // gNul reste nul : la recursion ne finit pas
			return r + tampon[0];
		}
		__attribute__((noinline, used)) void NkPlantageEssaiTas() {
			HANDLE tas = GetProcessHeap();
			char *p = static_cast<char *>(HeapAlloc(tas, 0, 32));
			char *q = static_cast<char *>(HeapAlloc(tas, 0, 32));
			for (int i = -16; i < 512 && p; ++i)
				p[i] = static_cast<char>(0xCC); // deborde sur l'en-tete du bloc, et sur le suivant
			if (q)
				HeapFree(tas, 0, q);
			if (p) {
				HeapFree(tas, 0, p);
				HeapFree(tas, 0, p); // et une liberation double
			}
		}
		__attribute__((noinline, used)) void NkPlantageEssaiAbort() {
			// EXCEPTION A LA GARDE std (08/12/2026, motivee) : l'essai `abort` doit passer par le VRAI abort() de la
			// bibliotheque C (c'est lui qui leve SIGABRT) ; la garde n'a pas de mecanisme d'exception, d'ou ce commentaire.
			abort();
		}
		__attribute__((noinline, used)) void NkPlantageEssaiFastfail() {
#if defined(__x86_64__)
			__asm__ __volatile__("int $0x29" : : "c"(7) : "memory");
#else
			RaiseFailFastException(nullptr, nullptr, 0);
#endif
		}
		__attribute__((noinline, used)) DWORD WINAPI NkPlantageEssaiFil(LPVOID) {
			NkPlantageEssaiNul(); // le meme essai, mais sur un fil de travail
			return 0;
		}

		struct NkEssai {
				wchar_t nom[24];
		};
		NkEssai gEssai;

		DWORD WINAPI FilEssai(LPVOID) {
			Sleep(800); // l'application a le temps d'ouvrir sa fenetre
			ULONG garantie = 64 * 1024;
			SetThreadStackGuarantee(&garantie);
			const wchar_t *e = gEssai.nom;
			if (Egal(e, L"nul"))
				NkPlantageEssaiNul();
			else if (Egal(e, L"pile"))
				NkPlantageEssaiPile(0);
			else if (Egal(e, L"tas"))
				NkPlantageEssaiTas();
			else if (Egal(e, L"abort"))
				NkPlantageEssaiAbort();
			else if (Egal(e, L"fastfail"))
				NkPlantageEssaiFastfail();
			else if (Egal(e, L"fil")) {
				HANDLE t = CreateThread(nullptr, 0, NkPlantageEssaiFil, nullptr, 0, nullptr);
				if (t)
					WaitForSingleObject(t, 20000);
			} else if (Egal(e, L"sortie0"))
				ExitProcess(0);
			else if (Egal(e, L"sortie1"))
				TerminateProcess(GetCurrentProcess(), 1);
			else if (Egal(e, L"sortie3"))
				ExitProcess(3);
			else if (Egal(e, L"sortie-1"))
				ExitProcess(0xFFFFFFFFu);
			else if (Egal(e, L"console"))
				TerminateProcess(GetCurrentProcess(), 0xC000013Au); // STATUS_CONTROL_C_EXIT : console fermee
			else if (Egal(e, L"fin-session")) {
				NkPlantage::FinDeSession();
				NkPlantageEssaiNul();
			} else if (Egal(e, L"fermeture")) {
				NkPlantage::FermetureEnCours();
				NkPlantageEssaiNul();
			}
			return 0;
		}

		/// Cherche `--essai-plantage=xxx` dans la ligne de commande ; copie xxx.
		bool LireEssai(const wchar_t *ligne, wchar_t *sortie, int cap) {
			const wchar_t *cle = L"--essai-plantage=";
			for (const wchar_t *p = ligne; *p; ++p) {
				int k = 0;
				while (cle[k] && p[k] == cle[k])
					++k;
				if (!cle[k]) {
					const wchar_t *v = p + k;
					int i = 0;
					while (v[i] && v[i] != L' ' && v[i] != L'"' && i < cap - 1) {
						sortie[i] = v[i];
						++i;
					}
					sortie[i] = 0;
					return i > 0;
				}
			}
			return false;
		}

		void HexAjouter(wchar_t *dst, int &n, ULONG_PTR v) {
			const wchar_t *h = L"0123456789abcdef";
			dst[n++] = L' ';
			bool debut = false;
			for (int s = static_cast<int>(sizeof(ULONG_PTR)) * 8 - 4; s >= 0; s -= 4) {
				const int d = static_cast<int>((v >> s) & 0xF);
				if (d || debut || s == 0) {
					dst[n++] = h[d];
					debut = true;
				}
			}
		}
		/// Sur un fil a part : donne ses poignees au compagnon (et a lui seul) et le lance.
		DWORD WINAPI FilLancement(LPVOID) {
			HANDLE moi = nullptr;
			DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(), &moi,
							PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE, FALSE, 0);
			wchar_t exe[MAX_PATH * 2];
			const DWORD ne = GetModuleFileNameW(nullptr, exe, MAX_PATH * 2);
			if (!moi || ne == 0 || ne >= MAX_PATH * 2) {
				InterlockedExchange(&gAbandon, 1);
				SetEvent(gPret);
				return 0;
			}
			HANDLE hs[4] = {gSection, gDemande, gLu, moi};
			const bool heriteTout = Mutation(L"herite-tout"); // temoin negatif : tout ce qui est heritable est donne au compagnon
			for (int i = 0; i < 4; ++i)
				SetHandleInformation(hs[i], HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
			wchar_t ligne[MAX_PATH * 2 + 200];
			int n = 0;
			ligne[n++] = L'"';
			for (DWORD i = 0; i < ne; ++i)
				ligne[n++] = exe[i];
			ligne[n++] = L'"';
			const wchar_t *opt = L" --nk-vigie";
			for (int i = 0; opt[i]; ++i)
				ligne[n++] = opt[i];
			HexAjouter(ligne, n, static_cast<ULONG_PTR>(gP->pid));
			for (int i = 0; i < 4; ++i)
				HexAjouter(ligne, n, reinterpret_cast<ULONG_PTR>(hs[i]));
			ligne[n] = 0;

			alignas(16) char liste[256];
			SIZE_T taille = 0;
			InitializeProcThreadAttributeList(nullptr, 1, 0, &taille);
			STARTUPINFOEXW si;
			for (SIZE_T i = 0; i < sizeof(si); ++i)
				reinterpret_cast<char *>(&si)[i] = 0;
			si.StartupInfo.cb = sizeof(si);
			bool liste_ok = false;
			if (!heriteTout && taille > 0 && taille <= sizeof(liste)) {
				si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(liste);
				liste_ok = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &taille) &&
						   UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, hs, sizeof(hs), nullptr, nullptr);
			}
			PROCESS_INFORMATION pi;
			for (SIZE_T i = 0; i < sizeof(pi); ++i)
				reinterpret_cast<char *>(&pi)[i] = 0;
			bool lance = false;
			if (liste_ok) {
				// DETACHED_PROCESS : ni console ni fenetre ; CREATE_DEFAULT_ERROR_MODE : le compagnon n'herite pas de nos reglages
				lance = CreateProcessW(exe, ligne, nullptr, nullptr, TRUE, EXTENDED_STARTUPINFO_PRESENT | DETACHED_PROCESS | CREATE_DEFAULT_ERROR_MODE,
									   nullptr, nullptr, &si.StartupInfo, &pi) != 0;
				DeleteProcThreadAttributeList(si.lpAttributeList);
			} else if (heriteTout) {
				si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
				si.StartupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
				si.StartupInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
				si.StartupInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
				lance = CreateProcessW(exe, ligne, nullptr, nullptr, TRUE, DETACHED_PROCESS, nullptr, nullptr, &si.StartupInfo, &pi) != 0;
			}
			for (int i = 0; i < 4; ++i)
				SetHandleInformation(hs[i], HANDLE_FLAG_INHERIT, 0); // jamais donnes a un autre processus enfant de l'application
			CloseHandle(moi);
			if (lance) {
				CloseHandle(pi.hThread);
				gVigie = pi.hProcess;
			} else
				InterlockedExchange(&gAbandon, 1);
			SetEvent(gPret);
			return 0;
		}
	} // namespace

	bool NkPlantage::EstCompagnon(int *code) {
		return NkPlantageVigie(code);
	}

	void NkPlantage::Activer(const char *nom, const char *version, const wchar_t *phrase) {
		if (gP || EnvVaut(L"NK_SANS_VIGIE", L'1'))
			return;
		const bool test = EnvPosee(L"NK_PLANTAGES_DOSSIER");
		if (!test && EnvVaut(L"NK_FENETRE_CACHEE", L'1'))
			return; // les bancs et les rendus sans fenetre n'ont pas de compagnon
		if (IsDebuggerPresent() || Mutation(L"sans-vigie"))
			return; // sous debogueur : le debogueur voit le plantage ; la mutation « sans-vigie » est le temoin negatif du banc
		LARGE_INTEGER f, t0, t1;
		QueryPerformanceFrequency(&f);
		QueryPerformanceCounter(&t0);

		gSection = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 16384, nullptr);
		if (!gSection)
			return;
		gP = static_cast<NkPlantagePartage *>(MapViewOfFile(gSection, FILE_MAP_ALL_ACCESS, 0, 0, 0));
		if (!gP) {
			CloseHandle(gSection);
			gSection = nullptr;
			return;
		}
		gP->magie = 0x4B4E504Cu;
		gP->pid = GetCurrentProcessId();
		CopierChar(gP->nom, nom ? nom : "application", 64);
		CopierChar(gP->version, version ? version : "", 32);
		CopierWide(gP->commande, GetCommandLineW(), 1024);
		CopierWide(gP->phrase, phrase ? phrase : L"", 256);
		wchar_t essai[24];
		essai[0] = 0;
		if (test && LireEssai(GetCommandLineW(), essai, 24)) {
			gP->essai = 1;
			CopierWide(gEssai.nom, essai, 24);
		}

		gDemande = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		gLu = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		gPret = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		if (!gDemande || !gLu || !gPret) {
			gP = nullptr; // la section reste ouverte : un coup de memoire perdu, sans importance
			return;
		}
		// Le lancement du compagnon (CreateProcess d'un gros exe : 5 a 12 ms) se fait sur un fil a part : l'application
		// ne paie que la section, les evenements et la capture. Un malheur avant la fin du lancement attend `gPret`.
		HANDLE fl = CreateThread(nullptr, 0, FilLancement, nullptr, 0, nullptr);
		if (!fl) {
			gP = nullptr;
			return;
		}
		CloseHandle(fl);

		SetUnhandledExceptionFilter(Filtre);
		AddVectoredExceptionHandler(1, Veh);
		// EXCEPTION A LA GARDE std (08/12/2026, motivee) : signal(SIGABRT) est le SEUL moyen de voir un abort() de la
		// bibliotheque C ; le plan l'exige et la garde n'a pas de mecanisme d'exception, d'ou ce commentaire.
		signal(kSigAbrt, SurAbort);
		ULONG garantie = 64 * 1024;
		SetThreadStackGuarantee(&garantie); // le filtre doit pouvoir tourner apres un debordement de pile
		InterlockedExchange(&gActif, 1);

		if (gP->essai && gEssai.nom[0]) {
			HANDLE h = CreateThread(nullptr, 0, FilEssai, nullptr, 0, nullptr);
			if (h)
				CloseHandle(h);
		}
		QueryPerformanceCounter(&t1);
		gP->dureeActiverUs = static_cast<unsigned int>(((t1.QuadPart - t0.QuadPart) * 1000000LL) / f.QuadPart);
	}

	void NkPlantage::PoserRelance(const char *args) {
		if (!gP)
			return;
		wchar_t w[512];
		w[0] = 0;
		if (args && *args)
			MultiByteToWideChar(CP_UTF8, 0, args, -1, w, 512);
		w[511] = 0;
		CopierWide(gP->relance, w, 512);
	}

	void NkPlantage::Noter(const char *libelleConstant) {
		if (!gP)
			return;
		const long n = InterlockedIncrement(&gP->notesN) - 1;
		CopierChar(gP->notes[static_cast<unsigned long>(n) & 7u], libelleConstant, 64);
	}

	void NkPlantage::FermetureEnCours() {
		if (gP)
			InterlockedExchange(&gP->fermeture, 1);
	}

	void NkPlantage::FinDeSession() {
		if (gP)
			InterlockedExchange(&gP->finSession, 1);
	}

} // namespace nkentseu

#else // hors Windows : des replis vides

namespace nkentseu {

	bool NkPlantage::EstCompagnon(int *) {
		return false;
	}
	void NkPlantage::Activer(const char *, const char *, const wchar_t *) {
	}
	void NkPlantage::PoserRelance(const char *) {
	}
	void NkPlantage::Noter(const char *) {
	}
	void NkPlantage::FermetureEnCours() {
	}
	void NkPlantage::FinDeSession() {
	}

} // namespace nkentseu

#endif
