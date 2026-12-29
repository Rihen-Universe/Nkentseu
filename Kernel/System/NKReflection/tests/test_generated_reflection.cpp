// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Banc E1b (agent scripts, 25/11/2026) : une structure écrite SANS MACRO
// (genere/monjeu.h) est décrite par le code GÉNÉRÉ (genere/monjeu.reflet.gen.inl,
// produit par generer_reflet.py) : classe, champs, décalages, valeurs lues et
// écrites, documentation, méthodes liées à leur classe avec le nom de leurs
// paramètres ; l'enregistrement est explicite et idempotent.
//
// Attendus écrits à la main d'après monjeu.h. Contre-épreuve dans le même
// binaire : NKREFLECTION_REFLET_ATTENDU_FAUX=1 décale d'un champ l'attendu du
// décalage de regenParS ; le cas ReflectionWithoutMacro doit alors ROUGIR.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkEnv.h"
#include "NKReflection/NkReflectVariant.h"
#include "genere/monjeu.reflet.gen.inl"

using namespace nkentseu;
using namespace nkentseu::reflection;

namespace {

	bool ExpectedFalse() {
		const char *v = env::GetEnvVar("NKREFLECTION_REFLET_ATTENDU_FAUX");
		return v != nullptr && v[0] == '1';
	}

	bool SameText(const nk_char *x, const nk_char *y) {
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

TEST_CASE(NKReflectionGeneratedReflection, ReflectionWithoutMacro) {
	NkRegistry &registry = NkRegistry::Get();
	// La structure seule, sans macro, est inconnue tant que le code généré n'a pas tourné.
	ASSERT_TRUE(registry.FindClass("monjeu::Vie") == nullptr);
	ASSERT_TRUE(NkTypeOf<monjeu::Vie>().GetClass() == nullptr);

	NkEnregistrer_monjeu();

	const NkClass *health = registry.FindClass("monjeu::Vie");
	ASSERT_NOT_NULL(health);
	if (health == nullptr) {
		return;
	}
	ASSERT_TRUE(NkTypeOf<monjeu::Vie>().GetClass() == health); // lien NkType -> NkClass posé
	ASSERT_EQUAL(sizeof(monjeu::Vie), health->GetSize());
	ASSERT_EQUAL(static_cast<nk_usize>(3), health->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(2), health->GetMethodCount());

	// Les champs, dans l'ordre de la déclaration, chacun à son décalage.
	ASSERT_TRUE(SameText("points", health->GetPropertyAt(0)->GetName()));
	ASSERT_TRUE(SameText("maximum", health->GetPropertyAt(1)->GetName()));
	ASSERT_TRUE(SameText("regenParS", health->GetPropertyAt(2)->GetName()));
	const NkProperty *regen = health->GetProperty("regenParS");
	ASSERT_NOT_NULL(regen);
	if (regen == nullptr) {
		return;
	}
	const nk_usize expectedRegen = offsetof(monjeu::Vie, regenParS) + (ExpectedFalse() ? sizeof(monjeu::float32) : 0u);
	ASSERT_EQUAL(expectedRegen, regen->GetOffset());
	ASSERT_EQUAL(offsetof(monjeu::Vie, points), health->GetProperty("points")->GetOffset());
	ASSERT_TRUE(&regen->GetType() == &NkTypeOf<nk_float32>());
	ASSERT_TRUE(SameText("regagne 5 points par seconde", regen->GetTooltip()));

	// Lire et écrire par la réflexion, sur un vrai objet.
	monjeu::Vie v;
	v.regenParS = 7.5f;
	ASSERT_NEAR(7.5f, regen->GetValue<nk_float32>(&v), 1e-6f);
	health->GetProperty("points")->SetValue<nk_float32>(&v, 42.f);
	ASSERT_NEAR(42.f, v.points, 1e-6f);

	// Les méthodes : liées à la classe, avec le nom de leur paramètre.
	const NkMethod *heal = health->GetMethod("Soigner");
	ASSERT_NOT_NULL(heal);
	if (heal == nullptr) {
		return;
	}
	ASSERT_TRUE(heal->IsClassBound());
	ASSERT_TRUE(SameText("quantite", heal->GetParameterName(0)));
	NkReflectVariant arg[1] = {NkReflectVariant::From<nk_float32>(100.f)};
	heal->InvokeVariant(&v, arg, 1);
	ASSERT_NEAR(100.f, v.points, 1e-6f); // plafonné au maximum
	const NkMethod *missing = health->GetMethod("Manque");
	ASSERT_NOT_NULL(missing);
	if (missing == nullptr) {
		return;
	}
	ASSERT_TRUE(missing->IsConst());
	v.points = 64.f;
	ASSERT_NEAR(36.f, static_cast<nk_float32>(missing->InvokeVariant(&v, nullptr, 0).ToFloat64()), 1e-6f);

	// Poison : deux champs, aucune méthode.
	const NkClass *poison = registry.FindClass("monjeu::Poison");
	ASSERT_NOT_NULL(poison);
	if (poison == nullptr) {
		return;
	}
	ASSERT_EQUAL(static_cast<nk_usize>(2), poison->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(0), poison->GetMethodCount());
	ASSERT_EQUAL(offsetof(monjeu::Poison, resteS), poison->GetProperty("resteS")->GetOffset());

	// Idempotent : un second appel n'ajoute rien.
	const nk_usize classes = registry.GetClassCount();
	NkEnregistrer_monjeu();
	ASSERT_EQUAL(classes, registry.GetClassCount());
	ASSERT_EQUAL(static_cast<nk_usize>(3), health->GetPropertyCount());
	ASSERT_EQUAL(static_cast<nk_usize>(2), health->GetMethodCount());
}
