/**
 * @file NkFsLarge.h
 * @brief LES CHEMINS UTF-8 VERS LES API LARGES DE WINDOWS (22/10, interne a NKFileSystem).
 * @details CONTRAT DU MOTEUR : un chemin `const char*` est en UTF-8. Les API « A » de Windows (GetFileAttributesA,
 *          CreateDirectoryA, FindFirstFileA, CreateFileA...) lisent leurs octets dans la PAGE DE CODE LOCALE : un dossier
 *          « Été 2026 » y est introuvable. Mesure du 22/10 (NKCode, « Ouvrir avec NKCode » sur « ...\Dossier à espaces ») :
 *          l'argument arrivait juste, NkDirectory::Exists repondait faux, rien ne s'ouvrait.
 *          On convertit donc en UTF-16 et on appelle la variante « W ». Validation STRICTE (MB_ERR_INVALID_CHARS) : des octets
 *          qui ne sont pas de l'UTF-8 valide (un appelant qui passerait encore la page de code locale) sont alors convertis
 *          par la PAGE DE CODE LOCALE (CP_ACP) -- exactement ce que l'API « A » faisait d'eux : rien de ce qui marchait ne
 *          cesse de marcher, sans recopier chaque appel en double.
 *          Contre-epreuve des bancs : la variable d'environnement NK_FS_MUTATION=ansi convertit TOUT par la page de code
 *          locale (le comportement d'avant : l'API « A » partout).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKFILESYSTEM_NKFSLARGE_H__
#define __NKENTSEU_NKFILESYSTEM_NKFSLARGE_H__

#if defined(_WIN32)
#include <windows.h>

namespace nkentseu {

	/**
	 * @fn NkFsMutationAnsi
	 * @brief La contre-epreuve (NK_FS_MUTATION=ansi), lue une fois.
	 * @return true si la contre-épreuve est demandée par l'environnement
	 */
	inline bool NkFsMutationAnsi() {
		static int state = -1;
		if (state < 0) {
			char v[16] = {0};
			const DWORD n = GetEnvironmentVariableA("NK_FS_MUTATION", v, static_cast<DWORD>(sizeof(v)));
			state = (n > 0 && n < sizeof(v) && v[0] == 'a' && v[1] == 'n' && v[2] == 's' && v[3] == 'i' && v[4] == 0)
						? 1
						: 0;
		}
		return state == 1;
	}

	/**
	 * @struct NkFsLarge
	 * @brief Un chemin UTF-8 en UTF-16 (repli : la page de code locale, comme l'API « A »). `ok` faux seulement pour un
	 *        chemin nul ou trop long : l'appelant rend alors l'echec qu'il aurait rendu.
	 */
	struct NkFsLarge {
			static const int kMax = 4096; ///< NTFS accepte bien plus que MAX_PATH avec les API larges
			/// @brief Le chemin converti en UTF-16, terminé par un zéro (vide si `ok` est faux).
			wchar_t w[kMax];
			/// @brief Vrai si `w` contient le chemin converti ; faux pour un chemin nul ou trop long.
			bool ok = false;

			/// @brief Convertit `path` : UTF-8 d'abord, sinon la page de code locale. La contre-épreuve des bancs
			///        (NK_FS_MUTATION=ansi) saute l'essai UTF-8.
			/// @param path Le chemin UTF-8 ; nul : `ok` reste faux.
			explicit NkFsLarge(const char *path) noexcept {
				w[0] = 0;
				if (!path)
					return;
				ok = !NkFsMutationAnsi() && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, w, kMax) > 0;
				if (!ok)
					ok = MultiByteToWideChar(CP_ACP, 0, path, -1, w, kMax) > 0;
			}
	};

	/**
	 * @fn NkFsToUtf8
	 * @brief UTF-16 vers UTF-8 (un nom rendu par une API large). Faux si la place manque.
	 * @param w Le nom en UTF-16, terminé par un zéro
	 * @param out Le tampon qui reçoit le nom en UTF-8
	 * @param cap La taille de `out`, en octets
	 * @return true si la conversion a tenu dans `out`
	 */
	inline bool NkFsToUtf8(const wchar_t *w, char *out, int cap) noexcept {
		if (!w || !out || cap <= 1)
			return false;
		return WideCharToMultiByte(CP_UTF8, 0, w, -1, out, cap, nullptr, nullptr) > 0;
	}

	/**
	 * @fn NkFsIsDotOrDotDot
	 * @brief « . » ou « .. » (en UTF-16).
	 * @param n Le nom en UTF-16, terminé par un zéro
	 * @return true si le nom est « . » ou « .. »
	 */
	inline bool NkFsIsDotOrDotDot(const wchar_t *n) noexcept {
		return n[0] == L'.' && (n[1] == L'\0' || (n[1] == L'.' && n[2] == L'\0'));
	}

} // namespace nkentseu
#endif

#endif // __NKENTSEU_NKFILESYSTEM_NKFSLARGE_H__
