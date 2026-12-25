// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Défauts du code de NKCore corrigés, chacun avec son essai (rouge avant la correction, vert après).
// NkDebugBreak.h est inclus EN PREMIER : c'est son ordre d'inclusion qui était fautif.
#include "NKCore/Assert/NkDebugBreak.h"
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
