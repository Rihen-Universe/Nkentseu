/**
 * @file NkPlanDocument.h
 * @brief Le format texte des plans (.nkplan) : le document en mémoire, son lecteur strict et son écrivain, qui se
 *        relisent à l'identique. Un plan se décrit en données ; le dessin, les surfaces, les règles et la maquette en sortent.
 * @note Le format ligne à ligne, avec un exemple complet : Docs/reference/fr/NKPlan/NkPlanDocument.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANDOCUMENT_H__
#define __NKENTSEU_NKPLAN_NKPLANDOCUMENT_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @brief Les longueurs du plan sont des dix-millièmes de mètre (0,1 mm), en entiers : 10 000 unités par mètre.
		 */
		static constexpr nk_int64 NK_PLAN_UNITS_PER_METER = 10000;

		/**
		 * @brief La plus haute version du format, écrite en tête (« nkplan 3 »).
		 * @note 1 : le format du 23/12 ; 2 : plus « monte <sens> » sur une pièce ; 3 : les formes et les ouvertures
		 * dans un mur courbe. L'écrivain garde la version du document et ne la monte que si son contenu l'exige : un
		 *       fichier de version 1 se relit et se réécrit tel quel.
		 */
		// LA VERSION 4 (26/12) : « hauteur_mur <v|h> <pos> <de> <a> <hauteur> » sur un niveau (muret, mur plus haut,
		/// garde-corps). L'écrivain ne passe à 4 que si une hauteur particulière existe ; un lecteur d'avant refuse la
		/// version. (Avant : « NK_PLAN_VERSION = 3 ».)
		static constexpr nk_int32 NK_PLAN_VERSION = 4;

		/**
		 * @enum NkPlanOrientation
		 * @brief L'orientation d'un mur ou d'une ouverture.
		 */
		enum class NkPlanOrientation : nk_uint8 {
			NK_PlanOrientation_V, ///< vertical : x constant
			NK_PlanOrientation_H  ///< horizontal : y constant
		};

		/**
		 * @struct NkPlanPoint
		 * @brief Un point du plan, en unités (0,1 mm) ; dans la géométrie des formes, en demi-unités.
		 */
		struct NkPlanPoint {
				nk_int64 x = 0, y = 0; ///< x vers l'est, y vers le nord (le repère du plan)
		};

		/**
		 * @struct NkPlanRect
		 * @brief Un rectangle aligné sur les axes, x0 < x1 et y0 < y1.
		 */
		struct NkPlanRect {
				nk_int64 x0 = 0, y0 = 0, x1 = 0,
						 y1 = 0; ///< les coins, en unités (ou en coordonnées doublées, selon l'usage)
		};

		/**
		 * @struct NkPlanValue
		 * @brief Une valeur nommée du programme (« besoin ») ou des règles (« regle ») : un ou plusieurs nombres.
		 */
		struct NkPlanValue {
				NkString key; ///< son nom (« chambre_min », « couloir »...)
				NkVector<nk_int64>
					numbers; ///< ses nombres, en dix-millièmes de la valeur écrite (« 10 » m² donne 100 000)
		};

		/**
		 * @struct NkPlanRoom
		 * @brief Une pièce : un ou plusieurs rectangles (une pièce en L), un type (chambre, eau, circ, sejour,
		 * terrasse...).
		 */
		struct NkPlanRoom {
				NkString id, type, name;	///< son identifiant (unique dans le niveau), son type, son nom affiché
				NkVector<NkPlanRect> rects; ///< ses rectangles, en unités
				bool hasLabel = false;		///< l'étiquette est posée à la main (sinon, au centre)
				NkPlanPoint label;			///< la position de l'étiquette, si hasLabel
				NkString bedroom;			///< la chambre dont elle dépend (une salle d'eau, un dressing), vide sinon
				bool wc = false;			///< un WC seul (sa règle de surface est « wc_min », pas « douche_min »)
				NkString curve;				///< une forme courbe dessinée par-dessus (son nom), vide sinon
				NkString
					dwelling; ///< le logement auquel elle appartient (« commun » : les parties communes), vide sinon
				NkString material;		 ///< la matière de son sol (pierre, carrelage...), vide sinon
				bool nameHidden = false; ///< son nom n'est pas écrit sur le plan
				NkString riseDirection; ///< (version 2) le sens de montée d'un escalier : +x, -x, +y ou -y ; vide sinon
				nk_int32 line = 0;		///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/**
		 * @struct NkPlanPair
		 * @brief Deux pièces citées ensemble (« sans_mur », « muret »).
		 */
		struct NkPlanPair {
				NkString a, b;	   ///< les identifiants des deux pièces
				nk_int32 line = 0; ///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/**
		 * @struct NkPlanSolidWall
		 * @brief Un mur plein forcé entre une pièce ouverte et l'extérieur (« plein »).
		 */
		struct NkPlanSolidWall {
				NkString room;															 ///< l'identifiant de la pièce
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V; ///< l'orientation du mur
				nk_int64 pos = 0;  ///< sa ligne (x d'un mur vertical, y d'un mur horizontal), en unités
				nk_int32 line = 0; ///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/**
		 * @struct NkPlanDoor
		 * @brief Une porte, sur le mur entre « a » et « b » (b peut être « dehors »).
		 */
		struct NkPlanDoor {
				NkString type; ///< battant, double, coulissante, baie...
				NkString a, b; ///< les deux pièces (identifiants) ; « dehors » pour l'extérieur
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V; ///< l'orientation du mur
				nk_int64 pos = 0, center = 0,
						 width = 0; ///< la ligne du mur, le milieu de la porte le long du mur, sa largeur (unités)
				NkString toward;	///< la pièce où le battant s'ouvre, ou « dehors » ; vide pour une baie sans battant
				NkString hinge;		///< min ou max ; vide si sans objet
				NkString name;		///< son nom affiché, vide sinon
				bool locked = false;	   ///< fermée à clé
				bool publicAccess = false; ///< un accès du public
				nk_int32 line = 0;		   ///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/**
		 * @struct NkPlanWindow
		 * @brief Une fenêtre d'une pièce.
		 */
		struct NkPlanWindow {
				NkString room;															 ///< l'identifiant de la pièce
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V; ///< l'orientation du mur
				nk_int64 pos = 0, center = 0, width = 0, sill = 0,
						 height = 0; ///< ligne, milieu, largeur, allège, hauteur (unités)
				NkString toward;	 ///< où elle donne (« dehors » le plus souvent)
				NkString name;		 ///< son nom affiché, vide sinon
				nk_int32 line = 0;	 ///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/**
		 * @struct NkPlanDimension
		 * @brief Une ligne de cote écrite dans le plan (« cote x0 y0 x1 y1 decalage d »).
		 */
		struct NkPlanDimension {
				NkPlanPoint a, b;	 ///< les deux points cotés, en unités
				nk_int64 offset = 0; ///< le décalage de la ligne de cote, en unités
				NkString text;		 ///< vide : la longueur mesurée
		};

		/**
		 * @enum NkPlanShapeKind
		 * @brief Le genre d'une forme (version 3 du format).
		 */
		enum class NkPlanShapeKind : nk_uint8 {
			NK_PlanShapeKind_Round_Hall,   ///< une pièce ronde (son mur suit le cercle)
			NK_PlanShapeKind_Polygon_Hall, ///< une pièce polygonale convexe (un mur par côté)
			NK_PlanShapeKind_Arc_Wall,	   ///< un mur courbe, ouvert à ses deux bouts
			NK_PlanShapeKind_Column,	   ///< une colonne cylindrique pleine
			NK_PlanShapeKind_Dome,		   ///< une demi-sphère creuse posée sur le haut du niveau
			NK_PlanShapeKind_Gable_Roof,   ///< un toit à deux pans et deux pignons
			NK_PlanShapeKind_Hip_Roof,	   ///< un toit à quatre pans (deux croupes)
			NK_PlanShapeKind_Spiral_Stair, ///< un escalier hélicoïdal autour d'un noyau
			NK_PlanShapeKind_Vault_Roof ///< (FORMES-2) une voûte en berceau : un demi-cylindre creux sur les murs, deux
										///< tympans
		};

		/**
		 * @struct NkPlanShape
		 * @brief Une forme d'un niveau (version 3 du format). Les champs qui ne servent pas à son genre restent à zéro.
		 * Longueurs en unités, angles en dix-millièmes de degré.
		 */
		struct NkPlanShape {
				NkString id; ///< son identifiant (unique dans le niveau)
				NkPlanShapeKind kind = NkPlanShapeKind::NK_PlanShapeKind_Column; ///< son genre
				NkString type, name;		  ///< une salle : son type d'usage et son nom
				NkString dwelling, material;  ///< une salle : comme une pièce
				bool nameHidden = false;	  ///< une salle : son nom n'est pas écrit
				NkVector<NkPlanPoint> points; ///< une salle polygonale : ses sommets (axe du mur), dans l'ordre écrit
				nk_int64 cx = 0, cy = 0;	  ///< le centre (cercle, arc, colonne, coupole, escalier tournant)
				nk_int64 r = 0;	 ///< le rayon (axe du mur ; colonne ; coupole : extérieur ; escalier : intérieur)
				nk_int64 r2 = 0; ///< l'escalier tournant : le rayon extérieur
				nk_int64 a0 = 0, a1 = 0; ///< le mur en arc : de a0 à a1 ; l'escalier : départ (a0) et tour (a1, signé)
				nk_int64 thickness = 0;	 ///< écrite (« ep ») ou 0 : l'épaisseur des murs extérieurs (coupole : idem)
				nk_int64 height = 0;	 ///< une colonne : écrite (« h ») ou 0 : sous la dalle du niveau
				NkPlanRect rect;		 ///< un toit : le rectangle qu'il couvre (avant débord)
				nk_int64 pitch = 0;		 ///< un toit : sa pente, en dix-millièmes de degré
				NkPlanOrientation ridge =
					NkPlanOrientation::NK_PlanOrientation_H; ///< un toit à deux pans : NK_H, faîtage parallèle à x ;
															 ///< NK_V, à y
				nk_int64 overhang = 0;						 ///< un toit : son débord tout autour
				nk_int32 steps = 0;							 ///< un escalier tournant : son nombre de marches
				nk_int32 line = 0;							 ///< ligne du fichier (diagnostic ; ni écrite ni comparée)

				/**
				 * @brief Une salle ronde écrite « sphere » : son mur est une demi-sphère creuse posée au sol (de rayon
				 * d'axe r), qui la couvre aussi ; ses ouvertures se placent par angle, comme sur une salle ronde.
				 */
				bool sphere = false;
		};

		/**
		 * @struct NkPlanCurvedOpening
		 * @brief Une porte ou une fenêtre dans un mur courbe (le mur d'une salle ronde ou un mur en arc), ou dans un
		 * côté d'une salle polygonale (version 3 du format).
		 */
		struct NkPlanCurvedOpening {
				NkString shape;				   ///< l'identifiant de la forme percée
				bool door = false;			   ///< une porte (sinon une fenêtre)
				NkString type;				   ///< une porte : battant, baie, coulissante...
				nk_int64 angle = 0;			   ///< l'angle de son milieu, en dix-millièmes de degré
				nk_int64 width = 0;			   ///< sa largeur, mesurée sur l'axe du mur (unités)
				nk_int64 sill = 0, height = 0; ///< une fenêtre ; une porte : allège 0 et hauteur des portes
				NkString toward, name;		   ///< où elle donne (comme une porte droite) ; son nom affiché, vide sinon
				nk_int32 line = 0;			   ///< ligne du fichier (diagnostic ; ni écrite ni comparée)

				/**
				 * @brief Sur une salle polygonale : le côté percé (1 : du 1er sommet écrit au 2e ; 0 : placée par son
				 * angle).
				 */
				nk_int32 side = 0;

				/**
				 * @brief Sur une salle polygonale : la distance, sur l'axe du mur, du premier sommet du côté au milieu
				 * de l'ouverture (unités).
				 */
				nk_int64 center = 0;
		};

		/// @brief (version 4) La hauteur particulière d'un tronçon de mur, au-dessus du sol du niveau.
		struct NkPlanWallHeight {
				/// @brief sens du tronçon (V : vertical)
				NkPlanOrientation orientation = NkPlanOrientation::NK_PlanOrientation_V;
				nk_int64 pos = 0, from = 0, to = 0, h = 0; ///< sa ligne, son étendue, sa hauteur (unités)
				nk_int32 line = 0; ///< numéro de ligne dans le texte du plan lu, pour les messages ; 0 : aucune
		};

		/**
		 * @struct NkPlanLevel
		 * @brief Un niveau d'un bâtiment : sa hauteur, ses pièces, ses ouvertures, ses cotes et ses formes. Les murs ne
		 * s'y écrivent pas : ils se déduisent des pièces (NkPlanWalls).
		 */
		struct NkPlanLevel {
				NkString id, name, shortName; ///< son identifiant, son nom affiché, son nom court (onglets, cartouche)
				nk_int64 z = 0, h = 0;		  ///< altitude du sol fini et hauteur d'étage
				NkVector<NkPlanRoom> rooms;	  ///< ses pièces
				NkVector<NkPlanPair> noWallPairs, lowWalls; ///< les paires « sans_mur » et « muret »
				NkVector<NkPlanSolidWall> solidWalls;		///< les murs pleins forcés (« plein »)
				NkVector<NkPlanDoor> doors;					///< ses portes droites
				NkVector<NkPlanWindow> windows;				///< ses fenêtres droites
				NkVector<NkPlanDimension> dimensions;		///< ses cotes écrites
				NkVector<NkPlanShape> shapes;				///< ses formes (version 3)
				NkVector<NkPlanCurvedOpening>
					curvedOpenings;						///< ses ouvertures dans un mur courbe ou polygonal (version 3)
				NkVector<NkPlanWallHeight> wallHeights; ///< (version 4) vide : tous les murs à leur hauteur d'usage
		};

		/**
		 * @struct NkPlanBuilding
		 * @brief Un bâtiment : ses niveaux, et, si elle est écrite, son emprise.
		 */
		struct NkPlanBuilding {
				NkString id, name;			  ///< son identifiant et son nom affiché
				bool hasFootprint = false;	  ///< l'emprise est écrite (« emprise x0 y0 x1 y1 »)
				NkPlanRect footprint;		  ///< l'emprise, en unités, si hasFootprint
				NkVector<NkPlanLevel> levels; ///< ses niveaux, dans l'ordre écrit
		};

		/**
		 * @struct NkPlanTerrain
		 * @brief Le terrain d'un plan (« terrain ») : ses dimensions, la rue et le nord.
		 */
		struct NkPlanTerrain {
				nk_int64 width = 0, depth = 0,
						 street = 0; ///< largeur (x), profondeur (y), largeur de la rue, en unités
				nk_int64 north = 0;	 ///< la direction du nord, en dix-millièmes de degré

				/**
				 * @brief Le côté de la rue : « sud » par défaut (rien d'écrit), « nord », « est », « ouest ».
				 * @note Écrit : `terrain ... nord 0 cote_rue est de 4 a 20` (« de a a b » : la rue ne longe qu'un
				 * segment de cette limite).
				 */
				NkString streetSide;

				bool hasStreetSegment = false;		   ///< la rue ne longe qu'un segment de sa limite
				nk_int64 streetFrom = 0, streetTo = 0; ///< ce segment, depuis le coin ouest ou sud, en unités
		};

		/**
		 * @struct NkPlanDocument
		 * @brief Le document entier : ce que NkPlanRead remplit et ce que NkPlanWrite écrit.
		 */
		struct NkPlanDocument {
				nk_int32 version = 1;		  ///< la version lue en tête (1 à 3) ; l'écrivain la garde
				NkString title, status, date; ///< le titre, l'état (« ESQUISSE »...) et la date, tels qu'écrits
				bool hasTerrain = false;	  ///< un terrain est écrit
				NkPlanTerrain terrain;		  ///< le terrain, si hasTerrain
				nk_int64 exteriorWall = 2000, interiorWall = 1200; ///< épaisseurs (0,20 m et 0,12 m par défaut)

				/**
				 * @brief La ligne « acrotere <hauteur> » est écrite.
				 * @note Sans elle, les acrotères des toits plats ont la hauteur par défaut (NK_PLAN_PARAPET_HEIGHT,
				 * 0,50 m) ; l'écrivain ne l'écrit que si elle a été lue.
				 */
				bool hasParapet = false;

				nk_int64 parapetHeight = 0;	  ///< la hauteur écrite des acrotères, en unités (0 : aucun)
				bool hasOpenTypes = false;	  ///< la liste des types ouverts est écrite (sinon : celle par défaut)
				NkVector<NkString> openTypes; ///< les types de pièce OUVERTS de ce plan (pas de mur vers dehors)
				NkVector<NkPlanValue> needs;  ///< le programme (« besoin »)
				NkVector<NkPlanValue> rules;  ///< les valeurs des règles (« regle »), lues par NkPlanRule
				NkVector<NkPlanBuilding> buildings; ///< les bâtiments, dans l'ordre écrit
		};

		/**
		 * @struct NkPlanError
		 * @brief Ce que rend un lecteur qui refuse : la ligne fautive et la phrase.
		 */
		struct NkPlanError {
				nk_int32 line = 0; ///< la ligne fautive, à partir de 1 ; 0 : le fichier entier
				NkString message;  ///< la phrase, en français
		};

		/**
		 * @enum NkPlanMutation
		 * @brief Les contre-épreuves des bancs : chacune casse volontairement une loi, pour prouver qu'un banc la voit.
		 * @note Choisie par la variable d'environnement NK_PLAN_MUTATION (NkPlanActiveMutation) ; aucune en usage
		 *       normal.
		 */
		enum class NkPlanMutation {
			NK_PlanMutation_None, ///< aucune contre-épreuve : les lois sont appliquées
			NK_PlanMutation_Writer_Forgets_Direction, ///< l'écrivain n'écrit pas le « vers » des portes (l'aller-retour
													  ///< perd le sens)
			NK_PlanMutation_Lax_Reader,				  ///< le lecteur saute les mots inconnus au lieu de refuser
			NK_PlanMutation_Walls_Not_Subtracted,	  ///< la surface nette oublie les murs (surface brute)
			NK_PlanMutation_No_Wall_Ignored,		  ///< les « sans_mur » sont ignorés (une cloison de trop)
			NK_PlanMutation_Partition_As_Wall,		  ///< les cloisons prennent l'épaisseur des murs extérieurs
			NK_PlanMutation_Silent_Rules,			  ///< le vérificateur ne signale rien
			NK_PlanMutation_Dwellings_Ignored,		  ///< le mur épais entre deux logements est oublié
			NK_PlanMutation_Open_Types_Ignored,		  ///< la liste « ouverts » du plan est ignorée (la liste par défaut
													  ///< s'applique)
			NK_PlanMutation_Drawing_Gross_Area, ///< le dessin écrit la surface brute (murs non déduits) au lieu de la
												///< nette
			NK_PlanMutation_Drawing_Tight_Dimensions, ///< la chaîne de cotes garde le seuil réel de 0,35 m, quelle que
													  ///< soit l'échelle
			NK_PlanMutation_Drawing_Without_Dwelling, ///< le tableau des surfaces ne dit pas le logement de chaque
													  ///< pièce
			NK_PlanMutation_Model_Openings_Filled,	  ///< la maquette ne perce ni portes ni fenêtres
			NK_PlanMutation_Model_Missing_Face,		  ///< l'export OBJ oublie un triangle par boîte (maillage ouvert)
			NK_PlanMutation_Drawing_Unguarded_Furniture, ///< escaliers et meubles posés sans regarder les murs ni les
														 ///< portes
			NK_PlanMutation_Model_Without_Normals, ///< l'export OBJ n'écrit pas `vn` (NKCraft verrait les faces de dos)
			NK_PlanMutation_Stair_Rise_Ignored,	   ///< le dessin ignore le sens de montée écrit dans le plan
			NK_PlanMutation_Naive_Uses,	  ///< la table des meubles d'avant : toute pièce d'eau reçoit douche et lavabo
			NK_PlanMutation_Model_Groove, ///< les murs extérieurs s'arrêtent sous la dalle (une rainure à chaque
										  ///< plancher)
			NK_PlanMutation_Model_Roof_Last_Only,  ///< un toit au dernier niveau seulement (un niveau en retrait reste
												   ///< ouvert)
			NK_PlanMutation_Model_Single_Material, ///< une seule matière pour les murs, les sols et les toits
			NK_PlanMutation_Model_Without_Glazing, ///< les ouvertures restent des trous : ni cadre, ni verre, ni
												   ///< vantail
			NK_PlanMutation_Model_Storeys_Without_Openings, ///< les ouvertures des niveaux au-dessus du sol ne sont pas
															///< percées
			NK_PlanMutation_Elevation_Fixed_Height,	 ///< façades et coupes supposent des étages de 3,00 m au lieu des
													 ///< hauteurs du plan
			NK_PlanMutation_Elevation_Inverted_Face, ///< les façades vues depuis +y et -x ne sont pas retournées
													 ///< (gauche et droite échangées)
			NK_PlanMutation_Elevation_Without_Occlusion, ///< une ouverture cachée par un volume posé devant est dite
														 ///< visible
			// (version 3, les formes)
			NK_PlanMutation_Shape_Writer_Forgets,  ///< l'écrivain oublie l'épaisseur écrite d'une forme (l'aller-retour
												   ///< la perd)
			NK_PlanMutation_Shape_Circle_Diameter, ///< le rayon d'une salle ronde est lu comme un diamètre
			NK_PlanMutation_Shape_Poly_Without_Inset,	   ///< le sol d'une salle polygonale va jusqu'à l'axe du mur
														   ///< (surface brute)
			NK_PlanMutation_Shape_Arc_Without_Opening,	   ///< les ouvertures d'un mur courbe ne sont pas percées
			NK_PlanMutation_Shape_Square_Column,		   ///< une colonne est construite comme un pilier carré
			NK_PlanMutation_Shape_Flattened_Dome,		   ///< une coupole monte à la moitié de son rayon
			NK_PlanMutation_Shape_Roof_Pitch_Ignored,	   ///< le faîtage d'un toit est à 1 m, quelle que soit la pente
			NK_PlanMutation_Shape_Hip_Roof_As_Gable,	   ///< un toit à quatre pans est construit à deux pans
			NK_PlanMutation_Shape_Stair_Direction_Ignored, ///< un escalier tournant tourne toujours dans le sens
														   ///< trigonométrique
			NK_PlanMutation_Shape_Steps_Missing,		   ///< un escalier droit n'a pas de marches dans la maquette
			NK_PlanMutation_Shape_Flipped_Solids,		   ///< les faces des solides sont tournées vers l'intérieur
			NK_PlanMutation_Shape_Section_Ignored, ///< les coupes ne coupent pas les solides (ils restent en élévation)
			NK_PlanMutation_Shape_Facade_Ignored,  ///< les façades ne dessinent pas les solides
			NK_PlanMutation_Shape_Plan_Ignored,	   ///< le plan d'un niveau ne dessine pas les formes
			NK_PlanMutation_Shape_Stairwell_Missing, ///< aucune trémie : le sol du dessus passe au-dessus des escaliers
													 ///< (droits et tournants)
			// (FORMES-2, 23/12 soir)
			NK_PlanMutation_Shape_Roof_Solid, ///< le toit redevient un volume plein, sans pignons (la première version)
			NK_PlanMutation_Shape_Tiled_Gable, ///< les pignons prennent la matière des tuiles au lieu de celle du mur
			NK_PlanMutation_Shape_Poly_Without_Opening, ///< les côtés d'une salle polygonale restent pleins, sans porte
														///< ni fenêtre
			NK_PlanMutation_Shape_Flattened_Sphere, ///< la demi-sphère d'une salle sphérique monte à la moitié de son
													///< rayon
			NK_PlanMutation_Shape_Vault_Without_Tympanum, ///< la voûte en berceau perd ses deux tympans
			NK_PlanMutation_Shape_Flattened_Vault,		  ///< la voûte en berceau monte à la moitié de son rayon
			NK_PlanMutation_Shape_Railing_Missing,		  ///< les pièces ouvertes en hauteur n'ont pas de garde-corps
			NK_PlanMutation_Shape_Parapet_Missing,		  ///< les toits plats n'ont pas d'acrotère
			NK_PlanMutation_Shape_Section_Line_Missing, ///< les plans des niveaux ne portent pas les traits des coupes
			NK_PlanMutation_Shape_Site_Plan_Missing,	///< le dossier n'a pas de plan de masse
			NK_PlanMutation_Shape_Section_Line_Half,	///< les traits des coupes à la moitié de leur coordonnée (le
														///< premier essai)
			NK_PlanMutation_Shape_Railing_On_Axis,		///< les garde-corps sur l'axe du bord, dépassant la dalle (le
														///< premier essai)
			NK_PlanMutation_Shape_Parapet_Line_Ignored, ///< la ligne « acrotere » est lue mais la maquette garde la
														///< hauteur par défaut
			NK_PlanMutation_Shape_Setback_Bounding,		///< les reculs depuis l'englobant à l'axe des murs (le premier
														///< essai)
			NK_PlanMutation_Shape_Street_Side_Ignored,	///< la rue reste au sud quel que soit « cote_rue »
			NK_PlanMutation_Shape_Footprint_Axis,		///< l'emprise et le CES à l'axe des murs (FORMES-2), pas au nu
														///< extérieur
			NK_PlanMutation_Hole_Single_Box ///< (24/12) le trou mesuré dans UNE boîte pour tout le niveau (avant :
											///< deux bâtisses séparées d'un même niveau faisaient un faux « trou »)
			,
			NK_PlanMutation_Wall_Height_Ignored ///< (version 4) la maquette ignore « hauteur_mur »
		};
		/**
		 * @fn NkPlanActiveMutation
		 * @brief La contre-épreuve active, lue dans la variable d'environnement NK_PLAN_MUTATION (sa valeur est le nom
		 * français de la mutation, « lecteur_laxiste » par exemple).
		 * @return La mutation ; NK_PlanMutation_None si la variable est absente ou inconnue.
		 * @note Lue une seule fois, au premier appel, puis gardée pour tout le processus. Ce premier appel n'est pas
		 *       protégé entre fils : le faire depuis un seul fil.
		 */
		NkPlanMutation NkPlanActiveMutation();

		// Les nombres : des dix-millièmes, écrits et relus sans flottant.

		/**
		 * @fn NkPlanNumberText
		 * @brief Écrit une longueur en mètres : « 12.3456 », « 0.12 », « -1 » (zéros de fin retirés).
		 * @param v La valeur, en dix-millièmes (unités du plan).
		 * @return Le texte, avec un point décimal ; relu par NkPlanParseNumber, il redonne v.
		 */
		NkString NkPlanNumberText(nk_int64 v);

		/**
		 * @fn NkPlanParseNumber
		 * @brief Lit un nombre écrit avec un point décimal (« -12.5 »), en dix-millièmes.
		 * @param text   Le texte, terminé par un zéro ; tout le texte doit être le nombre.
		 * @param output Reçoit la valeur, en dix-millièmes (« 12.5 » donne 125 000).
		 * @return Faux si ce n'est pas un nombre, s'il a plus de 4 décimales ou plus de 12 chiffres entiers.
		 */
		bool NkPlanParseNumber(const char *text, nk_int64 &output);

		// La lecture et l'écriture : un fichier abîmé est refusé, jamais deviné.

		/**
		 * @fn NkPlanRead
		 * @brief Lit un document depuis son texte.
		 * @param text   Le texte UTF-8 (une marque d'ordre des octets en tête est permise) ; il n'a pas à finir par un
		 *               zéro.
		 * @param length Sa longueur, en octets.
		 * @param doc    Remplacé par le document lu ; après un refus, son contenu ne vaut rien.
		 * @param error  Remis à zéro, puis rempli si le texte est refusé.
		 * @return Faux si le texte est abîmé (mot inconnu, nombre faux, référence à une pièce absente...) : rien n'est
		 *         deviné, et « error » dit la ligne et la raison.
		 * @note Fonction pure, sans état partagé hors de la mutation de banc.
		 */
		bool NkPlanRead(const char *text, nk_size length, NkPlanDocument &doc, NkPlanError &error);

		/**
		 * @fn NkPlanWrite
		 * @brief Écrit le document sous sa forme canonique, celle que relit NkPlanRead.
		 * @param doc Le document.
		 * @return Le texte complet, à la version du document, montée seulement si son contenu l'exige (« monte » : 2 ;
		 *         une forme : 3) ; le relire donne un document égal (NkPlanEqual).
		 */
		NkString NkPlanWrite(const NkPlanDocument &doc);

		/**
		 * @fn NkPlanReadFile
		 * @brief Lit un fichier .nkplan (NKFileSystem), puis son texte par NkPlanRead.
		 * @param path  Le chemin du fichier.
		 * @param doc   Remplacé par le document lu.
		 * @param error Rempli si la lecture échoue ; ligne 0 si le fichier n'existe pas.
		 * @return Faux si le fichier n'existe pas ou si son texte est refusé.
		 */
		bool NkPlanReadFile(const char *path, NkPlanDocument &doc, NkPlanError &error);

		/**
		 * @fn NkPlanWriteFile
		 * @brief Écrit un fichier .nkplan : le texte de NkPlanWrite, octet pour octet (NKFileSystem).
		 * @param path Le chemin du fichier, remplacé s'il existe.
		 * @param doc  Le document.
		 * @return Faux si le fichier n'a pas pu être écrit.
		 */
		bool NkPlanWriteFile(const char *path, const NkPlanDocument &doc);

		/**
		 * @fn NkPlanEqual
		 * @brief Compare deux documents sur tout ce qui s'écrit (les numéros de ligne ne comptent pas).
		 * @param a     Le premier document.
		 * @param b     Le second.
		 * @param where Vidé, puis, s'ils diffèrent, rempli de l'endroit de la première différence
		 *              (« batiment maison, niveau rdc, piece sejour : rects »).
		 * @return Vrai si les deux documents sont égaux.
		 */
		bool NkPlanEqual(const NkPlanDocument &a, const NkPlanDocument &b, NkString &where);

		// Les accès.

		/**
		 * @fn NkPlanRule
		 * @brief La valeur d'une règle (« regle <nom> <nombre> »).
		 * @param doc    Le plan.
		 * @param key    Le nom de la règle (« chambre_min »...).
		 * @param output Reçoit son premier nombre, en dix-millièmes de la valeur écrite.
		 * @return Faux si la règle n'est pas écrite ; « output » n'est alors pas touché.
		 */
		bool NkPlanRule(const NkPlanDocument &doc, const char *key, nk_int64 &output);

		/**
		 * @fn NkPlanRoomIndex
		 * @brief Cherche une pièce par son identifiant dans un niveau.
		 * @param n  Le niveau.
		 * @param id L'identifiant de la pièce.
		 * @return Son indice dans n.rooms, ou -1 si elle n'y est pas.
		 */
		nk_int32 NkPlanRoomIndex(const NkPlanLevel &n, const NkString &id);

		/**
		 * @fn NkPlanShapeIndex
		 * @brief Cherche une forme par son identifiant dans un niveau (version 3 du format).
		 * @param n  Le niveau.
		 * @param id L'identifiant de la forme.
		 * @return Son indice dans n.shapes, ou -1 si elle n'y est pas.
		 */
		nk_int32 NkPlanShapeIndex(const NkPlanLevel &n, const NkString &id);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANDOCUMENT_H__
