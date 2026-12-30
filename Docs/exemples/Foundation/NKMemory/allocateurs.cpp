/**
 * @file allocateurs.cpp
 * @brief Exemple de la documentation (NKMemory) : les allocateurs, pour choisir comment la mémoire est donnée et reprise.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à allocateurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMemory/NkAllocator.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

struct Particule {
	nk_float32 x;
	nk_float32 y;
	nk_int32 vie;
};

int main() {
	// [extrait:defaut]
	// L'allocateur par défaut sert à créer et détruire des objets : New construit, Delete détruit.
	NkAllocator &defaut = NkGetDefaultAllocator();
	Particule *p = defaut.New<Particule>();
	p->x = 1.5f;
	p->vie = 10;
	NkPrintln("particule : x {:.1f}, vie {}", p->x, p->vie);
	defaut.Delete(p);
	// [/extrait]

	// [extrait:lineaire]
	// Un allocateur linéaire donne de la mémoire à la suite. Il ne reprend rien morceau par morceau :
	// Reset rend tout d'un coup. C'est idéal pour les données d'une seule image.
	NkLinearAllocator image(1024);
	NkPrintln("capacité : {} octets, utilisé : {}", image.Capacity(), image.Used());
	void *a = image.Allocate(100);
	void *b = image.Allocate(100);
	NkPrintln("deux blocs différents : {}", (a != nullptr && b != nullptr && a != b) ? "oui" : "non");
	// Used compte aussi le remplissage ajouté pour l'alignement : au moins 200 octets, parfois un peu plus.
	NkPrintln("utilisé après deux blocs de 100 octets, au moins 200 : {}", image.Used() >= 200 ? "oui" : "non");
	image.Reset();
	NkPrintln("utilisé après Reset : {}", image.Used());
	// [/extrait]

	// [extrait:plein]
	// Quand la place manque, Allocate rend nullptr : teste toujours le résultat.
	void *trop = image.Allocate(5000);
	NkPrintln("bloc de 5000 octets dans 1024 : {}", trop == nullptr ? "refusé (nullptr)" : "accordé");
	// [/extrait]

	// [extrait:marqueur]
	// Une arène permet de poser un marqueur, puis de revenir à ce marqueur.
	NkArenaAllocator arene(1024);
	void *base = arene.Allocate(64);
	const NkArenaAllocator::Marker marqueur = arene.CreateMarker();
	void *temporaire = arene.Allocate(256);
	NkPrintln("deux blocs accordés : {}", (base != nullptr && temporaire != nullptr) ? "oui" : "non");
	arene.FreeToMarker(marqueur); // le bloc temporaire est repris, la base reste
	NkPrintln("après FreeToMarker, le marqueur est retrouvé : {}", arene.CreateMarker() == marqueur ? "oui" : "non");
	// [/extrait]

	// [extrait:pool]
	// Un pool donne des blocs de taille fixe. Ici : 4 blocs de la taille d'une particule.
	NkPoolAllocator pool(sizeof(Particule), 4);
	void *blocs[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
	nk_int32 accordes = 0;
	for (nk_int32 i = 0; i < 5; ++i) {
		blocs[i] = pool.Allocate(sizeof(Particule));
		if (blocs[i] != nullptr) {
			++accordes;
		}
	}
	NkPrintln("blocs accordés sur 5 demandés : {}", accordes);
	pool.Deallocate(blocs[0]); // un bloc rendu peut servir de nouveau
	void *recycle = pool.Allocate(sizeof(Particule));
	NkPrintln("un bloc rendu est réutilisé : {}", recycle != nullptr ? "oui" : "non");
	// [/extrait]

	return 0;
}
