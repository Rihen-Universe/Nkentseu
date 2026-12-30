/**
 * @file logger_global.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLog, le logger global, d'après les fragments de NkLog.h
 *        (a_compiler/NkLog.md) rendus compilables : initialisation et macro logger, API fluide, formatage positionnel,
 *        filtrage précoce, contexte par macro, configuration, capture des messages par un sink de test.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à logger_global.attendu.
 *          Le logger global a au départ une console et des fichiers : l'exemple les remplace par ses propres sinks pour une
 *          sortie stable. Le mot « logger » est une macro de NkLog.h : aucun identifiant de l'exemple ne porte ce nom.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkRegistry.h" // avant NkLog.h : la macro logger de NkLog.h renomme tout mot « logger » qui suit
#include "NKLogger/NkLog.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un sink de test qui garde les messages (la page citait NkMemorySink, qui n'existe pas).
class PuitDeCapture : public NkISink {
	public:
		PuitDeCapture() : mFormateur(memory::NkMakeUnique<NkLoggerFormatter>("%v")) {}
		void Log(const NkLogMessage &message) override {
			if (!ShouldLog(message.level)) {
				return;
			}
			mTextes.PushBack(message.message);
			mNiveaux.PushBack(message.level);
		}
		void Flush() override {}
		void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter> formateur) override { mFormateur = traits::NkMove(formateur); }
		void SetPattern(const NkString &motif) override { mFormateur->SetPattern(motif); }
		NkLoggerFormatter *GetFormatter() const override { return mFormateur.Get(); }
		NkString GetPattern() const override { return mFormateur->GetPattern(); }
		const NkVector<NkString> &Textes() const { return mTextes; }
		const NkVector<NkLogLevel> &Niveaux() const { return mNiveaux; }

	private:
		memory::NkUniquePtr<NkLoggerFormatter> mFormateur;
		NkVector<NkString> mTextes;
		NkVector<NkLogLevel> mNiveaux;
};

// [extrait:reseau]
// Exemple 2 : configuration temporaire par chaînage ; le nom reste jusqu'au prochain Named.
void TraiterRequeteReseau(const NkString &point, nk_int32 statut) {
	logger.Named("Network").Level(NkLogLevel::NK_LogLevel_Trace).Pattern("[%L] %n : %v").Trace("Request to {0} started", point);
	if (statut >= 400) {
		logger.Named("Network").Level(NkLogLevel::NK_LogLevel_Error).Error("Request failed: {0} returned {1}", point, statut);
	}
	logger.Info("Request processing completed"); // le niveau reste Error : ce message est filtré
}
// [/extrait]

// [extrait:contexte]
// Exemple 5 : un nom de logger par utilisateur. Le fragment écrivait "User:" + user (opérateur + sur des littéraux et
// NkString) et une macro à arguments variables ; ici une fonction suffit.
void ActionUtilisateur(const NkString &utilisateur, const NkString &action) {
	NkString nom("User:");
	nom.Append(utilisateur);
	logger.Named(nom).Info("[User:{0}] Performed action: {1}", utilisateur, action);
}
// [/extrait]

int main() {
	// [extrait:preparation]
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	console->SetUseStderrForErrors(false);
	NkLog::Instance().ClearSinks();
	NkLog::Instance().AddSink(console);
	// [/extrait]

	// [extrait:basique]
	// Exemple 1 : initialisation, puis la macro logger (elle ajoute fichier, ligne et fonction).
	NkLog::Initialize("MyApp", "[%L] %n : %v", NkLogLevel::NK_LogLevel_Debug);
	logger.Info("Application started v{0}.{1}", 2, 5);
	logger.Debug("Config loaded from {0}", "config.ini");
	logger.Warn("Deprecated API used in module {0}", "audio");
	// [/extrait]

	// [extrait:reseau_usage]
	TraiterRequeteReseau("/api/v1/users", 503);
	NkLog::Initialize("MyApp", "[%L] %n : %v", NkLogLevel::NK_LogLevel_Debug); // retour à la configuration de départ
	logger.Named("MyApp");
	// [/extrait]

	// [extrait:format]
	// Exemple 3 : formatage positionnel. Les propriétés réellement reconnues sont à lire dans la sortie.
	logger.Info("Metrics for {0}: CPU={1:.1}%, RAM={2:w=10} bytes", "hote-1", 37.456f, static_cast<nk_uint64>(123456));
	logger.Debug("Payload: {{\"host\": \"{0}\", \"cpu\": {1:.2}}}", "hote-1", 37.456f);
	logger.Debug("Flags: {0:bin}, Priority: {1:w=2}, Tag: {2:upper}", 5, 3, "abc");
	logger.Debug("Memory map: stack=0x{0:hex16}", static_cast<nk_uint64>(0x7FFE1234));
	// [/extrait]

	// [extrait:filtrage]
	// Exemple 4 : filtrage précoce avant un calcul coûteux.
	nk_int32 calculs = 0;
	NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Info);
	if (logger.ShouldLog(NkLogLevel::NK_LogLevel_Trace)) {
		++calculs; // inutile : Trace est filtré
	}
	logger.Debug("ce message est ignoré, le seuil est Info");
	NkPrintln("calcul coûteux exécuté : {} fois", calculs);
	NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Debug);
	// [/extrait]

	// [extrait:contexte_usage]
	ActionUtilisateur("alice", "export");
	logger.Named("MyApp");
	// [/extrait]

	// [extrait:configuration]
	// Exemple 6 : le fragment lisait core::Config::GetSection (inexistant) ; l'exemple applique des valeurs déjà lues.
	const NkLogLevel niveauLu = NkStringToLogLevel("warning");
	NkLog::Initialize("Service", "[%L] %n : %v", niveauLu);
	logger.Warn("Logging configuration applied: name={0}, level={1}", NkLog::Instance().GetName().CStr(), NkLogLevelToString(NkLog::Instance().GetLevel()));
	// [/extrait]

	// [extrait:test]
	// Exemple 7 : capture des messages par un sink de test.
	{
		auto capture = memory::NkMakeShared<PuitDeCapture>();
		NkLog::Instance().AddSink(capture);
		NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Info);
		logger.Info("Test message with {0}", 42);
		NkPrintln("capturés : {}, texte : {}, niveau Info : {}", static_cast<nk_uint64>(capture->Textes().Size()),
			capture->Textes().Size() > 0 ? capture->Textes()[0].CStr() : "(aucun)",
			capture->Niveaux().Size() > 0 && capture->Niveaux()[0] == NkLogLevel::NK_LogLevel_Info ? "oui" : "non");
		NkLog::Instance().ClearSinks();
	}
	NkLog::Shutdown();
	// [/extrait]
	return 0;
}
