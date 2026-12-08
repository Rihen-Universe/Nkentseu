// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsValidateur.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE VALIDATEUR DE NKCHARACTER STUDIO (06/12/2026, nkcharacter-modele-1)
// =============================================================================
//  Rodolf (06/12, « oui ») : un systeme en couches comme MetaHuman ; la forme vient d'un modele parametrique sur
//  NOTRE topologie ; un maillage brut n'est qu'une CIBLE recalee sur notre gabarit. Sans validateur, on ne mesure pas
//  les progres : il vient AVANT tout le reste.
//
//  CE QU'IL MESURE (idee reprise du plan du 06/12, NkValidationReport ; le code reecrit ici, sans la bibliotheque
//  standard, avec nos types) :
//    - la distance a un brut : Chamfer (moyenne des deux distances dirigees, sommet -> SURFACE de l'autre) et
//      Hausdorff (le pire des deux maxima), en mm ;
//    - la symetrie : chaque sommet reflechi en x -> -x, sa distance a la surface du maillage (moyenne, pire), en mm ;
//      le plan de symetrie est x = 0 (celui de hm08 et de nos sorties) ;
//    - les faces retournees : les aretes parcourues DANS LE MEME SENS par leurs deux faces (orientation incoherente),
//      les aretes a plus de deux faces (non manifold) ; contre une reference de meme topologie, les triangles dont la
//      normale s'oppose a celle de la reference ;
//    - les auto-intersections : les paires de triangles SANS SOMMET COMMUN dont une arete de l'un traverse l'autre
//      (les quads coupes par leur diagonale 0-2 ; une paire qui partage un sommet n'est pas testee : un repli autour
//      d'un sommet echappe a cette mesure) ;
//    - la qualite des polygones : part de quads, pire rapport arete courte / arete longue d'une face ;
//    - le rig (mode --valider-rig) : le squelette MakeHuman (default.mhskel, CC0) dont les articulations sont
//      REGRESSEES des sommets de la forme (NkMhPositionsArticulations), ses poids (default_weights.mhw), des poses types
//      (coude 90, genou 90, hanche 60, epaule 60, cou 45, poignet 45, cote gauche) par skinning lineaire ; par pose :
//      triangles retournes contre le repos, pire etirement d'arete, variation de volume, auto-intersections.
//
//  CONTRE-EPREUVE (le maillage abime expres, NK_CS_ABIMER=<nom>) : `bruit` (chaque sommet deplace de 2 mm, direction
//  pseudo-aleatoire fixe), `symetrie` (les sommets x > 0 de la tete, y au-dessus de 90 % de la hauteur, decales de
//  4 mm en z), `retourner` (10 faces, un sommet sur 1000, parcourues a l'envers), `traverser` (la main droite, 3 % des
//  sommets les plus a droite, translatee sur la cuisse droite), `poids` (rig : les poids de lowerarm01.L et
//  upperarm01.L echanges). Chaque abime doit faire echouer SON critere (banc_validateur.py).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// `--valider <maillage.obj> [brut.obj]` : imprime une ligne `VALIDER <cle>=<valeur>` par mesure. 0 si les
		/// fichiers sont lus ; 2 sinon. Ne juge pas : les criteres sont ecrits a cote (banc_validateur.py).
		int32 NkCsValider(const char *maillage, const char *brut);

		/// `--valider-rig <donnees> <reglages.nkmh|->` : la forme MakeHuman de ces reglages (`-` : les reglages par
		/// defaut), son squelette regresse, les poses types. Imprime `RIG <pose> <cle>=<valeur>...`. 0 ou 2.
		int32 NkCsValiderRig(const char *donnees, const char *reglages);

	} // namespace studio
} // namespace nkentseu
