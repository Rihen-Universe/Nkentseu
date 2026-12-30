/**
 * @file TestSliderFloat2Row.cpp
 * @brief Dans un nœud de mise en page, les deux curseurs de NkUI::SliderFloat2 sont côte à côte, sans se couvrir.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc, mal décrit alors comme « largeur nulle ») : SliderFloat2 posait
 *          son second curseur avec NkUI::SameLine. Dans un nœud, SameLine ne fait que décaler le curseur de 4 pixels depuis
 *          le début de la ligne (Free et Column n'avancent qu'en y) : le second curseur recouvrait le premier, décalé de
 *          4 pixels. En Column, SetNextWidth n'agit pas non plus : le premier curseur prenait toute la largeur.
 *
 *          CE QUE CE BANC MESURE : un nœud Column de 400 pixels de large, un SliderFloat2 « A » de largeur 0 (la place du
 *          nœud), valeurs 0,5. Image 1 : clic à x = 380 (le bout droit, sur la piste) : c'est A[1] qui doit bouger, A[0]
 *          doit rester à 0,5. Avant la correction, le premier curseur couvre tout le nœud et c'est A[0] qui part : rouge.
 *          Image 2 : clic à x = 20 : A[0] bouge et A[1] ne bouge pas (le banc agit sur les deux moitiés).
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
	// Une image : un nœud Column neuf de 400 x 300 en haut à gauche, un clic en (x, 30), puis SliderFloat2.
	void OneFrame(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font, nkentseu::float32 x,
				  nkentseu::float32 *values) {
		dl.Reset();
		ctx.dl = &dl;
		ctx.activeId = NKUI_ID_NONE;
		ctx.cursor = NkVec2{0.f, 0.f};
		ls.depth = 0;
		NkUILayoutNode *column = ls.Push();
		*column = NkUILayoutNode{};
		column->type = NkUILayoutType::NK_UILayoutType_Column;
		column->bounds = NkRect{0.f, 0.f, 400.f, 300.f};
		column->cursor = NkVec2{0.f, 0.f};
		// La valeur s'écrit AU-DESSUS du curseur (réglage par défaut) : la piste commence vers y = 18 et a 28 pixels
		// de haut ; y = 30 tombe dessus.
		ctx.input.mousePos = NkVec2{x, 30.f};
		ctx.input.mouseDown[0] = true;
		ctx.input.mouseClicked[0] = true;
		NkUI::SliderFloat2(ctx, ls, dl, font, "A", values, 0.f, 1.f, 0.f);
		ls.depth = 0;
	}
} // namespace

NKUI_BENCH(SliderFloat2Row) {
	int failures = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont font;
	static NkUILayoutStack ls;
	if (!dl.vtx && !dl.Init()) {
		NKUI_CHECK(failures, false, "NkUIDrawList::Init");
		return failures;
	}

	float a[2] = {0.5f, 0.5f};
	OneFrame(ctx, ls, dl, font, 380.f, a);
	::printf("    clic à x = 380 : A = {%.3f, %.3f}\n", a[0], a[1]);
	NKUI_CHECK(failures, a[1] > 0.5f, "le clic au bout droit tire le second curseur");
	NKUI_CHECK(failures, a[0] == 0.5f, "le premier curseur ne bouge pas (il ne couvre plus le second)");

	float b[2] = {0.5f, 0.5f};
	OneFrame(ctx, ls, dl, font, 20.f, b);
	::printf("    clic à x = 20 : A = {%.3f, %.3f}\n", b[0], b[1]);
	NKUI_CHECK(failures, b[0] < 0.5f, "le clic au bout gauche tire le premier curseur");
	NKUI_CHECK(failures, b[1] == 0.5f, "le second curseur ne bouge pas");
	return failures;
}
