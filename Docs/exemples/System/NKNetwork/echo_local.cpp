/**
 * @file echo_local.cpp
 * @brief Exemple de la documentation (NKNetwork) : un serveur et un client WebSocket dans le même programme, sur 127.0.0.1.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à echo_local.attendu.
 *        Le port est choisi par le système (0) et n'est jamais affiché ; aucune connexion ne sort de la machine.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNetwork/Transport/NkWebSocketClient.h"
#include "NKNetwork/Transport/NkWebSocketHost.h"
#include "NKContainers/String/NkPrint.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::net;

int main() {
	// Le journal du module (adresse et port d'écoute) est coupé : l'exemple n'affiche que des valeurs fixes.
	NkLog::Instance().SetLevel(NkLogLevel::NK_LogLevel_Off);

	// [extrait:ouvrir]
	// Le serveur écoute sur le port 0 : le système en choisit un libre, que Port() rend ensuite.
	NkWebSocketHost host;
	const bool listening = host.Start(static_cast<uint16>(0));
	NkPrintln("le serveur écoute : {}", listening);

	// Le client se connecte à ce port, sur la boucle locale.
	NkWebSocketClient client;
	const bool started = client.Connect(NkAddress::Loopback(host.Port()));
	NkPrintln("la connexion est lancée : {}", started);
	// [/extrait]

	// [extrait:boucle]
	// Rien n'attend : on appelle PollAt à chaque tour avec l'heure (en millisecondes), des deux côtés,
	// et on lit les événements qui sont arrivés.
	uint64 now = 0u;
	bool opened = false;
	bool answered = false;
	for (uint32 turn = 0u; turn < 2000u && !answered; ++turn) {
		now += 5u;
		host.PollAt(now);
		client.PollAt(now);

		NkWebSocketEvent event;
		while (client.NextEvent(event)) {
			if (event.kind == NkWebSocketEventKind::NK_WebSocketEventKind_Opened) {
				opened = true;
				static_cast<void>(client.SendText(NkString("bonjour")));
			} else if (event.kind == NkWebSocketEventKind::NK_WebSocketEventKind_Message) {
				NkPrintln("le client a reçu : {}", event.data.Data());
				answered = true;
			}
		}

		// Le serveur renvoie chaque message reçu à son auteur.
		while (host.NextEvent(event)) {
			if (event.kind == NkWebSocketEventKind::NK_WebSocketEventKind_Message) {
				static_cast<void>(host.SendText(event.client, event.data));
			}
		}
	}
	NkPrintln("connexion ouverte : {}", opened);
	// [/extrait]

	// [extrait:fermer]
	// Close envoie l'adieu ; Stop ferme l'écoute et laisse aux clients un court délai pour répondre.
	client.Close();
	host.Stop();
	NkPrintln("le serveur écoute encore : {}", host.IsRunning());
	// [/extrait]

	return answered ? 0 : 1;
}
