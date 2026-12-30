/**
 * @file fichier_tournant.cpp
 * @brief Exemple de la documentation (NKLogger) : NkRotatingFileSink, d'après les fragments de Sinks/NkRotatingFileSink.h
 *        (a_compiler/NkRotatingFileSink.md) rendus compilables : rotation par taille, rotation manuelle, réglages, état de la
 *        rotation, déclenchement de la rotation, sink dérivé qui compte les messages.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichier_tournant.attendu.
 *          Les fichiers vont dans Build/DocExemples/ ; NkFile (NKFileSystem) les interroge et les supprime.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkRotatingFileSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Petite aide : efface le fichier courant et ses sauvegardes (.0 à .4) pour repartir de zéro.
static void Nettoyer(const NkString &chemin) {
	NkFile::Delete(chemin.CStr());
	for (nk_int32 i = 0; i < 5; ++i) {
		NkString sauvegarde = chemin;
		sauvegarde.Append(NkString::Format(".%d", i));
		NkFile::Delete(sauvegarde.CStr());
	}
}

// Petite aide : dit quelles sauvegardes existent.
static void MontrerFichiers(const NkString &chemin) {
	NkString ligne = NkFile::Exists(chemin.CStr()) ? "courant oui" : "courant non";
	for (nk_int32 i = 0; i < 4; ++i) {
		NkString sauvegarde = chemin;
		sauvegarde.Append(NkString::Format(".%d", i));
		ligne.Append(NkFile::Exists(sauvegarde.CStr()) ? NkString::Format(", .%d oui", i) : NkString::Format(", .%d non", i));
	}
	NkPrintln("  {}", ligne.CStr());
}

// [extrait:basique]
// Exemple 1 : rotation par taille, avec un historique. Le fragment donnait 100 Mo et 10 fichiers ; l'exemple réduit la
// taille à quelques octets pour que la rotation ait lieu. Un sauvegarde a l'indice 0 : .0 est la plus récente.
memory::NkSharedPtr<NkRotatingFileSink> ConfigurerRotation(NkLogger &journal, const NkString &chemin, usize tailleMax, usize fichiers) {
	auto rotatingSink = memory::NkMakeShared<NkRotatingFileSink>(chemin, tailleMax, fichiers);
	rotatingSink->SetLevel(NkLogLevel::NK_LogLevel_Info);
	rotatingSink->SetPattern("%v");
	journal.SetPattern("%v"); // le motif du logger s'impose au sink (voir la page NkConsoleSink)
	journal.AddSink(rotatingSink);
	return rotatingSink;
}
// [/extrait]

// [extrait:etat]
// Exemple 4 : l'état d'une rotation. Pas de calcul de pourcentage à virgule dans un format {3:.1} : le format de NkLog
// compte des chiffres significatifs (voir la page NkLog) ; l'exemple calcule des entiers.
void MontrerEtat(const NkRotatingFileSink &sink) {
	const usize maxSize = sink.GetMaxSize();
	const usize maxFiles = sink.GetMaxFiles();
	const usize currentSize = sink.GetFileSize();
	const usize pourcent = maxSize > 0 ? (100 * currentSize) / maxSize : 0;
	NkPrintln("état : fichier {}, {} octets sur {} ({} %), historique {} fichiers, espace maximal {} octets", sink.GetFilename().CStr(),
		static_cast<nk_uint64>(currentSize), static_cast<nk_uint64>(maxSize), static_cast<nk_uint64>(pourcent), static_cast<nk_uint64>(maxFiles),
		static_cast<nk_uint64>(maxSize * maxFiles));
}
// [/extrait]

// [extrait:compteur]
// Exemple 6 : un sink dérivé. Le fragment « optimisait » en recopiant une estimation dans mCurrentSize et en appelant
// CheckRotation(), qui n'existent pas (CheckRotation est privée dans NkRotatingFileSink) ; Log() est bien virtuelle,
// donc on peut compter les messages avant de laisser le sink parent écrire et tourner.
class SinkTournantCompteur : public NkRotatingFileSink {
	public:
		SinkTournantCompteur(const NkString &chemin, usize tailleMax, usize fichiers) : NkRotatingFileSink(chemin, tailleMax, fichiers) {}
		void Log(const NkLogMessage &message) override {
			++mMessages;
			NkRotatingFileSink::Log(message);
		}
		nk_int32 Messages() const { return mMessages; }

	private:
		nk_int32 mMessages = 0;
};
// [/extrait]

int main() {
	// [extrait:basique_usage]
	{
		const NkString chemin = "Build/DocExemples/ft_app.log";
		Nettoyer(chemin);
		NkLogger journal("Application");
		auto sink = ConfigurerRotation(journal, chemin, 120, 3);
		for (nk_int32 i = 1; i <= 20; ++i) {
			journal.Info("message numéro {0} du journal tournant", i);
		}
		journal.Flush();
		NkPrintln("après 20 messages :");
		MontrerFichiers(chemin);
		NkPrintln("taille maximale {} octets, fichiers gardés {}", static_cast<nk_uint64>(sink->GetMaxSize()), static_cast<nk_uint64>(sink->GetMaxFiles()));
	}
	// [/extrait]

	// [extrait:manuelle_usage]
	// Exemple 2 : rotation manuelle avant une opération critique. Le fragment cherchait le sink dans le logger
	// (« suppose un accès direct ») : le plus simple est de garder le pointeur du sink.
	{
		const NkString chemin = "Build/DocExemples/ft_manuel.log";
		Nettoyer(chemin);
		NkLogger journal("Deploiement");
		journal.SetPattern("%v");
		auto sink = memory::NkMakeShared<NkRotatingFileSink>(chemin, 1024 * 1024, 4);
		journal.AddSink(sink);
		journal.Info("journal avant le déploiement");
		journal.Flush();
		NkPrintln("avant Rotate :");
		MontrerFichiers(chemin);
		if (sink->Rotate()) {
			journal.Info("Logs rotated before deployment - old logs archived");
		} else {
			journal.Warn("Failed to rotate logs before deployment");
		}
		journal.Flush();
		NkPrintln("après Rotate :");
		MontrerFichiers(chemin);
	}
	// [/extrait]

	// [extrait:reglages_usage]
	// Exemple 3 : un sink configuré par des réglages déjà lus (core::Config n'existe pas) ; les réglages peuvent
	// aussi changer ensuite : SetMaxSize et SetMaxFiles.
	{
		const NkString chemin = "Build/DocExemples/ft_reglage.log";
		Nettoyer(chemin);
		auto sink = memory::NkMakeShared<NkRotatingFileSink>(chemin, 50 * 1024 * 1024, 5);
		sink->SetPattern("[%L] %v");
		sink->SetLevel(NkLogLevel::NK_LogLevel_Warn);
		NkPrintln("réglé : {} octets, {} fichiers, niveau {}", static_cast<nk_uint64>(sink->GetMaxSize()), static_cast<nk_uint64>(sink->GetMaxFiles()),
			NkLogLevelToString(sink->GetLevel()));
		sink->SetMaxSize(2048);
		sink->SetMaxFiles(2);
		NkPrintln("modifié : {} octets, {} fichiers", static_cast<nk_uint64>(sink->GetMaxSize()), static_cast<nk_uint64>(sink->GetMaxFiles()));
	}
	// [/extrait]

	// [extrait:etat_usage]
	{
		const NkString chemin = "Build/DocExemples/ft_etat.log";
		Nettoyer(chemin);
		NkLogger journal("Etat");
		auto sink = ConfigurerRotation(journal, chemin, 1000, 5);
		journal.Info("un message pour que le fichier ne soit pas vide");
		journal.Flush();
		MontrerEtat(*sink);
	}
	// [/extrait]

	// [extrait:verification_usage]
	// Exemple 5 : déclencher la rotation en écrivant des messages de 200 caractères pour une limite de 1 Ko.
	{
		const NkString chemin = "Build/DocExemples/ft_test.log";
		Nettoyer(chemin);
		NkRotatingFileSink sink(chemin, 1024, 3);
		NkPrintln("ouvert : {}", sink.IsOpen() ? "oui" : "non");
		sink.SetPattern("%v");
		NkString texte;
		for (nk_int32 i = 0; i < 200; ++i) {
			texte.Append("X");
		}
		NkLogMessage message(NkLogLevel::NK_LogLevel_Info, texte);
		for (nk_int32 i = 0; i < 10; ++i) {
			sink.Log(message);
		}
		sink.Flush();
		NkPrintln("après 10 messages de 200 caractères pour 1024 octets :");
		MontrerFichiers(chemin);
	}
	// [/extrait]

	// [extrait:compteur_usage]
	{
		const NkString chemin = "Build/DocExemples/ft_compteur.log";
		Nettoyer(chemin);
		NkLogger journal("Compteur");
		journal.SetPattern("%v");
		auto sink = memory::NkMakeShared<SinkTournantCompteur>(chemin, 100, 2);
		journal.AddSink(sink);
		for (nk_int32 i = 0; i < 7; ++i) {
			journal.Info("message {0}", i);
		}
		NkPrintln("messages comptés par le sink dérivé : {}", sink->Messages());
	}
	// [/extrait]

	Nettoyer("Build/DocExemples/ft_app.log"); // ménage final
	return 0;
}
