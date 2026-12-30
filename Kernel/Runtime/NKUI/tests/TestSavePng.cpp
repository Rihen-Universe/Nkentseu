// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestSavePng.cpp
// @Brief   NkUICPURenderer::SavePNG écrit un vrai fichier PNG, relu ici octet par octet.
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  LE DÉFAUT (relevé le 24/12/2026 pendant la doc) : SavePNG écrivait un PPM (P6, sans alpha) nommé « <path>.ppm » ;
//  aucun fichier PNG n'était produit.
//
//  CE QUE CE BANC MESURE : un rendu de 5 x 3 pixels au motif connu, enregistré dans Build/banc_nkui_savepng.png,
//  puis relu par un lecteur écrit ICI (sans code commun avec le produit) : signature PNG, IHDR (5 x 3, 8 bits,
//  RVBA), CRC de chaque morceau, flux zlib (en-tête, blocs stockés, Adler-32), chaque ligne au filtre 0 et chaque
//  pixel égal à l'octet près, IEND. Avant la correction, le fichier n'existe pas (seul « .png.ppm » est écrit) :
//  rouge. Le lecteur ne sait lire que les blocs stockés (sans compression), ceux qu'écrit SavePNG.
// =============================================================================

#include "NkUIBanc.h"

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

	unsigned int Lire32(const unsigned char *p) {
		return (static_cast<unsigned int>(p[0]) << 24) | (static_cast<unsigned int>(p[1]) << 16) |
			   (static_cast<unsigned int>(p[2]) << 8) | static_cast<unsigned int>(p[3]);
	}

	const int kW = 5;
	const int kH = 3;
	unsigned char sFichier[8192];
	unsigned char sZlib[8192];
	unsigned char sBrut[8192];

} // namespace

NKUI_BANC(SavePng) {
	int fautes = 0;
	NkUICPURenderer rendu;
	if (!rendu.Init(kW, kH)) {
		NKUI_VERIFIE(fautes, false, "NkUICPURenderer::Init");
		return fautes;
	}
	unsigned char *px = const_cast<unsigned char *>(rendu.GetPixels());
	for (int i = 0; i < kW * kH * 4; ++i)
		px[i] = static_cast<unsigned char>((i * 37 + 11) & 255);

	const char *chemin = "Build/banc_nkui_savepng.png";
	::remove(chemin);
	NKUI_VERIFIE(fautes, rendu.SavePNG(chemin), "SavePNG rend vrai");
	FILE *f = ::fopen(chemin, "rb");
	NKUI_VERIFIE(fautes, f != nullptr, "le fichier existe sous le nom donné");
	if (!f)
		return fautes;
	const unsigned long n = static_cast<unsigned long>(::fread(sFichier, 1, sizeof(sFichier), f));
	::fclose(f);
	::printf("    %lu octets lus\n", n);
	const unsigned char signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	NKUI_VERIFIE(fautes, n > 8 && ::memcmp(sFichier, signature, 8) == 0, "signature PNG");

	unsigned long pos = 8, zn = 0;
	bool ihdr = false, iend = false, crcJustes = true;
	while (pos + 12 <= n && !iend) {
		const unsigned int len = Lire32(sFichier + pos);
		const unsigned char *type = sFichier + pos + 4;
		if (pos + 12 + len > n)
			break;
		const unsigned char *donnees = sFichier + pos + 8;
		if (Crc32(type, len + 4) != Lire32(donnees + len))
			crcJustes = false;
		if (::memcmp(type, "IHDR", 4) == 0) {
			ihdr = (len == 13 && Lire32(donnees) == static_cast<unsigned int>(kW) &&
					Lire32(donnees + 4) == static_cast<unsigned int>(kH) && donnees[8] == 8 && donnees[9] == 6 &&
					donnees[10] == 0 && donnees[11] == 0 && donnees[12] == 0);
		} else if (::memcmp(type, "IDAT", 4) == 0) {
			if (zn + len <= sizeof(sZlib)) {
				::memcpy(sZlib + zn, donnees, len);
				zn += len;
			}
		} else if (::memcmp(type, "IEND", 4) == 0) {
			iend = true;
		}
		pos += 12 + len;
	}
	NKUI_VERIFIE(fautes, ihdr, "IHDR : 5 x 3, 8 bits, RVBA, sans entrelacement");
	NKUI_VERIFIE(fautes, crcJustes, "le CRC de chaque morceau est juste");
	NKUI_VERIFIE(fautes, iend, "IEND termine le fichier");

	// zlib : en-tête, blocs stockés, Adler-32
	bool zlibJuste = zn >= 6 && (sZlib[0] & 0x0F) == 8 && ((sZlib[0] << 8) | sZlib[1]) % 31 == 0;
	unsigned long zp = 2, bn = 0;
	bool fin = false;
	while (zlibJuste && !fin && zp < zn) {
		const unsigned char entete = sZlib[zp++];
		fin = (entete & 1) != 0;
		if (((entete >> 1) & 3) != 0 || zp + 4 > zn) {
			zlibJuste = false;
			break;
		}
		const unsigned int len = sZlib[zp] | (sZlib[zp + 1] << 8);
		const unsigned int nlen = sZlib[zp + 2] | (sZlib[zp + 3] << 8);
		zp += 4;
		if ((len ^ 0xFFFFu) != nlen || zp + len > zn || bn + len > sizeof(sBrut)) {
			zlibJuste = false;
			break;
		}
		::memcpy(sBrut + bn, sZlib + zp, len);
		bn += len;
		zp += len;
	}
	unsigned int a = 1, b = 0;
	for (unsigned long i = 0; i < bn; ++i) {
		a = (a + sBrut[i]) % 65521u;
		b = (b + a) % 65521u;
	}
	zlibJuste = zlibJuste && fin && zp + 4 <= zn && Lire32(sZlib + zp) == ((b << 16) | a);
	NKUI_VERIFIE(fautes, zlibJuste, "flux zlib : en-tête, blocs stockés, Adler-32 juste");
	NKUI_VERIFIE(fautes, bn == static_cast<unsigned long>(kH * (1 + kW * 4)), "taille des données : 3 x (1 + 5 x 4)");
	bool pixels = bn == static_cast<unsigned long>(kH * (1 + kW * 4));
	for (int y = 0; pixels && y < kH; ++y) {
		const unsigned char *ligne = sBrut + y * (1 + kW * 4);
		if (ligne[0] != 0 || ::memcmp(ligne + 1, px + y * kW * 4, kW * 4) != 0)
			pixels = false;
	}
	NKUI_VERIFIE(fautes, pixels, "chaque ligne au filtre 0, chaque pixel égal à l'octet près");
	rendu.Destroy();
	return fautes;
}
