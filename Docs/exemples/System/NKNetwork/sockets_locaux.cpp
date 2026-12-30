/**
 * @file sockets_locaux.cpp
 * @brief Exemple de la documentation (NKNetwork) : NkSocket en UDP et en TCP, entre deux sockets du même programme, sur
 *        127.0.0.1 seulement. Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à
 *        sockets_locaux.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNetwork/Transport/NkSocket.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Views/NkSpan.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::net;

static bool Ok(NkNetResult r) {
	return r == NkNetResult::NK_NetResult_OK;
}

// Attend jusqu'à une seconde que le socket ait quelque chose à lire.
static bool AttendreLecture(NkSocket &socket) {
	NkSocket *liste[1] = {&socket};
	NkVector<uint32> prets;
	NkSocket::Select(NkSpan<NkSocket *>(liste, 1), 1000, prets);
	return prets.Size() > 0;
}

int main() {
	// [extrait:init]
	// Sous Windows, le système réseau doit être démarré une fois : PlatformInit. À la fin, PlatformShutdown.
	NkPrintln("réseau démarré : {}", Ok(NkSocket::PlatformInit()));
	// [/extrait]

	// [extrait:udp]
	// UDP : des datagrammes, sans connexion. Un socket écoute, un autre envoie.
	// Le port 0 veut dire : le système choisit un port libre. GetLocalAddr() le dit.
	NkSocket serveur;
	NkPrintln("serveur créé : {}", Ok(serveur.Create(NkAddress::Loopback(0), NkSocket::Type::NK_Socket_UDP)));
	NkAddress adresseServeur = NkAddress::Loopback(serveur.GetLocalAddr().Port());
	NkPrintln("le serveur a un port : {}", adresseServeur.Port() != 0);

	NkSocket client;
	NkPrintln("client créé : {}", Ok(client.Create(NkAddress::Loopback(0), NkSocket::Type::NK_Socket_UDP)));
	const char message[] = "bonjour";
	NkPrintln("envoyé : {}", Ok(client.SendTo(message, sizeof(message) - 1, adresseServeur)));

	NkPrintln("quelque chose à lire : {}", AttendreLecture(serveur));
	char tampon[64] = {};
	uint32 recu = 0;
	NkAddress expediteur;
	NkPrintln("reçu : {}", Ok(serveur.RecvFrom(tampon, 63, recu, expediteur)));
	NkPrintln("{} octets : {}", recu, tampon);
	NkPrintln("l'expéditeur est sur la boucle locale : {}", expediteur.IsLoopback());
	// [/extrait]

	// [extrait:tcp]
	// TCP : une connexion, un flux d'octets fiable. Le serveur écoute puis accepte, le client se connecte.
	NkSocket ecoute;
	NkPrintln("écoute créée : {}", Ok(ecoute.Create(NkAddress::Loopback(0), NkSocket::Type::NK_Socket_TCP)));
	NkPrintln("écoute : {}", Ok(ecoute.Listen()));
	NkAddress adresseTcp = NkAddress::Loopback(ecoute.GetLocalAddr().Port());

	NkSocket moi;
	NkPrintln("client TCP créé : {}", Ok(moi.Create(NkAddress::Loopback(0), NkSocket::Type::NK_Socket_TCP)));
	NkPrintln("connecté : {}", Ok(moi.Connect(adresseTcp)));

	NkSocket accepte;
	NkAddress qui;
	NkPrintln("accepté : {}", Ok(ecoute.Accept(accepte, qui)));

	const char ping[] = "ping";
	NkPrintln("ping envoyé : {}", Ok(moi.Send(ping, sizeof(ping) - 1)));
	AttendreLecture(accepte);
	char lu[16] = {};
	uint32 nombre = 0;
	NkPrintln("ping lu : {}", Ok(accepte.Recv(lu, 15, nombre)));
	NkPrintln("le serveur a reçu {} octets : {}", nombre, lu);

	const char pong[] = "pong";
	NkPrintln("pong envoyé : {}", Ok(accepte.Send(pong, sizeof(pong) - 1)));
	AttendreLecture(moi);
	char reponse[16] = {};
	NkPrintln("pong lu : {}", Ok(moi.Recv(reponse, 15, nombre)));
	NkPrintln("le client a reçu {} octets : {}", nombre, reponse);
	// [/extrait]

	// [extrait:fin]
	// Close ferme un socket. Le destructeur le fait aussi.
	moi.Close();
	NkPrintln("socket valide après Close : {}", moi.IsValid());

	// Se connecter à un port où personne n'écoute échoue.
	NkSocket seul;
	NkPrintln("dernier socket créé : {}", Ok(seul.Create(NkAddress::Loopback(0), NkSocket::Type::NK_Socket_TCP)));
	NkAddress personne = NkAddress::Loopback(adresseTcp.Port());
	ecoute.Close();
	accepte.Close();
	NkPrintln("connexion vers un port fermé réussie : {}", Ok(seul.Connect(personne)));
	NkSocket::PlatformShutdown();
	// [/extrait]

	return 0;
}
