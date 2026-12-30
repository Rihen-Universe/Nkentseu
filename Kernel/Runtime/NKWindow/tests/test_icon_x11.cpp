/**
 * @file test_icon_x11.cpp
 * @brief L'icone de la fenetre sous X11 (_NET_WM_ICON), eprouvee sur une image dont
 *        CHAQUE pixel se calcule : l'attendu ne passe pas par le code qu'on eprouve.
 * @details PRE-ENREGISTREMENT (ecrit avant le premier chiffre) :
 *            (x1) emballage : une image L x H donne L*H + 2 cardinaux ; les deux
 *                 premiers sont L puis H ; le pixel (x, y) vaut 0xAARRGGBB -- alpha en
 *                 poids fort, lignes du HAUT vers le bas
 *            (x2) deux images : emballees a la suite, dans l'ordre donne
 *            (x3) une image invalide (tampon trop court) est sautee, jamais lue
 *            (x4) plafond : l'image qui le depasse est laissee, la suivante, plus
 *                 petite, est emballee quand meme
 *            (x5) [serveur X] une fenetre creee avec ces images porte _NET_WM_ICON, de
 *                 type CARDINAL, format 32, et XGetWindowProperty en rend exactement
 *                 les cardinaux de (x2)
 *            (x6) [serveur X] sans `iconImages`, la propriete N'EXISTE PAS : (x5) ne
 *                 peut pas reussir sur une propriete que quelqu'un d'autre aurait posee
 *
 *          (x5) et (x6) demandent un serveur X : `xvfb-run -a <le banc>`. La fenetre est
 *          creee INVISIBLE (jamais affichee, elle ne prend le focus a personne).
 *          ⚠️ SANS SERVEUR X CES DEUX CAS ECHOUENT, avec le motif. Un banc qui passerait
 *             vert faute d'ecran ne dirait rien de l'icone.
 *
 *          Contre-epreuves (08/10, WSL clang 18, Xvfb) -- chacune fait echouer le banc :
 *            R et B echanges dans NkX11WrapIcons            -> (x1) a (x5)
 *            le tableau de uint32 passe tel quel a XChangeProperty -> (x5)
 *            l'appel NkXLibSetIcon retire de Create             -> (x5)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkPlatformDetect.h"

#if defined(NKENTSEU_PLATFORM_LINUX) && defined(NKENTSEU_WINDOWING_XLIB)

#include "NKWindow/NKWindow.h"
#include "NKWindow/Platform/Common/NkX11Icon.h"

#include <X11/Xlib.h>
#include <X11/Xatom.h>

// ⚠️ Xlib definit `True`, `False`, `None` et `Success` en MACROS : `TestAssert::True` (derriere
//    ASSERT_TRUE) ne leur survit pas. On garde les VALEURS sous un nom a nous, on rend les noms.
namespace {
	constexpr int kXSuccess = Success;
	constexpr Atom kXNone = None;
	constexpr Bool kXFalse = False;
} // namespace

#undef True
#undef False
#undef None
#undef Success

using namespace nkentseu;

namespace {

	// Les quatre canaux du pixel (x, y). R et B ne sont jamais egaux partout, les
	// lignes et les colonnes ne se ressemblent pas : un echange de canaux, de
	// largeur et de hauteur ou de sens des lignes change la valeur.
	uint8 ChannelR(uint32 x, uint32 y) {
		return static_cast<uint8>((x * 37u + y * 11u + 3u) & 0xFFu);
	}

	uint8 ChannelG(uint32 x, uint32 y) {
		return static_cast<uint8>((x * 5u + y * 59u + 17u) & 0xFFu);
	}

	uint8 ChannelB(uint32 x, uint32 y) {
		return static_cast<uint8>((x * 101u + y * 7u + 200u) & 0xFFu);
	}

	uint8 ChannelA(uint32 x, uint32 y) {
		return static_cast<uint8>(255u - ((x + y * 7u) & 0x7Fu));
	}

	/// Le cardinal ATTENDU du pixel (x, y), ecrit depuis la norme EWMH.
	uint32 Expected(uint32 x, uint32 y) {
		return (static_cast<uint32>(ChannelA(x, y)) << 24) | (static_cast<uint32>(ChannelR(x, y)) << 16) |
			   (static_cast<uint32>(ChannelG(x, y)) << 8) | static_cast<uint32>(ChannelB(x, y));
	}

	NkWindowIconImage Build(uint32 width, uint32 height) {
		NkWindowIconImage image;
		image.width = width;
		image.height = height;
		image.pixels.Resize(static_cast<usize>(width) * height * 4u);
		for (uint32 y = 0; y < height; ++y) {
			for (uint32 x = 0; x < width; ++x) {
				uint8 *p = image.pixels.Data() + (static_cast<usize>(y) * width + x) * 4u;
				p[0] = ChannelR(x, y);
				p[1] = ChannelG(x, y);
				p[2] = ChannelB(x, y);
				p[3] = ChannelA(x, y);
			}
		}
		return image;
	}

	/// Compte les cardinaux qui different de l'attendu pour UNE image posee a
	/// `debut` ; -1 si l'en-tete (largeur, hauteur) est faux.
	template <typename Word> int32 Deviations(const Word *words, usize start, uint32 width, uint32 height) {
		if (static_cast<uint32>(words[start]) != width || static_cast<uint32>(words[start + 1]) != height)
			return -1;
		int32 deviations = 0;
		for (uint32 y = 0; y < height; ++y)
			for (uint32 x = 0; x < width; ++x)
				if (static_cast<uint32>(words[start + 2u + static_cast<usize>(y) * width + x]) != Expected(x, y))
					++deviations;
		return deviations;
	}

	// Deux tailles, la premiere NON carree (largeur != hauteur).
	constexpr uint32 kL1 = 5, kH1 = 3, kL2 = 16, kH2 = 16;
	constexpr usize kN1 = 2u + kL1 * kH1;
	constexpr usize kN2 = 2u + kL2 * kH2;

} // namespace

TEST_CASE(NKWindowIconX11, X1_X2_Wrapping) {
	NkVector<NkWindowIconImage> images;
	images.PushBack(Build(kL1, kH1));
	images.PushBack(Build(kL2, kH2));
	NkVector<uint32> cardinals;

	ASSERT_EQUAL(2u, NkX11WrapIcons(images, 1u << 20, cardinals));
	ASSERT_EQUAL(static_cast<uint32>(kN1 + kN2), static_cast<uint32>(cardinals.Size()));
	if (cardinals.Size() == kN1 + kN2) {
		ASSERT_EQUAL(0, Deviations(cardinals.Data(), 0u, kL1, kH1));
		ASSERT_EQUAL(0, Deviations(cardinals.Data(), kN1, kL2, kH2));
	}
}

TEST_CASE(NKWindowIconX11, X3_InvalidImageSkipped) {
	NkVector<NkWindowIconImage> images;
	// (30/12/2026) « court » était devenu « short », un mot réservé du C++ (d66ef696a) : le banc X11 ne compilait plus.
	NkWindowIconImage shortImage = Build(8u, 8u);
	shortImage.pixels.Resize(8u * 8u * 4u - 4u); // un pixel de moins que ce qu'elle annonce
	images.PushBack(shortImage);
	images.PushBack(Build(kL1, kH1));
	NkVector<uint32> cardinals;

	ASSERT_EQUAL(1u, NkX11WrapIcons(images, 1u << 20, cardinals));
	ASSERT_EQUAL(static_cast<uint32>(kN1), static_cast<uint32>(cardinals.Size()));
	if (cardinals.Size() == kN1) {
		ASSERT_EQUAL(0, Deviations(cardinals.Data(), 0u, kL1, kH1));
	}
}

TEST_CASE(NKWindowIconX11, X4_Ceiling) {
	NkVector<NkWindowIconImage> images;
	images.PushBack(Build(kL2, kH2)); // 258 cardinaux : depasse
	images.PushBack(Build(kL1, kH1)); // 17 cardinaux : tient
	NkVector<uint32> cardinals;

	ASSERT_EQUAL(1u, NkX11WrapIcons(images, 100u, cardinals));
	ASSERT_EQUAL(static_cast<uint32>(kN1), static_cast<uint32>(cardinals.Size()));
	if (cardinals.Size() == kN1) {
		ASSERT_EQUAL(0, Deviations(cardinals.Data(), 0u, kL1, kH1));
	}
	// Rien ne tient : rien n'est emballe, et le tableau est vide.
	ASSERT_EQUAL(0u, NkX11WrapIcons(images, 10u, cardinals));
	ASSERT_EQUAL(0u, static_cast<uint32>(cardinals.Size()));
}

namespace {

	/// Une fenetre de banc, INVISIBLE. `withIcon` : les deux images de (x2).
	struct NkWindowIcon {
			NkWindow window;
			bool ok = false;

			explicit NkWindowIcon(bool withIcon) {
				NkWESystem::Instance().Initialize();
				NkWindowConfig cfg;
				cfg.title = "NKWindow_Tests icone";
				cfg.width = 320;
				cfg.height = 200;
				cfg.visible = false; // jamais affichee : elle ne prend le focus a personne
				if (withIcon) {
					cfg.iconImages.PushBack(Build(kL1, kH1));
					cfg.iconImages.PushBack(Build(kL2, kH2));
				}
				ok = window.Create(cfg);
			}

			~NkWindowIcon() {
				if (ok)
					window.Close();
			}
	};

	/// Lit _NET_WM_ICON. Rend le nombre d'elements, 0 si la propriete n'existe pas.
	/// `mots` est a rendre par XFree.
	unsigned long ReadIcon(NkWindow &window, Atom &type, int &format, unsigned long &rest, unsigned char *&words) {
		::Display *d = window.mData.mDisplay;
		const Atom atom = XInternAtom(d, "_NET_WM_ICON", kXFalse);
		unsigned long n = 0;
		type = kXNone;
		format = 0;
		rest = 0;
		words = nullptr;
		XSync(d, kXFalse);
		if (XGetWindowProperty(d, window.mData.mXid, atom, 0, 1L << 20, kXFalse, AnyPropertyType, &type, &format, &n,
							   &rest, &words) != kXSuccess)
			return 0;
		return n;
	}

} // namespace

TEST_CASE(NKWindowIconX11, X5_WindowCarriesItsIcon) {
	NkWindowIcon f(true);
	ASSERT_TRUE_MSG(f.ok, "fenetre non creee : pas de serveur X ? Lancer sous xvfb-run -a");
	if (!f.ok)
		return;

	Atom type = kXNone;
	int format = 0;
	unsigned long rest = 0;
	unsigned char *data = nullptr;
	const unsigned long n = ReadIcon(f.window, type, format, rest, data);

	ASSERT_TRUE_MSG(type == XA_CARDINAL, "_NET_WM_ICON absente ou d'un autre type que CARDINAL");
	ASSERT_EQUAL(32, format);
	ASSERT_EQUAL(0u, static_cast<uint32>(rest));
	ASSERT_EQUAL(static_cast<uint32>(kN1 + kN2), static_cast<uint32>(n));
	if (data && type == XA_CARDINAL && format == 32 && n == kN1 + kN2) {
		// Xlib rend un format 32 en `long` (8 octets sous LP64).
		const unsigned long *words = reinterpret_cast<const unsigned long *>(data);
		ASSERT_EQUAL(0, Deviations(words, 0u, kL1, kH1));
		ASSERT_EQUAL(0, Deviations(words, kN1, kL2, kH2));
	}
	if (data)
		XFree(data);
}

TEST_CASE(NKWindowIconX11, X6_NoImagesNoProperty) {
	NkWindowIcon f(false);
	ASSERT_TRUE_MSG(f.ok, "fenetre non creee : pas de serveur X ? Lancer sous xvfb-run -a");
	if (!f.ok)
		return;

	Atom type = kXNone;
	int format = 0;
	unsigned long rest = 0;
	unsigned char *data = nullptr;
	const unsigned long n = ReadIcon(f.window, type, format, rest, data);

	ASSERT_EQUAL(0u, static_cast<uint32>(n));
	ASSERT_TRUE(type == kXNone);
	if (data)
		XFree(data);
}

#endif // NKENTSEU_PLATFORM_LINUX && NKENTSEU_WINDOWING_XLIB
