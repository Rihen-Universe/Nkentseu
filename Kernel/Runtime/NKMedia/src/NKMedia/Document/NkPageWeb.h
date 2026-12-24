// =============================================================================
// AUTEUR : Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkPageWeb.h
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
		 * @brief Dit si un bloc de texte a l'allure d'un paragraphe d'article.
		 * @param b Le bloc, espaces déjà resserrés.
		 * @param longueurMini Longueur minimale, en octets.
		 * @return Vrai si le bloc atteint longueurMini, contient au moins un « . », « ! » ou « ? », et compte moins
		 *         d'un « | » pour 40 octets (signe d'une barre de navigation) ; faux sinon.
		 */
		inline bool BlocDArticle(const NkString &b, nk_size longueurMini) {
			if (b.Size() < longueurMini)
				return false;
			// Une phrase se termine. Un lien de menu, non.
			bool ponctue = false;
			for (nk_size i = 0; i < b.Size(); ++i) {
				const char c = b.Data()[i];
				if (c == '.' || c == '!' || c == '?') {
					ponctue = true;
					break;
				}
			}
			if (!ponctue)
				return false;
			// Une accumulation de « | » ou de « · » trahit une barre de navigation
			// qui aurait échappé au filtrage des balises.
			nk_size separateurs = 0;
			for (nk_size i = 0; i < b.Size(); ++i)
				if (b.Data()[i] == '|')
					++separateurs;
			return separateurs * 40 < b.Size();
		}

		/**
		 * @brief Rend le texte de l'article d'une page HTML, un paragraphe par bloc, séparés par une ligne vide.
		 * @param html Le code HTML de la page ; il passe d'abord par XhtmlVersTexte.
		 * @param gardes Reçoit le nombre de blocs gardés (remis à 0 à l'entrée).
		 * @param jetes Reçoit le nombre de blocs jetés, blocs vides compris (remis à 0 à l'entrée) : un tri qui ne dit
		 *        pas ce qu'il a jeté ne se vérifie pas.
		 * @param longueurMini Longueur minimale d'un bloc gardé, en octets (voir BlocDArticle).
		 * @return Le texte gardé ; vide si aucun bloc ne passe le tri.
		 */
		inline NkString PageWebVersTexte(const NkString &html, int64 &gardes, int64 &jetes,
										 nk_size longueurMini = 180) {
			gardes = 0;
			jetes = 0;
			const NkString brut = XhtmlVersTexte(html);

			NkString out;
			out.Reserve(brut.Size() / 2);
			nk_size i = 0;
			while (i < brut.Size()) {
				nk_size fin = brut.Find("\n\n", i);
				if (fin == NkString::npos)
					fin = brut.Size();
				NkString bloc = brut.SubStr(i, fin - i);
				i = (fin >= brut.Size()) ? brut.Size() : fin + 2;

				// Espaces en trop : le HTML en sème partout.
				NkString net;
				net.Reserve(bloc.Size());
				bool blanc = true;
				for (nk_size k = 0; k < bloc.Size(); ++k) {
					const char c = (bloc.Data()[k] == '\n' || bloc.Data()[k] == '\t') ? ' ' : bloc.Data()[k];
					if (c == ' ') {
						if (!blanc)
							net.Append(' ');
						blanc = true;
					} else {
						net.Append(c);
						blanc = false;
					}
				}
				while (net.Size() > 0 && net.Data()[net.Size() - 1] == ' ')
					net = net.SubStr(0, net.Size() - 1);

				if (!BlocDArticle(net, longueurMini)) {
					++jetes;
					continue;
				}
				out.Append(net);
				out.Append("\n\n", 2);
				++gardes;
			}
			return out;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_PAGEWEB_H
