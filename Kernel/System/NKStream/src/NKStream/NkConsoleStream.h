// =============================================================================
// NKStream/NkConsoleStream.h
// Flux console : entrée, sortie et erreur standard, avec choix de l'encodage.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKSTREAM_NKCONSOLESTREAM_H__
#define __NKENTSEU_NKSTREAM_NKCONSOLESTREAM_H__

/**
 * @file NkConsoleStream.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le flux console (NkConsoleStream) : entrée, sortie et erreur standard, avec choix de l'encodage.
 * @ingroup NKStream
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKCore/NkTypes.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

#include "NKStream/NkStream.h"

namespace nkentseu {

	///////////////////////////////////////////////////////////////////////////////
	// Flux console avec gestion d'encodage
	///////////////////////////////////////////////////////////////////////////////

	/**
	 * @class NkConsoleStream
	 * @brief Flux console : lit l'entrée standard, écrit sur la sortie ou l'erreur standard.
	 *
	 * Sous Windows, l'écriture passe par WriteConsoleW (encodage UTF-16 LE) ou WriteConsoleA (sinon), et la lecture
	 * par ReadConsoleW (unités UTF-16). Ailleurs, par read et write sur les descripteurs 0, 1 et 2. Pas de position :
	 * Seek rend false, Tell et Size rendent 0.
	 *
	 * @warning (24/12/2026, constat de documentation) IsEOF, virtuelle pure de NkStream, n'est pas définie ici : la
	 *          classe reste ABSTRAITE et ne peut pas être instanciée telle quelle. Aucun code du dépôt public ne
	 *          l'instancie (NKLogger a sa propre énumération homonyme NkConsoleStream, dans NkConsoleSink.h).
	 *
	 * @ingroup NKStream
	 */
	class NKSTREAM_API NkConsoleStream : public NkStream {
		public:
			/**
			 * @enum StreamType
			 * @brief Le flux standard visé.
			 */
			enum StreamType {
				NK_StreamType_Input,  ///< Entrée standard.
				NK_StreamType_Output, ///< Sortie standard.
				NK_StreamType_Error	  ///< Erreur standard.
			};

			/**
			 * @brief Flux sur un flux standard.
			 * @param type Entrée, sortie ou erreur.
			 * @note (24/12/2026, constat) Sous Windows, NK_StreamType_Error donne ici le handle de la SORTIE (le second
			 * test compare à NK_StreamType_Input au lieu de NK_StreamType_Error). Sans effet aujourd'hui : ReadRaw et
			 * WriteRaw redemandent le bon handle à chaque appel et n'utilisent pas mHandle. Gardé tel quel.
			 */
			NkConsoleStream(StreamType type) : mType(type) {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				mHandle = GetStdHandle(type == NK_StreamType_Input	 ? STD_INPUT_HANDLE
									   : type == NK_StreamType_Input ? STD_ERROR_HANDLE
																	 : STD_OUTPUT_HANDLE);
#else
				mHandle = type == NK_StreamType_Input ? 0 : type == NK_StreamType_Error ? 2 : 1;
#endif
			}

			/**
			 * @brief Sans effet : la console est toujours ouverte.
			 * @return true.
			 */
			bool Open(const char *, uint32) override {
				return true;
			}

			/** @brief Sans effet : les handles du système ne sont jamais fermés. */
			void Close() override {
			}

			/** @brief Toujours vrai. */
			bool IsOpen() const override {
				return true;
			}

			/**
			 * @brief Lit l'entrée standard.
			 * @return Octets lus ; sous Windows, des unités UTF-16 (0 si le flux n'est pas l'entrée).
			 */
			usize ReadRaw(void *buffer, usize byteCount) override {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				DWORD read = 0;
				if (mType == NK_StreamType_Input) {
					ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), buffer, byteCount / sizeof(wchar_t), &read, NULL);
					return read * sizeof(wchar_t);
				}
				return 0;
#else
				return read(mHandle, buffer, byteCount);
#endif
			}

			/**
			 * @brief Écrit sur la sortie (ou l'erreur) standard.
			 * @return Octets écrits ; en UTF-16 LE sous Windows, un multiple de sizeof(wchar_t).
			 */
			usize WriteRaw(const void *data, usize byteCount) override {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				DWORD written = 0;
				const HANDLE hConsole =
					GetStdHandle(mType == NK_StreamType_Error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);

				if (mEncoding == NkEncoding::NK_Encoding_UTF16_LE) {
					WriteConsoleW(hConsole, data, byteCount / sizeof(wchar_t), &written, NULL);
					return written * sizeof(wchar_t);
				} else {
					WriteConsoleA(hConsole, data, byteCount, &written, NULL);
					return written;
				}
#else
				return write(mHandle, data, byteCount);
#endif
			}

			/**
			 * @fn Read
			 * @brief Lit `count` caractères de type CharT sur l'entrée standard (copie octet pour octet).
			 * @param buffer Destination, d'au moins `count` caractères.
			 * @param count  Nombre de caractères demandés.
			 * @return Nombre de caractères complets lus (0 si le flux n'est pas l'entrée).
			 */
			template <typename CharT> usize Read(CharT *buffer, usize count) {
				return ReadRaw(buffer, count * sizeof(CharT)) / sizeof(CharT);
			}

			/**
			 * @fn Write
			 * @brief Écrit `count` caractères de type CharT sur la sortie (ou l'erreur) standard.
			 * @param data  Source, d'au moins `count` caractères.
			 * @param count Nombre de caractères à écrire.
			 * @return Nombre de caractères complets écrits.
			 */
			template <typename CharT> usize Write(const CharT *data, usize count) {
				return WriteRaw(data, count * sizeof(CharT)) / sizeof(CharT);
			}

			/**
			 * @brief Non pris en charge par la console.
			 * @return false.
			 */
			bool Seek(usize) override {
				return false;
			}

			/**
			 * @brief Pas de position sur la console.
			 * @return 0.
			 */
			usize Tell() const override {
				return 0;
			}

			/**
			 * @brief Pas de taille sur la console.
			 * @return 0.
			 */
			usize Size() const override {
				return 0;
			}

			/**
			 * @brief Choisit l'encodage de la console.
			 *
			 * Sous Windows : UTF-8 change la page de code de sortie de la console (SetConsoleOutputCP, pour tout le
			 * processus) ; UTF-16 LE fait écrire par WriteConsoleW ; tout autre choix remet la page ANSI.
			 * Ailleurs : la console est supposée en UTF-8.
			 *
			 * @return true si l'encodage demandé est celui qui s'applique.
			 */
			bool SetEncoding(NkEncoding encoding) override {
#if defined(NKENTSEU_PLATFORM_WINDOWS)
				switch (encoding) {
					case NkEncoding::NK_Encoding_UTF8:
						SetConsoleOutputCP(CP_UTF8);
						mEncoding = encoding;
						return true;

					case NkEncoding::NK_Encoding_UTF16_LE:
						mEncoding = encoding;
						return true; // Utilise WriteConsoleW automatiquement

					default:
						SetConsoleOutputCP(CP_ACP); // ANSI par défaut
						mEncoding = NkEncoding::NK_Encoding_System_Default;
						return false;
				}
#else
				// Sous Unix, on suppose UTF-8 pour la console
				mEncoding = NkEncoding::NK_Encoding_UTF8;
				return (encoding == NkEncoding::NK_Encoding_UTF8 || encoding == NkEncoding::NK_Encoding_System_Default);
#endif
			}

			/** @brief Encodage retenu par SetEncoding. */
			NkEncoding GetEncoding() const override {
				return mEncoding;
			}

		private:
			NkEncoding mEncoding = NkEncoding::NK_Encoding_System_Default; ///< Encodage retenu par SetEncoding.
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			HANDLE mHandle; ///< Handle du flux standard (non utilisé par ReadRaw et WriteRaw, voir le constructeur).
#else
			int mHandle; ///< Descripteur : 0 entrée, 1 sortie, 2 erreur.
#endif
			StreamType mType; ///< Le flux standard visé.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSTREAM_NKCONSOLESTREAM_H__
