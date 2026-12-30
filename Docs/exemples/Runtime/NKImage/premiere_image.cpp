/**
 * @file premiere_image.cpp
 * @brief Exemple de la documentation (NKImage) : créer une image, dessiner dedans, la réduire de moitié, l'encoder en PNG
 *        en mémoire, puis la relire et vérifier un pixel.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premiere_image.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKImage/Core/NkImage.h"
#include "NKMemory/NkAllocator.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:creer]
	// Une image de 8 × 8 pixels RGBA (4 octets par pixel), pixels à zéro au départ.
	NkImage img = NkImage::Alloc(8, 8, NkImagePixelFormat::NK_ImagePixelFormat_RGBA32);
	NkPrintln("image : {} x {}, {} canaux, valide {}", img.Width(), img.Height(), img.Channels(),
			  img.IsValid() ? "oui" : "non");

	// Fond noir opaque, puis la moitié gauche en rouge.
	img.Fill(math::NkColor(0, 0, 0, 255));
	img.FillRect(0, 0, 4, 8, math::NkColor(255, 0, 0, 255));
	const math::NkColor gauche = img.GetPixel(1, 1);
	const math::NkColor droite = img.GetPixel(6, 1);
	NkPrintln("pixel (1, 1) : {} {} {} {}", (int32)gauche.r, (int32)gauche.g, (int32)gauche.b, (int32)gauche.a);
	NkPrintln("pixel (6, 1) : {} {} {} {}", (int32)droite.r, (int32)droite.g, (int32)droite.b, (int32)droite.a);
	// [/extrait]

	// [extrait:reduire]
	// ReduceHalf rend une NOUVELLE image, deux fois plus petite ; img ne change pas.
	NkImage moitie = img.ReduceHalf();
	const math::NkColor m = moitie.GetPixel(0, 0);
	NkPrintln("moitié : {} x {}, pixel (0, 0) : {} {} {}", moitie.Width(), moitie.Height(), (int32)m.r, (int32)m.g,
			  (int32)m.b);
	// [/extrait]

	// [extrait:png]
	// EncodePNG alloue le tampon par NkAlloc : c'est à toi de le rendre par memory::NkFree.
	uint8 *png = nullptr;
	usize taille = 0;
	const bool encode = img.EncodePNG(png, taille);
	NkPrintln("PNG encodé : {}, tampon non vide : {}", encode ? "oui" : "non", taille > 0 ? "oui" : "non");

	// On relit le PNG dans une autre image et on compare un pixel.
	NkImage relue;
	const bool lue = relue.LoadFromMemory(png, taille);
	memory::NkFree(png);
	const math::NkColor r = relue.GetPixel(1, 1);
	NkPrintln("PNG relu : {}, {} x {}, pixel (1, 1) : {} {} {} {}", lue ? "oui" : "non", relue.Width(),
			  relue.Height(), (int32)r.r, (int32)r.g, (int32)r.b, (int32)r.a);
	// [/extrait]

	return 0;
}
