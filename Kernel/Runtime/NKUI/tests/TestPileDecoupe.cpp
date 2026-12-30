// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestPileDecoupe.cpp
// @Brief   La pile de découpe de NkUIDrawList reste appariée au-delà de ses 32 niveaux.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : PushClipRect au-delà du 32e niveau n'empile rien, mais chaque
//  PopClipRect dépile : le Pop qui répond à un Push ignoré retire un VRAI niveau, et tout ce qui suit est dessiné
//  avec la découpe du niveau d'en dessous.
//
//  CE QUE CE BANC MESURE : 34 Push de rectangles distincts (x = indice), puis les Pop un à un. Après le premier Pop
//  (celui du 34e Push, ignoré), puis le deuxième (celui du 33e, ignoré aussi), la découpe doit rester celle du 32e
//  niveau (x = 31) ; au troisième Pop, celle du 31e (x = 30). Avant la correction, le premier Pop rend déjà x = 30 :
//  le banc est rouge. Enfin, des Pop de trop sur une pile vide ne cassent rien (découpe infinie).
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIDrawList.h"

using namespace nkentseu::nkui;

NKUI_BANC(PileDecoupe) {
	int fautes = 0;
	NkUIDrawList dl;
	if (!dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	dl.Reset();
	for (int i = 0; i < 34; ++i) {
		const float f = static_cast<float>(i);
		dl.PushClipRect(NkRect{f, f, 1000.f - 2.f * f, 1000.f - 2.f * f}, false);
	}
	::printf("    après 34 Push : x = %.0f\n", dl.GetClipRect().x);
	NKUI_VERIFIE(fautes, dl.GetClipRect().x == 31.f, "34 Push : la découpe est celle du 32e niveau (x = 31)");
	dl.PopClipRect();
	::printf("    1er Pop : x = %.0f\n", dl.GetClipRect().x);
	NKUI_VERIFIE(fautes, dl.GetClipRect().x == 31.f, "1er Pop (Push ignoré) : toujours le 32e niveau");
	dl.PopClipRect();
	::printf("    2e Pop : x = %.0f\n", dl.GetClipRect().x);
	NKUI_VERIFIE(fautes, dl.GetClipRect().x == 31.f, "2e Pop (Push ignoré) : toujours le 32e niveau");
	dl.PopClipRect();
	::printf("    3e Pop : x = %.0f\n", dl.GetClipRect().x);
	NKUI_VERIFIE(fautes, dl.GetClipRect().x == 30.f, "3e Pop : le 31e niveau (x = 30)");
	for (int i = 0; i < 40; ++i)
		dl.PopClipRect();
	const NkRect vide = dl.GetClipRect();
	NKUI_VERIFIE(fautes, vide.x == 0.f && vide.w >= 1e9f, "Pop de trop sur une pile vide : découpe infinie");
	dl.PushClipRect(NkRect{5.f, 6.f, 7.f, 8.f}, false);
	NKUI_VERIFIE(fautes, dl.GetClipRect().x == 5.f, "après les Pop de trop, un Push reprend au premier niveau");
	dl.Destroy();
	return fautes;
}
