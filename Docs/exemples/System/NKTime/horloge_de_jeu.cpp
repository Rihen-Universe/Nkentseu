/**
 * @file horloge_de_jeu.cpp
 * @brief Exemple de la documentation (NKTime) : NkClock, l'horloge d'une boucle de jeu (delta, pause, vitesse).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à horloge_de_jeu.attendu.
 *        Les durées mesurées changent à chaque essai : l'exemple n'affiche que des valeurs fixes ou des comparaisons.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTime/NkClock.h"
#include "NKTime/NkChrono.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:tick]
	// Une frame : tu appelles Tick() une fois au début. Elle rend l'état de la frame.
	NkClock horloge;
	NkChrono::Sleep(static_cast<int64>(20));
	const NkClock::NkTime& frame = horloge.Tick();
	NkPrintln("numéro de la frame : {}", frame.frameCount);
	NkPrintln("durée de la frame positive : {}", frame.delta > 0.0f);
	NkPrintln("temps total positif : {}", frame.total > 0.0f);
	// [/extrait]

	// [extrait:vitesse]
	// SetTimeScale change la vitesse du temps du jeu : 0.5 est le ralenti, 2.0 l'accéléré.
	// Scaled() est la durée de la frame multipliée par cette vitesse.
	horloge.SetFixedDelta(0.02f);
	horloge.SetTimeScale(0.5f);
	const NkClock::NkTime& ralenti = horloge.Tick();
	NkPrintln("vitesse : {}", ralenti.timeScale);
	NkPrintln("pas fixe : {}", ralenti.fixedDelta);
	NkPrintln("pas fixe avec la vitesse : {}", ralenti.FixedScaled());
	NkPrintln("durée avec la vitesse = durée * vitesse : {}", ralenti.Scaled() == ralenti.delta * 0.5f);
	// [/extrait]

	// [extrait:pause]
	// En pause, le delta et les images par seconde valent zéro, mais les frames se comptent toujours.
	horloge.Pause();
	NkPrintln("en pause : {}", horloge.IsPaused());
	const NkClock::NkTime& figee = horloge.Tick();
	NkPrintln("delta : {}", figee.delta);
	NkPrintln("images par seconde : {}", figee.fps);
	NkPrintln("numéro de la frame : {}", figee.frameCount);
	horloge.Resume();
	NkPrintln("en pause : {}", horloge.IsPaused());
	// [/extrait]

	// [extrait:recommencer]
	// Reset() remet le compteur de frames et le temps total à zéro.
	horloge.Reset();
	NkPrintln("frames après Reset : {}", horloge.GetTime().frameCount);
	// [/extrait]
	return 0;
}
