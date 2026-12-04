# NKRenderer : les variantes du TAA et le SSAO au centre du texel

Deux réglages de NkPostConfig posés par la configuration, sans variable d'environnement : les variantes du TAA (taaVariantes) et la lecture du SSAO au centre du texel de profondeur (ssaoCentreTexel), qui ôte les bandes du sol sous OpenGL et Vulkan.


## Pourquoi dans la configuration

Jusqu'au 02/12/2026, ces deux réglages ne se lisaient que dans l'environnement du processus (`NK_TAA_VARIANTE`). Un
moteur qui voulait les poser (Noge) devait écrire dans cet environnement, que d'autres parties du programme lisent aussi.
Ils sont désormais des champs de `NkPostConfig` (`NKRenderer/Core/NkRendererConfig.h`). La variable reste un outil de
mesure : posée, elle l'emporte sur la configuration. La règle tient dans `NkPostChoix.h`, éprouvée par un banc hors de
l'application (`Tests/temps_reel_realiste/outils/banc_post_choix.cpp`).

## Les variantes du TAA : `taaVariantes`

Un champ de bits lu par les nuanceurs du TAA (`pp_taa.frag.nksl`, et `pp_taau.frag.nksl` pour l'agrandissement) :

| Bit | Effet |
|---|---|
| 1024 | le poids anti-clignotement d'Unreal, en mouvement |
| 2048 | la confiance gardée quand la boîte de voisinage rogne peu |
| 4096 | l'image courante filtrée (le noyau du TAA d'Unreal) |
| 8192 | le TAA du feuillage (voir plus bas ; `pp_taa.frag.nksl` seul l'ignore) |

`-1` (le défaut) ou `0` : aucune variante, le TAA d'avant. Noge pose `7168` (les trois). Exemple :

```cpp fragment
NkRendererConfig c = NkRendererConfig::ForGame(api, largeur, hauteur);
c.postProcess.taa = true;
c.postProcess.taaVariantes = 7168;
```

`NK_TAA_VARIANTE=<bits>` l'emporte quand elle est posée et non vide (`NK_TAA_VARIANTE=0` rend le TAA d'avant).

## Le TAA du feuillage : le bit 8192

Le feuillage plus fin qu'un pixel clignote : d'une phase de la gigue à l'autre, la feuille de devant change. Le bit 8192
rend le TAA plus patient sur le feuillage seulement :

- la passe des vecteurs de mouvement range un MASQUE dans sa cible, qui passe en RGBA16F : 1 sous un dessin dont le
  gabarit est `Foliage` (nuanceur `MotionFeuillage`), 0 ailleurs (`MotionMasque`) ; le vecteur ne change pas ;
- le TAA prend alors le nuanceur `PP_TAAF` ; sous le masque, la boîte de variance s'élargit et l'historique pèse plus
  quand l'image bouge lentement ; dès un pixel par image, le poids d'avant revient, pour ne pas traîner de fantôme ;
- hors du masque, le calcul est celui de `PP_TAA`, et sans le bit rien ne change.

Deux variables de mesure règlent ce qui se passe sous le masque :

| Variable | Effet | Défaut |
|---|---|---|
| `NK_TAA_FEUILLAGE_GAMMA` | le gamma de la boîte de variance, de 0,25 à 3,75 par quarts | 2,0 |
| `NK_TAA_FEUILLAGE_MELANGE` | le mélange à faible vitesse, de 0,905 à 0,975 par pas de 0,005 | 0,95 |

Le masque couvre la carte de chaque feuille, trous de la découpe compris : cette passe n'a pas la texture. C'est la région
du feuillage, celle qui clignote. Exemple, sur les variantes de Noge :

```cpp fragment
c.postProcess.taaVariantes = 7168 + 8192;
```

## Le SSAO au centre du texel : `ssaoCentreTexel`

Le SSAO tourne en demi-résolution et lit la profondeur pleine. Le centre d'un de ses pixels tombe exactement sur la
frontière de deux texels de profondeur. Au plus proche, DX11 tranche toujours du même côté ; OpenGL et Vulkan d'un côté
ou de l'autre selon l'arrondi. La profondeur lue saute alors d'un texel d'une rangée à l'autre, et le sol s'occulte
lui-même en bandes. Avec `ssaoCentreTexel = true`, chaque lecture, et la reconstruction de sa position, se fait au centre
d'un texel choisi sans ambiguïté (`pp_ssao.frag.nksl`, `NkCentreTexel`).

Mesure du 02/12/2026 sur NogeDemo (rayon 0,5 m, biais 0,025 m ; la « strie » du sol en 1/255, 0,068 sans SSAO) :

| Dorsal | Sans le réglage | Avec |
|---|---|---|
| OpenGL | 0,187 | 0,068 |
| Vulkan | 0,124 | 0,068 |
| DX11 | 0,068 | 0,068 |

L'occlusion de contact reste (au moins 0,68 fois la précédente au pied du cube et sous la sphère). Le défaut est
`false` : le calcul d'avant, au bit près (PV3DE, NKCraft). `NK_SSAO_CENTRE_TEXEL=1` ou `0` l'emporte, pour mesurer.
Noge le pose depuis le 02/12/2026 (sa configuration, `NkRenduNoge.cpp`).

## Dans un programme

Ce programme pose les trois réglages dans `NkPostConfig`, puis montre ce que le rendu en retient, avec et sans la
variable de mesure. Les fonctions de choix (`NkPostChoix.h`, `NkSsrDecision.h`) sont celles que le rendu appelle.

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

