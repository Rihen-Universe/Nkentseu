// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanMaquette.h — la maquette 3D d'un plan : les murs déduits extrudés (les murs EXTÉRIEURS sur toute la
// hauteur d'étage, au travers de la tranche des dalles : la façade est d'un seul plan ; les cloisons sous la dalle),
// les portes et les fenêtres percées, une dalle de sol sous chaque pièce (moins les murs extérieurs du dessous), un
// TOIT sur chaque pièce fermée qui n'a rien au-dessus (23/12 ; première version : murs tous sous la dalle, plafond au
// dernier niveau seulement). Tout est fait de boîtes alignées sur les axes, DISJOINTES : le volume du maillage est la
// somme des boîtes, et chaque boîte est un maillage fermé (12 triangles tournés vers l'extérieur). Les matières
// (murs, murets, sols par usage, toits) sont décrites dans un .mtl à côté du .obj (NkPlanMaquetteMtl).
//
// Unités : la DEMI-unité (0,05 mm), comme les coordonnées doublées des murs déduits. x, y : ceux du plan ; z : la
// verticale absolue. L'export OBJ (lu par NKCraft : NkRenduRealiste::LireObj, --masses-obj) écrit des mètres, Y vers
// le haut : X = x, Y = z, Z = -y (une rotation : l'orientation des faces est gardée).
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		static constexpr nk_int64 NK_PLAN_DALLE = 2000;		///< épaisseur des dalles : 0,20 m (en unités de 0,1 mm)
		static constexpr nk_int64 NK_PLAN_PORTE_HAUTEUR = 21000; ///< hauteur des portes : 2,10 m (le format ne la dit pas)
		static constexpr nk_int64 NK_PLAN_MURET_HAUTEUR = 10000; ///< hauteur d'un muret : 1,00 m

		/// (23/12) NK_MENUISERIE : le cadre d'une fenêtre ou d'une porte, le vantail plein d'une porte extérieure ;
		/// NK_VITRAGE : le verre d'une fenêtre ou d'une porte vitrée (baie, coulissante), au milieu de l'épaisseur du mur.
		/// (23/12, soir, version 3) NK_MARCHE : une marche d'escalier (droit ou tournant) ; NK_TOITURE : un toit en pente ou
		/// une coupole ; NK_COLONNE : une colonne ou le noyau d'un escalier tournant.
		enum class NkPlanGenreBoite { NK_MUR, NK_MURET, NK_AUTOUR_OUVERTURE, NK_SOL, NK_PLAFOND, NK_MENUISERIE, NK_VITRAGE, NK_MARCHE, NK_TOITURE, NK_COLONNE };

		static constexpr nk_int64 NK_PLAN_CADRE = 500;		///< la largeur d'un montant de cadre : 0,05 m
		static constexpr nk_int64 NK_PLAN_CADRE_PROFONDEUR = 700; ///< sa profondeur : 0,07 m
		static constexpr nk_int64 NK_PLAN_VERRE = 200;		///< l'épaisseur d'un vitrage : 0,02 m
		static constexpr nk_int64 NK_PLAN_VANTAIL = 400;		///< l'épaisseur d'un vantail plein : 0,04 m
		// (FORMES-2) les garde-corps des pièces ouvertes en hauteur, les acrotères des toits plats
		static constexpr nk_int64 NK_PLAN_GARDE_CORPS_HAUTEUR = 10000;	 ///< un garde-corps : 1,00 m au-dessus du sol fini
		static constexpr nk_int64 NK_PLAN_GARDE_CORPS_EPAISSEUR = 500;	 ///< son épaisseur : 0,05 m
		static constexpr nk_int64 NK_PLAN_GARDE_CORPS_CHUTE = 10000;	 ///< posé quand le sol est à 1 m au moins au-dessus du terrain
		static constexpr nk_int64 NK_PLAN_ACROTERE_HAUTEUR = 5000;		 ///< un acrotère : 0,50 m au-dessus du haut des murs

		struct NkPlanBoite {
			nk_int64 x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0; ///< en demi-unités (0,05 mm)
			NkPlanGenreBoite genre = NkPlanGenreBoite::NK_MUR;
			nk_int32 objet = 0;	 ///< l'objet OBJ auquel elle appartient
			nk_int32 niveau = 0; ///< le rang du niveau dans tout le document (bâtiment après bâtiment)
		};

		/// (version 3) Un sommet de solide, en demi-unités.
		struct NkPlanSommet3 {
			nk_int64 x = 0, y = 0, z = 0;
		};

		/// (version 3) Un SOLIDE CONVEXE : ses sommets et ses faces planes, rangées à la suite dans « faces » (le nombre
		/// de sommets de la face, puis leurs indices, dans le sens trigonométrique vu du dehors). Les formes courbes en
		/// sont faites : un segment de mur courbe, une marche, une cellule de coupole, un toit. Chacun est fermé ; deux
		/// solides d'une même forme ne se chevauchent pas (le volume d'une forme est la somme des leurs).
		struct NkPlanSolide {
			NkVector<NkPlanSommet3> sommets;
			NkVector<nk_int32> faces;
			NkPlanGenreBoite genre = NkPlanGenreBoite::NK_MUR;
			nk_int32 objet = 0;
			nk_int32 niveau = 0;
		};

		struct NkPlanMaquette {
			NkVector<NkString> objets;	 ///< le nom de chaque objet (« <bâtiment>_<niveau>_murs », « ..._sol_<pièce> »...)
			NkVector<NkString> matieres; ///< sa matière (usemtl) : enduit, sol, dalle
			NkVector<NkPlanBoite> boites;
			nk_int32 ouvertures = 0;			///< les portes et fenêtres effectivement percées dans un mur
			nk_int32 vitrages = 0;				///< celles qui ont reçu un verre (fenêtres, baies, coulissantes)
			NkVector<NkString> sansMur;			///< celles qui ne tombent sur aucun mur (rien à percer), « niveau/nom »
			NkVector<NkPlanSolide> solides;		///< (version 3) les formes et les marches tournantes
			nk_int32 ouverturesCourbes = 0;		///< (version 3) les ouvertures percées dans un mur courbe
		};

		/// Construit la maquette de tout le document.
		void NkPlanMaquetteConstruire(const NkPlanDocument &doc, NkPlanMaquette &m);

		/// Le texte OBJ de la maquette (mètres, Y vers le haut) ; « mtllib » : le nom du .mtl à citer (nul : aucun).
		NkString NkPlanMaquetteObj(const NkPlanDocument &doc, const NkPlanMaquette &m, const char *mtllib = nullptr);

		/// Le .mtl des matières que la maquette emploie (Kd, Pr), à écrire à côté du .obj sous le même nom.
		NkString NkPlanMaquetteMtl(const NkPlanMaquette &m);

		/// Une page HTML : une vue axonométrique ombrée et filaire par niveau (sans les plafonds), pour la regarder.
		NkString NkPlanMaquetteVues(const NkPlanDocument &doc, const NkPlanMaquette &m);

	} // namespace plan
} // namespace nkentseu
