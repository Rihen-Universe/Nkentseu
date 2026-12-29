// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// banc_recursive_mutex.cpp
// =============================================================================
// Description :
//   NkRecursiveMutex est-il VRAIMENT récursif hors de Windows ? (09/12/2026)
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
//
// Le défaut : NkMutex.cpp choisissait le type par `#if defined(PTHREAD_MUTEX_RECURSIVE)`. glibc (et bionic) déclarent
// PTHREAD_MUTEX_RECURSIVE dans un enum, pas en macro : le test était faux et le mutex « récursif » retombait sur
// PTHREAD_MUTEX_NORMAL. Le 09/12, NKFont prend son verrou (NkFontLock) dans NkFontAtlas::Build PUIS dans le
// rastériseur, sur le même fil : NKCode 1.7.3 se figeait sous Linux à « Fenêtre et rendu… » (le fil principal attendait
// un verrou qu'il tenait lui-même ; __owner = lui, __kind = NORMAL, lus dans la mémoire du processus figé).
//
// Critères (un fil = un pthread nu : le banc ne dépend que de NkMutex.cpp) :
//   (m1) un fil reprend le verrou qu'il tient (Lock puis Lock) sans se figer (délai : 2 s) ;
//   (m2) le même fil réussit TryLock sur le verrou qu'il tient ;
//   (m3) l'exclusion tient : tant que le premier fil le tient (deux fois), un AUTRE fil échoue à TryLock ;
//   (m4) après autant d'Unlock que de prises, l'autre fil le prend.
// Codes : 0 vert, 1 rouge. Lancé par banc_recursive_mutex.sh (compilation g++ du vrai NkMutex.cpp).
// =============================================================================
#include "NKThreading/NkMutex.h"

#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

using nkentseu::threading::NkRecursiveMutex;

namespace {
	NkRecursiveMutex gMutex;
	volatile int gResumeDone = 0; // (m1) le fil a repris le verrou qu'il tenait
	volatile int gTrySameThread = 0;
	volatile int gTryOther = -1; // (m3) TryLock d'un autre fil pendant la double prise : 1 pris, 0 refusé
	volatile int gTryAfter = -1; // (m4) TryLock de l'autre fil après les Unlock
	volatile int gStep = 0;		 // 1 : le premier fil tient le verrou deux fois ; 2 : il a tout rendu

	void SleepMs(int ms) {
		timespec t;
		t.tv_sec = ms / 1000;
		t.tv_nsec = (ms % 1000) * 1000000L;
		nanosleep(&t, nullptr);
	}

	void *FirstThread(void *) {
		gMutex.Lock();
		gMutex.Lock(); // le geste de NKFont : Build tient le verrou et le rastériseur le reprend
		gResumeDone = 1;
		gTrySameThread = gMutex.TryLock() ? 1 : 0;
		gStep = 1;
		while (gTryOther < 0)
			SleepMs(5);
		if (gTrySameThread)
			gMutex.Unlock();
		gMutex.Unlock();
		gMutex.Unlock();
		gStep = 2;
		return nullptr;
	}

	void *OtherThread(void *) {
		while (gStep < 1)
			SleepMs(5);
		const bool taken = gMutex.TryLock();
		if (taken)
			gMutex.Unlock();
		gTryOther = taken ? 1 : 0;
		while (gStep < 2)
			SleepMs(5);
		const bool after = gMutex.TryLock();
		if (after)
			gMutex.Unlock();
		gTryAfter = after ? 1 : 0;
		return nullptr;
	}

	int gFailed = 0;

	void Report(bool ok, const char *text) {
		printf("[banc-mutex] %-100s %s\n", text, ok ? "OK" : "ECHEC");
		if (!ok)
			gFailed = 1;
	}
} // namespace

int main() {
	pthread_t a, b;
	pthread_create(&a, nullptr, FirstThread, nullptr);
	for (int i = 0; i < 400 && !gResumeDone; ++i)
		SleepMs(5);
	Report(gResumeDone == 1, "(m1) un fil reprend le verrou qu'il tient (Lock puis Lock) sans se figer (2 s au plus)");
	if (!gResumeDone) {
		// Le fil est fige pour toujours : le dire et sortir sans l'attendre.
		Report(false, "(m2) le meme fil reussit TryLock sur le verrou qu'il tient (non mesure : fil fige)");
		Report(false, "(m3) un autre fil echoue a TryLock pendant la double prise (non mesure : fil fige)");
		Report(false, "(m4) apres les Unlock, l'autre fil le prend (non mesure : fil fige)");
		printf("[banc-mutex] VERDICT : ROUGE\n");
		fflush(stdout);
		_exit(1);
	}
	pthread_create(&b, nullptr, OtherThread, nullptr);
	pthread_join(a, nullptr);
	pthread_join(b, nullptr);
	Report(gTrySameThread == 1, "(m2) le meme fil reussit TryLock sur le verrou qu'il tient");
	Report(gTryOther == 0, "(m3) l'exclusion tient : un AUTRE fil echoue a TryLock pendant la double prise");
	Report(gTryAfter == 1, "(m4) apres autant d'Unlock que de prises, l'autre fil le prend");
	printf("[banc-mutex] VERDICT : %s\n", gFailed ? "ROUGE" : "VERT");
	return gFailed;
}
