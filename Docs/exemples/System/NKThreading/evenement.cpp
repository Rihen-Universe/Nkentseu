/**
 * @file evenement.cpp
 * @brief Exemple de la documentation (NKThreading) : NkEvent, d'après les fragments de Synchronization/NkEvent.h
 *        (a_compiler/NkEvent.md) rendus compilables : arrêt gracieux (remise à zéro manuelle), passage de relais (remise à
 *        zéro automatique), délai, Pulse, départ synchronisé, combinaison avec NkConditionVariable, bonnes pratiques,
 *        gestionnaire de tâches asynchrones, vérifications, événement instrumenté.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à evenement.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkSemaphore.h"
#include "NKThreading/Synchronization/NkEvent.h"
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

// [extrait:arret]
// Un signal d'arrêt persistant (ManualReset) : tous les fils le voient jusqu'à Reset().
nk_uint32 ArretGracieux() {
	NkEvent evenementArret(true); // ManualReset
	NkAtomic<nk_uint32> nettoyes{0};
	NkVector<NkThread> travailleurs;
	for (nk_int32 i = 0; i < 4; ++i) {
		travailleurs.PushBack(NkThread([&evenementArret, &nettoyes](void *) {
			while (!evenementArret.IsSignaled()) {
				Pause(1); // le travail, avec une vérification périodique de l'arrêt
			}
			nettoyes.FetchAdd(1); // nettoyage avant la sortie
		}));
	}
	// ... l'application tourne ...
	evenementArret.Set(); // ManualReset : persiste pour tous les Wait() futurs
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return nettoyes.Load();
}
// [/extrait]

// [extrait:relais]
// Un passage de relais (AutoReset) : un seul fil est réveillé par Set(), qui consomme le signal.
nk_int32 PassageDeRelais() {
	NkEvent donneesPretes(false); // AutoReset (par défaut)
	nk_int32 tampon = 0;
	nk_int32 traite = 0;
	NkThread producteur([&donneesPretes, &tampon](void *) {
		tampon = 42;          // données produites
		donneesPretes.Set();  // signale que les données sont prêtes
	});
	NkThread consommateur([&donneesPretes, &tampon, &traite](void *) {
		(void)donneesPretes.Wait(); // attend le signal ; AutoReset l'a consommé au retour
		traite = tampon * 2;
	});
	producteur.Join();
	consommateur.Join();
	return traite;
}
// [/extrait]

// [extrait:delai]
// Attendre avec un délai : Wait(délai) rend faux si l'événement n'est pas signalé à temps.
bool AttendreInitialisation(NkEvent &evenementInit, nk_int32 delaiMs) {
	return evenementInit.Wait(delaiMs); // faux : délai écoulé, il faut un repli
}
// [/extrait]

// [extrait:pulse]
// Pulse() : une notification éphémère, qui ne laisse aucun état si personne n'attend (le fragment disait la même
// chose en commentaire). Avec un événement ManualReset, Pulse() libère TOUS les fils déjà en attente ; on répète le
// Pulse() jusqu'à ce que les trois fils soient partis, car un fil qui n'est pas encore entré dans Wait() le manque.
nk_uint32 NotificationEphemere() {
	NkEvent miseAJour(true); // ManualReset
	NkAtomic<nk_uint32> rafraichis{0};
	NkVector<NkThread> auditeurs;
	for (nk_int32 i = 0; i < 3; ++i) {
		auditeurs.PushBack(NkThread([&miseAJour, &rafraichis](void *) {
			if (miseAJour.Wait(5000)) {
				rafraichis.FetchAdd(1); // signal reçu : rafraîchir
			}
		}));
	}
	while (rafraichis.Load() < 3) {
		miseAJour.Pulse(); // réveille uniquement les fils déjà dans Wait()
		Pause(1);
	}
	for (nk_size i = 0; i < auditeurs.Size(); ++i) {
		auditeurs[i].Join();
	}
	return rafraichis.Load();
}
// [/extrait]

// [extrait:depart]
// Un départ synchronisé : un événement ManualReset, d'abord non signalé.
nk_uint32 DepartAvecEvenement() {
	NkEvent signalDepart(true); // ManualReset ; l'état initial est déjà non signalé
	signalDepart.Reset();       // s'en assurer (le fragment le fait aussi)
	NkAtomic<nk_uint32> partis{0};
	NkVector<NkThread> travailleurs;
	for (nk_int32 i = 0; i < 4; ++i) {
		travailleurs.PushBack(NkThread([&signalDepart, &partis](void *) {
			(void)signalDepart.Wait(); // attend le signal de démarrage
			partis.FetchAdd(1);        // démarrage simultané
		}));
	}
	// préparations...
	signalDepart.Set(); // ManualReset : persiste pour tous les Wait()
	for (nk_size i = 0; i < travailleurs.Size(); ++i) {
		travailleurs[i].Join();
	}
	return partis.Load();
}
// [/extrait]

// [extrait:combinaison]
// Un événement et une condition. Le fragment appelait mCondVar.WaitUntil(mLock, délai, prédicat) avec un NkMutex : la
// fonction attend un NkScopedLockMutex, et une échéance absolue ; l'exemple verrouille d'abord le mutex.
class SynchroniseurAvance {
	public:
		// Rend vrai si, l'événement global étant signalé, le prédicat devient vrai dans le délai.
		template <typename TPredicat> bool AttendreCondition(TPredicat predicat, nk_uint32 delaiMs) {
			if (!mEvenementGlobal.Wait(0)) { // sondage sans blocage
				return false;
			}
			NkScopedLockMutex verrou(mVerrou);
			const nk_uint64 echeance = NkConditionVariable::GetMonotonicTimeMs() + static_cast<nk_uint64>(delaiMs);
			return mCondition.WaitUntil(verrou, echeance, predicat);
		}
		void SignalerChangement() {
			mEvenementGlobal.Set();
			{
				NkScopedLockMutex verrou(mVerrou);
				mChange = true;
			}
			mCondition.NotifyAll(); // réveil pour réévaluer le prédicat
		}
		bool Change() {
			NkScopedLockMutex verrou(mVerrou);
			return mChange;
		}

	private:
		NkEvent mEvenementGlobal{false};
		NkConditionVariable mCondition;
		NkMutex mVerrou;
		bool mChange = false;
};
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : ManualReset pour un indicateur persistant ; sondage par IsSignaled() ; délai. Mauvais : AutoReset pour un
// indicateur global (le signal est consommé par le premier Wait).
nk_uint32 IndicateurPersistant() {
	NkEvent initialise(true); // ManualReset pour la persistance
	initialise.Reset();       // commencer non signalé
	NkAtomic<nk_uint32> vus{0};
	NkVector<NkThread> fils;
	for (nk_int32 i = 0; i < 3; ++i) {
		fils.PushBack(NkThread([&initialise, &vus](void *) {
			while (!initialise.IsSignaled()) {
				Pause(1); // attendre l'initialisation
			}
			vus.FetchAdd(1);
		}));
	}
	initialise.Set(); // signal persistant pour tous les fils présents et futurs
	for (nk_size i = 0; i < fils.Size(); ++i) {
		fils[i].Join();
	}
	return vus.Load() + (initialise.IsSignaled() ? 10 : 0);
}

bool AttenteSure(NkEvent &evenement, nk_int32 delaiMaxMs) {
	return evenement.Wait(delaiMaxMs);
}
// [/extrait]

// [extrait:taches_asynchrones]
// Un gestionnaire de tâches asynchrones : chaque tâche du pool signale sa fin par un événement ManualReset. Le
// fragment utilisait try/catch (pas d'exceptions dans le code Nkentseu) et std::function.
class GestionnaireDeTaches {
	public:
		template <typename TTache> void SoumettreAsynchrone(TTache tache) {
			mPool.Enqueue([this, tache]() mutable {
				tache();
				mEvenementFin.Set(); // signale la complétion
			});
		}
		bool AttendreFin(nk_int32 delaiMs) {
			return mEvenementFin.Wait(delaiMs);
		}
		void Reinitialiser() {
			mEvenementFin.Reset(); // prêt pour la prochaine soumission
		}
		void Arreter() {
			mPool.Shutdown();
		}

	private:
		NkThreadPool mPool{4};
		NkEvent mEvenementFin{true}; // ManualReset : le signal persiste
};
// [/extrait]

// [extrait:instrumente]
// Un événement qui compte ses appels (le fragment journalisait avec NK_LOG_DEBUG). Set(), Reset() et Wait() ne sont
// pas virtuels : l'enveloppe les cache.
NkAtomic<nk_uint32> gSets{0};
NkAtomic<nk_uint32> gReinits{0};
NkAtomic<nk_uint32> gAttentes{0};

class EvenementInstrumente : public NkEvent {
	public:
		explicit EvenementInstrumente(nk_bool manuel = false, nk_bool etatInitial = false, const char *nom = nullptr)
			: NkEvent(manuel, etatInitial), mNom(nom != nullptr ? nom : "Sans nom") {}
		void Set() noexcept {
			gSets.FetchAdd(1);
			NkEvent::Set();
		}
		void Reset() noexcept {
			gReinits.FetchAdd(1);
			NkEvent::Reset();
		}
		[[nodiscard]] nk_bool Wait(nk_int32 delaiMs = -1) noexcept {
			gAttentes.FetchAdd(1);
			return NkEvent::Wait(delaiMs);
		}
		const char *Nom() const {
			return mNom;
		}

	private:
		const char *mNom;
};
// [/extrait]

int main() {
	// [extrait:arret_usage]
	NkPrintln("fils nettoyés après le signal d'arrêt : {}", ArretGracieux());
	// [/extrait]

	// [extrait:relais_usage]
	NkPrintln("donnée traitée après le relais : {}", PassageDeRelais());
	// [/extrait]

	// [extrait:delai_usage]
	NkEvent evenementInit(false);
	const bool sansSignal = AttendreInitialisation(evenementInit, 20);
	evenementInit.Set();
	const bool avecSignal = AttendreInitialisation(evenementInit, 20);
	NkPrintln("initialisation, délai 20 ms : sans signal {}, signal posé {}", sansSignal ? "terminée" : "délai écoulé", avecSignal ? "terminée" : "délai écoulé");
	// [/extrait]

	// [extrait:pulse_usage]
	NkEvent personne(false);
	personne.Pulse(); // aucun fil n'attend : rien ne reste
	const bool signaleApresPulse = personne.IsSignaled();
	const bool attenteImmediate = personne.Wait(0);
	NkPrintln("Pulse sans fil en attente : signalé {}, Wait(0) {}", signaleApresPulse ? "oui" : "non", attenteImmediate ? "oui" : "non");
	NkPrintln("fils ManualReset libérés par Pulse répétés : {}", NotificationEphemere());
	// [/extrait]

	// [extrait:depart_usage]
	NkPrintln("fils partis ensemble sur un événement ManualReset : {}", DepartAvecEvenement());
	// [/extrait]

	// [extrait:combinaison_usage]
	SynchroniseurAvance synchroniseur;
	const bool avantSignal = synchroniseur.AttendreCondition([]() { return true; }, 20); // l'événement n'est pas signalé
	synchroniseur.SignalerChangement();
	// Le prédicat est évalué mutex pris : il ne doit pas reprendre ce mutex (Change() se bloquerait sur lui-même).
	const bool apresSignal = synchroniseur.AttendreCondition([]() { return true; }, 20);
	NkPrintln("combinaison : avant le signal {}, après {}", avantSignal ? "oui" : "non", apresSignal ? "oui" : "non");
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkEvent autoReset(false);
	autoReset.Set();
	const bool premierWait = AttenteSure(autoReset, 0);
	const bool secondWait = AttenteSure(autoReset, 0);
	NkEvent manuel(true);
	manuel.Set();
	const bool manuelPremier = AttenteSure(manuel, 0);
	const bool manuelSecond = AttenteSure(manuel, 0);
	NkPrintln("indicateur persistant : {} (3 fils + signalé = 13) ; AutoReset : {} puis {} ; ManualReset : {} puis {}", IndicateurPersistant(), premierWait ? "vrai" : "faux", secondWait ? "vrai" : "faux", manuelPremier ? "vrai" : "faux", manuelSecond ? "vrai" : "faux");
	// [/extrait]

	// [extrait:taches_asynchrones_usage]
	GestionnaireDeTaches gestionnaire;
	NkAtomic<nk_int32> operation{0};
	const bool avantTache = gestionnaire.AttendreFin(10);
	gestionnaire.SoumettreAsynchrone([&operation]() { operation.Store(99); });
	const bool apresTache = gestionnaire.AttendreFin(2000);
	const nk_int32 valeur = operation.Load();
	gestionnaire.Reinitialiser();
	const bool apresReinit = gestionnaire.AttendreFin(10);
	gestionnaire.Arreter();
	NkPrintln("tâche asynchrone : avant {}, après {} (opération = {}), après Reset {}", avantTache ? "fini" : "pas fini", apresTache ? "fini" : "pas fini", valeur, apresReinit ? "fini" : "pas fini");
	// [/extrait]

	// [extrait:verifications_usage]
	// Les quatre tests de la page, devenus des vérifications affichées (sans mesure de temps).
	{
		NkEvent evenement(true); // ManualReset
		evenement.Reset();
		NkAtomic<nk_uint32> signales{0};
		NkVector<NkThread> attenteurs;
		for (nk_int32 i = 0; i < 4; ++i) {
			attenteurs.PushBack(NkThread([&evenement, &signales](void *) {
				if (evenement.Wait(5000)) {
					signales.FetchAdd(1);
				}
			}));
		}
		evenement.Set(); // le signal persiste : même un fil qui arrive après le voit
		for (nk_size i = 0; i < attenteurs.Size(); ++i) {
			attenteurs[i].Join();
		}
		NkPrintln("ManualReset : {} fils sur 4 ont vu le signal, Wait(0) ensuite : {}", signales.Load(), evenement.Wait(0) ? "vrai" : "faux");
	}
	{
		NkEvent evenement(false); // AutoReset
		NkAtomic<nk_uint32> reveilles{0};
		NkVector<NkThread> attenteurs;
		for (nk_int32 i = 0; i < 4; ++i) {
			attenteurs.PushBack(NkThread([&evenement, &reveilles](void *) {
				if (evenement.Wait(150)) {
					reveilles.FetchAdd(1);
				}
			}));
		}
		evenement.Set(); // le signal reste posé jusqu'à ce qu'un fil le consomme : exactement un
		for (nk_size i = 0; i < attenteurs.Size(); ++i) {
			attenteurs[i].Join();
		}
		NkPrintln("AutoReset : {} fil réveillé sur 4", reveilles.Load());
	}
	{
		NkEvent evenement(false);
		const bool resultat = evenement.Wait(50);
		NkPrintln("délai de 50 ms sur un événement non signalé : {}", resultat ? "vrai" : "faux (délai écoulé)");
	}
	// [/extrait]

	// [extrait:instrumente_usage]
	EvenementInstrumente instrumente(true, false, "InitialisationTerminee");
	instrumente.Set();
	const bool signale = instrumente.Wait(0);
	instrumente.Reset();
	NkPrintln("événement « {} » : signalé {}, {} Set, {} Reset, {} attente(s)", instrumente.Nom(), signale ? "oui" : "non", gSets.Load(), gReinits.Load(), gAttentes.Load());
	// [/extrait]
	return 0;
}
