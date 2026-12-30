/**
 * @file futurs.cpp
 * @brief Exemple de la documentation (NKThreading) : NkPromise et NkFuture (passer un résultat d'un fil à un autre),
 *        NkThreadLocal (une valeur par fil).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à futurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkFuture.h"
#include "NKThreading/NkThreadLocal.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// [extrait:promesse]
	// Une NkPromise écrit le résultat ; la NkFuture associée le lit. Get attend si le résultat n'est pas prêt.
	threading::NkPromise<nk_int32> promesse;
	threading::NkFuture<nk_int32> futur = promesse.GetFuture();
	NkPrintln("résultat prêt au départ : {}", futur.IsReady() ? "oui" : "non");

	NkThread calculateur([&promesse](void *) {
		promesse.SetValue(6 * 7);
	});
	NkPrintln("résultat reçu par Get : {}", futur.Get()); // attend, puis rend 42
	calculateur.Join();
	NkPrintln("résultat prêt après : {}", futur.IsReady() ? "oui" : "non");
	// [/extrait]

	// [extrait:delai]
	// WaitFor attend au plus un délai. Rend faux si le résultat n'est pas arrivé.
	threading::NkPromise<nk_int32> jamais;
	threading::NkFuture<nk_int32> futurVide = jamais.GetFuture();
	NkPrintln("WaitFor(20) sans résultat : {}", futurVide.WaitFor(20) ? "prêt" : "délai dépassé");
	// [/extrait]

	// [extrait:local]
	// NkThreadLocal : chaque fil voit SA copie de la valeur, avec la valeur de départ donnée au constructeur.
	threading::NkThreadLocal<nk_int32> compteurLocal(100);
	compteurLocal.Set(compteurLocal.Get() + 1); // fil principal : 101
	nk_int32 vuParLeFil = 0;
	NkThread fil([&compteurLocal, &vuParLeFil](void *) {
		vuParLeFil = compteurLocal.Get(); // le fil part de 100, pas de 101
		compteurLocal.Set(vuParLeFil + 5);
	});
	fil.Join();
	NkPrintln("le fil principal voit : {}", compteurLocal.Get());
	NkPrintln("l'autre fil voyait au départ : {}", vuParLeFil);
	// [/extrait]
	return 0;
}
