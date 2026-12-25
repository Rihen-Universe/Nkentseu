<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkInvoke.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkInvoke.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit une implémentation portable de std::invoke pour l'appel
uniforme de fonctions, méthodes et accès aux membres.

## Exemple 1 : Appel de fonctions libres et lambdas

**Compilés le 25/12/2026 : `../invoquer.cpp`** (sortie vérifiée par `../invoquer.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`std::string`, `std::unique_ptr`, `std::function`, `std::unordered_map`, `std::enable_if_t`, `std::decay_t`, `std::cout`, `printf` et `<type_traits>` des fragments sont interdits côté Nkentseu : l'exemple utilise NkString, NkUniquePtr, NkVector, NkEnableIf_t et NkPrintln. Sans `std::function`, une fabrique est un pointeur de fonction (lambda sans capture) et un rappel garde son callable tel quel (un type par callable).
`&Personne::m_age` du fragment 2 vise un membre PRIVÉ : cela ne compile pas depuis l'extérieur, le membre de données doit être public.
Défaut du code : `NkIsInvocable_v<F, Args...>` est une ERREUR de compilation, et non `faux`, quand l'appel est impossible (la spécification `noexcept` de `NkInvoke` n'est pas favorable à la substitution). La surcharge de repli du fragment 3 (appel impossible, rendre nullptr) ne peut donc pas s'écrire. Banc : `banc_defaut_invocable.cpp` (erreur de compilation). CORRIGÉ le 26/12/2026 : `NkIsInvocable_v` vaut `faux` quand l'appel est impossible (type de retour de `NkInvoke` en fin de signature) ; la surcharge de repli du fragment 3 redevient possible.
Pour un membre, `NkInvoke(&Classe::Methode, objet_ou_pointeur, args...)` : l'objet est le premier argument, par référence ou par pointeur.

```cpp fragment
#include "NKCore/NkInvoke.h"
#include <iostream>

// Fonction libre simple
int Add(int a, int b) {
	return a + b;
}

// Functor avec état
struct Multiplier {
	int factor;
	int operator()(int x) const { return x * factor; }
};

void TestFreeFunctions() {
	using namespace nkentseu;

	// Appel de fonction libre par nom
	int sum = NkInvoke(Add, 10, 20);  // sum == 30
	std::cout << "Sum: " << sum << std::endl;

	// Appel de pointeur de fonction
	int (*funcPtr)(int, int) = &Add;
	int sum2 = NkInvoke(funcPtr, 5, 7);  // sum2 == 12

	// Appel de lambda avec capture
	auto lambda = [offset = 100](int x) { return x + offset; };
	int shifted = NkInvoke(lambda, 42);  // shifted == 142

	// Appel de functor
	Multiplier times3{3};
	int product = NkInvoke(times3, 15);  // product == 45
}
```

## Exemple 2 : Appel de méthodes membres via pointeur de membre

```cpp fragment
#include "NKCore/NkInvoke.h"
#include <iostream>
#include <string>

class Person {
public:
	Person(std::string name, int age) : m_name(std::move(name)), m_age(age) {}

	std::string GetGreeting() const {
		return "Hello, I'm " + m_name + ", age " + std::to_string(m_age);
	}

	void SetAge(int newAge) {
		if (newAge >= 0) { m_age = newAge; }
	}

	int GetAge() const { return m_age; }

private:
	std::string m_name;
	int m_age;
};

void TestMemberFunctions() {
	using namespace nkentseu;

	Person alice("Alice", 30);

	// Appel de méthode const via pointeur d'objet
	auto greeting = NkInvoke(&Person::GetGreeting, &alice);
	std::cout << greeting << std::endl;  // "Hello, I'm Alice, age 30"

	// Appel de méthode non-const via référence
	NkInvoke(&Person::SetAge, alice, 31);  // Modifie l'âge d'Alice

	// Lecture du membre de données via pointeur de membre objet
	const int& ageRef = NkInvoke(&Person::m_age, alice);
	std::cout << "Age by reference: " << ageRef << std::endl;  // 31

	// Modification via référence retournée par NkInvoke sur membre objet
	int& ageMod = NkInvoke(&Person::m_age, alice);
	ageMod = 32;  // Modifie directement alice.m_age
}
```

## Exemple 3 : Code générique avec NkInvokeResult_t et NkIsInvocable_v

```cpp fragment
#include "NKCore/NkInvoke.h"
#include <type_traits>
#include <utility>

namespace nkentseu {

	// Wrapper générique qui appelle un callable et gère le résultat
	template <typename F, typename... Args>
	auto SafeInvoke(F&& f, Args&&... args)
		-> std::enable_if_t<NkIsInvocable_v<F, Args...>, NkInvokeResult_t<F, Args...>>
	{
		// Vérification compile-time : ne compile que si invocable
		static_assert(NkIsInvocable_v<F, Args...>,
			"Provided callable cannot be invoked with given arguments");

		// Appel effectif avec forwarding parfait
		return NkInvoke(
			traits::NkForward<F>(f),
			traits::NkForward<Args>(args)...
		);
	}

	// Surcharge pour cas non-invocable : retourne un optional vide
	template <typename F, typename... Args>
	auto SafeInvoke(F&&, Args&&...)
		-> std::enable_if_t<!NkIsInvocable_v<F, Args...>, std::nullptr_t>
	{
		// Fallback : callable incompatible avec les arguments fournis
		return nullptr;
	}

	// Exemple d'utilisation avec détection de type de retour
	template <typename Callable>
	void InspectCallable(Callable&& c) {
		using namespace nkentseu;

		// Inspection à la compilation
		constexpr bool noArgs = NkIsInvocable_v<Callable>;
		constexpr bool withInt = NkIsInvocable_v<Callable, int>;
		constexpr bool withIntStr = NkIsInvocable_v<Callable, int, std::string>;

		if constexpr (noArgs) {
			using Result0 = NkInvokeResult_t<Callable>;
			// ... traitement pour appel sans args ...
		}
		if constexpr (withInt) {
			using Result1 = NkInvokeResult_t<Callable, int>;
			// ... traitement pour appel avec int ...
		}
	}

} // namespace nkentseu

// Usage concret
void GenericExample() {
	auto lambda = [](int x, const std::string& s) -> double {
		return x * static_cast<double>(s.size());
	};

	// SafeInvoke déduit automatiquement le type de retour (double ici)
	double result = nkentseu::SafeInvoke(lambda, 5, std::string("hello"));
	// result == 5 * 5.0 == 25.0

	// Appel incompatible retourne nullptr (via enable_if fallback)
	auto bad = nkentseu::SafeInvoke(lambda, "wrong", "types");  // bad == nullptr
}
```

## Exemple 4 : Factory pattern avec NkInvoke pour construction polymorphique

```cpp fragment
#include "NKCore/NkInvoke.h"
#include <memory>
#include <unordered_map>
#include <string>
#include <functional>

// Interface de base pour un système de plugins
class IPlugin {
public:
	virtual ~IPlugin() = default;
	virtual void Initialize() = 0;
	virtual std::string GetName() const = 0;
};

// Plugin concret
class LoggerPlugin : public IPlugin {
public:
	LoggerPlugin(std::string name, int level)
		: m_name(std::move(name)), m_level(level) {}

	void Initialize() override {
		// Initialisation du logger...
	}

	std::string GetName() const override { return m_name; }

private:
	std::string m_name;
	int m_level;
};

// Registry de factories utilisant NkInvoke pour construction générique
class PluginRegistry {
public:
	// Type pour une factory : fonction retournant unique_ptr<IPlugin>
	using FactoryFn = std::function<std::unique_ptr<IPlugin>()>;

	// Enregistrement d'un plugin avec factory arbitraire
	template <typename Factory>
	void Register(const std::string& id, Factory&& factory) {
		static_assert(
			nkentseu::NkIsInvocable_v<Factory>,
			"Factory must be callable with no arguments"
		);
		static_assert(
			std::is_convertible_v<
				nkentseu::NkInvokeResult_t<Factory>,
				std::unique_ptr<IPlugin>
			>,
			"Factory must return std::unique_ptr<IPlugin> or convertible"
		);

		// Stockage avec type-erasure via std::function
		m_factories[id] = [f = nkentseu::traits::NkForward<Factory>(factory)]() mutable
			-> std::unique_ptr<IPlugin>
		{
			// NkInvoke appelle la factory et retourne le résultat
			return nkentseu::NkInvoke(f);
		};
	}

	// Création d'une instance de plugin par ID
	std::unique_ptr<IPlugin> Create(const std::string& id) const {
		auto it = m_factories.find(id);
		if (it != m_factories.end()) {
			// Appel de la factory enregistrée via NkInvoke
			return nkentseu::NkInvoke(it->second);
		}
		return nullptr;  // Plugin non trouvé
	}

private:
	std::unordered_map<std::string, FactoryFn> m_factories;
};

// Usage du registry
void SetupPlugins() {
	PluginRegistry registry;

	// Enregistrement avec lambda de construction
	registry.Register("logger", []() {
		return std::make_unique<LoggerPlugin>("AppLogger", 3);
	});

	// Enregistrement avec fonction libre
	auto CreateAudioPlugin = []() -> std::unique_ptr<IPlugin> {
		// return std::make_unique<AudioPlugin>(...);
		return nullptr;  // Placeholder
	};
	registry.Register("audio", CreateAudioPlugin);

	// Création à la demande
	auto logger = registry.Create("logger");
	if (logger) {
		logger->Initialize();
		std::cout << "Loaded: " << logger->GetName() << std::endl;
	}
}
```

## Exemple 5 : Adaptateur de callbacks avec NkInvoke pour flexibilité maximale

```cpp fragment
#include "NKCore/NkInvoke.h"
#include <vector>
#include <functional>

namespace nkentseu {

	// Callback générique acceptant n'importe quel invocable
	template <typename... CallbackArgs>
	class Callback {
	public:
		// Construction depuis n'importe quel invocable compatible
		template <typename F>
		explicit Callback(F&& callback)
			: m_callback([cb = traits::NkForward<F>(callback)](CallbackArgs... args) mutable {
				// NkInvoke gère tous les cas : fonction, lambda, membre, etc.
				return NkInvoke(cb, traits::NkForward<CallbackArgs>(args)...);
			})
		{
			static_assert(NkIsInvocable_v<F, CallbackArgs...>,
				"Callback must be invocable with the specified argument types");
		}

		// Appel du callback avec les arguments fournis
		template <typename... CallArgs>
		auto operator()(CallArgs&&... args) const
			-> decltype(NkInvoke(m_callback, traits::NkForward<CallArgs>(args)...))
		{
			return NkInvoke(m_callback, traits::NkForward<CallArgs>(args)...);
		}

		// Vérification si le callback est valide (non-null pour std::function)
		explicit operator bool() const noexcept {
			return static_cast<bool>(m_callback);
		}

	private:
		// Type-erasure via std::function pour stockage uniforme
		std::function<void(CallbackArgs...)> m_callback;
	};

	// Helper pour déduction de template (C++17 CTAD ou fonction factory)
	template <typename F, typename... Args>
	auto MakeCallback(F&& f, Args&&... sampleArgs)
		-> Callback<std::decay_t<Args>...>
	{
		using CB = Callback<std::decay_t<Args>...>;
		return CB(traits::NkForward<F>(f));
	}

} // namespace nkentseu

// Usage : callbacks flexibles avec différents types d'invocables
void EventSystemExample() {
	using namespace nkentseu;

	// Callback acceptant (int, std::string)
	Callback<int, std::string> onEvent;

	// Enregistrement d'une fonction libre
	auto HandleEvent = [](int code, const std::string& msg) {
		printf("Event %d: %s\n", code, msg.c_str());
	};
	onEvent = Callback<int, std::string>(HandleEvent);

	// Enregistrement d'un lambda avec capture
	int eventCount = 0;
	onEvent = Callback<int, std::string>([&eventCount](int, const std::string&) {
		++eventCount;
	});

	// Enregistrement d'une méthode membre (via std::bind ou lambda wrapper)
	class Handler {
	public:
		void OnEvent(int code, const std::string& msg) {
			// Traitement...
		}
	};
	Handler h;
	onEvent = Callback<int, std::string>([&h](int c, const std::string& m) {
		// NkInvoke pourrait être utilisé ici pour appeler directement :
		// NkInvoke(&Handler::OnEvent, &h, c, m);
		h.OnEvent(c, m);
	});

	// Déclenchement de l'événement
	if (onEvent) {
		onEvent(42, "Test event");  // Appelle le callback enregistré
	}
}
```
