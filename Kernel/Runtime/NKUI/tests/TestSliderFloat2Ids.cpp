// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestSliderFloat2Ids.cpp
// @Brief   Deux NkUI::SliderFloat2 ne partagent plus l'identifiant de leur premier curseur.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : SliderFloat2 nommait son premier curseur « <label>##0 » : la
//  partie après « ## » fait l'identifiant, donc « 0 » pour TOUS les SliderFloat2 d'une même fenêtre. Tirer le
//  premier curseur de l'un tirait aussi le premier curseur de tous les autres.
//
//  CE QUE CE BANC MESURE : deux SliderFloat2, « A » en haut et « B » 300 pixels plus bas, valeurs 0,5. La souris
//  clique sur le premier curseur de A (x = 12, y = 30) : A[0] doit bouger (le banc n'est pas vide), B[0] doit
//  rester à 0,5. Avant la correction, B[0] devient actif lui aussi et suit la souris : rouge.
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIWidgets.h"

using namespace nkentseu::nkui;

NKUI_BANC(SliderFloat2Ids) {
	int fautes = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont police;
	static NkUILayoutStack ls;
	if (!dl.vtx && !dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	dl.Reset();
	ctx.dl = &dl;
	ls.depth = 0;
	ctx.activeId = NKUI_ID_NONE;
	// La valeur s'écrit AU-DESSUS du curseur (réglage par défaut) : la piste commence vers y = 18 et a 28 pixels de
	// haut ; y = 30 tombe dessus, x = 12 au début de la piste.
	ctx.input.mousePos = NkVec2{12.f, 30.f};
	ctx.input.mouseDown[0] = true;
	ctx.input.mouseClicked[0] = true;

	float a[2] = {0.5f, 0.5f};
	float b[2] = {0.5f, 0.5f};
	ctx.cursor = NkVec2{0.f, 0.f};
	NkUI::SliderFloat2(ctx, ls, dl, police, "A", a, 0.f, 1.f, 300.f);
	ctx.cursor = NkVec2{0.f, 300.f};
	NkUI::SliderFloat2(ctx, ls, dl, police, "B", b, 0.f, 1.f, 300.f);
	::printf("    A = {%.3f, %.3f} ; B = {%.3f, %.3f}\n", a[0], a[1], b[0], b[1]);
	NKUI_VERIFIE(fautes, a[0] < 0.5f, "le clic sur le premier curseur de A le tire (le banc agit)");
	NKUI_VERIFIE(fautes, a[1] == 0.5f, "le second curseur de A ne bouge pas");
	NKUI_VERIFIE(fautes, b[0] == 0.5f, "le premier curseur de B ne bouge pas (identifiant propre)");
	NKUI_VERIFIE(fautes, b[1] == 0.5f, "le second curseur de B ne bouge pas");
	return fautes;
}
