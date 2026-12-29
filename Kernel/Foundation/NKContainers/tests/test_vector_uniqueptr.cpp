// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_vector_uniqueptr.cpp
// =============================================================================
// Description :
//   Les essais d'un NkVector de NkUniquePtr recevant un type dérivé.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// =============================================================================
// test_vector_uniqueptr.cpp
//
// Un NkVector<NkUniquePtr<Base>> recoit un Derivee : c'est la forme exacte de
// l'erreur de compilation du 02/11 (Scene de FoodHunt). Le destructeur virtuel
// est appele UNE seule fois, y compris apres une reallocation du vecteur.
// Contre-epreuve : retirer les gabarits de conversion de NkUniquePtr ->
// ce fichier ne compile plus.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/Sequential/NkVector.h"
#include "NKMemory/NkUniquePtr.h"

using namespace nkentseu;
using namespace nkentseu::memory;

namespace {

	int gDestroyed = 0;

	struct NkTestBase {
			virtual ~NkTestBase() = default;
			int value = 9;
	};

	struct NkTestDerived : NkTestBase {
			~NkTestDerived() override {
				++gDestroyed;
			}
	};

} // namespace

TEST_CASE(NKContainersVectorUniquePtr, DerivedInBaseVector) {
	gDestroyed = 0;
	{
		NkVector<NkUniquePtr<NkTestBase>> v;
		for (int i = 0; i < 20; ++i) { // 20 : force plusieurs reallocations
			v.PushBack(NkUniquePtr<NkTestBase>(NkMakeUnique<NkTestDerived>()));
		}
		ASSERT_EQUAL(20, static_cast<int>(v.Size()));
		ASSERT_EQUAL(9, v[7]->value);
		ASSERT_EQUAL(0, gDestroyed);
	}
	ASSERT_EQUAL(20, gDestroyed);
}
