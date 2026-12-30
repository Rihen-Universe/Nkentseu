/**
 * @file types_et_limites.cpp
 * @brief Exemple de la documentation (NKCore) : les types de taille fixe, leurs limites et les suffixes de littéraux.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à types_et_limites.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCore/NkTypes.h"
#include "NKCore/NkLimits.h"
#include "NKCore/NkTypeUtils.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;

	// [extrait:tailles]
	// Un type nk_* a la même taille sur tous les systèmes.
	NkPrintln("nk_int8 : {} octet, nk_int32 : {} octets, nk_int64 : {} octets",
	          sizeof(nk_int8), sizeof(nk_int32), sizeof(nk_int64));
	NkPrintln("nk_float32 : {} octets, nk_float64 : {} octets", sizeof(nk_float32), sizeof(nk_float64));
	// nk_size a la taille d'un pointeur : 8 octets sur une machine 64 bits.
	NkPrintln("nk_size est aussi large qu'un pointeur : {}", sizeof(nk_size) == sizeof(void *) ? "oui" : "non");
	// [/extrait]

	// [extrait:limites]
	// NkNumericLimits donne les bornes d'un type, sans rien inclure d'autre.
	NkPrintln("nk_int32 va de {} à {}", NkNumericLimits<nk_int32>::min(), NkNumericLimits<nk_int32>::max());
	NkPrintln("nk_uint8 va de {} à {}", NkNumericLimits<nk_uint8>::min(), NkNumericLimits<nk_uint8>::max());
	NkPrintln("nk_int32 a un signe : {}", NkNumericLimits<nk_int32>::is_signed ? "oui" : "non");
	// [/extrait]

	// [extrait:suffixes]
	// Un suffixe donne à un nombre écrit en dur le type voulu, sans conversion à écrire.
	const nk_uint8 octet = 200_u8;
	const nk_int64 grand = 5000000000_i64;
	const nk_float32 reel = 1.5_f32;
	NkPrintln("octet = {}, grand = {}, reel = {}", octet, grand, reel);
	// [/extrait]

	return 0;
}
