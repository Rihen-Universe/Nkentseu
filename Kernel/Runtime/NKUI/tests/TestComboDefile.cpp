// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestComboDefile.cpp
// @Brief   La liste ouverte de NkUI::Combo défile à la molette, et ses éléments cachés ne se cliquent plus.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : la liste ouverte de Combo montre 8 éléments au plus et ne
//  défile pas : les éléments 9 et suivants restaient inaccessibles. Pire, ils étaient seulement masqués par la
//  découpe : leurs rectangles existaient sous le cadre de la liste, si bien qu'un clic SOUS la liste choisissait un
//  élément invisible au lieu de fermer la liste.
//
//  CE QUE CE BANC MESURE : un Combo de 20 éléments, sans nœud, en haut à gauche.
//  1. Image 1 : clic sur le Combo, la liste s'ouvre. Image 2 : la souris sur la liste, molette de 3 crans vers le
//     bas. Image 3 : clic sur la première ligne visible : l'élément 3 doit être choisi (un élément par cran). Avant
//     la correction, la molette ne fait rien et c'est l'élément 0 : rouge.
//  2. Image 4 : la liste se rouvre. Image 5 : clic à la hauteur où serait l'élément 10, sous le cadre : rien ne doit
//     être choisi (la liste se ferme). Avant la correction, l'élément 10, invisible, est choisi : rouge.
// =============================================================================

#include "NkUIBanc.h"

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
	void UneImage(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &police, nkentseu::float32 x,
				  nkentseu::float32 y, bool clic, nkentseu::float32 molette, nkentseu::int32 &choisi) {
		NkUIInputState entree{};
		entree.mousePos = NkVec2{x, y};
		entree.mouseDown[0] = clic;
		entree.mouseClicked[0] = clic;
		entree.mouseWheel = molette;
		ctx.BeginFrame(entree, 0.016f);
		dl.Reset();
		ctx.dl = &dl;
		ls.depth = 0;
		NkUI::Combo(ctx, ls, dl, police, "C", choisi, kElements, 20, 160.f);
		ctx.EndFrame();
	}
} // namespace

NKUI_BANC(ComboDefile) {
	int fautes = 0;
	static NkUIContext ctx; // gros objets : hors de la pile
	static NkUIDrawList dl;
	static NkUIFont police;
	static NkUILayoutStack ls;
	NkUIDrawList &calquePopups = ctx.layers[NkUIContext::LAYER_POPUPS];
	if ((!dl.vtx && !dl.Init()) || (!calquePopups.vtx && !calquePopups.Init())) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	const nkentseu::float32 h = ctx.GetItemHeight();
	// La liste commence sous le Combo (y = h) ; sa première ligne en y = h + 2.
	const nkentseu::float32 premiereLigne = h + 2.f + h * 0.5f;

	nkentseu::int32 choisi = 0;
	UneImage(ctx, ls, dl, police, 10.f, h * 0.5f, true, 0.f, choisi);		 // ouvre
	UneImage(ctx, ls, dl, police, 40.f, premiereLigne, false, -3.f, choisi); // 3 crans vers le bas
	UneImage(ctx, ls, dl, police, 40.f, premiereLigne, true, 0.f, choisi);	 // clic sur la première ligne visible
	::printf("    après 3 crans, clic sur la première ligne : élément %d\n", static_cast<int>(choisi));
	NKUI_VERIFIE(fautes, choisi == 3, "la molette fait défiler la liste (l'élément 3 est en haut)");

	UneImage(ctx, ls, dl, police, 10.f, h * 0.5f, true, 0.f, choisi); // rouvre
	const nkentseu::int32 avant = choisi;
	UneImage(ctx, ls, dl, police, 40.f, h + 2.f + h * 10.5f, true, 0.f, choisi); // sous le cadre (8 lignes)
	::printf("    clic sous la liste : élément %d (avant : %d)\n", static_cast<int>(choisi), static_cast<int>(avant));
	NKUI_VERIFIE(fautes, choisi == avant, "un clic sous la liste ne choisit pas un élément caché");
	return fautes;
}
