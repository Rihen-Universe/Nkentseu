// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkOutput.cpp
// =============================================================================
// Description :
//   Voir NkOutput.h : tampon par flux, politique de vidage de la libc, un appel
//   système par paquet, UTF-8 vers UTF-16 pour la console Windows.
//
// Date     : 2026-10-22
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "pch.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCore/Text/NkSnprintf.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <errno.h>
#include <unistd.h>
#endif
#if defined(__ANDROID__)
#include <android/log.h> // (10/12/2026) le journal du système : logcat
#endif
#if defined(__OHOS__)
// (11/12/2026) le journal du système sur HarmonyOS : hilog (lien hilog_ndk.z, NKCore.jenga). Sans lui, les
// lignes de NkSortie (celles du moteur et du joueur : « [joueur] dorsal graphique », « [Jeu] scène chargée »)
// n'arrivaient NULLE PART sur HarmonyOS, alors que logcat les a sur Android. Mesuré le 11/12 (NKORA dans
// l'émulateur) : 20 lignes « NkSortie » avec ce correctif, 0 sans. ATTENTION : les Print des SCRIPTS (« [nkora] ECRAN
// ... ») ne passent PAS par ici (NkJoueurAcheminerPrint, le logger, NkConsoleSink) et restaient absents de hilog le
// 11/12 : autre chantier. (Ancienne phrase, inexacte : « Sans lui, les Print des scripts d'un jeu Unkeny n'arrivaient
// NULLE PART sur HarmonyOS (UKBlob le 04/12, NKORA le 11/12 : aucune ligne « [nkora] ECRAN ... ») ».)
#include <hilog/log.h>
#endif
#include "NKPlatform/NkEnv.h" // (10/12/2026) la contre-épreuve du journal (NK_WS_MUTATION)

namespace nkentseu {

	namespace {

		// 64 Kio : seize fois le tampon de la CRT de Windows (4 Kio) et de la
		// glibc pour un fichier (4 à 8 Kio) : seize fois moins d'appels système.
		constexpr usize kMaxBufferSize = 64u * 1024u;

		enum NkStreamKind : int {
			NK_StreamKind_Unknown = 0,
			NK_StreamKind_Console = 1, // un terminal : vidé à chaque fin de ligne
			NK_StreamKind_File = 2,	   // un fichier ou un tube : vidé quand le tampon est plein
			NK_StreamKind_None = 3	   // pas de flux (application fenêtrée sans console)
		};

		// AUCUN constructeur : ces objets sont mis à zéro avant toute
		// initialisation dynamique, donc utilisables par le code qui écrit
		// pendant l'initialisation des autres variables globales.
		struct NkStreamState {
				char buffer[kMaxBufferSize];
				usize n;				  // octets retenus
				usize capacity;			  // 0 = pas encore fixée ; voir EffectiveCapacity
				bool capacitySet;		  // fixée par NkOutputSetBufferSize
				bool unbuffered;		  // capacité fixée à 0 : chaque appel va au système
				bool finished;			  // après la fin du programme : plus rien n'est retenu
				int kind;				  // Etat
				volatile long lock;		  // verrou rotatif minimal
				uint64 systemCalls;		  // appels système faits (pour les bancs)
				void *handle;			  // la poignée lue au dernier appel système
				unsigned char pending[4]; // console Windows : octets UTF-8 d'une séquence incomplète
				usize pendingCount;
				char line[1024]; // la ligne en cours, pour le journal du système
				usize lineLength;
		};

		// (10/12/2026) Le journal qui remplace celui de la plateforme (les bancs) ; nul : la
		// plateforme.
		NkOutputLogCallback gLogCallback = nullptr;
		void *gLogUserData = nullptr;

		NkStreamState gOutput;
		NkStreamState gError;

		NkStreamState &Select(NkStdStream stream) noexcept {
			return stream == NkStdStream::NK_StdStream_Error ? gError : gOutput;
		}

		// ── Le verrou ───────────────────────────────────────────────────────
		void Lock(NkStreamState &f) noexcept {
#if defined(_MSC_VER) && !defined(__clang__)
			while (_InterlockedExchange(&f.lock, 1) != 0) {
				YieldProcessor();
			}
#else
			while (__atomic_exchange_n(&f.lock, 1L, __ATOMIC_ACQUIRE) != 0) {
#if defined(__i386__) || defined(__x86_64__)
				__builtin_ia32_pause();
#elif defined(__aarch64__) || defined(__arm__)
				__asm__ __volatile__("yield");
#endif
			}
#endif
		}

		void Unlock(NkStreamState &f) noexcept {
#if defined(_MSC_VER) && !defined(__clang__)
			_InterlockedExchange(&f.lock, 0);
#else
			__atomic_store_n(&f.lock, 0L, __ATOMIC_RELEASE);
#endif
		}

		usize Length(const char *text) noexcept {
			usize n = 0;
			while (text[n] != '\0')
				++n;
			return n;
		}

		void Copy(char *dst, const char *src, usize n) noexcept {
			for (usize i = 0; i < n; ++i)
				dst[i] = src[i];
		}

		bool ContainsNewline(const char *p, usize n) noexcept {
			for (usize i = 0; i < n; ++i) {
				if (p[i] == '\n')
					return true;
			}
			return false;
		}

		usize EffectiveCapacity(const NkStreamState &f) noexcept {
			if (f.unbuffered)
				return 0;
			if (f.capacitySet)
				return f.capacity;
			return kMaxBufferSize;
		}

		// ── L'appel système ─────────────────────────────────────────────────
#if defined(_WIN32)
		// Longueur du plus long préfixe fait de séquences UTF-8 COMPLÈTES : une
		// séquence coupée en deux attend la suite au prochain appel.
		usize CompletePrefixLength(const char *p, usize n) noexcept {
#if defined(NK_OUTPUT_MUTATION_BLIND_SPLIT)
			// Contre-épreuve du banc (bancs/banc_output_libc.cpp, opération
			// « console ») : on coupe sans regarder, le « é » à cheval sur deux
			// blocs doit alors se relire FAUX. Jamais défini dans le produit.
			(void)p;
			return n;
#endif
			usize start = n;
			for (usize step = 0; step < 4 && start > 0; ++step) {
				--start;
				const unsigned char c = (unsigned char)p[start];
				if ((c & 0xC0) != 0x80) { // un octet de tête (ou ASCII)
					usize expected = 1;
					if ((c & 0xE0) == 0xC0)
						expected = 2;
					else if ((c & 0xF0) == 0xE0)
						expected = 3;
					else if ((c & 0xF8) == 0xF0)
						expected = 4;
					return (start + expected > n) ? start : n;
				}
			}
			return n;
		}

		bool WriteConsoleUtf8(NkStreamState &f, HANDLE h, const char *p, usize n) noexcept {
			constexpr usize kBlockSize = 2048;
			char block[kBlockSize + 4];
			wchar_t wide[kBlockSize + 4];
			while (n > 0) {
				usize k = 0;
				for (usize i = 0; i < f.pendingCount; ++i)
					block[k++] = (char)f.pending[i];
				f.pendingCount = 0;
				const usize take = (n < kBlockSize - k) ? n : kBlockSize - k;
				Copy(block + k, p, take);
				k += take;
				p += take;
				n -= take;
				const usize complete = CompletePrefixLength(block, k);
				for (usize i = complete; i < k; ++i)
					f.pending[f.pendingCount++] = (unsigned char)block[i];
				if (complete == 0)
					continue;
				const int nl = MultiByteToWideChar(CP_UTF8, 0, block, (int)complete, wide, (int)(kBlockSize + 4));
				int done = 0;
				while (done < nl) {
					DWORD written = 0;
					if (!WriteConsoleW(h, wide + done, (DWORD)(nl - done), &written, nullptr) || written == 0)
						return false;
					++f.systemCalls;
					done += (int)written;
				}
			}
			return true;
		}
#endif

		// ── (10/12/2026) Le journal du système ─────────────
		// Actif sur Android (logcat), ou quand un banc branche son rappel ; jamais sous la contre-épreuve.
		bool IsLogActive() noexcept {
			static int mutation = -1; // lue une fois : -1 inconnue, 0 non, 1 oui
			if (mutation < 0) {
				const char *v = env::GetEnvVar("NK_WS_MUTATION");
				const char *m = "sortie-sans-journal-systeme";
				usize i = 0;
				while (v != nullptr && v[i] != '\0' && v[i] == m[i])
					++i;
				mutation = (v != nullptr && v[i] == '\0' && m[i] == '\0') ? 1 : 0;
			}
			if (mutation == 1)
				return false;
			// (11/12/2026) HarmonyOS aussi (hilog). Avant : « #if defined(__ANDROID__) ».
#if defined(__ANDROID__) || defined(__OHOS__)
			return true;
#else
			return gLogCallback != nullptr;
#endif
		}

		void FlushLineToLog(NkStreamState &f, NkStdStream stream) noexcept {
			f.line[f.lineLength] = '\0';
			f.lineLength = 0;
			if (gLogCallback != nullptr) {
				gLogCallback(gLogUserData, stream, f.line);
				return;
			}
#if defined(__ANDROID__)
			__android_log_write(stream == NkStdStream::NK_StdStream_Error ? ANDROID_LOG_WARN : ANDROID_LOG_INFO,
								"NkSortie", f.line);
#elif defined(__OHOS__)
			// (11/12/2026) Même étiquette que sur Android. Domaine 0x3200 et %{public}s : comme NKLogger
			// (NkConsoleSink.cpp) ; sans %{public}, hilog remplace la ligne par <private>.
			OH_LOG_Print(LOG_APP, stream == NkStdStream::NK_StdStream_Error ? LOG_WARN : LOG_INFO, 0x3200, "NkSortie",
						 "%{public}s", f.line);
#endif
		}

		// Les octets qui partent au système partent AUSSI au journal, ligne par ligne (le retour chariot est ôté ; une
		// ligne plus longue que le tampon part en morceaux de 1 023 octets : rien n'est perdu).
		void LogBytes(NkStreamState &f, NkStdStream stream, const char *p, usize n) noexcept {
			if (n == 0 || !IsLogActive())
				return;
			for (usize i = 0; i < n; ++i) {
				const char c = p[i];
				if (c == '\n') {
					FlushLineToLog(f, stream);
					continue;
				}
				if (c == '\r')
					continue;
				f.line[f.lineLength++] = c;
				if (f.lineLength + 1 >= sizeof(f.line))
					FlushLineToLog(f, stream);
			}
		}

		bool WriteToSystem(NkStreamState &f, NkStdStream stream, const char *p, usize n) noexcept {
			LogBytes(f, stream, p, n); // avant l'appel système, qui peut aller nulle part
#if defined(_WIN32)
			// La poignée se relit à chaque fois : AllocConsole (NKWindow en Debug)
			// remplace les poignées standard après le démarrage.
			HANDLE h = GetStdHandle(stream == NkStdStream::NK_StdStream_Error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
			if ((void *)h != f.handle || f.kind == NK_StreamKind_Unknown) {
				f.handle = (void *)h;
				DWORD mode = 0;
				if (h == nullptr || h == INVALID_HANDLE_VALUE)
					f.kind = NK_StreamKind_None;
				else if (GetFileType(h) == FILE_TYPE_CHAR && GetConsoleMode(h, &mode))
					f.kind = NK_StreamKind_Console;
				else
					f.kind = NK_StreamKind_File;
			}
			if (f.kind == NK_StreamKind_None)
				return true; // comme la CRT d'une application fenêtrée : écrit nulle part, sans erreur
			if (f.kind == NK_StreamKind_Console)
				return WriteConsoleUtf8(f, h, p, n);
			while (n > 0) {
				const DWORD chunk = n > 0x40000000u ? 0x40000000u : (DWORD)n;
				DWORD written = 0;
				if (!WriteFile(h, p, chunk, &written, nullptr))
					return false;
				++f.systemCalls;
				p += written;
				n -= written;
			}
			return true;
#else
			const int fd = stream == NkStdStream::NK_StdStream_Error ? 2 : 1;
			if (f.kind == NK_StreamKind_Unknown)
				f.kind = isatty(fd) ? NK_StreamKind_Console : NK_StreamKind_File;
			while (n > 0) {
				const ssize_t r = write(fd, p, n);
				if (r < 0) {
					if (errno == EINTR)
						continue;
					return false;
				}
				++f.systemCalls;
				p += r;
				n -= (usize)r;
			}
			return true;
#endif
		}

		bool Flush(NkStreamState &f, NkStdStream stream) noexcept {
			if (f.n == 0)
				return true;
			const usize n = f.n;
			f.n = 0;
			return WriteToSystem(f, stream, f.buffer, n);
		}

		// L'état du flux doit être connu pour décider du vidage.
		void ResolveKind(NkStreamState &f, NkStdStream stream) noexcept {
			if (f.kind == NK_StreamKind_Unknown)
				WriteToSystem(f, stream, "", 0);
		}

		// Le cœur : ajoute n octets, sous verrou.
		bool Append(NkStreamState &f, NkStdStream stream, const char *p, usize n) noexcept {
			const usize cap = f.finished ? 0 : EffectiveCapacity(f);
			if (cap == 0 || n >= cap) {
				if (!Flush(f, stream))
					return false;
				return WriteToSystem(f, stream, p, n);
			}
			if (f.n + n > cap && !Flush(f, stream))
				return false;
			Copy(f.buffer + f.n, p, n);
			f.n += n;
			return true;
		}

		// La politique de fin d'appel : l'erreur ne retient rien ; la console se
		// vide si une fin de ligne a été écrite.
		bool EndOfCall(NkStreamState &f, NkStdStream stream, bool hasNewline) noexcept {
			ResolveKind(f, stream);
			// avec un journal du système, chaque fin de ligne s'y lit tout de suite (pas au tampon
			// plein). Avant : if (flux == NkStdStream::Erreur || (hasNewline && f.etat == NK_StreamKind_Console))
			if (stream == NkStdStream::NK_StdStream_Error ||
				(hasNewline && (f.kind == NK_StreamKind_Console || IsLogActive())))
				return Flush(f, stream);
			return true;
		}

		// À la fin du programme, ce qui reste est écrit ; ensuite plus rien
		// n'est retenu (les destructeurs globaux qui écrivent encore passent
		// directement).
		struct NkExitFlusher {
				~NkExitFlusher() {
					NkFflushAll();
					gOutput.finished = true;
					gError.finished = true;
				}
		};

		NkExitFlusher gExitFlusher;

	} // namespace

	// (10/12/2026) Ce qui était retenu part d'abord au journal d'avant ; une ligne commencée ne passe
	// pas d'un journal à l'autre.
	void NkOutputSetLogCallback(NkOutputLogCallback callback, void *userData) noexcept {
		NkFflushAll();
		Lock(gOutput);
		Lock(gError);
		gLogCallback = callback;
		gLogUserData = userData;
		gOutput.lineLength = 0;
		gError.lineLength = 0;
		Unlock(gError);
		Unlock(gOutput);
	}

	int NkFputs(const char *text, NkStdStream stream) noexcept {
		if (text == nullptr)
			return -1;
		NkStreamState &f = Select(stream);
		const usize n = Length(text);
		Lock(f);
		bool ok = Append(f, stream, text, n);
		ok = EndOfCall(f, stream, ContainsNewline(text, n)) && ok;
		Unlock(f);
		return ok ? (int)(n & 0x7FFFFFFF) : -1;
	}

	int NkPuts(const char *text) noexcept {
		if (text == nullptr)
			return -1;
		NkStreamState &f = gOutput;
		const usize n = Length(text);
		Lock(f);
		bool ok = Append(f, NkStdStream::NK_StdStream_Output, text, n);
		ok = Append(f, NkStdStream::NK_StdStream_Output, "\n", 1) && ok;
		ok = EndOfCall(f, NkStdStream::NK_StdStream_Output, true) && ok;
		Unlock(f);
		return ok ? (int)((n + 1) & 0x7FFFFFFF) : -1;
	}

	int NkFputc(int c, NkStdStream stream) noexcept {
		NkStreamState &f = Select(stream);
		const char byte = (char)(unsigned char)c;
		Lock(f);
		bool ok = Append(f, stream, &byte, 1);
		ok = EndOfCall(f, stream, byte == '\n') && ok;
		Unlock(f);
		return ok ? (int)(unsigned char)c : -1;
	}

	usize NkFwrite(const void *data, usize size, NkStdStream stream) noexcept {
		if (data == nullptr || size == 0)
			return 0;
		NkStreamState &f = Select(stream);
		const char *p = (const char *)data;
		Lock(f);
		bool ok = Append(f, stream, p, size);
		ok = EndOfCall(f, stream, ContainsNewline(p, size)) && ok;
		Unlock(f);
		return ok ? size : 0;
	}

	int NkFflush(NkStdStream stream) noexcept {
		NkStreamState &f = Select(stream);
		Lock(f);
		const bool ok = Flush(f, stream);
		Unlock(f);
		return ok ? 0 : -1;
	}

	void NkFflushAll() noexcept {
		NkFflush(NkStdStream::NK_StdStream_Output);
		NkFflush(NkStdStream::NK_StdStream_Error);
	}

	int NkVfprintf(NkStdStream stream, const char *format, va_list args) noexcept {
		if (format == nullptr)
			return -1;
		NkStreamState &f = Select(stream);
		Lock(f);
		const usize cap = f.finished ? 0 : EffectiveCapacity(f);

		// Le chemin rapide : formater DIRECTEMENT dans le tampon du flux, sans
		// copie intermédiaire (ce que fait la libc).
		if (cap > 0) {
			for (int attempt = 0; attempt < 2; ++attempt) {
				const usize available = cap - f.n;
				va_list argsCopy;
				va_copy(argsCopy, args);
				const int n = NkVsnprintf(f.buffer + f.n, available, format, argsCopy);
				va_end(argsCopy);
				if (n < 0) {
					Unlock(f);
					return -1;
				}
				if ((usize)n < available) { // tout tient, '\0' compris
					const bool hasNewline = ContainsNewline(f.buffer + f.n, (usize)n);
					f.n += (usize)n;
					const bool ok = EndOfCall(f, stream, hasNewline);
					Unlock(f);
					return ok ? n : -1;
				}
				if ((usize)n >= cap || !Flush(f, stream))
					break; // trop grand pour le tampon : le chemin lent
			}
		}

		// Le chemin lent : un texte plus grand que le tampon, ou pas de tampon.
		va_list argsCopy;
		va_copy(argsCopy, args);
		const int n = NkVsnprintf(nullptr, 0, format, argsCopy);
		va_end(argsCopy);
		if (n < 0) {
			Unlock(f);
			return -1;
		}
		char *heapBuffer = new char[(usize)n + 1];
		NkVsnprintf(heapBuffer, (usize)n + 1, format, args);
		bool ok = Flush(f, stream) && WriteToSystem(f, stream, heapBuffer, (usize)n);
		delete[] heapBuffer;
		Unlock(f);
		return ok ? n : -1;
	}

	int NkFprintf(NkStdStream stream, const char *format, ...) noexcept {
		va_list args;
		va_start(args, format);
		const int n = NkVfprintf(stream, format, args);
		va_end(args);
		return n;
	}

	int NkPrintfOutput(const char *format, ...) noexcept {
		va_list args;
		va_start(args, format);
		const int n = NkVfprintf(NkStdStream::NK_StdStream_Output, format, args);
		va_end(args);
		return n;
	}

	void NkOutputSetBufferSize(NkStdStream stream, usize size) noexcept {
		NkStreamState &f = Select(stream);
		Lock(f);
		Flush(f, stream);
		f.capacitySet = true;
		f.unbuffered = size == 0;
		f.capacity = size > kMaxBufferSize ? kMaxBufferSize : size;
		Unlock(f);
	}

	uint64 NkOutputSystemCallCount(NkStdStream stream) noexcept {
		return Select(stream).systemCalls;
	}

} // namespace nkentseu
