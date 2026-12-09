// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkFontVerrou.h — UN SEUL FIL A LA FOIS DANS LE RASTERISEUR (09/12/2026, gels-9).
//
// Le rasteriseur et NkFontAtlas::Build gardent leurs tampons de travail dans des
// statiques (aretes, pool, scanlines, tables de faces). Deux fils qui rasterisent
// en meme temps se les ecraseraient. NKCode calcule maintenant ses atlas de
// polices sur un fil de fond (le premier .md gelait l'image de 0,5 a 1,4 s) :
// tout point d'entree qui touche ces statiques prend ce verrou. Recursif : Build
// appelle le rasteriseur. Un fil seul ne paie qu'un verrou non dispute.
// =============================================================================
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

namespace nkentseu {
	namespace nkfont {

		inline threading::NkRecursiveMutex &NkFontVerrou() {
			static threading::NkRecursiveMutex m;
			return m;
		}

	} // namespace nkfont
} // namespace nkentseu
