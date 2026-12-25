<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLogger.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkLogger.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit la classe principale de logging avec support multi-sink.
Il combine formatage positionnel, style printf et stream-style pour flexibilité.

## Exemple 1 : Configuration basique d'un logger avec sinks multiples

**Compilés le 25/12/2026 : `../logger_principal.cpp`** (sortie vérifiée par `../logger_principal.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `NKLogger/NkConsoleSink.h` et `NKLogger/NkFileSink.h` sont en réalité `NKLogger/Sinks/NkConsoleSink.h` et `Sinks/NkFileSink.h` ; `core::Config`, `NkLogLevelFromString` (le nom réel est `NkStringToLogLevel`), `NkMemorySink`, `NkFileSink("app.log")` sans dossier créé ne sont pas utilisables comme écrits.
- `logger.Info(preformatted)` avec un `NkString` NE COMPILE PAS (conversion ambiguë vers `NkStringView`) : passer `preformatted.CStr()`. `Logf(niveau, fichier, ligne, fonction, format, ...)` existe, comme le fragment l'écrit, mais la macro `LOG_WITH_CONTEXT` avec `##__VA_ARGS__` n'est pas reprise : `Source(...)` suffit.
- Les macros `NK_LOG_TRACE/DEBUG/INFO/WARN/ERROR/CRITICAL/FATAL(pointeurLogger, ...)` et `NK_LOG_FLUSH` EXISTENT dans `NkLogger.h` (au contraire de ce qu'on lit dans d'autres pages) : elles prennent un POINTEUR de logger et appellent `Logf` en style printf. `NK_LOG_INFO(p, "x {0}", 1)` écrit donc `x {0}` ; il faut `"x %d"`.
- Les métadonnées de `Source()` sont consommées par le message suivant (le message d'après affiche `:  :` avec le motif `%s:%# %F`). Le motif du logger s'impose aux sinks ; le niveau d'un sink filtre ensuite (le message Debug n'atteint pas le fichier de niveau Info). Les messages sont nettoyés : « les metadonnees ont ete consommees » (accents retirés par `NkSanitizeLogText`, comme le dit la page).
- `SetLevel` et `SetEnabled` fonctionnent à chaud : un logger désactivé n'écrit plus rien (l'exemple 6 le montre).

```cpp fragment
#include <NKLogger/NkLogger.h>
#include <NKLogger/NkConsoleSink.h>
#include <NKLogger/NkFileSink.h>

void SetupApplicationLogging() {
	// Création d'un logger nommé pour le module principal
	nkentseu::NkLogger appLogger("MyApp.Main");

	// Ajout d'un sink console pour développement (debug et plus)
	auto consoleSink = nkentseu::memory::NkMakeShared<nkentseu::NkConsoleSink>();
	consoleSink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Debug);
	consoleSink->SetPattern("[%^%L%$] %v");  // Avec couleurs
	appLogger.AddSink(consoleSink);

	// Ajout d'un sink fichier pour production (info et plus)
	auto fileSink = nkentseu::memory::NkMakeShared<nkentseu::NkFileSink>("app.log");
	fileSink->SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);
	fileSink->SetPattern("[%Y-%m-%d %H:%M:%S.%e] [%L] [%n] %v");
	appLogger.AddSink(fileSink);

	// Niveau global du logger : contrôle ce qui atteint les sinks
	appLogger.SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Debug);

	// Usage : les messages sont envoyés aux deux sinks si niveau suffisant
	appLogger.Info("Application started v{0}.{1}", MAJOR_VERSION, MINOR_VERSION);
	appLogger.Debug("Config loaded from {0}", configPath);
}
```

## Exemple 2 : Logging avec formatage positionnel (style recommandé)

```cpp fragment
#include <NKLogger/NkLogger.h>

void ProcessUserRequest(const nkentseu::NkString& userId, int requestId) {
	static nkentseu::NkLogger logger("RequestHandler");

	// Formatage positionnel : type-safe et extensible
	logger.Info("Processing request {0} for user {1}", requestId, userId);

	// Formatage avancé avec propriétés
	logger.Debug("Request metadata: id={0:hex8}, user={1:upper}, timestamp={2:.3}",
		requestId, userId, currentTime);

	// Échappement des accolades pour JSON ou templates
	logger.Debug("Payload: {{\"id\": {0}, \"action\": \"{1}\"}}", requestId, action);

	// Filtrage précoce pour éviter un calcul coûteux
	if (logger.ShouldLog(nkentseu::NkLogLevel::NK_LogLevel_Trace)) {
		auto debugInfo = ExpensiveDebugComputation();
		logger.Trace("Debug dump: {0}", debugInfo);
	}
}
```

## Exemple 3 : Logging style printf (compatibilité legacy)

```cpp fragment
#include <NKLogger/NkLogger.h>

void LegacyIntegration(const char* legacyBuffer, size_t length) {
	static nkentseu::NkLogger logger("LegacyAdapter");

	// Style printf pour interop avec du code C existant
	logger.Logf(nkentseu::NkLogLevel::NK_LogLevel_Info,
		"Received %zu bytes from legacy system: %.100s",
		length, legacyBuffer);

	// Avec métadonnées de source manuelles (via macro ou appel direct)
	logger.Logf(nkentseu::NkLogLevel::NK_LogLevel_Warn,
		__FILE__, __LINE__, __func__,
		"Deprecated API called with buffer=%p, length=%zu",
		legacyBuffer, length);
}
```

## Exemple 4 : Logging stream-style pour messages simples

```cpp fragment
#include <NKLogger/NkLogger.h>

void SimpleStatusUpdates() {
	static nkentseu::NkLogger logger("StatusMonitor");

	// Messages statiques sans formatage : plus performant
	logger.Info("Health check passed");
	logger.Warn("Memory usage above threshold");
	logger.Error("Connection timeout to database");

	// Messages déjà formatés en amont
	nkentseu::NkString preformatted = BuildComplexStatusMessage();
	logger.Info(preformatted);
}
```

## Exemple 5 : Pattern fluide avec Source() pour métadonnées enrichies

```cpp fragment
#include <NKLogger/NkLogger.h>

// Macro personnalisée pour logging avec métadonnées enrichies
#define LOG_WITH_CONTEXT(logger, level, fmt, ...) \
	(logger).Source(__FILE__, __LINE__, __func__).Log(level, fmt, ##__VA_ARGS__)

void ContextualLogging() {
	static nkentseu::NkLogger logger("ContextualModule");

	// Usage de la macro pour capturer automatiquement la source
	LOG_WITH_CONTEXT(logger, nkentseu::NkLogLevel::NK_LogLevel_Info,
		"Operation {0} completed in {1:.3}ms",
		operationName, elapsedMs);

	// Usage direct du pattern fluide
	logger.Source("custom_file.cpp", 42, "CustomFunction")
		.Debug("Custom source metadata attached to this message");
}
```

## Exemple 6 : Gestion dynamique du niveau de log et activation

```cpp fragment
#include <NKLogger/NkLogger.h>
#include <NKCore/NkConfig.h>

class ConfigurableLogger {
public:
	void Initialize() {
		// Lecture de la configuration depuis fichier/env/CLI
		auto levelStr = nkentseu::core::Config::GetString("logging.level", "info");
		auto level = nkentseu::NkLogLevelFromString(levelStr);

		m_logger.SetLevel(level);
		m_logger.SetEnabled(nkentseu::core::Config::GetBool("logging.enabled", true));

		// Pattern configurable
		auto pattern = nkentseu::core::Config::GetString(
			"logging.pattern", nkentseu::NkLoggerFormatter::NK_DEFAULT_PATTERN);
		m_logger.SetPattern(pattern);
	}

	// Rechargement à chaud de la configuration
	void ReloadConfig() {
		Initialize();  // Re-lit et applique la nouvelle configuration
		m_logger.Info("Logging configuration reloaded");
	}

	void LogEvent(const nkentseu::NkString& event, int code) {
		// Filtrage précoce pour éviter tout overhead si logger désactivé
		if (!m_logger.IsEnabled()) {
			return;
		}

		// Logging conditionnel par niveau
		if (code >= 400) {
			m_logger.Error("Event {0} failed with code {1}", event, code);
		} else if (code >= 300) {
			m_logger.Warn("Event {0} warning: code {1}", event, code);
		} else {
			m_logger.Info("Event {0} succeeded (code {1})", event, code);
		}
	}

private:
	nkentseu::NkLogger m_logger{"ConfigurableModule"};
};
```

## Exemple 7 : Logger global singleton (pattern optionnel)

```cpp fragment
#include <NKLogger/NkLogger.h>
#include <NKMemory/NkSharedPtr.h>

namespace nkentseu {

	// Déclaration d'un logger global accessible partout
	NkLogger& GlobalLogger() {
		static NkLogger instance("Global");
		static bool initialized = false;

		if (!initialized) {
			// Configuration initiale du logger global
			auto consoleSink = memory::NkMakeShared<NkConsoleSink>();
			consoleSink->SetLevel(NkLogLevel::NK_LogLevel_Info);
			instance.AddSink(consoleSink);

			initialized = true;
		}

		return instance;
	}

} // namespace nkentseu

// Usage dans n'importe quel fichier du projet :
// nkentseu::GlobalLogger().Info("Global log message");
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. CHOIX DU STYLE DE LOGGING :
   - Formatage positionnel (Log(level, "msg {0}", args)) : recommandé pour le nouveau code
     → Type-safe, extensible via NkToString<T>, meilleure expérience IDE
   - Style printf (Logf(level, "msg %s", arg)) : pour migration legacy ou interop C
     → Attention aux mismatches format/args, moins de vérification compile-time
   - Stream-style (Log(level, "message")) : pour messages statiques ou pré-formatés
     → Performance maximale, aucun parsing de format

2. FILTRAGE PRÉCOCE POUR PERFORMANCE :
   - Toujours utiliser ShouldLog(level) avant un calcul coûteux
   - Les méthodes Log* font déjà ce filtrage, mais pas pour la construction d'args
   - Exemple : if (logger.ShouldLog(DEBUG)) { auto debug = Expensive(); logger.Debug(...); }

3. THREAD-SAFETY ET SYNCHRONISATION :
   - Toutes les méthodes publiques sont thread-safe via m_Mutex
   - Les sinks partagés doivent être thread-safe individuellement
   - Pour performance : envisager un logger asynchrone avec queue de messages

4. SANITIZATION UTF-8 ET SÉCURITÉ :
   - LogInternal() applique NkSanitizeLogText() pour éviter les injections
   - Caractères non-printables → espaces, accents → équivalents ASCII
   - Pour logs binaires : utiliser un sink dédié avec encodage hex/base64

5. GESTION DES MÉTADONNÉES DE SOURCE :
   - Source() est fluide : les métadonnées sont consommées au prochain Log*
   - Ne pas chaîner plusieurs Source() sans Log* intermédiaire
   - Pour macros : capturer __FILE__/__LINE__/__func__ au point d'appel

6. EXTENSIBILITÉ FUTURES :
   - Ajouter des méthodes virtuelles avec implémentation par défaut pour rétrocompatibilité
   - Pour breaking changes : créer NkLoggerV2 et migrer progressivement
   - Documenter clairement le contrat de chaque méthode dans les commentaires Doxygen

7. TESTING DES LOGGERS :
   - Utiliser NkMemorySink pour capturer les outputs en tests unitaires
   - Tester les cas limites : logger désactivé, sinks vides, niveaux filtrés
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
```
