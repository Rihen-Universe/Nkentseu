#pragma once
/**
 * @file NkShaderAnnotations.h
 * @brief Préprocesseur d'annotations sémantiques pour les nuanceurs GLSL Vulkan natifs.
 * @ingroup NKSL
 *
 * Enrichit un nuanceur GLSL Vulkan de métadonnées de haut niveau, lues par l'éditeur de matériaux, puis
 * RETIRÉES avant la compilation par glslang (le texte reste du GLSL Vulkan valide).
 *
 * Convention : un fichier par étage (.vert.vk.glsl, .frag.vk.glsl, .comp.vk.glsl) ; l'étage se déduit du nom de
 * fichier, l'annotation @stage() le remplace si elle est présente.
 *
 * Exemple :
 * @code
 *   @material(name="PBR")
 *   @param(name="metallic", type=float, min=0, max=1, default=0.0, label="Metallic")
 *   @param(name="roughness", type=float, min=0, max=1, default=0.5, group="Surface")
 *   @color(name="tint", default=(1,1,1,1), srgb=true)
 *   @texture2D(name="diffuse", slot=0, label="Albedo Map", default="white.png")
 *   @cubemap(name="env", slot=8, label="Environment")
 *   @enum(name="shadingMode", values=("Standard","Anisotropic","ClearCoat"), default="Standard", group="Advanced")
 *   @group("Surface")
 *   @hidden(name="debugFlag")
 *
 *   layout(set=1, binding=1) uniform ObjUBO { ... } uObj;
 *   // ... le reste du nuanceur GLSL Vulkan, gardé à l'identique
 * @endcode
 *
 * Chaîne complète :
 *   1. NkShaderAnnotationParser::Parse(rawSource) rend NkShaderAnnotationResult { cleanSource, metadata, errors } ;
 *   2. cleanSource passe à glslang (compilation en SPIR-V) ;
 *   3. metadata est gardé par NkShaderLibrary, puis montré à l'interface.
 *
 * Volontairement non pris en charge : plusieurs étages dans un fichier (@vertex {} / @fragment {}) ; toute
 * transformation de code, qui revient à NkShaderConverter (glslang + SPIRV-Cross).
 */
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
	 * @brief La sorte d'une annotation @xxx (paramètre, couleur, texture, énumération, groupe, étage, etc.).
	 * @ingroup NKSL
	 */
	enum class NkShaderAnnotationKind : uint32 {
		NK_PARAM,		  // @param sur uniform numerique generique
		NK_COLOR,		  // @color sur uniform vec3/vec4
		NK_RANGE,		  // @range sur uniform numerique (slider sans default-edit)
		NK_TEXTURE_2D,	  // @texture2D sur sampler2D
		NK_TEXTURE_CUBE,  // @cubemap sur samplerCube
		NK_TEXTURE_3D,	  // @texture3D sur sampler3D
		NK_TEXTURE_ARRAY, // @textureArray sur sampler2DArray
		NK_ENUM,		  // @enum sur const int (dropdown UI)
		NK_GROUP,		  // @group("section") - separateur UI
		NK_HIDDEN,		  // @hidden marque un param a ne pas exposer
		NK_MATERIAL,	  // @material(name=) header du shader
		NK_STAGE,		  // @stage(vertex|fragment|compute) override explicite
		NK_ENTRY,		  // @entry("main") override point d'entree
		// ── Alias types natifs (= @param + glslType pre-rempli) ─────────────
		NK_TYPE_FLOAT,
		NK_TYPE_INT,
		NK_TYPE_BOOL,
		NK_TYPE_VEC2,
		NK_TYPE_VEC3,
		NK_TYPE_VEC4,
		NK_TYPE_IVEC2,
		NK_TYPE_IVEC3,
		NK_TYPE_IVEC4,
		NK_TYPE_MAT3,
		NK_TYPE_MAT4,
	};

	// =========================================================================
	// Valeur typee (pour default values, min, max, etc.)
	// =========================================================================
	/**
	 * @brief Une valeur typée d'annotation (défaut, minimum, maximum) : nombre, vecteur, chaîne ou booléen.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotationValue {
			/**
			 * @brief Le type rangé : NK_NONE (absente), entier (i), réel ou vecteur (f), chaîne (s), booléen (b).
			 */
			enum class Type : uint32 { NK_NONE, NK_INT, NK_FLOAT, NK_VEC2, NK_VEC3, NK_VEC4, NK_STRING, NK_BOOL };
			Type type = Type::NK_NONE;
			float32 f[4] = {0, 0, 0, 0}; // vecN values (f[0] = scalaire)
			int32 i = 0;
			bool b = false;
			NkString s; // strings + paths
	};

	// =========================================================================
	// Annotation parsee (forme generique, kind discrimine les champs utiles)
	// =========================================================================
	/**
	 * @brief Une annotation lue, sous forme générique : kind dit quels champs ont un sens.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotation {
			NkShaderAnnotationKind kind = NkShaderAnnotationKind::NK_PARAM;
			NkString name;	// ex: "metallic"
			NkString label; // ex: "Metallic"
			NkString tooltip;
			NkString group; // ex: "Surface"

			// Type GLSL associe (deduit du shader, ex: "float", "vec3", "sampler2D")
			NkString glslType;

			// Range / defaults pour params numeriques
			NkShaderAnnotationValue defaultValue;
			NkShaderAnnotationValue minValue;
			NkShaderAnnotationValue maxValue;

			// Texture slot (pour @texture2D/@cubemap/...)
			uint32 slot = 0;
			NkString defaultPath;
			bool srgb = false; // @color srgb option

			// Enum values
			NkVector<NkString> enumValues;

			// Source line (pour erreurs)
			uint32 sourceLine = 0;
	};

	// =========================================================================
	// Metadata d'un shader (resultat global du parsing)
	// =========================================================================
	/**
	 * @brief Les métadonnées d'un nuanceur : nom du matériau, étage, point d'entrée et toutes les annotations.
	 * @ingroup NKSL
	 */
	struct NkShaderMetadata {
			NkString materialName; // de @material(name="...")
			NkSLStage stage = NkSLStage::NK_VERTEX;
			bool stageExplicit = false; // true si @stage() present
			NkString entryPoint = "main";

			NkVector<NkShaderAnnotation> annotations; // toutes les annotations parsees

			/**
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
	 * @brief Le résultat du préprocesseur : le texte nettoyé, les métadonnées et les diagnostics.
	 * @ingroup NKSL
	 */
	struct NkShaderAnnotationResult {
			bool success = false;
			NkString cleanSource; // source GLSL VK avec annotations strippees
			NkShaderMetadata metadata;
			NkString errors;
	};

	// =========================================================================
	// Parser d'annotations
	// =========================================================================
	/**
	 * @brief Lit les annotations @xxx d'un nuanceur GLSL Vulkan et les retire du texte.
	 * @ingroup NKSL
	 */
	class NkShaderAnnotationParser {
		public:
			/**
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
												  NkSLStage hintStage = NkSLStage::NK_VERTEX);

			/**
			 * @brief Retire les annotations, sans garder les métadonnées (compilation seule).
			 * @param rawSource Le texte GLSL Vulkan avec ses annotations.
			 * @return Le texte nettoyé, identique au cleanSource de Parse(rawSource).
			 * @note Fait le même travail que Parse, dont il ne garde que le texte : pas plus rapide aujourd'hui.
			 */
			static NkString StripAnnotations(const NkString &rawSource);
	};

} // namespace nkentseu
