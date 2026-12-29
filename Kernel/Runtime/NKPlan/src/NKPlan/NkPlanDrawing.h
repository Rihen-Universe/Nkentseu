// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanDrawing.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le dessin 2D d'un plan : une feuille A3 SVG par niveau (pièces colorées par usage, murs, ouvertures, cotes,
 * surfaces nettes, cartouche), le plan de masse, et le dossier HTML qui les assemble pour l'impression.
 * @note Ce que montre chaque feuille, et les attributs relus par le banc : Docs/reference/fr/NKPlan/NkPlanDrawing.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANDRAWING_H__
#define __NKENTSEU_NKPLAN_NKPLANDRAWING_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @fn NkPlanSvgLevel
		 * @brief La feuille SVG d'un niveau, à l'échelle de NkPlanLevelScale, sans les traits des coupes.
		 * @param doc      Le plan.
		 * @param building L'indice du bâtiment dans doc.buildings.
		 * @param level    L'indice du niveau dans les niveaux de ce bâtiment.
		 * @param number   Le numéro de la page dans le dossier (cartouche).
		 * @param total    Le nombre de pages du dossier (cartouche).
		 * @return Le document SVG complet (A3 paysage).
		 */
		NkString NkPlanSvgLevel(const NkPlanDocument &doc, nk_size building, nk_size level, nk_int32 number,
								nk_int32 total);

		/**
		 * @fn NkPlanSvgLevelWithSections
		 * @brief La même feuille que NkPlanSvgLevel, qui porte aussi, sur demande, les traits des coupes A (x = xA) et
		 * B (y = yB).
		 * @param doc      Le plan.
		 * @param building L'indice du bâtiment dans doc.buildings.
		 * @param level    L'indice du niveau dans les niveaux de ce bâtiment.
		 * @param number   Le numéro de la page dans le dossier (cartouche).
		 * @param total    Le nombre de pages du dossier (cartouche).
		 * @param strokes  Vrai pour dessiner les traits des coupes ; faux : la feuille de NkPlanSvgLevel.
		 * @param xA       Le x de la coupe A, en unités du plan (celui de NkPlanSectionPlanes).
		 * @param yB       Le y de la coupe B, dans la même unité.
		 * @return Le document SVG complet (A3 paysage).
		 */
		NkString NkPlanSvgLevelWithSections(const NkPlanDocument &doc, nk_size building, nk_size level, nk_int32 number,
											nk_int32 total, bool strokes, nk_int64 xA, nk_int64 yB);

		/**
		 * @fn NkPlanSvgSitePlan
		 * @brief Le plan de masse : le terrain, la rue le long du côté écrit (sud par défaut), l'emprise au sol de
		 * chaque bâtiment, ses reculs aux quatre limites et le coefficient d'emprise au sol.
		 * @param doc    Le plan ; il doit avoir un terrain (doc.hasTerrain).
		 * @param number Le numéro de la page dans le dossier (cartouche).
		 * @param total  Le nombre de pages du dossier (cartouche).
		 * @return Le document SVG complet (A3 paysage).
		 */
		NkString NkPlanSvgSitePlan(const NkPlanDocument &doc, nk_int32 number, nk_int32 total);

		/**
		 * @struct NkPlanBuildingFootprint
		 * @brief L'emprise au sol d'un bâtiment, celle que le plan de masse dessine et chiffre : son niveau le plus
		 * bas, sans les vides ni les pièces ouvertes (24/12/2026, pour la fenêtre de NKPlan).
		 */
		struct NkPlanBuildingFootprint {
				nk_size building = 0;				  ///< son rang dans doc.buildings
				nk_int64 area = 0;					  ///< en quarts (demi-unités²), au nu extérieur des murs (FORMES-4)
				NkVector<NkVector<NkPlanPoint>> axis; ///< ses pièces et salles à l'axe des murs (demi-unités)
				NkVector<NkVector<NkPlanPoint>>
					wallFace; ///< leurs contours au nu extérieur (demi-unités) ; l'emprise est leur union
		};

		/**
		 * @fn NkPlanFootprints
		 * @brief Les emprises au sol de tous les bâtiments, leur somme et le coefficient d'emprise au sol. Le plan de
		 * masse les dessine et la fenêtre de NKPlan les affiche : un seul calcul pour les deux.
		 * @param doc      Le plan.
		 * @param output   Reçoit une emprise par bâtiment qui a au moins une pièce ou une salle (vidé d'abord).
		 * @param total    Reçoit la somme des emprises, en quarts (demi-unités²).
		 * @param coverage Reçoit le coefficient d'emprise au sol, en dix-millièmes ; 0 sans terrain.
		 * @note Contre-épreuve NK_PLAN_MUTATION=forme_emprise_axe : les emprises à l'axe des murs (FORMES-2).
		 */
		void NkPlanFootprints(const NkPlanDocument &doc, NkVector<NkPlanBuildingFootprint> &output, nk_int64 &total,
							  nk_int64 &coverage);

		/**
		 * @fn NkPlanHtmlDrawingSet
		 * @brief Le dossier complet dans une page HTML prête à imprimer en A3 paysage : le plan de masse s'il y a un
		 * terrain, puis chaque niveau, puis, pour chaque bâtiment, ses façades et ses coupes (NkPlanElevations.h).
		 * @param doc Le plan.
		 * @return La page HTML complète ; la maquette des façades et des coupes est construite à l'intérieur.
		 */
		NkString NkPlanHtmlDrawingSet(const NkPlanDocument &doc);

		/**
		 * @fn NkPlanLevelScale
		 * @brief L'échelle d'un niveau : la plus grande (de 1:50 à 1:1000) à laquelle il tient dans la zone de dessin.
		 * @param n Le niveau.
		 * @return Le dénominateur de l'échelle : 100 pour 1:100 ; 100 pour un niveau sans pièce ; 1000 pour un niveau
		 *         qui ne tient à aucune.
		 */
		nk_int64 NkPlanLevelScale(const NkPlanLevel &n);

		/**
		 * @struct NkPlanFurnitureItem
		 * @brief Un meuble ou un appareil de la table des usages.
		 */
		struct NkPlanFurnitureItem {
				const char *name = "";		   ///< son nom affiché (chaîne statique, jamais libérée)
				nk_int64 width = 0, depth = 0; ///< sa largeur et sa profondeur, en unités (0,1 mm)
		};

		/**
		 * @fn NkPlanFurnitureOf
		 * @brief La table des usages : les meubles d'une pièce, d'après son type et, pour une pièce d'eau, son nom
		 * (buanderie : lave-linge et évier, jamais de douche ; WC ; bain ; douche).
		 * @param q      La pièce.
		 * @param output Un tableau d'au moins « max » cases, fourni par l'appelant ; reçoit les meubles.
		 * @param max    La capacité de « output ».
		 * @return Le nombre de meubles écrits (au plus « max », au plus 4).
		 */
		int NkPlanFurnitureOf(const NkPlanRoom &q, NkPlanFurnitureItem *output, int max);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANDRAWING_H__
