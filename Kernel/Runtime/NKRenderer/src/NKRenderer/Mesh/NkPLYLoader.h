#pragma once
/**
 * @file NkPLYLoader.h
 * @brief Le chargeur PLY (Stanford), texte et binaire petit-boutiste, écrit sans la bibliothèque standard.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkPLYLoader.h — NKRenderer (Mesh/)
//
// Loader PLY (Stanford polygon) from-scratch, zero-STL.
//   - format ascii 1.0 ET binary_little_endian 1.0.
//   - element vertex : x/y/z (pos), nx/ny/nz (normales), red/green/blue/alpha
//     (couleur, uchar 0-255 ou float 0-1), s/t | u/v | texture_u/texture_v (UV).
//   - element face : property list (vertex_indices) -> triangulation en fan.
//   - Normales recalculees si absentes.
//
// Sortie : NkGLTFMeshData (un sous-mesh, materiau -1). big_endian non supporte.
// Auteur : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {
		bool LoadPLY(const NkString &path, NkGLTFMeshData &out);
	}
} // namespace nkentseu
