<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLoggerFormatter.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkLoggerFormatter.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit le système de formatage des logs avec patterns.
Il combine la simplicité du style spdlog avec la puissance de NkFormat.

## Exemple 1 : Usage basique avec pattern par défaut

**Compilés le 25/12/2026 : `../formateur.cpp`** (sortie vérifiée par `../formateur.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `Console::WriteLine`, `Console::WriteColored`, `NkLogSink`/`Emit`/`FileOutput` (exemple 3, la base est `NkISink`), `NKCore/NkFormat.h` avec `{1:hex}` (exemple 4), `core::Config` (exemple 5), `ProcessLogOutput` (exemple 7) n'existent pas : `NkPrintln`, `NkString::Format` (printf), des paramètres.
- Exemple 6 : `FormatToken` est PROTÉGÉE et NON virtuelle ; la surcharger avec `override` ne compile pas, et `NkPatternToken::Type::NK_PatternToken_Message` n'est pas utilisable ainsi. L'exemple compose le préfixe dans le message avant `Format`.
- DÉFAUT DU CODE (`%f` CORRIGÉ le 26/12/2026 en `%F` ; le `Z` AUSSI : un `Z` placé juste après l'heure dans le motif convertit la date et l'heure en UTC) : `NK_JSON_PATTERN` et `NK_DETAILED_PATTERN` écrivaient la fonction avec `%f`, qui est la fraction de MICROSECONDES (la fonction est `%F`) : le champ `"function"` du JSON contient `123000`. Banc : `doc_exemples/banc_defaut_motif_json.cpp`. Le champ `"time"` du JSON se termine par `Z` (UTC) mais porte l'heure LOCALE de la machine (15:30:45 pour 14:30:45 UTC en heure d'hiver française).
- Les motifs avec date (`%Y`, `%H`...) sont lus à l'heure locale : l'exemple ne les compare pas ; `NK_DEFAULT_PATTERN` est `[%Y-%m-%d %H:%M:%S.%e] [%L] [%n] [%t] -> %v`, `NK_SIMPLE_PATTERN` `%v`, `NK_SHORT_PATTERN` `%H:%M:%S %L %v`. Les accolades `{0}` d'un motif restent littérales. `%l` donne le niveau long (`info`), `%L` le court (`INF`), `%t` l'identifiant du fil, `%n` le nom du logger, `%s` le fichier, `%#` la ligne.

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>

void LogStartup() {
	// Formateur avec pattern par défaut
	nkentseu::NkLoggerFormatter fmt;  // Pattern : "[%Y-%m-%d %H:%M:%S.%e] [%L] [%n] [%t] -> %v"

	// Message simple
	nkentseu::NkLogMessage msg(nkentseu::NkLogLevel::NK_LogLevel_Info, "Application v2.1.0 started");
	nkentseu::NkString output = fmt.Format(msg);

	// Résultat : [2024-01-15 14:30:45.123] [INF] [default] [12345] -> Application v2.1.0 started
	Console::WriteLine(output);
}
```

## Exemple 2 : Pattern personnalisé avec couleurs console

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>

void SetupColoredLogging() {
	// Pattern avec marqueurs de couleur autour du niveau de log
	// %^ = début couleur, %$ = fin couleur, %L = niveau court
	nkentseu::NkLoggerFormatter coloredFmt("[%^%L%$] %v");

	nkentseu::NkLogMessage info(nkentseu::NkLogLevel::NK_LogLevel_Info, "Server listening on port 8080");
	nkentseu::NkLogMessage error(nkentseu::NkLogLevel::NK_LogLevel_Error, "Database connection failed");

	// Formatage avec couleurs ANSI (pour terminaux compatibles)
	nkentseu::NkString infoOut = coloredFmt.Format(info, true);
	nkentseu::NkString errorOut = coloredFmt.Format(error, true);

	// Sortie : [INF] Server... (vert) et [ERR] Database... (rouge)
	Console::WriteColored(infoOut);
	Console::WriteColored(errorOut);
}
```

## Exemple 3 : Formatage JSON pour ingestion dans système de métriques

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>
#include <NKLogger/NkLogSink.h>

class JsonLogSink : public nkentseu::NkLogSink {
public:
	JsonLogSink() : m_formatter(nkentseu::NkLoggerFormatter::NK_JSON_PATTERN) {}

	void Emit(const nkentseu::NkLogMessage& message) override {
		// Formatage en JSON structuré
		nkentseu::NkString json = m_formatter.Format(message, false);  // Pas de couleurs en JSON

		// Écriture vers fichier ou réseau
		m_output.Write(json.CStr(), json.Length());
	}

private:
	nkentseu::NkLoggerFormatter m_formatter;
	FileOutput m_output;
};

// Pattern JSON généré :
// {"time":"2024-01-15T14:30:45.123Z","level":"info","thread":12345,
//  "logger":"nkentseu.network","file":"server.cpp","line":42,
//  "function":"HandleRequest","message":"Connection established"}
```

## Exemple 4 : Formatage positionnel avancé via NkFormat dans les littéraux

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>
#include <NKCore/NkFormat.h>

void LogWithDynamicContent() {
	// Le pattern peut contenir des littéraux formatés via NkFormat
	// Note : le parsing du pattern ne résout pas {0}, c'est du texte littéral
	// Pour du formatage dynamique, construire le message avec NkFormat d'abord

	int errorCode = 404;
	const char* resource = "/api/users";

	// Formatage du message avec NkFormat AVANT création du NkLogMessage
	nkentseu::NkString dynamicMsg = nkentseu::NkFormat(
		"Resource {0} not found (error {1:hex})",
		resource,
		errorCode
	);

	nkentseu::NkLogMessage msg(nkentseu::NkLogLevel::NK_LogLevel_Warn, dynamicMsg, "HttpHandler");
	nkentseu::NkLoggerFormatter fmt("[%L] %v");

	nkentseu::NkString output = fmt.Format(msg);
	// Résultat : [WRN] Resource /api/users not found (error 194)
}
```

## Exemple 5 : Changement dynamique de pattern à runtime (configuration)

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>
#include <NKCore/NkConfig.h>

class ConfigurableLogger {
public:
	void Initialize() {
		// Lecture du pattern depuis configuration
		const char* pattern = nkentseu::core::Config::GetString(
			"logging.pattern",
			nkentseu::NkLoggerFormatter::NK_DEFAULT_PATTERN
		);

		m_formatter.SetPattern(pattern);

		// Lecture de l'option couleurs
		m_useColors = nkentseu::core::Config::GetBool(
			"logging.console.colors",
			true  // Défaut : couleurs activées
		);
	}

	void Log(nkentseu::NkLogLevel level, const char* message) {
		nkentseu::NkLogMessage msg(level, message);
		nkentseu::NkString output = m_formatter.Format(msg, m_useColors);
		Console::WriteLine(output);
	}

	// Permet de recharger la configuration sans redémarrage
	void ReloadConfig() {
		Initialize();  // Re-lit pattern et options
	}

private:
	nkentseu::NkLoggerFormatter m_formatter;
	bool m_useColors = true;
};
```

## Exemple 6 : Héritage pour formatage personnalisé

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>

namespace myapp {
namespace logging {

	// Formateur dérivé pour ajouter un préfixe d'application
	class AppFormatter : public nkentseu::NkLoggerFormatter {
	public:
		AppFormatter(const nkentseu::NkString& appPrefix)
			: nkentseu::NkLoggerFormatter()
			, m_appPrefix(appPrefix) {}

	protected:
		// Surcharge du formatage des tokens MESSAGE pour préfixage
		void FormatToken(
			const nkentseu::NkPatternToken& token,
			const nkentseu::NkLogMessage& message,
			bool useColors,
			nkentseu::NkString& result
		) override {
			if (token.type == nkentseu::NkPatternToken::Type::NK_PatternToken_Message) {
				// Ajout du préfixe d'application avant le message
				result += "[";
				result += m_appPrefix;
				result += "] ";
				result += message.message;
			} else {
				// Délégation au comportement par défaut pour les autres tokens
				nkentseu::NkLoggerFormatter::FormatToken(
					token, message, useColors, result);
			}
		}

	private:
		nkentseu::NkString m_appPrefix;
	};

} // namespace logging
} // namespace myapp

// Usage :
// myapp::logging::AppFormatter fmt("MyApp");
// fmt.Format(msg) → "[MyApp] Message original"
```

## Exemple 7 : Performance - Pré-allocation et réutilisation

```cpp fragment
#include <NKLogger/NkLoggerFormatter.h>

void HighFrequencyLogging() {
	// Création unique du formateur (parsing pattern une seule fois)
	static nkentseu::NkLoggerFormatter fmt("[%L] %v");

	// Buffer de résultat réutilisé pour éviter les allocations
	static nkentseu::NkString outputBuffer;
	outputBuffer.Clear();

	// Boucle de logging haute fréquence
	for (int i = 0; i < 10000; ++i) {
		nkentseu::NkLogMessage msg(
			nkentseu::NkLogLevel::NK_LogLevel_Debug,
			nkentseu::NkString::Format("Iteration %d", i)
		);

		// Formatage dans le buffer réutilisé
		outputBuffer = fmt.Format(msg, false);

		// Traitement du résultat (écriture, envoi réseau, etc.)
		ProcessLogOutput(outputBuffer);
	}
}

// Bonnes pratiques :
// - Réutiliser NkLoggerFormatter : parsing pattern = coût O(n) une fois
// - Réutiliser NkString de sortie : évite allocations heap en boucle
// - Désactiver couleurs si non nécessaires : évite concaténation de séquences ANSI
```

NOTES DE MAINTENANCE ET EXTENSIBILITÉ
```cpp fragment
1. AJOUT D'UN NOUVEAU TOKEN DE PATTERN :
   - Ajouter l'entrée dans NkPatternToken::Type avec valeur unique
   - Implémenter le cas correspondant dans ParsePattern() (détection du %)
   - Implémenter le cas dans FormatToken() (extraction valeur depuis NkLogMessage)
   - Documenter le nouveau token dans la table d'équivalence Doxygen
   - Ajouter un test unitaire pour validation du parsing et du formatage

2. PERSONNALISATION DES COULEURS :
   - GetANSIColor() délègue à NkLogLevelToANSIColor() pour cohérence
   - Pour des thèmes personnalisés : surcharger via classe dérivée
   - Conserver les codes par défaut pour compatibilité cross-projet

3. SUPPORT DE NOUVELLES PLATEFORMES DE CONSOLE :
   - Les codes ANSI sont standards pour Unix/Linux/macOS
   - Pour Windows : le backend console doit convertir ANSI → Win32 API
   - Envisager un NkConsoleColorHelper pour abstraction multiplateforme

4. OPTIMISATIONS FUTURES :
   - Pré-compiler les patterns fréquents en bytecode pour formatage plus rapide
   - Ajouter un mode "fast path" pour patterns simples (%v uniquement)
   - Support du formatage positionnel {0} directement dans les patterns (fusion NkFormat)

5. SÉCURITÉ DES PATTERNS UTILISATEUR :
   - Le parser est robuste aux patterns mal formés (fallback littéral)
   - Pas d'exécution de code : les tokens sont purement déclaratifs
   - Limiter la longueur maximale de pattern pour éviter DoS par parsing
```
