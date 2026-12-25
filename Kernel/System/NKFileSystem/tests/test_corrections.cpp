// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_corrections.cpp — les défauts de NKFileSystem trouvés à la relecture du 24/12 et corrigés le 25/12
// (Tests/agents_14-10/refonte_defauts_trouves.md). Chaque cas est ROUGE avant sa correction, VERT après :
//   1. NkFile::ReadLine rend une ligne de plus de 4095 octets en un seul morceau ;
//   2. NkFile::ReadAll garde les octets nuls (le contenu complet, pas jusqu'au premier zéro) ;
//   3. NkFileSystem::GetRelativePath calcule un vrai chemin relatif ;
//   4. NkFileSystem::SetFileAttributes (Windows) ne perd pas les attributs qu'il ne gère pas ;
//   5. NkFileWatcher renseigne OldPath sur l'événement NK_RENAMED du nouveau nom (Windows).
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKFileSystem/NkPath.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFileSystem.h"
#include "NKFileSystem/NkFileWatcher.h"

#if defined(_WIN32)
	#include <windows.h>
#else
	#include <unistd.h>
#endif

using namespace nkentseu;

namespace {
	NkString NkTcRoot() {
		return NkPath::GetTempDirectory().ToString() + "/nk_fs_corrections";
	}

	void NkTcSleepMs(int ms) {
#if defined(_WIN32)
		Sleep(static_cast<DWORD>(ms));
#else
		usleep(static_cast<useconds_t>(ms) * 1000u);
#endif
	}
} // namespace

// 1. Une ligne de 10 000 octets : ReadLine la rend entière (avant : coupée à 4095), puis la ligne suivante.
TEST_CASE(NKFileSystemCorrections, ReadLineLongue) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/ligne_longue.txt";
	NkString longue;
	for (int i = 0; i < 10000; ++i) {
		longue += static_cast<char>('a' + (i % 26));
	}
	ASSERT_TRUE(NkFile::WriteAllText(path.CStr(), (longue + "\nfin\n").CStr()));
	NkFile f(path.CStr(), NkFileMode::NK_READ_BINARY);
	ASSERT_TRUE(f.IsOpen());
	const NkString l1 = f.ReadLine();
	ASSERT_EQUAL(static_cast<int>(l1.Length()), 10000);
	ASSERT_TRUE(l1 == longue);
	ASSERT_TRUE(f.ReadLine() == "fin");
	f.Close();
	NkFile::Delete(path.CStr());
}

// 2. Un fichier contenant des octets nuls : ReadAll rend la taille entière (avant : jusqu'au premier zéro).
TEST_CASE(NKFileSystemCorrections, ReadAllOctetsNuls) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/octets_nuls.bin";
	const char brut[] = {'a', 'b', '\0', 'c', 'd'};
	{
		NkFile w(path.CStr(), NkFileMode::NK_WRITE_BINARY);
		ASSERT_TRUE(w.IsOpen());
		ASSERT_EQUAL(static_cast<int>(w.Write(brut, 5)), 5);
	}
	NkFile r(path.CStr(), NkFileMode::NK_READ_BINARY);
	ASSERT_TRUE(r.IsOpen());
	const NkString tout = r.ReadAll();
	ASSERT_EQUAL(static_cast<int>(tout.Length()), 5);
	ASSERT_TRUE(tout.CStr()[3] == 'c');
	r.Close();
	NkFile::Delete(path.CStr());
}

// 3. Les chemins relatifs : même racine, remontée, racines différentes (rendu tel quel), identiques.
TEST_CASE(NKFileSystemCorrections, GetRelativePath) {
	ASSERT_TRUE(NkFileSystem::GetRelativePath("/a/b", "/a/b/c/d") == "c/d");
	ASSERT_TRUE(NkFileSystem::GetRelativePath("/a/b", "/a/c") == "../c");
	ASSERT_TRUE(NkFileSystem::GetRelativePath("/a/b/c", "/a") == "../..");
	ASSERT_TRUE(NkFileSystem::GetRelativePath("/a/b", "/a/b") == ".");
	ASSERT_TRUE(NkFileSystem::GetRelativePath("C:/x/y", "C:/x/z/f.txt") == "../z/f.txt");
	ASSERT_TRUE(NkFileSystem::GetRelativePath("C:/x", "D:/y") == "D:/y");
	ASSERT_TRUE(NkFileSystem::GetRelativePath(NkPath("/a/b"), NkPath("/a/b/c")) == "c");
}

#if defined(_WIN32)
// 4. Windows : un attribut que NkFileAttributes ne connaît pas (« non indexé ») survit à SetReadOnly
//    (avant : SetFileAttributes REMPLAÇAIT tous les attributs par les quatre gérés).
TEST_CASE(NKFileSystemCorrections, SetFileAttributesGardeLesAutres) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/attributs.txt";
	ASSERT_TRUE(NkFile::WriteAllText(path.CStr(), "x"));
	ASSERT_TRUE(SetFileAttributesA(path.CStr(), FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(path.CStr(), true));
	DWORD apres = GetFileAttributesA(path.CStr());
	ASSERT_TRUE((apres & FILE_ATTRIBUTE_READONLY) != 0);
	ASSERT_TRUE((apres & FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(path.CStr(), false));
	apres = GetFileAttributesA(path.CStr());
	ASSERT_TRUE((apres & FILE_ATTRIBUTE_READONLY) == 0);
	ASSERT_TRUE((apres & FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
	NkFile::Delete(path.CStr());
}

namespace {
	class NkTcRecorder : public NkFileWatcherCallback {
		public:
			static const int kMax = 64;
			NkFileChangeEvent events[kMax];
			volatile int count = 0;
			void OnFileChanged(const NkFileChangeEvent &event) override {
				if (count < kMax) {
					events[count] = event;
					count = count + 1;
				}
			}
	};
} // namespace

// 5. Windows : renommer un fichier surveillé donne, sur le NOUVEAU nom, un NK_RENAMED dont OldPath est l'ancien chemin.
TEST_CASE(NKFileSystemCorrections, WatcherOldPath) {
	const NkString dir = NkTcRoot() + "/surveille";
	NkDirectory::CreateRecursive(dir.CStr());
	const NkString ancien = dir + "/avant.txt";
	const NkString nouveau = dir + "/apres.txt";
	NkFile::Delete(ancien.CStr());
	NkFile::Delete(nouveau.CStr());
	ASSERT_TRUE(NkFile::WriteAllText(ancien.CStr(), "x"));

	NkTcRecorder rec;
	NkFileWatcher watcher(dir.CStr(), &rec, false);
	ASSERT_TRUE(watcher.Start());
	NkTcSleepMs(300);
	ASSERT_TRUE(NkFile::Move(ancien.CStr(), nouveau.CStr()));
	for (int i = 0; i < 40 && rec.count < 2; ++i) {
		NkTcSleepMs(100);
	}
	watcher.Stop();

	bool trouve = false;
	for (int i = 0; i < rec.count; ++i) {
		const NkFileChangeEvent &e = rec.events[i];
		if (e.Type == NkFileChangeType::NK_RENAMED && e.Path == nouveau) {
			trouve = (e.OldPath == ancien);
		}
	}
	ASSERT_TRUE(trouve);
	NkFile::Delete(nouveau.CStr());
}
#endif

// GetDriveInfo : la correspondance nom -> type ne dépend d'aucun disque de la machine.
TEST_CASE(NKFileSystemCorrections, TypeDepuisLeNom) {
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("NTFS") == NkFileSystemType::NK_NTFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("fat32") == NkFileSystemType::NK_FAT32);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("exFAT") == NkFileSystemType::NK_EXFAT);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ext4") == NkFileSystemType::NK_EXT4);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ext3") == NkFileSystemType::NK_EXT3);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("HFS+") == NkFileSystemType::NK_HFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("APFS") == NkFileSystemType::NK_APFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("CIFS") == NkFileSystemType::NK_NETWORK);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ReFS") == NkFileSystemType::NK_UNKNOW);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName(nullptr) == NkFileSystemType::NK_UNKNOW);
}
