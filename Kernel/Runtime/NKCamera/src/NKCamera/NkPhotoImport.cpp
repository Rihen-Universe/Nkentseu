// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkPhotoImport.cpp : examiner, décoder, redresser, réduire et réécrire une image venue du dehors.

#include "NKCamera/NkPhotoImport.h"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Codecs/JPEG/NkJPEGCodec.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"

namespace nkentseu {

	namespace {

		struct NkJetonErreur {
				NkPhotoError error;
				const char *token;
		};

		// Le vocabulaire partagé avec NkNativeActivity.java et NkHarmonyBridge.ts. Un nom changé ici se change là-bas.
		const NkJetonErreur kJetons[] = {
			{NkPhotoError::NK_PHOTO_ERROR_NONE, "aucune"},
			{NkPhotoError::NK_PHOTO_ERROR_UNREADABLE, "illisible"},
			{NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE, "pas_une_image"},
			{NkPhotoError::NK_PHOTO_ERROR_UNSUPPORTED, "format_non_gere"},
			{NkPhotoError::NK_PHOTO_ERROR_TRUNCATED, "tronquee"},
			{NkPhotoError::NK_PHOTO_ERROR_CORRUPT, "abimee"},
			{NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE, "trop_grande"},
			{NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED, "ecriture"},
			{NkPhotoError::NK_PHOTO_ERROR_NO_PICKER, "sans_selecteur"},
			{NkPhotoError::NK_PHOTO_ERROR_BUSY, "occupe"},
		};

		uint32 LireBE32(const uint8 *p) noexcept {
			return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) | (uint32(p[2]) << 8) | uint32(p[3]);
		}

		uint32 LireBE16(const uint8 *p) noexcept {
			return (uint32(p[0]) << 8) | uint32(p[1]);
		}

		uint32 LireLE32(const uint8 *p) noexcept {
			return (uint32(p[3]) << 24) | (uint32(p[2]) << 16) | (uint32(p[1]) << 8) | uint32(p[0]);
		}

		uint32 LireLE16(const uint8 *p) noexcept {
			return (uint32(p[1]) << 8) | uint32(p[0]);
		}

		uint32 LireLE24(const uint8 *p) noexcept {
			return (uint32(p[2]) << 16) | (uint32(p[1]) << 8) | uint32(p[0]);
		}

		bool Egal(const uint8 *p, const char *texte, usize n) noexcept {
			for (usize i = 0; i < n; ++i) {
				if (p[i] != uint8(texte[i]))
					return false;
			}
			return true;
		}

		void SonderPNG(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			usize pos = 8;
			while (pos + 12 <= n) {
				const uint64 longueur = LireBE32(d + pos);
				const uint8 *type = d + pos + 4;
				if (Egal(type, "IHDR", 4) && longueur >= 8 && pos + 16 <= n) {
					r.width = LireBE32(d + pos + 8);
					r.height = LireBE32(d + pos + 12);
				}
				if (uint64(pos) + 12 + longueur > uint64(n))
					return;
				if (Egal(type, "IEND", 4)) {
					r.complete = true;
					return;
				}
				pos += usize(12 + longueur);
			}
		}

		// Étiquette « Orientation » (0x0112) d'un bloc Exif. `d` et `n` : le contenu du segment APP1. 1 si absente.
		int32 OrientationExif(const uint8 *d, usize n) noexcept {
			if (n < 14 || !Egal(d, "Exif\0\0", 6))
				return 1;
			const uint8 *t = d + 6;
			const usize nt = n - 6;
			const bool petit = Egal(t, "II", 2);
			if (!petit && !Egal(t, "MM", 2))
				return 1;
			const usize ifd = petit ? LireLE32(t + 4) : LireBE32(t + 4);
			if (ifd > nt || nt - ifd < 2)
				return 1;
			const uint32 nombre = petit ? LireLE16(t + ifd) : LireBE16(t + ifd);
			for (uint32 i = 0; i < nombre; ++i) {
				const usize entree = ifd + 2 + usize(i) * 12;
				if (entree + 12 > nt)
					return 1;
				const uint8 *e = t + entree;
				if ((petit ? LireLE16(e) : LireBE16(e)) != 0x0112)
					continue;
				const uint32 valeur = petit ? LireLE16(e + 8) : LireBE16(e + 8);
				return (valeur >= 1 && valeur <= 8) ? int32(valeur) : 1;
			}
			return 1;
		}

		void SonderJPEG(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			usize pos = 2;
			while (pos + 4 <= n) {
				if (d[pos] != 0xFF)
					return;
				const uint8 marque = d[pos + 1];
				if (marque == 0xFF) {
					++pos; // octets de bourrage
					continue;
				}
				if (marque == 0xD9) {
					r.complete = true;
					return;
				}
				if (marque == 0x01 || (marque >= 0xD0 && marque <= 0xD8)) {
					pos += 2;
					continue;
				}
				const usize longueur = LireBE16(d + pos + 2);
				if (longueur < 2 || pos + 2 + longueur > n)
					return;
				const bool sof = marque >= 0xC0 && marque <= 0xCF && marque != 0xC4 && marque != 0xC8 && marque != 0xCC;
				if (sof && longueur >= 7) {
					// Un fichier fabriqué peut porter plusieurs cadres, le grand caché derrière un petit : le plus
					// grand compte pour la limite.
					const uint64 h = LireBE16(d + pos + 5);
					const uint64 w = LireBE16(d + pos + 7);
					r.height = h > r.height ? h : r.height;
					r.width = w > r.width ? w : r.width;
				}
				if (marque == 0xE1 && r.orientation == 1)
					r.orientation = OrientationExif(d + pos + 4, longueur - 2);
				pos += 2 + longueur;
				if (marque != 0xDA)
					continue;
				// Après un début de balayage viennent les données compressées : 0xFF y est suivi de 0x00 ou d'une
				// marque de reprise. Toute autre marque termine le balayage.
				while (pos + 1 < n) {
					if (d[pos] == 0xFF && d[pos + 1] != 0x00 && !(d[pos + 1] >= 0xD0 && d[pos + 1] <= 0xD7))
						break;
					++pos;
				}
				if (pos + 1 < n && d[pos + 1] == 0xD9) {
					r.complete = true;
					return;
				}
			}
		}

		// Bloc EXIF (TIFF, sans « Exif\0\0 ») du premier APP1 qui en porte un, son étiquette d'orientation remise à 1.
		void PrendreExif(const uint8 *d, usize n, NkVector<nk_uint8> &exif) noexcept {
			usize pos = 2;
			while (pos + 4 <= n && d[pos] == 0xFF) {
				const uint8 marque = d[pos + 1];
				if (marque == 0xFF) {
					++pos;
					continue;
				}
				const usize longueur = LireBE16(d + pos + 2);
				if (marque == 0xDA || marque == 0xD9 || longueur < 2 || pos + 2 + longueur > n)
					return;
				const uint8 *bloc = d + pos + 4;
				const usize taille = longueur - 2;
				pos += 2 + longueur;
				if (marque != 0xE1 || taille < 14 || !Egal(bloc, "Exif\0\0", 6))
					continue;
				exif.Resize(taille - 6);
				memory::NkCopy(exif.Data(), bloc + 6, taille - 6);
				uint8 *t = exif.Data();
				const usize nt = exif.Size();
				const bool petit = Egal(t, "II", 2);
				const usize ifd = petit ? LireLE32(t + 4) : LireBE32(t + 4);
				if (ifd > nt || nt - ifd < 2)
					return;
				const uint32 nombre = petit ? LireLE16(t + ifd) : LireBE16(t + ifd);
				for (uint32 i = 0; i < nombre && ifd + 2 + usize(i + 1) * 12 <= nt; ++i) {
					uint8 *e = t + ifd + 2 + usize(i) * 12;
					if ((petit ? LireLE16(e) : LireBE16(e)) == 0x0112) {
						const bool court = (petit ? LireLE16(e + 2) : LireBE16(e + 2)) == 3; // SHORT, sinon LONG
						e[8] = e[9] = e[10] = e[11] = 0;
						e[petit ? 8 : (court ? 9 : 11)] = 1;
					}
				}
				return;
			}
		}

		void PoserBE32(uint8 *p, uint32 v) noexcept {
			p[0] = uint8(v >> 24);
			p[1] = uint8(v >> 16);
			p[2] = uint8(v >> 8);
			p[3] = uint8(v);
		}

		// Recopie une image encodée en y glissant le bloc EXIF : APP1 derrière le début d'un JPEG, « eXIf » derrière
		// l'en-tête d'un PNG. Un bloc trop gros pour un APP1 (64 Ko) n'est pas écrit : l'image passe avant.
		void GlisserExif(const uint8 *octets, usize taille, const NkVector<nk_uint8> &exif, bool jpeg,
						 NkVector<nk_uint8> &tampon) noexcept {
			const usize tete = jpeg ? 2 : 33; // FFD8 ; signature (8) et IHDR (25)
			const usize cadre = jpeg ? 10 : 12;
			const bool met = exif.Size() > 0 && taille > tete && (!jpeg || exif.Size() + 8 <= 0xFFFF);
			const usize ajout = met ? exif.Size() + cadre : 0;
			tampon.Resize(taille + ajout);
			uint8 *o = tampon.Data();
			memory::NkCopy(o, octets, met ? tete : taille);
			if (!met)
				return;
			memory::NkCopy(o + tete + ajout, octets + tete, taille - tete);
			uint8 *s = o + tete;
			if (jpeg) {
				const uint8 debut[10] = {0xFF, 0xE1, uint8((exif.Size() + 8) >> 8), uint8(exif.Size() + 8), 'E', 'x', 'i', 'f', 0, 0};
				memory::NkCopy(s, debut, 10);
				memory::NkCopy(s + 10, exif.Data(), exif.Size());
				return;
			}
			PoserBE32(s, uint32(exif.Size()));
			const uint8 type[4] = {'e', 'X', 'I', 'f'};
			memory::NkCopy(s + 4, type, 4);
			memory::NkCopy(s + 8, exif.Data(), exif.Size());
			uint32 crc = 0xFFFFFFFFu; // CRC-32 du type et du contenu, celui du format PNG
			for (usize i = 4; i < 8 + exif.Size(); ++i) {
				crc ^= s[i];
				for (int32 b = 0; b < 8; ++b)
					crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
			}
			PoserBE32(s + 8 + exif.Size(), ~crc);
		}

		void SonderBMP(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			if (n < 30)
				return;
			const int32 w = int32(LireLE32(d + 18));
			const int32 h = int32(LireLE32(d + 22));
			r.width = w > 0 ? uint64(w) : 0;
			r.height = h < 0 ? uint64(-int64(h)) : uint64(h);
			const uint64 debut = LireLE32(d + 10);
			const uint64 bits = LireLE16(d + 28);
			const uint64 compression = n >= 34 ? LireLE32(d + 30) : 0;
			const uint64 ligne = ((r.width * bits + 31) / 32) * 4;
			// Compressé (RLE) : la taille n'est pas calculable d'avance, on se fie à la taille écrite dans l'en-tête.
			const uint64 attendu = (compression == 1 || compression == 2) ? uint64(LireLE32(d + 2)) : debut + ligne * r.height;
			r.complete = attendu <= uint64(n);
		}

		void SonderWEBP(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			r.complete = uint64(LireLE32(d + 4)) + 8 <= uint64(n);
			if (n < 30)
				return;
			if (Egal(d + 12, "VP8X", 4)) {
				r.width = uint64(LireLE24(d + 24)) + 1;
				r.height = uint64(LireLE24(d + 27)) + 1;
			}
			else if (Egal(d + 12, "VP8L", 4)) {
				const uint32 bits = LireLE32(d + 21);
				r.width = uint64(bits & 0x3FFFu) + 1;
				r.height = uint64((bits >> 14) & 0x3FFFu) + 1;
			}
			else if (Egal(d + 12, "VP8 ", 4)) {
				r.width = LireLE16(d + 26) & 0x3FFFu;
				r.height = LireLE16(d + 28) & 0x3FFFu;
			}
		}

		uint8 Octet(float32 v) noexcept {
			return v <= 0.f ? uint8(0) : (v >= 255.f ? uint8(255) : uint8(v + 0.5f));
		}

	} // namespace

	// Le jeton d'une erreur, lu dans la table partagée avec Java et ArkTS.
	const char *NkPhotoErrorToken(NkPhotoError error) noexcept {
		for (const NkJetonErreur &j : kJetons) {
			if (j.error == error)
				return j.token;
		}
		return "aucune";
	}

	// L'erreur d'un jeton ; un jeton inconnu est un refus.
	NkPhotoError NkPhotoErrorFromToken(const NkString &token) noexcept {
		for (const NkJetonErreur &j : kJetons) {
			if (token == j.token)
				return j.error;
		}
		// Un nom inconnu est un pont d'une autre version : c'est un refus, jamais un succès.
		return NkPhotoError::NK_PHOTO_ERROR_CORRUPT;
	}

	// Reconnaît le format par sa signature et lit l'en-tête, sans décoder.
	NkPhotoProbeResult NkPhotoProbe(const uint8 *data, usize size) noexcept {
		NkPhotoProbeResult r;
		if (!data || size < 12)
			return r;
		static const uint8 kPNG[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
		bool png = true;
		for (usize i = 0; i < 8; ++i)
			png = png && data[i] == kPNG[i];
		if (png) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_PNG;
			SonderPNG(data, size, r);
		}
		else if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_JPEG;
			SonderJPEG(data, size, r);
		}
		else if (Egal(data, "GIF87a", 6) || Egal(data, "GIF89a", 6)) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_GIF;
			r.width = LireLE16(data + 6);
			r.height = LireLE16(data + 8);
			usize fin = size;
			while (fin > 0 && data[fin - 1] == 0)
				--fin;
			r.complete = fin > 13 && data[fin - 1] == 0x3B;
		}
		else if (Egal(data, "RIFF", 4) && Egal(data + 8, "WEBP", 4)) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_WEBP;
			SonderWEBP(data, size, r);
		}
		else if (Egal(data, "BM", 2)) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_BMP;
			SonderBMP(data, size, r);
		}
		else if (Egal(data + 4, "ftyp", 4) && (Egal(data + 8, "hei", 3) || Egal(data + 8, "hev", 3) || Egal(data + 8, "mif1", 4) ||
											   Egal(data + 8, "msf1", 4) || Egal(data + 8, "avi", 3))) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_HEIF;
			r.complete = true;
		}
		else if (Egal(data, "II*\0", 4) || Egal(data, "MM\0*", 4)) {
			r.format = NkPhotoFormat::NK_PHOTO_FORMAT_TIFF;
			r.complete = true;
		}
		return r;
	}

	bool NkPhotoImportMemory(const uint8 *data, usize size, const NkPhotoImportOptions &options,
							 NkPhotoImportResult &out) noexcept {
		out = NkPhotoImportResult{};
		if (!data || size == 0) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_UNREADABLE;
			return false;
		}
		if (options.maxSourceBytes > 0 && uint64(size) > options.maxSourceBytes) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
			return false;
		}
		if (options.keepOriginal) {
			out.original.Resize(size);
			memory::NkCopy(out.original.Data(), data, size);
		}
		const NkPhotoProbeResult sonde = NkPhotoProbe(data, size);
		out.format = sonde.format;
		if (sonde.format == NkPhotoFormat::NK_PHOTO_FORMAT_UNKNOWN) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_NOT_AN_IMAGE;
			return false;
		}
		if (sonde.format == NkPhotoFormat::NK_PHOTO_FORMAT_HEIF || sonde.format == NkPhotoFormat::NK_PHOTO_FORMAT_TIFF) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_UNSUPPORTED;
			return false;
		}
		// Les dimensions ANNONCÉES se jugent avant tout décodage : c'est la bombe classique, quelques octets qui
		// réclament des gigaoctets.
		if (options.maxSourcePixels > 0 && sonde.width > 0 && sonde.height > 0 &&
			(sonde.width > options.maxSourcePixels || sonde.height > options.maxSourcePixels ||
			 sonde.width * sonde.height > options.maxSourcePixels)) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
			return false;
		}
		const bool jpeg = sonde.format == NkPhotoFormat::NK_PHOTO_FORMAT_JPEG;
		out.damaged = !sonde.complete;
		// Les autres formats n'ont pas de lecture partielle : leur décodeur ne dit pas jusqu'où il est allé.
		if (!sonde.complete && (!jpeg || sonde.width == 0 || sonde.height == 0)) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_TRUNCATED;
			return false;
		}
		if (sonde.width == 0 || sonde.height == 0) {
			out.damaged = true;
			out.error = NkPhotoError::NK_PHOTO_ERROR_CORRUPT;
			return false;
		}
		NkImage image;
		if (jpeg) {
			// (15/12/2026) LoadFromMemory rendait un JPEG corrompu en partie, sans un mot. DecodeEx dit ce qu'il a lu.
			NkJPEGDecodeOptions choix;
			choix.applyOrientation = options.applyOrientation;
			choix.maxPixels = options.maxSourcePixels;
			NkJPEGDecodeReport rapport;
			image = NkJPEGCodec::DecodeEx(data, size, choix, &rapport);
			out.damaged = rapport.damaged;
			out.rowsRead = uint32(rapport.rowsRead);
			out.rowsTotal = uint32(rapport.rowsTotal);
			out.orientation = rapport.orientation;
			const bool refuse = rapport.damaged && options.damaged == NkPhotoDamaged::NK_PHOTO_DAMAGED_REFUSE;
			if (refuse || !image.IsValid() || rapport.rowsRead == 0) {
				out.error = rapport.tooLarge ? NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE
							: sonde.complete ? NkPhotoError::NK_PHOTO_ERROR_CORRUPT
											 : NkPhotoError::NK_PHOTO_ERROR_TRUNCATED;
				return false;
			}
			if (!options.stripMetadata)
				PrendreExif(data, size, out.exif);
		}
		else if (!image.LoadFromMemory(data, size, 4) || !image.IsValid() || image.Width() <= 0 || image.Height() <= 0) {
			out.damaged = true;
			out.error = NkPhotoError::NK_PHOTO_ERROR_CORRUPT;
			return false;
		}
		if (image.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32) {
			NkImage converti = image.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!converti.IsValid()) {
				out.error = NkPhotoError::NK_PHOTO_ERROR_CORRUPT;
				return false;
			}
			image = traits::NkMove(converti);
		}
		out.sourceWidth = uint32(image.Width());
		out.sourceHeight = uint32(image.Height());
		const uint32 grand = out.sourceWidth > out.sourceHeight ? out.sourceWidth : out.sourceHeight;
		if (options.maxSide > 0 && grand > options.maxSide) {
			// Arrondi au plus proche, jamais zéro : une bande de 4000 x 1 reste une bande.
			uint32 w = uint32((uint64(out.sourceWidth) * options.maxSide + grand / 2) / grand);
			uint32 h = uint32((uint64(out.sourceHeight) * options.maxSide + grand / 2) / grand);
			w = w > 0 ? w : 1;
			h = h > 0 ? h : 1;
			NkImage reduite = image.Resize(int32(w), int32(h), NkResizeFilter::NK_ResizeFilter_Area);
			if (!reduite.IsValid()) {
				out.error = NkPhotoError::NK_PHOTO_ERROR_CORRUPT;
				return false;
			}
			image = traits::NkMove(reduite);
		}
		// Rien à redresser ici : NkJPEGCodec applique les huit orientations EXIF (15/12/2026). Le bloc d'origine redressait
		// 5 à 8 si les dimensions n'étaient pas échangées ; sur une image CARRÉE elles ne le sont jamais, et la photo
		// aurait tourné deux fois. Gardé pour mémoire :
		//   if (sonde.orientation >= 5 && sourceWidth == sonde.width && sourceHeight == sonde.height)
		//       image = NkPhotoOrient(image, sonde.orientation <= 6 ? 90 : 270, sonde.orientation == 5 || == 7);
		out.image = traits::NkMove(image);
		out.error = NkPhotoError::NK_PHOTO_ERROR_NONE;
		return true;
	}

	// Juge le poids avant la lecture, puis importe depuis la mémoire.
	bool NkPhotoImportFile(const NkString &path, const NkPhotoImportOptions &options, NkPhotoImportResult &out) noexcept {
		out = NkPhotoImportResult{};
		out.error = NkPhotoError::NK_PHOTO_ERROR_UNREADABLE;
		if (path.Empty() || NkDirectory::Exists(path.CStr()) || !NkFile::Exists(path.CStr()))
			return false;
		const nk_int64 taille = NkFile::GetFileSize(path.CStr());
		if (taille <= 0)
			return false;
		// Le poids se juge AVANT la lecture : un film de 4 Go renommé en .jpg ne passe pas par la mémoire.
		if (options.maxSourceBytes > 0 && uint64(taille) > options.maxSourceBytes) {
			out.error = NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
			return false;
		}
		const NkVector<nk_uint8> octets = NkFile::ReadAllBytes(path.CStr());
		if (octets.Empty())
			return false;
		return NkPhotoImportMemory(octets.Data(), octets.Size(), options, out);
	}

	// Encode, recompresse ou réduit jusqu'à tenir, puis écrit par un fichier provisoire renommé.
	NkPhotoError NkPhotoSave(const NkImage &image, const NkString &path, const NkPhotoSaveOptions &options) noexcept {
		if (!image.IsValid() || path.Empty())
			return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
		NkImage courante = image.Copy();
		int32 qualite = options.quality;
		for (int32 essai = 0; essai < 24; ++essai) {
			uint8 *octets = nullptr;
			usize taille = 0;
			const bool code = options.jpeg ? courante.EncodeJPEG(octets, taille, qualite) : courante.EncodePNG(octets, taille);
			if (!code || !octets || taille == 0)
				return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
			if (options.maxBytes == 0 || uint64(taille) + (options.exif.Empty() ? 0 : options.exif.Size() + 12) <= options.maxBytes) {
				NkVector<nk_uint8> tampon;
				GlisserExif(octets, taille, options.exif, options.jpeg, tampon);
				memory::NkFree(octets);
				const NkString provisoire = path + ".tmp";
				if (!NkFile::WriteAllBytes(provisoire.CStr(), tampon))
					return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
				if (NkFile::Exists(path.CStr()))
					NkFile::Delete(path.CStr());
				if (!NkFile::Move(provisoire.CStr(), path.CStr())) {
					NkFile::Delete(provisoire.CStr());
					return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
				}
				return NkPhotoError::NK_PHOTO_ERROR_NONE;
			}
			memory::NkFree(octets);
			if (options.jpeg && qualite > 60) {
				qualite -= 10;
				continue;
			}
			const int32 w = courante.Width() * 4 / 5;
			const int32 h = courante.Height() * 4 / 5;
			if (w < 16 || h < 16)
				return NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
			NkImage reduite = courante.Resize(w, h, NkResizeFilter::NK_ResizeFilter_Area);
			if (!reduite.IsValid())
				return NkPhotoError::NK_PHOTO_ERROR_WRITE_FAILED;
			courante = traits::NkMove(reduite);
		}
		return NkPhotoError::NK_PHOTO_ERROR_TOO_LARGE;
	}

	// Tourne dans le sens horaire, puis retourne en miroir si demandé.
	NkImage NkPhotoOrient(const NkImage &source, int32 clockwise, bool mirror) noexcept {
		if (!source.IsValid() || source.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
			return NkImage();
		const int32 angle = ((clockwise % 360) + 360) % 360;
		const int32 w = source.Width();
		const int32 h = source.Height();
		const bool couche = angle == 90 || angle == 270;
		const int32 ow = couche ? h : w;
		const int32 oh = couche ? w : h;
		NkImage sortie = NkImage::Alloc(ow, oh, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		if (!sortie.IsValid())
			return sortie;
		for (int32 y = 0; y < oh; ++y) {
			uint8 *ligne = sortie.RowPtr(y);
			for (int32 x = 0; x < ow; ++x) {
				const int32 ox = mirror ? ow - 1 - x : x;
				// Le pixel de la source qui vient se poser en (ox, y) après la rotation horaire.
				int32 sx = ox;
				int32 sy = y;
				if (angle == 90) {
					sx = y;
					sy = h - 1 - ox;
				}
				else if (angle == 180) {
					sx = w - 1 - ox;
					sy = h - 1 - y;
				}
				else if (angle == 270) {
					sx = w - 1 - y;
					sy = ox;
				}
				const uint8 *s = source.RowPtr(sy) + usize(sx) * 4;
				uint8 *d = ligne + usize(x) * 4;
				d[0] = s[0];
				d[1] = s[1];
				d[2] = s[2];
				d[3] = s[3];
			}
		}
		return sortie;
	}

	// Borne le rectangle, recadre, ramène à la taille voulue, puis découpe le disque si demandé.
	NkImage NkPhotoCrop(const NkImage &source, const NkPhotoCropRect &rect, uint32 outW, uint32 outH, bool round) noexcept {
		if (!source.IsValid() || source.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32 || outW == 0 || outH == 0)
			return NkImage();
		const int32 w = source.Width();
		const int32 h = source.Height();
		// Le doigt du joueur peut sortir de l'image : on borne, on ne refuse pas.
		int32 x0 = int32(math::NkFloor(rect.x + 0.5f));
		int32 y0 = int32(math::NkFloor(rect.y + 0.5f));
		int32 x1 = int32(math::NkFloor(rect.x + rect.width + 0.5f));
		int32 y1 = int32(math::NkFloor(rect.y + rect.height + 0.5f));
		x0 = x0 < 0 ? 0 : (x0 > w - 1 ? w - 1 : x0);
		y0 = y0 < 0 ? 0 : (y0 > h - 1 ? h - 1 : y0);
		x1 = x1 > w ? w : (x1 <= x0 ? x0 + 1 : x1);
		y1 = y1 > h ? h : (y1 <= y0 ? y0 + 1 : y1);
		NkImage coupe = source.Crop(x0, y0, x1 - x0, y1 - y0);
		if (!coupe.IsValid())
			return coupe;
		if (coupe.Width() != int32(outW) || coupe.Height() != int32(outH)) {
			const bool reduit = uint32(coupe.Width()) > outW;
			NkImage taillee = coupe.Resize(int32(outW), int32(outH), reduit ? NkResizeFilter::NK_ResizeFilter_Area : NkResizeFilter::NK_ResizeFilter_Bilinear);
			if (!taillee.IsValid())
				return taillee;
			coupe = traits::NkMove(taillee);
		}
		if (round) {
			const float32 cx = float32(outW) * 0.5f;
			const float32 cy = float32(outH) * 0.5f;
			const float32 rayon = cx < cy ? cx : cy;
			for (uint32 y = 0; y < outH; ++y) {
				uint8 *ligne = coupe.RowPtr(int32(y));
				for (uint32 x = 0; x < outW; ++x) {
					const float32 dx = float32(x) + 0.5f - cx;
					const float32 dy = float32(y) + 0.5f - cy;
					const float32 distance = math::NkSqrt(dx * dx + dy * dy);
					float32 part = rayon - distance + 0.5f;
					part = part < 0.f ? 0.f : (part > 1.f ? 1.f : part);
					ligne[x * 4 + 3] = Octet(float32(ligne[x * 4 + 3]) * part);
				}
			}
		}
		return coupe;
	}

	// Le plus grand rectangle centré du rapport voulu.
	NkPhotoCropRect NkPhotoCoverRect(uint32 sourceW, uint32 sourceH, float32 aspect) noexcept {
		NkPhotoCropRect r;
		r.width = float32(sourceW);
		r.height = float32(sourceH);
		if (sourceW == 0 || sourceH == 0 || aspect <= 0.f)
			return r;
		if (r.width > r.height * aspect)
			r.width = r.height * aspect;
		else
			r.height = r.width / aspect;
		r.x = (float32(sourceW) - r.width) * 0.5f;
		r.y = (float32(sourceH) - r.height) * 0.5f;
		return r;
	}

} // namespace nkentseu
