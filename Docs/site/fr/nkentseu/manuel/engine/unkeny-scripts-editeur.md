---
titre: Unkeny : les scripts dans l'éditeur (ouvrir, glisser, choisir)
resume: Ouvrir un script dans NKCode sans jamais lancer deux NKCode pour le même projet, glisser un script du Contenu sur une entité, choisir dans une liste « Ajouter un script » filtrée, et reconnaître les scripts dans le Contenu. Compiler un Blueprint (F5, sans écrire) et l'enregistrer (Ctrl+S), même en erreur.
ordre: 46
menu: Scripts dans l'éditeur
rubrique: scripts
cles: unkeny éditeur script nkcode instance unique tube ouvrir glisser déposer entité outliner ajouter un script filtre défilement contenu type lua python cs angelscript cpp blueprint compiler enregistrer f5 ctrl+s erreur fermer non enregistré
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen

Page refaite sur le modèle de unkeny-guide-essai (07/12/2026) : de vraies captures de l'éditeur, chacune juste après la phrase qu'elle montre. Les anciennes animations sont retirées de l'affichage ; leurs fichiers restent dans images/ :
- ![Animation : un script glissé depuis le panneau Scripts sur l'objet Joueur s'y attache.](images/unkeny-scripts-editeur-glisser.svg)
  Raison : un schéma animé, pas l'interface ; la vraie capture du glisser, plus bas, montre l'étiquette qui s'affiche.
- ![Animation : un objet déplacé revient à sa place quand tu appuies sur Ctrl+Z.](images/unkeny-annuler-ctrl-z.svg)
  Raison : même schéma ; la page n'en a plus besoin, Ctrl+Z est dit en une phrase.
-->

# Les scripts dans l'éditeur

Cette page t'apprend à ouvrir un script, à le poser sur un objet de ta scène, et à le compiler.

Un **script** est un petit programme qui donne un comportement à un objet. Unkeny accepte six sortes : C++, Lua, Python, C#, AngelScript et **Blueprint** (un script qu'on dessine avec des blocs).

## Où sont tes scripts

Tes scripts sont dans le **Contenu** (le panneau du bas, qui montre les fichiers de ton projet). Ouvre le dossier Scripts : chaque script a une icône et un type écrit dessous, comme « Script Lua » ou « Blueprint ».

![Le dossier Scripts du Contenu : chaque tuile est un script, avec son type écrit dessous.](images/unkeny-scripts-editeur-contenu.webp)

## Ouvrir un script

Fais un double-clic sur un script texte. Il s'ouvre dans NKCode (l'éditeur de code de la famille Nkentseu), à la bonne ligne.

NKCode garde une seule fenêtre par projet. Si elle est déjà ouverte, le script y arrive et la fenêtre passe devant. Deux doubles-clics rapides ne font jamais deux fenêtres.

## Poser un script sur un objet

Prends un script dans le Contenu et lâche-le sur un objet. Lâche-le dans la vue, ou sur sa ligne de l'**Outliner** (la liste des objets de la scène). Pendant que tu glisses, une étiquette dit ce qui va se passer.

![Pendant le glissé d'un script Lua sur Joueur, l'étiquette dit « déjà posé sur cette entité ».](images/unkeny-scripts-editeur-glisser.webp)

Une seule annulation, Ctrl+Z, retire le script posé. Si tu lâches dans le vide, rien n'est posé.

Tu peux aussi passer par les **Détails** (le panneau de droite, qui montre l'objet choisi). Choisis l'objet, clique sur **+ Ajouter**, puis ouvre « Scripts et Blueprints ». Tape quelques lettres pour filtrer la liste.

![Les Détails de Joueur : le bouton « + Ajouter » et la ligne « Scripts et Blueprints » sont encadrés.](images/unkeny-scripts-editeur-ajouter.webp)

## Compiler et enregistrer un Blueprint

Ce sont deux gestes différents. **Compiler** (F5) vérifie ton graphe et l'applique tout de suite à la partie, sans écrire le fichier. Le message dit « Compilé (non enregistré) ».

**Enregistrer** (Ctrl+S) écrit le fichier. Un Blueprint en erreur s'enregistre quand même : ton travail n'est jamais perdu. Le message dit alors « Enregistré avec erreurs ».

Si tu fermes un Blueprint non enregistré, une boîte te demande : Enregistrer, Ne pas enregistrer ou Annuler.

## Pour aller plus loin

### Les enfants suivent le parent compilé

Quand tu compiles un Blueprint parent, ses enfants se recompilent contre cette version, sans qu'aucun fichier ne bouge. « Ne pas enregistrer » à la fermeture du parent rend la version du disque au parent et à ses enfants. Le jeu exporté lit toujours la version enregistrée.

### Comment NKCode reçoit le script

Chaque NKCode qui a un dossier ouvert écoute sur un tube nommé (un canal local) propre à ce dossier (`Applications/NKCode/src/NKCode/Shell/NkInstanceUnique.h`). L'éditeur calcule le même nom et lui écrit la demande (`Applications/UnkenyEditor/src/Script/NkEditeurNKCodeUnique.h`), sans jamais bloquer l'image. Après 20 secondes sans réponse (un NKCode d'avant la 1.7.2), le script s'ouvre par un nouveau lancement et le Journal le dit.

### Les bancs

- `UnkenyEditor --banc-nkcode-unique` : deux puis dix ouvertures du même projet font un seul lancement ; contre-épreuves `NK_WS_MUTATION=nkcode-un-lancement-par-ouverture` et `nkcode-tube-faux`.
- `UnkenyEditor --banc-glisser-script` : contre-épreuve `NK_WS_MUTATION=depot-script-ignore`.
- Règle : la liste « Ajouter un script » des Détails montre au plus 8 rangées de deux scripts (`kLignesMax = 8u` dans `NkEditeurDetails.cpp`). Au-delà, elle défile à la molette et une barre apparaît. Avec peu de scripts, tu ne vois pas cette limite.
- `UnkenyEditor --banc-liste-scripts` : la liste des Détails reste de la même hauteur pour 10, 100 et 1 000 scripts ; contre-épreuve `NK_WS_MUTATION=liste-scripts-sans-borne`.
- `UnkenyEditor --banc-bp-enregistrer` : F5 laisse le `.nkbp` inchangé, Ctrl+S l'écrit, un Blueprint en erreur est écrit puis relu en erreur, la fermeture demande. Ses contre-épreuves (`NK_WS_MUTATION=`) vont de `s0_compiler_ecrit` à `s0_ecrire_avec_le_compile`.

Dans le Contenu, les six sortes ont le type « Script » (`.lua`, `.py`, `.cs`, `.as`, `.cpp`, `.h`, `.hpp`, `.nkbp`), contre-épreuve `NK_WS_MUTATION=contenu-scripts-fichier`. Avant le 03/12/2026, Compiler écrivait aussi le fichier.
