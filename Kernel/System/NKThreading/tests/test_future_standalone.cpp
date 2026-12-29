// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_future_standalone.cpp
// =============================================================================
// Description :
//   Preuve que NkFuture.h compile seul, et essais de NkFuture / NkPromise sur un seul fil.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
//
// NkFuture.h doit compiler SEUL : cette unite de traduction n'inclut que lui
// (et le cadre de test). Retour de deux apprenants (kit Canvas du 13/10/2026) :
// l'en-tete ne compilait pas. Personne dans le depot ne l'incluait, donc aucune
// construction ne le voyait.
//
// Defauts constates en lisant l'en-tete (21/10) :
//   - « NkScopedLock lock(...) » : NkScopedLock est un modele (NkScopedLock.h,
//     non inclus) et NkConditionVariable n'accepte que NkScopedLockMutex ;
//   - l'appel de memory:: « MakeShared » suivi de « Ptr » n'existe pas : seul
//     memory::NkMakeShared existe (NKMemory/NkSharedPtr.h) ;
//   - NkPromise<void> n'existait pas : le modele general declarait
//     SetValue(const void &), ce qui ne compile pas ; l'exemple de l'en-tete
//     appelle pourtant promise.SetValue() ;
//   - le « #endif » de la garde d'inclusion fermait AVANT les implementations ;
//   - mReady et mException n'avaient pas de valeur initiale ecrite.
//
// PRE-ENREGISTREMENT :
//   (f1) futur vide : IsReady() faux, WaitFor(1) faux, sans bloquer
//   (f2) promesse<int> : pas prete, WaitFor(5) expire (faux), SetValue(42),
//        prete, Get() == 42, WaitFor(0) vrai ; un second SetValue est ignore
//   (f3) SetValue(T&&) : la valeur deplacee arrive
//   (f4) promesse<void> : SetValue() sans argument, le futur devient pret
//   (f5) SetException : le futur devient pret
//   (f6) copie d'un futur : les deux voient le meme etat
// Contre-epreuve : remettre l'ancien appel (ou « NkScopedLock lock ») dans
// l'en-tete fait echouer la COMPILATION de ce fichier.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKThreading/NkFuture.h"

using namespace nkentseu;
using namespace nkentseu::threading;

TEST_CASE(NKThreadingFutureStandalone, F1_EmptyFuture) {
	NkFuture<int> empty;
	ASSERT_FALSE(empty.IsReady());
	ASSERT_FALSE(empty.WaitFor(1));
	NkFuture<void> emptyV;
	ASSERT_FALSE(emptyV.IsReady());
	ASSERT_FALSE(emptyV.WaitFor(1));
}

TEST_CASE(NKThreadingFutureStandalone, F2_IntPromise) {
	NkPromise<int> promise;
	NkFuture<int> future = promise.GetFuture();
	ASSERT_FALSE(future.IsReady());
	ASSERT_FALSE(future.WaitFor(5));
	promise.SetValue(42);
	ASSERT_TRUE(future.IsReady());
	ASSERT_EQUAL(42, future.Get());
	ASSERT_TRUE(future.WaitFor(0));
	const int other = 7;
	promise.SetValue(other); // deja satisfaite : ignore
	ASSERT_EQUAL(42, future.Get());
}

TEST_CASE(NKThreadingFutureStandalone, F3_MovedValue) {
	NkPromise<int> promise;
	NkFuture<int> future = promise.GetFuture();
	int v = 1234;
	promise.SetValue(static_cast<int &&>(v));
	future.Wait();
	ASSERT_EQUAL(1234, future.Get());
}

TEST_CASE(NKThreadingFutureStandalone, F4_VoidPromise) {
	NkPromise<void> promise;
	NkFuture<void> future = promise.GetFuture();
	ASSERT_FALSE(future.IsReady());
	ASSERT_FALSE(future.WaitFor(5));
	promise.SetValue();
	ASSERT_TRUE(future.IsReady());
	future.Wait();
	ASSERT_TRUE(future.WaitFor(0));
}

TEST_CASE(NKThreadingFutureStandalone, F5_Exception) {
	static int witness = 0;
	NkPromise<int> promise;
	NkFuture<int> future = promise.GetFuture();
	promise.SetException(&witness);
	ASSERT_TRUE(future.IsReady());

	NkPromise<void> promiseV;
	NkFuture<void> futureV = promiseV.GetFuture();
	promiseV.SetException(&witness);
	ASSERT_TRUE(futureV.IsReady());
}

TEST_CASE(NKThreadingFutureStandalone, F6_CopySharesState) {
	NkPromise<int> promise;
	NkFuture<int> a = promise.GetFuture();
	NkFuture<int> b = a;
	ASSERT_FALSE(b.IsReady());
	promise.SetValue(5);
	ASSERT_TRUE(a.IsReady());
	ASSERT_TRUE(b.IsReady());
	ASSERT_EQUAL(5, b.Get());
}
