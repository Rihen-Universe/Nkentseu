---
titre: Unkeny : les modules et bibliothèques C++ des scripts
resume: Un projet déclare dans son .nkprojet les modules Nkentseu et les bibliothèques C++ dont ses scripts ont besoin ; l'éditeur (Jouer, rechargement à chaud) et le jeu exporté (PC, Android) les lient, et un module oublié est nommé au Journal.
ordre: 47
menu: Modules C++
rubrique: scripts
cles: unkeny scripts c++ modules nkentseu bibliothèque nkprojet scripts.modules scripts.sources scripts.inclure lier registre archive kernel nkcontainers nkmath nkora erreur nommée
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026) : le texte technique complet est gardé dans « Pour aller plus loin ». L'ancienne figure est retirée de l'affichage ; son fichier reste dans images/ :
- ![Le .nkprojet déclare modules et bibliothèques ; l'éditeur et le jeu exporté les lient, et un module oublié est nommé au Journal.](images/unkeny-modules-des-scripts.svg)
  Raison : un schéma, pas l'écran ; le fichier .nkprojet est montré en bloc de code (plus exact qu'une image) et la capture du Journal est réelle.
- ![Le Journal pendant Jouer : c'est là que l'éditeur écrit ses messages, dont le nom d'un module oublié.](images/unkeny-guide-essai-f3-journal-court.webp)
  Raison : montrait les lignes de Print du guide d'essai, pas l'erreur « module non déclaré » dont parle la phrase (inexact). Remplacée par une vraie capture de l'erreur (projet d'essai copié sur E:).
-->

# Les modules et bibliothèques C++ des scripts

Cette page t'apprend à dire à ton projet quels modules de Nkentseu et quelles bibliothèques C++ tes scripts C++ peuvent utiliser.

Un **module** est un morceau prêt à l'emploi de Nkentseu, comme NKContainers (des listes) ou NKMath (des calculs). Une **bibliothèque** est un dossier de code C++ qui vient de toi, par exemple les règles d'un jeu de société. Le **.nkprojet** est le fichier qui décrit ton projet.

## Déclarer ce qu'il te faut

Ouvre le fichier `.nkprojet` de ton projet avec un éditeur de texte. Ajoute les lignes dont tu as besoin, une par idée.

```
scripts.modules = NKContainers, NKMath
scripts.sources = %{depot}/Labo/NKORA/src/core; %{depot}/Labo/NKORA/src/rules
scripts.inclure = %{depot}/Labo/NKORA/src
```

- `scripts.modules` donne des modules Nkentseu, par le nom de leur projet. Leurs dépendances viennent seules.
- `scripts.sources` donne des fichiers `.cpp` ou des dossiers de `.cpp`, compilés avec tes scripts.
- `scripts.inclure` donne les dossiers d'en-têtes (les fichiers `.h`) de ces sources.

Sépare les éléments par `;` ou `,`. Écris `%{depot}` pour la racine du dépôt Nkentseu et `%{projet}` pour le dossier de ton projet. Sans rien déclarer, ton projet compile comme avant.

## Voir si ça marche

Clique sur **Jouer**. L'éditeur compile tes scripts avec ce que tu as déclaré. Si un module manque, le **Journal** (le panneau qui affiche les messages de l'éditeur et du jeu) le nomme.

Voici ce que tu lis au Journal quand un script contient `#include "NKMath/NkMath.h"` alors que NKMath n'est pas dans `scripts.modules` :

![Une ligne du Journal : « le module NKMath n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ». La ligne continue à droite, hors du cadre.](images/unkeny-modules-des-scripts-erreur.webp)

Si le message dit « le module NKX n'est pas déclaré par le projet », ajoute NKX à `scripts.modules`. Puis clique encore sur Jouer.

## Pour aller plus loin

### Les règles des chemins

Un chemin relatif part du dossier du projet. Un chemin avec `..` est refusé. Écris `%{depot}/...`, `%{projet}/...` ou un chemin absolu.

Les sources restent où elles sont : elles sont liées, jamais copiées. Ce ne sont pas des scripts : l'éditeur n'y cherche aucune classe et n'écrit rien à côté. Pour `scripts.modules`, le registre du dépôt (`config/modules.jenga`) donne les dépendances. Un dossier de `scripts.sources` compte tous ses `.cpp`, sous-dossiers compris.

Un script C++ voit l'ABI des scripts (`Unkeny/Script/NkUnkenyScriptABI.h`), le Contenu (les fichiers du projet) et les paquets.

### Ce que fait l'éditeur

La DLL des scripts (utilisée par Jouer et le rechargement à chaud) reçoit les dossiers d'en-têtes et les `NKENTSEU_X_STATIC_LIB` des modules. Elle reçoit aussi les sources des bibliothèques, gardées en objets : seuls les fichiers changés se recompilent. Les archives des modules, `Build/Lib/<config>-<système>/<Module>.lib`, suivent dans l'ordre de lien.

La configuration des archives est celle de l'éditeur (Debug ou Release), ou l'autre si elle seule est complète. Ses defines suivent (`_DEBUG DEBUG`, ou `NDEBUG`). Ainsi les structures gardent la même taille des deux côtés.

Un `.cpp` ou un `.h` d'une bibliothèque qui change relance la compilation, comme un script. Le workspace Jenga du projet (celui que NKCode ouvre) reçoit les mêmes sources et les mêmes defines.

### Ce que fait le jeu exporté

Les sources et leurs dossiers d'en-têtes partent dans le workspace du jeu (`UNKENY_JEU["scripts"]` et `["inclure"]`). Jenga les compile pour chaque cible, Android compris. Un module déclaré que le joueur ne lie pas déjà va dans `UNKENY_JEU["modules"]`, et son `.jenga` est inclus.

### Les erreurs nommées

Au Journal, une seule fois :

- un module inconnu du registre : « module « NKFoo » inconnu du registre ... » ;
- une archive pas encore construite : « l'archive du module « NKX » n'est pas construite ... construis-le une fois » ;
- un chemin `..`, un dossier ou un fichier introuvable.

Après une compilation qui échoue, chaque `#include "NKX/..."` introuvable est aussi signalé. Il vise un module du registre que le projet ne déclare pas : « le module NKX n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ».

### La preuve

`UnkenyEditor --banc-modules-scripts` joue cinq épreuves.

- (m1) NKContainers et NKMath dans un script, joué.
- (m2) Le même script sans déclaration : l'erreur nommée.
- (m3) Une bibliothèque du projet hors du Contenu, puis (m3b) son `.cpp` modifié, recompilé et rechargé.
- (m4) Les refus nommés.
- (m5) Le cœur de NKORA (`Labo/NKORA/src`, lié et non copié) joue une partie Classique entière entre quatre IA.

Les contre-épreuves (`NK_WS_MUTATION`) sont `cpp-declaration-ignoree` (l'éditeur d'avant) et `cpp-sans-explication`.

### Jouer un projet sans fenêtre

`UnkenyEditor --projet=<dossier> --jouer-essai=<trames> [--arret=<texte>]` ouvre ton projet. Il compile ses scripts comme le bouton Jouer, avec les modules et les bibliothèques du `.nkprojet`. Il joue la scène à 60 trames par seconde et écrit chaque ligne du Journal sur la sortie (`[journal] ...`).

Il s'arrête après `<trames>` trames, ou dès qu'une ligne contient `<texte>`. Le code de sortie est 0 si tout a compilé, sans faute de script et, avec `--arret`, si le texte est venu. Il vaut 1 sinon, et 2 si le projet ne s'ouvre pas. C'est le banc de ton jeu, en intégration continue comme sur ta machine.

Exemple : `Labo/NKORA_Unkeny/outils/banc_coup_par_coup.sh 237 <dossier>` joue une partie de NKORA deux fois à la même graine. Il la joue par le cœur seul, puis dans Unkeny, et compare les deux déroulements ligne à ligne : 746 lignes identiques à la graine 237. Avec la règle faussée `nkora-regle-faussee`, l'écart apparaît dès la première prise.

Un 4e argument choisit la partie jouée dans Unkeny.

- `immediat` : la partie entière au premier pas.
- `anime` : le plateau en 2.5D, le dé `NkDe2D` qui roule et se pose sur la face tirée par les règles, les pions qui glissent, quatre IA.
- `doigt` : Rouge tenu par un humain, joué par un doigt simulé qui passe par le même code que le vrai doigt.

Les deux modes animés vérifient aussi que chaque dé s'est posé sur la face des règles (« DES : CONFORMES 414/414 »). Les contre-épreuves sont `nkora-de-libre` (la face n'est plus imposée) et `nkora-prise-a-plat` (le doigt prend les pions sans la projection 2.5D).

### Les ABI de l'APK Android

Le jeu exporté pour Android porte par défaut arm64-v8a (les téléphones) et x86_64 (l'émulateur). Pour un APK de téléphone, ou pour les anciens téléphones 32 bits, donne la liste à la construction : `UnkenyEditor --construire=android --profil=expedition --abis=arm64-v8a ...` (ou `--abis=arm64-v8a,armeabi-v7a`).

Sans `--abis=`, la variable `NK_UNKENY_ABIS` (même forme) est lue, sinon les deux par défaut. L'éditeur écrit la liste dans `UNKENY_JEU["abis"]`, que `Applications/UnkenyPlayer/UnkenyPlayer.jenga` lit en premier. Une ABI inconnue est refusée (code 2), pas devinée.

UNE SEULE ABI : Jenga ignore une liste d'une seule ABI et prendrait celle de la machine (x86_64). L'éditeur nomme donc l'ABI dans la plateforme de Jenga (`--platform android-arm64`, `android-arm`, `android-x86_64` ou `android-x86`). Il le fait pour la construction ET pour le paquet. Le Journal le dit : « ABI Android : arm64-v8a (plateforme Jenga android-arm64) ».

Le paquet Release est signé par la clé de débogage de la machine (`~/.android/debug.keystore`, par Jenga). C'est bon pour un essai, pas pour le Play Store. armeabi-v7a ne se construit pas encore : Jenga compile tout l'espace de travail au niveau d'API 21 (il ne lit le `androidminsdk(24)` du joueur que pour le manifeste). En 32 bits, à ce niveau, le NDK cache `fseeko` et `ftello` que NKLua appelle.

### Le journal des scripts sur Android

Sur Android, le joueur envoie lui-même le journal des scripts (`Print`) à `adb logcat`, sous la forme `[script] [<entité>] <ligne>`. Un script n'a rien à ajouter : écrire aussi par `logger` doublerait chaque ligne.

Exemple : `adb logcat -d | grep -F "[Partie] [nkora]"` lit le déroulement de `Labo/NKORA_Unkeny`.
