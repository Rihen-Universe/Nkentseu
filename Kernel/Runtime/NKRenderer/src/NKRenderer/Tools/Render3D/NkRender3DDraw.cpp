/**
 * @file NkRender3DDraw.cpp
 * @brief NkRender3D : le dessin des opaques, transparents, contours, instances et maillages déformés.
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

		void NkRender3D::FlushOpaque(NkICommandBuffer *cmd) {
			// Doit matcher EXACTEMENT la layout std140 du shader pbr.{vert,frag}.gl.glsl.
			// NkVSM v1 : +vec4 shadowOverrides a la fin (224B au lieu de 192).
			//   .x = receiveShadow (0/1)
			//   .y = castShadowAlphaTest (0/1, V1 reserve)
			//   .z = shadowBiasMul
			//   .w = reserve
			// 2026-05-24 Triplanar : +vec4 triplanarParams (224B au lieu de 208).
			//   .x = tileSize en metres (0 = disabled, UV mesh classique)
			//   .y = metersPerUnit (echelle globale Blender-style)
			//   .z = enable flag (0/1)
			//   .w = reserve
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
					// MOUILLAGE (2026-09-06) : Lagarde, « Water drop 3b ». DEUX scalaires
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

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140");

			// Phase F.B.1 : pattern UBO-per-draw. mObjectDrawIdx est deja
			// incremente par RenderShadowPass (qui tourne AVANT cette passe via
			// NkShadowSystem). On continue a partir de la pour ne pas ecraser les
			// UBOs ombres encore en flight cote GPU.
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			// Multi-material : on change de pipeline uniquement si le draw courant
			// utilise un materiau different du precedent. Le pipeline PBR est le
			// fallback (deja lie dans Flush() avant FlushOpaque).
			NkPipelineHandle lastPipeline = mPBRPipeline;

			// (20/11/2026) la pre-passe des reflets (FlushSsrGeo) redessinera avec les jeux d'objets de CETTE
			// passe : on les retient, passe principale seulement (la passe miroir a son propre plan de coupe et sa
			// matrice)
			const bool ssrGeoRetain = mSsrGeoActive && !mPendingMirrorActive;
			if (!mPendingMirrorActive) {
				mSsrGeoObjects.Clear(); // ceux d'une image d'avant ne servent jamais
				if (ssrGeoRetain)
					mSsrGeoObjects.Resize(mOpaque.Size());
			}

			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (opaque): "
								  "drawIdx=%u >= max=%u, skipping draw\n",
								  mObjectDrawIdx, mObjectPoolCap);
					break;
				}

				// Clip plane filter (planar reflection : ne capture que les
				// objets cote actif du plan, exclut le sol et le mauvais cote).
				if (mPendingMirrorActive) {
					const NkVec3f n = {mPendingClipPlane.x, mPendingClipPlane.y, mPendingClipPlane.z};
					if (n.x * n.x + n.y * n.y + n.z * n.z > 1e-6f) {
						const NkVec3f c = (dc.aabb.min + dc.aabb.max) * 0.5f;
						const float32 side = n.x * c.x + n.y * c.y + n.z * c.z + mPendingClipPlane.w;
						if (side <= 0.f)
							continue;
					}
					// hors du miroir : l'etendue reflechie hors du cone de la camera (cible PBR)
					if (mPendingMirrorPlan && !MirrorWithoutCull() && !AABBNonRenseignee(dc.aabb)) {
						++sDrawMirror;
						if (!mCtx.camera.IsAABBVisible(AABBInMirror(mPendingMirror, dc.aabb))) {
							++sMiroirEcartes;
							continue;
						}
					}
				}

				// Determine pipeline + instance materiau.
				NkMaterialInstance *matInst = nullptr;
				NkPipelineHandle pipeline = mPBRPipeline; // fallback PBR

				if (dc.material.IsValid() && mMat) {
					matInst = mMat->GetInstance(dc.material);
					if (matInst) {
						NkPipelineHandle matPipeline = mMat->GetPipeline(matInst->GetTemplate());
						if (matPipeline.IsValid())
							pipeline = matPipeline;
					}
				}

				// Fallback : drawcall sans material custom (Demo3D, raw draws, ...).
				// Le shader PBR canonical lit tAlbedo dans set=2 binding=3 (convention
				// NkMaterialSystem) ; sans bind set=2 le sample est undefined behavior.
				// On instancie lazy une instance Default_PBR avec textures white1x1
				// et la bind systematiquement pour les drawcalls sans material.
				if (!matInst && mMat) {
					if (!mFallbackMatInst.IsValid()) {
						auto *inst = mMat->CreateInstance(mMat->DefaultPBR());
						if (inst)
							mFallbackMatInst = inst->GetHandle();
					}
					matInst = mMat->GetInstance(mFallbackMatInst);
				}

				// Bind pipeline seulement si change (evite le cout vkCmdBindPipeline redondant).
				if (pipeline != lastPipeline) {
					if (pipeline.IsValid())
						cmd->BindGraphicsPipeline(pipeline);
					lastPipeline = pipeline;
				}

				ObjBlock ob{};
				// Pre-multiplie par la mirror matrix si actif (passe RT planar
				// reflection via FlushIntoRT). Identite hors mirror.
				const NkMat4f xform = mPendingMirrorActive ? (mPendingMirror * dc.transform) : dc.transform;
				ob.model = xform;
				ob.normalMatrix = xform.Inverse().Transpose();
				// (09/12/2026) LE PLAN DU MIROIR AVEC LE DESSIN : la colonne 3 de normalMatrix (inutilisee, le
				// nuanceur n'en prend que la 3x3 ; (0,0,0,1) pour une transformation affine) porte (N, d). Chaque plan
				// de l'image a le sien, que l'UBO camera miroir, unique et ecrite a l'enregistrement, ne pourrait pas
				// porter.
				if (mPendingMirrorActive && mPendingMirrorPlan) {
					ob.normalMatrix[3][0] = mPendingClipPlane.x;
					ob.normalMatrix[3][1] = mPendingClipPlane.y;
					ob.normalMatrix[3][2] = mPendingClipPlane.z;
					ob.normalMatrix[3][3] = mPendingClipPlane.w;
				}
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, dc.alpha};
				ob.metallic = dc.metallic;
				ob.roughness = dc.roughness;
				ob.aoStrength = dc.aoStrength;
				ob.emissiveStrength = 0.f;
				ob.normalStrength = 1.f;
				// Physique de surface par drawcall (2026-08-09) : le shader les
				// calculait deja, seul le canal d'alimentation manquait.
				ob.clearcoat = dc.clearcoat;
				ob.clearcoatRough = dc.clearcoatRough;
				ob.subsurface = dc.subsurface;
				ob.subsurfaceColor = NkVec4f{dc.subsurfaceColor.x, dc.subsurfaceColor.y, dc.subsurfaceColor.z, 1.f};

				// NkVSM v1 : copie les shadow overrides depuis le material.
				//   .x = receiveShadow (default 1.0 = receive)
				//   .y = castShadowAlphaTest (V1 reserve)
				//   .z = shadowBiasMul (default 1.0)
				//   .w = shadowCatcher (2026-08-05) : la surface ne se peint PAS,
				//        elle ne rend que l'OMBRE qu'elle recoit, en couverture.
				if (matInst) {
					ob.shadowOverrides =
						NkVec4f{matInst->mReceiveShadow ? 1.f : 0.f, matInst->mCastShadowAlphaTest ? 1.f : 0.f,
								matInst->mShadowBiasMul, matInst->mShadowCatcher ? 1.f : 0.f};
				} else {
					ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
				}

				// 2026-05-24 Triplanar : copie tileSize material + metersPerUnit
				// global. Le shader fait UV = worldPos / (tileSize/metersPerUnit)
				// pour avoir des tiles VRAIMENT carres en metres reels meme
				// si l'echelle globale n'est pas 1m/unit.
				{
					const float32 tile = matInst ? matInst->mTriplanarTileSize : 0.f;
					const float32 mpu = NkUnits().metersPerUnit;
					// .w = echelle du parallax (reserve devenue « relief », 10 aout).
					const float32 par = matInst ? matInst->mParallaxScale : 0.f;
					ob.triplanarParams = NkVec4f{tile, mpu > 0.f ? mpu : 1.f, tile > 0.f ? 1.f : 0.f, par};
					// (09/11/2026) le micro-relief tuile, OPT-IN (wetParams.zw, reserves) : 0, 0 sans
					// carte de detail -- le nuanceur ne prend pas la branche, l'image d'avant.
					// Le mouillage (.xy) reste a zero sur ce chemin, comme avant.
					ob.wetParams.z = dc.detailTiling > 0.f ? dc.detailTiling : 0.f;
					ob.wetParams.w = dc.detailStrength; // négative : le grain de la peau (NkSkinGrain.glsli)
				}

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				if (ssrGeoRetain) {
					const uint32 iOp = (uint32)(&sdc - &mOpaque[0]);
					if (iOp < mSsrGeoObjects.Size())
						mSsrGeoObjects[iOp] = os;
				}

				// Phase M.8 : multi-material par sous-mesh (style Blender/glTF).
				// Si materialSlots non-vide, iterer les sous-meshes du mesh et
				// bind materialSlots[i] avant chaque DrawSubMesh. Sinon comportement
				// single-material standard (matInst pour tout le mesh).
				//
				// Sur OpenGL, BindGraphicsPipeline change le VAO/program courant
				// -> BindMesh (VBO+IBO) DOIT etre rappele apres chaque switch
				// de pipeline pour rattacher les buffers au nouveau VAO. C'est
				// pourquoi BindMesh est dans la boucle (et non avant comme en
				// single-material classic).
				if (!dc.materialSlots.Empty() && mMesh) {
					const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
					for (uint32 si = 0; si < nSubs; si++) {
						NkMaterialInstance *sInst = matInst; // fallback global
						if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
							auto *cand = mMat->GetInstance(dc.materialSlots[si]);
							if (cand)
								sInst = cand;
						}
						bool pipelineChanged = false;
						if (sInst) {
							NkPipelineHandle sPipeline = mMat->GetPipeline(sInst->GetTemplate());
							if (sPipeline.IsValid() && sPipeline != lastPipeline) {
								cmd->BindGraphicsPipeline(sPipeline);
								lastPipeline = sPipeline;
								pipelineChanged = true;
							}
							mMat->BindInstance(cmd, sInst);
						}
						// Bind mesh : la 1re iteration ou chaque switch de pipeline.
						if (si == 0 || pipelineChanged)
							mMesh->BindMesh(cmd, dc.mesh);
						mMesh->DrawSubMesh(cmd, dc.mesh, si);
					}
				} else {
					// Single-material : bind l'instance globale + DrawAll/SubMesh.
					if (matInst)
						mMat->BindInstance(cmd, matInst);
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					// (01/01/2027) LA PASSE DE LA PEAU (NkMaterialInstance::SetSkinTransmission) : le même maillage, en
					// addition. Sans table, rien n'est lié ni dessiné : le dessin d'avant, au bit près.
					if (matInst && !mPendingMirrorActive && mMat->BindSkinPass(cmd, matInst)) {
						if (os.IsValid())
							cmd->BindDescriptorSet(os, 1);
						mMesh->BindMesh(cmd, dc.mesh);
						if (dc.subMeshIdx == 0xFFFFFFFFu)
							mMesh->DrawAll(cmd, dc.mesh);
						else
							mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
						lastPipeline = {}; // le dessin suivant relie le sien
					}
					// (01/01/2027) LA PASSE DE L'ŒIL (NkMaterialInstance::SetEyeSurface) : elle remplace la couleur du PBR.
					// Une matière qui n'est pas un œil ne lie ni ne dessine rien.
					if (matInst && !mPendingMirrorActive && mMat->BindEyePass(cmd, matInst)) {
						if (os.IsValid())
							cmd->BindDescriptorSet(os, 1);
						mMesh->BindMesh(cmd, dc.mesh);
						if (dc.subMeshIdx == 0xFFFFFFFFu)
							mMesh->DrawAll(cmd, dc.mesh);
						else
							mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
						lastPipeline = {};
					}
				}
				mObjectDrawIdx++;
			}
		}

		// ── TRANSPARENTS (11 aout) : fusion alpha, tries arriere->avant ──────
		// UN pipeline blende pour tous : le gabarit du materiau garde ses
		// TEXTURES par son set (BindInstanceSetOnly), pas son pipeline opaque.
		void NkRender3D::FlushTransparent(NkICommandBuffer *cmd) {
			if (!cmd || mTransparent.Empty() || !mPBRBlendPipeline.IsValid() || !mMesh)
				return;
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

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
					// MOUILLAGE (2026-09-06) : Lagarde, « Water drop 3b ». DEUX scalaires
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

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 transparent");
			cmd->BindGraphicsPipeline(mPBRBlendPipeline);
			for (auto &sdc : mTransparent) {
				auto &dc = sdc.dc;
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (transparent)\n");
					break;
				}
				NkMaterialInstance *matInst = nullptr;
				if (dc.material.IsValid() && mMat)
					matInst = mMat->GetInstance(dc.material);
				if (!matInst && mMat) {
					if (!mFallbackMatInst.IsValid()) {
						auto *inst = mMat->CreateInstance(mMat->DefaultPBR());
						if (inst)
							mFallbackMatInst = inst->GetHandle();
					}
					matInst = mMat->GetInstance(mFallbackMatInst);
				}
				// UN MATERIAU PEUT PORTER SA PROPRE FUSION (le Verre) : on binde
				// alors SON pipeline, sinon il etait dessine par le shader PBR et
				// n'avait plus rien d'un verre. Les autres gardent le PBR_Blend
				// generique et ses deux passes de faces.
				const bool ownBlend = matInst && mMat && mMat->InstanceWantsOwnBlend(matInst);
				if (matInst && mMat) {
					if (ownBlend)
						mMat->BindInstance(cmd, matInst); // pipeline + set 2
					else
						mMat->BindInstanceSetOnly(cmd, matInst);
				}
				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				// L'OPACITE DECRIT L'OBJET, PAS UNE FACE. Avec la double passe
				// (arriere puis avant), deux couches a 0.35 recomposent
				// 1-(1-0.35)^2 = 0.58 : le cube paraissait presque opaque alors
				// que le curseur affichait 0.35 (« l'opacite n'a pas d'effet »,
				// Rihen). On repartit donc l'opacite demandee sur les deux
				// parois : x = 1 - sqrt(1 - alpha) recompose EXACTEMENT alpha.
				float32 aPass = dc.alpha;
				if (!ownBlend && mPBRBlendBackPipeline.IsValid()) {
					float32 rest = 1.f - (dc.alpha < 1.f ? dc.alpha : 1.f);
					if (rest < 0.f)
						rest = 0.f;
					aPass = 1.f - std::sqrt(rest);
				}
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, aPass};
				ob.metallic = dc.metallic;
				ob.roughness = dc.roughness;
				ob.aoStrength = dc.aoStrength;
				ob.emissiveStrength = 0.f;
				ob.normalStrength = 1.f;
				ob.clearcoat = dc.clearcoat;
				ob.clearcoatRough = dc.clearcoatRough;
				ob.subsurface = dc.subsurface;
				ob.subsurfaceColor = NkVec4f{dc.subsurfaceColor.x, dc.subsurfaceColor.y, dc.subsurfaceColor.z, 1.f};
				if (matInst) {
					ob.shadowOverrides =
						NkVec4f{matInst->mReceiveShadow ? 1.f : 0.f, matInst->mCastShadowAlphaTest ? 1.f : 0.f,
								matInst->mShadowBiasMul, matInst->mShadowCatcher ? 1.f : 0.f};
				} else {
					ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
				}
				{
					const float32 tile = matInst ? matInst->mTriplanarTileSize : 0.f;
					const float32 mpu = NkUnits().metersPerUnit;
					const float32 par = matInst ? matInst->mParallaxScale : 0.f;
					ob.triplanarParams = NkVec4f{tile, mpu > 0.f ? mpu : 1.f, tile > 0.f ? 1.f : 0.f, par};
					// (09/11/2026) le micro-relief tuile, OPT-IN (wetParams.zw, reserves) : 0, 0 sans
					// carte de detail -- le nuanceur ne prend pas la branche, l'image d'avant.
					// Le mouillage (.xy) reste a zero sur ce chemin, comme avant.
					ob.wetParams.z = dc.detailTiling > 0.f ? dc.detailTiling : 0.f;
					ob.wetParams.w = dc.detailStrength; // négative : le grain de la peau (NkSkinGrain.glsli)
				}
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				// (01/01/2027) LES POILS (NkMaterialInstance::SetHairStrands) : leur passe remplace ce dessin. Leur ordre
				// entre eux ne compte presque pas : des poils de même couleur se recouvrent dans n'importe quel sens.
				if (matInst && mMat && mMat->BindHairPass(cmd, matInst)) {
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					cmd->BindGraphicsPipeline(mPBRBlendPipeline); // le dessin suivant le suppose lié
					mObjectDrawIdx++;
					continue;
				}
				mMesh->BindMesh(cmd, dc.mesh);
				// DEUX PASSES : les faces ARRIERE d'abord (elles sont derriere,
				// donc dessinees en premier), les faces AVANT ensuite. Un seul
				// passage NoCull laissait l'ordre du buffer d'indices decider :
				// sur un cube en verre, le volume paraissait n'avoir qu'une
				// paroi (« ya que la premiere face... les faces internes non »,
				// Rihen, 11 aout). Le changement de PSO invalide les root
				// parameters sur DX12 : on re-binde les sets a chaque bascule.
				if (mPBRBlendBackPipeline.IsValid() && !ownBlend) {
					cmd->BindGraphicsPipeline(mPBRBlendBackPipeline);
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					if (matInst && mMat)
						mMat->BindInstanceSetOnly(cmd, matInst);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					cmd->BindGraphicsPipeline(mPBRBlendPipeline);
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					if (matInst && mMat)
						mMat->BindInstanceSetOnly(cmd, matInst);
				} else if (!ownBlend) {
					// Pas de double passe : le pipeline generique peut avoir ete
					// remplace par celui d'un materiau a fusion propre au tour
					// precedent : on le remet.
					cmd->BindGraphicsPipeline(mPBRBlendPipeline);
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					if (matInst && mMat)
						mMat->BindInstanceSetOnly(cmd, matInst);
				}
				// (06/12/2026) L'EAU EN DEUX PASSES (NkMaterialInstance::SetEauDeuxPasses) : le meme
				// maillage, d'abord EauTransmission (le fond filtre par canal), puis EauSurface (le reflet ajoute). Une
				// instance sans la demande, ou un pipeline manquant : le dessin d'avant ci-dessous, inchange.
				if (ownBlend && mMat->InstanceWaterTwoPasses(matInst) && mMat->BindWaterPass(cmd, matInst, 0)) {
					for (int32 passe = 0; passe < 2; ++passe) {
						if (passe == 1 && !mMat->BindWaterPass(cmd, matInst, 1))
							break;
						if (os.IsValid())
							cmd->BindDescriptorSet(os, 1);
						if (dc.subMeshIdx == 0xFFFFFFFFu)
							mMesh->DrawAll(cmd, dc.mesh);
						else
							mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					}
					mObjectDrawIdx++;
					continue;
				}
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
		}

		// ── CONTOUR TOON : LA COQUE INVERSEE ────────────────────────────────
		// Le maillage est redessine avec les faces AVANT ecartees (cull FRONT)
		// et les sommets pousses le long de leur normale : seule la bordure
		// depasse de l'objet et forme un trait d'epaisseur constante autour de
		// la silhouette : cube comme sphere. Technique de Guilty Gear / du
		// modificateur Solidify de Blender.
		//
		// Pourquoi pas dans le fragment : un trait EPAIS n'est pas une donnee
		// disponible au fragment. Les trois formules essayees le 12 aout
		// echouaient (cf. toon.frag.nksl) : « 1 - N.V > seuil » noircit une
		// face entiere d'un cube vue de biais, la derivee de normale ne donne
		// qu'un trait d'un pixel qu'on ne peut pas epaissir.
		bool NkRender3D::EnsureToonOutlinePipeline(NkRenderPassHandle currentRP) {
			if (!mToonOutlineShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("ToonOutline", "", "");
				if (prog.IsValid())
					mToonOutlineShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mToonOutlineShader.IsValid())
				return false;
			if (mToonOutlinePipeline.IsValid() && mToonOutlineRP == currentRP)
				return true;
			if (mToonOutlinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mToonOutlinePipeline);
				mToonOutlinePipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mToonOutlineShader;
			pd.depthStencil = NkDepthStencilDesc::Default(); // ecrit la profondeur
			pd.rasterizer = NkRasterizerDesc::Default();
			// CULL FRONT : on ne garde que l'interieur de la coque, donc rien
			// n'est visible la ou l'objet lui-meme se dessine : seul le
			// debordement apparait.
			pd.rasterizer.cullMode = ::nkentseu::NkCullMode::NK_CullMode_Front;
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "ToonOutline";
			pd.renderPass = currentRP;
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f));
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0);
			mToonOutlinePipeline = mDevice->CreateGraphicsPipeline(pd);
			mToonOutlineRP = currentRP;
			logger.Info("[NkRender3D] ToonOutline pipeline create: valid={0}\n",
						mToonOutlinePipeline.IsValid() ? 1 : 0);
			return mToonOutlinePipeline.IsValid();
		}

		void NkRender3D::FlushToonOutline(NkICommandBuffer *cmd, NkRenderPassHandle currentRP,
										  NkDescSetHandle globalSet) {
			if (!cmd || !mMat || !mMesh || mOpaque.Empty())
				return;
			// Y a-t-il seulement un objet toon a contourer ? On ne compile ni ne
			// binde rien pour une scene qui n'en contient pas.
			bool any = false;
			for (auto &sdc : mOpaque) {
				NkMaterialInstance *mi = sdc.dc.material.IsValid() ? mMat->GetInstance(sdc.dc.material) : nullptr;
				if (mi && mMat->InstanceOutlineWidth(mi) > 0.f) {
					any = true;
					break;
				}
			}
			if (!any || !EnsureToonOutlinePipeline(currentRP))
				return;
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;
			cmd->BindGraphicsPipeline(mToonOutlinePipeline);
			if (globalSet.IsValid())
				cmd->BindDescriptorSet(globalSet, 0);
			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				NkMaterialInstance *mi = dc.material.IsValid() ? mMat->GetInstance(dc.material) : nullptr;
				if (!mi)
					continue;
				const float32 w = mMat->InstanceOutlineWidth(mi);
				if (w <= 0.f)
					continue;
				if (!AvailableObjects(1u))
					break;

				// Le contour reutilise l'ObjectUBO (model + normalMatrix) : meme
				// bloc que les autres passes, un slot de plus par objet contoure.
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
						// MOUILLAGE (2026-09-06) : Lagarde, « Water drop 3b ». DEUX scalaires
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

				// Cette copie-ci etait la SEULE des sept sans garde de taille.
				// Elle est ajoutee ici, dans le meme geste que l'agrandissement :
				// une copie non gardee est precisement celle qu'une fusion oublie
				// sans que rien ne le dise.
				static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 contour");
				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				ob.tint = {1, 1, 1, 1};
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				NkVec3f col = mMat->InstanceOutlineColor(mi);
				NkVec4f pc{w, col.x, col.y, col.z};
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
		}

		void NkRender3D::FlushInstanced(NkICommandBuffer *cmd) {
			// ObjBlock std140 (224 octets) : layout commun aux deux chemins (binding 1).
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
					// MOUILLAGE (2026-09-06) : Lagarde, « Water drop 3b ». DEUX scalaires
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

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 instanced");
			// ObjBlock identité : le shader instancié fait worldPos = uObj.model *
			// inst.models[id] * pos ; avec model=identité, l'instance porte tout.
			auto MakeIdentityObj = []() {
				ObjBlock ob{};
				ob.model = NkMat4f::Identity();
				ob.normalMatrix = NkMat4f::Identity();
				ob.tint = {1.f, 1.f, 1.f, 1.f};
				ob.metallic = 0.f;
				ob.roughness = 0.5f;
				ob.aoStrength = 1.f;
				ob.normalStrength = 1.f;
				ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
				const float32 mpu = NkUnits().metersPerUnit;
				ob.triplanarParams = NkVec4f{0.f, mpu > 0.f ? mpu : 1.f, 0.f, 0.f};
				return ob;
			};

			// ── Chemin GPU 1-draw (actif si le pipeline instancié a été créé, lui-
			//    même opt-in NK_INSTANCING_GPU). Sinon expansion object-UBO ci-après.
			//    Mirror EXACT du skin : set objet = binding1 (ObjectUBO identité) +
			//    binding2 (buffer d'instances). Indispensable pour que la root sig DX
			//    matche le set objet pré-câblé (sinon instances absentes sur GL/DX).
			if (mInstancePipeline.IsValid() && mFrameSlot < mUBOInstanceRing.Size() &&
				mFrameSlot < mUBOObjectPool.Size() && mFrameSlot < mObjectSetPool.Size()) {
				cmd->BindGraphicsPipeline(mInstancePipeline);
				NkBufferHandle instBuf = mUBOInstanceRing[mFrameSlot];
				NkDescSetHandle gs =
					(mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};

				static NkMat4f sModels[kMaxInstancesUBO];
				static NkVec4f sTints[kMaxInstancesUBO];

				for (auto &dc : mInstanced) {
					const uint32 total = (uint32)dc.transforms.Size();
					if (total == 0)
						continue;
					// Frustum cull par BATCH : mêmes règles que le chemin
					// fallback ci-dessous (pas en miroir, shadow non affectée).
					if (!mPendingMirrorActive) {
						mCullStats.instancedBatches++;
						if (!mCtx.camera.IsAABBVisible(dc.aabb)) {
							mCullStats.instancedCulled++;
							continue;
						}
					} else if (mPendingMirrorPlan && !MirrorWithoutCull() && !AABBNonRenseignee(dc.aabb)) {
						// la passe miroir de la cible PBR : l'etendue reflechie du lot
						++sDrawMirror;
						if (!mCtx.camera.IsAABBVisible(AABBInMirror(mPendingMirror, dc.aabb))) {
							++sMiroirEcartes;
							continue;
						}
					}

					NkMaterialInstance *matInst = nullptr;
					if (dc.material.IsValid() && mMat)
						matInst = mMat->GetInstance(dc.material);
					if (!matInst && mMat) {
						if (!mFallbackMatInst.IsValid()) {
							auto *in = mMat->CreateInstance(mMat->DefaultPBR());
							if (in)
								mFallbackMatInst = in->GetHandle();
						}
						matInst = mMat->GetInstance(mFallbackMatInst);
					}

					for (uint32 b = 0; b < total; b += kMaxInstancesUBO) {
						if (!AvailableObjects(1u))
							break;
						const uint32 n = (total - b < kMaxInstancesUBO) ? (total - b) : kMaxInstancesUBO;
						for (uint32 i = 0; i < n; i++) {
							sModels[i] = dc.transforms[b + i];
							const NkVec3f t = (b + i < (uint32)dc.tints.Size()) ? dc.tints[b + i] : NkVec3f{1, 1, 1};
							sTints[i] = NkVec4f{t.x, t.y, t.z, 1.f};
						}
						if (instBuf.IsValid()) {
							mDevice->WriteBuffer(instBuf, sModels, n * sizeof(NkMat4f), 0);
							mDevice->WriteBuffer(instBuf, sTints, n * sizeof(NkVec4f),
												 kMaxInstancesUBO * sizeof(NkMat4f));
						}

						// ObjectUBO identité au binding 1 (le pool pré-câble binding 1
						// -> ce buffer). Sans données valides ici, uObj.model serait nul
						// -> cubes collapse. Mirror du skin (Object + bones tous deux liés).
						NkBufferHandle objUbo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
						if (objUbo.IsValid()) {
							ObjBlock ob = MakeIdentityObj();
							mDevice->WriteBuffer(objUbo, &ob, sizeof(ob), 0);
						}

						NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
						// Buffer d'instances bindé au set objet, binding 2 (comme les bones).
						if (os.IsValid() && instBuf.IsValid())
							mDevice->BindUniformBuffer(os, 4, instBuf); // binding 4 (anti-collision GL/DX)
						if (gs.IsValid())
							cmd->BindDescriptorSet(gs, 0); // caméra/lumières
						if (os.IsValid())
							cmd->BindDescriptorSet(os, 1);
						if (matInst)
							mMat->BindInstance(cmd, matInst); // textures (set 2)
						mMesh->BindMesh(cmd, dc.mesh);
						mMesh->DrawAll(cmd, dc.mesh, n); // 1 DRAW, n instances
						mObjectDrawIdx++;
					}
				}
				return;
			}

			// ── Instancing CORRECT (2026-06-30) ───────────────────────────────────
			// L'ancienne version emettait DrawAll(count) SANS jamais transmettre les
			// transforms par instance au shader -> les N instances se dessinaient
			// SUPERPOSEES (au transform de l'ObjectUBO courant). Bug.
			//
			// Ici on EXPANSE chaque instance via le chemin object-UBO PBR deja
			// prouve (cf. FlushOpaque) : materiau + mesh lies UNE fois par drawcall,
			// puis pour chaque instance on ecrit son model dans un slot d'ObjectUBO
			// et on dessine -> instances correctement placees ET eclairees.
			// (Optimisation future : vrai GPU instancing 1-draw via buffer SSBO +
			//  VS instancie lisant gl_InstanceIndex.)
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			NkPipelineHandle lastPipeline = mPBRPipeline;

			for (auto &dc : mInstanced) {
				const uint32 n = (uint32)dc.transforms.Size();
				if (n == 0)
					continue;
				// Frustum cull par BATCH (AABB monde fusionné des instances).
				// Pas en passe miroir (caméra différente) ; la passe shadow
				// itère mInstanced directement et n'est pas affectée.
				if (!mPendingMirrorActive) {
					mCullStats.instancedBatches++;
					if (!mCtx.camera.IsAABBVisible(dc.aabb)) {
						mCullStats.instancedCulled++;
						continue;
					}
				} else if (mPendingMirrorPlan && !MirrorWithoutCull() && !AABBNonRenseignee(dc.aabb)) {
					// la passe miroir de la cible PBR : l'etendue reflechie du lot
					++sDrawMirror;
					if (!mCtx.camera.IsAABBVisible(AABBInMirror(mPendingMirror, dc.aabb))) {
						++sMiroirEcartes;
						continue;
					}
				}

				// Materiau + pipeline : resolus UNE fois pour tout le drawcall.
				NkMaterialInstance *matInst = nullptr;
				NkPipelineHandle pipeline = mPBRPipeline;
				if (dc.material.IsValid() && mMat) {
					matInst = mMat->GetInstance(dc.material);
					if (matInst) {
						NkPipelineHandle p = mMat->GetPipeline(matInst->GetTemplate());
						if (p.IsValid())
							pipeline = p;
					}
				}
				if (!matInst && mMat) {
					if (!mFallbackMatInst.IsValid()) {
						auto *inst = mMat->CreateInstance(mMat->DefaultPBR());
						if (inst)
							mFallbackMatInst = inst->GetHandle();
					}
					matInst = mMat->GetInstance(mFallbackMatInst);
				}
				if (pipeline != lastPipeline) {
					if (pipeline.IsValid())
						cmd->BindGraphicsPipeline(pipeline);
					lastPipeline = pipeline;
				}
				if (matInst)
					mMat->BindInstance(cmd, matInst);
				mMesh->BindMesh(cmd, dc.mesh);

				// Une instance = un slot d'ObjectUBO + un draw (mesh deja lie).
				for (uint32 i = 0; i < n; ++i) {
					if (!AvailableObjects(1u)) {
						logger.Errorf("[NkRender3D] ObjectUBO pool overflow (instanced): "
									  "drawIdx=%u >= max=%u\n",
									  mObjectDrawIdx, mObjectPoolCap);
						break;
					}
					const NkMat4f &m = dc.transforms[i];

					ObjBlock ob{};
					ob.model = m;
					ob.normalMatrix = m.Inverse().Transpose();
					const NkVec3f t = (i < (uint32)dc.tints.Size()) ? dc.tints[i] : NkVec3f{1, 1, 1};
					ob.tint = {t.x, t.y, t.z, 1.f};
					ob.metallic = 0.f;
					ob.roughness = 0.5f;
					ob.aoStrength = 1.f;
					ob.normalStrength = 1.f;
					ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
					const float32 mpu = NkUnits().metersPerUnit;
					ob.triplanarParams = NkVec4f{0.f, mpu > 0.f ? mpu : 1.f, 0.f, 0.f};

					NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
					NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
					if (ubo.IsValid())
						mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					mMesh->DrawAll(cmd, dc.mesh); // 1 instance, a SA position
					mObjectDrawIdx++;
				}
			}
		}

		NkBufferHandle NkRender3D::BonesDuDraw(uint32 k) {
			if (k == 0 || mDevice == nullptr) {
				return (mFrameSlot < mUBOBonesRing.Size()) ? mUBOBonesRing[mFrameSlot] : NkBufferHandle{};
			}
			if (mUBOBonesPool.Size() < mFramesInFlight) {
				mUBOBonesPool.Resize(mFramesInFlight);
			}
			if (mFrameSlot >= mUBOBonesPool.Size()) {
				return NkBufferHandle{};
			}
			NkVector<NkBufferHandle> &p = mUBOBonesPool[mFrameSlot];
			while (p.Size() < k) {
				p.PushBack(mDevice->CreateBuffer(NkBufferDesc::Uniform(kMaxBonesUBO * sizeof(NkMat4f))));
			}
			return p[k - 1];
		}

		namespace {
			// (16/10/2026, peau du patient) LA FIN DU BLOC OBJET DU NUANCEUR SKIN, apres
			// wetParams (224) : les couches cliniques (NkSkinLayers, du draw) et les
			// zones de l'atlas (NkSkinZones, du materiau du sous-maillage). Le
			// pincement [0, 1] est fait ICI, une fois, pas dans le nuanceur.
			//   skinLayers  (240) : x cyanose, y paleur, z rougeur, w ictere
			//   skinLayers2 (256) : x sueur ; y la peau se reconnait a sa couleur
			//                       (NkSkinZones::skinByColor, 0 ou 1) ; z, w la couleur de
			//                       CETTE peau (NkSkinZones::skinRefR, skinRefG ; 0 : aucune)
			//   zoneMucosa  (272) : l'ellipse UV des levres
			//   zoneEye     (288) : l'ellipse UV de l'ile de l'oeil
			struct NkSkinObjTail {
					NkVec4f skinLayers;
					NkVec4f skinLayers2;
					NkVec4f zoneMucosa;
					NkVec4f zoneEye;
			};

			static_assert(sizeof(NkSkinObjTail) == 64, "fin du bloc objet du nuanceur Skin");

			NkSkinObjTail NkSkinTail(const NkSkinLayers &s, const NkMaterialInstance *inst) {
				NkSkinObjTail t{};
				t.skinLayers = NkVec4f{NkClamp(s.cyanosis, 0.f, 1.f), NkClamp(s.pallor, 0.f, 1.f),
									   NkClamp(s.erythema, 0.f, 1.f), NkClamp(s.jaundice, 0.f, 1.f)};
				t.skinLayers2 = NkVec4f{NkClamp(s.sweat, 0.f, 1.f), 0.f, 0.f, 0.f};
				if (inst != nullptr) {
					t.zoneMucosa = inst->GetSkinZones().mucosa;
					t.zoneEye = inst->GetSkinZones().eye;
					t.skinLayers2.y = inst->GetSkinZones().skinByColor ? 1.f : 0.f;
					t.skinLayers2.z = inst->GetSkinZones().skinRefR;
					t.skinLayers2.w = inst->GetSkinZones().skinRefG;
				}
				return t;
			}
		} // namespace

		void NkRender3D::FlushSkinned(NkICommandBuffer *cmd) {
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;
			if (mSkinned.Empty())
				return;

			// Le pipeline skin doit etre lie AVANT tout draw skinne (il a son
			// propre vertex layout NkVertexSkinned + lit l'UBO de bones).
			// Sans ce bind, FlushSkinned utilisait le dernier pipeline (PBR) ->
			// aucun skinning (bug d'origine). No-op si pipeline non cree.
			if (!mSkinPipeline.IsValid()) {
				logger.Warnf("[NkRender3D] FlushSkinned: pipeline skin invalide, "
							 "skip %u draws skinnes\n",
							 (uint32)mSkinned.Size());
				return;
			}
			cmd->BindGraphicsPipeline(mSkinPipeline);

			// ── DIAGNOSTIC gated (NK_SKIN_DIAG) ──────────────────────────────
			// Preuve indirecte (sans capture pixel) que le skinning atteint le
			// GPU : pipeline skin valide + bones ring effectivement uploade
			// (lecture-retour du 1er bone : doit etre != 0). Sur les frames
			// suivantes les valeurs changent (anim) -> confirme la deformation.
			{
				static int sdiag = -1;
				static uint32 sframe = 0;
				if (sdiag == -1) {
					const char *v = getenv("NK_SKIN_DIAG");
					sdiag = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (sdiag && sframe < 80 && !mSkinned.Empty()) {
					NkBufferHandle rb =
						(mFrameSlot < mUBOBonesRing.Size()) ? mUBOBonesRing[mFrameSlot] : NkBufferHandle{};
					// Upload AVANT readback pour lire la donnee de CETTE frame.
					if (rb.IsValid() && mSkinned[0].boneMatrices.Size() >= 2) {
						uint32 n = (uint32)mSkinned[0].boneMatrices.Size();
						if (n > kMaxBonesUBO)
							n = kMaxBonesUBO;
						mDevice->WriteBuffer(rb, mSkinned[0].boneMatrices.Data(), n * sizeof(NkMat4f));
						// bone[1] = joint anime (SimpleSkin). On lit sa translation
						// (m12,m13,m14) DEPUIS LE BUFFER GPU. Si elle CHANGE entre
						// frames -> la matrice animee atteint bien le GPU -> le VS
						// skin (qui lit ce meme buffer en SRV t0) deforme le mesh.
						NkMat4f m1{};
						bool ok = mDevice->ReadBuffer(rb, &m1, sizeof(NkMat4f), sizeof(NkMat4f));
						// Log seulement toutes les ~12 frames pour rester lisible.
						if ((sframe % 12) == 0)
							logger.Info("[SKIN_DIAG] frame={0} slot={1} pipeline_valid={2} draws={3} readbackGPU={4} "
										"bone1_translate=({5}, {6}, {7})\n",
										sframe, mFrameSlot, mSkinPipeline.IsValid() ? 1 : 0, (uint32)mSkinned.Size(),
										ok ? 1 : 0, m1.data[12], m1.data[13], m1.data[14]);
					}
					sframe++;
				}
			}

			// Set global (set=0, camera/lights/env/shadow) du frame courant.
			// Re-bind PAR DRAW apres le re-bind du pipeline skin (cf. plus bas) :
			// sur DX12, changer de PSO/root signature (BindGraphicsPipeline)
			// invalide TOUS les root parameters -> les sets bindes AVANT le
			// dernier BindGraphicsPipeline sont perdus. Sur OpenGL le re-bind
			// est inoffensif (idempotent).
			NkDescSetHandle gs =
				mPendingMirrorActive
					? ((mFrameSlot < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[mFrameSlot]
																  : NkDescSetHandle{})
					: ((mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{});

			// Ring UBO bones du frame courant (BUG Vulkan flicker).
			NkBufferHandle bonesBuf =
				(mFrameSlot < mUBOBonesRing.Size()) ? mUBOBonesRing[mFrameSlot] : NkBufferHandle{};

			// Materiau pour set=2 (le frag skin sample tAlbedo/tNormal/tORM/
			// tEmissive). Fallback Default_PBR (textures white/normal 1x1) si le
			// drawcall n'a pas de materiau custom.
			NkMaterialInstance *fallback = nullptr;
			if (mMat) {
				if (!mFallbackMatInst.IsValid()) {
					auto *inst = mMat->CreateInstance(mMat->DefaultPBR());
					if (inst)
						mFallbackMatInst = inst->GetHandle();
				}
				fallback = mMat->GetInstance(mFallbackMatInst);
			}

			// UBO bones = mat4 bones[64] (std140). On clamp a 64 ; les squelettes
			// plus grands sont tronques (les indices > 63 sont clampes a 63 cote
			// shader). On ecrit toujours kMaxBonesUBO mat4 (le buffer fait cette
			// taille) avec identite au-dela de `count` pour eviter des matrices
			// stale d'un draw precedent qui collapseraient des vertices.
			const uint32 kMaxBones = kMaxBonesUBO; // taille de l'UBO alloue a Init
			NkMat4f bonesScratch[kMaxBonesUBO];
			uint32 drawSkinne = 0; // (05/10) chaque draw skinne a SES os
			for (auto &dc : mSkinned) {
				if (dc.boneMatrices.Empty())
					continue;
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (skinned): "
								  "drawIdx={0} >= max={1}, skipping draw\n",
								  mObjectDrawIdx, mObjectPoolCap);
					break;
				}
				uint32 count = (uint32)dc.boneMatrices.Size();
				if (count > kMaxBones)
					count = kMaxBones;
				const NkBufferHandle osDuDraw = drawSkinne == 0 ? bonesBuf : BonesDuDraw(drawSkinne);
				++drawSkinne;
				if (osDuDraw.IsValid()) {
					// Remplit le scratch : [0,count) = bones du draw, [count,64) =
					// identite (pad). Upload des 64 mat4 d'un coup (taille fixe UBO).
					for (uint32 b = 0; b < count; b++)
						bonesScratch[b] = dc.boneMatrices[b];
					for (uint32 b = count; b < kMaxBones; b++)
						bonesScratch[b] = NkMat4f::Identity();
					mDevice->WriteBuffer(osDuDraw, bonesScratch, kMaxBones * sizeof(NkMat4f));
				}

				// ObjectUBO du draw (set=1, binding=1) : ecrit AVANT BindInstance
				// (WriteBuffer = memcpy mapped, legal a tout moment ; aucun bind
				// d'etat). Le set=1 lui-meme est re-bind plus bas, apres le skin.
				// (08/10/2026) LE BLOC OBJET ENTIER. Il s'arretait a `p[8]` (176
				// octets) : `subsurfaceColor` et `shadowOverrides` gardaient ce que le
				// tampon contenait. Le shader Skin lit desormais shadowOverrides (.x :
				// la surface recoit l'ombre ; .z : le multiplicateur de biais) -- il
				// faut donc l'ECRIRE. subsurfaceColor prend son defaut documente (blanc,
				// NkDrawCall3D::subsurfaceColor).
				struct ObjB {
						NkMat4f m, nm;
						NkVec4f tint;
						float32 p[8];
						NkVec4f subsurfaceColor;
						NkVec4f shadowOverrides;
						NkVec4f triplanarParams;
						NkVec4f wetParams;
						NkSkinObjTail skin; // (16/10/2026) couches et zones de la peau
				} ob{};

				static_assert(sizeof(ObjB) == 304, "ObjB std140 skinned");
				static_assert(sizeof(ObjB) <= kObjectUBOBytes, "ObjB doit tenir dans le pool");

				ob.m = dc.transform;
				ob.nm = dc.transform.Inverse().Transpose();
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, dc.alpha};
				ob.subsurfaceColor = NkVec4f{1.f, 1.f, 1.f, 1.f};
				ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
				ob.skin =
					NkSkinTail(dc.skin, (dc.material.IsValid() && mMat) ? mMat->GetInstance(dc.material) : nullptr);
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob));
				if (os.IsValid() && osDuDraw.IsValid())
					mDevice->BindUniformBuffer(os, 4, osDuDraw); // (05/10) les os de CE draw

				// Materiau du draw (set=2). Custom si fourni, sinon fallback.
				NkMaterialInstance *matInst = fallback;
				if (dc.material.IsValid() && mMat) {
					auto *cand = mMat->GetInstance(dc.material);
					if (cand)
						matInst = cand;
				}

				// Phase M.8 (skinne) : multi-material par sous-mesh. Si
				// materialSlots non-vide, on dessine CHAQUE sous-mesh avec son
				// propre materiau glTF (BrainStem = 59 primitives, 59 couleurs).
				// Sinon comportement mono-draw historique (matInst pour tout).
				//
				// Note skinne : le PIPELINE reste TOUJOURS mSkinPipeline (vertex
				// layout NkVertexSkinned + program skin) ; seul le descriptor
				// set=2 (materiau : factors + textures) change par sous-mesh. On
				// ne bind donc pas le pipeline PBR du materiau ici : uniquement
				// BindInstance (upload UBO/textures si dirty) + re-bind du
				// skin/sets dans l'ordre DX12 (set0 global, set2 mat, set1 objet).
				const bool multiMat = !dc.materialSlots.Empty() && mMesh;

				if (multiMat) {
					const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
					static int sslot = -1;
					if (sslot == -1) {
						const char *v = getenv("NK_SKIN_DIAG");
						sslot = (v && v[0] && v[0] != '0') ? 1 : 0;
					}
					const NkMat4f dnm = dc.transform.Inverse().Transpose();
					for (uint32 si = 0; si < nSubs; ++si) {
						if (!AvailableObjects(1u))
							break;
						NkMaterialInstance *sInst = matInst; // fallback global
						if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
							auto *cand = mMat->GetInstance(dc.materialSlots[si]);
							if (cand)
								sInst = cand;
						}
						// ObjectUBO PROPRE au sous-mesh : le frag skin n'a pas d'UBO
						// materiau (set=2 = textures uniquement), il lit l'albedo via
						// uObj.tint -> vColor. On met donc tint = baseColorFactor du
						// materiau du sous-mesh (x dc.tint) pour que CHAQUE sous-mesh
						// prenne sa couleur (BrainStem = 59 materiaux unis distincts).
						NkVec4f alb = {1.f, 1.f, 1.f, 1.f};

						struct ObjB2 {
								NkMat4f m, nm;
								NkVec4f tint;
								float32 p[8];
								NkVec4f subsurfaceColor;
								NkVec4f shadowOverrides;
								NkVec4f triplanarParams;
								NkVec4f wetParams;
								NkSkinObjTail skin; // (16/10/2026) couches et zones de la peau
						} sob{};

						static_assert(sizeof(ObjB2) == 304, "ObjB2 std140 skinned");
						static_assert(sizeof(ObjB2) <= kObjectUBOBytes, "ObjB2 doit tenir dans le pool");

						sob.m = dc.transform;
						sob.nm = dnm;
						// (16/10/2026) Les couches viennent du draw (l'etat du patient), les
						// zones du materiau DE CE sous-maillage (son atlas).
						sob.skin = NkSkinTail(dc.skin, sInst);
						// (08/10/2026) Le bloc entier (voir ObjB plus haut) : l'ombre recue
						// suit le materiau du sous-maillage, comme dans le chemin opaque.
						sob.subsurfaceColor = NkVec4f{1.f, 1.f, 1.f, 1.f};
						sob.shadowOverrides =
							sInst ? NkVec4f{sInst->mReceiveShadow ? 1.f : 0.f, 0.f, sInst->mShadowBiasMul, 0.f}
								  : NkVec4f{1.f, 0.f, 1.f, 0.f};
						// Params PBR du materiau (le frag skin lit metallic/roughness/
						// aoStrength/... depuis uObj). Sans ca p[8]=0 -> ao=0 ->
						// aucun ambient -> modele sombre + bords qui bloom (glow).
						if (sInst) {
							const NkPBRParams &pbr = sInst->GetPBR();
							alb = pbr.albedo;
							sob.p[0] = pbr.metallic;
							sob.p[1] = pbr.roughness;
							sob.p[2] = pbr.ao;
							sob.p[3] = pbr.emissiveStrength;
							sob.p[4] = pbr.normalStrength;
							sob.p[5] = pbr.clearcoat;
							sob.p[6] = pbr.clearcoatRough;
							sob.p[7] = pbr.subsurface;
							// (14/10/2026, etude RENDU T5) La couleur de diffusion
							// suit le materiau, comme son intensite (p[7]) : le blanc
							// ecrit plus haut faisait d'une peau rosee (defaut du
							// materiau 1 ; 0,5 ; 0,3) une peau grise.
							sob.subsurfaceColor =
								NkVec4f{pbr.subsurfaceColor.x, pbr.subsurfaceColor.y, pbr.subsurfaceColor.z, 1.f};
						} else {
							sob.p[2] = 1.f;
							sob.p[1] = 0.5f; // ao=1, roughness=0.5 par defaut
						}
						sob.tint = {alb.x * dc.tint.x, alb.y * dc.tint.y, alb.z * dc.tint.z, dc.alpha * alb.w};
						NkBufferHandle subUbo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
						NkDescSetHandle subOs = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
						if (subUbo.IsValid())
							mDevice->WriteBuffer(subUbo, &sob, sizeof(sob));
						if (subOs.IsValid() && osDuDraw.IsValid())
							mDevice->BindUniformBuffer(subOs, 4, osDuDraw); // (05/10) les os de CE draw

						// Met a jour le descriptor du materiau du sous-mesh.
						if (sInst && mMat)
							mMat->BindInstance(cmd, sInst);

						// BindInstance a rebinde le pipeline PBR (mauvais layout)
						// -> on re-bind le pipeline skin + TOUS les sets a chaque
						// sous-mesh (correctif DX12 root-params).
						cmd->BindGraphicsPipeline(mSkinPipeline);
						if (gs.IsValid())
							cmd->BindDescriptorSet(gs, 0);
						if (sInst && sInst->GetDescSet().IsValid())
							cmd->BindDescriptorSet(sInst->GetDescSet(), 2);
						if (subOs.IsValid())
							cmd->BindDescriptorSet(subOs, 1);

						mMesh->BindMesh(cmd, dc.mesh);
						mMesh->DrawSubMesh(cmd, dc.mesh, si);
						mObjectDrawIdx++;
					}
					if (sslot) {
						static uint32 mmF = 0;
						if (mmF == 0 && nSubs > 0) {
							NkMaterialInstance *s0 = (dc.materialSlots.Size() > 0 && dc.materialSlots[0].IsValid())
														 ? mMat->GetInstance(dc.materialSlots[0])
														 : nullptr;
							NkVec4f a0 = s0 ? s0->GetPBR().albedo : NkVec4f{1, 1, 1, 1};
							logger.Info("[SKIN_MULTIMAT] {0} sous-meshes, sub0 albedo=({1},{2},{3})\n", nSubs, a0.x,
										a0.y, a0.z);
						}
						mmF++;
					}
					continue;
				}

				// BindInstance MET A JOUR le descriptor materiau (upload UBO +
				// textures si dirty) ET bind le pipeline PBR du materiau + le
				// set=2. On l'appelle pour l'effet de mise a jour ; le pipeline
				// PBR et les sets qu'il bind seront ECRASES juste apres.
				if (matInst && mMat)
					mMat->BindInstance(cmd, matInst);

				// CORRECTIF SKIN GPU + DX12 root-params : BindInstance rebinde le
				// pipeline PBR du materiau (layout NkVertex3D stride 56, SANS les
				// attributs aBoneIdx/aBoneWeight loc 6/7 et SANS le program skin).
				// On RE-BIND donc le pipeline skin. Sur DX12, ce changement de
				// PSO/root-signature INVALIDE tous les root parameters -> il faut
				// re-binder TOUS les sets APRES, dans l'ordre :
				//   set=0 (global), set=2 (materiau via GetDescSet), set=1 (objet).
				// Sans ca, set=0 (camera) et set=2 (textures) bindes avant le skin
				// sont perdus -> draw skin avec descriptors invalides -> rien ne
				// s'affiche sur DX11/DX12 (skin invisible). Sur OpenGL c'est
				// idempotent (deja fonctionnel).
				cmd->BindGraphicsPipeline(mSkinPipeline);
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
				if (matInst && matInst->GetDescSet().IsValid())
					cmd->BindDescriptorSet(matInst->GetDescSet(), 2);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);

				mMesh->BindMesh(cmd, dc.mesh);
				mMesh->DrawAll(cmd, dc.mesh);
				mObjectDrawIdx++;
			}
		}
	} // namespace renderer
} // namespace nkentseu
