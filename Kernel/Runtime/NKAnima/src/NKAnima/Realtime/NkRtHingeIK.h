#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTHINGEIK_H__
#define __NKENTSEU_NKANIMA_NKRTHINGEIK_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkRtHingeIK.h — L'IK A DEUX OS DONT LE MILIEU RESTE UNE CHARNIERE
// (13/10/2026).
//
// D'OU VIENT CE FICHIER. Le corps du patient virtuel de PV3DE passe sur NKAnima
// (decision de Rodolf, 13/10). PV3DE avait sa propre IK des bras, ecrite pour
// qu'un coude ne fasse que PLIER ; NKAnima n'offrait que NkRtSolveTwoBone
// (NkFootIK.h), ecrite pour les jambes. La regle vient donc ici, et PV3DE
// l'appelle.
//
// CE QUI MANQUAIT. NkRtSolveTwoBone tourne l'os du haut, puis l'os du bas, chacun
// par le plus court chemin. Le bout arrive a la cible, mais l'os du bas a tourne
// autour d'un axe quelconque : un coude qui se tord ou qui plie de cote. Un coude
// (un genou) est une charniere.
//
// LA REGLE (NkRtSolveTwoBoneHinge) :
//   1. l'os du haut (`a`) tourne pour que le milieu (`b`) aille a sa place (loi
//      des cosinus, du cote de `poleDir`) ;
//   2. il ROULE autour de son axe (a -> b) pour amener le bout (`c`) dans le plan
//      (a, b, cible) -- c'est l'os du haut qui prend le roulis (un humerus tourne
//      sur son axe ; ses os de torsion le repartissent : NkRtTwist.h) ;
//   3. l'os du milieu ne fait plus que plier dans ce plan.
//
// Fonction pure, sur des matrices MONDE, sans rien supposer des reperes des os.
// =============================================================================

/**
 * @file NkRtHingeIK.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief L'IK à deux os dont le milieu reste une charnière : le coude ou le genou ne fait que plier, l'os du haut
 *        prend le roulis.
 * @ingroup NKAnima
 */

#include "NKAnima/Realtime/NkRtMath.h"
#include "NKAnima/Realtime/NkRtRig.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/// L'allonge par defaut : le bout ne va pas au-dela de 99,9 % de la longueur
			/// des deux os (un membre tendu a fond n'a plus de plan de flexion).
			constexpr float32 kNkRtHingeReach = 0.999f;

			/**
			 * @brief L'IK à deux os à charnière : tourne la chaîne a, b, c pour que `c` atteigne `target`, le milieu du
			 * côté de `poleDir`. L'os du haut tourne (loi des cosinus) puis roule autour de son axe pour amener le bout
			 * dans le plan (a, b, cible) ; l'os du milieu ne fait plus que plier dans ce plan.
			 * @param rig Le squelette (parents et topologie).
			 * @param local Les matrices locales des os ; lues pour rafraîchir les sous-arbres, jamais écrites.
			 * @param world Les matrices monde des os ; celles de `a`, `b` et de leurs sous-arbres sont réécrites.
			 * @param a L'os du haut (épaule, hanche).
			 * @param b L'os du milieu (coude, genou).
			 * @param c L'os du bout (poignet, cheville).
			 * @param target La cible du bout, dans le monde.
			 * @param poleDir La direction, dans le monde, du côté où le milieu doit plier.
			 * @param reach La part de la longueur des deux os au-delà de laquelle le bout ne va pas (0,999 par défaut :
			 * un membre tendu à fond n'a plus de plan de flexion).
			 * @return La distance restante entre le bout et la cible.
			 * @note `local` n'est pas mis à jour : l'appelant relit dans `world` la nouvelle place de `a` et de `b`.
			 * @ingroup NKAnima
			 */
			float32 NkRtSolveTwoBoneHinge(const NkRtRig &rig, const math::NkMat4f *local, math::NkMat4f *world,
										  uint32 a, uint32 b, uint32 c, const NkVec3f &target, const NkVec3f &poleDir,
										  float32 reach = kNkRtHingeReach);

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTHINGEIK_H__
