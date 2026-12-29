// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKSL_NKSLBYTECODEIO_H__
#define __NKENTSEU_NKSL_NKSLBYTECODEIO_H__
/**
 * @file NkSLByteCodeIO.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Enregistrer et relire le bytecode NkSL (fichiers .nkbc).
 * @ingroup NKSL
 *
 * Transforme un NkSLByteProgram en suite d'octets (et inversement), pour le STOCKER dans un fichier `.nkbc`, le
 * LIVRER comme ressource, puis le CHARGER et l'EXÉCUTER avec NkSLVM, sans recompiler ni outil de compilation.
 *
 *   compiler NkSL -> NkSLByteProgram -> NkSLByteCodeSerialize -> fichier .nkbc
 *   fichier .nkbc -> NkSLByteCodeDeserialize -> NkSLByteProgram -> NkSLVM::Execute
 *
 * Format : « NKBC » + version + étage + tables (code, constantes, entrées, sorties, uniformes, échantillonneurs,
 * blocs d'uniformes). Toujours écrit en petit-boutiste, quelle que soit la plateforme.
 */
#include "NKSL/VM/NkSLByteCode.h"

namespace nkentseu {

	/**
	 * @fn NkSLByteCodeSerialize
	 * @brief Écrit `prog` en octets.
	 * @param prog Le programme à enregistrer.
	 * @param out  Reçoit les octets ; vidé d'abord.
	 * @return true (l'écriture en mémoire ne peut pas échouer).
	 * @ingroup NKSL
	 */
	bool NkSLByteCodeSerialize(const NkSLByteProgram &prog, NkVector<uint8> &out);

	/**
	 * @fn NkSLByteCodeDeserialize
	 * @brief Relit un programme depuis des octets écrits par NkSLByteCodeSerialize.
	 * @param data Début des octets.
	 * @param size Nombre d'octets lisibles à partir de `data`.
	 * @param prog Reçoit le programme (remis à zéro avant la lecture).
	 * @return false si la signature ou la version ne correspondent pas, ou si les octets s'arrêtent trop tôt.
	 * @ingroup NKSL
	 */
	bool NkSLByteCodeDeserialize(const uint8 *data, usize size, NkSLByteProgram &prog);

	/**
	 * @fn NkSLByteCodeSaveFile
	 * @brief Enregistre `prog` dans un fichier .nkbc (par NKFileSystem).
	 * @param prog Le programme à enregistrer.
	 * @param path Chemin du fichier, écrasé s'il existe.
	 * @return false si le fichier ne s'ouvre pas ou si l'écriture est incomplète.
	 * @ingroup NKSL
	 */
	bool NkSLByteCodeSaveFile(const NkSLByteProgram &prog, const char *path);

	/**
	 * @fn NkSLByteCodeLoadFile
	 * @brief Charge un programme depuis un fichier .nkbc.
	 * @param path Chemin du fichier.
	 * @param prog Reçoit le programme.
	 * @return false si le fichier ne s'ouvre pas, est vide, se lit mal ou n'est pas un .nkbc valide.
	 * @ingroup NKSL
	 */
	bool NkSLByteCodeLoadFile(const char *path, NkSLByteProgram &prog);

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLBYTECODEIO_H__
