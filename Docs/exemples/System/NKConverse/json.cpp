// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKConverse) : lire, parcourir, modifier et réécrire un document JSON avec NkJsonDoc.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à json.attendu.

#include "NKConverse/NkConverseJson.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::converse;

int main() {
	// [extrait:lire]
	// Lire vide le document, puis le remplit. En cas d'échec, le texte de l'erreur dit pourquoi.
	NkJsonDoc doc;
	NkString erreur;
	const bool ok = doc.Lire(NkString("{\"model\":\"petit\",\"options\":{\"temperature\":0.5},"
									  "\"messages\":[{\"role\":\"user\",\"content\":\"Bonjour\"}]}"),
							 &erreur);
	NkPrintln("lu : {}", ok);
	// [/extrait]

	// [extrait:parcourir]
	// Chaque nœud est un indice dans le pool. Chemin suit des clés et des positions séparées par des points.
	const int32 racine = doc.Racine();
	NkPrintln("modèle : {}", doc.TexteDe(racine, "model").CStr());
	NkPrintln("premier rôle : {}", doc.TexteDe(racine, "messages.0.role").CStr());
	const int32 temperature = doc.Chemin(racine, "options.temperature");
	NkPrintln("température : {}", doc.Nombre(temperature) == 0.5);
	const int32 messages = doc.Membre(racine, "messages");
	NkPrintln("messages : tableau {}, {} élément(s)", doc.EstTableau(messages), doc.Taille(messages));
	// Une clé absente rend un indice invalide, et la valeur par défaut que tu donnes.
	NkPrintln("absent : {}", doc.TexteDe(racine, "stream", "non précisé").CStr());
	// [/extrait]

	// [extrait:modifier]
	// Les nœuds neufs naissent hors de l'arbre ; Poser et Ajouter les rattachent.
	const int32 message = doc.NouvelObjet();
	doc.Poser(message, "role", doc.NouveauTexte("assistant"));
	doc.Poser(message, "content", doc.NouveauTexte("Salut !"));
	doc.Ajouter(messages, message);
	doc.Poser(racine, "stream", doc.NouveauBooleen(false));
	NkPrintln("{}", doc.Ecrire(racine).CStr());
	// [/extrait]

	// [extrait:erreur]
	// Un texte mal formé est refusé, avec sa raison.
	NkJsonDoc casse;
	NkString pourquoi;
	NkPrintln("lu : {}", casse.Lire(NkString("{\"a\":"), &pourquoi));
	NkPrintln("raison donnée : {}", pourquoi.Length() > 0);
	// [/extrait]
	return 0;
}
