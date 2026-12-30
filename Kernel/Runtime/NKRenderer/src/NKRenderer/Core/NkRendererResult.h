/**
 * @file NkRendererResult.h
 * @brief Les codes de résultat du renderer (NkRResult) et les aides pour les vérifier.
 * @details NKRenderer v5.0  (Core/)
 *
 *          Codes d'erreur unifies + helpers d'assertion. Toute fonction publique du
 *          renderer renvoie soit `NkRResult` (operations sans valeur), soit un handle
 *          dont `IsValid()` == false signifie echec ; dans ce dernier cas, le code
 *          d'erreur de la derniere operation est consultable via `NkRGetLastError()`.
 *
 *          Conception inspiree de l'API VkResult (Vulkan) et HRESULT (DirectX) :
 *           - Codes positifs = succes / info
 *           - Codes negatifs = erreur recoverable
 *           - Codes severement negatifs = erreur fatale (perte de device, OOM, etc.)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKRENDERERRESULT_H__
#define __NKENTSEU_NKRENDERER_NKRENDERERRESULT_H__
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		// =====================================================================
		// Codes de resultat
		// =====================================================================
		/// @brief Le résultat d'une opération du moteur.
		enum class NkRResult : int32 {
			/// @brief Succes / Info
			NK_RResult_OK = 0,
			NK_RResult_Not_Ready = 1,	  ///< operation pending (compile async, upload async)
			NK_RResult_Partial = 2,		  ///< succes partiel (ex : mipmaps generes pour quelques niveaux seulement)
			NK_RResult_Fallback_Used = 3, ///< le path principal a echoue, le fallback a reussi

			// Erreurs recoverables
			NK_RResult_Err_Invalid_Device = -1,	  ///< device invalide ou non-initialise
			NK_RResult_Err_Invalid_Handle = -2,	  ///< handle null ou inexistant
			NK_RResult_Err_Invalid_Argument = -3, ///< parametre hors borne / nullptr requis
			NK_RResult_Err_Not_Supported = -4,	  ///< feature non disponible sur ce backend
			NK_RResult_Err_Not_Found = -5,		  ///< ressource introuvable (asset, descripteur)
			NK_RResult_Err_Already_Exists = -6,	  ///< tentative de creation de ressource avec un nom deja pris
			NK_RResult_Err_Compile_Failed = -7,	  ///< shader/pipeline compile fail
			NK_RResult_Err_Link_Failed = -8,	  ///< shader program link fail
			NK_RResult_Err_IO = -9,				  ///< erreur fichier / reseau
			NK_RResult_Err_Bad_Format = -10,	  ///< format pixel/vertex non gere

			// Erreurs fatales
			NK_RResult_Err_Out_Of_Memory = -100,	 ///< OOM CPU ou GPU
			NK_RResult_Err_Device_Lost = -101,		 ///< device reset / driver crash
			NK_RResult_Err_Device_Removed = -102,	 ///< GPU debranche / desactive
			NK_RResult_Err_Validation_Failed = -103, ///< validation layer a tue le device
			NK_RResult_Err_Unknown = -999, ///< Erreur inconnue.
		};

		/// @brief Dit si un résultat est un succès.
		/// @param r Résultat.
		/// @return Vrai si oui.
		inline constexpr bool NkROk(NkRResult r) noexcept {
			return static_cast<int32>(r) >= 0;
		}

		/// @brief Dit si un résultat est fatal.
		/// @param r Résultat.
		/// @return Vrai si oui.
		inline constexpr bool NkRFatal(NkRResult r) noexcept {
			return static_cast<int32>(r) <= -100;
		}

		/// @brief String d'affichage (utile pour les logs)
		inline const char *NkRString(NkRResult r) noexcept {
			switch (r) {
				case NkRResult::NK_RResult_OK:
					return "NK_OK";
				case NkRResult::NK_RResult_Not_Ready:
					return "NK_NOT_READY";
				case NkRResult::NK_RResult_Partial:
					return "NK_PARTIAL";
				case NkRResult::NK_RResult_Fallback_Used:
					return "NK_FALLBACK_USED";
				case NkRResult::NK_RResult_Err_Invalid_Device:
					return "NK_ERR_INVALID_DEVICE";
				case NkRResult::NK_RResult_Err_Invalid_Handle:
					return "NK_ERR_INVALID_HANDLE";
				case NkRResult::NK_RResult_Err_Invalid_Argument:
					return "NK_ERR_INVALID_ARGUMENT";
				case NkRResult::NK_RResult_Err_Not_Supported:
					return "NK_ERR_NOT_SUPPORTED";
				case NkRResult::NK_RResult_Err_Not_Found:
					return "NK_ERR_NOT_FOUND";
				case NkRResult::NK_RResult_Err_Already_Exists:
					return "NK_ERR_ALREADY_EXISTS";
				case NkRResult::NK_RResult_Err_Compile_Failed:
					return "NK_ERR_COMPILE_FAILED";
				case NkRResult::NK_RResult_Err_Link_Failed:
					return "NK_ERR_LINK_FAILED";
				case NkRResult::NK_RResult_Err_IO:
					return "NK_ERR_IO";
				case NkRResult::NK_RResult_Err_Bad_Format:
					return "NK_ERR_BAD_FORMAT";
				case NkRResult::NK_RResult_Err_Out_Of_Memory:
					return "NK_ERR_OUT_OF_MEMORY";
				case NkRResult::NK_RResult_Err_Device_Lost:
					return "NK_ERR_DEVICE_LOST";
				case NkRResult::NK_RResult_Err_Device_Removed:
					return "NK_ERR_DEVICE_REMOVED";
				case NkRResult::NK_RResult_Err_Validation_Failed:
					return "NK_ERR_VALIDATION_FAILED";
				default:
					return "NK_ERR_UNKNOWN";
			}
		}

		// =====================================================================
		// Last-error TLS access (set par les fonctions internes via NkRSetLastError)
		// =====================================================================
		/// @brief La dernière erreur.
		/// @return Le code.
		NkRResult NkRGetLastError() noexcept;
		/// @brief Le message de la dernière erreur.
		/// @return Le texte.
		const char *NkRGetLastErrorMessage() noexcept;
		/// @brief Enregistre une erreur.
		/// @param r Code.
		/// @param msg Message.
		void NkRSetLastError(NkRResult r, const char *msg = nullptr) noexcept;
		/// @brief Efface l'erreur.
		void NkRClearLastError() noexcept;

// =====================================================================
// Macros helpers
// =====================================================================
// Retourne r si r est une erreur, sinon continue
#define NK_R_TRY(expr)                                                                                                 \
	do {                                                                                                               \
		::nkentseu::renderer::NkRResult _r = (expr);                                                                   \
		if (!::nkentseu::renderer::NkROk(_r))                                                                          \
			return _r;                                                                                                 \
	} while (0)

// Set last error si la condition est fausse, et return false
#define NK_R_REQUIRE(cond, code, msg)                                                                                  \
	do {                                                                                                               \
		if (!(cond)) {                                                                                                 \
			::nkentseu::renderer::NkRSetLastError(code, msg);                                                          \
			return false;                                                                                              \
		}                                                                                                              \
	} while (0)

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKRENDERERRESULT_H__
