// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_stable_sort.cpp
// =============================================================================
// Description :
//   Les essais de NkStableSort : tri et ordre des éléments équivalents.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// =============================================================================
// test_stable_sort.cpp
//
// NkStableSort : trie, et conserve l'ordre d'origine des elements equivalents.
//
// PRE-ENREGISTREMENT :
//   (c1) 2000 elements, 7 cles seulement (beaucoup d'egalites) : la sortie est
//        croissante en cle ET, a cle egale, croissante en numero d'origine
//   (c2) un tableau deja trie reste identique ; un tableau decroissant s'inverse
//   (c3) tailles 0, 1, 2, 17 (juste au-dessus du seuil d'insertion) valides
// Contre-epreuve : a la fusion, remplacer `avant(*d, *g)` par `!avant(*g, *d)`
// (la droite passe devant en cas d'egalite) -> (c1) devient rouge.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/Utilities/NkSort.h"

using namespace nkentseu;

namespace {

	struct NkTestItem {
			int key;
			int order;
	};

	bool KeyPrecedes(const NkTestItem &a, const NkTestItem &b) {
		return a.key < b.key;
	}

	// Remplit n items avec des cles pseudo aleatoires (congruentiel local)
	void Fill(NkTestItem *t, int n, int keyCount) {
		unsigned int s = 12345u;
		for (int i = 0; i < n; ++i) {
			s = s * 1664525u + 1013904223u;
			t[i].key = static_cast<int>((s >> 16) % static_cast<unsigned int>(keyCount));
			t[i].order = i;
		}
	}

	bool IsStable(const NkTestItem *t, int n) {
		for (int i = 1; i < n; ++i) {
			if (t[i - 1].key > t[i].key) {
				return false;
			}
			if (t[i - 1].key == t[i].key && t[i - 1].order > t[i].order) {
				return false;
			}
		}
		return true;
	}

} // namespace

TEST_CASE(NKContainersStableSort, C1_StableOnEqualKeys) {
	static NkTestItem t[2000];
	Fill(t, 2000, 7);
	NkStableSort(t, t + 2000, KeyPrecedes);
	ASSERT_TRUE(IsStable(t, 2000));
}

TEST_CASE(NKContainersStableSort, C2_AlreadySortedAndDescending) {
	static NkTestItem t[300];
	for (int i = 0; i < 300; ++i) {
		t[i].key = i;
		t[i].order = i;
	}
	NkStableSort(t, t + 300, KeyPrecedes);
	ASSERT_TRUE(IsStable(t, 300));
	ASSERT_EQUAL(299, t[299].key);
	for (int i = 0; i < 300; ++i) {
		t[i].key = 299 - i;
		t[i].order = i;
	}
	NkStableSort(t, t + 300, KeyPrecedes);
	ASSERT_TRUE(IsStable(t, 300));
	ASSERT_EQUAL(299, t[0].order);
}

TEST_CASE(NKContainersStableSort, C3_SmallSizes) {
	static NkTestItem t[17];
	const int sizes[4] = {0, 1, 2, 17};
	for (int k = 0; k < 4; ++k) {
		Fill(t, sizes[k], 3);
		NkStableSort(t, t + sizes[k], KeyPrecedes);
		ASSERT_TRUE(IsStable(t, sizes[k]));
	}
}
