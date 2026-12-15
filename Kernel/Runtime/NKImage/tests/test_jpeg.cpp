// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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

	using Octets = NkVector<nk_uint8>;

	Octets Temoin(const char *nom) {
		NkString chemin("Kernel/Runtime/NKImage/tests/temoins/jpeg/");
		chemin += nom;
		return NkFile::ReadAllBytes(chemin.CStr());
	}

	bool Lire(const Octets &octets, NkImage &image, int32 canaux) {
		return image.LoadFromMemory(octets.Data(), octets.Size(), canaux) && image.IsValid();
	}

	/// Écarts entre la lecture du .jpg et celle de son .png ; false si l'une des deux manque ou si la taille diffère.
	bool Ecarts(const char *nom, int32 &plusGrand, float64 &moyen) {
		NkString jpg(nom);
		jpg += ".jpg";
		NkString png(nom);
		png += ".png";
		NkImage a;
		NkImage b;
		if (!Lire(Temoin(jpg.CStr()), a, 3) || !Lire(Temoin(png.CStr()), b, 3))
			return false;
		if (a.Width() != b.Width() || a.Height() != b.Height())
			return false;
		plusGrand = 0;
		int64 somme = 0;
		for (int32 y = 0; y < a.Height(); ++y) {
			for (int32 x = 0; x < a.Width() * 3; ++x) {
				const int32 d = int32(a.RowPtr(y)[x]) - int32(b.RowPtr(y)[x]);
				const int32 e = d < 0 ? -d : d;
				plusGrand = e > plusGrand ? e : plusGrand;
				somme += e;
			}
		}
		moyen = float64(somme) / float64(a.Width() * a.Height() * 3);
		return true;
	}

	/// Pose un APP1 Exif d'orientation `o` juste après le début du fichier, suivi d'un APP1 XMP si `xmp`.
	Octets AvecOrientation(const Octets &jpg, int32 o, bool xmp) {
		const nk_uint8 exif[] = {0xFF, 0xE1, 0, 34, 'E', 'x', 'i', 'f', 0, 0, 'M', 'M', 0, 42, 0, 0, 0, 8,
								 0, 1, 0x01, 0x12, 0, 3, 0, 0, 0, 1, 0, nk_uint8(o), 0, 0, 0, 0, 0, 0};
		const nk_uint8 autre[] = {0xFF, 0xE1, 0, 14, 'h', 't', 't', 'p', ':', '/', '/', 'n', 's', '.', 'a', 0};
		Octets v;
		v.PushBack(jpg[0]);
		v.PushBack(jpg[1]);
		for (usize i = 0; i < sizeof(exif); ++i)
			v.PushBack(exif[i]);
		for (usize i = 0; xmp && i < sizeof(autre); ++i)
			v.PushBack(autre[i]);
		for (usize i = 2; i < jpg.Size(); ++i)
			v.PushBack(jpg[i]);
		return v;
	}

	/// Nombre de pixels de `vue` qui ne sont pas celui que la norme met là, d'après l'image rangée `fichier` ; -1 si la
	/// taille est fausse. La ligne l et la colonne c du fichier se posent en (x, y) de l'image vue.
	int32 MalPlaces(const NkImage &fichier, const NkImage &vue, int32 orientation) {
		const bool couche = orientation >= 5;
		const int32 w = couche ? fichier.Height() : fichier.Width();
		const int32 h = couche ? fichier.Width() : fichier.Height();
		if (vue.Width() != w || vue.Height() != h)
			return -1;
		int32 faux = 0;
		for (int32 l = 0; l < fichier.Height(); ++l) {
			for (int32 c = 0; c < fichier.Width(); ++c) {
				int32 x = 0;
				int32 y = 0;
				switch (orientation) {
					case 1: x = c; y = l; break;				 // ligne 0 en haut, colonne 0 à gauche
					case 2: x = w - 1 - c; y = l; break;		 // haut, droite
					case 3: x = w - 1 - c; y = h - 1 - l; break; // bas, droite
					case 4: x = c; y = h - 1 - l; break;		 // bas, gauche
					case 5: x = l; y = c; break;				 // gauche, haut
					case 6: x = w - 1 - l; y = c; break;		 // droite, haut
					case 7: x = w - 1 - l; y = h - 1 - c; break; // droite, bas
					default: x = l; y = h - 1 - c; break;		 // gauche, bas
				}
				const uint8 *p = fichier.RowPtr(l) + usize(c) * 3;
				const uint8 *q = vue.RowPtr(y) + usize(x) * 3;
				faux += (p[0] != q[0] || p[1] != q[1] || p[2] != q[2]) ? 1 : 0;
			}
		}
		return faux;
	}

} // namespace

TEST_CASE(NKImageJPEG, J1_CouleurPleineEtGrisCommeLibjpeg) {
	const char *noms[] = {"base_444", "base_444_reprise", "base_gris_reprise", "prog_444_reprise", "prog_gris"};
	for (const char *nom : noms) {
		int32 plusGrand = 999;
		float64 moyen = 999.0;
		ASSERT_TRUE(Ecarts(nom, plusGrand, moyen));
		ASSERT_TRUE(plusGrand <= 2);
	}
}

TEST_CASE(NKImageJPEG, J2_CouleurReduite) {
	const char *noms[] = {"base_420_reprise", "prog_420"};
	for (const char *nom : noms) {
		int32 plusGrand = 999;
		float64 moyen = 999.0;
		ASSERT_TRUE(Ecarts(nom, plusGrand, moyen));
		ASSERT_TRUE(moyen < 3.0);
	}
}

TEST_CASE(NKImageJPEG, J3_HuitOrientationsEXIF) {
	const char *noms[] = {"base_444.jpg", "base_420_reprise.jpg", "base_gris_reprise.jpg", "prog_444_reprise.jpg", "prog_gris.jpg"};
	for (const char *nom : noms) {
		const Octets jpg = Temoin(nom);
		NkImage fichier;
		ASSERT_TRUE(Lire(jpg, fichier, 3));
		for (int32 o = 1; o <= 8; ++o) {
			NkImage vue;
			ASSERT_TRUE(Lire(AvecOrientation(jpg, o, false), vue, 3));
			ASSERT_EQUAL(0, MalPlaces(fichier, vue, o));
		}
	}
}

TEST_CASE(NKImageJPEG, J4_UnSegmentXMPGardeLOrientation) {
	const Octets jpg = Temoin("base_444.jpg");
	NkImage fichier;
	ASSERT_TRUE(Lire(jpg, fichier, 3));
	for (int32 o = 2; o <= 8; ++o) {
		NkImage vue;
		ASSERT_TRUE(Lire(AvecOrientation(jpg, o, true), vue, 3));
		ASSERT_EQUAL(0, MalPlaces(fichier, vue, o));
	}
}

// ── DecodeEx : ce qui se lit, et ce qu'on en sait (15/12/2026) ──────────────────────────────────────────────────────

namespace {

	const char *const kTemoins[] = {"base_444.jpg",			 "base_444_reprise.jpg", "base_420_reprise.jpg", "base_gris_reprise.jpg",
									"prog_444_reprise.jpg", "prog_420.jpg",			"prog_gris.jpg"};

	NkImage LireTout(const Octets &o, NkJPEGDecodeReport &r, bool redresser = true) {
		NkJPEGDecodeOptions choix;
		choix.applyOrientation = redresser;
		return NkJPEGCodec::DecodeEx(o.Data(), o.Size(), choix, &r);
	}

	bool MemesPixels(const NkImage &a, const NkImage &b, int32 lignes) {
		if (!a.IsValid() || !b.IsValid() || a.Width() != b.Width() || a.Height() != b.Height())
			return false;
		for (int32 y = 0; y < lignes; ++y) {
			for (int32 x = 0; x < a.Width() * a.BytesPP(); ++x) {
				if (a.RowPtr(y)[x] != b.RowPtr(y)[x])
					return false;
			}
		}
		return true;
	}

	Octets Debut(const Octets &o, usize n) {
		Octets v;
		for (usize i = 0; i < n && i < o.Size(); ++i)
			v.PushBack(o[i]);
		return v;
	}

	/// Position du premier segment portant l'une des deux marques (0 si absent).
	usize Segment(const Octets &o, nk_uint8 a, nk_uint8 b) {
		usize i = 2;
		while (i + 4 < o.Size() && o[i] == 0xFF) {
			if (o[i + 1] == a || o[i + 1] == b)
				return i;
			i += 2 + (usize(o[i + 2]) << 8 | o[i + 3]);
		}
		return 0;
	}

} // namespace

TEST_CASE(NKImageJPEG, J6_UneImageSaineEstDiteSaine) {
	for (const char *nom : kTemoins) {
		const Octets jpg = AvecOrientation(Temoin(nom), 6, false);
		NkJPEGDecodeReport r;
		const NkImage droite = LireTout(jpg, r);
		ASSERT_TRUE(droite.IsValid());
		ASSERT_FALSE(r.damaged);
		ASSERT_TRUE(r.endFound);
		ASSERT_EQUAL(43, r.rowsRead);
		ASSERT_EQUAL(43, r.rowsTotal);
		ASSERT_EQUAL(6, r.orientation);
		ASSERT_EQUAL(43, droite.Width());
		// Redressement éteint : l'image telle qu'elle est rangée, et l'étiquette toujours dite.
		const NkImage rangee = LireTout(jpg, r, false);
		ASSERT_EQUAL(61, rangee.Width());
		ASSERT_EQUAL(6, r.orientation);
		NkJPEGDecodeReport s;
		ASSERT_TRUE(MemesPixels(rangee, LireTout(Temoin(nom), s), 43));
	}
}

TEST_CASE(NKImageJPEG, J7_UneImageCoupeeRendCeQuiSeLit) {
	for (const char *nom : kTemoins) {
		const Octets jpg = Temoin(nom);
		const usize donnees = Segment(jpg, 0xDA, 0xDA);
		ASSERT_TRUE(donnees > 0);
		NkJPEGDecodeReport r;
		const NkImage entiere = LireTout(jpg, r);
		int32 avant = 0;
		// Coupée de plus en plus loin : toujours dite abîmée, jamais moins de lignes, et celles-là sont justes.
		for (usize n = donnees + 4; n < jpg.Size(); n += 7) {
			const NkImage partie = LireTout(Debut(jpg, n), r);
			ASSERT_TRUE(r.damaged);
			ASSERT_FALSE(r.endFound);
			ASSERT_TRUE(r.rowsRead >= avant && r.rowsRead <= 43);
			avant = r.rowsRead;
			if (!r.progressive && r.rowsRead > 2)
				ASSERT_TRUE(MemesPixels(partie, entiere, r.rowsRead - 2));
		}
		ASSERT_TRUE(avant > 20);
		// Decode garde sa règle d'avant : un progressif sans fin n'est pas rendu.
		const Octets sansFin = Debut(jpg, jpg.Size() - 2);
		const NkImage ancien = NkJPEGCodec::Decode(sansFin.Data(), sansFin.Size());
		LireTout(sansFin, r);
		ASSERT_EQUAL(r.progressive ? 0 : 61, ancien.Width());
	}
}

TEST_CASE(NKImageJPEG, J8_FichiersFabriquesPourNuire) {
	// Chacun faisait lire ou écrire hors de la mémoire (vu sous AddressSanitizer avec le codec du 15/12 au matin).
	const Octets base = Temoin("base_420_reprise.jpg");
	const Octets prog = Temoin("prog_420.jpg");
	const usize cb = Segment(base, 0xC0, 0xC0);
	const usize cp = Segment(prog, 0xC2, 0xC2);
	ASSERT_TRUE(cb > 0 && cp > 0);
	NkJPEGDecodeReport r;

	Octets o = base; // la luminance plus petite que la couleur
	o[cb + 11] = 0x11;
	o[cb + 14] = 0x22;
	ASSERT_FALSE(LireTout(o, r).IsValid());
	o = base; // un rapport de 3 pour 2
	o[cb + 11] = 0x33;
	o[cb + 14] = 0x22;
	ASSERT_FALSE(LireTout(o, r).IsValid());

	// Deux composantes annoncées : la troisième n'existe pas.
	Octets deux;
	for (usize i = 0; i < base.Size(); ++i) {
		if (i < cb + 16 || i >= cb + 19)
			deux.PushBack(base[i]);
	}
	deux[cb + 3] = 14;
	deux[cb + 9] = 2;
	ASSERT_FALSE(LireTout(deux, r).IsValid());

	// Un second cadre, de neuf composantes, après que les plans du premier ont été alloués.
	Octets second;
	for (usize i = 0; i < cp + 19; ++i)
		second.PushBack(prog[i]);
	for (usize i = cp; i < prog.Size(); ++i)
		second.PushBack(prog[i]);
	ASSERT_FALSE(LireTout(second, r).IsValid()); // même bon, un second cadre n'existe pas dans un JPEG
	second[cp + 19 + 9] = 9;
	ASSERT_FALSE(LireTout(second, r).IsValid());
	ASSERT_TRUE(r.damaged);

	// Un balayage qui annonce deux cents composantes, puis des bornes de spectre au-delà de 63 : dits abîmés.
	const usize bal = Segment(prog, 0xDA, 0xDA);
	o = prog;
	o[bal + 4] = 200;
	LireTout(o, r);
	ASSERT_TRUE(r.damaged);
	o = prog;
	o[bal + 4 + 1 + 2 * prog[bal + 4] + 1] = 255;
	LireTout(o, r);
	ASSERT_TRUE(r.damaged);

	// Plus grand que la limite demandée : refusé avant d'allouer.
	NkJPEGDecodeOptions petit;
	petit.maxPixels = 61 * 43 - 1;
	ASSERT_FALSE(NkJPEGCodec::DecodeEx(base.Data(), base.Size(), petit, &r).IsValid());
	ASSERT_TRUE(r.tooLarge);
	petit.maxPixels = 61 * 43;
	ASSERT_TRUE(NkJPEGCodec::DecodeEx(base.Data(), base.Size(), petit, &r).IsValid());
}

TEST_CASE(NKImageJPEG, J9_CouleurReduiteAuQuart) {
	// 4:1:1 : quatre blocs de luminance côte à côte pour un bloc de couleur. Même suite de blocs que le 4:2:0 ; il
	// suffit donc de changer le cadre d'un fichier 4:2:0 fait de quatre bandes unies. Les couleurs s'étalaient.
	const uint8 bandes[4][3] = {{220, 40, 30}, {40, 180, 60}, {40, 60, 210}, {230, 210, 40}};
	NkImage im = NkImage::Alloc(64, 16, NkImagePixelFormat::NK_RGB24);
	for (int32 y = 0; y < 16; ++y) {
		for (int32 x = 0; x < 64 * 3; ++x)
			im.RowPtr(y)[x] = bandes[x / 48][x % 3];
	}
	uint8 *octets = nullptr;
	usize n = 0;
	ASSERT_TRUE(im.EncodeJPEG(octets, n, 95));
	Octets o;
	for (usize i = 0; i < n; ++i)
		o.PushBack(octets[i]);
	memory::NkFree(octets);
	const usize cadre = Segment(o, 0xC0, 0xC0);
	ASSERT_TRUE(cadre > 0);
	ASSERT_EQUAL(0x22, int32(o[cadre + 11]));
	o[cadre + 5] = 0;
	o[cadre + 6] = 8;
	o[cadre + 7] = 0;
	o[cadre + 8] = 128;
	o[cadre + 11] = 0x41;
	NkJPEGDecodeReport r;
	const NkImage vue = LireTout(o, r);
	ASSERT_FALSE(r.damaged);
	ASSERT_EQUAL(128, vue.Width());
	ASSERT_EQUAL(8, vue.Height());
	for (int32 b = 0; b < 4; ++b) {
		for (int32 c = 0; c < 3; ++c) {
			const int32 e = int32(vue.RowPtr(4)[(b * 32 + 16) * 3 + c]) - int32(bandes[b][c]);
			ASSERT_TRUE(e >= -6 && e <= 6);
		}
	}
}

TEST_CASE(NKImageJPEG, J5_TableDeHuffmanImpossible) {
	const char *noms[] = {"base_444.jpg", "prog_444_reprise.jpg"};
	for (const char *nom : noms) {
		Octets jpg = Temoin(nom);
		bool trouvee = false;
		for (usize i = 2; i + 8 < jpg.Size() && !trouvee; ++i) {
			if (jpg[i] == 0xFF && jpg[i + 1] == 0xC4) {
				jpg[i + 5] = 200; // deux cents codes d'un seul bit : il n'en existe que deux
				trouvee = true;
			}
		}
		ASSERT_TRUE(trouvee);
		NkImage image;
		ASSERT_FALSE(Lire(jpg, image, 3));
	}
}
