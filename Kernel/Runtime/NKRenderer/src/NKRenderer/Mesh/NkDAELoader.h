/**
 * @file NkDAELoader.h
 * @brief Le chargeur COLLADA (.dae) écrit sans la bibliothèque standard : géométrie lue dans un petit DOM XML,
 *        axe Z vers le haut converti en Y.
 * @details NKRenderer (Mesh/)
 *
 *          Loader COLLADA (.dae) from-scratch, zero-STL. XML.
 *            - Mini DOM XML interne (elements/attributs/texte/enfants).
 *            - library_geometries/geometry/mesh : sources (float_array + accessor stride),
 *              vertices (POSITION), triangles ET polylist (vcount -> fan). Inputs
 *              VERTEX/NORMAL/TEXCOORD avec offsets interleaves dans <p>.
 *            - asset/up_axis : Z_UP -> conversion vers Y_UP.
 *            - 1 sous-mesh par <triangles>/<polylist>.
 *
 *            - (02/01/2027) matieres : couleur, image, emission, brillance, opacite simple, relief (bump).
 *          NON supporte : skin/anim, library_visual_scenes
 *          (transforms de noeuds). Sortie : NkGLTFMeshData.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKDAELOADER_H__
#define __NKENTSEU_NKRENDERER_NKDAELOADER_H__
#include "NKRenderer/Mesh/NkGLTFLoader.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace renderer {
		/**
		 * @brief Charge un fichier COLLADA (.dae) dans le format de maillage commun.
		 * @param path Le chemin du fichier.
		 * @param out Reçoit le maillage.
		 * @return false si le fichier est introuvable ou vide, si son XML n'est pas du COLLADA, ou s'il n'a
		 *         aucune géométrie exploitable.
		 */
		bool LoadDAE(const NkString &path, NkGLTFMeshData &out);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKDAELOADER_H__
