/**
 * @file TestWrappedText.cpp
 * @brief NkUIFont::RenderTextWrapped dessine son texte DANS le rectangle donné, pas au-dessus.
 * @details LE DÉFAUT (trouvé le 25/12/2026 en corrigeant AddTextWrapped) : RenderTextWrapped part de y = bounds.y, mesure
 *          ses lignes comme si y était leur haut, mais passe ce y à RenderChar, qui l'attend comme LIGNE DE BASE. La
 *          première ligne sortait donc au-dessus du rectangle, d'un ascendant (NkUI::TextWrapped, qui lui donne le haut de
 *          sa zone, et AddTextWrapped en héritaient).
 *
 *          CE QUE CE BANC MESURE : un contexte initialisé (police intégrée), un texte long renvoyé dans {10, 60, 80, 100}.
 *          Tous les sommets doivent être dans le rectangle en hauteur (60 <= y <= 160), et le texte doit commencer en haut
 *          (le sommet le plus haut à moins d'un quart de taille sous y = 60). Avant la correction, le plus haut est vers
 *          y = 60 - 11,2 : rouge.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"

using namespace nkentseu::nkui;

NKUI_BENCH(WrappedText) {
	int failures = 0;
	static NkUIContext ctx; // gros objet : hors de la pile
	if (!ctx.Init(800, 600)) {
		NKUI_CHECK(failures, false, "NkUIContext::Init");
		return failures;
	}
	const NkUIFont *font = ctx.fontManager.Default();
	NKUI_CHECK(failures, font != nullptr, "le contexte a une police par défaut");
	if (!font)
		return failures;

	NkUIDrawList &layer = ctx.layers[NkUIContext::LAYER_OVERLAY];
	layer.Reset();
	const NkRect frame = {10.f, 60.f, 80.f, 100.f};
	font->RenderTextWrapped(layer, frame, "un texte assez long pour aller plusieurs fois a la ligne", NkColor::White);
	NKUI_CHECK(failures, layer.vtxCount > 0, "le texte est dessiné");
	nkentseu::float32 yMin = 1e9f, yMax = -1e9f;
	for (nkentseu::uint32 i = 0; i < layer.vtxCount; ++i) {
		const nkentseu::float32 y = layer.vtx[i].pos.y;
		if (y < yMin)
			yMin = y;
		if (y > yMax)
			yMax = y;
	}
	::printf("    %u sommets, y de %.2f à %.2f (cadre de %.0f à %.0f)\n", static_cast<unsigned>(layer.vtxCount), yMin,
			 yMax, frame.y, frame.y + frame.h);
	NKUI_CHECK(failures, yMin >= frame.y - 0.01f, "rien n'est dessiné au-dessus du cadre");
	NKUI_CHECK(failures, yMin <= frame.y + font->size * 0.25f, "le texte commence en haut du cadre");
	NKUI_CHECK(failures, yMax <= frame.y + frame.h + 0.01f, "rien n'est dessiné sous le cadre");
	return failures;
}
