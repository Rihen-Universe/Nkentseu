/**
 * @file NkSLCompiler.h
 * @brief Le compilateur NkSL (version 4.0) : prétraitement, analyse, génération par cible, cache, bibliothèque.
 * @ingroup NKSL
 *
 *          Corrections de la version 4.0 : cache en table de hachage (recherche en O(1)) ; glslang initialisé une seule
 *          fois, sûr entre fils ; Preprocess avec garde d'inclusion ; NkSLShaderLibrary protégée par un mutex sur
 * toutes ses méthodes publiques. La conversion vers NkShaderDesc (type NKRHI) vit dans NkSLIntegration, côté NKRHI :
 *          NKSL ne dépend pas de NKRHI.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKSL_NKSLCOMPILER_H__
#define __NKENTSEU_NKSL_NKSLCOMPILER_H__
#include "NKSL/Core/NkSLTypes.h"
#include "NKSL/Frontend/NkSLSemantic.h"
#include "NKSL/CodeGen/NkSLCodeGen.h"

#include "NKContainers/Associative/NkUnorderedMap.h"
#include "NKThreading/NkMutex.h"

/**
 * @typedef NkSLMutexLock
 * @brief Le verrou à portée de NKSL (alias local, évite l'ambiguïté entre NkScopedLock et NkScopedMutex).
 * @ingroup NKSL
 */
using NkSLMutexLock = nkentseu::threading::NkScopedLockMutex;

namespace nkentseu {

	// =============================================================================
	// Entrée de cache
	// =============================================================================
	/**
	 * @struct NkSLCacheEntry
	 * @brief Une entrée du cache : clé (empreinte, cible, étage) et résultat gardé (octets ou texte).
	 * @ingroup NKSL
	 * @note timestamp n'est ni rempli ni écrit sur disque aujourd'hui.
	 */
	struct NkSLCacheEntry {
			uint64 sourceHash = 0; ///< Empreinte du texte source.
			NkSLTarget target = NkSLTarget::NK_SLTarget_GLSL; ///< Cible de la compilation.
			NkSLStage stage = NkSLStage::NK_SLStage_Vertex; ///< Étage compilé.
			NkVector<uint8> bytecode; ///< Résultat binaire, quand la cible en produit un.
			NkString source; ///< Résultat en texte, quand la cible en produit un.
			uint64 timestamp = 0; ///< Date de l'entrée ; ni remplie ni écrite sur disque aujourd'hui.
			bool isSpirv = false; ///< Vrai si bytecode contient du SPIR-V.
	};

	// =============================================================================
	// NkSLCache : O(1) via NkUnorderedMap
	// =============================================================================
	/**
	 * @class NkSLCache
	 * @brief Le cache des compilations, en mémoire et dans le fichier <dossier>/nksl.cache ; sûr entre fils.
	 * @ingroup NKSL
	 */
	class NkSLCache {
		public:
			/**
			 * @brief Crée le cache et charge le fichier du dossier, s'il est donné.
			 * @param cacheDir Le dossier du fichier nksl.cache ; vide : cache en mémoire seulement.
			 */
			explicit NkSLCache(const NkString &cacheDir = "");

			/**
			 * @fn SetDirectory
			 * @brief Change le dossier du fichier de cache (sans le charger : appeler Load).
			 * @param dir Le nouveau dossier.
			 */
			void SetDirectory(const NkString &dir) {
				NkSLMutexLock lock(mMutex);
				mCacheDir = dir;
			}

			/**
			 * @fn Has
			 * @brief Indique si une compilation est en cache.
			 * @param hash L'empreinte de la source et des options (NkSLCompiler::HashSource).
			 * @param t    La cible.
			 * @param s    L'étage.
			 * @return true si l'entrée existe.
			 */
			bool Has(uint64 hash, NkSLTarget t, NkSLStage s) const;
			/**
			 * @fn Get
			 * @brief Lit une compilation en cache.
			 * @param hash L'empreinte de la source et des options.
			 * @param t    La cible.
			 * @param s    L'étage.
			 * @param out  Reçoit une copie de l'entrée si elle existe ; inchangé sinon.
			 * @return true si l'entrée existe.
			 */
			bool Get(uint64 hash, NkSLTarget t, NkSLStage s, NkSLCacheEntry &out) const;
			/**
			 * @fn Put
			 * @brief Range une compilation (texte et octets), en remplaçant l'entrée de même clé.
			 * @param hash L'empreinte de la source et des options.
			 * @param t    La cible.
			 * @param s    L'étage.
			 * @param r    Le résultat ; seuls source et bytecode sont gardés.
			 */
			void Put(uint64 hash, NkSLTarget t, NkSLStage s, const NkSLCompileResult &r);
			/**
			 * @fn Clear
			 * @brief Vide le cache en mémoire (le fichier ne change pas).
			 */
			void Clear();
			/**
			 * @fn Flush
			 * @brief Écrit tout le cache dans <dossier>/nksl.cache (format binaire) ; sans dossier : rien.
			 */
			void Flush();
			/**
			 * @fn Load
			 * @brief Ajoute au cache les entrées du fichier <dossier>/nksl.cache, s'il existe.
			 * @note Un fichier tronqué est lu jusqu'à la dernière entrée complète.
			 */
			void Load();

			/**
			 * @fn Size
			 * @brief Le nombre d'entrées en mémoire.
			 * @return Le nombre d'entrées.
			 */
			uint32 Size() const {
				NkSLMutexLock lock(mMutex);
				return (uint32)mEntries.Size();
			}

		private:
			uint64 MakeKey(uint64 hash, NkSLTarget t, NkSLStage s) const;

			NkString mCacheDir;
			NkUnorderedMap<uint64, NkSLCacheEntry> mEntries; // O(1) lookup
			mutable threading::NkMutex mMutex;
	};

	// =============================================================================
	// Résultat avec reflection
	// =============================================================================
	/**
	 * @struct NkSLCompileResultWithReflection
	 * @brief Un résultat de compilation accompagné de la réflexion de l'étage.
	 * @ingroup NKSL
	 */
	struct NkSLCompileResultWithReflection {
			NkSLCompileResult result; ///< Résultat de la compilation.
			NkSLReflection reflection; ///< Réflexion du shader ; valable si hasReflection est vrai.
			bool hasReflection = false; ///< Vrai si reflection a été remplie.
	};

	// =============================================================================
	// NkSLCompiler : v4.0
	// =============================================================================
	/**
	 * @class NkSLCompiler
	 * @brief Le compilateur NkSL : un texte NkSL et un étage en entrée, le code d'une cible en sortie.
	 * @ingroup NKSL
	 */
	class NkSLCompiler {
		public:
			/**
			 * @brief Crée le compilateur et son cache.
			 * @param cacheDir Le dossier du fichier de cache, chargé s'il existe ; vide : cache en mémoire seulement.
			 */
			explicit NkSLCompiler(const NkString &cacheDir = "");
			/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
			~NkSLCompiler() = default;

			/**
			 * @fn Compile
			 * @brief Compile un étage pour une cible.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param target   La cible (GLSL, GLSL Vulkan, SPIR-V, HLSL DX11 ou DX12, MSL, C++, bytecode).
			 * @param opts     Les options de compilation.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Le résultat ; success faux en cas d'erreur de prétraitement, d'analyse syntaxique ou de
			 *         génération, ou de lancer de rayons demandé hors Vulkan et SPIR-V.
			 * @note Étapes : cache (si activé), prétraitement, analyse syntaxique, analyse sémantique en
			 *       AVERTISSEMENTS seulement (CompileWithSemantic la rend bloquante), génération ; une réussite est
			 *       mise en cache. Pour SPIR-V : GLSL Vulkan puis glslang ; en cas d'échec le texte GLSL est gardé
			 *       pour le diagnostic, jamais comme résultat.
			 */
			NkSLCompileResult Compile(const NkString &source, NkSLStage stage, NkSLTarget target,
									  const NkSLCompileOptions &opts = {}, const NkString &filename = "shader");

			/**
			 * @fn CompileWithReflection
			 * @brief Compile un étage et, s'il réussit, en relève la réflexion.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param target   La cible.
			 * @param opts     Les options de compilation.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Le résultat de Compile ; reflection et hasReflection = true seulement en cas de réussite.
			 * @note La réflexion refait le prétraitement et l'analyse syntaxique (deux passes, pas une).
			 */
			NkSLCompileResultWithReflection CompileWithReflection(const NkString &source, NkSLStage stage,
																  NkSLTarget target,
																  const NkSLCompileOptions &opts = {},
																  const NkString &filename = "shader");

			/**
			 * @fn Reflect
			 * @brief Relève la réflexion d'un étage, sans générer de code.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param filename Le nom porté par les diagnostics.
			 * @return La réflexion ; vide en cas d'erreur de prétraitement ou d'analyse syntaxique.
			 */
			NkSLReflection Reflect(const NkString &source, NkSLStage stage, const NkString &filename = "shader");

			/**
			 * @struct MultiTargetResult
			 * @brief Les résultats d'une compilation vers plusieurs cibles, et la réflexion commune.
			 */
			struct MultiTargetResult {
					NkVector<NkSLCompileResult> results; ///< Un résultat par cible demandée.
					NkSLReflection reflection; ///< Réflexion commune aux cibles.

					/**
					 * @fn AllSucceeded
					 * @brief Indique si toutes les cibles ont réussi.
					 * @return true si chaque résultat a success vrai (vrai aussi pour une liste vide).
					 */
					bool AllSucceeded() const {
						for (auto &r : results)
							if (!r.success)
								return false;
						return true;
					}
			};

			/**
			 * @fn CompileAllTargets
			 * @brief Compile un étage vers plusieurs cibles.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param targets  Les cibles, dans l'ordre voulu.
			 * @param opts     Les options de compilation.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Un résultat par cible (même ordre que targets) et la réflexion, relevée une fois.
			 */
			MultiTargetResult CompileAllTargets(const NkString &source, NkSLStage stage,
												const NkVector<NkSLTarget> &targets,
												const NkSLCompileOptions &opts = {},
												const NkString &filename = "shader");

			/**
			 * @fn CompileToSPIRV
			 * @brief Compile du GLSL Vulkan (pas du NkSL) en SPIR-V.
			 * @param glslSource Le texte GLSL Vulkan.
			 * @param stage      L'étage.
			 * @param opts       Les options ; spirvVersion choisit la version SPIR-V.
			 * @return Le résultat : les mots SPIR-V en octets dans bytecode, ou les erreurs de glslang.
			 * @note Essaie shaderc puis glslang s'ils sont compilés (NKSL_HAS_SHADERC, NKSL_HAS_GLSLANG), puis
			 *       NkGLSLToSPIRV (le chemin réel, NKGLSlang).
			 */
			NkSLCompileResult CompileToSPIRV(const NkString &glslSource, NkSLStage stage,
											 const NkSLCompileOptions &opts = {});

			/**
			 * @fn CompileToMSLSpirvCross
			 * @brief Compile un étage NkSL en MSL par SPIRV-Cross.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param opts     Les options de compilation.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Compile(source, stage, NK_SLTarget_MSL_SPIRV_Cross, opts, filename).
			 */
			NkSLCompileResult CompileToMSLSpirvCross(const NkString &source, NkSLStage stage,
													 const NkSLCompileOptions &opts = {},
													 const NkString &filename = "shader");

			// NOTE : FillShaderDesc / FillShaderDescWithReflection (produisant un
			// NkShaderDesc, type NKRHI) ont été déplacés dans NkSLIntegration (côté
			// NKRHI). NKSL ne dépend PAS de NKRHI (inversion de dépendance) : le
			// compilateur ne produit que des sorties NkSL natives (source/bytecode/
			// réflexion). La conversion vers NkShaderDesc est l'affaire de l'intégration.

			/**
			 * @fn Validate
			 * @brief Vérifie un texte sans rien générer : prétraitement, syntaxe, sémantique.
			 * @param source   Le texte NkSL.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Tous les diagnostics, erreurs et avertissements mêlés (isFatal les distingue) ; vide si tout va.
			 * @note L'analyse sémantique se fait comme pour un nuanceur de sommets ; elle n'a lieu que sans erreur
			 *       de syntaxe.
			 */
			NkVector<NkSLCompileError> Validate(const NkString &source, const NkString &filename = "shader");

			/**
			 * @fn Preprocess
			 * @brief Prétraite un texte : #include (avec garde, comme #pragma once), #define d'objets, #if, #ifdef,
			 *        #ifndef, #elif, #else, #endif, #undef.
			 * @param source        Le texte.
			 * @param baseDir       Le dossier des #include relatifs ; vide : chemins pris tels quels.
			 * @param errors        Reçoit les diagnostics (par exemple « #include not found ») ; peut être nul.
			 * @param includedFiles Les fichiers déjà inclus, partagés entre appels récursifs ; nul : une liste locale.
			 * @return Le texte prétraité ; chaque inclusion est encadrée de directives #line pour garder les numéros.
			 */
			NkString Preprocess(const NkString &source, const NkString &baseDir = "",
								NkVector<NkSLCompileError> *errors = nullptr,
								NkVector<NkString> *includedFiles = nullptr);

			/**
			 * @fn CompileWithSemantic
			 * @brief Compile un étage avec une analyse sémantique BLOQUANTE.
			 * @param source   Le texte NkSL.
			 * @param stage    L'étage.
			 * @param target   La cible.
			 * @param opts     Les options de compilation.
			 * @param filename Le nom porté par les diagnostics.
			 * @return Le résultat ; success faux dès qu'une erreur sémantique est relevée. Les avertissements
			 *         sémantiques sont joints au résultat.
			 * @note Ne passe pas par le cache.
			 */
			NkSLCompileResult CompileWithSemantic(const NkString &source, NkSLStage stage, NkSLTarget target,
												  const NkSLCompileOptions &opts = {},
												  const NkString &filename = "shader");

			/**
			 * @fn SetCacheDir
			 * @brief Change le dossier du fichier de cache.
			 * @param dir Le nouveau dossier (le fichier n'est pas rechargé).
			 */
			void SetCacheDir(const NkString &dir);

			/**
			 * @fn SetGlslangPath
			 * @brief Retient le chemin d'un exécutable glslang.
			 * @param path Le chemin.
			 * @note Sans effet aujourd'hui : la valeur n'est lue nulle part (NkGLSLToSPIRV est lié directement).
			 */
			void SetGlslangPath(const NkString &path) {
				mGlslangPath = path;
			}

			/**
			 * @fn EnableCache
			 * @brief Active ou coupe le cache de Compile et CompileWithReflection.
			 * @param v Vrai : chercher dans le cache avant de compiler, et y ranger chaque succès.
			 */
			void EnableCache(bool v) {
				mCacheEnabled = v;
			}

			/**
			 * @fn EnableDebug
			 * @brief Retient un mode de débogage.
			 * @param v Vrai pour l'activer.
			 * @note Sans effet aujourd'hui : la valeur n'est lue nulle part ; les informations de débogage se
			 *       demandent par NkSLCompileOptions.
			 */
			void EnableDebug(bool v) {
				mDebugMode = v;
			}

			/**
			 * @fn GetCache
			 * @brief Donne accès au cache du compilateur.
			 * @return Le cache (par exemple pour Flush ou Clear).
			 */
			NkSLCache &GetCache() {
				return mCache;
			}

		private:
			uint64 HashSource(const NkString &src, NkSLStage stage, NkSLTarget target,
							  const NkSLCompileOptions &opts) const;

			bool GLSLtoSPIRVGlslang(const NkString &glsl, NkSLStage stage, const NkSLCompileOptions &opts,
									NkVector<uint8> &spirvOut, NkVector<NkSLCompileError> &errors);

			bool GLSLtoSPIRVShaderc(const NkString &glsl, NkSLStage stage, const NkSLCompileOptions &opts,
									NkVector<uint8> &spirvOut, NkVector<NkSLCompileError> &errors);

			NkSLCache mCache;
			NkString mGlslangPath;
			NkString mFilename; // utilisé dans Preprocess pour les directives #line
			bool mCacheEnabled = true;
			bool mDebugMode = false;
	};

	// =============================================================================
	// NkSLShaderLibrary : bibliothèque avec hot-reload, thread-safe
	// =============================================================================
	/**
	 * @class NkSLShaderLibrary
	 * @brief Bibliothèque de nuanceurs nommés, compilés ensemble et rechargés à chaud ; chaque accès prend un
	 *        verrou interne.
	 * @note Les entrées s'ajoutent sans contrôle de nom : un nom enregistré deux fois donne deux entrées, et
	 *       Get, GetReflection rendent la première.
	 */
	class NkSLShaderLibrary {
		public:
			/**
			 * @struct ShaderEntry
			 * @brief Une entrée : un texte NkSL, ses étages et leurs résultats.
			 * @note sourcePath est vide pour une entrée en ligne (RegisterInline) ; compiled suit l'ordre de
			 *       stages ; dirty vaut vrai tant que l'entrée attend une compilation.
			 */
			struct ShaderEntry {
					NkString name; ///< Nom du shader.
					NkString sourcePath; ///< Chemin du fichier source.
					NkString source; ///< Texte source.
					NkVector<NkSLStage> stages; ///< Étages présents.
					NkVector<NkSLCompileResult> compiled; ///< Résultats compilés.
					NkSLReflection reflection; ///< Réflexion du shader.
					bool dirty = true; ///< Vrai : le shader doit être recompilé.
			};

			/**
			 * @brief Crée une bibliothèque vide.
			 * @param compiler Le compilateur utilisé (non possédé ; il doit vivre plus longtemps que la bibliothèque).
			 * @param baseDir  Le dossier des chemins passés à Register ; vide : chemins pris tels quels.
			 */
			explicit NkSLShaderLibrary(NkSLCompiler *compiler, const NkString &baseDir = "");

			/**
			 * @fn Register
			 * @brief Enregistre un nuanceur lu dans un fichier.
			 * @param name     Le nom de l'entrée.
			 * @param filePath Le chemin du fichier, relatif à baseDir.
			 * @param stages   Les étages à compiler à partir de ce texte.
			 * @return Faux si le fichier n'existe pas ; vrai sinon. L'entrée attend CompileAll.
			 */
			bool Register(const NkString &name, const NkString &filePath, const NkVector<NkSLStage> &stages);

			/**
			 * @fn RegisterInline
			 * @brief Enregistre un nuanceur donné en texte (jamais rechargé à chaud).
			 * @param name   Le nom de l'entrée.
			 * @param source Le texte NkSL.
			 * @param stages Les étages à compiler.
			 * @return Toujours vrai. L'entrée attend CompileAll.
			 */
			bool RegisterInline(const NkString &name, const NkString &source, const NkVector<NkSLStage> &stages);

			/**
			 * @fn CompileAll
			 * @brief Compile chaque entrée en attente, pour chacun de ses étages (par CompileWithReflection).
			 * @param target La cible.
			 * @param opts   Les options de compilation.
			 * @return Vrai si tous les étages compilés ont réussi.
			 * @note La réflexion retenue est celle du premier étage qui en fournit une. Une entrée déjà compilée
			 *       n'est pas recompilée : appeler CompileAll avec une autre cible ne change rien.
			 */
			bool CompileAll(NkSLTarget target, const NkSLCompileOptions &opts = {});

			/**
			 * @fn Get
			 * @brief Cherche le résultat d'un étage d'une entrée.
			 * @param name   Le nom de l'entrée.
			 * @param stage  L'étage.
			 * @param target Ignoré : la bibliothèque ne garde qu'un résultat par étage, celui du dernier CompileAll.
			 * @return Le résultat, ou nullptr si l'entrée, l'étage ou sa compilation manquent.
			 * @note Le pointeur vit dans la bibliothèque : il devient invalide au prochain Register, RegisterInline,
			 *       CompileAll ou HotReload.
			 */
			const NkSLCompileResult *Get(const NkString &name, NkSLStage stage, NkSLTarget target) const;
			/**
			 * @fn GetReflection
			 * @brief Donne la réflexion d'une entrée.
			 * @param name Le nom de l'entrée.
			 * @return La réflexion, ou nullptr si le nom est inconnu.
			 * @note Même durée de vie que le pointeur de Get.
			 */
			const NkSLReflection *GetReflection(const NkString &name) const;

			// FillShaderDesc* (NkShaderDesc = type NKRHI) déplacés dans NkSLIntegration.

			/**
			 * @fn HotReload
			 * @brief Relit les fichiers des entrées, marque celles qui ont changé, puis appelle CompileAll.
			 * @param target La cible.
			 * @param opts   Les options de compilation.
			 * @return Le nombre d'entrées compilées après l'appel.
			 * @note DÉFAUT CONNU (24/12/2026) : ce nombre compte toutes les entrées (CompileAll les laisse toutes
			 *       à jour), pas seulement celles qui ont changé.
			 */
			uint32 HotReload(NkSLTarget target, const NkSLCompileOptions &opts = {});

			/**
			 * @fn Count
			 * @brief Compte les entrées.
			 * @return Le nombre d'entrées enregistrées.
			 */
			uint32 Count() const {
				NkSLMutexLock lock(mMutex);
				return (uint32)mEntries.Size();
			}

		private:
			NkSLCompiler *mCompiler = nullptr;
			NkString mBaseDir;
			NkVector<ShaderEntry> mEntries;
			mutable threading::NkMutex mMutex; // protège mEntries
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSL_NKSLCOMPILER_H__
