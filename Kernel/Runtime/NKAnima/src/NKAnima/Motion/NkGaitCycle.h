#pragma once

#ifndef __NKENTSEU_NKANIMA_NKGAITCYCLE_H__
#define __NKENTSEU_NKANIMA_NKGAITCYCLE_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Motion/NkGaitCycle.h — UN CYCLE DE MARCHE, ANALYSE (13/10/2026).
//
// D'OU VIENT CE FICHIER. Le patient virtuel de PV3DE marchait par un cycle fabrique a
// la main (une cheville qui recule en ligne droite puis revient en sinus). L'artiste,
// lui, a capture une vraie marche : un clip ou la RACINE avance (elle n'est pas « sur
// place »), ou les pieds sont plantes dans le monde, et qui boucle -- la derniere image
// est la premiere, avancee d'une foulee. Pour jouer ce clip sur un personnage dont la
// trajectoire est decidee AILLEURS (un trajet, a vitesse constante), il faut le
// decomposer. C'est ce que fait ce fichier.
//
// LA DECOMPOSITION. Sur un cycle, la racine vaut
//        racine(u) = origine + foulee x u + reste(u)            (u : la phase, de 0 a 1)
//   - `foulee` : le deplacement par cycle -- la part que l'hote produit lui-meme, en
//     avancant a la vitesse `Speed()` ;
//   - `reste` : ce que la racine fait EN PLUS (le rebond du bassin, son elan a chaque
//     pas) : periodique, nul aux deux bouts ; l'hote l'ajoute a sa trajectoire ;
//   - chaque PIED est donne dans le REPERE MOYEN (celui qui avance a vitesse constante,
//     `origine + foulee x u`) : un pied plante dans le monde y RECULE a la vitesse de la
//     marche. Un hote qui avance a `Speed()` et pose le pied a `repere + piste(u)` le
//     garde donc plante, sans rien resoudre.
// Tout est lineaire : un personnage aux jambes plus courtes multiplie la foulee, le
// reste et les pistes par le meme rapport, et ses pieds restent plantes.
//
// CE QUE CE FICHIER NE FAIT PAS : il ne pose aucun os (les rotations du clip passent
// par NkSampleClip et la pile de couches ; la jambe va a sa cible par NkRtSolveTwoBone).
// Le monde est Y vers le haut, comme le reste de NKAnima.
// =============================================================================

/**
 * @file NkGaitCycle.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un cycle de marche analysé : la racine décomposée en foulée et reste périodique, et chaque pied dans le
 *        repère moyen, pour garder les pieds plantés sur une trajectoire décidée ailleurs.
 * @ingroup NKAnima
 */

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief UN PIED du cycle (sa cheville).
		 */
		struct NkGaitFoot {
				NkVector<math::NkVec3f> track; ///< la cheville dans le REPERE MOYEN, une par image
				NkVector<uint8> planted;	   ///< 1 : a cette image le pied est au sol (il ne bouge pas dans le monde)
				float32 floor = 0.f; ///< la hauteur de la cheville la plus basse du cycle (pied a plat), monde du clip
				float32 plantedShare = 0.f; ///< la part du cycle ou il est plante
				float32 slip = 0.f; ///< MESURE du clip : son plus grand deplacement, plante, d'une image a l'autre
		};

		/**
		 * @brief LE CYCLE. `N` images regulierement espacees ; la derniere ferme la boucle.
		 */
		struct NkGaitCycle {
				float32 duration = 0.f;					///< secondes par cycle (deux pas)
				math::NkVec3f origin = {0.f, 0.f, 0.f}; ///< la racine a la premiere image
				math::NkVec3f stride = {0.f, 0.f, 0.f}; ///< le deplacement de la racine par cycle
				NkVector<math::NkVec3f> residual;		///< la racine moins (origine + foulee x u) ; nul aux deux bouts
				NkVector<NkGaitFoot> feet;

				/**
				 * @brief Le cycle est-il utilisable ?
				 * @return true si la durée est positive et qu'il a au moins deux images.
				 */
				[[nodiscard]] bool Valid() const noexcept {
					return duration > 0.f && residual.Size() >= 2;
				}

				/**
				 * @brief La longueur d'une foulée (un cycle).
				 * @return La norme de `stride`, en unités du clip.
				 */
				[[nodiscard]] float32 StrideLength() const noexcept;
				/**
				 * @brief La vitesse moyenne : la foulée par la durée. C'est à cette vitesse que l'hôte avance.
				 * @return La vitesse, en unités du clip par seconde.
				 */
				[[nodiscard]] float32 Speed() const noexcept;
		};

		/**
		 * @brief Analyse un cycle.
		 * Les suites sont dans le monde du clip ; la dernière image est la première avancée d'une foulée.
		 * @param root La racine, N images régulièrement espacées (N >= 3).
		 * @param feet La cheville de chaque pied, chacune sur les mêmes N images.
		 * @param duration La durée du cycle, en secondes.
		 * @param plantSpeed La vitesse (unités du clip par seconde) sous laquelle une cheville est dite plantée ; <= 0
		 * pour un huitième de la vitesse de marche.
		 * @param out Reçoit le cycle.
		 * @return false si les suites ne se correspondent pas.
		 * @ingroup NKAnima
		 */
		bool NkAnalyseGait(const NkVector<math::NkVec3f> &root, const NkVector<NkVector<math::NkVec3f>> &feet,
						   float32 duration, float32 plantSpeed, NkGaitCycle &out);

		/**
		 * @brief Une suite périodique du cycle (N images, la dernière valant la première), lue à une phase : pour ce
		 * que l'hôte range à côté du cycle (la rotation de la racine).
		 * @param track La suite.
		 * @param phase La phase, repliée sur [0, 1).
		 * @return La valeur interpolée.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] math::NkVec3f NkGaitSample(const NkVector<math::NkVec3f> &track, float32 phase) noexcept;
		/**
		 * @brief Ce que la racine fait en plus de la vitesse constante, à une phase.
		 * @param g Le cycle.
		 * @param phase La phase, repliée sur [0, 1).
		 * @return Le reste de la racine, en unités du clip.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] math::NkVec3f NkGaitRootResidual(const NkGaitCycle &g, float32 phase) noexcept;
		/**
		 * @brief La cheville d'un pied dans le repère moyen, à une phase.
		 * @param g Le cycle.
		 * @param foot L'indice du pied.
		 * @param phase La phase, repliée sur [0, 1).
		 * @return La position, en unités du clip ; {0, 0, 0} si `foot` n'existe pas.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] math::NkVec3f NkGaitFootPoint(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept;
		/**
		 * @brief De combien la cheville est au-dessus de sa hauteur à plat, à une phase.
		 * @param g Le cycle.
		 * @param foot L'indice du pied.
		 * @param phase La phase, repliée sur [0, 1).
		 * @return La hauteur, en unités du clip ; 0 si `foot` n'existe pas.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] float32 NkGaitFootLift(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept;
		/**
		 * @brief Le pied est-il planté à cette phase (l'image la plus proche) ?
		 * @param g Le cycle.
		 * @param foot L'indice du pied.
		 * @param phase La phase, repliée sur [0, 1).
		 * @return false aussi si `foot` n'existe pas.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] bool NkGaitFootPlanted(const NkGaitCycle &g, uint32 foot, float32 phase) noexcept;

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKGAITCYCLE_H__
