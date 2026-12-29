// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkPrint.h
// =============================================================================
// Description :
//   Les sorties pratiques sur la console (NkPrint, NkPrintln et les variantes d'erreur).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// -----------------------------------------------------------------------------
// FICHIER: Containers/NKString/NkPrint.h
// DESCRIPTION: Sorties console pratiques (NkPrint, NkPrintln, NkEPrint,
//              NkEPrintln) construites sur NkFormat.
//              Deplacees hors de NkFormat.h le 2026-09-04 : c'est de la SORTIE
//              (NkFputs/NkPuts du noyau), pas du formatage en tampon. Depuis le
//              2026-12-29, plus aucun en-tete de la bibliotheque C : NKCore/Text/NkOutput.h.
//              Aucun consommateur mesure a cette date (grep sur Kernel, Engine,
//              Applications) : API conservee a l'identique.
// DATE: 2026
// -----------------------------------------------------------------------------

#pragma once

#ifndef NK_FORMAT_NKPRINT_H_INCLUDED
#define NK_FORMAT_NKPRINT_H_INCLUDED

#include "NkFormat.h"
#include "NKCore/Text/NkOutput.h"

namespace nkentseu {

	/**
	 * @fn NkPrint
	 * @brief Formate (voir NkFormat) et écrit sur la sortie standard, sans retour à la ligne
	 * @param fmt Le modèle de format, avec des {} pour les valeurs (voir NkFormat).
	 * @param args Les valeurs à placer dans le modèle, dans l'ordre.
	 */
	template <typename... Args> void NkPrint(NkStringView fmt, const Args &...args) {
		NkFputs(NkFormat(fmt, args...).Data(), NkStdStream::NK_StdStream_Output);
	}

	/**
	 * @fn NkPrintln
	 * @brief Formate et écrit sur la sortie standard, suivi d'un retour à la ligne
	 * @param fmt Le modèle de format, avec des {} pour les valeurs (voir NkFormat).
	 * @param args Les valeurs à placer dans le modèle, dans l'ordre.
	 */
	template <typename... Args> void NkPrintln(NkStringView fmt, const Args &...args) {
		NkPuts(NkFormat(fmt, args...).Data());
	}

	/**
	 * @fn NkEPrint
	 * @brief Formate et écrit sur la sortie d'erreur, sans retour à la ligne
	 * @param fmt Le modèle de format, avec des {} pour les valeurs (voir NkFormat).
	 * @param args Les valeurs à placer dans le modèle, dans l'ordre.
	 */
	template <typename... Args> void NkEPrint(NkStringView fmt, const Args &...args) {
		NkFputs(NkFormat(fmt, args...).Data(), NkStdStream::NK_StdStream_Error);
	}

	/**
	 * @fn NkEPrintln
	 * @brief Formate et écrit sur la sortie d'erreur, suivi d'un retour à la ligne
	 * @param fmt Le modèle de format, avec des {} pour les valeurs (voir NkFormat).
	 * @param args Les valeurs à placer dans le modèle, dans l'ordre.
	 */
	template <typename... Args> void NkEPrintln(NkStringView fmt, const Args &...args) {
		NkFputs((NkFormat(fmt, args...) + "\n").Data(), NkStdStream::NK_StdStream_Error);
	}

} // namespace nkentseu

#endif // NK_FORMAT_NKPRINT_H_INCLUDED

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
