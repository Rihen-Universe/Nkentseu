// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERFILM_H__
#define __NKENTSEU_NKRENDERER_NKRENDERFILM_H__
/**
 * @file NkRenderFilm.h
 * @brief Le mode film du temps réel : chaque image de sortie est la moyenne de n sous-images décalées, faite en
 *        lumière linéaire avant le halo et le rendu des tons.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PostProcess/NkRenderFilm.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (19/11/2026) LE MODE FILM DU TEMPS REEL (decision de Rodolf du 19/11 ; plan
// RENDU_TEMPS_REEL_PLAN_17-11.md §13), comme la Movie Render Queue d'Unreal : chaque image de sortie est la MOYENNE de
// `n` sous-images, faite en lumiere LINEAIRE (la scene HDR) AVANT le halo, l'exposition et le rendu des tons ; chaque
// sous-image a son decalage SOUS-PIXEL (Halton 2, 3 : l'anticrenelage) et, si l'application le pose, son cisaillement
// de LENTILLE (profondeur de champ : l'oeil deplace sur le disque de l'ouverture, la mise au point fixe) et son instant
// dans l'obturateur (flou de mouvement : l'application pose camera et objets a l'instant de la sous-image `k`).
//   L'application (NKCraft) : `actif`, `n`, et `k = 0` quand une image de sortie commence ; avant chaque sous-image,
//   elle lit `k` (la sous-image qui va etre rendue) et pose camera et cisaillement. Le rendu : NkRendererImpl declare
//   FilmAccum / FilmStore quand `actif` (le graphe se reconstruit quand il change, dans FlushGraphRebuilds) ; FilmAccum
//   fait la moyenne de la sous-image `k` puis avance `k` (jusqu'a `n` : au-dela, la moyenne est figee, les images en
//   trop ne la changent plus) ; NkRender3D applique la gigue de la sous-image `k`.
// Un seul etat pour l'executable (fonction en ligne, variable statique locale : la meme dans toutes les unites).
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Les réglages et l'état du mode film : nombre de sous-images, lentille, flou de mouvement et
		 *        gigue.
		 */
		struct NkRenderFilm {
				bool active = false; ///< le graphe porte FilmAccum / FilmStore
				int32 n = 1;		 ///< sous-images par image de sortie
				int32 k = 0;		 ///< la sous-image qui va etre rendue (0 : la moyenne repart) ; le rendu l'avance
				int32 faites = 0;	 ///< temoin (ecrit par le rendu) : sous-images dans la moyenne courante
				/// LA LENTILLE (profondeur de champ) : rayon de l'ouverture et distance de mise au point, en metres ; 0
				/// : un stenope (rien ne change). NkRender3D deplace l'oeil de la sous-image `k` sur le disque (spirale
				/// de Fibonacci, n points) et cisaille la projection pour que le plan a `miseAuPoint` reste net.
				float32 ouverture = 0.f, miseAuPoint = 0.f;
				/// LE FLOU DE MOUVEMENT : la part de l'intervalle entre deux images ou l'obturateur est ouvert (0,5 :
				/// 180 degres) ; lu par l'application, qui pose la scene a l'instant de la sous-image `k`. 0 : aucun
				/// flou.
				float32 obturation = 0.f;
				bool gigue = true; ///< faux : sans decalage sous-pixel (la contre-epreuve NK_FILM_SANS_GIGUE=1)
		};

		/**
		 * @brief Le mode film unique du processus.
		 * @return Une référence sur ses réglages, partagés par l'application et le rendu.
		 */
		inline NkRenderFilm &NkFilm() {
			static NkRenderFilm s;
			return s;
		}

		/**
		 * @brief La gigue d'une sous-image en PIXELS, dans [-0,5, 0,5[ : la suite de Halton (bases 2 et 3) a
		 *        partir de 1.
		 * @param k La sous-image (une valeur négative compte comme 0).
		 * @param gx Reçoit la gigue horizontale.
		 * @param gy Reçoit la gigue verticale.
		 */
		inline void NkFilmGigue(int32 k, float32 &gx, float32 &gy) {
			uint32 i = (uint32)(k < 0 ? 0 : k) + 1u;
			float32 hx = 0.f, f = 0.5f;
			for (uint32 j = i; j != 0u; j >>= 1u, f *= 0.5f)
				hx += f * (float32)(j & 1u);
			float32 hy = 0.f, f3 = 1.f / 3.f;
			for (uint32 j = i; j != 0u; j /= 3u, f3 /= 3.f)
				hy += f3 * (float32)(j % 3u);
			gx = hx - 0.5f;
			gy = hy - 0.5f;
		}

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERFILM_H__
