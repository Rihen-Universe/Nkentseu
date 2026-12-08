---
titre: Unkeny : exporter ton jeu
resume: Exporter un jeu Unkeny pour Windows sans rien installer, ce que demandent le C++ et le C#, ce que contient le dossier du jeu, et ce que tes joueurs peuvent y voir.
ordre: 44
menu: Exporter ton jeu
rubrique: demarrer
cles: unkeny exporter construire export windows jeu exe dossier partager distribuer expédition développement scripts chiffrés secret clé compilateur clang c++ lua python angelscript blueprint c# mono
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## En bref

Exporter, c'est transformer ton projet en un jeu que n'importe qui lance d'un double-clic, sans Unkeny.

1. Ouvre **Fichier**, puis **Construire…**
2. Choisis la plateforme **Windows** et le profil **Expédition**.
3. Clique sur **Construire**.

À la fin, Unkeny relance le jeu exporté et vérifie qu'il relit bien ta scène. Tu n'as plus qu'à donner **tout le dossier** du jeu, pas seulement le fichier `.exe`.

## Faut-il installer quelque chose ?

Cela dépend du langage de tes scripts.

| Tes scripts sont en | À installer sur ton poste |
| --- | --- |
| Blueprint, Lua, Python ou AngelScript | rien |
| C++ | le compilateur clang (par exemple celui de MSYS2) |
| C# | Mono ; Unkeny le met ensuite dans le dossier du jeu |

Tes joueurs, eux, n'ont jamais rien à installer.

## Le moteur n'est jamais recompilé

Unkeny est livré avec un joueur déjà compilé : un programme prêt, qui sait lire n'importe quel jeu Unkeny. L'export le copie sous le nom de ton jeu, lui pose ton icône, puis range tes scènes, tes images et tes sons à côté. C'est pour cela qu'il prend quelques secondes.

Avec des scripts C++, Unkeny compile seulement **tes** scripts, dans un fichier `Scripts.dll` livré avec le jeu. Sans clang, il te le dit avant de commencer, et te rappelle les langages qui n'en ont pas besoin.

## Ce que contient le dossier du jeu

| Fichier | Ce que c'est |
| --- | --- |
| `MonJeu.exe` | le jeu |
| `assets/` | les scènes, les images, les sons, les interfaces |
| `assets/scripts.nkscelle` | tes scripts, chiffrés |
| `assets/Scripts.dll` | tes scripts C++ compilés, si tu en as |

## Tes scripts sont chiffrés

Dans un jeu exporté pour Windows, tes scripts Lua, Python, AngelScript, C# et Blueprint sont enfermés dans un seul fichier chiffré. Personne ne peut les ouvrir avec un éditeur de texte.

Chaque export tire une clé neuve, propre à ce jeu, et la range dans son `.exe`. Deux jeux n'ont jamais la même. Si le fichier des scripts est modifié, ou s'il vient d'un autre jeu, le jeu refuse de le charger.

**Ce que cela ne fait pas.** Le jeu doit pouvoir lire ses scripts, donc sa clé voyage avec lui. Cela arrête les curieux, pas une personne experte et décidée. N'écris jamais dans un script un mot de passe ou une clé de service en ligne.

**Ce qui n'est pas chiffré :**

- les scènes, les images, les sons et les interfaces ;
- les [tables de données](@/manuel/engine/unkeny-tables-de-donnees), c'est-à-dire leurs valeurs ;
- les scripts d'un jeu exporté pour Android ou pour le Web.

## Vérifier un jeu exporté

Dans un terminal, depuis le dossier du jeu :

```text
MonJeu.exe --verifier
```

Le jeu relit tout son contenu et doit écrire `JEU VERIFIE`. Sinon, il nomme ce qui manque.

## Pour aller plus loin

- Envoyer le jeu sur un téléphone ou dans le navigateur : [Lancer sur](@/manuel/engine/unkeny-lancer-sur).
- Déclarer des bibliothèques C++ : [les modules des scripts](@/manuel/engine/unkeny-modules-des-scripts).
- Le profil **Développement** sert à chercher un défaut dans ton jeu. L'alpha 1 ne livre pas son joueur : exporte en Expédition.
