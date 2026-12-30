// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFile.cpp
// =============================================================================
// Description :
//   Implémentation de la classe NkFile.
//
// Caractéristiques :
//  - Utilise l'API C standard de fichier (fopen/fread/fwrite/fseek)
//  - Gestion RAII : fermeture automatique dans le destructeur
//  - Support multiplateforme via détection NKPlatform
//  - Aucune dépendance STL dans l'implémentation
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

// -------------------------------------------------------------------------
// SECTION 1 : INCLUSIONS (ordre strict requis)
// -------------------------------------------------------------------------
// 1. Precompiled header en premier (obligatoire pour la compilation MSVC/Clang)
// 2. Header correspondant au fichier .cpp
// 3. Headers du projet NKEntseu
// 4. Headers système conditionnels selon la plateforme

#include "pch.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h" // MoveToTrash : impl partagee (fichiers + dossiers)

// En-têtes C standard pour les opérations fichier
#include <cstdio>
#include <cstring>

// En-têtes plateforme pour les opérations système (stat, GetFileAttributes, etc.)
#ifdef _WIN32
#include <windows.h>
#include <io.h>						// (25/12/2026) _commit, _fileno : NkFile::Sync
#include "NKFileSystem/NkFsLarge.h" // (22/10) NkFsMutationAnsi : la contre-epreuve commune
#else
#include <sys/stat.h>
#include <unistd.h> // (25/12/2026) fsync : NkFile::Sync
#endif

// En-têtes Android NDK pour AAssetManager (fallback assets/ dans l'APK)
#include "NKPlatform/NkPlatformDetect.h"
#if defined(NKENTSEU_PLATFORM_ANDROID)
#include <android/asset_manager.h>
#endif

// En-têtes NDK OpenHarmony pour le rawfile manager (fallback resources/rawfile/
// du HAP — même motif que l'AAssetManager Android). Lib : librawfile.z.so.
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
#include <rawfile/raw_file_manager.h>
#include <rawfile/raw_file.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Implémentation des méthodes de NkFile dans le namespace nkentseu.

namespace nkentseu {

	// =============================================================================
	//  Etat global — AAssetManager Android
	// =============================================================================
	// Pointeur global vers l'AAssetManager fourni par la NativeActivity au
	// demarrage. Permet a NkFile::Open() de tomber en fallback sur les assets
	// de l'APK quand fopen echoue (cas typique : path relatif a Resources/).

#if defined(NKENTSEU_PLATFORM_ANDROID)
	static AAssetManager *sAndroidAssetMgr = nullptr;
#else
	static void *sAndroidAssetMgr = nullptr; ///< unused hors Android
#endif
	static char sAndroidAssetSubFolder[64] = {0}; ///< ex: "Pong"
	static size_t sAndroidAssetSubFolderLen = 0;

	void NkFile::SetAndroidAssetManager(void *manager) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
		sAndroidAssetMgr = static_cast<AAssetManager *>(manager);
#else
		(void)manager; // no-op
#endif
	}

	void *NkFile::GetAndroidAssetManager() {
		return static_cast<void *>(sAndroidAssetMgr);
	}

	void NkFile::SetAndroidAssetSubFolder(const char *name) {
		if (!name || !name[0]) {
			sAndroidAssetSubFolder[0] = '\0';
			sAndroidAssetSubFolderLen = 0;
			return;
		}
		const size_t n = std::strlen(name);
		const size_t maxN = sizeof(sAndroidAssetSubFolder) - 1;
		const size_t copyN = (n < maxN) ? n : maxN;
		std::memcpy(sAndroidAssetSubFolder, name, copyN);
		sAndroidAssetSubFolder[copyN] = '\0';
		sAndroidAssetSubFolderLen = copyN;
	}

#if defined(NKENTSEU_PLATFORM_ANDROID)
	// -------------------------------------------------------------------------
	// Helper : tente d'ouvrir un asset depuis l'AAssetManager avec quelques
	// variantes du path (strip "Resources/" si present, puis brut). Retourne
	// un AAsset* (a fermer avec AAsset_close) ou nullptr.
	// -------------------------------------------------------------------------
	static AAsset *TryOpenAndroidAsset(const char *path) {
		if (!sAndroidAssetMgr || !path)
			return nullptr;
		// 1. Path tel quel (cas ou androidassets a ete configure pour
		// preserver l'arborescence complete).
		AAsset *asset = AAssetManager_open(sAndroidAssetMgr, path, AASSET_MODE_BUFFER);
		if (asset)
			return asset;

		const char *kPrefix = "Resources/";
		const size_t prefixLen = 10;
		const bool hasResPrefix = std::strncmp(path, kPrefix, prefixLen) == 0;

		// 2. Strip "Resources/<SubFolder>/" si SubFolder est configure.
		// Cas typique : androidassets(["../../Resources/Pong"]) -> les
		// fichiers vont dans assets/Textures/... ; le path C++
		// "Resources/Pong/Textures/logo.png" doit donc voir "Resources/Pong/"
		// strippes pour matcher "Textures/logo.png".
		if (hasResPrefix && sAndroidAssetSubFolderLen > 0) {
			const size_t subStart = prefixLen; // apres "Resources/"
			if (std::strncmp(path + subStart, sAndroidAssetSubFolder, sAndroidAssetSubFolderLen) == 0 &&
				path[subStart + sAndroidAssetSubFolderLen] == '/') {
				const size_t fullStrip = subStart + sAndroidAssetSubFolderLen + 1; // '/'
				asset = AAssetManager_open(sAndroidAssetMgr, path + fullStrip, AASSET_MODE_BUFFER);
				if (asset)
					return asset;
			}
		}

		// 3. Strip "Resources/" seul, en dernier recours (cas
		// androidassets(["../../Resources"]) qui bundle tout).
		if (hasResPrefix) {
			asset = AAssetManager_open(sAndroidAssetMgr, path + prefixLen, AASSET_MODE_BUFFER);
			if (asset)
				return asset;
		}
		return nullptr;
	}
#endif

	// =============================================================================
	//  Etat global — NativeResourceManager HarmonyOS (rawfile du HAP)
	// =============================================================================
	// Meme motif que l'AAssetManager Android : pointeur global non-owning pose
	// au demarrage (cote NAPI, cf. NkHarmonyOS.h), utilise comme repli quand
	// fopen/stat echouent sur un chemin "Resources/..." (les fichiers de
	// resources/rawfile/ du HAP ne sont pas visibles par la libc).

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
	static NativeResourceManager *sHarmonyResMgr = nullptr;
#else
	static void *sHarmonyResMgr = nullptr; ///< unused hors HarmonyOS
#endif

	void NkFile::SetHarmonyResourceManager(void *manager) {
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		sHarmonyResMgr = static_cast<NativeResourceManager *>(manager);
#else
		(void)manager; // no-op
#endif
	}

	void *NkFile::GetHarmonyResourceManager() {
		return static_cast<void *>(sHarmonyResMgr);
	}

#if defined(NKENTSEU_PLATFORM_HARMONYOS)
	// -------------------------------------------------------------------------
	// Helper : tente d'ouvrir un rawfile du HAP avec les memes variantes de
	// path que TryOpenAndroidAsset (brut, strip "Resources/<SubFolder>/",
	// strip "Resources/"). Retourne un RawFile64* (a fermer avec
	// OH_ResourceManager_CloseRawFile64) ou nullptr.
	// -------------------------------------------------------------------------
	static RawFile64 *TryOpenHarmonyRawFile(const char *path) {
		if (!sHarmonyResMgr || !path)
			return nullptr;
		// 1. Path tel quel.
		RawFile64 *raw = OH_ResourceManager_OpenRawFile64(sHarmonyResMgr, path);
		if (raw)
			return raw;

		const char *kPrefix = "Resources/";
		const size_t prefixLen = 10;
		const bool hasResPrefix = std::strncmp(path, kPrefix, prefixLen) == 0;

		// 2. Strip "Resources/<SubFolder>/" (le sous-dossier est partage avec
		// Android : SetAndroidAssetSubFolder — meme layout rawfile/ que assets/).
		if (hasResPrefix && sAndroidAssetSubFolderLen > 0) {
			const size_t subStart = prefixLen; // apres "Resources/"
			if (std::strncmp(path + subStart, sAndroidAssetSubFolder, sAndroidAssetSubFolderLen) == 0 &&
				path[subStart + sAndroidAssetSubFolderLen] == '/') {
				const size_t fullStrip = subStart + sAndroidAssetSubFolderLen + 1; // '/'
				raw = OH_ResourceManager_OpenRawFile64(sHarmonyResMgr, path + fullStrip);
				if (raw)
					return raw;
			}
		}

		// 3. Strip "Resources/" seul, en dernier recours.
		if (hasResPrefix) {
			raw = OH_ResourceManager_OpenRawFile64(sHarmonyResMgr, path + prefixLen);
			if (raw)
				return raw;
		}
		return nullptr;
	}
#endif

	// =============================================================================
	//  Méthodes privées
	// =============================================================================

	const char *NkFile::GetModeString() const {
		// Extraction des flags individuels depuis le mode combiné
		const bool read = NkHasFlag(mMode, NkFileMode::NK_FileMode_Read);
		const bool write = NkHasFlag(mMode, NkFileMode::NK_FileMode_Write);
		const bool append = NkHasFlag(mMode, NkFileMode::NK_FileMode_Append);
		const bool truncate = NkHasFlag(mMode, NkFileMode::NK_FileMode_Truncate);
		const bool binary = NkHasFlag(mMode, NkFileMode::NK_FileMode_Binary);

		// ---------------------------------------------------------------------
		// Validation stricte des combinaisons
		// ---------------------------------------------------------------------
		// Append et truncate sont mutuellement exclusifs : comportement contradictoire
		if (append && truncate) {
			return ""; // Combinaison invalide
		}

		// ---------------------------------------------------------------------
		// Cas principaux : mapping vers les modes fopen C standard
		// ---------------------------------------------------------------------

		// Lecture seule : "r" ou "rb"
		if (read && !write && !append) {
			return binary ? "rb" : "r";
		}

		// Écriture seule (truncate) : "w" ou "wb"
		if (write && !read && !append) {
			return binary ? "wb" : "w";
		}

		// Ajout seul : "a" ou "ab"
		if (append && !read && !write) {
			return binary ? "ab" : "a";
		}

		// Lecture + Écriture sans truncate : "r+" ou "rb+"
		if (read && write && !append && !truncate) {
			return binary ? "rb+" : "r+";
		}

		// Écriture + Lecture avec truncate : "w+" ou "wb+"
		if (read && write && truncate) {
			return binary ? "wb+" : "w+";
		}

		// Lecture + Ajout : "a+" ou "ab+"
		if (read && append) {
			return binary ? "ab+" : "a+";
		}

		// Combinaison non supportée : retour chaîne vide pour échec d'ouverture
		return "";
	}

	// =============================================================================
	//  Constructeurs / Destructeur
	// =============================================================================
	// Gestion du cycle de vie avec politique RAII : fermeture automatique.

	NkFile::NkFile() : mHandle(nullptr), mPath(), mMode(NkFileMode::NK_FileMode_Read), mIsOpen(false), mIsAsset(false) {
		// Constructeur par défaut : état initial "fermé"
	}

	NkFile::NkFile(const char *path, NkFileMode mode)
		: mHandle(nullptr), mPath(path ? path : ""), mMode(mode), mIsOpen(false), mIsAsset(false) {
		Open(path, mode);
	}

	NkFile::NkFile(const NkPath &path, NkFileMode mode)
		: mHandle(nullptr), mPath(path), mMode(mode), mIsOpen(false), mIsAsset(false) {
		Open(path, mode);
	}

	NkFile::~NkFile() {
		// Destructeur RAII : garantit la fermeture du fichier
		// Idempotent : Close() gère déjà le cas "déjà fermé"
		Close();
	}

	// =============================================================================
	//  Sémantique de mouvement
	// =============================================================================
	// Transfert de propriété du descripteur fichier sans duplication.

	NkFile::NkFile(NkFile &&other) noexcept
		: mHandle(other.mHandle), mPath(other.mPath), mMode(other.mMode), mIsOpen(other.mIsOpen),
		  mIsAsset(other.mIsAsset) {
		other.mHandle = nullptr;
		other.mIsOpen = false;
		other.mIsAsset = false;
	}

	NkFile &NkFile::operator=(NkFile &&other) noexcept {
		if (this != &other) {
			Close();
			mHandle = other.mHandle;
			mPath = other.mPath;
			mMode = other.mMode;
			mIsOpen = other.mIsOpen;
			mIsAsset = other.mIsAsset;
			other.mHandle = nullptr;
			other.mIsOpen = false;
			other.mIsAsset = false;
		}
		return *this;
	}

	// =============================================================================
	//  Ouverture / Fermeture
	// =============================================================================
	// Gestion du descripteur système avec conversion des modes.

#ifdef _WIN32
	// ── Chemins UTF-8 sur Windows ────────────────────────────────────────────
	//
	// CONTRAT : dans tout le moteur, un chemin `const char*` est en UTF-8.
	// C'est ce que produit NkDirectory (API large + conversion UTF-8 explicite).
	//
	// Or les API ANSI (`fopen`, `GetFileAttributesA`, `remove`, `rename`)
	// interpretent leurs octets dans la PAGE DE CODE LOCALE, pas en UTF-8. Un
	// nom accentue enumere par NkDirectory (« E accent aigu » = C3 89) etait
	// donc introuvable a l'ouverture : l'explorateur listait le fichier, et
	// l'ouvrir echouait. Symptome constate sur 4 fichiers d'un corpus de 95.
	//
	// On convertit donc en UTF-16 pour les API LARGES. La conversion est en
	// validation STRICTE (MB_ERR_INVALID_CHARS) : si les octets ne sont pas de
	// l'UTF-8 valide — cas d'un appelant qui passerait encore un chemin en page
	// de code locale —, elle echoue et l'appelant RETOMBE sur l'API ANSI
	// d'origine. Rien de ce qui fonctionnait ne cesse de fonctionner.
	//
	// A noter : un chemin purement ASCII est identique en UTF-8 et en ANSI, donc
	// l'immense majorite des chemins emprunte le chemin large sans rien changer.
	static bool NkPathToWide(const char *path, wchar_t *out, int cap) {
		if (!path || !*path || !out || cap <= 1)
			return false;
		// (22/10) La regle commune de NKFileSystem (NkFsLarge.h) : UTF-8 strict, sinon la page de code locale --
		// ce que l'API ANSI faisait de ces octets ; les replis ANSI ci-dessous n'ont donc plus de raison d'etre sous
		// Windows. Contre-epreuve : NK_FS_MUTATION=ansi (tout par la page de code locale).
		if (!NkFsMutationAnsi() && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, out, cap) > 0)
			return true;
		return MultiByteToWideChar(CP_ACP, 0, path, -1, out, cap) > 0;
	}

	// Taille confortable : NTFS accepte des chemins bien au-dela de MAX_PATH
	// (260) des lors qu'on utilise les API larges.
	static constexpr int kNkWidePathMax = 4096;
#endif

	bool NkFile::Open(const char *path, NkFileMode mode) {
		// Fermeture préalable : garantit qu'un seul fichier est ouvert à la fois
		Close();

		// Validation du paramètre path
		if (!path) {
			mPath = "";
			mMode = mode;
			return false;
		}

		// Mise à jour de l'état interne avant tentative d'ouverture
		mPath = path;
		mMode = mode;
		mIsAsset = false;

		// Conversion du mode NKEntseu vers mode fopen C
		const char *modeStr = GetModeString();
		if (!modeStr || !modeStr[0]) {
			return false;
		}

		// Ouverture via l'API C standard. Sur Windows on tente d'abord l'API
		// LARGE (chemin UTF-8 -> UTF-16), avec repli sur `fopen` : voir
		// NkPathToWide.
		FILE *file = nullptr;
#ifdef _WIN32
		{
			wchar_t wpath[kNkWidePathMax];
			wchar_t wmode[16];
			if (NkPathToWide(path, wpath, kNkWidePathMax) &&
				MultiByteToWideChar(CP_UTF8, 0, modeStr, -1, wmode, 16) > 0)
				file = _wfopen(wpath, wmode);
		}
#else
		if (!file)
			file = fopen(path, modeStr);
#endif
		if (file) {
			mHandle = file;
			mIsOpen = true;
			return true;
		}

#if defined(NKENTSEU_PLATFORM_ANDROID)
		// Fallback Android : si fopen echoue ET qu'on est en lecture seule
		// (les assets de l'APK sont read-only), tenter via AAssetManager.
		const bool isWriteMode = NkHasFlag(mode, NkFileMode::NK_FileMode_Write) ||
								 NkHasFlag(mode, NkFileMode::NK_FileMode_Append) ||
								 NkHasFlag(mode, NkFileMode::NK_FileMode_Truncate);
		if (!isWriteMode) {
			AAsset *asset = TryOpenAndroidAsset(path);
			if (asset) {
				mHandle = asset;
				mIsOpen = true;
				mIsAsset = true;
				return true;
			}
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		// Fallback HarmonyOS : si fopen echoue ET qu'on est en lecture seule
		// (les rawfiles du HAP sont read-only), tenter via le rawfile manager.
		const bool isWriteMode = NkHasFlag(mode, NkFileMode::NK_FileMode_Write) ||
								 NkHasFlag(mode, NkFileMode::NK_FileMode_Append) ||
								 NkHasFlag(mode, NkFileMode::NK_FileMode_Truncate);
		if (!isWriteMode) {
			RawFile64 *raw = TryOpenHarmonyRawFile(path);
			if (raw) {
				mHandle = raw;
				mIsOpen = true;
				mIsAsset = true; // mIsAsset = handle rawfile (lecture seule)
				return true;
			}
		}
#endif
		return false;
	}

	bool NkFile::Open(const NkPath &path, NkFileMode mode) {
		// Délégation à la version C-string pour éviter la duplication de code
		return Open(path.CStr(), mode);
	}

	// (25/12/2026) Close rend le résultat de fclose : c'est fclose qui vide le tampon d'écriture sur le disque, et
	// un échec à ce moment (disque plein, plage verrouillée par une autre poignée, erreur d'entrée-sortie) était
	// perdu. Ancienne signature : void NkFile::Close() ; les anciens appels « fclose(...) ; » sont gardés en
	// commentaire à côté de leur remplaçant. Banc : tests/test_failed_close.cpp.
	bool NkFile::Close() {
		bool ok = true;
		if (mIsOpen && mHandle) {
#if defined(NKENTSEU_PLATFORM_ANDROID)
			if (mIsAsset) {
				AAsset_close(static_cast<AAsset *>(mHandle));
			} else {
				// fclose(static_cast<FILE *>(mHandle));
				ok = fclose(static_cast<FILE *>(mHandle)) == 0;
			}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
			if (mIsAsset) {
				OH_ResourceManager_CloseRawFile64(static_cast<RawFile64 *>(mHandle));
			} else {
				// fclose(static_cast<FILE *>(mHandle));
				ok = fclose(static_cast<FILE *>(mHandle)) == 0;
			}
#else
			// fclose(static_cast<FILE *>(mHandle));
			ok = fclose(static_cast<FILE *>(mHandle)) == 0;
#endif
			mHandle = nullptr;
			mIsOpen = false;
			mIsAsset = false;
		}
		return ok;
	}

	bool NkFile::IsOpen() const {
		// Accesseur simple : retourne l'état d'ouverture
		return mIsOpen;
	}

	// =============================================================================
	//  Lecture
	// =============================================================================
	// Méthodes pour extraire des données depuis le fichier.

	usize NkFile::Read(void *buffer, usize size) {
		if (!mIsOpen || !buffer) {
			return 0;
		}
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (mIsAsset) {
			const int r = AAsset_read(static_cast<AAsset *>(mHandle), buffer, static_cast<size_t>(size));
			return (r < 0) ? 0 : static_cast<usize>(r);
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mIsAsset) {
			const int64_t r =
				OH_ResourceManager_ReadRawFile64(static_cast<RawFile64 *>(mHandle), buffer, static_cast<int64_t>(size));
			return (r < 0) ? 0 : static_cast<usize>(r);
		}
#endif
		return fread(buffer, 1, size, static_cast<FILE *>(mHandle));
	}

	NkString NkFile::ReadLine() {
		// Guard : fichier doit être ouvert
		if (!mIsOpen) {
			return NkString();
		}

		// Buffer temporaire pour la lecture ligne par ligne
		// Taille de 4096 : compromis entre performance et usage mémoire
		char buffer[4096];

		// CORRIGÉ 25/12/2026 : une ligne de plus de 4095 octets était rendue en plusieurs morceaux (un seul fgets).
		// On enchaîne maintenant les fgets jusqu'au newline ou à la fin du fichier, et la ligne est rendue entière.
		// Ancien code, gardé : un seul fgets, puis
		//   usize len = strlen(buffer);
		//   if (len > 0 && buffer[len - 1] == '\n') { buffer[len - 1] = '\0';
		//       if (len > 1 && buffer[len - 2] == '\r') { buffer[len - 2] = '\0'; } }
		//   return NkString(buffer);
		NkString line;
		while (fgets(buffer, sizeof(buffer), static_cast<FILE *>(mHandle))) {
			usize len = strlen(buffer);

			// Normalisation des newlines : suppression de \r\n ou \n en fin de ligne
			if (len > 0 && buffer[len - 1] == '\n') {
				buffer[len - 1] = '\0';
				if (len > 1 && buffer[len - 2] == '\r') {
					buffer[len - 2] = '\0';
				} else if (len == 1 && line.Length() > 0 && line[line.Length() - 1] == '\r') {
					// Le \r\n était coupé entre deux morceaux : le \r est déjà dans `line`
					line = line.SubStr(0, line.Length() - 1);
				}
				line += buffer;
				return line;
			}

			// Pas de newline : la ligne continue dans le morceau suivant (ou le fichier se termine ici)
			line += buffer;
		}

		// EOF ou erreur : ce qui a été lu (rien : chaîne vide)
		return line;
	}

	NkString NkFile::ReadAll() {
		// Guard : fichier doit être ouvert
		if (!mIsOpen) {
			return NkString();
		}

		// Obtention de la taille pour pré-allouer le buffer
		const nk_int64 size = GetSize();
		if (size <= 0) {
			// Fichier vide ou erreur de taille : retour chaîne vide
			return NkString();
		}

		// Allocation du buffer avec +1 pour le terminateur nul
		NkVector<char> buffer;
		buffer.Resize(static_cast<usize>(size) + 1);

		// Lecture de la totalité du contenu
		const usize read = Read(buffer.Data(), static_cast<usize>(size));

		// Terminaison de la chaîne C pour construction NkString
		buffer[read] = '\0';

		// CORRIGÉ 25/12/2026 : la construction par NkString(buffer.Data()) s'arrêtait au premier octet nul du fichier.
		// On passe maintenant la longueur lue : tout le contenu est rendu, zéros compris.
		// Ancien code, gardé : return NkString(buffer.Data());
		return NkString(buffer.Data(), read);
	}

	NkVector<NkString> NkFile::ReadLines() {
		// Vecteur de résultat pour accumuler les lignes
		NkVector<NkString> lines;

		// Boucle de lecture jusqu'à EOF
		while (!IsEOF()) {
			NkString line = ReadLine();

			// Ajout de la ligne si non vide OU si pas encore à EOF
			// Cette logique préserve les lignes vides légitimes dans le fichier
			if (!line.Empty() || !IsEOF()) {
				lines.PushBack(line);
			}
		}

		return lines;
	}

	// =============================================================================
	//  Écriture
	// =============================================================================
	// Méthodes pour écrire des données dans le fichier.

	usize NkFile::Write(const void *data, usize size) {
		if (!mIsOpen || !data) {
			return 0;
		}
		// Les assets Android sont en lecture seule — interdire l'ecriture.
		if (mIsAsset) {
			return 0;
		}
		return fwrite(data, 1, size, static_cast<FILE *>(mHandle));
	}

	bool NkFile::WriteLine(const char *text) {
		// Guards : fichier ouvert et texte non-null requis
		if (!mIsOpen || !text) {
			return false;
		}

		// Écriture du texte principal
		const usize len = strlen(text);
		if (Write(text, len) != len) {
			// Écriture partielle ou échec : retour erreur
			return false;
		}

		// Ajout du newline plateforme-indépendant (\n)
		// Sur Windows en mode texte, fopen convertira \n en \r\n automatiquement
		const char newline[] = "\n";
		if (Write(newline, 1) != 1) {
			return false;
		}

		return true;
	}

	bool NkFile::Write(const NkString &text) {
		// Délégation à la version C-string avec vérification d'écriture complète
		return Write(text.CStr(), text.Length()) == text.Length();
	}

	// =============================================================================
	//  Position du curseur
	// =============================================================================
	// Navigation dans le fichier via fseek/ftell.

	// ---------------------------------------------------------------------
	// Seek/tell 64-bit portables.
	//
	// BUG CORRIGÉ (2026-07-25, découvert en chargeant un blob GGUF Ollama de
	// 4.68 Go pour NKInfer/NkGGUFLoader) : `fseek`/`ftell` standards prennent
	// un `long`, qui vaut 32 bits sur Windows (MSVC ET MinGW/UCRT, même en
	// build 64-bit) — donc plafonné à ~2 Go. Tout fichier plus gros
	// (modèle ML, vidéo, gros paquet d'assets) faisait retourner un GetSize()
	// erroné (silencieusement tronqué/négatif), qui cassait ensuite toute
	// validation de taille en aval. Fix : primitives 64-bit dédiées par
	// plateforme (`_fseeki64`/`_ftelli64` sur Windows, `fseeko`/`ftello` —
	// déjà 64-bit via `off_t` — ailleurs).
	// ---------------------------------------------------------------------
	namespace {
#if defined(_WIN32) || defined(_WIN64)
		nk_int64 PortableFTell64(FILE *f) {
			return static_cast<nk_int64>(_ftelli64(f));
		}

		bool PortableFSeek64(FILE *f, nk_int64 offset, int whence) {
			return _fseeki64(f, static_cast<__int64>(offset), whence) == 0;
		}
#else
		nk_int64 PortableFTell64(FILE *f) {
			return static_cast<nk_int64>(ftello(f));
		}

		bool PortableFSeek64(FILE *f, nk_int64 offset, int whence) {
			return fseeko(f, static_cast<off_t>(offset), whence) == 0;
		}
#endif
	} // namespace

	nk_int64 NkFile::Tell() const {
		if (!mIsOpen) {
			return -1;
		}
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (mIsAsset) {
			AAsset *a = static_cast<AAsset *>(mHandle);
			const off_t total = AAsset_getLength(a);
			const off_t remaining = AAsset_getRemainingLength(a);
			return static_cast<nk_int64>(total - remaining);
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mIsAsset) {
			return static_cast<nk_int64>(OH_ResourceManager_GetRawFileOffset64(static_cast<RawFile64 *>(mHandle)));
		}
#endif
		return PortableFTell64(static_cast<FILE *>(mHandle));
	}

	bool NkFile::Seek(nk_int64 offset, NkSeekOrigin origin) {
		if (!mIsOpen) {
			return false;
		}

		int whence = SEEK_SET;
		switch (origin) {
			case NkSeekOrigin::NK_SeekOrigin_Begin:
				whence = SEEK_SET;
				break;
			case NkSeekOrigin::NK_SeekOrigin_Current:
				whence = SEEK_CUR;
				break;
			case NkSeekOrigin::NK_SeekOrigin_End:
				whence = SEEK_END;
				break;
			default:
				whence = SEEK_SET;
				break;
		}

#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (mIsAsset) {
			const off_t pos = AAsset_seek(static_cast<AAsset *>(mHandle), static_cast<off_t>(offset), whence);
			return pos != (off_t)-1;
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mIsAsset) {
			return OH_ResourceManager_SeekRawFile64(static_cast<RawFile64 *>(mHandle), static_cast<int64_t>(offset),
													whence) == 0;
		}
#endif
		return PortableFSeek64(static_cast<FILE *>(mHandle), offset, whence);
	}

	bool NkFile::SeekToBegin() {
		// Délégation à Seek avec paramètres prédéfinis
		return Seek(0, NkSeekOrigin::NK_SeekOrigin_Begin);
	}

	bool NkFile::SeekToEnd() {
		// Délégation à Seek avec paramètres prédéfinis
		return Seek(0, NkSeekOrigin::NK_SeekOrigin_End);
	}

	nk_int64 NkFile::GetSize() const {
		if (!mIsOpen) {
			return -1;
		}
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (mIsAsset) {
			return static_cast<nk_int64>(AAsset_getLength(static_cast<AAsset *>(mHandle)));
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mIsAsset) {
			return static_cast<nk_int64>(OH_ResourceManager_GetRawFileSize64(static_cast<RawFile64 *>(mHandle)));
		}
#endif
		FILE *fp = static_cast<FILE *>(mHandle);
		const nk_int64 current = PortableFTell64(fp);
		PortableFSeek64(fp, 0, SEEK_END);
		const nk_int64 size = PortableFTell64(fp);
		PortableFSeek64(fp, current, SEEK_SET);
		return size;
	}

	// =============================================================================
	//  Buffers et synchronisation
	// =============================================================================

	// (25/12/2026) Flush rend le résultat de fflush. Ancienne version :
	// void NkFile::Flush() {
	//	// Sans effet sur les assets Android (read-only).
	//	if (mIsOpen && !mIsAsset) {
	//		fflush(static_cast<FILE *>(mHandle));
	//	}
	// }
	bool NkFile::Flush() {
		// Sans effet sur les assets Android (read-only) : rien à pousser, rien d'échoué.
		if (!mIsOpen || !mHandle) {
			return false;
		}
		if (mIsAsset) {
			return true;
		}
		return fflush(static_cast<FILE *>(mHandle)) == 0;
	}

	// (25/12/2026) Sync : jusqu'au disque. fflush ne pousse que le tampon de la bibliothèque C vers le système ;
	// _commit (Windows) ou fsync demande au système d'écrire physiquement. Sans cela, une coupure de courant peut
	// laisser un fichier renommé rempli de zéros (cf. l'écriture sûre des points de sauvegarde de NKGpt).
	bool NkFile::Sync() {
		if (!mIsOpen || !mHandle || mIsAsset) {
			return false;
		}
		FILE *f = static_cast<FILE *>(mHandle);
		if (fflush(f) != 0) {
			return false;
		}
#if defined(_WIN32)
		return _commit(_fileno(f)) == 0;
#else
		return fsync(fileno(f)) == 0;
#endif
	}

	// =============================================================================
	//  Propriétés
	// =============================================================================
	// Accesseurs en lecture seule pour l'état interne.

	const NkPath &NkFile::GetPath() const {
		// Retour par référence constante : zéro copie, zéro allocation
		return mPath;
	}

	NkFileMode NkFile::GetMode() const {
		// Retour direct de la valeur de mode configurée
		return mMode;
	}

	bool NkFile::IsEOF() const {
		if (!mIsOpen) {
			return true;
		}
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (mIsAsset) {
			return AAsset_getRemainingLength(static_cast<AAsset *>(mHandle)) == 0;
		}
#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		if (mIsAsset) {
			return OH_ResourceManager_GetRawFileRemainingLength64(static_cast<RawFile64 *>(mHandle)) == 0;
		}
#endif
		// CORRIGE 25/12/2026 : feof() ne dit vrai qu'APRES une lecture qui a butte sur la fin ; IsEOF restait donc faux
		// apres la derniere ligne. On regarde l'octet suivant (puis on le rend) pour repondre "il n'y a plus rien a
		// lire". Ancien code : return feof(static_cast<FILE *>(mHandle)) != 0;
		FILE *file = static_cast<FILE *>(mHandle);
		if (feof(file) != 0) {
			return true;
		}
		const int next = fgetc(file);
		if (next != EOF) {
			ungetc(next, file);
			// fseek sur place : rend le fichier utilisable en ecriture apres une lecture (exigence de la libc)
			fseek(file, 0, SEEK_CUR);
			return false;
		}
		const bool atEnd = (feof(file) != 0);
		if (!atEnd) {
			clearerr(file); // mode sans lecture (ecriture seule) : fgetc a echoue, ce n'est pas la fin du fichier
		}
		return atEnd;
	}

	// =============================================================================
	//  Utilitaires statiques — Existence et suppression
	// =============================================================================
	// Opérations ne nécessitant pas d'ouverture explicite du fichier.

	bool NkFile::Exists(const char *path) {
		// Guard : chemin null ou vide considéré comme inexistant
		if (!path) {
			return false;
		}

#ifdef _WIN32
		// Windows : API LARGE d'abord (chemin UTF-8 -> UTF-16), repli ANSI.
		// Sans ca, Exists() repondait NON sur un nom accentue pourtant liste par
		// NkDirectory — et tout appelant qui teste avant de lire abandonnait la.
		DWORD attrs = INVALID_FILE_ATTRIBUTES;
		{
			wchar_t wpath[kNkWidePathMax];
			if (NkPathToWide(path, wpath, kNkWidePathMax))
				attrs = GetFileAttributesW(wpath);
		}
		// (22/10) plus de repli ANSI : NkPathToWide convertit deja par la page de code locale ce qui n'est pas UTF-8
		return (attrs != INVALID_FILE_ATTRIBUTES) && !(attrs & FILE_ATTRIBUTE_DIRECTORY); // Exclure les répertoires
#else
		// POSIX : stat remplit une structure avec les métadonnées du fichier
		struct stat st;
		if ((stat(path, &st) == 0)	  // Succès de l'appel système
			&& S_ISREG(st.st_mode)) { // Vérification que c'est un fichier régulier
			return true;
		}
#if defined(NKENTSEU_PLATFORM_ANDROID)
		// Repli assets APK : meme contrat "transparent" que Open(). Sans lui,
		// les appelants qui testent Exists() avant de lire (ex. NkShaderLibrary
		// pour les overrides .vk.glsl) ne voient jamais les fichiers packages
		// dans assets/ (non visibles par stat/fopen).
		AAsset *asset = TryOpenAndroidAsset(path);
		if (asset) {
			AAsset_close(asset);
			return true;
		}
#endif
#if defined(NKENTSEU_PLATFORM_HARMONYOS)
		// Repli rawfile HAP : meme contrat "transparent" que Open(). Sans lui,
		// les appelants qui testent Exists() avant de lire (ex. NkShaderLibrary
		// pour les overrides .vk.glsl/.nksl) ne voient jamais les fichiers
		// packages dans resources/rawfile/ (non visibles par stat/fopen).
		RawFile64 *raw = TryOpenHarmonyRawFile(path);
		if (raw) {
			OH_ResourceManager_CloseRawFile64(raw);
			return true;
		}
#endif
		return false;
#endif
	}

	bool NkFile::Exists(const NkPath &path) {
		// Délégation à la version C-string pour éviter la duplication
		return Exists(path.CStr());
	}

	bool NkFile::Delete(const char *path) {
		// Guard : chemin null ne peut être supprimé
		if (!path) {
			return false;
		}

#ifdef _WIN32
		// API large d'abord : un nom accentue n'etait pas supprimable (voir
		// NkPathToWide). Repli sur remove() si le chemin n'est pas de l'UTF-8.
		{
			wchar_t wpath[kNkWidePathMax];
			return NkPathToWide(path, wpath, kNkWidePathMax) && _wremove(wpath) == 0;
		}
#else
		// remove() supprime le fichier du système
		// Retourne 0 en cas de succès, non-zéro en cas d'erreur
		return remove(path) == 0;
#endif
	}

	bool NkFile::MoveToTrash(const char *path) {
		return NkDirectory::MoveToTrash(path);
	}

	bool NkFile::MoveToTrash(const NkPath &path) {
		return NkDirectory::MoveToTrash(path.CStr());
	}

	bool NkFile::Delete(const NkPath &path) {
		// Délégation à la version C-string
		return Delete(path.CStr());
	}

	// =============================================================================
	//  Utilitaires statiques — Copie et déplacement
	// =============================================================================
	// Opérations de manipulation de fichiers au niveau système.

	bool NkFile::Copy(const char *source, const char *dest, bool overwrite) {
		// Guards : chemins source et destination requis
		if (!source || !dest) {
			return false;
		}

		// Gestion de l'overwrite : échec si destination existe et overwrite=false
		if (!overwrite && Exists(dest)) {
			return false;
		}

		// Ouverture du fichier source en lecture binaire
		NkFile src(source, NkFileMode::NK_FileMode_Read_Binary);
		if (!src.IsOpen()) {
			return false;
		}

		// Ouverture du fichier destination en écriture binaire (truncate implicite)
		NkFile dst(dest, NkFileMode::NK_FileMode_Write_Binary);
		if (!dst.IsOpen()) {
			return false;
		}

		// Buffer de copie : 8KB pour équilibrer performance et usage mémoire
		char buffer[8192];
		usize read = 0;

		// Boucle de copie : lecture depuis source, écriture vers destination
		while ((read = src.Read(buffer, sizeof(buffer))) > 0) {
			// Vérification que l'écriture a écrit autant que la lecture
			if (dst.Write(buffer, read) != read) {
				// Écriture partielle : échec de la copie
				return false;
			}
		}

		// Succès : les destructeurs RAII ferment automatiquement les fichiers
		return true;
	}

	bool NkFile::Copy(const NkPath &source, const NkPath &dest, bool overwrite) {
		// Délégation à la version C-string
		return Copy(source.CStr(), dest.CStr(), overwrite);
	}

	bool NkFile::Move(const char *source, const char *dest) {
		// Guards : chemins requis
		if (!source || !dest) {
			return false;
		}

#ifdef _WIN32
		// API large d'abord : renommer VERS un nom accentue echouait, ce qui
		// touche directement le renommage depuis l'explorateur de NKCode.
		{
			wchar_t wsrc[kNkWidePathMax], wdst[kNkWidePathMax];
			return NkPathToWide(source, wsrc, kNkWidePathMax) && NkPathToWide(dest, wdst, kNkWidePathMax) &&
				   _wrename(wsrc, wdst) == 0;
		}
#else
		// rename() déplace/renomme le fichier au niveau système
		// Comportement : échoue si source et dest sur volumes différents (selon OS)
		return rename(source, dest) == 0;
#endif
	}

	bool NkFile::Move(const NkPath &source, const NkPath &dest) {
		// Délégation à la version C-string
		return Move(source.CStr(), dest.CStr());
	}

	// =============================================================================
	//  Utilitaires statiques — Lecture/Écriture atomiques
	// =============================================================================
	// Méthodes de commodité pour les opérations courantes en une ligne.

	nk_int64 NkFile::GetFileSize(const char *path) {
		// Ouverture temporaire en lecture binaire pour obtenir la taille
		NkFile file(path, NkFileMode::NK_FileMode_Read_Binary);
		if (!file.IsOpen()) {
			return -1; // Échec d'ouverture
		}
		// GetSize() gère l'ouverture/fermeture interne
		return file.GetSize();
	}

	nk_int64 NkFile::GetFileSize(const NkPath &path) {
		// Délégation à la version C-string
		return GetFileSize(path.CStr());
	}

	NkString NkFile::ReadAllText(const char *path) {
		// Ouverture temporaire en mode texte
		NkFile file(path, NkFileMode::NK_FileMode_Read);
		if (!file.IsOpen()) {
			return NkString(); // Échec : retour chaîne vide
		}
		// ReadAll() gère l'allocation et la lecture complète
		return file.ReadAll();
	}

	NkString NkFile::ReadAllText(const NkPath &path) {
		// Délégation à la version C-string
		return ReadAllText(path.CStr());
	}

	NkVector<nk_uint8> NkFile::ReadAllBytes(const char *path) {
		// Ouverture temporaire en mode binaire
		NkFile file(path, NkFileMode::NK_FileMode_Read_Binary);
		if (!file.IsOpen()) {
			return NkVector<nk_uint8>(); // Échec : retour vecteur vide
		}

		// Obtention de la taille pour pré-alllocation
		const nk_int64 size = file.GetSize();
		if (size <= 0) {
			return NkVector<nk_uint8>(); // Fichier vide ou erreur
		}

		// Allocation et lecture directe dans le vecteur
		NkVector<nk_uint8> data;
		data.Resize(static_cast<usize>(size));
		file.Read(data.Data(), static_cast<usize>(size));

		return data;
	}

	NkVector<nk_uint8> NkFile::ReadAllBytes(const NkPath &path) {
		// Délégation à la version C-string
		return ReadAllBytes(path.CStr());
	}

	bool NkFile::WriteAllText(const char *path, const char *text) {
		// Guards : chemins et contenu requis
		if (!path || !text) {
			return false;
		}

		// Ouverture en mode écriture (truncate implicite)
		NkFile file(path, NkFileMode::NK_FileMode_Write);
		if (!file.IsOpen()) {
			return false;
		}

		// Écriture avec vérification que tout le contenu a été écrit
		const usize len = strlen(text);
		// return file.Write(text, len) == len; // (jusqu'au 25/12/2026 : la fermeture, qui vide le tampon, n'était
		//                                      //  pas vérifiée)
		const bool written = file.Write(text, len) == len;
		const bool closed = file.Close(); // toujours appelée, même après une écriture courte
		return written && closed;
	}

	bool NkFile::WriteAllText(const NkPath &path, const NkString &text) {
		// Délégation à la version C-string
		return WriteAllText(path.CStr(), text.CStr());
	}

	bool NkFile::WriteAllBytes(const char *path, const NkVector<nk_uint8> &data) {
		// Guard : chemin requis
		if (!path) {
			return false;
		}

		// Ouverture en mode écriture binaire (truncate implicite)
		NkFile file(path, NkFileMode::NK_FileMode_Write_Binary);
		if (!file.IsOpen()) {
			return false;
		}

		// Écriture avec vérification que toutes les données ont été écrites
		// return file.Write(data.Data(), data.Size()) == data.Size(); // (jusqu'au 25/12/2026 : la fermeture, qui
		//                                                             //  vide le tampon, n'était pas vérifiée)
		const bool written = file.Write(data.Data(), data.Size()) == data.Size();
		const bool closed = file.Close(); // toujours appelée, même après une écriture courte
		return written && closed;
	}

	bool NkFile::WriteAllBytes(const NkPath &path, const NkVector<nk_uint8> &data) {
		// Délégation à la version C-string
		return WriteAllBytes(path.CStr(), data);
	}

	// =========================================================================
	//  AJOUT EN FIN DE FICHIER (2026-09-28) — cf. la note du .h
	// =========================================================================
	//  ⚠️ LE MODE FAIT TOUT LE TRAVAIL, ET C'EST POURQUOI CES FONCTIONS SONT SI
	//     COURTES : `NK_FileMode_Append` se traduit par « a », qui CRÉE le fichier s'il
	//     manque et place chaque écriture à la fin telle qu'elle est à cet
	//     instant. Aucun `Seek` n'est nécessaire — en ajouter un serait même
	//     FAUX : entre le `Seek` et le `Write`, un autre écrivain pourrait avoir
	//     allongé le fichier, et on écraserait sa ligne.
	bool NkFile::AppendAllText(const char *path, const char *text) {
		if (!path || !text) {
			return false;
		}
		NkFile file(path, NkFileMode::NK_FileMode_Append);
		if (!file.IsOpen()) {
			return false;
		}
		const usize len = strlen(text);
		// ⚠️ AJOUTER UNE CHAÎNE VIDE EST UN SUCCÈS : le fichier existe désormais,
		//    ce qui est exactement ce qu'on a demandé. Rendre faux ferait croire
		//    à une panne d'écriture là où il ne s'est rien passé.
		if (len == 0u) {
			return true;
		}
		// return file.Write(text, len) == len; // (jusqu'au 25/12/2026 : fermeture non vérifiée)
		const bool written = file.Write(text, len) == len;
		const bool closed = file.Close();
		return written && closed;
	}

	bool NkFile::AppendAllText(const NkPath &path, const NkString &text) {
		return AppendAllText(path.CStr(), text.CStr());
	}

	bool NkFile::AppendAllBytes(const char *path, const NkVector<nk_uint8> &data) {
		if (!path) {
			return false;
		}
		NkFile file(path, NkFileMode::NK_FileMode_Append_Binary);
		if (!file.IsOpen()) {
			return false;
		}
		if (data.Size() == 0u) {
			return true;
		}
		// return file.Write(data.Data(), data.Size()) == data.Size(); // (jusqu'au 25/12/2026 : fermeture non vérifiée)
		const bool written = file.Write(data.Data(), data.Size()) == data.Size();
		const bool closed = file.Close();
		return written && closed;
	}

	bool NkFile::AppendAllBytes(const NkPath &path, const NkVector<nk_uint8> &data) {
		return AppendAllBytes(path.CStr(), data);
	}

} // namespace nkentseu

// =============================================================================
// NOTES D'IMPLÉMENTATION
// =============================================================================
/*
	Gestion des modes d'ouverture :
	------------------------------
	- GetModeString() mappe les flags NKEntseu vers les modes fopen C standard
	- Validation stricte : append + truncate = invalide (comportements contradictoires)
	- Mode binaire : désactive la conversion automatique des newlines (\r\n ↔ \n)

	RAII et sécurité des ressources :
	--------------------------------
	- Le destructeur appelle toujours Close() : pas de fuite de descripteurs
	- Close() est idempotent : peut être appelé multiples fois sans effet
	- Move sémantique : transfert de propriété sans duplication de handle

	Performance des lectures :
	-------------------------
	- ReadLine() : buffer fixe 4096 bytes, adapté pour la majorité des lignes
	- ReadAll() : pré-allocation via GetSize() pour éviter les reallocs multiples
	- Copy() : buffer 8KB pour équilibrer I/O et usage mémoire

	Compatibilité multiplateforme :
	------------------------------
	- Windows : GetFileAttributesW pour Exists(), _wfopen (chemins UTF-8 convertis en UTF-16, NkFsLarge.h)
	- POSIX : stat() pour Exists(), fopen standard
	- Newlines : en mode texte, fopen gère automatiquement \r\n ↔ \n sur Windows

	Limitations connues :
	--------------------
	- GetSize() effectue un Seek temporaire : peut perturber la position courante
	- ReadAll() charge tout le fichier en mémoire : attention aux gros fichiers
	- Les chemins UNC Windows (\\server\share) ne sont pas testés explicitement

	Évolutions futures possibles :
	-----------------------------
	- Support des fichiers > 4GB sur Windows 32-bit via _fseeki64/_ftelli64
	- Méthode async Read/Write pour I/O non-bloquant
	- Support des encodings UTF-8/UTF-16 avec conversion automatique
	- Méthode Map() pour memory-mapped files sur les gros fichiers
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================