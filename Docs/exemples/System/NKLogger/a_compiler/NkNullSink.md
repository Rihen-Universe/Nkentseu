<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkNullSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkNullSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink nul pour désactivation ou testing.
Il combine compatibilité API complète et overhead minimal garanti.

## Exemple 1 : Désactivation conditionnelle du logging en production

**Compilés le 25/12/2026 : `../sink_nul.cpp`** (sortie vérifiée par `../sink_nul.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- gtest, `NKCore/NkConfig.h` (`core::Config::GetString/GetUint64`), `NKCore/NkBenchmark.h` (`NkBenchmark`), `<chrono>`, `<cassert>`, `printf` et `NkMemorySink` n'existent pas ou sont de la bibliothèque standard : un type de sink donné en paramètre, des compteurs d'appels, `NkPrintln`.
- Exemple 2 : le composant du fragment gardait une référence `NkLogger& logger` jamais initialisée ; l'exemple la reçoit par le constructeur.
- Exemples 3 et 6 : une durée par appel (« moins de 10 ns ») ne peut pas figurer dans une sortie comparée ; l'exemple vérifie à la place ce qui est stable (un million d'appels de `Log` sans effet, `GetFormatter()` rend `nullptr`, `GetPattern()` rend une chaîne vide).
- `NkSinkPtr` existe bien (alias de `memory::NkSharedPtr<NkISink>`). Le `NkRotatingFileSink` de l'exemple 1 prend `(nom, tailleMax, nombreDeFichiers)`.

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKLogger/Sinks/NkFileSink.h>

void SetupLogging(bool enableFileLogging) {
	using namespace nkentseu;

	memory::NkSharedPtr<NkISink> sink;

	if (enableFileLogging) {
		// Production : logging vers fichier avec rotation
		sink = memory::NkMakeShared<NkRotatingFileSink>(
			"logs/app.log",
			50 * 1024 * 1024,  // 50 MB
			5                   // 5 backups
		);
	} else {
		// Développement/testing : désactiver le logging fichier
		sink = memory::NkMakeShared<NkNullSink>();
	}

	NkLog::Instance().AddSink(sink);
}
```

## Exemple 2 : Testing unitaire sans effets de bord

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <gtest/gtest.h>

class ComponentUnderTest {
public:
	void Process() {
		// Code qui appelle logger.Info(), logger.Debug(), etc.
		logger.Info("Processing item {0}", itemId);
		// ...
	}
private:
	nkentseu::NkLogger& logger;
};

TEST(ComponentTest, ProcessDoesNotCrash) {
	// Setup : logger avec NkNullSink pour éviter l'écriture dans les logs
	nkentseu::NkLogger testLogger("TestLogger");
	auto nullSink = nkentseu::memory::NkMakeShared<nkentseu::NkNullSink>();
	testLogger.AddSink(nullSink);

	// Execution : le code loggue mais aucun effet observable
	ComponentUnderTest component(testLogger);
	component.Process();  // Aucun fichier créé, aucune console polluée

	// Verification : le test passe sans dépendre des outputs de logging
	EXPECT_TRUE(true);  // Placeholder : vérifier la logique métier réelle
}
```

## Exemple 3 : Benchmarking sans overhead de logging

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKCore/NkBenchmark.h>

void BenchmarkCriticalPath() {
	using namespace nkentseu;

	// Désactiver le logging pour mesurer les performances brutes
	auto nullSink = memory::NkMakeShared<NkNullSink>();
	NkLog::Instance().ClearSinks();  // Retirer les sinks existants
	NkLog::Instance().AddSink(nullSink);

	// Benchmark : mesurer le code sans interférence du logging
	NkBenchmark bench;
	bench.Start();

	for (int i = 0; i < 1000000; ++i) {
		CriticalFunction(i);  // Code qui appelle logger.Debug() potentiellement
	}

	bench.Stop();
	printf("CriticalFunction: %.3f ms/op\n", bench.GetElapsedMs() / 1000000.0);

	// Restoration : réactiver le logging normal après benchmark
	SetupProductionLogging();
}
```

## Exemple 4 : Substitution de sink à runtime pour debugging

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKLogger/Sinks/NkConsoleSink.h>

class DebugToggle {
public:
	static void EnableLogging() {
		auto& logger = nkentseu::NkLog::Instance();
		logger.ClearSinks();
		logger.AddSink(nkentseu::memory::NkMakeShared<nkentseu::NkConsoleSink>());
	}

	static void DisableLogging() {
		auto& logger = nkentseu::NkLog::Instance();
		logger.ClearSinks();
		logger.AddSink(nkentseu::memory::NkMakeShared<nkentseu::NkNullSink>());
	}
};

// Usage : activer/désactiver le logging via commande console ou signal
// DebugToggle::DisableLogging();  // Mode silencieux
// DebugToggle::EnableLogging();   // Mode verbose pour debugging
```

## Exemple 5 : Configuration via fichier avec fallback null

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateSinkFromConfig(const nkentseu::NkString& section) {
	using namespace nkentseu;

	// Lecture du type de sink depuis configuration
	NkString type = core::Config::GetString(section + ".type", "null");

	if (type == "file") {
		NkString filepath = core::Config::GetString(section + ".filepath", "app.log");
		return memory::NkMakeShared<NkFileSink>(filepath);

	} else if (type == "console") {
		return memory::NkMakeShared<NkConsoleSink>();

	} else if (type == "rotating") {
		usize maxSize = core::Config::GetUint64(section + ".maxSize", 50 * 1024 * 1024);
		usize maxFiles = core::Config::GetUint64(section + ".maxFiles", 5);
		NkString filepath = core::Config::GetString(section + ".filepath", "app.log");
		return memory::NkMakeShared<NkRotatingFileSink>(filepath, maxSize, maxFiles);

	} else {
		// Fallback : NkNullSink pour désactivation implicite
		// Utile si la configuration est manquante ou invalide
		return memory::NkMakeShared<NkNullSink>();
	}
}
```

## Exemple 6 : Vérification que NkNullSink est bien un no-op (test interne)

```cpp fragment
#include <NKLogger/Sinks/NkNullSink.h>
#include <NKLogger/NkLogMessage.h>
#include <chrono>
#include <cassert>

void VerifyNullSinkPerformance() {
	using namespace nkentseu;

	NkNullSink nullSink;
	NkLogMessage msg(NkLogLevel::NK_LogLevel_Info, "Test message");

	// Mesurer le temps de 1 million d'appels Log() sur NkNullSink
	auto start = std::chrono::high_resolution_clock::now();

	for (int i = 0; i < 1000000; ++i) {
		nullSink.Log(msg);  // Doit être un no-op optimisé
	}

	auto end = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

	// Vérifier que l'overhead est minimal (< 10 ns par appel en moyenne)
	double avgNs = static_cast<double>(duration.count()) / 1000000.0;
	assert(avgNs < 10.0 && "NkNullSink Log() should be near-zero overhead");

	printf("NkNullSink::Log() average: %.2f ns/call\n", avgNs);
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. OVERHEAD MINIMAL GARANTI :
   - Toutes les méthodes sont des no-op : aucun branchement complexe, aucune allocation
   - Le compilateur peut inline et optimiser les appels vers du code nul
   - Pour benchmarking : mesurer l'overhead réel avec des tests de performance

2. THREAD-SAFETY PAR CONCEPTION :
   - Aucun état mutable : pas de race conditions possibles
   - Aucune synchronisation requise : pas de mutex, pas d'atomics
   - Safe pour appel concurrent depuis n'importe quel nombre de threads

3. UTILISATION POUR DÉSACTIVATION :
   - Préférer NkNullSink à la suppression complète des appels Log()
   - Avantage : le code reste compilé et testé, juste les outputs sont ignorés
   - Pour désactivation compile-time : utiliser des macros #ifdef autour des appels Log()

4. TESTING ET MOCKING :
   - NkNullSink est idéal pour les tests unitaires sans effets de bord
   - Alternative : créer un MockSink avec Google Mock pour vérifier les appels Log()
   - Pour tests d'intégration : utiliser NkMemorySink pour capturer et inspecter les logs

5. COMPATIBILITÉ API COMPLÈTE :
   - Toutes les méthodes de NkISink sont implémentées : pas d'exceptions à runtime
   - Code générique qui manipule NkISink* fonctionne avec NkNullSink sans adaptation
   - Retour de GetFormatter()/GetPattern() cohérent : nullptr/chaîne vide documentés

6. EXTENSIBILITÉ FUTURES :
   - Pour logging conditionnel : dériver NkNullSink avec override de Log() pour filtrage
   - Pour métriques : ajouter un compteur d'appels Log() ignorés pour monitoring
   - Pour debugging : optionnel, ajouter un flag pour logger les messages ignorés en mode verbose

7. PERFORMANCE VS FLEXIBILITÉ :
   - NkNullSink : overhead minimal, aucune flexibilité (tous les messages ignorés)
   - NkFileSink/NkConsoleSink : overhead modéré, flexibilité maximale (filtrage, formatage)
   - Choisir selon le cas d'usage : production silencieuse vs debugging riche
```
