/**
 * @file NkRender3D.cpp
 * @brief NKRenderer v5.0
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
#include "NkRender3D_PBRShaders.inl"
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

		// static constexpr uint32 kPBRCamUBOSize = 1056; // (14/12/2026, rendu-tr-socle) + planMiroir : ESSAI RETIRE,
		// voir PBRCamUBO

		// (02/12/2026) les bindings 32 a 35 du jeu global (les reflets dans l'ecran) : sous Vulkan comme avant ;
		// hors Vulkan, SEULEMENT a la demande (NK_SSR=1) et sur un dorsal qui les a (NkSsrDorsalPossible). Sans la
		// variable, le jeu global des autres dorsaux reste celui d'avant, au binding pres.
		// (02/12/2026) hors Vulkan, quand les reflets SERONT ACTIFS (RequestSsrBindings, decide par
		// NkRendererImpl::Init : par defaut sous DX11, NK_SSR=1 sous OpenGL et DX12) ; la lecture de NK_SSR ici est
		// retiree (deux sites lisaient la meme variable ; la decision vit maintenant a un seul). Avant :
		//   const char *v = env::GetEnvVar("NK_SSR");
		//   return v && v[0] == '1' && NkSsrDorsalPossible(api);
		bool NkSsrGlobalBindings(::nkentseu::NkGraphicsApi api, bool requested) {
			if (api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan)
				return true;
			return requested && NkSsrDorsalPossible(api);
		}

		NkRender3D::~NkRender3D() {
			Shutdown();
		}

		bool NkRender3D::Init(NkIDevice *device, NkMeshSystem *mesh, NkMaterialSystem *mat, NkRenderGraph *graph,
							  NkVirtualShadowMaps *shadow, NkEnvironmentSystem *env, NkShaderLibrary *shaderLib,
							  NkResources *resources, uint32 framesInFlight) {
			mDevice = device;
			mMesh = mesh;
			mMat = mat;
			mGraph = graph;
			mShadow = shadow;
			mEnv = env;
			mShaderLib = shaderLib;
			mResources = resources;
			mClouds.Init(device, shaderLib, resources);
			mRain.Init(device, shaderLib, resources);

			// PROFONDEUR DES RINGS = celle du DEVICE, imperativement.
			// mFrameSlot est calcule par `mDevice->GetFrameIndex() % mFramesInFlight`
			// et GetFrameIndex() cycle modulo la profondeur du device (MAX_FRAMES = 3
			// sur GL/VK/DX11/DX12). Si mFramesInFlight est PLUS PETIT, le modulo n'est
			// plus bijectif : la suite des slots devient 0,1,0 | 0,1,0 | ... et le slot 0
			// revient sur DEUX FRAMES CONSECUTIVES -> le CPU reecrit un buffer que le GPU
			// lit encore pour la frame precedente (la fence de BeginFrame ne couvre que
			// N-devFIF) -> donnees dechirees -> clignotement. Voir NkRendererImpl.
			{
				const uint32 devFIF = mDevice ? mDevice->GetMaxFramesInFlight() : 0u;
				uint32 want = framesInFlight < 1u ? 1u : framesInFlight;
				if (devFIF > want)
					want = devFIF;
				mFramesInFlight = want;
			}
			mFrameSlot = 0;

			// ── UBOs (matchent le shader pbr.vert/frag.gl.glsl) ──────────────────
			// Une copie par slot du ring : evite que le CPU stalle quand il
			// ecrit un buffer encore lu par le GPU. Avec mFramesInFlight=1 on
			// retombe sur le comportement legacy (1 buffer partage).
			mUBOCameraRing.Resize(mFramesInFlight);
			mUBOCameraMirrorRing.Resize(mFramesInFlight); // Phase Planar Reflection fix
			mUBOLightsRing.Resize(mFramesInFlight);
			mUBOObjectPool.Resize(mFramesInFlight);

			// Camera UBO : binding 0 (main + mirror dedicated)
			//
			// LA TAILLE EST CELLE DU BLOC REELLEMENT ECRIT, pas celle de
			// NkCameraUBO. Les deux n'ont RIEN A VOIR : NkCameraUBO (528 octets)
			// est une autre disposition, avec invView/invProj separes, que ce
			// chemin n'utilise pas : UploadUBOs ecrit un PBRCamUBO.
			//
			// Tant que PBRCamUBO tenait dans 528 octets, l'erreur ne se voyait
			// pas. En y ajoutant les parametres du ciel il est passe a 592 : tout
			// ce qui depassait etait perdu EN SILENCE, et le premier champ
			// au-dela de la limite : la couleur de SOL, offset 528, n'arrivait
			// jamais au shader. Le zenith (496) et l'horizon (512) passaient
			// encore : le ciel semblait donc « presque » marcher.
			//
			// kPBRCamUBOSize est verifie par static_assert dans UploadUBOs :
			// agrandir le bloc sans ajuster cette valeur casse la COMPILATION au
			// lieu de tronquer sans bruit.
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOCameraRing[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kPBRCamUBOSize));
				mUBOCameraMirrorRing[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kPBRCamUBOSize));
			}

			// Lights UBO : binding 2 (32 lights max). DOIT suivre LightsBlock
			// (UploadUBOs) : `extra` en queue depuis 2026-08-09 (loi d'attenuation
			// + dimensions surfaciques), sinon WriteBuffer deborde du tampon.
			struct LightsUBO {
					NkVec4f pos[32], color[32], dir[32], angles[32];
					int32 count, _p[3];
					NkVec4f extra[32];
			};

			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOLightsRing[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(sizeof(LightsUBO)));
			}

			// PAS de bloc uniforme dedie au ciel : ses parametres voyagent en FIN
			// du bloc camera (cf. PBRCamUBO). Un bloc de plus butait sur DX11, qui
			// n'a que 14 emplacements de constant buffer, et les numeros bas du
			// set 0 sont deja pris par des textures cote moteur.

			// Object UBO : binding 1. Layout std140 doit matcher EXACTEMENT le shader
			// pbr.vert/frag.gl.glsl (sinon le linker GL refuse, ou les reads out-of-buffer
			// donnent un undefined behavior selon le driver).
			struct ObjectUBO {
					NkMat4f model;			  // 0
					NkMat4f normalMatrix;	  // 64
					NkVec4f tint;			  // 128
					float32 metallic;		  // 144
					float32 roughness;		  // 148
					float32 aoStrength;		  // 152
					float32 emissiveStrength; // 156
					float32 normalStrength;	  // 160
					float32 clearcoat;		  // 164
					float32 clearcoatRough;	  // 168
					float32 subsurface;		  // 172
					NkVec4f subsurfaceColor;  // 176 (aligned to 16)
					// NkVSM v1 : shadowOverrides (.x receiveShadow, .z shadowBiasMul)
					// Doit matcher la struct ObjBlock locale dans FlushOpaque +
					// RenderShadowPass (sinon WriteBuffer overflow le buffer pool
					// -> GL_INVALID_VALUE silent + rien ne s'affiche).
					NkVec4f shadowOverrides; // 192
					// 2026-05-24 Triplanar : .x = tileSize en metres (0=disabled),
					// .y = metersPerUnit (echelle globale, copie de NkUnits()),
					// .z = enable flag (0/1 redondant avec .x>0 mais explicite cote
					// shader), .w = ECHELLE DU PARALLAX depuis le 10 aout (ce commentaire
					// disait encore « reserve » : il est faux depuis, cf. NkRender3D.cpp
					// « .w = echelle du parallax »). Doit matcher les SEPT ObjBlock
					// locaux et ObjectUBO dans VS+FS (regle GLSL shared block).
					NkVec4f triplanarParams; // 208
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
			}; // total 240

			static_assert(sizeof(ObjectUBO) == 240, "ObjectUBO std140 layout");
			// (16/10/2026) LE TAMPON DU POOL EST PLUS GRAND QUE CE BLOC : le chemin
			// skinne y ecrit en plus les couches de la peau et les zones de l'atlas
			// (FlushSkinned, ObjB/ObjB2, 304 octets ; le nuanceur Skin les declare).
			// Les autres nuanceurs declarent 240 octets et lisent le debut : un
			// tampon plus grand que le bloc declare est permis par toutes les
			// interfaces, un tampon plus PETIT ne l'est pas. Une seule taille pour
			// les deux allocations (ici et GrowObjectPool), kObjectUBOBytes.
			// Avant : GrowObjectPool allouait 224 octets (« == sizeof(ObjectUBO) »,
			// perime depuis triplanarParams et wetParams) pour un bloc de 240.
			static_assert(sizeof(ObjectUBO) <= kObjectUBOBytes, "le pool d'ObjectUBO doit contenir ObjectUBO");
			// Phase F.B.1 : pool d'ObjectUBO (frame x drawIdx). Pre-alloue
			// mFramesInFlight * mObjectPoolCap buffers a Init pour eviter
			// toute allocation dans le hot path et tout vkCmdUpdateBuffer dans
			// un renderPass actif (interdit par Vulkan).
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOObjectPool[i].Resize(mObjectPoolCap);
				for (uint32 d = 0; d < mObjectPoolCap; d++) {
					mUBOObjectPool[i][d] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kObjectUBOBytes));
				}
			}

			// Bones UBO (skinning GPU). Ring : 1 uniform buffer par
			// frame-in-flight pour eviter la course CPU(write frame N+1)/
			// GPU(read frame N) qui faisait clignoter Vulkan. mFramesInFlight=1
			// retombe sur le comportement legacy.
			// Migration ex-SSBO -> UBO : un mat4 bones[64] (std140, 4096 octets)
			// est portable et solide sur GL/VK/DX11/DX12. Le SSBO precedent etait
			// casse sur DX11/DX12 (StructuredBuffer/SRV ne remontait pas au
			// shader -> skinMat=0 -> mesh invisible) et en course sur Vulkan.
			mUBOBonesRing.Resize(mFramesInFlight);
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOBonesRing[i] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kMaxBonesUBO * sizeof(NkMat4f)));
			}

			// Buffer d'instances (GPU instancing 1-draw) : models[128]+tints[128]
			// (std140, 10240 octets). Même stratégie ring que les bones.
			mUBOInstanceRing.Resize(mFramesInFlight);
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOInstanceRing[i] = mDevice->CreateBuffer(
					NkBufferDesc::Uniform(kMaxInstancesUBO * (sizeof(NkMat4f) + sizeof(NkVec4f))));
			}

			// Pool de buffers d'instances pour les ombres instanciées : un buffer par
			// (batch × invocation de shadow pass), consommé via mShadowInstIdx et reset
			// par frame. Chaque buffer = même layout que mUBOInstanceRing (models+tints).
			// Distinct du ring principal pour éviter tout hazard write/draw entre les
			// multiples passes shadow (une par lumière/cascade/face) qui partageraient
			// sinon le même buffer.
			mUBOShadowInstPool.Resize(mFramesInFlight);
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mUBOShadowInstPool[i].Resize(kShadowInstPoolCap);
				for (uint32 d = 0; d < kShadowInstPoolCap; d++) {
					mUBOShadowInstPool[i][d] = mDevice->CreateBuffer(
						NkBufferDesc::Uniform(kMaxInstancesUBO * (sizeof(NkMat4f) + sizeof(NkVec4f))));
				}
			}

			// Phase E.6b : default white cubemap pour les 4 slots de point cookie.
			// 1x1 par face, blanc pur. User override via SetLightCookieCube3D.
			{
				auto td = NkTextureDesc::Cubemap(1, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, 1);
				td.debugName = "DefaultCubeWhite";
				mDefaultCubeWhite = mDevice->CreateTexture(td);
				if (mDefaultCubeWhite.IsValid()) {
					const uint8_t white[4] = {255, 255, 255, 255};
					for (uint32 face = 0; face < 6; face++) {
						mDevice->WriteTextureRegion(mDefaultCubeWhite, white, 0, 0, 0, 1, 1, 1, 0, face);
					}
				}
			}

			// ── ATLAS MATCAP (30 boules, façon Blender) ──────────────────────────
			// Une matcap est une image de BOULE éclairée, échantillonnée par la normale
			// en ESPACE VUE : uv = normaleVue.xy * 0.5 + 0.5. L'éclairage est peint dans
			// la texture : aucune lumière de scène, aucune ombre, aucun IBL.
			//
			// Les 30 boules tiennent dans UN atlas 6x5 (cf. NkMatcapLibrary) plutôt que
			// dans 30 textures ou un tableau de textures : un seul binding, un seul
			// sampler, aucun changement de descripteur quand l'utilisateur change de
			// matcap. Le shader calcule lui-même l'offset de tuile depuis matcapId, donc
			// AUCUN uniforme supplémentaire n'est nécessaire.
			//
			// UNE SEULE MIP : une matcap est déjà lisse à l'écran, et des mips
			// mélangeraient les tuiles voisines entre elles.
			{
				const uint32 W = NkMatcapLibrary::kAtlasW, H = NkMatcapLibrary::kAtlasH;
				auto td = NkTextureDesc::Tex2D(W, H, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, 1);
				td.debugName = "MatcapAtlas30";
				mMatcapTex = mDevice->CreateTexture(td);
				if (mMatcapTex.IsValid()) {
					NkVector<uint8> px;
					px.Resize(W * H * 4);
					NkMatcapLibrary::GenerateAtlas(px.Data());
					mDevice->WriteTextureRegion(mMatcapTex, px.Data(), 0, 0, 0, W, H, 1, 0, 0);
				}
			}

			// ── TABLES LTC (Heitz et al. 2016 : etape 3 du programme, 10 aout) ──
			// Deux 64x64 RGBA32F : LTC1 = matrice inverse M^-1 ajustee sur GGX,
			// LTC2 = normalisation GGX / Fresnel / spherisation d'horizon. Elles
			// rendent le SPECULAIRE des lumieres surfaciques physiquement correct
			// (le point representatif de Karis reste le repli si les fichiers
			// manquent). Provenance et licence : THIRD_PARTY_LICENSES.md.
			{
				auto loadLtc = [&](const char *path, const char *dbg) -> NkTextureHandle {
					// (11/12/2026) Un fichier ABSENT se dit absent. Avant, il
					// sortait en « (0 octets) » : des apprenants ont cherche des tables vides dans
					// leur kit, alors que le kit ne les contenait pas du tout.
					if (!NkFile::Exists(path)) {
						logger.Warn("[NkRender3D] Table LTC introuvable : {0} (fichier absent ; "
									"copiez Resources/NKRenderer/LUT du kit) - repli point representatif\n",
									path);
						return {};
					}
					NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path);
					if (bytes.Size() != 64u * 64u * 4u * sizeof(float32)) {
						logger.Warn("[NkRender3D] Table LTC invalide : {0} "
									"({1} octets, {2} attendus) - repli point representatif\n",
									path, (uint64)bytes.Size(), (uint64)(64u * 64u * 4u * sizeof(float32)));
						return {};
					}
					auto td2 = NkTextureDesc::Tex2D(64, 64, NkGPUFormat::NK_GPUFormat_RGBA32_Float, 1);
					td2.debugName = dbg;
					NkTextureHandle t = mDevice->CreateTexture(td2);
					if (t.IsValid())
						mDevice->WriteTextureRegion(t, bytes.Data(), 0, 0, 0, 64, 64, 1, 0, 0);
					return t;
				};
				// (2026-10-01) chemins RESOLUS : repertoire courant, puis la racine
				// trouvee en remontant depuis l'executable (NkRendererResourcePath.h).
				mLTC1Tex = loadLtc(NkRendererResolvePath("Resources/NKRenderer/LUT/ltc1.bin").CStr(), "LTC1_MInv");
				mLTC2Tex =
					loadLtc(NkRendererResolvePath("Resources/NKRenderer/LUT/ltc2.bin").CStr(), "LTC2_NormFresnel");
				logger.Info("[NkRender3D] Tables LTC : ltc1={0} ltc2={1}\n", mLTC1Tex.IsValid() ? 1 : 0,
							mLTC2Tex.IsValid() ? 1 : 0);
			}

			// ── Dispositions des jeux de liaisons ────────────────────────────────────────────
			// Jeu de l'image (set 0) : caméra(0) + lampes(2) + ombres(3) + 4 textures
			// de matériau par défaut(4-7) + environnement : irradiance, préfiltré, table BRDF (8/9/10)
			// + carte d'ombre(11). Les liaisons correspondent au shader physique.
			NkDescriptorSetLayoutDesc frameLayout;
			frameLayout
				.Add(0, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(2, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(3, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(4, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(5, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(6, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(7, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(8, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(9, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(10, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(11, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// binding=12 : meme shadow atlas qu'au binding 11 mais lue avec
				// un sampler non-compare (sampler2D au lieu de sampler2DShadow)
				// pour le blocker search PCSS.
				.Add(12, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Phase E.6 : bindings 13..20 = 8 light cookies (sampler2D)
				.Add(13, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(14, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(15, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(16, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(17, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(18, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(19, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(20, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Phase E.6b : bindings 21..24 = 4 point cookies (samplerCube)
				.Add(21, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(22, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(23, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(24, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Phase M.2 : binding=25 = Material Parameter Collection UBO
				// (pool global de params nommes, partage par tous les shaders
				// qui le declarent).
				.Add(25, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Phase N v1 : binding=26 = tSkyEnvCube (samplerCube RGBA32F).
				// Cubemap HDR brut sans Reinhard, sample uniquement par le
				// shader skybox (set=0,binding=26). Permet un background avec
				// vrai dynamic range, separe du tEnvPrefilter qui doit garder
				// Reinhard pour l'IBL specular.
				.Add(26, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Phase H.6 : binding=27 = tVoxelOpacity (sampler3D R8_UNORM).
				// Voxel grid de la scene pour AO long-range via cone-tracing
				// dans le PBR shader. cf. NkVoxelAOSystem.
				.Add(27, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Mode d'affichage : binding=28 = tMatcap (sampler2D), boule matcap
				// échantillonnée par la normale-vue en mode SOLID/WIREFRAME (matcap texture).
				.Add(28, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// Tables LTC (lumieres surfaciques) : 29 = M^-1, 30 = norm/Fresnel.
				.Add(29, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				.Add(30, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics)
				// (10/11/2026) binding=1 = tSondes (sampler3D RGBA16F) : le volume des sondes
				// d'irradiance cuites par le traceur (NkSondes.glsli) ; libre en DX11 (t1), en
				// Vulkan (set 0) et en OpenGL (unite 1).
				.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			// (20/11/2026) 32 a 35 : les reflets dans l'ecran (SetSsr ; lus par la seule variante PBRSsr).
			// VULKAN SEUL : DX11 n'a que 16 echantillonneurs (s0-s15) et les autres dorsaux n'ont pas la variante ;
			// hors du set 2 (materiau, jusqu'a 31). Lies a une texture par defaut tant que rien ne les remplit
			// (preBindGlobalSet). (01/12/2026) LA CAUSE du « Vulkan seul » n'etait pas les 16 echantillonneurs
			// (le generateur HLSL les mutualise en s12-s15 et garde t<binding>) : c'etait la TAILLE des jeux emules des
			// autres dorsaux (OpenGL bindings[32] indexe par le numero, DX11 slots[32] pour 35 entrees, DX12 t0-t31 et
			// s0-s31 dans la signature racine). Portees a 40 dans NKRHI ; avant :
			//   const bool ssrPossible = mDevice->GetApi() == NK_GraphicsApi_Vulkan;
			// (02/12/2026 00 h 55) REPARATION : la ligne ci-dessous, sans garde, a fait planter TOUTE
			// application OpenGL a l'ouverture (NkOpenGLDevice::UpdateDescriptorSets ecrivait bindings[32..35] hors du
			// tableau, avant que NKRHI ne soit agrandi). Le defaut redevient EXACTEMENT celui d'avant (Vulkan seul) ;
			// hors Vulkan, seulement si NK_SSR=1 est pose ET que le dorsal a les bindings (NkSsrDorsalPossible). Gardee
			// pour memoire :
			//   const bool ssrPossible = NkSsrDorsalPossible(mDevice->GetApi());
			const bool ssrPossible =
				NkSsrGlobalBindings(mDevice->GetApi(), mSsrBindingsRequested); // la demande
			mSsrBindingsCreated = ssrPossible; // SsrBindingsPresent : la bascule en cours de route en depend
			if (ssrPossible)
				for (uint32 b = 32u; b <= 35u; ++b)
					frameLayout.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
									::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mGlobalLayout = mDevice->CreateDescriptorSetLayout(frameLayout);

			// Object set layout (set 1) : Object UBO(1) + Bones/Instance UBO(4).
			// binding=4 = uniform buffer des joint matrices (skin) OU des instances
			// (instancing GPU) : lu par le vertex shader concerné. Declare ici pour
			// TOUS les pipelines qui partagent mObjectLayout (PBR/Shadow/Skin).
			// *** binding=4 et PAS 2 *** : sur GL/DX le modèle de binding est APLATI
			// (le numéro de set est ignoré), donc set1/binding2 (bones) collisionnait
			// avec set0/binding2 (LightsUBO du global set) au même point GL 2 : le bind
			// de l'object set écrasait les lumières par draw -> ZÉRO lumière directe +
			// aucune ombre sur GL/DX (VK, avec de vrais descriptor sets, n'était pas
			// touché). binding=4 est libre côté global set (0/2/3/8/25/27). UBO
			// (ex-SSBO) : portable et solide sur les 4 backends.
			NkDescriptorSetLayoutDesc objectLayout;
			objectLayout.Add(1, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
							 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			objectLayout.Add(4, NkDescriptorType::NK_DescriptorType_Uniform_Buffer,
							 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mObjectLayout = mDevice->CreateDescriptorSetLayout(objectLayout);

			// ── Allocate descriptor sets ─────────────────────────────────────────
			// Global : 1 par slot du ring (donnees per-frame).
			// Object : 1 par drawcall x frame (pattern UBO-per-draw, Base03/Vulkan).
			//   Chaque set est bind a son UBO du pool a Init (1:1, jamais re-bind).
			mGlobalSetRing.Resize(mFramesInFlight);
			mGlobalSetMirrorRing.Resize(mFramesInFlight); // Phase Planar Reflection fix
			mObjectSetPool.Resize(mFramesInFlight);
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				mGlobalSetRing[i] = mDevice->AllocateDescriptorSet(mGlobalLayout);
				mGlobalSetMirrorRing[i] = mDevice->AllocateDescriptorSet(mGlobalLayout);
				mObjectSetPool[i].Resize(mObjectPoolCap);
				for (uint32 d = 0; d < mObjectPoolCap; d++) {
					mObjectSetPool[i][d] = mDevice->AllocateDescriptorSet(mObjectLayout);
				}
			}

			// ── Pre-bind static buffers + textures into chaque slot ──────────────
			// Resources statiques (textures defauts, env maps, shadow atlas) : memes
			// valeurs pour tous les slots. UBOs ring : binding sur le buffer du slot.
			NkTextureHandle defAlbedo = mResources ? mResources->GetWhiteTex() : NkTextureHandle{};
			NkTextureHandle defNormal = mResources ? mResources->GetNormalTex() : NkTextureHandle{};
			NkTextureHandle defORM = mResources ? mResources->GetWhiteTex() : NkTextureHandle{};
			NkTextureHandle defEmissive = mResources ? mResources->GetBlackTex() : NkTextureHandle{};
			NkSamplerHandle defSampler = mResources ? mResources->GetSamplerLinearRepeat() : NkSamplerHandle{};

			// Phase Planar Reflection fix : lambda partagee qui pre-bind un
			// global set (main ou mirror) avec un UBO Camera donne. Toutes les
			// autres ressources (lights, shadow, env, voxel, cookies) sont
			// identiques entre les rings main et mirror.
			// (10/11/2026) binding 1 : le volume des SONDES (NkSondes.glsli). Un volume VIDE de
			// 1x1x1 texel tant qu'aucune cuisson ne le remplace (SetSondes) : le nuanceur ne le lit
			// qu'avec probeMax.w > 1,5, mais Vulkan veut un descripteur valide.
			if (!mProbesEmpty.IsValid()) {
				NkTextureDesc tdv = NkTextureDesc::Tex3D(1u, 1u, 1u, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				tdv.debugName = "SondesVide";
				mProbesEmpty = mDevice->CreateTexture(tdv);
				const uint16 zero4[4] = {0u, 0u, 0u, 0u};
				if (mProbesEmpty.IsValid())
					mDevice->WriteTexture(mProbesEmpty, zero4);
				mProbesEmptySamp = mDevice->CreateSampler(NkSamplerDesc::Clamp());
			}
			auto preBindGlobalSet = [&](NkDescSetHandle gs, NkBufferHandle cameraUBO, uint32 i) {
				if (!gs.IsValid())
					return;
				if (mProbesEmpty.IsValid() && mProbesEmptySamp.IsValid())
					mDevice->BindTextureSampler(gs, 1, mProbesEmpty, mProbesEmptySamp);
				// les reflets dans l'ecran (Vulkan) : une texture par defaut tant que SetSsr ne les remplit pas
				if (ssrPossible && defAlbedo.IsValid() && mResources)
					for (uint32 b = 32u; b <= 35u; ++b)
						mDevice->BindTextureSampler(gs, b, defAlbedo, mResources->GetSamplerLinearClamp());
				mDevice->BindUniformBuffer(gs, 0, cameraUBO);
				mDevice->BindUniformBuffer(gs, 2, mUBOLightsRing[i]);

				// ShadowSlotsUBO depuis NkVSM : bind le buffer du ring i correspondant
				// au slot frame i du descriptor set (multi-frame in flight, evite
				// data hazard CPU/GPU).
				if (mShadow && i < mShadow->GetRingSize()) {
					NkBufferHandle sub = mShadow->GetRingBuffer(i);
					if (sub.IsValid()) {
						mDevice->BindUniformBuffer(gs, 3, sub);
					}
				}

				if (defAlbedo.IsValid())
					mDevice->BindTextureSampler(gs, 4, defAlbedo, defSampler);
				if (defNormal.IsValid())
					mDevice->BindTextureSampler(gs, 5, defNormal, defSampler);
				if (defORM.IsValid())
					mDevice->BindTextureSampler(gs, 6, defORM, defSampler);
				if (defEmissive.IsValid())
					mDevice->BindTextureSampler(gs, 7, defEmissive, defSampler);

				if (mEnv) {
					NkSamplerHandle envSamp = mEnv->GetEnvSampler();
					NkSamplerHandle lutSamp = mEnv->GetLUTSampler();
					if (mEnv->GetIrradianceCubemap().IsValid())
						mDevice->BindTextureSampler(gs, 8, mEnv->GetIrradianceCubemap(), envSamp);
					if (mEnv->GetPrefilterCubemap().IsValid())
						mDevice->BindTextureSampler(gs, 9, mEnv->GetPrefilterCubemap(), envSamp);
					if (mEnv->GetBRDFLUT().IsValid())
						mDevice->BindTextureSampler(gs, 10, mEnv->GetBRDFLUT(), lutSamp);
					if (mEnv->GetSkyEnvCube().IsValid())
						mDevice->BindTextureSampler(gs, 26, mEnv->GetSkyEnvCube(), envSamp);
				}

				if (mVoxelAO && mVoxelAO->GetVoxelTexture().IsValid()) {
					mDevice->BindTextureSampler(gs, 27, mVoxelAO->GetVoxelTexture(), mVoxelAO->GetVoxelSampler());
				}

				// Binding 28 : boule matcap (mode SOLID/WIREFRAME, matcap texture).
				// Sampler CLAMP (pas repeat !) : au bord des sphères l'UV frôle 0/1 et le
				// repeat rebouclerait sur le bord opposé -> stries sombres. Clamp = propre.
				NkSamplerHandle mcSamp = mResources ? mResources->GetSamplerLinearClamp() : defSampler;
				if (mMatcapTex.IsValid() && mcSamp.IsValid())
					mDevice->BindTextureSampler(gs, 28, mMatcapTex, mcSamp);

				// Bindings 29/30 : tables LTC (CLAMP obligatoire, les bords de la
				// table portent les rugosites/incidences extremes, un repeat les
				// melangerait). Repli : la texture blanche, et le shader detecte
				// l'absence par uLights (les tables valides ont ete chargees).
				if (mLTC1Tex.IsValid() && mLTC2Tex.IsValid() && mcSamp.IsValid()) {
					mDevice->BindTextureSampler(gs, 29, mLTC1Tex, mcSamp);
					mDevice->BindTextureSampler(gs, 30, mLTC2Tex, mcSamp);
				} else if (mResources) {
					mDevice->BindTextureSampler(gs, 29, mResources->GetWhiteTex(), mResources->GetSamplerLinearClamp());
					mDevice->BindTextureSampler(gs, 30, mResources->GetWhiteTex(), mResources->GetSamplerLinearClamp());
				}

				if (mShadow && mShadow->GetAtlasTexture().IsValid()) {
					mDevice->BindTextureSampler(gs, 11, mShadow->GetAtlasTexture(), mShadow->GetAtlasSampler());
					mDevice->BindTextureSampler(gs, 12, mShadow->GetAtlasTexture(), mShadow->GetAtlasRawSampler());
				}

				if (mResources) {
					NkTextureHandle whiteTex = mResources->GetWhiteTex();
					NkSamplerHandle whiteSamp = mResources->GetSamplerLinearRepeat();
					for (uint32 ci = 0; ci < kMaxCookies3D; ci++) {
						mDevice->BindTextureSampler(gs, 13 + ci, whiteTex, whiteSamp);
					}
					if (mDefaultCubeWhite.IsValid()) {
						for (uint32 ci = 0; ci < kMaxCookiesCube3D; ci++) {
							mDevice->BindTextureSampler(gs, 21 + ci, mDefaultCubeWhite, whiteSamp);
						}
					}
				}
			};

			// Memorise la lambda pour pouvoir REFAIRE ces liaisons plus tard :
			// changer d'environnement cree de NOUVELLES cubemaps, et les sets
			// pointaient encore sur les anciennes -- regenerer le ciel n'avait
			// alors aucun effet visible (constate par Rihen).
			mRebindGlobals = [this]() {
				if (!mDevice || !mEnv)
					return;
				NkSamplerHandle envSamp = mEnv->GetEnvSampler();
				NkSamplerHandle lutSamp = mEnv->GetLUTSampler();
				for (uint32 i = 0; i < mFramesInFlight; i++) {
					NkDescSetHandle sets[2] = {mGlobalSetRing[i], mGlobalSetMirrorRing[i]};
					for (NkDescSetHandle gs : sets) {
						if (!gs.IsValid())
							continue;
						if (mEnv->GetIrradianceCubemap().IsValid())
							mDevice->BindTextureSampler(gs, 8, mEnv->GetIrradianceCubemap(), envSamp);
						if (mEnv->GetPrefilterCubemap().IsValid())
							mDevice->BindTextureSampler(gs, 9, mEnv->GetPrefilterCubemap(), envSamp);
						if (mEnv->GetBRDFLUT().IsValid())
							mDevice->BindTextureSampler(gs, 10, mEnv->GetBRDFLUT(), lutSamp);
						if (mEnv->GetSkyEnvCube().IsValid())
							mDevice->BindTextureSampler(gs, 26, mEnv->GetSkyEnvCube(), envSamp);
					}
				}
			};

			for (uint32 i = 0; i < mFramesInFlight; i++) {
				// Bind main + mirror sets avec leur UBO Camera respectif.
				preBindGlobalSet(mGlobalSetRing[i], mUBOCameraRing[i], i);
				preBindGlobalSet(mGlobalSetMirrorRing[i], mUBOCameraMirrorRing[i], i);

				// Phase F.B.1 : bind chaque set du pool a son UBO du pool (1:1).
				// + Skinning : bind l'UBO de bones de la frame au binding=2 de
				//   chaque set objet (le contenu est reecrit par draw skinne dans
				//   FlushSkinned ; les draws non-skinnes ne lisent jamais ce slot
				//   mais le binding doit etre valide pour le layout VK/DX).
				for (uint32 d = 0; d < mObjectPoolCap; d++) {
					NkDescSetHandle os = mObjectSetPool[i][d];
					if (os.IsValid()) {
						mDevice->BindUniformBuffer(os, 1, mUBOObjectPool[i][d]);
						// Ring : chaque frame i bind SON UBO de bones (pas un
						// buffer partage) -> la frame N+1 ecrit mUBOBonesRing[N+1]
						// pendant que le GPU lit encore mUBOBonesRing[N].
						if (i < mUBOBonesRing.Size() && mUBOBonesRing[i].IsValid()) {
							mDevice->BindUniformBuffer(os, 4, mUBOBonesRing[i]); // binding 4 (anti-collision GL/DX)
						}
					}
				}
			}

			// ── Compile shader PBR + cree pipeline ───────────────────────────────
			// LoadOrCompileVF : cherche d'abord Resources/NKRenderer/Shaders/PBR/GL/
			// pour permettre l'override par l'utilisateur, fallback sur les sources
			// embarquees dans NkRender3D_PBRShaders.inl si absent.
			if (mShaderLib) {
				auto progHandle = mShaderLib->LoadOrCompileVF("PBR", kPBR_VS, kPBR_FS);
				if (progHandle.IsValid()) {
					mPBRShader = mShaderLib->GetRHIHandle(progHandle);
				}
			}

			// Le pipeline PBR est cree paresseusement au 1er FlushOpaque (cf.
			// EnsurePBRPipeline) : Vulkan/DX12 exigent que le pipeline soit
			// RP-compatible avec le fb cible, et le RP de la pass Geometry est
			// construit par le RenderGraph au 1er Execute (apres Init). Creer
			// le pipeline ici avec un fallback swapchain RP genere une
			// incompatibilite format (R16G16B16A16_SFLOAT du HDR target vs
			// B8G8R8A8_SRGB du swapchain) : VUID-vkCmdDraw-renderPass-02684.
			if (!mPBRShader.IsValid()) {
				logger.Errorf("[NkRender3D] PBR shader handle INVALID after LoadOrCompileVF\n");
			}

			// ── Shadow pipeline (D.3b) ───────────────────────────────────────────
			if (mShaderLib) {
				auto progHandle = mShaderLib->LoadOrCompileVF("Shadow", kShadow_VS, kShadow_FS);
				if (progHandle.IsValid()) {
					mShadowShader = mShaderLib->GetRHIHandle(progHandle);
				}
			}
			if (mShadowShader.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShadowShader;
				pd.depthStencil = NkDepthStencilDesc::Default(); // depth write enabled
				// Pipeline Shadow rend dans le shadow atlas (depth-only). En VK
				// le pipeline doit etre cree avec un RP compatible (sinon le
				// fallback swapchain RP color+depth donne un draw incompatible).
				if (mShadow)
					pd.renderPass = mShadow->GetShadowRenderPass();
				// ── NoCull, ET C'EST DEFINITIF : voici pourquoi (7 aout 2026) ────
				// Le culling des faces AVANT a ete ESSAYE ici : il colle l'ombre au
				// pied des objets (l'atlas retient la face arriere, l'epaisseur du
				// caster sert de biais naturel). Mais dans un MODELEUR la camera
				// entre DANS les objets : et les faces culees etant absentes de
				// l'atlas, plus rien n'occultait l'interieur : les parois internes
				// d'un cube ferme recevaient la lumiere du dehors comme si elle
				// traversait (constate par Rihen, capture du 7 aout). Un rendu ou
				// l'interieur d'une boite opaque est eclaire est faux, sans debat.
				//
				// Le contact au pied, lui, n'est PLUS le role du culling : il est
				// assure par le BIAIS DU PLAN RECEPTEUR dans l'echantillonnage PCF
				// (cf. NkShadowAtlas.glsli) : chaque tap se compare au plan du
				// recepteur extrapole, ce qui rend les gros biais inutiles SANS
				// retirer de faces de l'atlas. Les deux exigences tiennent ensemble.
				pd.rasterizer = NkRasterizerDesc::NoCull();
				// ── LE BIAIS QUI NE DECOLLE PAS L'OMBRE ─────────────────────────
				// Il manquait, et ce manque posait un choix impossible (constate par
				// Rihen, capture du 8 aout) : biais de pente a zero -> le contact au
				// sol est parfait mais le cube se couvre d'acne ; biais releve ->
				// l'acne part et l'ombre se decolle du pied.
				//
				// LA DIFFERENCE EST DE NATURE. Les biais du shader deplacent le
				// RECEPTEUR : ils eloignent le point teste de sa propre surface, donc
				// reculent aussi le contact. Le biais du RASTERIZER, lui, ecrit la
				// profondeur du CASTER un cran plus loin de la lumiere au moment ou
				// l'atlas se remplit -- le recepteur n'est pas touche, le contact
				// reste ou il est, et l'auto-ombrage disparait.
				//
				// ── LE SIGNE D'ABORD, IL A DEJA COUTE UNE NUIT (9 aout 2026) ────
				// Dans l'atlas, la profondeur CROIT en s'eloignant de la lumiere
				// (projection standard + clipZ01), et le sampler compare en
				// LESS_EQUAL : eclaire si ref <= profondeur stockee. « Ecrire le
				// caster un cran plus loin » exige donc un biais POSITIF.
				//
				// La premiere version employait -64/-4/-0.02, signe recopie de la
				// ligne de debogage plus bas -- mais elle, elle TIRE vers la camera
				// pour gagner le z-fight d'un overlay : c'est le but INVERSE. Le
				// biais negatif rapprochait le caster de la lumiere, ce qui ETEND
				// les ombres (d'ou un contact au pied « parfait »... par
				// sur-ombrage) et FABRIQUE de l'acne proportionnelle a la pente sur
				// les faces rasantes -- exactement le moire diagonal constate par
				// Rihen sous certains angles de la surfacique, qui survivait a tous
				// les modes de filtrage (la comparaison etait fausse, pas le noyau).
				//
				// LA CONSTANTE DOIT ETRE GRANDE, EN ENTIERS : `rd.DepthBias =
				// (INT)depthBiasConst` (NkDirectX11Device.cpp:1319) TRONQUE le champ.
				// 2 donnait deux unites de profondeur, ~1e-7 -- rien.
				pd.rasterizer.depthBiasConst = 64.f;
				// ── LA PENTE ET SA BORNE VONT ENSEMBLE ──────────────────────────
				// La pente porte l'essentiel : l'acne nait sur les faces vues EN
				// BIAIS par la lumiere, la ou un texel couvre une grande variation
				// de profondeur -- et ce terme est proportionnel a ce gradient,
				// donc nul sur une face de face et fort sur une face rasante. C'est
				// le seul levier qui s'adapte tout seul.
				//
				// MAIS LA BORNE LE PLAFONNE. Avec 0.002, D3D limite le biais total
				// a 0,2 % de la plage de profondeur : sur une face presque parallele
				// a la lumiere -- exactement le cas ou l'acne est la plus marquee --
				// le terme de pente etait ECRETE bien avant d'agir. Monter la pente
				// sans desserrer la borne n'aurait donc RIEN change : les deux se
				// reglent ensemble ou pas du tout.
				//
				// 2 et 0.004 : deux fois le gradient, plafonne a 0,4 % de la plage.
				// Le plafond reste indispensable -- une face vue par la tranche a un
				// gradient qui tend vers l'infini, et sans lui sa profondeur sortirait
				// de toute plage utile (le caster disparaitrait de l'atlas, donc son
				// ombre avec).
				//
				// POURQUOI PAS 4 ET 0.02 (9 aout, capture de Rihen : liséré de sol
				// eclaire entre le pied du cube et le depart de son ombre, variant
				// avec la direction de la lumiere) : le recul du caster SATURAIT au
				// plafond sur les faces rasantes a la lumiere : et 2 % de la plage
				// d'un spot, a mi-portee, vaut des DIZAINES de centimetres monde.
				// L'acne, elle, n'exige qu'environ un demi-texel de gradient par
				// tap : x2 plafonne a 0,4 % garde ~2x la marge theorique tout en
				// divisant par cinq le decollement maximal possible.
				pd.rasterizer.depthBiasSlope = 2.f;
				pd.rasterizer.depthBiasClamp = 0.004f;
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Shadow_DepthOnly";
				// Range push_constant ALL_GRAPHICS : permet aux appelants qui
				// pushent avec stage=ALL_GRAPHICS (convention NkShadowSystem /
				// NkRender3D) de respecter le range declare. Le shader Shadow VS
				// est le seul a lire le push_constant en pratique.
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f));
				// Layout : [global, object] meme si Shadow VS n'utilise que object.
				// Necessaire pour que le bind a set=1 (convention) reste valide en VK.
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout); // reutilise ObjectUBO
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
				// Les autres attributs sont ignores par le shader shadow (depth-only).
				mShadowPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] Shadow pipeline create: shader_valid={0} pipeline_valid={1}\n",
							mShadowShader.IsValid() ? 1 : 0, mShadowPipeline.IsValid() ? 1 : 0);
			}

			// ── Shadow LINEAIRE (faces omni, option par lumiere : 2026-08-10) ─────
			// Le fragment ecrit dist/portee (SV_Depth) : le biais rasterizer devient
			// inerte (il s'applique a la profondeur interpolee, pas a celle ecrite
			// par le FS) : on garde les memes reglages, sans effet, plutot que de
			// faire diverger deux descriptions.
			if (mShaderLib) {
				auto progLin = mShaderLib->LoadOrCompileVF("ShadowLinear", "", "");
				if (progLin.IsValid())
					mShadowLinearShader = mShaderLib->GetRHIHandle(progLin);
				logger.Info("[NkRender3D] ShadowLinear shader compile: valid={0}\n",
							mShadowLinearShader.IsValid() ? 1 : 0);
			}
			if (mShadowLinearShader.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShadowLinearShader;
				pd.depthStencil = NkDepthStencilDesc::Default();
				if (mShadow)
					pd.renderPass = mShadow->GetShadowRenderPass();
				pd.rasterizer = NkRasterizerDesc::NoCull(); // meme regle que Shadow
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Shadow_Linear";
				// PC etendu : lightVP (64) + lightPosFar (16) = 80 octets.
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   sizeof(NkMat4f) + sizeof(NkVec4f));
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout);
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
				mShadowLinearPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] ShadowLinear pipeline create: valid={0}\n",
							mShadowLinearPipeline.IsValid() ? 1 : 0);
			}

			// ── Shadow INSTANCIÉ (ombres des mInstanced en 1 draw/batch) ──────────
			// Version depth-only du shader Instanced : projette N instances dans
			// l'atlas via lightVP (push const) + InstanceUBO (set1 binding4). Réutilise
			// le shadow render pass + mObjectLayout (qui a déjà binding1 + binding4).
			if (mShaderLib) {
				auto progSInst = mShaderLib->LoadOrCompileVF("ShadowInstanced", "", "");
				if (progSInst.IsValid())
					mShadowInstanceShader = mShaderLib->GetRHIHandle(progSInst);
				logger.Info("[NkRender3D] ShadowInstanced shader compile: valid={0}\n",
							mShadowInstanceShader.IsValid() ? 1 : 0);
			}
			if (mShadowInstanceShader.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShadowInstanceShader;
				pd.depthStencil = NkDepthStencilDesc::Default(); // depth write
				if (mShadow)
					pd.renderPass = mShadow->GetShadowRenderPass();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "ShadowInstanced_DepthOnly";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f));
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout); // binding1 + binding4
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
				mShadowInstancePipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] ShadowInstanced pipeline create: shader_valid={0} pipeline_valid={1}\n",
							mShadowInstanceShader.IsValid() ? 1 : 0, mShadowInstancePipeline.IsValid() ? 1 : 0);
			}

			// ── Shadow des maillages A SQUELETTE (08/10/2026) ────────────────────
			// Version depth-only du pipeline Skin : meme vertex layout
			// (NkVertexSkinned, os en TEXCOORD2/3, cf. EnsureSkinPipeline), memes os
			// (set1 binding4), projection par lightVP. Les biais du rasterizer sont
			// ceux du pipeline Shadow (plus haut : le signe, la pente et sa borne y
			// sont justifies) -- un personnage se projette surtout sur LUI-MEME.
			if (mShaderLib) {
				auto progSSkin = mShaderLib->LoadOrCompileVF("ShadowSkinned", "", "");
				if (progSSkin.IsValid())
					mShadowSkinShader = mShaderLib->GetRHIHandle(progSSkin);
				logger.Info("[NkRender3D] ShadowSkinned shader compile: valid={0}\n",
							mShadowSkinShader.IsValid() ? 1 : 0);
			}
			if (mShadowSkinShader.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShadowSkinShader;
				pd.depthStencil = NkDepthStencilDesc::Default(); // depth write
				if (mShadow)
					pd.renderPass = mShadow->GetShadowRenderPass();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.rasterizer.depthBiasConst = 64.f;
				pd.rasterizer.depthBiasSlope = 2.f;
				pd.rasterizer.depthBiasClamp = 0.004f;
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "ShadowSkinned_DepthOnly";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f));
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout); // binding1 + binding4 (os)
				pd.vertexLayout.AddBinding(0, sizeof(NkVertexSkinned), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
					.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
					.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
					.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
					.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0)
					.AddAttribute(6, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 56, "TEXCOORD", 2)
					.AddAttribute(7, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 72, "TEXCOORD", 3);
				mShadowSkinPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] ShadowSkinned pipeline create: shader_valid={0} pipeline_valid={1}\n",
							mShadowSkinShader.IsValid() ? 1 : 0, mShadowSkinPipeline.IsValid() ? 1 : 0);
			}

			// ── Skinning GPU : shader Skin ───────────────────────────────────
			// Source canonique : Resources/NKRenderer/Shaders/Skin/VK/skin.{vert,frag}.vk.glsl
			// (converti VK->GL/HLSL/MSL au run par SPIRV-Cross). Le vertex shader
			// fait du linear blend skinning a partir de l'UBO de bones (set=1,
			// binding=2). Pipeline cree lazy au 1er FlushSkinned (EnsureSkinPipeline).
			if (mShaderLib) {
				auto progSkin = mShaderLib->LoadOrCompileVF("Skin", "", "");
				if (progSkin.IsValid())
					mSkinShader = mShaderLib->GetRHIHandle(progSkin);
				logger.Info("[NkRender3D] Skin shader compile: valid={0}\n", mSkinShader.IsValid() ? 1 : 0);
			}

			// ── GPU instancing : shader Instanced (instanced.{vert,frag}.nksl) ───
			// Source NkSL UNIQUE Resources/.../Shaders/Instanced/NkSL/ compilée par
			// le VRAI NkSLCompiler vers le backend courant (chemin .nksl de
			// LoadOrCompileVF). Vertex layout standard ; lit la matrice par instance
			// via gl_InstanceID. Pipeline créé lazy (EnsureInstancePipeline).
			if (mShaderLib) {
				auto progInst = mShaderLib->LoadOrCompileVF("Instanced", "", "");
				if (progInst.IsValid())
					mInstanceShader = mShaderLib->GetRHIHandle(progInst);
				logger.Info("[NkRender3D] Instanced shader compile: valid={0}\n", mInstanceShader.IsValid() ? 1 : 0);
			}

			// ── Phase N v0.5 : Skybox shader ────────────────────────────────
			// Compile le shader Skybox au Init ; le pipeline est cree lazy au
			// 1er Flush quand mDrawSkybox=true (cf. EnsureSkyboxPipeline).
			if (mShaderLib) {
				auto progSky = mShaderLib->LoadOrCompileVF("Skybox", "", "");
				if (progSky.IsValid())
					mSkyboxShader = mShaderLib->GetRHIHandle(progSky);
				// (14/12/2026, rendu-tr-socle, D4) la variante du ciel de la passe miroir d'un plan PBR (voir
				// DrawSkybox) ; si elle ne se compile pas, le ciel d'avant (retourne en Y) dans toutes les passes,
				// comme avant.
				auto progSkyMiroir = mShaderLib->LoadOrCompileVF("SkyboxMiroir", "", "");
				if (progSkyMiroir.IsValid())
					mSkyboxMiroirShader = mShaderLib->GetRHIHandle(progSkyMiroir);
			}

			// ── Grille infinie (InfiniteGrid) : shader compilé au Init, pipeline lazy ──
			if (mShaderLib) {
				auto progGrid = mShaderLib->LoadOrCompileVF("InfiniteGrid", "", "");
				if (progGrid.IsValid())
					mGridShader = mShaderLib->GetRHIHandle(progGrid);
				logger.Info("[NkRender3D] InfiniteGrid shader compile: valid={0}\n", mGridShader.IsValid() ? 1 : 0);
			}

			// Fournit les layouts partagés au material system afin que ses pipelines
			// soient RP-compatibles et aient la même layout set 0/1 que le PBR pipeline.
			// Le renderPass est inconnu ici (lazy), mis à jour dans Flush() via UpdateRenderPass().
			if (mMat) {
				// NkVertexLayout ici = type RHI (nkentseu::NkVertexLayout),
				// distinct de nkentseu::renderer::NkVertexLayout (NkMeshSystem.h).
				::nkentseu::NkVertexLayout sharedVL;
				sharedVL.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
					.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
					.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
					.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
					.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
				mMat->SetSharedContext(mGlobalLayout, mObjectLayout, sharedVL);
			}

			// ── Shadow ALPHA-TESTED (NkVSM v2) : casters feuillage/masked ─────────
			// Variante du pipeline Shadow qui passe l'UV et sample l'albedo du
			// material (discard < 0.5). set=2 = layout UNIVERSEL des instances
			// (GetInstanceLayout) → on binde matInst->GetDescSet() tel quel dans
			// RenderShadowPass. Cree ici car depend de mMat (layout) + mShadow (RP).
			if (mShaderLib && mMat) {
				auto progHandle = mShaderLib->LoadOrCompileVF("ShadowAlpha", "", "");
				if (progHandle.IsValid())
					mShadowAlphaShader = mShaderLib->GetRHIHandle(progHandle);
			}
			if (mShadowAlphaShader.IsValid() && mMat) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShadowAlphaShader;
				pd.depthStencil = NkDepthStencilDesc::Default();
				if (mShadow)
					pd.renderPass = mShadow->GetShadowRenderPass();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Shadow_AlphaTest";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkMat4f));
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout);
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0);
				mShadowAlphaPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] ShadowAlpha pipeline create: shader_valid={0} pipeline_valid={1}\n",
							mShadowAlphaShader.IsValid() ? 1 : 0, mShadowAlphaPipeline.IsValid() ? 1 : 0);
			}

			bool ringValid = !mUBOCameraRing.Empty() && mUBOCameraRing[0].IsValid();
			logger.Info(
				"[NkRender3D] Init final: ringValid={0} pbrShader.valid={1} (PBR pipeline: lazy create at 1st flush)\n",
				ringValid ? 1 : 0, mPBRShader.IsValid() ? 1 : 0);
			return ringValid && mPBRShader.IsValid();
		}
	} // namespace renderer
} // namespace nkentseu
