/**
 * @file outils_noyau.cpp
 * @brief Exemple de la documentation (NKCore) : NkBuiltin, d'après les fragments de NkBuiltin.h (a_compiler/NkBuiltin.md)
 *        rendus compilables : contexte de compilation, assertions, profilage, journal avec contexte, contrôle de flux,
 *        macros de test.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à outils_noyau.attendu.
 *          Les macros NKENTSEU_LOG_* sont des SQUELETTES qu'il faut brancher à un journal : on définit les trois fonctions
 *          *_CONTEXT_IMPL AVANT l'inclusion pour qu'elles rangent le message dans une liste (on évite ainsi le chemin du fichier
 *          source et le numéro de ligne, instables, dans la sortie). NKENTSEU_TODO/FIXME/NOTE produisent un message de
 *          compilation qui est un avertissement avec ce compilateur : l'exemple ne les appelle pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

// [extrait:journal]
// Exemple 8 : brancher les macros de journal sur « notre » journal. La page branchait NK_FOUNDATION_LOG_*, qui écrit
// sur la sortie d'erreur avec le chemin du source : ici, une liste de messages que l'on peut relire.
static nkentseu::NkVector<nkentseu::NkString> gJournal;
static void AjouterAuJournal(const char *niveau, const char *msg, const char *fonction) {
	nkentseu::NkString ligne = niveau;
	ligne += " dans ";
	ligne += fonction;
	ligne += " : ";
	ligne += msg;
	gJournal.PushBack(ligne);
}
#define NKENTSEU_LOG_ERROR_CONTEXT_IMPL(msg, file, line, func) AjouterAuJournal("ERREUR", msg, func)
#define NKENTSEU_LOG_WARNING_CONTEXT_IMPL(msg, file, line, func) AjouterAuJournal("AVERTISSEMENT", msg, func)
#define NKENTSEU_LOG_INFO_CONTEXT_IMPL(msg, file, line, func) AjouterAuJournal("INFO", msg, func)
// [/extrait]

#include "NKCore/NkBuiltin.h"

using namespace nkentseu;

// [extrait:contexte]
// Exemple 1 : le contexte de compilation. Les chemins et les dates changent d'une machine à l'autre : on n'affiche que
// la forme (non vide, numéro de ligne positif).
void AfficherContexte() {
	const char *fichier = NKENTSEU_BUILTIN_FILE;
	const nk_int32 ligne = NKENTSEU_BUILTIN_LINE;
	const char *fonction = NKENTSEU_BUILTIN_FUNCTION;
	NkPrintln("fichier non vide : {}, ligne positive : {}, fonction : {}", fichier[0] != 0 ? "oui" : "non", ligne > 0 ? "oui" : "non", fonction);
	NkPrintln("date de construction non vide : {}", NKENTSEU_BUILTIN_TIMESTAMP[0] != 0 ? "oui" : "non");
}
// [/extrait]

// [extrait:assertions]
// Exemple 3 : assertions de précondition. Elles sont des squelettes : NKENTSEU_SIMPLE_ASSERT ne fait rien d'autre que
// tester ; NKENTSEU_ASSERT_MSG vient de Assert/NkAssert.h (voir la page NkAssert). Ici on garde un résultat explicite.
enum class Resultat { Succes, ErreurPointeurNul, ErreurInvalide, AvertissementRien };
struct Config {
	nk_int32 version = 3;
	bool EstValide() const { return version > 0; }
};
Resultat InitialiserSousSysteme(const Config *config) {
	NKENTSEU_CHECK_RETURN(config != nullptr, Resultat::ErreurPointeurNul);
	NKENTSEU_CHECK_RETURN(config->EstValide(), Resultat::ErreurInvalide);
	NKENTSEU_SIMPLE_ASSERT(config->version >= 1);
	return Resultat::Succes;
}
// [/extrait]

// [extrait:profilage]
// Exemple 4 : le profilage par portée. Sans NKENTSEU_ENABLE_PROFILING, NKENTSEU_PROFILE_SCOPE est vide : aucun coût.
nk_int32 TraiterImage(nk_int32 largeur) {
	NKENTSEU_PROFILE_SCOPE("TraiterImage");
	nk_int32 somme = 0;
	{
		NKENTSEU_PROFILE_SCOPE("Validation");
		if (largeur <= 0) {
			return -1;
		}
	}
	{
		NKENTSEU_PROFILE_SCOPE("Calcul");
		for (nk_int32 i = 0; i < largeur; ++i) {
			somme += i;
		}
	}
	return somme;
}
// [/extrait]

// [extrait:chargement]
// Exemple 5 : un journal hiérarchisé avec contexte automatique. NKENTSEU_LOG_* prend UN SEUL argument (le message), pas
// un format printf avec des arguments : le texte est donc composé avant l'appel.
bool ChargerRessource(const char *chemin) {
	NkString message = "Chargement de : ";
	message += chemin != nullptr ? chemin : "(nul)";
	NKENTSEU_LOG_INFO(message.CStr());
	if (chemin == nullptr || *chemin == 0) {
		NKENTSEU_LOG_ERROR("Le chemin est nul ou vide");
		return false;
	}
	if (chemin[0] == 'x') {
		NKENTSEU_LOG_WARNING("Fichier introuvable");
		return false;
	}
	NKENTSEU_LOG_INFO("Chargé avec succès");
	return true;
}
// [/extrait]

// [extrait:flux]
// Exemple 6 : contrôle de flux. NKENTSEU_CHECK_CONTINUE ne s'écrit que dans une boucle, et enregistre un avertissement.
struct Element {
	nk_int32 valeur;
	bool EstValide() const { return valeur >= 0; }
};
nk_int32 TraiterLot(const Element *elements, nk_size nombre) {
	nk_int32 total = 0;
	for (nk_size i = 0; i < nombre; ++i) {
		NKENTSEU_CHECK_CONTINUE(elements[i].EstValide());
		NKENTSEU_DECLARE_WITH_CONTEXT(nk_int32, indexDeDebogage, static_cast<nk_int32>(i)); // variable de débogage, sans avertissement « inutilisée »
		total += elements[i].valeur;
	}
	return total;
}
// [/extrait]

// [extrait:tests]
// Exemple 7 : de petits tests. Les macros retournent false au premier échec (fonction bool). EstPuissanceDeDeux et Borner
// sont écrites ici.
static nk_int32 Borner(nk_int32 v, nk_int32 bas, nk_int32 haut) {
	return v < bas ? bas : (v > haut ? haut : v);
}
static bool EstPuissanceDeDeux(nk_uint32 v) {
	return v != 0 && (v & (v - 1)) == 0;
}
bool TestUtilitairesMath() {
	NKENTSEU_TEST_EQUAL(Borner(5, 0, 10), 5, "Borner doit garder la valeur dans l'intervalle");
	NKENTSEU_TEST_EQUAL(Borner(-1, 0, 10), 0, "Borner doit rendre le minimum");
	NKENTSEU_TEST_EQUAL(Borner(15, 0, 10), 10, "Borner doit rendre le maximum");
	NKENTSEU_TEST_ASSERT(EstPuissanceDeDeux(256), "256 est une puissance de deux");
	NKENTSEU_TEST_ASSERT(!EstPuissanceDeDeux(255), "255 n'est pas une puissance de deux");
	return true;
}
bool TestQuiEchoue() {
	NKENTSEU_TEST_EQUAL(Borner(15, 0, 10), 99, "Cet attendu est faux exprès");
	return true; // jamais atteint
}
// [/extrait]

static void AfficherEtViderJournal() {
	for (usize i = 0; i < gJournal.Size(); ++i) {
		NkPrintln("  journal : {}", gJournal[i].CStr());
	}
	gJournal.Clear();
}

int main() {
	// [extrait:contexte_usage]
	AfficherContexte();
	// [/extrait]

	// [extrait:assertions_usage]
	{
		Config bonne;
		Config mauvaise;
		mauvaise.version = 0;
		NkPrintln("config valide : {}", InitialiserSousSysteme(&bonne) == Resultat::Succes ? "succès" : "échec");
		NkPrintln("config nulle : {}", InitialiserSousSysteme(nullptr) == Resultat::ErreurPointeurNul ? "pointeur nul signalé" : "autre");
		NkPrintln("config invalide : {}", InitialiserSousSysteme(&mauvaise) == Resultat::ErreurInvalide ? "refusée" : "autre");
		AfficherEtViderJournal();
	}
	// [/extrait]

	// [extrait:profilage_usage]
	NkPrintln("TraiterImage(5) = {}, TraiterImage(0) = {}", TraiterImage(5), TraiterImage(0));
	// [/extrait]

	// [extrait:chargement_usage]
	NkPrintln("ChargerRessource(\"brique.png\") : {}", ChargerRessource("brique.png") ? "réussi" : "échoué");
	NkPrintln("ChargerRessource(\"xabsent.png\") : {}", ChargerRessource("xabsent.png") ? "réussi" : "échoué");
	NkPrintln("ChargerRessource(\"\") : {}", ChargerRessource("") ? "réussi" : "échoué");
	AfficherEtViderJournal();
	// [/extrait]

	// [extrait:flux_usage]
	{
		const Element lot[] = {{4}, {-1}, {6}, {-9}, {10}};
		NkPrintln("total du lot (les éléments invalides sont sautés) : {}", TraiterLot(lot, 5));
		NkPrintln("avertissements enregistrés : {}", static_cast<nk_uint64>(gJournal.Size()));
		gJournal.Clear();
	}
	// [/extrait]

	// [extrait:tests_usage]
	NkPrintln("TestUtilitairesMath : {}", TestUtilitairesMath() ? "réussi" : "échoué");
	NkPrintln("TestQuiEchoue : {}", TestQuiEchoue() ? "réussi" : "échoué (comme prévu)");
	AfficherEtViderJournal();
	// [/extrait]
	return 0;
}
