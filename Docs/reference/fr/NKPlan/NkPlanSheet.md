---
fichier: NkPlanSheet.h
module: NKPlan
---
# NkPlanSheet.h : la feuille A3 à la charte Rihen (en-tête interne)

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Le repère, les textes, les cotes, les usages, le cadre et le cartouche, partagés par le dessin des niveaux et par
les façades et les coupes.

## Description

C'est un EN-TÊTE INTERNE du module : `NkPlanDrawing.cpp` et `NkPlanElevations.cpp` l'incluent ; les autres modules
ne l'incluent pas, leur porte est `NkPlanDrawing.h`. Ses fonctions vivent dans l'espace `nkentseu::plan::sheet`.

Il a été déplacé le 23/12/2026 depuis l'espace anonyme de `NkPlanDessin.cpp`, sans changer un octet des feuilles :
les dossiers HTML de la maison inventée, de l'appartement meublé et des deux plans relus hors dépôt ont la même
empreinte avant et après le déplacement.

Tout est en entiers : les longueurs réelles en dix-millièmes de mètre, la feuille en centièmes de millimètre
(A3 paysage : 42 000 x 29 700).
