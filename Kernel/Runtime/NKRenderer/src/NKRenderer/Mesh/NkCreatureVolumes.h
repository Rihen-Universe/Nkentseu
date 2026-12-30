// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCreatureVolumes.h — les MUSCLES posés sur la peau G2a (série G, G3, pas M1)
// =============================================================================
// Décision de Rodolf (23/12) : « partir de ça [la peau G2a] et ajouter les muscles
// et les détails après, et puis le squelette ». Doc 04 §5.8 (volumes « fondus ») et
// §5.9 (la peau se POSE sur les volumes).
//
// Ce que fait M1 :
//   - un volume = un ELLIPSOÏDE accroché à un os (centre à s, décalé vers l'avant de
//     la créature, demi-axes en longueur d'os et en rayons de section) ;
//   - chaque sommet de la peau avance LE LONG DE SA NORMALE sortante d'une distance
//     (lot 2 : la normale de la CAPSULE de son os, radiale depuis l'os ; la moyenne
//     des faces rompait la symétrie, voir le .cpp)
//     t >= 0 telle que smin(t, G(p + t n), k) = 0 : t joue le rôle du champ de la
//     peau d'origine (distance signée le long de la normale), G est la distance
//     (approchée) à l'ellipsoïde, smin l'union lisse polynomiale de rayon k ;
//   - un sommet dont G(p) >= k ne bouge PAS (h = 0 dans smin) : un muscle ne touche
//     que son voisinage, par construction ;
//   - la TOPOLOGIE ne change pas : mêmes sommets, mêmes faces, mêmes adresses R32.
//
// ⚠️ Pas encore fait (écrit dans le plan) : la relaxation tangente (2 passes). Le
//    banc dit si la régularité en a besoin avant de l'écrire.
//
// Contre-épreuves (variable NK_G3_MUTE, lue à chaque appel) :
//   1 = le volume est ignoré (rien ne bouge) ;
//   2 = projection au point le plus proche de l'ellipsoïde, sans union lisse ;
//   3 = rayon de fusion multiplié par 10 (le muscle déborde de son os) ;
//   5 = longueur figée à 0,35 au lieu de celle de l'os (le muscle ne suit plus l'os
//       allongé : contre-épreuve de la survie R32).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKCREATUREVOLUMES_H__
#define __NKENTSEU_NKRENDERER_NKCREATUREVOLUMES_H__
/**
 * @file NkCreatureVolumes.h
 * @brief Les muscles posés sur la peau d'une créature : des volumes fondus sur lesquels la peau se pose.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */

#include "NKRenderer/Mesh/NkMeshR32.h"

namespace nkentseu {
	namespace renderer {

		/** @brief Un muscle M1 : un ellipsoïde « fondu » accroché à un os. */
		struct NkCreatureVolume {
				char name[NK_R32_NAME_MAX] = {0};
				/** @brief L'os porteur (son repère et sa section donnent les unités). */
				char os[NK_R32_NAME_MAX] = {0};
				/** @brief Centre le long de l'os, en fraction de sa longueur. */
				float32 s = 0.5f;
				/**
				 * @brief Direction du décalage (monde), projetée perpendiculairement à l'os :
				 *        l'avant pour une cuisse, le dos pour le cou, le bas pour le ventre.
				 */
				NkVec3f before = {0.f, 0.f, 1.f};
				/** @brief Décalage du centre vers l'avant, en rayons r de la section à s. */
				float32 offsetBefore = 0.f;
				/** @brief Demi-axe le long de l'os, en longueurs L. */
				float32 longHalfAxis = 0.45f;
				/** @brief Demi-axe vers l'avant, en rayons r. */
				float32 forwardHalfAxis = 1.6f;
				/** @brief Demi-axe en travers, en rayons r. */
				float32 crossHalfAxis = 1.3f;
				/** @brief Rayon de fusion k, en rayons r. */
				float32 fusion = 0.5f;
		};

		/** @brief Ce que la pose a fait (affiché par le banc, jugé ailleurs). */
		struct NkCreatureVolumesReport {
				uint32 sommetsDeplaces = 0u;
				float32 maxDisplacement = 0.f;
		};

		/**
		 * @brief Pose les volumes sur la peau (déplace des sommets, n'en ajoute aucun).
		 * @param doc Le document de la créature (squelette et sections).
		 * @param peau La peau, modifiée en place.
		 * @param volumes Les volumes à poser.
		 * @param number Le nombre de volumes.
		 * @param rapport Reçoit ce que la pose a fait.
		 * @param pourquoi Reçoit le refus nommé.
		 * @param cap La capacité de `pourquoi`, en octets.
		 * @return false avec un refus nommé : os inconnu, demi-axe ou fusion nuls, peau sans adresses.
		 */
		bool NkCreaturePlaceVolumes(const NkR32Document &doc, NkR32Skin &peau, const NkCreatureVolume *volumes,
									uint32 number, NkCreatureVolumesReport &rapport, char *pourquoi, uint32 cap);

		/**
		 * @brief Distance signée (approchée, IQ) du point p à l'ellipsoïde du volume v ; r et L lus sur doc.
		 * @param doc Le document de la créature.
		 * @param v Le volume.
		 * @param p Le point, en coordonnées monde.
		 * @param distance Reçoit la distance signée.
		 * @param sectionRadius Reçoit le rayon de la section de l'os.
		 * @return false si les repères des os ne se calculent pas ou si le volume est refusé (os inconnu,
		 *         demi-axe ou fusion nuls, direction avant dégénérée).
		 */
		bool NkCreatureDistanceVolume(const NkR32Document &doc, const NkCreatureVolume &v, const NkVec3f &p,
									  float32 &distance, float32 &sectionRadius);

		/**
		 * @brief (lot 5, le squelette visible) Le repere monde de l'ellipsoide du volume v :
		 *        centre, axes unitaires (le long de l'os, vers l'avant, en travers) et
		 *        demi-axes en unites monde, tels que la pose les utilise.
		 * @param doc Le document de la créature.
		 * @param v Le volume.
		 * @param centre Reçoit le centre de l'ellipsoïde.
		 * @param axes Reçoit les trois axes unitaires.
		 * @param halfAxes Reçoit les trois demi-axes, en unités monde.
		 * @return false si les repères des os ne se calculent pas ou si le volume est refusé.
		 */
		bool NkCreatureRepereVolume(const NkR32Document &doc, const NkCreatureVolume &v, NkVec3f &centre,
									NkVec3f axes[3], float32 halfAxes[3]);

		/**
		 * @brief L'union lisse polynomiale (smin) de rayon k.
		 * @param a La première distance.
		 * @param b La seconde distance.
		 * @param k Le rayon de fusion.
		 * @return La distance de l'union lissée.
		 */
		float32 NkCreatureUnionLisse(float32 a, float32 b, float32 k);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKCREATUREVOLUMES_H__
