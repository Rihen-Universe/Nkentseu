// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Essai de fumée du module NKReflection.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKReflection/NkType.h"
#include "NKReflection/NkRegistry.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringView.h"

using namespace nkentseu::reflection;

TEST_CASE(NKReflectionSmoke, TypeCategoryBasics) {
	const NkType &ti = NkTypeOf<nkentseu::nk_int32>();
	const NkType &tf = NkTypeOf<nkentseu::nk_float32>();

	ASSERT_EQUAL(NkTypeCategory::NK_TypeCategory_Int_32, ti.GetCategory());
	ASSERT_EQUAL(NkTypeCategory::NK_TypeCategory_Float_32, tf.GetCategory());
	ASSERT_TRUE(ti.GetSize() == sizeof(nkentseu::nk_int32));
}

TEST_CASE(NKReflectionSmoke, RegistryTypeAccessor) {
	const NkType *t = NkRegistry::Get().GetType<nkentseu::nk_uint64>();
	ASSERT_NOT_NULL(t);
	ASSERT_TRUE(t->GetSize() == sizeof(nkentseu::nk_uint64));
}

// ---------------------------------------------------------------------------
// PHASE 1 : NkReflectVariant (valeur type-erased)
// ---------------------------------------------------------------------------

TEST_CASE(NKReflectionSmoke, VariantPrimitiveRoundTrip) {
	NkReflectVariant vi = NkReflectVariant::From<nkentseu::nk_int32>(42);
	ASSERT_TRUE(vi.IsValid());
	ASSERT_EQUAL(NkTypeCategory::NK_TypeCategory_Int_32, vi.GetCategory());

	nkentseu::nk_int32 out = 0;
	ASSERT_TRUE(vi.Get<nkentseu::nk_int32>(out));
	ASSERT_TRUE(out == 42);

	// Coercions
	ASSERT_TRUE(vi.ToInt64() == 42);
	ASSERT_TRUE(vi.ToFloat64() == 42.0);
	ASSERT_TRUE(vi.ToBool() == true);
}

TEST_CASE(NKReflectionSmoke, VariantFloatAndString) {
	NkReflectVariant vf = NkReflectVariant::From<nkentseu::nk_float32>(2.5f);
	ASSERT_TRUE(vf.ToFloat64() == 2.5);

	nkentseu::NkString hello("hello");
	NkReflectVariant vs = NkReflectVariant::From<nkentseu::NkString>(hello);
	ASSERT_TRUE(vs.IsValid());
	ASSERT_EQUAL(NkTypeCategory::NK_TypeCategory_String, vs.GetCategory());

	nkentseu::NkString back;
	ASSERT_TRUE(vs.Get<nkentseu::NkString>(back));
	ASSERT_TRUE(nkentseu::NkStringView(back.CStr()).Equals("hello"));

	// Copie profonde : la copie est independante de la source.
	NkReflectVariant copy = vs;
	nkentseu::NkString back2;
	ASSERT_TRUE(copy.Get<nkentseu::NkString>(back2));
	ASSERT_TRUE(nkentseu::NkStringView(back2.CStr()).Equals("hello"));
}

// ---------------------------------------------------------------------------
// PHASE 1 : classe reflechie + Get/SetValueGeneric + auto-register
// ---------------------------------------------------------------------------

// Note de design : NKENTSEU_REFLECT_PROPERTY se termine par `private:`. Pour
// garder les membres accessibles dans le test, on declare chaque membre dans une
// section `public:` puis on reflechit via NKENTSEU_REFLECT_PROPERTY (qui ajoute
// l'accesseur + le registrar d'auto-enregistrement).
//
// 26/11/2026, zéro avertissement : NKENTSEU_REFLECT_CLASS ajoute `virtual GetClass()`, donc NkMonster
// n'est pas « standard layout », et l'offsetof de NKENTSEU_REFLECT_PROPERTY (NkRegistry.h) donnait trois
// -Winvalid-offsetof (lignes de health, speed, name). offsetof sur une telle classe est « conditionnellement pris
// en charge » en C++17 ; Clang le calcule exactement pour une classe sans base virtuelle, ce qu'est NkMonster (le
// banc GetSetValueGenericRoundTrip le vérifie en relisant les trois champs). L'avertissement est donc tu ICI
// seulement, autour de la classe ; ce que le banc vérifie ne change pas. La racine (la macro elle-même) touche
// un en-tête lu par tout le moteur : lot à part.
NKENTSEU_DISABLE_WARNING_PUSH
NKENTSEU_DISABLE_WARNING_CLANG("-Winvalid-offsetof")

class NkMonster {
		NKENTSEU_REFLECT_CLASS(NkMonster)
	public:
		nkentseu::nk_int32 health;
		NKENTSEU_REFLECT_PROPERTY(health)
	public:
		nkentseu::nk_float32 speed;
		NKENTSEU_REFLECT_PROPERTY(speed)
	public:
		nkentseu::NkString name;
		NKENTSEU_REFLECT_PROPERTY(name)
};

NKENTSEU_DISABLE_WARNING_POP

// Enregistrement de la classe dans le registre global (auto avant main()).
NKENTSEU_REGISTER_CLASS(NkMonster)

TEST_CASE(NKReflectionSmoke, ClassAutoRegisterProperties) {
	const NkClass &cls = NkMonster::GetStaticClass();

	// Les 3 proprietes doivent etre auto-enregistrees par NKENTSEU_PROPERTY.
	ASSERT_TRUE(cls.GetPropertyCount() == 3);

	ASSERT_NOT_NULL(cls.GetProperty("health"));
	ASSERT_NOT_NULL(cls.GetProperty("speed"));
	ASSERT_NOT_NULL(cls.GetProperty("name"));

	// La classe doit etre trouvable via le registre global.
	const NkClass *found = NkRegistry::Get().FindClass("NkMonster");
	ASSERT_NOT_NULL(found);
}

TEST_CASE(NKReflectionSmoke, GetSetValueGenericRoundTrip) {
	NkMonster m;
	m.health = 100;
	m.speed = 3.5f;
	m.name = nkentseu::NkString("Orc");

	const NkClass &cls = NkMonster::GetStaticClass();
	const NkProperty *healthProp = cls.GetProperty("health");
	const NkProperty *speedProp = cls.GetProperty("speed");
	const NkProperty *nameProp = cls.GetProperty("name");
	ASSERT_NOT_NULL(healthProp);
	ASSERT_NOT_NULL(speedProp);
	ASSERT_NOT_NULL(nameProp);

	// GetValueGeneric : lecture type-erased.
	NkReflectVariant vh = healthProp->GetValueGeneric(&m);
	ASSERT_TRUE(vh.IsValid());
	ASSERT_TRUE(vh.ToInt64() == 100);

	NkReflectVariant vs = speedProp->GetValueGeneric(&m);
	ASSERT_TRUE(vs.ToFloat64() == 3.5);

	NkReflectVariant vn = nameProp->GetValueGeneric(&m);
	ASSERT_EQUAL(NkTypeCategory::NK_TypeCategory_String, vn.GetCategory());
	ASSERT_TRUE(nkentseu::NkStringView(vn.ToString().CStr()).Equals("Orc"));

	// SetValueGeneric : ecriture type-erased -> l'instance doit changer.
	ASSERT_TRUE(healthProp->SetValueGeneric(&m, NkReflectVariant::From<nkentseu::nk_int32>(250)));
	ASSERT_TRUE(m.health == 250);

	ASSERT_TRUE(speedProp->SetValueGeneric(&m, NkReflectVariant::From<nkentseu::nk_float32>(9.0f)));
	ASSERT_TRUE(m.speed == 9.0f);

	ASSERT_TRUE(
		nameProp->SetValueGeneric(&m, NkReflectVariant::From<nkentseu::NkString>(nkentseu::NkString("Goblin"))));
	ASSERT_TRUE(nkentseu::NkStringView(m.name.CStr()).Equals("Goblin"));

	// Round-trip complet : relire apres ecriture.
	ASSERT_TRUE(healthProp->GetValueGeneric(&m).ToInt64() == 250);

	// Coercion numerique : ecrire un int dans speed (float).
	ASSERT_TRUE(speedProp->SetValueGeneric(&m, NkReflectVariant::From<nkentseu::nk_int32>(12)));
	ASSERT_TRUE(m.speed == 12.0f);
}
