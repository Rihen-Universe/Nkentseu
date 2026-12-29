// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    TestLanczos.cpp
// @Brief   (27/11/2026) Le banc du VRAI Lanczos-3 de NkImage::Resize
//          (NK_ResizeFilter_Lanczos_3 tombait sur le bilineaire). Zero std::.
// =============================================================================
//  Les temoins :
//   1. une image unie reste unie, a l'octet pres (les poids sont normalises) ;
//   2. un damier de 1 pixel reduit de 128 a 60 devient un gris uniforme (le
//      noyau s'elargit en reduction) ; le bilineaire du meme banc, lui, crenele
//      (le negatif dans le meme binaire : le banc sait voir le defaut) ;
//   3. un bord transparent ROUGE ne deteint pas sur le bord opaque BLEU (la
//      couleur filtree premultipliee) ;
//   4. une image de 16 x 8 aux alphas varies, reduite a 7 x 5, egale la
//      reference de Pillow (Image.LANCZOS, la reference du banc d'exactitude
//      de NKORA), a 3 niveaux pres sur la couleur (alpha >= 64) et 2 sur l'alpha.
//  Contre-epreuves : un noyau qui ne s'elargit pas rougit le temoin 2 ; une
//  couleur non premultipliee rougit le temoin 3.
// =============================================================================

#include "NKImage/Core/NkImage.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

namespace {
	int32 gFailures = 0;
	int32 gCaseCount = 0;

	void Check(bool ok, const NkString &name) {
		++gCaseCount;
		if (!ok) {
			++gFailures;
		}
		NkPrintln("{0} {1}", ok ? "  [ok]  " : "  [FAIL]", name.CStr());
	}

	int32 Gap(int32 a, int32 b) {
		return a > b ? a - b : b - a;
	}

	// la reference : Pillow 12, Image.resize((7, 5), Image.LANCZOS) de l'image de Source16x8 (RVBA, ligne par ligne)
	static const uint8 REFERENCE_PILLOW[7 * 5 * 4] = {
		18,	 14,  244, 192, 47,	 32,  226, 248, 88,	 90,  183, 231, 122, 188, 158, 252, 158, 125, 125, 203,
		202, 153, 99,  255, 236, 132, 67,  177, 24,	 58,  246, 255, 58,	 73,  207, 214, 101, 153, 180, 255,
		128, 177, 151, 197, 173, 97,  116, 248, 201, 164, 92,  201, 229, 167, 54,  203, 31,	 100, 230, 204,
		75,	 130, 197, 242, 102, 186, 174, 216, 150, 52,  133, 208, 172, 126, 117, 230, 247, 110, 74,  164,
		162, 151, 55,  255, 51,	 155, 222, 207, 79,	 177, 195, 245, 123, 199, 159, 165, 161, 77,  138, 255,
		189, 166, 102, 235, 236, 130, 71,  250, 77,	 144, 44,  227, 61,	 203, 224, 255, 88,	 237, 187, 158,
		133, 94,  150, 236, 164, 105, 128, 242, 212, 175, 92,  253, 207, 107, 66,  235, 21,	 117, 33,  223};

	bool Source16x8(NkImage &im) {
		if (!im.Create(16u, 8u, math::NkColor(0, 0, 0, 0), 4) || im.Width() != 16 || im.Height() != 8) {
			return false;
		}
		for (int32 y = 0; y < 8; ++y) {
			for (int32 x = 0; x < 16; ++x) {
				uint8 *p = im.Pixels() + (y * 16 + x) * 4;
				p[0] = static_cast<uint8>((x * 16 + y * 7) % 256);
				p[1] = static_cast<uint8>((x * x * 3 + y * 29) % 256);
				p[2] = static_cast<uint8>(((255 - x * 13 - y * 5) % 256 + 256) % 256);
				p[3] = static_cast<uint8>((x + y) % 5 != 0 ? 255 : (x * 40 + y * 20) % 256);
			}
		}
		return true;
	}
} // namespace

int TestLanczos_Run() {
	NkPrintln("\n== LANCZOS-3 (NkImage::Resize, NK_LANCZOS3) ==");

	// 1. l'unie reste unie
	{
		NkImage u;
		const bool create = u.Create(200u, 120u, math::NkColor(10, 200, 30, 255), 4);
		const NkImage r = u.Resize(93, 56, NkResizeFilter::NK_ResizeFilter_Lanczos_3);
		int32 worst = 999;
		if (create && r.Width() == 93 && r.Height() == 56) {
			worst = 0;
			for (int32 i = 0; i < 93 * 56; ++i) {
				const uint8 *p = r.Pixels() + i * 4;
				const int32 e = Gap(p[0], 10) + Gap(p[1], 200) + Gap(p[2], 30) + Gap(p[3], 255);
				worst = e > worst ? e : worst;
			}
		}
		Check(worst == 0, NkFormat("une image unie 200x120 reduite a 93x56 reste unie (pire ecart {0})", worst));
	}

	// 2. le damier : le Lanczos filtre, le bilineaire crenele
	{
		NkImage d;
		bool create = d.Create(128u, 128u, math::NkColor(0, 0, 0, 255), 4);
		for (int32 y = 0; create && y < 128; ++y) {
			for (int32 x = 0; x < 128; ++x) {
				uint8 *p = d.Pixels() + (y * 128 + x) * 4;
				const uint8 v = ((x + y) % 2 == 0) ? 255 : 0;
				p[0] = p[1] = p[2] = v;
				p[3] = 255;
			}
		}
		const NkImage l = d.Resize(60, 60, NkResizeFilter::NK_ResizeFilter_Lanczos_3);
		const NkImage b = d.Resize(60, 60, NkResizeFilter::NK_ResizeFilter_Bilinear);
		int32 minL = 255, maxL = 0, minB = 255, maxB = 0;
		if (create && l.Width() == 60 && b.Width() == 60) {
			for (int32 i = 0; i < 60 * 60; ++i) {
				// loin des bords (3 pixels) : le noyau y est entier
				const int32 x = i % 60, y = i / 60;
				if (x < 3 || y < 3 || x >= 57 || y >= 57) {
					continue;
				}
				const int32 vl = l.Pixels()[i * 4], vb = b.Pixels()[i * 4];
				minL = vl < minL ? vl : minL;
				maxL = vl > maxL ? vl : maxL;
				minB = vb < minB ? vb : minB;
				maxB = vb > maxB ? vb : maxB;
			}
		}
		Check(minL >= 112 && maxL <= 143,
			  NkFormat("un damier de 1 px reduit de 128 a 60 : gris uniforme au Lanczos ({0} a {1}, attendu 112 a 143)",
					   minL, maxL));
		Check(
			maxB - minB > 60,
			NkFormat("NEGATIF : le bilineaire du meme banc crenele ({0} a {1}) : le banc voit le defaut", minB, maxB));
	}

	// 3. le bord transparent rouge ne deteint pas
	{
		NkImage t;
		bool create = t.Create(40u, 10u, math::NkColor(0, 0, 0, 0), 4);
		for (int32 y = 0; create && y < 10; ++y) {
			for (int32 x = 0; x < 40; ++x) {
				uint8 *p = t.Pixels() + (y * 40 + x) * 4;
				const bool opaque = x >= 20;
				p[0] = opaque ? 0 : 255; // la moitie transparente porte un ROUGE arbitraire
				p[1] = 0;
				p[2] = opaque ? 255 : 0;
				p[3] = opaque ? 255 : 0;
			}
		}
		const NkImage r = t.Resize(17, 5, NkResizeFilter::NK_ResizeFilter_Lanczos_3);
		int32 redMax = 0;
		if (create && r.Width() == 17) {
			for (int32 i = 0; i < 17 * 5; ++i) {
				const uint8 *p = r.Pixels() + i * 4;
				if (p[3] >= 16 && p[0] > redMax) {
					redMax = p[0];
				}
			}
		}
		Check(
			create && r.Width() == 17 && redMax <= 2,
			NkFormat("un bord transparent rouge ne deteint pas sur le bleu opaque (rouge au plus {0} ou l'alpha >= 16)",
					 redMax));
	}

	// 4. la reference de Pillow
	{
		NkImage s;
		const bool create = Source16x8(s);
		const NkImage r = s.Resize(7, 5, NkResizeFilter::NK_ResizeFilter_Lanczos_3);
		int32 worstColor = 999, worstAlpha = 999;
		if (create && r.Width() == 7 && r.Height() == 5) {
			worstColor = worstAlpha = 0;
			for (int32 i = 0; i < 7 * 5; ++i) {
				const uint8 *p = r.Pixels() + i * 4;
				const uint8 *q = REFERENCE_PILLOW + i * 4;
				const int32 ea = Gap(p[3], q[3]);
				worstAlpha = ea > worstAlpha ? ea : worstAlpha;
				if (q[3] >= 64) {
					for (int32 c = 0; c < 3; ++c) {
						const int32 e = Gap(p[c], q[c]);
						worstColor = e > worstColor ? e : worstColor;
					}
				}
			}
		}
		Check(worstColor <= 3 && worstAlpha <= 2,
			  NkFormat("16x8 reduite a 7x5 = Pillow LANCZOS (pire ecart couleur {0} <= 3, alpha {1} <= 2)", worstColor,
					   worstAlpha));
	}

	NkPrintln("LANCZOS : {0} / {1}", gCaseCount - gFailures, gCaseCount);
	return gFailures == 0 ? 0 : 1;
}
