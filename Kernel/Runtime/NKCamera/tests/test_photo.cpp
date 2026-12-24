// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_photo.cpp — banc « choisir une image » et « appareil photo », sans fenêtre, sans vraie caméra, sans image
// personnelle : tout est fabriqué ici (images) ou simulé (NkSyntheticCameraBackend, fournisseur de choix du banc).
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

	const char *const kDossier = "Build/banc_nkcamera";

	NkString Dossier(const char *nom) {
		const NkString d = NkString(kDossier) + "/" + nom;
		if (NkDirectory::Exists(d.CStr()))
			NkDirectory::Delete(d.CStr(), true);
		NkDirectory::CreateRecursive(d.CStr());
		return d;
	}

	// 0 rouge, 1 vert, 2 bleu, 3 jaune, 4 noir, 5 autre : assez large pour survivre au JPEG et au YUV.
	int32 Teinte(const NkImage &im, int32 x, int32 y) {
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

	/// Les quatre coins, lus à un huitième du bord : haut gauche, haut droite, bas gauche, bas droite.
	int32 Coins(const NkImage &im) {
		if (!im.IsValid())
			return -1;
		const int32 w = im.Width();
		const int32 h = im.Height();
		return Teinte(im, w / 8, h / 8) * 1000 + Teinte(im, w - 1 - w / 8, h / 8) * 100 + Teinte(im, w / 8, h - 1 - h / 8) * 10 +
			   Teinte(im, w - 1 - w / 8, h - 1 - h / 8);
	}

	const int32 kDroit = 123;	// rouge vert / bleu jaune
	const int32 kMiroir = 1032; // vert rouge / jaune bleu

	NkImage Quartiers(int32 w, int32 h) {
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

	NkVector<uint8> EnPNG(const NkImage &im) {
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

	/// JPEG dont l'étiquette EXIF vaut `orientation`, et dont les pixels sont rangés COMME LE DIT la norme :
	/// « la ligne 0 est le côté visuel A, la colonne 0 est le côté visuel B ».
	NkVector<uint8> EnJPEGOriente(const NkImage &droite, int32 orientation) {
		const int32 w = droite.Width();
		const int32 h = droite.Height();
		const bool couche = orientation >= 5;
		NkImage range = NkImage::Alloc(couche ? h : w, couche ? w : h, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		for (int32 l = 0; l < range.Height(); ++l) {
			for (int32 c = 0; c < range.Width(); ++c) {
				int32 x = 0;
				int32 y = 0;
				switch (orientation) {
					case 1: x = c; y = l; break;				 // haut, gauche
					case 2: x = w - 1 - c; y = l; break;		 // haut, droite
					case 3: x = w - 1 - c; y = h - 1 - l; break; // bas, droite
					case 4: x = c; y = h - 1 - l; break;		 // bas, gauche
					case 5: x = l; y = c; break;				 // gauche, haut
					case 6: x = w - 1 - l; y = c; break;		 // droite, haut
					case 7: x = w - 1 - l; y = h - 1 - c; break; // droite, bas
					default: x = l; y = h - 1 - c; break;		 // gauche, bas
				}
				memory::NkCopy(range.RowPtr(l) + usize(c) * 4, droite.RowPtr(y) + usize(x) * 4, 4);
			}
		}
		uint8 *o = nullptr;
		usize n = 0;
		NkVector<uint8> v;
		if (!range.EncodeJPEG(o, n, 95) || !o)
			return v;
		// Une étiquette GPS factice suit l'orientation : elle ne doit pas se retrouver dans l'image réécrite.
		const uint8 app1[] = {0xFF, 0xE1, 0x00, 0x38, 'E', 'x', 'i', 'f', 0, 0, 'I', 'I', 0x2A, 0, 8, 0, 0, 0,
							  2, 0,
							  0x12, 0x01, 3, 0, 1, 0, 0, 0, uint8(orientation), 0, 0, 0,
							  0x0F, 0x01, 2, 0, 10, 0, 0, 0, 38, 0, 0, 0,
							  0, 0, 0, 0,
							  'G', 'P', 'S', '-', 'T', 'E', 'M', 'O', 'I', 'N'};
		v.Resize(n + sizeof(app1));
		memory::NkCopy(v.Data(), o, 2);
		memory::NkCopy(v.Data() + 2, app1, sizeof(app1));
		memory::NkCopy(v.Data() + 2 + sizeof(app1), o + 2, n - 2);
		memory::NkFree(o);
		return v;
	}

	bool Contient(const NkVector<uint8> &v, const char *texte, usize n) {
		for (usize i = 0; i + n <= v.Size(); ++i) {
			usize k = 0;
			while (k < n && v[i + k] == uint8(texte[k]))
				++k;
			if (k == n)
				return true;
		}
		return false;
	}

	int32 Refus(const NkVector<uint8> &v) {
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), {}, r);
		return int32(r.error);
	}

	bool Memes(const NkVector<uint8> &a, const NkVector<uint8> &b) {
		if (a.Size() != b.Size())
			return false;
		for (usize i = 0; i < a.Size(); ++i) {
			if (a[i] != b[i])
				return false;
		}
		return true;
	}

	/// Les `lignes` premières lignes de deux images RGBA8 de même largeur, au pixel.
	bool MemesLignes(const NkImage &a, const NkImage &b, int32 lignes) {
		if (!a.IsValid() || !b.IsValid() || a.Width() != b.Width() || a.Height() < lignes || b.Height() < lignes)
			return false;
		for (int32 y = 0; y < lignes; ++y) {
			for (int32 x = 0; x < a.Width() * 4; ++x) {
				if (a.RowPtr(y)[x] != b.RowPtr(y)[x])
					return false;
			}
		}
		return true;
	}

	/// Le fichier coupé aux num/den de sa longueur : une photo dont la copie s'est arrêtée.
	NkVector<uint8> Couper(const NkVector<uint8> &v, int32 num, int32 den) {
		NkVector<uint8> c;
		c.Resize(v.Size() * usize(num) / usize(den));
		memory::NkCopy(c.Data(), v.Data(), c.Size());
		return c;
	}

	/// Le fichier entier, dont un morceau des données (au-delà de la moitié) a été écrasé : une carte mémoire usée.
	/// Aucun octet 0xFF n'est posé : la structure reste bonne, seul le contenu ment.
	NkVector<uint8> Corrompre(const NkVector<uint8> &v) {
		NkVector<uint8> c = v;
		uint32 h = 12345u;
		for (usize i = v.Size() * 6 / 10; i < v.Size() * 7 / 10; ++i) {
			h = h * 1664525u + 1013904223u;
			c[i] = uint8((h >> 16) % 255u);
		}
		return c;
	}

	/// Le « système » du banc : il répond ce qu'on lui dit, sans ouvrir de fenêtre.
	class FournisseurDuBanc : public NkIPhotoPickProvider {
		public:
			int32 reponse = 0; // 0 rien encore, 1 image, 2 annule, 3 impossible, 4 original recopié (téléphone)
			NkString source;
			int32 ouvertures = 0;

			bool Launch(const NkPhotoPickRequest &request, const NkString &folder) override {
				++ouvertures;
				if (reponse == 1)
					NkPhotoPicker::ImportInto(folder, request, source);
				if (reponse == 2)
					NkPhotoPicker::WriteCancelled(folder, request.slot);
				if (reponse == 4) { // comme Java et ArkTS : l'original est recopié tel quel, le système l'a refusé
					const NkString copie = folder + "/" + request.slot + "@7.brute";
					NkFile::WriteAllBytes(copie.CStr(), NkFile::ReadAllBytes(source.CStr()));
					const NkString texte = NkString("NKPHOTO 1\netat=refusee\nraison=tronquee\nbrute=") + copie + "\n";
					NkFile::WriteAllText(NkPhotoPicker::ResultPath(folder, request.slot).CStr(), texte.CStr());
				}
				if (reponse == 5) { // le système a rendu SON image (8 sur 6, reconnaissable) sans rien trouver à redire
					const NkString base = folder + "/" + request.slot + "@7";
					NkFile::WriteAllBytes((base + ".brute").CStr(), NkFile::ReadAllBytes(source.CStr()));
					NkFile::WriteAllBytes((base + ".png").CStr(), EnPNG(Quartiers(8, 6)));
					const NkString texte =
						NkString("NKPHOTO 1\netat=choisie\nimage=") + base + ".png\nbrute=" + base + ".brute\n";
					NkFile::WriteAllText(NkPhotoPicker::ResultPath(folder, request.slot).CStr(), texte.CStr());
				}
				return reponse != 3;
			}
	};

	void Avancer(NkPhotoCamera &c, int32 tours = 6) {
		for (int32 i = 0; i < tours; ++i)
			c.Update();
	}

} // namespace

TEST_CASE(NKPhotoImport, PNGReluAuPixel) {
	const NkImage im = Quartiers(96, 64);
	NkPhotoImportResult r;
	const NkVector<uint8> png = EnPNG(im);
	ASSERT_TRUE(NkPhotoImportMemory(png.Data(), png.Size(), {}, r));
	ASSERT_EQUAL(96, r.image.Width());
	ASSERT_EQUAL(64, r.image.Height());
	int32 faux = 0;
	for (int32 y = 0; y < 64; ++y) {
		for (int32 x = 0; x < 96 * 4; ++x)
			faux += r.image.RowPtr(y)[x] != im.RowPtr(y)[x] ? 1 : 0;
	}
	ASSERT_EQUAL(0, faux);
}

TEST_CASE(NKPhotoImport, HuitOrientationsEXIF) {
	const NkImage im = Quartiers(160, 96);
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = EnJPEGOriente(im, o);
		NkPhotoImportResult r;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
		ASSERT_EQUAL(160, r.image.Width());
		ASSERT_EQUAL(96, r.image.Height());
		ASSERT_EQUAL(kDroit, Coins(r.image));
	}
	// Une image CARRÉE ne dit pas par ses dimensions si elle a déjà été redressée : le décodeur et l'import ne doivent
	// pas la tourner tous les deux. Et l'image réduite passe par le même chemin.
	const NkImage carre = Quartiers(96, 96);
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = EnJPEGOriente(carre, o);
		NkPhotoImportResult r;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
		ASSERT_EQUAL(kDroit, Coins(r.image));
		NkPhotoImportOptions petite;
		petite.maxSide = 48;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), petite, r));
		ASSERT_EQUAL(48, r.image.Width());
		ASSERT_EQUAL(kDroit, Coins(r.image));
	}
}

TEST_CASE(NKPhotoImport, RefusNommes) {
	const NkVector<uint8> png = EnPNG(Quartiers(200, 120));
	const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(200, 120), 1);
	NkVector<uint8> coupePng;
	coupePng.Resize(png.Size() / 2);
	memory::NkCopy(coupePng.Data(), png.Data(), coupePng.Size());
	NkVector<uint8> coupeJpg;
	coupeJpg.Resize(jpg.Size() * 2 / 3);
	memory::NkCopy(coupeJpg.Data(), jpg.Data(), coupeJpg.Size());
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TRUNCATED), Refus(coupePng));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TRUNCATED), Refus(coupeJpg));

	// Un faux PNG : du texte sous une extension d'image, et une signature PNG suivie de n'importe quoi.
	NkVector<uint8> texte;
	for (int32 i = 0; i < 400; ++i)
		texte.PushBack(uint8('a' + i % 26));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE), Refus(texte));
	for (usize i = 0; i < 8; ++i)
		texte[i] = png[i];
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TRUNCATED), Refus(texte));

	// La bombe : 60 000 x 60 000 annoncés dans un fichier de quelques octets.
	NkVector<uint8> bombe = png;
	bombe[16] = 0; bombe[17] = 0; bombe[18] = 0xEA; bombe[19] = 0x60;
	bombe[20] = 0; bombe[21] = 0; bombe[22] = 0xEA; bombe[23] = 0x60;
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE), Refus(bombe));

	NkVector<uint8> heic;
	const char entete[] = "\0\0\0\x18" "ftypheic\0\0\0\0mif1heic";
	for (usize i = 0; i + 1 < sizeof(entete); ++i)
		heic.PushBack(uint8(entete[i]));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_UNSUPPORTED), Refus(heic));

	// Chemins : absent, dossier, vide.
	const NkString d = Dossier("refus");
	NkPhotoImportResult r;
	ASSERT_FALSE(NkPhotoImportFile(d + "/absent.png", {}, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_UNREADABLE), int32(r.error));
	ASSERT_FALSE(NkPhotoImportFile(d, {}, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_UNREADABLE), int32(r.error));
}

TEST_CASE(NKPhotoImport, ChaqueOctetAbimeSansPlanter) {
	// Le verdict importe peu : aucun de ces fichiers ne doit faire tomber le programme.
	const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(64, 40), 6);
	const NkVector<uint8> png = EnPNG(Quartiers(64, 40));
	const NkString d = Dossier("abimees");
	int32 lus = 0;
	for (int32 graine = 1; graine <= 300; ++graine) {
		NkVector<uint8> v = (graine & 1) ? jpg : png;
		uint32 h = uint32(graine) * 2654435761u;
		for (int32 k = 0; k < 4; ++k) {
			h = h * 1664525u + 1013904223u;
			v[(h >> 8) % v.Size()] = uint8(h >> 3);
		}
		// Écrite AVANT d'être lue : si le décodeur tombe, l'image coupable reste sur le disque.
		NkFile::WriteAllBytes((d + "/derniere.img").CStr(), v);
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), {}, r);
		++lus;
	}
	ASSERT_EQUAL(300, lus);
}

TEST_CASE(NKPhotoImport, ReduiteEtSansMetadonnees) {
	const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(1600, 900), 6);
	ASSERT_TRUE(Contient(jpg, "GPS-TEMOIN", 10)); // le témoin est bien dans la source
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, r));
	ASSERT_EQUAL(1024, r.image.Width());
	ASSERT_EQUAL(576, r.image.Height());
	ASSERT_EQUAL(kDroit, Coins(r.image));
	const NkString d = Dossier("sauve");
	const NkString chemin = d + "/photo.jpg";
	NkPhotoSaveOptions s;
	s.jpeg = true;
	ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, chemin, s)));
	const NkVector<uint8> ecrit = NkFile::ReadAllBytes(chemin.CStr());
	ASSERT_TRUE(ecrit.Size() > 1000);
	ASSERT_FALSE(Contient(ecrit, "GPS-TEMOIN", 10));
	ASSERT_FALSE(Contient(ecrit, "Exif", 4));
	// Le poids maximal est tenu, et l'image reste lisible.
	s.maxBytes = ecrit.Size() / 2;
	ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, chemin, s)));
	ASSERT_TRUE(uint64(NkFile::GetFileSize(chemin.CStr())) <= s.maxBytes);
	ASSERT_TRUE(NkPhotoImportFile(chemin, {}, r));
	ASSERT_EQUAL(kDroit, Coins(r.image));
}

// ── Les options : chaque correction est un choix, essayé allumé ET éteint (décision de Rodolf, 15/12/2026) ──────────

TEST_CASE(NKPhotoOptions, RedresserLaPhoto) {
	for (int32 o = 1; o <= 8; ++o) {
		const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(300, 200), o);
		NkPhotoImportResult droite;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), {}, droite));
		ASSERT_EQUAL(kDroit, Coins(droite.image));
		ASSERT_EQUAL(o, droite.orientation);

		NkPhotoImportOptions telle;
		telle.applyOrientation = false;
		NkPhotoImportResult rangee;
		ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), telle, rangee));
		ASSERT_EQUAL(o, rangee.orientation); // l'appelant sait qu'elle est couchée
		ASSERT_EQUAL(o >= 5 ? 200 : 300, rangee.image.Width());
		// Éteinte : au pixel, le même fichier dont l'étiquette dirait « droite ».
		NkVector<uint8> sans = jpg;
		sans[30] = 1;
		NkPhotoImportResult reference;
		ASSERT_TRUE(NkPhotoImportMemory(sans.Data(), sans.Size(), {}, reference));
		ASSERT_TRUE(MemesLignes(rangee.image, reference.image, reference.image.Height()));
		if (o > 1)
			ASSERT_FALSE(Coins(rangee.image) == kDroit);
	}
}

TEST_CASE(NKPhotoOptions, TailleMaximale) {
	const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(1600, 900), 1);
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
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE), int32(r.error));
}

TEST_CASE(NKPhotoOptions, PhotoAbimee) {
	const NkVector<uint8> saine = EnJPEGOriente(Quartiers(400, 320), 1);
	NkPhotoImportOptions refuser;
	NkPhotoImportOptions garder;
	garder.damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP;
	NkPhotoImportResult entiere;
	ASSERT_TRUE(NkPhotoImportMemory(saine.Data(), saine.Size(), refuser, entiere));
	ASSERT_FALSE(entiere.damaged);
	ASSERT_EQUAL(320, int32(entiere.rowsRead));
	ASSERT_EQUAL(320, int32(entiere.rowsTotal));

	const NkVector<uint8> abimees[2] = {Couper(saine, 2, 3), Corrompre(saine)};
	const NkPhotoError attendue[2] = {NkPhotoError::NK_PHOTO_ERROR_TRUNCATED, NkPhotoError::NK_PHOTO_ERROR_CORRUPT};
	for (int32 i = 0; i < 2; ++i) {
		const NkVector<uint8> avant = abimees[i];
		NkPhotoImportResult non;
		ASSERT_FALSE(NkPhotoImportMemory(abimees[i].Data(), abimees[i].Size(), refuser, non));
		ASSERT_EQUAL(int32(attendue[i]), int32(non.error));
		ASSERT_FALSE(non.image.IsValid());
		ASSERT_TRUE(non.damaged); // l'information vient aussi avec le refus
		ASSERT_EQUAL(320, int32(non.rowsTotal));

		NkPhotoImportResult oui;
		ASSERT_TRUE(NkPhotoImportMemory(abimees[i].Data(), abimees[i].Size(), garder, oui));
		ASSERT_TRUE(oui.damaged);
		ASSERT_EQUAL(int32(non.rowsRead), int32(oui.rowsRead));
		ASSERT_TRUE(oui.rowsRead >= 64 && oui.rowsRead < 320);
		ASSERT_EQUAL(400, oui.image.Width());
		ASSERT_EQUAL(320, oui.image.Height());
		// Les lignes dites lues sont celles de la photo entière, au pixel (les deux dernières mêlent leur couleur au vide
		// d'en dessous). Corrompue, la lecture ne perd le fil qu'un peu APRÈS l'endroit touché : seules les lignes
		// d'avant sont sûres. Tout en bas, rien n'a été inventé.
		ASSERT_TRUE(MemesLignes(oui.image, entiere.image, i == 0 ? int32(oui.rowsRead) - 2 : int32(oui.rowsRead) / 2));
		ASSERT_EQUAL(4, Teinte(oui.image, 200, 319));
		ASSERT_TRUE(Memes(avant, abimees[i])); // le fichier du joueur n'est pas touché
	}

	// Garder une photo SAINE ne change rien, et un PNG coupé reste refusé : son décodeur ne dit pas ce qu'il a lu.
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(saine.Data(), saine.Size(), garder, r));
	ASSERT_FALSE(r.damaged);
	ASSERT_TRUE(MemesLignes(r.image, entiere.image, 320));
	const NkVector<uint8> png = Couper(EnPNG(Quartiers(200, 120)), 1, 2);
	ASSERT_FALSE(NkPhotoImportMemory(png.Data(), png.Size(), garder, r));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TRUNCATED), int32(r.error));
	ASSERT_TRUE(r.damaged);
	// Coupé avant la première rangée : il n'y a rien à garder.
	const NkVector<uint8> rien = Couper(saine, 1, 12);
	ASSERT_FALSE(NkPhotoImportMemory(rien.Data(), rien.Size(), garder, r));
}

TEST_CASE(NKPhotoOptions, GarderNeDesarmePasLaSecurite) {
	// Toutes les corrections éteintes : les refus de sécurité restent.
	NkPhotoImportOptions tout;
	tout.applyOrientation = false;
	tout.damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP;
	tout.stripMetadata = false;
	tout.keepOriginal = true;
	tout.maxSide = 0;
	const NkVector<uint8> saine = EnJPEGOriente(Quartiers(64, 40), 6);
	usize cadre = 2;
	while (cadre + 4 < saine.Size() && saine[cadre + 1] != 0xC0)
		cadre += 2 + (usize(saine[cadre + 2]) << 8 | saine[cadre + 3]);
	ASSERT_EQUAL(0xC0, int32(saine[cadre + 1]));
	// Une bombe de 60 000 x 60 000 cachée derrière un faux petit cadre, avec des octets perdus entre les deux.
	for (int32 perdus = 0; perdus < 2; ++perdus) {
		NkVector<uint8> bombe;
		for (usize i = 0; i < cadre; ++i)
			bombe.PushBack(saine[i]);
		const uint8 faux[] = {0xFF, 0xC1, 0, 11, 8, 0, 16, 0, 16, 1, 1, 0x11, 0};
		for (const uint8 b : faux)
			bombe.PushBack(b);
		for (int32 k = 0; k < perdus * 3; ++k)
			bombe.PushBack(0x20);
		const usize grand = bombe.Size();
		for (usize i = cadre; i < saine.Size(); ++i)
			bombe.PushBack(saine[i]);
		bombe[grand + 5] = bombe[grand + 7] = 0xEA;
		bombe[grand + 6] = bombe[grand + 8] = 0x60;
		NkPhotoImportResult r;
		ASSERT_FALSE(NkPhotoImportMemory(bombe.Data(), bombe.Size(), tout, r));
		ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE), int32(r.error));
	}
	int32 lus = 0;
	for (int32 graine = 1; graine <= 600; ++graine) {
		NkVector<uint8> v = saine;
		uint32 h = uint32(graine) * 2654435761u;
		for (int32 k = 0; k < 5; ++k) {
			h = h * 1664525u + 1013904223u;
			v[(h >> 8) % (graine & 1 ? v.Size() : usize(700))] = uint8(h >> 3);
		}
		if (graine % 3 == 0)
			v = Couper(v, int32(h % 97) + 2, 100);
		NkPhotoImportResult r;
		NkPhotoImportMemory(v.Data(), v.Size(), tout, r);
		ASSERT_TRUE(r.rowsRead <= r.rowsTotal);
		++lus;
	}
	ASSERT_EQUAL(600, lus);
}

TEST_CASE(NKPhotoOptions, MetadonneesEtOriginal) {
	const NkVector<uint8> jpg = EnJPEGOriente(Quartiers(300, 200), 6);
	const NkString d = Dossier("metadonnees");
	NkPhotoImportOptions o;
	NkPhotoImportResult r;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_TRUE(r.exif.Empty()); // par défaut : effacées, et pas de copie
	ASSERT_TRUE(r.original.Empty());

	o.stripMetadata = false;
	o.keepOriginal = true;
	ASSERT_TRUE(NkPhotoImportMemory(jpg.Data(), jpg.Size(), o, r));
	ASSERT_TRUE(Contient(r.exif, "GPS-TEMOIN", 10));
	ASSERT_TRUE(Memes(jpg, r.original));
	for (int32 format = 0; format < 2; ++format) {
		NkPhotoSaveOptions s;
		s.jpeg = format == 0;
		s.exif = r.exif;
		const NkString chemin = d + (s.jpeg ? "/garde.jpg" : "/garde.png");
		ASSERT_EQUAL(0, int32(NkPhotoSave(r.image, chemin, s)));
		const NkVector<uint8> ecrit = NkFile::ReadAllBytes(chemin.CStr());
		ASSERT_TRUE(Contient(ecrit, "GPS-TEMOIN", 10));
		ASSERT_TRUE(Contient(ecrit, s.jpeg ? "Exif" : "eXIf", 4));
		// L'étiquette d'orientation est remise à « droite » : relue, la photo ne tourne pas une seconde fois.
		NkPhotoImportResult relue;
		ASSERT_TRUE(NkPhotoImportMemory(ecrit.Data(), ecrit.Size(), {}, relue));
		ASSERT_FALSE(relue.damaged);
		ASSERT_EQUAL(1, relue.orientation);
		ASSERT_EQUAL(300, relue.image.Width());
		ASSERT_EQUAL(kDroit, Coins(relue.image));
	}

	// L'original est rendu même quand l'image est refusée.
	const NkVector<uint8> coupee = Couper(jpg, 1, 2);
	ASSERT_FALSE(NkPhotoImportMemory(coupee.Data(), coupee.Size(), o, r));
	ASSERT_TRUE(Memes(coupee, r.original));
}

TEST_CASE(NKPhotoOptions, LaDemandeVaJusquAuSelecteur) {
	const NkString d = Dossier("demande");
	const NkString source = Dossier("dehors3") + "/photo.jpg";
	const NkVector<uint8> coupee = Couper(EnJPEGOriente(Quartiers(400, 320), 3), 2, 3);
	NkFile::WriteAllBytes(source.CStr(), coupee);
	NkPhotoPickRequest q;
	q.slot = "profil";
	// voie 0 : l'ordinateur importe ; voie 1 : le pont du téléphone n'a fait que recopier l'original.
	for (int32 voie = 0; voie < 2; ++voie) {
		FournisseurDuBanc f;
		f.reponse = voie == 0 ? 1 : 4;
		f.source = source;
		NkPhotoPicker p(&f);
		p.SetFolder(d);

		q.damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE;
		q.keepOriginal = false;
		q.applyOrientation = true;
		ASSERT_TRUE(p.Open(q));
		p.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_REFUSED), int32(p.GetState()));
		ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_TRUNCATED), int32(p.GetError()));
		ASSERT_TRUE(p.GetRefusedInfo().damaged); // de quoi dire « 200 lignes sur 320 » au joueur
		ASSERT_TRUE(p.GetRefusedInfo().rowsRead > 0 && p.GetRefusedInfo().rowsRead < 320);
		ASSERT_EQUAL(320, int32(p.GetRefusedInfo().rowsTotal));
		p.Reset();

		q.damaged = NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP;
		q.keepOriginal = true;
		q.applyOrientation = false;
		ASSERT_TRUE(p.Open(q));
		// Voie du téléphone : l'application meurt ici ; la neuve ne connaît pas la demande, elle la relit sur le disque.
		NkPhotoPicker neuf;
		neuf.SetFolder(d);
		if (voie == 1)
			ASSERT_TRUE(neuf.Recover("profil"));
		else
			p.Update();
		NkPhotoPickResult r;
		ASSERT_TRUE((voie == 1 ? neuf : p).TakeResult(r));
		ASSERT_EQUAL(1, int32(r.files.Size()));
		ASSERT_EQUAL(1, int32(r.originals.Size()));
		if (r.files.Empty() || r.originals.Empty())
			return; // déjà rouge : la suite lirait une liste vide
		ASSERT_TRUE(r.damaged);
		ASSERT_EQUAL(320, int32(r.rowsTotal));
		ASSERT_TRUE(Memes(coupee, NkFile::ReadAllBytes(r.originals[0].CStr())));
		NkPhotoImportResult relue;
		ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, relue));
		ASSERT_EQUAL(4, Teinte(relue.image, 200, 319)); // ni redressée, ni remplie
		ASSERT_TRUE(Memes(coupee, NkFile::ReadAllBytes(source.CStr()))); // l'image du joueur est intacte
	}
}

/// Android lit une photo aux données écrasées sans rien en dire : le jeu doit l'apprendre quand même, et l'image du
/// système reste quand elle est bonne.
TEST_CASE(NKPhotoOptions, LeSystemeNeDitPasTout) {
	const NkString d = Dossier("systeme");
	const NkString source = Dossier("dehors4") + "/photo";
	const NkVector<uint8> saine = EnJPEGOriente(Quartiers(400, 320), 6);
	NkVector<uint8> geante = saine; // seules les dimensions annoncées changent : 20000 sur 20000
	for (usize i = 0; i + 8 < geante.Size(); ++i) {
		if (geante[i] == 0xFF && geante[i + 1] == 0xC0) {
			geante[i + 5] = geante[i + 7] = 0x4E;
			geante[i + 6] = geante[i + 8] = 0x20;
			break;
		}
	}
	// Ce que fait chaque cas : la source, la demande, la largeur attendue (0 : refusée ; 8 : l'image du système).
	struct Cas {
			NkVector<uint8> octets;
			bool garder;
			bool origine;
			bool tait; // vrai : le système rend son image ; faux : il refuse
			int32 largeur;
			bool abimee;
	};
	const Cas cas[8] = {
		{saine, false, false, true, 8, false},					   // bonne : la sienne reste
		{Corrompre(saine), false, false, true, 0, true},		   // abîmée en silence : refusée, et dite
		{Corrompre(saine), true, false, true, 200, true},		   // gardée : la nôtre, et dite
		{EnPNG(Quartiers(40, 30)), false, false, true, 8, false},  // pas un JPEG : la sienne reste
		{geante, false, false, true, 8, false},					   // au-delà de notre limite : la sienne reste
		{geante, true, true, true, 8, false},					   // de même avec des options, original compris
		{saine, false, false, false, 200, false},				   // il la refuse, nous savons la lire
		{EnPNG(Quartiers(40, 30)), false, true, true, 40, false}}; // demande à nous : la nôtre, original compris
	for (int32 i = 0; i < 8; ++i) {
		const Cas &c = cas[i];
		NkFile::WriteAllBytes(source.CStr(), c.octets);
		FournisseurDuBanc f;
		f.reponse = c.tait ? 5 : 4;
		f.source = source;
		NkPhotoPicker p(&f);
		p.SetFolder(d);
		NkPhotoPickRequest q;
		q.slot = "profil";
		q.maxSide = 200;
		q.damaged = c.garder ? NkPhotoDamaged::NK_PHOTO_DAMAGED_KEEP : NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE;
		q.keepOriginal = c.origine;
		ASSERT_TRUE(p.Open(q));
		ASSERT_TRUE(NkFile::Exists(NkPhotoPicker::RequestPath(d, "profil").CStr()));
		p.Update();
		if (c.largeur == 0) {
			ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_REFUSED), int32(p.GetState()));
			ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_CORRUPT), int32(p.GetError()));
			ASSERT_TRUE(p.GetRefusedInfo().damaged);
			ASSERT_TRUE(p.GetRefusedInfo().rowsTotal > 0);
			p.Reset();
		}
		else {
			NkPhotoPickResult r;
			ASSERT_TRUE(p.TakeResult(r));
			ASSERT_EQUAL(1, int32(r.files.Size()));
			ASSERT_EQUAL(c.origine ? 1 : 0, int32(r.originals.Size()));
			if (r.files.Empty())
				return; // déjà rouge
			NkPhotoImportResult relue;
			ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, relue));
			ASSERT_EQUAL(c.largeur, relue.image.Width());
			ASSERT_EQUAL(c.abimee, r.damaged);
			if (!r.originals.Empty())
				ASSERT_TRUE(Memes(c.octets, NkFile::ReadAllBytes(r.originals[0].CStr())));
		}
		// L'original recopié ne traîne pas, sauf quand c'est lui qui est rendu.
		ASSERT_EQUAL(c.origine && c.largeur == 8, NkFile::Exists((d + "/profil@7.brute").CStr()));
		NkFile::Delete((d + "/profil@7.brute").CStr());
	}
}

TEST_CASE(NKPhotoImport, Recadrage) {
	const NkImage im = Quartiers(300, 200);
	const NkPhotoCropRect carre = NkPhotoCoverRect(300, 200, 1.f);
	ASSERT_NEAR(50.f, carre.x, 0.01f);
	ASSERT_NEAR(200.f, carre.width, 0.01f);
	const NkImage rond = NkPhotoCrop(im, carre, 128, 128, true);
	ASSERT_EQUAL(128, rond.Width());
	ASSERT_EQUAL(0, int32(rond.RowPtr(0)[3]));
	ASSERT_EQUAL(255, int32(rond.RowPtr(64)[64 * 4 + 3]));
	// Un doigt qui sort de l'image : borné, jamais refusé.
	NkPhotoCropRect loin;
	loin.x = -500.f;
	loin.y = 5000.f;
	loin.width = 50.f;
	loin.height = 50.f;
	ASSERT_TRUE(NkPhotoCrop(im, loin, 32, 32).IsValid());
}

TEST_CASE(NKPhotoPicker, ChoisirAnnulerRefuser) {
	const NkString d = Dossier("choix");
	const NkString source = Dossier("dehors") + "/vacances.jpg";
	NkFile::WriteAllBytes(source.CStr(), EnJPEGOriente(Quartiers(1600, 900), 8));
	FournisseurDuBanc banc;
	NkPhotoPicker p(&banc);
	p.SetFolder(d);
	NkPhotoPickRequest q;
	q.slot = "profil";

	banc.reponse = 1;
	banc.source = source;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_CHOSEN), int32(p.GetState()));
	NkPhotoPickResult r;
	ASSERT_TRUE(p.TakeResult(r));
	ASSERT_EQUAL(1, int32(r.files.Size()));
	NkPhotoImportResult im;
	ASSERT_TRUE(NkPhotoImportFile(r.files[0], {}, im));
	ASSERT_EQUAL(1024, im.image.Width());
	ASSERT_EQUAL(kDroit, Coins(im.image));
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

	banc.reponse = 2;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_CANCELLED), int32(p.GetState()));
	p.Reset();

	NkFile::WriteAllText(source.CStr(), "ceci n'est pas une image, malgre son nom");
	banc.reponse = 1;
	ASSERT_TRUE(p.Open(q));
	p.Update();
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_REFUSED), int32(p.GetState()));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE), int32(p.GetError()));
	p.Reset();

	banc.reponse = 3;
	ASSERT_FALSE(p.Open(q));
	ASSERT_EQUAL(int32(NkPhotoError::NK_PHOTO_ERROR_NO_PICKER), int32(p.GetError()));
	p.Reset();
	q.slot = "../evasion";
	ASSERT_FALSE(p.Open(q));
}

TEST_CASE(NKPhotoPicker, ApplicationTueePendantLeChoix) {
	const NkString d = Dossier("tuee");
	const NkString source = Dossier("dehors2") + "/a.png";
	NkFile::WriteAllBytes(source.CStr(), EnPNG(Quartiers(300, 200)));
	NkPhotoPickRequest q;
	q.slot = "profil";
	{
		FournisseurDuBanc muet; // ouvre, puis l'application meurt avant la réponse
		NkPhotoPicker mort(&muet);
		mort.SetFolder(d);
		ASSERT_TRUE(mort.Open(q));
	}
	NkPhotoPickResult r;
	{
		// Vu sur l'émulateur : la réponse arrive APRÈS le démarrage du jeu. Recover ne la voit pas, Update la guette.
		NkPhotoPicker tard;
		tard.SetFolder(d);
		ASSERT_FALSE(tard.Recover("profil"));
		tard.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_IDLE), int32(tard.GetState()));
		NkPhotoPicker::ImportInto(d, q, source);
		const float64 fin = NkChrono::Now().seconds + 3.0;
		while (tard.GetState() == NkPhotoPickState::NK_PHOTO_PICK_IDLE && NkChrono::Now().seconds < fin)
			tard.Update();
		ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_CHOSEN), int32(tard.GetState()));
		ASSERT_TRUE(tard.TakeResult(r));
	}
	NkPhotoPicker neuf;
	neuf.SetFolder(d);
	NkPhotoPicker::ImportInto(d, q, source); // ce que fait l'activité neuve
	ASSERT_TRUE(neuf.Recover("profil"));
	ASSERT_TRUE(neuf.TakeResult(r));
	ASSERT_TRUE(NkFile::Exists(r.files[0].CStr()));

	// Un résultat qui désigne un fichier hors du dossier privé est refusé.
	NkVector<NkString> dehors;
	dehors.PushBack(source);
	NkPhotoPicker::WriteChosen(d, "profil", dehors);
	ASSERT_TRUE(neuf.Recover("profil"));
	ASSERT_EQUAL(int32(NkPhotoPickState::NK_PHOTO_PICK_REFUSED), int32(neuf.GetState()));
}

TEST_CASE(NKPhotoCamera, DroiteDansToutesLesTenues) {
	const NkCameraFacing cotes[2] = {NkCameraFacing::NK_CAMERA_FACING_BACK, NkCameraFacing::NK_CAMERA_FACING_FRONT};
	const NkPixelFormat formats[3] = {NkPixelFormat::NK_PIXEL_YUV420, NkPixelFormat::NK_PIXEL_NV12, NkPixelFormat::NK_PIXEL_RGBA8};
	for (int32 f = 0; f < 3; ++f) {
		for (int32 c = 0; c < 2; ++c) {
			for (int32 rotation = 0; rotation < 360; rotation += 90) {
				NkSyntheticCameraBackend cam;
				cam.settings.format = formats[f];
				cam.settings.displayRotation = rotation;
				NkPhotoCamera photo(&cam);
				NkPhotoCameraConfig config;
				config.facing = cotes[c];
				config.width = 640;
				config.height = 480;
				ASSERT_TRUE(photo.Open(config));
				Avancer(photo);
				ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE), int32(photo.GetState()));
				NkImage prise;
				ASSERT_TRUE(photo.TakePhoto(prise));
				ASSERT_EQUAL(kDroit, Coins(prise));
				ASSERT_EQUAL(c == 1 ? kMiroir : kDroit, Coins(photo.GetPreview()));
				// Téléphone debout : image debout.
				const bool debout = rotation == 0 || rotation == 180;
				ASSERT_EQUAL(debout ? 480 : 640, prise.Width());
				// Le disque reste rond : même largeur et même hauteur au pixel près.
				int32 large = 0;
				int32 haut = 0;
				for (int32 x = 0; x < prise.Width(); ++x)
					large += Teinte(prise, x, prise.Height() / 2) == 4 ? 1 : 0;
				for (int32 y = 0; y < prise.Height(); ++y)
					haut += Teinte(prise, prise.Width() / 2, y) == 4 ? 1 : 0;
				ASSERT_TRUE(large > 100);
				ASSERT_NEAR(float32(large), float32(haut), 3.f);
			}
		}
	}
}

TEST_CASE(NKPhotoCamera, PermissionsEtRefus) {
	struct Cas {
			NkCameraPermission reponse;
			NkPhotoCameraError attendu;
	};
	const Cas cas[3] = {
		{NkCameraPermission::NK_CAMERA_PERMISSION_GRANTED, NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE},
		{NkCameraPermission::NK_CAMERA_PERMISSION_DENIED, NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED},
		{NkCameraPermission::NK_CAMERA_PERMISSION_DENIED_FOREVER, NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DENIED_FOREVER},
	};
	for (const Cas &k : cas) {
		NkSyntheticCameraBackend cam;
		cam.settings.permission = NkCameraPermission::NK_CAMERA_PERMISSION_NOT_ASKED;
		cam.settings.answer = k.reponse;
		NkPhotoCamera photo(&cam);
		ASSERT_EQUAL(0, int32(cam.askCount)); // rien n'est demandé avant de s'en servir
		ASSERT_TRUE(photo.Open());
		ASSERT_EQUAL(1, int32(cam.askCount));
		ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING), int32(photo.GetState()));
		ASSERT_EQUAL(0, int32(cam.openCount));
		photo.OnPause(); // la question du système met le jeu en pause : elle ne s'annule pas pour autant
		photo.OnResume();
		Avancer(photo, 10);
		ASSERT_EQUAL(int32(k.attendu), int32(photo.GetError()));
		ASSERT_EQUAL(k.attendu == NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NONE ? 1 : 0, int32(cam.openCount));
	}
	const NkCameraErrorCode codes[2] = {NkCameraErrorCode::NK_CAMERA_ERROR_BUSY, NkCameraErrorCode::NK_CAMERA_ERROR_DISABLED};
	const NkPhotoCameraError messages[2] = {NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_BUSY,
											NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_DISABLED};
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
		ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_CAMERA), int32(photo.GetError()));
	}
	{
		NkSyntheticCameraBackend cam;
		cam.settings.silent = true;
		NkPhotoCamera photo(&cam);
		NkPhotoCameraConfig config;
		config.firstImageTimeout = -1.f;
		ASSERT_TRUE(photo.Open(config));
		Avancer(photo);
		ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_NO_IMAGE), int32(photo.GetError()));
		ASSERT_FALSE(cam.IsOpen());
	}
}

TEST_CASE(NKPhotoCamera, ArrierePlanChangementEtInterruption) {
	NkSyntheticCameraBackend cam;
	NkPhotoCamera photo(&cam);
	ASSERT_TRUE(photo.Open());
	Avancer(photo);
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CAMERA_FACING_FRONT), int32(photo.GetFacing()));
	ASSERT_TRUE(photo.Switch());
	Avancer(photo);
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CAMERA_FACING_BACK), int32(photo.GetFacing()));
	ASSERT_EQUAL(kDroit, Coins(photo.GetPreview()));

	photo.OnPause();
	ASSERT_FALSE(cam.IsOpen()); // réellement fermée, pas seulement oubliée
	const uint32 ouvertures = cam.openCount;
	Avancer(photo, 20);
	ASSERT_EQUAL(int32(ouvertures), int32(cam.openCount));
	photo.OnResume();
	Avancer(photo);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE), int32(photo.GetState()));
	ASSERT_EQUAL(int32(NkCameraFacing::NK_CAMERA_FACING_BACK), int32(photo.GetFacing())); // la même caméra

	cam.Interrupt();
	photo.Update();
	ASSERT_EQUAL(int32(NkPhotoCameraError::NK_PHOTO_CAMERA_ERROR_INTERRUPTED), int32(photo.GetError()));

	NkSyntheticCameraBackend seule;
	seule.settings.hasBack = false;
	NkPhotoCamera une(&seule);
	ASSERT_TRUE(une.Open());
	ASSERT_FALSE(une.CanSwitch());
	ASSERT_FALSE(une.Switch());
}

TEST_CASE(NKPhotoCamera, ArrierePlanOublieParLeJeu) {
	NkPhotoCamera jamaisOuverte;
	jamaisOuverte.Update(); // aucun dorsal encore : ne doit rien faire, ni tomber

	NkSyntheticCameraBackend cam;
	NkPhotoCamera photo(&cam);
	ASSERT_TRUE(photo.Open());
	Avancer(photo);
	cam.settings.background = true; // le système nous met derrière, et le jeu n'appelle PAS OnPause
	photo.Update();
	ASSERT_FALSE(cam.IsOpen());
	Avancer(photo, 10);
	ASSERT_FALSE(cam.IsOpen());
	cam.settings.background = false;
	Avancer(photo);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE), int32(photo.GetState()));

	// Le jeu a demandé SA pause : le retour devant ne la lève pas à sa place.
	cam.settings.background = true;
	photo.Update();
	photo.OnPause();
	cam.settings.background = false;
	Avancer(photo, 10);
	ASSERT_FALSE(cam.IsOpen());
	photo.OnResume();
	ASSERT_TRUE(cam.IsOpen());

	// La boîte de permission met l'application derrière : on attend le retour, sans ouvrir ni renoncer.
	NkSyntheticCameraBackend neuve;
	neuve.settings.permission = NkCameraPermission::NK_CAMERA_PERMISSION_NOT_ASKED;
	NkPhotoCamera demande(&neuve);
	ASSERT_TRUE(demande.Open());
	neuve.settings.background = true;
	Avancer(demande, 10);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_ASKING), int32(demande.GetState()));
	neuve.settings.background = false;
	Avancer(demande, 10);
	ASSERT_EQUAL(int32(NkPhotoCameraState::NK_PHOTO_CAMERA_LIVE), int32(demande.GetState()));
	ASSERT_EQUAL(1, int32(neuve.openCount));
}

TEST_CASE(NKPhotoCamera, CinquanteOuvertures) {
	NkSyntheticCameraBackend cam;
	{
		NkPhotoCamera photo(&cam);
		NkPhotoCameraConfig config;
		config.width = 640;
		config.height = 480;
		for (int32 i = 0; i < 50; ++i) {
			ASSERT_TRUE(photo.Open(config));
			Avancer(photo, 2);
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

TEST_CASE(NKPhotoCamera, ChoixDuMode) {
	NkSyntheticCameraBackend cam;
	const NkVector<NkCameraDevice> liste = cam.EnumerateDevices();
	const NkVector<NkCameraDevice::Mode> &m = liste[0].modes;
	ASSERT_EQUAL(2, NkCameraChooseMode(m, 1280, 720));
	ASSERT_EQUAL(3, NkCameraChooseMode(m, 800, 600)); // jamais le premier de la liste (12 millions de pixels)
	ASSERT_EQUAL(1, NkCameraChooseMode(m, 1600, 900));
	ASSERT_EQUAL(-1, NkCameraChooseMode({}, 640, 480));
}
