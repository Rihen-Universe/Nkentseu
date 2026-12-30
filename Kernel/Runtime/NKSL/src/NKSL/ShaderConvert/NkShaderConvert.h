/**
 * @file NkShaderConvert.h
 * @brief Conversion de nuanceurs entre GLSL, SPIR-V, HLSL et MSL, résolution des fichiers par leurs
 *        extensions, et cache disque des conversions.
 * @note Convention d'extensions : nom.étage.format, par exemple shader.vert.glsl, shader.frag.spirv,
 *       shader.vert.hlsl, shader.frag.msl. Capacités conditionnelles : NK_RHI_GLSLANG_ENABLED ouvre
 *       GLSL vers SPIR-V (glslang), NK_RHI_SPIRVCROSS_ENABLED ouvre SPIR-V vers GLSL, HLSL et MSL
 *       (SPIRV-Cross). La résolution de fichiers (NkShaderFileResolver) est toujours disponible.
 * @ingroup NKSL
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSHADERCONVERT_H__
#define __NKENTSEU_NKSL_NKSHADERCONVERT_H__
#include "NKSL/Core/NkSLTypes.h"
#include "NKSL/ShaderConvert/NkMslConventions.h"
#include "NKMemory/NkUtils.h" // NkMemCopy

namespace nkentseu {

	// =============================================================================
	// NkShaderConvertResult
	// =============================================================================
	// struct NkShaderConvertResult {
	//     bool            success = false;
	//     NkString        source;       // Source texte (GLSL / HLSL / MSL)
	//     NkVector<uint8> binary;       // Binaire (SPIR-V : mots uint32 emballés en bytes)
	//     NkString        errors;

	//     // Accès au SPIR-V comme tableau de uint32
	//     const uint32* SpirvWords() const {
	//         return reinterpret_cast<const uint32*>(binary.Data());
	//     }
	//     uint32 SpirvWordCount() const {
	//         return (uint32)(binary.Size() / sizeof(uint32));
	//     }
	// };
	/**
	 * @struct NkDXResourceBinding
	 * @brief Les registres DirectX attribués à une ressource Vulkan (set, binding) lors de la conversion vers
	 *        HLSL.
	 * @note Le périphérique DirectX DOIT lier la ressource à ces mêmes registres. 0xFFFFFFFF : la classe de
	 *       registre (b, t, s, u) n'est pas utilisée par cette ressource. Aujourd'hui le registre vaut le
	 *       binding et space vaut 0 (voir NkShaderConverter::SpirvToHlsl).
	 */
	struct NkDXResourceBinding {
			uint32 set = 0; ///< Jeu de descripteurs.
			uint32 binding = 0; ///< Numéro de liaison.
			uint32 cbvReg = 0xFFFFFFFFu;	 ///< register(bN)
			uint32 srvReg = 0xFFFFFFFFu;	 ///< register(tN)
			uint32 samplerReg = 0xFFFFFFFFu; ///< register(sN)
			uint32 uavReg = 0xFFFFFFFFu;	 ///< register(uN)
			uint32 space = 0;				 ///< register space (DX12 SM5.1 ; 0 pour DX11)
	};

	/**
	 * @struct NkShaderConvertResult
	 * @brief Le résultat d'une conversion : un texte (GLSL, HLSL, MSL) ou un binaire SPIR-V, et les erreurs.
	 * @note binary range les mots SPIR-V en octets ; dxBindings n'est rempli que par SpirvToHlsl.
	 */
	struct NkShaderConvertResult {
			bool success = false; ///< Vrai si la conversion a réussi.
			NkString source;		///< Source texte (GLSL / HLSL / MSL)
			NkVector<uint8> binary; ///< Binaire (SPIR-V : mots uint32 emballés en bytes)
			NkString errors; ///< Messages d'erreur.
			NkVector<NkDXResourceBinding> dxBindings; ///< rempli par SpirvToHlsl (remap compact)

			/**
			 * @fn SpirvWords
			 * @brief Lit binary comme un tableau de mots SPIR-V, sans copie.
			 * @return Le début du tableau, ou nullptr si binary est vide.
			 * @note L'alignement sur 4 octets n'est pas vérifié ; GetSpirvWordsCopy rend une copie alignée.
			 */
			const uint32 *SpirvWords() const {
				// Vérifier que les données sont alignées sur 4 octets
				if (binary.IsEmpty())
					return nullptr;
				// Pour Windows/x64, uint8* est aligné sur 1, mais le compilateur
				// peut aligner le buffer sur 8 octets. C'est généralement OK.
				return reinterpret_cast<const uint32 *>(binary.Data());
			}

			/**
			 * @fn SpirvWordCount
			 * @brief Compte les mots SPIR-V entiers de binary.
			 * @return La taille de binary divisée par 4.
			 */
			uint32 SpirvWordCount() const {
				return (uint32)(binary.Size() / sizeof(uint32));
			}

			/**
			 * @fn GetSpirvWordsCopy
			 * @brief Copie binary dans un tableau de mots, donc aligné.
			 * @return Les mots SPIR-V ; vide si binary est vide.
			 * @note DÉFAUT CONNU (24/12/2026) : la copie porte sur toute la taille de binary ; si elle n'est pas
			 *       un multiple de 4, jusqu'à 3 octets sont écrits au-delà du tableau.
			 */
			NkVector<uint32> GetSpirvWordsCopy() const {
				NkVector<uint32> words;
				if (binary.IsEmpty())
					return words;
				words.Resize(SpirvWordCount());
				memory::NkMemCopy(words.Data(), binary.Data(), binary.Size());
				return words;
			}
	};

	// =============================================================================
	// NkShaderFileResolver
	//
	// Résolution par convention de nommage :
	//   BasePath    ("a/b/shader.vert.glsl") → "a/b/shader.vert"
	//   FormatExt   ("a/b/shader.vert.glsl") → "glsl"
	//   StageExt    ("a/b/shader.vert.glsl") → "vert"
	//   StageFrom   ("a/b/shader.vert.glsl") → NkSLStage::NK_SLStage_Vertex
	//   ResolveVariant("shader.vert.glsl", "spirv") → "shader.vert.spirv"
	//   FindVariants("shader.vert.glsl")   → liste de variantes existant sur disque
	// =============================================================================
	/**
	 * @class NkShaderFileResolver
	 * @brief Lit et transforme les chemins de nuanceurs nommés nom.étage.format.
	 * @note Les extensions se coupent au dernier point du chemin entier, dossiers compris : un fichier sans
	 *       extension dans un dossier à point (« a.b/shader ») est mal découpé.
	 */
	class NkShaderFileResolver {
		public:
			/**
			 * @fn BasePath
			 * @brief Retire l'extension de format.
			 * @param path Le chemin, par exemple « path/shader.vert.glsl ».
			 * @return Le chemin sans sa dernière extension : « path/shader.vert » ; inchangé s'il n'a pas de point.
			 */
			static NkString BasePath(const NkString &path);

			/**
			 * @fn FormatExt
			 * @brief Lit l'extension de format (la dernière).
			 * @param path Le chemin, par exemple « shader.vert.glsl ».
			 * @return « glsl » ; vide si le chemin n'a pas de point.
			 */
			static NkString FormatExt(const NkString &path);

			/**
			 * @fn StageExt
			 * @brief Lit l'extension d'étage (l'avant-dernière).
			 * @param path Le chemin, par exemple « shader.vert.glsl ».
			 * @return « vert » ; vide s'il n'y en a pas.
			 */
			static NkString StageExt(const NkString &path);

			/**
			 * @fn StageFrom
			 * @brief Déduit l'étage de l'extension d'étage.
			 * @param path Le chemin, par exemple « shader.vert.glsl ».
			 * @return L'étage : vert ou vs, frag, fs ou ps, geom ou gs, tesc ou hs, tese ou ds, comp ou cs.
			 * @note Une extension inconnue donne NK_SLStage_Vertex, sans erreur.
			 */
			static NkSLStage StageFrom(const NkString &path);

			/**
			 * @fn ResolveVariant
			 * @brief Remplace l'extension de format en gardant l'étage.
			 * @param path         Le chemin, par exemple « shader.vert.glsl ».
			 * @param targetFmtExt Le nouveau format, sans point, par exemple « spirv ».
			 * @return « shader.vert.spirv ».
			 */
			static NkString ResolveVariant(const NkString &path, const NkString &targetFmtExt);

			/**
			 * @fn FindVariants
			 * @brief Cherche sur le disque les variantes d'un nuanceur.
			 * @param path Le chemin d'une des variantes.
			 * @return Les chemins existants parmi .glsl, .spirv, .spv, .hlsl et .msl, dans cet ordre.
			 */
			static NkVector<NkString> FindVariants(const NkString &path);

			/**
			 * @fn FileExists
			 * @brief Teste l'existence d'un fichier.
			 * @param path Le chemin.
			 * @return Vrai si le fichier existe.
			 */
			static bool FileExists(const NkString &path);
	};

	// =============================================================================
	// NkShaderConverter
	// =============================================================================
	/**
	 * @class NkShaderConverter
	 * @brief Convertit des nuanceurs entre GLSL Vulkan, SPIR-V, HLSL, MSL et GLSL OpenGL (glslang et
	 *        SPIRV-Cross).
	 * @note Chaque fonction rend success faux et un message dans errors quand la bibliothèque qu'elle
	 *       demande n'est pas compilée ; les CanXxx le disent à l'avance.
	 */
	class NkShaderConverter {
		public:
			/**
			 * @fn CanGlslToSpirv
			 * @brief Dit si GLSL vers SPIR-V est compilé.
			 * @return Vrai si NK_RHI_GLSLANG_ENABLED est défini.
			 */
			static bool CanGlslToSpirv(); // NK_RHI_GLSLANG_ENABLED
			/**
			 * @fn CanSpirvToGlsl
			 * @brief Dit si SPIR-V vers GLSL est compilé.
			 * @return Vrai si NK_RHI_SPIRVCROSS_ENABLED est défini.
			 */
			static bool CanSpirvToGlsl(); // NK_RHI_SPIRVCROSS_ENABLED
			/**
			 * @fn CanSpirvToHlsl
			 * @brief Dit si SPIR-V vers HLSL est compilé.
			 * @return Vrai si NK_RHI_SPIRVCROSS_ENABLED est défini.
			 */
			static bool CanSpirvToHlsl(); // NK_RHI_SPIRVCROSS_ENABLED
			/**
			 * @fn CanSpirvToMsl
			 * @brief Dit si SPIR-V vers MSL est compilé.
			 * @return Vrai si NK_RHI_SPIRVCROSS_ENABLED est défini.
			 */
			static bool CanSpirvToMsl(); // NK_RHI_SPIRVCROSS_ENABLED

			/**
			 * @fn GlslToSpirv
			 * @brief Compile du GLSL Vulkan en SPIR-V par glslang (NK_RHI_GLSLANG_ENABLED).
			 * @param glslSource Le texte GLSL (version 450 par défaut), sans annotation NkSL.
			 * @param stage      L'étage.
			 * @param debugName  Le nom porté par les messages de glslang.
			 * @return Le SPIR-V dans binary, ou le journal de glslang dans errors.
			 * @note Cible Vulkan 1.0 et SPIR-V 1.0, point d'entrée main, sans optimisation ni informations de
			 *       débogage. Un résultat sans le nombre magique 0x07230203 est refusé.
			 */
			static NkShaderConvertResult GlslToSpirv(const NkString &glslSource, NkSLStage stage,
													 const NkString &debugName = "shader");

			/**
			 * @fn SpirvToGlsl
			 * @brief Traduit du SPIR-V en GLSL OpenGL par SPIRV-Cross (NK_RHI_SPIRVCROSS_ENABLED).
			 * @param spirvWords Les mots SPIR-V.
			 * @param wordCount  Leur nombre.
			 * @param stage      L'étage.
			 * @param targetES   Vrai : GLSL 320 es (Android, HarmonyOS, Web) ; faux : GLSL 450 (410 sur Apple).
			 * @return Le texte dans source, ou le message de SPIRV-Cross dans errors.
			 * @note Le bloc de constantes poussées est renommé _PushConstants (émulation OpenGL). Un nuanceur de
			 *       sommets à entrées voit son Y retourné (convention Vulkan vers OpenGL), sauf un nuanceur 2D
			 *       (constantes poussées sans bloc uniforme) ou de profondeur seule (sans sortie).
			 */
			static NkShaderConvertResult SpirvToGlsl(const uint32 *spirvWords, uint32 wordCount, NkSLStage stage,
													 bool targetES = false);
			/**
			 * @fn SpirvToHlsl
			 * @brief Traduit du SPIR-V en HLSL par SPIRV-Cross (NK_RHI_SPIRVCROSS_ENABLED).
			 * @param spirvWords      Les mots SPIR-V.
			 * @param wordCount       Leur nombre.
			 * @param stage           L'étage.
			 * @param hlslShaderModel Le modèle de nuanceur, 50 pour SM 5.0.
			 * @return Le texte dans source et les registres attribués dans dxBindings, ou l'erreur dans errors.
			 * @note Registre HLSL = binding GLSL, tout en space 0 ; un tampon de stockage en lecture seule va en
			 *       t0 ; les constantes poussées en b13. Les entrées de sommets prennent les sémantiques POSITION,
			 *       NORMAL, TANGENT, TEXCOORD0, TEXCOORD1, COLOR, BLENDINDICES, BLENDWEIGHT selon leur location
			 *       0 à 7. Le Y d'un nuanceur de sommets est retourné comme dans SpirvToGlsl. Les étages de
			 *       tessellation sont traités comme des nuanceurs de fragments.
			 */
			static NkShaderConvertResult SpirvToHlsl(const uint32 *spirvWords, uint32 wordCount, NkSLStage stage,
													 uint32 hlslShaderModel = 50);
			/**
			 * @fn SpirvToMsl
			 * @brief Traduit du SPIR-V en MSL 2.1 par SPIRV-Cross (NK_RHI_SPIRVCROSS_ENABLED).
			 * @param spirvWords Les mots SPIR-V.
			 * @param wordCount  Leur nombre.
			 * @param stage      L'étage.
			 * @return Le texte dans source, ou l'erreur dans errors.
			 * @note binding N donne buffer(N), texture(N), sampler(N), le set est ignoré ; les constantes poussées
			 *       vont en buffer(kNkMslPushConstantBuffer). Un échantillonneur au-delà des kNkMslMaxSamplerSlots
			 *       cases de Metal devient un échantillonneur constexpr linéaire. Plateforme iOS ou macOS selon
			 *       la construction.
			 */
			static NkShaderConvertResult SpirvToMsl(const uint32 *spirvWords, uint32 wordCount, NkSLStage stage);

			/**
			 * @fn SpirvToGlsl
			 * @brief SpirvToGlsl sur le binaire d'un résultat.
			 * @param spirv    Un résultat qui porte du SPIR-V.
			 * @param s        L'étage.
			 * @param targetES Vrai pour OpenGL ES.
			 * @return Comme SpirvToGlsl.
			 */
			static NkShaderConvertResult SpirvToGlsl(const NkShaderConvertResult &spirv, NkSLStage s,
													 bool targetES = false) {
				return SpirvToGlsl(spirv.SpirvWords(), spirv.SpirvWordCount(), s, targetES);
			}

			/**
			 * @fn SpirvToHlsl
			 * @brief SpirvToHlsl sur le binaire d'un résultat.
			 * @param spirv Un résultat qui porte du SPIR-V.
			 * @param s     L'étage.
			 * @param sm    Le modèle de nuanceur.
			 * @return Comme SpirvToHlsl.
			 */
			static NkShaderConvertResult SpirvToHlsl(const NkShaderConvertResult &spirv, NkSLStage s, uint32 sm = 50) {
				return SpirvToHlsl(spirv.SpirvWords(), spirv.SpirvWordCount(), s, sm);
			}

			/**
			 * @fn SpirvToMsl
			 * @brief SpirvToMsl sur le binaire d'un résultat.
			 * @param spirv Un résultat qui porte du SPIR-V.
			 * @param s     L'étage.
			 * @return Comme SpirvToMsl.
			 */
			static NkShaderConvertResult SpirvToMsl(const NkShaderConvertResult &spirv, NkSLStage s) {
				return SpirvToMsl(spirv.SpirvWords(), spirv.SpirvWordCount(), s);
			}

			/**
			 * @fn LoadFile
			 * @brief Charge un fichier de nuanceur selon son extension de format.
			 * @param path Le chemin.
			 * @return .spirv ou .spv : les octets dans binary ; toute autre extension : le texte dans source.
			 *         success faux si le fichier n'existe pas.
			 */
			static NkShaderConvertResult LoadFile(const NkString &path);

			/**
			 * @fn LoadAsSpirv
			 * @brief Charge un fichier et rend du SPIR-V.
			 * @param path Le chemin : .spirv et .spv sont lus tels quels, .glsl est compilé par GlslToSpirv
			 *             (étage tiré de l'extension).
			 * @return Le SPIR-V, ou success faux pour toute autre extension (aucune compilation HLSL ou MSL vers
			 *         SPIR-V ici).
			 */
			static NkShaderConvertResult LoadAsSpirv(const NkString &path);

			/**
			 * @fn GlslFileToHlsl
			 * @brief Fichier GLSL vers HLSL : LoadAsSpirv puis SpirvToHlsl.
			 * @param glslPath Le chemin (l'étage est tiré de l'extension).
			 * @param sm       Le modèle de nuanceur.
			 * @return Le HLSL, ou l'erreur de la première étape qui échoue.
			 */
			static NkShaderConvertResult GlslFileToHlsl(const NkString &glslPath, uint32 sm = 50);
			/**
			 * @fn GlslFileToMsl
			 * @brief Fichier GLSL vers MSL : LoadAsSpirv puis SpirvToMsl.
			 * @param glslPath Le chemin (l'étage est tiré de l'extension).
			 * @return Le MSL, ou l'erreur de la première étape qui échoue.
			 */
			static NkShaderConvertResult GlslFileToMsl(const NkString &glslPath);
			/**
			 * @fn GlslFileToGlsl
			 * @brief Fichier GLSL vers GLSL OpenGL de bureau : LoadAsSpirv puis SpirvToGlsl.
			 * @param glslPath Le chemin (l'étage est tiré de l'extension).
			 * @return Le GLSL, ou l'erreur de la première étape qui échoue.
			 */
			static NkShaderConvertResult GlslFileToGlsl(const NkString &glslPath);

			/**
			 * @fn GlslToHlsl
			 * @brief GLSL Vulkan vers HLSL (DirectX 11 et 12) : GlslToSpirv puis SpirvToHlsl.
			 * @param glslSource      Le texte GLSL Vulkan (layout(set, binding), push_constant...).
			 * @param stage           L'étage.
			 * @param hlslShaderModel Le modèle de nuanceur.
			 * @param debugName       Le nom porté par les messages.
			 * @return Le HLSL, ou l'erreur de la première étape qui échoue.
			 * @note Demande NK_RHI_GLSLANG_ENABLED et NK_RHI_SPIRVCROSS_ENABLED. Pour éviter de recompiler,
			 *       passer par NkShaderCache.
			 */
			static NkShaderConvertResult GlslToHlsl(const NkString &glslSource, NkSLStage stage,
													uint32 hlslShaderModel = 50, const NkString &debugName = "shader");
			/**
			 * @fn GlslToMsl
			 * @brief GLSL Vulkan vers MSL (Metal) : GlslToSpirv puis SpirvToMsl.
			 * @param glslSource Le texte GLSL Vulkan.
			 * @param stage      L'étage.
			 * @param debugName  Le nom porté par les messages.
			 * @return Le MSL, ou l'erreur de la première étape qui échoue.
			 */
			static NkShaderConvertResult GlslToMsl(const NkString &glslSource, NkSLStage stage,
												   const NkString &debugName = "shader");
			/**
			 * @fn GlslToGlsl
			 * @brief GLSL Vulkan vers GLSL OpenGL : GlslToSpirv puis SpirvToGlsl.
			 * @param glslSource Le texte GLSL Vulkan.
			 * @param stage      L'étage.
			 * @param debugName  Le nom porté par les messages.
			 * @param targetES   Vrai pour OpenGL ES.
			 * @return Le GLSL, ou l'erreur de la première étape qui échoue.
			 */
			static NkShaderConvertResult GlslToGlsl(const NkString &glslSource, NkSLStage stage,
													const NkString &debugName = "shader", bool targetES = false);
	};

	// =============================================================================
	// NkShaderCache
	//
	// Cache binaire sur disque pour les shaders compilés.
	// Clé = FNV-1a 64-bit sur (source + stage + format-cible).
	//
	// Format de fichier cache (.nksc) :
	//   [4B magic='NKSC'] [8B key] [4B size] [size bytes data]
	//
	// Usage :
	//   NkShaderCache::Global().SetCacheDir("Build/ShaderCache");
	//   auto res = NkShaderCache::Global().Load(key);
	//   if (!res.success) {
	//       res = NkShaderConverter::GlslToSpirv(src, stage);
	//       NkShaderCache::Global().Save(key, res);
	//   }
	// =============================================================================
	// 🔴 VERSION DU GENERATEUR : A INCREMENTER DES QU'UN GENERATEUR CHANGE.
	//
	// POURQUOI ELLE EXISTE. Le 2026-09-07, un correctif du generateur HLSL a ete
	// livre, verifie, et **il n'a rien change chez Rodolf** : la console disait
	// encore `error X3004: undeclared identifier 'gl_fragcoord'`, le defaut
	// corrige la veille. Le binaire portait bien le correctif (commit ancetre de
	// HEAD, verifie) ; c'est le CACHE qui servait l'ancien texte. L'entree fautive
	// datait de la veille a 18h49, et 95 des 99 entrees etaient plus vieilles que
	// la construction qui portait le correctif.
	//
	// LA CAUSE, en une ligne : `ComputeKey` hachait la SOURCE NkSL, l'etage et la
	// CIBLE : mais jamais le GENERATEUR. Or c'est lui qui transforme l'une en
	// l'autre. Deux generateurs differents produisaient donc la MEME cle, et le
	// second lisait le texte du premier.
	//
	// ⚠️ CE QUE CA VALAIT SANS ELLE : **tout correctif futur de NkSL etait
	// invisible chez quiconque possede un cache : c'est-a-dire tout le monde.**
	// Et ca se retourne contre les MESURES : un banc qui compare un avant et un
	// apres sans vider le cache mesure deux fois l'avant.
	//
	// 🔑 L'OBLIGATION tient en une ligne : **si tu modifies un fichier de
	// `NKSL/CodeGen/`, incremente ce nombre dans le MEME commit.** Ce n'est pas
	// une politesse : sans ca ton correctif ne sortira pas de ta machine, et il ne
	// sortira meme pas de ta propre mesure.
	//
	// ⚠️ RISQUE RESIDUEL, NOMME PLUTOT QUE TU : ce nombre est MANUEL. L'oublier
	// reproduit exactement le defaut ci-dessus. La parade durable serait que la
	// construction estampille dans la cle une empreinte des sources de
	// `NKSL/CodeGen/` ; c'est un chantier de build, pas de moteur, et il est
	// nomme ici plutot que suppose fait.
	//
	// Historique : 1 = etat d'avant le 2026-09-07 (implicite, jamais ecrit).
	//              2 = correspondance des variables integrees rendue insensible a
	//                  la casse (`gl_FragCoord` -> `input._Position`, DX11/DX12).
	//              3, 4 = paliers d'epreuve du 07/09 (voir 5).
	//              5 = DX12 : `SV_Depth` est DECLARE des qu'un shader ecrit
	//                  `gl_FragDepth`. La detection exigeait `fn->isEntry`, que la
	//                  source NkSL ne flague pas toujours -- le generateur emettait
	//                  `output._Depth` dans une struct VIDE, et dxc comme fxc
	//                  refusaient (ShadowLinear, atlas d'ombres omni).
	//                  ⚠️ SANS CE PALIER, LE CORRECTIF EST INVISIBLE : le cache
	//                  resservait le HLSL d'avant, et j'ai « refute » deux
	//                  hypotheses justes sur des mesures perimees.
	//              6 = la negation Y du generateur HLSL est RETIREE (groupe 1).
	//                  Les cinq temoins du banc rendent les memes nombres sur
	//                  les quatre dorsaux ; cf. le message du commit.
	//              7 = (09/11/2026) le nuanceur PBR partage recoit la carte de DETAIL
	//                  (binding 31, opt-in) : le generateur n'a pas change, mais la
	//                  consigne est de monter le palier a chaque changement du nuanceur
	//                  partage -- aucun binaire d'avant ne ressert depuis le cache.
	/**
	 * @brief La version des générateurs de NKSL, hachée dans chaque clé de NkShaderCache.
	 * @note À INCRÉMENTER dans le même commit que toute modification de NKSL/CodeGen/ (ou du nuanceur
	 *       partagé) : sinon le cache ressert l'ancien texte et le correctif reste invisible, même pour un
	 *       banc. Le nombre est manuel. Pourquoi il existe et son historique : commentaire ci-dessus et
	 *       Docs/reference/fr/NKSL/NkShaderConvert.md.
	 */
	inline constexpr uint32 kNkSLGeneratorVersion = 7u;

	/**
	 * @class NkShaderCache
	 * @brief Cache disque des conversions de nuanceurs : un fichier .nksc par clé.
	 * @note Format d'un fichier : magic « NKSC » sur 4 octets, la clé sur 8, la taille sur 4, puis les données.
	 *       Le nom du fichier est la clé en 16 chiffres hexadécimaux. Sans dossier (SetCacheDir jamais
	 *       appelé), toutes les opérations ne font rien. Les clés lues ou écrites pendant la session sont
	 *       retenues pour PurgeUnusedThisSession.
	 */
	class NkShaderCache {
		public:
			/**
			 * @fn SetCacheDir
			 * @brief Choisit le dossier du cache et le crée s'il manque.
			 * @param dir Le dossier.
			 */
			void SetCacheDir(const NkString &dir) noexcept;

			/**
			 * @fn CacheDir
			 * @brief Lit le dossier du cache.
			 * @return Le dossier ; vide si aucun n'a été choisi.
			 */
			const NkString &CacheDir() const noexcept {
				return mCacheDir;
			}

			/**
			 * @fn ComputeKey
			 * @brief Calcule la clé FNV-1a 64 bits d'une conversion.
			 * @param source       Le texte source.
			 * @param stage        L'étage.
			 * @param targetFormat Le format visé, par exemple « spirv », « hlsl ».
			 * @return La clé, qui hache aussi kNkSLGeneratorVersion.
			 */
			static uint64 ComputeKey(const NkString &source, NkSLStage stage,
									 const NkString &targetFormat = "spirv") noexcept;

			/**
			 * @fn ComputeKeyForVersion
			 * @brief Calcule la même clé que ComputeKey avec une version de générateur choisie.
			 * @param source           Le texte source.
			 * @param stage            L'étage.
			 * @param targetFormat     Le format visé.
			 * @param generatorVersion La version de générateur à hacher.
			 * @return La clé.
			 * @note Sert aux bancs, pour prouver qu'une autre version de générateur donne une autre clé ; le
			 *       moteur appelle ComputeKey.
			 */
			static uint64 ComputeKeyForVersion(const NkString &source, NkSLStage stage, const NkString &targetFormat,
											   uint32 generatorVersion) noexcept;

			/**
			 * @fn Load
			 * @brief Lit une entrée.
			 * @param key La clé.
			 * @return Les données dans binary, success vrai ; success faux si l'entrée manque ou ne porte pas la
			 *         bonne magic, la bonne clé ou toute sa taille.
			 * @note Un texte enregistré (HLSL, MSL, GLSL) revient lui aussi dans binary, jamais dans source.
			 */
			NkShaderConvertResult Load(uint64 key) const noexcept;

			/**
			 * @fn Save
			 * @brief Écrit (ou remplace) une entrée.
			 * @param key    La clé.
			 * @param result Le résultat : binary s'il n'est pas vide, sinon le texte de source.
			 * @return Faux si aucun dossier n'est choisi, si result.success est faux ou si l'écriture échoue.
			 */
			bool Save(uint64 key, const NkShaderConvertResult &result) noexcept;

			/**
			 * @fn Invalidate
			 * @brief Supprime le fichier d'une entrée.
			 * @param key La clé.
			 */
			void Invalidate(uint64 key) noexcept;

			/**
			 * @fn Clear
			 * @brief Supprime tous les fichiers .nksc du dossier.
			 */
			void Clear() noexcept;

			// ── Garbage collection ────────────────────────────────────────────
			// Les fichiers .nksc accumulent dans le cache au fil des sessions :
			// un changement de source produit un nouveau hash -> nouveau .nksc,
			// mais l'ancien reste sur disque indefiniment. Les helpers ci-dessous
			// permettent une purge selective.

			/**
			 * @fn PurgeUnused
			 * @brief Supprime les fichiers .nksc dont la clé n'est pas dans livingKeys.
			 * @param livingKeys Les clés à garder.
			 * @return Le nombre de fichiers supprimés.
			 * @note Une liste vide ne supprime rien.
			 */
			uint32 PurgeUnused(const NkVector<uint64> &livingKeys) noexcept;

			/**
			 * @fn PurgeUnusedThisSession
			 * @brief Supprime les fichiers .nksc ni lus ni écrits pendant cette session (appel typique
			 *        à l'arrêt).
			 * @return Le nombre de fichiers supprimés.
			 * @note Très agressif : pendant une mise au point partielle, il vide le cache des nuanceurs non
			 *       chargés. Une session qui n'a rien touché ne supprime rien.
			 */
			uint32 PurgeUnusedThisSession() noexcept;

			/**
			 * @fn PurgeOlderThan
			 * @brief Supprime les fichiers .nksc modifiés il y a plus de maxAgeSeconds.
			 * @param maxAgeSeconds L'âge limite en secondes, par exemple 30*24*3600 pour 30 jours.
			 * @return Le nombre de fichiers supprimés.
			 */
			uint32 PurgeOlderThan(uint64 maxAgeSeconds) noexcept;

			/**
			 * @fn Global
			 * @brief Donne le cache global du processus.
			 * @return L'instance unique, créée au premier appel, sans dossier tant que SetCacheDir n'est pas
			 *         appelé.
			 */
			static NkShaderCache &Global() noexcept;

		private:
			NkString mCacheDir;
			NkString KeyToPath(uint64 key) const noexcept;

			// Tracking des keys touchees (Load ou Save) durant la session.
			// Utilise par PurgeUnusedThisSession.
			mutable NkVector<uint64> mTouchedKeys;
			mutable bool mTouchedSorted = false;

			void MarkTouched(uint64 key) const noexcept;
			bool IsTouched(uint64 key) const noexcept;
			uint32 PurgeImpl(const NkVector<uint64> &keepKeys, bool ageCheck, uint64 maxAgeSeconds) noexcept;
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSHADERCONVERT_H__
