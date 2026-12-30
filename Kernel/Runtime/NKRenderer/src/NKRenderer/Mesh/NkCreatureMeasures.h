/**
 * @file NkCreatureMeasures.h
 * @brief Les critères de topologie mesurés sur une peau de créature : ce que chaque palier (G1, G2...) doit tenir.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

//
// SPECIFICATION : 04-generateur-creatures-nkcraft.md §2.1 et §6.
//
// CE MODULE MESURE, IL NE JUGE PAS. Il rend des chiffres ; les seuils du §6
// vivent dans NkCreatureCriteria, a un seul endroit, et le banc les applique.
//
// ⚠️ CE QU'IL NE MESURE PAS (et le dit)
//   - la fidelite de la peau aux VOLUMES du blockout : il n'y a pas de volumes
//     avant G3 ;
//   - deux triangles COPLANAIRES qui se chevauchent : le test d'auto-intersection
//     est arete-contre-triangle, il voit toute traversee, pas la superposition
//     a plat.
// -----------------------------------------------------------------------------

#pragma once

#ifndef NK_NKRENDERER_SRC_NKRENDERER_MESH_NKCREATUREMEASURES_H_INCLUDED
#define NK_NKRENDERER_SRC_NKRENDERER_MESH_NKCREATUREMEASURES_H_INCLUDED

// ============================================================
// INCLUDES
// ============================================================

#include "NKRenderer/Mesh/NkMeshR32.h"

// ============================================================
// DECLARATIONS
// ============================================================

namespace nkentseu {
	namespace renderer {

		/** @brief Les poids du banc de pose. */
		enum class NkCreatureWeights : uint8 {
			/** @brief 0 / 0,25 / 0,5 / 0,75 / 1 a travers les trois boucles (04 §9 : poids par construction). */
			NK_CreatureWeights_Construction = 0,
			/** @brief Tout ou rien a l'anneau du joint : le TEMOIN, qui doit faire moins bien. */
			NK_CreatureWeights_Rigid
		};

		/**
		 * @brief Le skinning du banc de pose.
		 *
		 * DECISION DU 29/09 (proposee sous delegation de Rodolf, a confirmer) : le
		 * critere « pli a 90 degres » du §6 se JUGE en quaternions duaux ; le lineaire
		 * est mesure et AFFICHE. Mesure : aucune largeur de bande de pli ne tient
		 * « perte <= 15 % et aucune pliure » en lineaire (bras 12-32 %, serpent
		 * 26-40 %) -- c'est le defaut connu du melange lineaire, qui rapproche de
		 * l'axe les points melanges. En quaternions duaux : 2 a 5 % de perte.
		 * Le moteur ne fait aujourd'hui QUE du lineaire : porter le DQS au skinning
		 * GPU (NkAnima) est une tache de G4.
		 */
		enum class NkCreatureSkinning : uint8 {
			NK_CreatureSkinning_Quaternions_Duaux = 0, ///< Déformation par quaternions duaux.
			NK_CreatureSkinning_Lineaire ///< Déformation linéaire.
		};

		/** @brief Les chiffres du §6 sur une peau. */
		struct NkCreatureMetrics {
				// ── faces de la cage ─────────────────────────────────────────
				uint32 faces = 0u; ///< Nombre de faces.
				uint32 quads = 0u; ///< Nombre de quadrilatères.
				float32 partQuads = 0.f; ///< Part des quadrilatères.
				// ── valence, sur la cage subdivisee UNE fois (Catmull-Clark) ────
				uint32 subdividedVertices = 0u; ///< Nombre de sommets après subdivision.
				uint32 valence4 = 0u; ///< Sommets de valence quatre.
				float32 partValence4 = 0.f; ///< Part des sommets de valence quatre.
				/** @brief Σ (4 - valence) sur la cage subdivisee. */
				int32 deviationSum = 0;
				/** @brief 8 - 8g par composante fermee (§2.1). */
				int32 expectedSum = 0;
				// ── variete ──────────────────────────────────────────────────
				int32 euler = 0; ///< Caractéristique d'Euler.
				int32 genre = -1; ///< Genre de la surface, -1 sans valeur.
				uint32 components = 0u; ///< Nombre de composantes.
				uint32 aretesNonManifold = 0u; ///< Arêtes non régulières.
				uint32 boundaryEdges = 0u; ///< Arêtes de bord.
				/**
				 * @brief (23/12) Aretes ORIENTEES parcourues deux fois dans le meme sens : 0 sur une
				 * surface orientee de facon coherente (toutes les faces du meme cote).
				 */
				uint32 aretesOrienteesDoubles = 0u;
				/** @brief Le meme compte par une table de hachage (affiche, pas juge : voir le .cpp). */
				uint32 aretesOrienteesDoublesTable = 0u;
				uint32 autoIntersections = 0u; ///< Auto-intersections.
				/** @brief Les os des deux faces de la premiere auto-intersection trouvee. */
				char intersectionOs[2][NK_R32_NAME_MAX] = {{0}, {0}};
				/** @brief Leur adresse : lieu, s0, s1, a0. */
				uint32 intersectionLieu[2] = {0u, 0u};
				/// @brief Positions le long des os des deux faces qui s'intersectent.
				float32 intersectionS[2][2] = {{0.f, 0.f}, {0.f, 0.f}};
				float32 intersectionA[2] = {0.f, 0.f}; ///< Positions autour des os.
				// ── boucles et poles ─────────────────────────────────────────
				uint32 articulations = 0u; ///< Nombre d'articulations.
				/**
				 * @brief Os enfants d'une JONCTION (G2a, 23/12) : leur parent porte plusieurs os.
				 * Ils ne sont PAS des articulations du §6 (pas de bande de pli : le cube
				 * de jonction les relie) ; ni leurs boucles ni leur pli ne sont juges ici.
				 */
				uint32 junctionChildren = 0u;
				uint32 loopsMin = 0u; ///< Nombre minimal de boucles par articulation.
				uint32 loopsMax = 0u; ///< Nombre maximal.
				uint32 poles = 0u; ///< Nombre de pôles.
				/** @brief Poles a moins de 2 anneaux d'une bande de pli. */
				uint32 polesNearFolds = 0u;
				int32 distancePoleMin = 0; ///< Plus petite distance entre un pôle et une bande de pli.
				/** (23/12, G2a) Poles du cube de jonction, et leur distance EN ARETES a la boucle
				 *  de pli la plus proche (1 << 20 : aucune a 4 aretes ou moins). Comptes aussi
				 *  dans polesNearFolds s'ils en sont a moins de 2. */
				uint32 polesJonction = 0u; ///< Pôles aux jonctions.
				int32 distancePoleJonctionMin = 0; ///< Plus petite distance d'un pôle de jonction à une bande de pli.
				// ── symetrie (plan x = 0) ────────────────────────────────────
				float32 symmetryDeviation = 0.f; ///< Plus grand écart à la symétrie.
				/**
				 * @brief (23/12, lot 3) LA SYMETRIE DES LIAISONS : aretes dont l'image miroir (les miroirs
				 * de ses deux bouts) n'est PAS une arete. `symmetryDeviation` compare des POSITIONS :
				 * un pont G2a decale d'un demi-pas a des positions symetriques et des liaisons
				 * chirales, invisible pour lui (trouve par les muscles du lot 2).
				 */
				uint32 edgesWithoutMirror = 0u;
				/** @brief Les os ou commence la premiere arete sans miroir (diagnostic). */
				char edgeWithoutBoneMirror[2][32] = {{0}, {0}};
				// ── regularite des quads ─────────────────────────────────────
				uint32 facesRegulieres = 0u; ///< Faces régulières.
				float32 partReguliere = 0.f; ///< Part des faces régulières.
				float32 sideRatioMax = 0.f; ///< Plus grand rapport entre les côtés d'une face.
				/** @brief L'os et le lieu (0 tube, 1 debut, 2 fin) du quad le plus allonge. */
				char rapportOs[NK_R32_NAME_MAX] = {0};
				uint32 rapportLieu = 0u; ///< Endroit du pire rapport de côtés.
				// ── banc de pose : chaque articulation pliee a 90 degres ──────
				/// @brief Les champs sans suffixe sont ceux du skinning JUGE (quaternions
				/// duaux) ; `...Lineaire` est le skinning actuel du moteur, affiche.
				/// Une face RETOURNEE est a l'envers pour les DEUX os (une pliure) :
				/// la premiere definition (ecart a une normale melangee) comptait aussi
				/// des faces seulement plus tournees que prevu (bras : 39 contre 22).
				uint32 articulationsPliees = 0u;
				float32 worstLocalVolumeLoss = 0.f; ///< Pire perte de volume locale, en part.
				float32 worstTotalVolumeLoss = 0.f; ///< Pire perte de volume totale.
				uint32 facesRetournees = 0u; ///< Faces retournées à la pose.
				float32 linearLocalVolumeLoss = 0.f; ///< Perte de volume locale avec la déformation linéaire.
				uint32 facesRetourneesLineaire = 0u; ///< Faces retournées avec la déformation linéaire.
				/** @brief L'articulation (os enfant) qui a le plus de pliures, et combien. */
				char worstJoint[NK_R32_NAME_MAX] = {0};
				uint32 worstFolds = 0u; ///< Pire nombre de plis.
				/** @brief L'articulation qui perd le plus de volume (juge). */
				char jointLoss[NK_R32_NAME_MAX] = {0};
		};

		/**
		 * @brief Mesure la peau `peau` construite depuis `doc` (qui doit porter les
		 *        adresses de sommets : generateur 2).
		 * @param doc Le document de la créature dont la peau est construite.
		 * @param skin La peau à mesurer.
		 * @param m Reçoit les mesures.
		 * @param why Reçoit la raison d'un échec.
		 * @param cap La capacité de `pourquoi`, en octets.
		 * @param weights Les poids du banc de pose (construction, ou le temoin rigide).
		 * @return true si la mesure est faite ; false si la peau ne porte pas l'adresse de ses sommets ou si
		 *         les repères des os ne se calculent pas (raison dans `pourquoi`).
		 */
		bool NkCreatureMeasure(const NkR32Document &doc, const NkR32Skin &skin, NkCreatureMetrics &m, char *why,
							   uint32 cap,
							   NkCreatureWeights weights = NkCreatureWeights::NK_CreatureWeights_Construction);

		/** @brief Les seuils du §6, a UN seul endroit. */
		struct NkCreatureCriteria {
				float32 partQuads = 1.f; ///< Part minimale de quadrilatères.
				float32 partValence4 = 0.95f; ///< Part minimale de sommets de valence quatre.
				uint32 loopsMin = 2u; ///< Nombre minimal de boucles par articulation.
				uint32 loopsMax = 3u; ///< Nombre maximal.
				int32 distancePole = 2; ///< Distance minimale d'un pôle à une bande de pli.
				float32 symmetryDeviation = 1e-6f; ///< Écart de symétrie toléré.
				float32 sideRatio = 3.f; ///< Rapport de côtés toléré.
				float32 partReguliere = 0.95f; ///< Part minimale de faces régulières.
				float32 volumeLoss = 0.15f; ///< Perte de volume tolérée.
		};

	} // namespace renderer
} // namespace nkentseu

#endif // NK_NKRENDERER_SRC_NKRENDERER_MESH_NKCREATUREMEASURES_H_INCLUDED
