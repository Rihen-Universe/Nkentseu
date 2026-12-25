<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLogLevel.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkLogLevel.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier définit les niveaux de log et utilitaires de conversion.
Il est conçu pour être utilisé dans tout le codebase avec une API cohérente.

## Exemple 1 : Utilisation basique des niveaux de log

**Compilés le 25/12/2026 : `../niveaux.cpp`** (sortie vérifiée par `../niveaux.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- Le namespace `nkentseu::logger` n'existe pas : les fonctions sont dans `nkentseu`. `GetCurrentLogLevel`, `LogTrace`, `Logger::SetGlobalLevel`, `ConfigGetString`, `LoggerConfig.h`, `NkLogEntry.h`, `NkConfig.h` (`core::Config`) n'existent pas ; `NKENTSEU_LOGGER_API_INLINE` n'est pas fait pour un type utilisateur.
- `assert`/`<cassert>`/`std::strcmp`/`std::getenv`/`std::string`/`printf`/`windows.h` sont retirés : les vérifications sont comptées, les chaînes se comparent par `NkString`, les sources de réglage sont des paramètres.
- Mesuré : `NkLogLevelToString` donne `warning` et `error` (noms longs), `NkLogLevelToShortString` donne `INF`, `WRN`, `ERR` ; le code ANSI fait 5 caractères et commence par ESC ; les couleurs Windows de Info, Warn, Error valent 10, 14, 12. Le niveau `NK_LogLevel_Off` existe (valeur 7) et la page ne le cite pas.

```cpp fragment
#include <NKLogger/NkLogLevel.h>

void ProcessData() {
	using namespace nkentseu::logger;

	// Logging à différents niveaux selon la sévérité
	NkLogLevelToString(NkLogLevel::NK_LogLevel_Debug);    // "debug"
	NkLogLevelToShortString(NkLogLevel::NK_LogLevel_Info); // "INF"

	// Vérification rapide avant logging coûteux
	if (NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Trace, GetCurrentLogLevel())) {
		LogTrace("Entry point with params: %p", this);
	}
}
```

## Exemple 2 : Parsing de configuration utilisateur

```cpp fragment
#include <NKLogger/NkLogLevel.h>
#include <NKLogger/LoggerConfig.h>

bool LoadLoggingConfig(const char* configPath) {
	using namespace nkentseu::logger;

	// Lecture depuis fichier JSON/XML/INI
	const char* levelStr = ConfigGetString(configPath, "logging.level", "info");

	// Conversion robuste avec fallback sécurisé
	NkLogLevel level = NkStringToLogLevel(levelStr);  // "warn" → NK_LogLevel_Warn

	// Validation et application
	if (level != NkLogLevel::NK_LogLevel_Info) {  // Vérification valeur par défaut
		Logger::SetGlobalLevel(level);
		Logger::Log(NkLogLevel::NK_LogLevel_Info, "Log level set to: %s",
				   NkLogLevelToString(level));
	}

	return true;
}
```

## Exemple 3 : Affichage console coloré multiplateforme

```cpp fragment
#include <NKLogger/NkLogLevel.h>
#include <NKPlatform/NkPlatformDetect.h>

#ifdef NKENTSEU_PLATFORM_WINDOWS
	#include <windows.h>
#endif

void ConsoleLog(nkentseu::logger::NkLogLevel level, const char* message) {
	using namespace nkentseu::logger;

	#ifdef NKENTSEU_PLATFORM_WINDOWS
		// Windows Console : utilisation des attributs de couleur natifs
		HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
		WORD color = NkLogLevelToWindowsColor(level);
		SetConsoleTextAttribute(hConsole, color);
		printf("[%s] %s\n", NkLogLevelToShortString(level), message);
		SetConsoleTextAttribute(hConsole, 0x07);  // Reset to default
	#else
		// Unix/Linux/macOS : utilisation des séquences ANSI
		const char* color = NkLogLevelToANSIColor(level);
		printf("%s[%s] %s\033[0m\n", color,
			   NkLogLevelToShortString(level), message);
	#endif
}
```

## Exemple 4 : Filtrage dynamique dans un backend de logging

```cpp fragment
#include <NKLogger/NkLogLevel.h>
#include <NKLogger/NkLogEntry.h>

class LogFilter {
public:
	// Constructeur avec seuil configurable
	LogFilter(nkentseu::logger::NkLogLevel minLevel)
		: m_minLevel(minLevel) {}

	// Méthode de filtrage optimisée
	NKENTSEU_LOGGER_API_INLINE bool ShouldLog(nkentseu::logger::NkLogLevel entryLevel) const {
		return nkentseu::logger::NkLogLevelIsEnabled(entryLevel, m_minLevel);
	}

	// Mise à jour dynamique du seuil (thread-safe à gérer en externe)
	void SetMinLevel(nkentseu::logger::NkLogLevel level) {
		m_minLevel = level;
	}

	nkentseu::logger::NkLogLevel GetMinLevel() const {
		return m_minLevel;
	}

private:
	nkentseu::logger::NkLogLevel m_minLevel;
};

// Utilisation
void ProcessLogBatch(const NkLogEntry* entries, size_t count, LogFilter& filter) {
	for (size_t i = 0; i < count; ++i) {
		if (filter.ShouldLog(entries[i].level)) {
			ForwardToBackend(entries[i]);  // Seulement si niveau suffisant
		}
	}
}
```

## Exemple 5 : Tests unitaires des conversions

```cpp fragment
#include <NKLogger/NkLogLevel.h>
#include <cassert>
#include <cstring>

void TestNkLogLevelConversions() {
	using namespace nkentseu::logger;

	// Test round-trip : enum → string → enum
	assert(NkStringToLogLevel(NkLogLevelToString(NkLogLevel::NK_LogLevel_Error))
		   == NkLogLevel::NK_LogLevel_Error);

	// Test insensibilité à la casse
	assert(NkStringToLogLevel("WARNING") == NkLogLevel::NK_LogLevel_Warn);
	assert(NkStringToLogLevel("warning") == NkLogLevel::NK_LogLevel_Warn);
	assert(NkStringToLogLevel("WaRnInG") == NkLogLevel::NK_LogLevel_Warn);

	// Test des alias
	assert(NkStringToLogLevel("warn") == NkLogLevel::NK_LogLevel_Warn);
	assert(NkStringToLogLevel("warning") == NkLogLevel::NK_LogLevel_Warn);

	// Test format court
	assert(std::strcmp(NkLogLevelToShortString(NkLogLevel::NK_LogLevel_Critical), "CRT") == 0);
	assert(NkShortStringToLogLevel("FTL") == NkLogLevel::NK_LogLevel_Fatal);

	// Test valeur par défaut (fail-safe)
	assert(NkStringToLogLevel(nullptr) == NkLogLevel::NK_LogLevel_Info);
	assert(NkStringToLogLevel("invalid_level") == NkLogLevel::NK_LogLevel_Info);
	assert(NkShortStringToLogLevel("XYZ") == NkLogLevel::NK_LogLevel_Info);

	// Test fonction inline de filtrage
	assert(NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Error, NkLogLevel::NK_LogLevel_Warn) == true);
	assert(NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Debug, NkLogLevel::NK_LogLevel_Info) == false);
	assert(NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Info, NkLogLevel::NK_LogLevel_Info) == true);
}
```

## Exemple 6 : Intégration avec système de configuration hiérarchique

```cpp fragment
#include <NKLogger/NkLogLevel.h>
#include <NKCore/NkConfig.h>

class LoggerConfig {
public:
	// Chargement avec priorités : CLI > Env > File > Default
	static nkentseu::logger::NkLogLevel ResolveLogLevel(const char* moduleName) {
		using namespace nkentseu::logger;

		// 1. Override en ligne de commande (plus haute priorité)
		const char* cliLevel = nkentseu::core::Config::GetCommandLineArg("--log-level");
		if (cliLevel) {
			return NkStringToLogLevel(cliLevel);
		}

		// 2. Variable d'environnement module-spécifique
		char envVar[64];
		nkentseu::NkSnprintf(envVar, sizeof(envVar), "NK_LOG_%s", moduleName);
		const char* envLevel = std::getenv(envVar);
		if (envLevel) {
			return NkStringToLogLevel(envLevel);
		}

		// 3. Variable d'environnement globale
		const char* globalEnv = std::getenv("NK_LOG_LEVEL");
		if (globalEnv) {
			return NkStringToLogLevel(globalEnv);
		}

		// 4. Fichier de configuration
		const char* fileLevel = nkentseu::core::Config::GetString(
			"logging.modules." + std::string(moduleName) + ".level", "info");
		if (fileLevel) {
			return NkStringToLogLevel(fileLevel);
		}

		// 5. Valeur par défaut du système
		return NkLogLevel::NK_LogLevel_Info;
	}
};
```

NOTES DE MAINTENANCE ET EXTENSIBILITÉ
```cpp fragment
1. AJOUT D'UN NOUVEAU NIVEAU DE LOG :
   - Ajouter l'entrée dans l'enum NkLogLevel avec valeur numérique appropriée
   - Mettre à jour TOUS les switch dans NkLogLevel.cpp (5 fonctions)
   - Ajouter la documentation Doxygen pour le nouveau niveau
   - Mettre à jour les exemples et tests unitaires
   - Vérifier la rétrocompatibilité ABI si bibliothèque partagée

2. PERSONNALISATION DES COULEURS :
   - Les fonctions NkLogLevelToANSIColor/WindowsColor peuvent être surchargées
	 via des callbacks si nécessaire pour des thèmes personnalisés
   - Conserver les valeurs par défaut pour la cohérence cross-projet

3. OPTIMISATIONS FUTURES :
   - Envisager une table de lookup constexpr pour NkLogLevelToString en C++17+
   - Ajouter NkLogLevelToANSIColorBold() pour emphasis visuel optionnel
   - Support des couleurs 24-bit (truecolor) pour terminaux compatibles

4. INTERNATIONALISATION :
   - Les chaînes retournées sont en anglais pour cohérence technique
   - Pour une UI localisée, utiliser une couche de traduction séparée
   - Ne pas modifier les retours de ces fonctions pour éviter de casser le parsing

5. THREAD-SAFETY :
   - Toutes les fonctions sont stateless et thread-safe par conception
   - Les chaînes retournées pointent vers du stockage statique en lecture seule
   - Aucune synchronisation nécessaire pour l'appel concurrent
```
