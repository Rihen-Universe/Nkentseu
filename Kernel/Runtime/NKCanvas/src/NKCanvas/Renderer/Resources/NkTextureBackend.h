/**
 * @file NkTextureBackend.h
 * @brief La table de rappels par laquelle NkTexture agit sur le backend actif.
 * @details Dispatch table GPU pour NkTexture
 *
 *          Chaque backend (Software, OpenGL, Vulkan, DX11, DX12) implemente les 5
 *          callbacks de cette table et appelle `NkTextureSetBackend(table)` a la fin
 *          de son `Initialize()`. NkTexture.cpp utilise ensuite la table active pour
 *          Create/Update/Destroy/SetFilter/SetWrap sans dependre du backend.
 *
 *          CONVENTION
 *            - Le `uint32` retourne par `Create` est un identifiant interne au backend
 *              (texture name OpenGL, index dans une table Software, slot SRV DX12, …).
 *              NkTexture le stocke dans `mGPUId`. Une valeur 0 = invalide.
 *            - L'input pixel est RGBA8 (4 octets / pixel, packed, non premultiplie).
 *            - Mipmaps : OPTIONNELS, reglage par texture (NkTexture::SetMipmaps, eteint par defaut). Les niveaux
 *              sont calcules une fois sur le processeur (NkMipmaps.h) et envoyes par la callback `CreateMips`.
 *
 *          THREAD SAFETY
 *            Les callbacks sont appeles depuis le thread qui possede le contexte
 *            graphique (typiquement le main thread). Pas de garantie cross-thread.
 *
 *          EXEMPLE D'ENREGISTREMENT (OpenGL, en fin de NkOpenGLRenderer2D::Initialize)
 *            NkTextureBackend backend{
 *                &NkOpenGLRenderer2D::CreateGLTexture,
 *                &NkOpenGLRenderer2D::UpdateGLTexture,
 *                &NkOpenGLRenderer2D::DeleteGLTexture,
 *                &NkOpenGLRenderer2D::SetGLTextureFilter,
 *                &NkOpenGLRenderer2D::SetGLTextureWrap,
 *            };
 *            NkTextureSetBackend(backend);
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKTEXTUREBACKEND_H__
#define __NKENTSEU_NKCANVAS_NKTEXTUREBACKEND_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace renderer {

		// Forward decl des enums (definis dans NkTexture.h).
		/**
		 * @brief Déclaration anticipée du filtre d'échantillonnage, défini dans NkTexture.h.
		 */
		enum class NkTextureFilter : uint8;
		/**
		 * @brief Déclaration anticipée du mode de répétition, défini dans NkTexture.h.
		 */
		enum class NkTextureWrap : uint8;

		/**
		 * @struct NkTextureBackend
		 * @brief La table de rappels par laquelle NkTexture crée, met à jour, détruit et règle ses textures sur le
		 *        backend actif, sans en dépendre. Pixels RGBA8 non prémultipliés ; l'identifiant rendu par Create vaut
		 *        0 en cas d'échec. CreateMips est facultatif (nullptr : niveau 0 seul).
		 * @ingroup CanvasModule
		 */
		struct NkTextureBackend {
				/// @brief Crée une texture à partir de pixels RGBA et rend son identifiant.
				uint32 (*Create)(uint32 w, uint32 h, const uint8 *rgba) = nullptr;
				/// @brief Remplace une zone de la texture.
				void (*Update)(uint32 id, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba) = nullptr;
				void (*Destroy)(uint32 id) = nullptr; ///< Détruit une texture.
				void (*SetFilter)(uint32 id, NkTextureFilter f) = nullptr; ///< Choisit le filtrage.
				void (*SetWrap)(uint32 id, NkTextureWrap w) = nullptr; ///< Choisit le mode de répétition.
				/**
				 * @brief OPTIONNEL : cree une texture AVEC ses niveaux reduits. `niveaux[0]` = niveau 0 (w x h),
				 * `niveaux[n]` = niveau n (taille max(1, d >> n)), RGBA8 droit jointif, calcules par NkBuildMipChain
				 * (memes octets pour tous les dorsaux). nullptr = le dorsal ne sait pas : NkTexture cree le niveau 0
				 * seul et le dit. Le filtre NK_TextureFilter_Nearest ignore les niveaux (le pixel art reste net).
				 */
				uint32 (*CreateMips)(uint32 w, uint32 h, uint32 levelsCount, const uint8 *const *levels) = nullptr;
				/**
				 * @brief vrai = le dorsal echantillonne les pixels CPU de NkTexture (logiciel) : NkTexture garde la
				 * chaine de niveaux en memoire ; faux = elle est liberee apres le televersement.
				 */
				bool CPUSampling = false;
		};

		/**
		 * @fn NkTextureSetBackend
		 * @brief Enregistre la table de dispatch active. Appele par chaque backend
		 * a la fin de son Initialize() ; remplace les callbacks precedents.
		 * Un Initialize successif ecrase. Apres Shutdown, idealement on
		 * re-appelle avec une table vide (callbacks null) ; les Destroy
		 * ulterieurs sont alors no-op (protection dans NkTexture::Destroy).
		 * @param backend La table du backend ; elle remplace la précédente.
		 */
		void NkTextureSetBackend(const NkTextureBackend &backend);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKTEXTUREBACKEND_H__
