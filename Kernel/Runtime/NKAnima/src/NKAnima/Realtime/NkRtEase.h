#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRTEASE_H__
#define __NKENTSEU_NKANIMA_NKRTEASE_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Realtime/NkRtEase.h — LES LOIS DE TEMPS d'un mouvement fabrique (13/10/2026).
//
// D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE fabrique ses gestes : un bras
// qui se leve et se repose, une toux, un saut. QUAND un geste commence, combien il
// dure, jusqu'ou il va : c'est PV3DE qui le decide. COMMENT une grandeur passe
// d'une valeur a une autre sans a-coup, comment un corps monte et retombe : ce sont
// des lois de mouvement, et elles etaient ecrites a la main dans PV3DE
// (Body/NkCorpsExecuteur.cpp). Elles sont ici.
//
// CE QUE CE FICHIER OFFRE, en fonctions pures (aucun etat) :
//   - NkRtMinJerk         : le passage de 0 a 1 a SECOUSSE MINIMALE (10u^3 - 15u^4 +
//                           6u^5) : vitesse ET acceleration nulles aux deux bouts --
//                           la loi d'un geste humain d'un point a un autre ;
//   - NkRtEnvelopeWeight  : attaque, tenue, relache (un geste qu'on fait puis lache) ;
//   - NkRtWindow          : une fenetre entre deux instants, a bords doux ;
//   - NkRtHermite         : d'une valeur et d'une pente a une autre valeur et une
//                           autre pente (raccorder une flexion a un vol sans saut de
//                           vitesse) ;
//   - NkRtBallisticHeight, NkRtBallisticSpeed, NkRtBallisticTime : le vol d'un corps
//                           lance vers le haut sous la pesanteur ;
//   - NkRtPulse           : une secousse (montee franche, retombee en carre).
// Les fondus de la machine a etats (NkFadeCurve, Clip/NkAnimation.h) ne sont pas
// touches : ils melangent deux clips ; ici on fabrique une grandeur.
// =============================================================================

/**
 * @file NkRtEase.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les lois de temps d'un mouvement fabriqué, en fonctions pures : secousse minimale, enveloppe, fenêtre,
 *        Hermite, vol balistique et secousse brève.
 * @ingroup NKAnima
 */

#include "NKAnima/Realtime/NkRtMath.h"

namespace nkentseu {
	namespace anim {
		namespace rt {

			/**
			 * @brief La secousse minimale (10u^3 - 15u^4 + 6u^5) : 0 en 0, 1 en 1, vitesse et accélération nulles aux
			 * deux bouts.
			 * @param u L'avancement, borné à [0, 1].
			 * @return La valeur, de 0 à 1.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtMinJerk(float32 u) noexcept;

			/**
			 * @brief ATTAQUE, TENUE, RELACHE (secondes). `release` <= 0 : le geste n'est pas relache
			 * par l'enveloppe (elle rend 0 apres la tenue).
			 */
			struct NkRtEnvelope {
					float32 attack = 0.f, hold = 0.f, release = 0.f;
			};

			/**
			 * @brief Le poids de l'enveloppe à l'instant `t` : il monte à secousse minimale pendant l'attaque, vaut 1
			 * pendant la tenue, redescend à secousse minimale pendant la relâche.
			 * @param e L'enveloppe.
			 * @param t Le temps depuis le début de l'enveloppe, en secondes.
			 * @return Le poids, de 0 à 1 ; 0 avant le début et après la fin.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtEnvelopeWeight(const NkRtEnvelope &e, float32 t) noexcept;

			/**
			 * @brief Une fenêtre à bords doux : 0 hors de ]start, end[, 1 au milieu ; elle s'ouvre en `rise` secondes
			 * et se referme en `fall`, à secousse minimale.
			 * @param t L'instant, en secondes.
			 * @param start L'ouverture, en secondes.
			 * @param end La fermeture, en secondes.
			 * @param rise La durée de l'ouverture, en secondes.
			 * @param fall La durée de la fermeture, en secondes.
			 * @return Le poids, de 0 à 1.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtWindow(float32 t, float32 start, float32 end, float32 rise,
											 float32 fall) noexcept;

			/**
			 * @brief L'interpolation d'Hermite sur u de 0 à 1 : la valeur `p0` et la pente `m0` au départ, `p1` et `m1`
			 * à l'arrivée.
			 * @param u L'avancement, de 0 à 1.
			 * @param p0 La valeur au départ.
			 * @param m0 La pente au départ, par unité de u (une vitesse fois la durée).
			 * @param p1 La valeur à l'arrivée.
			 * @param m1 La pente à l'arrivée, par unité de u.
			 * @return La valeur interpolée.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtHermite(float32 u, float32 p0, float32 m0, float32 p1, float32 m1) noexcept;

			/**
			 * @brief La hauteur, à l'instant `t`, d'un corps lancé vers le haut : v0 t - g t^2 / 2.
			 * @param v0 La vitesse de départ, en m/s.
			 * @param g La pesanteur, en m/s^2 (positive).
			 * @param t Le temps depuis le départ, en secondes.
			 * @return La hauteur au-dessus du départ, en mètres.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBallisticHeight(float32 v0, float32 g, float32 t) noexcept;
			/**
			 * @brief La vitesse de décollage qui monte à la hauteur `height` : racine de 2 g h.
			 * @param height La hauteur voulue, en mètres.
			 * @param g La pesanteur, en m/s^2.
			 * @return La vitesse, en m/s ; 0 si 2 g h n'est pas positif.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBallisticSpeed(float32 height, float32 g) noexcept;
			/**
			 * @brief La durée du vol, jusqu'au retour à la hauteur de départ : 2 v0 / g.
			 * @param v0 La vitesse de départ, en m/s.
			 * @param g La pesanteur, en m/s^2.
			 * @return La durée, en secondes ; 0 si `g` n'est pas positive.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtBallisticTime(float32 v0, float32 g) noexcept;

			/**
			 * @brief Une secousse brève : elle monte en ligne droite de 0 à 1 en `rise` secondes, puis retombe en carré
			 * à 0 en `fall`.
			 * @param u Le temps depuis son début, en secondes.
			 * @param rise La durée de la montée, en secondes.
			 * @param fall La durée de la retombée, en secondes.
			 * @return Le poids, de 0 à 1 ; 0 avant le début.
			 * @ingroup NKAnima
			 */
			[[nodiscard]] float32 NkRtPulse(float32 u, float32 rise, float32 fall) noexcept;

		} // namespace rt
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRTEASE_H__
