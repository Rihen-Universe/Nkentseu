// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Banc E1b (agent scripts, 25/11/2026) : une structure écrite SANS MACRO
// (genere/monjeu.h) est décrite par le code GÉNÉRÉ (genere/monjeu.reflet.gen.inl,
// produit par generer_reflet.py) : classe, champs, décalages, valeurs lues et
// écrites, documentation, méthodes liées à leur classe avec le nom de leurs
// paramètres ; l'enregistrement est explicite et idempotent.
//
// Attendus écrits à la main d'après monjeu.h. Contre-épreuve dans le même
// binaire : NKREFLECTION_REFLET_ATTENDU_FAUX=1 décale d'un champ l'attendu du
// décalage de regenParS ; le cas ReflexionSansMacro doit alors ROUGIR.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkEnv.h"
#include "NKReflection/NkReflectVariant.h"
#include "genere/monjeu.reflet.gen.inl"

using namespace nkentseu;
using namespace nkentseu::reflection;

namespace {

	bool AttenduFaux() {
		const char *v = env::GetEnvVar("NKREFLECTION_REFLET_ATTENDU_FAUX");
		return v != nullptr && v[0] == '1';
	}

	bool Egales(const nk_char *x, const nk_char *y) {
		if (x == nullptr || y == nullptr) {
			return x == y;
		}
		while (*x != '\0' && *x == *y) {
			++x;
			++y;
		}
		return *x == *y;
	}

} // namespace

TEST_CASE(NKReflectionRefletGenere, ReflexionSansMacro) {
	NkRegistry &registre = NkRegistry::Get();
	// La structure seule, sans macro, est inconnue tant que le code généré n'a pas tourné.
	ASSERT_TRUE(registre.FindClass("monjeu::Vie") == nullptr);
	ASSERT_TRUE(NkTypeOf<monjeu::Vie>().GetClass() == nullptr);

	NkEnregistrer_monjeu();

	const NkClass *vie = registre.FindClass("monjeu::Vie");
	ASSERT_NOT_NULL(vie);
	if (vie == nullptr) {
		return;
	}
	ASSERT_TRUE(NkTypeOf<monjeu::Vie>().GetClass() == vie); // lien NkType -> NkClass posé
	ASSERT_EQUAL(sizeof(monjeu::Vie), vie->GetSize());
	ASSERT_EQUAL(static_cast<nk_usize>(3), vie->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(2), vie->GetMethodCount());

	// Les champs, dans l'ordre de la déclaration, chacun à son décalage.
	ASSERT_TRUE(Egales("points", vie->GetPropertyAt(0)->GetName()));
	ASSERT_TRUE(Egales("maximum", vie->GetPropertyAt(1)->GetName()));
	ASSERT_TRUE(Egales("regenParS", vie->GetPropertyAt(2)->GetName()));
	const NkProperty *regen = vie->GetProperty("regenParS");
	ASSERT_NOT_NULL(regen);
	if (regen == nullptr) {
		return;
	}
	const nk_usize attenduRegen = offsetof(monjeu::Vie, regenParS) + (AttenduFaux() ? sizeof(monjeu::float32) : 0u);
	ASSERT_EQUAL(attenduRegen, regen->GetOffset());
	ASSERT_EQUAL(offsetof(monjeu::Vie, points), vie->GetProperty("points")->GetOffset());
	ASSERT_TRUE(&regen->GetType() == &NkTypeOf<nk_float32>());
	ASSERT_TRUE(Egales("regagne 5 points par seconde", regen->GetTooltip()));

	// Lire et écrire par la réflexion, sur un vrai objet.
	monjeu::Vie v;
	v.regenParS = 7.5f;
	ASSERT_NEAR(7.5f, regen->GetValue<nk_float32>(&v), 1e-6f);
	vie->GetProperty("points")->SetValue<nk_float32>(&v, 42.f);
	ASSERT_NEAR(42.f, v.points, 1e-6f);

	// Les méthodes : liées à la classe, avec le nom de leur paramètre.
	const NkMethod *soigner = vie->GetMethod("Soigner");
	ASSERT_NOT_NULL(soigner);
	if (soigner == nullptr) {
		return;
	}
	ASSERT_TRUE(soigner->IsClassBound());
	ASSERT_TRUE(Egales("quantite", soigner->GetParameterName(0)));
	NkReflectVariant arg[1] = {NkReflectVariant::From<nk_float32>(100.f)};
	soigner->InvokeVariant(&v, arg, 1);
	ASSERT_NEAR(100.f, v.points, 1e-6f); // plafonné au maximum
	const NkMethod *manque = vie->GetMethod("Manque");
	ASSERT_NOT_NULL(manque);
	if (manque == nullptr) {
		return;
	}
	ASSERT_TRUE(manque->IsConst());
	v.points = 64.f;
	ASSERT_NEAR(36.f, static_cast<nk_float32>(manque->InvokeVariant(&v, nullptr, 0).ToFloat64()), 1e-6f);

	// Poison : deux champs, aucune méthode.
	const NkClass *poison = registre.FindClass("monjeu::Poison");
	ASSERT_NOT_NULL(poison);
	if (poison == nullptr) {
		return;
	}
	ASSERT_EQUAL(static_cast<nk_usize>(2), poison->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(0), poison->GetMethodCount());
	ASSERT_EQUAL(offsetof(monjeu::Poison, resteS), poison->GetProperty("resteS")->GetOffset());

	// Idempotent : un second appel n'ajoute rien.
	const nk_usize classes = registre.GetClassCount();
	NkEnregistrer_monjeu();
	ASSERT_EQUAL(classes, registre.GetClassCount());
	ASSERT_EQUAL(static_cast<nk_usize>(3), vie->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(2), vie->GetMethodCount());
}
