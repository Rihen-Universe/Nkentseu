// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestEllipseSegments.cpp
// @Brief   AddEllipse ne dépasse jamais son tableau local de 256 points, quel que soit le nombre de segments.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : AddEllipse range ses points dans NkVec2 pts[256], borne
//  segs à 256, puis écrit segs + 1 points (le dernier referme la courbe) : pts[256] est écrit hors du tableau dès
//  256 segments, et AddPolyline lit 257 points.
//
//  CE QUE CE BANC MESURE : le nombre de sommets produits. À 256 segments ou plus, la courbe doit en produire
//  exactement autant qu'à 255 segments (la borne qui tient dans le tableau : 255 + 1 = 256 points). Avant la
//  correction, 256 et 300 segments produisent plus de sommets que 255 : le banc est rouge.
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIDrawList.h"

using namespace nkentseu::nkui;

NKUI_BANC(EllipseSegments) {
	int fautes = 0;
	NkUIDrawList dl;
	if (!dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	auto sommets = [&dl](nkentseu::int32 segs) -> nkentseu::uint32 {
		dl.Reset();
		dl.AddEllipse(NkVec2{400.f, 300.f}, 200.f, 120.f, NkColor::White, 1.f, segs);
		return dl.vtxCount;
	};
	const nkentseu::uint32 v64 = sommets(64);
	const nkentseu::uint32 v255 = sommets(255);
	const nkentseu::uint32 v256 = sommets(256);
	const nkentseu::uint32 v300 = sommets(300);
	::printf("    sommets : 64 seg -> %u ; 255 -> %u ; 256 -> %u ; 300 -> %u\n", v64, v255, v256, v300);
	NKUI_VERIFIE(fautes, v64 > 0 && v255 > v64, "la courbe se dessine, et plus fine avec plus de segments");
	NKUI_VERIFIE(fautes, v256 == v255, "256 segments : bornés à 255 (256 points, la taille du tableau)");
	NKUI_VERIFIE(fautes, v300 == v255, "300 segments : bornés à 255 aussi");
	dl.Destroy();
	return fautes;
}
