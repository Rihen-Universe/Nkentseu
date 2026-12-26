<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkConsoleSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/Sinks/NkConsoleSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit l'implémentation de sink pour sortie console avec couleurs.
Il combine détection automatique, multiplateforme et configuration flexible.

## Exemple 1 : Configuration basique avec couleurs automatiques

**Compilés le 25/12/2026 : `../console.cpp`** (sortie vérifiée par `../console.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `logger.Info(...)`, `NkLog::Instance()` et les cibles `core::Config::GetBool/GetString` (exemple 4), gtest et `EXPECT_*` (exemple 5) ne sont pas repris : un `NkLogger` local, des réglages déjà lus, `NkPrintln`.
- Exemple 6 : `SupportsColors()`, `GetColorCode()` et `GetResetCode()` sont PRIVÉES ; seul `IsColorEnabled()` est public (il dit ce qui est configuré, pas ce que le terminal supporte). Les « notes de maintenance » citent `RefreshColorSupport()` et `SetHyperlinkEnabled()`, qui n'existent pas.
- DÉFAUT DU CODE (CORRIGÉ le 26/12/2026 : un sink dont on a appelé `SetPattern` ou `SetFormatter` garde son motif ; un sink sans motif propre suit celui du logger) : `NkLogger::LogInternal` recopiait le motif du LOGGER dans le formateur de chaque sink avant chaque message ; `SetPattern` sur un sink ajouté à un logger est donc écrasé (le motif des exemples 1 à 4 est fixé aussi sur le logger). Banc : `doc_exemples/banc_defaut_motif_sink.cpp` (attendu `SINK: message`, mesuré `LOGGER: message`).
- Le motif par défaut contient l'heure et l'identifiant du fil : les exemples fixent un motif pour une sortie stable. Le sink console enlève les accents des messages.
- Les exemples écrivent avec les couleurs coupées et sans stderr : une sortie comparée ne peut pas dépendre du terminal ni de l'ordre entre stdout et stderr.

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>

void SetupConsoleLogging() {
	// Sink console avec détection automatique des couleurs
	auto consoleSink = nkentseu::memory::NkMakeShared<nkentseu::NkConsoleSink>();

	// Pattern avec marqueurs de couleur pour niveaux
	consoleSink->SetPattern("[%^%L%$] %v");

	// Ajout au logger global
	nkentseu::NkLog::Instance().AddSink(consoleSink);

	// Logging : couleurs appliquées si terminal supporté
	logger.Info("Application started");      // Vert
	logger.Warn("Low memory warning");        // Jaune
	logger.Error("Connection failed");        // Rouge
}
```

## Exemple 2 : Routage stderr pour séparation des flux shell

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>

void SetupSeparateErrorStream() {
	using namespace nkentseu;

	// Sink principal vers stdout avec couleurs
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(
		NkConsoleStream::NK_ConsoleStream_Out,  // Flux principal : stdout
		true                           // Couleurs activées
	);

	// Router les erreurs vers stderr pour capture séparée
	consoleSink->SetUseStderrForErrors(true);

	// Pattern différent pour erreurs si souhaité
	consoleSink->SetPattern("[%L] %v");

	NkLog::Instance().AddSink(consoleSink);

	// Usage shell :
	// ./app > output.log 2> errors.log
	// → Logs normaux dans output.log, erreurs dans errors.log
}
```

## Exemple 3 : Désactivation des couleurs pour logs parsables

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>

void SetupParsableConsoleOutput() {
	using namespace nkentseu;

	// Sink sans couleurs pour output machine-parsable
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(
		NkConsoleStream::NK_ConsoleStream_Out,
		false  // Désactiver les couleurs pour parsing facile
	);

	// Pattern simple sans marqueurs couleur
	consoleSink->SetPattern("%L: %v");

	NkLog::Instance().AddSink(consoleSink);

	// Output : "INFO: Application started" (sans codes ANSI)
	// Facile à parser avec grep, awk, etc.
}
```

## Exemple 4 : Configuration dynamique via environnement

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>
#include <NKCore/NkConfig.h>

void SetupEnvironmentAwareConsole() {
	using namespace nkentseu;

	// Lecture de la configuration depuis env/CLI
	bool enableColors = core::Config::GetBool("logging.console.colors", true);
	bool stderrForErrors = core::Config::GetBool("logging.console.stderrErrors", true);
	NkConsoleStream stream = core::Config::GetString("logging.console.stream", "stdout") == "stderr"
		? NkConsoleStream::NK_ConsoleStream_Err
		: NkConsoleStream::NK_ConsoleStream_Out;

	// Création avec configuration lue
	auto consoleSink = memory::NkMakeShared<NkConsoleSink>(stream, enableColors);
	consoleSink->SetUseStderrForErrors(stderrForErrors);
	consoleSink->SetPattern(core::Config::GetString("logging.console.pattern", "[%^%L%$] %v"));

	NkLog::Instance().AddSink(consoleSink);
}
```

## Exemple 5 : Testing avec vérification de sortie console

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>
#include <NKLogger/NkLogMessage.h>
#include <gtest/gtest.h>

// Note : tester la sortie console réelle est complexe
// Alternative : utiliser NkMemorySink pour capture en tests unitaires

TEST(NkConsoleSinkTest, BasicConfiguration) {
	using namespace nkentseu;

	// Test de configuration par défaut
	NkConsoleSink defaultSink;
	EXPECT_EQ(defaultSink.GetStream(), NkConsoleStream::NK_ConsoleStream_Out);
	EXPECT_TRUE(defaultSink.IsColorEnabled());
	EXPECT_TRUE(defaultSink.IsUsingStderrForErrors());

	// Test de configuration personnalisée
	NkConsoleSink customSink(NkConsoleStream::NK_ConsoleStream_Err, false);
	EXPECT_EQ(customSink.GetStream(), NkConsoleStream::NK_ConsoleStream_Err);
	EXPECT_FALSE(customSink.IsColorEnabled());
	EXPECT_TRUE(customSink.IsUsingStderrForErrors());

	// Test de modification dynamique
	customSink.SetColorEnabled(true);
	EXPECT_TRUE(customSink.IsColorEnabled());
}
```

## Exemple 6 : Détection et logging du support couleur

```cpp fragment
#include <NKLogger/Sinks/NkConsoleSink.h>

void LogColorSupportStatus() {
	using namespace nkentseu;

	NkConsoleSink consoleSink;

	// Vérification du support effectif des couleurs
	bool configured = consoleSink.IsColorEnabled();
	bool supported = consoleSink.SupportsColors();

	logger.Info("Console color support: configured={0}, supported={1}",
		configured ? "yes" : "no",
		supported ? "yes" : "no");

	if (configured && !supported) {
		logger.Warn("Colors configured but terminal does not support them");
	}
}
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. DÉTECTION DES COULEURS :
   - SupportsColors() met en cache le résultat après première vérification
   - Pour forcer re-vérification : recréer le sink ou ajouter méthode RefreshColorSupport()
   - Sur Windows : ENABLE_VIRTUAL_TERMINAL_PROCESSING doit être activé pour ANSI
   - Alternative Windows : utiliser SetWindowsColor() via Win32 API si ANSI non supporté

2. ROUTAGE STDOUT/STDERR :
   - m_UseStderrForErrors permet séparation logique sans changer m_Stream
   - Utile pour scripting shell : ./app > out.log 2> err.log
   - Attention : buffering différent entre stdout (line-buffered) et stderr (unbuffered)

3. SUPPORT ANDROID / LOGCAT :
   - Sur Android, toute sortie console est redirigée vers __android_log_print
   - Les codes ANSI sont ignorés : SetColorEnabled() n'a pas d'effet
   - Le tag logcat est dérivé de loggerName (tronqué à 23 caractères max)

4. THREAD-SAFETY DES ÉCRITURES CONSOLE :
   - Toutes les méthodes publiques acquièrent m_Mutex via NkScopedLock
   - fwrite/fputc sont thread-safe sur la plupart des implémentations C stdio
   - Pour garantie stricte : envisager mutex global console si écritures depuis multiples sinks

5. PERFORMANCE ET BUFFERING :
   - Flush automatique pour niveaux >= NK_LogLevel_Error pour visibilité immédiate
   - Pour haute fréquence : désactiver flush auto et appeler Flush() périodiquement
   - stdout est line-buffered par défaut, stderr est unbuffered : impact sur performance

6. COMPATIBILITÉ MULTIPLATEFORME :
   - ANSI : supporté sur la plupart des terminaux Unix/Linux/macOS modernes
   - Windows 10+ : nécessite ENABLE_VIRTUAL_TERMINAL_PROCESSING activé
   - Windows ancien : fallback vers SetConsoleTextAttribute via Win32 API
   - Android : redirection vers logcat, pas de support ANSI natif

7. EXTENSIBILITÉ FUTURES :
   - Support des hyperliens terminal : ajouter SetHyperlinkEnabled()
   - Progress bars/animations : ajouter méthode pour écriture sans newline
   - Couleurs 24-bit (truecolor) : étendre NkLogLevelToANSIColor pour codes RGB

8. TESTING ET VALIDATION :
   - Tester SupportsColors() dans différents environnements (TTY, pipe, file redirection)
   - Valider le routage stderr avec tests de redirection shell
   - Pour Android : tester via adb logcat pour vérification de sortie
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
```
