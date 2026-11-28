// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsYeux.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES YEUX ET LES PAUPIERES BOUGENT ENSEMBLE (NKCharacter Studio, 25/11/2026, nkcharacter-visage-3)
// =============================================================================
//  Rodolf (25/11, planche v2) : les paupieres sont « tirees loin du globe ». Cause : la source A (nos zones) deplace la
//  peau autour de l'oeil, mais le globe (le proxy des yeux de la base) ne bouge pas. Decision : « les paupieres suivent
//  le globe, ou le globe suit la paupiere ». Apres la source A, sur une base qui a ses yeux (`<base>.yeux.obj`) :
//    1. l'ANNEAU d'un oeil = les points de la peau a moins de 4 mm d'un sommet de son globe (au repos) ;
//    2. le globe est TRANSLATE du deplacement moyen de son anneau (le globe suit la paupiere) ;
//    3. pres du globe, la peau prend ce meme mouvement (les paupieres suivent le globe) : poids 1 jusqu'a 4 mm, puis
//       une rampe douce (smoothstep) jusqu'a 12 mm, au-dela le deplacement de A reste entier.
//  Ecrit `<sortie>.yeux.obj` (les yeux de la base, deplaces) et reecrit `<sortie>` (meme format que A).
//  Contre-epreuve : NK_CS_YEUX_LIBRES=1 saute la regle (les yeux de la base sont copies tels quels, la peau de A reste
//  entiere), comme NK_CS_COUPER coupe un parametre.
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// 0 si la regle est appliquee, ou s'il n'y a rien a faire (la base n'a pas d'yeux) ; 2 si un fichier est
		/// illisible ou si la sortie n'a pas le nombre de points de la base.
		int32 NkCsYeuxSuivent(const char *base, const char *sortie);

	} // namespace studio
} // namespace nkentseu
