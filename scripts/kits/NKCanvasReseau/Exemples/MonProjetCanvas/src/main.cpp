/**
 * @file main.cpp
 * @brief MonProjetCanvas : le plus petit programme construit avec le kit NKCanvasReseau (version {VERSION}).
 * @details Une fenêtre NKCanvas avec un panneau NKGui : un bouton qui compte les clics, une glissière et un champ
 *          de texte. Point de départ pour un jeu 2D ou un outil (NKAudio et NKNetwork sont aussi dans le kit).
 *
 *          Argument (facultatif) : --images N   s'arrête seul après N images.
 *          Variables utiles (voir le LISEZMOI du kit) : NK_GFX_BACKEND=opengl|vulkan|dx11|dx12|software ;
 *          NK_GPU=nvidia|amd|intel|dediee|integree|0|1.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKContainers/String/NkFormat.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKWindow/NKMain.h"

using namespace nkentseu;

namespace {

	uint64 gImagesMax = 0; // --images N (0 : jamais)

	class MonProjetCanvas : public renderer::NkCanvasGuiApp {
		public:
			MonProjetCanvas() {
				Config().title = "MonProjetCanvas";
				Config().width = 640;
				Config().height = 400;
			}

		protected:
			void OnTick(float32 deltaTime) override {
				(void)deltaTime;
				++mImages;
				if (gImagesMax != 0 && mImages >= gImagesMax) {
					logger.Info("[MonProjetCanvas] {0} images, {1} clic(s), volume {2:.2f}", mImages, mClics, mVolume);
					Quit();
				}
			}

			void OnDraw(nkgui::NkGuiDrawList &dl) override {
				(void)dl;
				nkgui::NkGuiContext &ctx = Gui();
				if (nkgui::BeginPanel(ctx, "Mon projet Canvas", {40.f, 40.f, 560.f, 320.f})) {
					if (nkgui::Button(ctx, "Cliquer")) {
						++mClics;
					}
					nkgui::SliderFloat(ctx, "Volume", mVolume, 0.f, 1.f);
					nkgui::InputText(ctx, "Pseudo", mPseudo, static_cast<int32>(sizeof(mPseudo)));
					nkgui::EndPanel(ctx);
				}
			}

		private:
			float32 mVolume = 0.75f;
			char mPseudo[64] = "Rihen";
			int32 mClics = 0;
			uint64 mImages = 0;
	};

} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	nkentseu::NkAppData d{};
	d.appName = "MonProjetCanvas";
	d.appVersion = "1.0.0";
	return d;
})());

int nkmain(const nkentseu::NkEntryState &state) {
	for (usize i = 0; i + 1 < state.args.Size(); ++i) {
		uint64 n = 0;
		if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n))
			gImagesMax = n;
	}
	return nkentseu::renderer::NkCanvasApp::Run<MonProjetCanvas>(state);
}
