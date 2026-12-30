# NKSL

Couche Runtime. NKSL est le compilateur du langage de nuanceurs de Nkentseu, le NkSL : un seul texte
(la syntaxe de GLSL, avec des annotations `@` pour les liaisons et l'étage) est compilé vers chaque
dorsal graphique.

## Ce que fait le module

- **Compiler** (`Compiler/NkSLCompiler.h`) : prétraitement, analyse, génération et cache ;
  `Compile`, `CompileWithReflection`, `CompileAllTargets`, `Validate`. `NkSLShaderLibrary` garde
  des nuanceurs nommés et les recharge à chaud.
- **Frontend** (`Frontend/`) : lexeur, analyseur syntaxique (arbre), analyse sémantique et réflexion.
- **CodeGen** (`CodeGen/`) : un générateur par cible : GLSL OpenGL, GLSL Vulkan, SPIR-V,
  HLSL DirectX 11 et 12, MSL, C++ et bytecode.
- **ShaderConvert** (`ShaderConvert/NkShaderConvert.h`) : conversion de nuanceurs existants
  (GLSL Vulkan vers SPIR-V, SPIR-V vers GLSL, HLSL, MSL) et cache des conversions sur disque.
- **VM** (`VM/`) : exécute le bytecode NkSL pour le rendu logiciel.

En-tête parapluie : `#include "NKSL/NKSL.h"`. Espace de noms : `nkentseu`.

NKSL ne connaît pas NKRHI : la conversion vers `NkShaderDesc` vit dans
`Kernel/Runtime/NKRHI/src/NKRHI/SL/`. Ce module est le vrai compilateur ; le transpileur de texte
de NKRenderer porte le même nom « NkSL » mais ne partage pas de code avec lui.

## Construire

Par Jenga, depuis la racine du dépôt ; les dépendances sont déclarées dans `NKSL.jenga`.

## Où lire la suite

- `src/NKSL/README.md` : la référence détaillée (syntaxe, correspondances par cible, exemples,
  limitations connues).
- `src/NKSL/README_SUBMODULES.md` : les bibliothèques de conversion et leur activation.
- `ROADMAP.md` : l'état du module et ce qui reste.
- La documentation de conception : `wiki/Runtime/NKSL.md` du dépôt Conception.
