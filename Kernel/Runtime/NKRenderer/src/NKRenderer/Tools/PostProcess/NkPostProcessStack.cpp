/**
 * @file NkPostProcessStack.cpp
 * @brief NKRenderer v5.0
 *        Post-processing : ACES tonemap (D.4b), FXAA 3.11, dual-Kawase bloom, SSAO.
 * @details État courant D.4b : tonemap ACES wire bout-en-bout (shader compile via
 *          NkShaderLibrary, pipeline avec descriptor set, RunTonemap bind input HDR
 *          et drawe un fullscreen quad). Bloom/SSAO/FXAA pipelines existent mais leur
 *          shader n'est pas encore wire : ils tomberont a no-op tant que la config
 *          les active.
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
#include "NKRenderer/Tools/PostProcess/NkColorGrading.h"		// (15/12/2026, A1-bis) kNkOutputGammaSrgb
#include "NKRenderer/Tools/PostProcess/NkRenderFilm.h"		// (19/11/2026) l'exposition automatique du mode film
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h" // NkSdToHalf : la table de l'etalonnage en RGBA16F
#include "NKPlatform/NkEnv.h"

#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		// =========================================================================
		// SHADERS GLSL EMBARQUÉS : référence complète pour intégration future
		// =========================================================================

		// Vertex shader fullscreen OpenGL-natif. NkMeshSystem::GetQuad() fournit
		// un quad NDC dans [-1,1] avec UV attribut a location 3 (NkVertex3D layout).
		// Stride 56 : pos(12) normal(12) tangent(12) uv(8) uv2(8) color(4).
		static const char *kFullscreenVS_GL = R"GLSL(
#version 460 core
layout(location=0) in vec3 aPos;
layout(location=3) in vec2 aUV;
layout(location=0) out vec2 vUV;
void main() {
    vUV = aUV;
    gl_Position = vec4(aPos.xy, 0.0, 1.0);
}
)GLSL";

		// ACES Filmic Tonemap (Krzysztof Narkowicz). Push constants emules en GL via
		// uniform vec4 _PushConstants[N] (cf. convention NkOpenglCommandBuffer).
		// Layout PC = (exposure, gamma, vignetteIntensity, saturation) sur 16 bytes => N=1.
		static const char *kTonemapFS_GL = R"GLSL(
#version 460 core
layout(location=0) in vec2 vUV;
layout(location=0) out vec4 oColor;
layout(binding=0) uniform sampler2D uHDR;
// PC[0] = (exposure, gamma, vignetteIntens, saturation)
// PC[1] = (bloomStrength, bloomThreshold, invWidth, invHeight)
uniform vec4 _PushConstants[2];
vec3 ACESFilm(vec3 x) {
    const float a=2.51,b=0.03,c=2.43,d=0.59,e=0.14;
    return clamp((x*(a*x+b))/(x*(c*x+d)+e),0.0,1.0);
}
void main() {
    float exposure      = _PushConstants[0].x;
    float gamma         = _PushConstants[0].y;
    float vignetteIntens= _PushConstants[0].z;
    float saturation    = _PushConstants[0].w;
    float bloomStr      = _PushConstants[1].x;
    float bloomThr      = _PushConstants[1].y;
    float invW          = _PushConstants[1].z;
    float invH          = _PushConstants[1].w;
    vec3 hdr = texture(uHDR, vUV).rgb * exposure;
    // Bloom inline : 13-sample cross pattern sur 3 rayons (2, 8, 20 px).
    // Extrait les pixels brillants (> bloomThr) et les ajoute a hdr AVANT tonemap
    // pour que le tonemapping compresse correctement la contribution bloom.
    if (bloomStr > 0.001 && invW > 0.0 && invH > 0.0) {
        vec2 d = vec2(invW, invH);
        vec3 bloom = max(texture(uHDR, vUV).rgb - bloomThr, 0.0) * 4.0;
        float radii[3]   = float[](2.0,  8.0, 20.0);
        float weights[3] = float[](2.0,  1.0,  0.5);
        for (int r = 0; r < 3; r++) {
            vec2 off = radii[r] * d;
            bloom += max(texture(uHDR, vUV + vec2( off.x,  0.0)).rgb - bloomThr, 0.0) * weights[r];
            bloom += max(texture(uHDR, vUV + vec2(-off.x,  0.0)).rgb - bloomThr, 0.0) * weights[r];
            bloom += max(texture(uHDR, vUV + vec2( 0.0,  off.y)).rgb - bloomThr, 0.0) * weights[r];
            bloom += max(texture(uHDR, vUV + vec2( 0.0, -off.y)).rgb - bloomThr, 0.0) * weights[r];
        }
        bloom /= 18.0;  // total weight: 4 + 3*(4*weights[r]) = 4+8+4+2 = 18
        hdr += bloom * bloomStr;
    }
    vec3 mapped = ACESFilm(hdr);
    if (gamma > 8.5) { // (15/12/2026, A1-bis) la vraie courbe sRGB, comme pp_tonemap.frag.nksl
        vec3 ton = clamp(mapped, 0.0, 1.0);
        mapped = mix(ton * 12.92, 1.055 * pow(ton, vec3(1.0/2.4)) - 0.055, step(vec3(0.0031308), ton));
    } else if (gamma > 1.01) mapped = pow(mapped, vec3(1.0/gamma));
    if (abs(saturation-1.0) > 0.01) {
        float lum = dot(mapped, vec3(0.2126,0.7152,0.0722));
        mapped = clamp(mix(vec3(lum), mapped, saturation), 0.0, 1.0);
    }
    if (vignetteIntens > 0.001) {
        vec2 uv = vUV * 2.0 - 1.0;
        mapped *= clamp(1.0 - dot(uv,uv) * vignetteIntens, 0.0, 1.0);
    }
    oColor = vec4(mapped, 1.0);
}
)GLSL";

		// Anciens shaders Vulkan-style (kept for reference, NkShaderLibrary les
		// ignore tant que les pipelines correspondants ne sont pas wires).
		static const char *kFullscreenVS [[maybe_unused]] = "/* legacy Vulkan VS, see kFullscreenVS_GL */";
		static const char *kTonemapFS [[maybe_unused]] = "/* legacy Vulkan FS, see kTonemapFS_GL */";

		// FXAA 3.11 simplifié
		static const char *kFXAAFS = R"GLSL(
#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(set = 1, binding = 0) uniform sampler2D uLDR;
layout(push_constant) uniform PC { vec2 invResolution; } pc;
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
void main() {
    vec2 px = pc.invResolution;
    vec3 c   = texture(uLDR, vUV).rgb;
    vec3 cN  = texture(uLDR, vUV + vec2(0.0,  px.y)).rgb;
    vec3 cS  = texture(uLDR, vUV - vec2(0.0,  px.y)).rgb;
    vec3 cE  = texture(uLDR, vUV + vec2(px.x, 0.0)).rgb;
    vec3 cW  = texture(uLDR, vUV - vec2(px.x, 0.0)).rgb;
    float lC = luma(c),  lN = luma(cN), lS = luma(cS);
    float lE = luma(cE), lW = luma(cW);
    float lMin = min(lC, min(min(lN, lS), min(lE, lW)));
    float lMax = max(lC, max(max(lN, lS), max(lE, lW)));
    float range = lMax - lMin;
    if (range < max(0.0312, lMax * 0.125)) { oColor = vec4(c, 1.0); return; }
    vec2 dir;
    dir.x = -((lN + lS) - (lE + lW));
    dir.y =  ((lW + lE) - (lN + lS));
    float dirReduce = max((lN + lS + lE + lW)*0.25*0.5, 1.0/128.0);
    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, vec2(-8.0), vec2(8.0)) * px;
    vec3 r1 = 0.5 * (
        texture(uLDR, vUV + dir*(1.0/3.0 - 0.5)).rgb +
        texture(uLDR, vUV + dir*(2.0/3.0 - 0.5)).rgb);
    vec3 r2 = r1*0.5 + 0.25 * (
        texture(uLDR, vUV + dir*-0.5).rgb +
        texture(uLDR, vUV + dir* 0.5).rgb);
    float lR2 = luma(r2);
    oColor = vec4((lR2 < lMin || lR2 > lMax) ? r1 : r2, 1.0);
}
)GLSL";

		static const char *kBloomDownFS = R"GLSL(
#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(set = 1, binding = 0) uniform sampler2D uSrc;
layout(push_constant) uniform PC { vec2 srcInvSize; float threshold; float strength; } pc;
void main() {
    vec2 t = pc.srcInvSize;
    vec3 a = texture(uSrc, vUV + t*vec2(-1.0, 1.0)).rgb;
    vec3 b = texture(uSrc, vUV + t*vec2( 0.0, 1.0)).rgb;
    vec3 c = texture(uSrc, vUV + t*vec2( 1.0, 1.0)).rgb;
    vec3 d = texture(uSrc, vUV + t*vec2(-0.5, 0.5)).rgb;
    vec3 e = texture(uSrc, vUV + t*vec2( 0.5, 0.5)).rgb;
    vec3 f = texture(uSrc, vUV + t*vec2(-1.0, 0.0)).rgb;
    vec3 g = texture(uSrc, vUV).rgb;
    vec3 h = texture(uSrc, vUV + t*vec2( 1.0, 0.0)).rgb;
    vec3 i = texture(uSrc, vUV + t*vec2(-0.5,-0.5)).rgb;
    vec3 j = texture(uSrc, vUV + t*vec2( 0.5,-0.5)).rgb;
    vec3 k = texture(uSrc, vUV + t*vec2(-1.0,-1.0)).rgb;
    vec3 l = texture(uSrc, vUV + t*vec2( 0.0,-1.0)).rgb;
    vec3 m = texture(uSrc, vUV + t*vec2( 1.0,-1.0)).rgb;
    vec3 col = (d + e + i + j) * 0.5
             + (a + b + g + f) * 0.125
             + (b + c + h + g) * 0.125
             + (f + g + l + k) * 0.125
             + (g + h + m + l) * 0.125;
    col *= 1.0 / 4.0;
    float br = max(col.r, max(col.g, col.b));
    float soft = max(0.0, br - pc.threshold);
    soft = soft*soft / (4.0*pc.threshold + 1e-4);
    float contrib = max(soft, br - pc.threshold) / max(br, 1e-4);
    oColor = vec4(col * contrib, 1.0);
}
)GLSL";

		static const char *kBloomUpFS = R"GLSL(
#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(set = 1, binding = 0) uniform sampler2D uSrc;
layout(push_constant) uniform PC { vec2 srcInvSize; float strength; } pc;
void main() {
    vec2 t = pc.srcInvSize;
    vec3 col =
        texture(uSrc, vUV + t*vec2(-1.0, 1.0)).rgb*1.0 +
        texture(uSrc, vUV + t*vec2( 0.0, 1.0)).rgb*2.0 +
        texture(uSrc, vUV + t*vec2( 1.0, 1.0)).rgb*1.0 +
        texture(uSrc, vUV + t*vec2(-1.0, 0.0)).rgb*2.0 +
        texture(uSrc, vUV).rgb                          *4.0 +
        texture(uSrc, vUV + t*vec2( 1.0, 0.0)).rgb*2.0 +
        texture(uSrc, vUV + t*vec2(-1.0,-1.0)).rgb*1.0 +
        texture(uSrc, vUV + t*vec2( 0.0,-1.0)).rgb*2.0 +
        texture(uSrc, vUV + t*vec2( 1.0,-1.0)).rgb*1.0;
    col *= 1.0/16.0;
    oColor = vec4(col * pc.strength, 1.0);
}
)GLSL";

		static const char *kSSAOFS = R"GLSL(
#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(set = 1, binding = 0) uniform sampler2D uDepth;
layout(push_constant) uniform PC { vec2 invResolution; float radius; float bias; } pc;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
void main() {
    float depth = texture(uDepth, vUV).r;
    if (depth >= 0.9999) { oColor = vec4(1.0); return; }
    float occ = 0.0;
    const int SAMPLES = 16;
    for (int i = 0; i < SAMPLES; i++) {
        vec2 off = vec2(hash(vUV + float(i)), hash(vUV - float(i)))*2.0 - 1.0;
        off *= pc.radius * pc.invResolution * 50.0;
        float d = texture(uDepth, vUV + off).r;
        float diff = depth - d;
        if (diff > pc.bias && diff < pc.radius) occ += 1.0;
    }
    occ = 1.0 - (occ / float(SAMPLES));
    oColor = vec4(vec3(occ), 1.0);
}
)GLSL";

		bool NkPostProcessStack::Init(NkIDevice *d, NkTextureLibrary *t, NkMeshSystem *m, NkShaderLibrary *sl,
									  NkResources *res, uint32 w, uint32 h) {
			mDevice = d;
			mTex = t;
			mMesh = m;
			mShaderLib = sl;
			mResources = res;
			mW = w;
			mH = h;
			mQuad = m->GetQuad();
			CreateTextures();

			// ── Descriptor set layout : 1 sampler combine pour la texture d'entree ──
			// Utilise par bloom_down, bloom_up, ssao, fxaa.
			NkDescriptorSetLayoutDesc layout;
			layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mInputTexLayout = mDevice->CreateDescriptorSetLayout(layout);
			mInputTexSet = mDevice->AllocateDescriptorSet(mInputTexLayout);
			mBlitTexSet = mDevice->AllocateDescriptorSet(mInputTexLayout);

			// Phase H.2 : alloue le pool de descriptor sets pour bloom multi-pass.
			// 11 sub-passes par frame (6 down + 5 up), on alloue 16 pour marge.
			for (int i = 0; i < kBloomDescSets; i++) {
				mBloomSets[i] = mDevice->AllocateDescriptorSet(mInputTexLayout);
			}
			mBloomSetCursor = 0;

			// ── Phase H.2/H.3/L : layout du tonemap (4 samplers : uHDR + uBloom + uSSAO + uColorLUT) ──
			//   - binding 0 = uHDR     (HDR transient = sortie geometry pass)
			//   - binding 1 = uBloom   (mBloomRT[0].GetColorHandle() apres RunBloom)
			//   - binding 2 = uSSAO    (Phase H.3 : ambient occlusion factor)
			//   - binding 3 = uColorLUT (Phase L : 3D LUT cinema grading)
			//   - binding 4 = uAvgLuma  (Phase L V1 : luminance moyenne 1x1 mesuree)
			NkDescriptorSetLayoutDesc tonelay;
			tonelay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(4, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mToneLayout = mDevice->CreateDescriptorSetLayout(tonelay);
			mToneSet = mDevice->AllocateDescriptorSet(mToneLayout);

			// ── Auto-exposure V1 : layout dedie (uHDR + uPrevLuma) + pool de sets ──
			// binding 2 = uBloom : la mesure doit porter sur la COMPOSITION
			// (scene + halo), pas sur la scene seule : sinon elle ne voit jamais
			// le halo qu'elle amplifie ensuite.
			NkDescriptorSetLayoutDesc aelay;
			aelay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					  ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			aelay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					  ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			aelay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					  ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mAutoExpLayout = mDevice->CreateDescriptorSetLayout(aelay);
			for (int i = 0; i < kAutoExpDescSets; i++)
				mAutoExpSets[i] = mDevice->AllocateDescriptorSet(mAutoExpLayout);
			mAutoExpSetCursor = 0;

			// ── TAA : layout 3 samplers (courant LDR + historique + profondeur) ──
			NkDescriptorSetLayoutDesc taalay;
			taalay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			taalay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			taalay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			// binding 3 : les VECTEURS DE MOUVEMENT (17/09/2026). Toujours declare,
			// meme quand la passe qui les produit est eteinte : un slot non declare
			// ferait diverger le layout du nuanceur et le pipeline echouerait au
			// lieu de degrader. Quand la cible n'existe pas, on y lie la profondeur
			// -- ce qui donne un deplacement lu comme nul, donc le repli PROFONDEUR.
			taalay.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					   ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mTAALayout = mDevice->CreateDescriptorSetLayout(taalay);
			for (int i = 0; i < kTAADescSets; i++)
				mTAASets[i] = mDevice->AllocateDescriptorSet(mTAALayout);
			mTAASetCursor = 0;
			// ── (22/12/2026) le flou de la SSAO : l'occlusion (0) + la profondeur (1) ──
			// Le nuanceur declare toujours les deux ; la profondeur n'est lue que sous l'ombre de contact.
			{
				NkDescriptorSetLayoutDesc flay;
				flay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				flay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mSSAOBlurLayout = mDevice->CreateDescriptorSetLayout(flay);
				for (int i = 0; i < kSSAOBlurDescSets; i++)
					mSSAOBlurSets[i] = mDevice->AllocateDescriptorSet(mSSAOBlurLayout);
				mSSAOBlurSetCursor = 0;
			}
			// ── (12/11/2026) LA RESOLUTION DU MSAA : couleur et profondeur multi-echantillonnees ──
			{
				NkDescriptorSetLayoutDesc rlay;
				rlay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				rlay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
						 ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mResolveMSLayout = mDevice->CreateDescriptorSetLayout(rlay);
				for (int i = 0; i < kResolveMSDescSets; i++)
					mResolveMSSets[i] = mDevice->AllocateDescriptorSet(mResolveMSLayout);
				mResolveMSSetCursor = 0;
			}

			// ── Sonde des vecteurs de mouvement : UN sampler (la cible RG16F) ────
			NkDescriptorSetLayoutDesc mdlay;
			mdlay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler,
					  ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mMotionDbgLayout = mDevice->CreateDescriptorSetLayout(mdlay);
			for (int i = 0; i < kMotionDbgDescSets; i++)
				mMotionDbgSets[i] = mDevice->AllocateDescriptorSet(mMotionDbgLayout);
			mMotionDbgSetCursor = 0;

			// Phase L : create identity LUT 16^3 par defaut (no color change).
			// User upload son LUT custom via SetColorGradingLUT (accessible par
			// renderer->GetPostProcess()). Format : RGBA8 UNORM, trilinear.
			// NB : l'ancien dummy 1x1 OpenGL (crash 2026-05-23) datait du chemin
			// SPIRV-Cross sampler3D ; le tonemap est depuis genere en GLSL natif
			// par NkSL et le backend GL a le path TexStorage3D/SubImage3D complet
			// -> vraie LUT reactivee sur GL (verifie par capture 2026-07-12).
			mLUTSize = mCfg.lutSize > 0 ? mCfg.lutSize : 16;
			if (mLUTSize > 64)
				mLUTSize = 64; // hard cap pour eviter VRAM
			{
				auto td = NkTextureDesc::Tex3D(mLUTSize, mLUTSize, mLUTSize, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				td.debugName = "ColorGradingLUT_Identity";
				mLUTTex = mDevice->CreateTexture(td);

				// Identity LUT data : pixel (r,g,b) = (r/N-1, g/N-1, b/N-1).
				// Layout 3D : voxel (i,j,k) -> color (i, j, k) / (N-1).
				const uint32 N = mLUTSize;
				NkVector<uint8> data;
				data.Resize(N * N * N * 4);
				for (uint32 k = 0; k < N; k++)
					for (uint32 j = 0; j < N; j++)
						for (uint32 i = 0; i < N; i++) {
							uint32 idx = ((k * N + j) * N + i) * 4;
							data[idx + 0] = uint8((i * 255) / (N - 1));
							data[idx + 1] = uint8((j * 255) / (N - 1));
							data[idx + 2] = uint8((k * 255) / (N - 1));
							data[idx + 3] = 255;
						}
				if (mLUTTex.IsValid()) {
					mDevice->WriteTextureRegion(mLUTTex, data.Data(), 0, 0, 0, N, N, N, 0, 0, 0);
				}
			}

			// ── Vertex layout du fullscreen quad (NkVertex3D) ─────────────────────
			// Le shader VS n'utilise que aPos (loc 0) et aUV (loc 3). On declare
			// tous les attributs pour matcher le format du mesh quad sans avertissement.
			auto buildVertexLayout = [](NkGraphicsPipelineDesc &pd) {
				pd.vertexLayout.AddBinding(0, sizeof(NkVertex3D), false)
					.AddAttribute(0, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RGB32_Float, 0, "POSITION", 0)
					.AddAttribute(1, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RGB32_Float, 12, "NORMAL", 0)
					.AddAttribute(2, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RGB32_Float, 24, "TANGENT", 0)
					.AddAttribute(3, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RG32_Float, 36, "TEXCOORD", 0)
					.AddAttribute(4, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RG32_Float, 44, "TEXCOORD", 1)
					.AddAttribute(5, 0, ::nkentseu::NkVertexFormat::NK_GPUFormat_RGBA8_Unorm, 52, "COLOR", 0);
			};

			// ── Pipeline tonemap ─────────────────────────────────────────────────
			// LoadOrCompileVF : permet a l'utilisateur de fournir son propre tonemap
			// (ex : Reinhard, Uncharted2) en deposant un fichier dans
			// Resources/NKRenderer/Shaders/PP_Tonemap/GL/ -- fallback ACES embedded.
			if (mShaderLib) {
				auto progHandle = mShaderLib->LoadOrCompileVF("PP_Tonemap", kFullscreenVS_GL, kTonemapFS_GL);
				if (progHandle.IsValid()) {
					mShaderTone = mShaderLib->GetRHIHandle(progHandle);
				}
			}
			if (mShaderTone.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderTone;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_Tone";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   80); // PC[0]=(exposure,gamma,vignette,sat) PC[1]=(bloomStr,lutStr,yFlipUV,lutSize)
										// PC[2]=(autoExpStr,autoExpKey,bloomYFlip,hdrClamp)
										// PC[3]=(expMin,expMax,_,_) : VS+FS
										// PC[4]=(gains de la balance des blancs, _)
										// 80 o : sous la garantie Vulkan (128) et sous les root constants
										// DX12 (32 DWORDs depuis le fix 269207c9).
				// Phase H.2 : utilise le layout 2-bindings (uHDR + uBloom)
				if (mToneLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mToneLayout);
				// Fullscreen triangle (gl_VertexIndex, pas de VBO) => pas de
				// vertex layout. Le rasterizer dessinera 3 verts via cmd->Draw(3).
				mPipeTone = mDevice->CreateGraphicsPipeline(pd);
			}

			// ── Phase H.2 : pipelines bloom downsample + upsample ──────────────
			// Le render pass utilise = celui d'un mBloomRT (tous compatibles car
			// meme format RGBA16F + pas de depth). On utilise mBloomRT[0] comme
			// template (cree par CreateTextures juste avant ce bloc).
			logger.Info("[NkPostProcessStack] Phase H.2 init : mBloomRT[0].IsValid()={0}\n",
						mBloomRT[0].IsValid() ? 1 : 0);
			if (mShaderLib && mBloomRT[0].IsValid()) {
				auto progDown = mShaderLib->LoadOrCompileVF("PP_BloomDown", "", "");
				if (progDown.IsValid())
					mShaderBloomDown = mShaderLib->GetRHIHandle(progDown);
				auto progUp = mShaderLib->LoadOrCompileVF("PP_BloomUp", "", "");
				if (progUp.IsValid())
					mShaderBloomUp = mShaderLib->GetRHIHandle(progUp);
				logger.Info("[NkPostProcessStack] Bloom shaders : down.valid={0} up.valid={1}\n",
							mShaderBloomDown.IsValid() ? 1 : 0, mShaderBloomUp.IsValid() ? 1 : 0);
			}

			if (mShaderBloomDown.IsValid() && mBloomRT[0].IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderBloomDown;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_BloomDown";
				pd.renderPass = mBloomRT[0].GetRenderPass();
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   16); // (srcInvW, srcInvH, threshold, yFlipUV) : VS+FS
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				// Fullscreen triangle : pas de vertex layout.
				mPipeBloomDown = mDevice->CreateGraphicsPipeline(pd);
			}

			if (mShaderBloomUp.IsValid() && mBloomRT[0].IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderBloomUp;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				// LA REMONTEE MELANGE, ELLE N'ADDITIONNE PLUS (12/09). Le blend etait
				// additif (ONE * src + ONE * dst) : les six niveaux s'empilaient et
				// l'energie du halo valait 8,9x l'exces de la source (Q193, banc vue 6),
				// pour 6 x bloomStrength 1,5 = 9 predit -- la seconde cause de
				// « l'eponge ». En melange classique (SRC_ALPHA * src +
				// ONE_MINUS_SRC_ALPHA * dst), avec pp_bloomup qui sort (col, s) NON
				// premultiplie, la cible devient lerp(niveau courant, remontee, s) : les
				// niveaux se PONDERENT (somme des poids = 1) et l'energie revient a
				// celle de la passe brillante. (Sortir (col * s, s) ici donnerait un
				// poids s^2 : 0,58 de l'energie a s = 0,7, mesure.)
				pd.blend = NkBlendDesc::Alpha();
				pd.debugName = "PP_BloomUp";
				pd.renderPass = mBloomRT[0].GetRenderPass();
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   16); // (srcInvW, srcInvH, strength, yFlipUV) : VS+FS
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				// Fullscreen triangle : pas de vertex layout.
				mPipeBloomUp = mDevice->CreateGraphicsPipeline(pd);
			}

			// ── Phase H.3 : pipeline SSAO ───────────────────────────────────────
			if (mShaderLib && mSSAORT.IsValid()) {
				auto progSSAO = mShaderLib->LoadOrCompileVF("PP_SSAO", "", "");
				if (progSSAO.IsValid())
					mShaderSSAO = mShaderLib->GetRHIHandle(progSSAO);
			}
			if (mShaderSSAO.IsValid() && mSSAORT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderSSAO;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_SSAO";
				pd.renderPass = mSSAORT.GetRenderPass();
				// 128 octets : mat4 invViewProj (64) + camPos (16) + camFwd (16)
				// + p0 (16) + p1 (16). Exactement la garantie Vulkan et les 32
				// DWORDs de root constants DX12 : ne plus rien y ajouter.
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeSSAO = mDevice->CreateGraphicsPipeline(pd);
			}

			// ── Phase H.5b : pipeline SSAO Blur (denoise) ───────────────────────
			if (mShaderLib && mSSAORT.IsValid()) {
				auto progBlur = mShaderLib->LoadOrCompileVF("PP_SSAOBlur", "", "");
				if (progBlur.IsValid())
					mShaderSSAOBlur = mShaderLib->GetRHIHandle(progBlur);
			}
			if (mShaderSSAOBlur.IsValid() && mSSAORT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderSSAOBlur;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_SSAOBlur";
				pd.renderPass = mSSAORT.GetRenderPass(); // meme format R8_UNORM
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   16); // (invResW, invResH, yFlipUV, _pad)
				// if (mInputTexLayout.IsValid()) // (avant : l'occlusion seule)
				// 	pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				// l'occlusion et la profondeur, comme le nuanceur les declare
				if (mSSAOBlurLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mSSAOBlurLayout);
				mPipeSSAOBlur = mDevice->CreateGraphicsPipeline(pd);
			}

			// ── Phase L V1 : pipeline AUTO-EXPOSURE (mesure de luminance 1x1) ──
			// Cible 1x1 RGBA16F : le HDR peut depasser 1.0, une cible UNORM ecraserait
			// la mesure. Le render pass vient de mLumaRT[0] (meme format que [1]).
			if (mShaderLib && mLumaRT[0].IsValid()) {
				auto progAE = mShaderLib->LoadOrCompileVF("PP_AutoExposure", "", "");
				if (progAE.IsValid())
					mShaderAutoExp = mShaderLib->GetRHIHandle(progAE);
				logger.Info("[NkPostProcessStack] AutoExposure shader : valid={0}\n", mShaderAutoExp.IsValid() ? 1 : 0);
			}
			if (mShaderAutoExp.IsValid() && mLumaRT[0].IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderAutoExp;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_AutoExposure";
				pd.renderPass = mLumaRT[0].GetRenderPass();
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   32); // PC[0]=(dtSeconds, adaptSpeed, minLuma, maxLuma)
										// PC[1]=(bloomStrength, hasBloom, _, _) : VS+FS
				if (mAutoExpLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mAutoExpLayout);
				mPipeAutoExp = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] AutoExposure pipeline : valid={0}\n", mPipeAutoExp.IsValid() ? 1 : 0);
			}

			// ── Phase L : shader TAA (Temporal AA, post-tonemap) ───────────────
			// Le SHADER est charge ici (IsTAAEnabled en depend : le graph doit savoir
			// des sa construction s'il declare les passes TAA), mais le PIPELINE est
			// cree en lazy dans EnsureTAAPipeline : il doit etre RP-compatible avec le
			// framebuffer que le graph cree pour la passe, lequel n'existe pas encore.
			// Sonde des vecteurs de mouvement : chargee ici, pipeline en lazy (le
			// RP de la passe n'existe qu'au premier Execute). Le chargement ne coute
			// que si les fichiers existent ; la passe, elle, ne s'ajoute au graphe
			// que sous NK_MOTION_DEBUG.
			if (mShaderLib) {
				auto progMD = mShaderLib->LoadOrCompileVF("MotionDbg", "", "");
				if (progMD.IsValid())
					mShaderMotionDbg = mShaderLib->GetRHIHandle(progMD);
				logger.Info("[NkPostProcessStack] MotionDbg shader : valid={0}\n", mShaderMotionDbg.IsValid() ? 1 : 0);
			}

			// (12/11/2026) la resolution du MSAA : chargee a la demande (RunResolveMSInPass), le MSAA eteint par
			// defaut ne compile rien de plus
			if (mShaderLib) {
				auto progTAA = mShaderLib->LoadOrCompileVF("PP_TAA", "", "");
				if (progTAA.IsValid())
					mShaderTAA = mShaderLib->GetRHIHandle(progTAA);
				logger.Info("[NkPostProcessStack] TAA shader : valid={0}\n", mShaderTAA.IsValid() ? 1 : 0);
			}

			// ── Phase L : pipeline FXAA (Fast Approximate AA, post-tonemap) ────
			// Shader externalise dans Resources/NKRenderer/Shaders/PP_FXAA/VK/.
			// Le wirage RenderGraph reste TODO (cf. ExecuteRHI : actuellement
			// tonemap ecrit direct au swapchain, FXAA necessiterait une pass
			// dediee). Pour l'instant le pipeline est cree et RunFXAA est appele
			// par Execute() (chemin non-RenderGraph). V1 : refactor pour split
			// tonemap -> mToneTex, FXAA -> swapchain.
			if (mShaderLib) {
				auto progFXAA = mShaderLib->LoadOrCompileVF("PP_FXAA", "", "");
				if (progFXAA.IsValid())
					mShaderFXAA = mShaderLib->GetRHIHandle(progFXAA);
			}
			if (mShaderFXAA.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderFXAA;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_FXAA";
				// Pas de renderPass specifie : fallback sur swapchain RP (compat
				// color-only standard, comme PP_Tone).
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0,
								   16); // (invResW, invResH, yFlipUV, _pad)
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeFXAA = mDevice->CreateGraphicsPipeline(pd);
			}

			// ── Pipeline Blit (MirrorPresent : recopie 1:1 vers le swapchain) ──
			// Meme interface que PP_FXAA (fullscreen triangle, PC 16 octets,
			// sampler binding 0) pour reutiliser la plomberie a l'identique.
			// Sert au "voir + enregistrer" : quand la cible finale est redirigee
			// (capture/record), cette passe garde la fenetre vivante.
			if (mShaderLib) {
				auto progBlit = mShaderLib->LoadOrCompileVF("Blit", "", "");
				if (progBlit.IsValid())
					mShaderBlit = mShaderLib->GetRHIHandle(progBlit);
			}
			if (mShaderBlit.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderBlit;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Blit";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeBlit = mDevice->CreateGraphicsPipeline(pd);
			}

			(void)kFullscreenVS;
			(void)kTonemapFS;
			(void)kFXAAFS;
			(void)kBloomDownFS;
			(void)kBloomUpFS;
			(void)kSSAOFS;

			return mPipeTone.IsValid();
		}

		void NkPostProcessStack::Shutdown() {
			if (mPipeSSAO.IsValid())
				mDevice->DestroyPipeline(mPipeSSAO);
			if (mPipeSSAOBlur.IsValid())
				mDevice->DestroyPipeline(mPipeSSAOBlur);
			if (mPipeBloomDown.IsValid())
				mDevice->DestroyPipeline(mPipeBloomDown);
			if (mPipeBloomUp.IsValid())
				mDevice->DestroyPipeline(mPipeBloomUp);
			if (mPipeTone.IsValid())
				mDevice->DestroyPipeline(mPipeTone);
			// (18/11) l'exposition locale
			if (mPipeToneLE.IsValid())
				mDevice->DestroyPipeline(mPipeToneLE);
			mPipeToneLE = {};
			if (mPipeExpoLoc.IsValid())
				mDevice->DestroyPipeline(mPipeExpoLoc);
			mPipeExpoLoc = {};
			for (int i = 0; i < kExpoLocDescSets; i++) {
				if (mExpoLocSets[i].IsValid())
					mDevice->FreeDescriptorSet(mExpoLocSets[i]);
				mExpoLocSets[i] = {};
			}
			if (mToneLESet.IsValid())
				mDevice->FreeDescriptorSet(mToneLESet);
			mToneLESet = {};
			if (mToneLELayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mToneLELayout);
			mToneLELayout = {};
			if (mExpoLocRT.IsValid())
				mExpoLocRT.Shutdown();
			mExpoLocEssayee = false;
			mLocalExposureGridWritten = false;
			if (mPipeFXAA.IsValid())
				mDevice->DestroyPipeline(mPipeFXAA);
			if (mPipeBlit.IsValid())
				mDevice->DestroyPipeline(mPipeBlit);
			if (mPipeBlitRT.IsValid())
				mDevice->DestroyPipeline(mPipeBlitRT);
			mPipeBlitRT = {};
			if (mBlitRTSet.IsValid())
				mDevice->FreeDescriptorSet(mBlitRTSet);
			mBlitRTSet = {};
			// TAA (les cibles d'historique appartiennent au RenderGraph)
			if (mPipeTAA.IsValid())
				mDevice->DestroyPipeline(mPipeTAA);
			mPipeTAA = {};
			if (mPipeTAAF.IsValid()) // (02/12/2026) le TAA du feuillage
				mDevice->DestroyPipeline(mPipeTAAF);
			mPipeTAAF = {};
			if (mPipeTAAU.IsValid()) // (25/11/2026) E1
				mDevice->DestroyPipeline(mPipeTAAU);
			mPipeTAAU = {};
			if (mSharpenPipeline.IsValid())
				mDevice->DestroyPipeline(mSharpenPipeline);
			mSharpenPipeline = {};
			// (19/11/2026) le mode film (ses cibles appartiennent au RenderGraph)
			if (mPipeFilm.IsValid())
				mDevice->DestroyPipeline(mPipeFilm);
			if (mPipeFilmCopy.IsValid())
				mDevice->DestroyPipeline(mPipeFilmCopy);
			mPipeFilm = {};
			mPipeFilmCopy = {};
			for (int i = 0; i < kFilmDescSets; i++) {
				if (mFilmSets[i].IsValid())
					mDevice->FreeDescriptorSet(mFilmSets[i]);
				mFilmSets[i] = {};
			}
			if (mFilmLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mFilmLayout);
			mFilmLayout = {};
			for (int i = 0; i < kResolveMSDescSets; i++) {
				if (mResolveMSSets[i].IsValid())
					mDevice->FreeDescriptorSet(mResolveMSSets[i]);
				mResolveMSSets[i] = {};
			}
			if (mResolveMSLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mResolveMSLayout);
			mResolveMSLayout = {};
			if (mPipeResolveMS.IsValid())
				mDevice->DestroyPipeline(mPipeResolveMS);
			mPipeResolveMS = {};
			for (int i = 0; i < kTAADescSets; i++) {
				if (mTAASets[i].IsValid())
					mDevice->FreeDescriptorSet(mTAASets[i]);
				mTAASets[i] = {};
			}
			if (mTAALayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mTAALayout);
			mTAALayout = {};
			// le flou de la SSAO
			for (int i = 0; i < kSSAOBlurDescSets; i++) {
				if (mSSAOBlurSets[i].IsValid())
					mDevice->FreeDescriptorSet(mSSAOBlurSets[i]);
				mSSAOBlurSets[i] = {};
			}
			if (mSSAOBlurLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mSSAOBlurLayout);
			mSSAOBlurLayout = {};
			// Auto-exposure V1
			if (mPipeAutoExp.IsValid())
				mDevice->DestroyPipeline(mPipeAutoExp);
			for (int i = 0; i < 2; i++) {
				if (mLumaRT[i].IsValid())
					mLumaRT[i].Shutdown();
			}
			mLumaWrite = -1;
			// Anneau de releve : les cases sont creees paresseusement, donc
			// certaines peuvent etre invalides : les detruire toutes serait faux.
			for (int i = 0; i < kLumaReadRing; i++) {
				if (mLumaReadBuf[i].IsValid())
					mDevice->DestroyBuffer(mLumaReadBuf[i]);
				mLumaReadBuf[i] = {};
			}
			mLumaReadCursor = 0;
			mLumaReadFilled = 0;
			mResolvedValid = false;
			mResolvedStaleFrames = 0;
			for (int i = 0; i < kAutoExpDescSets; i++) {
				if (mAutoExpSets[i].IsValid())
					mDevice->FreeDescriptorSet(mAutoExpSets[i]);
				mAutoExpSets[i] = {};
			}
			if (mAutoExpLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mAutoExpLayout);
			mAutoExpLayout = {};
			if (mLUTTex.IsValid()) {
				mDevice->DestroyTexture(mLUTTex);
				mLUTTex = {};
			}
			for (int i = 0; i < kBloomMips; i++) {
				if (mBloomRT[i].IsValid())
					mBloomRT[i].Shutdown();
			}
			if (mSSAORT.IsValid())
				mSSAORT.Shutdown();
			if (mToneSet.IsValid())
				mDevice->FreeDescriptorSet(mToneSet);
			if (mToneLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mToneLayout);
			for (int i = 0; i < kBloomDescSets; i++) {
				if (mBloomSets[i].IsValid()) {
					mDevice->FreeDescriptorSet(mBloomSets[i]);
					mBloomSets[i] = {};
				}
			}
			if (mInputTexSet.IsValid())
				mDevice->FreeDescriptorSet(mInputTexSet);
			if (mInputTexLayout.IsValid())
				mDevice->DestroyDescriptorSetLayout(mInputTexLayout);
			// Le shader handle est detenu par NkShaderLibrary, pas a detruire ici.
			mShaderTone = {};
		}

		void NkPostProcessStack::OnResize(uint32 w, uint32 h) {
			mW = w;
			mH = h;
			CreateTextures();
		}

		void NkPostProcessStack::CreateTextures() {
			if (!mTex || !mDevice)
				return;
			uint32 hw = mW / 2 ? mW / 2 : 1;
			uint32 hh = mH / 2 ? mH / 2 : 1;
			// (24/12/2026) LES CIBLES D'AVANT SONT RENDUES AVANT D'EN CREER DE NOUVELLES. OnResize rappelle cette
			// fonction : les trois cibles ci-dessous (SSAO, Tone, Final) etaient recreees SANS que les anciennes
			// soient liberees -- 8,25 octets par pixel perdus a chaque redimensionnement (l'export d'image de
			// NKCraft redimensionne deux fois par image : 32,6 Mo perdus par image en 1080 x 1920, 17 Go apres
			// 510 images). Le bloom et le gabarit SSAO, plus bas, le faisaient deja (Shutdown avant Init).
			// NK_FUITE_REDIM=1 : l'ancien chemin (aucune liberation), pour la contre-epreuve du banc
			// Applications/NKCraft/tools/banc_fuite_sortie.py.
			static const bool sKeepOld = env::GetEnvVar("NK_FUITE_REDIM") != nullptr;
			if (!sKeepOld) {
				// le GPU peut encore lire les anciennes (images en vol) : sous Vulkan et DX12, DestroyTexture est
				// immediat. Une attente par redimensionnement, et seulement s'il y a quelque chose a rendre.
				if (mSSAOTex.IsValid() || mToneTex.IsValid() || mFinalTex.IsValid())
					mDevice->WaitIdle();
				if (mSSAOTex.IsValid())
					mTex->Release(mSSAOTex);
				if (mToneTex.IsValid())
					mTex->Release(mToneTex);
				if (mFinalTex.IsValid())
					mTex->Release(mFinalTex);
			}
			mSSAOTex = mTex->CreateRenderTarget(hw, hh, NkGPUFormat::NK_GPUFormat_R8_Unorm, false, true, "SSAO");

			// Phase H.2 : bloom mipchain via NkRenderTarget. Chaque mip a son
			// propre render pass + framebuffer pour permettre BeginRender pendant
			// RunBloom. mBloomRT[0] est en W/2, [5] est en W/64.
			for (int i = 0; i < kBloomMips; i++) {
				uint32 div = 1u << (i + 1); // mip 0 = W/2, mip 5 = W/64
				uint32 bw = mW / div ? mW / div : 1;
				uint32 bh = mH / div ? mH / div : 1;
				NkRenderTargetDesc rtd;
				rtd.width = bw;
				rtd.height = bh;
				rtd.hdr = true;	   // RGBA16F : preserve HDR pour les bright spots
				rtd.depth = false; // pas besoin de depth pour les passes bloom
				char nameBuf[32];
				nkentseu::NkSnprintf(nameBuf, sizeof(nameBuf), "BloomMip%d", i);
				rtd.name = NkString(nameBuf);
				// Note : Init() libere le RT precedent si re-init (utile pour OnResize)
				if (mBloomRT[i].IsValid())
					mBloomRT[i].Shutdown();
				mBloomRT[i].Init(mDevice, mTex, rtd);
			}

			// ── Auto-exposure V1 : deux cibles 1x1 RGBA16F, PERSISTANTES ──────────
			// Creees UNE SEULE FOIS (pas de Shutdown ici, contrairement au bloom) :
			// l'etat adapte doit survivre a un OnResize, sinon redimensionner la
			// fenetre remettrait l'exposition a zero et provoquerait un flash.
			for (int i = 0; i < 2; i++) {
				if (mLumaRT[i].IsValid())
					continue;
				NkRenderTargetDesc rtd;
				rtd.width = 1;
				rtd.height = 1;
				rtd.hdr = true; // RGBA16F : la luminance HDR depasse 1.0
				rtd.depth = false;
				rtd.name = (i == 0) ? NkString("AvgLuma0") : NkString("AvgLuma1");
				mLumaRT[i].Init(mDevice, mTex, rtd);
			}

			// NB : l'historique ping-pong du TAA n'est PAS cree ici, ce sont deux
			// transients du RenderGraph (cf. RunTAAInPass pour le pourquoi). Un
			// OnResize reconstruit le graph, donc les recree a la bonne taille et
			// repart sans historique : exactement le comportement voulu.

			mToneTex = mTex->CreateRenderTarget(mW, mH, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, false, true, "Tone");
			mFinalTex = mTex->CreateRenderTarget(mW, mH, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm, false, true, "Final");

			// Phase H.3 : SSAO render target template (R8_UNORM, W/2 x H/2, no depth).
			// Sert juste a fournir un render pass pour la creation du pipeline SSAO ;
			// le rendu effectif passe par un transient du RenderGraph.
			{
				if (mSSAORT.IsValid())
					mSSAORT.Shutdown();
				NkRenderTargetDesc rtd;
				rtd.width = hw;
				rtd.height = hh;
				rtd.hdr = false;
				rtd.depth = false;
				rtd.colorFmt = NkGPUFormat::NK_GPUFormat_R8_Unorm;
				rtd.name = NkString("SSAO_Template");
				mSSAORT.Init(mDevice, mTex, rtd);
			}
		}
	} // namespace renderer
} // namespace nkentseu
