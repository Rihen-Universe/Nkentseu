// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkDirectory.cpp
// =============================================================================
// Description :
//   Implémentation des opérations sur les répertoires.
//
// Caractéristiques :
//  - Utilisation des APIs système natives pour chaque plateforme
//  - Gestion récursive via appels internes privés
//  - Filtrage par pattern glob-style (*, ?) implémenté manuellement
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
#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"

// En-têtes C standard pour les opérations système
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>

// En-têtes plateforme pour les opérations sur les répertoires
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <shlobj.h>
#include "NKFileSystem/NkFsLarge.h" // (22/10) chemins UTF-8 -> API larges (UTF-16)

// (22/10) Un dossier du systeme (profil, Documents, AppData...) en UTF-8 : l'API ANSI rendait le nom dans la page de
// code locale (« C:\Users\Élodie » devenait illisible pour le reste du moteur, qui parle UTF-8).
static bool NkSpecialFolderUtf8(int csidl, char *out, int cap) {
	wchar_t w[MAX_PATH];
	return SHGetFolderPathW(NULL, csidl, NULL, 0, w) == S_OK && nkentseu::NkFsToUtf8(w, out, cap);
}

// Alias pour compatibilité : mkdir/rmdir sur Windows
#define mkdir(path, mode) _mkdir(path)
#define rmdir(path) _rmdir(path)
// Undef des macros Windows qui pourraient entrer en conflit
#ifdef GetCurrentDirectory
#undef GetCurrentDirectory
#endif
#ifdef SetCurrentDirectory
#undef SetCurrentDirectory
#endif
#else
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <pwd.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Implémentation des méthodes de NkDirectory dans le namespace nkentseu.

namespace nkentseu {

	// =============================================================================
	//  Structures
	// =============================================================================

	NkDirectoryEntry::NkDirectoryEntry()
		: Name(), FullPath(), IsDirectory(false), IsFile(false), Size(0), ModificationTime(0) {
		// Initialisation explicite de tous les champs via liste de membres
		// Corps vide car tout est initialisé ci-dessus
	}

	// =============================================================================
	//  Opérations de base sur les répertoires
	// =============================================================================
	// Création, suppression, vérification d'existence et vidage.

	bool NkDirectory::Create(const char *path) {
		// Guards : chemin requis et vérification préalable d'existence
		if (!path || Exists(path)) {
			return false;
		}

#ifdef _WIN32
		// Windows : CreateDirectoryA retourne non-zero en cas de succès
		// Gestion du cas ERROR_ALREADY_EXISTS pour idempotence
		// (22/10) API LARGE : un chemin accentue (NkFsLarge.h ; repli page de code locale DANS la conversion)
		const NkFsLarge l(path);
		if (!l.ok)
			return false;
		return CreateDirectoryW(l.w, NULL) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
#else
		// POSIX : mkdir retourne 0 en cas de succès
		// Mode 0755 : rwxr-xr-x (lecture/exécution pour tous, écriture pour propriétaire)
		return mkdir(path, 0755) == 0;
#endif
	}

	bool NkDirectory::Create(const NkPath &path) {
		// Délégation à la version C-string pour éviter la duplication de code
		return Create(path.CStr());
	}

	bool NkDirectory::CreateRecursive(const char *path) {
		// Guard : chemin null invalide
		if (!path) {
			return false;
		}

		// Cas de base : si le chemin existe déjà, succès immédiat (idempotence)
		if (Exists(path)) {
			return true;
		}

		// Extraction du parent pour création récursive ascendante
		NkPath parent = NkPath(path).GetParent();

		// Création récursive du parent si nécessaire et s'il n'est pas vide
		if (!parent.ToString().Empty() && !Exists(parent)) {
			if (!CreateRecursive(parent.CStr())) {
				// Échec de création du parent : propagation de l'erreur
				return false;
			}
		}

		// Création du répertoire courant (le parent existe maintenant)
		return Create(path);
	}

	bool NkDirectory::CreateRecursive(const NkPath &path) {
		// Délégation à la version C-string
		return CreateRecursive(path.CStr());
	}

	bool NkDirectory::Delete(const char *path, bool recursive) {
		// Guards : chemin requis et existence vérifiée
		if (!path || !Exists(path)) {
			return false;
		}

		// Mode récursif : suppression préalable du contenu
		if (recursive) {
			// Suppression des fichiers d'abord
			NkVector<NkString> files = GetFiles(path);
			for (usize i = 0; i < files.Size(); ++i) {
				NkFile::Delete(files[i].CStr());
			}

			// Suppression des sous-répertoires (récursivement)
			NkVector<NkString> dirs = GetDirectories(path);
			for (usize i = 0; i < dirs.Size(); ++i) {
				Delete(dirs[i].CStr(), true);
			}
		}

#ifdef _WIN32
		// Windows : RemoveDirectoryA pour supprimer un répertoire vide
		const NkFsLarge l(path); // (22/10) API large d'abord (NkFsLarge.h)
		return l.ok && RemoveDirectoryW(l.w) != 0;
#else
		// POSIX : rmdir pour supprimer un répertoire vide
		return rmdir(path) == 0;
#endif
	}

	bool NkDirectory::Delete(const NkPath &path, bool recursive) {
		// Délégation à la version C-string
		return Delete(path.CStr(), recursive);
	}

	bool NkDirectory::Exists(const char *path) {
		// Guard : chemin null considéré comme inexistant
		if (!path) {
			return false;
		}

#ifdef _WIN32
		// Windows : GetFileAttributesA retourne INVALID_FILE_ATTRIBUTES si inexistant
		// Vérification du flag FILE_ATTRIBUTE_DIRECTORY pour confirmer que c'est un répertoire
		// (22/10) API LARGE : un dossier accentue (« Été 2026 ») etait introuvable par GetFileAttributesA (NkFsLarge.h)
		const NkFsLarge l(path);
		const DWORD attrs = l.ok ? GetFileAttributesW(l.w) : INVALID_FILE_ATTRIBUTES;
		return (attrs != INVALID_FILE_ATTRIBUTES) && (attrs & FILE_ATTRIBUTE_DIRECTORY);
#else
		// POSIX : stat() remplit une structure avec les métadonnées
		// S_ISDIR() vérifie que le type est un répertoire
		struct stat st;
		return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
#endif
	}

	bool NkDirectory::Exists(const NkPath &path) {
		// Délégation à la version C-string
		return Exists(path.CStr());
	}

	bool NkDirectory::Empty(const char *path) {
		// Un répertoire inexistant est considéré comme "vide" par convention
		if (!Exists(path)) {
			return true;
		}

		// Obtention de toutes les entrées pour vérifier si aucune n'est présente
		NkVector<NkDirectoryEntry> entries = GetEntries(path);
		return entries.Empty();
	}

	// =============================================================================
	//  « En contient-il au moins un ? » -- arret au premier
	// =============================================================================
	// Meme idiome que `GetEntries` (API LARGE sur Windows, `opendir` ailleurs), mais
	// SANS vecteur, SANS conversion de nom et SANS metadonnees : on veut un fait, pas
	// une liste. Sur Windows l'API large est conservee bien qu'on ne lise pas les noms
	// en UTF-8 -- l'API ANSI peut PERDRE des entrees dont le nom sort de la page de
	// code, et un dossier declare vide a tort est precisement le defaut a eviter.
	NkDirectory::NkDirProbe NkDirectory::Probe(const char *path, bool directoriesOnly, bool skipHidden) {
		if (!path || !*path) {
			return NkDirProbe::NK_DirProbe_Unreadable;
		}

#ifdef _WIN32
		const NkString searchPathU8 = NkString(path) + "\\*";
		wchar_t wsearch[2048];
		if (MultiByteToWideChar(CP_UTF8, 0, searchPathU8.CStr(), -1, wsearch, 2048) <= 0) {
			return NkDirProbe::NK_DirProbe_Unreadable;
		}
		WIN32_FIND_DATAW findData;
		HANDLE hFind = FindFirstFileW(wsearch, &findData);
		if (hFind == INVALID_HANDLE_VALUE) {
			// ⚠️ ACCES REFUSE N'EST PAS VIDE. C'est tout l'objet du troisieme etat.
			return NkDirProbe::NK_DirProbe_Unreadable;
		}

		NkDirProbe result = NkDirProbe::NK_DirProbe_Empty;
		do {
			if (findData.cFileName[0] == L'.' &&
				(findData.cFileName[1] == L'\0' || (findData.cFileName[1] == L'.' && findData.cFileName[2] == L'\0'))) {
				continue;
			}
			if (skipHidden) {
				if (findData.cFileName[0] == L'.') {
					continue;
				}
				if ((findData.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) {
					continue;
				}
			}
			if (directoriesOnly && (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
				continue;
			}
			// LE PREMIER SUFFIT : on ferme et on rend. C'est la raison d'etre de cette
			// fonction -- ne pas payer l'enumeration complete pour une reponse binaire.
			result = NkDirProbe::NK_DirProbe_Not_Empty;
			break;
		} while (FindNextFileW(hFind, &findData));

		FindClose(hFind);
		return result;
#else
		DIR *dir = opendir(path);
		if (!dir) {
			return NkDirProbe::NK_DirProbe_Unreadable;
		}

		NkDirProbe result = NkDirProbe::NK_DirProbe_Empty;
		struct dirent *entry = nullptr;
		while ((entry = readdir(dir)) != nullptr) {
			if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
				continue;
			}
			if (skipHidden && entry->d_name[0] == '.') {
				continue;
			}
			if (directoriesOnly) {
				// `d_type` evite un `stat` quand le systeme de fichiers le renseigne ;
				// sinon on paie le `stat`, mais pour UNE entree a la fois, et on s'arrete
				// des la premiere qui compte.
				bool isDir = false;
#ifdef DT_DIR
				if (entry->d_type != DT_UNKNOWN) {
					isDir = entry->d_type == DT_DIR;
				} else
#endif
				{
					NkString full = NkString(path) + "/" + entry->d_name;
					struct stat st;
					isDir = stat(full.CStr(), &st) == 0 && S_ISDIR(st.st_mode);
				}
				if (!isDir) {
					continue;
				}
			}
			result = NkDirProbe::NK_DirProbe_Not_Empty;
			break;
		}

		closedir(dir);
		return result;
#endif
	}

	bool NkDirectory::Empty(const NkPath &path) {
		// Délégation à la version C-string
		return Empty(path.CStr());
	}

	// =============================================================================
	//  Filtrage par pattern et récursivité
	// =============================================================================
	// Implémentation manuelle du matching glob-style sans dépendance externe.

	bool NkDirectory::MatchesPattern(const char *name, const char *pattern) {
		// Guards : paramètres requis
		if (!name || !pattern) {
			return false;
		}

		// Pointeurs de parcours pour l'algorithme de matching
		const char *text = name;
		const char *glob = pattern;
		const char *star = nullptr;		 // Position du dernier '*' rencontré
		const char *backtrack = nullptr; // Position de retour pour backtracking

		// Parcours principal du texte et du pattern
		while (*text) {
			// Cas '*' : match zéro ou plusieurs caractères
			if (*glob == '*') {
				star = glob++;	  // Mémoriser la position de '*'
				backtrack = text; // Point de retour pour backtracking
				continue;
			}

			// Cas '?' (un caractère quelconque) ou match exact
			if (*glob == '?' || *glob == *text) {
				++glob;
				++text;
				continue;
			}

			// Échec de match : tentative de backtracking si '*' précédent
			if (star) {
				glob = star + 1;	// Reprendre après le '*'
				text = ++backtrack; // Avancer d'un caractère dans le texte
				continue;
			}

			// Aucun match possible
			return false;
		}

		// Consommer les '*' restants en fin de pattern (matchent la fin du texte)
		while (*glob == '*') {
			++glob;
		}

		// Succès si le pattern est entièrement consommé
		return *glob == '\0';
	}

	void NkDirectory::GetFilesRecursive(const char *path, const char *pattern, NkVector<NkString> &results) {
		// Obtention des sous-répertoires directs pour parcours récursif
		NkVector<NkString> dirs = GetDirectories(path);

		// Pour chaque sous-répertoire
		for (usize i = 0; i < dirs.Size(); ++i) {
			// Collecte des fichiers au niveau courant (non-récursif)
			NkVector<NkString> files =
				GetFiles(dirs[i].CStr(), pattern, NkSearchOption::NK_SearchOption_Top_Directory_Only);

			// Ajout des fichiers trouvés au vecteur de résultats
			for (usize j = 0; j < files.Size(); ++j) {
				results.PushBack(files[j]);
			}

			// Appel récursif pour parcourir ce sous-répertoire
			GetFilesRecursive(dirs[i].CStr(), pattern, results);
		}
	}

	void NkDirectory::GetDirectoriesRecursive(const char *path, const char *pattern, NkVector<NkString> &results) {
		// Obtention des sous-répertoires directs pour parcours récursif
		NkVector<NkString> dirs = GetDirectories(path);

		// Pour chaque sous-répertoire
		for (usize i = 0; i < dirs.Size(); ++i) {
			// Collecte des sous-sous-répertoires au niveau courant
			NkVector<NkString> subdirs =
				GetDirectories(dirs[i].CStr(), pattern, NkSearchOption::NK_SearchOption_Top_Directory_Only);

			// Ajout des répertoires trouvés au vecteur de résultats
			for (usize j = 0; j < subdirs.Size(); ++j) {
				results.PushBack(subdirs[j]);
			}

			// Appel récursif pour parcourir ce sous-répertoire
			GetDirectoriesRecursive(dirs[i].CStr(), pattern, results);
		}
	}

	void NkDirectory::GetEntriesRecursive(const char *path, const char *pattern, NkVector<NkDirectoryEntry> &results) {
		// Obtention des sous-répertoires directs pour parcours récursif
		NkVector<NkString> dirs = GetDirectories(path);

		// Pour chaque sous-répertoire
		for (usize i = 0; i < dirs.Size(); ++i) {
			// Collecte des entrées au niveau courant
			NkVector<NkDirectoryEntry> entries =
				GetEntries(dirs[i].CStr(), pattern, NkSearchOption::NK_SearchOption_Top_Directory_Only);

			// Ajout des entrées trouvées au vecteur de résultats
			for (usize j = 0; j < entries.Size(); ++j) {
				results.PushBack(entries[j]);
			}

			// Appel récursif pour parcourir ce sous-répertoire
			GetEntriesRecursive(dirs[i].CStr(), pattern, results);
		}
	}

	// =============================================================================
	//  Énumération d'entrées
	// =============================================================================
	// Implémentations multiplateformes pour lister les contenus de répertoires.

	NkVector<NkString> NkDirectory::GetFiles(const char *path, const char *pattern, NkSearchOption option) {
		// Vecteur de résultats à retourner
		NkVector<NkString> results;

		// Guards : chemin requis et existence vérifiée
		if (!path || !Exists(path)) {
			return results;
		}

#ifdef _WIN32
		// Windows : FindFirstFile/FindNextFile, en API LARGE (22/10, NkFsLarge.h) : les noms accentues reviennent en
		// UTF-8 (l'API ANSI les mutilait en « ? »), et un dossier accentue se parcourt
		NkString searchPath = NkString(path) + "\\*";
		const NkFsLarge l(searchPath.CStr());
		if (!l.ok) {
			return results;
		}
		WIN32_FIND_DATAW findData;
		HANDLE hFind = FindFirstFileW(l.w, &findData);

		// Échec d'ouverture du handle : retour résultats vides
		if (hFind == INVALID_HANDLE_VALUE) {
			return results;
		}

		// Parcours de toutes les entrées du répertoire
		do {
			// Ignorer les entrées spéciales "." et ".."
			if (NkFsIsDotOrDotDot(findData.cFileName)) {
				continue;
			}
			char name[1024];
			if (!NkFsToUtf8(findData.cFileName, name, static_cast<int>(sizeof(name)))) {
				continue;
			}

			// Filtrer : ne garder que les fichiers (pas les répertoires)
			if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
				// Appliquer le pattern de filtrage
				if (MatchesPattern(name, pattern)) {
					// Construction du chemin complet normalisé
					NkPath fullPath = NkPath(path) / name;
					results.PushBack(fullPath.ToString());
				}
			}
		} while (FindNextFileW(hFind, &findData));

		// Libération du handle de recherche
		FindClose(hFind);

#else
		// POSIX : utilisation de opendir/readdir API
		DIR *dir = opendir(path);
		if (!dir) {
			return results;
		}

		struct dirent *entry = nullptr;

		// Parcours de toutes les entrées du répertoire
		while ((entry = readdir(dir)) != nullptr) {
			// Ignorer les entrées spéciales "." et ".."
			if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
				continue;
			}

			// Construction du chemin complet pour vérification du type
			NkPath fullPath = NkPath(path) / entry->d_name;
			struct stat st;

			// Vérification que c'est un fichier régulier via stat()
			if (stat(fullPath.CStr(), &st) == 0 && S_ISREG(st.st_mode)) {
				// Appliquer le pattern de filtrage
				if (MatchesPattern(entry->d_name, pattern)) {
					results.PushBack(fullPath.ToString());
				}
			}
		}

		// Fermeture du descripteur de répertoire
		closedir(dir);
#endif

		// Gestion de l'option récursive : collecte supplémentaire si demandée
		if (option == NkSearchOption::NK_SearchOption_All_Directories) {
			GetFilesRecursive(path, pattern, results);
		}

		return results;
	}

	NkVector<NkString> NkDirectory::GetFiles(const NkPath &path, const char *pattern, NkSearchOption option) {
		// Délégation à la version C-string
		return GetFiles(path.CStr(), pattern, option);
	}

	NkVector<NkString> NkDirectory::GetDirectories(const char *path, const char *pattern, NkSearchOption option) {
		// Vecteur de résultats à retourner
		NkVector<NkString> results;

		// Guards : chemin requis et existence vérifiée
		if (!path || !Exists(path)) {
			return results;
		}

#ifdef _WIN32
		// Windows : FindFirstFile/FindNextFile en API LARGE (22/10, NkFsLarge.h), noms rendus en UTF-8
		NkString searchPath = NkString(path) + "\\*";
		const NkFsLarge l(searchPath.CStr());
		if (!l.ok) {
			return results;
		}
		WIN32_FIND_DATAW findData;
		HANDLE hFind = FindFirstFileW(l.w, &findData);

		if (hFind == INVALID_HANDLE_VALUE) {
			return results;
		}

		do {
			if (NkFsIsDotOrDotDot(findData.cFileName)) {
				continue;
			}
			char name[1024];
			if (!NkFsToUtf8(findData.cFileName, name, static_cast<int>(sizeof(name)))) {
				continue;
			}

			// Filtrer : ne garder que les répertoires
			if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				if (MatchesPattern(name, pattern)) {
					NkPath fullPath = NkPath(path) / name;
					results.PushBack(fullPath.ToString());
				}
			}
		} while (FindNextFileW(hFind, &findData));

		FindClose(hFind);

#else
		// POSIX : utilisation de opendir/readdir API
		DIR *dir = opendir(path);
		if (!dir) {
			return results;
		}

		struct dirent *entry = nullptr;

		while ((entry = readdir(dir)) != nullptr) {
			if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
				continue;
			}

			NkPath fullPath = NkPath(path) / entry->d_name;
			struct stat st;

			// Vérification que c'est un répertoire via stat()
			if (stat(fullPath.CStr(), &st) == 0 && S_ISDIR(st.st_mode)) {
				if (MatchesPattern(entry->d_name, pattern)) {
					results.PushBack(fullPath.ToString());
				}
			}
		}

		closedir(dir);
#endif

		// Gestion de l'option récursive
		if (option == NkSearchOption::NK_SearchOption_All_Directories) {
			GetDirectoriesRecursive(path, pattern, results);
		}

		return results;
	}

	NkVector<NkString> NkDirectory::GetDirectories(const NkPath &path, const char *pattern, NkSearchOption option) {
		// Délégation à la version C-string
		return GetDirectories(path.CStr(), pattern, option);
	}

	NkVector<NkDirectoryEntry> NkDirectory::GetEntries(const char *path, const char *pattern, NkSearchOption option) {
		// Vecteur de résultats à retourner
		NkVector<NkDirectoryEntry> results;

		// Guards : chemin requis et existence vérifiée
		if (!path || !Exists(path)) {
			return results;
		}

#ifdef _WIN32
		// Windows : API LARGE (UTF-16) + conversion UTF-8. L'API ANSI (FindFirstFileA)
		// mutile les noms hors page de code ANSI (caracteres remplaces par '?') et peut
		// « perdre » des fichiers ; l'API large gere correctement tous les noms.
		const NkString searchPathU8 = NkString(path) + "\\*";
		wchar_t wsearch[2048];
		if (MultiByteToWideChar(CP_UTF8, 0, searchPathU8.CStr(), -1, wsearch, 2048) <= 0) {
			return results;
		}
		WIN32_FIND_DATAW findData;
		HANDLE hFind = FindFirstFileW(wsearch, &findData);
		if (hFind == INVALID_HANDLE_VALUE) {
			return results;
		}

		do {
			// Ignorer "." et ".." (en UTF-16).
			if (findData.cFileName[0] == L'.' &&
				(findData.cFileName[1] == L'\0' || (findData.cFileName[1] == L'.' && findData.cFileName[2] == L'\0'))) {
				continue;
			}

			// Nom UTF-16 -> UTF-8.
			char nameU8[1024];
			if (WideCharToMultiByte(CP_UTF8, 0, findData.cFileName, -1, nameU8, (int)sizeof(nameU8), nullptr,
									nullptr) <= 0) {
				continue;
			}

			// Appliquer le pattern de filtrage
			if (MatchesPattern(nameU8, pattern)) {
				NkDirectoryEntry entry;
				entry.Name = nameU8;
				entry.FullPath = NkPath(path) / nameU8;

				// Détermination du type via les attributs Windows
				entry.IsDirectory = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
				entry.IsFile = !entry.IsDirectory;
				entry.IsHidden = (findData.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0;

				// Taille : combinaison des parties haute et basse (64-bit, sans extension de signe)
				entry.Size = (static_cast<nk_int64>(findData.nFileSizeHigh) << 32) |
							 static_cast<nk_int64>(findData.nFileSizeLow);

				// Date de derniere modification : FILETIME (100ns depuis 1601)
				// converti en epoch Unix (secondes depuis 1970), conforme au contrat.
				{
					const nk_int64 ft = (static_cast<nk_int64>(findData.ftLastWriteTime.dwHighDateTime) << 32) |
										static_cast<nk_int64>(findData.ftLastWriteTime.dwLowDateTime);
					entry.ModificationTime = ft > 0 ? (ft - 116444736000000000LL) / 10000000LL : 0;
				}

				results.PushBack(entry);
			}
		} while (FindNextFileW(hFind, &findData));

		FindClose(hFind);

#else
		// POSIX : nécessite stat() séparé pour obtenir les métadonnées
		DIR *dir = opendir(path);
		if (!dir) {
			return results;
		}

		struct dirent *entry = nullptr;

		while ((entry = readdir(dir)) != nullptr) {
			if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
				continue;
			}

			if (MatchesPattern(entry->d_name, pattern)) {
				NkDirectoryEntry dirEntry;
				dirEntry.Name = entry->d_name;
				dirEntry.FullPath = NkPath(path) / entry->d_name;
				dirEntry.IsHidden = (entry->d_name[0] == '.'); // convention Unix

				// Appel à stat() pour obtenir les métadonnées
				struct stat st;
				if (stat(dirEntry.FullPath.CStr(), &st) == 0) {
					dirEntry.IsDirectory = S_ISDIR(st.st_mode);
					dirEntry.IsFile = S_ISREG(st.st_mode);
					dirEntry.Size = st.st_size;
					dirEntry.ModificationTime = st.st_mtime;
				}

				results.PushBack(dirEntry);
			}
		}

		closedir(dir);
#endif

		// Gestion de l'option récursive
		if (option == NkSearchOption::NK_SearchOption_All_Directories) {
			GetEntriesRecursive(path, pattern, results);
		}

		return results;
	}

	NkVector<NkDirectoryEntry> NkDirectory::GetEntries(const NkPath &path, const char *pattern, NkSearchOption option) {
		// Délégation à la version C-string
		return GetEntries(path.CStr(), pattern, option);
	}

	// =============================================================================
	//  Corbeille (suppression annulable) — cross-platform
	// =============================================================================
	bool NkDirectory::MoveToTrash(const char *path) {
		if (!path || !*path)
			return false;

#ifdef _WIN32
		// UTF-8 -> UTF-16, separateurs backslash, chemin DOUBLE-null-termine (exige par
		// SHFileOperation : pFrom est une liste de chemins terminee par un null supplementaire).
		wchar_t wp[4096] = {}; // zero-init => 2e null garanti apres le chemin
		const int wl = MultiByteToWideChar(CP_UTF8, 0, path, -1, wp, 4094);
		if (wl <= 0)
			return false;
		for (int i = 0; wp[i]; ++i)
			if (wp[i] == L'/')
				wp[i] = L'\\';
		SHFILEOPSTRUCTW op = {};
		op.wFunc = FO_DELETE;
		op.pFrom = wp;
		op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
		return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
#else
		// Unix : deplacer vers la corbeille utilisateur (rename, donc meme systeme de fichiers).
		const char *home = std::getenv("HOME");
		if (!home || !*home)
			return false;
#ifdef __APPLE__
		const NkString trashFiles = NkString(home) + "/.Trash";
		NkString trashInfo; // non utilise sur macOS
#else
		const char *xdg = std::getenv("XDG_DATA_HOME");
		const NkString base = (xdg && *xdg) ? NkString(xdg) : (NkString(home) + "/.local/share");
		const NkString trashFiles = base + "/Trash/files";
		const NkString trashInfo = base + "/Trash/info";
		CreateRecursive(trashInfo.CStr());
#endif
		CreateRecursive(trashFiles.CStr());

		NkString name = NkPath(path).GetFileName();
		if (name.Empty())
			return false;
		// Eviter les collisions de noms dans la corbeille.
		NkString dest = trashFiles + "/" + name.CStr();
		for (int n = 1; (Exists(dest.CStr()) || NkFile::Exists(dest.CStr())) && n < 10000; ++n) {
			char b[24];
			nkentseu::NkSnprintf(b, sizeof(b), ".%d", n);
			dest = trashFiles + "/" + name.CStr() + b;
		}
#ifndef __APPLE__
		// Fichier .trashinfo (freedesktop) -> permet la restauration depuis le gestionnaire.
		char ds[32] = "1970-01-01T00:00:00";
		time_t t = std::time(nullptr);
		struct tm tmv;
		if (localtime_r(&t, &tmv))
			std::strftime(ds, sizeof(ds), "%Y-%m-%dT%H:%M:%S", &tmv);
		const NkString info = trashInfo + "/" + NkPath(dest.CStr()).GetFileName().CStr() + ".trashinfo";
		if (FILE *fi = std::fopen(info.CStr(), "w")) {
			std::fprintf(fi, "[Trash Info]\nPath=%s\nDeletionDate=%s\n", path, ds);
			std::fclose(fi);
		}
#endif
		return std::rename(path, dest.CStr()) == 0;
#endif
	}

	bool NkDirectory::MoveToTrash(const NkPath &path) {
		return MoveToTrash(path.CStr());
	}

	// =============================================================================
	//  Copie et déplacement de répertoires
	// =============================================================================
	// Opérations de manipulation de répertoires au niveau système.

	bool NkDirectory::Copy(const char *source, const char *dest, bool recursive, bool overwrite) {
		// Guards : chemins requis et source existante
		if (!source || !dest || !Exists(source)) {
			return false;
		}

		// Création de la destination si elle n'existe pas
		if (!Exists(dest)) {
			if (!CreateRecursive(dest)) {
				return false;
			}
		}

		// Copie des fichiers au niveau courant
		NkVector<NkString> files = GetFiles(source);
		for (usize i = 0; i < files.Size(); ++i) {
			// Extraction du nom de fichier pour reconstruction du chemin destination
			NkPath filename = NkPath(files[i]).GetFileName();
			NkPath destFile = NkPath(dest) / filename;

			// Copie du fichier via NkFile::Copy avec gestion d'overwrite
			if (!NkFile::Copy(files[i].CStr(), destFile.CStr(), overwrite)) {
				return false; // Échec de copie : arrêt immédiat
			}
		}

		// Copie récursive des sous-répertoires si demandée
		if (recursive) {
			NkVector<NkString> dirs = GetDirectories(source);

			for (usize i = 0; i < dirs.Size(); ++i) {
				// Reconstruction du chemin destination pour ce sous-répertoire
				NkPath dirname = NkPath(dirs[i]).GetFileName();
				NkPath destDir = NkPath(dest) / dirname;

				// Appel récursif avec propagation des paramètres
				if (!Copy(dirs[i].CStr(), destDir.CStr(), true, overwrite)) {
					return false;
				}
			}
		}

		return true;
	}

	bool NkDirectory::Copy(const NkPath &source, const NkPath &dest, bool recursive, bool overwrite) {
		// Délégation à la version C-string
		return Copy(source.CStr(), dest.CStr(), recursive, overwrite);
	}

	bool NkDirectory::Move(const char *source, const char *dest) {
		// Guards : chemins requis et source existante
		if (!source || !dest || !Exists(source)) {
			return false;
		}

		// rename() effectue le déplacement au niveau système
		// Comportement : échoue si cross-volume sur certains OS
		return rename(source, dest) == 0;
	}

	bool NkDirectory::Move(const NkPath &source, const NkPath &dest) {
		// Délégation à la version C-string
		return Move(source.CStr(), dest.CStr());
	}

	// =============================================================================
	//  Répertoires spéciaux du système
	// =============================================================================
	// Accès aux chemins standards de l'environnement utilisateur.

	NkPath NkDirectory::GetCurrentDirectory() {
		// Délégation à NkPath::GetCurrentDirectory pour cohérence
		return NkPath::GetCurrentDirectory();
	}

	bool NkDirectory::SetCurrentDirectory(const char *path) {
		// Guard : chemin requis
		if (!path) {
			return false;
		}

#ifdef _WIN32
		// Windows : SetCurrentDirectoryA retourne non-zero en cas de succès
		const NkFsLarge l(path); // (22/10) API large (NkFsLarge.h)
		return l.ok && SetCurrentDirectoryW(l.w) != 0;
#else
		// POSIX : chdir retourne 0 en cas de succès
		return chdir(path) == 0;
#endif
	}

	bool NkDirectory::SetCurrentDirectory(const NkPath &path) {
		// Délégation à la version C-string
		return SetCurrentDirectory(path.CStr());
	}

	NkPath NkDirectory::GetTempDirectory() {
		// Délégation à NkPath::GetTempDirectory pour cohérence
		return NkPath::GetTempDirectory();
	}

	NkPath NkDirectory::GetHomeDirectory() {
#ifdef _WIN32
		// Windows : tentative via SHGetFolderPathA (API shell)
		char path[MAX_PATH * 3];
		if (NkSpecialFolderUtf8(CSIDL_PROFILE, path, static_cast<int>(sizeof(path)))) {
			return NkPath(path);
		}

		// Fallback : variables d'environnement HOMEDRIVE + HOMEPATH
		const char *homeDrive = getenv("HOMEDRIVE");
		const char *homePath = getenv("HOMEPATH");
		if (homeDrive && homePath) {
			return NkPath(NkString(homeDrive) + homePath);
		}
#else
		// POSIX : variable d'environnement HOME en priorité
		const char *home = getenv("HOME");
		if (home) {
			return NkPath(home);
		}

		// Fallback : entrée passwd pour l'utilisateur courant
		struct passwd *pw = getpwuid(getuid());
		if (pw) {
			return NkPath(pw->pw_dir);
		}
#endif

		// Échec de toutes les méthodes : retour chemin vide
		return NkPath();
	}

	// ── LES DOSSIERS DE L'UTILISATEUR, LUS DU SYSTEME (2026-09-05) ──────────────
	// Un chemin VIDE quand le systeme ne le connait pas : inventer un nom anglais
	// sous le profil marcherait sur une machine anglaise et mentirait sur les autres.
	NkPath NkDirectory::GetUserFolder(NkUserFolder which) {
#ifdef _WIN32
		int csidl = -1;
		switch (which) {
			case NkUserFolder::NK_UserFolder_Desktop:
				csidl = CSIDL_DESKTOPDIRECTORY;
				break;
			case NkUserFolder::NK_UserFolder_Documents:
				csidl = CSIDL_PERSONAL;
				break;
			case NkUserFolder::NK_UserFolder_Pictures:
				csidl = CSIDL_MYPICTURES;
				break;
			case NkUserFolder::NK_UserFolder_Music:
				csidl = CSIDL_MYMUSIC;
				break;
			case NkUserFolder::NK_UserFolder_Videos:
				csidl = CSIDL_MYVIDEO;
				break;
			default:
				break; // Downloads : pas de CSIDL, voir plus bas
		}
		char path[MAX_PATH * 3];
		if (csidl >= 0 && NkSpecialFolderUtf8(csidl, path, static_cast<int>(sizeof(path))) && Exists(path))
			return NkPath(path);
		if (which == NkUserFolder::NK_UserFolder_Downloads) {
			// ⚠️ Windows n'a pas de CSIDL pour « Telechargements » (il n'existe que sous
			//    la forme d'un KNOWNFOLDERID, qui demanderait ole32 pour liberer le
			//    resultat). On le cherche sous le profil : un dossier DEPLACE ne sera
			//    donc pas trouve, et on rend vide plutot qu'un chemin faux.
			if (NkSpecialFolderUtf8(CSIDL_PROFILE, path, static_cast<int>(sizeof(path)))) {
				const NkPath p = NkPath(path) / "Downloads";
				if (Exists(p))
					return p;
			}
		}
		return NkPath();
#else
		static const char *kXdg[] = {"XDG_DESKTOP_DIR",	 "XDG_DOCUMENTS_DIR", "XDG_DOWNLOAD_DIR",
									 "XDG_PICTURES_DIR", "XDG_MUSIC_DIR",	  "XDG_VIDEOS_DIR"};
		static const char *kFolderNames[] = {"Desktop", "Documents", "Downloads", "Pictures", "Music", "Videos"};
		const int i = (int)which;
		if (i < 0 || i >= (int)NkUserFolder::NK_UserFolder_Count)
			return NkPath();
		const NkPath home = GetHomeDirectory();
		// La specification XDG : `~/.config/user-dirs.dirs`, lignes
		// `XDG_DESKTOP_DIR="$HOME/Bureau"`. C'est LA source sur un Linux localise.
		const NkPath conf = home / ".config" / "user-dirs.dirs";
		if (NkFile::Exists(conf)) {
			const NkString txt = NkFile::ReadAllText(conf);
			const char *d = txt.CStr();
			const char *key = kXdg[i];
			for (const char *p = d; p && *p;) {
				const char *lineEnd = strchr(p, '\n');
				const size_t n = lineEnd ? (size_t)(lineEnd - p) : strlen(p);
				if (n > strlen(key) && strncmp(p, key, strlen(key)) == 0) {
					const char *g = (const char *)memchr(p, '"', n);
					const char *dr = g ? (const char *)memchr(g + 1, '"', n - (size_t)(g + 1 - p)) : nullptr;
					if (g && dr) {
						NkString v(g + 1, (nkentseu::usize)(dr - g - 1));
						if (v.StartsWith("$HOME"))
							v = home.ToString() + v.SubStr(5);
						if (Exists(v.CStr()))
							return NkPath(v);
					}
				}
				p = lineEnd ? lineEnd + 1 : nullptr;
			}
		}
		const NkPath p = home / kFolderNames[i];
		return Exists(p) ? p : NkPath();
#endif
	}

	NkPath NkDirectory::GetAppDataDirectory() {
#ifdef _WIN32
		// Windows : CSIDL_APPDATA pointe vers %APPDATA% (Roaming)
		char path[MAX_PATH * 3];
		if (NkSpecialFolderUtf8(CSIDL_APPDATA, path, static_cast<int>(sizeof(path)))) {
			return NkPath(path);
		}
#else
		// Unix : convention XDG Base Directory (~/.config)
		NkPath home = GetHomeDirectory();
		if (!home.ToString().Empty()) {
			return home / ".config";
		}
#endif

		// Échec : retour chemin vide
		return NkPath();
	}

} // namespace nkentseu

// =============================================================================
// NOTES D'IMPLÉMENTATION
// =============================================================================
/*
	Pattern matching (glob-style) :
	------------------------------
	- Implémentation manuelle sans dépendance externe (regex/glob)
	- Supporte '*' (zéro ou plusieurs caractères) et '?' (un caractère)
	- Algorithme avec backtracking pour gérer les cas complexes
	- Performance : O(n*m) dans le pire cas, acceptable pour les noms de fichiers

	Récursivité et pile d'appels :
	-----------------------------
	- Les méthodes Recursive utilisent l'appel de fonction récursif
	- Pour des arbres de répertoires très profonds (>1000 niveaux), risque de stack overflow
	- Solution future : implémentation itérative avec pile explicite si nécessaire

	Gestion des permissions :
	------------------------
	- mkdir() sur POSIX utilise le mode 0755 (rwxr-xr-x)
	- Les permissions réelles peuvent être modifiées par umask du processus
	- Windows : les permissions sont héritées du parent ou définies par politique système

	Métadonnées et précision :
	-------------------------
	- Windows : FILETIME a une résolution de 100ns, mais GetEntries ne l'extrait pas
	- POSIX : st_mtime a une résolution variable selon le filesystem (souvent 1s)
	- Size sur Windows : combinaison correcte de nFileSizeHigh/nFileSizeLow pour >4GB

	Thread-safety :
	--------------
	- Toutes les méthodes sont statiques et sans état mutable partagé
	- Thread-safe pour lecture concurrente
	- Attention aux opérations concurrentes sur le même répertoire (race conditions)

	Limitations connues :
	--------------------
	- Les liens symboliques sont suivis comme des répertoires/fichiers normaux
	- Pas de support explicite des chemins UNC Windows (\\server\share)
	- GetEntries ne remplit pas ModificationTime sur Windows (disponible mais non extrait)

	Évolutions futures possibles :
	-----------------------------
	- Support des attributs étendus (readonly, hidden, system)
	- Méthode Watch() pour notification de changements (inotify/ReadDirectoryChangesW)
	- Filtrage avancé avec expressions régulières au lieu de glob simple
	- Support des permissions Unix via chmod/chown wrappers
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================