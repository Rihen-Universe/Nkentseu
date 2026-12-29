// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// TestFileReading.cpp
// =============================================================================
// Description :
//   AddFontFromFile LIT LE FICHIER ENTIER, EN BINAIRE, PAR NkFile.
//
// =============================================================================
//  POURQUOI CE FICHIER EXISTE (27/11/2026)
// =============================================================================
//  Sur Android, les polices de NKORA (Lilita One, Nunito) sont rangees dans
//  l'APK (assets/Fonts/). AddFontFromFile les ouvrait par std::ifstream puis
//  fopen, qui ne lisent pas un asset : le jeu se rabattait sur Inter embarquee.
//  AddFontFromFile lit maintenant par NkFile, qui essaie le disque puis
//  l'AAssetManager. Sur le bureau, ce banc prouve que le fichier est lu ENTIER
//  et EN BINAIRE : la police ecrite sur le disque, relue par AddFontFromFile,
//  doit donner un atlas IDENTIQUE, a l'octet pres, a la meme police donnee en
//  memoire. La lecture des assets, elle, se prouve sur l'emulateur (journal de
//  NKORA : « TTF lu: Fonts/... »).
//
//  ⚠️ LE BANC SAIT ROUGIR : la police contient des octets 0x0D 0x0A et 0x1A
//     (temoin dedie). Une ouverture en mode texte (« r » au lieu de « rb »)
//     traduirait les CRLF et s'arreterait au 0x1A sous Windows : la lecture
//     rendrait moins d'octets, et l'egalite tomberait.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKFont/NkFont.h"
#include "NKFileSystem/NkFile.h"
#include "NKCore/Text/NkSnprintf.h"

using namespace nkentseu;

namespace {

	/// L'empreinte d'un atlas construit : taille, somme et compte des octets non nuls, avance de A.
	struct Fingerprint {
			bool built = false;
			nkft_int32 width = 0, height = 0;
			unsigned long long sum = 0;
			unsigned nonZero = 0;
			float advanceA = 0.f;
	};

	Fingerprint Measure(NkFontAtlas &atlas, NkFont *font) {
		Fingerprint e;
		if (!font || !atlas.Build())
			return e;
		nkft_uint8 *px = nullptr;
		atlas.GetTexDataAsAlpha8(&px, &e.width, &e.height);
		if (!px || e.width <= 0 || e.height <= 0)
			return e;
		e.built = true;
		const long total = static_cast<long>(e.width) * static_cast<long>(e.height);
		for (long i = 0; i < total; ++i) {
			e.sum += px[i];
			if (px[i] != 0)
				++e.nonZero;
		}

		if (const NkFontGlyph *g = font->FindGlyphNoFallback('A'))
			e.advanceA = g->advanceX;
		return e;
	}

	bool Equal(const Fingerprint &a, const Fingerprint &b) {
		return a.built && b.built && a.width == b.width && a.height == b.height && a.sum == b.sum &&
			   a.nonZero == b.nonZero && a.advanceA == b.advanceA;
	}

} // namespace

/// (27/11/2026) Les temoins de la lecture d'une police depuis un fichier (AddFontFromFile par NkFile).
void NkTestsFileReading(void (*check)(bool, const char *), const nkft_uint8 *bytes, nkft_uint32 size) {
	// Le banc se lance depuis la racine de Nkentseu (comme toutes les applications) : Build/Tests/ existe.
	const char *path = "Build/Tests/NKFont_Tests_lecture_fichier.ttf";
	const char *missing = "Build/Tests/NKFont_Tests_ce_fichier_n_existe_pas.ttf";

	// La condition qui rend le banc capable de rougir : des CRLF et un 0x1A dans la police.
	unsigned crlf = 0, sub = 0;
	for (nkft_uint32 i = 0; i < size; ++i) {
		if (bytes[i] == 0x1Au)
			++sub;
		if (i + 1 < size && bytes[i] == 0x0Du && bytes[i + 1] == 0x0Au)
			++crlf;
	}

	char name[256];
	NkSnprintf(name, sizeof(name),
			   "la police du banc contient %u paires 0x0D 0x0A et %u octets 0x1A (un mode texte la tronquerait)", crlf,
			   sub);
	check(crlf > 0 && sub > 0, name);

	bool written = false;
	{
		NkFile f;
		if (f.Open(path, NkFileMode::NK_WRITE_BINARY) && f.IsOpen()) {
			written = f.Write(bytes, static_cast<usize>(size)) == static_cast<usize>(size);
			f.Close();
		}
	}

	NkSnprintf(name, sizeof(name), "le banc ecrit la police (%u octets) dans %s", static_cast<unsigned>(size), path);
	check(written && NkFile::GetFileSize(path) == static_cast<nk_int64>(size), name);

	Fingerprint memory, file;
	bool read = false;
	{
		NkFontAtlas *atlas = new NkFontAtlas();
		memory = Measure(*atlas, atlas->AddFontFromMemory(bytes, size, 18.f, nullptr));
		delete atlas;
	}

	{
		NkFontAtlas *atlas = new NkFontAtlas();
		NkFont *font = atlas->AddFontFromFile(path, 18.f, nullptr);
		read = font != nullptr;
		file = Measure(*atlas, font);
		delete atlas;
	}

	check(read, "AddFontFromFile lit la police ecrite sur le disque (une police, pas nullptr)");
	NkSnprintf(
		name, sizeof(name),
		"police lue du fichier = la meme donnee en memoire, a l'octet pres (atlas %dx%d, somme %llu, %u non nuls)",
		static_cast<int>(file.width), static_cast<int>(file.height), file.sum, file.nonZero);
	check(Equal(file, memory) && memory.nonZero > 0, name);

	{
		NkFontAtlas *atlas = new NkFontAtlas();
		NkFont *font = atlas->AddFontFromFile(missing, 18.f, nullptr);
		check(font == nullptr && !NkFile::Exists(missing), "NEGATIF : un fichier absent rend nullptr, sans police");
		delete atlas;
	}

	// Le fichier du banc est le sien : il le retire (Build/ n'est pas suivi par git).
	NkFile::Delete(path);
	check(!NkFile::Exists(path), "le banc retire son fichier");
}
