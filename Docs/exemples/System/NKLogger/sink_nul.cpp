/**
 * @file sink_nul.cpp
 * @brief Exemple de la documentation (NKLogger) : NkNullSink, d'après les fragments de Sinks/NkNullSink.h
 *        (a_compiler/NkNullSink.md) rendus compilables : désactiver la journalisation, tests sans effet de bord, mesure sans
 *        journal, bascule à l'exécution, choix d'un sink par réglage, vérification du « ne rien faire ».
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à sink_nul.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkNullSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/Sinks/NkRotatingFileSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:production]
// Exemple 1 : un fichier tournant en production, un sink nul sinon.
void ConfigurerJournal(NkLogger &journal, bool journalDansUnFichier) {
	memory::NkSharedPtr<NkISink> sink;
	if (journalDansUnFichier) {
		sink = memory::NkMakeShared<NkRotatingFileSink>("Build/DocExemples/prod.log", 50 * 1024 * 1024, 5); // 50 Mo, 5 anciens
	} else {
		sink = memory::NkMakeShared<NkNullSink>(); // développement ou test : rien n'est écrit
	}
	journal.AddSink(sink);
}
// [/extrait]

// [extrait:composant]
// Exemple 2 : un composant journalise par le logger qu'on lui donne. Le fragment gardait une référence non initialisée
// (NkLogger& logger sans constructeur) et appelait logger.Info sur le membre ; ici le composant reçoit son logger.
class Composant {
	public:
		explicit Composant(NkLogger &journal) : mJournal(journal) {}
		void Traiter(nk_int32 numero) {
			mJournal.Info("Processing item {0}", numero);
			++mTraites;
		}
		nk_int32 Traites() const { return mTraites; }

	private:
		NkLogger &mJournal;
		nk_int32 mTraites = 0;
};
// [/extrait]

// [extrait:chemin_critique]
// Exemple 3 : mesurer un chemin critique sans journal. Pas de NkBenchmark dans NKCore : l'exemple compte les appels
// au lieu de les chronométrer (une durée ne peut pas figurer dans une sortie comparée).
nk_int32 FonctionCritique(NkLogger &journal, nk_int32 i) {
	journal.Debug("étape {0}", i);
	return i * 2;
}
// [/extrait]

// [extrait:bascule]
// Exemple 4 : activer ou couper le journal pendant l'exécution (le fragment utilisait le logger global).
class Bascule {
	public:
		static void Activer(NkLogger &journal) {
			journal.ClearSinks();
			auto console = memory::NkMakeShared<NkConsoleSink>();
			console->SetColorEnabled(false);
			console->SetUseStderrForErrors(false);
			journal.AddSink(console);
		}
		static void Desactiver(NkLogger &journal) {
			journal.ClearSinks();
			journal.AddSink(memory::NkMakeShared<NkNullSink>());
		}
};
// [/extrait]

// [extrait:reglage]
// Exemple 5 : choisir le sink selon un réglage. Le fragment lisait core::Config::GetString (inexistant) : le type est
// donné en paramètre. Un type inconnu ou absent donne un sink nul.
NkSinkPtr CreerSinkSelonReglage(const NkString &type) {
	if (type == "file") {
		return memory::NkMakeShared<NkFileSink>("Build/DocExemples/reglage.log");
	}
	if (type == "console") {
		return memory::NkMakeShared<NkConsoleSink>();
	}
	if (type == "rotating") {
		return memory::NkMakeShared<NkRotatingFileSink>("Build/DocExemples/reglage_tournant.log", 50 * 1024 * 1024, 5);
	}
	return memory::NkMakeShared<NkNullSink>(); // repli : désactivation implicite
}
// [/extrait]

int main() {
	// [extrait:production_usage]
	{
		NkLogger avecFichier("Production");
		ConfigurerJournal(avecFichier, true);
		NkLogger sansFichier("Developpement");
		ConfigurerJournal(sansFichier, false);
		NkPrintln("production : {} sink, développement : {} sink", static_cast<nk_uint64>(avecFichier.GetSinkCount()),
			static_cast<nk_uint64>(sansFichier.GetSinkCount()));
	}
	// [/extrait]

	// [extrait:composant_usage]
	{
		NkLogger journalDeTest("TestLogger");
		journalDeTest.AddSink(memory::NkMakeShared<NkNullSink>());
		Composant composant(journalDeTest);
		for (nk_int32 i = 0; i < 5; ++i) {
			composant.Traiter(i);
		}
		NkPrintln("composant : {} éléments traités, aucune sortie produite", composant.Traites());
	}
	// [/extrait]

	// [extrait:chemin_critique_usage]
	{
		NkLogger journal("Critique");
		journal.AddSink(memory::NkMakeShared<NkNullSink>());
		journal.SetLevel(NkLogLevel::NK_LogLevel_Trace);
		nk_int64 total = 0;
		for (nk_int32 i = 0; i < 100000; ++i) {
			total += FonctionCritique(journal, i);
		}
		NkPrintln("chemin critique : somme = {}", total);
	}
	// [/extrait]

	// [extrait:bascule_usage]
	{
		NkLogger journal("Bascule");
		journal.SetPattern("[%L] %v");
		Bascule::Activer(journal);
		journal.Info("journal actif");
		Bascule::Desactiver(journal);
		journal.Info("ce message est perdu");
		Bascule::Activer(journal);
		journal.Info("journal de nouveau actif");
	}
	// [/extrait]

	// [extrait:reglage_usage]
	{
		const char *types[4] = {"console", "file", "rotating", "inconnu"};
		for (nk_int32 i = 0; i < 4; ++i) {
			NkSinkPtr sink = CreerSinkSelonReglage(types[i]);
			NkNullSink *nul = dynamic_cast<NkNullSink *>(sink.Get());
			NkPrintln("type {} : {}", types[i], nul != nullptr ? "sink nul" : "vrai sink");
		}
	}
	// [/extrait]

	// [extrait:verification_usage]
	// Exemple 6 : le fragment chronométrait un million d'appels avec chrono (bibliothèque standard, et durée non
	// comparable). On vérifie ici ce qui est stable : Log est sans effet, GetFormatter rend nullptr, GetPattern rend vide.
	{
		NkNullSink sinkNul;
		NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "Test message");
		for (nk_int32 i = 0; i < 1000000; ++i) {
			sinkNul.Log(message);
		}
		NkPrintln("sink nul : 1000000 appels de Log, formatteur nullptr : {}, motif vide : {}", sinkNul.GetFormatter() == nullptr ? "oui" : "non",
			sinkNul.GetPattern().Empty() ? "oui" : "non");
	}
	// [/extrait]
	return 0;
}
