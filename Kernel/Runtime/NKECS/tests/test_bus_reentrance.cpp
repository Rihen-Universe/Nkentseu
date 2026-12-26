// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_bus_reentrance : un rappel d'abonné qui agit sur le canal qui l'appelle.
//
// Le défaut (trouvé en compilant la page NkGameplayEventBus) : NkEventChannel<T>::Emit et Drain gardent le verrou
// du canal (un NkMutex non récursif) pendant qu'ils appellent les rappels. Un rappel qui appelle Unsubscribe
// (se désabonner après un premier appel, exemple 3 de la page) ou Queue (poster un événement de suite) sur le même
// canal reprend ce verrou sur le même fil : BLOCAGE définitif.
//
// Usage : test_bus_reentrance <cas> avec cas = 1 à 4, un cas par processus (un blocage ne doit pas masquer les autres) :
//   1  Emit : le rappel se désabonne lui-même ; un second Emit ne l'appelle plus ;
//   2  Emit : le rappel poste un autre événement du même type (Queue) ; Drain le livre ensuite ;
//   3  Drain : le rappel se désabonne ; le Drain suivant ne l'appelle plus ;
//   4  contre-épreuve : un rappel ordinaire (sans réentrance) est appelé à chaque Emit.
// Critères annoncés AVANT la mesure : les cas 1, 2, 3 doivent être ROUGES (blocage, code 124 sous « timeout ») sur le
// code d'avant, VERTS après la correction ; le cas 4 vert des deux côtés.
// =============================================================================

#include "NKECS/Events/NkGameplayEventBus.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using nkentseu::NkPrintln;
using namespace nkentseu::ecs;

struct Evt {
	int32 v = 0;
};

int main(int argc, char **argv) {
	const int32 cas = argc > 1 ? (argv[1][0] - '0') : 0;
	NkGameplayEventBus bus;
	NkGameplayEventBus::SubscriptionId id = 0;
	int32 appels = 0;
	bool ok = false;

	if (cas == 1) {
		id = bus.Subscribe<Evt>([&](const Evt &) {
			++appels;
			bus.Unsubscribe<Evt>(id);
		});
		bus.Emit<Evt>(Evt{1});
		bus.Emit<Evt>(Evt{2});
		ok = (appels == 1);
	} else if (cas == 2) {
		int32 vus = 0;
		id = bus.Subscribe<Evt>([&](const Evt &e) {
			++appels;
			vus += e.v;
			if (e.v == 1) {
				bus.Queue<Evt>(Evt{10});
			}
		});
		bus.Emit<Evt>(Evt{1});
		bus.Drain();
		ok = (appels == 2 && vus == 11);
	} else if (cas == 3) {
		id = bus.Subscribe<Evt>([&](const Evt &) {
			++appels;
			bus.Unsubscribe<Evt>(id);
		});
		bus.Queue<Evt>(Evt{1});
		bus.Drain();
		bus.Queue<Evt>(Evt{2});
		bus.Drain();
		ok = (appels == 1);
	} else if (cas == 4) {
		id = bus.Subscribe<Evt>([&](const Evt &) { ++appels; });
		bus.Emit<Evt>(Evt{1});
		bus.Emit<Evt>(Evt{2});
		ok = (appels == 2);
	}
	NkPrintln("cas {} : appels {} : {}", cas, appels, ok ? "OK" : "ECHEC");
	return ok ? 0 : 1;
}
