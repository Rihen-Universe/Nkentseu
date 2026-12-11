// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_creation_exclusive.cpp — NkFileCreateExclusive (11/12/2026).
//
// Ce que le banc éprouve :
//   1. un nom libre est créé, son contenu écrit à l'octet près (une fin de ligne LF reste LF, même sous Windows) ;
//      un nom pris (fichier ou dossier) n'est pas touché ; un dossier parent absent rend un échec et ne laisse rien ;
//   2. LA COURSE : quatre fils démarrent ensemble sur le même nom, 300 manches : un seul gagne à chaque manche.
// Contre-épreuve : NK_FS_MUTATION=exclusif-non-atomique (test d'existence, puis écriture) -> la course a des manches
// à plusieurs gagnants : ROUGE. (L'atomicité entre PROCESSUS est éprouvée par le banc de NKMission, deux processus
// et 1 000 manches.)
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
	NkString NkTceRacine() {
		return NkPath::GetTempDirectory().ToString() + "/nk_fs_creation_exclusive";
	}

	bool NkTceMemesOctets(const NkVector<nk_uint8> &lu, const char *attendu, usize n) {
		if (lu.Size() != n)
			return false;
		for (usize i = 0; i < n; ++i)
			if (lu[i] != static_cast<nk_uint8>(attendu[i]))
				return false;
		return true;
	}
} // namespace

TEST_CASE(NKFileSystemExclusif, NomLibreNomPrisParentAbsent) {
	const NkString racine = NkTceRacine() + "/simple";
	NkDirectory::Delete(racine.CStr(), true);
	ASSERT_TRUE(NkDirectory::CreateRecursive(racine.CStr()));

	const NkString f = racine + "/verrou.txt";
	const char contenu[] = "agent: a\nsigne: 1\n";
	const usize n = sizeof(contenu) - 1;

	// nom libre : créé, contenu exact (LF reste LF)
	ASSERT_TRUE(NkFileCreateExclusive(f.CStr(), contenu, n) == NkCreateExclusiveResult::NK_CREATED);
	ASSERT_TRUE(NkTceMemesOctets(NkFile::ReadAllBytes(f.CStr()), contenu, n));

	// nom pris : refus, et le contenu ne bouge pas
	const char autre[] = "agent: b\n";
	ASSERT_TRUE(NkFileCreateExclusive(f.CStr(), autre, sizeof(autre) - 1) == NkCreateExclusiveResult::NK_ALREADY_EXISTS);
	ASSERT_TRUE(NkTceMemesOctets(NkFile::ReadAllBytes(f.CStr()), contenu, n));

	// un DOSSIER de ce nom : le nom est pris
	const NkString d = racine + "/dossier";
	ASSERT_TRUE(NkDirectory::Create(d.CStr()));
	ASSERT_TRUE(NkFileCreateExclusive(d.CStr(), autre, sizeof(autre) - 1) == NkCreateExclusiveResult::NK_ALREADY_EXISTS);

	// dossier parent absent : échec, rien ne reste
	const NkString g = racine + "/absent/verrou.txt";
	ASSERT_TRUE(NkFileCreateExclusive(g.CStr(), autre, sizeof(autre) - 1) == NkCreateExclusiveResult::NK_FAILED);
	ASSERT_TRUE(!NkFile::Exists(g.CStr()));

	// contenu vide : permis
	const NkString h = racine + "/vide.txt";
	ASSERT_TRUE(NkFileCreateExclusive(h.CStr(), nullptr, 0) == NkCreateExclusiveResult::NK_CREATED);
	ASSERT_TRUE(NkFile::GetFileSize(h.CStr()) == 0);

	NkDirectory::Delete(racine.CStr(), true);
}

TEST_CASE(NKFileSystemExclusif, QuatreFilsUnSeulGagnantParManche) {
	const NkString racine = NkTceRacine() + "/course";
	NkDirectory::Delete(racine.CStr(), true);
	ASSERT_TRUE(NkDirectory::CreateRecursive(racine.CStr()));

	const int kManches = 300;
	const int kFils = 4;
	int manchesFausses = 0;
	int plusieursGagnants = 0;
	for (int m = 0; m < kManches; ++m) {
		const NkString nom = racine + NkString::Format("/manche_%03d.verrou", m);
		NkAtomic<int> depart(0);
		NkAtomic<int> prets(0);
		NkAtomic<int> gagnants(0);
		threading::NkThread fils[kFils];
		for (int k = 0; k < kFils; ++k) {
			fils[k] = threading::NkThread([&nom, &depart, &prets, &gagnants](void *) {
				prets.FetchAdd(1);
				while (depart.Load() == 0) {
				}
				const char c[] = "pris\n";
				if (NkFileCreateExclusive(nom.CStr(), c, sizeof(c) - 1) == NkCreateExclusiveResult::NK_CREATED)
					gagnants.FetchAdd(1);
			});
		}
		while (prets.Load() < kFils) {
		}
		depart.Store(1); // les quatre partent ensemble
		for (int k = 0; k < kFils; ++k)
			fils[k].Join();
		const int g = gagnants.Load();
		if (g != 1)
			++manchesFausses;
		if (g > 1)
			++plusieursGagnants;
	}
	// ASSERT_EQUAL rend les deux valeurs : le nombre de manches fausses se lit dans le journal du banc.
	ASSERT_EQUAL(0, manchesFausses);
	ASSERT_EQUAL(0, plusieursGagnants);

	NkDirectory::Delete(racine.CStr(), true);
}
