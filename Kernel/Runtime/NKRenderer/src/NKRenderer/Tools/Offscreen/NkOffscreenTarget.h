/**
 * @file NkOffscreenTarget.h
 * @brief La cible de rendu hors écran (NkOffscreenTarget) : création, puis BeginCapture et la fin de capture
 *        autour des tracés.
 * @details NKRenderer v4.0 (Tools/Offscreen/)
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKOFFSCREENTARGET_H__
#define __NKENTSEU_NKRENDERER_NKOFFSCREENTARGET_H__
#include "../../Core/NkRendererTypes.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKRHI/Commands/NkICommandBuffer.h"

namespace nkentseu {
	namespace renderer {
		class NkTextureLibrary;

		// ── L'ORIENTATION DU CONTENU D'UNE CIBLE HORS ECRAN ──────────────────
		//
		/// @brief Une cible hors ecran a DEUX consommateurs qui n'ont rien en commun :
		/// l'un la RELIT vers le CPU (ReadbackPixels, Capture, NkFrameCapture),
		/// l'autre l'ECHANTILLONNE comme une texture pour l'afficher. La regle
		/// ci-dessous etait ecrite DEUX FOIS, en dur, et seul le premier la
		/// consommait -- le second affichait la cible telle quelle. Sur OpenGL,
		/// les deux ne montrent donc pas la meme image.
		///
		/// LA REGLE. OpenGL a son origine de framebuffer en BAS a gauche : la
		/// premiere rangee stockee est la rangee du BAS. Les autres dorsaux
		/// l'ont en haut. Qui veut une image haut-bas doit donc inverser les
		/// rangees d'une cible OpenGL, et d'elle seule.
		///
		/// ⚠️ ET « D'ELLE SEULE » EST MESURE, PAS SUPPOSE. On a cru la regle
		/// incomplete et voulu l'etendre a DirectX. Mesure du 08/09, dans DEUX
		/// applications independantes, en comparant une cible ECHANTILLONNEE a
		/// la meme cible RELUE (banc d'ombre NK_BANC_HORSECRAN, et le viseur du
		/// modeleur contre sa region d'ecran) :
		///
		///     banc      opengl  droit 16.329  retourne  0.549  -> RETOURNE
		///     banc      dx11    droit  0.549  retourne 16.329  -> fidele
		///     banc      dx12    droit  0.549  retourne 16.329  -> fidele
		///     modeleur  opengl  droit 99.171  retourne 18.130  -> RETOURNE
		///     modeleur  vulkan  droit 13.449  retourne 100.189 -> fidele
		///     modeleur  dx11    droit 13.826  retourne 83.527  -> fidele
		///
		/// DirectX et Vulkan echantillonnent FIDELEMENT dans les deux. Etendre
		/// la regle a DirectX aurait donc casse ce qui marche : la regle est
		/// complete en ETENDUE, elle etait incomplete en CONSOMMATION.
		///
		/// ⚠️ ET ELLE NE PEUT PAS SE POSER A LA CREATION DE LA CIBLE. Le contenu
		/// STOCKE, deduit des relectures, ne suit pas le dorsal :
		///     banc      GL = miroir(VK) = miroir(DX)
		///     modeleur  GL = DX = miroir(VK)
		/// GL et VK sont stables d'une application a l'autre, DX bascule -- parce
		/// que la negation Y de Vulkan est ecrite A LA MAIN dans 21 des 25
		/// sources .nksl (`@target VK { gl_Position.y = -gl_Position.y; }`), donc
		/// l'orientation depend DU NUANCEUR QUI DESSINE. Une regle attachee a
		/// l'API serait vraie pour une application et fausse pour l'autre.
		/// Celle-ci ne parle QUE de l'origine du framebuffer, qui, elle, ne
		/// depend pas des nuanceurs.
		inline bool NkOffscreenStoredIsBottomUp(NkGraphicsApi api) {
			return api == ::nkentseu::NkGraphicsApi::NK_GraphicsApi_OpenGL;
		}

		/// @brief La description d'une cible hors écran.
		struct NkOffscreenDesc {
				uint32 width = 1024, height = 1024; ///< Largeur et hauteur.
				bool hasDepth = true, hasStencil = false; ///< Profondeur et pochoir.
				NkGPUFormat colorFmt = NkGPUFormat::NK_GPUFormat_RGBA8_SRGB; ///< Format de couleur.
				NkGPUFormat depthFmt = NkGPUFormat::NK_GPUFormat_D32_Float; ///< Format de profondeur.
				/// @brief Large plage, lecture par les shaders et relecture par le processeur.
				bool hdr = false, readable = true, readback = false;
				uint32 layers = 1; ///< Nombre de couches.
				NkString name; ///< Nom.
		};

		/// @brief Une cible de rendu hors écran.
		class NkOffscreenTarget {
			public:
				/// @brief Crée la cible.
				/// @param d Périphérique.
				/// @param t Textures.
				/// @param desc Description.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *d, NkTextureLibrary *t, const NkOffscreenDesc &desc);
				/// @brief Détruit la cible.
				void Shutdown();

				/// @brief Dit si la cible est utilisable.
				/// @return Vrai si oui.
				bool IsValid() const {
					return mValid;
				}

				/// @brief Commence le rendu dans la cible.
				/// @param cmd Liste de commandes.
				/// @param clearColor Vrai pour effacer.
				/// @param cc Couleur d'effacement.
				/// @param clearDepth Profondeur d'effacement.
				void BeginCapture(NkICommandBuffer *cmd, bool clearColor = true, NkVec4f cc = {0, 0, 0, 1},
								  bool clearDepth = true);
				/// @brief Termine le rendu dans la cible.
				/// @param cmd Liste de commandes.
				void EndCapture(NkICommandBuffer *cmd);
				/// @brief Relit les pixels.
				/// @param dst Reçoit les pixels.
				/// @param rowPitch Octets par ligne.
				/// @return Faux en cas d'échec.
				bool ReadbackPixels(uint8 *dst, uint32 rowPitch = 0);
				/// @brief Capture le rendu offscreen vers un fichier image (format selon
				/// l'extension via NkImage). Exige readback=true + colorFmt LDR RGBA8.
				/// Pendant NKRHI de NkRenderTarget::Capture (cf. système de capture).
				bool Capture(const char *path);
				/// @brief Change la taille.
				/// @param w Largeur.
				/// @param h Hauteur.
				/// @return Faux en cas d'échec.
				bool Resize(uint32 w, uint32 h);

				/// @brief La texture de couleur.
				/// @return La valeur.
				NkTexHandle GetColorResult() const {
					return mColor;
				}

				/// @brief La texture de profondeur.
				/// @return La valeur.
				NkTexHandle GetDepthResult() const {
					return mDepth;
				}

				/// @brief La passe de rendu.
				/// @return La valeur.
				NkRenderPassHandle GetRP() const {
					return mRP;
				}

				/// @brief Le tampon d'image.
				/// @return La valeur.
				NkFramebufferHandle GetFBO() const {
					return mFBO;
				}

				/// @brief La largeur.
				/// @return La valeur.
				uint32 GetWidth() const {
					return mDesc.width;
				}

				/// @brief La hauteur.
				/// @return La valeur.
				uint32 GetHeight() const {
					return mDesc.height;
				}

				/// @brief La description.
				/// @return La valeur.
				const NkOffscreenDesc &GetDesc() const {
					return mDesc;
				}

			private:
				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkOffscreenDesc mDesc;
				NkTexHandle mColor, mDepth;
				NkFramebufferHandle mFBO;
				NkRenderPassHandle mRP;
				NkBufferHandle mReadBuf;
				bool mValid = false, mCapturing = false;
		};
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKOFFSCREENTARGET_H__
