/**
 * @file widgets_glisser_table.cpp
 * @brief Exemples compilés de la page Docs/exemples/Runtime/NKGui/a_compiler/NkGuiWidgets.md :
 *        1. glisser-déposer d'une entité d'une liste vers une autre ;
 *        2. une table à trois colonnes.
 * @details Sans fenêtre : le contexte est piloté image par image, la souris est simulée par ctx.input.
 *          Aucune bibliothèque standard (sortie par NkPrintln), aucun son, aucune fenêtre.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/NKGui.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nkgui;

namespace {

	struct Entite {
		uint32 id;
		const char *nom;
		const char *type;
		const char *taille;
	};

	// Une image : l'application pose d'abord l'entrée brute, puis BeginFrame, ses widgets, EndFrame.
	void Souris(NkGuiContext &ctx, float32 x, float32 y, bool bas) {
		ctx.input.mousePos = NkVec2{x, y};
		if (ctx.input.mouseDown[0] != bas) {
			ctx.input.AddMouseButtonEvent(0, bas);
		}
	}

	// Exemple 1 : source et cible, posées chacune juste APRÈS leur widget.
	bool g_livre = false;
	uint32 g_reparente = 0;
	uint32 g_parent = 0;

	void ImageGlisser(NkGuiContext &ctx) {
		const NkRect rs{20.f, 20.f, 100.f, 24.f}; // la source
		const NkRect rc{20.f, 120.f, 100.f, 24.f}; // la cible
		const uint32 id = 42;
		const uint32 monId = 7;

		Button(ctx, "Entite A", rs);
		if (BeginDragSource(ctx)) {
			SetDragPayload(ctx, "entity", &id, (int32)sizeof(id), "Entite A");
			EndDragSource(ctx);
		}
		Button(ctx, "Dossier", rc);
		if (BeginDropTarget(ctx)) {
			if (const void *p = AcceptDragPayload(ctx, "entity")) {
				g_reparente = *(const uint32 *)p;
				g_parent = monId;
				g_livre = true;
			}
			EndDropTarget(ctx);
		}
	}

	// Exemple 2 : la table à trois colonnes ; compte les cellules posées.
	int32 g_lignes = 0, g_cellules = 0;

	void ImageTable(NkGuiContext &ctx, const Entite *liste, int32 n) {
		g_lignes = 0;
		g_cellules = 0;
		if (BeginTable(ctx, "t", 3,
					   NkGuiTableFlags::NK_GuiTableFlags_Borders | NkGuiTableFlags::NK_GuiTableFlags_Row_Bg |
						   NkGuiTableFlags::NK_GuiTableFlags_Resizable)) {
			TableSetupColumn(ctx, "Nom", 0); // 0 = colonne étirable
			TableSetupColumn(ctx, "Type", 90); // largeur fixe en px
			TableSetupColumn(ctx, "Taille", 70);
			TableHeadersRow(ctx);
			for (int32 i = 0; i < n; ++i) {
				TableNextRow(ctx);
				++g_lignes;
				if (TableNextColumn(ctx)) { Text(ctx, liste[i].nom); ++g_cellules; }
				if (TableNextColumn(ctx)) { Text(ctx, liste[i].type); ++g_cellules; }
				if (TableNextColumn(ctx)) { Text(ctx, liste[i].taille); ++g_cellules; }
			}
			EndTable(ctx);
		}
	}

} // namespace

int main() {
	NkGuiContext ctx;
	ctx.Init(400, 300);
	SetCurrentContext(&ctx);

	// ── Exemple 1 : appui sur la source, déplacement, relâchement sur la cible ──
	const float32 dt = 1.f / 60.f;
	const struct { float32 x, y; bool bas; } film[] = {
		{50.f, 30.f, false}, {50.f, 30.f, true}, {50.f, 60.f, true}, {50.f, 100.f, true},
		{50.f, 130.f, true}, {50.f, 130.f, false}, {50.f, 130.f, false},
	};
	for (const auto &e : film) {
		Souris(ctx, e.x, e.y, e.bas);
		ctx.BeginFrame(dt);
		ImageGlisser(ctx);
		ctx.EndFrame();
	}
	NkPrintln("glisser : livre={} entite={} parent={}", g_livre ? 1 : 0, g_reparente, g_parent);

	// Contre-épreuve : un lâcher hors de toute cible ne livre rien.
	g_livre = false;
	const struct { float32 x, y; bool bas; } filmRate[] = {
		{50.f, 30.f, false}, {50.f, 30.f, true}, {50.f, 90.f, true}, {50.f, 250.f, true},
		{50.f, 250.f, false}, {50.f, 250.f, false},
	};
	for (const auto &e : filmRate) {
		Souris(ctx, e.x, e.y, e.bas);
		ctx.BeginFrame(dt);
		ImageGlisser(ctx);
		ctx.EndFrame();
	}
	NkPrintln("lacher hors cible : livre={}", g_livre ? 1 : 0);

	// ── Exemple 2 : la table ──
	const Entite liste[] = {
		{1, "Soleil", "Lumiere", "12 Ko"},
		{2, "Rocher", "Maillage", "340 Ko"},
		{3, "Herbe", "Materiau", "8 Ko"},
	};
	Souris(ctx, -100.f, -100.f, false);
	ctx.BeginFrame(dt);
	ImageTable(ctx, liste, 3);
	ctx.EndFrame();
	NkPrintln("table : lignes={} cellules={}", g_lignes, g_cellules);
	// Contre-épreuve : une table sans colonne ne s'ouvre pas.
	ctx.BeginFrame(dt);
	NkPrintln("table sans colonne ouverte : {}", BeginTable(ctx, "vide", 0) ? 1 : 0);
	ctx.EndFrame();

	ctx.Shutdown();
	return 0;
}
