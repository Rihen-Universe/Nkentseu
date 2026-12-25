---
classe: NkSession
---
# NkSession

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Réouverture après un redémarrage du PC : fin de session annoncée à l'application et relance demandée au système.

## Description

```text
NkSession.h
LA REOUVERTURE APRES UN REDEMARRAGE DU PC (decision de Rodolf, 07/11/2026 :
« le lancement de toutes les fenetres fermees a la fermeture du systeme, qui n'ont
pas ete fermees manuellement, comme VS Code »).
Ce service ne sait PAS ce que chaque application garde ouvert : il sait seulement
  1. dire a l'application que le SYSTEME met fin a la session (et non l'utilisateur
     qui ferme une fenetre) : un rappel, appele une fois, de facon synchrone, avant
     que le processus soit tue -- c'est l'instant d'ecrire la memoire ;
  2. demander au systeme de relancer l'application apres le redemarrage, avec
     l'argument `--reouvrir-session` ;
  3. reconnaitre cet argument au lancement.
Aucun type du systeme dans cette interface. Une fenetre fermee a la main ne revient
jamais : c'est la memoire de l'application qui le garantit (elle ne l'inscrit pas, ou
la desinscrit a la fermeture) ; ce service ne la rouvre pas lui-meme.
TROIS CHOIX (NkSessionReopen) :
  NK_SessionReopen_Restart : le systeme relance l'application ; un lancement ordinaire (double-clic)
                  ne reprend rien ;
  NK_SessionReopen_Double_Click  : aucune relance par le systeme ; un lancement ordinaire reprend ;
  Aucun         : ni l'un ni l'autre (l'application s'ouvre vide, ou sur le chemin demande).
Le choix est celui de l'application (son reglage) ; ce service l'applique cote systeme.
PLATEFORMES
  Windows : WM_QUERYENDSESSION / WM_ENDSESSION (NkWin32EventSystem.cpp) et
            RegisterApplicationRestart. N'ACTIVE AUCUN REGLAGE de Windows : si la personne
            a coupe « Redemarrer les applications » (Parametres > Comptes > Options de
            connexion), Windows ne relance rien -- `SystemRelaunchActive()` le dit.
  Autres  : repli qui compile : le rappel n'est jamais appele par le systeme, aucune relance
            n'est inscrite (`Activer` rend false pour NK_SessionReopen_Restart), le reste fonctionne.
```
