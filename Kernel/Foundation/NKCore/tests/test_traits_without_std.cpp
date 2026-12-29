// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_traits_without_std.cpp
// =============================================================================
// Description :
//   Banc des traits de type de NKCore sans la bibliothèque standard.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Pourquoi (29/12/2026) : NkTraits.h n'inclut plus <type_traits> ; ses traits reposent sur les intrinsèques du
// compilateur. Ce banc vérifie, à la compilation, chaque trait dont le repli standard a été retiré, dans les deux
// sens (un vrai et un faux), et que <type_traits> n'entre pas par NKCore.

// Les en-têtes du noyau d'abord, SEULS : le contrôle ci-dessous ne doit voir que ce qu'ils apportent.
#include "NKCore/NKCore.h"
#include "NKCore/NkTraits.h"

// Les gardes d'inclusion de <type_traits> chez libc++, libstdc++ et msvc : aucune ne doit être définie ici.
#if defined(_LIBCPP_TYPE_TRAITS) || defined(_GLIBCXX_TYPE_TRAITS) || defined(_TYPE_TRAITS_)
#error "NKCore inclut encore <type_traits>"
#endif

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

namespace {
	// Types témoins, un par propriété mesurée.
	enum class NkTraitProbeEnum { NK_TraitProbeEnum_First };

	union NkTraitProbeUnion {
			int integer;
			float real;
	};

	struct NkTraitProbeEmpty {};

	struct NkTraitProbeBase {
			virtual ~NkTraitProbeBase() = default;
	};

	struct NkTraitProbeDerived : NkTraitProbeBase {};

	struct NkTraitProbeNoDefault {
			explicit NkTraitProbeNoDefault(int value) : mValue(value) {
			}

			int mValue;
	};

	struct NkTraitProbeConstMember {
			const int mValue = 0;
	};

	struct NkTraitProbeOwner {
			~NkTraitProbeOwner() {
			}
	};

	struct NkTraitProbeNoCopy {
			NkTraitProbeNoCopy() = default;
			NkTraitProbeNoCopy(const NkTraitProbeNoCopy &) = delete;
	};

	int NkTraitProbeFunction(int value) {
		return value;
	}
} // namespace

using namespace nkentseu::traits;

// Chaque ligne a son contraire : un trait qui répondrait toujours la même chose échoue ici.
static_assert(NkIsEnum<NkTraitProbeEnum>::value, "NkIsEnum : une enum class");
static_assert(!NkIsEnum<int>::value, "NkIsEnum : int n'est pas une énumération");
static_assert(NkIsClass<NkTraitProbeEmpty>::value, "NkIsClass : une structure");
static_assert(!NkIsClass<NkTraitProbeUnion>::value, "NkIsClass : une union n'est pas une classe");
static_assert(NkIsUnion<NkTraitProbeUnion>::value, "NkIsUnion : une union");
static_assert(!NkIsUnion<NkTraitProbeEmpty>::value, "NkIsUnion : une structure n'est pas une union");
static_assert(NkIsFunction<decltype(NkTraitProbeFunction)>::value, "NkIsFunction : une fonction");
static_assert(!NkIsFunction<int *>::value, "NkIsFunction : un pointeur n'est pas une fonction");
static_assert(NkIsBaseOf<NkTraitProbeBase, NkTraitProbeDerived>::value, "NkIsBaseOf : base puis dérivée");
static_assert(!NkIsBaseOf<NkTraitProbeDerived, NkTraitProbeBase>::value, "NkIsBaseOf : l'ordre compte");
static_assert(NkIsTriviallyDestructible<NkTraitProbeEmpty>, "NkIsTriviallyDestructible : structure vide");
static_assert(!NkIsTriviallyDestructible<NkTraitProbeOwner>, "NkIsTriviallyDestructible : destructeur écrit");
static_assert(NkIsTriviallyConstructible_v<NkTraitProbeEmpty>, "NkIsTriviallyConstructible_v : structure vide");
static_assert(!NkIsTriviallyConstructible_v<NkTraitProbeBase>, "NkIsTriviallyConstructible_v : table virtuelle");
static_assert(NkIsDefaultConstructible<NkTraitProbeEmpty>::value, "NkIsDefaultConstructible : structure vide");
static_assert(!NkIsDefaultConstructible<NkTraitProbeNoDefault>::value, "NkIsDefaultConstructible : sans défaut");
static_assert(NkIsAssignable<int &, int>::value, "NkIsAssignable : int& reçoit int");
static_assert(!NkIsAssignable<NkTraitProbeConstMember &, const NkTraitProbeConstMember &>::value,
			  "NkIsAssignable : un membre const interdit l'affectation");
static_assert(NkIsStandardLayout<NkTraitProbeNoDefault>::value, "NkIsStandardLayout : agrégat simple");
static_assert(!NkIsStandardLayout<NkTraitProbeBase>::value, "NkIsStandardLayout : table virtuelle");
static_assert(NkIsEmpty<NkTraitProbeEmpty>::value, "NkIsEmpty : structure vide");
static_assert(!NkIsEmpty<NkTraitProbeNoDefault>::value, "NkIsEmpty : un membre");
static_assert(NkIsPolymorphic<NkTraitProbeBase>::value, "NkIsPolymorphic : destructeur virtuel");
static_assert(!NkIsPolymorphic<NkTraitProbeEmpty>::value, "NkIsPolymorphic : structure vide");
static_assert(NkIsCopyConstructibleImpl<NkTraitProbeEmpty>::value, "NkIsCopyConstructibleImpl : copiable");
static_assert(!NkIsCopyConstructibleImpl<NkTraitProbeNoCopy>::value, "NkIsCopyConstructibleImpl : copie supprimée");

TEST_CASE(NKCoreTraitsWithoutStd, CompileTimeTraitsHold) {
	// La preuve est la compilation de ce fichier (static_assert plus haut) ; ce cas l'inscrit dans le compte du banc.
	ASSERT_TRUE(NkIsEnum<NkTraitProbeEnum>::value);
	ASSERT_FALSE(NkIsEnum<int>::value);
	ASSERT_EQUAL(3, NkTraitProbeFunction(3));
}
