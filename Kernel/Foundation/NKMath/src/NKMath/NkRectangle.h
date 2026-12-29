/**
 * @file NkRectangle.h
 * @brief Rectangle 2D aligné sur les axes : géométrie, englobement et tests.
 * @details Définition des classes NkRectangle (spécialisée float32) et NkRectT<T>
 *            (générique) représentant des rectangles axis-aligned (AABB) en 2D.
 *
 *          Fonctionnalités principales :
 *            - NkRectangle : rectangle flottant avec opérations géométriques avancées
 *              (Clamp, Corner, SeparatingAxis, Enlarge, AABB, Center)
 *            - NkRectT<T> : template générique pour rectangles avec containment,
 *              centre, comparaison et sérialisation
 *
 *          Conception :
 *            - NkRectangle : méthodes non-inline dans NkRectangle.cpp (règle projet)
 *            - NkRectT<T> : template inline dans le header pour instanciation
 *            - Union de membres pour accès flexible (x/y/width/height ou position/size)
 * @ingroup NKMath
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_RECTANGLE_H__
#define __NKENTSEU_RECTANGLE_H__

// =====================================================================
// Inclusions des dépendances du projet
// =====================================================================
#include "NKMath/NkLegacySystem.h" // Types fondamentaux : float32, int32, etc.
#include "NKMath/NkVec.h"		   // Types NkVector2f et NkVec2T<T>
#include "NKMath/NkSegment.h"	   // Type NkSegment pour les tests d'axe

// 2026-09-25 : les operator<<(std::ostream&, ...) de ce fichier ont ete
// RETIRES. Ils n'etaient qu'une enveloppe autour de ToString(), mais ils
// faisaient dependre NKMath de libstdc++ : un kit compile contre libstdc++
// ne se liait plus avec une chaine qui a libc++ (celle qu'embarque NKCode).
// Remplacement : `couleur.ToString()` ou `NkFormat("{0}", couleur)`, qui
// etaient deja le CORPS de ces operateurs -- et qui sont 1,92x plus rapides
// que le passage par un std::ostringstream (banc du 25/09 : 461 ns contre
// 883 ns par couleur, meme texte au caractere pres).

// =====================================================================
// Namespace principal du projet
// =====================================================================
namespace nkentseu {

	// =================================================================
	// Sous-namespace mathématique : types et opérations géométriques 2D
	// =================================================================
	namespace math {

		// =================================================================
		// Classe : NkRectangle
		// =================================================================
		// Rectangle axis-aligned (AABB) spécialisé float32 avec opérations
		// géométriques avancées pour collision, culling et layout.
		//
		// Représentation :
		//   - corner : coin supérieur gauche (origine du rectangle)
		//   - size   : dimensions (largeur, hauteur) positives
		//
		// Note : Les coordonnées Y croissent vers le bas (convention écran)
		// =================================================================
		/**
		 * @brief Rectangle aligné sur les axes (AABB) en float32, avec opérations géométriques pour la collision, le
		 * culling et la mise en page ; origine en haut à gauche, Y vers le bas.
		 */
		class NkRectangle {
				// -----------------------------------------------------------------
				// Section : Membres publics (interface)
				// -----------------------------------------------------------------
			public:
				// -----------------------------------------------------------------
				// Sous-section : Données membres
				// -----------------------------------------------------------------
				NkVector2f corner; ///< Coin supérieur gauche du rectangle (origine)
				NkVector2f size;   ///< Dimensions du rectangle (largeur, hauteur)

				// -----------------------------------------------------------------
				// Sous-section : Constructeurs
				// -----------------------------------------------------------------
				/** @brief Constructeur par défaut : à l'origine, de taille (1, 1). */
				NkRectangle();

				/**
				 * @brief Construit depuis un coin et une taille.
				 * @param cornerPoint Coin.
				 * @param dimensions Largeur et hauteur.
				 */
				NkRectangle(const NkVector2f &cornerPoint, const NkVector2f &dimensions);

				/**
				 * @brief Construit depuis quatre scalaires.
				 * @param x Abscisse du coin.
				 * @param y Ordonnée du coin.
				 * @param width Largeur.
				 * @param height Hauteur.
				 */
				NkRectangle(float32 x, float32 y, float32 width, float32 height);

				/**
				 * @brief Construit depuis un coin et deux dimensions.
				 * @param cornerPoint Coin.
				 * @param width Largeur.
				 * @param height Hauteur.
				 */
				NkRectangle(const NkVector2f &cornerPoint, float32 width, float32 height);

				/**
				 * @brief Construit depuis les coordonnées du coin et une taille.
				 * @param x Abscisse du coin.
				 * @param y Ordonnée du coin.
				 * @param dimensions Largeur et hauteur.
				 */
				NkRectangle(float32 x, float32 y, const NkVector2f &dimensions);

				// -----------------------------------------------------------------
				// Sous-section : Opérateur d'affectation
				// -----------------------------------------------------------------
				/**
				 * @brief Affectation d'un rectangle à un autre (retour par référence)
				 * @param other Autre rectangle, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NkRectangle &operator=(const NkRectangle &other);

				// -----------------------------------------------------------------
				// Sous-section : Méthodes géométriques (définies dans .cpp)
				// -----------------------------------------------------------------
				/**
				 * @brief Clamp : projette un point dans les limites du rectangle
				 * @param point Point 2D concerné
				 * @return Le vecteur obtenu, par l'opération : projette un point dans les limites du rectangle
				 */
				NkVector2f Clamp(const NkVector2f &point);

				/**
				 * @brief Corner : retourne le Nième coin du rectangle (0-3, cyclique)
				 * 0: droit, 1: bas-droit, 2: bas, 3: gauche (origine)
				 * @param cornerIndex Indice du coin
				 * @return Le vecteur obtenu : nième coin du rectangle
				 */
				NkVector2f Corner(int cornerIndex);

				/**
				 * @brief SeparatingAxis : test de séparation SAT pour collision
				 * Retourne true si l'axe sépare ce rectangle d'un autre
				 * @param axis Axe de rotation
				 * @return Vrai si la condition décrite par le résumé est satisfaite, faux sinon
				 */
				bool SeparatingAxis(const NkSegment &axis);

				/**
				 * @brief Enlarge (point) : étend le rectangle pour inclure un point
				 * @param point Point 2D concerné
				 * @return Le rectangle obtenu : étend le rectangle pour inclure un point
				 */
				NkRectangle Enlarge(const NkVector2f &point);

				/**
				 * @brief Enlarge (rectangle) : étend ce rectangle pour inclure un autre
				 * @param extender Élément à étendre
				 * @return Le rectangle obtenu : étend ce rectangle pour inclure un autre
				 */
				NkRectangle Enlarge(const NkRectangle &extender);

				/**
				 * @brief AABB : calcule l'enveloppe axis-aligned de plusieurs rectangles
				 * @param rectangleArray Tableau de rectangles
				 * @param rectangleCount Nombre de rectangles
				 * @return Le rectangle obtenu, par l'opération : calcule l'enveloppe axis-aligned de plusieurs
				 * rectangles
				 */
				static NkRectangle AABB(const NkRectangle *rectangleArray, int rectangleCount);

				/**
				 * @brief Center : retourne le point central du rectangle
				 * @return Le vecteur obtenu : point central du rectangle
				 */
				NkVector2f Center();

				// -----------------------------------------------------------------
				// Sous-section : Sérialisation et E/S
				// -----------------------------------------------------------------
				/**
				 * @brief ToString : conversion en chaîne formatée pour débogage
				 * @return La chaîne obtenue : conversion en chaîne formatée pour débogage
				 */
				NkString ToString() const;

				/**
				 * @brief Surcharge globale de ToString pour appel fonctionnel libre
				 * @param rectangle Rectangle concerné
				 * @return La chaîne obtenue : surcharge globale de ToString pour appel fonctionnel libre
				 */
				friend NkString ToString(const NkRectangle &rectangle);

		}; // class NkRectangle

		// =================================================================
		// Classe template : NkRectT<T>
		// =================================================================
		// Rectangle axis-aligned générique pour tout type arithmétique T.
		//
		// Accès aux membres via union :
		//   - position/size : accès sémantique vectoriel
		//   - x/y/width/height : accès scalaire nommé
		//   - left/top/w/h : alias sémantiques alternatifs
		//
		// Conçu pour : UI layout, grille de tuiles, collision discrète
		// =================================================================
		/**
		 * @brief Rectangle générique sur `T` (position et taille, avec alias de nom : x/left, y/top, width, height) ;
		 * l'axe Y croît vers le bas (convention écran).
		 */
		template <typename T> class NkRectT {
				// -----------------------------------------------------------------
				// Section : Membres publics (interface)
				// -----------------------------------------------------------------
			public:
				// -----------------------------------------------------------------
				// Sous-section : Union de données (accès flexible)
				// -----------------------------------------------------------------
				/**
				 * @brief Accès aux mêmes données par plusieurs noms (x/left, y/top, width, height) ou par tableau.
				 */
				union {
						/**
						 * @brief Vue scalaire avec alias sémantiques multiples
						 */
						struct {
								/**
								 * @brief Position X du rectangle, accessible sous les noms `x` et `left` (bord gauche)
								 */
								union {
										T x;	///< Position X.
										T left; ///< Bord gauche (même donnée que x).
								}; ///< Position X ou bord gauche

								/**
								 * @brief Position Y du rectangle, accessible sous les noms `y` et `top` (bord haut)
								 */
								union {
										T y;   ///< Position Y.
										T top; ///< Bord haut (même donnée que y).
								}; ///< Position Y ou bord haut

								/**
								 * @brief Largeur du rectangle, accessible sous les noms `width` et `w`
								 */
								union {
										T width; ///< Largeur.
										T w;	 ///< Largeur (même donnée que width).
								}; ///< Largeur du rectangle

								/**
								 * @brief Hauteur du rectangle, accessible sous les noms `height` et `h`
								 */
								union {
										T height; ///< Hauteur.
										T h;	  ///< Hauteur (même donnée que height).
								}; ///< Hauteur du rectangle
						};

						/**
						 * @brief Vue vectorielle : position et taille comme vecteurs 2D
						 */
						struct {
								NkVec2T<T> position; ///< Position (x, y) du coin supérieur gauche
								NkVec2T<T> size;	 ///< Dimensions (width, height)
						};

				}; // union

				// -----------------------------------------------------------------
				// Sous-section : Constructeurs
				// -----------------------------------------------------------------
				/** @brief Constructeur par défaut : rectangle nul à l'origine. */
				NkRectT() : position(T(0), T(0)), size(T(0), T(0)) {
				}

				/**
				 * @brief Construit depuis quatre scalaires.
				 * @param posX Abscisse du coin.
				 * @param posY Ordonnée du coin.
				 * @param rectWidth Largeur.
				 * @param rectHeight Hauteur.
				 */
				NkRectT(T posX, T posY, T rectWidth, T rectHeight) : position(posX, posY), size(rectWidth, rectHeight) {
				}

				/**
				 * @brief Construit depuis une position et une taille.
				 * @param rectPosition Position du coin.
				 * @param rectSize Largeur et hauteur.
				 */
				NkRectT(const NkVec2T<T> &rectPosition, const NkVec2T<T> &rectSize)
					: position(rectPosition), size(rectSize) {
				}

				/**
				 * @brief Constructeur de copie (même type).
				 * @param source Rectangle copié.
				 */
				NkRectT(const NkRectT &source) : position(source.position), size(source.size) {
				}

				/**
				 * @brief Constructeur de conversion cross-type (U → T)
				 * @param sourcePosition Position du rectangle source
				 * @param sourceSize Taille du rectangle source
				 */
				template <typename U>
				NkRectT(const NkVec2T<U> &sourcePosition, const NkVec2T<U> &sourceSize)
					: position(sourcePosition), size(sourceSize) {
				}

				/**
				 * @brief Constructeur de conversion cross-type depuis NkRectT<U>
				 * @param source Objet source de la conversion
				 */
				template <typename U>
				NkRectT(const NkRectT<U> &source)
					: position(static_cast<NkVec2T<T>>(source.position)), size(static_cast<NkVec2T<T>>(source.size)) {
				}

				// -----------------------------------------------------------------
				// Sous-section : Opérateur d'affectation
				// -----------------------------------------------------------------
				/**
				 * @brief Affectation depuis un NkRectT de même type T
				 * @param source Objet source de la conversion
				 * @return Référence vers l'objet courant, modifié
				 */
				NkRectT &operator=(const NkRectT &source) {
					x = source.x;
					y = source.y;
					width = source.width;
					height = source.height;
					return *this;
				}

				// -----------------------------------------------------------------
				// Sous-section : Accesseurs géométriques
				// -----------------------------------------------------------------
				/**
				 * @brief GetCenter : retourne le point central du rectangle
				 * @return Le vecteur obtenu : point central du rectangle
				 */
				NkVec2T<T> GetCenter() const {
					return NkVec2T<T>(x + width / static_cast<T>(2), y + height / static_cast<T>(2));
				}

				/**
				 * @brief GetCenterX : retourne la coordonnée X du centre
				 * @return La valeur calculée : coordonnée X du centre
				 */
				T GetCenterX() const {
					return x + width / static_cast<T>(2);
				}

				/**
				 * @brief GetCenterY : retourne la coordonnée Y du centre
				 * @return La valeur calculée : coordonnée Y du centre
				 */
				T GetCenterY() const {
					return y + height / static_cast<T>(2);
				}

				// -----------------------------------------------------------------
				// Sous-section : Requêtes de containment
				// -----------------------------------------------------------------
				/**
				 * @brief Contains (scalaire) : teste si un point (px, py) est dans le rectangle
				 * Note : bord droit et bas exclusifs (convention demi-ouvert)
				 * @param pointX Coordonnée X du point
				 * @param pointY Coordonnée Y du point
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : teste si un point (px, py) est
				 * dans le rectangle Note
				 */
				bool Contains(T pointX, T pointY) const {
					return (pointX >= x) && (pointX < (x + width)) && (pointY >= y) && (pointY < (y + height));
				}

				/**
				 * @brief Contains (vectoriel) : teste si un point vectoriel est dans le rectangle
				 * @param point Point testé ou transformé
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : teste si un point vectoriel est
				 * dans le rectangle
				 */
				template <typename U> bool Contains(const NkVec2T<U> &point) const {
					return Contains(static_cast<T>(point.x), static_cast<T>(point.y));
				}

				// -----------------------------------------------------------------
				// Sous-section : Opérateurs de comparaison
				// -----------------------------------------------------------------
				/**
				 * @brief Égalité : comparaison stricte des quatre composantes
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : comparaison stricte des quatre
				 * composantes
				 */
				friend bool operator==(const NkRectT &left, const NkRectT &right) noexcept {
					return (left.x == right.x) && (left.y == right.y) && (left.width == right.width) &&
						   (left.height == right.height);
				}

				/**
				 * @brief Inégalité : déléguée à l'opérateur d'égalité (principe DRY)
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : déléguée à l'opérateur d'égalité
				 * (principe DRY)
				 */
				friend bool operator!=(const NkRectT &left, const NkRectT &right) noexcept {
					return !(left == right);
				}

				// -----------------------------------------------------------------
				// Sous-section : Sérialisation et E/S
				// -----------------------------------------------------------------
				/**
				 * @brief ToString : conversion en chaîne formatée pour débogage
				 * @return La chaîne obtenue : conversion en chaîne formatée pour débogage
				 */
				NkString ToString() const {
					return NkFormat("NkRectT[pos({0}, {1}); size({2}, {3})]", x, y, width, height);
				}

		}; // class NkRectT<T>

		// =================================================================
		// Aliases de types pour NkRectT<T>
		// =================================================================
		/**
		 * @brief Alias de `NkRectT<int32>`.
		 */
		using NkIntRect = NkRectT<int32>; // Rectangle entier pour UI/grid
		/**
		 * @brief Alias de `NkRectT<float32>`.
		 */
		using NkFloatRect = NkRectT<float32>; // Rectangle float pour géométrie
		/**
		 * @brief Noms canoniques 2D (utilises par NKCanvas/NKUI/NKRenderer). Domicilies
		 * ici car ce sont des types purement math ; NKCanvas ne fait que les
		 * re-exporter dans le namespace renderer pour la commodite.
		 */
		using NkRect2i = NkRectT<int32>; // alias 2D entier (clip, viewport, UI)
		/**
		 * @brief Alias de `NkRectT<float32>`.
		 */
		using NkRect2f = NkRectT<float32>; // alias 2D float (geometrie 2D)
		/**
		 * @brief Alias de `NkRectT<float64>`.
		 */
		using NkRect2d = NkRectT<float64>;
		/**
		 * @brief Alias de `NkRectT<uint32>`.
		 */
		using NkRect2u = NkRectT<uint32>;
		/**
		 * @brief Alias de `NkRectT<float32>`.
		 */
		using NkRectF = NkRectT<float32>;
		/**
		 * @brief Alias de `NkRectT<float64>`.
		 */
		using NkRectD = NkRectT<float64>;
		/**
		 * @brief Alias de `NkRectT<int32>`.
		 */
		using NkRectI = NkRectT<int32>;
		/**
		 * @brief Alias de `NkRectT<uint32>`.
		 */
		using NkRectU = NkRectT<uint32>;
		/**
		 * @brief Alias de `NkRectT<float32>`.
		 */
		using NkRectf = NkRectT<float32>;
		/**
		 * @brief Alias de `NkRectT<float64>`.
		 */
		using NkRectd = NkRectT<float64>;
		/**
		 * @brief Alias de `NkRectT<int32>`.
		 */
		using NkRecti = NkRectT<int32>;
		/**
		 * @brief Alias de `NkRectT<uint32>`.
		 */
		using NkRectu = NkRectT<uint32>;

		// =================================================================
		// Boite englobante d'un GROUPE de rectangles, et centrage du groupe
		// -----------------------------------------------------------------
		// Ces deux fonctions existent parce que trois applications les
		// avaient chacune reecrites -- ou, plus exactement, avaient toutes
		// les trois OUBLIE de les ecrire, ce qui produisait la meme mise en
		// page plaquee en haut a gauche avec un vide accumule de l'autre
		// cote (mesure le 2026-09-03 : jusqu'a 29,7 % de la largeur).
		//
		// ⚠️ CE N'EST PAS `Center()`, qui rend le centre d'UN rectangle. Ici
		// on deplace N rectangles SANS EN CHANGER AUCUNE TAILLE, pour que ce
		// qui reste devienne deux marges egales plutot qu'un trou d'un seul
		// cote. La nuance est toute la difference entre une mise en page qui
		// respire et une qui a l'air inachevee.
		// =================================================================

		/**
		 * @brief NkBoundingRect : le plus petit rectangle contenant les `count` premiers
		 * rectangles pointes par `rects`. Rend un rectangle nul si `count`
		 * vaut 0 -- un appelant qui n'a rien a englober n'a rien a centrer.
		 * @param rects Tableau de pointeurs vers les rectangles
		 * @param count Nombre d'éléments
		 * @return Le rectangle obtenu : le plus petit rectangle contenant les `count` premiers rectangles pointes par
		 * `rects`
		 */
		template <typename T> inline NkRectT<T> NkBoundingRect(NkRectT<T> *const *rects, uint32 count) {
			if (rects == nullptr || count == 0) {
				return NkRectT<T>(T(0), T(0), T(0), T(0));
			}
			T left = rects[0]->x;
			T top = rects[0]->y;
			T right = rects[0]->x + rects[0]->width;
			T bottom = rects[0]->y + rects[0]->height;
			for (uint32 i = 1; i < count; ++i) {
				const NkRectT<T> &r = *rects[i];
				if (r.x < left) {
					left = r.x;
				}
				if (r.y < top) {
					top = r.y;
				}
				if (r.x + r.width > right) {
					right = r.x + r.width;
				}
				if (r.y + r.height > bottom) {
					bottom = r.y + r.height;
				}
			}
			return NkRectT<T>(left, top, right - left, bottom - top);
		}

		/**
		 * @brief NkCenterWithin : translate TOUS les rectangles pour que leur boite
		 * englobante soit centree dans `region`. Les tailles et les positions
		 * RELATIVES sont conservees exactement -- c'est une translation, pas
		 * @param rects Tableau de pointeurs vers les rectangles
		 * @param count Nombre d'éléments
		 * @param region Rectangle dans lequel on centre
		 * @note Détail : Docs/reference/fr/NKMath/NkRectangle.md (section « NkCenterWithin »)
		 */
		template <typename T>
		inline void NkCenterWithin(NkRectT<T> *const *rects, uint32 count, const NkRectT<T> &region) {
			if (rects == nullptr || count == 0) {
				return;
			}
			const NkRectT<T> box = NkBoundingRect(rects, count);
			const T dx = region.x + (region.width - box.width) / T(2) - box.x;
			const T dy = region.y + (region.height - box.height) / T(2) - box.y;
			for (uint32 i = 0; i < count; ++i) {
				rects[i]->x += dx;
				rects[i]->y += dy;
			}
		}

	} // namespace math

	// =====================================================================
	// Spécialisations de NkToString pour intégration au système de formatage
	// =====================================================================
	// Permet d'utiliser NkRectT<T> et NkRectangle avec NkFormat() et les
	// utilitaires d'E/S du projet, avec support des options de formatage.
	// =====================================================================
	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param rectangle Rectangle concerné
	 * @param formatProperties Options de formatage du texte produit (type de format, largeur)
	 * @return La chaîne obtenue, par l'opération : formate l'objet en texte lisible, avec les propriétés de format
	 * `props` (voir NkFormat)
	 */
	template <typename T>
	inline NkString NkToString(const math::NkRectT<T> &rectangle, const NkFormatProps &formatProperties = {}) {
		return formatProperties.ApplyWidth(NkStringView(rectangle.ToString()), false);
	}

	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param rectangle Rectangle concerné
	 * @param formatProperties Options de formatage du texte produit (type de format, largeur)
	 * @return La chaîne obtenue, par l'opération : formate l'objet en texte lisible, avec les propriétés de format
	 * `props` (voir NkFormat)
	 */
	inline NkString NkToString(const math::NkRectangle &rectangle, const NkFormatProps &formatProperties = {}) {
		return formatProperties.ApplyWidth(NkStringView(rectangle.ToString()), false);
	}

} // namespace nkentseu

#endif // __NKENTSEU_RECTANGLE_H__

// =============================================================================
// EXEMPLES D'UTILISATION (documentation - ne pas compiler)
// =============================================================================
/*
	// ---------------------------------------------------------------------
	// Exemple 1 : Création de rectangles avec différents constructeurs
	// ---------------------------------------------------------------------
	#include "NKMath/NkRectangle.h"
	using namespace nkentseu::math;

	// Rectangle par défaut : origine (0,0), taille (1,1)
	NkRectangle defaultRect;

	// Rectangle via vecteurs : coin et taille
	NkVector2f topLeft(10.0f, 20.0f);
	NkVector2f dimensions(100.0f, 50.0f);
	NkRectangle vectorRect(topLeft, dimensions);  // [10,20] -> [110,70]

	// Rectangle via coordonnées scalaires
	NkRectangle scalarRect(0.0f, 0.0f, 1920.0f, 1080.0f);  // Écran Full HD

	// Rectangle mixte : coin vectoriel, taille scalaire
	NkRectangle mixedRect1(topLeft, 200.0f, 150.0f);

	// Rectangle mixte : coin scalaire, taille vectorielle
	NkRectangle mixedRect2(50.0f, 50.0f, dimensions);

	// ---------------------------------------------------------------------
	// Exemple 2 : Template NkRectT<T> pour différents types
	// ---------------------------------------------------------------------
	// Rectangle entier pour système de grille UI
	NkIntRect uiButton(100, 50, 200, 40);  // x=100, y=50, w=200, h=40

	// Rectangle float pour collision physique
	NkFloatRect hitbox(1.5f, 2.3f, 0.5f, 1.8f);

	// Conversion cross-type : int → float
	NkFloatRect floatFromInt(uiButton);  // Copie avec cast implicite

	// Accès via alias sémantiques
	int buttonLeft = uiButton.left;      // 100
	int buttonTop = uiButton.top;        // 50
	int buttonW = uiButton.w;            // 200

	// ---------------------------------------------------------------------
	// Exemple 3 : Requêtes géométriques de base
	// ---------------------------------------------------------------------
	NkRectangle viewport(0.0f, 0.0f, 800.0f, 600.0f);

	// Test d'appartenance d'un point
	bool isInside = viewport.Contains(NkVector2f(400.0f, 300.0f));  // true
	bool isOutside = viewport.Contains(NkVector2f(-10.0f, 0.0f));   // false

	// Calcul du centre
	NkVector2f center = viewport.Center();  // (400, 300)

	// Accès aux coins (index cyclique 0-3)
	NkVector2f corner0 = viewport.Corner(0);  // Coin droit
	NkVector2f corner1 = viewport.Corner(1);  // Coin bas-droit
	NkVector2f corner2 = viewport.Corner(2);  // Coin bas
	NkVector2f corner3 = viewport.Corner(3);  // Coin gauche (origine)

	// ---------------------------------------------------------------------
	// Exemple 4 : Clamping de positions dans un rectangle
	// ---------------------------------------------------------------------
	NkRectangle gameArea(0.0f, 0.0f, 100.0f, 100.0f);
	NkVector2f playerPos(150.0f, -20.0f);  // Hors limites

	// Clamp : projette la position dans les limites du rectangle
	NkVector2f clampedPos = gameArea.Clamp(playerPos);
	// Résultat : (100.0f, 0.0f) - coin inférieur droit

	// Utilisation typique : maintenir un sprite dans l'écran
	void KeepSpriteInViewport(NkVector2f& spritePos, const NkRectangle& viewport)
	{
		spritePos = viewport.Clamp(spritePos);
	}

	// ---------------------------------------------------------------------
	// Exemple 5 : Enveloppe AABB de plusieurs rectangles
	// ---------------------------------------------------------------------
	NkRectangle rects[3] = {
		{0.0f, 0.0f, 10.0f, 10.0f},
		{5.0f, 5.0f, 20.0f, 15.0f},
		{15.0f, 10.0f, 5.0f, 5.0f}
	};

	// Calcul de l'enveloppe englobante axis-aligned
	NkRectangle boundingBox = NkRectangle::AABB(rects, 3);
	// Résultat approximatif : [0,0] -> [25,20]

	// Utilisation : culling de groupe, calcul de bounds hiérarchiques
	NkRectangle ComputeSceneBounds(const std::vector<NkRectangle>& objects)
	{
		if (objects.empty()) {
			return NkRectangle();
		}
		return NkRectangle::AABB(objects.data(), static_cast<int>(objects.size()));
	}

	// ---------------------------------------------------------------------
	// Exemple 6 : Test de séparation d'axe (SAT) pour collision
	// ---------------------------------------------------------------------
	NkRectangle rectA(0.0f, 0.0f, 10.0f, 10.0f);
	NkRectangle rectB(15.0f, 5.0f, 10.0f, 10.0f);  // Décalé sur X

	// Création d'un axe de test (ex: normale d'une arête)
	NkSegment testAxis(NkVector2f(1.0f, 0.0f), NkVector2f(0.0f, 0.0f));

	// Test SAT : true si l'axe sépare les rectangles (pas de collision)
	bool isSeparated = rectA.SeparatingAxis(testAxis);

	// Note : pour une collision complète, tester tous les axes potentiels
	// (normales des arêtes des deux rectangles)

	// ---------------------------------------------------------------------
	// Exemple 7 : Expansion dynamique de rectangle
	// ---------------------------------------------------------------------
	NkRectangle initial(10.0f, 10.0f, 20.0f, 20.0f);  // [10,10] -> [30,30]

	// Enlarge avec un point : étend pour inclure le point
	NkRectangle expanded1 = initial.Enlarge(NkVector2f(50.0f, 15.0f));
	// Résultat : [10,10] -> [50,30]

	// Enlarge avec un rectangle : union des deux rectangles
	NkRectangle other(40.0f, 40.0f, 10.0f, 10.0f);  // [40,40] -> [50,50]
	NkRectangle expanded2 = initial.Enlarge(other);
	// Résultat : [10,10] -> [50,50]

	// Utilisation : mise à jour incrémentale des bounds d'un groupe
	void UpdateGroupBounds(NkRectangle& groupBounds, const NkRectangle& newMember)
	{
		groupBounds = groupBounds.Enlarge(newMember);
	}

	// ---------------------------------------------------------------------
	// Exemple 8 : Affichage et débogage
	// ---------------------------------------------------------------------
	NkRectangle debugRect(3.14f, 2.71f, 9.99f, 1.41f);

	// Via méthode membre ToString()
	NkString rectStr = debugRect.ToString();
	// Résultat : "NkRectT[pos(3.14, 2.71); size(9.99, 1.41)]"

	// Via flux de sortie standard
	std::cout << "Rectangle : " << debugRect << std::endl;

	// Via fonction globale NkToString avec formatage personnalisé
	NkString formatted = NkToString(
		debugRect,
		NkFormatProps().SetPrecision(2)
	);  // "NkRectT[pos(3.14, 2.71); size(9.99, 1.41)]"

	// Pour NkRectT<int>
	NkIntRect intRect(10, 20, 100, 50);
	std::cout << "UI Rect : " << intRect << std::endl;
	// Résultat : "NkRectT[pos(10, 20); size(100, 50)]"

	// ---------------------------------------------------------------------
	// Exemple 9 : Utilisation dans un système de layout UI
	// ---------------------------------------------------------------------
	class UIWidget {
	public:
		NkIntRect bounds;
		bool IsPointInWidget(int mouseX, int mouseY) const {
			return bounds.Contains(mouseX, mouseY);
		}
		NkVector2i GetWidgetCenter() const {
			return bounds.GetCenter();
		}
	};

	// ---------------------------------------------------------------------
	// Bonnes pratiques d'utilisation
	// ---------------------------------------------------------------------
	// ✓ Préférer NkIntRect pour l'UI (pas de flottants inutiles)
	// ✓ Utiliser Contains() plutôt que des comparaisons manuelles
	// ✓ Vérifier que size.x et size.y sont positifs pour éviter des bugs
	// ✓ Utiliser AABB() pour calculer des bounds hiérarchiques efficacement
	// ✗ Attention : Corner() utilise un modulo 4 - indexer avec précaution
	// ✗ Contains() est demi-ouvert [min, max) - adapter si besoin de fermé
*/