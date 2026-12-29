// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_accented_paths.cpp
// =============================================================================
// Description :
//   NKFileSystem sur un chemin ACCENTUE (22/10).
//
// Le contrat du moteur : un chemin `const char*` est en UTF-8. Sous Windows, les API « A » (GetFileAttributesA,
// CreateDirectoryA, FindFirstFileA...) le lisaient dans la page de code locale : un dossier « Été 2026 » etait
// introuvable (mesure du 22/10 : « Ouvrir avec NKCode » sur un dossier accentue n'ouvrait rien). Elles passent par
// l'UTF-16 (NkFsLarge.h). Ce banc eprouve, sur un chemin a accents, espaces et ligature : la creation, l'existence,
// l'ecriture et la lecture, le listage (noms rendus en UTF-8 exact), les attributs et les dates, le chemin absolu,
// la surveillance (Windows), la suppression.
// Contre-epreuve : NK_FS_MUTATION=ansi (tout par la page de code locale, le comportement d'avant) -> ROUGE.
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
#ifdef GetFileAttributes // la macro de windows.h masquerait NkFileSystem::GetFileAttributes
#undef GetFileAttributes
#endif
#endif

using namespace nkentseu;

namespace {
	/// Le dossier de travail : sous le dossier temporaire, un nom a accents, espaces et ligature.
	NkString NkTcaRoot() {
		return NkPath::GetTempDirectory().ToString() + "/nk_fs_accents";
	}

	NkString NkTcaFolder() {
		return NkTcaRoot() + "/\xC3\x89t\xC3\xA9 2026 \xC3\xA0 l'\xC5\x93il"; // « Été 2026 à l'œil »
	}

	bool NkTcaContains(const NkVector<NkString> &v, const NkString &name) {
		for (usize i = 0; i < v.Size(); ++i)
			if (NkPath(v[i].CStr()).GetFileName() == name)
				return true;
		return false;
	}

	class NkTcaWitness : public NkFileWatcherCallback {
		public:
			int events = 0;
			bool sawName = false;

			void OnFileChanged(const NkFileChangeEvent &e) override {
				++events;
				if (e.Path.Contains("nouveau \xC3\xA9.txt"))
					sawName = true;
			}
	};
} // namespace

TEST_CASE(NKFileSystemAccents, CreateWriteListDelete) {
	const NkString folder = NkTcaFolder();
	const NkString fileName("fichier \xC3\xA9t\xC3\xA9.txt"); // « fichier été.txt »
	const NkString file = folder + "/" + fileName;
	NkDirectory::Delete(NkTcaRoot().CStr(), true);

	// creation et existence d'un dossier accentue
	ASSERT_TRUE(NkDirectory::CreateRecursive(folder.CStr()));
	ASSERT_TRUE(NkDirectory::Exists(folder.CStr()));

	// ecriture, existence et relecture d'un fichier accentue
	ASSERT_TRUE(NkFile::WriteAllText(file.CStr(), "contenu-\xC3\xA9"));
	ASSERT_TRUE(NkFile::Exists(file.CStr()));
	ASSERT_TRUE(NkFile::ReadAllText(file.CStr()) == NkString("contenu-\xC3\xA9"));

	// listage : le fichier et le dossier, leurs noms en UTF-8 EXACT
	ASSERT_TRUE(NkTcaContains(NkDirectory::GetFiles(folder.CStr(), "*"), fileName));
	ASSERT_TRUE(NkTcaContains(NkDirectory::GetFiles(folder.CStr(), "*.txt"), fileName));
	ASSERT_TRUE(
		NkTcaContains(NkDirectory::GetDirectories(NkTcaRoot().CStr(), "*"), NkPath(folder.CStr()).GetFileName()));
	{
		const NkVector<NkDirectoryEntry> es =
			NkDirectory::GetEntries(folder.CStr(), "*", NkSearchOption::NK_SearchOption_Top_Directory_Only);
		bool seen = false;
		for (usize i = 0; i < es.Size(); ++i)
			if (es[i].Name == fileName && es[i].IsFile)
				seen = true;
		ASSERT_TRUE(seen);
	}

	// attributs et dates
	ASSERT_TRUE(NkFileSystem::GetLastWriteTime(file.CStr()) > 0);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(file.CStr(), true));
	ASSERT_TRUE(NkFileSystem::GetFileAttributes(file.CStr()).IsReadOnly);
	ASSERT_TRUE(NkFileSystem::SetReadOnly(file.CStr(), false));
	ASSERT_TRUE(!NkFileSystem::GetFileAttributes(file.CStr()).IsReadOnly);

	// le chemin absolu garde ses accents
	ASSERT_TRUE(NkFileSystem::GetAbsolutePath(file.CStr()).Contains("\xC3\x89t\xC3\xA9 2026"));

	// suppression
	ASSERT_TRUE(NkFile::Delete(file.CStr()));
	ASSERT_TRUE(!NkFile::Exists(file.CStr()));
	ASSERT_TRUE(NkDirectory::Delete(folder.CStr(), false));
	ASSERT_TRUE(!NkDirectory::Exists(folder.CStr()));
	NkDirectory::Delete(NkTcaRoot().CStr(), true);
}

#if defined(_WIN32)
TEST_CASE(NKFileSystemAccents, WatchAccentedFolder) {
	const NkString folder = NkTcaFolder();
	NkDirectory::Delete(NkTcaRoot().CStr(), true);
	ASSERT_TRUE(NkDirectory::CreateRecursive(folder.CStr()));
	NkTcaWitness witness;
	NkFileWatcher watcher(folder.CStr(), &witness, false);
	ASSERT_TRUE(watcher.Start());
	::Sleep(200); // la veille s'installe
	ASSERT_TRUE(NkFile::WriteAllText((folder + "/nouveau \xC3\xA9.txt").CStr(), "x"));
	for (int i = 0; i < 100 && !witness.sawName; ++i)
		::Sleep(20);
	watcher.Stop();
	ASSERT_TRUE(witness.sawName);
	NkDirectory::Delete(NkTcaRoot().CStr(), true);
}
#endif
