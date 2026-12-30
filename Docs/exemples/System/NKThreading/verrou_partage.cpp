/**
 * @file verrou_partage.cpp
 * @brief Exemple de la documentation (NKThreading) : NkSharedMutex, NkSharedLock et NkUniqueLock (les noms de
 *        NkSharedMutex.h pour NkReaderWriterLock, NkReadLock et NkWriteLock), d'après les fragments de
 *        a_compiler/NkSharedMutex.md rendus compilables : lecture partagée et écriture exclusive, cache à l'écriture
 *        tardive, migration depuis std::shared_mutex, politique du verrou, essai d'écriture, verrouillage manuel,
 *        bonnes pratiques, table concurrente, alias.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à verrou_partage.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkSharedMutex.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

// Pas de « using namespace nkentseu; » avec le namespace threading : les alias de nkentseu:: rendent les noms ambigus.
using namespace nkentseu::threading;
namespace traits = nkentseu::traits;
using nkentseu::NkAtomic;
using nkentseu::NkPrintln;
using nkentseu::NkString;
using nkentseu::NkVector;
using nkentseu::nk_bool;
using nkentseu::nk_int32;
using nkentseu::nk_size;
using nkentseu::nk_uint32;

// [extrait:de_base]
// Une table protégée : des lecteurs en même temps (NkSharedLock), un seul écrivain à la fois (NkUniqueLock).
// La table est un NkVector de couples (clé, valeur) : la bibliothèque standard n'est pas utilisée.
struct Couple {
	NkString cle;
	nk_int32 valeur = 0;
};

NkSharedMutex gMutexTable;
NkVector<Couple> gTable;

nk_int32 ChercherValeur(const char *cle) {
	NkSharedLock verrou(gMutexTable); // Verrou partagé (lecture)
	for (nk_size i = 0; i < gTable.Size(); ++i) {
		if (gTable[i].cle == cle) {
			return gTable[i].valeur;
		}
	}
	return -1;
} // déverrouillage automatique

void MettreAJour(const char *cle, nk_int32 valeur) {
	NkUniqueLock verrou(gMutexTable); // Verrou exclusif (écriture)
	for (nk_size i = 0; i < gTable.Size(); ++i) {
		if (gTable[i].cle == cle) {
			gTable[i].valeur = valeur;
			return;
		}
	}
	Couple couple;
	couple.cle = cle;
	couple.valeur = valeur;
	gTable.PushBack(couple);
}
// [/extrait]

// [extrait:ecriture_tardive]
// Un cache rempli à la demande. Un NkSharedLock ne se « promeut » pas en NkUniqueLock : le fragment appelait
// readLock.Unlock(), qui n'existe pas. On lit dans une portée, on la quitte, puis on écrit dans une autre en
// revérifiant (un autre fil a pu écrire entre les deux).
class ConfigEnCache {
	public:
		nk_int32 Valeur(nk_int32 cle) {
			{
				NkSharedLock lecture(mMutex); // lecture partagée
				for (nk_size i = 0; i < mCles.Size(); ++i) {
					if (mCles[i] == cle) {
						return mValeurs[i]; // succès du cache : retour rapide
					}
				}
			} // verrou de lecture rendu avant d'acquérir celui d'écriture
			NkUniqueLock ecriture(mMutex); // verrou exclusif
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					return mValeurs[i]; // un autre fil a écrit entre-temps
				}
			}
			mCalculs.FetchAdd(1);
			const nk_int32 calcule = cle * 10; // calcul coûteux
			mCles.PushBack(cle);
			mValeurs.PushBack(calcule);
			return calcule;
		}
		nk_uint32 Calculs() const {
			return mCalculs.Load();
		}

	private:
		NkSharedMutex mMutex;
		NkVector<nk_int32> mCles;
		NkVector<nk_int32> mValeurs;
		NkAtomic<nk_uint32> mCalculs{0};
};
// [/extrait]

// [extrait:politique]
// La politique réelle de NkReaderWriterLock : dès qu'un écrivain attend, les NOUVEAUX lecteurs sont bloqués
// (« prévention de starvation » des écrivains). Le fragment affirmait l'inverse (lecture préférentielle).
// Le fil écrivain attend qu'un lecteur ait fini ; l'essai de lecture du fil principal échoue pendant ce temps.
bool LecteurRefuseQuandEcrivainAttend(NkSharedMutex &mutex) {
	mutex.LockRead(); // un lecteur tient le verrou
	NkAtomic<nk_bool> ecrivainTermine{false};
	NkThread ecrivain([&mutex, &ecrivainTermine](void *) {
		mutex.LockWrite(); // attend la fin du lecteur
		mutex.UnlockWrite();
		ecrivainTermine.Store(true);
	});
	// Tant que l'écrivain n'attend pas encore, un nouveau lecteur passe : on le rend et on réessaie.
	bool refuse = false;
	while (!refuse) {
		if (mutex.TryLockRead()) {
			mutex.UnlockRead();
		} else {
			refuse = true; // un écrivain attend : le nouveau lecteur est refusé
		}
	}
	mutex.UnlockRead(); // le lecteur initial finit : l'écrivain passe
	ecrivain.Join();
	return refuse && ecrivainTermine.Load();
}
// [/extrait]

// [extrait:essai_ecriture]
// Un essai d'écriture : NkSharedMutex n'a pas de TryLockFor(lock, délai) ; il a TryLockWrite() et TryLockRead(),
// sans délai. Pour un délai, on réessaie jusqu'à une échéance.
bool EssayerEcriture(NkSharedMutex &mutex, nk_uint32 essaisMax) {
	for (nk_uint32 essai = 0; essai < essaisMax; ++essai) {
		if (mutex.TryLockWrite()) {
			mutex.UnlockWrite(); // section critique protégée
			return true;
		}
	}
	return false; // abandon : fallback ou erreur
}
// [/extrait]

// [extrait:transfert]
// Les gardes ne se déplacent pas (NkWriteLock n'a ni constructeur de déplacement ni Unlock) : on passe le garde par
// référence à la fonction qui continue le travail, ou le mutex lui-même.
nk_int32 gTravailEtendu = 0;

void PoursuivreTravail(NkUniqueLock &garde) {
	(void)garde; // le garde reste dans la fonction appelante, qui rendra le verrou
	++gTravailEtendu;
}

void SectionCritiqueEtendue(NkSharedMutex &mutex, bool etendue) {
	NkUniqueLock verrou(mutex); // acquisition initiale
	if (etendue) {
		PoursuivreTravail(verrou);
		return;
	}
	// traitement standard...
}
// [/extrait]

// [extrait:verrouillage_manuel]
// Un verrouillage manuel, sans garde : LockRead / UnlockRead et LockWrite / UnlockWrite ; il n'y a pas de
// « AdoptLockTag ». Une petite classe d'adoption (écrite ici) rend le verrou à la destruction.
class AdoptionLecture {
	public:
		explicit AdoptionLecture(NkSharedMutex &mutex) : mMutex(mutex) {} // le verrou est DÉJÀ pris
		~AdoptionLecture() {
			mMutex.UnlockRead();
		}
		AdoptionLecture(const AdoptionLecture &) = delete;
		AdoptionLecture &operator=(const AdoptionLecture &) = delete;

	private:
		NkSharedMutex &mMutex;
};

nk_int32 gProtege = 0;

void VerrouillageManuel(NkSharedMutex &mutex) {
	mutex.LockRead(); // acquisition manuelle (logique complexe)
	AdoptionLecture adoption(mutex);
	++gProtege; // travail protégé ; UnlockRead() appelé par le destructeur
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : NkSharedLock pour lire ; bon : réduire la durée de l'écriture ; mauvais : un NkUniqueLock pour lire.
nk_int32 gDonnee = 5;

nk_int32 LectureSure(NkSharedMutex &mutex) {
	NkSharedLock verrou(mutex); // plusieurs lecteurs possibles
	return gDonnee;
}

nk_int32 LectureTropExclusive(NkSharedMutex &mutex) {
	NkUniqueLock verrou(mutex); // bloque tous les autres lecteurs sans nécessité
	return gDonnee;
}

void EcritureEfficace(NkSharedMutex &mutex) {
	const nk_int32 nouvelle = 6 * 7; // pré-calcul hors de la section critique
	{
		NkUniqueLock verrou(mutex); // portée minimale
		gDonnee = nouvelle;
	} // libération immédiate
}
// [/extrait]

// [extrait:table_concurrente]
// Une table concurrente générique. Le fragment rendait un Optional : il n'existe pas ici, la lecture rend un booléen
// et écrit la valeur dans un paramètre de sortie.
template <typename TCle, typename TValeur> class TableConcurrente {
	public:
		bool Lire(const TCle &cle, TValeur &sortie) const {
			NkSharedLock verrou(mMutex); // lecture partagée
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					sortie = mValeurs[i];
					return true;
				}
			}
			return false;
		}
		bool Inserer(const TCle &cle, const TValeur &valeur) {
			NkUniqueLock verrou(mMutex); // écriture exclusive
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					return false; // déjà présente
				}
			}
			mCles.PushBack(cle);
			mValeurs.PushBack(valeur);
			return true;
		}
		nk_size Taille() const {
			NkSharedLock verrou(mMutex);
			return mCles.Size();
		}

	private:
		mutable NkSharedMutex mMutex;
		NkVector<TCle> mCles;
		NkVector<TValeur> mValeurs;
};
// [/extrait]

// [extrait:alias]
// Les alias de NkSharedMutex.h : les trois noms pointent vers les types de NkReaderWriterLock.h, et les anciens
// noms de nkentseu:: vers ceux de nkentseu::threading::.
static_assert(traits::NkIsSame<nkentseu::threading::NkSharedMutex, nkentseu::threading::NkReaderWriterLock>::value,
              "NkSharedMutex doit être un alias de NkReaderWriterLock");
static_assert(traits::NkIsSame<nkentseu::threading::NkSharedLock, nkentseu::threading::NkReadLock>::value,
              "NkSharedLock doit être un alias de NkReadLock");
static_assert(traits::NkIsSame<nkentseu::threading::NkUniqueLock, nkentseu::threading::NkWriteLock>::value,
              "NkUniqueLock doit être un alias de NkWriteLock");
static_assert(traits::NkIsSame<nkentseu::NkSharedMutex, nkentseu::threading::NkSharedMutex>::value,
              "l'ancien nom doit pointer vers le nom moderne");
// [/extrait]

int main() {
	// [extrait:de_base_usage]
	MettreAJour("a", 1);
	MettreAJour("b", 2);
	NkThread lecteurs[4];
	nk_int32 sommes[4] = {};
	for (nk_int32 t = 0; t < 4; ++t) {
		lecteurs[t].Start([&sommes, t](void *) {
			for (nk_int32 i = 0; i < 200; ++i) {
				sommes[t] += ChercherValeur("a") + ChercherValeur("b");
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		lecteurs[t].Join();
	}
	MettreAJour("a", 10);
	NkPrintln("4 lecteurs : sommes {} {} {} {}, après mise à jour a = {}, absente = {}", sommes[0], sommes[1], sommes[2], sommes[3], ChercherValeur("a"), ChercherValeur("absente"));
	// [/extrait]

	// [extrait:ecriture_tardive_usage]
	ConfigEnCache config;
	NkThread demandeurs[4];
	nk_int32 totaux[4] = {};
	for (nk_int32 t = 0; t < 4; ++t) {
		demandeurs[t].Start([&config, &totaux, t](void *) {
			for (nk_int32 cle = 1; cle <= 5; ++cle) {
				totaux[t] += config.Valeur(cle);
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		demandeurs[t].Join();
	}
	NkPrintln("cache : totaux {} {} {} {}, {} calculs pour 5 clés demandées 4 fois chacune", totaux[0], totaux[1], totaux[2], totaux[3], config.Calculs());
	// [/extrait]

	// [extrait:politique_usage]
	NkSharedMutex mutexPolitique;
	NkPrintln("un écrivain en attente fait refuser les nouveaux lecteurs : {}", LecteurRefuseQuandEcrivainAttend(mutexPolitique) ? "oui" : "non");
	// [/extrait]

	// [extrait:essai_ecriture_usage]
	NkSharedMutex mutexEssai;
	const bool libre = EssayerEcriture(mutexEssai, 3);
	mutexEssai.LockRead();
	const bool tenuParUnLecteur = EssayerEcriture(mutexEssai, 3);
	mutexEssai.UnlockRead();
	NkPrintln("essai d'écriture, mutex libre : {}, tenu par un lecteur : {}", libre ? "obtenu" : "refusé", tenuParUnLecteur ? "obtenu" : "refusé");
	// [/extrait]

	// [extrait:transfert_usage]
	NkSharedMutex mutexTransfert;
	SectionCritiqueEtendue(mutexTransfert, true);
	SectionCritiqueEtendue(mutexTransfert, false);
	NkPrintln("travail étendu : {}, mutex rendu : {}", gTravailEtendu, mutexTransfert.TryLockWrite() ? "oui" : "non");
	mutexTransfert.UnlockWrite();
	// [/extrait]

	// [extrait:verrouillage_manuel_usage]
	NkSharedMutex mutexManuel;
	VerrouillageManuel(mutexManuel);
	NkPrintln("travail protégé : {}, mutex rendu après l'adoption : {}", gProtege, mutexManuel.TryLockWrite() ? "oui" : "non");
	mutexManuel.UnlockWrite();
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkSharedMutex mutexPratique;
	const nk_int32 avant = LectureSure(mutexPratique);
	EcritureEfficace(mutexPratique);
	NkPrintln("lecture avant {}, après l'écriture {}, lecture exclusive {}", avant, LectureSure(mutexPratique), LectureTropExclusive(mutexPratique));
	// [/extrait]

	// [extrait:table_concurrente_usage]
	TableConcurrente<nk_int32, nk_int32> table;
	NkThread inserteurs[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		inserteurs[t].Start([&table](void *) {
			for (nk_int32 i = 0; i < 10; ++i) {
				(void)table.Inserer(i, i * i);
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		inserteurs[t].Join();
	}
	nk_int32 neuf = -1;
	const bool trouve = table.Lire(3, neuf);
	nk_int32 absent = -1;
	NkPrintln("table concurrente : {} entrées, 3 -> {} ({}), 99 présent : {}", table.Taille(), neuf, trouve ? "trouvé" : "absent", table.Lire(99, absent) ? "oui" : "non");
	// [/extrait]

	// [extrait:alias_usage]
	// Les static_assert ci-dessus ont passé à la compilation ; l'ancien nom est utilisable tel quel.
	nkentseu::NkSharedMutex ancienMutex;
	{
		nkentseu::threading::NkSharedLock lecture(ancienMutex);
		NkPrintln("ancien nom utilisable avec le garde moderne : oui");
	}
	// [/extrait]
	return 0;
}
