/**
 * @file verrou_actif.cpp
 * @brief Exemple de la documentation (NKThreading) : NkSpinLock et NkScopedSpinLock, d'après les fragments de NkSpinLock.h
 *        (a_compiler/NkSpinLock.md) rendus compilables : compteur partagé, TryLock avec repli, transfert d'un garde,
 *        Unlock manuel, pile protégée, comparaison avec NkMutex, alignement sur une ligne de cache, bonnes pratiques,
 *        verrou qui mesure ses attentes, vérifications fonctionnelles.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à verrou_actif.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkSpinLock.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

// Pas de « using namespace nkentseu; » : NKCore/NkAtomic.h définit AUSSI un nkentseu::NkSpinLock, et le nom serait
// ambigu avec nkentseu::memory::NkSpinLock. On importe seulement ce dont l'exemple a besoin.
using namespace nkentseu::memory;
namespace traits = nkentseu::traits;
namespace threading = nkentseu::threading;
using nkentseu::NkAtomic;
using nkentseu::NkPrintln;
using nkentseu::NkVector;
using nkentseu::nk_int32;
using nkentseu::nk_int64;
using nkentseu::nk_size;
using nkentseu::nk_uint32;
using nkentseu::nk_uint64;
using threading::NkMutex;
using threading::NkThread;

// [extrait:compteur]
// Un compteur partagé : le verrou actif convient à une section de quelques instructions.
NkSpinLock gVerrouCompteur;
nk_uint64 gCompteurPartage = 0;

void IncrementerCompteur() {
	NkScopedSpinLock garde(gVerrouCompteur); // Acquisition RAII
	++gCompteurPartage;                      // Section critique ultra-courte
}                                            // Déverrouillage à la sortie de portée

nk_uint64 LireCompteur() {
	NkScopedSpinLock garde(gVerrouCompteur);
	return gCompteurPartage; // Lecture protégée
}
// [/extrait]

// [extrait:essai]
// TryLock : un repli sans blocage quand le verrou est pris.
NkSpinLock gVerrouRapide;
bool gDonneePrete = true;
nk_int32 gTraitees = 0;
nk_int32 gRemisesAPlusTard = 0;

bool EssayerTraitementRapide() {
	if (!gVerrouRapide.TryLock()) {
		++gRemisesAPlusTard; // repli : traitement différé (compteur sans protection : fil unique ici)
		return false;
	}
	if (gDonneePrete) {
		++gTraitees; // section critique protégée
	}
	gVerrouRapide.Unlock(); // libération explicite
	return true;
}
// [/extrait]

// [extrait:transfert]
// Transfert d'un garde par déplacement : le garde d'origine devient invalide, le lock est rendu par le nouveau.
// La fonction qui reçoit le garde doit être déclarée AVANT son appel (le fragment l'appelait avant sa déclaration).
nk_int32 gTraitementsEtendus = 0;
bool gBesoinEtendu = true;

void PoursuivreTraitement(NkScopedSpinLock &&garde) {
	NkScopedSpinLock propriete(traits::NkMove(garde)); // détient maintenant le lock transféré
	++gTraitementsEtendus;
}                                                      // destruction : Unlock()

void SectionCritiqueEtendue(NkSpinLock &verrou) {
	NkScopedSpinLock garde(verrou); // acquisition initiale
	if (gBesoinEtendu) {
		PoursuivreTraitement(traits::NkMove(garde)); // « garde » devient invalide
		return;
	}
	// traitement standard...
}
// [/extrait]

// [extrait:unlock_manuel]
// Unlock manuel : libérer plus tôt quand la suite n'a pas besoin du verrou.
nk_int32 gEtatPartage = 0;
nk_int32 gTravailLibre = 0;

void SectionCritiqueConditionnelle(NkSpinLock &verrou, bool condition) {
	NkScopedSpinLock garde(verrou);
	++gEtatPartage; // section critique conditionnelle courte
	if (condition) {
		garde.Unlock(); // libération anticipée
		++gTravailLibre; // hors section critique (compteur d'un seul fil ici)
	}
	// si !condition : déverrouillage automatique par le destructeur
}
// [/extrait]

// [extrait:pile]
// Une pile dont la tête est protégée par un NkSpinLock. Le fragment l'appelait « lock-free » alors qu'elle prend un
// verrou : elle ne l'est pas. std::atomic<T *> n'étant pas disponible, la tête est un simple pointeur sous le verrou.
template <typename T> class PileProtegee {
	public:
		void Pousser(T *noeud) {
			mVerrou.Lock();
			noeud->suivant = mTete;
			mTete = noeud;
			mVerrou.Unlock();
		}
		T *Depiler() {
			mVerrou.Lock();
			T *ancienneTete = mTete;
			if (ancienneTete) {
				mTete = ancienneTete->suivant;
			}
			mVerrou.Unlock();
			return ancienneTete;
		}

	private:
		T *mTete = nullptr;
		NkSpinLock mVerrou; // protège uniquement la mise à jour de mTete
};

struct Noeud {
	nk_int32 valeur = 0;
	Noeud *suivant = nullptr;
};
// [/extrait]

// [extrait:comparaison]
// Cas idéal pour un verrou actif (section très courte), et cas inadapté (section longue, à confier à un NkMutex).
void IncrementRapide(NkSpinLock &verrou, nk_uint64 &compteur) {
	NkScopedSpinLock garde(verrou);
	++compteur; // opération ultra-rapide
}

nk_int64 CalculCouteux(NkVector<nk_int32> &tampon) {
	nk_int64 somme = 0;
	for (nk_size i = 0; i < tampon.Size(); ++i) {
		somme += tampon[i];
	}
	return somme;
}

nk_int64 OperationLongueSousMutex(NkMutex &mutex, NkVector<nk_int32> &tampon) {
	threading::NkScopedLock garde(mutex); // bloque sans gaspiller le processeur
	return CalculCouteux(tampon);
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : section ultra-courte, TryLock sans blocage. Mauvais : un Unlock() sans Lock().
void BonUsageActif(NkSpinLock &verrou, nk_int32 &compteur) {
	NkScopedSpinLock garde(verrou);
	++compteur;
}

bool EssaiSansBlocage(NkSpinLock &verrou) {
	if (!verrou.TryLock()) {
		return false; // échec immédiat : pas de blocage
	}
	verrou.Unlock();
	return true;
}
// [/extrait]

// [extrait:profil]
// Un verrou actif qui compte ses attentes : le fragment mesurait la durée avec un NkTimer et écrivait un journal.
// Ici, la contention est détectée par un TryLock raté avant le Lock bloquant.
class VerrouProfile {
	public:
		void Lock() {
			if (mVerrou.TryLock()) {
				return;
			}
			mAttentes.FetchAdd(1); // contention détectée
			mVerrou.Lock();
		}
		void Unlock() {
			mVerrou.Unlock();
		}
		bool TryLock() {
			return mVerrou.TryLock();
		}
		nk_uint32 Attentes() const {
			return mAttentes.Load();
		}

	private:
		NkSpinLock mVerrou;
		NkAtomic<nk_uint32> mAttentes{0};
};
// [/extrait]

int main() {
	// [extrait:compteur_usage]
	NkThread incrementeurs[8];
	for (nk_int32 t = 0; t < 8; ++t) {
		incrementeurs[t].Start([](void *) {
			for (nk_int32 i = 0; i < 10000; ++i) {
				IncrementerCompteur();
			}
		});
	}
	for (nk_int32 t = 0; t < 8; ++t) {
		incrementeurs[t].Join();
	}
	NkPrintln("compteur après 8 fils de 10000 incréments : {}", LireCompteur());
	// [/extrait]

	// [extrait:essai_usage]
	const bool libre = EssayerTraitementRapide();
	gVerrouRapide.Lock(); // pris par ce fil : l'essai suivant se replie
	const bool pris = EssayerTraitementRapide();
	gVerrouRapide.Unlock();
	NkPrintln("verrou libre : {}, verrou pris : {}, traitées {}, remises à plus tard {}", libre ? "traité" : "repli", pris ? "traité" : "repli", gTraitees, gRemisesAPlusTard);
	// [/extrait]

	// [extrait:transfert_usage]
	NkSpinLock verrouTransfert;
	SectionCritiqueEtendue(verrouTransfert);
	NkPrintln("traitements étendus : {}, verrou rendu : {}", gTraitementsEtendus, verrouTransfert.IsLocked() ? "non" : "oui");
	// [/extrait]

	// [extrait:unlock_manuel_usage]
	NkSpinLock verrouManuel;
	SectionCritiqueConditionnelle(verrouManuel, true);
	SectionCritiqueConditionnelle(verrouManuel, false);
	NkPrintln("état partagé {}, travail hors section {}, verrou rendu : {}", gEtatPartage, gTravailLibre, verrouManuel.IsLocked() ? "non" : "oui");
	// [/extrait]

	// [extrait:pile_usage]
	PileProtegee<Noeud> pile;
	Noeud noeuds[6];
	NkThread empileurs[3];
	for (nk_int32 t = 0; t < 3; ++t) {
		empileurs[t].Start([&pile, &noeuds, t](void *) {
			for (nk_int32 i = 0; i < 2; ++i) {
				noeuds[t * 2 + i].valeur = t * 2 + i + 1;
				pile.Pousser(&noeuds[t * 2 + i]);
			}
		});
	}
	for (nk_int32 t = 0; t < 3; ++t) {
		empileurs[t].Join();
	}
	nk_int32 sommePile = 0;
	nk_int32 nombrePile = 0;
	for (Noeud *n = pile.Depiler(); n != nullptr; n = pile.Depiler()) {
		sommePile += n->valeur;
		++nombrePile;
	}
	NkPrintln("pile : {} nœuds dépilés, somme {}, pile vide ensuite : {}", nombrePile, sommePile, pile.Depiler() == nullptr ? "oui" : "non");
	// [/extrait]

	// [extrait:comparaison_usage]
	NkSpinLock verrouRapide;
	nk_uint64 compteurRapide = 0;
	IncrementRapide(verrouRapide, compteurRapide);
	IncrementRapide(verrouRapide, compteurRapide);
	NkMutex mutexLong;
	NkVector<nk_int32> tampon;
	for (nk_int32 i = 1; i <= 100; ++i) {
		tampon.PushBack(i);
	}
	NkPrintln("section courte : {}, section longue sous NkMutex : {}", compteurRapide, OperationLongueSousMutex(mutexLong, tampon));
	// [/extrait]

	// [extrait:alignement_usage]
	// NkSpinLock aligne son drapeau sur NKENTSEU_CACHE_LINE_SIZE (le fragment écrivait NK_CACHE_LINE_SIZE).
	NkPrintln("alignement de NkSpinLock égal à la ligne de cache ({} octets) : {}", static_cast<nk_size>(NKENTSEU_CACHE_LINE_SIZE),
	          alignof(NkSpinLock) == static_cast<nk_size>(NKENTSEU_CACHE_LINE_SIZE) ? "oui" : "non");
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkSpinLock verrouPratique;
	nk_int32 compteurPratique = 0;
	BonUsageActif(verrouPratique, compteurPratique);
	const bool essaiLibre = EssaiSansBlocage(verrouPratique);
	verrouPratique.Lock();
	const bool essaiPris = EssaiSansBlocage(verrouPratique);
	verrouPratique.Unlock();
	NkPrintln("compteur {}, essai libre : {}, essai verrou pris : {}", compteurPratique, essaiLibre ? "oui" : "non", essaiPris ? "oui" : "non");
	// [/extrait]

	// [extrait:profil_usage]
	VerrouProfile verrouProfile;
	nk_uint64 compteurProfile = 0;
	NkThread profilees[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		profilees[t].Start([&verrouProfile, &compteurProfile](void *) {
			for (nk_int32 i = 0; i < 1000; ++i) {
				verrouProfile.Lock();
				++compteurProfile;
				verrouProfile.Unlock();
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		profilees[t].Join();
	}
	NkPrintln("verrou profilé : compteur {}, le nombre d'attentes est lu sans erreur : {}", compteurProfile, verrouProfile.Attentes() <= 4000 ? "oui" : "non");
	// [/extrait]

	// [extrait:verifications_usage]
	// Les tests de la page, devenus des vérifications affichées.
	NkSpinLock a;
	const bool libreAuDepart = !a.IsLocked();
	a.Lock();
	const bool pris1 = a.IsLocked();
	a.Unlock();
	const bool libre1 = !a.IsLocked();
	NkPrintln("Lock/Unlock : libre {}, pris {}, libre {}", libreAuDepart ? "oui" : "non", pris1 ? "oui" : "non", libre1 ? "oui" : "non");
	NkSpinLock b;
	const bool t1 = b.TryLock();
	const bool t2 = b.TryLock();
	b.Unlock();
	const bool t3 = b.TryLock();
	b.Unlock();
	NkPrintln("TryLock : {} puis {} puis (après Unlock) {}", t1 ? "réussi" : "échoué", t2 ? "réussi" : "échoué", t3 ? "réussi" : "échoué");
	NkSpinLock c;
	NkAtomic<nk_uint64> compteurAtomique{0};
	NkThread huit[8];
	for (nk_int32 t = 0; t < 8; ++t) {
		huit[t].Start([&c, &compteurAtomique](void *) {
			for (nk_int32 j = 0; j < 10000; ++j) {
				NkScopedSpinLock garde(c);
				compteurAtomique.FetchAdd(1);
			}
		});
	}
	for (nk_int32 t = 0; t < 8; ++t) {
		huit[t].Join();
	}
	NkPrintln("8 fils x 10000 : {}", compteurAtomique.Load());
	NkSpinLock d;
	bool apresMove = false;
	bool guard1Invalide = false;
	bool pris2 = false;
	{
		NkScopedSpinLock garde1(d);
		NkScopedSpinLock garde2(traits::NkMove(garde1)); // transfert de propriété
		guard1Invalide = garde1.GetLock() == nullptr;
		pris2 = d.IsLocked();
		apresMove = true;
	}
	NkPrintln("déplacement : garde d'origine invalide {}, verrou toujours tenu {}, libéré ensuite {}", guard1Invalide ? "oui" : "non", pris2 ? "oui" : "non", (apresMove && !d.IsLocked()) ? "oui" : "non");
	// [/extrait]
	return 0;
}
