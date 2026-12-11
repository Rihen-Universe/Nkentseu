// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKCore/bancs/banc_aligne.cpp
// Le banc de NkAllocateAligned / NkFreeAligned : chaque bloc aligné alloué doit
// être RENDU à l'allocateur de la libc quand on le libère.
//
// Pourquoi (11/12/2026, plateformes-3 puis plateformes-4) : sur le Web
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
// LICENCE : Proprietary - All Rights Reserved (see LICENSE)
#include "NKCore/NkPlatform.h"
#include "NKCore/Text/NkSortie.h"
#include <malloc.h>

namespace {

	// Octets vivants de l'allocateur de la libc (blocs alloués et non rendus).
	nkentseu::nk_size OctetsVivants() {
		struct mallinfo info = mallinfo();
		return static_cast<nkentseu::nk_size>(info.uordblks);
	}

	// Lit n depuis la ligne de commande (chiffres décimaux seulement).
	int LireEntier(const char *texte, int defaut) {
		if (texte == nullptr || texte[0] == '\0') {
			return defaut;
		}
		int valeur = 0;
		for (const char *c = texte; *c != '\0'; ++c) {
			if (*c < '0' || *c > '9') {
				return defaut;
			}
			valeur = valeur * 10 + (*c - '0');
		}
		return valeur > 0 ? valeur : defaut;
	}

} // namespace

int main(int argc, char **argv) {
	using namespace nkentseu;
	const int n = LireEntier(argc > 1 ? argv[1] : nullptr, 2000);
	const nk_size taille = 64 * 1024;
	const nk_size alignements[] = {16, 64, 256, 4096};
	const nk_size depart = OctetsVivants();
	bool vert = true;
	NkPrintfSortie("[banc_aligne] %d blocs de %u octets par alignement ; octets vivants au depart %u\n", n,
				   static_cast<unsigned>(taille), static_cast<unsigned>(depart));
	for (nk_size alignement : alignements) {
		int allocations = 0;
		int liberations = 0;
		int desalignes = 0;
		for (int i = 0; i < n; ++i) {
			const nk_size avant = OctetsVivants();
			nk_ptr bloc = memory::NkAllocateAligned(taille, alignement);
			if (bloc == nullptr) {
				continue;
			}
			if (!memory::NkIsPointerAligned(bloc, alignement)) {
				++desalignes;
			}
			// On écrit aux deux bouts : le bloc doit être entièrement utilisable.
			nk_uint8 *octets = static_cast<nk_uint8 *>(bloc);
			octets[0] = 1;
			octets[taille - 1] = 2;
			if (OctetsVivants() > avant) {
				++allocations;
			}
			memory::NkFreeAligned(bloc);
			if (OctetsVivants() == avant) {
				++liberations;
			}
		}
		const bool ok = allocations == n && liberations == n && desalignes == 0;
		vert = vert && ok;
		NkPrintfSortie("[banc_aligne] alignement %u : %d allocations, %d liberations, %d desalignes : %s\n",
					   static_cast<unsigned>(alignement), allocations, liberations, desalignes, ok ? "OK" : "ECHEC");
	}
	const nk_size fin = OctetsVivants();
	NkPrintfSortie("[banc_aligne] octets vivants a la fin %u (depart %u, ecart %d)\n", static_cast<unsigned>(fin),
				   static_cast<unsigned>(depart), static_cast<int>(fin) - static_cast<int>(depart));
	NkPrintfSortie("BANC ALIGNE %s\n", vert ? "VERT" : "ROUGE");
	NkFflushTout();
	return vert ? 0 : 1;
}
