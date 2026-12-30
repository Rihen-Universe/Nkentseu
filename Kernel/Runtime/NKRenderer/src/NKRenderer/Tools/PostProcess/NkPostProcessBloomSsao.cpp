/**
 * @file NkPostProcessBloomSsao.cpp
 * @brief NkPostProcessStack : passes de halo lumineux (bloom) et d'occlusion ambiante (SSAO).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkPostProcessStack.h"
#include "NKCore/Text/NkSnprintf.h"
#include <cstdlib>
#include <cstdio>
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h" // NkOffscreenStoredIsBottomUp : la regle de stockage
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h"	  // (17/11/2026) TAA v2 / v1 (NK_TAA_V1)
#include "NKPlatform/NkEnv.h" // (24/12/2026) NK_FUITE_REDIM, la contre-epreuve de la liberation au redimensionnement
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"   // (02/12/2026) RunTAAUInPass sans atof ni atoi
#include "NKRenderer/Tools/PostProcess/NkPostChoice.h" // (02/12/2026) D1 et D2 : configuration contre variable
#include "NKMemory/NkUtils.h" // (02/12/2026) memory::NkMemCopy (RunTAAUInPass, sans memcpy)
#include "NKRenderer/Tools/PostProcess/NkEtalonnage.h"		// (15/12/2026, A1-bis) kNkOutputGammaSrgb
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h"		// (19/11/2026) l'exposition automatique du mode film
#include "NKRenderer/Tools/PathTracer/NkSondesIrradiance.h" // NkSdToHalf : la table de l'etalonnage en RGBA16F
#include "NKPlatform/NkEnv.h"

#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		// ── Phase H.2 : sub-passes bloom multi-pass ──────────────────────────────
		// Le RenderGraph ouvre la passe (color attachment = mip cible) avant
		// l'appel, et la ferme apres. On ne fait QUE bind pipeline + descriptor
		// + push constants + draw fullscreen quad.

		// Phase H.2 : pool rotatif de descriptor sets pour les sub-passes bloom.
		// Vulkan interdit d'updater un descriptor pendant qu'un draw precedent
		// l'utilise. Chaque sub-pass prend un set frais via ce helper.
		static NkDescSetHandle NextBloomSet(NkDescSetHandle (&pool)[33], int &cursor) {
			NkDescSetHandle h = pool[cursor % 33];
			cursor++;
			return h;
		}

		void NkPostProcessStack::DrawBloomDownPass(NkICommandBuffer *cmd, NkTextureHandle src, uint32 srcW, uint32 srcH,
												   float threshold) {
			if (!cmd || !mPipeBloomDown.IsValid() || !src.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			NkDescSetHandle set = NextBloomSet(mBloomSets, mBloomSetCursor);
			if (!set.IsValid())
				return;

			mDevice->BindTextureSampler(set, 0, src, samp);
			cmd->BindGraphicsPipeline(mPipeBloomDown);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float invW, invH, threshold, yFlipUV;
			} pc;

			pc.invW = srcW > 0 ? 1.0f / (float)srcW : 0.f;
			pc.invH = srcH > 0 ? 1.0f / (float)srcH : 0.f;
			pc.threshold = threshold;
			// Sub-passes bloom : NE PAS flipper en GL (FBO custom = Y-up storage
			// natif). Sinon bloomMip storage decale par rapport au HDR storage
			// -> tonemap sample bloom et HDR a des conventions differentes ->
			// bloom mal positionne. En VK le storage est Y-down natif, flip OK.
			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
									mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal); // Metal = conventions VK
			pc.yFlipUV = isVK ? -1.f : +1.f;
			// ── CE SIGNE EST MESURE, PAS SEULEMENT HERITE (17/09/2026) ───────────
			// Ce site porte l'ancienne forme `isVK ? -1 : +1` avec un `isVK` qui
			// vaut `api == VULKAN`, donc +1 sur DX et GL. La regle ecrite une fois
			// (`NkOffscreenStoredIsBottomUp`) prescrirait -1 sur DX. Mesure du
			// centre de masse vertical de ce que le bloom AJOUTE, objet decentre
			// vers le haut (source a y = 46, miroir a y = 194) :
			//     DX11   defaut 81,9   |  +1 -> 81,9  |  -1 -> 174,5
			//     OpenGL defaut 81,3   |  +1 -> 81,3  |  -1 -> 175,0
			// Le halo est du BON COTE au defaut, et -1 le retourne. **La valeur en
			// place est donc juste, et la regle generale la casserait** -- comme
			// pour `RunTAAInPass`. Ne pas « harmoniser » sans remesurer.
			// Levier de mutation, lu UNE FOIS (ces passes tournent onze fois par
			// image : un getenv par appel se paierait) et inerte sans la variable.
			{
				static int sMutInit = 0;
				static float32 sMut = 0.f;
				if (!sMutInit) {
					sMutInit = 1;
					const char *vmut = std::getenv("NK_TEMPOREL_BLOOM_YSIGN");
					if (vmut && vmut[0])
						sMut = (float32)std::atof(vmut);
				}
				if (sMut != 0.f)
					pc.yFlipUV = sMut;
			}
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);

			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		void NkPostProcessStack::DrawBloomUpPass(NkICommandBuffer *cmd, NkTextureHandle src, uint32 srcW, uint32 srcH,
												 float strength) {
			if (!cmd || !mPipeBloomUp.IsValid() || !src.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			NkDescSetHandle set = NextBloomSet(mBloomSets, mBloomSetCursor);
			if (!set.IsValid())
				return;

			mDevice->BindTextureSampler(set, 0, src, samp);
			cmd->BindGraphicsPipeline(mPipeBloomUp);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float invW, invH, strength, yFlipUV;
			} pc;

			pc.invW = srcW > 0 ? 1.0f / (float)srcW : 0.f;
			pc.invH = srcH > 0 ? 1.0f / (float)srcH : 0.f;
			pc.strength = strength;
			// Sub-passes bloom : pas de flip en GL (cf. DrawBloomDownPass).
			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
									mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal); // Metal = conventions VK
			pc.yFlipUV = isVK ? -1.f : +1.f;
			// ── CE SIGNE EST MESURE, PAS SEULEMENT HERITE (17/09/2026) ───────────
			// Ce site porte l'ancienne forme `isVK ? -1 : +1` avec un `isVK` qui
			// vaut `api == VULKAN`, donc +1 sur DX et GL. La regle ecrite une fois
			// (`NkOffscreenStoredIsBottomUp`) prescrirait -1 sur DX. Mesure du
			// centre de masse vertical de ce que le bloom AJOUTE, objet decentre
			// vers le haut (source a y = 46, miroir a y = 194) :
			//     DX11   defaut 81,9   |  +1 -> 81,9  |  -1 -> 174,5
			//     OpenGL defaut 81,3   |  +1 -> 81,3  |  -1 -> 175,0
			// Le halo est du BON COTE au defaut, et -1 le retourne. **La valeur en
			// place est donc juste, et la regle generale la casserait** -- comme
			// pour `RunTAAInPass`. Ne pas « harmoniser » sans remesurer.
			// Levier de mutation, lu UNE FOIS (ces passes tournent onze fois par
			// image : un getenv par appel se paierait) et inerte sans la variable.
			{
				static int sMutInit = 0;
				static float32 sMut = 0.f;
				if (!sMutInit) {
					sMutInit = 1;
					const char *vmut = std::getenv("NK_TEMPOREL_BLOOM_YSIGN");
					if (vmut && vmut[0])
						sMut = (float32)std::atof(vmut);
				}
				if (sMut != 0.f)
					pc.yFlipUV = sMut;
			}
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);

			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		// ── Phase H.3 : SSAO sub-pass (v1 « Alchemy », 2026-08-09) ──────────────
		// Le RG appelle cette methode dans une pass deja ouverte (color attachment
		// = ssaoTex transient R8_UNORM, depthSrc = mainDepth transient).
		// On bind le depth comme sampler au binding=0 et draw fullscreen triangle.
		void NkPostProcessStack::DrawSSAOPass(NkICommandBuffer *cmd, NkTextureHandle depthSrc, uint32 ssaoW,
											  uint32 ssaoH, const NkSSAOFrame &frame) {
			if (!cmd || !mPipeSSAO.IsValid() || !depthSrc.IsValid())
				return;

			// NEAREST, pas linear : un sampler lineaire sur de la profondeur
			// INVENTE des profondeurs intermediaires aux silhouettes — la
			// position monde reconstruite y devient un point qui n'existe
			// nulle part, et la normale croisee part en vrille.
			NkSamplerHandle samp = mResources ? mResources->GetSamplerNearestClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			// Reutilise le pool rotatif bloom (a renommer en pool generic PP plus
			// tard) — depth bound au binding=0 du set frais.
			NkDescSetHandle set = mBloomSets[mBloomSetCursor % kBloomDescSets];
			mBloomSetCursor++;
			if (!set.IsValid())
				return;

			mDevice->BindTextureSampler(set, 0, depthSrc, samp);
			cmd->BindGraphicsPipeline(mPipeSSAO);
			cmd->BindDescriptorSet(set, 0);

			// ── Conventions Y PAR BACKEND — les memes que le TAA, qui les a
			// MESUREES a l'ecran (cf. RunTAAInPass) :
			//   yFlipUV  (VS) : orientation de la cible lue/ecrite. VK -1, GL/DX +1.
			//   ndcYSign (FS) : signe reliant vUV.y au NDC Y pour reconstruire la
			//                   position depuis la profondeur. DX +1, GL/VK -1.
			//                   (22/12/2026 : PERIME pour DX, -1 partout ; voir pc.p1[1] plus bas)
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GraphicsApi_OpenGL;
			const bool isVK = (api == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
							   api == NkGraphicsApi::NK_GraphicsApi_Metal); // Metal = conventions VK
			const bool isDX = (api == NkGraphicsApi::NK_GraphicsApi_DX11 || api == NkGraphicsApi::NK_GraphicsApi_DX12);

			// Miroir exact du bloc push_constant des shaders (128 octets).
			struct PC {
					float32 invViewProj[16];
					float32 camPos[4]; // .w = focalY
					float32 camFwd[4]; // .w = aspect
					float32 p0[4];	   // invResW, invResH, rayonMonde, intensite
					float32 p1[4];	   // yFlipUV, ndcYSign, biaisMonde, orthoFlag
			} pc;

			static_assert(sizeof(PC) == 128, "PC SSAO doit faire 128 octets (pipeline + shaders)");

			memcpy(pc.invViewProj, &frame.invViewProj, sizeof(pc.invViewProj));
			pc.camPos[0] = frame.camPos.x;
			pc.camPos[1] = frame.camPos.y;
			pc.camPos[2] = frame.camPos.z;
			pc.camPos[3] = frame.focalY;
			pc.camFwd[0] = frame.camFwd.x;
			pc.camFwd[1] = frame.camFwd.y;
			pc.camFwd[2] = frame.camFwd.z;
			pc.camFwd[3] = frame.aspect > 0.f ? frame.aspect : 1.f;
			pc.p0[0] = ssaoW > 0 ? 1.0f / (float32)ssaoW : 0.f;
			pc.p0[1] = ssaoH > 0 ? 1.0f / (float32)ssaoH : 0.f;
			// Rayon et biais en METRES (v1) — plus le rayon UV de la v0 : la
			// meme config donne la meme AO quelle que soit la distance camera.
			pc.p0[2] = mCfg.ssaoRadius > 0.f ? mCfg.ssaoRadius : 0.5f;
			pc.p0[3] = mCfg.ssaoIntensity < 0.f ? 0.f : mCfg.ssaoIntensity;
			pc.p1[0] = isVK ? -1.f : +1.f;
			// (02/12/2026, D2) |p1.x| = 2 : la lecture au centre du texel de profondeur (pp_ssao.frag.nksl,
			// NkCentreTexel) ; le VS ne lit que le signe. 1 : le calcul d'avant (un exe d'avant pousse +-1).
			if (NkSsaoCentreTexel(env::GetEnvVar("NK_SSAO_CENTRE_TEXEL"), mCfg.ssaoCentreTexel))
				pc.p1[0] *= 2.f;
			// pc.p1[1] = isDX ? +1.f : -1.f; // (avant le 23/12/2026)
			// (22/12/2026) ndcYSign = -1 SOUS DX AUSSI. Le +1 de DX date du temps ou le generateur HLSL
			// niait Y en sortie du nuanceur de sommets (voir le TAA, plus bas : « calibres au temps ou le generateur
			// HLSL niait Y »). Il ne le nie plus : la profondeur DX est stockee origine en HAUT, comme sous Vulkan, et
			// +1 reconstruisait le MIROIR du monde (reflechi par le plan horizontal de la camera). La SSAO classique ne
			// le voit pas (elle ne depend que de la geometrie relative : invariante par isometrie), l'ombre de contact
			// si : ses rayons montent selon l'axe Y DU MONDE. Mesure (sans carte) : sous DX11 WARP, la normale du sol
			// reconstruite pointait vers le bas (sonde 1 : 0,15 de pas valides sur le sol, 0,13 au calcul numpy du
			// miroir, 0,99 avec -1) ; le contact tombait sur le bas de la boule au lieu du sol (outils/simuler_33.py :
			// avec +1, recouvrement 0,40 du defaut DX et 0,04 de Vulkan ; avec -1, 0,52 de Vulkan). Vulkan et OpenGL :
			// -1, inchanges. NK_SSAO_NDCY : le signe impose (mesure, contre-epreuve ; NK_SSAO_NDCY=1 rend l'ancien DX).
			// Absente : -1.
			pc.p1[1] = -1.f;
			(void)isDX;
			{
				float32 signeImpose = 0.f;
				if (NkReadSignedReal(env::GetEnvVar("NK_SSAO_NDCY"), signeImpose) && signeImpose != 0.f)
					pc.p1[1] = signeImpose;
			}
			pc.p1[2] = mCfg.ssaoBias > 0.f ? mCfg.ssaoBias : 0.025f;
			pc.p1[3] = frame.ortho ? 1.f : 0.f;
			// (22/12/2026) L'OMBRE DE CONTACT (NkPostConfig::contact) : la meme passe, a ses propres rayon,
			// biais et force, quand la SSAO est eteinte (la passe ne tourne alors que pour elle : NkRendererImpl,
			// hasSSAO). La SSAO allumee garde ses valeurs, au bit. NK_OMBRE_CONTACT_RAYON, _BIAIS, _FORCE : les leviers
			// de la mesure.
			if (NkContactShadow(env::GetEnvVar("NK_OMBRE_CONTACT"), mCfg.ssao, mCfg.contact)) {
				const float32 r = NkContactShadowSetting(env::GetEnvVar("NK_OMBRE_CONTACT_RAYON"), mCfg.contactRadius);
				pc.p0[2] = r > 0.01f ? r : 0.01f;
				pc.p0[3] = NkContactShadowSetting(env::GetEnvVar("NK_OMBRE_CONTACT_FORCE"), mCfg.contactForce);
				// pc.p1[2] = NkContactShadowSetting(env::GetEnvVar("NK_OMBRE_CONTACT_BIAIS"), mCfg.contactBiais); //
				// (s31a) (s31b) p1.z <= -1 : le mode « contact » du shader (pp_ssao.frag.nksl : seuls les occludeurs
				// qui font face comptent ; la SSAO generique assombrissait tous les plis de la piece, que le traceur
				// n'assombrit pas)
				pc.p1[2] = -1.f - NkContactShadowSetting(env::GetEnvVar("NK_OMBRE_CONTACT_BIAIS"), mCfg.contactBiais);
				// NK_OMBRE_CONTACT_FACE=0 : le poids 1 (la SSAO a petit rayon de s31a), outil de mesure
				const char *face = env::GetEnvVar("NK_OMBRE_CONTACT_FACE");
				if (face && face[0] == '0' && face[1] == '\0')
					pc.p1[2] = -pc.p1[2] - 1.f;
			}
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);

			cmd->Draw(3, 1, 0, 0);
		}

		// ── Phase H.5b : SSAO Blur sub-pass (denoise) ───────────────────────────
		void NkPostProcessStack::DrawSSAOBlurPass(NkICommandBuffer *cmd, NkTextureHandle aoSrc, uint32 ssaoW,
												  uint32 ssaoH) {
			DrawSSAOBlurPass(cmd, aoSrc, NkTextureHandle{}, ssaoW, ssaoH);
		}

		// (22/12/2026) avec la profondeur : voir l'en-tete et pp_ssaoblur.frag.nksl
		void NkPostProcessStack::DrawSSAOBlurPass(NkICommandBuffer *cmd, NkTextureHandle aoSrc,
												  NkTextureHandle depthSrc, uint32 ssaoW, uint32 ssaoH) {
			if (!cmd || !mPipeSSAOBlur.IsValid() || !aoSrc.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkSamplerHandle sampP = mResources ? mResources->GetSamplerNearestClamp() : NkSamplerHandle{};
			if (!sampP.IsValid())
				return;

			// NkDescSetHandle set = mBloomSets[mBloomSetCursor % kBloomDescSets]; //
			// mBloomSetCursor++;
			NkDescSetHandle set = mSSAOBlurSets[mSSAOBlurSetCursor % kSSAOBlurDescSets];
			mSSAOBlurSetCursor++;
			if (!set.IsValid())
				return;

			mDevice->BindTextureSampler(set, 0, aoSrc, samp);
			// le binding 1 est toujours lie : la profondeur, ou l'occlusion elle-meme (jamais lue alors : pc._pad = 0)
			mDevice->BindTextureSampler(set, 1, depthSrc.IsValid() ? depthSrc : aoSrc, sampP);
			cmd->BindGraphicsPipeline(mPipeSSAOBlur);
			cmd->BindDescriptorSet(set, 0);

			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Vulkan ||
									mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_Metal); // Metal = conventions VK

			struct PC {
					float invW, invH, yFlipUV, _pad;
			} pc;

			pc.invW = ssaoW > 0 ? 1.0f / (float)ssaoW : 0.f;
			pc.invH = ssaoH > 0 ? 1.0f / (float)ssaoH : 0.f;
			pc.yFlipUV = isVK ? -1.f : +1.f;
			// Levier de mutation, lu UNE FOIS, inerte sans la variable : il sert a
			// prouver que le critere du centre de masse teste BIEN ce signe.
			{
				static int sMutInit = 0;
				static float32 sMut = 0.f;
				if (!sMutInit) {
					sMutInit = 1;
					const char *vmut = std::getenv("NK_TEMPOREL_SSAO_YSIGN");
					if (vmut && vmut[0])
						sMut = (float32)std::atof(vmut);
				}
				if (sMut != 0.f)
					pc.yFlipUV = sMut;
			}
			pc._pad = 0.f;
			// le flou qui respecte la profondeur, sous l'ombre de contact seulement ;
			// NK_OMBRE_CONTACT_FLOU=0 : le flou d'avant sous l'ombre de contact (levier de mesure)
			if (depthSrc.IsValid() && NkContactShadow(env::GetEnvVar("NK_OMBRE_CONTACT"), mCfg.ssao, mCfg.contact)) {
				const char *blur = env::GetEnvVar("NK_OMBRE_CONTACT_FLOU");
				if (!(blur && blur[0] == '0' && blur[1] == '\0'))
					pc._pad = 1.f;
				// (23/12/2026) SOUS DX, LA PROFONDEUR EST LUE AU POINT MIROIR DE L'OCCLUSION. Les deux passes
				// plein ecran (SSAO, ce flou) gardent yFlipUV = +1 sous DX et le HLSL ne retourne rien : la SSAO ecrit
				// l'occlusion en miroir de la profondeur, ce flou la relit en miroir (elle redevient droite pour le
				// compositing), mais lit la profondeur, rendue par la geometrie a l'endroit, aux MEMES coordonnees :
				// ses poids venaient du point miroir (au contact de la boule, un mur lisse : des poids gaussiens, le
				// flou d'avant ; les profils de WARP s33c et de Vulkan NK_OMBRE_CONTACT_FLOU=0 sont egaux ligne a
				// ligne, outils/juger_36b.py : le creux a 455 au lieu de 452). 2 = le flou qui respecte la profondeur
				// ET la lit en miroir (pp_ssaoblur.frag.nksl, NkProfFlou). Vulkan et Metal (les deux retournees) et
				// OpenGL (la profondeur retournee par flip_vert_y, comme l'occlusion) : 1, inchanges.
				// NK_OMBRE_CONTACT_FLOU_MIROIR=0 : 1 sous DX aussi (l'avant, la contre-epreuve).
				const bool isDXf = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX11 ||
											   mDevice->GetApi() == NkGraphicsApi::NK_GraphicsApi_DX12);
				const char *miroir = env::GetEnvVar("NK_OMBRE_CONTACT_FLOU_MIROIR");
				const bool miroirOff = miroir && miroir[0] == '0' && miroir[1] == '\0';
				if (pc._pad > 0.5f && isDXf && !miroirOff)
					pc._pad = 2.f;
			}
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);

			cmd->Draw(3, 1, 0, 0);
		}
	} // namespace renderer
} // namespace nkentseu
