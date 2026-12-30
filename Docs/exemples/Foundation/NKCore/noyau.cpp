/**
 * @file noyau.cpp
 * @brief Exemple de la documentation (NKCore) : l'en-tête d'ensemble NKCore.h, d'après les fragments de NKCore.md rendus
 *        compilables : une seule inclusion, types portables, bits, variant, configuration.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à noyau.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NKCore.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:inclusion]
// Exemple 1 : une seule inclusion suffit pour les types, les traits, les bits, le variant et les assertions.
// NkIsPowerOfTwo n'existe pas : c'est NkBits::IsPowerOfTwo. NkVector et nk_string viennent de NKContainers, pas de NKCore.
void InclusionMinimale() {
	nk_int32 compte = 64;
	nk_float64 ratio = 3.14159;
	NkPrintln("compte = {}, ratio = {}", compte, ratio);
	NkPrintln("64 est une puissance de deux : {}", NkBits::IsPowerOfTwo(compte) ? "oui" : "non");
	NkPrintln("100 est une puissance de deux : {}", NkBits::IsPowerOfTwo(static_cast<nk_int32>(100)) ? "oui" : "non");

	NkVariant<nk_int32, nk_float64> valeur;
	valeur = static_cast<nk_int32>(42);
	if (valeur.HoldsAlternative<nk_int32>()) {
		NkPrintln("le variant contient l'entier {}", valeur.Get<nk_int32>());
	}
}
// [/extrait]

// [extrait:bits]
// Exemple 4 : comptage, rotation, extraction de champ, inversion d'octets.
void ExempleBits() {
	const nk_uint32 drapeaux = 0b10110100;
	NkPrintln("bits actifs : {}", NkBits::CountBits(drapeaux));

	const nk_uint32 valeur = 0x12345678;
	NkPrintln("rotation de 8 : 0x{:x}", NkBits::RotateLeft(valeur, 8));

	const nk_uint32 paquet = 0xABCD1234;
	NkPrintln("en-tête (bits 28 à 31) : 0x{:x}", NkBits::ExtractBits(paquet, 28, 4));

	NkPrintln("ordre réseau : 0x{:x}", NkBits::ByteSwap32(valeur));
}
// [/extrait]

// [extrait:configuration]
// Exemple 5 : la configuration. NKENTSEU_IS_DEBUG et NKENTSEU_DEBUG_ONLY dépendent du mode de construction (non affichés,
// pour que la sortie reste stable). La précision des constantes se lit en définitions.
void ExempleConfiguration() {
#if defined(NKENTSEU_MATH_PRECISION_DOUBLE)
	NkPrintln("précision mathématique : double");
#else
	NkPrintln("précision mathématique : simple");
#endif
	const nk_float64 pi = NKENTSEU_PI_DOUBLE;
	NkPrintln("pi = {}", pi > 3.14159 && pi < 3.1416 ? "3.14159..." : "inattendu");
}
// [/extrait]

// [extrait:assertion]
// Exemple 2 : une assertion qui échoue est capturée par un gestionnaire (celui par défaut arrêterait le programme).
// NKENTSEU_ASSERT_MSG existe ; NKENTSEU_CHECK_RETURN et MAX_BUFFER_SIZE n'existent pas dans NKCore.
static nk_int32 gEchecs = 0;
static NkAssertAction Capturer(const NkAssertionInfo &) {
	++gEchecs;
	return NkAssertAction::NK_AssertAction_Continue;
}

bool TraiterDonnees(const void *tampon, nk_size taille) {
	NKENTSEU_ASSERT_MSG(tampon != nullptr, "le tampon ne peut pas être nul");
	NKENTSEU_ASSERT_MSG(taille > 0, "la taille doit être positive");
	return tampon != nullptr && taille > 0;
}
// [/extrait]

int main() {
	InclusionMinimale();
	ExempleBits();
	ExempleConfiguration();

	// [extrait:assertion_usage]
	NkAssertHandler::SetCallback(Capturer);
	const nk_int32 x = 1;
	NkPrintln("traitement valide : {}", TraiterDonnees(&x, sizeof(x)) ? "oui" : "non");
	TraiterDonnees(nullptr, 0);
	NkAssertHandler::SetCallback(nullptr);
	// [/extrait]
	NkPrintln("assertions capturées pour un appel invalide : {}", gEchecs > 0 ? "oui" : "non");
	return 0;
}
