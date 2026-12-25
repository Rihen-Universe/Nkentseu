// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Défauts du code de NKCore corrigés, chacun avec son essai (rouge avant la correction, vert après).
// NkDebugBreak.h est inclus EN PREMIER : c'est son ordre d'inclusion qui était fautif.
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkInvoke.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkVariant.h"
#include "NKCore/NkVersion.h"

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

using namespace nkentseu;

// NKENTSEU_DEPRECATED_MESSAGE était employée (NkVersion.h : NKENTSEU_API_EXPERIMENTAL, NkContainersApi.h...) mais définie
// nulle part : toute déclaration d'une API expérimentale ne compilait pas. Avant la correction ce fichier ne compilait pas.
NKENTSEU_API_EXPERIMENTAL inline int InterfaceExperimentaleEssai(int v) {
	return v;
}
NKENTSEU_DEPRECATED_MESSAGE("essai") inline int AncienneFonctionEssai() {
	return 1;
}

TEST_CASE(NKCoreDefauts, MacroDeprecatedMessageDefinie) {
	ASSERT_TRUE(true); // la preuve est la compilation de ce fichier
}

// NkDebugBreak.h testait NKENTSEU_DEBUG sans inclure NkConfig.h : NKENTSEU_DEBUGBREAK_IF était vide quand l'en-tête était
// inclus en premier. On compare le texte de l'expansion, sans jamais déclencher un point d'arrêt.
#define NK_ESSAI_TEXTE(x) #x
#define NK_ESSAI_EXPANSION(x) NK_ESSAI_TEXTE(x)
TEST_CASE(NKCoreDefauts, DebugBreakIfActifEnDebogage) {
#if defined(NKENTSEU_DEBUG)
	const char *expansion = NK_ESSAI_EXPANSION(NKENTSEU_DEBUGBREAK_IF(c));
	ASSERT_TRUE(expansion[0] == 'd' && expansion[1] == 'o'); // « do { ... } while (0) », et non « ((void)0) »
#else
	ASSERT_TRUE(true);
#endif
}

// NkVariant::GetChecked<T>() appelait NK_ASSERT, macro qui n'existe pas (c'est NKENTSEU_ASSERT) : toute instanciation
// échouait à la compilation. Avant la correction ce fichier ne compilait pas.
TEST_CASE(NKCoreDefauts, VariantGetCheckedCompile) {
	NkVariant<nk_int32, bool> v(static_cast<nk_int32>(42));
	ASSERT_EQUAL(42, v.GetChecked<nk_int32>());
}

// NkIsMoveConstructible était un alias de NkIsCopyConstructible : faux pour un type qui ne se déplace que (NkUniquePtr).
TEST_CASE(NKCoreDefauts, TraitDeplacementDistinctDeLaCopie) {
	struct SeulementDeplacable {
		SeulementDeplacable() = default;
		SeulementDeplacable(SeulementDeplacable &&) = default;
		SeulementDeplacable(const SeulementDeplacable &) = delete;
	};
	ASSERT_TRUE(traits::NkIsMoveConstructible_v<SeulementDeplacable>);
	ASSERT_FALSE(traits::NkIsCopyConstructible_v<SeulementDeplacable>);
}

// NkIsTriviallyCopyable ne reconnaissait que les arithmétiques et les pointeurs : une structure simple n'était ni
// triviale ni POD (std::is_trivial la dit triviale).
struct StructureSimpleEssai {
	int x;
	float y;
};
struct StructureNonTrivialeEssai {
	StructureNonTrivialeEssai() {}
	StructureNonTrivialeEssai(const StructureNonTrivialeEssai &) {}
	int x;
};
TEST_CASE(NKCoreDefauts, TraitsTrivialiteDesStructures) {
	ASSERT_TRUE(traits::NkIsTriviallyCopyable_v<StructureSimpleEssai>);
	ASSERT_TRUE(traits::NkIsTrivial_v<StructureSimpleEssai>);
	ASSERT_TRUE(traits::NkIsPOD_v<StructureSimpleEssai>);
	ASSERT_FALSE(traits::NkIsTriviallyCopyable_v<StructureNonTrivialeEssai>);
}

// NkIsInvocable_v était une erreur de compilation (et non « faux ») quand l'appel est impossible : NkInvoke avait un type
// de retour déduit (decltype(auto)), dont l'échec est dans le corps, et le trait ne dépendait d'aucun paramètre de sa
// fonction d'essai.
TEST_CASE(NKCoreDefauts, InvocableFauxSansErreurDeCompilation) {
	auto lambda = [](int x) { return x + 1; };
	ASSERT_FALSE((NkIsInvocable_v<decltype(lambda)>));
	ASSERT_TRUE((NkIsInvocable_v<decltype(lambda), int>));
}

// NkInvoke.h employait std::is_member_function_pointer_v et std::is_member_object_pointer_v (bibliothèque standard) :
// des traits maison les remplacent. L'essai couvre les deux formes de pointeur de membre, et NkInvoke avec chacune.
struct SujetMembreEssai {
	int donnee = 3;
	int Ajouter(int v) { return donnee + v; }
	int Lire() const { return donnee; }
};
TEST_CASE(NKCoreDefauts, TraitsPointeursDeMembre) {
	ASSERT_TRUE(traits::NkIsMemberFunctionPointer_v<int (SujetMembreEssai::*)(int)>);
	ASSERT_TRUE(traits::NkIsMemberFunctionPointer_v<int (SujetMembreEssai::*)() const>);
	ASSERT_FALSE(traits::NkIsMemberFunctionPointer_v<int SujetMembreEssai::*>);
	ASSERT_TRUE(traits::NkIsMemberObjectPointer_v<int SujetMembreEssai::*>);
	ASSERT_FALSE(traits::NkIsMemberObjectPointer_v<int (SujetMembreEssai::*)(int)>);
	ASSERT_FALSE(traits::NkIsMemberObjectPointer_v<int *>);
	SujetMembreEssai sujet;
	ASSERT_EQUAL(12, NkInvoke(&SujetMembreEssai::Ajouter, sujet, 9));
	ASSERT_EQUAL(3, NkInvoke(&SujetMembreEssai::Lire, sujet));
	NkInvoke(&SujetMembreEssai::donnee, sujet) = 7;
	ASSERT_EQUAL(7, sujet.donnee);
}
