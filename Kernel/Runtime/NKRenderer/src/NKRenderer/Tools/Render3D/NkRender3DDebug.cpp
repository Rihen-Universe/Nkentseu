/**
 * @file NkRender3DDebug.cpp
 * @brief NkRender3D : le dessin d'aide (lignes, points, surimpression d'édition, contour des faces).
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

		bool NkRender3D::EnsureDebugLinePipeline(NkRenderPassHandle currentRP) {
			if (mLinePipeline.IsValid() && mLinePipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mLineShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("DebugLine", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::DebugLine] shader compile FAIL\n");
					return false;
				}
				mLineShader = mShaderLib->GetRHIHandle(prog);
				if (!mLineShader.IsValid()) {
					logger.Errorf("[NkR3D::DebugLine] RHI handle FAIL\n");
					return false;
				}
			}
			if (mLinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mLinePipeline);
				mLinePipeline = {};
			}
			if (mLinePipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mLinePipelineNoDepth);
				mLinePipelineNoDepth = {};
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mLineShader;
			// Lignes debug depth-testées (cage d'édition, axes) : elles doivent COLLER à
			// la surface du modèle sans z-fighting ni flottement. Technique standard =
			// POLYGON OFFSET / depth-bias (cf. glPolygonOffset) : LESS_EQUAL (le coplanaire
			// passe) + lecture seule + biais négatif (tire vers la caméra) -> la cage
			// adhère pile au maillage, occluse par le reste de la scène.
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			pd.depthStencil.depthWriteEnable = false;
			pd.rasterizer = NkRasterizerDesc::NoCull();
			// LE BIAIS CONSTANT D'UNE LIGNE DOIT ETRE GRAND, EN ENTIERS (bug
			// constate par Rihen : axes du sol en pointilles, visibles ou non
			// selon l'angle de vue). Deux realites du materiel derriere ce choix :
			//   1. DX11 tronque ce champ en ENTIER d'unites de profondeur
			//      (2^-24 chacune) : -1.5 devenait -1, soit ~1e-7 -- RIEN.
			//   2. le terme de PENTE est defini pour des triangles ; pour une
			//      LIGNE, nombre de pilotes le calculent a zero. Les axes
			//      n'avaient donc AUCUN biais effectif, et le z-fight contre le
			//      sol coplanaire se decidait pixel par pixel -- les pointilles.
			// -64 unites ≈ 4e-6 : deux ordres de grandeur au-dessus du bruit
			// d'interpolation, toujours invisible a l'oeil.
			pd.rasterizer.depthBiasConst = -64.f;
			pd.rasterizer.depthBiasSlope = -1.5f;
			// Et BORNER le terme de pente la ou il existe : une ligne filant vers
			// l'horizon a un gradient de profondeur enorme, et -1.5 fois
			// « enorme » projette la profondeur hors de toute plage utile.
			pd.rasterizer.depthBiasClamp = -0.001f;
			pd.blend = NkBlendDesc::Opaque();
			pd.topology = NkPrimitiveTopology::NK_PrimitiveTopology_Line_List;
			pd.debugName = "DebugLine";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout); // set 0 = CameraUBO
			// vertex : pos vec3 (off 0) + couleur vec4 (off 12), stride 28
			pd.vertexLayout.AddBinding(0, 28, false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 12, "COLOR", 0);
			mLinePipeline = mDevice->CreateGraphicsPipeline(pd);
			mLinePipelineRP = currentRP;

			// Variante OVERLAY : mêmes réglages mais depth-test OFF -> lignes toujours
			// au-dessus de la scène (gizmos/marqueurs éditeur, façon Blender).
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.debugName = "DebugLineOverlay";
			mLinePipelineNoDepth = mDevice->CreateGraphicsPipeline(pd);

			logger.Info("[NkRender3D] DebugLine pipeline create: shader_valid={0} pipeline_valid={1} overlay_valid={2} "
						"rp.id={3}\n",
						mLineShader.IsValid() ? 1 : 0, mLinePipeline.IsValid() ? 1 : 0,
						mLinePipelineNoDepth.IsValid() ? 1 : 0, currentRP.id);
			return mLinePipeline.IsValid();
		}

		// Pipelines pour les TRIANGLES debug pleins (surlignage de faces, etc.) :
		// même shader/layout que les lignes (pos vec3 + couleur vec4), mais topologie
		// TRIANGLE_LIST + blend ALPHA. Variante depth (occluse) + overlay (au-dessus).
		bool NkRender3D::EnsureDebugTriOverlayPipeline(NkRenderPassHandle currentRP) {
			if (mTriPipeline.IsValid() && mTriPipelineRP == currentRP)
				return true;
			if (!EnsureDebugLinePipeline(currentRP))
				return false; // garantit mLineShader
			if (mTriPipeline.IsValid()) {
				mDevice->DestroyPipeline(mTriPipeline);
				mTriPipeline = {};
			}
			if (mTriPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mTriPipelineNoDepth);
				mTriPipelineNoDepth = {};
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mLineShader;
			// Surbrillance de face façon Blender : UN seul triangle coplanaire visible des
			// DEUX CÔTÉS. depthCompareOp=LESS_EQUAL (le coplanaire passe) + lecture seule
			// (pas d'occlusion mutuelle) + biais NÉGATIF (tire vers la caméra) -> gagne le
			// z-fight contre sa propre surface quel que soit le côté regardé, tout en
			// restant occlus par les AUTRES objets devant.
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			pd.depthStencil.depthWriteEnable = false;
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.rasterizer.depthBiasConst = -1.5f;
			pd.rasterizer.depthBiasSlope = -1.5f;
			pd.blend = NkBlendDesc::Alpha();
			pd.topology = NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List;
			pd.debugName = "DebugTriFill";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.vertexLayout.AddBinding(0, 28, false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 12, "COLOR", 0);
			mTriPipeline = mDevice->CreateGraphicsPipeline(pd);
			mTriPipelineRP = currentRP;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.debugName = "DebugTriFillOverlay";
			mTriPipelineNoDepth = mDevice->CreateGraphicsPipeline(pd);
			return mTriPipeline.IsValid();
		}

		// Pipeline point-sprite écran-constant (marqueurs de vertices façon Blender) :
		// shader EditPoint (billboard en espace écran), quads (TRIANGLE_LIST), stride 36
		// (pos3 + corner2 + rgba4). Même polygon-offset que le fill pour coller à la surface.
		bool NkRender3D::EnsureEditPointPipeline(NkRenderPassHandle currentRP) {
			if (mEditPointPipeline.IsValid() && mEditPointPipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mEditPointShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("EditPoint", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::EditPoint] shader compile FAIL\n");
					return false;
				}
				mEditPointShader = mShaderLib->GetRHIHandle(prog);
				if (!mEditPointShader.IsValid()) {
					logger.Errorf("[NkR3D::EditPoint] RHI handle FAIL\n");
					return false;
				}
			}
			if (mEditPointPipeline.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipeline);
				mEditPointPipeline = {};
			}
			if (mEditPointPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipelineNoDepth);
				mEditPointPipelineNoDepth = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mEditPointShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			pd.depthStencil.depthWriteEnable = false;
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.rasterizer.depthBiasConst = -2.0f;
			pd.rasterizer.depthBiasSlope = -2.0f;
			pd.blend = NkBlendDesc::Alpha();
			pd.topology = NkPrimitiveTopology::NK_PrimitiveTopology_Triangle_List;
			pd.debugName = "EditPoint";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.vertexLayout.AddBinding(0, 36, false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 12, "TEXCOORD", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 20, "COLOR", 0);
			mEditPointPipeline = mDevice->CreateGraphicsPipeline(pd);
			mEditPointPipelineRP = currentRP;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.debugName = "EditPointOverlay";
			mEditPointPipelineNoDepth = mDevice->CreateGraphicsPipeline(pd);
			return mEditPointPipeline.IsValid();
		}

		void NkRender3D::FlushDebug(NkICommandBuffer *cmd, NkRenderPassHandle currentRP, NkDescSetHandle gs) {
			// DIAG (NK_WIRE_DRAWDIAG=1) : compte ce qui est REELLEMENT emis par frame.
			// Sert a comparer mode OBJET vs mode EDITION (surdessin des aretes).
			{
				static int32 diag = -1;
				if (diag == -1) {
					const char *dv = getenv("NK_WIRE_DRAWDIAG");
					diag = (dv && dv[0] && dv[0] != '0') ? 1 : 0;
				}
				if (diag) {
					static uint32 nD = 0;
					if (nD < 40u)
						logger.Info("[WireDraw] n={0} ngonWire={1} ngonVerts={2} (={3} aretes) editLineV={4} "
									"(={5} aretes) editTriV={6} editPointV={7} debugLines={8} debugTris={9}\n",
									(int32)nD, mNgonWire ? 1 : 0, (int32)mNgonWireN, (int32)(mNgonWireN / 2),
									(int32)mEditLineN, (int32)(mEditLineN / 2), (int32)mEditTriN, (int32)mEditPointN,
									(int32)mDebugLines.Size(), (int32)mDebugTriangles.Size());
					nD++;
				}
			}
			// ── Batch persistant d'aretes N-GON (mode wireframe sans diagonales) ──
			// Un seul draw, buffer garde d'une frame sur l'autre. Depth-teste : les
			// aretes s'occultent correctement contre la grille/le sol.
			if (mNgonWire && mNgonWireN && EnsureDebugLinePipeline(currentRP) && mLinePipeline.IsValid()) {
				// Buffer du slot de CETTE frame (remis a niveau ici, jamais pendant qu'une
				// frame precedente le lit) -> plus de scintillement du fil de fer.
				const NkBufferHandle wb = NgonWireBufferForFrame();
				if (wb.IsValid()) {
					cmd->BindGraphicsPipeline(mLinePipeline);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, wb, 0);
					cmd->Draw(mNgonWireN);
				}
			}
			// ── Edit overlay PERSISTANT (cage/faces/points) : rendu chaque frame depuis
			//    des buffers GPU gardés (aucune reconstruction CPU tant que rien ne
			//    change). Faces/points d'abord (fill), puis la cage par-dessus. ────────
			// Faces (fill translucide) : pipeline triangles.
			if (mEditTriN && EnsureDebugTriOverlayPipeline(currentRP)) {
				NkPipelineHandle tp = mEditOverlayNoDepth ? mTriPipelineNoDepth : mTriPipeline;
				const NkBufferHandle b =
					EditBufForFrame(mEditTriRing, mEditTriRingCap, mEditTriDirty, mEditTriCPU, mEditTriN, 7);
				if (tp.IsValid() && b.IsValid()) {
					cmd->BindGraphicsPipeline(tp);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, b, 0);
					cmd->Draw(mEditTriN);
				}
			}
			// Points (marqueurs de vertices) : pipeline POINT SPRITE écran-constant.
			if (mEditPointN && EnsureEditPointPipeline(currentRP)) {
				NkPipelineHandle pp = mEditOverlayNoDepth ? mEditPointPipelineNoDepth : mEditPointPipeline;
				const NkBufferHandle b =
					EditBufForFrame(mEditPointRing, mEditPointRingCap, mEditPointDirty, mEditPointCPU, mEditPointN, 9);
				if (pp.IsValid() && b.IsValid()) {
					cmd->BindGraphicsPipeline(pp);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, b, 0);
					cmd->Draw(mEditPointN);
				}
			}
			if (mEditLineN && EnsureDebugLinePipeline(currentRP)) {
				NkPipelineHandle lp = mEditOverlayNoDepth ? mLinePipelineNoDepth : mLinePipeline;
				const NkBufferHandle b =
					EditBufForFrame(mEditLineRing, mEditLineRingCap, mEditLineDirty, mEditLineCPU, mEditLineN, 7);
				if (lp.IsValid() && b.IsValid()) {
					cmd->BindGraphicsPipeline(lp);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, b, 0);
					cmd->Draw(mEditLineN);
				}
			}

			if (mDebugLines.Empty() && mDebugTriangles.Empty())
				return;

			// ── 0. TRIANGLES debug pleins (surlignage de faces) : AVANT les lignes,
			//        pour que la cage/les points passent par-dessus le fill. ────────
			if (!mDebugTriangles.Empty() && EnsureDebugTriOverlayPipeline(currentRP)) {
				struct LV {
						float x, y, z, r, g, b, a;
				};

				NkVector<LV> tv;
				tv.Reserve(mDebugTriangles.Size() * 3);
				auto emitT = [&](const DebugTri &t) {
					tv.PushBack({t.a.x, t.a.y, t.a.z, t.color.x, t.color.y, t.color.z, t.color.w});
					tv.PushBack({t.b.x, t.b.y, t.b.z, t.color.x, t.color.y, t.color.z, t.color.w});
					tv.PushBack({t.c.x, t.c.y, t.c.z, t.color.x, t.color.y, t.color.z, t.color.w});
				};
				for (uint32 i = 0; i < mDebugTriangles.Size(); ++i)
					if (!mDebugTriangles[i].overlay)
						emitT(mDebugTriangles[i]);
				const uint32 tNormal = (uint32)tv.Size();
				for (uint32 i = 0; i < mDebugTriangles.Size(); ++i)
					if (mDebugTriangles[i].overlay)
						emitT(mDebugTriangles[i]);
				const uint32 tcount = (uint32)tv.Size();
				const uint32 tOverlay = tcount - tNormal;
				// ── CROCHET : LES DEUX FILES, SEPAREMENT ────────────────────
				// ⚠️ C'EST LA SEULE MESURE QUI SEPARE DEUX CAUSES OPPOSEES. Le gizmo de
				//    l'editeur et les marqueurs de sommets partent par le MEME appel
				//    (`DrawDebugTriangle`) et atterrissent dans le MEME tampon ; leur seule
				//    difference est `overlay`. Le gizmo se voit, les marqueurs non. Si
				//    le compte depth-teste est non nul et que son pipeline est valide, alors
				//    on TRACE et ca ne PEINT pas -- le dessin est disculpe, et le suspect
				//    devient l'etat de profondeur de la passe. `NK_DEBUGTRI_PROBE=1`.
				static const bool dbgTriProbe = []() {
					const char *v = getenv("NK_DEBUGTRI_PROBE");
					return v && v[0] && v[0] != '0';
				}();
				if (dbgTriProbe) {
					static uint32 nT = 0u;
					if (nT < 40u) {
						logger.Info("[DebugTri] n={0} triangles={1} dont depth-teste={2} overlay={3} "
									"pipeline(depth)={4} pipeline(overlay)={5} passe-changee={6}\n",
									(int32)nT, (int32)(tcount / 3u), (int32)(tNormal / 3u), (int32)(tOverlay / 3u),
									mTriPipeline.IsValid() ? 1 : 0, mTriPipelineNoDepth.IsValid() ? 1 : 0,
									(mTriPipelineRP == currentRP) ? 0 : 1);
						++nT;
					}
				}
				if (tcount > 0) {
					// Ring par frame en vol (ce contenu est reecrit CHAQUE frame).
					const NkBufferHandle tb =
						DebugRingUpload(mTriVBORing, mTriVBORingCap, tv.Data(), tcount, (uint32)sizeof(LV));
					if (tb.IsValid() && tNormal > 0) {
						cmd->BindGraphicsPipeline(mTriPipeline);
						if (gs.IsValid())
							cmd->BindDescriptorSet(gs, 0);
						cmd->BindVertexBuffer(0, tb, 0);
						cmd->Draw(tNormal);
					}
					if (tb.IsValid() && tOverlay > 0 && mTriPipelineNoDepth.IsValid()) {
						cmd->BindGraphicsPipeline(mTriPipelineNoDepth);
						if (gs.IsValid())
							cmd->BindDescriptorSet(gs, 0);
						cmd->BindVertexBuffer(0, tb, (uint64)tNormal * sizeof(LV));
						cmd->Draw(tOverlay);
					}
				}
				// Purge O(n) (mêmes règles que les lignes).
				uint32 tkeep = 0;
				for (uint32 i = 0; i < (uint32)mDebugTriangles.Size(); ++i) {
					if (mDebugTriangles[i].life <= 0.f)
						continue;
					mDebugTriangles[i].life -= mCtx.deltaTime;
					if (mDebugTriangles[i].life <= 0.f)
						continue;
					if (tkeep != i)
						mDebugTriangles[tkeep] = mDebugTriangles[i];
					++tkeep;
				}
				mDebugTriangles.Resize(tkeep);
			}

			if (mDebugLines.Empty())
				return;

			// ── 1. RENDU des lignes courantes ────────────────────────────────────
			if (EnsureDebugLinePipeline(currentRP)) {
				// Vertices : 2 par ligne (a,b) avec la couleur. Stride 28.
				// On range les lignes NORMALES (depth ON) d'abord, puis les lignes
				// OVERLAY (depth OFF), dans le MÊME VBO -> deux Draw depuis un offset.
				struct LV {
						float x, y, z, r, g, b, a;
				};

				NkVector<LV> verts;
				verts.Reserve(mDebugLines.Size() * 2);
				auto emit = [&](const DebugLine &l) {
					verts.PushBack({l.a.x, l.a.y, l.a.z, l.color.x, l.color.y, l.color.z, l.color.w});
					verts.PushBack({l.b.x, l.b.y, l.b.z, l.color.x, l.color.y, l.color.z, l.color.w});
				};
				for (uint32 i = 0; i < mDebugLines.Size(); ++i)
					if (!mDebugLines[i].overlay)
						emit(mDebugLines[i]);
				const uint32 vNormal = (uint32)verts.Size();
				for (uint32 i = 0; i < mDebugLines.Size(); ++i)
					if (mDebugLines[i].overlay)
						emit(mDebugLines[i]);
				const uint32 vcount = (uint32)verts.Size();
				const uint32 vOverlay = vcount - vNormal;
				const uint64 bytes = (uint64)vcount * sizeof(LV);

				// Ring par frame en vol (ce contenu est reecrit CHAQUE frame) :
				// un buffer unique serait reecrit pendant que le GPU le lit encore.
				(void)bytes;
				const NkBufferHandle lb =
					DebugRingUpload(mLineVBORing, mLineVBORingCap, verts.Data(), vcount, (uint32)sizeof(LV));

				// Lot 1 : lignes normales (depth-test ON).
				if (lb.IsValid() && vNormal > 0) {
					cmd->BindGraphicsPipeline(mLinePipeline);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, lb, 0);
					cmd->Draw(vNormal);
				}
				// Lot 2 : lignes OVERLAY (depth-test OFF) -> toujours au-dessus.
				if (lb.IsValid() && vOverlay > 0 && mLinePipelineNoDepth.IsValid()) {
					cmd->BindGraphicsPipeline(mLinePipelineNoDepth);
					if (gs.IsValid())
						cmd->BindDescriptorSet(gs, 0);
					cmd->BindVertexBuffer(0, lb, (uint64)vNormal * sizeof(LV));
					cmd->Draw(vOverlay);
				}
			}

			// ── 2. PURGE (après rendu) : one-frame (life<=0) retirées ; persistantes
			//        (life>0) décrémentées et retirées si expirées. Évite l'accumulation.
			// COMPACTION EN PLACE O(n) : indispensable quand beaucoup de lignes
			// one-frame sont émises par frame (ex. cage d'un mesh en Edit Mode :
			// des milliers d'arêtes). Un RemoveAt(i) par ligne serait O(n²) et
			// ferait chuter le framerate (12k arêtes -> ~144M ops/frame).
			uint32 keep = 0;
			for (uint32 i = 0; i < (uint32)mDebugLines.Size(); ++i) {
				if (mDebugLines[i].life <= 0.f)
					continue; // one-frame -> drop
				mDebugLines[i].life -= mCtx.deltaTime;
				if (mDebugLines[i].life <= 0.f)
					continue; // persistante expirée -> drop
				if (keep != i)
					mDebugLines[keep] = mDebugLines[i]; // survit -> compacte
				++keep;
			}
			mDebugLines.Resize(keep);
		}

		// ── Phase E.6 : Light cookies 3D ─────────────────────────────────────────
		void NkRender3D::SetLightCookie3D(uint32 slot, NkTextureHandle tex) {
			if (slot >= kMaxCookies3D || !mResources)
				return;
			if (slot == kMaxCookies3D - 1u) { // la prise partagée avec les nuages : le motif de l'application l'emporte
				mCookie7Used = tex.IsValid();
				mCloudShadowBound = false;
			}
			if (slot == kMaxCookies3D - 2u) { // la même règle pour la carte de l'abri de la pluie
				mCookie6Used = tex.IsValid();
				mRainShelterBound = false;
			}
			BindCookie(slot, tex);
		}

		void NkRender3D::BindCookie(uint32 slot, NkTextureHandle tex, bool texels) {
			NkTextureHandle bind = tex.IsValid() ? tex : mResources->GetWhiteTex();
			NkSamplerHandle samp = texels ? mResources->GetSamplerNearestClamp() : mResources->GetSamplerLinearRepeat();
			// Bind sur tous les slots du ring (chaque slot a son descriptor set).
			// Phase Planar Reflection fix 2026-05-24 : aussi sur le ring mirror.
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				if (mGlobalSetRing[i].IsValid()) {
					mDevice->BindTextureSampler(mGlobalSetRing[i], 13 + slot, bind, samp);
				}
				if (i < mGlobalSetMirrorRing.Size() && mGlobalSetMirrorRing[i].IsValid()) {
					mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], 13 + slot, bind, samp);
				}
			}
		}

		// ── Phase E.6b : Light cube cookies ──────────────────────────────────────
		void NkRender3D::SetLightCookieCube3D(uint32 slot, NkTextureHandle cubeTex) {
			if (slot >= kMaxCookiesCube3D || !mResources)
				return;
			NkTextureHandle bind = cubeTex.IsValid() ? cubeTex : mDefaultCubeWhite;
			NkSamplerHandle samp = mResources->GetSamplerLinearRepeat();
			// Phase Planar Reflection fix 2026-05-24 : aussi sur le ring mirror.
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				if (mGlobalSetRing[i].IsValid()) {
					mDevice->BindTextureSampler(mGlobalSetRing[i], 21 + slot, bind, samp);
				}
				if (i < mGlobalSetMirrorRing.Size() && mGlobalSetMirrorRing[i].IsValid()) {
					mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], 21 + slot, bind, samp);
				}
			}
		}

		// ── Debug gizmos ─────────────────────────────────────────────────────────
		void NkRender3D::DrawDebugLine(NkVec3f a, NkVec3f b, NkVec4f color, float32 life, bool overlay) {
			// life<=0 => ligne "une frame" (rendue puis purgée par FlushDebug, évite
			// l'accumulation à haut FPS). life>0 => persiste cette durée (secondes).
			// overlay=true => rendue sans depth-test (toujours au-dessus, gizmo éditeur).
			mDebugLines.PushBack({a, b, color, life, overlay});
		}

		void NkRender3D::DrawDebugTriangle(NkVec3f a, NkVec3f b, NkVec3f c, NkVec4f color, float32 life, bool overlay) {
			mDebugTriangles.PushBack({a, b, c, color, life, overlay});
		}

		// ── Edit overlay persistant ────────────────────────────────────────────────
		// La copie CPU est l'AUTORITE : on n'ecrit jamais dans un buffer GPU ici (une
		// frame en vol pourrait le lire). Tous les slots sont marques perimes ; chacun
		// sera remis a niveau par EditBufForFrame au moment ou il est dessine.
		void NkRender3D::UploadEditBuf(NkVector<float32> &cpu, NkVector<uint8> &dirty, const float *v, uint32 vcount,
									   uint32 floatsPerVertex) {
			if (vcount == 0) {
				cpu.Clear();
				for (uint32 s = 0; s < (uint32)dirty.Size(); s++)
					dirty[s] = 1;
				return;
			}
			cpu.Resize(vcount * floatsPerVertex);
			if (v)
				memcpy(cpu.Data(), v, (size_t)vcount * floatsPerVertex * sizeof(float));
			for (uint32 s = 0; s < (uint32)dirty.Size(); s++)
				dirty[s] = 1;
		}

		// Buffer du slot COURANT, remis a niveau depuis la copie CPU juste avant le draw.
		NkBufferHandle NkRender3D::EditBufForFrame(NkVector<NkBufferHandle> &ring, NkVector<uint32> &caps,
												   NkVector<uint8> &dirty, const NkVector<float32> &cpu, uint32 vcount,
												   uint32 floatsPerVertex) {
			const uint32 slots = (mFramesInFlight < 1u) ? 1u : mFramesInFlight;
			if ((uint32)ring.Size() != slots) {
				for (uint32 s = 0; s < (uint32)ring.Size(); s++)
					if (ring[s].IsValid())
						mDevice->DestroyBuffer(ring[s]);
				ring.Clear();
				caps.Clear();
				dirty.Clear();
				ring.Resize(slots);
				caps.Resize(slots);
				dirty.Resize(slots);
				for (uint32 s = 0; s < slots; s++) {
					ring[s] = NkBufferHandle{};
					caps[s] = 0;
					dirty[s] = 1;
				}
			}
			const uint32 slot = (mFrameSlot < slots) ? mFrameSlot : 0u;
			if (vcount == 0)
				return NkBufferHandle{};
			const uint32 strideBytes = floatsPerVertex * (uint32)sizeof(float);
			if (!ring[slot].IsValid() || caps[slot] < vcount) {
				if (ring[slot].IsValid())
					mDevice->DestroyBuffer(ring[slot]);
				caps[slot] = vcount + 256u;
				ring[slot] = mDevice->CreateBuffer(NkBufferDesc::VertexDynamic((uint64)caps[slot] * strideBytes));
				dirty[slot] = 1; // buffer neuf -> contenu complet a ecrire
			}
			if (dirty[slot] && (uint64)vcount * floatsPerVertex <= (uint64)cpu.Size()) {
				mDevice->WriteBuffer(ring[slot], cpu.Data(), (uint64)vcount * strideBytes, 0);
				dirty[slot] = 0;
			}
			return ring[slot];
		}

		void NkRender3D::SetEditOverlayLines(const float *v, uint32 n) {
			UploadEditBuf(mEditLineCPU, mEditLineDirty, v, n, 7);
			mEditLineN = n;
		}

		void NkRender3D::SetEditOverlayTris(const float *v, uint32 n) {
			UploadEditBuf(mEditTriCPU, mEditTriDirty, v, n, 7);
			mEditTriN = n;
		}

		// Points = sprites écran-constant : vertex = pos3 + corner2(px) + rgba4 = 9 float.
		void NkRender3D::SetEditOverlayPoints(const float *v, uint32 n) {
			UploadEditBuf(mEditPointCPU, mEditPointDirty, v, n, 9);
			mEditPointN = n;
		}

		// Ring des VBO debug « une frame » (lignes/triangles de gizmo) : le contenu est
		// entierement reconstruit chaque frame, il suffit donc d'ecrire le slot courant.
		NkBufferHandle NkRender3D::DebugRingUpload(NkVector<NkBufferHandle> &ring, NkVector<uint32> &caps,
												   const void *v, uint32 vcount, uint32 strideBytes) {
			const uint32 slots = (mFramesInFlight < 1u) ? 1u : mFramesInFlight;
			if ((uint32)ring.Size() != slots) {
				for (uint32 s = 0; s < (uint32)ring.Size(); s++)
					if (ring[s].IsValid())
						mDevice->DestroyBuffer(ring[s]);
				ring.Clear();
				caps.Clear();
				ring.Resize(slots);
				caps.Resize(slots);
				for (uint32 s = 0; s < slots; s++) {
					ring[s] = NkBufferHandle{};
					caps[s] = 0;
				}
			}
			const uint32 slot = (mFrameSlot < slots) ? mFrameSlot : 0u;
			if (vcount == 0 || !v)
				return NkBufferHandle{};
			if (!ring[slot].IsValid() || caps[slot] < vcount) {
				if (ring[slot].IsValid())
					mDevice->DestroyBuffer(ring[slot]);
				caps[slot] = vcount + 256u;
				ring[slot] = mDevice->CreateBuffer(NkBufferDesc::VertexDynamic((uint64)caps[slot] * strideBytes));
			}
			mDevice->WriteBuffer(ring[slot], v, (uint64)vcount * strideBytes, 0);
			return ring[slot];
		}

		// ── Batch d'aretes n-gon : RING PAR FRAME EN VOL ──────────────────────────
		// Marque la plage [firstVertex, firstVertex+count) comme perimee POUR TOUS LES
		// SLOTS : chaque frame en vol a son propre buffer, chacun doit donc recevoir la
		// modification, mais a son propre rythme (au moment ou il est dessine).
		void NkRender3D::NgonWireMarkDirty(uint32 firstVertex, uint32 count) {
			if (count == 0)
				return;
			const uint32 lo = firstVertex, hi = firstVertex + count;
			for (uint32 s = 0; s < (uint32)mNgonWireDirtyLo.Size(); s++) {
				if (mNgonWireDirtyHi[s] <= mNgonWireDirtyLo[s]) { // slot propre -> nouvelle plage
					mNgonWireDirtyLo[s] = lo;
					mNgonWireDirtyHi[s] = hi;
				} else { // coalesce (une seule plage par slot : simple et suffisant ici)
					mNgonWireDirtyLo[s] = (lo < mNgonWireDirtyLo[s]) ? lo : mNgonWireDirtyLo[s];
					mNgonWireDirtyHi[s] = (hi > mNgonWireDirtyHi[s]) ? hi : mNgonWireDirtyHi[s];
				}
			}
		}

		// Buffer du slot COURANT, remis a niveau depuis la copie CPU juste avant le draw.
		// C'est le SEUL endroit qui ecrit dans un buffer du ring -> on n'ecrit jamais dans
		// celui qu'une frame encore en vol est en train de lire (cause du clignotement).
		NkBufferHandle NkRender3D::NgonWireBufferForFrame() {
			const uint32 slots = (mFramesInFlight < 1u) ? 1u : mFramesInFlight;
			if ((uint32)mNgonWireRing.Size() != slots) {
				for (uint32 s = 0; s < (uint32)mNgonWireRing.Size(); s++)
					if (mNgonWireRing[s].IsValid())
						mDevice->DestroyBuffer(mNgonWireRing[s]);
				mNgonWireRing.Clear();
				mNgonWireRingCap.Clear();
				mNgonWireDirtyLo.Clear();
				mNgonWireDirtyHi.Clear();
				mNgonWireRing.Resize(slots);
				mNgonWireRingCap.Resize(slots);
				mNgonWireDirtyLo.Resize(slots);
				mNgonWireDirtyHi.Resize(slots);
				for (uint32 s = 0; s < slots; s++) {
					mNgonWireRing[s] = NkBufferHandle{};
					mNgonWireRingCap[s] = 0;
					mNgonWireDirtyLo[s] = 0;
					mNgonWireDirtyHi[s] = mNgonWireN; // tout est a uploader
				}
			}
			const uint32 slot = (mFrameSlot < slots) ? mFrameSlot : 0u;
			if (mNgonWireN == 0)
				return mNgonWireRing[slot];
			if (!mNgonWireRing[slot].IsValid() || mNgonWireRingCap[slot] < mNgonWireN) {
				if (mNgonWireRing[slot].IsValid())
					mDevice->DestroyBuffer(mNgonWireRing[slot]);
				mNgonWireRingCap[slot] = mNgonWireN + 256u;
				mNgonWireRing[slot] = mDevice->CreateBuffer(
					NkBufferDesc::VertexDynamic((uint64)mNgonWireRingCap[slot] * 7 * sizeof(float)));
				mNgonWireDirtyLo[slot] = 0; // buffer neuf -> contenu COMPLET a ecrire
				mNgonWireDirtyHi[slot] = mNgonWireN;
			}
			uint32 lo = mNgonWireDirtyLo[slot], hi = mNgonWireDirtyHi[slot];
			if (hi > mNgonWireN)
				hi = mNgonWireN;
			if (hi > lo && (uint64)hi * 7 <= (uint64)mNgonWireCPU.Size())
				mDevice->WriteBuffer(mNgonWireRing[slot], mNgonWireCPU.Data() + (uint64)lo * 7,
									 (uint64)(hi - lo) * 7 * sizeof(float), (uint64)lo * 7 * sizeof(float));
			// DIAG (NK_WIRE_SLOTDIAG=1) : trace la suite des slots reellement utilises.
			// Sert a prouver que deux frames CONSECUTIVES ne retombent jamais sur le
			// meme slot (sinon = ecriture d'un buffer encore lu par le GPU).
			{
				static int32 diag = -1;
				if (diag == -1) {
					const char *dv = getenv("NK_WIRE_SLOTDIAG");
					diag = (dv && dv[0] && dv[0] != '0') ? 1 : 0;
				}
				if (diag) {
					static uint32 nDiag = 0;
					static uint32 prevSlot = 0xFFFFFFFFu;
					static uint32 collisions = 0;
					if (slot == prevSlot)
						collisions++;
					if (nDiag < 60u)
						logger.Info("[WireSlot] n={0} devFrameIdx={1} devMaxFIF={2} slots={3} slot={4} "
									"upload=[{5},{6}) verts={7} collisionsConsecutives={8}\n",
									(int32)nDiag, (int32)mDevice->GetFrameIndex(),
									(int32)mDevice->GetMaxFramesInFlight(), (int32)slots, (int32)slot, (int32)lo,
									(int32)hi, (int32)mNgonWireN, (int32)collisions);
					prevSlot = slot;
					nDiag++;
				}
			}
			mNgonWireDirtyLo[slot] = 0;
			mNgonWireDirtyHi[slot] = 0; // slot a jour
			return mNgonWireRing[slot];
		}

		void NkRender3D::SetNgonWireLines(const float *v, uint32 n) {
			mNgonWireCPU.Resize(n * 7u);
			if (n > 0 && v)
				memcpy(mNgonWireCPU.Data(), v, (size_t)n * 7 * sizeof(float));
			mNgonWireN = n;
			// Batch entierement reconstruit -> TOUT est perime dans CHAQUE slot.
			for (uint32 s = 0; s < (uint32)mNgonWireDirtyLo.Size(); s++) {
				mNgonWireDirtyLo[s] = 0;
				mNgonWireDirtyHi[s] = n;
			}
		}

		// Reecrit UNIQUEMENT la tranche [firstVertex, firstVertex+count) : les aretes
		// d'une primitive sont calculees une fois pour toutes, seule la transform d'un
		// objet qui bouge oblige a re-transformer SA tranche. On patche la copie CPU
		// (autorite) et on marque la plage perimee dans TOUS les slots du ring.
		void NkRender3D::UpdateNgonWireLines(const float *v, uint32 firstVertex, uint32 count) {
			if (!v || count == 0 || (uint64)(firstVertex + count) * 7 > (uint64)mNgonWireCPU.Size())
				return;
			memcpy(mNgonWireCPU.Data() + (uint64)firstVertex * 7, v, (size_t)count * 7 * sizeof(float));
			NgonWireMarkDirty(firstVertex, count);
		}

		void NkRender3D::ClearNgonWire() {
			mNgonWireN = 0;
		}

		void NkRender3D::SetEditOverlayXray(bool xray) {
			mEditOverlayNoDepth = xray;
		}

		void NkRender3D::ClearEditOverlay() {
			mEditLineN = mEditTriN = mEditPointN = 0;
		}

		void NkRender3D::DrawDebugSphere(NkVec3f c, float32 r, NkVec4f color) {
			const int N = 16;
			for (int i = 0; i < N; i++) {
				float32 a0 = 2 * 3.14159f * i / N, a1 = 2 * 3.14159f * (i + 1) / N;
				DrawDebugLine({c.x + cosf(a0) * r, c.y + sinf(a0) * r, c.z},
							  {c.x + cosf(a1) * r, c.y + sinf(a1) * r, c.z}, color);
			}
		}

		void NkRender3D::DrawDebugAABB(const NkAABB &box, NkVec4f color) {
			NkVec3f mn = box.min, mx = box.max;
			DrawDebugLine({mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, color);
			DrawDebugLine({mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, color);
			DrawDebugLine({mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z}, color);
			DrawDebugLine({mn.x, mx.y, mn.z}, {mn.x, mn.y, mn.z}, color);
			DrawDebugLine({mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, color);
			DrawDebugLine({mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, color);
			DrawDebugLine({mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z}, color);
			DrawDebugLine({mn.x, mx.y, mx.z}, {mn.x, mn.y, mx.z}, color);
			DrawDebugLine({mn.x, mn.y, mn.z}, {mn.x, mn.y, mx.z}, color);
			DrawDebugLine({mx.x, mn.y, mn.z}, {mx.x, mn.y, mx.z}, color);
			DrawDebugLine({mx.x, mx.y, mn.z}, {mx.x, mx.y, mx.z}, color);
			DrawDebugLine({mn.x, mx.y, mn.z}, {mn.x, mx.y, mx.z}, color);
		}

		void NkRender3D::DrawDebugAxes(const NkMat4f &t, float32 s) {
			NkVec3f orig = {t[3][0], t[3][1], t[3][2]};
			DrawDebugLine(orig, {orig.x + t[0][0] * s, orig.y + t[0][1] * s, orig.z + t[0][2] * s}, {1, 0, 0, 1});
			DrawDebugLine(orig, {orig.x + t[1][0] * s, orig.y + t[1][1] * s, orig.z + t[1][2] * s}, {0, 1, 0, 1});
			DrawDebugLine(orig, {orig.x + t[2][0] * s, orig.y + t[2][1] * s, orig.z + t[2][2] * s}, {0, 0, 1, 1});
		}

		void NkRender3D::DrawDebugGrid(NkVec3f o, float32 sp, int32 lines, NkVec4f color) {
			float32 ext = sp * lines * 0.5f;
			for (int32 i = -lines / 2; i <= lines / 2; i++) {
				float32 f = (float32)i * sp;
				DrawDebugLine({o.x + f, o.y, o.z - ext}, {o.x + f, o.y, o.z + ext}, color);
				DrawDebugLine({o.x - ext, o.y, o.z + f}, {o.x + ext, o.y, o.z + f}, color);
			}
		}

		void NkRender3D::DrawDebugArrow(NkVec3f from, NkVec3f to, NkVec4f color) {
			DrawDebugLine(from, to, color);
		}

		// =====================================================================
		// DEBUG : triangle minimal Vulkan (isolation bug PBR)
		// ----------------------------------------------------------------------
		// Pipeline le plus simple possible :
		//   - Vertex layout = 1 binding, 1 attribut (vec3 position) = 12 bytes
		//   - Aucun descriptor set, aucun UBO, aucun sampler
		//   - Shader VS qui ecrit gl_Position = vec4(aPos.xy, 0.5, 1.0)
		//   - Shader FS qui ecrit fragColor = vec4(vColor, 1.0) (degrade)
		//   - 3 vertices NDC : grand triangle qui couvre l'ecran
		//
		// Si CE pipeline ne dessine pas en VK, le bug est structurel (RP, FB,
		// pipeline state, vertex format, ou compilation glslang).
		// S'il dessine, on ajoute graduellement (UBO -> 2 sets -> NkVertex3D)
		// jusqu'a reproduire le bug PBR.
		// =====================================================================
		bool NkRender3D::EnsureDebugTriangle(NkRenderPassHandle currentRP) {
			if (mDebugInited && mDebugPipelineRP == currentRP)
				return mDebugPipeline.IsValid();

			// 1. Compile shader debug (VK : Resources/.../DebugTri/VK/debugtri.*)
			//    LoadOrCompileVF retourne un handle Renderer-side (cache lookup),
			//    PAS le RHI shader handle attendu par CreateGraphicsPipeline.
			//    Il faut convertir via GetRHIHandle (cf. mPBRShader plus haut).
			if (!mDebugShader.IsValid()) {
				if (!mShaderLib)
					return false;
				auto progHandle = mShaderLib->LoadOrCompileVF("DebugTri", "", "");
				if (!progHandle.IsValid()) {
					logger.Errorf("[NkR3D::DebugTriangle] shader compile FAIL\n");
					return false;
				}
				mDebugShader = mShaderLib->GetRHIHandle(progHandle);
				if (!mDebugShader.IsValid()) {
					// ⚠ `Errorf` = famille printf : `%u`, pas `{0}` (l'id était perdu).
					logger.Errorf("[NkR3D::DebugTriangle] shader RHI handle FAIL (prog id=%u)\n",
								  (uint32)progHandle.id);
					return false;
				}
			}

			// 2. VBO 3 vertices NDC. Grand triangle qui couvre tout l'ecran :
			//    - bottom-left   (-0.9, -0.9, 0)
			//    - bottom-right  ( 0.9, -0.9, 0)
			//    - top-center    ( 0.0,  0.9, 0)
			if (!mDebugVBO.IsValid()) {
				struct V {
						float x, y, z;
				};

				V verts[3] = {
					{-0.9f, -0.9f, 0.f},
					{0.9f, -0.9f, 0.f},
					{0.0f, 0.9f, 0.f},
				};
				mDebugVBO = mDevice->CreateBuffer(NkBufferDesc::Vertex(sizeof(verts), verts));
			}

			// 3. IBO 3 indices = 0,1,2 (test indexed path)
			if (!mDebugIBO.IsValid()) {
				uint32 idx[3] = {0, 1, 2};
				mDebugIBO = mDevice->CreateBuffer(NkBufferDesc::Index(sizeof(idx), idx));
			}

			// 4. Pipeline. Aucun descriptor set, vertex layout 12-byte vec3.
			if (mDebugPipeline.IsValid()) {
				mDevice->DestroyPipeline(mDebugPipeline);
				mDebugPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mDebugShader;
			// pd.depthStencil = NkDepthStencilDesc::Default();
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "DebugTriangle";
			pd.renderPass = currentRP;
			pd.vertexLayout.AddBinding(0, sizeof(float) * 3, false)
				.AddAttribute(0, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
			mDebugPipeline = mDevice->CreateGraphicsPipeline(pd);
			mDebugPipelineRP = currentRP;
			mDebugInited = true;
			logger.Info("[NkR3D::DebugTriangle] pipeline create: shader.valid={0} pipe.valid={1} rp.id={2}\n",
						mDebugShader.IsValid() ? 1 : 0, mDebugPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mDebugPipeline.IsValid();
		}

		void NkRender3D::DebugDrawTriangleNoIdx(NkICommandBuffer *cmd) {
			if (!mDebugPipeline.IsValid() || !mDebugVBO.IsValid())
				return;
			cmd->BindGraphicsPipeline(mDebugPipeline);
			cmd->BindVertexBuffer(0, mDebugVBO, 0);
			cmd->Draw(3);
		}

		void NkRender3D::DebugDrawTriangleIdx(NkICommandBuffer *cmd) {
			if (!mDebugPipeline.IsValid() || !mDebugVBO.IsValid() || !mDebugIBO.IsValid())
				return;
			cmd->BindGraphicsPipeline(mDebugPipeline);
			cmd->BindVertexBuffer(0, mDebugVBO, 0);
			cmd->BindIndexBuffer(mDebugIBO, NkIndexFormat::NK_IndexFormat_Uint32, 0);
			cmd->DrawIndexed(3, 1, 0, 0, 0);
		}

		// ────────────────────────────────────────────────────────────────────
		// DEBUG : dessin direct dans swapchain (bypass Geometry pass)
		// ────────────────────────────────────────────────────────────────────
		void NkRender3D::DebugDrawDirectSwapchain(NkICommandBuffer *cmd) {
			// EnsureDebugTriangle avec rp=invalid -> CreateGraphicsPipeline
			// fallback sur swapchain RP. Le pipeline est recree si on avait
			// deja un pipeline pour rp Geometry (1191).
			NkRenderPassHandle rpInvalid{};
			if (!EnsureDebugTriangle(rpInvalid))
				return;
			DebugDrawTriangleNoIdx(cmd);
		}
	} // namespace renderer
} // namespace nkentseu
