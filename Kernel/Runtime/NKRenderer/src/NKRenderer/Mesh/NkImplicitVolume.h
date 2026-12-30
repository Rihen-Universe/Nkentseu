/**
 * @file NkImplicitVolume.h
 * @brief Un modeleur par volumes implicites : capsules et ellipsoïdes fondus, maillés en quads sur f = 0.
 * @details Lot P1 du plan « chaîne de personnage » (geste 1). Une forme se décrit par une LISTE de volumes simples,
 *          appliqués dans l'ordre : chacun s'unit à ce qui précède, s'en soustrait ou s'y intersecte, avec son propre
 *          rayon de fondu. Le champ f est négatif dedans, positif dehors, et vaut une distance (approchée) près de
 *          la surface. C'est ce qui donne une peau continue : une épaule, un cou et un tronc deviennent une seule
 *          surface, et un détail (un nez, une orbite) s'ajoute au champ, jamais à la topologie.
 *
 *          Le fondu est l'union lisse polynomiale : pour deux distances a et b et un rayon k,
 *            h = max(k - |a - b|, 0) / k ; union = min(a, b) - h * h * k / 4.
 *          La soustraction est l'intersection lisse avec l'opposé ; l'intersection lisse est l'opposé de l'union
 *          des opposés. Loi mesurée par le banc : deux sphères de rayon R dont les centres sont distants de D,
 *          fondues avec k, ont un col de rayon sqrt((R + k / 4)^2 - D^2 / 4).
 *
 *          Le maillage : une grille de pas h ; une case traversée par la surface porte UN sommet ; une arête de
 *          grille traversée donne UN quad entre les quatre cases qui la bordent (contour dual : 100 % de quads).
 *          Le sommet part du centre de sa case, puis il est REPROJETÉ sur f = 0 par des pas de Newton le long du
 *          gradient ; une détente tangente régularise ensuite les quads, chaque passe suivie d'une reprojection.
 *
 *          Chaque sommet porte la RÉGION du volume qui le domine (le plus proche parmi ceux qui ajoutent de la
 *          matière) : de quoi peindre, peser ou sélectionner par pièce sans rien redessiner.
 *
 *          Contre-épreuves (variable NK_IMPLICIT_MUTE, lue à chaque maillage ou évaluation) :
 *            1 = la reprojection est coupée (les sommets restent au centre de leur case) ;
 *            2 = tous les rayons de fondu valent 0 (les raccords deviennent des arêtes vives) ;
 *            3 = les soustractions sont ignorées (rien n'est creusé).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__
#define __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__

#include "NKRenderer/Mesh/NkEditMesh.h"

namespace nkentseu {
	namespace renderer {

		/** @brief La forme d'un volume simple. */
		enum class NkImplicitShape : uint32 {
			NK_ImplicitShape_Capsule = 0,  ///< Un segment épaissi, d'un rayon à chaque bout (une sphère si a = b).
			NK_ImplicitShape_Ellipsoid = 1 ///< Un ellipsoïde de trois demi-axes, orienté par son repère.
		};

		/** @brief Comment un volume se combine à ce qui le précède dans la liste. */
		enum class NkImplicitOperation : uint32 {
			NK_ImplicitOperation_Union = 0,	   ///< Ajoute de la matière.
			NK_ImplicitOperation_Subtract = 1, ///< Creuse (une orbite, une bouche).
			NK_ImplicitOperation_Intersect = 2 ///< Ne garde que la partie commune.
		};

		/** @brief Un volume simple, sa combinaison et son fondu. */
		struct NkImplicitPrimitive {
				/** @brief La forme. */
				NkImplicitShape shape = NkImplicitShape::NK_ImplicitShape_Capsule;
				/** @brief La combinaison avec ce qui précède (le premier volume de la liste est toujours une union). */
				NkImplicitOperation operation = NkImplicitOperation::NK_ImplicitOperation_Union;
				/** @brief Capsule : le premier bout. Ellipsoïde : le centre. */
				NkVec3f a = {0.f, 0.f, 0.f};
				/** @brief Capsule : le second bout. Ellipsoïde : inutilisé. */
				NkVec3f b = {0.f, 0.f, 0.f};
				/** @brief Capsule : le rayon au premier bout. */
				float32 radiusA = 1.f;
				/** @brief Capsule : le rayon au second bout. */
				float32 radiusB = 1.f;
				/** @brief Ellipsoïde : les trois axes du repère (rendus unitaires à l'évaluation). */
				NkVec3f axes[3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};
				/** @brief Ellipsoïde : les trois demi-axes, dans l'ordre de `axes`. */
				NkVec3f halfAxes = {1.f, 1.f, 1.f};
				/** @brief Le rayon de fondu k avec ce qui précède, en unités monde (0 = raccord vif). */
				float32 blend = 0.f;
				/** @brief La région portée par les sommets que ce volume domine. */
				uint32 region = 0u;
		};

		/** @brief Une forme : la liste ordonnée de ses volumes. */
		struct NkImplicitVolume {
				/** @brief Les volumes, appliqués du premier au dernier. */
				NkVector<NkImplicitPrimitive> primitives;
		};

		/** @brief Les réglages du maillage d'un champ. */
		struct NkImplicitMeshParams {
				/** @brief Le pas h de la grille, en unités monde. */
				float32 cellSize = 0.05f;
				/** @brief Le nombre de pas de Newton de chaque reprojection. */
				uint32 projectionSteps = 6u;
				/** @brief Le nombre de passes de détente tangente (chacune suivie d'une reprojection). */
				uint32 relaxPasses = 2u;
				/** @brief Le plafond du nombre de nœuds de la grille (un pas trop fin est refusé, pas tronqué). */
				uint32 maxGridNodes = 16000000u;
		};

		/** @brief Le maillage d'un champ : des positions, des quads, une région par sommet. */
		struct NkImplicitMesh {
				/** @brief Les sommets, sur f = 0. */
				NkVector<NkVec3f> positions;
				/** @brief Les quads, quatre indices par face, tournés vers l'extérieur (vers f > 0). */
				NkVector<uint32> quads;
				/** @brief La région de chaque sommet. */
				NkVector<uint32> regions;
				/** @brief Le pas de grille qui a servi. */
				float32 cellSize = 0.f;
		};

		/**
		 * @brief Évalue le champ en un point.
		 * @param volume La forme.
		 * @param p Le point, en coordonnées monde.
		 * @param region Reçoit, s'il est donné, la région du volume d'ajout le plus proche de p.
		 * @return f(p) : négatif dedans, positif dehors ; un grand positif si la liste est vide.
		 */
		float32 NkImplicitEvaluate(const NkImplicitVolume &volume, const NkVec3f &p, uint32 *region = nullptr);

		/**
		 * @brief Le gradient du champ en un point, par différences centrées.
		 * @param volume La forme.
		 * @param p Le point.
		 * @param step Le demi-écart des différences, en unités monde.
		 * @return Le gradient (non unitaire).
		 */
		NkVec3f NkImplicitGradient(const NkImplicitVolume &volume, const NkVec3f &p, float32 step);

		/**
		 * @brief L'union lisse polynomiale de deux distances.
		 * @param a La première distance.
		 * @param b La seconde distance.
		 * @param k Le rayon de fondu (0 ou moins : le minimum exact).
		 * @return La distance de l'union fondue.
		 */
		float32 NkImplicitSmoothUnion(float32 a, float32 b, float32 k);

		/**
		 * @brief La boîte englobante de la forme, fondus compris.
		 * @param volume La forme.
		 * @param boundsMin Reçoit le coin minimal.
		 * @param boundsMax Reçoit le coin maximal.
		 * @return false si la forme n'a aucun volume d'ajout.
		 */
		bool NkImplicitBounds(const NkImplicitVolume &volume, NkVec3f &boundsMin, NkVec3f &boundsMax);

		/**
		 * @brief Maille la surface f = 0 en quads, sommets reprojetés puis détendus.
		 * @param volume La forme.
		 * @param params Les réglages (pas, reprojection, détente).
		 * @param out Reçoit le maillage (vidé d'abord).
		 * @param why Reçoit le refus nommé.
		 * @param cap La capacité de `why`, en octets.
		 * @return false avec un refus nommé : forme vide, volume dégénéré (rayon ou demi-axe nul, repère aplati), pas
		 *         nul, grille au-delà du plafond, surface absente.
		 */
		bool NkImplicitBuildMesh(const NkImplicitVolume &volume, const NkImplicitMeshParams &params,
								 NkImplicitMesh &out, char *why, uint32 cap);

		/**
		 * @brief Verse le maillage du champ dans un maillage éditable (les quads restent des quads).
		 * @param mesh Le maillage du champ.
		 * @param out Reçoit le maillage éditable (reconstruit en entier).
		 * @return false si le maillage est vide.
		 */
		bool NkImplicitMeshToEditMesh(const NkImplicitMesh &mesh, NkEditMesh &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIMPLICITVOLUME_H__
