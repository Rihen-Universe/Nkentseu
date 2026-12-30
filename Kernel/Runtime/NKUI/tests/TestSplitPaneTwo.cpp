/**
 * @file TestSplitPaneTwo.cpp
 * @brief NkUI::BeginSplitPane2 place le second panneau à côté (ou au-dessous) du premier, à sa juste taille.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : BeginSplit remplace les bornes du nœud par celles du premier
 *          panneau ; BeginSplitPane2 calculait alors la largeur du second sur le PREMIER panneau (w1 x (1 - r) - 2 au lieu
 *          de W x (1 - r) - 2), et en partage horizontal ne déplaçait rien : le second panneau recouvrait le premier.
 *
 *          CE QUE CE BANC MESURE : un partage de 400 x 200 en (10, 20), part du premier panneau 0,25.
 *            vertical   : premier {10, 20, 98, 200}, second {112, 20, 298, 200} ;
 *            horizontal : premier {10, 20, 400, 48}, second {10, 72, 400, 148}.
 *          Avant la correction, le second panneau vertical a 71,5 de large et l'horizontal reste sur le premier : rouge.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIWidgets.h"

#include <cmath>

using namespace nkentseu::nkui;

namespace {

	bool Equals(const NkRect &a, float x, float y, float w, float h) {
		return ::fabsf(a.x - x) < 0.01f && ::fabsf(a.y - y) < 0.01f && ::fabsf(a.w - w) < 0.01f &&
			   ::fabsf(a.h - h) < 0.01f;
	}

	int CheckSplit(NkUIContext &ctx, bool vertical, const float expected1[4], const float expected2[4]) {
		int failures = 0;
		static NkUILayoutStack ls;
		ls.depth = 0;
		float ratio = 0.25f;
		const bool opened = NkUI::BeginSplit(ctx, ls, vertical ? "partage_v" : "partage_h",
											 NkRect{10.f, 20.f, 400.f, 200.f}, vertical, &ratio);
		NKUI_CHECK(failures, opened && ls.Top() != nullptr, "BeginSplit ouvre le partage");
		if (!opened || !ls.Top())
			return failures;
		const NkRect p1 = ls.Top()->bounds;
		::printf("    %s : premier {%.1f, %.1f, %.1f, %.1f}\n", vertical ? "vertical" : "horizontal", p1.x, p1.y, p1.w,
				 p1.h);
		NKUI_CHECK(failures, Equals(p1, expected1[0], expected1[1], expected1[2], expected1[3]), "premier panneau");
		NKUI_CHECK(failures, NkUI::BeginSplitPane2(ctx, ls), "BeginSplitPane2 passe au second");
		const NkRect p2 = ls.Top()->bounds;
		::printf("    %s : second  {%.1f, %.1f, %.1f, %.1f}\n", vertical ? "vertical" : "horizontal", p2.x, p2.y, p2.w,
				 p2.h);
		NKUI_CHECK(failures, Equals(p2, expected2[0], expected2[1], expected2[2], expected2[3]),
				   "second panneau : à côté du premier, à sa juste taille");
		NKUI_CHECK(failures, ls.Top()->cursor.x == p2.x && ls.Top()->cursor.y == p2.y,
				   "le curseur part du coin du second panneau");
		NkUI::EndSplit(ctx, ls);
		NKUI_CHECK(failures, ls.depth == 0, "EndSplit ferme le partage");
		return failures;
	}

} // namespace

NKUI_BENCH(SplitPaneTwo) {
	int failures = 0;
	static NkUIContext ctx; // gros objet : hors de la pile
	static NkUIDrawList dl;
	if (!dl.vtx && !dl.Init()) {
		NKUI_CHECK(failures, false, "NkUIDrawList::Init");
		return failures;
	}
	dl.Reset();
	ctx.dl = &dl;
	const float v1[4] = {10.f, 20.f, 98.f, 200.f};
	const float v2[4] = {112.f, 20.f, 298.f, 200.f};
	failures += CheckSplit(ctx, true, v1, v2);
	const float h1[4] = {10.f, 20.f, 400.f, 48.f};
	const float h2[4] = {10.f, 72.f, 400.f, 148.f};
	failures += CheckSplit(ctx, false, h1, h2);
	return failures;
}
