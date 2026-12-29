/**
 * @file main.cpp
 * @brief NKImageCodecTest — round-trip des codecs image NKImage, VÉRIFIÉ via ffmpeg.
 * @details Génère un motif synthétique (dégradé, damier fin, barres saturées, « texte »),
 *          l'encode dans chaque format, écrit les fichiers + la référence brute RGBA.
 *          Un script ffmpeg décode chaque sortie et calcule le PSNR (lossless attendu
 *          BIT-EXACT pour PNG/BMP/TGA/QOI/PPM).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Codecs/WEBP/NkWebPCodec.h" // (25/09) webp/lossy-refuse : on interroge LE CODEC
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NKMemory.h"

#include <cstdio>

using namespace nkentseu;

#include "TemoinsWebP.inc"

/// Empreinte FNV-1a des pixels, lus en RVBA (255 quand l'image n'a pas d'alpha).
static nkentseu::uint32 Empreinte(const NkImage &img) {
	nkentseu::uint32 v = 2166136261u;
	const int c = img.Channels();
	for (int y = 0; y < img.Height(); ++y) {
		const nk_uint8 *p = img.RowPtr(y);
		for (int x = 0; x < img.Width(); ++x, p += c)
			for (int k = 0; k < 4; ++k)
				v = (v ^ (k < c ? p[k] : 255u)) * 16777619u;
	}
	return v;
}

/// `--webp <liste>` : décode chaque fichier de la liste (un chemin par ligne) et écrit ses
/// pixels RVBA bruts à côté, `<chemin>.rvba`. Un script les compare à ceux de libwebp.
static int DecoderListe(const char *liste) {
	FILE *f = fopen(liste, "rb");
	if (!f)
		return 2;
	char ligne[1024];
	int lus = 0, refuses = 0;
	while (fgets(ligne, (int)sizeof(ligne), f)) {
		int n = 0;
		while (ligne[n] && ligne[n] != '\n' && ligne[n] != '\r')
			++n;
		ligne[n] = 0;
		if (n == 0)
			continue;
		NkImage img;
		img.Load(ligne, 4);
		char sortie[1100];
		snprintf(sortie, sizeof(sortie), "%s.rvba", ligne);
		remove(sortie);
		if (!img.IsValid()) {
			++refuses;
			printf("REFUS %s\n", ligne);
			continue;
		}
		FILE *s = fopen(sortie, "wb");
		if (s) {
			for (int y = 0; y < img.Height(); ++y)
				fwrite(img.RowPtr(y), 1, (size_t)img.Width() * 4, s);
			fclose(s);
		}
		++lus;
	}
	fclose(f);
	printf("webp : %d lus, %d refuses\n", lus, refuses);
	return 0;
}

int main(int argc, char **argv) {
	if (argc == 3 && argv[1][0] == '-' && argv[1][2] == 'w')
		return DecoderListe(argv[2]);
	const int W = 512, H = 512;

	// Motif synthétique déterministe (RGB24).
	NkImage img = NkImage::Alloc(W, H, NkImagePixelFormat::NK_ImagePixelFormat_RGB24);
	if (!img.IsValid()) {
		printf("[ERREUR] Alloc\n");
		return 1;
	}
	nk_uint8 *db = img.Pixels();
	const int st = img.Stride();
	for (int y = 0; y < H; ++y) {
		for (int x = 0; x < W; ++x) {
			nk_uint8 r = 0, g = 0, b = 0;
			if (y < H / 4) { // dégradé de gris
				r = g = b = (nk_uint8)(x * 255 / W);
			} else if (y < H / 2) { // damier fin 4 px
				r = g = b = (((x / 4) + (y / 4)) & 1) ? 255 : 0;
			} else if (y < 3 * H / 4) { // barres de couleur saturées
				const int bar = x * 8 / W;
				const nk_uint8 C[8][3] = {{255, 0, 0},	 {0, 255, 0},	{0, 0, 255},	 {255, 255, 0},
										  {0, 255, 255}, {255, 0, 255}, {255, 255, 255}, {0, 0, 0}};
				r = C[bar][0];
				g = C[bar][1];
				b = C[bar][2];
			} else { // « texte » : lignes fines
				const bool ink = (x % 6) < 2;
				r = ink ? 255 : 10;
				g = ink ? 255 : 20;
				b = ink ? 255 : 60;
			}
			nk_uint8 *p = db + (nk_size)y * st + x * 3;
			p[0] = r;
			p[1] = g;
			p[2] = b;
		}
	}

	// Référence brute RGB (pour ffmpeg -pix_fmt rgb24).
	{
		FILE *rf = fopen("ic_ref.rgb", "wb");
		if (rf) {
			for (int y = 0; y < H; ++y)
				fwrite(db + (nk_size)y * st, 1, (size_t)W * 3, rf);
			fclose(rf);
		}
	}

	// Encode chaque format via Save(extension) et via les Encode* directs.
	struct Fmt {
			const char *file;
			bool lossless;
	};

	const Fmt formats[] = {
		{"ic_out.png", true},  {"ic_out.bmp", true},  {"ic_out.tga", true},
		{"ic_out.qoi", true},  {"ic_out.ppm", true},  {"ic_out.gif", false},
		{"ic_out.hdr", false}, {"ic_out.webp", true}, {"ic_out.exr", false},
	};
	for (const Fmt &f : formats) {
		const bool ok = img.Save(f.file, 100);
		printf("  %-12s : %s%s\n", f.file, ok ? "ecrit" : "ECHEC SAVE", f.lossless ? "  (lossless attendu)" : "");
	}
	// ═══ webp — LES PIXELS DE LA BIBLIOTHEQUE DE REFERENCE, OU UN REFUS ═════════
	//
	// (12/12/2026) Le critere du 25/09 exigeait le REFUS de tout WebP avec pertes, en
	// attendant un vrai decodeur. Il existe : le critere est retourne, comme convenu.
	// Deux temoins tires de libwebp (pertes + transparence, et sans perte) doivent
	// rendre ses pixels au bit pres ; notre propre ecriture doit se relire a
	// l'identique ; un fichier abime reste REFUSE, jamais invente.
	int rouges = 0;
	{
		const NkImage p = NkWebPCodec::Decode(kWebpPertes, sizeof(kWebpPertes));
		const NkImage s = NkWebPCodec::Decode(kWebpSansPerte, sizeof(kWebpSansPerte));
		NkImage g;
		g.LoadFromMemory(kWebpPertes, sizeof(kWebpPertes));
		const bool okP = p.IsValid() && p.Channels() == 4 && Empreinte(p) == kWebpPertesEmpreinte;
		const bool okS = s.IsValid() && s.Channels() == 4 && Empreinte(s) == kWebpSansPerteEmpreinte;
		const bool okG = g.IsValid() && Empreinte(g) == kWebpPertesEmpreinte;
		printf("  webp/pertes-et-transparence : %s\n", okP ? "VERT" : "ROUGE");
		printf("  webp/sans-perte             : %s\n", okS ? "VERT" : "ROUGE");
		printf("  webp/chargeur-general       : %s\n", okG ? "VERT" : "ROUGE");

		NkImage relu;
		relu.Load("ic_out.webp");
		const bool okR = relu.IsValid() && Empreinte(relu) == Empreinte(img);
		printf("  webp/aller-retour           : %s\n", okR ? "VERT" : "ROUGE");

		// Coupe a chaque longueur possible : jamais un plantage, jamais une image fausse.
		// (La fin d'un flux peut porter un octet de remplissage : les deux derniers sont libres.)
		int inventees = 0;
		for (int n = 0; n + 2 < (int)sizeof(kWebpPertes); ++n)
			if (NkWebPCodec::Decode(kWebpPertes, (nkentseu::usize)n).IsValid())
				++inventees;
		for (int n = 0; n + 2 < (int)sizeof(kWebpSansPerte); ++n)
			if (NkWebPCodec::Decode(kWebpSansPerte, (nkentseu::usize)n).IsValid())
				++inventees;
		printf("  webp/tronque-refuse         : %s (%d image(s) inventee(s))\n", inventees ? "ROUGE" : "VERT",
			   inventees);
		rouges += (okP ? 0 : 1) + (okS ? 0 : 1) + (okG ? 0 : 1) + (okR ? 0 : 1) + (inventees ? 1 : 0);
	}
	{
		// Un RIFF/WEBP minimal portant UN chunk `VP8 ` : exactement la forme du
		// fichier de Rodolf (ni VP8L, ni alpha, ni animation). Fabrique ici plutot
		// que lu sur le disque -- un banc qui depend d'un fichier du poste de
		// quelqu'un n'est pas un banc.
		nkentseu::uint8 buf[32] = {};
		buf[0] = 'R';
		buf[1] = 'I';
		buf[2] = 'F';
		buf[3] = 'F';
		buf[4] = 24;
		buf[8] = 'W';
		buf[9] = 'E';
		buf[10] = 'B';
		buf[11] = 'P';
		buf[12] = 'V';
		buf[13] = 'P';
		buf[14] = '8';
		buf[15] = ' ';
		buf[16] = 12;
		// En-tete de key frame VP8 : bit 0 a 0, signature 9D 01 2A, puis 16 x 16.
		// C'est ce que l'ancienne version lisait pour fabriquer son gris.
		buf[23] = 0x9D;
		buf[24] = 0x01;
		buf[25] = 0x2A;
		buf[26] = 16;
		buf[28] = 16;
		// ⚠️ ON APPELLE LE CODEC DIRECTEMENT, ET LA PREMIERE VERSION NE LE
		//    FAISAIT PAS. Elle passait par `NkImage::LoadFromMemory` -- et elle est
		//    restee VERTE sous mutation : avec le gris 128 REMIS, le critere ne
		//    rougissait pas. Le refus venait d'ailleurs (le repartiteur generique),
		//    pas de `DecodeVP8`. *Un critere qui ne refute pas sa propre mutation
		//    est une decoration.* On interroge donc le codec lui-meme.
		const nkentseu::NkImage lossy = nkentseu::NkWebPCodec::Decode(buf, sizeof(buf));
		const bool refuse = !lossy.IsValid();
		printf("  webp/vide-refuse            : %s (un en-tete sans image ; l'ancien codec rendait un gris 128 "
			   "de la bonne taille)\n",
			   refuse ? "VERT" : "ROUGE - le codec INVENTE une image");
		if (!refuse || rouges)
			return 1;
	}

	printf("[CODECTEST] reference ic_ref.rgb (%dx%d rgb24). Verifier avec ffmpeg (PSNR).\n", W, H);
	return 0;
}
