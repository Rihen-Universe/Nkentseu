<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkAssertion.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/Assert/NkAssertion.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit les types de base pour un système d'assertions flexible.

## Exemple 1 : Macro d'assertion personnalisée avec handler configurable

**Compilés le 25/12/2026 : `../assertions.cpp`** (sortie vérifiée par `../assertions.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Exemple complet partagé avec NkAssert et NkAssertHandler : `assertions.cpp` (sections `ignorer`, `metier`, `capture_usage`). `nkentseu::HandleAssertion` (fonction libre, fragments 1 et 2) n'existe pas : le point d'entrée est `NkAssertHandler::HandleAssertion`.
`BusinessAssertionInfo` dérivant de `NkAssertionInfo`, `ModuleLogger`, `GetCurrentTimestamp`, `IsCriticalError`, `std::unordered_set`, `std::vector`, `std::function` et `std::abort` des fragments n'existent pas ou sont interdits : le contexte métier est ici une composition (`InfoMetier`).
`NkAssertionInfo` est un agrégat de cinq champs (`expression`, `message`, `file`, `line`, `function`) qui s'initialise par accolades ; `NkAssertAction` a cinq valeurs : Continue, Break, Abort, Ignore, Ignore_All.

```cpp fragment
#include "NKCore/Assert/NkAssertion.h"
#include "NKCore/Assert/NkDebugBreak.h"
#include "NKCore/NkBuiltin.h"

// Handler global d'assertions (à définir dans un .cpp)
namespace nkentseu {
	NkAssertAction HandleAssertion(const NkAssertionInfo& info);
}

// Macro principale d'assertion
#define NK_ASSERT(expr, msg) \
do { \
	if (!(expr)) { \
		/\* Construction des informations d'assertion *\/ \
		nkentseu::NkAssertionInfo info; \
		info.expression = #expr; \
		info.message = msg; \
		info.file = NKENTSEU_BUILTIN_FILE; \
		info.line = static_cast<nkentseu::nk_int32>(NKENTSEU_BUILTIN_LINE); \
		info.function = NKENTSEU_BUILTIN_FUNCTION; \
		\
		/\* Appel du handler pour décision *\/ \
		nkentseu::NkAssertAction action = nkentseu::HandleAssertion(info); \
		\
		/\* Exécution de l'action choisie *\/ \
		switch (action) { \
			case nkentseu::NkAssertAction::NK_AssertAction_Continue: \
				break; \
			case nkentseu::NkAssertAction::NK_AssertAction_Break: \
				NKENTSEU_DEBUGBREAK(); \
				break; \
			case nkentseu::NkAssertAction::NK_AssertAction_Abort: \
				std::abort(); \
				break; \
			case nkentseu::NkAssertAction::NK_AssertAction_Ignore: \
			case nkentseu::NkAssertAction::NK_AssertAction_Ignore_All: \
				/\* Ignoré : continuer silencieusement *\/ \
				break; \
		} \
	} \
} while (0)

// Usage
void ProcessData(void* buffer, size_t size) {
	NK_ASSERT(buffer != nullptr, "Buffer must be non-null");
	NK_ASSERT(size > 0 && size <= MAX_SIZE, "Invalid buffer size");

	// ... traitement ...
}
```

## Exemple 2 : Handler d'assertion avec logging structuré

```cpp fragment
#include "NKCore/Assert/NkAssertion.h"
#include "NKCore/NkFoundationLog.h"  // Système de logging du framework

namespace nkentseu {

	// Handler global : à lier dans le système d'assertions
	NkAssertAction HandleAssertion(const NkAssertionInfo& info) {
		// Formatage du message d'erreur complet
		const nk_char* effectiveMsg = info.message ? info.message : "(no message)";

		// Logging hiérarchisé selon la sévérité
		NK_FOUNDATION_LOG_ERROR(
			"ASSERTION FAILED\n"
			"  Expression : %s\n"
			"  Message    : %s\n"
			"  Location   : %s:%d\n"
			"  Function   : %s",
			info.expression,
			effectiveMsg,
			info.file,
			info.line,
			info.function
		);

		// Décision selon le mode de build
		#if defined(NKENTSEU_DEBUG)
			// En debug : break pour inspection interactive
			return NkAssertAction::NK_AssertAction_Break;
		#else
			// En release : abort pour éviter corruption de données
			return NkAssertAction::NK_AssertAction_Abort;
		#endif
	}

} // namespace nkentseu
```

## Exemple 3 : Assertions conditionnelles avec ignore dynamique

```cpp fragment
#include "NKCore/Assert/NkAssertion.h"
#include <unordered_set>
#include <string>

namespace nkentseu {

	// Gestionnaire avec liste d'assertions à ignorer
	class AssertionManager {
	public:
		// Ajouter une expression à ignorer (par hash ou string)
		static void IgnoreAssertion(const nk_char* expression) {
			GetIgnoredSet().insert(expression);
		}

		// Vérifier si une assertion doit être ignorée
		static bool ShouldIgnore(const nk_char* expression) {
			return GetIgnoredSet().find(expression) != GetIgnoredSet().end();
		}

		// Handler utilisant la liste d'ignore
		static NkAssertAction HandleWithIgnore(const NkAssertionInfo& info) {
			// Ignorer si explicitement demandé
			if (ShouldIgnore(info.expression)) {
				return NkAssertAction::NK_AssertAction_Ignore;
			}

			// Logging standard
			LogAssertionFailure(info);

			// Décision par défaut
			#if defined(NKENTSEU_DEBUG)
				return NkAssertAction::NK_AssertAction_Break;
			#else
				return NkAssertAction::NK_AssertAction_Abort;
			#endif
		}

	private:
		static std::unordered_set<std::string>& GetIgnoredSet() {
			static std::unordered_set<std::string> ignored;
			return ignored;
		}

		static void LogAssertionFailure(const NkAssertionInfo& info) {
			// Implémentation de logging...
		}
	};

} // namespace nkentseu

// Usage : ignorer une assertion bruyante pendant le débogage
void DebugSession() {
	// Ignorer temporairement une assertion connue pour être fausse dans ce contexte
	nkentseu::AssertionManager::IgnoreAssertion("m_cache.IsValid()");

	// Les assertions suivantes avec cette expression seront ignorées
	NK_ASSERT(m_cache.IsValid(), "Cache should be valid");  // Ignoré silencieusement
}
```

## Exemple 4 : Assertions avec contexte métier enrichi

```cpp fragment
#include "NKCore/Assert/NkAssertion.h"
#include "NKCore/NkTypes.h"

// Extension de NkAssertionInfo avec contexte métier (via héritage ou composition)
struct BusinessAssertionInfo : public nkentseu::NkAssertionInfo {
	nkentseu::nk_uint32 errorCode;      // Code d'erreur métier
	const nk_char* moduleName;          // Module concerné
	nkentseu::nk_uint64 timestamp;      // Timestamp de l'échec
};

// Macro enrichie pour assertions métier
#define NK_ASSERT_BUSINESS(expr, msg, errorCode, module) \
do { \
	if (!(expr)) { \
		BusinessAssertionInfo info; \
		/\* Champs de base *\/ \
		info.expression = #expr; \
		info.message = msg; \
		info.file = __FILE__; \
		info.line = static_cast<nkentseu::nk_int32>(__LINE__); \
		info.function = __func__; \
		/\* Champs métier *\/ \
		info.errorCode = errorCode; \
		info.moduleName = module; \
		info.timestamp = GetCurrentTimestamp(); \
		\
		/\* Handler spécialisé métier *\/ \
		HandleBusinessAssertion(info); \
	} \
} while (0)

// Handler métier avec routage selon module
void HandleBusinessAssertion(const BusinessAssertionInfo& info) {
	// Routage vers logger spécifique au module
	if (info.moduleName) {
		ModuleLogger::Get(info.moduleName)->Error(
			"[%u] %s at %s:%d - %s",
			info.errorCode,
			info.expression,
			info.file,
			info.line,
			info.message ? info.message : ""
		);
	}

	// Décision selon sévérité du code d'erreur
	if (IsCriticalError(info.errorCode)) {
		std::abort();  // Erreur critique : arrêt immédiat
	}
	// Sinon : continuer avec logging
}

// Usage dans un module métier
void ProcessTransaction(Transaction* tx) {
	NK_ASSERT_BUSINESS(
		tx != nullptr && tx->amount >= 0,
		"Invalid transaction data",
		ERR_INVALID_TRANSACTION,  // Code d'erreur métier défini ailleurs
		"PaymentModule"           // Nom du module
	);

	// ... traitement de la transaction ...
}
```

## Exemple 5 : Tests unitaires avec capture d'assertions

```cpp fragment
#include "NKCore/Assert/NkAssertion.h"
#include <vector>
#include <functional>

// Framework de test avec capture d'assertions pour validation
class AssertionCapture {
public:
	// Structure pour stocker une assertion capturée
	struct CapturedAssertion {
		nkentseu::NkAssertionInfo info;
		bool wasTriggered;
	};

	// Activer la capture des assertions
	static void EnableCapture() {
		GetCaptureList().clear();
		GetEnabled() = true;
	}

	// Désactiver la capture
	static void DisableCapture() {
		GetEnabled() = false;
	}

	// Handler qui capture au lieu d'agir
	static nkentseu::NkAssertAction CaptureHandler(const nkentseu::NkAssertionInfo& info) {
		if (GetEnabled()) {
			CapturedAssertion captured;
			captured.info = info;
			captured.wasTriggered = true;
			GetCaptureList().push_back(captured);
			// Retourner CONTINUE pour ne pas interrompre le test
			return nkentseu::NkAssertAction::NK_AssertAction_Continue;
		}
		// Comportement normal si capture désactivée
		return DefaultHandler(info);
	}

	// Vérifier si une assertion spécifique a été déclenchée
	static bool WasAssertionTriggered(const nk_char* expression) {
		for (const auto& cap : GetCaptureList()) {
			if (cap.wasTriggered && cap.info.expression == expression) {
				return true;
			}
		}
		return false;
	}

	// Obtenir toutes les assertions capturées
	static const std::vector<CapturedAssertion>& GetCaptured() {
		return GetCaptureList();
	}

private:
	static std::vector<CapturedAssertion>& GetCaptureList() {
		static std::vector<CapturedAssertion> list;
		return list;
	}

	static bool& GetEnabled() {
		static bool enabled = false;
		return enabled;
	}

	static nkentseu::NkAssertAction DefaultHandler(const nkentseu::NkAssertionInfo& info) {
		// Fallback vers handler normal...
		return nkentseu::NkAssertAction::NK_AssertAction_Continue;
	}
};

// Test unitaire exemple
bool Test_ValidationLogic() {
	// Activer la capture pour ce test
	AssertionCapture::EnableCapture();

	// Code qui devrait déclencher des assertions
	ValidateInput(nullptr);  // Devrait échouer : ptr null
	ValidateInput(invalidData);  // Devrait échouer : données invalides

	// Vérifications des assertions capturées
	NKENTSEU_TEST_ASSERT(
		AssertionCapture::WasAssertionTriggered("ptr != nullptr"),
		"Expected assertion for null pointer check"
	);

	NKENTSEU_TEST_ASSERT(
		AssertionCapture::GetCaptured().size() == 2,
		"Expected exactly 2 assertions to be triggered"
	);

	// Nettoyer
	AssertionCapture::DisableCapture();
	return true;
}
```
