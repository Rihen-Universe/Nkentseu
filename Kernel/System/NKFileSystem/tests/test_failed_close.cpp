// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_failed_close.cpp
// =============================================================================
// Description :
//   Une écriture dont la fermeture échoue n'est pas une écriture réussie (25/12/2026).
// Avant : NkFile::WriteAllBytes (et WriteAllText, AppendAllBytes, AppendAllText) rendait true dès que fwrite avait
// tout accepté dans son tampon ; le vidage sur le disque se fait à fclose, dont le retour était perdu : une
// écriture ratée (disque plein, plage verrouillée, erreur d'entrée-sortie) était annoncée réussie.
// La panne est simulée pour de vrai, sans crochet dans le code :
//   - Windows : une autre poignée verrouille le premier mégaoctet du fichier (LockFileEx) ; fopen("wb") et fwrite
//     passent, le vidage de fclose échoue (violation de verrou) ;
//   - Linux : /dev/full accepte l'ouverture et le tampon, refuse le vidage (ENOSPC).
// Témoin : sans verrou, la même écriture réussit et se relit à l'octet près.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>
#include "NKFileSystem/NkPath.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#if defined(_WIN32)
#include <windows.h>
#endif

using namespace nkentseu;

namespace {

	/**
	 * @brief Le dossier temporaire du banc (créé s'il manque).
	 * @return Son chemin.
	 */
	NkString NkTfRoot() {
		const NkString root = NkPath::GetTempDirectory().ToString() + "/nk_fs_failed_close";
		NkDirectory::CreateRecursive(root.CStr());
		return root;
	}

	/**
	 * @brief Cent octets connus, plus petits que le tampon de fwrite : c'est fclose qui les écrira.
	 * @return Les octets.
	 */
	NkVector<nk_uint8> NkTfData() {
		NkVector<nk_uint8> data;
		for (int i = 0; i < 100; ++i)
			data.PushBack((nk_uint8)(i * 7 + 3));
		return data;
	}

	/**
	 * @class NkTfFault
	 * @brief Prépare une cible dont le vidage échouera, et la rend à la fin (RAII).
	 */
	class NkTfFault {
		public:
			/**
			 * @brief Crée la cible vide puis la verrouille (Windows), ou désigne /dev/full (Linux).
			 * @param name Le nom du fichier dans le dossier du banc.
			 */
			explicit NkTfFault(const char *name) {
#if defined(_WIN32)
				mPath = NkTfRoot() + "/" + name;
				NkVector<nk_uint8> empty;
				NkFile::WriteAllBytes(mPath.CStr(), empty);
				mHandle = CreateFileA(mPath.CStr(), GENERIC_READ | GENERIC_WRITE,
									  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
									  FILE_ATTRIBUTE_NORMAL, nullptr);
				if (mHandle != INVALID_HANDLE_VALUE) {
					OVERLAPPED ov = {};
					mLocked = LockFileEx(mHandle, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1u << 20, 0,
										 &ov) != 0;
				}
#elif defined(__linux__)
				(void)name;
				mPath = "/dev/full";
				mLocked = NkFile::Exists(mPath.CStr());
#else
				(void)name;
#endif
			}

			~NkTfFault() {
#if defined(_WIN32)
				if (mHandle != INVALID_HANDLE_VALUE) {
					if (mLocked) {
						OVERLAPPED ov = {};
						UnlockFileEx(mHandle, 0, 1u << 20, 0, &ov);
					}
					CloseHandle(mHandle);
				}
				NkFile::Delete(mPath.CStr());
#endif
			}

			/**
			 * @brief La panne est-elle en place sur cette plateforme ?
			 * @return true si le verrou est pris (Windows) ou si /dev/full existe (Linux).
			 */
			bool Ready() const {
				return mLocked;
			}

			/**
			 * @brief Le chemin de la cible.
			 * @return Le chemin.
			 */
			const NkString &Path() const {
				return mPath;
			}

		private:
			NkString mPath;
			bool mLocked = false;
#if defined(_WIN32)
			HANDLE mHandle = INVALID_HANDLE_VALUE;
#endif
	};

} // namespace

// Témoin : sans panne, WriteAllBytes réussit et le fichier se relit à l'octet près.
TEST_CASE(NKFileSystemFailedClose, ControlWithoutFault) {
	const NkString path = NkTfRoot() + "/temoin.bin";
	const NkVector<nk_uint8> data = NkTfData();
	ASSERT_TRUE(NkFile::WriteAllBytes(path.CStr(), data));
	const NkVector<nk_uint8> reread = NkFile::ReadAllBytes(path.CStr());
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)reread.Size());
	nk_size mismatchCount = 0;
	for (nk_size i = 0; i < data.Size() && i < reread.Size(); ++i)
		mismatchCount += (data[i] != reread[i]) ? 1u : 0u;
	ASSERT_EQUAL((nk_uint64)0, (nk_uint64)mismatchCount);
	NkFile::Delete(path.CStr());
}

// 1. WriteAllBytes : le vidage échoue, l'écriture doit être annoncée ratée.
TEST_CASE(NKFileSystemFailedClose, WriteAllBytes) {
	NkTfFault fault("write_all_bytes.bin");
	ASSERT_TRUE(fault.Ready());
	ASSERT_FALSE(NkFile::WriteAllBytes(fault.Path().CStr(), NkTfData()));
}

// 2. WriteAllText : même panne, même verdict.
TEST_CASE(NKFileSystemFailedClose, WriteAllText) {
	NkTfFault fault("write_all_text.txt");
	ASSERT_TRUE(fault.Ready());
	ASSERT_FALSE(NkFile::WriteAllText(fault.Path().CStr(), "cent octets ne passeront pas le verrou"));
}

// 3. AppendAllBytes et AppendAllText : l'ajout en fin de fichier passe aussi par le tampon.
TEST_CASE(NKFileSystemFailedClose, AppendAll) {
	NkTfFault fault("append_all.bin");
	ASSERT_TRUE(fault.Ready());
	ASSERT_FALSE(NkFile::AppendAllBytes(fault.Path().CStr(), NkTfData()));
	ASSERT_FALSE(NkFile::AppendAllText(fault.Path().CStr(), "ajout refusé au vidage"));
}

// 4. Close rend l'échec du vidage à qui écrit lui-même (Write accepte, Close refuse), et reste idempotent.
TEST_CASE(NKFileSystemFailedClose, CloseReturnsFlushStatus) {
	NkTfFault fault("close.bin");
	ASSERT_TRUE(fault.Ready());
	NkFile f(fault.Path().CStr(), NkFileMode::NK_FileMode_Write_Binary);
	ASSERT_TRUE(f.IsOpen());
	const NkVector<nk_uint8> data = NkTfData();
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)f.Write(data.Data(), data.Size()));
	ASSERT_FALSE(f.Close());
	ASSERT_TRUE(f.Close()); // déjà fermé : rien à vider, rien d'échoué
}
