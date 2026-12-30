/**
 * @file groupe_fils.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThreadPool, d'après les fragments de NkThreadPool.h
 *        (a_compiler/NkThreadPool.md) rendus compilables : usage de base, ParallelFor, pipeline, pool global, priorité et
 *        affinité, métriques, tâches sans exception, MapReduce, bonnes pratiques, futur, vérifications, pool instrumenté.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à groupe_fils.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkFuture.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:basique]
// Exemple 1 : soumettre des tâches indépendantes, puis Join() attend la fin de toutes.
nk_int32 UsageBasique() {
	NkAtomic<nk_int32> somme(0);
	NkThreadPool pool(4);
	for (nk_int32 i = 0; i < 100; ++i) {
		pool.Enqueue([i, &somme]() { somme.FetchAdd(i); }); // exécuté par un travailleur disponible
	}
	pool.Join();
	pool.Shutdown(); // explicite (le destructeur le fait aussi)
	return somme.Load();
}
// [/extrait]

// [extrait:parallele]
// Exemple 2 : ParallelFor sur un tableau (chaque indice écrit sa propre case).
nk_float32 TraitementParallele() {
	NkThreadPool pool;
	NkVector<nk_float32> donnees;
	for (nk_int32 i = 0; i < 10000; ++i) {
		donnees.PushBack(0.0f);
	}
	pool.ParallelFor(donnees.Size(), [&donnees](nk_size idx) {
		donnees[idx] = static_cast<nk_float32>(idx) * 0.5f;
	}, 100); // paquets de 100 éléments
	pool.Join(); // ParallelFor ne bloque pas : on attend avant de lire
	nk_float32 total = 0.0f;
	for (nk_size i = 0; i < donnees.Size(); ++i) {
		total += donnees[i];
	}
	return total;
}
// [/extrait]

// [extrait:pipeline]
// Exemple 3 : trois étapes enchaînées dans le même pool (lecture, transformation, écriture).
class ChaineDeTraitement {
	public:
		explicit ChaineDeTraitement(nk_uint32 travailleurs) : mPool(travailleurs) {}
		void Soumettre(nk_int32 brut) {
			mPool.Enqueue([this, brut]() {
				const nk_int32 analyse = brut + 1; // étape 1 : analyse
				mPool.Enqueue([this, analyse]() {
					const nk_int32 transforme = analyse * 2; // étape 2 : transformation
					mPool.Enqueue([this, transforme]() {
						mSortie.FetchAdd(transforme); // étape 3 : écriture
					});
				});
			});
		}
		void AttendreLaFin() { mPool.Join(); }
		nk_int32 Sortie() const { return mSortie.Load(); }

	private:
		NkThreadPool mPool;
		NkAtomic<nk_int32> mSortie{0};
};
// [/extrait]

// [extrait:global]
// Exemple 4 : le pool global, sans gestion du cycle de vie.
nk_int32 TacheRapide() {
	static NkAtomic<nk_int32> faite(0);
	NkThreadPool &pool = NkThreadPool::GetGlobal();
	pool.Enqueue([]() { faite.FetchAdd(1); }); // lancer et oublier
	pool.Join();
	return faite.Load();
}
// [/extrait]

// [extrait:priorite]
// Exemple 5 : priorité et affinité sont des enveloppes de Enqueue (aucun ordonnancement réel pour l'instant).
nk_int32 PrioriteEtAffinite() {
	NkAtomic<nk_int32> executees(0);
	NkThreadPool pool(8);
	pool.EnqueuePriority([&executees]() { executees.FetchAdd(1); }, +2);
	pool.EnqueueAffinity([&executees]() { executees.FetchAdd(1); }, 3);
	pool.Join();
	return executees.Load();
}
// [/extrait]

// [extrait:metriques]
// Exemple 6 : métriques du pool.
void SurveillerLePool(NkThreadPool &pool) {
	const nk_uint32 travailleurs = pool.GetNumWorkers();
	const nk_size enAttente = pool.GetQueueSize();
	const nk_uint64 terminees = pool.GetTasksCompleted();
	NkPrintln("pool : {} travailleurs, {} en attente, {} terminées", travailleurs, static_cast<nk_uint64>(enAttente), terminees);
}
// [/extrait]

// [extrait:erreurs]
// Exemple 7 : pas d'exception dans NKThreading ; une tâche rend son échec par un code, lu après Join().
nk_int32 OperationRisquee(nk_int32 valeur) {
	return valeur % 7 == 0 ? -1 : valeur;
}
nk_int32 SoumissionSure() {
	NkAtomic<nk_int32> echecs(0);
	NkThreadPool pool(4);
	for (nk_int32 i = 1; i <= 50; ++i) {
		pool.Enqueue([i, &echecs]() {
			if (OperationRisquee(i) < 0) {
				echecs.FetchAdd(1); // consigné par une opération atomique : le travailleur ne s'arrête pas
			}
		});
	}
	pool.Join();
	return echecs.Load();
}
// [/extrait]

// [extrait:mapreduce]
// Exemple 8 : MapReduce simplifié. Join() remplace l'attente active du fragment.
template <typename Entree, typename Sortie, typename Carte, typename Reduction>
Sortie CarteReduction(NkThreadPool &pool, const NkVector<Entree> &entrees, Carte carte, Reduction reduction, Sortie initial) {
	NkVector<Sortie> partiels;
	for (nk_size i = 0; i < entrees.Size(); ++i) {
		partiels.PushBack(initial);
	}
	pool.ParallelFor(entrees.Size(), [&](nk_size idx) { partiels[idx] = carte(entrees[idx]); }); // phase Map
	pool.Join(); // fin de la phase Map
	Sortie resultat = initial; // phase Reduce, séquentielle
	for (nk_size i = 0; i < partiels.Size(); ++i) {
		resultat = reduction(resultat, partiels[i]);
	}
	return resultat;
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Exemple 9 : bonnes pratiques. Un grain adapté, une fonction sans état partagé non protégé, Join() avant la lecture.
nk_int32 GrainAdapte(NkThreadPool &pool, NkVector<nk_int32> &donnees, nk_size grain) {
	pool.ParallelFor(donnees.Size(), [&donnees](nk_size i) { donnees[i] = static_cast<nk_int32>(i) * 2; }, grain);
	pool.Join();
	nk_int32 total = 0;
	for (nk_size i = 0; i < donnees.Size(); ++i) {
		total += donnees[i];
	}
	return total;
}
// Le fragment « mauvais » incrémentait un compteur statique nu : course de données. Version correcte, atomique.
nk_int32 ParalleliserSansCourse(NkThreadPool &pool, nk_size nombre) {
	NkAtomic<nk_int32> compteur(0);
	pool.ParallelFor(nombre, [&compteur](nk_size) { compteur.FetchAdd(1); });
	pool.Join();
	return compteur.Load();
}
// [/extrait]

// [extrait:futur]
// Exemple 10 : un futur par tâche. La promesse est partagée avec le travailleur par un NkSharedPtr.
template <typename Resultat, typename Tache>
NkFuture<Resultat> SoumettreAsynchrone(NkThreadPool &pool, Tache tache) {
	auto promesse = memory::NkMakeShared<NkPromise<Resultat>>();
	NkFuture<Resultat> futur = promesse->GetFuture();
	pool.Enqueue([promesse, tache]() mutable { promesse->SetValue(tache()); });
	return futur;
}
// [/extrait]

// [extrait:instrumente]
// Exemple 13 : enveloppe instrumentée. Enqueue et Join ne sont pas virtuels : l'enveloppe les MASQUE, seuls les appels
// faits sur le type DebugThreadPool sont tracés.
class PoolDeTrace : public NkThreadPool {
	public:
		using NkThreadPool::NkThreadPool; // hérite des constructeurs
		void Enqueue(NkTask tache) noexcept {
			mAppels.FetchAdd(1);
			NkThreadPool::Enqueue(traits::NkMove(tache));
		}
		void Join() noexcept {
			NkThreadPool::Join();
			mJoints.FetchAdd(1);
		}
		nk_int32 Appels() const { return mAppels.Load(); }
		nk_int32 Joints() const { return mJoints.Load(); }

	private:
		NkAtomic<nk_int32> mAppels{0};
		NkAtomic<nk_int32> mJoints{0};
};
// [/extrait]

int main() {
	// [extrait:basique_usage]
	NkPrintln("basique : somme de 0 à 99 = {}", UsageBasique());
	// [/extrait]

	// [extrait:parallele_usage]
	NkPrintln("ParallelFor : total = {}", TraitementParallele());
	// [/extrait]

	// [extrait:pipeline_usage]
	{
		ChaineDeTraitement chaine(4);
		for (nk_int32 i = 0; i < 20; ++i) {
			chaine.Soumettre(i);
		}
		chaine.AttendreLaFin();
		NkPrintln("pipeline : sortie = {}", chaine.Sortie());
	}
	// [/extrait]

	// [extrait:global_usage]
	NkPrintln("pool global : tâches faites = {}", TacheRapide());
	// [/extrait]

	// [extrait:priorite_usage]
	NkPrintln("priorité et affinité : tâches exécutées = {}", PrioriteEtAffinite());
	// [/extrait]

	// [extrait:metriques_usage]
	{
		NkThreadPool pool(3);
		for (nk_int32 i = 0; i < 40; ++i) {
			pool.Enqueue([]() {});
		}
		pool.Join();
		SurveillerLePool(pool);
	}
	// [/extrait]

	// [extrait:erreurs_usage]
	NkPrintln("gestion d'erreur : {} échecs consignés sur 50 tâches", SoumissionSure());
	// [/extrait]

	// [extrait:mapreduce_usage]
	{
		NkThreadPool pool(4);
		NkVector<nk_int32> nombres;
		for (nk_int32 i = 1; i <= 100; ++i) {
			nombres.PushBack(i);
		}
		const nk_int32 sommeDesCarres = CarteReduction<nk_int32, nk_int32>(pool, nombres,
			[](nk_int32 x) { return x * x; }, [](nk_int32 a, nk_int32 b) { return a + b; }, 0);
		NkPrintln("MapReduce : somme des carrés de 1 à 100 = {}", sommeDesCarres);
	}
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	{
		NkThreadPool pool(4);
		NkVector<nk_int32> petit;
		NkVector<nk_int32> grand;
		for (nk_int32 i = 0; i < 2000; ++i) {
			petit.PushBack(0);
			grand.PushBack(0);
		}
		const nk_int32 avecGrain = GrainAdapte(pool, petit, 256);
		const nk_int32 grainUn = GrainAdapte(pool, grand, 1); // correct mais coûteux : 2000 tâches
		NkPrintln("grain 256 : {}, grain 1 : {}, compteur atomique : {}", avecGrain, grainUn, ParalleliserSansCourse(pool, 1000));
	}
	// [/extrait]

	// [extrait:futur_usage]
	{
		NkThreadPool pool(2);
		NkFuture<nk_int32> futur = SoumettreAsynchrone<nk_int32>(pool, []() { return 6 * 7; });
		NkPrintln("futur : résultat = {}", futur.Get());
		pool.Join();
	}
	// [/extrait]

	// [extrait:verifications_usage]
	// Vérifications des fragments de test.
	{
		NkThreadPool pool(4);
		NkAtomic<nk_int32> compteur(0);
		for (nk_int32 i = 0; i < 100; ++i) {
			pool.Enqueue([&compteur]() { compteur.FetchAdd(1); });
		}
		pool.Join();
		NkVector<nk_int32> donnees;
		for (nk_int32 i = 0; i < 1000; ++i) {
			donnees.PushBack(0);
		}
		pool.ParallelFor(donnees.Size(), [&donnees](nk_size idx) { donnees[idx] = static_cast<nk_int32>(idx); }, 100);
		pool.Join();
		bool toutBon = true;
		for (nk_size i = 0; i < donnees.Size(); ++i) {
			toutBon = toutBon && donnees[i] == static_cast<nk_int32>(i);
		}
		NkPrintln("Enqueue puis Join : {} tâches ; ParallelFor correct : {}", compteur.Load(), toutBon ? "oui" : "non");
	}
	{
		NkThreadPool pool(2);
		NkAtomic<nk_int32> apres(0);
		pool.Shutdown();
		pool.Enqueue([&apres]() { apres.Store(1); }); // après Shutdown : ignorée
		pool.Join();
		NkPrintln("tâche soumise après Shutdown exécutée : {}", apres.Load() == 1 ? "oui" : "non");
	}
	{
		NkAtomic<nk_int32> appels(0);
		NkVector<NkThread> fils;
		for (nk_int32 i = 0; i < 10; ++i) {
			fils.PushBack(NkThread([&appels](void *) {
				NkThreadPool::GetGlobal().Enqueue([&appels]() { appels.FetchAdd(1); });
			}));
		}
		for (nk_size i = 0; i < fils.Size(); ++i) {
			fils[i].Join();
		}
		NkThreadPool::GetGlobal().Join();
		NkPrintln("GetGlobal depuis 10 fils : {} tâches exécutées", appels.Load());
	}
	// [/extrait]

	// [extrait:instrumente_usage]
	{
		PoolDeTrace pool(2);
		pool.Enqueue([]() {});
		pool.Enqueue([]() {});
		pool.Join();
		NkPrintln("pool instrumenté : {} Enqueue, {} Join tracés", pool.Appels(), pool.Joints());
	}
	// [/extrait]
	return 0;
}
