---
classe: NkConverseBackendClaude
---
# NkConverseBackendClaude

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Description

**`EcrireScript`** (membre privé).

Le script est REECRIT a chaque appel. C'est une ecriture de
quelques centaines d'octets, et elle garantit que le lanceur
correspond aux reglages COURANTS -- un script rescape d'un
reglage precedent viserait le mauvais compte en silence.

## Membres

### `IsAvailable`

⚠️ « DISPONIBLE » VEUT DIRE PRET A REPONDRE, pas « le fichier
existe ». Un dorsal qui se declare disponible sans compte
connecte serait choisi, puis echouerait au premier message --
et l'utilisateur chercherait le defaut dans son invite.

### `invitePath`

Les trois fichiers de travail. L'appelant les pose dans `logs/` :
a la racine ils saliraient le dossier de projet de Rodolf et
reapparaitraient apres chaque nettoyage.

### `effort`

L'EFFORT DU PANNEAU (21/09, Q5) : `--effort <niveau>` du CLI, dont
l'aide documente « low, medium, high, xhigh, max ». Vide = non ecrit,
le CLI garde son defaut. Il est ECRIT dans le script : c'est ce que
la preuve relit.
