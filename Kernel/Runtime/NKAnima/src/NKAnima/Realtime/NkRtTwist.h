/**
 * @file NkRtTwist.h
 * @brief La torsion des os : la mesurer (balancement et torsion), la borner en reportant l'excédent, et la répartir
 *        sur des os de torsion et sur les poids de peau.
 * @details LA TORSION DES OS (13/10/2026).
 *
 *          D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE : « quand le patient bouge
 *          ses mains on dirait que c'est pas logique, ca se tord tres mal, pas de muscle
 *          qui suit, on dirait juste un elastique tendre, mou » (Rodolf, 13/10). Rien, ni
 *          dans PV3DE ni ici, ne bornait ni ne repartissait la torsion d'un os : « c'est
 *          pour ca qu'il devait utiliser NKAnima ». L'outil manquait a NKAnima.
 *
 *          LE DEFAUT. Un squelette sans os de torsion (Biped exporte nu : Clavicle ->
 *          UpperArm -> Forearm -> Hand) fait TOUTE la rotation d'un os autour de son
 *          propre axe a son articulation : quelques centimetres de peau se vrillent (le
 *          « papier de bonbon »). Un vrai poignet ne tourne presque pas : c'est
 *          l'avant-bras qui tourne, sur toute sa longueur. Un critere de LONGUEUR d'arete
 *          ne le voit pas : une peau vrillee garde ses longueurs le long de l'os.
 *
 *          CE QUE CE FICHIER OFFRE, en fonctions pures (ni etat, ni allocation, ni
 *          fenetre), qui ne supposent RIEN des reperes des os (l'axe d'un os est donne) :
 *
 *            1. MESURER : NkRtSwingTwist : une rotation = une TORSION (l'os tourne autour
 *               de son axe) suivie d'un BALANCEMENT (l'axe de l'os change de direction :
 *               l'articulation plie). NkRtBoneTwist : la torsion d'un os depuis une rotation
 *               de reference (sa pose de liaison). NkRtChildTwist : celle d'un os autour
 *               de l'axe de son PARENT (la main autour de l'avant-bras).
 *            2. BORNER ET REPORTER : NkRtLimitTwistCarry : la torsion d'un os est ramenee
 *               dans sa borne, et l'excedent passe a son parent, qui tourne d'autant
 *               autour de SON axe ; l'os garde sa place et son orientation dans le monde
 *               (s'il est attache sur l'axe du parent, ce qui est le cas d'une main).
 *            3. REPARTIR : les OS DE TORSION. Une chaine (NkRtTwistChain) place des
 *               stations le long d'un os ; NkRtTwistReweight partage le poids de peau
 *               qu'un sommet avait sur l'os entre les deux stations qui l'encadrent ;
 *               NkRtTwistStationAngle dit de combien chaque station tourne autour de l'axe.
 *               Deux regimes :
 *                 - NK_RtTwistMode_Follow_Child (l'avant-bras) : la torsion vient de l'os
 *                   SUIVANT (la main). La peau ne tourne pas au coude, tourne avec la main
 *                   au poignet, et de s en s entre les deux.
 *                 - NK_RtTwistMode_Hold_Parent (le bras) : l'os lui-meme tourne contre son
 *                   parent. La peau reste avec l'epaule a l'origine (elle est detournee de
 *                   toute la torsion), suit l'os a son bout.
 *
 *          CONVENTIONS : celles de NkRtMath.h -- quaternions (x, y, z, w), produit de
 *          Hamilton, rotation active ; une rotation locale d'os porte les vecteurs du
 *          repere de l'os dans celui de son parent. Angles en RADIANS.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTTWIST_H__
#define __NKENTSEU_NKANIMA_NKRTTWIST_H__

#include "NKAnima/Realtime/NkRtMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			// ── 1. MESURER ────────────────────────────────────────────────────
			/**
			 * @brief Décompose q = balancement * torsion : la torsion tourne autour de `axisUnit`, l'axe du balancement
			 * lui est perpendiculaire.
			 * @param q La rotation.
			 * @param axisUnit L'axe de torsion, unitaire, exprimé dans le repère de départ de q (celui que q
			 * transforme).
			 * @param swing Reçoit le balancement.
			 * @param twist Reçoit la torsion.
			 * @ingroup NKAnima
			 */
			void NkRtSwingTwist(const NkRtQuat &q, const NkVec3f &axisUnit, NkRtQuat &swing, NkRtQuat &twist) noexcept;

			/**
			 * @brief L'angle signé de la torsion de `q` autour de `axisUnit` ; le même pour q et -q.
			 * @param q La rotation.
			 * @param axisUnit L'axe de torsion, unitaire.
			 * @return L'angle, en radians, de -pi (exclu) à pi.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtTwistAngle(const NkRtQuat &q, const NkVec3f &axisUnit) noexcept;

			/**
			 * @brief La torsion d'un os autour de son propre axe, depuis sa rotation locale de référence : local =
			 * refLocal * delta, et la torsion est celle de delta.
			 * @param refLocal La rotation locale de référence (la pose de liaison).
			 * @param local La rotation locale courante.
			 * @param boneAxisLocal L'axe de l'os, dans son propre repère, unitaire.
			 * @return L'angle, en radians.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBoneTwist(const NkRtQuat &refLocal, const NkRtQuat &local,
												const NkVec3f &boneAxisLocal) noexcept;

			/**
			 * @brief La torsion d'un os autour de l'axe de son parent (la main autour de l'avant-bras) : local = delta
			 * * refLocal, et la torsion est celle de delta.
			 * @param refLocal La rotation locale de référence.
			 * @param local La rotation locale courante.
			 * @param parentAxisLocal L'axe du parent, dans le repère du parent, unitaire.
			 * @return L'angle, en radians.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtChildTwist(const NkRtQuat &refLocal, const NkRtQuat &local,
												 const NkVec3f &parentAxisLocal) noexcept;

			// ── 2. BORNER ET REPORTER ────────────────────────────────────────
			/**
			 * @brief La torsion admise a une articulation (radians), depuis la reference.
			 */
			struct NkRtTwistLimit {
					float32 minAngle = -3.14159265f; ///< Torsion minimale admise (radians).
					float32 maxAngle = 3.14159265f; ///< Torsion maximale admise (radians).
			};

			/**
			 * @brief Ce que NkRtLimitTwistCarry a fait.
			 */
			struct NkRtTwistCarry {
					float32 before = 0.f;  ///< la torsion de l'os avant (radians)
					float32 after = 0.f;   ///< apres : dans la borne
					float32 carried = 0.f; ///< ce que le parent a pris, autour de son axe
			};

			/**
			 * @brief Borne la torsion de l'os enfant (autour de l'axe de son parent) et reporte l'excédent sur le
			 * parent, qui tourne d'autant autour de cet axe. Le produit parentLocal * childLocal (l'orientation de
			 * l'enfant dans le repère du grand-parent) ne change pas. Dans la borne, rien n'est fait : les deux
			 * rotations sont rendues au bit près.
			 * @param parentLocal La rotation locale du parent ; modifiée en place.
			 * @param childLocal La rotation locale de l'enfant ; modifiée en place.
			 * @param childRef La rotation locale de référence de l'enfant.
			 * @param parentAxisLocal L'axe du parent, dans le repère du parent, unitaire.
			 * @param limit La torsion admise.
			 * @return Ce qui a été fait : la torsion de l'enfant avant et après, et ce que le parent a pris.
			 * @ingroup NKAnima
			 */
			NkRtTwistCarry NkRtLimitTwistCarry(NkRtQuat &parentLocal, NkRtQuat &childLocal, const NkRtQuat &childRef,
											   const NkVec3f &parentAxisLocal, const NkRtTwistLimit &limit) noexcept;

			/**
			 * @brief L'inverse : borne la torsion d'un os autour de son axe et rend l'excédent à son enfant.
			 * Pour un squelette dont l'os ne se tord jamais (la pronation est portée par la main, l'avant-bras ne fait
			 * que plier) et qu'une IK a tordu. L'os tourne en sens inverse autour de son axe, l'enfant d'autant dans
			 * l'autre sens ; le produit boneLocal * childLocal ne change pas : l'enfant garde son orientation dans le
			 * monde, et sa place s'il est attaché sur l'axe de l'os.
			 * @param boneLocal La rotation locale de l'os ; modifiée en place.
			 * @param childLocal La rotation locale de l'enfant ; modifiée en place.
			 * @param boneRef La rotation locale de référence de l'os.
			 * @param boneAxisLocal L'axe de l'os, dans son propre repère, unitaire.
			 * @param limit La torsion admise.
			 * @return `before` et `after` : la torsion de l'os ; `carried` : ce que l'enfant a pris.
			 * @ingroup NKAnima
			 */
			NkRtTwistCarry NkRtLimitTwistToChild(NkRtQuat &boneLocal, NkRtQuat &childLocal, const NkRtQuat &boneRef,
												 const NkVec3f &boneAxisLocal, const NkRtTwistLimit &limit) noexcept;

			// ── 3. REPARTIR : LES OS DE TORSION ───────────────────────────────
			/**
			 * @brief La façon dont une chaîne de torsion répartit la torsion le long de l'os.
			 * @ingroup NKAnima
			 */
			enum NkRtTwistMode : uint32 {
				NK_RtTwistMode_Follow_Child =
					0u, ///< la torsion de l'os SUIVANT se repartit de l'origine (0) au bout (1)
				NK_RtTwistMode_Hold_Parent =
					1u, ///< la torsion de l'os lui-meme est retenue a l'origine (-1), entiere au bout (0)
			};

			/**
			 * @brief Le nombre maximal de stations le long d'un os tordu (les tableaux de NkRtTwistChain ont cette
			 *        taille).
			 */
			constexpr uint32 kNkRtTwistMaxStations = 8u;

			/**
			 * @brief Une chaine de torsion sur un os. Les STATIONS sont des points de l'axe de
			 * l'os, a la fraction `s` de sa longueur (0 : son origine, 1 : son bout) ;
			 * chacune est un os de torsion, SAUF la station de l'os lui-meme (`self`),
			 * qui ne tourne pas : s = 0 en FOLLOW_CHILD, s = 1 en HOLD_PARENT.
			 */
			struct NkRtTwistChain {
					NkRtTwistMode mode = NK_RtTwistMode_Follow_Child; ///< Quel bout de l'os garde sa torsion.
					uint32 count = 0;					   ///< le nombre de stations, l'os compris
					float32 s[kNkRtTwistMaxStations] = {}; ///< leur place le long de l'os, croissante
					/// @brief La PART de la torsion que porte la peau de chaque station : 0, elle
					/// reste avec le parent de l'os ; 1, elle tourne de toute la torsion.
					float32 a[kNkRtTwistMaxStations] = {};
					uint32 self = 0; ///< le rang de la station de l'os lui-meme
			};

			/**
			 * @brief Une chaîne à `twistBones` os de torsion, régulièrement placés.
			 * Suivre l'enfant : l'os à 0, puis 1/n, 2/n... 1. Retenir le parent : 0, 1/n... (n-1)/n, puis l'os à 1.
			 * @param mode La façon de répartir.
			 * @param twistBones Le nombre d'os de torsion, de 1 à kNkRtTwistMaxStations - 1.
			 * @param jointKeepsShare false : les stations portent toute la torsion (parts 0, 1/n... 1) et
			 * l'articulation au bout ne voit plus aucun saut ; true : l'articulation garde sa part et n os de torsion
			 *                        font n + 1 sauts égaux, pour une peau dont l'articulation a été faite pour
			 * absorber une torsion.
			 * @return La chaîne.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkRtTwistChain NkRtMakeTwistChain(NkRtTwistMode mode, uint32 twistBones,
															bool jointKeepsShare = false) noexcept;

			/**
			 * @brief De combien la station `k` tourne autour de l'axe de l'os, dans le repère de l'os : a_k * twist
			 * pour suivre l'enfant, -(1 - a_k) * twist pour retenir le parent.
			 * @param chain La chaîne.
			 * @param k Le rang de la station.
			 * @param twist La torsion à répartir, en radians.
			 * @return L'angle, en radians ; 0 pour la station de l'os lui-même.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtTwistStationAngle(const NkRtTwistChain &chain, uint32 k, float32 twist) noexcept;

			/**
			 * @brief La part de la torsion que la peau suit à la fraction `s` de l'os, linéaire entre les stations qui
			 *        encadrent `s`.
			 * Le banc s'en sert pour dire qu'une torsion est répartie ; sans os de torsion la part saute de 0 à 1.
			 * @param chain La chaîne.
			 * @param s La place le long de l'os, de 0 (origine) à 1 (bout).
			 * @return La part, de 0 (la peau reste avec le parent de l'os) à 1 (elle tourne de toute la torsion).
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtTwistSkinShare(const NkRtTwistChain &chain, float32 s) noexcept;

			/**
			 * @brief Le plus grand saut de torsion entre deux voisins le long de la chaîne : ce qu'une peau attachée à
			 * ces stations doit absorber sur un seul intervalle. C'est la mesure d'un banc : elle lit les angles posés,
			 * elle ne les suppose pas. Sans chaîne, ou avec des stations qui ne tournent pas, le saut est la torsion
			 * entière.
			 * @param chain La chaîne.
			 * @param twist La torsion à répartir, en radians.
			 * @param stationAngle L'angle réel de chaque station autour de l'axe, dans le repère de l'os (celui de l'os
			 *                     lui-même est ignoré).
			 * @return Le saut signé, en radians.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtTwistMaxStep(const NkRtTwistChain &chain, float32 twist,
												   const float32 *stationAngle) noexcept;

			/**
			 * @brief Répartit le poids de peau d'un sommet : son poids sur `boneJoint` est partagé entre les deux
			 * stations qui encadrent sa place `s` le long de l'os. S'il faut plus de cases qu'il n'y en a, les plus
			 * faibles influences sont fondues dans la plus forte : la somme des poids est gardée.
			 * @param joints Les joints des influences du sommet ; modifiés en place.
			 * @param weights Les poids des influences (poids nul : case libre) ; modifiés en place.
			 * @param influenceCount Le nombre de cases.
			 * @param boneJoint Le joint de l'os tordu.
			 * @param s La place du sommet le long de l'os, de 0 à 1.
			 * @param chain La chaîne.
			 * @param stationJoint L'indice de joint de chaque station (celui de l'os à `chain.self`).
			 * @return Le poids déplacé hors de sa station (0 : rien perdu).
			 * @ingroup NKAnima
			 */
			float32 NkRtTwistReweight(uint32 *joints, float32 *weights, uint32 influenceCount, uint32 boneJoint,
									  float32 s, const NkRtTwistChain &chain, const uint32 *stationJoint) noexcept;

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTTWIST_H__
