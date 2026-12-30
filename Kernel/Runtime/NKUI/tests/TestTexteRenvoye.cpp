// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestTexteRenvoye.cpp
// @Brief   NkUIFont::RenderTextWrapped dessine son texte DANS le rectangle donné, pas au-dessus.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (trouvé le 25/12/2026 en corrigeant AddTextWrapped) : RenderTextWrapped part de y = bounds.y, mesure
//  ses lignes comme si y était leur haut, mais passe ce y à RenderChar, qui l'attend comme LIGNE DE BASE. La
//  première ligne sortait donc au-dessus du rectangle, d'un ascendant (NkUI::TextWrapped, qui lui donne le haut de
//  sa zone, et AddTextWrapped en héritaient).
//
//  CE QUE CE BANC MESURE : un contexte initialisé (police intégrée), un texte long renvoyé dans {10, 60, 80, 100}.
//  Tous les sommets doivent être dans le rectangle en hauteur (60 <= y <= 160), et le texte doit commencer en haut
//  (le sommet le plus haut à moins d'un quart de taille sous y = 60). Avant la correction, le plus haut est vers
//  y = 60 - 11,2 : rouge.
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"

using namespace nkentseu::nkui;

NKUI_BANC(TexteRenvoye) {
	int fautes = 0;
	static NkUIContext ctx; // gros objet : hors de la pile
	if (!ctx.Init(800, 600)) {
		NKUI_VERIFIE(fautes, false, "NkUIContext::Init");
		return fautes;
	}
	const NkUIFont *police = ctx.fontManager.Default();
	NKUI_VERIFIE(fautes, police != nullptr, "le contexte a une police par défaut");
	if (!police)
		return fautes;

	NkUIDrawList &calque = ctx.layers[NkUIContext::LAYER_OVERLAY];
	calque.Reset();
	const NkRect cadre = {10.f, 60.f, 80.f, 100.f};
	police->RenderTextWrapped(calque, cadre, "un texte assez long pour aller plusieurs fois a la ligne",
							  NkColor::White);
	NKUI_VERIFIE(fautes, calque.vtxCount > 0, "le texte est dessiné");
	nkentseu::float32 yMin = 1e9f, yMax = -1e9f;
	for (nkentseu::uint32 i = 0; i < calque.vtxCount; ++i) {
		const nkentseu::float32 y = calque.vtx[i].pos.y;
		if (y < yMin)
			yMin = y;
		if (y > yMax)
			yMax = y;
	}
	::printf("    %u sommets, y de %.2f à %.2f (cadre de %.0f à %.0f)\n", static_cast<unsigned>(calque.vtxCount), yMin,
			 yMax, cadre.y, cadre.y + cadre.h);
	NKUI_VERIFIE(fautes, yMin >= cadre.y - 0.01f, "rien n'est dessiné au-dessus du cadre");
	NKUI_VERIFIE(fautes, yMin <= cadre.y + police->size * 0.25f, "le texte commence en haut du cadre");
	NKUI_VERIFIE(fautes, yMax <= cadre.y + cadre.h + 0.01f, "rien n'est dessiné sous le cadre");
	return fautes;
}
