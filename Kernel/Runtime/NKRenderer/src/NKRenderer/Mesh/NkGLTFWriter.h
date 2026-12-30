/**
 * @file NkGLTFWriter.h
 * @brief L'écrivain glTF 2.0 binaire (.glb), le pendant de NkGLTFLoader : maillage riggé, poids et formes.
 * @details Jusqu'au 2026-10-02 le depot LISAIT le glTF et ne l'ECRIVAIT pas (Noge le
 *          notait : « aucun ecrivain glTF/GLB n'existe »). Le rig 3D de NkAnimaEditor
 *          en a besoin : un maillage rigge, ses poids et ses FORMES (morph targets)
 *          doivent repartir vers Blender, Unreal, Unity ou le jeu.
 *
 *          Ce qu'il ecrit : UN maillage (positions, normales, UV facultatives,
 *          triangles), un materiau (couleur de base), la PEAU (joints, poids, matrices
 *          de liaison inverses, la hierarchie des joints en matrices locales), et les
 *          CIBLES DE MORPH (deltas de position, et de normale si fournis) avec leurs
 *          noms dans `mesh.extras.targetNames` (la convention de Blender, relue par
 *          NkGLTFLoader) et leurs poids par defaut.
 *
 *          Ce qu'il n'ecrit PAS (encore) : les animations. (22/11/2026) Il ecrit
 *          desormais des MAILLAGES DE PLUS sous la meme peau, chacun avec son materiau
 *          et une texture de couleur PNG facultative (NkGLTFWritePart). Un fichier ecrit
 *          ici se relit par LoadGLTF -- c'est le banc.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKGLTFWRITER_H__
#define __NKENTSEU_NKRENDERER_NKGLTFWRITER_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Une forme clé à écrire : son nom, un écart de position par sommet, des écarts de normale
		 *        facultatifs et son poids par défaut.
		 */
		struct NkGLTFWriteMorph {
				NkString name; ///< Nom de la forme clé.
				const math::NkVec3f *dPos = nullptr;	///< un delta par sommet (obligatoire)
				const math::NkVec3f *dNormal = nullptr; ///< facultatif
				float32 defaultWeight = 0.f; ///< Poids par défaut.
		};

		/**
		 * @brief (22/11/2026, nkavatar-p4) UN MAILLAGE DE PLUS, sous la MEME peau que le maillage principal.
		 *
		 * Son noeud, son materiau, sa texture de couleur facultative (un PNG, embarque tel quel dans le .glb).
		 * Les yeux, les dents, la langue, les sourcils et les cils d'un personnage (NKAvatar) : « les yeux
		 * exportes dans le .glb ». Sans parties, le fichier est celui d'avant, octet pour octet.
		 */
		struct NkGLTFWritePart {
				NkString name = NkString("Partie"); ///< Nom de la partie.
				const math::NkVec3f *positions = nullptr; ///< Positions des sommets.
				const math::NkVec3f *normals = nullptr; ///< facultatif
				const math::NkVec2f *uvs = nullptr;		///< facultatif (obligatoire avec une texture)
				uint32 vertexCount = 0; ///< Nombre de sommets.
				const uint32 *indices = nullptr; ///< Indices.
				uint32 indexCount = 0; ///< Nombre d'indices.
				float32 baseColor[4] = {0.8f, 0.8f, 0.8f, 1.f}; ///< Couleur de base.
				float32 roughness = 0.6f; ///< Rugosité.
				const float32 *joints4 = nullptr; ///< facultatif : 4 indices de joints de la peau principale par sommet
				const float32 *weights4 = nullptr; ///< 4 poids par sommet
				NkString baseColorPng;	 ///< facultatif : le chemin d'un PNG (sa couche alpha compte si alphaBlend)
				bool alphaBlend = false; ///< alphaMode BLEND (des cartes de poils)
				bool doubleSided = false; ///< Vrai pour afficher les deux faces.
		};

		/**
		 * @brief La description du .glb à écrire : le maillage principal, sa peau, ses formes clés et les
		 *        maillages de plus.
		 */
		struct NkGLTFWriteDesc {
				NkString name = NkString("Maillage"); ///< Nom du maillage.
				const math::NkVec3f *positions = nullptr; ///< Positions des sommets.
				const math::NkVec3f *normals = nullptr; ///< facultatif
				const math::NkVec2f *uvs = nullptr;		///< facultatif
				uint32 vertexCount = 0; ///< Nombre de sommets.
				const uint32 *indices = nullptr; ///< Indices.
				uint32 indexCount = 0; ///< Nombre d'indices.
				float32 baseColor[4] = {0.8f, 0.8f, 0.8f, 1.f}; ///< Couleur de base.
				float32 roughness = 0.6f; ///< Rugosité.
				/// @brief (07/12/2026) Les indices suivent L'ENROULEMENT DU DEPOT (celui que
				/// LoadGLTF produit en echangeant les deux derniers indices de chaque triangle, voir
				/// NkGLTFLoader.cpp) : l'ecrivain les rend alors a la norme glTF (CCW vu de dehors), et un
				/// fichier lu puis reecrit garde l'ordre de ses triangles. Faux par defaut : les appelants
				/// qui n'ont pas mesure leur enroulement (NKAvatar) ne changent pas. Contre-epreuve :
				/// NK_EXPORT_GLTF_SANS_ENROULEMENT=1 ecrit les indices tels quels (l'export d'avant).
				/// Vaut pour le maillage principal seulement, pas pour les parties (NkGLTFWritePart).
				bool repositoryWinding = false;

				/// @brief ── La peau (facultative : jointCount = 0 -> maillage statique) ──
				uint32 jointCount = 0;
				const math::NkMat4f *jointWorld = nullptr; ///< repos, monde (les noeuds en derivent leur local)
				const int32 *jointParent = nullptr;		   ///< -1 = racine
				const NkString *jointNames = nullptr;	   ///< facultatif
				/// @brief (08/12/2026, K4) FACULTATIF : les OS DE TORSION, un par joint. Un joint dont la
				/// source n'est pas vide recoit `extras.twistSource` (le nom de l'os suivi) et `extras.twistFraction`
				/// (la part f de sa torsion) dans son noeud glTF ; relus par ParseGLTFNodes (NkGLTFNode). Hors du
				/// chemin de rendu. Contre-epreuve : NK_EXPORT_GLTF_SANS_TORSION=1 n'ecrit pas ces extras.
				const NkString *jointTwistSource = nullptr;
				const float32 *jointTwistFraction = nullptr; ///< Part de torsion reportée, par os.
				/// @brief (08/12/2026) FACULTATIF : les OS D'AIDE, un par joint. Un joint dont la source
				/// n'est pas vide recoit `extras.swingSource` et `extras.swingFraction` ; sinon rien ne s'ecrit (au
				/// bit).
				const NkString *jointSwingSource = nullptr;
				const float32 *jointSwingFraction = nullptr; ///< Part de basculement reportée, par os.
				const math::NkMat4f *inverseBind = nullptr; ///< facultatif : sinon inverse(jointWorld)
				const float32 *joints4 = nullptr;			///< 4 indices par sommet (flottants, comme NkVertexSkinned)
				const float32 *weights4 = nullptr;			///< 4 poids par sommet
				/// @brief (08/12/2026) FACULTATIF : les influences 5 a 8 (JOINTS_1, WEIGHTS_1, permis
				/// par glTF). Si un sommet en a une non nulle, l'ecrivain ecrit le second jeu et normalise les 8
				/// ensemble ; sinon rien ne change. Les 4 premieres doivent etre les plus fortes (le chargeur
				/// renormalise JOINTS_0 seul pour le GPU). Contre-epreuve : NK_EXPORT_GLTF_4_INFLUENCES=1
				/// ignore ce second jeu (l'export d'avant : les 4 premieres, renormalisees).
				const float32 *joints4b = nullptr;
				const float32 *weights4b = nullptr; ///< Poids des quatre influences supplémentaires.

				// ── Les formes ───────────────────────────────────────────────────
				NkVector<NkGLTFWriteMorph> morphs; ///< Les formes clés.

				// ── (22/11/2026) Les maillages de plus, sous la meme peau ─────────
				NkVector<NkGLTFWritePart> parts; ///< Les parties du maillage.
		};

		/**
		 * @brief Ecrit un .glb.
		 * @param path Le chemin du fichier à écrire.
		 * @param d Ce qu'il faut écrire.
		 * @param why Reçoit la raison si rien n'est écrit (peut être nul).
		 * @return Faux si rien n'est ecrit.
		 */
		bool NkWriteGLB(const NkString &path, const NkGLTFWriteDesc &d, NkString *why = nullptr);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKGLTFWRITER_H__
