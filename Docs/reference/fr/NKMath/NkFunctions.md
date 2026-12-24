<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkFunctions.h

Explications détaillées sorties des commentaires de `NkFunctions.h` (les commentaires gardent le court).

## `symbole`

@defgroup MathMacroCleanup Nettoyage des Macros Legacy
@internal

NkMacros.h peut définir des macros fonctionnelles (NkMin(x,y), etc.)
qui entreraient en conflit avec nos fonctions NkMin<T>(x,y).
Ces undef garantissent que les appels résolvent vers nos fonctions.

@note
  - Les macros sont undef uniquement dans ce scope de compilation
  - Le code legacy utilisant les macros doit inclure NkMacros.h après ce fichier
  - Préférer les fonctions templates pour type-safety et débogage amélioré

## `nkentseu`

@def NK_FORCE_INLINE
@note Alias vers NKENTSEU_FORCE_INLINE depuis NkPlatformInline.h

@example
@code
NK_FORCE_INLINE float32 NkSquare(float32 x) noexcept {
    return x * x;  // Sera inliné même en mode debug si supporté
}
@endcode

## `π`

@defgroup MathConstants Constantes Mathématiques et Physiques
@note
  - Toutes les constantes sont constexpr : évaluées à la compilation
  - Suffixes : kPiF (float32), kPi (float64) pour clarté
  - Précision : valeurs avec 20+ décimales pour minimiser l'erreur d'arrondi

@example
@code
// Utilisation des constantes
float32 circumference = 2.0f * nkentseu::math::constants::kTauF * radius;
float64 energy = nkentseu::math::constants::kPlanck * frequency;

// Comparaison avec epsilon adapté
if (nkentseu::math::NkFabs(a - b) < nkentseu::math::constants::kCompareAbsEpsilonF) {
    // a et b sont "égaux" en précision float32
}
@endcode

## `NK_PI_F`

@defgroup LegacyMathConstants Constantes Legacy pour Compatibilité
@deprecated Préférer nkentseu::math::constants::k* pour nouveau code

Ces constantes sont fournies pour éviter de casser le code existant
qui utilise les noms legacy (NK_PI_F, PI, etc.). Elles seront
potentiellement supprimées dans une future version majeure.

@example
@code
// Ancien code (encore supporté)
float area = NK_PI_F * radius * radius;

// Nouveau code recommandé
float area = nkentseu::math::constants::kPiF * radius * radius;
@endcode

## `radians`

@defgroup AngleConversionHelpers Helpers de Conversion d'Angles
@note
  - DEG_TO_RAD_F/D : facteur de conversion degrés → radians
  - RAD_TO_DEG_F/D : facteur de conversion radians → degrés
  - Toutes les fonctions sont noexcept et NK_FORCE_INLINE

@example
@code
// Conversion simple
float32 angleRad = nkentseu::math::NkRadiansFromDegrees(45.0f);
// angleRad == 0.785398... (π/4)

// Conversion dans une expression trigonométrique
float32 elevationDeg = 30.0f;
float32 height = distance * nkentseu::math::NkSin(
    nkentseu::math::NkRadiansFromDegrees(elevationDeg)
);
@endcode

## `NkAbs`

@defgroup BasicMathFunctions Fonctions Mathématiques de Base
@note
  - NkAbs/NkFabs : distingués pour entiers (Abs) vs flottants (Fabs)
  - NkMin/NkMax : templates pour types comparables + surcharges initializer_list
  - NkClamp/NkSaturate : clamp générique et saturation [0,1] shortcut

@example
@code
// Valeur absolue
int32 dist = nkentseu::math::NkAbs(position - target);
float32 magnitude = nkentseu::math::NkFabs(velocity);

// Min/Max avec deux arguments
float32 clamped = nkentseu::math::NkMax(0.0f, nkentseu::math::NkMin(1.0f, value));

// Min/Max avec liste d'arguments (C++11 initializer_list)
float32 minVal = nkentseu::math::NkMin({1.2f, -3.4f, 5.6f, -7.8f});  // -7.8f

// Clamp générique
int32 index = nkentseu::math::NkClamp(userIndex, 0, arraySize - 1);

// Saturation [0,1] pour facteurs de mélange
float32 t = nkentseu::math::NkSaturate(alpha);  // Équivalent à Clamp(alpha, 0, 1)
@endcode

## `NkMin`

@note
  - Complexité O(n) avec n = list.size()
  - Retourne T{} (valeur par défaut) si liste vide : comportement défini

@example
@code
float32 minVal = nkentseu::math::NkMin({3.14f, 1.41f, 2.71f, 0.57f});  // 0.57f
@endcode

## `NkClamp`

@note
  - Ne vérifie pas que lo <= hi : comportement indéfini si lo > hi
  - Préférer NkSaturate pour clamping [0,1] courant en graphisme

@example
@code
// Clamp d'index de tableau
int32 safeIndex = nkentseu::math::NkClamp(userIndex, 0, arraySize - 1);

// Clamp de paramètre de lerp
float32 t = nkentseu::math::NkClamp(interpolationFactor, 0.0f, 1.0f);
@endcode

## `NkSaturate`

@note
  - Shortcut courant en graphisme pour facteurs de mélange, UV coords, etc.
  - Équivalent à NkClamp(v, static_cast<T>(0), static_cast<T>(1))

@example
@code
// Saturation d'alpha pour blending
float32 alpha = nkentseu::math::NkSaturate(rawAlpha);

// Saturation de coordonnées de texture
vec2 uv = nkentseu::math::NkSaturate(unclampedUV);
@endcode

## `tolérance`

@defgroup FloatComparisonFunctions Comparaisons Flottantes Robustes
@note
  - NkIsNearlyZero : teste si |value| <= absEpsilon
  - NkNearlyEqual : teste |a-b| <= max(absEpsilon, relEpsilon * max(|a|,|b|))
  - Epsilon par défaut : constants::kCompareAbsEpsilon* et kCompareRelEpsilon*

@warning
  - Ne pas utiliser pour comparer avec zéro exact : préférer NkIsNearlyZero
  - Les epsilon doivent être adaptés à l'échelle des valeurs comparées

@example
@code
// Test de quasi-nullité
if (nkentseu::math::NkIsNearlyZero(velocity)) {
    // Objet considéré comme immobile
    StopPhysicsSimulation();
}

// Comparaison avec tolérance adaptative
if (nkentseu::math::NkNearlyEqual(positionA, positionB)) {
    // Positions considérées comme identiques
    MergeEntities();
}

// Comparaison avec epsilon personnalisé pour haute précision
if (nkentseu::math::NkNearlyEqual(a, b, 1e-10f, 1e-8f)) {
    // Comparaison plus stricte que le défaut
}
@endcode

## `NkNearlyEqual`

@note
  - Algorithme : |a-b| <= max(absEpsilon, relEpsilon * max(|a|,|b|))
  - Gère correctement les cas où a ou b sont proches de zéro
  - Plus robuste que la simple comparaison |a-b| <= epsilon

## `inférieur`

@defgroup RoundingFunctions Fonctions d'Arrondi
@note
  - Implémentations dans NkFunctions.cpp avec export NKENTSEU_MATH_API
  - Comportement conforme à IEEE 754 quand possible
  - Retourne la valeur inchangée si déjà entière ou non-finie

@example
@code
// Arrondi vers le bas (floor)
float32 f1 = nkentseu::math::NkFloor(3.7f);   // 3.0f
float32 f2 = nkentseu::math::NkFloor(-3.7f);  // -4.0f

// Arrondi vers le haut (ceil)
float32 c1 = nkentseu::math::NkCeil(3.2f);    // 4.0f
float32 c2 = nkentseu::math::NkCeil(-3.2f);   // -3.0f

// Arrondi vers zéro (trunc)
float32 t1 = nkentseu::math::NkTrunc(3.9f);   // 3.0f
float32 t2 = nkentseu::math::NkTrunc(-3.9f);  // -3.0f

// Arrondi au plus proche (round, half-away-from-zero)
float32 r1 = nkentseu::math::NkRound(3.5f);   // 4.0f
float32 r2 = nkentseu::math::NkRound(-3.5f);  // -4.0f
@endcode

## `carrée`

@defgroup PowerLogFunctions Fonctions de Puissance et Logarithmes
@note
  - NkSqrt/NkRsqrt : racine carrée et inverse (optimisable via hardware)
  - NkExp/NkLog : exponentielle et logarithme naturel
  - NkLog10/NkLog2 : wrappers optimisés via NkLog et constantes
  - NkPow/NkPowInt : puissance réelle et puissance entière (plus rapide)

@warning
  - NkSqrt/NkLog : comportement indéfini pour arguments négatifs
  - NkRsqrt : retourne Inf pour x=0, NaN pour x<0
  - Vérifier les préconditions avant appel pour éviter NaN/Inf

@example
@code
// Distance euclidienne avec sqrt
float32 distance = nkentseu::math::NkSqrt(dx*dx + dy*dy + dz*dz);

// Normalisation rapide avec rsqrt (1/sqrt(x))
float32 invLen = nkentseu::math::NkRsqrt(dotProduct);
vec3 normalized = velocity * invLen;

// Calcul d'échelle exponentielle
float32 decay = nkentseu::math::NkExp(-time * decayRate);

// Puissance entière optimisée (exponentiation par carrés)
float32 squared = nkentseu::math::NkPowInt(value, 2);  // Plus rapide que Pow(value, 2.0f)
@endcode

## `NkPowInt`

@note
  - Plus rapide que NkPow(x, static_cast<float>(n)) pour n entier
  - Gère n négatif : retourne 1 / PowInt(x, -n)
  - Cas n=0 : retourne 1 même si x=0 (convention mathématique)

@example
@code
// Calcul de polynômes ou séries
float32 x2 = nkentseu::math::NkPowInt(x, 2);   // x²
float32 x3 = nkentseu::math::NkPowInt(x, 3);   // x³
float32 invX = nkentseu::math::NkPowInt(x, -1); // 1/x
@endcode

## `Sinus`

@defgroup TrigFunctions Fonctions Trigonométriques
@note
  - Arguments en radians : utiliser NkRadiansFromDegrees si nécessaire
  - NkTan : implémenté via Sin/Cos avec protection division par zéro
  - Fonctions arcus : retour dans [-π/2,π/2] pour Asin/Atan, [0,π] pour Acos

@example
@code
// Calcul de position circulaire
float32 angle = nkentseu::math::NkRadiansFromDegrees(45.0f);
float32 x = radius * nkentseu::math::NkCos(angle);
float32 y = radius * nkentseu::math::NkSin(angle);

// Calcul d'angle depuis vecteur (Atan2 gère tous les quadrants)
float32 angle = nkentseu::math::NkAtan2(dy, dx);
float32 angleDeg = nkentseu::math::NkDegreesFromRadians(angle);

// Protection contre division par zéro dans Tan
float32 tanVal = nkentseu::math::NkTan(nkentseu::math::constants::kHalfPiF);
// tanVal == 0.0f (protection, pas Inf)
@endcode

## `sinh`

@defgroup HyperbolicFunctions Fonctions Hyperboliques
@note
  - Définitions : sinh(x)=(e^x-e^-x)/2, cosh(x)=(e^x+e^-x)/2, tanh=sinh/cosh
  - Tanh borné [-1,1] : utile comme fonction d'activation ou saturation douce

@example
@code
// Fonction d'activation tanh pour réseau de neurones
float32 activation = nkentseu::math::NkTanh(neuronInput);

// Interpolation avec courbure hyperbolique
float32 eased = nkentseu::math::NkTanh(t * 3.0f) * 0.5f + 0.5f;
@endcode

## `flottante`

@defgroup FloatUtilityFunctions Utilitaires Flottants Bas-Niveau
@note
  - NkIsFinite : test bitwise pour NaN/Inf sans dépendance <cmath>
  - NkFrexp/NkLdexp : décomposition/recomposition mantisse×2^exp
  - NkModf : séparation partie entière/fractionnaire avec pointeur output

@example
@code
// Vérification de validité avant calcul
if (!nkentseu::math::NkIsFinite(inputValue)) {
    NK_FOUNDATION_LOG_WARNING("Invalid float input");
    return defaultValue;
}

// Décomposition pour affichage scientifique
int32 exponent;
float32 mantissa = nkentseu::math::NkFrexp(largeValue, &exponent);
printf("%.6f × 2^%d\n", mantissa, exponent);

// Extraction partie entière pour indexing
float32 fractional;
int32 index = static_cast<int32>(nkentseu::math::NkModf(position, &fractional));
@endcode

## `NkIsFinite`

@note
  - Implémentation bitwise : vérifie que l'exposant != 0xFF
  - Plus rapide que std::isfinite sur certaines plateformes
  - Retourne false pour ±0.0 ? Non : ±0.0 est fini (exposant=0, mantisse=0)

## `Dénominateur`

@struct Ldiv
@note
  - quot : quotient de la division euclidienne
  - rem : reste (même signe que numerator, |rem| < |denominator|)

## `Diviseur`

@defgroup IntegerBitUtilities Utilitaires Entiers et Manipulation de Bits
@note
  - NkGcd/NkLcm : algorithmes d'Euclide et relation lcm(a,b)=a*b/gcd(a,b)
  - NkIsPowerOf2 : test bitwise x && !(x&(x-1))
  - NkNextPowerOf2 : arrondi à la puissance de 2 supérieure
  - NkClz/NkCtz/NkPopcount : wrappers vers NkBits ou intrinsics compiler

@example
@code
// Simplification de fraction
uint64 g = nkentseu::math::NkGcd(numerator, denominator);
numerator /= g;
denominator /= g;

// Alignement à puissance de 2 pour allocation
uint64 alignedSize = nkentseu::math::NkNextPowerOf2(requestedSize);

// Comptage de bits actifs pour heuristique
uint32 activeFlags = nkentseu::math::NkPopcount(featureMask);

// Position du bit de poids fort pour normalisation
uint32 msbPos = 31 - nkentseu::math::NkClz(value);  // Pour uint32
@endcode

## `NkIsPowerOf2`

@note
  - Test bitwise classique : x && !(x & (x-1))
  - O(1) : une seule opération AND et comparaison

@example
@code
// Validation de taille de texture (doit être puissance de 2)
if (!nkentseu::math::NkIsPowerOf2(textureWidth)) {
    NK_FOUNDATION_LOG_WARNING("Texture width must be power of 2");
}
@endcode

## `NkNextPowerOf2`

@note
  - Algorithme bit-twiddling : propagation du bit de poids fort
  - Utile pour alignement mémoire, tailles de texture, hash tables, etc.

@example
@code
// Allocation alignée pour performance cache
uint64 bufferSize = nkentseu::math::NkNextPowerOf2(requestedBytes);
void* buffer = NkAllocateAligned(bufferSize, bufferSize);
@endcode

## `départ`

@defgroup InterpolationFunctions Fonctions d'Interpolation et Lissage
@note
  - NkLerp/NkMix : interpolation linéaire a + (b-a)*t, t ∈ [0,1]
  - NkSmoothstep : interpolation cubique Hermite (dérivées nulles aux bords)
  - NkSmootherstep : interpolation quintique (dérivées 1 et 2 nulles aux bords)

@example
@code
// Interpolation linéaire de couleur
vec3 color = nkentseu::math::NkLerp(colorStart, colorEnd, progress);

// Animation avec easing smoothstep (démarrage/arrêt doux)
float32 easedT = nkentseu::math::NkSmoothstep(progress);
position = NkLerp(startPos, endPos, easedT);

// Transition ultra-douce avec smootherstep (pour caméra, etc.)
float32 ultraSmooth = nkentseu::math::NkSmootherstep(progress);
cameraZoom = NkLerp(zoomMin, zoomMax, ultraSmooth);
@endcode

## `NkLerp`

@note
  - Fonctionne pour scalaires, vecteurs, couleurs, etc. si opérateurs définis
  - t hors [0,1] : extrapolation (comportement défini, pas d'erreur)
  - Préférer NkClamp(t,0,1) avant appel si extrapolation non désirée

## `NkSmoothstep`

@note
  - Courbe en S : démarrage et arrêt progressifs
  - Dérivée première continue : pas de "cassure" de vitesse
  - Non clamped : valeurs hors [0,1] extrapolées (comportement défini)

@example de courbe :
@code
t=0.0 → 0.0
t=0.5 → 0.5
t=1.0 → 1.0
Dérivée : 6t - 6t² → nulle en 0 et 1, max=1.5 en t=0.5
@endcode

## `NkSmootherstep`

@note
  - Courbe encore plus douce : démarrage/arrêt très progressifs
  - Dérivées première et seconde continues : idéal pour caméra, animations premium
  - Plus coûteux que smoothstep (2 multiplications supplémentaires)

@example de courbe :
@code
t=0.0 → 0.0  (dérivée=0, dérivée²=0)
t=0.5 → 0.5  (dérivée=1.875, dérivée²=0)
t=1.0 → 1.0  (dérivée=0, dérivée²=0)
@endcode

## `entier`

@defgroup FloatExponentSignUtils Utilitaires Exposant et Signe Flottants
@note
  - NkILogb : retourne l'exposant biaisé débiaisé (log2 de la magnitude)
  - NkCopysign : copie le bit de signe sans branche (bitwise)

@example
@code
// Normalisation pour génération de bruit
int32 exponent;
float32 mantissa = nkentseu::math::NkFrexp(value, &exponent);
// mantissa ∈ [0.5, 1), value = mantissa * 2^exponent

// Copie de signe pour correction directionnelle
float32 signedMagnitude = nkentseu::math::NkCopysign(absValue, direction);
// Équivalent à : absValue * sign(direction) mais sans branche
@endcode

## `NkCopysign`

@note
  - Implémentation bitwise : pas de branche, rapide
  - Équivalent à : NkFabs(number) * (sign < 0 ? -1 : 1) mais sans branche
  - Gère correctement les cas spéciaux : NaN, Inf, ±0.0

## `NkPi`

@defgroup LegacyMathConstantsExtra Constantes Legacy Supplémentaires
@deprecated Préférer constants::k* pour tout nouveau code

Ces constantes sont conservées uniquement pour compatibilité
avec du code très ancien. Elles seront supprimées dans une
future version majeure sans avertissement.

## `NkPrimitiveType`

@defgroup MathTypeTags Tags de Types Primitifs
@note
  - N'inclut pas les types composés (vecteurs, matrices, etc.)
  - Utiliser avec nkentseu::NkVariant ou système de réflexion pour typage dynamique

@example
@code
// Sérialisation générique basée sur le type primitif
void SerializePrimitive(const void* value, nkentseu::math::NkPrimitiveType type) {
    switch (type) {
        case nkentseu::math::NkPrimitiveType::NK_FLOAT:
            WriteFloat(*static_cast<const float32*>(value));
            break;
        case nkentseu::math::NkPrimitiveType::NK_DOUBLE:
            WriteDouble(*static_cast<const float64*>(value));
            break;
        // ... autres cas ...
    }
}
@endcode

