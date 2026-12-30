/**
 * @file configuration.cpp
 * @brief Exemple de la documentation (NKCore) : NkConfig, d'après les fragments C++ de NkConfig.h (a_compiler/NkConfig.md)
 *        rendus compilables : code conditionnel selon la configuration, et configuration résumée à l'exécution.
 * @details Les fragments 1 (CMake), 4 (script Python) et 5 (générateur avec <fstream> et <regex>) ne sont pas du C++ Nkentseu
 *          utilisable : ils restent dans la page, expliqués.
 *          Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à configuration.attendu.
 *          Les valeurs de la configuration changent avec le mode de construction (debug ou release) : l'exemple n'affiche donc
 *          que ce qui est vrai dans TOUS les modes (invariants, constantes), pas le mode lui-même.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkConfig.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:conditionnel]
// Exemple 2 : du code conditionnel selon la configuration. NkFoundationLog.h et NKENTSEU_ENABLE_PROFILING_ONLY
// n'existent pas sous ces formes ; on fait le choix à la compilation et on rend un texte.
const char *NiveauDeJournal() {
#if NKENTSEU_LOG_LEVEL >= 4
	return "bavard (debug)";
#elif NKENTSEU_LOG_LEVEL >= 3
	return "informatif";
#else
	return "silencieux (avertissements et erreurs)";
#endif
}
const char *ModeFils() {
#if defined(NKENTSEU_ENABLE_THREADING)
	return "plusieurs fils permis";
#else
	return "un seul fil";
#endif
}
// [/extrait]

// [extrait:resume]
// Exemple 3 : un résumé de la configuration compile-time, lisible à l'exécution. Le fragment écrivait
// « bool hasSIMD = defined(NKENTSEU_ENABLE_SIMD); », ce qui ne compile pas : defined() ne vit que dans #if.
struct DrapeauxDeConstruction {
#if defined(NKENTSEU_DEBUG)
	bool debogage = true;
#else
	bool debogage = false;
#endif
#if defined(NKENTSEU_ENABLE_ASSERTS)
	bool assertions = true;
#else
	bool assertions = false;
#endif
#if defined(NKENTSEU_ENABLE_SIMD)
	bool simd = true;
#else
	bool simd = false;
#endif
	nk_int32 niveauJournal = NKENTSEU_LOG_LEVEL;
	nk_int32 alignement = NKENTSEU_DEFAULT_ALIGNMENT;
};
// [/extrait]

int main() {
	// [extrait:conditionnel_usage]
	NkPrintln("niveau de journal décrit : {}", NiveauDeJournal()[0] != 0 ? "oui" : "non"); // le texte change avec le mode
	NkPrintln("fils décrits : {}", ModeFils()[0] != 0 ? "oui" : "non");
	// Le mode est exclusif : DEBUG et RELEASE ne sont jamais définis ensemble.
#if defined(NKENTSEU_DEBUG) && defined(NKENTSEU_RELEASE)
	NkPrintln("ERREUR : DEBUG et RELEASE sont définis ensemble");
#else
	NkPrintln("DEBUG et RELEASE ne sont pas définis ensemble : oui");
#endif
#if defined(NKENTSEU_DEBUG) || defined(NKENTSEU_RELEASE)
	NkPrintln("au moins un des deux modes est défini : oui");
#endif
	// [/extrait]

	// [extrait:resume_usage]
	const DrapeauxDeConstruction drapeaux;
	NkPrintln("niveau de journal entre 0 et 5 : {}", (drapeaux.niveauJournal >= 0 && drapeaux.niveauJournal <= 5) ? "oui" : "non");
	NkPrintln("alignement par défaut : {}", drapeaux.simd ? "16 (SIMD actif)" : "8 (SIMD coupé)");
	NkPrintln("alignement mesuré cohérent : {}", drapeaux.alignement == (drapeaux.simd ? 16 : 8) ? "oui" : "non");
	NkPrintln("assertions actives seulement en débogage : {}", (drapeaux.assertions == drapeaux.debogage) ? "oui" : "non");
	// [/extrait]

	// [extrait:constantes_usage]
	NkPrintln("taille de page par défaut : {} octets", NKENTSEU_DEFAULT_PAGE_SIZE);
	NkPrintln("capacité initiale d'un NkVector : {}, facteur de croissance : {}", NKENTSEU_VECTOR_DEFAULT_CAPACITY, NKENTSEU_VECTOR_GROWTH_FACTOR);
	NkPrintln("capacité initiale d'une table : {}, charge maximale : {}", NKENTSEU_HASHMAP_DEFAULT_CAPACITY, NKENTSEU_HASHMAP_MAX_LOAD_FACTOR);
	NkPrintln("capacité par défaut d'un texte : {}, taille du stockage en place : {}", NKENTSEU_STRING_DEFAULT_CAPACITY, NKENTSEU_STRING_SSO_SIZE);
	NkPrintln("PI = {}", NKENTSEU_PI);
	// [/extrait]
	return 0;
}
