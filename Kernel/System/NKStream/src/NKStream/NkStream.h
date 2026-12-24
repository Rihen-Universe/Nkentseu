// =============================================================================
// NKStream/NkStream.h
// Interface commune des flux d'entrée et de sortie : fichier, mémoire, console.
//
// Un flux lit et écrit des octets à une position courante. Les trois flux du
// module (NkFileStream, NkBinaryStream, NkConsoleStream) suivent tous ce contrat,
// si bien qu'un sérialiseur écrit pareil dans un fichier ou dans un tampon.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#pragma once

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKCore/NkTypes.h"
#include "NKStream/NkStreamExport.h"
#include <cstddef>

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

namespace nkentseu {

	/**
	 * @brief Nom et version du module, sous forme de texte (défini dans NkStream.cpp).
	 *
	 * (18/12/2026, unkeny-ci-3) C'est le seul symbole global du module, sans lequel la bibliothèque statique n'a pas
	 * de table des matières (le ranlib du Mac l'annonce).
	 *
	 * @return Chaîne statique, à ne pas libérer.
	 */
	NKSTREAM_API const char *NkStreamVersion();

	/**
	 * @brief Encodage du texte d'un flux. Déclaré par l'interface, peu exploité à ce jour (voir ROADMAP.md).
	 */
	enum class Encoding {
		NK_SYSTEM_DEFAULT = 0, ///< Encodage du système (celui du terminal pour la console).
		NK_UTF8,               ///< UTF-8.
		NK_UTF16_LE,           ///< UTF-16, petit-boutiste.
		NK_UTF16_BE,           ///< UTF-16, gros-boutiste.
	};

	// =========================================================================
	// Interface de base des flux
	// =========================================================================

	/**
	 * @brief Interface commune des flux : lecture et écriture d'octets à une position courante.
	 *
	 * Chaque flux concret (fichier, mémoire, console) implémente les méthodes virtuelles pures. Les modèles Read et
	 * Write lisent et écrivent des tableaux d'objets trivialement copiables, octet pour octet (sans conversion
	 * d'ordre des octets : le flux n'est pas portable entre machines d'ordres différents).
	 *
	 * Fil d'exécution : un flux n'est pas protégé ; un seul fil à la fois l'utilise.
	 */
	class NKSTREAM_API NkStream {
		public:
			/**
			 * @brief Drapeaux d'ouverture, combinables par OU binaire (`NK_READ_MODE | NK_BINARY_MODE`).
			 */
			enum OpenMode {
				NK_READ_MODE = 0x01,   ///< Lecture. (Autrefois nommé Read.)
				NK_WRITE_MODE = 0x02,  ///< Écriture. (Autrefois nommé Write.)
				NK_APPEND_MODE = 0x04, ///< Écriture à la fin du contenu existant.
				NK_BINARY_MODE = 0x08, ///< Octets bruts, sans traduction des fins de ligne.
				NK_TEXT_MODE = 0x10,   ///< Texte.
			};

			virtual ~NkStream() = default;

			/**
			 * @brief Ouvre le flux.
			 * @param path Chemin (UTF-8) pour un fichier ; ignoré par les flux mémoire et console.
			 * @param mode Combinaison de drapeaux OpenMode.
			 * @return true si le flux est prêt.
			 */
			virtual bool Open(const char *path, uint32 mode) = 0;

			/** @brief Ferme le flux ; sans effet s'il est déjà fermé. */
			virtual void Close() = 0;

			/** @brief Vrai si le flux est ouvert et utilisable. */
			virtual bool IsOpen() const = 0;

			/**
			 * @brief Lit `count` objets de type T (copie octet pour octet).
			 * @param buffer Destination, d'au moins `count` éléments.
			 * @param count  Nombre d'objets demandés.
			 * @return Nombre d'objets COMPLETS lus (moins que `count` en fin de flux).
			 */
			template <typename T> usize Read(T *buffer, usize count) {
				return ReadRaw(buffer, count * sizeof(T)) / sizeof(T);
			}

			/**
			 * @brief Écrit `count` objets de type T (copie octet pour octet).
			 * @param data  Source, d'au moins `count` éléments.
			 * @param count Nombre d'objets à écrire.
			 * @return Nombre d'objets COMPLETS écrits.
			 */
			template <typename T> usize Write(const T *data, usize count) {
				return WriteRaw(data, count * sizeof(T)) / sizeof(T);
			}

			/**
			 * @brief Lit des octets à la position courante, et avance d'autant.
			 * @param buffer    Destination, d'au moins `byteCount` octets.
			 * @param byteCount Nombre d'octets demandés.
			 * @return Nombre d'octets réellement lus (0 en fin de flux).
			 */
			virtual usize ReadRaw(void *buffer, usize byteCount) = 0;

			/**
			 * @brief Écrit des octets à la position courante, et avance d'autant.
			 * @param data      Source, d'au moins `byteCount` octets.
			 * @param byteCount Nombre d'octets à écrire.
			 * @return Nombre d'octets réellement écrits.
			 */
			virtual usize WriteRaw(const void *data, usize byteCount) = 0;

			/**
			 * @brief Place la position courante.
			 * @param position Position en octets depuis le début.
			 * @return false si la position est hors du flux ou si le flux ne se positionne pas (console).
			 */
			virtual bool Seek(usize position) = 0;

			/** @brief Position courante, en octets depuis le début. */
			virtual usize Tell() const = 0;

			/** @brief Taille du contenu, en octets. */
			virtual usize Size() const = 0;

			/** @brief Vrai si la position courante est à la fin du contenu. */
			virtual bool IsEOF() const = 0;

			/**
			 * @brief Choisit l'encodage du texte. Par défaut : accepté sans effet.
			 * @return true si l'encodage est pris en compte.
			 */
			virtual bool SetEncoding(Encoding) {
				return true;
			}

			/** @brief Encodage du texte du flux. Par défaut : celui du système. */
			virtual Encoding GetEncoding() const {
				return Encoding::NK_SYSTEM_DEFAULT;
			}

		protected:
			/// Drapeaux OpenMode reçus à l'ouverture.
			uint32 mOpenMode = 0;
	};

} // namespace nkentseu
