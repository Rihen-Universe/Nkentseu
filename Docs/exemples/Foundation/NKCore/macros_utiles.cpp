/**
 * @file macros_utiles.cpp
 * @brief Exemple de la documentation (NKCore) : les petites macros de NkMacros.h et NkTypeUtils.h, et leur piège.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à macros_utiles.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkMacros.h"
#include "NKCore/NkTypeUtils.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:minmax]
	NkPrintln("NK_MIN(3, 8) = {}", NK_MIN(3, 8));
	NkPrintln("NK_MAX(3, 8) = {}", NK_MAX(3, 8));
	NkPrintln("NK_CLAMP(15, 0, 10) = {}", NK_CLAMP(15, 0, 10));
	NkPrintln("NK_CLAMP(-4, 0, 10) = {}", NK_CLAMP(-4, 0, 10));
	NkPrintln("NK_ABS(-7) = {}", NK_ABS(-7));
	// [/extrait]

	// [extrait:piege]
	// Une macro recopie ses arguments : un argument qui a un effet (comme ++) est évalué DEUX fois.
	nk_int32 i = 5;
	const nk_int32 r = NK_MAX(i++, 0);
	NkPrintln("NK_MAX(i++, 0) rend {} et i vaut {}", r, i);
	// [/extrait]

	// [extrait:tableaux]
	const nk_int32 notes[] = {12, 15, 9, 18};
	NkPrintln("le tableau a {} éléments", NK_ARRAY_SIZE(notes));
	NkPrintln("NK_ALIGN_UP(13, 8) = {}", NK_ALIGN_UP(13, 8));
	NkPrintln("NK_ALIGN_UP(16, 8) = {}", NK_ALIGN_UP(16, 8));
	NkPrintln("NK_BIT(5) = {}", NK_BIT(5));
	// [/extrait]

	// [extrait:echange]
	nk_int32 a = 1;
	nk_int32 b = 2;
	NK_SWAP(a, b, nk_int32);
	NkPrintln("après NK_SWAP : a = {}, b = {}", a, b);
	// [/extrait]

	return 0;
}
