// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestColorPicker.cpp
// @Brief   NkUI::ColorPicker choisit une couleur : teinte par l'angle, saturation par la distance au centre,
//          valeur par la barre du dessous.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : ColorPicker était un bouchon. Il dessinait une roue en lisant
//  r, g et b comme teinte, saturation et valeur, ne réagissait à rien et rendait toujours faux.
//
//  CE QUE CE BANC MESURE : un ColorPicker sans nœud en (0, 0), de taille colorPickerW (la roue est le carré du haut,
//  la barre de valeur est dessous). La couleur part du rouge pur à chaque essai.
//  1. Clic au centre de la roue : saturation 0, la couleur devient blanche, et ColorPicker rend vrai.
//  2. Clic au bord gauche de la roue (angle d'un demi-tour) : teinte 0,5, la couleur devient cyan.
//  3. Clic au bout gauche de la barre : valeur 0, la couleur devient noire.
//  Avant la correction, la couleur reste rouge et ColorPicker rend faux : rouge.
//  4. (garde) Clic dans le coin du carré, hors du disque : rien ne change.
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIWidgets.h"

using namespace nkentseu::nkui;

namespace {
	// Un clic en (x, y) sur un ColorPicker neuf parti du rouge pur ; rend ce que rend ColorPicker.
	bool UnClic(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &police, nkentseu::float32 x,
				nkentseu::float32 y, NkColor &couleur) {
		NkUIInputState entree{};
		entree.mousePos = NkVec2{x, y};
		entree.mouseDown[0] = true;
		entree.mouseClicked[0] = true;
		ctx.ClearActive();
		ctx.BeginFrame(entree, 0.016f);
		dl.Reset();
		ctx.dl = &dl;
		ls.depth = 0;
		couleur = NkColor{255, 0, 0, 255};
		return NkUI::ColorPicker(ctx, ls, dl, police, "Couleur", couleur);
	}
} // namespace

NKUI_BANC(ColorPicker) {
	int fautes = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont police;
	static NkUILayoutStack ls;
	if (!dl.vtx && !dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	const nkentseu::float32 sz = ctx.theme.metrics.colorPickerW;
	const nkentseu::float32 c = sz * 0.5f;
	NkColor col{};

	bool change = UnClic(ctx, ls, dl, police, c, c, col);
	::printf("    centre : rendu %d, couleur (%u, %u, %u)\n", change ? 1 : 0, static_cast<unsigned>(col.r),
			 static_cast<unsigned>(col.g), static_cast<unsigned>(col.b));
	NKUI_VERIFIE(fautes, change, "un clic au centre change la couleur (rend vrai)");
	NKUI_VERIFIE(fautes, col.r >= 250 && col.g >= 250 && col.b >= 250, "au centre, la couleur est blanche");

	UnClic(ctx, ls, dl, police, c - c * 0.99f, c, col);
	::printf("    bord gauche : couleur (%u, %u, %u)\n", static_cast<unsigned>(col.r), static_cast<unsigned>(col.g),
			 static_cast<unsigned>(col.b));
	NKUI_VERIFIE(fautes, col.r <= 10 && col.g >= 250 && col.b >= 250, "au bord gauche, la couleur est cyan");

	UnClic(ctx, ls, dl, police, 1.f, sz + 16.f, col);
	::printf("    barre, bout gauche : couleur (%u, %u, %u)\n", static_cast<unsigned>(col.r),
			 static_cast<unsigned>(col.g), static_cast<unsigned>(col.b));
	NKUI_VERIFIE(fautes, col.r <= 5 && col.g <= 5 && col.b <= 5, "au bout gauche de la barre, la couleur est noire");

	change = UnClic(ctx, ls, dl, police, 2.f, 2.f, col);
	NKUI_VERIFIE(fautes, !change && col.r == 255 && col.g == 0 && col.b == 0,
				 "un clic dans le coin, hors du disque, ne change rien");
	return fautes;
}
