/**
 * @file TestSavePng.cpp
 * @brief NkUICPURenderer::SavePNG écrit un vrai fichier PNG, relu ici octet par octet.
 * @details LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : SavePNG écrivait un PPM (P6, sans alpha) nommé « <path>.ppm » ;
 *          aucun fichier PNG n'était produit.
 *
 *          CE QUE CE BANC MESURE : un rendu de 5 x 3 pixels au motif connu, enregistré dans Build/banc_nkui_savepng.png,
 *          puis relu par un lecteur écrit ICI (sans code commun avec le produit) : signature PNG, IHDR (5 x 3, 8 bits,
 *          RVBA), CRC de chaque morceau, flux zlib (en-tête, blocs stockés, Adler-32), chaque ligne au filtre 0 et chaque
 *          pixel égal à l'octet près, IEND. Avant la correction, le fichier n'existe pas (seul « .png.ppm » est écrit) :
 *          rouge. Le lecteur ne sait lire que les blocs stockés (sans compression), ceux qu'écrit SavePNG.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include "NKUI/NkUIRenderer.h"

#include <cstdio>
#include <cstring>

using namespace nkentseu::nkui;

namespace {

	unsigned int Crc32(const unsigned char *d, unsigned long n) {
		unsigned int c = 0xFFFFFFFFu;
		for (unsigned long i = 0; i < n; ++i) {
			c ^= d[i];
			for (int k = 0; k < 8; ++k)
				c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
		}
		return c ^ 0xFFFFFFFFu;
	}

	unsigned int Read32(const unsigned char *p) {
		return (static_cast<unsigned int>(p[0]) << 24) | (static_cast<unsigned int>(p[1]) << 16) |
			   (static_cast<unsigned int>(p[2]) << 8) | static_cast<unsigned int>(p[3]);
	}

	const int kW = 5;
	const int kH = 3;
	unsigned char sFile[8192];
	unsigned char sZlib[8192];
	unsigned char sRaw[8192];

} // namespace

NKUI_BENCH(SavePng) {
	int failures = 0;
	NkUICPURenderer rendered;
	if (!rendered.Init(kW, kH)) {
		NKUI_CHECK(failures, false, "NkUICPURenderer::Init");
		return failures;
	}
	unsigned char *px = const_cast<unsigned char *>(rendered.GetPixels());
	for (int i = 0; i < kW * kH * 4; ++i)
		px[i] = static_cast<unsigned char>((i * 37 + 11) & 255);

	const char *path = "Build/banc_nkui_savepng.png";
	::remove(path);
	NKUI_CHECK(failures, rendered.SavePNG(path), "SavePNG rend vrai");
	FILE *f = ::fopen(path, "rb");
	NKUI_CHECK(failures, f != nullptr, "le fichier existe sous le nom donné");
	if (!f)
		return failures;
	const unsigned long n = static_cast<unsigned long>(::fread(sFile, 1, sizeof(sFile), f));
	::fclose(f);
	::printf("    %lu octets lus\n", n);
	const unsigned char signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	NKUI_CHECK(failures, n > 8 && ::memcmp(sFile, signature, 8) == 0, "signature PNG");

	unsigned long pos = 8, zn = 0;
	bool ihdr = false, iend = false, crcCorrect = true;
	while (pos + 12 <= n && !iend) {
		const unsigned int len = Read32(sFile + pos);
		const unsigned char *type = sFile + pos + 4;
		if (pos + 12 + len > n)
			break;
		const unsigned char *data = sFile + pos + 8;
		if (Crc32(type, len + 4) != Read32(data + len))
			crcCorrect = false;
		if (::memcmp(type, "IHDR", 4) == 0) {
			ihdr = (len == 13 && Read32(data) == static_cast<unsigned int>(kW) &&
					Read32(data + 4) == static_cast<unsigned int>(kH) && data[8] == 8 && data[9] == 6 &&
					data[10] == 0 && data[11] == 0 && data[12] == 0);
		} else if (::memcmp(type, "IDAT", 4) == 0) {
			if (zn + len <= sizeof(sZlib)) {
				::memcpy(sZlib + zn, data, len);
				zn += len;
			}
		} else if (::memcmp(type, "IEND", 4) == 0) {
			iend = true;
		}
		pos += 12 + len;
	}
	NKUI_CHECK(failures, ihdr, "IHDR : 5 x 3, 8 bits, RVBA, sans entrelacement");
	NKUI_CHECK(failures, crcCorrect, "le CRC de chaque morceau est juste");
	NKUI_CHECK(failures, iend, "IEND termine le fichier");

	// zlib : en-tête, blocs stockés, Adler-32
	bool zlibCorrect = zn >= 6 && (sZlib[0] & 0x0F) == 8 && ((sZlib[0] << 8) | sZlib[1]) % 31 == 0;
	unsigned long zp = 2, bn = 0;
	bool end = false;
	while (zlibCorrect && !end && zp < zn) {
		const unsigned char header = sZlib[zp++];
		end = (header & 1) != 0;
		if (((header >> 1) & 3) != 0 || zp + 4 > zn) {
			zlibCorrect = false;
			break;
		}
		const unsigned int len = sZlib[zp] | (sZlib[zp + 1] << 8);
		const unsigned int nlen = sZlib[zp + 2] | (sZlib[zp + 3] << 8);
		zp += 4;
		if ((len ^ 0xFFFFu) != nlen || zp + len > zn || bn + len > sizeof(sRaw)) {
			zlibCorrect = false;
			break;
		}
		::memcpy(sRaw + bn, sZlib + zp, len);
		bn += len;
		zp += len;
	}
	unsigned int a = 1, b = 0;
	for (unsigned long i = 0; i < bn; ++i) {
		a = (a + sRaw[i]) % 65521u;
		b = (b + a) % 65521u;
	}
	zlibCorrect = zlibCorrect && end && zp + 4 <= zn && Read32(sZlib + zp) == ((b << 16) | a);
	NKUI_CHECK(failures, zlibCorrect, "flux zlib : en-tête, blocs stockés, Adler-32 juste");
	NKUI_CHECK(failures, bn == static_cast<unsigned long>(kH * (1 + kW * 4)), "taille des données : 3 x (1 + 5 x 4)");
	bool pixels = bn == static_cast<unsigned long>(kH * (1 + kW * 4));
	for (int y = 0; pixels && y < kH; ++y) {
		const unsigned char *row = sRaw + y * (1 + kW * 4);
		if (row[0] != 0 || ::memcmp(row + 1, px + y * kW * 4, kW * 4) != 0)
			pixels = false;
	}
	NKUI_CHECK(failures, pixels, "chaque ligne au filtre 0, chaque pixel égal à l'octet près");
	rendered.Destroy();
	return failures;
}
