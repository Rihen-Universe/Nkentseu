/**
 * @file NkRtChainTurn.h
 * @brief Une rotation répartie sur une chaîne d'os (le regard : le haut du tronc, le cou, la tête), en fonctions
 *        pures.
 * @details UNE ROTATION REPARTIE SUR UNE CHAINE D'OS (le regard :
 *          le haut du tronc, le cou, la tete) (13/10/2026).
 *
 *          D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE tourne la tete : pas la tete
 *          seule (un cou qui reste droit sous une tete qui pivote se voit tout de suite),
 *          mais un peu le haut du thorax, davantage le cou, le reste la tete. La regle etait
 *          ecrite a la main dans PV3DE (PvPoserHaut) ; NKAnima n'avait rien d'equivalent en
 *          temps reel. Elle est ici.
 *
 *          LA REGLE. La rotation voulue est dite en TROIS ANGLES autour de trois axes du
 *          MONDE (le lacet autour de la verticale, le tangage autour de l'axe lateral, le
 *          roulis autour de l'avant), composes dans cet ordre : R = R0 * R1 * R2. L'os `k`
 *          de la chaine en prend la part `shares[k]` : la rotation faite des trois angles
 *          MULTIPLIES par sa part -- pas une fraction de la rotation entiere (un quart de
 *          lacet et un quart de tangage, c'est ce qu'un cou fait). Cette rotation du monde
 *          est donnee a l'os comme si son parent etait encore dans sa pose de reference :
 *
 *                 local = parent^-1 * rotation * parent * reference
 *
 *          Autour d'UN seul axe les parts s'ajoutent exactement le long de la chaine (le
 *          dernier os a tourne de la somme des parts). Avec plusieurs angles, des fractions
 *          d'angles ne se composent pas exactement : le dernier os arrive a quelques degres
 *          de la rotation entiere (mesure dans le banc, TC2) -- c'est voulu, la tete ne vise
 *          rien, elle se tourne.
 *
 *          CE QUE CE FICHIER OFFRE, en fonctions pures, sans rien supposer des reperes :
 *            - NkRtTurnRotation    : la rotation du monde d'une part ;
 *            - NkRtTurnBoneInWorld : la rotation locale d'un os qui prend une rotation du monde ;
 *            - NkRtDistributeTurn  : la chaine entiere.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTCHAINTURN_H__
#define __NKENTSEU_NKANIMA_NKRTCHAINTURN_H__

#include "NKAnima/Realtime/NkRtMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief UNE ROTATION EN TROIS ANGLES (radians) autour de trois axes UNITAIRES du monde,
			 * composes dans l'ordre : R = R(axes[0], angles[0]) * R(axes[1], angles[1]) *
			 * R(axes[2], angles[2]).
			 */
			struct NkRtTurn {
					/// @brief Les trois axes unitaires du monde, dans l'ordre de composition.
					NkVec3f axes[3] = {{0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}};
					float32 angles[3] = {0.f, 0.f, 0.f}; ///< Les trois angles, en radians.
			};

			/**
			 * @brief La rotation du monde de la part `share` : les trois angles de `turn` multipliés par elle, composés
			 * dans l'ordre R0 * R1 * R2.
			 * @param turn Les trois axes du monde et leurs angles (radians).
			 * @param share La part prise (1 : la rotation entière).
			 * @return La rotation du monde de cette part.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkRtQuat NkRtTurnRotation(const NkRtTurn &turn, float32 share = 1.f) noexcept;

			/**
			 * @brief La rotation locale d'un os qui prend une rotation du monde, son parent étant orienté
			 * `parentWorld`. Elle vaut parentWorld^-1 * worldRotation * parentWorld * local.
			 * @param parentWorld L'orientation du parent dans le monde (pose de référence).
			 * @param worldRotation La rotation du monde à donner à l'os.
			 * @param local La rotation locale de référence de l'os.
			 * @return La nouvelle rotation locale.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] NkRtQuat NkRtTurnBoneInWorld(const NkRtQuat &parentWorld, const NkRtQuat &worldRotation,
													   const NkRtQuat &local) noexcept;

			/**
			 * @brief Répartit la rotation `turn` sur une chaîne d'os, de la base vers le bout.
			 * Autour d'un seul axe, les parts s'ajoutent exactement le long de la chaîne ; avec plusieurs angles, le
			 * dernier os arrive à quelques degrés de la rotation entière (voulu : la tête se tourne, elle ne vise
			 * rien).
			 * @param turn Les trois axes du monde et leurs angles.
			 * @param shares La part de chaque os (`count` valeurs).
			 * @param parentWorld L'orientation du parent de chaque os dans la pose de référence (`count` valeurs).
			 * @param refLocal La rotation locale de référence de chaque os (`count` valeurs).
			 * @param count Le nombre d'os de la chaîne.
			 * @param outLocal Reçoit la rotation locale de chaque os (`count` valeurs).
			 * @note Sans angle (les trois à zéro), ou pour une part nulle, l'os reçoit sa référence au bit près.
			 * @ingroup NKAnima
			 */
			void NkRtDistributeTurn(const NkRtTurn &turn, const float32 *shares, const NkRtQuat *parentWorld,
									const NkRtQuat *refLocal, uint32 count, NkRtQuat *outLocal) noexcept;

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTCHAINTURN_H__
