---
classe: NkCrash
---
# NkCrash

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Prévenir la personne quand l'application plante : compagnon de surveillance, rapport et fenêtre d'alerte.

## Description

```text
NkCrash.h
PREVENIR LA PERSONNE QUAND L'APPLICATION PLANTE (08/12/2026 : l'utilisateur doit etre signale
lorsqu'une application ou un editeur plante).
Un COMPAGNON est lance d'avance : le meme executable, avec `--nk-vigie`. Il attend la fin du processus
et lit son code de sortie, donc il voit aussi ce qu'aucun filtre d'exception n'attrape (arret de securite,
corruption du tas). Quand l'application connait son malheur (filtre d'exception, abort, corruption du
tas), elle depose le code et l'adresse du contexte dans une section partagee, puis attend quelques
secondes que le compagnon ait lu la pile de l'EXTERIEUR : le processus malade n'alloue rien.
Le compagnon ecrit un rapport (dossier `Rihen\plantages` des donnees locales), PUIS ouvre une petite
fenetre : application, heure, cause, et quatre boutons. Rien ne part par le reseau, aucun vidage memoire.
REGLAGES (variables d'environnement)
  NK_SANS_VIGIE=1          : rien du tout (retour arriere sans reconstruire).
  NK_PLANTAGES_DOSSIER     : remplace le dossier des rapports ; autorise `--essai-plantage=...`.
  NK_FENETRE_CACHEE=1      : sans NK_PLANTAGES_DOSSIER, `Activer` ne fait rien ; avec, aucune fenetre.
Hors Windows : des replis vides (la prise en charge Linux viendra apres).
```
