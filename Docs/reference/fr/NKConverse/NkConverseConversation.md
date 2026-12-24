---
classe: NkConverseConversation
---
# NkConverseConversation

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Membres

### `BatirInvite`

L'INVITE DE CONVERSATION. Publique parce que la sonde veut pouvoir
la LIRE : une invite qu'on ne peut pas inspecter est une invite
qu'on croit sur parole.

⚠️ ELLE NE DEMANDE PAS DE DOCUMENT, ET C'EST TOUT L'INTERET. Elle
demande de POSER DES QUESTIONS et de resumer des besoins. C'est
la difference entre `DesignAI::BuildPrompt` (qui exige un
`nkuidoc` et rejette tout le reste) et celle-ci : ici, du texte
libre est la bonne reponse.

### `Envoyer`

ENVOYER. Ajoute le tour humain, demande au dorsal, ajoute le tour
IA. Rend faux avec `erreur` remplie si le dorsal refuse.

⚠️ SUR REFUS, LE TOUR HUMAIN RESTE ET AUCUN TOUR IA N'EST AJOUTE.
Retirer ce que l'utilisateur vient de taper parce que le modele
n'a pas repondu lui ferait perdre sa phrase — et un tour IA vide
ferait croire que la machine a repondu « rien ».
