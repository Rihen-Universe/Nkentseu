// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFileExclusive.cpp
// =============================================================================
// Description :
//   Création exclusive d'un fichier (voir NkFileExclusive.h).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "pch.h"
#include "NKFileSystem/NkFileExclusive.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

#if defined(_WIN32)
#include <windows.h>
#include "NKFileSystem/NkFsLarge.h" // chemin UTF-8 vers l'API large, règle commune du module
#else
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace nkentseu {

	namespace {
		/// Égalité de deux chaînes C (sans la bibliothèque standard).
		bool NkFeEqual(const char *a, const char *b) {
			if (!a || !b)
				return false;
			for (; *a && *b && *a == *b; ++a, ++b) {
			}
			return *a == 0 && *b == 0;
		}

		/// La contre-épreuve : un test d'existence, puis une écriture ordinaire. Entre les deux, un autre processus
		/// peut voir le nom libre lui aussi : deux « gagnants ». C'est l'erreur que la vraie fonction évite.
		NkCreateExclusiveResult NkFeNonAtomic(const char *path, const void *data, usize size) {
			if (NkFile::Exists(path))
				return NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists;
			NkFile f(path, NkFileMode::NK_FileMode_Write_Binary);
			if (!f.IsOpen())
				return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;
			if (size > 0 && f.Write(data, size) != size)
				return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Created;
		}
	} // namespace

	bool NkFileExclusiveMutation() {
		// Lue une fois : la variable ne change pas pendant la vie d'un processus de banc.
		static int state = -1;
		if (state < 0)
			state = NkFeEqual(env::GetEnvVar("NK_FS_MUTATION"), "exclusif-non-atomique") ? 1 : 0;
		return state == 1;
	}

	NkCreateExclusiveResult NkFileCreateExclusive(const char *path, const void *data, usize size) {
		// Arguments invalides : échec immédiat, rien n'est créé.
		if (!path || !*path || (size > 0 && !data))
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;

		// Banc de contre-épreuve : la variante non atomique prend la place de la vraie.
		if (NkFileExclusiveMutation())
			return NkFeNonAtomic(path, data, size);

		const unsigned char *p = static_cast<const unsigned char *>(data);
		usize remaining = size;
		bool written = true;

#if defined(_WIN32)
		NkFsLarge large(path);
		if (!large.ok)
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;

		// CREATE_NEW : le système crée le fichier SEULEMENT si le nom est libre, en une opération.
		HANDLE h =
			CreateFileW(large.w, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (h == INVALID_HANDLE_VALUE) {
			const DWORD e = GetLastError();
			if (e == ERROR_FILE_EXISTS || e == ERROR_ALREADY_EXISTS)
				return NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists;
			// ERROR_ACCESS_DENIED vient aussi d'un DOSSIER de ce nom, ou d'un fichier en attente de suppression :
			// le nom est pris.
			if (e == ERROR_ACCESS_DENIED && GetFileAttributesW(large.w) != INVALID_FILE_ATTRIBUTES)
				return NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists;
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;
		}

		// Écriture par morceaux d'au plus 1 Gio (limite d'un appel WriteFile).
		while (remaining > 0) {
			const DWORD chunk = remaining > 0x40000000u ? 0x40000000u : static_cast<DWORD>(remaining);
			DWORD n = 0;
			if (!WriteFile(h, p, chunk, &n, nullptr) || n == 0) {
				written = false;
				break;
			}
			p += n;
			remaining -= n;
		}

		if (!CloseHandle(h))
			written = false;

		if (!written) {
			// Le fichier que CET appel vient de créer ne contient que des octets partiels de cet appel : on le retire,
			// pour que le nom redevienne libre (aucune donnée d'autrui n'est touchée).
			DeleteFileW(large.w);
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;
		}
		return NkCreateExclusiveResult::NK_CreateExclusiveResult_Created;
#else
		// O_CREAT | O_EXCL : le système crée le fichier SEULEMENT si le nom est libre, en une opération.
		const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
		if (fd < 0)
			return errno == EEXIST ? NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists
								   : NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;

		// Écriture jusqu'au dernier octet ; un appel interrompu (EINTR) est repris.
		while (remaining > 0) {
			const ssize_t n = write(fd, p, remaining);
			if (n < 0 && errno == EINTR)
				continue;
			if (n <= 0) {
				written = false;
				break;
			}
			p += n;
			remaining -= static_cast<usize>(n);
		}

		if (close(fd) != 0)
			written = false;

		if (!written) {
			// Même règle que sous Windows : seul le fichier partiel de CET appel est retiré.
			unlink(path);
			return NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed;
		}
		return NkCreateExclusiveResult::NK_CreateExclusiveResult_Created;
#endif
	}

} // namespace nkentseu
