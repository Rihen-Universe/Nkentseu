/**
 * @file NkExpliqueTemps.h
 * @brief ce que le gabarit vaut à un instant donné.
 * @details - les images : le plan d'une image, son temps global, son temps dans le plan ;
 *            - la caméra : une courbe douce entre les clés d'un groupe de scène (Hermite, tangentes de Catmull-Rom à temps non
 *              uniformes, nulles à la première et à la dernière clé et aux clés « arret ») ;
 *            - les mouvements : le décalage d'une partie à un instant (adouci, gardé après sa fin) ;
 *            - la projection : où tombe un point 3D dans l'image, avec la caméra de l'atelier de NKCraft (œil, cible, focale
 *              sur capteur de 36 mm : angle VERTICAL = 2 atan(18 / focale), haut = +Y) ;
 *            - les mots : lequel est dit à un instant (les mots d'un « dit » se partagent sa durée selon leur longueur).
 *
 *          Tout est calculé ici, une seule fois : l'écrivain de la liste de l'atelier (les vues 3D) et le compositeur (les
 *          étiquettes) lisent les MÊMES valeurs. Un calcul en double divergerait.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEXPLIQUE_NKEXPLIQUETEMPS_H__
#define __NKENTSEU_NKEXPLIQUE_NKEXPLIQUETEMPS_H__

#include "NkExpliqueGabarit.h"

namespace nkentseu {
	namespace explique {

		/// Le nombre d'images d'un plan (sa durée arrondie aux images).
		int32 ImagesDuPlan(const Gabarit &g, const Plan &p);

		/// Le nombre d'images de toute la vidéo.
		int32 ImagesTotales(const Gabarit &g);

		/// L'image `i` (0..ImagesTotales-1) : son plan, son indice dans le plan, son temps global et dans le plan.
		struct Instant {
				int32 plan = 0, imageDansPlan = 0;
				float32 t = 0.f, tPlan = 0.f;
		};

		Instant InstantDe(const Gabarit &g, int32 image);

		/// Le lissage d'une rampe : 0 avant 0, 1 après 1, une courbe douce (dérivée nulle aux deux bouts) entre les
		/// deux.
		float32 Doux(float32 x);

		/// La caméra d'un groupe au temps global `t` : avant la première clé, la première ; après la dernière, la
		/// dernière.
		void CameraA(const Groupe &gr, float32 t, float32 oeil[3], float32 cible[3], float32 &focale);

		/// Le décalage (mètres) d'une partie au temps global `t`, d'après les mouvements du groupe qui la visent (le
		/// même texte de partie : « fond_* » et « fond_plateau » sont deux parties différentes pour le gabarit).
		void DecalageA(const Groupe &gr, const char *partie, float32 t, float32 d[3]);

		/// Projette le point `p` (mètres) dans une image l x h vue par la caméra (œil, cible, focale en mm). Rend faux
		/// si le point est derrière l'œil. (x, y) en pixels, origine en haut à gauche.
		bool Projeter(const float32 oeil[3], const float32 cible[3], float32 focale, int32 l, int32 h,
					  const float32 p[3], float32 &x, float32 &y);

		/// Les mots d'un élément « dit » et leur temps de début (relatif au plan). Les morceaux (une ligne affichée
		/// chacun) sont coupés par « | » dans le texte ; `morceau[k]` dit le morceau du mot k.
		struct Mots {
				NkVector<NkString> mots;
				NkVector<float32> debut;
				NkVector<int32> morceau;
		};

		void CouperMots(const Element &e, Mots &out);

		/// Le mot dit au temps `tPlan` (indice dans `mots`), -1 avant le premier.
		int32 MotCourant(const Mots &m, float32 tPlan);

	} // namespace explique
} // namespace nkentseu

#endif // __NKENTSEU_NKEXPLIQUE_NKEXPLIQUETEMPS_H__
