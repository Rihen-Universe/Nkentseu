/**
 * @file main.cpp
 * @brief NkTexBake — LE FOUR
 * @details Prend une image (PNG, JPEG, BMP, TGA, HDR, QOI, WebP…) et produit un actif
 *          `.nktex` : pixels DEJA dans la disposition que le GPU accepte, mipmaps
 *          precalculees, en-tete decrivant format, dimensions, espace colorimetrique et
 *          mode d'adressage. Le moteur le televerse alors sans decoder quoi que ce soit.
 *
 *            NkTexBake <entree> [-o sortie.nktex] [--nom /Textures/Bois]
 *                      [--usage couleur|donnee] [--cible <plateforme>]
 *                      [--sans-mips] [--adressage repeat|clamp|mirror]
 *
 *          `--usage` est le reglage qui compte, et il n'a rien d'esthetique : une carte
 *          de COULEUR (albedo, emission) s'echantillonne en sRGB, une DONNEE (normale,
 *          rugosite, metallique, occlusion) doit rester lineaire — la deliner l'abime.
 *          Par defaut on devine depuis le nom du fichier, et on DIT ce qu'on a devine.
 *
 *          ⚠️ `--cible` : ce que chaque plateforme accepterait, et ce que ce four sait
 *          faire aujourd'hui, ne sont pas la meme chose. Voir `--cible aide`.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Core/NkTextureOven.h"
#include "NKImage/Core/NkBlockCompress.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKSerialization/Asset/NkTextureAssetFormat.h"

#include <cstdio>
#include <cstring>

using namespace nkentseu;

namespace {

	// -------------------------------------------------------------------------
	// Ce que les cibles accepteraient, et ce que ce four livre.
	//
	// La colonne « accepte » est MESUREE dans le depot, pas devinee :
	//   - `NkDeviceCaps::textureCompressionBC` est mis a `true` en dur par
	//     NkDirectX11Device.cpp:1747 et NkDirectX12Device.cpp:3011, interroge
	//     par NkOpenglDevice.cpp:1230-1232 et par NkVulkanDevice.cpp:2470 ;
	//   - `textureCompressionETC2` et `textureCompressionASTC` ne sont
	//     renseignes QUE par le dorsal Vulkan (NkVulkanDevice.cpp:2471-2472).
	//     Aucun autre dorsal ne les annonce.
	//
	// La colonne « livre » est la meme partout, et c'est le point du lot : le
	// palier 1 donne le gain de DECODAGE (brut + mipmaps) ; la compression par
	// blocs donnera le gain de VRAM et n'est pas faite — `NkFormatBytesPerPixel`
	// rend 0 pour tous les formats par blocs, donc le RHI ne sait pas encore
	// televerser un seul d'entre eux.
	// -------------------------------------------------------------------------
	struct Target {
			const char *name;
			const char *wouldAccept;
			const char *pourquoi;
	};

	const Target kTargets[] = {
		{"windows", "BC (BC1/BC3/BC5/BC7)", "DX11 et DX12 annoncent textureCompressionBC = true en dur"},
		{"linux", "BC si le pilote l'annonce", "OpenGL interroge l'extension, Vulkan interroge la fonctionnalite"},
		{"macos", "BC si Vulkan/MoltenVK l'annonce", "aucun dorsal du depot n'annonce ASTC hors Vulkan"},
		{"android", "ASTC / ETC2", "renseignes uniquement par le dorsal Vulkan"},
		{"ios", "ASTC si Vulkan l'annonce", "le dorsal Metal ne renseigne aucune de ces trois capacites"},
		{"web", "ETC2 / BC selon l'extension WebGL", "aucun dorsal du depot ne l'annonce"},
		{"harmonyos", "ASTC / ETC2 si Vulkan l'annonce", "meme dorsal que Android"},
	};

	void PrintTargets() {
		std::printf("Cibles connues (les noms sont ceux de `jenga build --platform`) :\n\n");
		std::printf("  %-12s %-34s %s\n", "cible", "accepterait (mesure)", "d'ou vient la mesure");
		for (const Target &c : kTargets)
			std::printf("  %-12s %-34s %s\n", c.name, c.wouldAccept, c.pourquoi);
		std::printf("\n  CE QUE CE FOUR LIVRE, pour TOUTES les cibles : pixels bruts au format du\n"
					// clang-format off
					"  GPU + mipmaps precalculees. C'est le gain de DECODAGE, entier.\n"
					"  CE QU'IL NE FAIT PAS : la compression par blocs. Elle donnerait le gain de\n"
					"  VRAM, et elle n'est pas un travail de format mais un travail de RHI :\n"
					"  `NkFormatBytesPerPixel` rend 0 pour BC, ETC2 et ASTC, donc le pas de ligne\n"
					"  et la taille de televersement seraient nuls dans les quatre dorsaux.\n"
					"  Les codes sont deja reserves dans le format : le jour ou le RHI saura les\n"
					"  televerser, un actif ecrit aujourd'hui n'aura pas a changer de version.\n");
		// clang-format on
	}

	bool Contains(const char *s, const char *pattern) {
		return s && pattern && std::strstr(s, pattern) != nullptr;
	}

	// Devine l'usage depuis le nom du fichier — et le DIT, parce qu'une
	// supposition silencieuse sur l'espace colorimetrique produit des normales
	// delinees que personne ne relie a leur cause.
	bool GuessColor(const char *path, const char **reason) {
		static const char *kDataTags[] = {
			"normal", "_nrm", "rough", "metal", "_orm", "occlusion", "_ao", "ao.", "gloss", "spec", "height", "displac",
			"bump", "mask", "data",
			// (16/12) nos cartes portent des noms francais (NKTexture, espace « Textures »)
			"hauteur", "rugos", "masque"};
		for (const char *m : kDataTags) {
			if (Contains(path, m)) {
				*reason = m;
				return false;
			}
		}
		*reason = nullptr;
		return true;
	}

	void Usage() {
		std::printf("NkTexBake — le four a textures de Nkentseu\n\n"
					// clang-format off
					"  NkTexBake <entree> [options]\n\n"
					"  -o, --sortie <f>        fichier de sortie (defaut : entree + .nktex)\n"
					"      --nom <chemin>      chemin logique de l'actif (defaut : /Textures/<nom>)\n"
					"      --usage <u>         couleur | donnee   (defaut : devine depuis le nom)\n"
					"      --adressage <a>     repeat | clamp | mirror   (defaut : repeat)\n"
					"      --filtre <f>        aniso | lineaire | proche   (defaut : aniso, comme\n"
					"                          NkLoadOptions ; il ENTRE dans l'empreinte du cache)\n"
					"      --sans-mips         n'ecrit que le niveau 0\n"
					"      --cible <c>         plateforme visee ; `--cible aide` explique ce que\n"
					"                          chacune accepte et ce que ce four livre\n"
					"      --cache             ecrit dans Build/Cache/Assets/ sous l'empreinte que\n"
					"                          le MOTEUR calculera : c'est la pre-cuisson d'une\n"
					"                          distribution (le jeu n'a plus rien a cuire)\n"
					"      --dossier <d>       parcourt un dossier et cuit toutes ses images\n"
					"                          (implique --cache)\n"
					"      --forcer            recuit meme si l'actif existe deja dans le cache\n"
					"      --comparer <a> <b>  compare deux images (PSNR, ecart max) : pour juger\n"
					"                          l'IMAGE RENDUE, pas seulement que l'appel passe\n"
					"      --perte             ne cuit rien : compresse en BC1 et DIT la perte\n"
					"                          (PSNR et ecart max) — pour decider par la mesure\n"
					"                          plutot que par une regle generale\n"
					"  -h, --help\n");
		// clang-format on
	}

	// Extension reconnue comme image d'entree. On ne cuit pas un `.nktex` ni un
	// `.txt` trouve dans le dossier.
	bool IsImage(const char *name) {
		static const char *kExt[] = {".png", ".jpg", ".jpeg", ".bmp", ".tga", ".hdr",
									 ".qoi", ".gif", ".ppm",  ".pgm", ".webp"};
		if (!name)
			return false;
		const char *point = std::strrchr(name, '.');
		if (!point)
			return false;
		char bas[16] = {};
		nk_size i = 0;
		for (; i < 15u && point[i]; ++i)
			bas[i] = (point[i] >= 'A' && point[i] <= 'Z') ? char(point[i] - 'A' + 'a') : point[i];
		for (const char *e : kExt)
			if (std::strcmp(bas, e) == 0)
				return true;
		return false;
	}

	// Cuit une image et l'ecrit LA OU LE MOTEUR IRA LA CHERCHER.
	// Rend : 0 = ecrit, 1 = deja present (rien a faire), -1 = refuse.
	int BakeToCache(const char *input, const NkTexOvenSettings &settings, bool forcer, bool bavard) {
		const nk_uint64 fingerprint = NkTexCacheNaming::Fingerprint(input, settings);
		if (fingerprint == 0u) {
			std::printf("[NkTexBake] REFUS : source illisible (« %s »)\n", input);
			return -1;
		}
		const NkString path = NkTexCacheNaming::Path(fingerprint);
		if (!forcer && NkFile::Exists(path.CStr())) {
			if (bavard)
				std::printf("[NkTexBake] deja cuit : %s -> %s\n", input, path.CStr());
			return 1;
		}

		NkVector<nk_uint8> payload;
		NkString err;
		if (!NkTextureOven::BakeFile(input, settings, payload, &err)) {
			std::printf("[NkTexBake] REFUS : %s (« %s »)\n", err.CStr(), input);
			return -1;
		}
		if (!NkDirectory::Exists(NkTexCacheNaming::RootDir()) &&
			!NkDirectory::CreateRecursive(NkTexCacheNaming::RootDir())) {
			std::printf("[NkTexBake] REFUS : impossible de creer %s\n", NkTexCacheNaming::RootDir());
			return -1;
		}
		NkString logical = NkString("/Cache/");
		logical.Append(NkString::Fmtf("%016llX", (unsigned long long)fingerprint).View());
		if (!NkWriteTextureAsset(payload.Data(), payload.Size(), path.CStr(), logical.View(), NkStringView(input),
								 nullptr, &err)) {
			std::printf("[NkTexBake] REFUS a l'ecriture : %s\n", err.CStr());
			return -1;
		}
		if (bavard)
			std::printf("[NkTexBake] %s -> %s (%.2f Mo)\n", input, path.CStr(), double(payload.Size()) / 1048576.0);
		return 0;
	}

} // namespace

int main(int argc, char **argv) {
	const char *input = nullptr;
	const char *output = nullptr;
	const char *logicalName = nullptr;
	const char *target = nullptr;
	int colorUsage = -1; // -1 = deviner
	bool noMips = false;
	bool lossOnly = false;
	const char *comparerA = nullptr;
	const char *comparerB = nullptr;
	bool toCache = false;
	bool forcer = false;
	const char *dossier = nullptr;
	nk_uint32 addressing = NK_TexAddressMode_Repeat;
	// Le defaut SUIT `NkLoadOptions::useAnisotropic == true`. Ce champ entre dans
	// l'empreinte : s'il divergeait, le moteur ne trouverait jamais ce que ce
	// four a pre-cuit, et rien ne le dirait.
	nk_uint32 filter = NK_TexFilterMode_Aniso;

	for (int i = 1; i < argc; ++i) {
		const char *a = argv[i];
		auto next = [&](void) -> const char * {
			// Argument suivant de la ligne de commande, ou nul.
			return (i + 1 < argc) ? argv[++i] : nullptr;
		};

		if (std::strcmp(a, "-h") == 0 || std::strcmp(a, "--help") == 0) {
			Usage();
			return 0;
		} else if (std::strcmp(a, "-o") == 0 || std::strcmp(a, "--sortie") == 0) {
			output = next();
		} else if (std::strcmp(a, "--nom") == 0) {
			logicalName = next();
		} else if (std::strcmp(a, "--usage") == 0) {
			const char *u = next();
			if (u && std::strcmp(u, "couleur") == 0)
				colorUsage = 1;
			else if (u && std::strcmp(u, "donnee") == 0)
				colorUsage = 0;
			else {
				std::printf("[NkTexBake] --usage attend « couleur » ou « donnee ».\n");
				return 2;
			}
		} else if (std::strcmp(a, "--adressage") == 0) {
			const char *m = next();
			if (m && std::strcmp(m, "repeat") == 0)
				addressing = NK_TexAddressMode_Repeat;
			else if (m && std::strcmp(m, "clamp") == 0)
				addressing = NK_TexAddressMode_Clamp;
			else if (m && std::strcmp(m, "mirror") == 0)
				addressing = NK_TexAddressMode_Mirror;
			else {
				std::printf("[NkTexBake] --adressage attend « repeat », « clamp » ou « mirror ».\n");
				return 2;
			}
		} else if (std::strcmp(a, "--filtre") == 0) {
			const char *m = next();
			if (m && std::strcmp(m, "aniso") == 0)
				filter = NK_TexFilterMode_Aniso;
			else if (m && std::strcmp(m, "lineaire") == 0)
				filter = NK_TexFilterMode_Linear;
			else if (m && std::strcmp(m, "proche") == 0)
				filter = NK_TexFilterMode_Nearest;
			else {
				std::printf("[NkTexBake] --filtre attend « aniso », « lineaire » ou « proche ».\n");
				return 2;
			}
		} else if (std::strcmp(a, "--sans-mips") == 0) {
			noMips = true;
		} else if (std::strcmp(a, "--cache") == 0) {
			toCache = true;
		} else if (std::strcmp(a, "--comparer") == 0) {
			comparerA = next();
			comparerB = next();
		} else if (std::strcmp(a, "--perte") == 0) {
			lossOnly = true;
		} else if (std::strcmp(a, "--forcer") == 0) {
			forcer = true;
		} else if (std::strcmp(a, "--dossier") == 0) {
			dossier = next();
			toCache = true;
		} else if (std::strcmp(a, "--cible") == 0) {
			target = next();
			if (target && (std::strcmp(target, "aide") == 0 || std::strcmp(target, "?") == 0)) {
				PrintTargets();
				return 0;
			}
		} else if (a[0] == '-') {
			std::printf("[NkTexBake] option inconnue : %s\n", a);
			Usage();
			return 2;
		} else if (!input) {
			input = a;
		} else {
			std::printf("[NkTexBake] une seule entree a la fois (recu « %s » puis « %s »).\n", input, a);
			return 2;
		}
	}

	// ── Mode COMPARER ────────────────────────────────────────────────────────
	if (comparerA && comparerB) {
		NkImage ia, ib;
		if (!ia.Load(comparerA, 0) || !ib.Load(comparerB, 0)) {
			std::printf("[NkTexBake] image illisible\n");
			return 1;
		}
		NkImage ra = (ia.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
						 ? ia.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
						 : ia.Copy();
		NkImage rb = (ib.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
						 ? ib.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32)
						 : ib.Copy();
		if (!ra.IsValid() || !rb.IsValid() || ra.Width() != rb.Width() || ra.Height() != rb.Height()) {
			std::printf("[NkTexBake] dimensions differentes ou conversion impossible : %dx%d contre %dx%d\n",
						ia.Width(), ia.Height(), ib.Width(), ib.Height());
			return 1;
		}
		NkVector<nk_uint8> sa, sb;
		NkTextureOven::PackRows(ra, sa);
		NkTextureOven::PackRows(rb, sb);
		const float64 psnr = NkBlockCompress::PSNR(sa.Data(), sb.Data(), nk_uint32(ra.Width()), nk_uint32(ra.Height()));
		const nk_uint32 worst =
			NkBlockCompress::MaxDifference(sa.Data(), sb.Data(), nk_uint32(ra.Width()), nk_uint32(ra.Height()));
		// Combien de pixels NOIRS de chaque cote : une texture refusee par le
		// pilote laisse du noir, et un PSNR seul ne le dirait pas assez fort.
		nk_uint64 blacksA = 0, blacksB = 0;
		for (nk_size i = 0; i < sa.Size(); i += 4) {
			if (sa[i] == 0 && sa[i + 1] == 0 && sa[i + 2] == 0)
				++blacksA;
			if (sb[i] == 0 && sb[i + 1] == 0 && sb[i + 2] == 0)
				++blacksB;
		}
		const float64 n = double(nk_size(ra.Width()) * nk_size(ra.Height()));
		std::printf("%s\n  contre %s\n  %dx%d  PSNR %6.2f dB  ecart max %3u  noirs %.1f%% contre %.1f%%\n", comparerA,
					comparerB, ra.Width(), ra.Height(), psnr, worst, 100.0 * double(blacksA) / n,
					100.0 * double(blacksB) / n);
		return 0;
	}

	if (!input && !dossier) {
		Usage();
		return 2;
	}

	// ── Mode PERTE : mesurer avant de decider ────────────────────────────────
	// Une regle generale (« BC1 abime les normales ») est un souvenir de lecture.
	// Le chiffre sur LA carte qu'on a sous la main est une mesure. Cette option
	// existe pour que le defaut du moteur soit choisi par la seconde, pas par la
	// premiere.
	if (lossOnly) {
		if (!input) {
			std::printf("[NkTexBake] --perte attend une image.\n");
			return 2;
		}
		NkImage img;
		if (!img.Load(input, 0)) {
			std::printf("[NkTexBake] image illisible : %s\n", input);
			return 1;
		}
		NkImage rgba;
		const NkImage *src = &img;
		if (img.Format() != NkImagePixelFormat::NK_ImagePixelFormat_RGBA32) {
			rgba = img.Convert(NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
			src = &rgba;
		}
		if (!src->IsValid()) {
			std::printf("[NkTexBake] conversion RGBA impossible : %s\n", input);
			return 1;
		}
		NkVector<nk_uint8> serre;
		NkTextureOven::PackRows(*src, serre);

		// L'alpha est-il UTILE ? BC1 n'en a pas : le dire est aussi important que
		// le PSNR, parce qu'une texture a alpha perdrait sa decoupe en silence.
		bool usefulAlpha = false;
		for (nk_size i = 3; i < serre.Size() && !usefulAlpha; i += 4)
			if (serre[i] != 255u)
				usefulAlpha = true;

		NkVector<nk_uint8> blocks, decode;
		NkBlockCompress::EncodeBC1(serre.Data(), nk_uint32(src->Width()), nk_uint32(src->Height()), blocks);
		NkBlockCompress::DecodeBC1(blocks.Data(), nk_uint32(src->Width()), nk_uint32(src->Height()), decode);
		const float64 psnr =
			NkBlockCompress::PSNR(serre.Data(), decode.Data(), nk_uint32(src->Width()), nk_uint32(src->Height()));
		const nk_uint32 worst = NkBlockCompress::MaxDifference(serre.Data(), decode.Data(), nk_uint32(src->Width()),
															   nk_uint32(src->Height()));

		const bool normal = NkTextureOven::LooksLikeNormalMap(*src);
		std::printf("%-52s %5dx%-5d %dc alpha=%-5s normale=%-3s PSNR %6.2f dB  ecart %3u  %7.2f -> %6.2f Mo\n", input,
					src->Width(), src->Height(), img.Channels(), usefulAlpha ? "UTILE" : "plein",
					normal ? "OUI" : "non", psnr, worst, double(serre.Size()) / 1048576.0,
					double(blocks.Size()) / 1048576.0);
		return 0;
	}

	// ── Mode DOSSIER : pre-cuisson d'une distribution ────────────────────────
	// Le jeu livre n'a alors plus rien a cuire au premier lancement — c'est la
	// difference entre « la premiere scene met une seconde de plus » et « elle
	// ne la met pas ». L'empreinte est celle que le moteur calculera : on ecrit
	// la ou il ira chercher.
	if (dossier) {
		NkVector<NkString> fichiers;
		if (!NkDirectory::Exists(dossier)) {
			std::printf("[NkTexBake] dossier introuvable : %s\n", dossier);
			return 1;
		}
		fichiers = NkDirectory::GetFiles(dossier, "*", NkSearchOption::NK_SearchOption_All_Directories);

		int written = 0, already = 0, refuses = 0;
		for (nk_size i = 0; i < fichiers.Size(); ++i) {
			const NkString &f = fichiers[i];
			if (!IsImage(f.CStr()))
				continue;
			const char *reason = nullptr;
			NkTexOvenSettings r;
			r.sRGB = (colorUsage >= 0) ? (colorUsage == 1) : GuessColor(f.CStr(), &reason);
			r.generateMips = !noMips;
			r.addressMode = addressing;
			r.filterMode = filter;
			const int e = BakeToCache(f.CStr(), r, forcer, false);
			if (e == 0)
				++written;
			else if (e == 1)
				++already;
			else
				++refuses;
		}
		std::printf("[NkTexBake] dossier « %s » : %d cuit(s), %d deja present(s), %d refuse(s) -> %s\n", dossier,
					written, already, refuses, NkTexCacheNaming::RootDir());
		// Un refus n'est pas une panne du four : un `.hdr` flottant n'est pas
		// encore cuisinable, et il est DIT ligne par ligne au-dessus.
		return 0;
	}

	// ── La cible : on DIT ce qu'elle changerait, et ce qu'elle ne change pas ──
	if (target) {
		bool known = false;
		for (const Target &c : kTargets)
			if (std::strcmp(c.name, target) == 0)
				known = true;
		if (!known) {
			std::printf("[NkTexBake] cible inconnue « %s ». `--cible aide` liste celles que je connais.\n", target);
			return 2;
		}
		std::printf("[NkTexBake] cible « %s » : la sortie est IDENTIQUE pour toutes les cibles "
					"aujourd'hui (brut + mipmaps). La compression par blocs, qui serait le seul "
					"ecart entre elles, n'est pas livree — `--cible aide` dit pourquoi.\n",
					target);
	}

	// ── L'usage : couleur ou donnee ──
	bool color;
	if (colorUsage >= 0) {
		color = (colorUsage == 1);
	} else {
		const char *reason = nullptr;
		color = GuessColor(input, &reason);
		if (!color)
			std::printf("[NkTexBake] « %s » contient « %s » : traite comme une DONNEE (lineaire, pas de sRGB). "
						"Force avec --usage couleur si c'est faux.\n",
						input, reason);
		else
			std::printf("[NkTexBake] « %s » traite comme une COULEUR (sRGB). Force avec --usage donnee si c'est "
						"faux.\n",
						input);
	}

	// ── Cuisson ──
	NkTexOvenSettings settings;
	settings.sRGB = color;
	settings.generateMips = !noMips;
	settings.addressMode = addressing;
	settings.filterMode = filter;

	if (toCache) {
		const int e = BakeToCache(input, settings, forcer, true);
		return (e < 0) ? 1 : 0;
	}

	NkVector<nk_uint8> payload;
	NkString err;
	if (!NkTextureOven::BakeFile(input, settings, payload, &err)) {
		std::printf("[NkTexBake] REFUS : %s (« %s »)\n", err.CStr(), input);
		return 1;
	}

	NkTexView view;
	if (!NkTexturePayload::Decode(payload.Data(), payload.Size(), view, &err)) {
		std::printf("[NkTexBake] REFUS : le payload produit est illisible (%s)\n", err.CStr());
		return 1;
	}

	// ── Chemins ──
	NkString outputPath;
	if (output) {
		outputPath = NkString(output);
	} else {
		outputPath = NkString(input);
		const nk_size point = outputPath.RFind('.');
		if (point != NkString::npos)
			outputPath = outputPath.SubStr(0, point);
		outputPath.Append(".");
		outputPath.Append(NkAssetExtensionFor(NkAssetType::NK_AssetType_Texture_2D));
	}

	NkString logical;
	if (logicalName) {
		logical = NkString(logicalName);
	} else {
		NkString base(input);
		nk_size barre = base.RFind('/');
		const nk_size backslash = base.RFind('\\');
		if (backslash != NkString::npos && (barre == NkString::npos || backslash > barre))
			barre = backslash;
		if (barre != NkString::npos)
			base = base.SubStr(barre + 1);
		const nk_size point = base.RFind('.');
		if (point != NkString::npos)
			base = base.SubStr(0, point);
		logical = NkString("/Textures/");
		logical.Append(base.View());
	}

	NkAssetId id;
	if (!NkWriteTextureAsset(payload.Data(), payload.Size(), outputPath.CStr(), logical.View(), NkStringView(input),
							 &id, &err)) {
		std::printf("[NkTexBake] REFUS a l'ecriture : %s\n", err.CStr());
		return 1;
	}

	const nk_uint64 pixels = NkTexturePayload::PixelBytes(view);
	std::printf("[NkTexBake] %s -> %s\n", input, outputPath.CStr());
	std::printf("            %ux%u, format %s, %u niveau(x), %s\n", view.width, view.height,
				NkTexFormatName(view.formatCode), view.mipCount, view.IsSrgb() ? "sRGB" : "lineaire");
	std::printf("            %.2f Mo de pixels, actif %.2f Mo, id %s\n", double(pixels) / 1048576.0,
				double(payload.Size()) / 1048576.0, id.ToString().CStr());
	return 0;
}
