// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Banc E1a (agent scripts, 25/11/2026) : une NkMethod liée à sa CLASSE
// (NkMethod::MakeFromClassMember) agit sur l'objet qu'on passe à Invoke et à
// InvokeVariant ; une seule NkMethod sert tous les objets de la classe. C'est ce
// qu'exigent les langages de script et le Blueprint (CONCEPTION_SCRIPTS.md, M5, M6).
//
// Contre-épreuve DANS LE MÊME BINAIRE : NKREFLECTION_METHODE_CAPTUREE=1 construit
// les méthodes avec l'ANCIEN MakeFromMember (instance capturée sur le premier
// objet). Les cas InvokeViseLObjetPasse et InvokeVariantViseLObjetPasse doivent
// alors ROUGIR : l'objet modifié n'est pas celui qu'on a passé.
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

	struct VieBanc {
			nk_float32 points = 50.f;
			nk_float32 maximum = 100.f;

			void Soigner(nk_float32 quantite) {
				points = points + quantite > maximum ? maximum : points + quantite;
			}

			nk_float32 Manque() const {
				return maximum - points;
			}
	};

	bool Capturee() {
		const char *v = env::GetEnvVar("NKREFLECTION_METHODE_CAPTUREE");
		return v != nullptr && v[0] == '1';
	}

	NkMethod FaireSoigner(VieBanc *premier) {
		if (Capturee()) {
			return NkMethod::MakeFromMember(premier, &VieBanc::Soigner, "Soigner", NkTypeOf<void>());
		}
		return NkMethod::MakeFromClassMember(&VieBanc::Soigner, "Soigner", NkTypeOf<void>());
	}

	NkMethod FaireManque(VieBanc *premier) {
		if (Capturee()) {
			return NkMethod::MakeFromMember(premier, &VieBanc::Manque, "Manque", NkTypeOf<nk_float32>());
		}
		return NkMethod::MakeFromClassMember(&VieBanc::Manque, "Manque", NkTypeOf<nk_float32>());
	}

	bool MemesChaines(const nk_char *x, const nk_char *y) {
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
TEST_CASE(NKReflectionMethodeDeClasse, InvokeViseLObjetPasse) {
	VieBanc a;
	VieBanc b;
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
TEST_CASE(NKReflectionMethodeDeClasse, InvokeVariantViseLObjetPasse) {
	VieBanc a;
	VieBanc b;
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
TEST_CASE(NKReflectionMethodeDeClasse, InstanceNulleNeFaitRien) {
	NkMethod soigner = NkMethod::MakeFromClassMember(&VieBanc::Soigner, "Soigner", NkTypeOf<void>());
	nk_float32 quantite = 5.f;
	void *args[] = {&quantite};
	ASSERT_TRUE(soigner.Invoke(nullptr, args) == nullptr);

	NkMethod manque = NkMethod::MakeFromClassMember(&VieBanc::Manque, "Manque", NkTypeOf<nk_float32>());
	ASSERT_FALSE(manque.InvokeVariant(nullptr, nullptr, 0).IsValid());
}

// Le drapeau NK_MCLASSBOUND et les noms des paramètres.
TEST_CASE(NKReflectionMethodeDeClasse, DrapeauEtNomsDesParametres) {
	VieBanc a;
	NkMethod deClasse = NkMethod::MakeFromClassMember(&VieBanc::Soigner, "Soigner", NkTypeOf<void>());
	NkMethod capturee = NkMethod::MakeFromMember(&a, &VieBanc::Soigner, "Soigner", NkTypeOf<void>());
	ASSERT_TRUE(deClasse.IsClassBound());
	ASSERT_FALSE(capturee.IsClassBound());
	ASSERT_FALSE(deClasse.IsConst());

	ASSERT_EQUAL(static_cast<nk_usize>(1), deClasse.GetParameterCount());
	ASSERT_TRUE(&deClasse.GetParameterType(0) == &NkTypeOf<nk_float32>());

	// Sans noms donnés : "" (jamais nullptr).
	ASSERT_NOT_NULL(deClasse.GetParameterName(0));
	ASSERT_TRUE(deClasse.GetParameterName(0)[0] == '\0');

	static const nk_char *const kNoms[] = {"quantite"};
	deClasse.SetParameterNames(kNoms);
	ASSERT_TRUE(MemesChaines("quantite", deClasse.GetParameterName(0)));
	ASSERT_TRUE(deClasse.GetParameterName(1)[0] == '\0'); // hors limites : ""

	// Une copie garde les noms (aucune copie écrite à la main ne les oublie).
	NkMethod copie = deClasse;
	ASSERT_TRUE(MemesChaines("quantite", copie.GetParameterName(0)));
	ASSERT_TRUE(copie.IsClassBound());
}
