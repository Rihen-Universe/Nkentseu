---
titre: Mettre à jour NKCode et Jenga
resume: Le sous-menu Aide > Mettre à jour : en ligne, depuis un dossier ou un zip quand le réseau est coupé, revenir à la version d'avant, et mettre à jour Jenga seul.
ordre: 80
cles: mettre à jour mise à jour version en ligne dossier zip manifeste revenir précédente jenga redémarrer sha-256 hors ligne
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Tout se passe dans le menu **Aide > Mettre à jour**. Il contient quatre entrées principales ; à partir de la version 1.9.4, il en montre d'autres pendant une mise à jour (Mettre en pause, Reprendre, Arrêter). Tu peux mettre à jour NKCode sans toucher à Jenga, et Jenga sans toucher à NKCode.

![Le sous-menu Mettre à jour du menu Aide : En ligne, Mettre à jour depuis un dossier ou un zip, Revenir à la version précédente, Mettre a jour Jenga.](images/maj.webp)

Sur l'image : **1** En ligne ; **2** depuis un dossier ou un zip ; **3** revenir à la version précédente ; **4** mettre à jour Jenga.

## En ligne

![Le chemin d'une mise à jour en ligne : lire la liste, télécharger, vérifier, redémarrer, nouvelle version.](images/maj-chemin.webp)

Le chemin se lit de gauche à droite. À l'étape **3**, une archive qui ne correspond pas est refusée : rien n'est installé.

C'est le chemin normal. L'entrée **En ligne** montre l'état à côté de son nom.

1. Clique sur **En ligne**. NKCode lit la liste des versions publiées.
2. S'il existe une version plus récente, l'entrée le dit : « Version x.y.z disponible ». NKCode la **télécharge en arrière-plan** : tu continues à travailler. L'entrée montre le pourcentage, la taille et le temps restant ; un clic dessus ouvre le détail.
3. NKCode **vérifie** l'archive : sa taille, puis son empreinte SHA-256. Une archive qui ne correspond pas à ce qui est annoncé est refusée, et rien n'est installé.
4. Quand tout est prêt, l'entrée devient **Redémarrer pour mettre à jour (x.y.z)**. Clique dessus quand tu veux.
5. Si tu as des fichiers modifiés, NKCode demande : **Enregistrer et redémarrer**, ou **Redémarrer sans enregistrer**.
6. NKCode redémarre dans la nouvelle version, et te le dit.

Par défaut, NKCode cherche aussi une mise à jour **au démarrage**. Tu peux couper cela dans **Réglages**, rubrique **Mises à jour**.

Si tu es hors ligne, NKCode le dit, puis il réessaie au prochain démarrage.

### Mettre en pause, reprendre, arrêter (à partir de la version 1.9.4)

Une mise à jour qui a commencé ne t'oblige plus à attendre.

Pendant le téléchargement, deux boutons apparaissent en bas à droite, à gauche de « Mise à jour 42 % ». Les mêmes gestes sont dans **Aide > Mettre à jour**.

- **Mettre en pause** : le téléchargement s'arrête. Ce qui est déjà arrivé est gardé. Le pied affiche « Mise à jour en pause 42 % ».
- **Reprendre** : le téléchargement continue là où il s'était arrêté. Il ne recommence pas depuis le début.
- **Arrêter** : la mise à jour s'arrête. Rien n'est installé. Ce qui est déjà téléchargé est gardé : l'entrée **En ligne** dit « arrêtée, un clic la reprend », et un clic dessus reprend au même endroit.

Tu peux aussi fermer NKCode pendant une pause : au prochain lancement, le téléchargement reprend où il en était.

Pendant la vérification de l'archive, **Arrêter** prend effet à la fin de la vérification (quelques secondes). NKCode te le dit.

Pour repartir de zéro, choisis **Effacer le téléchargement gardé** dans le même menu. L'entrée est grisée quand il n'y a rien à effacer ou qu'une mise à jour est en cours.

Si la version publiée a changé entre l'arrêt et la reprise, NKCode ne continue pas l'ancien téléchargement : il recommence avec la nouvelle archive.

### Quand NKCode ne peut pas se mettre à jour tout seul

- Si NKCode est dans un dossier qu'il ne peut pas modifier (par exemple `Program Files`), il le dit. L'entrée ouvre alors la page de la publication : télécharge la nouvelle version et installe-la toi-même.
- Une version de développement ne se met pas à jour automatiquement.

## Depuis un dossier ou un zip

Utilise **Mettre à jour depuis un dossier ou un zip…** quand le réseau est coupé, ou trop lent pour le téléchargement.

1. Sur une autre machine, ou plus tard, récupère depuis la page des publications le fichier `NKCode-win64.zip` **et** le fichier `manifeste.json`. Mets-les dans le même dossier.
2. Clique sur l'entrée. Une boîte te demande de choisir le **zip** (avec son `manifeste.json` à côté) ou le **dossier** qui contient les deux.
3. Clique sur **Mettre à jour**.

NKCode applique les mêmes vérifications qu'en ligne : le `manifeste.json` doit exister, la taille et l'empreinte doivent correspondre. Sinon il refuse, et rien n'est installé.

### Si une mise à jour est déjà en cours (à partir de la version 1.9.4)

Tu peux choisir un zip pendant qu'une mise à jour en ligne se télécharge, par exemple parce que le réseau est trop lent. NKCode pose alors une question : « Arrêter la mise à jour en cours et utiliser ce paquet ? »

- **Arrêter et utiliser ce paquet** : le téléchargement en ligne s'arrête et NKCode suit le paquet que tu as choisi.
- **Laisser finir** : rien ne change. NKCode te dit : « Une mise à jour est déjà en cours, attends sa fin ou annule-la. »

Avant la version 1.9.4, ce choix était ignoré sans message.

Quand une mise à jour est déjà prête, l'entrée est grisée : il ne reste qu'à redémarrer.

## Revenir à la version précédente

Quand NKCode a été mis à jour, il garde la version d'avant. L'entrée **Revenir à la version précédente (x.y.z)** apparaît alors, avec le numéro de cette version. Clique dessus si la nouvelle version te gêne. NKCode redémarre dans l'ancienne, et te le dit. La nouvelle reste disponible.

Tant qu'une vérification ou un téléchargement tourne, l'entrée est grisée. Passe la souris dessus : elle dit pourquoi.

## Mettre à jour Jenga

L'entrée **Mettre a jour Jenga** met à jour **Jenga seul**, sans réinstaller NKCode. C'est un petit téléchargement. Son état s'affiche à côté du nom.

Pourquoi une entrée à part ? Un Jenga trop vieux ne se plaint pas : il construit, mais il ne connaît pas les mots qu'un fichier `.jenga` récent emploie. L'erreur ne dit alors jamais « Jenga ». Si une construction échoue sans raison claire, mets Jenga à jour.

La version de Jenga utilisée s'affiche dans la barre d'état, en bas.

> [!attention] Problème connu
> Dans le menu, le nom de cette entrée s'écrit « Mettre a jour Jenga », sans accent sur le « a ».

## Savoir quelle version tu as

**Aide > À propos de NKCode** donne la version et la date de construction. Les **Notes de version**, dans le menu Aide, listent ce qui a changé.
