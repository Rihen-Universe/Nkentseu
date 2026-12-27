// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsPoseIK.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  POSER LE SQUELETTE RIHEN PAR DES CIBLES (26/12/2026) : la pose d'une image de reference
// =============================================================================
//  La chaine image -> personnage : un detecteur de points du corps lit l'image ; ses points, remontes en 3D, deviennent
//  des CIBLES ; ce module les applique au squelette Rihen avec nos outils de cinematique inverse (NKAnima :
//  NkRtSolveTwoBoneHinge pour les bras et les jambes, le coude et le genou restant des charnieres), et rend la matrice
//  de pose de chaque os (point de repos -> point pose), que la peau applique ensuite.
//
//  Entree 1, le squelette au repos : le fichier que NKCraft ecrit a cote d'un corps (`<corps>.obj.squelette.txt`),
//  « os <i> <nom> <parent> <tete x y z> <queue x y z> » ; reperes de repos sans rotation (NkAvatarSquelette.h).
//  Entree 2, les cibles, une commande par ligne, appliquees dans l'ordre (repere du squelette, metres) :
//    racine <x y z>                                   deplace tout le squelette pour que la tete du bassin y soit ;
//    viser <os> <u x y z> <U x y z>                   tourne l'os (autour de sa tete) pour que sa direction de repos u
//                                                     devienne U (rotation minimale) ;
//    cadre <os> <u> <U> <v> <V>                       idem, puis tourne autour de U pour amener v au plus pres de V ;
//    chaine <a> <b> <c> <cible x y z> <pole x y z>    l'IK a deux os a charniere : c (poignet, cheville) a la cible, le
//                                                     milieu b (coude, genou) du cote du pole.
//  Sortie : « os <i> <nom> <origine> <axe X> <axe Y> <axe Z> » (le repere monde pose de l'os ; au repos l'origine est
//  la tete et les axes l'identite), puis « chaine <c> reste <m> » pour chaque IK.
//  Contre-epreuve : NK_CS_IK_MUTATION=1 ignore les commandes « chaine » (la distance aux cibles doit monter).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// `--poser-ik <squelette.txt> <cibles.txt> <sortie.txt>` : rend 0 si tout est ecrit, 2 si une entree manque ou
		/// est refusee (le motif est imprime).
		int32 NkCsApplyIK(const char *squelette, const char *cibles, const char *sortie);

	} // namespace studio
} // namespace nkentseu
