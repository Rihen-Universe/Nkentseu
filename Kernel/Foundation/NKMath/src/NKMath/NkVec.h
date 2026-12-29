// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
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
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkVec.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Vecteurs génériques 2D, 3D et 4D (NkVec2T, NkVec3T, NkVec4T) et leurs alias.
 * @ingroup NKMath
 */

#pragma once

#ifndef __NKENTSEU_VECTOR_H__
#define __NKENTSEU_VECTOR_H__

// =====================================================================
// Inclusions des dépendances
// =====================================================================
#include "NKMath/NkVec4.h" // NkVec4T, et par lui NkVec3T, NkVec2T et les dépendances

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
	 * @param vector Vecteur sur lequel porte l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return La chaîne obtenue, par l'opération : formate l'objet en texte lisible, avec les propriétés de format
	 * `props` (voir NkFormat)
	 */
	template <typename T>
	inline NkString NkToString(const math::NkVec2T<T> &vector, const NkFormatProps &properties = {}) {
		return properties.ApplyWidth(NkStringView(vector.ToString()), false);
	}

	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param vector Vecteur sur lequel porte l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return La chaîne obtenue, par l'opération : formate l'objet en texte lisible, avec les propriétés de format
	 * `props` (voir NkFormat)
	 */
	template <typename T>
	inline NkString NkToString(const math::NkVec3T<T> &vector, const NkFormatProps &properties = {}) {
		return properties.ApplyWidth(NkStringView(vector.ToString()), false);
	}

	/**
	 * @brief Formate l'objet en texte lisible, avec les propriétés de format `props` (voir NkFormat).
	 * @param vector Vecteur sur lequel porte l'opération
	 * @param properties Options de formatage du texte produit (type de format, largeur)
	 * @return La chaîne obtenue, par l'opération : formate l'objet en texte lisible, avec les propriétés de format
	 * `props` (voir NkFormat)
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