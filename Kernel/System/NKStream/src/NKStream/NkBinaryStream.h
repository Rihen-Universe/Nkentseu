// =============================================================================
// NKStream/NkBinaryStream.h
// Flux en mémoire : un tampon d'octets qui grandit à l'écriture.
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// License : Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKSTREAM_NKBINARYSTREAM_H__
#define __NKENTSEU_NKSTREAM_NKBINARYSTREAM_H__

/**
 * @file NkBinaryStream.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le flux en mémoire (NkBinaryStream) : un tampon d'octets emprunté ou possédé, qui grandit à l'écriture.
 * @ingroup NKStream
 */

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkPlatformInline.h"
#include "NKCore/NkTypes.h"
#include "NKMemory/NkFunction.h" // memory::NkCopy : les copies d'octets passent par le noyau, pas par <cstring>

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

#include "NKStream/NkStream.h"

namespace nkentseu {

	/**
	 * @class NkBinaryStream
	 * @brief Flux en mémoire : lecture et écriture dans un tampon d'octets.
	 *
	 * Deux façons de le construire :
	 *  - sur un tampon EMPRUNTÉ (`NkBinaryStream(data, capacity)`) : le flux écrit dedans tant qu'il y a la place,
	 *    sans le libérer ; s'il doit grandir, il copie le contenu dans un tampon neuf qu'il possède désormais ;
	 *  - avec un tampon POSSÉDÉ (`NkBinaryStream(capacity)`) : alloué et libéré par le flux.
	 *
	 * Le contenu commence vide (Size() vaut 0) même sur un tampon emprunté déjà rempli : on y écrit, puis on relit
	 * après Seek(0). Open et Close n'ont pas d'effet : le flux est toujours ouvert.
	 *
	 * @ingroup NKStream
	 */
	class NKSTREAM_API NkBinaryStream : public NkStream {
		public:
			/**
			 * @brief Flux sur un tampon emprunté (ou sans tampon : il en allouera un à la première écriture).
			 * @param data     Tampon de l'appelant, qui doit vivre plus longtemps que le flux ; nullptr accepté.
			 * @param capacity Taille du tampon, en octets.
			 */
			NkBinaryStream(void *data = nullptr, usize capacity = 0)
				: mBuffer(static_cast<uint8 *>(data)), mCapacity(capacity), mSize(0), mPosition(0), mOwned(false) {
			}

			/**
			 * @brief Flux qui possède son tampon, alloué ici.
			 * @param capacity Capacité initiale, en octets (le tampon grandit ensuite à l'écriture).
			 */
			NkBinaryStream(usize capacity)
				: mBuffer(new uint8[capacity]), mCapacity(capacity), mSize(0), mPosition(0), mOwned(true) {
			}

			/** @brief Libère le tampon s'il appartient au flux ; un tampon emprunté reste à l'appelant. */
			~NkBinaryStream() override {
				if (mOwned) {
					delete[] mBuffer;
				}
			}

			/**
			 * @brief Sans effet : un flux mémoire est toujours ouvert.
			 * @return true.
			 */
			bool Open(const char *, uint32) override {
				return true;
			}

			/** @brief Sans effet : la mémoire n'est PAS libérée (elle l'est par le destructeur). */
			void Close() override {
			}

			/** @brief Toujours vrai. */
			bool IsOpen() const override {
				return true;
			}

			/**
			 * @brief Copie des octets du contenu vers `buffer`, depuis la position courante.
			 * @return Nombre d'octets copiés : au plus ce qui reste entre la position et la fin du contenu.
			 */
			usize ReadRaw(void *buffer, usize byteCount) override {
				const usize available = mSize - mPosition;
				const usize toRead = (byteCount > available) ? available : byteCount;

				memory::NkCopy(buffer, mBuffer + mPosition, toRead);
				mPosition += toRead;
				return toRead;
			}

			/**
			 * @brief Écrit des octets à la position courante ; le tampon grandit si besoin (capacité doublée).
			 * @return `byteCount` : l'écriture en mémoire ne s'arrête pas en route.
			 */
			usize WriteRaw(const void *data, usize byteCount) override {
				EnsureCapacity(mPosition + byteCount);

				memory::NkCopy(mBuffer + mPosition, data, byteCount);
				mPosition += byteCount;
				if (mPosition > mSize) {
					mSize = mPosition;
				}
				return byteCount;
			}

			/**
			 * @brief Place la position courante.
			 * @param position Position en octets ; la fin du contenu (Size()) est permise.
			 * @return false si la position dépasse la fin du contenu.
			 */
			bool Seek(usize position) override {
				if (position > mSize) {
					return false;
				}
				mPosition = position;
				return true;
			}

			/** @brief Position courante, en octets. */
			usize Tell() const override {
				return mPosition;
			}

			/** @brief Taille du contenu écrit (ou fixé par Resize), en octets ; pas la capacité. */
			usize Size() const override {
				return mSize;
			}

			/** @brief Vrai si la position est à la fin du contenu. */
			bool IsEOF() const override {
				return mPosition >= mSize;
			}

			/**
			 * @fn Resize
			 * @brief Fixe la taille du contenu ; le tampon grandit si besoin. Les octets ajoutés ne sont PAS mis à
			 *        zéro.
			 * @param newSize Nouvelle taille, en octets.
			 */
			void Resize(usize newSize) {
				EnsureCapacity(newSize);
				mSize = newSize;
			}

			/**
			 * @fn Reserve
			 * @brief Agrandit la capacité à l'avance (sans changer le contenu ni sa taille).
			 * @param newCapacity Capacité voulue ; sans effet si elle est déjà atteinte.
			 */
			void Reserve(usize newCapacity) {
				if (newCapacity > mCapacity) {
					Reallocate(newCapacity);
				}
			}

			/**
			 * @fn Data
			 * @brief Début du tampon, en lecture.
			 * @return Pointeur valide jusqu'à la prochaine écriture qui fait grandir le tampon.
			 */
			const uint8 *Data() const {
				return mBuffer;
			}

			/**
			 * @fn Data
			 * @brief Début du tampon, en écriture.
			 * @return Pointeur valide jusqu'à la prochaine écriture qui fait grandir le tampon.
			 */
			uint8 *Data() {
				return mBuffer;
			}

		private:
			/**
			 * @brief Garantit au moins `required` octets de capacité (doublement, ou exactement `required` si plus
			 * grand).
			 * @param required Capacité voulue, en octets ; sans effet si la capacité suffit déjà.
			 */
			void EnsureCapacity(usize required) {
				if (required > mCapacity) {
					usize newCapacity = mCapacity * 2;
					if (newCapacity < required) {
						newCapacity = required;
					}
					Reallocate(newCapacity);
				}
			}

			/**
			 * @brief Passe sur un tampon neuf possédé par le flux, en recopiant le contenu.
			 * @param newCapacity Capacité du tampon neuf, en octets.
			 */
			void Reallocate(usize newCapacity) {
				uint8 *newBuffer = new uint8[newCapacity];
				if (mBuffer && mSize > 0) {
					memory::NkCopy(newBuffer, mBuffer, mSize);
				}

				// Un tampon emprunté n'est jamais libéré ici : il reste à l'appelant.
				if (mOwned) {
					delete[] mBuffer;
				}
				mBuffer = newBuffer;
				mCapacity = newCapacity;
				mOwned = true;
			}

			uint8 *mBuffer;	 ///< Tampon (emprunté ou possédé, voir mOwned).
			usize mCapacity; ///< Capacité du tampon, en octets.
			usize mSize;	 ///< Taille du contenu, en octets.
			usize mPosition; ///< Position courante, en octets.
			bool mOwned;	 ///< Vrai si le flux doit libérer mBuffer.
	};

} // namespace nkentseu

#endif // __NKENTSEU_NKSTREAM_NKBINARYSTREAM_H__
