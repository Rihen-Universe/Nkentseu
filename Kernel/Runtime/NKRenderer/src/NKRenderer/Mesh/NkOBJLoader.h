// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKOBJLOADER_H__
#define __NKENTSEU_NKRENDERER_NKOBJLOADER_H__
/**
 * @file NkOBJLoader.h
 * @brief Le chargeur Wavefront OBJ (avec .mtl) écrit sans la bibliothèque standard.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkOBJLoader.h — NKRenderer (Mesh/)
//
// Loader Wavefront OBJ (+ .mtl) from-scratch, zero-STL / NKMemory.
//
// Supporte :
//   - v / vt / vn (positions / texcoords / normales), indices 1-based ET
//     negatifs (relatifs). Faces triangles ET polygones (triangules en fan).
//   - Formes de corner : v, v/vt, v//vn, v/vt/vn.
//   - usemtl -> un sous-mesh par materiau ; mtllib -> parse le .mtl associe.
//   - .mtl : Kd (baseColor), d/Tr (alpha), Ns (-> roughness), Ke (emissive),
//     map_Kd (baseColor), map_Bump/bump/norm (normal), map_Ke (emissive).
//     Textures chargees via NKImage (relatif au dossier du .obj/.mtl).
//   - Deduplication des vertices (vi/ti/ni) via NkHashMap -> mesh indexe.
//   - Normales lissees calculees si aucune vn dans le fichier.
//
// Sortie : NkGLTFMeshData (format CPU commun). Champs skinning/nodes vides.
// V flippe (1-v) : OBJ a une origine UV bas-gauche, nos textures haut-gauche.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @brief Charge un fichier .obj dans le format de maillage commun.
		 * @param path Le chemin du fichier.
		 * @param out Reçoit le maillage.
		 * @return true si au moins un triangle est chargé ; false si le fichier est introuvable, vide ou sans
		 *         géométrie.
		 */
		bool LoadOBJ(const NkString &path, NkGLTFMeshData &out);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKOBJLOADER_H__
