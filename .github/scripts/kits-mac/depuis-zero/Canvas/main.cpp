// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Projet 2D écrit DEPUIS ZÉRO par un apprenant, avec le seul kit NKCanvasReseau (le workflow build-kits-mac
// le construit comme le dit le LISEZMOI du kit). Un grand rectangle MAGENTA sur le fond de NKCanvas, et un
// bouton NKGui. La capture est celle de NKCanvas (--capture=image.png --capture-frame=N).
//
// Le critère du workflow (critere_image.py magenta) cherche le rectangle dans la capture. Sa contre-épreuve
// retire la ligne marquée RECTANGLE_MAGENTA : le critère doit manquer.
// =============================================================================

#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKWindow/NKMain.h"

using namespace nkentseu;

namespace {

	class MonProjet2D : public renderer::NkCanvasGuiApp {
		public:
			MonProjet2D() {
				Config().title = "Mon projet 2D";
				Config().width = 640;
				Config().height = 400;
			}

		protected:
			void OnDraw(nkgui::NkGuiDrawList &dl) override {
				dl.AddRectFilled(nkgui::NkRect(120.f, 90.f, 400.f, 220.f), nkgui::NkColor(230, 40, 200)); // RECTANGLE_MAGENTA
				nkgui::NkGuiContext &ctx = Gui();
				if (nkgui::BeginPanel(ctx, "Mon projet 2D", { 20.f, 20.f, 200.f, 60.f })) {
					if (nkgui::Button(ctx, "Cliquer")) ++mClics;
					nkgui::EndPanel(ctx);
				}
			}

		private:
			int32 mClics = 0;
	};

} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	nkentseu::NkAppData d{};
	d.appName = "MonProjet2DDepuisZero";
	d.appVersion = "1.0.0";
	return d;
})());

int nkmain(const nkentseu::NkEntryState &state) {
	return nkentseu::renderer::NkCanvasApp::Run<MonProjet2D>(state);
}
