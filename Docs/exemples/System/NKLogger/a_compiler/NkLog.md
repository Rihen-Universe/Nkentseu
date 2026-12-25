<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLog.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkLog.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit le logger singleton global avec API fluide.
Il combine simplicité d'usage et puissance du système de logging complet.

## Exemple 1 : Initialisation et usage basique via macro

**Compilés le 25/12/2026 : `../logger_global.cpp`** (sortie vérifiée par `../logger_global.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NkMemorySink` n'existe pas (exemple 7) : l'exemple écrit son propre sink de capture (`PuitDeCapture`, dérivé de `NkISink`, voir la page NkSink). gtest, `NKCore/NkConfig.h` et `core::Config::GetSection` (exemple 6) n'existent pas non plus : des valeurs déjà lues.
- Exemple 5 : `"User:" + user` (littéral plus `NkString`) et une macro à arguments variables ne compilent pas ; l'exemple construit le nom avec `NkString::Append` dans une fonction.
- Le mot `logger` est une macro de `NkLog.h` : `NkRegistry.h` doit être inclus AVANT, et aucun identifiant ne peut s'appeler `logger`.
- Formatage mesuré (la page promet plus que le code) : `{1:.1}` sur 37.456 donne `4e+01` (la précision compte des chiffres significatifs, pas des décimales) ; `{2:w=10}` donne `wwww123456` (le `w` est pris pour un caractère de remplissage, pas pour « largeur ») ; `{0:hex16}` donne le décimal (2147357236 pour 0x7FFE1234) ; `{2:upper}` laisse `abc` en minuscules ; `{0:bin}` donne bien `101`. `{{` et `}}` donnent bien des accolades.
- `Initialize` n'est pas sans effet quand on la rappelle : elle change le nom, le motif et le niveau (l'exemple s'en sert pour revenir à la configuration de départ). Le nom posé par `Named` reste jusqu'au prochain `Named`, et le niveau posé par `Level` aussi.

```cpp fragment
#include <NKLogger/NkLog.h>

int main() {
	// Initialisation optionnelle au startup
	nkentseu::NkLog::Initialize(
		"MyApp",
		"[%Y-%m-%d %H:%M:%S.%e] [%^%L%$] %v",  // Pattern avec couleurs
		nkentseu::NkLogLevel::NK_LogLevel_Debug  // Verbose pour développement
	);

	// Logging simplifié via macro avec métadonnées de source automatiques
	logger.Info("Application started v{0}.{1}", MAJOR_VERSION, MINOR_VERSION);
	logger.Debug("Config loaded from {0}", configPath);
	logger.Warn("Deprecated API used in module {0}", moduleName);

	// Shutdown propre optionnel
	nkentseu::NkLog::Shutdown();
	return 0;
}
```

## Exemple 2 : API fluide avec chaînage de configuration temporaire

```cpp fragment
#include <NKLogger/NkLog.h>

void ProcessNetworkRequest(const nkentseu::NkString& endpoint, int statusCode) {
	// Configuration temporaire pour ce bloc de logs
	logger.Named("Network")
	      .Level(nkentseu::NkLogLevel::NK_LogLevel_Trace)
	      .Pattern("[%L] %v")  // Pattern compact pour logs fréquents
	      .Trace("Request to {0} started", endpoint);

	// ... traitement de la requête ...

	if (statusCode >= 400) {
		logger.Named("Network")  // Nom persistant depuis le chaînage précédent
		      .Level(nkentseu::NkLogLevel::NK_LogLevel_Error)
		      .Error("Request failed: {0} returned {1}", endpoint, statusCode);
	}

	// Retour implicite à la configuration globale pour le log suivant
	logger.Info("Request processing completed");
}
```

## Exemple 3 : Formatage positionnel avancé avec NkFormat

```cpp fragment
#include <NKLogger/NkLog.h>

void LogSystemMetrics(float cpuUsage, nk_uint64 memoryBytes, const nkentseu::NkString& hostname) {
	// Formatage positionnel avec propriétés
	logger.Info(
		"Metrics for {0}: CPU={1:.1}%, RAM={2:w=10} bytes",
		hostname,
		cpuUsage,
		memoryBytes
	);

	// Formatage hexadécimal avec padding pour addresses mémoire
	logger.Debug(
		"Memory map: stack=0x{0:hex16}, heap=0x{1:hex16}",
		stackPointer,
		heapPointer
	);

	// Échappement des accolades pour JSON ou templates
	logger.Debug(
		"Payload: {{\"host\": \"{0}\", \"cpu\": {1:.2}}}",
		hostname,
		cpuUsage
	);

	// Combinaison de types avec formatage spécifique
	logger.Trace(
		"Flags: {0:bin}, Priority: {1:w=2}, Tag: {2:upper}",
		flagBits,
		priority,
		tagString
	);
}
```

## Exemple 4 : Logging conditionnel avec filtrage précoce

```cpp fragment
#include <NKLogger/NkLog.h>

void ExpensiveDebugOperation() {
	// Filtrage précoce manuel pour éviter un calcul coûteux
	if (logger.ShouldLog(nkentseu::NkLogLevel::NK_LogLevel_Trace)) {
		auto debugData = ComputeExpensiveDebugSnapshot();
		logger.Trace("Debug snapshot: {0}", debugData);
	}

	// Les méthodes Log* font déjà ce filtrage automatiquement :
	logger.Debug("This message is skipped if level > DEBUG");
}
```

## Exemple 5 : Intégration avec macros de logging personnalisées

```cpp fragment
#include <NKLogger/NkLog.h>

// Macro personnalisée pour logging avec contexte métier
#define LOG_WITH_USER(logger, user, level, fmt, ...) \
	(logger).Named("User:" + user).Log(level, "[User:{0}] " fmt, user, ##__VA_ARGS__)

void UserAction(const nkentseu::NkString& userId, const nkentseu::NkString& action) {
	// Logging avec contexte utilisateur injecté automatiquement
	LOG_WITH_USER(logger, userId, nkentseu::NkLogLevel::NK_LogLevel_Info,
		"Performed action: {0}", action);

	// Équivalent explicite sans macro
	logger.Named("User:" + userId)
	      .Info("[User:{0}] Performed action: {1}", userId, action);
}
```

## Exemple 6 : Gestion dynamique de la configuration via fichier

```cpp fragment
#include <NKLogger/NkLog.h>
#include <NKCore/NkConfig.h>

void ApplyLoggingConfigFromFile() {
	// Lecture de la configuration depuis fichier/env/CLI
	auto config = nkentseu::core::Config::GetSection("logging");

	// Application dynamique des paramètres
	nkentseu::NkLog::Initialize(
		config.GetString("name", "default"),
		config.GetString("pattern", nkentseu::NkLoggerFormatter::NK_DEFAULT_PATTERN),
		nkentseu::NkLogLevelFromString(config.GetString("level", "info"))
	);

	// Logging de confirmation
	logger.Info("Logging configuration applied: name={0}, level={1}",
		nkentseu::NkLog::Instance().GetName(),
		nkentseu::NkLogLevelToString(nkentseu::NkLog::Instance().GetLevel()));
}
```

## Exemple 7 : Testing unitaire avec capture des logs

```cpp fragment
#include <NKLogger/NkLog.h>
#include <NKLogger/Sinks/NkMemorySink.h>  // Sink fictif pour tests
#include <gtest/gtest.h>

TEST(LoggerTest, InfoLevelLogs) {
	// Setup : sink mémoire pour capture des outputs
	auto memorySink = nkentseu::memory::NkMakeShared<nkentseu::NkMemorySink>();
	auto& globalLogger = nkentseu::NkLog::Instance();
	globalLogger.AddSink(memorySink);
	globalLogger.SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);

	// Execution : logging via macro
	logger.Info("Test message with {0}", 42);

	// Verification : inspection du sink mémoire
	const auto& captured = memorySink->GetMessages();
	ASSERT_EQ(captured.Size(), 1);
	EXPECT_EQ(captured[0].message, "Test message with 42");
	EXPECT_EQ(captured[0].level, nkentseu::NkLogLevel::NK_LogLevel_Info);

	// Cleanup : retirer le sink de test
	globalLogger.ClearSinks();
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. SINGLETON ET THREAD-SAFETY :
   - Instance() utilise static local : thread-safe en C++11+ (magic statics)
   - Toutes les méthodes héritées de NkLogger sont thread-safe via m_Mutex
   - L'API fluide retourne *this : safe car chaque appel acquiert le mutex

2. INITIALISATION LAZY VS EXPLICITE :
   - Defaults raisonnables appliqués si Initialize() non appelée
   - Initialize() est idempotente : peut être appelée multiples fois
   - Pour contrôle total : appeler Initialize() explicitement au startup

3. MACRO `logger` ET MÉTADONNÉES DE SOURCE :
   - La macro attache automatiquement __FILE__, __LINE__, __func__
   - Ces métadonnées sont consommées au prochain appel Log* puis réinitialisées
   - Ne pas chaîner plusieurs Source() sans Log* intermédiaire

4. FORMATAGE POSITIONNEL VIA NKFORMAT :
   - Préférer le style positionnel "msg {0}" pour le nouveau code
   - Type-safe, extensible via NkToString<T>, meilleure expérience IDE
   - Voir NKCore/NkFormat.h pour la documentation complète des propriétés

5. PERFORMANCE ET FILTRAGE PRÉCOCE :
   - Toutes les méthodes Log* font un filtrage précoce via ShouldLog()
   - Pour calculs coûteux avant logging : vérifier ShouldLog() manuellement
   - Exemple : if (logger.ShouldLog(DEBUG)) { auto data = Expensive(); logger.Debug(...); }

6. EXTENSIBILITÉ FUTURES :
   - NkLog hérite de NkLogger : toute extension de la base profite au singleton
   - Pour features spécifiques au singleton : ajouter des méthodes dans NkLog uniquement
   - Documenter clairement le contrat de chaque méthode dans les commentaires Doxygen

7. TESTING ET MOCKING :
   - Utiliser NkMemorySink (ou équivalent) pour capturer les logs en tests
   - Tester les cas limites : logger non-initialisé, sinks vides, niveaux filtrés
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
```
