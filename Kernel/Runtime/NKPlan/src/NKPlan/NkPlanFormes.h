// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanFormes.h — la géométrie des FORMES de la version 3 (salles rondes et polygonales, murs en arc,
// colonnes, coupoles, toits en pente, escaliers tournants) et la volée des escaliers droits, SANS std.
//
// Le plan reste en entiers exacts (dix-millièmes de mètre, dix-millièmes de degré) ; seuls les contours courbes passent
// par le flottant (sinus, cosinus de NKMath) et sont ARRONDIS à la demi-unité (0,05 mm), comme le reste de la maquette.
// Un tour complet se découpe en NK_PLAN_SEGMENTS_TOUR segments ; un arc, au prorata (deux au moins). Le dessin, la
// maquette, les façades et les coupes prennent leurs contours ICI : une forme a un seul contour, partout.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"

namespace nkentseu {
	namespace plan {

		static constexpr nk_int32 NK_PLAN_SEGMENTS_TOUR = 48; ///< segments d'un tour complet
		static constexpr double NK_PLAN_PI = 3.14159265358979323846;

		double NkPlanSin(double a);
		double NkPlanCos(double a);
		double NkPlanRacine(double v);
		/// (FORMES-2) l'arc sinus (radians), l'argument borné à [-1, 1]
		double NkPlanAsin(double v);
		/// Un angle du plan (dix-millièmes de degré) en radians.
		inline double NkPlanRadians(nk_int64 a) {
			return static_cast<double>(a) * NK_PLAN_PI / 1800000.0;
		}
		/// L'arrondi d'un réel à l'entier le plus proche (les demi-unités de la maquette).
		inline nk_int64 NkPlanArrondi(double v) {
			return v >= 0.0 ? static_cast<nk_int64>(v + 0.5) : -static_cast<nk_int64>(-v + 0.5);
		}

		/// Le nombre de segments d'un arc de « balayage » radians (au prorata d'un tour, deux au moins).
		nk_int32 NkPlanSegments(double balayage);

		/// L'épaisseur d'une forme (unités) : écrite (« ep »), sinon celle des murs extérieurs.
		nk_int64 NkPlanFormeEpaisseur(const NkPlanDocument &doc, const NkPlanForme &f);
		/// Le rayon de l'axe d'une salle ronde (unités). Contre-épreuve « forme_cercle_diametre » : la moitié.
		nk_int64 NkPlanFormeRayon(const NkPlanForme &f);

		/// Le contour d'une SALLE, en DEMI-unités, sens trigonométrique, rentré de « retraitDemi » demi-unités (0 :
		/// l'axe du mur ; l'épaisseur : le nu intérieur ; moins l'épaisseur : le nu extérieur). Un cercle donne
		/// NK_PLAN_SEGMENTS_TOUR sommets ; un polygone, ses sommets décalés (côtés parallèles, angles vifs).
		void NkPlanFormeContour(const NkPlanForme &f, nk_int64 retraitDemi, NkVector<NkPlanPoint> &sortie);
		/// Le sol d'une salle : le contour au nu intérieur (contre-épreuve « forme_poly_sans_retrait » : l'axe du mur).
		void NkPlanFormeSol(const NkPlanDocument &doc, const NkPlanForme &f, NkVector<NkPlanPoint> &sortie);
		/// L'aire d'un polygone en demi-unités, en m² (positive en sens trigonométrique).
		double NkPlanAireDemi(const NkVector<NkPlanPoint> &p);
		/// (FORMES-4) L'aire de l'UNION de polygones simples en demi-unités, en quarts (demi-unités²) : ce que couvrent
		/// ensemble, chevauchements comptés une fois (deux pièces voisines élargies de leur demi-mur se recouvrent sur le
		/// mur qui les sépare). Tranches verticales exactes : les abscisses des sommets et des croisements de côtés
		/// bornent des tranches où la longueur couverte varie en ligne droite, lue au milieu de chacune.
		double NkPlanAireUnionDemi(const NkVector<NkVector<NkPlanPoint>> &polys);

		/// Le nombre de marches d'un escalier droit d'un niveau : 18 cm de hauteur au plus, 8 au moins (la règle de la
		/// coupe, NkPlanElevations).
		nk_int64 NkPlanMarchesDroites(const NkPlanNiveau &n);
		/// La volée d'un escalier droit (une pièce « escalier » ou « escalier_ext ») : son rectangle (unités, rentré du
		/// demi-mur et d'une marge, arrêté avant la zone d'une porte), son axe (longY) et son sens (versPlus). Faux si la
		/// pièce n'a pas la place (deux girons) ou si la volée toucherait un mur ou une porte. Le dessin et la maquette la
		/// prennent ici (avant le 23/12 au soir : calculée dans le dessin seulement, la maquette n'avait pas de marches).
		bool NkPlanVoleeDroite(const NkPlanDocument &doc, const NkPlanNiveau &n, const NkVector<NkPlanMurDeduit> &M,
							   const NkPlanPiece &q, NkPlanRect &R, bool &longY, bool &versPlus);

		/// Les bornes angulaires (radians) d'une ouverture courbe sur sa forme, de part et d'autre de son milieu.
		void NkPlanOuvertureBornes(const NkPlanForme &f, const NkPlanOuvertureCourbe &o, double &t0, double &t1);

		/// (FORMES-2) Un CÔTÉ d'une salle polygonale, dans l'ordre ÉCRIT des sommets (côté 1 : du 1er sommet au 2e) :
		/// son axe de A à B (demi-unités), sa direction u (unitaire), sa normale vers le DEHORS, sa longueur ; ses quatre
		/// coins pour un mur de demi-épaisseur « e » (demi-unités) : dehors en A, dehors en B, dedans en B, dedans en A
		/// (les onglets de NkPlanFormeContour) ; et la zone sans onglet [sMin, sMax] (distance à A le long de u), où une
		/// ouverture peut se poser.
		struct NkPlanCotePoly {
			double ax = 0, ay = 0, bx = 0, by = 0, ux = 0, uy = 0, nx = 0, ny = 0, longueur = 0, sMin = 0, sMax = 0;
			NkPlanPoint coins[4];
		};
		bool NkPlanPolyCote(const NkPlanForme &f, nk_int32 cote, nk_int64 e, NkPlanCotePoly &c);
		/// Le point (demi-unités) à la distance « s » de A le long du côté, décalé de « d » vers le dehors.
		NkPlanPoint NkPlanCotePoint(const NkPlanCotePoly &c, double s, double d);

	} // namespace plan
} // namespace nkentseu
