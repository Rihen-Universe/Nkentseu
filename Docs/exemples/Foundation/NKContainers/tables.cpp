/**
 * @file tables.cpp
 * @brief Exemple de la documentation (NKContainers) : NkHashMap (table de hachage) et NkMap (table triée).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à tables.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/Associative/NkMap.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;

int main() {
	// [extrait:hachage]
	// NkHashMap : cherche une clé très vite. L'ordre de parcours n'est PAS défini.
	NkHashMap<NkString, nk_int32> scores;
	scores.Insert("alice", 12);
	scores.Insert("bruno", 15);
	scores["chloe"] = 9;                  // operator[] crée l'entrée si elle manque
	NkPrintln("taille : {}", scores.Size());
	NkPrintln("contient bruno : {}", scores.Contains("bruno") ? "oui" : "non");
	NkPrintln("contient david : {}", scores.Contains("david") ? "oui" : "non");

	scores.Insert("alice", 14);           // clé déjà présente : la valeur est remplacée
	NkPrintln("alice vaut maintenant {}", scores.At("alice"));
	// [/extrait]

	// [extrait:chercher]
	// Find rend un pointeur sur la valeur, ou nullptr si la clé manque.
	nk_int32 *trouve = scores.Find("chloe");
	if (trouve != nullptr) {
		NkPrintln("chloe : {}", *trouve);
		*trouve = 10;                     // on peut modifier la valeur par ce pointeur
	}
	NkPrintln("david trouvé : {}", scores.Find("david") != nullptr ? "oui" : "non");

	// TryGet copie la valeur dans une variable et dit si la clé existait.
	nk_int32 lu = 0;
	if (scores.TryGet("bruno", lu)) {
		NkPrintln("bruno : {}", lu);
	}
	NkPrintln("Erase(bruno) : {}", scores.Erase("bruno") ? "retiré" : "absent");
	NkPrintln("Erase(bruno) encore : {}", scores.Erase("bruno") ? "retiré" : "absent");
	// [/extrait]

	// [extrait:parcours]
	// On parcourt des paires : First est la clé, Second est la valeur.
	nk_int32 total = 0;
	for (auto &paire : scores) {
		total += paire.Second;
	}
	NkPrintln("total des scores : {}", total);
	// [/extrait]

	// [extrait:triee]
	// NkMap : garde les clés TRIÉES. Le parcours suit l'ordre croissant des clés.
	NkMap<nk_int32, NkString> mois;
	mois.Insert(3, "mars");
	mois.Insert(1, "janvier");
	mois.Insert(2, "février");
	for (auto &paire : mois) {
		NkPrintln("  {} : {}", paire.First, paire.Second);
	}
	NkPrintln("InsertOrAssign(2) : {}", mois.InsertOrAssign(2, "FEVRIER") ? "nouvelle clé" : "valeur remplacée");
	NkPrintln("mois[2] = {}", mois[2]);
	// [/extrait]

	return 0;
}
