// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanShapes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La géométrie des formes (salles rondes et polygonales, murs en arc, colonnes, coupoles, toits en pente,
 * escaliers tournants) et la volée des escaliers droits : une forme a un seul contour, partout.
 * @note Les unités, l'arrondi des contours courbes et le découpage des arcs : Docs/reference/fr/NKPlan/NkPlanShapes.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANSHAPES_H__
#define __NKENTSEU_NKPLAN_NKPLANSHAPES_H__

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		/** @brief Nombre de segments d'un tour complet quand une courbe est découpée en droites. */
		static constexpr nk_int32 NK_PLAN_SEGMENTS_PER_TURN = 48;

		/** @brief Le nombre pi, en double. */
		static constexpr double NK_PLAN_PI = 3.14159265358979323846;

		/**
		 * @fn NkPlanSin
		 * @brief Le sinus (celui de NKMath).
		 * @param a L'angle, en radians.
		 * @return Son sinus.
		 */
		double NkPlanSin(double a);

		/**
		 * @fn NkPlanCos
		 * @brief Le cosinus (celui de NKMath).
		 * @param a L'angle, en radians.
		 * @return Son cosinus.
		 */
		double NkPlanCos(double a);

		/**
		 * @fn NkPlanSqrt
		 * @brief La racine carrée (celle de NKMath), nulle pour un argument négatif ou nul.
		 * @param v La valeur.
		 * @return Sa racine carrée ; 0 si v <= 0.
		 */
		double NkPlanSqrt(double v);

		/**
		 * @fn NkPlanAsin
		 * @brief L'arc sinus (celui de NKMath), l'argument borné à [-1, 1].
		 * @param v La valeur ; ramenée à -1 ou à 1 si elle sort de l'intervalle.
		 * @return L'angle, en radians, dans [-pi/2, pi/2].
		 */
		double NkPlanAsin(double v);

		/**
		 * @fn NkPlanRadians
		 * @brief Un angle du plan en radians.
		 * @param a L'angle, en dix-millièmes de degré (l'unité des angles du format).
		 * @return L'angle, en radians.
		 */
		inline double NkPlanRadians(nk_int64 a) {
			return static_cast<double>(a) * NK_PLAN_PI / 1800000.0;
		}

		/**
		 * @fn NkPlanRound
		 * @brief L'arrondi d'un réel à l'entier le plus proche, la moitié loin de zéro (les demi-unités de la
		 * maquette).
		 * @param v Le réel.
		 * @return L'entier le plus proche.
		 */
		inline nk_int64 NkPlanRound(double v) {
			return v >= 0.0 ? static_cast<nk_int64>(v + 0.5) : -static_cast<nk_int64>(-v + 0.5);
		}

		/**
		 * @fn NkPlanSegments
		 * @brief Le nombre de segments d'un arc : au prorata de NK_PLAN_SEGMENTS_PER_TURN pour un tour, deux au moins.
		 * @param sweep L'angle balayé par l'arc, en radians (son signe ne compte pas).
		 * @return Le nombre de segments, au moins 2.
		 */
		nk_int32 NkPlanSegments(double sweep);

		/**
		 * @fn NkPlanShapeThickness
		 * @brief L'épaisseur du mur d'une forme : celle qui est écrite (« ep »), sinon celle des murs extérieurs.
		 * @param doc Le plan.
		 * @param f   La forme.
		 * @return L'épaisseur, en unités (0,1 mm).
		 */
		nk_int64 NkPlanShapeThickness(const NkPlanDocument &doc, const NkPlanShape &f);

		/**
		 * @fn NkPlanShapeRadius
		 * @brief Le rayon de l'axe du mur d'une salle ronde.
		 * @param f La forme.
		 * @return Le rayon, en unités (0,1 mm). Sous la mutation « forme_cercle_diametre », la moitié (contre-épreuve).
		 */
		nk_int64 NkPlanShapeRadius(const NkPlanShape &f);

		/**
		 * @fn NkPlanShapeOutline
		 * @brief Le contour d'une salle, en demi-unités, dans le sens trigonométrique, rentré d'une distance donnée.
		 * Un cercle donne NK_PLAN_SEGMENTS_PER_TURN sommets ; un polygone, ses sommets décalés (côtés parallèles,
		 * angles vifs).
		 * @param f         La forme (salle ronde ou polygonale).
		 * @param insetHalf Le retrait, en demi-unités : 0 pour l'axe du mur, l'épaisseur pour le nu intérieur, moins
		 *                  l'épaisseur pour le nu extérieur.
		 * @param output    Vidé, puis rempli des sommets du contour.
		 */
		void NkPlanShapeOutline(const NkPlanShape &f, nk_int64 insetHalf, NkVector<NkPlanPoint> &output);

		/**
		 * @fn NkPlanShapeFloor
		 * @brief Le sol d'une salle : son contour au nu intérieur du mur.
		 * @param doc    Le plan (l'épaisseur des murs extérieurs, si la forme n'écrit pas la sienne).
		 * @param f      La forme.
		 * @param output Vidé, puis rempli des sommets, en demi-unités. Sous la mutation « forme_poly_sans_retrait »,
		 *               l'axe du mur (contre-épreuve).
		 */
		void NkPlanShapeFloor(const NkPlanDocument &doc, const NkPlanShape &f, NkVector<NkPlanPoint> &output);

		/**
		 * @fn NkPlanAreaHalfUnits
		 * @brief L'aire d'un polygone simple.
		 * @param p Ses sommets, en demi-unités.
		 * @return L'aire, en m² : positive si les sommets tournent dans le sens trigonométrique, négative sinon.
		 */
		double NkPlanAreaHalfUnits(const NkVector<NkPlanPoint> &p);

		/**
		 * @fn NkPlanUnionAreaHalfUnits
		 * @brief L'aire de l'union de polygones simples : les chevauchements sont comptés une fois (deux pièces
		 * voisines élargies de leur demi-mur se recouvrent sur le mur qui les sépare).
		 * @param polys Les polygones, sommets en demi-unités.
		 * @return L'aire, en quarts (demi-unités², 0,25e-8 m²). Le calcul se fait par tranches verticales exactes.
		 */
		double NkPlanUnionAreaHalfUnits(const NkVector<NkVector<NkPlanPoint>> &polys);

		/**
		 * @fn NkPlanStraightStairSteps
		 * @brief Le nombre de marches d'un escalier droit qui monte d'un niveau : 18 cm de hauteur de marche au plus,
		 * 8 marches au moins.
		 * @param n Le niveau (sa hauteur d'étage).
		 * @return Le nombre de marches.
		 */
		nk_int64 NkPlanStraightStairSteps(const NkPlanLevel &n);

		/**
		 * @fn NkPlanStraightFlight
		 * @brief La volée d'un escalier droit (une pièce « escalier » ou « escalier_ext »), la même pour le dessin et
		 * la maquette.
		 * @param doc        Le plan (épaisseurs des murs, ouvertures).
		 * @param n          Le niveau de la pièce.
		 * @param M          Les murs du niveau, rendus par NkPlanWalls.
		 * @param q          La pièce.
		 * @param R          Reçoit le rectangle de la volée, en unités : rentré du demi-mur et d'une marge, arrêté
		 * avant la zone d'une porte.
		 * @param longY      Reçoit vrai si la volée monte selon y, faux selon x.
		 * @param towardPlus Reçoit vrai si elle monte vers les coordonnées croissantes.
		 * @return Faux si la pièce n'a pas la place (deux girons) ou si la volée toucherait un mur ou une porte ; les
		 *         sorties ne valent alors rien.
		 */
		bool NkPlanStraightFlight(const NkPlanDocument &doc, const NkPlanLevel &n, const NkVector<NkPlanDerivedWall> &M,
								  const NkPlanRoom &q, NkPlanRect &R, bool &longY, bool &towardPlus);

		/**
		 * @fn NkPlanOpeningBounds
		 * @brief Les bornes angulaires d'une ouverture courbe sur sa forme, de part et d'autre de son milieu.
		 * @param f  La forme qui porte l'ouverture.
		 * @param o  L'ouverture (son angle et sa largeur).
		 * @param t0 Reçoit l'angle de début, en radians.
		 * @param t1 Reçoit l'angle de fin, en radians (t1 >= t0).
		 */
		void NkPlanOpeningBounds(const NkPlanShape &f, const NkPlanCurvedOpening &o, double &t0, double &t1);

		/**
		 * @struct NkPlanPolySide
		 * @brief Un côté d'une salle polygonale, rempli par NkPlanPolySideAt : son axe, sa direction, sa normale, les
		 * coins de son mur et la zone où une ouverture peut se poser. Longueurs en demi-unités.
		 */
		struct NkPlanPolySide {
				double ax = 0, ay = 0, bx = 0, by = 0; ///< l'axe du côté, de A à B
				double ux = 0, uy = 0;				   ///< sa direction, unitaire, de A vers B
				double nx = 0, ny = 0;				   ///< sa normale unitaire, vers le dehors
				double length = 0;					   ///< sa longueur
				double sMin = 0, sMax = 0;			   ///< la zone sans onglet (distance à A le long de u)

				// Les quatre coins du mur, dans l'ordre : dehors en A, dehors en B, dedans en B, dedans en A (les
				// onglets de NkPlanShapeOutline).
				NkPlanPoint corners[4];
		};

		/**
		 * @fn NkPlanPolySideAt
		 * @brief Un côté d'une salle polygonale, dans l'ordre écrit des sommets.
		 * @param f    La forme (une salle polygonale).
		 * @param side Le rang du côté, à partir de 1 : le côté 1 va du 1er sommet au 2e.
		 * @param e    La demi-épaisseur du mur, en demi-unités.
		 * @param c    Reçoit le côté.
		 * @return Faux si la forme n'est pas une salle polygonale d'au moins trois sommets, ou si le rang sort de
		 *         [1, nombre de sommets] ; « c » n'est alors pas touché.
		 */
		bool NkPlanPolySideAt(const NkPlanShape &f, nk_int32 side, nk_int64 e, NkPlanPolySide &c);

		/**
		 * @fn NkPlanSidePoint
		 * @brief Un point le long d'un côté, décalé vers le dehors.
		 * @param c Le côté.
		 * @param s La distance à A le long du côté, en demi-unités.
		 * @param d Le décalage vers le dehors, en demi-unités (négatif : vers le dedans).
		 * @return Le point, arrondi à la demi-unité.
		 */
		NkPlanPoint NkPlanSidePoint(const NkPlanPolySide &c, double s, double d);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANSHAPES_H__
