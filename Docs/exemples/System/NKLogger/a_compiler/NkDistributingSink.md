<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkDistributingSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkDistributingSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink composite pour diffusion broadcast.
Il combine flexibilité de configuration et thread-safety pour usage production.

## Exemple 1 : Configuration multi-destination classique

**Compilés le 25/12/2026 : `../sink_distributeur.cpp`** (sortie vérifiée par `../sink_distributeur.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Les `gtest`, `core::Config`, `logger.Info(...)` et `NkLogLevelToString` des fragments n'existent pas ou ne compilent pas : l'exemple utilise un sink de comptage maison, des réglages passés en paramètres et NkPrintln.
Le motif du distributeur (`SetPattern`) n'est propagé qu'aux sinks DÉJÀ ajoutés : un sink ajouté ensuite n'a pas de motif. De même, `GetPattern` rend celui du premier sink. À régler après les ajouts.
`AddSink` n'évite pas les doublons : ajouter deux fois le même sink le fait recevoir chaque message deux fois.
Le niveau et l'état du distributeur filtrent avant les sous-sinks (`SetEnabled(false)` coupe toute diffusion) ; `SetLevel` du distributeur n'est PAS propagé aux sous-sinks, chacun garde le sien.

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>
#include <NKLogger/Sinks/NkConsoleSink.h>
#include <NKLogger/Sinks/NkFileSink.h>
#include <NKLogger/Sinks/NkRotatingFileSink.h>

void SetupProductionLogging() {
	using namespace nkentseu;

	// Création du distributeur principal
	auto distributor = memory::NkMakeShared<NkDistributingSink>();

	// Destination 1 : Console pour visibilité immédiate en dev/ops
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>();
	consoleSink->SetLevel(NkLogLevel::NK_LogLevel_Warn);  // Seulement warnings+ en console
	consoleSink->SetColorEnabled(true);
	distributor->AddSink(consoleSink);

	// Destination 2 : Fichier courant pour persistance
	auto fileSink = memory::NkMakeShared<NkFileSink>("logs/app.log");
	fileSink->SetLevel(NkLogLevel::NK_LogLevel_Info);  // Info+ en fichier
	fileSink->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");
	distributor->AddSink(fileSink);

	// Destination 3 : Fichier tournant pour archivage long terme
	auto archiveSink = memory::NkMakeShared<NkRotatingFileSink>(
		"logs/archive.log",
		100 * 1024 * 1024,  // 100 MB max par fichier
		10                   // Conserver 10 backups
	);
	archiveSink->SetLevel(NkLogLevel::NK_LogLevel_Debug);  // Debug+ pour archive
	distributor->AddSink(archiveSink);

	// Configuration globale propagée à tous les sinks
	distributor->SetLevel(NkLogLevel::NK_LogLevel_Debug);  // Niveau global
	distributor->SetPattern("[%Y-%m-%d %H:%M:%S.%e] [%^%L%$] [%n] %v");

	// Ajout au logger global
	NkLog::Instance().AddSink(distributor);

	// Logging : diffusé simultanément vers les 3 destinations
	logger.Info("Production logging configured with 3 destinations");
}
```

## Exemple 2 : Gestion dynamique à runtime pour debugging temporaire

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>
#include <NKLogger/Sinks/NkFileSink.h>

class DebugSession {
public:
	static void Start(nkentseu::NkDistributingSink& distributor, const nkentseu::NkString& debugFile) {
		using namespace nkentseu;

		// Création d'un sink de debug dédié
		auto debugSink = memory::NkMakeShared<NkFileSink>(debugFile, true);  // truncate
		debugSink->SetLevel(NkLogLevel::NK_LogLevel_Trace);  // Verbose maximal
		debugSink->SetPattern("[%H:%M:%S.%e] [%f:%#] %v");  // Pattern compact avec source

		// Ajout temporaire au distributeur
		distributor.AddSink(debugSink);
		m_DebugSink = debugSink;  // Garder référence pour retrait ultérieur

		logger.Info("Debug session started: verbose logging to {0}", debugFile);
	}

	static void Stop(nkentseu::NkDistributingSink& distributor) {
		if (m_DebugSink) {
			distributor.RemoveSink(m_DebugSink);
			m_DebugSink.Reset();  // Libération de la référence partagée
			logger.Info("Debug session ended: verbose logging disabled");
		}
	}

private:
	static nkentseu::memory::NkSharedPtr<nkentseu::NkISink> m_DebugSink;
};

// Variable statique pour référence au sink de debug
nkentseu::memory::NkSharedPtr<nkentseu::NkISink> DebugSession::m_DebugSink;

// Usage : activer/désactiver via commande admin ou signal
// DebugSession::Start(distributor, "logs/debug_session_20240115.log");
// ... période d'investigation ...
// DebugSession::Stop(distributor);
```

## Exemple 3 : Configuration hiérarchique avec overrides locaux

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>

void SetupHierarchicalLogging() {
	using namespace nkentseu;

	auto distributor = memory::NkMakeShared<NkDistributingSink>();

	// Configuration globale appliquée à tous les sinks
	distributor->SetPattern("[%Y-%m-%d %H:%M:%S] [%L] %v");

	// Sink console : pattern court pour lisibilité terminal
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>();
	consoleSink->SetPattern("[%L] %v");  // Override local
	consoleSink->SetColorEnabled(true);
	distributor->AddSink(consoleSink);

	// Sink fichier : pattern détaillé pour analyse post-mortem
	auto fileSink = memory::NkMakeShared<NkFileSink>("logs/app.log");
	fileSink->SetPattern("[%Y-%m-%d %H:%M:%S.%e] [%L] [%n] [%s:%# in %f] %v");  // Override local
	distributor->AddSink(fileSink);

	// Les autres sinks héritent du pattern global
	// ... ajout d'autres sinks ...

	logger.Info("Hierarchical logging: global pattern with local overrides");
}
```

## Exemple 4 : Inspection et monitoring de la configuration

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>

void LogDistributorStatus(const nkentseu::NkDistributingSink& distributor) {
	using namespace nkentseu;

	// Informations de base
	usize count = distributor.GetSinkCount();
	NkString pattern = distributor.GetPattern();

	logger.Info("Distributor status: {0} sinks, pattern: '{1}'", count, pattern);

	// Inspection détaillée de chaque sink
	auto sinks = distributor.GetSinks();
	for (usize i = 0; i < sinks.Size(); ++i) {
		const auto& sink = sinks[i];
		if (sink) {
			logger.Debug("Sink[{0}]: name='{1}', level={2}, open={3}",
				i,
				sink->GetName(),
				NkLogLevelToString(sink->GetLevel()),
				sink->IsEnabled() ? "yes" : "no");
		}
	}
}
```

## Exemple 5 : Testing avec vérification de distribution

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKLogger/NkLogMessage.h>
#include <gtest/gtest.h>

class CountingSink : public nkentseu::NkISink {
public:
	void Log(const nkentseu::NkLogMessage&) override { ++m_Count; }
	void Flush() override {}
	void SetFormatter(nkentseu::memory::NkUniquePtr<nkentseu::NkLoggerFormatter>) override {}
	void SetPattern(const nkentseu::NkString&) override {}
	nkentseu::NkLoggerFormatter* GetFormatter() const override { return nullptr; }
	nkentseu::NkString GetPattern() const override { return {}; }
	usize GetCount() const { return m_Count; }
	void Reset() { m_Count = 0; }
private:
	usize m_Count = 0;
};

TEST(NkDistributingSinkTest, BroadcastToAllSinks) {
	using namespace nkentseu;

	// Setup : distributeur avec 3 sinks de comptage
	NkDistributingSink distributor;
	auto sink1 = memory::NkMakeShared<CountingSink>();
	auto sink2 = memory::NkMakeShared<CountingSink>();
	auto sink3 = memory::NkMakeShared<CountingSink>();

	distributor.AddSink(sink1);
	distributor.AddSink(sink2);
	distributor.AddSink(sink3);

	// Execution : un seul message loggé
	NkLogMessage msg(NkLogLevel::NK_LogLevel_Info, "Test broadcast");
	distributor.Log(msg);

	// Verification : chaque sink a reçu exactement un appel
	EXPECT_EQ(sink1->GetCount(), 1u);
	EXPECT_EQ(sink2->GetCount(), 1u);
	EXPECT_EQ(sink3->GetCount(), 1u);
}
```

## Exemple 6 : Configuration via fichier avec fallback robuste

```cpp fragment
#include <NKLogger/Sinks/NkDistributingSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateDistributingSinkFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Création du distributeur principal
	auto distributor = memory::NkMakeShared<NkDistributingSink>();

	// Lecture de la liste des sous-sinks depuis configuration
	auto sinkConfigs = core::Config::GetArray(section + ".sinks");

	for (const auto& sinkConfig : sinkConfigs) {
		NkString type = sinkConfig.GetString("type", "null");
		NkString filepath = sinkConfig.GetString("filepath", "");
		usize maxSize = sinkConfig.GetUint64("maxSize", 0);
		usize maxFiles = sinkConfig.GetUint64("maxFiles", 0);
		NkLogLevel level = NkLogLevelFromString(sinkConfig.GetString("level", "info"));

		memory::NkSharedPtr<NkISink> sink;

		if (type == "console") {
			sink = memory::NkMakeShared<NkConsoleSink>();
		} else if (type == "file" && !filepath.Empty()) {
			sink = memory::NkMakeShared<NkFileSink>(filepath);
		} else if (type == "rotating" && !filepath.Empty() && maxSize > 0) {
			sink = memory::NkMakeShared<NkRotatingFileSink>(filepath, maxSize, maxFiles);
		} else {
			// Fallback robuste : NkNullSink pour configuration invalide
			sink = memory::NkMakeShared<NkNullSink>();
		}

		// Configuration individuelle du sink
		sink->SetLevel(level);
		distributor->AddSink(sink);
	}

	// Configuration globale du distributeur
	distributor->SetPattern(core::Config::GetString(section + ".pattern", NkLoggerFormatter::NK_DEFAULT_PATTERN));
	distributor->SetLevel(NkLogLevelFromString(core::Config::GetString(section + ".level", "info")));

	return distributor;
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. THREAD-SAFETY ET ITÉRATION SUR COLLECTION :
   - Toutes les méthodes acquièrent m_Mutex avant d'itérer sur m_Sinks
   - Log()/Flush() : itération avec check if (sink) pour robustesse null
   - GetSinks() : retourne une copie pour éviter l'itération hors lock
   - Les sous-sinks partagés doivent être thread-safe individuellement

2. CLONAGE VS PARTAGE DE FORMATTER :
   - SetFormatter() clone via GetPattern() : indépendance des sinks
   - Avantage : chaque sink peut ensuite modifier son formatter localement
   - Inconvénient : overhead de clonage si nombreux sinks + patterns complexes
   - Alternative : partager le formatter si immutabilité garantie (à implémenter)

3. GESTION DES ERREURS DANS LES SOUS-SINKS :
   - Exception dans un sink Log()/Flush() : propagée vers l'appelant
   - Pour isolation stricte : envelopper chaque appel dans try/catch
   - Trade-off : robustesse vs visibilité des erreurs de sous-sinks
   - Recommandation : logging d'erreur interne + propagation optionnelle

4. PERFORMANCE DE LA DISTRIBUTION :
   - Log() appelle Log() sur chaque sous-sink : overhead linéaire O(n)
   - Pour haute fréquence : envisager buffering + flush batché
   - Filtrage précoce via ShouldLog() évite distribution si message ignoré
   - Pour optimisation : trier les sinks par probabilité de filtrage

5. GESTION MÉMOIRE VIA SHARED_PTR :
   - m_Sinks contient des NkSharedPtr : refcount géré automatiquement
   - AddSink() incrémente le refcount, RemoveSink() le décrémente
   - Destruction du distributeur : décrémentation sans destruction forcée
   - Safe pour partage : un sink peut appartenir à plusieurs distributeurs

6. COMPARAISON DE SINKS PAR ADRESSE :
   - ContainsSink/RemoveSink comparent via Get() (adresse pointeur)
   - Deux shared_ptr vers même objet = considérés égaux
   - Attention : deux sinks différents avec même configuration ≠ égaux
   - Pour comparaison sémantique : implémenter operator== dans NkISink si requis

7. EXTENSIBILITÉ FUTURES :
   - Filtrage par nom/type : ajouter ShouldForward(sink, message) pour routing conditionnel
   - Priorité de distribution : ordonner m_Sinks par priorité pour traitement séquentiel
   - Async distribution : queue de messages + thread worker pour non-blocking Log()
   - Métriques : compter les messages distribués/ignorés par sous-sink pour monitoring

8. TESTING ET VALIDATION :
   - Utiliser CountingSink ou MockSink pour vérifier la distribution
   - Tester les cas limites : collection vide, sinks null, exceptions dans sous-sinks
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
   - Benchmarking : mesurer l'overhead de distribution vs sink unique
```
