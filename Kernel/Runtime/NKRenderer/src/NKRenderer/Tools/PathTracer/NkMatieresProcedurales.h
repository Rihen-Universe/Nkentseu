#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMATIERESPROCEDURALES_H__
#define __NKENTSEU_NKRENDERER_NKMATIERESPROCEDURALES_H__
/**
 * @file NkMatieresProcedurales.h
 * @brief Les matières physiques calculées par notre code (enduit, pierre, bois, carrelage), sans aucune image
 *        téléchargée.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES MATIERES PHYSIQUES GENEREES PAR NOTRE CODE (09/11/2026)
// =============================================================================
//  Rodolf (09/11) : « je veux les rendus realistes ». Une matiere reelle n'est pas
//  un aplat : l'enduit a son grain, la pierre ses joints, le bois son fil et ses
//  lames, le carrelage ses joints et son poli. Ces cartes sont CALCULEES ici, sans
//  aucune image telechargee : bruit de valeurs periodique (donc la texture se
//  repete sans couture), bruit fractal (fbm, somme d'octaves) et bruit cellulaire
//  (Worley 1996 : distance au germe le plus proche, F1, et au second, F2).
//
//  Trois cartes par matiere, au standard glTF que lit le nuanceur PBR :
//    - COULEUR (sRGB) : une MODULATION autour de la teinte de la piece (la teinte
//      de sommet multiplie la carte dans le nuanceur : `albSample *= vColor`), sauf
//      l'herbe du sol qui porte sa propre couleur ;
//    - NORMALE (lineaire, convention OpenGL : +y = sens des v croissants), tiree
//      d'un champ de hauteur par differences centrees ;
//    - ORM (lineaire) : r = occlusion de cavite, g = RUGOSITE, b = METAL. Le
//      materiau porte rugosite = 1 et metal = 1 : la carte dit la valeur vraie
//      (le nuanceur multiplie : `rog = orm.g * uObj.roughness`).
//  Chaque classe dit sa TAILLE DE TUILE en metres : les UV des pieces sont posees
//  en metres par le chargeur (NkRealisticRender.cpp), divises par cette taille.
//
//  Parametres ecrits (pas devines) : table `NkMatiereDe`. Les valeurs de rugosite
//  suivent les ordres de grandeur publies pour le PBR metal/rugosite (enduit et
//  beton 0,8 a 0,9 ; bois huile 0,5 a 0,6 ; carrelage emaille 0,2 a 0,3 ; metal
//  brosse 0,3 a 0,4 ; verre 0,02).
// =============================================================================

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Les classes de matières calculées : chacune a son générateur de cartes et ses réglages.
		 */
		enum NkMaterialClass : int32 {
			NK_MaterialClass_Plaster = 0, ///< murs blancs, plafonds : grain fin d'enduit
			NK_MaterialClass_Concrete,	  ///< marches, dalles, poteaux : pores et nuances
			NK_MaterialClass_Stone,		  ///< parements : moellons irreguliers et joints
			NK_MaterialClass_Wood,		  ///< bardage, menuiserie : fil, cernes, lames
			NK_MaterialClass_Tiles,		  ///< sols interieurs : carreaux de 60 cm, joints de 4 mm
			NK_MaterialClass_Metal,		  ///< chassis, garde-corps : metal brosse
			NK_MaterialClass_Foliage,	  ///< plantes : feuilles en cellules
			NK_MaterialClass_Grass,		  ///< le terrain : herbe et terre (couleur propre)
			NK_MaterialClass_Ceramic,	  ///< sanitaires, faiences : poli
			NK_MaterialClass_Leather,	  ///< assises : grain fin
			NK_MaterialClass_Paint,		  ///< teintes sombres ou colorees non classees
			NK_MaterialClass_Glass,		  ///< vitrages : pas de carte, transmission par l'opacite
			NK_MaterialClass_Emissive,	  ///< bandeaux, spots, ecrans : pas de carte
			// (10/11/2026, pour le film de l'archviz) les etoffes et les placages
			NK_MaterialClass_Fabric, ///< lin, chenille, bouclette, plaid : une TRAME (fils de chaine et de trame,
									 ///< flammes du lin)
			NK_MaterialClass_Velvet, ///< velours : poil fin, moire d'ecrasement ; le lustre fait le reste
			NK_MaterialClass_Veneer, ///< grands panneaux : fil continu sur 2,4 m, lies assortis en livre, sans lames ni
									 ///< damier
			NK_MaterialClass_Count
		};

		/**
		 * @brief Les réglages d'une classe de matière : nom, taille de tuile, rugosité, métal, relief, et si
		 *        elle a des cartes.
		 */
		struct NkProcMaterialParams {
				const char *name;
				float32 tileM;	  ///< taille de la tuile en metres (UV = metres / tuileM)
				float32 rugosite; ///< rugosite moyenne (0 miroir, 1 mat)
				float32 metal;	  ///< 0 dielectrique, 1 metal
				float32 relief;	  ///< intensite de la carte normale (0..2)
				bool cartes;	  ///< false : verre, emissif (valeurs numeriques seules)
				bool ownColor;	  ///< true : la carte porte la couleur (herbe), la teinte est blanche
		};

		/**
		 * @brief La table des classes.
		 * @param classe La classe (une classe hors table rend l'enduit).
		 * @return Les réglages de la classe.
		 */
		const NkProcMaterialParams &NkMatiereDe(int32 classe);

		/**
		 * @brief Genere (ou retrouve) les trois cartes d'une classe : `<nom>_couleur_v<version>.png`,
		 *        `_normale_`, `_orm_`.
		 * @param classe La classe.
		 * @param folder Le dossier des cartes.
		 * @param size Le côté des cartes, en pixels (puissance de 2 conseillee).
		 * @param linearMean3 Reçoit la moyenne LINEAIRE de la carte de couleur (r, g, b) : le chargeur divise
		 *        la teinte par elle pour que la piece garde sa teinte moyenne.
		 * @return Faux si une ecriture echoue.
		 */
		bool NkMaterialGenerate(int32 classe, const char *folder, int32 size, float32 *linearMean3);

		/**
		 * @brief Le chemin d'une carte d'une classe (apres NkMaterialGenerate).
		 * @param classe La classe.
		 * @param folder Le dossier des cartes.
		 * @param channel 0 couleur, 1 normale, 2 orm.
		 * @param out Reçoit le chemin.
		 * @param cap La capacité de `out`, en octets.
		 */
		void NkMaterialPath(int32 classe, const char *folder, int32 channel, char *out, int32 cap);

		/**
		 * @brief BANC de justesse des generateurs (sans GPU).
		 *
		 * Periodicite (le bord gauche prolonge le bord droit), bornes, moyenne et ecart-type par classe. Le
		 * compte rendu est ecrit sur la sortie.
		 * @param mutation La contre-epreuve : bruit NON periodique, que le banc doit voir.
		 * @return Le nombre d'echecs.
		 */
		int32 NkMatieresBanc(bool mutation);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMATIERESPROCEDURALES_H__
