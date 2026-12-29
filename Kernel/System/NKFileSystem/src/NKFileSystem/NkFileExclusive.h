// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFileExclusive.h
// =============================================================================
// Description :
//   CRÉER UN FICHIER SEULEMENT SI SON NOM EST LIBRE (11/12/2026).
//
// La brique des verrous par fichier : prendre une tâche, réserver un nom. De plusieurs processus qui tentent en même
// temps de créer le même nom, un seul réussit, et le système le garantit en une seule opération :
//   - Windows : CreateFileW(..., CREATE_NEW, ...) ;
//   - POSIX (Linux, macOS, Android, HarmonyOS) : open(..., O_CREAT | O_EXCL, ...).
// Un « test d'existence, puis écriture » ne le garantit PAS : deux processus peuvent voir le nom libre ensemble, et
// croire tous deux l'avoir pris. C'est exactement la contre-épreuve des bancs : NK_FS_MUTATION=exclusif-non-atomique.
//
// Limites, écrites pour ne pas être découvertes : un partage réseau ancien (NFS v2) ne garantit pas O_EXCL ; un
// dossier synchronisé entre deux machines (OneDrive, git) ne rend pas la création atomique ENTRE ces machines.
//
// En-tête à part (et non une méthode de NkFile) : NkFile.h est lu par des centaines de fichiers du moteur ; le
// toucher forcerait leur recompilation chez tous ceux qui construisent.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#pragma once

#ifndef NKENTSEU_FILESYSTEM_NKFILEEXCLUSIVE_H
#define NKENTSEU_FILESYSTEM_NKFILEEXCLUSIVE_H

#include "NKFileSystem/NkFileSystemApi.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {

	/**
	 * @enum NkCreateExclusiveResult
	 * @brief Résultat de NkFileCreateExclusive.
	 */
	enum class NkCreateExclusiveResult {
		NK_CreateExclusiveResult_Created,		   ///< Le nom était libre : le fichier est créé et le contenu écrit
		NK_CreateExclusiveResult_Already_Exists, ///< Le nom était pris (fichier ou dossier) : rien n'est touché
		NK_CreateExclusiveResult_Failed		   ///< Autre échec (dossier parent absent, droits, disque plein) : rien ne reste
	};

	/**
	 * @fn NkFileCreateExclusive
	 * @brief Crée `path` SEULEMENT si ce nom est libre, puis y écrit `size` octets tels quels (aucune conversion de fin
	 * de ligne). Atomique entre processus d'une même machine : de plusieurs appels simultanés sur le même nom, un seul
	 *        rend NK_CREATED.
	 * @param path Chemin UTF-8 du fichier à créer ; son dossier doit exister
	 * @param data Octets à écrire (peut être nul si size vaut 0)
	 * @param size Nombre d'octets
	 * @return NK_CREATED, NK_CreateExclusiveResult_Already_Exists (rien n'est touché) ou NK_CreateExclusiveResult_Failed (rien ne reste ; aussi rendu si `path` est
	 * nul ou vide, ou si `data` est nul avec `size` > 0)
	 * @note Si l'écriture échoue après la création, le fichier que CET appel vient de créer est retiré (il n'a jamais
	 *       contenu que des octets partiels de cet appel) et le résultat est NK_CreateExclusiveResult_Failed.
	 */
	NKENTSEU_FILESYSTEM_API NkCreateExclusiveResult NkFileCreateExclusive(const char *path, const void *data,
																		  usize size);

	/**
	 * @fn NkFileExclusiveMutation
	 * @brief Vrai si la contre-épreuve des bancs est active (NK_FS_MUTATION=exclusif-non-atomique), lue une fois.
	 * @return true si la mutation est demandée par l'environnement
	 */
	NKENTSEU_FILESYSTEM_API bool NkFileExclusiveMutation();

} // namespace nkentseu

#endif // NKENTSEU_FILESYSTEM_NKFILEEXCLUSIVE_H
