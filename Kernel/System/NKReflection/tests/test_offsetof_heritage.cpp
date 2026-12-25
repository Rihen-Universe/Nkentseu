// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Banc (25/12/2026, petite-carte-1) : l'offsetof de NKENTSEU_REFLECT_PROPERTY (NkRegistry.h) sur des classes
// réfléchies AVEC HÉRITAGE. NKENTSEU_REFLECT_CLASS ajoute `virtual GetClass()` : ces classes ne sont pas « standard
// layout », et offsetof y est « conditionnellement pris en charge » (C++17), d'où -Winvalid-offsetof.
// Le décalage rendu par la réflexion doit égaler celui mesuré sur un objet réel par un pointeur de membre (adresse
// du membre moins adresse de l'objet), pour les membres de la base comme pour ceux de la classe dérivée.
// Ce banc est vert avant comme après la mise en sourdine de l'avertissement dans la macro : l'avertissement
// disparaît, le comportement ne change pas. Ce fichier ne tait AUCUN avertissement lui-même.
// Contre-épreuve dans le même binaire : NKREFLECTION_DECALAGE_FAUX=1 décale l'attendu d'un octet ; le cas
// DecalagesEgauxAuxMembresReels doit alors ROUGIR.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkEnv.h"
#include "NKReflection/NkRegistry.h"

namespace bancdecalage {

	class Base {
			NKENTSEU_REFLECT_CLASS(Base)
		public:
			nkentseu::nk_int32 vie = 0;
			NKENTSEU_REFLECT_PROPERTY(vie)
		public:
			nkentseu::nk_float64 vitesse = 0.0;
			NKENTSEU_REFLECT_PROPERTY(vitesse)
	};

	class Derivee : public Base {
			NKENTSEU_REFLECT_CLASS(Derivee)
		public:
			nkentseu::nk_uint8 niveau = 0;
			NKENTSEU_REFLECT_PROPERTY(niveau)
		public:
			nkentseu::nk_float32 force = 0.0f;
			NKENTSEU_REFLECT_PROPERTY(force)
	};

} // namespace bancdecalage

namespace {

	nkentseu::nk_usize Decale() {
		const char *v = nkentseu::env::GetEnvVar("NKREFLECTION_DECALAGE_FAUX");
		return (v != nullptr && v[0] == '1') ? 1u : 0u;
	}

	// Décalage réel d'un membre dans un objet, par un pointeur de membre : adresse du membre moins adresse de l'objet.
	template <typename C, typename M>
	nkentseu::nk_usize DecalageReel(const C &objet, M C::*membre) {
		const char *debut = reinterpret_cast<const char *>(&objet);
		const char *champ = reinterpret_cast<const char *>(&(objet.*membre));
		return static_cast<nkentseu::nk_usize>(champ - debut);
	}

} // namespace

TEST_CASE(NKReflectionDecalageHeritage, DecalagesEgauxAuxMembresReels) {
	using namespace bancdecalage;
	using nkentseu::nk_float32;
	using nkentseu::nk_float64;
	using nkentseu::nk_int32;
	using nkentseu::nk_uint8;
	using nkentseu::nk_usize;
	const nk_usize d = Decale();

	// La base seule (les décalages réels sont calculés à part : la virgule des arguments de modèle couperait la macro).
	const Base b;
	const nk_usize bVie = DecalageReel<Base, nk_int32>(b, &Base::vie);
	const nk_usize bVitesse = DecalageReel<Base, nk_float64>(b, &Base::vitesse);
	ASSERT_EQUAL(bVie + d, Base::GetvieProperty().GetOffset());
	ASSERT_EQUAL(bVitesse + d, Base::GetvitesseProperty().GetOffset());

	// La classe dérivée : ses membres, et ceux de la base vus depuis la dérivée (pointeur de membre de la base
	// converti en pointeur de membre de la dérivée ; la base simple est en tête de l'objet).
	const Derivee e;
	const nk_usize eNiveau = DecalageReel<Derivee, nk_uint8>(e, &Derivee::niveau);
	const nk_usize eForce = DecalageReel<Derivee, nk_float32>(e, &Derivee::force);
	const nk_usize eVie = DecalageReel<Derivee, nk_int32>(e, &Base::vie);
	const nk_usize eVitesse = DecalageReel<Derivee, nk_float64>(e, &Base::vitesse);
	ASSERT_EQUAL(eNiveau + d, Derivee::GetniveauProperty().GetOffset());
	ASSERT_EQUAL(eForce + d, Derivee::GetforceProperty().GetOffset());
	ASSERT_EQUAL(eVie + d, Base::GetvieProperty().GetOffset());
	ASSERT_EQUAL(eVitesse + d, Base::GetvitesseProperty().GetOffset());

	// Les membres de la dérivée viennent après ceux de la base (le pointeur de table virtuelle est partagé).
	ASSERT_TRUE(Derivee::GetniveauProperty().GetOffset() >= Base::GetvitesseProperty().GetOffset() + sizeof(nk_float64));
}
