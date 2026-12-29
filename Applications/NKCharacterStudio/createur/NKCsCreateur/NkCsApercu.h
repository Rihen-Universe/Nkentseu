// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsApercu.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  L'APERCU DES MECHES SANS CARTE GRAPHIQUE (NKCharacter Studio, lot 1 du createur, 24/12/2026)
// =============================================================================
//  Une image du corps et de sa coiffure, rendue sur le processeur (aucune fenetre, aucune carte) : pour juger une
//  coiffure sur une planche, et plus tard pour la vignette du studio.
//    le corps   des triangles en tampon de profondeur, une argile neutre eclairee (Lambert, lumiere liee a la camera) ;
//    les meches des segments couvrants : chaque echantillon (un demi-pixel) depose une couverture egale a la largeur de
//               la meche en pixels (une meche de 70 um sur un pixel de 0,5 mm couvre 14 %), teste contre la profondeur
//               du corps ; les meches sont peintes de l'arriere vers l'avant (tri par profondeur moyenne) ;
//               eclairage de Kajiya et Kay (1989, « Rendering fur with three dimensional textures ») : diffus en sinus
//               de l'angle tangente-lumiere, reflet en puissance du sinus tangente-demi-vecteur ; racines assombries.
//  Vues : face, profil (cote gauche du personnage), dos, ou les trois cote a cote. Sortie : une image PPM (P6, sRGB).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// `--apercu-meches <corps.obj> <meches.nkmeches|cartes.obj|-> <sortie.ppm> <face|profil|dos|trois> [taille]` : 0 si ecrit.
		int32 NkCsApercuCommande(const char *corps, const char *meches, const char *sortie, const char *vue,
								 const char *taille);

		/// (25/12, lot 4) `--apercu-modele <corps.obj> <forme.obj> <particules.nkmeches|-> <sortie.ppm> <vue> [taille]` :
		/// la forme modelisee eclairee (reflet le long des cheveux) et ses particules ; 0 si ecrit.
		int32 NkCsApercuModeleCommande(const char *corps, const char *forme, const char *particules, const char *sortie,
									   const char *vue, const char *taille);

	} // namespace studio
} // namespace nkentseu
