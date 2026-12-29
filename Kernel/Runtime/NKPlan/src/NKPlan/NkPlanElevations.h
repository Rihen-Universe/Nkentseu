// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPlanElevations.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les façades et les coupes d'un bâtiment : deux feuilles A3 tirées de la maquette 3D, donc du plan (une
 * façade ne suppose jamais une hauteur d'étage).
 * @note Ce que montre chaque feuille, et les attributs relus par le banc : Docs/reference/fr/NKPlan/NkPlanElevations.md
 */
#pragma once

#ifndef __NKENTSEU_NKPLAN_NKPLANELEVATIONS_H__
#define __NKENTSEU_NKPLAN_NKPLANELEVATIONS_H__

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanModel.h"

namespace nkentseu {
	namespace plan {

		/**
		 * @fn NkPlanSvgFacades
		 * @brief La feuille SVG des quatre façades d'un bâtiment, vues de face à une échelle commune : ce qui est
		 * devant cache ce qui est derrière.
		 * @param doc      Le plan.
		 * @param m        Sa maquette, construite par NkPlanBuildModel sur le même plan.
		 * @param building L'indice du bâtiment dans doc.buildings.
		 * @param number   Le numéro de la page dans le dossier (cartouche).
		 * @param total    Le nombre de pages du dossier (cartouche).
		 * @return Le document SVG complet (A3 paysage, cadre et cartouche compris).
		 */
		NkString NkPlanSvgFacades(const NkPlanDocument &doc, const NkPlanModel &m, nk_size building, nk_int32 number,
								  nk_int32 total);

		/**
		 * @fn NkPlanSvgSections
		 * @brief La feuille SVG des deux coupes d'un bâtiment : A (plan x constant, vue vers -x) et B (plan y constant,
		 * vue vers +y). Ce que le plan coupe est noirci, ce qui est au-delà est vu en élévation.
		 * @param doc      Le plan.
		 * @param m        Sa maquette, construite par NkPlanBuildModel sur le même plan.
		 * @param building L'indice du bâtiment dans doc.buildings.
		 * @param number   Le numéro de la page dans le dossier (cartouche).
		 * @param total    Le nombre de pages du dossier (cartouche).
		 * @return Le document SVG complet (A3 paysage, cadre et cartouche compris).
		 */
		NkString NkPlanSvgSections(const NkPlanDocument &doc, const NkPlanModel &m, nk_size building, nk_int32 number,
								   nk_int32 total);

		/**
		 * @fn NkPlanSectionPlanes
		 * @brief Les plans des coupes que NkPlanSvgSections choisit : par l'escalier s'il y en a un, sinon par le
		 * milieu, jamais sur une face de mur.
		 * @param doc      Le plan.
		 * @param m        Sa maquette, construite par NkPlanBuildModel sur le même plan.
		 * @param building L'indice du bâtiment dans doc.buildings.
		 * @param xA       Reçoit le x du plan de la coupe A, en unités du plan (NK_PLAN_UNITS_PER_METER par mètre).
		 * @param yB       Reçoit le y du plan de la coupe B, dans la même unité.
		 */
		void NkPlanSectionPlanes(const NkPlanDocument &doc, const NkPlanModel &m, nk_size building, nk_int64 &xA,
								 nk_int64 &yB);

	} // namespace plan
} // namespace nkentseu

#endif // __NKENTSEU_NKPLAN_NKPLANELEVATIONS_H__
