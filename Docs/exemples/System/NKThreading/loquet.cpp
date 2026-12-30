/**
 * @file loquet.cpp
 * @brief Exemple de la documentation (NKThreading) : NkLatch, d'après les fragments de Synchronization/NkLatch.h
 *        (a_compiler/NkLatch.md) rendus compilables : initialisation de services, coup de départ, agrégation, décompte par
 *        lots, délai, surveillance, tâches dynamiques sur un NkThreadPool, bonnes pratiques, vérifications, loquet
 *        instrumenté.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à loquet.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkLatch.h"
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

// [extrait:initialisation]
// Quatre services s'initialisent en parallèle ; le fil principal attend les quatre CountDown().
nk_uint32 InitialisationParallele() {
	constexpr nk_uint32 NOMBRE_DE_SERVICES = 4;
	NkLatch loquetInit(NOMBRE_DE_SERVICES); // attendre 4 initialisations
	NkAtomic<nk_uint32> prets{0};
	NkVector<NkThread> travailleurs;
	for (nk_uint32 i = 0; i < NOMBRE_DE_SERVICES; ++i) {
		travailleurs.PushBack(NkThread([&loquetInit, &prets](void *) {
			prets.FetchAdd(1);      // travail d'initialisation
			loquetInit.CountDown(); // signale la complétion
		}));
	}
	(void)loquetInit.Wait(); // bloque jusqu'à ce que CountDown() ait été appelé 4 fois
	const nk_uint32 vusPrets = prets.Load(); // tous les services sont prêts : l'application peut démarrer
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return vusPrets;
}
// [/extrait]

// [extrait:depart]
// Un coup de départ : un loquet à 1 ; les fils attendent, un seul CountDown() les libère tous.
nk_uint32 DepartSynchronise() {
	NkLatch loquetDepart(1);
	NkAtomic<nk_uint32> partis{0};
	NkVector<NkThread> travailleurs;
	for (nk_int32 i = 0; i < 4; ++i) {
		travailleurs.PushBack(NkThread([&loquetDepart, &partis](void *) {
			(void)loquetDepart.Wait(); // attend le signal de départ
			partis.FetchAdd(1);        // démarrage simultané
		}));
	}
	// préparations dans le fil principal...
	loquetDepart.CountDown(); // compteur à zéro : tous les fils repartent
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return partis.Load();
}
// [/extrait]

// [extrait:agregation]
// Des résultats partiels agrégés après la complétion de tous les morceaux.
nk_int32 AgregationParallele() {
	constexpr nk_uint32 NOMBRE_DE_MORCEAUX = 8;
	NkVector<nk_int32> resultatsPartiels;
	for (nk_uint32 i = 0; i < NOMBRE_DE_MORCEAUX; ++i) {
		resultatsPartiels.PushBack(0);
	}
	NkLatch loquetFin(NOMBRE_DE_MORCEAUX);
	NkVector<NkThread> travailleurs;
	for (nk_uint32 i = 0; i < NOMBRE_DE_MORCEAUX; ++i) {
		travailleurs.PushBack(NkThread([&resultatsPartiels, &loquetFin, i](void *) {
			resultatsPartiels[i] = static_cast<nk_int32>(i * 10); // traitement indépendant
			loquetFin.CountDown();                                // signale la complétion
		}));
	}
	(void)loquetFin.Wait(); // attend tous les morceaux
	nk_int32 total = 0;
	for (nk_size i = 0; i < resultatsPartiels.Size(); ++i) {
		total += resultatsPartiels[i]; // tous les résultats partiels sont disponibles
	}
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return total;
}
// [/extrait]

// [extrait:lots]
// Un décompte par lots : CountDown(10) signale dix complétions d'un coup.
nk_uint32 CompletionParLots() {
	NkLatch loquet(100); // 100 sous-tâches
	NkAtomic<nk_uint32> vuParLAttenteur{1};
	NkThread traiteur([&loquet](void *) {
		for (nk_int32 lot = 0; lot < 10; ++lot) {
			loquet.CountDown(10); // 10 complétions d'un coup
		}
	});
	NkThread attenteur([&loquet, &vuParLAttenteur](void *) {
		(void)loquet.Wait(); // attend les 100 signaux
		vuParLAttenteur.Store(loquet.GetCount());
	});
	traiteur.Join();
	attenteur.Join();
	return vuParLAttenteur.Load();
}
// [/extrait]

// [extrait:delai]
// Attendre avec un délai : Wait(délai) rend faux si le loquet n'est pas prêt à temps. Le fragment journalisait par
// NK_LOG_WARNING (inexistant) : la fonction rend le nombre d'unités restantes.
bool AttendreLaFin(NkLatch &loquet, nk_int32 delaiMs, nk_uint32 &restantes) {
	if (loquet.Wait(delaiMs)) {
		restantes = 0;
		return true; // complétion dans le délai
	}
	restantes = loquet.GetCount(); // délai écoulé : gérer l'erreur ou un repli
	return false;
}
// [/extrait]

// [extrait:surveillance]
// Surveillance par GetCount() et IsReady() (le fragment dormait une seconde et journalisait).
nk_uint32 SurveillerLoquet(NkLatch &loquet, nk_uint32 &lectures) {
	nk_uint32 dernierRestant = loquet.GetCount();
	while (!loquet.IsReady()) {
		dernierRestant = loquet.GetCount();
		++lectures;
		Pause(1);
	}
	return dernierRestant;
}
// [/extrait]

// [extrait:taches_dynamiques]
// Des tâches soumises à un NkThreadPool, attendues par un loquet dont le compte est connu à l'avance. Le fragment
// créait un loquet à 0 (Wait() rend aussitôt) puis le corrigeait lui-même dans un commentaire : seule la forme
// corrigée est compilée.
nk_uint32 TachesDynamiques(nk_uint32 nombreDeTaches) {
	NkThreadPool pool(8);
	NkLatch loquetConnu(nombreDeTaches); // connaître le nombre à l'avance
	NkAtomic<nk_uint32> traitees{0};
	for (nk_uint32 i = 0; i < nombreDeTaches; ++i) {
		pool.Enqueue([&loquetConnu, &traitees]() {
			traitees.FetchAdd(1);
			loquetConnu.CountDown(); // signale la complétion
		});
	}
	(void)loquetConnu.Wait(); // attend la complétion connue
	const nk_uint32 resultat = traitees.Load();
	pool.Shutdown();
	return resultat;
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : le nombre exact de signaux attendus ; sondage non bloquant par IsReady() ; Wait() avec délai.
// Mauvais : un loquet à 0 (Wait() rend aussitôt, aucune synchronisation).
nk_int32 gElementsTraites = 0;

void TraiterEtSignaler(NkLatch &loquet, nk_int32 element) {
	gElementsTraites += element; // le traitement de l'élément
	loquet.CountDown();          // signal explicite : exactement une fois par élément
}

bool AttenteSure(NkLatch &loquet, nk_int32 delaiMaxMs) {
	return loquet.Wait(delaiMaxMs); // rend faux en cas de délai écoulé
}

nk_uint32 SondageNonBloquant(NkLatch &loquet) {
	nk_uint32 tours = 0;
	while (!loquet.IsReady()) {
		++tours; // travail utile pendant l'attente
		Pause(1);
	}
	return tours;
}
// [/extrait]

// [extrait:instrumente]
// Un loquet qui compte ses appels (le fragment journalisait avec NK_LOG_DEBUG). CountDown() et Wait() ne sont pas
// virtuels : l'enveloppe les cache et ne compte que les appels faits sur elle.
NkAtomic<nk_uint32> gDecomptes{0};
NkAtomic<nk_uint32> gAttentes{0};

class LoquetInstrumente : public NkLatch {
	public:
		explicit LoquetInstrumente(nk_uint32 comptageInitial, const char *nom = nullptr) : NkLatch(comptageInitial), mNom(nom != nullptr ? nom : "Sans nom") {}
		void CountDown(nk_uint32 compte = 1) noexcept {
			gDecomptes.FetchAdd(compte);
			NkLatch::CountDown(compte);
		}
		[[nodiscard]] nk_bool Wait(nk_int32 delaiMs = -1) noexcept {
			gAttentes.FetchAdd(1);
			return NkLatch::Wait(delaiMs);
		}
		const char *Nom() const {
			return mNom;
		}

	private:
		const char *mNom;
};
// [/extrait]

int main() {
	// [extrait:initialisation_usage]
	NkPrintln("services initialisés quand Wait() rend la main : {}", InitialisationParallele());
	// [/extrait]

	// [extrait:depart_usage]
	NkPrintln("fils partis après le coup de départ : {}", DepartSynchronise());
	// [/extrait]

	// [extrait:agregation_usage]
	NkPrintln("somme des 8 résultats partiels : {}", AgregationParallele());
	// [/extrait]

	// [extrait:lots_usage]
	NkPrintln("unités restantes quand l'attenteur reprend : {}", CompletionParLots());
	// [/extrait]

	// [extrait:delai_usage]
	NkLatch loquetLent(5);
	nk_uint32 restantes = 0;
	const bool aTemps = AttendreLaFin(loquetLent, 20, restantes);
	NkPrintln("loquet à 5 sans signal, délai 20 ms : {}, {} unités restantes", aTemps ? "complet" : "délai écoulé", restantes);
	loquetLent.CountDown(5);
	const bool apres = AttendreLaFin(loquetLent, 20, restantes);
	NkPrintln("après CountDown(5) : {}, {} unités restantes", apres ? "complet" : "délai écoulé", restantes);
	// [/extrait]

	// [extrait:surveillance_usage]
	NkLatch loquetSurveille(3);
	nk_uint32 lectures = 0;
	NkThread decompteur([&loquetSurveille](void *) {
		for (nk_int32 i = 0; i < 3; ++i) {
			Pause(5);
			loquetSurveille.CountDown();
		}
	});
	const nk_uint32 dernier = SurveillerLoquet(loquetSurveille, lectures);
	decompteur.Join();
	NkPrintln("surveillance : dernier compte lu entre 1 et 3 : {}, loquet prêt : {}", (dernier >= 1 && dernier <= 3) ? "oui" : "non", loquetSurveille.IsReady() ? "oui" : "non");
	// [/extrait]

	// [extrait:taches_dynamiques_usage]
	NkPrintln("tâches traitées quand le loquet de 100 est prêt : {}", TachesDynamiques(100));
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkLatch loquetCinq(5);
	for (nk_int32 i = 1; i <= 5; ++i) {
		TraiterEtSignaler(loquetCinq, i);
	}
	NkLatch loquetZero(0);
	NkLatch loquetDix(10);
	for (nk_int32 i = 0; i < 5; ++i) {
		loquetDix.CountDown(); // seulement 5 signaux sur 10
	}
	const bool zeroRetourne = AttenteSure(loquetZero, 20);
	const bool dixRetourne = AttenteSure(loquetDix, 20);
	NkLatch loquetPret(2);
	NkThread signalAsynchrone([&loquetPret](void *) {
		Pause(5);
		loquetPret.CountDown(2);
	});
	(void)SondageNonBloquant(loquetPret);
	signalAsynchrone.Join();
	NkPrintln("5 éléments traités (somme {}), prêt : {} ; loquet à 0 : Wait {} ; loquet à 10 avec 5 signaux : Wait {} ; sondage terminé : {}", gElementsTraites, loquetCinq.IsReady() ? "oui" : "non", zeroRetourne ? "rend aussitôt" : "attend", dixRetourne ? "rend" : "délai écoulé", loquetPret.IsReady() ? "oui" : "non");
	// [/extrait]

	// [extrait:verifications_usage]
	// Les quatre tests de la page, devenus des vérifications affichées.
	{
		NkLatch loquet(4);
		NkAtomic<nk_uint32> signales{0};
		NkVector<NkThread> signaleurs;
		for (nk_uint32 i = 0; i < 4; ++i) {
			signaleurs.PushBack(NkThread([&loquet, &signales](void *) {
				signales.FetchAdd(1);
				loquet.CountDown();
			}));
		}
		NkThread attenteur([&loquet](void *) { (void)loquet.Wait(); });
		for (nk_size i = 0; i < signaleurs.Size(); ++i) {
			signaleurs[i].Join();
		}
		attenteur.Join();
		NkPrintln("comptage et attente : {} signalés, prêt {}, compte {}", signales.Load(), loquet.IsReady() ? "oui" : "non", loquet.GetCount());
	}
	{
		NkLatch loquet(10);
		loquet.CountDown(3);
		const nk_uint32 apresTrois = loquet.GetCount();
		loquet.CountDown(5);
		const nk_uint32 apresCinq = loquet.GetCount();
		loquet.CountDown(3); // dépasse : borné à 0
		NkPrintln("par lots : restent {} puis {} puis {}, prêt {}", apresTrois, apresCinq, loquet.GetCount(), loquet.IsReady() ? "oui" : "non");
	}
	{
		NkLatch loquet(1); // aucun CountDown()
		const bool resultat = loquet.Wait(50);
		NkPrintln("délai de 50 ms sans CountDown : {}", resultat ? "complet" : "délai écoulé (faux)");
	}
	{
		NkLatch loquet(3);
		NkAtomic<nk_uint32> revenus{0};
		NkVector<NkThread> attenteurs;
		for (nk_int32 i = 0; i < 5; ++i) {
			attenteurs.PushBack(NkThread([&loquet, &revenus](void *) {
				(void)loquet.Wait();
				revenus.FetchAdd(1);
			}));
		}
		NkVector<NkThread> signaleurs;
		for (nk_int32 i = 0; i < 3; ++i) {
			signaleurs.PushBack(NkThread([&loquet](void *) { loquet.CountDown(); }));
		}
		for (nk_size i = 0; i < signaleurs.Size(); ++i) {
			signaleurs[i].Join();
		}
		for (nk_size i = 0; i < attenteurs.Size(); ++i) {
			attenteurs[i].Join();
		}
		NkPrintln("5 attenteurs, 3 signaleurs : {} revenus, prêt {}", revenus.Load(), loquet.IsReady() ? "oui" : "non");
	}
	// [/extrait]

	// [extrait:instrumente_usage]
	LoquetInstrumente instrumente(2, "InitServices");
	NkThread signaleur([&instrumente](void *) {
		instrumente.CountDown();
		instrumente.CountDown();
	});
	const bool fini = instrumente.Wait(2000);
	signaleur.Join();
	NkPrintln("loquet « {} » : prêt {}, {} décomptes, {} attente(s)", instrumente.Nom(), fini ? "oui" : "non", gDecomptes.Load(), gAttentes.Load());
	// [/extrait]
	return 0;
}
