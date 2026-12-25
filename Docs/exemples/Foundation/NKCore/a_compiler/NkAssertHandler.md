<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkAssertHandler.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/Assert/NkAssertHandler.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit le gestionnaire global pour le système d'assertions.

## Exemple 1 : Configuration de base au démarrage de l'application

**Compilés le 25/12/2026 : `../assertions.cpp`** (sortie vérifiée par `../assertions.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Exemple complet partagé avec NkAssert et NkAssertion : `assertions.cpp` (sections `reglage`, `modules`, `chaine`, `macro`). Le gestionnaire installé rend toujours « continuer » ou « ignorer » : un gestionnaire qui rend « abandonner » ferait réellement arrêter le programme (`::abort()`), ce que l'exemple ne provoque jamais.
`std::unordered_map`, `std::string`, `std::vector`, `fprintf`, `std::abort`, `NK_FOUNDATION_LOG_CRITICAL` et `NKCore/NkFoundationLog.h` des fragments sont remplacés (bibliothèque standard interdite). `NkAssertHandler::GetCallback`/`SetCallback`/`HandleAssertion` sont statiques ; `SetCallback(nullptr)` rétablit le gestionnaire par défaut, qu'il ne faut pas exercer dans un test.
Le chemin du fichier (`info.file`) est un chemin absolu de la machine de construction : n'en fais pas la clé d'une politique ; l'exemple lit le module dans le message.

```cpp fragment
#include "NKCore/Assert/NkAssertHandler.h"
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkFoundationLog.h"

// Handler debug : breakpoint + logging
nkentseu::NkAssertAction DebugCallback(const nkentseu::NkAssertionInfo& info) {
	NK_FOUNDATION_LOG_ERROR(
		"[DEBUG ASSERT] %s\n  at %s:%d in %s\n  message: %s",
		info.expression,
		info.file,
		info.line,
		info.function,
		info.message ? info.message : "(none)"
	);
	// Break into debugger for immediate inspection
	return nkentseu::NkAssertAction::NK_AssertAction_Break;
}

// Handler release : logging + abort contrôlé
nkentseu::NkAssertAction ReleaseCallback(const nkentseu::NkAssertionInfo& info) {
	NK_FOUNDATION_LOG_CRITICAL(
		"[RELEASE ASSERT] %s failed at %s:%d - ABORTING",
		info.expression,
		info.file,
		info.line
	);
	// Abort to avoid corrupted state propagation
	return nkentseu::NkAssertAction::NK_AssertAction_Abort;
}

// Configuration conditionnelle au démarrage
void InitializeAssertionSystem() {
	#if defined(NKENTSEU_DEBUG)
		nkentseu::NkAssertHandler::SetCallback(DebugCallback);
		NK_FOUNDATION_LOG_INFO("Assertions: Debug mode with breakpoint handler");
	#else
		nkentseu::NkAssertHandler::SetCallback(ReleaseCallback);
		NK_FOUNDATION_LOG_INFO("Assertions: Release mode with abort handler");
	#endif
}
```

## Exemple 2 : Handler personnalisé avec filtrage par module

```cpp fragment
#include "NKCore/Assert/NkAssertHandler.h"
#include <unordered_map>
#include <string>

// Registry de configuration par module
class AssertModuleConfig {
public:
	// Définir la politique pour un module spécifique
	static void SetModulePolicy(const char* moduleName, nkentseu::NkAssertAction policy) {
		GetPolicyMap()[moduleName] = policy;
	}

	// Handler qui applique les politiques par module
	static nkentseu::NkAssertAction ModuleAwareCallback(const nkentseu::NkAssertionInfo& info) {
		auto& policies = GetPolicyMap();

		// Recherche de politique spécifique au module/fichier
		std::string key = ExtractModuleName(info.file);
		auto it = policies.find(key);

		if (it != policies.end()) {
			// Politique explicite : appliquer directement
			if (it->second == nkentseu::NkAssertAction::NK_AssertAction_Ignore) {
				return nkentseu::NkAssertAction::NK_AssertAction_Ignore;
			}
			// Autres politiques : logging + action
			LogWithPolicy(info, it->second);
			return it->second;
		}

		// Fallback vers handler par défaut
		return nkentseu::NkAssertHandler::DefaultCallback(info);
	}

private:
	static std::unordered_map<std::string, nkentseu::NkAssertAction>& GetPolicyMap() {
		static std::unordered_map<std::string, nkentseu::NkAssertAction> policies;
		return policies;
	}

	static std::string ExtractModuleName(const nk_char* filePath) {
		// Extraction simplifiée : nom du dossier parent du fichier
		// Implémentation réelle : parser de chemin cross-platform
		return "unknown";
	}

	static void LogWithPolicy(const nkentseu::NkAssertionInfo& info, nkentseu::NkAssertAction policy) {
		// Logging adapté à la politique...
	}
};

// Configuration des modules au démarrage
void SetupModulePolicies() {
	using namespace nkentseu;

	// Module expérimental : ignorer les assertions non-critiques
	AssertModuleConfig::SetModulePolicy("Experimental", NkAssertAction::NK_AssertAction_Continue);

	// Module critique : toujours abort sur échec
	AssertModuleConfig::SetModulePolicy("Security", NkAssertAction::NK_AssertAction_Abort);

	// Installer le handler module-aware
	NkAssertHandler::SetCallback(AssertModuleConfig::ModuleAwareCallback);
}
```

## Exemple 3 : Chaînage de handlers pour logging multiple

```cpp fragment
#include "NKCore/Assert/NkAssertHandler.h"
#include "NKCore/NkFoundationLog.h"

// Handler qui loggue vers plusieurs destinations
class MultiLoggerAssertHandler {
public:
	// Enregistrer un handler dans la chaîne
	static void AddHandler(nkentseu::NkAssertCallback handler) {
		if (handler) {
			GetHandlerChain().push_back(handler);
		}
	}

	// Callback principal qui invoque toute la chaîne
	static nkentseu::NkAssertAction ChainCallback(const nkentseu::NkAssertionInfo& info) {
		nkentseu::NkAssertAction finalAction = nkentseu::NkAssertAction::NK_AssertAction_Continue;

		// Invoquer chaque handler de la chaîne
		for (auto handler : GetHandlerChain()) {
			if (handler) {
				auto action = handler(info);
				// Dernière action non-CONTINUE devient l'action finale
				if (action != nkentseu::NkAssertAction::NK_AssertAction_Continue) {
					finalAction = action;
				}
			}
		}

		return finalAction;
	}

private:
	static std::vector<nkentseu::NkAssertCallback>& GetHandlerChain() {
		static std::vector<nkentseu::NkAssertCallback> chain;
		return chain;
	}
};

// Handlers individuels pour différentes destinations
nkentseu::NkAssertAction ConsoleLogger(const nkentseu::NkAssertionInfo& info) {
	fprintf(stderr, "[ASSERT] %s:%d: %s\n", info.file, info.line, info.expression);
	return nkentseu::NkAssertAction::NK_AssertAction_Continue;  // Continuer vers next handler
}

nkentseu::NkAssertAction FileLogger(const nkentseu::NkAssertionInfo& info) {
	// Append to assertion log file...
	return nkentseu::NkAssertAction::NK_AssertAction_Continue;
}

nkentseu::NkAssertAction DebuggerHandler(const nkentseu::NkAssertionInfo& info) {
	#if defined(NKENTSEU_DEBUG)
		NKENTSEU_DEBUGBREAK();
		return nkentseu::NkAssertAction::NK_AssertAction_Break;
	#else
		return nkentseu::NkAssertAction::NK_AssertAction_Continue;
	#endif
}

// Installation de la chaîne de handlers
void SetupChainedHandlers() {
	using namespace nkentseu;

	// Ajouter les handlers dans l'ordre d'exécution
	MultiLoggerAssertHandler::AddHandler(ConsoleLogger);
	MultiLoggerAssertHandler::AddHandler(FileLogger);
	MultiLoggerAssertHandler::AddHandler(DebuggerHandler);

	// Installer le callback chaîne comme handler global
	NkAssertHandler::SetCallback(MultiLoggerAssertHandler::ChainCallback);
}
```

## Exemple 4 : Macro NK_ASSERT avec intégration du handler

```cpp fragment
#include "NKCore/Assert/NkAssertHandler.h"
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkBuiltin.h"

// Macro principale d'assertion du framework
#define NK_ASSERT(expr, msg) \
do { \
	if (!(expr)) { \
		/\* Capture du contexte d'assertion *\/ \
		nkentseu::NkAssertionInfo info; \
		info.expression = #expr; \
		info.message = msg; \
		info.file = NKENTSEU_BUILTIN_FILE; \
		info.line = static_cast<nkentseu::nk_int32>(NKENTSEU_BUILTIN_LINE); \
		info.function = NKENTSEU_BUILTIN_FUNCTION; \
		\
		/\* Invocation du handler global *\/ \
		nkentseu::NkAssertAction action = \
			nkentseu::NkAssertHandler::HandleAssertion(info); \
		\
		/\* Exécution de l'action retournée *\/ \
		switch (action) { \
			case nkentseu::NkAssertAction::NK_AssertAction_Break: \
				NKENTSEU_DEBUGBREAK(); \
				break; \
			case nkentseu::NkAssertAction::NK_AssertAction_Abort: \
				std::abort(); \
				break; \
			case nkentseu::NkAssertAction::NK_AssertAction_Continue: \
			case nkentseu::NkAssertAction::NK_AssertAction_Ignore: \
			case nkentseu::NkAssertAction::NK_AssertAction_Ignore_All: \
				/\* Continuer l'exécution *\/ \
				break; \
		} \
	} \
} while (0)

// Variante "soft" qui ne peut pas abort (pour code non-critique)
#define NK_VERIFY(expr, msg) \
do { \
	if (!(expr)) { \
		nkentseu::NkAssertionInfo info{#expr, msg, NKENTSEU_BUILTIN_FILE, \
			static_cast<nkentseu::nk_int32>(NKENTSEU_BUILTIN_LINE), \
			NKENTSEU_BUILTIN_FUNCTION}; \
		\
		nkentseu::NkAssertAction action = \
			nkentseu::NkAssertHandler::HandleAssertion(info); \
		\
		/\* Forcer CONTINUE même si handler retourne ABORT *\/ \
		if (action == nkentseu::NkAssertAction::NK_AssertAction_Abort) { \
			action = nkentseu::NkAssertAction::NK_AssertAction_Continue; \
		} \
		\
		if (action == nkentseu::NkAssertAction::NK_AssertAction_Break) { \
			NKENTSEU_DEBUGBREAK(); \
		} \
	} \
} while (0)

// Usage
void ProcessData(void* buffer, size_t size) {
	// Assertion critique : peut abort en release
	NK_ASSERT(buffer != nullptr, "Buffer pointer must be valid");

	// Vérification non-critique : continue toujours
	NK_VERIFY(size <= MAX_BUFFER_SIZE, "Buffer size may cause issues");

	// ... traitement ...
}
```

## Exemple 5 : Tests unitaires avec mock du handler d'assertions

```cpp fragment
#include "NKCore/Assert/NkAssertHandler.h"
#include <vector>
#include <memory>

// Fixture pour tests d'assertions
class AssertTestFixture {
public:
	// Sauvegarder le handler original avant test
	void SetUp() {
		m_originalCallback = nkentseu::NkAssertHandler::GetCallback();
		m_capturedAssertions.clear();
	}

	// Restaurer le handler original après test
	void TearDown() {
		nkentseu::NkAssertHandler::SetCallback(m_originalCallback);
	}

	// Installer un mock handler qui capture les assertions
	void EnableCapture() {
		nkentseu::NkAssertHandler::SetCallback(
			[](const nkentseu::NkAssertionInfo& info) -> nkentseu::NkAssertAction {
				GetCapturedList().push_back(info);
				// Retourner CONTINUE pour ne pas interrompre le test
				return nkentseu::NkAssertAction::NK_AssertAction_Continue;
			}
		);
	}

	// Vérifier qu'une assertion spécifique a été déclenchée
	bool WasAssertionTriggered(const char* expectedExpr) const {
		for (const auto& info : m_capturedAssertions) {
			if (info.expression && strcmp(info.expression, expectedExpr) == 0) {
				return true;
			}
		}
		return false;
	}

	// Obtenir le nombre d'assertions capturées
	size_t GetAssertionCount() const {
		return m_capturedAssertions.size();
	}

	// Obtenir la dernière assertion capturée
	const nkentseu::NkAssertionInfo* GetLastAssertion() const {
		if (m_capturedAssertions.empty()) {
			return nullptr;
		}
		return &m_capturedAssertions.back();
	}

private:
	static std::vector<nkentseu::NkAssertionInfo>& GetCapturedList() {
		// Note: dans un vrai test, utiliser un membre d'instance
		// Ici simplifié pour l'exemple
		static std::vector<nkentseu::NkAssertionInfo> captured;
		return captured;
	}

	nkentseu::NkAssertCallback m_originalCallback;
	std::vector<nkentseu::NkAssertionInfo> m_capturedAssertions;
};

// Test unitaire exemple
bool Test_NullPointerAssertion() {
	AssertTestFixture fixture;
	fixture.SetUp();
	fixture.EnableCapture();

	// Code qui devrait déclencher une assertion
	void* nullPtr = nullptr;
	NK_ASSERT(nullPtr != nullptr, "Pointer should not be null");

	// Vérifications
	bool passed = fixture.WasAssertionTriggered("nullPtr != nullptr") &&
				 fixture.GetAssertionCount() == 1;

	fixture.TearDown();
	return passed;
}
```
