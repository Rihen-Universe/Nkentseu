---
titre: Chercher et remplacer
resume: Chercher dans un fichier, dans tout le workspace, un fichier ou une commande avec Ctrl+K, la palette de commandes, et remplacer en sûreté.
ordre: 35
cles: chercher rechercher remplacer ctrl f ctrl h ctrl shift f ctrl k palette expression régulière casse mot entier fichier aller
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

Il y a quatre façons de chercher dans NKCode. Choisis selon ce que tu cherches.

| Je cherche… | J'utilise | Touches |
|---|---|---|
| un mot dans le fichier ouvert | la bulle de recherche | Ctrl+F |
| un mot dans tous les fichiers | la vue Recherche | Ctrl+Maj+F |
| un fichier, un symbole ou une commande | la barre du haut | Ctrl+K |
| une commande de NKCode | la palette | Ctrl+P |

## Dans le fichier ouvert

**Ctrl+F** ouvre la bulle de recherche, en haut à droite de l'éditeur. Tape ton texte : les occurrences s'affichent. Deux boutons règlent la recherche : **Aa** respecte la casse, **ab** ne cherche que le mot entier. **F3** va à l'occurrence suivante, **Maj+F3** à la précédente. **Échap** ferme la bulle.

**Ctrl+H** ajoute le champ **Remplacer** : tu remplaces une occurrence à la fois, ou toutes d'un coup.

**Ctrl+G** va à une ligne : tape le numéro, puis Entrée.

## Dans tout le workspace

![Le panneau Recherche : le motif en haut avec les boutons Aa, ab et .*, le champ Remplacer dessous, puis les résultats rangés par fichier.](images/recherche.webp)

Le bouton **Recherche** de la colonne de gauche ouvre la recherche dans tous les fichiers du workspace. **Ctrl+Maj+F** fait la même chose.

1. Tape ce que tu cherches. Les résultats arrivent pendant la frappe. **Entrée** cherche tout de suite.
2. Règle la recherche avec les boutons du champ : **Aa** respecte la casse, **ab** cherche le mot entier, **.\*** lit ton texte comme une **expression régulière**. Le bouton **…** choisit les fichiers à inclure ou à exclure, par exemple `*.h` ou `src/**`.
3. Chaque ligne trouvée montre le passage surligné. Un clic ouvre le fichier à cette ligne.

NKCode ne fouille pas les fichiers binaires, ni les dossiers `Build` et `.git`, ni ce que ton `.gitignore` écarte.

### Remplacer partout

Le chevron à gauche du champ ouvre le champ **Remplacer** (**Ctrl+Maj+H** aussi). Tu remplaces une occurrence, tous les résultats d'un fichier, ou tout. Avant que tu valides, l'ancien texte apparaît barré à côté du nouveau : relis-le. Dans une expression régulière, `$1` désigne le premier groupe entre parenthèses.

## Un fichier, un symbole ou une commande

**Ctrl+K** met le clavier dans la barre **Rechercher partout…**, en haut de la fenêtre. Tape une partie du nom d'un fichier, d'un symbole ou d'une commande, choisis avec les flèches, valide avec Entrée. **Échap** quitte la barre.

## La palette de commandes

**Ctrl+P** ouvre la palette : toutes les commandes de NKCode, à chercher par leur nom, par exemple « Construire », « Formater le document » ou « Capture ». Les commandes qui ont un raccourci le montrent à droite. **Échap** referme la palette.

## Renommer un nom dans tout le projet

Pour changer le nom d'une fonction ou d'une variable partout, ne cherche pas et ne remplace pas : mets le curseur sur le nom et appuie sur **F2**. La boîte **Renommer** remplace l'ancien nom par le nouveau dans tout le workspace.
