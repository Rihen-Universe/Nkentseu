/**
 * @file NkPlanLoads.h
 * @brief La descente de charges d'un bâtiment (28/12/2026) : les charges permanentes G et d'exploitation Q de chaque
 *        panneau vont à ses poutres, des poutres aux poteaux, des poteaux aux semelles ; combinaisons ELS et ELU.
 * @note Charges verticales seulement : ni vent, ni séisme, ni dégression, ni majoration de continuité.
 * @note NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure reste
 *       nécessaire : chaque page de la note le dit (NkPlanStructSafeguardText).
 * @note La loi, pas à pas : Docs/reference/fr/NKPlan/NkPlanLoads.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANLOADS_H__
#define __NKENTSEU_NKPLAN_NKPLANLOADS_H__

#include "NKPlan/NkPlanStructure.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @struct NkPlanLoadValue
		 * @brief Un réglage des charges, avec sa source.
		 */
		struct NkPlanLoadValue {
				nk_float64 value = 0.0; ///< la valeur, en unités SI (N, m)
				bool fromPlan = false;	///< écrite dans le plan (« regle ») ; sinon : la valeur par défaut
		};

		/**
		 * @struct NkPlanLoadSettings
		 * @brief Les réglages de la descente de charges. Chacun se lit dans une ligne « regle <nom> <nombre> » du plan
		 * (en kN et en mètres), sinon il prend sa valeur par défaut, à confirmer par l'ingénieur.
		 */
		struct NkPlanLoadSettings {
				NkPlanLoadValue concreteWeight; ///< « beton_poids » : 25 kN/m3
				NkPlanLoadValue masonryWeight;	///< « maconnerie_poids » : 13,5 kN/m3
				NkPlanLoadValue renderWeight;	///< « enduit_poids » : 0,54 kN/m2 de mur (deux faces)
				NkPlanLoadValue slabThickness;	///< « dalle_ep » : 0,15 m
				NkPlanLoadValue floorFinish;	///< « sol_revetement » : 1,0 kN/m2
				NkPlanLoadValue
					spreadPartitions;		///< « cloisons_reparties » : 0 kN/m2 (les cloisons du plan sont comptées)
				NkPlanLoadValue roofFinish; ///< « toiture_revetement » : 1,5 kN/m2
				NkPlanLoadValue framedRoofWeight; ///< « charpente_poids » : 1,0 kN/m2 en projection
				NkPlanLoadValue flightWeight;	  ///< « volee_poids » : 6,0 kN/m2 en projection
				NkPlanLoadValue beamWidth;		  ///< « poutre_largeur » : 0,20 m
				NkPlanLoadValue beamSlenderness;  ///< « poutre_elancement » : 10 (hauteur = portée / 10)
				NkPlanLoadValue beamMaxSpan;	  ///< « portee_max » : 6,0 m (au-delà, la travée est signalée)
				NkPlanLoadValue columnSide;		  ///< « poteau_cote » : 0,20 m
				NkPlanLoadValue slabAlpha;		  ///< « dalle_alpha » : 0,40 (en dessous, un seul sens de portée)
				NkPlanLoadValue ulsG;			  ///< « elu_g » : 1,35
				NkPlanLoadValue ulsQ;			  ///< « elu_q » : 1,5
		};

		/**
		 * @fn NkPlanReadLoadSettings
		 * @brief Lit les réglages des charges dans le plan, les valeurs par défaut pour le reste.
		 * @param doc	   Le plan.
		 * @param settings Remplacé par les réglages.
		 */
		void NkPlanReadLoadSettings(const NkPlanDocument &doc, NkPlanLoadSettings &settings);

		/**
		 * @fn NkPlanLiveLoad
		 * @brief La charge d'exploitation d'un type de pièce (« regle charge_<type> », sinon la table par défaut).
		 * @param doc	   Le plan.
		 * @param type	   Le type de la pièce, ou « toiture », ou « charpente ».
		 * @param known	   Reçoit faux si le type n'est ni dans le plan ni dans la table (le logement est alors pris).
		 * @param fromPlan Reçoit vrai si la valeur vient du plan.
		 * @return La charge, en N/m2.
		 */
		nk_float64 NkPlanLiveLoad(const NkPlanDocument &doc, const NkString &type, bool &known, bool &fromPlan);

		/**
		 * @struct NkPlanForce
		 * @brief Une charge verticale, en newtons : sa part permanente et sa part d'exploitation.
		 */
		struct NkPlanForce {
				nk_float64 g = 0.0; ///< permanente
				nk_float64 q = 0.0; ///< d'exploitation
		};

		/**
		 * @struct NkPlanPanelLoad
		 * @brief La charge d'un panneau et son sens de portée.
		 */
		struct NkPlanPanelLoad {
				NkPlanForce total;		///< toute sa charge
				nk_float64 alpha = 0.0; ///< lx / ly
				bool twoWay = false;	///< il porte dans les deux sens (lignes à 45 degrés)
		};

		/**
		 * @struct NkPlanBeamLoad
		 * @brief Les charges d'une travée et ses deux réactions (poutre sur deux appuis).
		 */
		struct NkPlanBeamLoad {
				NkPlanForce slab;		///< venue des panneaux
				NkPlanForce wall;		///< venue des murs
				NkPlanForce self;		///< son poids propre (la retombée)
				NkPlanForce total;		///< la somme
				NkPlanForce reactionA;	///< la réaction à son début
				NkPlanForce reactionB;	///< la réaction à sa fin
				nk_float64 depth = 0.0; ///< sa hauteur de pré-dimensionnement, en mètres
				bool longSpan = false;	///< sa portée dépasse « portee_max » : citée dans les remarques
		};

		/**
		 * @struct NkPlanSupportLoad
		 * @brief La charge au pied d'un poteau ou sur une semelle, et ses combinaisons.
		 */
		struct NkPlanSupportLoad {
				NkPlanForce load;	  ///< G et Q
				nk_float64 sls = 0.0; ///< ELS : G + Q
				nk_float64 uls = 0.0; ///< ELU : 1,35 G + 1,5 Q (coefficients des réglages)
		};

		/**
		 * @struct NkPlanLoadResult
		 * @brief Le résultat d'une descente de charges ; chaque vecteur suit l'ordre du modèle de structure.
		 */
		struct NkPlanLoadResult {
				NkVector<NkPlanPanelLoad> panels;	  ///< un par panneau
				NkVector<NkPlanBeamLoad> beams;		  ///< un par travée
				NkVector<NkPlanForce> nodes;		  ///< un par noeud : la somme des réactions de ses travées
				NkVector<NkPlanSupportLoad> columns;  ///< un par poteau : la charge à son pied, son poids compris
				NkVector<NkPlanSupportLoad> footings; ///< un par semelle
				NkPlanForce applied;				  ///< tout ce qui est appliqué (panneaux, murs, poutres, poteaux)
				NkPlanForce footingSum;				  ///< la somme des semelles : elle doit égaler « applied »
				NkVector<NkString> remarks;			  ///< types inconnus, réglages venus du plan
		};

		/**
		 * @fn NkPlanLoadTakedown
		 * @brief Descend les charges d'un bâtiment, du plan le plus haut aux semelles.
		 * @param doc		Le plan (charges d'exploitation par type).
		 * @param structure Le modèle de structure du bâtiment (NkPlanBuildStructure).
		 * @param settings	Les réglages (NkPlanReadLoadSettings).
		 * @param result	Remplacé par le résultat.
		 * @note Fonction pure, hors la contre-épreuve de banc ; les sommes se font dans l'ordre du modèle.
		 */
		void NkPlanLoadTakedown(const NkPlanDocument &doc, const NkPlanStructure &structure,
								const NkPlanLoadSettings &settings, NkPlanLoadResult &result);

		/**
		 * @fn NkPlanNewtonText
		 * @brief Une force en newtons entiers, arrondie au plus proche (« 12345 », « -7 »).
		 * @param newtons La force.
		 * @return Le texte.
		 */
		NkString NkPlanNewtonText(nk_float64 newtons);

		/**
		 * @fn NkPlanLoadReportText
		 * @brief Le relevé d'une descente de charges, une ligne par objet, en newtons entiers : pour les bancs et pour
		 * la comparaison avec un calcul fait ailleurs.
		 * @param building	Le bâtiment (noms des niveaux).
		 * @param structure Son modèle de structure.
		 * @param result	Sa descente de charges.
		 * @return Le texte, lignes « AXE », « PANNEAU », « TRAVEE », « POTEAU », « SEMELLE », « TOTAL », « NON_TRAITE
		 * », « REMARQUE », et la phrase de garde en dernière ligne (« GARDE »).
		 */
		NkString NkPlanLoadReportText(const NkPlanBuilding &building, const NkPlanStructure &structure,
									  const NkPlanLoadResult &result);

		/**
		 * @fn NkPlanLoadReportHtml
		 * @brief La note de descente de charges de tout le plan, en HTML à imprimer (A4, une section par bâtiment).
		 * @param doc Le plan.
		 * @return Le document HTML complet. La phrase de garde est dans l'en-tête et le pied du cadre de chaque section
		 * : le navigateur les répète sur chaque page imprimée.
		 */
		NkString NkPlanLoadReportHtml(const NkPlanDocument &doc);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANLOADS_H__
