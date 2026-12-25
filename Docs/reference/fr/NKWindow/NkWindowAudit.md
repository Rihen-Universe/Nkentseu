---
classe: NkWindowAudit
---
# NkWindowAudit

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Audit des réglages de fenêtre : un réglage demandé mais non tenu par le dorsal sort au journal en refus nommé, jamais en silence.

## Description

```text
NkWindowAudit.h
CE QUI NE PEUT PAS AGIR DOIT LE DIRE.
`NkWindowConfig` promet vingt-cinq réglages. Aucun dorsal ne les tient tous —
et c'est normal : un téléphone n'a pas de barre de titre, `xdg-shell` n'a pas
de « toujours au-dessus ». Ce qui n'est PAS normal, c'est qu'un réglage non
tenu s'accepte en SILENCE : l'utilisateur pose `resizable = false`, voit sa
fenêtre se redimensionner quand même, et cherche l'erreur chez lui. Une
propriété qui s'accepte sans agir est pire qu'une propriété absente —
l'absence se voit à la compilation, le silence se paie en heures perdues.
Chaque dorsal appelle donc `NkWindowAuditConfig` dans son `Create`, en
déclarant ce qu'il TIENT et ce qui est SANS OBJET chez lui. Tout le reste,
s'il a été demandé, sort au journal sous forme de REFUS NOMMÉ.
⚠️ RÈGLE DU REFUS : il ne se déclenche QUE si la valeur demandée diffère du
   défaut. Une application qui ne touche à rien ne doit pas voir une page
   d'avertissements au démarrage ; le journal ne parle que de ce qui a été
   *demandé* et ne sera pas *livré*. Et il ne parle QU'UNE FOIS par propriété
   et par processus : dix fenêtres identiques ne font pas dix lignes.
La table de vérité complète (propriété × dorsal) vit dans
`wiki/Runtime/NKWindow/Proprietes-par-dorsal.md`.
```

## Exemple compilé

`Docs/exemples/Runtime/NKWindow/surface_et_reglages.cpp` : compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée au fichier `.attendu` voisin.
