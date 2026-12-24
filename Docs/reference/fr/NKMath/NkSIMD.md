<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkSIMD.h

Explications détaillées sorties des commentaires de `NkSIMD.h` (les commentaires gardent le court).

## `symbole`

### Surcharge 1

@defgroup SimdVectorTypes Types vectoriels unifiés pour portabilité
@note
  - nk_simd_vec4f : 4 flottants en parallèle (SSE/NEON)
  - nk_simd_vec8f : 8 flottants en parallèle (AVX2 uniquement)
  - Alignement : les types natifs requièrent un alignement 16/32 bytes
  - ABI : les fonctions retournant ces types utilisent l'ABI vectoriel de la plateforme

@warning
  - Ces types ne doivent pas être stockés dans des structures non-alignées
  - Pour un stockage générique, préférer nk_float32[4] ou nk_float32[8]
  - Les opérations sur ces types nécessitent des intrinsics, pas d'opérateurs C++ natifs

### Surcharge 2

@note
  - Algorithme : approximation rsqrt + 3 itérations Newton-Raphson
  - Précision : ~7 ULP (Units in Last Place) après 3 itérations
  - Performance : ~12-18 cycles totaux soit 3-4.5 cycles/élément
  - vs scalaire : 25-30 cycles/élément → speedup 6-10x
@warning
  - Comportement pour x < 0 : retourne 0.0f (robustesse, pas NaN)
  - Nécessite un alignement 16 bytes des données d'entrée/sortie

### Surcharge 3

@note
  - Algorithme : réduction de range + polynôme de Chebyshev degré 4
  - Précision : ~7 ULP sur range [-ln(2), ln(2)] après réduction
  - Performance : ~25-35 cycles totaux soit 6-9 cycles/élément
  - vs std::exp : 50-80 cycles/élément → speedup 6-10x
@warning
  - Précision réduite vs exp() standard : ne pas utiliser pour calculs critiques
  - Overflow possible pour |x| > 80 : retourne FLT_MAX ou 0 selon le signe

### Surcharge 4

@note
  - Algorithme : réduction modulo 2π + interpolation LUT 4096 entrées + raffinement Chebyshev
  - Précision : ~5 ULP avec raffinement, ~2e-4 erreur max sans
  - Performance : ~30-45 cycles totaux soit 7-11 cycles/élément
  - vs std::sin : 80-120 cycles/élément → speedup 8-15x
@warning
  - Précision réduite : ne pas utiliser pour calculs géométriques critiques
  - La LUT n'est pas incluse ici : à lier séparément ou générer à la compilation

## `NK_SIMD_CONST_HALF_8`

@defgroup SimdConstants Constantes SIMD pour optimisation
@note
  - Les constantes sont définies uniquement si SIMD disponible
  - En fallback, utiliser les constantes scalaires de nkentseu::math::constants

## `NkSqrtVec8`

@note
  - Même algorithme que NkSqrtVec4 mais avec registres 256-bit
  - Performance : ~20-28 cycles totaux soit 2.5-3.5 cycles/élément
  - vs scalaire : speedup 8-12x pour batch de 8 éléments
@warning
  - Requiert CPU avec support AVX2 (vérifié à la compilation)
  - Alignement 32 bytes requis pour les données

## `NkExpFastVec8`

@note
  - Même algorithme que NkExpFastVec4 avec registres 256-bit
  - Performance : ~40-55 cycles totaux soit 5-7 cycles/élément
  - vs std::exp : speedup 8-15x pour batch de 8 éléments

## `NkSinFastVec8`

@note
  - Même algorithme que NkSinFastVec4 avec registres 256-bit
  - Performance : ~50-70 cycles totaux soit 6-9 cycles/élément
  - vs std::sin : speedup 10-18x pour batch de 8 éléments

## `NkSqrtBatch4`

@note
  - Modifie le tableau in-place : values[i] = √values[i]
  - Utilise NkSqrtVec4 en boucle pour traiter par blocs de 4
  - Performance : ~3-4 cycles/élément vs 25-30 cycles en scalaire
@warning
  - Le tableau DOIT être aligné sur 16 bytes (utiliser NKENTSEU_ALIGN_16)
  - count DOIT être multiple de 4 : les éléments excédentaires sont ignorés
  - Comportement indéfini si values[i] < 0 : retourne 0.0f (robustesse)

## `NkSqrtBatch8`

@note
  - Modifie le tableau in-place : values[i] = √values[i]
  - Utilise NkSqrtVec8 en boucle pour traiter par blocs de 8
  - Performance : ~2.5-3.5 cycles/élément vs 25-30 cycles en scalaire
@warning
  - Requiert CPU avec support AVX2 (vérifié à la compilation)
  - Le tableau DOIT être aligné sur 32 bytes (utiliser NKENTSEU_ALIGN_32)
  - count DOIT être multiple de 8 : les éléments excédentaires sont ignorés

## `NkExpBatch8`

@note
  - Modifie le tableau in-place : values[i] ≈ e^values[i]
  - Utilise NkExpFastVec8 en boucle pour traiter par blocs de 8
  - Précision : ~7 ULP, suffisant pour graphisme/physique approximative
@warning
  - Précision réduite vs std::exp : ne pas utiliser pour calculs financiers/scientifiques
  - Overflow possible pour |x| > 80 : retourne FLT_MAX ou 0 selon le signe

## `NkSinBatch8`

@note
  - Modifie le tableau in-place : values[i] ≈ sin(values[i])
  - Utilise NkSinFastVec8 en boucle pour traiter par blocs de 8
  - Précision : ~5 ULP avec raffinement Chebyshev
@warning
  - Précision réduite vs std::sin : ne pas utiliser pour géométrie critique
  - La LUT 4096 entrées doit être liée séparément ou générée à la compilation

## `NkCosBatch8`

@note
  - Modifie le tableau in-place : values[i] ≈ cos(values[i])
  - Utilise NkCosFastVec8 en boucle pour traiter par blocs de 8
  - Même précision et performance que NkSinBatch8

## `NkSimdIsAvailable`

@note
  - Vérifie les defines de compilation, pas les capacités CPU runtime
  - Pour une détection runtime CPU, utiliser NKPlatform/NkCpuDetect.h
  - Utile pour choisir dynamiquement entre fallback et SIMD dans du code générique

