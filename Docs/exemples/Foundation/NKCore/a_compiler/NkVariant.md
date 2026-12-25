<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkVariant.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkVariant.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit une union discriminée type-safe pour stockage polymorphique.

## Exemple 1 : Variant simple pour valeurs hétérogènes

**Compilés le 25/12/2026 : `../variant_complet.cpp`** (sortie vérifiée par `../variant_complet.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`std::cout`, `std::optional`, `std::string`, `std::vector`, `std::move`, `std::decay_t`, `nk_string` et le suffixe `_nkstr` des fragments n'existent pas dans Nkentseu : NkString, NkOptional, NkVector, NkPrintln les remplacent. `NK_ASSERT` n'existe pas non plus (c'est `NKENTSEU_ASSERT`).
Défaut du code : `GetChecked<T>()` appelle `NK_ASSERT`, macro qui n'existe pas : toute instanciation échoue à la compilation. Banc : `banc_defaut_variant_getchecked.cpp` (erreur de compilation). L'exemple utilise `Get<T>()` après `HoldsAlternative`. CORRIGÉ le 26/12/2026 : `GetChecked<T>()` utilise `NKENTSEU_ASSERT` et compile.
`NkVisit` et `Visit` rendent void : un visiteur ne peut pas renvoyer un résultat à l'appelant (le fragment 2 le supposait) ; l'exemple dépose le résultat dans le visiteur. Un variant ne peut pas contenir un type incomplet (déclaration anticipée) : les nœuds récursifs sont des pointeurs.
`Emplace<T>(args...)` construit sur place : pour un type non copiable, construire un temporaire puis le passer coûte un déplacement de plus (mesuré : 0 contre 1).

```cpp fragment
#include "NKCore/NkVariant.h"
#include <iostream>

// Variant pour représenter une configuration pouvant être bool, int ou string
using ConfigValue = nkentseu::NkVariant<bool, int, nkentseu::nk_string>;

void PrintConfig(const ConfigValue& config) {
	// Accès vérifié avec GetChecked (safe en debug)
	if (config.HoldsAlternative<bool>()) {
		std::cout << "Boolean: " << config.GetChecked<bool>() << std::endl;
	} else if (config.HoldsAlternative<int>()) {
		std::cout << "Integer: " << config.GetChecked<int>() << std::endl;
	} else if (config.HoldsAlternative<nkentseu::nk_string>()) {
		std::cout << "String: " << config.GetChecked<nkentseu::nk_string>().c_str() << std::endl;
	}
}

// Usage
void Example1() {
	ConfigValue c1(true);           // Stocke un bool
	ConfigValue c2(42);             // Stocke un int
	ConfigValue c3("Hello"_nkstr);  // Stocke un string

	PrintConfig(c1);  // "Boolean: 1"
	PrintConfig(c2);  // "Integer: 42"
	PrintConfig(c3);  // "String: Hello"

	// Réassignation : change le type actif
	c1 = 100;  // c1 contient maintenant un int, plus un bool
	PrintConfig(c1);  // "Integer: 100"

	// Reset : retour à l'état vide
	c1.Reset();
	if (!c1.HasValue()) {
		std::cout << "Config is now empty" << std::endl;
	}
}
```

## Exemple 2 : Pattern visiteur pour traitement polymorphique

```cpp fragment
#include "NKCore/NkVariant.h"
#include <iostream>

// Variant pour expressions arithmétiques simplifiées
using Expr = nkentseu::NkVariant<
	double,  // Valeur littérale
	struct Add,  // Addition (déclaration forward)
	struct Multiply  // Multiplication
>;

struct Add {
	Expr left, right;
	Add(Expr l, Expr r) : left(std::move(l)), right(std::move(r)) {}
};

struct Multiply {
	Expr left, right;
	Multiply(Expr l, Expr r) : left(std::move(l)), right(std::move(r)) {}
};

// Visiteur pour évaluer l'expression
struct EvalVisitor {
	double operator()(double value) const {
		return value;  // Cas de base : littéral
	}

	double operator()(const Add& op) const {
		// Récursion : évaluer les sous-expressions
		return nkentseu::NkVisit(*this, op.left) + nkentseu::NkVisit(*this, op.right);
	}

	double operator()(const Multiply& op) const {
		return nkentseu::NkVisit(*this, op.left) * nkentseu::NkVisit(*this, op.right);
	}
};

// Visiteur pour affichage en notation infixée
struct PrintVisitor {
	void operator()(double value) const {
		std::cout << value;
	}

	void operator()(const Add& op) const {
		std::cout << "(";
		nkentseu::NkVisit(*this, op.left);
		std::cout << " + ";
		nkentseu::NkVisit(*this, op.right);
		std::cout << ")";
	}

	void operator()(const Multiply& op) const {
		std::cout << "(";
		nkentseu::NkVisit(*this, op.left);
		std::cout << " * ";
		nkentseu::NkVisit(*this, op.right);
		std::cout << ")";
	}
};

void Example2() {
	// Construire l'expression: (2.0 + 3.0) * 4.0
	Expr expr = Multiply(
		Add(2.0, 3.0),
		4.0
	);

	// Évaluation
	double result = nkentseu::NkVisit(EvalVisitor{}, expr);
	std::cout << "Result: " << result << std::endl;  // "Result: 20"

	// Affichage
	std::cout << "Expression: ";
	nkentseu::NkVisit(PrintVisitor{}, expr);
	std::cout << std::endl;  // "Expression: ((2 + 3) * 4)"
}
```

## Exemple 3 : Accès conditionnel avec GetIf pour code safe

```cpp fragment
#include "NKCore/NkVariant.h"
#include <optional>

// Variant pour réponse API pouvant être succès (T) ou erreur (string)
template <typename T>
using ApiResult = nkentseu::NkVariant<T, nkentseu::nk_string>;

template <typename T>
std::optional<T> ExtractSuccess(const ApiResult<T>& result) {
	// Accès safe : retourne std::nullopt si c'est une erreur
	if (const T* value = nkentseu::NkGetIf<T>(&result)) {
		return *value;
	}
	return std::nullopt;  // C'est une erreur
}

template <typename T>
nkentseu::nk_string ExtractError(const ApiResult<T>& result) {
	// Accès safe à l'erreur : retourne chaîne vide si c'est un succès
	if (const nkentseu::nk_string* err = nkentseu::NkGetIf<nkentseu::nk_string>(&result)) {
		return *err;
	}
	return "No error";  // Cas de succès
}

void Example3() {
	ApiResult<int> success(42);
	ApiResult<int> failure("Connection timeout"_nkstr);

	// Extraction du succès
	auto val = ExtractSuccess(success);
	if (val.has_value()) {
		std::cout << "Success value: " << *val << std::endl;  // 42
	}

	// Extraction de l'erreur
	auto err = ExtractError(failure);
	std::cout << "Error: " << err.c_str() << std::endl;  // "Connection timeout"

	// Gestion complète
	auto ProcessResult = [](const ApiResult<int>& res) {
		if (auto* value = nkentseu::NkGetIf<int>(&res)) {
			return *value * 2;  // Traitement du succès
		} else if (auto* error = nkentseu::NkGetIf<nkentseu::nk_string>(&res)) {
			std::cerr << "API Error: " << error->c_str() << std::endl;
			return -1;  // Code d'erreur
		}
		return -2;  // État inattendu
	};

	std::cout << ProcessResult(success) << std::endl;  // 84
	std::cout << ProcessResult(failure) << std::endl;  // -1 (avec log d'erreur)
}
```

## Exemple 4 : Emplace pour construction in-place efficace

```cpp fragment
#include "NKCore/NkVariant.h"
#include <string>

// Type lourd avec constructeur coûteux
struct ExpensiveObject {
	std::string data;
	std::vector<int> buffer;

	ExpensiveObject(const std::string& s, size_t size)
		: data(s), buffer(size, 42) {
		// Simulation de travail coûteux
	}

	// Désactiver la copie pour forcer l'usage de move/emplace
	ExpensiveObject(const ExpensiveObject&) = delete;
	ExpensiveObject& operator=(const ExpensiveObject&) = delete;

	ExpensiveObject(ExpensiveObject&&) = default;
	ExpensiveObject& operator=(ExpensiveObject&&) = default;
};

// Variant pouvant contenir int ou ExpensiveObject
using DataHolder = nkentseu::NkVariant<int, ExpensiveObject>;

void Example4() {
	// Construction directe via constructeur : copie/move potentiel
	// DataHolder h1(ExpensiveObject("test", 1000));  // Move depuis temporaire

	// Emplace : construction in-place, évite toute copie/move intermédiaire
	DataHolder h2;
	h2.Emplace<ExpensiveObject>("direct", 2000);  // Construit directement dans le storage

	// Emplace avec forwarding d'arguments multiples
	auto CreateHolder = [](const std::string& prefix, size_t count) -> DataHolder {
		DataHolder h;
		h.Emplace<ExpensiveObject>(prefix + "_data", count * 2);
		return h;  // RVO/move, pas de copie de ExpensiveObject
	};

	DataHolder h3 = CreateHolder("batch", 500);

	// Accès après emplace
	if (auto* obj = h2.GetIf<ExpensiveObject>()) {
		std::cout << "Object data: " << obj->data.c_str()
				  << ", buffer size: " << obj->buffer.size() << std::endl;
	}

	// Ré-emplace : détruit l'ancien, construit le nouveau in-place
	h2.Emplace<int>(999);  // Remplace ExpensiveObject par un int
	std::cout << "Now holds int: " << h2.GetChecked<int>() << std::endl;
}
```

## Exemple 5 : Intégration avec système d'assertions pour développement sûr

```cpp fragment
#include "NKCore/NkVariant.h"
#include "NKCore/Assert/NkAssert.h"
#include <iostream>

// Variant pour état de machine avec transitions vérifiées
using MachineState = nkentseu::NkVariant<
	struct Idle,
	struct Running,
	struct Paused,
	struct ErrorState
>;

struct Idle { /\* ... *\/ };
struct Running { /\* ... *\/ };
struct Paused { /\* ... *\/ };
struct ErrorState { nkentseu::nk_string message; };

class StateMachine {
public:
	// Transition vérifiée : assertion en debug si transition invalide
	void Start() {
		NK_ASSERT(m_state.HoldsAlternative<Idle>(),
			"Can only start from Idle state");

		m_state.Emplace<Running>();
	}

	void Pause() {
		NK_ASSERT(m_state.HoldsAlternative<Running>(),
			"Can only pause from Running state");

		m_state.Emplace<Paused>();
	}

	void Resume() {
		NK_ASSERT(m_state.HoldsAlternative<Paused>(),
			"Can only resume from Paused state");

		m_state.Emplace<Running>();
	}

	void Stop() {
		// Peut être appelé depuis Running ou Paused
		NK_ASSERT(
			m_state.HoldsAlternative<Running>() ||
			m_state.HoldsAlternative<Paused>(),
			"Can only stop from Running or Paused state"
		);

		m_state.Emplace<Idle>();
	}

	void ReportError(const nkentseu::nk_string& msg) {
		// Peut être appelé depuis n'importe quel état
		m_state.Emplace<ErrorState>(msg);
	}

	// Accès vérifié au state courant (debug-safe)
	const Running& GetRunningState() const {
		return m_state.GetChecked<Running>();  // Assertion si pas Running
	}

	// Accès safe pour code qui gère l'absence
	const ErrorState* GetErrorIfAny() const {
		return m_state.GetIf<ErrorState>();  // nullptr si pas d'erreur
	}

	// Visiteur pour logging d'état
	void LogState() const {
		m_state.Visit([](const auto& state) {
			using StateType = std::decay_t<decltype(state)>;
			if constexpr (std::is_same_v<StateType, Idle>) {
				std::cout << "[STATE] Idle" << std::endl;
			} else if constexpr (std::is_same_v<StateType, Running>) {
				std::cout << "[STATE] Running" << std::endl;
			} else if constexpr (std::is_same_v<StateType, Paused>) {
				std::cout << "[STATE] Paused" << std::endl;
			} else if constexpr (std::is_same_v<StateType, ErrorState>) {
				std::cout << "[STATE] Error: " << state.message.c_str() << std::endl;
			}
		});
	}

private:
	MachineState m_state{Idle{}};  // État initial : Idle
};

void Example5() {
	StateMachine machine;

	machine.LogState();  // "[STATE] Idle"
	machine.Start();     // Transition: Idle -> Running
	machine.LogState();  // "[STATE] Running"

	// En debug : si on appelle Pause() depuis Idle, NK_ASSERT échoue
	// machine.Pause();  // Assertion failure en debug si m_state != Running

	machine.Pause();     // Running -> Paused
	machine.Resume();    // Paused -> Running
	machine.Stop();      // Running -> Idle

	// Gestion d'erreur
	machine.ReportError("Disk full"_nkstr);
	machine.LogState();  // "[STATE] Error: Disk full"

	// Accès conditionnel à l'erreur
	if (const auto* err = machine.GetErrorIfAny()) {
		std::cout << "Recovering from: " << err->message.c_str() << std::endl;
		// ... logique de récupération ...
	}
}
```
