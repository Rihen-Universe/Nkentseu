/**
 * @file adresses.cpp
 * @brief Exemple de la documentation (NKNetwork) : NkAddress, une adresse réseau (hôte et port), sans rien envoyer.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à adresses.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKNetwork/Transport/NkSocket.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::net;

int main() {
	// [extrait:creer]
	// Une adresse se crée avec les quatre nombres de l'IP et un port, ou avec un texte.
	NkAddress a(172, 16, 0, 1, 8080);
	NkAddress b("192.168.1.20", 7777);
	NkPrintln("a : {}", a.ToString().CStr());
	NkPrintln("b : {}", b.ToString().CStr());

	// HostString donne l'hôte seul, Port() donne le port.
	NkPrintln("hôte de a : {}", a.HostString().CStr());
	NkPrintln("port de a : {}", a.Port());
	NkPrintln("a est en IPv4 : {}", a.IsIPv4());
	// [/extrait]

	// [extrait:speciales]
	// Trois adresses toutes faites : cette machine, toutes les interfaces, et la diffusion.
	NkAddress locale = NkAddress::Loopback(9000);
	NkAddress toutes = NkAddress::Any(9000);
	NkAddress diffusion = NkAddress::Broadcast(9000);
	NkPrintln("locale : {}", locale.ToString().CStr());
	NkPrintln("toutes : {}", toutes.ToString().CStr());
	NkPrintln("diffusion : {}", diffusion.ToString().CStr());
	NkPrintln("locale est une boucle locale : {}", locale.IsLoopback());
	NkPrintln("a est une boucle locale : {}", a.IsLoopback());
	NkPrintln("diffusion est une diffusion : {}", diffusion.IsBroadcast());
	// [/extrait]

	// [extrait:comparer]
	// On compare deux adresses avec == et !=. Le port compte.
	NkAddress meme(172, 16, 0, 1, 8080);
	NkAddress autrePort(172, 16, 0, 1, 8081);
	NkPrintln("même adresse : {}", a == meme);
	NkPrintln("autre port : {}", a != autrePort);

	// Une adresse construite sans rien n'est pas valide.
	NkAddress vide;
	NkPrintln("vide valide : {}", vide.IsValid());
	NkPrintln("a valide : {}", a.IsValid());

	// Resolve transforme un nom ou une IP écrite en texte en liste d'adresses.
	NkVector<NkAddress> trouvees = NkAddress::Resolve("127.0.0.1", 5000);
	NkPrintln("adresses trouvées : {}", trouvees.Size());
	NkPrintln("première : {}", trouvees[0].ToString().CStr());
	// [/extrait]

	return 0;
}
