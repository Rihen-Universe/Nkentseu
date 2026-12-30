// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkUIRenderer.h
// @Brief   Interface abstraite NkUIRenderer + implémentation CPU (offline).
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// @Design
//  NkUIRenderer est l'interface que chaque backend implémente.
//  L'utilisateur instancie le backend adapté et appelle Submit(ctx).
//
//  Backends fournis :
//    NkUICPURenderer  — rendu offline via NKImage (pas de GPU)
//    NkUIOpenGLRenderer — GPU OpenGL (à implémenter côté utilisateur)
//
//  Le CPU renderer est self-contained : il produit une NkImage RGBA32
//  qu'on peut sauvegarder, afficher ou transmettre à n'importe quelle API.
//
//  Pour un rendu GPU custom, l'utilisateur hérite de NkUIRenderer et
//  implémente les 3 méthodes virtuelles. La DrawList contient des
//  vertex/index buffers standard et des draw calls avec textures.
// -----------------------------------------------------------------------------

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIRENDERER_H__
#define __NKENTSEU_NKUI_NKUIRENDERER_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: CPU/reference renderer interface and structures.
 * Main data: Renderer abstraction consuming NkUIDrawList commands.
 * Change this file when: New render backends need contract updates.
 */

#include "NKUI/NkUIContext.h"

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Interface abstraite NkUIRenderer
		// ============================================================

		/**
		 * @class NkUIRenderer
		 * @brief Interface d'un moteur de rendu de NKUI : il reçoit, à chaque image, les listes de dessin du contexte
		 *       et les peint.
		 */
		class NKUI_API NkUIRenderer {
			public:
				/** @brief Destructeur virtuel : détruire un moteur par un pointeur de la base est sûr. */
				virtual ~NkUIRenderer() noexcept = default;

				/**
				 * @fn BeginFrame
				 * @brief Prépare l'image à la taille de la cible (le moteur y redimensionne et efface s'il le faut).
				 * @param w Largeur de la cible en pixels.
				 * @param h Hauteur de la cible en pixels.
				 */
				virtual void BeginFrame(int32 w, int32 h) noexcept = 0;

				/**
				 * @fn Submit
				 * @brief Peint toutes les listes de dessin du contexte.
				 * @param ctx Le contexte dont les couches (layers) sont dessinées, du fond vers le dessus.
				 */
				virtual void Submit(const NkUIContext &ctx) noexcept = 0;

				/**
				 * @fn EndFrame
				 * @brief Termine l'image ; chaque moteur y fait ce qu'il lui faut (rien pour le rendu sur le
				 *        processeur).
				 */
				virtual void EndFrame() noexcept = 0;

				/**
				 * @fn UploadTexture
				 * @brief Crée une texture à partir de pixels ; facultatif pour un moteur.
				 * @param pixels Pixels source, ligne après ligne.
				 * @param w Largeur en pixels.
				 * @param h Hauteur en pixels.
				 * @param channels Nombre de composantes par pixel (4 pour du RGBA), interprété par le moteur qui
				 *                surcharge.
				 * @return L'identifiant de la texture pour NkUIDrawList::AddImage ; l'implantation par défaut ne fait
				 *        rien et rend 0.
				 */
				virtual uint32 UploadTexture(const uint8 *pixels, int32 w, int32 h, int32 channels) noexcept {
					return 0;
				}

				/**
				 * @fn FreeTexture
				 * @brief Libère une texture créée par UploadTexture.
				 * @param id Identifiant rendu par UploadTexture ; l'implantation par défaut ne fait rien.
				 */
				virtual void FreeTexture(uint32 id) noexcept {
					(void)id;
				}

				/**
				 * @fn GetFontAtlas
				 * @brief Rend l'identifiant de la texture de l'atlas des polices.
				 * @return L'identifiant de la texture de l'atlas ; 0 dans l'implantation par défaut.
				 */
				virtual uint32 GetFontAtlas() const noexcept {
					return 0;
				}
		};

		// ============================================================
		// NkUICPURenderer — rendu logiciel (offline) via pixel buffer
		// Pas de dépendance GPU. Produit une image RGBA32.
		// ============================================================

		/**
		 * @class NkUICPURenderer
		 * @brief Moteur de rendu sur le processeur : rastérise les triangles des listes de dessin dans un tampon RGBA
		 *       de 8 bits par composante, sans carte graphique (bancs, captures, serveurs).
		 */
		class NKUI_API NkUICPURenderer final : public NkUIRenderer {
			public:
				/** @brief Construit un moteur vide ; Init alloue le tampon. */
				NkUICPURenderer() noexcept = default;
				/** @brief Appelle Destroy. */
				~NkUICPURenderer() noexcept override;

				/**
				 * @fn Init
				 * @brief Alloue le tampon de pixels à la taille voulue.
				 * @param w Largeur du tampon en pixels.
				 * @param h Hauteur du tampon en pixels.
				 * @return Vrai si le tampon de w x h x 4 octets est alloué (mis à zéro) ; faux si l'allocation échoue.
				 */
				bool Init(int32 w, int32 h) noexcept;

				/**
				 * @fn Destroy
				 * @brief Libère le tampon de pixels ; Init peut ensuite resservir.
				 */
				void Destroy() noexcept;

				/** @brief Réalloue le tampon si la taille change, puis le remet à zéro (noir transparent). */
				void BeginFrame(int32 w, int32 h) noexcept override;
				/** @brief Rastérise les quatre couches du contexte, du fond vers le dessus. */
				void Submit(const NkUIContext &ctx) noexcept override;
				/** @brief Sans effet pour le rendu sur le processeur. */
				void EndFrame() noexcept override;

				/**
				 * @fn GetPixels
				 * @brief Rend le tampon de pixels, à lire après EndFrame.
				 * @return Le tampon RGBA de GetWidth() x GetHeight() pixels, possédé par le moteur ; nullptr avant
				 *        Init() ou après Destroy().
				 */
				const uint8 *GetPixels() const noexcept {
					return mPixels;
				}

				/**
				 * @fn GetWidth
				 * @brief Largeur du tampon.
				 * @return La largeur en pixels.
				 */
				int32 GetWidth() const noexcept {
					return mW;
				}

				/**
				 * @fn GetHeight
				 * @brief Hauteur du tampon.
				 * @return La hauteur en pixels.
				 */
				int32 GetHeight() const noexcept {
					return mH;
				}

				/**
				 * @fn GetStride
				 * @brief Pas d'une ligne du tampon.
				 * @return Le nombre d'octets d'une ligne : GetWidth() x 4.
				 */
				usize GetStride() const noexcept {
					return static_cast<usize>(mW) * 4;
				}

				/**
				 * @fn SavePNG
				 * @brief Écrit le rendu dans un fichier PNG (RVBA 8 bits ; flux zlib à blocs stockés, sans
				 *        compression ni dépendance).
				 * @param path Chemin complet du fichier, extension comprise (rien n'y est ajouté).
				 * @return Vrai si le fichier est entièrement écrit ; faux sans tampon, sans chemin, sans mémoire ou si
				 *         l'écriture échoue.
				 */
				bool SavePNG(const char *path) const noexcept;

				/**
				 * @fn SavePPM
				 * @brief Écrit le rendu dans un fichier PPM binaire (P6, RVB sans alpha) nommé `<path>.ppm` : l'ancien
				 *        SavePNG, gardé tel quel.
				 * @param path Chemin du fichier SANS extension : « .ppm » y est ajouté (256 caractères au plus en
				 *            tout).
				 * @return Vrai si le fichier est écrit ; faux sans tampon, sans chemin ou si l'ouverture échoue.
				 */
				bool SavePPM(const char *path) const noexcept;

			private:
				uint8 *mPixels = nullptr; // Tampon RGBA
				int32 mW = 0;			  // Largeur en pixels
				int32 mH = 0;			  // Hauteur en pixels

				/// Soumet une DrawList vers le tampon de pixels
				void SubmitDrawList(const NkUIDrawList &dl) noexcept;

				/// Rastérise un triangle dans le tampon de pixels
				void DrawTriangle(const NkUIVertex &v0, const NkUIVertex &v1, const NkUIVertex &v2,
								  NkRect clipRect) noexcept;

				/// Mélange source-over dans le tampon
				void BlendPixel(int32 x, int32 y, uint8 r, uint8 g, uint8 b, uint8 a) noexcept;

				/// Échantillonnage bilinéaire de texture (simplifié)
				NkColor SampleTexture(uint32 texId, float32 u, float32 v) const noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIRENDERER_H__
