// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMESHNETTOYAGEPARAMS_H__
#define __NKENTSEU_NKRENDERER_NKMESHNETTOYAGEPARAMS_H__
/**
 * @file NkMeshNettoyageParams.h
 * @brief Les réglages des trois opérations de nettoyage, seuls, pour que la commande d'édition puisse les porter.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    NkMeshNettoyageParams.h
// @Brief   Les REGLAGES des trois operations de nettoyage (NkMeshNettoyage.h),
//          seuls, pour que la commande d'edition (NkMeshEditCommand) les porte
//          sans tirer l'algorithme dans NkEditMesh.h.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// POURQUOI UN EN-TETE A PART (18/11/2026)
//   NkMeshNettoyage.h inclut NkEditMesh.h (ses enveloppes agissent sur le
//   maillage d'edition). La commande, elle, vit DANS NkEditMesh.h et doit porter
//   ces reglages pour etre annulable, rejouable et enregistree dans une session.
//   Les mettre ici casse le cercle : NkEditMesh.h n'inclut que des structures.
//
// ⚠️ CE QUI EST ENREGISTRE, CE SONT CES VALEURS, pas un nom de preset. Meme regle
//    que le coup de brosse : rejouer une session doit refaire le geste qui a ete
//    fait, pas celui que le reglage par defaut est devenu depuis.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		// ── 1. POINTS ISOLES (Statistical Outlier Removal) ───────────────────────
		// Pour chaque point : d = distance MOYENNE a ses `voisins` plus proches
		// voisins, le point lui-meme EXCLU (convention PCL ; Open3D compte le point
		// a distance 0 -- un ecart qu'il faut connaitre avant de comparer).
		// Seuil = moyenne(d) + `standardDeviations` x ecart-type(d), sur l'ensemble traite.
		// Un point dont d DEPASSE STRICTEMENT le seuil est aberrant.
		// ⚠️ DEUX PASSES PAR DEFAUT, ET C'EST MESURE (18/11, banc NKNettoyageHarness) :
		//    en une passe (la definition d'Open3D et de PCL), les aberrants GONFLENT
		//    l'ecart-type qui sert a les juger ; le seuil monte et ceux qui sont a
		//    0,2-0,27 de la surface passent (sphere : 91,3 % retires, cylindre : 88 %).
		//    La seconde passe refait voisins et statistiques SANS les retires de la
		//    premiere. `passes = 1` redonne exactement la definition d'Open3D/PCL.
		// ⚠️ ET n = 3, PAS 2 : a deux passes, n = 2 coupe la QUEUE d'un nuage propre
		//    (cube sans aberrant : 4,42 % de bons retires ; sphere 5,78 %). Balayage
		//    passes x n (banc, 3 formes) : (2 ; 3) retire 100 % des aberrants et au plus
		//    0,09 % de bons, 0,58 % sur un nuage propre. C'est le seul couple qui tient
		//    les deux.
		// ⚠️ SUR UN MAILLAGE, CE N'EST PAS SOR (arbitrage de Rodolf, 19/11) : sur une sortie
		//    de generateur (Hunyuan r02), SOR par sommet retirait 374 sommets dans des zones
		//    simplement PEU DENSES (arete locale 2,1 x la moyenne) et trouait la surface.
		//    Sur un maillage, « points isoles » = les MORCEAUX DETACHES : une composante
		//    connexe dont le nombre de faces est <= `ilotRelatif` x celui de la plus grande
		//    part entiere ; la surface n'est jamais trouee. SOR (voisins, standardDeviations,
		//    passes) ne sert qu'aux NUAGES (sommets sans face). L'enveloppe d'edition choisit
		//    selon la selection : au moins une face entierement choisie -> maillage.
		/**
		 * @brief Les réglages du retrait des points isolés : filtre statistique (SOR) sur un nuage, morceaux
		 *        détachés sur un maillage.
		 */
		struct NkIsolatedParams {
				int32 neighbors = 16;			  ///< k, borne a [1, 64]
				float32 standardDeviations = 3.f; ///< n ; plus petit = plus severe
				int32 passes = 2;				  ///< passes successives (>= 1) ; s'arrete si une passe ne retire rien
				float32 ilotRelatif = 0.01f; ///< maillage : ilot si faces <= ilotRelatif x la plus grande composante
		};

		// ── 2. LISSER EN GARDANT LES ARETES (filtrage bilateral des normales) ───
		// Zheng et al. 2011 (« Bilateral Normal Filtering for Mesh Denoising ») :
		//   n_i <- norm( somme_j A_j . Wc(|c_i - c_j|) . Ws(|n_i - n_j|) . n_j )
		// sur les faces qui partagent un sommet avec i ; puis les sommets suivent les
		// normales filtrees (Sun et al. 2007) : x += moy_f n_f (n_f . (c_f - x)).
		// Wc = gaussienne de la distance des centres, Ws = gaussienne de l'ECART DES
		// NORMALES : c'est Ws qui garde les aretes. `sigmaNormales <= 0` COUPE Ws
		// (poids 1 partout) : les aretes s'arrondissent -- c'est la contre-epreuve.
		/**
		 * @brief Les réglages du lissage qui garde les arêtes (filtrage bilatéral des normales).
		 */
		struct NkEdgeSmoothingParams {
				float32 sigmaNormales = 0.35f; ///< ecart de normales (norme de n_i - n_j) ; <= 0 : coupe
				float32 spatialRadius = 1.f;   ///< x la distance moyenne des centres de faces voisines
				int32 iterNormales = 20;	   ///< passes de filtrage des normales
				int32 iterSommets = 10;		   ///< passes de mise a jour des sommets
		};

		// ── 3. PROJETER SUR UNE SURFACE LISSE (Moving Least Squares) ────────────
		// Pour chaque point : voisins dans une boule de rayon h, poids de Wendland
		// (1 - d/h)^4 (1 + 4 d/h), plan local par la covariance ponderee, puis
		// (ordre 2) polynome z = f(x, y) de degre 2 dans ce plan ; le point est
		// projete sur ce graphe. h = `relativeRadius` x l'espacement moyen (distance
		// moyenne au plus proche voisin). Ordre 1 = plan seul.
		// ⚠️ LE RAYON PAR DEFAUT EST MESURE, PAS DEVINE (18/11, banc) : a 4 x l'espacement,
		//    ~8 points EFFICACES (poids de Wendland : N_eff ~ 0,91 rho h^2) pour 6
		//    coefficients, et l'erreur n'est divisee que par 1,57 (sphere) / 1,39
		//    (cylindre). A 10 x : 4,27 / 4,30, biais <= 0,004 l. L'ordre 1 (plan) se
		//    degrade au-dela de 6 x (biais de courbure : -0,20 l a 10 x sur la sphere).
		//    Le prix : un rayon large ARRONDIT les aretes vives (MLS ne les garde pas ;
		//    c'est le role de NkLisserAretes).
		/**
		 * @brief Les réglages de la projection sur une surface lisse par moindres carrés mobiles (MLS).
		 */
		struct NkProjectionMLSParams {
				float32 relativeRadius = 10.f; ///< h / espacement moyen
				int32 order = 2;			   ///< 1 = plan, 2 = polynome de degre 2
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMESHNETTOYAGEPARAMS_H__
