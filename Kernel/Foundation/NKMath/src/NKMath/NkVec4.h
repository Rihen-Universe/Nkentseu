/**
 * @file NkVec4.h
 * @brief Le vecteur 4D générique NkVec4T<T>.
 *        Morceau de NkVec.h : inclure NkVec.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMATH_NKVEC4_H__
#define __NKENTSEU_NKMATH_NKVEC4_H__

#include "NKMath/NkVec3.h"

namespace nkentseu {

	namespace math {

		// =================================================================
		// Structure : NkVec4T<T>
		// =================================================================
		// Vecteur 4D générique : coordonnées homogènes, couleurs RGBA,
		// stockage interne des quaternions.
		// =================================================================
		/**
		 * @brief Vecteur 4D sur `T`, accessible par (x, y, z, w), (r, g, b, a) ou comme tableau.
		 */
		template <typename T> struct NkVec4T {
				/**
				 * @brief Accès aux mêmes composantes par plusieurs noms ou par tableau.
				 */
				union {
						/**
						 * @brief Coordonnées homogènes (x, y, z, w).
						 */
						struct {
								T x, y, z, w; ///< Coordonnées homogènes.
						};

						/**
						 * @brief Composantes de couleur (r, g, b, a).
						 */
						struct {
								T r, g, b, a; ///< Rouge, vert, bleu, alpha.
						};

						T data[4]; ///< Accès par tableau.
				};

				// -----------------------------------------------------------------
				// Constructeurs
				// -----------------------------------------------------------------
				/** @brief Constructeur par défaut : (0, 0, 0, 1), w valant 1. */
				constexpr NkVec4T() noexcept : x(T(0)), y(T(0)), z(T(0)), w(T(1)) {
				}

				/** @brief x, y et z valent `scalar`, w vaut 1. @param scalar Valeur. */
				constexpr explicit NkVec4T(T scalar) noexcept : x(scalar), y(scalar), z(scalar), w(T(1)) {
				}

				/**
				 * @brief Construit depuis les quatre composantes.
				 * @param x Composante x.
				 * @param y Composante y.
				 * @param z Composante z.
				 * @param w Composante w.
				 */
				constexpr NkVec4T(T x, T y, T z, T w) noexcept : x(x), y(y), z(z), w(w) {
				}

				/** @brief Construit depuis un vecteur 3D et w. @param xyz x, y, z. @param w w. */
				constexpr NkVec4T(const NkVec3T<T> &xyz, T w) noexcept : x(xyz.x), y(xyz.y), z(xyz.z), w(w) {
				}

				/** @brief Construit depuis x et un vecteur 3D. @param x x. @param yzw y, z, w. */
				constexpr NkVec4T(T x, const NkVec3T<T> &yzw) noexcept : x(x), y(yzw.x), z(yzw.y), w(yzw.z) {
				}

				/** @brief Copie les quatre premières valeurs d'un tableau. @param pointer Au moins 4 éléments. */
				constexpr explicit NkVec4T(const T *pointer) noexcept
					: x(pointer[0]), y(pointer[1]), z(pointer[2]), w(pointer[3]) {
				}

				/** @brief Constructeur de copie (généré par le compilateur). */
				NkVec4T(const NkVec4T &) noexcept = default;
				/**
				 * @brief Affectation par copie (comportement par défaut).
				 */
				NkVec4T &operator=(const NkVec4T &) noexcept = default;

				/**
				 * @brief Constructeur de conversion explicite depuis un objet dont les composantes sont de type `U`.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 */
				template <typename U>
				constexpr explicit NkVec4T(const NkVec4T<U> &other) noexcept
					: x(static_cast<T>(other.x)), y(static_cast<T>(other.y)), z(static_cast<T>(other.z)),
					  w(static_cast<T>(other.w)) {
				}

				/**
				 * @brief Affectation avec conversion depuis un objet d'un autre type de composante.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				template <typename U> NkVec4T &operator=(const NkVec4T<U> &other) {
					x = static_cast<T>(other.x);
					y = static_cast<T>(other.y);
					z = static_cast<T>(other.z);
					w = static_cast<T>(other.w);
					return *this;
				}

				// -----------------------------------------------------------------
				// Accesseurs
				// -----------------------------------------------------------------
				operator T *() noexcept {
					return data;
				}

				operator const T *() const noexcept {
					return data;
				}

				/**
				 * @brief Conversion implicite vers un vecteur 4D dont les composantes sont de type `U`.
				 * @return Vecteur NkVec4T<U> construit avec les composantes (x, y, z, w) de ce vecteur
				 */
				template <typename U> operator NkVec4T<U>() noexcept {
					return NkVec4T<U>(x, y, z, w);
				}

				/**
				 * @brief Conversion implicite (lecture seule) vers un vecteur 4D dont les composantes sont de type `U`.
				 * @return Vecteur converti, composante par composante
				 */
				template <typename U> operator const NkVec4T<U>() const noexcept {
					return NkVec4T<U>(x, y, z, w);
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : accès à la composante d'indice `index`, sans contrôle de borne
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index < 4 ? index : 3];
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : accès à la composante d'indice `index`, sans contrôle de borne
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index < 4 ? index : 3];
				}

				// -----------------------------------------------------------------
				// Arithmétique
				// -----------------------------------------------------------------
				/**
				 * @brief Opposé : chaque composante change de signe ; rend un nouvel objet.
				 * @return Le vecteur obtenu : chaque composante change de signe
				 */
				NK_FORCE_INLINE NkVec4T operator-() const noexcept {
					return {-x, -y, -z, -w};
				}

				/**
				 * @brief Somme composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Le vecteur obtenu : somme composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec4T operator+(const NkVec4T &other) const noexcept {
					return {x + other.x, y + other.y, z + other.z, w + other.w};
				}

				/**
				 * @brief Différence composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Le vecteur obtenu : différence composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec4T operator-(const NkVec4T &other) const noexcept {
					return {x - other.x, y - other.y, z - other.z, w - other.w};
				}

				/**
				 * @brief Produit composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Le vecteur obtenu : produit composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec4T operator*(const NkVec4T &other) const noexcept {
					return {x * other.x, y * other.y, z * other.z, w * other.w};
				}

				/**
				 * @brief Quotient composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Le vecteur obtenu : quotient composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec4T operator/(const NkVec4T &other) const noexcept {
					return {x / other.x, y / other.y, z / other.z, w / other.w};
				}

				/**
				 * @brief Multiplie chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : multiplie chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec4T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar, z * scalar, w * scalar};
				}

				/**
				 * @brief Divise chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : divise chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec4T operator/(T scalar) const noexcept {
					T inverse = T(1) / scalar;
					return {x * inverse, y * inverse, z * inverse, w * inverse};
				}

				/**
				 * @brief Ajoute `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator+=(const NkVec4T &other) noexcept {
					x += other.x;
					y += other.y;
					z += other.z;
					w += other.w;
					return *this;
				}

				/**
				 * @brief Retranche `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator-=(const NkVec4T &other) noexcept {
					x -= other.x;
					y -= other.y;
					z -= other.z;
					w -= other.w;
					return *this;
				}

				/**
				 * @brief Multiplie en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator*=(const NkVec4T &other) noexcept {
					x *= other.x;
					y *= other.y;
					z *= other.z;
					w *= other.w;
					return *this;
				}

				/**
				 * @brief Divise en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator/=(const NkVec4T &other) noexcept {
					x /= other.x;
					y /= other.y;
					z /= other.z;
					w /= other.w;
					return *this;
				}

				/**
				 * @brief Multiplie chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator*=(T scalar) noexcept {
					x *= scalar;
					y *= scalar;
					z *= scalar;
					w *= scalar;
					return *this;
				}

				/**
				 * @brief Divise chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec4T &operator/=(T scalar) noexcept {
					T inverse = T(1) / scalar;
					x *= inverse;
					y *= inverse;
					z *= inverse;
					w *= inverse;
					return *this;
				}

				/**
				 * @brief Produit du scalaire par chaque composante (opérande scalaire à gauche).
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : produit du scalaire par chaque composante (opérande scalaire à gauche)
				 */
				friend NK_FORCE_INLINE NkVec4T operator*(T scalar, const NkVec4T &vector) noexcept {
					return vector * scalar;
				}

				// -----------------------------------------------------------------
				// Comparaison
				// -----------------------------------------------------------------
				/**
				 * @brief Égalité : à `NkVectorEpsilon` près sur chaque composante pour les types flottants, exacte pour
				 * les entiers.
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition décrite par le résumé est satisfaite, faux sinon
				 */
				friend NK_FORCE_INLINE bool operator==(const NkVec4T &left, const NkVec4T &right) noexcept {
					if constexpr (traits::NkIsFloatingPoint_v<T>) {
						return NkFabs(left.x - right.x) <= T(NkVectorEpsilon) &&
							   NkFabs(left.y - right.y) <= T(NkVectorEpsilon) &&
							   NkFabs(left.z - right.z) <= T(NkVectorEpsilon) &&
							   NkFabs(left.w - right.w) <= T(NkVectorEpsilon);
					} else {
						return (left.x == right.x) && (left.y == right.y) && (left.z == right.z) && (left.w == right.w);
					}
				}

				/**
				 * @brief Inégalité : négation de `operator==`.
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : négation de `operator==`
				 */
				friend NK_FORCE_INLINE bool operator!=(const NkVec4T &left, const NkVec4T &right) noexcept {
					return !(left == right);
				}

				// -----------------------------------------------------------------
				// Produit scalaire et longueur
				// -----------------------------------------------------------------
				/**
				 * @brief Produit scalaire avec `other` : mesure de l'alignement des deux vecteurs.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return La valeur calculée : produit scalaire avec `other`
				 */
				NK_FORCE_INLINE T Dot(const NkVec4T &other) const noexcept {
					return x * other.x + y * other.y + z * other.z + w * other.w;
				}

				/**
				 * @brief Carré de la longueur (évite la racine carrée).
				 * @return La valeur calculée : carré de la longueur (évite la racine carrée)
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y + z * z + w * w;
				}

				/**
				 * @brief Longueur euclidienne ; rend 0 si le carré de la longueur est sous le seuil `NkVectorEpsilon`.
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
				 * @brief Normalise en place ; sans effet si la longueur est sous le seuil (vecteur quasi nul).
				 */
				void Normalize() noexcept {
					T lengthSquared = LenSq();
					if (NkVecIsTooShort(lengthSquared)) {
						return;
					}
					T inverseLength = T(1) / NkVecSqrt(lengthSquared);
					x *= inverseLength;
					y *= inverseLength;
					z *= inverseLength;
					w *= inverseLength;
				}

				/**
				 * @brief Copie normalisée ; une copie inchangée si le vecteur est quasi nul.
				 * @return Copie de ce vecteur ramenée à la longueur 1
				 */
				NK_FORCE_INLINE NkVec4T Normalized() const noexcept {
					NkVec4T copy(*this);
					copy.Normalize();
					return copy;
				}

				// -----------------------------------------------------------------
				// Constantes
				// -----------------------------------------------------------------
				/**
				 * @brief Vecteur nul : toutes les composantes valent 0.
				 * @return Le vecteur obtenu : vecteur nul
				 */
				static constexpr NkVec4T Zero() noexcept {
					return {T(0), T(0), T(0), T(0)};
				}

				// -----------------------------------------------------------------
				// E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Représente l'objet sous forme de texte lisible (journaux, débogage).
				 * @return La chaîne obtenue, par l'opération : représente l'objet sous forme de texte lisible
				 * (journaux, débogage)
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1}, {2}, {3})", x, y, z, w);
				}

				/**
				 * @brief Représente l'objet sous forme de texte lisible.
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return La chaîne obtenue, par l'opération : représente l'objet sous forme de texte lisible
				 */
				friend NkString ToString(const NkVec4T &vector) {
					return vector.ToString();
				}

				// -----------------------------------------------------------------
				// Swizzles 3D depuis 4D (getters)
				// -----------------------------------------------------------------
				/**
				 * @brief Composantes (x, y, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, y, z), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xyz() const {
					return NkVec3T<T>(x, y, z);
				}

				/**
				 * @brief Composantes (x, z, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, z, y), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xzy() const {
					return NkVec3T<T>(x, z, y);
				}

				/**
				 * @brief Composantes (x, y, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, y, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xyw() const {
					return NkVec3T<T>(x, y, w);
				}

				/**
				 * @brief Composantes (x, w, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, w, y), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xwy() const {
					return NkVec3T<T>(x, w, y);
				}

				/**
				 * @brief Composantes (x, z, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, z, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xzw() const {
					return NkVec3T<T>(x, z, w);
				}

				/**
				 * @brief Composantes (x, w, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (x, w, z), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> xwz() const {
					return NkVec3T<T>(x, w, z);
				}

				/**
				 * @brief Swizzles 3D depuis 4D (setters avec NkVec3T)
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xyz(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, y, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void xyz(float32 newX, float32 newY, float32 newZ) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (x, z, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xzy(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.z;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, z, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void xzy(float32 newX, float32 newZ, float32 newY) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, y, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xyw(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, y, w), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void xyw(float32 newX, float32 newY, float32 newW) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (x, w, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xwy(const NkVec3T<T> &vector) {
					x = vector.x;
					w = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, w, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newW Nouvelle valeur de la composante W
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void xwy(float32 newX, float32 newW, float32 newY) {
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, z, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xzw(const NkVec3T<T> &vector) {
					x = vector.x;
					z = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, z, w), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void xzw(float32 newX, float32 newZ, float32 newW) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (x, w, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xwz(const NkVec3T<T> &vector) {
					x = vector.x;
					w = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, w, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newW Nouvelle valeur de la composante W
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void xwz(float32 newX, float32 newW, float32 newZ) {
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Swizzles commençant par y
				 * @return Le vecteur obtenu : swizzles commençant par y
				 */
				NK_FORCE_INLINE NkVec3T<T> yxz() const {
					return NkVec3T<T>(y, x, z);
				}

				/**
				 * @brief Composantes (y, z, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (y, z, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> yzx() const {
					return NkVec3T<T>(y, z, x);
				}

				/**
				 * @brief Composantes (y, x, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (y, x, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> yxw() const {
					return NkVec3T<T>(y, x, w);
				}

				/**
				 * @brief Composantes (y, w, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (y, w, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> ywx() const {
					return NkVec3T<T>(y, w, x);
				}

				/**
				 * @brief Composantes (y, z, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (y, z, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> yzw() const {
					return NkVec3T<T>(y, z, w);
				}

				/**
				 * @brief Composantes (y, w, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (y, w, z), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> ywz() const {
					return NkVec3T<T>(y, w, z);
				}

				/**
				 * @brief Affecte les composantes (y, x, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yxz(const NkVec3T<T> &vector) {
					y = vector.x;
					x = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, x, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newX Nouvelle valeur de la composante X
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void yxz(float32 newY, float32 newX, float32 newZ) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, z, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yzx(const NkVec3T<T> &vector) {
					y = vector.x;
					z = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, z, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void yzx(float32 newY, float32 newZ, float32 newX) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (y, x, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yxw(const NkVec3T<T> &vector) {
					y = vector.x;
					x = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, x, w), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newX Nouvelle valeur de la composante X
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void yxw(float32 newY, float32 newX, float32 newW) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (y, w, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void ywx(const NkVec3T<T> &vector) {
					y = vector.x;
					w = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, w, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newW Nouvelle valeur de la composante W
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void ywx(float32 newY, float32 newW, float32 newX) {
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (y, z, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yzw(const NkVec3T<T> &vector) {
					y = vector.x;
					z = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, z, w), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void yzw(float32 newY, float32 newZ, float32 newW) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (y, w, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void ywz(const NkVec3T<T> &vector) {
					y = vector.x;
					w = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, w, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newW Nouvelle valeur de la composante W
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void ywz(float32 newY, float32 newW, float32 newZ) {
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Swizzles commençant par z
				 * @return Le vecteur obtenu : swizzles commençant par z
				 */
				NK_FORCE_INLINE NkVec3T<T> zxy() const {
					return NkVec3T<T>(z, x, y);
				}

				/**
				 * @brief Composantes (z, y, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (z, y, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> zyx() const {
					return NkVec3T<T>(z, y, x);
				}

				/**
				 * @brief Composantes (z, x, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (z, x, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> zxw() const {
					return NkVec3T<T>(z, x, w);
				}

				/**
				 * @brief Composantes (z, w, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (z, w, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> zwx() const {
					return NkVec3T<T>(z, w, x);
				}

				/**
				 * @brief Composantes (z, y, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (z, y, w), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> zyw() const {
					return NkVec3T<T>(z, y, w);
				}

				/**
				 * @brief Composantes (z, w, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (z, w, y), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> zwy() const {
					return NkVec3T<T>(z, w, y);
				}

				/**
				 * @brief Affecte les composantes (z, x, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zxy(const NkVec3T<T> &vector) {
					z = vector.x;
					x = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, x, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newX Nouvelle valeur de la composante X
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void zxy(float32 newZ, float32 newX, float32 newY) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (z, y, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zyx(const NkVec3T<T> &vector) {
					z = vector.x;
					y = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, y, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void zyx(float32 newZ, float32 newY, float32 newX) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, x, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zxw(const NkVec3T<T> &vector) {
					z = vector.x;
					x = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, x, w), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newX Nouvelle valeur de la composante X
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void zxw(float32 newZ, float32 newX, float32 newW) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (z, w, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zwx(const NkVec3T<T> &vector) {
					z = vector.x;
					w = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, w, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newW Nouvelle valeur de la composante W
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void zwx(float32 newZ, float32 newW, float32 newX) {
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, y, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zyw(const NkVec3T<T> &vector) {
					z = vector.x;
					y = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, y, w), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newW Nouvelle valeur de la composante W
				 */
				NK_FORCE_INLINE void zyw(float32 newZ, float32 newY, float32 newW) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (z, w, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zwy(const NkVec3T<T> &vector) {
					z = vector.x;
					w = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, w, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newW Nouvelle valeur de la composante W
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void zwy(float32 newZ, float32 newW, float32 newY) {
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Swizzles commençant par w
				 * @return Le vecteur obtenu : swizzles commençant par w
				 */
				NK_FORCE_INLINE NkVec3T<T> wxy() const {
					return NkVec3T<T>(w, x, y);
				}

				/**
				 * @brief Composantes (w, y, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (w, y, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> wyx() const {
					return NkVec3T<T>(w, y, x);
				}

				/**
				 * @brief Composantes (w, x, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (w, x, z), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> wxz() const {
					return NkVec3T<T>(w, x, z);
				}

				/**
				 * @brief Composantes (w, z, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (w, z, x), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> wzx() const {
					return NkVec3T<T>(w, z, x);
				}

				/**
				 * @brief Composantes (w, y, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (w, y, z), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> wyz() const {
					return NkVec3T<T>(w, y, z);
				}

				/**
				 * @brief Composantes (w, z, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Le vecteur obtenu : composantes (w, z, y), dans cet ordre, réunies dans un vecteur 3D
				 */
				NK_FORCE_INLINE NkVec3T<T> wzy() const {
					return NkVec3T<T>(w, z, y);
				}

				/**
				 * @brief Affecte les composantes (w, x, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wxy(const NkVec3T<T> &vector) {
					w = vector.x;
					x = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, x, y), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newX Nouvelle valeur de la composante X
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void wxy(float32 newW, float32 newX, float32 newY) {
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (w, y, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wyx(const NkVec3T<T> &vector) {
					w = vector.x;
					y = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, y, x), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void wyx(float32 newW, float32 newY, float32 newX) {
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (w, x, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wxz(const NkVec3T<T> &vector) {
					w = vector.x;
					x = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, x, z), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newX Nouvelle valeur de la composante X
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void wxz(float32 newW, float32 newX, float32 newZ) {
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (w, z, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wzx(const NkVec3T<T> &vector) {
					w = vector.x;
					z = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, z, x), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void wzx(float32 newW, float32 newZ, float32 newX) {
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (w, y, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wyz(const NkVec3T<T> &vector) {
					w = vector.x;
					y = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, y, z), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void wyz(float32 newW, float32 newY, float32 newZ) {
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (w, z, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void wzy(const NkVec3T<T> &vector) {
					w = vector.x;
					z = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, z, y), dans cet ordre, depuis les valeurs données.
				 * @param newW Nouvelle valeur de la composante W
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void wzy(float32 newW, float32 newZ, float32 newY) {
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

		}; // struct NkVec4T

	} // namespace math

} // namespace nkentseu

#endif // __NKENTSEU_NKMATH_NKVEC4_H__
