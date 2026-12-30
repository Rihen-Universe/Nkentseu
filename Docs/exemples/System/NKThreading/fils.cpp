/**
 * @file fils.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThread, lancer du travail dans un autre fil et l'attendre.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fils.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// [extrait:demarrer]
	// Le fil démarre tout de suite. La fonction reçoit un pointeur void : tu peux l'ignorer.
	nk_int32 resultat = 0;
	NkThread fil([&resultat](void *) {
		resultat = 6 * 7;
	});
	NkPrintln("le fil est joignable : {}", fil.Joinable() ? "oui" : "non");
	fil.Join(); // attend la fin du fil
	NkPrintln("résultat écrit par le fil : {}", resultat);
	NkPrintln("après Join, joignable : {}", fil.Joinable() ? "oui" : "non");
	// [/extrait]

	// [extrait:plusieurs]
	// Chaque fil écrit dans SA case : aucun fil ne touche la case d'un autre, donc aucun verrou n'est nécessaire.
	constexpr nk_int32 NOMBRE = 4;
	nk_int32 carres[NOMBRE] = {0, 0, 0, 0};
	NkThread fils[NOMBRE];
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		fils[numero].Start([&carres, numero](void *) {
			carres[numero] = numero * numero;
		});
	}
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		fils[numero].Join();
	}
	for (nk_int32 numero = 0; numero < NOMBRE; ++numero) {
		NkPrintln("  carré de {} = {}", numero, carres[numero]);
	}
	// [/extrait]

	// [extrait:identifiant]
	// Chaque fil a un identifiant. Dans le fil, GetCurrentThreadId() rend le sien.
	NkThread::ThreadId identifiantVu = 0;
	NkThread autre([&identifiantVu](void *) {
		identifiantVu = NkThread::GetCurrentThreadId();
	});
	const NkThread::ThreadId identifiantDuFil = autre.GetID();
	autre.Join();
	NkPrintln("le fil se voit avec son identifiant : {}", identifiantVu == identifiantDuFil ? "oui" : "non");
	NkPrintln("le fil principal a un autre identifiant : {}", NkThread::GetCurrentThreadId() != identifiantDuFil ? "oui" : "non");
	// [/extrait]
	return 0;
}
