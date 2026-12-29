// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// TestCompositeGlyphs.cpp
// =============================================================================
// Description :
//   LES COURBES D'UN GLYPHE COMPOSE SE TRANSLATENT AVEC LEUR COMPOSANT.
//
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (05/11/2026)
// =============================================================================
//  Rodolf : « dans l'application, quand tu mets "...", le troisieme point est toujours mal affiche ». La cause
//  n'etait ni la mesure, ni la decoupe : DecodeCompositeGlyph (NkFontParser.cpp) appliquait la matrice du composant
//  au point de controle des courbes SANS y ajouter le decalage (dx, dy), alors qu'il l'ajoutait au sommet. L'ellipse
//  « … » d'Inter est composee de trois points decales ; le premier (decalage nul) etait juste, les deux autres
//  gardaient leur point de controle a l'origine : un point rond devenu une trainee. Les accents (é, ü...) etaient
//  deformes de la meme facon.
//
//  CE QUE LE BANC MESURE : pour chaque courbe de chaque contour, le point de controle reste dans la boite du contour
//  (agrandie de 60 % de sa taille : une courbe quadratique deborde un peu des sommets, jamais d'un point entier).
//  Le NEGATIF est dans le meme binaire : le defaut est REPRODUIT sur une copie du glyphe (le point de controle du
//  dernier contour ramene a l'origine), et la mesure doit le voir.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFont/Core/NkFontParser.h"
#include "NKFont/Embedded/NkFontEmbedded.h"

using namespace nkentseu;
using namespace nkentseu::nkfont;

namespace {

	/// Nombre de courbes dont le point de controle sort de la boite de son contour.
	int StrayGlyphs(const NkFontVertexBuffer &b) {
		int stray = 0;
		nkft_uint32 begin = 0;
		while (begin < b.count) {
			nkft_uint32 end = begin + 1;
			while (end < b.count && b.verts[end].type != NK_FONT_VERTEX_MOVE)
				++end;
			int minx = 32767, miny = 32767, maxx = -32768, maxy = -32768;
			for (nkft_uint32 i = begin; i < end; ++i) {
				const NkFontVertex &v = b.verts[i];
				minx = v.x < minx ? v.x : minx;
				maxx = v.x > maxx ? v.x : maxx;
				miny = v.y < miny ? v.y : miny;
				maxy = v.y > maxy ? v.y : maxy;
			}

			const int mx = (maxx - minx) * 6 / 10 + 8, my = (maxy - miny) * 6 / 10 + 8;
			for (nkft_uint32 i = begin; i < end; ++i) {
				const NkFontVertex &v = b.verts[i];
				if (v.type == NK_FONT_VERTEX_CURVE &&
					(v.cx < minx - mx || v.cx > maxx + mx || v.cy < miny - my || v.cy > maxy + my))
					++stray;
			}

			begin = end;
		}

		return stray;
	}

	int Outlines(const NkFontVertexBuffer &b) {
		int n = 0;
		for (nkft_uint32 i = 0; i < b.count; ++i)
			if (b.verts[i].type == NK_FONT_VERTEX_MOVE)
				++n;
		return n;
	}

} // namespace

/// Les temoins ; `temoin` est celui de la suite (TestAtlasWithoutConfig.cpp).
void NkTestsCompositeGlyphs(void (*check)(bool, const char *)) {
	const NkEmbeddedFontData *font = NkFontEmbedded::GetData(NkEmbeddedFontId::NK_EmbeddedFontId_Inter);
	nkft_uint32 size = 0;
	nkft_uint8 *bytes = font ? NkFontEmbedded::DecompressData(*font, &size) : nullptr;
	check(bytes != nullptr && size > 0, "glyphes composes : Inter se decompresse");
	if (!bytes)
		return;
	NkFontFaceInfo info;
	const bool open = NkInitFontFace(&info, bytes, size);
	check(open, "glyphes composes : Inter s'ouvre");
	if (open) {
		static NkFontVertexBuffer shape, copy; // 2048 sommets : pas sur la pile

		struct Case {
				nkft_uint32 cp;
				const char *name;
		};

		const Case cases[] = {{0x2026, "l'ellipse « … »"}, {0x00E9, "é"}, {0x00FC, "ü"}, {0x00E0, "à"}, {0x00EA, "ê"}};
		for (const Case &c : cases) {
			const NkGlyphId g = NkFindGlyphIndex(&info, c.cp);
			const bool read = g != 0 && NkGetGlyphShape(&info, g, &shape) && shape.count > 0;
			char label[160];
			int k = 0;
			for (const char *p = "glyphes composes : les points de controle de "; *p && k < 100; ++p)
				label[k++] = *p;
			for (const char *p = c.name; *p && k < 150; ++p)
				label[k++] = *p;
			label[k] = '\0';
			check(read && StrayGlyphs(shape) == 0, label);
			if (c.cp == 0x2026) {
				check(read && Outlines(shape) >= 3, "glyphes composes : l'ellipse a ses trois points (trois contours)");

				// NEGATIF : le defaut remis sur une copie (point de controle du dernier contour ramene a l'origine)
				copy = shape;
				nkft_uint32 last = 0;
				for (nkft_uint32 i = 0; i < copy.count; ++i)
					if (copy.verts[i].type == NK_FONT_VERTEX_MOVE)
						last = i;
				for (nkft_uint32 i = last; i < copy.count; ++i)
					if (copy.verts[i].type == NK_FONT_VERTEX_CURVE) {
						copy.verts[i].cx = 0;
						copy.verts[i].cy = 0;
					}
				check(read && StrayGlyphs(copy) > 0,
					  "NEGATIF : le defaut remis (controle a l'origine) est vu par la mesure");
			}
		}
	}

	NkFontEmbedded::FreeDecompressedData(bytes);
}
