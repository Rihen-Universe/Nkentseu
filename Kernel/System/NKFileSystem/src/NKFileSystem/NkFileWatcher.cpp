// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFileWatcher.cpp
// =============================================================================
// Description :
//   Implémentation de la classe NkFileWatcher.
//
// Caractéristiques :
//  - Implémentation plateforme via guards conditionnels (_WIN32, __EMSCRIPTEN__)
//  - Thread de surveillance dédié avec boucle d'événements native
//  - Gestion propre des ressources : handles, threads, buffers
//  - Conversion encodage Windows (UTF-16) vers UTF-8 pour cohérence interne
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
#include "NKFileSystem/NkFileWatcher.h"

// En-têtes C standard pour les fonctions système et temporelles
#include <cstring>
#include <ctime>

// En-têtes plateforme pour les APIs de surveillance de fichiers
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#include "NKFileSystem/NkFsLarge.h" // (22/10) chemins UTF-8 -> API larges (UTF-16)
// Undef des macros Windows qui pourraient entrer en conflit
#ifdef CreateFile
#undef CreateFile
#endif
#ifdef ReadDirectoryChangesW
#undef ReadDirectoryChangesW
#endif
#elif defined(__APPLE__)
// macOS / iOS : surveillance via kqueue (EVFILT_VNODE) + diff de snapshot du
// repertoire (inotify n'existe pas sur Darwin ; FSEvents est macOS-only).
#include <unistd.h>
#include <pthread.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/event.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <errno.h>
#include <map>
#include <string>
#elif defined(__EMSCRIPTEN__)
// WebAssembly : pas d'accès aux API natives de surveillance de fichiers
// La surveillance est désactivée sur cette plateforme (fallback silencieux)
#else
#include <unistd.h>
#include <pthread.h>
#include <sys/inotify.h>
#include <sys/select.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Implémentation des méthodes dans le namespace nkentseu.

namespace nkentseu {

	// =============================================================================
	//  Implémentation : NkFileChangeEvent
	// =============================================================================
	// Constructeurs de la structure d'événement.

	NkFileChangeEvent::NkFileChangeEvent()
		: Type(NkFileChangeType::NK_FileChangeType_Modified), Path(), OldPath(), Timestamp(0) {
		// Initialisation par défaut : événement de type MODIFIED avec valeurs neutres
		// Timestamp à 0 signifie "non initialisé" pour le consommateur
	}

	NkFileChangeEvent::NkFileChangeEvent(NkFileChangeType type, const char *path)
		: Type(type), Path(path ? path : ""), OldPath(), Timestamp(static_cast<nk_int64>(time(nullptr))) {
		// Construction avec type et chemin fournis
		// Gestion défensive : si path est null, utiliser chaîne vide
		// Timestamp capturé au moment de la construction de l'événement
	}

	// =============================================================================
	//  Implémentation : Constructeurs / Destructeur de NkFileWatcher
	// =============================================================================
	// Initialisation sécurisée des membres avec valeurs par défaut.

	NkFileWatcher::NkFileWatcher()
		: mHandle(nullptr), mPath(), mCallback(nullptr), mIsWatching(false), mRecursive(false), mThread(nullptr) {
		// Constructeur par défaut : tous les membres à l'état neutre
		// Prêt pour configuration ultérieure via SetPath/SetCallback
	}

	NkFileWatcher::NkFileWatcher(const char *path, NkFileWatcherCallback *callback, bool recursive)
		: mHandle(nullptr), mPath(path ? path : ""), mCallback(callback), mIsWatching(false), mRecursive(recursive),
		  mThread(nullptr) {
		// Constructeur paramétré avec gestion null défensive pour path
		// Surveillance non démarrée : appel explicite à Start() requis
	}

	NkFileWatcher::NkFileWatcher(const NkPath &path, NkFileWatcherCallback *callback, bool recursive)
		: mHandle(nullptr), mPath(path.ToString()), mCallback(callback), mIsWatching(false), mRecursive(recursive),
		  mThread(nullptr) {
		// Constructeur avec NkPath : conversion explicite vers NkString interne
		// Maintient la cohérence du format de chemin normalisé
	}

	NkFileWatcher::~NkFileWatcher() {
		// Destructeur : garantie de libération des ressources
		// Stop() est idempotent : sûr d'appeler même si déjà arrêté
		Stop();
	}

// =============================================================================
//  Implémentation Windows : Thread de surveillance
// =============================================================================
#ifdef _WIN32

	void *NkFileWatcher::ThreadProc(void *param) {
		// Fonction d'entrée statique pour compatibilité avec _beginthread
		// Cast sécurisé vers l'instance et délégation à WatchThread()
		NkFileWatcher *watcher = static_cast<NkFileWatcher *>(param);
		watcher->WatchThread();
		return nullptr;
	}

	void NkFileWatcher::WatchThread() {
		// Ouverture du handle sur le répertoire à surveiller
		// FILE_FLAG_BACKUP_SEMANTICS requis pour ouvrir un répertoire
		// FILE_FLAG_OVERLAPPED pour opérations asynchrones
		// (22/10) API LARGE (NkFsLarge.h) : un dossier accentue (« Été 2026 ») ne s'ouvrait pas en ANSI, et rien
		// n'etait surveille, sans un mot
		const NkFsLarge l(mPath.CStr());
		HANDLE hDir =
			l.ok ? CreateFileW(l.w, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
							   OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL)
				 : INVALID_HANDLE_VALUE;

		// Gestion d'erreur : retour silencieux si ouverture échoue
		if (hDir == INVALID_HANDLE_VALUE) {
			return;
		}

		// Configuration du buffer pour recevoir les notifications
		// Taille de 4Ko suffisante pour la majorité des batches d'événements
		const DWORD BUFFER_SIZE = 4096;
		char buffer[BUFFER_SIZE];
		DWORD bytesReturned = 0;

		// Configuration de la structure OVERLAPPED pour I/O asynchrone
		OVERLAPPED overlapped = {};
		overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

		// CORRIGÉ 25/12/2026 : OldPath n'était jamais renseigné. Windows rend deux notifications pour un renommage
		// (l'ancien nom, puis le nouveau) : on retient l'ancien chemin, et le nouveau nom le porte dans OldPath.
		// Les deux événements restent émis, comme avant : le changement ne fait qu'ajouter OldPath.
		NkString pendingOldPath;

		// Boucle principale de surveillance : tant que mIsWatching est true
		while (mIsWatching) {
			// Lancement de la lecture asynchrone des changements
			BOOL success = ReadDirectoryChangesW(hDir, buffer, BUFFER_SIZE, mRecursive ? TRUE : FALSE,
												 FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
													 FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_SIZE |
													 FILE_NOTIFY_CHANGE_LAST_WRITE,
												 &bytesReturned, &overlapped, NULL);

			// Sortie silencieuse en cas d'échec de la requête
			if (!success) {
				break;
			}

			// Attente du signal de complétion avec timeout de 100 ms.
			// Permet de verifier mIsWatching frequemment pour un arret rapide
			// (ancien timeout 1000ms causait ~800ms de delai au shutdown).
			DWORD waitResult = WaitForSingleObject(overlapped.hEvent, 100);
			if (waitResult == WAIT_OBJECT_0) {
				// Récupération du résultat de l'opération asynchrone
				GetOverlappedResult(hDir, &overlapped, &bytesReturned, FALSE);

				// Traitement des événements si des données sont disponibles
				if (bytesReturned > 0 && mCallback) {
					// Parcours de la liste chaînée d'événements FILE_NOTIFY_INFORMATION
					FILE_NOTIFY_INFORMATION *info = reinterpret_cast<FILE_NOTIFY_INFORMATION *>(buffer);

					while (true) {
						// Buffer temporaire pour conversion UTF-16 → UTF-8
						char filename[MAX_PATH] = {};

						// Conversion du nom de fichier depuis WCHAR* vers char*
						WideCharToMultiByte(CP_UTF8, 0, info->FileName,
											info->FileNameLength / static_cast<int>(sizeof(WCHAR)), filename, MAX_PATH,
											NULL, NULL);

						// Construction de l'événement à notifier
						NkFileChangeEvent event;
						event.Path = (NkPath(mPath.CStr()) / filename).ToString();
						event.Timestamp = static_cast<nk_int64>(time(nullptr));

						// Mapping des actions Windows vers NkFileChangeType
						switch (info->Action) {
							case FILE_ACTION_ADDED:
								event.Type = NkFileChangeType::NK_FileChangeType_Created;
								break;
							case FILE_ACTION_REMOVED:
								event.Type = NkFileChangeType::NK_FileChangeType_Deleted;
								break;
							case FILE_ACTION_MODIFIED:
								event.Type = NkFileChangeType::NK_FileChangeType_Modified;
								break;
							case FILE_ACTION_RENAMED_OLD_NAME:
								event.Type = NkFileChangeType::NK_FileChangeType_Renamed;
								pendingOldPath = event.Path;
								break;
							case FILE_ACTION_RENAMED_NEW_NAME:
								event.Type = NkFileChangeType::NK_FileChangeType_Renamed;
								event.OldPath = pendingOldPath;
								pendingOldPath = NkString();
								break;
							default:
								event.Type = NkFileChangeType::NK_FileChangeType_Modified;
								break;
						}

						// Notification du callback utilisateur
						mCallback->OnFileChanged(event);

						// Avance vers le prochain événement dans la liste chaînée
						if (info->NextEntryOffset == 0) {
							break;
						}

						info = reinterpret_cast<FILE_NOTIFY_INFORMATION *>(reinterpret_cast<char *>(info) +
																		   info->NextEntryOffset);
					}
				}

				// Réinitialisation de l'événement pour la prochaine itération
				ResetEvent(overlapped.hEvent);
			}
		}

		// Nettoyage des ressources Windows : événement et handle de répertoire
		CloseHandle(overlapped.hEvent);
		CloseHandle(hDir);
	}

#elif defined(__APPLE__)

	// =====================================================================
	//  Implémentation Apple (macOS/iOS) : kqueue + diff de snapshot
	// =====================================================================

	void *NkFileWatcher::ThreadProc(void *param) {
		NkFileWatcher *watcher = static_cast<NkFileWatcher *>(param);
		watcher->WatchThread();
		return nullptr;
	}

	void NkFileWatcher::WatchThread() {
		// Snapshot initial du repertoire : nom -> mtime (secondes).
		auto snapshot = [this](std::map<std::string, long> &out) {
			out.clear();
			DIR *d = ::opendir(mPath.CStr());
			if (!d)
				return;
			struct dirent *e;
			while ((e = ::readdir(d)) != nullptr) {
				if (e->d_name[0] == '.' && (e->d_name[1] == '\0' || (e->d_name[1] == '.' && e->d_name[2] == '\0'))) {
					continue; // ignorer "." et ".."
				}
				struct stat st;
				NkString full = (NkPath(mPath.CStr()) / e->d_name).ToString();
				if (::stat(full.CStr(), &st) == 0) {
					out[e->d_name] = static_cast<long>(st.st_mtime);
				} else {
					out[e->d_name] = 0;
				}
			}
			::closedir(d);
		};

		// Ouvre le repertoire en mode "evenement seul" et l'enregistre.
		int dirFd = ::open(mPath.CStr(), O_EVTONLY);
		if (dirFd < 0)
			return;

		int kq = ::kqueue();
		if (kq < 0) {
			::close(dirFd);
			return;
		}

		struct kevent change;
		EV_SET(&change, dirFd, EVFILT_VNODE, EV_ADD | EV_CLEAR, NOTE_WRITE | NOTE_DELETE | NOTE_RENAME | NOTE_ATTRIB, 0,
			   nullptr);

		std::map<std::string, long> prev;
		snapshot(prev);

		auto emit = [this](const NkString &name, NkFileChangeType type) {
			if (!mCallback)
				return;
			NkFileChangeEvent ev;
			ev.Path = (NkPath(mPath.CStr()) / name.CStr()).ToString();
			ev.Timestamp = static_cast<nk_int64>(time(nullptr));
			ev.Type = type;
			mCallback->OnFileChanged(ev);
		};

		while (mIsWatching) {
			struct timespec tmo;
			tmo.tv_sec = 0;
			tmo.tv_nsec = 100 * 1000 * 1000; // 100ms
			struct kevent event;
			int n = ::kevent(kq, &change, 1, &event, 1, &tmo);
			if (n < 0) {
				if (errno == EINTR)
					continue;
				break;
			}
			if (n == 0)
				continue; // timeout : re-verifie mIsWatching

			// Le repertoire a change : on diffe le snapshot pour savoir quoi.
			std::map<std::string, long> cur;
			snapshot(cur);

			for (auto &kv : cur) {
				auto it = prev.find(kv.first);
				if (it == prev.end()) {
					emit(NkString(kv.first.c_str()), NkFileChangeType::NK_FileChangeType_Created);
				} else if (it->second != kv.second) {
					emit(NkString(kv.first.c_str()), NkFileChangeType::NK_FileChangeType_Modified);
				}
			}
			for (auto &kv : prev) {
				if (cur.find(kv.first) == cur.end()) {
					emit(NkString(kv.first.c_str()), NkFileChangeType::NK_FileChangeType_Deleted);
				}
			}
			prev.swap(cur);
		}

		::close(kq);
		::close(dirFd);
	}

#elif !defined(__EMSCRIPTEN__)

	// =====================================================================
	//  Implémentation Linux/POSIX : Thread de surveillance avec inotify
	// =====================================================================

	void *NkFileWatcher::ThreadProc(void *param) {
		// Fonction d'entrée statique pour compatibilité avec pthread_create
		// Cast sécurisé vers l'instance et délégation à WatchThread()
		NkFileWatcher *watcher = static_cast<NkFileWatcher *>(param);
		watcher->WatchThread();
		return nullptr;
	}

	// CORRIGE 25/12/2026 (banc WSL) : le fil Linux surveille aussi les sous-dossiers quand la surveillance est
	// recursive, renseigne OldPath, et dit a Start() si le dossier a pu etre ouvert (via mHandle : 1 = ouvert, 2 =
	// refuse). L'ancienne version est gardee ci-dessous, entre #if 0 et #endif.
	namespace {
		// Un watch inotify et le dossier qu'il surveille : le nom d'un evenement est relatif a ce dossier.
		struct NkInotifyDir {
				int Wd;
				NkString Path;
		};

		const NkInotifyDir *NkInotifyFind(const NkVector<NkInotifyDir> &dirs, int wd) {
			for (size_t i = 0; i < dirs.Size(); ++i) {
				if (dirs[i].Wd == wd) {
					return &dirs[i];
				}
			}
			return nullptr;
		}

		// Pose un watch sur `dir` et, si `recursive`, sur tous ses sous-dossiers.
		void NkInotifyAddTree(int fd, uint32_t mask, const NkString &dir, bool recursive,
							  NkVector<NkInotifyDir> &dirs) {
			int wd = inotify_add_watch(fd, dir.CStr(), mask);
			if (wd < 0) {
				return;
			}
			if (!NkInotifyFind(dirs, wd)) {
				NkInotifyDir entry;
				entry.Wd = wd;
				entry.Path = dir;
				dirs.PushBack(entry);
			}
			if (!recursive) {
				return;
			}
			DIR *handle = opendir(dir.CStr());
			if (!handle) {
				return;
			}
			struct dirent *item;
			while ((item = readdir(handle)) != nullptr) {
				if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0) {
					continue;
				}
				NkString child = (NkPath(dir.CStr()) / item->d_name).ToString();
				struct stat st;
				if (lstat(child.CStr(), &st) == 0 && S_ISDIR(st.st_mode)) {
					NkInotifyAddTree(fd, mask, child, true, dirs);
				}
			}
			closedir(handle);
		}
	} // namespace

	void NkFileWatcher::WatchThread() {
		const uint32_t mask = IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB;
		void *const opened = reinterpret_cast<void *>(static_cast<size_t>(1));
		void *const refuse = reinterpret_cast<void *>(static_cast<size_t>(2));

		int fd = inotify_init();
		if (fd < 0) {
			__atomic_store_n(&mHandle, refuse, __ATOMIC_RELEASE);
			return;
		}

		NkVector<NkInotifyDir> dirs;
		NkInotifyAddTree(fd, mask, mPath, mRecursive, dirs);
		if (dirs.Size() == 0) {
			close(fd);
			__atomic_store_n(&mHandle, refuse, __ATOMIC_RELEASE);
			return;
		}
		__atomic_store_n(&mHandle, opened, __ATOMIC_RELEASE);

		const size_t eventSize = sizeof(struct inotify_event);
		const size_t bufferLen = 1024 * (eventSize + 16);
		char buffer[1024 * (sizeof(struct inotify_event) + 16)];

		// Renommage en deux temps : inotify donne le meme cookie a IN_MOVED_FROM (ancien nom) et IN_MOVED_TO (nouveau)
		uint32_t pendingMoveCookie = 0;
		NkString pendingMoveFrom;

		while (mIsWatching) {
			fd_set fds;
			FD_ZERO(&fds);
			FD_SET(fd, &fds);
			// Delai de 100 ms pour verifier mIsWatching souvent
			struct timeval tv;
			tv.tv_sec = 0;
			tv.tv_usec = 100 * 1000;
			int ret = select(fd + 1, &fds, NULL, NULL, &tv);
			if (ret < 0) {
				if (errno == EINTR) {
					continue;
				}
				break;
			}
			if (ret == 0) {
				continue;
			}
			ssize_t length = read(fd, buffer, bufferLen);
			if (length < 0) {
				break;
			}
			if (!mCallback) {
				continue;
			}

			size_t i = 0;
			while (i < static_cast<size_t>(length)) {
				struct inotify_event *event = reinterpret_cast<struct inotify_event *>(&buffer[i]);
				const NkInotifyDir *where = NkInotifyFind(dirs, event->wd);
				if (event->len > 0 && where) {
					NkFileChangeEvent changeEvent;
					changeEvent.Path = (NkPath(where->Path.CStr()) / event->name).ToString();
					changeEvent.Timestamp = static_cast<nk_int64>(time(nullptr));

					if (event->mask & IN_CREATE) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Created;
					} else if (event->mask & IN_DELETE) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Deleted;
					} else if (event->mask & IN_MODIFY) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Modified;
					} else if (event->mask & (IN_MOVED_FROM | IN_MOVED_TO)) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Renamed;
						if (event->mask & IN_MOVED_FROM) {
							pendingMoveCookie = event->cookie;
							pendingMoveFrom = changeEvent.Path;
						} else if (pendingMoveCookie != 0 && pendingMoveCookie == event->cookie) {
							changeEvent.OldPath = pendingMoveFrom;
							pendingMoveCookie = 0;
							pendingMoveFrom = NkString();
						}
					} else if (event->mask & IN_ATTRIB) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Attribute_Changed;
					} else {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Modified;
					}

					// Recursif : un sous-dossier apparu (cree ou deplace ici) est surveille a son tour
					if (mRecursive && (event->mask & IN_ISDIR) && (event->mask & (IN_CREATE | IN_MOVED_TO))) {
						NkInotifyAddTree(fd, mask, changeEvent.Path, true, dirs);
					}

					mCallback->OnFileChanged(changeEvent);
				}
				i += eventSize + event->len;
			}
		}

		for (size_t k = 0; k < dirs.Size(); ++k) {
			inotify_rm_watch(fd, dirs[k].Wd);
		}
		close(fd);
	}

	// Ancienne version (un seul dossier, jamais recursive, OldPath absent, echec d'ouverture silencieux) :
#if 0
	void NkFileWatcher::WatchThread() {
		// Initialisation du descripteur inotify
		int fd = inotify_init();
		if (fd < 0) {
			// Échec d'initialisation : retour silencieux
			return;
		}

		// Masque d'événements à surveiller : création, suppression, modification, etc.
		const uint32_t mask = IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB;

		// Ajout du watch sur le chemin configuré
		int wd = inotify_add_watch(fd, mPath.CStr(), mask);
		if (wd < 0) {
			// Nettoyage en cas d'échec d'ajout du watch
			close(fd);
			return;
		}

		// Configuration du buffer de réception des événements inotify
		// Taille calculée pour contenir plusieurs événements batchés
		const size_t eventSize = sizeof(struct inotify_event);
		const size_t bufferLen = 1024 * (eventSize + 16);
		char buffer[1024 * (sizeof(struct inotify_event) + 16)];

		// Voie Linux/inotify de OldPath : non eprouvee ici, a faire avec un banc WSL (retiree du code actif).
		// // Renommage en deux temps (voir plus bas) : le cookie et le chemin de l'ancien nom
		// uint32_t pendingMoveCookie = 0;
		// NkString pendingMoveFrom;

		// Boucle principale de surveillance avec polling via select()
		while (mIsWatching) {
			// Configuration de fd_set pour select()
			fd_set fds;
			FD_ZERO(&fds);
			FD_SET(fd, &fds);

			// Timeout de 100ms pour verification rapide de mIsWatching
			// (ancien 1s causait ~800ms de delai au shutdown).
			struct timeval tv;
			tv.tv_sec = 0;
			tv.tv_usec = 100 * 1000;

			// Appel bloquant avec timeout sur le descripteur inotify
			int ret = select(fd + 1, &fds, NULL, NULL, &tv);

			// Gestion des erreurs de select()
			if (ret < 0) {
				// Interruption par signal : continuer la boucle
				if (errno == EINTR) {
					continue;
				}
				// Autre erreur : sortie de la boucle
				break;
			}

			// Timeout expiré : pas d'événement, continuer la boucle
			if (ret == 0) {
				continue;
			}

			// Lecture des événements disponibles sur le descripteur
			ssize_t length = read(fd, buffer, bufferLen);
			if (length < 0) {
				// Erreur de lecture : sortie de la boucle
				break;
			}

			// Vérification de la présence d'un callback avant traitement
			if (!mCallback) {
				continue;
			}

			// Parcours des événements dans le buffer
			size_t i = 0;
			while (i < static_cast<size_t>(length)) {
				// Accès à la structure inotify_event courante
				struct inotify_event *event = reinterpret_cast<struct inotify_event *>(&buffer[i]);

				// Traitement uniquement si un nom de fichier est présent
				if (event->len > 0) {
					// Construction de l'événement à notifier
					NkFileChangeEvent changeEvent;
					changeEvent.Path = (NkPath(mPath.CStr()) / event->name).ToString();
					changeEvent.Timestamp = static_cast<nk_int64>(time(nullptr));

					// Mapping des masks inotify vers NkFileChangeType
					if (event->mask & IN_CREATE) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Created;
					} else if (event->mask & IN_DELETE) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Deleted;
					} else if (event->mask & IN_MODIFY) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Modified;
					} else if (event->mask & (IN_MOVED_FROM | IN_MOVED_TO)) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Renamed;
						// Voie Linux/inotify de OldPath : non eprouvee ici, a faire avec un banc WSL (retiree du code actif).
						// // CORRIGÉ 25/12/2026 : OldPath renseigné. inotify donne le même `cookie` à IN_MOVED_FROM
						// // (ancien nom) et IN_MOVED_TO (nouveau) : on retient l'ancien, et le nouveau le porte.
						// // (Non éprouvé sur cette machine : le banc OldPath tourne sous Windows.)
						// if (event->mask & IN_MOVED_FROM) {
						// pendingMoveCookie = event->cookie;
						// pendingMoveFrom = changeEvent.Path;
						// } else if (pendingMoveCookie != 0 && pendingMoveCookie == event->cookie) {
						// changeEvent.OldPath = pendingMoveFrom;
						// pendingMoveCookie = 0;
						// pendingMoveFrom = NkString();
						// }
					} else if (event->mask & IN_ATTRIB) {
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Attribute_Changed;
					} else {
						// Fallback pour événements non catégorisés
						changeEvent.Type = NkFileChangeType::NK_FileChangeType_Modified;
					}

					// Notification du callback utilisateur
					mCallback->OnFileChanged(changeEvent);
				}

				// Avance vers le prochain événement dans le buffer
				i += eventSize + event->len;
			}
		}

		// Nettoyage des ressources POSIX : retrait du watch et fermeture du fd
		inotify_rm_watch(fd, wd);
		close(fd);
	}

#endif // ancienne version

#endif // !defined(__EMSCRIPTEN__) && !defined(_WIN32)

	// =============================================================================
	//  Implémentation : Méthodes de contrôle du cycle de vie
	// =============================================================================

	bool NkFileWatcher::Start() {
		// Guard : retour immédiat si déjà en cours de surveillance
		if (mIsWatching) {
			return true;
		}

		// Validation des prérequis : chemin non vide et callback valide
		if (mPath.Empty() || !mCallback) {
			return false;
		}

		// Mise à jour de l'état avant création du thread
		mIsWatching = true;
		mHandle = nullptr; // verdict du fil (Linux) : voir WatchThread

// Création du thread plateforme-specific
#ifdef _WIN32
		// CORRIGE 25/12/2026 : on ouvre le dossier ICI avant de lancer le fil. Avant : si l'ouverture echouait dans le
		// fil, il se terminait en silence alors que Start() avait rendu true et que IsWatching() restait true.
		{
			const NkFsLarge probe(mPath.CStr());
			HANDLE hProbe = probe.ok ? CreateFileW(probe.w, FILE_LIST_DIRECTORY,
												   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
												   OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL)
									 : INVALID_HANDLE_VALUE;
			if (hProbe == INVALID_HANDLE_VALUE) {
				mIsWatching = false;
				return false;
			}
			CloseHandle(hProbe);
		}
		// Windows : utilisation de _beginthread pour gestion CRT correcte
		mThread = reinterpret_cast<void *>(_beginthread(reinterpret_cast<void (*)(void *)>(ThreadProc), 0, this));
#elif defined(__EMSCRIPTEN__)
		// Web : pas de thread natif, retour de succès simulé
		mThread = nullptr;
		return true;
#else
		// POSIX (Linux inotify + Apple kqueue) : création de thread pthread
		pthread_t *thread = new pthread_t;

		if (pthread_create(thread, NULL, ThreadProc, this) == 0) {
			// Succès : stockage du handle de thread
			mThread = thread;
#if defined(__linux__)
			// CORRIGE 25/12/2026 : Start() attend le verdict du fil (le dossier a-t-il pu etre ouvert ?).
			// Avant : true meme quand le dossier n'existait pas, puis le fil se terminait en silence.
			void *state = nullptr;
			for (int i = 0; i < 2000; ++i) {
				state = __atomic_load_n(&mHandle, __ATOMIC_ACQUIRE);
				if (state) {
					break;
				}
				usleep(1000);
			}
			if (state != reinterpret_cast<void *>(static_cast<size_t>(1))) {
				mIsWatching = false;
				pthread_join(*thread, NULL);
				delete thread;
				mThread = nullptr;
				return false;
			}
#endif
		} else {
			// Échec : nettoyage et retour d'erreur
			delete thread;
			mIsWatching = false;
			return false;
		}
#endif

		// Retour du statut de démarrage
		return true;
	}

	void NkFileWatcher::Stop() {
		// Guard : retour immédiat si pas en cours de surveillance
		if (!mIsWatching) {
			return;
		}

		// Mise à jour de l'état pour signaler l'arrêt au thread
		mIsWatching = false;

		// Guard : rien à faire si pas de thread actif
		if (!mThread) {
			return;
		}

// Attente et nettoyage du thread plateforme-specific
#ifdef _WIN32
		// Windows : attente de fin puis fermeture du handle
		WaitForSingleObject(mThread, INFINITE);
		CloseHandle(mThread);
#elif !defined(__EMSCRIPTEN__)
		// POSIX (Linux + Apple) : join du thread puis libération mémoire
		pthread_t *thread = static_cast<pthread_t *>(mThread);
		pthread_join(*thread, NULL);
		delete thread;
#endif

		// Réinitialisation du handle de thread
		mThread = nullptr;
	}

	bool NkFileWatcher::IsWatching() const {
		// Accès en lecture seule à l'état de surveillance
		return mIsWatching;
	}

	// =============================================================================
	//  Implémentation : Méthodes de configuration
	// =============================================================================

	void NkFileWatcher::SetPath(const char *path) {
		// Sauvegarde de l'état courant pour restauration si nécessaire
		const bool wasWatching = mIsWatching;

		// Arrêt temporaire si surveillance active
		if (wasWatching) {
			Stop();
		}

		// Mise à jour du chemin avec gestion null défensive
		mPath = (path ? path : "");

		// Redémarrage si la surveillance était active
		if (wasWatching) {
			Start();
		}
	}

	void NkFileWatcher::SetPath(const NkPath &path) {
		// Délégation à la version C-string pour éviter la duplication de code
		SetPath(path.CStr());
	}

	void NkFileWatcher::SetCallback(NkFileWatcherCallback *callback) {
		// Assignation directe du pointeur de callback
		mCallback = callback;
	}

	void NkFileWatcher::SetRecursive(bool recursive) {
		// Sauvegarde de l'état courant pour restauration si nécessaire
		const bool wasWatching = mIsWatching;

		// Arrêt temporaire si surveillance active
		if (wasWatching) {
			Stop();
		}

		// Mise à jour du flag de récursivité
		mRecursive = recursive;

		// Redémarrage si la surveillance était active
		if (wasWatching) {
			Start();
		}
	}

	const NkString &NkFileWatcher::GetPath() const {
		// Accès en lecture seule au chemin interne
		return mPath;
	}

	bool NkFileWatcher::IsRecursive() const {
		// Accès en lecture seule au flag de récursivité
		return mRecursive;
	}

} // namespace nkentseu

// =============================================================================
// NOTES D'IMPLÉMENTATION
// =============================================================================
/*
	Gestion des threads :
	--------------------
	- Windows : _beginthread pour gestion correcte du CRT (vs CreateThread)
	- POSIX : pthread_create avec allocation dynamique du pthread_t
	- Le thread est joint dans Stop() : appel bloquant mais nécessaire pour cleanup

	Buffer et performance :
	----------------------
	- Windows : buffer de 4Ko pour ReadDirectoryChangesW, suffisant pour la majorité des cas
	- Linux : buffer calculé dynamiquement pour contenir plusieurs événements inotify
	- Les événements sont batchés par l'OS : traitement en boucle dans WatchThread()

	Encodage et chemins :
	--------------------
	- Windows : ReadDirectoryChangesW retourne UTF-16, conversion vers UTF-8 via WideCharToMultiByte
	- Linux : chemins déjà en encodage système (généralement UTF-8), pas de conversion nécessaire
	- Interne : tous les chemins stockés en UTF-8 via NkString pour cohérence cross-platform

	Gestion d'erreurs :
	------------------
	- Échecs d'API natives : retour silencieux depuis WatchThread(), Start() retourne false
	- Callback null : vérifié avant invocation, évite les crashes
	- Chemin invalide : vérifié dans Start(), pas de tentative de surveillance

	Fallback Web/EMSCRIPTEN :
	------------------------
	- Pas d'API native de file watching dans les navigateurs
	- Start() retourne true mais WatchThread() n'est jamais appelé
	- Alternative : utiliser des WebSockets ou polling HTTP côté application

	Thread-safety du callback :
	--------------------------
	- OnFileChanged() est appelé depuis le thread de surveillance
	- L'implémentation utilisateur doit être thread-safe ou utiliser une file de messages
	- Éviter les allocations dynamiques ou opérations bloquantes dans le callback

	Extensions futures possibles :
	-----------------------------
	- Support des chemins UNC Windows (\\server\share)
	- Filtrage par pattern/glob au niveau du watcher pour réduire le bruit
	- Priorité d'événements pour traitement différencié (ex: .shader > .txt)
	- Statistiques de surveillance : nombre d'événements, latence moyenne, etc.
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================