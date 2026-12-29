/**
 * @file NkVec2.h
 * @brief Le vecteur 2D générique NkVec2T<T>.
 *        Morceau de NkVec.h : inclure NkVec.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMATH_NKVEC2_H__
#define __NKENTSEU_NKMATH_NKVEC2_H__

#include "NKMath/NkVecLength.h"

namespace nkentseu {

	namespace math {

		// =================================================================
		// Structure : NkVec2T<T>
		// =================================================================
		// Vecteur 2D générique pour coordonnées, UV, tailles, couleurs.
		// Opérations disponibles : arithmétique, produit scalaire,
		// normalisation, interpolation, réflexions 2D.
		// Note : Pas de produit vectoriel 3D (résultat scalaire via Collinear).
		// =================================================================
		/**
		 * @brief Vecteur 2D sur `T`, accessible par (x, y), (u, v), (width, height), (r, g) ou comme tableau.
		 */
		template <typename T> struct NkVec2T {
				// -----------------------------------------------------------------
				// Union de membres : accès sémantique multiple aux mêmes données
				// -----------------------------------------------------------------
				/**
				 * @brief Accès aux mêmes composantes par plusieurs noms ou par tableau.
				 */
				union {
						/**
						 * @brief Coordonnées cartésiennes (x, y).
						 */
						struct {
								T x, y; ///< Abscisse et ordonnée.
						}; // Coordonnées cartésiennes

						/**
						 * @brief Coordonnées de texture (u, v).
						 */
						struct {
								T u, v; ///< Coordonnées de texture.
						}; // Coordonnées de texture

						/**
						 * @brief Dimensions rectangulaires (width, height).
						 */
						struct {
								T width, height; ///< Largeur et hauteur.
						}; // Dimensions rectangulaires

						/**
						 * @brief Composantes de couleur (r, g).
						 */
						struct {
								T r, g; ///< Rouge et vert.
						}; // Composantes couleur (RG)

						T data[2]; ///< Accès par tableau.
				};

				// -----------------------------------------------------------------
				// Section : Constructeurs
				// -----------------------------------------------------------------
				/** @brief Constructeur par défaut : le vecteur (0, 0). */
				constexpr NkVec2T() noexcept : x(T(0)), y(T(0)) {
				}

				/**
				 * @brief Remplit les deux composantes avec la même valeur.
				 * @param scalar Valeur.
				 */
				constexpr explicit NkVec2T(T scalar) noexcept : x(scalar), y(scalar) {
				}

				/**
				 * @brief Construit depuis les deux composantes.
				 * @param x Abscisse.
				 * @param y Ordonnée.
				 */
				constexpr NkVec2T(T x, T y) noexcept : x(x), y(y) {
				}

				/**
				 * @brief Copie les deux premières valeurs d'un tableau.
				 * @param pointer Tableau d'au moins 2 éléments.
				 */
				constexpr explicit NkVec2T(const T *pointer) noexcept : x(pointer[0]), y(pointer[1]) {
				}

				/** @brief Constructeur de copie (généré par le compilateur). */
				NkVec2T(const NkVec2T &) noexcept = default;

				/**
				 * @brief Opérateur d'affectation : généré par défaut (optimisation compilateur)
				 */
				NkVec2T &operator=(const NkVec2T &) noexcept = default;

				/**
				 * @brief Constructeur de conversion cross-type explicite (ex: float→int)
				 * @param other Autre vecteur 2D, opérande de l'opération
				 */
				template <typename U>
				constexpr explicit NkVec2T(const NkVec2T<U> &other) noexcept
					: x(static_cast<T>(other.x)), y(static_cast<T>(other.y)) {
				}

				/**
				 * @brief Opérateur d'affectation cross-type
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				template <typename U> NkVec2T &operator=(const NkVec2T<U> &other) {
					x = static_cast<T>(other.x);
					y = static_cast<T>(other.y);
					return *this;
				}

				// -----------------------------------------------------------------
				// Section : Conversions et accesseurs bruts
				// -----------------------------------------------------------------
				// Conversion implicite vers pointeur mutable
				operator T *() noexcept {
					return data;
				}

				// Conversion implicite vers pointeur constant
				operator const T *() const noexcept {
					return data;
				}

				/**
				 * @brief Conversion vers vecteur de type différent (template)
				 * @return Vecteur NkVec2T<U> construit avec les composantes (x, y) de ce vecteur
				 */
				template <typename U> operator NkVec2T<U>() noexcept {
					return NkVec2T<U>(x, y);
				}

				/**
				 * @brief Conversion vers vecteur de type différent constant (template)
				 * @return Vecteur converti, composante par composante (template)
				 */
				template <typename U> operator const NkVec2T<U>() const noexcept {
					return NkVec2T<U>(x, y);
				}

				/**
				 * @brief Opérateur d'indexation mutable avec masquage de borne (0 ou 1)
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : opérateur d'indexation mutable avec masquage de borne (0 ou 1)
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index & 1];
				}

				/**
				 * @brief Opérateur d'indexation constant avec masquage de borne (0 ou 1)
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : opérateur d'indexation constant avec masquage de borne (0 ou 1)
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index & 1];
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs arithmétiques unaires et binaires
				// -----------------------------------------------------------------
				/**
				 * @brief Négation unaire : retourne le vecteur opposé
				 * @return Le vecteur obtenu : négation unaire
				 */
				NK_FORCE_INLINE NkVec2T operator-() const noexcept {
					return {-x, -y};
				}

				/**
				 * @brief Addition composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Le vecteur obtenu : addition composante par composante
				 */
				NK_FORCE_INLINE NkVec2T operator+(const NkVec2T &other) const noexcept {
					return {x + other.x, y + other.y};
				}

				/**
				 * @brief Soustraction composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Le vecteur obtenu : soustraction composante par composante
				 */
				NK_FORCE_INLINE NkVec2T operator-(const NkVec2T &other) const noexcept {
					return {x - other.x, y - other.y};
				}

				/**
				 * @brief Multiplication composante par composante (produit de Hadamard)
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Le vecteur obtenu : multiplication composante par composante (produit de Hadamard)
				 */
				NK_FORCE_INLINE NkVec2T operator*(const NkVec2T &other) const noexcept {
					return {x * other.x, y * other.y};
				}

				/**
				 * @brief Division composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Le vecteur obtenu : division composante par composante
				 */
				NK_FORCE_INLINE NkVec2T operator/(const NkVec2T &other) const noexcept {
					return {x / other.x, y / other.y};
				}

				/**
				 * @brief Multiplication par scalaire
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu : multiplication par scalaire
				 */
				NK_FORCE_INLINE NkVec2T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar};
				}

				/**
				 * @brief Division par scalaire (optimisée par inversion multiplicative)
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu : division par scalaire (optimisée par inversion multiplicative)
				 */
				NK_FORCE_INLINE NkVec2T operator/(T scalar) const noexcept {
					T inverse = T(1) / scalar;
					return {x * inverse, y * inverse};
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs d'affectation composée
				// -----------------------------------------------------------------
				/**
				 * @brief Ajoute `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator+=(const NkVec2T &other) noexcept {
					x += other.x;
					y += other.y;
					return *this;
				}

				/**
				 * @brief Retranche `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator-=(const NkVec2T &other) noexcept {
					x -= other.x;
					y -= other.y;
					return *this;
				}

				/**
				 * @brief Multiplie en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator*=(const NkVec2T &other) noexcept {
					x *= other.x;
					y *= other.y;
					return *this;
				}

				/**
				 * @brief Divise en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator/=(const NkVec2T &other) noexcept {
					x /= other.x;
					y /= other.y;
					return *this;
				}

				/**
				 * @brief Multiplie chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator*=(T scalar) noexcept {
					x *= scalar;
					y *= scalar;
					return *this;
				}

				/**
				 * @brief Divise chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator/=(T scalar) noexcept {
					T inverse = T(1) / scalar;
					x *= inverse;
					y *= inverse;
					return *this;
				}

				/**
				 * @brief Multiplication scalaire commutative (fonction amie)
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : multiplication scalaire commutative (fonction amie)
				 */
				friend NK_FORCE_INLINE NkVec2T operator*(T scalar, const NkVec2T &vector) noexcept {
					return vector * scalar;
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs d'incrémentation/décrémentation
				// -----------------------------------------------------------------
				/**
				 * @brief Incrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator++() noexcept {
					++x;
					++y;
					return *this;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec2T &operator--() noexcept {
					--x;
					--y;
					return *this;
				}

				/**
				 * @brief Incrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Le vecteur obtenu, par l'opération : incrémente chaque composante de 1 (suffixe)
				 */
				NK_FORCE_INLINE NkVec2T operator++(int) noexcept {
					NkVec2T temporary(*this);
					++(*this);
					return temporary;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Le vecteur obtenu, par l'opération : décrémente chaque composante de 1 (suffixe)
				 */
				NK_FORCE_INLINE NkVec2T operator--(int) noexcept {
					NkVec2T temporary(*this);
					--(*this);
					return temporary;
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs de comparaison
				// -----------------------------------------------------------------
				/**
				 * @brief Égalité avec tolérance flottante si T est un type floating-point
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : égalité avec tolérance flottante
				 * si T est un type floating-point
				 */
				friend NK_FORCE_INLINE bool operator==(const NkVec2T &left, const NkVec2T &right) noexcept {
					if constexpr (traits::NkIsFloatingPoint_v<T>) {
						return NkFabs(left.x - right.x) <= T(NkVectorEpsilon) &&
							   NkFabs(left.y - right.y) <= T(NkVectorEpsilon);
					} else {
						return (left.x == right.x) && (left.y == right.y);
					}
				}

				/**
				 * @brief Inégalité déléguée à l'égalité (principe DRY)
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : inégalité déléguée à l'égalité
				 * (principe DRY)
				 */
				friend NK_FORCE_INLINE bool operator!=(const NkVec2T &left, const NkVec2T &right) noexcept {
					return !(left == right);
				}

				// -----------------------------------------------------------------
				// Section : Produit scalaire et métriques de longueur
				// -----------------------------------------------------------------
				/**
				 * @brief Produit scalaire (dot product) : mesure de l'alignement
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return La valeur calculée : produit scalaire (dot product)
				 */
				NK_FORCE_INLINE T Dot(const NkVec2T &other) const noexcept {
					return x * other.x + y * other.y;
				}

				/**
				 * @brief Carré de la longueur : évite un sqrt coûteux pour les comparaisons
				 * @return La valeur calculée : carré de la longueur
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y;
				}

				/**
				 * @brief Longueur euclidienne : racine carrée de LenSq avec garde epsilon
				 * @return La valeur calculée : longueur euclidienne
				 */
				NK_FORCE_INLINE T Len() const noexcept {
					T lengthSquared = LenSq();
					if (NkVecIsTooShort(lengthSquared)) {
						return T(0);
					}
					return NkVecSqrt(lengthSquared);
				}

				/**
				 * @brief Distance euclidienne vers un autre vecteur
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return La valeur calculée : distance euclidienne vers un autre vecteur
				 */
				NK_FORCE_INLINE T Distance(const NkVec2T &other) const noexcept {
					return (*this - other).Len();
				}

				// -----------------------------------------------------------------
				// Section : Normalisation
				// -----------------------------------------------------------------
				/**
				 * @brief Normalisation en place : modifie le vecteur courant
				 */
				void Normalize() noexcept {
					T lengthSquared = LenSq();
					if (NkVecIsTooShort(lengthSquared)) {
						return;
					}
					T inverseLength = T(1) / NkVecSqrt(lengthSquared);
					x *= inverseLength;
					y *= inverseLength;
				}

				/**
				 * @brief Normalisation immuable : retourne un nouveau vecteur normalisé
				 * @return Le vecteur obtenu : normalisation immuable
				 */
				NK_FORCE_INLINE NkVec2T Normalized() const noexcept {
					NkVec2T copy(*this);
					copy.Normalize();
					return copy;
				}

				/**
				 * @brief Test d'unité : vérifie si la longueur est proche de 1
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : test d'unité
				 */
				NK_FORCE_INLINE bool IsUnit() const noexcept {
					return NkFabs(static_cast<float32>(LenSq()) - 1.0f) < 2.0f * static_cast<float32>(NkEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Opérations géométriques 2D
				// -----------------------------------------------------------------
				/**
				 * @brief Normale perpendiculaire (rotation 90° anti-horaire)
				 * @return Le vecteur obtenu : normale perpendiculaire (rotation 90° anti-horaire)
				 */
				NK_FORCE_INLINE NkVec2T Normal() const noexcept {
					return {-y, x};
				}

				/**
				 * @brief Rotation de 90° anti-horaire (alias de Normal)
				 * @return Le vecteur obtenu : rotation de 90° anti-horaire (alias de Normal)
				 */
				NK_FORCE_INLINE NkVec2T Rotate90() const noexcept {
					return {-y, x};
				}

				/**
				 * @brief Rotation de 180° (inversion complète)
				 * @return Le vecteur obtenu : rotation de 180° (inversion complète)
				 */
				NK_FORCE_INLINE NkVec2T Rotate180() const noexcept {
					return {-x, -y};
				}

				/**
				 * @brief Rotation de 270° anti-horaire (ou 90° horaire)
				 * @return Le vecteur obtenu : rotation de 270° anti-horaire (ou 90° horaire)
				 */
				NK_FORCE_INLINE NkVec2T Rotate270() const noexcept {
					return {y, -x};
				}

				/**
				 * @brief Projection orthogonale de ce vecteur sur 'onto'
				 * @param onto Vecteur sur lequel on projette
				 * @return Le vecteur obtenu : projection orthogonale de ce vecteur sur 'onto'
				 */
				NK_FORCE_INLINE NkVec2T Project(const NkVec2T &onto) const noexcept {
					T denominator = onto.LenSq();
					if (denominator < T(NkVectorEpsilon)) {
						return {};
					}
					T factor = Dot(onto) / denominator;
					return onto * factor;
				}

				/**
				 * @brief Rejet : composante perpendiculaire à 'onto'
				 * @param onto Vecteur sur lequel on projette
				 * @return Le vecteur obtenu : composante perpendiculaire à 'onto'
				 */
				NK_FORCE_INLINE NkVec2T Reject(const NkVec2T &onto) const noexcept {
					return *this - Project(onto);
				}

				/**
				 * @brief Réflexion par rapport à une normale unitaire 'n'
				 * @param normal Normale de la surface
				 * @return Le vecteur obtenu : réflexion par rapport à une normale unitaire 'n'
				 */
				NK_FORCE_INLINE NkVec2T Reflect(const NkVec2T &normal) const noexcept {
					return *this - normal * (T(2) * Dot(normal));
				}

				// -----------------------------------------------------------------
				// Section : Interpolation
				// -----------------------------------------------------------------
				/**
				 * @brief Interpolation linéaire : t ∈ [0, 1] entre *this et 'to'
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : interpolation linéaire
				 */
				NK_FORCE_INLINE NkVec2T Lerp(const NkVec2T &to, float32 t) const noexcept {
					return *this + (to - *this) * static_cast<T>(t);
				}

				/**
				 * @brief Lerp puis normalisation : utile pour interpoler des directions
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : lerp puis normalisation
				 */
				NK_FORCE_INLINE NkVec2T NLerp(const NkVec2T &to, float32 t) const noexcept {
					return Lerp(to, t).Normalized();
				}

				/**
				 * @brief Spherical Linear Interpolation (SLerp) sur le cercle unitaire
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : spherical Linear Interpolation (SLerp) sur le cercle unitaire
				 */
				NkVec2T SLerp(const NkVec2T &to, float32 t) const noexcept {
					if (t < 0.01f) {
						return Lerp(to, t);
					}
					NkVec2T fromNormalized = Normalized();
					NkVec2T toNormalized = NkVec2T(to).Normalized();
					float32 cosAngle = NkClamp(static_cast<float32>(fromNormalized.Dot(toNormalized)), -1.0f, 1.0f);
					if (cosAngle > 1.0f - static_cast<float32>(NkEpsilon)) {
						return NLerp(to, t);
					}
					float32 angle = NkAcos(cosAngle);
					float32 sinAngle = NkSin(angle);
					float32 coefficientA = NkSin((1.0f - t) * angle) / sinAngle;
					float32 coefficientB = NkSin(t * angle) / sinAngle;
					return fromNormalized * static_cast<T>(coefficientA) + toNormalized * static_cast<T>(coefficientB);
				}

				/**
				 * @brief Test de colinéarité via produit croisé scalaire 2D
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : test de colinéarité via produit
				 * croisé scalaire 2D
				 */
				NK_FORCE_INLINE bool Collinear(const NkVec2T &other) const noexcept {
					return NkFabs(static_cast<float32>(x * other.y - y * other.x)) < static_cast<float32>(NkEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Constantes statiques prédéfinies
				// -----------------------------------------------------------------
				/**
				 * @brief Vecteur nul : toutes les composantes valent 0.
				 * @return Le vecteur obtenu : vecteur nul
				 */
				static constexpr NkVec2T Zero() noexcept {
					return {};
				}

				/**
				 * @brief Vecteur constant (1, 1).
				 * @return Le vecteur obtenu : vecteur constant (1, 1)
				 */
				static constexpr NkVec2T One() noexcept {
					return {T(1), T(1)};
				}

				/**
				 * @brief Vecteur constant (1, 0).
				 * @return Le vecteur obtenu : vecteur constant (1, 0)
				 */
				static constexpr NkVec2T UnitX() noexcept {
					return {T(1), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, 1).
				 * @return Le vecteur obtenu : vecteur constant (0, 1)
				 */
				static constexpr NkVec2T UnitY() noexcept {
					return {T(0), T(1)};
				}

				// -----------------------------------------------------------------
				// Section : Sérialisation et E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Conversion en chaîne de caractères lisible
				 * @return La chaîne obtenue : conversion en chaîne de caractères lisible
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1})", x, y);
				}

				/**
				 * @brief Surcharge globale de ToString pour appel fonctionnel
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return La chaîne obtenue : surcharge globale de ToString pour appel fonctionnel
				 */
				friend NkString ToString(const NkVec2T &vector) {
					return vector.ToString();
				}

		}; // struct NkVec2T

	} // namespace math

} // namespace nkentseu

#endif // __NKENTSEU_NKMATH_NKVEC2_H__
