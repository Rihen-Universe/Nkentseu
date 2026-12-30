/**
 * @file NkRingTube.h
 * @brief Un tube d'anneaux maillé en quads directs, piloté par une table de tranches.
 * @details Lot P1 du plan « chaîne de personnage » (geste 1 et geste 10) : une pièce allongée (un tronc, un bras,
 *          une jambe, un doigt) se décrit par des ANNEAUX posés le long d'un axe. Chaque anneau est une section
 *          (centre, deux axes, deux rayons, exposant de superellipse) ; deux anneaux voisins sont reliés par une
 *          bande de quads, et un bout se ferme par une grille de quads (aucun triangle, aucun éventail).
 *
 *          Les anneaux SONT la table de paramètres : changer une ligne de la table, c'est changer un anneau, et le
 *          maillage se refait avec le même nombre de sommets, dans le même ordre. Un poids, une région ou un calque
 *          rangé par (anneau, segment) survit donc à une régénération.
 *
 *          Ce que le fichier garantit, et que le banc mesure :
 *            - 100 % de quads ;
 *            - un tube fermé aux deux bouts est une variété fermée de caractéristique d'Euler 2 ;
 *            - aucune face retournée : la face regarde vers l'extérieur, quel que soit le sens du repère de la
 *              table par rapport à l'axe ;
 *            - le sommet (anneau i, segment j) est à l'indice i * segments + j.
 *
 *          Contre-épreuves (variable NK_RINGTUBE_MUTE, lue à chaque construction) :
 *            1 = le sens du repère est ignoré (les bandes sortent retournées quand le repère est indirect) ;
 *            2 = le bout de fin est enroulé comme le bout de début (une coiffe retournée) ;
 *            3 = la mise à l'échelle d'une zone de la table ne touche aucune ligne (le maillage ne suit plus).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRINGTUBE_H__
#define __NKENTSEU_NKRENDERER_NKRINGTUBE_H__

#include "NKRenderer/Mesh/NkEditMesh.h"

namespace nkentseu {
	namespace renderer {

		/** @brief La marque de face d'une coiffe de début, dans NkRingTubeMesh::faceRing. */
		constexpr uint32 NK_RING_TUBE_FACE_CAP_START = 0xFFFFFFFEu;
		/** @brief La marque de face d'une coiffe de fin, dans NkRingTubeMesh::faceRing. */
		constexpr uint32 NK_RING_TUBE_FACE_CAP_END = 0xFFFFFFFFu;

		/** @brief Comment un bout du tube se termine. */
		enum class NkRingTubeCap : uint32 {
			NK_RingTubeCap_Open = 0, ///< Le bout reste ouvert (il se raccordera à une autre pièce).
			NK_RingTubeCap_Grid = 1	 ///< Le bout se ferme par une grille de quads.
		};

		/** @brief Un anneau : une section du tube, dans le monde. */
		struct NkRingSection {
				/** @brief Le centre de l'anneau. */
				NkVec3f center = {0.f, 0.f, 0.f};
				/** @brief Le premier axe de la section (le segment 0 y est posé). */
				NkVec3f axisU = {1.f, 0.f, 0.f};
				/** @brief Le second axe de la section ; les segments tournent de axisU vers axisV. */
				NkVec3f axisV = {0.f, 0.f, 1.f};
				/** @brief Le demi-axe le long de axisU. */
				float32 radiusU = 1.f;
				/** @brief Le demi-axe le long de axisV. */
				float32 radiusV = 1.f;
				/** @brief L'exposant de la superellipse : 2 = ellipse, plus grand = section plus carrée. */
				float32 exponent = 2.f;
		};

		/** @brief Les réglages de la construction d'un tube. */
		struct NkRingTubeParams {
				/** @brief Le nombre de sommets par anneau (au moins 3 ; pair et au moins 4 si un bout est fermé). */
				uint32 segments = 12u;
				/** @brief Le bout du premier anneau. */
				NkRingTubeCap capStart = NkRingTubeCap::NK_RingTubeCap_Open;
				/** @brief Le bout du dernier anneau. */
				NkRingTubeCap capEnd = NkRingTubeCap::NK_RingTubeCap_Open;
				/** @brief Le bombé d'une coiffe, en unités monde, vers l'extérieur (0 = coiffe dans le plan de
				 * l'anneau). */
				float32 capBulge = 0.f;
		};

		/** @brief Le maillage d'un tube : des positions et des quads, sans autre structure. */
		struct NkRingTubeMesh {
				/** @brief Les sommets ; (anneau i, segment j) est à l'indice i * segments + j, les coiffes viennent
				 * après. */
				NkVector<NkVec3f> positions;
				/** @brief Les quads, quatre indices par face, enroulés pour regarder vers l'extérieur. */
				NkVector<uint32> quads;
				/** @brief L'anneau de chaque sommet (un sommet de coiffe porte l'anneau qu'il ferme). */
				NkVector<uint32> vertexRing;
				/** @brief Par face : l'anneau du bas de sa bande, ou NK_RING_TUBE_FACE_CAP_START / _END pour une
				 * coiffe. */
				NkVector<uint32> faceRing;
				/** @brief Le nombre d'anneaux construits. */
				uint32 ringCount = 0u;
				/** @brief Le nombre de sommets par anneau. */
				uint32 segments = 0u;
		};

		/** @brief Une ligne de la table de paramètres : une tranche de la pièce. */
		struct NkRingTableRow {
				/** @brief La position de la tranche le long de l'axe de la pièce, en unités monde. */
				float32 station = 0.f;
				/** @brief La demi-largeur (ce que la vue de face mesure). */
				float32 halfWidth = 1.f;
				/** @brief La demi-profondeur (ce que la vue de profil mesure). */
				float32 halfDepth = 1.f;
				/** @brief Le décalage du centre en largeur. */
				float32 offsetWidth = 0.f;
				/** @brief Le décalage du centre en profondeur. */
				float32 offsetDepth = 0.f;
				/** @brief L'exposant de la superellipse de la tranche. */
				float32 exponent = 2.f;
		};

		/** @brief Le repère d'une table : où la pièce est posée dans le monde. */
		struct NkRingTableFrame {
				/** @brief Le point de station 0. */
				NkVec3f origin = {0.f, 0.f, 0.f};
				/** @brief L'axe de la pièce (les stations y sont comptées). */
				NkVec3f axis = {0.f, 1.f, 0.f};
				/** @brief La direction de la largeur. */
				NkVec3f width = {1.f, 0.f, 0.f};
				/** @brief La direction de la profondeur. */
				NkVec3f depth = {0.f, 0.f, 1.f};
		};

		/**
		 * @brief Construit le tube d'anneaux en quads.
		 * @param sections Les anneaux, du début à la fin.
		 * @param count Le nombre d'anneaux (au moins 2).
		 * @param params Les réglages (segments, bouts).
		 * @param out Reçoit le maillage (vidé d'abord).
		 * @param why Reçoit le refus nommé.
		 * @param cap La capacité de `why`, en octets.
		 * @return false avec un refus nommé : moins de 2 anneaux, segments insuffisants ou impairs pour une coiffe,
		 *         rayon ou exposant nul, axes dégénérés, centres confondus, anneau retourné par rapport aux autres.
		 */
		bool NkRingTubeBuild(const NkRingSection *sections, uint32 count, const NkRingTubeParams &params,
							 NkRingTubeMesh &out, char *why, uint32 cap);

		/**
		 * @brief Tire les anneaux d'une table de tranches posée dans un repère.
		 * @param rows Les lignes de la table, à stations strictement croissantes.
		 * @param count Le nombre de lignes (au moins 2).
		 * @param frame Le repère de la pièce.
		 * @param out Reçoit un anneau par ligne (vidé d'abord).
		 * @param why Reçoit le refus nommé.
		 * @param cap La capacité de `why`, en octets.
		 * @return false avec un refus nommé : moins de 2 lignes, stations non croissantes, demi-axe ou exposant nul,
		 *         repère dégénéré.
		 */
		bool NkRingTubeSectionsFromTable(const NkRingTableRow *rows, uint32 count, const NkRingTableFrame &frame,
										 NkVector<NkRingSection> &out, char *why, uint32 cap);

		/**
		 * @brief Met à l'échelle une zone de la table (par exemple : les épaules de 10 %).
		 * @param rows Les lignes de la table, modifiées en place.
		 * @param count Le nombre de lignes.
		 * @param stationMin Le début de la zone (compris).
		 * @param stationMax La fin de la zone (comprise).
		 * @param widthFactor Le facteur appliqué aux demi-largeurs de la zone.
		 * @param depthFactor Le facteur appliqué aux demi-profondeurs de la zone.
		 * @return Le nombre de lignes touchées.
		 */
		uint32 NkRingTableScaleZone(NkRingTableRow *rows, uint32 count, float32 stationMin, float32 stationMax,
									float32 widthFactor, float32 depthFactor);

		/**
		 * @brief Compte les faces qui ne regardent pas vers l'extérieur.
		 * @details Une face de bande est jugée contre la droite des centres de ses deux anneaux ; une face de coiffe,
		 *          contre le sens de l'axe à son bout.
		 * @param mesh Le maillage construit par NkRingTubeBuild.
		 * @param sections Les anneaux qui l'ont produit.
		 * @param count Le nombre d'anneaux.
		 * @return Le nombre de faces retournées (0 pour un tube juste) ; toutes les faces si les entrées ne
		 *         correspondent pas.
		 */
		uint32 NkRingTubeCountFlippedFaces(const NkRingTubeMesh &mesh, const NkRingSection *sections, uint32 count);

		/**
		 * @brief Verse le tube dans un maillage éditable (les quads restent des quads).
		 * @param mesh Le maillage du tube.
		 * @param out Reçoit le maillage éditable (reconstruit en entier).
		 * @return false si le tube est vide.
		 */
		bool NkRingTubeToEditMesh(const NkRingTubeMesh &mesh, NkEditMesh &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRINGTUBE_H__
