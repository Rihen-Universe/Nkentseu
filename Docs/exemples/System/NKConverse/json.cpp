/**
 * @file json.cpp
 * @brief Exemple de la documentation (NKConverse) : lire, parcourir, modifier et réécrire un document JSON avec NkJsonDoc.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à json.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKConverse/NkConverseJson.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::converse;

int main() {
	// [extrait:lire]
	// Read vide le document, puis le remplit. En cas d'échec, le texte de l'erreur dit pourquoi.
	NkJsonDoc doc;
	NkString erreur;
	const bool ok = doc.Read(NkString("{\"model\":\"petit\",\"options\":{\"temperature\":0.5},"
									  "\"messages\":[{\"role\":\"user\",\"content\":\"Bonjour\"}]}"),
							 &erreur);
	NkPrintln("lu : {}", ok);
	// [/extrait]

	// [extrait:parcourir]
	// Chaque nœud est un indice dans le pool. Path suit des clés et des positions séparées par des points.
	const int32 racine = doc.Root();
	NkPrintln("modèle : {}", doc.TextOf(racine, "model").CStr());
	NkPrintln("premier rôle : {}", doc.TextOf(racine, "messages.0.role").CStr());
	const int32 temperature = doc.Path(racine, "options.temperature");
	NkPrintln("température : {}", doc.Number(temperature) == 0.5);
	const int32 messages = doc.Member(racine, "messages");
	NkPrintln("messages : tableau {}, {} élément(s)", doc.IsArray(messages), doc.Size(messages));
	// Une clé absente rend un indice invalide, et la valeur par défaut que tu donnes.
	NkPrintln("absent : {}", doc.TextOf(racine, "stream", "non précisé").CStr());
	// [/extrait]

	// [extrait:modifier]
	// Les nœuds neufs naissent hors de l'arbre ; Set et Add les rattachent.
	const int32 message = doc.NewObject();
	doc.Set(message, "role", doc.NewString("assistant"));
	doc.Set(message, "content", doc.NewString("Salut !"));
	doc.Add(messages, message);
	doc.Set(racine, "stream", doc.NewBoolean(false));
	NkPrintln("{}", doc.Write(racine).CStr());
	// [/extrait]

	// [extrait:erreur]
	// Un texte mal formé est refusé, avec sa raison.
	NkJsonDoc casse;
	NkString pourquoi;
	NkPrintln("lu : {}", casse.Read(NkString("{\"a\":"), &pourquoi));
	NkPrintln("raison donnée : {}", pourquoi.Length() > 0);
	// [/extrait]
	return 0;
}
