// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// @File    NkUIBancs.cpp
// @Brief   main() des bancs de NKUI : lance les bancs inscrits (tous, ou celui nommé en argument).
// @License Proprietary - All Rights Reserved (see LICENSE)
// =============================================================================
//  Code de sortie : 0 si tous les bancs lancés passent, 1 sinon, 2 si le nom donné n'existe pas.
// =============================================================================

#include "NkUIBanc.h"

#include <cstring>

namespace nkuibanc {

	NkUIBancCas *&Premier() noexcept {
		static NkUIBancCas *sPremier = nullptr;
		return sPremier;
	}

	NkUIBancCas::NkUIBancCas(const char *n, int (*f)()) noexcept : nom(n), fonction(f), suivant(Premier()) {
		Premier() = this;
	}

} // namespace nkuibanc

int main(int argc, char **argv) {
	const char *filtre = (argc > 1) ? argv[1] : nullptr;
	int lances = 0;
	int rates = 0;
	for (nkuibanc::NkUIBancCas *c = nkuibanc::Premier(); c; c = c->suivant) {
		if (filtre && ::strcmp(filtre, c->nom) != 0)
			continue;
		::printf("[banc] %s\n", c->nom);
		const int fautes = c->fonction();
		::printf("[banc] %s : %s (%d faute(s))\n", c->nom, fautes == 0 ? "VERT" : "ROUGE", fautes);
		++lances;
		if (fautes != 0)
			++rates;
	}
	if (filtre && lances == 0) {
		::printf("[banc] aucun banc nommé %s\n", filtre);
		return 2;
	}
	::printf("[bancs] %d lancé(s), %d rouge(s)\n", lances, rates);
	return rates == 0 ? 0 : 1;
}
