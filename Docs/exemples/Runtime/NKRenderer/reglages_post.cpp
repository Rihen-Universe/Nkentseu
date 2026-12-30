/**
 * @file reglages_post.cpp
 * @brief Exemple de la documentation (NKRenderer) : les réglages du TAA, de la SSAO et des reflets dans l'écran, posés dans
 *        NkPostConfig, et ce que le rendu en retient (avec ou sans la variable d'environnement de mesure, qui l'emporte).
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à reglages_post.attendu.
 *          Il ne lit pas l'environnement du processus : le texte de la variable est passé tel quel aux fonctions de choix,
 *          pour que la sortie soit la même sur toutes les machines.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Tools/PostProcess/NkPostChoice.h"
#include "NKRenderer/Tools/PostProcess/NkSsrDecision.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using renderer::NkPostConfig;

	// [extrait:poser]
	// Les réglages se posent dans la configuration, avant NkRenderer::Create (ou par SetPostConfig).
	NkPostConfig pp;
	pp.taa = true;
	pp.taaVariants = 7168;		// les variantes du TAA retenues par Noge
	pp.ssao = true;
	pp.ssaoCenterTexel = true;	// la SSAO lit la profondeur au centre du texel : plus de bandes au sol
	pp.ssrBasculable = true;	// les reflets pourront s'allumer et s'éteindre en cours de route
	// [/extrait]

	// [extrait:retenir]
	// Ce que le rendu retient : la variable de mesure, quand elle est posée, l'emporte sur la configuration.
	NkPrintln("variantes du TAA : {}", renderer::NkTaaVariantBits(nullptr, pp.taaVariants));
	NkPrintln("variantes du TAA avec NK_TAA_VARIANTE=0 : {}", renderer::NkTaaVariantBits("0", pp.taaVariants));
	NkPrintln("SSAO au centre du texel : {}", renderer::NkSsaoCenterTexel(nullptr, pp.ssaoCenterTexel) ? "oui" : "non");
	NkPrintln("SSAO au centre du texel avec NK_SSAO_CENTRE_TEXEL=0 : {}",
			  renderer::NkSsaoCenterTexel("0", pp.ssaoCenterTexel) ? "oui" : "non");
	// [/extrait]

	// [extrait:reflets]
	// Les reflets dans l'écran : demandés par la configuration, ils s'allument sous Vulkan et DX11 ; sous OpenGL,
	// il faut encore NK_SSR=1. Le dernier paramètre est la demande, mise à jour par la variable.
	using graphics::NkGraphicsApi;
	bool demande = true;
	const bool vulkan = renderer::NkSsrDecide(NkGraphicsApi::NK_GraphicsApi_Vulkan, nullptr, true, false, demande);
	demande = true;
	const bool opengl = renderer::NkSsrDecide(NkGraphicsApi::NK_GraphicsApi_OpenGL, nullptr, true, false, demande);
	demande = true;
	const bool openglForce = renderer::NkSsrDecide(NkGraphicsApi::NK_GraphicsApi_OpenGL, "1", true, false, demande);
	NkPrintln("reflets sous Vulkan : {}", vulkan ? "oui" : "non");
	NkPrintln("reflets sous OpenGL : {}", opengl ? "oui" : "non");
	NkPrintln("reflets sous OpenGL avec NK_SSR=1 : {}", openglForce ? "oui" : "non");
	// [/extrait]

	return (vulkan && !opengl && openglForce) ? 0 : 1;
}
