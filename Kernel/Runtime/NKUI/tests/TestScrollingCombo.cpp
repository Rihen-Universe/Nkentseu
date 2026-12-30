/**
 * @file TestScrollingCombo.cpp
 * @brief La liste ouverte de NkUI::Combo défile à la molette, et ses éléments cachés ne se cliquent plus.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : la liste ouverte de Combo montre 8 éléments au plus et ne
 *          défile pas : les éléments 9 et suivants restaient inaccessibles. Pire, ils étaient seulement masqués par la
 *          découpe : leurs rectangles existaient sous le cadre de la liste, si bien qu'un clic SOUS la liste choisissait un
 *          élément invisible au lieu de fermer la liste.
 *
 *          CE QUE CE BANC MESURE : un Combo de 20 éléments, sans nœud, en haut à gauche.
 *          1. Image 1 : clic sur le Combo, la liste s'ouvre. Image 2 : la souris sur la liste, molette de 3 crans vers le
 *             bas. Image 3 : clic sur la première ligne visible : l'élément 3 doit être choisi (un élément par cran). Avant
 *             la correction, la molette ne fait rien et c'est l'élément 0 : rouge.
 *          2. Image 4 : la liste se rouvre. Image 5 : clic à la hauteur où serait l'élément 10, sous le cadre : rien ne doit
 *             être choisi (la liste se ferme). Avant la correction, l'élément 10, invisible, est choisi : rouge.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIWidgets.h"

using namespace nkentseu::nkui;

namespace {
	const char *const kElements[20] = {"e0",  "e1",	 "e2",	"e3",  "e4",  "e5",	 "e6",	"e7",  "e8",  "e9",
									   "e10", "e11", "e12", "e13", "e14", "e15", "e16", "e17", "e18", "e19"};

	// Une image : entrée neuve (position, clic, molette), puis le Combo en (0, 0).
	void OneFrame(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font, nkentseu::float32 x,
				  nkentseu::float32 y, bool click, nkentseu::float32 wheel, nkentseu::int32 &chosen) {
		NkUIInputState input{};
		input.mousePos = NkVec2{x, y};
		input.mouseDown[0] = click;
		input.mouseClicked[0] = click;
		input.mouseWheel = wheel;
		ctx.BeginFrame(input, 0.016f);
		dl.Reset();
		ctx.dl = &dl;
		ls.depth = 0;
		NkUI::Combo(ctx, ls, dl, font, "C", chosen, kElements, 20, 160.f);
		ctx.EndFrame();
	}
} // namespace

NKUI_BENCH(ScrollingCombo) {
	int failures = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont font;
	static NkUILayoutStack ls;
	NkUIDrawList &popupLayer = ctx.layers[NkUIContext::LAYER_POPUPS];
	if ((!dl.vtx && !dl.Init()) || (!popupLayer.vtx && !popupLayer.Init())) {
		NKUI_CHECK(failures, false, "NkUIDrawList::Init");
		return failures;
	}
	const nkentseu::float32 h = ctx.GetItemHeight();
	// La liste commence sous le Combo (y = h) ; sa première ligne en y = h + 2.
	const nkentseu::float32 firstRow = h + 2.f + h * 0.5f;

	nkentseu::int32 chosen = 0;
	OneFrame(ctx, ls, dl, font, 10.f, h * 0.5f, true, 0.f, chosen);	  // ouvre
	OneFrame(ctx, ls, dl, font, 40.f, firstRow, false, -3.f, chosen); // 3 crans vers le bas
	OneFrame(ctx, ls, dl, font, 40.f, firstRow, true, 0.f, chosen);	  // clic sur la première ligne visible
	::printf("    après 3 crans, clic sur la première ligne : élément %d\n", static_cast<int>(chosen));
	NKUI_CHECK(failures, chosen == 3, "la molette fait défiler la liste (l'élément 3 est en haut)");

	OneFrame(ctx, ls, dl, font, 10.f, h * 0.5f, true, 0.f, chosen); // rouvre
	const nkentseu::int32 before = chosen;
	OneFrame(ctx, ls, dl, font, 40.f, h + 2.f + h * 10.5f, true, 0.f, chosen); // sous le cadre (8 lignes)
	::printf("    clic sous la liste : élément %d (avant : %d)\n", static_cast<int>(chosen), static_cast<int>(before));
	NKUI_CHECK(failures, chosen == before, "un clic sous la liste ne choisit pas un élément caché");
	return failures;
}
