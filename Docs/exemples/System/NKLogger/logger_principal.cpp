/**
 * @file logger_principal.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLogger, d'après les fragments de NkLogger.h (a_compiler/NkLogger.md)
 *        rendus compilables : plusieurs sinks, formatage positionnel, style printf, messages simples, métadonnées de source,
 *        niveau et activation, logger global, macros NK_LOG_*.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à logger_principal.attendu.
 *          Le motif est fixé sur chaque logger : le motif par défaut contient l'heure et le fil, qui changent à chaque course.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Une console sans couleur ni stderr : la sortie ne dépend pas du terminal.
static memory::NkSharedPtr<NkConsoleSink> CreerConsole() {
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	return console;
}

// [extrait:sinks]
// Exemple 1 : un logger nommé, une console (Debug et plus) et un fichier (Info et plus).
void ConfigurerApplication(NkLogger &appLogger) {
	auto consoleSink = CreerConsole();
	consoleSink->SetLevel(NkLogLevel::NK_LogLevel_Debug);
	appLogger.AddSink(consoleSink);
	auto fileSink = memory::NkMakeShared<NkFileSink>("Build/DocExemples/lp_app.log", true);
	fileSink->SetLevel(NkLogLevel::NK_LogLevel_Info);
	appLogger.AddSink(fileSink);
	// Le motif est celui du LOGGER (il remplace celui des sinks, voir la page NkConsoleSink).
	appLogger.SetPattern("[%L] [%n] %v");
	// Niveau du logger : ce qui atteint les sinks.
	appLogger.SetLevel(NkLogLevel::NK_LogLevel_Debug);
	appLogger.Info("Application started v{0}.{1}", 2, 5);
	appLogger.Debug("Config loaded from {0}", "config.ini");
}
// [/extrait]

// [extrait:positionnel]
// Exemple 2 : formatage positionnel et filtrage précoce.
void TraiterRequete(NkLogger &journal, const NkString &utilisateur, nk_int32 requete) {
	journal.Info("Processing request {0} for user {1}", requete, utilisateur.CStr());
	journal.Debug("Payload: {{\"id\": {0}, \"action\": \"{1}\"}}", requete, "export");
	if (journal.ShouldLog(NkLogLevel::NK_LogLevel_Trace)) {
		journal.Trace("Debug dump: {0}", requete); // inutile ici : Trace est filtré
	}
}
// [/extrait]

// [extrait:printf]
// Exemple 3 : le style printf, pour du code C existant.
void IntegrationHeritee(NkLogger &journal, const char *tampon, usize longueur) {
	journal.Logf(NkLogLevel::NK_LogLevel_Info, "Received %zu bytes from legacy system: %.5s", static_cast<size_t>(longueur), tampon);
	journal.Logf(NkLogLevel::NK_LogLevel_Warn, "ancien.cpp", 77, "Importer", "Deprecated API called with length=%zu", static_cast<size_t>(longueur));
}
// [/extrait]

// [extrait:simple]
// Exemple 4 : messages sans formatage, ou déjà formatés.
void MisesAJourDEtat(NkLogger &journal) {
	journal.Info("Health check passed");
	journal.Warn("Memory usage above threshold");
	journal.Error("Connection timeout to database");
	const NkString prepare = NkString::Format("Status: %d services up", 12);
	journal.Info(prepare.CStr()); // journal.Info(prepare) avec un NkString ne compile pas (conversion ambiguë vers NkStringView)
}
// [/extrait]

// [extrait:source]
// Exemple 5 : les métadonnées de source par Source(). Le fragment utilisait une macro à arguments variables avec ##.
// Le motif %s:%# %F ajoute fichier, ligne et fonction.
void JournalContextuel(NkLogger &journal) {
	journal.SetPattern("[%L] %s:%# %F : %v");
	journal.Source("custom_file.cpp", 42, "CustomFunction").Debug("Custom source metadata attached to this message");
	journal.Info("sans Source : les métadonnées ont été consommées");
}
// [/extrait]

// [extrait:dynamique]
// Exemple 6 : niveau et activation réglables. Le fragment lisait core::Config (inexistant) : l'état vient de membres.
class JournalConfigurable {
	public:
		JournalConfigurable() : mJournal("ConfigurableModule") {
			mJournal.AddSink(CreerConsole());
			mJournal.SetPattern("[%L] %v");
		}
		void Initialiser(const char *niveau, bool actif, const char *motif) {
			mJournal.SetLevel(NkStringToLogLevel(niveau));
			mJournal.SetEnabled(actif);
			mJournal.SetPattern(motif);
		}
		void Evenement(const NkString &evenement, nk_int32 code) {
			if (!mJournal.IsEnabled()) {
				return;
			}
			if (code >= 400) {
				mJournal.Error("Event {0} failed with code {1}", evenement.CStr(), code);
			} else if (code >= 300) {
				mJournal.Warn("Event {0} warning: code {1}", evenement.CStr(), code);
			} else {
				mJournal.Info("Event {0} succeeded (code {1})", evenement.CStr(), code);
			}
		}

	private:
		NkLogger mJournal;
};
// [/extrait]

// [extrait:global]
// Exemple 7 : un logger global construit à la première demande (le fragment testait un booléen statique à la main).
NkLogger &JournalGlobal() {
	static NkLogger *instance = nullptr;
	if (instance == nullptr) {
		instance = new NkLogger("Global");
		auto console = CreerConsole();
		console->SetLevel(NkLogLevel::NK_LogLevel_Info);
		instance->AddSink(console);
		instance->SetPattern("[%L] %n : %v");
	}
	return *instance;
}
// [/extrait]

int main() {
	NkFile::Delete("Build/DocExemples/lp_app.log");

	// [extrait:sinks_usage]
	{
		NkLogger appLogger("MyApp.Main");
		ConfigurerApplication(appLogger);
		appLogger.Flush();
		NkPrintln("sinks : {}, niveau : {}, fichier : {}", static_cast<nk_uint64>(appLogger.GetSinkCount()), NkLogLevelToString(appLogger.GetLevel()),
			NkFile::ReadAllText("Build/DocExemples/lp_app.log").Find("Application started") != NkString::npos ? "contient Info" : "vide");
		NkPrintln("le Debug est-il dans le fichier : {}", NkFile::ReadAllText("Build/DocExemples/lp_app.log").Find("Config loaded") != NkString::npos ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:positionnel_usage]
	{
		NkLogger journal("RequestHandler");
		journal.AddSink(CreerConsole());
		journal.SetPattern("[%L] %v");
		journal.SetLevel(NkLogLevel::NK_LogLevel_Debug);
		TraiterRequete(journal, "alice", 17);
	}
	// [/extrait]

	// [extrait:printf_usage]
	{
		NkLogger journal("LegacyAdapter");
		journal.AddSink(CreerConsole());
		journal.SetPattern("[%L] %v");
		IntegrationHeritee(journal, "abcdefghij", 10);
	}
	// [/extrait]

	// [extrait:simple_usage]
	{
		NkLogger journal("StatusMonitor");
		journal.AddSink(CreerConsole());
		journal.SetPattern("[%L] %v");
		MisesAJourDEtat(journal);
	}
	// [/extrait]

	// [extrait:source_usage]
	{
		NkLogger journal("ContextualModule");
		journal.AddSink(CreerConsole());
		journal.SetLevel(NkLogLevel::NK_LogLevel_Debug);
		JournalContextuel(journal);
	}
	// [/extrait]

	// [extrait:dynamique_usage]
	{
		JournalConfigurable module;
		module.Initialiser("info", true, "[%L] %v");
		module.Evenement("sauvegarde", 200);
		module.Evenement("redirection", 301);
		module.Evenement("connexion", 503);
		module.Initialiser("error", true, "[%L] %v"); // rechargement à chaud : seul Error passe
		module.Evenement("sauvegarde", 200);
		module.Evenement("connexion", 503);
		module.Initialiser("info", false, "[%L] %v"); // désactivé : rien ne sort
		module.Evenement("connexion", 503);
	}
	// [/extrait]

	// [extrait:global_usage]
	JournalGlobal().Info("Global log message");
	JournalGlobal().Debug("ce message est filtré par le sink");
	// [/extrait]

	// [extrait:macros_usage]
	// Les macros NK_LOG_* prennent un POINTEUR de logger et ajoutent fichier, ligne et fonction.
	{
		NkLogger journal("Macros");
		journal.AddSink(CreerConsole());
		journal.SetPattern("[%L] %v");
		NkLogger *pointeur = &journal;
		NK_LOG_INFO(pointeur, "message par macro %d", 1); // les macros appellent Logf : style printf, pas « {0} »
		NK_LOG_INFO(pointeur, "avec accolades {0}", 1); // « {0} » reste tel quel
		NK_LOG_WARN(pointeur, "avertissement par macro");
		NK_LOG_FLUSH(pointeur);
	}
	// [/extrait]

	NkFile::Delete("Build/DocExemples/lp_app.log");
	return 0;
}
