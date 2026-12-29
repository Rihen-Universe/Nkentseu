// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_disk_flush.cpp
// =============================================================================
// Description :
//   NkFile::Flush rend le résultat de fflush, NkFile::Sync pousse jusqu'au disque
//   (25/12/2026, pour l'écriture sûre des points de sauvegarde de NKGpt).
// Avant : Flush était void (un vidage refusé passait inaperçu) et Sync n'existait pas.
// Panne réelle, sans crochet : sous Windows, une autre poignée verrouille le premier mégaoctet du fichier
// (LockFileEx) : Write passe dans le tampon, le vidage est refusé ; sous Linux, /dev/full.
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
	NkString NkTvRoot() {
		const NkString root = NkPath::GetTempDirectory().ToString() + "/nk_fs_disk_flush";
		NkDirectory::CreateRecursive(root.CStr());
		return root;
	}

	/**
	 * @brief Cent octets connus, plus petits que le tampon de fwrite.
	 * @return Les octets.
	 */
	NkVector<nk_uint8> NkTvData() {
		NkVector<nk_uint8> data;
		for (int i = 0; i < 100; ++i)
			data.PushBack((nk_uint8)(255 - i));
		return data;
	}

	/**
	 * @class NkTvFault
	 * @brief Une cible dont le vidage échouera (verrou de plage sous Windows, /dev/full sous Linux), rendue à la fin.
	 */
	class NkTvFault {
		public:
			/**
			 * @brief Prépare la cible.
			 * @param name Le nom du fichier dans le dossier du banc (Windows).
			 */
			explicit NkTvFault(const char *name) {
#if defined(_WIN32)
				mPath = NkTvRoot() + "/" + name;
				NkVector<nk_uint8> empty;
				NkFile::WriteAllBytes(mPath.CStr(), empty);
				mHandle = CreateFileA(mPath.CStr(), GENERIC_READ | GENERIC_WRITE,
									  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
									  FILE_ATTRIBUTE_NORMAL, nullptr);
				if (mHandle != INVALID_HANDLE_VALUE) {
					OVERLAPPED ov = {};
					mReady = LockFileEx(mHandle, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1u << 20, 0,
										&ov) != 0;
				}
#elif defined(__linux__)
				(void)name;
				mPath = "/dev/full";
				mReady = NkFile::Exists(mPath.CStr());
#else
				(void)name;
#endif
			}

			~NkTvFault() {
#if defined(_WIN32)
				if (mHandle != INVALID_HANDLE_VALUE) {
					if (mReady) {
						OVERLAPPED ov = {};
						UnlockFileEx(mHandle, 0, 1u << 20, 0, &ov);
					}
					CloseHandle(mHandle);
				}
				NkFile::Delete(mPath.CStr());
#endif
			}

			/**
			 * @brief La panne est-elle en place ?
			 * @return true si le verrou est pris (Windows) ou si /dev/full existe (Linux).
			 */
			bool Ready() const {
				return mReady;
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
			bool mReady = false;
#if defined(_WIN32)
			HANDLE mHandle = INVALID_HANDLE_VALUE;
#endif
	};

} // namespace

// 1. Flush : Write accepte les octets dans le tampon, le système refuse le vidage : Flush le dit.
TEST_CASE(NKFileSystemDiskFlush, FlushReportsFailure) {
	NkTvFault fault("flush.bin");
	ASSERT_TRUE(fault.Ready());
	NkFile f(fault.Path().CStr(), NkFileMode::NK_FileMode_Write_Binary);
	ASSERT_TRUE(f.IsOpen());
	const NkVector<nk_uint8> data = NkTvData();
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)f.Write(data.Data(), data.Size()));
	ASSERT_FALSE(f.Flush());
	f.Close();
}

// 2. Sync : même panne, même verdict.
TEST_CASE(NKFileSystemDiskFlush, SyncReportsFailure) {
	NkTvFault fault("sync.bin");
	ASSERT_TRUE(fault.Ready());
	NkFile f(fault.Path().CStr(), NkFileMode::NK_FileMode_Write_Binary);
	ASSERT_TRUE(f.IsOpen());
	const NkVector<nk_uint8> data = NkTvData();
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)f.Write(data.Data(), data.Size()));
	ASSERT_FALSE(f.Sync());
	f.Close();
}

// 3. Témoin : sans panne, Sync réussit et une autre lecture voit les octets AVANT la fermeture de l'écrivain.
TEST_CASE(NKFileSystemDiskFlush, SyncControl) {
	const NkString path = NkTvRoot() + "/temoin.bin";
	const NkVector<nk_uint8> data = NkTvData();
	NkFile f(path.CStr(), NkFileMode::NK_FileMode_Write_Binary);
	ASSERT_TRUE(f.IsOpen());
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)f.Write(data.Data(), data.Size()));
	ASSERT_TRUE(f.Sync());
	const NkVector<nk_uint8> reread = NkFile::ReadAllBytes(path.CStr());
	ASSERT_EQUAL((nk_uint64)data.Size(), (nk_uint64)reread.Size());
	nk_size mismatchCount = 0;
	for (nk_size i = 0; i < data.Size() && i < reread.Size(); ++i)
		mismatchCount += (data[i] != reread[i]) ? 1u : 0u;
	ASSERT_EQUAL((nk_uint64)0, (nk_uint64)mismatchCount);
	ASSERT_TRUE(f.Flush());
	ASSERT_TRUE(f.Close());
	NkFile::Delete(path.CStr());
}

// 4. Fichier fermé : ni Flush ni Sync ne prétendent avoir vidé quoi que ce soit.
TEST_CASE(NKFileSystemDiskFlush, ClosedFile) {
	NkFile f;
	ASSERT_FALSE(f.IsOpen());
	ASSERT_FALSE(f.Flush());
	ASSERT_FALSE(f.Sync());
}
