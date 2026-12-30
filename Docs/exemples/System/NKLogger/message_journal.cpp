/**
 * @file message_journal.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLogMessage, d'après les fragments de NkLogMessage.h
 *        (a_compiler/NkLogMessage.md) rendus compilables : construction, source du message, conversion du temps, réserve de
 *        messages, filtrage, écriture et relecture binaire.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à message_journal.attendu.
 *          Les instants sont fixés à la main : l'heure réelle ne peut pas figurer dans une sortie comparée.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLogLevel.h"
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// [extrait:construction]
// Exemple 1 : construction minimale (niveau et texte), validité, instant et fil auto-générés.
void DemarrageApplication() {
	NkLogMessage startupMsg(NkLogLevel::NK_LogLevel_Info, "Application v2.1.0 started");
	// Le fragment appelait Logger::Submit (inexistant) ; l'exemple se contente de lire le message.
	NkPrintln("valide : {}, niveau {}, texte {}", startupMsg.IsValid() ? "oui" : "non", NkLogLevelToShortString(startupMsg.level), startupMsg.message.CStr());
	const uint64 millis = startupMsg.GetMillis();
	const uint32 fil = startupMsg.threadId;
	NkPrintln("instant renseigné : {}, identifiant de fil renseigné : {}", millis > 0 ? "oui" : "non", fil > 0 ? "oui" : "non");
}
// [/extrait]

// [extrait:source]
// Exemple 2 : avec les informations de source. La macro NK_LOG_MSG du fragment s'appuie sur nkentseu::logger et sur
// NkString::Format de style accolades ; ici un constructeur direct avec __FILE__, __LINE__ et __FUNCTION__.
NkLogMessage MessageDeReseau(usize taille) {
	NkLogMessage dbgMsg(NkLogLevel::NK_LogLevel_Debug, NkString::Format("Packet received: %zu bytes", static_cast<size_t>(taille)), "reseau.cpp", 128, "TraiterPaquet");
	dbgMsg.loggerName = "nkentseu.network";
	dbgMsg.threadName = "NetworkIO";
	return dbgMsg;
}
// [/extrait]

// [extrait:temps]
// Exemple 3 : conversion du temps. Le fragment écrivait avec printf ; ici NkPrintln. L'instant est fixé (le champ
// timestamp est en nanosecondes depuis 1970) pour une sortie stable, et on lit l'heure UTC (l'heure locale dépend de la machine).
void AfficherMessage(const NkLogMessage &msg) {
	const tm utc = msg.GetUTCTime();
	NkPrintln("[{}-{}-{} {}:{}:{}] [{}] {}", utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday, utc.tm_hour, utc.tm_min, utc.tm_sec,
		NkLogLevelToShortString(msg.level), msg.message.CStr());
}
// [/extrait]

// [extrait:reserve]
// Exemple 4 : une réserve de messages pour éviter des allocations répétées. Le fragment utilisait std::move, des
// espaces de noms inexistants (nkentseu::core::NkVector) et une méthode IsEmpty ; Reset() remet un message à neuf.
class ReserveDeMessages {
	public:
		NkLogMessage Prendre() {
			if (mReserve.Empty()) {
				return NkLogMessage(); // construction neuve
			}
			NkLogMessage msg = mReserve.Back();
			mReserve.PopBack();
			msg.Reset();
			return msg;
		}
		void Rendre(NkLogMessage &&msg) {
			msg.Reset();
			mReserve.PushBack(traits::NkMove(msg));
		}
		void Reserver(usize capacite) {
			mReserve.Reserve(capacite);
			for (usize i = 0; i < capacite; ++i) {
				mReserve.PushBack(NkLogMessage());
			}
		}
		usize Taille() const { return mReserve.Size(); }

	private:
		NkVector<NkLogMessage> mReserve;
};
// [/extrait]

// [extrait:filtre]
// Exemple 5 : filtrer un message par niveau et par nom de logger avant de le traiter.
class FiltreDeMessages {
	public:
		bool PasseLeNiveau(const NkLogMessage &msg) const { return static_cast<uint8>(msg.level) >= static_cast<uint8>(mMinimum); }
		bool PasseLeNom(const NkLogMessage &msg) const {
			if (mPrefixe.Empty()) {
				return true; // aucun filtre : tout passe
			}
			return msg.loggerName.StartsWith(mPrefixe.CStr());
		}
		bool Traiter(const NkLogMessage &msg) const { return msg.IsValid() && PasseLeNiveau(msg) && PasseLeNom(msg); }
		void FixerMinimum(NkLogLevel niveau) { mMinimum = niveau; }
		void FixerPrefixe(const NkString &prefixe) { mPrefixe = prefixe; }

	private:
		NkLogLevel mMinimum = NkLogLevel::NK_LogLevel_Info;
		NkString mPrefixe;
};
// [/extrait]

// [extrait:binaire]
// Exemple 6 : écriture et relecture binaire. NKSerialization (NkBinaryWriter/NkBinaryReader) n'est pas un module de
// NKLogger : l'exemple écrit les champs dans un tampon d'octets avec deux petites fonctions, longueur puis contenu.
static void EcrireEntier(NkVector<nk_uint8> &tampon, nk_uint64 valeur, nk_int32 octets) {
	for (nk_int32 i = 0; i < octets; ++i) {
		tampon.PushBack(static_cast<nk_uint8>((valeur >> (8 * i)) & 0xFF));
	}
}
static void EcrireTexte(NkVector<nk_uint8> &tampon, const NkString &texte) {
	EcrireEntier(tampon, static_cast<nk_uint64>(texte.Length()), 4);
	for (usize i = 0; i < texte.Length(); ++i) {
		tampon.PushBack(static_cast<nk_uint8>(texte[i]));
	}
}
static bool LireEntier(const NkVector<nk_uint8> &tampon, usize &position, nk_int32 octets, nk_uint64 &valeur) {
	if (position + static_cast<usize>(octets) > tampon.Size()) {
		return false;
	}
	valeur = 0;
	for (nk_int32 i = 0; i < octets; ++i) {
		valeur |= static_cast<nk_uint64>(tampon[position + static_cast<usize>(i)]) << (8 * i);
	}
	position += static_cast<usize>(octets);
	return true;
}
static bool LireTexte(const NkVector<nk_uint8> &tampon, usize &position, NkString &texte) {
	nk_uint64 longueur = 0;
	if (!LireEntier(tampon, position, 4, longueur) || position + static_cast<usize>(longueur) > tampon.Size()) {
		return false;
	}
	texte.Clear();
	for (nk_uint64 i = 0; i < longueur; ++i) {
		const char c = static_cast<char>(tampon[position + static_cast<usize>(i)]);
		texte.Append(&c, 1);
	}
	position += static_cast<usize>(longueur);
	return true;
}
void SerialiserMessage(const NkLogMessage &msg, NkVector<nk_uint8> &tampon) {
	EcrireEntier(tampon, msg.timestamp, 8);
	EcrireEntier(tampon, msg.threadId, 4);
	EcrireEntier(tampon, static_cast<nk_uint64>(msg.level), 1);
	EcrireEntier(tampon, msg.sourceLine, 4);
	EcrireTexte(tampon, msg.message);
	EcrireTexte(tampon, msg.loggerName);
	EcrireTexte(tampon, msg.threadName);
	EcrireTexte(tampon, msg.sourceFile);
	EcrireTexte(tampon, msg.functionName);
}
bool DeserialiserMessage(NkLogMessage &msg, const NkVector<nk_uint8> &tampon) {
	usize position = 0;
	nk_uint64 valeur = 0;
	if (!LireEntier(tampon, position, 8, valeur)) {
		return false;
	}
	msg.timestamp = valeur;
	if (!LireEntier(tampon, position, 4, valeur)) {
		return false;
	}
	msg.threadId = static_cast<uint32>(valeur);
	if (!LireEntier(tampon, position, 1, valeur)) {
		return false;
	}
	msg.level = static_cast<NkLogLevel>(valeur);
	if (!LireEntier(tampon, position, 4, valeur)) {
		return false;
	}
	msg.sourceLine = static_cast<uint32>(valeur);
	if (!LireTexte(tampon, position, msg.message) || !LireTexte(tampon, position, msg.loggerName) || !LireTexte(tampon, position, msg.threadName) ||
		!LireTexte(tampon, position, msg.sourceFile) || !LireTexte(tampon, position, msg.functionName)) {
		return false;
	}
	return msg.IsValid(); // validation après lecture
}
// [/extrait]

int main() {
	// [extrait:construction_usage]
	DemarrageApplication();
	// [/extrait]

	// [extrait:source_usage]
	{
		NkLogMessage message = MessageDeReseau(1500);
		NkPrintln("{} | {} | fichier {} ligne {} fonction {} | logger {} | fil {}", NkLogLevelToShortString(message.level), message.message.CStr(),
			message.sourceFile.CStr(), message.sourceLine, message.functionName.CStr(), message.loggerName.CStr(), message.threadName.CStr());
	}
	// [/extrait]

	// [extrait:temps_usage]
	{
		NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "message à un instant fixé");
		message.timestamp = 1705329045123000000ULL; // en NANOsecondes depuis 1970 : 15 janvier 2024, 14:30:45 UTC, 123 ms
		AfficherMessage(message);
		NkPrintln("millisecondes : {}, secondes : {}", message.GetMillis(), message.GetSeconds());
	}
	// [/extrait]

	// [extrait:reserve_usage]
	{
		ReserveDeMessages reserve;
		reserve.Reserver(4);
		NkLogMessage a = reserve.Prendre();
		NkLogMessage b = reserve.Prendre();
		NkPrintln("réserve de 4, deux pris : {} restent", static_cast<nk_uint64>(reserve.Taille()));
		a.message = "utilisé";
		reserve.Rendre(traits::NkMove(a));
		NkPrintln("un rendu : {} dans la réserve, le message rendu est vide : {}", static_cast<nk_uint64>(reserve.Taille()),
			reserve.Prendre().message.Empty() ? "oui" : "non");
		(void)b;
	}
	// [/extrait]

	// [extrait:filtre_usage]
	{
		FiltreDeMessages filtre;
		filtre.FixerMinimum(NkLogLevel::NK_LogLevel_Warn);
		filtre.FixerPrefixe("nkentseu.network");
		NkLogMessage a(NkLogLevel::NK_LogLevel_Error, "erreur réseau", "nkentseu.network.http");
		NkLogMessage b(NkLogLevel::NK_LogLevel_Info, "info réseau", "nkentseu.network.http");
		NkLogMessage c(NkLogLevel::NK_LogLevel_Error, "erreur audio", "nkentseu.audio");
		NkPrintln("Error réseau : {}, Info réseau : {}, Error audio : {}", filtre.Traiter(a) ? "traité" : "ignoré", filtre.Traiter(b) ? "traité" : "ignoré",
			filtre.Traiter(c) ? "traité" : "ignoré");
	}
	// [/extrait]

	// [extrait:binaire_usage]
	{
		NkLogMessage origine = MessageDeReseau(1500);
		NkVector<nk_uint8> tampon;
		SerialiserMessage(origine, tampon);
		NkLogMessage copie;
		const bool lu = DeserialiserMessage(copie, tampon);
		NkPrintln("sérialisé en {} octets, relu : {}, identique : {}", static_cast<nk_uint64>(tampon.Size()), lu ? "oui" : "non",
			lu && copie.message == origine.message && copie.timestamp == origine.timestamp && copie.sourceLine == origine.sourceLine &&
					copie.loggerName == origine.loggerName && copie.threadName == origine.threadName && copie.functionName == origine.functionName
				? "oui"
				: "non");
		NkVector<nk_uint8> tronque;
		for (usize i = 0; i + 3 < tampon.Size(); ++i) {
			tronque.PushBack(tampon[i]);
		}
		NkLogMessage rate;
		NkPrintln("tampon tronqué relu : {}", DeserialiserMessage(rate, tronque) ? "oui" : "non");
	}
	// [/extrait]
	return 0;
}
