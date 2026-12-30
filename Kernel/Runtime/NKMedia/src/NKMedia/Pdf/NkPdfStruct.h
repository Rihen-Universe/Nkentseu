// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPdfStruct.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Ordre de lecture logique d'un PDF, par son arbre de structure (/StructTreeRoot).
 * @ingroup MediaModule
 * @note NkPdfRenderer::TextItems() rend le texte dans l'ordre visuel (celui de la peinture, regroupé par ligne), qui
 *       entrelace les colonnes d'un document à deux colonnes : les phrases restent plausibles et sont fausses, le pire
 *       échec pour un système qui cite ses sources. L'arbre porte l'ordre voulu par l'auteur et se relie au texte par
 *       les MCID (champ mcid de TextItem, rempli par BDC et EMC). Mesure du 13/08/2026 sur 258 PDF : l'arbre existe
 *       dans 140 documents (55 %). Quand il manque, l'appelant garde l'ordre visuel : un repli silencieux et voulu.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFSTRUCT_H__
#define __NKENTSEU_NKMEDIA_NKPDFSTRUCT_H__

#include "NKMedia/Pdf/NkPdf.h"
#include "NKMedia/Pdf/NkPdfRender.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @struct NkPdfBlock
			 * @brief Un bloc de texte tel que la structure le découpe, et non tel que la page le dessine : type (/S),
			 *        profondeur dans l'arbre, page (-1 si indéterminée) et texte UTF-8.
			 * @ingroup MediaModule
			 */
			struct NkPdfBlock {
					// Type de structure : « P », « H1 ».. « H6 », « TD », « LI »,
					// « Figure », « Caption »... tel qu'ecrit dans /S. Chaine vide si
					// le noeud n'en declare pas.
					NkString type;
					int32 level = 0; // profondeur dans l'arbre (0 = racine)
					int32 page = -1; // index de page, ou -1 si indetermine
					NkString text;	 // UTF-8, assemble dans l'ordre de l'arbre
			};

			// Table (page, MCID) -> rang de lecture, construite UNE fois par
			// document.
			//
			// Pourquoi une table plutot qu'un parcours par page : l'arbre est global
			// au document. Le reparcourir pour chacune des 500 pages d'un livre
			// couterait 500 fois le meme travail ; on l'aplatit donc une seule fois
			// en rangs croissants.
			/**
			 * @class NkPdfStructIndex
			 * @brief La table (page, MCID) vers rang de lecture d'un document, construite une fois en aplatissant
			 *        l'arbre de structure.
			 * @ingroup MediaModule
			 * @note L'arbre est global au document : le reparcourir pour chacune des 500 pages d'un livre coûterait
			 *       500 fois le même travail.
			 */
			class NkPdfStructIndex {
				public:
					/**
					 * @fn Build
					 * @brief Construit l'index à partir de /StructTreeRoot et de son /K ; vide d'abord l'index
					 * précédent.
					 * @param doc Le document, déjà ouvert.
					 * @return Faux si le catalogue n'a pas de /StructTreeRoot, si la racine n'a pas de /K, ou si aucun
					 *         contenu marqué n'est trouvé : l'appelant garde alors l'ordre visuel. Vrai sinon.
					 */
					bool Build(const NkPdfDoc &doc);

					/**
					 * @fn IsValid
					 * @brief Dit si l'index contient au moins une entrée.
					 * @return Vrai après un Construire réussi.
					 */
					bool IsValid() const {
						return mEntries.Size() > 0;
					}

					/**
					 * @fn Rank
					 * @brief Le rang de lecture d'un contenu marqué.
					 * @param page Indice de la page, à partir de 0 ; une entrée sans page connue vaut pour toutes.
					 * @param mcid Le MCID du contenu.
					 * @return Le rang ; -1 si mcid est négatif ou inconnu de l'arbre. Ce n'est pas une erreur : le
					 * texte hors structure (en-têtes, folios) existe et doit être replacé sans être perdu.
					 */
					int32 Rank(int32 page, int32 mcid) const;

					/**
					 * @fn Type
					 * @brief Le type de structure (/S) d'un contenu marqué.
					 * @param page Indice de la page, à partir de 0.
					 * @param mcid Le MCID du contenu.
					 * @return Le type (« P », « H1 », « TD »...) ; vide si inconnu ou non déclaré.
					 */
					NkString Type(int32 page, int32 mcid) const;

					/**
					 * @fn Size
					 * @brief Le nombre d'entrées de l'index.
					 * @return Le nombre de contenus marqués relevés dans l'arbre.
					 */
					nk_size Size() const {
						return mEntries.Size();
					}

				private:
					struct Entry {
							int32 page = -1;
							int32 mcid = -1;
							int32 rank = 0;
							int32 level = 0;
							NkString type;
					};

					NkVector<Entry> mEntries;

					// Table « numero d'objet de page -> index de page », construite
					// une fois : l'arbre designe ses pages par reference (/Pg), pas
					// par numero d'ordre.
					NkVector<int32> mPageObjects;

					int32 IndexDePage(const NkPdfDoc &doc, const NkPdfVal &pg) const;
					void Walk(const NkPdfDoc &doc, const NkPdfVal &noeud, const NkString &inheritedType,
							  int32 pageHeritee, int32 niveau, NkVector<int32> &vus, int32 &rank);
			};

			// Part du texte d'un document qui n'est rattachee a AUCUN noeud de
			// l'arbre, entre 0 et 1. Rend -1 si le document n'a pas de texte.
			//
			// A QUOI CA SERT, ET POURQUOI C'EST OBLIGATOIRE. Declarer un
			// /StructTreeRoot ne veut pas dire que le balisage est exploitable :
			// mesure du 13/08/2026 sur les 140 documents balises du corpus —
			//   < 1 % hors structure : 91 documents      10-25 % : 5
			//   1-5 %                : 19                25-50 % : 5
			//   5-10 %               : 8                 >= 50 % : 12 (dont trois a 99,5 %, 100 %, 100 %)
			// Sur un document ou la moitie du texte n'a pas de MCID, appliquer
			// l'ordre logique DISLOQUE le document au lieu de le redresser : le
			// texte non rattache part en fin de page, et il perd au passage le tri
			// par ligne que l'assemblage visuel lui appliquait.
			//
			// ⚠️ Aucun invariant de conservation ne verrait ce degat : le
			// multiensemble des caracteres est identique, rien n'est perdu, tout
			// est DEPLACE. D'ou cette mesure explicite.
			// Le document n'est PAS const : rendre une page charge des objets a la
			// demande (l'arene se remplit paresseusement). Le forcer par un
			// const_cast masquerait ce fait a l'appelant.
			/**
			 * @fn NkPdfPartOutsideStructure
			 * @brief La part du texte d'un document qui n'est rattachée à aucun nœud de l'arbre ; chaque page est
			 * rendue à 72 ppp pour en relever le texte.
			 * @param doc Le document ; non constant parce que rendre une page charge des objets à la demande.
			 * @param index L'index construit pour ce document.
			 * @return Une part entre 0 et 1 ; -1 si l'index est vide ou si le document n'a pas de texte lisible.
			 * @note Mesure obligatoire : au-delà de kNkPdfOutsideStructureThreshold, l'ordre logique disloquerait le
			 *       document au lieu de le redresser, et aucun invariant de conservation ne le verrait (rien n'est
			 *       perdu, tout est déplacé).
			 */
			double NkPdfPartOutsideStructure(NkPdfDoc &doc, const NkPdfStructIndex &index);

			// Seuil au-dela duquel on GARDE l'ordre visuel. 10 % : sous ce seuil,
			// le texte non rattache est fait d'en-tetes et de folios (quelques mots
			// par page, dont le deplacement en fin de page ne coute rien) ; au-dela,
			// c'est du corps de texte, et le deplacer serait une dislocation. Le
			// chiffre suit la distribution ci-dessus : il laisse 118 documents sur
			// 140 en ordre logique (91 + 19 + 8) et met les 22 mal balises a
			// l'abri (5 + 5 + 12).
			//
			// ⚠️ NE PAS CONFONDRE LES DEUX POPULATIONS DE 118 : celle-ci est celle
			// des documents BALISES EXPLOITABLES ; l'autre, de meme taille par
			// coincidence, est celle des documents SANS /StructTreeRoot.
			static const double kNkPdfOutsideStructureThreshold = 0.10;

			// Assemble les items d'UNE page dans l'ordre de la structure.
			//
			// Les items dont le MCID est inconnu de l'arbre sont conserves et places
			// A LA FIN, jamais jetes : perdre du texte serait pire que le mal qu'on
			// soigne.
			/**
			 * @fn NkPdfAssemblerParStructure
			 * @brief Assemble les morceaux de texte d'une page en blocs, un par MCID, rangés dans l'ordre de la
			 * structure.
			 * @param index L'index du document.
			 * @param page Indice de la page, à partir de 0.
			 * @param items Les morceaux de la page, de NkPdfRenderer::TextItems() ; ceux d'un même MCID gardent leur
			 *        ordre de dessin.
			 * @param out Reçoit les blocs de la page, ajoutés à la suite (il n'est pas vidé). Les morceaux de MCID
			 *        inconnu sont gardés et placés à la fin, dans leur ordre visuel ; rien n'est ajouté si items est
			 * vide.
			 */
			void NkPdfAssemblerParStructure(const NkPdfStructIndex &index, int32 page,
											const NkVector<NkPdfRenderer::TextItem> &items, NkVector<NkPdfBlock> &out);

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFSTRUCT_H__
