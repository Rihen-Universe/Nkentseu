// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_exclusive_creation.cpp
// =============================================================================
// Description :
//   NkFileCreateExclusive (11/12/2026).
//
// Ce que le banc éprouve :
//   1. un nom libre est créé, son contenu écrit à l'octet près (une fin de ligne LF reste LF, même sous Windows) ;
//      un nom pris (fichier ou dossier) n'est pas touché ; un dossier parent absent rend un échec et ne laisse rien ;
//   2. LA COURSE : quatre fils démarrent ensemble sur le même nom, 300 manches : un seul gagne à chaque manche.
// Contre-épreuve : NK_FS_MUTATION=exclusif-non-atomique (test d'existence, puis écriture) -> la course a des manches
// à plusieurs gagnants : ROUGE. (L'atomicité entre PROCESSUS est éprouvée par le banc de NKMission, deux processus
// et 1 000 manches.)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKFileSystem/NkFileExclusive.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"
#include "NKThreading/NkThread.h"
#include "NKCore/NkAtomic.h"

using namespace nkentseu;

namespace {
	NkString NkTceRoot() {
		return NkPath::GetTempDirectory().ToString() + "/nk_fs_creation_exclusive";
	}

	bool NkTceSameBytes(const NkVector<nk_uint8> &actual, const char *expected, usize n) {
		if (actual.Size() != n)
			return false;
		for (usize i = 0; i < n; ++i)
			if (actual[i] != static_cast<nk_uint8>(expected[i]))
				return false;
		return true;
	}
} // namespace

TEST_CASE(NKFileSystemExclusive, FreeNameTakenNameMissingParent) {
	const NkString root = NkTceRoot() + "/simple";
	NkDirectory::Delete(root.CStr(), true);
	ASSERT_TRUE(NkDirectory::CreateRecursive(root.CStr()));

	const NkString f = root + "/verrou.txt";
	const char content[] = "agent: a\nsigne: 1\n";
	const usize n = sizeof(content) - 1;

	// nom libre : créé, contenu exact (LF reste LF)
	ASSERT_TRUE(NkFileCreateExclusive(f.CStr(), content, n) ==
				NkCreateExclusiveResult::NK_CreateExclusiveResult_Created);
	ASSERT_TRUE(NkTceSameBytes(NkFile::ReadAllBytes(f.CStr()), content, n));

	// nom pris : refus, et le contenu ne bouge pas
	const char other[] = "agent: b\n";
	ASSERT_TRUE(NkFileCreateExclusive(f.CStr(), other, sizeof(other) - 1) ==
				NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists);
	ASSERT_TRUE(NkTceSameBytes(NkFile::ReadAllBytes(f.CStr()), content, n));

	// un DOSSIER de ce nom : le nom est pris
	const NkString d = root + "/dossier";
	ASSERT_TRUE(NkDirectory::Create(d.CStr()));
	ASSERT_TRUE(NkFileCreateExclusive(d.CStr(), other, sizeof(other) - 1) ==
				NkCreateExclusiveResult::NK_CreateExclusiveResult_Already_Exists);

	// dossier parent absent : échec, rien ne reste
	const NkString g = root + "/absent/verrou.txt";
	ASSERT_TRUE(NkFileCreateExclusive(g.CStr(), other, sizeof(other) - 1) ==
				NkCreateExclusiveResult::NK_CreateExclusiveResult_Failed);
	ASSERT_TRUE(!NkFile::Exists(g.CStr()));

	// contenu vide : permis
	const NkString h = root + "/vide.txt";
	ASSERT_TRUE(NkFileCreateExclusive(h.CStr(), nullptr, 0) ==
				NkCreateExclusiveResult::NK_CreateExclusiveResult_Created);
	ASSERT_TRUE(NkFile::GetFileSize(h.CStr()) == 0);

	NkDirectory::Delete(root.CStr(), true);
}

TEST_CASE(NKFileSystemExclusive, FourThreadsSingleWinnerPerRound) {
	const NkString root = NkTceRoot() + "/course";
	NkDirectory::Delete(root.CStr(), true);
	ASSERT_TRUE(NkDirectory::CreateRecursive(root.CStr()));

	const int kRounds = 300;
	const int kThreads = 4;
	int badRounds = 0;
	int multipleWinners = 0;
	for (int m = 0; m < kRounds; ++m) {
		const NkString name = root + NkString::Format("/manche_%03d.verrou", m);
		NkAtomic<int> start(0);
		NkAtomic<int> ready(0);
		NkAtomic<int> winners(0);
		threading::NkThread threads[kThreads];
		for (int k = 0; k < kThreads; ++k) {
			threads[k] = threading::NkThread([&name, &start, &ready, &winners](void *) {
				ready.FetchAdd(1);
				while (start.Load() == 0) {
				}
				const char c[] = "pris\n";
				if (NkFileCreateExclusive(name.CStr(), c, sizeof(c) - 1) ==
					NkCreateExclusiveResult::NK_CreateExclusiveResult_Created)
					winners.FetchAdd(1);
			});
		}
		while (ready.Load() < kThreads) {
		}
		start.Store(1); // les quatre partent ensemble
		for (int k = 0; k < kThreads; ++k)
			threads[k].Join();
		const int g = winners.Load();
		if (g != 1)
			++badRounds;
		if (g > 1)
			++multipleWinners;
	}
	// ASSERT_EQUAL rend les deux valeurs : le nombre de manches fausses se lit dans le journal du banc.
	ASSERT_EQUAL(0, badRounds);
	ASSERT_EQUAL(0, multipleWinners);

	NkDirectory::Delete(root.CStr(), true);
}
