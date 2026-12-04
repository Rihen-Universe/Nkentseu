# Unkeny : changer de scène en jeu

Comment un script d'Unkeny (C++ ou Blueprint) charge une autre scène pendant la partie, comment le nom de la scène est trouvé, ce qui se passe quand deux scripts le demandent dans la même image, et comment le jeu construit emporte toutes tes scènes.


## À quoi il sert

Un jeu a plusieurs scènes : un menu, des niveaux, une fin. Un script demande la scène suivante, et Unkeny la charge
après l'image en cours, jamais pendant les appels des scripts. C'est le « Open Level » d'Unreal et le « LoadScene » de
Unity. La même règle vaut dans l'éditeur (en Jouer) et dans le jeu construit (UnkenyPlayer, l'APK).

## Le demander

- En Blueprint : le nœud **Charger la scène (Open Level)**, catégorie Game, avec son entrée « scène ».
- En C++ : `LoadScene("Niveau2")` dans une classe dérivée de `Unkeny::Script`. Elle rend `false` pour un nom vide,
  pendant EveryDrawInEditor, ou avec un hôte trop ancien.

La demande est lue après l'image. Les scripts de la scène quittée reçoivent leur fin (WhenDeactivated, puis
WhenRemoved) tant qu'elle est là ; ceux de la nouvelle scène s'éveillent à l'image suivante.

## Comment le nom est trouvé

Tu donnes un nom ou un chemin du Contenu ; l'extension `.nkscene` est facultative.

| Tu écris | Unkeny cherche |
|---|---|
| `Niveau2` | `Contenu/Scenes/Niveau2.nkscene`, puis `Contenu/Niveau2.nkscene`, puis la seule scène du Contenu qui s'appelle `Niveau2.nkscene`, à toute profondeur |
| `Monde1/Niveau3` | `Contenu/Scenes/Monde1/Niveau3.nkscene`, puis `Contenu/Monde1/Niveau3.nkscene` |
| `Contenu/Scenes/Monde1/Niveau3` | ce chemin-là |

Une demande refusée ne plante jamais la partie : le Journal dit pourquoi, et la partie continue sur sa scène.

- Deux scènes du même nom dans deux dossiers : « ambigu », les deux sont nommées ; donne alors le chemin du Contenu.
- Un chemin absolu (`C:/...`, `/...`) ou un `..` : refusé, le jeu construit ne connaît que son Contenu.
- La casse compte : `niveau2` ne trouve pas `Niveau2`, comme sur Android.

## Deux demandes dans la même image

La dernière demande l'emporte, comme dans Unreal et Unity. La demande remplacée est nommée au Journal :
« « Niveau1 » remplacée par « Niveau2 » ». L'ordre entre deux entités n'est pas un contrat : si deux scripts
peuvent le demander dans la même image, c'est un défaut de ton jeu, et le Journal te le montre.

## Arrêter, dans l'éditeur

Arrêter rend la scène que tu éditais, même si la partie a changé de scène entre-temps : la photo prise à Jouer reste,
comme le PIE d'Unreal.

## Le jeu construit

Construire le jeu cuit la scène ouverte (telle qu'en mémoire) et TOUTES les autres scènes du Contenu (telles
qu'enregistrées), avec leurs textures et leurs Blueprints. Le sommaire du jeu (`jeu.json`) les nomme dans sa table
`scenes`. Un jeu cuit avant cette table n'a que sa scène de départ : une demande y est refusée, et dite.

Une limite à connaître : une texture d'une autre scène n'est cuite que si l'éditeur l'a en mémoire ; sinon le rapport
de construction la nomme.

## Les transitions

Une transition habille le passage d'une scène à l'autre : un fondu au noir, un volet. C'est une classe de script
comme les autres, en C++ ou en Blueprint, et tu peux écrire la tienne. On la demande ainsi :

- en Blueprint : le nœud **Charger la scène avec une transition (Open Level)**, entrées « scène », « transition »
  (la référence de la classe) et « durée » en secondes ;
- en C++ : `LoadScene("Niveau2", "cpp:Unkeny.FadeToBlack", 0.5f)`.

Une transition vide ou une durée nulle donnent une coupure, comme `LoadScene("Niveau2")`. La demande est refusée, et
dite au Journal, si la transition est inconnue, si une autre transition est en cours, ou pendant EveryDrawInEditor.

Unkeny en livre cinq : `cpp:Unkeny.Cut` (coupure), `cpp:Unkeny.FadeToBlack` (fondu au noir), `cpp:Unkeny.CrossFade`
(fondu enchaîné), `cpp:Unkeny.Wipe` (volet) et `cpp:Unkeny.Slide` (glissement). Elles sont écrites avec la seule API
publique d'un script (leur source n'inclut que `NkUnkenyScriptABI.h`) : la tienne peut faire tout ce qu'elles font.

### Ce que reçoit une transition

Unkeny fait naître une entité « Transition » qui porte ta classe. Elle reçoit, dans l'ordre :

1. **WhenTransitionStarts** (When Transition Starts) : la scène quittée, la scène demandée, la durée, et si les deux
   scènes sont gardées. La phase de sortie commence.
2. **WhileTransitionRuns** (While Transition Runs), à chaque image, après EveryDraw : l'avancement de 0 à 1, la phase
   (0 sortie, 1 entrée) et l'avancement dans la phase. C'est là qu'elle dessine.
3. **WhenSceneLoaded** (When Scene Loaded) : la scène d'arrivée est chargée, au milieu de la durée. Pendant le
   chargement, l'avancement reste à 0,5 : l'écran reste couvert.
4. **WhenTransitionEnds** (When Transition Ends) : c'est fini, l'entité disparaît juste après.

Une transition est **sans état** : son entité meurt avec la scène quittée et renaît dans la nouvelle ; tout ce qu'il
lui faut arrive dans l'événement. Une variable exposée booléenne `keepsBothScenes` vraie (le fondu enchaîné) fait
charger la scène dès le début : la transition ne vit alors que dans la scène d'arrivée, sur toute la durée.

### Dessiner à l'écran

Les coordonnées sont des fractions de la vue (0 à 1 ; 0, 0 en haut à gauche), les couleurs en 0xRRGGBBAA :
`DrawScreenRectangle`, `DrawScreenLabel` et `DrawDepartureImage` en C++ ; **Draw Screen Rectangle**, **Draw Screen
Label** et **Draw Departure Image** en Blueprint. Ces formes passent par-dessus tout.

Un fondu au noir écrit à la main :

```cpp fragment
#include "Unkeny/Script/NkUnkenyScriptABI.h"

class MonFondu : public Unkeny::Script {
	public:
		void WhileTransitionRuns(float, int phase, float phaseProgress, float) override {
			const float voile = phase == 0 ? phaseProgress : 1.f - phaseProgress;
			const uint32_t alpha = static_cast<uint32_t>(voile * 255.f + 0.5f);
			DrawScreenRectangle(Unkeny::Vec2(0.f, 0.f), Unkeny::Vec2(1.f, 1.f), alpha, true);
		}
};
```

Puis `LoadScene("Niveau2", "cpp:MonFondu", 0.6f)`. En Blueprint, le même : **While Transition Runs** relié à **Draw
Screen Rectangle**, et la référence du fichier (`Contenu/Scripts/MonFondu.nkbp`) dans l'entrée « transition ».

### Ce qui reste solide

- Une autre demande de scène pendant une transition est refusée, et dite.
- Arrêter pendant une transition rend la scène éditée, sans transition.
- Si un script détruit l'entité de la transition, la scène change quand même (une coupure), et le Journal le dit.
- Une scène introuvable : la transition finit sans changer de scène, et le Journal dit pourquoi.
- La classe de la transition peut être rechargée à chaud pendant qu'elle joue.

Le fondu enchaîné montre l'image RÉELLE de la scène quittée : juste avant le chargement, l'éditeur et le joueur
gardent la zone de jeu de la dernière image présentée dans une texture, et `DrawDepartureImage` la dessine, son alpha
décroissant ; la nouvelle scène joue dessous. Un dorsal graphique qui ne sait pas relire son image (la relecture est
faite pour DX11) retombe sur un voile noir de même alpha, et le Journal le dit une fois : le fondu enchaîné devient
alors un fondu depuis le noir. Prouvé dans l'éditeur par `--banc-scenes` (s27), et dans le vrai `UnkenyPlayer` (DX11) :
l'ancienne image, figée, s'efface sur la nouvelle scène en une seconde.

## Le script de la scène

Chaque scène peut avoir UN script à elle : le Level Blueprint d'Unreal, le GameMode. Il tient ce qui appartient à la
scène plutôt qu'à un objet : le score, le chrono, la règle de victoire, la scène suivante.

- Dans l'éditeur : l'onglet **Monde** des Détails, champ **Script de la scène**. Tu y mets la référence d'une classe
  (`cpp:MonNiveau`, ou `Contenu/Scripts/MonNiveau.nkbp`). L'éditeur crée l'entité « ScriptDeScene » qui le porte ;
  un champ vide retire le script. Le geste s'annule (Ctrl+Z) comme les autres.
- Le script de la scène est un script comme les autres : il reçoit BeforeFirstFrame, EveryFrame, les messages, les
  minuteries, et il est sauvé avec la scène.

### Le trouver depuis n'importe quel script

- En C++ : `SceneScript()` rend son entité, `SceneScriptAs<MonNiveau>()` rend l'objet lui-même, ou `nullptr` s'il
  n'y en a pas ou s'il n'est pas un `MonNiveau`. Tu appelles alors ses méthodes directement :

```cpp fragment
#include "Unkeny/Script/NkUnkenyScriptABI.h"

class MonNiveau : public Unkeny::Script {
	public:
		int score = 0;
		void AjouterPoints(int points) { score += points; }
};

class Piece : public Unkeny::Script {
	public:
		void WhenContactStarts(Entity) override {
			if (MonNiveau *niveau = SceneScriptAs<MonNiveau>()) {
				niveau->AjouterPoints(10);
			}
		}
};
```

- En Blueprint : le nœud **Get Scene Script** (catégorie Game) rend l'entité du script de la scène. Branche-la dans
  l'entrée « cible » d'un **Send Message** : le script de la scène le reçoit dans son événement de message.

Ce qui reste solide : sans script de scène, `SceneScript()` rend une entité nulle et `SceneScriptAs` rend `nullptr`,
jamais un plantage ; si un script détruit l'entité du script de scène, les appels suivants rendent nul ; si deux
entités portent la marque (une scène fusionnée à la main), la plus ancienne gagne et le Journal le dit ; la classe
peut être rechargée à chaud pendant la partie.

## L'héritage d'un Blueprint

Un Blueprint peut avoir un **parent** : un autre Blueprint, ou une classe C++. Il en reçoit les variables, les
fonctions et les événements, et peut en redéfinir.

- Dans l'éditeur : sélectionne la classe (les Réglages de classe), champ **Classe parente**. Mets la référence du
  parent (`Contenu/Scripts/NiveauDeBase.nkbp` ou `cpp:NiveauDeBase`) ; vide, le parent est le Script 2D de base.
- **Variables et fonctions héritées** : elles apparaissent dans le menu du graphe ; un nœud « Set a » du parent garde
  son sens chez l'enfant.
- **Redéfinir une fonction** : crée chez l'enfant une fonction du même nom et de la même signature. Les appels, même
  ceux du parent, vont à la version de l'enfant (une fonction virtuelle). La version du parent reste appelable sous
  le nom `<Parent>.<Fonction>`.
- **Redéfinir un événement** : pose chez l'enfant le même événement (BeginPlay, Tick...). Celui du parent ne tourne
  plus, sauf si l'enfant l'appelle avec le nœud **Call Parent Event** (« appeler l'événement du parent »), posé dans
  la chaîne de l'événement redéfini, comme le « Parent: BeginPlay » d'Unreal.
- **Un parent C++** : les événements que le Blueprint n'a pas vont à l'objet C++ du parent ; ceux qu'il a les
  redéfinissent. `SceneScriptAs<NiveauDeBase>()` rend l'objet C++ du parent.

Les erreurs sont nommées à la compilation, jamais un plantage : un héritage en boucle, un parent introuvable, une
redéfinition d'une autre signature. Un Blueprint d'avant l'héritage (sans parent) s'ouvre et s'écrit comme avant.

Une limite à connaître : avec un parent C++, **Call Parent Event** n'appelle pas encore l'événement du parent C++ ;
la compilation le dit.

## L'exemple : deux scènes, deux transitions, un niveau hérité

`UnkenyEditor --exemple-scenes=MonDossier` écrit un projet complet et ouvre la scène Foret :

- `NiveauDeBase.nkbp`, le script de scène de base : au début, un mot au Journal et la minuterie « Partir » (1 s) ;
  quand elle sonne, sa fonction `Partir`, vide ;
- `NiveauForet.nkbp` en hérite : son début appelle celui de la base (**Call Parent Event**) puis dit le sien ; sa
  fonction `Partir` charge `Desert` à travers la transition C++ `cpp:Rideau` ;
- `NiveauDesert.nkbp` en hérite aussi et revient à `Foret` à travers la transition Blueprint `VoileBleu.nkbp` ;
- `Rideau.cpp`, la transition écrite à la main : deux rideaux se ferment pendant la sortie, la scène change
  derrière eux, puis ils s'ouvrent pendant l'entrée.

```cpp fragment
class Rideau : public Unkeny::Script {
    public:
        void WhileTransitionRuns(float, int phase, float phaseProgress, float) override {
            const float ferme = (phase == 0 ? phaseProgress : 1.f - phaseProgress) * 0.5f;
            DrawScreenRectangle(Unkeny::Vec2{0.f, 0.f}, Unkeny::Vec2{ferme, 1.f}, 0x7A1F2BFFu, true);
            DrawScreenRectangle(Unkeny::Vec2{1.f - ferme, 0.f}, Unkeny::Vec2{1.f, 1.f}, 0x7A1F2BFFu, true);
        }
};
```

La règle du nom d'une scène (un nom court, un chemin du Contenu, un nom ambigu, une scène inconnue) est écrite une
fois, dans `NkResoudreScene` (`Unkeny/Livraison/NkUnkenyScenesJeu.h`).

## Le hasard et le balayage (ABI mineure 13)

- **Le hasard de l'hôte** : `Random()` (un réel dans [0 ; 1[), `RandomRange(min, max)` (bornes comprises, sans biais),
  `SetRandomSeed(graine)`. Chaque partie a son générateur ; la même graine rejoue la même suite (l'exemple compilé
  `Engine/Unkeny/exemples/hasard_rejouable.cpp`, dans le dépôt d'Unkeny, vérifié par son propre banc).
- **Move By avec balayage** : `SweepBy(delta, &resultat)` déplace l'entité en balayant la forme de son collisionneur
  et l'arrête au premier corps touché, même à très grande vitesse : un mur n'est plus traversé. Le résultat donne le
  déplacement fait, l'entité touchée et la normale. Les zones (déclencheurs) ne l'arrêtent pas ; un corps déjà
  chevauché au départ non plus, pour qu'on puisse sortir d'un mur.
