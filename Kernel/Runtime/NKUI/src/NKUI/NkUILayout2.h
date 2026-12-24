#pragma once

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: OpenGL renderer adapter declarations used by NKUI demos/tests.
 * Main data: GL resources, shaders, upload and submit interface.
 * Change this file when: OpenGL-specific UI rendering path changes.
 */
/**
 * @File    NkUILayout2.h
 * @Brief   SaveLayout / LoadLayout JSON + ColorPicker complet.
 * @Author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @License Proprietary - All Rights Reserved (see LICENSE)
 */
#include "NKUI/NkUIWindow.h"
#include "NKUI/NkUIDock.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  SaveLayout / LoadLayout — persistance de la configuration UI
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUILayoutSerializer {
				/**
				 * @brief @Brief Sauvegarde la configuration des fenêtres et du dock en JSON.
				 * Format :
				 * {
				 *   "windows": [
				 *     {"name":"Propriétés","x":100,"y":100,"w":400,"h":300,
				 *      "open":true,"collapsed":false,"scrollY":0.0}
				 *   ],
				 *   "dock": {
				 *     "nodes": [
				 *       {"id":0,"type":"splitH","ratio":0.5,"children":[1,2]},
				 *       {"id":1,"type":"leaf","windows":["Propriétés","Console"],"active":0},
				 *       {"id":2,"type":"leaf","windows":["Viewport"],"active":0}
				 *     ],
				 *     "root":0
				 *   }
				 * }
				 * @param wm À ÉCRIRE
				 * @param dm À ÉCRIRE
				 * @param path À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Save(const NkUIWindowManager &wm, const NkUIDockManager &dm, const char *path) noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @param wm À ÉCRIRE
				 * @param dm À ÉCRIRE
				 * @param path À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Load(NkUIWindowManager &wm, NkUIDockManager &dm, const char *path) noexcept;

				// En mémoire (buffer à libérer avec free())
				/**
				 * @brief À ÉCRIRE
				 * @param wm À ÉCRIRE
				 * @param dm À ÉCRIRE
				 * @param outJson À ÉCRIRE
				 * @param outLen À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool SaveToMemory(const NkUIWindowManager &wm, const NkUIDockManager &dm, char *&outJson,
										 usize &outLen) noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @param wm À ÉCRIRE
				 * @param dm À ÉCRIRE
				 * @param json À ÉCRIRE
				 * @param len À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool LoadFromMemory(NkUIWindowManager &wm, NkUIDockManager &dm, const char *json,
										   usize len) noexcept;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  ColorPicker complet — HSV + sliders RGB/A + hex input
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIColorPickerFull {
				/**
				 * @brief @Brief Affiche un color picker complet dans un popup ou une fenêtre.
				 * @return true si la couleur a changé.
				 *
				 * Composants :
				 *   - Carré SV (saturation/valeur) avec gradient
				 *   - Barre de teinte (hue strip)
				 *   - Barre d'opacité (alpha strip) avec damier
				 *   - Sliders RGBA (0-255)
				 *   - Input hexadécimal (#RRGGBBAA)
				 *   - Prévisualisation ancienne/nouvelle couleur
				 * @param ctx À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param color À ÉCRIRE
				 */
				static bool Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUILayoutStack &ls,
								 const char *id, NkColor &color) noexcept;

				// Conversions HSV ↔ RGB
				/**
				 * @brief À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param g À ÉCRIRE
				 * @param b À ÉCRIRE
				 * @param h À ÉCRIRE
				 * @param s À ÉCRIRE
				 * @param v À ÉCRIRE
				 */
				static void RGBtoHSV(uint8 r, uint8 g, uint8 b, float32 &h, float32 &s, float32 &v) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param h À ÉCRIRE
				 * @param s À ÉCRIRE
				 * @param v À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param g À ÉCRIRE
				 * @param b À ÉCRIRE
				 */
				static void HSVtoRGB(float32 h, float32 s, float32 v, uint8 &r, uint8 &g, uint8 &b) noexcept;

			private:
				// État persistant par ID
				struct State {
						NkUIID id = 0;
						float32 h = 0, s = 1, v = 1, a = 1; // HSV + alpha [0,1]
						char hexBuf[12] = "#FFFFFFFF";
						bool hexDirty = false;
				};

				static State sStates[16];
				static int32 sNumStates;
				static State *FindOrCreate(NkUIID id) noexcept;

				static void DrawSVSquare(NkUIContext &ctx, NkUIDrawList &dl, NkRect r, float32 h, float32 &s,
										 float32 &v) noexcept;
				static void DrawHueBar(NkUIContext &ctx, NkUIDrawList &dl, NkRect r, float32 &h) noexcept;
				static void DrawAlphaBar(NkUIContext &ctx, NkUIDrawList &dl, NkRect r, float32 h, float32 s, float32 v,
										 float32 &a) noexcept;
				static void DrawPreview(NkUIDrawList &dl, NkRect r, NkColor oldCol, NkColor newCol) noexcept;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  Intégration NKFont dans NkUIFont
		//  (activé avec #define NKUI_WITH_NKFONT avant d'inclure NkUI.h)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIFontNKFont {
				/**
				 * @brief @Brief Charge une police TTF/OTF/WOFF/WOFF2 via NKFont
				 *        et l'intègre dans un NkUIFont pour le rendu NkUI.
				 *
				 * Nécessite NKUI_WITH_NKFONT.
				 * La police est rastérisée dans un atlas 512×512 Gray8.
				 *
				 * @param fontData  Données brutes du fichier police
				 * @param dataSize  Taille en octets
				 * @param pixelSize Taille en pixels (ex: 14.f)
				 * @param atlas     Atlas de destination
				 * @param outFont   Police de sortie
				 * @return true si succès
				 */
				static bool Load(const uint8 *fontData, usize dataSize, float32 pixelSize, NkUIFontAtlas &atlas,
								 NkUIFont &outFont) noexcept;

				/**
				 * @brief Charge depuis un fichier .ttf/.otf/.woff/.woff2
				 * @param path À ÉCRIRE
				 * @param pixelSize À ÉCRIRE
				 * @param atlas À ÉCRIRE
				 * @param outFont À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool LoadFile(const char *path, float32 pixelSize, NkUIFontAtlas &atlas,
									 NkUIFont &outFont) noexcept;

				/**
				 * @brief Ajoute une plage de glyphes à l'atlas (ex: ASCII 32-127, Latin 128-255)
				 * @param font À ÉCRIRE
				 * @param atlas À ÉCRIRE
				 * @param first À ÉCRIRE
				 * @param last À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool AddGlyphRange(NkUIFont &font, NkUIFontAtlas &atlas, uint32 first, uint32 last) noexcept;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUIOpenGLRenderer — backend GPU OpenGL (temps réel)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUIOpenGLRenderer {
				/**
				 * @Brief Backend OpenGL pour NkUIRenderer.
				 *
				 * Nécessite un contexte OpenGL 3.3+ Core Profile actif.
				 * Gère : VAO/VBO/EBO, shader GLSL, atlas texture, clip rect scissor.
				 *
				 * Usage :
				 *   NkUIOpenGLRenderer gl;
				 *   gl.Init(1280, 720);
				 *   // ... boucle ...
				 *   gl.BeginFrame(1280, 720);
				 *   gl.Submit(ctx);
				 *   gl.EndFrame();
				 *   gl.Destroy();
				 */

				// ── Shaders GLSL (inlined) ────────────────────────────────────────────────
				static const char *kVertSrc;
				static const char *kFragSrc;

				// ── État OpenGL ───────────────────────────────────────────────────────────
				uint32 mVAO = 0, mVBO = 0, mEBO = 0;
				uint32 mShader = 0;
				uint32 mFontTex = 0;
				int32 mW = 0, mH = 0;
				bool mInitialized = false;

				/**
				 * @brief À ÉCRIRE
				 * @param w À ÉCRIRE
				 * @param h À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				bool Init(int32 w, int32 h) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void Destroy() noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param w À ÉCRIRE
				 * @param h À ÉCRIRE
				 */
				void BeginFrame(int32 w, int32 h) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 */
				void Submit(const NkUIContext &ctx) noexcept;
				/**
				 * @brief À ÉCRIRE
				 */
				void EndFrame() noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @param pixels À ÉCRIRE
				 * @param w À ÉCRIRE
				 * @param h À ÉCRIRE
				 * @param channels À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				uint32 UploadTexture(const uint8 *pixels, int32 w, int32 h, int32 channels) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param id À ÉCRIRE
				 */
				void FreeTexture(uint32 id) noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param fbW À ÉCRIRE
				 * @param fbH À ÉCRIRE
				 */
				void SubmitDrawList(const NkUIDrawList &dl, int32 fbW, int32 fbH) noexcept;

				// Compile un shader, retourne l'ID GL ou 0 si erreur
				/**
				 * @brief À ÉCRIRE
				 * @param type À ÉCRIRE
				 * @param src À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static uint32 CompileShader(uint32 type, const char *src) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param vert À ÉCRIRE
				 * @param frag À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static uint32 LinkProgram(uint32 vert, uint32 frag) noexcept;
		};
	} // namespace nkui
} // namespace nkentseu
