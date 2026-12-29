// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_texture_bake.cpp — banc du FORMAT D'ACTIF texture (.nktex)
//
// Deux choses dans ce fichier, et dans cet ordre :
//
//   ETAPE 0 — LA MESURE. Ce que coute AUJOURD'HUI le decodage PNG/JPEG au
//   chargement d'un jeu de textures reel du depot. C'est ce chiffre — et lui
//   seul — qui justifie ou non le format d'actif.
//
//   ETAPE 1 — LES TEMOINS DU FORMAT. Aller-retour au bit pres, mipmaps
//   verifiees comme des reductions 2x, additivite (un champ inconnu se relit et
//   se reemet intact), refus dit sur un en-tete tronque, et le GAIN chiffre.
//
// Regle du depot : un instrument neuf se calibre par un CONTROLE POSITIF avant
// qu'on croie son chiffre. Le chronometre est donc verifie contre une duree
// connue (sommeil) ET contre une duree nulle, avant toute mesure de decodage.
// =============================================================================
#include "NKImage/NKImage.h"
#include "NKImage/Core/NkTextureOven.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"
#include "NKTime/NkChrono.h"

#include <cstdio>
#include <cstring>
#include <utility>

using namespace nkentseu;

namespace {

	int g_failures = 0;

	void Verdict(const char *name, bool ok, const char *detail) {
		std::printf("[%s] %-46s %s\n", ok ? "VERT " : "ROUGE", name, detail);
		if (!ok)
			++g_failures;
	}

	// Taille d'un fichier sur disque, sans dependre de NKFileSystem.
	long long SizeFile(const char *path) {
		std::FILE *f = std::fopen(path, "rb");
		if (!f)
			return -1;
		std::fseek(f, 0, SEEK_END);
		long long n = std::ftell(f);
		std::fclose(f);
		return n;
	}

	bool WriteFile(const char *path, const nk_uint8 *data, nk_size n) {
		std::FILE *f = std::fopen(path, "wb");
		if (!f)
			return false;
		const bool ok = (std::fwrite(data, 1, n, f) == n);
		std::fclose(f);
		return ok;
	}

	bool ReadFile(const char *path, NkVector<nk_uint8> &out) {
		std::FILE *f = std::fopen(path, "rb");
		if (!f)
			return false;
		std::fseek(f, 0, SEEK_END);
		const long n = std::ftell(f);
		std::fseek(f, 0, SEEK_SET);
		out.Clear();
		out.Resize(nk_size(n));
		const bool ok = (std::fread(out.Data(), 1, nk_size(n), f) == nk_size(n));
		std::fclose(f);
		return ok;
	}

	// =========================================================================
	// CONTROLE POSITIF DU CHRONOMETRE
	//
	// Deux bornes, dans les deux sens :
	//   - une duree CONNUE (200 ms de sommeil) doit se lire dans [150, 300] ms.
	//     Un chrono bloque a zero, ou dont l'unite est fausse d'un facteur 1000,
	//     rougit ici.
	//   - une duree NULLE (bloc vide) doit se lire sous 1 ms. Un chrono qui rend
	//     toujours la meme grande valeur rougit ici.
	// =========================================================================
	void PositiveTimingControl() {
		NkChrono::BeginPreciseTiming();

		NkChrono c;
		NkChrono::SleepMilliseconds(200);
		const float64 msKnown = c.Elapsed().ToMilliseconds();

		NkChrono c2;
		const float64 msZero = c2.Elapsed().ToMilliseconds();

		NkChrono::EndPreciseTiming();

		char d[160];
		std::snprintf(d, sizeof(d), "sommeil 200 ms lu %.2f ms (attendu 150..300)", msKnown);
		Verdict("chrono / controle positif (duree connue)", msKnown >= 150.0 && msKnown <= 300.0, d);

		std::snprintf(d, sizeof(d), "bloc vide lu %.4f ms (attendu < 1)", msZero);
		Verdict("chrono / controle nul (duree nulle)", msZero >= 0.0 && msZero < 1.0, d);
	}

	// =========================================================================
	// ETAPE 0 — le cout actuel
	// =========================================================================
	struct Batch {
			const char *name;
			const char *files[8];
	};

	struct Summary {
			long long bytesOnDisk = 0;
			float64 ms = 0.0;
			long long bytesRam = 0;
			int fileCount = 0;
	};

	// Un jeu de textures est mesure ENTIER : c'est ainsi qu'un materiau se
	// charge (albedo + normale + metallique + rugosite + occlusion).
	Summary MeasureBatch(const Batch &batch) {
		Summary b;
		long long bytesWithMips = 0;
		int nbMissing = 0;

		std::printf("\n--- lot « %s » ---\n", batch.name);
		for (int i = 0; i < 8 && batch.files[i]; ++i) {
			const char *path = batch.files[i];
			const long long size = SizeFile(path);
			if (size < 0) {
				std::printf("    (absent) %s\n", path);
				++nbMissing;
				continue;
			}

			NkImage img;
			NkChrono c;
			const bool ok = img.Load(path);
			const float64 ms = c.Elapsed().ToMilliseconds();

			if (!ok || !img.IsValid()) {
				std::printf("    (echec decodage) %s\n", path);
				++nbMissing;
				continue;
			}

			const long long raw =
				(long long)img.Width() * (long long)img.Height() * (long long)BytesPerPixelOf(img.Format());
			// Chaine de mips complete = 1 + 1/4 + 1/16 + ... ≈ 4/3 du niveau 0.
			bytesWithMips += raw + raw / 3;

			b.bytesOnDisk += size;
			b.bytesRam += raw;
			b.ms += ms;
			++b.fileCount;

			std::printf("    %-52s %5dx%-5d %2d o/px  %7.2f Mo disque  %7.2f ms\n", path, img.Width(), img.Height(),
						(int)BytesPerPixelOf(img.Format()), (float64)size / 1048576.0, ms);
		}

		std::printf("  => %d fichier(s), %d absent(s)\n", b.fileCount, nbMissing);
		std::printf("  => DISQUE lu      : %8.2f Mo\n", (float64)b.bytesOnDisk / 1048576.0);
		std::printf("  => DECODAGE       : %8.2f ms\n", b.ms);
		std::printf("  => RAM mip 0      : %8.2f Mo\n", (float64)b.bytesRam / 1048576.0);
		std::printf("  => VRAM + mips    : %8.2f Mo  (mip 0 x 4/3)\n", (float64)bytesWithMips / 1048576.0);
		return b;
	}

	// =========================================================================
	// ETAPE 1 — le four : `NkTextureOven`, la SEULE implementation.
	//
	// Le banc n'a pas sa copie du four : il appelle celui que l'outil de
	// production appelle. Un four ecrit deux fois diverge au premier correctif,
	// et c'est alors le banc qui ment.
	// =========================================================================
	bool Bake(const NkImage &source, bool srgb, bool withMips, NkVector<nk_uint8> &payload, NkString *err) {
		NkTexOvenSettings r;
		r.sRGB = srgb;
		r.generateMips = withMips;
		return NkTextureOven::Bake(source, r, payload, err);
	}

	// -------------------------------------------------------------------------
	// Une image de reference deterministe : degrades croises + damier, pour que
	// la reduction 2x ait quelque chose a moyenner (une image plate passerait
	// n'importe quel filtre, y compris un filtre faux).
	// -------------------------------------------------------------------------
	NkImage ImageReference(int32 w, int32 h) {
		NkImage img = NkImage::Alloc(w, h, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
		if (!img.IsValid())
			return img;
		for (int32 y = 0; y < h; ++y) {
			uint8 *r = img.RowPtr(y);
			for (int32 x = 0; x < w; ++x) {
				uint8 *p = r + usize(x) * 4;
				p[0] = uint8((x * 255) / (w - 1));
				p[1] = uint8((y * 255) / (h - 1));
				p[2] = uint8(((x ^ y) & 0x0F) * 17);
				p[3] = uint8(255 - ((x + y) & 0x3F));
			}
		}
		return img;
	}

	// =========================================================================
	// TEMOIN 1 — aller-retour : les pixels du niveau 0 sont IDENTIQUES AU BIT
	// a ceux du decodage direct du PNG.
	// =========================================================================
	void CheckRoundTrip() {
		const char *pngRef = "Build/nktex_reference.png";
		const char *active = "Build/nktex_reference.nktexp";

		NkImage ref = ImageReference(64, 48);
		if (!ref.IsValid() || !ref.SavePNG(pngRef)) {
			Verdict("aller-retour / preparation", false, "impossible d'ecrire l'image de reference");
			return;
		}

		// Chemin A : le decodage direct, celui d'aujourd'hui.
		NkImage direct;
		if (!direct.Load(pngRef)) {
			Verdict("aller-retour / preparation", false, "relecture PNG impossible");
			return;
		}

		// Chemin B : le four, puis la lecture de l'actif.
		NkVector<nk_uint8> payload;
		NkString err;
		if (!Bake(direct, /*srgb*/ true, /*withMips*/ true, payload, &err)) {
			Verdict("aller-retour / cuisson", false, err.CStr());
			return;
		}
		if (!WriteFile(active, payload.Data(), payload.Size())) {
			Verdict("aller-retour / ecriture", false, "ecriture de l'actif impossible");
			return;
		}
		NkVector<nk_uint8> reread;
		if (!ReadFile(active, reread)) {
			Verdict("aller-retour / lecture", false, "relecture de l'actif impossible");
			return;
		}
		NkTexView view;
		if (!NkTexturePayload::Decode(reread.Data(), reread.Size(), view, &err)) {
			Verdict("aller-retour / decodage", false, err.CStr());
			return;
		}

		char d[220];

		const bool dims = (view.width == nk_uint32(direct.Width()) && view.height == nk_uint32(direct.Height()) &&
						   view.formatCode == nk_uint32(NKTEXFMT_RGBA8_SRGB) && view.IsSrgb());
		std::snprintf(d, sizeof(d), "%ux%u format=%s srgb=%d", view.width, view.height,
					  NkTexFormatName(view.formatCode), view.IsSrgb() ? 1 : 0);
		Verdict("aller-retour / en-tete relu", dims, d);

		// Les pixels du niveau 0, octet par octet.
		const nk_size step = nk_size(direct.Width()) * nk_size(BytesPerPixelOf(direct.Format()));
		nk_uint64 different = 0;
		if (view.levels.Size() > 0 && view.levels[0].data) {
			for (int32 y = 0; y < direct.Height(); ++y) {
				const nk_uint8 *a = direct.RowPtr(y);
				const nk_uint8 *b = view.levels[0].data + nk_size(y) * nk_size(view.levels[0].rowPitch);
				for (nk_size k = 0; k < step; ++k)
					if (a[k] != b[k])
						++different;
			}
		} else {
			different = 1;
		}
		std::snprintf(d, sizeof(d), "%llu octet(s) different(s) sur %llu (attendu 0 — au BIT)",
					  (unsigned long long)different,
					  (unsigned long long)(nk_uint64(step) * nk_uint64(direct.Height())));
		Verdict("aller-retour / pixels du niveau 0 au bit", different == 0, d);
	}

	// =========================================================================
	// TEMOIN 2 — les mipmaps : compte attendu, et chaque niveau EST la moyenne
	// des blocs 2x2 du precedent.
	// =========================================================================
	void CheckMipmaps() {
		const int32 W = 64, H = 48;
		NkImage ref = ImageReference(W, H);
		NkVector<nk_uint8> payload;
		NkString err;
		if (!ref.IsValid() || !Bake(ref, true, true, payload, &err)) {
			Verdict("mipmaps / cuisson", false, err.CStr());
			return;
		}
		NkTexView view;
		if (!NkTexturePayload::Decode(payload.Data(), payload.Size(), view, &err)) {
			Verdict("mipmaps / decodage", false, err.CStr());
			return;
		}

		char d[220];

		// ── Le COMPTE attendu : 64x48 -> 32x24 -> 16x12 -> 8x6 -> 4x3 -> 2x1
		//    -> 1x1, soit 7 niveaux.
		const nk_uint32 expected = NkTexturePayload::CountFullMips(nk_uint32(W), nk_uint32(H));
		std::snprintf(d, sizeof(d), "%u niveaux, attendu %u pour %dx%d", view.mipCount, expected, W, H);
		Verdict("mipmaps / compte de niveaux", view.mipCount == expected && view.levels.Size() == nk_size(expected), d);
		if (view.levels.Size() != nk_size(expected))
			return;

		// ── Chaque niveau est-il la reduction 2x du precedent ? On recalcule la
		//    moyenne des blocs 2x2 et on exige l'egalite exacte : l'arrondi est
		//    deterministe, il n'y a pas de flottant, donc epsilon = 0.
		nk_uint64 gapMax = 0;
		nk_uint64 components = 0;
		for (nk_size l = 1; l < view.levels.Size(); ++l) {
			const NkTexLevelView &prev = view.levels[l - 1];
			const NkTexLevelView &cur = view.levels[l];

			const nk_uint32 wExpected = (prev.width > 1u) ? (prev.width / 2u) : 1u;
			const nk_uint32 hExpected = (prev.height > 1u) ? (prev.height / 2u) : 1u;
			if (cur.width != wExpected || cur.height != hExpected) {
				std::snprintf(d, sizeof(d), "niveau %llu : %ux%u, attendu %ux%u", (unsigned long long)l, cur.width,
							  cur.height, wExpected, hExpected);
				Verdict("mipmaps / dimension d'un niveau", false, d);
				return;
			}

			for (nk_uint32 y = 0; y < cur.height; ++y) {
				const nk_uint32 y0 = (prev.height > 1u) ? (y * 2u) : 0u;
				const nk_uint32 y1 = (y0 + 1u < prev.height) ? (y0 + 1u) : y0;
				for (nk_uint32 x = 0; x < cur.width; ++x) {
					const nk_uint32 x0 = (prev.width > 1u) ? (x * 2u) : 0u;
					const nk_uint32 x1 = (x0 + 1u < prev.width) ? (x0 + 1u) : x0;
					for (nk_uint32 k = 0; k < 4u; ++k) {
						const nk_uint32 a = prev.data[y0 * prev.rowPitch + x0 * 4u + k];
						const nk_uint32 b = prev.data[y0 * prev.rowPitch + x1 * 4u + k];
						const nk_uint32 c = prev.data[y1 * prev.rowPitch + x0 * 4u + k];
						const nk_uint32 e = prev.data[y1 * prev.rowPitch + x1 * 4u + k];
						const nk_uint32 average = (a + b + c + e + 2u) / 4u;
						const nk_uint32 lu = cur.data[y * cur.rowPitch + x * 4u + k];
						const nk_uint64 gap = (lu > average) ? (lu - average) : (average - lu);
						if (gap > gapMax)
							gapMax = gap;
						++components;
					}
				}
			}
		}
		std::snprintf(d, sizeof(d), "ecart max %llu sur %llu composantes (attendu 0)", (unsigned long long)gapMax,
					  (unsigned long long)components);
		Verdict("mipmaps / chaque niveau = moyenne des blocs 2x2", gapMax == 0 && components > 0, d);

		// ── Le drapeau doit DIRE que les mips sont dans le fichier.
		Verdict("mipmaps / drapeau MIPS_PRECALCULES pose", (view.flags & nk_uint32(NKTEXFLAG_PRECOMPUTED_MIPS)) != 0u,
				"le fichier annonce porter ses niveaux");
	}

	// =========================================================================
	// TEMOIN 3 — ADDITIVITE : un champ que cette version ne comprend pas se
	// relit et se REEMET INTACT. Sans ce temoin, le format n'est additif que
	// sur le papier.
	// =========================================================================
	void CheckAdditivity() {
		NkImage ref = ImageReference(16, 16);
		NkVector<nk_uint8> v1;
		NkString err;
		if (!Bake(ref, false, false, v1, &err)) {
			Verdict("additivite / cuisson", false, err.CStr());
			return;
		}

		const nk_uint8 kQueue[8] = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03, 0x04};

		NkTexView viewV1;
		if (!NkTexturePayload::Decode(v1.Data(), v1.Size(), viewV1, &err)) {
			Verdict("additivite / decodage v1", false, err.CStr());
			return;
		}

		// Ce qu'ecrirait une version FUTURE : huit octets de plus dans
		// l'en-tete, `headerSize` qui les annonce, et les offsets decales.
		NkTexBakeSettings annealing;
		annealing.formatCode = viewV1.formatCode;
		annealing.width = viewV1.width;
		annealing.height = viewV1.height;
		annealing.depth = viewV1.depth;
		annealing.arrayLayers = viewV1.arrayLayers;
		annealing.flags = viewV1.flags;
		annealing.addressMode = viewV1.addressMode;
		annealing.filterMode = viewV1.filterMode;
		annealing.rowAlignment = viewV1.rowAlignment;
		for (int i = 0; i < 8; ++i)
			annealing.unknownHeader.PushBack(kQueue[i]);
		for (nk_size i = 0; i < viewV1.levels.Size(); ++i) {
			NkTexSourceLevel n;
			n.width = viewV1.levels[i].width;
			n.height = viewV1.levels[i].height;
			n.depth = viewV1.levels[i].depth;
			n.rowPitch = viewV1.levels[i].rowPitch;
			n.data = viewV1.levels[i].data;
			n.size = viewV1.levels[i].size;
			annealing.levels.PushBack(n);
		}

		NkVector<nk_uint8> withQueue;
		if (!NkTexturePayload::Encode(annealing, withQueue, &err)) {
			Verdict("additivite / reencodage", false, err.CStr());
			return;
		}

		// Le lecteur v1 doit LIRE ce fichier — pas le refuser.
		NkTexView view2;
		if (!NkTexturePayload::Decode(withQueue.Data(), withQueue.Size(), view2, &err)) {
			Verdict("additivite / un lecteur v1 lit un en-tete plus long", false, err.CStr());
			return;
		}

		char d[220];
		bool queueIntact = (view2.unknownHeader.Size() == 8u);
		for (nk_size i = 0; queueIntact && i < 8u; ++i)
			queueIntact = (view2.unknownHeader[i] == kQueue[i]);
		std::snprintf(d, sizeof(d), "%llu octet(s) inconnus rendus, %s", (unsigned long long)view2.unknownHeader.Size(),
					  queueIntact ? "identiques" : "ALTERES");
		Verdict("additivite / champ inconnu relu intact", queueIntact, d);

		nk_uint64 diff = 0;
		if (view2.levels.Size() == viewV1.levels.Size() && view2.levels.Size() > 0) {
			for (nk_uint32 k = 0; k < view2.levels[0].size; ++k)
				if (view2.levels[0].data[k] != viewV1.levels[0].data[k])
					++diff;
		} else {
			diff = 1;
		}
		std::snprintf(d, sizeof(d), "%llu octet(s) different(s) apres le detour", (unsigned long long)diff);
		Verdict("additivite / pixels intacts apres reemission", diff == 0, d);
	}

	// =========================================================================
	// TEMOIN 4 — un en-tete abime se REFUSE en le disant, il ne plante pas.
	// =========================================================================
	void CheckReject() {
		NkImage ref = ImageReference(16, 16);
		NkVector<nk_uint8> good;
		NkString err;
		if (!Bake(ref, false, true, good, &err)) {
			Verdict("refus / cuisson", false, err.CStr());
			return;
		}

		char d[260];
		NkTexView view;

		// (a) tronque au milieu de l'en-tete
		{
			NkString e;
			const bool ok = NkTexturePayload::Decode(good.Data(), 20u, view, &e);
			std::snprintf(d, sizeof(d), "refuse=%d, raison dite : « %s »", ok ? 0 : 1, e.CStr());
			Verdict("refus / en-tete tronque", !ok && e.Length() > 0, d);
		}

		// (b) magie abimee
		{
			NkVector<nk_uint8> damaged;
			damaged.Resize(good.Size());
			memcpy(damaged.Data(), good.Data(), good.Size());
			damaged[2] = nk_uint8('X');
			NkString e;
			const bool ok = NkTexturePayload::Decode(damaged.Data(), damaged.Size(), view, &e);
			std::snprintf(d, sizeof(d), "refuse=%d, raison dite : « %s »", ok ? 0 : 1, e.CStr());
			Verdict("refus / magie abimee", !ok && e.Length() > 0, d);
		}

		// (c) fichier coupe apres l'en-tete : les niveaux debordent
		{
			NkString e;
			const nk_size cut = nk_size(kNkTexHeaderSizeV1) + 40u;
			const bool ok = (cut < good.Size()) ? NkTexturePayload::Decode(good.Data(), cut, view, &e) : true;
			std::snprintf(d, sizeof(d), "refuse=%d, raison dite : « %s »", ok ? 0 : 1, e.CStr());
			Verdict("refus / donnees tronquees", !ok && e.Length() > 0, d);
		}

		// (d) CONTRE-EPREUVE : un payload sain doit TOUJOURS passer. Sans elle,
		//     un decodeur qui refuse tout ferait verdir les trois lignes
		//     ci-dessus sans rien prouver.
		{
			NkString e;
			const bool ok = NkTexturePayload::Decode(good.Data(), good.Size(), view, &e);
			std::snprintf(d, sizeof(d), "accepte=%d (le refus n'est donc pas systematique)", ok ? 1 : 0);
			Verdict("refus / contre-epreuve : un payload sain est ACCEPTE", ok, d);
		}
	}

	// =========================================================================
	// TEMOIN 5 — LE GAIN, CHIFFRE. Sur les MEMES fichiers que l'etape 0 :
	// decodage PNG/JPEG d'un cote, lecture de l'actif cuit de l'autre.
	// =========================================================================
	void CheckGain(const Batch &batch, const Summary &before) {
		if (before.fileCount == 0) {
			Verdict("gain / lot mesurable", false, "aucun fichier lu a l'etape 0");
			return;
		}

		// ── Cuisson : le travail que l'on DEPLACE, paye une seule fois ──
		NkVector<NkString> active;
		long long bytesActive = 0;
		float64 msBake = 0.0;
		for (int i = 0; i < 8 && batch.files[i]; ++i) {
			NkImage img;
			if (!img.Load(batch.files[i]))
				continue;
			NkVector<nk_uint8> payload;
			NkString err;
			NkChrono c;
			const bool ok = Bake(img, true, true, payload, &err);
			msBake += c.Elapsed().ToMilliseconds();
			if (!ok) {
				std::printf("    (cuisson refusee) %s : %s\n", batch.files[i], err.CStr());
				continue;
			}
			NkString output = NkString::Fmtf("Build/nktex_gain_%d.nktexp", i);
			if (!WriteFile(output.CStr(), payload.Data(), payload.Size()))
				continue;
			bytesActive += (long long)payload.Size();
			active.PushBack(std::move(output));
		}

		// ── Chargement : lecture + analyse, SANS AUCUN DECODAGE ──
		float64 msAfter = 0.0;
		long long bytesPixels = 0;
		nk_uint32 levels = 0;
		bool allRead = (active.Size() > 0);
		for (nk_size i = 0; i < active.Size(); ++i) {
			NkVector<nk_uint8> raw;
			NkString err;
			NkChrono c;
			const bool ok = ReadFile(active[i].CStr(), raw);
			NkTexView view;
			const bool ok2 = ok && NkTexturePayload::Decode(raw.Data(), raw.Size(), view, &err);
			msAfter += c.Elapsed().ToMilliseconds();
			if (!ok2) {
				allRead = false;
				continue;
			}
			bytesPixels += (long long)NkTexturePayload::PixelBytes(view);
			levels += view.mipCount;
		}

		std::printf("\n  == GAIN sur « %s » ==\n", batch.name);
		std::printf("     AVANT (decodage PNG/JPEG)    : %8.2f ms   %7.2f Mo lus\n", before.ms,
					(float64)before.bytesOnDisk / 1048576.0);
		std::printf("     APRES (lecture de l'actif)   : %8.2f ms   %7.2f Mo lus   %u niveaux, %.2f Mo de pixels\n",
					msAfter, (float64)bytesActive / 1048576.0, levels, (float64)bytesPixels / 1048576.0);
		std::printf("     cuisson (payee UNE fois)     : %8.2f ms\n", msBake);
		if (msAfter > 0.0)
			std::printf("     rapport de temps             : x%.1f\n", before.ms / msAfter);

		char d[260];
		std::snprintf(d, sizeof(d), "%.2f ms -> %.2f ms (x%.1f), disque %.1f -> %.1f Mo", before.ms, msAfter,
					  msAfter > 0.0 ? before.ms / msAfter : 0.0, (float64)before.bytesOnDisk / 1048576.0,
					  (float64)bytesActive / 1048576.0);
		// Le seuil est bas EXPRES : un facteur 2 ne se discute pas, alors qu'un
		// banc qui exigerait le facteur mesure aujourd'hui rougirait sur une
		// machine plus lente sans qu'aucune ligne de code n'ait change.
		Verdict("gain / le chargement est au moins 2x plus rapide",
				allRead && msAfter > 0.0 && before.ms > 2.0 * msAfter, d);

		// Ce que le format NE gagne PAS : la place sur disque. Un PNG est
		// compresse, l'actif ne l'est pas encore. On le DIT, plutot que de le
		// laisser decouvrir.
		std::printf("     [DIT  ] l'actif brut pese %.1f Mo contre %.1f Mo de PNG/JPEG — la compression par blocs\n"
					"             est le PALIER SUIVANT, non livre (le RHI ne sait pas televerser un format bloc).\n",
					(float64)bytesActive / 1048576.0, (float64)before.bytesOnDisk / 1048576.0);
	}

} // namespace

int main() {
	std::printf("=============================================================\n");
	std::printf(" ETAPE 0 — cout ACTUEL du decodage image au chargement\n");
	std::printf("=============================================================\n\n");

	PositiveTimingControl();

	// Le seul PNG que charge reellement `renderdemo --demo=2` aujourd'hui.
	static const Batch batchDemo2 = {"renderdemo --demo=2 (scene reelle d'aujourd'hui)",
									 {"Resources/NKRenderer/Textures/Defaults/test_pattern.png", nullptr}};

	// Un materiau PBR complet du depot — ce que charge une scene du moteur des
	// qu'elle porte un vrai materiau (et ce que NKCraft importe).
	static const Batch batchPBR = {
		"materiau PBR rusted_iron (5 cartes)",
		{"Resources/Textures/PBR/rusted_iron/albedo.png", "Resources/Textures/PBR/rusted_iron/normal.png",
		 "Resources/Textures/PBR/rusted_iron/metallic.png", "Resources/Textures/PBR/rusted_iron/roughness.png",
		 "Resources/Textures/PBR/rusted_iron/ao.png", nullptr}};

	// Un modele importe complet, PNG + JPEG melanges.
	static const Batch templateBatch = {
		"modele backpack (5 cartes, PNG + JPEG)",
		{"Resources/Models/backpack/diffuse.jpg", "Resources/Models/backpack/normal.png",
		 "Resources/Models/backpack/specular.jpg", "Resources/Models/backpack/roughness.jpg",
		 "Resources/Models/backpack/ao.jpg", nullptr}};

	MeasureBatch(batchDemo2);
	const Summary beforePBR = MeasureBatch(batchPBR);
	MeasureBatch(templateBatch);

	std::printf("\n=============================================================\n");
	std::printf(" ETAPE 1 — temoins du format d'actif .nktex\n");
	std::printf("=============================================================\n\n");

	CheckRoundTrip();
	CheckMipmaps();
	CheckAdditivity();
	CheckReject();
	CheckGain(batchPBR, beforePBR);

	std::printf("\n=============================================================\n");
	std::printf(" %s\n", g_failures == 0 ? "TOUT VERT." : "ROUGE — voir les lignes ci-dessus.");
	std::printf("=============================================================\n");
	return g_failures == 0 ? 0 : 1;
}
