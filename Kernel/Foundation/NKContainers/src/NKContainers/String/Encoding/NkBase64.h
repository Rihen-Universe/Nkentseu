// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkBase64.h
// =============================================================================
// Description :
//   Les déclarations de l'encodage et du décodage en base 64.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// -----------------------------------------------------------------------------
// FICHIER: Core\NKCore\src\NKCore\Encoding\NkBase64.h
// DESCRIPTION: Base64 encoding/decoding
// DATE: 2026-02-07
// -----------------------------------------------------------------------------

#pragma once

#ifndef NK_CORE_NKCORE_SRC_NKCORE_ENCODING_NKBASE64_H_INCLUDED
#define NK_CORE_NKCORE_SRC_NKCORE_ENCODING_NKBASE64_H_INCLUDED

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	namespace encoding {
		namespace base64 {

			/**
			 * @fn NkEncode
			 * @brief Encode data to Base64
			 * @param data Les octets à encoder (nul est accepté : rend une chaîne vide).
			 * @param length Le nombre d'octets de data.
			 * @return Le texte Base64 (alphabet standard, complété par '=') ; vide si data est nul ou length vaut 0.
			 */
			NKENTSEU_CONTAINERS_API NkString NkEncode(const uint8 *data, usize length);

			/**
			 * @fn NkDecode
			 * @brief Decode Base64 to data
			 * @param base64 Le texte Base64 ; le remplissage '=' et les blancs (espace, tabulation, retours à la ligne)
			 * sont ignorés.
			 * @param out Le tampon qui reçoit les octets décodés, ou nul pour seulement compter ; aucune capacité n'est
			 * vérifiée : il doit tenir au moins base64.Size() * 3 / 4 octets.
			 * @param outLength Reçoit le nombre d'octets décodés (obligatoire : nul fait échouer l'appel).
			 * @return Faux si outLength est nul ou si un caractère n'appartient pas à l'alphabet ; vrai sinon.
			 */
			NKENTSEU_CONTAINERS_API bool NkDecode(NkStringView base64, uint8 *out, usize *outLength);

			/**
			 * @fn NkDecodeToString
			 * @brief Decode Base64 to string
			 * @param base64 Le texte Base64 à décoder.
			 * @return Les octets décodés, rangés dans une chaîne ; vide si l'entrée est invalide (ou vide).
			 */
			NKENTSEU_CONTAINERS_API NkString NkDecodeToString(NkStringView base64);

			/**
			 * @fn NkEncodeString
			 * @brief Encode string to Base64
			 * @param str Le texte dont les octets sont encodés tels quels.
			 * @return Le texte Base64 de str (même résultat que NkEncode sur ses octets).
			 */
			NKENTSEU_CONTAINERS_API NkString NkEncodeString(NkStringView str);

			/**
			 * @fn NkEncodeURLSafe
			 * @brief URL-safe Base64 encode
			 * @param data Les octets à encoder.
			 * @param length Le nombre d'octets de data.
			 * @return Le texte Base64 avec l'alphabet des adresses web ('-' et '_' au lieu de '+' et '/'), complété par
			 * '=' comme NkEncode ; vide si data est nul ou length vaut 0.
			 * @note Déclarée sans définition de février 2026 au 25/12/2026 (un appel échouait à l'édition de liens) ;
			 * écrite le 25/12/2026 avec son banc.
			 */
			NKENTSEU_CONTAINERS_API NkString NkEncodeURLSafe(const uint8 *data, usize length);

			/**
			 * @fn NkDecodeURLSafe
			 * @brief URL-safe Base64 decode
			 * @param base64 Le texte Base64 à alphabet des adresses web ; le remplissage '=' (facultatif) et les blancs
			 * sont ignorés.
			 * @param out Le tampon qui reçoit les octets décodés, ou nul pour seulement compter (même contrat que
			 * NkDecode).
			 * @param outLength Reçoit le nombre d'octets décodés (obligatoire : nul fait échouer l'appel).
			 * @return Faux si outLength est nul ou si un caractère n'appartient pas à l'alphabet des adresses web ('+'
			 * et '/' compris) ; vrai sinon.
			 * @note Déclarée sans définition de février 2026 au 25/12/2026 (un appel échouait à l'édition de liens) ;
			 * écrite le 25/12/2026 avec son banc.
			 */
			NKENTSEU_CONTAINERS_API bool NkDecodeURLSafe(NkStringView base64, uint8 *out, usize *outLength);

			/**
			 * @fn NkIsValid
			 * @brief Check if string is valid Base64
			 * @param base64 Le texte à examiner.
			 * @return Vrai si base64 est un texte Base64 valide : alphabet standard, blancs ignorés, au plus deux '='
			 * et seulement à la fin, nombre de caractères utiles multiple de 4 ; le texte vide est valide.
			 * @note Déclarée sans définition de février 2026 au 25/12/2026 (un appel échouait à l'édition de liens) ;
			 * écrite le 25/12/2026 avec son banc.
			 */
			NKENTSEU_CONTAINERS_API bool NkIsValid(NkStringView base64);

		} // namespace base64
	} // namespace encoding

} // namespace nkentseu

#endif // NK_CORE_NKCORE_SRC_NKCORE_ENCODING_NKBASE64_H_INCLUDED