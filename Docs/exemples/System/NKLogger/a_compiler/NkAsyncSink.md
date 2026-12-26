<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkAsyncSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkAsyncSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit le logger asynchrone pour haute performance.
Il combine découplage producteur/consommateur et garanties de persistance.

## Exemple 1 : Configuration basique pour application interactive

**Compilés le 25/12/2026 : `../journal_asynchrone.cpp`** (sortie vérifiée par `../journal_asynchrone.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Les `std::`, `gtest`, `chrono`, `core::Config`, `NkMemorySink` et `NkMetricsSink` des fragments n'existent pas dans Nkentseu : l'exemple utilise NkVector, NkPrintln et un sink de capture écrit pour l'occasion.
`NKLogger/NkAsyncLogger.h` n'existe pas : la classe est dans `NKLogger/Sinks/NkAsyncSink.h`.
Défaut du code CORRIGÉ le 26/12/2026 (NkAsyncLogger met maintenant les messages en file et un fil de travail les écrit ; `NkLogger` offre pour cela le point d'extension `EmitMessage`) : NkAsyncLogger n'était pas réellement asynchrone. Il dérive de NkLogger, dont Info() écrit directement dans les sinks par le fil appelant ; Enqueue() n'est appelée par personne (banc `banc_defaut_asynchrone.cpp`, code 1).
Défaut du code CORRIGÉ le 26/12/2026 (les deux sont définies, et `GetDroppedCount()` compte les messages perdus) : SetOverflowPolicy et GetOverflowPolicy étaient déclarées dans l'en-tête mais jamais définies : tout appel échoue à l'édition des liens. Les politiques de débordement sont donc inutilisables pour l'instant.
Pour tester, l'exemple appelle Flush() puis relit le sink, au lieu de dormir en espérant que le fil ait écrit.

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>
#include <NKLogger/Sinks/NkConsoleSink.h>
#include <NKLogger/Sinks/NkFileSink.h>

void SetupAsyncLogging() {
	using namespace nkentseu;

	// Logger asynchrone avec file de 4096 messages et flush toutes les 500ms
	auto asyncLogger = memory::NkMakeShared<NkAsyncLogger>(
		"InteractiveApp",  // Nom du logger
		4096,              // Taille de file modérée
		500                // Flush toutes les 500ms pour réactivité
	);

	// Ajout de sinks comme pour un logger normal
	asyncLogger->AddSink(memory::NkMakeShared<NkConsoleSink>());
	asyncLogger->AddSink(memory::NkMakeShared<NkFileSink>("logs/app.log"));

	// Configuration optionnelle
	asyncLogger->SetLevel(NkLogLevel::NK_LogLevel_Debug);
	asyncLogger->SetPattern("[%Y-%m-%d %H:%M:%S.%e] [%^%L%$] %v");

	// Démarrage du worker thread
	asyncLogger->Start();

	// Logging : retour immédiat, traitement en arrière-plan
	asyncLogger->Info("Application started with async logging");
}
```

## Exemple 2 : Gestion de débordement pour système de métriques haute fréquence

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>

void SetupMetricsLogging() {
	using namespace nkentseu;

	// Logger asynchrone optimisé pour métriques : file grande, drop oldest
	auto metricsLogger = memory::NkMakeShared<NkAsyncLogger>(
		"MetricsCollector",
		65536,  // File très grande pour absorber les pics de métriques
		5000    // Flush toutes les 5s : compromis persistance/performance
	);

	// Politique : privilégier les métriques récentes en cas de saturation
	metricsLogger->SetOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest);

	// Sink vers système de métriques externe (ex: Prometheus, StatsD)
	metricsLogger->AddSink(memory::NkMakeShared<NkMetricsSink>("udp://metrics-server:8125"));

	metricsLogger->Start();

	// Logging haute fréquence : enqueue rapide sans blocage
	for (int i = 0; i < 10000; ++i) {
		metricsLogger->Debug("metric.sample value={0} ts={1}", GetValue(i), GetTimestamp());
	}
	// Retour immédiat, traitement asynchrone vers le serveur de métriques
}
```

## Exemple 3 : Arrêt propre avec garantie de persistance

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>

class Application {
public:
	void Shutdown() {
		// Arrêt propre du logger asynchrone avant terminaison
		if (m_Logger && m_Logger->IsRunning()) {
			// Flush explicite pour persistance garantie des messages critiques
			m_Logger->Flush();

			// Arrêt du worker : vidage de la file + terminaison thread
			m_Logger->Stop();
		}

		// Continuation du shutdown de l'application...
		CleanupResources();
	}

private:
	nkentseu::memory::NkSharedPtr<nkentseu::NkAsyncLogger> m_Logger;
};
```

## Exemple 4 : Monitoring de la file d'attente pour alerting

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>

void MonitorAsyncLogger(nkentseu::NkAsyncLogger& logger) {
	using namespace nkentseu;

	// Vérification périodique de l'état du logger asynchrone
	if (!logger.IsRunning()) {
		logger.Error("Async logger worker not running! Logs may be dropped");
		return;
	}

	usize queueSize = logger.GetQueueSize();
	usize maxSize = logger.GetMaxQueueSize();
	double usagePercent = (maxSize > 0) ? (100.0 * queueSize / maxSize) : 0.0;

	// Alerting si utilisation > 80%
	if (usagePercent > 80.0) {
		logger.Warn("Async queue at {0:.1f}% capacity ({1}/{2})",
			usagePercent, queueSize, maxSize);

		// Optionnel : ajustement dynamique de la politique de débordement
		if (usagePercent > 95.0 && logger.GetOverflowPolicy() != NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest) {
			logger.Warn("Switching to DROP_OLDEST policy to prevent blocking");
			logger.SetOverflowPolicy(NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest);
		}
	}
}
```

## Exemple 5 : Testing avec vérification de traitement asynchrone

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>
#include <NKLogger/Sinks/NkMemorySink.h>  // Sink fictif pour tests
#include <gtest/gtest.h>

TEST(NkAsyncLoggerTest, AsyncProcessing) {
	using namespace nkentseu;

	// Setup : logger asynchrone avec sink mémoire pour capture
	auto asyncLogger = memory::NkMakeShared<NkAsyncLogger>("TestLogger", 1024, 100);
	auto memorySink = memory::NkMakeShared<NkMemorySink>();
	asyncLogger->AddSink(memorySink);
	asyncLogger->Start();

	// Execution : logging asynchrone
	asyncLogger->Info("Async message {0}", 42);

	// Attente courte pour laisser le worker traiter
	std::this_thread::sleep_for(std::chrono::milliseconds(200));

	// Verification : le message a été traité par le sink
	const auto& captured = memorySink->GetMessages();
	ASSERT_GE(captured.Size(), 1u);
	EXPECT_TRUE(captured[0].message.Contains("Async message 42"));

	// Cleanup : arrêt propre
	asyncLogger->Stop();
}
```

## Exemple 6 : Configuration dynamique via fichier de config

```cpp fragment
#include <NKLogger/NkAsyncLogger.h>
#include <NKCore/NkConfig.h>

nkentseu::NkLoggerPtr CreateAsyncLoggerFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Lecture des paramètres asynchrones depuis configuration
	NkString name = core::Config::GetString(section + ".name", "AsyncDefault");
	usize queueSize = core::Config::GetUint64(section + ".queueSize", 8192);
	uint32 flushInterval = static_cast<uint32>(core::Config::GetInt64(section + ".flushInterval", 1000));
	NkString overflowStr = core::Config::GetString(section + ".overflowPolicy", "drop_oldest");

	// Mapping de la politique de débordement
	NkAsyncOverflowPolicy overflowPolicy = NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Oldest;
	if (overflowStr == "drop_newest") overflowPolicy = NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Drop_Newest;
	else if (overflowStr == "block") overflowPolicy = NkAsyncOverflowPolicy::NK_AsyncOverflowPolicy_Block;

	// Création du logger asynchrone
	auto logger = memory::NkMakeShared<NkAsyncLogger>(name, queueSize, flushInterval);
	logger->SetOverflowPolicy(overflowPolicy);

	// Ajout des sinks configurés (délégation à fonction helper)
	AddSinksFromConfig(*logger, section + ".sinks");

	// Démarrage automatique si configuré
	if (core::Config::GetBool(section + ".autostart", true)) {
		logger->Start();
	}

	return logger;
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. PERFORMANCE ET DÉCOUPLAGE :
   - Enqueue() : typiquement < 10 µs (formatage + mutex + notification)
   - Traitement worker : dépend des sinks configurés (I/O fichier/réseau potentiellement lent)
   - Avantage : thread appelant non bloqué par les I/O lents des sinks
   - Trade-off : latence ajoutée entre Log() et écriture réelle (flushInterval + temps de traitement)

2. GESTION DE DÉBORDEMENT :
   - NK_AsyncOverflowPolicy_Drop_Oldest : perte de logs anciens, garantie de traitement des récents → idéal pour monitoring
   - NK_AsyncOverflowPolicy_Drop_Newest : perte de logs récents, préservation du contexte historique → idéal pour debugging
   - NK_AsyncOverflowPolicy_Block : garantie de traitement complet, mais risque de blocage de l'appelant → idéal pour audit critique
   - Choisir selon les exigences métier : fiabilité vs performance vs latence

3. THREAD-SAFETY ET SYNCHRONISATION :
   - m_QueueMutex protège l'accès à m_MessageQueue : enqueue/dequeue concurrents safe
   - m_Condition permet wait/notify efficace : worker sleep quand file vide, wake-up sur nouveau message
   - m_Running/m_StopRequested atomiques : lecture/écriture thread-safe sans mutex supplémentaire
   - Les sinks doivent être thread-safe : appelés depuis le worker thread, potentiellement en concurrence avec
  Flush()

4. FLUSH ET PERSISTANCE :
   - Flush() force le vidage immédiat de la file + flush des sinks : garantie de persistance
   - flushInterval > 0 : wake-up périodique du worker pour flush même sans nouveaux messages
   - Stop() : FlushQueue() + Join() : garantie de traitement complet avant retour
   - Pour applications critiques : appeler Flush() avant opérations irréversibles

5. GESTION DE LA MÉMOIRE :
   - NkLogMessage copié dans la file : isolation entre producteur et consommateur
   - Taille mémoire max estimée : queueSize * sizeof(NkLogMessage) (~200-500 bytes/msg selon contenu)
   - Exemple : 8192 messages * 300 bytes = ~2.4 MB maximum alloué pour la file
   - Pour usage mémoire critique : ajuster queueSize ou utiliser NkLogMessage léger (sans source info)

6. DEBUGGING ET MONITORING :
   - GetQueueSize() : monitoring de la charge de logging en temps réel
   - IsRunning() : vérification que le worker est actif pour alerting
   - Pour debugging : flushInterval court (100-500ms) pour visibilité immédiate des logs
   - Pour production : flushInterval plus long (1000-5000ms) pour performance, avec Flush() explicite aux points
  critiques

7. EXTENSIBILITÉ FUTURES :
   - Priorité de messages : ajouter un champ priority à NkLogMessage et file prioritaire
   - Compression de messages : compresser les messages en file pour réduire l'empreinte mémoire
   - Traitement batch : regrouper plusieurs messages pour écriture batch vers les sinks (si supporté)
   - Metrics intégrées : compter messages enqueue/dequeue/dropped pour monitoring interne

8. TESTING ET VALIDATION :
   - Tester les cas limites : file pleine avec chaque politique de débordement
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
   - Benchmarking : mesurer l'overhead de Enqueue() vs logging synchrone pour différents volumes
   - Pour tests de performance : désactiver flushInterval et mesurer le throughput max
```
