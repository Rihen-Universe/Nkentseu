/**
 * @file module_threading.cpp
 * @brief Exemple de la documentation (NKThreading) : le module entier, d'après les fragments de NKThreading.h
 *        (a_compiler/NKThreading.md) rendus compilables : include unique, pipeline à barrière, démarrage de services avec
 *        un loquet, événement avec délai, cache lecteurs-rédacteur, métriques, migration des noms, vérifications, loquet
 *        instrumenté, utilitaires et version.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à module_threading.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NKThreading.h" // un seul include pour tout le module
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTypes.h"

// Les alias de compatibilité de nkentseu:: rendent ambigus NkScopedLock, NkSpinLock, NkThreadLocal et NkSharedMutex
// quand les deux espaces de noms sont importés : on importe donc seulement nkentseu::threading.
using namespace nkentseu::threading;
using nkentseu::NkAtomic;
using nkentseu::NkVector;
using nkentseu::NkPrintln;
using nkentseu::nk_bool;
using nkentseu::nk_char;
using nkentseu::nk_int32;
using nkentseu::nk_size;
using nkentseu::nk_uint32;
using nkentseu::nk_uint64;

// [extrait:basique]
// Exemple 1 : un include, les primitives principales ensemble.
void UsageBasique() {
	// 1. Mutex et garde RAII
	NkMutex mutex;
	nk_int32 compteur = 0;
	auto incrementer = [&mutex, &compteur]() {
		NkScopedLock garde(mutex);
		++compteur;
	};

	// 2. Pool de fils pour la parallélisation
	NkAtomic<nk_int32> traites(0);
	NkThreadPool pool(4);
	pool.ParallelFor(1000, [&traites, &incrementer](nk_size) {
		traites.FetchAdd(1);
		incrementer();
	}, 100);
	pool.Join();

	// 3. Loquet de fin d'initialisation
	NkLatch initLatch(3);
	NkVector<NkThread> fils;
	for (nk_int32 i = 0; i < 3; ++i) {
		fils.PushBack(NkThread([&initLatch](void *) { initLatch.CountDown(); }));
	}
	(void)initLatch.Wait(); // attendre les 3 initialisations
	for (nk_size i = 0; i < fils.Size(); ++i) {
		fils[i].Join();
	}

	// 4. Verrou lecteurs-rédacteur pour un cache
	NkReaderWriterLock verrouCache;
	nk_int32 cache = 5;
	nk_int32 lu = 0;
	{
		NkWriteLock ecriture(verrouCache); // accès exclusif
		cache = 6;
	}
	{
		NkReadLock lecture(verrouCache); // plusieurs lecteurs possibles
		lu = cache;
	}

	// 5. Événement d'arrêt
	NkEvent arret(true); // ManualReset
	arret.Set();
	NkPrintln("basique : compteur {}, traités {}, loquet prêt {}, cache {}, arrêt signalé {}", compteur, traites.Load(),
		initLatch.IsReady() ? "oui" : "non", lu, arret.IsSignaled() ? "oui" : "non");
}
// [/extrait]

// [extrait:barriere]
// Exemple 2 : des travailleurs se retrouvent à une barrière entre deux étapes (NkBarrier n'est pas déplaçable : on ne
// peut pas en ranger plusieurs dans un NkVector, on en garde une, réutilisée à chaque tour).
class PipelineABarriere {
	public:
		explicit PipelineABarriere(nk_uint32 travailleurs) : mBarriere(travailleurs) {}
		// Chaque travailleur traite, puis attend les autres avant l'itération suivante.
		void ExecuterEtape(nk_uint32 iterations) {
			for (nk_uint32 iteration = 0; iteration < iterations; ++iteration) {
				mTraites.FetchAdd(1); // traitement de l'étape courante
				(void)mBarriere.Wait(); // synchroniser avant la suite
			}
		}
		nk_int32 Traites() const { return mTraites.Load(); }

	private:
		NkBarrier mBarriere;
		NkAtomic<nk_int32> mTraites{0};
};
// [/extrait]

// [extrait:services]
// Exemple 3 : démarrage de plusieurs services avec un loquet et un délai.
nk_bool InitialiserService(nk_uint32 identifiant) {
	return identifiant != 99; // tous réussissent ici
}
nk_uint32 DemarrageDesServices() {
	constexpr nk_uint32 kNombreDeServices = 5;
	NkLatch loquetDemarrage(kNombreDeServices);
	NkVector<NkThread> fils;
	for (nk_uint32 i = 0; i < kNombreDeServices; ++i) {
		fils.PushBack(NkThread([&loquetDemarrage, i](void *) {
			if (InitialiserService(i)) {
				loquetDemarrage.CountDown(); // signaler la fin
			}
		}));
	}
	nk_uint32 restants = 0;
	if (!loquetDemarrage.Wait(30000)) { // 30 secondes au plus
		restants = loquetDemarrage.GetCount(); // à traiter : repli ou arrêt
	}
	for (nk_size i = 0; i < fils.Size(); ++i) {
		fils[i].Join();
	}
	return restants;
}
// [/extrait]

// [extrait:evenement]
// Exemple 4 : attendre un événement avec un délai.
nk_bool AttendreInitialisation(NkEvent &evenementInit, nk_uint32 delaiMs) {
	return evenementInit.Wait(delaiMs); // faux si le délai est écoulé : à l'appelant de décider
}
// [/extrait]

// [extrait:cache]
// Exemple 5 : un cache clé-valeur protégé par un verrou lecteurs-rédacteur. Pas de table associative standard :
// deux NkVector parallèles et une recherche linéaire suffisent à montrer le verrouillage.
class CacheConcurrent {
	public:
		// Rend vrai et remplit `valeur` si la clé est présente.
		nk_bool Obtenir(nk_int32 cle, nk_int32 &valeur) const {
			NkReadLock lecture(mVerrou); // plusieurs lecteurs à la fois
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					valeur = mValeurs[i];
					return true;
				}
			}
			return false;
		}
		nk_bool Inserer(nk_int32 cle, nk_int32 valeur) {
			NkWriteLock ecriture(mVerrou); // accès exclusif
			for (nk_size i = 0; i < mCles.Size(); ++i) {
				if (mCles[i] == cle) {
					return false;
				}
			}
			mCles.PushBack(cle);
			mValeurs.PushBack(valeur);
			return true;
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
		mutable NkReaderWriterLock mVerrou;
		NkVector<nk_int32> mCles;
		NkVector<nk_int32> mValeurs;
};
// [/extrait]

// [extrait:metriques]
// Exemple 6 : métriques du pool et attente du loquet sans consommer le processeur.
void SurveillerLePool(NkThreadPool &pool, const nk_char *nom) {
	const nk_uint32 travailleurs = pool.GetNumWorkers();
	const nk_size enAttente = pool.GetQueueSize();
	const nk_uint64 terminees = pool.GetTasksCompleted();
	NkPrintln("[{}] travailleurs : {}, en attente : {}, terminées : {}", nom, travailleurs, static_cast<nk_uint64>(enAttente), terminees);
	if (enAttente > static_cast<nk_size>(travailleurs) * 10) {
		NkPrintln("[{}] file longue : envisager plus de travailleurs", nom);
	}
}
nk_uint32 SurveillerLeLoquet(NkLatch &loquet) {
	nk_uint32 tours = 0;
	while (!loquet.IsReady()) {
		Yield(); // threading::Yield() cède le processeur (NkThread::Yield n'existe pas)
		++tours;
	}
	return tours;
}
// [/extrait]

// [extrait:migration]
// Exemple 7 : l'ancien espace de noms nkentseu:: et le nouveau nkentseu::threading:: nomment les mêmes types.
void CodeMigre() {
	NkMutex mutex;
	NkThreadPool pool(4);
	NkLatch loquet(3);
	loquet.CountDown(3);
	NkPrintln("migration : loquet prêt {}, travailleurs {}, mutex pris {}", loquet.IsReady() ? "oui" : "non", pool.GetNumWorkers(),
		mutex.TryLock() ? "oui" : "non");
	mutex.Unlock();
}
// [/extrait]

// [extrait:instrumente]
// Exemple 11 : loquet instrumenté (CountDown et Wait ne sont pas virtuels : l'enveloppe les MASQUE).
class LoquetDeTrace : public NkLatch {
	public:
		explicit LoquetDeTrace(nk_uint32 nombre) : NkLatch(nombre) {}
		void CountDown(nk_uint32 nombre = 1) noexcept {
			mDecomptes.FetchAdd(1);
			NkLatch::CountDown(nombre);
		}
		nk_bool Wait(nk_int32 delaiMs = -1) noexcept {
			mAttentes.FetchAdd(1);
			return NkLatch::Wait(delaiMs);
		}
		nk_int32 Decomptes() const { return mDecomptes.Load(); }
		nk_int32 Attentes() const { return mAttentes.Load(); }

	private:
		NkAtomic<nk_int32> mDecomptes{0};
		NkAtomic<nk_int32> mAttentes{0};
};
// [/extrait]

int main() {
	// [extrait:basique_usage]
	UsageBasique();
	// [/extrait]

	// [extrait:barriere_usage]
	{
		PipelineABarriere pipeline(2);
		NkThread a([&pipeline](void *) { pipeline.ExecuterEtape(5); });
		NkThread b([&pipeline](void *) { pipeline.ExecuterEtape(5); });
		a.Join();
		b.Join();
		NkPrintln("pipeline à barrière : {} traitements", pipeline.Traites());
	}
	// [/extrait]

	// [extrait:services_usage]
	NkPrintln("services : {} en retard au démarrage", DemarrageDesServices());
	// [/extrait]

	// [extrait:evenement_usage]
	{
		NkEvent initComplete(true); // ManualReset, non signalé au départ
		const nk_bool avant = AttendreInitialisation(initComplete, 30);
		initComplete.Set();
		const nk_bool apres = AttendreInitialisation(initComplete, 30);
		NkPrintln("événement : avant Set {}, après Set {}", avant ? "oui" : "non", apres ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:cache_usage]
	{
		CacheConcurrent cache;
		nk_int32 valeur = 0;
		const nk_bool premiere = cache.Inserer(1, 10);
		const nk_bool doublon = cache.Inserer(1, 11);
		const nk_bool trouvee = cache.Obtenir(1, valeur);
		const nk_bool absente = cache.Obtenir(2, valeur);
		const nk_size taille = cache.Taille();
		cache.Vider();
		NkPrintln("cache : insertion {}, doublon {}, trouvée {} ({}), absente {}, taille {}, après Vider {}", premiere ? "oui" : "non",
			doublon ? "oui" : "non", trouvee ? "oui" : "non", valeur, absente ? "oui" : "non", static_cast<nk_uint64>(taille),
			static_cast<nk_uint64>(cache.Taille()));
	}
	// [/extrait]

	// [extrait:metriques_usage]
	{
		NkThreadPool pool(2);
		for (nk_int32 i = 0; i < 25; ++i) {
			pool.Enqueue([]() {});
		}
		pool.Join();
		SurveillerLePool(pool, "principal");
		NkLatch loquet(1);
		loquet.CountDown();
		NkPrintln("loquet déjà prêt : {} tours d'attente", SurveillerLeLoquet(loquet));
	}
	// [/extrait]

	// [extrait:migration_usage]
	CodeMigre();
	// [/extrait]

	// [extrait:verifications_usage]
	// Vérifications des fragments de test.
	{
		constexpr nk_uint32 kNombre = 4;
		NkLatch loquet(kNombre);
		NkAtomic<nk_uint32> signales(0);
		bool attenteReussie = false;
		NkVector<NkThread> travailleurs;
		for (nk_uint32 i = 0; i < kNombre; ++i) {
			travailleurs.PushBack(NkThread([&loquet, &signales](void *) {
				signales.FetchAdd(1);
				loquet.CountDown();
			}));
		}
		NkThread attendeur([&loquet, &attenteReussie](void *) { attenteReussie = loquet.Wait(5000); });
		for (nk_size i = 0; i < travailleurs.Size(); ++i) {
			travailleurs[i].Join();
		}
		attendeur.Join();
		NkPrintln("loquet : {} signalés, attente réussie {}, prêt {}", signales.Load(), attenteReussie ? "oui" : "non",
			loquet.IsReady() ? "oui" : "non");
	}
	{
		// Lecteurs simultanés : on prouve la simultanéité par un rendez-vous, sans mesure de temps. Chaque lecteur tient
		// le verrou en lecture jusqu'à ce que les 8 l'aient pris ; avec un verrou exclusif ce rendez-vous bloquerait.
		NkReaderWriterLock verrou;
		constexpr nk_uint32 kLecteurs = 8;
		NkLatch tousPresents(kLecteurs);
		NkAtomic<nk_uint32> actifs(0);
		NkAtomic<nk_uint32> maximum(0);
		NkVector<NkThread> lecteurs;
		for (nk_uint32 i = 0; i < kLecteurs; ++i) {
			lecteurs.PushBack(NkThread([&verrou, &tousPresents, &actifs, &maximum](void *) {
				NkReadLock lecture(verrou);
				const nk_uint32 courant = actifs.FetchAdd(1) + 1;
				nk_uint32 vu = maximum.Load();
				while (courant > vu && !maximum.CompareExchangeWeak(vu, courant)) {
				}
				tousPresents.CountDown();
				(void)tousPresents.Wait(5000); // tient le verrou tant que les autres n'ont pas pris le leur
				actifs.FetchSub(1);
			}));
		}
		for (nk_size i = 0; i < lecteurs.Size(); ++i) {
			lecteurs[i].Join();
		}
		NkPrintln("lecteurs simultanés : maximum {} sur {}", maximum.Load(), kLecteurs);
	}
	{
		NkEvent evenement(true); // ManualReset, non signalé
		NkAtomic<nk_uint32> vus(0);
		NkLatch enAttente(4);
		NkVector<NkThread> attendeurs;
		for (nk_int32 i = 0; i < 4; ++i) {
			attendeurs.PushBack(NkThread([&evenement, &vus, &enAttente](void *) {
				enAttente.CountDown();
				if (evenement.Wait(5000)) {
					vus.FetchAdd(1);
				}
			}));
		}
		(void)enAttente.Wait(5000);
		evenement.Set(); // persistant : tous les attendants le voient
		for (nk_size i = 0; i < attendeurs.Size(); ++i) {
			attendeurs[i].Join();
		}
		NkPrintln("événement ManualReset : {} attendants sur 4 ont vu le signal", vus.Load());
	}
	// [/extrait]

	// [extrait:instrumente_usage]
	{
		LoquetDeTrace loquet(2);
		loquet.CountDown();
		loquet.CountDown();
		const nk_bool pret = loquet.Wait(100);
		NkPrintln("loquet instrumenté : {} CountDown, {} Wait, prêt {}", loquet.Decomptes(), loquet.Attentes(), pret ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:utilitaires_usage]
	// Exemple 12 : utilitaires et constantes du module.
	Pause(); // indication au processeur pour une boucle d'attente active
	NkPrintln("version {}.{}.{} ({}), encodée {}, au moins un cœur logique : {}", kVersionMajor, kVersionMinor, kVersionPatch,
		GetVersionString(), kVersionEncoded, GetHardwareConcurrency() >= 1 ? "oui" : "non");
	// [/extrait]
	return 0;
}
