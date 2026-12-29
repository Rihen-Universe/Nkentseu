// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Banc (25/12/2026) : l'offsetof de NKENTSEU_REFLECT_PROPERTY (NkRegistry.h) sur des classes
// réfléchies AVEC HÉRITAGE. NKENTSEU_REFLECT_CLASS ajoute `virtual GetClass()` : ces classes ne sont pas « standard
// layout », et offsetof y est « conditionnellement pris en charge » (C++17), d'où -Winvalid-offsetof.
// Le décalage rendu par la réflexion doit égaler celui mesuré sur un objet réel par un pointeur de membre (adresse
// du membre moins adresse de l'objet), pour les membres de la base comme pour ceux de la classe dérivée.
// Ce banc est vert avant comme après la mise en sourdine de l'avertissement dans la macro : l'avertissement
// disparaît, le comportement ne change pas. Ce fichier ne tait AUCUN avertissement lui-même.
// Contre-épreuve dans le même binaire : NKREFLECTION_DECALAGE_FAUX=1 décale l'attendu d'un octet ; le cas
// OffsetsMatchActualMembers doit alors ROUGIR.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkEnv.h"
#include "NKReflection/NkRegistry.h"

namespace offsetbench {

	class NkOffsetBase {
			NKENTSEU_REFLECT_CLASS(NkOffsetBase)
		public:
			nkentseu::nk_int32 health = 0;
			NKENTSEU_REFLECT_PROPERTY(health)
		public:
			nkentseu::nk_float64 speed = 0.0;
			NKENTSEU_REFLECT_PROPERTY(speed)
	};

	class NkOffsetDerived : public NkOffsetBase {
			NKENTSEU_REFLECT_CLASS(NkOffsetDerived)
		public:
			nkentseu::nk_uint8 level = 0;
			NKENTSEU_REFLECT_PROPERTY(level)
		public:
			nkentseu::nk_float32 strength = 0.0f;
			NKENTSEU_REFLECT_PROPERTY(strength)
	};

} // namespace offsetbench

namespace {

	nkentseu::nk_usize OffsetOf() {
		const char *v = nkentseu::env::GetEnvVar("NKREFLECTION_DECALAGE_FAUX");
		return (v != nullptr && v[0] == '1') ? 1u : 0u;
	}

	// Décalage réel d'un membre dans un objet, par un pointeur de membre : adresse du membre moins adresse de l'objet.
	template <typename C, typename M> nkentseu::nk_usize ActualOffset(const C &object, M C::*memberPtr) {
		const char *base = reinterpret_cast<const char *>(&object);
		const char *member = reinterpret_cast<const char *>(&(object.*memberPtr));
		return static_cast<nkentseu::nk_usize>(member - base);
	}

} // namespace

TEST_CASE(NKReflectionOffsetInheritance, OffsetsMatchActualMembers) {
	using namespace offsetbench;
	using nkentseu::nk_float32;
	using nkentseu::nk_float64;
	using nkentseu::nk_int32;
	using nkentseu::nk_uint8;
	using nkentseu::nk_usize;
	const nk_usize d = OffsetOf();

	// La base seule (les décalages réels sont calculés à part : la virgule des arguments de modèle couperait la macro).
	const NkOffsetBase b;
	const nk_usize bHealth = ActualOffset<NkOffsetBase, nk_int32>(b, &NkOffsetBase::health);
	const nk_usize bSpeed = ActualOffset<NkOffsetBase, nk_float64>(b, &NkOffsetBase::speed);
	ASSERT_EQUAL(bHealth + d, NkOffsetBase::GethealthProperty().GetOffset());
	ASSERT_EQUAL(bSpeed + d, NkOffsetBase::GetspeedProperty().GetOffset());

	// La classe dérivée : ses membres, et ceux de la base vus depuis la dérivée (pointeur de membre de la base
	// converti en pointeur de membre de la dérivée ; la base simple est en tête de l'objet).
	const NkOffsetDerived e;
	const nk_usize eLevel = ActualOffset<NkOffsetDerived, nk_uint8>(e, &NkOffsetDerived::level);
	const nk_usize eStrength = ActualOffset<NkOffsetDerived, nk_float32>(e, &NkOffsetDerived::strength);
	const nk_usize eHealth = ActualOffset<NkOffsetDerived, nk_int32>(e, &NkOffsetBase::health);
	const nk_usize eSpeed = ActualOffset<NkOffsetDerived, nk_float64>(e, &NkOffsetBase::speed);
	ASSERT_EQUAL(eLevel + d, NkOffsetDerived::GetlevelProperty().GetOffset());
	ASSERT_EQUAL(eStrength + d, NkOffsetDerived::GetstrengthProperty().GetOffset());
	ASSERT_EQUAL(eHealth + d, NkOffsetBase::GethealthProperty().GetOffset());
	ASSERT_EQUAL(eSpeed + d, NkOffsetBase::GetspeedProperty().GetOffset());

	// Les membres de la dérivée viennent après ceux de la base (le pointeur de table virtuelle est partagé).
	ASSERT_TRUE(NkOffsetDerived::GetlevelProperty().GetOffset() >=
				NkOffsetBase::GetspeedProperty().GetOffset() + sizeof(nk_float64));
}
