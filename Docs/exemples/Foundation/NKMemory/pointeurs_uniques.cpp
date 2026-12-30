/**
 * @file pointeurs_uniques.cpp
 * @brief Exemple de la documentation (NKMemory) : NkUniquePtr, un propriétaire unique qui libère tout seul.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pointeurs_uniques.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMemory/NkUniquePtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

// [extrait:classe]
// Une classe qui dit quand elle est créée et quand elle est détruite.
class Ressource {
	public:
		explicit Ressource(nk_int32 numero) : mNumero(numero) {
			NkPrintln("  Ressource {} créée", mNumero);
		}
		~Ressource() {
			NkPrintln("  Ressource {} détruite", mNumero);
		}
		nk_int32 Numero() const {
			return mNumero;
		}

	private:
		nk_int32 mNumero;
};
// [/extrait]

int main() {
	// [extrait:portee]
	NkPrintln("entrée dans le bloc");
	{
		NkUniquePtr<Ressource> r = NkMakeUnique<Ressource>(1);
		NkPrintln("  numéro lu par ->  : {}", r->Numero());
		NkPrintln("  valide : {}", r.IsValid() ? "oui" : "non");
	} // r est détruit ici : la Ressource est libérée sans que tu écrives delete
	NkPrintln("sortie du bloc");
	// [/extrait]

	// [extrait:deplacer]
	// Un NkUniquePtr ne se copie pas : il se déplace. Le nouveau propriétaire prend la ressource.
	NkUniquePtr<Ressource> premier = NkMakeUnique<Ressource>(2);
	NkUniquePtr<Ressource> second = static_cast<NkUniquePtr<Ressource> &&>(premier);
	NkPrintln("premier est vide après le déplacement : {}", premier.IsValid() ? "non" : "oui");
	NkPrintln("second possède la ressource {}", second->Numero());
	// [/extrait]

	// [extrait:reset]
	// Reset remplace la ressource : l'ancienne est détruite tout de suite.
	second.Reset(new Ressource(3));
	NkPrintln("après Reset, second possède la ressource {}", second->Numero());
	// Release rend le pointeur brut et abandonne la propriété : c'est à toi de le détruire.
	Ressource *brut = second.Release();
	NkPrintln("après Release, second est vide : {}", second.IsValid() ? "non" : "oui");
	delete brut;
	// [/extrait]

	// [extrait:tableau]
	NkUniquePtr<nk_int32[]> nombres = NkMakeUniqueArray<nk_int32>(4);
	for (nk_size i = 0; i < 4; ++i) {
		nombres[i] = static_cast<nk_int32>(i * 10);
	}
	NkPrintln("nombres[3] : {}", nombres[3]);
	// [/extrait]

	NkPrintln("fin du programme");
	return 0;
}
