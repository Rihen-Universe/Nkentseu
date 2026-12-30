/**
 * @file ui_pont_police.cpp
 * @brief Exemple compilé de la page a_compiler/NkUIFontBridge.md : le pont entre une police NkUI et un chargeur de polices
 *        fourni par l'application (InitCustom). Le chargeur de l'exemple « dessine » chaque caractère en un bloc plein,
 * @details sans fichier de police ni bibliothèque de rastérisation. NKUI est déprécié (remplacé par NKEditorKit et NKGui) :
 *          l'exemple le documente tel qu'il est. Sortie comparée à ui_pont_police.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKUI/NkUIFontBridge.h"
#include "NKUI/NkUIFont.h"
#include "NKLogger/NkLog.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::nkui;

namespace {
	int32 g_detruites = 0;

	// Le chargeur : le « handle » est un simple entier (la taille demandée).
	bool Charger(const char *, const nkft_uint8 *, nkft_size, nkft_float32 sizePx, void *, void **sortie) {
		static int32 poignee = 0;
		poignee = static_cast<int32>(sizePx);
		*sortie = &poignee;
		return true;
	}
	// La boîte d'un glyphe : un bloc de 6 sur 8 pour les lettres et chiffres, rien pour l'espace.
	bool Boite(void *, nkft_uint32 cp, void *, nkft_int32 *w, nkft_int32 *h) {
		if (cp == ' ') {
			*w = 0;
			*h = 0;
			return true;
		}
		*w = 6;
		*h = 8;
		return true;
	}
	// Le glyphe : le chargeur rastérise DIRECTEMENT dans l'atlas (ici : des pixels pleins) et renseigne les mesures.
	bool Glyphe(void *, nkft_uint32 cp, nkft_uint8 *pixels, nkft_int32 largeurAtlas, nkft_int32 x, nkft_int32 y,
				nkft_int32 w, nkft_int32 h, void *, NkUIGlyph *sortie) {
		for (nkft_int32 j = 0; j < h; ++j) {
			for (nkft_int32 i = 0; i < w; ++i) {
				pixels[(y + j) * largeurAtlas + (x + i)] = 255;
			}
		}
		sortie->codepoint = cp;
		sortie->advanceX = 7.f;
		return true;
	}
	void Metriques(void *, void *, NkUIFontMetrics *m) {
		m->ascender = 8.f;
		m->descender = 2.f;
		m->lineGap = 1.f;
		m->lineHeight = 11.f;
		m->spaceWidth = 4.f;
	}
	void Detruire(void *, void *) {
		++g_detruites;
	}
} // namespace

int main() {
	logger.SetEnabled(false); // le pont écrit des messages d'information : on les coupe pour la sortie de l'exemple

	// L'atlas pèse un mégaoctet : sur le tas.
	NkUIFontAtlas *atlas = new NkUIFontAtlas();
	NkUIFont police;

	NkUIFontLoaderDesc desc;
	desc.LoadFont = Charger;
	desc.GetGlyph = Glyphe;
	desc.GetBBox = Boite;
	desc.GetMetrics = Metriques;
	desc.Destroy = Detruire;
	NkPrintln("descripteur complet : {}", desc.IsValid() ? "oui" : "non");

	NkUIFontBridge pont;
	const bool ok = pont.InitCustom(atlas, &police, "police-carree", 16.f, desc, NkUIFontBridge::RangesASCII());
	NkPrintln("InitCustom : {}", ok ? "réussi" : "échec");
	NkPrintln("police : taille {}, hauteur de ligne {}, atlas branché : {}", police.size, police.metrics.lineHeight,
			  police.atlas == atlas ? "oui" : "non");
	NkPrintln("glyphes dans l'atlas : {}", atlas->numGlyphs);
	const NkUIGlyph *a = atlas->Find('A');
	NkPrintln("'A' trouvé : {}, avance {}", a != nullptr ? "oui" : "non", a != nullptr ? a->advanceX : 0.f);
	const NkUIGlyph *espace = atlas->Find(' ');
	NkPrintln("espace trouvé : {}", espace != nullptr ? "oui" : "non");
	NkPrintln("caractère hors plage 'é' trouvé : {}", atlas->Find(0xE9) != nullptr ? "oui" : "non");
	NkPrintln("largeur de \"AB\" : {}", police.MeasureWidth("AB"));
	pont.Destroy();
	NkPrintln("Destroy a appelé le chargeur : {} fois", g_detruites);

	// Contre-épreuve : un descripteur incomplet est refusé.
	NkUIFontLoaderDesc incomplet = desc;
	incomplet.GetBBox = nullptr;
	NkUIFontBridge pont2;
	NkUIFont police2;
	NkPrintln("descripteur sans GetBBox : valide {}, InitCustom {}", incomplet.IsValid() ? "oui" : "non",
			  pont2.InitCustom(atlas, &police2, "x", 16.f, incomplet) ? "réussi" : "refusé");
	delete atlas;
	return 0;
}
