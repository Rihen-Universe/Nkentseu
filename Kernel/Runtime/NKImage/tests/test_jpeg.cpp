// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_jpeg.cpp — banc du décodeur JPEG (images synthétiques de 61 x 43, fabriquées ; aucune photo).
//
// tests/temoins/jpeg/<nom>.jpg est lu par NkImage et comparé à <nom>.png, la lecture du même fichier par libjpeg.
//   (j1) ordinaire et progressif, couleur pleine et gris, avec et sans marques de reprise : écart de 2 niveaux au plus
//        (les arrondis de deux transformées inverses) ;
//   (j2) couleur réduite de moitié (4:2:0) : l'agrandissement de la couleur diffère de celui de libjpeg ; écart MOYEN
//        sous 3 niveaux ;
//   (j3) les huit orientations EXIF, ordinaire et progressif, couleur et gris : au pixel près, d'après la norme ;
//        l'image n'est pas carrée, une orientation oubliée change donc aussi ses dimensions ;
//   (j4) un second APP1 (XMP) après l'Exif ne remet pas l'orientation à 1 ;
//   (j5) une table de Huffman impossible : refus, jamais un plantage ;
//   (j6) DecodeEx : une image saine est dite saine, et le redressement EXIF est un choix ;
//   (j7) coupée n'importe où, elle rend les lignes lues, justes au pixel, et le dit ;
//   (j8) fichiers fabriqués pour nuire : refusés ou dits abîmés, jamais une lecture hors de la mémoire ;
//   (j9) couleur réduite au quart (4:1:1) : chaque couleur à sa place.
// Contre-épreuve (15/12/2026) : le codec du 14/12 rougit (j1, marques de reprise), (j3) et (j4).
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Codecs/JPEG/NkJPEGCodec.h"
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NkAllocator.h"

using namespace nkentseu;

namespace {

	using Bytes = NkVector<nk_uint8>;

	Bytes Check(const char *name) {
		NkString path("Kernel/Runtime/NKImage/tests/temoins/jpeg/");
		path += name;
		return NkFile::ReadAllBytes(path.CStr());
	}

	bool Read(const Bytes &bytes, NkImage &image, int32 channels) {
		return image.LoadFromMemory(bytes.Data(), bytes.Size(), channels) && image.IsValid();
	}

	/// Écarts entre la lecture du .jpg et celle de son .png ; false si l'une des deux manque ou si la taille diffère.
	bool Gaps(const char *name, int32 &largest, float64 &mean) {
		NkString jpg(name);
		jpg += ".jpg";
		NkString png(name);
		png += ".png";
		NkImage a;
		NkImage b;
		if (!Read(Check(jpg.CStr()), a, 3) || !Read(Check(png.CStr()), b, 3))
			return false;
		if (a.Width() != b.Width() || a.Height() != b.Height())
			return false;
		largest = 0;
		int64 sum = 0;
		for (int32 y = 0; y < a.Height(); ++y) {
			for (int32 x = 0; x < a.Width() * 3; ++x) {
				const int32 d = int32(a.RowPtr(y)[x]) - int32(b.RowPtr(y)[x]);
				const int32 e = d < 0 ? -d : d;
				largest = e > largest ? e : largest;
				sum += e;
			}
		}
		mean = float64(sum) / float64(a.Width() * a.Height() * 3);
		return true;
	}

	/// Pose un APP1 Exif d'orientation `o` juste après le début du fichier, suivi d'un APP1 XMP si `xmp`.
	Bytes WithOrientation(const Bytes &jpg, int32 o, bool xmp) {
		const nk_uint8 exif[] = {0xFF, 0xE1, 0,	   34,	 'E', 'x', 'i', 'f', 0, 0, 'M', 'M',		 0, 42, 0, 0, 0, 8,
								 0,	   1,	 0x01, 0x12, 0,	  3,   0,	0,	 0, 1, 0,	nk_uint8(o), 0, 0,	0, 0, 0, 0};
		const nk_uint8 other[] = {0xFF, 0xE1, 0, 14, 'h', 't', 't', 'p', ':', '/', '/', 'n', 's', '.', 'a', 0};
		Bytes v;
		v.PushBack(jpg[0]);
		v.PushBack(jpg[1]);
		for (usize i = 0; i < sizeof(exif); ++i)
			v.PushBack(exif[i]);
		for (usize i = 0; xmp && i < sizeof(other); ++i)
			v.PushBack(other[i]);
		for (usize i = 2; i < jpg.Size(); ++i)
			v.PushBack(jpg[i]);
		return v;
	}

	/// Nombre de pixels de `vue` qui ne sont pas celui que la norme met là, d'après l'image rangée `fichier` ; -1 si la
	/// taille est fausse. La ligne l et la colonne c du fichier se posent en (x, y) de l'image vue.
	int32 CountMisplaced(const NkImage &file, const NkImage &view, int32 orientation) {
		const bool layer = orientation >= 5;
		const int32 w = layer ? file.Height() : file.Width();
		const int32 h = layer ? file.Width() : file.Height();
		if (view.Width() != w || view.Height() != h)
			return -1;
		int32 misplaced = 0;
		for (int32 l = 0; l < file.Height(); ++l) {
			for (int32 c = 0; c < file.Width(); ++c) {
				int32 x = 0;
				int32 y = 0;
				switch (orientation) {
					case 1:
						x = c;
						y = l;
						break; // ligne 0 en haut, colonne 0 à gauche
					case 2:
						x = w - 1 - c;
						y = l;
						break; // haut, droite
					case 3:
						x = w - 1 - c;
						y = h - 1 - l;
						break; // bas, droite
					case 4:
						x = c;
						y = h - 1 - l;
						break; // bas, gauche
					case 5:
						x = l;
						y = c;
						break; // gauche, haut
					case 6:
						x = w - 1 - l;
						y = c;
						break; // droite, haut
					case 7:
						x = w - 1 - l;
						y = h - 1 - c;
						break; // droite, bas
					default:
						x = l;
						y = h - 1 - c;
						break; // gauche, bas
				}
				const uint8 *p = file.RowPtr(l) + usize(c) * 3;
				const uint8 *q = view.RowPtr(y) + usize(x) * 3;
				misplaced += (p[0] != q[0] || p[1] != q[1] || p[2] != q[2]) ? 1 : 0;
			}
		}
		return misplaced;
	}

} // namespace

TEST_CASE(NKImageJPEG, J1_FullColorAndGrayLikeLibjpeg) {
	const char *names[] = {"base_444", "base_444_reprise", "base_gris_reprise", "prog_444_reprise", "prog_gris"};
	for (const char *name : names) {
		int32 largest = 999;
		float64 mean = 999.0;
		ASSERT_TRUE(Gaps(name, largest, mean));
		ASSERT_TRUE(largest <= 2);
	}
}

TEST_CASE(NKImageJPEG, J2_ReducedColor) {
	const char *names[] = {"base_420_reprise", "prog_420"};
	for (const char *name : names) {
		int32 largest = 999;
		float64 mean = 999.0;
		ASSERT_TRUE(Gaps(name, largest, mean));
		ASSERT_TRUE(mean < 3.0);
	}
}

TEST_CASE(NKImageJPEG, J3_EightExifOrientations) {
	const char *names[] = {"base_444.jpg", "base_420_reprise.jpg", "base_gris_reprise.jpg", "prog_444_reprise.jpg",
						   "prog_gris.jpg"};
	for (const char *name : names) {
		const Bytes jpg = Check(name);
		NkImage file;
		ASSERT_TRUE(Read(jpg, file, 3));
		for (int32 o = 1; o <= 8; ++o) {
			NkImage view;
			ASSERT_TRUE(Read(WithOrientation(jpg, o, false), view, 3));
			ASSERT_EQUAL(0, CountMisplaced(file, view, o));
		}
	}
}

TEST_CASE(NKImageJPEG, J4_XmpSegmentKeepsOrientation) {
	const Bytes jpg = Check("base_444.jpg");
	NkImage file;
	ASSERT_TRUE(Read(jpg, file, 3));
	for (int32 o = 2; o <= 8; ++o) {
		NkImage view;
		ASSERT_TRUE(Read(WithOrientation(jpg, o, true), view, 3));
		ASSERT_EQUAL(0, CountMisplaced(file, view, o));
	}
}

// ── DecodeEx : ce qui se lit, et ce qu'on en sait (15/12/2026) ──────────────────────────────────────────────────────

namespace {

	const char *const kReferenceFiles[] = {"base_444.jpg",			"base_444_reprise.jpg", "base_420_reprise.jpg",
										   "base_gris_reprise.jpg", "prog_444_reprise.jpg", "prog_420.jpg",
										   "prog_gris.jpg"};

	NkImage ReadAll(const Bytes &o, NkJPEGDecodeReport &r, bool applyOrientation = true) {
		NkJPEGDecodeOptions choice;
		choice.applyOrientation = applyOrientation;
		return NkJPEGCodec::DecodeEx(o.Data(), o.Size(), choice, &r);
	}

	bool SamePixels(const NkImage &a, const NkImage &b, int32 lines) {
		if (!a.IsValid() || !b.IsValid() || a.Width() != b.Width() || a.Height() != b.Height())
			return false;
		for (int32 y = 0; y < lines; ++y) {
			for (int32 x = 0; x < a.Width() * a.BytesPP(); ++x) {
				if (a.RowPtr(y)[x] != b.RowPtr(y)[x])
					return false;
			}
		}
		return true;
	}

	Bytes Head(const Bytes &o, usize n) {
		Bytes v;
		for (usize i = 0; i < n && i < o.Size(); ++i)
			v.PushBack(o[i]);
		return v;
	}

	/// Position du premier segment portant l'une des deux marques (0 si absent).
	usize Segment(const Bytes &o, nk_uint8 a, nk_uint8 b) {
		usize i = 2;
		while (i + 4 < o.Size() && o[i] == 0xFF) {
			if (o[i + 1] == a || o[i + 1] == b)
				return i;
			i += 2 + (usize(o[i + 2]) << 8 | o[i + 3]);
		}
		return 0;
	}

} // namespace

TEST_CASE(NKImageJPEG, J6_SoundImageIsReportedSound) {
	for (const char *name : kReferenceFiles) {
		const Bytes jpg = WithOrientation(Check(name), 6, false);
		NkJPEGDecodeReport r;
		const NkImage right = ReadAll(jpg, r);
		ASSERT_TRUE(right.IsValid());
		ASSERT_FALSE(r.damaged);
		ASSERT_TRUE(r.endFound);
		ASSERT_EQUAL(43, r.rowsRead);
		ASSERT_EQUAL(43, r.rowsTotal);
		ASSERT_EQUAL(6, r.orientation);
		ASSERT_EQUAL(43, right.Width());
		// Redressement éteint : l'image telle qu'elle est rangée, et l'étiquette toujours dite.
		const NkImage row = ReadAll(jpg, r, false);
		ASSERT_EQUAL(61, row.Width());
		ASSERT_EQUAL(6, r.orientation);
		NkJPEGDecodeReport s;
		ASSERT_TRUE(SamePixels(row, ReadAll(Check(name), s), 43));
	}
}

TEST_CASE(NKImageJPEG, J7_TruncatedImageReturnsReadablePart) {
	for (const char *name : kReferenceFiles) {
		const Bytes jpg = Check(name);
		const usize data = Segment(jpg, 0xDA, 0xDA);
		ASSERT_TRUE(data > 0);
		NkJPEGDecodeReport r;
		const NkImage whole = ReadAll(jpg, r);
		int32 before = 0;
		// Coupée de plus en plus loin : toujours dite abîmée, jamais moins de lignes, et celles-là sont justes.
		for (usize n = data + 4; n < jpg.Size(); n += 7) {
			const NkImage part = ReadAll(Head(jpg, n), r);
			ASSERT_TRUE(r.damaged);
			ASSERT_FALSE(r.endFound);
			ASSERT_TRUE(r.rowsRead >= before && r.rowsRead <= 43);
			before = r.rowsRead;
			if (!r.progressive && r.rowsRead > 2)
				ASSERT_TRUE(SamePixels(part, whole, r.rowsRead - 2));
		}
		ASSERT_TRUE(before > 20);
		// Decode garde sa règle d'avant : un progressif sans fin n'est pas rendu.
		const Bytes noEnd = Head(jpg, jpg.Size() - 2);
		const NkImage old = NkJPEGCodec::Decode(noEnd.Data(), noEnd.Size());
		ReadAll(noEnd, r);
		ASSERT_EQUAL(r.progressive ? 0 : 61, old.Width());
	}
}

TEST_CASE(NKImageJPEG, J8_MaliciousCraftedFiles) {
	// Chacun faisait lire ou écrire hors de la mémoire (vu sous AddressSanitizer avec le codec du 15/12 au matin).
	const Bytes base = Check("base_420_reprise.jpg");
	const Bytes prog = Check("prog_420.jpg");
	const usize cb = Segment(base, 0xC0, 0xC0);
	const usize cp = Segment(prog, 0xC2, 0xC2);
	ASSERT_TRUE(cb > 0 && cp > 0);
	NkJPEGDecodeReport r;

	Bytes o = base; // la luminance plus petite que la couleur
	o[cb + 11] = 0x11;
	o[cb + 14] = 0x22;
	ASSERT_FALSE(ReadAll(o, r).IsValid());
	o = base; // un rapport de 3 pour 2
	o[cb + 11] = 0x33;
	o[cb + 14] = 0x22;
	ASSERT_FALSE(ReadAll(o, r).IsValid());

	// Deux composantes annoncées : la troisième n'existe pas.
	Bytes two;
	for (usize i = 0; i < base.Size(); ++i) {
		if (i < cb + 16 || i >= cb + 19)
			two.PushBack(base[i]);
	}
	two[cb + 3] = 14;
	two[cb + 9] = 2;
	ASSERT_FALSE(ReadAll(two, r).IsValid());

	// Un second cadre, de neuf composantes, après que les plans du premier ont été alloués.
	Bytes second;
	for (usize i = 0; i < cp + 19; ++i)
		second.PushBack(prog[i]);
	for (usize i = cp; i < prog.Size(); ++i)
		second.PushBack(prog[i]);
	ASSERT_FALSE(ReadAll(second, r).IsValid()); // même bon, un second cadre n'existe pas dans un JPEG
	second[cp + 19 + 9] = 9;
	ASSERT_FALSE(ReadAll(second, r).IsValid());
	ASSERT_TRUE(r.damaged);

	// Un balayage qui annonce deux cents composantes, puis des bornes de spectre au-delà de 63 : dits abîmés.
	const usize bal = Segment(prog, 0xDA, 0xDA);
	o = prog;
	o[bal + 4] = 200;
	ReadAll(o, r);
	ASSERT_TRUE(r.damaged);
	o = prog;
	o[bal + 4 + 1 + 2 * prog[bal + 4] + 1] = 255;
	ReadAll(o, r);
	ASSERT_TRUE(r.damaged);

	// Plus grand que la limite demandée : refusé avant d'allouer.
	NkJPEGDecodeOptions small;
	small.maxPixels = 61 * 43 - 1;
	ASSERT_FALSE(NkJPEGCodec::DecodeEx(base.Data(), base.Size(), small, &r).IsValid());
	ASSERT_TRUE(r.tooLarge);
	small.maxPixels = 61 * 43;
	ASSERT_TRUE(NkJPEGCodec::DecodeEx(base.Data(), base.Size(), small, &r).IsValid());
}

TEST_CASE(NKImageJPEG, J9_QuarterReducedColor) {
	// 4:1:1 : quatre blocs de luminance côte à côte pour un bloc de couleur. Même suite de blocs que le 4:2:0 ; il
	// suffit donc de changer le cadre d'un fichier 4:2:0 fait de quatre bandes unies. Les couleurs s'étalaient.
	const uint8 bands[4][3] = {{220, 40, 30}, {40, 180, 60}, {40, 60, 210}, {230, 210, 40}};
	NkImage im = NkImage::Alloc(64, 16, NkImagePixelFormat::NK_ImagePixelFormat_RGB24);
	for (int32 y = 0; y < 16; ++y) {
		for (int32 x = 0; x < 64 * 3; ++x)
			im.RowPtr(y)[x] = bands[x / 48][x % 3];
	}
	uint8 *bytes = nullptr;
	usize n = 0;
	ASSERT_TRUE(im.EncodeJPEG(bytes, n, 95));
	Bytes o;
	for (usize i = 0; i < n; ++i)
		o.PushBack(bytes[i]);
	memory::NkFree(bytes);
	const usize frame = Segment(o, 0xC0, 0xC0);
	ASSERT_TRUE(frame > 0);
	ASSERT_EQUAL(0x22, int32(o[frame + 11]));
	o[frame + 5] = 0;
	o[frame + 6] = 8;
	o[frame + 7] = 0;
	o[frame + 8] = 128;
	o[frame + 11] = 0x41;
	NkJPEGDecodeReport r;
	const NkImage view = ReadAll(o, r);
	ASSERT_FALSE(r.damaged);
	ASSERT_EQUAL(128, view.Width());
	ASSERT_EQUAL(8, view.Height());
	for (int32 b = 0; b < 4; ++b) {
		for (int32 c = 0; c < 3; ++c) {
			const int32 e = int32(view.RowPtr(4)[(b * 32 + 16) * 3 + c]) - int32(bands[b][c]);
			ASSERT_TRUE(e >= -6 && e <= 6);
		}
	}
}

TEST_CASE(NKImageJPEG, J5_ImpossibleHuffmanTable) {
	const char *names[] = {"base_444.jpg", "prog_444_reprise.jpg"};
	for (const char *name : names) {
		Bytes jpg = Check(name);
		bool found = false;
		for (usize i = 2; i + 8 < jpg.Size() && !found; ++i) {
			if (jpg[i] == 0xFF && jpg[i + 1] == 0xC4) {
				jpg[i + 5] = 200; // deux cents codes d'un seul bit : il n'en existe que deux
				found = true;
			}
		}
		ASSERT_TRUE(found);
		NkImage image;
		ASSERT_FALSE(Read(jpg, image, 3));
	}
}
