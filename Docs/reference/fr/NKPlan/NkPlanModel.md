---
fichier: NkPlanModel.h
module: NKPlan
---
# NkPlanModel.h : la maquette 3D d'un plan

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Les murs déduits extrudés, les ouvertures percées, les dalles, les toits et les formes, en boîtes et en solides
convexes, exportés en OBJ et MTL.

## Description

- Les murs EXTÉRIEURS montent sur toute la hauteur d'étage, au travers de la tranche des dalles : la façade est d'un
  seul plan. Les cloisons s'arrêtent sous la dalle.
- Les portes et les fenêtres sont percées, avec leur cadre, leur verre et leur vantail.
- Une dalle de sol sous chaque pièce (moins les murs extérieurs du dessous).
- Un TOIT sur chaque pièce fermée qui n'a rien au-dessus (23/12 ; la première version mettait tous les murs sous la
  dalle et un plafond au dernier niveau seulement).

Tout est fait de boîtes alignées sur les axes, DISJOINTES : le volume du maillage est la somme des boîtes, et chaque
boîte est un maillage fermé (12 triangles tournés vers l'extérieur). Les formes courbes (version 3) sont des solides
convexes fermés (`NkPlanSolid`) ; deux solides d'une même forme ne se chevauchent pas. Les matières (murs, murets, sols
par usage, toits) sont décrites dans un .mtl à côté du .obj (`NkPlanModelMtl`).

## Les unités et le repère

La DEMI-unité (0,05 mm), comme les coordonnées doublées des murs déduits. x, y : ceux du plan ; z : la verticale
absolue. L'export OBJ (lu par NKCraft, `--masses-obj`) écrit des mètres, Y vers le haut : X = x, Y = z, Z = -y (une
rotation : l'orientation des faces est gardée).
