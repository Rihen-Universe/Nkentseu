/**
 * @file NkRender3DShadows.cpp
 * @brief NkRender3D : les passes d'ombre.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkRender3D.h"
#include "../Shadow/NkShadowSystem.h"
#include "../Shadow/NkVirtualShadowMaps.h"
#include "../Environment/NkEnvironmentSystem.h"
#include "../VoxelAO/NkVoxelAOSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Core/NkRendererConfig.h" // NkUnits() pour triplanar
#include "NKRenderer/Core/NkLightLaw.h"		  // ce qu'une lampe envoie : la meme loi que le rebond
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Materials/NkMatcapLibrary.h"
#include "NKFileSystem/NkFile.h" // tables LTC (Resources/NKRenderer/LUT)
#include "NKRenderer/Core/NkRendererResourcePath.h"
#include "NkDepthSort.h"							   // (sim-cabine, 12/11) le tri stable des dessins
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (18/11/2026) NkMotionLikeGeometryGL (NK_MOTION_GL_FLIP)
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h" // (19/11/2026) la gigue des sous-images du mode film
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (23/12/2026) NK_DEFLIGHT_NDCY, sans atof
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h" // les compteurs de la passe miroir, sur la sortie
#include "NKLogger/NkLog.h"
#include <cstring>
#include <algorithm>
#include "NkRender3DInternal.h"

namespace nkentseu {
	namespace renderer {

		// (20/11/2026) LE TRI DES PROJETEURS D'OMBRE PAR TUILE. Les plans de la tuile, tires de sa
		// matrice (NkMat4f : m[colonne][ligne]) : les quatre lateraux (ligne 3 +/- ligne 0, ligne 3 +/- ligne 1 : |x|,
		// |y| <= w) et le LOINTAIN (ligne 3 - ligne 2 : z <= w, vrai pour une profondeur [0, 1] comme [-1, 1]). Le
		// proche n'est pas teste (les cascades gardent ce qui est derriere elles). EXACT : la rasterisation coupe tout
		// ce qui sort de ces plans (aucun pipeline d'ombre ne pince la profondeur : depthClip vrai partout), un
		// projeteur dehors n'ecrivait aucun texel de la tuile.
		static void NkShadowPlanes(const NkMat4f &vp, float32 plans[5][4]) {
			for (uint32 k = 0; k < 5u; ++k) {
				const uint32 line = k < 2u ? 0u : (k < 4u ? 1u : 2u);
				const float32 s = k == 4u ? -1.f : ((k % 2u) == 0u ? 1.f : -1.f);
				for (uint32 c = 0; c < 4u; ++c)
					plans[k][c] = vp[c][3] + s * vp[c][line];
			}
		}

		// la boite MONDE est-elle entierement dehors d'un des plans ? (le sommet le plus loin DANS le demi-espace)
		static bool NkShadowOutOfView(const NkAABB &bb, const float32 plans[5][4]) {
			for (uint32 k = 0; k < 5u; ++k) {
				const float32 vx = plans[k][0] >= 0.f ? bb.max.x : bb.min.x;
				const float32 vy = plans[k][1] >= 0.f ? bb.max.y : bb.min.y;
				const float32 vz = plans[k][2] >= 0.f ? bb.max.z : bb.min.z;
				if (plans[k][0] * vx + plans[k][1] * vy + plans[k][2] * vz + plans[k][3] < 0.f)
					return true;
			}
			return false;
		}

		// NK_OMBRE_SLOT_PAR_DESSIN=1 : un bloc d'objet par dessin d'ombre (le chemin d'avant, la contre-epreuve)
		static bool NkShadowSlotPerDraw() {
			static int s = -1;
			if (s < 0) {
				const char *v = getenv("NK_OMBRE_SLOT_PAR_DESSIN");
				s = (v && v[0] == '1') ? 1 : 0;
			}
			return s == 1;
		}

		// NK_OMBRE_SANS_TRI=1 : tous les projeteurs dans chaque tuile (le chemin d'avant, la contre-epreuve)
		static bool NkShadowNoSort() {
			static int s = -1;
			if (s < 0) {
				const char *v = getenv("NK_OMBRE_SANS_TRI");
				s = (v && v[0] == '1') ? 1 : 0;
			}
			return s == 1;
		}

		void NkRender3D::RenderShadowPass(NkICommandBuffer *cmd, const NkMat4f &lightVP) {
			if (!cmd || !mShadowPipeline.IsValid())
				return;

			cmd->BindGraphicsPipeline(mShadowPipeline);
			// lightVP en push constant (4 vec4 = 64 bytes)
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f), &lightVP);

			// Re-uploaded ObjectUBO + draw mesh pour chaque opaque qui caste.
			// Meme layout ObjBlock que dans FlushOpaque (le linker GLSL exige une
			// declaration std140 identique entre les deux shaders qui partagent
			// l'UBO binding 1).
			struct ObjBlock {
					NkMat4f model;
					NkMat4f normalMatrix;
					NkVec4f tint;
					float32 metallic;
					float32 roughness;
					float32 aoStrength;
					float32 emissiveStrength;
					float32 normalStrength;
					float32 clearcoat;
					float32 clearcoatRough;
					float32 subsurface;
					NkVec4f subsurfaceColor;
					// NkVSM v1 : doit matcher ObjBlock dans FlushOpaque + ObjectUBO
					// dans Init (224 bytes std140). Sinon WriteBuffer overflow.
					NkVec4f shadowOverrides;
					// 2026-05-24 Triplanar (cf ObjectUBO Init pour le sens des champs).
					NkVec4f triplanarParams;
					// MOUILLAGE (2026-09-06) — Lagarde, « Water drop 3b ». DEUX scalaires
					// suffisent a TOUT l'effet, et c'est un resultat algebrique, pas un
					// raccourci : la formule ne depend de la porosite et du mouillage que
					// par leur PRODUIT (cf. NkWetnessMap.h, temoin (w2)).
					//   .x = wetK   = mouillage x porosite  -> albedo x (1 - 0.8 wetK)
					//                                          rugosite x (1 - 0.4 wetK)
					//   .y = waterK = mouillage x waterLayer -> F0 vers celui de l'eau
					//   .z, .w = reserve (et ce mot est verifie : rien ne les lit)
					// A ZERO la formule est l'IDENTITE EXACTE : une passe qui ne remplit
					// pas ce champ rend exactement l'image d'avant. On se trompe du cote
					// qui laisse voir.
					NkVec4f wetParams;
			};

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 shadow");

			// Phase F.B.1 : pattern UBO-per-draw. Chaque drawcall consume un slot
			// du pool (UBO + descriptor set pre-bind 1:1). WriteBuffer fait un
			// memcpy via mapped pointer (UBO HOST_VISIBLE), legal dans renderPass
			// actif contrairement a cmd->UpdateBuffer = vkCmdUpdateBuffer
			// (VUID-vkCmdUpdateBuffer-renderpass).
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			// Itere sur mShadowCasters (collecte SANS culling camera) et non
			// mOpaque : sinon les casters hors champ camera n'auraient pas
			// d'ombre (cf. Submit). Tous les elements ici ont castShadow=true.
			// NkVSM v2 : les casters dont le material a mCastShadowAlphaTest
			// passent par mShadowAlphaPipeline (sample albedo + discard) — on
			// suit le pipeline courant et on ne re-binde qu'au changement
			// (re-push du PC obligatoire apres switch : DX12 invalide les
			// root parameters au changement de PSO).
			bool usingAlpha = false;
			// (20/11/2026) LE TRI DES PROJETEURS PAR TUILE (voir NkShadowOutOfView) : chaque tuile de
			// l'atlas (une cascade, un spot, une face d'omni : 6 par lampe) redessinait TOUS les projeteurs ; 16 lampes
			// depassaient le pool d'objets (4096 dessins par image) -- le plantage de NKCraft des 4 lampes.
			// NK_OMBRE_SANS_TRI=1 : sans le tri (la contre-epreuve, au bit).
			float32 sortPlanes[5][4];
			NkShadowPlanes(lightVP, sortPlanes);
			const bool withoutShadowSort = NkShadowNoSort();
			uint32 drawnTrianglesP = 0, culledTrianglesP = 0;
			// UN JEU D'OBJET PAR PROJETEUR ET PAR IMAGE, partage par toutes les tuiles. Le bloc d'objet d'une
			// passe d'ombre ne depend que du projeteur (matrice, opacite, mode d'ombre transparente), pas de la tuile :
			// chaque tuile en reecrivait pourtant un neuf -- tuiles x projeteurs (16 lampes x 6 faces x ~230 pieces de
			// la maison : ~22 000 par image, pool plafonne a 4096 : des projeteurs ECARTES, puis la croissance jusqu'au
			// refus du pool de descripteurs). Desormais : la premiere tuile de l'image ecrit les blocs de TOUS les
			// projeteurs (une fois), les suivantes les relient. NK_OMBRE_SLOT_PAR_DESSIN=1 : un bloc par dessin, le
			// chemin d'avant (contre-epreuve).
			const uint32 nCast = (uint32)mShadowCasters.Size();
			if (!NkShadowSlotPerDraw() && mShadowSlots[0] == kShadowNoSlots && nCast > 0u && AvailableObjects(nCast)) {
				mShadowSlots[0] = mObjectDrawIdx;
				for (uint32 k = 0; k < nCast; ++k) {
					const NkDrawCall3D &dk = mShadowCasters[k].dc;
					NkMaterialInstance *mk = (mMat && dk.material.IsValid()) ? mMat->GetInstance(dk.material) : nullptr;
					ObjBlock ob{};
					ob.model = dk.transform;
					ob.normalMatrix = dk.transform.Inverse().Transpose();
					ob.tint = {1, 1, 1, dk.alpha};
					ob.shadowOverrides = {1.f, (float32)(mk ? mk->mTransShadowMode : 0u), 1.f, 0.f};
					ob.metallic = 0.f;
					ob.roughness = 0.5f;
					ob.aoStrength = 1.f;
					NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
					if (ubo.IsValid())
						mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
					mObjectDrawIdx++;
				}
			}
			const uint32 baseSlots = NkShadowSlotPerDraw() ? kShadowNoSlots : mShadowSlots[0];
			for (auto &sdc : mShadowCasters) {
				auto &dc = sdc.dc;
				if (!withoutShadowSort && !AABBNonRenseignee(dc.aabb) && NkShadowOutOfView(dc.aabb, sortPlanes)) {
					culledTrianglesP++;
					continue;
				}
				drawnTrianglesP++;
				if (baseSlots != kShadowNoSlots) {
					// le bloc de ce projeteur, deja ecrit pour cette image : le meme dessin que plus bas, sans ecriture
					const uint32 iCast = (uint32)(&sdc - &mShadowCasters[0]);
					NkMaterialInstance *matInstP =
						(mMat && dc.material.IsValid()) ? mMat->GetInstance(dc.material) : nullptr;
					const uint32 tsmP = matInstP ? matInstP->mTransShadowMode : 0u;
					const bool semiTransP = (dc.alpha < 0.999f);
					if (semiTransP && tsmP == 2u)
						continue;
					const bool wantAlphaP = mShadowAlphaPipeline.IsValid() && matInstP &&
											(matInstP->mCastShadowAlphaTest || (semiTransP && tsmP == 1u));
					if (wantAlphaP != usingAlpha) {
						usingAlpha = wantAlphaP;
						cmd->BindGraphicsPipeline(usingAlpha ? mShadowAlphaPipeline : mShadowPipeline);
						cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f),
										   &lightVP);
					}
					if (usingAlpha && matInstP->GetDescSet().IsValid())
						cmd->BindDescriptorSet(matInstP->GetDescSet(), 2);
					const NkDescSetHandle osP = mObjectSetPool[mFrameSlot][baseSlots + iCast];
					if (osP.IsValid())
						cmd->BindDescriptorSet(osP, 1);
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					continue;
				}
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (shadow): "
								  "drawIdx=%u >= max=%u, skipping draw\n",
								  mObjectDrawIdx, mObjectPoolCap);
					break;
				}
				NkMaterialInstance *matInst = nullptr;
				if (mMat && dc.material.IsValid())
					matInst = mMat->GetInstance(dc.material);
				// OMBRE D'UN OBJET TRANSPARENT (option du materiau) :
				//   2 = AUCUNE          -> le caster est simplement saute
				//   1 = PROPORTIONNELLE -> passe alpha, qui trame selon l'opacite
				//   0 = PLEINE          -> comportement historique
				const uint32 tsm = matInst ? matInst->mTransShadowMode : 0u;
				const bool semiTrans = (dc.alpha < 0.999f);
				if (semiTrans && tsm == 2u)
					continue;
				const bool wantAlpha = mShadowAlphaPipeline.IsValid() && matInst &&
									   (matInst->mCastShadowAlphaTest || (semiTrans && tsm == 1u));
				if (wantAlpha != usingAlpha) {
					usingAlpha = wantAlpha;
					cmd->BindGraphicsPipeline(usingAlpha ? mShadowAlphaPipeline : mShadowPipeline);
					cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f),
									   &lightVP);
				}
				if (usingAlpha && matInst->GetDescSet().IsValid())
					cmd->BindDescriptorSet(matInst->GetDescSet(), 2);
				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				// .w porte l'OPACITE : le tramage du shader d'ombre s'en sert
				// pour ne deposer qu'une fraction des fragments.
				ob.tint = {1, 1, 1, dc.alpha};
				// .y porte le MODE d'ombre transparente lu par shadowalpha.frag.
				ob.shadowOverrides = {1.f, (float32)tsm, 1.f, 0.f};
				ob.metallic = 0.f;
				ob.roughness = 0.5f;
				ob.aoStrength = 1.f;

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}

			// ── Ombres des instanciés (mInstanced) : 1 draw/batch ────────────────
			// Pipeline shadow INSTANCIÉ : projette N instances via lightVP + InstanceUBO
			// (set1 binding4). NE consomme PAS un slot d'ObjectUBO par instance (ce qui
			// débordait le pool) mais UN slot par batch (identité binding1 + buffer
			// d'instances binding4). Le buffer d'instances vient d'un pool dédié
			// (mUBOShadowInstPool) → pas de hazard entre les passes shadow successives.
			if (mShadowInstancePipeline.IsValid() && !mInstanced.Empty() && mFrameSlot < mUBOShadowInstPool.Size()) {
				cmd->BindGraphicsPipeline(mShadowInstancePipeline);
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f), &lightVP);

				static NkMat4f sShModels[kMaxInstancesUBO];
				for (auto &dc : mInstanced) {
					const uint32 total = (uint32)dc.transforms.Size();
					if (total == 0)
						continue;
					for (uint32 b = 0; b < total; b += kMaxInstancesUBO) {
						if (!AvailableObjects(1u))
							break;
						if (mShadowInstIdx >= kShadowInstPoolCap)
							break;
						const uint32 n = (total - b < kMaxInstancesUBO) ? (total - b) : kMaxInstancesUBO;
						for (uint32 i = 0; i < n; i++)
							sShModels[i] = dc.transforms[b + i];

						// Buffer d'instances dédié (models seulement ; le VS shadow ne lit
						// pas les tints, mais le layout InstanceUBO les prévoit → offset OK).
						NkBufferHandle ib = mUBOShadowInstPool[mFrameSlot][mShadowInstIdx];
						if (ib.IsValid())
							mDevice->WriteBuffer(ib, sShModels, n * sizeof(NkMat4f), 0);

						// Set objet : binding1 = identité (le VS fait uObj.model*inst[id]),
						// binding4 = buffer d'instances. 1 slot du pool object/batch.
						NkBufferHandle objUbo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
						if (objUbo.IsValid()) {
							ObjBlock ob{};
							ob.model = NkMat4f::Identity();
							ob.normalMatrix = NkMat4f::Identity();
							ob.tint = {1, 1, 1, 1};
							ob.metallic = 0.f;
							ob.roughness = 0.5f;
							ob.aoStrength = 1.f;
							mDevice->WriteBuffer(objUbo, &ob, sizeof(ob), 0);
						}
						NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
						if (os.IsValid() && ib.IsValid())
							mDevice->BindUniformBuffer(os, 4, ib);
						if (os.IsValid())
							cmd->BindDescriptorSet(os, 1);
						mMesh->BindMesh(cmd, dc.mesh);
						mMesh->DrawAll(cmd, dc.mesh, n); // 1 DRAW, n instances
						mObjectDrawIdx++;
						mShadowInstIdx++;
					}
				}
			}

			// ── Ombres des maillages A SQUELETTE (mSkinned) : 1 slot objet/maillage ──
			// (08/10/2026) Pipeline ShadowSkinned : le skinning du pipeline Skin,
			// projete par lightVP. LES OS DU DRAW k SONT ECRITS DANS LE TAMPON QUE
			// FlushSkinned EMPLOIERA POUR LE MEME DRAW (meme rang : `k == 0` -> l'anneau,
			// sinon BonesDuDraw(k)) et avec le MEME contenu : la passe de geometrie, qui
			// vient apres dans la meme image, le reecrit a l'identique -- aucun conflit
			// entre les deux lectures. Le rang se compte donc comme la-bas : sur les
			// draws qui ont des os, qu'ils projettent ou non.
			if (mShadowSkinPipeline.IsValid() && !mSkinned.Empty()) {
				bool bound = false;
				NkMat4f bonesScratch[kMaxBonesUBO];
				uint32 drawSkinne = 0;
				for (auto &dc : mSkinned) {
					if (dc.boneMatrices.Empty())
						continue;
					const uint32 k = drawSkinne++;
					if (!SkinnedCastsShadow(dc))
						continue;
					if (!AvailableObjects(1u)) {
						logger.Errorf("[NkRender3D] ObjectUBO pool overflow (shadow skinned): "
									  "drawIdx=%u >= max=%u, skipping draw\n",
									  mObjectDrawIdx, mObjectPoolCap);
						break;
					}
					if (!bound) {
						cmd->BindGraphicsPipeline(mShadowSkinPipeline);
						cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f),
										   &lightVP);
						bound = true;
					}
					const NkBufferHandle os = BonesDuDraw(k);
					if (os.IsValid()) {
						uint32 count = (uint32)dc.boneMatrices.Size();
						if (count > kMaxBonesUBO)
							count = kMaxBonesUBO;
						for (uint32 b = 0; b < count; b++)
							bonesScratch[b] = dc.boneMatrices[b];
						for (uint32 b = count; b < kMaxBonesUBO; b++)
							bonesScratch[b] = NkMat4f::Identity();
						mDevice->WriteBuffer(os, bonesScratch, kMaxBonesUBO * sizeof(NkMat4f));
					}
					ObjBlock ob{};
					ob.model = dc.transform;
					ob.normalMatrix = dc.transform.Inverse().Transpose();
					ob.tint = {1, 1, 1, 1};
					ob.shadowOverrides = {1.f, 0.f, 1.f, 0.f};
					ob.metallic = 0.f;
					ob.roughness = 0.5f;
					ob.aoStrength = 1.f;
					NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
					NkDescSetHandle set = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
					if (ubo.IsValid())
						mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
					if (set.IsValid() && os.IsValid())
						mDevice->BindUniformBuffer(set, 4, os);
					if (set.IsValid())
						cmd->BindDescriptorSet(set, 1);
					mMesh->BindMesh(cmd, dc.mesh);
					// Un sous-maillage dont le materiau est TRANSPARENT (cheveux, cils en
					// cartes : une carte pleine projetterait un rectangle) ne projette
					// pas. Sans materiaux par sous-maillage : le maillage entier.
					if (dc.materialSlots.Empty() || mMat == nullptr) {
						mMesh->DrawAll(cmd, dc.mesh);
					} else {
						const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
						for (uint32 si = 0; si < nSubs; ++si) {
							NkMaterialInstance *inst = nullptr;
							if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid())
								inst = mMat->GetInstance(dc.materialSlots[si]);
							else if (dc.material.IsValid())
								inst = mMat->GetInstance(dc.material);
							if (inst != nullptr && inst->GetQueue() == NkRenderQueue::NK_RenderQueue_Transparent)
								continue;
							mMesh->DrawSubMesh(cmd, dc.mesh, si);
						}
					}
					mObjectDrawIdx++;
				}
			}
			// le temoin du tri, sur les 64 premieres tuiles : projeteurs, dessines, ecartes
			static uint32 sSortDiagP = 0;
			sSortDiagP++;
			if (sSortDiagP <= 16u ||
				(sSortDiagP % 600u) == 0u) { // le demarrage, puis une tuile sur 600 (la scene chargee)
				logger.Info(
					"[OmbreTri] tuile={0} projeteurs={1} dessines={2} ecartes={3} sans_tri={4} pool={5} slots={6}\n",
					sSortDiagP, (uint32)mShadowCasters.Size(), drawnTrianglesP, culledTrianglesP,
					withoutShadowSort ? 1 : 0, mObjectPoolCap, mObjectDrawIdx);
			}
		}

		// ── DEPOT D'OMBRE OMNI EN DISTANCE LINEAIRE ─────────────────────────────
		// Meme collecte (mShadowCasters) et meme pool UBO-per-draw que
		// RenderShadowPass, mais UN SEUL pipeline : toutes les profondeurs d'une
		// face doivent etre la MEME grandeur (dist/portee) — melanger projete et
		// lineaire dans un tile rendrait la comparaison absurde. V1 assume :
		// l'alpha-test depose PLEIN (ombre un peu plus large) et les INSTANCIES
		// ne deposent pas dans ces faces (limitation notee, a decliner au besoin).
		void NkRender3D::RenderShadowPassLinear(NkICommandBuffer *cmd, const NkMat4f &lightVP, const NkVec4f &posFar) {
			if (!cmd || !mShadowLinearPipeline.IsValid())
				return;

			cmd->BindGraphicsPipeline(mShadowLinearPipeline);

			// PC 80 octets : lightVP puis {position lumiere, portee}.
			struct PCLin {
					NkMat4f lightVP;
					NkVec4f lightPosFar;
			} pcl{lightVP, posFar};

			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(PCLin), &pcl);

			// Meme ObjBlock 224 octets que RenderShadowPass (binding 1 partage).
			struct ObjBlock {
					NkMat4f model;
					NkMat4f normalMatrix;
					NkVec4f tint;
					float32 metallic;
					float32 roughness;
					float32 aoStrength;
					float32 emissiveStrength;
					float32 normalStrength;
					float32 clearcoat;
					float32 clearcoatRough;
					float32 subsurface;
					NkVec4f subsurfaceColor;
					NkVec4f shadowOverrides;
					NkVec4f triplanarParams;
					// MOUILLAGE (2026-09-06) — Lagarde, « Water drop 3b ». DEUX scalaires
					// suffisent a TOUT l'effet, et c'est un resultat algebrique, pas un
					// raccourci : la formule ne depend de la porosite et du mouillage que
					// par leur PRODUIT (cf. NkWetnessMap.h, temoin (w2)).
					//   .x = wetK   = mouillage x porosite  -> albedo x (1 - 0.8 wetK)
					//                                          rugosite x (1 - 0.4 wetK)
					//   .y = waterK = mouillage x waterLayer -> F0 vers celui de l'eau
					//   .z, .w = reserve (et ce mot est verifie : rien ne les lit)
					// A ZERO la formule est l'IDENTITE EXACTE : une passe qui ne remplit
					// pas ce champ rend exactement l'image d'avant. On se trompe du cote
					// qui laisse voir.
					NkVec4f wetParams;
			};

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 shadow lineaire");

			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			// (20/11/2026) LE TRI DES PROJETEURS PAR FACE. Chaque face d'une lampe (6 par lampe)
			// redessinait TOUS les projeteurs de la scene : 4 lampes x 6 faces x ~1 000 objets de la maison depassaient
			// le pool d'objets (4096 dessins par image), qui grandissait jusqu'a epuiser les descripteurs du dorsal
			// (NKCraft plantait des 4 lampes). Ne sont dessines que les projeteurs dont la boite MONDE touche la sphere
			// de la lampe (portee posFar.w) ET la pyramide de la face (les quatre plans lateraux de lightVP : |x|, |y|
			// <= w). EXACT : un objet hors de la sphere ecrit dist / portee bornee a 1 (= l'effacement) ; hors de la
			// pyramide, il ne couvre aucun pixel de la tuile. Une boite non renseignee (inversee) est dessinee
			// (prudence). NK_OMBRE_SANS_TRI=1 : sans le tri (la contre-epreuve, au bit).
			const int sShadowNoSort = NkShadowNoSort() ? 1 : 0;
			float32 plans[5][4];
			NkShadowPlanes(lightVP, plans);
			const float32 portee2 = posFar.w * posFar.w;
			uint32 drawnTriangles = 0, culledTriangles = 0;
			// un bloc d'objet par projeteur et par image, partage par toutes les faces (voir RenderShadowPass)
			const uint32 nCastL = (uint32)mShadowCasters.Size();
			if (!NkShadowSlotPerDraw() && mShadowSlots[1] == kShadowNoSlots && nCastL > 0u &&
				AvailableObjects(nCastL)) {
				mShadowSlots[1] = mObjectDrawIdx;
				for (uint32 k = 0; k < nCastL; ++k) {
					const NkDrawCall3D &dk = mShadowCasters[k].dc;
					ObjBlock ob{};
					ob.model = dk.transform;
					ob.normalMatrix = dk.transform.Inverse().Transpose();
					ob.tint = {1, 1, 1, 1};
					ob.metallic = 0.f;
					ob.roughness = 0.5f;
					ob.aoStrength = 1.f;
					NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
					if (ubo.IsValid())
						mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
					mObjectDrawIdx++;
				}
			}
			const uint32 baseSlotsL = NkShadowSlotPerDraw() ? kShadowNoSlots : mShadowSlots[1];

			for (auto &sdc : mShadowCasters) {
				auto &dc = sdc.dc;
				if (!sShadowNoSort && !AABBNonRenseignee(dc.aabb)) {
					// la sphere de la lampe (dist / portee bornee a 1 au-dela : l'effacement), puis les plans de la
					// face
					const NkAABB &bb = dc.aabb;
					const float32 qx =
						posFar.x < bb.min.x ? bb.min.x - posFar.x : (posFar.x > bb.max.x ? posFar.x - bb.max.x : 0.f);
					const float32 qy =
						posFar.y < bb.min.y ? bb.min.y - posFar.y : (posFar.y > bb.max.y ? posFar.y - bb.max.y : 0.f);
					const float32 qz =
						posFar.z < bb.min.z ? bb.min.z - posFar.z : (posFar.z > bb.max.z ? posFar.z - bb.max.z : 0.f);
					const bool outsideIt = qx * qx + qy * qy + qz * qz > portee2 || NkShadowOutOfView(bb, plans);
					if (outsideIt) {
						culledTriangles++;
						continue;
					}
				}
				drawnTriangles++;
				if (baseSlotsL != kShadowNoSlots) {
					const NkDescSetHandle osL =
						mObjectSetPool[mFrameSlot][baseSlotsL + (uint32)(&sdc - &mShadowCasters[0])];
					if (osL.IsValid())
						cmd->BindDescriptorSet(osL, 1);
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					continue;
				}
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (shadow lin): "
								  "drawIdx=%u >= max=%u, skipping draw\n",
								  mObjectDrawIdx, mObjectPoolCap);
					break;
				}
				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				ob.tint = {1, 1, 1, 1};
				ob.metallic = 0.f;
				ob.roughness = 0.5f;
				ob.aoStrength = 1.f;

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
			// le temoin du tri, sur les 48 premieres faces : projeteurs, dessines, ecartes
			static uint32 sSortDiag = 0;
			sSortDiag++;
			if (sSortDiag <= 16u || (sSortDiag % 600u) == 0u) { // le demarrage, puis une face sur 600
				logger.Info("[OmbreTri] face={0} projeteurs={1} dessines={2} ecartes={3} sans_tri={4} pool={5}\n",
							sSortDiag, (uint32)mShadowCasters.Size(), drawnTriangles, culledTriangles, sShadowNoSort,
							mObjectPoolCap);
			}
		}
	} // namespace renderer
} // namespace nkentseu
