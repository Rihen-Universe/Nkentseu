<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
# NkColor.h

Explications détaillées sorties des commentaires de `NkColor.h` (les commentaires gardent le court).

## `noir`

Utilisée principalement pour les conversions et manipulations colorimétriques.
Stocke les composantes dans des plages standardisées :
- Teinte (hue) : [0, 360) degrés (0=rouge, 120=vert, 240=bleu)
- Saturation : [0, 100]% (0=gris, 100=couleur pure)
- Valeur : [0, 100]% (0=noir, 100=luminosité maximale)

@note
  - Pas de wrapping automatique : les valeurs sont clampées à la construction
  - Opérateurs + et - définis pour les calculs vectoriels simples
  - Conversion vers NkColor/NkColorF via FromHSV()
  - Conversion depuis NkColor/NkColorF via ToHSV()

## `NkColorF`

Version flottante de NkColor, idéale pour :
- Calculs mathématiques précis (interpolations, mélanges, shaders)
- Opérations avec tolérance flottante
- Conversion vers/depuis des formats graphiques (OpenGL, DirectX, Vulkan)
- Interpolation fluide sans perte de précision due à la quantification 8-bit

PRINCIPE DE FONCTIONNEMENT :
- Stockage interne : float32 r, g, b, a ∈ [0, 1]
- Conversion depuis/vers NkColor : multiplication/division par 255
- Opérations arithmétiques définies (+, -, *, /) avec clamping optionnel
- Interpolation linéaire native via Lerp()
- Conversion HSV via NkColor (conversion intermédiaire si besoin)

GARANTIES DE PERFORMANCE :
- Constructeurs/accesseurs : O(1), tous inline pour élimination d'appel
- Mémoire : sizeof(NkColorF) == 16 bytes (4 × float32)
- Conversions NkColor ↔ NkColorF : 4 multiplications/divisions, négligeable
- Pas d'allocation dynamique : structure POD (Plain Old Data)

CAS D'USAGE TYPQUES :
- Shaders GPU : upload direct de couleurs en float [0,1]
- Interpolation de couleurs : Lerp fluide sans artefacts de quantification
- Calculs colorimétriques : mélanges, contrastes, ajustements précis
- Conversion depuis formats flottants : textures HDR, calculs physiques
- Debug/visualisation : affichage de valeurs précises sans arrondi 8-bit

@note
  - Alpha par défaut = 1.0f (opaque) dans le constructeur par défaut
  - Les opérations arithmétiques ne clampent pas automatiquement : responsabilité du caller
  - Conversion vers NkColor applique NkClamp pour garantir [0,255]
  - Compatible avec NkVector4f via conversion explicite

@warning
  - Les valeurs hors [0,1] ne sont pas clampées automatiquement (sauf conversion vers NkColor)
  - La précision float32 peut causer des erreurs d'arrondi minimes dans les calculs répétés
  - NkColorF n'a pas de couleurs nommées : utiliser NkColor::Red, puis convertir si besoin

## `FromSRGB`

@note Identité : NkColorF stocke déjà ses composantes en sRGB par
      convention (voir note de convention ci-dessus). Fournie pour
      l'auto-documentation des sites d'appel et la parité d'API avec
      l'ancienne classe Noge fusionnée.

## `NkColor`

Stocke une couleur dans un format mémoire efficace (4 octets) avec
support complet des opérations colorimétriques courantes.

PRINCIPE DE FONCTIONNEMENT :
- Stockage interne : uint8 r, g, b, a ∈ [0, 255]
- Construction multiple : depuis entiers, flottants [0,1], vecteurs, uint32, NkColorF
- Conversion HSV : FromHSV/ToHSV pour manipulations teinte/saturation/valeur
- Interpolation : Lerp linéaire avec gestion correcte des composantes entières
- Ajustements : Darken/Lighten/ToGrayscale pour transformations rapides
- Sérialisation : formats RGBA (ToUint32A) et ABGR (ToU32) pour différents usages
- Conversion NkColorF : conversion bidirectionnelle pour flexibilité

GARANTIES DE PERFORMANCE :
- Constructeurs/accesseurs : O(1), tous inline pour élimination d'appel
- Mémoire : sizeof(NkColor) == 4 bytes, optimal pour stockage et transfert
- Conversion flottante : multiplication par constante pré-calculée (1/255)
- Couleurs nommées : constantes statiques inline (ODR-safe C++17)

CAS D'USAGE TYPQUES :
- Interface utilisateur : couleurs de widgets, thèmes, feedback visuel
- Graphisme 2D/3D : matériaux, textures, lumières, post-processing
- Jeux vidéo : palettes de couleurs, effets visuels, UI dynamique
- Visualisation de données : cartographie de couleurs, heatmaps
- Design graphique : manipulation HSV pour outils de création
- Stockage/réseau : format compact 4 bytes pour persistance ou transmission

@note
  - Alpha par défaut = 255 (opaque) dans le constructeur par défaut
  - Conversions flottantes utilisent NkClamp pour sécurité [0,1]
  - Opérations bit-à-bit (AND/OR/XOR) disponibles via ToUint32A()
  - Couleurs nommées accessibles via NkColor::Red, NkColor::Blue, etc.
  - Conversion depuis/vers NkColorF pour flexibilité calcul/storage

@warning
  - Les opérations arithmétiques (+, -, *, /) ne sont pas définies directement
    (préférer Lerp ou opérations bit-à-bit si besoin)
  - La conversion HSV peut avoir des erreurs d'arrondi dues à la quantification 8-bit
  - FromName() utilise une recherche linéaire : O(n) mais n=60 est acceptable

## `Shade`

@note Contrairement a Darken (facteur dans [0, 1] seulement), Shade accepte
      un facteur > 1 : un « ombrage » de jeu 2.5D multiplie la teinte par un
      coefficient d'eclairage (face dessus 1.0, face gauche 0.8, ...).
      Le resultat est borne : un canal ne deborde jamais (pas de repliement).
@note L'alpha reste inchange

## `White`

@defgroup NamedColors Couleurs nommées prédéfinies
@usage
@code
// Utilisation directe des couleurs nommées
NkColor textColor = NkColor::White;
NkColor backgroundColor = NkColor::SkyBlue;
NkColor errorColor = NkColor::Red;

// Lookup dynamique par nom
NkColor dynamicColor = NkColor::FromName("Green");

// Conversion vers NkColorF pour calculs
NkColorF textColorF = NkColor::White.ToColorF();
@endcode

