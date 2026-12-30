/**
 * @file pool.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThreadPool, des fils déjà prêts à qui on donne des tâches.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pool.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// [extrait:taches]
	// Un pool de 2 fils. Enqueue donne une tâche ; Join attend que toutes les tâches soient finies.
	NkThreadPool pool(2);
	NkPrintln("nombre de fils du pool : {}", pool.GetNumWorkers());

	NkMutex mutex;
	nk_int32 somme = 0;
	for (nk_int32 i = 1; i <= 10; ++i) {
		pool.Enqueue([&mutex, &somme, i]() {
			threading::NkScopedLock<NkMutex> garde(mutex);
			somme += i;
		});
	}
	pool.Join();
	NkPrintln("somme de 1 à 10 calculée par le pool : {}", somme);
	NkPrintln("tâches terminées : {}", pool.GetTasksCompleted());
	// [/extrait]

	// [extrait:boucle]
	// ParallelFor coupe une boucle entre les fils. Chaque indice écrit sa propre case : pas de verrou.
	constexpr nk_size TAILLE = 8;
	nk_int32 doubles[TAILLE] = {0, 0, 0, 0, 0, 0, 0, 0};
	pool.ParallelFor(TAILLE, [&doubles](nk_size indice) {
		doubles[indice] = static_cast<nk_int32>(indice) * 2;
	});
	pool.Join();
	nk_int32 total = 0;
	for (nk_size i = 0; i < TAILLE; ++i) {
		total += doubles[i];
	}
	NkPrintln("doubles : {} {} {} {} {} {} {} {}", doubles[0], doubles[1], doubles[2], doubles[3], doubles[4], doubles[5], doubles[6], doubles[7]);
	NkPrintln("total : {}", total);
	// [/extrait]

	// [extrait:arret]
	// Shutdown arrête le pool. Le destructeur l'appelle aussi : tu n'as pas besoin de l'écrire.
	pool.Shutdown();
	NkPrintln("pool arrêté");
	// [/extrait]

	// [extrait:global]
	// Un pool commun à tout le programme existe déjà : GetGlobal().
	nk_int32 vu = 0;
	NkThreadPool::GetGlobal().Enqueue([&vu]() {
		vu = 99;
	});
	NkThreadPool::GetGlobal().Join();
	NkPrintln("le pool global a écrit : {}", vu);
	// [/extrait]
	return 0;
}
