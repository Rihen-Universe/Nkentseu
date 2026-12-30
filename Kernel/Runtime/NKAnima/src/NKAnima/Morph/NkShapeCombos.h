/**
 * @file NkShapeCombos.h
 * @brief Les formes de combinaison et les intermédiaires : les poids des formes clés tirés des curseurs (correctives
 *        pilotées par d'autres formes, formes à stations).
 * @details LES FORMES DE COMBINAISON ET LES INTERMEDIAIRES
 *          (14/10/2026).
 *
 *          D'OU VIENT CE FICHIER. Le document produit de NkAnimaEditor (design/07, § 4.3,
 *          manque n° 4) : « un pilote ne lit que la rotation d'UN os, en ligne droite. Il
 *          faut : la forme de COMBINAISON, les INTERMEDIAIRES (une forme propre au milieu de
 *          la course), un pilote par une autre forme, et une courbe a la place de la
 *          rampe ». Le visage du patient de PV3DE en a besoin aussi (un sourire bouche
 *          ouverte n'est pas la somme du sourire et de la bouche ouverte) : il l'ecrivait
 *          chez lui. C'est ici, en donnees, sans graphe : des CURSEURS donnent des POIDS.
 *
 *          LES DEUX REGLES.
 *            - INTERMEDIAIRES (« in-between » de Maya) : une forme pleine P, atteinte au
 *              curseur 1, et des formes I_1..I_n atteintes EXACTEMENT aux curseurs a_1 < ...
 *              < a_n (entre 0 et 1). Entre deux stations voisines (la base a 0, les I, P a
 *              1), on passe en ligne droite de l'une a l'autre : au curseur a_i, le maillage
 *              EST I_i (la machoire suit son arc, pas sa corde).
 *            - COMBINAISON (forme corrective) : le poids d'une forme C est le PRODUIT (ou le
 *              MINIMUM) des curseurs de ses formes pilotes, chacun passe par une RAMPE
 *              (entree -> 0..1, droite ou douce). Une seule pilote : c'est « une forme
 *              pilotee par une autre », avec sa courbe.
 *          Les curseurs sont l'intention de l'animateur ; les combinaisons lisent les
 *          CURSEURS (pas les poids : une forme pleine dont la course est prise par ses
 *          intermediaires a un poids nul au milieu, son curseur non).
 *
 *          Resolve ecrit les poids qu'on donne a NkShapeKeySet::Evaluate. Une forme qui
 *          n'est ni pleine, ni intermediaire, ni corrective garde son curseur.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSHAPECOMBOS_H__
#define __NKENTSEU_NKANIMA_NKSHAPECOMBOS_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace anim {

		// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────────
		/**
		 * @brief Les mutations des bancs (le négatif dans le même binaire) : chaque bit éteint une règle, pour prouver
		 *        qu'un banc la voit.
		 * @ingroup NKAnima
		 */
		enum NkShapeComboMutation : uint32 {
			NK_ShapeComboMutation_None = 0u, ///< Aucune contre-épreuve : le produit.
			NK_ShapeComboMutation_No_Inbetween =
				1u << 0, ///< les intermediaires sont ignores (le curseur de la forme pleine est son poids)
			NK_ShapeComboMutation_Combo_Off = 1u << 1,	 ///< les combinaisons sont ignorees
			NK_ShapeComboMutation_Ramp_Linear = 1u << 2, ///< la rampe douce devient droite
			NK_ShapeComboMutation_Two_Masters = 1u << 3, ///< Validate accepte une forme menee par deux maitres
		};

		/**
		 * @brief Pose les mutations actives (bits de NkShapeComboMutation) ; 0 les éteint toutes.
		 * @param bits Les bits des mutations.
		 * @note Réservé aux bancs : un programme normal ne l'appelle jamais.
		 * @ingroup NKAnima
		 */
		void NkShapeComboSetMutations(uint32 bits) noexcept;
		/**
		 * @brief Les mutations actives.
		 * @return Les bits de NkShapeComboMutation posés.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] uint32 NkShapeComboMutations() noexcept;

		/**
		 * @brief Une rampe : 0 a `inMin`, 1 a `inMax`, bornee ; droite, ou douce (3u^2 - 2u^3 :
		 * pente nulle aux deux bouts, la forme entre et sort sans a-coup).
		 */
		struct NkShapeRamp {
				float32 inMin = 0.f; ///< Valeur d'entrée où la rampe vaut 0.
				float32 inMax = 1.f; ///< Valeur d'entrée où la rampe vaut 1.
				bool smooth = false; ///< Vrai : rampe douce (pente nulle aux deux bouts) ; faux : droite.
		};

		/**
		 * @brief Évalue une rampe : 0 à `inMin`, 1 à `inMax`, bornée entre les deux ; droite, ou douce (3u^2 - 2u^3).
		 * @param ramp La rampe.
		 * @param in La valeur d'entrée (un curseur pilote).
		 * @return La valeur de sortie, entre 0 et 1.
		 * @ingroup NKAnima
		 */
		[[nodiscard]] float32 NkShapeRampEval(const NkShapeRamp &ramp, float32 in) noexcept;

		/**
		 * @brief La façon de combiner les curseurs pilotes d'une forme corrective : leur produit, ou leur minimum.
		 * @ingroup NKAnima
		 */
		enum class NkShapeComboMode : uint8 {
			NK_ShapeComboMode_Product = 0, ///< le produit des pilotes (Maya)
			NK_ShapeComboMode_Min		   ///< le plus petit (la combinaison n'est pleine que si toutes le sont)
		};

		/**
		 * @brief Une forme corrective, pleine quand ses formes pilotes le sont : la forme, ses pilotes, le mode et la
		 *        rampe.
		 * @ingroup NKAnima
		 */
		struct NkShapeCombination {
				int32 shape = -1;		 ///< la forme corrective (indice dans le NkShapeKeySet)
				NkVector<int32> drivers; ///< les formes pilotes (leurs CURSEURS)
				/// @brief Comment les curseurs des pilotes se combinent.
				NkShapeComboMode mode = NkShapeComboMode::NK_ShapeComboMode_Product;
				NkShapeRamp ramp; ///< appliquee a chaque curseur pilote
		};

		/**
		 * @brief Une forme et ses intermédiaires : chaque intermédiaire est plein à sa station du curseur de la forme
		 *        pleine.
		 * @ingroup NKAnima
		 */
		struct NkShapeInBetween {
				int32 primary = -1;		///< la forme pleine (atteinte au curseur 1) ; son curseur mene le groupe
				NkVector<int32> shapes; ///< les intermediaires, dans l'ordre de leur station
				NkVector<float32> at;	///< la station de chacun (0 < at croissants < 1)
		};

		/**
		 * @brief Les combinaisons et les intermédiaires d'un jeu de formes clés : des curseurs vers les poids.
		 * @ingroup NKAnima
		 */
		class NkShapeCombos {
			public:
				NkVector<NkShapeCombination> combinations; ///< Les formes correctives et leurs pilotes.
				NkVector<NkShapeInBetween> inBetweens; ///< Les formes intermédiaires.

				/**
				 * @brief Les poids des formes depuis les curseurs.
				 * Un groupe ou une combinaison incohérents (voir Validate) sont ignorés : leurs formes gardent leur
				 * curseur.
				 * @param sliders Les curseurs, un par forme, la base comprise.
				 * @param weights Reçoit les poids, un par forme, la base comprise.
				 * @param count Le nombre de formes (NkShapeKeySet::Count()).
				 */
				void Resolve(const float32 *sliders, float32 *weights, uint32 count) const;

				/**
				 * @brief Dit si tout est cohérent pour `count` formes.
				 * Indices dans [1, count), stations strictement croissantes dans ]0, 1[, une station par intermédiaire,
				 * une forme corrective qui n'est pas sa propre pilote, et chaque forme menée par un seul groupe ou une
				 * seule combinaison.
				 * @param count Le nombre de formes, la base comprise.
				 * @return true si tout est cohérent.
				 */
				[[nodiscard]] bool Validate(uint32 count) const;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSHAPECOMBOS_H__
