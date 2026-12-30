/**
 * @file TestColorPicker.cpp
 * @brief NkUI::ColorPicker choisit une couleur : teinte par l'angle, saturation par la distance au centre,
 *        valeur par la barre du dessous.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : ColorPicker était un bouchon. Il dessinait une roue en lisant
 *          r, g et b comme teinte, saturation et valeur, ne réagissait à rien et rendait toujours faux.
 *
 *          CE QUE CE BANC MESURE : un ColorPicker sans nœud en (0, 0), de taille colorPickerW (la roue est le carré du haut,
 *          la barre de valeur est dessous). La couleur part du rouge pur à chaque essai.
 *          1. Clic au centre de la roue : saturation 0, la couleur devient blanche, et ColorPicker rend vrai.
 *          2. Clic au bord gauche de la roue (angle d'un demi-tour) : teinte 0,5, la couleur devient cyan.
 *          3. Clic au bout gauche de la barre : valeur 0, la couleur devient noire.
 *          Avant la correction, la couleur reste rouge et ColorPicker rend faux : rouge.
 *          4. (garde) Clic dans le coin du carré, hors du disque : rien ne change.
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
	// Un clic en (x, y) sur un ColorPicker neuf parti du rouge pur ; rend ce que rend ColorPicker.
	bool OneClick(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font, nkentseu::float32 x,
				  nkentseu::float32 y, NkColor &color) {
		NkUIInputState input{};
		input.mousePos = NkVec2{x, y};
		input.mouseDown[0] = true;
		input.mouseClicked[0] = true;
		ctx.ClearActive();
		ctx.BeginFrame(input, 0.016f);
		dl.Reset();
		ctx.dl = &dl;
		ls.depth = 0;
		color = NkColor{255, 0, 0, 255};
		return NkUI::ColorPicker(ctx, ls, dl, font, "Couleur", color);
	}
} // namespace

NKUI_BENCH(ColorPicker) {
	int failures = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont font;
	static NkUILayoutStack ls;
	if (!dl.vtx && !dl.Init()) {
		NKUI_CHECK(failures, false, "NkUIDrawList::Init");
		return failures;
	}
	const nkentseu::float32 sz = ctx.theme.metrics.colorPickerW;
	const nkentseu::float32 c = sz * 0.5f;
	NkColor col{};

	bool change = OneClick(ctx, ls, dl, font, c, c, col);
	::printf("    centre : rendu %d, couleur (%u, %u, %u)\n", change ? 1 : 0, static_cast<unsigned>(col.r),
			 static_cast<unsigned>(col.g), static_cast<unsigned>(col.b));
	NKUI_CHECK(failures, change, "un clic au centre change la couleur (rend vrai)");
	NKUI_CHECK(failures, col.r >= 250 && col.g >= 250 && col.b >= 250, "au centre, la couleur est blanche");

	OneClick(ctx, ls, dl, font, c - c * 0.99f, c, col);
	::printf("    bord gauche : couleur (%u, %u, %u)\n", static_cast<unsigned>(col.r), static_cast<unsigned>(col.g),
			 static_cast<unsigned>(col.b));
	NKUI_CHECK(failures, col.r <= 10 && col.g >= 250 && col.b >= 250, "au bord gauche, la couleur est cyan");

	OneClick(ctx, ls, dl, font, 1.f, sz + 16.f, col);
	::printf("    barre, bout gauche : couleur (%u, %u, %u)\n", static_cast<unsigned>(col.r),
			 static_cast<unsigned>(col.g), static_cast<unsigned>(col.b));
	NKUI_CHECK(failures, col.r <= 5 && col.g <= 5 && col.b <= 5, "au bout gauche de la barre, la couleur est noire");

	change = OneClick(ctx, ls, dl, font, 2.f, 2.f, col);
	NKUI_CHECK(failures, !change && col.r == 255 && col.g == 0 && col.b == 0,
			   "un clic dans le coin, hors du disque, ne change rien");
	return failures;
}
