/**
 * @file suivi_memoire.cpp
 * @brief Exemple de la documentation (NKMemory) : compter la mémoire utilisée avec NkMemorySystem et les macros NK_MEM_*.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à suivi_memoire.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMemory/NKMemory.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

struct Monstre {
	nk_int32 vie;
	explicit Monstre(nk_int32 v) : vie(v) {
	}
};

int main() {
	NK_MEMORY_SYSTEM.Initialize();

	// [extrait:compter]
	const NkMemoryStats avant = NK_MEMORY_SYSTEM.GetStats();

	Monstre *m = NK_MEM_NEW(Monstre, 50); // comme new, mais l'allocation est comptée
	void *tampon = NK_MEM_ALLOC(256);     // comme malloc, mais comptée aussi
	NkPrintln("vie du monstre : {}", m->vie);

	const NkMemoryStats pendant = NK_MEMORY_SYSTEM.GetStats();
	NkPrintln("allocations vivantes en plus : {}", pendant.liveAllocations - avant.liveAllocations);
	NkPrintln("au moins 256 octets en plus : {}", (pendant.liveBytes - avant.liveBytes) >= 256 ? "oui" : "non");
	// [/extrait]

	// [extrait:rendre]
	NK_MEM_FREE(tampon);
	NK_MEM_DELETE(m);
	const NkMemoryStats apres = NK_MEMORY_SYSTEM.GetStats();
	NkPrintln("allocations vivantes après avoir tout rendu : {}", apres.liveAllocations - avant.liveAllocations);
	NkPrintln("le pic est au moins celui de la période : {}", apres.peakBytes >= pendant.liveBytes ? "oui" : "non");
	// [/extrait]

	return 0;
}
