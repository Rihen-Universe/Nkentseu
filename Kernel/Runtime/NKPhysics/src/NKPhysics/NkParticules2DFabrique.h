// AUTEUR : Rihen
// =============================================================================
// NkParticules2DFabrique.h — fabriquer les corps de NkParticules2D
//
// Deux choses, et seulement deux :
//   les PRESETS    des parametres physiques MESURES au banc (un blob qui coule
//                  en ~5 s, une eau qui ne s'etale pas en film, un cristal qui
//                  fond a T = 100). Ce sont des chiffres de physique : ils
//                  vivent a cote du solveur, pas dans un jeu.
//   les GEOMETRIES anneau, disque hexagonal, grille, chaine. Chaque fonction
//                  ouvre UN corps, le remplit, le finalise et rend son INDEX
//                  (ou -1). Son `id` stable est dans corps[index].id.
//
// Ce qui n'est PAS ici : les noms, les couleurs, les icones. Ce sont des
// donnees d'affichage : elles appartiennent a l'entite (Unkeny), pas au corps.
//
// Toutes les longueurs sont en metres.
// =============================================================================
#pragma once

/**
 * @file NkParticules2DFabrique.h
 * @brief Préréglages mesurés et géométries des corps de NkParticules2D (ballon, blob, gelée, fluides, cristal,
 *        tissu, corde, pont).
 * @ingroup PhysicsModule
 * @note Chaque fonction de création ouvre un corps, le remplit, le finalise et rend son indice ; seules
 *       NkCreerFluideP2D et NkOuvrirPinceauP2D peuvent rendre -1.
 */

#include "NKPhysics/NkParticules2D.h"

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Préréglages mesurés au banc des corps de NkParticules2D : ballon, blob, slime, gelée, eau, miel,
		 *        sable, cristal, tissu, corde, pont (NK_COUNT en donne le nombre).
		 * @ingroup PhysicsModule
		 */
		enum class NkPresetP2D : uint8 {
			NK_BALLON = 0,
			NK_BLOB,
			NK_SLIME, ///< un blob plus mou et plus plastique
			NK_GELEE,
			NK_EAU,
			NK_MIEL,
			NK_SABLE,
			NK_CRISTAL,
			NK_TISSU,
			NK_CORDE,
			NK_PONT,
			NK_COUNT
		};

		/**
		 * @brief Ecrit dans `c` les parametres mesures du preset (materiau compris).
		 * @param c Corps dont les paramètres sont réécrits.
		 * @param preset Préréglage à appliquer.
		 */
		void NkAppliquerPresetP2D(NkCorpsP2D &c, NkPresetP2D preset) noexcept;

		/**
		 * @brief Ballon : anneau de rayon R gonfle par un gaz.
		 * @param p Monde de particules où le corps est créé.
		 * @param centre Centre de l'anneau, en mètres.
		 * @param R Rayon de l'anneau, en mètres (0,55 par défaut) ; une particule tous les 10 cm environ, 12 au moins.
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerBallonP2D(NkParticules2D &p, const NkVec2f &centre, float32 R = 0.55f) noexcept;
		/**
		 * @brief Blob (ou slime) : disque hexagonal relie par des ressorts plastiques.
		 * @param p Monde de particules où le corps est créé.
		 * @param centre Centre du disque, en mètres.
		 * @param R Rayon du disque, en mètres.
		 * @param preset NK_SLIME pour un slime ; toute autre valeur donne un blob.
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerBlobP2D(NkParticules2D &p, const NkVec2f &centre, float32 R, NkPresetP2D preset) noexcept;
		/**
		 * @brief Gelee : grille nx * ny + appariement de forme.
		 * @param p Monde de particules où le corps est créé.
		 * @param centre Centre de la grille, en mètres.
		 * @param nx Nombre de particules en largeur (9 par défaut).
		 * @param ny Nombre de particules en hauteur (7 par défaut).
		 * @param s Espacement des particules, en mètres (0,13 par défaut).
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerGeleeP2D(NkParticules2D &p, const NkVec2f &centre, int32 nx = 9, int32 ny = 7,
							  float32 s = 0.13f) noexcept;
		/**
		 * @brief Disque de fluide ou de sable (preset EAU, MIEL ou SABLE).
		 * @param p Monde de particules où le corps est créé.
		 * @param centre Centre du disque, en mètres.
		 * @param R Rayon du disque, en mètres.
		 * @param preset NK_EAU, NK_MIEL ou NK_SABLE.
		 * @return L'indice du corps créé, ou -1 si le préréglage n'est pas un fluide (rien n'est alors créé).
		 */
		int32 NkCreerFluideP2D(NkParticules2D &p, const NkVec2f &centre, float32 R, NkPresetP2D preset) noexcept;
		/**
		 * @brief Ouvre un corps fluide VIDE pour un pinceau. -1 si le preset n'est pas un fluide.
		 * @param p Monde de particules où le corps est ouvert.
		 * @param preset NK_EAU, NK_MIEL ou NK_SABLE.
		 * @return L'indice du corps ouvert, vide, ou -1 si le préréglage n'est pas un fluide.
		 */
		int32 NkOuvrirPinceauP2D(NkParticules2D &p, NkPresetP2D preset) noexcept;
		/**
		 * @brief Ajoute jusqu'a `n` particules autour de `pos` au corps `corps`, qui doit
		 * etre le DERNIER (contiguite). Refuse de naitre dans une autre particule.
		 * @param p Monde de particules.
		 * @param corps Indice du corps ; il doit être le dernier du monde, et ses particules les dernières.
		 * @param pos Centre du versement, en mètres.
		 * @param rayon Rayon du disque où les particules sont tirées, en mètres.
		 * @param n Nombre de particules voulu ; 3n tirages au plus sont essayés.
		 * @param graine État du tirage au hasard, mis à jour à chaque tirage (0 est remplacé par une constante).
		 * @return Le nombre de particules ajoutées ; 0 si le corps n'est pas le dernier ou si ses particules ne sont
		 *         pas les dernières.
		 */
		uint32 NkVerserP2D(NkParticules2D &p, uint32 corps, const NkVec2f &pos, float32 rayon, int32 n,
						   uint32 &graine) noexcept;
		/**
		 * @brief Cristal : reseau hexagonal d'atomes lies, en bloc 13 x 8 ou en disque.
		 * @param p Monde de particules où le corps est créé.
		 * @param centre Centre du cristal, en mètres.
		 * @param disque true pour un disque de rayon 0,62 m ; false pour un bloc de 13 × 8 atomes.
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerCristalP2D(NkParticules2D &p, const NkVec2f &centre, bool disque) noexcept;
		/**
		 * @brief Tissu : grille pendante dont la rangee du haut est epinglee de 5 en 5.
		 * @param p Monde de particules où le corps est créé.
		 * @param hautCentre Milieu de la rangée du haut, en mètres.
		 * @param nx Nombre de particules en largeur (26 par défaut).
		 * @param ny Nombre de particules en hauteur (18 par défaut).
		 * @param s Espacement des particules, en mètres (0,11 par défaut).
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerTissuP2D(NkParticules2D &p, const NkVec2f &hautCentre, int32 nx = 26, int32 ny = 18,
							  float32 s = 0.11f) noexcept;
		/**
		 * @brief Corde lestee, epinglee en haut.
		 * @param p Monde de particules où le corps est créé.
		 * @param haut Point d'attache de la corde, épinglé.
		 * @param n Nombre de particules (34 par défaut) ; la dernière est un lest de 8 kg.
		 * @param s Espacement des particules, en mètres (0,09 par défaut).
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerCordeP2D(NkParticules2D &p, const NkVec2f &haut, int32 n = 34, float32 s = 0.09f) noexcept;
		/**
		 * @brief Pont de planches entre deux points epingles, avec 6 % de mou.
		 * @param p Monde de particules où le corps est créé.
		 * @param a Première extrémité, épinglée.
		 * @param b Seconde extrémité, épinglée.
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerPontP2D(NkParticules2D &p, const NkVec2f &a, const NkVec2f &b) noexcept;
		/**
		 * @brief Le meme pont avec son mou (1,02 = 2 %) et la masse de ses particules libres
		 * (kg ; 0 = celle du preset).
		 * L'ancienne signature l'appelle avec 1,06 et 0 : meme pont, au bit pres.
		 * @param p Monde de particules où le corps est créé.
		 * @param a Première extrémité, épinglée.
		 * @param b Seconde extrémité, épinglée.
		 * @param mou Facteur appliqué à la longueur de repos des liens (1,06 : 6 % de mou).
		 * @param masse Masse de chaque particule en kg ; 0 garde celle du préréglage.
		 * @return L'indice du corps créé.
		 */
		int32 NkCreerPontP2D(NkParticules2D &p, const NkVec2f &a, const NkVec2f &b, float32 mou, float32 masse) noexcept;

	} // namespace physics
} // namespace nkentseu
