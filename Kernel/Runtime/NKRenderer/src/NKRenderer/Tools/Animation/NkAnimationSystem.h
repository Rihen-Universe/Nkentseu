/**
 * @file NkAnimationSystem.h
 * @brief La façade de rendu de l'animation : matrices de skinning, maillages skinnés, pelure d'oignon, formes
 *        calculées sur le GPU et dessin du squelette.
 * @details FACADE DE RENDU de l'animation. Ce qui reste au renderer apres l'extraction
 *          du 2026-08-14 : televersement des matrices de skinning, soumission des meshes
 *          skinnes, pelure d'oignon, compute de morph targets, debug-draw du squelette.
 *
 *          LE MODELE N'EST PLUS ICI. Clips, echantillonnage, lecture, melange 1D/2D et
 *          machine a etats vivent dans `Kernel/Runtime/NKAnima` (namespace
 *          `nkentseu::anim`), qui ne connait que Foundation. Cette classe le CONSOMME.
 *
 *          La frontiere se lit dans les signatures : tout ce qui est prefixe `anim::`
 *          vient du substrat, tout ce qui ne l'est pas appartient au rendu. C'est le sens
 *          du bloc de decision « SUBSTRATS ANIMATION ET COMPORTEMENT » (CLAUDE.md du
 *          repertoire parent) : le renderer redevient consommateur, et son code le dit.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKANIMATIONSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKANIMATIONSYSTEM_H__
#include "NKAnima/Clip/NkAnimation.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		class NkRender3D;
		class NkMaterialInstance;
		class NkMeshSystem;
		struct NkPostConfig;

		/**
		 * @brief gestionnaire central
		 */
		class NkAnimationSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkAnimationSystem() = default;
				/// @brief Détruit le système.
				~NkAnimationSystem();

				/// @brief Attache le système au rendu.
				/// @param device Le périphérique.
				/// @param r3d Le rendu 3D.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkRender3D *r3d);
				/// @brief Libère les clips et les lecteurs.
				void Shutdown();

				// ── Update ────────────────────────────────────────────────────────────
				/// @brief Avance les animations.
				/// @param dt Temps écoulé, en secondes.
				void Update(float32 dt);

				// ── Clips ─────────────────────────────────────────────────────────────
				/// @brief Crée un clip.
				/// @param name Nom du clip.
				/// @return Le clip créé.
				anim::NkAnimationClip *CreateClip(const NkString &name);
				/// @brief Cherche un clip.
				/// @param name Nom du clip.
				/// @return Le clip, ou nul.
				anim::NkAnimationClip *FindClip(const NkString &name) const;
				/// @brief Détruit un clip.
				/// @param clip Le clip, mis à nul.
				void DestroyClip(anim::NkAnimationClip *&clip);

				// ── Players ───────────────────────────────────────────────────────────
				/// @brief Crée un lecteur.
				/// @param name Nom facultatif.
				/// @return Le lecteur créé.
				anim::NkAnimationPlayer *CreatePlayer(const NkString &name = "");
				/// @brief Cherche un lecteur.
				/// @param name Nom.
				/// @return Le lecteur, ou nul.
				anim::NkAnimationPlayer *FindPlayer(const NkString &name) const;
				/// @brief Détruit un lecteur.
				/// @param player Le lecteur, mis à nul.
				void DestroyPlayer(anim::NkAnimationPlayer *&player);

				// ─────────────────────────────────────────────────────────────────────
				// Application du state au renderer
				// ─────────────────────────────────────────────────────────────────────

				/// @brief Skeletal : soumet un mesh skinné
				void ApplySkinnedMesh(NkMeshHandle mesh, NkMatInstHandle mat, const NkMat4f &baseWorld,
									  const anim::NkAnimationPlayer &player);

				/// @brief Skeletal : onion skinning autour du frame courant
				void ApplyOnionSkin(NkMeshHandle mesh, NkMatInstHandle mat, const NkMat4f &baseWorld,
									const anim::NkAnimationPlayer &player, const int32 *ghostOffsets, uint32 ghostCount,
									NkVec4f pastColor = {1.f, 0.3f, 0.3f, 0.5f},
									NkVec4f futureColor = {0.3f, 0.3f, 1.f, 0.5f});

				/// @brief Transform : calcule la matrice world depuis le state
				NkMat4f ApplyTransform(const anim::NkAnimationPlayer &player,
									   const NkMat4f &base = NkMat4f::Identity());

				/// @brief Matériau : écrit les paramètres animés dans une NkMaterialInstance
				void ApplyMaterial(NkMaterialInstance *inst, const anim::NkAnimationPlayer &player);

				/// @brief Caméra : applique le state à une NkCamera3D
				void ApplyCamera(NkCamera3D &cam, const anim::NkAnimationPlayer &player);

				/// @brief Lumière : applique le state à une NkLightDesc
				void ApplyLight(NkLightDesc &light, const anim::NkAnimationPlayer &player);

				/// @brief Post-process : applique le state à un NkPostConfig
				void ApplyPostProcess(NkPostConfig &pp, const anim::NkAnimationPlayer &player);

				// UV : retourne l'UV rect animé {u0,v0,u1,v1}
				/// @brief Le rectangle de texture de l'image courante d'une planche animée.
				/// @param player Le lecteur.
				/// @return Les coordonnées de texture.
				NkVec4f GetAnimatedSpriteUV(const anim::NkAnimationPlayer &player);

				/// @brief Squelette : dessine le squelette en debug
				void DrawSkeleton(const anim::NkAnimationPlayer &player, const NkMat4f &baseWorld,
								  const int32 *parentIdx, NkVec4f boneColor = {1.f, 0.6f, 0.f, 1.f},
								  float32 boneSize = 0.05f);

				/// @brief Morph targets CPU/GPU
				NkMeshHandle ApplyMorphTargets(NkMeshHandle base, const NkMeshHandle *targets, const float32 *weights,
											   uint32 count, bool useGPU = false);

				/// @brief Le nombre de lecteurs.
				/// @return Le compte.
				uint32 GetPlayerCount() const {
					return (uint32)mPlayers.Size();
				}

			private:
				NkIDevice *mDevice = nullptr;
				NkRender3D *mR3D = nullptr;

				NkVector<anim::NkAnimationClip *> mClips;
				NkVector<anim::NkAnimationPlayer *> mPlayers;
				NkVector<NkMat4f> mTmpBones;
				NkPipelineHandle mMorphCompute;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKANIMATIONSYSTEM_H__
