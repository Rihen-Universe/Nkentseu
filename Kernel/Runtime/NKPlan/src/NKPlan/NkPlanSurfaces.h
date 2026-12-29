// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanSurfaces.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les murs déduits des pièces et les surfaces nettes, tout en entiers : coordonnées doublées (la
 * demi-épaisseur tombe juste), aires en quarts (1 quart = 0,25 unité², soit 0,25e-8 m²).
 * @note La loi de déduction des murs, pas à pas : Docs/reference/fr/NKPlan/NkPlanSurfaces.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANSURFACES_H__
#define __NKENTSEU_NKPLAN_NKPLANSURFACES_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @fn NkPlanIsOpenType
		 * @brief Dit si un type de pièce est ouvert (aucun mur vers dehors).
		 * @param doc  Le plan : sa liste « ouverts » si elle est écrite, sinon celle par défaut (porche, loggia,
		 *             terrasse, vide, escalier_ext, cuisine_ext).
		 * @param type Le type de la pièce, tel qu'il est écrit dans le plan.
		 * @return Vrai si le type est dans la liste.
		 */
		bool NkPlanIsOpenType(const NkPlanDocument &doc, const NkString &type);

		/**
		 * @enum NkPlanWallKind
		 * @brief Le genre d'un mur déduit : il choisit son épaisseur.
		 */
		enum class NkPlanWallKind : nk_uint8 {
			NK_PlanWallKind_Exterior, ///< un mur extérieur (épaisseur « murs ext »)
			NK_PlanWallKind_Interior, ///< une cloison (épaisseur « murs int »)
			NK_PlanWallKind_Low_Wall  ///< un muret entre deux pièces déclarées « muret » (épaisseur ext)
		};

		/**
		 * @struct NkPlanDerivedWall
		 * @brief Un mur déduit des pièces d'un niveau : sa ligne, son étendue, son genre et les pièces qu'il sépare.
		 */
		struct NkPlanDerivedWall {
				NkPlanOrientation orientation =
					NkPlanOrientation::NK_PlanOrientation_V; ///< vertical (x constant) ou horizontal
				nk_int64 pos = 0, a = 0, b = 0;				 ///< sa ligne et son étendue, en unités (0,1 mm)
				NkPlanWallKind kind = NkPlanWallKind::NK_PlanWallKind_Interior; ///< son genre
				nk_int32 roomA = -1, roomB = -1; ///< index des pièces de part et d'autre (-1 : dehors)
				NkPlanRect r2;					 ///< son rectangle, en coordonnées DOUBLÉES
				nk_int64 thickness = 0; ///< son épaisseur, en unités (= sa demi-épaisseur en coordonnées doublées)
		};

		/**
		 * @fn NkPlanWalls
		 * @brief Les murs d'un niveau, déduits de ses pièces : un mur extérieur vers dehors, une cloison entre deux
		 * pièces fermées, rien entre deux pièces ouvertes, les segments voisins fusionnés.
		 * @param doc    Le plan (épaisseurs, types ouverts, paires « sans_mur » et « muret », pleins).
		 * @param n      Le niveau.
		 * @param output Vidé, puis rempli des murs du niveau.
		 */
		void NkPlanWalls(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<NkPlanDerivedWall> &output);

		/**
		 * @fn NkPlanAreaMinus
		 * @brief L'aire de l'union de rectangles moins l'union d'obstacles.
		 * @param rects2 Les rectangles, en coordonnées doublées.
		 * @param obst2  Les obstacles (les murs), en coordonnées doublées.
		 * @return L'aire, en quarts.
		 */
		nk_int64 NkPlanAreaMinus(const NkVector<NkPlanRect> &rects2, const NkVector<NkPlanRect> &obst2);

		/**
		 * @fn NkPlanSurfaces
		 * @brief Les surfaces nettes des pièces d'un niveau : l'union des rectangles de chaque pièce moins l'union de
		 * tous les murs du niveau.
		 * @param doc      Le plan.
		 * @param n        Le niveau.
		 * @param quarters Vidé, puis rempli d'une surface par pièce, dans l'ordre de n.rooms, en quarts.
		 */
		void NkPlanSurfaces(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<nk_int64> &quarters);

		/**
		 * @fn NkPlanQuartersText
		 * @brief Une surface en m², au millionième de m² près, avec un point et six décimales (« 45.552000 ») : pour
		 * les relevés et les bancs.
		 * @param quarters La surface, en quarts (négative permise).
		 * @return Le texte, arrondi au plus proche.
		 */
		NkString NkPlanQuartersText(nk_int64 quarters);

		/**
		 * @fn NkPlanQuartersFr
		 * @brief Une surface en m² à deux décimales, à la française (« 45,55 ») : pour les phrases.
		 * @param quarters La surface, en quarts (négative permise).
		 * @return Le texte, arrondi au plus proche.
		 */
		NkString NkPlanQuartersFr(nk_int64 quarters);

		/**
		 * @brief Un mètre carré, en quarts.
		 */
		static constexpr nk_int64 NK_PLAN_QUARTERS_PER_M2 = 4 * NK_PLAN_UNITS_PER_METER * NK_PLAN_UNITS_PER_METER;

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANSURFACES_H__
