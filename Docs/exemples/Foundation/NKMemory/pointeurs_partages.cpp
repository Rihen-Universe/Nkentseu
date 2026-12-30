/**
 * @file pointeurs_partages.cpp
 * @brief Exemple de la documentation (NKMemory) : NkSharedPtr et NkWeakPtr.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à pointeurs_partages.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMemory/NkSharedPtr.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::memory;

class Texture {
	public:
		explicit Texture(nk_int32 numero) : mNumero(numero) {
			NkPrintln("  Texture {} créée", mNumero);
		}
		~Texture() {
			NkPrintln("  Texture {} détruite", mNumero);
		}
		nk_int32 Numero() const {
			return mNumero;
		}

	private:
		nk_int32 mNumero;
};

int main() {
	// [extrait:partage]
	NkSharedPtr<Texture> a = NkMakeShared<Texture>(1);
	NkPrintln("propriétaires : {}", a.UseCount());
	{
		NkSharedPtr<Texture> b = a; // une copie : deux propriétaires, une seule Texture
		NkPrintln("propriétaires avec b : {}", a.UseCount());
		NkPrintln("même objet : {}", a.Get() == b.Get() ? "oui" : "non");
	}
	NkPrintln("propriétaires après la sortie de b : {}", a.UseCount());
	// [/extrait]

	// [extrait:faible]
	// Un NkWeakPtr observe sans posséder : il n'empêche pas la destruction.
	NkWeakPtr<Texture> observateur = a;
	NkPrintln("expiré avant : {}", observateur.Expired() ? "oui" : "non");
	NkSharedPtr<Texture> verrou = observateur.Lock(); // un NkSharedPtr, vide si l'objet n'existe plus
	NkPrintln("Lock donne la texture {}", verrou->Numero());
	verrou.Reset();
	a.Reset(); // le dernier propriétaire part : la Texture est détruite
	NkPrintln("expiré après : {}", observateur.Expired() ? "oui" : "non");
	NkPrintln("Lock sur un objet détruit est vide : {}", observateur.Lock().IsValid() ? "non" : "oui");
	// [/extrait]

	NkPrintln("fin du programme");
	return 0;
}
