// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_core_utility_smoke.cpp
// =============================================================================
// Description :
//   Essais rapides de NkInvoke, NkOptional et NkVariant.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCore/NkInvoke.h"
#include "NKCore/NkOptional.h"
#include "NKCore/NkVariant.h"

TEST_CASE(NKCoreUtility, OptionalVariantInvokeSmoke) {
	nkentseu::NkOptional<int> maybe;
	ASSERT_FALSE(maybe.HasValue());
	maybe.Emplace(42);
	ASSERT_TRUE(maybe.HasValue());
	ASSERT_EQUAL(42, maybe.Value());

	nkentseu::NkVariant<int, float> value;
	value.Emplace<int>(7);
	ASSERT_TRUE(value.HoldsAlternative<int>());
	ASSERT_EQUAL(7, value.Get<int>());

	struct NkTestWorker {
			int base = 3;

			int Add(int x) {
				return base + x;
			}
	};

	NkTestWorker worker;
	const int result = nkentseu::NkInvoke(&NkTestWorker::Add, worker, 9);
	ASSERT_EQUAL(12, result);

	int &ref = nkentseu::NkInvoke(&NkTestWorker::base, worker);
	ref = 10;
	ASSERT_EQUAL(10, worker.base);
}
