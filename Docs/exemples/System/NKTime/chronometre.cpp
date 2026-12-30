/**
 * @file chronometre.cpp
 * @brief Exemple de la documentation (NKTime) : mesurer le temps avec NkChrono, lire le résultat avec NkElapsedTime.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à chronometre.attendu.
 *        Les durées mesurées changent à chaque essai : l'exemple n'affiche que des comparaisons qui restent vraies.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTime/NkChrono.h"
#include "NKTime/NkElapsedTime.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:mesurer]
	// Le chronomètre démarre quand tu le construis.
	NkChrono chrono;
	NkChrono::Sleep(static_cast<int64>(30));   // on attend 30 millisecondes

	// Elapsed() lit le temps écoulé sans remettre le chrono à zéro.
	NkElapsedTime ecoule = chrono.Elapsed();
	NkPrintln("au moins 30 ms : {}", ecoule.ToMilliseconds() >= 30.0);
	NkPrintln("moins d'une seconde : {}", ecoule.ToSeconds() < 1.0);
	// [/extrait]

	// [extrait:remise_a_zero]
	// Reset() rend le temps écoulé, puis repart de zéro. Pratique pour mesurer des intervalles qui se suivent.
	NkElapsedTime premier = chrono.Reset();
	NkElapsedTime second = chrono.Elapsed();
	NkPrintln("le premier intervalle est plus long : {}", premier > second);
	// [/extrait]

	// [extrait:unites]
	// NkElapsedTime garde la même durée dans quatre unités. Tu lis celle qui t'arrange.
	NkElapsedTime une = NkElapsedTime::FromMilliseconds(1500.0);
	NkPrintln("{} ns", static_cast<int64>(une.nanoseconds));
	NkPrintln("{} us", static_cast<int64>(une.microseconds));
	NkPrintln("{} ms", une.milliseconds);
	NkPrintln("{} s", une.seconds);
	NkPrintln("texte : {}", une.ToString().CStr());
	// [/extrait]

	// [extrait:calcul]
	// On additionne, on soustrait, on multiplie, on compare.
	NkElapsedTime a = NkElapsedTime::FromSeconds(2.0);
	NkElapsedTime b = NkElapsedTime::FromMilliseconds(500.0);
	NkPrintln("a + b = {} s", (a + b).ToSeconds());
	NkPrintln("a - b = {} s", (a - b).ToSeconds());
	NkPrintln("a * 3 = {} s", (a * 3.0).ToSeconds());
	NkPrintln("a / 4 = {} ms", (a / 4.0).ToMilliseconds());
	NkPrintln("a > b : {}", a > b);
	// [/extrait]

	// [extrait:instant]
	// Now() donne un instant absolu, qui ne recule jamais. Sa valeur seule ne veut rien dire : on la compare à une autre.
	NkElapsedTime debut = NkChrono::Now();
	NkElapsedTime fin = NkChrono::Now();
	NkPrintln("l'horloge ne recule pas : {}", fin >= debut);
	NkPrintln("la fréquence est positive : {}", NkChrono::GetFrequency() > 0);
	// [/extrait]

	// [extrait:dormir]
	// On peut dormir en millisecondes, en microsecondes ou en nanosecondes, ou donner une NkDuration.
	// Sans BeginPreciseTiming(), un sommeil sous Windows dure au moins environ 15 ms.
	NkChrono::BeginPreciseTiming();
	NkChrono precis;
	NkChrono::SleepMilliseconds(5);
	NkChrono::EndPreciseTiming();
	NkPrintln("5 ms de sommeil précis : {}", precis.Elapsed().ToMilliseconds() >= 5.0);
	// [/extrait]
	return 0;
}
