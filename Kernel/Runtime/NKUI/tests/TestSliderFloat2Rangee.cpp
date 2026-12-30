// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestSliderFloat2Rangee.cpp
// @Brief   Dans un nœud de mise en page, les deux curseurs de NkUI::SliderFloat2 sont côte à côte, sans se couvrir.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc, mal décrit alors comme « largeur nulle ») : SliderFloat2 posait
//  son second curseur avec NkUI::SameLine. Dans un nœud, SameLine ne fait que décaler le curseur de 4 pixels depuis
//  le début de la ligne (Free et Column n'avancent qu'en y) : le second curseur recouvrait le premier, décalé de
//  4 pixels. En Column, SetNextWidth n'agit pas non plus : le premier curseur prenait toute la largeur.
//
//  CE QUE CE BANC MESURE : un nœud Column de 400 pixels de large, un SliderFloat2 « A » de largeur 0 (la place du
//  nœud), valeurs 0,5. Image 1 : clic à x = 380 (le bout droit, sur la piste) : c'est A[1] qui doit bouger, A[0]
//  doit rester à 0,5. Avant la correction, le premier curseur couvre tout le nœud et c'est A[0] qui part : rouge.
//  Image 2 : clic à x = 20 : A[0] bouge et A[1] ne bouge pas (le banc agit sur les deux moitiés).
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIWidgets.h"

using namespace nkentseu::nkui;

namespace {
	// Une image : un nœud Column neuf de 400 x 300 en haut à gauche, un clic en (x, 30), puis SliderFloat2.
	void UneImage(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &police, nkentseu::float32 x,
				  nkentseu::float32 *valeurs) {
		dl.Reset();
		ctx.dl = &dl;
		ctx.activeId = NKUI_ID_NONE;
		ctx.cursor = NkVec2{0.f, 0.f};
		ls.depth = 0;
		NkUILayoutNode *colonne = ls.Push();
		*colonne = NkUILayoutNode{};
		colonne->type = NkUILayoutType::NK_UILayoutType_Column;
		colonne->bounds = NkRect{0.f, 0.f, 400.f, 300.f};
		colonne->cursor = NkVec2{0.f, 0.f};
		// La valeur s'écrit AU-DESSUS du curseur (réglage par défaut) : la piste commence vers y = 18 et a 28 pixels
		// de haut ; y = 30 tombe dessus.
		ctx.input.mousePos = NkVec2{x, 30.f};
		ctx.input.mouseDown[0] = true;
		ctx.input.mouseClicked[0] = true;
		NkUI::SliderFloat2(ctx, ls, dl, police, "A", valeurs, 0.f, 1.f, 0.f);
		ls.depth = 0;
	}
} // namespace

NKUI_BANC(SliderFloat2Rangee) {
	int fautes = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont police;
	static NkUILayoutStack ls;
	if (!dl.vtx && !dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}

	float a[2] = {0.5f, 0.5f};
	UneImage(ctx, ls, dl, police, 380.f, a);
	::printf("    clic à x = 380 : A = {%.3f, %.3f}\n", a[0], a[1]);
	NKUI_VERIFIE(fautes, a[1] > 0.5f, "le clic au bout droit tire le second curseur");
	NKUI_VERIFIE(fautes, a[0] == 0.5f, "le premier curseur ne bouge pas (il ne couvre plus le second)");

	float b[2] = {0.5f, 0.5f};
	UneImage(ctx, ls, dl, police, 20.f, b);
	::printf("    clic à x = 20 : A = {%.3f, %.3f}\n", b[0], b[1]);
	NKUI_VERIFIE(fautes, b[0] < 0.5f, "le clic au bout gauche tire le premier curseur");
	NKUI_VERIFIE(fautes, b[1] == 0.5f, "le second curseur ne bouge pas");
	return fautes;
}
