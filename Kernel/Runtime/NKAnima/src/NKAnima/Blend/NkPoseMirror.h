#pragma once

#ifndef __NKENTSEU_NKANIMA_NKPOSEMIRROR_H__
#define __NKENTSEU_NKANIMA_NKPOSEMIRROR_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Blend/NkPoseMirror.h — LE MIROIR D'UNE POSE (gauche <-> droite) (13/10/2026).
//
// D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE ferme le poing de la main
// DROITE de l'artiste ; la main gauche fait le meme geste EN MIROIR. Ce miroir
// etait ecrit a la main dans PV3DE ((x, y, z, w) -> (-x, -y, z, w), mesure sur le
// Biped). La regle generale est ici, a cote du melange de poses (NkAnimMix.h).
//
// LA REGLE. Deux os symetriques (la main gauche, la main droite) ont des reperes
// LOCAUX images l'un de l'autre par un plan : sa normale `n`, dite dans le repere
// local, est une donnee du RIG (X pour un rig construit par symetrie X dont les
// reperes suivent le monde ; Z pour le Biped de 3ds Max, mesure). Le miroir d'une
// rotation R par ce plan est S * R * S (S = I - 2 n n^T, un retournement) : encore
// une rotation, de meme angle, d'axe -S(axe). En quaternion (v, w) :
//
//        (v, w)  ->  (-v + 2 (v . n) n,  w)
//
// et une position t devient S t = t - 2 (t . n) n ; l'echelle est gardee.
//
// CE QUE CE FICHIER OFFRE, en fonctions pures :
//   - NkMirrorRotation : le miroir d'une rotation locale ;
//   - NkMirrorBone     : le miroir d'une place locale (T, R, S) ;
//   - NkMirrorPose     : la pose miroir, os par os, d'apres la table des paires.
// Il ne devine PAS quelle normale convient a un rig : l'appelant la donne.
// =============================================================================

/**
 * @file NkPoseMirror.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le miroir d'une pose, gauche contre droite : par un plan dit dans le repère local des os.
 * @ingroup NKAnima
 */

#include "NKAnima/Blend/NkAnimMix.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le miroir d'une rotation locale par le plan de normale `normal` : (v, w) devient (-v + 2 (v . n) n,
		 * w). L'identité reste l'identité ; appliqué deux fois, il rend la rotation de départ (exactement si la normale
		 * est un axe du repère).
		 * @param q La rotation locale.
		 * @param normal La normale du plan, unitaire, dans le repère local de l'os.
		 * @return La rotation miroir.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] NkQuatf NkMirrorRotation(const NkQuatf &q, const NkVec3f &normal) noexcept;

		/**
		 * @brief Le miroir d'une place locale : la position par le plan, la rotation par NkMirrorRotation, l'échelle
		 * telle quelle.
		 * @param b La place locale de l'os.
		 * @param normal La normale du plan, unitaire, dans le repère local de l'os.
		 * @return La place miroir.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] NkBoneTRS NkMirrorBone(const NkBoneTRS &b, const NkVec3f &normal) noexcept;

		/**
		 * @brief La pose miroir : chaque os reçoit le miroir de son os symétrique.
		 * `out` prend la taille de `in` ; les morphs et les propriétés sont copiés. `in` et `out` peuvent être la même
		 * pose.
		 * @param in La pose de départ.
		 * @param pairs Pour chaque os `j` de `out`, l'os dont il reçoit le miroir (l'os de l'autre côté ; lui-même pour
		 * un os du milieu) ; un indice négatif ou hors de la pose copie l'os `j` tel quel.
		 * @param normal La normale du plan, unitaire, dans le repère local des os.
		 * @param out La pose miroir.
		 * @ingroup NKAnima
		 */
		void NkMirrorPose(const NkAnimPose &in, const NkVector<int32> &pairs, const NkVec3f &normal, NkAnimPose &out);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKPOSEMIRROR_H__
