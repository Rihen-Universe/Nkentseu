/**
 * @file premier_journal.cpp
 * @brief Exemple de la documentation (NKLogger) : un logger, une destination console, des niveaux et des arguments.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premier_journal.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/NkLogLevel.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:creer]
	// Un logger a un nom. Il envoie ses messages à des sinks (des destinations).
	NkLogger journal("Application");

	// Une destination console, sans couleur, avec les erreurs aussi sur la sortie normale.
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	journal.AddSink(console);
	journal.SetPattern("[%L] %v"); // %L : le niveau en trois lettres, %v : le message
	NkPrintln("destinations : {}", journal.GetSinkCount());
	// [/extrait]

	// [extrait:ecrire]
	journal.SetLevel(NkLogLevel::NK_LogLevel_Trace); // tout laisser passer
	journal.Trace("détail très fin");
	journal.Debug("pour le développeur");
	journal.Info("le programme démarre");
	journal.Warn("attention, disque presque plein");
	journal.Error("fichier introuvable");
	journal.Critical("mémoire épuisée");
	// [/extrait]

	// [extrait:arguments]
	// Les accolades numérotées sont remplacées par les arguments.
	journal.Info("{0} fichiers lus en {1} ms", 12, 340);
	journal.Info("joueur {0} au niveau {1}", "Rihen", 7);
	// [/extrait]

	// [extrait:seuil]
	// Avec un seuil, les messages moins graves sont ignorés.
	journal.SetLevel(NkLogLevel::NK_LogLevel_Warn);
	journal.Info("ce message est ignoré");
	journal.Warn("ce message passe");
	NkPrintln("Info passe : {}", journal.ShouldLog(NkLogLevel::NK_LogLevel_Info) ? "oui" : "non");
	NkPrintln("Error passe : {}", journal.ShouldLog(NkLogLevel::NK_LogLevel_Error) ? "oui" : "non");
	// [/extrait]
	return 0;
}
