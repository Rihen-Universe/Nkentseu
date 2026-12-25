---
classe: NkWindowIdentity
---
# NkWindowIdentity

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Identité d'une application auprès de l'OS (AUMID sous Windows) : calcul, déclaration et pose.

## Description

```text
NkWindowIdentity.h — L'IDENTITE D'UNE APPLICATION AUPRES DE L'OS
POURQUOI (2026-10-02, Rihen) : « je lance NKCode et Unkeny mais les deux
icones se superposent, pourtant ce n'est pas la meme application ». La barre
des taches de Windows REGROUPE les fenetres par AppUserModelID (AUMID). Le
dorsal Win32 posait le MEME identifiant, `Rihen.Nkentseu.Pong`, dans TOUS les
processus (un reste du jour ou Pong etait la seule application installee) :
pour Windows, NKCode, UnkenyEditor, Nogee... etaient une seule application,
donc un seul bouton, une seule icone (celle du premier lance).
LA REGLE, par ordre de priorite :
  1. la variable d'environnement `NkAppUserModelID` (installations
     multi-versions, deja promise par l'ancien code : elle reste) ;
  2. l'identifiant DECLARE par l'application (`NkWindowDeclareIdentity`),
     avant sa premiere fenetre ;
  3. sinon `Rihen.Nkentseu.<NomDeL'exe>` : deux executables distincts ont
     donc TOUJOURS deux identites distinctes, sans qu'aucune application
     n'ait rien a ecrire. (Pong.exe garde `Rihen.Nkentseu.Pong`.)
Hors Windows, l'identite est calculee de la meme facon (elle sert aux bancs
et aux plateformes qui en auront l'usage : `app_id` Wayland, WM_CLASS X11) ;
seul Win32 la POSE aujourd'hui.
(19/11/2026, NKCode 1.7.0) Repris du commit c17d825d (branche famille/maj-capture-aumid), la partie
identite SEULE, par copie relue (le .cpp sans la bibliotheque standard). Rodolf : NKCraft se rangeait sous
l'icone epinglee de NKCode. NK_DIRE_AUMID=1 : la fenetre Win32 dit l'identifiant que Windows tient.
```

## Exemple compilé

`Docs/exemples/Runtime/NKWindow/identite.cpp` : compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée au fichier `.attendu` voisin.
