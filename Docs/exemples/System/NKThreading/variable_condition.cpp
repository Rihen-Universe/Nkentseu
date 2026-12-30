/**
 * @file variable_condition.cpp
 * @brief Exemple de la documentation (NKThreading) : NkConditionVariable, d'après les fragments de
 *        NkConditionVariable.h (a_compiler/NkConditionVariable.md) rendus compilables : producteur et consommateur,
 *        attente avec délai, diffusion d'un changement de configuration, échéance absolue, changement de phase,
 *        bonnes pratiques, planificateur de tâches.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à variable_condition.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:producteur_consommateur]
// Une file de travail : le producteur pousse et réveille un consommateur, le consommateur attend un élément ou
// l'arrêt. La file est un NkVector lu par un indice de tête.
class FileDeTravail {
	public:
		void Produire(nk_int32 element) {
			{
				NkScopedLockMutex verrou(mMutex);
				mElements.PushBack(element);
			}
			mCondition.NotifyOne(); // Réveille un consommateur
		}
		void Arreter() {
			{
				NkScopedLockMutex verrou(mMutex);
				mArret = true;
			}
			mCondition.NotifyAll();
		}
		// Consomme jusqu'à l'arrêt ; rend la somme des éléments traités.
		nk_int64 Consommer() {
			nk_int64 somme = 0;
			while (true) {
				nk_int32 element = 0;
				{
					NkScopedLockMutex verrou(mMutex);
					mCondition.WaitUntil(verrou, [this]() { return mTete < mElements.Size() || mArret; });
					if (mArret && mTete >= mElements.Size()) {
						return somme; // Sortie propre
					}
					element = mElements[mTete++];
				}
				somme += element; // Traitement hors de la section critique
			}
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		NkVector<nk_int32> mElements;
		nk_size mTete = 0;
		bool mArret = false;
};
// [/extrait]

// [extrait:delai]
// Attendre une ressource avec un délai ; sans elle, une opération de repli. L'attente porte sur l'ÉTAT
// (mDisponible), par une échéance : un WaitFor nu raterait une ressource rendue avant le début de l'attente.
class Ressource {
	public:
		// Rend vrai si la ressource a été prise dans le délai ; sinon fait l'opération de repli.
		bool EssayerAvecRepli(nk_uint32 delaiMs) {
			NkScopedLockMutex verrou(mMutex);
			const nk_uint64 echeance = NkConditionVariable::GetMonotonicTimeMs() + static_cast<nk_uint64>(delaiMs);
			const bool obtenue = mCondition.WaitUntil(verrou, echeance, [this]() { return mDisponible; });
			if (obtenue) {
				mDisponible = false;
				return true; // Ressource obtenue
			}
			++mRepli; // Opération alternative, sans la ressource
			return false;
		}
		void Rendre() {
			{
				NkScopedLockMutex verrou(mMutex);
				mDisponible = true;
			}
			mCondition.NotifyOne();
		}
		nk_int32 Replis() {
			NkScopedLockMutex verrou(mMutex);
			return mRepli;
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		bool mDisponible = false;
		nk_int32 mRepli = 0;
};
// [/extrait]

// [extrait:diffusion]
// Une configuration publiée à tous les fils. Chaque fil retient la version qu'il a déjà vue : un simple booléen
// remis à faux par le premier fil réveillé aurait privé les autres de la nouvelle configuration.
struct Config {
	nk_int32 niveau = 0;
};

class ConfigGlobale {
	public:
		void Mettre(const Config &nouvelle) {
			{
				NkScopedLockMutex verrou(mMutex);
				mCourante = nouvelle;
				++mVersion;
			}
			mCondition.NotifyAll(); // Tous les fils doivent recharger la configuration
		}
		// Attend une version plus récente que celle déjà vue, et la rend.
		Config Attendre(nk_uint32 &versionVue) {
			NkScopedLockMutex verrou(mMutex);
			mCondition.WaitUntil(verrou, [this, &versionVue]() { return mVersion != versionVue; });
			versionVue = mVersion;
			return mCourante;
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		Config mCourante;
		nk_uint32 mVersion = 0;
};
// [/extrait]

// [extrait:echeance]
// Deux conditions à attendre dans un délai TOTAL : une échéance absolue, partagée par les deux attentes.
struct DeuxConditions {
		NkMutex mutex;
		NkConditionVariable condition;
		bool conditionA = false;
		bool conditionB = false;
};

bool AttendreLesDeux(DeuxConditions &etat, nk_uint32 delaiTotalMs) {
	NkScopedLockMutex verrou(etat.mutex);
	const nk_uint64 echeance = NkConditionVariable::GetMonotonicTimeMs() + static_cast<nk_uint64>(delaiTotalMs);
	if (!etat.condition.WaitUntil(verrou, echeance, [&etat]() { return etat.conditionA; })) {
		return false; // Délai global écoulé
	}
	if (!etat.condition.WaitUntil(verrou, echeance, [&etat]() { return etat.conditionB; })) {
		return false; // Délai global écoulé
	}
	return true; // Les deux conditions sont remplies dans le délai
}

void Declarer(DeuxConditions &etat, bool DeuxConditions::*champ) {
	{
		NkScopedLockMutex verrou(etat.mutex);
		etat.*champ = true;
	}
	etat.condition.NotifyAll();
}
// [/extrait]

// [extrait:phase]
// Une barrière de phase : les fils attendent que la génération change.
class BarrierePhase {
	public:
		explicit BarrierePhase(nk_uint32 nombreDeFils) : mNombre(nombreDeFils), mGeneration(0) {}

		void AttendrePhase(nk_uint32 generationAttendue) {
			NkScopedLockMutex verrou(mMutex);
			mCondition.WaitUntil(verrou, [this, generationAttendue]() { return mGeneration != generationAttendue; });
		}
		void AvancerPhase() {
			NkScopedLockMutex verrou(mMutex);
			++mGeneration;
			mCondition.NotifyAll(); // Réveille tous les fils pour la phase suivante
		}
		nk_uint32 Generation() {
			NkScopedLockMutex verrou(mMutex);
			return mGeneration;
		}
		nk_uint32 Fils() const {
			return mNombre;
		}

	private:
		NkMutex mMutex;
		NkConditionVariable mCondition;
		nk_uint32 mNombre;
		nk_uint32 mGeneration;
};
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : toujours revérifier la condition après Wait() (réveils parasites possibles).
void BonneAttente(NkConditionVariable &condition, NkScopedLockMutex &verrou, const bool &pret) {
	while (!pret) {
		condition.Wait(verrou);
	}
}

// Mauvais : un « if » à la place du « while » (peut rendre la main avec pret == faux). Écrit ici pour la
// comparaison, appelé seulement quand la condition est déjà vraie.
void MauvaiseAttente(NkConditionVariable &condition, NkScopedLockMutex &verrou, const bool &pret) {
	if (!pret) {
		condition.Wait(verrou);
	}
}

// Mieux : WaitUntil avec un prédicat (plus sûr et plus lisible).
void MeilleureAttente(NkConditionVariable &condition, NkScopedLockMutex &verrou, const bool &pret) {
	condition.WaitUntil(verrou, [&pret]() { return pret; });
}

// Bon : modifier la condition ET notifier, le mutex détenu.
void NotificationSure(NkConditionVariable &condition, NkMutex &mutex, bool &drapeau) {
	NkScopedLockMutex verrou(mutex);
	drapeau = true;
	condition.NotifyOne();
}
// [/extrait]

// [extrait:planificateur]
// Un planificateur de tâches : Soumettre réveille un travailleur, Arreter les réveille tous.
struct Tache {
	nk_int32 valeur = 0;
};

class Planificateur {
	public:
		void Soumettre(Tache *tache) {
			{
				NkScopedLockMutex verrou(mFileMutex);
				mEnAttente.PushBack(tache);
			}
			mTacheDisponible.NotifyOne();
		}
		void Arreter() {
			{
				NkScopedLockMutex verrou(mFileMutex);
				mArret = true;
			}
			mTacheDisponible.NotifyAll(); // Réveille tous les travailleurs pour qu'ils sortent
		}
		// Boucle d'un travailleur : rend le nombre de tâches qu'il a traitées.
		nk_int32 Travailler() {
			nk_int32 traitees = 0;
			while (Tache *tache = Retirer()) {
				NkScopedLockMutex verrou(mSommeMutex);
				mSomme += tache->valeur;
				++traitees;
			}
			return traitees;
		}
		nk_int64 Somme() {
			NkScopedLockMutex verrou(mSommeMutex);
			return mSomme;
		}

	private:
		Tache *Retirer() {
			NkScopedLockMutex verrou(mFileMutex);
			mTacheDisponible.WaitUntil(verrou, [this]() { return mTete < mEnAttente.Size() || mArret; });
			if (mArret && mTete >= mEnAttente.Size()) {
				return nullptr;
			}
			return mEnAttente[mTete++];
		}

		NkMutex mFileMutex;
		NkMutex mSommeMutex;
		NkConditionVariable mTacheDisponible;
		NkVector<Tache *> mEnAttente;
		nk_size mTete = 0;
		bool mArret = false;
		nk_int64 mSomme = 0;
};
// [/extrait]

int main() {
	// [extrait:producteur_consommateur_usage]
	FileDeTravail file;
	nk_int64 sommeConsommee = 0;
	NkThread consommateur([&](void *) { sommeConsommee = file.Consommer(); });
	NkThread producteur([&](void *) {
		for (nk_int32 i = 1; i <= 100; ++i) {
			file.Produire(i);
		}
		file.Arreter();
	});
	producteur.Join();
	consommateur.Join();
	NkPrintln("somme des 100 éléments consommés : {}", sommeConsommee);
	// [/extrait]

	// [extrait:delai_usage]
	Ressource ressource;
	NkPrintln("ressource absente, délai de 30 ms : {}", ressource.EssayerAvecRepli(30) ? "obtenue" : "repli");
	NkThread rendeur([&](void *) { ressource.Rendre(); });
	rendeur.Join();
	NkPrintln("ressource rendue avant l'attente : {}", ressource.EssayerAvecRepli(30) ? "obtenue" : "repli");
	NkPrintln("replis effectués : {}", ressource.Replis());
	// [/extrait]

	// [extrait:diffusion_usage]
	ConfigGlobale configuration;
	nk_int32 niveauxVus[3] = {};
	NkThread travailleurs[3];
	for (nk_int32 t = 0; t < 3; ++t) {
		travailleurs[t].Start([&configuration, &niveauxVus, t](void *) {
			nk_uint32 versionVue = 0;
			niveauxVus[t] = configuration.Attendre(versionVue).niveau;
		});
	}
	Config nouvelle;
	nouvelle.niveau = 7;
	configuration.Mettre(nouvelle);
	for (nk_int32 t = 0; t < 3; ++t) {
		travailleurs[t].Join();
	}
	NkPrintln("niveaux vus par les 3 fils : {} {} {}", niveauxVus[0], niveauxVus[1], niveauxVus[2]);
	// [/extrait]

	// [extrait:echeance_usage]
	DeuxConditions etat;
	NkThread declarant([&](void *) {
		Declarer(etat, &DeuxConditions::conditionA);
		Declarer(etat, &DeuxConditions::conditionB);
	});
	declarant.Join();
	NkPrintln("A et B remplies, délai total 2000 ms : {}", AttendreLesDeux(etat, 2000) ? "oui" : "non");
	DeuxConditions incomplet;
	Declarer(incomplet, &DeuxConditions::conditionA);
	NkPrintln("seule A remplie, délai total 40 ms : {}", AttendreLesDeux(incomplet, 40) ? "oui" : "non");
	// [/extrait]

	// [extrait:phase_usage]
	BarrierePhase barriere(3);
	NkThread attendeurs[3];
	for (nk_int32 t = 0; t < 3; ++t) {
		attendeurs[t].Start([&barriere](void *) { barriere.AttendrePhase(0); });
	}
	barriere.AvancerPhase();
	for (nk_int32 t = 0; t < 3; ++t) {
		attendeurs[t].Join();
	}
	NkPrintln("{} fils sortis de la phase 0, génération {}", barriere.Fils(), barriere.Generation());
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	bool pret = false;
	NkMutex mutexPret;
	NkConditionVariable conditionPret;
	NkThread signaleur([&](void *) { NotificationSure(conditionPret, mutexPret, pret); });
	{
		NkScopedLockMutex verrou(mutexPret);
		BonneAttente(conditionPret, verrou, pret);
		MeilleureAttente(conditionPret, verrou, pret);
		MauvaiseAttente(conditionPret, verrou, pret); // la condition est déjà vraie : rend la main aussitôt
	}
	signaleur.Join();
	NkPrintln("condition vérifiée après l'attente : {}", pret ? "oui" : "non");
	// [/extrait]

	// [extrait:planificateur_usage]
	Planificateur planificateur;
	nk_int32 traitees[2] = {};
	NkThread travailleur[2];
	for (nk_int32 t = 0; t < 2; ++t) {
		travailleur[t].Start([&planificateur, &traitees, t](void *) { traitees[t] = planificateur.Travailler(); });
	}
	Tache taches[10];
	for (nk_int32 i = 0; i < 10; ++i) {
		taches[i].valeur = i + 1;
		planificateur.Soumettre(&taches[i]);
	}
	planificateur.Arreter();
	travailleur[0].Join();
	travailleur[1].Join();
	NkPrintln("tâches traitées : {}, somme {}", traitees[0] + traitees[1], planificateur.Somme());
	// [/extrait]
	return 0;
}
