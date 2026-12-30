/**
 * @file NkUILayout2.h
 * @brief SaveLayout / LoadLayout JSON + ColorPicker complet.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUILAYOUT2_H__
#define __NKENTSEU_NKUI_NKUILAYOUT2_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: OpenGL renderer adapter declarations used by NKUI demos/tests.
 * Main data: GL resources, shaders, upload and submit interface.
 * Change this file when: OpenGL-specific UI rendering path changes.
 */
#include "NKUI/NkUIWindow.h"
#include "NKUI/NkUIDock.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  SaveLayout / LoadLayout : persistance de la configuration UI
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUILayoutSerializer
		 * @brief Enregistre et relit la disposition de l'interface (fenêtres et arbre d'arrimage) en JSON, dans un
		 *        fichier ou en mémoire.
		 */
		struct NKUI_API NkUILayoutSerializer {
				/**
				 * @fn Save
				 * @brief Écrit dans un fichier, en JSON, la disposition des fenêtres et de l'arrimage.
				 * @param wm Les fenêtres à enregistrer (nom, position, taille, ouverte, repliée, défilement).
				 * @param dm L'arbre d'arrimage à enregistrer.
				 * @param path Chemin du fichier, écrasé s'il existe.
				 * @return Vrai si le fichier est écrit ; faux si la mise en JSON ou l'ouverture échoue.
				 * @note Les clés écrites (relevées dans SaveToMemory le 24/12/2026) : "windows", une entrée par
				 *       fenêtre (name, x, y, w, h, open, collapsed, maximized toujours faux, scrollY) ; "dock", avec
				 *       root puis "nodes", une entrée par nœud (idx, type en entier NkUIDockNodeType, ratio, c0, c1,
				 *       parent, active, wins = noms des fenêtres). L'ancien exemple de ce commentaire, qui ne
				 *       correspondait pas au code, est gardé dans Docs/exemples/Runtime/NKUI/a_compiler/NkUILayout2.md.
				 */
				static bool Save(const NkUIWindowManager &wm, const NkUIDockManager &dm, const char *path) noexcept;

				/**
				 * @fn Load
				 * @brief Relit un fichier écrit par Save et l'applique aux fenêtres et à l'arrimage.
				 * @param wm Les fenêtres à mettre à jour (retrouvées par leur nom).
				 * @param dm L'arbre d'arrimage à reconstruire.
				 * @param path Chemin du fichier.
				 * @return Vrai si le fichier est lu et appliqué ; faux s'il est absent, vide ou illisible.
				 */
				static bool Load(NkUIWindowManager &wm, NkUIDockManager &dm, const char *path) noexcept;

				// En mémoire (buffer à libérer avec free())
				/**
				 * @fn SaveToMemory
				 * @brief Met la disposition en JSON dans un tampon neuf (64 Kio au plus).
				 * @param wm Les fenêtres à enregistrer.
				 * @param dm L'arbre d'arrimage à enregistrer.
				 * @param outJson Reçoit le tampon, terminé par un zéro, alloué par memory::NkAlloc : l'appelant le
				 *                libère par memory::NkFree.
				 * @param outLen Reçoit la longueur du texte, sans le zéro final.
				 * @return Vrai en cas de succès ; faux si l'allocation échoue.
				 */
				static bool SaveToMemory(const NkUIWindowManager &wm, const NkUIDockManager &dm, char *&outJson,
										 usize &outLen) noexcept;

				/**
				 * @fn LoadFromMemory
				 * @brief Applique une disposition JSON en mémoire aux fenêtres et à l'arrimage (lecture minimale des
				 *        clés connues).
				 * @param wm Les fenêtres à mettre à jour.
				 * @param dm L'arbre d'arrimage à reconstruire.
				 * @param json Le texte JSON, terminé par un zéro.
				 * @param len Sa longueur (non utilisée : le zéro final fait foi).
				 * @return Faux si json est nul ; vrai sinon.
				 */
				static bool LoadFromMemory(NkUIWindowManager &wm, NkUIDockManager &dm, const char *json,
										   usize len) noexcept;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  ColorPicker complet : HSV + sliders RGB/A + hex input
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIColorPickerFull
		 * @brief Sélecteur de couleur complet : carré saturation et valeur, barres de teinte et d'opacité, curseurs
		 *        RGBA, saisie hexadécimale, aperçu ancienne et nouvelle couleur. Un état par identifiant est gardé par
		 *        NKUI.
		 */
		struct NKUI_API NkUIColorPickerFull {
				/**
				 * @fn Draw
				 * @brief Sélecteur de couleur complet, placé dans la mise en page courante.
				 *
				 * Composants :
				 *   - Carré SV (saturation/valeur) avec gradient
				 *   - Barre de teinte (hue strip)
				 *   - Barre d'opacité (alpha strip) avec damier
				 *   - Sliders RGBA (0-255)
				 *   - Input hexadécimal (#RRGGBBAA)
				 *   - Prévisualisation ancienne/nouvelle couleur
				 *
				 * @return true si la couleur a changé.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police.
				 * @param ls La pile des mises en page (le sélecteur y prend sa place).
				 * @param id Identifiant texte du sélecteur.
				 * @param color La couleur, MODIFIÉE quand l'utilisateur la change.
				 */
				static bool Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUILayoutStack &ls,
								 const char *id, NkColor &color) noexcept;

				// Conversions HSV ↔ RGB
				/**
				 * @fn RGBtoHSV
				 * @brief Convertit une couleur RVB en teinte, saturation, valeur.
				 * @param r Rouge, de 0 à 255.
				 * @param g Vert, de 0 à 255.
				 * @param b Bleu, de 0 à 255.
				 * @param h Reçoit la teinte, de 0 à 1 (un tour complet).
				 * @param s Reçoit la saturation, de 0 à 1.
				 * @param v Reçoit la valeur, de 0 à 1.
				 */
				static void RGBtoHSV(uint8 r, uint8 g, uint8 b, float32 &h, float32 &s, float32 &v) noexcept;
				/**
				 * @fn HSVtoRGB
				 * @brief Convertit teinte, saturation, valeur en couleur RVB.
				 * @param h Teinte, de 0 à 1.
				 * @param s Saturation, de 0 à 1.
				 * @param v Valeur, de 0 à 1.
				 * @param r Reçoit le rouge, de 0 à 255.
				 * @param g Reçoit le vert, de 0 à 255.
				 * @param b Reçoit le bleu, de 0 à 255.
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

				static State mStates[16];
				static int32 mNumStates;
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
		 * @struct NkUIFontNKFont
		 * @brief Pont NKFont prévu pour charger une police dans un NkUIFont. Ses trois fonctions sont des bouchons qui
		 *        rendent faux : utiliser NkUIFontManager.
		 */
		struct NKUI_API NkUIFontNKFont {
				/**
				 * @fn Load
				 * @brief Bouchon : rend toujours faux, rien n'est chargé. Le chargement réel d'une police passe par
				 *        NkUIFontManager::LoadFromMemory ou NkUIFontManager::LoadFromFile.
				 *
				 * Prévu à l'origine : lire une police TTF, OTF, WOFF ou WOFF2 par NKFont dans un atlas 512 x 512 en
				 * niveaux de gris (option NKUI_WITH_NKFONT), jamais écrit.
				 *
				 * @param fontData  Données brutes du fichier police
				 * @param dataSize  Taille en octets
				 * @param pixelSize Taille en pixels (ex: 14.f)
				 * @param atlas     Atlas de destination
				 * @param outFont   Police de sortie
				 * @return Toujours faux (bouchon).
				 */
				static bool Load(const uint8 *fontData, usize dataSize, float32 pixelSize, NkUIFontAtlas &atlas,
								 NkUIFont &outFont) noexcept;

				/**
				 * @fn LoadFile
				 * @brief Bouchon : devait charger un fichier .ttf, .otf, .woff ou .woff2 ; rend toujours faux
				 * @param path Chemin du fichier de police.
				 * @param pixelSize Taille en pixels.
				 * @param atlas Atlas de destination.
				 * @param outFont Police de sortie.
				 * @return Toujours faux (bouchon).
				 */
				static bool LoadFile(const char *path, float32 pixelSize, NkUIFontAtlas &atlas,
									 NkUIFont &outFont) noexcept;

				/**
				 * @fn AddGlyphRange
				 * @brief Bouchon : devait ajouter une plage de glyphes à l'atlas ; rend toujours faux
				 * @param font Police à compléter.
				 * @param atlas Atlas de destination.
				 * @param first Premier point de code.
				 * @param last Dernier point de code.
				 * @return Toujours faux (bouchon).
				 */
				static bool AddGlyphRange(NkUIFont &font, NkUIFontAtlas &atlas, uint32 first, uint32 last) noexcept;
		};

		// ─────────────────────────────────────────────────────────────────────────────
		//  NkUIOpenGLRenderer : backend GPU OpenGL (temps réel)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIOpenGLRenderer
		 * @brief Moteur de rendu OpenGL 3.3 (contexte cœur actif requis) : tampons de sommets, nuanceur, textures,
		 *        découpe par ciseaux. Compilé seulement avec NKUI_WITH_OPENGL ; sinon toutes ses fonctions sont des
		 *        bouchons (Init rend faux).
		 */
		struct NKUI_API NkUIOpenGLRenderer {
				/**
				 * Moteur de rendu OpenGL de NKUI (voir le @brief de la structure).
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
				/** @brief Source GLSL du nuanceur de sommets, définie dans NkUILayout2.cpp. */
				static const char *kVertSrc;
				/** @brief Source GLSL du nuanceur de fragments, définie dans NkUILayout2.cpp. */
				static const char *kFragSrc;

				// ── État OpenGL ───────────────────────────────────────────────────────────
				uint32 VAO = 0, VBO = 0, EBO = 0; ///< tableau de sommets et tampons de sommets et d'indices OpenGL
				uint32 Shader = 0; ///< programme de nuanceurs
				uint32 FontTex = 0; ///< texture de la police
				int32 W = 0, H = 0; ///< taille de la zone de rendu, en pixels
				bool Initialized = false; ///< les ressources OpenGL sont créées

				/**
				 * @fn Init
				 * @brief Crée le nuanceur et les tampons.
				 * @param w Largeur de la cible en pixels.
				 * @param h Hauteur de la cible en pixels.
				 * @return Vrai si le nuanceur et les tampons sont prêts ; toujours faux sans NKUI_WITH_OPENGL.
				 */
				bool Init(int32 w, int32 h) noexcept;
				/**
				 * @fn Destroy
				 * @brief Libère le nuanceur, les tampons et la texture de police.
				 */
				void Destroy() noexcept;
				/**
				 * @fn BeginFrame
				 * @brief Prépare l'image : viewport, effacement, mélange alpha, ciseaux.
				 * @param w Largeur de la cible en pixels.
				 * @param h Hauteur de la cible en pixels.
				 */
				void BeginFrame(int32 w, int32 h) noexcept;
				/**
				 * @fn Submit
				 * @brief Dessine les couches du contexte, du fond vers le dessus.
				 * @param ctx Le contexte dont les couches sont dessinées.
				 */
				void Submit(const NkUIContext &ctx) noexcept;
				/**
				 * @fn EndFrame
				 * @brief Termine l'image (désactive les ciseaux).
				 */
				void EndFrame() noexcept;

				/**
				 * @fn UploadTexture
				 * @brief Crée une texture OpenGL.
				 * @param pixels Pixels source, ligne après ligne.
				 * @param w Largeur en pixels.
				 * @param h Hauteur en pixels.
				 * @param channels Composantes par pixel : 1 (rouge seul), 3 (RVB) ou 4 (RVBA).
				 * @return Le nom de la texture OpenGL ; 0 sans NKUI_WITH_OPENGL.
				 */
				uint32 UploadTexture(const uint8 *pixels, int32 w, int32 h, int32 channels) noexcept;
				/**
				 * @fn FreeTexture
				 * @brief Détruit une texture créée par UploadTexture.
				 * @param id Le nom de la texture OpenGL.
				 */
				void FreeTexture(uint32 id) noexcept;

				/**
				 * @fn SubmitDrawList
				 * @brief Dessine une liste de dessin.
				 * @param dl La liste de dessin.
				 * @param fbW Largeur de la cible en pixels.
				 * @param fbH Hauteur de la cible en pixels.
				 */
				void SubmitDrawList(const NkUIDrawList &dl, int32 fbW, int32 fbH) noexcept;

				// Compile un shader, retourne l'ID GL ou 0 si erreur
				/**
				 * @fn CompileShader
				 * @brief Compile un nuanceur.
				 * @param type GL_VERTEX_SHADER ou GL_FRAGMENT_SHADER.
				 * @param src Le source GLSL.
				 * @return Le nom OpenGL du nuanceur, ou 0 si la compilation échoue.
				 */
				static uint32 CompileShader(uint32 type, const char *src) noexcept;
				/**
				 * @fn LinkProgram
				 * @brief Lie un programme.
				 * @param vert Le nuanceur de sommets.
				 * @param frag Le nuanceur de fragments.
				 * @return Le nom OpenGL du programme, ou 0 si l'édition des liens échoue.
				 */
				static uint32 LinkProgram(uint32 vert, uint32 frag) noexcept;
		};
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUILAYOUT2_H__
