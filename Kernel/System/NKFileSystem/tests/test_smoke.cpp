// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Essais de fumée de NKFileSystem : chemins, fichiers et répertoires.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKFileSystem/NkPath.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFileSystem.h"

#include <cstdio>

using namespace nkentseu;
using nkentseu::NkString;

TEST_CASE(NKFileSystemSmoke, PathHelpers) {
	NkPath p("root");
	p.Append("folder").Append("file.txt");

	ASSERT_TRUE(p.HasExtension());
	ASSERT_TRUE(p.HasFileName());
	ASSERT_TRUE(p.GetExtension() == ".txt");
}

TEST_CASE(NKFileSystemSmoke, FileAndDirectoryOps) {
	const NkString base("nk_fs_test_dir");
	const NkString filePath = base + "/sample.txt";

	NkDirectory::CreateRecursive(base.CStr());
	ASSERT_TRUE(NkDirectory::Exists(base.CStr()));

	ASSERT_TRUE(NkFile::WriteAllText(filePath.CStr(), "hello-fs"));
	ASSERT_TRUE(NkFile::Exists(filePath.CStr()));

	const auto text = NkFile::ReadAllText(filePath.CStr());
	ASSERT_TRUE(text == "hello-fs");

	ASSERT_TRUE(NkFile::Delete(filePath.CStr()));
	ASSERT_TRUE(NkDirectory::Delete(base.CStr(), false));
}

// LocateResource : le dossier courant d'abord (chemin ABSOLU rendu), puis en
// remontant ; une ressource absente rend une chaine vide.
TEST_CASE(NKFileSystemSmoke, LocateResource) {
	const char *kMarker = "nk_fs_locate_marque.txt";
	const NkString root = NkPath::GetCurrentDirectory().ToString();
	ASSERT_TRUE(NkFile::WriteAllText(kMarker, "ici"));

	// 1. Dans le dossier courant : trouvee, et en chemin absolu.
	const NkString here = NkPath::LocateResource(kMarker);
	ASSERT_FALSE(here.Empty());
	ASSERT_TRUE(NkPath(here).IsAbsolute());
	ASSERT_TRUE(NkFile::ReadAllText(here.CStr()) == "ici");

	// 2. Deux dossiers plus bas : trouvee en REMONTANT, au meme endroit.
	ASSERT_TRUE(NkDirectory::CreateRecursive("nk_fs_locate/a/b"));
	ASSERT_TRUE(NkDirectory::SetCurrentDirectory("nk_fs_locate/a/b"));
	const NkString fromAbove = NkPath::LocateResource(kMarker);
	// 3. Les variantes : la premiere absente, la seconde trouvee.
	const NkString variant = NkPath::LocateResource({"nk_fs_locate_absente.txt", kMarker});
	// 4. Absente partout : vide (sans avertissement au journal ici).
	const NkString missing = NkPath::LocateResource("nk_fs_locate_absente_9f3.txt", false);
	ASSERT_TRUE(NkDirectory::SetCurrentDirectory(root.CStr()));

	// (Comparer le CONTENU, pas la chaine : la casse de « C: » peut differer
	// entre le dossier courant et celui de l'executable.)
	ASSERT_TRUE(NkPath(fromAbove).IsAbsolute());
	ASSERT_TRUE(NkFile::ReadAllText(fromAbove.CStr()) == "ici");
	ASSERT_TRUE(NkFile::ReadAllText(variant.CStr()) == "ici");
	ASSERT_TRUE(missing.Empty());

	ASSERT_TRUE(NkFile::Delete(kMarker));
	ASSERT_TRUE(NkDirectory::Delete("nk_fs_locate", true));
}
