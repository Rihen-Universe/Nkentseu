// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: File browser widget v3 — liste/grille, icônes SVG, unicode,
 *                 actions toolbar complètes, explorateur de contenu d'éditeur.
 * Change this file when: provider contract, view modes, or asset types evolve.
 */

/**
 * @file    NkUIFileBrowser.h
 * @brief   Navigateur de fichiers (NkUIFileBrowser) et explorateur de contenu d'éditeur (NkUIContentBrowser) en mode
 *          immédiat ; le disque n'est lu qu'au travers d'un NkUIFSProvider (NkUIFSProvider::NativeProvider pour le
 *          disque local, ou un fournisseur de l'application).
 * @author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @ingroup NKUI
 */

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUILayout.h"

namespace nkentseu {
	namespace nkui {

		// =====================================================================
		//  Enums
		// =====================================================================

		/** @brief La nature d'une entrée du système de fichiers : inconnue, fichier, dossier ou lien symbolique. */
		enum class NkUIFileType : uint8 {
			NK_FT_UNKNOWN = 0,
			NK_FT_FILE,
			NK_FT_DIRECTORY,
			NK_FT_SYMLINK,
		};

		/**
		 * @brief Le rôle du navigateur : ouvrir un fichier, enregistrer, choisir un dossier, ou sélectionner plusieurs
		 *        fichiers.
		 */
		enum class NkUIFBMode : uint8 {
			NK_FBM_OPEN = 0,
			NK_FBM_SAVE,
			NK_FBM_SELECT_DIR,
			NK_FBM_MULTI,
		};

		/** @brief La présentation des entrées : liste détaillée, petites icônes, grandes icônes, ou tuiles. */
		enum class NkUIFBViewMode : uint8 {
			NK_FBVM_LIST = 0,	 ///< liste détaillée (colonnes)
			NK_FBVM_ICONS_SMALL, ///< petites icônes + nom
			NK_FBVM_ICONS_LARGE, ///< grandes icônes + miniature
			NK_FBVM_TILES,		 ///< tuiles (icône + info)
		};

		/** @brief La colonne de tri : nom, taille, date ou type (les dossiers restent en tête). */
		enum class NkUIFBSortCol : uint8 {
			NK_FBS_NAME = 0,
			NK_FBS_SIZE,
			NK_FBS_DATE,
			NK_FBS_TYPE,
		};

		// =====================================================================
		//  Entrée fichier
		// =====================================================================

		/**
		 * @brief Une entrée du système de fichiers : nom (255 caractères), chemin complet (511), nature, taille en
		 *        octets, date de modification, cachée, en lecture seule.
		 */
		struct NKUI_API NkUIFileEntry {
				char name[256] = {};
				char path[512] = {};
				NkUIFileType type = NkUIFileType::NK_FT_UNKNOWN;
				uint64 size = 0;
				uint64 modifiedTime = 0;
				bool isHidden = false;
				bool isReadOnly = false;
		};

		// =====================================================================
		//  Provider callbacks (ABI stable)
		// =====================================================================

		/**
		 * @brief Liste un dossier : (chemin, tableau à remplir, taille du tableau, userData) ; rend le nombre d'entrées
		 *        écrites.
		 */
		using NkUIFSListFn = int32 (*)(const char *, NkUIFileEntry *, int32, void *);
		/**
		 * @brief Lit un fichier : (chemin, tampon, taille du tampon, userData) ; rend le nombre d'octets lus, ou un
		 *        nombre négatif en cas d'échec.
		 */
		using NkUIFSReadFn = int64 (*)(const char *, void *, uint64, void *);
		/** @brief Écrit un fichier : (chemin, données, taille, userData) ; rend vrai en cas de succès. */
		using NkUIFSWriteFn = bool (*)(const char *, const void *, uint64, void *);
		/** @brief Crée un dossier : (chemin, userData) ; rend vrai en cas de succès. */
		using NkUIFSMkdirFn = bool (*)(const char *, void *);
		/** @brief Déplace ou renomme : (ancien chemin, nouveau chemin, userData) ; rend vrai en cas de succès. */
		using NkUIFSMoveFn = bool (*)(const char *, const char *, void *);
		/** @brief Supprime un fichier ou un dossier : (chemin, userData) ; rend vrai en cas de succès. */
		using NkUIFSDeleteFn = bool (*)(const char *, void *);
		/**
		 * @brief Lit les informations d'une entrée : (chemin, entrée à remplir, userData) ; rend vrai si elle existe.
		 */
		using NkUIFSStatFn = bool (*)(const char *, NkUIFileEntry *, void *);

		/**
		 * @brief L'accès au système de fichiers du navigateur, par fonctions : les navigateurs ne lisent le disque
		 *        qu'au travers d'elles (NativeProvider en donne pour le disque local). Un membre nul désactive
		 *        l'action correspondante.
		 */
		struct NKUI_API NkUIFSProvider {
				NkUIFSListFn list = nullptr;
				NkUIFSReadFn read = nullptr;
				NkUIFSWriteFn write = nullptr;
				NkUIFSMkdirFn mkdir_ = nullptr;
				NkUIFSMoveFn move = nullptr;
				NkUIFSDeleteFn delete_ = nullptr;
				NkUIFSStatFn stat = nullptr;
				void *userData = nullptr;

				/**
				 * @brief Le fournisseur du système de fichiers natif (Windows ou POSIX), avec ses sept fonctions.
				 * @return Un fournisseur prêt à l'emploi, sans userData.
				 */
				static NkUIFSProvider NativeProvider() noexcept;
				/**
				 * @brief Un fournisseur vide.
				 * @return Un fournisseur dont toutes les fonctions sont nulles : rien n'est listé ni modifié (pour les
				 *         bancs et les tests).
				 */
				static NkUIFSProvider Null() noexcept;
		};

		// =====================================================================
		//  Événements
		// =====================================================================

		/**
		 * @brief L'événement rendu par NkUIFileBrowser::Draw : fichier ou fichiers choisis, enregistrement confirmé,
		 *        dossier choisi ou changé, renommage, suppression demandée ou définitive, création de dossier ou de
		 *        fichier, dépôt glissé, annulation.
		 */
		enum class NkUIFileBrowserEvent : uint8 {
			NK_FB_NONE = 0,
			NK_FB_FILE_SELECTED,
			NK_FB_FILES_SELECTED,
			NK_FB_SAVE_CONFIRMED,
			NK_FB_DIR_SELECTED,
			NK_FB_DIR_CHANGED,
			NK_FB_RENAME_COMMITTED,
			NK_FB_DELETE_REQUESTED,
			NK_FB_DELETE_PERMANENT, ///< suppression définitive (sans corbeille)
			NK_FB_CREATE_DIR,
			NK_FB_CREATE_FILE,
			NK_FB_DND_DROP,
			NK_FB_CANCELLED,
		};

		/**
		 * @brief Ce que rend NkUIFileBrowser::Draw : l'événement, le chemin concerné, la cible (renommage, dépôt) et la
		 *        liste des chemins pour une sélection multiple (MAX_SELECTED, 64, au plus).
		 */
		struct NKUI_API NkUIFileBrowserResult {
				NkUIFileBrowserEvent event = NkUIFileBrowserEvent::NK_FB_NONE;
				char path[512] = {};
				char target[512] = {};
				/** @brief Nombre maximal de chemins d'une sélection multiple. */
				static constexpr int32 MAX_SELECTED = 64;
				char paths[MAX_SELECTED][512] = {};
				int32 numPaths = 0;
		};

		// =====================================================================
		//  Bookmark
		// =====================================================================

		/**
		 * @brief Un favori du panneau de gauche : libellé (63 caractères), chemin (511), et icône spéciale pour les
		 *        dossiers du système.
		 */
		struct NKUI_API NkUIFBBookmark {
				char label[64] = {};
				char path[512] = {};
				bool isSpecial = false; ///< icône spéciale (Home, Bureau…)
		};

		// =====================================================================
		//  Configuration
		// =====================================================================

		/**
		 * @brief Les réglages du navigateur : rôle, présentation, colonnes montrées, actions permises, filtre
		 *        d'extensions (« .png;.jpg »), dossier racine, tailles en pixels, favoris (MAX_BOOKMARKS, 20, au plus)
		 *        et nom proposé à l'enregistrement.
		 */
		struct NKUI_API NkUIFileBrowserConfig {
				NkUIFBMode mode = NkUIFBMode::NK_FBM_OPEN;
				NkUIFBViewMode viewMode = NkUIFBViewMode::NK_FBVM_LIST;
				bool showHidden = false;
				bool showFileSize = true;
				bool showModifiedDate = true;
				bool showTypeCol = false;
				bool allowRename = true;
				bool allowDelete = true;
				bool allowPermanentDelete = true;
				bool allowCreateDir = true;
				bool allowCreateFile = true;
				bool allowDnD = true;
				bool showBookmarks = true;
				bool showConfirmButtons = true;
				bool showViewToggle = true; ///< boutons liste/grille
				char filterExt[128] = {};
				char filterLabel[64] = {};
				char rootPath[512] = "/";

				// Dimensions
				float32 bookmarkPanelW = 150.f;
				float32 rowHeight = 26.f;
				float32 toolbarHeight = 34.f;
				float32 breadcrumbHeight = 26.f;
				float32 statusBarHeight = 26.f;
				float32 iconGridSize = 80.f;  ///< taille des icônes en mode grille large
				float32 iconSmallSize = 48.f; ///< mode grille petite

				/** @brief Nombre maximal de favoris. */
				static constexpr int32 MAX_BOOKMARKS = 20;
				NkUIFBBookmark bookmarks[MAX_BOOKMARKS] = {};
				int32 numBookmarks = 0;

				char saveFilename[256] = {};
		};

		// =====================================================================
		//  État runtime
		// =====================================================================

		/**
		 * @brief L'état d'un navigateur d'une image à l'autre : dossier courant, entrées (MAX_ENTRIES, 2048, au plus),
		 *        sélection, historique, renommage, recherche, tri, défilement, glisser-déposer, confirmations et
		 *        créations en cours. Il appartient à l'appelant ; il pèse environ 1,7 Mo : ne pas le poser sur la pile.
		 */
		struct NKUI_API NkUIFileBrowserState {
				/** @brief Nombre maximal d'entrées d'un dossier. */
				static constexpr int32 MAX_ENTRIES = 2048;
				/** @brief Nombre maximal d'entrées choisies. */
				static constexpr int32 MAX_SELECTED = 64;
				/** @brief Nombre de dossiers gardés dans l'historique (précédent, suivant). */
				static constexpr int32 MAX_HIST_DEPTH = 64;

				char currentPath[512] = {};
				NkUIFileEntry entries[MAX_ENTRIES] = {};
				int32 numEntries = 0;
				bool needsRefresh = true;

				int32 selected[MAX_SELECTED] = {};
				int32 numSelected = 0;
				int32 hoveredIdx = -1;
				int32 lastClickedIdx = -1;

				char history[MAX_HIST_DEPTH][512] = {};
				int32 historyDepth = 0;
				int32 historyPos = 0;

				bool renaming = false;
				int32 renamingIdx = -1;
				char renameBuffer[256] = {};

				char saveFilenameBuffer[256] = {};
				char searchBuffer[128] = {};
				bool searchFocused = false;

				NkUIFBSortCol sortCol = NkUIFBSortCol::NK_FBS_NAME;
				bool sortAscending = true;

				float32 scrollY = 0.f;
				float32 scrollX = 0.f;
				float32 contentH = 0.f;
				float32 contentW = 0.f;

				bool dndActive = false;
				int32 dndSourceIdx = -1;
				NkVec2 dndStartPos = {};

				bool confirmDeletePending = false;
				bool confirmPermanentDelete = false;
				char confirmDeletePath[512] = {};

				bool creatingDir = false;
				char newDirBuffer[256] = {};
				bool creatingFile = false;
				char newFileBuffer[256] = {};

				// Layout adaptatif
				float32 colNameW = 0.f;
				float32 colSizeW = 70.f;
				float32 colDateW = 118.f;
				float32 colTypeW = 55.f;

				// Mode icônes : scroll propre
				float32 gridScrollY = 0.f;
		};

		// =====================================================================
		//  NkUIFileBrowser
		// =====================================================================

		/**
		 * @brief Le navigateur de fichiers en mode immédiat : favoris, fil d'Ariane, liste ou grille, tri, recherche,
		 *        renommage, suppression, création, glisser-déposer. Fonctions statiques ; l'état vit dans
		 *        NkUIFileBrowserState.
		 */
		struct NKUI_API NkUIFileBrowser {
				/**
				 * @brief Dessine le navigateur, recharge le dossier si besoin, et gère les actions de l'image.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police.
				 * @param id Identifiant du widget (stable d'une image à l'autre).
				 * @param rect Le rectangle occupé, en pixels.
				 * @param config Les réglages (la présentation et le tri peuvent y changer).
				 * @param state L'état, mis à jour.
				 * @param provider L'accès au système de fichiers.
				 * @return L'événement de l'image, ou NK_FB_NONE.
				 */
				static NkUIFileBrowserResult Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
												  NkRect rect, NkUIFileBrowserConfig &config,
												  NkUIFileBrowserState &state, const NkUIFSProvider &provider) noexcept;

				/**
				 * @brief Va dans un dossier : l'ancien entre dans l'historique, la sélection, le défilement, la
				 *        recherche et les saisies en cours sont remis à zéro, et le rechargement est demandé.
				 * @param state L'état du navigateur.
				 * @param path Le dossier ; vide ou nullptr, l'appel est ignoré. Il est copié (511 caractères au plus).
				 */
				static void Navigate(NkUIFileBrowserState &state, const char *path) noexcept;
				/**
				 * @brief Relit le dossier courant par provider.list, puis trie les entrées ; sous Windows, un chemin
				 *        vide ou « Computer » liste les lecteurs.
				 * @param state L'état du navigateur.
				 * @param provider L'accès au système de fichiers ; sans list, la liste devient vide.
				 * @param config Les réglages (non utilisés).
				 */
				static void Refresh(NkUIFileBrowserState &state, const NkUIFSProvider &provider,
									const NkUIFileBrowserConfig &config) noexcept;
				/**
				 * @brief Le chemin de la première entrée sélectionnée.
				 * @param s L'état du navigateur.
				 * @return Un chemin qui appartient à l'état, ou "" si rien n'est sélectionné.
				 */
				static const char *GetSelectedPath(const NkUIFileBrowserState &s) noexcept;
				/**
				 * @brief Dit si une entrée passe le filtre d'extensions.
				 * @param e L'entrée.
				 * @param filter Les extensions acceptées, séparées par « ; » (par exemple « .png;.jpg ») ; vide ou
				 *               nullptr accepte tout.
				 * @return Vrai pour un dossier, sans filtre, ou si l'extension de e.name est dans le filtre ; faux sans
				 *         extension.
				 */
				static bool MatchesFilter(const NkUIFileEntry &e, const char *filter) noexcept;
				/**
				 * @brief Ajoute un favori à la fin ; ignoré si les MAX_BOOKMARKS favoris sont pris.
				 * @param cfg Les réglages qui reçoivent le favori.
				 * @param label Libellé affiché, copié (63 caractères au plus).
				 * @param path Chemin du dossier, copié (511 caractères au plus).
				 * @param special Vrai pour l'icône des dossiers du système.
				 */
				static void AddBookmark(NkUIFileBrowserConfig &cfg, const char *label, const char *path,
										bool special = false) noexcept;
				/**
				 * @brief Retire un favori ; les suivants remontent.
				 * @param cfg Les réglages.
				 * @param idx Indice du favori ; hors bornes, l'appel est ignoré.
				 */
				static void RemoveBookmark(NkUIFileBrowserConfig &cfg, int32 idx) noexcept;
				/**
				 * @brief Ajoute les favoris du système : sous Windows Bureau, Documents, Images, Téléchargements et
				 *        Ordinateur ; ailleurs Accueil, Bureau, Documents, Images, Téléchargements et la racine « / ».
				 * @param cfg Les réglages qui reçoivent les favoris.
				 */
				static void AddDefaultBookmarks(NkUIFileBrowserConfig &cfg) noexcept;

			private:
				struct Layout {
						NkRect toolbar, breadcrumb, bookmarkPanel;
						NkRect fileList, header, statusBar, saveRow;
						bool hasBookmarks, hasSave;
				};

				static Layout ComputeLayout(NkRect r, const NkUIFileBrowserConfig &cfg) noexcept;
				static void DrawBackground(NkUIDrawList &dl, NkRect r, const NkUIContext &ctx) noexcept;
				static void DrawToolbar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const Layout &ly,
										NkUIFileBrowserConfig &cfg, NkUIFileBrowserState &state,
										const NkUIFSProvider &prov) noexcept;
				static void DrawBreadcrumb(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const Layout &ly,
										   NkUIFileBrowserState &state) noexcept;
				static void DrawBookmarkPanel(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const Layout &ly,
											  const NkUIFileBrowserConfig &cfg, NkUIFileBrowserState &state) noexcept;
				static void DrawColumnHeaders(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const Layout &ly,
											  const NkUIFileBrowserConfig &cfg, NkUIFileBrowserState &state) noexcept;

				// Modes d'affichage
				static NkUIFileBrowserResult DrawListView(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
														  const Layout &ly, NkUIFileBrowserConfig &cfg,
														  NkUIFileBrowserState &state,
														  const NkUIFSProvider &prov) noexcept;
				static NkUIFileBrowserResult DrawGridView(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
														  const Layout &ly, NkUIFileBrowserConfig &cfg,
														  NkUIFileBrowserState &state,
														  const NkUIFSProvider &prov) noexcept;
				static NkUIFileBrowserResult DrawEntryRow(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
														  NkRect row, int32 idx, bool selected, bool hovered,
														  const NkUIFileBrowserConfig &cfg, NkUIFileBrowserState &state,
														  const NkUIFSProvider &prov) noexcept;
				static NkUIFileBrowserResult DrawGridCell(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
														  NkRect cell, int32 idx, bool selected, bool hovered,
														  float32 iconSize, NkUIFileBrowserState &state,
														  const NkUIFSProvider &prov) noexcept;
				static void DrawStatusBar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const Layout &ly,
										  const NkUIFileBrowserConfig &cfg, const NkUIFileBrowserState &state) noexcept;
				static NkUIFileBrowserResult DrawSaveRow(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
														 const Layout &ly, NkUIFileBrowserConfig &cfg,
														 NkUIFileBrowserState &state) noexcept;
				static NkUIFileBrowserResult DrawConfirmButtons(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
																const Layout &ly, const NkUIFileBrowserConfig &cfg,
																NkUIFileBrowserState &state) noexcept;
				static void DrawDeleteOverlay(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect rect,
											  NkUIFileBrowserState &state, NkUIFileBrowserResult &result) noexcept;
				static void DrawDndGhost(NkUIDrawList &dl, NkUIFont &font, const NkUIContext &ctx,
										 const NkUIFileBrowserState &state) noexcept;
				static void DrawCreateInlineFields(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect area,
												   NkUIFileBrowserState &state, const NkUIFSProvider &prov,
												   NkUIFileBrowserResult &result) noexcept;

				// Icônes dessinées en primitives (pas de texture)
				static void DrawIconFolder(NkUIDrawList &dl, NkRect r, NkColor col, bool open = false) noexcept;
				static void DrawIconFile(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconSymlink(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconTrash(NkUIDrawList &dl, NkRect r, NkColor col, bool full = false) noexcept;
				static void DrawIconNewFolder(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconNewFile(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconRefresh(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconList(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconGrid(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawIconSearch(NkUIDrawList &dl, NkRect r, NkColor col) noexcept;
				static void DrawEntryIcon(NkUIDrawList &dl, NkRect r, const NkUIFileEntry &e,
										  float32 scale = 1.f) noexcept;

				// Miniatures (couleur par type d'extension)
				static void DrawFileThumbnail(NkUIDrawList &dl, NkRect r, const NkUIFileEntry &e) noexcept;

				static NkColor IconColorForEntry(const NkUIFileEntry &e) noexcept;
				static NkColor ExtensionAccentColor(const char *ext) noexcept;

				static void PushHistory(NkUIFileBrowserState &s, const char *p) noexcept;
				static void FormatSize(uint64 b, char *out, int32 sz) noexcept;
				static void FormatDate(uint64 ts, char *out, int32 sz) noexcept;
				static bool ExtMatchesFilter(const char *ext, const char *f) noexcept;
				static void SortEntries(NkUIFileBrowserState &s, NkUIFBSortCol col, bool asc) noexcept;

				// Gestion de l'interaction sélection unifiée
				static void HandleSelectionClick(NkUIFileBrowserConfig &cfg, NkUIFileBrowserState &state, int32 idx,
												 bool ctrl, bool shift) noexcept;
				static void HandleEntryActivate(NkUIFileBrowserState &state, int32 idx,
												NkUIFileBrowserResult &result) noexcept;

				friend struct NkUIContentBrowser;
		};

		// =====================================================================
		//  Explorateur de contenu (vignettes, à la manière d'un éditeur de jeu)
		// =====================================================================

		/**
		 * @brief La nature d'une ressource d'un projet, déduite de son extension : texture, maillage, son, matériau ou
		 *        nuanceur, scène, script, police, animation, préfabriqué, dossier, ou inconnue.
		 */
		enum class NkUIAssetType : uint8 {
			NK_ASSET_UNKNOWN = 0,
			NK_ASSET_TEXTURE,
			NK_ASSET_MESH,
			NK_ASSET_AUDIO,
			NK_ASSET_MATERIAL,
			NK_ASSET_SCENE,
			NK_ASSET_SCRIPT,
			NK_ASSET_FONT,
			NK_ASSET_ANIMATION,
			NK_ASSET_PREFAB,
			NK_ASSET_FOLDER,
		};

		/**
		 * @brief Une ressource montrée par l'explorateur de contenu : nom, chemin, nature, taille, texture de miniature
		 *        (0 = aucune), dossier ou non, modifications non enregistrées.
		 */
		struct NKUI_API NkUIAssetEntry {
				char name[128] = {};
				char path[512] = {};
				NkUIAssetType type = NkUIAssetType::NK_ASSET_UNKNOWN;
				uint64 size = 0;
				uint32 thumbnailTexId = 0; ///< handle GPU, 0 = pas de miniature
				bool isFolder = false;
				bool hasUnsavedChanges = false;
		};

		/**
		 * @brief Les réglages de l'explorateur de contenu : taille des tuiles (bornes comprises), largeur de l'arbre,
		 *        informations montrées, glisser permis, dossier racine, masque des natures montrées.
		 */
		struct NKUI_API NkUIContentBrowserConfig {
				float32 thumbnailSize = 96.f; ///< taille des tuiles
				float32 minThumbnailSize = 48.f;
				float32 maxThumbnailSize = 192.f;
				float32 treeWidth = 200.f; ///< panneau arbre gauche
				bool showAssetType = true;
				bool showAssetSize = false;
				bool showTree = true;
				bool allowDrag = true;
				char rootPath[512] = "/";
				uint8 filterMask = 0xFF; ///< bits = NkUIAssetType
		};

		/**
		 * @brief L'état d'un explorateur de contenu d'une image à l'autre : dossier courant, ressources (MAX_ASSETS,
		 *        2048, au plus), sélection, recherche, taille des tuiles, défilement, arbre des dossiers,
		 *        glisser-déposer. Il appartient à l'appelant.
		 */
		struct NKUI_API NkUIContentBrowserState {
				/** @brief Nombre maximal de ressources d'un dossier. */
				static constexpr int32 MAX_ASSETS = 2048;
				/** @brief Nombre maximal de ressources choisies. */
				static constexpr int32 MAX_SEL = 64;
				/** @brief Nombre maximal de nœuds de l'arbre des dossiers. */
				static constexpr int32 MAX_TREE_NODES = 256;

				char currentPath[512] = {};
				NkUIAssetEntry assets[MAX_ASSETS] = {};
				int32 numAssets = 0;
				int32 selected[MAX_SEL] = {};
				int32 numSelected = 0;
				int32 hoveredIdx = -1;
				char searchBuffer[128] = {};
				bool searchFocused = false;
				bool needsRefresh = true;
				float32 thumbnailSizeCurrent = 96.f;
				float32 scrollY = 0.f;

				// Arbre de dossiers (panel gauche)
				/**
				 * @brief Un nœud de l'arbre des dossiers : nom, chemin, indice du parent (-1 pour une racine), ouvert,
				 *        a des enfants.
				 */
				struct TreeNode {
						char name[128] = {};
						char path[512] = {};
						int32 parent = -1;
						bool expanded = false;
						bool hasChildren = false;
				};

				TreeNode treeNodes[MAX_TREE_NODES] = {};
				int32 numTreeNodes = 0;
				int32 selectedTreeNode = -1;
				float32 treeScrollY = 0.f;

				bool dndActive = false;
				int32 dndSourceIdx = -1;
		};

		/**
		 * @brief L'événement rendu par NkUIContentBrowser::Draw : ressource ou ressources choisies, double clic,
		 *        glisser, dossier changé, renommage, suppression.
		 */
		enum class NkUIContentBrowserEvent : uint8 {
			NK_CB_NONE = 0,
			NK_CB_ASSET_SELECTED,
			NK_CB_ASSETS_SELECTED,
			NK_CB_ASSET_DOUBLE_CLICKED,
			NK_CB_ASSET_DRAGGED,
			NK_CB_FOLDER_CHANGED,
			NK_CB_ASSET_RENAMED,
			NK_CB_ASSET_DELETED,
		};

		/**
		 * @brief Ce que rend NkUIContentBrowser::Draw : l'événement, le chemin concerné, la cible et la liste des
		 *        chemins d'une sélection multiple (MAX_PATHS, 64, au plus).
		 */
		struct NKUI_API NkUIContentBrowserResult {
				NkUIContentBrowserEvent event = NkUIContentBrowserEvent::NK_CB_NONE;
				char path[512] = {};
				char target[512] = {};
				/** @brief Nombre maximal de chemins rendus pour une sélection multiple. */
				static constexpr int32 MAX_PATHS = 64;
				char paths[MAX_PATHS][512] = {};
				int32 numPaths = 0;
		};

		/**
		 * @brief L'explorateur de contenu d'éditeur en mode immédiat : arbre des dossiers, tuiles des ressources et
		 *        barre d'outils.
		 */
		struct NKUI_API NkUIContentBrowser {
				/**
				 * @brief Dessine l'explorateur de contenu complet (barre d'outils, arbre des dossiers si showTree,
				 *        grille des éléments) et traite ses clics.
				 * @param ctx Le contexte de l'image.
				 * @param dl La liste de dessin.
				 * @param font La police.
				 * @param id Identifiant du widget (stable d'une image à l'autre).
				 * @param rect Le rectangle occupé, en pixels.
				 * @param config Les réglages.
				 * @param state L'état, mis à jour (le dossier est rechargé si needsRefresh).
				 * @param provider L'accès au système de fichiers.
				 * @return L'événement de l'image, ou NK_CB_NONE.
				 */
				static NkUIContentBrowserResult Draw(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkUIID id,
													 NkRect rect, NkUIContentBrowserConfig &config,
													 NkUIContentBrowserState &state,
													 const NkUIFSProvider &provider) noexcept;

				/**
				 * @brief Charge les ressources d'un dossier par le fournisseur du système de fichiers.
				 * @param state L'état qui reçoit les ressources (sélection et défilement remis à zéro).
				 * @param path Le dossier à lire, copié (511 caractères au plus) ; vide ou nullptr, l'appel est ignoré.
				 * @param provider L'accès au système de fichiers ; sans list, l'appel est ignoré.
				 * @note Elle pose sur la PILE un tableau de MAX_ASSETS NkUIFileEntry (environ 1,6 Mo) : avec une pile de
				 *       1 Mo (le défaut de Windows), l'appel déborde. À appeler depuis un fil à grande pile.
				 */
				static void LoadFolder(NkUIContentBrowserState &state, const char *path,
									   const NkUIFSProvider &provider) noexcept;

				/**
				 * @brief Déduit la nature d'une ressource de l'extension de son fichier.
				 * @param filename Le nom du fichier.
				 * @return La nature d'après l'extension, sans tenir compte de la casse (png, jpg... texture ; obj,
				 *         gltf... maillage ; wav, ogg... son, etc.), ou NK_ASSET_UNKNOWN.
				 */
				static NkUIAssetType GuessAssetType(const char *filename) noexcept;

				/**
				 * @brief Rend le nom lisible d'une nature de ressource.
				 * @param t La nature.
				 * @return Un libellé anglais constant (« Texture », « Mesh », « Folder »...), à ne pas libérer.
				 */
				static const char *AssetTypeLabel(NkUIAssetType t) noexcept;

			private:
				static void DrawTree(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect rect,
									 NkUIContentBrowserConfig &cfg, NkUIContentBrowserState &state,
									 const NkUIFSProvider &prov, NkUIContentBrowserResult &result) noexcept;

				static NkUIContentBrowserResult DrawAssetGrid(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font,
															  NkUIID id, NkRect rect, NkUIContentBrowserConfig &cfg,
															  NkUIContentBrowserState &state) noexcept;

				static void DrawAssetTile(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect cell, int32 idx,
										  bool selected, bool hovered, float32 thumbSize,
										  NkUIContentBrowserState &state, NkUIContentBrowserResult &result) noexcept;

				static void DrawToolbar(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, NkRect rect,
										NkUIContentBrowserConfig &cfg, NkUIContentBrowserState &state,
										const NkUIFSProvider &prov) noexcept;

				static void DrawAssetTypeIcon(NkUIDrawList &dl, NkRect r, NkUIAssetType t, bool large = false) noexcept;
				static NkColor AssetTypeColor(NkUIAssetType t) noexcept;

				static void BuildTree(NkUIContentBrowserState &state, const char *rootPath,
									  const NkUIFSProvider &prov) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu