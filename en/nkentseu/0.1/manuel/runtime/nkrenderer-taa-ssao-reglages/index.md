# NKRenderer: TAA variants and SSAO at the texel centre

Two NkPostConfig settings set by the configuration, with no environment variable: the TAA variants (taaVariantes) and the SSAO read at the depth texel centre (ssaoCentreTexel), which removes the floor bands under OpenGL and Vulkan.


## Why in the configuration

Until 02/12/2026, these two settings were only read from the process environment (`NK_TAA_VARIANTE`). An engine that
wanted to set them (Noge) had to write into that environment, which other parts of the program also read. They are now
`NkPostConfig` fields (`NKRenderer/Core/NkRendererConfig.h`). The variable stays a measuring tool: when set, it wins
over the configuration. The rule lives in `NkPostChoix.h`, tested by a bench outside the application
(`Tests/temps_reel_realiste/outils/banc_post_choix.cpp`).

## TAA variants: `taaVariantes`

A bit field read by the TAA shaders (`pp_taa.frag.nksl`, and `pp_taau.frag.nksl` for upscaling):

| Bit | Effect |
|---|---|
| 1024 | Unreal's anti-flicker weight, in motion |
| 2048 | the confidence kept when the neighbourhood box clips little |
| 4096 | the filtered current image (Unreal's TAA kernel) |
| 8192 | foliage TAA (see below; `pp_taa.frag.nksl` alone ignores it) |

`-1` (the default) or `0`: no variant, the previous TAA. Noge sets `7168` (all three). Example:

```cpp fragment
NkRendererConfig c = NkRendererConfig::ForGame(api, width, height);
c.postProcess.taa = true;
c.postProcess.taaVariantes = 7168;
```

`NK_TAA_VARIANTE=<bits>` wins when it is set and not empty (`NK_TAA_VARIANTE=0` gives the previous TAA).

## Foliage TAA: bit 8192

Foliage finer than a pixel flickers: from one jitter phase to the next, the front leaf changes. Bit 8192 makes the TAA
more patient on foliage only:

- the motion vector pass stores a MASK in its target, which becomes RGBA16F: 1 under a draw whose template is `Foliage`
  (shader `MotionFeuillage`), 0 elsewhere (`MotionMasque`); the vector does not change;
- the TAA then uses the `PP_TAAF` shader; under the mask, the variance box widens and the history weighs more when the
  image moves slowly; from one pixel per frame on, the previous weight comes back, so no ghost trails;
- outside the mask, the computation is the one of `PP_TAA`, and without the bit nothing changes.

Two measurement variables tune what happens under the mask:

| Variable | Effect | Default |
|---|---|---|
| `NK_TAA_FEUILLAGE_GAMMA` | the variance box gamma, from 0.25 to 3.75 in quarters | 2.0 |
| `NK_TAA_FEUILLAGE_MELANGE` | the low speed blend, from 0.905 to 0.975 in steps of 0.005 | 0.95 |

The mask covers each leaf card, cut-out holes included: this pass does not have the texture. It is the foliage region,
the one that flickers. Example, on top of Noge's variants:

```cpp fragment
c.postProcess.taaVariantes = 7168 + 8192;
```

## SSAO at the texel centre: `ssaoCentreTexel`

The SSAO runs at half resolution and reads the full-size depth. The centre of one of its pixels falls exactly on the
border of two depth texels. With nearest sampling, DX11 always picks the same side; OpenGL and Vulkan one side or the
other depending on rounding. The depth read then jumps by one texel from one row to the next, and the floor occludes
itself in bands. With `ssaoCentreTexel = true`, each read, and the rebuilt position, uses the centre of a texel chosen
without ambiguity (`pp_ssao.frag.nksl`, `NkCentreTexel`).

Measured on 02/12/2026 on NogeDemo (radius 0.5 m, bias 0.025 m; the floor "stripe" in 1/255, 0.068 without SSAO):

| Backend | Without the setting | With |
|---|---|---|
| OpenGL | 0.187 | 0.068 |
| Vulkan | 0.124 | 0.068 |
| DX11 | 0.068 | 0.068 |

Contact occlusion stays (at least 0.68 times the previous one at the foot of the cube and under the sphere). The default
is `false`: the previous computation, bit for bit (PV3DE, NKCraft). `NK_SSAO_CENTRE_TEXEL=1` or `0` wins, to measure.
Noge sets it since 02/12/2026 (its configuration, `NkRenduNoge.cpp`).

## In a program

This program sets the three settings in `NkPostConfig`, then shows what the renderer keeps, with and without the
measurement variable. The choice functions (`NkPostChoix.h`, `NkSsrDecision.h`) are the ones the renderer calls.

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKRenderer) : les réglages du TAA, de la SSAO et des reflets dans l'écran, posés dans
// NkPostConfig, et ce que le rendu en retient (avec ou sans la variable d'environnement de mesure, qui l'emporte).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à reglages_post.attendu.
// Il ne lit pas l'environnement du processus : le texte de la variable est passé tel quel aux fonctions de choix,
// pour que la sortie soit la même sur toutes les machines.

#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Tools/PostProcess/NkPostChoix.h"
#include "NKRenderer/Tools/PostProcess/NkSsrDecision.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using renderer::NkPostConfig;

	// Les réglages se posent dans la configuration, avant NkRenderer::Create (ou par SetPostConfig).
	NkPostConfig pp;
	pp.taa = true;
	pp.taaVariantes = 7168;		// les variantes du TAA retenues par Noge
	pp.ssao = true;
	pp.ssaoCentreTexel = true;	// la SSAO lit la profondeur au centre du texel : plus de bandes au sol
	pp.ssrBasculable = true;	// les reflets pourront s'allumer et s'éteindre en cours de route

	// Ce que le rendu retient : la variable de mesure, quand elle est posée, l'emporte sur la configuration.
	NkPrintln("variantes du TAA : {}", renderer::NkTaaVariantesBits(nullptr, pp.taaVariantes));
	NkPrintln("variantes du TAA avec NK_TAA_VARIANTE=0 : {}", renderer::NkTaaVariantesBits("0", pp.taaVariantes));
	NkPrintln("SSAO au centre du texel : {}", renderer::NkSsaoCentreTexel(nullptr, pp.ssaoCentreTexel) ? "oui" : "non");
	NkPrintln("SSAO au centre du texel avec NK_SSAO_CENTRE_TEXEL=0 : {}",
			  renderer::NkSsaoCentreTexel("0", pp.ssaoCentreTexel) ? "oui" : "non");

	// Les reflets dans l'écran : demandés par la configuration, ils s'allument sous Vulkan et DX11 ; sous OpenGL,
	// il faut encore NK_SSR=1. Le dernier paramètre est la demande, mise à jour par la variable.
	using graphics::NkGraphicsApi;
	bool demande = true;
	const bool vulkan = renderer::NkSsrDecide(NkGraphicsApi::NK_GFX_API_VULKAN, nullptr, true, false, demande);
	demande = true;
	const bool opengl = renderer::NkSsrDecide(NkGraphicsApi::NK_GFX_API_OPENGL, nullptr, true, false, demande);
	demande = true;
	const bool openglForce = renderer::NkSsrDecide(NkGraphicsApi::NK_GFX_API_OPENGL, "1", true, false, demande);
	NkPrintln("reflets sous Vulkan : {}", vulkan ? "oui" : "non");
	NkPrintln("reflets sous OpenGL : {}", opengl ? "oui" : "non");
	NkPrintln("reflets sous OpenGL avec NK_SSR=1 : {}", openglForce ? "oui" : "non");

	return (vulkan && !opengl && openglForce) ? 0 : 1;
}
```

Sortie :

```text
variantes du TAA : 7168
variantes du TAA avec NK_TAA_VARIANTE=0 : 0
SSAO au centre du texel : oui
SSAO au centre du texel avec NK_SSAO_CENTRE_TEXEL=0 : non
reflets sous Vulkan : oui
reflets sous OpenGL : non
reflets sous OpenGL avec NK_SSR=1 : oui
```

