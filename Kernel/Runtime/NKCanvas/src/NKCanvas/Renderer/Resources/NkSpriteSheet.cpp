/**
 * @file NkSpriteSheet.cpp
 * @brief L'implémentation de la planche de sprites.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCanvas/Renderer/Resources/NkSpriteSheet.h"
#include "NKImage/Core/NkImagePalette.h"

namespace nkentseu {
	namespace renderer {

		namespace {

			// Copie bornee d'une chaine C (sans bibliotheque standard).
			void CopyName(char *dst, int32 cap, const char *src) {
				int32 i = 0;
				if (src != nullptr) {
					for (; src[i] != 0 && i < cap - 1; ++i) {
						dst[i] = src[i];
					}
				}
				dst[i] = 0;
			}

			bool Equal(const char *a, const char *b) {
				while (*a != 0 && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			// Ecrit « case_<n> » dans dst.
			void DefaultName(char *dst, int32 cap, int32 n) {
				const char pre[] = "case_";
				int32 i = 0;
				for (; pre[i] != 0 && i < cap - 1; ++i) {
					dst[i] = pre[i];
				}
				char digits[12];
				int32 nc = 0;
				if (n == 0) {
					digits[nc++] = '0';
				}
				while (n > 0 && nc < 11) {
					digits[nc++] = static_cast<char>('0' + n % 10);
					n /= 10;
				}
				while (nc > 0 && i < cap - 1) {
					dst[i++] = digits[--nc];
				}
				dst[i] = 0;
			}

		} // namespace

		void NkSpriteSheet::NameByDefault() {
			for (usize i = 0; i < mCases.Size(); ++i) {
				DefaultName(mCases[i].name, 48, static_cast<int32>(i));
			}
		}

		int32 NkSpriteSheet::BuildGrid(int32 imageWidth, int32 imageHeight, const NkSheetGrid &g) {
			mCases.Clear();
			if (g.columns < 1 || g.lines < 1 || imageWidth <= 0 || imageHeight <= 0) {
				return 0;
			}
			const int32 l = (imageWidth - g.marginLeft - g.marginRight - (g.columns - 1) * g.gapX) / g.columns;
			const int32 h = (imageHeight - g.marginTop - g.marginBottom - (g.lines - 1) * g.gapY) / g.lines;
			if (l <= 0 || h <= 0) {
				return 0;
			}
			for (int32 r = 0; r < g.lines; ++r) {
				for (int32 c = 0; c < g.columns; ++c) {
					const int32 x = g.marginLeft + c * (l + g.gapX);
					const int32 y = g.marginTop + r * (h + g.gapY);
					NkSheetCell cell;
					cell.rect = math::NkRect2i(x + static_cast<int32>(g.usefulX * static_cast<float32>(l)),
											   y + static_cast<int32>(g.usefulY * static_cast<float32>(h)),
											   static_cast<int32>(g.usefulL * static_cast<float32>(l)),
											   static_cast<int32>(g.usefulH * static_cast<float32>(h)));
					mCases.PushBack(cell);
				}
			}
			NameByDefault();
			return static_cast<int32>(mCases.Size());
		}

		int32 NkSpriteSheet::BuildAuto(const NkImage &image, const math::NkColor &background, int32 tolerance,
									   int32 gapMin, int32 sizeMin) {
			mCases.Clear();
			if (!image.IsValid()) {
				return 0;
			}
			NkVector<NkImageSpan> bands;
			NkImagePalette::Spans(image, background, tolerance, NkImageAxis::NK_ImageAxis_Rows, bands, gapMin, sizeMin);
			for (usize b = 0; b < bands.Size(); ++b) {
				const math::NkIntRect bandZone(0, bands[b].start, image.Width(), bands[b].end - bands[b].start);
				NkVector<NkImageSpan> columns;
				NkImagePalette::Spans(image, background, tolerance, NkImageAxis::NK_ImageAxis_Columns, columns, gapMin,
									  sizeMin, &bandZone);
				for (usize c = 0; c < columns.Size(); ++c) {
					// On resserre la hauteur sur ce qui est reellement occupe dans la colonne.
					const math::NkIntRect zoneCase(columns[c].start, bands[b].start, columns[c].end - columns[c].start,
												   bands[b].end - bands[b].start);
					NkVector<NkImageSpan> heights;
					NkImagePalette::Spans(image, background, tolerance, NkImageAxis::NK_ImageAxis_Rows, heights,
										  1000000, 1, &zoneCase);
					int32 y0 = bands[b].start, y1 = bands[b].end;
					if (heights.Size() > 0) {
						y0 = heights[0].start;
						y1 = heights[heights.Size() - 1].end;
					}
					NkSheetCell cell;
					cell.rect = math::NkRect2i(columns[c].start, y0, columns[c].end - columns[c].start, y1 - y0);
					mCases.PushBack(cell);
				}
			}
			NameByDefault();
			return static_cast<int32>(mCases.Size());
		}

		void NkSpriteSheet::Tighten(const NkImage &image, const math::NkColor &background, int32 tolerance) {
			for (usize i = 0; i < mCases.Size(); ++i) {
				const math::NkRect2i r = mCases[i].rect;
				NkVector<NkImageSpan> line, col;
				NkImagePalette::Spans(image, background, tolerance, NkImageAxis::NK_ImageAxis_Rows, line, 1000000, 1,
									  &r);
				NkImagePalette::Spans(image, background, tolerance, NkImageAxis::NK_ImageAxis_Columns, col, 1000000, 1,
									  &r);
				if (line.Size() == 0 || col.Size() == 0) {
					continue;
				}
				mCases[i].rect =
					math::NkRect2i(col[0].start, line[0].start, col[0].end - col[0].start, line[0].end - line[0].start);
			}
		}

		bool NkSpriteSheet::Extract(const NkImage &image, int32 index, const math::NkColor &background, int32 tolerance,
									NkImage &out) const {
			const NkSheetCell *cell = Get(index);
			if (cell == nullptr || !image.IsValid()) {
				return false;
			}
			math::NkRect2i r = cell->rect;
			r.left = r.left < 0 ? 0 : (r.left > image.Width() - 1 ? image.Width() - 1 : r.left);
			r.top = r.top < 0 ? 0 : (r.top > image.Height() - 1 ? image.Height() - 1 : r.top);
			r.width = r.width < image.Width() - r.left ? r.width : image.Width() - r.left;
			r.height = r.height < image.Height() - r.top ? r.height : image.Height() - r.top;
			if (r.width < 2 || r.height < 2) {
				return false;
			}
			NkImage sub = image.Crop(r.left, r.top, r.width, r.height);
			if (!sub.IsValid()) {
				return false;
			}
			NkImagePalette::RemoveBackground(sub, background, tolerance);
			int32 x0 = sub.Width(), y0 = sub.Height(), x1 = -1, y1 = -1; // boite englobante du contenu
			for (int32 y = 0; y < sub.Height(); ++y) {
				for (int32 x = 0; x < sub.Width(); ++x) {
					if (sub.RowPtr(y)[x * 4 + 3] >= 128) {
						x0 = x < x0 ? x : x0;
						y0 = y < y0 ? y : y0;
						x1 = x > x1 ? x : x1;
						y1 = y > y1 ? y : y1;
					}
				}
			}
			if (x1 < x0 || y1 < y0) {
				return false;
			}
			x0 = x0 - 1 > 0 ? x0 - 1 : 0;
			y0 = y0 - 1 > 0 ? y0 - 1 : 0;
			x1 = x1 + 1 < sub.Width() - 1 ? x1 + 1 : sub.Width() - 1;
			y1 = y1 + 1 < sub.Height() - 1 ? y1 + 1 : sub.Height() - 1;
			out = sub.Crop(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
			return out.IsValid();
		}

		void NkSpriteSheet::SetNames(const char *const *names, int32 n) {
			for (int32 i = 0; i < n && i < Count(); ++i) {
				CopyName(mCases[static_cast<usize>(i)].name, 48, names[i]);
			}
		}

		void NkSpriteSheet::Rename(int32 index, const char *name) {
			if (index >= 0 && index < Count()) {
				CopyName(mCases[static_cast<usize>(index)].name, 48, name);
			}
		}

		const NkSheetCell *NkSpriteSheet::Get(int32 index) const noexcept {
			return (index >= 0 && index < Count()) ? &mCases[static_cast<usize>(index)] : nullptr;
		}

		const math::NkRect2i *NkSpriteSheet::Find(const char *name) const noexcept {
			if (name == nullptr) {
				return nullptr;
			}
			for (usize i = 0; i < mCases.Size(); ++i) {
				if (Equal(mCases[i].name, name)) {
					return &mCases[i].rect;
				}
			}
			return nullptr;
		}

	} // namespace renderer
} // namespace nkentseu
