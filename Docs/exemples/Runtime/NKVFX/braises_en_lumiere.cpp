// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKVFX) : deux braises d'une même cellule deviennent UNE lumière ponctuelle.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à braises_en_lumiere.attendu.
// Les valeurs sont celles des critères L2 et L3 du banc NKVFX/tests/test_lumieres_emises.cpp.

#include "NKVFX/NkVfxLumieresEmises.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:regrouper]
	// Deux braises : position (y vers le haut) et énergie par canal.
	vfx::NkVfxEmission3D braises[2];
	braises[0].x = 0.1f; braises[0].y = 1.f; braises[0].z = 0.7f;
	braises[0].r = 1.f; braises[0].g = 0.5f; braises[0].b = 0.25f;
	braises[1].x = 0.5f; braises[1].y = 3.f; braises[1].z = 0.7f;
	braises[1].r = 3.f; braises[1].g = 1.5f; braises[1].b = 0.75f;

	// Des cellules de 1 sur le plan (x, z) : les deux braises tombent dans la même, donc une seule lumière.
	vfx::NkVfxLumiere3D lumieres[4];
	vfx::NkVfxBilanLumieres3D bilan;
	const uint32 n = vfx::NkVfxLumieresDesBraises(braises, 2u, 1.f, lumieres, 4u, &bilan);

	const vfx::NkVfxLumiere3D &l = lumieres[0];
	NkPrintln("lumieres : {}, braises du groupe : {}", n, l.nb);
	// Le barycentre de l'énergie sur le plan, et la hauteur moyenne pondérée par l'énergie (en dixièmes).
	NkPrintln("x : {} dixiemes, z : {} dixiemes", static_cast<int32>(l.x * 10.f + 0.5f),
			  static_cast<int32>(l.z * 10.f + 0.5f));
	NkPrintln("hauteur : {} dixiemes (et non 20, la moyenne simple)", static_cast<int32>(l.y * 10.f + 0.5f));
	// L'énergie est la somme de celles des braises.
	NkPrintln("energie rouge : {}", static_cast<int32>(l.r + 0.5f));
	NkPrintln("refusees : {}", bilan.refusees);
	// [/extrait]
	return 0;
}
