// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// banc_mutex_recursif.cpp — NkRecursiveMutex est-il VRAIMENT récursif hors de Windows ? (09/12/2026, nkcode-173-diag)
//
// Le défaut : NkMutex.cpp choisissait le type par `#if defined(PTHREAD_MUTEX_RECURSIVE)`. glibc (et bionic) déclarent
// PTHREAD_MUTEX_RECURSIVE dans un enum, pas en macro : le test était faux et le mutex « récursif » retombait sur
// PTHREAD_MUTEX_NORMAL. Le 09/12, NKFont prend son verrou (NkFontVerrou) dans NkFontAtlas::Build PUIS dans le
// rastériseur, sur le même fil : NKCode 1.7.3 se figeait sous Linux à « Fenêtre et rendu… » (le fil principal attendait
// un verrou qu'il tenait lui-même ; __owner = lui, __kind = NORMAL, lus dans la mémoire du processus figé).
//
// Critères (un fil = un pthread nu : le banc ne dépend que de NkMutex.cpp) :
//   (m1) un fil reprend le verrou qu'il tient (Lock puis Lock) sans se figer (délai : 2 s) ;
//   (m2) le même fil réussit TryLock sur le verrou qu'il tient ;
//   (m3) l'exclusion tient : tant que le premier fil le tient (deux fois), un AUTRE fil échoue à TryLock ;
//   (m4) après autant d'Unlock que de prises, l'autre fil le prend.
// Codes : 0 vert, 1 rouge. Lancé par banc_mutex_recursif.sh (compilation g++ du vrai NkMutex.cpp).
// =============================================================================
#include "NKThreading/NkMutex.h"

#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

using nkentseu::threading::NkRecursiveMutex;

namespace {
	NkRecursiveMutex gVerrou;
	volatile int gReprisFait = 0; // (m1) le fil a repris le verrou qu'il tenait
	volatile int gEssaiMemeFil = 0;
	volatile int gEssaiAutre = -1; // (m3) TryLock d'un autre fil pendant la double prise : 1 pris, 0 refusé
	volatile int gEssaiApres = -1; // (m4) TryLock de l'autre fil après les Unlock
	volatile int gEtape = 0;	   // 1 : le premier fil tient le verrou deux fois ; 2 : il a tout rendu

	void Dormir(int ms) {
		timespec t;
		t.tv_sec = ms / 1000;
		t.tv_nsec = (ms % 1000) * 1000000L;
		nanosleep(&t, nullptr);
	}

	void *Premier(void *) {
		gVerrou.Lock();
		gVerrou.Lock(); // le geste de NKFont : Build tient le verrou et le rastériseur le reprend
		gReprisFait = 1;
		gEssaiMemeFil = gVerrou.TryLock() ? 1 : 0;
		gEtape = 1;
		while (gEssaiAutre < 0)
			Dormir(5);
		if (gEssaiMemeFil)
			gVerrou.Unlock();
		gVerrou.Unlock();
		gVerrou.Unlock();
		gEtape = 2;
		return nullptr;
	}

	void *Autre(void *) {
		while (gEtape < 1)
			Dormir(5);
		const bool pris = gVerrou.TryLock();
		if (pris)
			gVerrou.Unlock();
		gEssaiAutre = pris ? 1 : 0;
		while (gEtape < 2)
			Dormir(5);
		const bool apres = gVerrou.TryLock();
		if (apres)
			gVerrou.Unlock();
		gEssaiApres = apres ? 1 : 0;
		return nullptr;
	}

	int gRouge = 0;
	void Dire(bool ok, const char *texte) {
		printf("[banc-mutex] %-100s %s\n", texte, ok ? "OK" : "ECHEC");
		if (!ok)
			gRouge = 1;
	}
} // namespace

int main() {
	pthread_t a, b;
	pthread_create(&a, nullptr, Premier, nullptr);
	for (int i = 0; i < 400 && !gReprisFait; ++i)
		Dormir(5);
	Dire(gReprisFait == 1, "(m1) un fil reprend le verrou qu'il tient (Lock puis Lock) sans se figer (2 s au plus)");
	if (!gReprisFait) {
		// Le fil est fige pour toujours : le dire et sortir sans l'attendre.
		Dire(false, "(m2) le meme fil reussit TryLock sur le verrou qu'il tient (non mesure : fil fige)");
		Dire(false, "(m3) un autre fil echoue a TryLock pendant la double prise (non mesure : fil fige)");
		Dire(false, "(m4) apres les Unlock, l'autre fil le prend (non mesure : fil fige)");
		printf("[banc-mutex] VERDICT : ROUGE\n");
		fflush(stdout);
		_exit(1);
	}
	pthread_create(&b, nullptr, Autre, nullptr);
	pthread_join(a, nullptr);
	pthread_join(b, nullptr);
	Dire(gEssaiMemeFil == 1, "(m2) le meme fil reussit TryLock sur le verrou qu'il tient");
	Dire(gEssaiAutre == 0, "(m3) l'exclusion tient : un AUTRE fil echoue a TryLock pendant la double prise");
	Dire(gEssaiApres == 1, "(m4) apres autant d'Unlock que de prises, l'autre fil le prend");
	printf("[banc-mutex] VERDICT : %s\n", gRouge ? "ROUGE" : "VERT");
	return gRouge;
}
