// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_corrections.cpp
// =============================================================================
// Description :
//   Les défauts de NKFileSystem trouvés à la relecture du 24/12 et corrigés le 25/12
//   (Tests/agents_14-10/refonte_defauts_trouves.md). Chaque cas est ROUGE avant sa correction, VERT après :
//   1. NkFile::ReadLine rend une ligne de plus de 4095 octets en un seul morceau ;
//   2. NkFile::ReadAll garde les octets nuls (le contenu complet, pas jusqu'au premier zéro) ;
//   3. NkFileSystem::GetRelativePath calcule un vrai chemin relatif ;
//   4. NkFileSystem::SetFileAttributes (Windows) ne perd pas les attributs qu'il ne gère pas ;
//   5. NkFileWatcher renseigne OldPath sur l'événement NK_FileChangeType_Renamed du nouveau nom (Windows).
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
TEST_CASE(NKFileSystemCorrections, ReadLineLong) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/ligne_longue.txt";
	NkString longText;
	for (int i = 0; i < 10000; ++i) {
		longText += static_cast<char>('a' + (i % 26));
	}
	ASSERT_TRUE(NkFile::WriteAllText(path.CStr(), (longText + "\nfin\n").CStr()));
	NkFile f(path.CStr(), NkFileMode::NK_FileMode_Read_Binary);
	ASSERT_TRUE(f.IsOpen());
	const NkString l1 = f.ReadLine();
	ASSERT_EQUAL(static_cast<int>(l1.Length()), 10000);
	ASSERT_TRUE(l1 == longText);
	ASSERT_TRUE(f.ReadLine() == "fin");
	f.Close();
	NkFile::Delete(path.CStr());
}

// 2. Un fichier contenant des octets nuls : ReadAll rend la taille entière (avant : jusqu'au premier zéro).
TEST_CASE(NKFileSystemCorrections, ReadAllNullBytes) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/octets_nuls.bin";
	const char raw[] = {'a', 'b', '\0', 'c', 'd'};
	{
		NkFile w(path.CStr(), NkFileMode::NK_FileMode_Write_Binary);
		ASSERT_TRUE(w.IsOpen());
		ASSERT_EQUAL(static_cast<int>(w.Write(raw, 5)), 5);
	}
	NkFile r(path.CStr(), NkFileMode::NK_FileMode_Read_Binary);
	ASSERT_TRUE(r.IsOpen());
	const NkString allText = r.ReadAll();
	ASSERT_EQUAL(static_cast<int>(allText.Length()), 5);
	ASSERT_TRUE(allText.CStr()[3] == 'c');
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
TEST_CASE(NKFileSystemCorrections, SetFileAttributesKeepsOthers) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/attributs.txt";
	ASSERT_TRUE(NkFile::WriteAllText(path.CStr(), "x"));
	ASSERT_TRUE(SetFileAttributesA(path.CStr(), FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(path.CStr(), true));
	DWORD attributesAfter = GetFileAttributesA(path.CStr());
	ASSERT_TRUE((attributesAfter & FILE_ATTRIBUTE_READONLY) != 0);
	ASSERT_TRUE((attributesAfter & FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(path.CStr(), false));
	attributesAfter = GetFileAttributesA(path.CStr());
	ASSERT_TRUE((attributesAfter & FILE_ATTRIBUTE_READONLY) == 0);
	ASSERT_TRUE((attributesAfter & FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) != 0);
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

// 5. Windows : renommer un fichier surveillé donne, sur le NOUVEAU nom, un NK_FileChangeType_Renamed dont OldPath est
// l'ancien chemin.
TEST_CASE(NKFileSystemCorrections, WatcherOldPath) {
	const NkString dir = NkTcRoot() + "/surveille";
	NkDirectory::CreateRecursive(dir.CStr());
	const NkString oldPath = dir + "/avant.txt";
	const NkString newPath = dir + "/apres.txt";
	NkFile::Delete(oldPath.CStr());
	NkFile::Delete(newPath.CStr());
	ASSERT_TRUE(NkFile::WriteAllText(oldPath.CStr(), "x"));

	NkTcRecorder rec;
	NkFileWatcher watcher(dir.CStr(), &rec, false);
	ASSERT_TRUE(watcher.Start());
	NkTcSleepMs(300);
	ASSERT_TRUE(NkFile::Move(oldPath.CStr(), newPath.CStr()));
	for (int i = 0; i < 40 && rec.count < 2; ++i) {
		NkTcSleepMs(100);
	}
	watcher.Stop();

	bool found = false;
	for (int i = 0; i < rec.count; ++i) {
		const NkFileChangeEvent &e = rec.events[i];
		if (e.Type == NkFileChangeType::NK_FileChangeType_Renamed && e.Path == newPath) {
			found = (e.OldPath == oldPath);
		}
	}
	ASSERT_TRUE(found);
	NkFile::Delete(newPath.CStr());
}
#endif

// GetDriveInfo : la correspondance nom -> type ne dépend d'aucun disque de la machine.
TEST_CASE(NKFileSystemCorrections, TypeFromName) {
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("NTFS") == NkFileSystemType::NK_FileSystemType_NTFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("fat32") == NkFileSystemType::NK_FileSystemType_FAT32);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("exFAT") == NkFileSystemType::NK_FileSystemType_ExFAT);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ext4") == NkFileSystemType::NK_FileSystemType_Ext4);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ext3") == NkFileSystemType::NK_FileSystemType_Ext3);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("HFS+") == NkFileSystemType::NK_FileSystemType_HFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("APFS") == NkFileSystemType::NK_FileSystemType_APFS);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("CIFS") == NkFileSystemType::NK_FileSystemType_Network);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName("ReFS") == NkFileSystemType::NK_FileSystemType_Unknown);
	ASSERT_TRUE(NkFileSystem::GetFileSystemTypeFromName(nullptr) == NkFileSystemType::NK_FileSystemType_Unknown);
}

// =============================================================================
//  Suite du 25/12 (Linux, banc WSL) : les défauts qui attendaient un banc Linux.
// =============================================================================
namespace {
	class NkTcRecorderL : public NkFileWatcherCallback {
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

			bool Has(const NkString &path) const {
				for (int i = 0; i < count; ++i) {
					if (events[i].Path == path)
						return true;
				}
				return false;
			}
	};
} // namespace

// 6. Partout : renommer un fichier surveillé donne, sur le NOUVEAU nom, un NK_FileChangeType_Renamed dont OldPath est
// l'ancien chemin (Windows : cas 5 ; Linux : inotify, même cookie sur IN_MOVED_FROM et IN_MOVED_TO).
TEST_CASE(NKFileSystemCorrections, WatcherOldPathEverywhere) {
	const NkString dir = NkTcRoot() + "/surveille_l";
	NkDirectory::CreateRecursive(dir.CStr());
	const NkString oldPath = dir + "/avant.txt";
	const NkString newPath = dir + "/apres.txt";
	NkFile::Delete(oldPath.CStr());
	NkFile::Delete(newPath.CStr());
	ASSERT_TRUE(NkFile::WriteAllText(oldPath.CStr(), "x"));

	NkTcRecorderL rec;
	NkFileWatcher watcher(dir.CStr(), &rec, false);
	ASSERT_TRUE(watcher.Start());
	NkTcSleepMs(300);
	ASSERT_TRUE(NkFile::Move(oldPath.CStr(), newPath.CStr()));
	for (int i = 0; i < 40 && rec.count < 2; ++i) {
		NkTcSleepMs(100);
	}
	watcher.Stop();

	bool found = false;
	for (int i = 0; i < rec.count; ++i) {
		const NkFileChangeEvent &e = rec.events[i];
		if (e.Type == NkFileChangeType::NK_FileChangeType_Renamed && e.Path == newPath) {
			found = (e.OldPath == oldPath);
		}
	}
	ASSERT_TRUE(found);
	NkFile::Delete(newPath.CStr());
}

// 7. Un watcher récursif voit aussi les sous-dossiers (déjà là au démarrage, et créés après le démarrage).
TEST_CASE(NKFileSystemCorrections, WatcherRecursive) {
	const NkString dir = NkTcRoot() + "/surveille_r";
	const NkString subDir = dir + "/sous";
	const NkString newDir = dir + "/neuf";
	NkDirectory::CreateRecursive(subDir.CStr());
	NkFile::Delete((subDir + "/a.txt").CStr());
	NkFile::Delete((newDir + "/b.txt").CStr());

	NkTcRecorderL rec;
	NkFileWatcher watcher(dir.CStr(), &rec, true);
	ASSERT_TRUE(watcher.Start());
	NkTcSleepMs(300);
	ASSERT_TRUE(NkFile::WriteAllText((subDir + "/a.txt").CStr(), "x"));
	for (int i = 0; i < 40 && !rec.Has(subDir + "/a.txt"); ++i) {
		NkTcSleepMs(100);
	}
	const bool inSubDir = rec.Has(subDir + "/a.txt");

	NkDirectory::CreateRecursive(newDir.CStr());
	NkTcSleepMs(400);
	ASSERT_TRUE(NkFile::WriteAllText((newDir + "/b.txt").CStr(), "y"));
	for (int i = 0; i < 40 && !rec.Has(newDir + "/b.txt"); ++i) {
		NkTcSleepMs(100);
	}
	const bool inNewDir = rec.Has(newDir + "/b.txt");
	watcher.Stop();

	ASSERT_TRUE(inSubDir);
	ASSERT_TRUE(inNewDir);
	NkFile::Delete((subDir + "/a.txt").CStr());
	NkFile::Delete((newDir + "/b.txt").CStr());
}

// 8. Linux et Windows : Start() rend false quand le dossier à surveiller n'existe pas (avant : true, puis le fil
// mourait en silence).
TEST_CASE(NKFileSystemCorrections, WatcherStartFails) {
	NkTcRecorderL rec;
	NkFileWatcher watcher((NkTcRoot() + "/dossier_qui_n_existe_pas").CStr(), &rec, false);
	ASSERT_FALSE(watcher.Start());
	ASSERT_FALSE(watcher.IsWatching());
}

// 9. IsEOF dit vrai dès que la dernière ligne est lue (avant : faux jusqu'à une lecture de plus) ; ReadLines garde ses
// lignes.
TEST_CASE(NKFileSystemCorrections, IsEOFAfterLastLine) {
	NkDirectory::CreateRecursive(NkTcRoot().CStr());
	const NkString path = NkTcRoot() + "/lignes.txt";
	ASSERT_TRUE(NkFile::WriteAllText(path.CStr(), "a\n\nb\n"));
	NkFile f;
	ASSERT_TRUE(f.Open(path.CStr(), NkFileMode::NK_FileMode_Read));
	ASSERT_TRUE(f.ReadLine() == "a");
	ASSERT_FALSE(f.IsEOF());
	ASSERT_TRUE(f.ReadLine() == "");
	ASSERT_FALSE(f.IsEOF());
	ASSERT_TRUE(f.ReadLine() == "b");
	ASSERT_TRUE(f.IsEOF());
	f.Close();

	ASSERT_TRUE(f.Open(path.CStr(), NkFileMode::NK_FileMode_Read));
	NkVector<NkString> readLines = f.ReadLines();
	ASSERT_EQUAL(3, static_cast<int>(readLines.Size()));
	ASSERT_TRUE(readLines[0] == "a");
	ASSERT_TRUE(readLines[1] == "");
	ASSERT_TRUE(readLines[2] == "b");
	f.Close();
	NkFile::Delete(path.CStr());
}
