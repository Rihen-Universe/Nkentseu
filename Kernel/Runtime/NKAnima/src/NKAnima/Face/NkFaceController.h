// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKFACECONTROLLER_H__
#define __NKENTSEU_NKANIMA_NKFACECONTROLLER_H__
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKAnima/src/NKAnima/Face/NkFaceController.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @Brief   Le CALCUL facial : Action Units -> poids de blendshapes.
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
 * @file NkFaceController.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le calcul facial : des Action Units (FACS) aux poids de blendshapes, avec clignement et regard automatiques.
 * @ingroup NKAnima
 */

#include "NKAnima/Face/NkActionUnit.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le lien d'une Action Unit vers un blendshape du maillage.
		 * @ingroup NKAnima
		 */
		struct NkBlendshapeBinding {
				NkActionUnitId au;
				nk_uint32 blendshapeIndex; // index dans le tableau de blendshapes du mesh
				nk_float32 weight;		   // facteur multiplicatif (1 par défaut)
		};

		// =====================================================================
		// NkFaceController
		// Gère les 46 Action Units et leur mapping vers les blendshapes du mesh.
		// Met à jour les intensités via interpolation, génère le vecteur final
		// de poids blendshapes à envoyer au GPU.
		// =====================================================================
		/**
		 * @brief Le contrôleur facial : les Action Units (indices 1 à 58), leur interpolation, et le vecteur final de
		 * poids de blendshapes à envoyer au GPU. Une instance par visage, utilisée depuis un seul fil.
		 * @ingroup NKAnima
		 */
		class NkFaceController {
			public:
				/**
				 * @brief Un contrôleur au repos : chaque unité d'action à l'intensité 0 et à la cible 0.
				 */
				NkFaceController();
				/**
				 * @brief Le destructeur par défaut : le contrôleur ne possède aucune ressource extérieure.
				 */
				~NkFaceController() = default;

				// ── Init ──────────────────────────────────────────────────────────
				/**
				 * @brief Dimensionne le vecteur de poids de blendshapes (remis à zéro).
				 * @param blendshapeCount Le nombre de blendshapes du maillage de la tête.
				 */
				void Init(nk_uint32 blendshapeCount);

				// ── Binding AU → blendshape ───────────────────────────────────────
				/**
				 * @brief Lie une Action Unit à un blendshape ; une même AU peut piloter plusieurs blendshapes.
				 * @param au L'Action Unit.
				 * @param blendshapeIndex L'indice du blendshape dans le tableau du maillage.
				 * @param weight Le facteur multiplicatif (1 par défaut).
				 */
				void BindAU(NkActionUnitId au, nk_uint32 blendshapeIndex, nk_float32 weight = 1.f);

				// ── Pilotage ──────────────────────────────────────────────────────

				/**
				 * @brief Applique un preset FACS : chaque paire AU et intensité devient une cible.
				 * @param preset Le tableau de paires AU et intensité.
				 * @param scale Le facteur appliqué aux intensités (1 par défaut).
				 */
				template <nk_usize N> void ApplyPreset(const NkAUPreset (&preset)[N], nk_float32 scale = 1.f) {
					for (nk_usize i = 0; i < N; ++i) {
						SetAUTarget(preset[i].au, preset[i].intensity * scale);
					}
				}

				/**
				 * @brief Ramène toutes les Action Units vers 0, avec un retour rapide (le preset vide, neutre).
				 */
				void ApplyNeutral();

				/**
				 * @brief La cible d'une Action Unit, atteinte par interpolation dans Update.
				 * @param au L'Action Unit ; hors de 1 à 58, l'appel est ignoré.
				 * @param target L'intensité visée, bornée à [0, 1].
				 */
				void SetAUTarget(NkActionUnitId au, nk_float32 target);

				/**
				 * @brief L'intensité d'une Action Unit, posée tout de suite (sans interpolation) ; la cible devient
				 * cette intensité.
				 * @param au L'Action Unit ; hors de 1 à 58, l'appel est ignoré.
				 * @param intensity L'intensité, bornée à [0, 1].
				 */
				void SetAUImmediate(NkActionUnitId au, nk_float32 intensity);

				/**
				 * @brief L'intensité courante d'une Action Unit.
				 * @param au L'Action Unit.
				 * @return L'intensité, de 0 à 1 ; 0 hors de 1 à 58.
				 */
				nk_float32 GetAUIntensity(NkActionUnitId au) const;

				// ── Systèmes automatiques ─────────────────────────────────────────

				/**
				 * @brief Active ou coupe le clignement automatique (joué dans Update).
				 * @param enabled true pour cligner.
				 */
				void SetBlinkEnabled(bool enabled) {
					mBlinkEnabled = enabled;
				}

				/**
				 * @brief Déclenche un clignement réflexe immédiat.
				 */
				void ForceBlink(); // clignement réflexe immédiat

				/**
				 * @brief La direction du regard.
				 * @param yawDeg Le lacet, en degrés, borné à [-30, 30].
				 * @param pitchDeg Le tangage, en degrés, borné à [-20, 20].
				 */
				void SetGazeDirection(nk_float32 yawDeg, nk_float32 pitchDeg);

				/**
				 * @brief Le lacet courant du regard, tel que borné par SetGazeDirection : il sert au décalage du regard
				 * dans le shader des yeux.
				 * @return Le lacet, en degrés.
				 */
				nk_float32 GetGazeYaw() const noexcept {
					return mGazeYaw;
				}

				/**
				 * @brief Le tangage courant du regard, tel que borné par SetGazeDirection.
				 * @return Le tangage, en degrés.
				 */
				nk_float32 GetGazePitch() const noexcept {
					return mGazePitch;
				}

				// ── Update ────────────────────────────────────────────────────────
				/**
				 * @brief Avance d'une image : interpolation des Action Units, clignement, puis calcul des poids de
				 * blendshapes.
				 * @param dt Le pas de temps, en secondes.
				 */
				void Update(nk_float32 dt);

				// ── Résultat GPU ──────────────────────────────────────────────────
				/**
				 * @brief Les poids de blendshapes calculés par le dernier Update.
				 * @return Un poids par blendshape (Init en fixe le nombre), possédés par l'instance.
				 */
				const NkVector<nk_float32> &GetBlendshapeWeights() const {
					return mBlendshapeWeights;
				}

			private:
				void SolveBlendshapes(); // recalcule mBlendshapeWeights depuis les AUs
				void UpdateBlink(nk_float32 dt);

				// ── AUs ───────────────────────────────────────────────────────────
				static constexpr nk_uint32 kAUCount = 58; // indices 1–58
				NkActionUnit mAUs[kAUCount];

				// ── Bindings ──────────────────────────────────────────────────────
				NkVector<NkBlendshapeBinding> mBindings;

				// ── Blendshapes résultants ────────────────────────────────────────
				NkVector<nk_float32> mBlendshapeWeights;
				nk_uint32 mBlendshapeCount = 0;

				// ── Clignement ────────────────────────────────────────────────────
				bool mBlinkEnabled = true;
				nk_float32 mBlinkTimer = 0.f;
				nk_float32 mBlinkInterval = 4.f; // secondes entre clignements
				nk_float32 mBlinkPhase = 0.f;	 // 0=ouvert, 0.5=fermé, 1=ouvert
				bool mBlinking = false;

				// ── Regard ────────────────────────────────────────────────────────
				nk_float32 mGazeYaw = 0.f;
				nk_float32 mGazePitch = 0.f;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKFACECONTROLLER_H__
