/**
 * @file NkSafeArea.h
 * @brief Zone sûre d'affichage cross-platform.
 * @details Sur mobile, certains bords de l'écran sont masqués ou inutilisables
 *          (encoche, barre de statut, barre de navigation, home indicator, coins
 *          arrondis, Dynamic Island, etc.).  NkSafeAreaInsets donne les marges
 *          à respecter pour ne pas y dessiner de contenu interactif.
 *
 *          Sources par plateforme :
 *            iOS/iPadOS : UIView.safeAreaInsets (UIEdgeInsets)
 *            Android    : WindowInsets.getSystemWindowInsets() (API 20+)
 *                         ou WindowInsetsCompat
 *            macOS      : Toujours {0,0,0,0}
 *            Win32/Linux: Toujours {0,0,0,0}
 *            WASM       : Toujours {0,0,0,0}
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKEVENT_NKSAFEAREA_H__
#define __NKENTSEU_NKEVENT_NKSAFEAREA_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include <string>

/**
 * @brief Namespace nkentseu.
 */
namespace nkentseu {

	/**
	 * @brief marges en pixels physiques (logiques × DPI)
	 */
	struct NkSafeAreaInsets {
			float32 top = 0.f;	  ///< Marge haute  (barre de statut / Dynamic Island)
			float32 bottom = 0.f; ///< Marge basse  (home indicator / barre navigation)
			float32 left = 0.f;	  ///< Marge gauche (encoche paysage)
			float32 right = 0.f;  ///< Marge droite (encoche paysage)

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkSafeAreaInsets() = default;

			/// @brief Construit les marges.
			/// @param t Marge du haut.
			/// @param b Marge du bas.
			/// @param l Marge de gauche.
			/// @param r Marge de droite.
			NkSafeAreaInsets(float32 t, float32 b, float32 l, float32 r) : top(t), bottom(b), left(l), right(r) {
			}

			/// @brief Dit si aucune marge n'est réservée.
			/// @return true si les quatre marges sont nulles.
			nk_bool IsZero() const {
				return top == 0.f && bottom == 0.f && left == 0.f && right == 0.f;
			}

			/// @brief Surface utilisable (en pixels)
			uint32 UsableWidth(uint32 totalWidth) const {
				float32 w = totalWidth - left - right;
				return w > 0 ? static_cast<uint32>(w) : 0;
			}

			/// @brief Hauteur utilisable, marges du haut et du bas retirées.
			/// @param totalHeight Hauteur totale, en pixels.
			/// @return La hauteur utilisable, 0 si les marges la dépassent.
			uint32 UsableHeight(uint32 totalHeight) const {
				float32 h = totalHeight - top - bottom;
				return h > 0 ? static_cast<uint32>(h) : 0;
			}

			/// @brief Clipe un point dans la zone sûre (returns false si hors zone)
			nk_bool ClipPoint(float32 x, float32 y, float32 totalW, float32 totalH) const {
				return x >= left && x <= totalW - right && y >= top && y <= totalH - bottom;
			}

			/// @brief Texte lisible de ces données, pour les journaux et le débogage.
			/// @return La chaîne formatée.
			NkString ToString() const {
				return NkString::Fmt("SafeArea(T={0:.2} B={1:.2} L={2:.2} R={3:.2})", top, bottom, left, right);
			}
	};

	/**
	 * @brief événement quand les insets changent (rotation, etc.)
	 */
	struct NkSafeAreaData {
			NkSafeAreaInsets insets; ///< Marges de la zone sûre
			uint32 displayWidth = 0; ///< Largeur de l'écran, en pixels
			uint32 displayHeight = 0; ///< Hauteur de l'écran, en pixels

			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			NkSafeAreaData() = default;

			/// @brief Construit les données de la zone sûre.
			/// @param i Marges.
			/// @param w Largeur de l'écran, en pixels.
			/// @param h Hauteur de l'écran, en pixels.
			NkSafeAreaData(const NkSafeAreaInsets &i, uint32 w, uint32 h)
				: insets(i), displayWidth(w), displayHeight(h) {
			}
	};

	/// @brief Orientation demandée pour l'écran.
	enum class NkScreenOrientation : uint32 {
		NK_ScreenOrientation_Auto = 0, ///< Le système choisit selon la position de l'appareil
		NK_ScreenOrientation_Portrait, ///< Portrait (plus haut que large)
		NK_ScreenOrientation_Landscape, ///< Paysage (plus large que haut)
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKEVENT_NKSAFEAREA_H__
