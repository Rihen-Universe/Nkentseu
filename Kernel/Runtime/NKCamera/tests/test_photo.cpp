// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_photo.cpp
// =============================================================================
// Description :
//   Le banc de « choisir une image » et de « l'appareil photo », sans fenêtre, sans vraie caméra, sans
//   image personnelle : tout est fabriqué ici (images) ou simulé (NkSyntheticCameraBackend, fournisseur de choix du
//   banc).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKCamera/Backend/NkSyntheticCameraBackend.h"
#include "NKCamera/NkPhotoCamera.h"
#include "NKCamera/NkPhotoImport.h"
#include "NKCamera/NkPhotoPicker.h"
#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;

namespace {

	const char *const kFolder = "Build/banc_nkcamera";

	NkString Folder(const char *name) {
		const NkString d = NkString(kFolder) + "/" + name;
		if (NkDirectory::Exists(d.CStr()))
			NkDirectory::Delete(d.CStr(), true);
		NkDirectory::CreateRecursive(d.CStr());
		return d;
	}

	// 0 rouge, 1 vert, 2 bleu, 3 jaune, 4 noir, 5 autre : assez large pour survivre au JPEG et au YUV.
	int32 Shade(const NkImage &im, int32 x, int32 y) {
		const uint8 *p = im.RowPtr(y) + usize(x) * 4;
		if (p[0] < 60 && p[1] < 60 && p[2] < 60)
			return 4;
		if (p[0] > 150 && p[1] < 100 && p[2] < 100)
			return 0;
		if (p[0] < 100 && p[1] > 130 && p[2] < 120)
			return 1;
		if (p[0] < 100 && p[1] < 120 && p[2] > 150)
			return 2;
		if (p[0] > 170 && p[1] > 150 && p[2] < 110)
			return 3;
		return 5;
	}

	// Les quatre coins, lus à un huitième du bord : haut gauche, haut droite, bas gauche, bas droite.
	int32 Corners(const NkImage &im) {
		if (!im.IsValid())
			return -1;
		const int32 w = im.Width();
		const int32 h = im.Height();
		return Shade(im, w / 8, h / 8) * 1000 + Shade(im, w - 1 - w / 8, h / 8) * 100 +
			   Shade(im, w / 8, h - 1 - h / 8) * 10 + Shade(im, w - 1 - w / 8, h - 1 - h / 8);
	}

	const int32 kUpright = 123;	  // rouge vert / bleu jaune
	const int32 kMirrored = 1032; // vert rouge / jaune bleu

	NkImage Quadrants(int32 w, int32 h) {
		NkImage im = NkImage::Alloc(w, h, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		for (int32 y = 0; y < h; ++y) {
			for (int32 x = 0; x < w; ++x) {
				uint8 *p = im.RowPtr(y) + usize(x) * 4;
				const float32 sx = x < w / 2 ? -0.9f : 0.9f;
				const float32 sy = y < h / 2 ? 0.9f : -0.9f;
				NkSyntheticCameraBackend::SceneColor(sx, sy, p[0], p[1], p[2]);
				p[3] = 255;
			}
		}
		return im;
	}

	NkVector<uint8> ToPNG(const NkImage &im) {
		uint8 *o = nullptr;
		usize n = 0;
		NkVector<uint8> v;
		if (im.EncodePNG(o, n) && o) {
			v.Resize(n);
			memory::NkCopy(v.Data(), o, n);
			memory::NkFree(o);
		}
		return v;
	}

	// JPEG dont l'étiquette EXIF vaut `orientation`, et dont les pixels sont rangés COMME LE DIT la norme :
	// « la ligne 0 est le côté visuel A, la colonne 0 est le côté visuel B ».
	NkVector<uint8> ToOrientedJPEG(const NkImage &upright, int32 orientation) {
		const int32 w = upright.Width();
		const int32 h = upright.Height();
		const bool sideways = orientation >= 5;
		NkImage range =
			NkImage::Alloc(sideways ? h : w, sideways ? w : h, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		for (int32 l = 0; l < range.Height(); ++l) {
			for (int32 c = 0; c < range.Width(); ++c) {
				int32 x = 0;
				int32 y = 0;
				switch (orientation) {
					case 1:
						x = c;
						y = l;
						break; // haut, gauche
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
				memory::NkCopy(range.RowPtr(l) + usize(c) * 4, upright.RowPtr(y) + usize(x) * 4, 4);
			}
		}
		uint8 *o = nullptr;
		usize n = 0;
		NkVector<uint8> v;
		if (!range.EncodeJPEG(o, n, 95) || !o)
			return v;
		// Une étiquette GPS factice suit l'orientation : elle ne doit pas se retrouver dans l'image réécrite.
		const uint8 app1[] = {0xFF,
							  0xE1,
							  0x00,
							  0x38,
							  'E',
							  'x',
							  'i',
							  'f',
							  0,
							  0,
							  'I',
							  'I',
							  0x2A,
							  0,
							  8,
							  0,
							  0,
							  0,
							  2,
							  0,
							  0x12,
							  0x01,
							  3,
							  0,
							  1,
							  0,
							  0,
							  0,
							  uint8(orientation),
							  0,
							  0,
							  0,
							  0x0F,
							  0x01,
							  2,
							  0,
							  10,
							  0,
							  0,
							  0,
							  38,
							  0,
							  0,
							  0,
							  0,
							  0,
							  0,
							  0,
							  'G',
							  'P',
							  'S',
							  '-',
							  'T',
							  'E',
							  'M',
							  'O',
							  'I',
							  'N'};
		v.Resize(n + sizeof(app1));
		memory::NkCopy(v.Data(), o, 2);
		memory::NkCopy(v.Data() + 2, app1, sizeof(app1));
		memory::NkCopy(v.Data() + 2 + sizeof(app1), o + 2, n - 2);
		memory::NkFree(o);
		return v;
	}

	bool Contains(const NkVector<uint8> &v, const char *text, usize n) {
		for (usize i = 0; i + n <= v.Size(); ++i) {
			usize k = 0;
			while (k < n && v[i + k] == uint8(text[k]))
				++k;
			if (k == n)
				return true;
		}
		return false;
	}

	int32 Refusal(const NkVector<uint8> &v) {
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), {}, r);
		return int32(r.error);
	}

	bool Same(const NkVector<uint8> &a, const NkVector<uint8> &b) {
		if (a.Size() != b.Size())
			return false;
		for (usize i = 0; i < a.Size(); ++i) {
			if (a[i] != b[i])
				return false;
		}
		return true;
	}

	// Les `lignes` premières lignes de deux images RGBA8 de même largeur, au pixel.
	bool SameRows(const NkImage &a, const NkImage &b, int32 rows) {
		if (!a.IsValid() || !b.IsValid() || a.Width() != b.Width() || a.Height() < rows || b.Height() < rows)
			return false;
		for (int32 y = 0; y < rows; ++y) {
			for (int32 x = 0; x < a.Width() * 4; ++x) {
				if (a.RowPtr(y)[x] != b.RowPtr(y)[x])
					return false;
			}
		}
		return true;
	}

	// Le fichier coupé aux num/den de sa longueur : une photo dont la copie s'est arrêtée.
	NkVector<uint8> Truncate(const NkVector<uint8> &v, int32 num, int32 den) {
		NkVector<uint8> c;
		c.Resize(v.Size() * usize(num) / usize(den));
		memory::NkCopy(c.Data(), v.Data(), c.Size());
		return c;
	}

	// Le fichier entier, dont un morceau des données (au-delà de la moitié) a été écrasé : une carte mémoire usée.
	// Aucun octet 0xFF n'est posé : la structure reste bonne, seul le contenu ment.
	NkVector<uint8> Corrupt(const NkVector<uint8> &v) {
		NkVector<uint8> c = v;
		uint32 h = 12345u;
		for (usize i = v.Size() * 6 / 10; i < v.Size() * 7 / 10; ++i) {
			h = h * 1664525u + 1013904223u;
			c[i] = uint8((h >> 16) % 255u);
		}
		return c;
	}

	// Le « système » du banc : il répond ce qu'on lui dit, sans ouvrir de fenêtre.
	class BenchProvider : public NkIPhotoPickProvider {
		public:
			int32 answer = 0; // 0 rien encore, 1 image, 2 annule, 3 impossible, 4 original recopié (téléphone)
			NkString source;
			int32 openings = 0;

			bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
				++openings;
				if (answer == 1)
					NkPhotoPicker::ImportInto(folder, request, source);
				if (answer == 2)
					NkPhotoPicker::WriteCancelled(folder, request.slot);
				if (answer == 4) { // comme Java et ArkTS : l'original est recopié tel quel, le système l'a refusé
					const NkString copy = folder + "/" + request.slot + "@7.brute";
					NkFile::WriteAllBytes(copy.CStr(), NkFile::ReadAllBytes(source.CStr()));
					const NkString text = NkString("NKPHOTO 1\netat=refusee\nraison=tronquee\nbrute=") + copy + "\n";
					NkFile::WriteAllText(NkPhotoPicker::ResultPath(folder, request.slot).CStr(), text.CStr());
				}
				if (answer == 5) { // le système a rendu SON image (8 sur 6, reconnaissable) sans rien trouver à redire
					const NkString base = folder + "/" + request.slot + "@7";
					NkFile::WriteAllBytes((base + ".brute").CStr(), NkFile::ReadAllBytes(source.CStr()));
					NkFile::WriteAllBytes((base + ".png").CStr(), ToPNG(Quadrants(8, 6)));
					const NkString text =
						NkString("NKPHOTO 1\netat=choisie\nimage=") + base + ".png\nbrute=" + base + ".brute\n";
					NkFile::WriteAllText(NkPhotoPicker::ResultPath(folder, request.slot).CStr(), text.CStr());
				}
				return answer != 3;
			}
	};

	void Advance(NkPhotoCamera &c, int32 turns = 6) {
		for (int32 i = 0; i < turns; ++i)
			c.Update();
	}

} // namespace

TEST_CASE(NKPhotoImport, PNGReadBackToThePixel) {
	const NkImage im = Quadrants(96, 64);
	NkPhotoImportResult r;
	const NkVector<uint8> png = ToPNG(im);
	ASSERT_TRUE(NkPhotoImportMemory(png.Data(), png.Size(), {}, r));
	ASSERT_EQUAL(96, r.image.Width());
	ASSERT_EQUAL(64, r.image.Height());
	int32 wrong = 0;
	for (int32 y = 0; y < 64; ++y) {
		for (int32 x = 0; x < 96 * 4; ++x)
			wrong += r.image.RowPtr(y)[x] != im.RowPtr(y)[x] ? 1 : 0;
	}
	ASSERT_EQUAL(0, wrong);
}

TEST_CASE(NKPhotoImport, EightEXIFOrientations) {
	const NkImage im = Quadrants(160, 96);
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = ToOrientedJPEG(im, o);
		NkPhotoImportResult r;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
		ASSERT_EQUAL(160, r.image.Width());
		ASSERT_EQUAL(96, r.image.Height());
		ASSERT_EQUAL(kUpright, Corners(r.image));
	}
	// Une image CARRÉE ne dit pas par ses dimensions si elle a déjà été redressée : le décodeur et l'import ne doivent
	// pas la tourner tous les deux. Et l'image réduite passe par le même chemin.
	const NkImage square = Quadrants(96, 96);
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = ToOrientedJPEG(square, o);
		NkPhotoImportResult r;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
		ASSERT_EQUAL(kUpright, Corners(r.image));
		NkPhotoImportOptions small;
		small.maxSide = 48;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), small, r));
		ASSERT_EQUAL(48, r.image.Width());
		ASSERT_EQUAL(kUpright, Corners(r.image));
	}
}

TEST_CASE(NKPhotoImport, NamedRefusals) {
	const NkVector<uint8> png = ToPNG(Quadrants(200, 120));
	const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(200, 120), 1);
	NkVector<uint8> truncatedPng;
	truncatedPng.Resize(png.Size() / 2);
	memory::NkCopy(truncatedPng.Data(), png.Data(), truncatedPng.Size());
	NkVector<uint8> truncatedJpg;
	truncatedJpg.Resize(jpg.Size() * 2 / 3);
	memory::NkCopy(truncatedJpg.Data(), jpg.Data(), truncatedJpg.Size());
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Truncated), Refusal(truncatedPng));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Truncated), Refusal(truncatedJpg));

	// Un faux PNG : du texte sous une extension d'image, et une signature PNG suivie de n'importe quoi.
	NkVector<uint8> text;
	for (int32 i = 0; i < 400; ++i)
		text.PushBack(uint8('a' + i % 26));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Not_An_Image), Refusal(text));
	for (usize i = 0; i < 8; ++i)
		text[i] = png[i];
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Truncated), Refusal(text));

	// La bombe : 60 000 x 60 000 annoncés dans un fichier de quelques octets.
	NkVector<uint8> bomb = png;
	bomb[16] = 0;
	bomb[17] = 0;
	bomb[18] = 0xEA;
	bomb[19] = 0x60;
	bomb[20] = 0;
	bomb[21] = 0;
	bomb[22] = 0xEA;
	bomb[23] = 0x60;
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Too_Large), Refusal(bomb));

	NkVector<uint8> heic;
	const char header[] = "\0\0\0\x18"
						  "ftypheic\0\0\0\0mif1heic";
	for (usize i = 0; i + 1 < sizeof(header); ++i)
		heic.PushBack(uint8(header[i]));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Unsupported), Refusal(heic));

	// Chemins : absent, dossier, vide.
	const NkString d = Folder("refus");
	NkPhotoImportResult r;
	ASSERT_FALSE(NkPhotoImportFile(d + "/absent.png", {}, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Unreadable), int32(r.error));
	ASSERT_FALSE(NkPhotoImportFile(d, {}, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Unreadable), int32(r.error));
}

TEST_CASE(NKPhotoImport, EveryByteDamagedWithoutCrash) {
	// Le verdict importe peu : aucun de ces fichiers ne doit faire tomber le programme.
	const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(64, 40), 6);
	const NkVector<uint8> png = ToPNG(Quadrants(64, 40));
	const NkString d = Folder("abimees");
	int32 readCount = 0;
	for (int32 seed = 1; seed <= 300; ++seed) {
		NkVector<uint8> v = (seed & 1) ? jpg : png;
		uint32 h = uint32(seed) * 2654435761u;
		for (int32 k = 0; k < 4; ++k) {
			h = h * 1664525u + 1013904223u;
			v[(h >> 8) % v.Size()] = uint8(h >> 3);
		}
		// Écrite AVANT d'être lue : si le décodeur tombe, l'image coupable reste sur le disque.
		NkFile::WriteAllBytes((d + "/derniere.img").CStr(), v);
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), {}, r);
		++readCount;
	}
	ASSERT_EQUAL(300, readCount);
}

TEST_CASE(NKPhotoImport, ReducedAndWithoutMetadata) {
	const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(1600, 900), 6);
	ASSERT_TRUE(Contains(jpg, "GPS-TEMOIN", 10)); // le témoin est bien dans la source
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
	ASSERT_EQUAL(1024, r.image.Width());
	ASSERT_EQUAL(576, r.image.Height());
	ASSERT_EQUAL(kUpright, Corners(r.image));
	const NkString d = Folder("sauve");
	const NkString path = d + "/photo.jpg";
	NkPhotoSaveOptions s;
	s.jpeg = true;
	ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, path, s)));
	const NkVector<uint8> written = NkFile::ReadAllBytes(path.CStr());
	ASSERT_TRUE(written.Size() > 1000);
	ASSERT_FALSE(Contains(written, "GPS-TEMOIN", 10));
	ASSERT_FALSE(Contains(written, "Exif", 4));
	// Le poids maximal est tenu, et l'image reste lisible.
	s.maxBytes = written.Size() / 2;
	ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, path, s)));
	ASSERT_TRUE(uint64(NkFile::GetFileSize(path.CStr())) <= s.maxBytes);
	ASSERT_TRUE(NkPhotoImportFile(path, {}, r));
	ASSERT_EQUAL(kUpright, Corners(r.image));
}

// ── Les options : chaque correction est un choix, essayé allumé ET éteint (décision de Rodolf, 15/12/2026) ──────────

TEST_CASE(NKPhotoOptions, StraightenThePhoto) {
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(300, 200), o);
		NkPhotoImportResult upright;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, upright));
		ASSERT_EQUAL(kUpright, Corners(upright.image));
		ASSERT_EQUAL(o, upright.orientation);

		NkPhotoImportOptions asIs;
		asIs.applyOrientation = false;
		NkPhotoImportResult stored;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), asIs, stored));
		ASSERT_EQUAL(o, stored.orientation); // l'appelant sait qu'elle est couchée
		ASSERT_EQUAL(o >= 5 ? 200 : 300, stored.image.Width());
		// Éteinte : au pixel, le même fichier dont l'étiquette dirait « droite ».
		NkVector<uint8> without = jpg;
		without[30] = 1;
		NkPhotoImportResult reference;
		ASSERT_TRUE(NkPhotoImportMemory(without.Data(), without.Size(), {}, reference));
		ASSERT_TRUE(SameRows(stored.image, reference.image, reference.image.Height()));
		if (o > 1)
			ASSERT_FALSE(Corners(stored.image) == kUpright);
	}
}

TEST_CASE(NKPhotoOptions, MaximumSize) {
	const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(1600, 900), 1);
	NkPhotoImportOptions o;
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_EQUAL(1024, r.image.Width());
	o.maxSide = 300;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_EQUAL(300, r.image.Width());
	o.maxSide = 0; // taille d'origine
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_EQUAL(1600, r.image.Width());
	ASSERT_EQUAL(900, r.image.Height());
	o.maxSourcePixels = 1000000; // ... dans la limite de mémoire, qui reste un refus nommé
	ASSERT_FALSE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Too_Large), int32(r.error));
}

TEST_CASE(NKPhotoOptions, DamagedPhoto) {
	const NkVector<uint8> intact = ToOrientedJPEG(Quadrants(400, 320), 1);
	NkPhotoImportOptions refuse;
	NkPhotoImportOptions keep;
	keep.damaged = NkPhotoDamaged::NK_PhotoDamaged_Keep;
	NkPhotoImportResult whole;
	ASSERT_TRUE(NkPhotoImportMemory(intact.Data(), intact.Size(), refuse, whole));
	ASSERT_FALSE(whole.damaged);
	ASSERT_EQUAL(320, int32(whole.rowsRead));
	ASSERT_EQUAL(320, int32(whole.rowsTotal));

	const NkVector<uint8> damagedOnes[2] = {Truncate(intact, 2, 3), Corrupt(intact)};
	const NkPhotoError expected[2] = {NkPhotoError::NK_PhotoError_Truncated, NkPhotoError::NK_PhotoError_Corrupt};
	for (int32 i = 0; i < 2; ++i) {
		const NkVector<uint8> before = damagedOnes[i];
		NkPhotoImportResult non;
		ASSERT_FALSE(NkPhotoImportMemory(damagedOnes[i].Data(), damagedOnes[i].Size(), refuse, non));
		ASSERT_EQUAL(int32(expected[i]), int32(non.error));
		ASSERT_FALSE(non.image.IsValid());
		ASSERT_TRUE(non.damaged); // l'information vient aussi avec le refus
		ASSERT_EQUAL(320, int32(non.rowsTotal));

		NkPhotoImportResult yes;
		ASSERT_TRUE(NkPhotoImportMemory(damagedOnes[i].Data(), damagedOnes[i].Size(), keep, yes));
		ASSERT_TRUE(yes.damaged);
		ASSERT_EQUAL(int32(non.rowsRead), int32(yes.rowsRead));
		ASSERT_TRUE(yes.rowsRead >= 64 && yes.rowsRead < 320);
		ASSERT_EQUAL(400, yes.image.Width());
		ASSERT_EQUAL(320, yes.image.Height());
		// Les lignes dites lues sont celles de la photo entière, au pixel (les deux dernières mêlent leur couleur au
		// vide d'en dessous). Corrompue, la lecture ne perd le fil qu'un peu APRÈS l'endroit touché : seules les lignes
		// d'avant sont sûres. Tout en bas, rien n'a été inventé.
		ASSERT_TRUE(SameRows(yes.image, whole.image, i == 0 ? int32(yes.rowsRead) - 2 : int32(yes.rowsRead) / 2));
		ASSERT_EQUAL(4, Shade(yes.image, 200, 319));
		ASSERT_TRUE(Same(before, damagedOnes[i])); // le fichier du joueur n'est pas touché
	}

	// Garder une photo SAINE ne change rien, et un PNG coupé reste refusé : son décodeur ne dit pas ce qu'il a lu.
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(intact.Data(), intact.Size(), keep, r));
	ASSERT_FALSE(r.damaged);
	ASSERT_TRUE(SameRows(r.image, whole.image, 320));
	const NkVector<uint8> png = Truncate(ToPNG(Quadrants(200, 120)), 1, 2);
	ASSERT_FALSE(NkPhotoImportMemory(png.Data(), png.Size(), keep, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Truncated), int32(r.error));
	ASSERT_TRUE(r.damaged);
	// Coupé avant la première rangée : il n'y a rien à garder.
	const NkVector<uint8> none = Truncate(intact, 1, 12);
	ASSERT_FALSE(NkPhotoImportMemory(none.Data(), none.Size(), keep, r));
}

TEST_CASE(NKPhotoOptions, KeepDoesNotDisarmSafety) {
	// Toutes les corrections éteintes : les refus de sécurité restent.
	NkPhotoImportOptions all;
	all.applyOrientation = false;
	all.damaged = NkPhotoDamaged::NK_PhotoDamaged_Keep;
	all.stripMetadata = false;
	all.keepOriginal = true;
	all.maxSide = 0;
	const NkVector<uint8> intact = ToOrientedJPEG(Quadrants(64, 40), 6);
	usize frameSize = 2;
	while (frameSize + 4 < intact.Size() && intact[frameSize + 1] != 0xC0)
		frameSize += 2 + (usize(intact[frameSize + 2]) << 8 | intact[frameSize + 3]);
	ASSERT_EQUAL(0xC0, int32(intact[frameSize + 1]));
	// Une bombe de 60 000 x 60 000 cachée derrière un faux petit cadre, avec des octets perdus entre les deux.
	for (int32 lost = 0; lost < 2; ++lost) {
		NkVector<uint8> bomb;
		for (usize i = 0; i < frameSize; ++i)
			bomb.PushBack(intact[i]);
		const uint8 wrong[] = {0xFF, 0xC1, 0, 11, 8, 0, 16, 0, 16, 1, 1, 0x11, 0};
		for (const uint8 b : wrong)
			bomb.PushBack(b);
		for (int32 k = 0; k < lost * 3; ++k)
			bomb.PushBack(0x20);
		const usize longSide = bomb.Size();
		for (usize i = frameSize; i < intact.Size(); ++i)
			bomb.PushBack(intact[i]);
		bomb[longSide + 5] = bomb[longSide + 7] = 0xEA;
		bomb[longSide + 6] = bomb[longSide + 8] = 0x60;
		NkPhotoImportResult r;
		ASSERT_FALSE(NkPhotoImportMemory(bomb.Data(), bomb.Size(), all, r));
		ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Too_Large), int32(r.error));
	}
	int32 readCount = 0;
	for (int32 seed = 1; seed <= 600; ++seed) {
		NkVector<uint8> v = intact;
		uint32 h = uint32(seed) * 2654435761u;
		for (int32 k = 0; k < 5; ++k) {
			h = h * 1664525u + 1013904223u;
			v[(h >> 8) % (seed & 1 ? v.Size() : usize(700))] = uint8(h >> 3);
		}
		if (seed % 3 == 0)
			v = Truncate(v, int32(h % 97) + 2, 100);
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), all, r);
		ASSERT_TRUE(r.rowsRead <= r.rowsTotal);
		++readCount;
	}
	ASSERT_EQUAL(600, readCount);
}

TEST_CASE(NKPhotoOptions, MetadataAndOriginal) {
	const NkVector<uint8> jpg = ToOrientedJPEG(Quadrants(300, 200), 6);
	const NkString d = Folder("metadonnees");
	NkPhotoImportOptions o;
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_TRUE(r.exif.Empty()); // par défaut : effacées, et pas de copie
	ASSERT_TRUE(r.original.Empty());

	o.stripMetadata = false;
	o.keepOriginal = true;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_TRUE(Contains(r.exif, "GPS-TEMOIN", 10));
	ASSERT_TRUE(Same(jpg, r.original));
	for (int32 format = 0; format < 2; ++format) {
		NkPhotoSaveOptions s;
		s.jpeg = format == 0;
		s.exif = r.exif;
		const NkString path = d + (s.jpeg ? "/garde.jpg" : "/garde.png");
		ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, path, s)));
		const NkVector<uint8> written = NkFile::ReadAllBytes(path.CStr());
		ASSERT_TRUE(Contains(written, "GPS-TEMOIN", 10));
		ASSERT_TRUE(Contains(written, s.jpeg ? "Exif" : "eXIf", 4));
		// L'étiquette d'orientation est remise à « droite » : relue, la photo ne tourne pas une seconde fois.
		NkPhotoImportResult reread;
		ASSERT_TRUE(NkPhotoImportMemory(written.Data(), written.Size(), {}, reread));
		ASSERT_FALSE(reread.damaged);
		ASSERT_EQUAL(1, reread.orientation);
		ASSERT_EQUAL(300, reread.image.Width());
		ASSERT_EQUAL(kUpright, Corners(reread.image));
	}

	// L'original est rendu même quand l'image est refusée.
	const NkVector<uint8> truncated = Truncate(jpg, 1, 2);
	ASSERT_FALSE(NkPhotoImportMemory(truncated.Data(), truncated.Size(), o, r));
	ASSERT_TRUE(Same(truncated, r.original));
}

TEST_CASE(NKPhotoOptions, RequestReachesThePicker) {
	const NkString d = Folder("demande");
	const NkString source = Folder("dehors3") + "/photo.jpg";
	const NkVector<uint8> truncated = Truncate(ToOrientedJPEG(Quadrants(400, 320), 3), 2, 3);
	NkFile::WriteAllBytes(source.CStr(), truncated);
	NkPhotoPickRequest q;
	q.slot = "profil";
	// voie 0 : l'ordinateur importe ; voie 1 : le pont du téléphone n'a fait que recopier l'original.
	for (int32 path = 0; path < 2; ++path) {
		BenchProvider f;
		f.answer = path == 0 ? 1 : 4;
		f.source = source;
		NkPhotoPicker p(&f);
		p.SetFolder(d);

		q.damaged = NkPhotoDamaged::NK_PhotoDamaged_Refuse;
		q.keepOriginal = false;
		q.applyOrientation = true;
		ASSERT_TRUE(p.Open(q));
		p.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Refused), int32(p.GetState()));
		ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Truncated), int32(p.GetError()));
		ASSERT_TRUE(p.GetRefusedInfo().damaged); // de quoi dire « 200 lignes sur 320 » au joueur
		ASSERT_TRUE(p.GetRefusedInfo().rowsRead > 0 && p.GetRefusedInfo().rowsRead < 320);
		ASSERT_EQUAL(320, int32(p.GetRefusedInfo().rowsTotal));
		p.Reset();

		q.damaged = NkPhotoDamaged::NK_PhotoDamaged_Keep;
		q.keepOriginal = true;
		q.applyOrientation = false;
		ASSERT_TRUE(p.Open(q));
		// Voie du téléphone : l'application meurt ici ; la neuve ne connaît pas la demande, elle la relit sur le
		// disque.
		NkPhotoPicker fresh;
		fresh.SetFolder(d);
		if (path == 1)
			ASSERT_TRUE(fresh.Recover("profil"));
		else
			p.Update();
		NkPhotoPickResult r;
		ASSERT_TRUE((path == 1 ? fresh : p).TakeResult(r));
		ASSERT_EQUAL(1, int32(r.files.Size()));
		ASSERT_EQUAL(1, int32(r.originals.Size()));
		if (r.files.Empty() || r.originals.Empty())
			return; // déjà rouge : la suite lirait une liste vide
		ASSERT_TRUE(r.damaged);
		ASSERT_EQUAL(320, int32(r.rowsTotal));
		ASSERT_TRUE(Same(truncated, NkFile::ReadAllBytes(r.originals[0].CStr())));
		NkPhotoImportResult reread;
		ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, reread));
		ASSERT_EQUAL(4, Shade(reread.image, 200, 319));					   // ni redressée, ni remplie
		ASSERT_TRUE(Same(truncated, NkFile::ReadAllBytes(source.CStr()))); // l'image du joueur est intacte
	}
}

// Android lit une photo aux données écrasées sans rien en dire : le jeu doit l'apprendre quand même, et l'image du
// système reste quand elle est bonne.
TEST_CASE(NKPhotoOptions, SystemDoesNotTellEverything) {
	const NkString d = Folder("systeme");
	const NkString source = Folder("dehors4") + "/photo";
	const NkVector<uint8> intact = ToOrientedJPEG(Quadrants(400, 320), 6);
	NkVector<uint8> giant = intact; // seules les dimensions annoncées changent : 20000 sur 20000
	for (usize i = 0; i + 8 < giant.Size(); ++i) {
		if (giant[i] == 0xFF && giant[i + 1] == 0xC0) {
			giant[i + 5] = giant[i + 7] = 0x4E;
			giant[i + 6] = giant[i + 8] = 0x20;
			break;
		}
	}

	// Ce que fait chaque cas : la source, la demande, la largeur attendue (0 : refusée ; 8 : l'image du système).
	struct Case {
			NkVector<uint8> bytes;
			bool keep;
			bool original;
			bool silent; // vrai : le système rend son image ; faux : il refuse
			int32 width;
			bool damaged;
	};

	const Case cases[8] = {
		{intact, false, false, true, 8, false},					   // bonne : la sienne reste
		{Corrupt(intact), false, false, true, 0, true},			   // abîmée en silence : refusée, et dite
		{Corrupt(intact), true, false, true, 200, true},		   // gardée : la nôtre, et dite
		{ToPNG(Quadrants(40, 30)), false, false, true, 8, false},  // pas un JPEG : la sienne reste
		{giant, false, false, true, 8, false},					   // au-delà de notre limite : la sienne reste
		{giant, true, true, true, 8, false},					   // de même avec des options, original compris
		{intact, false, false, false, 200, false},				   // il la refuse, nous savons la lire
		{ToPNG(Quadrants(40, 30)), false, true, true, 40, false}}; // demande à nous : la nôtre, original compris
	for (int32 i = 0; i < 8; ++i) {
		const Case &c = cases[i];
		NkFile::WriteAllBytes(source.CStr(), c.bytes);
		BenchProvider f;
		f.answer = c.silent ? 5 : 4;
		f.source = source;
		NkPhotoPicker p(&f);
		p.SetFolder(d);
		NkPhotoPickRequest q;
		q.slot = "profil";
		q.maxSide = 200;
		q.damaged = c.keep ? NkPhotoDamaged::NK_PhotoDamaged_Keep : NkPhotoDamaged::NK_PhotoDamaged_Refuse;
		q.keepOriginal = c.original;
		ASSERT_TRUE(p.Open(q));
		ASSERT_TRUE(NkFile::Exists(NkPhotoPicker::RequestPath(d, "profil").CStr()));
		p.Update();
		if (c.width == 0) {
			ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Refused), int32(p.GetState()));
			ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Corrupt), int32(p.GetError()));
			ASSERT_TRUE(p.GetRefusedInfo().damaged);
			ASSERT_TRUE(p.GetRefusedInfo().rowsTotal > 0);
			p.Reset();
		} else {
			NkPhotoPickResult r;
			ASSERT_TRUE(p.TakeResult(r));
			ASSERT_EQUAL(1, int32(r.files.Size()));
			ASSERT_EQUAL(c.original ? 1 : 0, int32(r.originals.Size()));
			if (r.files.Empty())
				return; // déjà rouge
			NkPhotoImportResult reread;
			ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, reread));
			ASSERT_EQUAL(c.width, reread.image.Width());
			ASSERT_EQUAL(c.damaged, r.damaged);
			if (!r.originals.Empty())
				ASSERT_TRUE(Same(c.bytes, NkFile::ReadAllBytes(r.originals[0].CStr())));
		}
		// L'original recopié ne traîne pas, sauf quand c'est lui qui est rendu.
		ASSERT_EQUAL(c.original && c.width == 8, NkFile::Exists((d + "/profil@7.brute").CStr()));
		NkFile::Delete((d + "/profil@7.brute").CStr());
	}
}

TEST_CASE(NKPhotoImport, Cropping) {
	const NkImage im = Quadrants(300, 200);
	const NkPhotoCropRect square = NkPhotoCoverRect(300, 200, 1.f);
	ASSERT_NEAR(50.f, square.x, 0.01f);
	ASSERT_NEAR(200.f, square.width, 0.01f);
	const NkImage disc = NkPhotoCrop(im, square, 128, 128, true);
	ASSERT_EQUAL(128, disc.Width());
	ASSERT_EQUAL(0, int32(disc.RowPtr(0)[3]));
	ASSERT_EQUAL(255, int32(disc.RowPtr(64)[64 * 4 + 3]));
	// Un doigt qui sort de l'image : borné, jamais refusé.
	NkPhotoCropRect far;
	far.x = -500.f;
	far.y = 5000.f;
	far.width = 50.f;
	far.height = 50.f;
	ASSERT_TRUE(NkPhotoCrop(im, far, 32, 32).IsValid());
}

TEST_CASE(NKPhotoPicker, ChooseCancelRefuse) {
	const NkString d = Folder("choix");
	const NkString source = Folder("dehors") + "/vacances.jpg";
	NkFile::WriteAllBytes(source.CStr(), ToOrientedJPEG(Quadrants(1600, 900), 8));
	BenchProvider bench;
	NkPhotoPicker p(&bench);
	p.SetFolder(d);
	NkPhotoPickRequest q;
	q.slot = "profil";

	bench.answer = 1;
	bench.source = source;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Chosen), int32(p.GetState()));
	NkPhotoPickResult r;
	ASSERT_TRUE(p.TakeResult(r));
	ASSERT_EQUAL(1, int32(r.files.Size()));
	NkPhotoImportResult im;
	ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, im));
	ASSERT_EQUAL(1024, im.image.Width());
	ASSERT_EQUAL(kUpright, Corners(im.image));
	ASSERT_FALSE(p.TakeResult(r)); // un résultat ne se rend qu'une fois

	// Une seconde photo remplace la première, sans toucher à celle d'un autre nom.
	NkFile::WriteAllText((d + "/profil_2@1.png").CStr(), "autre");
	ASSERT_TRUE(p.Open(q));
	p.Update();
	NkPhotoPickResult r2;
	ASSERT_TRUE(p.TakeResult(r2));
	ASSERT_TRUE(NkFile::Exists(r2.files[0].CStr()));
	ASSERT_FALSE(NkFile::Exists(r.files[0].CStr()) && r.files[0] != r2.files[0]);
	ASSERT_TRUE(NkFile::Exists((d + "/profil_2@1.png").CStr()));

	bench.answer = 2;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Cancelled), int32(p.GetState()));
	p.Reset();

	NkFile::WriteAllText(source.CStr(), "ceci n'est pas une image, malgre son nom");
	bench.answer = 1;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Refused), int32(p.GetState()));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_Not_An_Image), int32(p.GetError()));
	p.Reset();

	bench.answer = 3;
	ASSERT_FALSE(p.Open(q));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PhotoError_No_Picker), int32(p.GetError()));
	p.Reset();
	q.slot = "../evasion";
	ASSERT_FALSE(p.Open(q));
}

TEST_CASE(NKPhotoPicker, AppKilledDuringTheChoice) {
	const NkString d = Folder("tuee");
	const NkString source = Folder("dehors2") + "/a.png";
	NkFile::WriteAllBytes(source.CStr(), ToPNG(Quadrants(300, 200)));
	NkPhotoPickRequest q;
	q.slot = "profil";
	{
		BenchProvider silent; // ouvre, puis l'application meurt avant la réponse
		NkPhotoPicker dead(&silent);
		dead.SetFolder(d);
		ASSERT_TRUE(dead.Open(q));
	}
	NkPhotoPickResult r;
	{
		// Vu sur l'émulateur : la réponse arrive APRÈS le démarrage du jeu. Recover ne la voit pas, Update la guette.
		NkPhotoPicker late;
		late.SetFolder(d);
		ASSERT_FALSE(late.Recover("profil"));
		late.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Idle), int32(late.GetState()));
		NkPhotoPicker::ImportInto(d, q, source);
		const float64 end = NkChrono::Now().seconds + 3.0;
		while (late.GetState() == NkPhotoPickState::NK_PhotoPickState_Idle && NkChrono::Now().seconds < end)
			late.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Chosen), int32(late.GetState()));
		ASSERT_TRUE(late.TakeResult(r));
	}
	NkPhotoPicker fresh;
	fresh.SetFolder(d);
	NkPhotoPicker::ImportInto(d, q, source); // ce que fait l'activité neuve
	ASSERT_TRUE(fresh.Recover("profil"));
	ASSERT_TRUE(fresh.TakeResult(r));
	ASSERT_TRUE(NkFile::Exists(r.files[0].CStr()));

	// Un résultat qui désigne un fichier hors du dossier privé est refusé.
	NkVector<NkString> outside;
	outside.PushBack(source);
	NkPhotoPicker::WriteChosen(d, "profil", outside);
	ASSERT_TRUE(fresh.Recover("profil"));
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PhotoPickState_Refused), int32(fresh.GetState()));
}

TEST_CASE(NKPhotoCamera, UprightInEveryGrip) {
	const NkCameraFacing sides[2] = {NkCameraFacing::NK_CameraFacing_Back, NkCameraFacing::NK_CameraFacing_Front};
	const NkPixelFormat formats[3] = {NkPixelFormat::NK_PixelFormat_YUV420, NkPixelFormat::NK_PixelFormat_NV12,
									  NkPixelFormat::NK_PixelFormat_RGBA8};
	for (int32 f = 0; f < 3; ++f) {
		for (int32 c = 0; c < 2; ++c) {
			for (int32 rotation = 0; rotation < 360; rotation += 90) {
				NkSyntheticCameraBackend cam;
				cam.settings.format = formats[f];
				cam.settings.displayRotation = rotation;
				NkPhotoCamera photo(&cam);
				NkPhotoCameraConfig config;
				config.facing = sides[c];
				config.width = 640;
				config.height = 480;
				ASSERT_TRUE(photo.Open(config));
				Advance(photo);
				ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Live), int32(photo.GetState()));
				NkImage shot;
				ASSERT_TRUE(photo.TakePhoto(shot));
				ASSERT_EQUAL(kUpright, Corners(shot));
				ASSERT_EQUAL(c == 1 ? kMirrored : kUpright, Corners(photo.GetPreview()));
				// Téléphone debout : image debout.
				const bool portrait = rotation == 0 || rotation == 180;
				ASSERT_EQUAL(portrait ? 480 : 640, shot.Width());
				// Le disque reste rond : même largeur et même hauteur au pixel près.
				int32 large = 0;
				int32 tall = 0;
				for (int32 x = 0; x < shot.Width(); ++x)
					large += Shade(shot, x, shot.Height() / 2) == 4 ? 1 : 0;
				for (int32 y = 0; y < shot.Height(); ++y)
					tall += Shade(shot, shot.Width() / 2, y) == 4 ? 1 : 0;
				ASSERT_TRUE(large > 100);
				ASSERT_NEAR(float32(large), float32(tall), 3.f);
			}
		}
	}
}

TEST_CASE(NKPhotoCamera, PermissionsAndRefusals) {
	struct Case {
			NkCameraPermission answer;
			NkPhotoCameraError expected;
	};

	const Case cases[3] = {
		{NkCameraPermission::NK_CameraPermission_Granted, NkPhotoCameraError::NK_PhotoCameraError_None},
		{NkCameraPermission::NK_CameraPermission_Denied, NkPhotoCameraError::NK_PhotoCameraError_Denied},
		{NkCameraPermission::NK_CameraPermission_Denied_Forever,
		 NkPhotoCameraError::NK_PhotoCameraError_Denied_Forever},
	};
	for (const Case &k : cases) {
		NkSyntheticCameraBackend cam;
		cam.settings.permission = NkCameraPermission::NK_CameraPermission_Not_Asked;
		cam.settings.answer = k.answer;
		NkPhotoCamera photo(&cam);
		ASSERT_EQUAL(0, int32(cam.askCount)); // rien n'est demandé avant de s'en servir
		ASSERT_TRUE(photo.Open());
		ASSERT_EQUAL(1, int32(cam.askCount));
		ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Asking), int32(photo.GetState()));
		ASSERT_EQUAL(0, int32(cam.openCount));
		photo.OnPause(); // la question du système met le jeu en pause : elle ne s'annule pas pour autant
		photo.OnResume();
		Advance(photo, 10);
		ASSERT_EQUAL(int32(k.expected), int32(photo.GetError()));
		ASSERT_EQUAL(k.expected == NkPhotoCameraError::NK_PhotoCameraError_None ? 1 : 0, int32(cam.openCount));
	}
	const NkCameraErrorCode codes[2] = {NkCameraErrorCode::NK_CameraErrorCode_Busy,
										NkCameraErrorCode::NK_CameraErrorCode_Disabled};
	const NkPhotoCameraError messages[2] = {NkPhotoCameraError::NK_PhotoCameraError_Busy,
											NkPhotoCameraError::NK_PhotoCameraError_Disabled};
	for (int32 i = 0; i < 2; ++i) {
		NkSyntheticCameraBackend cam;
		cam.settings.openError = codes[i];
		NkPhotoCamera photo(&cam);
		ASSERT_FALSE(photo.Open());
		ASSERT_EQUAL(int32(messages[i]), int32(photo.GetError()));
	}
	{
		NkSyntheticCameraBackend cam;
		cam.settings.hasBack = cam.settings.hasFront = false;
		NkPhotoCamera photo(&cam);
		ASSERT_FALSE(photo.Open());
		ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PhotoCameraError_No_Camera), int32(photo.GetError()));
	}
	{
		NkSyntheticCameraBackend cam;
		cam.settings.silent = true;
		NkPhotoCamera photo(&cam);
		NkPhotoCameraConfig config;
		config.firstImageTimeout = -1.f;
		ASSERT_TRUE(photo.Open(config));
		Advance(photo);
		ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PhotoCameraError_No_Image), int32(photo.GetError()));
		ASSERT_FALSE(cam.IsOpen());
	}
}

TEST_CASE(NKPhotoCamera, BackgroundSwitchAndInterruption) {
	NkSyntheticCameraBackend cam;
	NkPhotoCamera photo(&cam);
	ASSERT_TRUE(photo.Open());
	Advance(photo);
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CameraFacing_Front), int32(photo.GetFacing()));
	ASSERT_TRUE(photo.Switch());
	Advance(photo);
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CameraFacing_Back), int32(photo.GetFacing()));
	ASSERT_EQUAL(kUpright, Corners(photo.GetPreview()));

	photo.OnPause();
	ASSERT_FALSE(cam.IsOpen()); // réellement fermée, pas seulement oubliée
	const uint32 openings = cam.openCount;
	Advance(photo, 20);
	ASSERT_EQUAL(int32(openings), int32(cam.openCount));
	photo.OnResume();
	Advance(photo);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Live), int32(photo.GetState()));
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CameraFacing_Back), int32(photo.GetFacing())); // la même caméra

	cam.Interrupt();
	photo.Update();
	ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PhotoCameraError_Interrupted), int32(photo.GetError()));

	NkSyntheticCameraBackend alone;
	alone.settings.hasBack = false;
	NkPhotoCamera one(&alone);
	ASSERT_TRUE(one.Open());
	ASSERT_FALSE(one.CanSwitch());
	ASSERT_FALSE(one.Switch());
}

TEST_CASE(NKPhotoCamera, BackgroundForgottenByTheGame) {
	NkPhotoCamera neverOpened;
	neverOpened.Update(); // aucun dorsal encore : ne doit rien faire, ni tomber

	NkSyntheticCameraBackend cam;
	NkPhotoCamera photo(&cam);
	ASSERT_TRUE(photo.Open());
	Advance(photo);
	cam.settings.background = true; // le système nous met derrière, et le jeu n'appelle PAS OnPause
	photo.Update();
	ASSERT_FALSE(cam.IsOpen());
	Advance(photo, 10);
	ASSERT_FALSE(cam.IsOpen());
	cam.settings.background = false;
	Advance(photo);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Live), int32(photo.GetState()));

	// Le jeu a demandé SA pause : le retour devant ne la lève pas à sa place.
	cam.settings.background = true;
	photo.Update();
	photo.OnPause();
	cam.settings.background = false;
	Advance(photo, 10);
	ASSERT_FALSE(cam.IsOpen());
	photo.OnResume();
	ASSERT_TRUE(cam.IsOpen());

	// La boîte de permission met l'application derrière : on attend le retour, sans ouvrir ni renoncer.
	NkSyntheticCameraBackend fresh;
	fresh.settings.permission = NkCameraPermission::NK_CameraPermission_Not_Asked;
	NkPhotoCamera request(&fresh);
	ASSERT_TRUE(request.Open());
	fresh.settings.background = true;
	Advance(request, 10);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Asking), int32(request.GetState()));
	fresh.settings.background = false;
	Advance(request, 10);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PhotoCameraState_Live), int32(request.GetState()));
	ASSERT_EQUAL(1, int32(fresh.openCount));
}

TEST_CASE(NKPhotoCamera, FiftyOpenings) {
	NkSyntheticCameraBackend cam;
	{
		NkPhotoCamera photo(&cam);
		NkPhotoCameraConfig config;
		config.width = 640;
		config.height = 480;
		for (int32 i = 0; i < 50; ++i) {
			ASSERT_TRUE(photo.Open(config));
			Advance(photo, 2);
			if (i % 3 == 0)
				photo.Switch();
			if (i % 2 == 0)
				photo.Close();
		}
	}
	// Autant de fermetures que d'ouvertures, la destruction comprise : aucune caméra laissée allumée.
	ASSERT_EQUAL(int32(cam.openCount), int32(cam.closeCount));
	ASSERT_TRUE(cam.openCount >= 50);
	ASSERT_FALSE(cam.IsOpen());
}

TEST_CASE(NKPhotoCamera, ModeChoice) {
	NkSyntheticCameraBackend cam;
	const NkVector<NkCameraDevice> list = cam.EnumerateDevices();
	const NkVector<NkCameraDevice::Mode> &m = list[0].modes;
	ASSERT_EQUAL(2, NkCameraChooseMode(m, 1280, 720));
	ASSERT_EQUAL(3, NkCameraChooseMode(m, 800, 600)); // jamais le premier de la liste (12 millions de pixels)
	ASSERT_EQUAL(1, NkCameraChooseMode(m, 1600, 900));
	ASSERT_EQUAL(-1, NkCameraChooseMode({}, 640, 480));
}
