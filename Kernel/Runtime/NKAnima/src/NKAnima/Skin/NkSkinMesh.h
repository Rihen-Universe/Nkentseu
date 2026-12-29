#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSKINMESH_H__
#define __NKENTSEU_NKANIMA_NKSKINMESH_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Skin/ — la PEAU : le maillage qu'un squelette deforme, ses poids (automatiques et peints).
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Skin/NkSkinMesh.h
// DESCRIPTION: le maillage de la peau, vu par les calculs du rig : positions de
//   repos, triangles, et ce qu'on en DERIVE une fois (sommets soudes, voisins,
//   miroir X, normales, dedans/dehors).
//
// ⚠️ LES SOMMETS SONT SOUDES AVANT TOUT CALCUL DE VOISINAGE. Un maillage glTF
//    DOUBLE ses sommets le long des coutures d'UV (meme position, deux indices).
//    Sans soudure, la diffusion de chaleur s'arrete net a chaque couture -- deux
//    moities de bras recevraient des poids differents. Chaque sommet a donc un
//    REPRESENTANT (`rep`) ; les calculs se font sur les representants et se
//    recopient sur leurs doubles.
//
// Aucun format, aucun GPU : NKAnima ne connait que Foundation.
// -----------------------------------------------------------------------------

/**
 * @file NkSkinMesh.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le maillage de la peau vu par les calculs du rig : positions de repos, triangles, et ce qu'on en dérive une
 *        fois (soudure, voisins, miroir X, normales, dedans ou dehors).
 * @ingroup NKAnima
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le maillage de la peau : positions de repos, triangles et données dérivées.
		 * Les sommets sont soudés avant tout calcul de voisinage : un maillage glTF double ses sommets le long des
		 * coutures d'UV, et la diffusion de chaleur s'arrêterait net à chaque couture. Chaque sommet a un représentant
		 * (`rep`) ; les calculs se font sur les représentants et se recopient sur leurs doubles.
		 * @ingroup NKAnima
		 */
		struct NkSkinMesh {
				NkVector<math::NkVec3f> positions; ///< repos, espace modele
				NkVector<math::NkVec3f> normals;   ///< (ComputeNormals)
				NkVector<uint32> indices;		   ///< triangles

				// ── Derive (BuildTopology) ─────────────────────────────────────────
				NkVector<uint32> rep;	   ///< sommet -> indice (dans `soudes`) de son representant
				NkVector<uint32> welded;   ///< un sommet par position distincte
				NkVector<uint32> adjStart; ///< voisins (CSR) : adj[adjStart[r] .. adjStart[r+1])
				NkVector<uint32> adj;	   ///< indices dans `soudes`
				NkVector<int32> mirror;	   ///< sommet -> son miroir X (-1 : aucun) (BuildMirror)
				math::NkVec3f bmin{0.f, 0.f, 0.f}, bmax{0.f, 0.f, 0.f};

				/**
				 * @brief Le nombre de sommets.
				 * @return La taille de `positions`.
				 */
				uint32 VertexCount() const {
					return (uint32)positions.Size();
				}

				/**
				 * @brief Le nombre de triangles.
				 * @return La taille de `indices` divisée par 3.
				 */
				uint32 TriangleCount() const {
					return (uint32)indices.Size() / 3u;
				}

				/**
				 * @brief La diagonale de la boîte englobante.
				 * @return La distance de `bmin` à `bmax`, dans l'unité du modèle ; 0 avant BuildTopology.
				 */
				float32 Diagonal() const;
				/**
				 * @brief Soude, construit les voisins et la boite. A rappeler si la topologie change.
				 */
				void BuildTopology();
				/**
				 * @brief Le miroir X de chaque sommet (plan x = 0), rangé dans `mirror`.
				 * @param tol La tolérance de position, dans l'unité du modèle ; 0 pour 0,2 % de la diagonale.
				 * @return Le nombre de sommets appariés.
				 */
				uint32 BuildMirror(float32 tol = 0.f);
				/**
				 * @brief Normales lissees (ponderees par l'aire), communes aux sommets soudes.
				 */
				void ComputeNormals();
				/**
				 * @brief Normales lissées et pondérées par l'aire, sur des tableaux quelconques.
				 * @param pos Les positions des sommets.
				 * @param n Le nombre de sommets.
				 * @param idx Les indices des triangles.
				 * @param nIdx Le nombre d'indices (3 par triangle) ; un triangle qui cite un sommet hors de [0, n) est
				 * ignoré.
				 * @param rep Optionnel (nullptr) : le représentant de chaque sommet ; s'il a `n` entrées, les sommets
				 * soudés partagent la même normale.
				 * @param out Reçoit `n` normales unitaires (redimensionné).
				 */
				static void ComputeNormals(const math::NkVec3f *pos, uint32 n, const uint32 *idx, uint32 nIdx,
										   const NkVector<uint32> *rep, NkVector<math::NkVec3f> &out);
				/**
				 * @brief Le point est-il dans le volume fermé ? Parité de rayons sur trois axes, au vote à la majorité
				 * : un rayon qui frôle une arête ne décide pas seul.
				 * @param p Le point, dans l'espace du modèle.
				 * @return true si le point est dedans.
				 */
				bool Contains(const math::NkVec3f &p) const;
				/**
				 * @brief Le milieu du volume sous un rayon `o + t d` : pour poser un os au centre du bras, pas sur sa
				 * peau. Le rayon entre au premier impact et sort au suivant ; le résultat est le milieu des deux. Avec
				 * un seul impact (maillage ouvert), c'est ce point.
				 * @param o L'origine du rayon, dans l'espace du modèle.
				 * @param d La direction du rayon.
				 * @param out Reçoit le milieu.
				 * @param thickness Optionnel (nullptr) : reçoit la distance entre l'entrée et la sortie.
				 * @return false si le rayon manque tout.
				 */
				bool RayVolumeMiddle(const math::NkVec3f &o, const math::NkVec3f &d, math::NkVec3f &out,
									 float32 *thickness = nullptr) const;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSKINMESH_H__
