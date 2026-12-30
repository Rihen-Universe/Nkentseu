/**
 * @file fichier_quotidien.cpp
 * @brief Exemple de la documentation (NKLogger) : NkDailyFileSink, d'après les fragments de Sinks/NkDailyFileSink.h
 *        (a_compiler/NkDailyFileSink.md) rendus compilables : rotation quotidienne, rotation manuelle, réglages validés, état,
 *        vérification, fenêtre de maintenance. La vraie rotation a lieu à l'heure fixée : l'exemple la déclenche par Rotate()
 *        pour que la sortie ne dépende pas de l'heure de la machine ; les sauvegardes sont comptées, jamais nommées (leur nom
 *        porte la date du jour).
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichier_quotidien.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkDailyFileSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Petite aide : efface le fichier courant et ses sauvegardes datées (nom.AAAAMMJJ).
static void Nettoyer(const char *nom) {
	NkFile::Delete(NkString::Format("Build/DocExemples/%s", nom).CStr());
	NkVector<NkString> sauvegardes = NkDirectory::GetFiles("Build/DocExemples", NkString::Format("%s.*", nom).CStr());
	for (usize i = 0; i < sauvegardes.Size(); ++i) {
		NkFile::Delete(sauvegardes[i].CStr());
	}
}

// Petite aide : nombre de sauvegardes datées d'un fichier.
static nk_uint64 CompterSauvegardes(const char *nom) {
	return static_cast<nk_uint64>(NkDirectory::GetFiles("Build/DocExemples", NkString::Format("%s.*", nom).CStr()).Size());
}

// [extrait:basique]
// Exemple 1 : rotation chaque jour à l'heure choisie (ici minuit), avec 7 jours de sauvegardes.
memory::NkSharedPtr<NkDailyFileSink> ConfigurerQuotidien(NkLogger &journal) {
	auto dailySink = memory::NkMakeShared<NkDailyFileSink>("Build/DocExemples/fd_app.log", 0, 0, 7);
	dailySink->SetLevel(NkLogLevel::NK_LogLevel_Info);
	dailySink->SetPattern("%v");
	journal.SetPattern("%v"); // le motif du logger s'impose au sink (voir la page NkConsoleSink)
	journal.AddSink(dailySink);
	journal.Info("Application started with daily rotating file logging");
	return dailySink;
}
// [/extrait]

// [extrait:etat]
// Exemple 4 : l'état de la rotation. Le fragment utilisait le format {1:02d}, qui n'existe pas dans le formatage du
// logger ; l'exemple compose l'heure à la main.
void MontrerEtat(const NkDailyFileSink &sink) {
	const int heure = sink.GetRotationHour();
	const int minute = sink.GetRotationMinute();
	const usize jours = sink.GetMaxDays();
	NkString duree = jours == 0 ? NkString("illimitée") : NkString::Format("%zu jours", static_cast<size_t>(jours));
	NkPrintln("état : fichier {}, rotation à {}{}:{}{}, conservation {}", sink.GetFilename().CStr(), heure < 10 ? "0" : "", heure,
		minute < 10 ? "0" : "", minute, duree.CStr());
}
// [/extrait]

// [extrait:reglages]
// Exemple 3 : un sink créé selon des réglages déjà lus (core::Config n'existe pas), avec validation de l'heure.
memory::NkSharedPtr<NkDailyFileSink> CreerSelonReglages(const NkString &chemin, int heure, int minute, usize jours) {
	if (heure < 0 || heure > 23) {
		heure = 0;
	}
	if (minute < 0 || minute > 59) {
		minute = 0;
	}
	return memory::NkMakeShared<NkDailyFileSink>(chemin, heure, minute, jours);
}
// [/extrait]

int main() {
	// [extrait:basique_usage]
	{
		Nettoyer("fd_app.log");
		NkLogger journal("Application");
		auto sink = ConfigurerQuotidien(journal);
		journal.Flush();
		NkPrintln("fichier courant : {}", NkFile::Exists("Build/DocExemples/fd_app.log") ? "oui" : "non");
		MontrerEtat(*sink);
	}
	// [/extrait]

	// [extrait:manuelle_usage]
	// Exemple 2 : rotation manuelle avant une opération critique. Le fragment cherchait le sink dans le logger par une
	// boucle vide : on garde le pointeur du sink.
	{
		Nettoyer("fd_manuel.log");
		NkLogger journal("Deploiement");
		journal.SetPattern("%v");
		auto sink = memory::NkMakeShared<NkDailyFileSink>("Build/DocExemples/fd_manuel.log", 0, 0, 3);
		journal.AddSink(sink);
		journal.Info("journal avant le déploiement");
		journal.Flush();
		NkPrintln("sauvegardes avant Rotate : {}", CompterSauvegardes("fd_manuel.log"));
		if (sink->Rotate()) {
			journal.Info("Logs rotated before deployment - old logs archived with date suffix");
		} else {
			journal.Warn("Failed to rotate logs before deployment");
		}
		journal.Flush();
		NkPrintln("sauvegardes après Rotate : {}", CompterSauvegardes("fd_manuel.log"));
		(void)sink->Rotate(); // un second Rotate le même jour : le nom daté existe déjà
		NkPrintln("sauvegardes après un second Rotate le même jour : {}", CompterSauvegardes("fd_manuel.log"));
	}
	// [/extrait]

	// [extrait:reglages_usage]
	{
		auto sink = CreerSelonReglages("Build/DocExemples/fd_reglage.log", 99, -5, 14);
		MontrerEtat(*sink);
		sink->SetRotationTime(3, 30);
		sink->SetMaxDays(0);
		MontrerEtat(*sink);
	}
	// [/extrait]

	// [extrait:verification_usage]
	// Exemple 5 : l'ouverture, une écriture et le fichier courant.
	{
		Nettoyer("fd_test.log");
		NkDailyFileSink sink("Build/DocExemples/fd_test.log", 0, 0, 3);
		NkPrintln("ouvert : {}", sink.IsOpen() ? "oui" : "non");
		sink.SetPattern("%v");
		NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "Test daily entry");
		sink.Log(message);
		sink.Flush();
		NkPrintln("fichier courant : {}, contient le message : {}", NkFile::Exists("Build/DocExemples/fd_test.log") ? "oui" : "non",
			NkFile::ReadAllText("Build/DocExemples/fd_test.log").Find("Test daily entry") != NkString::npos ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:maintenance_usage]
	// Exemple 6 : rotation à 4 h du matin, pendant la fenêtre de maintenance, avec deux semaines de sauvegardes.
	{
		Nettoyer("fd_nuit.log");
		NkLogger journal("Maintenance");
		auto sink = memory::NkMakeShared<NkDailyFileSink>("Build/DocExemples/fd_nuit.log", 4, 0, 14);
		journal.AddSink(sink);
		journal.SetPattern("%v");
		journal.Info("Daily rotation configured at 04:00 with 14-day retention");
		MontrerEtat(*sink);
	}
	// [/extrait]

	// Ménage final.
	Nettoyer("fd_app.log");
	Nettoyer("fd_manuel.log");
	Nettoyer("fd_reglage.log");
	Nettoyer("fd_test.log");
	Nettoyer("fd_nuit.log");
	return 0;
}
