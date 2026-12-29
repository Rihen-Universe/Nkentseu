// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// TestAtlasSdf.cpp
// =============================================================================
// Description :
//   L'ATLAS SDF : CHAQUE GLYPHE PORTE LE SDF DE SA PROPRE IMAGE.
//
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (14/10/2026) — L'ATLAS SDF CORROMPU
// =============================================================================
//  Signale par un apprenant (exercice « Le SDF, mesure », sprint 5), transmis par
//  la session du site : avec `atlas.sdfMode = true`, l'atlas sort corrompu.
//  La cause : `NkFontAtlas::Build` appelait
//
//      NkMakeSDFFromBitmap(dst, drawW, drawH, sdfDst, sdfSpread);
//
//  avec `dst` et `sdfDst` DANS l'atlas (pas de ligne = la largeur de l'ATLAS),
//  alors que la fonction lit `alpha[py * w + px]` et ecrit `sdfOut[py * w + px]`
//  avec w = la largeur du GLYPHE. Des que le glyphe est moins large que l'atlas
//  -- toujours --, elle lit et ecrit au mauvais endroit.
//
// =============================================================================
//  CE QUE CE BANC MESURE
// =============================================================================
//  (s1) la fonction a pas (`NkMakeSDFFromBitmapStride`) sur une image posee dans
//       un tampon plus large : le meme SDF que sur une copie contigue, et rien
//       d'ecrit hors du rectangle ;
//  (s2) l'atlas SDF, glyphe par glyphe : sa region est EXACTEMENT le SDF calcule
//       sur l'image de ce glyphe tiree d'un atlas ordinaire (meme police, meme
//       taille, meme reglage) -- une egalite a l'octet, pas un seuil ;
//  (s3) LE NEGATIF DANS LE MEME BINAIRE : l'appel d'avant (sans le pas) donne un
//       autre resultat sur au moins un glyphe. Sans lui, (s2) pourrait etre vert
//       parce que la mesure ne sait pas voir le defaut.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFont/Core/NkFontParser.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKFont/NkFont.h"

#include <cstdio>
#include <cstring>

using namespace nkentseu;

namespace {

	/// Le rectangle d'un glyphe dans un atlas (pixels), lu sur ses coordonnees de texture.
	struct Rect {
			int x = 0, y = 0, w = 0, h = 0;
	};

	Rect RectDe(const NkFontGlyph &g, int width, int height) {
		Rect r;
		r.x = static_cast<int>(g.u0 * static_cast<float>(width) + 0.5f);
		r.y = static_cast<int>(g.v0 * static_cast<float>(height) + 0.5f);
		r.w = static_cast<int>(g.u1 * static_cast<float>(width) + 0.5f) - r.x;
		r.h = static_cast<int>(g.v1 * static_cast<float>(height) + 0.5f) - r.y;
		return r;
	}

	/// Un atlas neuf (alpha ou SDF), la police a 18 px, sans sur-echantillonnage (les coordonnees de texture
	/// tombent alors sur des pixels entiers).
	NkFontAtlas *Atlas(const nkft_uint8 *bytes, nkft_uint32 size, bool sdf, NkFont **font) {
		NkFontAtlas *atlas = new NkFontAtlas();
		atlas->sdfMode = sdf;
		atlas->sdfSpread = 4;
		NkFontConfig cfg;
		cfg.oversampleH = 1;
		cfg.oversampleV = 1;
		*font = atlas->AddFontFromMemory(bytes, size, 18.f, &cfg);
		if (!*font || !atlas->Build()) {
			delete atlas;
			return nullptr;
		}

		return atlas;
	}

} // namespace

/// Les temoins du SDF ; `temoin` est celui de la suite (TestAtlasWithoutConfig.cpp).
void NkTestsAtlasSdf(void (*check)(bool, const char *), const nkft_uint8 *bytes, nkft_uint32 size) {
	std::printf("\n===== NKFont_Tests : l'atlas SDF =====\n");

	// ── (s1) la fonction a pas, sur une image posee dans un tampon plus large ──
	{
		const int step = 40, gx = 7, gy = 3, gw = 12, gh = 10, extent = 4;
		static nkft_uint8 source[step * 20], output[step * 20], copy[gw * gh], reference[gw * gh];
		std::memset(source, 0, sizeof(source));
		std::memset(output, 0, sizeof(output));
		for (int y = 3; y < 7; ++y) // un carre opaque de 4 x 4 dans l'image du glyphe
			for (int x = 4; x < 8; ++x)
				source[(gy + y) * step + gx + x] = 255;
		for (int y = 0; y < gh; ++y)
			for (int x = 0; x < gw; ++x)
				copy[y * gw + x] = source[(gy + y) * step + gx + x];
		nkfont::NkMakeSDFFromBitmap(copy, gw, gh, reference, extent);
		nkfont::NkMakeSDFFromBitmapStride(source + gy * step + gx, gw, gh, step, output + gy * step + gx, step, extent);
		bool same = true, outsideIntact = true;
		for (int y = 0; y < 20; ++y)
			for (int x = 0; x < step; ++x) {
				const bool inside = x >= gx && x < gx + gw && y >= gy && y < gy + gh;
				if (inside)
					same = same && output[y * step + x] == reference[(y - gy) * gw + (x - gx)];
				else
					outsideIntact = outsideIntact && output[y * step + x] == 0;
			}
		check(same && outsideIntact, "(s1) avec son pas, le SDF d'une image posee dans un tampon large est celui de sa "
									 "copie contigue, et rien n'est ecrit hors d'elle");
	}

	// ── (s2) et (s3) : l'atlas SDF, glyphe par glyphe ──
	NkFont *pNormal = nullptr, *pSdf = nullptr;
	NkFontAtlas *normal = Atlas(bytes, size, false, &pNormal);
	NkFontAtlas *sdf = Atlas(bytes, size, true, &pSdf);
	if (!normal || !sdf) {
		check(false, "(s2) les deux atlas (ordinaire et SDF) se construisent");
		delete normal;
		delete sdf;
		return;
	}

	nkft_uint8 *pxN = nullptr, *pxS = nullptr;
	nkft_int32 lN = 0, hN = 0, lS = 0, hS = 0;
	normal->GetTexDataAsAlpha8(&pxN, &lN, &hN);
	sdf->GetTexDataAsAlpha8(&pxS, &lS, &hS);
	const char *letters = "ABgWm?";
	int glyphs = 0, correct = 0, differentBefore = 0;
	for (const char *c = letters; *c; ++c) {
		const NkFontGlyph *gN = pNormal->FindGlyphNoFallback(static_cast<NkFontCodepoint>(*c));
		const NkFontGlyph *gS = pSdf->FindGlyphNoFallback(static_cast<NkFontCodepoint>(*c));
		if (!gN || !gS || !gN->visible || !gS->visible)
			continue;
		const Rect rN = RectDe(*gN, lN, hN), rS = RectDe(*gS, lS, hS);
		if (rN.w != rS.w || rN.h != rS.h || rN.w <= 0 || rN.h <= 0 || rN.w > 128 || rN.h > 128)
			continue;
		++glyphs;
		static nkft_uint8 image[128 * 128], expected[128 * 128], before[128 * 128 * 4];
		for (int y = 0; y < rN.h; ++y)
			for (int x = 0; x < rN.w; ++x)
				image[y * rN.w + x] = pxN[(rN.y + y) * lN + rN.x + x];
		nkfont::NkMakeSDFFromBitmap(image, rN.w, rN.h, expected, 4 /* l etendue des deux atlas (Atlas) */);
		bool same = true;
		for (int y = 0; y < rS.h && same; ++y)
			for (int x = 0; x < rS.w && same; ++x)
				same = pxS[(rS.y + y) * lS + rS.x + x] == expected[y * rS.w + x];
		correct += same ? 1 : 0;

		// L'APPEL D'AVANT, rejoue sur l'atlas ordinaire : la fonction sans pas, sur un pointeur dans l'atlas.
		// (Elle lit des lignes de la largeur du glyphe dans un tampon dont le pas est la largeur de l'atlas.)
		std::memset(before, 0, sizeof(before));
		nkfont::NkMakeSDFFromBitmap(pxN + rN.y * lN + rN.x, rN.w, rN.h, before,
									4 /* l etendue des deux atlas (Atlas) */);
		bool sameBefore = true;
		for (int y = 0; y < rN.h && sameBefore; ++y)
			for (int x = 0; x < rN.w && sameBefore; ++x)
				sameBefore = before[y * rN.w + x] == expected[y * rN.w + x];
		differentBefore += sameBefore ? 0 : 1;
	}

	std::printf(
		"  %d glyphe(s) compare(s), %d egal(aux) au SDF de leur image ; l'appel d'avant en rend %d different(s)\n",
		glyphs, correct, differentBefore);
	check(glyphs >= 4 && correct == glyphs,
		  "(s2) l'atlas SDF porte, pour chaque glyphe, le SDF de SA propre image, a l'octet pres");
	check(glyphs >= 4 && differentBefore > 0,
		  "(s3) NEGATIF : l'appel d'avant (sans le pas) donne un autre SDF sur au moins un glyphe");
	delete normal;
	delete sdf;
}
