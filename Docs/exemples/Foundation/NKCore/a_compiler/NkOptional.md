<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkOptional.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkOptional.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit une implémentation portable d'un type optionnel,
utile pour représenter des valeurs qui peuvent être absentes.

## Exemple 1 : Création et utilisation basique d'un NkOptional

**Compilés le 25/12/2026 : `../optionnel_complet.cpp`** (sortie vérifiée par `../optionnel_complet.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`std::string`, `std::unique_ptr`, `printf`/`<cstdio>` et `<string>` des fragments sont interdits : NkString, NkUniquePtr et NkPrintln les remplacent. `NkGet` (fragment 8) est définie dans NkEnv.cpp et n'est pas liable depuis une application : l'exemple utilise `env::GetEnvVar`, en ligne dans l'en-tête.
`ValueOr` rend une COPIE du repli ; `ValueOrRef` rend une référence au repli lui-même (pas de copie, mais le repli doit survivre).
Défaut du code : `NkIsMoveConstructible` est un simple alias de `NkIsCopyConstructible` : il est faux pour un type qui ne se déplace que (NkUniquePtr), donc le fragment 6 ne compile pas tel quel avec sa contrainte. Banc : `banc_defaut_traits_move.cpp` (code 1). L'exemple retire la contrainte. CORRIGÉ le 26/12/2026 : `NkIsMoveConstructible` utilise l'intrinsèque du compilateur, vrai pour `NkUniquePtr` ; la contrainte du fragment 6 compile.

```cpp fragment
#include "NKCore/NkOptional.h"
#include <cstdio>

void BasicUsage() {
	using namespace nkentseu;

	// Création d'un optionnel vide
	NkOptional<int> maybeInt;

	// Vérification de l'état
	if (maybeInt.Empty()) {
		printf("maybeInt est vide\n");
	}

	// Assignation d'une valeur
	maybeInt.Emplace(42);

	// Accès à la valeur (après vérification)
	if (maybeInt.HasValue()) {
		printf("Valeur : %d\n", maybeInt.Value());  // Affiche : Valeur : 42
	}

	// Utilisation en condition (conversion explicite)
	if (maybeInt) {
		printf("Via operator bool : %d\n", *maybeInt);
	}

	// Réinitialisation
	maybeInt = NkNullOpt;
	printf("Après reset : %s\n", maybeInt.Empty() ? "vide" : "non vide");
}
```

## Exemple 2 : Accès sécurisé avec ValueOr et GetIf

```cpp fragment
#include "NKCore/NkOptional.h"
#include <string>

void SafeAccess() {
	using namespace nkentseu;

	NkOptional<std::string> username;

	// ValueOr : fallback par copie
	std::string name = username.ValueOr("Anonymous");
	// name == "Anonymous" car username est vide

	// ValueOrRef : fallback par référence (évite une copie)
	const std::string defaultName = "Guest";
	const std::string& ref = username.ValueOrRef(defaultName);
	// ref référence defaultName

	// GetIf : accès via pointeur sécurisé
	if (std::string* ptr = username.GetIf()) {
		// ptr n'est pas nullptr : utilisation safe
		printf("Username: %s\n", ptr->c_str());
	} else {
		printf("Username non défini\n");
	}

	// Assignation et réutilisation
	username.Emplace("Alice");
	if (auto* ptr = username.GetIf()) {
		printf("Maintenant : %s\n", ptr->c_str());  // Affiche : Maintenant : Alice
	}
}
```

## Exemple 3 : Sémantique de copie et de déplacement

```cpp fragment
#include "NKCore/NkOptional.h"
#include "NKCore/NkTraits.h"  // Pour traits::NkMove

void CopyMoveSemantics() {
	using namespace nkentseu;

	// Copie
	NkOptional<int> opt1;
	opt1.Emplace(100);
	NkOptional<int> opt2 = opt1;  // Copie de la valeur
	// opt1 et opt2 contiennent tous deux 100

	// Déplacement
	NkOptional<std::string> src;
	src.Emplace("HeavyStringData...");
	NkOptional<std::string> dst = traits::NkMove(src);
	// dst contient "HeavyStringData...", src est vide

	// Affectation
	NkOptional<int> target;
	target = 200;  // Équivalent à target.Emplace(200)
	target = NkNullOpt;  // Réinitialise target

	// Swap
	NkOptional<int> a, b;
	a.Emplace(1);
	b.Emplace(2);
	a.Swap(b);
	// a contient 2, b contient 1
}
```

## Exemple 4 : Construction in-place avec Emplace

```cpp fragment
#include "NKCore/NkOptional.h"
#include <string>

void InPlaceConstruction() {
	using namespace nkentseu;

	// Évite une copie temporaire : construit directement dans le storage
	NkOptional<std::string> opt;
	opt.Emplace(10, 'x');  // Construit std::string(10, 'x') in-place

	// Équivalent à :
	// std::string temp(10, 'x');
	// opt = temp;  // Mais avec une copie supplémentaire

	// Emplace avec arguments multiples
	struct Point {
		int x, y;
		Point(int x_, int y_) : x(x_), y(y_) {}
	};

	NkOptional<Point> maybePoint;
	maybePoint.Emplace(10, 20);  // Appelle Point(10, 20) directement

	if (auto* p = maybePoint.GetIf()) {
		printf("Point(%d, %d)\n", p->x, p->y);  // Affiche : Point(10, 20)
	}
}
```

## Exemple 5 : Utilisation dans des structures de données

```cpp fragment
#include "NKCore/NkOptional.h"

struct ConfigEntry {
	nkentseu::NkOptional<int> maxRetries;
	nkentseu::NkOptional<float> timeout;
	nkentseu::NkOptional<const char*> description;

	// Méthode utilitaire pour obtenir une valeur avec fallback
	int GetMaxRetriesOrDefault(int defaultVal) const {
		return maxRetries.ValueOr(defaultVal);
	}
};

void ProcessConfig(const ConfigEntry& cfg) {
	using namespace nkentseu;

	// Utilisation des fallbacks
	int retries = cfg.GetMaxRetriesOrDefault(3);
	float timeout = cfg.timeout.ValueOr(30.0f);
	const char* desc = cfg.description.ValueOr("No description");

	printf("Retries: %d, Timeout: %.1fs, Desc: %s\n",
		   retries, timeout, desc);
}
```

## Exemple 6 : Combinaison avec NkTraits pour métaprogrammation

```cpp fragment
#include "NKCore/NkOptional.h"
#include "NKCore/NkTraits.h"

// Fonction template activée seulement si T est copiable
template<typename T>
traits::NkEnableIf_t<traits::NkIsCopyConstructible_v<T>, T>
CopyValueOr(const NkOptional<T>& opt, const T& fallback) {
	return opt.ValueOr(fallback);
}

// Fonction pour types déplaçables uniquement
template<typename T>
traits::NkEnableIf_t<traits::NkIsMoveConstructible_v<T>, T>
MoveValueOr(NkOptional<T>&& opt, T&& fallback) {
	return opt.HasValue()
		? traits::NkMove(opt.Value())
		: traits::NkMove(fallback);
}

void TraitBasedUsage() {
	using namespace nkentseu;

	NkOptional<int> numOpt = 42;
	int result = CopyValueOr(numOpt, 0);  // OK : int est copiable

	NkOptional<std::unique_ptr<int>> ptrOpt;
	// CopyValueOr(ptrOpt, nullptr);  // Erreur : unique_ptr n'est pas copiable
	auto ptr = MoveValueOr(traits::NkMove(ptrOpt), nullptr);  // OK
}
```

## Exemple 7 : Gestion d'erreurs avec optionnels

```cpp fragment
#include "NKCore/NkOptional.h"
#include <cstdio>

// Fonction qui peut échouer : retourne NkOptional<T>
nkentseu::NkOptional<int> ParseInteger(const char* str) {
	if (!str || !*str) {
		return nkentseu::NkNullOpt;  // Échec : chaîne vide
	}

	int value = 0;
	// Parsing simplifié (à remplacer par une implémentation robuste)
	while (*str >= '0' && *str <= '9') {
		value = value * 10 + (*str - '0');
		++str;
	}

	if (*str != '\0') {
		return nkentseu::NkNullOpt;  // Caractères invalides
	}

	return value;  // Succès : retourne la valeur
}

void ErrorHandlingExample() {
	using namespace nkentseu;

	const char* inputs[] = {"123", "abc", "", "456xyz"};

	for (const char* input : inputs) {
		auto result = ParseInteger(input);

		if (result.HasValue()) {
			printf("'%s' -> %d (succès)\n", input, result.Value());
		} else {
			printf("'%s' -> échec de parsing\n", input);
		}
	}
}
```

## Exemple 8 : Intégration avec d'autres modules NKCore/NKPlatform

```cpp fragment
#include "NKCore/NkOptional.h"
#include "NKPlatform/NkEnv.h"      // Pour NkEnvString
#include "NKPlatform/NkFoundationLog.h"  // Pour le logging

nkentseu::NkOptional<nkentseu::env::NkEnvString>
GetOptionalEnvVar(const char* name) {
	using namespace nkentseu;
	using namespace nkentseu::env;

	NkEnvString varName(name);
	NkEnvString value;
	NkGet(varName, value);

	if (value.Empty()) {
		return NkNullOpt;  // Variable non définie
	}

	return NkOptional<NkEnvString>(traits::NkMove(value));
}

void PlatformConfigExample() {
	using namespace nkentseu;

	auto logLevel = GetOptionalEnvVar("APP_LOG_LEVEL");

	if (logLevel.HasValue()) {
		NK_FOUNDATION_LOG_INFO("Log level from env: %s",
							   logLevel->CStr());
	} else {
		NK_FOUNDATION_LOG_INFO("Using default log level");
	}
}
```
