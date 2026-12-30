/**
 * @file ui_point_entree.cpp
 * @brief Exemple compilé de la page a_compiler/NKUI.md : l'« usage complet » de NKUI (contexte, thème, polices, fenêtres,
 *        arrimage, barre de menus, widgets, sélecteur de couleur, rendu sur le processeur) et le ShapeOverride, sur une
 * @details petite vue de 320 x 200 sans fenêtre ni carte graphique. NKUI est déprécié (remplacé par NKEditorKit et NKGui) :
 *          l'exemple le documente tel qu'il est. Sortie comparée à ui_point_entree.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKUI/NKUI.h"
#include "NKLogger/NkLog.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nkui;

namespace {
	// ShapeOverride : une fonction (pas de capture) qui remplace le dessin du fond des boutons.
	int32 g_formesRedessinees = 0;
	void BoutonPerso(NkUIShapeOverrideCtx &s) {
		++g_formesRedessinees;
		s.dl->AddRectFilled(s.rect, NkColor{255, 0, 255, 255});
	}
} // namespace

int main() {
	logger.SetEnabled(false); // les messages d'information du journal ne font pas partie de la sortie de l'exemple

	const int32 L = 320, H = 200;
	// Les gros objets (contexte, polices, gestionnaires, rendu) vivent sur le tas.
	NkUIContext *ctx = new NkUIContext();
	NkUIFontManager *polices = new NkUIFontManager();
	NkUIWindowManager *wm = new NkUIWindowManager();
	NkUIDockManager *dock = new NkUIDockManager();
	NkUIAnimator *anim = new NkUIAnimator();
	NkUILayoutStack *ls = new NkUILayoutStack();
	NkUICPURenderer *rendu = new NkUICPURenderer();

	NkPrintln("ctx.Init : {}", ctx->Init(L, H) ? "réussi" : "échec");
	ctx->SetTheme(NkUITheme::Dark());
	NkPrintln("police par défaut : {}", polices->Init() ? "prête" : "échec");
	NkUIFont *police = polices->Default();
	wm->Init();
	dock->Init(NkRect{0.f, 25.f, static_cast<float32>(L), static_cast<float32>(H - 25)});
	NkPrintln("rendu processeur : {}", rendu->Init(L, H) ? "prêt" : "échec");

	float32 valeur = 0.5f;
	char nom[64] = "";
	bool ouverte = true, quitter = false;
	NkColor couleur{80, 160, 255, 255};
	bool fenetreAffichee = false;

	// Trois images, sans entrée (rien ne bouge, rien ne se clique).
	for (int32 image = 0; image < 3; ++image) {
		NkUIInputState entree{};
		entree.dt = 0.016f;
		anim->Update(entree.dt);

		ctx->BeginFrame(entree, 0.016f);
		wm->BeginFrame(*ctx);
		dock->BeginFrame(*ctx, *wm, *ctx->dl, *police);

		// Fond
		ctx->layers[0].AddRectFilled(NkRect{0.f, 0.f, static_cast<float32>(L), static_cast<float32>(H)},
									 ctx->theme.colors.bgPrimary);

		// Barre de menus
		if (NkUIMenu::BeginMenuBar(*ctx, *ctx->dl, *police, NkRect{0.f, 0.f, static_cast<float32>(L), 25.f})) {
			if (NkUIMenu::BeginMenu(*ctx, *ctx->dl, *police, "Fichier")) {
				NkUIMenu::MenuItem(*ctx, *ctx->dl, *police, "Nouveau", "Ctrl+N");
				NkUIMenu::Separator(*ctx, *ctx->dl);
				if (NkUIMenu::MenuItem(*ctx, *ctx->dl, *police, "Quitter")) {
					quitter = true;
				}
				NkUIMenu::EndMenu(*ctx);
			}
			NkUIMenu::EndMenuBar(*ctx);
		}

		// Une fenêtre
		if (NkUIWindow::Begin(*ctx, *wm, *ctx->dl, *police, *ls, "Proprietes", &ouverte,
							  NkUIWindowFlags::NK_UIWindowFlags_None)) {
			fenetreAffichee = true;
			NkUI::Text(*ctx, *ls, *ctx->dl, *police, "Couleur :");
			NkUIColorPickerFull::Draw(*ctx, *ctx->dl, *police, *ls, "##col", couleur);
			NkUI::Separator(*ctx, *ls, *ctx->dl);
			NkUI::SliderFloat(*ctx, *ls, *ctx->dl, *police, "Valeur", valeur, 0.f, 1.f);
			NkUI::InputText(*ctx, *ls, *ctx->dl, *police, "Nom", nom, static_cast<int32>(sizeof(nom)));
			NkUI::Button(*ctx, *ls, *ctx->dl, *police, "OK");
			NkUIWindow::End(*ctx, *wm, *ctx->dl, *ls);
		}

		dock->Render(*ctx, *ctx->dl, *police, *wm, *ls);
		ctx->EndFrame();
		wm->EndFrame(*ctx);

		rendu->BeginFrame(L, H);
		rendu->Submit(*ctx);
		rendu->EndFrame();
	}
	NkPrintln("la fenêtre « Proprietes » a été dessinée : {}", fenetreAffichee ? "oui" : "non");
	NkPrintln("sans entrée, rien n'a changé : valeur {}, nom vide : {}, quitter : {}", valeur, nom[0] == 0 ? "oui" : "non",
			  quitter ? "oui" : "non");
	const uint8 *pixels = rendu->GetPixels();
	NkPrintln("le tampon fait {} x {} pixels, pixels non vides : {}", rendu->GetWidth(), rendu->GetHeight(),
			  pixels != nullptr ? "oui" : "non");
	int32 colores = 0;
	for (int32 i = 0; pixels != nullptr && i < L * H; ++i) {
		if (pixels[i * 4 + 0] != 0 || pixels[i * 4 + 1] != 0 || pixels[i * 4 + 2] != 0) {
			++colores;
		}
	}
	NkPrintln("plus de la moitié de l'image est colorée (fond et fenêtre) : {}", colores > (L * H) / 2 ? "oui" : "non");

	// ── ShapeOverride : le dessin du fond des boutons est remplacé ──
	NkPrintln("formes redessinées avant l'override : {}", g_formesRedessinees);
	ctx->SetShapeOverride(NkUIWidgetType::NK_UIWidgetType_Button, BoutonPerso);
	{
		NkUIInputState entree{};
		entree.dt = 0.016f;
		ctx->BeginFrame(entree, 0.016f);
		wm->BeginFrame(*ctx);
		bool ouverte2 = true;
		if (NkUIWindow::Begin(*ctx, *wm, *ctx->dl, *police, *ls, "Autre", &ouverte2,
							  NkUIWindowFlags::NK_UIWindowFlags_None)) {
			NkUI::Button(*ctx, *ls, *ctx->dl, *police, "Hexagone");
			NkUIWindow::End(*ctx, *wm, *ctx->dl, *ls);
		}
		ctx->EndFrame();
		wm->EndFrame(*ctx);
	}
	NkPrintln("formes redessinées par la fonction de l'application : {}", g_formesRedessinees > 0 ? "oui" : "non");

	delete rendu;
	delete ls;
	delete anim;
	delete dock;
	delete wm;
	delete polices;
	delete ctx;
	return 0;
}
