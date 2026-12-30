// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
#pragma once

#ifndef __NKENTSEU_NKSTREAM_NKFILESTREAM_H__
#define __NKENTSEU_NKSTREAM_NKFILESTREAM_H__

// =============================================================================
// NkFileStream.h
// -----------------------------------------------------------------------------
// Flux fichier multi-plateforme. Implementation desormais bati sur NkFile
// (NKFileSystem) au lieu d'appeler directement Win32/POSIX. Avantage :
//
//   - Heritage automatique du fallback AAssetManager Android : un .ogg dans
//     `assets/` de l'APK est ouvert via AAsset si fopen echoue.
//   - Path handling unifie via NkPath.
//   - Une seule source de verite pour les operations fichier.
//
// L'API publique reste inchangee (NkStream::Open / Read / Write / Seek / ...).
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

/**
 * @file NkFileStream.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le flux fichier (NkFileStream) : le contrat NkStream au-dessus de NkFile (NKFileSystem).
 * @ingroup NKStream
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKCore/NkTypes.h"
#include "NKFileSystem/NkFile.h"
#include "NKStream/NkStream.h"

namespace nkentseu {

	///////////////////////////////////////////////////////////////////////////////
	//  NkFileStream : flux fichier construit au-dessus de NkFile
	///////////////////////////////////////////////////////////////////////////////

	/**
	 * @class NkFileStream
	 * @brief Flux fichier : NkStream au-dessus de NkFile (NKFileSystem).
	 *
	 * Le fichier est toujours ouvert en binaire (pas de conversion des fins de ligne). Sous Android, un fichier
	 * absent du disque est cherché dans les `assets/` de l'APK (repli de NkFile). Le destructeur ferme le fichier.
	 *
	 * @ingroup NKStream
	 */
	class NKSTREAM_API NkFileStream : public NkStream {
		public:
			/** @brief Flux fermé ; Open l'ouvre. */
			NkFileStream() = default;

			/** @brief Ferme le fichier s'il est ouvert. */
			~NkFileStream() override {
				Close();
			}

			// ── Mapping NkStream mode -> NkFileMode ──────────────────────────
			// NK_OpenMode_Read   (0x01) -> NK_FileMode_Read
			// NK_OpenMode_Write  (0x02) -> NK_FileMode_Write  (+ NK_FileMode_Truncate par defaut sauf append)
			// NK_OpenMode_Append        -> NK_FileMode_Append
			// On force NK_FileMode_Binary pour usage stream (pas de conversion newline).
			// ─────────────────────────────────────────────────────────────────
			/**
			 * @brief Ouvre un fichier.
			 * @param path Chemin du fichier (UTF-8).
			 * @param mode Drapeaux OpenMode : lecture, écriture (le fichier est vidé), ajout à la fin ; lecture et
			 *             écriture ensemble ouvrent le fichier sans le vider.
			 * @return true si le fichier est ouvert.
			 */
			bool Open(const char *path, uint32 mode) override {
				mOpenMode = mode;

				NkFileMode fmode = NkFileMode::NK_FileMode_Binary;
				const bool wantRead = (mode & NK_OpenMode_Read) != 0;
				const bool wantWrite = (mode & NK_OpenMode_Write) != 0;
				const bool wantAppend = (mode & NK_OpenMode_Append) != 0;

				if (wantRead && wantWrite) {
					fmode = wantAppend ? (NkFileMode::NK_FileMode_Read | NkFileMode::NK_FileMode_Append |
										  NkFileMode::NK_FileMode_Binary)
									   : NkFileMode::NK_FileMode_Read_Write_Binary;
				} else if (wantRead) {
					fmode = NkFileMode::NK_FileMode_Read_Binary;
				} else if (wantWrite) {
					fmode = wantAppend ? NkFileMode::NK_FileMode_Append_Binary : NkFileMode::NK_FileMode_Write_Binary;
				}

				return mFile.Open(path, fmode);
			}

			/** @brief Ferme le fichier ; sans effet s'il est déjà fermé. */
			void Close() override {
				if (mFile.IsOpen()) {
					mFile.Close();
				}
			}

			/** @brief Vrai si le fichier est ouvert. */
			bool IsOpen() const override {
				return mFile.IsOpen();
			}

			// ── Lecture / ecriture raw octet ─────────────────────────────────
			/**
			 * @brief Lit des octets à la position courante.
			 * @return Nombre d'octets lus (0 en fin de fichier).
			 */
			usize ReadRaw(void *buffer, usize byteCount) override {
				return mFile.Read(buffer, byteCount);
			}

			/**
			 * @brief Écrit des octets à la position courante.
			 * @return Nombre d'octets écrits.
			 */
			usize WriteRaw(const void *data, usize byteCount) override {
				return mFile.Write(data, byteCount);
			}

			// ── Positionnement ───────────────────────────────────────────────
			/**
			 * @brief Place la position courante, en octets depuis le début du fichier.
			 * @return true si réussi.
			 */
			bool Seek(usize position) override {
				return mFile.Seek(static_cast<nk_int64>(position), NkSeekOrigin::NK_SeekOrigin_Begin);
			}

			/** @brief Position courante, en octets depuis le début du fichier. */
			usize Tell() const override {
				return static_cast<usize>(mFile.Tell());
			}

			/** @brief Taille du fichier, en octets. */
			usize Size() const override {
				return static_cast<usize>(mFile.GetSize());
			}

			/** @brief Vrai si la position est à la fin du fichier, ou si le fichier est fermé. */
			bool IsEOF() const override {
				return mFile.IsOpen() ? Tell() >= Size() : true;
			}

			// ── Flush (sur ecriture seulement) ───────────────────────────────
			/**
			 * @fn Flush
			 * @brief Sans effet aujourd'hui : NkFile vide ses tampons lui-même (voir le commentaire du corps).
			 */
			void Flush() {
				// NkFile gere son propre flush en interne ; l'appel ici est un
				// no-op silencieux. Si necessaire, on pourra ajouter une methode
				// Flush() explicite a NkFile.
			}

			// ── Encodage : reste a la charge de NkFileStream ─────────────────
			// NkFile ne gere pas l'encodage ; on garde la gestion BOM ici pour
			// ne pas casser l'API existante.
			/**
			 * @brief Choisit l'encodage du texte.
			 *
			 * Sous Windows, en écriture, la marque d'encodage (BOM) est écrite à la position courante pour UTF-8 et
			 * UTF-16 LE : appeler juste après Open. UTF-16 BE n'y est pas pris en charge. Ailleurs, l'encodage est
			 * seulement retenu (le défaut du système devient UTF-8).
			 *
			 * @param encoding Encodage voulu.
			 * @return false sous Windows pour un encodage non pris en charge (l'encodage retombe sur le défaut).
			 */
			bool SetEncoding(NkEncoding encoding) override {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				constexpr uint16 UTF16_BOM = 0xFEFF;
				constexpr uint8 UTF8_BOM[] = {0xEF, 0xBB, 0xBF};

				switch (encoding) {
					case NkEncoding::NK_Encoding_UTF16_LE:
						if (IsWriteMode()) {
							WriteRaw(&UTF16_BOM, sizeof(UTF16_BOM));
						}
						mEncoding = encoding;
						return true;
					case NkEncoding::NK_Encoding_UTF8:
						if (IsWriteMode()) {
							WriteRaw(UTF8_BOM, sizeof(UTF8_BOM));
						}
						mEncoding = encoding;
						return true;
					default:
						mEncoding = NkEncoding::NK_Encoding_System_Default;
						return false;
				}
#else
				mEncoding =
					(encoding == NkEncoding::NK_Encoding_System_Default) ? NkEncoding::NK_Encoding_UTF8 : encoding;
				return true;
#endif
			}

			/** @brief Encodage retenu par SetEncoding (défaut : celui du système). */
			NkEncoding GetEncoding() const override {
				return mEncoding;
			}

			// ── Accesseur direct au NkFile sous-jacent (interop optionnelle) ─
			/**
			 * @fn GetFile
			 * @brief Le NkFile sous-jacent, pour une opération que NkStream n'offre pas.
			 * @return Le fichier, possédé par le flux : la référence vit autant que lui.
			 */
			NkFile &GetFile() noexcept {
				return mFile;
			}

			/**
			 * @fn GetFile
			 * @brief Le NkFile sous-jacent, en lecture seule.
			 * @return Le fichier, possédé par le flux : la référence vit autant que lui.
			 */
			const NkFile &GetFile() const noexcept {
				return mFile;
			}

		private:
			/**
			 * @brief Dit si le flux a été ouvert en écriture ou en ajout.
			 * @return true si mOpenMode porte NK_OpenMode_Write ou NK_OpenMode_Append.
			 */
			bool IsWriteMode() const {
				return (mOpenMode & (NK_OpenMode_Write | NK_OpenMode_Append)) != 0;
			}

			NkFile mFile; ///< Le fichier sous-jacent (avec le repli AAsset sous Android).
			NkEncoding mEncoding = NkEncoding::NK_Encoding_System_Default; ///< Encodage retenu par SetEncoding.

			// Remarque (24/12/2026, documentation) : ce membre MASQUE NkStream::mOpenMode (même nom) ; Open et
			// IsWriteMode lisent et écrivent celui-ci, celui de la base reste à 0. Comportement gardé tel quel.
			uint32 mOpenMode = 0; ///< Drapeaux OpenMode reçus par Open.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSTREAM_NKFILESTREAM_H__
