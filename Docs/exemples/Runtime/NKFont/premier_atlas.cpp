/**
 * @file premier_atlas.cpp
 * @brief Exemple de la documentation (NKFont) : un atlas avec la police embarquée Inter, puis la mesure d'un texte.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premier_atlas.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKLogger/NkLog.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// NKFont écrit une ligne de journal par police chargée : on retire les destinations du journal global, la sortie
	// reste celle de l'exemple.
	NkLog::Instance().ClearSinks();

	// [extrait:atlas]
	// Un atlas, une police : Inter, embarquée dans le binaire, à 18 pixels de l'ascendant au descendant. AddToAtlas
	// décompresse la police, choisit son réglage (NkFontDetector) et l'ajoute ; Build rasterise ses glyphes.
	NkFontAtlas atlas;
	NkFont *inter = NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::NK_EmbeddedFontId_Inter, 18.f);
	NkPrintln("police ajoutée : {}", inter != nullptr ? "oui" : "non");
	NkPrintln("atlas prêt avant Build : {}", atlas.IsBuilt() ? "oui" : "non");
	const bool construit = atlas.Build();
	NkPrintln("Build : {}", construit ? "réussi" : "échec");
	if (inter == nullptr || !construit) {
		return 1;
	}
	// [/extrait]

	// [extrait:texture]
	// La texture à envoyer à la carte : un octet de couverture par texel.
	nkft_uint8 *pixels = nullptr;
	nkft_int32 largeur = 0, hauteur = 0, octets = 0;
	atlas.GetTexDataAsAlpha8(&pixels, &largeur, &hauteur, &octets);
	NkPrintln("texture : {} octet par texel, non vide : {}", octets,
			  (pixels != nullptr && largeur > 0 && hauteur > 0) ? "oui" : "non");
	// Les plages par défaut (U+0020 à U+00FF) : chaque caractère qu'Inter possède devient un glyphe.
	NkPrintln("glyphes : {}", inter->glyphCount);
	// [/extrait]

	// [extrait:mesure]
	// Les mesures de la police et d'un texte, en pixels.
	NkPrintln("'A' : avance {:.2f} px", inter->GetCharAdvance('A'));
	NkPrintln("ascendant {:.2f} px, descendant {:.2f} px, ligne {:.2f} px", inter->ascent, inter->descent,
			  inter->lineAdvance);
	NkPrintln("largeur de « Bonjour » : {:.2f} px", inter->CalcTextSizeX("Bonjour"));
	// Un caractère absent de l'atlas (U+4E2D, un idéogramme) : FindGlyph rend le glyphe de repli, '?'.
	const NkFontGlyph *sansRepli = inter->FindGlyphNoFallback(0x4E2Du);
	const NkFontGlyph *avecRepli = inter->FindGlyph(0x4E2Du);
	NkPrintln("U+4E2D sans repli : {}", sansRepli != nullptr ? "présent" : "absent");
	NkPrintln("U+4E2D avec repli : '?' : {}", (avecRepli != nullptr && avecRepli->codepoint == '?') ? "oui" : "non");
	// [/extrait]
	return 0;
}
