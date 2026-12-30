/**
 * @file fichier_journal.cpp
 * @brief Exemple de la documentation (NKLogger) : NkFileSink, d'après les fragments de Sinks/NkFileSink.h
 *        (a_compiler/NkFileSink.md) rendus compilables : un fichier de journal, rotation par taille et par jour par
 *        héritage, ouverture et fermeture manuelles, réglages, vérification de l'écriture.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichier_journal.attendu.
 *          Les fichiers vont dans Build/DocExemples/ ; NkFile (NKFileSystem) les lit, les déplace et les supprime.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:basique]
// Exemple 1 : un sink fichier en ajout (défaut), un niveau et un motif.
memory::NkSharedPtr<NkFileSink> ConfigurerFichier(NkLogger &journal) {
	auto fileSink = memory::NkMakeShared<NkFileSink>("Build/DocExemples/fj_app.log", true); // true : repartir d'un fichier vide
	fileSink->SetLevel(NkLogLevel::NK_LogLevel_Info); // filtrage par niveau
	fileSink->SetPattern("[%L] %v");
	journal.SetPattern("[%L] %v"); // le motif du logger s'impose au sink (voir la page NkConsoleSink)
	journal.AddSink(fileSink);
	if (fileSink->IsOpen()) {
		journal.Info("File logging enabled: {0}", fileSink->GetFilename().CStr());
	}
	return fileSink;
}
// [/extrait]

// [extrait:taille]
// Exemple 2 : rotation par taille, par héritage. Le fragment appelait GetFileSize() dans CheckRotation : GetFileSize
// prend le mutex du sink, déjà tenu par Log() qui appelle CheckRotation (mutex non récursif : interblocage) ; il lisait
// aussi mFilename, qui est PRIVÉ, NkFileRename/NkFileExists/NkFileDelete, qui n'existent pas, et NkString::Format avec des
// accolades « {0} » : Format est de style printf (« %d »). L'exemple interroge le
// système de fichiers par NkFile avec GetFilenameUnlocked(), la méthode prévue pour ce cas.
class SizeRotatingFileSink : public NkFileSink {
	public:
		SizeRotatingFileSink(const NkString &chemin, usize tailleMax) : NkFileSink(chemin, true), mTailleMax(tailleMax) {}
		nk_int32 Rotations() const { return mRotations; }

	protected:
		void CheckRotation() override {
			const NkString nom = GetFilenameUnlocked();
			if (static_cast<usize>(NkFile::GetFileSize(nom.CStr())) >= mTailleMax) {
				CloseUnlocked();
				DecalerLesSauvegardes(nom);
				(void)OpenUnlocked();
				++mRotations;
			}
		}

	private:
		static NkString NomSauvegarde(const NkString &nom, nk_int32 numero) {
			NkString resultat = nom;
			resultat.Append(".");
			resultat.Append(NkString::Format("%d", numero));
			return resultat;
		}
		static void DecalerLesSauvegardes(const NkString &nom) {
			const nk_int32 gardes = 3;
			NkFile::Delete(NomSauvegarde(nom, gardes).CStr()); // le plus ancien disparaît
			for (nk_int32 i = gardes - 1; i >= 1; --i) {
				const NkString ancien = NomSauvegarde(nom, i);
				if (NkFile::Exists(ancien.CStr())) {
					NkFile::Move(ancien.CStr(), NomSauvegarde(nom, i + 1).CStr());
				}
			}
			if (NkFile::Exists(nom.CStr())) {
				NkFile::Move(nom.CStr(), NomSauvegarde(nom, 1).CStr()); // le courant devient .1
			}
		}
		usize mTailleMax;
		nk_int32 mRotations = 0;
};
// [/extrait]

// [extrait:jour]
// Exemple 3 : un fichier par jour. NkDateTime (« hypothétique » dans la page) n'existe pas : le jour est un numéro
// que l'appelant fait avancer, ce qui rend l'exemple déterministe. Le fragment modifiait mFilename par const_cast,
// membre PRIVÉ : le nom ne peut pas changer dans un NkFileSink existant, la rotation du jour est donc faite en
// fermant ce sink et en en créant un autre (voir l'usage).
NkString NomDuJour(const NkString &base, nk_int32 jour) {
	NkString nom = base;
	nom.Append(NkString::Format("-jour%d.log", jour));
	return nom;
}
// [/extrait]

int main() {
	NkFile::Delete("Build/DocExemples/fj_app.log");

	// [extrait:basique_usage]
	{
		NkLogger journal("Application");
		journal.SetLevel(NkLogLevel::NK_LogLevel_Trace);
		auto fichier = ConfigurerFichier(journal);
		journal.Info("premier message");
		journal.Debug("ce message est filtré par le niveau du sink");
		journal.Error("une erreur");
		journal.Flush();
		NkPrintln("{}", NkFile::ReadAllText("Build/DocExemples/fj_app.log").CStr());
		NkPrintln("ouvert : {}, taille : {} octets", fichier->IsOpen() ? "oui" : "non", static_cast<nk_uint64>(fichier->GetFileSize()));
	}
	// [/extrait]

	// [extrait:taille_usage]
	{
		NkFile::Delete("Build/DocExemples/fj_taille.log");
		NkFile::Delete("Build/DocExemples/fj_taille.log.1");
		NkFile::Delete("Build/DocExemples/fj_taille.log.2");
		NkFile::Delete("Build/DocExemples/fj_taille.log.3");
		auto tournant = memory::NkMakeShared<SizeRotatingFileSink>("Build/DocExemples/fj_taille.log", 60);
		NkLogger journal("Tournant");
		journal.SetPattern("%v");
		journal.AddSink(tournant);
		for (nk_int32 i = 1; i <= 12; ++i) {
			journal.Info("message numéro {0}", i);
		}
		journal.Flush();
		NkPrintln("rotations : {}", tournant->Rotations());
		NkPrintln("fj_taille.log : {}, .1 : {}, .2 : {}, .3 : {}", NkFile::Exists("Build/DocExemples/fj_taille.log") ? "existe" : "absent",
			NkFile::Exists("Build/DocExemples/fj_taille.log.1") ? "existe" : "absent", NkFile::Exists("Build/DocExemples/fj_taille.log.2") ? "existe" : "absent",
			NkFile::Exists("Build/DocExemples/fj_taille.log.3") ? "existe" : "absent");
	}
	// [/extrait]

	// [extrait:jour_usage]
	{
		NkFile::Delete("Build/DocExemples/fj_quotidien-jour1.log");
		NkFile::Delete("Build/DocExemples/fj_quotidien-jour2.log");
		NkLogger journal("Quotidien");
		journal.SetPattern("%v");
		nk_int32 jour = 1;
		auto fichier = memory::NkMakeShared<NkFileSink>(NomDuJour("Build/DocExemples/fj_quotidien", jour), true);
		journal.AddSink(fichier);
		journal.Info("message du premier jour");
		++jour; // un nouveau jour : on remplace le sink
		journal.ClearSinks();
		fichier = memory::NkMakeShared<NkFileSink>(NomDuJour("Build/DocExemples/fj_quotidien", jour), true);
		journal.AddSink(fichier);
		journal.Info("message du deuxième jour");
		journal.Flush();
		NkPrintln("jour 1 : {}", NkFile::ReadAllText("Build/DocExemples/fj_quotidien-jour1.log").CStr());
		NkPrintln("jour 2 : {}", NkFile::ReadAllText("Build/DocExemples/fj_quotidien-jour2.log").CStr());
	}
	// [/extrait]

	// [extrait:maintenance_usage]
	// Exemple 4 : fermer le fichier pour une opération de maintenance, puis le rouvrir. GetFileSink(logger) et
	// dynamic_cast du fragment sont inutiles : on garde le sink. Un Log() sur un sink fermé le rouvre tout seul.
	{
		NkLogger journal("Maintenance");
		journal.SetPattern("%v");
		// Constructeur en ajout (défaut) : avec « true » (troncature), Open() après Close() VIDERAIT le fichier
		// de nouveau (mesuré : « avant la maintenance » disparaissait).
		NkFile::Delete("Build/DocExemples/fj_maintenance.log");
		auto fichier = memory::NkMakeShared<NkFileSink>("Build/DocExemples/fj_maintenance.log");
		journal.AddSink(fichier);
		journal.Info("avant la maintenance");
		if (fichier->IsOpen()) {
			fichier->Close(); // pause du journal fichier
			NkPrintln("fermé : ouvert = {}", fichier->IsOpen() ? "oui" : "non");
			// ... compression, archivage du fichier par un autre outil ...
			if (fichier->Open()) {
				journal.Info("Logging resumed after maintenance");
			} else {
				journal.Error("Failed to reopen log file after maintenance");
			}
		}
		journal.Flush();
		NkPrintln("{}", NkFile::ReadAllText("Build/DocExemples/fj_maintenance.log").CStr());
	}
	// [/extrait]

	// [extrait:reglages_usage]
	// Exemple 5 : un sink configuré par des réglages déjà lus (core::Config n'existe pas).
	{
		const NkString chemin = "Build/DocExemples/fj_reglage.log";
		const bool tronquer = true;
		auto sink = memory::NkMakeShared<NkFileSink>(chemin, tronquer);
		sink->SetPattern("[%L] %v");
		sink->SetLevel(NkLogLevel::NK_LogLevel_Warn);
		NkPrintln("sink réglé : fichier {}, motif {}, niveau {}", sink->GetFilename().CStr(), sink->GetPattern().CStr(), NkLogLevelToString(sink->GetLevel()));
	}
	// [/extrait]

	// [extrait:verification_usage]
	// Exemple 6 : l'écriture se vérifie en relisant le fichier (test gtest du fragment).
	{
		const NkString chemin = "Build/DocExemples/fj_ecriture.log";
		{
			NkFileSink sink(chemin, true);
			NkPrintln("ouvert : {}", sink.IsOpen() ? "oui" : "non");
			NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "Test message", "test.cpp", 42, "TestFunction");
			sink.SetPattern("%v");
			sink.Log(message);
			sink.Flush();
		}
		const NkString contenu = NkFile::ReadAllText(chemin.CStr());
		NkPrintln("le fichier existe : {}, contient le message : {}", NkFile::Exists(chemin.CStr()) ? "oui" : "non",
			contenu.Find("Test message") != NkString::npos ? "oui" : "non");
		NkFile::Delete(chemin.CStr());
		NkPrintln("après suppression : {}", NkFile::Exists(chemin.CStr()) ? "existe" : "absent");
	}
	// [/extrait]
	return 0;
}
