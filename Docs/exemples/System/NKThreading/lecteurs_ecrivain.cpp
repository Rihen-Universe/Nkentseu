/**
 * @file lecteurs_ecrivain.cpp
 * @brief Exemple de la documentation (NKThreading) : NkReaderWriterLock, NkReadLock et NkWriteLock, d'après les fragments
 *        de Synchronization/NkReaderWriterLock.h (a_compiler/NkReaderWriterLock.md) rendus compilables : cache de lectures,
 *        configuration partagée, essais sans blocage, copie à l'écriture, prévention de la famine, bonnes pratiques,
 *        lectures parallèles sur un NkThreadPool, vérifications, verrou instrumenté.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à lecteurs_ecrivain.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkReaderWriterLock.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;
using nkentseu::memory::NkSharedPtr;

// Une pause courte : attendre un sémaphore jamais libéré (NKThreading n'a pas de fonction de sommeil).
void Pause(nk_uint32 millisecondes) {
	NkSemaphore jamais(0);
	(void)jamais.TryAcquireFor(millisecondes);
}

// [extrait:cache]
// Un cache à lectures fréquentes : NkReadLock partagé pour lire, NkWriteLock exclusif pour écrire. Le fragment rendait
// un Optional (inexistant) et utilisait std::unordered_map : ici un NkVector de couples et un booléen avec sortie.
class CacheSurThreads {
	public:
		bool Obtenir(nk_int32 cle, nk_int32 &sortie) const {
			NkReadLock lecture(mVerrou); // plusieurs lecteurs possibles
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					sortie = mValeurs[i];
					return true;
				}
			}
			return false;
		}
		void Inserer(nk_int32 cle, nk_int32 valeur) {
			NkWriteLock ecriture(mVerrou); // accès exclusif
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					mValeurs[i] = valeur;
					return;
				}
			}
			mCles.PushBack(cle);
			mValeurs.PushBack(valeur);
		}
		void Vider() {
			NkWriteLock ecriture(mVerrou);
			mCles.Clear();
			mValeurs.Clear();
		}
		nk_size Taille() const {
			NkReadLock lecture(mVerrou);
			return mCles.Size();
		}

	private:
		mutable NkReaderWriterLock mVerrou; // protège l'accès au cache
		NkVector<nk_int32> mCles;
		NkVector<nk_int32> mValeurs;
};
// [/extrait]

// [extrait:configuration]
// Une configuration partagée, mise à jour rarement : lectures concurrentes, une écriture exclusive pour tout un lot.
struct Reglage {
	NkString nom;
	NkString valeur;
};

class ConfigurationPartagee {
	public:
		NkString Lire(const char *nom) const {
			NkReadLock lecture(mVerrou); // lectures concurrentes
			for (nk_size i = 0; i < mReglages.Size(); ++i) {
				if (mReglages[i].nom == nom) {
					return mReglages[i].valeur;
				}
			}
			return NkString();
		}
		void Mettre(const char *nom, const char *valeur) {
			NkWriteLock ecriture(mVerrou); // écriture exclusive
			MettreSansVerrou(nom, valeur);
		}
		void MiseAJourEnLot(const char *const *noms, const char *const *valeurs, nk_size nombre) {
			NkWriteLock ecriture(mVerrou); // un seul verrou pour tout le lot
			for (nk_size i = 0; i < nombre; ++i) {
				MettreSansVerrou(noms[i], valeurs[i]);
			}
		}

	private:
		void MettreSansVerrou(const char *nom, const char *valeur) {
			for (nk_size i = 0; i < mReglages.Size(); ++i) {
				if (mReglages[i].nom == nom) {
					mReglages[i].valeur = valeur;
					return;
				}
			}
			Reglage reglage;
			reglage.nom = nom;
			reglage.valeur = valeur;
			mReglages.PushBack(reglage);
		}

		mutable NkReaderWriterLock mVerrou;
		NkVector<Reglage> mReglages;
};
// [/extrait]

// [extrait:essais]
// Des essais sans blocage : TryLockRead() et TryLockWrite(), avec un repli quand le verrou n'est pas disponible. Les
// fonctions passées sont des types appelables (le fragment utilisait std::function).
nk_int32 gLecturesObsoletes = 0;
nk_int32 gMisesAJourReportees = 0;

template <typename TLecteur> bool EssayerLireAvecRepli(NkReaderWriterLock &verrou, TLecteur lecteur) {
	if (verrou.TryLockRead()) {
		lecteur(); // lecture acquise
		verrou.UnlockRead();
		return true;
	}
	++gLecturesObsoletes; // repli : lecture de données possiblement obsolètes
	return false;
}

template <typename TMiseAJour> bool EssayerMettreAJourAvecRepli(NkReaderWriterLock &verrou, TMiseAJour miseAJour) {
	if (verrou.TryLockWrite()) {
		const bool reussie = miseAJour(); // écriture acquise
		verrou.UnlockWrite();
		return reussie;
	}
	++gMisesAJourReportees; // repli : mise à jour reportée
	return false;
}
// [/extrait]

// [extrait:copie_a_ecriture]
// Copie à l'écriture : les lecteurs prennent une copie du pointeur partagé ; l'écrivain fabrique une nouvelle version
// puis l'échange. std::shared_ptr est remplacé par NkSharedPtr (NKMemory).
struct Donnee {
	NkVector<nk_int32> valeurs;
};

class ConteneurCopieALEcriture {
	public:
		ConteneurCopieALEcriture() : mDonnee(new Donnee()) {}

		// Lecture : accès partagé à la donnée courante.
		NkSharedPtr<Donnee> Lire() const {
			NkReadLock lecture(mVerrou);
			return mDonnee; // copie du pointeur partagé (comptage atomique, léger)
		}
		// Écriture : une nouvelle copie modifiée, puis l'échange.
		template <typename TTransformation> void Mettre(TTransformation transformation) {
			NkWriteLock ecriture(mVerrou);
			Donnee *neuve = new Donnee(transformation(*mDonnee));
			mDonnee = NkSharedPtr<Donnee>(neuve); // les nouveaux lecteurs voient la nouvelle version
		}

	private:
		mutable NkReaderWriterLock mVerrou;
		NkSharedPtr<Donnee> mDonnee;
};
// [/extrait]

// [extrait:famine]
// La prévention de la famine : un écrivain en attente bloque les NOUVEAUX lecteurs. Un lecteur initial tient le
// verrou ; l'écrivain attend ; on observe que TryLockRead() échoue pendant l'attente, puis que l'écrivain passe.
bool EcrivainPasseDevantLesLecteurs() {
	NkReaderWriterLock verrou;
	NkAtomic<nk_bool> ecrivainAcquis{false};
	verrou.LockRead(); // le lecteur initial
	NkThread ecrivain([&verrou, &ecrivainAcquis](void *) {
		NkWriteLock ecriture(verrou); // attend la fin du lecteur
		ecrivainAcquis.Store(true);
	});
	bool nouveauLecteurRefuse = false;
	while (!nouveauLecteurRefuse) {
		if (verrou.TryLockRead()) {
			verrou.UnlockRead(); // l'écrivain n'attend pas encore : on réessaie
		} else {
			nouveauLecteurRefuse = true; // l'écrivain attend : le nouveau lecteur est bloqué
		}
	}
	verrou.UnlockRead(); // le lecteur initial finit : l'écrivain peut passer
	ecrivain.Join();
	return nouveauLecteurRefuse && ecrivainAcquis.Load();
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : NkReadLock pour lire, NkWriteLock pour écrire, durée minimale, essai non bloquant. Mauvais : NkWriteLock pour
// une simple lecture.
nk_int32 gDonnees = 3;

nk_int32 ChoixDuVerrou(NkReaderWriterLock &verrou, bool ecriture) {
	if (ecriture) {
		NkWriteLock exclusif(verrou); // exclusif pour modifier
		gDonnees += 1;
		return gDonnees;
	}
	NkReadLock partage(verrou); // partagé pour lire
	return gDonnees;
}

nk_int32 MauvaisChoix(NkReaderWriterLock &verrou) {
	NkWriteLock exclusif(verrou); // bloque tous les autres inutilement
	return gDonnees;
}

void VerrouillageEfficace(NkReaderWriterLock &verrou) {
	const nk_int32 preparee = 10 * 4; // préparée hors de la section critique
	{
		NkWriteLock exclusif(verrou); // portée minimale pour l'écriture
		gDonnees = preparee;
	} // libération immédiate
}

bool LectureNonBloquante(NkReaderWriterLock &verrou, nk_int32 &lue) {
	if (verrou.TryLockRead()) {
		lue = gDonnees;
		verrou.UnlockRead();
		return true;
	}
	return false; // repli : afficher « chargement… » ou une donnée en cache
}
// [/extrait]

// [extrait:lectures_paralleles]
// Des lectures parallèles sur un NkThreadPool. ParallelFor(nombre, fonction, grain) met les morceaux en file et rend
// aussitôt : il n'y a pas de Join() ; Shutdown() exécute les tâches restantes puis arrête le pool.
nk_int64 LecturesParalleles(nk_size nombre) {
	NkReaderWriterLock verrou;
	NkVector<nk_int32> cles;
	NkVector<nk_int32> resultats;
	for (nk_size i = 0; i < nombre; ++i) {
		cles.PushBack(static_cast<nk_int32>(i));
		resultats.PushBack(0);
	}
	{
		NkThreadPool pool(4);
		pool.ParallelFor(nombre, [&](nk_size i) {
			NkReadLock lecture(verrou); // plusieurs lecteurs : parallélisme maximal
			resultats[i] = cles[i] * 2;
		}, 25); // morceaux de 25
		pool.Shutdown(); // attend que toutes les lectures soient terminées
	}
	nk_int64 somme = 0;
	for (nk_size i = 0; i < nombre; ++i) {
		somme += resultats[i];
	}
	return somme;
}
// [/extrait]

// [extrait:instrumente]
// Un verrou qui compte ses acquisitions (le fragment journalisait avec NK_LOG_DEBUG). LockRead() et LockWrite() ne
// sont pas virtuels : l'enveloppe les cache ; les gardes NkReadLock/NkWriteLock appellent le verrou de base, donc ne
// passent pas par l'enveloppe (le fragment le laissait croire par « Logging géré par le lock lui-même »).
NkAtomic<nk_uint32> gLecturesComptees{0};
NkAtomic<nk_uint32> gEcrituresComptees{0};

class VerrouInstrumente : public NkReaderWriterLock {
	public:
		explicit VerrouInstrumente(const char *nom = nullptr) : mNom(nom != nullptr ? nom : "Sans nom") {}
		void LockRead() noexcept {
			gLecturesComptees.FetchAdd(1);
			NkReaderWriterLock::LockRead();
		}
		void LockWrite() noexcept {
			gEcrituresComptees.FetchAdd(1);
			NkReaderWriterLock::LockWrite();
		}
		const char *Nom() const {
			return mNom;
		}

	private:
		const char *mNom;
};
// [/extrait]

int main() {
	// [extrait:cache_usage]
	CacheSurThreads cache;
	for (nk_int32 i = 0; i < 5; ++i) {
		cache.Inserer(i, i * i);
	}
	NkThread lecteurs[4];
	nk_int32 somme[4] = {};
	for (nk_int32 t = 0; t < 4; ++t) {
		lecteurs[t].Start([&cache, &somme, t](void *) {
			for (nk_int32 i = 0; i < 100; ++i) {
				nk_int32 valeur = 0;
				if (cache.Obtenir(i % 5, valeur)) {
					somme[t] += valeur;
				}
			}
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		lecteurs[t].Join();
	}
	nk_int32 absente = -1;
	const nk_size avantVidage = cache.Taille();
	cache.Vider();
	NkPrintln("cache : sommes {} {} {} {}, taille {} puis {}, clé absente trouvée : {}", somme[0], somme[1], somme[2], somme[3], avantVidage, cache.Taille(), cache.Obtenir(99, absente) ? "oui" : "non");
	// [/extrait]

	// [extrait:configuration_usage]
	ConfigurationPartagee configuration;
	configuration.Mettre("langue", "fr");
	const char *noms[2] = {"theme", "langue"};
	const char *valeurs[2] = {"sombre", "en"};
	configuration.MiseAJourEnLot(noms, valeurs, 2);
	NkPrintln("configuration : langue = {}, thème = {}, inconnue = « {} »", configuration.Lire("langue").CStr(), configuration.Lire("theme").CStr(), configuration.Lire("inconnue").CStr());
	// [/extrait]

	// [extrait:essais_usage]
	NkReaderWriterLock verrouEssai;
	nk_int32 lectureFaite = 0;
	const bool lueLibre = EssayerLireAvecRepli(verrouEssai, [&lectureFaite]() { ++lectureFaite; });
	verrouEssai.LockWrite(); // un écrivain tient le verrou
	const bool lueOccupee = EssayerLireAvecRepli(verrouEssai, [&lectureFaite]() { ++lectureFaite; });
	const bool misAJourOccupee = EssayerMettreAJourAvecRepli(verrouEssai, []() { return true; });
	verrouEssai.UnlockWrite();
	const bool misAJourLibre = EssayerMettreAJourAvecRepli(verrouEssai, []() { return true; });
	NkPrintln("lecture libre {}, occupée {}, mise à jour occupée {}, libre {} ; lectures obsolètes {}, mises à jour reportées {}, lectures faites {}", lueLibre ? "oui" : "non", lueOccupee ? "oui" : "non",
	          misAJourOccupee ? "oui" : "non", misAJourLibre ? "oui" : "non", gLecturesObsoletes, gMisesAJourReportees, lectureFaite);
	// [/extrait]

	// [extrait:copie_a_ecriture_usage]
	ConteneurCopieALEcriture conteneur;
	NkSharedPtr<Donnee> avant = conteneur.Lire();
	conteneur.Mettre([](const Donnee &donnee) {
		Donnee copie = donnee;
		copie.valeurs.PushBack(42); // modification sur la copie
		return copie;
	});
	NkSharedPtr<Donnee> apres = conteneur.Lire();
	NkPrintln("copie à l'écriture : l'ancien instantané a {} valeur(s), le nouveau {} (dernière {})", avant->valeurs.Size(), apres->valeurs.Size(), apres->valeurs[0]);
	// [/extrait]

	// [extrait:famine_usage]
	NkPrintln("un écrivain en attente fait refuser les nouveaux lecteurs, puis passe : {}", EcrivainPasseDevantLesLecteurs() ? "oui" : "non");
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkReaderWriterLock verrouPratique;
	const nk_int32 apresEcriture = ChoixDuVerrou(verrouPratique, true);
	const nk_int32 lecture = ChoixDuVerrou(verrouPratique, false);
	const nk_int32 exclusive = MauvaisChoix(verrouPratique);
	VerrouillageEfficace(verrouPratique);
	nk_int32 lueSansBloquer = 0;
	const bool libre = LectureNonBloquante(verrouPratique, lueSansBloquer);
	verrouPratique.LockWrite();
	nk_int32 inutile = 0;
	const bool occupee = LectureNonBloquante(verrouPratique, inutile);
	verrouPratique.UnlockWrite();
	NkPrintln("après écriture {}, lecture {}, lecture exclusive {}, écriture efficace -> {} ; lecture non bloquante : libre {} ({}), occupée {}", apresEcriture, lecture, exclusive, gDonnees, libre ? "oui" : "non", lueSansBloquer, occupee ? "oui" : "non");
	// [/extrait]

	// [extrait:lectures_paralleles_usage]
	NkPrintln("lectures parallèles de 100 clés : somme des doubles {}", LecturesParalleles(100));
	// [/extrait]

	// [extrait:verifications_usage]
	// Les trois tests de la page, devenus des vérifications affichées.
	{
		NkReaderWriterLock verrou;
		NkAtomic<nk_uint32> actifs{0};
		NkAtomic<nk_uint32> maximum{0};
		NkVector<NkThread> lecteursSimultanes;
		for (nk_uint32 i = 0; i < 8; ++i) {
			lecteursSimultanes.PushBack(NkThread([&verrou, &actifs, &maximum](void *) {
				NkReadLock lecture(verrou);
				const nk_uint32 courant = actifs.FetchAdd(1) + 1;
				nk_uint32 vu = maximum.Load();
				while (courant > vu && !maximum.CompareExchangeWeak(vu, courant)) {
				}
				Pause(20); // pour que les 8 lectures se chevauchent
				actifs.FetchSub(1);
			}));
		}
		for (nk_size i = 0; i < lecteursSimultanes.Size(); ++i) {
			lecteursSimultanes[i].Join();
		}
		NkPrintln("lecteurs simultanés : au moins 2 en même temps : {}", maximum.Load() >= 2 ? "oui" : "non");
	}
	{
		NkReaderWriterLock verrou;
		NkAtomic<nk_uint32> lecteurPendantEcriture{0};
		NkThread ecrivain([&verrou, &lecteurPendantEcriture](void *) {
			NkWriteLock ecriture(verrou);
			NkThread lecteurConcurrent([&verrou, &lecteurPendantEcriture](void *) {
				if (verrou.TryLockRead()) {
					lecteurPendantEcriture.FetchAdd(1); // ne devrait pas arriver
					verrou.UnlockRead();
				}
			});
			lecteurConcurrent.Join();
		});
		ecrivain.Join();
		NkPrintln("exclusivité de l'écrivain : lecteurs entrés pendant l'écriture : {}", lecteurPendantEcriture.Load());
	}
	// [/extrait]

	// [extrait:instrumente_usage]
	VerrouInstrumente instrumente("VerrouConfiguration");
	instrumente.LockRead();
	instrumente.UnlockRead();
	instrumente.LockWrite();
	instrumente.UnlockWrite();
	{
		NkReadLock garde(instrumente); // le garde appelle LockRead() du verrou de base : non compté
	}
	NkPrintln("verrou « {} » : {} lecture(s) et {} écriture(s) comptées (le garde n'est pas compté)", instrumente.Nom(), gLecturesComptees.Load(), gEcrituresComptees.Load());
	// [/extrait]
	return 0;
}
