/**
 * @file NkSfxFormat.h
 * @brief Le texte .nksfx : une recette de son écrite et relue, une ligne par section, des paires clé=valeur.
 * @details L'écriture est canonique (mêmes octets à chaque aller-retour), la lecture stricte : une clé inconnue, une
 *          valeur hors de ses bornes ou une couche mal fermée est refusée, avec sa ligne et la raison en clair. « # »
 *          ouvre un commentaire. Les mots du texte sont en français, comme ceux du texte .nkvfx.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSFXCORE_NKSFXFORMAT_H__
#define __NKENTSEU_NKSFXCORE_NKSFXFORMAT_H__

#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKSFXCore/NkSfxRecipe.h"

namespace nkentseu {
	namespace sfx {

		/// @brief La version écrite du texte, et la seule lue.
		constexpr uint32 NK_SFX_FORMAT_VERSION = 1u;

		/// @brief Pourquoi une recette est refusée.
		struct NkSfxFormatError {
				uint32 line = 0u;	   ///< la ligne fautive (1 : la première) ; 0 : la recette entière
				char reason[192] = {}; ///< la raison en clair, terminée par un zéro
		};

		/// @brief Lit un texte .nksfx.
		/// @param text Le texte ; le zéro final n'est pas exigé.
		/// @param size Le nombre d'octets de `text`.
		/// @param output Reçoit la recette ; en cas d'échec, la recette par défaut (rien de partiel).
		/// @param error Facultative : reçoit la ligne et la raison de l'échec.
		/// @return Vrai si tout le texte est compris et cohérent.
		bool NkSfxReadText(const char *text, usize size, NkSfxRecipe &output, NkSfxFormatError *error = nullptr);

		/// @brief Écrit une recette en texte canonique.
		/// @param recipe La recette.
		/// @param output Reçoit le texte ; vide en cas d'échec.
		/// @param error Facultative : reçoit la raison de l'échec.
		/// @return Vrai si la recette est valide (ce qui est écrit se relit toujours).
		bool NkSfxWriteText(const NkSfxRecipe &recipe, NkString &output, NkSfxFormatError *error = nullptr);

		/// @brief Dit si une recette fabriquée en mémoire est valide : les règles sont celles de la lecture du texte.
		/// @param recipe La recette.
		/// @param error Facultative : reçoit la raison.
		/// @return Vrai si elle se rend et s'écrit.
		bool NkSfxValidate(const NkSfxRecipe &recipe, NkSfxFormatError *error = nullptr);

	} // namespace sfx
} // namespace nkentseu

#endif // __NKENTSEU_NKSFXCORE_NKSFXFORMAT_H__
