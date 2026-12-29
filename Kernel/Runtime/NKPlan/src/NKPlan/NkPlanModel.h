// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanModel.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La maquette 3D d'un plan : murs déduits extrudés, ouvertures percées, dalles, toits, escaliers et formes,
 * faits de boîtes disjointes et de solides convexes fermés ; export OBJ et MTL, vues axonométriques.
 * @note Les unités (la demi-unité, 0,05 mm), le repère de l'OBJ et les choix de construction :
 *       Docs/reference/fr/NKPlan/NkPlanModel.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANMODEL_H__
#define __NKENTSEU_NKPLAN_NKPLANMODEL_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/** @brief Épaisseur des dalles : 0,20 m, en unités de 0,1 mm. */
		static constexpr nk_int64 NK_PLAN_SLAB = 2000;

		/** @brief Hauteur des portes : 2,10 m, en unités (le format ne la dit pas). */
		static constexpr nk_int64 NK_PLAN_DOOR_HEIGHT = 21000;

		/** @brief Hauteur d'un muret : 1,00 m, en unités. */
		static constexpr nk_int64 NK_PLAN_LOW_WALL_HEIGHT = 10000;

		/**
		 * @enum NkPlanBoxKind
		 * @brief La nature d'une boîte ou d'un solide de la maquette : elle choisit sa matière et sa couleur dans les
		 * vues.
		 */
		enum class NkPlanBoxKind {
			NK_PlanBoxKind_Wall,		   ///< un mur (extérieur ou cloison)
			NK_PlanBoxKind_Low_Wall,	   ///< un muret
			NK_PlanBoxKind_Around_Opening, ///< l'allège ou le linteau autour d'une ouverture percée
			NK_PlanBoxKind_Floor,		   ///< une dalle de sol
			NK_PlanBoxKind_Ceiling,		   ///< un toit plat ou un plafond
			NK_PlanBoxKind_Joinery, ///< le cadre d'une fenêtre ou d'une porte, le vantail plein d'une porte extérieure
			NK_PlanBoxKind_Glazing, ///< le verre d'une fenêtre ou d'une porte vitrée, au milieu de l'épaisseur du mur
			NK_PlanBoxKind_Step,	///< une marche d'escalier (droit ou tournant)
			NK_PlanBoxKind_Roofing, ///< un toit en pente ou une coupole
			NK_PlanBoxKind_Column	///< une colonne, ou le noyau d'un escalier tournant
		};

		/** @brief Largeur d'un montant de cadre de fenêtre ou de porte : 0,05 m, en unités. */
		static constexpr nk_int64 NK_PLAN_FRAME = 500;

		/** @brief Profondeur d'un montant de cadre : 0,07 m, en unités. */
		static constexpr nk_int64 NK_PLAN_FRAME_DEPTH = 700;

		/** @brief Épaisseur d'un vitrage : 0,02 m, en unités. */
		static constexpr nk_int64 NK_PLAN_GLASS = 200;

		/** @brief Épaisseur d'un vantail plein : 0,04 m, en unités. */
		static constexpr nk_int64 NK_PLAN_DOOR_LEAF = 400;

		// (FORMES-2) les garde-corps des pièces ouvertes en hauteur, les acrotères des toits plats

		/** @brief Hauteur d'un garde-corps : 1,00 m au-dessus du sol fini, en unités. */
		static constexpr nk_int64 NK_PLAN_RAILING_HEIGHT = 10000;

		/** @brief Épaisseur d'un garde-corps : 0,05 m, en unités. */
		static constexpr nk_int64 NK_PLAN_RAILING_THICKNESS = 500;

		/**
		 * @brief Chute à partir de laquelle un garde-corps est posé : le sol est à 1 m au moins au-dessus du terrain,
		 * en unités.
		 */
		static constexpr nk_int64 NK_PLAN_RAILING_DROP = 10000;

		/** @brief Hauteur d'un acrotère : 0,50 m au-dessus du haut des murs, en unités. */
		static constexpr nk_int64 NK_PLAN_PARAPET_HEIGHT = 5000;

		/**
		 * @struct NkPlanBox
		 * @brief Une boîte de la maquette, alignée sur les axes : un maillage fermé de 12 triangles tournés vers
		 * l'extérieur. Deux boîtes ne se chevauchent jamais.
		 */
		struct NkPlanBox {
				nk_int64 x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0,
						 z1 = 0; ///< les coins, en demi-unités (0,05 mm) ; z absolu
				NkPlanBoxKind kind = NkPlanBoxKind::NK_PlanBoxKind_Wall; ///< sa nature (matière, couleur)
				nk_int32 object = 0;									 ///< l'objet OBJ auquel elle appartient
				nk_int32 level = 0; ///< le rang du niveau dans tout le document (bâtiment après bâtiment)
		};

		/**
		 * @struct NkPlanVertex3
		 * @brief Un sommet de solide, en demi-unités (0,05 mm).
		 */
		struct NkPlanVertex3 {
				nk_int64 x = 0, y = 0, z = 0; ///< x, y : ceux du plan ; z : la verticale absolue
		};

		/**
		 * @struct NkPlanSolid
		 * @brief Un solide convexe fermé : un segment de mur courbe, une marche tournante, une cellule de coupole, un
		 * pan de toit. Deux solides d'une même forme ne se chevauchent pas : le volume d'une forme est la somme des
		 * leurs.
		 */
		struct NkPlanSolid {
				// Ses sommets.
				NkVector<NkPlanVertex3> vertices;

				// Ses faces planes, à la suite : le nombre de sommets de la face, puis leurs indices dans « vertices »,
				// dans le sens trigonométrique vu du dehors.
				NkVector<nk_int32> faces;

				NkPlanBoxKind kind = NkPlanBoxKind::NK_PlanBoxKind_Wall; ///< sa nature (matière, couleur)
				nk_int32 object = 0;									 ///< l'objet OBJ auquel il appartient
				nk_int32 level = 0; ///< le rang du niveau dans tout le document (bâtiment après bâtiment)
		};

		/**
		 * @struct NkPlanModel
		 * @brief La maquette 3D d'un document, remplie par NkPlanBuildModel : ses objets OBJ, ses boîtes, ses solides
		 * et le compte des ouvertures percées.
		 */
		struct NkPlanModel {
				NkVector<NkString>
					objects; ///< le nom de chaque objet (« <bâtiment>_<niveau>_murs », « ..._sol_<pièce> »...)
				NkVector<NkString> materials; ///< sa matière (usemtl) : enduit, sol, dalle
				NkVector<NkPlanBox> boxes;	  ///< les boîtes, disjointes
				nk_int32 openings = 0;		  ///< les portes et fenêtres effectivement percées dans un mur
				nk_int32 glazings = 0;		  ///< celles qui ont reçu un verre (fenêtres, baies, coulissantes)
				NkVector<NkString>
					unplacedOpenings;		  ///< celles qui ne tombent sur aucun mur (rien à percer), « niveau/nom »
				NkVector<NkPlanSolid> solids; ///< les formes et les marches tournantes
				nk_int32 curvedOpenings = 0;  ///< les ouvertures percées dans un mur courbe
		};

		/**
		 * @fn NkPlanBuildModel
		 * @brief Construit la maquette de tout le document : chaque niveau de chaque bâtiment, posé à sa hauteur.
		 * @param doc Le plan lu.
		 * @param m   Remplacée entièrement par la maquette (son contenu d'avant est perdu).
		 * @note Fonction pure : elle ne lit que le document et la mutation de banc (NK_PLAN_MUTATION).
		 */
		void NkPlanBuildModel(const NkPlanDocument &doc, NkPlanModel &m);

		/**
		 * @fn NkPlanModelObj
		 * @brief Le texte OBJ de la maquette, en mètres, Y vers le haut (X = x, Y = z, Z = -y : l'orientation des faces
		 * est gardée).
		 * @param doc    Le plan (son titre va dans l'en-tête du fichier).
		 * @param m      La maquette, construite par NkPlanBuildModel sur ce plan.
		 * @param mtllib Le nom du .mtl à citer par « mtllib » ; nul ou vide : aucun.
		 * @return Le texte complet du fichier .obj.
		 */
		NkString NkPlanModelObj(const NkPlanDocument &doc, const NkPlanModel &m, const char *mtllib = nullptr);

		/**
		 * @fn NkPlanModelMtl
		 * @brief Le .mtl des matières que la maquette emploie (Kd, Pr), à écrire à côté du .obj sous le même nom.
		 * @param m La maquette.
		 * @return Le texte complet du fichier .mtl.
		 */
		NkString NkPlanModelMtl(const NkPlanModel &m);

		/**
		 * @fn NkPlanModelViews
		 * @brief Une page HTML à regarder : une vue axonométrique ombrée et filaire par niveau, sans les plafonds.
		 * @param doc Le plan (son titre est celui de la page).
		 * @param m   La maquette, construite par NkPlanBuildModel sur ce plan.
		 * @return La page HTML complète, SVG en ligne, sans ressource externe.
		 */
		NkString NkPlanModelViews(const NkPlanDocument &doc, const NkPlanModel &m);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANMODEL_H__
