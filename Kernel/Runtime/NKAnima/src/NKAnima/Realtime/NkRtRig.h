/**
 * @file NkRtRig.h
 * @brief Le squelette vu par la physique d'animation en temps réel : ordre en profondeur et sous-arbres, mutations
 *        des bancs, humanoïde d'essai.
 * @details Une vue construite UNE fois (a l'installation du personnage) depuis les parents
 *          et les noms : l'ordre en profondeur (prefixe), la fin du sous-arbre de chaque
 *          joint, le premier enfant. C'est ce qui permet aux solveurs de ne recalculer, a
 *          chaque image, que le SOUS-ARBRE d'un joint qu'ils viennent de tourner, au lieu
 *          de toute la pose : le cout par image reste proportionnel a ce qui change.
 *
 *          Conventions (les memes que NkSkeletonDef et le clip) :
 *            world[j] = world[parent(j)] * local[j]   (une racine : world = local) ;
 *            unites : le metre ; le haut : +Y sauf reglage contraire des solveurs.
 *
 *          Pour les bancs, les demos et un premier essai sans actif : un HUMANOIDE D'ESSAI
 *          fabrique par le calcul (1,75 m, de face vers +Z, une queue de cheval de quatre
 *          os pour le mouvement secondaire), avec, sur demande, des rotations de repos
 *          quelconques -- les solveurs ne doivent rien supposer des reperes des os.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTRIG_H__
#define __NKENTSEU_NKANIMA_NKRTRIG_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief La vue d'un squelette, construite une fois depuis les parents et les noms : l'ordre en profondeur
			 *        (préfixe), la fin du sous-arbre de chaque joint, le premier enfant.
			 * Elle permet aux solveurs de ne recalculer à chaque image que le sous-arbre du joint qu'ils viennent de
			 * tourner. Conventions : world[j] = world[parent(j)] * local[j] (une racine : world = local) ; le mètre ;
			 * le haut +Y. Lecture seule après Build : partageable entre fils.
			 * @ingroup NKAnima
			 */
			class NkRtRig {
				public:
					/**
					 * @brief Construit la vue.
					 * @param parents L'indice du parent de chaque joint (-1 pour une racine) ; copié.
					 * @param count Le nombre de joints.
					 * @param names Optionnel (nullptr) : le nom de chaque joint ; copié.
					 * @return false si un parent est hors bornes ou si la hiérarchie a un cycle.
					 */
					bool Build(const int32 *parents, uint32 count, const char *const *names = nullptr);

					/**
					 * @brief Le nombre de joints.
					 * @return Le nombre posé par Build.
					 */
					[[nodiscard]] uint32 Count() const noexcept {
						return (uint32)mParent.Size();
					}

					/**
					 * @brief Le parent d'un joint.
					 * @param j L'indice du joint.
					 * @return L'indice du parent, ou -1 (racine, ou `j` hors bornes).
					 */
					[[nodiscard]] int32 Parent(uint32 j) const noexcept {
						return j < Count() ? mParent[j] : -1;
					}

					/**
					 * @brief Le premier enfant d'un joint, dans l'ordre des indices.
					 * @param j L'indice du joint.
					 * @return L'indice de l'enfant, ou -1.
					 */
					[[nodiscard]] int32 FirstChild(uint32 j) const noexcept {
						return j < Count() ? mFirstChild[j] : -1;
					}

					/**
					 * @brief Le nombre d'enfants directs d'un joint.
					 * @param j L'indice du joint.
					 * @return Le nombre ; 0 hors bornes.
					 */
					[[nodiscard]] uint32 ChildCount(uint32 j) const noexcept {
						return j < Count() ? mChildCount[j] : 0u;
					}

					/**
					 * @brief L'ordre en profondeur (préfixe) : un joint, puis tout son sous-arbre.
					 * @return Count() indices, possédés par la vue.
					 */
					[[nodiscard]] const uint32 *Order() const noexcept {
						return mOrder.Data();
					}

					/**
					 * @brief Le rang d'un joint dans Order().
					 * @param j L'indice du joint (non vérifié).
					 * @return Le rang.
					 */
					[[nodiscard]] uint32 OrderPos(uint32 j) const noexcept {
						return mPos[j];
					}

					/**
					 * @brief La fin (exclue) du sous-arbre d'un joint dans Order().
					 * @param j L'indice du joint (non vérifié).
					 * @return Le rang qui suit le dernier descendant.
					 */
					[[nodiscard]] uint32 SubtreeEnd(uint32 j) const noexcept {
						return mEnd[j];
					}

					/**
					 * @brief `a` est-il `j` ou un ancêtre de `j` ?
					 * @param j Le joint testé (non vérifié).
					 * @param a L'ancêtre supposé (non vérifié).
					 * @return true si `j` est dans le sous-arbre de `a`.
					 */
					[[nodiscard]] bool IsInSubtree(uint32 j, uint32 a) const noexcept {
						return mPos[j] >= mPos[a] && mPos[j] < mEnd[a];
					}

					/**
					 * @brief Le nom d'un joint.
					 * @param j L'indice du joint.
					 * @return Le nom, possédé par la vue ; "" sans noms ou hors bornes.
					 */
					[[nodiscard]] const char *Name(uint32 j) const noexcept {
						return j < (uint32)mNames.Size() ? mNames[j].CStr() : "";
					}

					/**
					 * @brief Le joint de ce nom, sans tenir compte de la casse.
					 * @param name Le nom cherché.
					 * @return L'indice du joint, ou -1.
					 */
					[[nodiscard]] int32 Find(const char *name) const noexcept;
					/**
					 * @brief Le premier joint dont le nom contient l'un des mots (casse ignorée) et se termine par l'un
					 * des suffixes (« .L », « _l »...).
					 * @param words Les mots cherchés.
					 * @param wordCount Le nombre de mots.
					 * @param suffixes Les suffixes admis.
					 * @param suffixCount Le nombre de suffixes ; 0 pour ne pas tester la fin du nom.
					 * @return L'indice du joint, ou -1.
					 */
					[[nodiscard]] int32 FindLike(const char *const *words, uint32 wordCount,
												 const char *const *suffixes, uint32 suffixCount) const noexcept;

					/**
					 * @brief Toute la pose, du local au monde.
					 * @param local La pose locale, Count() matrices.
					 * @param world Reçoit la pose monde, Count() matrices.
					 */
					void LocalToWorld(const math::NkMat4f *local, math::NkMat4f *world) const noexcept;
					/**
					 * @brief Recalcule les descendants de `j` (pas `j`) depuis leur local : à appeler après avoir
					 * changé le monde de `j`.
					 * @param j Le joint dont le monde a changé.
					 * @param local La pose locale.
					 * @param world La pose monde ; ses descendants de `j` sont réécrits.
					 */
					void RefreshDescendants(uint32 j, const math::NkMat4f *local, math::NkMat4f *world) const noexcept;
					/**
					 * @brief Toute la pose, du monde au local (inverse générale : hors de la boucle chaude).
					 * @param world La pose monde, Count() matrices.
					 * @param local Reçoit la pose locale, Count() matrices.
					 */
					void WorldToLocal(const math::NkMat4f *world, math::NkMat4f *local) const noexcept;

				private:
					NkVector<int32> mParent;
					NkVector<int32> mFirstChild;
					NkVector<uint32> mChildCount;
					NkVector<uint32> mOrder, mPos, mEnd;
					NkVector<NkString> mNames;
			};

			// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────
			/**
			 * @brief Les mutations des bancs : chaque critère des bancs a sa mutation, qui doit le faire rougir.
			 * Elles sont dans le code du produit (un entier comparé, rien d'autre) parce qu'une seconde construction
			 * pourrait différer par autre chose. Le produit ne les pose jamais : seuls les bancs appellent
			 * NkRtSetMutations.
			 * @ingroup NKAnima
			 */
			enum NkRtMutation : uint32 {
				NK_RtMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
				NK_RtMutation_Spring_Explicit = 1u << 0,	 ///< ressort : Euler explicite, sans sous-pas
				NK_RtMutation_Footik_No_Pelvis = 1u << 1,	 ///< IK des pieds : le bassin ne descend jamais
				NK_RtMutation_Footik_Off = 1u << 2,			 ///< IK des pieds : aucune correction
				NK_RtMutation_Ragdoll_From_Bind = 1u << 3,	 ///< ragdoll : demarre de la pose de REPOS
				NK_RtMutation_Ragdoll_No_Velocity = 1u << 4, ///< ragdoll : demarre a vitesse nulle
				NK_RtMutation_Getup_Snap = 1u << 5,			 ///< relevement : la fin saute (pas de recalage)
				NK_RtMutation_Cost = 1u << 6,				 ///< cout : ressort a 20 000 sous-pas par seconde de plus
				NK_RtMutation_Balance_Off = 1u << 7,		 ///< equilibre : aucun deplacement du bassin
				NK_RtMutation_Twist_No_Carry = 1u << 8, ///< torsion : l'excedent borne n'est pas reporte sur le parent
				NK_RtMutation_Twist_No_Spread =
					1u << 9, ///< torsion : les os de torsion ne tournent pas (rien n'est reparti)
				NK_RtMutation_Twist_Parent_Frame =
					1u << 10, ///< torsion : mesuree dans le repere du parent, pas dans celui de l'os
				NK_RtMutation_Twobone_No_Roll =
					1u << 11, ///< IK a charniere : l'os du haut ne roule pas (le milieu n'est plus une charniere)
				NK_RtMutation_Bend_No_Half = 1u
											 << 12, ///< os d'aide d'une articulation : il ne prend rien de la flexion
				NK_RtMutation_Mirror_Off =
					1u << 13, ///< miroir d'une pose (Blend/NkPoseMirror.h) : la rotation est rendue telle quelle
				NK_RtMutation_Turn_No_Spread =
					1u << 14, ///< rotation repartie sur une chaine (NkRtChainTurn.h) : le dernier os prend tout
				NK_RtMutation_Ease_Linear =
					1u << 15, ///< lois de temps (NkRtEase.h) : la secousse minimale devient une rampe droite
				NK_RtMutation_Layers_No_Weight = 1u << 16, ///< pile de couches de poses (Blend/NkPoseLayers.h) : le
														   ///< poids d'une couche est ignore (1 partout)
				NK_RtMutation_Gait_No_Stride = 1u << 17,   ///< cycle de marche (Motion/NkGaitCycle.h) : la foulee n'est
														   ///< pas retiree de la racine ni des pieds
			};

			/**
			 * @brief Allume des mutations (bancs seulement) pour tout le processus.
			 * @param bits Une combinaison de NkRtMutation ; 0 les éteint toutes.
			 * @note État global, sans verrou : à poser avant de lancer les fils qui lisent les solveurs.
			 * @ingroup NKAnima
			 */
			void NkRtSetMutations(uint32 bits) noexcept;
			/**
			 * @brief Les mutations allumées.
			 * @return La combinaison de NkRtMutation en vigueur (0 hors des bancs).
			 * @ingroup NKAnima
			 */
			[[nodiscard]] uint32 NkRtMutations() noexcept;

			/**
			 * @brief Une mutation est-elle allumée ?
			 * @param bit Une valeur de NkRtMutation.
			 * @return true si elle est allumée.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] inline bool NkRtMutated(uint32 bit) noexcept {
				return (NkRtMutations() & bit) != 0u;
			}

			// ── L'humanoide d'essai ───────────────────────────────────────────────
			/**
			 * @brief L'humanoïde d'essai fabriqué par le calcul, pour les bancs, les démos et un premier essai sans
			 * actif : 1,75 m, de face vers +Z, une queue de cheval de quatre os.
			 * @ingroup NKAnima
			 */
			struct NkRtTestHumanoid {
					NkVector<int32> parents; ///< Parent de chaque joint (-1 : racine).
					NkVector<math::NkMat4f> bindLocal; ///< Matrice locale de chaque joint au repos.
					NkVector<const char *> names; ///< Nom de chaque joint.
					/// @brief Les joints utiles aux bancs et aux demos.
					int32 hips = -1, spine = -1, chest = -1, neck = -1, head = -1;
					/// @brief Joints des bras (-1 : absent).
					int32 upperArmL = -1, foreArmL = -1, handL = -1, upperArmR = -1, foreArmR = -1, handR = -1;
					/// @brief Joints des jambes (-1 : absent).
					int32 thighL = -1, shinL = -1, footL = -1, toeL = -1, thighR = -1, shinR = -1, footR = -1,
						  toeR = -1;
					int32 tail0 = -1; ///< le premier os de la queue de cheval (4 os)
			};

			/**
			 * @brief Fabrique le personnage d'essai, debout, pieds au sol à y = 0.
			 * @param out Reçoit le squelette, sa pose de repos locale et ses noms (chaînes statiques).
			 * @param twistedBind true : chaque os reçoit une rotation de repos quelconque (positions du repos
			 * identiques), car les solveurs ne doivent rien supposer des repères des os.
			 * @ingroup NKAnima
			 */
			void NkRtMakeTestHumanoid(NkRtTestHumanoid &out, bool twistedBind = false);

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTRIG_H__
