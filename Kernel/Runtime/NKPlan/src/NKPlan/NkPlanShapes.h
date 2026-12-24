// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanShapes.h — la géométrie des FORMES de la version 3 (salles rondes et polygonales, murs en arc,
// colonnes, coupoles, toits en pente, escaliers tournants) et la volée des escaliers droits, SANS std.
//
// Le plan reste en entiers exacts (dix-millièmes de mètre, dix-millièmes de degré) ; seuls les contours courbes passent
// par le flottant (sinus, cosinus de NKMath) et sont ARRONDIS à la demi-unité (0,05 mm), comme le reste de la maquette.
// Un tour complet se découpe en NK_PLAN_SEGMENTS_PER_TURN segments ; un arc, au prorata (deux au moins). Le dessin, la
// maquette, les façades et les coupes prennent leurs contours ICI : une forme a un seul contour, partout.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		static constexpr nk_int32 NK_PLAN_SEGMENTS_PER_TURN = 48; ///< segments d'un tour complet
		static constexpr double NK_PLAN_PI = 3.14159265358979323846;

		double NkPlanSin(double a);
		double NkPlanCos(double a);
		double NkPlanSqrt(double v);
		/// (FORMES-2) l'arc sinus (radians), l'argument borné à [-1, 1]
		double NkPlanAsin(double v);
		/// Un angle du plan (dix-millièmes de degré) en radians.
		inline double NkPlanRadians(nk_int64 a) {
			return static_cast<double>(a) * NK_PLAN_PI / 1800000.0;
		}
		/// L'arrondi d'un réel à l'entier le plus proche (les demi-unités de la maquette).
		inline nk_int64 NkPlanRound(double v) {
			return v >= 0.0 ? static_cast<nk_int64>(v + 0.5) : -static_cast<nk_int64>(-v + 0.5);
		}

		/// Le nombre de segments d'un arc de « balayage » radians (au prorata d'un tour, deux au moins).
		nk_int32 NkPlanSegments(double sweep);

		/// L'épaisseur d'une forme (unités) : écrite (« ep »), sinon celle des murs extérieurs.
		nk_int64 NkPlanShapeThickness(const NkPlanDocument &doc, const NkPlanShape &f);
		/// Le rayon de l'axe d'une salle ronde (unités). Contre-épreuve « forme_cercle_diametre » : la moitié.
		nk_int64 NkPlanShapeRadius(const NkPlanShape &f);

		/// Le contour d'une SALLE, en DEMI-unités, sens trigonométrique, rentré de « insetHalf » demi-unités (0 :
		/// l'axe du mur ; l'épaisseur : le nu intérieur ; moins l'épaisseur : le nu extérieur). Un cercle donne
		/// NK_PLAN_SEGMENTS_PER_TURN sommets ; un polygone, ses sommets décalés (côtés parallèles, angles vifs).
		void NkPlanShapeOutline(const NkPlanShape &f, nk_int64 insetHalf, NkVector<NkPlanPoint> &output);
		/// Le sol d'une salle : le contour au nu intérieur (contre-épreuve « forme_poly_sans_retrait » : l'axe du mur).
		void NkPlanShapeFloor(const NkPlanDocument &doc, const NkPlanShape &f, NkVector<NkPlanPoint> &output);
		/// L'aire d'un polygone en demi-unités, en m² (positive en sens trigonométrique).
		double NkPlanAreaHalfUnits(const NkVector<NkPlanPoint> &p);
		/// (FORMES-4) L'aire de l'UNION de polygones simples en demi-unités, en quarts (demi-unités²) : ce que couvrent
		/// ensemble, chevauchements comptés une fois (deux pièces voisines élargies de leur demi-mur se recouvrent sur le
		/// mur qui les sépare). Tranches verticales exactes : les abscisses des sommets et des croisements de côtés
		/// bornent des tranches où la longueur couverte varie en ligne droite, lue au milieu de chacune.
		double NkPlanUnionAreaHalfUnits(const NkVector<NkVector<NkPlanPoint>> &polys);

		/// Le nombre de marches d'un escalier droit d'un niveau : 18 cm de hauteur au plus, 8 au moins (la règle de la
		/// coupe, NkPlanElevations).
		nk_int64 NkPlanStraightStairSteps(const NkPlanLevel &n);
		/// La volée d'un escalier droit (une pièce « escalier » ou « escalier_ext ») : son rectangle (unités, rentré du
		/// demi-mur et d'une marge, arrêté avant la zone d'une porte), son axe (longY) et son sens (towardPlus). Faux si la
		/// pièce n'a pas la place (deux girons) ou si la volée toucherait un mur ou une porte. Le dessin et la maquette la
		/// prennent ici (avant le 23/12 au soir : calculée dans le dessin seulement, la maquette n'avait pas de marches).
		bool NkPlanStraightFlight(const NkPlanDocument &doc, const NkPlanLevel &n, const NkVector<NkPlanDerivedWall> &M,
							   const NkPlanRoom &q, NkPlanRect &R, bool &longY, bool &towardPlus);

		/// Les bornes angulaires (radians) d'une ouverture courbe sur sa forme, de part et d'autre de son milieu.
		void NkPlanOpeningBounds(const NkPlanShape &f, const NkPlanCurvedOpening &o, double &t0, double &t1);

		/// (FORMES-2) Un CÔTÉ d'une salle polygonale, dans l'ordre ÉCRIT des sommets (côté 1 : du 1er sommet au 2e) :
		/// son axe de A à B (demi-unités), sa direction u (unitaire), sa normale vers le DEHORS, sa longueur ; ses quatre
		/// coins pour un mur de demi-épaisseur « e » (demi-unités) : dehors en A, dehors en B, dedans en B, dedans en A
		/// (les onglets de NkPlanShapeOutline) ; et la zone sans onglet [sMin, sMax] (distance à A le long de u), où une
		/// ouverture peut se poser.
		struct NkPlanPolySide {
			double ax = 0, ay = 0, bx = 0, by = 0, ux = 0, uy = 0, nx = 0, ny = 0, length = 0, sMin = 0, sMax = 0;
			NkPlanPoint corners[4];
		};
		bool NkPlanPolySideAt(const NkPlanShape &f, nk_int32 dimension, nk_int64 e, NkPlanPolySide &c);
		/// Le point (demi-unités) à la distance « s » de A le long du côté, décalé de « d » vers le dehors.
		NkPlanPoint NkPlanSidePoint(const NkPlanPolySide &c, double s, double d);

	} // namespace plan
} // namespace nkentseu
