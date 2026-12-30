// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la
// racine du dépôt
// =============================================================================

/**
 * @file NkWebPage.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Extraction de l'article d'une page web : le texte est trié, les menus et bandeaux sont jetés.
 * @ingroup MediaModule
 * @note Le problème n'est pas de lire le HTML (c'est fait pour l'EPUB), c'est de trier : une page est faite à 80 %
 *       de ce qui n'est pas l'article (menus, cookies, pied de page, « articles similaires », mentions légales), qui
 *       pollueraient la bibliothèque. Un élément de navigation est court et sans ponctuation de phrase ; un paragraphe
 *       est long et ponctué. La règle est grossière et suffit : elle perd des légendes et des titres, jamais le corps
 *       du texte. Elle ne distingue ni un commentaire de lecteur ni un texte douteux : la page engage qui la dépose.
 *       Une page change et disparaît : son adresse et la date du prélèvement vont au catalogue, chez l'appelant.
 */

#ifndef NK_MEDIA_PAGEWEB_H
#define NK_MEDIA_PAGEWEB_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKMedia/Document/NkEpub.h"

namespace nkentseu {
	namespace media {

		/**
		 * @fn ArticleBlock
		 * @brief Dit si un bloc de texte a l'allure d'un paragraphe d'article.
		 * @param b Le bloc, espaces déjà resserrés.
		 * @param minLength Longueur minimale, en octets.
		 * @return Vrai si le bloc atteint minLength, contient au moins un « . », « ! » ou « ? », et compte moins
		 *         d'un « | » pour 40 octets (signe d'une barre de navigation) ; faux sinon.
		 */
		inline bool ArticleBlock(const NkString &b, nk_size minLength) {
			if (b.Size() < minLength)
				return false;
			// Une phrase se termine. Un lien de menu, non.
			bool punctuated = false;
			for (nk_size i = 0; i < b.Size(); ++i) {
				const char c = b.Data()[i];
				if (c == '.' || c == '!' || c == '?') {
					punctuated = true;
					break;
				}
			}
			if (!punctuated)
				return false;
			// Une accumulation de « | » ou de « · » trahit une barre de navigation
			// qui aurait échappé au filtrage des balises.
			nk_size separators = 0;
			for (nk_size i = 0; i < b.Size(); ++i)
				if (b.Data()[i] == '|')
					++separators;
			return separators * 40 < b.Size();
		}

		/**
		 * @fn WebPageToText
		 * @brief Rend le texte de l'article d'une page HTML, un paragraphe par bloc, séparés par une ligne vide.
		 * @param html Le code HTML de la page ; il passe d'abord par XhtmlToText.
		 * @param kept Reçoit le nombre de blocs gardés (remis à 0 à l'entrée).
		 * @param dropped Reçoit le nombre de blocs jetés, blocs vides compris (remis à 0 à l'entrée) : un tri qui ne
		 * dit pas ce qu'il a jeté ne se vérifie pas.
		 * @param minLength Longueur minimale d'un bloc gardé, en octets (voir ArticleBlock).
		 * @return Le texte gardé ; vide si aucun bloc ne passe le tri.
		 */
		inline NkString WebPageToText(const NkString &html, int64 &kept, int64 &dropped, nk_size minLength = 180) {
			kept = 0;
			dropped = 0;
			const NkString raw = XhtmlToText(html);

			NkString out;
			out.Reserve(raw.Size() / 2);
			nk_size i = 0;
			while (i < raw.Size()) {
				nk_size end = raw.Find("\n\n", i);
				if (end == NkString::npos)
					end = raw.Size();
				NkString block = raw.SubStr(i, end - i);
				i = (end >= raw.Size()) ? raw.Size() : end + 2;

				// Espaces en trop : le HTML en sème partout.
				NkString net;
				net.Reserve(block.Size());
				bool blank = true;
				for (nk_size k = 0; k < block.Size(); ++k) {
					const char c = (block.Data()[k] == '\n' || block.Data()[k] == '\t') ? ' ' : block.Data()[k];
					if (c == ' ') {
						if (!blank)
							net.Append(' ');
						blank = true;
					} else {
						net.Append(c);
						blank = false;
					}
				}
				while (net.Size() > 0 && net.Data()[net.Size() - 1] == ' ')
					net = net.SubStr(0, net.Size() - 1);

				if (!ArticleBlock(net, minLength)) {
					++dropped;
					continue;
				}
				out.Append(net);
				out.Append("\n\n", 2);
				++kept;
			}
			return out;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_PAGEWEB_H
