// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFile.h
// =============================================================================
// Description :
//   Opérations de lecture/écriture de fichiers avec RAII.
//
// Caractéristiques :
//  - Le fichier est automatiquement fermé à la destruction de l'objet (RAII)
//  - Aucune dépendance STL (fstream/string) dans l'API publique
//  - Gestion des modes d'ouverture via flags bitmask (NkFileMode)
//  - Support binaire et texte avec conversion automatique des newlines
//  - Utilitaires statiques pour les opérations courantes (Copy, Delete, etc.)
//
// Règles d'application des macros :
//  - NKENTSEU_FILESYSTEM_CLASS_EXPORT sur la classe uniquement
//  - PAS de NKENTSEU_FILESYSTEM_API sur les méthodes (l'export de classe suffit)
//  - PAS de macro sur les fonctions inline définies dans le header
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Date     : 2024-2026
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

/**
 * @file NkFile.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Opérations de lecture/écriture de fichiers avec RAII.
 * @ingroup NKFileSystem
 */

#pragma once

#ifndef NKENTSEU_FILESYSTEM_NKFILE_H
#define NKENTSEU_FILESYSTEM_NKFILE_H

// -------------------------------------------------------------------------
// SECTION 1 : EN-TÊTES ET DÉPENDANCES
// -------------------------------------------------------------------------
// Inclusion de l'API d'export NKFileSystem (remplace l'ancien NkFileSystemExport.h)
// Inclusion des types de base NKCore, conteneurs, et NkPath pour la gestion des chemins

#include "NKFileSystem/NkFileSystemApi.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKFileSystem/NkPath.h"

// -------------------------------------------------------------------------
// SECTION 2 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------
// Toutes les déclarations du module NKFileSystem résident dans le namespace nkentseu.

namespace nkentseu {

	// =====================================================================
	// SOUS-SECTION 2.1 : Enum NkFileMode — Flags d'ouverture de fichier
	// =====================================================================
	/**
	 * @enum NkFileMode
	 * @brief Mode d'ouverture d'un fichier : combinaison de flags d'accès, de comportement
	 *        et de format, équivalente aux modes de `fopen` (« r », « wb+ », ...).
	 *        Se combine avec `|` et se teste avec NkHasFlag().
	 */
	enum class NkFileMode : uint32 {
		NK_FileMode_None = 0, ///< Aucun mode (valeur par défaut)

		// -------------------------------------------------------------
		// Flags d'accès
		// -------------------------------------------------------------
		NK_FileMode_Read = 1 << 0,	///< Mode lecture seule : "r"
		NK_FileMode_Write = 1 << 1, ///< Mode écriture seule : "w"

		// -------------------------------------------------------------
		// Flags de comportement
		// -------------------------------------------------------------
		NK_FileMode_Append = 1 << 2,   ///< Mode ajout en fin de fichier : "a"
		NK_FileMode_Truncate = 1 << 3, ///< Tronquer le fichier à l'ouverture

		// -------------------------------------------------------------
		// Flags de format
		// -------------------------------------------------------------
		NK_FileMode_Binary = 1 << 4, ///< Mode binaire (pas de conversion newline) : "b"

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Lecture seule
		// -------------------------------------------------------------
		NK_FileMode_Read_Binary = NK_FileMode_Read | NK_FileMode_Binary, ///< Lecture binaire : "rb"

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Écriture (overwrite)
		// -------------------------------------------------------------
		NK_FileMode_Write_Binary = NK_FileMode_Write | NK_FileMode_Binary, ///< Écriture binaire (truncate) : "wb"

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Ajout (append)
		// -------------------------------------------------------------
		NK_FileMode_Append_Binary = NK_FileMode_Append | NK_FileMode_Binary, ///< Ajout binaire : "ab"

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Lecture + Écriture
		// -------------------------------------------------------------
		NK_FileMode_Read_Write = NK_FileMode_Read | NK_FileMode_Write, ///< Lecture/écriture sans truncate : "r+"
		NK_FileMode_Read_Write_Binary =
			NK_FileMode_Read_Write | NK_FileMode_Binary, ///< Lecture/écriture binaire : "rb+"

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Écriture + Lecture (truncate)
		// -------------------------------------------------------------
		NK_FileMode_Write_Read =
			NK_FileMode_Write | NK_FileMode_Read, ///< Même valeur que NK_FileMode_Read_Write : "r+", SANS troncature
												  ///< (ajouter NK_FileMode_Truncate pour obtenir "w+")
		NK_FileMode_Write_Read_Binary =
			NK_FileMode_Write_Read | NK_FileMode_Binary, ///< Même valeur que NK_FileMode_Read_Write_Binary : "rb+",
														 ///< SANS troncature (ajouter NK_FileMode_Truncate pour "wb+")

		// -------------------------------------------------------------
		// Combinaisons prédéfinies — Lecture + Ajout
		// -------------------------------------------------------------
		NK_FileMode_Read_Append = NK_FileMode_Read | NK_FileMode_Append, ///< Lecture avec ajout en fin : "a+"
		NK_FileMode_Read_Append_Binary =
			NK_FileMode_Read | NK_FileMode_Append | NK_FileMode_Binary ///< Lecture/ajout binaire : "ab+"
	};

	/**
	 * @typedef NkFileModeFlags
	 * @brief Alias de NkFileMode, nommé pour les combinaisons de flags (opérations bit à bit).
	 */
	using NkFileModeFlags = NkFileMode;

	/**
	 * @fn operator|
	 * @brief Combine deux modes d'ouverture (OU bit à bit).
	 * @param a Premier mode
	 * @param b Second mode
	 * @return Le mode portant les flags de `a` et de `b`
	 */
	inline NkFileModeFlags operator|(NkFileModeFlags a, NkFileModeFlags b) {
		return static_cast<NkFileModeFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
	}

	/**
	 * @fn operator&
	 * @brief Isole les flags communs à deux modes (ET bit à bit), pour tester un flag.
	 * @param a Premier mode
	 * @param b Second mode
	 * @return Le mode portant les seuls flags présents dans `a` ET dans `b`
	 */
	inline NkFileModeFlags operator&(NkFileModeFlags a, NkFileModeFlags b) {
		return static_cast<NkFileModeFlags>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
	}

	/**
	 * @fn NkHasFlag
	 * @brief Vérifie si un flag est présent dans une valeur de mode.
	 * @param value Valeur de mode à tester
	 * @param flag Flag à rechercher
	 * @return true si le flag est présent, false sinon
	 */
	inline bool NkHasFlag(NkFileModeFlags value, NkFileModeFlags flag) {
		return (value & flag) != NkFileModeFlags::NK_FileMode_None;
	}

	// =====================================================================
	// SOUS-SECTION 2.2 : Enum NkSeekOrigin — Origines de recherche
	// =====================================================================
	/**
	 * @enum NkSeekOrigin
	 * @brief Point de référence d'un déplacement de la position de lecture/écriture (Seek()).
	 */
	enum class NkSeekOrigin {
		NK_SeekOrigin_Begin,   ///< Début du fichier (équivalent à SEEK_SET)
		NK_SeekOrigin_Current, ///< Position courante (équivalent à SEEK_CUR)
		NK_SeekOrigin_End	   ///< Fin du fichier (équivalent à SEEK_END)
	};

	// =====================================================================
	// SOUS-SECTION 2.3 : Classe NkFile — Gestion RAII des fichiers
	// =====================================================================
	/**
	 * @class NkFile
	 * @brief Fichier ouvert, en lecture et/ou écriture, avec des fonctions statiques pour
	 *        les opérations « d'un coup » (existence, copie, lecture complète, ...).
	 *        Possède un descripteur opaque (FILE*, ou AAsset* sur Android) : le destructeur
	 *        appelle Close(). Non copiable ; déplaçable (la source est alors fermée).
	 *        Une instance se manipule depuis un seul fil à la fois ; les fonctions statiques
	 *        sont appelables depuis n'importe quel fil. Chemins en UTF-8.
	 */
	class NKENTSEU_FILESYSTEM_CLASS_EXPORT NkFile {
		private:
			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.1 : Membres privés
			// -------------------------------------------------------------
			// État interne du fichier : handle opaque, chemin, mode, statut.

			void *mHandle;	  ///< Descripteur opaque (FILE* ou AAsset*)
			NkPath mPath;	  ///< Chemin associé au fichier ouvert
			NkFileMode mMode; ///< Mode d'ouverture actuel
			bool mIsOpen;	  ///< État d'ouverture : true si fichier ouvert
			bool mIsAsset;	  ///< true si mHandle pointe sur un AAsset Android (lecture seule)

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.2 : Méthodes privées
			// -------------------------------------------------------------
			// Helpers internes pour la gestion du fichier.

			/**
			 * @brief Retourne la chaîne de mode C correspondant à mMode.
			 * @return Chaîne compatible fopen : "rb", "w+", "ab", etc.
			 * @note Retourne "" pour les combinaisons invalides
			 */
			const char *GetModeString() const;

		public:
			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.3 : Constructeurs / Destructeur
			// -------------------------------------------------------------
			// Gestion du cycle de vie avec politique RAII.

			/**
			 * @brief Constructeur par défaut : fichier non ouvert.
			 */
			NkFile();

			/**
			 * @brief Constructeur avec ouverture immédiate depuis C-string.
			 * @param path Chemin du fichier en format C-string
			 * @param mode Mode d'ouverture (défaut : NK_FileMode_Read)
			 * @note Appelle Open() en interne : vérifiez IsOpen() après construction
			 */
			explicit NkFile(const char *path, NkFileMode mode = NkFileMode::NK_FileMode_Read);

			/**
			 * @brief Constructeur avec ouverture immédiate depuis NkPath.
			 * @param path Chemin du fichier en format NkPath
			 * @param mode Mode d'ouverture (défaut : NK_FileMode_Read)
			 * @note Appelle Open() en interne : vérifiez IsOpen() après construction
			 */
			explicit NkFile(const NkPath &path, NkFileMode mode = NkFileMode::NK_FileMode_Read);

			/**
			 * @brief Destructeur : ferme automatiquement le fichier si ouvert (RAII).
			 */
			~NkFile();

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.4 : Copie / Déplacement
			// -------------------------------------------------------------
			// Sémantique de mouvement uniquement : pas de copie pour éviter
			// les doubles fermetures de descripteurs système.

			// Copie désactivée : un fichier ne peut pas être copié (resource unique)
			NkFile(const NkFile &) = delete;
			NkFile &operator=(const NkFile &) = delete;

			/**
			 * @brief Constructeur de déplacement : transfère la propriété du descripteur.
			 * @param other Instance source à déplacer
			 * @note L'instance source est laissée dans un état valide mais vide
			 */
			NkFile(NkFile &&other) noexcept;

			/**
			 * @fn operator=
			 * @brief Opérateur d'affectation par déplacement.
			 * @param other Instance source à déplacer
			 * @return Référence vers cet objet pour chaînage
			 */
			NkFile &operator=(NkFile &&other) noexcept;

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.5 : Ouverture / Fermeture
			// -------------------------------------------------------------
			// Méthodes pour gérer le cycle de vie du descripteur fichier.

			/**
			 * @fn Open
			 * @brief Ouvre un fichier depuis une C-string.
			 * @param path Chemin du fichier en format C-string
			 * @param mode Mode d'ouverture (défaut : NK_FileMode_Read)
			 * @return true si l'ouverture a réussi, false sinon
			 * @note Ferme automatiquement le fichier précédent si déjà ouvert
			 */
			bool Open(const char *path, NkFileMode mode = NkFileMode::NK_FileMode_Read);

			/**
			 * @fn Open
			 * @brief Ouvre un fichier depuis un NkPath.
			 * @param path Chemin du fichier en format NkPath
			 * @param mode Mode d'ouverture (défaut : NK_FileMode_Read)
			 * @return true si l'ouverture a réussi, false sinon
			 */
			bool Open(const NkPath &path, NkFileMode mode = NkFileMode::NK_FileMode_Read);

			/**
			 * @fn Close
			 * @brief Ferme le fichier et libère le descripteur système.
			 * @return false si la fermeture a échoué : les octets encore en tampon n'ont pas pu être écrits (disque
			 *         plein, plage verrouillée, erreur d'entrée-sortie) ; true sinon, y compris déjà fermé.
			 * @note Idempotent : sans effet si le fichier est déjà fermé. Une écriture n'est réussie qu'une fois la
			 *       fermeture réussie : c'est fclose qui vide le tampon.
			 */
			bool Close();
			// void Close(); // jusqu'au 25/12/2026 : le retour de fclose était perdu (WriteAllBytes disait réussie une
			//               // écriture ratée au vidage du tampon)

			/**
			 * @fn IsOpen
			 * @brief Vérifie si le fichier est actuellement ouvert.
			 * @return true si ouvert, false sinon
			 */
			bool IsOpen() const;

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.6 : Lecture
			// -------------------------------------------------------------
			// Méthodes pour lire des données depuis le fichier.

			/**
			 * @fn Read
			 * @brief Lit un bloc de données brutes depuis le fichier.
			 * @param buffer Pointeur vers le buffer de destination
			 * @param size Nombre d'octets à lire
			 * @return Nombre d'octets effectivement lus (peut être < size à EOF)
			 * @note Retourne 0 en cas d'erreur ou si le fichier n'est pas ouvert
			 */
			usize Read(void *buffer, usize size);

			/**
			 * @fn ReadLine
			 * @brief Lit une ligne de texte jusqu'au newline.
			 * @return NkString contenant la ligne lue (sans le newline)
			 * @note Retourne une chaîne vide à EOF ou en cas d'erreur
			 * @note Gère automatiquement les newlines Windows (\r\n) et Unix (\n)
			 * @note Une ligne de plus de 4095 octets est rendue en plusieurs morceaux (tampon interne de 4096)
			 */
			NkString ReadLine();

			/**
			 * @fn ReadAll
			 * @brief Lit l'intégralité du fichier en une seule chaîne.
			 * @return NkString contenant tout le contenu du fichier
			 * @note Alloue un buffer de taille GetSize() : attention aux gros fichiers
			 */
			NkString ReadAll();

			/**
			 * @fn ReadLines
			 * @brief Lit le fichier ligne par ligne dans un vecteur.
			 * @return NkVector<NkString> contenant toutes les lignes
			 * @note Les newlines sont supprimés de chaque ligne retournée
			 */
			NkVector<NkString> ReadLines();

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.7 : Écriture
			// -------------------------------------------------------------
			// Méthodes pour écrire des données dans le fichier.

			/**
			 * @fn Write
			 * @brief Écrit un bloc de données brutes dans le fichier.
			 * @param data Pointeur vers les données à écrire
			 * @param size Nombre d'octets à écrire
			 * @return Nombre d'octets effectivement écrits
			 * @note Retourne 0 en cas d'erreur ou si le fichier n'est pas ouvert
			 */
			usize Write(const void *data, usize size);

			/**
			 * @fn WriteLine
			 * @brief Écrit une ligne de texte avec newline automatique.
			 * @param text Texte à écrire (sans newline)
			 * @return true si l'écriture a réussi, false sinon
			 * @note Ajoute automatiquement '\n' à la fin de la ligne
			 */
			bool WriteLine(const char *text);

			/**
			 * @fn Write
			 * @brief Écrit une chaîne NkString dans le fichier.
			 * @param text Chaîne à écrire
			 * @return true si toute la chaîne a été écrite, false sinon
			 */
			bool Write(const NkString &text);

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.8 : Position du curseur
			// -------------------------------------------------------------
			// Méthodes pour naviguer dans le fichier.

			/**
			 * @fn Tell
			 * @brief Obtient la position courante du curseur de lecture/écriture.
			 * @return Position en octets depuis le début, ou -1 en cas d'erreur
			 */
			nk_int64 Tell() const;

			/**
			 * @fn Seek
			 * @brief Déplace le curseur de lecture/écriture.
			 * @param offset Décalage en octets (signé)
			 * @param origin Point de référence (défaut : NK_SeekOrigin_Begin)
			 * @return true si le déplacement a réussi, false sinon
			 */
			bool Seek(nk_int64 offset, NkSeekOrigin origin = NkSeekOrigin::NK_SeekOrigin_Begin);

			/**
			 * @fn SeekToBegin
			 * @brief Déplace le curseur au début du fichier.
			 * @return true si réussi, false sinon
			 */
			bool SeekToBegin();

			/**
			 * @fn SeekToEnd
			 * @brief Déplace le curseur à la fin du fichier.
			 * @return true si réussi, false sinon
			 */
			bool SeekToEnd();

			/**
			 * @fn GetSize
			 * @brief Obtient la taille totale du fichier en octets.
			 * @return Taille en octets, ou -1 en cas d'erreur
			 * @note Déplace temporairement la position à la fin pour la mesurer, puis la rétablit : la position
			 * courante est inchangée
			 */
			nk_int64 GetSize() const;

			/**
			 * @fn Size
			 * @brief Alias vers GetSize() pour concision.
			 * @return Taille du fichier en octets
			 */
			nk_int64 Size() const {
				return GetSize();
			}

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.9 : Buffers et synchronisation
			// -------------------------------------------------------------

			/**
			 * @fn Flush
			 * @brief Pousse les octets en tampon vers le système (fflush).
			 * @return false si le système les refuse (disque plein, plage verrouillée, erreur d'entrée-sortie) ou si le
			 *         fichier n'est pas ouvert en écriture possible ; true sinon.
			 * @note Le système peut encore garder les octets en mémoire : pour qu'ils survivent à une coupure de
			 *       courant, appeler Sync.
			 */
			bool Flush();
			// void Flush(); // jusqu'au 25/12/2026 : le retour de fflush était perdu

			/**
			 * @fn Sync
			 * @brief Pousse les octets en tampon jusqu'au disque : fflush, puis _commit (Windows) ou fsync.
			 * @return false si l'une des deux étapes échoue, ou si le fichier n'est pas ouvert (ou est un asset).
			 * @note Ajouté le 25/12/2026 pour l'écriture sûre des points de sauvegarde (NKGpt) : un point renommé
			 *       doit être un point écrit sur le disque, pas un fichier que le système remplira de zéros après
			 *       une coupure.
			 */
			bool Sync();

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.10 : Propriétés
			// -------------------------------------------------------------
			// Accesseurs en lecture seule pour l'état du fichier.

			/**
			 * @fn GetPath
			 * @brief Obtient le chemin associé au fichier.
			 * @return Référence constante vers le NkPath interne
			 */
			const NkPath &GetPath() const;

			/**
			 * @fn GetMode
			 * @brief Obtient le mode d'ouverture actuel.
			 * @return Valeur NkFileMode configurée à l'ouverture
			 */
			NkFileMode GetMode() const;

			/**
			 * @fn IsEOF
			 * @brief Vérifie si la fin du fichier a été atteinte.
			 * @return true si EOF, false sinon
			 * @note Rend true aussi quand le fichier n'est pas ouvert
			 * @note Peut retourner false même si Read() retournerait 0 (buffering)
			 */
			bool IsEOF() const;

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.11 : Utilitaires statiques
			// -------------------------------------------------------------
			// Méthodes de commodité ne nécessitant pas d'instance NkFile.

			/**
			 * @fn Exists
			 * @brief Vérifie si un fichier existe sur le système.
			 * @param path Chemin à tester en format C-string
			 * @return true si le fichier existe et est régulier, false sinon
			 * @note Ne vérifie pas les permissions d'accès en lecture/écriture
			 */
			static bool Exists(const char *path);

			/**
			 * @fn Exists
			 * @brief Vérifie si un fichier existe sur le système (version NkPath).
			 * @param path Chemin à tester en format NkPath
			 * @return true si le fichier existe et est régulier, false sinon
			 */
			static bool Exists(const NkPath &path);

			/**
			 * @fn Delete
			 * @brief Supprime un fichier du système.
			 * @param path Chemin du fichier à supprimer en format C-string
			 * @return true si la suppression a réussi, false sinon
			 * @note Échoue si le fichier est ouvert ou en cours d'utilisation
			 */
			static bool Delete(const char *path);

			/**
			 * @fn Delete
			 * @brief Supprime un fichier du système (version NkPath).
			 * @param path Chemin du fichier à supprimer en format NkPath
			 * @return true si la suppression a réussi, false sinon
			 */
			static bool Delete(const NkPath &path);

			/**
			 * @fn MoveToTrash
			 * @brief Déplace un fichier vers la corbeille du système (annulable). Voir
			 *        NkDirectory::MoveToTrash (implémentation partagée, gère fichiers et dossiers).
			 * @param path Chemin du fichier à mettre à la corbeille
			 * @return true si déplacé ; false si non supporté/échec.
			 */
			static bool MoveToTrash(const char *path);

			/**
			 * @fn MoveToTrash
			 * @brief Version NkPath de MoveToTrash(const char *).
			 * @param path Chemin du fichier à mettre à la corbeille
			 * @return true si déplacé ; false si non supporté/échec.
			 */
			static bool MoveToTrash(const NkPath &path);

			/**
			 * @fn Copy
			 * @brief Copie un fichier vers une destination.
			 * @param source Chemin du fichier source en format C-string
			 * @param dest Chemin de destination en format C-string
			 * @param overwrite Si true, écrase la destination si elle existe
			 * @return true si la copie a réussi, false sinon
			 * @note Utilise un buffer interne de 8KB pour la copie
			 */
			static bool Copy(const char *source, const char *dest, bool overwrite = false);

			/**
			 * @fn Copy
			 * @brief Copie un fichier vers une destination (version NkPath).
			 * @param source Chemin du fichier source en format NkPath
			 * @param dest Chemin de destination en format NkPath
			 * @param overwrite Si true, écrase la destination si elle existe
			 * @return true si la copie a réussi, false sinon
			 */
			static bool Copy(const NkPath &source, const NkPath &dest, bool overwrite = false);

			/**
			 * @fn Move
			 * @brief Déplace/renomme un fichier.
			 * @param source Chemin source en format C-string
			 * @param dest Chemin destination en format C-string
			 * @return true si le déplacement a réussi, false sinon
			 * @note Échoue si source et dest sont sur des volumes différents (selon OS)
			 */
			static bool Move(const char *source, const char *dest);

			/**
			 * @fn Move
			 * @brief Déplace/renomme un fichier (version NkPath).
			 * @param source Chemin source en format NkPath
			 * @param dest Chemin destination en format NkPath
			 * @return true si le déplacement a réussi, false sinon
			 */
			static bool Move(const NkPath &source, const NkPath &dest);

			/**
			 * @fn GetFileSize
			 * @brief Obtient la taille d'un fichier sans l'ouvrir explicitement.
			 * @param path Chemin du fichier en format C-string
			 * @return Taille en octets, ou -1 en cas d'erreur
			 */
			static nk_int64 GetFileSize(const char *path);

			/**
			 * @fn GetFileSize
			 * @brief Obtient la taille d'un fichier (version NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @return Taille en octets, ou -1 en cas d'erreur
			 */
			static nk_int64 GetFileSize(const NkPath &path);

			/**
			 * @fn ReadAllText
			 * @brief Lit l'intégralité d'un fichier texte en une seule opération.
			 * @param path Chemin du fichier en format C-string
			 * @return NkString contenant le contenu, ou chaîne vide en cas d'erreur
			 * @note Ouvre et ferme automatiquement le fichier en interne
			 */
			static NkString ReadAllText(const char *path);

			/**
			 * @fn ReadAllText
			 * @brief Lit l'intégralité d'un fichier texte (version NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @return NkString contenant le contenu, ou chaîne vide en cas d'erreur
			 */
			static NkString ReadAllText(const NkPath &path);

			/**
			 * @fn ReadAllBytes
			 * @brief Lit l'intégralité d'un fichier binaire en un vecteur d'octets.
			 * @param path Chemin du fichier en format C-string
			 * @return NkVector<nk_uint8> contenant les données, ou vecteur vide en erreur
			 */
			static NkVector<nk_uint8> ReadAllBytes(const char *path);

			/**
			 * @fn ReadAllBytes
			 * @brief Lit l'intégralité d'un fichier binaire (version NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @return NkVector<nk_uint8> contenant les données, ou vecteur vide en erreur
			 */
			static NkVector<nk_uint8> ReadAllBytes(const NkPath &path);

			/**
			 * @fn WriteAllText
			 * @brief Écrit une chaîne de texte dans un fichier (overwrite).
			 * @param path Chemin du fichier en format C-string
			 * @param text Contenu à écrire en format C-string
			 * @return true si l'écriture a réussi, false sinon
			 * @note Tronque le fichier existant avant écriture
			 */
			static bool WriteAllText(const char *path, const char *text);

			/**
			 * @fn WriteAllText
			 * @brief Écrit une chaîne de texte dans un fichier (version NkString/NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @param text Contenu à écrire en format NkString
			 * @return true si l'écriture a réussi, false sinon
			 */
			static bool WriteAllText(const NkPath &path, const NkString &text);

			/**
			 * @fn WriteAllBytes
			 * @brief Écrit un vecteur d'octets dans un fichier binaire (overwrite).
			 * @param path Chemin du fichier en format C-string
			 * @param data Données à écrire en format NkVector<nk_uint8>
			 * @return true si l'écriture a réussi, false sinon
			 */
			static bool WriteAllBytes(const char *path, const NkVector<nk_uint8> &data);

			/**
			 * @fn WriteAllBytes
			 * @brief Écrit un vecteur d'octets dans un fichier binaire (version NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @param data Données à écrire en format NkVector<nk_uint8>
			 * @return true si l'écriture a réussi, false sinon
			 */
			static bool WriteAllBytes(const NkPath &path, const NkVector<nk_uint8> &data);

			// -------------------------------------------------------------
			//  AJOUT EN FIN DE FICHIER (2026-09-28)
			// -------------------------------------------------------------
			//  Rodolf : « implémente cet ajout dans nkfile ».
			//
			//  🔴 LE MODE EXISTAIT, PAS LA PORTE. `NkFileMode::NK_FileMode_Append` et
			//     `NK_FileMode_Append_Binary` sont déclarés en tête de ce fichier depuis
			//     toujours, et `Open()` les honore — mais aucun raccourci ne les
			//     employait. Conséquence mesurée le 28/09 : un site de NKUIDesign
			//     qui voulait tracer une ligne rouvrait un `fopen(…, "ab")` à la
			//     main, hors du système de fichiers de la maison.
			//
			//  ⚠️ L'AJOUT N'EST PAS « LIRE PUIS RÉÉCRIRE ». Le contournement
			//     évident — `ReadAllText`, concaténer, `WriteAllText` — recopie
			//     tout le fichier à chaque ligne (coût quadratique), et surtout il
			//     PERD les octets qu'un autre écrivain aurait ajoutés entre la
			//     lecture et l'écriture. Le mode « a » du système écrit à la fin
			//     telle qu'elle est AU MOMENT de l'écriture.
			//
			//  ⚠️ CRÉE LE FICHIER S'IL MANQUE — c'est la sémantique du mode « a »,
			//     et c'est ce qu'un journal attend de sa première ligne.

			/**
			 * @fn AppendAllText
			 * @brief Ajoute du texte À LA FIN d'un fichier (le crée s'il manque).
			 * @param path Chemin du fichier en format C-string
			 * @param text Contenu à ajouter en format C-string
			 * @return true si l'ajout a réussi, false sinon
			 */
			static bool AppendAllText(const char *path, const char *text);

			/**
			 * @fn AppendAllText
			 * @brief Ajoute du texte à la fin (version NkPath/NkString).
			 * @param path Chemin du fichier en format NkPath
			 * @param text Contenu à ajouter en format NkString
			 * @return true si l'ajout a réussi, false sinon
			 */
			static bool AppendAllText(const NkPath &path, const NkString &text);

			/**
			 * @fn AppendAllBytes
			 * @brief Ajoute des octets À LA FIN d'un fichier binaire (le crée s'il manque).
			 * @param path Chemin du fichier en format C-string
			 * @param data Données à ajouter
			 * @return true si l'ajout a réussi, false sinon
			 */
			static bool AppendAllBytes(const char *path, const NkVector<nk_uint8> &data);

			/**
			 * @fn AppendAllBytes
			 * @brief Ajoute des octets à la fin (version NkPath).
			 * @param path Chemin du fichier en format NkPath
			 * @param data Données à ajouter
			 * @return true si l'ajout a réussi, false sinon
			 */
			static bool AppendAllBytes(const NkPath &path, const NkVector<nk_uint8> &data);

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.12 : Support des assets Android (read-only)
			// -------------------------------------------------------------
			// Sur Android, les fichiers du dossier `assets/` de l'APK ne sont
			// PAS accessibles via fopen — il faut passer par AAssetManager
			// (API NDK). NkFile fournit un fallback transparent : si Open()
			// echoue avec fopen, il tente AAssetManager si un manager a ete
			// enregistre via SetAndroidAssetManager(). Le path est
			// automatiquement prefixe (strip "Resources/" si present) pour
			// matcher la structure d'un APK genere par Jenga (qui place les
			// fichiers de `androidassets(["../../Resources"])` directement
			// sous `assets/`).
			//
			// Sur les autres plateformes, ces methodes sont no-op.

			/**
			 * @fn SetAndroidAssetManager
			 * @brief Enregistre l'AAssetManager Android global (a appeler une fois au
			 *        demarrage par la couche window / activity). Le pointeur est
			 *        non-owning : la duree de vie est geree par Android.
			 * @param manager Pointeur vers AAssetManager (type void* pour
			 *                eviter une dependance NDK dans ce header).
			 *                Passer nullptr pour deregistrer.
			 */
			static void SetAndroidAssetManager(void *manager);

			/**
			 * @fn GetAndroidAssetManager
			 * @brief Retourne le AAssetManager enregistre (peut etre nullptr).
			 * @return Le pointeur enregistré par SetAndroidAssetManager, ou nullptr
			 */
			static void *GetAndroidAssetManager();

			/**
			 * @fn SetAndroidAssetSubFolder
			 * @brief Configure un sous-dossier d'application a stripper en plus du
			 *        prefixe "Resources/" pour la resolution des assets Android.
			 *        Exemple : pour Pong qui bundle Resources/Pong/ -> assets/, on
			 *        appelle SetAndroidAssetSubFolder("Pong"). Du coup le path C++
			 *        "Resources/Pong/Textures/logo.png" sera tente, puis strip
			 *        "Resources/Pong/" -> "Textures/logo.png" qui matche l'asset.
			 * @param name Nom du sous-dossier (sans /), ou nullptr/"" pour
			 *             desactiver ce strip supplementaire.
			 */
			static void SetAndroidAssetSubFolder(const char *name);

			// -------------------------------------------------------------
			// SOUS-SECTION 2.3.13 : Support rawfile HarmonyOS (read-only)
			// -------------------------------------------------------------
			// Meme motif que l'AAssetManager Android : sur HarmonyOS, les
			// fichiers packages dans resources/rawfile/ du HAP ne sont PAS
			// accessibles via fopen — il faut passer par le NativeResourceManager
			// (librawfile.z.so). Si Open()/Exists() echouent avec fopen/stat,
			// NkFile tente le rawfile manager avec les memes variantes de path
			// que sur Android (strip "Resources/<SubFolder>/" puis "Resources/",
			// cf. SetAndroidAssetSubFolder — le sous-dossier est partage).
			//
			// Sur les autres plateformes, ces methodes sont no-op.

			/**
			 * @fn SetHarmonyResourceManager
			 * @brief Enregistre le NativeResourceManager HarmonyOS global (obtenu via
			 *        OH_ResourceManager_InitNativeResourceManager cote NAPI — cf.
			 *        NkHarmonyOS.h / hook NkHarmonyOnNapiInitExtra). Non-owning.
			 * @param manager Pointeur NativeResourceManager (void* pour eviter
			 *                une dependance NDK OHOS dans ce header).
			 */
			static void SetHarmonyResourceManager(void *manager);

			/**
			 * @fn GetHarmonyResourceManager
			 * @brief Retourne le NativeResourceManager enregistre (peut etre nullptr).
			 * @return Le pointeur enregistré par SetHarmonyResourceManager, ou nullptr
			 */
			static void *GetHarmonyResourceManager();

	}; // class NkFile

	// -------------------------------------------------------------------------
	// SECTION 3 : ALIAS DE COMPATIBILITÉ LEGACY
	// -------------------------------------------------------------------------
	// Fournit des alias pour compatibilité avec l'ancien namespace nkentseu.

	namespace entseu {
		/**
		 * @typedef NkFileMode
		 * @brief Alias de transition de ::nkentseu::NkFileMode.
		 */
		using NkFileMode = ::nkentseu::NkFileMode;

		/**
		 * @typedef NkSeekOrigin
		 * @brief Alias de transition de ::nkentseu::NkSeekOrigin.
		 */
		using NkSeekOrigin = ::nkentseu::NkSeekOrigin;

		/**
		 * @typedef NkFile
		 * @brief Alias de transition de ::nkentseu::NkFile.
		 */
		using NkFile = ::nkentseu::NkFile;
	} // namespace entseu

} // namespace nkentseu

#endif // NKENTSEU_FILESYSTEM_NKFILE_H

// =============================================================================
// EXEMPLES D'UTILISATION DE NKFILE.H
// =============================================================================
// La classe NkFile fournit une interface RAII pour la lecture/écriture de fichiers
// sans dépendance STL, avec support binaire/texte et utilitaires statiques.
//
// -----------------------------------------------------------------------------
// Exemple 1 : Écriture ligne par ligne avec gestion d'erreur
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Logger/NkLogger.h"

	void WriteLogExample() {
		using namespace nkentseu;

		// Ouverture en mode écriture (truncate par défaut)
		NkFile logFile("application.log", NkFileMode::NK_FileMode_Write);

		if (!logFile.IsOpen()) {
			NK_LOG_ERROR("Failed to open log file");
			return;
		}

		// Écriture de lignes avec vérification
		if (!logFile.WriteLine("=== Application Start ===")) {
			NK_LOG_ERROR("Failed to write header");
			return;
		}

		logFile.WriteLine("Version: 1.0.0");
		logFile.WriteLine("Timestamp: 2024-01-15 10:30:00");

		// Flush optionnel pour garantir l'écriture immédiate
		logFile.Flush();

		// Fermeture automatique par RAII à la fin du scope
		// logFile.Close(); // Optionnel : appelé automatiquement par le destructeur
	}
*/

// -----------------------------------------------------------------------------
// Exemple 2 : Lecture complète d'un fichier de configuration
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Logger/NkLogger.h"

	bool LoadConfig(const char* configPath) {
		using namespace nkentseu;

		// Lecture atomique du fichier entier
		NkString content = NkFile::ReadAllText(configPath);

		if (content.Empty()) {
			NK_LOG_ERROR("Failed to read config: {}", configPath);
			return false;
		}

		// Parsing du contenu (exemple simplifié)
		// ParseConfig(content);

		NK_LOG_INFO("Config loaded successfully: {} bytes", content.Length());
		return true;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 3 : Lecture binaire d'un fichier de ressources
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Assert/NkAssert.h"

	namespace assets {

		bool LoadTextureData(
			const nkentseu::NkPath& path,
			nkentseu::NkVector<nkentseu::nk_uint8>& outData
		) {
			using namespace nkentseu;

			// Lecture binaire atomique
			outData = NkFile::ReadAllBytes(path);

			if (outData.Empty()) {
				NK_LOG_ERROR("Failed to load texture: {}", path.ToString().CStr());
				return false;
			}

			NK_LOG_INFO(
				"Loaded {} bytes from {}",
				outData.Size(),
				path.ToString().CStr()
			);
			return true;
		}

	} // namespace assets
*/

// -----------------------------------------------------------------------------
// Exemple 4 : Copie de fichier avec gestion d'erreur
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Logger/NkLogger.h"

	bool BackupFile(
		const nkentseu::NkPath& source,
		const nkentseu::NkPath& backupDir
	) {
		using namespace nkentseu;

		// Construction du chemin de backup
		NkPath backupPath = backupDir / (source.GetFileName() + ".bak");

		// Copie avec overwrite pour remplacer les anciens backups
		if (!NkFile::Copy(source, backupPath, true)) {
			NK_LOG_ERROR(
				"Backup failed: {} -> {}",
				source.ToString().CStr(),
				backupPath.ToString().CStr()
			);
			return false;
		}

		NK_LOG_INFO("Backup created: {}", backupPath.ToString().CStr());
		return true;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 5 : Lecture ligne par ligne pour traitement streamé
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Logger/NkLogger.h"

	void ProcessLargeFile(const nkentseu::NkPath& path) {
		using namespace nkentseu;

		// Ouverture en lecture seule
		NkFile file(path, NkFileMode::NK_FileMode_Read);

		if (!file.IsOpen()) {
			NK_LOG_ERROR("Cannot open file: {}", path.ToString().CStr());
			return;
		}

		// Traitement ligne par ligne pour éviter de charger tout le fichier en mémoire
		nk_uint64 lineCount = 0;
		while (!file.IsEOF()) {
			NkString line = file.ReadLine();

			// Ignorer les lignes vides en fin de fichier
			if (line.Empty() && file.IsEOF()) {
				break;
			}

			// Traitement de la ligne (exemple : comptage)
			++lineCount;

			// Exemple de filtrage
			if (line.Contains("ERROR")) {
				NK_LOG_WARN("Line {}: {}", lineCount, line.CStr());
			}
		}

		NK_LOG_INFO("Processed {} lines from {}", lineCount, path.ToString().CStr());
		// Fermeture automatique par RAII
	}
*/

// -----------------------------------------------------------------------------
// Exemple 6 : Navigation dans un fichier binaire avec Seek
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"

	struct FileHeader {
		nk_uint32 magic;
		nk_uint32 version;
		nk_uint64 dataSize;
	};

	bool ReadCustomFormat(const nkentseu::NkPath& path) {
		using namespace nkentseu;

		NkFile file(path, NkFileMode::NK_FileMode_Read_Binary);
		if (!file.IsOpen()) {
			return false;
		}

		// Lecture de l'en-tête
		FileHeader header;
		if (file.Read(&header, sizeof(header)) != sizeof(header)) {
			return false;
		}

		// Validation du magic number
		if (header.magic != 0x4B4E4554) { // "KNET" en little-endian
			return false;
		}

		// Allocation du buffer pour les données
		NkVector<nk_uint8> data;
		data.Resize(static_cast<usize>(header.dataSize));

		// Lecture des données à la position courante
		if (file.Read(data.Data(), data.Size()) != data.Size()) {
			return false;
		}

		// Exemple : retour au début pour relecture
		file.SeekToBegin();

		// Traitement des données...
		return true;
	}
*/

// -----------------------------------------------------------------------------
// Exemple 7 : Gestion des erreurs et nettoyage
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Assert/NkAssert.h"

	void SafeWriteExample() {
		using namespace nkentseu;

		const char* tempPath = "output.tmp";
		const char* finalPath = "output.dat";

		// Écriture dans un fichier temporaire d'abord
		{
			NkFile temp(tempPath, NkFileMode::NK_FileMode_Write_Binary);
			NKENTSEU_ASSERT(temp.IsOpen() && "Failed to create temp file");

			// ... écriture des données ...
			const char* data = "important content";
			temp.Write(data, strlen(data));
			temp.Flush();  // Garantir l'écriture sur disque
			// Fermeture automatique à la fin du scope
		}

		// Atomique : renommer le temp vers le final
		// Si le programme crash avant, le fichier final reste intact
		if (!NkFile::Move(tempPath, finalPath)) {
			NK_LOG_ERROR("Failed to commit output file");
			NkFile::Delete(tempPath);  // Nettoyage en cas d'échec
			return;
		}

		NK_LOG_INFO("Output committed successfully");
	}
*/

// -----------------------------------------------------------------------------
// Exemple 8 : Utilitaires statiques pour scripts et outils
// -----------------------------------------------------------------------------
/*
	#include "NKFileSystem/NkFile.h"
	#include "NKCore/Logger/NkLogger.h"

	namespace tools {

		// Vérification rapide d'existence avant traitement
		bool FileExists(const nkentseu::NkPath& path) {
			return nkentseu::NkFile::Exists(path);
		}

		// Obtention de taille sans ouverture manuelle
		nkentseu::nk_int64 GetFileSizeSafe(const nkentseu::NkPath& path) {
			return nkentseu::NkFile::GetFileSize(path);
		}

		// Suppression avec logging
		bool DeleteWithLog(const nkentseu::NkPath& path) {
			using namespace nkentseu;

			if (!NkFile::Exists(path)) {
				NK_LOG_DEBUG("File already deleted: {}", path.ToString().CStr());
				return true;
			}

			if (NkFile::Delete(path)) {
				NK_LOG_INFO("Deleted: {}", path.ToString().CStr());
				return true;
			}

			NK_LOG_ERROR("Failed to delete: {}", path.ToString().CStr());
			return false;
		}

		// Lecture/écriture atomique pour les fichiers de configuration
		bool SaveConfig(const nkentseu::NkPath& path, const nkentseu::NkString& json) {
			return nkentseu::NkFile::WriteAllText(path, json);
		}

		nkentseu::NkString LoadConfig(const nkentseu::NkPath& path) {
			return nkentseu::NkFile::ReadAllText(path);
		}

	} // namespace tools
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================