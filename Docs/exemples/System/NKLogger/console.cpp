/**
 * @file console.cpp
 * @brief Exemple de la documentation (NKLogger) : NkConsoleSink, d'après les fragments de Sinks/NkConsoleSink.h
 *        (a_compiler/NkConsoleSink.md) rendus compilables : console avec marqueurs de couleur, routage stderr, sans couleur,
 *        configuration par variables, vérifications de configuration, support des couleurs.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à console.attendu.
 *          Pour que la sortie soit la même partout, aucun message n'est écrit avec les couleurs actives ni sur stderr.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:basique]
// Exemple 1 : une console, un motif avec marqueurs de couleur ([%^%L%$] : la couleur couvre le niveau).
// Les couleurs sont coupées ici pour une sortie stable ; avec elles, Info est vert, Warn jaune, Error rouge.
void ConfigurerConsole(NkLogger &journal) {
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>();
	consoleSink->SetColorEnabled(false);
	consoleSink->SetUseStderrForErrors(false);
	consoleSink->SetPattern("[%^%L%$] %v");
	journal.SetPattern("[%^%L%$] %v"); // le motif du LOGGER s'impose : voir la note sur SetPattern d'un sink
	journal.AddSink(consoleSink);
	journal.Info("Application started");
	journal.Warn("Low memory warning");
	journal.Error("Connection failed");
}
// [/extrait]

// [extrait:stderr]
// Exemple 2 : séparer les flux (./app > sortie.log 2> erreurs.log). Ici on ne fait que configurer et relire : un message
// d'erreur écrit sur stderr se mélangerait à stdout dans la sortie comparée.
void ConfigurerFluxSepares() {
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(NkConsoleStream::NK_ConsoleStream_Out, true);
	consoleSink->SetUseStderrForErrors(true);
	consoleSink->SetPattern("[%L] %v");
	NkPrintln("flux séparés : flux {}, erreurs sur stderr {}, motif {}", consoleSink->GetStream() == NkConsoleStream::NK_ConsoleStream_Out ? "stdout" : "stderr",
		consoleSink->IsUsingStderrForErrors() ? "oui" : "non", consoleSink->GetPattern().CStr());
}
// [/extrait]

// [extrait:sans_couleur]
// Exemple 3 : sans couleur, pour une sortie lisible par une machine (grep, awk).
void ConfigurerSortieAnalysable(NkLogger &journal) {
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(NkConsoleStream::NK_ConsoleStream_Out, false);
	consoleSink->SetUseStderrForErrors(false);
	consoleSink->SetPattern("%L: %v");
	journal.SetPattern("%L: %v");
	journal.AddSink(consoleSink);
	journal.Info("Application started");
	journal.Error("Connection failed");
}
// [/extrait]

// [extrait:environnement]
// Exemple 4 : une configuration lue ailleurs. Le fragment appelait core::Config::GetBool/GetString (inexistants) ;
// l'exemple prend des valeurs déjà lues.
struct ReglagesConsole {
	bool couleurs;
	bool erreursSurStderr;
	bool surStderr;
	const char *motif;
};
memory::NkSharedPtr<NkConsoleSink> CreerSelonReglages(const ReglagesConsole &reglages) {
	const NkConsoleStream flux = reglages.surStderr ? NkConsoleStream::NK_ConsoleStream_Err : NkConsoleStream::NK_ConsoleStream_Out;
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(flux, reglages.couleurs);
	consoleSink->SetUseStderrForErrors(reglages.erreursSurStderr);
	consoleSink->SetPattern(reglages.motif);
	return consoleSink;
}
// [/extrait]

int main() {
	// [extrait:basique_usage]
	{
		NkLogger journal("Application");
		ConfigurerConsole(journal);
	}
	// [/extrait]

	// [extrait:stderr_usage]
	ConfigurerFluxSepares();
	// [/extrait]

	// [extrait:sans_couleur_usage]
	{
		NkLogger journal("Application");
		ConfigurerSortieAnalysable(journal);
	}
	// [/extrait]

	// [extrait:environnement_usage]
	{
		const ReglagesConsole reglages = {false, false, false, "[%L] %v"};
		auto consoleSink = CreerSelonReglages(reglages);
		NkLogger journal("Configure");
		NkPrintln("motif du sink avant l'ajout au logger : {}", consoleSink->GetPattern().CStr());
		journal.SetPattern(reglages.motif);
		journal.AddSink(consoleSink);
		journal.Info("console configurée par des réglages");
		NkPrintln("couleurs {}, flux {}, motif du sink après les messages : {}", consoleSink->IsColorEnabled() ? "oui" : "non",
			consoleSink->GetStream() == NkConsoleStream::NK_ConsoleStream_Out ? "stdout" : "stderr", consoleSink->GetPattern().CStr());
	}
	// [/extrait]

	// [extrait:verifications_usage]
	// Exemple 5 : les vérifications du fragment de test, par NkPrintln.
	{
		NkConsoleSink parDefaut;
		NkPrintln("par défaut : flux {}, couleurs {}, erreurs sur stderr {}", parDefaut.GetStream() == NkConsoleStream::NK_ConsoleStream_Out ? "stdout" : "stderr",
			parDefaut.IsColorEnabled() ? "oui" : "non", parDefaut.IsUsingStderrForErrors() ? "oui" : "non");
		NkConsoleSink personnalise(NkConsoleStream::NK_ConsoleStream_Err, false);
		NkPrintln("personnalisé : flux {}, couleurs {}, erreurs sur stderr {}", personnalise.GetStream() == NkConsoleStream::NK_ConsoleStream_Out ? "stdout" : "stderr",
			personnalise.IsColorEnabled() ? "oui" : "non", personnalise.IsUsingStderrForErrors() ? "oui" : "non");
		personnalise.SetColorEnabled(true);
		personnalise.SetStream(NkConsoleStream::NK_ConsoleStream_Out);
		NkPrintln("modifié : flux {}, couleurs {}", personnalise.GetStream() == NkConsoleStream::NK_ConsoleStream_Out ? "stdout" : "stderr",
			personnalise.IsColorEnabled() ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:couleurs_usage]
	// Exemple 6 : le fragment appelait SupportsColors(), qui est PRIVÉE (comme GetColorCode et GetResetCode) : seul
	// IsColorEnabled() est public. Il dit ce qui est configuré, pas ce que le terminal supporte.
	{
		NkConsoleSink consoleSink;
		NkPrintln("couleurs configurées : {}", consoleSink.IsColorEnabled() ? "oui" : "non");
		consoleSink.SetColorEnabled(false);
		NkPrintln("après SetColorEnabled(false) : {}", consoleSink.IsColorEnabled() ? "oui" : "non");
	}
	// [/extrait]
	return 0;
}
