/**
 * @file NkPlanStructure.h
 * @brief Le modèle de structure tiré du plan (28/12/2026) : plans porteurs, panneaux de dalle, poutres, poteaux et
 *        semelles d'un bâtiment à pièces rectangulaires, en béton armé (ossature poteaux et poutres, remplissage en
 *        maçonnerie). Rien n'est écrit dans le plan : le modèle se déduit du document, comme les murs.
 * @note NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure reste
 *       nécessaire (NkPlanStructSafeguardText).
 * @note La loi, pas à pas : Docs/reference/fr/NKPlan/NkPlanStructure.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANSTRUCTURE_H__
#define __NKENTSEU_NKPLAN_NKPLANSTRUCTURE_H__

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @enum NkPlanStructMutation
		 * @brief Les contre-épreuves du banc de la structure : chacune casse une loi exprès.
		 * @note Choisie par la variable d'environnement NK_PLAN_STRUCTURE_MUTATION ; aucune en usage normal.
		 */
		enum class NkPlanStructMutation : nk_uint8 {
			NK_PlanStructMutation_None, ///< aucune contre-épreuve : les lois sont appliquées
			NK_PlanStructMutation_Slab_Always_One_Way, ///< « dalle_un_seul_sens_toujours » : jamais de lignes à 45
													   ///< degrés
			NK_PlanStructMutation_Equal_Reactions, ///< « reactions_egales » : la moitié à chaque bout, quel que soit le
												   ///< moment
			NK_PlanStructMutation_Wall_Forgotten,  ///< « mur_oublie » : le poids des murs n'est pas compté
			NK_PlanStructMutation_Self_Weight_Forgotten, ///< « poids_propre_oublie » : ni poutres ni poteaux
			NK_PlanStructMutation_Column_Not_Continuous, ///< « poteau_non_continu » : un poteau sans noeud dessous
														 ///< s'arrête
			NK_PlanStructMutation_Uls_Without_Factors,	 ///< « elu_sans_coefficients » : ELU = G + Q
			NK_PlanStructMutation_Roof_Forgotten,		 ///< « toiture_oubliee » : aucune toiture sur le dernier niveau
			NK_PlanStructMutation_Flight_Forgotten, ///< « volee_oubliee » : le poids de la volée d'escalier est oublié
			NK_PlanStructMutation_Setting_Ignored,	///< « reglage_ignore » : les lignes « regle » du plan sont ignorées
			NK_PlanStructMutation_Silent_Shapes,	///< « formes_silencieuses » : les formes non calculées ne sont pas
													///< citées
			NK_PlanStructMutation_Safeguard_Missing, ///< « garde_fou_absent » : la note perd sa phrase de garde
			NK_PlanStructMutation_Single_Usage,		 ///< « usage_unique » : toute pièce prend la charge du logement
			NK_PlanStructMutation_Long_Span_Silent,	 ///< « portee_longue_silencieuse » : une grande portée n'est pas
													 ///< dite
			NK_PlanStructMutation_Table_Head_Not_Repeated ///< « entete_tableau_non_repete » : les en-têtes hors thead
		};

		/**
		 * @fn NkPlanStructActiveMutation
		 * @brief La contre-épreuve active, lue une fois dans NK_PLAN_STRUCTURE_MUTATION (son nom français).
		 * @return La mutation ; NK_PlanStructMutation_None si la variable est absente ou inconnue.
		 * @note Le premier appel n'est pas protégé entre fils : le faire depuis un seul fil.
		 */
		NkPlanStructMutation NkPlanStructActiveMutation();

		/**
		 * @fn NkPlanStructSafeguardText
		 * @brief La phrase de garde, écrite en tête et en pied de chaque page de calcul.
		 * @return « NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure
		 *         reste nécessaire. »
		 */
		const char *NkPlanStructSafeguardText();

		/**
		 * @enum NkPlanPanelKind
		 * @brief Le genre d'un panneau porté par un plan.
		 */
		enum class NkPlanPanelKind : nk_uint8 {
			NK_PlanPanelKind_Floor,		 ///< un plancher : la dalle sous une pièce du niveau
			NK_PlanPanelKind_Flat_Roof,	 ///< une dalle de toiture-terrasse, sur une pièce fermée sans rien au-dessus
			NK_PlanPanelKind_Framed_Roof ///< une charpente (forme « toit » à deux ou quatre pans) : pas de dalle
		};

		/**
		 * @struct NkPlanStructAxis
		 * @brief Un axe de la grille : A, B, C... pour les x croissants, 1, 2, 3... pour les y croissants.
		 */
		struct NkPlanStructAxis {
				NkPlanOrientation orientation =
					NkPlanOrientation::NK_PlanOrientation_V; ///< V : x constant ; H : y constant
				nk_int64 pos = 0;							 ///< sa coordonnée, en unités
				NkString name;								 ///< son nom
		};

		/**
		 * @struct NkPlanStructPanel
		 * @brief Un panneau rectangulaire porté par un plan, entre axes.
		 */
		struct NkPlanStructPanel {
				nk_int32 plane = 0; ///< le plan qui le porte (1 : le plancher du deuxième niveau)
				NkPlanRect rect;	///< son rectangle, en unités
				NkPlanPanelKind kind = NkPlanPanelKind::NK_PlanPanelKind_Floor; ///< son genre
				NkString room;				 ///< la pièce dont il est le sol (plancher) ou le toit (toiture)
				NkString usage;				 ///< le type de cette pièce (plancher) ; « toiture » ou « charpente » sinon
				nk_int64 flightQuarters = 0; ///< la surface de cage d'escalier qu'il recouvre, en quarts (0 : aucune)
		};

		/**
		 * @struct NkPlanStructWall
		 * @brief Un mur qui pèse sur un plan : il repose sur les poutres de sa ligne.
		 */
		struct NkPlanStructWall {
				nk_int32 plane = 0;														 ///< le plan qui le porte
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V; ///< son orientation
				nk_int64 pos = 0;														 ///< sa ligne, en unités
				nk_int64 a = 0;			///< son début le long de la ligne
				nk_int64 b = 0;			///< sa fin le long de la ligne
				nk_int64 thickness = 0; ///< son épaisseur, en unités
				nk_int64 height = 0;	///< sa hauteur, en unités
		};

		/**
		 * @struct NkPlanStructNode
		 * @brief Un noeud d'un plan : un croisement ou un bout de poutres, ou le passage d'un poteau venu du dessus.
		 */
		struct NkPlanStructNode {
				nk_int32 plane = 0;	   ///< son plan
				NkPlanPoint p;		   ///< son point, en unités
				bool onBeam = false;   ///< il est sur une poutre de son plan (sinon : simple passage d'un poteau)
				nk_int32 column = -1;  ///< le poteau qui le porte, ou -1
				nk_int32 footing = -1; ///< la semelle qui le porte (plan 0), ou -1
				NkString name;		   ///< son nom par les axes (« B2 »)
		};

		/**
		 * @struct NkPlanStructBeam
		 * @brief Une travée : une poutre entre deux noeuds voisins d'une même ligne.
		 */
		struct NkPlanStructBeam {
				nk_int32 plane = 0; ///< son plan (0 : une longrine)
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V; ///< son orientation
				nk_int64 pos = 0;														 ///< sa ligne, en unités
				nk_int64 a = 0;		 ///< son début le long de la ligne
				nk_int64 b = 0;		 ///< sa fin le long de la ligne
				nk_int32 nodeA = -1; ///< le noeud de son début
				nk_int32 nodeB = -1; ///< le noeud de sa fin
				NkString name;		 ///< son nom par ses deux noeuds (« B2-C2 »)
		};

		/**
		 * @struct NkPlanStructColumn
		 * @brief Un poteau, sur la hauteur d'un niveau.
		 */
		struct NkPlanStructColumn {
				nk_int32 level = 0;		  ///< le rang du niveau qu'il traverse (0 : le plus bas)
				NkPlanPoint p;			  ///< son point, en unités
				nk_int32 topNode = -1;	  ///< le noeud qu'il porte
				nk_int32 bottomNode = -1; ///< le noeud où il arrive, ou -1 (contre-épreuve seulement)
				nk_int64 height = 0;	  ///< sa hauteur, en unités
				bool continuity = false;  ///< il ne porte aucune poutre en tête : il ne fait que descendre une charge
				NkString name;			  ///< son nom (« P-B2 »)
		};

		/**
		 * @struct NkPlanStructFooting
		 * @brief Une semelle isolée, sous un noeud du plan 0.
		 */
		struct NkPlanStructFooting {
				NkPlanPoint p;		///< son point, en unités
				nk_int32 node = -1; ///< le noeud du plan 0 qu'elle porte
				NkString name;		///< son nom (« S-B2 »)
		};

		/**
		 * @struct NkPlanStructure
		 * @brief Le modèle de structure d'un bâtiment.
		 */
		struct NkPlanStructure {
				NkString building; ///< l'identifiant du bâtiment
				NkVector<nk_int32>
					levelOrder;			   ///< les niveaux du bâtiment, du plus bas au plus haut (index dans levels)
				NkVector<nk_int64> planeZ; ///< l'altitude de chaque plan, en unités (un de plus que de niveaux)
				NkVector<NkPlanStructAxis> axes;		///< la grille d'axes
				NkVector<NkPlanStructPanel> panels;		///< les panneaux
				NkVector<NkPlanStructWall> walls;		///< les murs portés
				NkVector<NkPlanStructNode> nodes;		///< les noeuds
				NkVector<NkPlanStructBeam> beams;		///< les travées
				NkVector<NkPlanStructColumn> columns;	///< les poteaux
				NkVector<NkPlanStructFooting> footings; ///< les semelles
				NkVector<NkString> remarks;	  ///< ce que l'ingénieur doit savoir (poteaux de continuité, limites)
				NkVector<NkString> untreated; ///< les formes du plan qui ne sont PAS calculées, une par ligne
		};

		/**
		 * @fn NkPlanBuildStructure
		 * @brief Tire le modèle de structure d'un bâtiment du plan.
		 * @param doc		Le plan.
		 * @param building	Le bâtiment (un de doc.buildings).
		 * @param output	Remplacé par le modèle.
		 * @return Faux si le bâtiment n'a aucune pièce rectangulaire : le modèle est alors vide, les formes citées.
		 * @note Fonction pure, hors la contre-épreuve de banc.
		 */
		bool NkPlanBuildStructure(const NkPlanDocument &doc, const NkPlanBuilding &building, NkPlanStructure &output);

		/**
		 * @fn NkPlanStructNodeAt
		 * @brief Cherche le noeud d'un plan en un point.
		 * @param structure Le modèle.
		 * @param plane		Le plan.
		 * @param x			L'abscisse, en unités.
		 * @param y			L'ordonnée, en unités.
		 * @return Son index dans structure.nodes, ou -1.
		 */
		nk_int32 NkPlanStructNodeAt(const NkPlanStructure &structure, nk_int32 plane, nk_int64 x, nk_int64 y);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANSTRUCTURE_H__
