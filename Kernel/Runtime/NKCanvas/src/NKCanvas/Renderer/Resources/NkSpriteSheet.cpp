// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#include "NKCanvas/Renderer/Resources/NkSpriteSheet.h"
#include "NKImage/Core/NkImagePalette.h"

namespace nkentseu {
	namespace renderer {

		namespace {

			// Copie bornee d'une chaine C (sans bibliotheque standard).
			void CopierNom(char *dst, int32 cap, const char *src) {
				int32 i = 0;
				if (src != nullptr) {
					for (; src[i] != 0 && i < cap - 1; ++i) {
						dst[i] = src[i];
					}
				}
				dst[i] = 0;
			}

			bool Egaux(const char *a, const char *b) {
				while (*a != 0 && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			// Ecrit « case_<n> » dans dst.
			void NomParDefaut(char *dst, int32 cap, int32 n) {
				const char pre[] = "case_";
				int32 i = 0;
				for (; pre[i] != 0 && i < cap - 1; ++i) {
					dst[i] = pre[i];
				}
				char chiffres[12];
				int32 nc = 0;
				if (n == 0) {
					chiffres[nc++] = '0';
				}
				while (n > 0 && nc < 11) {
					chiffres[nc++] = static_cast<char>('0' + n % 10);
					n /= 10;
				}
				while (nc > 0 && i < cap - 1) {
					dst[i++] = chiffres[--nc];
				}
				dst[i] = 0;
			}

		} // namespace

		void NkSpriteSheet::NommerParDefaut() {
			for (usize i = 0; i < mCases.Size(); ++i) {
				NomParDefaut(mCases[i].nom, 48, static_cast<int32>(i));
			}
		}

		int32 NkSpriteSheet::BuildGrid(int32 largeurImage, int32 hauteurImage, const NkSheetGrid &g) {
			mCases.Clear();
			if (g.colonnes < 1 || g.lignes < 1 || largeurImage <= 0 || hauteurImage <= 0) {
				return 0;
			}
			const int32 l = (largeurImage - g.margeGauche - g.margeDroite - (g.colonnes - 1) * g.ecartX) / g.colonnes;
			const int32 h = (hauteurImage - g.margeHaut - g.margeBas - (g.lignes - 1) * g.ecartY) / g.lignes;
			if (l <= 0 || h <= 0) {
				return 0;
			}
			for (int32 r = 0; r < g.lignes; ++r) {
				for (int32 c = 0; c < g.colonnes; ++c) {
					const int32 x = g.margeGauche + c * (l + g.ecartX);
					const int32 y = g.margeHaut + r * (h + g.ecartY);
					NkSheetCell cell;
					cell.rect = math::NkRect2i(x + static_cast<int32>(g.utileX * static_cast<float32>(l)),
											   y + static_cast<int32>(g.utileY * static_cast<float32>(h)),
											   static_cast<int32>(g.utileL * static_cast<float32>(l)),
											   static_cast<int32>(g.utileH * static_cast<float32>(h)));
					mCases.PushBack(cell);
				}
			}
			NommerParDefaut();
			return static_cast<int32>(mCases.Size());
		}

		int32 NkSpriteSheet::BuildAuto(const NkImage &image, const math::NkColor &fond, int32 tolerance, int32 ecartMin,
									   int32 tailleMin) {
			mCases.Clear();
			if (!image.IsValid()) {
				return 0;
			}
			NkVector<NkImageSpan> bandes;
			NkImagePalette::Spans(image, fond, tolerance, NkImageAxis::NK_ImageAxis_Rows, bandes, ecartMin, tailleMin);
			for (usize b = 0; b < bandes.Size(); ++b) {
				const math::NkIntRect zoneBande(0, bandes[b].start, image.Width(), bandes[b].end - bandes[b].start);
				NkVector<NkImageSpan> colonnes;
				NkImagePalette::Spans(image, fond, tolerance, NkImageAxis::NK_ImageAxis_Columns, colonnes, ecartMin, tailleMin,
									  &zoneBande);
				for (usize c = 0; c < colonnes.Size(); ++c) {
					// On resserre la hauteur sur ce qui est reellement occupe dans la colonne.
					const math::NkIntRect zoneCase(colonnes[c].start, bandes[b].start, colonnes[c].end - colonnes[c].start,
												   bandes[b].end - bandes[b].start);
					NkVector<NkImageSpan> hauteurs;
					NkImagePalette::Spans(image, fond, tolerance, NkImageAxis::NK_ImageAxis_Rows, hauteurs, 1000000, 1, &zoneCase);
					int32 y0 = bandes[b].start, y1 = bandes[b].end;
					if (hauteurs.Size() > 0) {
						y0 = hauteurs[0].start;
						y1 = hauteurs[hauteurs.Size() - 1].end;
					}
					NkSheetCell cell;
					cell.rect = math::NkRect2i(colonnes[c].start, y0, colonnes[c].end - colonnes[c].start, y1 - y0);
					mCases.PushBack(cell);
				}
			}
			NommerParDefaut();
			return static_cast<int32>(mCases.Size());
		}

		void NkSpriteSheet::Tighten(const NkImage &image, const math::NkColor &fond, int32 tolerance) {
			for (usize i = 0; i < mCases.Size(); ++i) {
				const math::NkRect2i r = mCases[i].rect;
				NkVector<NkImageSpan> lig, col;
				NkImagePalette::Spans(image, fond, tolerance, NkImageAxis::NK_ImageAxis_Rows, lig, 1000000, 1, &r);
				NkImagePalette::Spans(image, fond, tolerance, NkImageAxis::NK_ImageAxis_Columns, col, 1000000, 1, &r);
				if (lig.Size() == 0 || col.Size() == 0) {
					continue;
				}
				mCases[i].rect = math::NkRect2i(col[0].start, lig[0].start, col[0].end - col[0].start,
												lig[0].end - lig[0].start);
			}
		}

		bool NkSpriteSheet::Extract(const NkImage &image, int32 indice, const math::NkColor &fond, int32 tolerance, NkImage &out) const {
			const NkSheetCell *cell = Get(indice);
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
			NkImagePalette::RemoveBackground(sub, fond, tolerance);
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

		void NkSpriteSheet::SetNames(const char *const *noms, int32 n) {
			for (int32 i = 0; i < n && i < Count(); ++i) {
				CopierNom(mCases[static_cast<usize>(i)].nom, 48, noms[i]);
			}
		}

		void NkSpriteSheet::Rename(int32 indice, const char *nom) {
			if (indice >= 0 && indice < Count()) {
				CopierNom(mCases[static_cast<usize>(indice)].nom, 48, nom);
			}
		}

		const NkSheetCell *NkSpriteSheet::Get(int32 indice) const noexcept {
			return (indice >= 0 && indice < Count()) ? &mCases[static_cast<usize>(indice)] : nullptr;
		}

		const math::NkRect2i *NkSpriteSheet::Find(const char *nom) const noexcept {
			if (nom == nullptr) {
				return nullptr;
			}
			for (usize i = 0; i < mCases.Size(); ++i) {
				if (Egaux(mCases[i].nom, nom)) {
					return &mCases[i].rect;
				}
			}
			return nullptr;
		}

	} // namespace renderer
} // namespace nkentseu
