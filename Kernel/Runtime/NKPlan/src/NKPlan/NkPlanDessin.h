// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanDessin.h — LE DESSIN 2D D'UN PLAN : une feuille A3 SVG par niveau, et le dossier HTML qui les
// assemble pour l'impression en PDF (Chrome sans fenêtre, voir banc/dessin_pdf.sh). Sans std, sans flottant.
//
// Chaque feuille montre, à l'échelle choisie pour que le niveau tienne (1:50 à 1:1000) :
//   - les pièces COLORÉES PAR USAGE (chambre, séjour, pièce d'eau...), avec un motif de sol (lames, carreaux) ;
//   - les murs déduits (extérieurs, cloisons, murets), coupés aux ouvertures ;
//   - les portes et leur battant (le quart de cercle vers la pièce « vers »), les doubles, les coulissantes, les baies ;
//   - les fenêtres ;
//   - les cotes : les chaînes de cotes automatiques (bords des pièces) et les cotes écrites dans le plan ;
//   - les étiquettes : le nom de la pièce et sa SURFACE NETTE (murs déduits), recalculée ici ;
//   - la légende des usages, le tableau des surfaces, le nord, l'échelle et le cartouche à la charte Rihen.
// Les surfaces écrites portent leur valeur exacte en attribut (data-piece, data-niveau, data-surface, comme le
// prototype Python) : le banc relit la feuille et compare chaque surface écrite à la surface calculée.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"

namespace nkentseu {
	namespace plan {

		/// La feuille SVG d'un niveau (page « numero » sur « total »).
		NkString NkPlanSvgNiveau(const NkPlanDocument &doc, nk_size batiment, nk_size niveau, nk_int32 numero, nk_int32 total);
		/// (FORMES-2) La même feuille, qui porte aussi les traits des coupes A (x = xA) et B (y = yB), en demi-unités (les
		/// plans de NkPlanPlansDeCoupe) quand « traits » est vrai. NkPlanSvgNiveau : sans traits.
		NkString NkPlanSvgNiveauCoupes(const NkPlanDocument &doc, nk_size batiment, nk_size niveau, nk_int32 numero, nk_int32 total, bool traits,
									   nk_int64 xA, nk_int64 yB);
		/// (FORMES-2) LE PLAN DE MASSE (si le plan a un terrain) : le terrain, la rue au sud, l'emprise au sol de chaque
		/// bâtiment, ses reculs aux quatre limites et le coefficient d'emprise au sol.
		NkString NkPlanSvgMasse(const NkPlanDocument &doc, nk_int32 numero, nk_int32 total);

		/// Le dossier : toutes les feuilles (un niveau par page, puis, pour chaque bâtiment, ses quatre façades et ses
		/// deux coupes : NkPlanElevations.h), dans une page HTML prête à imprimer en A3 paysage.
		NkString NkPlanHtmlDossier(const NkPlanDocument &doc);

		/// L'échelle choisie pour un niveau (le dénominateur : 100 pour 1:100).
		nk_int64 NkPlanEchelleNiveau(const NkPlanNiveau &n);

		/// Un meuble ou un appareil de la table des usages (dimensions en unités de 0,1 mm).
		struct NkPlanMeuble {
			const char *nom = "";
			nk_int64 largeur = 0, profondeur = 0;
		};

		/// La table des usages : les meubles d'une pièce, d'après son type et, pour une pièce d'eau, son nom
		/// (buanderie : lave-linge et évier, jamais de douche ; WC ; bain ; douche). Rend leur nombre (au plus `max`).
		int NkPlanMeublesDe(const NkPlanPiece &q, NkPlanMeuble *sortie, int max);

	} // namespace plan
} // namespace nkentseu
