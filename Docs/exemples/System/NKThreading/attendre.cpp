/**
 * @file attendre.cpp
 * @brief Exemple de la documentation (NKThreading) : faire attendre un fil jusqu'à un signal, avec NkConditionVariable,
 *        NkEvent, NkLatch, NkBarrier et NkSemaphore.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à attendre.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkEvent.h"
#include "NKThreading/Synchronization/NkLatch.h"
#include "NKThreading/Synchronization/NkBarrier.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::threading;

int main() {
	// [extrait:condition]
	// Un fil attend qu'une donnée soit prête. Le mutex protège la donnée, la condition réveille l'attendeur.
	NkMutex mutex;
	NkConditionVariable condition;
	nk_bool prete = false;
	nk_int32 donnee = 0;

	NkThread attendeur([&](void *) {
		NkScopedLockMutex garde(mutex);
		condition.WaitUntil(garde, [&]() { return prete; }); // rendort le fil tant que prete est faux
		NkPrintln("l'attendeur lit la donnée : {}", donnee);
	});

	{
		NkScopedLockMutex garde(mutex);
		donnee = 123;
		prete = true;
	}
	condition.NotifyOne(); // réveille un fil qui attend
	attendeur.Join();
	// [/extrait]

	// [extrait:evenement]
	// Un NkEvent est un drapeau qu'on peut attendre. Par défaut, il se remet à zéro tout seul après un Wait.
	NkEvent evenement;
	NkPrintln("avant Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
	NkPrintln("Wait(10) sans signal : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
	evenement.Set();
	NkPrintln("après Set, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
	NkPrintln("Wait(10) après Set : {}", evenement.Wait(10) ? "signalé" : "délai dépassé");
	NkPrintln("après ce Wait, signalé : {}", evenement.IsSignaled() ? "oui" : "non");
	// [/extrait]

	// [extrait:loquet]
	// Un NkLatch attend que N fils aient fini leur part. Le compteur ne remonte jamais.
	NkLatch loquet(3);
	nk_int32 parts[3] = {0, 0, 0};
	NkThread travailleurs[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		travailleurs[i].Start([&loquet, &parts, i](void *) {
			parts[i] = (i + 1) * 10;
			loquet.CountDown();
		});
	}
	(void)loquet.Wait(); // rend vrai quand le compteur est à zéro
	NkPrintln("loquet prêt : {}, somme des parts : {}", loquet.IsReady() ? "oui" : "non", parts[0] + parts[1] + parts[2]);
	for (nk_int32 i = 0; i < 3; ++i) {
		travailleurs[i].Join();
	}
	// [/extrait]

	// [extrait:barriere]
	// Une NkBarrier fait attendre tous les fils au même endroit. Wait rend vrai pour UN seul fil par phase.
	NkBarrier barriere(3);
	nk_int32 phase1[3] = {0, 0, 0};
	nk_int32 sommesVues[3] = {0, 0, 0};
	nk_int32 chefs[3] = {0, 0, 0};
	NkThread equipe[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		equipe[i].Start([&barriere, &phase1, &sommesVues, &chefs, i](void *) {
			phase1[i] = i + 1;               // phase 1 : chacun écrit sa valeur
			chefs[i] = barriere.Wait() ? 1 : 0; // tous attendent ici
			sommesVues[i] = phase1[0] + phase1[1] + phase1[2]; // phase 2 : tout le monde voit les trois valeurs
		});
	}
	for (nk_int32 i = 0; i < 3; ++i) {
		equipe[i].Join();
	}
	NkPrintln("sommes vues : {} {} {}", sommesVues[0], sommesVues[1], sommesVues[2]);
	NkPrintln("fils qui ont reçu vrai : {}", chefs[0] + chefs[1] + chefs[2]);
	// [/extrait]

	// [extrait:semaphore]
	// Un NkSemaphore compte des places libres. Ici, deux places au départ.
	NkSemaphore places(2);
	NkPrintln("première place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("deuxième place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("troisième place : {}", places.TryAcquire() ? "prise" : "aucune");
	NkPrintln("TryAcquireFor(10) sans place : {}", places.TryAcquireFor(10) ? "prise" : "délai dépassé");
	(void)places.Release(); // rend une place
	NkPrintln("places libres : {}", places.GetCount());
	// [/extrait]
	return 0;
}
