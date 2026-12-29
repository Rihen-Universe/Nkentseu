// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// banc_aligne.cpp
// =============================================================================
// Description :
//   Le banc de NkAllocateAligned / NkFreeAligned : chaque bloc aligné alloué doit
//   être RENDU à l'allocateur de la libc quand on le libère.
//
// Pourquoi (11/12/2026) : sur le Web
// (Emscripten), NkAllocateAligned prenait le repli (malloc décalé, pointeur
// d'origine rangé juste avant le bloc) mais NkFreeAligned prenait la branche
// « POSIX » (Emscripten définit __unix__) : free() recevait le pointeur DÉCALÉ,
// que dlmalloc ignore. Tout ce que NkMallocAllocator allouait fuyait : la
// partie NKORA montait de 400 Mo à 2 Go puis « Cannot enlarge memory ».
//
// Ce que le banc compte, pour chaque alignement (16, 64, 256, 4096) et N blocs :
//   - allocations : le bloc est rendu non nul, aligné, et les octets vivants de
//     la libc (mallinfo().uordblks) ont MONTÉ ;
//   - libérations : après NkFreeAligned, les octets vivants sont REVENUS à leur
//     valeur d'avant l'allocation.
// Verdict VERT seulement si libérations == allocations == N pour chaque
// alignement, sans bloc désaligné. Sur l'ancienne chaîne : 0 libération, ROUGE.
//
//   banc_aligne [n]          (n : blocs par alignement, 2000 par défaut)
//
// Ce banc emploie mallinfo() de la libc, et c'est voulu : l'allocateur de la
// libc est l'objet de la mesure. Il vise la libc d'Emscripten (dlmalloc) ; il
// se construit et se lance par banc_aligne.sh (em++ puis node).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include "NKCore/NkPlatform.h"
#include "NKCore/Text/NkOutput.h"
#include <malloc.h>

namespace {

	// Octets vivants de l'allocateur de la libc (blocs alloués et non rendus).
	nkentseu::nk_size LiveBytes() {
		struct mallinfo info = mallinfo();
		return static_cast<nkentseu::nk_size>(info.uordblks);
	}

	// Lit n depuis la ligne de commande (chiffres décimaux seulement).
	int ReadInt(const char *text, int fallback) {
		if (text == nullptr || text[0] == '\0') {
			return fallback;
		}
		int value = 0;
		for (const char *c = text; *c != '\0'; ++c) {
			if (*c < '0' || *c > '9') {
				return fallback;
			}
			value = value * 10 + (*c - '0');
		}
		return value > 0 ? value : fallback;
	}

} // namespace

int main(int argc, char **argv) {
	using namespace nkentseu;
	const int n = ReadInt(argc > 1 ? argv[1] : nullptr, 2000);
	const nk_size size = 64 * 1024;
	const nk_size alignments[] = {16, 64, 256, 4096};
	const nk_size depart = LiveBytes();
	bool green = true;
	NkPrintfOutput("[banc_aligne] %d blocs de %u octets par alignement ; octets vivants au depart %u\n", n,
				   static_cast<unsigned>(size), static_cast<unsigned>(depart));
	for (nk_size alignement : alignments) {
		int allocations = 0;
		int liberations = 0;
		int desalignes = 0;
		for (int i = 0; i < n; ++i) {
			const nk_size before = LiveBytes();
			nk_ptr block = memory::NkAllocateAligned(size, alignement);
			if (block == nullptr) {
				continue;
			}
			if (!memory::NkIsPointerAligned(block, alignement)) {
				++desalignes;
			}
			// On écrit aux deux bouts : le bloc doit être entièrement utilisable.
			nk_uint8 *bytes = static_cast<nk_uint8 *>(block);
			bytes[0] = 1;
			bytes[size - 1] = 2;
			if (LiveBytes() > before) {
				++allocations;
			}
			memory::NkFreeAligned(block);
			if (LiveBytes() == before) {
				++liberations;
			}
		}
		const bool ok = allocations == n && liberations == n && desalignes == 0;
		green = green && ok;
		NkPrintfOutput("[banc_aligne] alignement %u : %d allocations, %d liberations, %d desalignes : %s\n",
					   static_cast<unsigned>(alignement), allocations, liberations, desalignes, ok ? "OK" : "ECHEC");
	}
	const nk_size end = LiveBytes();
	NkPrintfOutput("[banc_aligne] octets vivants a la fin %u (depart %u, ecart %d)\n", static_cast<unsigned>(end),
				   static_cast<unsigned>(depart), static_cast<int>(end) - static_cast<int>(depart));
	NkPrintfOutput("BANC ALIGNE %s\n", green ? "VERT" : "ROUGE");
	NkFflushAll();
	return green ? 0 : 1;
}
