/**
 * @file NkShader.h
 * @brief Les nuanceurs écrits par l'application, à poser dans NkRenderStates.
 * @details Shader programmable user-ecrit (style SFML / Godot)
 *
 *          Permet a l'utilisateur d'attacher un shader custom a un draw via
 *          NkRenderStates::shader, pour faire scroll UV, distortion, color grading,
 *          effets pixel-art, etc. Architecture parallele a NkTexture :
 *            - Cette classe NkShader est l'objet user-facing (handle CPU + uniforms).
 *            - L'implementation reelle GPU est dans une **dispatch table backend**
 *              (NkShaderBackend.h) que chaque NkIRenderer2D peuple a Initialize().
 *            - PAS DE DEPENDANCE A NKRHI : NKCanvas reste autonome. Pas de
 *              cross-compile NkSL/SPIR-V/glslang ici (ce serait coupler).
 *
 *          MODE DE FONCTIONNEMENT : SOURCES MULTI-LANGAGE
 *            L'utilisateur fournit le source dans le langage du backend cible :
 *            GLSL pour OpenGL/GLES/Vulkan-via-glslangValidator, HLSL pour DX11/DX12,
 *            MSL pour Metal. Le backend selectionne la source qui lui correspond et
 *            ignore les autres. C'est compatible avec un workflow ou l'app fournit
 *            plusieurs sources (un par API) OU une seule source dans le langage du
 *            backend qu'elle sait dejà utiliser.
 *
 *            Exemple :
 *              const char* glsl_vert = R"(
 *                #version 330 core
 *                layout(location=0) in vec2 aPos;
 *                layout(location=1) in vec2 aUV;
 *                layout(location=2) in vec4 aCol;
 *                uniform mat4 uProjection;
 *                out vec2 vUV;
 *                out vec4 vCol;
 *                void main() {
 *                  gl_Position = uProjection * vec4(aPos, 0.0, 1.0);
 *                  vUV = aUV; vCol = aCol;
 *                }
 *              )";
 *              const char* glsl_frag = R"(
 *                #version 330 core
 *                in  vec2 vUV;
 *                in  vec4 vCol;
 *                uniform sampler2D uTex;
 *                uniform float uTime;
 *                out vec4 oColor;
 *                void main() {
 *                  vec2 modUV = vUV + vec2(uTime * 0.5, 0.0);  // <-- scroll UV
 *                  oColor = texture(uTex, fract(modUV)) * vCol;
 *                }
 *              )";
 *
 *              NkShader shader;
 *              shader.SetSourceGLSL(glsl_vert, glsl_frag);
 *              shader.Compile(renderer);
 *
 *              // Frame loop
 *              shader.SetFloat("uTime", t);
 *              NkRenderStates st = NkRenderStates::Default();
 *              st.shader  = &shader;
 *              st.texture = &myTex;
 *              target.Draw(sprite, st);
 *
 *          SOURCES PAR BACKEND
 *            - GLSL  : OpenGL desktop 3.3+, OpenGL ES 3.0+ (Android/Harmony/Web).
 *            - HLSL  : DX11 (sm5), DX12 (sm5_1).
 *            - MSL   : Metal 2.0+ (macOS/iOS), non livre encore (NkMetalRenderer2D
 *                      absent a 2026-05-30).
 *            - SPIRV : binaire pre-compile pour Vulkan (uint32_t* + size). L'utilisateur
 *                      peut le generer hors-engine (glslangValidator/shaderc).
 *
 *            Si la source pour le backend actif n'est pas fournie, Compile() retourne
 *            false et IsValid() reste a false. Pas de fallback (l'app sait quels
 *            backends elle vise).
 *
 *          UNIFORMS
 *            Set apres Compile(). L'identification est par nom string (resolu par le
 *            backend a la premiere ecriture, cache ulterieurement). Types courants :
 *            float, vec2/3/4, mat4, sampler2D (NkTexture).
 *
 *            Limitation : pas d'introspection (pas de GetUniformList) pour rester
 *            minimaliste. L'utilisateur connait son shader.
 *
 *          LIFECYCLE
 *            - Construction : etat invalide, pas de GPU id.
 *            - SetSource* : stocke le source ASCII.
 *            - Compile(renderer) : appelle le dispatch backend Create avec les
 *              sources stockees ; alloue le GPU id (uint32). Renvoie false sur
 *              echec de compilation/link (les erreurs sont loggees par le backend).
 *            - Destroy / dtor : libere via dispatch backend Destroy.
 *            - Non-copiable (handle GPU). Movable.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKSHADER_H__
#define __NKENTSEU_NKCANVAS_NKSHADER_H__

#include "NKCore/NkTypes.h"
#include "NKCanvas/Renderer/Core/NkRenderer2DTypes.h"

namespace nkentseu {
	namespace renderer {

		class NkIRenderer2D;
		class NkTexture;
		class NkTransform;

		/**
		 * @enum NkShaderStage
		 * @brief Etage de shader (vertex / fragment). Pas de geometry/compute pour
		 * l'instant (NKCanvas vise le 2D, NKRHI fournit le pipeline complet).
		 * @ingroup CanvasModule
		 */
		enum class NkShaderStage : uint8 {
			NK_ShaderStage_Vertex = 0, ///< Étage des sommets.
			NK_ShaderStage_Fragment = 1, ///< Étage des fragments.
		};

		/**
		 * @class NkShader
		 * @brief Un nuanceur écrit par l'application, à poser dans NkRenderStates::shader pour un dessin. La classe
		 *        garde les ADRESSES des sources (GLSL, HLSL, MSL, SPIR-V : elles ne sont pas copiées et doivent vivre
		 *        jusqu'à Compile), compile par la table NkShaderBackend installée par le dernier moteur 2D initialisé,
		 *        et pose les uniformes par nom. Aujourd'hui, seul OpenGL a un vrai backend ; les autres installent une
		 *        table « non prise en charge » et Compile échoue. Déplaçable, non copiable.
		 * @ingroup CanvasModule
		 */
		class NkShader {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkShader() noexcept = default;

				/// @brief Détruit l'objet et libère ses ressources.
				~NkShader() {
					Destroy();
				}

				/// @brief Non-copyable (GPU resource).
				NkShader(const NkShader &) = delete;
				/// @brief Affectation interdite.
				NkShader &operator=(const NkShader &) = delete;

				/// @brief Movable.
				NkShader(NkShader &&o) noexcept;
				/**
				 * @fn operator=
				 * @brief Prend le programme et les sources d'un autre nuanceur, après avoir libéré celui-ci ; l'autre
				 *        perd son programme.
				 * @param o Le nuanceur dont on prend le contenu.
				 * @return Ce nuanceur.
				 */
				NkShader &operator=(NkShader &&o) noexcept;

				// ── Sources par langage (set au moins une avant Compile) ────────
				/**
				 * @fn SetSourceGLSL
				 * @brief GLSL pour OpenGL/GLES. Donner les deux sources (vert + frag).
				 * @param vertexSrc La source du nuanceur de sommets, non copiée.
				 * @param fragmentSrc La source du nuanceur de fragments, non copiée.
				 */
				void SetSourceGLSL(const char *vertexSrc, const char *fragmentSrc);
				/**
				 * @fn SetSourceHLSL
				 * @brief HLSL pour DX11/DX12 (sm5 / sm5_1).
				 * @param vertexSrc La source du nuanceur de sommets, non copiée.
				 * @param fragmentSrc La source du nuanceur de pixels, non copiée.
				 */
				void SetSourceHLSL(const char *vertexSrc, const char *fragmentSrc);
				/**
				 * @fn SetSourceMSL
				 * @brief MSL pour Metal (macOS/iOS).
				 * @param vertexSrc La source du nuanceur de sommets, non copiée.
				 * @param fragmentSrc La source du nuanceur de fragments, non copiée.
				 */
				void SetSourceMSL(const char *vertexSrc, const char *fragmentSrc);
				/**
				 * @fn SetSourceSPIRV
				 * @brief SPIR-V binaire pre-compile pour Vulkan (uint32_t words).
				 * @param vertexCode Le code SPIR-V du nuanceur de sommets, non copié.
				 * @param vertexWords Le nombre de mots de 32 bits du code de sommets.
				 * @param fragmentCode Le code SPIR-V du nuanceur de fragments, non copié.
				 * @param fragmentWords Le nombre de mots de 32 bits du code de fragments.
				 */
				void SetSourceSPIRV(const uint32 *vertexCode, usize vertexWords, const uint32 *fragmentCode,
									usize fragmentWords);

				/**
				 * @fn Compile
				 * @brief Compile + link via le dispatch backend du renderer fourni.
				 * Le renderer doit avoir appele NkShaderSetBackend() a son Init.
				 * @param renderer Le moteur 2D ; il n'est pas lu (le backend est global au processus).
				 * @return Vrai si le backend a créé un programme ; faux si aucun backend n'est installé, si la source
				 *         de son langage manque, ou si la compilation échoue. Un programme précédent est libéré
				 *         d'abord.
				 */
				bool Compile(NkIRenderer2D &renderer);

				/**
				 * @fn Destroy
				 * @brief Libere le programme GPU (idempotent).
				 */
				void Destroy();

				// ── Uniformes (set apres Compile, avant Draw) ──────────────────
				/**
				 * @fn SetFloat
				 * @brief Pose un uniforme flottant ; ne fait rien si le nuanceur n'est pas compilé.
				 * @param name Le nom de l'uniforme.
				 * @param v La valeur.
				 */
				void SetFloat(const char *name, float32 v);
				/**
				 * @fn SetVec2
				 * @brief Pose un uniforme vec2 ; ne fait rien si le nuanceur n'est pas compilé.
				 * @param name Le nom de l'uniforme.
				 * @param v La valeur.
				 */
				void SetVec2(const char *name, NkVec2f v);
				/**
				 * @fn SetVec3
				 * @brief Pose un uniforme vec3 ; ne fait rien si le nuanceur n'est pas compilé.
				 * @param name Le nom de l'uniforme.
				 * @param x La composante x.
				 * @param y La composante y.
				 * @param z La composante z.
				 */
				void SetVec3(const char *name, float32 x, float32 y, float32 z);
				/**
				 * @fn SetVec4
				 * @brief Pose un uniforme vec4 ; ne fait rien si le nuanceur n'est pas compilé.
				 * @param name Le nom de l'uniforme.
				 * @param x La composante x.
				 * @param y La composante y.
				 * @param z La composante z.
				 * @param w La composante w.
				 */
				void SetVec4(const char *name, float32 x, float32 y, float32 z, float32 w);
				/**
				 * @fn SetColor
				 * @brief Pose une couleur comme uniforme vec4, chaque canal ramené de 0..255 à 0..1.
				 * @param name Le nom de l'uniforme.
				 * @param c La couleur.
				 */
				void SetColor(const char *name, const NkColor2D &c); // RGBA normalise [0..1]
				/**
				 * @fn SetMat4
				 * @brief Pose la matrice 4x4 d'une transformation 2D comme uniforme mat4.
				 * @param name Le nom de l'uniforme.
				 * @param t La transformation.
				 */
				void SetMat4(const char *name, const NkTransform &t);
				/**
				 * @fn SetMat4
				 * @brief Pose un uniforme mat4 depuis 16 flottants rangés par colonnes ; ne fait rien si le nuanceur
				 *        n'est pas compilé.
				 * @param name Le nom de l'uniforme.
				 * @param mat16 Les 16 flottants.
				 */
				void SetMat4(const char *name, const float32 *mat16); // raw 16 floats column-major
				/**
				 * @fn SetTexture
				 * @brief Lie une texture à un uniforme d'échantillonneur ; ne fait rien si le nuanceur n'est pas
				 *        compilé.
				 * @param name Le nom de l'uniforme d'échantillonneur.
				 * @param tex La texture ; nullptr lie l'identifiant 0.
				 * @param slot L'unité de texture (0 par défaut).
				 */
				void SetTexture(const char *name, const NkTexture *tex, uint32 slot = 0);

				// ── Etat ────────────────────────────────────────────────────────
				/**
				 * @fn IsValid
				 * @brief Dit si le nuanceur est compilé.
				 * @return Vrai si un programme existe (identifiant non nul).
				 */
				bool IsValid() const noexcept {
					return mGPUId != 0;
				}

				/**
				 * @fn GetGPUId
				 * @brief L'identifiant du programme donné par le backend.
				 * @return L'identifiant, ou 0.
				 */
				uint32 GetGPUId() const noexcept {
					return mGPUId;
				}

			private:
				// Sources stockees ASCII (selectionnees par le backend a Compile).
				// Pas de NkString pour eviter une dep sur NKContainers ici (header).
				const char *mGLSLVert{nullptr};
				const char *mGLSLFrag{nullptr};
				const char *mHLSLVert{nullptr};
				const char *mHLSLFrag{nullptr};
				const char *mMSLVert{nullptr};
				const char *mMSLFrag{nullptr};
				const uint32 *mSPIRVVert{nullptr};
				usize mSPIRVVertWords{0};
				const uint32 *mSPIRVFrag{nullptr};
				usize mSPIRVFragWords{0};

				uint32 mGPUId{0}; ///< Handle backend (programme GL, ID3D11VertexShader+PS, etc.)
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKSHADER_H__
