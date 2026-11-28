// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/src/NKCharacterStudio/NkCsLissage.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE LISSAGE PAR-DESSUS LA CAGE (NKCharacter Studio, 25/11/2026, nkcharacter-visage-2)
// =============================================================================
//  Rodolf (25/11) : « pourquoi ces cassures ? Les sommets doivent etre lisses, comme si on avait fait une subdivision
//  de surface dans Blender ». Les reglages deforment la CAGE (la topologie de la base, inchangee) ; la subdivision
//  Catmull-Clark vient PAR-DESSUS, comme le modificateur de Blender : non destructive (la cage reste ecrite telle
//  quelle) et fonction de la seule cage deformee (deformer puis subdiviser = subdiviser la cage deformee, au bit).
//  Rien de neuf pour la subdivision : NkEditMesh::SubdivideCatmullClark (NKRenderer), appele tel quel. Ce fichier ne
//  fait que lire l'OBJ de la cage (positions et faces), appeler la subdivision, calculer les normales LISSEES (somme,
//  ponderee par l'aire, des normales des faces autour de chaque sommet) et ecrire l'OBJ (v, vn, f).
// -----------------------------------------------------------------------------
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace studio {

		/// `--subdiviser <cage.obj> <sortie.obj> <niveaux>` : 0 si la sortie est ecrite, 2 sinon (cage illisible,
		/// indice de face hors des sommets, subdivision impossible).
		int32 NkCsSubdiviser(const char *cage, const char *sortie, uint32 niveaux);

	} // namespace studio
} // namespace nkentseu
