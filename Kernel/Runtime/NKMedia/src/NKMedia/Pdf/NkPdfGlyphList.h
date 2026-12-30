// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkPdfGlyphList.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Nom de glyphe vers texte UTF-8, d'après l'Adobe Glyph List (AGL).
 * @ingroup MediaModule
 * @note Les polices Type 1 des PDF dvips et LaTeX sans /ToUnicode désignent leurs caractères par nom (/space, /alpha,
 *       /uni0041...), par /Differences ou par la table en clair de leur programme. L'AGL, donnée publiée par Adobe
 *       (BSD-3-Clause), dit ce que chaque nom représente ; la table est générée par script (voir NkPdfGlyphList.cpp),
 *       jamais retapée à la main.
 */

#pragma once

#ifndef __NKENTSEU_NKMEDIA_NKPDFGLYPHLIST_H__
#define __NKENTSEU_NKMEDIA_NKPDFGLYPHLIST_H__

#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace media {
		namespace pdf {

			/**
			 * @fn NkPdfGlyphNameToText
			 * @brief Le texte UTF-8 d'un glyphe désigné par son nom : liste d'Adobe et noms algorithmiques uniXXXX et
			 *        uXXXX.
			 * @param name Le nom, sans la barre oblique ; pas forcément terminé par un zéro.
			 * @param len La longueur du nom.
			 * @return Le texte ; vide si le nom est opaque (sous-ensembles « a35 ») : on se tait plutôt que d'inventer.
			 */
			NkString NkPdfGlyphNameToText(const char *name, int32 len);

		} // namespace pdf
	} // namespace media
} // namespace nkentseu

#endif // __NKENTSEU_NKMEDIA_NKPDFGLYPHLIST_H__
