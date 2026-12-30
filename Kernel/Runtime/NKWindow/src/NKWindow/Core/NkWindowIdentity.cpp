// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWindowIdentity.cpp — voir NkWindowIdentity.h pour le pourquoi.
// (19/11/2026, NKCode 1.7.0) Repris du commit c17d825d (branche famille/maj-capture-aumid), la partie identite
// seule, relue : sans la bibliotheque standard (copies et recherches a la main, env::GetEnvVar), et une
// contre-epreuve de banc (NK_NKWINDOW_MUTATION=identite-unique : l'identifiant unique d'avant, pour tous).
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkEnv.h"
#include "NKWindow/Core/NkWindowIdentity.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#define NK_IDENTITY_WIN32 1
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shobjidl.h> // SetCurrentProcessExplicitAppUserModelID
#elif defined(__APPLE__)
#include <stdlib.h> // getprogname
#elif defined(__linux__) || defined(__ANDROID__)
#include <unistd.h> // readlink
#endif

namespace nkentseu {

	namespace {
		/// L'identifiant declare par l'application (vide = calcul par defaut).
		char gDeclared[129] = {};
		bool gSet = false;

		bool NkIsOn(char c) noexcept {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-';
		}

		/// Copie bornee, toujours terminee (la place de strncpy).
		void NkCopy(char *dst, usize size, const char *src) noexcept {
			usize i = 0;
			for (; src && src[i] && i + 1 < size; ++i)
				dst[i] = src[i];
			if (size > 0)
				dst[i] = 0;
		}

		bool NkEqual(const char *a, const char *b) noexcept {
			if (!a || !b)
				return false;
			while (*a && *a == *b) {
				++a;
				++b;
			}
			return *a == *b;
		}

#if defined(NK_IDENTITY_WIN32)
		NkString NkUtf8De(const wchar_t *w) {
			if (w == nullptr || w[0] == 0) {
				return NkString();
			}
			char buffer[1024] = {};
			const int n =
				WideCharToMultiByte(CP_UTF8, 0, w, -1, buffer, static_cast<int>(sizeof(buffer)), nullptr, nullptr);
			return n > 0 ? NkString(buffer) : NkString();
		}
#endif
	} // namespace

	void NkWindowDeclareIdentity(const char *identifier) noexcept {
		if (identifier == nullptr) {
			gDeclared[0] = 0;
			return;
		}
		NkCopy(gDeclared, sizeof(gDeclared), identifier);
	}

	NkString NkWindowExecutableName() noexcept {
		char path[1024] = {};
#if defined(NK_IDENTITY_WIN32)
		wchar_t w[MAX_PATH * 2] = {};
		const DWORD n = GetModuleFileNameW(nullptr, w, static_cast<DWORD>(sizeof(w) / sizeof(w[0])));
		if (n == 0) {
			return NkString();
		}
		const NkString u = NkUtf8De(w);
		NkCopy(path, sizeof(path), u.CStr());
#elif defined(__APPLE__)
		NkCopy(path, sizeof(path), getprogname());
#elif defined(__linux__) || defined(__ANDROID__)
		const ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
		if (n <= 0) {
			return NkString();
		}
		path[n] = 0;
#endif
		// Le dernier segment, sans extension.
		const char *start = path;
		for (const char *p = path; *p; ++p) {
			if (*p == '/' || *p == '\\') {
				start = p + 1;
			}
		}
		char name[256] = {};
		NkCopy(name, sizeof(name), start);
		char *point = nullptr;
		for (char *p = name; *p; ++p)
			if (*p == '.')
				point = p;
		if (point != nullptr && point != name) {
			*point = 0;
		}
		return NkString(name);
	}

	NkString NkWindowIdentitySegment(const char *name) noexcept {
		NkString s;
		if (name == nullptr) {
			return s;
		}
		int32 n = 0;
		for (const char *p = name; *p && n < 64; ++p, ++n) {
			s += NkIsOn(*p) ? *p : '-';
		}
		return s;
	}

	NkString NkWindowIdentityForExecutable(const char *nameExecutable) noexcept {
		const NkString seg = NkWindowIdentitySegment(nameExecutable);
		NkString id("Rihen.Nkentseu.");
		id += seg.Empty() ? NkString("Application") : seg;
		return id;
	}

	NkString NkWindowComputedIdentity() noexcept {
		// 1. L'environnement (promesse de l'ancien code : elle reste tenue).
		const char *var = env::GetEnvVar("NkAppUserModelID");
		usize lg = 0;
		while (var != nullptr && var[lg] != 0 && lg < 200)
			++lg;
		if (var != nullptr && lg > 0 && lg < 128) {
			return NkString(var);
		}
		// Contre-epreuve de banc : l'identifiant unique d'avant le 02/10, pour TOUS les executables.
		if (NkEqual(env::GetEnvVar("NK_NKWINDOW_MUTATION"), "identite-unique")) {
			return NkString("Rihen.Nkentseu.Pong");
		}
		// 2. Ce que l'application a declare.
		if (gDeclared[0] != 0) {
			return NkString(gDeclared);
		}
		// 3. Le nom de l'executable : deux exe distincts, deux identites.
		const NkString exe = NkWindowExecutableName();
		return NkWindowIdentityForExecutable(exe.CStr());
	}

	bool NkWindowApplyIdentity() noexcept {
		if (gSet) {
			return true;
		}
		gSet = true;
#if defined(NK_IDENTITY_WIN32)
		const NkString id = NkWindowComputedIdentity();
		wchar_t w[256] = {};
		if (MultiByteToWideChar(CP_UTF8, 0, id.CStr(), -1, w, 256) <= 0) {
			return false;
		}
		return SUCCEEDED(SetCurrentProcessExplicitAppUserModelID(w));
#else
		return true;
#endif
	}

	NkString NkWindowSetIdentity() noexcept {
#if defined(NK_IDENTITY_WIN32)
		PWSTR w = nullptr;
		if (FAILED(GetCurrentProcessExplicitAppUserModelID(&w)) || w == nullptr) {
			return NkString();
		}
		const NkString u = NkUtf8De(w);
		CoTaskMemFree(w);
		return u;
#else
		return NkString();
#endif
	}

} // namespace nkentseu
