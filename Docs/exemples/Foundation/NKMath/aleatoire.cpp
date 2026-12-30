/**
 * @file aleatoire.cpp
 * @brief Exemple de la documentation (NKMath) : les nombres au hasard, NkRandom (hasard libre) et NkLcg32 (hasard rejouable).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à aleatoire.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:hasard]
	// NkRand donne des nombres différents à chaque lancement du programme.
	// L'exemple ne montre donc que ce qui est vrai à chaque fois : la valeur reste dans ses bornes.
	bool toutBon = true;
	for (int essai = 0; essai < 1000; ++essai) {
		const nk_int32 de = NkRand.NextInt32(1, 7);          // de 1 à 6 : la borne haute est exclue
		const nk_float32 reel = NkRand.NextFloat32(-1.0f, 1.0f); // dans [-1, 1[
		if (de < 1 || de > 6 || reel < -1.0f || reel >= 1.0f) {
			toutBon = false;
		}
	}
	NkPrintln("1000 tirages dans leurs bornes : {}", toutBon ? "oui" : "non");
	// [/extrait]

	// [extrait:rejouable]
	// NkLcg32 part d'une graine : la même graine redonne toujours la même suite, sur toutes les machines.
	NkLcg32 premier(42u);
	NkLcg32 second(42u);
	NkPrintln("même graine, premier nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());
	NkPrintln("même graine, deuxième nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());

	NkLcg32 autre(43u);
	NkPrintln("graine 43, premier nombre : {}", autre.NextUInt32());
	// [/extrait]

	// [extrait:reprendre]
	// Seed ramène le générateur au début ; State garde sa position pour reprendre plus tard.
	NkLcg32 monde(7u);
	const nk_uint32 a = monde.NextUInt32();
	monde.Seed(7u);
	const nk_uint32 b = monde.NextUInt32();
	NkPrintln("après Seed(7), on retrouve le même premier nombre : {}", a == b ? "oui" : "non");
	const nk_float32 reel = monde.NextFloat32(); // dans [0, 1[
	NkPrintln("un réel dans [0, 1[ : {}", (reel >= 0.0f && reel < 1.0f) ? "oui" : "non");
	NkPrintln("un entier dans [0, 6[ : {}", monde.NextUInt32(6u) < 6u ? "oui" : "non");
	// [/extrait]

	return 0;
}
