/**
 * @file journal_asynchrone.cpp
 * @brief Exemple de la documentation (NKLogger) : NkAsyncLogger, d'après les fragments de Sinks/NkAsyncSink.h
 *        (a_compiler/NkAsyncSink.md) rendus compilables : configuration, politique de débordement, arrêt propre, surveillance
 *        de la file, vérification, création selon un réglage.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à journal_asynchrone.attendu.
 *          Depuis la correction du 26/12/2026, NkAsyncLogger est vraiment asynchrone : Info() met le message en file et un fil de
 *          travail l'écrit dans les sinks ; la politique de débordement est lue quand la file est pleine. La sortie de cet exemple
 *          ne dépend pas du fil qui écrit : elle reste stable.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkAsyncSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un sink qui garde les messages (la page citait NkMemorySink et NkMetricsSink, qui n'existent pas).
class SinkMemoire : public NkISink {
	public:
		void Log(const NkLogMessage &message) override {
			if (!ShouldLog(message.level)) {
				return;
			}
			threading::NkScopedLock verrou(mVerrou);
			mMessages.PushBack(message.message);
		}
		void Flush() override {}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override { mFormatter = traits::NkMove(formatter); }
		void SetPattern(const NkString &pattern) override { mFormatter = memory::NkMakeUnique<NkLoggerFormatter>(pattern); }
		NkLoggerFormatter *GetFormatter() const override { return mFormatter.Get(); }
		NkString GetPattern() const override { return mFormatter ? mFormatter->GetPattern() : NkString(); }
		usize Nombre() const {
			threading::NkScopedLock verrou(mVerrou);
			return mMessages.Size();
		}
		NkString Premier() const {
			threading::NkScopedLock verrou(mVerrou);
			return mMessages.Empty() ? NkString() : mMessages[0];
		}

	private:
		NkVector<NkString> mMessages;
		memory::NkUniquePtr<NkLoggerFormatter> mFormatter;
		mutable threading::NkMutex mVerrou;
};

static const char *NomPolitique(NkAsyncOverflowPolicy politique) {
	switch (politique) {
		case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest:
			return "Drop_Oldest";
		case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest:
			return "Drop_Newest";
		case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block:
			return "Block";
	}
	return "inconnue";
}

// [extrait:interactif]
// Exemple 1 : file de 4096 messages, vidage toutes les 500 ms, console et fichier. Le fragment créait le logger dans un
// NkSharedPtr, ce qui marche aussi ; ici un objet local suffit. Le fichier est vidé au départ.
void ConfigurerAsynchrone(NkAsyncLogger &journal) {
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	journal.AddSink(console);
	NkFile::Delete("Build/DocExemples/ja_app.log");
	journal.AddSink(memory::NkMakeShared<NkFileSink>("Build/DocExemples/ja_app.log"));
	journal.SetLevel(NkLogLevel::NK_LogLevel_Debug);
	journal.SetPattern("[%L] %v");
	journal.Start();
	journal.Info("Application started with async logging");
}
// [/extrait]

// [extrait:surveillance]
// Exemple 4 : surveiller la file. Les pourcentages sont calculés en entiers (le format {0:.1f} du fragment n'existe pas).
void SurveillerLeJournal(NkAsyncLogger &journal) {
	if (!journal.IsRunning()) {
		NkPrintln("le fil de travail ne tourne pas : des messages risquent d'être perdus");
		return;
	}
	const usize enAttente = journal.GetQueueSize();
	const usize maximum = journal.GetMaxQueueSize();
	const usize pourcent = maximum > 0 ? (100 * enAttente) / maximum : 0;
	NkPrintln("file : {} sur {} ({} %)", static_cast<nk_uint64>(enAttente), static_cast<nk_uint64>(maximum), static_cast<nk_uint64>(pourcent));
}
// [/extrait]

// [extrait:reglage]
// Exemple 6 : un logger asynchrone selon des réglages déjà lus (core::Config n'existe pas, pas plus que
// AddSinksFromConfig). Le texte de la politique devient la valeur de l'énumération.
NkAsyncOverflowPolicy LirePolitique(const NkString &texte) {
	if (texte == "drop_newest") {
		return NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest;
	}
	if (texte == "block") {
		return NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block;
	}
	return NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest;
}
memory::NkSharedPtr<NkAsyncLogger> CreerSelonReglages(const NkString &nom, usize tailleFile, nk_uint32 intervalle, const NkString &politique, bool demarrer) {
	auto journal = memory::NkMakeShared<NkAsyncLogger>(nom, tailleFile, intervalle);
	journal->SetOverflowPolicy(LirePolitique(politique));
	if (demarrer) {
		journal->Start();
	}
	return journal;
}
// [/extrait]

int main() {
	// [extrait:interactif_usage]
	{
		NkAsyncLogger journal("InteractiveApp", 4096, 500);
		ConfigurerAsynchrone(journal);
		journal.Flush();
		NkPrintln("fil de travail : {}, sinks : {}", journal.IsRunning() ? "démarré" : "arrêté", static_cast<nk_uint64>(journal.GetSinkCount()));
		journal.Stop();
		NkPrintln("fichier : {}", NkFile::ReadAllText("Build/DocExemples/ja_app.log").Find("Application started") != NkString::npos ? "contient le message" : "vide");
		NkFile::Delete("Build/DocExemples/ja_app.log");
	}
	// [/extrait]

	// [extrait:debordement_usage]
	// Exemple 2 : les trois politiques de débordement se règlent et se relisent ; elles décident de ce qui arrive quand la file
	// est pleine (Drop_Oldest perd le plus ancien, Drop_Newest perd le nouveau, Block attend une place).
	{
		NkAsyncLogger journal("MetricsCollector", 65536, 5000);
		journal.SetOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block);
		NkPrintln("politique réglée : {}", NomPolitique(journal.GetOverflowPolicy()));
		journal.SetOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest);
		NkPrintln("politiques : {}, {}, {}", NomPolitique(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest),
			NomPolitique(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest), NomPolitique(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block));
		auto metriques = memory::NkMakeShared<SinkMemoire>();
		journal.AddSink(metriques);
		journal.Start();
		for (nk_int32 i = 0; i < 1000; ++i) {
			journal.Info("metric.sample value={0}", i);
		}
		journal.Flush();
		journal.Stop();
		NkPrintln("1000 messages émis, {} reçus par le sink", static_cast<nk_uint64>(metriques->Nombre()));
	}
	// [/extrait]

	// [extrait:arret_usage]
	// Exemple 3 : arrêt propre : Flush puis Stop, avec un test d'état avant.
	{
		auto journal = memory::NkMakeShared<NkAsyncLogger>("Application", 1024, 100);
		auto sink = memory::NkMakeShared<SinkMemoire>();
		journal->AddSink(sink);
		journal->Start();
		journal->Error("message critique");
		if (journal && journal->IsRunning()) {
			journal->Flush(); // persistance des messages critiques
			journal->Stop(); // vidage de la file, arrêt du fil de travail
		}
		NkPrintln("après l'arrêt : fil {}, messages reçus {}", journal->IsRunning() ? "démarré" : "arrêté", static_cast<nk_uint64>(sink->Nombre()));
	}
	// [/extrait]

	// [extrait:surveillance_usage]
	{
		NkAsyncLogger journal("Surveille", 200, 100);
		SurveillerLeJournal(journal); // pas encore démarré
		journal.Start();
		SurveillerLeJournal(journal);
		journal.Stop();
		journal.SetMaxQueueSize(500);
		NkPrintln("taille maximale changée : {}", static_cast<nk_uint64>(journal.GetMaxQueueSize()));
		journal.SetFlushInterval(250);
		NkPrintln("intervalle changé : {} ms", journal.GetFlushInterval());
	}
	// [/extrait]

	// [extrait:verification_usage]
	// Exemple 5 : la vérification du fragment de test. Au lieu de dormir 200 ms en espérant que le fil ait écrit, on
	// appelle Flush(), qui attend la fin du traitement.
	{
		NkAsyncLogger journal("TestLogger", 1024, 100);
		auto sink = memory::NkMakeShared<SinkMemoire>();
		journal.AddSink(sink);
		journal.Start();
		journal.Info("Async message {0}", 42);
		journal.Flush();
		NkPrintln("capturés : {}, texte : {}", static_cast<nk_uint64>(sink->Nombre()), sink->Premier().CStr());
		journal.Stop();
	}
	// [/extrait]

	// [extrait:reglage_usage]
	{
		auto journal = CreerSelonReglages("AsyncDefault", 8192, 1000, "drop_newest", true);
		NkPrintln("créé : taille {}, intervalle {} ms, démarré {}", static_cast<nk_uint64>(journal->GetMaxQueueSize()),
			journal->GetFlushInterval(), journal->IsRunning() ? "oui" : "non");
		journal->Stop();
	}
	// [/extrait]
	return 0;
}
