/**
 * @file barriere.cpp
 * @brief Exemple de la documentation (NKThreading) : NkBarrier, d'après les fragments de Synchronization/NkBarrier.h
 *        (a_compiler/NkBarrier.md) rendus compilables : synchronisation de phase, dernier arrivé qui agrège, départ
 *        simultané, Reset, pipeline, bonnes pratiques, barrière sur un NkThreadPool, vérifications, barrière instrumentée.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à barriere.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkBarrier.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// Une pause courte : attendre un sémaphore jamais libéré (NKThreading n'a pas de fonction de sommeil).
void Pause(nk_uint32 millisecondes) {
	NkSemaphore jamais(0);
	(void)jamais.TryAcquireFor(millisecondes);
}

// [extrait:simulation]
// Deux synchronisations par pas : après le calcul local, puis après l'échange des bordures. Les données sont des
// cases d'un tableau : une case par fil.
nk_int32 SimulationParallele(nk_uint32 nombreDeFils, nk_uint32 pas) {
	NkBarrier barriere(nombreDeFils);
	NkVector<nk_int32> locales; // phase 1 : résultat local
	NkVector<nk_int32> voisines; // phase 2 : donnée échangée
	for (nk_uint32 i = 0; i < nombreDeFils; ++i) {
		locales.PushBack(0);
		voisines.PushBack(0);
	}
	NkVector<NkThread> travailleurs;
	for (nk_uint32 i = 0; i < nombreDeFils; ++i) {
		travailleurs.PushBack(NkThread([&barriere, &locales, &voisines, i, nombreDeFils, pas](void *) {
			for (nk_uint32 etape = 0; etape < pas; ++etape) {
				locales[i] = static_cast<nk_int32>(i + etape); // calcul local
				(void)barriere.Wait();                          // avant d'échanger les bordures
				voisines[i] = locales[(i + 1) % nombreDeFils];  // échange avec le voisin
				(void)barriere.Wait();                          // avant l'itération suivante
			}
		}));
	}
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	nk_int32 somme = 0;
	for (nk_size i = 0; i < voisines.Size(); ++i) {
		somme += voisines[i];
	}
	return somme;
}
// [/extrait]

// [extrait:reduction]
// Le dernier arrivé agrège ; une seconde barrière garantit que tous voient le résultat. Le fragment utilisait un
// std::atomic<double> : ici un entier, dans un NkAtomic.
nk_int64 ReductionParallele(nk_uint32 nombreDeFils, nk_uint32 &dernierSynchro) {
	NkBarrier barriere(nombreDeFils);
	NkAtomic<nk_int64> sommeGlobale{0};
	NkAtomic<nk_uint32> nombreDeDerniers{0};
	NkVector<nk_int64> sommesLocales;
	for (nk_uint32 i = 0; i < nombreDeFils; ++i) {
		sommesLocales.PushBack(0);
	}
	NkVector<nk_int64> vues;
	for (nk_uint32 i = 0; i < nombreDeFils; ++i) {
		vues.PushBack(0);
	}
	NkVector<NkThread> travailleurs;
	for (nk_uint32 i = 0; i < nombreDeFils; ++i) {
		travailleurs.PushBack(NkThread([&barriere, &sommesLocales, &sommeGlobale, &nombreDeDerniers, &vues, i, nombreDeFils](void *) {
			sommesLocales[i] = static_cast<nk_int64>((i + 1) * (i + 1)); // calcul local
			const bool estDernier = barriere.Wait();                      // avant l'agrégation
			if (estDernier) {
				nk_int64 total = 0;
				for (nk_uint32 j = 0; j < nombreDeFils; ++j) {
					total += sommesLocales[j];
				}
				sommeGlobale.Store(total);
				nombreDeDerniers.FetchAdd(1);
			}
			(void)barriere.Wait();           // après l'agrégation
			vues[i] = sommeGlobale.Load();   // tous peuvent maintenant lire la somme
		}));
	}
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	nk_int64 toutesEgales = vues[0];
	for (nk_size i = 1; i < vues.Size(); ++i) {
		if (vues[i] != toutesEgales) {
			toutesEgales = -1;
		}
	}
	dernierSynchro = nombreDeDerniers.Load();
	return toutesEgales;
}
// [/extrait]

// [extrait:depart_simultane]
// Une barrière de lancement : les travailleurs attendent le « GO » du fil principal (le +1 de la barrière).
nk_uint32 DepartSynchronise(nk_uint32 nombreDeTravailleurs) {
	NkBarrier barriereDepart(nombreDeTravailleurs + 1); // +1 pour le fil principal
	NkAtomic<nk_uint32> demarres{0};
	NkAtomic<nk_uint32> avantLeGo{0};
	NkVector<NkThread> travailleurs;
	for (nk_uint32 i = 0; i < nombreDeTravailleurs; ++i) {
		travailleurs.PushBack(NkThread([&barriereDepart, &demarres, &avantLeGo](void *) {
			avantLeGo.FetchAdd(demarres.Load() > 0 ? 1u : 0u); // aucun travailleur ne démarre avant le GO
			(void)barriereDepart.Wait();                       // attend le signal du fil principal
			demarres.FetchAdd(1);                              // démarrage simultané
		}));
	}
	// préparations dans le fil principal...
	(void)barriereDepart.Wait(); // signal de départ : le dernier arrivé est le fil principal
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return demarres.Load() + avantLeGo.Load() * 1000;
}
// [/extrait]

// [extrait:reset]
// Reset force la sortie de tous les fils en attente. Le fragment appelait Reset() une seule fois, ce qui laisse un
// fil qui n'est pas encore arrivé à Wait() bloqué pour de bon : l'exemple répète Reset() jusqu'à ce que tous les
// autres fils soient partis.
nk_uint32 AbandonParReset() {
	NkBarrier barriere(4);
	NkAtomic<nk_bool> abandon{false};
	NkAtomic<nk_uint32> restants{3};
	NkVector<NkThread> travailleurs;
	for (nk_int32 i = 0; i < 4; ++i) {
		travailleurs.PushBack(NkThread([&barriere, &abandon, &restants, i](void *) {
			if (i == 0) {
				abandon.Store(true); // ce fil détecte la condition d'arrêt
				while (restants.Load() > 0) {
					barriere.Reset(); // force la sortie de tous les fils en attente
					Pause(1);
				}
				return;
			}
			while (!abandon.Load()) {
				// travail d'un pas...
				Pause(1);
			}
			(void)barriere.Wait(); // attend, ou est libéré par un Reset()
			restants.FetchSub(1);
		}));
	}
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return restants.Load();
}
// [/extrait]

// [extrait:pipeline]
// Un pipeline : une barrière entre deux étages consécutifs. NkBarrier ne se copie ni ne se déplace : le fragment
// l'empilait dans un std::vector par emplace_back ; ici, un NkVector de pointeurs vers des barrières allouées.
template <typename TDonnee> class PipelineParallele {
	public:
		PipelineParallele(nk_uint32 nombreDEtages, nk_uint32 fisParEtage) : mNombreDEtages(nombreDEtages) {
			for (nk_uint32 i = 0; i + 1 < nombreDEtages; ++i) { // une barrière par transition entre étages
				mBarrieres.PushBack(new NkBarrier(fisParEtage));
			}
		}
		~PipelineParallele() {
			for (nk_size i = 0; i < mBarrieres.Size(); ++i) {
				delete mBarrieres[i];
			}
		}
		PipelineParallele(const PipelineParallele &) = delete;
		PipelineParallele &operator=(const PipelineParallele &) = delete;

		template <typename TTraitement> void ExecuterEtage(nk_uint32 etage, TTraitement &&traitement) {
			TDonnee donnee{};
			for (nk_uint32 iteration = 0; iteration < mNombreDIterations; ++iteration) {
				traitement(donnee); // traitement de l'étage courant
				if (etage + 1 < mNombreDEtages) {
					(void)mBarrieres[etage]->Wait(); // synchroniser avant de passer à l'étage suivant
				}
			}
		}

	private:
		nk_uint32 mNombreDEtages;
		nk_uint32 mNombreDIterations = 5;
		NkVector<NkBarrier *> mBarrieres;
};
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : le même nombre d'appels à Wait() par fil. Bon : le retour « dernier » pour une action coordonnée.
nk_int32 gPhase1 = 0;
nk_int32 gPhase2 = 0;
nk_int32 gAgregations = 0;

void BonUsageBarriere(NkBarrier &barriere) {
	++gPhase1;                // phase 1 (un seul fil dans cet appel de démonstration)
	(void)barriere.Wait();    // tous les fils appellent Wait() ici
	++gPhase2;                // phase 2
	(void)barriere.Wait();    // et encore une fois, tous
}

void SynchroCoordonnee(NkBarrier &barriere, NkAtomic<nk_int32> &agregations, NkAtomic<nk_int32> &apres) {
	const bool estDernier = barriere.Wait();
	if (estDernier) {
		agregations.FetchAdd(1); // seul le dernier fil exécute cette action
	}
	apres.FetchAdd(1); // tous les fils reprennent ici après la synchronisation
}
// [/extrait]

// [extrait:pool]
// Une barrière sur un NkThreadPool : un pool de 8 fils, 8 tâches qui avancent de concert. NkThreadPool n'a pas de
// Join() : Shutdown() exécute les tâches restantes puis arrête le pool.
nk_uint32 BarriereSurPool() {
	NkThreadPool pool(8);
	NkBarrier barriere(8);
	NkAtomic<nk_uint32> iteration{0};
	NkAtomic<nk_uint32> tachesFinies{0};
	constexpr nk_uint32 MAX_ITERATIONS = 20;
	for (nk_uint32 i = 0; i < 8; ++i) {
		pool.Enqueue([&barriere, &iteration, &tachesFinies]() {
			for (nk_uint32 tour = 0; tour < MAX_ITERATIONS; ++tour) {
				const bool estDernier = barriere.Wait(); // avant d'incrémenter l'itération globale
				if (estDernier) {
					iteration.FetchAdd(1);
				}
				(void)barriere.Wait(); // après l'incrément : tous voient la nouvelle valeur
			}
			tachesFinies.FetchAdd(1);
		});
	}
	pool.Shutdown();
	return iteration.Load() * 100 + tachesFinies.Load();
}
// [/extrait]

// [extrait:instrumentee]
// Une barrière qui compte ses entrées et sorties (le fragment journalisait avec NK_LOG_DEBUG). Wait() n'est pas
// virtuel : l'enveloppe le cache et ne compte que les appels faits sur elle.
NkAtomic<nk_uint32> gEntrees{0};
NkAtomic<nk_uint32> gSorties{0};

class BarriereInstrumentee : public NkBarrier {
	public:
		explicit BarriereInstrumentee(nk_uint32 nombreDeFils, const char *nom = nullptr) : NkBarrier(nombreDeFils), mNom(nom != nullptr ? nom : "Sans nom") {}
		[[nodiscard]] nk_bool Wait() noexcept {
			gEntrees.FetchAdd(1);
			const nk_bool estDernier = NkBarrier::Wait();
			gSorties.FetchAdd(1);
			return estDernier;
		}
		const char *Nom() const {
			return mNom;
		}

	private:
		const char *mNom;
};
// [/extrait]

int main() {
	// [extrait:simulation_usage]
	NkPrintln("simulation de 4 fils sur 10 pas : somme finale {}", SimulationParallele(4, 10));
	// [/extrait]

	// [extrait:reduction_usage]
	nk_uint32 nombreDeDerniers = 0;
	const nk_int64 somme = ReductionParallele(8, nombreDeDerniers);
	NkPrintln("réduction sur 8 fils : somme {} vue de la même façon par tous, un seul dernier arrivé : {}", somme, nombreDeDerniers == 1 ? "oui" : "non");
	// [/extrait]

	// [extrait:depart_simultane_usage]
	const nk_uint32 resultatDepart = DepartSynchronise(4);
	NkPrintln("4 travailleurs partis ensemble : {}, démarrés avant le GO : {}", resultatDepart % 1000, resultatDepart / 1000);
	// [/extrait]

	// [extrait:reset_usage]
	NkPrintln("après le Reset répété, fils encore bloqués : {}", AbandonParReset());
	// [/extrait]

	// [extrait:pipeline_usage]
	PipelineParallele<nk_int32> pipeline(3, 2);
	NkAtomic<nk_int32> traites{0};
	NkVector<NkThread> etages;
	for (nk_uint32 etage = 0; etage < 3; ++etage) {
		for (nk_uint32 f = 0; f < 2; ++f) {
			etages.PushBack(NkThread([&pipeline, &traites, etage](void *) { pipeline.ExecuterEtage(etage, [&traites](nk_int32 &donnee) { donnee += 1; traites.FetchAdd(1); }); }));
		}
	}
	for (nk_size i = 0; i < etages.Size(); ++i) {
		etages[i].Join();
	}
	NkPrintln("pipeline de 3 étages, 2 fils par étage, 5 itérations : {} traitements", traites.Load());
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkBarrier barriereBonne(3);
	NkAtomic<nk_int32> agregations{0};
	NkAtomic<nk_int32> apresSynchro{0};
	NkVector<NkThread> fils;
	for (nk_int32 i = 0; i < 3; ++i) {
		fils.PushBack(NkThread([&barriereBonne, &agregations, &apresSynchro](void *) { SynchroCoordonnee(barriereBonne, agregations, apresSynchro); }));
	}
	for (nk_size i = 0; i < fils.Size(); ++i) {
		fils[i].Join();
	}
	NkBarrier barriereSolo(1);
	BonUsageBarriere(barriereSolo);
	NkPrintln("action du dernier : {} fois, reprises de tous après la synchro : {}, phases d'un fil seul : {} {}", agregations.Load(), apresSynchro.Load(), gPhase1, gPhase2);
	// [/extrait]

	// [extrait:pool_usage]
	const nk_uint32 resultatPool = BarriereSurPool();
	NkPrintln("barrière sur un pool de 8 : {} itérations globales, {} tâches finies", resultatPool / 100, resultatPool % 100);
	// [/extrait]

	// [extrait:verifications_usage]
	// Les trois tests de la page, devenus des vérifications affichées.
	{
		NkBarrier barriere(4);
		NkAtomic<nk_uint32> atteints{0};
		NkAtomic<nk_uint32> premiersTrue{0};
		NkVector<NkThread> travailleurs;
		for (nk_uint32 i = 0; i < 4; ++i) {
			travailleurs.PushBack(NkThread([&barriere, &atteints, &premiersTrue](void *) {
				atteints.FetchAdd(1);
				if (barriere.Wait()) {
					premiersTrue.FetchAdd(1);
				}
			}));
		}
		for (nk_size i = 0; i < travailleurs.Size(); ++i) {
			travailleurs[i].Join();
		}
		NkPrintln("synchronisation de base : {} atteints, {} fil a reçu true", atteints.Load(), premiersTrue.Load());
	}
	{
		NkBarrier barriere(3);
		NkAtomic<nk_uint32> compteursPhase[5] = {};
		NkVector<NkThread> travailleurs;
		for (nk_uint32 t = 0; t < 3; ++t) {
			travailleurs.PushBack(NkThread([&barriere, &compteursPhase](void *) {
				for (nk_uint32 phase = 0; phase < 5; ++phase) {
					Pause(1);
					if (barriere.Wait()) {
						compteursPhase[phase].FetchAdd(1);
					}
					(void)barriere.Wait();
				}
			}));
		}
		for (nk_size i = 0; i < travailleurs.Size(); ++i) {
			travailleurs[i].Join();
		}
		bool unSeulParPhase = true;
		for (nk_uint32 phase = 0; phase < 5; ++phase) {
			if (compteursPhase[phase].Load() != 1u) {
				unSeulParPhase = false;
			}
		}
		NkPrintln("5 phases, 3 fils : un seul dernier arrivé par phase : {}", unSeulParPhase ? "oui" : "non");
	}
	{
		NkBarrier barriere(4);
		NkAtomic<nk_uint32> termines{0};
		NkVector<NkThread> travailleurs;
		for (nk_uint32 i = 0; i < 3; ++i) {
			travailleurs.PushBack(NkThread([&barriere, &termines](void *) {
				(void)barriere.Wait(); // bloque : le quatrième fil manque
				termines.FetchAdd(1);
			}));
		}
		while (termines.Load() < 3) {
			barriere.Reset(); // force la complétion même sans le quatrième fil
			Pause(1);
		}
		for (nk_size i = 0; i < travailleurs.Size(); ++i) {
			travailleurs[i].Join();
		}
		NkPrintln("Reset sans le quatrième fil : {} fils sur 3 ont pu continuer", termines.Load());
	}
	// [/extrait]

	// [extrait:instrumentee_usage]
	BarriereInstrumentee instrumentee(2, "SynchroSimulation");
	NkThread autre([&instrumentee](void *) { (void)instrumentee.Wait(); });
	(void)instrumentee.Wait();
	autre.Join();
	NkPrintln("barrière « {} » : {} entrées, {} sorties", instrumentee.Nom(), gEntrees.Load(), gSorties.Load());
	// [/extrait]
	return 0;
}
