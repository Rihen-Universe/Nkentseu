// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsVisage.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE VISAGE PARAMETRIQUE (NKCharacter Studio, 25/11/2026)
// =============================================================================
//  Un .nkchar (NKGeometry) donne la source, les definitions de parametres (.nkparams) et les valeurs. Les valeurs
//  deviennent des COMMANDES pour la source choisie (NkGeoEvaluate), puis :
//    source A (NOTRE methode) : une pile d'operations de zone (NkAvatarZonesParam, appele tel quel) sur la tete de
//      base `base` (un .obj) et ses zones `zones` ; la pile est ECRITE a cote de la sortie (sortie.pile.nkpile) ;
//    source B (MakeHuman, CC0) : des reglages macro et des modificateurs (NkSourceMakeHuman) sur les donnees `base` ;
//      les reglages sont ECRITS a cote de la sortie (sortie.nkmh).
//  Non destructif : rien n'est garde que les valeurs ; la meme entree redonne le meme maillage au bit.
//  Variable : NK_CS_COUPER=<id> (contre-epreuve : ce parametre reste a son defaut).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// `--visage <f.nkchar> <sortie.obj>` : 0 si la sortie est ecrite.
		int32 NkCsVisage(const char *nkchar, const char *sortie);

		/// `--nkchar-aller-retour <f.nkchar> <copie.nkchar>` : lit, ecrit, relit, compare au bit ; 0 si identique.
		int32 NkCsAllerRetour(const char *nkchar, const char *copie);

	} // namespace studio
} // namespace nkentseu
