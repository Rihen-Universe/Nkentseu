// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkRender3D.cpp  — NKRenderer v5.0
// =============================================================================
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

namespace nkentseu {
	namespace renderer {

		// Taille du bloc CAMERA reellement ecrit par UploadUBOs (PBRCamUBO), et
		// donc taille a allouer. A NE PAS confondre avec sizeof(NkCameraUBO), qui
		// est une AUTRE disposition (528 octets, avec invView/invProj separes) que
		// ce chemin n'utilise pas. Allouer d'apres elle tronquait silencieusement
		// la fin du bloc.
		// Un static_assert dans UploadUBOs verifie l'accord : agrandir PBRCamUBO
		// sans toucher a cette constante casse la COMPILATION, au lieu de perdre
		// les derniers champs sans un mot.
		// 864 depuis l'ajout du BROUILLARD AU SOL (un vec4 en fin de bloc) :
		// 848 auparavant. Le static_assert d'UploadUBOs verifie l'accord.
		// (09/11/2026) 896 : les BORNES DE LA GRILLE VOXEL (deux vec4 en fin de bloc).
		// (20/11/2026) 1024 : les REFLETS DANS L'ECRAN (une mat4 et deux vec4 en fin de bloc ; NkSsr.glsli).
		// static constexpr uint32 kPBRCamUBOSize = 1024; // (avant : sans giDrapeaux)
		static constexpr uint32 kPBRCamUBOSize =
			1040; // (10/11/2026) + sondeMin, sondeMax ; (20/11) + ssr ; (08/12) + giDrapeaux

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
		static bool NkSsrGlobalBindings(::nkentseu::NkGraphicsApi api, bool demandees) {
			if (api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan)
				return true;
			return demandees && NkSsrDorsalPossible(api);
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

			// Camera UBO — binding 0 (main + mirror dedicated)
			//
			// LA TAILLE EST CELLE DU BLOC REELLEMENT ECRIT, pas celle de
			// NkCameraUBO. Les deux n'ont RIEN A VOIR : NkCameraUBO (528 octets)
			// est une autre disposition, avec invView/invProj separes, que ce
			// chemin n'utilise pas — UploadUBOs ecrit un PBRCamUBO.
			//
			// Tant que PBRCamUBO tenait dans 528 octets, l'erreur ne se voyait
			// pas. En y ajoutant les parametres du ciel il est passe a 592 : tout
			// ce qui depassait etait perdu EN SILENCE, et le premier champ
			// au-dela de la limite — la couleur de SOL, offset 528 — n'arrivait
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

			// Lights UBO — binding 2 (32 lights max). DOIT suivre LightsBlock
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

			// Object UBO — binding 1. Layout std140 doit matcher EXACTEMENT le shader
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
			// la texture — aucune lumière de scène, aucune ombre, aucun IBL.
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

			// ── TABLES LTC (Heitz et al. 2016 — etape 3 du programme, 10 aout) ──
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

			// ── Descriptor set layouts ────────────────────────────────────────────
			// Frame set (set 0) : Camera(0) + Lights(2) + Shadow(3) + 4 textures
			// materiel par defaut(4-7) + Env irradiance/prefilter/BRDFLUT(8/9/10)
			// + Shadow map(11). Bindings matchent le shader PBR.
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
			// (instancing GPU) — lu par le vertex shader concerné. Declare ici pour
			// TOUS les pipelines qui partagent mObjectLayout (PBR/Shadow/Skin).
			// *** binding=4 et PAS 2 *** : sur GL/DX le modèle de binding est APLATI
			// (le numéro de set est ignoré), donc set1/binding2 (bones) collisionnait
			// avec set0/binding2 (LightsUBO du global set) au même point GL 2 — le bind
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
			// qu'avec sondeMax.w > 1,5, mais Vulkan veut un descripteur valide.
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

				// Bindings 29/30 : tables LTC (CLAMP obligatoire — les bords de la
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
				// ── NoCull, ET C'EST DEFINITIF — voici pourquoi (7 aout 2026) ────
				// Le culling des faces AVANT a ete ESSAYE ici : il colle l'ombre au
				// pied des objets (l'atlas retient la face arriere, l'epaisseur du
				// caster sert de biais naturel). Mais dans un MODELEUR la camera
				// entre DANS les objets — et les faces culees etant absentes de
				// l'atlas, plus rien n'occultait l'interieur : les parois internes
				// d'un cube ferme recevaient la lumiere du dehors comme si elle
				// traversait (constate par Rihen, capture du 7 aout). Un rendu ou
				// l'interieur d'une boite opaque est eclaire est faux, sans debat.
				//
				// Le contact au pied, lui, n'est PLUS le role du culling : il est
				// assure par le BIAIS DU PLAN RECEPTEUR dans l'echantillonnage PCF
				// (cf. NkShadowAtlas.glsli) — chaque tap se compare au plan du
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
				// plafond sur les faces rasantes a la lumiere — et 2 % de la plage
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

			// ── Shadow LINEAIRE (faces omni, option par lumiere — 2026-08-10) ─────
			// Le fragment ecrit dist/portee (SV_Depth) : le biais rasterizer devient
			// inerte (il s'applique a la profondeur interpolee, pas a celle ecrite
			// par le FS) — on garde les memes reglages, sans effet, plutot que de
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

		// ── Lazy create du pipeline PBR (Bug fix Vulkan : RP compat) ────────────
		bool NkRender3D::EnsurePBRPipeline(NkRenderPassHandle currentRP) {
			if (!mPBRShader.IsValid())
				return false;

			// Si le pipeline existe deja et est compatible avec le RP courant
			// (meme handle, donc meme format/layout), rien a faire. Cas typique :
			// 2eme frame et plus, le fb cache du graph reutilise le meme RP.
			// Si pipeline existe deja, on le reutilise tel quel. Le projet garantit
			// que tous les RPs ou le PBR est dessine partagent les memes formats
			// (HDR R16G16B16A16 + D32_FLOAT) : Vulkan "render pass compatibility"
			// accepte un pipeline cree pour rt_rp utilise dans Geometry_rp et
			// inversement. Detruire+recreer a chaque changement de RP invalide
			// le cmd buffer en cours (vkCmdPipelineBarrier suivants rejetes →
			// EndCapture ne transitionne plus l'image RT → reflet noir).
			if (mPBRPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mPBRShader;
			pd.depthStencil = NkDepthStencilDesc::Default(); // depth test enabled
			// D.1 : NoCull tant que les meshes primitifs n'ont pas de winding
			// CCW garanti (le plane par exemple a un winding inverse).
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			// (20/11/2026) la cible des reflets dans l'ecran, ecrite (SetSsrMrt) ; les variantes blendees
			// ci-dessous repartent d'une seule cible (le dorsal complete sans ecriture)
			if (mSsrMrt)
				pd.blend.attachments.PushBack(NkBlendAttachment::Opaque());
			pd.debugName = "PBR_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			// set=2 = layout per-instance materiau (UBO + albedo/normal/orm/emissive).
			// Le shader PBR canonical sample tAlbedo dans set=2 binding=3 depuis
			// la migration set=0 -> set=2. Sans ce layout, Vulkan voit le set=2
			// comme non declare -> validation spam + chute FPS massive (mesuree
			// 500 -> 150 fps avant ce fix). mMat->GetInstanceLayout() expose le
			// meme layout que celui utilise par BindInstance().
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout — NkVertex3D : pos(vec3), normal(vec3), tangent(vec3),
			//   uv(vec2), uv2(vec2), color(uint32 RGBA8)
			//   Stride = 12+12+12+8+8+4 = 56 bytes
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);

			mPBRPipeline = mDevice->CreateGraphicsPipeline(pd);
			// Variante BLENDEE pour les transparents : meme shader/layouts,
			// fusion alpha + profondeur en LECTURE SEULE (ils se placent
			// derriere les opaques sans s'exclure entre eux).
			{
				NkGraphicsPipelineDesc pb = pd;
				pb.blend = NkBlendDesc::Alpha();
				pb.depthStencil = NkDepthStencilDesc::ReadOnly();
				// DEUX PASSES POUR UN OBJET TRANSPARENT : d'abord ce qui est
				// LOIN de l'oeil (faces arriere, cull FRONT), puis ce qui est
				// PRES (faces avant, cull BACK). Sans cet ordre, le NoCull
				// melangeait les faces dans l'ordre arbitraire du buffer
				// d'indices : sur un cube en verre, seule la face avant
				// paraissait exister (« ya que la premiere face qui est
				// invisible... les faces internes non », Rihen, 11 aout).
				// C'est le remede canonique pour un volume convexe.
				pb.rasterizer.cullMode = ::nkentseu::NkCullMode::NK_CullMode_Front;
				pb.debugName = "PBR_BlendBack";
				mPBRBlendBackPipeline = mDevice->CreateGraphicsPipeline(pb);
				pb.rasterizer.cullMode = ::nkentseu::NkCullMode::NK_CullMode_Back;
				pb.debugName = "PBR_Blend";
				mPBRBlendPipeline = mDevice->CreateGraphicsPipeline(pb);
			}
			mPBRPipelineRP = currentRP;
			logger.Info("[NkRender3D] PBR pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mPBRShader.IsValid() ? 1 : 0, mPBRPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mPBRPipeline.IsValid();
		}

		// ── DEFERRED v1 : pipeline G-buffer fill (lazy, RP-compatible) ────────
		// Calque d'EnsurePBRPipeline avec le shader DeferredGeom (MRT 3 cibles).
		// Le blend desc unique s'applique a toutes les cibles (opaque partout).
		bool NkRender3D::EnsureDeferredGeomPipeline(NkRenderPassHandle currentRP) {
			if (mDeferredGeomPipeline.IsValid())
				return true;
			if (!mDeferredGeomShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("DeferredGeom", "", "");
				if (prog.IsValid())
					mDeferredGeomShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mDeferredGeomShader.IsValid())
				return false;

			NkGraphicsPipelineDesc pd;
			pd.shader = mDeferredGeomShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			// MRT : Vulkan (et DX12) exigent UN blend state PAR attachement
			// couleur — avec 1 seul, les cibles 1..2 sont indefinies (VK sombre,
			// DX12 blanc). 3 cibles => 3 blends opaques.
			while (pd.blend.attachments.Size() < 3)
				pd.blend.attachments.PushBack(NkBlendAttachment::Opaque());
			pd.debugName = "Deferred_GBuffer";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
			mDeferredGeomPipeline = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkRender3D] DeferredGeom pipeline: shader={0} pipeline={1}\n",
						mDeferredGeomShader.IsValid() ? 1 : 0, mDeferredGeomPipeline.IsValid() ? 1 : 0);
			return mDeferredGeomPipeline.IsValid();
		}

		// ── DEFERRED v1 : pipeline lighting fullscreen (lazy) ─────────────────
		// Layouts [global, gbuf]. Le set gbuf (4 samplers) est alloue ICI
		// (lazy) et re-ecrit chaque frame dans RenderDeferredLighting.
		bool NkRender3D::EnsureDeferredLightPipeline(NkRenderPassHandle currentRP) {
			if (mDeferredLightPipeline.IsValid())
				return true;
			if (!mDeferredLightShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("DeferredLight", "", "");
				if (prog.IsValid())
					mDeferredLightShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mDeferredLightShader.IsValid())
				return false;

			if (!mGBufLayout.IsValid()) {
				using RHIStage = ::nkentseu::NkShaderStage;
				NkDescriptorSetLayoutDesc gl;
				gl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, RHIStage::NK_SLStage_All_Graphics)
					.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics)
					.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics)
					.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 RHIStage::NK_SLStage_All_Graphics);
				mGBufLayout = mDevice->CreateDescriptorSetLayout(gl);
				mGBufSet = mDevice->AllocateDescriptorSet(mGBufLayout);
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mDeferredLightShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Deferred_Lighting";
			pd.renderPass = currentRP;
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mGBufLayout);
			// Fullscreen triangle via gl_VertexID : aucun vertex input.
			mDeferredLightPipeline = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkRender3D] DeferredLight pipeline: shader={0} pipeline={1}\n",
						mDeferredLightShader.IsValid() ? 1 : 0, mDeferredLightPipeline.IsValid() ? 1 : 0);
			return mDeferredLightPipeline.IsValid();
		}

		// ── Lazy create du pipeline de skinning GPU ──────────────────────────
		// Calque sur EnsurePBRPipeline mais avec le vertex layout NkVertexSkinned
		// (ajout de aBoneIdx/aBoneWeight) et le shader "Skin". L'UBO de bones
		// est deja lie au set objet (set=1, binding=2) a Init. Memes set layouts
		// que le PBR (global/object/material) -> compatible avec les binds du
		// FlushSkinned (set global + set objet + set materiau fallback).
		bool NkRender3D::EnsureSkinPipeline(NkRenderPassHandle currentRP) {
			if (!mSkinShader.IsValid())
				return false;
			if (mSkinPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mSkinShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Skin_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout NkVertexSkinned : NkVertex3D (56o) + boneIdx(vec4,16o)
			//   + boneWeight(vec4,16o). Stride = 88. Les indices sont en float
			//   (RGBA32_FLOAT) pour rester portables cross-backend (cf. struct).
			pd.vertexLayout.AddBinding(0, sizeof(NkVertexSkinned), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0)
				// boneIdx/boneWeight : semantiques DX = TEXCOORD2 / TEXCOORD3 (PAS
				// BLENDINDICES/BLENDWEIGHT). Le generateur NkSL->HLSL mappe les inputs
				// @location(6)/@location(7) en TEXCOORD avec index sequentiel apres
				// les uv (uv=TEXCOORD0, uv2=TEXCOORD1, boneIdx=TEXCOORD2, boneWeight=
				// TEXCOORD3). Avec BLENDINDICES/BLENDWEIGHT : DX12 rejette l'input
				// layout (signature VS attend TEXCOORD2/3 -> CreateInputLayout echoue
				// -> modele invisible) et DX11 cree le layout mais lie du vide -> poids
				// de bones = 0 -> wsum~0 -> bind pose (modele NON skinne). VK/GL
				// utilisent les locations, les chaines de semantique sont ignorees.
				.AddAttribute(6, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 56, "TEXCOORD", 2)
				.AddAttribute(7, 0, NkVertexFormat::NK_GPUFormat_RGBA32_Float, 72, "TEXCOORD", 3);

			mSkinPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSkinPipelineRP = currentRP;
			logger.Info("[NkRender3D] Skin pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSkinShader.IsValid() ? 1 : 0, mSkinPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSkinPipeline.IsValid();
		}

		// ── Lazy create du pipeline d'instancing GPU ─────────────────────────
		// Calque sur EnsureSkinPipeline mais avec le vertex layout STANDARD
		// (NkVertex3D, sans bones) et le shader "Instanced". Le buffer d'instances
		// est lié au set objet (binding 2). Mêmes set layouts que le PBR/skin.
		bool NkRender3D::EnsureInstancePipeline(NkRenderPassHandle currentRP) {
			if (!mInstanceShader.IsValid())
				return false;
			if (mInstancePipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mInstanceShader;
			pd.depthStencil = NkDepthStencilDesc::Default();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Instanced_Opaque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			if (mMat && mMat->GetInstanceLayout().IsValid())
				pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());

			// Vertex layout STANDARD NkVertex3D (56 octets) — identique au PBR.
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
				.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
				.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
				.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);

			mInstancePipeline = mDevice->CreateGraphicsPipeline(pd);
			mInstancePipelineRP = currentRP;
			logger.Info(
				"[NkRender3D] Instanced pipeline (lazy) create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
				mInstanceShader.IsValid() ? 1 : 0, mInstancePipeline.IsValid() ? 1 : 0, currentRP.id);
			return mInstancePipeline.IsValid();
		}

		// ── Phase N v0.5 : EnsureSkyboxPipeline (lazy, RP-compatible) ───────
		// Pipeline minimal : pas de VBO (gl_VertexIndex pour 3 verts fullscreen),
		// depth test LEQUAL + depthWrite=false (les objets dessines apres
		// peuvent occlure la skybox sans qu'elle leur barre la route).
		bool NkRender3D::EnsureSkyboxPipeline(NkRenderPassHandle currentRP) {
			if (!mSkyboxShader.IsValid())
				return false;
			// (14/12/2026, rendu-tr-socle, D4) la variante de la passe miroir d'un plan PBR : les memes etats, plus le
			// jeu objet (set 1, ObjectUBO : le plan du dessin). Creee dans la passe miroir (sa passe de rendu), une
			// fois.
			if (mPendingMirrorActive && mPendingMirrorPlan && mSkyboxMiroirShader.IsValid() &&
				!mSkyboxMiroirPipeline.IsValid()) {
				NkGraphicsPipelineDesc pm;
				pm.shader = mSkyboxMiroirShader;
				NkDepthStencilDesc dsm;
				dsm.depthTestEnable = true;
				dsm.depthWriteEnable = false;
				dsm.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pm.depthStencil = dsm;
				pm.rasterizer = NkRasterizerDesc::NoCull();
				pm.blend = NkBlendDesc::Opaque();
				pm.debugName = "SkyboxMiroir";
				pm.renderPass = currentRP;
				pm.descriptorSetLayouts.PushBack(mGlobalLayout);
				pm.descriptorSetLayouts.PushBack(mObjectLayout);
				mSkyboxMiroirPipeline = mDevice->CreateGraphicsPipeline(pm);
				logger.Info("[NkRender3D] SkyboxMiroir pipeline create: pipeline_valid={0} rp.id={1}\n",
							mSkyboxMiroirPipeline.IsValid() ? 1 : 0, currentRP.id);
			}
			if (mSkyboxPipeline.IsValid())
				return true;

			NkGraphicsPipelineDesc pd;
			pd.shader = mSkyboxShader;
			// Depth : test LEQUAL pour passer le clear=1.0 du depth buffer,
			// mais pas d'ecriture - les objets opaques garderont leur depth.
			{
				NkDepthStencilDesc ds;
				ds.depthTestEnable = true;
				ds.depthWriteEnable = false;
				ds.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pd.depthStencil = ds;
			}
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "Skybox";
			pd.renderPass = currentRP;
			// Set 0 = global set (CameraUBO @0 + tEnvPrefilter @9 reuse-direct).
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			// Pas de vertex layout (gl_VertexIndex only dans le vert shader).

			mSkyboxPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSkyboxPipelineRP = currentRP;
			logger.Info("[NkRender3D] Skybox pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSkyboxShader.IsValid() ? 1 : 0, mSkyboxPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSkyboxPipeline.IsValid();
		}

		// Draw 1 triangle fullscreen avec le pipeline Skybox. Doit etre appele
		// dans la passe Geometry, AVANT les drawcalls opaques (pour que le
		// depth=1.0 ecrit par la skybox ne masque pas les objets — bien que
		// depthWrite=false ait neutralise ce risque, garder l'ordre logique).
		void NkRender3D::DrawSkybox(NkICommandBuffer *cmd) {
			if (!mDrawSkybox || !cmd)
				return;
			if (!mSkyboxPipeline.IsValid())
				return;

			// (14/12/2026, rendu-tr-socle, D4) LE CIEL DE LA CIBLE MIROIR D'UN PLAN PBR. Le ciel retourne en Y n'est
			// juste que pour un sol : la cible du marbre du hall (-x 4,31) montrait, derriere les fenetres, le sol du
			// modele de ciel (haut du marbre 0,577 du traceur). La variante SkyboxMiroir retourne la direction par le
			// plan de CE dessin, pose dans un ObjectUBO du pool (colonne 3 de normalMatrix, comme FlushOpaque) : le
			// bloc camera miroir, un par image, ne peut pas porter un plan par cible. NK_MIROIR_CIEL_AVANT=1 : le
			// pipeline d'avant (la contre-epreuve, au bit).
			static const bool sSkyBefore = env::GetEnvVar("NK_MIROIR_CIEL_AVANT") != nullptr;
			const bool cielPlan = mPendingMirrorActive && mPendingMirrorPlan && !sSkyBefore &&
								  mSkyboxMiroirPipeline.IsValid() && mFrameSlot < mUBOObjectPool.Size() &&
								  mFrameSlot < mObjectSetPool.Size() && AvailableObjects(1u);
			// Bind pipeline + global set (CameraUBO + prefilter cubemap).
			// Phase Planar Reflection fix : bind le ring mirror si en mirror pass.
			// cmd->BindGraphicsPipeline(mSkyboxPipeline);
			cmd->BindGraphicsPipeline(cielPlan ? mSkyboxMiroirPipeline : mSkyboxPipeline);
			NkDescSetHandle gs;
			if (mPendingMirrorActive) {
				gs = (mFrameSlot < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[mFrameSlot] : NkDescSetHandle{};
			} else {
				gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			}
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			if (cielPlan) {
				// Le bloc objet COMPLET (240 o, comme les autres passes) ; seule la colonne 3 de normalMatrix est lue.
				struct ObjBlockSky {
						NkMat4f model;
						NkMat4f normalMatrix;
						NkVec4f remaining[7];
				};

				static_assert(sizeof(ObjBlockSky) == 240, "ObjBlock std140 du ciel miroir");
				ObjBlockSky ob{};
				ob.model = NkMat4f::Identity();
				ob.normalMatrix = NkMat4f::Identity();
				ob.normalMatrix[3][0] = mPendingClipPlane.x;
				ob.normalMatrix[3][1] = mPendingClipPlane.y;
				ob.normalMatrix[3][2] = mPendingClipPlane.z;
				ob.normalMatrix[3][3] = mPendingClipPlane.w;
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mObjectDrawIdx++;
			}

			// 3 vertices, 1 instance (fullscreen triangle sans VBO)
			cmd->Draw(3, 1, 0, 0);
		}

		// ── Grille infinie style Blender (plan y=0) ─────────────────────────────
		bool NkRender3D::EnsureGridPipeline(NkRenderPassHandle currentRP) {
			if (!mGridShader.IsValid())
				return false;
			if (mGridPipeline.IsValid() && mGridPipelineRP == currentRP)
				return true;
			if (mGridPipeline.IsValid()) {
				mDevice->DestroyPipeline(mGridPipeline);
				mGridPipeline = {};
			}

			NkGraphicsPipelineDesc pd;
			pd.shader = mGridShader;
			// Depth : test LEQUAL (la grille au sol s'affiche sur/à hauteur du sol),
			// pas d'écriture (overlay qui respecte la profondeur des objets opaques).
			{
				NkDepthStencilDesc ds;
				ds.depthTestEnable = true;
				ds.depthWriteEnable = false;
				ds.depthCompareOp = ::nkentseu::NkCompareOp::NK_CompareOp_Less_Equal;
				pd.depthStencil = ds;
			}
			pd.rasterizer = NkRasterizerDesc::NoCull(); // triangle plein-écran, pas de cull
			// MÊME TECHNIQUE QUE LES LIGNES DEBUG (cf. EnsureDebugLinePipeline) :
			// biais négatif, qui tire la grille vers la caméra. Sans lui, une grille
			// à la MÊME hauteur qu'un sol solide (tous deux à y=0, ce qui est le cas
			// exact voulu) se faisait recouvrir par le sol dessiné après elle. On
			// réglait cela en remontant la grille d'un centimètre — mais déplacer la
			// géométrie pour un problème d'affichage fausse le zéro de la scène :
			// les objets posés au sol s'y enfonçaient, et les ombres tombaient sous
			// la surface censée les recevoir.
			pd.rasterizer.depthBiasConst = -1.5f;
			pd.rasterizer.depthBiasSlope = -1.5f;
			// Meme clamp que les lignes debug, meme raison : vue au ras du sol, le
			// gradient de profondeur du quad explose et le terme de pente avec lui.
			pd.rasterizer.depthBiasClamp = -0.001f;
			pd.blend = NkBlendDesc::Alpha(); // fondu de l'intérieur + lignes
			pd.debugName = "InfiniteGrid";
			pd.renderPass = currentRP;
			// Push constant = 6 vec4 (lineColor, cellColor, axisX, axisZ, params, extra).
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 6);
			pd.descriptorSetLayouts.PushBack(mGlobalLayout); // set 0 = CameraUBO
			// Pas de vertex layout (le quad est généré via gl_VertexID).

			mGridPipeline = mDevice->CreateGraphicsPipeline(pd);
			mGridPipelineRP = currentRP;
			logger.Info("[NkRender3D] Grid pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mGridShader.IsValid() ? 1 : 0, mGridPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mGridPipeline.IsValid();
		}

		void NkRender3D::DrawGrid(NkICommandBuffer *cmd) {
			if (!mDrawGrid || !cmd || !mGridPipeline.IsValid())
				return;
			cmd->BindGraphicsPipeline(mGridPipeline);

			// Push constant : doit matcher le bloc PC des shaders infinitegrid.*.nksl.
			struct GridPC {
					NkVec4f lineColor;
					NkVec4f cellColor;
					NkVec4f axisXColor;
					NkVec4f axisZColor;
					NkVec4f params; // .x=cellSize .y=majorEvery .z=extent .w=fadeEnd
					NkVec4f extra;	// .x=planeY ; .yzw réservés
			} pc;

			pc.lineColor = mGridParams.lineColor;
			pc.cellColor = mGridParams.cellColor;
			pc.axisXColor = mGridParams.axisXColor;
			pc.axisZColor = mGridParams.axisZColor;
			pc.params = NkVec4f{mGridParams.cellSize, mGridParams.majorEvery, mGridParams.extent, mGridParams.fadeEnd};
			pc.extra = NkVec4f{mGridParams.planeY, mGridParams.showMinor ? 1.f : 0.f, mGridParams.showMajor ? 1.f : 0.f,
							   mGridParams.showAxes ? 1.f : 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(GridPC), &pc);

			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			cmd->Draw(3, 1, 0, 0); // 1 triangle plein-écran (reconstruction de rayon)
		}

		// ═════════════════════════════════════════════════════════════════════════
		// Sélection « outline silhouette » façon Blender (post-process edge-detect).
		// Passe 1 (RenderSelectionMask) : objets sélectionnés rendus SEULS en blanc
		//   dans une cible offscreen R8 -> silhouette pleine.
		// Passe 2 (CompositeSelectionOutline) : plein écran, dilatation-différence du
		//   masque -> fin liseré orange composité par-dessus l'image finale.
		// ═════════════════════════════════════════════════════════════════════════
		void NkRender3D::SetSelectionOutline(bool enabled, NkVec4f color, float32 thicknessPx) {
			if (enabled != mSelOutline)
				mSelOutlineGraphDirty = true; // (dé)active les passes -> rebuild du graph
			mSelOutline = enabled;
			mSelOutlineColor = color;
			mSelOutlineThickness = (thicknessPx > 0.f) ? thicknessPx : 1.f;
			if (mSelOutlineThickness > 8.f)
				mSelOutlineThickness = 8.f; // borne raisonnable (rayon de recherche en px)
		}

		void NkRender3D::SubmitSelection(const NkDrawCall3D &dc, bool isActive) {
			if (!dc.mesh.IsValid())
				return;
			mSelection.PushBack(dc);
			// Niveau ecrit dans le masque : 1.0 = ACTIF, 0.5 = selectionne. C'est ce
			// niveau qui permet au shader de contour de distinguer les deux, comme
			// Blender le fait. Un masque binaire ne pouvait pas porter l'information.
			mSelectionActive.PushBack(isActive ? (uint8)1 : (uint8)0);
		}

		// Pipeline MASQUE : shader trivial (VS = viewProj*model, FS = blanc), sans
		// depth (silhouette pleine), NoCull (les deux faces -> masque plein). Set 0 =
		// CameraUBO (même UBO que la scène -> alignement exact) ; model en push const.
		bool NkRender3D::EnsureSelMaskPipeline(NkRenderPassHandle currentRP) {
			if (mSelMaskPipeline.IsValid() && mSelMaskPipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mSelMaskShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("SelMask", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::SelMask] shader compile FAIL\n");
					return false;
				}
				mSelMaskShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mSelMaskShader.IsValid())
				return false;
			if (mSelMaskPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelMaskPipeline);
				mSelMaskPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mSelMaskShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "SelMask";
			pd.renderPass = currentRP;
			// model (mat4) + level (vec4). La plage DOIT couvrir les deux : declaree a
			// sizeof(NkMat4f) seul, le niveau pousse au-dela de la plage etait rejete et
			// le masque ressortait VIDE — plus aucun lisere, sans le moindre message
			// d'erreur. Toute evolution du push-constant d'un shader doit etre reportee
			// ICI, sous peine d'une disparition silencieuse.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
							   (uint32)(sizeof(NkMat4f) + sizeof(NkVec4f)));
			pd.descriptorSetLayouts.PushBack(mGlobalLayout); // set 0 = CameraUBO
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
			mSelMaskPipeline = mDevice->CreateGraphicsPipeline(pd);
			mSelMaskPipelineRP = currentRP;
			logger.Info("[NkRender3D] SelMask pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSelMaskShader.IsValid() ? 1 : 0, mSelMaskPipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSelMaskPipeline.IsValid();
		}

		void NkRender3D::RenderSelectionMask(NkICommandBuffer *cmd) {
			if (!cmd || !mSelOutline || mSelection.Empty() || !mMesh)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("SelectionMask");
			if (!EnsureSelMaskPipeline(rp))
				return;
			cmd->BindGraphicsPipeline(mSelMaskPipeline);
			// set 0 = per-frame (CameraUBO). Même slot que le Flush principal (déjà
			// uploadé cette frame) -> viewProj identique -> masque aligné pixel-exact.
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			for (auto &dc : mSelection) {
				if (!dc.mesh.IsValid())
					continue;

				struct MaskPC {
						NkMat4f model;
						NkVec4f level; // .x = 1.0 (actif) ou 0.5 (selectionne)
				} mpc;

				mpc.model = dc.transform;
				const uint32 di = (uint32)(&dc - mSelection.Data());
				const bool act = (di < (uint32)mSelectionActive.Size()) && mSelectionActive[di] != 0;
				mpc.level = {act ? 1.f : 0.5f, 0.f, 0.f, 0.f};
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(mpc), &mpc);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
			}
		}

		// Pipeline OUTLINE : fullscreen triangle (comme Blit/FXAA), lit le masque au
		// binding 0, alpha-blend du liseré sur la cible finale. Layout+set du sampler
		// créés paresseusement ici (dédiés : pas de partage -> pas d'écrasement au
		// Submit sur les backends à commandes différées, cf. NkPostProcessStack).
		bool NkRender3D::EnsureSelOutlinePipeline(NkRenderPassHandle currentRP) {
			if (mSelOutlinePipeline.IsValid() && mSelOutlinePipelineRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mSelOutlineShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("SelOutline", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::SelOutline] shader compile FAIL\n");
					return false;
				}
				mSelOutlineShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mSelOutlineShader.IsValid())
				return false;
			if (!mSelTexLayout.IsValid()) {
				NkDescriptorSetLayoutDesc layout;
				layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mSelTexLayout = mDevice->CreateDescriptorSetLayout(layout);
				mSelTexSet = mDevice->AllocateDescriptorSet(mSelTexLayout);
			}
			if (mSelOutlinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelOutlinePipeline);
				mSelOutlinePipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mSelOutlineShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Alpha(); // liseré composité par dessus l'image finale
			pd.debugName = "SelOutline";
			pd.renderPass = currentRP;
			// params + color : DEUX vec4, pas plus. Sur le chemin OpenGL, au-dela de
			// cette taille les valeurs ne sont pas livrees de facon fiable — le shader
			// derive donc lui-meme la teinte de l'objet actif.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 2);
			if (mSelTexLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mSelTexLayout);
			// Pas de vertex layout (triangle plein-écran généré via gl_VertexID).
			mSelOutlinePipeline = mDevice->CreateGraphicsPipeline(pd);
			mSelOutlinePipelineRP = currentRP;
			logger.Info("[NkRender3D] SelOutline pipeline create: shader_valid={0} pipeline_valid={1} rp.id={2}\n",
						mSelOutlineShader.IsValid() ? 1 : 0, mSelOutlinePipeline.IsValid() ? 1 : 0, currentRP.id);
			return mSelOutlinePipeline.IsValid();
		}

		void NkRender3D::CompositeSelectionOutline(NkICommandBuffer *cmd, NkTextureHandle maskTex) {
			if (!cmd || !mSelOutline || !maskTex.IsValid())
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("SelectionOutline");
			if (!EnsureSelOutlinePipeline(rp))
				return;
			// Filet de sécurité : si aucune propagation de taille n'a eu lieu (mW/mH
			// à 0), l'edge-detect diviserait par 1 -> offsets d'échantillonnage à
			// l'échelle de tout l'écran -> liseré invisible. On retombe alors sur la
			// taille swapchain (== taille de rendu hors mode SetRenderSizeOverride).
			if ((mW == 0 || mH == 0) && mDevice) {
				uint32 sw = mDevice->GetSwapchainWidth();
				uint32 sh = mDevice->GetSwapchainHeight();
				if (sw > 0 && sh > 0) {
					mW = sw;
					mH = sh;
				}
			}
			if (mSelTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (samp.IsValid())
					mDevice->BindTextureSampler(mSelTexSet, 0, maskTex, samp);
			}
			cmd->BindGraphicsPipeline(mSelOutlinePipeline);
			if (mSelTexSet.IsValid())
				cmd->BindDescriptorSet(mSelTexSet, 0);

			// yFlipUV : le masque et la cible finale sont des offscreens de MÊME
			// orientation. Sur GL (origine bas-gauche partout) l'UV direct aligne le
			// masque sur la scène ; VK/DX rendent la cible Y-flippée -> flip vertical.
			const bool isGL = mDevice && mDevice->GetApi() == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;

			struct OutlinePC {
					NkVec4f params; // .x=invResW .y=invResH .z=thicknessPx .w=yFlipUV
					NkVec4f color;	// teinte de base ; le shader en derive l'actif
			} pc;

			pc.params = {1.f / (float32)(mW > 0 ? mW : 1), 1.f / (float32)(mH > 0 ? mH : 1), mSelOutlineThickness,
						 isGL ? 1.f : -1.f};
			pc.color = mSelOutlineColor;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// ── RENDU DESSINE : L'ENCRE D'ECRAN (07/12/2026) ────────
		// Pourquoi une passe d'ecran et pas la coque inversee (FlushToonOutline) :
		//   1. la coque ne suit pas un bord DECOUPE par alpha : elle extrude la plaque
		//      entiere, le trait dessine le rectangle de la plaque, pas la feuille ;
		//   2. la bibliotheque l'a mesuree a 1-2 px sur des feuilles vues par la
		//      tranche (bord d'encre 0,69 a 0,87, arbre_cartoon.py contour_2d) ;
		//   3. son extrusion RADIALE depuis l'origine du maillage (indispensable aux
		//      cubes) rentre sous un dome dont l'origine est au pied de l'arbre.
		// Le masque ne garde que les pixels VISIBLES des objets a encre (profondeur
		// principale en lecture) : un objet devant coupe le trait comme il le doit.
		bool NkRender3D::EnsureMaskDrawPipeline(NkRenderPassHandle currentRP) {
			if (mMaskDrawPipeline.IsValid() && mMaskDrawRP == currentRP)
				return true;
			if (!mShaderLib || !mMat)
				return false;
			if (!mMaskDrawShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("DessinMasque", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::DessinMasque] shader compile FAIL\n");
					return false;
				}
				mMaskDrawShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mMaskDrawShader.IsValid())
				return false;
			if (mMaskDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mMaskDrawPipeline);
				mMaskDrawPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mMaskDrawShader;
			// Profondeur PRINCIPALE en lecture (comme MotionVectors) : LEQUAL, sans
			// ecriture ; le sommet est tire d'un epsilon vers la camera (dessinmasque.vert).
			pd.depthStencil = NkDepthStencilDesc::ReadOnly();
			pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
			// Sans cull : les gabarits Toon sont sans cull (NkMaterialSystem, reg) et une
			// plaque de feuilles se voit des deux cotes.
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "DessinMasque";
			pd.renderPass = currentRP;
			pd.descriptorSetLayouts.PushBack(mGlobalLayout);
			pd.descriptorSetLayouts.PushBack(mObjectLayout);
			pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout()); // jeu 2 du Toon (ToonUBO, tAlbedo)
			pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
				.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
				.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0);
			mMaskDrawPipeline = mDevice->CreateGraphicsPipeline(pd);
			mMaskDrawRP = currentRP;
			logger.Info("[NkRender3D] DessinMasque pipeline create: shader_valid={0} pipeline_valid={1}\n",
						mMaskDrawShader.IsValid() ? 1 : 0, mMaskDrawPipeline.IsValid() ? 1 : 0);
			return mMaskDrawPipeline.IsValid();
		}

		void NkRender3D::RenderDrawingMask(NkICommandBuffer *cmd) {
			if (!cmd || !mDrawingActive || !mMat || !mMesh || mOpaque.Empty())
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DessinMasque");
			if (!EnsureMaskDrawPipeline(rp))
				return;
			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;
			cmd->BindGraphicsPipeline(mMaskDrawPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				NkMaterialInstance *mi = dc.material.IsValid() ? mMat->GetInstance(dc.material) : nullptr;
				if (!mi || mMat->InstanceInkPx(mi) <= 0.f || !mi->GetDescSet().IsValid())
					continue;
				if (!AvailableObjects(1u))
					break;

				// Le bloc objet COMPLET (240 o, comme les autres passes) : seuls model et
				// normalMatrix sont lus, le reste est ecrit a zero plutot que laisse a
				// l'appreciation d'une mise a jour partielle de tampon constant.
				struct ObjBlockDrawing {
						NkMat4f model;
						NkMat4f normalMatrix;
						NkVec4f remaining[7];
				};

				static_assert(sizeof(ObjBlockDrawing) == 240, "ObjBlock std140 masque d'encre");
				ObjBlockDrawing ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				cmd->BindDescriptorSet(mi->GetDescSet(), 2);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
		}

		bool NkRender3D::EnsureInkDrawPipeline(NkRenderPassHandle currentRP) {
			if (mInkDrawPipeline.IsValid() && mInkDrawRP == currentRP)
				return true;
			if (!mShaderLib)
				return false;
			if (!mInkDrawShader.IsValid()) {
				auto prog = mShaderLib->LoadOrCompileVF("DessinEncre", "", "");
				if (!prog.IsValid()) {
					logger.Errorf("[NkR3D::DessinEncre] shader compile FAIL\n");
					return false;
				}
				mInkDrawShader = mShaderLib->GetRHIHandle(prog);
			}
			if (!mInkDrawShader.IsValid())
				return false;
			if (!mDessinTexLayout.IsValid()) {
				NkDescriptorSetLayoutDesc layout;
				layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mDessinTexLayout = mDevice->CreateDescriptorSetLayout(layout);
				mDessinTexSet = mDevice->AllocateDescriptorSet(mDessinTexLayout);
			}
			if (mInkDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mInkDrawPipeline);
				mInkDrawPipeline = {};
			}
			NkGraphicsPipelineDesc pd;
			pd.shader = mInkDrawShader;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			// Le trait REMPLACE le pixel (aplat d'encre) ; hors trait, le fragment est ecarte.
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "DessinEncre";
			pd.renderPass = currentRP;
			// DEUX vec4, pas plus (cf. SelOutline : au-dela, OpenGL ne les livre pas surement).
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(NkVec4f) * 2);
			if (mDessinTexLayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mDessinTexLayout);
			mInkDrawPipeline = mDevice->CreateGraphicsPipeline(pd);
			mInkDrawRP = currentRP;
			logger.Info("[NkRender3D] DessinEncre pipeline create: shader_valid={0} pipeline_valid={1}\n",
						mInkDrawShader.IsValid() ? 1 : 0, mInkDrawPipeline.IsValid() ? 1 : 0);
			return mInkDrawPipeline.IsValid();
		}

		void NkRender3D::CompositeInkDraw(NkICommandBuffer *cmd, NkTextureHandle maskTex, uint32 w, uint32 h) {
			if (!cmd || !mDrawingActive || !maskTex.IsValid() || mDrawingRadiusPx <= 0.f || w == 0 || h == 0)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DessinEncre");
			if (!EnsureInkDrawPipeline(rp))
				return;
			if (mDessinTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerNearestClamp();
				if (samp.IsValid())
					mDevice->BindTextureSampler(mDessinTexSet, 0, maskTex, samp);
			}
			cmd->BindGraphicsPipeline(mInkDrawPipeline);
			if (mDessinTexSet.IsValid())
				cmd->BindDescriptorSet(mDessinTexSet, 0);

			// Rayons bornes a 4 px : la boucle du nuanceur couvre un carre de 9 x 9.
			// Traits interieurs : la marche de profondeur se compare a la TAILLE D'UN
			// PIXEL a cette profondeur (empreinte), pas a la distance. P11 = 1/tan(fov/2)
			// en perspective (taille = profondeur x 2/(P11 H)), 1/demi-hauteur en
			// ortho (taille constante 2/(P11 H)). k = 6 : une pente reguliere ne trace
			// qu'au-dela de atan(6) = 80,5 degres du regard, contre la silhouette.
			// (Premiere version : 5 % de la distance ; a 30 m, il fallait une marche
			// de 1,5 m, presque aucun trait interieur ne sortait. Mesure du 07/12.)
			struct InkPC {
					NkVec4f p0;
					NkVec4f p1;
			} pc;

			const float32 R = mDrawingRadiusPx < 4.f ? mDrawingRadiusPx : 4.f;
			const float32 Ri = mDrawingInnerPx < 4.f ? mDrawingInnerPx : 4.f;
			float32 p11 = mCtx.camera.GetProj()[1][1];
			if (p11 < 0.f)
				p11 = -p11;
			if (p11 < 1.0e-6f)
				p11 = 1.0e-6f;
			const float32 size = 2.f / (p11 * (float32)h);
			const bool ortho = mCtx.camera.IsOrtho();
			// pc.p0 = {R, Ri, 0.05f, 0.f};   // ancien seuil relatif (voir plus haut)
			pc.p0 = {R, Ri, ortho ? 0.f : size, ortho ? size : 0.f};
			pc.p1 = {(float32)w, (float32)h, 6.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// CUMUL SUR TOUTE LA VIE DU PROCESSUS. `mCullStats` est remis a zero a
		// chaque image : il ne peut pas repondre a « combien au total ». Ce
		// compteur-ci est lu une fois, a l'arret, et donne le chiffre qu'on
		// cherche sans avoir a scruter chaque image.
		static uint64 sUnsetAABBTotal = 0;
		static uint64 sSubmitTotal = 0;

		// (09/12/2026) LES DESSINS HORS DU MIROIR : la passe miroir (FlushIntoRT) redessinait TOUT ce
		// que la camera principale voit (culling a la soumission), et les lots instancies SANS aucun culling. Un dessin
		// dont l'etendue REFLECHIE (les 8 coins par la matrice miroir) sort du cone de la camera ne peut allumer aucun
		// pixel de la cible : il est ecarte. Seulement pour la cible PBR (planPbr) ; NK_MIROIR_SANS_CULL=1 : sans
		// (contre-epreuve). Les compteurs de la derniere passe sont dits une fois (sortie).
		// MESURE (hall v8, vue H1, sol au diviseur 2) : 0 dessin ecarte sur 43 -- la scene est faite de gros dessins
		// fusionnes, que leur etendue reflechie garde toujours dans le cone ; le temps de la passe ne bouge pas (17,03
		// contre 16,92 ms sans). Garde pour les lots instancies (aucun culling en miroir avant) et les scenes en petits
		// dessins.
		static NkAABB AABBInMirror(const NkMat4f &miroir, const NkAABB &b) {
			NkAABB r;
			for (uint32 k = 0; k < 8u; ++k) {
				const NkVec3f c{(k & 1u) ? b.max.x : b.min.x, (k & 2u) ? b.max.y : b.min.y,
								(k & 4u) ? b.max.z : b.min.z};
				const NkVec3f m = miroir.TransformPoint(c);
				r.min = {m.x < r.min.x ? m.x : r.min.x, m.y < r.min.y ? m.y : r.min.y, m.z < r.min.z ? m.z : r.min.z};
				r.max = {m.x > r.max.x ? m.x : r.max.x, m.y > r.max.y ? m.y : r.max.y, m.z > r.max.z ? m.z : r.max.z};
			}
			return r;
		}

		static uint32 sMiroirDessins = 0;
		static uint32 sMiroirEcartes = 0;

		static bool MirrorWithoutCull() {
			// par le module d'environnement de Nkentseu, pas par getenv de la bibliotheque C
			// static const bool sSans = getenv("NK_MIROIR_SANS_CULL") != nullptr;
			static const bool sWithout = nkentseu::env::GetEnvVar("NK_MIROIR_SANS_CULL") != nullptr;
			return sWithout;
		}

		void NkRender3D::Shutdown() {
			// -- LE CHIFFRE QUE L'ON CHERCHE, DIT UNE FOIS ----------------------
			// Combien de soumissions, sur toute la vie de ce processus, portaient
			// une etendue JAMAIS RENSEIGNEE -- donc ecartee en silence par le
			// culling. Zero = le piege est dormant dans cette application. Non nul
			// = de la geometrie disparait aujourd'hui sans que personne ne le voie.
			if (sSubmitTotal > 0) {
				logger.Info("[NkRender3D] bilan etendues : {0} non renseignee(s) sur {1} soumission(s)\n",
							(uint32)sUnsetAABBTotal, (uint32)sSubmitTotal);
			}
			if (mSkyboxPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSkyboxPipeline);
				mSkyboxPipeline = {};
			}
			if (mSkyboxMiroirPipeline.IsValid()) { // (14/12/2026, rendu-tr-socle, D4)
				mDevice->DestroyPipeline(mSkyboxMiroirPipeline);
				mSkyboxMiroirPipeline = {};
			}
			if (mGridPipeline.IsValid()) {
				mDevice->DestroyPipeline(mGridPipeline);
				mGridPipeline = {};
			}
			if (mSkinPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSkinPipeline);
				mSkinPipeline = {};
			}
			if (mShadowPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowPipeline);
				mShadowPipeline = {};
			}
			if (mShadowSkinPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowSkinPipeline);
				mShadowSkinPipeline = {};
			}
			if (mPBRBlendPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRBlendPipeline);
				mPBRBlendPipeline = {};
			}
			if (mPBRBlendBackPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRBlendBackPipeline);
				mPBRBlendBackPipeline = {};
			}
			if (mShadowLinearPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowLinearPipeline);
				mShadowLinearPipeline = {};
			}
			if (mShadowAlphaPipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowAlphaPipeline);
				mShadowAlphaPipeline = {};
			}
			if (mShadowInstancePipeline.IsValid()) {
				mDevice->DestroyPipeline(mShadowInstancePipeline);
				mShadowInstancePipeline = {};
			}
			if (mPBRPipeline.IsValid()) {
				mDevice->DestroyPipeline(mPBRPipeline);
				mPBRPipeline = {};
			}
			if (mSsrGeoPipeline.IsValid()) { // la pre-passe des reflets
				mDevice->DestroyPipeline(mSsrGeoPipeline);
				mSsrGeoPipeline = {};
			}
			// Sélection outline silhouette : pipelines + layout/set du sampler masque.
			if (mSelMaskPipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelMaskPipeline);
				mSelMaskPipeline = {};
			}
			if (mSelOutlinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mSelOutlinePipeline);
				mSelOutlinePipeline = {};
			}
			if (mSelTexSet.IsValid()) {
				mDevice->FreeDescriptorSet(mSelTexSet);
				mSelTexSet = {};
			}
			if (mSelTexLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mSelTexLayout);
				mSelTexLayout = {};
			}
			// (07/12/2026) rendu dessine : pipelines + layout/set du masque d'encre.
			if (mMaskDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mMaskDrawPipeline);
				mMaskDrawPipeline = {};
			}
			if (mInkDrawPipeline.IsValid()) {
				mDevice->DestroyPipeline(mInkDrawPipeline);
				mInkDrawPipeline = {};
			}
			if (mDessinTexSet.IsValid()) {
				mDevice->FreeDescriptorSet(mDessinTexSet);
				mDessinTexSet = {};
			}
			if (mDessinTexLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mDessinTexLayout);
				mDessinTexLayout = {};
			}
			// Les shader handles sont detenus par NkShaderLibrary, pas a detruire ici.
			for (auto &s : mGlobalSetRing)
				if (s.IsValid())
					mDevice->FreeDescriptorSet(s);
			for (auto &s : mGlobalSetMirrorRing)
				if (s.IsValid())
					mDevice->FreeDescriptorSet(s);
			// Phase F.B.1 : free le pool object 2D (frame x drawIdx).
			for (auto &perFrame : mObjectSetPool) {
				for (auto &s : perFrame)
					if (s.IsValid())
						mDevice->FreeDescriptorSet(s);
				perFrame.Clear();
			}
			mGlobalSetRing.Clear();
			mGlobalSetMirrorRing.Clear();
			mObjectSetPool.Clear();
			if (mGlobalLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mGlobalLayout);
			}
			if (mObjectLayout.IsValid()) {
				mDevice->DestroyDescriptorSetLayout(mObjectLayout);
			}
			for (auto &b : mUBOCameraRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			for (auto &b : mUBOCameraMirrorRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			for (auto &perFrame : mUBOObjectPool) {
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
				perFrame.Clear();
			}
			for (auto &b : mUBOLightsRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			mUBOCameraRing.Clear();
			mUBOCameraMirrorRing.Clear();
			mUBOObjectPool.Clear();
			mUBOLightsRing.Clear();
			for (auto &b : mUBOBonesRing)
				if (b.IsValid())
					mDevice->DestroyBuffer(b);
			mUBOBonesRing.Clear();
			for (auto &perFrame : mUBOBonesPool)
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
			mUBOBonesPool.Clear();
			for (auto &perFrame : mUBOShadowInstPool) {
				for (auto &b : perFrame)
					if (b.IsValid())
						mDevice->DestroyBuffer(b);
				perFrame.Clear();
			}
			mUBOShadowInstPool.Clear();
			if (mDefaultCubeWhite.IsValid()) {
				mDevice->DestroyTexture(mDefaultCubeWhite);
				mDefaultCubeWhite = {};
			}

			// DEBUG triangle resources
			if (mDebugPipeline.IsValid()) {
				mDevice->DestroyPipeline(mDebugPipeline);
				mDebugPipeline = {};
			}
			if (mDebugVBO.IsValid()) {
				mDevice->DestroyBuffer(mDebugVBO);
				mDebugVBO = {};
			}
			if (mDebugIBO.IsValid()) {
				mDevice->DestroyBuffer(mDebugIBO);
				mDebugIBO = {};
			}
			// Lignes + triangles debug (gizmos/cage/faces éditeur).
			if (mLinePipeline.IsValid()) {
				mDevice->DestroyPipeline(mLinePipeline);
				mLinePipeline = {};
			}
			if (mLinePipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mLinePipelineNoDepth);
				mLinePipelineNoDepth = {};
			}
			for (uint32 s = 0; s < (uint32)mLineVBORing.Size(); s++)
				if (mLineVBORing[s].IsValid())
					mDevice->DestroyBuffer(mLineVBORing[s]);
			mLineVBORing.Clear();
			mLineVBORingCap.Clear();
			if (mTriPipeline.IsValid()) {
				mDevice->DestroyPipeline(mTriPipeline);
				mTriPipeline = {};
			}
			if (mTriPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mTriPipelineNoDepth);
				mTriPipelineNoDepth = {};
			}
			for (uint32 s = 0; s < (uint32)mTriVBORing.Size(); s++)
				if (mTriVBORing[s].IsValid())
					mDevice->DestroyBuffer(mTriVBORing[s]);
			mTriVBORing.Clear();
			mTriVBORingCap.Clear();
			for (uint32 s = 0; s < (uint32)mNgonWireRing.Size(); s++)
				if (mNgonWireRing[s].IsValid())
					mDevice->DestroyBuffer(mNgonWireRing[s]);
			mNgonWireRing.Clear();
			mNgonWireRingCap.Clear();
			mNgonWireDirtyLo.Clear();
			mNgonWireDirtyHi.Clear();
			mNgonWireCPU.Clear();
			mNgonWireN = 0;
			{
				NkVector<NkBufferHandle> *rings[3] = {&mEditLineRing, &mEditTriRing, &mEditPointRing};
				NkVector<uint32> *caps[3] = {&mEditLineRingCap, &mEditTriRingCap, &mEditPointRingCap};
				NkVector<uint8> *dirt[3] = {&mEditLineDirty, &mEditTriDirty, &mEditPointDirty};
				NkVector<float32> *cpus[3] = {&mEditLineCPU, &mEditTriCPU, &mEditPointCPU};
				for (uint32 k = 0; k < 3u; k++) {
					for (uint32 s = 0; s < (uint32)rings[k]->Size(); s++)
						if ((*rings[k])[s].IsValid())
							mDevice->DestroyBuffer((*rings[k])[s]);
					rings[k]->Clear();
					caps[k]->Clear();
					dirt[k]->Clear();
					cpus[k]->Clear();
				}
				mEditLineN = 0;
				mEditTriN = 0;
				mEditPointN = 0;
			}
			if (mEditPointPipeline.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipeline);
				mEditPointPipeline = {};
			}
			if (mEditPointPipelineNoDepth.IsValid()) {
				mDevice->DestroyPipeline(mEditPointPipelineNoDepth);
				mEditPointPipelineNoDepth = {};
			}
			mDebugInited = false;
		}

		// ── Scene ─────────────────────────────────────────────────────────────────
		void NkRender3D::GrowObjectPool(uint32 newCap) {
			if (newCap > kObjectPoolHardMax)
				newCap = kObjectPoolHardMax;
			if (newCap <= mObjectPoolCap || !mDevice)
				return;

			// Alloc les nouveaux buffers + descriptor sets pour CHAQUE frame-in-flight
			// (HORS render pass — appelé depuis ResetFrame). Réplique le pré-bind d'Init :
			// binding1 = ObjectUBO du slot, binding4 = bones ring de la frame (défaut ;
			// réécrit dynamiquement par les draws instanciés/skinnés).
			// (20/11/2026) UN REFUS PLAFONNE LE POOL, IL NE LE CASSE PLUS. Le pool de descripteurs
			// du dorsal est fini (Vulkan : 12 288 jeux, 20 480 tampons d'uniformes) ; 4096 dessins x 3 images en vol x
			// 2 tampons par jeu le depassent. Avant : un jeu refuse restait dans le pool (Vulkan le rendait meme
			// VALIDE, nul dedans) et un dessin l'utilisait : plantage (NKCraft, 4 lampes et plus). Desormais : la
			// capacite retombe au premier indice qui n'a pas pu etre alloue POUR TOUTES les images, le reste est rendu,
			// et la croissance s'arrete (mObjectPoolBloque). Les gardes « pool overflow » des dessins font le reste,
			// comme avant.
			uint32 capOk = newCap;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				const uint32 old = (uint32)mUBOObjectPool[i].Size();
				mUBOObjectPool[i].Resize(newCap);
				mObjectSetPool[i].Resize(newCap);
				for (uint32 d = old; d < newCap; d++) {
					if (d >= capOk) {
						mUBOObjectPool[i][d] = {};
						mObjectSetPool[i][d] = {};
						continue;
					}
					mUBOObjectPool[i][d] = mDevice->CreateBuffer(NkBufferDesc::Uniform(kObjectUBOBytes));
					NkDescSetHandle os = mDevice->AllocateDescriptorSet(mObjectLayout);
					mObjectSetPool[i][d] = os;
					if (!os.IsValid() || !mUBOObjectPool[i][d].IsValid()) {
						capOk = d;
						continue;
					}
					mDevice->BindUniformBuffer(os, 1, mUBOObjectPool[i][d]);
					if (i < mUBOBonesRing.Size() && mUBOBonesRing[i].IsValid())
						mDevice->BindUniformBuffer(os, 4, mUBOBonesRing[i]);
				}
			}
			if (capOk < newCap) {
				// rendre ce qui depasse la capacite commune, dans toutes les images
				for (uint32 i = 0; i < mFramesInFlight; i++) {
					for (uint32 d = capOk; d < (uint32)mObjectSetPool[i].Size(); d++) {
						if (mObjectSetPool[i][d].IsValid())
							mDevice->FreeDescriptorSet(mObjectSetPool[i][d]);
						if (mUBOObjectPool[i][d].IsValid())
							mDevice->DestroyBuffer(mUBOObjectPool[i][d]);
					}
					mUBOObjectPool[i].Resize(capOk);
					mObjectSetPool[i].Resize(capOk);
				}
				mObjectPoolBloque = true;
				logger.Error(
					"[NkRender3D] pool d'objets : allocation refusee (descripteurs du dorsal epuises) : plafonne a {0} "
					"(demande {1}, x{2} images) ; les dessins au-dela sont ecartes (pool overflow)\n",
					capOk, newCap, mFramesInFlight);
				if (capOk > mObjectPoolCap)
					mObjectPoolCap = capOk;
				return;
			}
			logger.Info("[NkRender3D] Object pool grown: {0} -> {1} (x{2} frames)\n", mObjectPoolCap, newCap,
						mFramesInFlight);
			mObjectPoolCap = newCap;
		}

		// (21/12/2026) AGRANDIR AVANT DE MANQUER : la garde de chaque dessin passe par ici. Avant, le pool ne
		// grandissait qu'entre deux images (ResetFrame), d'un facteur deux : une ville de 8 100 cubes perdait des
		// dessins pendant 4 images de suite, des objets clignotaient. Creer un tampon et un jeu de descripteurs est une
		// operation de l'hote : elle est permise pendant une passe, sur tous les dorsaux ; les jeux deja lies ne
		// bougent pas (le pool ne contient que leurs poignees). NK_POOL_OBJETS_AVANT=1 : la croissance d'avant (la
		// contre-epreuve).
		bool NkRender3D::AvailableObjects(uint32 howMany) {
			const uint32 needed = mObjectDrawIdx + howMany;
			if (needed <= mObjectPoolCap)
				return true;
			static const bool sBefore = env::GetEnvVar("NK_POOL_OBJETS_AVANT") != nullptr;
			if (!sBefore && !mObjectPoolBloque && needed <= kObjectPoolHardMax) {
				uint32 cap = mObjectPoolCap;
				while (cap < needed)
					cap *= 2u;
				GrowObjectPool(cap);
				if (needed <= mObjectPoolCap)
					return true;
			}
			++mRefusedObjects;
			return false;
		}

		void NkRender3D::ResetFrame() {
			// Appelee une seule fois par frame depuis NkRendererImpl::BeginFrame.
			// Reset l'index du pool d'UBO objets pour la nouvelle frame.
			// Doit NE PAS etre fait dans BeginScene : si la frame a deux passes
			// (ex: passe miroir + passe principale), reset entre les deux ecrase
			// les UBOs de la 1ere passe au moment du Execute() differe (backend GL).
			// Croissance dynamique du pool object-UBO : si la frame précédente a
			// atteint (donc frôlé/dépassé) la capacité, on double AVANT la nouvelle
			// frame (ici = hors render pass). mObjectDrawIdx est plafonné à mObjectPoolCap
			// par les guards → « == cap » signale un besoin non satisfait. Converge en
			// quelques frames ; les guards évitent tout crash entre-temps.
			if (mObjectDrawIdx >= mObjectPoolCap && mObjectPoolCap < kObjectPoolHardMax && !mObjectPoolBloque) {
				GrowObjectPool(mObjectPoolCap * 2);
			}
			mObjectDrawIdx = 0;
			mShadowSlots[0] = mShadowSlots[1] = kShadowNoSlots; // les blocs des projeteurs : a reecrire
			mShadowInstIdx = 0; // pool d'instances shadow : reset pour la nouvelle frame

			// -- LE CHIFFRE NE DOIT PAS DEPENDRE D'UNE FERMETURE PROPRE ---------
			// La ligne de `Shutdown` ne s'ecrit que si l'application se ferme
			// normalement. Or on mesure justement des applications qu'on arrete a
			// la main, et une mesure qui disparait quand on tue le processus n'est
			// pas une mesure. On la repete donc periodiquement.
			static uint64 sImages = 0;
			if ((++sImages % 60ull) == 0ull && sSubmitTotal > 0) {
				logger.Info("[NkRender3D] bilan etendues : {0} non renseignee(s) sur {1} soumission(s) "
							"(image {2})\n",
							(uint32)sUnsetAABBTotal, (uint32)sSubmitTotal, (uint32)sImages);
			}
		}

		void NkRender3D::BeginScene(const NkSceneContext &ctx) {
			mCtx = ctx;
			// (22/12/2026) LE BUDGET D'OMBRES (NkLightLaw.h, NkLumieresBudgetOmbres) : les N lumières qui
			// comptent le plus pour la vue gardent leur carte, ici, avant que l'atlas et le tampon des lumières ne la
			// lisent. NK_OMBRES_BUDGET=<n> (defaut 4 : le soleil et trois lampes) ; 32 : sans budget (l'avant).
			{
				static int32 sBudget = -1;
				static uint32 sPriveesDites = 0xFFFFFFFFu;
				if (sBudget < 0) {
					const char *v = env::GetEnvVar("NK_OMBRES_BUDGET");
					sBudget = 4;
					if (v && v[0] >= '0' && v[0] <= '9') {
						sBudget = 0;
						for (const char *c = v; *c >= '0' && *c <= '9' && sBudget < 1000; ++c)
							sBudget = sBudget * 10 + (*c - '0');
					}
				}
				const uint32 privees =
					NkLumieresBudgetOmbres(mCtx.lights, mCtx.camera.GetData().position, (uint32)sBudget);
				if (privees != sPriveesDites) { // au journal quand le nombre change, pas a chaque image
					sPriveesDites = privees;
					logger.Info("[ombres] budget {0} : {1} lumiere(s) sans carte sur {2}\n", sBudget, privees,
								(uint32)mCtx.lights.Size());
				}
			}
			mInScene = true;
			// TAA : une phase de jitter par FRAME (ici, pas dans UploadUBOs qui peut
			// etre appele plusieurs fois — passe miroir — et jitterait alors chaque
			// passe differemment, ce qui casserait la coherence de la profondeur).
			if (mTAAJitter)
				mTAAJitterIdx++;
			// ── LA VUE-PROJECTION DE L'IMAGE PRECEDENTE, POUR LES VECTEURS DE
			// MOUVEMENT (17/09/2026). Elle est archivee ICI, au meme endroit et
			// pour la meme raison que la phase de jitter : UNE FOIS PAR IMAGE.
			// La poser dans `UploadUBOs` serait faux -- celui-la peut s'executer
			// plusieurs fois dans la meme image (passe miroir), et la « precedente »
			// deviendrait alors la passe d'a cote, pas l'image d'avant.
			// ⚠️ C'est la version DE-JITTREE qui est archivee : un vecteur de
			// mouvement decrit le deplacement de la GEOMETRIE, pas celui de la
			// grille d'echantillonnage.
			mPrevRenderViewProjNoJitter = mRenderViewProjNoJitter;
			mHasPrevRenderViewProj = mFrameCountSeen > 0;
			mFrameCountSeen++;
			mOpaque.Clear();
			mTransparent.Clear();
			mShadowCasters.Clear();
			mInstanced.Clear();
			mSkinned.Clear();
			mSelection.Clear();					   // file de sélection (outline silhouette) : re-soumise par frame
			mSelectionActive.Clear();			   // marqueur d'objet actif, parallèle à mSelection
			mCullStats = NkCullStats{};			   // stats de culling : nouvelles soumissions
			mShadowStamp = 1469598103934665603ull; // FNV-1a : nouvelle empreinte
			mDrawingRadiusPx = 0.f;				   // largeurs d'encre : celles des soumissions de l'image
			mDrawingInnerPx = 0.f;
			// mObjectDrawIdx N'EST PAS reset ici — voir ResetFrame() ci-dessus.
		}

		// ── RENDU DESSINE (07/12/2026) ──────────────────────────
		void NkRender3D::RecordInk(const NkDrawCall3D &dc) {
			if (!mMat || !dc.material.IsValid())
				return;
			NkMaterialInstance *mi = mMat->GetInstance(dc.material);
			const float32 w = mi ? mMat->InstanceInkPx(mi) : 0.f;
			if (w <= 0.f)
				return;
			if (w > mDrawingRadiusPx)
				mDrawingRadiusPx = w;
			const float32 wi = mi->GetToon().dessin.w;
			if (wi > mDrawingInnerPx)
				mDrawingInnerPx = wi;
			if (!mDrawingActive) {
				mDrawingActive = true;
				mDessinGraphDirty = true;
				logger.Info("[NkRender3D] rendu dessine : encre demandee, passes DessinMasque + DessinEncre "
							"ajoutees a la prochaine image\n");
			}
		}

		// ── Submit ────────────────────────────────────────────────────────────────
		void NkRender3D::Submit(const NkDrawCall3D &dc) {
			if (!dc.visible)
				return;

			NkVec3f camPos = mCtx.camera.GetPosition();
			NkVec3f center = dc.aabb.Center();
			float32 dx = center.x - camPos.x, dy = center.y - camPos.y, dz = center.z - camPos.z;
			float32 depth = dx * dx + dy * dy + dz * dz;

			// Caster d'ombre : collecte AVANT le culling camera. Un objet hors
			// champ camera peut projeter une ombre dans la zone visible ; il
			// doit donc entrer dans la passe shadow meme s'il est cull du rendu
			// principal. (Cause racine "objets sans ombre" : avant, le culling
			// camera retirait le caster de mOpaque, et la passe shadow iterait
			// sur mOpaque.)
			if (dc.castShadow) {
				mShadowCasters.PushBack({dc, depth});
				// EMPREINTE DE LA GEOMETRIE OMBRANTE. Le cache NkVSM ne surveillait
				// que la LUMIERE : un objet deplace laissait donc son ombre figee a
				// son ancienne place (ombre "detachee" constatee par Rihen). On
				// resume ici, au seul endroit ou passent tous les casters, la pose
				// et l'identite de chacun ; le VSM invalide son cache des que ce
				// resume change.
				for (int32 k = 0; k < 16; ++k) {
					uint32 bits = 0;
					std::memcpy(&bits, &dc.transform.data[k], sizeof(bits));
					mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
				}
				mShadowStamp = (mShadowStamp ^ dc.mesh.id) * 1099511628211ull;
			}

			// Culling camera : uniquement pour le rendu visible (mOpaque).
			mCullStats.opaqueSubmitted++;
			sSubmitTotal++;
			// -- MESURE (26/09/2026) : L'ETENDUE A-T-ELLE ETE RENSEIGNEE ? -------
			// `NkAABB` naît inversee et ce culling l'ecarte : un appelant qui
			// oublie `dc.aabb` perd sa geometrie SANS UN MOT. On compte ici, sans
			// rien changer au comportement, pour savoir combien d'objets
			// disparaissent aujourd'hui dans les vraies applications. Le chiffre
			// decide du correctif, pas l'inverse.
			if (AABBNonRenseignee(dc.aabb)) {
				mCullStats.aabbNonRenseignee++;
				sUnsetAABBTotal++;
				// -- ECHOUER OUVERT ET BAVARD, PLUTOT QUE FERME ET MUET ---------
				// Une etendue restee inversee veut dire « PERSONNE N'A RENSEIGNE
				// l'etendue », pas « il n'y a rien ». Le culling en tirait
				// « invisible » -- la plus destructrice des deux lectures, et sans
				// un mot. Un objet qui apparait par erreur se voit et se corrige ;
				// un objet qui disparait en silence coute une soiree : il en a
				// coute une, le 25/09, sur `nkdemodepliageuv`.
				//
				// MESURE AVANT CHANGEMENT (26/09/2026) : 0 soumission concernee sur
				// 7 797 dans NKCraft, 0 sur 2 999 dans NkAnimaEditor. Le piege
				// etait donc REEL MAIS DORMANT -- ce garde-fou ne change aucune
				// image d'aujourd'hui, il protege les 110 fichiers qui appellent
				// `Submit` et ceux qui viendront.
				//
				// `NK_AABB_VIDE_CULL=1` retablit l'ancien comportement : sans ce
				// retour en arriere, aucun banc ne pourrait faire rougir la regle.
				static bool sReported = false;
				static const bool sCullEmpty = (std::getenv("NK_AABB_VIDE_CULL") != nullptr);
				if (!sReported) {
					sReported = true;
					logger.Warn("[NkRender3D] AABB NON RENSEIGNEE sur une soumission (mesh id={0}) : "
								"l'etendue est restee inversee. Elle est traitee comme VISIBLE. "
								"Remplissez `NkDrawCall3D::aabb` en MONDE -- sinon le culling ne "
								"peut pas faire son travail.\n",
								dc.mesh.id);
				}
				if (!sCullEmpty) {
					if (dc.alpha < 0.999f)
						mTransparent.PushBack({dc, depth});
					else {
						mOpaque.PushBack({dc, depth});
						RecordInk(dc); //
					}
					return;
				}
			}
			if (!mCtx.camera.IsAABBVisible(dc.aabb)) {
				mCullStats.opaqueCulled++;
				return;
			}
			// TRANSPARENT (alpha < 1) : file dediee, triee arriere->avant et
			// fusionnee apres les opaques — l'opacite du panneau devient
			// reelle (11 aout, demande de Rihen).
			// L'OPACITE SEULE DECIDE. Router aussi les familles transparentes
			// (le Verre) quelle que soit leur opacite etait une erreur : depuis
			// que l'opacite est un PLANCHER (a = op + (1-op) x Fresnel), un
			// verre a 1 est REELLEMENT opaque. Or la file transparente n'ecrit
			// pas la profondeur — l'objet ne s'inscrivait donc pas dans le
			// tampon, et les axes du plan se voyaient AU TRAVERS d'un cube
			// pourtant plein (Rihen, 12 aout). Rendu en file opaque, il ecrit
			// sa profondeur, occulte ce qui passe derriere, et garde son propre
			// shader (FlushOpaque binde le pipeline du materiau).
			if (dc.alpha < 0.999f) {
				mTransparent.PushBack({dc, depth});
				return;
			}
			mOpaque.PushBack({dc, depth});
			RecordInk(dc); //
		}

		void NkRender3D::SubmitMany(const NkDrawCall3D *dcs, uint32 count) {
			for (uint32 i = 0; i < count; i++)
				Submit(dcs[i]);
		}

		void NkRender3D::SubmitInstanced(const NkDrawCallInstanced &dc) {
			mInstanced.PushBack(dc);
		}

		NkAABB NkRender3D::GetShadowCasterBounds() const {
			NkAABB b; // min = +inf, max = -inf (cf. NkRendererTypes.h)
			for (const auto &sdc : mShadowCasters)
				b.Merge(sdc.dc.aabb);
			for (const auto &idc : mInstanced)
				b.Merge(idc.aabb);
			// (08/10/2026) Les maillages a squelette qui projettent : sans eux, la
			// cascade ajustee aux casters ne couvrait pas un personnage seul. Une
			// boite non renseignee (inversee) n'est pas fusionnee.
			for (const auto &sdc : mSkinned) {
				if (SkinnedCastsShadow(sdc) && sdc.aabb.min.x <= sdc.aabb.max.x)
					b.Merge(sdc.aabb);
			}
			// Aucun caster -> AABB "inverse" (min>max) ; retourne un cube unite.
			if (b.min.x > b.max.x) {
				b.min = {-1.f, -1.f, -1.f};
				b.max = {1.f, 1.f, 1.f};
			}
			return b;
		}

		// (08/10/2026) L'EMPREINTE D'UN MAILLAGE A SQUELETTE QUI PROJETTE : sa pose,
		// son identite ET ses os -- un personnage bouge sans que sa matrice change.
		// Meme resume FNV-1a que Submit ; le cache des cartes d'ombre s'invalide
		// des que le personnage s'anime.
		void NkRender3D::StampSkinnedCaster(const NkDrawCallSkinned &dc) {
			if (!SkinnedCastsShadow(dc))
				return;
			for (int32 k = 0; k < 16; ++k) {
				uint32 bits = 0;
				std::memcpy(&bits, &dc.transform.data[k], sizeof(bits));
				mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
			}
			mShadowStamp = (mShadowStamp ^ dc.mesh.id) * 1099511628211ull;
			for (usize b = 0; b < dc.boneMatrices.Size(); ++b) {
				for (int32 k = 0; k < 16; ++k) {
					uint32 bits = 0;
					std::memcpy(&bits, &dc.boneMatrices[b].data[k], sizeof(bits));
					mShadowStamp = (mShadowStamp ^ (uint64)bits) * 1099511628211ull;
				}
			}
		}

		void NkRender3D::SubmitSkinned(const NkDrawCallSkinned &dc) {
			mSkinned.PushBack(dc);
			StampSkinnedCaster(dc);
		}

		void NkRender3D::SubmitSkinnedTinted(const NkDrawCallSkinned &dc, NkVec3f tint, float32 alpha) {
			NkDrawCallSkinned copy = dc;
			copy.tint = tint;
			copy.alpha = alpha;
			mSkinned.PushBack(copy);
			StampSkinnedCaster(copy);
		}

		// ── Sort ──────────────────────────────────────────────────────────────────
		// (sim-cabine, 12/11/2026) Le tri par INSERTION qui vivait ici recopiait des
		// SortedDC entiers (~400 octets, un NkVector) a chaque decalage : O(n2)
		// recopies lourdes (~2,5 ms par image dans le demonstrateur CAMRAIL, des
		// pieces proches soumises apres ~430 dessins). Il est GARDE, a l'identique
		// mais sur des indices, dans NkDepthSort.h (NkReferenceInsertionSort) :
		// c'est la reference des bancs et le repli si une profondeur est NaN.
		// Desormais : tri STABLE de CLES (profondeur rendue entiere) et d'indices,
		// en base 256, puis une seule permutation des dessins, par deplacements.
		// L'ordre final est EXACTEMENT celui de l'insertion (egalites departagees
		// par l'ordre d'arrivee). Ancien corps, pour memoire :
		//   for (i = 1; i < n; i++) { key = mOpaque[i]; j = i - 1;
		//     while (j >= 0 && mOpaque[j].depth > key.depth) { mOpaque[j+1] = mOpaque[j]; j--; }
		//     mOpaque[j+1] = key; }   (transparents : meme chose avec < , arriere -> avant)
		namespace {
			/// NK_TRI_EMPREINTE=<prefixe> : ecrit UNE fois, pour chaque file d'au moins
			/// 100 dessins, les profondeurs d'arrivee et l'ordre rendu (<prefixe>_<file>.txt).
			/// Le banc d'empreinte (demonstrateur, BancTri) le relit et le compare a
			/// l'ancien tri.
			void WriteFootprint(const char *file, const float32 *prof, const uint32 *order, uint32 n, uint32 size) {
				static bool sAlreadyOpaque = false, sAlreadyTransparent = false;
				bool &already = (file[0] == 'o') ? sAlreadyOpaque : sAlreadyTransparent;
				const char *prefix = nkentseu::env::GetEnvVar("NK_TRI_EMPREINTE");
				if (already || prefix == nullptr || prefix[0] == '\0' || n < 100u) {
					return;
				}
				already = true;
				NkVector<char> text;
				text.Resize((usize)n * 40u + 64u);
				usize pos = 0;
				auto write = [&](const char *fmt, float64 a, uint32 b) {
					const int l = NkSnprintf(text.Data() + pos, text.Size() - pos, fmt, a, b);
					pos += l > 0 ? (usize)l : 0u;
				};
				write("%.0f %u\n", (float64)n, size); // n, et la taille d'un dessin trie (octets)
				for (uint32 i = 0; i < n; ++i) {
					write("%.9g %u\n", (float64)prof[i], order[i]);
				}
				char path[512];
				NkSnprintf(path, sizeof(path), "%s_%s.txt", prefix, file);
				(void)NkFile::WriteAllText(path, text.Data());
			}

			void FingerprintCallback(const float32 *prof, const uint32 *order, uint32 n, void *datum) {
				const uint32 *info = static_cast<const uint32 *>(datum); // {taille, opaque ? 1 : 0}
				WriteFootprint(info[1] ? "opaques" : "transparents", prof, order, n, info[0]);
			}

			/// Trie une file de dessins par profondeur, croissante (opaques) ou
			/// decroissante (transparents) : NkSortByDepth (NkDepthSort.h),
			/// la meme fonction que mesure le banc du tri.
			template <typename T> void TrierFile(NkVector<T> &l, bool descending) {
				NkVector<float32> prof;
				NkVector<uint32> buffer;
				uint32 info[2] = {(uint32)sizeof(T), descending ? 0u : 1u};
				(void)NkSortByDepth(l.Data(), (uint32)l.Size(), descending, prof, buffer, &FingerprintCallback, info);
			}
		} // namespace

		void NkRender3D::SortDrawCalls() {
			TrierFile(mOpaque, false);
			// Transparents : ARRIERE -> AVANT (l'inverse des opaques) — la
			// fusion alpha n'est correcte que dans cet ordre.
			TrierFile(mTransparent, true);
		}

		// ── Flush ────────────────────────────────────────────────────────────────
		// =====================================================================
		// DEFERRED v1 — G-buffer fill + lighting fullscreen + reste forward.
		// Sequence par frame (RebuildRenderGraph, branche cfg.deferred) :
		//   DeferredGeom -> DeferredLight -> ForwardRest.
		// =====================================================================
		void NkRender3D::FlushDeferredGeometry(NkICommandBuffer *cmd) {
			if (!mInScene || !cmd)
				return;
			if (mDevice && mFramesInFlight > 0)
				mFrameSlot = mDevice->GetFrameIndex() % mFramesInFlight;
			SortDrawCalls();
			UploadUBOs(cmd);

			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DeferredGeom");
			if (!EnsureDeferredGeomPipeline(rp))
				return;

			cmd->BindGraphicsPipeline(mDeferredGeomPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			// Meme ObjBlock 224B que FlushOpaque/RenderShadowPass (linker GL).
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

			static_assert(sizeof(ObjBlock) == 240, "ObjBlock std140 deferred");

			const bool poolFrameValid = (mFrameSlot < mUBOObjectPool.Size()) && (mFrameSlot < mObjectSetPool.Size());
			if (!poolFrameValid)
				return;

			for (auto &sdc : mOpaque) {
				auto &dc = sdc.dc;
				// PAS de re-cull ici : mOpaque est DEJA culle au Submit. Un double
				// cull avec l'etat camera du moment faisait DISPARAITRE des objets
				// valides selon l'angle de vue (bug panneau, constate DX11).
				if (!AvailableObjects(1u)) {
					logger.Errorf("[NkRender3D] ObjectUBO pool overflow (deferred)\n");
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

				ObjBlock ob{};
				ob.model = dc.transform;
				ob.normalMatrix = dc.transform.Inverse().Transpose();
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, 1.f};
				ob.metallic = dc.metallic;
				ob.roughness = dc.roughness;
				ob.aoStrength = dc.aoStrength;
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				// MOUILLAGE : le drawcall parle en mouillage/porosite/pellicule ;
				// le bloc uniforme ne transporte que les DEUX produits dont la
				// formule depend. Le pincement est ici, une seule fois, du cote
				// ou l'on peut le prouver -- pas dans le nuanceur.
				{
					const float32 w = NkClamp(dc.wetness, 0.f, 1.f);
					ob.wetParams = NkVec4f{w * NkClamp(dc.wetPorosity, 0.f, 1.f), w * NkClamp(dc.waterLayer, 0.f, 1.f),
										   // (09/11/2026) le micro-relief tuile : .z repetitions par unite
										   // d'UV, .w force (0 = rien, le rendu d'avant au pixel pres)
										   dc.detailTiling > 0.f ? dc.detailTiling : 0.f,
										   dc.detailStrength > 0.f ? dc.detailStrength : 0.f};
				}
				ob.emissiveStrength = 0.f;				 // emissive via materiau (v1)
				ob.normalStrength = matInst ? 1.f : 0.f; // normal map si materiau
				// Meme alimentation que le chemin forward : les deux chemins doivent
				// montrer la meme matiere.
				ob.clearcoat = dc.clearcoat;
				ob.clearcoatRough = dc.clearcoatRough;
				ob.subsurface = dc.subsurface;
				ob.subsurfaceColor = NkVec4f{dc.subsurfaceColor.x, dc.subsurfaceColor.y, dc.subsurfaceColor.z, 1.f};
				ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (matInst && matInst->GetDescSet().IsValid()) {
					// Upload UBO/textures de l'instance si dirty : on ne passe PAS
					// par BindInstance (pipeline unique G-buffer) — sans ca les
					// textures ne sont jamais ecrites (albedo blanc, bug panneau).
					mMat->UpdateInstanceDescriptors(matInst);
					cmd->BindDescriptorSet(matInst->GetDescSet(), 2);
				}
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				mObjectDrawIdx++;
			}
			// mInScene reste VRAI : FlushForwardRest termine la frame.
		}

		void NkRender3D::RenderDeferredLighting(NkICommandBuffer *cmd, ::nkentseu::NkTextureHandle texA,
												::nkentseu::NkTextureHandle texN, ::nkentseu::NkTextureHandle texE,
												::nkentseu::NkTextureHandle texD) {
			if (!cmd)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("DeferredLight");
			if (!EnsureDeferredLightPipeline(rp))
				return;

			// Ecrit les 4 textures du G-buffer dans le set (refait chaque frame,
			// pattern mToneSet du post-process).
			if (mGBufSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mGBufSet, 0, texA, samp);
				mDevice->BindTextureSampler(mGBufSet, 1, texN, samp);
				mDevice->BindTextureSampler(mGBufSet, 2, texE, samp);
				mDevice->BindTextureSampler(mGBufSet, 3, texD, samp);
			}

			cmd->BindGraphicsPipeline(mDeferredLightPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			if (mGBufSet.IsValid())
				cmd->BindDescriptorSet(mGBufSet, 1);

			struct PC {
					float32 invResW, invResH, yFlipUV, _pad;
			} pc;

			// Conventions PAR BACKEND (validees capture) :
			//   GL : sample sans flip, NDC Y = -(uv*2-1) (VS 3D negate + flip codegen)
			//   VK : sample sans flip, NDC Y = +(uv*2-1) (pas de negate VS en SPIRV)
			//   DX : sample FLIPPE,   NDC Y = -(uv*2-1) (VS HLSL negate Y)
			const NkGraphicsApi dApi = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			// Metal = Vulkan : memes shaders (meme SPIR-V), memes conventions
			// (viewport reproduit par NkMetalCommandBuffer, 2026-09-30).
			const bool dIsVK =
				(dApi == NkGraphicsApi::NK_GraphicsApi_Vulkan || dApi == NkGraphicsApi::NK_GraphicsApi_Metal);
			const bool dIsDX =
				(dApi == NkGraphicsApi::NK_GraphicsApi_DX11) || (dApi == NkGraphicsApi::NK_GraphicsApi_DX12);
			// VK valide capture : memes conventions que DX (sample flippe +
			// ndcY negatif) — l'essai sample direct donnait l'image inversee.
			// ndcYSign PAR BACKEND (consomme par le shader, pc.invResolution.x) :
			// le VS flippe vUV sur DX pour echantillonner le G-buffer -> le signe
			// NDC s'inverse pour retrouver la position ECRAN. -1 fixe donnait un
			// worldPos MIROITE sur DX -> rayons parasites du spot cookie.
			// pc.invResW = dIsDX ? 1.f : -1.f; // = ndcYSign
			// (23/12/2026) ndcYSign = -1 SOUS DX AUSSI, comme la SSAO (s33b) et le TAA (s34b) de
			// NkPostProcessStack.cpp. Le +1 de DX (23/07, commit 62ff26aac) etait JUSTE a sa date : le generateur HLSL
			// niait alors Y dans les nuanceurs de sommets 3D a attributs (le G-buffer DX etait stocke origine en BAS),
			// et jamais dans ce nuanceur plein ecran. La negation est retiree depuis le 07/09 (NkSLCodeGenHLSL.cpp,
			// « LA NEGATION EST RETIREE ») : le G-buffer DX est stocke origine en HAUT, comme sous Vulkan, et +1
			// reconstruit le MIROIR du monde (reflechi par le plan horizontal de la camera). L'image reste a l'endroit
			// (l'echantillonnage du G-buffer ne depend pas de la negation) : seules les POSITIONS sont fausses, donc
			// les lampes ponctuelles et les projecteurs, les ombres, le speculaire. Calcul hors moteur :
			// outils/simuler_35.py (avant le 07/09 : +1 exact, la mesure du 23/07 ; apres : +1 erreur moyenne 2,14 m,
			// -1 exact). Les conventions ecrites plus haut (« VS HLSL negate Y ») et le commentaire du nuanceur
			// (deferredlight.frag.nksl, « +1 sur DX ») sont PERIMES de la meme facon. Vulkan, Metal et OpenGL : -1,
			// inchanges. NK_DEFLIGHT_NDCY : le signe impose (mesure, contre-epreuve ; NK_DEFLIGHT_NDCY=1 rend
			// l'ancien DX). Absente ou illisible : -1.
			(void)dIsDX;
			static float32 sSigneImpose = 0.f;
			static bool sSigneLu = false;
			if (!sSigneLu) {
				sSigneLu = true;
				float32 s = 0.f;
				if (NkReadSignedReal(env::GetEnvVar("NK_DEFLIGHT_NDCY"), s) && s != 0.f)
					sSigneImpose = s;
			}
			pc.invResW = (sSigneImpose != 0.f) ? sSigneImpose : -1.f; // = ndcYSign
			pc.invResH = 0.f;
			pc.yFlipUV = (dIsDX || dIsVK) ? -1.f : 1.f;
			static int sDbg = -1;
			if (sDbg < 0) {
				const char *v = getenv("NK_DEFLIGHT_DEBUG");
				sDbg = (v && v[0]) ? atoi(v) : 0;
			}
			pc._pad = (float32)sDbg; // 1=N, 2=worldPos, 3=albedo (diag)
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkRender3D::FlushForwardRest(NkICommandBuffer *cmd) {
			if (!mInScene || !cmd)
				return;
			NkRenderPassHandle currentRP{};
			if (mGraph)
				currentRP = mGraph->GetPassRenderPass("ForwardRest");

			if (!mSkinned.Empty())
				EnsureSkinPipeline(currentRP);
			if (mDrawSkybox) {
				EnsureSkyboxPipeline(currentRP);
				DrawSkybox(cmd);
			}
			if (mMat)
				mMat->UpdateRenderPass(currentRP);
			if (mPBRPipeline.IsValid())
				cmd->BindGraphicsPipeline(mPBRPipeline);
			NkDescSetHandle gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);
			FlushInstanced(cmd);
			FlushSkinned(cmd);
			if (mDrawGrid) {
				EnsureGridPipeline(currentRP);
				DrawGrid(cmd);
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
			}
			FlushTransparent(cmd);
			// Overlays : emis ICI seulement si l'ancien chemin est demande. Par defaut
			// ils partent dans la passe Overlay3D, apres le post-process, pour ne pas
			// etre bloomes (cf. SetOverlayAfterPost).
			if (!mPendingMirrorActive && !mOverlayAfterPost)
				FlushDebug(cmd, currentRP, gs);
			mInScene = false;
		}

		// Emet les overlays 3D dans la passe dediee. Le RP est celui d'« Overlay3D » :
		// les pipelines d'overlay sont caches PAR RENDER PASS, il faut donc les creer
		// pour cette passe — c'est ce que font les Ensure*Pipeline appelees par
		// FlushDebug. Sur OpenGL le RP vaut {} et le backend l'ignore, comme ailleurs.
		// =====================================================================
		// VECTEURS DE MOUVEMENT PAR PIXEL (17/09/2026)
		// =====================================================================
		// Voir la declaration dans le .h pour le POURQUOI d'une passe dediee.
		// Ici, trois choses meritent d'etre lues avant de modifier quoi que ce soit.
		//
		// 1. LE PIPELINE EST PARESSEUX, comme celui du PBR et celui du TAA, et pour
		//    la meme raison : Vulkan et DX12 exigent qu'un pipeline soit compatible
		//    avec le render pass de sa cible, et ce render pass n'existe qu'au
		//    PREMIER Execute de la passe -- donc apres Init.
		//
		// 2. RIEN N'EST DESSINE A LA PREMIERE IMAGE. `mHasPrevRenderViewProj` est
		//    faux tant qu'aucune image -1 n'existe. Dessiner quand meme donnerait
		//    un vecteur calcule contre une matrice identite : un deplacement
		//    gigantesque et faux sur tout l'ecran, que le consommateur avalerait
		//    sans aucun moyen de le detecter. La cible reste alors a sa valeur
		//    d'effacement, qui est zero -- c'est-a-dire « rien n'a bouge », le seul
		//    mensonge sur : il est conservateur.
		//
		// 3. LES DEUX MATRICES SONT DE-JITTREES. Un vecteur de mouvement decrit le
		//    deplacement de la GEOMETRIE, pas celui de la grille d'echantillonnage.
		//    Y laisser le jitter ajouterait a chaque vecteur l'ecart entre deux
		//    phases de Halton -- exactement le defaut qui empechait l'accumulation
		//    du TAA de converger, mesure le 17/09 (rapport 0,915 au lieu de 0,126).
		void NkRender3D::FlushMotionVectors(NkICommandBuffer *cmd, NkRenderPassHandle rp, bool foliageMask) {
			if (!cmd || !mDevice || !mMesh)
				return;
			if (!mHasPrevRenderViewProj)
				return; // pas d'image -1 : voir le point 2 ci-dessus

			// (02/12/2026) LE MASQUE DU FEUILLAGE (foliageMask, voir l'en-tete) : deux nuanceurs de
			// plus, MotionMasque (.b = 0) et MotionFeuillage (.b = 1), sur la cible RGBA16F ; les memes matrices, le
			// meme test de profondeur, les memes dessins, le meme vecteur. Sans lui : le chemin d'avant, intact. Un
			// echec (nuanceur ou pipeline) laisse la cible effacee, « rien n'a bouge » (le repli honnete de cette
			// passe).
			if (foliageMask) {
				if (!mMotionMaskTried && mShaderLib) {
					mMotionMaskTried = true;
					const char *names[2] = {"MotionMasque", "MotionFeuillage"};
					for (int32 k = 0; k < 2; ++k) {
						auto prog = mShaderLib->LoadOrCompileVF(names[k], "", "");
						if (prog.IsValid())
							mMotionMaskShader[k] = mShaderLib->GetRHIHandle(prog);
					}
					logger.Info("[NkRender3D] masque du feuillage : nuanceurs valid={0} {1}\n",
								mMotionMaskShader[0].IsValid() ? 1 : 0, mMotionMaskShader[1].IsValid() ? 1 : 0);
				}
				for (int32 k = 0; k < 2; ++k) {
					if (mMotionMaskPipeline[k].IsValid() || !mMotionMaskShader[k].IsValid())
						continue;
					// le pipeline de Motion (voir plus bas, chaque reglage y est justifie), avec le nuanceur du masque
					NkGraphicsPipelineDesc pd;
					pd.shader = mMotionMaskShader[k];
					pd.depthStencil = NkDepthStencilDesc::ReadOnly();
					pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
					pd.rasterizer = NkRasterizerDesc::NoCull();
					pd.blend = NkBlendDesc::Opaque();
					pd.debugName = k ? "MotionFeuillage" : "MotionMasque";
					pd.renderPass = rp;
					pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
					pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
						.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
					mMotionMaskPipeline[k] = mDevice->CreateGraphicsPipeline(pd);
					logger.Info("[NkRender3D] masque du feuillage : pipeline {0} valid={1}\n", k,
								mMotionMaskPipeline[k].IsValid() ? 1 : 0);
				}
				if (!mMotionMaskPipeline[0].IsValid() || !mMotionMaskPipeline[1].IsValid())
					return;
			}

			// sans le masque seulement : le nuanceur et le pipeline de Motion (les lignes d'avant, sous ce
			// drapeau) if (!mMotionShader.IsValid() && mShaderLib) { //
			if (!foliageMask && !mMotionShader.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("Motion", "", "");
				if (prog.IsValid())
					mMotionShader = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkRender3D] Motion shader compile: valid={0}\n", mMotionShader.IsValid() ? 1 : 0);
			}
			// if (!mMotionShader.IsValid()) //
			if (!foliageMask && !mMotionShader.IsValid())
				return;

			// if (!mMotionPipeline.IsValid()) { //
			if (!foliageMask && !mMotionPipeline.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mMotionShader;
				// Profondeur LUE mais pas ECRITE : la passe s'appuie sur le tampon de
				// profondeur deja rempli par Geometry, donc seuls les pixels
				// reellement visibles ecrivent leur vecteur. Sans ce test, une face
				// arriere ecraserait le vecteur de la face avant.
				// `ReadOnly()` dit exactement l'intention et existe deja : test actif,
				// ecriture coupee. La reecrire a la main serait dupliquer une regle.
				pd.depthStencil = NkDepthStencilDesc::ReadOnly();
				// LESS_EQUAL et non LESS : cette passe REDESSINE la meme geometrie
				// avec les MEMES matrices que `Geometry`, donc chaque pixel retombe
				// EXACTEMENT sur la profondeur deja ecrite. Avec un LESS strict, le
				// test echouerait partout et la cible resterait vide -- un zero
				// parfaitement silencieux, et indiscernable de « rien ne bouge ».
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				// (18/11/2026) SOUS OPENGL CE TEST MARCHE, MAIS LA PASSE ETAIT RETOURNEE. On avait
				// ecrit ici (le 18/11, -4) « sous OpenGL ce test ne fait rien » : la cible etait identique avec
				// LESS_EQUAL et avec ALWAYS. Sonde de l'etat GL reel (retiree) : FBO avec la profondeur de Geometry,
				// test actif, LEQUAL, plage 0..1, profondeur remplie. La vraie cause : motion.vert.nksl n'a que des
				// constantes poussees, et le generateur GLSL ne retourne pas (gl_Position.y = -gl_Position.y) un tel
				// nuanceur (heuristique « 2D pur ») : la passe etait rasterisee A L'ENVERS de Geometry, la boite se
				// comparait au ciel (LESS : 15 103 pixels, EQUAL : 0), puis le sol, compare lui aussi au ciel, ecrasait
				// ses vecteurs. D'ou le fantome GL (C7 11,3 %). Correctif : le pragma « @gl-flip-y » dans
				// motion.vert.nksl. NK_MOTION_GL_FLIP=0 : la contre-epreuve, plus bas.
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "MotionVectors";
				pd.renderPass = rp;
				// 128 octets : deux mat4 deja composees cote CPU. Exactement la
				// garantie Vulkan, exactement les root constants DX12 (32 DWORDs).
				// Trois matrices separees en feraient 192 et ne passeraient pas.
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0);
				mMotionPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] Motion pipeline create: valid={0}\n", mMotionPipeline.IsValid() ? 1 : 0);
			}
			// if (!mMotionPipeline.IsValid()) //
			if (!foliageMask && !mMotionPipeline.IsValid())
				return;

			// cmd->BindGraphicsPipeline(mMotionPipeline); //
			if (!foliageMask)
				cmd->BindGraphicsPipeline(mMotionPipeline);
			int32 boundMask = -1; // le pipeline du masque lie (0, 1), -1 : aucun

			// (17/11/2026) LE JITTER, DANS LES DEUX MATRICES. Le point 3 ci-dessus est vrai pour
			// le VECTEUR, faux pour la RASTERISATION : Geometry a ecrit la profondeur AVEC le jitter, et cette passe la
			// teste en LESS_EQUAL. Dessinee sans jitter, la meme face tombait un sous-pixel a cote, sur une profondeur
			// un peu differente : selon la phase et la pente de la face, le test echouait sur environ la moitie des
			// faces d'un objet mobile (mesure, banc BancTAA camera fixe : boite marquee 15 500 pixels une image, 6 400
			// la suivante ; face et dessus en opposition). Le vecteur restait a zero -- « immobile ».
			// Desormais : courante = la matrice JITTEE (la profondeur de Geometry, exactement) ; precedente = le MEME
			// jitter compose avec la precedente de-jittee. Le jitter est une translation en NDC, la meme des deux
			// cotes : il s'annule dans la difference, le vecteur reste celui de la geometrie (point 3 tenu).
			// NK_MOTION_SANS_JITTER=1 : l'ancien chemin (la contre-epreuve).
			static int sMotionWithoutJitter = -1;
			if (sMotionWithoutJitter < 0) {
				const char *v = getenv("NK_MOTION_SANS_JITTER");
				sMotionWithoutJitter = (v && v[0] == '1') ? 1 : 0;
			}
			NkMat4f vpCur = sMotionWithoutJitter ? mRenderViewProjNoJitter : mRenderViewProj;
			NkMat4f vpPrev =
				sMotionWithoutJitter ? mPrevRenderViewProjNoJitter : mRenderJitter * mPrevRenderViewProjNoJitter;
			// (18/11/2026) LA CONTRE-EPREUVE DU RETOURNEMENT GL (NK_MOTION_GL_FLIP=0) : le nuanceur
			// retourne gl_Position.y sous GL (pragma « @gl-flip-y ») ; Y nie dans les DEUX matrices, la passe retombe a
			// son orientation d'avant, et le vecteur a son Y nie, que le TAA rend en poussant motionYSign = -1
			// (NkPostProcessStack). Chemin d'avant exact, dans le meme binaire. Sans effet hors GL et par defaut.
			if (!NkMotionLikeGeometryGL() && mDevice &&
				mDevice->GetApi() == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL) {
				NkMat4f nieY = NkMat4f::Identity();
				nieY[1][1] = -1.f;
				vpCur = nieY * vpCur;
				vpPrev = nieY * vpPrev;
			}

			uint32 dessines = 0;
			for (const auto &sd : mOpaque) {
				const NkDrawCall3D &dc = sd.dc;
				if (!dc.visible || !dc.mesh.IsValid())
					continue;
				// La pose precedente vient de l'appelant. Absente, l'objet est
				// STATIQUE et son vecteur ne porte que le mouvement de la camera --
				// ce qui est exact, et c'est le cas dominant.
				const NkMat4f &modelPrev = dc.hasPrevTransform ? dc.prevTransform : dc.transform;

				struct PC {
						float32 mvpCur[16];
						float32 mvpPrev[16];
				} pc;

				const NkMat4f mvpCur = vpCur * dc.transform;
				const NkMat4f mvpPrev = vpPrev * modelPrev;
				std::memcpy(pc.mvpCur, &mvpCur, sizeof(pc.mvpCur));
				std::memcpy(pc.mvpPrev, &mvpPrev, sizeof(pc.mvpPrev));
				// (02/12/2026) LE MASQUE DU FEUILLAGE : le gabarit de chaque sous-maillage, choisi comme
				// FlushOpaque et FlushSsrGeo le choisissent (l'emplacement du sous-maillage, sinon le materiau du
				// dessin) ; Foliage -> MotionFeuillage (.b = 1), tout autre -> MotionMasque (.b = 0). Les constantes
				// poussees apres chaque liaison.
				if (foliageMask) {
					NkMaterialInstance *mi = (mMat && dc.material.IsValid()) ? mMat->GetInstance(dc.material) : nullptr;
					auto isLeaf = [this](NkMaterialInstance *x) -> bool {
						return x && mMat &&
							   mMat->GetTemplateType(x->GetTemplate()) == NkMaterialType::NK_MaterialType_Foliage;
					};
					auto bind = [&](int32 k) {
						if (k != boundMask) {
							cmd->BindGraphicsPipeline(mMotionMaskPipeline[k]);
							boundMask = k;
						}
						cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
					};
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu && !dc.materialSlots.Empty() && mMat) {
						const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
						for (uint32 si = 0; si < nSubs; si++) {
							NkMaterialInstance *s = mi;
							if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
								if (NkMaterialInstance *c = mMat->GetInstance(dc.materialSlots[si]))
									s = c;
							}
							bind(isLeaf(s) ? 1 : 0);
							mMesh->DrawSubMesh(cmd, dc.mesh, si);
						}
					} else {
						bind(isLeaf(mi) ? 1 : 0);
						if (dc.subMeshIdx == 0xFFFFFFFFu)
							mMesh->DrawAll(cmd, dc.mesh);
						else
							mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
					}
					dessines++;
					continue;
				}
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
				mMesh->BindMesh(cmd, dc.mesh);
				if (dc.subMeshIdx == 0xFFFFFFFFu)
					mMesh->DrawAll(cmd, dc.mesh);
				else
					mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				dessines++;
			}

			// Trace de demarrage, sur les cinq premieres images et non la premiere
			// seule : a la premiere, cette fonction sort avant d'arriver ici, donc
			// une trace one-shot n'aurait jamais rien imprime du cas nominal.
			static int sDiag = 0;
			if (sDiag < 5) {
				sDiag++;
				logger.Info("[Motion] image={0} opaques={1} dessines={2}\n", sDiag, (uint32)mOpaque.Size(), dessines);
			}
		}

		// =====================================================================
		// (20/11/2026) LA PRE-PASSE DES REFLETS DANS L'ECRAN (voir la declaration)
		// =====================================================================
		// Un dessin est CANDIDAT si le rendu peut lui donner un reflet : un gabarit qui dessine avec le nuanceur PBR
		// (PBR metallique, archviz : la variante PBRSsrP ; les autres n'ont pas la lecture du reflet), et une rugosite
		// qui peut descendre sous 0,8 (le rendu coupe le reflet au-dessus) : celle du dessin (uObj.roughness) ou une
		// carte ORM qui la module (rog = orm.g x uObj.roughness). Les autres gardent l'effacement de la cible : « pas
		// de reflet ».
		void NkRender3D::SetSsrMrt(bool active) {
			mSsrMrt = active;
			if (mMat)
				mMat->SetSsrMrt(active);
		}

		// (02/12/2026) voir la declaration. Les pipelines detruits ici sont tous PARESSEUX (leur Ensure* les
		// recree contre la passe courante : la passe Geometry neuve a une ou deux sorties selon les reflets) ; ceux des
		// ombres, des vecteurs de mouvement, de la selection et des surimpressions vivent dans des passes que la
		// bascule ne change pas.
		void NkRender3D::RebuildForSsr(bool mrt) {
			if (!mDevice)
				return;
			NkPipelineHandle *pipelines[] = {&mPBRPipeline,			 &mPBRBlendPipeline,	  &mPBRBlendBackPipeline,
											 &mSsrGeoPipeline,		 &mSkinPipeline,		  &mInstancePipeline,
											 &mSkyboxPipeline,		 &mGridPipeline,		  &mToonOutlinePipeline,
											 &mDeferredGeomPipeline, &mDeferredLightPipeline, &mSkyboxMiroirPipeline};
			for (NkPipelineHandle *pl : pipelines) {
				if (pl->IsValid())
					mDevice->DestroyPipeline(*pl);
				*pl = {};
			}
			// la variante « PBR » vient d'etre posee ou retiree par NkRendererImpl : le meme appel qu'Init la relit (le
			// cache de la bibliotheque rend le nuanceur deja compile, sans recompiler)
			if (mShaderLib) {
				auto progHandle = mShaderLib->LoadOrCompileVF("PBR", kPBR_VS, kPBR_FS);
				if (progHandle.IsValid())
					mPBRShader = mShaderLib->GetRHIHandle(progHandle);
			}
			SetSsrMrt(mrt);
			if (mMat)
				mMat->ReinitialiserPipelines();
			// les cibles liees a chaque jeu du cycle : a relier (le graphe neuf les recree)
			for (uint32 j = 0; j < kSsrMaxSets; ++j)
				for (uint32 i = 0; i < 4u; ++i)
					mSsrBound[j][i] = {};
			for (uint32 i = 0; i < 4u; ++i)
				mSsrTargets[i] = {};
			mSsrActive = false;
			mSsrGeoActive = false;
			// (02/12/2026) LES LIAISONS 32 A 35 REVIENNENT A LA TEXTURE PAR DEFAUT (celle d'Init), AVANT que le
			// graphe neuf ne detruise les cibles des reflets : NKRHI DX11 garde dans ses jeux emules le pointeur brut
			// de la vue (NkDirectX11Device::UpdateDescriptorSets) ; reflets eteints, plus personne ne les reliait, et
			// le jeu global lie a chaque dessin portait des vues liberees (c22_dx11_b21 s'arretait). Allumes, Flush les
			// relie a l'image suivante (mSsrBound vient d'etre vide).
			if (mSsrBindingsCreated && mResources) {
				const NkTextureHandle white = mResources->GetWhiteTex();
				const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (white.IsValid() && samp.IsValid()) {
					for (uint32 i = 0; i < mGlobalSetRing.Size(); ++i)
						if (mGlobalSetRing[i].IsValid())
							for (uint32 b = 32u; b <= 35u; ++b)
								mDevice->BindTextureSampler(mGlobalSetRing[i], b, white, samp);
					for (uint32 i = 0; i < mGlobalSetMirrorRing.Size(); ++i)
						if (mGlobalSetMirrorRing[i].IsValid())
							for (uint32 b = 32u; b <= 35u; ++b)
								mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], b, white, samp);
				}
			}
		}

		// (Une fonction membre : NkRender3D est l'amie de NkMaterialInstance, qui garde ses parametres prives.)
		void NkRender3D::FlushSsrGeo(NkICommandBuffer *cmd, NkRenderPassHandle rp) {
			if (!cmd || !mDevice || !mMesh || !mMat || !mShaderLib || mWireframe)
				return;
			auto NkSsrGeoCandidat = [](const NkDrawCall3D &dc, NkMaterialInstance *inst,
									   NkMaterialSystem *mat) -> bool {
				if (!inst || !mat)
					return dc.roughness < 0.8f;
				const NkMaterialType t = mat->GetTemplateType(inst->GetTemplate());
				if (t != NkMaterialType::NK_MaterialType_PBR_Metallic && t != NkMaterialType::NK_MaterialType_Archiviz)
					return false;
				if (dc.roughness < 0.8f)
					return true;
				for (const auto &p : inst->mParams)
					if (p.kind == NkMaterialInstance::Param::Kind::NK_Param_Tex && p.name == "orm")
						return true;
				return false;
			};
			// les jeux d'objets de CETTE image (FlushOpaque) : sinon rien (la cible reste « pas de reflet »)
			if (mSsrGeoObjects.Size() != mOpaque.Size() || mOpaque.Empty())
				return;
			if (!mSsrGeoShader.IsValid() && !mSsrGeoEchec) {
				auto prog = mShaderLib->LoadOrCompileVF("PBRSsrGeo", "", "");
				if (prog.IsValid())
					mSsrGeoShader = mShaderLib->GetRHIHandle(prog);
				mSsrGeoEchec = !mSsrGeoShader.IsValid();
				logger.Info("[NkRender3D] pre-passe des reflets, nuanceur PBRSsrGeo : valide={0}\n",
							mSsrGeoShader.IsValid() ? 1 : 0);
			}
			if (!mSsrGeoShader.IsValid())
				return;
			if (!mSsrGeoPipeline.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mSsrGeoShader;
				// la profondeur de Geometry, LUE : le meme nuanceur de sommets la retrouve au bit (LESS_EQUAL), seuls
				// les pixels visibles ecrivent (comme MotionVectors)
				pd.depthStencil = NkDepthStencilDesc::ReadOnly();
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Less_Equal;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PBR_SsrGeo";
				pd.renderPass = rp;
				pd.descriptorSetLayouts.PushBack(mGlobalLayout);
				pd.descriptorSetLayouts.PushBack(mObjectLayout);
				if (mMat->GetInstanceLayout().IsValid())
					pd.descriptorSetLayouts.PushBack(mMat->GetInstanceLayout());
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(1, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
					.AddAttribute(2, 0, NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
					.AddAttribute(3, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
					.AddAttribute(4, 0, NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
					.AddAttribute(5, 0, NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
				mSsrGeoPipeline = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkRender3D] pre-passe des reflets, pipeline : valide={0}\n",
							mSsrGeoPipeline.IsValid() ? 1 : 0);
			}
			if (!mSsrGeoPipeline.IsValid())
				return;
			const NkDescSetHandle gs =
				(mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			if (!gs.IsValid())
				return;
			cmd->BindGraphicsPipeline(mSsrGeoPipeline);
			cmd->BindDescriptorSet(gs, 0);
			uint32 dessins = 0, candidats = 0;
			for (uint32 k = 0; k < mOpaque.Size(); ++k) {
				const NkDescSetHandle os = mSsrGeoObjects[k];
				const NkDrawCall3D &dc = mOpaque[k].dc;
				if (!os.IsValid() || !dc.visible || !dc.mesh.IsValid())
					continue;
				dessins++;
				// l'instance comme FlushOpaque la choisit (le repli PBR pour un dessin sans materiau)
				NkMaterialInstance *matInst = dc.material.IsValid() ? mMat->GetInstance(dc.material) : nullptr;
				if (!matInst && mFallbackMatInst.IsValid())
					matInst = mMat->GetInstance(mFallbackMatInst);
				bool boundObject = false, boundMesh = false;
				if (!dc.materialSlots.Empty()) {
					const uint32 nSubs = mMesh->GetSubMeshCount(dc.mesh);
					for (uint32 si = 0; si < nSubs; si++) {
						NkMaterialInstance *sInst = matInst;
						if (si < dc.materialSlots.Size() && dc.materialSlots[si].IsValid()) {
							if (NkMaterialInstance *cand = mMat->GetInstance(dc.materialSlots[si]))
								sInst = cand;
						}
						if (!NkSsrGeoCandidat(dc, sInst, mMat) || !sInst || !mMat->BindInstanceSetOnly(cmd, sInst))
							continue;
						if (!boundObject) {
							cmd->BindDescriptorSet(os, 1);
							boundObject = true;
						}
						if (!boundMesh) {
							mMesh->BindMesh(cmd, dc.mesh);
							boundMesh = true;
						}
						mMesh->DrawSubMesh(cmd, dc.mesh, si);
					}
				} else if (matInst && NkSsrGeoCandidat(dc, matInst, mMat) && mMat->BindInstanceSetOnly(cmd, matInst)) {
					cmd->BindDescriptorSet(os, 1);
					boundObject = true;
					mMesh->BindMesh(cmd, dc.mesh);
					if (dc.subMeshIdx == 0xFFFFFFFFu)
						mMesh->DrawAll(cmd, dc.mesh);
					else
						mMesh->DrawSubMesh(cmd, dc.mesh, dc.subMeshIdx);
				}
				if (boundObject)
					candidats++;
			}
			// les 5 premieres images (le demarrage), puis une image sur 300 (la scene chargee)
			static uint32 sDiagSsrGeo = 0;
			sDiagSsrGeo++;
			if (sDiagSsrGeo <= 5u || (sDiagSsrGeo % 300u) == 0u)
				logger.Info("[SsrGeo] image={0} opaques={1} dessines={2} candidats={3}\n", sDiagSsrGeo,
							(uint32)mOpaque.Size(), dessins, candidats);
		}

		void NkRender3D::FlushOverlay3D(NkICommandBuffer *cmd) {
			if (!mOverlayAfterPost)
				return;
			NkRenderPassHandle rp{};
			if (mGraph)
				rp = mGraph->GetPassRenderPass("Overlay3D");
			const NkDescSetHandle gs =
				(mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			// (17/11/2026, temps-reel-realiste) PLUS DE LIAISON DU JEU 0 ICI, AVANT TOUT PIPELINE. Elle prenait la
			// disposition du DERNIER pipeline lie dans le tampon de commandes, celui d'une autre passe. Tant que
			// c'etait le PBR (jeu 0 declare), elle passait par chance ; avec la passe des vecteurs de mouvement juste
			// avant (son pipeline n'a AUCUN jeu), Vulkan plantait : « vkCmdBindDescriptorSets(): firstSet (0) plus
			// descriptorSetCount (1) is greater than setLayoutCount (0) » (couche de validation, 17/11). Elle etait
			// aussi inutile : FlushDebug relie `gs` apres CHAQUE BindGraphicsPipeline.
			FlushDebug(cmd, rp, gs);
		}

		void NkRender3D::Flush(NkICommandBuffer *cmd) {
			if (!mInScene)
				return;
			// CORRECTIF flicker Vulkan : le slot de ring DOIT etre l'index de frame
			// REEL du device (protege par sa fence inFlightFence), pas un compteur
			// independant. Sinon le CPU ecrit (memcpy mappe) un slot d'UBO encore lu
			// par le GPU (frame in-flight) -> uObj.model corrompu -> gl_Position a
			// l'infini -> gros quad noir intermittent. Le device garantit que la
			// frame qui a utilise GetFrameIndex() precedemment est terminee.
			if (mDevice && mFramesInFlight > 0)
				mFrameSlot = mDevice->GetFrameIndex() % mFramesInFlight;
			// (20/11/2026) LES REFLETS DANS L'ECRAN : les cibles de l'image precedente aux bindings 32 a 35 du
			// jeu global du cycle courant, AVANT que le jeu ne soit lie (le ciel, plus bas) ; seulement si elles ont
			// change (une reconstruction du graphe), et jamais dans la passe miroir (son jeu garde la texture par
			// defaut).
			if (mSsrActive && !mPendingMirrorActive && mFrameSlot < mGlobalSetRing.Size() && mFrameSlot < kSsrMaxSets &&
				mResources) {
				const NkDescSetHandle gsSsr = mGlobalSetRing[mFrameSlot];
				for (uint32 i = 0; i < 4u && gsSsr.IsValid(); ++i) {
					if (mSsrBound[mFrameSlot][i].id == mSsrTargets[i].id)
						continue;
					mDevice->BindTextureSampler(gsSsr, 32u + i, mSsrTargets[i], mResources->GetSamplerLinearClamp());
					mSsrBound[mFrameSlot][i] = mSsrTargets[i];
				}
			}
			SortDrawCalls();
			UploadUBOs(cmd);

			// Lazy create du pipeline PBR maintenant qu'on est dans la pass
			// Geometry (RP cible connu via le RenderGraph). Sur OpenGL, le RP
			// retourne {} : pas grave, le backend l'ignore. Sur Vulkan/DX12 il
			// permet la creation d'un pipeline RP-compatible.
			NkRenderPassHandle currentRP{};
			if (mGraph)
				currentRP = mGraph->GetPassRenderPass("Geometry");
			// Override par la passe RT si fournie (planar reflection) : permet
			// de compiler les pipelines materiaux pour le RP du RT avant que
			// Geometry FB existe (1re frame). Si rt_rp et Geometry_rp ont memes
			// formats, les pipelines restent valides pour les deux passes.
			if (!currentRP.IsValid() && mPendingRP.IsValid())
				currentRP = mPendingRP;

			// ── DEBUG triangle minimal (isolation bug PBR Vulkan) ────────────
			// Mode 1 = non-indexed Draw(3). Mode 2 = indexed DrawIndexed(3).
			// Si visible -> pipeline VK basique fonctionne, ajouter UBO/sets.
			if constexpr (kDebugTriangleMode != 0) {
				if (EnsureDebugTriangle(currentRP)) {
					if constexpr (kDebugTriangleMode == 1)
						DebugDrawTriangleNoIdx(cmd);
					else
						DebugDrawTriangleIdx(cmd);
				}
				mInScene = false;
				mFrameSlot = (mFrameSlot + 1) % mFramesInFlight;
				return;
			}

			EnsurePBRPipeline(currentRP);
			// Skinning : cree (lazy) le pipeline skin compatible avec ce RP.
			// No-op si aucun shader skin (build sans assets) ou deja cree.
			if (!mSkinned.Empty())
				EnsureSkinPipeline(currentRP);

			// Instancing GPU 1-draw — EXPÉRIMENTAL (opt-in STRICT NK_INSTANCING_GPU_1DRAW).
			// Le pipeline + shaders compilent sur les 5 backends (pipeline_valid=1) mais
			// la livraison du buffer d'instances (set objet binding 2) ne rend visible
			// que sur Vulkan ; GL/DX n'affichent pas les cubes (binding descriptor à
			// creuser, cf. RenderDoc). Tant que ce n'est pas résolu, le DÉFAUT reste
			// l'expansion object-UBO (N draws) dans FlushInstanced — CORRECTE + éclairée
			// sur tous les backends. NK_INSTANCING_GPU (ancien flag) ne suffit plus pour
			// éviter d'activer le chemin cassé par mégarde.
			{
				static int gpuInst = -1;
				if (gpuInst == -1) {
					const char *v = getenv("NK_INSTANCING_GPU_1DRAW");
					gpuInst = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (gpuInst && !mInstanced.Empty())
					EnsureInstancePipeline(currentRP);
			}

			// Phase N v0.5 : Background HDR skybox. Cree paresseusement le
			// pipeline (RP-compatible) puis draw 1 triangle fullscreen. Doit
			// etre fait AVANT FlushOpaque pour que les objets opaques puissent
			// ecrire leur depth correctement par dessus la skybox (qui a
			// depthWrite=false). Le globalSet du slot frame est bind a
			// l'interieur de DrawSkybox.
			if (mDrawSkybox) {
				EnsureSkyboxPipeline(currentRP);
				DrawSkybox(cmd);
			}

			// Notifie le material system du RP courant (Vulkan compat).
			// UpdateRenderPass invalide les pipelines material si le RP a change
			// (ex: resize swapchain). Idempotent si le RP est identique.
			if (mMat)
				mMat->UpdateRenderPass(currentRP);

			// Le pipeline est desormais lie par draw dans FlushOpaque (multi-materiau).
			// On bind d'abord le pipeline PBR par defaut pour les draws sans materiau.
			// BindGraphicsPipeline doit preceder BindDescriptorSet sur OpenGL (change le VAO).
			if (mPBRPipeline.IsValid())
				cmd->BindGraphicsPipeline(mPBRPipeline);

			// Bind per-frame descriptor set du slot courant. Phase Planar Reflection
			// fix : en mirror pass, bind le ring mirror dedie (UBO Camera mirror
			// avec view + reflectionFlags=1) au lieu du ring main.
			NkDescSetHandle gs;
			if (mPendingMirrorActive) {
				gs = (mFrameSlot < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[mFrameSlot] : NkDescSetHandle{};
			} else {
				gs = (mFrameSlot < mGlobalSetRing.Size()) ? mGlobalSetRing[mFrameSlot] : NkDescSetHandle{};
			}
			if (gs.IsValid())
				cmd->BindDescriptorSet(gs, 0);

			// Mode d'affichage wireframe : propage au material system (c'est lui qui binde
			// le pipeline final par BindInstance -> il doit choisir la variante fil-de-fer).
			if (mMat)
				mMat->SetWireframe(mWireframe && !mNgonWire);
			// WIREFRAME N-GON : les maillages ne sont PAS rasterises (ni pleins, ni en fil
			// de fer triangulaire) ; seul le batch d'aretes n-gon est dessine (cf.
			// FlushDebug). C'est la seule facon d'obtenir un fil de fer SANS diagonale :
			// le rasteriseur, lui, ne connait que des triangles.
			// DIAG (NK_WIRE_DRAWDIAG=1) : que reste-t-il RASTERISE en mode fil de fer ?
			{
				static int32 diag = -1;
				if (diag == -1) {
					const char *dv = getenv("NK_WIRE_DRAWDIAG");
					diag = (dv && dv[0] && dv[0] != '0') ? 1 : 0;
				}
				if (diag) {
					static uint32 nD = 0;
					if (nD < 40u)
						logger.Info("[WireRaster] n={0} ngonWire={1} opaque={2} instanced={3} skinned={4} "
									"transparent={5}\n",
									(int32)nD, mNgonWire ? 1 : 0, (int32)mOpaque.Size(), (int32)mInstanced.Size(),
									(int32)mSkinned.Size(), (int32)mTransparent.Size());
					nD++;
				}
			}
			if (!mNgonWire) {
				// CONTOUR TOON — PASSE ECRITE, PAS ENCORE ACTIVE (12 aout).
				// L'idee : la coque est plus grande que l'objet, donc l'objet la
				// recouvre et seul le debordement forme le trait. En pratique le
				// cube ressort MORCELE (captures 110/111) : d'abord parce que ses
				// sommets sont dupliques par face (corrige par l'extrusion
				// radiale), puis pour une raison de PROFONDEUR/winding qui reste a
				// isoler — la coque masque l'objet au lieu de se cacher derriere.
				// A reprendre avec un test simple : coque sans ecriture de
				// profondeur, puis verification du sens de cull sur ce backend.
				// Laisse INACTIF pour ne pas livrer une regression visible.
				// (14/10/2026) ACTIVE, mais seulement pour les instances qui ont
				// DEMANDE un contour (SetOutline : styles cartoon et « Rihen »,
				// NkRenderStyle) -- aucune scene existante ne l'appelle, donc
				// aucune ne change. Mesure : scene « planche » du banc
				// NkRenduLivresProbe, sur spheres (sommets soudes).
				FlushToonOutline(cmd, currentRP, gs);
				if (mPBRPipeline.IsValid())
					cmd->BindGraphicsPipeline(mPBRPipeline);
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
				FlushOpaque(cmd);
				FlushInstanced(cmd);
				FlushSkinned(cmd);
			}
			// Grille infinie : APRÈS l'opaque (occlusion correcte par les objets),
			// AVANT le transparent (le transparent se blend par-dessus la grille).
			if (mDrawGrid) {
				EnsureGridPipeline(currentRP);
				DrawGrid(cmd);
				// Le grid a re-bindé son pipeline/PC ; on rétablit le set global 0
				// pour les passes suivantes (transparent/debug le rebindent au besoin).
				if (gs.IsValid())
					cmd->BindDescriptorSet(gs, 0);
			}
			FlushTransparent(cmd);
			// Overlays debug/édition : PAS dans la passe miroir (ce sont des
			// aides d'éditeur, pas du contenu de scène — un reflet ne doit pas
			// les montrer). Accessoirement, FlushDebug décrémente la vie des
			// primitives one-frame et les purge : s'il tournait dans la passe
			// miroir (rendue AVANT la vue principale), il les CONSOMMAIT et la
			// vue principale ne les affichait jamais (bug « cercle vert visible
			// seulement dans le miroir », Demo4/5 surlignage matériau actif).
			// Overlays : emis ICI seulement si l'ancien chemin est demande. Par defaut
			// ils partent dans la passe Overlay3D, apres le post-process, pour ne pas
			// etre bloomes (cf. SetOverlayAfterPost).
			if (!mPendingMirrorActive && !mOverlayAfterPost)
				FlushDebug(cmd, currentRP, gs);
			mInScene = false;

			// NOTE : plus d'auto-avance de mFrameSlot ici. Il est desormais derive
			// de mDevice->GetFrameIndex() au DEBUT de Flush (sync avec la fence du
			// device), ce qui corrige le flicker Vulkan (ecriture d'un slot in-flight).
		}

		void NkRender3D::Flush(NkICommandBuffer *cmd, NkRenderPassHandle renderPass) {
			// Render-to-texture : expose le RP du RT a Flush(cmd) via mPendingRP.
			// Il sera utilise UNIQUEMENT si le Geometry RP du RenderGraph n'est
			// pas encore disponible (FB lazy, 1re frame). Le RT doit avoir des
			// formats compatibles avec Geometry pass (HDR R16G16B16A16 + D32_FLOAT)
			// pour que le pipeline reste utilisable a la 2e passe sans recompile.
			mPendingRP = renderPass;
			Flush(cmd);
			mPendingRP = {};
		}

		// (09/12/2026) la table (A, B) que le traceur integre (NkEnvironmentSystem::SetTracerBrdfTable)
		void NkRender3D::SetTracerBrdfTable(bool tracer) {
			if (mEnv)
				mEnv->SetTracerBrdfTable(tracer);
		}

		void NkRender3D::SetMaterialCollection(NkMaterialCollection *mpc) {
			if (!mpc)
				return;
			const NkBufferHandle ubo = mpc->GetUBO();
			if (!ubo.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindUniformBuffer(gs, NkMaterialCollection::kBinding, ubo);
				// Phase Planar Reflection fix 2026-05-24 : aussi bind sur le
				// ring mirror sinon globalTint=undefined -> Layered noir sur VK.
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindUniformBuffer(gsm, NkMaterialCollection::kBinding, ubo);
			}
			logger.Info("[NkRender3D] MaterialCollection UBO bind a set=0 binding={0}\n",
						NkMaterialCollection::kBinding);
		}

		// Phase H.6 : bind la texture 3D voxel au binding=27 sur tous les
		// sets du ring. Appele apres Init de Render3D (le pre-bind du Init
		// skip ce binding car mVoxelAO=nullptr a ce moment).
		void NkRender3D::SetVoxelAO(NkVoxelAOSystem *vao) {
			mVoxelAO = vao;
			if (!mVoxelAO)
				return;
			NkTextureHandle tex = mVoxelAO->GetVoxelTexture();
			NkSamplerHandle samp = mVoxelAO->GetVoxelSampler();
			if (!tex.IsValid() || !samp.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindTextureSampler(gs, 27, tex, samp);
				// Phase Planar Reflection fix 2026-05-24 : aussi bind sur le
				// ring mirror sinon sample voxel=undefined sur VK.
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindTextureSampler(gsm, 27, tex, samp);
			}
			logger.Info("[NkRender3D] VoxelAO texture bind a set=0 binding=27\n");
		}

		// (10/11/2026) LES SONDES D'IRRADIANCE au binding 1 (voir NkRender3D.h), a cote de la grille
		// voxel (27) : les deux vivent ensemble. Une texture invalide les eteint (le volume vide).
		void NkRender3D::SetSondes(NkTextureHandle tex, NkSamplerHandle samp, const NkVec4f &premiere,
								   const NkVec4f &lastOne, float32 cardSlices, float32 reflets) {
			const bool actives = tex.IsValid() && samp.IsValid();
			mSondesActives = actives;
			mProbesCard = actives ? cardSlices : 0.f;
			mSondesReflets = actives ? reflets : 0.f;
			mSondesTex = actives ? tex : NkTextureHandle{};
			mSondesSamp = actives ? samp : NkSamplerHandle{};
			mSondesPremiere = premiere;
			mProbesLast = lastOne;
			const NkTextureHandle t1 = actives ? tex : mProbesEmpty;
			const NkSamplerHandle s1 = actives ? samp : mProbesEmptySamp;
			if (!t1.IsValid() || !s1.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				NkDescSetHandle gs = (i < mGlobalSetRing.Size()) ? mGlobalSetRing[i] : NkDescSetHandle{};
				if (gs.IsValid())
					mDevice->BindTextureSampler(gs, 1, t1, s1);
				NkDescSetHandle gsm = (i < mGlobalSetMirrorRing.Size()) ? mGlobalSetMirrorRing[i] : NkDescSetHandle{};
				if (gsm.IsValid())
					mDevice->BindTextureSampler(gsm, 1, t1, s1);
			}
			logger.Info("[NkRender3D] sondes d'irradiance {0} au binding 1\n", actives ? "liees" : "deliees");
		}

		// (20/11/2026) LES REFLETS DANS L'ECRAN : retenus ici, lies au debut de Flush (le jeu du cycle courant),
		// ecrits dans l'UBO camera par UploadUBOs. Une cible invalide coupe le reflet (le nuanceur retombe sur les
		// sondes).
		void NkRender3D::SetSsr(const NkTextureHandle targets[4], const NkMat4f &prevViewProj, const NkVec4f &params,
								const NkVec4f &params2) {
			// (01/12/2026) les dorsaux ou les bindings 32 a 35 existent (NkSsrDorsalPossible) ; avant : Vulkan
			// seul
			//   bool ok = mDevice && mDevice->GetApi() == NK_GraphicsApi_Vulkan;
			bool ok =
				mDevice && NkSsrGlobalBindings(mDevice->GetApi(), mSsrBindingsRequested); // la garde du jeu global
			for (uint32 i = 0; i < 4u; ++i) {
				mSsrTargets[i] = targets[i];
				ok = ok && targets[i].IsValid();
			}
			mSsrActive = ok;
			mSsrPrevViewProj = prevViewProj;
			mSsrParams = params;
			mSsrParams2 = params2;
		}

		// (01/12/2026) voir NkRender3D.h : la premiere ligne de pixels en haut (+1) ou en bas (-1, OpenGL)
		float32 NkRender3D::ScreenYSign() const noexcept {
			const auto api = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool originAtTop = (api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
									  api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12);
			return originAtTop ? +1.f : -1.f;
		}

		// Remplace À CHAUD la boule matcap (binding 28). Permet à l'utilisateur de charger
		// sa propre texture matcap (.exr/.png décodé) et de la changer au runtime.
		void NkRender3D::SetMatcapTexture(NkTextureHandle tex) {
			// Une texture utilisateur est une boule SEULE, pas un atlas 6x5 : le shader
			// doit cesser d'appliquer la transformation de tuile, sinon il n'en lirait
			// qu'un trentieme. C'est le role de mMatcapCustom (-> uCam.viewOpts.x).
			mMatcapCustom = tex.IsValid();
			NkTextureHandle bind = tex.IsValid() ? tex : mMatcapTex; // fallback = atlas genere
			if (!bind.IsValid() || !mResources)
				return;
			NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			if (!samp.IsValid())
				return;
			for (uint32 i = 0; i < mFramesInFlight; i++) {
				if (i < mGlobalSetRing.Size() && mGlobalSetRing[i].IsValid())
					mDevice->BindTextureSampler(mGlobalSetRing[i], 28, bind, samp);
				if (i < mGlobalSetMirrorRing.Size() && mGlobalSetMirrorRing[i].IsValid())
					mDevice->BindTextureSampler(mGlobalSetMirrorRing[i], 28, bind, samp);
			}
		}

		void NkRender3D::FlushIntoRT(NkICommandBuffer *cmd, NkRenderPassHandle rp, const NkMat4f &mirrorMat,
									 const NkMat4f &mirrorViewProj, const NkVec4f &clipPlane, bool planPbr) {
			if (!mInScene)
				return;
			mPendingMirrorPlan = planPbr; // lu par FlushOpaque, remis a faux plus bas

			// Sauve l'etat de scene pour permettre le Flush principal apres.
			// mObjectDrawIdx avance dans le pool ; on le rewind PAS pour que
			// les UBO de la passe miroir et celle principale ne se chevauchent.
			const bool savedInScene = mInScene;
			const uint32 savedSlot = mFrameSlot;
			const uint32 savedDrawIdx = mObjectDrawIdx;

			// Active le mode mirror : FlushOpaque/Skinned/etc. pre-multiplie chaque
			// transform par mPendingMirror. mPendingMirrorViewProj est upload au
			// CameraUBO pour permettre aux shaders qui en ont besoin (ReflFloor
			// par exemple) de connaitre la projection miroir — mais durant la
			// PASSE MIROIR elle-meme, le sol ne devrait pas etre present.
			mPendingMirror = mirrorMat;
			mPendingMirrorActive = true;
			mPendingMirrorViewProj = mirrorViewProj;
			mPendingClipPlane = clipPlane;
			mPendingRP = rp;

			sMiroirDessins = 0; // les compteurs de cette passe
			sMiroirEcartes = 0;
			Flush(cmd);
			// dits une fois, a la premiere passe de cible PBR qui en voit
			static bool sMirrorReported = false;
			if (planPbr && !sMirrorReported && sMiroirDessins > 0) {
				sMirrorReported = true;
				NkPrintfOutput("[NkRender3D] PASSE MIROIR : %u dessin(s) ecarte(s) hors du miroir sur %u%s\n",
							   sMiroirEcartes, sMiroirDessins,
							   MirrorWithoutCull() ? " (NK_MIROIR_SANS_CULL : aucun)" : "");
			}

			mPendingRP = {};
			mPendingMirror = NkMat4f::Identity();
			mPendingMirrorActive = false;
			mPendingMirrorViewProj = NkMat4f::Identity();
			mPendingClipPlane = {0.f, 0.f, 0.f, 0.f};
			mPendingMirrorPlan = false;

			// Restore l'etat de scene pour que le Flush principal puisse continuer.
			// On garde mObjectDrawIdx avance pour que les UBOs deja ecrits par la
			// passe miroir ne soient pas overwrites par la passe principale (qui
			// est encore en flight cote GPU).
			mInScene = savedInScene;
			mFrameSlot = savedSlot;
			// mObjectDrawIdx reste avance volontairement (cf. ci-dessus).
			(void)savedDrawIdx;
		}

		void NkRender3D::UploadUBOs(NkICommandBuffer *cmd) {
			(void)cmd;

			// Camera UBO — layout std140 qui matche EXACTEMENT le shader PBR (binding=0).
			// NB : NkCameraUBO (NkRendererTypes.h) a une layout differente (avec invView/
			// invProj separes) ; on ne peut pas l'utiliser directement.
			struct PBRCamUBO {
					NkMat4f view;
					NkMat4f proj;
					NkMat4f viewProj;
					NkMat4f invViewProj;
					NkVec4f camPos; // .xyz = pos, .w = near
					NkVec4f camDir; // .xyz = forward, .w = far
					float32 viewportX, viewportY;
					float32 time, deltaTime;
					// iblStrength : force IBL ambient (offset 304)
					// yFlipNDC : signe a appliquer a vNDC.y dans les shaders qui
					//   reconstruisent un rayon view-space depuis le clip space
					//   (cf. Skybox). En Vulkan, le viewport est rendu Y-flipped
					//   (VkViewport.height < 0) -> top screen = vNDC.y = -1,
					//   formule viewRay.y = vNDC.y * tanHalfY donne le bon "up".
					//   En OpenGL, pas de flip viewport -> top screen = vNDC.y = +1,
					//   donc on doit inverser pour obtenir le meme viewRay.y final.
					//   +1.0 en VK, -1.0 en GL. Les shaders qui n'utilisent pas ce
					//   champ ignorent le slot.
					float32 iblStrength, yFlipNDC, viewMode, matcapId; // viewMode:0=PBR,>0.5=SOLID ; matcapId=preset
					// Phase Planar Reflection : viewProj de la cam miroir, exposée
					// au shader ReflFloor pour calculer reflectionUV via
					// projection explicite. Les shaders qui n'utilisent pas ce
					// champ ignorent simplement les bytes après leur fin de struct.
					NkMat4f mirrorViewProj; // offset 320 (apres 16 bytes de padding)
					// Phase M.2-ish : flag indiquant si la frame courante est rendue
					// dans une passe miroir (NkPlanarReflectionSystem). Les shaders
					// doivent skip le shadow sampling pendant ces passes car
					// vWorldPos est en espace mirror (Y inverse), ce qui fait
					// sample le shadow map a la mauvaise position -> reflets faux.
					// .x = isMirrorPass (0=normal, 1=mirror), .yzw = reserve.
					NkVec4f reflectionFlags; // offset 384
					// Options du viewport (offset 400). .x = 1 si une matcap PERSONNALISEE
					// (texture unique chargee par l'utilisateur) a remplace l'atlas des 30 :
					// le shader doit alors echantillonner la texture ENTIERE au lieu d'une
					// tuile. .yzw reserves. Ajoute EN FIN de struct : les shaders qui
					// declarent un CameraUBO plus court ignorent simplement ces octets.
					NkVec4f viewOpts;
					// COULEUR DE L'AMBIANCE (offset 416), .xyz ; .w reserve. C'est le
					// pendant du « World > Color » de Blender : l'intensite dit
					// COMBIEN la scene recoit de son environnement, la couleur dit
					// DE QUELLE TEINTE. Sans elle l'ambiance est forcement neutre,
					// alors qu'un ciel bleute ou chaud teinte les faces a l'ombre --
					// c'est une part importante de l'aspect d'un rendu.
					// Ajoutee EN FIN de struct : les shaders qui declarent un
					// CameraUBO plus court ignorent simplement ces octets.
					NkVec4f iblColor;
					// BROUILLARD (offsets 432 et 448). Ces reglages vivaient dans
					// le contexte de scene depuis toujours mais AUCUNE passe ne les
					// lisait : les regler n'avait aucun effet. Ils descendent
					// desormais jusqu'au shader, qui les applique en dernier.
					NkVec4f fogColor;  // .xyz couleur, .w densite (loi exponentielle)
					NkVec4f fogParams; // .x actif, .y debut, .z fin, .w 0=lineaire 1=exp
					// ── LE CIEL VISIBLE (offsets 464 a 591) ──────────────────
					// Il vit ICI, en fin de bloc camera, et NON dans un bloc a lui.
					// Deux raisons, toutes deux apprises en essayant :
					//   - DX11 (SM5) n'a que 14 emplacements de constant buffer
					//     (b0..b13) : un bloc de plus au-dela echoue la ou les
					//     autres backends passent (« X4567 »).
					//   - dans le set 0, les numeros bas sont deja pris par des
					//     TEXTURES cote moteur : y poser un bloc uniforme le fait
					//     ecraser en silence, et le ciel sort noir.
					// La fin du bloc camera est le seul endroit sans ces deux
					// ecueils, et c'est le motif deja employe pour iblColor et le
					// brouillard : les shaders qui declarent un CameraUBO plus
					// court ignorent simplement ces octets.
					NkVec4f skyP0;		   // x modele(0 degrade,1 physique,2 cubemap) y turbidite
										   // z puissance du soleil                    w disque (0/1)
					NkVec4f skySunDir;	   // xyz direction de propagation, w vitesse des nuages
					NkVec4f skyTopCol;	   // xyz couleur du zenith,  w nuages actifs (0/1)
					NkVec4f skyHorizonCol; // xyz couleur d'horizon, w couverture
					NkVec4f skyGroundCol;  // xyz couleur du sol,    w densite
					NkVec4f skySunCol;	   // xyz teinte du soleil,  w echelle des nuages
					NkVec4f skyCloudCol;   // xyz couleur des nuages, w reserve
					NkVec4f skyP7;		   // x etoiles, y densite, z nombre de lunes, w libre
					// LUNES : deux vec4 chacune. Un TABLEAU, pas un cas
					// particulier -- une lune de plus ne coute qu'une iteration.
					//   A : xyz direction VERS la lune, w rayon apparent (radians)
					//   B : xyz couleur,                w luminosite
					NkVec4f skyMoonA0, skyMoonB0;
					NkVec4f skyMoonA1, skyMoonB1;
					// PHASES FORCEES (option) : x phase lune 0, y mode lune 0
					// (0 = deduite du soleil, 1 = forcee), z et w idem lune 1.
					NkVec4f skyMoonPhase;
					// x rotation celeste (rad/s), y etoiles filantes par minute,
					// zw libres.
					NkVec4f skyStars2;
					// HOSEK-WILKIE, cuit cote CPU : 9 coefficients A..I (xyz = RGB)
					// puis la radiance. Les 65 Ko de tables ne quittent JAMAIS le
					// CPU — seuls ces dix vec4 descendent.
					// coef[0].w = normalisation d'exposition, radiance.w = fondu
					// crepusculaire (le modele n'est pas defini sous l'horizon).
					NkVec4f skyHosekCoef[9];
					NkVec4f skyHosekRad;
					// ── BROUILLARD AU SOL, ANIME (ajoute EN FIN de struct : les
					// shaders qui declarent un CameraUBO plus court ignorent
					// simplement ces octets).
					//   .x = altitude de base (m)   .y = epaisseur (m ; 0 = pas
					//   de brouillard au sol, comportement d'avant)
					//   .z = force du souffle (0 = nappe lisse)
					//   .w = temps anime, deja multiplie par la vitesse du vent
					NkVec4f fogHeight;
					// ── (09/11/2026) LES BORNES DE LA GRILLE VOXEL ──
					// Ajoutees EN FIN de struct (meme motif que ci-dessus). .xyz = coin
					// min / max en metres ; voxelMax.w = 1 si l'application a pose ses
					// bornes (NkVoxelAOSystem::Reconfigure), 0 sinon : le nuanceur garde
					// alors ses bornes en dur, le chemin d'avant, au pixel pres.
					// voxelMin.w = taille d'un voxel (le pas des cones en depend).
					NkVec4f voxelMin;
					NkVec4f voxelMax;
					// (10/11/2026) LA GRILLE DES SONDES (NkSondes.glsli), EN FIN de struct :
					// sondeMin = (premiere sonde, pas), sondeMax = (derniere sonde, mode) ; mode 0 :
					// pas de sondes (le chemin d'avant), 2/3/4 : voir NkSondes.glsli. La grille
					// voxel garde voxelMin/voxelMax : les deux vivent ensemble.
					NkVec4f sondeMin;
					NkVec4f sondeMax;
					// (20/11/2026) LES REFLETS DANS L'ECRAN (Include/NkSsr.glsli ; SetSsr), EN FIN de struct :
					// lus par la seule variante PBRSsr. Sans SetSsr : a zero (ssrParams.x = 0 : le reflet coupe).
					NkMat4f ssrPrevViewProj;
					NkVec4f ssrParams;
					NkVec4f ssrParams2;
					// (08/12/2026) LES DRAPEAUX DE LA GI (Include/NkVoxelAO.glsli, NkVoxelDrapeau), EN FIN de
					// struct : .x = 0 le chemin d'avant (au bit), 1 le plan tangent geometrique des cones
					// (NK_REALISTE_GI_PLAN=1), 2 drapeau sans effet (« K », la contre-epreuve) ; .y (09/12/2026) : les
					// tranches de la carte de lumiere, 0 sans elle ; .zw libres, a zero. Remplace la rustine de -36 (le
					// drapeau dans la partie fractionnaire de voxelMax.w, l'echelle de la grille).
					NkVec4f giDrapeaux;
					// (14/12/2026, rendu-tr-socle, D4) LE PLAN DU MIROIR POUR LE CIEL (offset 1040) : xyz = normale, w
					// = d, dans la passe miroir d'un plan PBR (NkPlanarReflectionSystem, cible PBR) ; 0 ailleurs.
					// skybox.frag le lit pour retourner la direction par CE plan ; il ne retournait que Y (juste pour
					// le sol y = 0, faux pour un mur ou une porte). Lu par skybox.frag seulement ; les autres nuanceurs
					// declarent un bloc plus court. ESSAI RETIRE (mesure) : ce bloc est UN par image, partage par tous
					// les plans et ecrit a l'enregistrement ; le dernier plan (le marbre) donnait sa direction au
					// parquet et a la porte (parquet « pres » +44 %). Le plan vient desormais avec le dessin du ciel
					// (ObjectUBO, variante SkyboxMiroir, DrawSkybox). Ligne d'alors : NkVec4f planMiroir;
			};

			// L'ALLOCATION ET L'ECRITURE DOIVENT S'ACCORDER. Sans cette
			// verification, agrandir le bloc tronque la fin en silence : c'est
			// exactement ce qui est arrive en y ajoutant le ciel, et seule la
			// couleur de SOL manquait a l'ecran -- un symptome qui ne designait
			// pas sa cause.
			static_assert(sizeof(PBRCamUBO) == kPBRCamUBOSize, "PBRCamUBO a change de taille : ajuster kPBRCamUBOSize");
			PBRCamUBO cb{};
			cb.view = mCtx.camera.GetView();
			cb.proj = mCtx.camera.GetProj();
			cb.viewProj = mCtx.camera.GetViewProj();

			// Correction clip-space Z : la projection NkCamera produit un NDC Z dans
			// [-1, 1] (convention OpenGL). Vulkan ET DirectX 11/12 attendent [0, 1] —
			// sans correction, la moitie pres de la camera est silencieusement clippee
			// (Z<0) -> ecran noir (DX12) ou geometrie partiellement clippee + reflets
			// fantomes (DX11, car la proj de REFLEXION corrige deja DX, pas la principale).
			// On compose clipZ01 * proj : z_new = 0.5*z + 0.5*w. NkMat4f column-major,
			// donc m[2][2]=0.5 (m22) et m[3][2]=0.5 (m23, translation Z). Le Y-flip DX est
			// gere par le shader (output._Position.y = -y), donc on ne touche QUE Z ici.
			// OpenGL INCLUS : le backend GL force glClipControl(GL_LOWER_LEFT,
			// GL_ZERO_TO_ONE) (NkOpenglDevice.cpp) -> il attend un NDC Z en [0,1] comme
			// VK/DX, PAS le [-1,1] historique. Sans cette correction, le mapping de
			// profondeur GL est incohérent : la comparaison de profondeur devient
			// non-fiable près de la caméra (ex. la grille au sol, décalée de 2 cm,
			// était rejetée par le sol -> invisible en avant-plan sur GL alors que
			// correcte sur VK). Même famille de bug que les ombres GL.
			const auto _depthApi = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			// Metal aussi (profondeur NDC [0,1]) : il manquait, la moitie proche
			// de la scene aurait ete rognee.
			if (_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12 ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL ||
				_depthApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal) {
				NkMat4f clipZ01 = NkMat4f::Identity();
				clipZ01[2][2] = 0.5f;
				clipZ01[3][2] = 0.5f;
				cb.proj = clipZ01 * cb.proj;
				cb.viewProj = clipZ01 * cb.viewProj;
			}

			// ── TAA : jitter SUB-PIXEL de la projection ─────────────────────────
			// Suite de Halton (bases 2 et 3), 8 phases : repartition
			// low-discrepancy des positions d'echantillonnage a l'interieur du
			// pixel, bien plus uniforme qu'un tirage aleatoire sur si peu de
			// frames. Le decalage vaut au maximum un demi-pixel, donc invisible
			// frame par frame ; c'est l'accumulation du TAA qui le transforme en
			// super-echantillonnage. APRES la correction clip-Z pour que le jitter
			// s'exprime bien en NDC de la projection finale.
			// La viewProj AVANT jitter : c'est celle sur laquelle l'historique du TAA
			// est reellement stocke, TAA_Store l'ecrivant a la position PIXEL et non
			// sur la grille jittee. Elle sert a composer la reprojection du TAA.
			const NkMat4f viewProjWithoutJitter = cb.viewProj;
			bool appliedJitter = false;
			// (19/11/2026) LE MODE FILM (NkRenderFilm.h) : la gigue de la sous-image k (Halton 2, 3,
			// en pixels) et la lentille : l'oeil deplace de (ox, oy) dans le repere de la camera (spirale de Fibonacci
			// sur le disque de l'ouverture), la projection cisaillee de proj00 ox / F (et proj11 oy / F) pour que le
			// plan a la distance F de mise au point ne bouge pas. Il passe avant le TAA (coupe en mode film).
			float32 filmOx = 0.f, filmOy = 0.f;
			if (NkFilm().active && mW > 0 && mH > 0) {
				const NkRenderFilm &film = NkFilm();
				float32 gx = 0.f, gy = 0.f;
				if (film.gigue)
					NkFilmGigue(film.k, gx, gy);
				float32 sx = 0.f, sy = 0.f;
				if (film.ouverture > 0.f && film.miseAuPoint > 0.f) {
					const int32 nf = film.n > 0 ? film.n : 1;
					const int32 kf = film.k < 0 ? 0 : film.k % nf;
					const float32 rl = film.ouverture * math::NkSqrt(((float32)kf + 0.5f) / (float32)nf);
					const float32 th = 2.39996322972865f * (float32)kf;
					filmOx = rl * math::NkCos(th);
					filmOy = rl * math::NkSin(th);
					NkMat4f tv = NkMat4f::Identity();
					tv[3][0] = -filmOx;
					tv[3][1] = -filmOy;
					cb.view = tv * cb.view;
					cb.viewProj = cb.proj * cb.view;
					sx = cb.proj[0][0] * filmOx / film.miseAuPoint;
					sy = cb.proj[1][1] * filmOy / film.miseAuPoint;
				}
				NkMat4f jit = NkMat4f::Identity();
				jit[3][0] = gx * 2.f / (float32)mW + sx;
				jit[3][1] = gy * 2.f / (float32)mH + sy;
				cb.proj = jit * cb.proj;
				cb.viewProj = jit * cb.viewProj;
				appliedJitter = true;
				mRenderJitter = jit;
			}
			if (!appliedJitter && mTAAJitter && mW > 0 && mH > 0) {
				// (25/11/2026) E1 : la gigue en pixels CALCULES, sur mTAAPhases phases (8 et mW x mH sans E1)
				const uint32 gw = mRenderW > 0u ? mRenderW : mW;
				const uint32 gh = mRenderH > 0u ? mRenderH : mH;
				const uint32 n = (mTAAJitterIdx % (mTAAPhases > 0u ? mTAAPhases : 8u)) + 1u;
				float32 hx = 0.f;
				float32 hy = 0.f;
				for (uint32 i = n, f = 0; i != 0u; i >>= 1, ++f) {
					float32 w = 1.f;
					for (uint32 k = 0; k <= f; ++k)
						w *= 0.5f;
					hx += w * (float32)(i & 1u);
				}
				for (uint32 i = n, f = 0; i != 0u; i /= 3u, ++f) {
					float32 w = 1.f;
					for (uint32 k = 0; k <= f; ++k)
						w /= 3.f;
					hy += w * (float32)(i % 3u);
				}
				// Halton donne [0,1[ -> recentrer sur [-0.5, +0.5] pixel, puis
				// convertir en NDC : un pixel vaut 2/resolution en NDC.
				const float32 jx = (hx - 0.5f) * 2.f / (float32)gw;
				const float32 jy = (hy - 0.5f) * 2.f / (float32)gh;
				NkMat4f jit = NkMat4f::Identity();
				jit[3][0] = jx; // column-major : [3][*] = colonne de translation
				jit[3][1] = jy;
				cb.proj = jit * cb.proj;
				cb.viewProj = jit * cb.viewProj;
				appliedJitter = true;
				mRenderJitter = jit;
			}
			if (!appliedJitter)
				mRenderJitter = NkMat4f::Identity();

			cb.invViewProj = cb.viewProj.Inverse();
			// Memorise les matrices REELLEMENT utilisees (jitter + clip-Z compris) :
			// le TAA reprojette avec elles, et la reconstruction de position monde
			// du deferred lit une profondeur produite par cette meme projection.
			mRenderViewProj = cb.viewProj;
			mRenderProj = cb.proj; // les reflets dans l'ecran
			mRenderInvViewProj = cb.invViewProj;
			// ── LE MEME COUPLE, SANS LE JITTER (17/09/2026) ──────────────────────
			// C'est avec CELUI-LA que la reprojection du TAA se compose, parce que
			// l'historique est range a la position PIXEL et non sur la grille jittee
			// (cf. GetRenderViewProjNoJitter, et la regle ecrite en tete de
			// `pp_taa.frag.nksl`). Avec le jitter dedans, meme camera immobile, la
			// reprojection valait l'ecart entre deux jitters et l'accumulation ne
			// convergeait jamais.
			// ⚠️ L'inversion, qui coute, n'est refaite QUE si le jitter a bouge la
			// matrice : sans jitter les deux couples sont le meme, et recalculer
			// serait payer une inversion de matrice par image pour rien.
			mRenderViewProjNoJitter = viewProjWithoutJitter;
			mRenderInvViewProjNoJitter = appliedJitter ? viewProjWithoutJitter.Inverse() : cb.invViewProj;
			NkVec3f pos = mCtx.camera.GetPosition();
			NkVec3f fwd = mCtx.camera.GetForward();
			cb.camPos = {pos.x, pos.y, pos.z, mCtx.camera.GetNear()};
			if (filmOx != 0.f || filmOy != 0.f) { // la lentille du mode film : l'oeil de la sous-image
				const NkMat4f &vu = mCtx.camera.GetView();
				cb.camPos.x += vu[0][0] * filmOx + vu[0][1] * filmOy;
				cb.camPos.y += vu[1][0] * filmOx + vu[1][1] * filmOy;
				cb.camPos.z += vu[2][0] * filmOx + vu[2][1] * filmOy;
			}
			cb.camDir = {fwd.x, fwd.y, fwd.z, mCtx.camera.GetFar()};
			// (25/11/2026) E1 : la scene est rendue a la taille calculee (mW x mH sans E1)
			cb.viewportX = (float32)(mRenderW > 0u ? mRenderW : mW);
			cb.viewportY = (float32)(mRenderH > 0u ? mRenderH : mH);
			cb.time = mCtx.time;
			cb.deltaTime = mCtx.deltaTime;
			cb.iblStrength = mIBLStrength;
			// .w = UN ENVIRONNEMENT EST-IL CHARGE ? Sans lui, le shader
			// echantillonnait quand meme les cubemaps d'irradiance et de reflet
			// PAR LA NORMALE : leur contenu par defaut n'etant pas uniforme, trois
			// faces d'un cube ressortaient plus claires que les trois autres, et
			// toujours les memes quelle que soit la vue -- ce que Rihen a
			// constate, alors que Blender donne un aplat parfait sans monde
			// image. A zero, le shader prend une ambiance UNIFORME.
			// Le moteur genere TOUJOURS un ciel procedural de repli : tester la
			// seule validite de la cubemap repondait donc « oui » en permanence,
			// et l'ambiance restait directionnelle. C'est un CHOIX explicite.
			const bool hasEnv = mIBLUseEnv && mEnv && mEnv->GetIrradianceCubemap().IsValid();
			cb.iblColor = {mIBLColor.x, mIBLColor.y, mIBLColor.z, hasEnv ? 1.f : 0.f};
			// (03/12/2026) LES CUBES D'IBL STOCKENT LA VALEUR x ECHELLE (NkSkyParams::echelleStockage, contre
			// l'ecretage 8 bits d'un ciel physique) : la force de l'IBL la divise. Echelle 1 : la force d'avant, au
			// bit. (03/12/2026) ... SAUF LE CUBE DU CIEL (mSkyEnvCube, la part miroir des rugosites < 0,5) : ecrit en
			// flottant sans cette echelle, il sortait 1/echelle fois trop fort (les taches blanches du parquet de la
			// cour). Le nuanceur PBR le ramene par uCam.viewOpts.w (0 : aucune echelle, le chemin d'avant au bit).
			// NK_IBL_MIROIR_MUTATION=1 : le defaut d'avant (la contre-epreuve).
			float32 echMiroir = 0.f;
			if (hasEnv) {
				const float32 echIbl = mEnv->GetStorageScale();
				if (echIbl > 0.f && echIbl != 1.f) {
					cb.iblStrength = mIBLStrength / echIbl;
					static const bool sMiroirMutation = nkentseu::env::GetEnvVar("NK_IBL_MIROIR_MUTATION") != nullptr;
					echMiroir = sMiroirMutation ? 0.f : echIbl;
				}
			}
			cb.fogColor = {mCtx.fogColor.x, mCtx.fogColor.y, mCtx.fogColor.z, mCtx.fogDensity};
			cb.fogParams = {mCtx.fogEnabled ? 1.f : 0.f, mCtx.fogStart, mCtx.fogEnd, mCtx.fogDensity > 0.f ? 1.f : 0.f};
			// Le TEMPS est deja multiplie par la vitesse ici : le shader n'a
			// plus qu'a s'en servir comme d'un decalage, sans connaitre le vent.
			cb.fogHeight = {mCtx.fogHeightBase, mCtx.fogThickness, mCtx.fogWind, mCtx.time * mCtx.fogWindSpeed};
			// (09/11/2026) bornes de la grille voxel : lues par le nuanceur PBR
			// seulement si voxelMax.w = 1 (bornes posees par l'application).
			// (10/11/2026) la grille des sondes (sondeMax.w = mode, 0 : eteintes)
			cb.sondeMin = mSondesActives ? mSondesPremiere : NkVec4f{0.f, 0.f, 0.f, 1.f};
			cb.sondeMax = mSondesActives ? mProbesLast : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// (20/11/2026) les reflets dans l'ecran (SetSsr) ; coupes : des zeros (ssrParams.x = 0)
			cb.ssrPrevViewProj = mSsrActive ? mSsrPrevViewProj : NkMat4f::Identity();
			cb.ssrParams = mSsrActive ? mSsrParams : NkVec4f{0.f, 0.f, 0.f, 0.f};
			cb.ssrParams2 = mSsrActive ? mSsrParams2 : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// (08/12/2026) les drapeaux de la GI : NK_REALISTE_GI_PLAN (1 : le plan geometrique ; « K » :
			// 2, sans effet) ; sans la variable, des zeros (le chemin d'avant)
			{
				float32 qPlan = 0.f;
				if (const char *vp = env::GetEnvVar("NK_REALISTE_GI_PLAN"))
					if (vp[0] != 0)
						qPlan = (vp[0] == 'K' || vp[0] == 'k') ? 2.f : 1.f;
				// (09/12/2026) .y : les tranches de la carte de lumiere (Include/NkSondes.glsli) ; 0 : aucune
				// .z : le nombre de sondes de reflet (Include/NkSondesReflet.glsli) ; 0 : aucune
				// .w : 1 avec NK_SONDES_REFLET_BRUT, le reflet des sondes sans la borne de la lumiere cuite
				// (contre-epreuve)
				const char *raw = env::GetEnvVar("NK_SONDES_REFLET_BRUT");
				// (09/12/2026) .w + 2 avec NK_DIFFUS_FRESNEL_AVANT=1 : le diffus cuit garde le Fresnel a
				// l'angle de vue (kDi d'avant) au lieu de la loi du traceur (pbr.frag, contre-epreuve)
				const char *kdBefore = env::GetEnvVar("NK_DIFFUS_FRESNEL_AVANT");
				// (09/12/2026) .w + 4 x k avec NK_PBR_TERME=k (1 a 9) : la SONDE DES TERMES du PBR, l'image
				// montre un seul terme de l'eclairage (pbr.frag, la liste a la fin) ; sans la variable : 0, le chemin
				// d'avant
				const char *term = env::GetEnvVar("NK_PBR_TERME");
				// const float32 kTerm = (terme && terme[0] >= '1' && terme[0] <= '9') ? (float32)(terme[0] - '0') :
				// 0.f; (14/12/2026, rendu-tr-socle) deux chiffres : 10 = l'ALPHA de la cible miroir au pixel / 10
				// (pbr.frag, D4)
				float32 kTerm = (term && term[0] >= '1' && term[0] <= '9') ? (float32)(term[0] - '0') : 0.f;
				if (kTerm > 0.f && term[1] >= '0' && term[1] <= '9')
					kTerm = kTerm * 10.f + (float32)(term[1] - '0');
				// cb.giDrapeaux = NkVec4f{qPlan, mSondesActives ? mProbesCard : 0.f, mSondesActives ? mSondesReflets :
				// 0.f,
				//						(brut && brut[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f)};
				// (28/12/2026) .w + 512 avec NK_CONES_SOUS_SONDES=1 : la CONTRE-EPREUVE du cout des cones
				// de la grille sous les sondes (pbr.frag, sdSeules) : les cones sont traces partout, comme avant le
				// 28/12 (sejour : 26 ms -> 43 ms, image egale). Sans la variable : rien ne change. kTerm < 100 : 4
				// kTerm < 512.
				const char *conesUnder = env::GetEnvVar("NK_CONES_SOUS_SONDES");
				// cb.giDrapeaux = NkVec4f{qPlan, mSondesActives ? mProbesCard : 0.f, mSondesActives ? mSondesReflets :
				// 0.f,
				//						(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f) + 							4.f * kTerm}; (28/12/2026) avant : sans le bit 512
				// (28/12/2026) .w + 1024 avec NK_ENERGIE_AVANT=1 : la CONTRE-EPREUVE de la conservation de
				// l'energie du PBR (pbr.frag, NkPbrEnergyBefore) : la loi d'avant, au bit. La meme variable que le
				// traceur.
				const char *energyBefore = env::GetEnvVar("NK_ENERGIE_AVANT");
				// cb.giDrapeaux = NkVec4f{qPlan, mSondesActives ? mProbesCard : 0.f, mSondesActives ? mSondesReflets :
				// 0.f,
				//						(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f :
				// 0.f) + 							4.f * kTerm + (conesUnder && conesUnder[0] == '1' ? 512.f : 0.f)};
				// (28/12/2026) avant : sans le bit 1024
				cb.giDrapeaux =
					NkVec4f{qPlan, mSondesActives ? mProbesCard : 0.f, mSondesActives ? mSondesReflets : 0.f,
							(raw && raw[0] == '1' ? 1.f : 0.f) + (kdBefore && kdBefore[0] == '1' ? 2.f : 0.f) +
								4.f * kTerm + (conesUnder && conesUnder[0] == '1' ? 512.f : 0.f) +
								(energyBefore && energyBefore[0] == '1' ? 1024.f : 0.f)};
			}
			if (mVoxelAO && mVoxelAO->HasCustomBounds()) {
				const NkVoxelAOConfig &vc = mVoxelAO->GetConfig();
				const float32 vsx = (vc.maxBounds.x - vc.minBounds.x) / (float32)(vc.resX ? vc.resX : 1u);
				cb.voxelMin = {vc.minBounds.x, vc.minBounds.y, vc.minBounds.z, vsx};
				// (03/12/2026) voxelMax.w >= 2 : la grille porte ses niveaux (des cones, voir
				// NkVoxelAOSystem::Televerser) et w est l'echelle de sa radiance (giScale) ; 1 : le chemin d'avant, au
				// bit.
				const float32 wGrille = vc.levels > 0u ? (vc.giScale > 2.f ? vc.giScale : 2.f) : 1.f;
				cb.voxelMax = {vc.maxBounds.x, vc.maxBounds.y, vc.maxBounds.z, wGrille};
			} else {
				cb.voxelMin = {-10.f, -5.f, -10.f, 20.f / 64.f};
				cb.voxelMax = {10.f, 5.f, 10.f, 0.f};
			}
			// ── LE CIEL VISIBLE, evalue en temps reel par le shader Skybox ────
			// Empaquetage dense en vec4, documente ici ET dans skybox.frag.nksl :
			// les deux doivent rester d'accord.
			{
				const NkSkyParams &SP = mSkyParams;
				// 9 = cubemap : cas HDRI, l'image vient d'un fichier et ne se
				// calcule pas. Le drapeau prime sur le modele procedural.
				//
				// Valeur volontairement ELOIGNEE des identifiants de modele : ils
				// se numerotent 0, 1, 2... et continueront de grandir. Garder le
				// cubemap a 2 aurait force a le renumeroter a chaque modele
				// ajoute — et une renumerotation muette entre le C++ et un shader
				// ne se signale pas, elle se constate a l'ecran, trop tard.
				const float32 modelId = mSkyFromCubemap ? 9.f : (float32)(int32)SP.model;
				cb.skyP0 = {modelId, SP.turbidity, SP.sunIntensity, SP.sunDisc ? 1.f : 0.f};
				cb.skySunDir = {SP.sunDirection.x, SP.sunDirection.y, SP.sunDirection.z, SP.cloudSpeed};
				cb.skyTopCol = {SP.skyTop.x, SP.skyTop.y, SP.skyTop.z, SP.clouds ? 1.f : 0.f};
				cb.skyHorizonCol = {SP.horizon.x, SP.horizon.y, SP.horizon.z, SP.cloudCoverage};
				cb.skyGroundCol = {SP.ground.x, SP.ground.y, SP.ground.z, SP.cloudDensity};
				cb.skySunCol = {SP.sunColor.x, SP.sunColor.y, SP.sunColor.z, SP.cloudScale};
				cb.skyCloudCol = {SP.cloudColor.x, SP.cloudColor.y, SP.cloudColor.z, 0.f};
				// .x intensite des etoiles, .y leur densite, .z nombre de lunes.
				cb.skyP7 = {SP.starIntensity, SP.starDensity, (float32)SP.moonCount, 0.f};
				// LUNES. Le tableau est parcouru sans cas particulier : « une » et
				// « plusieurs » suivent le meme chemin.
				{
					const NkVec4f zeroA{0.f, 1.f, 0.f, 0.f}; // rayon 0 = lune eteinte
					NkVec4f mA[2] = {zeroA, zeroA};
					NkVec4f mB[2] = {{0.f, 0.f, 0.f, 0.f}, {0.f, 0.f, 0.f, 0.f}};
					for (int32 m = 0; m < NkSkyParams::kMaxMoons && m < SP.moonCount; ++m) {
						const auto &Mo = SP.moons[m];
						mA[m] = {Mo.direction.x, Mo.direction.y, Mo.direction.z, Mo.angularSize};
						mB[m] = {Mo.color.x, Mo.color.y, Mo.color.z, Mo.brightness};
					}
					cb.skyMoonA0 = mA[0];
					cb.skyMoonB0 = mB[0];
					cb.skyMoonA1 = mA[1];
					cb.skyMoonB1 = mB[1];
					cb.skyMoonPhase = {SP.moons[0].phase, SP.moons[0].manualPhase ? 1.f : 0.f, SP.moons[1].phase,
									   SP.moons[1].manualPhase ? 1.f : 0.f};
					cb.skyStars2 = {SP.starRotation, SP.shootingRate, 0.f, 0.f};

					// ── HOSEK-WILKIE : cuisson par image ─────────────────────────
					// L'interpolation complete (3 canaux x 10 valeurs x 4 blocs de
					// Bezier) coute quelques centaines de multiplications : la
					// recuire a chaque image est plus simple et plus sur qu'un cache
					// avec detection de changement, pour un cout invisible.
					if (!mSkyFromCubemap && SP.model == NkSkyModel::NK_SkyModel_Hosek) {
						NkVec3f toSun = {-SP.sunDirection.x, -SP.sunDirection.y, -SP.sunDirection.z};
						const float32 sl = std::sqrt(toSun.x * toSun.x + toSun.y * toSun.y + toSun.z * toSun.z);
						const float32 elev = sl > 1e-6f ? std::asin(toSun.y / sl) : 1.f;
						NkVec3f alb = SP.ground; // le SOL de la scene sert d'albedo : c'est lui qui renvoie

						NkHosekSkyCoeffs cur;
						// Le modele n'est pas defini sous l'horizon : on cuit au ras
						// (0,5 deg) et le FONDU ci-dessous fait la nuit.
						NkHosekCookRGB(SP.turbidity, alb, elev < 0.0087f ? 0.0087f : elev, cur);

						// ── NORMALISATION SANS OEIL ──────────────────────────────
						// Le facteur d'exposition n'est PAS regle a la main : on cuit
						// une REFERENCE (soleil a 47 deg, meme turbidite, meme albedo)
						// et on evalue sa luminance au zenith. L'echelle amene cette
						// reference a 1,0 — comme Preetham et l'atmosphere — donc
						// changer de modele ne fait pas sauter l'exposition, et le
						// cycle du jour garde sa dynamique (la reference est FIXE, le
						// ciel courant varie autour).
						const float32 kRefElev = 0.82f;
						NkHosekSkyCoeffs ref;
						NkHosekCookRGB(SP.turbidity, alb, kRefElev, ref);
						const NkVec3f zr = NkHosekEvalRGB(ref, 1.f, 1.5707963f - kRefElev);
						const float32 lumRef = 0.2126f * zr.x + 0.7152f * zr.y + 0.0722f * zr.z;
						const float32 scale = SP.sunIntensity / (lumRef > 1e-6f ? lumRef : 1e-6f);
						// Fondu crepusculaire sur ~8 deg sous l'horizon.
						const float32 fade = elev > 0.f ? 1.f : (elev < -0.14f ? 0.f : 1.f + elev / 0.14f);

						for (int32 i = 0; i < 9; i++)
							cb.skyHosekCoef[i] = {cur.coef[i].x, cur.coef[i].y, cur.coef[i].z, i == 0 ? scale : 0.f};
						cb.skyHosekRad = {cur.radiance.x, cur.radiance.y, cur.radiance.z, fade};
					}
				}
			}
			cb.viewMode = (float32)mViewMode; // 0=rendered(PBR) 1=solid/unlit (indépendant du wireframe)
			cb.matcapId = (float32)mMatcapId; // index 0..29 dans l'atlas des 30 matcaps
			// .x = 1 si une matcap PERSONNALISEE remplace l'atlas (cf. SetMatcapTexture) :
			// le shader echantillonne alors la texture entiere au lieu d'une tuile.
			// .y = LUMINOSITE DU CIEL AFFICHE. Le shader Skybox multipliait son
			// echantillon par iblStrength (0.05 par defaut) : le ciel sortait a
			// 5 % de sa luminosite, donc quasi noir, et paraissait absent alors
			// qu'il etait correctement genere. Ce sont deux grandeurs distinctes.
			// viewOpts.z = 1 si les tables LTC sont chargees (bindings 29/30) :
			// le shader bascule alors le speculaire surfacique du point
			// representatif vers l'integration LTC.
			// viewOpts.w (03/12/2026) = l'echelle de stockage des cubes d'IBL pour la part miroir du
			// cube du ciel (voir echMiroir plus haut) ; 0 sans echelle : le chemin d'avant.
			// viewOpts.x = -1 (08/12/2026) : NK_CONE_SPECULAIRE_MUTATION=1, la contre-epreuve du banc E-4 :
			// le speculaire reprend voxAO (le chemin d'avant) au lieu du cone le long de R. Sans matcap perso seulement
			// (le test du nuanceur est viewOpts.x > 0,5 pour la matcap : -1 n'y change rien).
			static const bool sConeSpecMutation = nkentseu::env::GetEnvVar("NK_CONE_SPECULAIRE_MUTATION") != nullptr;
			cb.viewOpts = {mMatcapCustom ? 1.f : (sConeSpecMutation ? -1.f : 0.f), mSkyIntensity,
						   (mLTC1Tex.IsValid() && mLTC2Tex.IsValid()) ? 1.f : 0.f, echMiroir};
			// yFlipNDC : UNIQUEMENT consommé par le SKYBOX (reconstruction du view-ray à
			// partir de vNDC). C'est l'orientation Y du VS PLEIN ÉCRAN du skybox, qui
			// n'a PAS d'inputs → le générateur HLSL ne le Y-négate PAS sur DX (il ne
			// négate que les VS 3D avec inputs+varyings). Donc le skybox se comporte
			// comme en OpenGL sur DX (NDC.y=+1 en haut, pas de flip) → yFlipNDC = -1.
			//   - Vulkan : viewport Y-flippé → top = vNDC.y = -1 → yFlipNDC = +1.
			//   - OpenGL ET DX11/DX12 : pas de flip du VS skybox → yFlipNDC = -1.
			// (Le précédent +1 pour DX supposait à tort que le skybox était Y-négaté
			// comme la 3D → HDR/skybox à l'envers sur DX. yFlipNDC ne touche QUE le
			// skybox ; les ombres au sol ne dépendent PAS de yFlipNDC.)
			// (01/12/2026) la convention est lue a UN endroit, ScreenYSign (les reflets dans l'ecran la lisent
			// aussi) ; le calcul d'avant, identique, garde ici :
			//   originAtTop = api VULKAN || METAL || DX11 || DX12 ; cb.yFlipNDC = originAtTop ? +1 : -1
			// (le commentaire ci-dessus, « DX : -1 », est d'avant la correction du 07/09/2026 : le code dit +1 sur DX.)
			cb.yFlipNDC = ScreenYSign();
			// Phase Planar Reflection : applique aussi la correction Vulkan
			// clip-space à mirrorViewProj (sinon le sampling du RT serait clippé
			// ou inversé sur Vulkan/DX). Identity en l'absence de reflet planaire.
			cb.mirrorViewProj = mCtx.mirrorViewProj;
			const auto reflApi = mDevice ? mDevice->GetApi() : ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
			if (reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Vulkan ||
				reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_Metal) {
				NkMat4f vkClip = NkMat4f::Identity();
				vkClip[2][2] = 0.5f;
				vkClip[3][2] = 0.5f;
				cb.mirrorViewProj = vkClip * cb.mirrorViewProj;
			} else if (reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX11 ||
					   reflApi == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_DX12) {
				// DX : Z-remap [-1,1]→[0,1] (comme VK) ET FLIP Y du mirrorViewProj de
				// sampling. Vérifié PAR COMPARAISON VISUELLE demo4 DX12 vs VK (caméra
				// figée NK_FIX_CAM) : SANS ce flip Y, le reflet planaire du sol échantillonne
				// la MAUVAISE région (sol au lieu du bâtiment miroir, diff lower-third ~155
				// vs VK) ; AVEC, le reflet correspond EXACTEMENT à VK (diff ~0.1). Le RT de
				// réflexion est rendu par le pipeline 3D (VS HLSL Y-négaté → RT Y-down) ; la
				// coord projetée du sol doit donc être re-flippée en Y pour adresser la bonne
				// ligne. (Le retrait précédent — commit b0d81291 — était une mauvaise
				// correction du symptôme "reflet dans l'espace", en réalité dû au HDR/skybox
				// inversé, depuis corrigé par yFlipNDC ; on rétablit donc ce flip Y.)
				NkMat4f dxClip = NkMat4f::Identity();
				dxClip[2][2] = 0.5f;
				dxClip[3][2] = 0.5f;
				// Le RT de reflexion n'est plus rendu Y-down (negation retiree) :
				// plus de re-flip. Mesure : reflet A a 278.5 et asymetrie 0.00 sur les
				// quatre dorsaux. C'etait une VRAIE compensation, elle part.
				cb.mirrorViewProj = dxClip * cb.mirrorViewProj;
			}
			// Flag isMirrorPass : lu par les shaders (Layered) pour skip le
			// shadow sampling pendant les passes miroir (les positions world
			// sont en Y inverse -> sample shadow incorrect).
			// cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, 0.f, 0.f, 0.f};
			// (09/12/2026) .y = le poids du reflet ambiant F0 x A + B (SetReflectionWeightF0, pbr.frag) ; 0 : d'avant
			// cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, mReflectionWeightF0 ? 1.f : 0.f, 0.f, 0.f};
			// (09/12/2026) .z = 1 avec NK_REFLET_PLAN_SOUS_HORIZON=1 : le reflet plan garde ses prises sous
			// l'horizon du plan (le chemin d'avant, la contre-epreuve ; pbr.frag, NkRefletPlanLire)
			const char *belowHorizon = env::GetEnvVar("NK_REFLET_PLAN_SOUS_HORIZON");
			cb.reflectionFlags = {mPendingMirrorActive ? 1.f : 0.f, mReflectionWeightF0 ? 1.f : 0.f,
								  (belowHorizon && belowHorizon[0] == '1') ? 1.f : 0.f, 0.f};
			// (14/12/2026, rendu-tr-socle, D4) ESSAI RETIRE : le plan de la passe dans le bloc camera (partage par tous
			// les plans d'une image, voir PBRCamUBO). Le plan vient avec le dessin du ciel : DrawSkybox. Texte d'alors
			// :
			// {
			// 	static const bool sSkyBefore = env::GetEnvVar("NK_MIROIR_CIEL_AVANT") != nullptr;
			// 	cb.planMiroir = (mPendingMirrorActive && mPendingMirrorPlan && !sSkyBefore) ? mPendingClipPlane
			// 																			 : NkVec4f{0.f, 0.f, 0.f, 0.f};
			// }
			// Phase Planar Reflection fix : ecrire dans le bon UBO selon le mode.
			// Sans cette redirection, Flush principal (qui suit FlushIntoRT)
			// ecrasait le UBO main avec reflectionFlags=0 + view=real, perdant
			// l'etat mirror.
			if (mPendingMirrorActive) {
				if (mFrameSlot < mUBOCameraMirrorRing.Size())
					mDevice->WriteBuffer(mUBOCameraMirrorRing[mFrameSlot], &cb, sizeof(cb));
			} else {
				if (mFrameSlot < mUBOCameraRing.Size())
					mDevice->WriteBuffer(mUBOCameraRing[mFrameSlot], &cb, sizeof(cb));
			}

			// Lights UBO
			// ── EXTENSION DU BLOC (2026-08-09), et POURQUOI cette forme ────────
			// `extra` est ajoute EN QUEUE, apres count/_p — jamais avant : les
			// AUTRES shaders (Skin, Layered, CarPaint...) declarent l'ancien bloc
			// et liront toujours `count` au meme decalage ; un bloc plus court
			// ignore simplement les octets qui suivent. Cote pbr.frag, les trois
			// remplisseurs sont des SCALAIRES (`_pad0.._pad2`), pas un tableau :
			// en std140 un tableau d'int a un pas de 16 octets (48 au lieu de 12)
			// et `extras` aurait ete lu 48 octets trop loin — le piege exact qui
			// a fait echouer (et reverter) la tentative precedente.
			struct LightsBlock {
					NkVec4f pos[32], color[32], dir[32], angles[32];
					int32 count, _p[3];
					// .x = loi d'attenuation (0 heritee, 1 physique 1/d² fenetree)
					// .y = largeur surfacique (m)  .z = hauteur (m)  .w reserve
					NkVec4f extra[32];
			} lb{};

			static_assert(offsetof(LightsBlock, extra) == 4 * 32 * 16 + 16,
						  "LightsBlock.extra doit suivre count+12 octets : le shader "
						  "le lit a cet offset exact (scalaires _pad0.._pad2)");

			lb.count = (int32)mCtx.lights.Size();
			for (int32 i = 0; i < lb.count && i < 32; i++) {
				auto &l = mCtx.lights[i];
				lb.pos[i] = {l.position.x, l.position.y, l.position.z, (float32)l.type};
				// EN LOI PHYSIQUE, L'INTENSITE EST UNE PUISSANCE EN WATTS (comme
				// Blender) : convertie ICI en intensite radiante selon la geometrie
				// de l'emetteur, pour que « 1000 W » eclaire pareil dans les deux
				// logiciels. Sans cette normalisation, la loi 1/d² etait juste mais
				// inutilisable — une intensite reglee a l'oeil pour la loi heritee
				// (~8) ne represente presque aucune energie en 1/d² (mesure par
				// capture : scene quasi noire).
				//   ponctuelle : I = P / 4π   (toute la sphere)
				//   spot       : I = P / (2π(1-cos θext)) (l'energie reste dans le cone)
				//   surfacique : I = P / π    (emetteur lambertien, approximation
				//                ponctuelle en attendant LTC)
				// La directionnelle n'attenue pas : la loi ne la concerne pas.
				// (21/12/2026) la conversion vit dans NkLightLaw.h : le rebond la lit aussi
				const float32 inten = NkLumiereIntensite(l);
				lb.color[i] = {l.color.x, l.color.y, l.color.z, inten};
				lb.dir[i] = {l.direction.x, l.direction.y, l.direction.z, l.range};
				// angles : .x = cos(inner), .y = cos(outer) (precompute pour le shader),
				// .z = castShadow flag, .w = cookieIdx (-1 = pas de cookie).
				const float deg2rad = 3.14159265f / 180.f;
				// (17/11/2026, temps-reel-realiste) SONDE NK_OMBRE_SOLEIL_OFF=1 : les lumieres DIRECTIONNELLES ne
				// consultent plus la carte d'ombre (diagnostic du soleil qui n'entre pas dans le sejour de l'archviz :
				// separe « la lumiere n'arrive pas » de « la carte d'ombre la bloque »). Absente : rien ne change.
				static int32 sSunShadowOff = -1;
				if (sSunShadowOff < 0) {
					const char *v = env::GetEnvVar("NK_OMBRE_SOLEIL_OFF");
					sSunShadowOff = (v && v[0] == '1') ? 1 : 0;
				}
				const bool castsShadow =
					l.castShadow && !(sSunShadowOff == 1 && l.type == NkLightType::NK_LightType_Directional);
				lb.angles[i] = {std::cos(l.innerAngle * deg2rad), std::cos(l.outerAngle * deg2rad),
								(float32)castsShadow, (float32)l.cookieIdx};
				// Enfin televersees : la loi d'attenuation choisie ET les dimensions
				// de la surfacique (le panneau les exposait, le fichier les gardait,
				// le GPU ne les voyait jamais — defaut n°3 du carnet).
				// .w = TAILLE DE LA SOURCE pour le lobe speculaire (T31) : rayon
				// angulaire (rad) pour la directionnelle, rayon (m) pour la
				// ponctuelle et le projecteur ; 0 pour la surfacique, dont le
				// panneau elargit deja le reflet. Borne a >= 0 : une taille
				// negative n'a pas de sens et retrecirait le lobe.
				float32 sourceSize = 0.f;
				if (l.type == NkLightType::NK_LightType_Directional)
					sourceSize = l.sunAngularRadius;
				else if (l.type == NkLightType::NK_LightType_Point || l.type == NkLightType::NK_LightType_Spot)
					sourceSize = l.sourceRadius;
				if (!(sourceSize > 0.f))
					sourceSize = 0.f;
				lb.extra[i] = {(float32)l.attenuationMode, l.areaWidth, l.areaHeight, sourceSize};
			}
			if (mFrameSlot < mUBOLightsRing.Size())
				mDevice->WriteBuffer(mUBOLightsRing[mFrameSlot], &lb, sizeof(lb));
		}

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
			const bool ssrGeoRetenir = mSsrGeoActive && !mPendingMirrorActive;
			if (!mPendingMirrorActive) {
				mSsrGeoObjects.Clear(); // ceux d'une image d'avant ne servent jamais
				if (ssrGeoRetenir)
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
						++sMiroirDessins;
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
					ob.wetParams.w = dc.detailStrength > 0.f ? dc.detailStrength : 0.f;
				}

				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
				if (ssrGeoRetenir) {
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
					ob.wetParams.w = dc.detailStrength > 0.f ? dc.detailStrength : 0.f;
				}
				NkBufferHandle ubo = mUBOObjectPool[mFrameSlot][mObjectDrawIdx];
				NkDescSetHandle os = mObjectSetPool[mFrameSlot][mObjectDrawIdx];
				if (ubo.IsValid())
					mDevice->WriteBuffer(ubo, &ob, sizeof(ob), 0);
				if (os.IsValid())
					cmd->BindDescriptorSet(os, 1);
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
					// precedent — on le remet.
					cmd->BindGraphicsPipeline(mPBRBlendPipeline);
					if (os.IsValid())
						cmd->BindDescriptorSet(os, 1);
					if (matInst && mMat)
						mMat->BindInstanceSetOnly(cmd, matInst);
				}
				// (06/12/2026) L'EAU EN DEUX PASSES (NkMaterialInstance::SetEauDeuxPasses) : le meme
				// maillage, d'abord EauTransmission (le fond filtre par canal), puis EauSurface (le reflet ajoute). Une
				// instance sans la demande, ou un pipeline manquant : le dessin d'avant ci-dessous, inchange.
				if (ownBlend && mMat->InstanceWaterTwoPasses(matInst) && mMat->BindEauPasse(cmd, matInst, 0)) {
					for (int32 passe = 0; passe < 2; ++passe) {
						if (passe == 1 && !mMat->BindEauPasse(cmd, matInst, 1))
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
		// la silhouette — cube comme sphere. Technique de Guilty Gear / du
		// modificateur Solidify de Blender.
		//
		// Pourquoi pas dans le fragment : un trait EPAIS n'est pas une donnee
		// disponible au fragment. Les trois formules essayees le 12 aout
		// echouaient (cf. toon.frag.nksl) — « 1 - N.V > seuil » noircit une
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
			// n'est visible la ou l'objet lui-meme se dessine — seul le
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
			// ObjBlock std140 (224 octets) — layout commun aux deux chemins (binding 1).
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
					// Frustum cull par BATCH — mêmes règles que le chemin
					// fallback ci-dessous (pas en miroir, shadow non affectée).
					if (!mPendingMirrorActive) {
						mCullStats.instancedBatches++;
						if (!mCtx.camera.IsAABBVisible(dc.aabb)) {
							mCullStats.instancedCulled++;
							continue;
						}
					} else if (mPendingMirrorPlan && !MirrorWithoutCull() && !AABBNonRenseignee(dc.aabb)) {
						// la passe miroir de la cible PBR : l'etendue reflechie du lot
						++sMiroirDessins;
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
					++sMiroirDessins;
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
						NkSkinObjTail peau; // (16/10/2026) couches et zones de la peau
				} ob{};

				static_assert(sizeof(ObjB) == 304, "ObjB std140 skinned");
				static_assert(sizeof(ObjB) <= kObjectUBOBytes, "ObjB doit tenir dans le pool");

				ob.m = dc.transform;
				ob.nm = dc.transform.Inverse().Transpose();
				ob.tint = {dc.tint.x, dc.tint.y, dc.tint.z, dc.alpha};
				ob.subsurfaceColor = NkVec4f{1.f, 1.f, 1.f, 1.f};
				ob.shadowOverrides = NkVec4f{1.f, 0.f, 1.f, 0.f};
				ob.peau =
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
				// ne bind donc pas le pipeline PBR du materiau ici — uniquement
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
								NkSkinObjTail peau; // (16/10/2026) couches et zones de la peau
						} sob{};

						static_assert(sizeof(ObjB2) == 304, "ObjB2 std140 skinned");
						static_assert(sizeof(ObjB2) <= kObjectUBOBytes, "ObjB2 doit tenir dans le pool");

						sob.m = dc.transform;
						sob.nm = dnm;
						// (16/10/2026) Les couches viennent du draw (l'etat du patient), les
						// zones du materiau DE CE sous-maillage (son atlas).
						sob.peau = NkSkinTail(dc.skin, sInst);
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
			// Faces (fill translucide) — pipeline triangles.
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
			// Points (marqueurs de vertices) — pipeline POINT SPRITE écran-constant.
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

			// ── 0. TRIANGLES debug pleins (surlignage de faces) — AVANT les lignes,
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
			NkTextureHandle bind = tex.IsValid() ? tex : mResources->GetWhiteTex();
			NkSamplerHandle samp = mResources->GetSamplerLinearRepeat();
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

		// ── Batch d'aretes n-gon — RING PAR FRAME EN VOL ──────────────────────────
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
