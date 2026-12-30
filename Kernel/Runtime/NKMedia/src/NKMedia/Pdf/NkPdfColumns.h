/**
 * @file NkPdfColumns.h
 * @brief Détection géométrique des colonnes d'une page PDF, sans arbre de structure.
 * @ingroup MediaModule
 * @note L'ordre de lecture d'un document à deux colonnes est le pire défaut d'une extraction : l'assemblage visuel
 *       entrelace les colonnes et le résultat reste plausible ; pour un système qui cite ses sources, une citation
 *       crédible et inexacte est l'échec le plus dangereux. /StructTreeRoot résout le problème quand il existe (55 %
 *       du corpus) ; la géométrie, elle, est toujours là (TextItems porte les positions). Une page à deux colonnes se
 *       reconnaît à sa gouttière : une bande verticale presque vide sur la majeure partie de la hauteur (un titre ou
 *       une figure pleine largeur peut la traverser). Le détecteur sert d'abord à mesurer combien de documents du
 *       fonds sont à colonnes, puis à les corriger.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFCOLUMNS_H__
#define __NKENTSEU_NKMEDIA_NKPDFCOLUMNS_H__

#include "NKMedia/Pdf/NkPdf.h"
#include "NKMedia/Pdf/NkPdfRender.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfPageColumns
			 * @brief Ce qu'une page révèle de sa mise en page : colonnes ou non, milieu et largeur de la gouttière, en
			 *        pixels du canevas (pour séparer ensuite le texte en colonnes).
			 * @ingroup MediaModule
			 */
			struct NkPdfPageColumns {
					bool multiColumn = false; ///< Vrai si la page a plusieurs colonnes.
					/// @brief Abscisse du milieu de la gouttiere, en pixels du canevas.
					/// Sert ensuite a SEPARER le texte en colonnes.
					float32 gutterX = 0.f;
					float32 gutterWidth = 0.f; ///< Largeur de la gouttière entre colonnes.
			};

			/**
			 * @struct NkPdfDocColumns
			 * @brief Le verdict pour un document entier : pages jugées, pages à colonnes, verdict global et hauteur de
			 *        caractère médiane.
			 * @ingroup MediaModule
			 */
			struct NkPdfDocColumns {
					int32 pagesAnalyzed = 0; ///< pages portant assez de texte pour juger
					int32 multiColumnPages = 0; ///< Nombre de pages à plusieurs colonnes.
					bool multiColumn = false;	///< verdict global (voir le seuil)
					float32 medianHeight = 0.f; ///< hauteur de caractere mediane, unite de reference
			};

			// Analyse UNE page. `items` vient de `NkPdfRenderer::TextItems()`.
			//
			// Les seuils sont exprimes en multiples de la HAUTEUR DE CARACTERE
			// mediane, jamais en points absolus : un document A4 a 72 ppp et le
			// meme a 300 ppp doivent donner le meme verdict. Une mesure absolue
			// ferait dependre le resultat de la resolution de rendu : exactement
			// le genre de seuil qui marche sur le corpus de test et nulle part
			// ailleurs.
			/**
			 * @fn NkPdfAnalyzePageColumns
			 * @brief Analyse une page : cherche la plus large bande verticale contiguë couverte de texte sur 15 % de la
			 *        hauteur au plus, hors du dixième de chaque bord.
			 * @param items Les morceaux de texte de la page, rendus par NkPdfRenderer::TextItems().
			 * @return Le verdict de la page : sans colonnes s'il y a moins de 100 morceaux, si aucune bande vide n'est
			 *         trouvée, ou si la bande est plus étroite que 1,5 hauteur de caractère médiane.
			 * @note Les seuils sont en hauteurs de caractère médianes, jamais en points : un A4 à 72 ppp et à 300 ppp
			 *       doivent donner le même verdict.
			 */
			NkPdfPageColumns NkPdfAnalyzePageColumns(const NkVector<NkPdfRenderer::TextItem> &items);

			/// @brief Part des pages multi-colonnes au-dela de laquelle le DOCUMENT est
			/// declare multi-colonnes. 30 % : un article scientifique a deux
			/// colonnes le reste sur presque toutes ses pages, tandis qu'un livre
			/// a une colonne peut porter une ou deux pages d'index ou de tableau
			/// qui ressemblent a des colonnes. Le seuil separe les deux sans
			/// exiger l'unanimite, qu'une seule page de garde suffirait a briser.
			static const double kNkPdfColumnPagesThreshold = 0.30;

			/**
			 * @fn NkPdfDetectColumns
			 * @brief Analyse un document entier : rend chaque page à 72 ppp et la juge par NkPdfAnalyzePageColumns.
			 * @param doc Le document, déjà ouvert.
			 * @return Le verdict ; une page qui ne se rend pas ou porte moins de 100 morceaux de texte ne compte pas.
			 *         Le document est à colonnes si au moins kNkPdfColumnPagesThreshold (30 %) des pages jugées le
			 * sont.
			 */
			NkPdfDocColumns NkPdfDetectColumns(NkPdfDoc &doc);

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFCOLUMNS_H__
