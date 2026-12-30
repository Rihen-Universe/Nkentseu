/**
 * @file NkIKSystem.h
 * @brief La cinématique inverse du renderer, sur les os du squelette de NkAnimationSystem (méthodes CCD, FBIK...).
 * @details NKRenderer v4.0  (Tools/IK/)
 *
 *          Système de Cinématique Inverse (IK) avancée pour le rendu.
 *          Intègre avec NkAnimationSystem (fonctionne sur les os du squelette).
 *
 *          Algorithmes disponibles :
 *            • Two-Bone     : analytique exact, jambes/bras (NkIKMethod::NK_IKMethod_Two_Bone)
 *            • CCD          : Cyclic Coordinate Descent, chaînes générales
 *            • FABRIK       : Forward And Backward Reaching IK, très stable
 *            • FBIK         : Full Body IK, hanche, pieds, mains, tête coordonnés
 *            • Spline IK    : chaîne de bones guidée par une courbe Bezier/Catmull-Rom
 *
 *          Architecture :
 *            NkIKChain : séquence d'os, contraintes, cible (effector)
 *            NkIKRig : ensemble de chaînes pour un personnage
 *            NkIKSystem : gestionnaire global, résout toutes les rigs enregistrées
 *
 *          Usage :
 *            sys.Init(device, &animSys);
 *            NkIKRig* rig = sys.CreateRig(skeletonId);
 *            NkIKChainId leg = rig->AddChain("leg_R", {boneHip, boneKnee, boneAnkle},
 *                                            NkIKMethod::NK_IKMethod_Two_Bone);
 *            // per frame
 *            rig->SetTarget(leg, targetPos);
 *            sys.Solve();   // résout toutes les rigs, écrit dans les bone matrices
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIKSYSTEM_H__
#define __NKENTSEU_NKRENDERER_NKIKSYSTEM_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Associative/NkHashMap.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKRHI/Core/NkIDevice.h"

namespace nkentseu {
	namespace renderer {

		class NkAnimationSystem;

		// =========================================================================
		// Identifiants opaques
		// =========================================================================
		/// @brief Étiquette des poignées de rig.
		struct NkTagIKRig {};

		/// @brief Étiquette des poignées de chaîne.
		struct NkTagIKChain {};

		/// @brief Identifiant d'un rig.
		using NkIKRigId = NkRenderHandle<NkTagIKRig>;
		/// @brief Identifiant d'une chaîne.
		using NkIKChainId = NkRenderHandle<NkTagIKChain>;

		// =========================================================================
		// Algorithme de résolution
		// =========================================================================
		/// @brief La méthode de résolution d'une chaîne.
		enum class NkIKMethod : uint8 {
			NK_IKMethod_Two_Bone = 0, ///< analytique : bras / jambes
			NK_IKMethod_CCD = 1,	  ///< Cyclic Coordinate Descent
			NK_IKMethod_Fabrik = 2,	  ///< Forward And Backward Reaching IK
			NK_IKMethod_Spline = 3,	  ///< Spline IK : colonne, tentacules
			NK_IKMethod_FBIK = 4,	  ///< Full Body IK
		};

		// =========================================================================
		// Contrainte sur une articulation
		// =========================================================================
		/// @brief Le genre d'une contrainte d'articulation.
		enum class NkIKConstraintType : uint8 {
			NK_IKConstraintType_Free = 0,		 ///< aucune contrainte
			NK_IKConstraintType_Hinge = 1,		 ///< rotation autour d'un axe unique (genou, coude)
			NK_IKConstraintType_Ball_Socket = 2, ///< rotule : angle max configurable
			NK_IKConstraintType_Twist = 3,		 ///< contrainte en torsion uniquement
			NK_IKConstraintType_Planar = 4,		 ///< mouvement contraint dans un plan
		};

		/// @brief La contrainte d'une articulation.
		struct NkIKConstraint {
				NkIKConstraintType type = NkIKConstraintType::NK_IKConstraintType_Free; ///< Genre.
				NkVec3f axis = {0, 1, 0}; ///< pour NK_IKConstraintType_Hinge
				float32 minAngleDeg = -180.f; ///< Angle minimal, en degrés.
				float32 maxAngleDeg = 180.f; ///< Angle maximal, en degrés.
				float32 stiffness = 1.f; ///< 0=souple, 1=rigide
		};

		// =========================================================================
		// Os dans une chaîne IK
		// =========================================================================
		/// @brief Un os d'une chaîne.
		struct NkIKBone {
				uint32 boneIdx = 0; ///< index dans le skeleton
				NkString boneName; ///< Nom de l'os.
				float32 length = 1.f; ///< longueur du segment
				NkIKConstraint constraint; ///< Sa contrainte.
				NkVec3f restDir = {0, 1, 0}; ///< direction au repos
		};

		// =========================================================================
		// Cible IK (effector)
		// =========================================================================
		/// @brief La cible d'une chaîne.
		struct NkIKTarget {
				NkVec3f position = {}; ///< Position visée.
				NkQuatf rotation = NkQuatf::Identity(); ///< Orientation visée.
				float32 weight = 1.f;		///< 0=ignore, 1=full IK
				bool matchRotation = false; ///< contraindre aussi l'orientation
				NkVec3f poleVector = {};	///< guide pour le genou / coude
				bool usePole = false; ///< Vrai pour employer le point de coude.
		};

		// =========================================================================
		// Configuration d'une chaîne IK
		// =========================================================================
		/// @brief La description d'une chaîne.
		struct NkIKChainDesc {
				NkString name; ///< Nom.
				NkIKMethod solver = NkIKMethod::NK_IKMethod_Fabrik; ///< Méthode de résolution.
				NkVector<NkIKBone> bones; ///< racine → effecteur
				NkIKTarget target; ///< Cible.
				uint32 maxIterations = 10; ///< Nombre maximal d'itérations.
				float32 tolerance = 0.001f; ///< distance au but acceptable
				bool enabled = true; ///< Vrai si la chaîne est résolue.
		};

		/**
		 * @brief ensemble de chaînes pour un squelette
		 */
		class NkIKRig {
			public:
				/// @brief Construit un rig pour un squelette.
				/// @param skeletonId Identifiant du squelette.
				explicit NkIKRig(uint64 skeletonId);

				/// @brief Ajoute une chaîne.
				/// @param desc Description.
				/// @return Son identifiant.
				NkIKChainId AddChain(const NkIKChainDesc &desc);
				/// @brief Retire une chaîne.
				/// @param id Identifiant.
				void RemoveChain(NkIKChainId id);

				/// @brief Fixe la cible d'une chaîne.
				/// @param id Chaîne.
				/// @param pos Position.
				/// @param rot Orientation.
				void SetTarget(NkIKChainId id, NkVec3f pos, NkQuatf rot = NkQuatf::Identity());
				/// @brief Fixe le poids d'une chaîne.
				/// @param id Chaîne.
				/// @param w Poids.
				void SetWeight(NkIKChainId id, float32 w);
				/// @brief Active ou coupe une chaîne.
				/// @param id Chaîne.
				/// @param enabled Vrai pour l'activer.
				void SetEnabled(NkIKChainId id, bool enabled);
				/// @brief Active ou coupe toutes les chaînes.
				/// @param enabled Vrai pour les activer.
				void EnableAll(bool enabled);

				/// @brief La description d'une chaîne.
				/// @param id Chaîne.
				/// @return La description, ou nul.
				const NkIKChainDesc *GetChain(NkIKChainId id) const;
				/// @brief Cherche une chaîne par son nom.
				/// @param name Nom.
				/// @return Son identifiant.
				NkIKChainId FindChain(const NkString &name) const;

				/// @brief L'identifiant du squelette.
				/// @return La valeur.
				uint64 GetSkeletonId() const {
					return mSkeletonId;
				}

				/// @brief Le nombre de chaînes.
				/// @return La valeur.
				uint32 GetChainCount() const;

				/// @brief ENTRÉE : pose MONDE courante du squelette (matrices world-space par
				/// os). À appeler AVANT Solve() : le solveur lit les positions réelles
				/// ici (bones[boneIdx].position) puis réécrit le résultat au même endroit.
				void SetWorldPose(const NkMat4f *worldMats, uint32 count);

				/// @brief Résultats : bone matrices après résolution (world-space)
				const NkMat4f *GetBoneMatrices() const;
				/// @brief Le nombre de matrices d'os.
				/// @return La valeur.
				uint32 GetBoneMatrixCount() const;

			private:
				friend class NkIKSystem;

				uint64 mSkeletonId = 0;
				uint64 mNextChainId = 1;

				struct ChainEntry {
						NkIKChainId id;
						NkIKChainDesc desc;
						NkIKTarget target;
						bool enabled = true;
						float32 weight = 1.f;
				};

				NkVector<ChainEntry> mChains;
				NkVector<NkMat4f> mBoneMatrices; // résultats
		};

		// =========================================================================
		// Configuration globale
		// =========================================================================
		/// @brief La configuration de la cinématique inverse.
		struct NkIKConfig {
				bool gpuSkinning = true; ///< écriture des résultats vers GPU
				bool debugDraw = false; ///< Vrai pour dessiner les chaînes.
				uint32 maxRigs = 128; ///< Nombre maximal de rigs.
				uint32 maxChainsTotal = 1024; ///< Nombre maximal de chaînes au total.
		};

		// =========================================================================
		// NkIKSystem
		// =========================================================================
		/// @brief Le système de cinématique inverse.
		class NkIKSystem {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkIKSystem() = default;
				/// @brief Libère le système.
				~NkIKSystem();

				// ── Cycle de vie ──────────────────────────────────────────────────────
				/// @brief Initialise le système.
				/// @param device Périphérique.
				/// @param animSys Système d'animation.
				/// @param cfg Configuration.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkAnimationSystem *animSys, const NkIKConfig &cfg = {});
				/// @brief Libère les rigs.
				void Shutdown();

				// ── Gestion des rigs ──────────────────────────────────────────────────
				/// @brief Crée un rig.
				/// @param skeletonId Squelette.
				/// @return Le rig, ou nul.
				NkIKRig *CreateRig(uint64 skeletonId);
				/// @brief Détruit un rig et remet le pointeur à nul.
				/// @param rig Le rig.
				void DestroyRig(NkIKRig *&rig);

				/// @brief Le rig d'un squelette.
				/// @param skeletonId Squelette.
				/// @return Le rig, ou nul.
				NkIKRig *GetRig(uint64 skeletonId);

				// ── Résolution (une fois par frame, après Update de l'animation) ──────
				/// @brief pose = bone matrices d'entrée (depuis NkAnimationSystem)
				/// Écrit les résultats directement dans pose (blend avec weight)
				void Solve(float32 deltaTimeSec);

				/// @brief Résoudre un rig unique seulement
				void SolveRig(NkIKRig *rig, float32 deltaTimeSec);

				// ── Config ────────────────────────────────────────────────────────────
				/// @brief La configuration.
				/// @return La valeur.
				const NkIKConfig &GetConfig() const {
					return mCfg;
				}

				/// @brief Active le dessin de mise au point.
				/// @param enabled Vrai pour l'activer.
				void SetDebugDraw(bool enabled);

			private:
				NkIDevice *mDevice = nullptr;
				NkAnimationSystem *mAnimSys = nullptr;
				NkIKConfig mCfg;
				bool mReady = false;

				NkHashMap<uint64, NkIKRig *> mRigs;

				void SolveChainTwoBone(NkIKRig::ChainEntry &chain, NkVector<NkMat4f> &bones);
				void SolveChainCCD(NkIKRig::ChainEntry &chain, NkVector<NkMat4f> &bones);
				void SolveChainFABRIK(NkIKRig::ChainEntry &chain, NkVector<NkMat4f> &bones);
				void SolveChainSpline(NkIKRig::ChainEntry &chain, NkVector<NkMat4f> &bones);
				void ApplyConstraint(const NkIKConstraint &c, NkQuatf &q, NkQuatf prevQ);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIKSYSTEM_H__
