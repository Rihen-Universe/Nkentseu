// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanSurfaces.h — LES MURS DÉDUITS DES PIÈCES ET LES SURFACES NETTES (murs déduits), SANS std.
//
// La loi est celle du prototype Python des maisons (geo.py, 22/12/2026), reprise à l'identique :
//   1. les lignes candidates sont les bords de tous les rectangles du niveau (une grille en x, une grille en y) ;
//   2. sur chaque segment de la grille, on regarde la pièce de chaque côté (sonde à 0,01 m ; aucune pièce : dehors) ;
//   3. même pièce, ou paire « sans_mur » : pas de mur ; paire « muret » : un muret (épaisseur ext) ;
//      deux logements différents : un mur (ext), sauf entre deux pièces ouvertes dont l'une est « commun » (hors vide) ;
//      deux côtés ouverts (dehors, terrasse, loggia...) : rien, sauf contre un « vide » (mur ext) ;
//      un seul côté ouvert : un mur (ext) ; deux pièces fermées : une cloison (int) ;
//      un « plein » force un mur ext entre sa pièce et dehors sur sa ligne ;
//   4. les segments voisins de même ligne, même genre et mêmes pièces se fusionnent ;
//   5. chaque mur est un rectangle de demi-épaisseur de part et d'autre de sa ligne, prolongé d'une demi-épaisseur
//      à chaque bout (les angles sont pleins) ;
//   6. la surface nette d'une pièce = l'aire de l'union de ses rectangles moins l'union de TOUS les murs du niveau.
// Tout se calcule en entiers : les coordonnées sont doublées (la demi-épaisseur tombe juste), les aires sont en
// « quarts » (1 quart = 0,25 unité², soit 0,25e-8 m²). Le résultat ne dépend d'aucun flottant.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/// Un type de pièce est-il OUVERT (pas de mur vers dehors) ? La liste « ouverts » du plan, ou celle par défaut :
		/// porche, loggia, terrasse, vide, escalier_ext, cuisine_ext.
		bool NkPlanIsOpenType(const NkPlanDocument &doc, const NkString &type);

		enum class NkPlanWallKind : nk_uint8 { NK_PlanWallKind_Exterior, NK_PlanWallKind_Interior, NK_PlanWallKind_Low_Wall };

		/// Un mur déduit.
		struct NkPlanDerivedWall {
			NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V;
			nk_int64 pos = 0, a = 0, b = 0; ///< sa ligne et son étendue, en unités (0,1 mm)
			NkPlanWallKind kind = NkPlanWallKind::NK_PlanWallKind_Interior;
			nk_int32 roomA = -1, roomB = -1; ///< index des pièces de part et d'autre (-1 : dehors)
			NkPlanRect r2;					   ///< son rectangle, en coordonnées DOUBLÉES
			nk_int64 thickness = 0;			   ///< son épaisseur, en unités (= sa demi-épaisseur en coordonnées doublées)
		};

		/// Les murs d'un niveau, déduits de ses pièces.
		void NkPlanWalls(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<NkPlanDerivedWall> &output);

		/// L'aire de l'union de « rects » moins l'union de « obst » (coordonnées doublées ; aire en quarts).
		nk_int64 NkPlanAreaMinus(const NkVector<NkPlanRect> &rects2, const NkVector<NkPlanRect> &obst2);

		/// Les surfaces nettes de chaque pièce du niveau (même ordre que n.pieces), en quarts.
		void NkPlanSurfaces(const NkPlanDocument &doc, const NkPlanLevel &n, NkVector<nk_int64> &quarters);

		/// Un nombre de quarts en m², arrondi au millionième de m² près, écrit « 45.552 » (point) : pour les relevés.
		NkString NkPlanQuartersText(nk_int64 quarters);
		/// Un nombre de quarts en m² à deux décimales, à la française (« 45,55 ») : pour les phrases.
		NkString NkPlanQuartersFr(nk_int64 quarters);

		/// 1 m² en quarts.
		static constexpr nk_int64 NK_PLAN_QUARTERS_PER_M2 = 4 * NK_PLAN_UNITS_PER_METER * NK_PLAN_UNITS_PER_METER;

	} // namespace plan
} // namespace nkentseu
