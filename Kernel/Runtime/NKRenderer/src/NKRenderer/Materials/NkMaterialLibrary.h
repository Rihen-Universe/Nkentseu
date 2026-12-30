/**
 * @file NkMaterialLibrary.h
 * @brief Le chargement, le cache (par identifiant d'actif, avec compte de références) et le rechargement à chaud
 *        des matériaux .nkasset.
 * @details NKRenderer Phase G
 *
 *          Charge / cache / hot-reload des materiaux .nkasset.
 *
 *          Architecture (pattern Hazel Engine) :
 *
 *            .nkasset (disque)
 *              |
 *              v   NkAssetIO::ReadMetadata + ReadPayload
 *            NkMaterialAsset (struct serialisable)
 *              |
 *              v   NkMaterialLibrary::Load()
 *            NkMaterialInstance* (cache par NkAssetId, ref-counted)
 *              |
 *              v   NkMatInstHandle pour NkDrawCall3D::material
 *
 *          Convention chemin logique : "/Materials/<categorie>/<nom>".
 *          Convention disque : "<assetRoot>/Materials/<categorie>/<nom>.nkasset".
 *
 *          Hot-reload :
 *            NkFileWatcher surveille <assetRoot>/Materials/, callback OnFileChanged
 *            declenche reload de l'asset modifie : la NkMaterialInstance existante
 *            est patchee sur place (les NkMatInstHandle restent valides).
 *
 *          Lazy resolution textures :
 *            Les NkMaterialTextureRef.assetId sont resolus en NkTexHandle au moment
 *            du Bind, pas au Load. Evite de tirer toutes les textures meme pour des
 *            materiaux jamais utilises.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKMATERIALLIBRARY_H__
#define __NKENTSEU_NKRENDERER_NKMATERIALLIBRARY_H__
#include "NKRenderer/Materials/NkMaterialAsset.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKSerialization/Asset/NkAssetMetadata.h"
#include "NKContainers/Associative/NkHashMap.h"

// Forward NkFileWatcher (defined in NKFileSystem) pour eviter inclusion lourde
namespace nkentseu {
	class NkFileWatcher;
	class NkFileWatcherCallback;
} // namespace nkentseu

namespace nkentseu {
	namespace renderer {

		class NkMaterialSystem;

		/**
		 * @brief Cache + scan + hot-reload de .nkasset Material
		 */
		class NkMaterialLibrary {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkMaterialLibrary() = default;
				/// @brief Libère la bibliothèque.
				~NkMaterialLibrary();

				// ── Cycle de vie ──────────────────────────────────────────────
				/// @brief Initialise la bibliothèque.
				/// @param device Périphérique.
				/// @param materialSystem Système de matériaux.
				/// @param textureLibrary Bibliothèque de textures.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkMaterialSystem *materialSystem, NkTextureLibrary *textureLibrary);
				/// @brief Libère les ressources.
				void Shutdown();

				/// @brief Dit si la bibliothèque est prête.
				/// @return Vrai si oui.
				bool IsValid() const noexcept {
					return mDevice != nullptr;
				}

				// ── Scan & registry ───────────────────────────────────────────
				/// @brief Scanne recursivement le dossier (typiquement
				/// "Resources/NKRenderer/Materials") et enregistre chaque
				/// .nkasset Material dans NkAssetRegistry::Global() sans charger
				/// les payloads. Retourne le nombre d'assets indexes.
				uint32 ScanDirectory(const NkString &assetRootDir);

				// ── Load ──────────────────────────────────────────────────────
				/// @brief Load par chemin logique : "/Materials/Metals/Gold".
				/// Cache ref-counted : 2x meme chemin -> meme NkMatInstHandle,
				/// pas d'allocation supplementaire (pattern Hazel).
				NkMatInstHandle Load(const NkString &logicalPath);

				/// @brief Load par ID asset (plus rapide, evite la lookup par path).
				NkMatInstHandle LoadById(const NkAssetId &id);

				/// @brief Force le rechargement depuis disque (utilise par hot-reload).
				/// Si l'asset etait deja loade, son NkMaterialInstance existant
				/// est patche sur place : le NkMatInstHandle reste valide.
				bool Reload(const NkAssetId &id);

				// ── Hot-reload ────────────────────────────────────────────────
				/// @brief Active NkFileWatcher sur le dossier scanne (events natifs
				/// ReadDirectoryChangesW / inotify). No-op si IsValid()==false.
				void EnableHotReload(bool enable);

				/// @brief Polling fallback (a appeler chaque frame depuis le renderer
				/// si on prefere mtime polling au NkFileWatcher native events).
				/// Throttle interne 1Hz.
				void PollHotReload(float32 deltaTime);

				// ── Save ──────────────────────────────────────────────────────
				/// @brief Sauvegarde un NkMaterialAsset dans un .nkasset (pour tooling
				/// ou editor). Genere automatiquement un NkAssetId si manquant.
				/// outPath : chemin disque complet du .nkasset.
				bool Save(const NkMaterialAsset &asset, const NkString &outPath, NkAssetId *outGeneratedId = nullptr);

				// ── Introspection ─────────────────────────────────────────────
				/// @brief Le nombre de matériaux chargés.
				/// @return Le compte.
				uint32 CountLoaded() const noexcept {
					return (uint32)mLoaded.Size();
				}

				/// @brief La description d'un matériau chargé.
				/// @param id Identifiant.
				/// @return La description, ou nul.
				const NkMaterialAsset *GetAsset(const NkAssetId &id) const;

			private:
				struct LoadedEntry {
						NkAssetId assetId;
						NkString diskPath;
						NkMaterialAsset asset;		// donnees serialisees
						NkMatInstHandle instHandle; // instance NkMaterialSystem
						uint64 mtime = 0;			// derniere mtime pour polling
						uint32 refCount = 0;		// futur ref-counting actif
				};

				NkIDevice *mDevice = nullptr;
				NkMaterialSystem *mMatSys = nullptr;
				NkTextureLibrary *mTexLib = nullptr;

				NkHashMap<uint64, LoadedEntry> mLoaded; // key = NkAssetId.lo XOR hi
				NkString mScanRoot;
				NkFileWatcher *mWatcher = nullptr;
				NkFileWatcherCallback *mWatcherCb = nullptr;
				float32 mPollAccum = 0.f;

				// Helpers
				uint64 KeyOf(const NkAssetId &id) const noexcept {
					return id.lo ^ id.hi;
				}

				NkMatInstHandle CreateOrUpdateInstance(LoadedEntry &entry, bool isReload);
				bool ReadAssetFromDisk(const NkString &diskPath, NkMaterialAsset &out, NkAssetMetadata &outMeta);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKMATERIALLIBRARY_H__
