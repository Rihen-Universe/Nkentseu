/**
 * @file NkBenchVolumes.h
 * @brief Les bancs des volumes implicites dans le harnais : volumes fondus, tube d'anneaux, mannequin de contrôle.
 * @details Ces bancs sont des MODES À PART du harnais : ils ne posent aucune ligne dans la référence
 *          `editmesh_baseline.txt`, donc `--check` reste octet pour octet ce qu'il était.
 *            NKEditMeshHarness --volumes-implicites    -> sphère, col fondu, orbite, lentille, capsule, refus ;
 *                                                         puis le départ des sommets (NkBenchImplicitPlacement.cpp),
 *                                                         l'épaississement (NkBenchImplicitThickness.cpp), les nappes
 *                                                         d'une case, les bouts de loft arrondis et les grains isolés
 *                                                         (NkBenchImplicitSheets.cpp)
 *            NKEditMeshHarness --tube-anneaux          -> topologie, orientation, table qui régénère, refus
 *            NKEditMeshHarness --mannequin <recette.txt> <sortie.obj>
 *                                                      -> maille la recette de volumes et l'écrit en OBJ (quads) ;
 *                                                         une ligne `# retournee x y z` par face retournée. Les mots
 *                                                         de la recette (pas, depart, detente, nappes, reprise,
 *                                                         grains, `arrondi` des lofts, couches `^`) sont décrits
 *                                                         dans NkBenchImplicitVolume.cpp, au-dessus de ReadRecipe.
 *          Chaque mode rend 0 si tous ses critères sont verts, 1 sinon. Les contre-épreuves passent par
 *          NK_IMPLICIT_MUTE (la liste est dans NkImplicitVolume.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEDITMESHHARNESS_NKBENCHVOLUMES_H__
#define __NKENTSEU_NKEDITMESHHARNESS_NKBENCHVOLUMES_H__

#include "NKCore/NkTypes.h"

/**
 * @brief Lance le banc des volumes implicites (NkImplicitVolume), sur des formes synthétiques.
 * @return 0 si tous les critères sont verts, 1 sinon.
 */
nkentseu::int32 NkBenchImplicitVolumeRun();

/**
 * @brief Lance le banc du départ des sommets (centre, point moyen, erreur quadratique), dans `--volumes-implicites`.
 * @details Ses critères s'ajoutent aux compteurs de l'appelant ; ses mesures sans verdict s'affichent en lignes MESURE.
 * @param checks Le compteur des critères de l'appelant (augmenté d'un par critère).
 * @param failures Le compteur des critères rouges de l'appelant.
 */
void NkBenchImplicitPlacementRun(nkentseu::int32 &checks, nkentseu::int32 &failures);

/**
 * @brief Lance le banc de l'épaississement (une couche dans une région), dans `--volumes-implicites`.
 * @details Ses critères s'ajoutent aux compteurs de l'appelant.
 * @param checks Le compteur des critères de l'appelant (augmenté d'un par critère).
 * @param failures Le compteur des critères rouges de l'appelant.
 */
void NkBenchImplicitThicknessRun(nkentseu::int32 &checks, nkentseu::int32 &failures);

/**
 * @brief Lance le banc des nappes d'une case (fente plus fine qu'une case) et des bouts de loft arrondis, dans
 *        `--volumes-implicites`.
 * @details Ses critères s'ajoutent aux compteurs de l'appelant ; ses mesures par calage s'affichent en lignes MESURE.
 * @param checks Le compteur des critères de l'appelant (augmenté d'un par critère).
 * @param failures Le compteur des critères rouges de l'appelant.
 */
void NkBenchImplicitSheetsRun(nkentseu::int32 &checks, nkentseu::int32 &failures);

/**
 * @brief Lance le banc du tube d'anneaux (NkRingTube), sur des tables synthétiques.
 * @return 0 si tous les critères sont verts, 1 sinon.
 */
nkentseu::int32 NkBenchRingTubeRun();

/**
 * @brief Maille une recette de volumes fondus (le mannequin de contrôle) et l'écrit en OBJ.
 * @details La recette est la table de paramètres de la forme, en texte : une ligne par volume (`ellipsoide` ou
 *          `capsule`, précédé ou non de `miroir`), son opération (`+`, `-`, `&`), ses mesures, son fondu, sa région,
 *          et une ligne `pas h`. Voir `Applications/NKEditMeshHarness/mannequin_p1.txt`.
 * @param recipePath Le fichier de recette à lire.
 * @param objPath Le fichier OBJ à écrire (quads, un sommet par ligne `v`, une face par ligne `f`).
 * @return 0 si la recette est lue, que la surface est une variété fermée en quads, que chaque soustraction a creusé
 *         et que le fichier est écrit ; 1 sinon.
 */
nkentseu::int32 NkBenchMannequinExport(const char *recipePath, const char *objPath);

#endif // __NKENTSEU_NKEDITMESHHARNESS_NKBENCHVOLUMES_H__
