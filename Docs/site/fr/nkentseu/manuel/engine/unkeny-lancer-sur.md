---
titre: Unkeny : lancer le jeu sur un téléphone, un émulateur ou le navigateur
resume: Après la construction pour Android ou pour le Web, Unkeny installe et démarre le jeu sur un téléphone branché, démarre un émulateur s'il dort, ou sert la page sur 127.0.0.1 et ouvre le navigateur, comme NKCode.
ordre: 45
menu: Lancer sur mobile ou web
rubrique: demarrer
cles: unkeny lancer sur téléphone android adb émulateur emulator avd web navigateur serveur local 127.0.0.1 apk installer
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

![Le bouton « Lancer sur » de l'éditeur envoie le même jeu vers un téléphone, un émulateur ou le navigateur.](images/unkeny-lancer-sur-cibles.svg)

## Ce que fait « Lancer sur »

Tu as construit ton jeu (fenêtre **Construire**) pour **Android** ou pour le **Web**. « Lancer sur » le met là où tu
veux le voir :

| La cible | Ce qu'Unkeny fait |
| --- | --- |
| Un téléphone branché | `adb install -r` de l'APK construit, puis `am start` de son activité |
| Un émulateur en marche | la même chose, sur sa série (`emulator-5554`...) |
| Un émulateur endormi (un AVD) | il le démarre, attend qu'il ait fini de démarrer, puis installe et lance |
| Le navigateur | un serveur local sert le dossier de la page, sur `127.0.0.1` seulement, puis le navigateur l'ouvre |

L'identifiant Android du jeu est lu dans le fichier `.jenga` que la construction a écrit : c'est celui que porte
l'APK. C'est celui que tu as choisi dans l'onglet **Application** de la fenêtre Construire (section Général, par
exemple `com.monstudio.monjeu`, retenu par le `.nkprojet` sous `app.identifiant`) ; si tu n'en as choisi aucun, c'est
`com.unkeny.<projet>`. Une fois le jeu publié sur Google Play, ne le change plus : Google Play y verrait un autre jeu.

## Depuis la fenêtre Construire

Quand la construction pour Android ou pour le Web a **réussi**, l'onglet **Journal** de la fenêtre Construire montre une
bande **Lancer sur**, entre le Journal et ses boutons :

1. La première ligne propose les cibles qui vont avec ta construction : pour un APK, chaque téléphone branché et chaque
   émulateur (« Émulateur : Pixel_7_API_34 (endormi) » s'il dort) ; pour le Web, le navigateur. Unkeny lit la liste
   tout seul la première fois ; **Actualiser** la relit (après avoir branché un téléphone, par exemple). Un téléphone
   qui n'a pas encore autorisé le débogage USB est montré grisé, avec son état.
2. Clique la cible, puis **Lancer sur** *ta cible* : la deuxième ligne dit ce qui se passe (« lancement… », puis
   l'adresse servie, ou « lancé sur emulator-5580 »), en vert si c'est fait, en rouge avec la raison sinon.

Rien n'attend dans l'éditeur : la lecture des appareils, le démarrage de l'émulateur et du serveur se font à côté,
et l'éditeur reste fluide. Un clic pendant qu'une de ces tâches tourne est refusé (une seule à la fois).
**Fermer la fenêtre arrête ce qu'elle a démarré** : le serveur web, et l'émulateur qu'elle a réveillé.

## Depuis la ligne de commande

```
UnkenyEditor --construire=android --scene=MaScene.nkscene --lancer-sur=emulator-5554
UnkenyEditor --construire=android --scene=MaScene.nkscene --lancer-sur=avd:Pixel_7_API_34
UnkenyEditor --construire=web --scene=MaScene.nkscene --lancer-sur=web
```

`--servir=N` garde le serveur web, ou l'émulateur démarré par Unkeny, N secondes (600 par défaut), puis les arrête.
Avec `NK_FENETRE_CACHEE=1`, l'émulateur démarre sans fenêtre et le navigateur ne s'ouvre pas.

## Où Unkeny trouve les outils

Comme NKCode : la variable `NK_UNKENY_ADB` (ou `NK_UNKENY_EMULATOR`, `NK_UNKENY_PYTHON`) impose un chemin ; sinon le
SDK Android, cherché dans `NK_MOB_SDK`, `ANDROID_HOME`, `ANDROID_SDK_ROOT`, `%LOCALAPPDATA%/Android/Sdk`, puis
`C:/Android/Sdk`. Le serveur web est `python -m http.server` (Python est déjà là pour Jenga).

Un outil absent n'arrête rien : Unkeny dit lequel manque et où il l'a cherché. Le navigateur reste toujours une cible.

## Ce qui est sûr

- Le serveur n'écoute que `127.0.0.1` : personne d'autre sur le réseau ne voit ton jeu.
- Unkeny n'arrête que ce qu'il a lancé : le serveur, ou l'émulateur qu'il a démarré (`adb emu kill`, puis son
  processus). Un émulateur que tu avais déjà ouvert reste ouvert.
- L'émulateur démarre avec `-no-audio` et `-gpu host` (le rendu logiciel peut se figer sous un jeu).
