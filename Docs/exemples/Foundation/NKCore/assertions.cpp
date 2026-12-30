/**
 * @file assertions.cpp
 * @brief Exemple de la documentation (NKCore) : le système d'assertions, d'après les fragments de Assert/NkAssert.h,
 *        Assert/NkAssertHandler.h et Assert/NkAssertion.h (a_compiler/NkAssert.md, NkAssertHandler.md, NkAssertion.md) rendus
 *        compilables : assertions et vérifications, assertions statiques, gestionnaire global, politique par module, chaînage,
 *        macro personnalisée, filtrage, contexte métier, capture pour les tests.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à assertions.attendu.
 *          IMPORTANT : une assertion qui échoue avec le gestionnaire PAR DÉFAUT arrête le programme. Tous les gestionnaires de
 *          cet exemple rendent donc « continuer » (ou « ignorer ») : ils CAPTURENT l'échec sans jamais casser ni abandonner. Aucun
 *          échec n'est produit avec le gestionnaire par défaut. Les fragments utilisaient std::unordered_map, std::string,
 *          std::vector, fprintf et std::abort (bibliothèque standard, interdite) : NkVector, NkString et NkPrintln les remplacent.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/Assert/NkAssert.h"
#include "NKCore/NkConfig.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// ---------------------------------------------------------------------------------------------------------------
// Le gestionnaire de capture : il garde chaque échec dans une liste, sans le chemin du fichier ni la ligne (instables).
// ---------------------------------------------------------------------------------------------------------------
struct EchecCapture {
	NkString expression;
	NkString message;
	NkString fonction;
};
static NkVector<EchecCapture> gEchecs;
static NkAssertAction GestionnaireDeCapture(const NkAssertionInfo &info) {
	EchecCapture e;
	e.expression = info.expression != nullptr ? info.expression : "";
	e.message = info.message != nullptr ? info.message : "";
	e.fonction = info.function != nullptr ? info.function : "";
	gEchecs.PushBack(e);
	return NkAssertAction::NK_AssertAction_Continue;
}
static void AfficherEtVider(const char *titre) {
	NkPrintln("{} : {} échec(s) capturé(s)", titre, static_cast<nk_uint64>(gEchecs.Size()));
	for (usize i = 0; i < gEchecs.Size(); ++i) {
		NkPrintln("  expression « {} », message « {} », fonction connue : {}", gEchecs[i].expression.CStr(), gEchecs[i].message.CStr(),
			gEchecs[i].fonction.Length() > 0 ? "oui" : "non"); // le texte de la fonction varie selon le compilateur
	}
	gEchecs.Clear();
}

// [extrait:preconditions]
// NkAssert, exemple 1 : des préconditions. MAX_TAILLE et MASQUE_VALIDE du fragment sont définies ici.
static constexpr nk_size MAX_TAILLE = 1024;
static constexpr nk_int32 MASQUE_VALIDE = 0x0F;
void TraiterDonnees(void *tampon, nk_size taille, nk_int32 drapeaux) {
	NKENTSEU_ASSERT(tampon != nullptr);
	NKENTSEU_ASSERT_MSG(taille > 0, "La taille doit être positive");
	NKENTSEU_ASSERT_MSG(taille <= MAX_TAILLE, "Le tampon dépasse la taille maximale");
	NKENTSEU_ASSERT_MSG((drapeaux & ~(MASQUE_VALIDE)) == 0, "Drapeaux invalides : seuls les bits 0 à 3 sont admis");
}
// [/extrait]

// [extrait:verifier]
// NkAssert, exemple 2 : NKENTSEU_VERIFY évalue TOUJOURS son expression (même en production), contrairement à
// NKENTSEU_ASSERT. Le fragment appelait ConfigureHardware() et AllocateResources(), qui n'existent pas : deux compteurs.
static nk_int32 gAppelsMateriel = 0;
static nk_int32 gAppelsRessources = 0;
static const nk_int32 SUCCES = 0;
static nk_int32 ConfigurerMateriel() { ++gAppelsMateriel; return SUCCES; }
static nk_int32 AllouerRessources() { ++gAppelsRessources; return 1; } // échoue exprès
bool InitialiserSousSysteme() {
	NKENTSEU_VERIFY(ConfigurerMateriel() == SUCCES);
	NKENTSEU_VERIFY(AllouerRessources() == SUCCES);
	return true;
}
// [/extrait]

// [extrait:statique]
// NkAssert, exemple 3 : des assertions à la compilation. NKENTSEU_STATIC_ASSERT(condition, message) prend DEUX
// arguments (la définition qui compte est celle de NkMacros.h ; celle à trois arguments de NkAssert.h est masquée et
// ne sert à rien). std::is_trivially_copyable est remplacé par un test de
// taille et de type de NkTraits (std interdit).
template <typename T>
class TamponSerialise {
	NKENTSEU_STATIC_ASSERT(!traits::NkIsPointer_v<T>, "T ne peut pas etre un pointeur");
	NKENTSEU_STATIC_ASSERT(sizeof(T) <= 64, "T depasse la taille serialisable maximale");

	public:
		void Serialiser(nk_uint8 *sortie) const {
			const nk_uint8 *source = reinterpret_cast<const nk_uint8 *>(&mValeur);
			for (nk_size i = 0; i < sizeof(T); ++i) {
				sortie[i] = source[i];
			}
		}
		T mValeur{};
};
// [/extrait]

// [extrait:file]
// NkAssert, exemple 4 : des invariants de classe. Le fragment testait « m_size >= 0 » sur un entier non signé (toujours
// vrai) et « m_readIndex < m_capacity » ; la file est ici de capacité fixe 4.
class FileCirculaire {
	public:
		bool EstPleine() const { return mTaille == kCapacite; }
		bool EstVide() const { return mTaille == 0; }
		void Pousser(nk_int32 valeur) {
			NKENTSEU_ASSERT(!EstPleine());
			NKENTSEU_ASSERT(mEcriture < kCapacite);
			mTampon[mEcriture] = valeur;
			mEcriture = (mEcriture + 1) % kCapacite;
			++mTaille;
			NKENTSEU_ASSERT(mTaille <= kCapacite);
		}
		nk_int32 Retirer() {
			NKENTSEU_ASSERT(!EstVide());
			const nk_int32 valeur = mTampon[mLecture];
			mLecture = (mLecture + 1) % kCapacite;
			--mTaille;
			return valeur;
		}

	private:
		static constexpr nk_size kCapacite = 4;
		nk_int32 mTampon[kCapacite] = {};
		nk_size mTaille = 0;
		nk_size mLecture = 0;
		nk_size mEcriture = 0;
};
// [/extrait]

// [extrait:configuration]
// NkAssert, exemple 5 : configurer le système au démarrage. NK_FOUNDATION_LOG_* écrit sur la sortie d'erreur avec le
// chemin du source (instable) : on rend un texte. NkAssertHandler::SetCallback(nullptr) rétablit le comportement par
// défaut (qu'on n'exerce pas ici).
static NkAssertAction GestionnaireDeDeveloppement(const NkAssertionInfo &info) {
	(void)info;
	return NkAssertAction::NK_AssertAction_Continue; // un vrai gestionnaire de développement rendrait « Break »
}
const char *ConfigurerAssertions(bool enTests) {
	if (enTests) {
		NkAssertHandler::SetCallback(GestionnaireDeCapture);
		return "mode test : le gestionnaire de capture est installé";
	}
	NkAssertHandler::SetCallback(GestionnaireDeDeveloppement);
	return "mode développement : le gestionnaire de développement est installé";
}
// [/extrait]

// [extrait:modules]
// NkAssertHandler, exemple 2 : une politique par module. Les cartes std::unordered_map sont remplacées par une liste de
// paires ; le nom du module se lit dans le MESSAGE de l'assertion (le chemin du fichier est instable).
struct PolitiqueModule {
	NkString module;
	NkAssertAction action;
};
static NkVector<PolitiqueModule> gPolitiques;
static NkAssertAction GestionnaireParModule(const NkAssertionInfo &info) {
	for (usize i = 0; i < gPolitiques.Size(); ++i) {
		if (info.message != nullptr && gPolitiques[i].module == info.message) {
			return gPolitiques[i].action;
		}
	}
	return NkAssertAction::NK_AssertAction_Continue; // sans politique : on continue (le vrai défaut aurait tout arrêté)
}
// [/extrait]

// [extrait:chaine]
// NkAssertHandler, exemple 3 : chaîner plusieurs gestionnaires. Une chaîne de pointeurs de fonction fixe remplace
// std::vector ; la dernière action différente de « Continue » devient l'action finale.
static NkAssertCallback gChaine[4];
static nk_int32 gChaineTaille = 0;
static nk_int32 gJournalA = 0;
static nk_int32 gJournalB = 0;
static NkAssertAction JournalA(const NkAssertionInfo &) { ++gJournalA; return NkAssertAction::NK_AssertAction_Continue; }
static NkAssertAction JournalB(const NkAssertionInfo &) { ++gJournalB; return NkAssertAction::NK_AssertAction_Ignore; }
static NkAssertAction GestionnaireDeChaine(const NkAssertionInfo &info) {
	NkAssertAction finale = NkAssertAction::NK_AssertAction_Continue;
	for (nk_int32 i = 0; i < gChaineTaille; ++i) {
		const NkAssertAction action = gChaine[i](info);
		if (action != NkAssertAction::NK_AssertAction_Continue) {
			finale = action;
		}
	}
	return finale;
}
// [/extrait]

// [extrait:macro]
// NkAssertHandler, exemple 4 / NkAssertion, exemple 1 : sa propre macro d'assertion, qui interroge le gestionnaire global.
// NkAssertHandler::HandleAssertion existe (une fonction libre « HandleAssertion » n'existe pas : celle de NkAssertion.md
// est à écrire soi-même). std::abort est remplacé : l'action « Abort » est ici notée au lieu d'être exécutée.
static nk_int32 gAbandonsDemandes = 0;
#define NK_ASSERT_PERSO(expr, msg)                                                                         \
	do {                                                                                                   \
		if (!(expr)) {                                                                                     \
			NkAssertionInfo info = {#expr, msg, NKENTSEU_BUILTIN_FILE, static_cast<nk_int32>(NKENTSEU_BUILTIN_LINE), NKENTSEU_BUILTIN_FUNCTION}; \
			const NkAssertAction action = NkAssertHandler::HandleAssertion(info);                          \
			if (action == NkAssertAction::NK_AssertAction_Abort) {                                         \
				++gAbandonsDemandes; /* on note, on n'abandonne pas */                                     \
			}                                                                                              \
		}                                                                                                  \
	} while (0)
// [/extrait]

// [extrait:ignorer]
// NkAssertion, exemple 3 : ignorer dynamiquement une assertion connue. Liste de NkString au lieu de std::unordered_set.
static NkVector<NkString> gIgnorees;
static NkAssertAction GestionnaireAvecIgnore(const NkAssertionInfo &info) {
	for (usize i = 0; i < gIgnorees.Size(); ++i) {
		if (gIgnorees[i] == info.expression) {
			return NkAssertAction::NK_AssertAction_Ignore;
		}
	}
	return GestionnaireDeCapture(info);
}
// [/extrait]

// [extrait:metier]
// NkAssertion, exemple 4 : un contexte métier, par composition. Le fragment dérivait de NkAssertionInfo et appelait
// ModuleLogger, GetCurrentTimestamp et IsCriticalError (inexistants) : le contexte est ici un code et un module.
struct InfoMetier {
	NkAssertionInfo base;
	nk_uint32 codeErreur;
	const char *module;
};
static NkVector<NkString> gRapportMetier;
static bool EstCritique(nk_uint32 code) { return code >= 500; }
#define NK_ASSERT_METIER(expr, msg, code, nomModule)                                                       \
	do {                                                                                                   \
		if (!(expr)) {                                                                                     \
			InfoMetier info = {{#expr, msg, NKENTSEU_BUILTIN_FILE, static_cast<nk_int32>(NKENTSEU_BUILTIN_LINE), NKENTSEU_BUILTIN_FUNCTION}, code, nomModule}; \
			NkString ligne = NkString::Format("[%u] %s : %s", info.codeErreur, info.module, info.base.message); \
			ligne += EstCritique(info.codeErreur) ? " (critique)" : " (non critique)";                      \
			gRapportMetier.PushBack(ligne);                                                                \
		}                                                                                                  \
	} while (0)
struct Transaction {
	nk_int32 montant;
};
void TraiterTransaction(const Transaction *tx) {
	NK_ASSERT_METIER(tx != nullptr && tx->montant >= 0, "Données de transaction invalides", 503, "ModulePaiement");
}
// [/extrait]

int main() {
	NkAssertCallback precedent = NkAssertHandler::GetCallback();
	(void)precedent;

	// [extrait:preconditions_usage]
	{
		NkAssertHandler::SetCallback(GestionnaireDeCapture);
		nk_int32 donnees[4] = {};
		TraiterDonnees(donnees, sizeof(donnees), 0x03);
		AfficherEtVider("appel correct");
		TraiterDonnees(nullptr, 0, 0x30);
		AfficherEtVider("pointeur nul, taille 0, drapeaux 0x30");
	}
	// [/extrait]

	// [extrait:verifier_usage]
	{
		(void)InitialiserSousSysteme();
		NkPrintln("matériel appelé {} fois, ressources appelées {} fois (évalués dans tous les modes)", gAppelsMateriel, gAppelsRessources);
		AfficherEtVider("vérifications");
	}
	// [/extrait]

	// [extrait:statique_usage]
	{
		TamponSerialise<nk_int32> entier;
		entier.mValeur = 0x01020304;
		nk_uint8 sortie[4] = {};
		entier.Serialiser(sortie);
		NkPrintln("sérialisé : {} {} {} {}", static_cast<nk_uint32>(sortie[0]), static_cast<nk_uint32>(sortie[1]), static_cast<nk_uint32>(sortie[2]),
			static_cast<nk_uint32>(sortie[3]));
		// TamponSerialise<int *> ne compile pas : le premier NKENTSEU_STATIC_ASSERT échoue.
	}
	// [/extrait]

	// [extrait:file_usage]
	{
		FileCirculaire file;
		for (nk_int32 i = 1; i <= 5; ++i) { // le 5e ajout viole « !EstPleine »
			file.Pousser(i);
		}
		AfficherEtVider("ajouts dans une file de 4");
		NkPrintln("retiré : {}", file.Retirer());
	}
	// [/extrait]

	// [extrait:configuration_usage]
	{
		NkPrintln("{}", ConfigurerAssertions(true));
		NkPrintln("gestionnaire courant est celui de capture : {}", NkAssertHandler::GetCallback() == GestionnaireDeCapture ? "oui" : "non");
		NkPrintln("{}", ConfigurerAssertions(false));
		NkPrintln("gestionnaire courant est celui de développement : {}", NkAssertHandler::GetCallback() == GestionnaireDeDeveloppement ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:modules_usage]
	{
		gPolitiques.PushBack(PolitiqueModule{"Experimental", NkAssertAction::NK_AssertAction_Continue});
		gPolitiques.PushBack(PolitiqueModule{"Securite", NkAssertAction::NK_AssertAction_Abort});
		NkAssertHandler::SetCallback(GestionnaireParModule);
		NK_ASSERT_PERSO(1 == 2, "Experimental");
		NK_ASSERT_PERSO(1 == 2, "Securite");
		NK_ASSERT_PERSO(1 == 2, "Inconnu");
		NkPrintln("abandons demandés (module Securite seulement) : {}", gAbandonsDemandes);
	}
	// [/extrait]

	// [extrait:chaine_usage]
	{
		gChaine[gChaineTaille++] = JournalA;
		gChaine[gChaineTaille++] = JournalB;
		NkAssertHandler::SetCallback(GestionnaireDeChaine);
		const NkAssertionInfo info = {"x > 0", "essai", "fichier", 1, "fonction"};
		const NkAssertAction action = NkAssertHandler::HandleAssertion(info);
		NkPrintln("chaîne : A appelé {} fois, B appelé {} fois, action finale « ignorer » : {}", gJournalA, gJournalB,
			action == NkAssertAction::NK_AssertAction_Ignore ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:ignorer_usage]
	{
		gIgnorees.PushBack("cache.IsValid()");
		NkAssertHandler::SetCallback(GestionnaireAvecIgnore);
		NK_ASSERT_PERSO(false && "cache.IsValid()", "Le cache doit être valide"); // expression différente : capturée
		const NkAssertionInfo ignoree = {"cache.IsValid()", "Le cache doit être valide", "fichier", 1, "fonction"};
		const NkAssertAction action = NkAssertHandler::HandleAssertion(ignoree);
		NkPrintln("assertion « cache.IsValid() » : {}", action == NkAssertAction::NK_AssertAction_Ignore ? "ignorée" : "traitée");
		AfficherEtVider("filtrage");
	}
	// [/extrait]

	// [extrait:metier_usage]
	{
		const Transaction bonne = {10};
		TraiterTransaction(&bonne);
		TraiterTransaction(nullptr);
		NkPrintln("rapports métier : {}", static_cast<nk_uint64>(gRapportMetier.Size()));
		for (usize i = 0; i < gRapportMetier.Size(); ++i) {
			NkPrintln("  {}", gRapportMetier[i].CStr());
		}
	}
	// [/extrait]

	// [extrait:capture_usage]
	{
		// NkAssertion, exemple 5 : capturer les assertions pour un test. On vérifie qu'une fonction DÉCLENCHE bien
		// une assertion, et qu'une autre n'en déclenche pas.
		NkAssertHandler::SetCallback(GestionnaireDeCapture);
		FileCirculaire file;
		(void)file.Retirer(); // file vide : doit déclencher
		NkPrintln("retirer d'une file vide déclenche une assertion : {}", gEchecs.Size() == 1 ? "oui" : "non");
		gEchecs.Clear();
		file.Pousser(7);
		NkPrintln("pousser dans une file vide ne déclenche rien : {}", gEchecs.Size() == 0 ? "oui" : "non");
	}
	// [/extrait]

	NkAssertHandler::SetCallback(nullptr); // retour au gestionnaire par défaut
	return 0;
}
