<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkTraits.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkTraits.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit une implémentation complète des traits de type C++
sans dépendance STL, avec des extensions spécifiques à NKCore.

## Exemple 1 : Utilisation basique des traits de classification

**Compilés le 25/12/2026 : `../traits.cpp`** (sortie vérifiée par `../traits.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`std::unique_ptr`, `ProcessCharacter`, `ProcessNative128`, `_mul128` et les `IsIntegral_v` sans préfixe des fragments n'existent pas ou ne conviennent pas : l'exemple reste sans bibliothèque standard.
`traits_alias` reprend les mêmes noms AVEC leur préfixe Nk (`NkIsIntegral_v`, pas `IsIntegral_v`).
Défaut du code : `NkIsTriviallyCopyable` ne reconnaît que les types arithmétiques et les pointeurs ; une structure simple `{int; float}` n'est donc ni `NkIsTrivial_v` ni `NkIsPOD_v`, contrairement à ce que dit l'exemple 5 d'origine. Banc : `banc_defaut_traits_struct.cpp` (code 1). CORRIGÉ le 26/12/2026 : `NkIsTriviallyCopyable` utilise l'intrinsèque du compilateur ; la structure simple est triviale et POD.

```cpp fragment
#include "NKCore/NkTraits.h"

void BasicTraitUsage() {
	using namespace nkentseu::traits;

	// Vérification de type
	static_assert(NkIsIntegral_v<int> == true);
	static_assert(NkIsFloatingPoint_v<double> == true);
	static_assert(NkIsPointer_v<int*> == true);
	static_assert(NkIsArray_v<int[10]> == true);

	// Comparaison de type
	static_assert(NkIsSame_v<int, int> == true);
	static_assert(NkIsSame_v<int, const int> == false);

	// Suppression de qualifications
	static_assert(NkIsSame_v<NkRemoveConst_t<const int>, int>);
	static_assert(NkIsSame_v<NkRemoveCV_t<const volatile double>, double>);
}
```

## Exemple 2 : Métaprogrammation conditionnelle avec SFINAE

```cpp fragment
#include "NKCore/NkTraits.h"

// Fonction template activée seulement pour les types intégraux
template<typename T>
NkEnableIf_t<NkIsIntegral_v<T>, T> AddOne(T value) {
	return value + 1;
}

// Fonction template activée seulement pour les types flottants
template<typename T>
NkEnableIf_t<NkIsFloatingPoint_v<T>, T> AddOne(T value) {
	return value + 1.0f;
}

// Sélection conditionnelle de type
template<typename T>
using SmartPointer = NkConditional_t<
	NkIsTriviallyDestructible<T>,
	T*,  // Pour les types triviaux, utiliser un pointeur brut
	std::unique_ptr<T>  // Pour les types complexes, utiliser unique_ptr
>;
```

## Exemple 3 : Traits spécifiques NKCore pour les caractères

```cpp fragment
#include "NKCore/NkTraits.h"

template<typename CharType>
NkEnableIf_t<NkIsCharacterType_v<CharType>, void> ProcessString(const CharType* str) {
	// Cette fonction ne compile que pour les types caractère NKCore valides
	while (*str) {
		ProcessCharacter(*str++);
	}
}

void TestCharacterProcessing() {
	ProcessString("Hello");        // char*
	ProcessString(L"World");       // wchar_t*
	ProcessString(u8"UTF-8");      // char8_t*
	ProcessString(u"UTF-16");      // char16_t*
	ProcessString(U"UTF-32");      // char32_t*

	// ProcessString(123);         // Erreur de compilation : int n'est pas un caractère
}
```

## Exemple 4 : Vérification de support de plateforme pour les types 128-bit

```cpp fragment
#include "NKCore/NkTraits.h"

template<typename T>
void SafeProcess128Bit(const T& value) {
	if constexpr (NkIsPlatformSupported_v<T>) {
		// Traitement optimisé pour les types 128-bit natifs
		ProcessNative128(value);
	} else {
		// Fallback pour les structures émulées
		ProcessEmulated128(value);
	}
}

void Test128BitSupport() {
	nk_uint64 a = 1, b = 2;

	#if NKENTSEU_INT128_AVAILABLE
		nk_uint128 result = static_cast<nk_uint128>(a) * b;
		SafeProcess128Bit(result);  // Utilise ProcessNative128
	#else
		// Utilisation de la structure émulée
		nk_uint128 emulated{b, a};
		SafeProcess128Bit(emulated);  // Utilise ProcessEmulated128
	#endif
}
```

## Exemple 5 : Utilisation des nouveaux traits ajoutés (trivial, POD, etc.)

```cpp fragment
#include "NKCore/NkTraits.h"

struct TrivialStruct {
	int x;
	float y;
};

struct NonTrivialStruct {
	NonTrivialStruct() = default;
	NonTrivialStruct(const NonTrivialStruct&) { /\* custom copy *\/ }
	int data;
};

void TestExtendedTraits() {
	using namespace nkentseu::traits;

	// Vérification de trivialité
	static_assert(NkIsTrivial_v<TrivialStruct> == true);
	static_assert(NkIsTrivial_v<NonTrivialStruct> == false);

	// Vérification de POD
	static_assert(NkIsPOD_v<TrivialStruct> == true);
	static_assert(NkIsPOD_v<int> == true);
	static_assert(NkIsPOD_v<std::string> == false);

	// Vérification de standard layout
	static_assert(NkIsStandardLayout_v<TrivialStruct> == true);

	// Taille en bits
	static_assert(NkBitSize_v<uint32> == 32);
	static_assert(NkBitSize_v<uint64> == 64);

	// Vérification de type vide
	struct Empty {};
	static_assert(NkIsEmpty_v<Empty> == true);
}
```

## Exemple 6 : Combinaison avec d'autres modules NKCore

```cpp fragment
#include "NKCore/NkTypes.h"
#include "NKCore/NkTraits.h"
#include "NKPlatform/NkPlatformDetect.h"

// Template sécurisé pour les types NKCore
template<typename T>
NkEnableIf_t<
	NkIsArithmetic_v<T> &&
	NkIsPlatformSupported_v<T> &&
	(NkBitSize_v<T> >= 32),
	T
> SafeMultiply(T a, T b) {
	// Multiplication sécurisée pour les types arithmétiques >= 32 bits
	#ifdef NKENTSEU_PLATFORM_WINDOWS
		// Implémentation Windows-specific si nécessaire
		return _mul128(a, b, nullptr);
	#else
		return a * b;
	#endif
}

void TestSafeArithmetic() {
	nk_uint32 result32 = SafeMultiply(nk_uint32(1000), nk_uint32(2000));
	nk_uint64 result64 = SafeMultiply(nk_uint64(1000000), nk_uint64(2000000));

	// SafeMultiply(nk_uint8(10), nk_uint8(20));  // Erreur : < 32 bits
	// SafeMultiply("hello", "world");           // Erreur : non arithmétique
}
```

## Exemple 7 : Utilisation de l'alias namespace pour une syntaxe concise

```cpp fragment
#include "NKCore/NkTraits.h"

// Utilisation de l'alias pour une syntaxe plus concise
using namespace nkentseu::traits_alias;

template<typename T>
concept IntegralType = IsIntegral_v<T>;

template<IntegralType T>
T Square(T x) {
	return x * x;
}

// Ou sans concepts C++20 :
template<typename T>
EnableIf_t<IsIntegral_v<T>, T> Cube(T x) {
	return x * x * x;
}

void TestAliasUsage() {
	int result1 = Square(5);    // OK
	float result2 = Square(5.0f);  // Erreur de compilation

	int result3 = Cube(3);      // OK
	// float result4 = Cube(3.0f);  // Erreur de compilation
}
```
