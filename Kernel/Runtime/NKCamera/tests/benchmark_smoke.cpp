// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// benchmark_smoke.cpp
// =============================================================================
// Description :
//   La mesure de durée de NkCameraPixelFormatToString, un million d'appels.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKCamera/NkCameraTypes.h"
#include "NKLogger/NkLog.h"

#include <ctime>

using namespace nkentseu;

// Un million de noms de format, chronométrés ; le total est écrit dans le journal.
TEST_CASE(NKCameraBenchmark, PixelFormatToStringLoop) {
	constexpr int kIters = 1000000;

	volatile std::size_t sink = 0;
	const clock_t t0 = std::clock();
	for (int i = 0; i < kIters; ++i) {
		sink += std::char_traits<char>::length(NkCameraPixelFormatToString(NkPixelFormat::NK_PixelFormat_RGBA8));
	}
	const clock_t t1 = std::clock();
	const double ns = (static_cast<double>(t1 - t0) * 1000000000.0) / static_cast<double>(CLOCKS_PER_SEC);
	ASSERT_TRUE(ns > 0.0);
	logger.Info("[NKCamera Benchmark] pixel-format stringify: {0} ns total (sink={1})", ns,
				static_cast<std::size_t>(sink));
}
