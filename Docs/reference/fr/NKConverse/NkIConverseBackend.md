---
classe: NkIConverseBackend
---
# NkIConverseBackend

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Membres

### `DerniereInvite`

⚠️ LES OCTETS REELLEMENT ENVOYES, ET C'EST TOUTE LA RAISON D'ETRE
DE CE CHAMP.

Le banc du jeu d'epreuve REBATISSAIT l'invite de son cote pour
l'ecrire dans `dXX_invite.txt`. Deux ecritures de la meme regle
de format, donc deux verites -- et elles avaient DIVERGE :
mesure du 20/09 sur `e10`, le dorsal envoyait 3 332 caracteres,
le fichier en portait 2 693. Il manquait un saut de ligne avant
`--- composants declares ---` et **tout le bloc
`--- document courant ---`** (639 octets).

Le fichier ne PROUVAIT donc rien, et il piegeait activement :
j'ai moi-meme conclu « le service repond en 9,5 s la ou le banc
echoue » en rejouant ce fichier -- c'est-a-dire un AUTRE texte.
Rejouee a l'identique, la requete bloquait le service aussi.

Vide tant qu'aucun appel n'a eu lieu. Un dorsal qui ne batit pas
d'invite (le temoin) le laisse vide, et l'appelant doit alors
n'ecrire AUCUN fichier plutot qu'un fichier reconstitue :
*un fichier absent est honnete, un fichier faux ne l'est pas.*
