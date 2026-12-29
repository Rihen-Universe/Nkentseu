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
		: NkLogger(name), m_MaxQueueSize(queueSize), m_FlushInterval(flushInterval),
		  m_OverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest), m_Running(false),
		  m_StopRequested(false) {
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
		if (m_Running.Load()) {
			// Le worker tourne : on attend qu'il ait tout écrit (file vide ET aucun message en cours), au lieu de vider
			// la file ici, ce qui ferait écrire deux fils en même temps et mélangerait l'ordre des messages.
			threading::NkScopedLockMutex lock(m_QueueMutex);
			while ((!m_MessageQueue.Empty() || m_InFlight) && m_Running.Load()) {
				(void)m_SpaceOrIdle.WaitFor(lock, 10);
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
		if (m_Running.Load())
			return;

		m_Running.Store(true);
		m_StopRequested.Store(false);

		// WorkerThreadEntry est une fonction libre/statique : void(*)(void*)
		// NkFunction<void(void*)> accepte directement un pointeur de fonction
		// Le fil de travail reçoit this : l'ancienne liaison n'en passait aucun et le worker ne faisait rien
		threading::NkThread worker([this](void *) { // le corps du fil de travail
			WorkerThread();
		});
		m_WorkerThread = traits::NkMove(worker);

		// Start est void — on teste le succès via Joinable()
		if (!m_WorkerThread.Joinable()) {
			m_Running.Store(false);
			m_StopRequested.Store(true);
		}
	}

	/**
	 * @brief Arrête le thread de traitement
	 */
	void NkAsyncLogger::Stop() {
		if (!m_Running.Load())
			return;

		m_StopRequested.Store(true);
		m_Condition.NotifyOne();
		m_SpaceOrIdle.NotifyAll();

		if (m_WorkerThread.Joinable()) {
			m_WorkerThread.Join();
		}

		m_Running.Store(false);
		FlushQueue();
	}

	/**
	 * @brief Vérifie si le logger est en cours d'exécution
	 */
	bool NkAsyncLogger::IsRunning() const {
		return m_Running.Load();
	}

	/**
	 * @brief Obtient la taille actuelle de la file
	 */
	usize NkAsyncLogger::GetQueueSize() const {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		return m_MessageQueue.Size();
	}

	/**
	 * @brief Définit la taille maximum de la file
	 */
	void NkAsyncLogger::SetMaxQueueSize(usize size) {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		m_MaxQueueSize = size;
	}

	/**
	 * @brief Obtient la taille maximum de la file
	 */
	usize NkAsyncLogger::GetMaxQueueSize() const {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		return m_MaxQueueSize;
	}

	/**
	 * @brief Définit l'intervalle de flush
	 */
	void NkAsyncLogger::SetFlushInterval(uint32 ms) {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		m_FlushInterval = ms;
	}

	/**
	 * @brief Obtient l'intervalle de flush
	 */
	uint32 NkAsyncLogger::GetFlushInterval() const {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		return m_FlushInterval;
	}

	/**
	 * @brief Fonction du thread de traitement
	 */
	void NkAsyncLogger::WorkerThread() {
		while (!m_StopRequested.Load()) {
			NkLogMessage msg;
			bool hasMessage = false;
			{
				threading::NkScopedLockMutex lock(m_QueueMutex);
				while (m_MessageQueue.Empty() && !m_StopRequested.Load()) {
					if (m_FlushInterval == 0) {
						m_Condition.Wait(lock);
					} else {
						(void)m_Condition.WaitFor(lock, m_FlushInterval);
					}
					if (m_MessageQueue.Empty()) {
						break;
					}
				}
				if (!m_MessageQueue.Empty()) {
					msg = m_MessageQueue.Front();
					m_MessageQueue.Pop();
					m_InFlight = true;
					hasMessage = true;
					m_SpaceOrIdle.NotifyAll(); // une place est libre : un producteur bloqué peut reprendre
				}
			}
			if (hasMessage) {
				ProcessMessage(msg); // hors verrou de file : un sink lent ne bloque pas les producteurs
				threading::NkScopedLockMutex lock(m_QueueMutex);
				m_InFlight = false;
				m_SpaceOrIdle.NotifyAll(); // Flush() attend « file vide et rien en cours »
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
		threading::NkScopedLockMutex lock(m_QueueMutex);
		while (m_MessageQueue.Size() >= m_MaxQueueSize) {
			switch (m_OverflowPolicy) {
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest:
					++m_Dropped; // le message qui arrive est perdu, la file ne change pas
					return false;
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest:
					m_MessageQueue.Pop(); // le plus ancien message en attente est perdu
					++m_Dropped;
					break;
				case NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block:
					// Attend qu'une place se libère. Si le worker s'arrête, on ne bloque plus : l'appelant écrit
					// lui-même.
					if (m_StopRequested.Load() || !m_Running.Load()) {
						return false;
					}
					(void)m_SpaceOrIdle.WaitFor(lock, 10);
					break;
			}
		}
		m_MessageQueue.Push(message);
		m_Condition.NotifyOne();
		return true;
	}

	void NkAsyncLogger::EmitMessage(const NkLogMessage &message) {
		if (!m_Running.Load() || m_StopRequested.Load()) {
			NkLogger::EmitMessage(message); // pas de worker : écriture synchrone, aucun message perdu
			return;
		}
		if (!Enqueue(message)) {
			// Perdu par la politique (Drop_Newest) : rien à faire. Perdu faute de worker pendant l'attente (Block) : on
			// écrit.
			if (m_OverflowPolicy == NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block) {
				NkLogger::EmitMessage(message);
			}
		}
	}

	void NkAsyncLogger::SetOverflowPolicy(NkAsyncOverflowPolicy policy) {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		m_OverflowPolicy = policy;
		m_SpaceOrIdle.NotifyAll();
	}

	NkAsyncOverflowPolicy NkAsyncLogger::GetOverflowPolicy() const {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		return m_OverflowPolicy;
	}

	usize NkAsyncLogger::GetDroppedCount() const {
		threading::NkScopedLockMutex lock(m_QueueMutex);
		return m_Dropped;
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
			threading::NkScopedLockMutex lock(m_Mutex);
			sinks = m_Sinks;
			if (m_Formatter) {
				loggerPattern = m_Formatter->GetPattern();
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
				threading::NkScopedLockMutex lock(m_QueueMutex);
				if (!m_MessageQueue.Empty()) {
					msg = m_MessageQueue.Front();
					m_MessageQueue.Pop();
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
