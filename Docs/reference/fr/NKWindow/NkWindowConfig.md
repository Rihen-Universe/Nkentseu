---
classe: NkWindowConfig
---
# NkWindowConfig

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Configuration de création d'une fenêtre : position, taille, comportement, apparence, identité, mobile et web.

## Description

```text
NkWindowConfig.h
Configuration de création de fenêtre.
Changement par rapport à la version précédente :
  → Ajout du champ `surfaceHints` (NkSurfaceHints).
    Ce champ est optionnel. Laisser vide pour Vulkan, DirectX, Metal,
    Software, EGL. Rempli automatiquement par
    NkGraphicsContextFactory::PrepareWindowConfig() pour OpenGL/GLX.

LE CONTRAT TAILLE / POSITION — ecrit le 25/09/2026, apres un defaut qui a
vecu des mois : `SetSize(GetSize())` n'etait PAS l'identite, et la fenetre
des editeurs grossissait de +16 px en largeur et +39 en hauteur A CHAQUE
LANCEMENT (ils sauvent leur geometrie a la fermeture et la restaurent au
demarrage). Signature d'un cote qui parle CLIENT et d'un autre FENETRE.
  LA TAILLE EST TOUJOURS LA ZONE **CLIENT** — la surface ou l'on dessine,
  sans barre de titre ni bordure.
    `width` / `height`, `minWidth` / `minHeight`, `maxWidth` / `maxHeight`,
    `NkWindow::GetSize()`, `NkWindow::SetSize()`.
    C'est aussi la taille de la swapchain : demander 1280x720 donne
    1280x720 pixels a peindre, sur toutes les plateformes.
  LA POSITION EST TOUJOURS LE COIN HAUT-GAUCHE DE LA **FENETRE** — cadre
  compris, parce que c'est le seul point que l'utilisateur voit et que le
  systeme sait placer.
    `x` / `y`, `NkWindow::GetPosition()`, `NkWindow::SetPosition()`.
Consequences a connaitre :
  • `SetSize(GetSize())` est une IDENTITE. Dix cycles ne deplacent rien.
    C'est le critere que mesure `NkWindowSonde` (essai G).
  • une fenetre SANS CADRE a fenetre == client : la conversion ne doit
    RIEN ajouter, et c'est la garde qui manquait aux deux tiers des sites.
  • la conversion client -> fenetre n'existe qu'a UN endroit par dorsal.
    Si vous en ecrivez une deuxieme, vous reintroduisez ce defaut.
NkWindowConfig
⚠️ TOUS CES REGLAGES NE SONT PAS TENUS PAR TOUS LES DORSAUX, et c'est
   ecrit noir sur blanc : `wiki/Runtime/NKWindow/Proprietes-par-dorsal.md`
   donne la table de verite propriete x dorsal (agit / silence / refus
   nomme / sans objet). Elle existe parce qu'un utilisateur a pose
   `resizable = false`, vu sa fenetre se redimensionner quand meme, et
   cherche l'erreur chez lui pendant que le defaut etait chez nous.
⚠️ DEPUIS LE 25/09/2026, UN REGLAGE NON TENU LE DIT. Si la valeur
   demandee differe du defaut et que le dorsal ne l'honore pas, un REFUS
   NOMME sort au journal, une fois, avec le nom du champ et celui de la
   plateforme (voir `NkWindowAudit.h`). Si votre reglage ne produit rien
   et que le journal est muet, le defaut est ailleurs que dans ce struct.
⚠️ UN ACCESSEUR DECRIT LE MONDE, PAS NOTRE MEMOIRE. `IsAlwaysOnTop()`,
   `GetOpacity()`, `IsClickThrough()` rendent ce que la fenetre EST — donc
   `false` / `1.0` / `false` la ou la propriete n'a pas ete appliquee, et
   la ou il n'y a pas (ou plus) de fenetre native.
```
