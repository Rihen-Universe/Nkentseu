// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_uniqueptr_conversion.cpp
// =============================================================================
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
//
// Description :
// NkUniquePtr<Derivee> se convertit en NkUniquePtr<Base> par deplacement
// (construction et affectation), comme std::unique_ptr. Cause : l'erreur de
// compilation du 02/11 (un conteneur de NkUniquePtr<Base> recevant un Derivee).
//
// PRE-ENREGISTREMENT :
//   (c1) construction : la source devient vide, la destruction a lieu UNE fois
//   (c2) affectation : l'ancien contenu de la cible est detruit, la source vide
//   (c3) la conversion n'existe que si Base est une base de Derivee
// Contre-epreuve : retirer les deux gabarits de conversion de NkUniquePtr ->
// ce fichier ne compile plus ; mettre un double Delete -> (c1) donne 2.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkUniquePtr.h"

using namespace nkentseu;
using namespace nkentseu::memory;

namespace {

	int gDestroyed = 0;

	struct Base {
			virtual ~Base() = default;
			int value = 5;
	};

	struct Derived : Base {
			~Derived() override {
				++gDestroyed;
			}
	};

	struct Unrelated {};

	// Vrai si NkUniquePtr<A> se construit depuis NkUniquePtr<B>&& (comme Probe de NkIsPointerConvertible,
	// NkSharedPtr.h)
	template <typename A, typename B> struct Convertible {
		private:
			static char Probe(NkUniquePtr<A>) noexcept;
			static long Probe(...) noexcept;

		public:
			static constexpr bool value =
				sizeof(Probe(static_cast<NkUniquePtr<B> &&>(*static_cast<NkUniquePtr<B> *>(nullptr)))) == sizeof(char);
	};

} // namespace

TEST_CASE(NKMemoryUniquePtrConversion, C1_Construction) {
	gDestroyed = 0;
	{
		NkUniquePtr<Derived> d = NkMakeUnique<Derived>();
		Derived *raw = d.Get();
		NkUniquePtr<Base> b(static_cast<NkUniquePtr<Derived> &&>(d));
		ASSERT_TRUE(d.Get() == nullptr);
		ASSERT_TRUE(static_cast<Base *>(raw) == b.Get());
		ASSERT_EQUAL(5, b->value);
	}
	ASSERT_EQUAL(1, gDestroyed);
}

TEST_CASE(NKMemoryUniquePtrConversion, C2_Assignment) {
	gDestroyed = 0;
	{
		NkUniquePtr<Base> b = NkMakeUnique<Derived>();
		NkUniquePtr<Derived> d = NkMakeUnique<Derived>();
		b = static_cast<NkUniquePtr<Derived> &&>(d);
		ASSERT_EQUAL(1, gDestroyed); // l'ancien contenu de b est parti
		ASSERT_TRUE(d.Get() == nullptr);
		ASSERT_TRUE(b.Get() != nullptr);
	}
	ASSERT_EQUAL(2, gDestroyed);
}

TEST_CASE(NKMemoryUniquePtrConversion, C3_OnlyToABase) {
	ASSERT_TRUE((Convertible<Base, Derived>::value));
	ASSERT_FALSE((Convertible<Derived, Base>::value));
	ASSERT_FALSE((Convertible<Unrelated, Derived>::value));
}
