/**
 * @file NkShaderAnnotations.h
 * @brief Préprocesseur d'annotations sémantiques pour les nuanceurs GLSL Vulkan natifs.
 * @ingroup NKSL
 *
 *          Enrichit un nuanceur GLSL Vulkan de métadonnées de haut niveau, lues par l'éditeur de matériaux, puis
 *          RETIRÉES avant la compilation par glslang (le texte reste du GLSL Vulkan valide).
 *
 *          Convention : un fichier par étage (.vert.vk.glsl, .frag.vk.glsl, .comp.vk.glsl) ; l'étage se déduit du nom de
 *          fichier, l'annotation @stage() le remplace si elle est présente.
 *
 *          Exemple :
 * @code @material(name="PBR")
 *       @param(name="metallic", type=float, min=0, max=1, default=0.0, label="Metallic")
 *       @param(name="roughness", type=float, min=0, max=1, default=0.5, group="Surface")
 *       @color(name="tint", default=(1,1,1,1), srgb=true)
 *       @texture2D(name="diffuse", slot=0, label="Albedo Map", default="white.png")
 *       @cubemap(name="env", slot=8, label="Environment")
 *       @enum(name="shadingMode", values=("Standard","Anisotropic","ClearCoat"), default="Standard", group="Advanced")
 *       @group("Surface")
 *       @hidden(name="debugFlag")
 *
 *       layout(set=1, binding=1) uniform ObjUBO { ... } uObj;
 *       // ... le reste du nuanceur GLSL Vulkan, gardé à l'identique
 * @endcode Chaîne complète :
 *            1. NkShaderAnnotationParser::Parse(rawSource) rend NkShaderAnnotationResult { cleanSource, metadata, errors } ;
 *            2. cleanSource passe à glslang (compilation en SPIR-V) ;
 *            3. metadata est gardé par NkShaderLibrary, puis montré à l'interface.
 *
 *          Volontairement non pris en charge : plusieurs étages dans un fichier (@vertex {} / @fragment {}) ; toute
 *          transformation de code, qui revient à NkShaderConverter (glslang + SPIRV-Cross).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSHADERANNOTATIONS_H__
#define __NKENTSEU_NKSL_NKSHADERANNOTATIONS_H__
#include "NKSL/Core/NkSLTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	// =========================================================================
	// Types d'annotations
	//
	// @param est la forme generique : @param(name="x", type=float|vec3|..., ...).
	// Alias typés (plus concis dans les shaders) : @float, @int, @bool, @vec2,
	// @vec3, @vec4, @mat3, @mat4, @ivec2, @ivec3, @ivec4. Tous remplissent
	// glslType automatiquement, le reste des arguments (name, min, max, default,
	// group, label) est identique a @param.
	//
	// Exemples :
	//   @float(name="metallic", min=0, max=1, default=0.0, label="Metallic")
	//   @vec3 (name="tint",    default=(1,1,1))
	//   @mat4 (name="custom")
	//   @color(name="albedo",  default=(1,1,1), srgb=true)
	//   @bool (name="useNormalMap", default=true)
	// =========================================================================
	/**
	 * @enum NkShaderAnnotationKind
	 * @brief La sorte d'une annotation @xxx (paramètre, couleur, texture, énumération, groupe, étage, etc.).
	 * @ingroup NKSL
	 */
	enum class NkShaderAnnotationKind : uint32 {
		NK_ShaderAnnotationKind_Param,		   ///< @param sur uniform numerique generique
		NK_ShaderAnnotationKind_Color,		   ///< @color sur uniform vec3/vec4
		NK_ShaderAnnotationKind_Range,		   ///< @range sur uniform numerique (slider sans default-edit)
		NK_ShaderAnnotationKind_Texture_2D,	   ///< @texture2D sur sampler2D
		NK_ShaderAnnotationKind_Texture_Cube,  ///< @cubemap sur samplerCube
		NK_ShaderAnnotationKind_Texture_3D,	   ///< @texture3D sur sampler3D
		NK_ShaderAnnotationKind_Texture_Array, ///< @textureArray sur sampler2DArray
		NK_ShaderAnnotationKind_Enum,		   ///< @enum sur const int (dropdown UI)
		NK_ShaderAnnotationKind_Group,		   ///< @group("section") - separateur UI
		NK_ShaderAnnotationKind_Hidden,		   ///< @hidden marque un param a ne pas exposer
		NK_ShaderAnnotationKind_Material,	   ///< @material(name=) header du shader
		NK_ShaderAnnotationKind_Stage,		   ///< @stage(vertex|fragment|compute) override explicite
		NK_ShaderAnnotationKind_Entry,		   ///< @entry("main") override point d'entree
		// ── Alias types natifs (= @param + glslType pre-rempli) ─────────────
		NK_ShaderAnnotationKind_Type_Float, ///< Paramètre de type `float` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Int, ///< Paramètre de type `int` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Bool, ///< Paramètre de type `bool` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Vec2, ///< Paramètre de type `vec2` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Vec3, ///< Paramètre de type `vec3` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Vec4, ///< Paramètre de type `vec4` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Ivec2, ///< Paramètre de type `ivec2` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Ivec3, ///< Paramètre de type `ivec3` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Ivec4, ///< Paramètre de type `ivec4` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Mat3, ///< Paramètre de type `mat3` (alias de @param avec le type prérempli).
		NK_ShaderAnnotationKind_Type_Mat4, ///< Paramètre de type `mat4` (alias de @param avec le type prérempli).
	};

	// =========================================================================
	// Valeur typee (pour default values, min, max, etc.)
	// =========================================================================
	/**
	 * @struct NkShaderAnnotationValue
	 * @brief Une valeur typée d'annotation (défaut, minimum, maximum) : nombre, vecteur, chaîne ou booléen.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotationValue {
			/**
			 * @enum Type
			 * @brief Le type rangé : NK_ShaderAnnotationValue_None (absente), entier (i), réel ou vecteur (f), chaîne
			 * (s), booléen (b).
			 */
			enum class Type : uint32 {
				NK_ShaderAnnotationValue_None, ///< Aucune valeur.
				NK_ShaderAnnotationValue_Int, ///< Entier (champ i).
				NK_ShaderAnnotationValue_Float, ///< Flottant.
				NK_ShaderAnnotationValue_Vec2, ///< Vecteur à 2 composantes.
				NK_ShaderAnnotationValue_Vec3, ///< Vecteur à 3 composantes.
				NK_ShaderAnnotationValue_Vec4, ///< Vecteur à 4 composantes.
				NK_ShaderAnnotationValue_String, ///< Chaîne.
				NK_ShaderAnnotationValue_Bool ///< Booléen (champ b).
			};
			Type type = Type::NK_ShaderAnnotationValue_None; ///< Nature de la valeur.
			float32 f[4] = {0, 0, 0, 0}; ///< vecN values (f[0] = scalaire)
			int32 i = 0; ///< Valeur entière.
			bool b = false; ///< Valeur booléenne.
			NkString s; ///< strings + paths
	};

	// =========================================================================
	// Annotation parsee (forme generique, kind discrimine les champs utiles)
	// =========================================================================
	/**
	 * @struct NkShaderAnnotation
	 * @brief Une annotation lue, sous forme générique : kind dit quels champs ont un sens.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotation {
			/// @brief Genre de l'annotation.
			NkShaderAnnotationKind kind = NkShaderAnnotationKind::NK_ShaderAnnotationKind_Param;
			NkString name;	///< ex: "metallic"
			NkString label; ///< ex: "Metallic"
			NkString tooltip; ///< Texte d'aide.
			NkString group; ///< ex: "Surface"

			/// @brief Type GLSL associe (deduit du shader, ex: "float", "vec3", "sampler2D")
			NkString glslType;

			/// @brief Range / defaults pour params numeriques
			NkShaderAnnotationValue defaultValue;
			NkShaderAnnotationValue minValue; ///< Borne basse.
			NkShaderAnnotationValue maxValue; ///< Borne haute.

			/// @brief Texture slot (pour @texture2D/@cubemap/...)
			uint32 slot = 0;
			NkString defaultPath; ///< Chemin par défaut.
			bool srgb = false; ///< @color srgb option

			/// @brief Enum values
			NkVector<NkString> enumValues;

			/// @brief Source line (pour erreurs)
			uint32 sourceLine = 0;
	};

	// =========================================================================
	// Metadata d'un shader (resultat global du parsing)
	// =========================================================================
	/**
	 * @struct NkShaderMetadata
	 * @brief Les métadonnées d'un nuanceur : nom du matériau, étage, point d'entrée et toutes les annotations.
	 * @ingroup NKSL
	 */
	struct NkShaderMetadata {
			NkString materialName; ///< de @material(name="...")
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage du shader.
			bool stageExplicit = false; ///< true si @stage() present
			NkString entryPoint = "main"; ///< Nom du point d'entrée.

			NkVector<NkShaderAnnotation> annotations; ///< toutes les annotations parsees

			/**
			 * @fn FindByName
			 * @brief Cherche une annotation par son nom.
			 * @param n Le nom cherché (champ name, sensible à la casse).
			 * @return La première annotation de ce nom, ou nullptr ; le pointeur vaut tant que annotations ne
			 *         change pas.
			 */
			const NkShaderAnnotation *FindByName(const NkString &n) const {
				for (const auto &a : annotations)
					if (a.name == n)
						return &a;
				return nullptr;
			}
	};

	// =========================================================================
	// Resultat du preprocessing
	// =========================================================================
	/**
	 * @struct NkShaderAnnotationResult
	 * @brief Le résultat du préprocesseur : le texte nettoyé, les métadonnées et les diagnostics.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotationResult {
			bool success = false; ///< Vrai si la lecture des annotations a réussi.
			NkString cleanSource; ///< source GLSL VK avec annotations strippees
			NkShaderMetadata metadata; ///< Métadonnées lues.
			NkString errors; ///< Messages d'erreur.
	};

	// =========================================================================
	// Parser d'annotations
	// =========================================================================
	/**
	 * @class NkShaderAnnotationParser
	 * @brief Lit les annotations @xxx d'un nuanceur GLSL Vulkan et les retire du texte.
	 * @ingroup NKSL
	 */
	class NkShaderAnnotationParser {
		public:
			/**
			 * @fn Parse
			 * @brief Lit les annotations sémantiques d'un nuanceur et rend le texte sans elles.
			 * @param rawSource Le texte GLSL Vulkan avec ses annotations ; une annotation se reconnaît en début de
			 *                  ligne (après des espaces éventuels).
			 * @param hintStage L'étage déduit du nom de fichier (.vert, .frag, .comp) ; @stage() le remplace.
			 * @return Le résultat : cleanSource (chaque annotation remplacée par un saut de ligne, pour que les
			 *         numéros de ligne des erreurs de glslang restent justes), metadata (annotations, matériau,
			 *         étage, point d'entrée) et errors (diagnostics non bloquants, annotation mal formée).
			 * @note success vaut toujours true : une annotation mal formée va dans errors sans arrêter la lecture.
			 *       Un nom @xxx inconnu n'est pas une annotation : il reste dans le texte.
			 */
			static NkShaderAnnotationResult Parse(const NkString &rawSource,
												  NkSLStage hintStage = NkSLStage::NK_SLStage_Vertex);

			/**
			 * @fn StripAnnotations
			 * @brief Retire les annotations, sans garder les métadonnées (compilation seule).
			 * @param rawSource Le texte GLSL Vulkan avec ses annotations.
			 * @return Le texte nettoyé, identique au cleanSource de Parse(rawSource).
			 * @note Fait le même travail que Parse, dont il ne garde que le texte : pas plus rapide aujourd'hui.
			 */
			static NkString StripAnnotations(const NkString &rawSource);
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSHADERANNOTATIONS_H__
