// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontLock.h
// =============================================================================
// Description :
//   UN SEUL FIL A LA FOIS DANS LE RASTERISEUR (09/12/2026).
//
// Le rasteriseur et NkFontAtlas::Build gardent leurs tampons de travail dans des
// statiques (aretes, pool, scanlines, tables de faces). Deux fils qui rasterisent
// en meme temps se les ecraseraient. NKCode calcule maintenant ses atlas de
// polices sur un fil de fond (le premier .md gelait l'image de 0,5 a 1,4 s) :
// tout point d'entree qui touche ces statiques prend ce verrou. Recursif : Build
// appelle le rasteriseur. Un fil seul ne paie qu'un verrou non dispute.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#pragma once

/**
 * @file NkFontLock.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le verrou unique du rasteriseur de NKFont : un seul fil à la fois dans ses tampons statiques.
 * @ingroup NKFont
 */

#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

namespace nkentseu {
	namespace nkfont {

		/**
		 * @fn NkFontLock
		 * @brief Rend le verrou récursif que prend tout code qui touche les tampons statiques du rasteriseur.
		 * @return Le même verrou à chaque appel, créé au premier appel et gardé jusqu'à la fin du programme.
		 * @note NkFontAtlas::Build, NkMakeGlyphBitmap et NkMakeGlyphBitmapSnapped le prennent déjà : tu n'as pas
		 *       à le prendre pour les appeler. Il est récursif, car Build appelle le rasteriseur, qui le reprend.
		 * @ingroup NKFont
		 */
		inline threading::NkRecursiveMutex &NkFontLock() {
			static threading::NkRecursiveMutex m;
			return m;
		}

	} // namespace nkfont
} // namespace nkentseu
