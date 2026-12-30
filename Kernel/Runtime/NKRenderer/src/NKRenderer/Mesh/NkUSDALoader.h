// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKUSDALOADER_H__
#define __NKENTSEU_NKRENDERER_NKUSDALOADER_H__
/**
 * @file NkUSDALoader.h
 * @brief Le chargeur USD texte (.usda) écrit sans la bibliothèque standard : maillages, normales et coordonnées
 *        de texture, polygones triangulés en éventail.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkUSDALoader.h — NKRenderer (Mesh/)
//
// Loader USD ASCII (.usda / .usd texte) from-scratch, zero-STL.
//   - def Mesh "..." { points / faceVertexIndices / faceVertexCounts /
//     normals / primvars:st }. Polygones (counts) triangules en fan.
//   - Normales & UV : per-point (count==points) OU faceVarying (count==corners),
//     detecte par la taille. Sinon normales recalculees.
//   - upAxis (metadata header) : "Z" -> conversion vers Y.
//
// NON supporte : USDC/USDZ binaire (crate), references/payloads, transforms de
// Xform parents, materiaux. Sortie : NkGLTFMeshData.
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {
		/**
		 * @brief Charge un fichier USD texte (.usda) dans le format de maillage commun.
		 * @param path Le chemin du fichier.
		 * @param out Reçoit le maillage.
		 * @return false si le fichier est introuvable ou vide, s'il ne commence pas par « #usda » (le binaire
		 *         USDC n'est pas pris en charge) ou s'il n'a aucune géométrie.
		 */
		bool LoadUSDA(const NkString &path, NkGLTFMeshData &out);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKUSDALOADER_H__
