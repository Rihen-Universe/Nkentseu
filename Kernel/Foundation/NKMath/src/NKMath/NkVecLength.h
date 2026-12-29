// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkVecLength.h
// =============================================================================
// Description :
//   La longueur dans le type du vecteur, le seuil de normalisation et les déclarations anticipées.
//   Morceau de NkVec.h : inclure NkVec.h.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKMATH_NKVECLENGTH_H__
#define __NKENTSEU_NKMATH_NKVECLENGTH_H__

// =====================================================================
// Inclusions des dépendances
// =====================================================================
#include "NKMath/NkLegacySystem.h"		  // Types fondamentaux : float32, int32, etc.
#include "NKMath/NkFunctions.h"			  // Fonctions mathématiques : NkSqrt, NkClamp, etc.
#include "NKMath/NkAngle.h"				  // Type NkAngle pour les conversions angulaires
#include "NKContainers/String/NkFormat.h" // Système de formatage de chaînes
#include "NKCore/NkTraits.h"			  // Traits de métaprogrammation : NkIsFloatingPoint_v

namespace nkentseu {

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
		 * @return La valeur calculée : racine carrée du carré d'une longueur, en float64
		 */
		NK_FORCE_INLINE float64 NkVecSqrt(float64 squared) noexcept {
			return NkSqrt(squared);
		}

		/**
		 * @brief Racine carrée du carré d'une longueur, calculée en float32 puis ramenée à `T`.
		 * @param squared Carré de la longueur
		 * @return La valeur calculée : racine carrée du carré d'une longueur, calculée en float32 puis ramenée à `T`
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

	} // namespace math

} // namespace nkentseu

#endif // __NKENTSEU_NKMATH_NKVECLENGTH_H__
