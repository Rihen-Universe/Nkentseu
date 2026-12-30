/**
 * @file NkAssetImporter.h
 * @brief Système d'import d'assets inspiré d'Unreal Engine.
 * @details Pipeline :
 *            Fichier source (fbx, png, wav…)
 *               → NkAssetImporter::Import()
 *                   → NkAssetMetadata + payload binaire
 *                       → NkAssetIO::Write() → .nkasset
 *
 *          Fonctionnalités :
 *            - Détection automatique du type par extension
 *            - Génération de l'AssetId unique
 *            - Stockage du chemin source pour re-import
 *            - Timestamps pour détecter les changements
 *            - Compression optionnelle du payload
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_SERIALIZATION_ASSET_NKASSETIMPORTER_H
#define NKENTSEU_SERIALIZATION_ASSET_NKASSETIMPORTER_H

#include "NKSerialization/Asset/NkAssetMetadata.h"
#include <ctime>
#include <sys/stat.h>
#include <sys/types.h>

namespace nkentseu {

	// =============================================================================
	// NkImportOptions — Options d'import configurables
	// =============================================================================
	/**
	 * @struct NkImportOptions
	 * @brief Options d'un import : compression, vignette, chemin logique cible, nom, etiquettes et proprietes ajoutees.
	 * Valeurs par defaut = import brut.
	 */
	struct NkImportOptions {
			/// @brief Compresser la charge utile (demande LZ4 en production).
			bool compressPayload = false;

			/// @brief Produire une vignette de 128x128 (pas faite sans bibliothèque d'images).
			bool generateThumbnail = false;

			/// @brief Chemin logique cible, par exemple « /Game/Textures ».
			NkString targetPath;

			/// @brief Nom choisi (vide : le nom du fichier source sans extension).
			NkString overrideName;

			/// @brief Étiquettes ajoutées d'office.
			NkVector<NkString> autoTags;

			/// @brief Propriétés ajoutées par l'appelant.
			NkArchive extraProperties;
	};

	// =============================================================================
	// NkImportResult — Résultat de l'import
	// =============================================================================
	/**
	 * @struct NkImportResult
	 * @brief Resultat d'un import : `success` ; en cas d'echec `error` dit pourquoi, sinon `assetId`, `outputPath` et
	 * les tailles sont remplis.
	 */
	struct NkImportResult {
			bool success = false;	  ///< vrai si l'import a réussi
			NkAssetId assetId;		  ///< identifiant de l'asset produit
			NkString outputPath;	  ///< chemin du .nkasset produit
			NkString error;			  ///< la raison de l'échec (vide en cas de succès)
			nk_size payloadSize = 0u; ///< taille de la charge utile, en octets
			nk_size outputSize = 0u;  ///< taille totale du .nkasset, en octets
	};

	// =============================================================================
	// NkAssetImporter — Import de fichiers sources vers .nkasset
	// =============================================================================
	/**
	 * @class NkAssetImporter
	 * @brief Importe un fichier source vers un `.nkasset` (type par extension, metadonnees, payload brut) ; ne fait que
	 * des fonctions statiques, aucun etat.
	 */
	class NkAssetImporter {
		public:
			// ── Détection du type par extension ───────────────────────────────────────
			/**
			 * @fn DetectType
			 * @brief Deduit le type d'asset de l'extension de `sourcePath` (insensible a la casse) ;
			 * NkAssetType::NK_AssetType_Unknown sans extension, Custom pour une extension non reconnue.
			 * @param sourcePath Chemin du fichier source ; seule son extension est lue.
			 * @return Le type d'asset deduit de l'extension.
			 */
			[[nodiscard]] static NkAssetType DetectType(const char *sourcePath) noexcept {
				if (!sourcePath)
					return NkAssetType::NK_AssetType_Unknown;
				const char *dot = strrchr(sourcePath, '.');
				if (!dot)
					return NkAssetType::NK_AssetType_Unknown;
				const char *ext = dot + 1;

				// Meshes
				if (strcasecmp(ext, "fbx") == 0 || strcasecmp(ext, "obj") == 0 || strcasecmp(ext, "gltf") == 0 ||
					strcasecmp(ext, "glb") == 0 || strcasecmp(ext, "dae") == 0)
					return NkAssetType::NK_AssetType_Static_Mesh;

				// Textures
				if (strcasecmp(ext, "png") == 0 || strcasecmp(ext, "jpg") == 0 || strcasecmp(ext, "jpeg") == 0 ||
					strcasecmp(ext, "tga") == 0 || strcasecmp(ext, "bmp") == 0 || strcasecmp(ext, "hdr") == 0 ||
					strcasecmp(ext, "exr") == 0 || strcasecmp(ext, "dds") == 0)
					return NkAssetType::NK_AssetType_Texture_2D;
				// (2026-09-30) Les autres formats que NKImage decode (Codecs/) : ils
				// tombaient en Custom, et l'import de l'editeur les refusait.
				if (strcasecmp(ext, "gif") == 0 || strcasecmp(ext, "svg") == 0 || strcasecmp(ext, "webp") == 0 ||
					strcasecmp(ext, "qoi") == 0 || strcasecmp(ext, "ico") == 0 || strcasecmp(ext, "ppm") == 0)
					return NkAssetType::NK_AssetType_Texture_2D;

				// Sons
				if (strcasecmp(ext, "wav") == 0 || strcasecmp(ext, "ogg") == 0 || strcasecmp(ext, "mp3") == 0 ||
					strcasecmp(ext, "flac") == 0 || strcasecmp(ext, "opus") == 0)
					return NkAssetType::NK_AssetType_Sound;

				// Shaders
				if (strcasecmp(ext, "glsl") == 0 || strcasecmp(ext, "hlsl") == 0 || strcasecmp(ext, "vert") == 0 ||
					strcasecmp(ext, "frag") == 0 || strcasecmp(ext, "comp") == 0 || strcasecmp(ext, "spv") == 0)
					return NkAssetType::NK_AssetType_Shader;

				// Scripts
				if (strcasecmp(ext, "lua") == 0 || strcasecmp(ext, "py") == 0 || strcasecmp(ext, "js") == 0)
					return NkAssetType::NK_AssetType_Script;

				// Fonts
				if (strcasecmp(ext, "ttf") == 0 || strcasecmp(ext, "otf") == 0)
					return NkAssetType::NK_AssetType_Font;

				// Data
				if (strcasecmp(ext, "json") == 0 || strcasecmp(ext, "csv") == 0 || strcasecmp(ext, "xml") == 0 ||
					strcasecmp(ext, "yaml") == 0)
					return NkAssetType::NK_AssetType_Data_Table;

				return NkAssetType::NK_AssetType_Custom;
			}

			// ── Import principal ───────────────────────────────────────────────────────
			// Lit le fichier source, génère les métadonnées et écrit un .nkasset.
			// Le payload est le contenu brut du fichier source (non transformé).
			// En production, on brancherait ici les convertisseurs (FBX→NkMesh, etc.)
			/**
			 * @fn Import
			 * @brief Importe `sourcePath` dans `outputDir` et ecrit le `.nkasset` ; ne leve pas d'exception : l'echec
			 * est dans `NkImportResult::error`. Lecture et ecriture de fichier : appel bloquant, a faire hors du fil de
			 * rendu.
			 * @param sourcePath Chemin du fichier source a importer (non nul).
			 * @param outputDir Dossier ou le .nkasset est ecrit (non nul).
			 * @param opts Options d'import : nom force, chemin logique, etiquettes et proprietes ajoutees.
			 * @return Le resultat de l'import : succes, chemin du .nkasset ecrit, ou le message d'erreur.
			 */
			[[nodiscard]] static NkImportResult Import(const char *sourcePath, const char *outputDir,
													   const NkImportOptions &opts = {}) noexcept {
				NkImportResult result;

				if (!sourcePath || !outputDir) {
					result.error = NkString("Null path");
					return result;
				}

				// ── Lire le fichier source ────────────────────────────────────────────
				NkFile file;
				if (!file.Open(sourcePath, NkFileMode::NK_FileMode_Read)) {
					result.error = NkString::Fmtf("Cannot open source: %s", sourcePath);
					return result;
				}

				nk_size srcSize = static_cast<nk_size>(file.GetSize());
				NkVector<nk_uint8> payload;
				payload.Resize(srcSize);

				if (srcSize > 0 && file.Read(payload.Data(), srcSize) != srcSize) {
					file.Close();
					result.error = NkString("Read error on source file");
					return result;
				}

				file.Close();

				// ── Construire les métadonnées ────────────────────────────────────────
				NkAssetMetadata meta;
				meta.type = DetectType(sourcePath);

				// Nom de l'asset
				NkString name;
				if (!opts.overrideName.Empty()) {
					name = opts.overrideName;
				} else {
					// Extraire le nom du fichier sans extension
					const char *slash = strrchr(sourcePath, '/');
					if (!slash)
						slash = strrchr(sourcePath, '\\');
					const char *basename = slash ? slash + 1 : sourcePath;
					const char *dot = strrchr(basename, '.');
					name = dot ? NkString(basename, static_cast<nk_size>(dot - basename)) : NkString(basename);
				}

				// Chemin logique
				NkString logicalPath;
				if (!opts.targetPath.Empty()) {
					logicalPath = opts.targetPath;
					if (logicalPath.Back() != '/')
						logicalPath.Append('/');
					logicalPath.Append(name);
				} else {
					logicalPath = NkString("/Game/") + name;
				}
				// ID stable derive du chemin logique : reimport produit le meme ID.
				meta.id = NkAssetId::FromName(logicalPath.View());
				meta.assetPath = NkAssetPath(logicalPath.View());
				meta.typeName = NkString(NkAssetTypeName(meta.type));
				meta.sourceFilePath = NkString(sourcePath);
				meta.assetVersion = 1u;
				meta.importTimestamp = static_cast<nk_uint64>(::time(nullptr));

				// Tags automatiques
				for (nk_size i = 0; i < opts.autoTags.Size(); ++i)
					meta.AddTag(opts.autoTags[i].View());
				// Tag type
				meta.AddTag(NkAssetTypeName(meta.type));

				// Propriétés supplémentaires
				meta.properties.Merge(opts.extraProperties);
				meta.properties.SetString(
					"source_format",
					NkString(strrchr(sourcePath, '.') ? strrchr(sourcePath, '.') + 1 : "unknown").View());
				meta.properties.SetUInt64("source_size", srcSize);

				// ── Chemin de sortie ──────────────────────────────────────────────────
				NkString outPath(outputDir);
				if (outPath.Back() != '/' && outPath.Back() != '\\')
					outPath.Append('/');
				outPath.Append(name);
				outPath.Append(".nkasset");

				// ── Écriture du .nkasset ──────────────────────────────────────────────
				NkString writeErr;
				if (!NkAssetIO::Write(outPath.CStr(), meta, srcSize > 0 ? payload.Data() : nullptr, srcSize,
									  &writeErr)) {
					result.error = writeErr;
					return result;
				}

				// ── Enregistrer dans le registre global ───────────────────────────────
				NkAssetRecord rec;
				rec.id = meta.id;
				rec.assetPath = meta.assetPath;
				rec.type = meta.type;
				rec.typeName = meta.typeName;
				rec.diskPath = outPath;
				NkAssetRegistry::Global().Register(rec);

				// ── Résultat ──────────────────────────────────────────────────────────
				result.success = true;
				result.assetId = meta.id;
				result.outputPath = outPath;
				result.payloadSize = srcSize;

				// Taille du fichier de sortie
				FILE *fo = fopen(outPath.CStr(), "rb");
				if (fo) {
					fseek(fo, 0, SEEK_END);
					result.outputSize = static_cast<nk_size>(ftell(fo));
					fclose(fo);
				}

				return result;
			}

			// ── Re-import : mettre à jour un asset existant ───────────────────────────
			/**
			 * @fn Reimport
			 * @brief Refait l'import d'un `.nkasset` existant depuis son fichier source memorise ; echec si le fichier
			 * est illisible ou n'a pas de source (asset cree a la main).
			 * @param assetPath Chemin du .nkasset existant.
			 * @param opts Options d'import appliquees a ce nouvel import.
			 * @return Le resultat du nouvel import, ou l'echec si l'asset est illisible ou sans source.
			 */
			[[nodiscard]] static NkImportResult Reimport(const char *assetPath, // chemin du .nkasset existant
														 const NkImportOptions &opts = {}) noexcept {
				NkImportResult result;

				// Lire les métadonnées existantes pour récupérer le sourceFilePath
				NkAssetMetadata existingMeta;
				NkString err;
				if (!NkAssetIO::ReadMetadata(assetPath, existingMeta, &err)) {
					result.error = NkString::Fmtf("Cannot read existing asset: %s", err.CStr());
					return result;
				}

				if (existingMeta.sourceFilePath.Empty()) {
					result.error = NkString("Asset has no source file path (manual asset?)");
					return result;
				}

				// Récupérer le répertoire de sortie depuis le chemin existant
				NkString outDir(assetPath);
				nk_size slash = outDir.RFind('/');
				if (slash == NkString::npos)
					slash = outDir.RFind('\\');
				if (slash != NkString::npos)
					outDir = outDir.SubStr(0, slash);
				else
					outDir = NkString(".");

				// Ré-importer depuis la source
				NkImportOptions reimportOpts = opts;
				if (reimportOpts.targetPath.Empty())
					reimportOpts.targetPath = existingMeta.assetPath.GetParent();
				if (reimportOpts.overrideName.Empty())
					reimportOpts.overrideName = existingMeta.assetPath.name;

				return Import(existingMeta.sourceFilePath.CStr(), outDir.CStr(), reimportOpts);
			}

			// ── Vérification si le fichier source a changé ────────────────────────────
			/**
			 * @fn NeedsReimport
			 * @brief true si le fichier source est plus recent que la date d'import de l'asset ; false aussi quand
			 * l'asset est illisible ou sans source.
			 * @param assetPath Chemin du .nkasset a examiner.
			 * @return true si la source est plus recente que l'import, false sinon.
			 */
			[[nodiscard]] static bool NeedsReimport(const char *assetPath) noexcept {
				NkAssetMetadata meta;
				if (!NkAssetIO::ReadMetadata(assetPath, meta))
					return false;
				if (meta.sourceFilePath.Empty())
					return false;

				// Vérifier le timestamp du fichier source
				struct stat st{};
				if (stat(meta.sourceFilePath.CStr(), &st) != 0)
					return false;
				nk_uint64 srcTimestamp = static_cast<nk_uint64>(st.st_mtime);
				return srcTimestamp > meta.importTimestamp;
			}

		private:
			// strcasecmp portable
			static int strcasecmp(const char *a, const char *b) noexcept {
				while (*a && *b) {
					char ca = (*a >= 'A' && *a <= 'Z') ? (*a + 32) : *a;
					char cb = (*b >= 'A' && *b <= 'Z') ? (*b + 32) : *b;
					if (ca != cb)
						return ca - cb;
					++a;
					++b;
				}
				return *a - *b;
			}
	};

	// =============================================================================
	// NkAssetCooker — Cuisson d'assets (optimisation pour la plateforme cible)
	// =============================================================================
	/**
	 * @class NkAssetCooker
	 * @brief Cuit un `.nkasset` pour une plateforme cible (taille des textures, retrait des chemins sources et des
	 * vignettes) ; fonctions statiques.
	 */
	class NkAssetCooker {
		public:
			/**
			 * @enum Platform
			 * @brief Plateforme visee par la cuisson.
			 */
			enum class Platform { NK_Platform_PC, NK_Platform_Console, NK_Platform_Mobile, NK_Platform_Web };

			/**
			 * @struct CookOptions
			 * @brief Reglages de la cuisson : plateforme, compression, retrait des chemins sources et des vignettes,
			 * taille maximale des textures (pixels, 0 = sans limite).
			 */
			struct CookOptions {
					Platform platform = Platform::NK_Platform_PC; ///< plateforme visée
					bool compressPayload = true;				  ///< compresser la charge utile
					bool stripSourcePaths = true;				  ///< retirer sourceFilePath de la version cuite
					bool stripThumbnails = true;				  ///< retirer les vignettes
					nk_uint32 maxTextureSize = 4096u; ///< taille maximale des textures, en pixels (0 : sans limite)
			};

			// Cuit un .nkasset vers un répertoire de destination
			/**
			 * @fn Cook
			 * @brief Cuit `inputAsset` vers `outputDir` selon `opts` ; rend false et renseigne `err` (s'il n'est pas
			 * nul) en cas d'echec de lecture ou d'ecriture.
			 * @param inputAsset Chemin du .nkasset a cuire.
			 * @param outputDir Dossier ou l'asset cuit est ecrit.
			 * @param opts Options de cuisson : plateforme cible, retrait des chemins source et des vignettes.
			 * @param err Recoit le message d'erreur en cas d'echec ; peut etre nul.
			 * @return true si l'asset cuit est ecrit, false en cas d'echec de lecture ou d'ecriture.
			 */
			[[nodiscard]] static bool Cook(const char *inputAsset, const char *outputDir, const CookOptions &opts,
										   NkString *err = nullptr) noexcept {
				// Lire l'asset complet
				NkAssetMetadata meta;
				NkVector<nk_uint8> payload;
				NkString readErr;
				if (!NkAssetIO::ReadFull(inputAsset, meta, payload, &readErr)) {
					if (err)
						*err = NkString::Fmtf("Cook read error: %s", readErr.CStr());
					return false;
				}

				// Appliquer les transformations de cuisson
				if (opts.stripSourcePaths)
					meta.sourceFilePath.Clear();
				if (opts.stripThumbnails)
					meta.thumbnailData.Clear();

				// Ajouter des tags de plateforme
				const char *platformTag = "PC";
				switch (opts.platform) {
					case Platform::NK_Platform_Console:
						platformTag = "console";
						break;
					case Platform::NK_Platform_Mobile:
						platformTag = "mobile";
						break;
					case Platform::NK_Platform_Web:
						platformTag = "web";
						break;
					default:
						break;
				}
				meta.AddTag(platformTag);
				meta.AddTag("cooked");

				// Chemin de sortie
				NkString outPath(outputDir);
				if (outPath.Back() != '/' && outPath.Back() != '\\')
					outPath.Append('/');
				outPath.Append(meta.assetPath.name);
				outPath.Append(".nkasset");

				// Écriture
				return NkAssetIO::Write(outPath.CStr(), meta, payload.Empty() ? nullptr : payload.Data(),
										payload.Size(), err);
			}
	};

} // namespace nkentseu

#endif // NKENTSEU_SERIALIZATION_ASSET_NKASSETIMPORTER_H
