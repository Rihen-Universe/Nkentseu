/**
 * @file NkXrInput.h
 * @brief Les entrées XR par actions (intentions liées au matériel par le backend), et les mains suivies.
 * @details Les entrées XR par ACTIONS : l'application déclare des intentions
 *            (« sélectionner », « attraper », « se déplacer »), jamais des touches ni
 *            des boutons de manette. C'est le backend qui lie l'intention au matériel.
 *
 *          Caractéristiques :
 *            - Le lien action → matériel passe par un USAGE sémantique (enum) et non
 *              par des chemins-chaînes façon OpenXR (« /user/hand/... ») : à l'étage 0
 *              il n'y a rien à parser, le simulateur mappe l'enum sur souris/clavier,
 *              et l'étage 2 traduira l'enum vers les chemins des profils d'interaction
 *              la traduction vivra dans LE backend OpenXR, pas dans les apps.
 *            - États à la OpenXR (valeur + changé-depuis-la-dernière-sync + actif) :
 *              « changé » est ce qui distingue un front d'un niveau, et c'est ce dont
 *              un jeu a besoin pour un clic : le fournir évite à chaque app de
 *              re-bricoler sa détection de front.
 * @ingroup NKXR
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_XR_NKXRINPUT_H__
#define __NKENTSEU_XR_NKXRINPUT_H__

#include "NKXR/NkXrTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace xr {

		// ── Type de la valeur portée par une action ──────────────────────────
		/**
		 * @enum NkXrActionType
		 * @brief Le type de la valeur portée par une action : booléen, flottant, vecteur 2D, pose, ou vibration
		 * (sortie).
		 * @ingroup NKXR
		 */
		enum class NkXrActionType : uint8 {
			NK_XrActionType_Bool = 0, ///< Bouton : vrai ou faux.
			NK_XrActionType_Float = 1, ///< Axe : un nombre (gâchette).
			NK_XrActionType_Vec2 = 2, ///< Deux axes : un stick.
			NK_XrActionType_Pose = 3, ///< Position et orientation.
			NK_XrActionType_Haptic = 4, ///< Sortie : vibration de la manette.
		};

		// ── Usage sémantique : ce que l'action VEUT DIRE ─────────────────────
		// Convention de mains : les usages SANS suffixe désignent la main
		// DROITE (la dominante par défaut), ceux en _LEFT la gauche. MOVE et
		// MENU restent à gauche : le schéma VR classique : la droite agit, la
		// gauche déplace. Les deux mains sont servies à égalité : un pupitre
		// de train, un volant ou un levier se manipulent à DEUX mains.
		/**
		 * @enum NkXrActionUsage
		 * @brief L'usage sémantique d'une action, ce qu'elle VEUT DIRE ; le backend le lie au matériel.
		 *   Sans suffixe : main droite (MOVE et MENU : main gauche) ; _LEFT : main gauche.
		 * @ingroup NKXR
		 */
		enum class NkXrActionUsage : uint8 {
			NK_XrActionUsage_Select = 0,	///< Le « clic » principal (gâchette droite).
			NK_XrActionUsage_Grab = 1,		///< Attraper (grip droit).
			NK_XrActionUsage_Menu = 2,		///< Bouton menu/système (gauche).
			NK_XrActionUsage_Move = 3,		///< Locomotion 2D (stick gauche).
			NK_XrActionUsage_Aim_Pose = 4,	///< Pose de visée de la main droite.
			NK_XrActionUsage_Grip_Pose = 5, ///< Pose de la paume de la main droite.
			NK_XrActionUsage_Haptic = 6,	///< Vibration de la manette droite.
			// ── Main GAUCHE (symétrique) ─────────────────────────────────
			NK_XrActionUsage_Select_Left = 7, ///< Le « clic » principal, main gauche.
			NK_XrActionUsage_Grab_Left = 8, ///< Attraper, main gauche.
			NK_XrActionUsage_Aim_Pose_Left = 9, ///< Pose de visée de la main gauche.
			NK_XrActionUsage_Grip_Pose_Left = 10, ///< Pose de la paume de la main gauche.
			NK_XrActionUsage_Haptic_Left = 11, ///< Vibration de la manette gauche.
			NK_XrActionUsage_Move_Right = 12, ///< Stick droit (rotation/regard).
		};

		// Handle opaque ; 0 = invalide (comme partout dans le moteur).
		/**
		 * @typedef NkXrActionHandle
		 * @brief Le handle opaque d'une action : indice + 1 dans son jeu ; 0 (NK_XR_ACTION_INVALID) = invalide.
		 */
		using NkXrActionHandle = uint32;

		/** @brief Le handle d'action invalide (0). */
		inline constexpr NkXrActionHandle NK_XR_ACTION_INVALID = 0u;

		/**
		 * @struct NkXrActionDesc
		 * @brief La déclaration d'une action : nom (journal seulement), type de valeur et usage sémantique.
		 * @ingroup NKXR
		 */
		struct NkXrActionDesc {
				const char *name = ""; ///< Diagnostic/journal uniquement.
				NkXrActionType type = NkXrActionType::NK_XrActionType_Bool; ///< Type de la valeur.
				NkXrActionUsage usage = NkXrActionUsage::NK_XrActionUsage_Select; ///< Ce que l'action veut dire.
		};

		// ── États rendus par la session après SyncActions ────────────────────
		/**
		 * @struct NkXrActionStateBool
		 * @brief L'état d'une action booléenne après SyncActions : valeur, basculée depuis la sync précédente, liée,
		 * instant du dernier changement.
		 * @ingroup NKXR
		 */
		struct NkXrActionStateBool {
				bool current = false; ///< Valeur à la dernière sync.
				bool changed = false; ///< A basculé depuis la sync précédente.
				bool active = false;  ///< Une source matérielle est liée.
				NkXrTime lastChangeTime = 0; ///< Instant du dernier changement.
		};

		/**
		 * @struct NkXrActionStateFloat
		 * @brief L'état d'une action flottante après SyncActions : valeur, changée depuis la sync précédente, liée.
		 * @ingroup NKXR
		 */
		struct NkXrActionStateFloat {
				float32 current = 0.f; ///< Valeur à la dernière sync.
				bool changed = false; ///< A changé depuis la sync précédente.
				bool active = false; ///< Une source matérielle est liée.
		};

		/**
		 * @struct NkXrActionStateVec2
		 * @brief L'état d'une action 2D (stick) après SyncActions : valeur, changée depuis la sync précédente, liée.
		 * @ingroup NKXR
		 */
		struct NkXrActionStateVec2 {
				NkVec2f current{0.f, 0.f}; ///< Valeur à la dernière sync.
				bool changed = false; ///< A changé depuis la sync précédente.
				bool active = false; ///< Une source matérielle est liée.
		};

		// ── Vraies mains (hand tracking, sans manettes) ──────────────────────
		// 26 articulations par main : la disposition standard d'OpenXR
		// (XR_EXT_hand_tracking) : 0=paume, 1=poignet, puis 5 doigts de la
		// base à l'ongle. Reprise telle quelle : le jour venu, un maillage de
		// main squelettique se skinne directement dessus.
		/** @brief Le nombre d'articulations d'une main suivie (26, disposition de XR_EXT_hand_tracking). */
		inline constexpr uint32 NK_XR_HAND_JOINT_COUNT = 26u;

		/**
		 * @enum NkXrHandSide
		 * @brief La main suivie : gauche (0) ou droite (1).
		 * @ingroup NKXR
		 */
		enum class NkXrHandSide : uint8 {
			NK_XrHandSide_Left = 0, ///< Main gauche.
			NK_XrHandSide_Right = 1, ///< Main droite.
		};

		/**
		 * @struct NkXrHandJoint
		 * @brief Une articulation de main suivie : position, orientation, rayon (mètres) et validité.
		 * @ingroup NKXR
		 */
		struct NkXrHandJoint {
				NkVec3f position{0.f, 0.f, 0.f}; ///< Position de l'articulation.
				NkQuatf orientation{}; ///< Orientation de l'articulation.
				float32 radius = 0.f; ///< Rayon de l'articulation (mètres).
				bool valid = false; ///< Le tracking a fourni l'articulation.
		};

		/**
		 * @struct NkXrHand
		 * @brief Une main suivie : vue ou non par le tracking, et ses 26 articulations (disposition de
		 * XR_EXT_hand_tracking).
		 * @ingroup NKXR
		 */
		struct NkXrHand {
				bool active = false; ///< La main est vue par le tracking.
				NkXrHandJoint joints[NK_XR_HAND_JOINT_COUNT]{}; ///< Les articulations, dans l'ordre d'OpenXR.
		};

		// ── Jeu d'actions : le paquet que l'app déclare puis attache ─────────
		// Un seul jeu attachable à l'étage 0 : les jeux multiples d'OpenXR
		// (par contexte de gameplay) viendront quand un besoin réel les
		// justifiera : les empiler aujourd'hui serait de l'architecture morte.
		/**
		 * @class NkXrActionSet
		 * @brief Le jeu d'actions que l'application déclare puis attache à la session ; on n'y retire jamais rien.
		 * @note Le détail : Docs/reference/fr/NKXR/NkXrActionSet.md
		 * @ingroup NKXR
		 */
		class NkXrActionSet {
			public:
				/**
				 * @fn CreateAction
				 * @brief Ajoute une action au jeu.
				 * @param desc La déclaration de l'action (copiée).
				 * @return Le handle de l'action : son indice + 1, stable.
				 */
				NkXrActionHandle CreateAction(const NkXrActionDesc &desc) {
					mActions.PushBack(desc);

					// Le handle est l'index + 1 : stable car un jeu d'actions
					// est déclaratif : on n'y retire jamais rien.
					return NkXrActionHandle(mActions.Size());
				}

				/**
				 * @fn Count
				 * @brief Le nombre d'actions déclarées.
				 * @return Le nombre d'actions.
				 */
				uint32 Count() const noexcept {
					return uint32(mActions.Size());
				}

				/**
				 * @fn Data
				 * @brief Les déclarations, dans l'ordre des handles.
				 * @return Un pointeur sur la première déclaration (valide jusqu'au prochain CreateAction), ou nullptr
				 * si le jeu est vide.
				 */
				const NkXrActionDesc *Data() const noexcept {
					return mActions.Size() ? &mActions[0] : nullptr;
				}

				/**
				 * @fn Get
				 * @brief La déclaration d'une action ; le handle doit être valide (voir IsValidHandle), il n'est pas
				 * vérifié.
				 * @param handle Le handle rendu par CreateAction.
				 * @return La déclaration de l'action.
				 */
				const NkXrActionDesc &Get(NkXrActionHandle handle) const {
					return mActions[handle - 1u];
				}

				/**
				 * @fn IsValidHandle
				 * @brief Dit si un handle désigne une action de ce jeu.
				 * @param handle Le handle à vérifier.
				 * @return true si le handle est non nul et au plus égal au nombre d'actions.
				 */
				bool IsValidHandle(NkXrActionHandle handle) const noexcept {
					return handle != NK_XR_ACTION_INVALID && handle <= mActions.Size();
				}

			private:
				NkVector<NkXrActionDesc> mActions;
		};

	} // namespace xr
} // namespace nkentseu

#endif // __NKENTSEU_XR_NKXRINPUT_H__
