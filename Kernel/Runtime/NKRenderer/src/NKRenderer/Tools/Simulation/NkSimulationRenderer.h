/**
 * @file NkSimulationRenderer.h
 * @brief Ébauche du rendu des simulations (peau, yeux, larmes du patient virtuel PV3DE), pour une intégration
 *        future.
 * @details NKRenderer v4.0  (Tools/Simulation/)
 *
 *          Module de rendu pour simulations IA/émotionnelles.
 *          Stub pour intégration future :
 *            • PV3DE (Patient Virtuel 3D Émotif) : modèles de peau SSS, yeux, larmes
 *            • Simulation de foule
 *            • Agents émotifs (blush, pâleur, transpiration)
 *            • Déformations morphologiques (blend shapes)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSIMULATIONRENDERER_H__
#define __NKENTSEU_NKRENDERER_NKSIMULATIONRENDERER_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {

		class NkRender3D;
		class NkVFXSystem;

		// =========================================================================
		// Données émotionnelles (pour PV3DE)
		// =========================================================================
		/// @brief L'état émotionnel d'un agent.
		struct NkEmotionState {
				float32 anger = 0.f; ///< 0..1
				float32 joy = 0.f; ///< Joie.
				float32 sadness = 0.f; ///< Tristesse.
				float32 fear = 0.f; ///< Peur.
				float32 disgust = 0.f; ///< Dégoût.
				float32 surprise = 0.f; ///< Surprise.
				float32 pain = 0.f; ///< Douleur.
				float32 fatigue = 0.f; ///< Fatigue.
		};

		/// @brief Blend shapes (morph targets) d'un personnage
		struct NkBlendShapeState {
				/// @brief Expressions basiques FACS-inspiré
				float32 browInnerUp = 0.f;
				float32 browOuterUpL = 0.f; ///< Sourcil gauche levé vers l'extérieur.
				float32 browOuterUpR = 0.f; ///< Sourcil droit levé vers l'extérieur.
				float32 browDownL = 0.f; ///< Sourcil gauche baissé.
				float32 browDownR = 0.f; ///< Sourcil droit baissé.
				float32 eyeWideL = 0.f; ///< Œil gauche écarquillé.
				float32 eyeWideR = 0.f; ///< Œil droit écarquillé.
				float32 eyeSquintL = 0.f; ///< Œil gauche plissé.
				float32 eyeSquintR = 0.f; ///< Œil droit plissé.
				float32 eyeBlinkL = 0.f; ///< Clignement de l'œil gauche.
				float32 eyeBlinkR = 0.f; ///< Clignement de l'œil droit.
				float32 jawOpen = 0.f; ///< Ouverture de la mâchoire.
				float32 mouthSmileL = 0.f; ///< Sourire à gauche.
				float32 mouthSmileR = 0.f; ///< Sourire à droite.
				float32 mouthFrownL = 0.f; ///< Moue à gauche.
				float32 mouthFrownR = 0.f; ///< Moue à droite.
				float32 cheekPuffL = 0.f; ///< Joue gauche gonflée.
				float32 cheekPuffR = 0.f; ///< Joue droite gonflée.
				float32 noseSneerL = 0.f; ///< Retroussement gauche du nez.
				float32 noseSneerR = 0.f; ///< Retroussement droit du nez.
				float32 tongueOut = 0.f; ///< Langue tirée.
				float32 blush = 0.f;  ///< peau rougie
				float32 pallor = 0.f; ///< pâleur
				float32 sweat = 0.f;  ///< sueur (wet shader param)
				float32 tears = 0.f;  ///< larmes
		};

		// =========================================================================
		// NkSimulationRenderer
		// =========================================================================
		/// @brief Le rendu des foules et des visages d'une simulation.
		class NkSimulationRenderer {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkSimulationRenderer() = default;
				/// @brief Détruit le rendu.
				~NkSimulationRenderer();

				/// @brief Attache le rendu.
				/// @param device Le périphérique.
				/// @param r3d Le rendu 3D.
				/// @param vfx Les effets.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkRender3D *r3d, NkVFXSystem *vfx);
				/// @brief Libère les ressources.
				void Shutdown();

				// ── Personnage PV3DE ─────────────────────────────────────────────────
				/// @brief Soumet un personnage avec état émotionnel + blend shapes.
				/// Les blend shapes sont interpolés vers les valeurs cibles.
				void SubmitCharacter(NkMeshHandle mesh, NkMatInstHandle skinMaterial, const NkMat4f &transform,
									 const NkMat4f *boneMatrices, uint32 boneCount,
									 const NkBlendShapeState &blendShapes, const NkEmotionState &emotion);

				// ── Simulation de foule ──────────────────────────────────────────────
				/// @brief La description d'un agent à dessiner.
				struct AgentDesc {
						NkMeshHandle mesh; ///< Maillage.
						NkMatInstHandle material; ///< Matériau.
						NkMat4f transform; ///< Transformation monde.
						NkVec3f velocity; ///< Vitesse.
						float32 age; ///< Âge.
						NkEmotionState emotion; ///< Émotion.
				};

				/// @brief Soumet une foule au rendu.
				/// @param agents Les agents.
				/// @param count Leur nombre.
				void SubmitCrowd(const AgentDesc *agents, uint32 count);

				// ── Effets biologiques ───────────────────────────────────────────────
				/// @brief Écrit les paramètres de peau d'un visage.
				/// @param skinMat Le matériau de peau.
				/// @param s Les formes clés.
				/// @param e L'émotion.
				void UpdateSkinParams(NkMatInstHandle skinMat, const NkBlendShapeState &s, const NkEmotionState &e);

			private:
				NkIDevice *mDevice = nullptr;
				NkRender3D *mR3D = nullptr;
				NkVFXSystem *mVFX = nullptr;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSIMULATIONRENDERER_H__
