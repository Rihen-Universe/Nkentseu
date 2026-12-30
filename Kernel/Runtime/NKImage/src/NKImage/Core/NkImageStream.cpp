/**
 * @file NkImageStream.cpp
 * @brief NkImageStream : le tampon binaire de lecture et d'écriture des codecs d'image (curseur de lecture,
 *        tampon d'écriture qui grandit, entiers petit-boutiens et gros-boutiens).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Core/NkImage.h"
#include "NKImage/Core/NkImageMemory.h" // NkImageFree, NkImageCopyBytes, NkImageRealloc

namespace nkentseu {
	using namespace nkentseu::memory;

	// =========================================================================
	//  §3  NkImageStream — buffer de lecture/écriture binaire
	//      Utilisé par tous les codecs pour lire/écrire les fichiers images.
	//      Mode lecture  : construit avec (data, size), curseur mRdPos.
	//      Mode écriture : construit sans argument, buffer dynamique mWrBuf.
	// =========================================================================

	// -------------------------------------------------------------------------
	//  3.1  Gestion de la capacité du buffer d'écriture
	// -------------------------------------------------------------------------

	/**
	 * Libère le tampon d'écriture que personne n'a pris (TakeBuffer le met à nul quand il le donne).
	 * 25/12/2026 : avant, le destructeur ne faisait rien et ce tampon fuyait.
	 */
	NkImageStream::~NkImageStream() noexcept {
		NkImageFree(mWrBuf);
		mWrBuf = nullptr;
		mWrSize = 0;
		mWrCap = 0;
	}

	/**
	 * Agrandit le buffer d'écriture pour pouvoir accueillir `needed` octets
	 * supplémentaires.
	 *
	 * Stratégie de doublage de capacité :
	 *   - Capacité initiale : 4096 octets (4 KiB, page typique)
	 *   - Doublage jusqu'à atteindre la taille requise
	 * Cette stratégie amortit le coût des réallocations en O(log n).
	 *
	 * @param needed  Nombre d'octets supplémentaires à garantir.
	 * @return true si la réallocation a réussi (ou si elle n'était pas nécessaire).
	 */
	bool NkImageStream::Grow(usize needed) noexcept {
		// Capacité déjà suffisante → rien à faire
		if (mWrSize + needed <= mWrCap)
			return true;

		// Calcul de la nouvelle capacité par doublage
		usize nc = mWrCap ? mWrCap * 2 : 4096;
		while (nc < mWrSize + needed)
			nc *= 2;

		// Réallocation via l'allocateur NKMemory
		uint8 *nb = static_cast<uint8 *>(NkImageRealloc(mWrBuf, mWrCap, nc));
		if (!nb)
			return false; // échec d'allocation

		mWrBuf = nb;
		mWrCap = nc;
		return true;
	}

	// -------------------------------------------------------------------------
	//  3.2  Primitives de lecture
	// -------------------------------------------------------------------------

	/**
	 * Lit 1 octet non signé à la position courante et avance le curseur.
	 * Si hors bornes, positionne mError=true et retourne 0.
	 */
	uint8 NkImageStream::ReadU8() noexcept {
		if (mRdPos >= mRdSize) {
			mError = true;
			return 0;
		}
		return mRdData[mRdPos++];
	}

	/**
	 * Lit 2 octets en big-endian (réseau) : octet haut en premier.
	 * Utilisé par PNG et JPEG qui suivent la convention réseau.
	 */
	uint16 NkImageStream::ReadU16BE() noexcept {
		if (mRdPos + 2 > mRdSize) {
			mError = true;
			return 0;
		}
		uint16 v = (uint16(mRdData[mRdPos]) << 8) | mRdData[mRdPos + 1];
		mRdPos += 2;
		return v;
	}

	/**
	 * Lit 2 octets en little-endian : octet bas en premier.
	 * Utilisé par BMP, TGA, QOI, EXR.
	 */
	uint16 NkImageStream::ReadU16LE() noexcept {
		if (mRdPos + 2 > mRdSize) {
			mError = true;
			return 0;
		}
		uint16 v = mRdData[mRdPos] | (uint16(mRdData[mRdPos + 1]) << 8);
		mRdPos += 2;
		return v;
	}

	/**
	 * Lit 4 octets en big-endian.
	 * Ordre : [MSB][...][...][LSB].
	 */
	uint32 NkImageStream::ReadU32BE() noexcept {
		if (mRdPos + 4 > mRdSize) {
			mError = true;
			return 0;
		}
		uint32 v = (uint32(mRdData[mRdPos]) << 24) | (uint32(mRdData[mRdPos + 1]) << 16) |
				   (uint32(mRdData[mRdPos + 2]) << 8) | uint32(mRdData[mRdPos + 3]);
		mRdPos += 4;
		return v;
	}

	/**
	 * Lit 4 octets en little-endian.
	 * Ordre : [LSB][...][...][MSB].
	 */
	uint32 NkImageStream::ReadU32LE() noexcept {
		if (mRdPos + 4 > mRdSize) {
			mError = true;
			return 0;
		}
		uint32 v = uint32(mRdData[mRdPos]) | (uint32(mRdData[mRdPos + 1]) << 8) | (uint32(mRdData[mRdPos + 2]) << 16) |
				   (uint32(mRdData[mRdPos + 3]) << 24);
		mRdPos += 4;
		return v;
	}

	/**
	 * Lit 2 octets big-endian et les interprète comme un entier signé 16 bits.
	 * Utilisé par les codecs EXR pour les champs signés.
	 */
	int16 NkImageStream::ReadI16BE() noexcept {
		return int16(ReadU16BE());
	}

	/**
	 * Lit 4 octets little-endian et les interprète comme un entier signé 32 bits.
	 * Utilisé par BMP (dimensions peuvent être négatives pour le flip vertical).
	 */
	int32 NkImageStream::ReadI32LE() noexcept {
		return int32(ReadU32LE());
	}

	/**
	 * Lit exactement `n` octets dans le buffer `dst`.
	 *
	 * Si `dst` est nullptr, le curseur avance quand même (skip).
	 * Si `n` dépasse la fin du buffer, mError est positionné et on lit
	 * ce qui reste (retourne le nombre d'octets effectivement lus).
	 *
	 * @param dst  Destination (peut être nullptr pour avancer sans copier).
	 * @param n    Nombre d'octets souhaités.
	 * @return     Nombre d'octets réellement copiés/avancés.
	 */
	usize NkImageStream::ReadBytes(uint8 *dst, usize n) noexcept {
		if (mRdPos + n > mRdSize) {
			mError = true;
			n = mRdSize - mRdPos; // tronqué à ce qui reste
		}
		if (dst)
			NkImageCopyBytes(dst, mRdData + mRdPos, n);
		mRdPos += n;
		return n;
	}

	/**
	 * Avance le curseur de `n` octets sans copier.
	 * Si `n` dépasse la fin, le curseur se positionne à la fin et mError=true.
	 */
	void NkImageStream::Skip(usize n) noexcept {
		if (mRdPos + n > mRdSize) {
			mError = true;
			mRdPos = mRdSize;
		} else {
			mRdPos += n;
		}
	}

	/**
	 * Positionne le curseur de lecture à l'offset absolu `pos` depuis le début.
	 * Si `pos` > taille, positionne à la fin et mError=true.
	 */
	void NkImageStream::Seek(usize pos) noexcept {
		if (pos > mRdSize) {
			mError = true;
			mRdPos = mRdSize;
		} else {
			mRdPos = pos;
		}
	}

	// -------------------------------------------------------------------------
	//  3.3  Primitives d'écriture
	// -------------------------------------------------------------------------

	/**
	 * Écrit 1 octet dans le buffer de sortie.
	 * Appelle Grow(1) pour garantir la capacité.
	 */
	bool NkImageStream::WriteU8(uint8 v) noexcept {
		if (!Grow(1))
			return false;
		mWrBuf[mWrSize++] = v;
		return true;
	}

	/**
	 * Écrit 2 octets en big-endian.
	 * Octet de poids fort en premier (convention réseau PNG/JPEG).
	 */
	bool NkImageStream::WriteU16BE(uint16 v) noexcept {
		uint8 b[2] = {uint8(v >> 8), uint8(v)};
		return WriteBytes(b, 2);
	}

	/**
	 * Écrit 2 octets en little-endian.
	 * Octet de poids faible en premier (BMP, TGA, QOI).
	 */
	bool NkImageStream::WriteU16LE(uint16 v) noexcept {
		uint8 b[2] = {uint8(v), uint8(v >> 8)};
		return WriteBytes(b, 2);
	}

	/**
	 * Écrit 4 octets en big-endian.
	 */
	bool NkImageStream::WriteU32BE(uint32 v) noexcept {
		uint8 b[4] = {uint8(v >> 24), uint8(v >> 16), uint8(v >> 8), uint8(v)};
		return WriteBytes(b, 4);
	}

	/**
	 * Écrit 4 octets en little-endian.
	 */
	bool NkImageStream::WriteU32LE(uint32 v) noexcept {
		uint8 b[4] = {uint8(v), uint8(v >> 8), uint8(v >> 16), uint8(v >> 24)};
		return WriteBytes(b, 4);
	}

	/**
	 * Écrit 4 octets little-endian signés (cast transparent vers uint32).
	 */
	bool NkImageStream::WriteI32LE(int32 v) noexcept {
		return WriteU32LE(uint32(v));
	}

	/**
	 * Écrit `n` octets depuis `src` dans le buffer de sortie.
	 * Appelle Grow(n) pour garantir la capacité avant la copie.
	 *
	 * @param src  Données à écrire (doit être non-null et de taille >= n).
	 * @param n    Nombre d'octets à écrire.
	 */
	bool NkImageStream::WriteBytes(const uint8 *src, usize n) noexcept {
		if (!Grow(n))
			return false;
		NkImageCopyBytes(mWrBuf + mWrSize, src, n);
		mWrSize += n;
		return true;
	}

	// TakeBuffer() est inline dans le header — transfert de propriété du buffer.

} // namespace nkentseu
