/**
 * @file NkOpenGLRenderer2D.h
 * @brief Le moteur de rendu 2D du backend OpenGL (OpenGL 3.3 core ou OpenGL ES 3.0).
 * @details OpenGL 2D renderer backend
 *          Extends NkBatchRenderer2D; implements SubmitBatches + UploadProjection.
 *          Requires OpenGL 3.3 core or GLES 3.0.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKOPENGLRENDERER2D_H__
#define __NKENTSEU_NKCANVAS_NKOPENGLRENDERER2D_H__
#include "NKCanvas/Renderer/Batch/NkBatchRenderer2D.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"

namespace nkentseu {
	namespace renderer {

		/**
		 * @class NkOpenGLRenderer2D
		 * @brief Le moteur de rendu 2D OpenGL (OpenGL 3.3 core ou GLES 3.0) : il hérite du regroupement de
		 *        NkBatchRenderer2D et soumet les lots par un programme GLSL, un VAO et une texture blanche 1x1 pour la
		 *        géométrie sans texture. Initialize installe aussi les tables de NkTexture, NkShader et NkRenderTexture
		 *        : c'est le seul moteur qui donne à NkShader un vrai dorsal.
		 * @ingroup CanvasModule
		 */
		class NkOpenGLRenderer2D final : public NkBatchRenderer2D {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkOpenGLRenderer2D() = default;

				/// @brief Détruit l'objet et libère ses ressources.
				~NkOpenGLRenderer2D() override {
					if (IsValid())
						Shutdown();
				}

				/// @brief NkIRenderer2D
				bool Initialize(NkIGraphicsContext *ctx) override;
				/// @brief Libère les ressources.
				void Shutdown() override;

				/// @brief Dit si l'objet est initialisé et utilisable.
				bool IsValid() const override {
					return mIsValid;
				}

				/// @brief Efface la cible avec une couleur.
				void Clear(const NkColor2D &col) override;

				// GPU texture ops (called by NkTexture)
				/**
				 * @fn CreateGLTexture
				 * @brief Crée une texture OpenGL 2D RGBA8, filtrée en linéaire et bornée au bord (CLAMP_TO_EDGE), et la
				 *        laisse liée. Si des pixels sont donnés, tout le contenu est parcouru et un avertissement est
				 *        écrit quand aucun pixel n'est visible (couleur et opacité non nulles).
				 * @param w Largeur en pixels.
				 * @param h Hauteur en pixels.
				 * @param rgba Les pixels RGBA8, ligne par ligne (w * h * 4 octets), ou nullptr pour une texture au
				 *             contenu indéfini.
				 * @return Le nom de texture OpenGL (0 si OpenGL n'en a pas donné).
				 */
				static uint32 CreateGLTexture(uint32 w, uint32 h, const uint8 *rgba);
				/**
				 * @fn UpdateGLTexture
				 * @brief Remplace une zone d'une texture existante (glTexSubImage2D) ; la texture reste liée.
				 * @param id Le nom de texture OpenGL.
				 * @param x Bord gauche de la zone, en pixels.
				 * @param y Bord haut de la zone, en pixels.
				 * @param w Largeur de la zone.
				 * @param h Hauteur de la zone.
				 * @param rgba Les pixels RGBA8 de la zone (w * h * 4 octets).
				 */
				static void UpdateGLTexture(uint32 id, uint32 x, uint32 y, uint32 w, uint32 h, const uint8 *rgba);
				/**
				 * @fn DeleteGLTexture
				 * @brief Détruit une texture OpenGL et l'ôte de la liste des textures à niveaux de détail (le nom peut
				 *        être réemployé par OpenGL).
				 * @param id Le nom de texture OpenGL.
				 */
				static void DeleteGLTexture(uint32 id);
				/**
				 * @fn SetGLTextureFilter
				 * @brief Change le filtrage d'une texture : NkTextureFilter::NK_TextureFilter_Nearest donne le plus
				 *        proche et ignore les niveaux de détail ; sinon le filtrage est linéaire, et trilinéaire si la
				 *        texture a des niveaux.
				 * @param id Le nom de texture OpenGL.
				 * @param filter Le filtrage voulu.
				 */
				static void SetGLTextureFilter(uint32 id, NkTextureFilter filter);
				/**
				 * @fn SetGLTextureWrap
				 * @brief Change la répétition d'une texture sur les deux axes : NkTextureWrap::NK_TextureWrap_Repeat,
				 *        NkTextureWrap::NK_TextureWrap_Mirror_Repeat, sinon bornée au bord.
				 * @param id Le nom de texture OpenGL.
				 * @param wrap La répétition voulue.
				 */
				static void SetGLTextureWrap(uint32 id, NkTextureWrap wrap);

				// GPU shader ops (called by NkShader via dispatch). GLSL vert+frag.
				struct NkShaderSources_OpaqueFwd; // pour eviter d'inclure NkShaderBackend.h ici
				/**
				 * @fn CreateGLShader
				 * @brief Compile les deux étages GLSL (sources.glslVert et sources.glslFrag) et les lie en un programme
				 *        ; les erreurs de compilation et de liaison sont écrites au journal.
				 * @param sources Les sources du shader ; seules les deux sources GLSL servent ici.
				 * @return Le programme OpenGL, ou 0 si une source manque ou si la compilation ou la liaison échoue.
				 */
				static uint32 CreateGLShader(const struct NkShaderSources &sources);
				/**
				 * @fn DestroyGLShader
				 * @brief Détruit un programme OpenGL (rien si id vaut 0).
				 * @param id Le programme à détruire.
				 */
				static void DestroyGLShader(uint32 id);
				/**
				 * @fn UseGLShader
				 * @brief Active un programme (glUseProgram). 0 délie : le moteur reprend son propre programme au
				 *        prochain envoi de lots.
				 * @param id Le programme, ou 0.
				 */
				static void UseGLShader(uint32 id);
				/**
				 * @fn SetGLShaderFloat
				 * @brief Écrit un float dans une variable uniforme. Le programme est activé et le reste ; rien si id
				 *        vaut 0 ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom de la variable uniforme dans le GLSL.
				 * @param v La valeur.
				 */
				static void SetGLShaderFloat(uint32 id, const char *name, float v);
				/**
				 * @fn SetGLShaderVec2
				 * @brief Écrit un vec2 dans une variable uniforme. Le programme est activé et le reste ; rien si id
				 *        vaut 0 ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom de la variable uniforme dans le GLSL.
				 * @param x Première composante.
				 * @param y Deuxième composante.
				 */
				static void SetGLShaderVec2(uint32 id, const char *name, float x, float y);
				/**
				 * @fn SetGLShaderVec3
				 * @brief Écrit un vec3 dans une variable uniforme. Le programme est activé et le reste ; rien si id
				 *        vaut 0 ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom de la variable uniforme dans le GLSL.
				 * @param x Première composante.
				 * @param y Deuxième composante.
				 * @param z Troisième composante.
				 */
				static void SetGLShaderVec3(uint32 id, const char *name, float x, float y, float z);
				/**
				 * @fn SetGLShaderVec4
				 * @brief Écrit un vec4 dans une variable uniforme. Le programme est activé et le reste ; rien si id
				 *        vaut 0 ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom de la variable uniforme dans le GLSL.
				 * @param x Première composante.
				 * @param y Deuxième composante.
				 * @param z Troisième composante.
				 * @param w Quatrième composante.
				 */
				static void SetGLShaderVec4(uint32 id, const char *name, float x, float y, float z, float w);
				/**
				 * @fn SetGLShaderMat4
				 * @brief Écrit une mat4 dans une variable uniforme, sans transposition. Le programme est activé et le
				 *        reste ; rien si id vaut 0, si mat16 est nul ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom de la variable uniforme dans le GLSL.
				 * @param mat16 Les 16 valeurs de la matrice, colonne par colonne.
				 */
				static void SetGLShaderMat4(uint32 id, const char *name, const float *mat16);
				/**
				 * @fn SetGLShaderTexture
				 * @brief Lie une texture à une unité de texture et écrit le numéro de cette unité dans un sampler2D. Le
				 *        programme est activé et le reste ; rien si id vaut 0 ou si la variable n'existe pas.
				 * @param id Le programme.
				 * @param name Le nom du sampler2D dans le GLSL.
				 * @param texGPUId Le nom de texture OpenGL à lier.
				 * @param slot L'unité de texture (0 pour GL_TEXTURE0).
				 */
				static void SetGLShaderTexture(uint32 id, const char *name, uint32 texGPUId, uint32 slot);

				// GPU render-texture ops (FBO + color attachment 2D RGBA8).
				/**
				 * @fn CreateGLRenderTexture
				 * @brief Crée une cible de rendu : un framebuffer et sa texture couleur RGBA8 (linéaire, bornée au
				 *        bord). Il y a 32 places en tout, partagées par tout le processus.
				 * @param w Largeur en pixels.
				 * @param h Hauteur en pixels.
				 * @return La poignée (place + 1, de 1 à 32), ou 0 si les fonctions de framebuffer manquent, si les 32
				 *         places sont prises ou si le framebuffer est incomplet.
				 */
				static uint32 CreateGLRenderTexture(uint32 w, uint32 h);
				/**
				 * @fn DestroyGLRenderTexture
				 * @brief Détruit le framebuffer et la texture couleur d'une poignée, et libère sa place (rien pour une
				 *        poignée invalide ou libre).
				 * @param handle La poignée rendue par CreateGLRenderTexture.
				 */
				static void DestroyGLRenderTexture(uint32 handle);
				/**
				 * @fn BindGLRenderTexture
				 * @brief Dirige le dessin vers la cible de rendu. Le framebuffer lié jusque-là est retenu pour
				 *        UnbindGLRenderTexture, sur un seul niveau : deux liaisons de suite perdent le premier.
				 * @param handle La poignée rendue par CreateGLRenderTexture.
				 */
				static void BindGLRenderTexture(uint32 handle);
				/**
				 * @fn UnbindGLRenderTexture
				 * @brief Remet le framebuffer retenu par BindGLRenderTexture (0, l'écran, si rien n'était retenu).
				 */
				static void UnbindGLRenderTexture();
				/**
				 * @fn GetGLRenderTextureColorId
				 * @brief Donne la texture couleur d'une cible de rendu, pour la dessiner comme une texture.
				 * @param handle La poignée rendue par CreateGLRenderTexture.
				 * @return Le nom de texture OpenGL, ou 0 pour une poignée invalide ou libre.
				 */
				static uint32 GetGLRenderTextureColorId(uint32 handle);

			protected:
				void BeginBackend() override;
				void EndBackend() override;
				void SubmitBatches(const NkBatchGroup *groups, uint32 groupCount, const NkVertex2D *verts,
								   uint32 vCount, const uint32 *idx, uint32 iCount) override;
				void UploadProjection(const float32 proj[16]) override;
				void ApplyScissor(bool enabled, const NkRect2i &rect) override;

			private:
				bool CompileShader();
				void SetupVAO();
				void ApplyBlendMode(NkBlendMode mode);
				void BindTexture(const NkTexture *tex);

				NkIGraphicsContext *mCtx = nullptr;
				bool mIsValid = false;

				// Objets GL (gardés en uint32 pour ne pas inclure les en-têtes GL ici).
				uint32 mProgram = 0;
				uint32 mVAO = 0;
				uint32 mVBO = 0;
				uint32 mEBO = 0;
				int32 mUniformProj = -1; // uniform location: u_Projection
				int32 mUniformTex = -1;	 // uniform location: u_Texture

				uint32 mLastBoundTexId = 0;
				NkBlendMode mLastBlend = NkBlendMode::NK_BlendMode_None;

				// Texture blanche 1x1 pour la géométrie sans texture.
				uint32 mWhiteTexId = 0;
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKOPENGLRENDERER2D_H__
