// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanElevations.h — LES FAÇADES ET LES COUPES d'un bâtiment (23/12/2026, lot 5 ; ordre de Rodolf :
// NKPLAN_PLANS_PARAMETRIQUES.md § 7 bis, point 5). Deux feuilles A3 par bâtiment, à la charte des plans, qui
// suivent les niveaux dans le dossier (NkPlanHtmlDossier) :
//   - LES QUATRE FAÇADES, vues de face (projection orthogonale), à une échelle commune : la maquette 3D
//     (NkPlanMaquette.h) projetée boîte par boîte, de la plus lointaine à la plus proche, si bien que ce qui est
//     devant cache ce qui est derrière ; les fenêtres et les portes avec leur verre, leur cadre et leur vantail ;
//     le sol fini (0,00), la terre, les niveaux enterrés en tirets, et à gauche la cote de chaque niveau et du
//     sommet ;
//   - LES DEUX COUPES : A (le plan x = constante, vue vers -x) et B (le plan y = constante, vue vers +y), par
//     l'escalier s'il y en a un, sinon par le milieu, jamais sur une face de mur. Ce que le plan coupe est noirci
//     (murs, dalles), ce qui est au-delà est vu en élévation, les pièces coupées sont teintées par usage et
//     nommées, l'escalier est dessiné marche par marche quand il monte dans le plan de la coupe.
// Les hauteurs viennent de la maquette, donc du plan : une façade ne suppose jamais une hauteur d'étage.
// Chaque valeur dessinée porte sa valeur exacte en attribut (data-hauteur, data-sommet, data-ouverture avec
// data-u0/u1/z0/z1 et data-cachee, data-piece) : le banc relit la feuille et la compare au plan et à l'OBJ.
// Les côtés s'appellent par l'axe d'où l'on regarde (-y, +y, +x, -x) ; le nom (sud, nord, est, ouest) suit le
// nord du terrain, arrondi au quart de tour.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanMaquette.h"

namespace nkentseu {
	namespace plan {

		/// La feuille des quatre façades du bâtiment « batiment » (page « numero » sur « total »).
		NkString NkPlanSvgFacades(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size batiment, nk_int32 numero,
								  nk_int32 total);

		/// La feuille des deux coupes du bâtiment « batiment ».
		NkString NkPlanSvgCoupes(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size batiment, nk_int32 numero,
								 nk_int32 total);

		/// Les plans des coupes que NkPlanSvgCoupes choisit (unités de 0,1 mm) : x de la coupe A, y de la coupe B.
		void NkPlanPlansDeCoupe(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size batiment, nk_int64 &xA,
								nk_int64 &yB);

	} // namespace plan
} // namespace nkentseu
