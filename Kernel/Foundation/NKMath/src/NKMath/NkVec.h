//
// NkVec.h
// =============================================================================
// Description :
//   Définition des structures de vecteurs génériques NkVec2T, NkVec3T, NkVec4T
//   pour les calculs géométriques 2D, 3D et 4D.
//
// Types disponibles (suffixes de type) :
//   f = float32, d = float64, i = int32, u = uint32
//   Exemple : NkVector3f = NkVec3T<float32>
//
// Alias courts :
//   NkVec2f, NkVec3f, NkVec4f (et variantes d/i/u)
//
// Notes d'implémentation :
//   - Toutes les méthodes sont inline car ce sont des templates
//   - Les algorithmes géométriques (SLerp, Cross, Reflect...) sont implémentés
//     uniquement pour NkVec3T car ils ont un sens physique en 3D
//   - NkVec2T expose les équivalents 2D lorsque cela a du sens
//
// Auteur   : Rihen
// Copyright: (c) 2024 Rihen. Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_VECTOR_H__
#define __NKENTSEU_VECTOR_H__

// =====================================================================
// Inclusions des dépendances
// =====================================================================
#include "NKMath/NkLegacySystem.h"		  // Types fondamentaux : float32, int32, etc.
#include "NKMath/NkFunctions.h"			  // Fonctions mathématiques : NkSqrt, NkClamp, etc.
#include "NKMath/NkAngle.h"				  // Type NkAngle pour les conversions angulaires
#include "NKContainers/String/NkFormat.h" // Système de formatage de chaînes
#include "NKCore/NkTraits.h"			  // Traits de métaprogrammation : NkIsFloatingPoint_v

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
	// Sous-namespace mathématique : types et opérations géométriques
	// =================================================================
	namespace math {

		// =================================================================
		// Déclarations anticipées pour les conversions croisées
		// =================================================================
		// -------------------------------------------------------------------------
		// (08/10/2026) LA LONGUEUR DANS LE TYPE DU VECTEUR, ET LE SEUIL DE NORMALISATION.
		//
		// CORRIGE (A1) : un vecteur `double` passait sa longueur par `NkSqrt(float32)` -- sept
		// chiffres. `NkVecSqrt` calcule dans le type du vecteur. (Tremblay, « Mathematics
		// for Game Developers », ch. 19 ; ETUDE_LIVRES/SYNTHESE.md ; banc tests/test_robustesse.cpp.)
		//
		// CONNU, PROUVE, ET PAS ENCORE CORRIGE (A2) : le seuil ci-dessous est ABSOLU, 1e-12 sur
		// le CARRE de la longueur, soit 1e-6. En dessous, Normalize() ne fait rien et Len() rend
		// 0, SANS RIEN DIRE : la normale d'un triangle d'aretes de 0,5 mm (un produit vectoriel
		// de 2,5e-7) sort non unitaire. Le banc qui le montre a ete ecrit et il rougit.
		// Pourquoi le seuil reste : le descendre (essaye a 1e-30) DEPLACE LE TISSU. Mesure le
		// 08/10 sur NKPhysics_Tests : 86 lignes de mesures changent dans les blocs de tissu et
		// de vetements, et un septieme temoin de vetement bascule a son seuil (jupe : etirement
		// 1,01 % pour 1 %) ; avec l'ancien seuil, la suite est identique a la reference. Du code
		// s'appuie donc, sans le dire, sur « un vecteur de moins de 1e-6 ne se normalise pas »
		// (une direction tiree de deux points confondus). CONDITION DE RETRAIT : que ces
		// appelants portent LEUR seuil (celui de leur probleme) avant de normaliser ; alors ce
		// seuil-ci devient le plus petit carre dont l'inverse de la racine est fini (1e-30 en
		// float32, 1e-280 en float64), et le cas A2 rentre dans tests/test_robustesse.cpp.
		// -------------------------------------------------------------------------
		/**
		 * @brief Racine carrée du carré d'une longueur, en float64.
		 * @param squared Carré de la longueur
		 * @return Racine carrée du carré d'une longueur, en float64 (type float64)
		 */
		NK_FORCE_INLINE float64 NkVecSqrt(float64 squared) noexcept {
			return NkSqrt(squared);
		}
		/**
		 * @brief Racine carrée du carré d'une longueur, calculée en float32 puis ramenée à `T`.
		 * @param squared Carré de la longueur
		 * @return Racine carrée du carré d'une longueur, calculée en float32 puis ramenée à `T` (type T)
		 */
		template <typename T> NK_FORCE_INLINE T NkVecSqrt(T squared) noexcept {
			return static_cast<T>(NkSqrt(static_cast<float32>(squared)));
		}
		/**
		 * @brief Vrai si le carré d'une longueur est sous le seuil `NkVectorEpsilon` : le vecteur est trop court pour
		 * être normalisé.
		 * @param squared Carré de la longueur
		 * @return Vrai si le carré d'une longueur est sous le seuil `NkVectorEpsilon`, faux sinon
		 */
		template <typename T> NK_FORCE_INLINE bool NkVecIsTooShort(T squared) noexcept {
			return squared < T(NkVectorEpsilon); // le seuil d'avant, tel quel (cf. A2 ci-dessus)
		}

		template <typename T> struct NkVec2T;
		template <typename T> struct NkVec3T;
		template <typename T> struct NkVec4T;

		// =================================================================
		// Structure : NkVec2T<T>
		// =================================================================
		// Vecteur 2D générique pour coordonnées, UV, tailles, couleurs.
		// Opérations disponibles : arithmétique, produit scalaire,
		// normalisation, interpolation, réflexions 2D.
		// Note : Pas de produit vectoriel 3D (résultat scalaire via Collinear).
		// =================================================================
		/// Vecteur 2D sur `T`, accessible par (x, y), (u, v), (width, height), (r, g) ou comme tableau.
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
								T x, y;
						}; // Coordonnées cartésiennes

						/**
						 * @brief Coordonnées de texture (u, v).
						 */
						struct {
								T u, v;
						}; // Coordonnées de texture

						/**
						 * @brief Dimensions rectangulaires (width, height).
						 */
						struct {
								T width, height;
						}; // Dimensions rectangulaires

						/**
						 * @brief Composantes de couleur (r, g).
						 */
						struct {
								T r, g;
						}; // Composantes couleur (RG)

						T data[2]; // Accès tableau brut
				};

				// -----------------------------------------------------------------
				// Section : Constructeurs
				// -----------------------------------------------------------------
				// Constructeur par défaut : initialise à (0, 0)
				constexpr NkVec2T() noexcept : x(T(0)), y(T(0)) {
				}

				// Constructeur scalaire : remplit les deux composantes avec la même valeur
				constexpr explicit NkVec2T(T scalar) noexcept : x(scalar), y(scalar) {
				}

				// Constructeur paramétré : initialise avec des valeurs explicites
				constexpr NkVec2T(T x, T y) noexcept : x(x), y(y) {
				}

				// Constructeur depuis tableau : copie les deux premières valeurs
				constexpr explicit NkVec2T(const T *pointer) noexcept : x(pointer[0]), y(pointer[1]) {
				}

				// Constructeur de copie : généré par défaut (optimisation compilateur)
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
				 * @return Opérateur d'affectation cross-type (type NkVec2T &)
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
				 * @return Conversion vers vecteur de type différent constant (type operator)
				 */
				template <typename U> operator const NkVec2T<U>() const noexcept {
					return NkVec2T<U>(x, y);
				}

				/**
				 * @brief Opérateur d'indexation mutable avec masquage de borne (0 ou 1)
				 * @param index Entier
				 * @return Opérateur d'indexation mutable avec masquage de borne (type T &)
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index & 1];
				}

				/**
				 * @brief Opérateur d'indexation constant avec masquage de borne (0 ou 1)
				 * @param index Entier
				 * @return Opérateur d'indexation constant avec masquage de borne (type T &)
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index & 1];
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs arithmétiques unaires et binaires
				// -----------------------------------------------------------------
				/**
				 * @brief Négation unaire : retourne le vecteur opposé
				 * @return Négation unaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator-() const noexcept {
					return {-x, -y};
				}

				/**
				 * @brief Addition composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Addition composante par composante (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator+(const NkVec2T &other) const noexcept {
					return {x + other.x, y + other.y};
				}

				/**
				 * @brief Soustraction composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Soustraction composante par composante (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator-(const NkVec2T &other) const noexcept {
					return {x - other.x, y - other.y};
				}

				/**
				 * @brief Multiplication composante par composante (produit de Hadamard)
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Multiplication composante par composante (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator*(const NkVec2T &other) const noexcept {
					return {x * other.x, y * other.y};
				}

				/**
				 * @brief Division composante par composante
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Division composante par composante (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator/(const NkVec2T &other) const noexcept {
					return {x / other.x, y / other.y};
				}

				/**
				 * @brief Multiplication par scalaire
				 * @param scalar Valeur réelle
				 * @return Multiplication par scalaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar};
				}

				/**
				 * @brief Division par scalaire (optimisée par inversion multiplicative)
				 * @param scalar Valeur réelle
				 * @return Division par scalaire (type NkVec2T)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator+=(const NkVec2T &other) noexcept {
					x += other.x;
					y += other.y;
					return *this;
				}

				/**
				 * @brief Retranche `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator-=(const NkVec2T &other) noexcept {
					x -= other.x;
					y -= other.y;
					return *this;
				}

				/**
				 * @brief Multiplie en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator*=(const NkVec2T &other) noexcept {
					x *= other.x;
					y *= other.y;
					return *this;
				}

				/**
				 * @brief Divise en place par `other`, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 2D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator/=(const NkVec2T &other) noexcept {
					x /= other.x;
					y /= other.y;
					return *this;
				}

				/**
				 * @brief Multiplie chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator*=(T scalar) noexcept {
					x *= scalar;
					y *= scalar;
					return *this;
				}

				/**
				 * @brief Divise chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator/=(T scalar) noexcept {
					T inverse = T(1) / scalar;
					x *= inverse;
					y *= inverse;
					return *this;
				}

				/**
				 * @brief Multiplication scalaire commutative (fonction amie)
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Multiplication scalaire commutative (type NkVec2T)
				 */
				friend NK_FORCE_INLINE NkVec2T operator*(T scalar, const NkVec2T &vector) noexcept {
					return vector * scalar;
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs d'incrémentation/décrémentation
				// -----------------------------------------------------------------
				/**
				 * @brief Incrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator++() noexcept {
					++x;
					++y;
					return *this;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié (type NkVec2T &)
				 */
				NK_FORCE_INLINE NkVec2T &operator--() noexcept {
					--x;
					--y;
					return *this;
				}

				/**
				 * @brief Incrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Résultat de type NkVec2T : incrémente chaque composante de 1
				 */
				NK_FORCE_INLINE NkVec2T operator++(int) noexcept {
					NkVec2T temporary(*this);
					++(*this);
					return temporary;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Résultat de type NkVec2T : décrémente chaque composante de 1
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
				 * @param left Vecteur 2D
				 * @param right Vecteur 2D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @param left Vecteur 2D
				 * @param right Vecteur 2D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @return Produit scalaire (type T)
				 */
				NK_FORCE_INLINE T Dot(const NkVec2T &other) const noexcept {
					return x * other.x + y * other.y;
				}

				/**
				 * @brief Carré de la longueur : évite un sqrt coûteux pour les comparaisons
				 * @return Carré de la longueur (type T)
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y;
				}

				/**
				 * @brief Longueur euclidienne : racine carrée de LenSq avec garde epsilon
				 * @return Longueur euclidienne (type T)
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
				 * @return Distance euclidienne vers un autre vecteur (type T)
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
				 * @return Normalisation immuable (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Normalized() const noexcept {
					NkVec2T copy(*this);
					copy.Normalize();
					return copy;
				}

				/**
				 * @brief Test d'unité : vérifie si la longueur est proche de 1
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
				 */
				NK_FORCE_INLINE bool IsUnit() const noexcept {
					return NkFabs(static_cast<float32>(LenSq()) - 1.0f) < 2.0f * static_cast<float32>(NkEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Opérations géométriques 2D
				// -----------------------------------------------------------------
				/**
				 * @brief Normale perpendiculaire (rotation 90° anti-horaire)
				 * @return Normale perpendiculaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Normal() const noexcept {
					return {-y, x};
				}

				/**
				 * @brief Rotation de 90° anti-horaire (alias de Normal)
				 * @return Rotation de 90° anti-horaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Rotate90() const noexcept {
					return {-y, x};
				}

				/**
				 * @brief Rotation de 180° (inversion complète)
				 * @return Rotation de 180° (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Rotate180() const noexcept {
					return {-x, -y};
				}

				/**
				 * @brief Rotation de 270° anti-horaire (ou 90° horaire)
				 * @return Rotation de 270° anti-horaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Rotate270() const noexcept {
					return {y, -x};
				}

				/**
				 * @brief Projection orthogonale de ce vecteur sur 'onto'
				 * @param onto Vecteur sur lequel on projette
				 * @return Projection orthogonale de ce vecteur sur 'onto' (type NkVec2T)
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
				 * @return Rejet (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Reject(const NkVec2T &onto) const noexcept {
					return *this - Project(onto);
				}

				/**
				 * @brief Réflexion par rapport à une normale unitaire 'n'
				 * @param normal Normale de la surface
				 * @return Réflexion par rapport à une normale unitaire 'n' (type NkVec2T)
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
				 * @return Interpolation linéaire (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T Lerp(const NkVec2T &to, float32 t) const noexcept {
					return *this + (to - *this) * static_cast<T>(t);
				}

				/**
				 * @brief Lerp puis normalisation : utile pour interpoler des directions
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Lerp puis normalisation (type NkVec2T)
				 */
				NK_FORCE_INLINE NkVec2T NLerp(const NkVec2T &to, float32 t) const noexcept {
					return Lerp(to, t).Normalized();
				}

				/**
				 * @brief Spherical Linear Interpolation (SLerp) sur le cercle unitaire
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Spherical Linear Interpolation (type NkVec2T)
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
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
				 */
				NK_FORCE_INLINE bool Collinear(const NkVec2T &other) const noexcept {
					return NkFabs(static_cast<float32>(x * other.y - y * other.x)) < static_cast<float32>(NkEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Constantes statiques prédéfinies
				// -----------------------------------------------------------------
				/**
				 * @brief Vecteur nul : toutes les composantes valent 0.
				 * @return Vecteur nul (type NkVec2T)
				 */
				static constexpr NkVec2T Zero() noexcept {
					return {};
				}

				/**
				 * @brief Vecteur constant (1, 1).
				 * @return Vecteur constant (type NkVec2T)
				 */
				static constexpr NkVec2T One() noexcept {
					return {T(1), T(1)};
				}

				/**
				 * @brief Vecteur constant (1, 0).
				 * @return Vecteur constant (type NkVec2T)
				 */
				static constexpr NkVec2T UnitX() noexcept {
					return {T(1), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, 1).
				 * @return Vecteur constant (type NkVec2T)
				 */
				static constexpr NkVec2T UnitY() noexcept {
					return {T(0), T(1)};
				}

				// -----------------------------------------------------------------
				// Section : Sérialisation et E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Conversion en chaîne de caractères lisible
				 * @return Conversion en chaîne de caractères lisible (type NkString)
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1})", x, y);
				}

				/**
				 * @brief Surcharge globale de ToString pour appel fonctionnel
				 * @param vector Vecteur concerné par l'opération
				 * @return Surcharge globale de ToString pour appel fonctionnel (type NkString)
				 */
				friend NkString ToString(const NkVec2T &vector) {
					return vector.ToString();
				}

		}; // struct NkVec2T

		// =================================================================
		// Structure : NkVec3T<T>
		// =================================================================
		// Vecteur 3D générique : pilier de la géométrie 3D.
		// Inclut : produit vectoriel, SLerp 3D, Project/Reject/Reflect.
		// Algorithmes de référence : Shoemake 1985 pour SLerp stable.
		// =================================================================
		/// Vecteur 3D sur `T`, accessible par (x, y, z), (r, g, b), (u, v, w), (pitch, yaw, roll) ou comme tableau.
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
								T x, y, z;
						}; // Coordonnées cartésiennes

						/**
						 * @brief Composantes de couleur (r, g, b).
						 */
						struct {
								T r, g, b;
						}; // Composantes couleur RGB

						/**
						 * @brief Coordonnées paramétriques (u, v, w).
						 */
						struct {
								T u, v, w;
						}; // Coordonnées paramétriques

						/**
						 * @brief Angles d'Euler (pitch, yaw, roll) : attention à l'ordre des axes.
						 */
						struct {
								T pitch, yaw, roll;
						}; // Angles d'Euler (attention ordre)

						T data[3]; // Accès tableau brut
				};

				// -----------------------------------------------------------------
				// Section : Constructeurs
				// -----------------------------------------------------------------
				constexpr NkVec3T() noexcept : x(T(0)), y(T(0)), z(T(0)) {
				}

				constexpr explicit NkVec3T(T scalar) noexcept : x(scalar), y(scalar), z(scalar) {
				}

				constexpr NkVec3T(T x, T y, T z) noexcept : x(x), y(y), z(z) {
				}

				constexpr NkVec3T(const NkVec2T<T> &xy, T z) noexcept : x(xy.x), y(xy.y), z(z) {
				}

				constexpr NkVec3T(T x, const NkVec2T<T> &yz) noexcept : x(x), y(yz.x), z(yz.y) {
				}

				constexpr explicit NkVec3T(const T *pointer) noexcept : x(pointer[0]), y(pointer[1]), z(pointer[2]) {
				}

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
				 * @return Affectation avec conversion depuis un objet d'un autre type de composante (type NkVec3T &)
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
				 * @return Conversion implicite (type operator)
				 */
				template <typename U> operator const NkVec3T<U>() const noexcept {
					return NkVec3T<U>(x, y, z);
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Entier
				 * @return Accès à la composante d'indice `index`, sans contrôle de borne (type T &)
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index < 3 ? index : 2];
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Entier
				 * @return Accès à la composante d'indice `index`, sans contrôle de borne (type T &)
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index < 3 ? index : 2];
				}

				// -----------------------------------------------------------------
				// Section : Opérateurs arithmétiques
				// -----------------------------------------------------------------
				/**
				 * @brief Opposé : chaque composante change de signe ; rend un nouvel objet.
				 * @return Opposé (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T operator-() const noexcept {
					return {-x, -y, -z};
				}

				/**
				 * @brief Somme composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Somme composante par composante avec `other` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T operator+(const NkVec3T &other) const noexcept {
					return {x + other.x, y + other.y, z + other.z};
				}

				/**
				 * @brief Différence composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Différence composante par composante avec `other` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T operator-(const NkVec3T &other) const noexcept {
					return {x - other.x, y - other.y, z - other.z};
				}

				/**
				 * @brief Produit composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Produit composante par composante avec `other` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T operator*(const NkVec3T &other) const noexcept {
					return {x * other.x, y * other.y, z * other.z};
				}

				/**
				 * @brief Quotient composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Quotient composante par composante avec `other` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T operator/(const NkVec3T &other) const noexcept {
					return {x / other.x, y / other.y, z / other.z};
				}

				/**
				 * @brief Ajoute `scalar` à chaque composante ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec3T : ajoute `scalar` à chaque composante
				 */
				NK_FORCE_INLINE NkVec3T operator+(T scalar) const noexcept {
					return {x + scalar, y + scalar, z + scalar};
				}

				/**
				 * @brief Retranche `scalar` de chaque composante ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec3T : retranche `scalar` de chaque composante
				 */
				NK_FORCE_INLINE NkVec3T operator-(T scalar) const noexcept {
					return {x - scalar, y - scalar, z - scalar};
				}

				/**
				 * @brief Multiplie chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec3T : multiplie chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec3T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar, z * scalar};
				}

				/**
				 * @brief Divise chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec3T : divise chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec3T operator/(T scalar) const noexcept {
					T inverse = T(1) / scalar;
					return {x * inverse, y * inverse, z * inverse};
				}

				/**
				 * @brief Ajoute `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator/=(const NkVec3T &other) noexcept {
					x /= other.x;
					y /= other.y;
					z /= other.z;
					return *this;
				}

				/**
				 * @brief Ajoute `scalar` à chaque composante, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator+=(T scalar) noexcept {
					x += scalar;
					y += scalar;
					z += scalar;
					return *this;
				}

				/**
				 * @brief Retranche `scalar` de chaque composante, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator-=(T scalar) noexcept {
					x -= scalar;
					y -= scalar;
					z -= scalar;
					return *this;
				}

				/**
				 * @brief Multiplie chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator*=(T scalar) noexcept {
					x *= scalar;
					y *= scalar;
					z *= scalar;
					return *this;
				}

				/**
				 * @brief Divise chaque composante par `scalar`, en place ; rend l'objet modifié.
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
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
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Somme du scalaire et de chaque composante (type NkVec3T)
				 */
				friend NK_FORCE_INLINE NkVec3T operator+(T scalar, const NkVec3T &vector) noexcept {
					return vector + scalar;
				}

				/**
				 * @brief Différence entre le scalaire et chaque composante (opérande scalaire à gauche).
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Différence entre le scalaire et chaque composante (type NkVec3T)
				 */
				friend NK_FORCE_INLINE NkVec3T operator-(T scalar, const NkVec3T &vector) noexcept {
					return {scalar - vector.x, scalar - vector.y, scalar - vector.z};
				}

				/**
				 * @brief Produit du scalaire par chaque composante (opérande scalaire à gauche).
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Produit du scalaire par chaque composante (type NkVec3T)
				 */
				friend NK_FORCE_INLINE NkVec3T operator*(T scalar, const NkVec3T &vector) noexcept {
					return vector * scalar;
				}

				/**
				 * @brief Quotient du scalaire par chaque composante (opérande scalaire à gauche).
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Quotient du scalaire par chaque composante (type NkVec3T)
				 */
				friend NK_FORCE_INLINE NkVec3T operator/(T scalar, const NkVec3T &vector) noexcept {
					return {scalar / vector.x, scalar / vector.y, scalar / vector.z};
				}

				// -----------------------------------------------------------------
				// Section : Incrémentation / Décrémentation
				// -----------------------------------------------------------------
				/**
				 * @brief Incrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator++() noexcept {
					++x;
					++y;
					++z;
					return *this;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (préfixe) ; rend l'objet modifié.
				 * @return Référence vers l'objet courant, modifié (type NkVec3T &)
				 */
				NK_FORCE_INLINE NkVec3T &operator--() noexcept {
					--x;
					--y;
					--z;
					return *this;
				}

				/**
				 * @brief Incrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Résultat de type NkVec3T : incrémente chaque composante de 1
				 */
				NK_FORCE_INLINE NkVec3T operator++(int) noexcept {
					NkVec3T temporary(*this);
					++(*this);
					return temporary;
				}

				/**
				 * @brief Décrémente chaque composante de 1 (suffixe) ; rend la valeur d'avant.
				 * @return Résultat de type NkVec3T : décrémente chaque composante de 1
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
				 * @brief Égalité : à `NkVectorEpsilon` près sur chaque composante pour les types flottants, exacte pour les entiers.
				 * @param left Vecteur 3D
				 * @param right Vecteur 3D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @param left Vecteur 3D
				 * @param right Vecteur 3D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @return Produit scalaire avec `other` (type T)
				 */
				NK_FORCE_INLINE T Dot(const NkVec3T &other) const noexcept {
					return x * other.x + y * other.y + z * other.z;
				}

				/**
				 * @brief Carré de la longueur (évite la racine carrée).
				 * @return Carré de la longueur (type T)
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y + z * z;
				}

				/**
				 * @brief Longueur euclidienne ; rend 0 si le carré de la longueur est sous le seuil `NkVectorEpsilon`.
				 * @return Longueur euclidienne (type T)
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
				 * @return Distance euclidienne jusqu'à `other` (type T)
				 */
				NK_FORCE_INLINE T Distance(const NkVec3T &other) const noexcept {
					return (*this - other).Len();
				}

				/**
				 * @brief Produit vectoriel : retourne un vecteur perpendiculaire à a et b
				 * @param other Autre vecteur 3D, opérande de l'opération
				 * @return Produit vectoriel (type NkVec3T)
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
				 * @return Copie normalisée (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T Normalized() const noexcept {
					NkVec3T copy(*this);
					copy.Normalize();
					return copy;
				}

				/**
				 * @brief Vrai si le vecteur est unitaire, à la tolérance `2 * NkEpsilon` près sur le carré de la longueur.
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @return Projection orthogonale sur `onto` (type NkVec3T)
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
				 * @return Composante orthogonale à `onto` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T Reject(const NkVec3T &onto) const noexcept {
					return *this - Project(onto);
				}

				/**
				 * @brief Réflexion par rapport à la normale `normal` (supposée unitaire).
				 * @param normal Normale de la surface
				 * @return Réflexion par rapport à la normale `normal` (type NkVec3T)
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
				 * @return Interpolation linéaire vers `to` (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T Lerp(const NkVec3T &to, float32 t) const noexcept {
					return *this + (to - *this) * static_cast<T>(t);
				}

				/**
				 * @brief Interpolation linéaire vers `to` suivie d'une normalisation.
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return Interpolation linéaire vers `to` suivie d'une normalisation (type NkVec3T)
				 */
				NK_FORCE_INLINE NkVec3T NLerp(const NkVec3T &to, float32 t) const noexcept {
					return Lerp(to, t).Normalized();
				}

				/**
				 * @brief SLerp 3D : interpolation sphérique stable (Shoemake 1985)
				 * @param to Valeur d'arrivée de l'interpolation
				 * @param t Paramètre d'interpolation (0 = départ, 1 = arrivée)
				 * @return SLerp 3D (type NkVec3T)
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
				 * @return Vrai si le produit vectoriel avec `other` est quasi nul, faux sinon
				 */
				NK_FORCE_INLINE bool Collinear(const NkVec3T &other) const noexcept {
					return Cross(other).LenSq() < T(NkVectorEpsilon);
				}

				// -----------------------------------------------------------------
				// Section : Constantes directionnelles
				// -----------------------------------------------------------------
				/**
				 * @brief Vecteur nul : toutes les composantes valent 0.
				 * @return Vecteur nul (type NkVec3T)
				 */
				static constexpr NkVec3T Zero() noexcept {
					return {};
				}

				/**
				 * @brief Vecteur constant (1, 1, 1).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T One() noexcept {
					return {T(1), T(1), T(1)};
				}

				/**
				 * @brief Vecteur constant (0, 1, 0) : haut (+Y).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Up() noexcept {
					return {T(0), T(1), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, -1, 0) : bas (-Y).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Down() noexcept {
					return {T(0), T(-1), T(0)};
				}

				/**
				 * @brief Vecteur constant (-1, 0, 0) : gauche (-X).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Left() noexcept {
					return {T(-1), T(0), T(0)};
				}

				/**
				 * @brief Vecteur constant (1, 0, 0) : droite (+X).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Right() noexcept {
					return {T(1), T(0), T(0)};
				}

				/**
				 * @brief Vecteur constant (0, 0, 1) : avant (+Z).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Forward() noexcept {
					return {T(0), T(0), T(1)};
				}

				/**
				 * @brief Vecteur constant (0, 0, -1) : arrière (-Z).
				 * @return Vecteur constant (type NkVec3T)
				 */
				static constexpr NkVec3T Backward() noexcept {
					return {T(0), T(0), T(-1)};
				}

				// -----------------------------------------------------------------
				// Section : E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Représente l'objet sous forme de texte lisible (journaux, débogage).
				 * @return Résultat de type NkString : représente l'objet sous forme de texte lisible
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1}, {2})", x, y, z);
				}

				/**
				 * @brief Représente l'objet sous forme de texte lisible.
				 * @param vector Vecteur concerné par l'opération
				 * @return Résultat de type NkString : représente l'objet sous forme de texte lisible
				 */
				friend NkString ToString(const NkVec3T &vector) {
					return vector.ToString();
				}

				// -----------------------------------------------------------------
				// Section : Swizzle getters (lecture)
				// -----------------------------------------------------------------
				/**
				 * @brief Composantes (x, y), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> xy() const {
					return NkVec2T<T>(x, y);
				}

				/**
				 * @brief Composantes (x, z), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> xz() const {
					return NkVec2T<T>(x, z);
				}

				/**
				 * @brief Composantes (y, z), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> yz() const {
					return NkVec2T<T>(y, z);
				}

				/**
				 * @brief Composantes (y, x), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> yx() const {
					return NkVec2T<T>(y, x);
				}

				/**
				 * @brief Composantes (z, x), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> zx() const {
					return NkVec2T<T>(z, x);
				}

				/**
				 * @brief Composantes (z, y), dans cet ordre, réunies dans un vecteur 2D.
				 * @return Composantes (type NkVec2T<T>)
				 */
				NK_FORCE_INLINE NkVec2T<T> zy() const {
					return NkVec2T<T>(z, y);
				}

				// -----------------------------------------------------------------
				// Section : Swizzle setters (écriture)
				// -----------------------------------------------------------------
				/**
				 * @brief Affecte les composantes (x, y), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xy(const NkVec2T<T> &vector) {
					x = vector.x;
					y = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void xy(float32 newX, float32 newY) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, z), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xz(const NkVec2T<T> &vector) {
					x = vector.x;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void xz(float32 newX, float32 newZ) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, z), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yz(const NkVec2T<T> &vector) {
					y = vector.x;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (y, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void yz(float32 newY, float32 newZ) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, x), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yx(const NkVec2T<T> &vector) {
					y = vector.x;
					x = vector.y;
				}

				/**
				 * @brief Affecte les composantes (y, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void yx(float32 newY, float32 newX) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, x), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zx(const NkVec2T<T> &vector) {
					z = vector.x;
					x = vector.y;
				}

				/**
				 * @brief Affecte les composantes (z, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void zx(float32 newZ, float32 newX) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, y), dans cet ordre, depuis un vecteur 2D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zy(const NkVec2T<T> &vector) {
					z = vector.x;
					y = vector.y;
				}

				/**
				 * @brief Affecte les composantes (z, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void zy(float32 newZ, float32 newY) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

		}; // struct NkVec3T

		// =================================================================
		// Structure : NkVec4T<T>
		// =================================================================
		// Vecteur 4D générique : coordonnées homogènes, couleurs RGBA,
		// stockage interne des quaternions.
		// =================================================================
		/// Vecteur 4D sur `T`, accessible par (x, y, z, w), (r, g, b, a) ou comme tableau.
		template <typename T> struct NkVec4T {
				/**
				 * @brief Accès aux mêmes composantes par plusieurs noms ou par tableau.
				 */
				union {
						/**
						 * @brief Coordonnées homogènes (x, y, z, w).
						 */
						struct {
								T x, y, z, w;
						};

						/**
						 * @brief Composantes de couleur (r, g, b, a).
						 */
						struct {
								T r, g, b, a;
						};

						T data[4];
				};

				// -----------------------------------------------------------------
				// Constructeurs
				// -----------------------------------------------------------------
				constexpr NkVec4T() noexcept : x(T(0)), y(T(0)), z(T(0)), w(T(1)) {
				}

				constexpr explicit NkVec4T(T scalar) noexcept : x(scalar), y(scalar), z(scalar), w(T(1)) {
				}

				constexpr NkVec4T(T x, T y, T z, T w) noexcept : x(x), y(y), z(z), w(w) {
				}

				constexpr NkVec4T(const NkVec3T<T> &xyz, T w) noexcept : x(xyz.x), y(xyz.y), z(xyz.z), w(w) {
				}

				constexpr NkVec4T(T x, const NkVec3T<T> &yzw) noexcept : x(x), y(yzw.x), z(yzw.y), w(yzw.z) {
				}

				constexpr explicit NkVec4T(const T *pointer) noexcept
					: x(pointer[0]), y(pointer[1]), z(pointer[2]), w(pointer[3]) {
				}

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
				 * @return Affectation avec conversion depuis un objet d'un autre type de composante (type NkVec4T &)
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
				 * @return Conversion implicite (type operator)
				 */
				template <typename U> operator const NkVec4T<U>() const noexcept {
					return NkVec4T<U>(x, y, z, w);
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Entier
				 * @return Accès à la composante d'indice `index`, sans contrôle de borne (type T &)
				 */
				NK_FORCE_INLINE T &operator[](size_t index) noexcept {
					return data[index < 4 ? index : 3];
				}

				/**
				 * @brief Accès à la composante d'indice `index`, sans contrôle de borne.
				 * @param index Entier
				 * @return Accès à la composante d'indice `index`, sans contrôle de borne (type T &)
				 */
				NK_FORCE_INLINE const T &operator[](size_t index) const noexcept {
					return data[index < 4 ? index : 3];
				}

				// -----------------------------------------------------------------
				// Arithmétique
				// -----------------------------------------------------------------
				/**
				 * @brief Opposé : chaque composante change de signe ; rend un nouvel objet.
				 * @return Opposé (type NkVec4T)
				 */
				NK_FORCE_INLINE NkVec4T operator-() const noexcept {
					return {-x, -y, -z, -w};
				}

				/**
				 * @brief Somme composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Somme composante par composante avec `other` (type NkVec4T)
				 */
				NK_FORCE_INLINE NkVec4T operator+(const NkVec4T &other) const noexcept {
					return {x + other.x, y + other.y, z + other.z, w + other.w};
				}

				/**
				 * @brief Différence composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Différence composante par composante avec `other` (type NkVec4T)
				 */
				NK_FORCE_INLINE NkVec4T operator-(const NkVec4T &other) const noexcept {
					return {x - other.x, y - other.y, z - other.z, w - other.w};
				}

				/**
				 * @brief Produit composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Produit composante par composante avec `other` (type NkVec4T)
				 */
				NK_FORCE_INLINE NkVec4T operator*(const NkVec4T &other) const noexcept {
					return {x * other.x, y * other.y, z * other.z, w * other.w};
				}

				/**
				 * @brief Quotient composante par composante avec `other` ; rend un nouvel objet.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Quotient composante par composante avec `other` (type NkVec4T)
				 */
				NK_FORCE_INLINE NkVec4T operator/(const NkVec4T &other) const noexcept {
					return {x / other.x, y / other.y, z / other.z, w / other.w};
				}

				/**
				 * @brief Multiplie chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec4T : multiplie chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec4T operator*(T scalar) const noexcept {
					return {x * scalar, y * scalar, z * scalar, w * scalar};
				}

				/**
				 * @brief Divise chaque composante par `scalar` ; rend un nouvel objet.
				 * @param scalar Valeur réelle
				 * @return Résultat de type NkVec4T : divise chaque composante par `scalar`
				 */
				NK_FORCE_INLINE NkVec4T operator/(T scalar) const noexcept {
					T inverse = T(1) / scalar;
					return {x * inverse, y * inverse, z * inverse, w * inverse};
				}

				/**
				 * @brief Ajoute `other` en place, composante par composante ; rend l'objet modifié.
				 * @param other Autre vecteur 4D, opérande de l'opération
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @param scalar Valeur réelle
				 * @return Référence vers l'objet courant, modifié (type NkVec4T &)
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
				 * @param scalar Valeur réelle
				 * @param vector Vecteur concerné par l'opération
				 * @return Produit du scalaire par chaque composante (type NkVec4T)
				 */
				friend NK_FORCE_INLINE NkVec4T operator*(T scalar, const NkVec4T &vector) noexcept {
					return vector * scalar;
				}

				// -----------------------------------------------------------------
				// Comparaison
				// -----------------------------------------------------------------
				/**
				 * @brief Égalité : à `NkVectorEpsilon` près sur chaque composante pour les types flottants, exacte pour les entiers.
				 * @param left Vecteur 4D
				 * @param right Vecteur 4D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @param left Vecteur 4D
				 * @param right Vecteur 4D
				 * @return Vrai si le test décrit par le résumé est satisfait, faux sinon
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
				 * @return Produit scalaire avec `other` (type T)
				 */
				NK_FORCE_INLINE T Dot(const NkVec4T &other) const noexcept {
					return x * other.x + y * other.y + z * other.z + w * other.w;
				}

				/**
				 * @brief Carré de la longueur (évite la racine carrée).
				 * @return Carré de la longueur (type T)
				 */
				NK_FORCE_INLINE T LenSq() const noexcept {
					return x * x + y * y + z * z + w * w;
				}

				/**
				 * @brief Longueur euclidienne ; rend 0 si le carré de la longueur est sous le seuil `NkVectorEpsilon`.
				 * @return Longueur euclidienne (type T)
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
				 * @return Copie normalisée (type NkVec4T)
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
				 * @return Vecteur nul (type NkVec4T)
				 */
				static constexpr NkVec4T Zero() noexcept {
					return {T(0), T(0), T(0), T(0)};
				}

				// -----------------------------------------------------------------
				// E/S
				// -----------------------------------------------------------------
				/**
				 * @brief Représente l'objet sous forme de texte lisible (journaux, débogage).
				 * @return Résultat de type NkString : représente l'objet sous forme de texte lisible
				 */
				NkString ToString() const {
					return NkFormat("({0}, {1}, {2}, {3})", x, y, z, w);
				}

				/**
				 * @brief Représente l'objet sous forme de texte lisible.
				 * @param vector Vecteur concerné par l'opération
				 * @return Résultat de type NkString : représente l'objet sous forme de texte lisible
				 */
				friend NkString ToString(const NkVec4T &vector) {
					return vector.ToString();
				}

				// -----------------------------------------------------------------
				// Swizzles 3D depuis 4D (getters)
				// -----------------------------------------------------------------
				/**
				 * @brief Composantes (x, y, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xyz() const {
					return NkVec3T<T>(x, y, z);
				}

				/**
				 * @brief Composantes (x, z, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xzy() const {
					return NkVec3T<T>(x, z, y);
				}

				/**
				 * @brief Composantes (x, y, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xyw() const {
					return NkVec3T<T>(x, y, w);
				}

				/**
				 * @brief Composantes (x, w, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xwy() const {
					return NkVec3T<T>(x, w, y);
				}

				/**
				 * @brief Composantes (x, z, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xzw() const {
					return NkVec3T<T>(x, z, w);
				}

				/**
				 * @brief Composantes (x, w, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> xwz() const {
					return NkVec3T<T>(x, w, z);
				}

				/**
				 * @brief Swizzles 3D depuis 4D (setters avec NkVec3T)
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xyz(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, y, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newY Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void xyz(float32 newX, float32 newY, float32 newZ) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (x, z, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xzy(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.z;
					z = vector.y;
				}

				/**
				 * @brief Affecte les composantes (x, z, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void xzy(float32 newX, float32 newZ, float32 newY) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, y, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xyw(const NkVec3T<T> &vector) {
					x = vector.x;
					y = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, y, w), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newY Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void xyw(float32 newX, float32 newY, float32 newW) {
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (x, w, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xwy(const NkVec3T<T> &vector) {
					x = vector.x;
					w = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, w, y), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newW Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void xwy(float32 newX, float32 newW, float32 newY) {
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (x, z, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xzw(const NkVec3T<T> &vector) {
					x = vector.x;
					z = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, z, w), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void xzw(float32 newX, float32 newZ, float32 newW) {
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (x, w, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void xwz(const NkVec3T<T> &vector) {
					x = vector.x;
					w = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (x, w, z), dans cet ordre, depuis les valeurs données.
				 * @param newX Valeur réelle
				 * @param newW Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void xwz(float32 newX, float32 newW, float32 newZ) {
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Swizzles commençant par y
				 * @return Swizzles commençant par y (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> yxz() const {
					return NkVec3T<T>(y, x, z);
				}

				/**
				 * @brief Composantes (y, z, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> yzx() const {
					return NkVec3T<T>(y, z, x);
				}

				/**
				 * @brief Composantes (y, x, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> yxw() const {
					return NkVec3T<T>(y, x, w);
				}

				/**
				 * @brief Composantes (y, w, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> ywx() const {
					return NkVec3T<T>(y, w, x);
				}

				/**
				 * @brief Composantes (y, z, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> yzw() const {
					return NkVec3T<T>(y, z, w);
				}

				/**
				 * @brief Composantes (y, w, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> ywz() const {
					return NkVec3T<T>(y, w, z);
				}

				/**
				 * @brief Affecte les composantes (y, x, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yxz(const NkVec3T<T> &vector) {
					y = vector.x;
					x = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, x, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newX Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void yxz(float32 newY, float32 newX, float32 newZ) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (y, z, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yzx(const NkVec3T<T> &vector) {
					y = vector.x;
					z = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, z, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void yzx(float32 newY, float32 newZ, float32 newX) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (y, x, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yxw(const NkVec3T<T> &vector) {
					y = vector.x;
					x = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, x, w), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newX Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void yxw(float32 newY, float32 newX, float32 newW) {
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (y, w, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void ywx(const NkVec3T<T> &vector) {
					y = vector.x;
					w = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, w, x), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newW Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void ywx(float32 newY, float32 newW, float32 newX) {
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (y, z, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void yzw(const NkVec3T<T> &vector) {
					y = vector.x;
					z = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, z, w), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void yzw(float32 newY, float32 newZ, float32 newW) {
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (y, w, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void ywz(const NkVec3T<T> &vector) {
					y = vector.x;
					w = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (y, w, z), dans cet ordre, depuis les valeurs données.
				 * @param newY Valeur réelle
				 * @param newW Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void ywz(float32 newY, float32 newW, float32 newZ) {
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Swizzles commençant par z
				 * @return Swizzles commençant par z (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zxy() const {
					return NkVec3T<T>(z, x, y);
				}

				/**
				 * @brief Composantes (z, y, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zyx() const {
					return NkVec3T<T>(z, y, x);
				}

				/**
				 * @brief Composantes (z, x, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zxw() const {
					return NkVec3T<T>(z, x, w);
				}

				/**
				 * @brief Composantes (z, w, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zwx() const {
					return NkVec3T<T>(z, w, x);
				}

				/**
				 * @brief Composantes (z, y, w), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zyw() const {
					return NkVec3T<T>(z, y, w);
				}

				/**
				 * @brief Composantes (z, w, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> zwy() const {
					return NkVec3T<T>(z, w, y);
				}

				/**
				 * @brief Affecte les composantes (z, x, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zxy(const NkVec3T<T> &vector) {
					z = vector.x;
					x = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, x, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newX Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void zxy(float32 newZ, float32 newX, float32 newY) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (z, y, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zyx(const NkVec3T<T> &vector) {
					z = vector.x;
					y = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, y, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newY Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void zyx(float32 newZ, float32 newY, float32 newX) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, x, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zxw(const NkVec3T<T> &vector) {
					z = vector.x;
					x = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, x, w), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newX Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void zxw(float32 newZ, float32 newX, float32 newW) {
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (z, w, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zwx(const NkVec3T<T> &vector) {
					z = vector.x;
					w = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, w, x), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newW Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void zwx(float32 newZ, float32 newW, float32 newX) {
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (z, y, w), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zyw(const NkVec3T<T> &vector) {
					z = vector.x;
					y = vector.y;
					w = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, y, w), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newY Valeur réelle
				 * @param newW Valeur réelle
				 */
				NK_FORCE_INLINE void zyw(float32 newZ, float32 newY, float32 newW) {
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
					w = static_cast<T>(newW);
				}

				/**
				 * @brief Affecte les composantes (z, w, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void zwy(const NkVec3T<T> &vector) {
					z = vector.x;
					w = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (z, w, y), dans cet ordre, depuis les valeurs données.
				 * @param newZ Valeur réelle
				 * @param newW Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void zwy(float32 newZ, float32 newW, float32 newY) {
					z = static_cast<T>(newZ);
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Swizzles commençant par w
				 * @return Swizzles commençant par w (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wxy() const {
					return NkVec3T<T>(w, x, y);
				}

				/**
				 * @brief Composantes (w, y, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wyx() const {
					return NkVec3T<T>(w, y, x);
				}

				/**
				 * @brief Composantes (w, x, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wxz() const {
					return NkVec3T<T>(w, x, z);
				}

				/**
				 * @brief Composantes (w, z, x), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wzx() const {
					return NkVec3T<T>(w, z, x);
				}

				/**
				 * @brief Composantes (w, y, z), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wyz() const {
					return NkVec3T<T>(w, y, z);
				}

				/**
				 * @brief Composantes (w, z, y), dans cet ordre, réunies dans un vecteur 3D.
				 * @return Composantes (type NkVec3T<T>)
				 */
				NK_FORCE_INLINE NkVec3T<T> wzy() const {
					return NkVec3T<T>(w, z, y);
				}

				/**
				 * @brief Affecte les composantes (w, x, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wxy(const NkVec3T<T> &vector) {
					w = vector.x;
					x = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, x, y), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newX Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void wxy(float32 newW, float32 newX, float32 newY) {
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
					y = static_cast<T>(newY);
				}

				/**
				 * @brief Affecte les composantes (w, y, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wyx(const NkVec3T<T> &vector) {
					w = vector.x;
					y = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, y, x), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newY Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void wyx(float32 newW, float32 newY, float32 newX) {
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (w, x, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wxz(const NkVec3T<T> &vector) {
					w = vector.x;
					x = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, x, z), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newX Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void wxz(float32 newW, float32 newX, float32 newZ) {
					w = static_cast<T>(newW);
					x = static_cast<T>(newX);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (w, z, x), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wzx(const NkVec3T<T> &vector) {
					w = vector.x;
					z = vector.y;
					x = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, z, x), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newX Valeur réelle
				 */
				NK_FORCE_INLINE void wzx(float32 newW, float32 newZ, float32 newX) {
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
					x = static_cast<T>(newX);
				}

				/**
				 * @brief Affecte les composantes (w, y, z), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wyz(const NkVec3T<T> &vector) {
					w = vector.x;
					y = vector.y;
					z = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, y, z), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newY Valeur réelle
				 * @param newZ Valeur réelle
				 */
				NK_FORCE_INLINE void wyz(float32 newW, float32 newY, float32 newZ) {
					w = static_cast<T>(newW);
					y = static_cast<T>(newY);
					z = static_cast<T>(newZ);
				}

				/**
				 * @brief Affecte les composantes (w, z, y), dans cet ordre, depuis un vecteur 3D.
				 * @param vector Vecteur concerné par l'opération
				 */
				NK_FORCE_INLINE void wzy(const NkVec3T<T> &vector) {
					w = vector.x;
					z = vector.y;
					y = vector.z;
				}

				/**
				 * @brief Affecte les composantes (w, z, y), dans cet ordre, depuis les valeurs données.
				 * @param newW Valeur réelle
				 * @param newZ Valeur réelle
				 * @param newY Valeur réelle
				 */
				NK_FORCE_INLINE void wzy(float32 newW, float32 newZ, float32 newY) {
					w = static_cast<T>(newW);
					z = static_cast<T>(newZ);
					y = static_cast<T>(newY);
				}

		}; // struct NkVec4T

		// =================================================================
		// Aliases de types : variantes f/d/i/u
		// =================================================================
		/**
		 * @brief Alias de `NkVec2T<float32>`.
		 */
		using NkVector2f = NkVec2T<float32>;
		/**
		 * @brief Alias de `NkVec2T<float64>`.
		 */
		using NkVector2d = NkVec2T<float64>;
		/**
		 * @brief Alias de `NkVec2T<int32>`.
		 */
		using NkVector2i = NkVec2T<int32>;
		/**
		 * @brief Alias de `NkVec2T<uint32>`.
		 */
		using NkVector2u = NkVec2T<uint32>;

		/**
		 * @brief Alias de `NkVec3T<float32>`.
		 */
		using NkVector3f = NkVec3T<float32>;
		/**
		 * @brief Alias de `NkVec3T<float64>`.
		 */
		using NkVector3d = NkVec3T<float64>;
		/**
		 * @brief Alias de `NkVec3T<int32>`.
		 */
		using NkVector3i = NkVec3T<int32>;
		/**
		 * @brief Alias de `NkVec3T<uint32>`.
		 */
		using NkVector3u = NkVec3T<uint32>;

		/**
		 * @brief Alias de `NkVec4T<float32>`.
		 */
		using NkVector4f = NkVec4T<float32>;
		/**
		 * @brief Alias de `NkVec4T<float64>`.
		 */
		using NkVector4d = NkVec4T<float64>;
		/**
		 * @brief Alias de `NkVec4T<int32>`.
		 */
		using NkVector4i = NkVec4T<int32>;
		/**
		 * @brief Alias de `NkVec4T<uint32>`.
		 */
		using NkVector4u = NkVec4T<uint32>;

		/**
		 * @brief Alias courts pour usage courant
		 */
		using NkVec2f = NkVector2f;
		/**
		 * @brief Alias de `NkVector2d`.
		 */
		using NkVec2d = NkVector2d;
		/**
		 * @brief Alias de `NkVector2i`.
		 */
		using NkVec2i = NkVector2i;
		/**
		 * @brief Alias de `NkVector2u`.
		 */
		using NkVec2u = NkVector2u;

		/**
		 * @brief Alias de `NkVector3f`.
		 */
		using NkVec3f = NkVector3f;
		/**
		 * @brief Alias de `NkVector3d`.
		 */
		using NkVec3d = NkVector3d;
		/**
		 * @brief Alias de `NkVector3i`.
		 */
		using NkVec3i = NkVector3i;
		/**
		 * @brief Alias de `NkVector3u`.
		 */
		using NkVec3u = NkVector3u;

		/**
		 * @brief Alias de `NkVector4f`.
		 */
		using NkVec4f = NkVector4f;
		/**
		 * @brief Alias de `NkVector4d`.
		 */
		using NkVec4d = NkVector4d;
		/**
		 * @brief Alias de `NkVector4i`.
		 */
		using NkVec4i = NkVector4i;
		/**
		 * @brief Alias de `NkVector4u`.
		 */
		using NkVec4u = NkVector4u;

		/**
		 * @brief Alias legacy pour compatibilité
		 */
		using NkVector2 = NkVector2f;
		/**
		 * @brief Alias de `NkVector3f`.
		 */
		using NkVector3 = NkVector3f;
		/**
		 * @brief Alias de `NkVector4f`.
		 */
		using NkVector4 = NkVector4f;
		/**
		 * @brief Alias de `NkVector2f`.
		 */
		using NkVec2 = NkVector2f;
		/**
		 * @brief Alias de `NkVector3f`.
		 */
		using NkVec3 = NkVector3f;
		/**
		 * @brief Alias de `NkVector4f`.
		 */
		using NkVec4 = NkVector4f;

	} // namespace math

	// =====================================================================
	// Spécialisations de NkToString pour intégration au système de formatage
	// =====================================================================
	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param vector Vecteur concerné par l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return Résultat de type NkString : formate l'objet en texte lisible, avec les propriétés de format `props`
	 */
	template <typename T>
	inline NkString NkToString(const math::NkVec2T<T> &vector, const NkFormatProps &properties = {}) {
		return properties.ApplyWidth(NkStringView(vector.ToString()), false);
	}

	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param vector Vecteur concerné par l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return Résultat de type NkString : formate l'objet en texte lisible, avec les propriétés de format `props`
	 */
	template <typename T>
	inline NkString NkToString(const math::NkVec3T<T> &vector, const NkFormatProps &properties = {}) {
		return properties.ApplyWidth(NkStringView(vector.ToString()), false);
	}

	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param vector Vecteur concerné par l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return Résultat de type NkString : formate l'objet en texte lisible, avec les propriétés de format `props`
	 */
	template <typename T>
	inline NkString NkToString(const math::NkVec4T<T> &vector, const NkFormatProps &properties = {}) {
		return properties.ApplyWidth(NkStringView(vector.ToString()), false);
	}

} // namespace nkentseu

#endif // __NKENTSEU_VECTOR_H__

// =============================================================================
// EXEMPLES D'UTILISATION (documentation - ne pas compiler)
// =============================================================================
/*
	// ---------------------------------------------------------------------
	// Exemple 1 : Création de vecteurs avec différents types
	// ---------------------------------------------------------------------
	#include "NKMath/NkVec.h"
	using namespace nkentseu::math;

	// Vecteur 3D float (le plus courant)
	NkVec3f position(1.0f, 2.5f, -3.0f);

	// Vecteur 2D int pour des coordonnées de grille
	NkVec2i gridCell(10, 20);

	// Vecteur 4D pour couleur RGBA normalisée
	NkVec4f color(1.0f, 0.5f, 0.0f, 1.0f);  // Orange opaque

	// ---------------------------------------------------------------------
	// Exemple 2 : Opérations arithmétiques de base
	// ---------------------------------------------------------------------
	NkVec3f velocity(1.0f, 0.0f, 0.0f);
	NkVec3f acceleration(0.0f, -9.81f, 0.0f);

	// Addition : nouvelle vitesse après une frame
	NkVec3f newVelocity = velocity + acceleration * 0.016f;  // dt = 16ms

	// Multiplication composante par composante (masking)
	NkVec3f masked = position * NkVec3f(1.0f, 0.0f, 1.0f);  // Zero l'axe Y

	// ---------------------------------------------------------------------
	// Exemple 3 : Produit scalaire et vectoriel
	// ---------------------------------------------------------------------
	NkVec3f forward(0.0f, 0.0f, 1.0f);
	NkVec3f targetDir(1.0f, 0.0f, 1.0f);
	targetDir.Normalize();

	// Angle entre deux directions via dot product
	float32 cosAngle = forward.Dot(targetDir);
	float32 angleRad = NkAcos(cosAngle);

	// Produit vectoriel pour obtenir une normale de surface
	NkVec3f edgeA(1.0f, 0.0f, 0.0f);
	NkVec3f edgeB(0.0f, 1.0f, 0.0f);
	NkVec3f surfaceNormal = edgeA.Cross(edgeB);  // Résulte en (0, 0, 1)

	// ---------------------------------------------------------------------
	// Exemple 4 : Interpolation de mouvements
	// ---------------------------------------------------------------------
	NkVec3f startPos(0.0f, 0.0f, 0.0f);
	NkVec3f endPos(10.0f, 5.0f, 0.0f);

	// Lerp linéaire simple
	NkVec3f midPoint = startPos.Lerp(endPos, 0.5f);  // (5, 2.5, 0)

	// SLerp pour interpolation sur sphère (directions unitaires)
	NkVec3f dirA = NkVec3f::Forward();
	NkVec3f dirB = NkVec3f::Up();
	NkVec3f interpolatedDir = dirA.SLerp(dirB, 0.25f);  // 25% du chemin arc

	// ---------------------------------------------------------------------
	// Exemple 5 : Projections et réflexions (physique simple)
	// ---------------------------------------------------------------------
	NkVec3f velocity(3.0f, -4.0f, 0.0f);
	NkVec3f floorNormal(0.0f, 1.0f, 0.0f);  // Sol horizontal

	// Rebond : réflexion par rapport à la normale du sol
	NkVec3f bouncedVelocity = velocity.Reflect(floorNormal);
	// Résultat : (3, 4, 0) - la composante Y s'inverse

	// Projection d'une force sur une direction
	NkVec3f force(10.0f, 10.0f, 0.0f);
	NkVec3f movementDir(1.0f, 0.0f, 0.0f);
	NkVec3f effectiveForce = force.Project(movementDir);  // (10, 0, 0)

	// ---------------------------------------------------------------------
	// Exemple 6 : Swizzling pour manipulation flexible
	// ---------------------------------------------------------------------
	NkVec3f position(1.0f, 2.0f, 3.0f);

	// Extraction de composantes 2D
	NkVec2f horizontal = position.xy();  // (1, 2)
	NkVec2f vertical = position.yz();    // (2, 3)

	// Réassignation via swizzle setter
	position.xy(NkVec2f(10.0f, 20.0f));  // position devient (10, 20, 3)
	position.zx(5.0f, 15.0f);            // position devient (15, 20, 5)

	// ---------------------------------------------------------------------
	// Exemple 7 : Intégration dans une boucle de jeu
	// ---------------------------------------------------------------------
	void UpdatePlayerMovement(
		NkVec3f& position,
		NkVec3f& velocity,
		const NkVec3f& inputDirection,
		float32 deltaTime
	) {
		constexpr float32 moveSpeed = 5.0f;
		constexpr float32 friction = 0.9f;

		// Application de l'entrée utilisateur
		velocity += inputDirection * moveSpeed * deltaTime;

		// Application de la friction
		velocity *= friction;

		// Mise à jour de la position
		position += velocity * deltaTime;

		// Clamp de la position dans les limites du monde
		position.x = NkClamp(position.x, -100.0f, 100.0f);
		position.z = NkClamp(position.z, -100.0f, 100.0f);
	}

	// ---------------------------------------------------------------------
	// Bonnes pratiques
	// ---------------------------------------------------------------------
	// ✓ Utiliser Normalized() pour les directions avant Dot/Cross
	// ✓ Préférer LenSq() à Len() pour les comparaisons de distance (plus rapide)
	// ✓ Utiliser les alias courts (NkVec3f) pour la lisibilité du code
	// ✓ Profiter des swizzles pour éviter les constructions temporaires
	// ✗ Éviter les divisions par zéro : vérifier LenSq() avant Normalize()
	// ✗ Ne pas comparer directement des vecteurs flottants avec == sans epsilon
*/