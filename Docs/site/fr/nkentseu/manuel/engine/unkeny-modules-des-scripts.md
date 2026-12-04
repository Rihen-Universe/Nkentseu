---
titre: Unkeny : les modules et bibliothèques C++ des scripts
resume: Un projet déclare dans son .nkprojet les modules Nkentseu et les bibliothèques C++ dont ses scripts ont besoin ; l'éditeur (Jouer, rechargement à chaud) et le jeu exporté (PC, Android) les lient, et un module oublié est nommé au Journal.
ordre: 47
cles: unkeny scripts c++ modules nkentseu bibliothèque nkprojet scripts.modules scripts.sources scripts.inclure lier registre archive kernel nkcontainers nkmath nkora erreur nommée
---

# Les modules et bibliothèques C++ des scripts

Un script C++ d'Unkeny voit l'ABI des scripts (`Unkeny/Script/NkUnkenyScriptABI.h`), le Contenu et les paquets. Pour
qu'il se serve d'un module de Nkentseu (`NkVector`, `NkString`, `math::NkLcg32`...) ou d'une bibliothèque C++ du jeu
(les règles d'un jeu de société, par exemple), le projet le DÉCLARE dans son fichier `.nkprojet`.

## Ce qu'on écrit dans le .nkprojet

```
scripts.modules = NKContainers, NKMath
scripts.sources = %{depot}/Labo/NKORA/src/core; %{depot}/Labo/NKORA/src/rules
scripts.inclure = %{depot}/Labo/NKORA/src
```

- `scripts.modules` : des modules Nkentseu, par le nom de leur projet (NKContainers, NKMath, NKSerialization...).
  Leurs dépendances viennent seules : le registre du dépôt (`config/modules.jenga`) les donne.
- `scripts.sources` : des sources C++ compilées AVEC les scripts. Un dossier (tous ses `.cpp`, sous-dossiers compris)
  ou un fichier `.cpp`. Ce ne sont pas des scripts : l'éditeur n'y cherche aucune classe et n'écrit rien à côté.
- `scripts.inclure` : les dossiers d'en-têtes de ces sources.

On sépare par `;` ou `,`. Deux jetons : `%{depot}` (la racine du dépôt Nkentseu) et `%{projet}` (le dossier du projet).
Un chemin relatif part du projet. Un chemin avec `..` est refusé : écris `%{depot}/...`, `%{projet}/...` ou un chemin
absolu. Les sources restent où elles sont : elles sont liées, jamais copiées. Un projet qui ne déclare rien compile
exactement comme avant.

## Ce que l'éditeur en fait

- La DLL des scripts (Jouer, rechargement à chaud) reçoit les dossiers d'en-têtes, les `NKENTSEU_X_STATIC_LIB` des
  modules, les sources des bibliothèques (en objets gardés : seuls les fichiers changés se recompilent) et les
  archives des modules, `Build/Lib/<config>-<système>/<Module>.lib`, dans l'ordre de lien.
- La configuration des archives est celle de l'éditeur (Debug ou Release), ou l'autre si elle seule est complète ; ses
  defines suivent (`_DEBUG DEBUG`, ou `NDEBUG`), pour que les structures gardent la même taille des deux côtés.
- Un `.cpp` ou un `.h` d'une bibliothèque qui change relance la compilation, comme un script.
- Le workspace Jenga du projet (celui que NKCode ouvre) reçoit les mêmes sources et les mêmes defines.

## Ce que le jeu exporté en fait

Les sources et leurs dossiers d'en-têtes partent dans le workspace du jeu (`UNKENY_JEU["scripts"]` et `["inclure"]`) :
Jenga les compile pour chaque cible, Android compris. Un module déclaré que le joueur ne lie pas déjà va dans
`UNKENY_JEU["modules"]`, et son `.jenga` est inclus.

## Les erreurs nommées

Au Journal, une fois :

- un module inconnu du registre : « module « NKFoo » inconnu du registre ... » ;
- une archive pas encore construite : « l'archive du module « NKX » n'est pas construite ... construis-le une fois » ;
- un chemin `..`, un dossier ou un fichier introuvable.

Et après une compilation qui échoue, chaque `#include "NKX/..."` introuvable d'un module du registre que le projet ne
déclare pas : « le module NKX n'est pas déclaré par le projet. Ajoute-le à scripts.modules dans le .nkprojet ».

## La preuve

`UnkenyEditor --banc-modules-scripts` : (m1) NKContainers et NKMath dans un script, joué ; (m2) le même script sans
déclaration, l'erreur nommée ; (m3) une bibliothèque du projet hors du Contenu, puis (m3b) son `.cpp` modifié,
recompilé et rechargé ; (m4) les refus nommés ; (m5) le cœur de NKORA (`Labo/NKORA/src`, lié et non copié) joue une
partie Classique entière entre quatre IA. Contre-épreuves (`NK_WS_MUTATION`) : `cpp-declaration-ignoree` (l'éditeur
d'avant) et `cpp-sans-explication`.

## Jouer un projet sans fenêtre

`UnkenyEditor --projet=<dossier> --jouer-essai=<trames> [--arret=<texte>]` ouvre ton projet, compile ses scripts comme
le bouton Jouer (avec les modules et les bibliothèques que le `.nkprojet` déclare), joue sa scène à 60 trames par
seconde et écrit chaque ligne du Journal sur la sortie (`[journal] ...`). Il s'arrête après `<trames>` trames, ou dès
qu'une ligne contient `<texte>`. Code rendu : 0 si tout a compilé, sans faute de script et, avec `--arret`, si le texte
est venu ; 1 sinon ; 2 si le projet ne s'ouvre pas. C'est le banc de ton jeu, en intégration continue comme sur ta
machine.

Exemple : `Labo/NKORA_Unkeny/outils/banc_coup_par_coup.sh 237 <dossier>` joue une partie de NKORA deux fois à la même
graine, par le cœur seul puis dans Unkeny, et compare les deux déroulements ligne à ligne (746 lignes identiques à la
graine 237). Avec la règle faussée `nkora-regle-faussee`, l'écart apparaît dès la première prise.

Un 4e argument choisit la partie jouée dans Unkeny : `immediat` (la partie entière au premier pas), `anime` (le
plateau en 2.5D, le dé `NkDe2D` qui roule et se pose sur la face tirée par les règles, les pions qui glissent, quatre
IA) ou `doigt` (Rouge tenu par un humain, joué par un doigt simulé qui passe par le même code que le vrai doigt). Les
deux modes animés vérifient aussi que chaque dé s'est posé sur la face des règles (« DES : CONFORMES 414/414 »).
Contre-épreuves : `nkora-de-libre` (la face n'est plus imposée) et `nkora-prise-a-plat` (le doigt prend les pions sans
la projection 2.5D).

## Les ABI de l'APK Android

Le jeu exporté pour Android porte par défaut arm64-v8a (les téléphones) et x86_64 (l'émulateur). Pour un APK de
téléphone, ou pour les anciens téléphones 32 bits, donne la liste à la construction :
`UnkenyEditor --construire=android --profil=expedition --abis=arm64-v8a ...` (ou `--abis=arm64-v8a,armeabi-v7a`).
Sans `--abis=`, la variable `NK_UNKENY_ABIS` (même forme), sinon les deux par défaut. L'éditeur écrit la liste dans
`UNKENY_JEU["abis"]`, que `Applications/UnkenyPlayer/UnkenyPlayer.jenga` lit en premier ; une ABI inconnue est refusée
(code 2), pas devinée.

UNE SEULE ABI : Jenga ignore une liste d'une seule ABI et prendrait celle de la machine (x86_64). L'éditeur nomme donc
l'ABI dans la plateforme de Jenga (`--platform android-arm64`, `android-arm`, `android-x86_64` ou `android-x86`), pour
la construction ET pour le paquet ; le Journal le dit : « ABI Android : arm64-v8a (plateforme Jenga android-arm64) ».

Le paquet Release est signé par la clé de débogage de la machine (`~/.android/debug.keystore`, par Jenga) : bon pour
un essai, pas pour le Play Store. armeabi-v7a ne se construit pas encore : Jenga compile tout l'espace de travail au
niveau d'API 21 (il ne lit le `androidminsdk(24)` du joueur que pour le manifeste), et en 32 bits, à ce niveau, le NDK
cache `fseeko` et `ftello` que NKLua appelle.

## Le journal des scripts sur Android

Sur Android, le joueur envoie lui-même le journal des scripts (`Print`) à `adb logcat`, sous la forme
`[script] [<entité>] <ligne>` ; un script n'a rien à ajouter (écrire aussi par `logger` doublerait chaque ligne).
Exemple : `adb logcat -d | grep -F "[Partie] [nkora]"` lit le déroulement de `Labo/NKORA_Unkeny`.
