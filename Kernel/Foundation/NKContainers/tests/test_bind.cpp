// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_bind.cpp
// =============================================================================
// Description :
//   Banc de NkBind et NkPartial (NkBind.h). Aucun code du dépôt n'instanciait ces
//   modèles : leurs membres renommés le 29/12/2026 (mFunc, mBoundArgs, func) n'étaient
//   compilés par personne. Ce banc les instancie et fixe l'ordre des arguments.
//
// Caractéristiques :
//   - (b1) NkBind : les arguments liés passent AVANT les arguments libres
//   - (b2) NkBind sur une méthode, avec et sans argument lié ; appel depuis un objet const
//   - (b3) NkPartial : appel direct avec tous les arguments
//   Contre-épreuve : dans NkBoundCallable::InvokeImpl, passer les arguments libres en
//   premier : (b1) rouge.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/Functional/NkBind.h"

using namespace nkentseu;

namespace {

	/// Objet dont les méthodes servent de cibles à NkBind.
	struct NkTestCalculator {
			int factor = 3; ///< Multiplicateur appliqué par Scale.

			int Scale(int value) {
				return value * factor;
			}

			int Difference(int left, int right) const {
				return left - right;
			}
	};

	/// Soustraction : l'ordre des arguments change le résultat.
	int NkTestSubtract(int left, int right) {
		return left - right;
	}

} // namespace

TEST_CASE(NKContainersBind, B1_BoundArgumentsFirst) {
	auto bound = NkBind(NkTestSubtract, 10);
	ASSERT_EQUAL(7, bound(3));
	const auto constBound = NkBind(NkTestSubtract, 10);
	ASSERT_EQUAL(7, constBound(3));
	auto lambdaBound = NkBind([](int a, int b, int c) { return a * 100 + b * 10 + c; }, 1, 2);
	ASSERT_EQUAL(123, lambdaBound(3));
}

TEST_CASE(NKContainersBind, B2_Methods) {
	NkTestCalculator calculator;
	auto scale = NkBind(&calculator, &NkTestCalculator::Scale, 5);
	ASSERT_EQUAL(15, scale());
	auto difference = NkBind(&calculator, &NkTestCalculator::Difference, 9);
	ASSERT_EQUAL(5, difference(4));
	auto unbound = NkBind0(&calculator, &NkTestCalculator::Scale);
	ASSERT_EQUAL(21, unbound(7));
}

TEST_CASE(NKContainersBind, B3_Partial) {
	auto partial = NkPartial(NkTestSubtract);
	ASSERT_EQUAL(7, partial(10, 3));
	const auto constPartial = NkPartial([](int a, int b) { return a * b; });
	ASSERT_EQUAL(12, constPartial(3, 4));
}

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
