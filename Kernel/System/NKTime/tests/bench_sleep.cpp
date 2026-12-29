// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Description :
// bench_sleep.cpp — Ce que `NkChrono::Sleep(n)` dort VRAIMENT.
//
// POURQUOI : `NkCameraDemos --demo=viewer` affiche un débit qui varie de 35 à
// 55 img/s sur une boucle plafonnée à 60 — 57 % d'amplitude, inexpliquée, et
// devenue le plancher de bruit d'au moins deux bancs d'essai (le mien et celui
// de l'agent NK3DModeler). On ne cherche pas ici à la résoudre : on cherche à
// SAVOIR SI LE SOMMEIL EN EST LA CAUSE, ou à l'éliminer.
//
// L'HYPOTHÈSE, et elle est écrite noir sur blanc dans le moteur :
//   `NkChrono.cpp:277` — « Granularité typique : ~15.6 ms sans timeBeginPeriod »
//   `NkRendererImpl.cpp:116` — `timeBeginPeriod(1)` … mais SEULEMENT là.
// Une application qui n'initialise pas NKRenderer — le viewer caméra tourne en
// OpenGL direct — garde donc la résolution de minuterie PAR DÉFAUT de Windows.
// Or la boucle se cale par `Sleep(16 - travail)`. Si un `Sleep(11)` dort en
// réalité 15,6 ms, la trame dure 5 + 15,6 = 20,6 ms, soit 48 img/s au lieu de 60
// — sans qu'aucune ligne de code ne paraisse fautive.
//
// CE QU'ON MESURE : la durée réelle de chaque `Sleep(n)` pour n de 1 à 16 ms.
// Deux régimes : sans, puis avec `timeBeginPeriod(1)`. La différence entre les
// deux EST la contribution de la minuterie — le reste est ailleurs.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKTime/NkChrono.h"
#include "NKCore/Text/NkOutput.h" // NkPrintfOutput : la sortie du noyau, sans la libc

#if defined(_WIN32)
extern "C" unsigned int __stdcall timeBeginPeriod(unsigned int uPeriod);
extern "C" unsigned int __stdcall timeEndPeriod(unsigned int uPeriod);
#endif

using namespace nkentseu;

namespace {

	// Répétitions par palier : assez pour lisser l'ordonnanceur, assez peu pour un banc court.
	constexpr int REPEAT_COUNT = 40;

	// Durée réelle moyenne d'un Sleep(requestedMs), en millisecondes ;
	// `worst` reçoit le plus long sommeil observé.
	float64 MeasureSleep(int64 requestedMs, float64 &worst) {
		float64 total = 0.0;
		worst = 0.0;
		for (int i = 0; i < REPEAT_COUNT; ++i) {
			const NkElapsedTime t0 = NkChrono::Now();
			NkChrono::SleepMilliseconds(requestedMs);
			const float64 ms = (float64)(NkChrono::Now() - t0).ToMicroseconds() / 1000.0;
			total += ms;
			if (ms > worst) {
				worst = ms;
			}
		}
		return total / (float64)REPEAT_COUNT;
	}

	// Une passe : chaque palier demandé, sa moyenne réelle, son pire et son surcoût.
	void RunPass(const char *title) {
		NkPrintfOutput("\n--- %s ---\n", title);
		NkPrintfOutput("  demande   reel moyen   pire   surcout\n");
		for (int64 d = 1; d <= 16; d += (d < 4 ? 1 : 4)) {
			float64 worst = 0.0;
			const float64 actual = MeasureSleep(d, worst);
			NkPrintfOutput("  %4lld ms   %8.2f ms  %6.2f  %+7.2f\n", (long long)d, actual, worst, actual - (float64)d);
		}
	}

} // namespace

int main() {
	NkPrintfOutput("Sommeil reel de NkChrono::SleepMilliseconds — %d repetitions par palier.\n", REPEAT_COUNT);

	// Premier régime : la minuterie par défaut de Windows.
	RunPass("SANS timeBeginPeriod (ce que vit toute app SANS NKRenderer)");

	// Second régime : la minuterie fine, comme NKRenderer la demande.
#if defined(_WIN32)
	timeBeginPeriod(1);
	RunPass("AVEC timeBeginPeriod(1) (ce que fait NKRenderer a son init)");
	timeEndPeriod(1);
#endif

	// Ce que la boucle du viewer subit reellement : travail + Sleep(16 - travail).
	NkPrintfOutput("\n--- Trame simulee : Sleep(16 - travail) ---\n");
	NkPrintfOutput("  travail   trame reelle   img/s\n");
	for (int64 workMs = 1; workMs <= 13; workMs += 3) {
		float64 total = 0.0;
		for (int i = 0; i < REPEAT_COUNT; ++i) {
			const NkElapsedTime t0 = NkChrono::Now();
			// On occupe le processeur `workMs` ms sans dormir, comme une image.
			while ((float64)(NkChrono::Now() - t0).ToMicroseconds() / 1000.0 < (float64)workMs) {
			}
			NkChrono::SleepMilliseconds(16 - workMs);
			total += (float64)(NkChrono::Now() - t0).ToMicroseconds() / 1000.0;
		}
		const float64 frameMs = total / (float64)REPEAT_COUNT;
		NkPrintfOutput("  %4lld ms   %9.2f ms   %5.1f\n", (long long)workMs, frameMs, 1000.0 / frameMs);
	}

	return 0;
}
