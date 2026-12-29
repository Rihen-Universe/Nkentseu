// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkAsyncSink.cpp
// =============================================================================
// Description :
//   Implémentation du logger asynchrone avec file d'attente.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKLogger/Sinks/NkAsyncSink.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"

#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Functional/NkBind.h"

#include <cstdarg>

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	/**
	 * @brief Constructeur avec configuration
	 */
	NkAsyncLogger::NkAsyncLogger(const NkString &name, usize queueSize, uint32 flushInterval)
		: NkLogger(name), mMaxQueueSize(queueSize), mFlushInterval(flushInterval),
		  mOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest), mRunning(false),
		  mStopRequested(false) {
	}

	/**
	 * @brief Destructeur
	 */
	NkAsyncLogger::~NkAsyncLogger() {
		Stop();
	}

	/**
	 * @brief Force le flush des messages en attente
	 */
	void NkAsyncLogger::Flush() {
		if (mRunning.Load()) {
			// Le worker tourne : on attend qu'il ait tout écrit (file vide ET aucun message en cours), au lieu de vider
			// la file ici, ce qui ferait écrire deux fils en même temps et mélangerait l'ordre des messages.
			threading::NkScopedLockMutex lock(mQueueMutex);
			while ((!mMessageQueue.Empty() || mInFlight) && mRunning.Load()) {
				(void)mSpaceOrIdle.WaitFor(lock, 10);
			}
		} else {
			FlushQueue();
		}
		NkLogger::Flush();
	}

	/**
	 * @brief Démarre le thread de traitement
	 */
	void NkAsyncLogger::Start() {
		if (mRunning.Load())
			return;

		mRunning.Store(true);
		mStopRequested.Store(false);

		// WorkerThreadEntry est une fonction libre/statique : void(*)(void*)
		// NkFunction<void(void*)> accepte directement un pointeur de fonction
		// Le fil de travail reçoit this : l'ancienne liaison n'en passait aucun et le worker ne faisait rien
		threading::NkThread worker([this](void *) { // le corps du fil de travail
			WorkerThread();
		});
		mWorkerThread = traits::NkMove(worker);

		// Start est void — on teste le succès via Joinable()
		if (!mWorkerThread.Joinable()) {
			mRunning.Store(false);
			mStopRequested.Store(true);
		}
	}

	/**
	 * @brief Arrête le thread de traitement
	 */
	void NkAsyncLogger::Stop() {
		if (!mRunning.Load())
			return;

		mStopRequested.Store(true);
		mCondition.NotifyOne();
		mSpaceOrIdle.NotifyAll();

		if (mWorkerThread.Joinable()) {
			mWorkerThread.Join();
		}

		mRunning.Store(false);
		FlushQueue();
	}

	/**
	 * @brief Vérifie si le logger est en cours d'exécution
	 */
	bool NkAsyncLogger::IsRunning() const {
		return mRunning.Load();
	}

	/**
	 * @brief Obtient la taille actuelle de la file
	 */
	usize NkAsyncLogger::GetQueueSize() const {
		threading::NkScopedLockMutex lock(mQueueMutex);
		return mMessageQueue.Size();
	}

	/**
	 * @brief Définit la taille maximum de la file
	 */
	void NkAsyncLogger::SetMaxQueueSize(usize size) {
		threading::NkScopedLockMutex lock(mQueueMutex);
		mMaxQueueSize = size;
	}

	/**
	 * @brief Obtient la taille maximum de la file
	 */
	usize NkAsyncLogger::GetMaxQueueSize() const {
		threading::NkScopedLockMutex lock(mQueueMutex);
		return mMaxQueueSize;
	}

	/**
	 * @brief Définit l'intervalle de flush
	 */
	void NkAsyncLogger::SetFlushInterval(uint32 ms) {
		threading::NkScopedLockMutex lock(mQueueMutex);
		mFlushInterval = ms;
	}

	/**
	 * @brief Obtient l'intervalle de flush
	 */
	uint32 NkAsyncLogger::GetFlushInterval() const {
		threading::NkScopedLockMutex lock(mQueueMutex);
		return mFlushInterval;
	}

	/**
	 * @brief Fonction du thread de traitement
	 */
	void NkAsyncLogger::WorkerThread() {
		while (!mStopRequested.Load()) {
			NkLogMessage msg;
			bool hasMessage = false;
			{
				threading::NkScopedLockMutex lock(mQueueMutex);
				while (mMessageQueue.Empty() && !mStopRequested.Load()) {
					if (mFlushInterval == 0) {
						mCondition.Wait(lock);
					} else {
						(void)mCondition.WaitFor(lock, mFlushInterval);
					}
					if (mMessageQueue.Empty()) {
						break;
					}
				}
				if (!mMessageQueue.Empty()) {
					msg = mMessageQueue.Front();
					mMessageQueue.Pop();
					mInFlight = true;
					hasMessage = true;
					mSpaceOrIdle.NotifyAll(); // une place est libre : un producteur bloqué peut reprendre
				}
			}
			if (hasMessage) {
				ProcessMessage(msg); // hors verrou de file : un sink lent ne bloque pas les producteurs
				threading::NkScopedLockMutex lock(mQueueMutex);
				mInFlight = false;
				mSpaceOrIdle.NotifyAll(); // Flush() attend « file vide et rien en cours »
			}
		}
	}

	void NkAsyncLogger::WorkerThreadEntry(void *userData) {
		NkAsyncLogger *self = static_cast<NkAsyncLogger *>(userData);
		if (self != nullptr) {
			self->WorkerThread();
		}
	}

	/**
	 * @brief Ajoute un message à la file
	 */
	bool NkAsyncLogger::Enqueue(const NkLogMessage &message) {
		threading::NkScopedLockMutex lock(mQueueMutex);
		while (mMessageQueue.Size() >= mMaxQueueSize) {
			switch (mOverflowPolicy) {
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest:
					++mDropped; // le message qui arrive est perdu, la file ne change pas
					return false;
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest:
					mMessageQueue.Pop(); // le plus ancien message en attente est perdu
					++mDropped;
					break;
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block:
					// Attend qu'une place se libère. Si le worker s'arrête, on ne bloque plus : l'appelant écrit
					// lui-même.
					if (mStopRequested.Load() || !mRunning.Load()) {
						return false;
					}
					(void)mSpaceOrIdle.WaitFor(lock, 10);
					break;
			}
		}
		mMessageQueue.Push(message);
		mCondition.NotifyOne();
		return true;
	}

	void NkAsyncLogger::EmitMessage(const NkLogMessage &message) {
		if (!mRunning.Load() || mStopRequested.Load()) {
			NkLogger::EmitMessage(message); // pas de worker : écriture synchrone, aucun message perdu
			return;
		}
		if (!Enqueue(message)) {
			// Perdu par la politique (Drop_Newest) : rien à faire. Perdu faute de worker pendant l'attente (Block) : on
			// écrit.
			if (mOverflowPolicy == NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block) {
				NkLogger::EmitMessage(message);
			}
		}
	}

	void NkAsyncLogger::SetOverflowPolicy(NkAsyncOverflowPolicy policy) {
		threading::NkScopedLockMutex lock(mQueueMutex);
		mOverflowPolicy = policy;
		mSpaceOrIdle.NotifyAll();
	}

	NkAsyncOverflowPolicy NkAsyncLogger::GetOverflowPolicy() const {
		threading::NkScopedLockMutex lock(mQueueMutex);
		return mOverflowPolicy;
	}

	usize NkAsyncLogger::GetDroppedCount() const {
		threading::NkScopedLockMutex lock(mQueueMutex);
		return mDropped;
	}

	/**
	 * @brief Traite un message de la file
	 */
	void NkAsyncLogger::ProcessMessage(const NkLogMessage &message) {
		// Copie de la liste des sinks sous verrou, écriture HORS verrou : un sink lent ne doit pas tenir le verrou du
		// logger, sinon les appelants (qui le prennent brièvement dans LogInternal) resteraient bloqués derrière lui.
		NkVector<memory::NkSharedPtr<NkISink>> sinks;
		NkString loggerPattern;
		bool hasPattern = false;
		{
			threading::NkScopedLockMutex lock(mMutex);
			sinks = mSinks;
			if (mFormatter) {
				loggerPattern = mFormatter->GetPattern();
				hasPattern = true;
			}
		}

		for (auto &sink : sinks) {
			if (sink) {
				// Même règle que NkLogger::EmitMessage : le motif du logger gagne sauf si le sink a son propre motif
				if (hasPattern && !sink->HasOwnPattern()) {
					NkLoggerFormatter *sinkFormatter = sink->GetFormatter();
					if (sinkFormatter && sinkFormatter->GetPattern() != loggerPattern) {
						sinkFormatter->SetPattern(loggerPattern);
					}
				}
				sink->Log(message);
			}
		}
	}

	/**
	 * @brief Vide toute la file d'attente
	 */
	void NkAsyncLogger::FlushQueue() {
		for (;;) {
			NkLogMessage msg;
			bool hasMessage = false;

			{
				threading::NkScopedLockMutex lock(mQueueMutex);
				if (!mMessageQueue.Empty()) {
					msg = mMessageQueue.Front();
					mMessageQueue.Pop();
					hasMessage = true;
				}
			}

			if (!hasMessage) {
				break;
			}

			ProcessMessage(msg);
		}
	}

} // namespace nkentseu
