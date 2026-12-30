/**
 * @file TestAddText.cpp
 * @brief NkUIDrawList::AddText et AddTextWrapped dessinent le texte sur les calques d'un contexte initialisé.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : AddText et AddTextWrapped étaient des bouchons vides. Les
 *          étiquettes que NkUIGizmo (axes, angles) et NkUIViewport3D (repère, faces du cube de vue) leur confient
 *          n'apparaissaient jamais.
 *
 *          CE QUE CE BANC MESURE : un NkUIContext initialisé (police intégrée). Sur son calque du dessus :
 *          1. AddText({10, 20}, "Gizmo X") ajoute des sommets, et le texte commence en haut à gauche de la position :
 *             son sommet le plus haut est entre y = 20 et y = 20 + un quart de la taille, le plus à gauche à x >= 10.
 *             Avant la correction : aucun sommet, rouge.
 *          2. AddTextWrapped({10, 60, 60, 100}, un texte long) ajoute des sommets. Avant : aucun, rouge.
 *          3. Une liste de dessin hors contexte (sans gestionnaire de polices) ne dessine rien et ne plante pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIFont.h"

using namespace nkentseu::nkui;

namespace {
	// Le rectangle englobant des sommets [debut, fin) de la liste.
	void Bounds(const NkUIDrawList &dl, nkentseu::uint32 start, nkentseu::uint32 end, nkentseu::float32 &xMin,
				nkentseu::float32 &yMin, nkentseu::float32 &yMax) {
		xMin = 1e9f;
		yMin = 1e9f;
		yMax = -1e9f;
		for (nkentseu::uint32 i = start; i < end; ++i) {
			const NkVec2 p = dl.vtx[i].pos;
			if (p.x < xMin)
				xMin = p.x;
			if (p.y < yMin)
				yMin = p.y;
			if (p.y > yMax)
				yMax = p.y;
		}
	}
} // namespace

NKUI_BENCH(AddText) {
	int failures = 0;
	static NkUIContext ctx; // gros objet : hors de la pile
	if (!ctx.Init(800, 600)) {
		NKUI_CHECK(failures, false, "NkUIContext::Init");
		return failures;
	}
	const NkUIFont *font = ctx.fontManager.Default();
	NKUI_CHECK(failures, font != nullptr, "le contexte a une police par défaut");
	if (!font)
		return failures;
	const nkentseu::float32 size = font->size;

	NkUIDrawList &layer = ctx.layers[NkUIContext::LAYER_OVERLAY];
	layer.Reset();
	layer.AddText(NkVec2{10.f, 20.f}, "Gizmo X", NkColor::White, 12.f);
	const nkentseu::uint32 afterText = layer.vtxCount;
	::printf("    AddText : %u sommets\n", static_cast<unsigned>(afterText));
	NKUI_CHECK(failures, afterText > 0, "AddText ajoute des sommets");
	if (afterText > 0) {
		nkentseu::float32 xMin = 0.f, yMin = 0.f, yMax = 0.f;
		Bounds(layer, 0, afterText, xMin, yMin, yMax);
		::printf("    texte : x >= %.2f, y de %.2f à %.2f (taille %.1f)\n", xMin, yMin, yMax,
				 static_cast<double>(size));
		NKUI_CHECK(failures, xMin >= 10.f - 0.01f && xMin < 10.f + size, "le texte commence à x = 10");
		NKUI_CHECK(failures, yMin >= 20.f - 0.01f && yMin <= 20.f + size * 0.25f,
				   "le haut du texte est à la position donnée (pas au-dessus, pas une ligne plus bas)");
	}

	layer.AddTextWrapped(NkRect{10.f, 60.f, 60.f, 100.f}, "un texte assez long pour aller a la ligne", NkColor::White);
	::printf("    AddTextWrapped : %u sommets\n", static_cast<unsigned>(layer.vtxCount - afterText));
	NKUI_CHECK(failures, layer.vtxCount > afterText, "AddTextWrapped ajoute des sommets");

	static NkUIDrawList alone;
	if (!alone.vtx && !alone.Init()) {
		NKUI_CHECK(failures, false, "NkUIDrawList::Init");
		return failures;
	}
	alone.Reset();
	alone.AddText(NkVec2{10.f, 20.f}, "Gizmo X", NkColor::White);
	NKUI_CHECK(failures, alone.vtxCount == 0, "sans gestionnaire de polices, AddText ne dessine rien");
	return failures;
}
