// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_logger_asynchrone.cpp
// =============================================================================
// Description :
//   NkAsyncLogger : l'appelant ne bloque pas pendant qu'un sink lent écrit, chaque politique de débordement fait ce
//   qu'elle dit, l'ordre des messages est conservé, y compris avec plusieurs fils producteurs. Un sink « à porte »
//   reste bloqué dans Log() tant que la porte est fermée : aucune mesure de durée, l'essai est déterministe.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKCore/NkAtomic.h"
#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkAsyncSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
// (27/12/2026) NKTime n'est pas une dépendance de NKLogger_Tests, et ne peut pas l'être : NKTime dépend de NKLogger.
// La cible ne construisait pas (« 'NKTime/NkChrono.h' file not found »). L'attente passe par NKThreading, déjà là.
// Avant : #include "NKTime/NkChrono.h" et NkChrono::Sleep(static_cast<int64>(n)) aux cinq endroits.

using namespace nkentseu;

namespace {

	// Endort le fil courant au moins `millisecondes` : une condition que personne ne réveille rend la main à l'échéance
	// ; la boucle couvre les réveils intempestifs. Sous Windows, la résolution est celle de GetTickCount64 (environ 15
	// ms), comme NkChrono::Sleep sans BeginPreciseTiming.
	void AttendreMs(nk_uint64 millisecondes) {
		threading::NkMutex mutex;
		threading::NkConditionVariable reveil;
		threading::NkScopedLockMutex lock(mutex);
		const nk_uint64 echeance = threading::NkConditionVariable::GetMonotonicTimeMs() + millisecondes;
		while (threading::NkConditionVariable::GetMonotonicTimeMs() < echeance) {
			(void)reveil.WaitUntil(lock, echeance);
		}
	}

	class SinkAPorte : public NkISink {
		public:
			void Log(const NkLogMessage &message) override {
				mEntre.Store(true);
				mFil = threading::NkThread::GetCurrentThreadId();
				while (!mGateOpen.Load()) {
					AttendreMs(1);
				}
				threading::NkScopedLockMutex lock(mMutex);
				mMessages.PushBack(message.message);
			}

			void Flush() override {
			}

			void SetFormatter(memory::NkUniquePtr<NkLoggerFormatter>) override {
			}

			void SetPattern(const NkString &) override {
			}

			NkLoggerFormatter *GetFormatter() const override {
				return nullptr;
			}

			NkString GetPattern() const override {
				return NkString();
			}

			void Open() {
				mGateOpen.Store(true);
			}

			bool GateOpen() const {
				return mGateOpen.Load();
			}

			bool AEntre() const {
				return mEntre.Load();
			}

			usize MessageCount() const {
				threading::NkScopedLockMutex lock(mMutex);
				return mMessages.Size();
			}

			NkString Message(usize i) const {
				threading::NkScopedLockMutex lock(mMutex);
				return mMessages[i];
			}

			nk_uint64 Fil() const {
				return static_cast<nk_uint64>(mFil);
			}

		private:
			NkAtomicBool mGateOpen;
			NkAtomicBool mEntre;
			nk_uint64 mFil = 0;
			mutable threading::NkMutex mMutex;
			NkVector<NkString> mMessages;
	};

	NkString MessageName(char prefix, int n) {
		NkString s;
		s.Append(prefix);
		s.Append(NkString::Fmtf("%03d", n).CStr());
		return s;
	}

	void WaitForEntry(const SinkAPorte &sink) {
		for (int i = 0; i < 2000 && !sink.AEntre(); ++i) {
			AttendreMs(1);
		}
	}

} // namespace

TEST_CASE(NKLoggerAsync, CallerNotBlockedWhileSlowSinkWrites) {
	NkAsyncLogger journal("asynchrone", 100, 50);
	auto sink = memory::NkMakeShared<SinkAPorte>();
	journal.AddSink(sink);
	journal.Start();
	// La porte s'ouvre toute seule dans 300 ms. Avant la correction, Info() écrivait dans le fil appelant, donc restait
	// bloqué jusqu'à l'ouverture : la porte était déjà ouverte au retour des appels.
	threading::NkThread ouvreur([&](void *) {
		AttendreMs(300);
		sink->Open();
	});
	for (int i = 0; i < 20; ++i) {
		journal.Info(MessageName('m', i).CStr());
	}
	ASSERT_FALSE(sink->GateOpen()); // les 20 appels sont revenus alors que le sink est encore bloqué
	ASSERT_TRUE(sink->MessageCount() < 20);
	journal.Flush();
	journal.Stop();
	ouvreur.Join();
	ASSERT_EQUAL(static_cast<usize>(20), sink->MessageCount());
	for (int i = 0; i < 20; ++i) {
		ASSERT_TRUE(sink->Message(static_cast<usize>(i)) == MessageName('m', i));
	}
	ASSERT_TRUE(sink->Fil() !=
				static_cast<nk_uint64>(threading::NkThread::GetCurrentThreadId())); // écrit par le fil de travail
	ASSERT_EQUAL(static_cast<usize>(0), journal.GetDroppedCount());
}

static void OverflowWithPolicy(NkAsyncOverflowPolicy politique, const int attendus[], usize expectedCount) {
	NkAsyncLogger journal("debordement", 4, 50);
	journal.SetOverflowPolicy(politique);
	auto sink = memory::NkMakeShared<SinkAPorte>();
	journal.AddSink(sink);
	journal.Start();
	journal.Info(MessageName('m', 0).CStr());
	WaitForEntry(*sink); // m0 est en cours d'écriture, bloqué dans le sink : la file est vide, capacité 4
	for (int i = 1; i <= 10; ++i) {
		journal.Info(MessageName('m', i).CStr()); // 10 messages dans une file de 4 : 6 débordent
	}
	ASSERT_EQUAL(static_cast<usize>(6), journal.GetDroppedCount());
	sink->Open();
	journal.Flush();
	journal.Stop();
	ASSERT_EQUAL(expectedCount, sink->MessageCount());
	for (usize i = 0; i < expectedCount; ++i) {
		ASSERT_TRUE(sink->Message(i) == MessageName('m', attendus[i]));
	}
}

TEST_CASE(NKLoggerAsync, DropNewestKeepsOldest) {
	const int attendus[] = {0, 1, 2, 3, 4}; // m0 en cours + m1 à m4 en file ; m5 à m10 perdus
	OverflowWithPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest, attendus, 5);
}

TEST_CASE(NKLoggerAsync, DropOldestKeepsNewest) {
	const int attendus[] = {0, 7, 8, 9, 10}; // m0 en cours + m7 à m10 en file ; m1 à m6 perdus
	OverflowWithPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest, attendus, 5);
}

TEST_CASE(NKLoggerAsync, BlockWaitsForRoomAndLosesNothing) {
	NkAsyncLogger journal("bloquant", 4, 50);
	journal.SetOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block);
	ASSERT_TRUE(journal.GetOverflowPolicy() == NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block);
	auto sink = memory::NkMakeShared<SinkAPorte>();
	journal.AddSink(sink);
	journal.Start();
	journal.Info(MessageName('m', 0).CStr());
	WaitForEntry(*sink);
	NkAtomicBool termine;
	threading::NkThread producteur([&](void *) {
		for (int i = 1; i <= 10; ++i) {
			journal.Info(MessageName('m', i).CStr()); // la file de 4 se remplit : le 5e appel doit attendre
		}
		termine.Store(true);
	});
	AttendreMs(150);
	ASSERT_FALSE(termine.Load()); // bloqué : le sink ne libère aucune place
	ASSERT_EQUAL(static_cast<usize>(0), journal.GetDroppedCount());
	sink->Open();
	producteur.Join();
	journal.Flush();
	journal.Stop();
	ASSERT_TRUE(termine.Load());
	ASSERT_EQUAL(static_cast<usize>(11), sink->MessageCount());
	for (int i = 0; i <= 10; ++i) {
		ASSERT_TRUE(sink->Message(static_cast<usize>(i)) == MessageName('m', i)); // aucun message perdu, ordre conservé
	}
	ASSERT_EQUAL(static_cast<usize>(0), journal.GetDroppedCount());
}

TEST_CASE(NKLoggerAsync, TwoProducersKeepPerThreadOrder) {
	NkAsyncLogger journal("producteurs", 1000, 50);
	auto sink = memory::NkMakeShared<SinkAPorte>();
	sink->Open();
	journal.AddSink(sink);
	journal.Start();
	threading::NkThread a([&](void *) {
		for (int i = 0; i < 50; ++i) {
			journal.Info(MessageName('A', i).CStr());
		}
	});
	threading::NkThread b([&](void *) {
		for (int i = 0; i < 50; ++i) {
			journal.Info(MessageName('B', i).CStr());
		}
	});
	a.Join();
	b.Join();
	journal.Flush();
	journal.Stop();
	ASSERT_EQUAL(static_cast<usize>(100), sink->MessageCount());
	int suivantA = 0;
	int suivantB = 0;
	bool ordreOk = true;
	for (usize i = 0; i < sink->MessageCount(); ++i) {
		const NkString m = sink->Message(i);
		if (m[0] == 'A') {
			ordreOk = ordreOk && m == MessageName('A', suivantA++);
		} else {
			ordreOk = ordreOk && m == MessageName('B', suivantB++);
		}
	}
	ASSERT_TRUE(ordreOk);
	ASSERT_EQUAL(50, suivantA);
	ASSERT_EQUAL(50, suivantB);
}

// Le motif du logger doit atteindre les sinks aussi par le chemin asynchrone (sauf pour un sink à motif propre).
TEST_CASE(NKLoggerAsync, LoggerPatternReachesSinks) {
	NkAsyncLogger journal("motif", 100, 50);
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	auto propre = memory::NkMakeShared<NkConsoleSink>();
	propre->SetColorEnabled(false);
	propre->SetPattern("PROPRE: %v");
	journal.AddSink(console);
	journal.AddSink(propre);
	journal.SetPattern("[%L] %v");
	journal.Start();
	journal.Info("x");
	journal.Flush();
	journal.Stop();
	ASSERT_TRUE(console->GetPattern() == "[%L] %v");
	ASSERT_TRUE(propre->GetPattern() == "PROPRE: %v");
}
