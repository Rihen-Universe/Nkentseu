/**
 * @file sink_perso.cpp
 * @brief Exemple de la documentation (NKLogger) : NkISink, d'après les fragments de NkSink.h (a_compiler/NkSink.md) rendus
 *        compilables : un sink console, un sink fichier, un sink mémoire, la création selon un réglage, un filtre avancé, un
 *        décorateur à préfixe. Chaque sink dérive de NkISink et implémente ses six fonctions virtuelles pures.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à sink_perso.attendu.
 *          Pas de FILE*, fopen, fprintf ni stderr (bibliothèque standard) : la console passe par NkPrintln, le fichier par NkFile.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/NkSink.h"
#include "NKLogger/NkLoggerFormatter.h"
#include "NKFileSystem/NkFile.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:console]
// Exemple 1 : un sink console minimal. Les six fonctions de NkISink à implémenter : Log, Flush, SetFormatter,
// SetPattern, GetFormatter, GetPattern. Le fragment écrivait sur stderr par fprintf et rendait mFormatter.get() (la
// classe NkUniquePtr de NKMemory a Get() et non get()) ; ici NkPrintln, et memory::NkMakeUnique (non MakeUnique).
class SinkConsole : public NkISink {
	public:
		SinkConsole() {
			SetName("console");
			SetLevel(NkLogLevel::NK_LogLevel_Info); // défaut : info et plus grave
		}
		void Log(const NkLogMessage &message) override {
			if (!ShouldLog(message.level)) {
				return;
			}
			NkString sortie;
			if (NkLoggerFormatter *formatter = GetFormatter()) {
				sortie = formatter->Format(message, false); // sans couleur : sortie stable
			} else {
				sortie = message.message; // repli minimal
			}
			NkPrintln("{}", sortie.CStr());
		}
		void Flush() override {}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override { mFormatter = traits::NkMove(formatter); }
		void SetPattern(const NkString &pattern) override { mFormatter = memory::NkMakeUnique<NkLoggerFormatter>(pattern); }
		NkLoggerFormatter *GetFormatter() const override { return mFormatter.Get(); }
		NkString GetPattern() const override { return mFormatter ? mFormatter->GetPattern() : NkString(); }

	private:
		memory::NkUniquePtr<NkLoggerFormatter> mFormatter;
};
// [/extrait]

// [extrait:fichier]
// Exemple 2 : un sink fichier protégé par un mutex. Le fragment utilisait fopen/fwrite/fflush/_commit : NkFile ajoute
// le texte à la fin du fichier à chaque message (ouverture et fermeture incluses), ce qui est plus lent mais sûr.
class SinkFichier : public NkISink {
	public:
		explicit SinkFichier(const NkString &chemin) : mChemin(chemin), mFormatter(memory::NkMakeUnique<NkLoggerFormatter>("%v")) {
			SetName(chemin);
			SetLevel(NkLogLevel::NK_LogLevel_Trace); // tout journaliser par défaut
			NkFile::Delete(chemin.CStr());
		}
		void Log(const NkLogMessage &message) override {
			if (!IsEnabled() || !ShouldLog(message.level)) {
				return;
			}
			threading::NkScopedLock verrou(mVerrou);
			NkString sortie = mFormatter ? mFormatter->Format(message, false) : message.message;
			sortie.Append("\n");
			if (!NkFile::AppendAllText(mChemin.CStr(), sortie.CStr())) {
				SetEnabled(false); // erreur d'écriture : désactiver le sink pour ne pas répéter l'erreur
			}
		}
		void Flush() override {} // chaque message est déjà écrit
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override { mFormatter = traits::NkMove(formatter); }
		void SetPattern(const NkString &pattern) override { mFormatter = memory::NkMakeUnique<NkLoggerFormatter>(pattern); }
		NkLoggerFormatter *GetFormatter() const override { return mFormatter.Get(); }
		NkString GetPattern() const override { return mFormatter ? mFormatter->GetPattern() : NkString(); }

	private:
		NkString mChemin;
		memory::NkUniquePtr<NkLoggerFormatter> mFormatter;
		mutable threading::NkMutex mVerrou;
};
// [/extrait]

// [extrait:memoire]
// Exemple 3 : un sink qui garde les messages, pour les tests. Les six fonctions virtuelles pures doivent TOUTES être
// implémentées : le fragment les laissait en « ... » (la classe aurait été abstraite et inutilisable).
class SinkMemoire : public NkISink {
	public:
		void Log(const NkLogMessage &message) override {
			if (!ShouldLog(message.level)) {
				return;
			}
			mMessages.PushBack(message);
		}
		void Flush() override {}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override { mFormatter = traits::NkMove(formatter); }
		void SetPattern(const NkString &pattern) override { mFormatter = memory::NkMakeUnique<NkLoggerFormatter>(pattern); }
		NkLoggerFormatter *GetFormatter() const override { return mFormatter.Get(); }
		NkString GetPattern() const override { return mFormatter ? mFormatter->GetPattern() : NkString(); }
		const NkVector<NkLogMessage> &Messages() const { return mMessages; }
		void Vider() { mMessages.Clear(); }

	private:
		NkVector<NkLogMessage> mMessages;
		memory::NkUniquePtr<NkLoggerFormatter> mFormatter;
};
// [/extrait]

// [extrait:reglage]
// Exemple 4 : un sink selon un réglage déjà lu (core::Config n'existe pas) ; un type inconnu donne la console.
NkSinkPtr CreerSinkSelonReglage(const NkString &type, const char *niveau, const char *motif) {
	if (type == "file") {
		auto sink = memory::NkMakeShared<SinkFichier>("Build/DocExemples/sp_reglage.log");
		sink->SetLevel(NkStringToLogLevel(niveau));
		sink->SetPattern(motif);
		return sink;
	}
	auto sink = memory::NkMakeShared<SinkConsole>();
	sink->SetLevel(NkStringToLogLevel(niveau));
	sink->SetPattern(motif);
	return sink;
}
// [/extrait]

// [extrait:filtre]
// Exemple 5 : un filtre qui regarde aussi le nom du logger et un mot-clé. Attention : déclarer ShouldLog avec d'autres
// paramètres CACHE ShouldLog(NkLogLevel) de la base : l'exemple donne un autre nom au pré-filtre. Le fragment comparait
// level < mLevel (valable : mLevel est protégé) et message.Contains(NkString), qui est ambigu
// (conversion vers NkStringView) : l'exemple passe par Find(const char *).
class SinkFiltre : public SinkMemoire {
	public:
		bool PasseLePrefiltre(NkLogLevel niveau, const NkString &nomDuLogger) const {
			if (!IsEnabled() || niveau < mLevel) {
				return false;
			}
			if (!mPrefixeLogger.Empty() && !nomDuLogger.StartsWith(mPrefixeLogger.CStr())) {
				return false;
			}
			return true;
		}
		void Log(const NkLogMessage &message) override {
			if (!PasseLePrefiltre(message.level, message.loggerName)) {
				return;
			}
			if (!mMotCle.Empty() && message.message.Find(mMotCle.CStr()) == NkString::npos) {
				return;
			}
			SinkMemoire::Log(message);
		}
		void FixerPrefixeLogger(const NkString &prefixe) { mPrefixeLogger = prefixe; }
		void FixerMotCle(const NkString &motCle) { mMotCle = motCle; }

	private:
		NkString mPrefixeLogger;
		NkString mMotCle;
};
// [/extrait]

// [extrait:decorateur]
// Exemple 6 : un décorateur qui ajoute un préfixe à tous les messages, puis délègue au sink interne. Les six fonctions
// virtuelles sont déléguées (le fragment en oubliait).
class SinkAPrefixe : public NkISink {
	public:
		SinkAPrefixe(NkSinkPtr interne, const NkString &prefixe) : mInterne(interne), mPrefixe(prefixe) {}
		void Log(const NkLogMessage &message) override {
			if (!mInterne || !mInterne->ShouldLog(message.level)) {
				return;
			}
			NkLogMessage prefixe = message;
			NkString texte = mPrefixe;
			texte.Append(message.message);
			prefixe.message = texte;
			mInterne->Log(prefixe);
		}
		void Flush() override {
			if (mInterne) {
				mInterne->Flush();
			}
		}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formatter) override {
			if (mInterne) {
				mInterne->SetFormatter(traits::NkMove(formatter));
			}
		}
		void SetPattern(const NkString &pattern) override {
			if (mInterne) {
				mInterne->SetPattern(pattern);
			}
		}
		NkLoggerFormatter *GetFormatter() const override { return mInterne ? mInterne->GetFormatter() : nullptr; }
		NkString GetPattern() const override { return mInterne ? mInterne->GetPattern() : NkString(); }

	private:
		NkSinkPtr mInterne;
		NkString mPrefixe;
};
// [/extrait]

int main() {
	// [extrait:console_usage]
	{
		NkLogger journal("Console");
		auto sink = memory::NkMakeShared<SinkConsole>();
		sink->SetPattern("[%L] %v");
		journal.SetPattern("[%L] %v");
		journal.AddSink(sink);
		journal.Info("message d'information");
		journal.Debug("message de débogage, ignoré par le niveau Info du sink");
		journal.Error("message d'erreur");
		NkPrintln("nom du sink : {}, niveau : {}", sink->GetName().CStr(), NkLogLevelToString(sink->GetLevel()));
	}
	// [/extrait]

	// [extrait:fichier_usage]
	{
		NkLogger journal("Fichier");
		auto sink = memory::NkMakeShared<SinkFichier>("Build/DocExemples/sp_fichier.log");
		journal.SetPattern("[%L] %v");
		journal.AddSink(sink);
		journal.Info("première ligne");
		journal.Warn("deuxième ligne");
		journal.Flush();
		NkPrintln("{}", NkFile::ReadAllText("Build/DocExemples/sp_fichier.log").CStr());
		NkFile::Delete("Build/DocExemples/sp_fichier.log");
	}
	// [/extrait]

	// [extrait:memoire_usage]
	{
		NkLogger journal("Test");
		auto sink = memory::NkMakeShared<SinkMemoire>();
		journal.AddSink(sink);
		journal.Info("Test message");
		const NkVector<NkLogMessage> &messages = sink->Messages();
		NkPrintln("messages capturés : {}, premier : {}, niveau Info : {}", static_cast<nk_uint64>(messages.Size()),
			messages.Size() > 0 ? messages[0].message.CStr() : "(aucun)", messages.Size() > 0 && messages[0].level == NkLogLevel::NK_LogLevel_Info ? "oui" : "non");
		sink->Vider();
		NkPrintln("après Vider : {}", static_cast<nk_uint64>(sink->Messages().Size()));
	}
	// [/extrait]

	// [extrait:reglage_usage]
	{
		NkSinkPtr console = CreerSinkSelonReglage("console", "warn", "[%L] %v");
		NkSinkPtr fichier = CreerSinkSelonReglage("file", "trace", "%v");
		NkSinkPtr inconnu = CreerSinkSelonReglage("autre", "info", "%v");
		NkPrintln("console : niveau {}, motif {} ; fichier : niveau {}, motif {} ; inconnu : niveau {}", NkLogLevelToString(console->GetLevel()),
			console->GetPattern().CStr(), NkLogLevelToString(fichier->GetLevel()), fichier->GetPattern().CStr(), NkLogLevelToString(inconnu->GetLevel()));
		NkFile::Delete("Build/DocExemples/sp_reglage.log");
	}
	// [/extrait]

	// [extrait:filtre_usage]
	{
		NkLogger reseau("nkentseu.network.http");
		NkLogger audio("nkentseu.audio");
		auto sink = memory::NkMakeShared<SinkFiltre>();
		sink->FixerPrefixeLogger("nkentseu.network");
		sink->FixerMotCle("timeout");
		reseau.AddSink(sink);
		audio.AddSink(sink);
		reseau.Info("timeout sur le serveur");
		reseau.Info("tout va bien");
		audio.Info("timeout du périphérique");
		NkPrintln("messages retenus : {}", static_cast<nk_uint64>(sink->Messages().Size()));
		if (sink->Messages().Size() > 0) {
			NkPrintln("  {}", sink->Messages()[0].message.CStr());
		}
	}
	// [/extrait]

	// [extrait:decorateur_usage]
	{
		NkLogger journal("Decore");
		auto base = memory::NkMakeShared<SinkConsole>();
		auto prefixe = memory::NkMakeShared<SinkAPrefixe>(base, "[MYAPP] ");
		journal.SetPattern("[%L] %v");
		journal.AddSink(prefixe);
		journal.Info("message décoré");
		NkPrintln("motif lu par le décorateur : {}", prefixe->GetPattern().CStr());
	}
	// [/extrait]
	return 0;
}
