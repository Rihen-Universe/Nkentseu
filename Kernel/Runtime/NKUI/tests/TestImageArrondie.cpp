// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestImageArrondie.cpp
// @Brief   NkUIDrawList::AddImageRounded arrondit vraiment les coins de l'image.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : AddImageRounded ignorait radius et appelait AddImage : un
//  quadrilatère à angles droits (4 sommets, dont le coin haut gauche exact).
//
//  CE QUE CE BANC MESURE : une image 100 x 60 en (10, 20), rayon 12. Il faut plus de 4 sommets, aucun sommet au
//  coin exact (le coin est rogné), tous dans le rectangle, des coordonnées de texture qui suivent la position
//  (u = (x - 10) / 100, v = (y - 20) / 60), une commande texturée qui porte la texture. Rayon 0 : l'image
//  ordinaire (4 sommets). Rayon 500 : borné à la moitié du petit côté, rien hors du rectangle. Avant la
//  correction, le rayon 12 donne 4 sommets dont le coin : rouge.
// =============================================================================

#include "NkUIBanc.h"

#include "NKUI/NkUIDrawList.h"

#include <cmath>

using namespace nkentseu::nkui;

NKUI_BANC(ImageArrondie) {
	int fautes = 0;
	NkUIDrawList dl;
	if (!dl.Init()) {
		NKUI_VERIFIE(fautes, false, "NkUIDrawList::Init");
		return fautes;
	}
	const NkRect dst{10.f, 20.f, 100.f, 60.f};

	dl.Reset();
	dl.AddImageRounded(7u, dst, 0.f, NkColor::White);
	NKUI_VERIFIE(fautes, dl.vtxCount == 4u, "rayon 0 : l'image ordinaire, 4 sommets");

	dl.Reset();
	dl.AddImageRounded(7u, dst, 12.f, NkColor::White);
	::printf("    rayon 12 : %u sommets, %u indices, %u commande(s)\n", dl.vtxCount, dl.idxCount, dl.cmdCount);
	NKUI_VERIFIE(fautes, dl.vtxCount > 4u, "rayon 12 : plus de 4 sommets");
	bool coin = false, dedans = true, uvJustes = true;
	for (nkentseu::uint32 i = 0; i < dl.vtxCount; ++i) {
		const NkUIVertex &v = dl.vtx[i];
		if (::fabsf(v.pos.x - dst.x) < 0.01f && ::fabsf(v.pos.y - dst.y) < 0.01f)
			coin = true;
		if (v.pos.x < dst.x - 0.01f || v.pos.x > dst.x + dst.w + 0.01f || v.pos.y < dst.y - 0.01f ||
			v.pos.y > dst.y + dst.h + 0.01f)
			dedans = false;
		if (::fabsf(v.uv.x - (v.pos.x - dst.x) / dst.w) > 1e-4f || ::fabsf(v.uv.y - (v.pos.y - dst.y) / dst.h) > 1e-4f)
			uvJustes = false;
	}
	NKUI_VERIFIE(fautes, !coin, "le coin haut gauche est rogné (aucun sommet au coin exact)");
	NKUI_VERIFIE(fautes, dedans, "tous les sommets sont dans le rectangle");
	NKUI_VERIFIE(fautes, uvJustes, "les coordonnées de texture suivent la position");
	NKUI_VERIFIE(fautes, dl.idxCount > 0u && dl.idxCount % 3u == 0u, "des triangles entiers");
	bool commande = false;
	for (nkentseu::uint32 c = 0; c < dl.cmdCount; ++c)
		if (dl.cmds[c].type == NkUIDrawCmdType::NK_UIDrawCmdType_Textured_Tris && dl.cmds[c].texId == 7u &&
			dl.cmds[c].idxCount == dl.idxCount)
			commande = true;
	NKUI_VERIFIE(fautes, commande, "une commande texturée porte la texture 7 et tous les indices");

	dl.Reset();
	dl.AddImageRounded(7u, dst, 500.f, NkColor::White);
	bool dedans2 = dl.vtxCount > 4u;
	for (nkentseu::uint32 i = 0; i < dl.vtxCount; ++i) {
		const NkUIVertex &v = dl.vtx[i];
		if (v.pos.x < dst.x - 0.01f || v.pos.x > dst.x + dst.w + 0.01f || v.pos.y < dst.y - 0.01f ||
			v.pos.y > dst.y + dst.h + 0.01f)
			dedans2 = false;
	}
	NKUI_VERIFIE(fautes, dedans2, "rayon 500 : borné, rien hors du rectangle");
	dl.Destroy();
	return fautes;
}
