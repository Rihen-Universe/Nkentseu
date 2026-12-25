<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkPlatform.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkPlatform.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier fournit les primitives pour interrogation et adaptation à
l'environnement d'exécution multi-plateforme.

## Exemple 1 : Sélection d'algorithme selon les capacités SIMD

**Compilés le 25/12/2026 : `../plateforme.cpp`** (sortie vérifiée par `../plateforme.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

`NKCore/NkMath.h`, `<immintrin.h>`, `std::string`, `std::to_string`, `NKCore/NkFoundationLog.h` (le vrai est `NKPlatform/NkFoundationLog.h`, sortie instable) et `NKENTSEU_IS_DEBUG` des fragments n'existent pas ou sont inutiles ici.
Les fonctions de mémoire alignée sont dans `nkentseu::memory` (`NkAllocateAligned`, `NkFreeAligned`, `NkConstructAligned`, `NkDestroyAligned`) et non `nkentseu::platform::memory` ; `NkIsMobile` et `NkIsEmbedded` sont dans `nkentseu` et non `nkentseu::platform` ; `NkGetPlatformInfo()` est une fonction globale (liaison C), la structure `NkPlatformInfo` est dans `nkentseu::platform`.
`NkCurrentSourceLocation` utilisée comme valeur par défaut d'un paramètre capture le lieu de l'APPEL (nom de la fonction appelante), pas celui de la fonction qui la reçoit.
Les valeurs de `NkPlatformInfo` (cœurs, mémoire, SIMD) sont celles de la machine : ne les compare jamais dans un test, seulement leur cohérence.

```cpp fragment
#include "NKCore/NkPlatform.h"
#include "NKCore/NkMath.h"

// Implémentations multiples d'une fonction de produit scalaire
float DotProduct_Scalar(const float* a, const float* b, nk_size count);
float DotProduct_SSE4(const float* a, const float* b, nk_size count);
float DotProduct_AVX2(const float* a, const float* b, nk_size count);
float DotProduct_NEON(const float* a, const float* b, nk_size count);

// Dispatcher automatique au premier appel
typedef float (*DotProductFn)(const float*, const float*, nk_size);
static DotProductFn sDotProductImpl = nullptr;

void InitializeDotProduct() {
	const auto* info = nkentseu::platform::NkGetPlatformInfo();

	// Sélection par ordre de préférence (plus optimisé en premier)
	if (info->hasAVX2) {
		sDotProductImpl = DotProduct_AVX2;
	} else if (info->hasSSE4_2) {
		sDotProductImpl = DotProduct_SSE4;
	} else if (info->hasNEON) {
		sDotProductImpl = DotProduct_NEON;
	} else {
		sDotProductImpl = DotProduct_Scalar;  // Fallback universel
	}
}

float DotProduct(const float* a, const float* b, nk_size count) {
	if (!sDotProductImpl) {
		InitializeDotProduct();  // Initialisation lazy thread-safe
	}
	return sDotProductImpl(a, b, count);
}
```

## Exemple 2 : Allocation mémoire alignée pour SIMD

```cpp fragment
#include "NKCore/NkPlatform.h"
#include <immintrin.h>  // Pour __m256 (AVX)

// Structure nécessitant un alignement 32 bytes pour AVX
struct alignas(32) SimdBuffer {
	float data[8];  // 8 floats = 32 bytes = 1 registre AVX

	// Constructeur avec allocation alignée
	static SimdBuffer* Create() {
		void* ptr = nkentseu::platform::memory::NkAllocateAligned(
			sizeof(SimdBuffer),
			alignof(SimdBuffer)  // 32 bytes
		);
		if (!ptr) return nullptr;

		// Construction in-place avec placement new
		return nkentseu::platform::memory::NkConstructAligned<SimdBuffer>(ptr);
	}

	// Destruction et libération
	void Destroy() {
		nkentseu::platform::memory::NkDestroyAligned(this);
		nkentseu::platform::memory::NkFreeAligned(this);
	}

	// Opération AVX exemple
	void LoadAndAdd(const float* source) {
		#if defined(__AVX__)
		__m256 a = _mm256_load_ps(data);      // Requiert alignement 32
		__m256 b = _mm256_loadu_ps(source);   // unaligned load si nécessaire
		__m256 result = _mm256_add_ps(a, b);
		_mm256_store_ps(data, result);         // Requiert alignement 32
		#else
		// Fallback scalaire si AVX non disponible
		for (int i = 0; i < 8; ++i) {
			data[i] += source[i];
		}
		#endif
	}
};

// Usage
void Example2() {
	SimdBuffer* buffer = SimdBuffer::Create();
	if (buffer) {
		float input[8] = {1,2,3,4,5,6,7,8};
		buffer->LoadAndAdd(input);
		buffer->Destroy();  // Détruit + libère en une étape
	}
}
```

## Exemple 3 : Logging avec localisation source automatique

```cpp fragment
#include "NKCore/NkPlatform.h"
#include "NKCore/NkFoundationLog.h"

// Macro de logging avec contexte source automatique
#define NK_LOG_WITH_LOCATION(level, msg, ...) \
do { \
	auto loc = NkCurrentSourceLocation; \
	NK_FOUNDATION_LOG_##level( \
		"[%s:%d] %s: " msg, \
		loc.FileName(), \
		loc.Line(), \
		loc.FunctionName(), \
		##__VA_ARGS__ \
	); \
} while(0)

// Usage dans du code applicatif
bool ConnectToServer(const char* host, int port) {
	NK_LOG_WITH_LOCATION(INFO, "Connecting to %s:%d", host, port);

	if (!host || host[0] == '\0') {
		NK_LOG_WITH_LOCATION(ERROR, "Invalid host parameter");
		return false;
	}

	// ... logique de connexion ...

	NK_LOG_WITH_LOCATION(DEBUG, "Connection established");
	return true;
}

// Output typique :
// [network.cpp:42] ConnectToServer: Connecting to example.com:443
// [network.cpp:45] ConnectToServer: Connection established
```

## Exemple 4 : Adaptation comportement selon type de plateforme

```cpp fragment
#include "NKCore/NkPlatform.h"
#include "NKCore/NkConfig.h"  // Pour NKENTSEU_IS_DEBUG, etc.

class ResourceLoader {
public:
	// Chargement adaptatif selon la plateforme
	bool LoadResource(const char* path) {
		// Stratégie différente selon le type de plateforme
		if (nkentseu::platform::NkIsMobile()) {
			// Mobile : chargement asynchrone pour ne pas bloquer l'UI
			return LoadResourceAsync(path);
		} else if (nkentseu::platform::NkIsEmbedded()) {
			// Embarqué : chargement minimaliste avec fallback
			return LoadResourceMinimal(path);
		} else {
			// Desktop/console : chargement synchrone avec cache
			return LoadResourceCached(path);
		}
	}

	// Ajustement de la qualité selon la mémoire disponible
	void AdjustQualitySettings() {
		const auto* info = nkentseu::platform::NkGetPlatformInfo();

		// Seuil de mémoire pour qualité haute
		constexpr nk_uint64 HIGH_QUALITY_THRESHOLD = 4ULL * 1024 * 1024 * 1024; // 4 GB

		if (info->availableMemory >= HIGH_QUALITY_THRESHOLD) {
			SetQualityPreset(HIGH);
			EnableAdvancedEffects();
		} else if (info->availableMemory >= HIGH_QUALITY_THRESHOLD / 4) {
			SetQualityPreset(MEDIUM);
			DisableRayTracing();
		} else {
			SetQualityPreset(LOW);
			DisablePostProcessing();
		}

		// Ajustement supplémentaire en mode debug pour tests
		if (NKENTSEU_IS_DEBUG) {
			EnableDebugOverlays();
		}
	}

private:
	bool LoadResourceAsync(const char* path);
	bool LoadResourceMinimal(const char* path);
	bool LoadResourceCached(const char* path);
	void SetQualityPreset(QualityLevel level);
	// ... autres membres ...
};
```

## Exemple 5 : Diagnostic système pour rapport de bug

```cpp fragment
#include "NKCore/NkPlatform.h"
#include <string>

std::string GenerateSystemReport() {
	const auto* info = nkentseu::platform::NkGetPlatformInfo();
	std::string report;

	// En-tête
	report += "=== Nkentseu System Report ===\n";

	// Informations OS
	report += "OS: ";
	report += info->osName;
	if (info->osVersion) {
		report += " ";
		report += info->osVersion;
	}
	report += "\n";

	// Informations CPU
	report += "CPU: ";
	report += info->archName;
	report += " (";
	report += std::to_string(info->cpuCoreCount);
	report += " cores, ";
	report += std::to_string(info->cpuThreadCount);
	report += " threads)\n";

	// Cache
	report += "Cache: L1=";
	report += std::to_string(info->cpuL1CacheSize / 1024);
	report += "KB, L2=";
	report += std::to_string(info->cpuL2CacheSize / 1024);
	report += "KB, L3=";
	report += std::to_string(info->cpuL3CacheSize / (1024*1024));
	report += "MB\n";

	// Mémoire
	report += "Memory: ";
	report += std::to_string(info->totalMemory / (1024*1024));
	report += "MB total, ";
	report += std::to_string(info->availableMemory / (1024*1024));
	report += "MB available\n";

	// SIMD
	report += "SIMD:";
	if (info->hasSSE) report += " SSE";
	if (info->hasSSE2) report += " SSE2";
	if (info->hasSSE3) report += " SSE3";
	if (info->hasSSE4_1) report += " SSE4.1";
	if (info->hasSSE4_2) report += " SSE4.2";
	if (info->hasAVX) report += " AVX";
	if (info->hasAVX2) report += " AVX2";
	if (info->hasAVX512) report += " AVX-512";
	if (info->hasNEON) report += " NEON";
	report += "\n";

	// Build info
	report += "Build: ";
	report += info->buildType;
	report += info->isDebugBuild ? " (Debug)" : " (Release)";
	report += ", ";
	report += info->isSharedLibrary ? "Shared" : "Static";
	report += " library\n";

	// Footer
	report += "==============================\n";

	return report;
}

// Usage : attacher ce rapport aux tickets de bug
void ReportCrash(const char* message) {
	std::string report = GenerateSystemReport();
	report += "\nError: ";
	report += message;

	// Envoyer au serveur de collecte de crash ou écrire dans un fichier
	SaveCrashReport(report);
}
```
