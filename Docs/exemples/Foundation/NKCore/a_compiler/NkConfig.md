<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

# Exemples non compilés de NkConfig.h

Déplacés le 24/12/2026 depuis la fin de `Kernel/Foundation/NKCore/src/NKCore/NkConfig.h`, où ils étaient en commentaire. Rien ici n'est
compilé : chaque bloc est un fragment, à vérifier avant usage. Les compiler et les ranger avec les exemples
compilés du module reste à faire.

Ce fichier centralise la configuration globale du framework NKCore.

## Exemple 1 : Configuration de build via CMake

**Compilés le 25/12/2026 : `../configuration.cpp`** (sortie vérifiée par `../configuration.attendu`). Ce qui ne compilait pas ou ne
valait plus, et ce que l'exemple compilé fait à la place :

Les fragments 1 (CMake), 4 (script Python de validation) et 5 (générateur de documentation avec `<fstream>`, `<regex>` et `std::ofstream`) ne sont pas du C++ Nkentseu exécutable ; ils sont dans la page à titre d'illustration.
`NKENTSEU_IS_DEBUG`, `NKENTSEU_ENABLE_PROFILING_ONLY`, `NKCore/NkFoundationLog.h` (le vrai chemin est `NKPlatform/NkFoundationLog.h`) et `NKCore/NkSystemInfo.h` n'existent pas. Le mode se teste avec `NKENTSEU_DEBUG` / `NKENTSEU_RELEASE`, qui sont exclusifs.
`bool x = defined(NKENTSEU_ENABLE_SIMD);` du fragment 3 ne compile pas : `defined` ne s'écrit que dans un `#if`.
Les valeurs de la configuration (niveau de journal, assertions) dépendent du mode de construction : un test ne doit comparer que des invariants, comme le fait l'exemple.

```cpp fragment
# CMakeLists.txt - Configuration du projet

cmake_minimum_required(VERSION 3.15)
project(MyNKCoreApp)

# Options de build
option(BUILD_DEBUG "Build in debug mode" ON)
option(ENABLE_SIMD "Enable SIMD optimizations" ON)
option(ENABLE_PROFILING "Enable performance profiling" OFF)

# Flags de compilation selon l'option
if(BUILD_DEBUG)
	add_definitions(-DNKENTSEU_DEBUG)
	set(CMAKE_BUILD_TYPE Debug)
else()
	add_definitions(-DNDEBUG -DNKENTSEU_RELEASE)
	set(CMAKE_BUILD_TYPE Release)
endif()

# Options supplémentaires
if(ENABLE_SIMD)
	if(MSVC)
		add_compile_options(/arch:AVX2)  # Ou /arch:SSE2 pour compatibilité
	elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		add_compile_options(-march=native)  # Ou -msse2 -mavx2 pour ciblage précis
	endif()
else()
	add_definitions(-DNKENTSEU_DISABLE_SIMD)
endif()

if(ENABLE_PROFILING)
	add_definitions(-DNKENTSEU_PROFILE)
endif()

# Inclure NKCore
add_subdirectory(external/NKCore)
target_link_libraries(MyNKCoreApp PRIVATE NKCore)
```

## Exemple 2 : Code conditionnel selon la configuration

```cpp fragment
#include "NKCore/NkConfig.h"
#include "NKCore/NkFoundationLog.h"

void InitializeSubsystem() {
	// Logging conditionnel selon le niveau configuré
	#if NKENTSEU_LOG_LEVEL >= 4  // DEBUG
		NK_FOUNDATION_LOG_DEBUG("Initializing subsystem with verbose logging");
	#elif NKENTSEU_LOG_LEVEL >= 3  // INFO
		NK_FOUNDATION_LOG_INFO("Initializing subsystem");
	#endif

	// Assertions seulement en debug
	NKENTSEU_ASSERT_MSG(CheckPrerequisites(), "Subsystem prerequisites not met");

	// Code de profiling seulement si activé
	NKENTSEU_ENABLE_PROFILING_ONLY(
		NKENTSEU_PROFILE_SCOPE("InitializeSubsystem");
	)

	// Allocation avec alignement configuré
	void* buffer = AlignedAllocate(
		BUFFER_SIZE,
		NKENTSEU_DEFAULT_ALIGNMENT  // 16 si SIMD, 8 sinon
	);

	// Thread pool avec nombre de threads configuré
	#if defined(NKENTSEU_ENABLE_THREADING)
		ThreadPool pool(NKENTSEU_DEFAULT_THREAD_COUNT);  // 0 = auto-detect
		pool.SubmitTask([](){ /\* ... *\/ });
	#else
		// Fallback single-thread
		ExecuteTaskDirectly();
	#endif
}
```

## Exemple 3 : Configuration runtime basée sur les macros compile-time

```cpp fragment
#include "NKCore/NkConfig.h"
#include "NKCore/NkSystemInfo.h"

class AppConfig {
public:
	static AppConfig& Instance() {
		static AppConfig instance;
		return instance;
	}

	// Paramètres influencés par la configuration compile-time
	struct BuildFlags {
		bool isDebug = NKENTSEU_IS_DEBUG;
		bool hasAssertions = defined(NKENTSEU_ENABLE_ASSERTS);
		bool hasMemoryTracking = defined(NKENTSEU_ENABLE_MEMORY_TRACKING);
		bool hasSIMD = defined(NKENTSEU_ENABLE_SIMD);
		int logLevel = NKENTSEU_LOG_LEVEL;
	};

	const BuildFlags& GetBuildFlags() const {
		return m_buildFlags;
	}

	// Ajustements runtime basés sur les capacités détectées
	void OptimizeForHardware() {
		#if defined(NKENTSEU_ENABLE_SIMD)
			if (nkentseu::SystemInfo::HasAVX2()) {
				m_processingMode = ProcessingMode::AVX2;
			} else if (nkentseu::SystemInfo::HasSSE2()) {
				m_processingMode = ProcessingMode::SSE2;
			} else {
				m_processingMode = ProcessingMode::Scalar;
			}
		#else
			m_processingMode = ProcessingMode::Scalar;  // Fallback si SIMD désactivé
		#endif

		// Nombre de threads : config compile-time ou override runtime
		m_threadCount = (NKENTSEU_DEFAULT_THREAD_COUNT > 0)
			? NKENTSEU_DEFAULT_THREAD_COUNT
			: nkentseu::SystemInfo::GetLogicalCoreCount();
	}

private:
	BuildFlags m_buildFlags;
	ProcessingMode m_processingMode = ProcessingMode::Scalar;
	int m_threadCount = 1;
};
```

## Exemple 4 : Validation de configuration dans un script de build

```cpp fragment
# validate_config.py - Script de validation pré-build

import sys
import re

def validate_config(config_file):
	with open(config_file, 'r') as f:
		content = f.read()

	errors = []

	# Vérifier conflits Debug/Release
	if '#define NKENTSEU_DEBUG' in content and '#define NKENTSEU_RELEASE' in content:
		errors.append("ERROR: Both DEBUG and RELEASE defined")

	# Vérifier cohérence SIMD
	if 'NKENTSEU_ENABLE_SIMD' in content:
		if 'NKENTSEU_CPU_HAS_SSE2' not in content and 'NKENTSEU_CPU_HAS_NEON' not in content:
			errors.append("WARNING: SIMD enabled but no CPU feature detected")

	# Vérifier niveau de log valide
	log_level_match = re.search(r'#define NKENTSEU_LOG_LEVEL\s+(\d+)', content)
	if log_level_match:
		level = int(log_level_match.group(1))
		if not (0 <= level <= 5):
			errors.append(f"ERROR: Invalid LOG_LEVEL {level} (must be 0-5)")

	if errors:
		print("Configuration validation failed:")
		for err in errors:
			print(f"  - {err}")
		return False
	return True

if __name__ == "__main__":
	config_path = sys.argv[1] if len(sys.argv) > 1 else "NKCore/NkConfig.h"
	sys.exit(0 if validate_config(config_path) else 1)
```

## Exemple 5 : Documentation générée depuis les macros de config

```cpp fragment
// generate_config_docs.cpp - Extrait la configuration pour documentation

#include <iostream>
#include <fstream>
#include <regex>
#include "NKCore/NkConfig.h"  // Inclure après définition des macros personnalisées

void GenerateConfigMarkdown() {
	std::ofstream out("CONFIGURATION.md");

	out << "# Configuration du Framework NKCore\n\n";
	out << "Ce document liste les macros de configuration disponibles.\n\n";

	// Exemple d'extraction automatique (pseudo-code)
	auto ExtractMacroDocs = [](const std::string& group) {
		// Parser les commentaires Doxygen des macros du groupe
		// Générer une table Markdown : Macro | Description | Valeur par défaut
	};

	out << "## Modes de Build\n";
	out << "| Macro | Description | Défaut |\n";
	out << "|-------|-------------|--------|\n";
	out << "| `NKENTSEU_DEBUG` | Mode développement avec assertions | Auto si pas RELEASE |\n";
	out << "| `NKENTSEU_RELEASE` | Mode production optimisé | Auto si NDEBUG |\n";
	// ... autres groupes ...

	out << "\n## Exemple d'utilisation\n";
	out << "```cmake\n";
	out << "add_definitions(-DNKENTSEU_DEBUG -DNKENTSEU_ENABLE_PROFILING)\n";
	out << "```\n";
}
```
