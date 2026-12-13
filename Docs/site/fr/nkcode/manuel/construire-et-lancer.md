---
titre: Construire, lancer et déboguer avec Jenga
resume: Choisir la cible, construire, lancer, déboguer, lire les erreurs, lancer les tests, et construire pour le web et pour un téléphone.
ordre: 60
cles: construire lancer démarrer déboguer jenga cible projet configuration debug release plateforme compilateur sortie problèmes tests nettoyer reconstruire point d'arrêt web mobile android apk
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

NKCode ne compile pas lui-même : il demande à **Jenga** de le faire, puis il te montre le résultat. Tout ce chapitre suppose qu'un workspace avec un fichier `.jenga` est ouvert. Voir [Ouvrir ou créer un projet](@/manuel/ouvrir-un-projet).

## Choisir la cible

![La barre de construction : la pilule de cible, Démarrer, Déboguer, Construire, Reconstruire tout, Nettoyer et Tests.](images/barre-construire.webp)

Sur l'image, de gauche à droite : **1** la pilule de cible ; **2** Démarrer ; **3** Déboguer ; **4** Construire ; **5** Reconstruire tout ; **6** Nettoyer ; **7** Tests.

La **pilule de cible**, dans la barre du haut, dit ce que **Démarrer** va construire et lancer. Un clic l'ouvre. Elle propose quatre choix :

- le **projet** : un workspace en contient parfois plusieurs, comme une bibliothèque, un outil et un jeu. Choisis celui à construire, ou tous ;
- la **configuration** : **Debug** pour chercher les erreurs (points d'arrêt, vérifications), **Release** pour la vitesse, ou les deux à la suite ;
- la **plateforme** : Windows, Linux, Android, Web… et le processeur visé (x86_64, arm64). Jenga construit pour ce couple ;
- le **compilateur** que Jenga emploie. **Auto** prend le meilleur qu'il a trouvé sur ta machine.

Échap referme le sélecteur, et la pilule montre ton choix. NKCode le garde avec le workspace.

## Construire

Le **marteau** (ou **Ctrl+B**) compile la cible choisie avec Jenga. Le panneau du bas montre chaque étape et chaque erreur. Dans un terminal, la même chose s'écrit `jenga build`.

## Démarrer

Le **triangle vert** (ou **Ctrl+R**) reconstruit ce qui a changé, puis lance ton programme. Ce que ton programme écrit arrive dans le panneau **Sortie**. L'entrée **Arrêter** du menu **Exécuter** arrête la construction ou le programme lancé par NKCode.

## Déboguer

**F5** lance ton programme sous le débogueur (`jenga gdb`), avec tes points d'arrêt. Pose un point d'arrêt avec un clic dans la gouttière de l'éditeur, ou avec **F9** sur la ligne. Le menu **Déboguer** propose aussi **Déboguer et exécuter aussitôt**, **Basculer le point d'arrêt** et **Supprimer tous les points d'arrêt**.

## Les autres boutons

| Bouton | Ce qu'il fait |
|---|---|
| **Reconstruire tout** | Nettoie, puis recompile toute la cible. Utile quand un changement ne semble pas pris. |
| **Nettoyer** | Efface les objets et les programmes de la cible. |
| **Tests** | Construit, puis lance les tests du projet. Les résultats s'ouvrent dans une fenêtre. Le bouton reste éteint s'il n'y a aucun test. |

Le menu **Exécuter** contient les mêmes gestes avec leurs noms complets : **Exécuter**, **Arrêter**, **Construire**, **Recompiler de zéro**, **Nettoyer**, **Exécuter les tests**, et **Extraire un kit…**.

## Lire la sortie et les problèmes

![Le panneau Problèmes ouvert : le filtre, les compteurs d'erreurs et d'avertissements, la liste par fichier et le nombre d'erreurs dans la barre d'état.](images/problemes-panneau.webp)

Sur l'image : **1** le filtre ; **2** le nombre d'erreurs et d'avertissements ; **3** la liste, groupée par fichier ; **4** le bouton du panneau, avec le total ; **5** les erreurs, rappelées dans la barre d'état.

Les deux panneaux se trouvent dans la petite bande en bas à gauche.

- **Sortie** : le journal de Jenga (chaque fichier compilé, chaque erreur), et, dessous, ce que ton programme écrit quand **Démarrer** le lance.
- **Problèmes** : chaque erreur et chaque avertissement de la dernière construction, rangés par fichier. Un clic t'emmène à la ligne. Le champ filtre, et les boutons trient par gravité. Un badge compte les erreurs. **F8** va au problème suivant dans le code, **Maj+F8** au précédent.
- **Profilage** : ce que ton programme mesure (images par seconde, durées) pendant qu'il tourne.

Un seul panneau du bas est ouvert à la fois : la bande passe de l'un à l'autre.

## Construire pour le web

Le menu **Exécuter** contient **Web : servir un dossier ou ouvrir une adresse locale…**. Il ouvre le panneau Web.

1. Choisis un dossier : la sortie web d'un projet Jenga, ou n'importe quel site.
2. NKCode le sert sur `127.0.0.1`, jamais ailleurs. Tu l'arrêtes quand tu veux.
3. L'**Aperçu** montre la page dans NKCode.

Si un serveur tourne déjà, par exemple sur `http://127.0.0.1:3000`, donne son adresse : elle s'ouvre telle quelle. Pour un projet Jenga, `jenga run --platform web`, dans le terminal, fait la même chose en une commande.

## Construire pour un téléphone

Le menu **Exécuter** contient **Mobile : appareils, ABI et émulateurs…**. Il ouvre le panneau Mobile.

- Choisis le téléphone ou l'émulateur qui recevra ton application, et son architecture (ABI). Le bouton **Construire et lancer** fabrique l'APK (Android) ou le HAP (HarmonyOS), l'installe et le lance.
- Un téléphone branché en USB, avec le débogage USB activé, apparaît dans la liste, comme les émulateurs Android et HarmonyOS. Tu peux les démarrer, les arrêter et les supprimer.
- Le **certificat** signe l'application : celui de débogage pour essayer, le tien pour publier.
- Le panneau dit aussi ce qui manque pour construire (le SDK, le NDK) et comment l'installer.

Agrandis le panneau pour tout voir. La pilule d'appareil, à côté de la cible, change d'appareil sans rouvrir le panneau.

## Si la construction échoue

1. Ouvre le panneau **Problèmes** et lis la première erreur : les suivantes viennent souvent d'elle.
2. Essaie **Reconstruire tout**.
3. Vérifie la **pilule de cible** : le bon projet, la bonne plateforme, la bonne configuration.
4. Regarde si ton compilateur est détecté : **Accueil > Toolchains**.
5. Si Jenga semble trop vieux pour ton fichier `.jenga`, mets-le à jour : voir [Mettre à jour NKCode et Jenga](@/manuel/mettre-a-jour).
