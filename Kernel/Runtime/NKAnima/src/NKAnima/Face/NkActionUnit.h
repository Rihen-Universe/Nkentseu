// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKACTIONUNIT_H__
#define __NKENTSEU_NKANIMA_NKACTIONUNIT_H__
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKAnima/src/NKAnima/Face/NkActionUnit.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @Brief   Les 46 Action Units du Facial Action Coding System (Ekman & Friesen).
//
// POURQUOI CE FICHIER A CHANGE D'ADRESSE (Rodolf, 25/09/2026)
//   « le facial, que ce soit rig ou deformation ou calcul, c'est necessaire a
//     tout ce qui demande des personnages, des animaux, etc. qui ont des faces.
//     Donc ca doit vivre ou tous peuvent en profiter. »
//
//   Il vivait dans `Applications/PV3DE/`. Une APPLICATION est une FEUILLE du
//   graphe de dependances : rien ne peut dependre d'elle. Ce n'etait donc pas un
//   oubli de cablage si « rien ne reliait le calcul a la deformation » -- c'etait
//   une consequence de l'ADRESSE. Aucun branchement n'aurait pu la contourner.
//
//   NKAnima est SOUS NKRenderer (`NKRenderer.jenga` l. 34 declare en dependre) :
//   la deformation peut donc appeler ce calcul sans inverser aucune dependance.
//   Le sens du fil est fixe par le graphe : NKRenderer -> NKAnima, jamais
//   l'inverse.
//
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkActionUnit.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les Action Units du Facial Action Coding System (Ekman et Friesen) : leurs numéros, leur état courant et des
 *        préréglages d'émotions.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace anim {

		// =====================================================================
		// NkActionUnitId — 46 AU du Facial Action Coding System (Ekman & Friesen)
		// =====================================================================
		/**
		 * @brief Le numéro d'une Action Unit du FACS : la valeur de chaque énumérateur est le numéro FACS (AU1 à AU58).
		 * @note Les numéros absents du FACS (3, 8, 19...) n'ont pas d'énumérateur ; NK_ActionUnitId_Count vaut donc 59,
		 * pas le nombre d'énumérateurs.
		 * @ingroup NKAnima
		 */
		enum class NkActionUnitId : nk_uint8 {
			// ── Sourcils / front ──────────────────────────────────────────────
			NK_ActionUnitId_AU1 = 1, // Inner brow raise
			NK_ActionUnitId_AU2 = 2, // Outer brow raise
			NK_ActionUnitId_AU4 = 4, // Brow lowerer
			// ── Yeux / nez ────────────────────────────────────────────────────
			NK_ActionUnitId_AU5 = 5,   // Upper lid raiser
			NK_ActionUnitId_AU6 = 6,   // Cheek raiser
			NK_ActionUnitId_AU7 = 7,   // Lid tightener
			NK_ActionUnitId_AU9 = 9,   // Nose wrinkler
			NK_ActionUnitId_AU10 = 10, // Upper lip raiser
			// ── Bouche ────────────────────────────────────────────────────────
			NK_ActionUnitId_AU11 = 11, // Nasolabial deepener
			NK_ActionUnitId_AU12 = 12, // Lip corner puller (sourire)
			NK_ActionUnitId_AU13 = 13, // Cheek puffer
			NK_ActionUnitId_AU14 = 14, // Dimpler
			NK_ActionUnitId_AU15 = 15, // Lip corner depressor (tristesse)
			NK_ActionUnitId_AU16 = 16, // Lower lip depressor
			NK_ActionUnitId_AU17 = 17, // Chin raiser
			NK_ActionUnitId_AU18 = 18, // Lip pucker
			NK_ActionUnitId_AU20 = 20, // Lip stretcher (peur)
			NK_ActionUnitId_AU22 = 22, // Lip funneler
			NK_ActionUnitId_AU23 = 23, // Lip tightener
			NK_ActionUnitId_AU24 = 24, // Lip pressor
			NK_ActionUnitId_AU25 = 25, // Lips part
			NK_ActionUnitId_AU26 = 26, // Jaw drop
			NK_ActionUnitId_AU27 = 27, // Mouth stretch
			NK_ActionUnitId_AU28 = 28, // Lip suck
			// ── Yeux (fermeture) ──────────────────────────────────────────────
			NK_ActionUnitId_AU41 = 41, // Lid droop
			NK_ActionUnitId_AU42 = 42, // Slit
			NK_ActionUnitId_AU43 = 43, // Eyes closed
			NK_ActionUnitId_AU44 = 44, // Squint
			NK_ActionUnitId_AU45 = 45, // Blink
			NK_ActionUnitId_AU46 = 46, // Wink
			// ── Divers ────────────────────────────────────────────────────────
			NK_ActionUnitId_AU51 = 51, // Head turn left
			NK_ActionUnitId_AU52 = 52, // Head turn right
			NK_ActionUnitId_AU53 = 53, // Head up
			NK_ActionUnitId_AU54 = 54, // Head down
			NK_ActionUnitId_AU55 = 55, // Head tilt left
			NK_ActionUnitId_AU56 = 56, // Head tilt right
			NK_ActionUnitId_AU57 = 57, // Head forward
			NK_ActionUnitId_AU58 = 58, // Head back
			NK_ActionUnitId_Count
		};

		// =====================================================================
		// NkActionUnit — état courant d'un AU
		// =====================================================================
		/**
		 * @brief L'état courant d'une Action Unit : son intensité, la cible vers laquelle elle va, et sa vitesse.
		 * @ingroup NKAnima
		 */
		struct NkActionUnit {
				NkActionUnitId id = NkActionUnitId::NK_ActionUnitId_AU1;
				nk_float32 intensity = 0.f; // 0 (absent) → 1 (maximum FACS)
				nk_float32 target = 0.f;	// cible d'interpolation
				nk_float32 speed = 4.f;		// vitesse de transition (unités/s)

				/**
				 * @brief Fait avancer l'intensité vers la cible, à vitesse constante, sans la dépasser.
				 * @param dt Le temps écoulé, en secondes.
				 */
				void Update(nk_float32 dt) {
					nk_float32 diff = target - intensity;
					nk_float32 step = speed * dt;
					if (diff > 0.f)
						intensity = (diff < step) ? target : intensity + step;
					else
						intensity = (-diff < step) ? target : intensity - step;
				}
		};

		// =====================================================================
		// Présets FACS pour les émotions médicales courantes
		// Retourne un tableau de paires (AU, intensité cible)
		// =====================================================================
		/**
		 * @brief Une paire (Action Unit, intensité visée) d'un préréglage d'émotion (kAU_PainMild, kAU_Anxious...).
		 * @ingroup NKAnima
		 */
		struct NkAUPreset {
				NkActionUnitId au;
				nk_float32 intensity;
		};

		// Douleur légère (EVA 1–3)
		/**
		 * @brief Le préréglage « douleur légère » (EVA 1 à 3) : les unités d'action et leur intensité, de 0 à 1.
		 */
		inline constexpr NkAUPreset kAU_PainMild[] = {
			{NkActionUnitId::NK_ActionUnitId_AU4, 0.4f}, // froncement
			{NkActionUnitId::NK_ActionUnitId_AU6, 0.2f},
			{NkActionUnitId::NK_ActionUnitId_AU7, 0.3f},
			{NkActionUnitId::NK_ActionUnitId_AU25, 0.2f},
		};

		// Douleur sévère (EVA 7–10)
		/**
		 * @brief Le préréglage « douleur sévère » (EVA 7 à 10) : les unités d'action et leur intensité, de 0 à 1.
		 */
		inline constexpr NkAUPreset kAU_PainSevere[] = {
			{NkActionUnitId::NK_ActionUnitId_AU4, 0.9f},  {NkActionUnitId::NK_ActionUnitId_AU6, 0.7f},
			{NkActionUnitId::NK_ActionUnitId_AU7, 0.8f},  {NkActionUnitId::NK_ActionUnitId_AU9, 0.5f},
			{NkActionUnitId::NK_ActionUnitId_AU10, 0.4f}, {NkActionUnitId::NK_ActionUnitId_AU25, 0.6f},
			{NkActionUnitId::NK_ActionUnitId_AU43, 0.3f},
		};

		// Anxiété
		/**
		 * @brief Le préréglage « anxiété » : les unités d'action et leur intensité, de 0 à 1.
		 */
		inline constexpr NkAUPreset kAU_Anxious[] = {
			{NkActionUnitId::NK_ActionUnitId_AU1, 0.6f},  {NkActionUnitId::NK_ActionUnitId_AU2, 0.5f},
			{NkActionUnitId::NK_ActionUnitId_AU4, 0.3f},  {NkActionUnitId::NK_ActionUnitId_AU5, 0.7f},
			{NkActionUnitId::NK_ActionUnitId_AU20, 0.4f}, {NkActionUnitId::NK_ActionUnitId_AU26, 0.2f},
		};

		// Nausée
		/**
		 * @brief Le préréglage « nausée » : les unités d'action et leur intensité, de 0 à 1.
		 */
		inline constexpr NkAUPreset kAU_Nauseous[] = {
			{NkActionUnitId::NK_ActionUnitId_AU9, 0.6f},  {NkActionUnitId::NK_ActionUnitId_AU15, 0.5f},
			{NkActionUnitId::NK_ActionUnitId_AU16, 0.3f}, {NkActionUnitId::NK_ActionUnitId_AU17, 0.4f},
			{NkActionUnitId::NK_ActionUnitId_AU25, 0.3f},
		};

		// Épuisement
		/**
		 * @brief Le préréglage « épuisement » : les unités d'action et leur intensité, de 0 à 1.
		 */
		inline constexpr NkAUPreset kAU_Exhausted[] = {
			{NkActionUnitId::NK_ActionUnitId_AU41, 0.7f},
			{NkActionUnitId::NK_ActionUnitId_AU4, 0.2f},
			{NkActionUnitId::NK_ActionUnitId_AU15, 0.3f},
			{NkActionUnitId::NK_ActionUnitId_AU17, 0.3f},
		};

		// Neutre (tous à 0 — utilisé comme reset)
		/**
		 * @brief Le préréglage neutre : vide, toutes les unités à 0 ; sert à remettre le visage au repos.
		 */
		inline constexpr NkAUPreset kAU_Neutral[] = {};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKACTIONUNIT_H__
