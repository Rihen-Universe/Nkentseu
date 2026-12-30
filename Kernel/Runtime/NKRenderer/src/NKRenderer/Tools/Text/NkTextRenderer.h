/**
 * @file NkTextRenderer.h
 * @brief Le pont entre NKRenderer et les bibliothèques de texte (NKFont par défaut, d'autres par rappel).
 * @details NKRenderer v4.0  (Tools/Text/)
 *
 *          Backends de texte disponibles (extensibles via callback) :
 *            1. NKFont (défaut) : TTF/OTF/WOFF, atlas bitmap + SDF, extrusion 3D
 *            2. Custom (NkTextFontLoaderDesc) : tout autre système (FreeType, etc.)
 *
 *          Backend UI :
 *            3. NKUI (NkUIFontBridge) : pour le rendu UI immédiat mode
 *
 *          Fonctionnalités :
 *            • Rendu 2D batché via NkRender2D
 *            • Rendu SDF (net à toute taille)
 *            • Extrusion 3D (titre 3D, logo) via NkFont::GenerateTextMesh3D
 *            • Mesure de texte (CalcTextSize)
 *            • Multi-polices, multi-tailles
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKTEXTRENDERER_H__
#define __NKENTSEU_NKRENDERER_NKTEXTRENDERER_H__
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKFont/NkFont.h" // NKFont backend
// Suppress Win32 GDI macro that maps DrawText → DrawTextW/A
#ifdef DrawText
#undef DrawText
#endif

namespace nkentseu {
	namespace renderer {

		class NkRender2D;
		class NkRender3D;
		class NkMeshSystem;

		// =========================================================================
		// Callbacks pour backend de texte custom (FreeType, DirectWrite, etc.)
		// =========================================================================
		/// @brief Fonction qui charge une police.
		using NkTextLoadFn = bool (*)(const char *path, float32 sizePx, void *user, void **outHandle);
		/// @brief Fonction qui donne le dessin d'un caractère.
		using NkTextGlyphFn = bool (*)(void *handle, uint32 cp, uint8 *atlasPx, int32 atlasW, int32 ax, int32 ay,
									   int32 gw, int32 gh, void *user, float32 *outAx, float32 *outU0, float32 *outV0,
									   float32 *outU1, float32 *outV1, float32 *outX0, float32 *outY0, float32 *outX1,
									   float32 *outY1);
		/// @brief Fonction qui donne les mesures d'une police.
		using NkTextMetricsFn = void (*)(void *handle, void *user, float32 *outAscent, float32 *outDescent,
										 float32 *outLineH);
		/// @brief Fonction qui détruit une police chargée.
		using NkTextDestroyFn = void (*)(void *handle, void *user);

		/// @brief Les fonctions de chargement de police fournies par l'application.
		struct NkTextFontLoaderDesc {
				NkTextLoadFn Load = nullptr; ///< Chargement.
				NkTextGlyphFn GetGlyph = nullptr; ///< Dessin d'un caractère.
				NkTextMetricsFn Metrics = nullptr; ///< Mesures.
				NkTextDestroyFn Destroy = nullptr; ///< Destruction.
				void *userData = nullptr; ///< Donnée passée aux fonctions.

				/// @brief Dit si les fonctions obligatoires sont fournies.
				/// @return Vrai si oui.
				bool IsValid() const {
					return Load && GetGlyph && Metrics && Destroy;
				}
		};

		/**
		 * @brief police chargée (NKFont ou custom)
		 */
		struct NkFontEntry {
				NkFontHandle handle; ///< Identifiant de la police.
				NkTexHandle atlasTexture; ///< Texture de l'atlas.
				bool isSDF = false; ///< Vrai pour un champ de distance.
				bool isCustom = false; ///< Vrai pour un chargeur de l'application.
				float32 sizePixels = 16.f; ///< Taille en pixels.
				float32 ascent = 0.f; ///< Hauteur au-dessus de la ligne.
				float32 descent = 0.f; ///< Profondeur sous la ligne.
				float32 lineH = 0.f; ///< Hauteur de ligne.

				/// @brief NKFont backend
				NkFont *nkfFont = nullptr;
				NkFontAtlas *nkfAtlas = nullptr; ///< Atlas des caractères.

				/// @brief Custom backend
				void *mHandle = nullptr;
				NkTextFontLoaderDesc mCustom; ///< Fonctions de l'application.
		};

		// =========================================================================
		// NkTextRenderer
		// =========================================================================
		/// @brief Le moteur de texte : polices, mesure et dessin.
		class NkTextRenderer {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkTextRenderer() = default;
				/// @brief Libère le moteur.
				~NkTextRenderer();

				/// @brief Initialise le moteur.
				/// @param device Périphérique.
				/// @param texLib Textures.
				/// @param r2d Moteur 2D.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkTextureLibrary *texLib, NkRender2D *r2d);
				/// @brief Libère les polices.
				void Shutdown();

				// ── Chargement de polices ─────────────────────────────────────────────
				/// @brief Backend NKFont (défaut)
				NkFontHandle LoadFont(const char *path, float32 sizePx, bool sdf = false);
				/// @brief Charge une police depuis la mémoire.
				/// @param data Octets.
				/// @param size Nombre d'octets.
				/// @param sizePx Taille en pixels.
				/// @param sdf Vrai pour un champ de distance.
				/// @return L'identifiant.
				NkFontHandle LoadFontFromMemory(const uint8 *data, uint32 size, float32 sizePx, bool sdf = false);
				/// @brief Police embarquée (NKFont default font)
				NkFontHandle GetDefaultFont();

				/// @brief Backend custom
				NkFontHandle LoadFontCustom(const char *path, float32 sizePx, const NkTextFontLoaderDesc &desc);

				/// @brief Libère une police.
				/// @param handle Identifiant, remis à vide.
				void UnloadFont(NkFontHandle &handle);

				// ── Rendu 2D (délègue à NkRender2D) ──────────────────────────────────
				/// @brief Dessine un texte.
				/// @param pos Position.
				/// @param text Texte.
				/// @param font Police.
				/// @param size Taille.
				/// @param colorRGBA Couleur.
				void DrawText(NkVec2f pos, const char *text, NkFontHandle font, float32 size,
							  uint32 colorRGBA = 0xFFFFFFFF);
				/// @brief Dessine un texte centré dans un rectangle.
				/// @param bounds Rectangle.
				/// @param text Texte.
				/// @param font Police.
				/// @param size Taille.
				/// @param colorRGBA Couleur.
				void DrawTextCentered(NkRectF bounds, const char *text, NkFontHandle font, float32 size,
									  uint32 colorRGBA = 0xFFFFFFFF);
				/// @brief Dessine un texte placé dans le monde.
				/// @param worldPos Position.
				/// @param viewProj Matrice vue-projection.
				/// @param vpW Largeur de la vue.
				/// @param vpH Hauteur de la vue.
				/// @param text Texte.
				/// @param font Police.
				/// @param size Taille.
				/// @param colorRGBA Couleur.
				void DrawTextWorld(NkVec3f worldPos, const NkMat4f &viewProj, uint32 vpW, uint32 vpH, const char *text,
								   NkFontHandle font, float32 size, uint32 colorRGBA = 0xFFFFFFFF);

				// ── Mesure ────────────────────────────────────────────────────────────
				/// @brief La taille d'un texte.
				/// @param text Texte.
				/// @param font Police.
				/// @param size Taille.
				/// @return Largeur et hauteur.
				NkVec2f CalcTextSize(const char *text, NkFontHandle font, float32 size) const;
				/// @brief La largeur d'un texte.
				/// @param text Texte.
				/// @param font Police.
				/// @param size Taille.
				/// @return La largeur.
				float32 CalcTextWidth(const char *text, NkFontHandle font, float32 size) const;

				// ── Extrusion 3D (via NKFont) ─────────────────────────────────────────
				/// @brief Retourne un handle de mesh utilisable dans NkRender3D
				NkMeshHandle ExtrudeText3D(const char *text, NkFontHandle font, float32 scale, float32 depth,
										   NkMeshSystem *meshSys, const NkMat4f &transform = NkMat4f::Identity());

				// ── Flush (appelé en fin de frame par NkRendererImpl) ─────────────────
				/// @brief Enregistre les textes en attente.
				/// @param cmd Liste de commandes.
				void FlushPending(NkICommandBuffer *cmd);

			private:
				NkIDevice *mDevice = nullptr;
				NkTextureLibrary *mTexLib = nullptr;
				NkRender2D *mRender2D = nullptr;
				uint64 mNextId = 1;

				NkVector<NkFontEntry *> mFonts;
				NkFontHandle mDefaultFont;

				NkFontEntry *FindEntry(NkFontHandle h) const;
				NkFontHandle AllocHandle();
				bool BuildAtlasTexture(NkFontEntry *e);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKTEXTRENDERER_H__
