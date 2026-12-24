<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkMathApi.h

Explications détaillées sorties des commentaires de `NkMathApi.h` (les commentaires gardent le court).

## `symbole`

@defgroup MathBuildConfig Configuration du Build NKMath

Ces macros sont INDÉPENDANTES de celles de NKPlatform :
 - NKENTSEU_MATH_BUILD_SHARED_LIB : Compiler NKMath en bibliothèque partagée
 - NKENTSEU_MATH_STATIC_LIB : Utiliser NKMath en mode bibliothèque statique
 - NKENTSEU_MATH_HEADER_ONLY : Mode header-only (tout inline)

@note NKMath et NKPlatform peuvent avoir des modes de build différents.
Exemple valide : NKPlatform en DLL + NKMath en static.

@example CMakeLists.txt
@code
# NKMath en DLL, NKPlatform en static
target_compile_definitions(nkmath PRIVATE NKENTSEU_MATH_BUILD_SHARED_LIB)
target_compile_definitions(nkmath PRIVATE NKENTSEU_STATIC_LIB)  # Pour NKPlatform

# NKMath en static, NKPlatform en DLL
target_compile_definitions(monapp PRIVATE NKENTSEU_MATH_STATIC_LIB)
# (NKPlatform en DLL par défaut, pas de define nécessaire)
@endcode

## `defined`

### Surcharge 1

@def NKENTSEU_MATH_API
@note Cette macro utilise NKENTSEU_PLATFORM_API_EXPORT/IMPORT comme base,
garantissant la compatibilité multiplateforme sans duplication.

@example
@code
// Dans un header public de NKMath :
NKENTSEU_MATH_API void Math_Initialize();

// Pour compiler NKMath en DLL : -DNKENTSEU_MATH_BUILD_SHARED_LIB
// Pour utiliser NKMath en DLL : (aucun define, import par défaut)
// Pour utiliser NKMath en static : -DNKENTSEU_MATH_STATIC_LIB
@endcode

### Surcharge 2

@def NKENTSEU_MATH_CLASS_EXPORT
@example
@code
class NKENTSEU_MATH_CLASS_EXPORT Matrix4x4 {
public:
    void SetIdentity();
};
@endcode

### Surcharge 3

@defgroup MathApiReuse Réutilisation des Macros NKPlatform

Pour éviter la duplication, NKMath réutilise directement les macros
de NKPlatform. Voici les équivalences :

| Besoin dans NKMath | Macro à utiliser | Source |
|-------------------|-----------------|--------|
| Dépréciation | `NKENTSEU_DEPRECATED` | NKPlatform |
| Dépréciation avec message | `NKENTSEU_DEPRECATED_MESSAGE(msg)` | NKPlatform |
| Alignement cache | `NKENTSEU_ALIGN_CACHE` | NKPlatform |
| Alignement SIMD 16/32/64 | `NKENTSEU_ALIGN_16`, etc. | NKPlatform |
| Liaison C | `NKENTSEU_EXTERN_C_BEGIN/END` | NKPlatform |
| Pragmas | `NKENTSEU_PRAGMA(x)` | NKPlatform |
| Gestion warnings | `NKENTSEU_DISABLE_WARNING_*` | NKPlatform |
| Symbole local | `NKENTSEU_API_LOCAL` | NKPlatform |
| Vectorisation | `NKENTSEU_SIMD_*` | NKPlatform |

@example
@code
// Dépréciation dans NKMath (pas de NKENTSEU_MATH_DEPRECATED) :
NKENTSEU_DEPRECATED_MESSAGE("Utiliser Matrix4x4::CreatePerspective()")
NKENTSEU_MATH_API void Legacy_CreateProjection(float fov, float aspect);

// Alignement SIMD dans NKMath (pas de NKENTSEU_MATH_ALIGN_16) :
struct NKENTSEU_ALIGN_16 NKENTSEU_MATH_CLASS_EXPORT Vector4 {
    float x, y, z, w;  // 16 bytes, aligné pour SSE/NEON
};

// Fonction vectorisée critique :
NKENTSEU_MATH_API_FORCE_INLINE
NKENTSEU_SIMD_CALL
Vector4 Vector4_Multiply(const Vector4& a, const Vector4& b);
@endcode

