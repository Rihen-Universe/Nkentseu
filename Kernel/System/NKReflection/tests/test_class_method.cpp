// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Banc E1a (agent scripts, 25/11/2026) : une NkMethod liée à sa CLASSE
// (NkMethod::MakeFromClassMember) agit sur l'objet qu'on passe à Invoke et à
// InvokeVariant ; une seule NkMethod sert tous les objets de la classe. C'est ce
// qu'exigent les langages de script et le Blueprint (CONCEPTION_SCRIPTS.md, M5, M6).
//
// Contre-épreuve DANS LE MÊME BINAIRE : NKREFLECTION_METHODE_CAPTUREE=1 construit
// les méthodes avec l'ANCIEN MakeFromMember (instance capturée sur le premier
// objet). Les cas InvokeTargetsPassedObject et InvokeVariantTargetsPassedObject doivent
// alors ROUGIR : l'objet modifié n'est pas celui qu'on a passé.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKReflection/NkMethod.h"
#include "NKReflection/NkType.h"
#include "NKReflection/NkReflectVariant.h"
#include "NKPlatform/NkEnv.h"

using namespace nkentseu;
using namespace nkentseu::reflection;

namespace {

	struct HealthBench {
			nk_float32 points = 50.f;
			nk_float32 maximum = 100.f;

			void Heal(nk_float32 amount) {
				points = points + amount > maximum ? maximum : points + amount;
			}

			nk_float32 Missing() const {
				return maximum - points;
			}
	};

	bool Capturee() {
		const char *v = env::GetEnvVar("NKREFLECTION_METHODE_CAPTUREE");
		return v != nullptr && v[0] == '1';
	}

	NkMethod FaireSoigner(HealthBench *premier) {
		if (Capturee()) {
			return NkMethod::MakeFromMember(premier, &HealthBench::Heal, "Soigner", NkTypeOf<void>());
		}
		return NkMethod::MakeFromClassMember(&HealthBench::Heal, "Soigner", NkTypeOf<void>());
	}

	NkMethod FaireManque(HealthBench *premier) {
		if (Capturee()) {
			return NkMethod::MakeFromMember(premier, &HealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
		}
		return NkMethod::MakeFromClassMember(&HealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
	}

	bool SameStrings(const nk_char *x, const nk_char *y) {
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

// Invoke(void**) : la même NkMethod, deux objets ; seul l'objet passé change.
TEST_CASE(NKReflectionClassMethod, InvokeTargetsPassedObject) {
	HealthBench a;
	HealthBench b;
	NkMethod soigner = FaireSoigner(&a);
	ASSERT_TRUE(soigner.HasInvoke());

	nk_float32 quantite = 20.f;
	void *args[] = {&quantite};
	soigner.Invoke(&b, args);
	ASSERT_NEAR(50.f, a.points, 1e-6f); // a n'a pas bougé
	ASSERT_NEAR(70.f, b.points, 1e-6f);

	soigner.Invoke(&a, args);
	ASSERT_NEAR(70.f, a.points, 1e-6f);
	ASSERT_NEAR(70.f, b.points, 1e-6f); // b n'a pas bougé
}

// InvokeVariant (le chemin des scripts et du Blueprint) : l'instance n'est plus ignorée.
TEST_CASE(NKReflectionClassMethod, InvokeVariantTargetsPassedObject) {
	HealthBench a;
	HealthBench b;
	b.points = 90.f;
	NkMethod soigner = FaireSoigner(&a);

	NkReflectVariant arg[1] = {NkReflectVariant::From<nk_float32>(30.f)};
	NkReflectVariant r = soigner.InvokeVariant(&b, arg, 1);
	ASSERT_FALSE(r.IsValid()); // retour void
	ASSERT_NEAR(50.f, a.points, 1e-6f);
	ASSERT_NEAR(100.f, b.points, 1e-6f); // plafonné au maximum

	NkMethod manque = FaireManque(&a);
	ASSERT_TRUE(manque.IsConst());
	NkReflectVariant ma = manque.InvokeVariant(&a, nullptr, 0);
	ASSERT_TRUE(ma.IsValid());
	ASSERT_NEAR(50.f, static_cast<nk_float32>(ma.ToFloat64()), 1e-6f);
	NkReflectVariant mb = manque.InvokeVariant(&b, nullptr, 0);
	ASSERT_TRUE(mb.IsValid());
	ASSERT_NEAR(0.f, static_cast<nk_float32>(mb.ToFloat64()), 1e-6f);
}

// Une instance nulle ne fait rien et ne plante pas.
TEST_CASE(NKReflectionClassMethod, NullInstanceDoesNothing) {
	NkMethod heal = NkMethod::MakeFromClassMember(&HealthBench::Heal, "Soigner", NkTypeOf<void>());
	nk_float32 amount = 5.f;
	void *args[] = {&amount};
	ASSERT_TRUE(heal.Invoke(nullptr, args) == nullptr);

	NkMethod missing = NkMethod::MakeFromClassMember(&HealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
	ASSERT_FALSE(missing.InvokeVariant(nullptr, nullptr, 0).IsValid());
}

// Le drapeau NK_MethodFlags_Class_Bound et les noms des paramètres.
TEST_CASE(NKReflectionClassMethod, FlagAndParameterNames) {
	HealthBench a;
	NkMethod classBound = NkMethod::MakeFromClassMember(&HealthBench::Heal, "Soigner", NkTypeOf<void>());
	NkMethod captured = NkMethod::MakeFromMember(&a, &HealthBench::Heal, "Soigner", NkTypeOf<void>());
	ASSERT_TRUE(classBound.IsClassBound());
	ASSERT_FALSE(captured.IsClassBound());
	ASSERT_FALSE(classBound.IsConst());

	ASSERT_EQUAL(static_cast<nk_usize>(1), classBound.GetParameterCount());
	ASSERT_TRUE(&classBound.GetParameterType(0) == &NkTypeOf<nk_float32>());

	// Sans noms donnés : "" (jamais nullptr).
	ASSERT_NOT_NULL(classBound.GetParameterName(0));
	ASSERT_TRUE(classBound.GetParameterName(0)[0] == '\0');

	static const nk_char *const kNames[] = {"quantite"};
	classBound.SetParameterNames(kNames);
	ASSERT_TRUE(SameStrings("quantite", classBound.GetParameterName(0)));
	ASSERT_TRUE(classBound.GetParameterName(1)[0] == '\0'); // hors limites : ""

	// Une copie garde les noms (aucune copie écrite à la main ne les oublie).
	NkMethod copy = classBound;
	ASSERT_TRUE(SameStrings("quantite", copy.GetParameterName(0)));
	ASSERT_TRUE(copy.IsClassBound());
}
