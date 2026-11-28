// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Kernel/System/NKReflection/tests/test_categories_entieres.cpp
// =============================================================================
// (26/11/2026, ecs-std-3) `char`, `long` et `unsigned long` tombaient en NK_CLASS
// (DetermineCategory ne connaissait que les alias nk_int*, et nk_int8 est
// `signed char`, nk_int32 `int`, nk_int64 `long long`) : un champ de ces types
// n'était ni lu ni écrit par NkProperty::GetValueGeneric / SetValueGeneric.
// Écrits et mesurés rouges AVANT :
//   (ce1) les catégories : char -> l'entier 8 bits de son signe, long et
//         unsigned long -> l'entier de leur taille ; les alias inchangés ; une
//         structure reste NK_CLASS ;
//   (ce2) un champ de chaque type écrit puis relu par la voie générique.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKReflection/NkType.h"
#include "NKReflection/NkProperty.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

namespace {

	struct NkEssaiEntiers {
			char c = 0;
			long l = 0;
			unsigned long ul = 0u;
	};

	template <typename C> nk_usize Decalage(const NkEssaiEntiers &o, const C &champ) noexcept {
		return static_cast<nk_usize>(reinterpret_cast<const char *>(&champ) - reinterpret_cast<const char *>(&o));
	}

	int Categorie(NkTypeCategory c) noexcept {
		return static_cast<int>(c);
	}

} // namespace

// (ce1) Les catégories.
TEST_CASE(NKReflectionCategoriesEntieres, ce1_Categories) {
	const NkTypeCategory attenduChar = traits::NkIsSigned<char>::value ? NkTypeCategory::NK_INT8 : NkTypeCategory::NK_UINT8;
	const NkTypeCategory attenduLong = sizeof(long) == 8u ? NkTypeCategory::NK_INT64 : NkTypeCategory::NK_INT32;
	const NkTypeCategory attenduULong = sizeof(long) == 8u ? NkTypeCategory::NK_UINT64 : NkTypeCategory::NK_UINT32;
	const NkTypeCategory c = NkTypeOf<char>().GetCategory();
	const NkTypeCategory l = NkTypeOf<long>().GetCategory();
	const NkTypeCategory ul = NkTypeOf<unsigned long>().GetCategory();
	NkPrintln("  [ce1] char {0} (attendu {1}) ; long {2} (attendu {3}) ; unsigned long {4} (attendu {5}) ; "
			  "sizeof(long) {6}",
			  Categorie(c), Categorie(attenduChar), Categorie(l), Categorie(attenduLong), Categorie(ul),
			  Categorie(attenduULong), static_cast<int>(sizeof(long)));
	ASSERT_EQUAL(Categorie(attenduChar), Categorie(c));
	ASSERT_EQUAL(Categorie(attenduLong), Categorie(l));
	ASSERT_EQUAL(Categorie(attenduULong), Categorie(ul));
	// Les alias, inchangés.
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_INT8), Categorie(NkTypeOf<nk_int8>().GetCategory()));
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_UINT8), Categorie(NkTypeOf<nk_uint8>().GetCategory()));
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_INT32), Categorie(NkTypeOf<nk_int32>().GetCategory()));
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_INT64), Categorie(NkTypeOf<nk_int64>().GetCategory()));
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_UINT64), Categorie(NkTypeOf<nk_uint64>().GetCategory()));
	ASSERT_EQUAL(Categorie(NkTypeCategory::NK_CLASS), Categorie(NkTypeOf<NkEssaiEntiers>().GetCategory()));
}

// (ce2) Écrits puis relus par la voie générique.
TEST_CASE(NKReflectionCategoriesEntieres, ce2_EcritEtRelu) {
	NkEssaiEntiers o;
	const NkProperty pc("c", NkTypeOf<char>(), Decalage(o, o.c));
	const NkProperty pl("l", NkTypeOf<long>(), Decalage(o, o.l));
	const NkProperty pul("ul", NkTypeOf<unsigned long>(), Decalage(o, o.ul));
	const nk_int64 valeurC = traits::NkIsSigned<char>::value ? -5 : 250;
	const bool ecritC = pc.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(valeurC));
	const bool ecritL = pl.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(-123456));
	const bool ecritUL = pul.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(4000000000ll));
	const nk_int64 luC = pc.GetValueGeneric(&o).ToInt64();
	const nk_int64 luL = pl.GetValueGeneric(&o).ToInt64();
	const nk_int64 luUL = pul.GetValueGeneric(&o).ToInt64();
	NkPrintln("  [ce2] écrits {0} {1} {2} ; champs {3} {4} {5} ; relus {6} {7} {8}", ecritC ? 1 : 0, ecritL ? 1 : 0,
			  ecritUL ? 1 : 0, static_cast<int>(o.c), static_cast<long long>(o.l), static_cast<unsigned long long>(o.ul),
			  static_cast<long long>(luC), static_cast<long long>(luL), static_cast<long long>(luUL));
	ASSERT_TRUE(ecritC);
	ASSERT_TRUE(ecritL);
	ASSERT_TRUE(ecritUL);
	ASSERT_EQUAL(static_cast<long long>(valeurC), static_cast<long long>(o.c));
	ASSERT_EQUAL(-123456ll, static_cast<long long>(o.l));
	ASSERT_EQUAL(4000000000ull, static_cast<unsigned long long>(o.ul));
	ASSERT_EQUAL(static_cast<long long>(valeurC), static_cast<long long>(luC));
	ASSERT_EQUAL(-123456ll, static_cast<long long>(luL));
	ASSERT_EQUAL(4000000000ll, static_cast<long long>(luUL));
}
