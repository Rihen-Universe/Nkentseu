---
fichier: NkPlanDrawing.h
module: NKPlan
---
# NkPlanDrawing.h : le dessin 2D d'un plan

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Une feuille A3 SVG par niveau, et le dossier HTML qui les assemble pour l'impression en PDF. Sans std, sans
flottant.

## Description

Chaque feuille montre, à l'échelle choisie pour que le niveau tienne (1:50 à 1:1000, `NkPlanLevelScale`) :

- les pièces COLORÉES PAR USAGE (chambre, séjour, pièce d'eau...), avec un motif de sol (lames, carreaux) ;
- les murs déduits (extérieurs, cloisons, murets), coupés aux ouvertures ;
- les portes et leur battant (le quart de cercle vers la pièce `vers`), les doubles, les coulissantes, les baies ;
- les fenêtres ;
- les cotes : les chaînes de cotes automatiques (bords des pièces) et les cotes écrites dans le plan ;
- les étiquettes : le nom de la pièce et sa SURFACE NETTE (murs déduits), recalculée ici ;
- la légende des usages, le tableau des surfaces, le nord, l'échelle et le cartouche à la charte Rihen.

Les surfaces écrites portent leur valeur exacte en attribut (`data-piece`, `data-niveau`, `data-surface`, comme le
prototype Python) : le banc relit la feuille et compare chaque surface écrite à la surface calculée.

## Le dossier

`NkPlanHtmlDrawingSet` assemble toutes les feuilles : un niveau par page, puis, pour chaque bâtiment, ses quatre
façades et ses deux coupes (`NkPlanElevations.h`), et le plan de masse s'il y a un terrain (`NkPlanSvgSitePlan` :
le terrain, la rue, l'emprise au sol de chaque bâtiment, ses reculs aux quatre limites et le coefficient d'emprise au
sol). La page est prête à imprimer en A3 paysage ; `Kernel/Runtime/NKPlan/banc/pdf_drawing.sh` l'imprime en PDF avec
Chrome sans fenêtre.

## La table des usages

`NkPlanFurnitureOf` donne les meubles d'une pièce d'après son type et, pour une pièce d'eau, son nom : une buanderie
reçoit lave-linge et évier, jamais de douche ; un WC ; un bain ; une douche.
