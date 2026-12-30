/**
 * @file NkSVGCodec.h
 * @brief Lecture et rastérisation logicielle de SVG vers une NkImage RGBA32, et accès aux
 *        formes vectorielles (contours, triangulation).
 * @details API publique simple :
 *            - NkSVGCodec::Decode(data, size, outW, outH)      : XML buffer -> NkImage
 *            - NkSVGCodec::DecodeFromFile(path, outW, outH)    : .svg disque -> NkImage
 *            - NkSVGCodec::Encode(img, out, outSize)           : NkImage -> SVG enrobe
 *            - NkSVGCodec::EncodeToFile(img, path)             : NkImage -> .svg disque
 *
 *          Implementation : single-file dans NkSVGCodec.cpp, inspiree de NanoSVG
 *          (Mikko Mononen), reecrite from scratch 2026-05-19 pour gerer correctement :
 *            - Cascade <g> transform + style (push/pop sur fermeture </g>)
 *            - Path data de taille arbitraire (>24 KB pour text-to-path)
 *            - Rasterizer scanline AA (supersample 2x) avec fill-rule nonzero/evenodd
 *            - Beziers cubiques/quadratiques avec subdivision adaptative
 *            - Arc elliptique converti en Beziers
 *
 *          Elements supportes : <svg> <g> <path> <rect> (rx/ry) <circle> <ellipse> <line>
 *                               <polyline> <polygon> <linearGradient> <radialGradient> <stop>
 *          Attributs styles  : fill, stroke, stroke-width, opacity, fill-opacity,
 *                              stroke-opacity, fill-rule, transform,
 *                              stroke-dasharray + stroke-dashoffset,
 *                              stroke-linecap (butt/round/square),
 *                              stroke-linejoin (miter/round/bevel), stroke-miterlimit
 *          Gradients         : linear + radial, stops (offset/stop-color/stop-opacity),
 *                              gradientUnits (objectBoundingBox + userSpaceOnUse),
 *                              gradientTransform DANS LES DEUX modes d'unites,
 *                              spreadMethod (pad/reflect/repeat), fx/fy (le FOYER d'un
 *                              radial), fill/stroke="url(#id)", href (arrets ET
 *                              geometrie, unites, matrice, etalement herites)
 *          Couleurs          : #RGB, #RRGGBB, #RRGGBBAA, rgb(), rgba(), nom CSS (148 noms)
 *
 *          <image>           : href RELATIF au fichier .svg (cf. LoadFromMemory(baseDir))
 *                              ou « data:image/...;base64,... » (tout format connu de
 *                              NKImage) ; preserveAspectRatio meet / slice / none ;
 *                              opacity ; transform du groupe parent, rotation comprise
 *
 *          <text>/<tspan>    : SI une source de glyphes est injectee (voir
 *                              NkSVGCodec::SetDefaultGlyphSource) -- sinon saute et DIT.
 *                              x, y (LIGNE DE BASE), font-family (repli DIT),
 *                              font-size (= le CADRATIN em, comme la norme), font-weight
 *                              (>= 600 : graisse SIMULEE par un trait, dit), fill,
 *                              fill-opacity, text-anchor start/middle/end, xml:space.
 *                              Rendu par les CONTOURS de NKFont, jamais par un atlas :
 *                              un SVG se re-rasterise a toute taille et porte des
 *                              matrices qui tournent.
 *
 *          <filter>          : <feDropShadow> (dx, dy, stdDeviation, flood-color,
 *                              flood-opacity) sur un <g filter="url(#id)"> -- le groupe
 *                              est rendu dans un calque, son ALPHA floute (gaussienne
 *                              separable), decale, teinte, puis pose DESSOUS. Les autres
 *                              primitives fe* sont NOMMEES et sautees.
 *          Opacite / fusion  : opacity, fill-opacity et stroke-opacity COMPOSEES ;
 *                              mix-blend-mode multiply et screen peints, les autres
 *                              nommes et rendus en normal.
 *
 *          Pas supporte : <use>, <symbol>, <defs><style> (classes CSS), patterns,
 *                         masks, clipPath, les primitives de filtre autres que
 *                         feDropShadow. TOUT CE QUI EST SAUTE SE DIT une fois
 *                         (journal + SkippedCount() / SkippedAt()).
 *
 *          Reecriture 2026-05-19, inspiree de NanoSVG par Mikko Mononen.
 * @ingroup NKImage
 * @note Deux points du bandeau ci-dessous sont dépassés. Encode et EncodeToFile sont écrits
 *       depuis le 25/12/2026 (avant : des bouchons). La liste « Pas supporté » date du
 *       19/05/2026 : le code traite depuis, au moins en partie, use, symbol, style,
 *       clipPath, mask et pattern ; pour un fichier donné, la vérité est ce que disent
 *       SkippedCount() et SkippedAt(). Explications et cycle de vie :
 *       Docs/reference/fr/NKImage/NkSVGCodec.md
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKIMAGE_NKSVGCODEC_H__
#define __NKENTSEU_NKIMAGE_NKSVGCODEC_H__

#include "NKImage/Core/NkImage.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkIGlyphSource.h"

namespace nkentseu {

// X11/Xlib definit la macro 'None' (=0L) qui peut fuiter (via un header GUI inclus
// avant celui-ci) et casse NkSVGColor::None(). NKImage n'utilise jamais X11 -> on
// neutralise la macro si presente. (Collision classique X11 <-> identifiants C++.)
#ifdef None
#undef None
#endif

	// ── Couleur RGBA pour parsing SVG ─────────────────────────────────────────
	/**
	 * @struct NkSVGColor
	 * @brief Couleur RGBA lue dans un SVG, 8 bits par canal, avec l'état « none » (pas de
	 *        remplissage ou pas de trait).
	 */
	struct NkSVGColor {
			uint8 r = 0, g = 0, b = 0, a = 255; ///< Composantes rouge, verte, bleue et alpha, de 0 à 255
			bool none = false; ///< fill="none" ou stroke="none"

			/**
			 * @fn Parse
			 * @brief Lit une couleur SVG : #RGB, #RRGGBB, #RRGGBBAA, rgb(), rgba(), « none »,
			 *        « transparent » ou un nom CSS (casse ignorée).
			 * @param str Texte de la couleur, terminé par un zéro ; les espaces de tête sont
			 *        sautés. Peut être nul.
			 * @return La couleur lue ; noir opaque si str est nul, vide ou non reconnu.
			 */
			static NkSVGColor Parse(const char *str) noexcept;

			/**
			 * @fn Transparent
			 * @brief Noir entièrement transparent.
			 * @return Une couleur r = g = b = 0, a = 0, none = false.
			 */
			static NkSVGColor Transparent() noexcept {
				NkSVGColor c;
				c.a = 0;
				return c;
			}

			/**
			 * @fn Black
			 * @brief Noir opaque (la couleur de remplissage par défaut du SVG).
			 * @return Une couleur (0, 0, 0, 255).
			 */
			static NkSVGColor Black() noexcept {
				return {0, 0, 0, 255, false};
			}

			/**
			 * @fn White
			 * @brief Blanc opaque.
			 * @return Une couleur (255, 255, 255, 255).
			 */
			static NkSVGColor White() noexcept {
				return {255, 255, 255, 255, false};
			}

			/**
			 * @fn None
			 * @brief La valeur « none » : rien n'est peint.
			 * @return Une couleur dont none vaut true.
			 */
			static NkSVGColor None() noexcept {
				NkSVGColor c;
				c.none = true;
				return c;
			}
	};

	// ── LE MODE DE FUSION (mix-blend-mode) ────────────────────────────────────
	/**
	 * @enum NkSVGBlend
	 * @brief Mode de fusion d'une forme (mix-blend-mode) : normal, multiply ou screen.
	 * @note Seuls multiply et screen sont PEINTS : le rastériseur lit déjà le pixel de
	 *       destination pour composer, ils ne coûtent donc rien de plus. Les autres (overlay,
	 *       difference, hue…) demanderaient une passe par groupe isolé : ils sont NOMMÉS au
	 *       décodage (SkippedAt) et rendus en « normal », jamais tus.
	 */
	enum class NkSVGBlend : uint8 { NK_SVGBlend_Normal = 0, NK_SVGBlend_Multiply, NK_SVGBlend_Screen };

	// ── Terminaisons / jointures de trait (stroke-linecap / stroke-linejoin) ──
	/**
	 * @enum NkSVGLineCap
	 * @brief Forme des extrémités d'un trait (stroke-linecap) : coupée, arrondie ou carrée.
	 */
	enum class NkSVGLineCap : uint8 { NK_SVGLineCap_Butt = 0, NK_SVGLineCap_Round, NK_SVGLineCap_Square };
	/**
	 * @enum NkSVGLineJoin
	 * @brief Forme des angles d'un trait (stroke-linejoin) : en pointe, arrondie ou biseautée.
	 */
	enum class NkSVGLineJoin : uint8 { NK_SVGLineJoin_Miter = 0, NK_SVGLineJoin_Round, NK_SVGLineJoin_Bevel };

	// ── Style de dessin (cumulable via cascade <g>) ───────────────────────────
	/**
	 * @struct NkSVGStyle
	 * @brief Style de dessin d'une forme : remplissage, trait, opacités, pointillés et
	 *        fusion ; il se cumule par la cascade des groupes <g>.
	 * @note Les épaisseurs et longueurs sont en unités utilisateur du SVG. Les opacités vont
	 *       de 0 à 1 et se multiplient entre elles.
	 */
	struct NkSVGStyle {
			NkSVGColor fill = NkSVGColor::Black(); ///< Couleur de remplissage (noir par défaut, comme le veut la norme)
			NkSVGColor stroke = NkSVGColor::None(); ///< Couleur du contour (aucun par défaut)
			float32 strokeWidth = 1.f; ///< Épaisseur du contour, en unités utilisateur
			float32 opacity = 1.f; ///< Opacité de l'élément entier, de 0 à 1
			float32 fillOpacity = 1.f; ///< Opacité du remplissage, de 0 à 1
			float32 strokeOpacity = 1.f; ///< Opacité du contour, de 0 à 1
			bool fillEvenOdd = false; ///< fill-rule="evenodd"
			bool visible = true; ///< false : l'élément n'est pas dessiné
			NkSVGLineCap strokeLineCap = NkSVGLineCap::NK_SVGLineCap_Butt;		///< stroke-linecap
			NkSVGLineJoin strokeLineJoin = NkSVGLineJoin::NK_SVGLineJoin_Miter; ///< stroke-linejoin
			float32 strokeMiterLimit = 4.f;										///< stroke-miterlimit
			NkSVGBlend blend = NkSVGBlend::NK_SVGBlend_Normal;					///< mix-blend-mode

			// ── stroke-dasharray / stroke-dashoffset ─────────────────────────
			//    Huit longueurs suffisent : au-dela, le motif n'est plus lisible a
			//    l'oeil, et la norme n'impose aucune limite qu'on puisse honorer.
			//    Le depassement est DIT, pas tronque en silence.
			static constexpr int32 kMaxDashes = 8; ///< Nombre maximal de longueurs d'un motif de tirets
			float32 dashes[kMaxDashes] = {}; ///< Longueurs du motif de tirets (pleins et vides alternés)
			int32 nDashes = 0; ///< 0 = trait continu
			float32 dashOffset = 0.f; ///< Décalage du départ du motif de tirets
	};

	// ── Matrice affine 2D (a,b,c,d,e,f) = [a c e; b d f; 0 0 1] ──────────────
	/**
	 * @struct NkSVGTransform
	 * @brief Matrice affine 2D du SVG : (a, b, c, d, e, f) = [a c e ; b d f ; 0 0 1].
	 */
	struct NkSVGTransform {
			/// @brief Matrice affine 2D : x' = a*x + c*y + e, y' = b*x + d*y + f (identité par défaut)
			float32 a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

			/**
			 * @fn Identity
			 * @brief La matrice identité.
			 * @return (1, 0, 0, 1, 0, 0).
			 */
			static NkSVGTransform Identity() noexcept {
				return {};
			}

			/**
			 * @fn Translate
			 * @brief Une translation.
			 * @param tx Décalage horizontal, en unités utilisateur.
			 * @param ty Décalage vertical, en unités utilisateur.
			 * @return (1, 0, 0, 1, tx, ty).
			 */
			static NkSVGTransform Translate(float32 tx, float32 ty) noexcept {
				return {1, 0, 0, 1, tx, ty};
			}

			/**
			 * @fn Scale
			 * @brief Une mise à l'échelle autour de l'origine.
			 * @param sx Facteur horizontal.
			 * @param sy Facteur vertical.
			 * @return (sx, 0, 0, sy, 0, 0).
			 */
			static NkSVGTransform Scale(float32 sx, float32 sy) noexcept {
				return {sx, 0, 0, sy, 0, 0};
			}

			/**
			 * @fn Rotate
			 * @brief Une rotation autour de l'origine, comme rotate(deg) en SVG.
			 * @param deg Angle en DEGRÉS ; positif = sens horaire à l'écran (axe y vers le bas).
			 * @return (cos, sin, -sin, cos, 0, 0).
			 */
			static NkSVGTransform Rotate(float32 deg) noexcept;
			/**
			 * @fn Parse
			 * @brief Lit un attribut transform SVG (matrix, translate, scale, rotate, skewX,
			 *        skewY, enchaînés de gauche à droite).
			 * @param str Texte de l'attribut, terminé par un zéro ; peut être nul.
			 * @return La matrice composée ; l'identité si str est nul ou vide.
			 */
			static NkSVGTransform Parse(const char *str) noexcept;
			/**
			 * @fn operator*
			 * @brief Compose deux matrices : le résultat applique o D'ABORD, puis this.
			 * @param o Matrice appliquée en premier.
			 * @return this × o.
			 */
			NkSVGTransform operator*(const NkSVGTransform &o) const noexcept;

			/**
			 * @fn Apply
			 * @brief Transforme un point en place.
			 * @param x Abscisse, remplacée par a·x + c·y + e.
			 * @param y Ordonnée, remplacée par b·x + d·y + f.
			 */
			void Apply(float32 &x, float32 &y) const noexcept {
				const float32 nx = a * x + c * y + e;
				const float32 ny = b * x + d * y + f;
				x = nx;
				y = ny;
			}
	};

	/**
	 * @class NkSVGShapeView
	 * @brief Vue en lecture seule sur UNE forme vectorielle lue dans un SVG : contours,
	 *        style et triangulation, sans copie.
	 * @note Les pointeurs rendus restent valables tant que le NkSVGImage parent vit (jusqu'à
	 *       son Free()). Coordonnées en espace SVG, transformations des groupes déjà
	 *       appliquées, avant la mise à l'échelle viewBox vers la sortie. Usages : maillage
	 *       3D, polygones de collision, extrusion. Une vue construite par défaut est vide :
	 *       chaque accès rend alors 0, nullptr ou le style par défaut.
	 */
	class NKENTSEU_IMAGE_API NkSVGShapeView {
		public:
			/**
			 * @brief Construit une vue vide (IsValid() rend false).
			 */
			NkSVGShapeView() noexcept = default;

			/**
			 * @fn ContourCount
			 * @brief Nombre de contours de la forme (en général 1 pour un chemin simple,
			 *        plusieurs pour une forme à trous en fill-rule evenodd).
			 * @return Le nombre de contours ; 0 pour une vue vide.
			 */
			int32 ContourCount() const noexcept;

			/**
			 * @fn ContourPointCount
			 * @brief Nombre de sommets d'un contour.
			 * @param contourIdx Indice du contour, de 0 à ContourCount() - 1.
			 * @return Le nombre de sommets ; 0 si l'indice est hors bornes ou la vue vide.
			 */
			int32 ContourPointCount(int32 contourIdx) const noexcept;

			/**
			 * @fn ContourXs
			 * @brief Abscisses des sommets d'un contour, en espace SVG.
			 * @param contourIdx Indice du contour, de 0 à ContourCount() - 1.
			 * @return ContourPointCount(contourIdx) valeurs contiguës, possédées par le
			 *         NkSVGImage parent ; nullptr si l'indice est hors bornes ou la vue vide.
			 */
			const float32 *ContourXs(int32 contourIdx) const noexcept;
			/**
			 * @fn ContourYs
			 * @brief Ordonnées des sommets d'un contour, en espace SVG.
			 * @param contourIdx Indice du contour, de 0 à ContourCount() - 1.
			 * @return ContourPointCount(contourIdx) valeurs contiguës, possédées par le
			 *         NkSVGImage parent ; nullptr si l'indice est hors bornes ou la vue vide.
			 */
			const float32 *ContourYs(int32 contourIdx) const noexcept;

			/**
			 * @fn FillColor
			 * @brief Couleur de remplissage de la forme, après la cascade des styles.
			 * @return La couleur ; noir opaque pour une vue vide.
			 */
			NkSVGColor FillColor() const noexcept;
			/**
			 * @fn StrokeColor
			 * @brief Couleur du trait de la forme, après la cascade des styles.
			 * @return La couleur ; « none » pour une vue vide.
			 */
			NkSVGColor StrokeColor() const noexcept;
			/**
			 * @fn StrokeWidth
			 * @brief Épaisseur du trait, en unités utilisateur du SVG.
			 * @return L'épaisseur ; 1 pour une vue vide.
			 */
			float32 StrokeWidth() const noexcept;
			/**
			 * @fn Opacity
			 * @brief Opacité globale de la forme (attribut opacity).
			 * @return Une valeur de 0 à 1 ; 1 pour une vue vide.
			 */
			float32 Opacity() const noexcept;
			/**
			 * @fn FillEvenOdd
			 * @brief Règle de remplissage de la forme.
			 * @return true pour fill-rule="evenodd", false pour nonzero ou une vue vide.
			 */
			bool FillEvenOdd() const noexcept;

			/**
			 * @fn Triangulate
			 * @brief Triangule la forme par découpe d'oreilles (ear clipping), contour par
			 *        contour, SANS gestion des trous dans cette version.
			 * @param outXs Reçoit, à la suite de son contenu, les abscisses des sommets.
			 * @param outYs Reçoit, à la suite de son contenu, les ordonnées des sommets.
			 * @param outIndices Reçoit, à la suite, trois indices par triangle (liste de
			 *        triangles prête pour un tampon GPU).
			 * @param baseIndex Indice du premier sommet ajouté : outXs.Size() avant l'appel,
			 *        pour enchaîner plusieurs formes dans un même tampon.
			 * @return Le nombre de triangles ajoutés ; 0 pour une vue vide.
			 * @note Un contour fermé (dernier point égal au premier) perd son dernier point ;
			 *       un contour de moins de 3 points est ignoré.
			 */
			int32 Triangulate(NkVector<float32> &outXs, NkVector<float32> &outYs, NkVector<uint32> &outIndices,
							  uint32 baseIndex = 0) const noexcept;

			/**
			 * @fn IsValid
			 * @brief Dit si la vue désigne une forme.
			 * @return true si la vue pointe sur une forme, false pour une vue vide.
			 */
			bool IsValid() const noexcept {
				return mShapePtr != nullptr;
			}

		private:
			friend class NkSVGImage;
			const void *mShapePtr = nullptr; // pointe sur NkShape interne
	};

	/**
	 * @class NkSVGImage
	 * @brief Représentation vectorielle d'un SVG, rastérisable à la demande et à toute
	 *        résolution sans perte.
	 * @note Ressource du tas EXPLICITE : obtenue par LoadFromFile ou LoadFromMemory, rendue
	 *       par Free(), jamais par delete. Les formes internes restent cachées ; on expose la
	 *       taille naturelle, la rastérisation, les vues sur les formes et la liste de ce qui
	 *       a été sauté. Pas de synchronisation interne : ne partage pas un même objet entre
	 *       plusieurs fils sans ton propre verrou. Cycle de vie et exemple :
	 *       Docs/reference/fr/NKImage/NkSVGCodec.md
	 */
	class NKENTSEU_IMAGE_API NkSVGImage {
		public:
			/**
			 * @fn LoadFromFile
			 * @brief Lit et analyse un fichier .svg.
			 * @param path Chemin du fichier, terminé par un zéro. Son dossier sert de base aux
			 *        href relatifs des <image>.
			 * @return Une image vectorielle à rendre par Free() ; nullptr si path est nul, si
			 *         le fichier ne s'ouvre pas, est vide, ou n'est pas un SVG lisible.
			 * @note Utilise la source de glyphes par défaut (SetDefaultGlyphSource).
			 */
			static NkSVGImage *LoadFromFile(const char *path) noexcept;

			/**
			 * @fn LoadFromMemory
			 * @brief Analyse un SVG en mémoire, sans dossier de base, avec la source de glyphes
			 *        par défaut.
			 * @param data Texte XML UTF-8 (non possédé, lu pendant l'appel seulement).
			 * @param size Taille de data en octets.
			 * @return Une image vectorielle à rendre par Free() ; nullptr si data est nul, si
			 *         size < 5, ou si le document n'a ni forme ni dimension.
			 */
			static NkSVGImage *LoadFromMemory(const uint8 *data, usize size) noexcept;

			/**
			 * @fn LoadFromMemory
			 * @brief Comme LoadFromMemory(data, size), en disant le DOSSIER d'où le SVG vient :
			 *        c'est par rapport à lui qu'un <image href="..."> relatif est résolu.
			 * @param data Texte XML UTF-8 (non possédé).
			 * @param size Taille de data en octets.
			 * @param baseDir Dossier de base ; nullptr = inconnu, le chemin relatif part alors
			 *        du répertoire courant, et c'est dit.
			 * @return Une image vectorielle à rendre par Free(), ou nullptr (mêmes cas).
			 */
			static NkSVGImage *LoadFromMemory(const uint8 *data, usize size, const char *baseDir) noexcept;

			/**
			 * @fn LoadFromMemory
			 * @brief Comme la précédente, avec LA SOURCE DE GLYPHES à utiliser pour les <text>.
			 * @param data Texte XML UTF-8 (non possédé).
			 * @param size Taille de data en octets.
			 * @param baseDir Dossier de base des href relatifs, ou nullptr.
			 * @param glyphs Source de glyphes (non possédée, doit vivre pendant l'appel) ;
			 *        nullptr = pas de texte : il est sauté ET DIT (SkippedAt), jamais rendu vide
			 *        en silence.
			 * @return Une image vectorielle à rendre par Free(), ou nullptr (mêmes cas).
			 * @note NKImage ne connaît aucune police : c'est NKFont qui fournit une source
			 *       (NkFontGlyphSource), et l'application qui choisit.
			 */
			static NkSVGImage *LoadFromMemory(const uint8 *data, usize size, const char *baseDir,
											  NkIGlyphSource *glyphs) noexcept;

			/**
			 * @fn Rasterize
			 * @brief Rastérise les formes en une image RGBA32 de outW × outH pixels.
			 * @param outW Largeur voulue ; 0 ou moins = déduite de outH et des proportions de
			 *        la viewBox, ou taille naturelle si les deux valent 0.
			 * @param outH Hauteur voulue ; même règle.
			 * @return L'image PAR VALEUR (libérée par son destructeur), fond transparent ; une
			 *         image INVALIDE (IsValid() false) en cas d'échec.
			 * @note Si les deux tailles sont données, la viewBox est ÉTIRÉE sur chaque axe,
			 *       sans garder ses proportions. Chaque appel repart des formes vectorielles.
			 */
			NkImage Rasterize(int32 outW, int32 outH) const noexcept;

			/**
			 * @fn NaturalWidth
			 * @brief Largeur naturelle, en pixels : attribut width du <svg>, sinon largeur de
			 *        la viewBox, sinon 800.
			 * @return La largeur, tronquée à l'entier.
			 */
			int32 NaturalWidth() const noexcept;
			/**
			 * @fn NaturalHeight
			 * @brief Hauteur naturelle, en pixels : attribut height du <svg>, sinon hauteur de
			 *        la viewBox, sinon 600.
			 * @return La hauteur, tronquée à l'entier.
			 */
			int32 NaturalHeight() const noexcept;

			/**
			 * @fn ShapeCount
			 * @brief Nombre de formes lues (path, rect, circle, ellipse, line, polyline,
			 *        polygon…).
			 * @return Le nombre de formes, de 0 à ShapeCount() - 1 pour GetShape.
			 */
			int32 ShapeCount() const noexcept;

			/**
			 * @fn SkippedCount
			 * @brief Nombre de choses DISTINCTES que le décodage a sautées (éléments non gérés,
			 *        attributs non honorés).
			 * @return Le nombre ; 0 = tout ce que portait le fichier a été lu.
			 * @note Chacune a aussi été journalisée, une seule fois.
			 */
			int32 SkippedCount() const noexcept;

			/**
			 * @fn SkippedAt
			 * @brief Nom de la i-ème chose sautée (« use », « stroke-dasharray »…).
			 * @param idx Indice, de 0 à SkippedCount() - 1.
			 * @return Le nom, possédé par ce NkSVGImage et valable jusqu'à Free() ; nullptr
			 *         hors bornes.
			 */
			const char *SkippedAt(int32 idx) const noexcept;

			/**
			 * @fn GetShape
			 * @brief Vue en lecture seule sur la i-ème forme (maillage 3D, collision).
			 * @param idx Indice, de 0 à ShapeCount() - 1.
			 * @return La vue ; une vue vide (IsValid() false) hors bornes.
			 */
			NkSVGShapeView GetShape(int32 idx) const noexcept;

			/**
			 * @fn TriangulateAll
			 * @brief Triangule toutes les formes remplies en un seul maillage.
			 * @param outXs Vidé, puis reçoit les abscisses des sommets (espace SVG).
			 * @param outYs Vidé, puis reçoit les ordonnées des sommets.
			 * @param outIndices Vidé, puis reçoit trois indices par triangle (liste de
			 *        triangles prête pour un tampon GPU).
			 * @param outTriColors Vidé, puis reçoit une couleur par triangle, rangée en uint32
			 *        avec R dans l'octet de poids faible (R | G << 8 | B << 16 | A << 24).
			 * @return true ; false seulement si l'image n'a pas d'état interne.
			 * @note Les formes à fill="none" sont ignorées. L'alpha de la couleur vaut
			 *       fill.a × opacity × fill-opacity ; R, G et B ne sont PAS prémultipliés.
			 */
			bool TriangulateAll(NkVector<float32> &outXs, NkVector<float32> &outYs, NkVector<uint32> &outIndices,
								NkVector<uint32> &outTriColors) const noexcept;

			/**
			 * @fn Free
			 * @brief Libère les formes ET l'objet lui-même.
			 * @note Après l'appel, le pointeur et toutes les vues et noms obtenus de cet objet
			 *       ne sont plus utilisables.
			 */
			void Free() noexcept;

		private:
			NkSVGImage() noexcept = default;
			~NkSVGImage() noexcept = default;
			NkSVGImage(const NkSVGImage &) = delete;
			NkSVGImage &operator=(const NkSVGImage &) = delete;
			// PIMPL : la structure interne (NkVector<NkShape> + viewBox) est dans le
			// .cpp pour eviter d'exposer NkShape dans l'API publique.
			void *mImpl = nullptr;
	};

	/**
	 * @class NkSVGCodec
	 * @brief Façade du codec SVG : lire et rastériser en un appel, choisir la source de
	 *        glyphes par défaut.
	 * @note L'implémentation interne est entièrement privée au .cpp (aucune déclaration dans
	 *       l'en-tête, pour éviter le couplage). Pour garder la forme vectorielle et la
	 *       rastériser plusieurs fois, passe par NkSVGImage.
	 */
	class NKENTSEU_IMAGE_API NkSVGCodec {
		public:
			/**
			 * @fn Decode
			 * @brief Lit un SVG en mémoire et le rastérise en NkImage RGBA32.
			 * @param data Texte XML UTF-8 (non possédé, lu pendant l'appel seulement).
			 * @param size Taille de data en octets.
			 * @param outW Largeur de sortie en pixels ; 0 = déduite (voir NkSVGImage::Rasterize).
			 * @param outH Hauteur de sortie en pixels ; 0 = déduite des proportions de la
			 *        viewBox, ou taille naturelle si outW vaut aussi 0.
			 * @return L'image PAR VALEUR ; INVALIDE en cas d'échec.
			 * @note Sans dossier de base ; source de glyphes par défaut.
			 */
			static NkImage Decode(const uint8 *data, usize size, int32 outW = 0, int32 outH = 0) noexcept;

			/**
			 * @fn Decode
			 * @brief Comme Decode, en disant le dossier du SVG (href relatifs) et la source de
			 *        glyphes (<text>).
			 * @param data Texte XML UTF-8 (non possédé).
			 * @param size Taille de data en octets.
			 * @param outW Largeur de sortie en pixels ; 0 = déduite.
			 * @param outH Hauteur de sortie en pixels ; 0 = déduite.
			 * @param baseDir Dossier de base des href relatifs, ou nullptr.
			 * @param glyphs Source de glyphes (non possédée), ou nullptr.
			 * @return L'image PAR VALEUR ; INVALIDE en cas d'échec.
			 * @note baseDir et glyphs peuvent être nuls : ce qui manque est dit (SkippedAt).
			 */
			static NkImage Decode(const uint8 *data, usize size, int32 outW, int32 outH, const char *baseDir,
								  NkIGlyphSource *glyphs) noexcept;

			/**
			 * @fn DecodeFromFile
			 * @brief Lit un fichier .svg sur le disque et le rastérise.
			 * @param path Chemin du fichier, terminé par un zéro.
			 * @param outW Largeur de sortie en pixels ; 0 = déduite.
			 * @param outH Hauteur de sortie en pixels ; 0 = déduite.
			 * @return L'image PAR VALEUR ; INVALIDE si le fichier ne s'ouvre pas ou ne se lit
			 *         pas.
			 */
			static NkImage DecodeFromFile(const char *path, int32 outW = 0, int32 outH = 0) noexcept;

			// ── LA SOURCE DE GLYPHES PAR DEFAUT ───────────────────────────────
			/**
			 * @fn SetDefaultGlyphSource
			 * @brief Choisit la source de glyphes utilisée par défaut pour les <text>.
			 * @param source Source (non possédée) qui doit vivre aussi longtemps qu'on décode ;
			 *        nullptr = plus de texte, tout <text> est sauté et NOMMÉ.
			 * @note NKImage NE DÉPEND PAS DE NKFont : qui ne veut que décoder un PNG ne paie pas
			 *       les polices embarquées (Bare, le Web). L'application qui veut du texte SVG
			 *       l'injecte une fois au démarrage (exemple dans NkSVGCodec.md). Réglage
			 *       global, sans verrou : à faire avant de décoder depuis d'autres fils.
			 */
			static void SetDefaultGlyphSource(NkIGlyphSource *source) noexcept;
			/**
			 * @fn GetDefaultGlyphSource
			 * @brief Rend la source de glyphes par défaut.
			 * @return La source donnée à SetDefaultGlyphSource ; nullptr au départ.
			 */
			static NkIGlyphSource *GetDefaultGlyphSource() noexcept;

			/**
			 * @fn Encode
			 * @brief Encode une NkImage en SVG en l'enrobant dans un <image href="data:image/png;base64,...">
			 *        de même taille (pas une vectorisation).
			 * @param img Image source ; une image en flottants passe d'abord en RGBA32 ou RGB24 par
			 *        NkImage::Convert (valeurs bornées à [0, 1]).
			 * @param out Reçoit le texte SVG, alloué par NkAlloc ; l'appelant le libère avec memory::NkFree.
			 * @param outSize Reçoit la taille du texte en octets.
			 * @return true si l'encodage a réussi ; false pour une image invalide ou un échec du PNG.
			 * @note Écrite le 25/12/2026 (avant : un bouchon qui rendait toujours false). Le document se relit
			 *       par Decode, qui lit les <image> en « data:image/png;base64 ».
			 */
			static bool Encode(const NkImage &img, uint8 *&out, usize &outSize) noexcept;
			/**
			 * @fn EncodeToFile
			 * @brief Écrit une NkImage dans un fichier .svg (le document de Encode).
			 * @param img Image source.
			 * @param path Chemin du fichier, remplacé s'il existe.
			 * @return true si le document est encodé et écrit en entier.
			 */
			static bool EncodeToFile(const NkImage &img, const char *path) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKIMAGE_NKSVGCODEC_H__
