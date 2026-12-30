// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_integer_categories.cpp
// =============================================================================
// Description :
//   Catégorie de NKReflection attribuée à chaque type entier natif.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
// (26/11/2026, ecs-std-3) `char`, `long` et `unsigned long` tombaient en NK_TypeCategory_Class
// (DetermineCategory ne connaissait que les alias nk_int*, et nk_int8 est
// `signed char`, nk_int32 `int`, nk_int64 `long long`) : un champ de ces types
// n'était ni lu ni écrit par NkProperty::GetValueGeneric / SetValueGeneric.
// Écrits et mesurés rouges AVANT :
//   (ce1) les catégories : char -> l'entier 8 bits de son signe, long et
//         unsigned long -> l'entier de leur taille ; les alias inchangés ; une
//         structure reste NK_TypeCategory_Class ;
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

	struct NkIntegerProbe {
			char c = 0;
			long l = 0;
			unsigned long ul = 0u;
	};

	template <typename C> nk_usize Offset(const NkIntegerProbe &o, const C &field) noexcept {
		return static_cast<nk_usize>(reinterpret_cast<const char *>(&field) - reinterpret_cast<const char *>(&o));
	}

	int CategoryOf(NkTypeCategory c) noexcept {
		return static_cast<int>(c);
	}

} // namespace

// (ce1) Les catégories.
TEST_CASE(NKReflectionIntegerCategories, ce1_Categories) {
	const NkTypeCategory expectedChar = traits::NkIsSigned<char>::value ? NkTypeCategory::NK_TypeCategory_Int_8
																		: NkTypeCategory::NK_TypeCategory_Uint_8;
	const NkTypeCategory expectedLong =
		sizeof(long) == 8u ? NkTypeCategory::NK_TypeCategory_Int_64 : NkTypeCategory::NK_TypeCategory_Int_32;
	const NkTypeCategory expectedULong =
		sizeof(long) == 8u ? NkTypeCategory::NK_TypeCategory_Uint_64 : NkTypeCategory::NK_TypeCategory_Uint_32;
	const NkTypeCategory c = NkTypeOf<char>().GetCategory();
	const NkTypeCategory l = NkTypeOf<long>().GetCategory();
	const NkTypeCategory ul = NkTypeOf<unsigned long>().GetCategory();
	NkPrintln("  [ce1] char {0} (attendu {1}) ; long {2} (attendu {3}) ; unsigned long {4} (attendu {5}) ; "
			  "sizeof(long) {6}",
			  CategoryOf(c), CategoryOf(expectedChar), CategoryOf(l), CategoryOf(expectedLong), CategoryOf(ul),
			  CategoryOf(expectedULong), static_cast<int>(sizeof(long)));
	ASSERT_EQUAL(CategoryOf(expectedChar), CategoryOf(c));
	ASSERT_EQUAL(CategoryOf(expectedLong), CategoryOf(l));
	ASSERT_EQUAL(CategoryOf(expectedULong), CategoryOf(ul));
	// Les alias, inchangés.
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Int_8), CategoryOf(NkTypeOf<nk_int8>().GetCategory()));
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Uint_8), CategoryOf(NkTypeOf<nk_uint8>().GetCategory()));
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Int_32), CategoryOf(NkTypeOf<nk_int32>().GetCategory()));
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Int_64), CategoryOf(NkTypeOf<nk_int64>().GetCategory()));
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Uint_64), CategoryOf(NkTypeOf<nk_uint64>().GetCategory()));
	ASSERT_EQUAL(CategoryOf(NkTypeCategory::NK_TypeCategory_Class),
				 CategoryOf(NkTypeOf<NkIntegerProbe>().GetCategory()));
}

// (ce2) Écrits puis relus par la voie générique.
TEST_CASE(NKReflectionIntegerCategories, ce2_WrittenAndReadBack) {
	NkIntegerProbe o;
	const NkProperty pc("c", NkTypeOf<char>(), Offset(o, o.c));
	const NkProperty pl("l", NkTypeOf<long>(), Offset(o, o.l));
	const NkProperty pul("ul", NkTypeOf<unsigned long>(), Offset(o, o.ul));
	const nk_int64 valueC = traits::NkIsSigned<char>::value ? -5 : 250;
	const bool writtenC = pc.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(valueC));
	const bool writtenL = pl.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(-123456));
	const bool writtenUL = pul.SetValueGeneric(&o, NkReflectVariant::From<nk_int64>(4000000000ll));
	const nk_int64 readC = pc.GetValueGeneric(&o).ToInt64();
	const nk_int64 readL = pl.GetValueGeneric(&o).ToInt64();
	const nk_int64 readUL = pul.GetValueGeneric(&o).ToInt64();
	NkPrintln("  [ce2] écrits {0} {1} {2} ; champs {3} {4} {5} ; relus {6} {7} {8}", writtenC ? 1 : 0, writtenL ? 1 : 0,
			  writtenUL ? 1 : 0, static_cast<int>(o.c), static_cast<long long>(o.l),
			  static_cast<unsigned long long>(o.ul), static_cast<long long>(readC), static_cast<long long>(readL),
			  static_cast<long long>(readUL));
	ASSERT_TRUE(writtenC);
	ASSERT_TRUE(writtenL);
	ASSERT_TRUE(writtenUL);
	ASSERT_EQUAL(static_cast<long long>(valueC), static_cast<long long>(o.c));
	ASSERT_EQUAL(-123456ll, static_cast<long long>(o.l));
	ASSERT_EQUAL(4000000000ull, static_cast<unsigned long long>(o.ul));
	ASSERT_EQUAL(static_cast<long long>(valueC), static_cast<long long>(readC));
	ASSERT_EQUAL(-123456ll, static_cast<long long>(readL));
	ASSERT_EQUAL(4000000000ll, static_cast<long long>(readUL));
}
