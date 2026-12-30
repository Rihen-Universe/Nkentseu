// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKGLTFMATERIALBRIDGE_H__
#define __NKENTSEU_NKRENDERER_NKGLTFMATERIALBRIDGE_H__
/**
 * @file NkGLTFMaterialBridge.h
 * @brief Le pont entre les matériaux glTF décodés et le système de matériaux : une instance de matériau par
 *        matériau glTF, images envoyées en textures.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkGLTFMaterialBridge.h  — NKRenderer v5.0  (Mesh/)
//
// Pont entre les materiaux glTF decodes (NkGLTFMeshData::materials/images) et
// le systeme de materiaux du renderer (NkMaterialSystem). Produit un
// NkMatInstHandle par materiau glTF :
//   1. upload chaque image decodee (CPU RGBA8) en NkTexHandle via NkTextureLibrary
//   2. cree une NkMaterialInstance (template DefaultPBR)
//   3. applique factors PBR (albedo/metallic/roughness/emissive) + maps
//
// Zero-STL : conteneurs NKContainers, allocation via NkMaterialSystem.
// N'altere PAS NkMaterialSystem (API publique uniquement).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		class NkMaterialSystem;
		class NkTextureLibrary;

		// Resultat du pont : un NkMatInstHandle par materiau glTF (meme ordre
		// que NkGLTFMeshData::materials). Si un materiau echoue, son handle est
		// invalide (IsValid()==false) et l'appelant retombe sur le tint/PBR
		// par-drawcall.
		/**
		 * @brief Le résultat du pont : une instance de matériau par matériau glTF, dans l'ordre de
		 *        NkGLTFMeshData::materials, et les textures créées.
		 */
		struct NkGLTFMaterialSet {
				NkVector<NkMatInstHandle> instances; // 1 par materiau glTF
				NkVector<NkTexHandle> textures;		 // 1 par image glTF (debug/lifetime)

				// Retourne le handle d'instance pour l'index materiau glTF donne
				// (-1 ou hors borne -> handle invalide).
				/**
				 * @brief L'instance de matériau d'un matériau glTF.
				 * @param materialIndex L'indice du matériau glTF.
				 * @return La poignée de l'instance ; une poignée nulle si l'indice vaut -1 ou sort des bornes.
				 */
				NkMatInstHandle InstanceForMaterial(int32 materialIndex) const {
					if (materialIndex < 0 || (uint32)materialIndex >= instances.Size())
						return NkMatInstHandle::Null();
					return instances[(uint32)materialIndex];
				}
		};

		// Construit les NkMaterialInstance + textures depuis les donnees glTF.
		// matSys / texLib doivent etre valides (issus du renderer). `data` reste
		// const : on ne lit que materials/images.
		// Retourne true si au moins un materiau a ete cree (false si aucun
		// materiau dans le glTF — l'appelant utilise alors le PBR par-drawcall).
		/**
		 * @brief Construit les instances de matériau et les textures depuis les données glTF.
		 * @param data Le modèle glTF ; seuls ses matériaux et ses images sont lus.
		 * @param matSys Le système de matériaux du renderer (valide).
		 * @param texLib La bibliothèque de textures du renderer (valide).
		 * @param out Reçoit les instances et les textures.
		 * @return true si au moins un matériau est créé ; false si `matSys` ou `texLib` est nul, si le glTF
		 *         n'a aucun matériau, ou si aucun ne se crée (l'appelant utilise alors le PBR par dessin).
		 */
		bool BuildGLTFMaterials(const NkGLTFMeshData &data, NkMaterialSystem *matSys, NkTextureLibrary *texLib,
								NkGLTFMaterialSet &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKGLTFMATERIALBRIDGE_H__
