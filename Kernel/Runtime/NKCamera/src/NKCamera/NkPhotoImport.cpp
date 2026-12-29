// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkPhotoImport.cpp
// =============================================================================
// Description :
//   Examiner, décoder, redresser, réduire et réécrire une image venue du dehors.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKCamera/NkPhotoImport.h"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Codecs/JPEG/NkJPEGCodec.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"

namespace nkentseu {

	namespace {

		struct NkErrorTokenEntry {
				NkPhotoError error;
				const char *token;
		};

		// Le vocabulaire partagé avec NkNativeActivity.java et NkHarmonyBridge.ts. Un nom changé ici se change là-bas.
		const NkErrorTokenEntry kTokens[] = {
			{NkPhotoError::NK_PhotoError_None, "aucune"},
			{NkPhotoError::NK_PhotoError_Unreadable, "illisible"},
			{NkPhotoError::NK_PhotoError_Not_An_Image, "pas_une_image"},
			{NkPhotoError::NK_PhotoError_Unsupported, "format_non_gere"},
			{NkPhotoError::NK_PhotoError_Truncated, "tronquee"},
			{NkPhotoError::NK_PhotoError_Corrupt, "abimee"},
			{NkPhotoError::NK_PhotoError_Too_Large, "trop_grande"},
			{NkPhotoError::NK_PhotoError_Write_Failed, "ecriture"},
			{NkPhotoError::NK_PhotoError_No_Picker, "sans_selecteur"},
			{NkPhotoError::NK_PhotoError_Busy, "occupe"},
		};

		uint32 ReadBE32(const uint8 *p) noexcept {
			return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) | (uint32(p[2]) << 8) | uint32(p[3]);
		}

		uint32 ReadBE16(const uint8 *p) noexcept {
			return (uint32(p[0]) << 8) | uint32(p[1]);
		}

		uint32 ReadLE32(const uint8 *p) noexcept {
			return (uint32(p[3]) << 24) | (uint32(p[2]) << 16) | (uint32(p[1]) << 8) | uint32(p[0]);
		}

		uint32 ReadLE16(const uint8 *p) noexcept {
			return (uint32(p[1]) << 8) | uint32(p[0]);
		}

		uint32 ReadLE24(const uint8 *p) noexcept {
			return (uint32(p[2]) << 16) | (uint32(p[1]) << 8) | uint32(p[0]);
		}

		bool Equal(const uint8 *p, const char *text, usize n) noexcept {
			for (usize i = 0; i < n; ++i) {
				if (p[i] != uint8(text[i]))
					return false;
			}
			return true;
		}

		void ProbePNG(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			usize pos = 8;
			while (pos + 12 <= n) {
				const uint64 length = ReadBE32(d + pos);
				const uint8 *type = d + pos + 4;
				if (Equal(type, "IHDR", 4) && length >= 8 && pos + 16 <= n) {
					r.width = ReadBE32(d + pos + 8);
					r.height = ReadBE32(d + pos + 12);
				}
				if (uint64(pos) + 12 + length > uint64(n))
					return;
				if (Equal(type, "IEND", 4)) {
					r.complete = true;
					return;
				}
				pos += usize(12 + length);
			}
		}

		// Étiquette « Orientation » (0x0112) d'un bloc Exif. `d` et `n` : le contenu du segment APP1. 1 si absente.
		int32 OrientationExif(const uint8 *d, usize n) noexcept {
			if (n < 14 || !Equal(d, "Exif\0\0", 6))
				return 1;
			const uint8 *t = d + 6;
			const usize nt = n - 6;
			const bool little = Equal(t, "II", 2);
			if (!little && !Equal(t, "MM", 2))
				return 1;
			const usize ifd = little ? ReadLE32(t + 4) : ReadBE32(t + 4);
			if (ifd > nt || nt - ifd < 2)
				return 1;
			const uint32 count = little ? ReadLE16(t + ifd) : ReadBE16(t + ifd);
			for (uint32 i = 0; i < count; ++i) {
				const usize entry = ifd + 2 + usize(i) * 12;
				if (entry + 12 > nt)
					return 1;
				const uint8 *e = t + entry;
				if ((little ? ReadLE16(e) : ReadBE16(e)) != 0x0112)
					continue;
				const uint32 value = little ? ReadLE16(e + 8) : ReadBE16(e + 8);
				return (value >= 1 && value <= 8) ? int32(value) : 1;
			}
			return 1;
		}

		void ProbeJPEG(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			usize pos = 2;
			while (pos + 4 <= n) {
				if (d[pos] != 0xFF)
					return;
				const uint8 marker = d[pos + 1];
				if (marker == 0xFF) {
					++pos; // octets de bourrage
					continue;
				}
				if (marker == 0xD9) {
					r.complete = true;
					return;
				}
				if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD8)) {
					pos += 2;
					continue;
				}
				const usize length = ReadBE16(d + pos + 2);
				if (length < 2 || pos + 2 + length > n)
					return;
				const bool sof = marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC;
				if (sof && length >= 7) {
					// Un fichier fabriqué peut porter plusieurs cadres, le grand caché derrière un petit : le plus
					// grand compte pour la limite.
					const uint64 h = ReadBE16(d + pos + 5);
					const uint64 w = ReadBE16(d + pos + 7);
					r.height = h > r.height ? h : r.height;
					r.width = w > r.width ? w : r.width;
				}
				if (marker == 0xE1 && r.orientation == 1)
					r.orientation = OrientationExif(d + pos + 4, length - 2);
				pos += 2 + length;
				if (marker != 0xDA)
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
		void TakeExif(const uint8 *d, usize n, NkVector<nk_uint8> &exif) noexcept {
			usize pos = 2;
			while (pos + 4 <= n && d[pos] == 0xFF) {
				const uint8 marker = d[pos + 1];
				if (marker == 0xFF) {
					++pos;
					continue;
				}
				const usize length = ReadBE16(d + pos + 2);
				if (marker == 0xDA || marker == 0xD9 || length < 2 || pos + 2 + length > n)
					return;
				const uint8 *block = d + pos + 4;
				const usize size = length - 2;
				pos += 2 + length;
				if (marker != 0xE1 || size < 14 || !Equal(block, "Exif\0\0", 6))
					continue;
				exif.Resize(size - 6);
				memory::NkCopy(exif.Data(), block + 6, size - 6);
				uint8 *t = exif.Data();
				const usize nt = exif.Size();
				const bool little = Equal(t, "II", 2);
				const usize ifd = little ? ReadLE32(t + 4) : ReadBE32(t + 4);
				if (ifd > nt || nt - ifd < 2)
					return;
				const uint32 count = little ? ReadLE16(t + ifd) : ReadBE16(t + ifd);
				for (uint32 i = 0; i < count && ifd + 2 + usize(i + 1) * 12 <= nt; ++i) {
					uint8 *e = t + ifd + 2 + usize(i) * 12;
					if ((little ? ReadLE16(e) : ReadBE16(e)) == 0x0112) {
						const bool isShort = (little ? ReadLE16(e + 2) : ReadBE16(e + 2)) == 3; // SHORT, sinon LONG
						e[8] = e[9] = e[10] = e[11] = 0;
						e[little ? 8 : (isShort ? 9 : 11)] = 1;
					}
				}
				return;
			}
		}

		void PutBE32(uint8 *p, uint32 v) noexcept {
			p[0] = uint8(v >> 24);
			p[1] = uint8(v >> 16);
			p[2] = uint8(v >> 8);
			p[3] = uint8(v);
		}

		// Recopie une image encodée en y glissant le bloc EXIF : APP1 derrière le début d'un JPEG, « eXIf » derrière
		// l'en-tête d'un PNG. Un bloc trop gros pour un APP1 (64 Ko) n'est pas écrit : l'image passe avant.
		void InsertExif(const uint8 *bytes, usize size, const NkVector<nk_uint8> &exif, bool jpeg,
						NkVector<nk_uint8> &buffer) noexcept {
			const usize head = jpeg ? 2 : 33; // FFD8 ; signature (8) et IHDR (25)
			const usize frameSize = jpeg ? 10 : 12;
			const bool inserts = exif.Size() > 0 && size > head && (!jpeg || exif.Size() + 8 <= 0xFFFF);
			const usize added = inserts ? exif.Size() + frameSize : 0;
			buffer.Resize(size + added);
			uint8 *o = buffer.Data();
			memory::NkCopy(o, bytes, inserts ? head : size);
			if (!inserts)
				return;
			memory::NkCopy(o + head + added, bytes + head, size - head);
			uint8 *s = o + head;
			if (jpeg) {
				const uint8 start[10] = {
					0xFF, 0xE1, uint8((exif.Size() + 8) >> 8), uint8(exif.Size() + 8), 'E', 'x', 'i', 'f', 0, 0};
				memory::NkCopy(s, start, 10);
				memory::NkCopy(s + 10, exif.Data(), exif.Size());
				return;
			}
			PutBE32(s, uint32(exif.Size()));
			const uint8 type[4] = {'e', 'X', 'I', 'f'};
			memory::NkCopy(s + 4, type, 4);
			memory::NkCopy(s + 8, exif.Data(), exif.Size());
			uint32 crc = 0xFFFFFFFFu; // CRC-32 du type et du contenu, celui du format PNG
			for (usize i = 4; i < 8 + exif.Size(); ++i) {
				crc ^= s[i];
				for (int32 b = 0; b < 8; ++b)
					crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
			}
			PutBE32(s + 8 + exif.Size(), ~crc);
		}

		void ProbeBMP(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			if (n < 30)
				return;
			const int32 w = int32(ReadLE32(d + 18));
			const int32 h = int32(ReadLE32(d + 22));
			r.width = w > 0 ? uint64(w) : 0;
			r.height = h < 0 ? uint64(-int64(h)) : uint64(h);
			const uint64 start = ReadLE32(d + 10);
			const uint64 bits = ReadLE16(d + 28);
			const uint64 compression = n >= 34 ? ReadLE32(d + 30) : 0;
			const uint64 row = ((r.width * bits + 31) / 32) * 4;
			// Compressé (RLE) : la taille n'est pas calculable d'avance, on se fie à la taille écrite dans l'en-tête.
			const uint64 expected =
				(compression == 1 || compression == 2) ? uint64(ReadLE32(d + 2)) : start + row * r.height;
			r.complete = expected <= uint64(n);
		}

		void ProbeWEBP(const uint8 *d, usize n, NkPhotoProbeResult &r) noexcept {
			r.complete = uint64(ReadLE32(d + 4)) + 8 <= uint64(n);
			if (n < 30)
				return;
			if (Equal(d + 12, "VP8X", 4)) {
				r.width = uint64(ReadLE24(d + 24)) + 1;
				r.height = uint64(ReadLE24(d + 27)) + 1;
			} else if (Equal(d + 12, "VP8L", 4)) {
				const uint32 bits = ReadLE32(d + 21);
				r.width = uint64(bits & 0x3FFFu) + 1;
				r.height = uint64((bits >> 14) & 0x3FFFu) + 1;
			} else if (Equal(d + 12, "VP8 ", 4)) {
				r.width = ReadLE16(d + 26) & 0x3FFFu;
				r.height = ReadLE16(d + 28) & 0x3FFFu;
			}
		}

		uint8 ToByte(float32 v) noexcept {
			return v <= 0.f ? uint8(0) : (v >= 255.f ? uint8(255) : uint8(v + 0.5f));
		}

	} // namespace

	// Le jeton d'une erreur, lu dans la table partagée avec Java et ArkTS.
	const char *NkPhotoErrorToken(NkPhotoError error) noexcept {
		for (const NkErrorTokenEntry &j : kTokens) {
			if (j.error == error)
				return j.token;
		}
		return "aucune";
	}

	// L'erreur d'un jeton ; un jeton inconnu est un refus.
	NkPhotoError NkPhotoErrorFromToken(const NkString &token) noexcept {
		for (const NkErrorTokenEntry &j : kTokens) {
			if (token == j.token)
				return j.error;
		}
		// Un nom inconnu est un pont d'une autre version : c'est un refus, jamais un succès.
		return NkPhotoError::NK_PhotoError_Corrupt;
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
			r.format = NkPhotoFormat::NK_PhotoFormat_PNG;
			ProbePNG(data, size, r);
		} else if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) {
			r.format = NkPhotoFormat::NK_PhotoFormat_JPEG;
			ProbeJPEG(data, size, r);
		} else if (Equal(data, "GIF87a", 6) || Equal(data, "GIF89a", 6)) {
			r.format = NkPhotoFormat::NK_PhotoFormat_GIF;
			r.width = ReadLE16(data + 6);
			r.height = ReadLE16(data + 8);
			usize end = size;
			while (end > 0 && data[end - 1] == 0)
				--end;
			r.complete = end > 13 && data[end - 1] == 0x3B;
		} else if (Equal(data, "RIFF", 4) && Equal(data + 8, "WEBP", 4)) {
			r.format = NkPhotoFormat::NK_PhotoFormat_WebP;
			ProbeWEBP(data, size, r);
		} else if (Equal(data, "BM", 2)) {
			r.format = NkPhotoFormat::NK_PhotoFormat_BMP;
			ProbeBMP(data, size, r);
		} else if (Equal(data + 4, "ftyp", 4) &&
				   (Equal(data + 8, "hei", 3) || Equal(data + 8, "hev", 3) || Equal(data + 8, "mif1", 4) ||
					Equal(data + 8, "msf1", 4) || Equal(data + 8, "avi", 3))) {
			r.format = NkPhotoFormat::NK_PhotoFormat_HEIF;
			r.complete = true;
		} else if (Equal(data, "II*\0", 4) || Equal(data, "MM\0*", 4)) {
			r.format = NkPhotoFormat::NK_PhotoFormat_TIFF;
			r.complete = true;
		}
		return r;
	}

	bool NkPhotoImportMemory(const uint8 *data, usize size, const NkPhotoImportOptions &options,
							 NkPhotoImportResult &out) noexcept {
		out = NkPhotoImportResult{};
		if (!data || size == 0) {
			out.error = NkPhotoError::NK_PhotoError_Unreadable;
			return false;
		}
		if (options.maxSourceBytes > 0 && uint64(size) > options.maxSourceBytes) {
			out.error = NkPhotoError::NK_PhotoError_Too_Large;
			return false;
		}
		if (options.keepOriginal) {
			out.original.Resize(size);
			memory::NkCopy(out.original.Data(), data, size);
		}
		const NkPhotoProbeResult probe = NkPhotoProbe(data, size);
		out.format = probe.format;
		if (probe.format == NkPhotoFormat::NK_PhotoFormat_Unknown) {
			out.error = NkPhotoError::NK_PhotoError_Not_An_Image;
			return false;
		}
		if (probe.format == NkPhotoFormat::NK_PhotoFormat_HEIF || probe.format == NkPhotoFormat::NK_PhotoFormat_TIFF) {
			out.error = NkPhotoError::NK_PhotoError_Unsupported;
			return false;
		}
		// Les dimensions ANNONCÉES se jugent avant tout décodage : c'est la bombe classique, quelques octets qui
		// réclament des gigaoctets.
		if (options.maxSourcePixels > 0 && probe.width > 0 && probe.height > 0 &&
			(probe.width > options.maxSourcePixels || probe.height > options.maxSourcePixels ||
			 probe.width * probe.height > options.maxSourcePixels)) {
			out.error = NkPhotoError::NK_PhotoError_Too_Large;
			return false;
		}
		const bool jpeg = probe.format == NkPhotoFormat::NK_PhotoFormat_JPEG;
		out.damaged = !probe.complete;
		// Les autres formats n'ont pas de lecture partielle : leur décodeur ne dit pas jusqu'où il est allé.
		if (!probe.complete && (!jpeg || probe.width == 0 || probe.height == 0)) {
			out.error = NkPhotoError::NK_PhotoError_Truncated;
			return false;
		}
		if (probe.width == 0 || probe.height == 0) {
			out.damaged = true;
			out.error = NkPhotoError::NK_PhotoError_Corrupt;
			return false;
		}
		NkImage image;
		if (jpeg) {
			// (15/12/2026) LoadFromMemory rendait un JPEG corrompu en partie, sans un mot. DecodeEx dit ce qu'il a lu.
			NkJPEGDecodeOptions choice;
			choice.applyOrientation = options.applyOrientation;
			choice.maxPixels = options.maxSourcePixels;
			NkJPEGDecodeReport ratio;
			image = NkJPEGCodec::DecodeEx(data, size, choice, &ratio);
			out.damaged = ratio.damaged;
			out.rowsRead = uint32(ratio.rowsRead);
			out.rowsTotal = uint32(ratio.rowsTotal);
			out.orientation = ratio.orientation;
			const bool refuse = ratio.damaged && options.damaged == NkPhotoDamaged::NK_PhotoDamaged_Refuse;
			if (refuse || !image.IsValid() || ratio.rowsRead == 0) {
				out.error = ratio.tooLarge	 ? NkPhotoError::NK_PhotoError_Too_Large
							: probe.complete ? NkPhotoError::NK_PhotoError_Corrupt
											 : NkPhotoError::NK_PhotoError_Truncated;
				return false;
			}
			if (!options.stripMetadata)
				TakeExif(data, size, out.exif);
		} else if (!image.LoadFromMemory(data, size, 4) || !image.IsValid() || image.Width() <= 0 ||
				   image.Height() <= 0) {
			out.damaged = true;
			out.error = NkPhotoError::NK_PhotoError_Corrupt;
			return false;
		}
		if (image.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32) {
			NkImage converted = image.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			if (!converted.IsValid()) {
				out.error = NkPhotoError::NK_PhotoError_Corrupt;
				return false;
			}
			image = traits::NkMove(converted);
		}
		out.sourceWidth = uint32(image.Width());
		out.sourceHeight = uint32(image.Height());
		const uint32 longSide = out.sourceWidth > out.sourceHeight ? out.sourceWidth : out.sourceHeight;
		if (options.maxSide > 0 && longSide > options.maxSide) {
			// Arrondi au plus proche, jamais zéro : une bande de 4000 x 1 reste une bande.
			uint32 w = uint32((uint64(out.sourceWidth) * options.maxSide + longSide / 2) / longSide);
			uint32 h = uint32((uint64(out.sourceHeight) * options.maxSide + longSide / 2) / longSide);
			w = w > 0 ? w : 1;
			h = h > 0 ? h : 1;
			NkImage reduced = image.Resize(int32(w), int32(h), NkResizeFilter::NK_ResizeFilter_Area);
			if (!reduced.IsValid()) {
				out.error = NkPhotoError::NK_PhotoError_Corrupt;
				return false;
			}
			image = traits::NkMove(reduced);
		}
		// Rien à redresser ici : NkJPEGCodec applique les huit orientations EXIF (15/12/2026). Le bloc d'origine
		// redressait 5 à 8 si les dimensions n'étaient pas échangées ; sur une image CARRÉE elles ne le sont jamais, et
		// la photo aurait tourné deux fois. Gardé pour mémoire :
		//   if (sonde.orientation >= 5 && sourceWidth == sonde.width && sourceHeight == sonde.height)
		//       image = NkPhotoOrient(image, sonde.orientation <= 6 ? 90 : 270, sonde.orientation == 5 || == 7);
		out.image = traits::NkMove(image);
		out.error = NkPhotoError::NK_PhotoError_None;
		return true;
	}

	// Juge le poids avant la lecture, puis importe depuis la mémoire.
	bool NkPhotoImportFile(const NkString &path, const NkPhotoImportOptions &options,
						   NkPhotoImportResult &out) noexcept {
		out = NkPhotoImportResult{};
		out.error = NkPhotoError::NK_PhotoError_Unreadable;
		if (path.Empty() || NkDirectory::Exists(path.CStr()) || !NkFile::Exists(path.CStr()))
			return false;
		const nk_int64 size = NkFile::GetFileSize(path.CStr());
		if (size <= 0)
			return false;
		// Le poids se juge AVANT la lecture : un film de 4 Go renommé en .jpg ne passe pas par la mémoire.
		if (options.maxSourceBytes > 0 && uint64(size) > options.maxSourceBytes) {
			out.error = NkPhotoError::NK_PhotoError_Too_Large;
			return false;
		}
		const NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path.CStr());
		if (bytes.Empty())
			return false;
		return NkPhotoImportMemory(bytes.Data(), bytes.Size(), options, out);
	}

	// Encode, recompresse ou réduit jusqu'à tenir, puis écrit par un fichier provisoire renommé.
	NkPhotoError NkPhotoSave(const NkImage &image, const NkString &path, const NkPhotoSaveOptions &options) noexcept {
		if (!image.IsValid() || path.Empty())
			return NkPhotoError::NK_PhotoError_Write_Failed;
		NkImage current = image.Copy();
		int32 quality = options.quality;
		for (int32 attempt = 0; attempt < 24; ++attempt) {
			uint8 *bytes = nullptr;
			usize size = 0;
			const bool code = options.jpeg ? current.EncodeJPEG(bytes, size, quality) : current.EncodePNG(bytes, size);
			if (!code || !bytes || size == 0)
				return NkPhotoError::NK_PhotoError_Write_Failed;
			if (options.maxBytes == 0 ||
				uint64(size) + (options.exif.Empty() ? 0 : options.exif.Size() + 12) <= options.maxBytes) {
				NkVector<nk_uint8> buffer;
				InsertExif(bytes, size, options.exif, options.jpeg, buffer);
				memory::NkFree(bytes);
				const NkString temporary = path + ".tmp";
				if (!NkFile::WriteAllBytes(temporary.CStr(), buffer))
					return NkPhotoError::NK_PhotoError_Write_Failed;
				if (NkFile::Exists(path.CStr()))
					NkFile::Delete(path.CStr());
				if (!NkFile::Move(temporary.CStr(), path.CStr())) {
					NkFile::Delete(temporary.CStr());
					return NkPhotoError::NK_PhotoError_Write_Failed;
				}
				return NkPhotoError::NK_PhotoError_None;
			}
			memory::NkFree(bytes);
			if (options.jpeg && quality > 60) {
				quality -= 10;
				continue;
			}
			const int32 w = current.Width() * 4 / 5;
			const int32 h = current.Height() * 4 / 5;
			if (w < 16 || h < 16)
				return NkPhotoError::NK_PhotoError_Too_Large;
			NkImage reduced = current.Resize(w, h, NkResizeFilter::NK_ResizeFilter_Area);
			if (!reduced.IsValid())
				return NkPhotoError::NK_PhotoError_Write_Failed;
			current = traits::NkMove(reduced);
		}
		return NkPhotoError::NK_PhotoError_Too_Large;
	}

	// Tourne dans le sens horaire, puis retourne en miroir si demandé.
	NkImage NkPhotoOrient(const NkImage &source, int32 clockwise, bool mirror) noexcept {
		if (!source.IsValid() || source.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
			return NkImage();
		const int32 angle = ((clockwise % 360) + 360) % 360;
		const int32 w = source.Width();
		const int32 h = source.Height();
		const bool sideways = angle == 90 || angle == 270;
		const int32 ow = sideways ? h : w;
		const int32 oh = sideways ? w : h;
		NkImage output = NkImage::Alloc(ow, oh, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		if (!output.IsValid())
			return output;
		for (int32 y = 0; y < oh; ++y) {
			uint8 *row = output.RowPtr(y);
			for (int32 x = 0; x < ow; ++x) {
				const int32 ox = mirror ? ow - 1 - x : x;
				// Le pixel de la source qui vient se poser en (ox, y) après la rotation horaire.
				int32 sx = ox;
				int32 sy = y;
				if (angle == 90) {
					sx = y;
					sy = h - 1 - ox;
				} else if (angle == 180) {
					sx = w - 1 - ox;
					sy = h - 1 - y;
				} else if (angle == 270) {
					sx = w - 1 - y;
					sy = ox;
				}
				const uint8 *s = source.RowPtr(sy) + usize(sx) * 4;
				uint8 *d = row + usize(x) * 4;
				d[0] = s[0];
				d[1] = s[1];
				d[2] = s[2];
				d[3] = s[3];
			}
		}
		return output;
	}

	// Borne le rectangle, recadre, ramène à la taille voulue, puis découpe le disque si demandé.
	NkImage NkPhotoCrop(const NkImage &source, const NkPhotoCropRect &rect, uint32 outW, uint32 outH,
						bool round) noexcept {
		if (!source.IsValid() || source.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32 || outW == 0 ||
			outH == 0)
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
		NkImage cropped = source.Crop(x0, y0, x1 - x0, y1 - y0);
		if (!cropped.IsValid())
			return cropped;
		if (cropped.Width() != int32(outW) || cropped.Height() != int32(outH)) {
			const bool reduced = uint32(cropped.Width()) > outW;
			NkImage sized = cropped.Resize(int32(outW), int32(outH),
										   reduced ? NkResizeFilter::NK_ResizeFilter_Area
												   : NkResizeFilter::NK_ResizeFilter_Bilinear);
			if (!sized.IsValid())
				return sized;
			cropped = traits::NkMove(sized);
		}
		if (round) {
			const float32 cx = float32(outW) * 0.5f;
			const float32 cy = float32(outH) * 0.5f;
			const float32 radius = cx < cy ? cx : cy;
			for (uint32 y = 0; y < outH; ++y) {
				uint8 *row = cropped.RowPtr(int32(y));
				for (uint32 x = 0; x < outW; ++x) {
					const float32 dx = float32(x) + 0.5f - cx;
					const float32 dy = float32(y) + 0.5f - cy;
					const float32 distance = math::NkSqrt(dx * dx + dy * dy);
					float32 part = radius - distance + 0.5f;
					part = part < 0.f ? 0.f : (part > 1.f ? 1.f : part);
					row[x * 4 + 3] = ToByte(float32(row[x * 4 + 3]) * part);
				}
			}
		}
		return cropped;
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
