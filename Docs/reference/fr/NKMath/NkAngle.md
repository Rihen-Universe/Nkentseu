<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkAngle.h

Explications détaillées sorties des commentaires de `NkAngle.h` (les commentaires gardent le court).

## `sizeof`

Représente un angle en degrés avec wrapping automatique dans l'intervalle
canonique (-180°, 180°]. Conçu pour être utilisé dans les calculs
géométriques, rotations, et interpolations angulaires avec précision
float32 ou float64 selon les besoins.

PRINCIPE DE FONCTIONNEMENT :
- Stockage interne : Precision (float32 ou float64) en degrés
- Wrapping optimisé : NkFmod pour inputs extrêmes (>1e6°), boucles fines près limites
- Conversion : Rad() = Deg() * DEG_TO_RAD, calculé à la demande (pas de cache)
- Thread-safe : aucun état mutable partagé, pas de variables statiques

GARANTIES DE PERFORMANCE :
- Constructeurs/accesseurs : O(1), tous inline pour élimination d'appel
- Wrapping : O(1) avec NkFmod, même pour inputs extrêmes (>1e9°)
- Conversion radians : 1 multiplication, négligeable en performance
- Mémoire : sizeof(NkAngleT<P>) == sizeof(P) (4 ou 8 bytes)

CAS D'USAGE TYPQUES :
- NkAngle (float32) : graphisme, jeux, UI, configurations (précision suffisante)
- NkAngleD (float64) : simulations scientifiques, astronomie, haute précision
- Interpolation angulaire avec gestion du wrap-around
- Calculs de différence angulaire minimale (shortest arc)
- Sérialisation pour sauvegarde, réseau, ou persistance

@note
  - Intervalle canonique : (-180, 180] degrés, pas [-180, 180)
  - Comparaisons : utilise epsilon adapté à la précision (kCompareAbsEpsilonF/D)
  - Conversion implicite vers Precision : pratique pour NkSin(angle), etc.
  - Pas de cache radians : recalculé à chaque appel Rad() pour thread-safety

@warning
  - Les opérations * et / entre angles ont une sémantique mathématique rare
  - Vérifier la précision requise : float32 suffit pour la plupart des cas graphiques

## `Rad`

@note Conversion : radians = degrees * (π/180)
@note Pas de cache : recalculé à chaque appel pour thread-safety
@note Performance : 1 multiplication flottante, négligeable
@note Méthode const : ne modifie pas l'état de l'angle

## `Save`

@note Écrit la valeur en degrés en binaire natif (little-endian sur la plupart des plateformes)
@note Pour la portabilité cross-platform, envisager une normalisation endianness
@note noexcept : opérations mémoire simples, pas d'exception possible
@warning Vérifier bufferSize >= sizeof(Precision) avant appel pour éviter buffer overflow

## `Load`

@note Lit la valeur en degrés en binaire natif et applique Wrap() automatiquement
@note Pour la portabilité cross-platform, envisager une normalisation endianness
@note noexcept : opérations mémoire simples, pas d'exception possible
@warning Vérifier bufferSize >= sizeof(Precision) avant appel

## `Wrap`

@note Algorithme hybride :
  - Pour |d| > 1e6° : utilise NkFmod pour O(1) garanti
  - Pour |d| <= 1e6° : boucles fines pour précision exacte aux limites
@note Complexité : O(1) dans tous les cas, même pour inputs extrêmes
@note noexcept : opérations flottantes simples, pas d'exception possible

## `ShortestArc`

@note Utilise la soustraction d'angles qui gère déjà le wrapping automatiquement
@note Résultat positif : rotation anti-horaire, négatif : horaire
@note NKENTSEU_MATH_API_FORCE_INLINE : candidate à l'inlining agressif

@example
@code
NkAngle a(170.0f), b(-170.0f);
NkAngle diff = ShortestArc(a, b);  // -20° (plus court que +340°)
@endcode

## `LerpAngle`

@note Utilise ShortestArc pour prendre le chemin angulaire le plus court
@note t hors [0,1] : extrapolation (comportement défini, pas d'erreur)
@note Préférer NkClamp(t, 0, 1) avant appel si extrapolation non désirée
@note NKENTSEU_MATH_API_FORCE_INLINE : candidate à l'inlining agressif

@example
@code
NkAngle start(0.0f), end(90.0f);
NkAngle mid = LerpAngle(start, end, 0.5f);  // 45°

// Avec wrap-around : prend le chemin le plus court
NkAngle a(170.0f), b(-170.0f);
NkAngle mid2 = LerpAngle(a, b, 0.5f);  // -180° ou 180° (équivalent)
@endcode

## `DeltaAngle`

@note Utile pour tester la proximité géométrique d'orientations
@note Retourne toujours une valeur positive ou nulle
@note NKENTSEU_MATH_API_FORCE_INLINE : candidate à l'inlining agressif

@example
@code
NkAngle a(-179.0f), b(179.0f);
Precision delta = DeltaAngle(a, b);  // 2.0f (pas 358°)
bool proche = delta < 5.0f;  // true
@endcode

