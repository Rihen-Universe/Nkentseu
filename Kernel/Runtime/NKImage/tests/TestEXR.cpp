/**
 * @file TestEXR.cpp
 * @brief Banc du codec EXR : charge un fichier EXR reel et imprime ses stats.
 * @details Le `main` a demenage dans TestMain.cpp le 2026-09-05 : la suite en accueille
 *          desormais un second banc (SVG), et Jenga refuse deux `main` sous testownmain().
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/NKImage.h"
#include "NKImage/Codecs/HDR/NkHDRCodec.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

using namespace nkentseu;

namespace {
	/// Empreinte FNV-1a des échantillons flottants d'une image, ligne par ligne.
	uint64 Fingerprint(const NkImage &img) {
		uint64 hash = 0xcbf29ce484222325ull;
		const usize rowBytes = usize(img.Width()) * usize(img.Channels()) * sizeof(float);
		for (int32 y = 0; y < img.Height(); ++y) {
			const uint8 *row = img.RowPtr(y);
			for (usize i = 0; i < rowBytes; ++i) {
				hash = (hash ^ row[i]) * 0x100000001b3ull;
			}
		}
		return hash;
	}

	/// (02/01/2027) Chaque compression, contre les pixels relus dans les mêmes fichiers par la bibliothèque OpenEXR
	/// d'un autre logiciel : au bit près. decroissant_16 a ses lignes rangées de bas en haut dans le fichier, l'image
	/// est la même.
	int CheckAgainstReference() {
		struct Case {
				const char *path;
				uint64 expected;
		};

		const uint64 half = 0x10a612fe2ee50638ull;
		const uint64 full = 0xf66b52cf12f96cb7ull;
		const Case cases[] = {{"Kernel/Runtime/NKImage/tests/exr/none_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/rle_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/zips_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/zip_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/piz_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/decroissant_16.exr", half},
							  {"Kernel/Runtime/NKImage/tests/exr/none_32.exr", full},
							  {"Kernel/Runtime/NKImage/tests/exr/piz_32.exr", full},
							  {"Resources/Textures/HDR/piazza_bologni_1k.exr", 0x976ec2622be85341ull}};
		int failures = 0;
		for (const Case &test : cases) {
			NkImage img;
			const bool loaded = img.Load(test.path);
			const bool same = loaded && Fingerprint(img) == test.expected;
			std::printf("[TestEXR] %s %s\n", same ? "OK    " : "ECHEC ", test.path);
			failures += same ? 0 : 1;
		}
		return failures;
	}
} // namespace

int TestEXRRun() {
	const char *path = "Resources/Textures/HDR/piazza_bologni_1k.exr";

	std::printf("[TestEXR] Chargement %s ...\n", path);
	NkImage img;
	if (!img.Load(path)) {
		std::printf("[TestEXR] FAIL : NkImage::Load a echoue\n");
		return 1;
	}
	const int32 w = img.Width(), h = img.Height();
	const int32 ch = img.Channels();
	std::printf("[TestEXR] OK : %dx%d, %d canaux, format=%d, HDR=%d\n", w, h, ch, int(img.Format()),
				img.IsHDR() ? 1 : 0);

	// Stats : min/max/avg sur chaque canal
	if (img.IsHDR()) {
		float mn[4] = {1e30f, 1e30f, 1e30f, 1e30f};
		float mx[4] = {-1e30f, -1e30f, -1e30f, -1e30f};
		double sum[4] = {0, 0, 0, 0};
		usize nPix = usize(w) * usize(h);
		const float *p = reinterpret_cast<const float *>(img.Pixels());
		for (usize i = 0; i < nPix; ++i) {
			for (int32 c = 0; c < ch; ++c) {
				float v = p[i * ch + c];
				if (v < mn[c])
					mn[c] = v;
				if (v > mx[c])
					mx[c] = v;
				sum[c] += double(v);
			}
		}
		for (int32 c = 0; c < ch; ++c) {
			std::printf("[TestEXR] canal %d : min=%.4f max=%.4f avg=%.4f\n", c, mn[c], mx[c],
						float(sum[c] / double(nPix)));
		}
	}

	// Convertit en RGBA8 tone-mappe et sauve en PNG pour verification visuelle
	NkImage rgba = NkHDRCodec::ConvertToTexture(img, 1.0f, 2.2f);
	if (rgba.IsValid()) {
		const char *outPath = "Build/test_exr_output.png";
		bool ok = rgba.SavePNG(outPath);
		std::printf("[TestEXR] Sauve PNG %s : %s\n", outPath, ok ? "OK" : "FAIL");
	}

	// `img` et `rgba` sont deux NkImage VALEUR : leurs destructeurs libèrent les
	// pixels à la sortie de scope. Il n'y a plus de Free() ni d'image « du tas ».
	return CheckAgainstReference() == 0 ? 0 : 1;
}
