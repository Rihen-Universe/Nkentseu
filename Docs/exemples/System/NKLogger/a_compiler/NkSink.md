<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkSink.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/System/NKLogger/src/NKLogger/NkSink.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier définit l'interface de base pour les destinations de logging.
Il permet l'extensibilité via héritage pour supporter de nouveaux sinks.

## Exemple 1 : Implémentation minimaliste d'un sink console

**Compilés le 25/12/2026 : `../sink_perso.cpp`** (sortie vérifiée par `../sink_perso.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

- `<cstdio>`, `fopen/fprintf/fwrite/fflush/fclose`, `_commit/fsync`, `std::move`, `m_Formatter.get()`, `memory::MakeUnique`, `NkLogLevelFromString`, `core::Config`, gtest, `Logger::Log` ne sont pas utilisables : `NkPrintln`, `NkFile::AppendAllText`, `traits::NkMove`, `Get()`, `memory::NkMakeUnique`, `NkStringToLogLevel`, des réglages déjà lus.
- Les six fonctions virtuelles pures de `NkISink` sont `Log`, `Flush`, `SetFormatter`, `SetPattern`, `GetFormatter`, `GetPattern` : les exemples 2, 3 et 6 les remplaçaient par « ... autres overrides requis », ce qui laisse la classe abstraite (impossible à instancier) ; l'exemple compilé les écrit toutes.
- Exemple 5 : déclarer `ShouldLog(niveau, nom)` CACHE `ShouldLog(niveau)` de la base (même nom, autres paramètres) ; l'exemple donne un autre nom au pré-filtre. `message.Contains(NkString)` est ambigu (conversion vers `NkStringView`) : passer `CStr()` à `Find`.
- Un sink qui ne fournit aucun formateur (`GetFormatter()` rend `nullptr`) ne reçoit pas le motif du logger : le décorateur de l'exemple 6, bâti sur une console sans formateur posé, écrit le message sans le niveau. `NkSinkPtr` est un alias de `memory::NkSharedPtr<NkISink>`. Les accents sont retirés du texte par le logger avant d'arriver au sink.

```cpp fragment
#include <NKLogger/NkSink.h>
#include <NKLogger/NkLoggerFormatter.h>
#include <cstdio>

class ConsoleSink : public nkentseu::NkISink {
public:
	ConsoleSink() {
		SetName("console");
		SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Info);  // Défaut : info et plus grave
	}

	void Log(const nkentseu::NkLogMessage& message) override {
		// Filtrage par niveau
		if (!ShouldLog(message.level)) {
			return;
		}

		// Formatage si formatter configuré
		nkentseu::NkString output;
		if (auto* formatter = GetFormatter()) {
			output = formatter->Format(message, true);  // Avec couleurs
		} else {
			output = message.message;  // Fallback minimal
		}

		// Écriture vers stderr avec flush immédiat pour visibilité
		fprintf(stderr, "%s\n", output.CStr());
		fflush(stderr);
	}

	void Flush() override {
		// Console : flush immédiat dans Log(), rien de plus à faire
		fflush(stderr);
	}

	void SetFormatter(nkentseu::memory::NkUniquePtr<nkentseu::NkLoggerFormatter> formatter) override {
		m_Formatter = std::move(formatter);
	}

	void SetPattern(const nkentseu::NkString& pattern) override {
		m_Formatter = nkentseu::memory::MakeUnique<nkentseu::NkLoggerFormatter>(pattern);
	}

	nkentseu::NkLoggerFormatter* GetFormatter() const override {
		return m_Formatter.get();
	}

	nkentseu::NkString GetPattern() const override {
		return m_Formatter ? m_Formatter->GetPattern() : nkentseu::NkString{};
	}

private:
	nkentseu::memory::NkUniquePtr<nkentseu::NkLoggerFormatter> m_Formatter;
};

// Usage :
// auto sink = nkentseu::memory::NkMakeShared<ConsoleSink>();
// sink->SetPattern("[%^%L%$] %v");  // Pattern avec couleurs
// logger.AddSink(sink);
```

## Exemple 2 : Implémentation d'un sink fichier avec buffering

```cpp fragment
#include <NKLogger/NkSink.h>
#include <NKLogger/NkLoggerFormatter.h>
#include <NKThreading/NkMutex.h>
#include <cstdio>

class FileSink : public nkentseu::NkISink {
public:
	explicit FileSink(const nkentseu::NkString& filepath)
		: mFile(nullptr) {

		SetName(filepath);  // Utiliser le chemin comme nom identifiant
		SetLevel(nkentseu::NkLogLevel::NK_LogLevel_Trace);  // Tout logger par défaut

		// Ouverture du fichier en mode append
		mFile = fopen(filepath.CStr(), "a");
		if (!mFile) {
			// Gérer l'erreur : fallback vers stderr ou désactivation
			fprintf(stderr, "Failed to open log file: %s\n", filepath.CStr());
			SetEnabled(false);
		}
	}

	~FileSink() override {
		if (mFile) {
			fclose(mFile);
			mFile = nullptr;
		}
	}

	void Log(const nkentseu::NkLogMessage& message) override {
		if (!IsEnabled() || !ShouldLog(message.level) || !mFile) {
			return;
		}

		// Formatage thread-safe via mutex
		nkentseu::threading::NkScopedLock lock(mMutex);

		nkentseu::NkString output;
		if (auto* formatter = GetFormatter()) {
			output = formatter->Format(message, false);  // Pas de couleurs en fichier
		} else {
			output = message.message;
		}

		// Écriture avec vérification d'erreur
		if (fwrite(output.CStr(), 1, output.Length(), mFile) != output.Length()) {
			// Gérer l'erreur d'écriture (désactiver le sink pour éviter spam)
			SetEnabled(false);
		}
	}

	void Flush() override {
		if (!mFile) return;

		nkentseu::threading::NkScopedLock lock(mMutex);
		fflush(mFile);

		// Force flush OS pour persistance garantie
		#ifdef NKENTSEU_PLATFORM_WINDOWS
			_commit(_fileno(mFile));
		#else
			fsync(fileno(mFile));
		#endif
	}

	// ... autres overrides requis (SetFormatter, SetPattern, etc.) ...

private:
	FILE* mFile;
	mutable nkentseu::threading::NkMutex mMutex;  // Protection écriture concurrente
};
```

## Exemple 3 : Sink mémoire pour tests unitaires

```cpp fragment
#include <NKLogger/NkSink.h>
#include <NKContainers/Sequential/NkVector.h>

class MemorySink : public nkentseu::NkISink {
public:
	void Log(const nkentseu::NkLogMessage& message) override {
		if (!ShouldLog(message.level)) {
			return;
		}

		// Stockage brut du message pour inspection ultérieure
		m_Messages.PushBack(message);
	}

	void Flush() override {
		// Mémoire : pas de buffer à flush, no-op
	}

	// Accès aux messages pour assertions dans les tests
	const nkentseu::NkVector<nkentseu::NkLogMessage>& GetMessages() const {
		return m_Messages;
	}

	void Clear() {
		m_Messages.Clear();
	}

	// ... autres overrides requis ...

private:
	nkentseu::NkVector<nkentseu::NkLogMessage> m_Messages;
};

// Usage dans un test unitaire :
// TEST(LoggerTest, InfoLevelLogs) {
//     auto sink = nkentseu::memory::NkMakeShared<MemorySink>();
//     logger.AddSink(sink);
//
//     Logger::Log(nkentseu::NkLogLevel::NK_LogLevel_Info, "Test message");
//
//     const auto& messages = sink->GetMessages();
//     ASSERT_EQ(messages.Size(), 1);
//     EXPECT_EQ(messages[0].message, "Test message");
//     EXPECT_EQ(messages[0].level, nkentseu::NkLogLevel::NK_LogLevel_Info);
// }
```

## Exemple 4 : Configuration dynamique des sinks via fichier de config

```cpp fragment
#include <NKLogger/NkSink.h>
#include <NKCore/NkConfig.h>

nkentseu::NkSinkPtr CreateSinkFromConfig(const nkentseu::NkString& configSection) {
	using namespace nkentseu;

	// Lecture du type de sink depuis configuration
	NkString type = core::Config::GetString(configSection + ".type", "console");

	if (type == "console") {
		auto sink = memory::NkMakeShared<ConsoleSink>();
		sink->SetLevel(NkLogLevelFromString(
			core::Config::GetString(configSection + ".level", "info")));
		sink->SetPattern(core::Config::GetString(
			configSection + ".pattern", NkLoggerFormatter::NK_DEFAULT_PATTERN));
		return sink;

	} else if (type == "file") {
		NkString filepath = core::Config::GetString(
			configSection + ".filepath", "app.log");
		auto sink = memory::NkMakeShared<FileSink>(filepath);
		sink->SetLevel(NkLogLevelFromString(
			core::Config::GetString(configSection + ".level", "trace")));
		sink->SetPattern(core::Config::GetString(
			configSection + ".pattern", NkLoggerFormatter::NK_DETAILED_PATTERN));
		return sink;

	} else if (type == "null") {
		// Sink nul pour désactiver le logging sans retirer le sink
		return memory::NkMakeShared<NullSink>();
	}

	// Fallback : sink console par défaut
	return memory::NkMakeShared<ConsoleSink>();
}

// Usage au startup de l'application :
// auto sink1 = CreateSinkFromConfig("logging.sinks.console");
// auto sink2 = CreateSinkFromConfig("logging.sinks.file");
// Logger::AddSink(sink1);
// Logger::AddSink(sink2);
```

## Exemple 5 : Filtrage avancé avec ShouldLog personnalisé

```cpp fragment
#include <NKLogger/NkSink.h>

class SmartFilteredSink : public nkentseu::NkISink {
public:
	// Filtrage basé sur le nom du logger en plus du niveau
	bool ShouldLog(nkentseu::NkLogLevel level, const nkentseu::NkString& loggerName) const {
		// Toujours ignorer si sink désactivé ou niveau trop bas
		if (!IsEnabled() || level < m_Level) {
			return false;
		}

		// Filtrage par nom de logger (wildcard simple)
		if (!m_LoggerFilter.Empty() && !loggerName.StartsWith(m_LoggerFilter)) {
			return false;
		}

		// Filtrage par mot-clé dans le message (optionnel, coûteux)
		if (!m_KeywordFilter.Empty()) {
			// Note : ce filtrage nécessite d'accéder au message,
			// donc à faire dans Log() plutôt que ShouldLog()
			// Cette méthode reste un pré-filtre rapide
		}

		return true;
	}

	void Log(const nkentseu::NkLogMessage& message) override {
		// Pré-filtrage rapide
		if (!ShouldLog(message.level, message.loggerName)) {
			return;
		}

		// Filtrage avancé sur le contenu du message
		if (!m_KeywordFilter.Empty() && !message.message.Contains(m_KeywordFilter)) {
			return;
		}

		// ... écriture normale ...
	}

	void SetLoggerFilter(const nkentseu::NkString& prefix) {
		m_LoggerFilter = prefix;
	}

	void SetKeywordFilter(const nkentseu::NkString& keyword) {
		m_KeywordFilter = keyword;
	}

private:
	nkentseu::NkString m_LoggerFilter;   // Ex: "nkentseu.network.*"
	nkentseu::NkString m_KeywordFilter;  // Ex: "ERROR", "timeout"
};
```

## Exemple 6 : Composition de sinks avec décorateur

```cpp fragment
#include <NKLogger/NkSink.h>

// Décorateur qui ajoute un préfixe à tous les messages
class PrefixedSink : public nkentseu::NkISink {
public:
	PrefixedSink(nkentseu::NkSinkPtr inner, const nkentseu::NkString& prefix)
		: mInner(std::move(inner))
		, mPrefix(prefix) {
	}

	void Log(const nkentseu::NkLogMessage& message) override {
		if (!mInner || !mInner->ShouldLog(message.level)) {
			return;
		}

		// Création d'un message dérivé avec préfixe
		nkentseu::NkLogMessage prefixed = message;
		prefixed.message = mPrefix + prefixed.message;

		// Délégation au sink interne
		mInner->Log(prefixed);
	}

	void Flush() override {
		if (mInner) mInner->Flush();
	}

	// Délégation des autres méthodes au sink interne
	void SetFormatter(nkentseu::memory::NkUniquePtr<nkentseu::NkLoggerFormatter> f) override {
		if (mInner) mInner->SetFormatter(std::move(f));
	}
	// ... autres délégations ...

private:
	nkentseu::NkSinkPtr mInner;
	nkentseu::NkString mPrefix;
};

// Usage :
// auto baseSink = nkentseu::memory::NkMakeShared<ConsoleSink>();
// auto prefixed = nkentseu::memory::NkMakeShared<PrefixedSink>(baseSink, "[MYAPP] ");
// logger.AddSink(prefixed);
```

NOTES DE MAINTENANCE ET BONNES PRATIQUES
```cpp fragment
1. THREAD-SAFETY DES IMPLÉMENTATIONS :
   - NkISink n'impose pas de thread-safety : chaque dérivée doit gérer
   - Pour sinks partagés : utiliser nkentseu::threading::NkMutex interne
   - Alternative : logger asynchrone qui sérialise les appels vers les sinks

2. GESTION DES ERREURS D'ÉCRITURE :
   - Ne jamais propager d'exceptions depuis Log() (noexcept implicite)
   - En cas d'erreur I/O : désactiver le sink (SetEnabled(false)) pour éviter spam
   - Logger les erreurs de sink vers un fallback (stderr) si possible

3. PERFORMANCE DU FILTRAGE :
   - ShouldLog() doit être ultra-rapide : éviter les allocations, regex, etc.
   - Filtrage par niveau : comparaison d'entiers, O(1)
   - Filtrage par nom/mot-clé : à faire dans Log() si nécessaire, après ShouldLog()

4. GESTION MÉMOIRE DES FORMATTERS :
   - SetFormatter() prend ownership via NkUniquePtr : pas de copie
   - GetFormatter() retourne pointeur brut : ne pas delete, durée de vie liée au sink
   - Pour changer de pattern : SetPattern() recrée le formatter interne

5. EXTENSIBILITÉ FUTURES :
   - Ajouter des méthodes virtuelles avec implémentation par défaut pour rétrocompatibilité
   - Pour breaking changes : créer NkISinkV2 et migrer progressivement
   - Documenter clairement le contrat de chaque méthode dans les commentaires Doxygen

6. TESTING DES SINKS :
   - Utiliser MemorySink pour capturer les outputs en tests unitaires
   - Tester les cas limites : fichier plein, socket fermée, permissions refusées
   - Valider le thread-safety avec tests concurrents (TSan, helgrind, etc.)
```
