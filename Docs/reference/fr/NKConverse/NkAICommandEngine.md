---
classe: NkAICommandEngine
---
# NkAICommandEngine

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Description

Le moteur par commande calcule nos modèles (moteur = nkinfer aujourd'hui) en lançant un programme à chaque demande.

**Le gabarit** : le champ `commandTemplate`, sinon la variable `NK_IA_MOTEUR_<MOTEUR>`, sinon la ligne `moteur.<moteur> = `
de `reglages.txt`. Ses trous :

- `{invite}` : le fichier écrit pour lui ;
- `{sortie}` : le fichier qu'il écrit ;
- `{poids}` : les poids (ceux de la base pour un adaptateur) ;
- `{adaptateur}`, `{modele}`, `{tokens}`, `{contexte}`.

**Le format de l'invite** : le champ `format`, sinon `NK_IA_MOTEUR_<MOTEUR>_FORMAT`, sinon la ligne
`moteur.<moteur>.format = ` :

- « texte » (le défaut) : l'invite est la conversation en texte, la sortie est la réponse entière (comme
  NK_ProviderKind_Process) ;
- « questions » (NKBoltTrain --repondre) : l'invite est « 1 | fr | discuter | <question> » (l'échange d'avant en
  « q => r => q »), la sortie est « 1 | <réponse> » (sauts de ligne échappés en « \n »).
