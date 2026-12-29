// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_sharedptr_conversion.cpp
// =============================================================================
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
//
// Description :
// NkSharedPtr<Derivee> se convertit en NkSharedPtr<Base>, comme
// std::shared_ptr : copie (compteur partage) et deplacement (source videe).
//
// POURQUOI (21/10/2026) : les exemples de NKLogger (NkLogger.h l. 107, 181,
// 186, signales par des apprenants) passent NkMakeShared<NkConsoleSink>() a
// NkLogger::AddSink(NkSharedPtr<NkISink>). Sans conversion vers la base, cet
// usage ne compilait pas : le code du depot contournait par
// « NkSharedPtr<NkISink> s(new NkConsoleSink()) ».
//
// PRE-ENREGISTREMENT :
//   (c1) copie Derivee -> Base : meme objet, UseCount 2 des deux cotes
//   (c2) deplacement Derivee -> Base : source vide, UseCount 1, meme objet
//   (c3) destruction UNE fois, par le type REEL, meme sans destructeur virtuel
//        dans la base (le bloc de controle garde NkSharedControlBlock<Derivee>)
//   (c4) Derivee -> const Base, et pointeur nul converti reste nul
//   (c5) la conversion n'existe QUE si Derivee* -> Base* existe : deux
//        surcharges Pick(NkSharedPtr<A>) et Pick(NkSharedPtr<B>), un
//        NkSharedPtr<NkTestDerivedFromA> choisit A sans ambiguite (une conversion non
//        contrainte rendrait l'appel ambigu : erreur de compilation)
// Contre-epreuve : retirer les deux constructeurs de conversion -> ce fichier
// ne compile plus ; retirer la contrainte -> (c5) ne compile plus (ambigu).
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKMemory/NkSharedPtr.h"

using namespace nkentseu;
using namespace nkentseu::memory;

namespace {

	int gDestroyedV = 0;
	int gDestroyedNV = 0;

	struct NkTestBaseV {
			virtual ~NkTestBaseV() = default;
			int value = 7;
	};

	struct NkTestDerivedV : NkTestBaseV {
			~NkTestDerivedV() override {
				++gDestroyedV;
			}
	};

	// Base SANS destructeur virtuel : la destruction doit quand meme passer par
	// ~NkTestDerivedNV, parce que le bloc de controle connait le type reel.
	struct NkTestBaseNV {
			int x = 3;
	};

	struct NkTestDerivedNV : NkTestBaseNV {
			~NkTestDerivedNV() {
				++gDestroyedNV;
			}
	};

	struct NkTestA {
			int a = 1;
	};

	struct NkTestB {
			int b = 2;
	};

	struct NkTestDerivedFromA : NkTestA {};

	int Pick(const NkSharedPtr<NkTestA> &) {
		return 1;
	}

	int Pick(const NkSharedPtr<NkTestB> &) {
		return 2;
	}

} // namespace

TEST_CASE(NKMemorySharedPtrConversion, C1_CopyToBase) {
	gDestroyedV = 0;
	{
		NkSharedPtr<NkTestDerivedV> d = NkMakeShared<NkTestDerivedV>();
		NkSharedPtr<NkTestBaseV> b = d;
		ASSERT_TRUE(static_cast<NkTestBaseV *>(d.Get()) == b.Get());
		ASSERT_EQUAL(2, d.UseCount());
		ASSERT_EQUAL(2, b.UseCount());
		ASSERT_EQUAL(7, b->value);
	}
	ASSERT_EQUAL(1, gDestroyedV);
}

TEST_CASE(NKMemorySharedPtrConversion, C2_MoveToBase) {
	gDestroyedV = 0;
	{
		NkSharedPtr<NkTestDerivedV> d = NkMakeShared<NkTestDerivedV>();
		NkTestDerivedV *raw = d.Get();
		NkSharedPtr<NkTestBaseV> b = static_cast<NkSharedPtr<NkTestDerivedV> &&>(d);
		ASSERT_TRUE(d.Get() == nullptr);
		ASSERT_EQUAL(0, d.UseCount());
		ASSERT_EQUAL(1, b.UseCount());
		ASSERT_TRUE(static_cast<NkTestBaseV *>(raw) == b.Get());
	}
	ASSERT_EQUAL(1, gDestroyedV);
}

TEST_CASE(NKMemorySharedPtrConversion, C3_DestroyedThroughRealType) {
	gDestroyedNV = 0;
	{
		NkSharedPtr<NkTestBaseNV> b = NkMakeShared<NkTestDerivedNV>();
		ASSERT_EQUAL(1, b.UseCount());
		ASSERT_EQUAL(3, b->x);
	}
	ASSERT_EQUAL(1, gDestroyedNV);

	gDestroyedNV = 0;
	{
		NkSharedPtr<NkTestBaseNV> b;
		{
			NkSharedPtr<NkTestDerivedNV> d = NkMakeShared<NkTestDerivedNV>();
			b = d; // conversion puis affectation
			ASSERT_EQUAL(2, b.UseCount());
		}
		ASSERT_EQUAL(0, gDestroyedNV); // b le garde vivant
		ASSERT_EQUAL(1, b.UseCount());
	}
	ASSERT_EQUAL(1, gDestroyedNV);
}

TEST_CASE(NKMemorySharedPtrConversion, C4_ConstAndNull) {
	NkSharedPtr<NkTestDerivedV> d = NkMakeShared<NkTestDerivedV>();
	NkSharedPtr<const NkTestBaseV> cb = d;
	ASSERT_EQUAL(2, cb.UseCount());
	ASSERT_EQUAL(7, cb->value);

	NkSharedPtr<NkTestDerivedV> empty;
	NkSharedPtr<NkTestBaseV> emptyBase = empty;
	ASSERT_TRUE(emptyBase.Get() == nullptr);
	ASSERT_EQUAL(0, emptyBase.UseCount());
}

TEST_CASE(NKMemorySharedPtrConversion, C5_ConstrainedConversion) {
	NkSharedPtr<NkTestDerivedFromA> p = NkMakeShared<NkTestDerivedFromA>();
	ASSERT_EQUAL(1, Pick(p));
}
