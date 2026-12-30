/**
 * @file version.cpp
 * @brief Exemple de la documentation (NKCore) : NkVersion, d'après les fragments de NkVersion.h (a_compiler/NkVersion.md)
 *        rendus compilables : afficher la version, choisir du code selon la version, marqueurs de stabilité, rapport de
 *        compatibilité.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à version.attendu.
 *          La date et l'heure de construction (NKENTSEU_BUILD_TIMESTAMP) changent à chaque compilation : elles ne sont donc
 *          pas affichées ici, pour que la sortie reste stable.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkVersion.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:version]
// Exemple 1 : les informations de version. NK_FOUNDATION_LOG_INFO existe mais écrit sur la sortie d'erreur avec le chemin du source (instable) ; on
// affiche avec NkPrintln. L'API est codée dans un entier : major sur 8 bits, minor sur 8 bits, patch sur 16 bits.
void AfficherVersion() {
	NkPrintln("=== Version de NKCore ===");
	NkPrintln("Cadre     : {}", NKENTSEU_FRAMEWORK_CORE_FULL_NAME);
	NkPrintln("API       : {}.{}.{} (codée : {})", NKENTSEU_API_VERSION_MAJOR, NKENTSEU_API_VERSION_MINOR, NKENTSEU_API_VERSION_PATCH,
		static_cast<nk_uint32>(NKENTSEU_API_VERSION));
	NkPrintln("Numéro    : {}", NKENTSEU_BUILD_NUMBER);
}
// [/extrait]

// [extrait:choix]
// Exemple 2 : choisir du code selon la version du cadre, au moment de la compilation. Les fonctions du fragment
// (CoreInitializeWithConfig, ...) n'existent pas : on renvoie un texte qui dit quelle branche a été retenue.
const char *InitialiserCoeur() {
#if NKENTSEU_VERSION_AT_LEAST(1, 2, 0)
	return "chemin récent (1.2.0 ou plus)";
#else
	return "chemin de repli (avant 1.2.0)";
#endif
}
const char *ContournementVersion() {
#if NKENTSEU_VERSION_EQUALS(1, 0, 3)
	return "contournement du bug de la 1.0.3 appliqué";
#else
	return "aucun contournement";
#endif
}
// [/extrait]

// [extrait:stabilite]
// Exemple 4 : marqueurs de stabilité. NKENTSEU_API_STABLE ne produit rien ; NKENTSEU_API_INTERNAL réduit la visibilité.
// NKENTSEU_API_EXPERIMENTAL ne compile pas (NKENTSEU_DEPRECATED_MESSAGE n'est définie nulle part), on ne fait que le décrire.
NKENTSEU_API_STABLE int ApiStable(int valeur) {
	return valeur * 2;
}
NKENTSEU_API_INTERNAL int AideInterne(int valeur) {
	return valeur + 1;
}
// [/extrait]

// [extrait:rapport]
// Exemple 6 : un rapport de compatibilité pour le support. printf est remplacé par NkPrintln (pas de bibliothèque standard).
void RapportCompatibilite() {
	NkPrintln("=== Rapport de compatibilité NKCore ===");
	NkPrintln("Version du cadre : {}", NKENTSEU_VERSION_CORE_STRING);
	NkPrintln("Version de l'API : {}.{}.{}", NKENTSEU_API_VERSION_MAJOR, NKENTSEU_API_VERSION_MINOR, NKENTSEU_API_VERSION_PATCH);
	NkPrintln("Fonction X (1.2.0 ou plus) : {}", NKENTSEU_VERSION_AT_LEAST(1, 2, 0) ? "oui" : "non");
	NkPrintln("Fonction Y (1.0.0 ou plus) : {}", NKENTSEU_VERSION_AT_LEAST(1, 0, 0) ? "oui" : "non");
}
// [/extrait]

int main() {
	// [extrait:version_usage]
	AfficherVersion();
	// [/extrait]

	// [extrait:choix_usage]
	NkPrintln("{}", InitialiserCoeur());
	NkPrintln("{}", ContournementVersion());
	// Les trois niveaux de comparaison : égal, au moins, au plus.
	NkPrintln("encodage : 1.2.3 -> {}, 1.0.0 < 1.2.3 : {}", static_cast<nk_uint32>(NKENTSEU_VERSION_ENCODE(1, 2, 3)),
		NKENTSEU_VERSION_ENCODE(1, 0, 0) < NKENTSEU_VERSION_ENCODE(1, 2, 3) ? "oui" : "non");
	// [/extrait]

	// [extrait:stabilite_usage]
	NkPrintln("stable : {}, interne : {}", ApiStable(21), AideInterne(41));
	// [/extrait]

	// [extrait:rapport_usage]
	RapportCompatibilite();
	// [/extrait]
	return 0;
}
