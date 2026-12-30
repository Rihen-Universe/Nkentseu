// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKWindow/Core/NkTypes.h"
#include "NKEvent/NkGraphicsEvent.h" // NkGraphicsApi et NkGraphicsApiToString
#include "NKLogger/NkLog.h"
#include "NKEvent/NkGraphicsEvent.h" // NkGraphicsApiToString vit ici (2026-09-04)

#include <ctime>

using namespace nkentseu;

TEST_CASE(NKWindowBenchmark, RendererApiToStringLoop) {
	constexpr int kIters = 1000000;

	volatile std::size_t sink = 0;
	const clock_t t0 = std::clock();
	for (int i = 0; i < kIters; ++i) {
		// Apport de feat/noge-feu conserve (mesure le 2026-09-12) : la sentinelle
		// *_RENDERER_API_MAX n'existe dans AUCUN en-tete du depot ; borner sur
		// NK_GraphicsApi_Nvn+1 serait equivalent, NK_GraphicsApi_Max etant l'enumerateur
		// suivant. On garde la forme de main, qui nomme la sentinelle.
		// La sentinelle s'appelle NK_GraphicsApi_Max. Le nom employe ici,
		// NK_GFX_API_RENDERER_API_MAX, n'a jamais existe, et l'en-tete qui
		// declare NkGraphicsApiToString n'etait pas inclus : ce fichier ne
		// compilait pas, donc TOUTE la suite de tests de NKWindow etait morte
		// sans que rien ne le dise. Repare le 2026-09-05.
		sink += std::char_traits<char>::length(
			NkGraphicsApiToString(static_cast<NkGraphicsApi>(i % static_cast<int>(NkGraphicsApi::NK_GraphicsApi_Max))));
	}
	const clock_t t1 = std::clock();
	const double ns = (static_cast<double>(t1 - t0) * 1000000000.0) / static_cast<double>(CLOCKS_PER_SEC);
	ASSERT_TRUE(ns > 0.0);
	logger.Info("[NKWindow Benchmark] renderer API stringify: {0} ns total (sink={1})", ns,
				static_cast<std::size_t>(sink));
}
