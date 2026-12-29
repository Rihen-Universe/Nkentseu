// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkFontGlyphSource.cpp
// =============================================================================
// Description :
//   L'adaptateur NKFont -> NkIGlyphSource.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFont/Text/NkFontGlyphSource.h"
#include "NKFont/NkFont.h"
#include "NKLogger/NkLog.h"

#include <cstring>
#include <cstdio>

namespace nkentseu {

	namespace {

		/// Comparaison insensible a la casse (les noms de fontes le sont).
		int32 CmpCaseInsensitive(const char *a, const char *b) noexcept {
			if (!a || !b)
				return a == b ? 0 : 1;
			while (*a && *b) {
				const char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
				const char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
				if (ca != cb)
					return ca - cb;
				++a;
				++b;
			}

			return *a - *b;
		}

	} // namespace

	NkFontGlyphSource::~NkFontGlyphSource() noexcept {
		for (int32 i = 0; i < mFaceCount; ++i) {
			if (mFaces[i].ok)
				nkfont::NkFreeFontFace(&mFaces[i].info);
			if (mFaces[i].ttf) {
				if (mFaces[i].ownsTtf)
					memory::NkFree(mFaces[i].ttf);
				else
					NkFontEmbedded::FreeDecompressedData(mFaces[i].ttf);
			}

			mFaces[i].ttf = nullptr;
			mFaces[i].ok = false;
		}

		mFaceCount = 0;
		mActive = -1;
	}

	bool NkFontGlyphSource::AddFontFile(const char *family, int32 weight, const char *path) noexcept {
		if (!family || !*family || !path || !*path || mFaceCount >= kMaxFaces)
			return false;
		std::FILE *f = std::fopen(path, "rb");
		if (!f)
			return false;
		std::fseek(f, 0, SEEK_END);
		const long size = std::ftell(f);
		std::fseek(f, 0, SEEK_SET);
		if (size <= 0) {
			std::fclose(f);
			return false;
		}

		nkft_uint8 *buf = (nkft_uint8 *)memory::NkAlloc((usize)size);
		if (!buf) {
			std::fclose(f);
			return false;
		}

		const usize read = std::fread(buf, 1, (usize)size, f);
		std::fclose(f);
		if (read != (usize)size) {
			memory::NkFree(buf);
			return false;
		}

		Face &fa = mFaces[mFaceCount];
		std::strncpy(fa.family, family, sizeof(fa.family) - 1);
		fa.family[sizeof(fa.family) - 1] = 0;
		fa.weight = weight > 0 ? weight : 400;
		fa.ttf = buf;
		fa.ownsTtf = true;
		fa.ok = nkfont::NkInitFontFace(&fa.info, buf, (nkft_size)size, 0);
		if (!fa.ok) {
			memory::NkFree(buf);
			fa.ttf = nullptr;
			logger.Warn("[NkFontGlyphSource] « {0} » n'est pas une fonte lisible.", path);
			return false;
		}

		++mFaceCount;
		return true;
	}

	int32 NkFontGlyphSource::Open(const char *family, int32 weight) noexcept {
		if (!family || !*family)
			family = "Inter";

		// LA COUPE LA PLUS PROCHE de la graisse demandee, parmi celles deja
		// ouvertes pour cette famille. Prendre la premiere venue rendrait un
		// Regular a qui demande un Bold alors qu'on a les deux.
		int32 best = -1, minGap = 1 << 20;
		for (int32 i = 0; i < mFaceCount; ++i) {
			if (CmpCaseInsensitive(mFaces[i].family, family) != 0 || !mFaces[i].ok)
				continue;
			const int32 e = (mFaces[i].weight > weight) ? (mFaces[i].weight - weight) : (weight - mFaces[i].weight);
			if (e < minGap) {
				minGap = e;
				best = i;
			}
		}

		if (best >= 0)
			return best;
		for (int32 i = 0; i < mFaceCount; ++i)
			if (CmpCaseInsensitive(mFaces[i].family, family) == 0)
				return -1; // deja tentee, et elle a echoue
		if (mFaceCount >= kMaxFaces)
			return (mFaceCount > 0 && mFaces[0].ok) ? 0 : -1;

		// La police EMBARQUEE du meme nom, sinon Inter. C'est l'appelant qui dira
		// le repli : cette fonction rend seulement un indice.
		int32 embCount = 0;
		const NkEmbeddedFontData *all = NkFontEmbedded::GetAll(&embCount);
		NkEmbeddedFontId chosen = NkEmbeddedFontId::NK_EmbeddedFontId_Inter;
		for (int32 i = 0; i < embCount && all; ++i) {
			if (all[i].name && CmpCaseInsensitive(all[i].name, family) == 0) {
				chosen = (NkEmbeddedFontId)i;
				break;
			}
		}

		const NkEmbeddedFontData *d = NkFontEmbedded::GetData(chosen);
		Face &f = mFaces[mFaceCount];
		std::strncpy(f.family, family, sizeof(f.family) - 1);
		f.family[sizeof(f.family) - 1] = 0;
		++mFaceCount;
		if (!d) {
			logger.Warn("[NkFontGlyphSource] aucune police embarquee dans ce binaire.");
			return -1;
		}

		nkft_uint32 size = 0;
		f.ttf = NkFontEmbedded::DecompressData(*d, &size);
		if (!f.ttf || size == 0) {
			logger.Warn("[NkFontGlyphSource] decompression de « {0} » echouee.", d->name);
			return -1;
		}

		f.ok = nkfont::NkInitFontFace(&f.info, f.ttf, (nkft_size)size, 0);
		if (!f.ok) {
			logger.Warn("[NkFontGlyphSource] police « {0} » illisible (tables).", d->name);
			return -1;
		}

		return mFaceCount - 1;
	}

	bool NkFontGlyphSource::SelectFace(const char *family, int32 weight) noexcept {
		mWeight = weight > 0 ? weight : 400;
		const int32 idx = Open(family, mWeight);
		mActive = idx;
		if (idx < 0)
			return false;
		// « trouvee » veut dire : la fonte DEMANDEE, pas un repli. On compare au nom
		// embarque, pas au nom range dans le cache (qui est celui qu'on a demande).
		if (!family || !*family)
			return true;
		int32 embCount = 0;
		const NkEmbeddedFontData *all = NkFontEmbedded::GetAll(&embCount);
		for (int32 i = 0; i < embCount && all; ++i)
			if (all[i].name && CmpCaseInsensitive(all[i].name, family) == 0)
				return true;
		return false; // un repli a ete pris : a l'appelant de le DIRE
	}

	const char *NkFontGlyphSource::ActiveFamily() const noexcept {
		if (mActive < 0 || mActive >= mFaceCount)
			return "";
		return mFaces[mActive].family;
	}

	float32 NkFontGlyphSource::Advance(uint32 codepoint, float32 fontSize) const noexcept {
		if (mActive < 0 || !mFaces[mActive].ok)
			return 0.f;
		const nkfont::NkFontFaceInfo *info = &mFaces[mActive].info;

		// `font-size` EST LE CADRATIN : echelle = taille / unitsPerEm (CSS, SVG).
		const float32 ech = nkfont::NkScaleForEmToPixels(const_cast<nkfont::NkFontFaceInfo *>(info), fontSize);
		const NkGlyphId gid = nkfont::NkFindGlyphIndex(info, (NkFontCodepoint)codepoint);
		nkft_int32 aw = 0, lsb = 0;
		nkfont::NkGetGlyphHMetrics(info, gid, &aw, &lsb);
		return (float32)aw * ech;
	}

	bool NkFontGlyphSource::Metrics(float32 fontSize, float32 &ascent, float32 &descent) const noexcept {
		ascent = 0.f;
		descent = 0.f;
		if (mActive < 0 || !mFaces[mActive].ok)
			return false;
		const nkfont::NkFontFaceInfo *info = &mFaces[mActive].info;
		const float32 ech = nkfont::NkScaleForEmToPixels(const_cast<nkfont::NkFontFaceInfo *>(info), fontSize);
		nkft_int32 asc = 0, desc = 0, gap = 0;
		nkfont::NkGetFontVMetrics(info, &asc, &desc, &gap);
		ascent = (float32)asc * ech;
		descent = -(float32)desc * ech; // `desc` est negatif dans la table : on rend une hauteur
		return true;
	}

	bool NkFontGlyphSource::Outline(uint32 codepoint, float32 fontSize, float32 penX, float32 baselineY,
									NkIGlyphSink &sink) const noexcept {
		if (mActive < 0 || !mFaces[mActive].ok)
			return false;
		const nkfont::NkFontFaceInfo *info = &mFaces[mActive].info;
		const NkGlyphId gid = nkfont::NkFindGlyphIndex(info, (NkFontCodepoint)codepoint);
		if (gid == 0)
			return false;
		nkfont::NkFontVertexBuffer vb;
		if (!nkfont::NkGetGlyphShape(info, gid, &vb) || vb.count == 0)
			return false;

		const float32 ech = nkfont::NkScaleForEmToPixels(const_cast<nkfont::NkFontFaceInfo *>(info), fontSize);

		// L'AXE Y EST RETOURNE ICI, une fois : la police monte, l'image descend.
		// Chaque appelant qui le referait serait un appelant de plus a pouvoir se
		// tromper de signe.
		auto X = [&](nkft_int32 v) {
			// En abscisse.
			return penX + (float32)v * ech;
		};
		auto Y = [&](nkft_int32 v) {
			// En ordonnee, l'axe retourne.
			return baselineY - (float32)v * ech;
		};

		bool isOpen = false;
		for (nkft_uint32 i = 0; i < vb.count; ++i) {
			const nkfont::NkFontVertex &v = vb.verts[i];
			switch (v.type) {
				case nkfont::NK_FONT_VERTEX_MOVE:
					if (isOpen)
						sink.GlyphClose();
					sink.GlyphMoveTo(X(v.x), Y(v.y));
					isOpen = true;
					break;
				case nkfont::NK_FONT_VERTEX_LINE:
					sink.GlyphLineTo(X(v.x), Y(v.y));
					break;
				case nkfont::NK_FONT_VERTEX_CURVE:
					sink.GlyphQuadTo(X(v.cx), Y(v.cy), X(v.x), Y(v.y));
					break;
				case nkfont::NK_FONT_VERTEX_CUBIC:
					sink.GlyphCubicTo(X(v.cx), Y(v.cy), X(v.cx1), Y(v.cy1), X(v.x), Y(v.y));
					break;
				default:
					break;
			}
		}

		if (isOpen)
			sink.GlyphClose();
		return isOpen;
	}

} // namespace nkentseu
