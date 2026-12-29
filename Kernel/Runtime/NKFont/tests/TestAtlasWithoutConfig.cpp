// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// TestAtlasWithoutConfig.cpp
// =============================================================================
// Description :
//   UNE POLICE AJOUTEE SANS CONFIGURATION DOIT SE DESSINER.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (13/10/2026) — L'ATLAS ENTIEREMENT TRANSPARENT
// =============================================================================
//  Un etudiant ecrit ce que l'en-tete lui propose :
//
//      atlas.AddFontFromFile(chemin, 18.f);   // le troisieme argument vaut nullptr
//      atlas.Build();
//
//  et obtient une texture dont TOUS les octets valent zero, sans une erreur.
//  La cause tenait en une ligne du constructeur : `memset(configs, 0, ...)`
//  effacait les valeurs par defaut que `NkFontConfig` declare, et l'ajout sans
//  configuration ne les reposait pas. Trois champs en mouraient :
//
//    - `rasterizerMultiply` = 0 au lieu de 1 : chaque glyphe, une fois dessine,
//      etait multiplie par zero ;
//    - `glyphMaxAdvanceX`   = 0 au lieu de 1e9 : chaque lettre avancait de zero,
//      tout le texte se serait empile sur lui-meme ;
//    - `glyphFallback`      = 0 au lieu de '?'.
//
//  Les polices embarquees (`NkFontEmbedded::AddToAtlas`) n'en souffraient pas :
//  elles construisent leur propre `NkFontConfig` et la passent. C'est pourquoi
//  NKGui, NKCode et les demos n'ont jamais rien montre.
//
// =============================================================================
//  CE QUE CE BANC MESURE
// =============================================================================
//  L'encre : la somme de tous les octets de l'atlas, et le nombre d'octets non
//  nuls -- comptes sur TOUT l'atlas, pas sur un echantillon.
//
//  ⚠️ LE NEGATIF EST DANS LE MEME BINAIRE : un multiplicateur nul demande EXPRES
//     doit donner zero octet non nul. Sans lui, « l'atlas porte de l'encre »
//     pourrait etre vrai pour une raison etrangere aux glyphes, et le banc ne
//     saurait pas rougir.
//
//  ⚠️ LE CRITERE FORT EST UNE EGALITE, PAS UN SEUIL : sans configuration, l'atlas
//     doit etre IDENTIQUE, a l'octet pres, a celui que donne `NkFontConfig()`.
//     Un seuil (« plus de mille octets non nuls ») laisserait passer un atlas a
//     moitie eteint.
// =============================================================================

#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKFont/NkFont.h"

#include <cstdio>

using namespace nkentseu;

/// (14/10) Les temoins de l'atlas SDF (tests/TestAtlasSdf.cpp).
void NkTestsAtlasSdf(void (*check)(bool, const char *), const nkft_uint8 *bytes, nkft_uint32 size);
/// (05/11) Les temoins des glyphes composes (tests/TestCompositeGlyphs.cpp).
void NkTestsCompositeGlyphs(void (*check)(bool, const char *));
/// (07/11) Les temoins du decodage UTF-8 : il s'arrete au terminateur et a la borne (tests/TestUtf8Decoding.cpp).
void NkTestsUtf8Decoding(void (*check)(bool, const char *));
/// (27/11) Les temoins de la lecture d'un fichier : AddFontFromFile lit par NkFile, entier et en binaire
/// (tests/TestFileReading.cpp).
void NkTestsFileReading(void (*check)(bool, const char *), const nkft_uint8 *bytes, nkft_uint32 size);

namespace {

	/// Ce qu'on lit d'un atlas construit.
	struct Measurement {
			bool built = false;
			unsigned long long sum = 0; ///< Somme de tous les octets de l'atlas.
			unsigned nonZero = 0;		///< Octets non nuls, sur tout l'atlas.
			int width = 0, height = 0;
			float advanceA = 0.f, advanceI = 0.f;
			unsigned fallback = 0; ///< Point de code du glyphe de repli ; 0 = aucun.
	};

	int gVerts = 0, gFailures = 0;

	void Check(bool ok, const char *name) {
		std::printf("  [%s] %s\n", ok ? " OK " : "FAIL", name);
		if (ok)
			++gVerts;
		else
			++gFailures;
	}

	/// La premiere police vectorielle embarquee disponible : le banc ne depend d'aucun fichier.
	const NkEmbeddedFontData *Font() {
		const NkEmbeddedFontId order[] = {NkEmbeddedFontId::NK_EmbeddedFontId_Inter,
										  NkEmbeddedFontId::NK_EmbeddedFontId_DejaVu_Sans_Mono,
										  NkEmbeddedFontId::NK_EmbeddedFontId_Default};
		for (NkEmbeddedFontId id : order)
			if (NkFontEmbedded::IsAvailable(id))
				return NkFontEmbedded::GetData(id);
		return nullptr;
	}

	Measurement Read(NkFontAtlas &atlas, NkFont *font) {
		Measurement m;
		if (!font || !atlas.Build())
			return m;
		nkft_uint8 *px = nullptr;
		nkft_int32 l = 0, h = 0;
		atlas.GetTexDataAsAlpha8(&px, &l, &h);
		if (!px || l <= 0 || h <= 0)
			return m;
		m.built = true;
		m.width = l;
		m.height = h;
		const long total = static_cast<long>(l) * static_cast<long>(h);
		for (long i = 0; i < total; ++i) {
			m.sum += px[i];
			if (px[i] != 0)
				++m.nonZero;
		}

		if (const NkFontGlyph *g = font->FindGlyphNoFallback('A'))
			m.advanceA = g->advanceX;
		if (const NkFontGlyph *g = font->FindGlyphNoFallback('i'))
			m.advanceI = g->advanceX;
		if (font->fallbackGlyph)
			m.fallback = static_cast<unsigned>(font->fallbackGlyph->codepoint);
		return m;
	}

	/// Un atlas neuf, une police, la configuration donnee (nullptr = aucune).
	Measurement Build(const nkft_uint8 *bytes, nkft_uint32 size, const NkFontConfig *cfg) {
		NkFontAtlas *atlas = new NkFontAtlas();
		const Measurement m = Read(*atlas, atlas->AddFontFromMemory(bytes, size, 18.f, cfg));
		delete atlas;
		return m;
	}

	bool Identical(const Measurement &a, const Measurement &b) {
		return a.built && b.built && a.sum == b.sum && a.nonZero == b.nonZero && a.width == b.width &&
			   a.height == b.height && a.advanceA == b.advanceA && a.advanceI == b.advanceI && a.fallback == b.fallback;
	}

	void Report(const char *name, const Measurement &m) {
		std::printf("  %-34s : %s, atlas %dx%d, somme %llu, %u octets non nuls, avance A %.2f, i %.2f, repli U+%04X\n",
					name, m.built ? "construit" : "NON construit", m.width, m.height, m.sum, m.nonZero,
					static_cast<double>(m.advanceA), static_cast<double>(m.advanceI), m.fallback);
	}

} // namespace

int main() {
	std::printf("===== NKFont_Tests : une police sans configuration =====\n");
	const NkEmbeddedFontData *font = Font();
	if (!font) {
		std::printf("  [FAIL] aucune police embarquee disponible : le banc ne peut rien mesurer\n");
		return 1;
	}

	nkft_uint32 size = 0;
	nkft_uint8 *bytes = NkFontEmbedded::DecompressData(*font, &size);
	if (!bytes || size == 0) {
		std::printf("  [FAIL] la police « %s » ne se decompresse pas\n", font->name);
		return 1;
	}

	std::printf("  police : %s, %u octets\n", font->name, static_cast<unsigned>(size));

	// ── la reference : la configuration par defaut, ecrite en toutes lettres ──
	const NkFontConfig byDefault;
	const Measurement reference = Build(bytes, size, &byDefault);
	Report("configuration par defaut", reference);

	// ── le cas de l'etudiant : aucune configuration ──
	const Measurement without = Build(bytes, size, nullptr);
	Report("sans configuration", without);

	// ── le negatif : un multiplicateur nul, demande expres ──
	NkFontConfig disabled;
	disabled.rasterizerMultiply = 0.f;
	const Measurement zeroed = Build(bytes, size, &disabled);
	Report("multiplicateur nul (negatif)", zeroed);

	// ── un emplacement reutilise : une police reglee, Clear(), puis une police sans configuration ──
	Measurement reused;
	{
		NkFontAtlas *atlas = new NkFontAtlas();
		NkFontConfig tuned;
		tuned.rasterizerMultiply = 0.5f;
		tuned.glyphMaxAdvanceX = 3.f;
		tuned.glyphFallback = 'X';
		(void)Read(*atlas, atlas->AddFontFromMemory(bytes, size, 18.f, &tuned));
		atlas->Clear();
		reused = Read(*atlas, atlas->AddFontFromMemory(bytes, size, 18.f, nullptr));
		delete atlas;
	}

	Report("sans configuration, apres Clear()", reused);

	// ── le repli CHOISI : `glyphFallback` doit etre honore, seul puis avec une police fusionnee ──
	NkFontConfig fallbackX;
	fallbackX.glyphFallback = 'X';
	const Measurement chosen = Build(bytes, size, &fallbackX);
	Report("repli choisi : X", chosen);
	Measurement merged;
	{
		NkFontAtlas *atlas = new NkFontAtlas();
		NkFont *base = atlas->AddFontFromMemory(bytes, size, 18.f, &fallbackX);
		NkFontConfig merge; // repli par defaut : '?'
		merge.mergeMode = true;
		(void)atlas->AddFontFromMemory(bytes, size, 18.f, &merge);
		merged = Read(*atlas, base);
		delete atlas;
	}

	Report("repli X + une police fusionnee", merged);

	std::printf("\n");
	Check(reference.built && reference.nonZero > 0 && reference.advanceA > 0.f,
		  "la reference se construit, porte de l'encre et fait avancer la lettre A");
	Check(zeroed.built && zeroed.nonZero == 0,
		  "NEGATIF : un multiplicateur nul demande expres donne un atlas sans un octet non nul");
	Check(without.built && without.nonZero > 0, "sans configuration : l'atlas porte de l'encre");
	Check(without.advanceA > 0.f && without.advanceI > 0.f, "sans configuration : les lettres A et i avancent");
	Check(without.fallback == 0x3Fu, "sans configuration : le glyphe de repli est le point d'interrogation");
	Check(Identical(without, reference),
		  "sans configuration = configuration par defaut, a l'octet pres (somme, compte, taille, avances, repli)");
	Check(Identical(reused, reference),
		  "un emplacement reutilise apres Clear() ne garde rien de la police d'avant (identique a la reference)");
	Check(reference.fallback == 0x3Fu, "la reference a pour glyphe de repli le point d'interrogation");
	Check(chosen.fallback == 'X', "un repli choisi (X) est honore");
	Check(merged.fallback == 'X', "une police fusionnee ne remplace pas le repli de sa base");

	NkTestsAtlasSdf(&Check, bytes, size); // (14/10) l'atlas SDF
	NkTestsCompositeGlyphs(&Check);		  // (05/11) les courbes d'un glyphe compose
	NkTestsUtf8Decoding(&Check); // (07/11) le decodage UTF-8 ne lit jamais apres le zero (le clignotement de NKCode)
	NkTestsFileReading(&Check, bytes, size); // (27/11) AddFontFromFile par NkFile (les polices de l'APK)
	NkFontEmbedded::FreeDecompressedData(bytes);

	std::printf("\n===== NKFont_Tests : %d / %d — %s =====\n", gVerts, gVerts + gFailures,
				gFailures == 0 ? "VERT" : "ROUGE");
	return gFailures == 0 ? 0 : 1;
}
