// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSTLLOADER_H__
#define __NKENTSEU_NKRENDERER_NKSTLLOADER_H__
/**
 * @file NkSTLLoader.h
 * @brief Le chargeur STL, binaire et texte, écrit sans la bibliothèque standard.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkSTLLoader.h — NKRenderer (Mesh/)
//
// Loader STL (stereolithography) from-scratch, zero-STL.
//   - Binaire : header 80o + uint32 nbTriangles + N x (normale 3f + 3 sommets
//     3f + attribut u16). Detection par taille (84 + 50*N).
//   - ASCII : solid/facet normal/outer loop/vertex/endloop/endfacet/endsolid.
//   - Pas d'UV ni de materiau (le format n'en a pas). Normale de face fournie ;
//     recalculee si nulle. 3 sommets par triangle (pas de partage), indices
//     sequentiels.
//
// Sortie : NkGLTFMeshData (un seul sous-mesh, materiau -1).
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {
		/**
		 * @brief Charge un fichier .stl dans le format de maillage commun.
		 * @param path Le chemin du fichier.
		 * @param out Reçoit le maillage.
		 * @return false si le fichier est introuvable, vide ou sans géométrie.
		 */
		bool LoadSTL(const NkString &path, NkGLTFMeshData &out);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSTLLOADER_H__
