---
fichier: NkPlanRules.h
module: NKPlan
---
# NkPlanRules.h : les règles vérifiées comme un banc

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Résumé

Un plan qui viole une règle est ROUGE, avec la raison et l'endroit.

## Description

Première règle reprise du prototype (verif.py, contrôle « pieces », 22/12/2026), avec les valeurs écrites dans le
plan (`regle ...`) :

- deux rectangles du même niveau ne se recouvrent pas ;
- pas de trou entre les pièces (la boîte englobante des pièces, loggias exceptées, est remplie). Depuis le 24/12, la
  boîte est celle de CHAQUE BLOC de pièces qui se touchent (bord ou coin) : deux bâtisses séparées d'un même niveau,
  un garage et un abri de jardin par exemple, ne font plus un faux trou. Contre-épreuve
  `NK_PLAN_MUTATION=trou_boite_unique` (la boîte unique d'avant) ; banc `regle_trou_par_bloc` ;
- une chambre fait au moins `chambre_min` m² nets ;
- une pièce d'eau fait au moins `douche_min` m² nets (`wc_min` pour un WC seul) ;
- une circulation a au moins `couloir` m de large, murs déduits.

Une règle dont la valeur n'est pas écrite dans le plan n'est pas vérifiée, et le résumé de `NkPlanCheckRooms` le
dit.
