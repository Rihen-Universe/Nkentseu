/**
 * @file maison.cpp
 * @brief Exemple de la documentation (NKPlan) : lire un plan écrit en texte, mesurer ses pièces, vérifier ses règles,
 *        le réécrire, et voir un texte abîmé refusé. Compilé et exécuté à chaque construction de la documentation ; sa
 *        sortie est comparée à maison.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRules.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::plan;

int main() {
    // [extrait:lire]
    // Deux pièces côte à côte : une chambre de 4 x 3 m et un bureau de 3 x 3 m. Les murs ne s'écrivent pas : ils se
    // déduisent des pièces (0,20 m vers dehors, 0,12 m entre deux pièces fermées).
    const char text[] =
        "nkplan 1\n"
        "murs ext 0.2 int 0.12\n"
        "regle chambre_min 10\n"
        "batiment maison \"La maison\"\n"
        "  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
        "    piece ch chambre \"Chambre\" rect 0 0 4 3\n"
        "    piece bu bureau \"Bureau\" rect 4 0 7 3\n";

    NkPlanDocument doc;
    NkPlanError error;
    if (!NkPlanRead(text, sizeof(text) - 1u, doc, error)) {
        NkPrintln("refusé : {}", error.message.CStr());
        return 1;
    }

    const NkPlanLevel &groundFloor = doc.buildings[0].levels[0];
    NkPrintln("{} pièces au niveau « {} »", groundFloor.rooms.Size(), groundFloor.name.CStr());
    // [/extrait]

    // [extrait:surfaces]
    // La surface nette d'une pièce : son aire moins TOUS les murs du niveau. Le calcul est en entiers (des quarts
    // de dix-millième de mètre carré) : le résultat ne dépend d'aucun flottant.
    NkVector<nk_int64> quarters;
    NkPlanSurfaces(doc, groundFloor, quarters);
    for (nk_size i = 0; i < groundFloor.rooms.Size(); ++i) {
        NkPrintln("{} : {} m² nets", groundFloor.rooms[i].name.CStr(), NkPlanQuartersText(quarters[i]).CStr());
    }
    // [/extrait]

    // [extrait:regles]
    // Les règles écrites dans le plan (« regle chambre_min 10 ») se vérifient comme un banc : chaque écart dit la
    // règle, l'endroit et la valeur.
    NkVector<NkPlanDeviation> deviations;
    NkString summary;
    NkPlanCheckRooms(doc, deviations, summary);
    NkPrintln("{} écart(s) ; {}", deviations.Size(), summary.CStr());
    for (nk_size i = 0; i < deviations.Size(); ++i) {
        NkPrintln("  {} : {}", deviations[i].rule.CStr(), deviations[i].sentence.CStr());
    }
    // [/extrait]

    // [extrait:ecrire]
    // L'écrivain rend la forme canonique ; relue, elle redonne le même document, au dix-millième de mètre près.
    NkString written = NkPlanWrite(doc);
    NkPlanDocument reread;
    NkString where;
    const bool same = NkPlanRead(written.CStr(), written.Length(), reread, error) && NkPlanEqual(doc, reread, where);
    NkPrintln("aller-retour exact : {}", same ? "oui" : "non");
    // [/extrait]

    // [extrait:refus]
    // Un texte abîmé est refusé, jamais réparé en silence : error.line donne la ligne fautive, et la phrase (qui la
    // rappelle) dit ce qui était attendu.
    const char damaged[] = "nkplan 1\n\nmaison x\n";
    NkPlanDocument nothing;
    if (!NkPlanRead(damaged, sizeof(damaged) - 1u, nothing, error)) {
        NkPrintln("refusé à la ligne {}", error.line);
        NkPrintln("{}", error.message.CStr());
    }
    // [/extrait]

    return same ? 0 : 1;
}
