/**
 * @file NkVec3.h
 * @brief Le vecteur 3D générique NkVec3T<T>.
 *        Morceau de NkVec.h : inclure NkVec.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKMATH_NKVEC3_H__
#define __NKENTSEU_NKMATH_NKVEC3_H__

#include "NKMath/NkVec2.h"

namespace nkentseu {

	namespace math {

		// =================================================================
		// Structure : NkVec3T<T>
		// =================================================================
		// Vecteur 3D générique : pilier de la géométrie 3D.
		// Inclut : produit vectoriel, SLerp 3D, Project/Reject/Reflect.
		// Algorithmes de référence : Shoemake 1985 pour SLerp stable.
		// =================================================================
		/**
		 * @brief Vecteur 3D sur `T`, accessible par (x, y, z), (r, g, b), (u, v, w), (pitch, yaw, roll) ou comme
		 * tableau.
		 */
		template <typename T> struct NkVec3T {
				// -----------------------------------------------------------------
				// Union de membres : accès sémantique multiple
				// -----------------------------------------------------------------
				/**
				 * @brief Accès aux mêmes composantes par plusieurs noms ou par tableau.
				 */
				union {
						/**
						 * @brief Coordonnées cartésiennes (x, y, z).
						 */
						struct {
								T x, y, z; ///< Coordonnées cartésiennes.
						}; // Coordonnées cartésiennes

						/**
						 * @brief Composantes de couleur (r, g, b).
						 */
						struct {
								T r, g, b; ///< Rouge, vert, bleu.
						}; // Composantes couleur RGB

						/**
						 * @brief Coordonnées paramétriques (u, v, w).
						 */
						struct {
								T u, v, w; ///< Coordonnées paramétriques.
						}; // Coordonnées paramétriques

						/**
						 * @brief Angles d'Euler (pitch, yaw, roll) : attention à l'ordre des axes.
						 */
						struct {
								T pitch, yaw, roll; ///< Tangage, lacet, roulis.
						}; // Angles d'Euler (attention ordre)

						T data[3]; ///< Accès par tableau.
				};

				// -----------------------------------------------------------------
				// Section : Constructeurs
				// -----------------------------------------------------------------
				/** @brief Constructeur par défaut : le vecteur nul. */
				constexpr NkVec3T() noexcept : x(T(0)), y(T(0)), z(T(0)) {
				}

				/** @brief Les trois composantes valent `scalar`. @param scalar Valeur. */
				constexpr explicit NkVec3T(T scalar) noexcept : x(scalar), y(scalar), z(scalar) {
				}

				/**
				 * @brief Construit depuis les trois composantes.
				 * @param x Composante x.
				 * @param y Composante y.
				 * @param z Composante z.
				 */
				constexpr NkVec3T(T x, T y, T z) noexcept : x(x), y(y), z(z) {
				}

				/** @brief Construit (x, y, z) depuis un vecteur 2D et z. @param xy x et y. @param z z. */
				constexpr NkVec3T(const NkVec2T<T> &xy, T z) noexcept : x(xy.x), y(xy.y), z(z) {
				}

				/** @brief Construit (x, y, z) depuis x et un vecteur 2D. @param x x. @param yz y et z. */
				constexpr NkVec3T(T x, const NkVec2T<T> &yz) noexcept : x(x), y(yz.x), z(yz.y) {
				}

				/** @brief Copie les trois premières valeurs d'un tableau. @param pointer Au moins 3 éléments. */
				constexpr explicit NkVec3T(const T *pointer) noexcept : x(pointer[0]), y(pointer[1]), z(pointer[2]) {
				}

				/** @brief Constructeur de copie (généré par le compilateur). */
				NkVec3T(const NkVec3T &) noexcept = default;
				/**
				 * @brief Affectation par copie (comportement par défaut).
				 */
				NkVec3T &operator=(const NkVec3T &) noexcept = default;

				/**
				 * @brief Constructeur de conversion explicite depuis un objet dont les composantes sont de type `U`.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 */
				template <typename U>
				constexpr explicit NkVec3T(const NkVec3T<U> &other) noexcept
					: x(static_cast<T>(other.x)), y(static_cast<T>(other.y)), z(static_cast<T>(other.z)) {
				}

				/**
				 * @brief Affectation avec conversion depuis un objet d'un autre type de composante.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				template <typename U> NkVec3T &operator=(const NkVec3T<U> &other) {
					x = static_cast<T>(other.x);
					y = static_cast<T>(other.y);
					z = static_cast<T>(other.z);
					return *this;
				}

				// -----------------------------------------------------------------
				// Section : Conversions et accesseurs
				// -----------------------------------------------------------------
				operator T *() noexcept {
					return data;
				}

				operator const T *() const noexcept {
					return data;
				}

				/**
				 * @brief Conversion implicite vers un vecteur 3D dont les composantes sont de type `U`.
				 * @return Vecteur NkVec3T<U> construit avec les composantes (x, y, z) de ce vecteur
				 */
				template <typename U> operator NkVec3T<U>() noexcept {
					return NkVec3T<U>(x, y, z);
				}

				/**
				 * @brief Conversion implicite (lecture seule) vers un vecteur 3D dont les composantes sont de type `U`.
				 * @return Vecteur converti, composante par composante
				 */
				template <typename U> operator const NkVec3T<U>() const noexcept {
					return NkVec3T<U>(x, y, z);
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : accès à la composante d'indice `index`, sans contrôle de borne
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index < 3 ? index : 2];
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Indice de l'élément visé (à partir de 0)
				 * @return La valeur calculée : accès à la composante d'indice `index`, sans contrôle de borne
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index < 3 ? index : 2];
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs arithmétiques
				// -----------------------------------------------------------------
				/**
				 * @brief Opposé : chaque composante change de signe ; rend un nouvel objet.
				 * @return Le vecteur obtenu : chaque composante change de signe
				 */
				NK_FORCE_INLINE NkVec3T operator-() const noexcept {
					return {-x, -y, -z};
				}

				/**
				 * @brief Somme composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Le vecteur obtenu : somme composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec3T operator+(const NkVec3T &other) const noexcept {
					return {x + other.x, y + other.y, z + other.z};
				}

				/**
				 * @brief Différence composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Le vecteur obtenu : différence composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec3T operator-(const NkVec3T &other) const noexcept {
					return {x - other.x, y - other.y, z - other.z};
				}

				/**
				 * @brief Produit composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Le vecteur obtenu : produit composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec3T operator*(const NkVec3T &other) const noexcept {
					return {x * other.x, y * other.y, z * other.z};
				}

				/**
				 * @brief Quotient composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Le vecteur obtenu : quotient composante par composante avec `other`
				 */
				NK_FORCE_INLINE NkVec3T operator/(const NkVec3T &other) const noexcept {
					return {x / other.x, y / other.y, z / other.z};
				}

				/**
				 * @brief Ajoute `scalar` à chaque composante ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : ajoute `scalar` à chaque composante
				 */
				NK_FORCE_INLINE NkVec3T operator+(T scalar) const noexcept {
					return {x + scalar, y + scalar, z + scalar};
				}

				/**
				 * @brief Retranche `scalar` de chaque composante ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : retranche `scalar` de chaque composante
				 */
				NK_FORCE_INLINE NkVec3T operator-(T scalar) const noexcept {
					return {x - scalar, y - scalar, z - scalar};
				}

				/**
				 * @brief Multiplie chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : multiplie chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec3T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar, z * scalar};
				}

				/**
				 * @brief Divise chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Le vecteur obtenu, par l'opération : divise chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec3T operator/(T scalar) const noexcept {
					T inverse = T(1) / scalar;
					return {x * inverse, y * inverse, z * inverse};
				}

				/**
				 * @brief Ajoute `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator+=(const NkVec3T &other) noexcept {
					x += other.x;
					y += other.y;
					z += other.z;
					return *this;
				}

				/**
				 * @brief Retranche `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator-=(const NkVec3T &other) noexcept {
					x -= other.x;
					y -= other.y;
					z -= other.z;
					return *this;
				}

				/**
				 * @brief Multiplie en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator*=(const NkVec3T &other) noexcept {
					x *= other.x;
					y *= other.y;
					z *= other.z;
					return *this;
				}

				/**
				 * @brief Divise en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator/=(const NkVec3T &other) noexcept {
					x /= other.x;
					y /= other.y;
					z /= other.z;
					return *this;
				}

				/**
				 * @brief Ajoute `scalar` à chaque composante, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator+=(T scalar) noexcept {
					x += scalar;
					y += scalar;
					z += scalar;
					return *this;
				}

				/**
				 * @brief Retranche `scalar` de chaque composante, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator-=(T scalar) noexcept {
					x -= scalar;
					y -= scalar;
					z -= scalar;
					return *this;
				}

				/**
				 * @brief Multiplie chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator*=(T scalar) noexcept {
					x *= scalar;
					y *= scalar;
					z *= scalar;
					return *this;
				}

				/**
				 * @brief Divise chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Scalaire appliqué à chaque composante
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator/=(T scalar) noexcept {
					T inverse = T(1) / scalar;
					x *= inverse;
					y *= inverse;
					z *= inverse;
					return *this;
				}

				/**
				 * @brief Somme du scalaire et de chaque composante (opérande scalaire à gauche).
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : somme du scalaire et de chaque composante (opérande scalaire à gauche)
				 */
				friend NK_FORCE_INLINE NkVec3T operator+(T scalar, const NkVec3T &vector) noexcept {
					return vector + scalar;
				}

				/**
				 * @brief Différence entre le scalaire et chaque composante (opérande scalaire à gauche).
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : différence entre le scalaire et chaque composante (opérande scalaire à
				 * gauche)
				 */
				friend NK_FORCE_INLINE NkVec3T operator-(T scalar, const NkVec3T &vector) noexcept {
					return {scalar - vector.x, scalar - vector.y, scalar - vector.z};
				}

				/**
				 * @brief Produit du scalaire par chaque composante (opérande scalaire à gauche).
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : produit du scalaire par chaque composante (opérande scalaire à gauche)
				 */
				friend NK_FORCE_INLINE NkVec3T operator*(T scalar, const NkVec3T &vector) noexcept {
					return vector * scalar;
				}

				/**
				 * @brief Quotient du scalaire par chaque composante (opérande scalaire à gauche).
				 * @param scalar Scalaire appliqué à chaque composante
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return Le vecteur obtenu : quotient du scalaire par chaque composante (opérande scalaire à gauche)
				 */
				friend NK_FORCE_INLINE NkVec3T operator/(T scalar, const NkVec3T &vector) noexcept {
					return {scalar / vector.x, scalar / vector.y, scalar / vector.z};
				}

				// -----------------------------------------------------------------
				// Section : Incrémentation / Décrémentation
				// -----------------------------------------------------------------
				/**
				 * @brief Incrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator++() noexcept {
					++x;
					++y;
					++z;
					return *this;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié
				 */
				NK_FORCE_INLINE NkVec3T &operator--() noexcept {
					--x;
					--y;
					--z;
					return *this;
				}

				/**
				 * @brief Incrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Le vecteur obtenu, par l'opération : incrémente chaque composante de 1 (suffixe)
				 */
				NK_FORCE_INLINE NkVec3T operator++(int) noexcept {
					NkVec3T temporary(*this);
					++(*this);
					return temporary;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Le vecteur obtenu, par l'opération : décrémente chaque composante de 1 (suffixe)
				 */
				NK_FORCE_INLINE NkVec3T operator--(int) noexcept {
					NkVec3T temporary(*this);
					--(*this);
					return temporary;
				}

				// -----------------------------------------------------------------
				// Section : Comparaison
				// -----------------------------------------------------------------
				/**
				 * @brief Égalité : à `NkVectorEpsilon` près sur chaque composante pour les types flottants, exacte pour
				 * les entiers.
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition décrite par le résumé est satisfaite, faux sinon
				 */
				friend NK_FORCE_INLINE bool operator==(const NkVec3T &left, const NkVec3T &right) noexcept {
					if constexpr (traits::NkIsFloatingPoint_v<T>) {
						return NkFabs(left.x - right.x) <= T(NkVectorEpsilon) &&
							   NkFabs(left.y - right.y) <= T(NkVectorEpsilon) &&
							   NkFabs(left.z - right.z) <= T(NkVectorEpsilon);
					} else {
						return (left.x == right.x) && (left.y == right.y) && (left.z == right.z);
					}
				}

				/**
				 * @brief Inégalité : négation de `operator==`.
				 * @param left Opérande de gauche
				 * @param right Opérande de droite
				 * @return Vrai si la condition suivante est satisfaite, faux sinon : négation de `operator==`
				 */
				friend NK_FORCE_INLINE bool operator!=(const NkVec3T &left, const NkVec3T &right) noexcept {
					return !(left == right);
				}

				// -----------------------------------------------------------------
				// Section : Produit scalaire, longueur et produit vectoriel
				// -----------------------------------------------------------------
				/**
				 * @brief Produit scalaire avec `other` : mesure de l'alignement des deux vecteurs.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return La valeur calculée : produit scalaire avec `other`
				 */
				NK_FORCE_INLINE T Dot(const NkVec3T &other) const noexcept {
					return x * other.x + y * other.y + z * other.z;
				}

				/**
				 * @brief Carré de la longueur (évite la racine carrée).
				 * @return La valeur calculée : carré de la longueur (évite la racine carrée)
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y + z * z;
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
				 * @brief Distance euclidienne jusqu'à `other`.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return La valeur calculée : distance euclidienne jusqu'à `other`
				 */
				NK_FORCE_INLINE T Distance(const NkVec3T &other) const noexcept {
					return (*this - other).Len();
				}

				/**
				 * @brief Produit vectoriel : retourne un vecteur perpendiculaire à a et b
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Le vecteur obtenu : produit vectoriel
				 */
				NK_FORCE_INLINE NkVec3T Cross(const NkVec3T &other) const noexcept {
					return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
				}

				// -----------------------------------------------------------------
				// Section : Normalisation
				// -----------------------------------------------------------------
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
				}

				/**
				 * @brief Copie normalisée ; une copie inchangée si le vecteur est quasi nul.
				 * @return Copie de ce vecteur ramenée à la longueur 1
				 */
				NK_FORCE_INLINE NkVec3T Normalized() const noexcept {
					NkVec3T copy(*this);
					copy.Normalize();
					return copy;
				}

				/**
				 * @brief Vrai si le vecteur est unitaire, à la tolérance `2 * NkEpsilon` près sur le carré de la
				 * longueur.
				 * @return Vrai si la condition décrite par le résumé est satisfaite, faux sinon
				 */
				NK_FORCE_INLINE bool IsUnit() const noexcept {
					return NkFabs(static_cast<float32>(LenSq()) - 1.0f) < 2.0f * static_cast<float32>(NkEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Géométrie 3D
				// -----------------------------------------------------------------
				/**
				 * @brief Projection orthogonale sur `onto` ; rend le vecteur nul si `onto` est quasi nul.
				 * @param onto Vecteur sur lequel on projette
				 * @return Le vecteur obtenu : projection orthogonale sur `onto`
				 */
				NK_FORCE_INLINE NkVec3T Project(const NkVec3T &onto) const noexcept {
					T denominator = onto.LenSq();
					if (denominator < T(NkVectorEpsilon)) {
						return {};
					}
					T factor = Dot(onto) / denominator;
					return onto * factor;
				}

				/**
				 * @brief Composante orthogonale à `onto` : ce vecteur moins sa projection sur `onto`.
				 * @param onto Vecteur sur lequel on projette
				 * @return Le vecteur obtenu : composante orthogonale à `onto`
				 */
				NK_FORCE_INLINE NkVec3T Reject(const NkVec3T &onto) const noexcept {
					return *this - Project(onto);
				}

				/**
				 * @brief Réflexion par rapport à la normale `normal` (supposée unitaire).
				 * @param normal Normale de la surface
				 * @return Le vecteur obtenu : réflexion par rapport à la normale `normal` (supposée unitaire)
				 */
				NK_FORCE_INLINE NkVec3T Reflect(const NkVec3T &normal) const noexcept {
					return *this - normal * (T(2) * Dot(normal));
				}

				// -----------------------------------------------------------------
				// Section : Interpolation 3D
				// -----------------------------------------------------------------
				/**
				 * @brief Interpolation linéaire vers `to` ; `t` = 0 rend ce vecteur, `t` = 1 rend `to` (non borné).
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : interpolation linéaire vers `to`
				 */
				NK_FORCE_INLINE NkVec3T Lerp(const NkVec3T &to, float32 t) const noexcept {
					return *this + (to - *this) * static_cast<T>(t);
				}

				/**
				 * @brief Interpolation linéaire vers `to` suivie d'une normalisation.
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : interpolation linéaire vers `to` suivie d'une normalisation
				 */
				NK_FORCE_INLINE NkVec3T NLerp(const NkVec3T &to, float32 t) const noexcept {
					return Lerp(to, t).Normalized();
				}

				/**
				 * @brief SLerp 3D : interpolation sphérique stable (Shoemake 1985)
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Le vecteur obtenu : SLerp 3D
				 */
				NkVec3T SLerp(const NkVec3T &to, float32 t) const noexcept {
					if (t < 0.01f) {
						return Lerp(to, t);
					}
					NkVec3T fromNormalized = Normalized();
					NkVec3T toNormalized = NkVec3T(to).Normalized();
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

				// -----------------------------------------------------------------
				// Section : Colinéarité
				// -----------------------------------------------------------------
				/**
				 * @brief Vrai si le produit vectoriel avec `other` est quasi nul (même direction, sens indifférent).
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Vrai si le produit vectoriel avec `other` est quasi nul (même direction, sens indifférent),
				 * faux sinon
				 */
				NK_FORCE_INLINE bool Collinear(const NkVec3T &other) const noexcept {
					return Cross(other).LenSq() < T(NkVectorEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Constantes directionnelles
				// -----------------------------------------------------------------
				/**
				 * @brief Vecteur nul : toutes les composantes valent 0.
				 * @return Le vecteur obtenu : vecteur nul
				 */
				static constexpr NkVec3T Zero() noexcept {
					return {};
				}

				/**
				 * @brief Vecteur constant (1, 1, 1).
				 * @return Le vecteur obtenu : vecteur constant (1, 1, 1)
				 */
				static constexpr NkVec3T One() noexcept {
					return {T(1), T(1), T(1)};
				}

				/**
				 * @brief Vecteur constant (0, 1, 0) : haut (+Y).
				 * @return Le vecteur obtenu : vecteur constant (0, 1, 0)
				 */
				static constexpr NkVec3T Up() noexcept {
					return {T(0), T(1), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, -1, 0) : bas (-Y).
				 * @return Le vecteur obtenu : vecteur constant (0, -1, 0)
				 */
				static constexpr NkVec3T Down() noexcept {
					return {T(0), T(-1), T(0)};
				}

				/**
				 * @brief Vecteur constant (-1, 0, 0) : gauche (-X).
				 * @return Le vecteur obtenu : vecteur constant (-1, 0, 0)
				 */
				static constexpr NkVec3T Left() noexcept {
					return {T(-1), T(0), T(0)};
				}

				/**
				 * @brief Vecteur constant (1, 0, 0) : droite (+X).
				 * @return Le vecteur obtenu : vecteur constant (1, 0, 0)
				 */
				static constexpr NkVec3T Right() noexcept {
					return {T(1), T(0), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, 0, 1) : avant (+Z).
				 * @return Le vecteur obtenu : vecteur constant (0, 0, 1)
				 */
				static constexpr NkVec3T Forward() noexcept {
					return {T(0), T(0), T(1)};
				}

				/**
				 * @brief Vecteur constant (0, 0, -1) : arrière (-Z).
				 * @return Le vecteur obtenu : vecteur constant (0, 0, -1)
				 */
				static constexpr NkVec3T Backward() noexcept {
					return {T(0), T(0), T(-1)};
				}

				// -----------------------------------------------------------------
				// Section : E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Représente l'objet sous forme de texte lisible (journaux, débogage).
				 * @return La chaîne obtenue, par l'opération : représente l'objet sous forme de texte lisible
				 * (journaux, débogage)
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1}, {2})", x, y, z);
				}

				/**
				 * @brief Représente l'objet sous forme de texte lisible.
				 * @param vector Vecteur sur lequel porte l'opération
				 * @return La chaîne obtenue, par l'opération : représente l'objet sous forme de texte lisible
				 */
				friend NkString ToString(const NkVec3T &vector) {
					return vector.ToString();
				}

				// -----------------------------------------------------------------
				// Section : Swizzle getters (lecture)
				// -----------------------------------------------------------------
				/**
				 * @brief Composantes (x, y), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (x, y), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> xy() const {
					return NkVec2T<T>(x, y);
				}

				/**
				 * @brief Composantes (x, z), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (x, z), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> xz() const {
					return NkVec2T<T>(x, z);
				}

				/**
				 * @brief Composantes (y, z), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (y, z), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> yz() const {
					return NkVec2T<T>(y, z);
				}

				/**
				 * @brief Composantes (y, x), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (y, x), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> yx() const {
					return NkVec2T<T>(y, x);
				}

				/**
				 * @brief Composantes (z, x), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (z, x), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> zx() const {
					return NkVec2T<T>(z, x);
				}

				/**
				 * @brief Composantes (z, y), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Le vecteur obtenu : composantes (z, y), dans cet ordre, réunies dans un vecteur 2D
				 */
				NK_FORCE_INLINE NkVec2T<T> zy() const {
					return NkVec2T<T>(z, y);
				}

				// -----------------------------------------------------------------
				// Section : Swizzle setters (écriture)
				// -----------------------------------------------------------------
				/**
				 * @brief Affecte les composantes (x, y), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xy(const NkVec2T<T> &vector) {
					x = vector.x;
					y = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void xy(float32 newX, float32 newY) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, z), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void xz(const NkVec2T<T> &vector) {
					x = vector.x;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Nouvelle valeur de la composante X
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void xz(float32 newX, float32 newZ) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, z), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yz(const NkVec2T<T> &vector) {
					y = vector.x;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (y, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newZ Nouvelle valeur de la composante Z
				 */
				NK_FORCE_INLINE void yz(float32 newY, float32 newZ) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, x), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void yx(const NkVec2T<T> &vector) {
					y = vector.x;
					x = vector.y;
				}

				/**
				 * @brief Affecte les composantes (y, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Nouvelle valeur de la composante Y
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void yx(float32 newY, float32 newX) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, x), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zx(const NkVec2T<T> &vector) {
					z = vector.x;
					x = vector.y;
				}

				/**
				 * @brief Affecte les composantes (z, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newX Nouvelle valeur de la composante X
				 */
				NK_FORCE_INLINE void zx(float32 newZ, float32 newX) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, y), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur sur lequel porte l'opération
				 */
				NK_FORCE_INLINE void zy(const NkVec2T<T> &vector) {
					z = vector.x;
					y = vector.y;
				}

				/**
				 * @brief Affecte les composantes (z, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Nouvelle valeur de la composante Z
				 * @param newY Nouvelle valeur de la composante Y
				 */
				NK_FORCE_INLINE void zy(float32 newZ, float32 newY) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

		}; // struct NkVec3T

	} // namespace math

} // namespace nkentseu

#endif // __NKENTSEU_NKMATH_NKVEC3_H__
