# NKGeometry

AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

## En bref (24/12/2026)

**Rôle.** Deux formats texte, versionnés et sans perte, pour NKCharacter Studio : les définitions de paramètres
(`.nkparams` : des curseurs bornés, avec leur défaut et leurs pilotes, `NkGeoReadDefinitions`, `NkGeoEvaluate`) et le
personnage (`.nkchar` : les décisions, pas le maillage, `NkGeoReadNkchar`, `NkGeoWriteNkchar`). Une ligne qu'une version
plus récente a ajoutée est gardée et réécrite telle quelle. Les fonctions sont pures : l'appelant lit et écrit les
fichiers. `NkGeoTexte.h` (espace `geometry::text`) est interne : le découpage en lignes et en jetons.

**Dépendances.** `NKContainers` (et, par lui, `NKCore`, `NKMemory`, `NKPlatform`). Aucune bibliothèque standard.

**Exemple** (compilé avec les drapeaux du module, ses deux sources liées aux bibliothèques et exécuté : code 0 ; la
contre-épreuve qui attend 3 au lieu de 1 rend 1) :

```cpp
#include <new>                        // placement new, fourni d'ordinaire par pch/pch.h
#include "NKGeometry/NkGeoParametres.h"
#include "NKGeometry/NkGeoNkchar.h"

using namespace nkentseu;
using namespace nkentseu::geometry;

int main() {
    // Des definitions de parametres au format .nkparams : un curseur "nez_largeur" de -1 a 1, defaut 0,
    // qui pilote la cible "nose/width" de la source B avec le coefficient 2.
    const char text[] = "nkparams 1\n"
                        "param nez_largeur visage -1 1 0\n"
                        "  pilote B nose/width 2\n";

    NkGeoDefinitions definitions;
    char reason[128] = {0};
    bool read = NkGeoReadDefinitions(text, sizeof(text) - 1u, definitions, reason, sizeof(reason));

    // Une valeur par parametre, dans l'ordre des definitions : on demande 0,5.
    float32 values[1] = {0.5f};
    NkVector<NkGeoCommand> commands;
    uint32 clamped = 0u;
    NkGeoEvaluate(definitions, values, 'B', commands, clamped);

    // (0,5 - defaut 0) * coefficient 2 = 1 : une seule commande pour la cible de la source B.
    bool good = read && commands.Size() == 1u && commands[0].target[0] == 'n' && commands[0].v[0] == 1.0f && clamped == 0u;

    // Un personnage .nkchar : ecrit en texte puis relu, la valeur revient au bit.
    NkGeoCharacter character;
    NkGeoValue value;
    value.id[0] = 'a';
    value.v = 0.25f;
    character.values.PushBack(value);
    NkString out;
    NkGeoWriteNkchar(character, out);
    NkGeoCharacter again;
    bool reread = NkGeoReadNkchar(out.CStr(), out.Length(), again, reason, sizeof(reason));

    return (good && reread && NkGeoValueOf(again, "a", 9.f) == 0.25f) ? 0 : 1;
}
```

**Noms en anglais.** `NkGeoPersonnage` devient `NkGeoCharacter`, `NkGeoValeur` `NkGeoValue`, `NkGeoPilote` `NkGeoDriver`,
`NkGeoParametre` `NkGeoParameter`, `NkGeoCommande` `NkGeoCommand`, `NkGeoLireNkchar` `NkGeoReadNkchar`, `NkGeoEvaluer`
`NkGeoEvaluate`, l'espace `texte` `text`, etc. (table : `Tools/EnglishNaming/rename_table.tsv`). Les mots-clés écrits dans
les fichiers (`param`, `pilote`, `valeur`, `source`...) ne changent pas : les fichiers déjà écrits restent lisibles.
