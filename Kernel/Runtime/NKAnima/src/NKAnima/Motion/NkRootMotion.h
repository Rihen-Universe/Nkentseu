/**
 * @file NkRootMotion.h
 * @brief Le mouvement de la racine d'un clip : l'extraire (translation et lacet autour du haut), le cumuler entre
 *        deux temps de lecture, et jouer la pose sur place.
 * @details LE MOUVEMENT DE LA RACINE (« root motion ») d'un clip
 *          (14/10/2026).
 *
 *          D'OU VIENT CE FICHIER. Un clip de marche avance : sa racine (le bassin) part de
 *          z = 0 et finit a z = 1,4 m. Un jeu veut l'inverse : le personnage joue sa marche
 *          SUR PLACE et c'est son controleur qui avance, de ce que le clip a parcouru. Noge
 *          le DECLARE (`NkAnimationClip::hasRootMotion`, `NkAnimator::applyRootMotion`,
 *          Engine/Noge/src/Noge/ECS/Components/Animation/NkAnimation.h l. 251 et 325) et
 *          aucun .cpp ne le lit ; NKAnima n'avait AUCUNE occurrence de « root motion »
 *          (mesure du 14/10). NKScena (un acteur qui marche le long d'un plan), Nogee et
 *          PV3DE (le patient qui fait trois pas) en ont besoin. C'est ici, sans graphe ni
 *          composant : un clip et deux temps donnent un deplacement.
 *
 *          LE MODELE. Le mouvement de la racine a l'instant t du clip est une transformation
 *          rigide M(t) = (lacet y(t) autour du haut, translation tau(t)) avec M(0) =
 *          identite :
 *            - h(t)   = l'ecart de l'origine de la racine depuis t = 0, reduit aux
 *                       composantes choisies (le plan du sol, et la verticale si demandee) ;
 *            - y(t)   = le lacet de la racine depuis t = 0 : la torsion autour du haut de
 *                       q(t) q(0)^-1, CUMULEE de cle en cle (un demi-tour sur place fait
 *                       bien 180 degres, un tour complet 360, pas 0) ;
 *            - la rotation se fait autour de la verticale de la racine au depart (c) :
 *                       M(t) x = R(y) (x - c) + c + h, soit tau = c + h - R(y) c.
 *          La pose « sur place » est M(t)^-1 o racine(t) : le bassin garde sa hauteur et
 *          son balancement, il perd son avance et son lacet (NkRootMotionStrip).
 *          Le DEPLACEMENT entre deux instants est M(t0)^-1 o M(t1) : dans le repere du
 *          personnage a t0 (un personnage tourne vers l'est avance vers l'est). Un clip qui
 *          boucle compose ses cycles entiers (NkRootMotionBetween prend des temps de
 *          LECTURE, non replies). Rien n'est suppose des reperes des os.
 *
 *          CE QUI N'EST PAS FAIT, et dit : le tangage et le roulis de la racine restent
 *          dans la pose (un personnage ne s'incline pas par son controleur) ; le
 *          mouvement de la racine d'un clip pose dans un autre (NLA) n'est pas cumule.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKROOTMOTION_H__
#define __NKENTSEU_NKANIMA_NKROOTMOTION_H__

#include "NKAnima/Clip/NkAnimation.h"

namespace nkentseu {
	namespace anim {

		// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────────
		/**
		 * @brief Les mutations des bancs : un défaut volontaire, allumé dans le même binaire, que le banc doit voir (le
		 *        négatif).
		 * Hors des bancs, la valeur reste NK_RootMotionMutation_None.
		 * @ingroup NKAnima
		 */
		enum NkRootMotionMutation : uint32 {
			NK_RootMotionMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
			NK_RootMotionMutation_No_Wrap =
				1u << 0, ///< boucle : les cycles ne sont pas composes (temps replies, difference brute)
			NK_RootMotionMutation_World_Frame =
				1u << 1, ///< le deplacement n'est pas tourne dans le repere du personnage a t0
			NK_RootMotionMutation_Strip_Off = 1u << 2, ///< la pose sur place garde le mouvement de la racine
			NK_RootMotionMutation_Yaw_Wrapped =
				1u << 3, ///< le lacet n'est pas cumule de cle en cle (il se replie a +-180 degres)
		};

		/**
		 * @brief Allume des mutations (bancs seulement) pour tout le processus.
		 * @param bits Une combinaison de NkRootMotionMutation ; 0 les éteint toutes.
		 * @note État global, sans verrou : à poser avant de lancer les fils qui lisent le mouvement de la racine.
		 * @ingroup NKAnima
		 */
		void NkRootMotionSetMutations(uint32 bits) noexcept;
		/**
		 * @brief Les mutations allumées.
		 * @return La combinaison de NkRootMotionMutation en vigueur (0 hors des bancs).
		 * @ingroup NKAnima
		 */
		[[nodiscard]] uint32 NkRootMotionMutations() noexcept;

		/**
		 * @brief Ce que le mouvement de la racine extrait du clip : l'os, le plan, le lacet.
		 * @ingroup NKAnima
		 */
		struct NkRootMotionSettings {
				int32 bone = -1;		///< l'os qui porte le mouvement ; -1 : la premiere racine du clip
				bool horizontal = true; ///< le deplacement dans le plan du sol
				bool vertical = false;	///< le deplacement le long du haut (un escalier) ; faux : il reste dans la pose
				bool yaw = true;		///< le lacet autour du haut
				NkVec3f up = {0.f, 1.f, 0.f}; ///< La direction du haut.
		};

		/**
		 * @brief Une transformation rigide autour du haut : x -> R(yaw) x + translation.
		 */
		struct NkRootMotionDelta {
				NkVec3f translation = {0.f, 0.f, 0.f}; ///< Déplacement.
				float32 yaw = 0.f; ///< radians, sens direct autour du haut
		};

		/**
		 * @brief L'os qui porte le mouvement : celui du réglage, sinon la première racine du clip.
		 * @param clip Le clip.
		 * @param settings Les réglages.
		 * @return L'indice de l'os, ou -1 si le clip n'a pas de piste pour lui.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] int32 NkRootMotionBone(const NkAnimationClip &clip, const NkRootMotionSettings &settings);

		/**
		 * @brief M(t) : le mouvement de la racine à l'instant t du clip, depuis t = 0.
		 * @param clip Le clip.
		 * @param t L'instant, en secondes, borné à [0, durée].
		 * @param settings Les réglages.
		 * @param out Reçoit le mouvement.
		 * @return false si le clip n'a pas de racine animée.
		 * @ingroup NKAnima
		 */
		bool NkRootMotionAt(const NkAnimationClip &clip, float32 t, const NkRootMotionSettings &settings,
							NkRootMotionDelta &out);

		/**
		 * @brief Le déplacement entre deux temps de lecture, dans le repère du personnage à `elapsed0`.
		 * Un clip qui boucle compose ses cycles ; un clip qui ne boucle pas s'arrête à ses bornes.
		 * @param clip Le clip.
		 * @param elapsed0 Le temps de lecture de départ, en secondes, non replié (il croît avec le temps joué).
		 * @param elapsed1 Le temps de lecture d'arrivée, en secondes ; plus petit que `elapsed0` (lecture à rebours),
		 * le résultat est l'inverse.
		 * @param settings Les réglages.
		 * @return Le déplacement.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] NkRootMotionDelta NkRootMotionBetween(const NkAnimationClip &clip, float32 elapsed0,
															float32 elapsed1, const NkRootMotionSettings &settings);

		/**
		 * @brief La composition : `a` puis `b`, `b` étant dit dans le repère d'arrivée de `a`.
		 * @param a Le premier déplacement.
		 * @param b Le second déplacement.
		 * @param up L'axe du haut, unitaire.
		 * @return Le déplacement composé.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] NkRootMotionDelta NkRootMotionCompose(const NkRootMotionDelta &a, const NkRootMotionDelta &b,
															const NkVec3f &up);
		/**
		 * @brief L'inverse : Compose(d, Inverse(d)) est l'identité.
		 * @param d Le déplacement.
		 * @param up L'axe du haut, unitaire.
		 * @return Le déplacement inverse.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] NkRootMotionDelta NkRootMotionInverse(const NkRootMotionDelta &d, const NkVec3f &up);

		/**
		 * @brief Fait avancer un personnage (position et lacet du monde) d'un déplacement.
		 * @param d Le déplacement, dans le repère du personnage.
		 * @param up L'axe du haut, unitaire.
		 * @param position La position du personnage, dans le monde ; modifiée en place.
		 * @param yaw Le lacet du personnage, en radians ; modifié en place.
		 * @ingroup NKAnima
		 */
		void NkRootMotionApply(const NkRootMotionDelta &d, const NkVec3f &up, NkVec3f &position, float32 &yaw);

		/**
		 * @brief La pose sur place : la transformation de l'os racine devient M(t)^-1 o rootTransform.
		 * @param clip Le clip.
		 * @param t L'instant du clip, en secondes.
		 * @param settings Les réglages.
		 * @param rootTransform La transformation de l'os racine à l'instant t, telle que le clip la donne ; modifiée en
		 *                      place.
		 * @return false si le clip n'a pas de racine animée (rootTransform intact).
		 * @ingroup NKAnima
		 */
		bool NkRootMotionStrip(const NkAnimationClip &clip, float32 t, const NkRootMotionSettings &settings,
							   NkMat4f &rootTransform);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKROOTMOTION_H__
