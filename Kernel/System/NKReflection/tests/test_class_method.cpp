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

	struct NkHealthBench {
			nk_float32 points = 50.f;
			nk_float32 maximum = 100.f;

			void Heal(nk_float32 amount) {
				points = points + amount > maximum ? maximum : points + amount;
			}

			nk_float32 Missing() const {
				return maximum - points;
			}
	};

	bool CaptureMutationOn() {
		const char *v = env::GetEnvVar("NKREFLECTION_METHODE_CAPTUREE");
		return v != nullptr && v[0] == '1';
	}

	NkMethod MakeHealMethod(NkHealthBench *first) {
		if (CaptureMutationOn()) {
			return NkMethod::MakeFromMember(first, &NkHealthBench::Heal, "Soigner", NkTypeOf<void>());
		}
		return NkMethod::MakeFromClassMember(&NkHealthBench::Heal, "Soigner", NkTypeOf<void>());
	}

	NkMethod MakeMissingMethod(NkHealthBench *first) {
		if (CaptureMutationOn()) {
			return NkMethod::MakeFromMember(first, &NkHealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
		}
		return NkMethod::MakeFromClassMember(&NkHealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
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
	NkHealthBench a;
	NkHealthBench b;
	NkMethod heal = MakeHealMethod(&a);
	ASSERT_TRUE(heal.HasInvoke());

	nk_float32 amount = 20.f;
	void *args[] = {&amount};
	heal.Invoke(&b, args);
	ASSERT_NEAR(50.f, a.points, 1e-6f); // a n'a pas bougé
	ASSERT_NEAR(70.f, b.points, 1e-6f);

	heal.Invoke(&a, args);
	ASSERT_NEAR(70.f, a.points, 1e-6f);
	ASSERT_NEAR(70.f, b.points, 1e-6f); // b n'a pas bougé
}

// InvokeVariant (le chemin des scripts et du Blueprint) : l'instance n'est plus ignorée.
TEST_CASE(NKReflectionClassMethod, InvokeVariantTargetsPassedObject) {
	NkHealthBench a;
	NkHealthBench b;
	b.points = 90.f;
	NkMethod heal = MakeHealMethod(&a);

	NkReflectVariant arg[1] = {NkReflectVariant::From<nk_float32>(30.f)};
	NkReflectVariant r = heal.InvokeVariant(&b, arg, 1);
	ASSERT_FALSE(r.IsValid()); // retour void
	ASSERT_NEAR(50.f, a.points, 1e-6f);
	ASSERT_NEAR(100.f, b.points, 1e-6f); // plafonné au maximum

	NkMethod missing = MakeMissingMethod(&a);
	ASSERT_TRUE(missing.IsConst());
	NkReflectVariant ma = missing.InvokeVariant(&a, nullptr, 0);
	ASSERT_TRUE(ma.IsValid());
	ASSERT_NEAR(50.f, static_cast<nk_float32>(ma.ToFloat64()), 1e-6f);
	NkReflectVariant mb = missing.InvokeVariant(&b, nullptr, 0);
	ASSERT_TRUE(mb.IsValid());
	ASSERT_NEAR(0.f, static_cast<nk_float32>(mb.ToFloat64()), 1e-6f);
}

// Une instance nulle ne fait rien et ne plante pas.
TEST_CASE(NKReflectionClassMethod, NullInstanceDoesNothing) {
	NkMethod heal = NkMethod::MakeFromClassMember(&NkHealthBench::Heal, "Soigner", NkTypeOf<void>());
	nk_float32 amount = 5.f;
	void *args[] = {&amount};
	ASSERT_TRUE(heal.Invoke(nullptr, args) == nullptr);

	NkMethod missing = NkMethod::MakeFromClassMember(&NkHealthBench::Missing, "Manque", NkTypeOf<nk_float32>());
	ASSERT_FALSE(missing.InvokeVariant(nullptr, nullptr, 0).IsValid());
}

// Le drapeau NK_MethodFlags_Class_Bound et les noms des paramètres.
TEST_CASE(NKReflectionClassMethod, FlagAndParameterNames) {
	NkHealthBench a;
	NkMethod classBound = NkMethod::MakeFromClassMember(&NkHealthBench::Heal, "Soigner", NkTypeOf<void>());
	NkMethod captured = NkMethod::MakeFromMember(&a, &NkHealthBench::Heal, "Soigner", NkTypeOf<void>());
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
