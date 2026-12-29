/**
 * @file NkRtBend.h
 * @brief L'os d'aide d'une articulation qui plie (coude, genou) : sa rotation à mi-flexion, la répartition des poids
 *        de peau, et la mesure du volume gardé.
 * @details D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE : rendu a ses poids de peau
 *          d'origine, son coude a retrouve sa pointe -- mais a forte flexion le creux du
 *          coude s'ecrase et la pointe s'effondre. Rodolf (13/10) : « on doit l'ameliorer »,
 *          et l'outil vit dans NKAnima, a cote de la torsion (NkRtTwist.h).
 *
 *          LE DEFAUT. Une peau attachee a deux os (le bras, l'avant-bras) est, autour de
 *          l'articulation, un MELANGE LINEAIRE de deux positions : celle que lui donne l'os
 *          du haut, celle que lui donne l'os du bas. Quand l'articulation plie de l'angle A,
 *          ces deux positions sont a A l'une de l'autre autour du pivot, et leur milieu
 *          tombe sur la CORDE : un point porte a parts egales par les deux os ne garde que
 *          cos(A / 2) de sa distance au pivot -- 34 % a 140 degres. Le volume fond des deux
 *          cotes : le creux se pince, la pointe rentre.
 *
 *          LE REMEDE : UN OS D'AIDE SUR LA BISSECTRICE. Un os de plus, au meme pivot, qui
 *          prend la MOITIE de la flexion. La peau a cheval sur l'articulation lui est
 *          rattachee : un point que les deux os portaient a parts egales le suit en entier
 *          (il tourne de A / 2 autour du pivot : il garde TOUTE sa distance), et les autres
 *          se melangent entre deux os qui ne sont plus qu'a A / 2 l'un de l'autre : au pire
 *          cos(A / 4) -- 82 % a 140 degres. Les poids de l'artiste restent la base : la
 *          part de chaque os est gardee, seul le chemin entre les deux passe par le milieu.
 *          Tant que l'articulation ne plie pas, la peau est EXACTEMENT celle d'avant.
 *
 *          CE QUE CE FICHIER OFFRE, en fonctions pures, sans rien supposer des reperes :
 *            - NkRtBendHelperRotation : la rotation locale de l'os d'aide ;
 *            - NkRtBendReweight       : la repartition des poids d'un sommet ;
 *            - NkRtBlendRadius, NkRtBendRadius : LA MESURE -- ce qu'un point de peau garde de
 *              sa distance au pivot, sans et avec l'os d'aide (les bancs s'en servent).
 *
 *          ECARTE (et pourquoi) -- voir aussi la mesure sur le maillage du patient, temoin
 *          x6 de PV3DE :
 *            - le melange a quaternions duaux : pour une charniere il garde TOUT le rayon
 *              (100 %, contre 82 % au pire ici), mais ce n'est pas un outil de pose : il se
 *              ferait dans le shader de peau de NKRenderer (il n'y est pas : aucun des
 *              dorsaux ne l'a), pour TOUTE la peau de TOUTES les applications, epaules et
 *              visage compris, et les bancs qui skinnent sur le processeur devraient le
 *              refaire. Hors de portee d'un outil de NKAnima ;
 *            - une forme correctrice pilotee par l'angle : juste a UN angle, fausse entre
 *              deux, et il en faudrait une sculptee par personnage et par articulation ;
 *            - DEUX os d'aide (au tiers et aux deux tiers) : cos(A / 6), 92 % a 140 degres,
 *              pour deux os de plus par articulation -- le rendu de PV3DE en a 64, 60 pris ;
 *            - relisser les poids autour de l'articulation : c'est le bras « en tuyau ».
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTBEND_H__
#define __NKENTSEU_NKANIMA_NKRTBEND_H__

#include "NKAnima/Realtime/NkRtMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief La rotation locale de l'os d'aide : la part `share` de ce qui sépare la rotation courante de l'os
			 * qui plie de sa rotation de liaison. Elle vaut childRef * (childRef^-1 * childLocal)^share. L'os d'aide
			 * est l'enfant du même parent que l'os qui plie, au même pivot, avec la même matrice de liaison.
			 * @param childRef La rotation locale de l'os qui plie, dans sa pose de liaison.
			 * @param childLocal La rotation locale courante de l'os qui plie.
			 * @param share La part prise (0,5 par défaut : la bissectrice).
			 * @return La rotation locale de l'os d'aide ; childRef au bit près sans flexion.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkRtQuat NkRtBendHelperRotation(const NkRtQuat &childRef, const NkRtQuat &childLocal,
														  float32 share = 0.5f) noexcept;

			/**
			 * @brief Répartit le poids de peau d'un sommet à cheval sur l'articulation, au profit de l'os d'aide.
			 * Si le sommet est porté des deux côtés (poids wp en haut, wc en bas), l'os d'aide reçoit 2 x min(wp, wc),
			 * le plus petit côté est vidé, le plus grand garde la différence (ses os dans les mêmes proportions). La
			 * somme des poids ne change pas et le nombre de cases occupées n'augmente jamais.
			 * @param joints Les os qui influencent le sommet (`influenceCount` cases), réécrits.
			 * @param weights Leurs poids (un poids nul : case libre), réécrits.
			 * @param influenceCount Le nombre de cases d'influence du sommet.
			 * @param parentSide Les os du côté du haut (l'os et ses os de torsion).
			 * @param parentCount Le nombre d'os du côté du haut.
			 * @param childSide Les os du côté du bas.
			 * @param childCount Le nombre d'os du côté du bas.
			 * @param helperJoint L'indice de l'os d'aide.
			 * @return Le poids passé à l'os d'aide ; 0 pour un sommet porté d'un seul côté (il n'est pas touché).
			 * @ingroup NKAnima
			 */
			float32 NkRtBendReweight(uint32 *joints, float32 *weights, uint32 influenceCount, const uint32 *parentSide,
									 uint32 parentCount, const uint32 *childSide, uint32 childCount,
									 uint32 helperJoint) noexcept;

			/**
			 * @brief La mesure : ce qu'un point de peau garde de sa distance au pivot quand il est le mélange linéaire
			 * de deux os tournés l'un par rapport à l'autre. Elle vaut sqrt((1-b)^2 + b^2 + 2 b (1-b) cos(angle)) ; à b
			 * = 0,5, cos(angle / 2).
			 * @param angle L'angle entre les deux os, en radians.
			 * @param b La fraction du second os, de 0 (le premier seul) à 1 (le second seul).
			 * @return La part de la distance au pivot gardée (1 : aucune perte de volume).
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBlendRadius(float32 angle, float32 b) noexcept;
			/**
			 * @brief La même mesure avec un os d'aide à mi-flexion et les poids répartis par NkRtBendReweight : le
			 * point se mélange entre deux os à angle / 2.
			 * @param angle L'angle de flexion, en radians.
			 * @param b La fraction du second os, de 0 à 1.
			 * @return La part de la distance au pivot gardée.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBendRadius(float32 angle, float32 b) noexcept;

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTBEND_H__
