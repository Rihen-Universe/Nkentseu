// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPostProcessStack.cpp  — NKRenderer v5.0
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Post-processing : ACES tonemap (D.4b), FXAA 3.11, dual-Kawase bloom, SSAO.
//
// État courant D.4b : tonemap ACES wire bout-en-bout (shader compile via
// NkShaderLibrary, pipeline avec descriptor set, RunTonemap bind input HDR
// et drawe un fullscreen quad). Bloom/SSAO/FXAA pipelines existent mais leur
// shader n'est pas encore wire — ils tomberont a no-op tant que la config
// les active.
// =============================================================================
#include "NkPostProcessStack.h"
#include "NKCore/Text/NkSnprintf.h"
#include <cstdlib>
#include <cstdio>
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Core/NkResources.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Shader/NkShaderLibrary.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h" // NkOffscreenStoredIsBottomUp : la regle de stockage
#include "NKRenderer/Tools/PostProcess/NkTAAVersion.h" // (17/11/2026) TAA v2 / v1 (NK_TAA_V1)
#include "NKPlatform/NkEnv.h" // (24/12/2026) NK_FUITE_REDIM, la contre-epreuve de la liberation au redimensionnement
#include "NKRenderer/Tools/PostProcess/NkLireReel.h"	 // (02/12/2026, trr20) RunTAAUInPass sans atof ni atoi
#include "NKRenderer/Tools/PostProcess/NkPostChoix.h"	 // (02/12/2026, trr21) D1 et D2 : configuration contre variable
#include "NKMemory/NkUtils.h"							 // (02/12/2026, trr20) memory::NkMemCopy (RunTAAUInPass, sans memcpy)
#include "NKRenderer/Tools/PostProcess/NkEtalonnage.h" // (15/12/2026, A1-bis) kNkGammaSortieSrgb
#include "NKRenderer/Tools/PostProcess/NkFilmRendu.h" // (19/11/2026, trr12) l'exposition automatique du mode film
#include "NKRenderer/Tools/PathTracer/NkSondesIrradiance.h" // (trr25) NkSdVersDemi : la table de l'etalonnage en RGBA16F
#include "NKPlatform/NkEnv.h"

#include "NKLogger/NkLog.h"

namespace nkentseu {
	namespace renderer {

		// (23/11/2026, temps-reel-realiste-17) LA FINITION DU TRACEUR (NkPostFinitionTraceur, voir l'en-tete) : 0 = celle d'avant.
		// p3.w (pp_tonemap) : contraste + 10 x round((chaleur + 1) x 100) ; l'aspect, le nuanceur le lit dans la taille de uHDR.
		namespace {
			float32 gVignetteTraceurTan = 0.f, gFinitionTraceurPaquet = 1000.f + 1.f; // chaleur 0, contraste 1
			float32 VignetteTraceurTan() {
				return gVignetteTraceurTan > 0.f ? gVignetteTraceurTan : 0.f;
			}
			float32 FinitionTraceurPaquet() {
				return gVignetteTraceurTan > 0.f ? gFinitionTraceurPaquet : 0.f;
			}
		} // namespace
		void NkPostFinitionTraceur(float32 tanDemiV, float32 contraste, float32 chaleur) {
			gVignetteTraceurTan = tanDemiV;
			const float32 c = contraste < 0.1f ? 0.1f : (contraste > 9.9f ? 9.9f : contraste);
			const float32 h = chaleur < -1.f ? -1.f : (chaleur > 8.f ? 8.f : chaleur);
			gFinitionTraceurPaquet = 10.f * (float32)(int32)((h + 1.f) * 100.f + 0.5f) + c;
		}
		void NkPostVignetteTraceur(float32 tanDemiV, float32 aspect) {
			(void)aspect; // (23/11) lu par le nuanceur dans la taille de uHDR
			NkPostFinitionTraceur(tanDemiV, 1.f, 0.f);
		}

		// Declarations ANTICIPEES : ces deux helpers sont definis plus bas (section
		// « Phase L V1 — AUTO-EXPOSURE ») mais utilises AVANT, dans ExecuteRHI.
		// En C++ un identifiant doit etre visible au point d'appel : sans elles le
		// fichier ne compile pas (« use of undeclared identifier »), ce qui bloque
		// TOUTES les cibles, Web comprise. On declare ici plutot que de deplacer
		// les definitions, pour garder la section auto-exposure d'un seul bloc.
		static float32 NkAutoExpStrength(float32 fromConfig);
		static float32 NkAutoExpSpeed(float32 fromConfig);

		// =========================================================================
		// SHADERS GLSL EMBARQUÉS — référence complète pour intégration future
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
		// Layout PC = (exposure, gamma, vignetteIntens, saturation) sur 16 bytes => N=1.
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
			layout.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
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
			tonelay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			tonelay.Add(4, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mToneLayout = mDevice->CreateDescriptorSetLayout(tonelay);
			mToneSet = mDevice->AllocateDescriptorSet(mToneLayout);

			// ── Auto-exposure V1 : layout dedie (uHDR + uPrevLuma) + pool de sets ──
			// binding 2 = uBloom : la mesure doit porter sur la COMPOSITION
			// (scene + halo), pas sur la scene seule — sinon elle ne voit jamais
			// le halo qu'elle amplifie ensuite.
			NkDescriptorSetLayoutDesc aelay;
			aelay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			aelay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			aelay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mAutoExpLayout = mDevice->CreateDescriptorSetLayout(aelay);
			for (int i = 0; i < kAutoExpDescSets; i++)
				mAutoExpSets[i] = mDevice->AllocateDescriptorSet(mAutoExpLayout);
			mAutoExpSetCursor = 0;

			// ── TAA : layout 3 samplers (courant LDR + historique + profondeur) ──
			NkDescriptorSetLayoutDesc taalay;
			taalay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			taalay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			taalay.Add(2, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			// binding 3 : les VECTEURS DE MOUVEMENT (17/09/2026). Toujours declare,
			// meme quand la passe qui les produit est eteinte : un slot non declare
			// ferait diverger le layout du nuanceur et le pipeline echouerait au
			// lieu de degrader. Quand la cible n'existe pas, on y lie la profondeur
			// -- ce qui donne un deplacement lu comme nul, donc le repli PROFONDEUR.
			taalay.Add(3, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
			mTAALayout = mDevice->CreateDescriptorSetLayout(taalay);
			for (int i = 0; i < kTAADescSets; i++)
				mTAASets[i] = mDevice->AllocateDescriptorSet(mTAALayout);
			mTAASetCursor = 0;
			// ── (22/12/2026, rendu-tr-socle-32) le flou de la SSAO : l'occlusion (0) + la profondeur (1) ──
			// Le nuanceur declare toujours les deux ; la profondeur n'est lue que sous l'ombre de contact.
			{
				NkDescriptorSetLayoutDesc flay;
				flay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				flay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mSSAOBlurLayout = mDevice->CreateDescriptorSetLayout(flay);
				for (int i = 0; i < kSSAOBlurDescSets; i++)
					mSSAOBlurSets[i] = mDevice->AllocateDescriptorSet(mSSAOBlurLayout);
				mSSAOBlurSetCursor = 0;
			}
			// ── (12/11/2026) LA RESOLUTION DU MSAA : couleur et profondeur multi-echantillonnees ──
			{
				NkDescriptorSetLayoutDesc rlay;
				rlay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				rlay.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mResolveMSLayout = mDevice->CreateDescriptorSetLayout(rlay);
				for (int i = 0; i < kResolveMSDescSets; i++)
					mResolveMSSets[i] = mDevice->AllocateDescriptorSet(mResolveMSLayout);
				mResolveMSSetCursor = 0;
			}

			// ── Sonde des vecteurs de mouvement : UN sampler (la cible RG16F) ────
			NkDescriptorSetLayoutDesc mdlay;
			mdlay.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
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
								   64); // PC[0]=(exposure,gamma,vignette,sat) PC[1]=(bloomStr,lutStr,yFlipUV,lutSize)
										// PC[2]=(autoExpStr,autoExpKey,bloomYFlip,hdrClamp)
										// PC[3]=(expMin,expMax,_,_) — VS+FS
										// 64 o : sous la garantie Vulkan (128) et sous les root constants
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
								   16); // (srcInvW, srcInvH, threshold, yFlipUV) — VS+FS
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
								   16); // (srcInvW, srcInvH, strength, yFlipUV) — VS+FS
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
				// DWORDs de root constants DX12 — ne plus rien y ajouter.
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
				// if (mInputTexLayout.IsValid()) // (avant rendu-tr-socle-32 : l'occlusion seule)
				// 	pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				// (rendu-tr-socle-32) l'occlusion et la profondeur, comme le nuanceur les declare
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
				logger.Info("[NkPostProcessStack] AutoExposure shader : valid={0}\n",
							mShaderAutoExp.IsValid() ? 1 : 0);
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
										// PC[1]=(bloomStrength, hasBloom, _, _) — VS+FS
				if (mAutoExpLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mAutoExpLayout);
				mPipeAutoExp = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] AutoExposure pipeline : valid={0}\n",
							mPipeAutoExp.IsValid() ? 1 : 0);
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
			// (18/11, trr6) l'exposition locale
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
			mExpoLocGrilleEcrite = false;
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
			if (mPipeTAAF.IsValid()) // (02/12/2026, trr28) le TAA du feuillage
				mDevice->DestroyPipeline(mPipeTAAF);
			mPipeTAAF = {};
			if (mPipeTAAU.IsValid()) // (25/11/2026, trr18) E1
				mDevice->DestroyPipeline(mPipeTAAU);
			mPipeTAAU = {};
			if (mPipeNettete.IsValid())
				mDevice->DestroyPipeline(mPipeNettete);
			mPipeNettete = {};
			// (19/11/2026, trr10) le mode film (ses cibles appartiennent au RenderGraph)
			if (mPipeFilm.IsValid())
				mDevice->DestroyPipeline(mPipeFilm);
			if (mPipeFilmCopie.IsValid())
				mDevice->DestroyPipeline(mPipeFilmCopie);
			mPipeFilm = {};
			mPipeFilmCopie = {};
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
			// (rendu-tr-socle-32) le flou de la SSAO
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
			// certaines peuvent etre invalides — les detruire toutes serait faux.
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
			static const bool sGarderAnciennes = env::GetEnvVar("NK_FUITE_REDIM") != nullptr;
			if (!sGarderAnciennes) {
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

			// NB : l'historique ping-pong du TAA n'est PAS cree ici — ce sont deux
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

		NkTexHandle NkPostProcessStack::Execute(NkICommandBuffer *cmd, NkTexHandle hdrIn, NkTexHandle depth,
												NkTexHandle velocity) {
			(void)velocity;
			NkTexHandle cur = hdrIn;
			if (mCfg.ssao)
				cur = RunSSAO(cmd, depth, NkTexHandle::Null());
			if (mCfg.bloom)
				cur = RunBloom(cmd, cur);
			if (mCfg.toneMapping)
				cur = RunTonemap(cmd, cur);
			if (mCfg.fxaa)
				cur = RunFXAA(cmd, cur);
			return cur;
		}

		// ── Helper : draw fullscreen quad sampling 'src' into current target ─────
		void NkPostProcessStack::DrawFullscreen(NkICommandBuffer *cmd, NkPipelineHandle pipe, NkTexHandle src,
												const void *pushConst, uint32 pcSize) {
			if (!cmd || !pipe.IsValid() || !mMesh)
				return;
			cmd->BindGraphicsPipeline(pipe);

			// Bind l'input texture au descriptor set (binding 0). On utilise le
			// sampler linear-clamp de NkResources (typique pour les passes PP).
			if (mInputTexSet.IsValid() && src.IsValid() && mTex && mResources) {
				NkTextureHandle rhi = mTex->GetRHIHandle(src);
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				if (rhi.IsValid() && samp.IsValid()) {
					mDevice->BindTextureSampler(mInputTexSet, 0, rhi, samp);
					cmd->BindDescriptorSet(mInputTexSet, 0);
				}
			}

			if (pushConst && pcSize > 0) {
				// PP shaders : VS ET FS lisent le push constant (VS lit yFlipUV,
				// FS lit exposure/gamma/etc). Le pipeline declare la range avec
				// NK_SLStage_All_Graphics (cf. AddPushConstant lors de CreateGraphicsPipeline).
				// Le push DOIT matcher exactement le stageFlags de la range sinon
				// VUID-vkCmdPushConstants-offset-01796 (push stages doit inclure
				// toutes les stages de la range overlappante).
				cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, pcSize, pushConst);
			}
			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		NkTexHandle NkPostProcessStack::RunSSAO(NkICommandBuffer *cmd, NkTexHandle depth, NkTexHandle normal) {
			struct PC {
					float invResW, invResH, radius, bias;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.radius = mCfg.ssaoRadius;
			pc.bias = mCfg.ssaoBias;
			DrawFullscreen(cmd, mPipeSSAO, depth, &pc, sizeof(pc));
			(void)normal;
			return mSSAOTex;
		}

		NkTexHandle NkPostProcessStack::RunBloom(NkICommandBuffer *cmd, NkTexHandle hdr) {
			// Phase H.2 : RunBloom() legacy n'est plus le path actif. Le bloom
			// multi-pass est maintenant orchestre par NkRendererImpl::BuildDefault-
			// RenderGraph qui ajoute les passes Bloom_Down[0..4] + Bloom_Up[0..4]
			// au RG avec transients RGBA16F, puis appelle DrawBloomDownPass /
			// DrawBloomUpPass dans chaque pass.
			// Cette methode reste pour compat avec Execute() (legacy non-RG path).
			(void)cmd;
			(void)hdr;
			return NkTexHandle::Null();
		}

		// (02/12/2026, trr26) |p1.z| du rendu des tons : 1 + grain + 4 x round(100 x nettete) (grain et nettete bornes a
		// [0, 1] ; NkPostConfig::filmGrain, filmGrainStr, nettete). 1 : ni l'un ni l'autre, la valeur d'avant. Le nuanceur
		// relit q = floor((|p1.z| - 1) / 4), puis grain = |p1.z| - 1 - 4 q (le grain < 4 ne deborde jamais sur q).
		static float32 NkGrainNettetePaquet(const NkPostConfig &c) {
			float32 g = c.filmGrain ? c.filmGrainStr : 0.f;
			g = g > 0.f ? (g < 1.f ? g : 1.f) : 0.f;
			float32 n = c.nettete > 0.f ? (c.nettete < 1.f ? c.nettete : 1.f) : 0.f;
			// (02/12/2026, trr27) LA CONTRE-EPREUVE DU BANC DU GRAIN ET DE LA NETTETE (grain_nettete.py, serie_g27) :
			// NK_GRAIN_NETTETE_MUTATION=1 envoie la MOITIE de chaque force au nuanceur ; le banc, qui attend la force
			// demandee, doit alors tomber ROUGE. Absente : rien ne change (la valeur demandee, bornee).
			static const bool sMutation = env::GetEnvVar("NK_GRAIN_NETTETE_MUTATION") != nullptr;
			if (sMutation) {
				g *= 0.5f;
				n *= 0.5f;
			}
			const float32 q = (float32)(int32)(n * 100.f + 0.5f);
			return 1.f + g + 4.f * q;
		}

		NkTexHandle NkPostProcessStack::RunTonemap(NkICommandBuffer *cmd, NkTexHandle hdr) {
			// PC[0]=(exposure,gamma,vignette,sat) PC[1]=(bloomStr,bloomThr,invW,invH)
			struct PC {
					float exposure, gamma, vignetteIntens, saturation;
					float bloomStr, bloomThr, invW, invH;
			} pc;

			pc.exposure = mCfg.exposure;
			// Gamma basé sur le format swapchain (sRGB→1.0, UNORM→manuel), cf. ExecuteRHI.
			pc.gamma = GammaSortie(); // (15/12/2026) avant : 1 si la chaine est sRGB, sinon mCfg.gamma
			pc.vignetteIntens = mCfg.vignette ? mCfg.vignetteIntens : 0.0f;
			pc.saturation = mCfg.colorGrading ? mCfg.saturation : 1.0f;
			pc.bloomStr = mCfg.bloom ? mCfg.bloomStrength : 0.0f;
			pc.bloomThr = mCfg.bloom ? mCfg.bloomThreshold : 1.0f;
			pc.invW = mW > 0 ? 1.0f / (float)mW : 0.f;
			pc.invH = mH > 0 ? 1.0f / (float)mH : 0.f;
			DrawFullscreen(cmd, mPipeTone, hdr, &pc, sizeof(pc));
			return mToneTex;
		}

		void NkPostProcessStack::ExecuteRHI(NkICommandBuffer *cmd, NkTextureHandle hdrIn, NkTextureHandle bloomTex,
											NkTextureHandle ssaoTex) {
			if (!cmd || !mPipeTone.IsValid() || !mToneSet.IsValid() || !hdrIn.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			// (18/11/2026, trr6) L'EXPOSITION LOCALE prend la variante PP_TonemapLE (son jeu a une liaison de plus, la
			// grille) seulement si elle est demandee, prete, et la grille ecrite par la passe AutoExposure ; sinon le
			// chemin d'origine, inchange (contre-epreuve au bit).
			const bool expoLoc = mExpoLocHautes > 0.f && mExpoLocGrilleEcrite && mPipeToneLE.IsValid() &&
								 mToneLESet.IsValid() && mExpoLocRT.IsValid() && mLumaWrite >= 0;
			const NkDescSetHandle toneSet = expoLoc ? mToneLESet : mToneSet;
			if (expoLoc)
				mDevice->BindTextureSampler(toneSet, 5, mTex->GetRHIHandle(mExpoLocRT.GetColorHandle()), samp);
			// Phase H.2/H.3 : bind 3 textures au tonemap (uHDR=0 + uBloom=1 + uSSAO=2)
			mDevice->BindTextureSampler(toneSet, 0, hdrIn, samp);
			if (bloomTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 1, bloomTex, samp);
			} else {
				// Fallback : pas de bloom — bind l'HDR au binding=1 (shader avec
				// bloomStrength=0 ignore le sample).
				mDevice->BindTextureSampler(toneSet, 1, hdrIn, samp);
			}
			if (ssaoTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 2, ssaoTex, samp);
			} else {
				// Fallback : pas de SSAO — BLANC 1x1, PAS l'HDR. Le shader
				// multiplie INCONDITIONNELLEMENT par le canal rouge de ce
				// binding (`hdr *= ao`) : avec l'HDR en repli, l'image etait
				// multipliee par elle-meme — SSAO coupee ASSOMBRISSAIT quand
				// meme, et le bouton Actif du panneau semblait sans effet
				// (constate par Rihen le 9 aout). Blanc = 1.0 = vraie identite.
				NkTextureHandle white = mResources ? mResources->GetWhiteTex() : NkTextureHandle{};
				mDevice->BindTextureSampler(toneSet, 2, white.IsValid() ? white : hdrIn, samp);
			}
			// Phase L : bind le LUT 3D (sampler3D au binding=3). Si pas alloue ou
			// strength=0 le shader skip. Fallback : bind l'HDR pour eviter undefined.
			if (mLUTTex.IsValid()) {
				mDevice->BindTextureSampler(toneSet, 3, mLUTTex, samp);
			} else {
				mDevice->BindTextureSampler(toneSet, 3, hdrIn, samp);
			}
			// Auto-exposure V1 : cible 1x1 de luminance moyenne au binding 4. Si la
			// passe n'a pas tourne (auto-exposure off), on binde le HDR : le shader
			// ignore ce slot des que autoExpStrength vaut 0.
			{
				NkTextureHandle lumaTex = GetAvgLumaTexRHI();
				mDevice->BindTextureSampler(toneSet, 4, lumaTex.IsValid() ? lumaTex : hdrIn, samp);
			}
			cmd->BindGraphicsPipeline(expoLoc ? mPipeToneLE : mPipeTone);
			cmd->BindDescriptorSet(toneSet, 0);

			// Layout PC : 32 bytes
			//   PC[0] = (exposure, gamma, vignetteIntens, saturation)
			//   PC[1] = (bloomStrength, lutStrength, yFlipUV, lutSize)
			// Phase L : lutStrength remplace bloomThreshold (inutilise apres le 1er
			// downsample). lutSize en p1.w pour le bias texel correct cote shader.
			// Gamma : si le swapchain encode déjà le sRGB (gamma auto à la présentation),
			// pc.gamma=1.0 ; sinon (UNORM) on applique le gamma manuel. Basé sur le FORMAT
			// swapchain (réglage global NkSwapchainFormat), PAS sur le backend — sinon VK en
			// UNORM resterait trop sombre (pas de gamma) vs GL.
			// const bool swapchainSrgb = mDevice && mDevice->IsSwapchainSrgb(); // (15/12/2026) dans GammaSortie()
			// Garde-fou HDR (cf. NkPostConfig::hdrSafetyClamp). Override runtime via
			// NK_HDR_CLAMP (valeur en float ; "0" ou negatif = desactive). Lu une fois.
			float32 hdrClamp = mCfg.hdrSafetyClamp;
			{
				static int sInit = 0;
				static float32 sEnv = 0.f;
				static bool sHasEnv = false;
				if (!sInit) {
					sInit = 1;
					const char *v = getenv("NK_HDR_CLAMP");
					if (v && v[0]) {
						sHasEnv = true;
						sEnv = (float32)atof(v);
					}
				}
				if (sHasEnv)
					hdrClamp = sEnv;
			}
			// <= 0 -> desactive : on passe une borne enorme que le shader traite comme "off".
			const float32 hdrClampValue = (hdrClamp > 0.f) ? hdrClamp : 0.f;
			// Exposure de base : override runtime NK_EXPOSURE (sert a prouver l'effet de
			// l'auto-exposure — une base volontairement fausse doit etre corrigee par
			// la mesure ; cf. bloc de test dans la ROADMAP Phase L).
			float32 baseExposure = mCfg.exposure;
			{
				static int sInit = 0;
				static bool sHasEnv = false;
				static float32 sEnv = 1.f;
				if (!sInit) {
					sInit = 1;
					const char *v = getenv("NK_EXPOSURE");
					if (v && v[0]) {
						sHasEnv = true;
						sEnv = (float32)atof(v);
					}
				}
				if (sHasEnv)
					baseExposure = sEnv;
			}
			// (07/12/2026, rendu-dessine-2) LE STYLE DE RENDU, empaquete sans agrandir les 64 octets : p0.y = gamma + 10 x
			// code (0 ACES : le Realiste, la valeur d'avant au bit ; 1 neutre, 2 Reinhard, 3 aucune : le Personnalise ;
			// 4 : le Dessine, couleur brute) ; p0.w = saturation + 10 x round(100 x contraste) quand le Personnalise
			// demande un contraste different de 1 (sinon la saturation seule). NK_RD2_MUTATION=courbe_ignoree (code
			// toujours 0) et contraste_ignore : contre-epreuves du banc NkRenduDessineProbe.
			const float32 gammaPc = GammaSortie(); // (15/12/2026) avant : swapchainSrgb ? 1.0f : mCfg.gamma
			float32 codeStyle = 0.f;
			float32 saturationPc = mCfg.colorGrading ? mCfg.saturation : 1.f;
			{
				static const char *sMut2 = getenv("NK_RD2_MUTATION");
				auto egal = [](const char *a, const char *b) {
					if (!a)
						return false;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					return *a == *b;
				};
				const bool courbeIgnoree = egal(sMut2, "courbe_ignoree");
				const bool contrasteIgnore = egal(sMut2, "contraste_ignore");
				if (mCfg.styleRendu == NkStyleRendu::NK_StyleRendu_Dessine)
					codeStyle = 4.f;
				else if (mCfg.styleRendu == NkStyleRendu::NK_StyleRendu_Personnalise) {
					const uint32 c = (uint32)mCfg.courbe;
					codeStyle = (c <= 3u) ? (float32)c : 0.f;
					saturationPc = mCfg.saturation < 0.f ? 0.f : (mCfg.saturation > 9.99f ? 9.99f : mCfg.saturation);
					const float32 ct = mCfg.contrast < 0.01f ? 0.01f : (mCfg.contrast > 5.f ? 5.f : mCfg.contrast);
					const float32 q = (float32)(int32)(ct * 100.f + 0.5f);
					if (q != 100.f && !contrasteIgnore)
						saturationPc += 10.f * q;
				}
				if (courbeIgnoree)
					codeStyle = 0.f;
			}
			float32 pc[16] = {// p0 = (exposure, gamma, vignetteIntens, saturation)
							  baseExposure, gammaPc + 10.f * codeStyle,
							  mCfg.vignette ? mCfg.vignetteIntens : 0.f, saturationPc,
							  // p1 = (bloomStrength, lutStrength, yFlipUV, lutSize)
							  mCfg.bloom ? mCfg.bloomStrength : 0.f, mCfg.colorGrading ? mCfg.lutStrength : 0.f,
							  // yFlipUV = -1 dans les deux backends : le HDR transient (FBO
							  // custom) est stocke en convention Y-down dans VK ET GL (le RHI
							  // OpenGL flip son viewport pour les FBO custom afin de matcher
							  // la convention storage Vulkan). Le top screen rendu = ligne 0
							  // du storage -> UV.y = 0 pour sampler -> flip via VS.
							  // (trr25) p1.w < 0 : la table de l'etalonnage, indexee par la racine carree de la couleur
							  // (02/12/2026, trr26) p1.z = -(1 + grain + 4 x round(100 x nettete)) : le VS ne lit que le
							  // signe ; -1 (le defaut : ni grain ni nettete) est la valeur d'avant, au bit.
							  -NkGrainNettetePaquet(mCfg), mLUTRacine ? -float32(mLUTSize) : float32(mLUTSize),
							  // p2 = (autoExposureStrength, autoExposureKey, bloomYFlip, hdrClamp)
							  // Force effective = config OU override NK_AUTOEXP, et 0 si la
							  // passe de mesure n'a pas tourne (sinon le shader lirait le HDR
							  // bindé en repli au binding 4 et calculerait une exposition folle).
							  (mLumaWrite >= 0) ? NkAutoExpStrength(mCfg.autoExposureStrength) : 0.f,
							  mCfg.autoExposureKey,
							  // bloomYFlip : 1 sur DX (bloom/SSAO stockés Y-up vs HDR Y-down → V opposé),
							  // 0 sur VK/GL (bloom/SSAO et HDR partagent la même convention V). Corrige le
							  // glow "ghost" miroir vertical sur DX.
							  // ⚠️ INCHANGE, ET C'EST UNE MESURE. Je l'avais classe
							  // « compensation de la negation » et mis a 0 : le halo sortait
							  // a 344.1 sur DX au lieu de 322.9. Rendu a sa valeur, il
							  // revient a 322.9 sur les QUATRE. C'est une CONVENTION VRAIE,
							  // comme shadowYFlip -- deuxieme classement de mon recensement
							  // que la mesure corrige.
							  ((mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_DX11 ||
											mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_DX12))
								   ? 1.f
								   : 0.f),
							  // p2.w = garde-fou HDR (0 = desactive). Le tonemap clampe le HDR avant ACES.
							  hdrClampValue,
							  // p3 = (exposureMin, exposureMax, _, _) : bornes de l'exposure
							  // calculee par l'auto-exposure (key / luminance mesuree).
							  mCfg.autoExposureMinExp, mCfg.autoExposureMaxExp,
							  // p3.zw (18/11, trr6) : l'exposition locale (hautes lumieres, ombres) ; 0 = eteinte
							  // (23/11/2026, trr17) sans elle (pp_tonemap), p3.z < 0 : la VIGNETTE DU TRACEUR (- tan du demi-champ
							  // vertical ; p3.w : contraste et chaleur empaquetes ; NkPostFinitionTraceur) ; 0 : la finition d avant
							  expoLoc ? mExpoLocHautes : (VignetteTraceurTan() > 0.f ? -VignetteTraceurTan() : 0.f), expoLoc ? mExpoLocOmbres : FinitionTraceurPaquet()};
			// Push avec NK_SLStage_All_Graphics pour matcher la range pipeline (cf. fix
			// VUID-vkCmdPushConstants-offset-01796 — VS lit yFlipUV au slot PC[1].z).
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);

			// Fullscreen triangle : 3 verts sans VBO.
			cmd->Draw(3, 1, 0, 0);
		}

		// Phase L FXAA wirage RenderGraph : version "ExecuteFXAA" sans alloc
		// texture intermediate. Le RG bind deja le swapchain comme RT, on lit
		// ldrIn (mToneTex via texture handle) au binding=0, draw fullscreen.
		void NkPostProcessStack::ExecuteFXAA(NkICommandBuffer *cmd, NkTextureHandle ldrIn) {
			if (!cmd || !mPipeFXAA.IsValid() || !ldrIn.IsValid())
				return;

			// Bind input texture (mToneTex sample) au binding=0 du PP_FXAA.
			if (mInputTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mInputTexSet, 0, ldrIn, samp);
			}
			cmd->BindGraphicsPipeline(mPipeFXAA);
			// FXAA shader uses set=0 binding=0 (cf. pp_fxaa.frag.vk.glsl).
			if (mInputTexSet.IsValid())
				cmd->BindDescriptorSet(mInputTexSet, 0);

			// Push 16 bytes : (invResW, invResH, yFlipUV, _pad). Stage ALL_GRAPHICS
			// pour matcher la range pipeline.
			//
			// yFlipUV DERIVE DE LA REGLE DE STOCKAGE, ecrite une seule fois
			// (NkOffscreenStoredIsBottomUp, NkOffscreenTarget.h). Recalibrage du 11/09.
			// Le nuanceur (pp_fxaa.vert.nksl) pose uvBase.y = 0 en BAS du clip, sur
			// les trois dorsaux : GL et DX nativement, Vulkan par son viewport a
			// hauteur negative. L'entree ToneLDR a sa rangee 0 en HAUT sur VK et DX,
			// en BAS sur GL. Il faut donc retourner l'UV partout ou le stockage n'est
			// pas bas->haut : VK ET DX.
			// ⚠️ L'ANCIENNE REGLE ETAIT `isVK ? -1 : +1`. Son +1 DX avait ete cale
			// quand le generateur HLSL niait Y en sortie du nuanceur de sommets --
			// la negation jouait alors, sur DX, le role du viewport retourne de
			// Vulkan. fe4329ee a retire la negation ; ses cinq temoins tournaient
			// FXAA ETEINTE (le banc la coupe a la creation) et la marque d'ecran est
			// dessinee APRES FXAA_Final (Overlay2D) : aucun temoin ne traversait
			// cette passe. Mesure qui l'a demasque, marque ET cube dans la meme
			// course : FXAA allumee, dx11 et dx12 cube a 549.1 RETOURNE, marque 23.5 ;
			// FXAA eteinte, cube 169.9 ; vulkan et opengl 169.9 dans les deux cas.
			const bool stockageBasHaut = mDevice && NkOffscreenStoredIsBottomUp(mDevice->GetApi());

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = stockageBasHaut ? +1.f : -1.f;
			// SONDE NK_RG_ETENDUE : ce que FXAA recoit VRAIMENT -- mW/mH (d'ou vient invRes)
			// et le signe. Sous surtaille, mW/mH suit-il la chaine d'echange ou la cible ?
			if (std::getenv("NK_RG_ETENDUE")) {
				static uint32 lw = 0, lh = 0; static float lf = 0.f;
				if (lw != mW || lh != mH || lf != pc.yFlipUV) {
					lw = mW; lh = mH; lf = pc.yFlipUV;
					std::printf("[fxaa-recoit] mW x mH = %ux%u  invRes = (%.6f, %.6f)  yFlipUV = %+.0f\n",
								mW, mH, pc.invResW, pc.invResH, pc.yFlipUV);
					std::fflush(stdout);
				}
			}
			pc._pad = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkPostProcessStack::ExecuteBlit(NkICommandBuffer *cmd, NkTextureHandle src, NkBlitCible cible) {
			if (!cmd || !mPipeBlit.IsValid() || !src.IsValid())
				return;

			// Bind la texture source au binding=0 sur le set DEDIE (cf. header :
			// mInputTexSet est ecrase au Submit sur les backends differes).
			if (mBlitTexSet.IsValid() && mResources) {
				NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
				mDevice->BindTextureSampler(mBlitTexSet, 0, src, samp);
			}
			cmd->BindGraphicsPipeline(mPipeBlit);
			if (mBlitTexSet.IsValid())
				cmd->BindDescriptorSet(mBlitTexSet, 0);

			// Flip UV pour la sortie ECRAN : la source est un RT offscreen ecrit
			// par le pipeline 3D. Sur DX11/DX12 (RT Y-down, VS HLSL Y-negate) et
			// VK, l'affichage direct vers le swapchain est inverse -> flip.
			// Sur GL (origine bas-gauche partout) l'UV directe est correcte.
			// (Confirme a l'ecran par Rihen : DX11 inverse sans ce flip.)
			// ── LA REGLE DES DEUX DESTINATIONS, ECRITE ICI ET NULLE PART AILLEURS ─
			// VERS L'ECRAN : la swapchain est inversee sur tout ce qui n'est pas
			//   OpenGL, il faut donc retourner l'UV. (La variable s'appelait `isVK`
			//   et valait en realite `api != OPENGL` -- un nom qui mentait, et qui a
			//   failli faire accuser quatre sites corrects lors du recensement du
			//   17/09.)
			// VERS UNE CIBLE HORS ECRAN : il n'y a AUCUNE inversion a compenser, et
			//   compenser quand meme RETOURNE l'image. C'est le defaut qui frappait
			//   cinq dorsaux des qu'une application redirigeait sa sortie, donc dans
			//   tout viseur d'editeur. Le signe est alors celui d'`ExecuteBlitToRT`,
			//   dont le commentaire porte deja la mesure : `isVulkan ? -1 : +1`.
			//
			// ⚠️ J'AI D'ABORD ECRIT ICI `NkOffscreenStoredIsBottomUp`, EN CROYANT
			// REUTILISER « la regle ecrite une fois ». C'EST UNE TROISIEME REGLE,
			// distincte des deux autres, et elle donne -1 sur OpenGL la ou il faut
			// +1. Mon propre attendu l'a attrape : j'avais ecrit avant la course que
			// les deux branches doivent coincider sur OpenGL, et l'image GL a change.
			// Sans cet attendu, le correctif serait parti en cassant OpenGL pour
			// reparer DX11.
			const bool versEcran = (cible == NkBlitCible::NK_BlitCible_Ecran);
			const bool pasOpenGL = mDevice && mDevice->GetApi() != NkGraphicsApi::NK_GFX_API_OPENGL;
			const bool estVulkan = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
											   mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL);

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = versEcran ? (pasOpenGL ? -1.f : +1.f) : (estVulkan ? -1.f : +1.f);
			// Mutation de mesure : force la mauvaise branche. Lue UNE FOIS, inerte
			// sans la variable. Elle doit RETOURNER l'image -- sinon le parametre
			// n'est pas lu, et la parade ne serait qu'un commentaire.
			{
				static int sMutInit = 0;
				static int sMut = 0;
				if (!sMutInit) {
					sMutInit = 1;
					const char *v = std::getenv("NK_BLIT_CIBLE_INVERSE");
					sMut = (v && v[0] && v[0] != '0') ? 1 : 0;
				}
				if (sMut)
					pc.yFlipUV = versEcran ? (estVulkan ? -1.f : +1.f) : (pasOpenGL ? -1.f : +1.f);
			}
			pc._pad = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// Copie vers une cible off-screen du graph (passe TAA_Store) : meme shader
		// et meme convention de flip qu'ExecuteBlit, mais pipeline RP-compatible
		// avec le framebuffer transient et descriptor set distinct (deux blits
		// coexistent dans la frame : ecran + historique).
		void NkPostProcessStack::ExecuteBlitToRT(NkICommandBuffer *cmd, NkTextureHandle src,
												 NkRenderPassHandle rp) {
			if (!cmd || !src.IsValid() || !mShaderBlit.IsValid() || !mDevice)
				return;
			if (!mPipeBlitRT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderBlit;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "Blit_RT";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				if (mInputTexLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeBlitRT = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] Blit_RT pipeline (lazy) : valid={0}\n",
							mPipeBlitRT.IsValid() ? 1 : 0);
			}
			if (!mPipeBlitRT.IsValid())
				return;
			if (!mBlitRTSet.IsValid() && mInputTexLayout.IsValid())
				mBlitRTSet = mDevice->AllocateDescriptorSet(mInputTexLayout);
			if (mBlitRTSet.IsValid() && mResources)
				mDevice->BindTextureSampler(mBlitRTSet, 0, src, mResources->GetSamplerLinearClamp());
			cmd->BindGraphicsPipeline(mPipeBlitRT);
			if (mBlitRTSet.IsValid())
				cmd->BindDescriptorSet(mBlitRTSet, 0);

			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			// ⚠️ Cette copie doit PRESERVER l'orientation : l'historique est relu par
			// la passe TAA avec la meme convention qu'elle applique au LDR, donc les
			// deux doivent etre orientes pareil. La regle est celle de la LECTURE
			// d'une cible off-screen (`isVK ? -1 : +1`), et NON celle du blit vers
			// l'ECRAN (`api != GL ? -1 : +1`) : sur DX les deux divergent, et avoir
			// pris la seconde inversait l'historique. Symptome mesure, instructif car
			// silencieux : luminance correcte a 0,6 % pres (le clamp de voisinage
			// ramenait l'historique inverse dans la plage locale) mais AUCUN
			// antialiasing — l'indicateur d'escalier montait a 51,9 % au lieu de
			// descendre a ~42 %, soit exactement le niveau du jitter sans accumulation.
			pc.yFlipUV = (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
						  mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL)
							 ? -1.f
							 : +1.f;
			// (17/11/2026) TAA v2 : la copie GARDE l'alpha (le nombre d'images accumulees, cf. pp_taa.frag.nksl) ;
			// v1 : alpha 1, comme avant. Seule TAA_Store appelle cette fonction.
			pc._pad = NkTAAVersion2() ? 1.f : 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		// (19/11/2026, temps-reel-realiste-10) LE MODE FILM : la moyenne cumulee (FilmAccum) et sa recopie (FilmStore). Le
		// nuanceur PP_Film (deux textures : courant, moyenne ; constantes de Blit : invRes, yFlipUV, poids). L'orientation
		// suit ExecuteBlitToRT (une copie hors ecran -> hors ecran la PRESERVE) : la moyenne garde celle de la scene HDR.
		bool NkPostProcessStack::RunFilmInPass(NkICommandBuffer *cmd, NkTextureHandle courant, NkTextureHandle moyenne,
											   float32 poids, NkRenderPassHandle rp, bool copie) {
			if (!cmd || !mDevice || !courant.IsValid() || !mResources)
				return false;
			if (!mShaderFilm.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("PP_Film", "", "");
				if (prog.IsValid())
					mShaderFilm = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkPostProcessStack] PP_Film shader : valid={0}\n", mShaderFilm.IsValid() ? 1 : 0);
			}
			if (!mShaderFilm.IsValid())
				return false;
			if (!mFilmLayout.IsValid()) {
				NkDescriptorSetLayoutDesc fl;
				fl.Add(0, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				fl.Add(1, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mFilmLayout = mDevice->CreateDescriptorSetLayout(fl);
				for (int i = 0; i < kFilmDescSets; i++)
					mFilmSets[i] = mFilmLayout.IsValid() ? mDevice->AllocateDescriptorSet(mFilmLayout) : NkDescSetHandle{};
			}
			NkPipelineHandle &pipe = copie ? mPipeFilmCopie : mPipeFilm;
			if (!pipe.IsValid() && mFilmLayout.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderFilm;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = copie ? "PP_FilmStore" : "PP_FilmAccum";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				pd.descriptorSetLayouts.PushBack(mFilmLayout);
				pipe = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] {0} pipeline (lazy) : valid={1}\n", pd.debugName, pipe.IsValid() ? 1 : 0);
			}
			if (!pipe.IsValid())
				return false;
			NkDescSetHandle set = mFilmSets[mFilmSetCursor % kFilmDescSets];
			mFilmSetCursor++;
			if (!set.IsValid())
				return false;
			const NkSamplerHandle samp = mResources->GetSamplerLinearClamp();
			mDevice->BindTextureSampler(set, 0, courant, samp);
			mDevice->BindTextureSampler(set, 1, moyenne.IsValid() ? moyenne : courant, samp);
			cmd->BindGraphicsPipeline(pipe);
			cmd->BindDescriptorSet(set, 0);
			struct PC {
					float invResW, invResH, yFlipUV, poids;
			} pc;
			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN || mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL)
							 ? -1.f
							 : +1.f;
			// la copie : poids 1 sur le courant (la moyenne passee en `courant`) ; sans moyenne valide : la moyenne repart
			pc.poids = (copie || !moyenne.IsValid()) ? 1.f : poids;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		// Phase L : upload LUT 3D utilisateur (cf. header pour le layout voxel).
		// Recree la texture si la taille change ; le bind au binding=3 du tonemap
		// est refait chaque ExecuteRHI -> la nouvelle texture est prise en compte
		// a la frame suivante sans autre plomberie.
		bool NkPostProcessStack::SetColorGradingLUT(const uint8 *rgba, uint32 size) {
			if (!mDevice || !rgba || size < 2 || size > 64)
				return false;
			// (trr25) || mLUTReels : la table de l'etalonnage (RGBA16F) est remplacee par une texture 8 bits
			if (mLUTTex.IsValid() && (mLUTSize != size || mLUTReels)) {
				// La LUT courante peut etre referencee par une frame en vol :
				// operation de setup rare -> WaitIdle avant destruction.
				mDevice->WaitIdle();
				mDevice->DestroyTexture(mLUTTex);
				mLUTTex = {};
			}
			if (!mLUTTex.IsValid()) {
				auto td = NkTextureDesc::Tex3D(size, size, size, NkGPUFormat::NK_GPUFormat_RGBA8_Unorm);
				td.debugName = "ColorGradingLUT_User";
				mLUTTex = mDevice->CreateTexture(td);
				if (!mLUTTex.IsValid())
					return false;
			}
			mLUTSize = size;
			mCfg.lutSize = size;
			mLUTReels = false;
			mLUTRacine = false;
			mDevice->WriteTextureRegion(mLUTTex, rgba, 0, 0, 0, size, size, size, 0, 0, 0);
			return true;
		}

		// (02/12/2026, trr25) la table de l'etalonnage en reels (voir l'en-tete) : les reels deviennent des demi-flottants
		// (NkSdVersDemi, arrondi au plus pres), dans une texture RGBA16F recreee si la taille ou le format change.
		bool NkPostProcessStack::SetColorGradingLUTReels(const float32 *rgba, uint32 size, bool indexRacine) {
			if (!mDevice || !rgba || size < 2 || size > 64)
				return false;
			const usize n = (usize)size * size * size * 4u;
			NkVector<uint16> demi;
			demi.Resize(n);
			for (usize i = 0; i < n; ++i)
				demi[i] = NkSdVersDemi(rgba[i]);
			if (mLUTTex.IsValid() && (mLUTSize != size || !mLUTReels)) {
				mDevice->WaitIdle(); // la table courante peut etre lue par une image en vol
				mDevice->DestroyTexture(mLUTTex);
				mLUTTex = {};
			}
			if (!mLUTTex.IsValid()) {
				auto td = NkTextureDesc::Tex3D(size, size, size, NkGPUFormat::NK_GPUFormat_RGBA16_Float);
				td.debugName = "ColorGradingLUT_Etalonnage";
				mLUTTex = mDevice->CreateTexture(td);
				if (!mLUTTex.IsValid()) {
					// la texture d'avant est detruite : une table d'identite 8 bits la remplace (jamais de liaison vide)
					NkVector<uint8> id;
					id.Resize((usize)16 * 16 * 16 * 4u);
					for (uint32 k = 0; k < 16u; ++k)
						for (uint32 j = 0; j < 16u; ++j)
							for (uint32 i = 0; i < 16u; ++i) {
								uint8 *p = id.Data() + ((usize)(k * 16u + j) * 16u + i) * 4u;
								p[0] = uint8((i * 255u) / 15u);
								p[1] = uint8((j * 255u) / 15u);
								p[2] = uint8((k * 255u) / 15u);
								p[3] = 255;
							}
					mLUTReels = false;
					(void)SetColorGradingLUT(id.Data(), 16u);
					return false;
				}
			}
			mLUTSize = size;
			mCfg.lutSize = size;
			mLUTReels = true;
			mLUTRacine = indexRacine;
			mDevice->WriteTextureRegion(mLUTTex, demi.Data(), 0, 0, 0, size, size, size, 0, 0, 0);
			return true;
		}

		float32 NkPostProcessStack::GammaCouleurLUT() const {
			// la regle de ExecuteRHI (p0.y) et de pp_tonemap (pow seulement si gamma > 1,01)
			const float32 g = GammaSortie();
			return g > 1.01f ? g : 1.f;
		}

		float32 NkPostProcessStack::GammaSortie() const {
			if (mDevice && mDevice->IsSwapchainSrgb())
				return 1.0f;
			// (15/12/2026, A1-bis) x^(1/2,2) n'est pas le sRGB : a 0,01 de lumiere il ecrit 31 au lieu de 25 (sur 255), et le
			// traceur, lui, ecrit la vraie courbe. ALLUMEE PAR DEFAUT depuis le 15/12/2026 au soir (rendu-tr-socle-12), apres un
			// avant/apres regarde de PV3DE et de NkAnimaEditor : la piece d'essai passe de dE 1,57 a 1,15 contre le traceur.
			// CONTRE-EPREUVE : NK_SORTIE_SRGB=0 rend l'ancienne image au pixel (a poser pour comparer a une reference d'avant).
			// Un gamma choisi par l'application (autre que 2,2) reste une puissance.
			static const bool sSrgb = [] {
				const bool kParDefaut = true;
				const char *v = env::GetEnvVar("NK_SORTIE_SRGB");
				return v && v[0] ? v[0] == '1' : kParDefaut;
			}();
			const bool gammaCourant = mCfg.gamma > 2.19f && mCfg.gamma < 2.21f;
			return sSrgb && gammaCourant ? kNkGammaSortieSrgb : mCfg.gamma;
		}

		NkTexHandle NkPostProcessStack::RunFXAA(NkICommandBuffer *cmd, NkTexHandle ldr) {
			// Phase L : push 16 bytes (invResW, invResH, yFlipUV, _pad) pour matcher
			// le pipeline range NK_SLStage_All_Graphics du VS+FS (cf. pp_fxaa.{vert,frag}.vk.glsl).
			struct PC {
					float invResW, invResH, yFlipUV, _pad;
			} pc;

			pc.invResW = 1.0f / (float)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float)(mH > 0 ? mH : 1);
			pc.yFlipUV = -1.f; // FBO custom : Y-flip pour matcher la convention
			pc._pad = 0.f;
			DrawFullscreen(cmd, mPipeFXAA, ldr, &pc, sizeof(pc));
			return mFinalTex;
		}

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
			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
									mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL); // Metal = conventions VK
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
			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
									mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL); // Metal = conventions VK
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
			//                   (rendu-tr-socle-33, 22/12/2026 : PERIME pour DX, -1 partout ; voir pc.p1[1] plus bas)
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GFX_API_OPENGL;
			const bool isVK = (api == NkGraphicsApi::NK_GFX_API_VULKAN ||
							   api == NkGraphicsApi::NK_GFX_API_METAL); // Metal = conventions VK
			const bool isDX = (api == NkGraphicsApi::NK_GFX_API_DX11 || api == NkGraphicsApi::NK_GFX_API_DX12);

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
			// (02/12/2026, trr21, D2) |p1.x| = 2 : la lecture au centre du texel de profondeur (pp_ssao.frag.nksl,
			// NkCentreTexel) ; le VS ne lit que le signe. 1 : le calcul d'avant (un exe d'avant pousse +-1).
			if (NkSsaoCentreTexel(env::GetEnvVar("NK_SSAO_CENTRE_TEXEL"), mCfg.ssaoCentreTexel))
				pc.p1[0] *= 2.f;
			// pc.p1[1] = isDX ? +1.f : -1.f; // (avant rendu-tr-socle-33)
			// (22/12/2026, rendu-tr-socle-33) ndcYSign = -1 SOUS DX AUSSI. Le +1 de DX date du temps ou le generateur HLSL
			// niait Y en sortie du nuanceur de sommets (voir le TAA, plus bas : « calibres au temps ou le generateur HLSL
			// niait Y »). Il ne le nie plus : la profondeur DX est stockee origine en HAUT, comme sous Vulkan, et +1
			// reconstruisait le MIROIR du monde (reflechi par le plan horizontal de la camera). La SSAO classique ne le voit
			// pas (elle ne depend que de la geometrie relative : invariante par isometrie), l'ombre de contact si : ses rayons
			// montent selon l'axe Y DU MONDE. Mesure (sans carte) : sous DX11 WARP, la normale du sol reconstruite pointait
			// vers le bas (sonde 1 : 0,15 de pas valides sur le sol, 0,13 au calcul numpy du miroir, 0,99 avec -1) ; le
			// contact tombait sur le bas de la boule au lieu du sol (outils/simuler_33.py : avec +1, recouvrement 0,40 du
			// defaut DX et 0,04 de Vulkan ; avec -1, 0,52 de Vulkan). Vulkan et OpenGL : -1, inchanges.
			// NK_SSAO_NDCY : le signe impose (mesure, contre-epreuve ; NK_SSAO_NDCY=1 rend l'ancien DX). Absente : -1.
			pc.p1[1] = -1.f;
			(void)isDX;
			{
				float32 signeImpose = 0.f;
				if (NkLireReelSigne(env::GetEnvVar("NK_SSAO_NDCY"), signeImpose) && signeImpose != 0.f)
					pc.p1[1] = signeImpose;
			}
			pc.p1[2] = mCfg.ssaoBias > 0.f ? mCfg.ssaoBias : 0.025f;
			pc.p1[3] = frame.ortho ? 1.f : 0.f;
			// (22/12/2026, rendu-tr-socle-31) L'OMBRE DE CONTACT (NkPostConfig::contact) : la meme passe, a ses propres rayon,
			// biais et force, quand la SSAO est eteinte (la passe ne tourne alors que pour elle : NkRendererImpl, hasSSAO).
			// La SSAO allumee garde ses valeurs, au bit. NK_OMBRE_CONTACT_RAYON, _BIAIS, _FORCE : les leviers de la mesure.
			if (NkOmbreContact(env::GetEnvVar("NK_OMBRE_CONTACT"), mCfg.ssao, mCfg.contact)) {
				const float32 r = NkOmbreContactReglage(env::GetEnvVar("NK_OMBRE_CONTACT_RAYON"), mCfg.contactRayon);
				pc.p0[2] = r > 0.01f ? r : 0.01f;
				pc.p0[3] = NkOmbreContactReglage(env::GetEnvVar("NK_OMBRE_CONTACT_FORCE"), mCfg.contactForce);
				// pc.p1[2] = NkOmbreContactReglage(env::GetEnvVar("NK_OMBRE_CONTACT_BIAIS"), mCfg.contactBiais); // (s31a)
				// (s31b) p1.z <= -1 : le mode « contact » du shader (pp_ssao.frag.nksl : seuls les occludeurs qui font face
				// comptent ; la SSAO generique assombrissait tous les plis de la piece, que le traceur n'assombrit pas)
				pc.p1[2] = -1.f - NkOmbreContactReglage(env::GetEnvVar("NK_OMBRE_CONTACT_BIAIS"), mCfg.contactBiais);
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

		// (22/12/2026, rendu-tr-socle-32) avec la profondeur : voir l'en-tete et pp_ssaoblur.frag.nksl
		void NkPostProcessStack::DrawSSAOBlurPass(NkICommandBuffer *cmd, NkTextureHandle aoSrc, NkTextureHandle depthSrc,
												  uint32 ssaoW, uint32 ssaoH) {
			if (!cmd || !mPipeSSAOBlur.IsValid() || !aoSrc.IsValid())
				return;

			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkSamplerHandle sampP = mResources ? mResources->GetSamplerNearestClamp() : NkSamplerHandle{};
			if (!sampP.IsValid())
				return;

			// NkDescSetHandle set = mBloomSets[mBloomSetCursor % kBloomDescSets]; // (avant rendu-tr-socle-32)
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

			bool isVK = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
									mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL); // Metal = conventions VK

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
			// (rendu-tr-socle-32) le flou qui respecte la profondeur, sous l'ombre de contact seulement ;
			// NK_OMBRE_CONTACT_FLOU=0 : le flou d'avant sous l'ombre de contact (levier de mesure)
			if (depthSrc.IsValid() && NkOmbreContact(env::GetEnvVar("NK_OMBRE_CONTACT"), mCfg.ssao, mCfg.contact)) {
				const char *flou = env::GetEnvVar("NK_OMBRE_CONTACT_FLOU");
				if (!(flou && flou[0] == '0' && flou[1] == '\0'))
					pc._pad = 1.f;
				// (23/12/2026, rendu-tr-socle-36) SOUS DX, LA PROFONDEUR EST LUE AU POINT MIROIR DE L'OCCLUSION. Les deux passes
				// plein ecran (SSAO, ce flou) gardent yFlipUV = +1 sous DX et le HLSL ne retourne rien : la SSAO ecrit l'occlusion
				// en miroir de la profondeur, ce flou la relit en miroir (elle redevient droite pour le compositing), mais lit
				// la profondeur, rendue par la geometrie a l'endroit, aux MEMES coordonnees : ses poids venaient du point miroir
				// (au contact de la boule, un mur lisse : des poids gaussiens, le flou d'avant ; les profils de WARP s33c et de
				// Vulkan NK_OMBRE_CONTACT_FLOU=0 sont egaux ligne a ligne, outils/juger_36b.py : le creux a 455 au lieu de 452).
				// 2 = le flou qui respecte la profondeur ET la lit en miroir (pp_ssaoblur.frag.nksl, NkProfFlou). Vulkan et
				// Metal (les deux retournees) et OpenGL (la profondeur retournee par flip_vert_y, comme l'occlusion) : 1, inchanges.
				// NK_OMBRE_CONTACT_FLOU_MIROIR=0 : 1 sous DX aussi (l'avant, la contre-epreuve).
				const bool isDXf = mDevice && (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_DX11 ||
											   mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_DX12);
				const char *miroir = env::GetEnvVar("NK_OMBRE_CONTACT_FLOU_MIROIR");
				const bool miroirOff = miroir && miroir[0] == '0' && miroir[1] == '\0';
				if (pc._pad > 0.5f && isDXf && !miroirOff)
					pc._pad = 2.f;
			}
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);

			cmd->Draw(3, 1, 0, 0);
		}

		// =====================================================================
		// Phase L V1 — AUTO-EXPOSURE (2026-07-30)
		// =====================================================================
		// Force d'auto-exposure effective : config, ou override d'environnement
		// NK_AUTOEXP (pratique pour un A/B sans recompiler ni modifier une app —
		// meme motif que NK_HDR_CLAMP dans ExecuteRHI). Lu une seule fois.
		static float32 NkAutoExpStrength(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		static float32 NkAutoExpSpeed(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP_SPEED");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		// (28/11/2026, noge-realisme-2) la tolerance de l'exposition, en IL : config, ou NK_AUTOEXP_TOLERANCE (0 : coupee,
		// la contre-epreuve). Lu une seule fois, meme motif que NK_AUTOEXP_SPEED.
		static float32 NkAutoExpTolerance(float32 fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static float32 sEnv = 0.f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_AUTOEXP_TOLERANCE");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (float32)atof(v);
				}
			}
			const float32 t = sHasEnv ? sEnv : fromConfig;
			return t > 0.f ? t : 0.f;
		}

		bool NkPostProcessStack::IsAutoExposureEnabled() const {
			if (!mPipeAutoExp.IsValid() || !mLumaRT[0].IsValid() || !mLumaRT[1].IsValid())
				return false;
			return NkAutoExpStrength(mCfg.autoExposureStrength) > NkPostConfig::kAutoExposureOn;
		}

		NkTextureHandle NkPostProcessStack::GetAvgLumaTexRHI() const {
			if (mLumaWrite < 0 || !mTex)
				return NkTextureHandle{};
			return mTex->GetRHIHandle(mLumaRT[mLumaWrite].GetColorHandle());
		}

		void NkPostProcessStack::RunAutoExposure(NkICommandBuffer *cmd, NkTextureHandle hdrIn,
												 NkTextureHandle bloomIn, float32 bloomStrength,
												 float32 dtSeconds) {
			if (!cmd || !hdrIn.IsValid() || !IsAutoExposureEnabled())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			// dt : mesure interne si l'appelant n'en fournit pas. La premiere frame
			// n'a pas de delta significatif -> 0 (le shader prend alors la cible
			// directement puisque l'etat precedent est nul).
			float32 dt = dtSeconds;
			// (02/12/2026, trr26) (E) LE PAS FIXE DES CAPTURES. L'adaptation suit le temps REEL entre deux images ; sa cible
			// (la moyenne de 256 points du HDR) bouge d'une image a l'autre avec la gigue du TAA. Mesure (NogeDemo --capture,
			// OpenGL) : l'image capturee change d'une course a l'autre, AVEC OU SANS variable (exe trr26b : defaut cef0d3b9
			// puis aad2c7c9) ; sans l'exposition automatique, ou sans le TAA, elle ne change plus. La variable « sans effet »
			// du -24 n'etait qu'un tirage de plus. NK_AUTOEXP_PAS=<secondes> (> 0) : chaque image avance de ce pas, quel que
			// soit le rythme (une capture, un banc : deux courses au bit) ; absente, le temps reel, comme avant.
			static const float32 sPasFixe = [] {
				float32 p = 0.f;
				const char *v = env::GetEnvVar("NK_AUTOEXP_PAS");
				if (!v || !NkLireReelSigne(v, p) || !(p > 0.f))
					p = 0.f;
				return p;
			}();
			if (dt < 0.f && sPasFixe > 0.f) {
				dt = mAutoExpClockStarted ? sPasFixe : 0.f; // la premiere image : 0, comme le chemin du temps reel
				mAutoExpClockStarted = true;
			}
			if (dt < 0.f) {
				if (!mAutoExpClockStarted) {
					// Premiere frame : on ARME l'horloge, la duree rendue par
					// Reset() ne mesure encore rien -- ecartee explicitement.
					(void)mAutoExpClock.Reset();
					mAutoExpClockStarted = true;
					dt = 0.f;
				} else {
					dt = (float32)mAutoExpClock.Reset().ToSeconds();
					// Garde-fou : un hoquet (chargement, breakpoint) ne doit pas
					// teleporter l'adaptation.
					if (dt > 0.25f)
						dt = 0.25f;
				}
			}

			// Ping-pong : on ECRIT dans l'index libre, on LIT celui de la frame
			// precedente. Premiere execution : la cible de lecture n'a jamais ete
			// rendue, elle vaut 0 -> le shader detecte l'amorcage (prev <= 0).
			const int write = (mLumaWrite < 0) ? 0 : (1 - mLumaWrite);
			const int read = 1 - write;

			NkTextureHandle prevTex = mTex ? mTex->GetRHIHandle(mLumaRT[read].GetColorHandle()) : NkTextureHandle{};

			NkDescSetHandle set = mAutoExpSets[mAutoExpSetCursor % kAutoExpDescSets];
			mAutoExpSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, hdrIn, samp);
			// prevTex invalide au premier passage : on binde le HDR pour ne pas
			// laisser un slot non initialise (UB sur certains backends). Le shader
			// ignore la valeur puisqu'elle ne sera pas <= 0 dans ce cas ; d'ou le
			// clear explicite ci-dessous a la premiere frame.
			// (02/12/2026, trr26) (E) L'AMORCAGE LIT UN ZERO, PAS UNE CIBLE JAMAIS ECRITE. Au premier passage, prevTex est
			// mLumaRT[read], que personne n'a encore rendu : son contenu est INDEFINI. Mesure (NogeDemo, OpenGL) : une
			// variable d'environnement SANS AUCUN SENS (NK_ZZZ_RIEN=1) rendait une image differente d'une course a l'autre
			// (aad2c7c9, a2095c28 ; le defaut, stable, 0040317c) ; sans l'exposition automatique (NK_NOGE_EXPO=0), la meme
			// variable ne changeait plus rien. Le reste lu partait comme exposition (dt = 0 : k = 0), puis convergeait avec le
			// temps REEL entre deux images : un ecart qui depend du rythme. « Elle vaut 0 » (le commentaire d'avant) etait
			// vrai par chance. Desormais la texture NOIRE des ressources (.r = 0 : le nuanceur prend la cible, l'amorcage
			// voulu) ; NK_AUTOEXP_AMORCAGE_MUTATION=1 : l'ancienne liaison (la contre-epreuve du banc).
			static const bool sAmorcageMutation = env::GetEnvVar("NK_AUTOEXP_AMORCAGE_MUTATION") != nullptr;
			const NkTextureHandle zeroTex = mResources ? mResources->GetBlackTex() : NkTextureHandle{};
			NkTextureHandle prevLie = prevTex.IsValid() ? prevTex : hdrIn;
			if (mLumaWrite < 0 && zeroTex.IsValid() && !sAmorcageMutation)
				prevLie = zeroTex;
			// mDevice->BindTextureSampler(set, 1, prevTex.IsValid() ? prevTex : hdrIn, samp); // (avant trr26)
			mDevice->BindTextureSampler(set, 1, prevLie, samp);
			// Le halo. Absent (bloom eteint) : on rebinde le HDR pour ne pas laisser
			// un slot vide, et hasBloom=0 dit au shader de l'ignorer.
			const bool aeHasBloom = bloomIn.IsValid() && bloomStrength > 0.f;
			mDevice->BindTextureSampler(set, 2, aeHasBloom ? bloomIn : hdrIn, samp);

			// La cible 1x1 n'est PAS un transient du RenderGraph : on gere son
			// render pass ici (meme modele que la passe d'ombres).
			// clear a 0 UNIQUEMENT au premier passage : sinon on effacerait l'etat
			// precedent... qui est justement dans l'AUTRE cible, donc le clear est
			// inoffensif — on le garde a 0 pour un demarrage deterministe.
			mLumaRT[write].BeginRender(cmd, NkVec4f{0.f, 0.f, 0.f, 1.f}, false);
			cmd->BindGraphicsPipeline(mPipeAutoExp);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 dt, speed, minLuma, maxLuma;
					float32 bloomStr, hasBloom, pad0, pad1;
			} pc;

			pc.dt = (mLumaWrite < 0) ? 0.f : dt; // amorcage : saut direct sur la cible
			// (19/11/2026, temps-reel-realiste-12) LE MODE FILM ne depend pas du rythme des images : l'adaptation suivait le
			// temps ECOULE entre deux sous-images (dt), et deux courses du meme film differaient d'un niveau (critere F7-2 du
			// -11 : 5 images sur 81 au bit). En mode film, le SAUT DIRECT sur la cible (k = 1 - exp(-dt x vitesse) = 1 dans
			// PP_AutoExposure ; dt = 0 y FIGERAIT la valeur d'avant, qui depend elle aussi du rythme) : chaque image a
			// l'exposition de sa propre moyenne, la meme d'une course a l'autre. (Avec une description, le mode film a deja
			// l'exposition FIXE de la scene : NKCraft, NkRenduRealiste.) NK_FILM_EXPO_LIBRE=1 : le chemin d'avant (la
			// contre-epreuve).
			static const bool sFilmExpoLibre = env::GetEnvVar("NK_FILM_EXPO_LIBRE") != nullptr;
			if (NkFilm().actif && !sFilmExpoLibre) {
				pc.dt = 1.0e4f;
				// (02/12/2026, trr26) RETIRE : cette ligne LISAIT pc.speed avant toute ecriture (une lecture non initialisee),
				// et la ligne suivante l'ecrasait toujours : elle ne changeait rien, sauf a lire un reste de la pile.
				// pc.speed = pc.speed > 1.f ? pc.speed : 1.f;
			}
			pc.speed = NkAutoExpSpeed(mCfg.autoExposureSpeed);
			pc.minLuma = mCfg.autoExposureMinLuma > 0.f ? mCfg.autoExposureMinLuma : 0.0001f;
			pc.maxLuma = mCfg.autoExposureMaxLuma > pc.minLuma ? mCfg.autoExposureMaxLuma : 8.f;
			pc.bloomStr = aeHasBloom ? bloomStrength : 0.f;
			pc.hasBloom = aeHasBloom ? 1.f : 0.f;
			// (28/11/2026, noge-realisme-2) la tolerance avec hysteresis (PP_AutoExposure) : 0 = l'adaptation d'avant
			pc.pad0 = NkAutoExpTolerance(mCfg.autoExposureToleranceIL);
			pc.pad1 = pc.pad0 > 0.f ? (mCfg.autoExposureArretIL < pc.pad0 ? mCfg.autoExposureArretIL : pc.pad0) : 0.f;
			// L'AMORCAGE, avec la tolerance seulement : dt = 0 y laissait l'exposition sur la valeur LUE (au premier
			// passage, le texel central du HDR, lie a la place de l'historique absent), puis elle convergeait pendant
			// plusieurs secondes (route du banc : encore en marche apres 64 images de chauffe). dt < 0 dit au nuanceur
			// de sauter sur la cible. Sans tolerance, le chemin d'avant (dt = 0) reste tel quel.
			if (pc.pad0 > 0.f && mLumaWrite < 0)
				pc.dt = -1.f;
			// (24/12/2026, nogee-materiaux-1) avec la tolerance, PP_AutoExposure adapte en LOGARITHME (le retour apres une vue
			// claire prenait 20 a 80 s en lineaire). NK_AUTOEXP_LINEAIRE=1 : la vitesse passe en negatif, le nuanceur reprend
			// le lineaire d'avant (la contre-epreuve du banc des ombres de Nogee).
			static const bool sAutoExpLineaire = env::GetEnvVar("NK_AUTOEXP_LINEAIRE") != nullptr;
			if (sAutoExpLineaire && pc.pad0 > 0.f)
				pc.speed = -pc.speed;
			// (24/12/2026, nogee-materiaux-1) ESSAI RETIRÉ (« l'arrêt attend la cible », sans effet mesuré : voir
			// pp_autoexposure.frag.nksl) ; sa contre-épreuve, gardée pour la lecture :
			// static const bool sAutoExpArretAncien = env::GetEnvVar("NK_AUTOEXP_ARRET_ANCIEN") != nullptr;
			// if (sAutoExpArretAncien && pc.pad0 > 0.f && pc.pad1 > 0.f)
			// 	pc.pad1 = -pc.pad1;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			mLumaRT[write].EndRender(cmd);

			mLumaWrite = write;

			// Le releve suit la mesure : la cible qu'on vient d'ecrire part vers
			// la case courante de l'anneau, on lira celle d'il y a deux frames.
			PumpExposureReadback(cmd);

			// (18/11, trr6) l'exposition locale : sa grille de luminance, dans la meme passe (meme lecture du HDR).
			if (mExpoLocHautes > 0.f)
				RunGrilleLocale(cmd, hdrIn);
		}

		// ── (18/11/2026, temps-reel-realiste-6) L'EXPOSITION LOCALE ─────────────
		// Une grille de log2 L (~W/32 x H/32, RGBA16F, cible PERSISTANTE hors graphe comme les cibles 1x1 de la mesure)
		// et une variante du rendu des tons qui la lit (PP_TonemapLE, une liaison de plus). Creees au premier usage :
		// une application qui ne la demande pas ne charge rien de plus.
		void NkPostProcessStack::SetExpositionLocale(float32 hautes, float32 ombres) {
			mExpoLocHautes = hautes > 0.f ? (hautes > 1.f ? 1.f : hautes) : 0.f;
			mExpoLocOmbres = ombres > 0.f ? (ombres > 1.f ? 1.f : ombres) : 1.f;
		}

		// (18/11/2026, trr7) la force : 0 eteinte, 1 le reglage plein, le contraste lineaire entre les deux
		void NkPostProcessStack::ExpositionLocaleDepuisForce(float32 force, float32 *hautes, float32 *ombres) {
			const float32 f = force > 0.f ? (force > 1.f ? 1.f : force) : 0.f;
			if (hautes)
				*hautes = f > 0.f ? 1.f - f * (1.f - kExpoLocaleHautesPleine) : 0.f;
			if (ombres)
				*ombres = 1.f - f * (1.f - kExpoLocaleOmbresPleine);
		}

		void NkPostProcessStack::SetExpositionLocaleForce(float32 force) {
			float32 h = 0.f, o = 1.f;
			ExpositionLocaleDepuisForce(force, &h, &o);
			SetExpositionLocale(h, o);
		}

		bool NkPostProcessStack::EnsureExpositionLocale() {
			if (mPipeExpoLoc.IsValid() && mPipeToneLE.IsValid())
				return true;
			if (mExpoLocEssayee || !mShaderLib || !mDevice || !mInputTexLayout.IsValid())
				return false;
			mExpoLocEssayee = true;
			// la grille d'abord : son render pass sert au pipeline (RGBA16F sans profondeur, comme les cibles 1x1)
			mExpoLocW = (mW + 16u) / 32u > 0u ? (mW + 16u) / 32u : 1u;
			mExpoLocH = (mH + 16u) / 32u > 0u ? (mH + 16u) / 32u : 1u;
			{
				NkRenderTargetDesc rtd;
				rtd.width = mExpoLocW;
				rtd.height = mExpoLocH;
				rtd.hdr = true;
				rtd.depth = false;
				rtd.name = NkString("ExpoLocaleGrille");
				mExpoLocRT.Init(mDevice, mTex, rtd);
			}
			auto progG = mShaderLib->LoadOrCompileVF("PP_LocalExposure", "", "");
			if (progG.IsValid())
				mShaderExpoLoc = mShaderLib->GetRHIHandle(progG);
			auto progT = mShaderLib->LoadOrCompileVF("PP_TonemapLE", "", "");
			if (progT.IsValid())
				mShaderToneLE = mShaderLib->GetRHIHandle(progT);
			if (mShaderExpoLoc.IsValid() && mExpoLocRT.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderExpoLoc;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_LocalExposure";
				pd.renderPass = mExpoLocRT.GetRenderPass();
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16); // (largeur, hauteur, _, _)
				pd.descriptorSetLayouts.PushBack(mInputTexLayout);
				mPipeExpoLoc = mDevice->CreateGraphicsPipeline(pd);
				for (int i = 0; i < kExpoLocDescSets; i++)
					mExpoLocSets[i] = mDevice->AllocateDescriptorSet(mInputTexLayout);
			}
			if (mShaderToneLE.IsValid()) {
				// le jeu du rendu des tons, plus la liaison 5 (la grille)
				NkDescriptorSetLayoutDesc lay;
				for (uint32 b = 0; b < 6; b++)
					lay.Add(b, NkDescriptorType::NK_DescriptorType_Combined_Image_Sampler, ::nkentseu::NkShaderStage::NK_SLStage_All_Graphics);
				mToneLELayout = mDevice->CreateDescriptorSetLayout(lay);
				mToneLESet = mDevice->AllocateDescriptorSet(mToneLELayout);
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderToneLE;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_ToneLE";
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 64); // comme PP_Tone
				if (mToneLELayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mToneLELayout);
				mPipeToneLE = mDevice->CreateGraphicsPipeline(pd);
			}
			logger.Info("[NkPostProcessStack] EXPOSITION LOCALE : grille {0}x{1}, nuanceurs {2}/{3}, pipelines {4}/{5}\n",
						mExpoLocW, mExpoLocH, mShaderExpoLoc.IsValid() ? 1 : 0, mShaderToneLE.IsValid() ? 1 : 0,
						mPipeExpoLoc.IsValid() ? 1 : 0, mPipeToneLE.IsValid() ? 1 : 0);
			return mPipeExpoLoc.IsValid() && mPipeToneLE.IsValid();
		}

		void NkPostProcessStack::RunGrilleLocale(NkICommandBuffer *cmd, NkTextureHandle hdrIn) {
			if (!cmd || !hdrIn.IsValid() || !EnsureExpositionLocale())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			// la taille suit l'image (une case ~32 px) : recreee si elle change (le pipeline reste : meme format)
			const uint32 gw = (mW + 16u) / 32u > 0u ? (mW + 16u) / 32u : 1u;
			const uint32 gh = (mH + 16u) / 32u > 0u ? (mH + 16u) / 32u : 1u;
			if (gw != mExpoLocW || gh != mExpoLocH) {
				NkRenderTargetDesc rtd;
				rtd.width = gw;
				rtd.height = gh;
				rtd.hdr = true;
				rtd.depth = false;
				rtd.name = NkString("ExpoLocaleGrille");
				mExpoLocRT.Shutdown();
				mExpoLocRT.Init(mDevice, mTex, rtd);
				mExpoLocW = gw;
				mExpoLocH = gh;
				mExpoLocGrilleEcrite = false;
				if (!mExpoLocRT.IsValid())
					return;
			}
			NkDescSetHandle set = mExpoLocSets[mExpoLocSetCursor % kExpoLocDescSets];
			mExpoLocSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, hdrIn, samp);
			mExpoLocRT.BeginRender(cmd, NkVec4f{0.f, 0.f, 0.f, 1.f}, false);
			cmd->BindGraphicsPipeline(mPipeExpoLoc);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[4] = {(float32)gw, (float32)gh, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			mExpoLocRT.EndRender(cmd);
			mExpoLocGrilleEcrite = true;
		}

		// ── ANNEAU DE RELEVE : L'EXPOSITION REELLE REDESCEND VERS LE CPU ─────
		// Demi-flottant -> flottant. La cible de luminance est RGBA16F : la
		// valeur utile est le premier canal, sur 16 bits. Decode ici plutot que
		// d'aller chercher une dependance pour dix lignes.
		static float32 NkHalfToFloat(uint16 h) {
			const uint32 s = (uint32)(h >> 15) & 0x1u;
			const uint32 e = (uint32)(h >> 10) & 0x1Fu;
			const uint32 m = (uint32)h & 0x3FFu;
			uint32 bits;
			if (e == 0) {
				if (m == 0) {
					bits = s << 31; // +/- zero
				} else {
					// Sous-normal : on normalise a la main.
					uint32 ee = 0, mm = m;
					while ((mm & 0x400u) == 0) {
						mm <<= 1;
						ee++;
					}
					mm &= 0x3FFu;
					bits = (s << 31) | ((127 - 15 - ee + 1) << 23) | (mm << 13);
				}
			} else if (e == 31) {
				bits = (s << 31) | 0x7F800000u | (m << 13); // inf / NaN
			} else {
				bits = (s << 31) | ((e + 127 - 15) << 23) | (m << 13);
			}
			float32 f;
			memcpy(&f, &bits, sizeof(f));
			return f;
		}

		void NkPostProcessStack::PumpExposureReadback(NkICommandBuffer *cmd) {
			// CETTE FONCTION NE TOURNE QUE SOUS AUTO ACTIVE, et ce n'est pas une
			// hypothese : son unique appelant est RunAutoExposure, qui retourne
			// avant si !IsAutoExposureEnabled(). Le cas « auto eteinte » est donc
			// traite dans ResolvedExposure(), la ou la question est posee.
			//
			// IL Y AVAIT ICI UNE BRANCHE « auto eteinte », annoncee « deliberee,
			// pas un cas degrade » : elle etait INATTEIGNABLE, et son commentaire
			// est precisement ce qui a dissuade d'aller verifier qui l'appelait.
			// La garde ecrite pour poser l'exposition manuelle etait morte, donc
			// personne ne la posait -- c'est la cause du cas 4.
			if (!cmd || !mDevice || mLumaWrite < 0 || mLumaReadDisabled)
				return;
			NkTextureHandle src = GetAvgLumaTexRHI();
			if (!src.IsValid())
				return;

			// Creation paresseuse des trois cases. 256 octets : un 1x1 RGBA16F
			// tient sur 8, mais les alignements de ligne des dorsales sont plus
			// larges et une case trop juste tronquerait la copie en silence.
			for (int i = 0; i < kLumaReadRing; i++) {
				if (!mLumaReadBuf[i].IsValid()) {
					// NkBufferDesc::Staging, PAS un desc construit a la main : un
					// tampon D3D11 en USAGE_STAGING doit avoir des drapeaux de
					// liaison NULS. Un `NkBufferDesc{}` garde son bind par defaut
					// (0x1) et CreateBuffer rend E_INVALIDARG -- constate par le
					// journal, trois erreurs par frame puis plantage.
					NkBufferDesc bd = NkBufferDesc::Staging(256);
					bd.usage = NkResourceUsage::NK_ResourceUsage_Readback;
					mLumaReadBuf[i] = mDevice->CreateBuffer(bd);
					// Une creation qui echoue ne doit pas etre retentee a chaque
					// frame : on cesse d'essayer et l'affichage reste a « — »,
					// plutot que d'inonder le journal en boucle.
					if (!mLumaReadBuf[i].IsValid()) {
						mLumaReadDisabled = true;
						return;
					}
				}
			}

			const int wr = mLumaReadCursor % kLumaReadRing;
			if (mLumaReadBuf[wr].IsValid()) {
				NkBufferTextureCopyRegion rg{};
				rg.width = 1;
				rg.height = 1;
				cmd->CopyTextureToBuffer(src, mLumaReadBuf[wr], rg);
				if (mLumaReadFilled < kLumaReadRing)
					mLumaReadFilled++;
			}
			mLumaReadCursor = (mLumaReadCursor + 1) % kLumaReadRing;

			// On lit la case ecrite il y a DEUX frames : elle est certainement
			// prete, donc aucun Map bloquant ne peut nous faire attendre. Tant que
			// l'anneau n'est pas rempli, rien a lire -- et surtout rien a inventer.
			if (mLumaReadFilled < kLumaReadRing) {
				mResolvedStaleFrames++;
				return;
			}
			const int rd = mLumaReadCursor % kLumaReadRing;
			if (!mLumaReadBuf[rd].IsValid()) {
				mResolvedStaleFrames++;
				return;
			}
			NkMappedMemory mm = mDevice->MapBuffer(mLumaReadBuf[rd], 0, 8);
			if (!mm.ptr) {
				// La copie peut echouer EN SILENCE cote RHI (garde MSAA). On ne
				// fabrique pas de valeur : on vieillit celle qu'on a.
				mResolvedStaleFrames++;
				return;
			}
			uint16 raw = 0;
			memcpy(&raw, mm.ptr, sizeof(raw));
			mDevice->UnmapBuffer(mLumaReadBuf[rd]);
			const float32 avgLuma = NkHalfToFloat(raw);

			// Meme formule que le tonemap, sinon l'affichage mentirait sur ce que
			// l'image fait reellement.
			float32 expo = mCfg.exposure;
			if (avgLuma > 0.f) {
				const float32 key = mCfg.autoExposureKey;
				float32 autoExp = key / (avgLuma > 0.0001f ? avgLuma : 0.0001f);
				const float32 lo = mCfg.autoExposureMinExp;
				const float32 hi = mCfg.autoExposureMaxExp;
				autoExp = autoExp < lo ? lo : (autoExp > hi ? hi : autoExp);
				float32 k = NkAutoExpStrength(mCfg.autoExposureStrength);
				k = k < 0.f ? 0.f : (k > 1.f ? 1.f : k);
				expo = expo + (autoExp - expo) * k;
			}
			// Jamais 0 : un seuil ancre sur cette valeur partirait a l'infini.
			mResolvedExposure = expo > 0.0001f ? expo : 0.0001f;
			mResolvedValid = true;
			mResolvedStaleFrames = 0;
		}

		bool NkPostProcessStack::ResolvedExposure(float32 *out, bool *stale) const {
			// ── HORS AUTO : LE CPU CONNAIT DEJA LA REPONSE ───────────────────
			// L'exposition effective est celle de la config, immediatement et
			// sans aucun releve. On repond ICI, au point ou la question est
			// POSEE, et non dans le pompage de l'anneau : c'est le seul endroit
			// qui vaut pour TOUS les consommateurs (bright pass, panneau) et a
			// TOUT instant -- y compris a la construction du graphe, qui a lieu
			// hors frame et ne verrait pas une valeur posee par le rendu.
			//
			// CE QUE CE COURT-CIRCUIT CORRIGE, mesure a l'appui (cas 4) : apres
			// extinction de l'auto, mResolvedExposure gardait la derniere valeur
			// relevee (5,1513 sur une scene a ambiance 0,050), mResolvedValid
			// restait vrai, et RIEN ne les rafraichissait ni ne les perimait --
			// mResolvedStaleFrames lui-meme n'est incremente que par le pompage,
			// qui ne tourne plus. Le seuil de bloom s'ancrait donc sur une
			// exposition d'un etat revolu : bloomThr 1,19 au lieu de 6,15, d'ou
			// le cube surexpose et le retour de la bouillie lumineuse.
			if (!IsAutoExposureEnabled()) {
				if (out)
					*out = mCfg.exposure > 0.f ? mCfg.exposure : 1.f;
				// Aucune mesure n'est en vol : il n'y a rien qui puisse perimer.
				if (stale)
					*stale = false;
				return true;
			}
			if (out)
				*out = mResolvedExposure;
			// Deux frames de retard sont NORMALES (c'est l'anneau) ; au-dela, les
			// releves ont cesse d'arriver et l'appelant doit le dire.
			if (stale)
				*stale = mResolvedStaleFrames > kLumaReadRing;
			return mResolvedValid;
		}

		// =====================================================================
		// Phase L — TAA (Temporal Anti-Aliasing, 2026-07-30)
		// =====================================================================
		// Active par la config (postProcess.taa) ou l'override NK_TAA (A/B sans
		// recompiler, meme motif que NK_AUTOEXP / NK_HDR_CLAMP).
		static bool NkTAAEnabledEnv(bool fromConfig) {
			static int sInit = 0;
			static bool sHasEnv = false;
			static bool sEnv = false;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_TAA");
				if (v && v[0]) {
					sHasEnv = true;
					sEnv = (v[0] != '0');
				}
			}
			return sHasEnv ? sEnv : fromConfig;
		}

		// Poids de l'historique : plus il est haut, plus l'image est lisse mais
		// plus les objets mobiles trainent. 0.9 = compromis courant (10 % de
		// nouveau par frame -> convergence en ~20 frames).
		static float32 NkTAABlend() {
			static int sInit = 0;
			static float32 sVal = 0.9f;
			if (!sInit) {
				sInit = 1;
				const char *v = getenv("NK_TAA_BLEND");
				if (v && v[0])
					sVal = (float32)atof(v);
			}
			return sVal;
		}

		bool NkPostProcessStack::IsTAAEnabled() const {
			// Depend du SHADER et non du pipeline : le graph appelle cette methode au
			// moment ou il se construit, donc AVANT que le pipeline (lazy, RP-compatible
			// avec le framebuffer de la passe) ne puisse exister.
			if (!mShaderTAA.IsValid())
				return false;
			return NkTAAEnabledEnv(mCfg.taa);
		}

		// (02/12/2026, temps-reel-realiste-28) LE TAA DU FEUILLAGE (la demande de noge-rendu-8, voir l'en-tete) : le bit
		// 8192 des variantes, lu comme RunTAAInPass les lit (la variable posee l'emporte sur la configuration).
		bool NkPostProcessStack::TAAMasqueFeuillage() const {
			if (!IsTAAEnabled() || !NkTAAVersion2())
				return false;
			return NkTaaMasqueFeuillage(NkTaaVariantesBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariantes));
		}

		// le pipeline de PP_TAAF : celui de PP_TAA (meme disposition, memes 112 octets), son nuanceur charge a la premiere
		// demande ; un echec (nuanceur absent ou invalide) rend faux et RunTAAInPass garde PP_TAA (jamais un trou)
		bool NkPostProcessStack::EnsureTAAFPipeline(NkRenderPassHandle rp) {
			if (mPipeTAAF.IsValid())
				return true;
			if (!mShaderTAAFEssaye) {
				mShaderTAAFEssaye = true;
				if (mShaderLib) {
					auto prog = mShaderLib->LoadOrCompileVF("PP_TAAF", "", "");
					if (prog.IsValid())
						mShaderTAAF = mShaderLib->GetRHIHandle(prog);
				}
				logger.Info("[NkPostProcessStack] TAA du feuillage (PP_TAAF) : nuanceur valid={0}\n",
							mShaderTAAF.IsValid() ? 1 : 0);
			}
			if (!mShaderTAAF.IsValid() || !mDevice)
				return false;
			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAAF;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAAF";
			pd.renderPass = rp;
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 112);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAAF = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkPostProcessStack] TAA du feuillage : pipeline valid={0}\n", mPipeTAAF.IsValid() ? 1 : 0);
			return mPipeTAAF.IsValid();
		}

		bool NkPostProcessStack::EnsureTAAPipeline(NkRenderPassHandle rp) {
			if (mPipeTAA.IsValid())
				return true;
			if (!mShaderTAA.IsValid() || !mDevice)
				return false;

			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAA;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAA";
			pd.renderPass = rp; // RP de la passe du graph (cf. GetPassRenderPass)
			// 112 octets : mat4 reproj (64) + vec4 p0 + vec4 p1 + vec4 p2 (48).
			// Sous la garantie Vulkan (128) et sous les root constants DX12
			// (32 DWORDs = 128). Il reste donc UN vec4 de marge, pas deux.
			// p1 existe pour DISSOCIER yFlipUV (VS) de ndcYSign (FS) : ces deux
			// valeurs divergent par backend, les confondre cassait GL et DX.
			// p2 porte le signe Y des VECTEURS DE MOUVEMENT, qui est une TROISIEME
			// convention Y, distincte des deux autres -- la cible de mouvement suit
			// le NDC du dorsal sans retournement, ce qui ne coincide ni avec l'UV
			// d'echantillonnage ni avec le NDC reconstruit.
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 112);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAA = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[NkPostProcessStack] TAA pipeline (lazy) : valid={0}\n", mPipeTAA.IsValid() ? 1 : 0);
			return mPipeTAA.IsValid();
		}

		bool NkPostProcessStack::RunResolveMSInPass(NkICommandBuffer *cmd, NkTextureHandle couleurMS, NkTextureHandle profondeurMS,
													 uint32 echantillons, NkRenderPassHandle rp) {
			if (!cmd || !mDevice || !couleurMS.IsValid() || !profondeurMS.IsValid() || echantillons < 2)
				return false;
			if (!mShaderResolveMS.IsValid() && mShaderLib) {
				auto prog = mShaderLib->LoadOrCompileVF("PP_ResolveMS", "", "");
				if (prog.IsValid())
					mShaderResolveMS = mShaderLib->GetRHIHandle(prog);
				logger.Info("[NkPostProcessStack] ResolveMS shader : valid={0}\n", mShaderResolveMS.IsValid() ? 1 : 0);
			}
			if (!mShaderResolveMS.IsValid() || !mResolveMSLayout.IsValid())
				return false;
			// le pipeline suit la passe du graphe (son RP change quand le graphe se reconstruit)
			if (mPipeResolveMS.IsValid() && mPipeResolveMSRP.id != rp.id) {
				mDevice->DestroyPipeline(mPipeResolveMS);
				mPipeResolveMS = {};
			}
			if (!mPipeResolveMS.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderResolveMS;
				// la profondeur s'ECRIT (gl_FragDepth) sans test : la cible 1x est effacee juste avant
				pd.depthStencil = NkDepthStencilDesc::Default();
				pd.depthStencil.depthTestEnable = true;
				pd.depthStencil.depthWriteEnable = true;
				pd.depthStencil.depthCompareOp = NkCompareOp::NK_CompareOp_Always;
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_ResolveMS";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				pd.descriptorSetLayouts.PushBack(mResolveMSLayout);
				mPipeResolveMS = mDevice->CreateGraphicsPipeline(pd);
				mPipeResolveMSRP = rp;
				logger.Info("[NkPostProcessStack] ResolveMS pipeline : valid={0}\n", mPipeResolveMS.IsValid() ? 1 : 0);
			}
			if (!mPipeResolveMS.IsValid())
				return false;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return false;
			NkDescSetHandle set = mResolveMSSets[mResolveMSSetCursor % kResolveMSDescSets];
			mResolveMSSetCursor++;
			if (!set.IsValid())
				return false;
			mDevice->BindTextureSampler(set, 0, couleurMS, samp);
			mDevice->BindTextureSampler(set, 1, profondeurMS, samp);
			cmd->BindGraphicsPipeline(mPipeResolveMS);
			cmd->BindDescriptorSet(set, 0);
			const float32 pc[4] = {(float32)echantillons, 0.f, 0.f, 0.f};
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

		void NkPostProcessStack::RunMotionDebugInPass(NkICommandBuffer *cmd, NkTextureHandle motion,
													 float32 amplification, NkRenderPassHandle rp) {
			if (!cmd || !motion.IsValid() || !mShaderMotionDbg.IsValid() || !mDevice)
				return;
			if (!mPipeMotionDbg.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderMotionDbg;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "MotionDbg";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				if (mMotionDbgLayout.IsValid())
					pd.descriptorSetLayouts.PushBack(mMotionDbgLayout);
				mPipeMotionDbg = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[NkPostProcessStack] MotionDbg pipeline (lazy) : valid={0}\n",
							mPipeMotionDbg.IsValid() ? 1 : 0);
			}
			if (!mPipeMotionDbg.IsValid())
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkDescSetHandle set = mMotionDbgSets[mMotionDbgSetCursor % kMotionDbgDescSets];
			mMotionDbgSetCursor++;
			if (!set.IsValid())
				return;
			mDevice->BindTextureSampler(set, 0, motion, samp);
			cmd->BindGraphicsPipeline(mPipeMotionDbg);
			cmd->BindDescriptorSet(set, 0);
			struct PC {
					float32 amp, yFlipUV, pad0, pad1;
			} pc;
			pc.amp = amplification;
			// Meme convention que le TAA et que le FXAA : ce qui compte est
			// l'orientation de la TEXTURE LUE, et c'est un transient du graphe,
			// exactement comme ToneLDR. VK retourne, les autres non.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GFX_API_OPENGL;
			pc.yFlipUV = (api == NkGraphicsApi::NK_GFX_API_VULKAN || api == NkGraphicsApi::NK_GFX_API_METAL) ? -1.f : 1.f;
			// (18/11/2026, temps-reel-realiste-5) 1 = la cible est rangee comme la profondeur (GL, pragma « @gl-flip-y ») :
			// lue a (x, 1 - y), comme dans le TAA, pour que la carte reste a l'endroit. Un exe d'avant pousse 0.
			pc.pad0 = (api == NkGraphicsApi::NK_GFX_API_OPENGL && NkMotionCommeGeometrieGL()) ? 1.f : 0.f;
			pc.pad1 = 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
		}

		void NkPostProcessStack::RunTAAInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
											  NkTextureHandle depth, const NkMat4f &reproj, bool useHistory,
											  NkRenderPassHandle rp, NkTextureHandle motion) {
			if (!cmd || !ldrIn.IsValid() || !IsTAAEnabled())
				return;
			if (!EnsureTAAPipeline(rp))
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;

			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return;
			const bool histOk = useHistory && histIn.IsValid();
			mDevice->BindTextureSampler(set, 0, ldrIn, samp);
			mDevice->BindTextureSampler(set, 1, histOk ? histIn : ldrIn, samp);
			// Profondeur absente (config sans depth) : on binde le LDR pour ne pas
			// laisser un slot non initialise ; le shader verra depth >= 0.9999 comme
			// du ciel et retombera sur l'image courante (donc pas d'accumulation).
			mDevice->BindTextureSampler(set, 2, depth.IsValid() ? depth : ldrIn, samp);
			// binding 3 : les vecteurs de mouvement. Absents, on lie la PROFONDEUR
			// plutot que de laisser le slot vide -- un slot non initialise est un
			// comportement indefini, et sur certains dorsaux une lecture de memoire
			// recyclee. La profondeur relue dans les canaux .rg donne des valeurs
			// proches de 1, tres au-dessus du seuil du nuanceur... c'est pourquoi le
			// nuanceur ne LIT la cible que si `motionOn` vaut 1. Le repli de liaison
			// protege le pipeline, le drapeau protege le calcul : les deux sont
			// necessaires, et aucun ne remplace l'autre.
			const bool motionOk = motion.IsValid();
			mDevice->BindTextureSampler(set, 3, motionOk ? motion : (depth.IsValid() ? depth : ldrIn), samp);

			// (02/12/2026, trr28) LE TAA DU FEUILLAGE : les bits des variantes, et leurs deux reglages sous le masque
			// (NkTaaFeuillageBits : sans le bit 8192, les bits tels quels). PP_TAAF seulement si la cible du mouvement
			// existe (elle porte alors le masque : NkRendererImpl la cree en RGBA16F sous TAAMasqueFeuillage) et si son
			// pipeline se cree ; sinon PP_TAA, qui ignore le bit 8192 (le TAA d'avant).
			const int32 bitsTAA =
				NkTaaFeuillageBits(NkTaaVariantesBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariantes),
								   env::GetEnvVar("NK_TAA_FEUILLAGE_GAMMA"), env::GetEnvVar("NK_TAA_FEUILLAGE_MELANGE"));
			const bool taaFeuillage = NkTaaMasqueFeuillage(bitsTAA) && motionOk && NkTAAVersion2() && EnsureTAAFPipeline(rp);
			// cmd->BindGraphicsPipeline(mPipeTAA); // (avant trr28)
			cmd->BindGraphicsPipeline(taaFeuillage ? mPipeTAAF : mPipeTAA);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 reproj[16];
					float32 blend, yFlipUV, invResW, invResH;	  // p0
					float32 ndcYSign, clampOn, debugMode, motionOn; // p1
					float32 motionYSign, motionUVFlip, version, gamma; // p2
			} pc;

			memcpy(pc.reproj, &reproj, sizeof(pc.reproj));
			pc.blend = (histOk && depth.IsValid()) ? NkTAABlend() : 0.f;

			// ── Conventions Y PAR BACKEND ─────────────────────────────────────────
			// Ce sont DEUX quantites distinctes, et les confondre (un seul slot p0.y
			// pour les deux) etait le bug qui cassait l'echantillonnage :
			//   yFlipUV  (VS) : faut-il retourner l'UV pour echantillonner la cible
			//                   LDR ? VK oui, GL et DX non.
			//   ndcYSign (FS) : signe qui relie vUV.y au NDC Y de la frame courante,
			//                   pour reconstruire la position ecran depuis la
			//                   profondeur. DX +1, GL et VK -1.
			//                   (rendu-tr-socle-34, 23/12/2026 : PERIME pour DX, -1 ; voir pc.ndcYSign plus bas)
			//
			// ⚠️ yFlipUV suit ExecuteFXAA (`isVK ? -1 : +1`) et NON le deferred
			// lighting, bien que le deferred resolve un probleme voisin : ce qui
			// compte est l'orientation de la TEXTURE LUE, et le FXAA lit exactement
			// la meme (le transient ToneLDR ecrit par la passe PostProcess). Avoir
			// extrapole depuis le deferred donnait -1 sur DX, MESURE FAUX : luminance
			// 97,8 au lieu de 89,2 sur DX11 (image retournee), contre 88,7 avec +1.
			// Verifie sur trois backends : GL +1 / VK -1 / DX +1.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GFX_API_OPENGL;
			const bool isDX = (api == NkGraphicsApi::NK_GFX_API_DX11 || api == NkGraphicsApi::NK_GFX_API_DX12);
			// ── CE SITE PORTE L'ANCIENNE FORME, ET SA VALEUR EST POURTANT JUSTE ──
			// (17/09/2026). Il ressemble aux quatre autres `isVK ? -1 : +1` du
			// fichier, calibres au temps ou le generateur HLSL niait Y en sortie du
			// nuanceur de sommets. Y appliquer la regle ecrite une fois
			// (`NkOffscreenStoredIsBottomUp`, donc -1 sur DX) a ete ESSAYE, et
			// MESURE : l'accumulation du TAA s'effondre.
			//
			//   rapport d'attenuation, DX11, scene immobile :
			//       yFlipUV = +1 (ici)          -> 0,0567   convergence excellente
			//       yFlipUV = -1 (la regle)     -> 0,744    ne converge plus
			//       OpenGL : 0,0563 dans les deux cas (les deux regles y coincident)
			//
			// POURQUOI. Ce `vUV` ne sert pas a UNE texture mais a TROIS -- `uCurrent`
			// (ToneLDR, ecrit par une passe plein ecran), `uHistory` (ecrit par
			// `ExecuteBlitToRT`, donc avec `isVulkan ? -1 : +1`, soit +1 sur DX) et
			// `uDepth`. Un seul signe pour trois orientations est un COMPROMIS : a
			// +1 la correspondance courant/historique est exacte -- c'est elle qui
			// fait converger -- au prix d'une orientation absolue retournee, que le
			// blit de presentation rattrape.
			//
			// ⚠️ NE PAS « HARMONISER » CE SITE AVEC LES AUTRES SANS DEMELER LE
			// TRIPLET. La bonne correction n'est pas une ligne : c'est d'aligner
			// d'abord les orientations de `uCurrent` et `uHistory`, puis de reprendre
			// ce signe. Une correction en bloc des cinq sites casserait le TAA sur
			// DX11, et la mesure ci-dessus est la pour le prouver a qui essaiera.
			// NK_TAA_YFLIP permet de la refaire en une commande.
			const bool isVK = (api == NkGraphicsApi::NK_GFX_API_VULKAN ||
							   api == NkGraphicsApi::NK_GFX_API_METAL); // Metal = conventions VK
			pc.yFlipUV = isVK ? -1.f : 1.f;
			// (18/11/2026, temps-reel-realiste) SOUS OPENGL, LA PROFONDEUR EST LUE RETOURNEE (voir plus bas, UVGeo du
			// nuanceur) ET ndcYSign VAUT +1. Le -1 n'avait ete eprouve qu'en mouvement HORIZONTAL, ou ce signe est sans
			// effet. Banc du TAA, mouvement VERTICAL (NK_BANC_TAA_VERTICAL=1), GL, profondeur retournee : ndcYSign -1 ->
			// 27,26 dB (FXAA 30,32) ; +1 -> 31,63 dB, C1 a C5 verts (Vulkan 32,44). NK_TAA_GEO_FLIP=0 rend les deux
			// anciens reglages (la contre-epreuve).
			bool retourneGeo = (api == NkGraphicsApi::NK_GFX_API_OPENGL);
			if (const char *v = getenv("NK_TAA_GEO_FLIP"))
				if (v[0] == '0')
					retourneGeo = false;
			// pc.ndcYSign = (isDX || retourneGeo) ? 1.f : -1.f; // (avant rendu-tr-socle-34)
			// (23/12/2026, rendu-tr-socle-34) ndcYSign = -1 SOUS DX AUSSI : la meme cause que la SSAO (rendu-tr-socle-33,
			// DrawSSAOPass). Le +1 de DX date du generateur HLSL qui niait Y ; la profondeur DX est rangee origine en HAUT,
			// comme sous Vulkan, et +1 reconstruisait le monde en MIROIR. Immobile, la reprojection est l'identite et le
			// miroir ne change rien (M R M = R) ; en mouvement VERTICAL, le decalage s'appliquait a l'envers.
			// Mesure, banc du TAA (renderdemo --demo=BancTAA, NK_BANC_TAA_VERTICAL=1), DX11 WARP, 480x270, contre la
			// reference sans anticrenelage reduite x2 :
			//   TAA v1 sans clamp (la reprojection seule) : +1 -> 20,54 dB en mouvement ; -1 -> 23,77
			//   TAA v2 (le reglage livre)                  : +1 -> 26,19 dB, papillotement 2,691 ; -1 -> 26,82, 2,456
			//   mouvement HORIZONTAL (le temoin)           : +1 et -1 identiques (M R M = R)
			// NK_TAA_NDCY=1 rend l'ancien DX (la contre-epreuve). OpenGL (retourneGeo) : +1 et Vulkan : -1, inchanges.
			pc.ndcYSign = retourneGeo ? 1.f : -1.f;
			(void)isDX;
			// Overrides de diagnostic : ces deux signes ne se VOIENT pas separement a
			// l'oeil (le clamp de voisinage borne l'erreur), il faut pouvoir les
			// mesurer en A/B. Servent surtout a valider un nouveau backend sans
			// recompiler. Absents = valeurs ci-dessus.
			if (const char *v = getenv("NK_TAA_YFLIP"))
				if (v[0])
					pc.yFlipUV = (float32)atof(v);
			if (const char *v = getenv("NK_TAA_NDCY"))
				if (v[0])
					pc.ndcYSign = (float32)atof(v);
			// Clamp de voisinage : actif par defaut (c'est lui qui tue le ghosting).
			// NK_TAA_CLAMP=0 le desarme, ce qui EXPOSE les erreurs de reprojection
			// qu'il masque autrement -> seul moyen de mesurer les conventions Y.
			pc.clampOn = 1.f;
			if (const char *v = getenv("NK_TAA_CLAMP"))
				if (v[0] && v[0] == '0')
					pc.clampOn = 0.f;
			// Sondes de diagnostic (cf. pp_taa.frag.nksl) : 1 = historique brut
			// reprojete, 2 = historique a l'UV courant, 3 = amplitude du decalage.
			pc.debugMode = 0.f;
			if (const char *v = getenv("NK_TAA_DEBUG"))
				if (v[0])
					pc.debugMode = (float32)atof(v);
			// ── LES VECTEURS DE MOUVEMENT ────────────────────────────────────────
			// `motionOn` n'est vrai que si la cible EXISTE : sans elle, le nuanceur
			// ne doit surtout pas lire le slot de repli (cf. la liaison plus haut).
			pc.motionOn = motionOk ? 1.f : 0.f;
			// (18/11/2026, temps-reel-realiste-5) 2 = la cible est rangee COMME LA PROFONDEUR (sous OpenGL, la passe des
			// vecteurs est desormais retournee comme Geometry : pragma « @gl-flip-y ») ; le nuanceur la lit alors a
			// (x, 1 - y). Un exe d'avant pousse 1 et garde sa lecture. NK_MOTION_GL_FLIP=0 : 1, la contre-epreuve.
			const bool motionCommeGeo = motionOk && api == NkGraphicsApi::NK_GFX_API_OPENGL && NkMotionCommeGeometrieGL();
			if (motionCommeGeo)
				pc.motionOn = 2.f;
			// ── LA TROISIEME CONVENTION Y, ET ELLE SUIT CELLE DES TEXTURES ───────
			// Le vecteur est lu dans une TEXTURE -- la cible `MotionVec`, un
			// transient du graphe comme ToneLDR. Il suit donc la convention
			// d'ECHANTILLONNAGE de cette passe, `yFlipUV`, et NON celle du NDC
			// reconstruit depuis la profondeur.
			//
			// ⚠️ J'AVAIS D'ABORD ECRIT `= ndcYSign`, ET LA MESURE M'A CONTREDIT.
			// Mouvement VERTICAL, clamp desarme, erreur sur l'objet contre une
			// reference sans TAA (17/09) :
			//   OpenGL  : sans vecteurs 1 431 209 | YSIGN=+1 -> 1 334 962 (-6,7 %)
			//                                     | YSIGN=-1 -> 1 430 199 (rien)
			//   DX11 redresse (NK_TAA_YFLIP=-1) :
			//             sans vecteurs 1 831 766 | YSIGN=-1 -> 1 559 882 (-14,8 %)
			//                                     | YSIGN=+1 -> 2 059 030 (pire)
			// Le bon signe vaut +1 la ou `yFlipUV` vaut +1 (GL) et -1 la ou il vaut
			// -1 (DX redresse). C'est `yFlipUV`, pas `ndcYSign`.
			//
			// ⚠️ ET CE CORRECTIF EST BRIDE PAR UN DEFAUT QUI N'EST PAS LE SIEN.
			// Avec la valeur que ce fichier pose aujourd'hui sur DX (`yFlipUV = +1`,
			// mesuree FAUSSE sur cible hors ecran, cf. le canal rendu-temporel R2
			// section 2.5), le mouvement vertical n'est pas corrige sur DX11 : il y
			// est meme legerement degrade. Le benefice vertical des vecteurs y
			// depend donc du reglement du retournement, qui est un autre chantier.
			// NK_TAA_MOTION_YSIGN reste le levier pour refuter tout ceci.
			// La regle mesuree est celle du BLIT VERS L'ECRAN -- `+1 sur OpenGL, -1
			// partout ailleurs` -- et non `yFlipUV` ni `ndcYSign`. Elle se derive :
			// la cible de mouvement est ecrite par une passe GEOMETRIQUE, donc elle
			// porte l'orientation du framebuffer de rendu, celle-la meme que le blit
			// vers l'ecran doit compenser sur DX.
			// (18/11/2026, temps-reel-realiste) LA PROFONDEUR, ELLE, EST RETOURNEE SOUS OPENGL. Par rapport a ToneLDR, a
			// l'historique et aux vecteurs : la sonde 5 du TAA (image 90 du banc) lisait la profondeur des fils du haut en
			// bas et le sol comme du ciel, 4,8 % de pixels reprojetes par leur vecteur contre 49,6 % sous Vulkan et DX11 ;
			// d'ou l'historique en blocs en mouvement. Le nuanceur lit donc uDepth a (x, 1 - y) sous GL (UVGeo, drapeau =
			// signe NEGATIF de p2.y ; NK_TAA_GEO_FLIP=0 = la contre-epreuve). uMotion est a l'endroit (NK_MOTION_DEBUG) :
			// sa lecture, et donc la mesure du signe ci-dessus, ne changent pas (le vertical le confirme : +1 -> 31,63 dB,
			// -1 -> 29,04). Sur GL comme sur Vulkan, motionYSign = ndcYSign. (retourneGeo : pose plus haut.)
			pc.motionYSign = (api == NkGraphicsApi::NK_GFX_API_OPENGL) ? 1.f : -1.f;
			// (18/11/2026, trr5) le retournement de la passe ne change pas la VALEUR des vecteurs (calculee avant lui) : le
			// signe reste +1 sous GL. La contre-epreuve NK_MOTION_GL_FLIP=0 nie Y dans les matrices de la passe : -1 la rend.
			if (api == NkGraphicsApi::NK_GFX_API_OPENGL && !NkMotionCommeGeometrieGL())
				pc.motionYSign = -1.f;
			if (const char *v = getenv("NK_TAA_MOTION_YSIGN"))
				if (v[0])
					pc.motionYSign = (float32)atof(v);
			pc.motionUVFlip = 1.f; // libre : cf. la note du nuanceur (hypothese refutee)
			// (17/11/2026) le TAA v2 y lit ses VARIANTES de reglage : 1 + bits (NK_TAA_VARIANTE, outil de mesure ; 1 = aucune)
			// (02/12/2026, trr21, D1) la variable posee l'emporte, sinon NkPostConfig::taaVariantes (NkPostChoix.h) ; avant :
			//   if (const char *v = getenv("NK_TAA_VARIANTE")) if (v[0]) pc.motionUVFlip = 1.f + (float32)atoi(v);
			// pc.motionUVFlip = 1.f + (float32)NkTaaVariantesBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariantes); // (avant trr28)
			pc.motionUVFlip = 1.f + (float32)bitsTAA; // (trr28) les memes bits, et les reglages du feuillage sous le bit 8192
			if (retourneGeo)
				pc.motionUVFlip = -pc.motionUVFlip;
			// (17/11/2026, temps-reel-realiste) LA VERSION DU TAA (NkTAAVersion.h) : 1 = v2 (boite de variance YCoCg,
			// Catmull-Rom, voisin le plus proche, ciel reprojete, melange pondere ; historique RGBA16F pose par
			// NkRendererImpl.cpp), 0 = v1 (NK_TAA_V1=1, la contre-epreuve). Un exe d'avant pousse 0 ici (ancien _pad1).
			pc.version = NkTAAVersion2() ? 1.f : 0.f;
			// gamma de la boite de variance (0 = le defaut du nuanceur, 1,25) ; NK_TAA_GAMMA pour la regler en A/B
			pc.gamma = 0.f;
			if (const char *v = getenv("NK_TAA_GAMMA"))
				if (v[0])
					pc.gamma = (float32)atof(v);
			pc.invResW = mW > 0 ? 1.f / (float32)mW : 0.f;
			pc.invResH = mH > 0 ? 1.f / (float32)mH : 0.f;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);

			// Trace de demarrage : de quoi verifier d'un coup d'oeil, sur un nouveau
			// backend, que l'historique est bien branche et quelles conventions Y
			// s'appliquent. Les handles distincts confirment que les trois entrees
			// ne pointent pas sur la meme cible.
			//
			// ⚠️ LES CINQ PREMIERES IMAGES, ET NON LA PREMIERE SEULE (17/09/2026).
			// En one-shot, cette trace ne pouvait imprimer QUE `useHistory=0
			// blend=0` : a la premiere image `mTAAHasPrev` est faux PAR
			// CONSTRUCTION, l'accumulation n'ayant pas encore d'image -1. Elle
			// disait donc toujours la meme chose, quel que soit l'etat du moteur,
			// et ne pouvait PAS repondre a la seule question qui compte — « le
			// melange demarre-t-il a l'image suivante ? ». Un instrument qui ne
			// peut rendre qu'une valeur ne distingue rien.
			static int sDiag = 0;
			if (sDiag < 5) {
				sDiag++;
				logger.Info("[TAA] image={7} useHistory={0} blend={1} yFlip={2} ndcY={3} motionOn={8} motionY={9} geoRetourne={10} | ids ldr={4} hist={5} "
							"depth={6}\n",
							histOk ? 1 : 0, pc.blend, pc.yFlipUV, pc.ndcYSign, (uint32)ldrIn.id, (uint32)histIn.id,
							(uint32)depth.id, sDiag, pc.motionOn, pc.motionYSign, pc.motionUVFlip < 0.f ? 1 : 0);
			}
		}

		// ── (25/11/2026, temps-reel-realiste-18) E1, L'AGRANDISSEMENT TEMPOREL ─────────────────────────────────────
		// Le nuanceur PP_TAAU (Resources/NKRenderer/Shaders/PP_TAAU) ; voir son en-tete pour l'algorithme. Rien de ceci ne
		// s'execute sans NK_AGRANDIR : le TAA natif (RunTAAInPass, PP_TAA) reste le chemin par defaut, intact.
		bool NkPostProcessStack::EnsureTAAUShader() {
			if (mShaderTAAU.IsValid())
				return true;
			if (mShaderTAAUEssaye || !mShaderLib)
				return false;
			mShaderTAAUEssaye = true;
			auto prog = mShaderLib->LoadOrCompileVF("PP_TAAU", "", "");
			if (prog.IsValid())
				mShaderTAAU = mShaderLib->GetRHIHandle(prog);
			logger.Info("[E1] nuanceur PP_TAAU : valid={0}\n", mShaderTAAU.IsValid() ? 1 : 0);
			return mShaderTAAU.IsValid();
		}

		bool NkPostProcessStack::EnsureTAAUPipeline(NkRenderPassHandle rp) {
			if (mPipeTAAU.IsValid())
				return true;
			if (!mShaderTAAU.IsValid() || !mDevice)
				return false;
			NkGraphicsPipelineDesc pd;
			pd.shader = mShaderTAAU;
			pd.depthStencil = NkDepthStencilDesc::NoDepth();
			pd.rasterizer = NkRasterizerDesc::NoCull();
			pd.blend = NkBlendDesc::Opaque();
			pd.debugName = "PP_TAAU";
			pd.renderPass = rp;
			// 128 octets : mat4 reproj (64) + p0, p1, p2, p3 (64) -- la garantie Vulkan et les 32 DWORDs de DX12, pleins
			pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 128);
			if (mTAALayout.IsValid())
				pd.descriptorSetLayouts.PushBack(mTAALayout);
			mPipeTAAU = mDevice->CreateGraphicsPipeline(pd);
			logger.Info("[E1] pipeline PP_TAAU (lazy) : valid={0}\n", mPipeTAAU.IsValid() ? 1 : 0);
			return mPipeTAAU.IsValid();
		}

		void NkPostProcessStack::RunTAAUInPass(NkICommandBuffer *cmd, NkTextureHandle ldrIn, NkTextureHandle histIn,
											   NkTextureHandle depth, const NkMat4f &reproj, bool useHistory,
											   NkRenderPassHandle rp, NkTextureHandle motion, uint32 renduW, uint32 renduH,
											   float32 gigueNdcX, float32 gigueNdcY) {
			if (!cmd || !ldrIn.IsValid() || !IsTAAEnabled() || renduW == 0u || renduH == 0u)
				return;
			if (!EnsureTAAUShader() || !EnsureTAAUPipeline(rp))
				return;
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return;
			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return;
			const bool histOk = useHistory && histIn.IsValid();
			const bool motionOk = motion.IsValid();
			// les memes liaisons, et les memes replis, que RunTAAInPass
			mDevice->BindTextureSampler(set, 0, ldrIn, samp);
			mDevice->BindTextureSampler(set, 1, histOk ? histIn : ldrIn, samp);
			mDevice->BindTextureSampler(set, 2, depth.IsValid() ? depth : ldrIn, samp);
			mDevice->BindTextureSampler(set, 3, motionOk ? motion : (depth.IsValid() ? depth : ldrIn), samp);
			cmd->BindGraphicsPipeline(mPipeTAAU);
			cmd->BindDescriptorSet(set, 0);

			struct PC {
					float32 reproj[16];
					float32 blend, yFlipUV, invSortieW, invSortieH; // p0
					float32 ndcYSign, rejetOn, noyau, motionOn;	   // p1
					float32 motionYSign, variantes, libre, gamma;	   // p2
					float32 invRenduW, invRenduH, gigueU, gigueV;	   // p3
			} pc;
			static_assert(sizeof(PC) == 128, "E1 : 128 octets de constantes poussees");
			// (02/12/2026, trr20) CETTE FONCTION SANS LA BIBLIOTHEQUE C : memory::NkMemCopy au lieu de memcpy ;
			// env::GetEnvVar au lieu de getenv ; NkLireReelSigne (NkLireReel.h, au bit comme atof sur un texte bien
			// forme ; banc banc_lire_reel.cpp) au lieu de atof et atoi. Un texte qui n'est pas un reel laisse la valeur
			// par defaut (atof rendait 0). Les lignes d'avant sont gardees en commentaire a cote de chaque remplacement.
			//   memcpy(pc.reproj, &reproj, sizeof(pc.reproj));
			::nkentseu::memory::NkMemCopy(pc.reproj, &reproj, sizeof(pc.reproj));
			pc.blend = (histOk && depth.IsValid()) ? NkTAABlend() : 0.f;
			// ── LES CONVENTIONS Y : LES VALEURS DE RunTAAInPass, MESUREES LA (voir ses commentaires) ─────────────
			// Les memes entrees (ToneLDR, l'historique recopie par TAA_Store, la profondeur, les vecteurs), donc les
			// memes regles ; toute correction de l'un de ces signes se fait AUX DEUX SITES.
			const NkGraphicsApi api = mDevice ? mDevice->GetApi() : NkGraphicsApi::NK_GFX_API_OPENGL;
			const bool isDX = (api == NkGraphicsApi::NK_GFX_API_DX11 || api == NkGraphicsApi::NK_GFX_API_DX12);
			const bool isVK = (api == NkGraphicsApi::NK_GFX_API_VULKAN || api == NkGraphicsApi::NK_GFX_API_METAL);
			const bool isGL = (api == NkGraphicsApi::NK_GFX_API_OPENGL);
			pc.yFlipUV = isVK ? -1.f : 1.f;
			bool retourneGeo = isGL;
			if (const char *v = env::GetEnvVar("NK_TAA_GEO_FLIP")) // avant : getenv
				if (v[0] == '0')
					retourneGeo = false;
			// pc.ndcYSign = (isDX || retourneGeo) ? 1.f : -1.f; // (avant rendu-tr-socle-34)
			// (23/12/2026, rendu-tr-socle-34) -1 sous DX aussi, comme RunTAAInPass (la raison y est ecrite). Ici le signe
			// porte AUSSI la gigue Y (signeGigueY, plus bas) : sous DX, +1 decalait l'echantillon de la gigue a l'envers.
			// Mesure, banc du TAA, NK_AGRANDIR=0,6667 (320x180 calcules, 480x270 affiches), DX11 WARP, vertical :
			//   immobile : +1 -> 25,53 dB ; -1 -> 30,21 | mouvement : 24,45 -> 25,26 | papillotement : 3,116 -> 2,630
			// NK_TAA_NDCY=1 rend l'ancien DX (la contre-epreuve).
			pc.ndcYSign = retourneGeo ? 1.f : -1.f;
			(void)isDX;
			// avant : if (const char *v = getenv("NK_TAA_YFLIP")) if (v[0]) pc.yFlipUV = (float32)atof(v);
			NkLireReelSigne(env::GetEnvVar("NK_TAA_YFLIP"), pc.yFlipUV);
			// avant : if (const char *v = getenv("NK_TAA_NDCY")) if (v[0]) pc.ndcYSign = (float32)atof(v);
			NkLireReelSigne(env::GetEnvVar("NK_TAA_NDCY"), pc.ndcYSign);
			// le rejet par le voisinage : NK_AGRANDIR_SANS_REJET=1 (ou NK_TAA_CLAMP=0) le retire -- la contre-epreuve
			pc.rejetOn = NkAgrandirSansRejet() ? 0.f : 1.f;
			if (const char *v = env::GetEnvVar("NK_TAA_CLAMP")) // avant : getenv
				if (v[0] == '0')
					pc.rejetOn = 0.f;
			pc.noyau = NkAgrandirNoyau();
			pc.motionOn = motionOk ? ((isGL && NkMotionCommeGeometrieGL()) ? 2.f : 1.f) : 0.f;
			pc.motionYSign = isGL ? 1.f : -1.f;
			if (isGL && !NkMotionCommeGeometrieGL())
				pc.motionYSign = -1.f;
			// avant : if (const char *v = getenv("NK_TAA_MOTION_YSIGN")) if (v[0]) pc.motionYSign = (float32)atof(v);
			NkLireReelSigne(env::GetEnvVar("NK_TAA_MOTION_YSIGN"), pc.motionYSign);
			pc.variantes = 1.f;
			// avant : if (const char *v = getenv("NK_TAA_VARIANTE")) if (v[0]) pc.variantes = 1.f + (float32)atoi(v);
			// (la partie entiere, comme atoi : « 2,7 » donne 2)
			// (02/12/2026, trr21, D1) la variable posee l'emporte, sinon NkPostConfig::taaVariantes (NkPostChoix.h) ; avant :
			//   float32 variante = 0.f;
			//   if (NkLireReelSigne(env::GetEnvVar("NK_TAA_VARIANTE"), variante)) pc.variantes = 1.f + (float32)(int32)variante;
			pc.variantes = 1.f + (float32)NkTaaVariantesBits(env::GetEnvVar("NK_TAA_VARIANTE"), mCfg.taaVariantes);
			if (retourneGeo)
				pc.variantes = -pc.variantes;
			pc.libre = 1.f;
			pc.gamma = 0.f;
			// avant : if (const char *v = getenv("NK_TAA_GAMMA")) if (v[0]) pc.gamma = (float32)atof(v);
			NkLireReelSigne(env::GetEnvVar("NK_TAA_GAMMA"), pc.gamma);
			pc.invSortieW = mW > 0 ? 1.f / (float32)mW : 0.f;
			pc.invSortieH = mH > 0 ? 1.f / (float32)mH : 0.f;
			pc.invRenduW = 1.f / (float32)renduW;
			pc.invRenduH = 1.f / (float32)renduH;
			// LA GIGUE EN UV : le moteur translate le NDC de (gx, gy) ; en UV de cette passe, x : gx / 2 ; y : le NDC se
			// relie a vUV.y par ndcYSign (comme la reprojection du nuanceur), donc ndcYSign x gy / 2.
			// NK_AGRANDIR_GIGUE_Y=-1 inverse ce signe (le levier pour le refuter sur un dorsal neuf).
			float32 signeGigueY = pc.ndcYSign;
			if (const char *v = env::GetEnvVar("NK_AGRANDIR_GIGUE_Y")) // avant : getenv
				if (v[0] == '-')
					signeGigueY = -signeGigueY;
			pc.gigueU = 0.5f * gigueNdcX;
			pc.gigueV = 0.5f * signeGigueY * gigueNdcY;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);

			static int sDiag = 0;
			if (sDiag < 3) {
				sDiag++;
				logger.Info("[E1] image={0} historique={1} rendu {2}x{3} -> affiche {4}x{5} gigue uv ({6}, {7}) noyau {8} "
							"rejet {9} motionOn {10}\n",
							sDiag, histOk ? 1 : 0, renduW, renduH, mW, mH, pc.gigueU, pc.gigueV, pc.noyau, pc.rejetOn,
							pc.motionOn);
			}
		}

		bool NkPostProcessStack::RunNetteteInPass(NkICommandBuffer *cmd, NkTextureHandle src, NkBlitCible cible,
												  NkRenderPassHandle rp, float32 force) {
			if (!cmd || !src.IsValid() || !mDevice)
				return false;
			if (!mShaderNettete.IsValid() && !mShaderNetteteEssaye && mShaderLib) {
				mShaderNetteteEssaye = true;
				auto prog = mShaderLib->LoadOrCompileVF("PP_Nettete", "", "");
				if (prog.IsValid())
					mShaderNettete = mShaderLib->GetRHIHandle(prog);
				logger.Info("[E1] nuanceur PP_Nettete : valid={0}\n", mShaderNettete.IsValid() ? 1 : 0);
			}
			if (!mShaderNettete.IsValid() || !mTAALayout.IsValid())
				return false;
			if (!mPipeNettete.IsValid()) {
				NkGraphicsPipelineDesc pd;
				pd.shader = mShaderNettete;
				pd.depthStencil = NkDepthStencilDesc::NoDepth();
				pd.rasterizer = NkRasterizerDesc::NoCull();
				pd.blend = NkBlendDesc::Opaque();
				pd.debugName = "PP_Nettete";
				pd.renderPass = rp;
				pd.AddPushConstant(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, 16);
				// la disposition du TAA (quatre echantillonneurs) : la passe n'en lit qu'un, les autres sont lies a la
				// meme source (aucun emplacement laisse vide)
				pd.descriptorSetLayouts.PushBack(mTAALayout);
				mPipeNettete = mDevice->CreateGraphicsPipeline(pd);
				logger.Info("[E1] pipeline PP_Nettete (lazy) : valid={0}\n", mPipeNettete.IsValid() ? 1 : 0);
				if (!mPipeNettete.IsValid())
					return false;
			}
			NkSamplerHandle samp = mResources ? mResources->GetSamplerLinearClamp() : NkSamplerHandle{};
			if (!samp.IsValid())
				return false;
			NkDescSetHandle set = mTAASets[mTAASetCursor % kTAADescSets];
			mTAASetCursor++;
			if (!set.IsValid())
				return false;
			for (uint32 b = 0; b < 4u; ++b)
				mDevice->BindTextureSampler(set, b, src, samp);
			cmd->BindGraphicsPipeline(mPipeNettete);
			cmd->BindDescriptorSet(set, 0);
			// L'ORIENTATION : la regle d'ExecuteBlit, a l'identique (voir son commentaire, « LA REGLE DES DEUX
			// DESTINATIONS ») ; toute correction se fait AUX DEUX SITES.
			const bool versEcran = (cible == NkBlitCible::NK_BlitCible_Ecran);
			const bool pasOpenGL = mDevice->GetApi() != NkGraphicsApi::NK_GFX_API_OPENGL;
			const bool estVulkan = (mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_VULKAN ||
									mDevice->GetApi() == NkGraphicsApi::NK_GFX_API_METAL);
			struct PC {
					float32 invResW, invResH, yFlipUV, force;
			} pc;
			pc.invResW = 1.0f / (float32)(mW > 0 ? mW : 1);
			pc.invResH = 1.0f / (float32)(mH > 0 ? mH : 1);
			pc.yFlipUV = versEcran ? (pasOpenGL ? -1.f : +1.f) : (estVulkan ? -1.f : +1.f);
			pc.force = force;
			cmd->PushConstants(::nkentseu::NkShaderStage::NK_SLStage_All_Graphics, 0, sizeof(pc), &pc);
			cmd->Draw(3, 1, 0, 0);
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
