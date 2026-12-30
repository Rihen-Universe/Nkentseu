/**
 * @file NkUIBenches.cpp
 * @brief main() des bancs de NKUI : lance les bancs inscrits (tous, ou celui nommé en argument).
 * @details Code de sortie : 0 si tous les bancs lancés passent, 1 sinon, 2 si le nom donné n'existe pas.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkUIBench.h"

#include <cstring>

namespace nkuibench {

	NkUIBenchCase *&First() noexcept {
		static NkUIBenchCase *sFirst = nullptr;
		return sFirst;
	}

	NkUIBenchCase::NkUIBenchCase(const char *n, int (*f)()) noexcept : name(n), function(f), next(First()) {
		First() = this;
	}

} // namespace nkuibench

int main(int argc, char **argv) {
	const char *filter = (argc > 1) ? argv[1] : nullptr;
	int runCount = 0;
	int rates = 0;
	for (nkuibench::NkUIBenchCase *c = nkuibench::First(); c; c = c->next) {
		if (filter && ::strcmp(filter, c->name) != 0)
			continue;
		::printf("[banc] %s\n", c->name);
		const int failures = c->function();
		::printf("[banc] %s : %s (%d faute(s))\n", c->name, failures == 0 ? "VERT" : "ROUGE", failures);
		++runCount;
		if (failures != 0)
			++rates;
	}
	if (filter && runCount == 0) {
		::printf("[banc] aucun banc nommé %s\n", filter);
		return 2;
	}
	::printf("[bancs] %d lancé(s), %d rouge(s)\n", runCount, rates);
	return rates == 0 ? 0 : 1;
}
