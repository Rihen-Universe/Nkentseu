/**
 * @file fil_execution.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThread, d'après les fragments de NkThread.h
 *        (a_compiler/NkThread.md) rendus compilables : création avec une lambda, données par capture, transfert de
 *        propriété, nom, affinité, priorité, identifiant, groupe de fils, échec de création, bonnes pratiques, journal
 *        asynchrone, vérifications.
 * @details ATTENTION : la fonction d'un NkThread reçoit un « void * » (NkFunction<void(void *)>) : une lambda sans paramètre
 *          ne compile pas ; toutes les lambdas ci-dessous prennent le paramètre.
 *          Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fil_execution.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkSemaphore.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:de_base]
// Un fil créé et démarré tout de suite par une lambda ; Join() attend sa fin.
nk_int32 gTravailFait = 0;

void ExempleSimple() {
	NkThread travailleur([](void *) {
		for (nk_int32 i = 0; i < 10; ++i) {
			gTravailFait += i;
		}
	});
	travailleur.Join(); // le fil est terminé : ressources libérées
}
// [/extrait]

// [extrait:donnees]
// Des données transmises par capture : attention à la durée de vie (ici tout reste valide jusqu'au Join).
nk_int32 SommeDesDonnees(const NkVector<nk_int32> &donnees) {
	nk_int32 somme = 0;
	for (nk_size i = 0; i < donnees.Size(); ++i) {
		somme += donnees[i];
	}
	return somme;
}

nk_int32 TraitementDeDonnees() {
	NkVector<nk_int32> donnees;
	for (nk_int32 i = 1; i <= 10; ++i) {
		donnees.PushBack(i);
	}
	nk_int32 resultat = 0;
	NkThread processeur([&donnees, &resultat](void *) {
		resultat = SommeDesDonnees(donnees); // donnees et resultat restent valides
	});
	processeur.Join(); // attendre avant d'utiliser resultat
	return resultat;
}
// [/extrait]

// [extrait:transfert]
// Un fil rendu par valeur : il est déplacé dans l'appelant.
nk_int32 gServiceTermine = 0;

NkThread CreerTacheDeFond() {
	return NkThread([](void *) { gServiceTermine = 1; });
}

void Gestionnaire() {
	NkThread tache = CreerTacheDeFond(); // le fil est déplacé dans « tache »
	tache.Join();                        // attendre la fin
}
// [/extrait]

// [extrait:nom_affinite_priorite]
// Nom, affinité et priorité sont posés APRÈS le démarrage du fil ; aucune de ces fonctions ne rend de résultat.
// Le fragment demandait la priorité +2 (« temps réel ») : l'exemple reste sur une priorité normale (0).
nk_int32 gFilNomme = 0;

void ConfigurerLeFil() {
	NkAtomic<nk_bool> arret{false};
	NkThread fil([&arret](void *) {
		while (!arret.Load()) {
			// travail en continu, prêt à s'arrêter
		}
		gFilNomme = 1;
	});
	fil.SetName("ItemProcessor-Worker"); // nom visible dans les outils de profilage
	fil.SetAffinity(0);                  // épingler sur le cœur 0
	fil.SetPriority(0);                  // priorité normale
	arret.Store(true);                   // arrêt propre
	fil.Join();
}
// [/extrait]

// [extrait:identifiant]
// L'identifiant du fil courant, distinct d'un fil à l'autre.
bool IdentifiantsDistincts() {
	const NkThread::ThreadId principal = NkThread::GetCurrentThreadId();
	NkThread::ThreadId enfant = 0;
	NkThread fil([&enfant](void *) { enfant = NkThread::GetCurrentThreadId(); });
	fil.Join();
	return principal != 0 && enfant != 0 && principal != enfant;
}
// [/extrait]

// [extrait:groupe]
// Un groupe de fils de travail : un NkVector de NkThread (déplaçables), arrêtés par un drapeau et réveillés par un
// sémaphore. NkThread::Yield() est cité « hypothétique » dans le fragment : il n'existe pas ; le sémaphore attend.
class GroupeDeFils {
	public:
		explicit GroupeDeFils(nk_uint32 nombre) : mTaches(0), mArret(false) {
			for (nk_uint32 i = 0; i < nombre; ++i) {
				mFils.PushBack(NkThread([this, i](void *) { Boucle(i); }));
			}
		}
		~GroupeDeFils() {
			mArret.Store(true);
			(void)mTaches.Release(mFils.Size()); // réveille les fils pour qu'ils voient l'arrêt
			for (nk_size i = 0; i < mFils.Size(); ++i) {
				if (mFils[i].Joinable()) {
					mFils[i].Join();
				}
			}
		}
		void Soumettre(nk_uint32 nombreDeTaches) {
			(void)mTaches.Release(nombreDeTaches);
		}
		nk_uint32 Executees() const {
			return mExecutees.Load();
		}

	private:
		void Boucle(nk_uint32 identifiant) {
			(void)identifiant;
			while (true) {
				mTaches.Acquire(); // attend une tâche ou l'arrêt
				if (mArret.Load()) {
					return;
				}
				mExecutees.FetchAdd(1);
			}
		}

		NkVector<NkThread> mFils;
		NkSemaphore mTaches;
		NkAtomic<nk_bool> mArret;
		NkAtomic<nk_uint32> mExecutees{0};
};
// [/extrait]

// [extrait:echec_creation]
// Démarrer un fil et vérifier qu'il est joignable (le constructeur ne lève rien : un échec se lit par Joinable()).
nk_int32 gRepli = 0;

bool EssayerDeLancer(NkThread &sortie) {
	sortie = NkThread([](void *) { gRepli = 7; }); // affectation par déplacement
	if (!sortie.Joinable()) {
		return false; // échec de création
	}
	sortie.SetPriority(0);        // configuration après création
	sortie.SetName("FallbackWorker");
	return true;
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : Join() explicite, capture par valeur, Joinable() avant Join(), et un fil RAII qui se joint tout seul.
nk_int32 gValeurTraitee = 0;

void CaptureParValeur() {
	nk_int32 valeurLocale = 42;
	NkThread fil([valeur = valeurLocale](void *) { gValeurTraitee = valeur; }); // copie : sûre
	fil.Join();
}

void JoindreSiPossible(NkThread &fil) {
	if (fil.Joinable()) {
		fil.Join(); // le fil est valide et joignable
	}
	// sinon : déjà joint, détaché, ou jamais lancé
}

class FilPortee {
	public:
		template <typename TFonction> explicit FilPortee(TFonction &&fonction) : mFil(traits::NkForward<TFonction>(fonction)) {}
		~FilPortee() {
			if (mFil.Joinable()) {
				mFil.Join();
			}
		}
		FilPortee(const FilPortee &) = delete;
		FilPortee &operator=(const FilPortee &) = delete;

	private:
		NkThread mFil;
};

nk_int32 gFilPorteeFini = 0;

void JointureAutomatique() {
	FilPortee fil([](void *) { gFilPorteeFini = 1; });
	// Join() est appelé automatiquement à la sortie de la portée
}
// [/extrait]

// [extrait:journal_asynchrone]
// Un journal éphémère : un fil détaché qui écrit un message ; on attend sa fin par un sémaphore (un fil détaché ne
// se joint pas).
class JournalAsynchrone {
	public:
		void Journaliser(const char *message, NkSemaphore &fini) {
			NkThread journaliseur([texte = NkString(message), &fini](void *) {
				NkPrintln("[Async] {}", texte.CStr());
				(void)fini.Release();
			});
			journaliseur.SetName("AsyncLogger");
			journaliseur.Detach(); // tire et oublie
		}
};
// [/extrait]

int main() {
	// [extrait:de_base_usage]
	ExempleSimple();
	NkPrintln("travail fait par le fil : {}", gTravailFait);
	// [/extrait]

	// [extrait:donnees_usage]
	NkPrintln("somme des données : {}", TraitementDeDonnees());
	// [/extrait]

	// [extrait:transfert_usage]
	Gestionnaire();
	NkPrintln("tâche de fond terminée : {}", gServiceTermine);
	// [/extrait]

	// [extrait:nom_affinite_priorite_usage]
	ConfigurerLeFil();
	NkPrintln("fil configuré puis arrêté proprement : {}", gFilNomme);
	// [/extrait]

	// [extrait:identifiant_usage]
	NkPrintln("identifiants de fils distincts et non nuls : {}", IdentifiantsDistincts() ? "oui" : "non");
	// [/extrait]

	// [extrait:groupe_usage]
	{
		GroupeDeFils groupe(4);
		groupe.Soumettre(50);
		// La destruction du groupe arrête et joint les 4 fils, mais un fil réveillé voit l'arrêt avant les tâches
		// restantes : on attend donc d'abord que les 50 tâches soient exécutées.
		while (groupe.Executees() < 50) {
			// les fils travaillent
		}
		NkPrintln("groupe de 4 fils : {} tâches exécutées", groupe.Executees());
	}
	// [/extrait]

	// [extrait:echec_creation_usage]
	NkThread lance;
	const bool ok = EssayerDeLancer(lance);
	lance.Join();
	NkPrintln("lancement : {}, effet du fil : {}", ok ? "réussi" : "échec", gRepli);
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	CaptureParValeur();
	NkThread joindre([](void *) {});
	JoindreSiPossible(joindre);
	JoindreSiPossible(joindre); // second appel : plus joignable, rien à faire
	JointureAutomatique();
	NkPrintln("capture par valeur : {}, fil joint par sa portée : {}, joignable après Join : {}", gValeurTraitee, gFilPorteeFini, joindre.Joinable() ? "oui" : "non");
	// [/extrait]

	// [extrait:journal_asynchrone_usage]
	NkSemaphore fini(0);
	JournalAsynchrone journal;
	journal.Journaliser("journal envoyé par un fil détaché", fini);
	fini.Acquire();
	// [/extrait]

	// [extrait:verifications_usage]
	// Les quatre tests de la page, devenus des vérifications affichées.
	NkAtomic<nk_bool> execute{false};
	bool joignableAvant = false;
	bool joignableApres = true;
	{
		NkThread t([&execute](void *) { execute.Store(true); });
		joignableAvant = t.Joinable();
		t.Join();
		joignableApres = t.Joinable();
	}
	NkPrintln("création et Join : joignable avant {}, après {}, exécuté {}", joignableAvant ? "oui" : "non", joignableApres ? "oui" : "non", execute.Load() ? "oui" : "non");

	NkAtomic<nk_int32> compteur{0};
	NkThread t1([&compteur](void *) { compteur.FetchAdd(1); });
	NkThread t2(traits::NkMove(t1)); // déplacement vers t2
	const bool t1Vide = !t1.Joinable();
	const bool t2Tient = t2.Joinable();
	t2.Join();
	NkPrintln("déplacement : t1 vidé {}, t2 détient le fil {}, compteur {}", t1Vide ? "oui" : "non", t2Tient ? "oui" : "non", compteur.Load());

	NkSemaphore detache(0);
	NkAtomic<nk_bool> executeDetache{false};
	bool joignableApresDetach = true;
	{
		NkThread t([&executeDetache, &detache](void *) {
			executeDetache.Store(true);
			(void)detache.Release();
		});
		t.Detach();
		joignableApresDetach = t.Joinable();
	}
	detache.Acquire(); // laisse le fil détaché finir
	NkPrintln("Detach : joignable après {}, exécuté {}", joignableApresDetach ? "oui" : "non", executeDetache.Load() ? "oui" : "non");
	// [/extrait]
	return 0;
}
