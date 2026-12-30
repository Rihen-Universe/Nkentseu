/**
 * @file main.cpp
 * @brief NKGuiMonteTest — LE BANC QUI FAIT MONTER LE FORMAT `.nkgui`.
 * @details Quatre criteres, chacun avec son NEGATIF, sur le corpus ecrit a la main de
 *          `Applications/NKUIDesign/exemples/` :
 *
 *            (m0) LE ZERO DU COMPTEUR DE PIXELS, prouve AVANT tout le reste.
 *            (m1) l'analyseur lit les huit sections -- attendus ecrits avant la mesure.
 *            (m2) les onze fautifs sont refuses, ET LA FAMILLE COMPTE.
 *            (m3) ca dessine -- rendu hors ecran, pixels comptes.
 *            (m4) l'agencement est celui du fichier, pas un hasard.
 *
 *          ⚠️ AUCUNE FENETRE N'EST OUVERTE. Le rendu passe par `NkGuiDrawListRaster`, le
 *             rasteriseur logiciel de NKGui : ni fenetre, ni device, ni GPU. La garde
 *             « aucune capture de l'ecran, aucune injection d'entree » est donc tenue par
 *             CONSTRUCTION, pas par discipline -- il n'y a rien a ouvrir ni a cliquer.
 *
 *          Sortie : `n/n` + code de sortie (0 = tout passe, 1 = au moins un echec).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiDrawListRaster.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKGui/Doc/NkGuiComposants.h"
#include "NKGui/Doc/NkGuiDispositions.h"
#include "NKGui/Doc/NkGuiMonteur.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKMemory/NkAllocator.h"
#include "NKImage/Codecs/PNG/NkPNGCodec.h"
#include "NKImage/Core/NkImage.h"
#include "NKSerialization/NkGui/NkGuiArchive.h"
#include "NKUIDesign/NkGuiValidate.h"

#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::nkgui;

static int g_pass = 0, g_fail = 0;

static void Check(bool ok, const char *name) {
	(ok ? g_pass : g_fail)++;
	printf("  [ %s ] %s\n", ok ? "OK" : "KO", name);
}

static void CheckEq(uint32 lu, uint32 expected, const char *name) {
	const bool ok = (lu == expected);
	(ok ? g_pass : g_fail)++;
	printf("  [ %s ] %s  (attendu %u, lu %u)\n", ok ? "OK" : "KO", name, expected, lu);
}

// ── Lecture de fichier, sans dependre d'un module de plus ───────────────────
struct File {
		char *data = nullptr;
		uint32 size = 0;
		bool ok = false;
};

static File Read(const char *path) {
	File f;
	FILE *h = fopen(path, "rb");
	if (!h)
		return f;
	fseek(h, 0, SEEK_END);
	const long n = ftell(h);
	fseek(h, 0, SEEK_SET);
	if (n < 0) {
		fclose(h);
		return f;
	}
	f.data = (char *)malloc((size_t)n + 1u);
	if (!f.data) {
		fclose(h);
		return f;
	}
	const size_t lu = fread(f.data, 1, (size_t)n, h);
	fclose(h);
	f.data[lu] = '\0';
	f.size = (uint32)lu;
	f.ok = true;
	return f;
}

static void Release(File &f) {
	if (f.data)
		free(f.data);
	f.data = nullptr;
	f.ok = false;
}

static void Join(char *out, uint32 size, const char *a, const char *b) {
	uint32 i = 0;
	for (; a[i] && i + 1u < size; ++i)
		out[i] = a[i];
	uint32 j = 0;
	for (; b[j] && i + 1u < size; ++j, ++i)
		out[i] = b[j];
	out[i] = '\0';
}

// ── Le compteur de pixels, et sa definition exacte ──────────────────────────
// Compte les pixels DIFFERENTS du fond pose avant le rendu. C'est la seule
// definition qui a un zero prouvable : « non transparent » n'en a pas, une page
// au fond opaque etant entierement non transparente avant le premier widget.
static uint32 CountPaintedPixels(const NkGuiDrawListRaster &r, uint32 background) {
	uint32 n = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = 0; x < r.Width(); ++x)
			if (r.Pixel(x, y) != background)
				++n;
	return n;
}

// La couleur la PLUS FREQUENTE de l'image -- l'aplat de fond d'un panneau qui
// couvre la region.
//
// ⚠️ LA PREMIERE VERSION PRENAIT `Pixel(0, 0)`, ET ELLE ETAIT VERTE POUR RIEN.
//    `PanelBackground` peint « un rectangle theme + UN BORD » : le coin
//    haut-gauche porte donc la couleur du BORD, pas celle de l'aplat. Le
//    compteur ne retranchait rien, et rendait `contenu == pixels` (239980 des
//    deux cotes) -- exactement le temoin muet qu'il pretendait remplacer.
//    La couleur dominante, elle, est l'aplat par construction.
static uint32 DominantColor(const NkGuiDrawListRaster &r) {
	// Une interface a peu de couleurs distinctes : une petite table suffit, et
	// ce qui deborde ne peut pas etre dominant (il faudrait plus de 64 aplats).
	uint32 colors[64];
	uint32 comptes[64];
	uint32 n = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = 0; x < r.Width(); ++x) {
			const uint32 p = r.Pixel(x, y);
			uint32 i = 0;
			for (; i < n; ++i)
				if (colors[i] == p) {
					++comptes[i];
					break;
				}
			if (i == n && n < 64u) {
				colors[n] = p;
				comptes[n] = 1u;
				++n;
			}
		}
	uint32 best = 0, bestN = 0;
	for (uint32 i = 0; i < n; ++i)
		if (comptes[i] > bestN) {
			bestN = comptes[i];
			best = colors[i];
		}
	return best;
}

// Compte les pixels qui ne sont NI le fond de la cible NI la couleur d'aplat.
// Sans cette seconde exclusion, `01_panneau_reglages` annonce 239980 px sur
// 240000 : le compteur mesure alors le fond du panneau et resterait vert meme si
// aucun widget ne dessinait. Un temoin qui ne peut pas rougir ne temoigne de rien.
static uint32 CountContentPixels(const NkGuiDrawListRaster &r, uint32 background, uint32 flat) {
	uint32 n = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = 0; x < r.Width(); ++x) {
			const uint32 p = r.Pixel(x, y);
			if (p != background && p != flat)
				++n;
		}
	return n;
}

// Le centre de gravite en X des pixels d'une bande horizontale qui ne sont ni
// le fond ni l'aplat -- sert a LOCALISER en pixels la poignee d'un curseur.
// Rend -1 quand la bande est vide.
static float32 BandCenterX(const NkGuiDrawListRaster &r, int32 y0, int32 y1, int32 x0, int32 x1, uint32 background,
						   uint32 flat) {
	float64 sum = 0.0;
	uint32 n = 0;
	for (int32 y = y0; y < y1; ++y)
		for (int32 x = x0; x < x1; ++x) {
			const uint32 p = r.Pixel(x, y);
			if (p != background && p != flat) {
				sum += (float64)x;
				++n;
			}
		}
	return n == 0u ? -1.f : (float32)(sum / (float64)n);
}

// Le centre en X des pixels d'une COULEUR PRECISE. Mesurer une poignee sur toute
// une bande la noie dans le rail : c'est sa couleur qui la designe, pas sa zone.
static float32 ColorCenterX(const NkGuiDrawListRaster &r, uint32 color, uint32 *outN) {
	float64 sum = 0.0;
	uint32 n = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = 0; x < r.Width(); ++x)
			if (r.Pixel(x, y) == color) {
				sum += (float64)x;
				++n;
			}
	if (outN)
		*outN = n;
	return n == 0u ? -1.f : (float32)(sum / (float64)n);
}

static float32 Luminance(uint32 rgba) {
	const float32 rr = (float32)((rgba >> 24) & 0xFFu);
	const float32 gg = (float32)((rgba >> 16) & 0xFFu);
	const float32 bb = (float32)((rgba >> 8) & 0xFFu);
	return 0.2126f * rr + 0.7152f * gg + 0.0722f * bb;
}

// La luminance MAXIMALE parmi les pixels qui ne sont ni le fond ni l'aplat. Le
// coeur d'un glyphe atteint la couleur pleine du texte : ce maximum est donc la
// couleur avec laquelle le texte a ete PEINT, antialiasing mis de cote.
static float32 MaxContentLuminance(const NkGuiDrawListRaster &r, uint32 background, uint32 flat, int32 x0 = 0,
								   int32 x1 = 0) {
	float32 best = -1.f;
	if (x1 <= x0) {
		x0 = 0;
		x1 = r.Width();
	}
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = x0; x < x1 && x < r.Width(); ++x) {
			const uint32 p = r.Pixel(x, y);
			if (p == background || p == flat)
				continue;
			const float32 l = Luminance(p);
			if (l > best)
				best = l;
		}
	return best;
}

// Les pixels de TEXTE d'une bande : ceux qui different de la couleur dominante
// DE CETTE BANDE -- c'est-a-dire du fond du champ, et non du fond de l'image.
//
// ⚠️ POURQUOI PAS `CountContentPixels` : il compte les pixels non-fond, et le
//    texte d'un champ est peint DANS le champ, sur des pixels deja comptes.
//    Champ nu, champ a invite et champ a saisie rendaient tous 9773 -- un
//    compteur parfaitement stable, et parfaitement aveugle a ce qu'on mesure.
static uint32 BandTextPixels(const NkGuiDrawListRaster &r, int32 x0, int32 x1) {
	if (x1 <= x0)
		return 0u;
	uint32 colors[64];
	uint32 comptes[64];
	uint32 nc = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = x0; x < x1 && x < r.Width(); ++x) {
			const uint32 p = r.Pixel(x, y);
			uint32 i = 0;
			for (; i < nc; ++i)
				if (colors[i] == p) {
					++comptes[i];
					break;
				}
			if (i == nc && nc < 64u) {
				colors[nc] = p;
				comptes[nc] = 1u;
				++nc;
			}
		}
	uint32 dom = 0, domN = 0, total = 0;
	for (uint32 i = 0; i < nc; ++i) {
		total += comptes[i];
		if (comptes[i] > domN) {
			domN = comptes[i];
			dom = colors[i];
		}
	}
	(void)dom;
	(void)total;
	// Le fond de la bande est la couleur dominante ; tout le reste est du dessin.
	uint32 n = 0;
	for (int32 y = 0; y < r.Height(); ++y)
		for (int32 x = x0; x < x1 && x < r.Width(); ++x)
			if (r.Pixel(x, y) != dom)
				++n;
	return n;
}

// Empreinte d'une image : deux images identiques AU BIT ont la meme, et deux
// images qui different en ont une differente (somme de controle FNV-1a 32 bits).
static uint32 Fingerprint(const NkGuiDrawListRaster &r) {
	uint32 h = 2166136261u;
	const uint8 *p = r.Pixels();
	const uint32 n = (uint32)(r.Width() * r.Height() * 4);
	for (uint32 i = 0; i < n; ++i) {
		h ^= (uint32)p[i];
		h *= 16777619u;
	}
	return h;
}

// Les bornes du premier `Slider` du document. L'attendu de (i1) se LIT dans le
// fichier : un `0.5` recopie dans le banc se perimerait a la premiere retouche.
static void FindSliderBounds(const NkArchive &block, float32 &vmin, float32 &vmax) {
	const NkArchiveNode *c = NkGMountBody(block);
	if (!c)
		return;
	for (uint32 i = 0; i < (uint32)c->array.Size(); ++i) {
		if (!c->array[i].IsObject() || !c->array[i].object)
			continue;
		const NkArchive &n = *c->array[i].object;
		if (NkGWordEqual(NkGuiArchive::TypeOf(n), "Slider")) {
			vmin = NkGCount(n, "min", -1.f);
			vmax = NkGCount(n, "max", -1.f);
			return;
		}
		FindSliderBounds(n, vmin, vmax);
		if (vmin >= 0.f)
			return;
	}
}

static float32 Abs(float32 v) {
	return v < 0.f ? -v : v;
}

// ── Le montage complet d'un texte `.nkgui`, de bout en bout ─────────────────
struct Edit {
		bool lu = false;
		NkGuiDiag err;
		NkGuiMountReport rap;
		uint32 pixels = 0;	///< pixels differents du fond de la cible
		uint32 content = 0; ///< pixels qui ne sont NI le fond NI l'aplat de panneau
		uint32 fingerprint = 0;
		uint32 unknownTextures = 0;	  ///< commandes texturees dont la texture manquait
		float32 bandCenterX = -1.f;	  ///< centre en X des pixels d'une bande (option)
		float32 handleX = -1.f;		  ///< centre en X des pixels de la couleur ciblee
		uint32 handleN = 0;			  ///< combien de pixels portaient cette couleur
		float32 maxContentLum = -1.f; ///< luminance du texte reellement peint
		uint32 bandTextPixels = 0;	  ///< pixels de dessin dans la bande demandee
		/// Ce que le DEVELOPPEMENT DES COMPOSANTS a fait, et ce qu'il a refuse.
		/// ⚠️ Il vit a cote du rapport de montage et non dedans : ce sont deux
		///    passes distinctes, et les confondre ferait croire que le monteur
		///    connait les composants — il ne les voit jamais.
		NkGuiComponentsReport composants;
		/// Copie des pixels, quand l'appelant l'a demandee (`g_keepPixels`).
		/// Sert aux comparaisons image contre image -- la seule mesure qui voit un
		/// texte peint SUR un aplat.
		NkVector<uint8> px;
};

// Bande a mesurer (option posee par l'appelant juste avant un montage).
static bool g_bandMeasure = false;
static int32 g_bandY0 = 0, g_bandY1 = 0, g_bandX0 = 0, g_bandX1 = 0;
/// Couleur a localiser (0 = aucune). Posee juste avant un montage.
static uint32 g_targetColor = 0u;
/// Bande horizontale ou mesurer la luminance du texte (x1 <= x0 = toute l'image).
static int32 g_lumX0 = 0, g_lumX1 = 0;
/// Garder une copie des pixels du prochain montage (pour comparer deux images).
static bool g_keepPixels = false;

// ── LA ZONE HOTE : le remplisseur de l'application d'essai (m5) ──────────────
// ⚠️ LA SIGNATURE EST UNE COULEUR QUE RIEN D'AUTRE NE PEINT. Un remplisseur qui
//    peindrait dans les tons du theme serait indistinguable du marqueur de zone
//    vide, et le banc mesurerait « des pixels » au lieu de mesurer SON contenu.
static const uint32 kHostSignature = 0xFF00FFFFu; // magenta opaque, R<<24|G<<16|B<<8|A

static bool NameEquals(const char *a, const char *b) {
	if (!a || !b)
		return false;
	while (*a && *b && *a == *b) {
		++a;
		++b;
	}
	return *a == '\0' && *b == '\0';
}

struct HostFiller : nkentseu::nkgui::NkGuiMountHooks {
		const char *target = nullptr; ///< le seul nom que cet hote sait remplir
		NkRect last{};
		uint32 remplis = 0;

		bool FillHost(NkGuiContext &ctx, const char *name, const NkRect &zone) noexcept override {
			// UN HOTE QUI NE CONNAIT PAS LE NOM REPOND NON. C'est le contrat : repondre
			// oui sans peindre ferait disparaitre la zone en silence.
			if (!NameEquals(name, target))
				return false;
			ctx.DL().AddRectFilled(zone, NkColor{255, 0, 255, 255});
			last = zone;
			++remplis;
			return true;
		}
};

/// Pose juste avant un montage, comme les autres options de ce banc.
static nkentseu::nkgui::NkGuiMountHooks *g_hooks = nullptr;

/// LE TEMOIN D'UNE ZONE NON REMPLIE : il note le rectangle et repond NON.
///
/// ⚠️ IL EXISTE PARCE QU'UN COMPTEUR SATURE NE DISTINGUE RIEN. Le premier critere
///    du marqueur etait « l'image peint des pixels » : le Panel en peint 239 980 a
///    lui seul, et le compte etait IDENTIQUE avec et sans marqueur. Un critere qui
///    rend le meme nombre dans les deux cas ne teste rien. On compte donc DANS LE
///    RECTANGLE DE LA ZONE, et on garde le rectangle par ce temoin.
struct HostWitness : nkentseu::nkgui::NkGuiMountHooks {
		const char *target = nullptr;
		NkRect zone{};
		bool vu = false;

		bool FillHost(NkGuiContext &ctx, const char *name, const NkRect &r) noexcept override {
			(void)ctx;
			if (NameEquals(name, target)) {
				zone = r;
				vu = true;
			}
			return false; // il REGARDE, il ne remplit pas
		}
};

/// Combien de pixels, DANS ce rectangle, S'ECARTENT EN LUMINANCE de la dominante du
/// rectangle lui-meme. Sur une zone vide, la dominante est l'aplat du panneau :
/// tout ce qui compte ici est donc ce que le marqueur a trace.
static uint32 CountPixelsInRect(const NkVector<uint8> &px, int32 W, int32 H, const NkRect &r) {
	if (px.Size() == 0u || r.w < 1.f || r.h < 1.f)
		return 0u;
	const int32 x0 = (int32)(r.x + 1.f), y0 = (int32)(r.y + 1.f);
	const int32 x1 = (int32)(r.x + r.w - 1.f), y1 = (int32)(r.y + r.h - 1.f);
	// La dominante du rectangle, comptee sur lui et non sur l'image entiere.
	uint32 colors[64] = {};
	uint32 comptes[64] = {};
	uint32 n = 0;
	for (int32 y = y0; y < y1; ++y)
		for (int32 x = x0; x < x1; ++x) {
			const usize i = ((usize)y * (usize)W + (usize)x) * 4u;
			if (i + 3u >= px.Size())
				continue;
			const uint32 c = ((uint32)px[(uint32)i] << 24) | ((uint32)px[(uint32)i + 1u] << 16) |
							 ((uint32)px[(uint32)i + 2u] << 8) | (uint32)px[(uint32)i + 3u];
			uint32 k = 0;
			for (; k < n; ++k)
				if (colors[k] == c) {
					++comptes[k];
					break;
				}
			if (k == n && n < 64u) {
				colors[n] = c;
				comptes[n] = 1u;
				++n;
			}
		}
	uint32 best = 0u, bestN = 0u;
	for (uint32 k = 0; k < n; ++k)
		if (comptes[k] > bestN) {
			bestN = comptes[k];
			best = colors[k];
		}
	uint32 autres = 0u;
	for (int32 y = y0; y < y1; ++y)
		for (int32 x = x0; x < x1; ++x) {
			const usize i = ((usize)y * (usize)W + (usize)x) * 4u;
			if (i + 3u >= px.Size())
				continue;
			const uint32 c = ((uint32)px[(uint32)i] << 24) | ((uint32)px[(uint32)i + 1u] << 16) |
							 ((uint32)px[(uint32)i + 2u] << 8) | (uint32)px[(uint32)i + 3u];
			// ⚠️ « DIFFERENT » NE VEUT PAS DIRE « VISIBLE ». La premiere version comptait
			//    toute couleur autre que la dominante : le marqueur trace en `theme.border`
			//    rendait 3 778 pixels, le critere passait au vert, et l'image ne montrait
			//    RIEN -- la bordure est a 9 de luminance de l'aplat. On exige donc un ecart
			//    de luminance qu'un oeil distingue.
			const float32 dl = Luminance(c) - Luminance(best);
			if (dl > 20.f || dl < -20.f)
				++autres;
		}
	(void)H;
	return autres;
}

// ── LA POLICE, et pourquoi ce banc en charge une ──────────────────────────────
// Sans police, `Text()` place son rectangle mais ne peint AUCUN glyphe : le
// premier releve de ce banc rendait 0 pixel pour `04_echappements_utf8` et
// `09_indentation_a_la_main`, les deux fichiers dont tout le contenu visible est
// du texte. Ce n'etait pas un defaut du monteur -- c'etait le banc qui mesurait
// une interface sans police et concluait qu'elle ne dessine pas.
// La police est EMBARQUEE (aucun fichier a trouver, aucun chemin fragile), et son
// atlas est declare au rasteriseur : sans ca les commandes texturees se peindraient
// sans texture, et `Rasteriser` le compte -- c'est le controle `unknownTextures`.
static NkGuiFont g_font;
static bool g_fontOk = false;

static const uint32 kBackground = 0x101418FFu;

// Dossier de sortie des images (option `--png=`), vide = on n'ecrit rien.
static const char *g_pngDir = nullptr;

// Ecrit la cible rasterisee en PNG. Le tampon rendu par `Encode` est alloue par
// NkAlloc : il se libere par `nkentseu::memory::NkFree`, jamais par free() --
// c'est un `c0000374` connu du depot.
static bool WritePng(const NkGuiDrawListRaster &r, const char *path) {
	NkImage img = NkImage::Alloc(r.Width(), r.Height(), NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
	if (!img.Pixels())
		return false;
	const uint8 *src = r.Pixels();
	uint8 *dst = img.Pixels();
	const usize n = (usize)r.Width() * (usize)r.Height() * 4u;
	for (usize i = 0; i < n; ++i)
		dst[i] = src[i];

	uint8 *out = nullptr;
	usize size = 0;
	if (!NkPNGCodec::Encode(img, out, size) || !out)
		return false;
	FILE *h = fopen(path, "wb");
	bool ok = false;
	if (h) {
		ok = (fwrite(out, 1, (size_t)size, h) == (size_t)size);
		fclose(h);
	}
	nkentseu::memory::NkFree(out);
	return ok;
}

/// Les pixels EXACTEMENT de cette couleur dans un montage (RGBA empaquete).
///
/// ⚠️ L'EGALITE EXACTE, ET C'EST LE BON CHOIX ICI. Un aplat de `fill` n'est pas
///    anticrenele en son centre : la couleur demandee s'y trouve telle quelle.
///    C'est ce qui permet a ce compteur de rendre ZERO quand elle n'y est pas --
///    un seuil de proximite rendrait « presque » sur du gris voisin.
static uint32 CountColorPixels(const Edit &m, uint32 rgba) {
	const uint8 r = (uint8)((rgba >> 24) & 0xFFu), v = (uint8)((rgba >> 16) & 0xFFu), b = (uint8)((rgba >> 8) & 0xFFu);
	uint32 n = 0;
	for (uint32 i = 0; i + 3u < (uint32)m.px.Size(); i += 4u)
		if (m.px[i] == r && m.px[i + 1u] == v && m.px[i + 2u] == b)
			++n;
	return n;
}

// Combien de pixels DIFFERENT entre deux montages. Zero quand les deux images
// sont identiques au bit -- c'est le zero prouvable de ce compteur, et il est
// verifie juste avant de s'en servir.
static uint32 DifferingPixels(const Edit &a, const Edit &b) {
	if (a.px.Size() == 0u || a.px.Size() != b.px.Size())
		return 0xFFFFFFFFu; // tailles incomparables : ce n'est pas « aucune difference »
	uint32 n = 0;
	for (uint32 i = 0; i + 3u < (uint32)a.px.Size(); i += 4u)
		if (a.px[i] != b.px[i] || a.px[i + 1u] != b.px[i + 1u] || a.px[i + 2u] != b.px[i + 2u] ||
			a.px[i + 3u] != b.px[i + 3u])
			++n;
	return n;
}

static Edit MountText(const char *src, uint32 len, int32 w, int32 h, const char *pngName = nullptr) {
	Edit m;
	NkArchive doc;
	if (!NkGuiArchive::Read(src, len, doc, m.err))
		return m;
	m.lu = true;

	NkGuiContext ctx;
	ctx.viewW = w;
	ctx.viewH = h;
	if (g_fontOk)
		ctx.font = &g_font;
	const NkRect region{0.f, 0.f, (float32)w, (float32)h};
	ctx.BeginFrame(0.016f);
	ctx.BeginLayout(region);
	ctx.DL().Reset();

	NkGuiMountState state;
	// LES COMPOSANTS SE DEVELOPPENT AVANT LE MONTAGE, comme dans la coquille :
	// le monteur ne voit jamais un `component`, il voit ce qu'il est devenu.
	NkGuiExpandComponents(doc, m.composants);
	NkGuiBuilder::Prepare(doc, state);
	NkGuiBuilder::Mount(ctx, doc, state, m.rap, g_hooks);

	NkGuiDrawListRaster ras;
	if (ras.Init(w, h)) {
		ras.Erase(kBackground);
		if (g_fontOk && g_font.pixels)
			ras.SetTexture(g_font.TexId(), g_font.pixels, g_font.atlasW, g_font.atlasH, 1);
		m.unknownTextures = ras.Rasterize(ctx.DL());
		m.pixels = CountPaintedPixels(ras, kBackground);
		// L'aplat est DERIVE de l'image (sa couleur dominante), jamais ecrit en
		// dur et jamais devine sur un coin -- voir DominantColor.
		m.content = CountContentPixels(ras, kBackground, DominantColor(ras));
		m.fingerprint = Fingerprint(ras);
		if (g_bandMeasure) {
			m.bandCenterX = BandCenterX(ras, g_bandY0, g_bandY1, g_bandX0, g_bandX1, kBackground, DominantColor(ras));
		}
		if (g_targetColor != 0u)
			m.handleX = ColorCenterX(ras, g_targetColor, &m.handleN);
		// ⚠️ La luminance se mesure DANS LA ZONE DEMANDEE quand il y en a une :
		//    un champ de saisie peint AUSSI son libelle, toujours en couleur
		//    normale, et un maximum pris sur toute l'image tombe dessus.
		m.maxContentLum = MaxContentLuminance(ras, kBackground, DominantColor(ras), g_lumX0, g_lumX1);
		if (g_lumX1 > g_lumX0)
			m.bandTextPixels = BandTextPixels(ras, g_lumX0, g_lumX1);
		if (g_keepPixels) {
			const usize nb = (usize)ras.Width() * (usize)ras.Height() * 4u;
			m.px.Resize(nb);
			const uint8 *sp = ras.Pixels();
			for (usize i = 0; i < nb; ++i)
				m.px[(uint32)i] = sp[i];
		}
		if (g_pngDir && pngName) {
			char output[1024];
			Join(output, sizeof(output), g_pngDir, pngName);
			if (WritePng(ras, output))
				printf("        image ecrite : %s\n", output);
			else
				printf("        ECHEC d'ecriture : %s\n", output);
		}
	}
	return m;
}

static Edit MountFile(const char *path, int32 w, int32 h, const char *pngName = nullptr) {
	File f = Read(path);
	if (!f.ok) {
		Edit m;
		return m;
	}
	Edit m = MountText(f.data, f.size, w, h, pngName);
	Release(f);
	return m;
}

// ── Le corpus, et MES ATTENDUS -- ecrits AVANT la mesure, comptes a la main ──
struct Expected {
		const char *name;
		uint32 widgets;
		uint32 behaviors;
		uint32 animations;
		uint32 appearances;	  ///< blocs `appearance`, toutes graphies confondues
		uint32 nonRestStates; ///< ceux qui ne sont ni `appearance` nu ni `(Normal)`
};

static const Expected kValid[] = {
	{"01_panneau_reglages.nkgui", 11u, 0u, 0u, 0u, 0u},
	{"02_bloc_sur_une_ligne.nkgui", 8u, 0u, 0u, 0u, 0u},
	{"03_virgule_vecteur_couleur.nkgui", 4u, 0u, 0u, 0u, 0u},
	{"04_echappements_utf8.nkgui", 4u, 0u, 0u, 0u, 0u},
	{"05_animation_comportement.nkgui", 2u, 1u, 1u, 0u, 0u},
	{"06_version_0_2_alias.nkgui", 1u, 0u, 0u, 0u, 0u},
	// 07 : `appearance` nu + (Hover) + (Disabled) -- le nu EST le repos.
	{"07_apparence.nkgui", 1u, 0u, 0u, 3u, 2u},
	{"08_indentation_mixte.nkgui", 1u, 1u, 0u, 0u, 0u},
	{"09_indentation_a_la_main.nkgui", 2u, 1u, 0u, 0u, 0u},
	// 10 : valider 5, annuler 2 (dont (Normal) = repos), recherche 1.
	{"10_etats_apparence.nkgui", 3u, 0u, 0u, 8u, 6u},
};
static const uint32 kValidCount = 10u;

static const char *kReadRefused[] = {
	"r1_echappement_inconnu.nkgui",		 "r2_accolade_jamais_fermee.nkgui", "r4_entete_nkgui_manquant.nkgui",
	"r5_commentaire_jamais_ferme.nkgui", "r7_valeur_manquante.nkgui",
};
static const uint32 kReadRefusedCount = 5u;

static const char *kValidationFlagged[] = {
	"v1_couleur_cinq_chiffres.nkgui",			"v2_virgule_finale_dans_liste.nkgui",
	"v3_cle_de_dictionnaire_invalide.nkgui",	"v4_section_inconnue.nkgui",
	"v5_valeur_bien_formee_mauvais_type.nkgui", "v6_role_inconnu.nkgui",
};
static const uint32 kValidationFlaggedCount = 6u;

// =============================================================================
//  `--monter=<fichier.nkgui>` -- MONTER UN FICHIER QUELCONQUE, ET RENDRE UN
//  VERDICT CHIFFRE. C'est le TROISIEME NIVEAU du jeu d'epreuve de l'IA : le
//  document produit par un modele ne compte comme « ouvert » que si ce binaire-ci
//  -- qui ne partage AUCUNE ligne avec celui qui l'a ecrit -- le lit, le valide et
//  le monte sans role inconnu, sans zone hachuree et sans hote vide.
//
//  Le code de sortie EST le verdict : 0 monte proprement, 1 refus.
// =============================================================================
static int MountOneFile(const char *path) {
	printf("=== MONTAGE D'UN FICHIER : %s ===\n", path);
	const File f = Read(path);
	if (!f.data) {
		printf("  [ REFUS ] illisible ou vide\n");
		return 1;
	}
	// 1. l'ANALYSE et la VALIDATION -- le meme validateur que le corpus.
	NkArchive doc;
	NkVector<NkGuiDiag> diags;
	NkGuiDiag err;
	if (!NkGuiArchive::Read(f.data, f.size, doc, err)) {
		printf("  [ REFUS ] l'analyseur refuse le fichier\n");
		return 1;
	}
	const nkuidesign::guifmt::NkGValidateResult v = nkuidesign::guifmt::NkGValidate(doc, diags);
	printf("  validation : %u erreur(s), %u avertissement(s)\n", v.errors, v.warnings);
	for (uint32 i = 0; i < (uint32)diags.Size() && i < 8u; ++i)
		printf("      %s\n", diags[i].message.CStr());
	// 2. LE MONTAGE, en widgets reels, rasterise en logiciel.
	// ⚠️ ET SON IMAGE, quand `--png=<dossier>` est pose. Les nombres de la ligne
	//    suivante ne peuvent PAS voir un widget monte qui ne peint rien -- c'est
	//    la troisieme fois de la semaine que l'image tranche ce que les compteurs
	//    validaient. Le nom est fixe (`monte.png`) : une seule course, un seul
	//    fichier, jamais une trace ecrasee par une autre course sans le dire.
	const Edit m = MountText(f.data, f.size, 1000, 700, g_pngDir ? "monte.png" : nullptr);
	printf("  montage    : %u monte(s), %u role(s) inconnu(s), %u hote(s) non rempli(s), "
		   "%u zone(s) sans panneau, %u liste(s) liee(s) non remplie(s)\n",
		   m.rap.mounted, m.rap.unknownRoles, m.rap.unfilledHosts, m.rap.zonesWithoutPanel, m.rap.unfilledLists);
	// ⚠️ LE RECENSEMENT DES ROLES, ET IL N'EST PAS DECORATIF. Un document fait de
	//    `Group` vides passe TOUS les compteurs ci-dessus : il se lit, il se
	//    valide, il monte, et il ne montre RIEN. C'est le meme piege que la bande
	//    noire de 197 px du 17/09 -- un vert qui ne regarde pas ce qu'il compte.
	//    On publie donc le nombre de widgets qui ne sont PAS de simples groupes.
	uint32 ungrouped = 0u;
	for (uint32 i = 0; i < (uint32)m.rap.items.Size(); ++i) {
		const NkString &r = m.rap.items[i].role;
		// ⚠️ `Scroll` EST UN CONTENEUR, ET IL EST ARRIVE DANS CETTE LISTE APRES COUP.
		//    Le 17/09, le monteur a appris a le monter, et ce compteur a saute de 4 a
		//    5 sans qu'aucun widget utile n'apparaisse. Le but ecrit de la ligne est
		//    de refuser de compter ce qui ne MONTRE rien : une zone defilante vide
		//    est exactement le meme piege qu'un `Group` vide. *Une liste de noms
		//    ecrite en dur se perime des qu'un role naît ; celle-ci se corrige ici, et
		//    le jour ou elle se perimera encore, ce commentaire dit pourquoi.*
		// ⚠️ ET ELLE S'EST PERIMEE UNE SECONDE FOIS, LE 26/09, EXACTEMENT COMME
		//    LA LIGNE AU-DESSUS L'AVAIT PREDIT. Six roles de CONTENEUR sont nes ce
		//    jour-la : `MenuBar`, `Menu`, `Flow`, `Grid`, et `Row`/`Column` (ces
		//    deux derniers devenus synonymes de `HBox`/`VBox`). Le compteur les
		//    prenait pour des widgets utiles.
		//
		//    MESURE QUI L'A REVELE : le MEME document, ecrit en `HBox`/`VBox` puis
		//    en `Row`/`Column`, montait 7 widgets dans les deux cas -- mais rendait
		//    **4 roles utiles contre 6**. Le montage etait identique ; c'est le
		//    RELEVE qui differait.
		//
		//    `MenuItem` N'EST PAS dans la liste, et c'est voulu : une entree de menu
		//    MONTRE quelque chose, elle n'est pas un simple conteneur.
		if (r.Compare("Group") != 0 && r.Compare("VBox") != 0 && r.Compare("HBox") != 0 && r.Compare("Panel") != 0 &&
			r.Compare("Window") != 0 && r.Compare("Scroll") != 0 && r.Compare("Row") != 0 && r.Compare("Column") != 0 &&
			r.Compare("Flow") != 0 && r.Compare("Grid") != 0 && r.Compare("MenuBar") != 0 && r.Compare("Menu") != 0)
			++ungrouped;
	}
	printf("  roles utiles: %u widget(s) qui ne sont pas un simple conteneur\n", ungrouped);
	// ⚠️ DEUX COMPTEURS QUE PERSONNE N'IMPRIMAIT N'AURAIENT SERVI A PERSONNE.
	//    `readAppearances` disait combien de blocs le document ecrit ; il ne disait
	//    pas combien ont ete HONORES. Depuis le 17/09 le monteur peint l'apparence
	//    au repos des quatre roles qui ont une surface, et compte a part ce qu'il
	//    ne sait pas rendre. Les deux se lisent ici, cote a cote, parce qu'un
	//    compteur qu'on n'imprime pas est un compteur que personne ne verifie.
	printf("  debordement: %u widget(s) sortent de la region de leur conteneur ; \n"
		   "               %u espace(s) flexible(s) non honore(s)\n",
		   m.rap.overflows, m.rap.flexibleSpaces);
	// ⚠️ UN COMPTE N'ACCUSE PERSONNE. On nomme les quatre premiers, avec leur
	//    role : c'est ce qui a evite d'attribuer au `Spacer` trois debordements
	//    que le temoin SANS `Spacer` rendait deja.
	for (uint32 i = 0, vus = 0; i < (uint32)m.rap.items.Size() && vus < 4u; ++i)
		if (m.rap.items[i].overflows) {
			printf("      deborde : %s \"%s\" rect (%.0f,%.0f %.0fx%.0f)\n", m.rap.items[i].role.CStr(),
				   m.rap.items[i].id.CStr(), m.rap.items[i].rect.x, m.rap.items[i].rect.y, m.rap.items[i].rect.w,
				   m.rap.items[i].rect.h);
			++vus;
		}
	printf("  apparence  : %u lue(s), %u peinte(s), %u NON peinte(s)\n", m.rap.readAppearances,
		   m.rap.paintedAppearances, m.rap.unpaintedAppearances);
	const bool ok = m.lu && v.errors == 0u && m.rap.unknownRoles == 0u && m.rap.unfilledHosts == 0u &&
					m.rap.zonesWithoutPanel == 0u && m.rap.mounted > 0u;
	// ⚠️ UN HOTE NON REMPLI N'EST PAS UNE FAUTE DU DOCUMENT quand l'hote est ce
	//    banc, qui n'en remplit aucun : c'est pourquoi le verdict le compte a part
	//    et que la ligne ci-dessus le dit. Pour le jeu d'epreuve de l'IA, les
	//    documents produits ne declarent ni `Host` ni `DockSpace` -- si un jour ils
	//    en declarent, ce verdict devra recevoir un hote, et non etre assoupli.
	printf("  VERDICT    : %s\n", ok ? "MONTE" : "REFUSE");
	return ok ? 0 : 1;
}

int main(int argc, char **argv) {
	const char *root = "Applications/NKUIDesign/exemples";
	// ⚠️ `--png=` SE LIT AVANT `--monter=`, ET CE N'EST PAS UN DETAIL D'ORDRE :
	//    `--monter=` REND. Une boucle qui le traitait en premier faisait sortir le
	//    programme avant d'avoir lu `--png=`, et l'image demandee n'etait jamais
	//    ecrite -- sans un mot. Une option silencieusement ignoree est la forme la
	//    moins visible du « declarer n'est pas livrer ».
	for (int32 a = 1; a < (int32)argc; ++a) {
		// `--png=<dossier>` : ecrire une image par fichier monte. OPT-IN.
		if (argv[a][0] == '-' && argv[a][1] == '-' && argv[a][2] == 'p' && argv[a][3] == 'n' && argv[a][4] == 'g' &&
			argv[a][5] == '=')
			g_pngDir = argv[a] + 6;
		else if (argv[a][0] != '-')
			root = argv[a];
	}
	for (int32 a = 1; a < (int32)argc; ++a) {
		if (argv[a][0] == '-' && argv[a][1] == '-' && argv[a][2] == 'm' && argv[a][3] == 'o' && argv[a][4] == 'n' &&
			argv[a][5] == 't' && argv[a][6] == 'e' && argv[a][7] == 'r' && argv[a][8] == '=')
			return MountOneFile(argv[a] + 9);
	}
	printf("=== NKGuiMonteTest : le format .nkgui MONTE et DESSINE (sans fenetre, sans GPU) ===\n");
	printf("    corpus : %s\n", root);

	char path[1024];
	char dossier[1024];

	// =====================================================================
	// (m0) LE ZERO DU COMPTEUR DE PIXELS -- AVANT TOUT LE RESTE
	// =====================================================================
	// La police, chargee AVANT toute mesure.
	g_fontOk = g_font.LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, 15.f, false);
	printf("    police embarquee : %s (atlas %dx%d)\n", g_fontOk ? "chargee" : "ABSENTE", g_font.atlasW, g_font.atlasH);

	printf("\n-- (m0) le compteur de pixels prouve son ZERO, puis son ECHELLE\n");
	{
		NkGuiDrawListRaster ras;
		Check(g_fontOk && g_font.Valid(), "la police embarquee est chargee (sans elle, un Text ne peint rien)");
		Check(ras.Init(64, 64), "la cible hors ecran s'alloue (64x64)");
		ras.Erase(kBackground);

		// ZERO : une liste de dessin VIDE ne peint rien. Un compteur qui rend
		// autre chose que 0 ici rendrait n'importe quoi partout ailleurs.
		NkGuiDrawList empty;
		empty.Reset();
		(void)ras.Rasterize(empty);
		CheckEq(CountPaintedPixels(ras, kBackground), 0u, "ZERO : liste vide -> 0 pixel peint");

		// ECHELLE : un rectangle de 10x10 pose a (5,5) peint EXACTEMENT 100 px.
		// Un compteur juste sur zero peut encore etre faux d'un facteur.
		NkGuiDrawList un;
		un.Reset();
		un.AddRectFilled(NkRect{5.f, 5.f, 10.f, 10.f}, NkColor{255, 128, 0, 255});
		(void)ras.Rasterize(un);
		CheckEq(CountPaintedPixels(ras, kBackground), 100u, "ECHELLE : un rect 10x10 -> exactement 100 px");

		// ET LE FOND N'EST PAS LA COULEUR DU RECT : sinon le compteur mesurerait
		// la couleur, pas la couverture.
		Check(ras.Pixel(6, 6) != kBackground, "le pixel interieur a bien change");
		Check(ras.Pixel(60, 60) == kBackground, "le pixel exterieur est reste le fond");
	}

	// =====================================================================
	// (m1) L'ANALYSEUR LIT LES HUIT SECTIONS
	// =====================================================================
	printf("\n-- (m1) les dix valides s'analysent, et le compte est celui du fichier\n");
	uint32 totW = 0, totB = 0, totA = 0, totalMounted = 0;
	uint32 totApp = 0, totalStates = 0, totalUnknown = 0;
	for (uint32 i = 0; i < kValidCount; ++i) {
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, kValid[i].name);
		const Edit m = MountFile(path, 400, 600);
		printf("   %s\n", kValid[i].name);
		Check(m.lu, "   se lit");
		if (!m.lu) {
			printf("        refus : %s %s\n", m.err.code.CStr(), m.err.message.CStr());
			continue;
		}
		CheckEq(m.rap.widgets, kValid[i].widgets, "   widgets");
		CheckEq(m.rap.behaviors, kValid[i].behaviors, "   behaviors");
		CheckEq(m.rap.animations, kValid[i].animations, "   animations");
		CheckEq(m.rap.readAppearances, kValid[i].appearances, "   blocs d'apparence");
		CheckEq(m.rap.unappliedStates, kValid[i].nonRestStates, "   etats hors repos (lus, comptes, JAMAIS peints)");
		// ⚠️ CE CONTROLE-CI EXISTE PARCE QU'UNE MUTATION A SURVECU. Faire compter
		//    les blocs `appearance` comme des widgets ne faisait rougir personne :
		//    ils tombaient dans `unknownRoles`, un compteur que le banc ne lisait
		//    nulle part. Un compteur que personne ne regarde ne garde rien.
		CheckEq(m.rap.unknownRoles, 0u, "   aucun role hors vocabulaire");
		totW += m.rap.widgets;
		totB += m.rap.behaviors;
		totA += m.rap.animations;
		totalMounted += m.rap.mounted;
		totApp += m.rap.readAppearances;
		totalStates += m.rap.unappliedStates;
		totalUnknown += m.rap.unknownRoles;
	}
	printf("\n   TOTAL corpus valide\n");
	CheckEq(totW, 37u, "   37 widgets sur les dix fichiers");
	CheckEq(totB, 3u, "   3 behaviors");
	CheckEq(totA, 1u, "   1 animation");
	CheckEq(totApp, 11u, "   11 blocs d'apparence (07 en porte 3, 10 en porte 8)");
	CheckEq(totalStates, 8u, "   8 etats hors repos, lus et comptes, aucun peint");
	CheckEq(totalUnknown, 0u, "   zero role hors vocabulaire sur tout le corpus");

	// NEGATIF de (m1) : un fichier VIDE (l'en-tete seul) est un document VALIDE
	// a zero widget -- pas un plantage, pas un refus.
	printf("\n   negatif (m1) : un document sans widget\n");
	{
		const char *empty = "nkgui 0.3\n";
		const Edit m = MountText(empty, 10u, 200, 200);
		Check(m.lu, "   l'en-tete seul se lit (document valide)");
		CheckEq(m.rap.widgets, 0u, "   zero widget");
		CheckEq(m.pixels, 0u, "   et il ne peint rien");
	}

	// =====================================================================
	// (m2) LES ONZE FAUTIFS SONT REFUSES, ET LA FAMILLE COMPTE
	// =====================================================================
	printf("\n-- (m2) `refuses_a_la_lecture/` : l'analyse ECHOUE, et elle NOMME sa raison\n");
	uint32 refusedOk = 0;
	for (uint32 i = 0; i < kReadRefusedCount; ++i) {
		Join(dossier, sizeof(dossier), root, "/fautifs/refuses_a_la_lecture/");
		Join(path, sizeof(path), dossier, kReadRefused[i]);
		File f = Read(path);
		if (!f.ok) {
			Check(false, kReadRefused[i]);
			continue;
		}
		NkArchive doc;
		NkGuiDiag err;
		const bool lu = NkGuiArchive::Read(f.data, f.size, doc, err);
		const bool namedReason = !lu && err.code.Size() > 0 && err.message.Size() > 0;
		printf("   %s\n", kReadRefused[i]);
		Check(!lu, "   REFUSE a la lecture");
		Check(namedReason, "   la raison est nommee");
		if (namedReason) {
			printf("        %s ligne %u colonne %u : %s\n", err.code.CStr(), err.line, err.column, err.message.CStr());
			++refusedOk;
		}
		Release(f);
	}
	CheckEq(refusedOk, kReadRefusedCount, "   les 5 refus a la lecture, chacun avec sa raison");

	printf("\n-- (m2) `signales_par_la_validation/` : ils SE LISENT, et la faute est SIGNALEE\n");
	printf("        (confondre les deux familles serait aussi faux que de les accepter)\n");
	uint32 flaggedOk = 0;
	for (uint32 i = 0; i < kValidationFlaggedCount; ++i) {
		Join(dossier, sizeof(dossier), root, "/fautifs/signales_par_la_validation/");
		Join(path, sizeof(path), dossier, kValidationFlagged[i]);
		File f = Read(path);
		if (!f.ok) {
			Check(false, kValidationFlagged[i]);
			continue;
		}
		NkArchive doc;
		NkGuiDiag err;
		const bool lu = NkGuiArchive::Read(f.data, f.size, doc, err);
		printf("   %s\n", kValidationFlagged[i]);
		Check(lu, "   SE LIT (il doit rester ouvrable pour etre reparable)");
		if (lu) {
			NkVector<NkGuiDiag> diags;
			const nkuidesign::guifmt::NkGValidateResult r = nkuidesign::guifmt::NkGValidate(doc, diags);
			Check(r.errors > 0u, "   et la validation le SIGNALE");
			if (r.errors > 0u) {
				for (uint32 k = 0; k < (uint32)diags.Size(); ++k)
					printf("        %s ligne %u : %s\n", diags[k].code.CStr(), diags[k].line, diags[k].message.CStr());
				++flaggedOk;
			}
		}
		Release(f);
	}
	CheckEq(flaggedOk, kValidationFlaggedCount, "   les 6 signalements, chacun avec sa raison");

	// NEGATIF de (m2) : un fichier VALIDE ne doit declencher AUCUNE erreur. Sans
	// cette moitie, une validation qui crierait sur tout serait verte ci-dessus.
	printf("\n   negatif (m2) : les dix valides ne declenchent AUCUNE erreur\n");
	{
		uint32 errorsOnValid = 0, warnings = 0;
		for (uint32 i = 0; i < kValidCount; ++i) {
			Join(dossier, sizeof(dossier), root, "/valides/");
			Join(path, sizeof(path), dossier, kValid[i].name);
			File f = Read(path);
			if (!f.ok)
				continue;
			NkArchive doc;
			NkGuiDiag err;
			if (NkGuiArchive::Read(f.data, f.size, doc, err)) {
				NkVector<NkGuiDiag> diags;
				const nkuidesign::guifmt::NkGValidateResult r = nkuidesign::guifmt::NkGValidate(doc, diags);
				if (r.errors > 0u) {
					printf("      %s : %u erreur(s)\n", kValid[i].name, r.errors);
					for (uint32 k = 0; k < (uint32)diags.Size(); ++k)
						printf("        %s : %s\n", diags[k].code.CStr(), diags[k].message.CStr());
				}
				errorsOnValid += r.errors;
				warnings += r.warnings;
			}
			Release(f);
		}
		CheckEq(errorsOnValid, 0u, "   zero erreur sur le corpus valide");
		// Deux avertissements sont VOULUS et documentes : W-ROLE-ALIAS (06) et
		// W-FOCUS-ANNEAU (10). Les exiger, c'est refuser qu'ils disparaissent en
		// silence -- un avertissement perdu ne se remarque jamais.
		CheckEq(warnings, 2u, "   exactement 2 avertissements VOULUS (06 alias, 10 focus)");
	}

	// =====================================================================
	// (m3) CA DESSINE
	// =====================================================================
	printf("\n-- (m3) le document monte et PEINT des pixels\n");
	Join(dossier, sizeof(dossier), root, "/valides/");
	Join(path, sizeof(path), dossier, "01_panneau_reglages.nkgui");
	const Edit m01 = MountFile(path, 400, 600);
	{
		Check(m01.lu, "   01_panneau_reglages se lit");
		CheckEq(m01.rap.mounted, 11u, "   les 11 widgets ont TOUS appele une fonction NKGui");
		Check(m01.pixels > 0u, "   il peint des pixels");
		printf("        pixels peints : %u sur %u ;  dont CONTENU (hors aplat) : %u\n", m01.pixels, 400u * 600u,
			   m01.content);
		// Le compte brut ne dit presque rien ici : le `Panel` couvre toute la region,
		// donc 239980 px sur 240000 resteraient verts meme si AUCUN widget ne
		// dessinait. C'est le CONTENU -- ce qui n'est ni le fond de la cible ni
		// l'aplat du panneau -- qui temoigne.
		Check(m01.content > 0u, "   et du CONTENU se peint PAR-DESSUS l'aplat du panneau");
		CheckEq(m01.unknownTextures, 0u, "   aucune commande texturee sans sa texture");
	}

	// Les dix fichiers montent. Un seul qui dessine ne prouve que lui.
	printf("\n   les dix fichiers du corpus valide montent\n");
	{
		uint32 draw_ok = 0, missingTextures = 0;
		for (uint32 i = 0; i < kValidCount; ++i) {
			Join(dossier, sizeof(dossier), root, "/valides/");
			Join(path, sizeof(path), dossier, kValid[i].name);
			char pngName[256];
			Join(pngName, sizeof(pngName), kValid[i].name, ".png");
			const Edit m = MountFile(path, 400, 600, pngName);
			if (m.lu && m.content > 0u)
				++draw_ok;
			missingTextures += m.unknownTextures;
			printf("      %-36s %7u px  contenu %6u  %2u/%2u montes\n", kValid[i].name, m.pixels, m.content,
				   m.rap.mounted, m.rap.widgets);
		}
		CheckEq(draw_ok, kValidCount, "   les 10 peignent du CONTENU");
		CheckEq(missingTextures, 0u, "   et aucune n'a peint une texture absente");
	}

	// =====================================================================
	// (m4) L'AGENCEMENT EST CELUI DU FICHIER
	// =====================================================================
	// NEGATIF du compteur de CONTENU : un panneau SEUL, sans un widget dedans.
	//
	// ⚠️ L'ATTENDU A ETE CORRIGE PAR LA MESURE, ET C'EST L'ATTENDU QUI AVAIT TORT.
	//    Il exigeait ZERO ; le banc a rendu 1988. 1988 n'est pas un bruit : c'est
	//    le PERIMETRE du panneau (2 x (400 + 600) = 2000, moins les coins).
	//    `PanelBackground` peint « un rectangle theme + UN BORD », et ce bord
	//    n'est ni le fond de la cible ni l'aplat -- il EST du contenu, a juste
	//    titre. L'attendu est donc derive de la geometrie : un panneau vide peint
	//    son contour, et rien de la surface.
	printf("\n   negatif (m3) : un Panel VIDE peint son aplat et son CONTOUR, rien de plus\n");
	{
		const char *single = "nkgui 0.3\nwidgets {\n  Panel \"p\" { }\n}\n";
		uint32 n = 0;
		while (single[n])
			++n;
		const Edit m = MountText(single, n, 400, 600);
		Check(m.lu, "   le document se lit");
		CheckEq(m.rap.widgets, 1u, "   un seul widget");
		Check(m.pixels > 0u, "   l'aplat du panneau EST peint");
		const uint32 perimetre = 2u * (400u + 600u);
		printf("        contenu d'un panneau vide : %u px (perimetre attendu ~%u)\n", m.content, perimetre);
		Check(m.content > 0u && m.content <= perimetre, "   le contenu d'un panneau VIDE ne depasse pas son CONTOUR");
		// Et la moitie qui compte : le document complet en peint bien davantage.
		// Sans elle, un compteur bloque sur une petite valeur passerait aussi.
		Check(m01.content > 5u * m.content, "   le document COMPLET peint 5x plus de contenu qu'un panneau vide");
	}

	printf("\n-- (m4) l'agencement vient du fichier : la VBox `colonne` a gap = 8\n");
	{
		// L'attendu est DERIVE, pas recopie : on relit le `gap` dans le fichier et
		// on exige que l'ecart entre deux rangees consecutives de la VBox le
		// contienne. Un attendu en dur se perimerait a la premiere retouche du
		// theme (ItemHeight n'est pas une constante de ce banc).
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "01_panneau_reglages.nkgui");
		File f = Read(path);
		Check(f.ok, "   le fichier se lit");
		if (f.ok) {
			NkArchive doc;
			NkGuiDiag err;
			if (NkGuiArchive::Read(f.data, f.size, doc, err)) {
				// le `gap` ECRIT dans le fichier, retrouve dans l'archive
				float32 writtenGap = -1.f;
				const NkArchiveNode *body = NkGMountBody(doc);
				if (body)
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchiveNode *w = NkGMountBody(*body->array[i].object);
						if (!w)
							continue;
						for (uint32 k = 0; k < (uint32)w->array.Size(); ++k) {
							if (!w->array[k].IsObject() || !w->array[k].object)
								continue;
							const NkArchiveNode *p = NkGMountBody(*w->array[k].object);
							if (!p)
								continue;
							for (uint32 j = 0; j < (uint32)p->array.Size(); ++j)
								if (p->array[j].IsObject() && p->array[j].object)
									writtenGap = NkGCount(*p->array[j].object, "gap", -1.f);
						}
					}
				printf("        gap lu DANS le fichier : %.1f\n", (double)writtenGap);
				Check(Abs(writtenGap - 8.f) < 0.001f, "   le gap lu dans le fichier vaut bien 8");
			}
			Release(f);
		}

		// Les rangees sont empilees, dans l'ordre du fichier, sans se chevaucher.
		// ⚠️ L'EMPILEMENT NE SE MESURE QUE SOUS UN AXE VERTICAL. Le premier releve
		//    comptait « 1 chevauchement » sur un document correct : les deux
		//    boutons de la `HBox "actions"` PARTAGENT leur y par construction,
		//    c'est ce qu'une rangee horizontale veut dire. Mesurer un empilement
		//    dessus, c'est mesurer la mauvaise chose et appeler defaut ce qui est
		//    le comportement demande par le fichier.
		uint32 stacked = 0, chevauchements = 0;
		float32 prevDown = -1.f;
		for (uint32 i = 0; i < (uint32)m01.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = m01.rap.items[i];
			if (it.container || it.rect.h <= 0.f || it.horizontalAxis)
				continue;
			if (prevDown >= 0.f) {
				if (it.rect.y + 0.001f < prevDown)
					++chevauchements;
				else
					++stacked;
			}
			prevDown = it.rect.y + it.rect.h;
		}
		printf("        rangees empilees : %u, chevauchements : %u\n", stacked, chevauchements);
		Check(stacked > 0u, "   les rangees s'empilent dans l'ordre du fichier");
		CheckEq(chevauchements, 0u, "   et AUCUNE ne chevauche la precedente");

		// ── (a) LA LOI D'EMPILEMENT, ENONCEE EN ENTIER ────────────────────────
		// y(i+1) - (y(i) + h(i)) == gap, pour toutes les rangees consecutives de
		// la colonne -- pas seulement pour la premiere paire. Le `gap` vient du
		// fichier (lu ci-dessus), la profondeur vient du rapport : rien en dur.
		{
			uint32 paires = 0, conforming = 0;
			const NkGuiMountItem *prec = nullptr;
			for (uint32 i = 0; i < (uint32)m01.rap.items.Size(); ++i) {
				const NkGuiMountItem &it = m01.rap.items[i];
				if (it.container || it.horizontalAxis || it.rect.h < 0.f)
					continue;
				if (prec && prec->depth == it.depth) {
					++paires;
					const float32 gap = it.rect.y - (prec->rect.y + prec->rect.h);
					if (Abs(gap - 8.f) < 0.01f)
						++conforming;
					else
						printf("        rangee '%s' : ecart %.2f (attendu 8.00 = le gap du fichier)\n", it.id.CStr(),
							   (double)gap);
				}
				prec = &it;
			}
			printf("        loi d'empilement : %u paires conformes sur %u\n", conforming, paires);
			Check(paires > 0u, "   la colonne a des rangees consecutives a comparer");
			CheckEq(conforming, paires, "   TOUTES respectent y(i+1) = y(i) + h(i) + gap");
		}

		// ── (b) LE SPACER PREND LA TAILLE ECRITE ──────────────────────────────
		// `Spacer "vide" { size = 12 }`. La mutation M7 (le monteur ignore `size`)
		// ne faisait rougir personne avant ce controle.
		{
			bool found = false;
			float32 height = -1.f;
			for (uint32 i = 0; i < (uint32)m01.rap.items.Size(); ++i) {
				const NkGuiMountItem &it = m01.rap.items[i];
				if (it.role.Compare(NkString("Spacer")) == 0) {
					found = true;
					height = it.rect.h;
					break;
				}
			}
			Check(found, "   le Spacer du fichier est bien monte");
			printf("        Spacer 'vide' : hauteur %.2f (le fichier ecrit size = 12)\n", (double)height);
			Check(found && Abs(height - 12.f) < 0.01f, "   et il prend EXACTEMENT les 12 px ecrits dans le fichier");
		}

		// LA MUTATION DEMANDEE : une seule valeur change dans le fichier
		// (`gap = 8` -> `gap = 0`), et la mesure doit BOUGER de la quantite
		// attendue -- 8 px de moins entre deux rangees de la VBox.
		printf("\n   negatif (m4) : `gap = 8` -> `gap = 0`, la mesure DOIT bouger\n");
		File f2 = Read(path);
		if (f2.ok) {
			// substitution du seul `gap = 8` du document
			for (uint32 i = 0; i + 8u < f2.size; ++i) {
				if (f2.data[i] == 'g' && f2.data[i + 1] == 'a' && f2.data[i + 2] == 'p' && f2.data[i + 3] == ' ' &&
					f2.data[i + 4] == '=' && f2.data[i + 5] == ' ' && f2.data[i + 6] == '8') {
					f2.data[i + 6] = '0';
					break;
				}
			}
			const Edit mut = MountText(f2.data, f2.size, 400, 600);
			Check(mut.lu, "   le fichier mute se lit encore");
			CheckEq(mut.rap.widgets, 11u, "   il porte toujours 11 widgets (seul le gap a change)");
			Check(mut.fingerprint != m01.fingerprint, "   l'IMAGE a change (empreinte differente)");

			// L'ecart entre deux rangees consecutives a diminue d'exactement 8 px.
			float32 gap0 = -1.f, gap1 = -1.f;
			float32 prec = -1.f;
			for (uint32 i = 0; i < (uint32)m01.rap.items.Size(); ++i) {
				const NkGuiMountItem &it = m01.rap.items[i];
				if (it.container || it.rect.h <= 0.f || it.horizontalAxis)
					continue;
				if (prec >= 0.f && gap0 < 0.f)
					gap0 = it.rect.y - prec;
				prec = it.rect.y;
			}
			prec = -1.f;
			for (uint32 i = 0; i < (uint32)mut.rap.items.Size(); ++i) {
				const NkGuiMountItem &it = mut.rap.items[i];
				if (it.container || it.rect.h <= 0.f || it.horizontalAxis)
					continue;
				if (prec >= 0.f && gap1 < 0.f)
					gap1 = it.rect.y - prec;
				prec = it.rect.y;
			}
			printf("        ecart entre rangees : gap=8 -> %.2f ;  gap=0 -> %.2f ;  delta %.2f\n", (double)gap0,
				   (double)gap1, (double)(gap0 - gap1));
			Check(gap0 > 0.f && gap1 > 0.f && Abs((gap0 - gap1) - 8.f) < 0.01f,
				  "   l'ecart a diminue d'EXACTEMENT 8 px, la quantite ecrite dans le fichier");
			Release(f2);
		}

		// NEGATIF DE L'EMPREINTE : deux montages du MEME texte doivent rendre
		// deux images identiques AU BIT. Sans ce controle, l'empreinte pourrait
		// differer a chaque passage et le test ci-dessus serait vert pour rien.
		printf("\n   negatif (m4) : deux montages du meme fichier -> identiques AU BIT\n");
		{
			const Edit a = MountFile(path, 400, 600);
			const Edit b = MountFile(path, 400, 600);
			Check(a.lu && b.lu, "   les deux montages se lisent");
			CheckEq(b.fingerprint, a.fingerprint, "   meme empreinte au bit");
			CheckEq(b.pixels, a.pixels, "   meme nombre de pixels peints");
		}
	}

	// =====================================================================
	// =====================================================================
	// (i1)(i2)(i3) LES TROIS INFIDELITES TROUVEES PAR LES IMAGES
	//
	// Elles n'ont ete vues par AUCUN des 138 criteres precedents. Chacune recoit
	// ici le critere qui l'aurait attrapee, et chacun a ete verifie ROUGE sur le
	// code d'avant (campagne de mutations i1/i2/i3).
	// =====================================================================
	printf("\n-- (i1) le curseur part de la valeur du fichier, DANS ses bornes\n");
	{
		// Le fichier ecrit `min = 0.5, max = 3.0` et AUCUNE `value`. La valeur
		// montee doit donc etre 0.5 -- la borne basse ECRITE -- et non 0.
		float32 view = -1.f;
		bool found = false;
		for (uint32 i = 0; i < (uint32)m01.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = m01.rap.items[i];
			if (it.role.Compare(NkString("Slider")) == 0 && it.aValue) {
				view = it.value;
				found = true;
				break;
			}
		}
		Check(found, "   le curseur du fichier est monte et porte une valeur");
		// L'attendu est LU dans le fichier, pas recopie ici.
		float32 vmin = -1.f, vmax = -1.f;
		{
			Join(dossier, sizeof(dossier), root, "/valides/");
			Join(path, sizeof(path), dossier, "01_panneau_reglages.nkgui");
			File f = Read(path);
			if (f.ok) {
				NkArchive doc;
				NkGuiDiag err;
				if (NkGuiArchive::Read(f.data, f.size, doc, err))
					FindSliderBounds(doc, vmin, vmax);
				Release(f);
			}
		}
		printf("        bornes LUES dans le fichier : [%.2f, %.2f] ; valeur montee : %.2f\n", (double)vmin,
			   (double)vmax, (double)view);
		Check(vmin >= 0.f && vmax > vmin, "   les bornes se lisent dans le fichier");
		Check(found && view >= vmin - 0.001f && view <= vmax + 0.001f,
			  "   la valeur montee est DANS les bornes ecrites");
		Check(found && Abs(view - vmin) < 0.001f, "   sans `value`, elle vaut EXACTEMENT la borne basse du fichier");

		// ⚠️ ET LA MESURE EN PIXELS, QUI NE SUFFIT PAS -- c'est dit, pas cache.
		//    `SliderFloat` borne t = (v - min)/(max - min) a [0,1] : 0.0 et 0.5
		//    tombent tous deux a l'extremite gauche du rail. Une mesure de la
		//    poignee sur CE fichier rend le meme pixel avant et apres le
		//    correctif. Elle est donc faite sur un document ou elle SEPARE.
		{
			const char *doc1 = "nkgui 0.3\nwidgets {\n  Slider \"s\" { min = 0, max = 10, value = 5 }\n}\n";
			const char *doc2 = "nkgui 0.3\nwidgets {\n  Slider \"s\" { min = 0, max = 10, value = 2.5 }\n}\n";
			uint32 n1 = 0, n2 = 0;
			while (doc1[n1])
				++n1;
			while (doc2[n2])
				++n2;

			// ⚠️ LA POIGNEE SE REPERE PAR SA COULEUR, PAS PAR SA ZONE. Un premier
			//    releve prenait le centre de gravite de toute la bande -- rail,
			//    remplissage et libelle compris -- et la poignee y pesait si peu
			//    que 25 % de course ne deplacait le chiffre que de 2,91 px. Le
			//    critere passait, et il serait passe aussi pour 1 px. La couleur
			//    de la poignee au repos est `theme.buttonHover` ; on la prend au
			//    theme, on ne la recopie pas.
			NkGuiContext ref;
			const NkColor cp = ref.theme.buttonHover;
			g_targetColor = ((uint32)cp.r << 24) | ((uint32)cp.g << 16) | ((uint32)cp.b << 8) | (uint32)cp.a;
			const Edit a = MountText(doc1, n1, 400, 200);
			const Edit b = MountText(doc2, n2, 400, 200);
			g_targetColor = 0u;

			printf("        poignee : value=5 -> X %.2f (%u px) ;  value=2.5 -> X %.2f (%u px)\n", (double)a.handleX,
				   a.handleN, (double)b.handleX, b.handleN);
			Check(a.lu && b.lu, "   les deux documents de mesure se lisent");
			Check(a.handleN > 0u && b.handleN > 0u, "   la poignee est localisable par sa couleur dans les deux");

			// L'ECART ATTENDU EST DERIVE, pas recopie : la course vaut
			// `track.w = max(largeur * 0.55, 40)` et les deux documents ecrivent
			// `min = 0, max = 10` avec `value` 5 puis 2.5, soit un quart de course.
			const float32 itemWidth = 400.f - 2.f * ref.layout.padding;
			const float32 trackW = (itemWidth * 0.55f > 40.f) ? itemWidth * 0.55f : 40.f;
			const float32 expected = trackW * 0.25f;
			const float32 mesure = a.handleX - b.handleX;
			printf("        ecart mesure %.2f px, attendu ~%.2f (quart de course sur %.1f)\n", (double)mesure,
				   (double)expected, (double)trackW);
			Check(mesure > 0.f, "   NEGATIF : une valeur plus basse met la poignee A GAUCHE");
			Check(Abs(mesure - expected) < 6.f,
				  "   et elle se deplace de la FRACTION DE COURSE attendue, pas d'un pixel");
		}
	}

	printf("\n-- (i2) un `placeholder` ne se peint PAS comme une saisie\n");
	{
		// Le plus trompeur des trois : rien ne distinguait une invite d'une
		// valeur reelle. Le critere compare les COULEURS peintes.
		const char *invite = "nkgui 0.3\nwidgets {\n  TextField \"t\" { placeholder = \"Filtrer...\" }\n}\n";
		const char *saisie = "nkgui 0.3\nwidgets {\n  TextField \"t\" { value = \"Filtrer...\" }\n}\n";
		uint32 n1 = 0, n2 = 0;
		while (invite[n1])
			++n1;
		while (saisie[n2])
			++n2;
		// La bande du CHAMP : le texte commence a `field.x + 6`, c'est-a-dire au
		// padding de la region plus le padding interne du champ. On s'arrete bien
		// avant le libelle, qui est peint APRES la fin du champ.
		NkGuiContext refZ;
		g_lumX0 = (int32)refZ.layout.padding;
		g_lumX1 = g_lumX0 + 140;
		g_keepPixels = true;
		const Edit a = MountText(invite, n1, 400, 120);
		const Edit b = MountText(saisie, n2, 400, 120);
		printf("        bande de mesure : x de %d a %d (le champ, PAS son libelle)\n", (int32)refZ.layout.padding,
			   (int32)refZ.layout.padding + 140);
		Check(a.lu && b.lu, "   les deux documents se lisent");

		// ⚠️ LE TIERS TEMOIN, ET IL MANQUAIT. « contenu > 0 » etait satisfait par le
		//    CADRE du champ : un champ vide en peint deja un. Le critere restait donc
		//    vert quand l'invite n'etait pas peinte DU TOUT -- la deuxieme forme du
		//    defaut (mutation i2b). La reference est un champ SANS placeholder ni
		//    valeur : c'est la seule chose qui dise si l'invite a ete peinte.
		//    Meme forme que le negatif de (i3), ou `title = ""` sert de reference.
		const char *nu = "nkgui 0.3\nwidgets {\n  TextField \"t\" { }\n}\n";
		uint32 n3 = 0;
		while (nu[n3])
			++n3;
		g_lumX0 = (int32)refZ.layout.padding;
		g_lumX1 = g_lumX0 + 140;
		const Edit z = MountText(nu, n3, 400, 120);
		// Le meme document, monte une seconde fois : c'est le ZERO du comparateur.
		const Edit z2 = MountText(nu, n3, 400, 120);
		g_keepPixels = false;
		g_lumX0 = 0;
		g_lumX1 = 0;
		Check(z.lu && z2.lu, "   le champ nu se lit");
		// ⚠️ LE ZERO DU COMPARATEUR, PROUVE AVANT DE S'EN SERVIR. Deux montages du
		//    MEME document ne doivent differer d'aucun pixel. Sans ce controle, un
		//    comparateur qui rendrait n'importe quoi ferait passer les deux
		//    suivants pour des preuves.
		CheckEq(DifferingPixels(z, z2), 0u, "   ZERO : deux montages du champ nu ne different pas");
		const uint32 dPrompt = DifferingPixels(z, a);
		const uint32 dInput = DifferingPixels(z, b);
		printf("        pixels changes par rapport au champ nu : invite %u | saisie %u\n", dPrompt, dInput);
		// ⚠️ POURQUOI UNE COMPARAISON D'IMAGES ET PAS UN COMPTE. Deux mesures ont
		//    echoue avant celle-ci, et pour la MEME raison structurelle : elles
		//    comptaient les pixels differant d'une couleur de reference dans une
		//    zone. Or le texte d'un champ est peint DANS le champ, sur des pixels
		//    qui differaient deja de cette reference -- champ nu, invite et saisie
		//    rendaient tous 9773, puis tous 3770. Repeindre un pixel deja compte
		//    ne change aucun compte. Seule la comparaison de deux images voit un
		//    changement de COULEUR au lieu d'un changement de SURFACE.
		Check(dPrompt > 0u, "   l'invite du fichier PEINT quelque chose qu'un champ nu n'a pas");
		Check(dInput > 0u, "   une saisie aussi (contre-epreuve)");
		// MEME texte, MEMES pixels de fond : si les deux images sont identiques,
		// c'est que l'invite est peinte comme une saisie -- le defaut d'origine.
		Check(a.fingerprint != b.fingerprint, "   et elle ne se peint PAS comme une saisie (images differentes)");
		// ⚠️ « IMAGES DIFFERENTES » NE DIT PAS POURQUOI. Le releve le montre
		//    crument : l'invite et la saisie peignent EXACTEMENT le meme nombre
		//    de pixels, au meme endroit. **Seule la couleur change**, et c'est
		//    justement ce qu'il faut mesurer. La luminance du texte peint doit
		//    valoir celle de `textDisabled` pour l'invite, celle de `theme.text`
		//    pour la saisie -- les deux prises AU THEME.
		NkGuiContext ref2;
		const float32 grayLum =
			Luminance(((uint32)ref2.theme.textDisabled.r << 24) | ((uint32)ref2.theme.textDisabled.g << 16) |
					  ((uint32)ref2.theme.textDisabled.b << 8) | 255u);
		const float32 normalLum = Luminance(((uint32)ref2.theme.text.r << 24) | ((uint32)ref2.theme.text.g << 16) |
											((uint32)ref2.theme.text.b << 8) | 255u);
		printf("        invite : %u px, luminance %.1f  |  saisie : %u px, luminance %.1f\n", a.content,
			   (double)a.maxContentLum, b.content, (double)b.maxContentLum);
		printf("        theme : textDisabled %.1f, text %.1f\n", (double)grayLum, (double)normalLum);
		Check(normalLum > grayLum, "   le theme distingue bien les deux couleurs");
		Check(a.maxContentLum < b.maxContentLum, "   l'invite est peinte PLUS SOMBRE que la saisie");
		Check(Abs(a.maxContentLum - grayLum) < Abs(a.maxContentLum - normalLum),
			  "   et sa couleur est celle du texte GRISE, pas celle d'une saisie");
		Check(Abs(b.maxContentLum - normalLum) < Abs(b.maxContentLum - grayLum),
			  "   NEGATIF : la vraie saisie, elle, porte la couleur du texte normal");
		// Le champ est declare VIDE : ce qu'on voit dedans est une invite.
		bool emptySeen = false, fullSeen = false;
		for (uint32 i = 0; i < (uint32)a.rap.items.Size(); ++i)
			if (a.rap.items[i].role.Compare(NkString("TextField")) == 0)
				emptySeen = a.rap.items[i].emptyField;
		for (uint32 i = 0; i < (uint32)b.rap.items.Size(); ++i)
			if (b.rap.items[i].role.Compare(NkString("TextField")) == 0)
				fullSeen = !b.rap.items[i].emptyField;
		Check(emptySeen, "   le champ a invite est declare VIDE");
		Check(fullSeen, "   NEGATIF : le champ a `value` est declare NON vide");
	}

	printf("\n-- (i3) le `title` du Panel est peint\n");
	{
		// Attendu : le titre ajoute des pixels. Negatif : `title` vide -> retour
		// au compte d'avant, AU BIT.
		const char *with = "nkgui 0.3\nwidgets {\n  Panel \"p\" { title = \"Reglages\" }\n}\n";
		const char *without = "nkgui 0.3\nwidgets {\n  Panel \"p\" { title = \"\" }\n}\n";
		uint32 n1 = 0, n2 = 0;
		while (with[n1])
			++n1;
		while (without[n2])
			++n2;
		const Edit a = MountText(with, n1, 400, 200);
		const Edit b = MountText(without, n2, 400, 200);
		Check(a.lu && b.lu, "   les deux documents se lisent");
		printf("        contenu : avec titre %u px ;  sans titre %u px\n", a.content, b.content);
		Check(a.content > b.content, "   le titre AJOUTE des pixels de texte");
		Check(a.fingerprint != b.fingerprint, "   et l'image change");
		// NEGATIF au bit : un `title` vide rend EXACTEMENT l'image d'un Panel sans
		// `title` du tout. Un monteur qui reserverait la place du titre meme vide
		// rougirait ici.
		const char *none = "nkgui 0.3\nwidgets {\n  Panel \"p\" { }\n}\n";
		uint32 n3 = 0;
		while (none[n3])
			++n3;
		const Edit c = MountText(none, n3, 400, 200);
		CheckEq(b.fingerprint, c.fingerprint, "   NEGATIF : `title` vide == pas de `title`, AU BIT");
	}

	printf("\n-- (m5) LA ZONE HOTE : l'application remplit, et ce que personne ne remplit SE VOIT\n");
	{
		// ⚠️ LA FRONTIERE DU FORMAT, ET ELLE SE MESURE. Un `Host` est un rectangle que
		//    l'APPLICATION peint. Trois choses doivent etre vraies a la fois :
		//      1. ce que l'hote peint est LA, a la place que le document lui a donnee ;
		//      2. ce que personne ne remplit NE PEINT PAS de faux contenu -- zero pixel
		//         de la signature -- et NE DISPARAIT PAS : un marqueur, et un compteur ;
		//      3. la zone se compte dans les deux cas.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "12_zone_hote.nkgui");

		// ── (a) L'HOTE REMPLIT « viseur3d », personne ne remplit « apercu_materiau »
		HostFiller hote;
		hote.target = "viseur3d";
		g_hooks = &hote;
		g_targetColor = kHostSignature;
		const Edit r = MountFile(path, 400, 600, "12_zone_hote_rempli");
		g_hooks = nullptr;
		g_targetColor = 0u;
		Check(r.lu, "   le document se lit");
		CheckEq(r.rap.unknownRoles, 0u, "   `Host` est du vocabulaire (0 role inconnu)");
		CheckEq(r.rap.hosts, 2u, "   DEUX zones hotes comptees");
		CheckEq(r.rap.unfilledHosts, 1u, "   UNE seule est restee non remplie");
		CheckEq(hote.remplis, 1u, "   l'hote n'a rempli QUE le nom qu'il connait");
		// Ce que l'hote a peint est a la place que le DOCUMENT lui a donnee, et sa
		// surface est celle du rectangle -- pas « des pixels quelque part ».
		const uint32 aire = (uint32)(hote.last.w * hote.last.h + 0.5f);
		printf("        zone rendue a l'hote : %.0fx%.0f a (%.0f, %.0f) -> %u px attendus ; %u peints\n",
			   (double)hote.last.w, (double)hote.last.h, (double)hote.last.x, (double)hote.last.y, aire, r.handleN);
		Check(hote.last.w > 1.f && hote.last.h > 1.f, "   la zone rendue a une surface");
		Check(r.handleN > 0u, "   la signature de l'hote EST dans l'image");
		// Tolerance : le rasteriseur peut perdre une bordure de pixels sur les bords,
		// et le texte du Panel peut recouvrir une partie de l'aplat.
		Check(r.handleN <= aire + 4u, "   et elle ne DEBORDE pas du rectangle du document");
		Check(r.handleN * 10u >= aire * 9u, "   elle en couvre au moins les neuf dixiemes");

		// ── (b) LE NEGATIF : personne ne remplit rien
		g_targetColor = kHostSignature;
		const Edit v = MountFile(path, 400, 600, "12_zone_hote_vide");
		g_targetColor = 0u;
		Check(v.lu, "   le meme document, sans aucun hote, se lit");
		CheckEq(v.rap.hosts, 2u, "   les DEUX zones se comptent quand meme");
		CheckEq(v.rap.unfilledHosts, 2u, "   et les DEUX sont declarees non remplies");
		CheckEq(v.handleN, 0u, "   ZERO pixel de la signature : aucun faux contenu");
		// Et elles ne disparaissent pas : le marqueur peint, donc l'image change.
		printf("        pixels peints : avec hote %u ; sans hote %u\n", r.pixels, v.pixels);
		Check(v.pixels > 0u, "   la zone vide PEINT quelque chose (son marqueur)");
		Check(v.fingerprint != r.fingerprint, "   et les deux images different");

		// ── (c) LE MARQUEUR SE MESURE DANS SA ZONE, PAS SUR L'IMAGE ENTIERE
		// Le temoin note le rectangle de la zone que personne ne remplit, puis on
		// recompte DANS ce rectangle. Le compteur d'image entiere, lui, rendait
		// 239 980 dans les deux cas : sature par l'aplat du Panel.
		HostWitness probe;
		probe.target = "apercu_materiau";
		g_hooks = &probe;
		g_keepPixels = true;
		const Edit t = MountFile(path, 400, 600);
		g_hooks = nullptr;
		g_keepPixels = false;
		Check(probe.vu, "   le temoin a bien vu passer la zone non remplie");
		const uint32 marker = CountPixelsInRect(t.px, 400, 600, probe.zone);
		printf("        zone non remplie : %.0fx%.0f a (%.0f, %.0f) -> %u px de marqueur\n", (double)probe.zone.w,
			   (double)probe.zone.h, (double)probe.zone.x, (double)probe.zone.y, marker);
		// ⚠️ CE CRITERE EST CELUI QUE LA MUTATION DOIT FAIRE ROUGIR.
		//    `NK_HOTE_MUTATION=sansmarqueur` retire le trace du marqueur : ce compte
		//    doit alors tomber a zero, et cette ligne doit ECHOUER. Une mutation qui
		//    survit dirait que le critere ne teste rien.
		Check(marker > 0u, "   le marqueur TRACE dans la zone (mutation : sansmarqueur)");
		Check(probe.zone.w > 1.f && probe.zone.h > 1.f, "   et la zone a une surface");
	}

	printf("\n-- (m6) LES TAILLES RELATIVES : le MEME document, DEUX fenetres, DEUX dispositions justes\n");
	{
		// ⚠️ C'EST LE MANQUE STRUCTUREL DE L'INVENTAIRE DU 17/09. `pos` et `size` sont en
		//    pixels absolus : un document qui decrirait NKCraft avec eux le figerait a
		//    UNE taille de fenetre, alors que sa disposition reelle est en fractions
		//    (0,16 et 0,29). Le critere est donc : le meme fichier, deux fenetres, et les
		//    largeurs suivent -- avec le PLANCHER qui mord dans la petite.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "13_tailles_relatives.nkgui");

		const Edit grand = MountFile(path, 1200, 800, "13_tailles_grand");
		const Edit little = MountFile(path, 800, 600, "13_tailles_petit");
		Check(grand.lu && little.lu, "   le document se lit dans les deux fenetres");
		CheckEq(grand.rap.unknownRoles, 0u, "   aucun role hors vocabulaire");

		// Les rectangles REELLEMENT montes, lus dans le releve -- jamais recalcules ici.
		float32 gG = -1.f, dG = -1.f, gP = -1.f, dP = -1.f;
		for (uint32 i = 0; i < (uint32)grand.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = grand.rap.items[i];
			if (it.id.Compare("gauche") == 0)
				gG = it.rect.w;
			if (it.id.Compare("droite") == 0)
				dG = it.rect.w;
		}
		for (uint32 i = 0; i < (uint32)little.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = little.rap.items[i];
			if (it.id.Compare("gauche") == 0)
				gP = it.rect.w;
			if (it.id.Compare("droite") == 0)
				dP = it.rect.w;
		}
		printf("        1200x800 : gauche %.0f px (attendu 192)   droite %.0f px (attendu 348)\n", (double)gG,
			   (double)dG);
		printf("         800x600 : gauche %.0f px (attendu 180, le PLANCHER mord)   droite %.0f px (attendu 232)\n",
			   (double)gP, (double)dP);
		Check(gG > 191.f && gG < 193.f, "   1200 : la colonne gauche fait 16 % (192 px)");
		Check(dG > 347.f && dG < 349.f, "   1200 : la colonne droite fait 29 % (348 px)");
		Check(gP > 179.f && gP < 181.f, "   800 : le PLANCHER de 180 px mord (128 -> 180)");
		Check(dP > 231.f && dP < 233.f, "   800 : la colonne droite suit (232 px)");
		// Et les deux dispositions sont DIFFERENTES : un document fige rendrait la meme.
		Check(gG != gP || dG != dP, "   les deux fenetres donnent deux dispositions differentes");

		// ── LE NEGATIF DE L'ABSOLU : `pos`+`size` ne suit PAS la fenetre ──
		const char *abs = "nkgui 0.3\nwidgets {\n  Panel \"racine\" { placement = absolute\n"
						  "    Panel \"fixe\" { pos = (10, 10), size = (200, 100) }\n  }\n}\n";
		uint32 na = 0;
		while (abs[na])
			++na;
		const Edit a1 = MountText(abs, na, 1200, 800);
		const Edit a2 = MountText(abs, na, 800, 600);
		float32 f1 = -1.f, f2 = -1.f;
		for (uint32 i = 0; i < (uint32)a1.rap.items.Size(); ++i)
			if (a1.rap.items[i].id.Compare("fixe") == 0)
				f1 = a1.rap.items[i].rect.w;
		for (uint32 i = 0; i < (uint32)a2.rap.items.Size(); ++i)
			if (a2.rap.items[i].id.Compare("fixe") == 0)
				f2 = a2.rap.items[i].rect.w;
		printf("        NEGATIF absolu : %.0f px dans les deux fenetres\n", (double)f1);
		Check(f1 > 199.f && f1 < 201.f, "   NEGATIF : un `size` absolu vaut 200 px");
		Check(f1 == f2, "   NEGATIF : et il vaut le MEME dans une autre fenetre");
	}
	printf("\n-- (m7) LA BANDE D'ONGLETS : montee, et c'est le SOULIGNEMENT de l'onglet actif qui le prouve\n");
	{
		// ⚠️ LE CRITERE EST UNE COULEUR QUE SEULE LA SELECTION PEINT. `TabBar` souligne
		//    l'onglet actif sur 3 px en `theme.accent` (NkGuiWidgets.cpp:2249). Compter
		//    « des pixels » ne dirait rien -- le Panel en peint des dizaines de milliers.
		//    Compter l'ACCENT dit qu'un onglet est monte ET selectionne.
		const uint32 kAccent = 0x60A5FAFFu; // theme.accent par defaut : (96, 165, 250, 255)
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "14_onglets.nkgui");

		g_targetColor = kAccent;
		const Edit t3 = MountFile(path, 400, 300, "14_onglets");
		g_targetColor = 0u;
		Check(t3.lu, "   le document se lit");
		CheckEq(t3.rap.unknownRoles, 0u, "   `TabBar` est du vocabulaire (0 role inconnu)");
		float32 width = -1.f;
		for (uint32 i = 0; i < (uint32)t3.rap.items.Size(); ++i)
			if (t3.rap.items[i].id.Compare("onglets") == 0)
				width = t3.rap.items[i].rect.w;
		printf("        bande montee : largeur %.0f px ; pixels d'accent %u ; texte %u px\n", (double)width, t3.handleN,
			   t3.content);
		Check(width > 0.f, "   la bande est MONTEE (un rectangle non vide au releve)");
		Check(t3.handleN > 100u, "   l'onglet actif est SOULIGNE (accent peint)");

		// ── (c) TROIS onglets et non un : moins de texte avec un seul
		const char *un = "nkgui 0.3\nwidgets {\n  Panel \"f\" {\n    TabBar \"onglets\" { tabs = [Scene] }\n  }\n}\n";
		uint32 nu = 0;
		while (un[nu])
			++nu;
		g_targetColor = kAccent;
		const Edit t1 = MountText(un, nu, 400, 300);
		g_targetColor = 0u;
		printf("        un seul onglet : texte %u px ; accent %u px\n", t1.content, t1.handleN);
		Check(t1.content < t3.content, "   TROIS onglets peignent plus de texte qu'UN");
		Check(t1.fingerprint != t3.fingerprint, "   et les deux images different");
		Check(t1.handleN > 100u, "   un seul onglet reste souligne (il est actif)");

		// ── (d) NEGATIF : une liste VIDE ne souligne rien
		const char *empty = "nkgui 0.3\nwidgets {\n  Panel \"f\" {\n    TabBar \"onglets\" { tabs = [] }\n  }\n}\n";
		uint32 nv = 0;
		while (empty[nv])
			++nv;
		g_targetColor = kAccent;
		const Edit t0 = MountText(empty, nv, 400, 300);
		g_targetColor = 0u;
		printf("        liste vide : accent %u px\n", t0.handleN);
		CheckEq(t0.handleN, 0u, "   NEGATIF : `tabs = []` ne souligne RIEN");
	}
	printf("\n-- (m8) L'INSPECTEUR A BLOCS PLIABLES : ce qui compte n'est pas le triangle, c'est ce qu'il CACHE\n");
	{
		// ⚠️ LE CRITERE EST L'ABSENCE D'UN ENFANT DANS LE RELEVE. Un bloc replie qui
		//    monterait quand meme ses enfants « en les cachant » serait un titre, pas un
		//    pliable -- et un compteur de pixels ne verrait pas la difference si le contenu
		//    tombait hors clip. On lit donc le RELEVE, qui nomme chaque bloc monte.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "15_inspecteur.nkgui");
		const Edit m = MountFile(path, 400, 300, "15_inspecteur");
		Check(m.lu, "   le document se lit");
		CheckEq(m.rap.unknownRoles, 0u, "   `Expander` est du vocabulaire (0 role inconnu)");

		bool openBlock = false, closedBlock = false, visibleChild = false, hiddenChild = false;
		for (uint32 i = 0; i < (uint32)m.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = m.rap.items[i];
			if (it.id.Compare("transformation") == 0)
				openBlock = true;
			if (it.id.Compare("materiau") == 0)
				closedBlock = true;
			if (it.id.Compare("position_visible") == 0)
				visibleChild = true;
			if (it.id.Compare("couleur_cachee") == 0)
				hiddenChild = true;
		}
		printf("        releve : bloc ouvert %s ; bloc ferme %s ; enfant du ouvert %s ; enfant du ferme %s\n",
			   openBlock ? "oui" : "NON", closedBlock ? "oui" : "NON", visibleChild ? "oui" : "NON",
			   hiddenChild ? "OUI" : "non");
		Check(openBlock && closedBlock, "   les DEUX blocs sont montes");
		Check(visibleChild, "   l'enfant du bloc OUVERT est monte");
		Check(!hiddenChild, "   NEGATIF : l'enfant du bloc FERME n'est PAS monte (mutation : toujours)");

		// ── (d) L'IMAGE : deux blocs fermes peignent MOINS que un ouvert + un ferme
		const char *bothClosed = "nkgui 0.3\nwidgets {\n  Panel \"inspecteur\" { title = \"Proprietes\"\n"
								 "    Expander \"transformation\" { label = \"Transformation\", expanded = false\n"
								 "      Text \"position_visible\" { text = \"Position X Y Z\" }\n    }\n"
								 "    Expander \"materiau\" { label = \"Materiau\", expanded = false\n"
								 "      Text \"couleur_cachee\" { text = \"Couleur de base\" }\n    }\n  }\n}\n";
		uint32 nd = 0;
		while (bothClosed[nd])
			++nd;
		const Edit f = MountText(bothClosed, nd, 400, 300);
		printf("        contenu peint : un ouvert %u px ; deux fermes %u px\n", m.content, f.content);
		Check(f.content < m.content, "   deux blocs fermes peignent MOINS de contenu");
		Check(f.fingerprint != m.fingerprint, "   et les deux images different");
	}
	printf("\n-- (m9) LE SEPARATEUR : le critere n'est pas qu'il se dessine, c'est qu'il DEPLACE la frontiere\n");
	{
		// ⚠️ UN TRAIT GRIS DE QUATRE PIXELS SE DESSINE SANS RIEN SEPARER. On monte donc
		//    DEUX FOIS dans le MEME contexte et le MEME etat, avec un GESTE entre les deux,
		//    et on lit les rectangles des deux voisins dans le releve. Ils doivent bouger
		//    EN SENS CONTRAIRE : un seul qui bouge serait un redimensionneur, pas un
		//    separateur.
		// ⚠️ AUCUNE ENTREE MACHINE : la souris est posee dans NOTRE contexte, comme partout
		//    ailleurs dans ce depot.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "16_separateur.nkgui");
		File f = Read(path);
		Check(f.ok, "   le document se lit depuis le disque");
		if (f.ok) {
			NkArchive doc;
			NkGuiDiag err;
			const bool lu = NkGuiArchive::Read(f.data, f.size, doc, err);
			Check(lu, "   il s'analyse");
			if (lu) {
				NkGuiContext ctx;
				ctx.viewW = 1000;
				ctx.viewH = 600;
				if (g_fontOk)
					ctx.font = &g_font;
				const NkRect region{0.f, 0.f, 1000.f, 600.f};
				NkGuiMountState state;
				NkGuiBuilder::Prepare(doc, state);

				// ── PASSE 1 : AU REPOS, aucune souris
				NkGuiMountReport r1;
				ctx.BeginFrame(0.016f);
				ctx.BeginLayout(region);
				ctx.DL().Reset();
				NkGuiBuilder::Mount(ctx, doc, state, r1);
				ctx.EndFrame();
				float32 g1 = -1.f, d1 = -1.f;
				for (uint32 i = 0; i < (uint32)r1.items.Size(); ++i) {
					if (r1.items[i].id.Compare("gauche") == 0)
						g1 = r1.items[i].rect.w;
					if (r1.items[i].id.Compare("droite") == 0)
						d1 = r1.items[i].rect.w;
				}
				// ⚠️ MON ATTENDU ETAIT FAUX, ET LE CODE AVAIT RAISON. J'avais predit 160 et 836 ;
				//    `SplitterRects` CENTRE la poignee sur le point de coupe : le trait de 4 px va
				//    de 158 a 162, donc le voisin gauche fait 158 et le droit 838. La coupe est bien
				//    a 0,16 x 1000 = 160 -- c'est la CONDITION que ma prediction supposait (poignee
				//    posee APRES la coupe) qui etait fausse, pas la valeur.
				printf("        AU REPOS  : gauche %.0f px (attendu 158)   droite %.0f px (attendu 838)\n", (double)g1,
					   (double)d1);
				Check(g1 > 157.f && g1 < 159.f, "   le defaut du DOCUMENT est applique (coupe a 160, poignee centree)");
				Check(d1 > 837.f && d1 < 839.f, "   et le voisin prend le reste (1000 - 158 - 4)");

				// ── PASSE 2 : LE GESTE. Souris pressee sur la poignee, puis tiree a x = 400.
				//    Deux images : la premiere prend la poignee, la seconde la deplace --
				//    c'est le contrat de `SplitterRatio`, qui lit un appui deja actif.
				// 🔴 TROIS IMAGES, ET PAS DEUX : `ItemHoverable` finit par `return hotIdPrev == id`,
				//    donc un widget n'est survolable qu'apres avoir ete le plus en avant a l'image
				//    PRECEDENTE. Un appui pose des la premiere image ne trouve personne de survole
				//    et ne prend jamais la main : ma premiere sonde faisait deux images, le geste
				//    n'avait aucun effet, et j'ai failli accuser le separateur.
				//    Ordre obligatoire : SURVOLER, puis APPUYER, puis DEPLACER.
				for (int32 img = 0; img < 3; ++img) {
					NkGuiMountReport rg;
					ctx.BeginFrame(0.016f);
					ctx.input.mousePos = (img < 2) ? NkVec2{160.f, 300.f} : NkVec2{400.f, 300.f};
					ctx.input.mouseDown[0] = (img >= 1);
					ctx.input.mouseClicked[0] = (img == 1);
					ctx.BeginLayout(region);
					ctx.DL().Reset();
					NkGuiBuilder::Mount(ctx, doc, state, rg);
					ctx.EndFrame();
				}
				// 🔴 ON RELACHE LA OU L'ON EST, ET C'EST UNE CORRECTION DE MA SONDE.
				//    Ma premiere version relachait ET teleportait la souris hors ecran dans la
				//    MEME image : `SplitterRatio` rapporte la position a la zone, donc
				//    (-10000 - 0) / 1000 = -10, borne a `min` = 0,1 -- la colonne tombait a 98 px
				//    et j'ai failli conclure que le geste ne survivait pas. Un utilisateur
				//    relache ou son curseur est ; le teleporter etait une condition que le
				//    produit ne rencontre pas.
				// ⚠️ CONSTAT GARDE, NON CORRIGE : si la souris sort VRAIMENT de la fenetre
				//    pendant le glisser, le ratio saute au minimum. Condition de reouverture :
				//    le jour ou un glisser reel devra survivre a une sortie de fenetre.
				// ── PASSE 3 : on relache, et on relit la disposition
				NkGuiMountReport r2;
				ctx.BeginFrame(0.016f);
				ctx.input.mouseDown[0] = false;
				ctx.input.mouseClicked[0] = false;
				ctx.input.mousePos = NkVec2{400.f, 300.f}; // ON RELACHE SUR PLACE (voir ci-dessous)
				ctx.BeginLayout(region);
				ctx.DL().Reset();
				NkGuiBuilder::Mount(ctx, doc, state, r2);
				ctx.EndFrame();
				float32 g2 = -1.f, d2 = -1.f;
				for (uint32 i = 0; i < (uint32)r2.items.Size(); ++i) {
					if (r2.items[i].id.Compare("gauche") == 0)
						g2 = r2.items[i].rect.w;
					if (r2.items[i].id.Compare("droite") == 0)
						d2 = r2.items[i].rect.w;
				}
				printf("        APRES LE GESTE : gauche %.0f px   droite %.0f px   (somme %.0f, etait %.0f)\n",
					   (double)g2, (double)d2, (double)(g2 + d2), (double)(g1 + d1));
				Check(g2 > g1, "   la frontiere a BOUGE : le voisin gauche a grandi");
				Check(d2 < d1, "   ET le voisin droit a diminue -- les DEUX se recalculent");
				const float32 sum1 = g1 + d1, sum2 = g2 + d2;
				Check(sum2 > sum1 - 1.f && sum2 < sum1 + 1.f,
					  "   leur somme est conservee (le trait garde son epaisseur)");

				// ── (c) LE DOCUMENT NE REECRIT PAS LE GESTE : un montage de plus, sans
				//    souris, garde la valeur tiree. C'est `initialise` qui le garantit.
				NkGuiMountReport r3;
				ctx.BeginFrame(0.016f);
				ctx.BeginLayout(region);
				ctx.DL().Reset();
				NkGuiBuilder::Mount(ctx, doc, state, r3);
				ctx.EndFrame();
				float32 g3 = -1.f;
				for (uint32 i = 0; i < (uint32)r3.items.Size(); ++i)
					if (r3.items[i].id.Compare("gauche") == 0)
						g3 = r3.items[i].rect.w;
				printf("        MONTAGE SUIVANT, sans geste : gauche %.0f px\n", (double)g3);
				Check(g3 > g2 - 1.f && g3 < g2 + 1.f,
					  "   le geste SURVIT au montage suivant (le document ne le reecrit pas)");
			}
			Release(f);
		}

		// ── (e) NEGATIF : sans aucun geste, deux montages rendent la MEME disposition
		const Edit s1 = MountFile(path, 1000, 600, "16_separateur");
		const Edit s2 = MountFile(path, 1000, 600);
		CheckEq(s1.fingerprint, s2.fingerprint, "   NEGATIF : sans geste, deux montages sont identiques AU BIT");
	}
	printf("\n-- (m10) UNE SENTINELLE N'EST PAS UNE POSITION : un geste ne suit pas une souris « nulle part »\n");
	{
		// ⚠️ LE DEFAUT, TROUVE EN ME TROMPANT LE 17/09 : un separateur tire a 398 px puis
		//    relache pendant que la souris est repoussee hors ecran voyait sa colonne tomber
		//    a 98 px -- la valeur minimale. La coquille repousse la souris a (-100000,
		//    -100000) quand elle masque l'entree des panneaux ; quinze endroits de NKGui
		//    derivent une valeur de la position ABSOLUE, aucun n'avait de garde.
		// ⚠️ LE ZERO D'ABORD : la regle ne doit RIEN changer quand la souris reste dedans.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "16_separateur.nkgui");
		File f2 = Read(path);
		Check(f2.ok, "   le document se lit");
		if (f2.ok) {
			NkArchive doc;
			NkGuiDiag err;
			if (NkGuiArchive::Read(f2.data, f2.size, doc, err)) {
				// Un glisser identique a celui de (m9), mais relache AVEC LA SENTINELLE.
				NkGuiContext ctx;
				ctx.viewW = 1000;
				ctx.viewH = 600;
				if (g_fontOk)
					ctx.font = &g_font;
				const NkRect region{0.f, 0.f, 1000.f, 600.f};
				NkGuiMountState state;
				NkGuiBuilder::Prepare(doc, state);
				NkGuiMountReport rz;
				// survol, appui, deplacement -- l'ordre qu'impose `hotIdPrev`
				for (int32 img = 0; img < 3; ++img) {
					ctx.BeginFrame(0.016f);
					ctx.input.mousePos = (img < 2) ? NkVec2{160.f, 300.f} : NkVec2{400.f, 300.f};
					ctx.input.mouseDown[0] = (img >= 1);
					ctx.input.mouseClicked[0] = (img == 1);
					ctx.BeginLayout(region);
					ctx.DL().Reset();
					NkGuiMountReport tmp;
					NkGuiBuilder::Mount(ctx, doc, state, tmp);
					ctx.EndFrame();
				}
				// LA SENTINELLE : la souris part « nulle part » alors que le geste est vif.
				ctx.BeginFrame(0.016f);
				ctx.input.mousePos = NkVec2{-100000.f, -100000.f};
				ctx.input.mouseDown[0] = true;
				ctx.BeginLayout(region);
				ctx.DL().Reset();
				NkGuiBuilder::Mount(ctx, doc, state, rz);
				ctx.EndFrame();
				// puis on relache, souris toujours nulle part, et on relit
				NkGuiMountReport rf;
				ctx.BeginFrame(0.016f);
				ctx.input.mouseDown[0] = false;
				ctx.BeginLayout(region);
				ctx.DL().Reset();
				NkGuiBuilder::Mount(ctx, doc, state, rf);
				ctx.EndFrame();
				float32 gf = -1.f;
				for (uint32 i = 0; i < (uint32)rf.items.Size(); ++i)
					if (rf.items[i].id.Compare("gauche") == 0)
						gf = rf.items[i].rect.w;
				printf("        apres la SENTINELLE : gauche %.0f px (attendu ~398, et non 98)\n", (double)gf);
				Check(gf > 390.f, "   la colonne NE S'EFFONDRE PAS (mutation : NK_SOURIS_MUTATION=libre)");
			}
			Release(f2);
		}
	}
	printf("\n-- (m11) LA HIERARCHIE : une liste ECRITE est un widget, une liste LIEE est une donnee\n");
	{
		// ⚠️ LA FRONTIERE, ET ELLE EST LA MEME QUE CELLE DE LA ZONE HOTE. Le format sait
		//    ECRIRE une liste (`items`, ou des enfants `Item`/`TreeItem`) : c'est statique,
		//    donc un widget. Il sait aussi NOMMER une source (`bind`), et la rien ne peut la
		//    fournir -- l'etat du montage ne porte qu'un booleen, un flottant et un texte.
		//    Une liste liee que personne ne remplit doit donc SE SIGNALER, comme la zone
		//    hachuree : sinon un arbre vide se fait prendre pour un arbre sans elements.
		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "17_hierarchie.nkgui");
		const Edit h = MountFile(path, 400, 500, "17_hierarchie.png");
		Check(h.lu, "   le document se lit");
		CheckEq(h.rap.unknownRoles, 0u, "   `ListBox`, `TreeItem` et `Item` sont du vocabulaire");

		bool writtenList = false, boundList = false, arbre = false, cube = false, lumiere = false;
		NkRect boundRect{};
		for (uint32 i = 0; i < (uint32)h.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = h.rap.items[i];
			if (it.id.Compare("ecrite") == 0)
				writtenList = true;
			if (it.id.Compare("liee") == 0) {
				boundList = true;
				boundRect = it.rect;
			}
			if (it.id.Compare("racine") == 0)
				arbre = true;
			if (it.id.Compare("cube") == 0)
				cube = true;
			if (it.id.Compare("lumiere") == 0)
				lumiere = true;
		}
		printf("        releve : liste ecrite %s ; arbre %s ; cube %s ; lumiere %s ; liste liee %s\n",
			   writtenList ? "oui" : "NON", arbre ? "oui" : "NON", cube ? "oui" : "NON", lumiere ? "oui" : "NON",
			   boundList ? "oui" : "NON");
		Check(writtenList && boundList, "   les DEUX listes sont montees");
		Check(arbre && cube && lumiere, "   la liste ECRITE monte son arbre et ses deux elements");
		printf("        listes liees et jamais remplies : %u (attendu 1)\n", h.rap.unfilledLists);
		CheckEq(h.rap.unfilledLists, 1u, "   UNE SEULE liste est declaree non remplie");

		// ── (c) LE MARQUEUR EST VISIBLE, et on le mesure DANS son rectangle
		g_keepPixels = true;
		const Edit h2 = MountFile(path, 400, 500);
		g_keepPixels = false;
		const uint32 markL = CountPixelsInRect(h2.px, 400, 500, boundRect);
		printf("        zone de la liste liee : %.0fx%.0f a (%.0f,%.0f) -> %u px de marqueur\n", (double)boundRect.w,
			   (double)boundRect.h, (double)boundRect.x, (double)boundRect.y, markL);
		// 🔴 LE SEUIL EST DERIVE DU TRACE, ET PAS « PLUS DE ZERO ». Premiere version :
		//    `marque > 0`. La MUTATION A SURVECU -- elle rendait 12 pixels (le cadre de la
		//    `ListBox` elle-meme) au lieu de 4 249, et le critere passait quand meme. Un
		//    critere qu'une mutation traverse ne teste rien.
		//    Les hachures posent un segment tous les 12 px sur (largeur + hauteur) : meme a
		//    dix pixels de long en moyenne, cela fait (w + h) / 12 * 10. Le seuil vient donc
		//    de la geometrie du trace, pas d'un nombre choisi.
		const uint32 hatchThreshold = (uint32)((boundRect.w + boundRect.h) / 12.f * 10.f);
		printf("        seuil derive des hachures : %u px\n", hatchThreshold);
		Check(markL > hatchThreshold, "   le marqueur de la liste liee est VISIBLE (mutation : muette)");

		// ── (d) NEGATIF : une liste ECRITE ne compte pas comme non remplie
		const char *ecrite = "nkgui 0.3\nwidgets {\n  Panel \"f\" {\n    ListBox \"l\" { bind = ui.scene\n"
							 "      Item \"a\" { label = \"A\" }\n    }\n  }\n}\n";
		uint32 ne = 0;
		while (ecrite[ne])
			++ne;
		const Edit he = MountText(ecrite, ne, 400, 500);
		printf("        liste LIEE mais REMPLIE : %u non remplie(s)\n", he.rap.unfilledLists);
		CheckEq(he.rap.unfilledLists, 0u, "   NEGATIF : une liste liee ET remplie n'est PAS signalee");
	}
	printf("\n-- (m12) L'ANCRAGE : le document dit QUELLES ZONES, et une zone que personne ne fournit SE SIGNALE\n");
	{
		// ⚠️ LE TROISIEME PIRE RESULTAT DU FORMAT est ici : un document dont les noms de
		//    zone ne correspondent a rien de ce que l'application peut fournir. Il doit se
		//    signaler comme la zone hote et la liste liee -- visible, NOMME, jamais muet.
		// L'hote de ce banc fournit deux panneaux, « hierarchie » et « apercu », et pas le
		// troisieme : c'est exactement le cas a mesurer.
		struct DockingHost : nkentseu::nkgui::NkGuiMountHooks {
				uint32 servies = 0;
				NkRect last{};
				// L'INVENTAIRE DE L'HOTE : il possede TROIS panneaux, dont « console »,
				// que le document ne nomme nulle part. C'est le cas INVERSE.
				uint32 requestCount = 0;
				bool consoleRequested = false;

				bool AnchoredZone(const char *name, const NkRect &zone) noexcept override {
					++requestCount;
					if (NameEquals(name, "console"))
						consoleRequested = true;
					if (NameEquals(name, "hierarchie") || NameEquals(name, "apercu")) {
						++servies;
						last = zone;
						return true;
					}
					return false; // « zone_absente » : cet hote ne la fournit pas
				}
		};

		Join(dossier, sizeof(dossier), root, "/valides/");
		Join(path, sizeof(path), dossier, "18_ancrage.nkgui");
		DockingHost hote;
		g_hooks = &hote;
		g_keepPixels = true;
		const Edit d1 = MountFile(path, 1000, 600, "18_ancrage.png");
		g_hooks = nullptr;
		g_keepPixels = false;
		Check(d1.lu, "   le document se lit");
		CheckEq(d1.rap.unknownRoles, 0u, "   `DockSpace` est du vocabulaire (0 role inconnu)");
		CheckEq(d1.rap.zones, 3u, "   TROIS zones declarees par le document");
		CheckEq(hote.servies, 2u, "   l'hote en sert DEUX (celles dont il a le panneau)");
		CheckEq(d1.rap.zonesWithoutPanel, 1u, "   UNE zone ne correspond a AUCUN panneau fourni");

		// Les proportions viennent du DOCUMENT : 0,16 x 1000 = 160 pour la premiere.
		float32 hierarchyWidth = -1.f, rectAbsenteW = -1.f;
		NkRect rectAbsente{};
		for (uint32 i = 0; i < (uint32)d1.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = d1.rap.items[i];
			if (it.id.Compare("hierarchie") == 0)
				hierarchyWidth = it.rect.w;
			if (it.id.Compare("zone_absente") == 0) {
				rectAbsente = it.rect;
				rectAbsenteW = it.rect.w;
			}
		}
		printf("        zone « hierarchie » : %.0f px (attendu 180 : le plancher mord)   zone absente : %.0f px "
			   "(attendu 290)\n",
			   (double)hierarchyWidth, (double)rectAbsenteW);
		// ⚠️ 180 ET NON 160, ET C'EST MON ATTENDU QUI AVAIT TORT -- pour la troisieme fois
		//    cette semaine, j'avais ecrit la VALEUR sans la CONDITION qu'elle suppose. Le
		//    document declare `sizeRel = (0.16, 0)` ET `minSize = (180, 0)` : 0,16 x 1000
		//    fait 160, le plancher de 180 MORD, et 180 est le bon resultat. Le zero de ce
		//    critere est ailleurs : une zone SANS plancher, qui doit rendre sa fraction nue.
		Check(hierarchyWidth > 179.f && hierarchyWidth < 181.f,
			  "   la proportion vient du DOCUMENT (16 %, plancher 180 px)");
		// LE ZERO DE LA FRACTION : la troisieme zone declare 0,29 SANS plancher -> 290 px nus.
		Check(rectAbsenteW > 289.f && rectAbsenteW < 291.f, "   une zone SANS plancher rend sa fraction nue (29 %)");

		// ⚠️ CE CRITERE EST NE DE L'IMAGE, PAS DES NOMBRES : les onze criteres precedents
		//    etaient verts et la capture montrait une BANDE NOIRE de ~197 px a droite, qui
		//    n'appartenait a aucune zone. Cause : une zone sans `sizeRel` prenait « une part
		//    egale » (1000/3 = 333) au lieu du RESTE. Un dock qui laisse un trou n'est pas
		//    un dock. La regle est donc : les fractions declarees d'abord, le RESTE partage
		//    entre celles qui n'en declarent pas.
		float32 zoneSum = 0.f, maxRight = 0.f;
		for (uint32 i = 0; i < (uint32)d1.rap.items.Size(); ++i) {
			const NkGuiMountItem &it = d1.rap.items[i];
			if (it.depth != 1u)
				continue;
			zoneSum += it.rect.w;
			if (it.rect.x + it.rect.w > maxRight)
				maxRight = it.rect.x + it.rect.w;
		}
		printf("        largeur couverte par les zones : %.0f px sur 1000 ; bord droit : %.0f\n", (double)zoneSum,
			   (double)maxRight);
		Check(maxRight > 999.f, "   LES ZONES COUVRENT TOUT LE DOCK -- aucune bande orpheline");

		// LE MARQUEUR de la zone non fournie, mesure DANS son rectangle, avec le seuil
		// derive des hachures -- pas « plus de zero », qui laisserait passer un cadre.
		const uint32 markZ = CountPixelsInRect(d1.px, 1000, 600, rectAbsente);
		const uint32 zThreshold = (uint32)((rectAbsente.w + rectAbsente.h) / 12.f * 10.f);
		printf("        marqueur de la zone absente : %u px (seuil derive %u)\n", markZ, zThreshold);
		Check(markZ > zThreshold, "   la zone non fournie SE SIGNALE (mutation : NK_DOCK_MUTATION=muet)");

		// ── LE CAS INVERSE, celui que le coordinateur demande par ecrit : UN PANNEAU QUE
		//    L'APPLICATION FOURNIT ET QUE LE DOCUMENT NE MENTIONNE PAS.
		//    MON ATTENDU, ecrit avant de lire le compteur : le monteur ne parcourt que les
		//    zones DU DOCUMENT ; il ne connait pas l'inventaire de l'hote et ne peut donc
		//    ni l'ouvrir, ni le fermer, ni le deplacer. Le panneau doit rester EXACTEMENT
		//    ou l'application l'avait mis -- ni flottant, ni ferme : INTOUCHE. La preuve
		//    est que le crochet n'est JAMAIS appele pour lui : exactement 3 demandes pour
		//    3 zones declarees, et « console » n'en fait pas partie.
		//    ⚠️ Ce n'est PAS la reponse de l'autre format : la coquille, elle, FERME. Voir
		//    `LoadUiState` (NkEditorShell.cpp) -- `if (sawPanel) ... SetOpen(false)` ferme
		//    TOUS les panneaux avant de rouvrir les seuls qui sont nommes. Les deux formats
		//    ont donc des politiques OPPOSEES sur le panneau non mentionne, et c'est mesure
		//    des deux cotes (ici, et section 6 de `--recette-identite` dans NKUIDesign).
		printf("        crochets demandes : %u (zones du document : %u) ; « console » demandee : %s\n",
			   hote.requestCount, d1.rap.zones, hote.consoleRequested ? "OUI" : "non");
		CheckEq(hote.requestCount, d1.rap.zones, "   le monteur ne demande QUE les zones du document");
		Check(!hote.consoleRequested,
			  "   LE CAS INVERSE : un panneau non mentionne n'est JAMAIS demande -- il reste INTOUCHE");

		// ── NEGATIF : un hote qui sert TOUT ne doit rien signaler
		struct FullHost : nkentseu::nkgui::NkGuiMountHooks {
				bool AnchoredZone(const char *, const NkRect &) noexcept override {
					return true;
				}
		};

		FullHost full;
		g_hooks = &full;
		const Edit d2 = MountFile(path, 1000, 600);
		g_hooks = nullptr;
		printf("        hote qui sert TOUT : %u zone(s) sans panneau\n", d2.rap.zonesWithoutPanel);
		CheckEq(d2.rap.zonesWithoutPanel, 0u, "   NEGATIF : un hote complet ne signale RIEN");
		Check(d2.fingerprint != d1.fingerprint, "   et les deux images different");
	}

	// =========================================================================
	printf("\n-- L'ENCRE DU DOCUMENT SUR UN BOUTON, PAR LE MONTEUR SEUL --\n");
	// =========================================================================
	//  🔴 CE QUE CE CAS A TROUVE, LE 26/09. `text { color }` etait lu par
	//     `NkGuiReadRestAppearance` et honore par le seul `case Text`. Un `Button`
	//     recevait l'encre du THEME quoi que le document ecrive : sur
	//     `panneau_outils.nkgui` de NkAnimaEditor, l'encre demandee (#10222B)
	//     rendait **0 pixel** pour 2 420 pixels d'orange. *Deux roles, un seul des
	//     deux lisait le meme attribut du meme document.*
	//
	//  ⚠️ ET CE BANC EST LE SEUL QUI PUISSE LE DIRE. L'autre chemin (le crochet de
	//     style, `NKGuiInteractTest`) fournit la meme encre des que le document la
	//     declare : couper l'un des deux y laisse tout vert. Ici il n'y a PAS de
	//     crochet -- le monteur monte seul, et il est donc seul responsable.
	//
	//  ⚠️ LA MESURE COMPARE DEUX IMAGES, pas une couleur exacte. Un libelle de
	//     15 px est anticrenele : la couleur demandee n'apparait presque jamais
	//     telle quelle (mesure : #15252b, #1b282b... et zero pixel exactement egal).
	//     On monte donc le MEME document deux fois -- avec et sans le bloc `text`
	//     -- et on exige que l'image CHANGE, puis que le changement aille dans le
	//     bon sens : l'encre demandee est SOMBRE, celle du theme est CLAIRE, donc
	//     la luminance du contenu doit BAISSER.
	{
		static const char kWithInk[] = "nkgui 0.3\n"
									   "widgets {\n"
									   "  Button \"ecrire\" {\n"
									   "    label = \"Enregistrer\"\n"
									   "    appearance { fill { color = #F79A28 }, text { color = #10222B } }\n"
									   "  }\n"
									   "}\n";
		static const char kNoInk[] = "nkgui 0.3\n"
									 "widgets {\n"
									 "  Button \"ecrire\" {\n"
									 "    label = \"Enregistrer\"\n"
									 "    appearance { fill { color = #F79A28 } }\n"
									 "  }\n"
									 "}\n";
		g_keepPixels = true;
		const Edit with = MountText(kWithInk, (uint32)(sizeof(kWithInk) - 1u), 300, 80);
		const Edit without = MountText(kNoInk, (uint32)(sizeof(kNoInk) - 1u), 300, 80);
		g_keepPixels = false;
		Check(with.lu && without.lu, "   les deux documents se lisent");
		Check(with.rap.mounted == 1u && without.rap.mounted == 1u, "   un bouton monte de chaque cote");
		// L'apparence supplementaire est COMPTEE : le bloc `text` en plus doit se
		// voir dans le rapport, sinon le monteur l'a ignore avant meme de peindre.
		printf("        apparences peintes : avec encre %u, sans encre %u\n", with.rap.paintedAppearances,
			   without.rap.paintedAppearances);
		CheckEq(with.rap.paintedAppearances, without.rap.paintedAppearances + 1u,
				"   le bloc `text` compte pour UNE apparence peinte de plus");
		const uint32 diff = DifferingPixels(with, without);
		printf("        pixels qui different entre les deux images : %u\n", diff);
		Check(diff != 0xFFFFFFFFu, "   les deux images sont comparables");
		Check(diff > 0u, "   L'ENCRE CHANGE L'IMAGE -- le monteur l'honore sur un Button");
		// ⚠️ « DIFFERENT » N'EST PAS « JUSTE ». Ce depot a deja compte 3 778 pixels
		//    differents que personne ne voyait. Le SENS du changement tranche :
		//    l'encre demandee est sombre, celle du theme est claire.
		float32 sumWith = 0.f, sumWithout = 0.f;
		uint32 nWith = 0u, nWithout = 0u;
		for (uint32 i = 0; i + 3u < (uint32)with.px.Size(); i += 4u) {
			if (with.px[i] != without.px[i] || with.px[i + 1u] != without.px[i + 1u] ||
				with.px[i + 2u] != without.px[i + 2u]) {
				sumWith += 0.2126f * (float32)with.px[i] + 0.7152f * (float32)with.px[i + 1u] +
						   0.0722f * (float32)with.px[i + 2u];
				sumWithout += 0.2126f * (float32)without.px[i] + 0.7152f * (float32)without.px[i + 1u] +
							  0.0722f * (float32)without.px[i + 2u];
				++nWith;
				++nWithout;
			}
		}
		const float32 lumWith = nWith ? sumWith / (float32)nWith : 0.f;
		const float32 lumWithout = nWithout ? sumWithout / (float32)nWithout : 0.f;
		printf("        luminance moyenne des pixels qui changent : avec %.1f, sans %.1f\n", (double)lumWith,
			   (double)lumWithout);
		Check(lumWith < lumWithout, "   et elle va dans le BON SENS : l'encre demandee est plus sombre que celle du "
									"theme");
	}

	// =========================================================================
	printf("\n-- P1 : LES JETONS `@nom`, ET LE THEME QUI LES RESOUT --\n");
	// =========================================================================
	//  Rodolf, 27/09 : « on peut definir pour chaque application creee un systeme
	//  de theme, donc l'utilisateur decide lui meme de definir le theme de son
	//  application ». Et les deux specifications d'interface le demandent dans
	//  les memes termes : « toutes les couleurs viennent de jetons de theme ».
	//
	//  ⚠️ CE QUI EST MESURE ICI EST LA CHAINE ENTIERE, PAS LA TABLE. Un document
	//     ecrit `fill { color = @info.ecrit }` ; ce qui doit arriver, c'est que
	//     L'ORANGE SOIT DANS LES PIXELS. Une table bien remplie dont personne ne
	//     lirait la valeur passerait un controle qui s'arreterait a la table.
	{
		static const char kTheme[] = "nkgui 0.3\n"
									 "theme \"UE5 Rihen\" {\n"
									 "  jeton \"@info.ecrit\" {\n"
									 "    sombre = #F79A28\n"
									 "    clair  = #C97A08\n"
									 "    sens   = \"ce bouton ecrit une cle\"\n"
									 "  }\n"
									 "  jeton \"@sans.phrase\" {\n"
									 "    sombre = #112233\n"
									 "  }\n"
									 "}\n";
		nkentseu::NkArchive arcTheme;
		NkGuiDiag errTheme;
		Check(NkGuiArchive::Read(kTheme, (uint32)(sizeof(kTheme) - 1u), arcTheme, errTheme),
			  "   le document de theme se lit");

		NkGuiTokenTable table;
		NkGuiThemeReport themeRatio;
		const bool luTheme = NkGuiReadTheme(arcTheme, table, themeRatio);
		Check(luTheme, "   la section `theme` est trouvee");
		printf("        theme « %s » : %u jeton(s) retenu(s), %u sans phrase, %u sans valeur\n",
			   themeRatio.themeName.CStr(), themeRatio.tokens, themeRatio.noDirection, themeRatio.noValue);
		Check(themeRatio.themeName.Compare(NkString("UE5 Rihen")) == 0, "   il porte son nom, guillemets retires");
		CheckEq(themeRatio.tokens, 1u, "   UN seul jeton retenu");
		// ⚠️ LE REFUS EST LA MOITIE QUI COMPTE. « Un jeton sans phrase ne
		//    s'enregistre pas » : sans ce controle, la regle resterait une
		//    intention ecrite dans un document de specification.
		CheckEq(themeRatio.noDirection, 1u, "   et l'autre est REFUSE faute de `sens`");
		Check(!themeRatio.Own(), "   le rapport n'est donc PAS propre");
		Check(themeRatio.rejected.Size() == 1u, "   le refus est NOMME");
		if (themeRatio.rejected.Size() == 1u)
			printf("        refus : %s\n", themeRatio.rejected[0].CStr());

		static const char kDocJ[] = "nkgui 0.3\n"
									"widgets {\n"
									"  Button \"ecrire\" {\n"
									"    label = \"Enregistrer\"\n"
									"    appearance { fill { color = @info.ecrit } }\n"
									"  }\n"
									"}\n";

		// ── (1) SANS TABLE POSEE : le jeton ne se resout pas ──────────────
		//  C'est le zero de ce lot, et il se prouve. Sans lui, « l'orange est
		//  la » ne dirait pas D'OU il vient : du theme, ou du theme par defaut
		//  de NKGui qui contiendrait par hasard la meme teinte.
		NkGuiSetTokens(nullptr);
		g_keepPixels = true;
		const Edit noTable = MountText(kDocJ, (uint32)(sizeof(kDocJ) - 1u), 300, 80);
		const uint32 orangeWithoutTable = CountColorPixels(noTable, 0xF79A28FFu);
		printf("        sans table posee : %u px d'orange, apparencesNonPeintes=%u\n", orangeWithoutTable,
			   noTable.rap.unpaintedAppearances);
		CheckEq(orangeWithoutTable, 0u, "   NEGATIF : aucun jeton resolu, aucun orange");
		Check(noTable.rap.unpaintedAppearances > 0u, "   NEGATIF : l'apparence non resolue est COMPTEE, pas tue");

		// ── (2) TABLE POSEE, VARIANTE SOMBRE ──────────────────────────────
		NkGuiSetTokens(&table);
		const Edit sombre = MountText(kDocJ, (uint32)(sizeof(kDocJ) - 1u), 300, 80);
		const uint32 darkOrange = CountColorPixels(sombre, 0xF79A28FFu);
		printf("        variante Sombre  : %u px de #F79A28\n", darkOrange);
		Check(darkOrange > 0u, "   LE JETON PEINT — @info.ecrit vaut #F79A28 en Sombre");

		// ── (3) LA MEME TABLE, VARIANTE CLAIRE, SANS RIEN RELIRE ──────────
		//  ⚠️ C'EST LE CRITERE QUI PORTE LA DEMANDE DE RODOLF. Changer de theme
		//     ne doit RIEN relire : ni le document, ni la table. Si la resolution
		//     avait ete une passe sur l'archive, ce cas exigerait un rechargement
		//     du document -- et l'utilisateur ne pourrait pas basculer en cours
		//     de route.
		table.SetVariant(NkGuiThemeVariant::NK_GuiThemeVariant_Light);
		const Edit clair = MountText(kDocJ, (uint32)(sizeof(kDocJ) - 1u), 300, 80);
		g_keepPixels = false;
		const uint32 lightOrange = CountColorPixels(clair, 0xC97A08FFu);
		const uint32 darkOnLight = CountColorPixels(clair, 0xF79A28FFu);
		printf("        variante Claire  : %u px de #C97A08, %u px de #F79A28\n", lightOrange, darkOnLight);
		Check(lightOrange > 0u, "   LA VARIANTE CLAIRE PEINT SA PROPRE VALEUR");
		CheckEq(darkOnLight, 0u, "   NEGATIF : et la valeur Sombre a DISPARU — ce n'est pas un ajout");
		Check(clair.fingerprint != sombre.fingerprint, "   les deux images different");
		table.SetVariant(NkGuiThemeVariant::NK_GuiThemeVariant_Dark);

		// ── (4) UN JETON INCONNU NE DEVIENT PAS NOIR ──────────────────────
		static const char kUnknown[] = "nkgui 0.3\n"
									   "widgets {\n"
									   "  Button \"ecrire\" {\n"
									   "    label = \"Enregistrer\"\n"
									   "    appearance { fill { color = @jeton.qui.nexiste.pas } }\n"
									   "  }\n"
									   "}\n";
		g_keepPixels = true;
		const Edit unknown = MountText(kUnknown, (uint32)(sizeof(kUnknown) - 1u), 300, 80);
		g_keepPixels = false;
		printf("        jeton inconnu : apparencesNonPeintes = %u\n", unknown.rap.unpaintedAppearances);
		Check(unknown.rap.unpaintedAppearances > 0u,
			  "   un jeton inconnu est COMPTE non peint — il ne devient pas noir");
		CheckEq(CountColorPixels(unknown, 0x000000FFu), 0u, "   NEGATIF : et aucun aplat noir n'a ete invente");

		// ⚠️ « LE REGISTRE GARDE UN POINTEUR » : la table meurt avec ce bloc.
		//    Laisser son adresse derriere soi est la forme exacte du defaut que
		//    ce depot a deja paye.
		NkGuiSetTokens(nullptr);
	}

	// =========================================================================
	printf("\n-- LES HUIT ROLES QUE LE FORMAT ACCEPTAIT SANS MONTAGE --\n");
	// =========================================================================
	//  Rodolf, 27/09 : « reecris donc tout le vocabulaire manquant une fois ».
	//
	//  🔴 CE QUE LEUR ABSENCE COUTAIT, ET CE N'ETAIT PAS « UN WIDGET EN MOINS ».
	//     Ces huit roles sont au schema du format (`NkGuiValidate.h`) depuis
	//     toujours : un document qui les ecrit est VALIDE. Le monteur, lui, les
	//     comptait en `unknownRoles` -- et un role inconnu fait REFUSER LE
	//     DOCUMENT ENTIER, ses voisins valides compris. Le format disait oui, le
	//     monteur disait non, et c'est le document qui payait.
	//
	//  ⚠️ LE CRITERE PORTE SUR `montes`, PAS SUR `widgets`. Un role peut etre
	//     reconnu (donc compte dans `widgets`) sans rien appeler : c'est
	//     exactement l'etat d'avant. `montes` ne monte que si une fonction de
	//     NKGui a ete appelee.
	{
		static const char kEight[] = "nkgui 0.3\n"
									 "widgets {\n"
									 "  VBox \"colonne\" {\n"
									 "    gap = 4\n"
									 "    NumberField \"nb\"   { bind = essai.nb, min = 0, max = 10, step = 1 }\n"
									 "    Drag \"gliss\"       { bind = essai.gliss, speed = 0.1, min = 0, max = 1 }\n"
									 "    ColorField \"coul\"  { bind = essai.coul, value = \"#F79A28FF\" }\n"
									 "    Switch \"inter\"     { bind = essai.inter, label = \"Simulation\" }\n"
									 "    RadioGroup \"choix\" { bind = essai.choix, options = [\"Solide\", \"Rendu\", "
									 "\"Filaire\"] }\n"
									 "    ImageButton \"img\"  { image = icone_play }\n"
									 "    Table \"tab\"        { columns = [\"Nom\", \"Valeur\"] }\n"
									 "    Stack \"pile\"       { sizeRel = (0.5, 0.2), anchor = Center\n"
									 "      Text \"dessous\"   { text = \"dessous\" }\n"
									 "      Text \"dessus\"    { text = \"dessus\" }\n"
									 "    }\n"
									 "  }\n"
									 "}\n";
		g_keepPixels = true;
		const Edit eight = MountText(kEight, (uint32)(sizeof(kEight) - 1u), 420, 420);
		g_keepPixels = false;
		Check(eight.lu, "   le document des huit roles se lit");
		printf("        widgets=%u montes=%u inconnus=%u attrNonHonores=%u flagsNonAppl=%u\n", eight.rap.widgets,
			   eight.rap.mounted, eight.rap.unknownRoles, eight.rap.unhonoredAttributes, eight.rap.unappliedFlags);
		CheckEq(eight.rap.unknownRoles, 0u,
				"   AUCUN role inconnu — le monteur connait enfin ce que le format accepte");
		// 1 VBox + 8 roles + 2 Text dans la pile = 11 montages.
		Check(eight.rap.mounted >= 11u, "   les huit roles se MONTENT (11 widgets au moins)");
		// ⚠️ ET CE QUI N'A PAS D'EQUIVALENT SE COMPTE. `ImageButton.image` nomme
		//    une ressource que le document ne porte pas ; `Table.flags` n'a pas
		//    de traduction. Les taire ferait croire qu'ils ont ete honores.
		Check(eight.rap.unhonoredAttributes > 0u, "   les attributs sans equivalent sont COMPTES (image)");
		Check(eight.pixels > 0u, "   et l'ensemble PEINT");

		// ⚠️ LE ROLE INCONNU RESTE INCONNU — le zero de ce lot se prouve.
		//    Sans ce cas, « unknownRoles = 0 » pourrait venir d'un compteur
		//    casse plutot que de huit roles montes.
		static const char kWrong[] = "nkgui 0.3\n"
									 "widgets {\n"
									 "  VBox \"colonne\" {\n"
									 "    RoleQuiNexistePas \"x\" { }\n"
									 "  }\n"
									 "}\n";
		const Edit wrong = MountText(kWrong, (uint32)(sizeof(kWrong) - 1u), 200, 100);
		printf("        role invente : rolesInconnus = %u\n", wrong.rap.unknownRoles);
		CheckEq(wrong.rap.unknownRoles, 1u, "   NEGATIF : un role qui n'existe VRAIMENT pas est toujours compte");
	}

	// =========================================================================
	printf("\n-- LES HUIT ROLES PROPOSES (P2 P3 P4 P6 P13 P18 P5 P23) --\n");
	// =========================================================================
	//  Ils etaient decrits par les deux specifications d'interface, chacune
	//  disant ce qu'il fallait ecrire « EN ATTENDANT ». Ils cessent d'etre en
	//  attendant : schema du format ET montage, dans le meme lot.
	{
		// Le theme est POSE : `Badge.tone` et le lisere d'axe de `VectorField`
		// sont des JETONS. Sans table, ils se compteraient non honores -- et le
		// critere de l'axe ci-dessous le prouve dans les deux sens.
		static const char kThemeP[] = "nkgui 0.3\n"
									  "theme \"UE5 Rihen\" {\n"
									  "  jeton \"@origine.main\" { sombre = #D8D8D8, sens = \"cle posee a la main\" }\n"
									  "  jeton \"@axe.x\" { sombre = #D2362E, sens = \"l'axe X\" }\n"
									  "  jeton \"@axe.y\" { sombre = #5BA829, sens = \"l'axe Y\" }\n"
									  "  jeton \"@axe.z\" { sombre = #2F7FE0, sens = \"l'axe Z\" }\n"
									  "  jeton \"@accent\" { sombre = #1177D1, sens = \"etat de l'interface\" }\n"
									  "}\n";
		nkentseu::NkArchive arcP;
		NkGuiDiag errP;
		Check(NkGuiArchive::Read(kThemeP, (uint32)(sizeof(kThemeP) - 1u), arcP, errP),
			  "   le theme des roles proposes se lit");
		NkGuiTokenTable tableP;
		NkGuiThemeReport ratioP;
		(void)NkGuiReadTheme(arcP, tableP, ratioP);
		CheckEq(ratioP.tokens, 5u, "   cinq jetons retenus");
		NkGuiSetTokens(&tableP);

		static const char kProp[] = "nkgui 0.3\n"
									"widgets {\n"
									"  VBox \"colonne\" {\n"
									"    gap = 4\n"
									"    ToggleButton \"outil.deplacer\" { label = \"Deplacer\", group = outils_vue }\n"
									"    ToggleButton \"outil.tourner\"  { label = \"Tourner\",  group = outils_vue, "
									"value = true }\n"
									"    Badge \"origine\"        { text = \"M\", tone = origine.main }\n"
									"    Tile \"facile.marcher\"  { label = \"Marcher\", caption = \"4 pas\" }\n"
									"    KeyDiamond \"cle\"       { bind = os.bras_g.rotation }\n"
									"    SplitButton \"outil.famille\" { label = \"Plume\", items = [\"Plume\", "
									"\"Crayon\"] }\n"
									"    TimecodeField \"temps\"  { bind = anim.curseur, fps = 24 }\n"
									"    VectorField \"pos\"      { bind = os.bras_g.position, components = 3 }\n"
									"    TokenField \"jeton\"     { bind = insp.couleur, value = \"@accent\" }\n"
									"  }\n"
									"}\n";
		g_keepPixels = true;
		const Edit prop = MountText(kProp, (uint32)(sizeof(kProp) - 1u), 420, 480);
		g_keepPixels = false;
		Check(prop.lu, "   le document des roles proposes se lit");
		printf("        widgets=%u montes=%u inconnus=%u attrNonHonores=%u\n", prop.rap.widgets, prop.rap.mounted,
			   prop.rap.unknownRoles, prop.rap.unhonoredAttributes);
		CheckEq(prop.rap.unknownRoles, 0u, "   AUCUN role inconnu");
		Check(prop.rap.mounted >= 10u, "   les neuf roles se MONTENT");

		// ── LE LISERE D'AXE, PAR SA COULEUR NOMMEE ───────────────────────
		//  ⚠️ C'EST LE CRITERE QUI JUGE `VectorField`, et pas « il se monte ».
		//     « La couleur porte l'axe : c'est de l'information » (doc 09 §1 P5).
		//     Un champ X/Y/Z sans lisere serait trois curseurs quelconques.
		const uint32 axeX = CountColorPixels(prop, 0xD2362EFFu);
		const uint32 axeY = CountColorPixels(prop, 0x5BA829FFu);
		const uint32 zAxis = CountColorPixels(prop, 0x2F7FE0FFu);
		printf("        liseres d'axe : X=%u px  Y=%u px  Z=%u px\n", axeX, axeY, zAxis);
		Check(axeX > 0u && axeY > 0u && zAxis > 0u, "   LES TROIS LISERES D'AXE sont peints, chacun de SA couleur");

		// ── LA PILULE PORTE SON TON ──────────────────────────────────────
		const uint32 pastille = CountColorPixels(prop, 0xD8D8D8FFu);
		printf("        pilule d'origine : %u px de @origine.main\n", pastille);
		Check(pastille > 0u, "   le `Badge` peint le fond que `tone` designe");

		// ── L'EXCLUSIVITE DU GROUPE ──────────────────────────────────────
		//  ⚠️ C'EST LA RAISON D'ETRE DE `ToggleButton` : sans elle, un `Checkbox`
		//     suffirait. Le document declare `value = true` sur le SECOND : c'est
		//     donc lui qui porte l'accent, et le premier ne doit pas l'avoir.
		//     Un seul accent pour deux boutons d'un meme groupe.
		{
			NkGuiContext ref;
			const uint32 accent = (((uint32)ref.theme.accent.r) << 24) | (((uint32)ref.theme.accent.g) << 16) |
								  (((uint32)ref.theme.accent.b) << 8) | 255u;
			const uint32 nAccent = CountColorPixels(prop, accent);
			printf("        accent du theme : %u px (un seul actif attendu)\n", nAccent);
			Check(nAccent > 0u, "   l'actif du groupe est peint avec l'accent");
		}

		// ── LE NEGATIF : SANS THEME, LES JETONS SE COMPTENT ──────────────
		//  Sans lui, « les liseres sont peints » ne dirait pas qu'ils viennent du
		//  THEME : ils pourraient etre ecrits en dur dans le monteur.
		NkGuiSetTokens(nullptr);
		g_keepPixels = true;
		const Edit noTheme = MountText(kProp, (uint32)(sizeof(kProp) - 1u), 420, 480);
		g_keepPixels = false;
		printf("        sans theme : X=%u px, attrNonHonores=%u (contre %u avec)\n",
			   CountColorPixels(noTheme, 0xD2362EFFu), noTheme.rap.unhonoredAttributes, prop.rap.unhonoredAttributes);
		CheckEq(CountColorPixels(noTheme, 0xD2362EFFu), 0u,
				"   NEGATIF : sans theme, AUCUN lisere rouge — ils viennent bien des jetons");
		Check(noTheme.rap.unhonoredAttributes > prop.rap.unhonoredAttributes,
			  "   NEGATIF : et les jetons non resolus sont COMPTES");
	}

	// =========================================================================
	printf("\n-- LES PROPRIETES TRANSVERSES : `tooltip`, P8, P11, P12 --\n");
	// =========================================================================
	//  🔴 `tooltip` EST UNIVERSEL DEPUIS TOUJOURS ET PERSONNE NE LE LISAIT.
	//     Mesure du 27/09 : ZERO occurrence de « tooltip » dans tout
	//     `NkGuiMonteur.h`. Les specifications d'interface en ecrivent des
	//     CENTAINES ; toutes tombaient en silence, alors que `SetTooltip` existe
	//     dans NKGui depuis toujours. Meme famille que la couleur illisible :
	//     *le document declare, personne ne lit, et rien ne le dit.*
	{
		static const char kTrans[] =
			"nkgui 0.3\n"
			"widgets {\n"
			"  Group \"colonne\" { placement = absolute\n"
			"    Button \"outil.deplacer\" { label = \"Deplacer\", tooltip = \"Deplacer l'objet\","
			" shortcut = \"W\", icon = move }\n"
			"    Panel \"propo\" { pos = (10, 60), size = (200, 60)\n"
			"      appearance { fill { color = #2A2035 }, pattern = Hatch }\n"
			"    }\n"
			"    Panel \"ordinaire\" { pos = (10, 150), size = (200, 60)\n"
			"      appearance { fill { color = #2A2035 } }\n"
			"    }\n"
			"  }\n"
			"}\n";
		static const char kNoPattern[] =
			"nkgui 0.3\n"
			"widgets {\n"
			"  Group \"colonne\" { placement = absolute\n"
			"    Button \"outil.deplacer\" { label = \"Deplacer\", tooltip = \"Deplacer l'objet\","
			" shortcut = \"W\", icon = move }\n"
			"    Panel \"propo\" { pos = (10, 60), size = (200, 60)\n"
			"      appearance { fill { color = #2A2035 } }\n"
			"    }\n"
			"    Panel \"ordinaire\" { pos = (10, 150), size = (200, 60)\n"
			"      appearance { fill { color = #2A2035 } }\n"
			"    }\n"
			"  }\n"
			"}\n";
		g_keepPixels = true;
		const Edit tr = MountText(kTrans, (uint32)(sizeof(kTrans) - 1u), 320, 260);
		const Edit noPattern = MountText(kNoPattern, (uint32)(sizeof(kNoPattern) - 1u), 320, 260);
		g_keepPixels = false;
		Check(tr.lu && noPattern.lu, "   les deux documents se lisent");
		printf("        raccourcis=%u infobulles=%u icones=%u manquantes=%u\n", tr.rap.shownShortcuts,
			   tr.rap.tooltipsSet, tr.rap.requestedIcons, tr.rap.missingIcons);

		// ── P8 : le raccourci se DECLARE sans souris ─────────────────────
		//  ⚠️ DEUX COMPTEURS, ET ILS NE DISENT PAS LA MEME CHOSE.
		//     `shownShortcuts` ne depend pas du pointeur : un document se
		//     juge sans souris. `tooltipsSet` exige un survol, et vaut donc
		//     ZERO ici -- ce zero est un fait, pas un manque.
		CheckEq(tr.rap.shownShortcuts, 1u, "   P8 : le `shortcut` declare est COMPTE");
		CheckEq(tr.rap.tooltipsSet, 0u, "   et aucune infobulle posee au repos — elle demande un survol");

		// ── P12 : sans jeu d'icones, on ne peint pas un carre muet ───────
		CheckEq(tr.rap.requestedIcons, 1u, "   P12 : l'icone demandee est comptee");
		CheckEq(tr.rap.missingIcons, 1u, "   et SANS jeu pose elle est comptee MANQUANTE — pas de carre muet");

		// ── P11 : les hachures se VOIENT ─────────────────────────────────
		//  🔴 ET LES PANNEAUX SONT POSES POUR UNE RAISON MESUREE. Premiere
		//     version : deux `Panel` dans une `VBox`. Resultat : 0 pixel de
		//     difference, motif ou pas, alors que le compteur d'apparences
		//     peintes montait bien de 2 a 3. Cause : un conteneur EN FLUX
		//     prend `CurrentRegion` -- TOUTE la region restante -- et ne
		//     fait pas avancer le curseur de son parent. Les deux panneaux se
		//     superposaient donc EXACTEMENT, et le second repeignait le
		//     premier, hachures comprises. *Le motif etait peint ; il etait
		//     recouvert.* Defaut signale a part : deux conteneurs en flux ne
		//     devraient pas se recouvrir.
		//
		//  ⚠️ LE CRITERE N'EST PAS « aHatches est vrai ». Ce depot a deja compte
		//     3 778 pixels traces que l'oeil ne voyait pas. Les deux documents
		//     sont IDENTIQUES a un mot pres : tout ce qui les separe est le
		//     motif. Si l'image ne change pas, il n'y a pas de motif.
		Check(tr.rap.paintedAppearances > noPattern.rap.paintedAppearances,
			  "   P11 : l'apparence hachuree est comptee peinte EN PLUS");
		{
			const uint32 diff = DifferingPixels(tr, noPattern);
			printf("        pixels qui different avec/sans le motif : %u\n", diff);
			Check(diff != 0xFFFFFFFFu, "   les deux images sont comparables");
			Check(diff > 50u, "   P11 : LE MOTIF SE VOIT — plus de 50 pixels changent");
		}

		// ── LE NEGATIF DU MOTIF INCONNU ──────────────────────────────────
		//  Un `pattern` que le monteur ne connait pas ne peint pas des hachures
		//  « par defaut » : il se compte. Peindre un autre motif dirait faux.
		static const char kUnknownPattern[] = "nkgui 0.3\n"
											  "widgets {\n"
											  "  Panel \"propo\" { size = (200, 60)\n"
											  "    appearance { fill { color = #2A2035 }, pattern = Pointilles }\n"
											  "  }\n"
											  "}\n";
		const Edit inc = MountText(kUnknownPattern, (uint32)(sizeof(kUnknownPattern) - 1u), 320, 120);
		printf("        motif inconnu : apparencesNonPeintes = %u\n", inc.rap.unpaintedAppearances);
		Check(inc.rap.unpaintedAppearances > 0u, "   NEGATIF : un motif inconnu est COMPTE, pas remplace par un autre");
	}

	// =========================================================================
	printf("\n-- P9 : `Slot` — les enfants de l'instance prennent leur place --\n");
	// =========================================================================
	//  🔴 CE QUE SON ABSENCE COUTAIT, ET C'ETAIT SILENCIEUX. Le patron REMPLACE
	//     l'instance : les enfants ecrits SUR l'instance n'etaient reinjectes
	//     nulle part, donc ils DISPARAISSAIENT — sans compteur, sans refus, sans
	//     trace. Mesure du 27/09, en ecrivant `composants.nkgui` : la
	//     specification demandait de signaler si le developpement ne le
	//     permettait pas. Il ne le permettait pas.
	{
		// `Categorie` est le composant EXACT du §3.5 de la specification de
		// NkAnimaEditor : un `Expander` dont le corps accueille des lignes.
		static const char kSlot[] = "nkgui 0.3\n"
									"component \"Categorie\" {\n"
									"  widgets {\n"
									"    Expander \"categorie\" {\n"
									"      label = \"?\"\n"
									"      expanded = true\n"
									"      Slot \"corps\" { }\n"
									"    }\n"
									"  }\n"
									"}\n"
									"widgets {\n"
									"  VBox \"colonne\" {\n"
									"    Categorie \"transformation\" {\n"
									"      label = \"Transformation\"\n"
									"      Button \"anim.inserer\" { label = \"Inserer\" }\n"
									"      Button \"anim.supprimer\" { label = \"Supprimer\" }\n"
									"    }\n"
									"  }\n"
									"}\n";
		const Edit av = MountText(kSlot, (uint32)(sizeof(kSlot) - 1u), 320, 220);
		Check(av.lu, "   le document a `Slot` se lit");
		printf("        remplis=%u vides=%u sansSlot=%u inconnus=%u montes=%u\n", av.composants.filledSlots,
			   av.composants.emptySlots, av.composants.childrenWithoutSlot, av.rap.unknownRoles, av.rap.mounted);
		CheckEq(av.composants.filledSlots, 1u, "   P9 : UN `Slot` rempli");
		CheckEq(av.composants.childrenWithoutSlot, 0u, "   et aucun enfant perdu");
		// ⚠️ LE CRITERE QUI COMPTE EST `montes`, PAS LE COMPTEUR DE `Slot`. Les
		//    deux boutons doivent EXISTER dans l'arbre monte : VBox + Expander +
		//    2 boutons = 4. Avant P9 il y en avait 2 — et rien ne le disait.
		Check(av.rap.mounted >= 4u, "   LES DEUX ENFANTS SONT MONTES — l'accordeon porte ses lignes");
		CheckEq(av.rap.unknownRoles, 0u, "   et `Slot` n'a pas survecu dans l'arbre (il ferait refuser le document)");

		// ── LE NEGATIF : UN PATRON SANS `Slot` NE JETTE PLUS EN SILENCE ──
		static const char kNoSlot[] = "nkgui 0.3\n"
									  "component \"Categorie\" {\n"
									  "  widgets {\n"
									  "    Expander \"categorie\" { label = \"?\", expanded = true }\n"
									  "  }\n"
									  "}\n"
									  "widgets {\n"
									  "  VBox \"colonne\" {\n"
									  "    Categorie \"transformation\" {\n"
									  "      label = \"Transformation\"\n"
									  "      Button \"anim.inserer\" { label = \"Inserer\" }\n"
									  "    }\n"
									  "  }\n"
									  "}\n";
		const Edit without = MountText(kNoSlot, (uint32)(sizeof(kNoSlot) - 1u), 320, 220);
		printf("        sans `Slot` : sansSlot=%u montes=%u\n", without.composants.childrenWithoutSlot,
			   without.rap.mounted);
		CheckEq(without.composants.childrenWithoutSlot, 1u,
				"   NEGATIF : des enfants sans place sont COMPTES — la faute d'hier, nommee");
		Check(!without.composants.Own(),
			  "   et le rapport n'est PAS propre : des enfants ecrits puis jetes sont une PERTE");
		Check(without.composants.rejected.Size() > 0u, "   le refus est NOMME");
		if (without.composants.rejected.Size() > 0u)
			printf("        refus : %s\n", without.composants.rejected[0].CStr());

		// ── UN `Slot` QUE PERSONNE NE REMPLIT DISPARAIT, ET SE COMPTE ────
		static const char kEmpty[] = "nkgui 0.3\n"
									 "component \"Categorie\" {\n"
									 "  widgets {\n"
									 "    Expander \"categorie\" { label = \"?\", expanded = true\n"
									 "      Slot \"corps\" { }\n"
									 "    }\n"
									 "  }\n"
									 "}\n"
									 "widgets {\n"
									 "  VBox \"colonne\" {\n"
									 "    Categorie \"vide\" { label = \"Vide\" }\n"
									 "  }\n"
									 "}\n";
		const Edit empty = MountText(kEmpty, (uint32)(sizeof(kEmpty) - 1u), 320, 160);
		printf("        `Slot` non rempli : vides=%u inconnus=%u\n", empty.composants.emptySlots,
			   empty.rap.unknownRoles);
		CheckEq(empty.composants.emptySlots, 1u, "   un `Slot` non rempli est COMPTE");
		CheckEq(empty.rap.unknownRoles, 0u, "   et RETIRE — sinon un role inconnu ferait refuser tout le document");
		Check(empty.composants.Own(), "   mais le rapport reste PROPRE : une place facultative n'est pas une faute");
	}

	// =========================================================================
	printf("\n-- P10 : `layout` — les dispositions d'amarrage vivent dans le document --\n");
	// =========================================================================
	//  « Un espace de travail EST une disposition. Aujourd'hui elle vivrait dans
	//  le C++ ; elle doit vivre dans le document, comme le reste. » (doc 09 P10)
	//
	//  ⚠️ CE BANC NE VERIFIE PAS QU'UN PANNEAU EST AMARRE, et il ne le pourrait
	//     pas : amarrer, c'est decider de la place d'un PANNEAU de l'application
	//     — un objet que le document ne connait pas et que le monteur ne possede
	//     pas. Ce qui est mesurable ici, c'est que la section est LUE, EXPOSEE, et
	//     que ses fautes sont NOMMEES. L'hote applique.
	{
		static const char kLayout[] = "nkgui 0.3\n"
									  "layout \"animation\" {\n"
									  "  dock \"vue\"         center\n"
									  "  dock \"scene\"       left   0.16\n"
									  "  dock \"details\"     right  0.22\n"
									  "  dock \"sequenceur\"  bottom 0.30\n"
									  "}\n"
									  "widgets {\n"
									  "  Text \"titre\" { text = \"Atelier\" }\n"
									  "}\n";
		nkentseu::NkArchive arcL;
		NkGuiDiag errL;
		Check(NkGuiArchive::Read(kLayout, (uint32)(sizeof(kLayout) - 1u), arcL, errL),
			  "   le document a `layout` se lit");
		NkVector<NkGuiLayoutRule> disp;
		NkGuiLayoutsReport ratioL;
		const bool luL = NkGuiReadLayouts(arcL, disp, ratioL);
		Check(luL, "   la section `layout` est trouvee");
		printf("        dispositions=%u amarrages=%u cotesInconnus=%u horsBornes=%u centres=%u\n", ratioL.layouts,
			   ratioL.dockings, ratioL.unknownSides, ratioL.fractionsOutOfBounds, ratioL.multipleCenters);
		CheckEq(ratioL.layouts, 1u, "   UNE disposition");
		CheckEq(ratioL.dockings, 4u, "   QUATRE amarrages — les quatre lignes `dock`");
		Check(ratioL.Own(), "   et le rapport est propre");
		if (disp.Size() == 1u && disp[0].dockings.Size() == 4u) {
			Check(disp[0].name.Compare(NkString("animation")) == 0,
				  "   la disposition porte son nom, guillemets retires");
			for (uint32 k = 0; k < 4u; ++k)
				printf("        %-12s %-7s %.2f\n", disp[0].dockings[k].panel.CStr(),
					   NkGuiSideName(disp[0].dockings[k].side), (double)disp[0].dockings[k].fraction);
			Check(disp[0].dockings[0].side == NkGuiSide::NK_GuiSide_Center, "   `vue` au centre");
			// ⚠️ LE CENTRE N'A PAS DE FRACTION, et c'est un critere : il prend ce
			//    qui reste. Lui en donner une lui ferait dire deux choses.
			Check(!disp[0].dockings[0].aFraction, "   et le centre n'a PAS de fraction");
			Check(disp[0].dockings[1].side == NkGuiSide::NK_GuiSide_Left && disp[0].dockings[1].fraction > 0.15f &&
					  disp[0].dockings[1].fraction < 0.17f,
				  "   `scene` a gauche a 0,16 — le POINT decimal est lu, pas la virgule");
			Check(disp[0].dockings[3].side == NkGuiSide::NK_GuiSide_Bottom, "   `sequenceur` en bas");
		}

		// ── LES TROIS REFUS, ET ILS NE SE CONFONDENT PAS ─────────────────
		static const char kMistakes[] = "nkgui 0.3\n"
										"layout \"casse\" {\n"
										"  dock \"vue\"     center\n"
										"  dock \"autre\"   center\n"
										"  dock \"scene\"   gauche_haut 0.16\n"
										"  dock \"details\" right 1.4\n"
										"}\n";
		nkentseu::NkArchive arcF;
		NkGuiDiag errF;
		Check(NkGuiArchive::Read(kMistakes, (uint32)(sizeof(kMistakes) - 1u), arcF, errF),
			  "   le document fautif se lit");
		NkVector<NkGuiLayoutRule> dispF;
		NkGuiLayoutsReport ratioF;
		(void)NkGuiReadLayouts(arcF, dispF, ratioF);
		printf("        fautes : cotesInconnus=%u horsBornes=%u centresMultiples=%u\n", ratioF.unknownSides,
			   ratioF.fractionsOutOfBounds, ratioF.multipleCenters);
		CheckEq(ratioF.unknownSides, 1u, "   NEGATIF : un cote inconnu est COMPTE, pas devine");
		CheckEq(ratioF.fractionsOutOfBounds, 1u,
				"   NEGATIF : une fraction hors ]0,1[ est COMPTEE, pas ramenee dans les bornes");
		CheckEq(ratioF.multipleCenters, 1u, "   NEGATIF : deux centres sont COMPTES — la zone restante est UNE");
		Check(!ratioF.Own(), "   et le rapport n'est PAS propre");
		Check(ratioF.rejected.Size() == 3u, "   les trois refus sont NOMMES, un par cause");
		for (uint32 k = 0; k < (uint32)ratioF.rejected.Size(); ++k)
			printf("        refus : %s\n", ratioF.rejected[k].CStr());
	}

	printf("\n=== %d / %d ===\n", g_pass, g_pass + g_fail);
	if (g_fail > 0)
		printf("    %d ECHEC(S)\n", g_fail);
	return g_fail > 0 ? 1 : 0;
}

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
