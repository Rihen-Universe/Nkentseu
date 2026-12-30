/**
 * @file chaines.cpp
 * @brief Exemple de la documentation (NKContainers) : NkString, NkStringView et les outils de découpe.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chaines.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringView.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::string;  // NkSplitEach et NkJoin vivent dans nkentseu::string

int main() {
	// [extrait:creer]
	NkString nom = "Nkentseu";
	NkString phrase = nom + " est un moteur";   // + colle deux chaînes
	phrase += " de jeu";                        // += ajoute à la fin
	phrase.Append('.');                         // Append ajoute du texte ou un caractère
	NkPrintln("{}", phrase);
	NkPrintln("longueur : {}, vide : {}", phrase.Length(), phrase.Empty() ? "oui" : "non");
	NkPrintln("premier caractère : {}, dernier : {}", phrase.Front(), phrase.Back());
	// [/extrait]

	// [extrait:chercher]
	NkString texte = "un chat, un chien, un cheval";
	NkPrintln("Contains(chien) : {}", texte.Contains("chien") ? "oui" : "non");
	NkPrintln("StartsWith(un) : {}", texte.StartsWith("un") ? "oui" : "non");
	NkPrintln("EndsWith(cheval) : {}", texte.EndsWith("cheval") ? "oui" : "non");
	NkPrintln("Find(chien) rend la position {}", texte.Find("chien"));
	NkPrintln("RFind(un) rend la position {}", texte.RFind("un"));
	NkPrintln("Find(zèbre) rend npos : {}", texte.Find("zèbre") == NkString::npos ? "oui" : "non");
	NkPrintln("SubStr(3, 4) : {}", texte.SubStr(3, 4));
	// [/extrait]

	// [extrait:modifier]
	NkString m = "  Bonjour le monde  ";
	m.Trim();                          // retire les espaces au début et à la fin
	NkPrintln("[{}]", m);
	m.ToUpper();
	NkPrintln("{}", m);
	m.ToLower();
	m.Replace(0, 7, "Salut");          // remplace 7 caractères à partir de la position 0
	NkPrintln("{}", m);
	m.Insert(0, ">> ");
	m.Erase(0, 3);                     // retire 3 caractères à partir de la position 0
	NkPrintln("{}", m);
	// [/extrait]

	// [extrait:nombres]
	nk_int32 entier = 0;
	if (NkString("1234").ToInt(entier)) {
		NkPrintln("« 1234 » devient le nombre {}", entier);
	}
	NkPrintln("« abc » est un nombre : {}", NkString("abc").ToInt(entier) ? "oui" : "non");
	NkPrintln("ToInt32 avec une valeur par défaut : {}", NkString("xyz").ToInt32(-1));
	// [/extrait]

	// [extrait:vue]
	// Un NkStringView regarde du texte sans le copier. Il ne possède rien : le texte doit vivre plus longtemps.
	NkString source = "clé = valeur";
	NkStringView vue = source.View();
	nk_size egal = vue.Find('=');
	NkStringView cle = vue.Left(egal).Trimmed();       // « clé »
	NkStringView valeur = vue.Mid(egal + 1).Trimmed(); // « valeur »
	NkPrintln("clé : [{}], valeur : [{}]", cle, valeur);
	// [/extrait]

	// [extrait:decouper]
	// NkSplitEach appelle une fonction pour chaque morceau, sans rien allouer.
	nk_int32 morceaux = 0;
	NkSplitEach("a,b,c,d", ',', [&morceaux](NkStringView morceau) {
		morceaux++;
		NkPrintln("  morceau {} : {}", morceaux, morceau);
	});
	NkStringView mots[] = {"un", "deux", "trois"};
	NkPrintln("NkJoin : {}", NkJoin(mots, " + "));
	// [/extrait]

	return 0;
}
