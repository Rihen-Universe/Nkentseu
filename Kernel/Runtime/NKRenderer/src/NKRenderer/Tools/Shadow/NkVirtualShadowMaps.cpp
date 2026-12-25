// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkVirtualShadowMaps.cpp — implementation (Init + AllocSlots + Upload + Render)
// =============================================================================
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkEnv.h" // (15/12/2026) NK_OMBRE_BANDE_AVANT, la contre-epreuve de la bande de fondu
#include "NKRenderer/Core/NkLoiLumiere.h" // (rendu-tr-socle-30) NkLumiereValeurPourVue : l'ordre du partage de l'atlas plein
#include <cmath>
#include <algorithm>

namespace nkentseu {
	namespace renderer {

		// ---------------------------------------------------------------------
		// Struct GPU std140 du UBO Shadows.
		// Total size = 256 slots * 112B + 32*4B*2 + 32B = 28928 bytes.
		// Sous la limite 64KB Vulkan/desktop GL UBO.
		// ---------------------------------------------------------------------
		struct ShadowSlotGPU {
				NkMat4f shadowMatrix;  // 64
				NkVec4f tileUV;		   // 16 (.xy=minUV, .zw=maxUV)
				NkVec4f lightPosOrDir; // 16 (.xyz pos/dir, .w range/splitFar)
				NkVec4f packedIds;	   // 16 (.x=lightIdx, .y=slotType, .z=subIdx, .w=softMul)
		};

		static_assert(sizeof(ShadowSlotGPU) == 112, "ShadowSlotGPU size mismatch");

		struct ShadowSlotsUBOBlock {
				ShadowSlotGPU slots[kMaxShadowSlots]; // 256 * 112 = 28672
				// Packed integer arrays (4 per vec4 for std140). Index par light : on
				// lit slots[firstSlotPerLight[i]] et iterate slotCountPerLight[i].
				NkVec4f firstSlotPerLight[kMaxLightsShadow / 4]; // 8 * 16 = 128
				NkVec4f slotCountPerLight[kMaxLightsShadow / 4]; // 8 * 16 = 128
				NkVec4f globalCfg;								 // .x=numSlots .y=softShadowMode .zw=0
				NkVec4f biasParams;								 // .x=shadowBias .y=normalBias .z=softness .w=0
		};

		// ---------------------------------------------------------------------
		// Init : alloue atlas + FBO + UBO + sampler + state initial.
		// ---------------------------------------------------------------------
		bool NkVirtualShadowMaps::Init(NkIDevice *d, NkMeshSystem *m, NkMaterialSystem *mat,
									   const NkVirtualShadowMapsConfig &cfg, uint32 framesInFlight) {
			mDevice = d;
			mMesh = m;
			mMat = mat;
			mCfg = cfg;
			mFramesInFlight = framesInFlight > 0 ? framesInFlight : 3;
			if (mFramesInFlight > 16)
				mFramesInFlight = 16;
			if (!mDevice)
				return false;

			uint32 atlasSz = mCfg.atlasSize > 0 ? mCfg.atlasSize : 4096;
			mCfg.atlasSize = atlasSz;

			// Atlas depth texture D32_FLOAT.
			auto td = NkTextureDesc::DepthStencil(atlasSz, atlasSz, NkGPUFormat::NK_GPUFormat_D32_Float);
			td.debugName = "VSMShadowAtlas";
			mAtlasRhi = mDevice->CreateTexture(td);

			// FBO depth-only.
			NkFramebufferDesc fbd;
			fbd.width = atlasSz;
			fbd.height = atlasSz;
			fbd.depthAttachment = mAtlasRhi;
			fbd.debugName = "VSMShadowFB";
			mShadowFB = mDevice->CreateFramebuffer(fbd);
			if (mShadowFB.IsValid()) {
				mShadowRP = mDevice->GetFramebufferRenderPass(mShadowFB);
			}

			// Samplers : compare-mode pour PCF, raw pour PCSS blocker search.
			mShadowSampler = mDevice->CreateSampler(NkSamplerDesc::Shadow());
			mShadowRawSampler = mDevice->CreateSampler(NkSamplerDesc::Clamp());

			// UBO Shadows : ring de mFramesInFlight buffers pour eviter le data
			// hazard (CPU ecrit pendant que GPU lit la frame precedente).
			mUBOSlotsRing.Resize(mFramesInFlight);
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOSlotsRing[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(ShadowSlotsUBOBlock)));
			}
			mCurFrameSlot = 0;

			// Init state : pas de slots actifs.
			mActiveSlotCount = 0;
			for (uint32 i = 0; i < kMaxLightsShadow; i++) {
				mFirstSlotPerLight[i] = -1;
				mSlotCountPerLight[i] = 0;
			}
			mPacker.Reset(atlasSz, atlasSz);
			UploadSlotsUBO();

			return mAtlasRhi.IsValid() && !mUBOSlotsRing.IsEmpty();
		}

		void NkVirtualShadowMaps::Shutdown() {
			if (mShadowFB.IsValid()) {
				mDevice->DestroyFramebuffer(mShadowFB);
				mShadowFB = {};
			}
			for (auto &ubo : mUBOSlotsRing) {
				if (ubo.IsValid())
					mDevice->DestroyBuffer(ubo);
			}
			mUBOSlotsRing.Clear();
			if (mShadowSampler.IsValid()) {
				mDevice->DestroySampler(mShadowSampler);
				mShadowSampler = {};
			}
			if (mShadowRawSampler.IsValid()) {
				mDevice->DestroySampler(mShadowRawSampler);
				mShadowRawSampler = {};
			}
			if (mAtlasRhi.IsValid()) {
				mDevice->DestroyTexture(mAtlasRhi);
				mAtlasRhi = {};
			}
		}

		// ---------------------------------------------------------------------
		// Correction de profondeur NDC [-1,1] (GL) -> [0,1] (VK/DX) sur la matrice
		// d'ombre, identique a NkRender3D pour la camera principale. Sans elle,
		// l'atlas d'ombre se rend tronque sur DX12 -> scene entierement en ombre.
		// ---------------------------------------------------------------------
		bool NkVirtualShadowMaps::DepthIsZeroToOne() const {
			if (!mDevice)
				return false;
			auto api = mDevice->GetApi();
			// OpenGL INCLUS : le backend GL force glClipControl(GL_LOWER_LEFT,
			// GL_ZERO_TO_ONE) (NkOpenglDevice.cpp) pour aligner la profondeur sur
			// Vulkan -> le NDC z est [0,1], PAS le [-1,1] historique d'OpenGL. Sans ça,
			// la matrice ortho d'ombre produisait un z [-1,1] alors que le clip attend
			// [0,1] -> la moitié near du frustum lumière était CLIPPÉE -> casters absents
			// de l'atlas -> ombres manquantes/dépendantes de la hauteur (bug GL only ;
			// VK/DX11/DX12 corrects). On bake donc clipZ01 + depthRemap=0 sur GL aussi.
			return api == ::nkentseu::NkGraphicsApi::NK_GFX_API_VULKAN ||
				   api == ::nkentseu::NkGraphicsApi::NK_GFX_API_METAL ||
				   api == ::nkentseu::NkGraphicsApi::NK_GFX_API_DX11 ||
				   api == ::nkentseu::NkGraphicsApi::NK_GFX_API_DX12 ||
				   api == ::nkentseu::NkGraphicsApi::NK_GFX_API_OPENGL;
		}

		void NkVirtualShadowMaps::ApplyDepthClipCorrection(NkMat4f &m) const {
			if (!DepthIsZeroToOne())
				return;
			// clipZ01 : z_new = 0.5*z + 0.5*w. NkMat4f column-major -> [2][2]=0.5, [3][2]=0.5.
			NkMat4f clipZ01 = NkMat4f::Identity();
			clipZ01[2][2] = 0.5f;
			clipZ01[3][2] = 0.5f;
			m = clipZ01 * m;
		}

		// ---------------------------------------------------------------------
		// ComputeCascadeSplits : Practical CSM (log+uniform blend).
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::ComputeCascadeSplits(float32 nearP, float32 farP, float32 lambda, uint32 N,
													   float32 out[kMaxCascades]) const {
			if (farP <= nearP)
				farP = nearP + 1.f;
			float32 ratio = farP / nearP;
			for (uint32 c = 0; c < N; c++) {
				float32 si = float32(c + 1) / float32(N);
				float32 logS = nearP * std::pow(ratio, si);
				float32 uniS = nearP + (farP - nearP) * si;
				out[c] = lambda * logS + (1.f - lambda) * uniS;
			}
		}

		// ---------------------------------------------------------------------
		// Helper interne : compute frustum corners en world space (sub-range).
		// Copie de NkShadowSystem::ComputeSubFrustumCornersWS.
		// ---------------------------------------------------------------------
		static void ComputeSubFrustumCornersWS(const NkCamera3D &cam, float32 zNear, float32 zFar,
											   NkVec3f outCorners[8]) {
			NkMat4f invVP = cam.GetViewProj().Inverse();
			const float32 kz0 = -1.f, kz1 = 1.f;
			NkVec3f rayNear[4], rayFar[4];
			for (int i = 0; i < 4; i++) {
				float32 nx = (i == 1 || i == 2) ? 1.f : -1.f;
				float32 ny = (i >= 2) ? 1.f : -1.f;
				NkVec4f cn = invVP * NkVec4f{nx, ny, kz0, 1.f};
				NkVec4f cf = invVP * NkVec4f{nx, ny, kz1, 1.f};
				rayNear[i] = NkVec3f{cn.x / cn.w, cn.y / cn.w, cn.z / cn.w};
				rayFar[i] = NkVec3f{cf.x / cf.w, cf.y / cf.w, cf.z / cf.w};
			}
			float32 camNear = cam.GetNear(), camFar = cam.GetFar();
			float32 aNear = (zNear - camNear) / (camFar - camNear);
			float32 aFar = (zFar - camNear) / (camFar - camNear);
			for (int i = 0; i < 4; i++) {
				NkVec3f dir = rayFar[i] - rayNear[i];
				outCorners[i] = rayNear[i] + dir * aNear;
				outCorners[i + 4] = rayNear[i] + dir * aFar;
			}
		}

		// ---------------------------------------------------------------------
		// ComputeDirectionalCascade : sphere-fit + texel-snap (stable shadows).
		// Reprend la logique de NkShadowSystem.cpp lignes 240-304.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::ComputeDirectionalCascade(const NkCamera3D &mainCam, const NkLightDesc &light,
															uint32 cascadeIdx, float32 splitNear, float32 splitFar,
															uint32 tilePx, NkMat4f &outView, NkMat4f &outProj) const {
			(void)splitNear;
			(void)splitFar;

			// V0 stable : mode FIXE radius par cascade. Le sphere-fit donne une
			// qualite adaptive mais introduit du shadow swimming car le centre
			// ET le radius varient d'un epsilon a chaque frame (cam mobile).
			// En mode FIXE, le radius est constant -> texelSize constant -> snap
			// 100% stable -> pas de clignotement.
			// Centre = position cam (suit la cam donc shadow couvre toujours
			// l'environnement immediat). XY snap stabilise le centre.
			NkVec3f center;
			float32 radius;
			if (mCfg.autoFitDirectional && mRender3D) {
				// Auto-fit aux bornes reelles des casters : centre monde = centre des
				// bornes (stable, pas de swimming), rayon = demi-diagonale (couvre tout,
				// pas de clipping) au plus serre -> resolution optimale. Le texel-snap
				// ci-dessous stabilise en plus le centre. Marge 1.05 pour l'extension
				// des ombres au-dela des casters (ombres projetees au sol).
				NkAABB b = mRender3D->GetShadowCasterBounds();
				// Les OMBRES s'étendent au-delà des casters, le long de la lumière, sur
				// le sol : un caster de hauteur H projette une ombre de longueur ~H/sin(
				// élévation) au sol. Si on fitte SEULEMENT les casters, la pointe de ces
				// ombres tombe hors couverture -> le sol n'échantillonne pas la shadow
				// map là -> ombre coupée (surtout pour les casters périphériques hauts,
				// ex. colonnes). On étend donc les bornes horizontalement de la longueur
				// d'ombre projetée AVANT de fitter.
				if (mCfg.autoFitSerre) {
					// SERRE : l'ombre d'un point de hauteur h tombe en P + L x h / |L.y| : elle ne s'etend que du
					// cote ou va la lumiere.
					const float32 height = b.max.y - b.min.y;
					const NkVec3f L = light.direction.Normalized();
					const float32 elevY = math::NkMax(math::NkFabs(L.y), 0.15f);
					const float32 dx = L.x * height / elevY;
					const float32 dz = L.z * height / elevY;
					if (dx > 0.f)
						b.max.x += dx;
					else
						b.min.x += dx;
					if (dz > 0.f)
						b.max.z += dz;
					else
						b.min.z += dz;
				} else {
					const float32 height = b.max.y - b.min.y;
					NkVec3f L = light.direction.Normalized();
					const float32 elevY = (std::fabs(L.y) < 0.15f) ? 0.15f : std::fabs(L.y);
					const float32 shadowLen = height / elevY;
					b.min.x -= shadowLen;
					b.max.x += shadowLen;
					b.min.z -= shadowLen;
					b.max.z += shadowLen;
				}
				// (19/11/2026, trr11) les bornes imposees : la boite (prolongee de ses ombres) coupee a celle de
				// l'application, APRES le prolongement -- coupee avant, un soleil bas (|L.y| borne a 0,15) la
				// reprolongeait de 100 m hors du batiment (rayon 61 m, texel 6 cm au lieu de ~3).
				if (mCfg.autoFitBornes) {
					NkAABB c = b;
					c.min.x = math::NkMax(b.min.x, mCfg.autoFitMin.x);
					c.min.y = math::NkMax(b.min.y, mCfg.autoFitMin.y);
					c.min.z = math::NkMax(b.min.z, mCfg.autoFitMin.z);
					c.max.x = math::NkMin(b.max.x, mCfg.autoFitMax.x);
					c.max.y = math::NkMin(b.max.y, mCfg.autoFitMax.y);
					c.max.z = math::NkMin(b.max.z, mCfg.autoFitMax.z);
					if (c.min.x <= c.max.x && c.min.y <= c.max.y && c.min.z <= c.max.z)
						b = c;
				}
				center = b.Center();
				NkVec3f ex = {(b.max.x - b.min.x) * 0.5f, (b.max.y - b.min.y) * 0.5f, (b.max.z - b.min.z) * 0.5f};
				radius = std::sqrt(ex.x * ex.x + ex.y * ex.y + ex.z * ex.z) * 1.05f;
				if (mCfg.autoFitSerre) {
					// le rayon = la demi-etendue de la boite VUE DU SOLEIL : |ex| projete sur les deux axes du plan
					// de la lumiere (memes axes que l'accroche au texel plus bas). La profondeur (8 r) couvre
					// toujours la boite : sa demi-etendue le long de L est <= la demi-diagonale <= 4 r.
					const NkVec3f f = light.direction.Normalized();
					const NkVec3f dr = (f.y * f.y > 0.9025f) ? NkVec3f{1, 0, 0} : NkVec3f{0, 1, 0}.Cross(f).Normalized();
					const NkVec3f du = f.Cross(dr).Normalized();
					const NkVec3f dr2 = du.Cross(f).Normalized();
					const float32 rx = ex.x * math::NkFabs(dr2.x) + ex.y * math::NkFabs(dr2.y) + ex.z * math::NkFabs(dr2.z);
					const float32 ry = ex.x * math::NkFabs(du.x) + ex.y * math::NkFabs(du.y) + ex.z * math::NkFabs(du.z);
					radius = math::NkMax(rx, ry) * 1.05f;
				}
				if (radius < 1.f)
					radius = 1.f;
				// Trace AUTOMATIQUE (diagnostic du 4.7 « ombre du soleil trop
				// petite ») : une ligne quand le rayon change de plus de 5 % --
				// pas de variable d'environnement (regle maison), et le journal
				// reste silencieux tant que la cascade est stable.
				if (cascadeIdx == 0) {
					static float32 sLastLoggedR = -1.f;
					const float32 dr = radius - sLastLoggedR;
					if (sLastLoggedR < 0.f || dr > sLastLoggedR * 0.05f || -dr > sLastLoggedR * 0.05f) {
						sLastLoggedR = radius;
						logger.Info(
							"[VSMAutoFit] bornes min=({0},{1},{2}) max=({3},{4},{5}) centre=({6},{7},{8}) rayon={9} texel={10}m\n",
							b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z, center.x,
							center.y, center.z, radius, radius * 2.f / float32(tilePx));
					}
				}
			} else if (mCfg.stableSphereFit) {
				// (28/11/2026, noge-rendu-stable-2) LA SPHERE STABLE (voir NkVirtualShadowMapsConfig). La tranche
				// [n, f] : ses coins sont a la distance radiale (n ou f) x k de l'axe, k^2 = tan^2(fovY/2) (1 + a^2).
				// Le centre sur l'axe a la distance z = (n + f)(1 + k^2) / 2 egalise les coins proches et lointains ;
				// au-dela de f, le centre est f (la sphere du coin lointain contient alors les coins proches).
				const float32 nTr = splitNear > 0.f ? splitNear : 0.f;
				const float32 fTr = splitFar > nTr ? splitFar : nTr + 1.f;
				const float32 tY = math::NkTan(mainCam.GetFOV() * 0.5f * 0.017453292519943295f);
				const float32 asp = mainCam.GetAspect() > 0.f ? mainCam.GetAspect() : 1.f;
				const float32 k2 = tY * tY * (1.f + asp * asp);
				float32 zc = (nTr + fTr) * (1.f + k2) * 0.5f;
				if (zc > fTr)
					zc = fTr;
				const float32 rLoin = math::NkSqrt((fTr - zc) * (fTr - zc) + fTr * fTr * k2);
				const float32 rPres = math::NkSqrt((zc - nTr) * (zc - nTr) + nTr * nTr * k2);
				radius = rLoin > rPres ? rLoin : rPres;
				// au quart de metre superieur : le rayon (donc le texel) ne bouge pas d'un epsilon d'une image a l'autre
				radius = static_cast<float32>(static_cast<int32>(radius * 4.f) + 1) * 0.25f;
				center = mainCam.GetPosition() + mainCam.GetForward() * zc;
			} else if (mCfg.useFixedCascadeRadius && cascadeIdx < kMaxCascades) {
				// Center : soit ancre au monde (anti-swimming total pour une scene
				// close couverte par une seule grande cascade), soit suivant la
				// camera (mondes ouverts). Le snap-to-texel ci-dessous quantifie
				// ensuite le centre ; avec un center fixe il reste donc constant
				// -> l'ombre d'un caster fixe ne glisse plus.
				center = mCfg.useFixedCascadeCenter ? mCfg.cascadeWorldCenter : mainCam.GetPosition();
				radius = mCfg.cascadeFixedRadius[cascadeIdx];
				if (radius < 1.f)
					radius = 1.f;
			} else {
				// Fallback sphere-fit du sub-frustum (V0 instable, V1 todo).
				NkVec3f corners[8];
				ComputeSubFrustumCornersWS(mainCam, splitNear, splitFar, corners);
				center = NkVec3f{0, 0, 0};
				for (int i = 0; i < 8; i++)
					center = center + corners[i];
				center = center * (1.f / 8.f);
				radius = 0.f;
				for (int i = 0; i < 8; i++) {
					NkVec3f d = corners[i] - center;
					float32 r = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
					if (r > radius)
						radius = r;
				}
				radius *= 1.2f;
				if (radius < 1.f)
					radius = 1.f;
				const float32 kQuantum = 0.5f;
				radius = std::ceil(radius / kQuantum) * kQuantum;
			}

			// Stable shadows : texel-snap du centre en light-space.
			NkVec3f lightDir = light.direction.Normalized();
			NkVec3f forward = lightDir;
			NkVec3f right;
			NkVec3f upL;
			if (forward.y * forward.y > 0.9025f) {
				right = NkVec3f{1, 0, 0};
			} else {
				NkVec3f wUp = NkVec3f{0, 1, 0};
				right = wUp.Cross(forward).Normalized();
			}
			upL = forward.Cross(right).Normalized();
			right = upL.Cross(forward).Normalized();

			if (mCfg.stable) {
				// Texel snap aggressif : snap center.xy en light-space au texel
				// grid. ET snap z aussi pour stabilite totale. Sans le snap z
				// le centre peut bouger le long de l'axe lumiere et changer la
				// proj depth d'un epsilon -> bias relatif change -> shadow acne
				// qui scintille.
				float32 texelSize = (radius * 2.f) / float32(tilePx);
				float32 cxLS = right.Dot(center);
				float32 cyLS = upL.Dot(center);
				float32 czLS = forward.Dot(center);
				cxLS = std::floor(cxLS / texelSize) * texelSize;
				cyLS = std::floor(cyLS / texelSize) * texelSize;
				czLS = std::floor(czLS / texelSize) * texelSize;
				center = right * cxLS + upL * cyLS + forward * czLS;
			}

			NkVec3f eye = center - lightDir * (radius * 4.f);
			outView = NkMat4f::LookAt(eye, center, upL);
			outProj = NkMat4f::Orthogonal(radius * 2.f, radius * 2.f, 0.1f, radius * 8.f);
		}

		// ---------------------------------------------------------------------
		// AllocSlotsDirectional : 1 a kMaxCascades slots (cascades CSM).
		// Tile size decreasing par cascade : base, base/2, base/4, base/8.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::AllocSlotsDirectional(const NkCamera3D &mainCam, const NkLightDesc &light,
														uint32 lightIdx) {
			uint32 N = mCfg.numCascades;
			if (N < 1)
				N = 1;
			if (N > kMaxCascades)
				N = kMaxCascades;

			float32 zNear = (mCfg.cascadeNear > 0.f) ? mCfg.cascadeNear : mainCam.GetNear();
			float32 zFar = (mCfg.cascadeFar > 0.f) ? mCfg.cascadeFar : mainCam.GetFar();
			float32 splits[kMaxCascades] = {0};
			ComputeCascadeSplits(zNear, zFar, mCfg.cascadeLambda, N, splits);

			uint32 baseTile = mCfg.cascadeBaseTile;
			uint32 firstSlot = mActiveSlotCount;
			uint32 successCount = 0;

			for (uint32 c = 0; c < N; c++) {
				if (mActiveSlotCount >= kMaxShadowSlots)
					break;
				// 1024, 512, 256, 128 ; toutes a la base avec uniformCascadeTiles (28/11/2026)
			uint32 tilePx = mCfg.uniformCascadeTiles ? baseTile : (baseTile >> c);
				if (tilePx < 64)
					tilePx = 64;
				NkShadowTileRect rect;
				if (!mPacker.Allocate(tilePx, tilePx, rect)) {
					mPlein = true; // (rendu-tr-socle-30) AllocSlotsParPriorite
					if (!mPleinTait)
						logger.Warn("[NkVSM] Atlas plein, skip cascade {0} pour light {1}\n", c, lightIdx);
					break;
				}

				NkShadowSlot &s = mSlots[mActiveSlotCount];
				s.tileRect = rect;
				s.tileUV = mPacker.ToUV(rect);
				s.lightIdx = lightIdx;
				s.slotType = NkVSMSlotType::NK_VSMSlotType_Dir_Cascade;
				s.subIdx = c;
				s.tileSize = tilePx;

				float32 subNear = (c == 0) ? zNear : splits[c - 1];
				float32 subFar = splits[c];
				NkMat4f lightView, lightProj;
				ComputeDirectionalCascade(mainCam, light, c, subNear, subFar, tilePx, lightView, lightProj);
				s.renderMatrix = lightProj * lightView;
				ApplyDepthClipCorrection(s.renderMatrix); // [-1,1]->[0,1] sur VK/DX

				// Bake la transform T pour mapper le NDC cascade -> uv du tile.
				// T = scale(uvSize) * translate(uvCenter) en post-mult.
				NkVec4f uv = s.tileUV;
				float32 sx = (uv.z - uv.x) * 0.5f;
				float32 sy = (uv.w - uv.y) * 0.5f;
				float32 tx = (uv.z + uv.x) * 0.5f;
				float32 ty = (uv.w + uv.y) * 0.5f;
				// T : transforme NDC [-1,1] vers UV [uv.x..uv.z] (en post-mult)
				// ATTENTION : le shader fait coord.xyz/coord.w puis *0.5+0.5
				// pour UV [0,1]. On veut UV [uv.x..uv.z]. Solution : ne pas
				// baker dans la matrice -> garder shadowMatrix = renderMatrix,
				// et faire le mapping (NDC -> tileUV) dans le shader via tileUV.
				// -> Plus simple et flexible.
				s.shadowMatrix = s.renderMatrix;
				// Stocke splitFar pour cascade selection dans le shader.
				s.lightPosOrDir = NkVec4f{light.direction.x, light.direction.y, light.direction.z, subFar};

				// DIAG (gated NK_VSM_DIAG) : pour un worldPos de reference FIXE,
				// logge l'UV atlas que la shadowMatrix lui assigne. Si la camera
				// bouge mais que ce point monde fixe change d'UV -> swimming.
				static int vsmDiag = -1;
				if (vsmDiag == -1) {
					const char *v = getenv("NK_VSM_DIAG");
					vsmDiag = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (vsmDiag && c == 0) {
					const NkVec3f wpRef{2.f, 0.5f, 2.f}; // sphere posee fixe
					NkVec4f cc = s.shadowMatrix * NkVec4f{wpRef.x, wpRef.y, wpRef.z, 1.f};
					if (cc.w != 0.f) {
						float32 px = (cc.x / cc.w) * 0.5f + 0.5f;
						float32 py = (cc.y / cc.w) * 0.5f + 0.5f;
						float32 pz = (cc.z / cc.w);
						logger.Info("[VSMDiag] camX={0} cas0 ref(2,0.5,2) ndcUV=({1},{2}) z={3}\n",
									mainCam.GetPosition().x, px, py, pz);
					}
				}

				mActiveSlotCount++;
				successCount++;
			}

			if (successCount > 0) {
				mFirstSlotPerLight[lightIdx] = (int32)firstSlot;
				mSlotCountPerLight[lightIdx] = (int32)successCount;
			}
		}

		// ---------------------------------------------------------------------
		// AllocSlotsSpot : 1 slot par spot. Projection perspective avec
		// outerAngle * 2 comme fov, near=0.1, far=range.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::AllocSlotsSpot(const NkLightDesc &light, uint32 lightIdx) {
			if (mActiveSlotCount >= kMaxShadowSlots)
				return;

			uint32 tilePx = mCfg.spotTile > 0 ? mCfg.spotTile : 512;
			NkShadowTileRect rect;
			if (!mPacker.Allocate(tilePx, tilePx, rect)) {
				mPlein = true; // (rendu-tr-socle-30) AllocSlotsParPriorite
				if (!mPleinTait)
					logger.Warn("[NkVSM] Atlas plein, skip spot light {0}\n", lightIdx);
				return;
			}

			NkShadowSlot &s = mSlots[mActiveSlotCount];
			s.tileRect = rect;
			s.tileUV = mPacker.ToUV(rect);
			s.lightIdx = lightIdx;
			s.slotType = NkVSMSlotType::NK_VSMSlotType_Spot;
			s.subIdx = 0;
			s.tileSize = tilePx;

			NkVec3f pos = light.position;
			NkVec3f dir = light.direction.Normalized();
			NkVec3f target = pos + dir;
			// Up axis : (0,1,0) sauf si dir presque vertical.
			NkVec3f up = (std::fabs(dir.y) > 0.95f) ? NkVec3f{0, 0, 1} : NkVec3f{0, 1, 0};
			NkMat4f lightView = NkMat4f::LookAt(pos, target, up);
			float32 fovDeg = light.outerAngle * 2.f;
			if (fovDeg < 1.f)
				fovDeg = 30.f;
			if (fovDeg > 170.f)
				fovDeg = 170.f;
			float32 farP = light.range > 0.f ? light.range : 50.f;
			// PLAN LOINTAIN A DEUX FOIS LA PORTEE : borne au range, un CASTER
			// qui depasse la portee etait CLIPPE du rendu d'ombre -- son ombre
			// se tranchait net au passage de la limite (constate par Rihen,
			// « la limite coupe et tue la partie de l'ombre qui sort »). La
			// portee, elle, reste dans lightPosOrDir.w : attenuation et biais
			// gardent leur echelle.
			// (22/12/2026, rendu-tr-socle-30) LE PLAN PROCHE AU-DELA DE LA SOURCE : 10 cm, ou 1,1 fois son rayon s'il est plus grand.
			// Un luminaire (NkLumiereDeLuminaire) a sa lampe au milieu de son emetteur (le cube du banc de Noge, 20 cm) : a 10 cm, ses
			// faces tombaient sur le plan proche et sa carte l'aurait mis dans le noir. Rien ne bouge sous 9 cm de rayon (0,05 par defaut).
			const float32 procheP = light.sourceRadius * 1.1f > 0.1f ? light.sourceRadius * 1.1f : 0.1f;
			NkMat4f lightProj = NkMat4f::Perspective(NkAngle(fovDeg), 1.f, procheP, farP * 2.f);

			s.renderMatrix = lightProj * lightView;
			ApplyDepthClipCorrection(s.renderMatrix); // [-1,1]->[0,1] sur VK/DX
			s.shadowMatrix = s.renderMatrix;
			s.lightPosOrDir = NkVec4f{pos.x, pos.y, pos.z, farP};

			mFirstSlotPerLight[lightIdx] = (int32)mActiveSlotCount;
			mSlotCountPerLight[lightIdx] = 1;
			mActiveSlotCount++;
		}

		// ---------------------------------------------------------------------
		// AllocSlotsPoint : 6 slots (cubemap virtuel unrolled dans l'atlas).
		// Ordre faces matche convention OpenGL/Vulkan cubemap :
		//   0:+X 1:-X 2:+Y 3:-Y 4:+Z 5:-Z
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::AllocSlotsPoint(const NkLightDesc &light, uint32 lightIdx) {
			const NkVec3f faceDirs[6] = {
				{1, 0, 0}, {-1, 0, 0}, // +X, -X
				{0, 1, 0}, {0, -1, 0}, // +Y, -Y
				{0, 0, 1}, {0, 0, -1}  // +Z, -Z
			};
			const NkVec3f faceUps[6] = {
				{0, -1, 0}, {0, -1, 0}, // +X, -X
				{0, 0, 1},	{0, 0, -1}, // +Y, -Y
				{0, -1, 0}, {0, -1, 0}	// +Z, -Z
			};

			uint32 firstSlot = mActiveSlotCount;
			uint32 successCount = 0;
			uint32 tilePx = mCfg.pointFaceTile > 0 ? mCfg.pointFaceTile : 256;
			NkVec3f pos = light.position;
			float32 farP = light.range > 0.f ? light.range : 20.f;
			// BANDE DE GARDE : a exactement 90 deg les six domaines se touchent
			// sans se recouvrir -- au ras de la couture, le PCF 3x3 pince ses
			// echantillons sur le dernier texel du tile (clamp anti-bleed) et la
			// difference d'ombre DESSINE la frontiere des faces : un carre au
			// sol sous la lumiere, que seule l'ombre revele (constate par Rihen,
			// « comme une texture par defaut »). On elargit chaque face de
			// ~2 texels : les voisins du PCF trouvent de la vraie profondeur
			// au-dela de la couture, et le carre disparait. L'echantillonnage
			// utilise la MEME matrice, l'interieur du domaine reste dans [0,1].
			// LA GARDE DOIT COUVRIR LE RAYON REEL DU PCF, pas une valeur fixe.
			// Deux texels suffisaient tant que le noyau valait 1 texel ; mais la
			// DOUCEUR elargit le pas d'echantillonnage (cote shader :
			// softness * largeurAtlas * 0.25). A softness 0.003 sur un atlas de
			// 4096, le noyau atteint 3 texels et deborde la garde : les
			// echantillons sortis de la face sont pinces sur son dernier texel,
			// qui s'etire alors le long de la couture -- le debordement d'ombre
			// constate par Rihen. On dimensionne donc la garde SUR le noyau,
			// +1 texel de marge pour l'interpolation bilineaire.
			const float32 pcfRadius =
				mCfg.softness * (float32)(mCfg.atlasSize > 0 ? mCfg.atlasSize : 4096u) * 0.25f;
			float32 kGuardTexels = pcfRadius + 1.f;
			if (kGuardTexels < 2.f)
				kGuardTexels = 2.f;
			// Bornee : au-dela, elargir la face lui ferait perdre trop de
			// resolution utile pour un gain invisible.
			if (kGuardTexels > (float32)tilePx * 0.05f)
				kGuardTexels = (float32)tilePx * 0.05f;
			const float32 fovScale = 1.f + (2.f * kGuardTexels) / (float32)tilePx;
			const float32 fovDeg = 2.f * atanf(fovScale) * (180.f / 3.14159265f);
			// PLAN LOINTAIN A DEUX FOIS LA PORTEE (meme regle que le spot) : un
			// caster au-dela de la portee etait clippe du rendu d'ombre et son
			// ombre se tranchait net a la limite (Rihen). La portee reste dans
			// lightPosOrDir.w -- attenuation, biais et fondu gardent leur
			// echelle.
			// (22/12/2026, rendu-tr-socle-30) LE PLAN PROCHE AU-DELA DE LA SOURCE : 10 cm, ou 1,1 fois son rayon s'il est plus grand.
			// Un luminaire (NkLumiereDeLuminaire) a sa lampe au milieu de son emetteur (le cube du banc de Noge, 20 cm) : a 10 cm, ses
			// faces tombaient sur le plan proche et sa carte l'aurait mis dans le noir. Rien ne bouge sous 9 cm de rayon (0,05 par defaut).
			const float32 procheP = light.sourceRadius * 1.1f > 0.1f ? light.sourceRadius * 1.1f : 0.1f;
			NkMat4f lightProj = NkMat4f::Perspective(NkAngle(fovDeg), 1.f, procheP, farP * 2.f);

			for (uint32 f = 0; f < 6; f++) {
				if (mActiveSlotCount >= kMaxShadowSlots)
					break;
				NkShadowTileRect rect;
				if (!mPacker.Allocate(tilePx, tilePx, rect)) {
					mPlein = true; // (rendu-tr-socle-30) AllocSlotsParPriorite
					if (!mPleinTait)
						logger.Warn("[NkVSM] Atlas plein, skip point face {0} light {1}\n", f, lightIdx);
					break;
				}

				NkShadowSlot &s = mSlots[mActiveSlotCount];
				s.tileRect = rect;
				s.tileUV = mPacker.ToUV(rect);
				s.lightIdx = lightIdx;
				s.slotType = NkVSMSlotType::NK_VSMSlotType_Point_Face;
				s.subIdx = f;
				s.tileSize = tilePx;

				NkVec3f target = pos + faceDirs[f];
				NkMat4f lightView = NkMat4f::LookAt(pos, target, faceUps[f]);
				s.renderMatrix = lightProj * lightView;
				ApplyDepthClipCorrection(s.renderMatrix); // [-1,1]->[0,1] sur VK/DX
				s.shadowMatrix = s.renderMatrix;
				// w NEGATIF = les faces de cette omni contiennent des DISTANCES
				// normalisees (mode lineaire) : le recepteur lit |w| comme portee
				// et bascule sa comparaison (cf. NkSamplePointShadow).
				s.lightPosOrDir =
					NkVec4f{pos.x, pos.y, pos.z, light.pointShadowLinear ? -farP : farP};

				mActiveSlotCount++;
				successCount++;
			}

			if (successCount > 0) {
				mFirstSlotPerLight[lightIdx] = (int32)firstSlot;
				mSlotCountPerLight[lightIdx] = (int32)successCount;
			}
		}

		// ---------------------------------------------------------------------
		// AllocSlotsForLights : dispatcher par type. Itere lights et alloue
		// les tiles correspondants.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::AllocSlotsForLights(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights) {
			// Recalcule a chaque frame ; leve plus bas des qu'une ombre figee
			// ne correspond plus a la scene.
			mPendingRecalc = false;
			// QUALITE « AUCUNE » = AUCUNE OMBRE. Avant, NONE ne reglait que le
			// filtrage (ombres dures) : le panneau Rendu affichait « Aucune » et
			// les ombres restaient a l'ecran (constate par Rihen). Zero slot
			// alloue => le shader ne trouve rien a echantillonner, facteur 1.
			if (mCfg.quality == NkVSMShadowQuality::NK_VSMShadowQuality_None)
				return;
			uint32 numLights = lights.Size();
			if (numLights > kMaxLightsShadow)
				numLights = kMaxLightsShadow;
			// (22/12/2026, rendu-tr-socle-30) le corps de cette boucle est devenu AllocSlotsUne ; l'atlas plein, on recommence par priorite
			mPlein = false;
			for (uint32 i = 0; i < numLights; i++)
				if (lights[i].castShadow)
					AllocSlotsUne(mainCam, lights, i);
			if (mPlein)
				AllocSlotsParPriorite(mainCam, lights, numLights);
			for (uint32 s = 0; s < mActiveSlotCount; s++)
				mSlotsPrev[s] = mSlots[s];
		}

		void NkVirtualShadowMaps::AllocSlotsUne(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights, uint32 i) {
			{
				uint32 slotStart = mActiveSlotCount;

				switch (lights[i].type) {
					case NkLightType::NK_LightType_Directional:
						AllocSlotsDirectional(mainCam, lights[i], i);
						break;
					case NkLightType::NK_LightType_Spot:
						AllocSlotsSpot(lights[i], i);
						break;
					case NkLightType::NK_LightType_Point:
						AllocSlotsPoint(lights[i], i);
						break;
					case NkLightType::NK_LightType_Area: {
						// SURFACIQUE (V1) : traitee comme un SPOT LARGE — une seule
						// tuile. Un panneau n'emet que d'un cote (cf. le terme en
						// cosinus ajoute dans pbr.frag.nksl), donc un tronc
						// perspectif large decrit correctement ce qu'il occulte.
						// Avant, ce cas ne faisait RIEN : une surfacique traversait
						// toute la geometrie sans jamais projeter la moindre ombre.
						//
						// L'angle exterieur d'une surfacique n'a pas de sens comme
						// cone : son defaut (25 deg) donnerait un tronc bien trop
						// etroit et l'ombre disparaitrait des qu'on s'ecarte de
						// l'axe. On impose donc un plancher large.
						NkLightDesc wide = lights[i];
						// 65 deg et non 45 : le shader eclaire tout l'hemisphere
						// devant le panneau (facteur de forme, sans cone) tandis
						// que l'ombre tenait dans un tronc etroit — elle se
						// coupait net en pleine zone eclairee (Rihen : « l'ombre
						// doit s'allonger jusqu'a entrer dans l'obscurite »).
						// Le bord restant est FONDU cote shader.
						if (wide.outerAngle < 65.f)
							wide.outerAngle = 65.f;
						AllocSlotsSpot(wide, i);
						// DOUCEUR ~ TAILLE DU PANNEAU : une source etendue fait une
						// penombre large — la douceur globale seule laissait l'ombre
						// d'une surfacique aussi dure qu'un spot (« RenderDemo
						// presentait mieux les ombres », Rihen). Plancher 1 (petit
						// panneau = spot), plafond 5 : au-dela, meme avec 24 taps
						// et rotation par pixel, le noyau PCF laisse du grain
						// (une penombre plus large demanderait un vrai filtre
						// separable, pas plus d'echantillons ponctuels).
						for (uint32 sI = slotStart; sI < mActiveSlotCount; sI++) {
							const float32 dim =
								lights[i].areaWidth > lights[i].areaHeight ? lights[i].areaWidth
																		   : lights[i].areaHeight;
							// Divise par 1 m et plafonne bas : le tronc elargi a
							// 65 deg a DEJA agrandi l'empreinte monde de chaque
							// texel, donc le meme multiplicateur qu'avant rendait
							// la penombre immense et de nouveau granuleuse.
							float32 mul = dim;
							if (mul < 1.f) mul = 1.f;
							if (mul > 2.5f) mul = 2.5f;
							mSlots[sI].softMul = mul;
						}
						break;
					}
					default:
						break;
				}

				// NkVSM v1 caching : marque les slots de cette light comme cached
				// si shadowStatic=true ET la light n'a pas bouge depuis le render
				// precedent. Le packer alloue les tiles en ordre deterministe
				// donc les tileUV restent stables entre frames -> les anciennes
				// donnees depth dans l'atlas restent valides.
				NkLightShadowCache &cache = mLightCache[i];

				// STATIQUE = FIGE, POINT FINAL (Rihen). L'ancienne regle exigeait
				// « lumiere immobile ET geometrie immobile » pour figer : bouger
				// quoi que ce soit re-rendait, et le mode statique n'existait
				// pas vraiment. Desormais : une fois rendue, l'ombre d'une
				// lumiere statique ne bouge plus -- ni avec la lumiere, ni avec
				// la scene -- jusqu'au bouton « Recalculer » (qui remet
				// renderedOnce a faux) ou au retour en dynamique.
				bool canCache = lights[i].shadowStatic && cache.renderedOnce &&
								cache.wasStatic == lights[i].shadowStatic;

				// REMISE A FAUX D'ABORD, TOUJOURS : les emplacements sont
				// REUTILISES d'une frame a l'autre et les Alloc* ne touchent pas
				// ce champ. Un `cached` reste d'une frame statique gelait les
				// ombres POUR TOUJOURS : retour en dynamique sans effet, bouton
				// « Recalculer » sans effet (constate par Rihen, prouve par les
				// traces : les poussages UI partaient bien).
				for (uint32 s = slotStart; s < mActiveSlotCount; s++)
					mSlots[s].cached = false;

				if (canCache) {
					// FIGER = restaurer l'INSTANTANE du dernier rendu (matrices
					// comprises). Les Alloc* viennent de recalculer les matrices
					// depuis la lumiere COURANTE ; les garder avec la profondeur
					// ANCIENNE de l'atlas donnerait une ombre fausse des que la
					// lumiere bouge. Le packer est deterministe : memes indexes,
					// memes tuiles.
					for (uint32 s = slotStart; s < mActiveSlotCount; s++) {
						mSlots[s] = mSlotsPrev[s];
						mSlots[s].cached = true;
					}
					// L'OMBRE FIGEE EST-ELLE PERIMEE ? Lumiere deplacee ou
					// geometrie modifiee depuis le gel -> le bouton
					// « Recalculer l'ombre » passe en bleu (comme l'etoile de
					// « Regenerer le ciel »).
					const NkVec3f dp = cache.lastPosition - lights[i].position;
					const NkVec3f dd = cache.lastDirection - lights[i].direction;
					const float32 dr = cache.lastRange - lights[i].range;
					const bool lightMoved = dp.x * dp.x + dp.y * dp.y + dp.z * dp.z > 1e-6f ||
											dd.x * dd.x + dd.y * dd.y + dd.z * dd.z > 1e-6f ||
											dr * dr > 1e-8f;
					if (lightMoved || cache.casterStamp != mLastCasterStamp)
						mPendingRecalc = true;
				} else {
					// Update cache state pour la prochaine frame.
					cache.lastPosition = lights[i].position;
					cache.lastDirection = lights[i].direction;
					cache.lastRange = lights[i].range;
					cache.casterStamp = mLastCasterStamp;
					cache.wasStatic = lights[i].shadowStatic;
					cache.renderedOnce = true;
				}
			}
			// INSTANTANE pour la frame suivante : (rendu-tr-socle-30) il est pris dans AllocSlotsForLights, apres toutes les lumieres
		}

		// (22/12/2026, rendu-tr-socle-30) L'ATLAS PLEIN SE PARTAGE PAR PRIORITE. Constate sur le banc de NKCraft a deux lampes : une
		// ponctuelle prend six tuiles ; les deux lampes, premieres de la liste, avaient pris l'atlas et le SOLEIL, dernier, n'avait plus
		// de cascade (« Atlas plein, skip cascade 0 pour light 2 ») : sans ombre, il traversait les murs et le sol devenait blanc.
		// Desormais, si une lumiere n'a pas eu toute sa place, on recommence : les directionnelles d'abord, puis les autres par ce
		// qu'elles comptent pour la vue (NkLumiereValeurPourVue, celle du budget d'ombres) ; chacune ENTIERE (toutes ses tuiles) ou pas
		// du tout, a sa taille, sinon a la moitie, sinon au quart. Tant que tout tient, rien ne change (le premier essai, au bit).
		void NkVirtualShadowMaps::AllocSlotsParPriorite(const NkCamera3D &mainCam, const NkVector<NkLightDesc> &lights, uint32 numLights) {
			for (uint32 i = 0; i < kMaxLightsShadow; i++) {
				mFirstSlotPerLight[i] = -1;
				mSlotCountPerLight[i] = 0;
			}
			mPacker.Reset(mCfg.atlasSize, mCfg.atlasSize);
			mActiveSlotCount = 0;
			// l'ordre : les directionnelles, puis les autres par valeur decroissante (a valeur egale, l'ordre de la liste)
			uint32 ordre[kMaxLightsShadow];
			uint32 n = 0;
			for (uint32 i = 0; i < numLights; i++)
				if (lights[i].castShadow && lights[i].type == NkLightType::NK_LightType_Directional)
					ordre[n++] = i;
			const uint32 premiereLampe = n;
			const NkVec3f oeil = mainCam.GetData().position;
			for (uint32 i = 0; i < numLights; i++)
				if (lights[i].castShadow && lights[i].type != NkLightType::NK_LightType_Directional) {
					uint32 k = n++;
					const float32 v = NkLumiereValeurPourVue(lights[i], oeil);
					while (k > premiereLampe && NkLumiereValeurPourVue(lights[ordre[k - 1u]], oeil) < v) {
						ordre[k] = ordre[k - 1u];
						--k;
					}
					ordre[k] = i;
				}
			const uint32 tuilePoint = mCfg.pointFaceTile, tuileSpot = mCfg.spotTile, tuileCascade = mCfg.cascadeBaseTile;
			uint32 privees = 0, reduites = 0;
			mPleinTait = true;
			for (uint32 k = 0; k < n; k++) {
				const uint32 i = ordre[k];
				bool placee = false;
				for (uint32 r = 0; r < 3u && !placee; r++) {
					const NkShadowAtlasPacker packerAvant = mPacker;
					const uint32 slotsAvant = mActiveSlotCount;
					const NkLightShadowCache cacheAvant = mLightCache[i];
					mCfg.pointFaceTile = (tuilePoint >> r) > 64u ? (tuilePoint >> r) : 64u;
					mCfg.spotTile = (tuileSpot >> r) > 64u ? (tuileSpot >> r) : 64u;
					mCfg.cascadeBaseTile = (tuileCascade >> r) > 64u ? (tuileCascade >> r) : 64u;
					mPlein = false;
					AllocSlotsUne(mainCam, lights, i);
					placee = !mPlein;
					if (!placee) { // pas entiere : on la retire, et on essaie plus petit
						mPacker = packerAvant;
						mActiveSlotCount = slotsAvant;
						mLightCache[i] = cacheAvant;
						mFirstSlotPerLight[i] = -1;
						mSlotCountPerLight[i] = 0;
					} else if (r > 0u)
						++reduites;
				}
				privees += placee ? 0u : 1u;
			}
			mCfg.pointFaceTile = tuilePoint;
			mCfg.spotTile = tuileSpot;
			mCfg.cascadeBaseTile = tuileCascade;
			mPleinTait = false;
			mPlein = true; // le bilan de l'image : l'atlas etait plein
			if (privees != mPrioritePrivees || reduites != mPrioriteReduites) { // au journal quand le partage change
				mPrioritePrivees = privees;
				mPrioriteReduites = reduites;
				logger.Info("[NkVSM] atlas plein : partage par priorite, {0} lumiere(s) reduite(s), {1} sans carte\n", reduites, privees);
			}
		}

		// ---------------------------------------------------------------------
		// UploadSlotsUBO : pack data CPU -> ShadowSlotsUBOBlock -> WriteBuffer.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::UploadSlotsUBO() {
			ShadowSlotsUBOBlock b{};
			for (uint32 i = 0; i < mActiveSlotCount; i++) {
				const NkShadowSlot &s = mSlots[i];
				b.slots[i].shadowMatrix = s.shadowMatrix;
				b.slots[i].tileUV = s.tileUV;
				b.slots[i].lightPosOrDir = s.lightPosOrDir;
				// .w = multiplicateur de douceur par lumiere (surfaciques ; 1 ailleurs).
				b.slots[i].packedIds =
					NkVec4f{float32(s.lightIdx), float32(int32(s.slotType)), float32(s.subIdx), s.softMul};
			}
			// Pack int32 arrays en vec4 (4 entiers par vec4 pour std140).
			for (uint32 i = 0; i < kMaxLightsShadow / 4; i++) {
				b.firstSlotPerLight[i] =
					NkVec4f{float32(mFirstSlotPerLight[i * 4 + 0]), float32(mFirstSlotPerLight[i * 4 + 1]),
							float32(mFirstSlotPerLight[i * 4 + 2]), float32(mFirstSlotPerLight[i * 4 + 3])};
				b.slotCountPerLight[i] =
					NkVec4f{float32(mSlotCountPerLight[i * 4 + 0]), float32(mSlotCountPerLight[i * 4 + 1]),
							float32(mSlotCountPerLight[i * 4 + 2]), float32(mSlotCountPerLight[i * 4 + 3])};
			}
			// globalCfg.y = le MODE DE QUALITE, l'enum TEL QUEL — plus le repli
			// 0/1/2 d'avant, qui rendait PCF3/PCF5/Poisson indistinguables : le
			// shader recevait le meme code pour les trois et n'avait donc AUCUN
			// moyen de varier son noyau (constate par Rihen : « toutes les
			// qualites fournissent la meme chose »).
			//   1 = PCF 3x3   2 = PCF 5x5   3 = Poisson 12   4 = PCSS
			// PCSS (2026-08-09) : l'echantillonnage non comparatif manquant est
			// arrive (tShadowAtlasRaw, binding 12) — le mode part tel quel.
			// (NONE (0) n'arrive pas ici : aucune tuile n'est allouee.)
			int32 softMode = int32(mCfg.quality);
			// globalCfg.z = depthRemap : 1.0 si la matrice d'ombre produit un Z en [-1,1]
			// (OpenGL, le shader doit faire p.z*0.5+0.5) ; 0.0 si deja en [0,1] (VK/DX, on a
			// baked clipZ01 dans renderMatrix -> le shader NE doit PAS refaire le remap).
			float32 depthRemap = DepthIsZeroToOne() ? 0.f : 1.f;
			// globalCfg.w = shadowYFlip : 1.0 sur DX (DX11/DX12), 0.0 sinon. L'atlas est
			// rendu SANS flip viewport sur tous les backends, mais la convention NDC.y→ligne
			// texture diffère : VK (NDC.y=-1=haut) et DX (NDC.y=+1=haut) avec origine texture
			// V=0 en haut. Le sample atlasUV.y = p.y*0.5+0.5 est correct en VK/GL mais
			// INVERSE en V sur DX → ombre décalée/mobile. Sur DX on échantillonne donc en
			// V = 1 - (p.y*0.5+0.5) = -p.y*0.5+0.5.
			const auto _api = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GFX_API_OPENGL;
			float32 shadowYFlip = (_api == ::nkentseu::NkGraphicsApi::NK_GFX_API_DX11 ||
								   _api == ::nkentseu::NkGraphicsApi::NK_GFX_API_DX12)
									  ? 1.f
									  : 0.f;
			b.globalCfg = NkVec4f{float32(mActiveSlotCount), float32(softMode), depthRemap, shadowYFlip};
			// (15/12/2026, rendu-tr-socle-12) LA BANDE DE FONDU SUIT LA MARGE (biasParams.w, NkShadowAtlas.glsli). L'ajustement
			// serre borde la boite des porteurs de 5 % (radius x 1,05, ComputeDirectionalCascade) : un bord de porteur tombe a
			// (1 - 1/1,05) / 2 = 2,4 % du bord de la cascade, et les 8 % de fondu du nuanceur mordaient dedans. Le sol au pied du
			// mur de la baie recevait le soleil A TRAVERS le mur, sur 16 cm (piece d'essai, Y 0,97 contre 0,29 au traceur).
			// 0 : les 8 % d'avant, au bit (toutes les applications sans ajustement serre). NK_OMBRE_BANDE_AVANT=1 : la contre-epreuve.
			static const bool sBandeAvant = env::GetEnvVar("NK_OMBRE_BANDE_AVANT") != nullptr;
			const float32 bande = (mCfg.autoFitSerre && !sBandeAvant) ? 0.5f * (1.f - 1.f / 1.05f) : 0.f;
			// b.biasParams = NkVec4f{mCfg.shadowBias, mCfg.normalBias, mCfg.softness, 0.f};
			b.biasParams = NkVec4f{mCfg.shadowBias, mCfg.normalBias, mCfg.softness, bande};

			if (mCurFrameSlot < mUBOSlotsRing.Size() && mUBOSlotsRing[mCurFrameSlot].IsValid()) {
				mDevice->WriteBuffer(mUBOSlotsRing[mCurFrameSlot], &b, sizeof(b));
			}
		}

		// ---------------------------------------------------------------------
		// RenderAllShadows : entry-point unique. Lit le scene context via
		// mRender3D, alloue les slots, upload UBO, rend tous les tiles.
		// ---------------------------------------------------------------------
		void NkVirtualShadowMaps::RenderAllShadows(NkICommandBuffer *cmd) {
			if (!cmd || !mRender3D)
				return;

			// Sync ring frame slot avec NkRender3D pour eviter le data hazard
			// entre frames in flight (CPU vs GPU).
			// (23/12/2026, nogee-materiaux-1) L'ANNEAU DE L'IMAGE EN COURS. La passe « Shadows » s'exécute AVANT
			// NkRender3D::Flush, qui seul pose son indice (GetFrameIndex() % n) : GetFrameSlot() rendait ici celui de l'image
			// PRÉCÉDENTE. La table des emplacements partait dans l'anneau d'avant et l'éclairage, qui lit l'anneau de l'image
			// en cours, voyait la table d'une image plus tôt. Invisible tant que les lumières à ombre ne changent pas ; quand
			// elles changent (une lampe éteinte, son ombre décochée), une image lisait l'atlas neuf avec l'ancien rangement :
			// le soleil perdait son ombre, le sol de la pièce devenait blanc (banc des lumières de Nogee, seq_pG). Et le
			// processeur écrivait dans un anneau que la carte pouvait encore lire. Maintenant le même indice que Flush.
			// Contre-épreuve NK_VSM_ANNEAU_ANCIEN=1 : l'indice d'avant. AVANT :
			//     mCurFrameSlot = mRender3D->GetFrameSlot();
			static const bool sAnneauAncien = env::GetEnvVar("NK_VSM_ANNEAU_ANCIEN") != nullptr;
			// le modulo de NkRender3D (son jeu de descripteurs i lie l'anneau i), pas celui de l'anneau d'ici
			const uint32 nImages = mRender3D->GetFramesInFlight();
			if (!sAnneauAncien && mDevice != nullptr && nImages > 0)
				mCurFrameSlot = mDevice->GetFrameIndex() % nImages;
			else
				mCurFrameSlot = mRender3D->GetFrameSlot();
			if (mCurFrameSlot >= mUBOSlotsRing.Size())
				mCurFrameSlot = 0;

			// 1. Reset state + reallocate slots pour cette frame.
			const NkSceneContext &ctx = mRender3D->GetSceneContext();
			mActiveSlotCount = 0;
			for (uint32 i = 0; i < kMaxLightsShadow; i++) {
				mFirstSlotPerLight[i] = -1;
				mSlotCountPerLight[i] = 0;
			}
			mPacker.Reset(mCfg.atlasSize, mCfg.atlasSize);
			// La scene a-t-elle bouge ? (cf. NkRender3D::GetShadowCasterStamp)
			{
				const uint64 stamp = mRender3D->GetShadowCasterStamp();
				mCastersMoved = (stamp != mLastCasterStamp);
				mLastCasterStamp = stamp;
			}
			AllocSlotsForLights(ctx.camera, ctx.lights);
			UploadSlotsUBO();

			if (mActiveSlotCount == 0)
				return;

			// NkVSM v1 caching : compte combien de slots sont a re-rendre. Si
			// TOUS les slots sont cached (scene 100% statique), skip toute la
			// render pass (clear inclus -> preserve les donnees depth des
			// frames precedentes).
			//
			// Note V1 limitation : si AT LEAST 1 slot est non-cached, on clear
			// tout l'atlas et on re-rend les cached aussi (perte du benefice
			// caching pour cette frame). Fix V2 : ajouter ClearRect API au
			// RHI pour clear scissor-bound + rerender uniquement non-cached.
			mRenderedSlotsCount = 0;
			mCachedSlotsCount = 0;
			for (uint32 i = 0; i < mActiveSlotCount; i++) {
				if (mSlots[i].cached)
					mCachedSlotsCount++;
				else
					mRenderedSlotsCount++;
			}
			if (mRenderedSlotsCount == 0) {
				// Toutes les lights sont en cache hit -> skip render pass.
				// L'atlas garde le contenu des frames precedentes (pas de clear).
				return;
			}

			uint32 atlasSz = mCfg.atlasSize;
			cmd->SetClearDepth(1.f, 0);
			NkRect2D area((int32)0, (int32)0, (int32)atlasSz, (int32)atlasSz);
			cmd->BeginRenderPass(NkRenderPassHandle{}, mShadowFB, area);

			for (uint32 i = 0; i < mActiveSlotCount; i++) {
				const NkShadowSlot &s = mSlots[i];
				// Note : on rend AUSSI les slots cached cette frame parce que
				// le clear global les efface. Le caching ne devient effectif
				// que si TOUS les slots sont cached (cf. early return ci-dessus).
				// V2 todo : clear scissor + skip cached rerender.
				NkViewport vp{float32(s.tileRect.x),
							  float32(s.tileRect.y),
							  float32(s.tileRect.w),
							  float32(s.tileRect.h),
							  0.f,
							  1.f,
							  /*flipY=*/false};
				NkRect2D scissor{(int32)s.tileRect.x, (int32)s.tileRect.y, (int32)s.tileRect.w, (int32)s.tileRect.h};
				cmd->SetViewport(vp);
				cmd->SetScissor(scissor);
				// w NEGATIF = face d'omni en DISTANCE LINEAIRE (AllocSlotsPoint) :
				// le depot ecrit dist/portee, meme grandeur que la comparaison.
				if (s.lightPosOrDir.w < 0.f) {
					NkVec4f posFar{s.lightPosOrDir.x, s.lightPosOrDir.y, s.lightPosOrDir.z,
								   -s.lightPosOrDir.w};
					mRender3D->RenderShadowPassLinear(cmd, s.renderMatrix, posFar);
				} else {
					mRender3D->RenderShadowPass(cmd, s.renderMatrix);
				}
			}

			cmd->EndRenderPass();

			// Transition atlas DEPTH_WRITE -> SHADER_READ pour les passes
			// Geometry qui suivent.
			if (mAtlasRhi.IsValid()) {
				cmd->TextureBarrier(mAtlasRhi, NkResourceState::NK_ResourceState_Depth_Write, NkResourceState::NK_ResourceState_Shader_Read,
									NkPipelineStage::NK_PipelineStage_Late_Fragment, NkPipelineStage::NK_PipelineStage_Fragment_Shader);
			}
		}

	} // namespace renderer
} // namespace nkentseu
