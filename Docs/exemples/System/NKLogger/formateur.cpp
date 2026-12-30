/**
 * @file formateur.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLoggerFormatter, d'après les fragments de NkLoggerFormatter.h
 *        (a_compiler/NkLoggerFormatter.md) rendus compilables : motif par défaut, couleurs, motif JSON, message formaté avant
 *        le motif, motif changé à l'exécution, formateur dérivé, réutilisation.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formateur.attendu.
 *          Les messages ont un instant et un fil fixés à la main : l'heure réelle ne peut pas figurer dans une sortie comparée.
 *          Les motifs avec la date (%Y, %H...) sont lus à l'heure LOCALE : l'exemple ne les compare pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLogLevel.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un message à instant et fil fixés.
static NkLogMessage MessageFixe(NkLogLevel niveau, const char *texte, const char *logger) {
	NkLogMessage message(niveau, texte, "serveur.cpp", 42, "TraiterRequete", logger);
	message.timestamp = 1705329045123000000ULL; // en nanosecondes depuis 1970
	message.threadId = 12345;
	return message;
}

// [extrait:par_defaut]
// Exemple 1 : le motif par défaut. On affiche le motif et un message formaté avec un motif sans date.
void DemarrageDeLApplication() {
	NkLoggerFormatter fmt;
	NkPrintln("motif par défaut : {}", fmt.GetPattern().CStr());
	NkLogMessage msg = MessageFixe(NkLogLevel::NK_LogLevel_Info, "Application v2.1.0 started", "default");
	NkLoggerFormatter sansDate("[%L] [%n] [%t] -> %v");
	NkPrintln("{}", sansDate.Format(msg).CStr());
}
// [/extrait]

// [extrait:couleurs]
// Exemple 2 : %^ ouvre la couleur, %$ la ferme. Avec Format(msg, true) les codes ANSI entourent le niveau ; sans, le
// texte est le même sans codes. On compare les longueurs au lieu d'écrire les caractères d'échappement.
void ConfigurerCouleurs() {
	NkLoggerFormatter colore("[%^%L%$] %v");
	NkLogMessage info = MessageFixe(NkLogLevel::NK_LogLevel_Info, "Server listening on port 8080", "serveur");
	const NkString sans = colore.Format(info, false);
	const NkString avec = colore.Format(info, true);
	NkPrintln("sans couleur : {}", sans.CStr());
	NkPrintln("avec couleur : {} caractères de plus, commence par « [ » : {}", static_cast<nk_uint64>(avec.Length() - sans.Length()),
		avec.Length() > 0 && avec[0] == '[' ? "oui" : "non");
}
// [/extrait]

// [extrait:json]
// Exemple 3 : le motif JSON. Le fragment dérivait une classe de NkLogSink (n'existe pas : la base est NkISink) avec
// Emit et FileOutput (inexistants) ; l'exemple se contente de formater. Le champ « time » est à l'heure locale :
// on utilise donc le motif JSON sans la date pour la comparaison.
void FormaterEnJson() {
	NkPrintln("NK_JSON_PATTERN : {}", NkLoggerFormatter::NK_JSON_PATTERN);
	NkLoggerFormatter json(R"({"level":"%l","thread":%t,"logger":"%n","file":"%s","line":%#,"function":"%f","message":"%v"})");
	NkLogMessage msg = MessageFixe(NkLogLevel::NK_LogLevel_Info, "Connection established", "nkentseu.network");
	NkPrintln("{}", json.Format(msg, false).CStr());
}
// [/extrait]

// [extrait:message_formate]
// Exemple 4 : le motif ne résout pas {0} : on met en forme le message AVANT de créer le NkLogMessage. Le fragment
// appelait NkFormat avec {1:hex}, qui n'existe pas sous cette forme (voir la page NkLog) ; ici NkString::Format (printf).
void MessageMisEnFormeAvant() {
	const int codeErreur = 404;
	const char *ressource = "/api/users";
	NkString dynamique = NkString::Format("Resource %s not found (error 0x%X)", ressource, codeErreur);
	NkLogMessage msg(NkLogLevel::NK_LogLevel_Warn, dynamique, "HttpHandler");
	NkLoggerFormatter fmt("[%L] %v");
	NkPrintln("{}", fmt.Format(msg).CStr());
	NkLoggerFormatter litteral("[%L] {0} reste littéral : %v");
	NkPrintln("{}", litteral.Format(msg).CStr());
}
// [/extrait]

// [extrait:dynamique]
// Exemple 5 : changer le motif et la couleur pendant l'exécution. Le fragment lisait core::Config (inexistant) :
// les réglages sont des paramètres.
class JournalConfigurable {
	public:
		void Initialiser(const char *motif, bool couleurs) {
			mFormateur.SetPattern(motif);
			mCouleurs = couleurs;
		}
		NkString Journaliser(NkLogLevel niveau, const char *texte) {
			NkLogMessage msg(niveau, texte);
			return mFormateur.Format(msg, mCouleurs);
		}

	private:
		NkLoggerFormatter mFormateur{"[%L] %v"};
		bool mCouleurs = false;
};
// [/extrait]

// [extrait:derive]
// Exemple 6 : un formateur dérivé. FormatToken est PROTÉGÉE et NON virtuelle : le fragment la surchargeait avec
// « override », ce qui ne compile pas. L'exemple compose le préfixe d'application dans le message AVANT le formatage.
class FormateurDApplication : public NkLoggerFormatter {
	public:
		FormateurDApplication(const NkString &prefixe, const NkString &motif) : NkLoggerFormatter(motif), mPrefixe(prefixe) {}
		NkString FormatAvecPrefixe(const NkLogMessage &message) {
			NkLogMessage copie = message;
			NkString texte = "[";
			texte.Append(mPrefixe);
			texte.Append("] ");
			texte.Append(message.message);
			copie.message = texte;
			return Format(copie);
		}

	private:
		NkString mPrefixe;
};
// [/extrait]

int main() {
	// [extrait:par_defaut_usage]
	DemarrageDeLApplication();
	// [/extrait]

	// [extrait:couleurs_usage]
	ConfigurerCouleurs();
	// [/extrait]

	// [extrait:json_usage]
	FormaterEnJson();
	// [/extrait]

	// [extrait:message_formate_usage]
	MessageMisEnFormeAvant();
	// [/extrait]

	// [extrait:dynamique_usage]
	{
		JournalConfigurable journal;
		NkPrintln("{}", journal.Journaliser(NkLogLevel::NK_LogLevel_Error, "Database connection failed").CStr());
		journal.Initialiser("<%l> %v", false);
		NkPrintln("{}", journal.Journaliser(NkLogLevel::NK_LogLevel_Error, "Database connection failed").CStr());
	}
	// [/extrait]

	// [extrait:derive_usage]
	{
		FormateurDApplication fmt("MyApp", "[%L] %v");
		NkLogMessage msg(NkLogLevel::NK_LogLevel_Info, "Message original");
		NkPrintln("{}", fmt.FormatAvecPrefixe(msg).CStr());
	}
	// [/extrait]

	// [extrait:performance_usage]
	// Exemple 7 : un formateur créé une fois, un tampon de sortie réutilisé. Le fragment appelait ProcessLogOutput
	// (inexistante) ; l'exemple additionne les longueurs produites.
	{
		NkLoggerFormatter fmt("[%L] %v");
		NkString tampon;
		nk_uint64 total = 0;
		for (nk_int32 i = 0; i < 10000; ++i) {
			NkLogMessage msg(NkLogLevel::NK_LogLevel_Debug, NkString::Format("Iteration %d", i));
			tampon = fmt.Format(msg, false);
			total += static_cast<nk_uint64>(tampon.Length());
		}
		NkPrintln("10000 messages formatés, {} caractères au total", total);
	}
	// [/extrait]

	// [extrait:motifs_usage]
	// Les motifs prédéfinis.
	NkPrintln("NK_SIMPLE_PATTERN : {}", NkLoggerFormatter::NK_SIMPLE_PATTERN);
	NkPrintln("NK_SHORT_PATTERN : {}", NkLoggerFormatter::NK_SHORT_PATTERN);
	NkPrintln("NK_COLOR_PATTERN : {}", NkLoggerFormatter::NK_COLOR_PATTERN);
	NkPrintln("NK_DETAILED_PATTERN : {}", NkLoggerFormatter::NK_DETAILED_PATTERN);
	// [/extrait]
	return 0;
}
