# NKSFXCore - Le coeur des sons : un bruitage est une recette

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech -->

## En bref (02/01/2027)

**Rôle.** La description d'un bruitage (le texte `.nksfx`) et son rendu hors ligne : des couches, des courbes, des
effets, un hasard borné, une graine, des paramètres réglés par le jeu. Le résultat est un `NkAudioSample`, que NKAudio
lit, mélange ou écrit en WAV. Aucun moteur, aucune fenêtre, aucune sortie de son.

**Dépendances.** `NKAudio`, et ce qu'il tire. Jamais l'inverse. Filtres, saturation, égaliseur, choeur, écho,
réverbération, compresseur, contour et fichiers sont ceux de NKAudio ; ce module n'apporte que les sources, les
recettes et ce qui les fait bouger.

**Exemple.**

```cpp
#include "NKSFXCore/NkSfxFormat.h"
#include "NKSFXCore/NkSfxRender.h"

using namespace nkentseu;

bool RenderStep(const char *text, usize size, uint32 seed) {
    sfx::NkSfxRecipe recipe;
    sfx::NkSfxFormatError error; // error.line et error.reason disent pourquoi un texte est refusé
    if (!sfx::NkSfxReadText(text, size, recipe, &error)) {
        return false;
    }
    sfx::NkSfxRenderSettings settings;
    settings.seed = seed; // une autre graine : le même pas, mais jamais deux fois pareil
    audio::NkAudioSample sample;
    if (!sfx::NkSfxRender(recipe, settings, sample)) {
        return false;
    }
    const bool saved = audio::NkAudioLoader::SaveWAV("pas.wav", sample);
    audio::NkAudioLoader::Free(sample);
    return saved;
}
```

## L'outil

`NkSfxTool` (dossier `tools/`) rend des fichiers et dit ce qu'il mesure. Il ne joue rien.

```
NkSfxTool render   presets/moteur.nksfx moteur.wav --param vitesse=0.8
NkSfxTool render   presets/moteur.nksfx acceleration.wav --param vitesse=0:1 --passage 6
NkSfxTool variants presets/pas_terre.nksfx pas/ --count 10
NkSfxTool check    presets/vent.nksfx
NkSfxTool canonical presets/vent.nksfx vent_propre.nksfx
```

## Le texte .nksfx

Une section par ligne, des paires `clé=valeur`, `#` pour commenter. Une clé absente garde son défaut ; une clé inconnue,
une valeur hors bornes ou une couche mal fermée est refusée avec sa ligne. La première ligne est `nksfx 1`.

| Section | Ce qu'elle règle |
| --- | --- |
| `recette` | `nom`, `graine`, `duree`, `boucle`, `canaux`, `frequence`, `gain`, `plafond` |
| `variation` | le hasard commun à toutes les couches : `hauteur`, `volume` |
| `parametre` | ce que le jeu règle : `nom`, `min`, `max`, `defaut` |
| `couche` ... `fin` | une couche : `nom`, `type`, `debut`, `duree`, `volume`, `cote`, `largeur`, `graine` |

Dans une couche, d'abord sa source, selon `type` :

| Source | Ce que c'est | Clés |
| --- | --- | --- |
| `ton` | un oscillateur | `forme` (sinus, triangle, scie, impulsion), `frequence`, `largeur`, `phase`, `rapport`, `indice` |
| `bruit` | un souffle | `couleur` (blanc, rose, brun) |
| `grains` | des petits chocs : gouttes, graviers, explosions d'un moteur | `debit`, `regularite`, `frequenceMin`, `frequenceMax`, `chuteMin`, `chuteMax`, `attaque`, `souffle`, `glisse`, `ecart`, `tour`, `inegalite` |
| `modes` | un objet frappé qui résonne | `frequence`, `nombre`, `etendue`, `pente`, `chute`, `penteChute`, `desaccord`, `attaque`, `rapports` |
| `echantillon` | un enregistrement | `fichier` (relatif à la recette), `vitesse` |

Puis ce qui la façonne : `enveloppe`, `hasard`, `saturation`, `filtre` (3 au plus), `courbe` (4), `ondulation` (4),
`pilote` (8). Les trois derniers ont une `cible` : `hauteur` en demi-tons, `volume` en décibels, `filtre` en octaves sur
le premier filtre, `debit` en octaves sur les grains. Tout s'additionne. La hauteur n'agit pas sur un bruit.

Après les couches, les effets du mélange, chacun facultatif, appliqués dans cet ordre : `saturation`, `egaliseur`,
`choeur`, `echo`, `compresseur`, `reverberation`.

## Ce que le rendu garantit

- **Les mêmes octets** pour la même recette, la même graine et les mêmes paramètres.
- **Aucune saturation** : si la crête dépasse `plafond` (-1 dB au plus), le son entier est baissé, jamais écrêté. Le
  rapport dit de combien ; une recette bien réglée n'en a pas besoin.
- **Aucun claquement** : un son qui n'est pas une boucle part de zéro et y revient.
- **Une boucle sans couture** (`boucle=oui`) : phases, grains et ondulations font un nombre entier de tours, et les
  filtres et les effets ont déjà tourné avant le tour gardé. Une courbe de boucle doit finir à sa valeur de départ.

## Limites connues

- Le rendu est hors ligne : pas encore de lecture en continu dont les paramètres bougent pendant le jeu.
- Un `echantillon` en boucle se fond sur un dixième de la boucle ; l'enregistrement lui-même doit être assez long.
- La réverbération de NKAudio est juste à 48 kHz ; ses durées changent à une autre fréquence.
- Une recette ne remplace pas toujours un enregistrement : les pas, la pluie proche et la tôle y gagneraient.

## Recettes livrées

`presets/` : moteur, frein, derapage, nid_de_poule, choc_de_tole, turbo, pluie, vent, tonnerre, goutte_flaque, pas_terre,
pas_bitume, bouton_survole, bouton_presse, validation, erreur, notification, pion_pose, piece_gagnee, victoire. Tout y
est calculé : aucun enregistrement, aucun droit à demander.

## Bancs

`NKSFXCore_Tests` (`tests/`), à lancer depuis la racine du dépôt : F1 à F5 pour le texte, R1 à R7 pour le rendu. Les
contre-épreuves se demandent par `NK_WS_MUTATION` : `sfx-format-laxiste`, `sfx-hasard-sans-graine`,
`sfx-graine-ignoree`, `sfx-sans-plafond`, `sfx-bords-bruts`, `sfx-boucle-sans-prechauffe`.
