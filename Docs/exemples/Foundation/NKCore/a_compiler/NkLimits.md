<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkLimits.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkLimits.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit un accès portable aux limites et propriétés des types
numériques du framework NKCore.

## Exemple 1 : Accès direct aux limites des types entiers

**Compilés le 25/12/2026 : `../limites.cpp`** (sortie vérifiée par `../limites.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`<cstdio>`/`printf`, `<random>`/`std::mt19937`/`std::uniform_*_distribution` des fragments sont interdits dans Nkentseu : l'exemple utilise NkPrintln et un petit générateur congruentiel à graine fixe. `IsValidFloat` (utilisée par le fragment 5) est définie dans le fragment 3 et ne se trouve pas dans NkLimits.h.
Le fragment 2 annonçait qu'une somme de mille `0.001f` est « assez proche » de 1 avec une tolérance de 10 epsilons : mesuré, ce n'est PAS le cas (l'erreur d'arrondi cumulée dépasse 10 epsilons). Pour des sommes accumulées, prends une tolérance bien plus large.
`NkNumericLimits<T>::infinity()` et `quiet_NaN()` ne sont pas `constexpr` (seuls `min`, `max`, `epsilon` le sont).

```cpp fragment
#include "NKCore/NkLimits.h"
#include <cstdio>

void PrintIntegerLimits() {
	using namespace nkentseu;

	printf("nk_int8   : [%d, %d]\n",
		NkNumericLimits<nk_int8>::min(),
		NkNumericLimits<nk_int8>::max());

	printf("nk_uint32 : [%u, %u]\n",
		NkNumericLimits<nk_uint32>::min(),
		NkNumericLimits<nk_uint32>::max());

	printf("nk_int64  : [%lld, %lld]\n",
		static_cast<long long>(NkNumericLimits<nk_int64>::min()),
		static_cast<long long>(NkNumericLimits<nk_int64>::max()));
}
```

## Exemple 2 : Comparaison flottante avec epsilon

```cpp fragment
#include "NKCore/NkLimits.h"
#include "NKCore/NkTypeUtils.h"  // Pour NkAbs si nécessaire

namespace nkentseu {

	// Fonction générique pour comparaison flottante avec tolérance
	template <typename FloatT>
	bool FloatAlmostEqual(FloatT a, FloatT b, FloatT toleranceRatio = 1) {
		using Limits = NkNumericLimits<FloatT>;

		// Si les valeurs sont exactement égales (inclut le cas 0.0 == 0.0)
		if (a == b) {
			return true;
		}

		// Calcul de la tolérance relative basée sur l'epsilon du type
		FloatT epsilon = Limits::epsilon() * toleranceRatio;
		FloatT diff = (a > b) ? (a - b) : (b - a);  // Abs sans dépendance
		FloatT maxVal = (a > b) ? a : b;

		// Comparaison relative : diff < epsilon * max(|a|, |b|)
		return diff < epsilon * maxVal;
	}

	// Utilisation
	void CompareFloats() {
		nk_float32 expected = 0.1f + 0.2f;  // ~0.3000000119
		nk_float32 actual = 0.3f;           // ~0.3000000119 (même représentation)

		if (FloatAlmostEqual(expected, actual)) {
			printf("Values are approximately equal\n");
		}

		// Avec tolérance personnalisée pour calculs accumulés
		nk_float32 sum = 0.0f;
		for (int i = 0; i < 1000; ++i) {
			sum += 0.001f;
		}
		// sum peut être 0.999999 ou 1.000001 à cause des erreurs d'arrondi
		if (FloatAlmostEqual(sum, 1.0f, 10.0f)) {  // Tolérance 10x epsilon
			printf("Accumulated sum is close enough to 1.0\n");
		}
	}

} // namespace nkentseu
```

## Exemple 3 : Détection et gestion des valeurs spéciales flottantes

```cpp fragment
#include "NKCore/NkLimits.h"

namespace nkentseu {

	// Vérification de validité d'un flottant (pas NaN, pas infini)
	template <typename FloatT>
	bool IsValidFloat(FloatT value) {
		using Limits = NkNumericLimits<FloatT>;

		// NaN n'est jamais égal à lui-même (propriété IEEE 754)
		if (value != value) {
			return false;
		}

		// Vérification d'infini par comparaison avec la valeur d'infini
		FloatT inf = Limits::infinity();
		if (value == inf || value == -inf) {
			return false;
		}

		return true;
	}

	// Normalisation sécurisée d'une valeur flottante
	nk_float32 ClampFloat(nk_float32 value, nk_float32 minVal, nk_float32 maxVal) {
		using Limits = NkNumericLimits<nk_float32>;

		// Rejet des valeurs non-finies
		if (!IsValidFloat(value) || !IsValidFloat(minVal) || !IsValidFloat(maxVal)) {
			return 0.0f;  // Fallback safe
		}

		// Clamp manuel sans dépendance à NkClamp pour éviter les problèmes avec NaN
		if (value < minVal) { return minVal; }
		if (value > maxVal) { return maxVal; }
		return value;
	}

	// Utilisation
	void ProcessSensorData(nk_float32* readings, size_t count) {
		for (size_t i = 0; i < count; ++i) {
			readings[i] = ClampFloat(readings[i], -100.0f, 100.0f);
		}
	}

} // namespace nkentseu
```

## Exemple 4 : Code générique avec validation compile-time des types

```cpp fragment
#include "NKCore/NkLimits.h"
#include "NKCore/NkTypeUtils.h"  // Pour NkStaticAssert si nécessaire

namespace nkentseu {

	// Fonction générique qui ne compile que pour les types entiers supportés
	template <typename IntT>
	IntT SaturatingAdd(IntT a, IntT b) {
		using Limits = NkNumericLimits<IntT>;

		// Vérification compile-time que le type est supporté et entier
		static_assert(Limits::is_specialized, "Type not supported by NkNumericLimits");
		static_assert(Limits::is_integer, "SaturatingAdd requires integer types");

		if (Limits::is_signed) {
			// Addition signée avec détection d'overflow
			if ((b > 0) && (a > Limits::max() - b)) {
				return Limits::max();  // Overflow positif → saturation
			}
			if ((b < 0) && (a < Limits::min() - b)) {
				return Limits::min();  // Overflow négatif → saturation
			}
		} else {
			// Addition non-signée avec détection d'overflow
			if (b > Limits::max() - a) {
				return Limits::max();  // Overflow → saturation
			}
		}

		return static_cast<IntT>(a + b);  // Pas d'overflow, addition normale
	}

	// Utilisation
	void TestSaturatingAdd() {
		// Entiers signés
		nk_int8 a = 100, b = 50;
		nk_int8 result = SaturatingAdd(a, b);  // 127 (saturation, pas 150)

		// Entiers non-signés
		nk_uint16 x = 65000, y = 1000;
		nk_uint16 sum = SaturatingAdd(x, y);  // 65535 (saturation)

		// Ce code ne compilerait PAS (type non-entier) :
		// nk_float32 f = 1.5f;
		// auto bad = SaturatingAdd(f, f);  // Erreur: static_assert failed
	}

} // namespace nkentseu
```

## Exemple 5 : Génération de valeurs aléatoires dans les limites du type

```cpp fragment
#include "NKCore/NkLimits.h"
#include <random>  // Pour std::mt19937, etc.

namespace nkentseu {

	// Générateur de valeurs aléatoires dans la plage complète d'un type entier
	template <typename IntT>
	IntT RandomInRange(std::mt19937& rng) {
		using Limits = NkNumericLimits<IntT>;

		static_assert(Limits::is_specialized && Limits::is_integer,
			"RandomInRange requires specialized integer types");

		// Distribution uniforme sur toute la plage du type
		std::uniform_int_distribution<IntT> dist(Limits::min(), Limits::max());
		return dist(rng);
	}

	// Version pour flottants avec plage personnalisée
	template <typename FloatT>
	FloatT RandomFloatInRange(std::mt19937& rng, FloatT minVal, FloatT maxVal) {
		using Limits = NkNumericLimits<FloatT>;

		static_assert(Limits::is_specialized && !Limits::is_integer,
			"RandomFloatInRange requires specialized floating-point types");

		// Vérification de validité des bornes
		if (minVal >= maxVal || !IsValidFloat(minVal) || !IsValidFloat(maxVal)) {
			return static_cast<FloatT>(0);  // Fallback
		}

		std::uniform_real_distribution<FloatT> dist(minVal, maxVal);
		return dist(rng);
	}

	// Utilisation
	void GenerateTestData() {
		std::mt19937 rng(42);  // Seed fixe pour reproductibilité

		// Entiers
		nk_int32 randomInt = RandomInRange<nk_int32>(rng);  // [-2^31, 2^31-1]
		nk_uint8 randomByte = RandomInRange<nk_uint8>(rng);  // [0, 255]

		// Flottants
		nk_float32 randomFloat = RandomFloatInRange<nk_float32>(rng, -1.0f, 1.0f);
		nk_float64 randomDouble = RandomFloatInRange<nk_float64>(rng, 0.0, 100.0);
	}

} // namespace nkentseu
```
