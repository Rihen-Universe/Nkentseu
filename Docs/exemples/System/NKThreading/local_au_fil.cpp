/**
 * @file local_au_fil.cpp
 * @brief Exemple de la documentation (NKThreading) : NkThreadLocal, d'après les fragments de NkThreadLocal.h
 *        (a_compiler/NkThreadLocal.md) rendus compilables : compteur par fil, valeur initiale, tampon réutilisable, accès
 *        par flèche, statistiques par fil, contexte de journal, cache par fil, comparaison avec un mutex, bonnes
 *        pratiques, réserve d'objets, ancien nom, vérifications, instrumentation.
 * @details Note : jusqu'au 25/12/2026, deux NkThreadLocal<T> du même type T partageaient la même valeur dans un fil ; ce
 *          défaut est corrigé (une valeur par instance et par fil). Les types distincts de l'exemple restent valables.
 *          Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à local_au_fil.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThreadLocal.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkAtomic.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

// Pas de « using namespace nkentseu; » avec « using namespace nkentseu::threading; » ensemble : nkentseu::NkThreadLocal
// est un alias de la classe de threading::, et le nom serait ambigu. On garde le namespace threading et on
// importe les noms de nkentseu dont l'exemple a besoin.
using namespace nkentseu::threading;
namespace traits = nkentseu::traits;
using nkentseu::NkAtomic;
using nkentseu::NkPrintln;
using nkentseu::NkString;
using nkentseu::NkVector;
using nkentseu::nk_int32;
using nkentseu::nk_size;
using nkentseu::nk_uint32;
using nkentseu::nk_uint64;

// Un type distinct par variable thread-local : un entier « marqué ».
template <nk_int32 TMarque> struct Entier {
	nk_int32 valeur = 0;
	Entier() = default;
	explicit Entier(nk_int32 v) : valeur(v) {}
};

// [extrait:de_base]
// Chaque fil a sa propre copie du compteur ; operator* donne accès à la valeur du fil courant.
NkThreadLocal<Entier<1>> gCompteurDuFil;

void IncrementerCompteur() {
	++(gCompteurDuFil->valeur);
}
// [/extrait]

// [extrait:valeur_initiale]
// Chaque fil commence avec une valeur de 100.
NkThreadLocal<Entier<2>> gCompteurDecale(Entier<2>(100));

nk_int32 TraiterAvecDecalage() {
	const nk_int32 courant = gCompteurDecale->valeur; // 100 au premier appel dans ce fil
	gCompteurDecale->valeur = courant + 1;            // incrémentation propre au fil
	return courant;
}
// [/extrait]

// [extrait:tampon]
// Un tampon réutilisable par fil : évite les allocations répétées.
struct Tampon {
	NkString texte;
};
NkThreadLocal<Tampon> gTamponDuFil;

nk_size FormaterMessage(const char *morceau) {
	Tampon &tampon = gTamponDuFil.Get(); // réutilise le même tampon dans ce fil
	tampon.texte.Clear();
	tampon.texte.Append(morceau);
	return tampon.texte.Length();
}
// [/extrait]

// [extrait:fleche]
// Syntaxe de pointeur : operator-> donne accès aux méthodes de la valeur du fil.
struct FileDeTravail {
	NkVector<nk_int32> elements;
};
NkThreadLocal<FileDeTravail> gFileDuFil;

void MettreEnFile(nk_int32 element) {
	gFileDuFil->elements.PushBack(element); // équivalent à gFileDuFil.Get().elements.PushBack(element)
}

nk_int32 TraiterLaFile() {
	const FileDeTravail &file = *gFileDuFil; // ou gFileDuFil.Get()
	nk_int32 somme = 0;
	for (nk_size i = 0; i < file.elements.Size(); ++i) {
		somme += file.elements[i];
	}
	gFileDuFil->elements.Clear(); // réinitialisation propre au fil
	return somme;
}
// [/extrait]

// [extrait:statistiques]
// Des statistiques par fil, agrégées à la fin. Chaque fil copie ses compteurs dans un emplacement du résultat avant
// de se terminer (la valeur thread-local est détruite avec le fil : on ne peut pas la lire de l'extérieur après).
struct StatistiquesDuFil {
	nk_uint64 traitees = 0;
	nk_uint64 erreurs = 0;
};
NkThreadLocal<StatistiquesDuFil> gStatistiques;

void TravaillerEtMesurer(nk_int32 taches, StatistiquesDuFil &resultat) {
	for (nk_int32 i = 0; i < taches; ++i) {
		if (i % 5 == 4) {
			gStatistiques->erreurs++;
		} else {
			gStatistiques->traitees++;
		}
	}
	resultat = *gStatistiques; // publié avant la fin du fil
}

StatistiquesDuFil Agreger(const StatistiquesDuFil *resultats, nk_size nombre) {
	StatistiquesDuFil total;
	for (nk_size i = 0; i < nombre; ++i) {
		total.traitees += resultats[i].traitees;
		total.erreurs += resultats[i].erreurs;
	}
	return total;
}
// [/extrait]

// [extrait:contexte]
// Un contexte de journal propre au fil : identifiant de requête et utilisateur.
struct ContexteDeJournal {
	NkString identifiantRequete;
	NkString identifiantUtilisateur;
	nk_int32 gravite = 0;
};
NkThreadLocal<ContexteDeJournal> gContexte;

void FixerContexte(const char *requete, const char *utilisateur) {
	gContexte->identifiantRequete = requete;
	gContexte->identifiantUtilisateur = utilisateur;
}

// Rend la ligne qui serait journalisée (l'écriture est laissée à l'appelant, pour garder une sortie ordonnée).
NkString FormaterLigne(nk_int32 gravite, const char *message) {
	const ContexteDeJournal &contexte = *gContexte; // lecture propre au fil
	NkString ligne;
	if (gravite >= contexte.gravite) {
		ligne.Append("[req=");
		ligne.Append(contexte.identifiantRequete.CStr());
		ligne.Append(" user=");
		ligne.Append(contexte.identifiantUtilisateur.CStr());
		ligne.Append("] ");
		ligne.Append(message);
	}
	return ligne;
}
// [/extrait]

// [extrait:cache]
// Un cache de résultats par fil : pas de contention sur un cache global. Les clés sont des entiers, la table un
// NkVector de couples (la bibliothèque standard n'étant pas utilisée).
struct EntreeDeCache {
	nk_int32 cle = 0;
	nk_int32 valeur = 0;
};
struct CacheDuFil {
	NkVector<EntreeDeCache> entrees;
	nk_int32 calculs = 0;
};
NkThreadLocal<CacheDuFil> gCache;

nk_int32 RechercheCouteuse(nk_int32 cle) {
	CacheDuFil &cache = *gCache; // accès propre au fil
	for (nk_size i = 0; i < cache.entrees.Size(); ++i) {
		if (cache.entrees[i].cle == cle) {
			return cache.entrees[i].valeur; // succès du cache
		}
	}
	++cache.calculs;
	EntreeDeCache entree; // échec : calcul coûteux
	entree.cle = cle;
	entree.valeur = cle * cle;
	cache.entrees.PushBack(entree); // stocké pour ce fil seulement
	return entree.valeur;
}
// [/extrait]

// [extrait:comparaison]
// Mauvais : un compteur global sous mutex (contention). Bon : une copie par fil, sans verrou.
NkMutex gMutexGlobal;
nk_int32 gCompteurGlobal = 0;

void IncrementMauvais() {
	NkScopedLockMutex verrou(gMutexGlobal); // contention
	++gCompteurGlobal;
}

NkThreadLocal<Entier<3>> gCompteurSansVerrou;

void IncrementBon() {
	++(gCompteurSansVerrou->valeur); // aucune contention, isolation garantie
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : une donnée propre au fil ; mauvais : compter sur la visibilité entre fils ; valeur initiale explicite.
NkThreadLocal<Entier<4>> gValeurInvisible;
NkThreadLocal<Entier<5>> gCompteurSur(Entier<5>(0)); // commence à 0, intention claire

nk_int32 LireDansUnAutreFil() {
	gValeurInvisible->valeur = 42; // visible UNIQUEMENT dans ce fil
	nk_int32 vueParLAutre = -1;
	NkThread autre([&vueParLAutre](void *) { vueParLAutre = gValeurInvisible->valeur; });
	autre.Join();
	return vueParLAutre; // 0, pas 42 : la copie de l'autre fil
}
// [/extrait]

// [extrait:reserve]
// Une réserve d'objets par fil : un objet rendu est réutilisé par le même fil. La réserve est un NkVector de
// pointeurs dans une variable thread-local (pas de pointeur intelligent standard).
struct Objet {
	nk_int32 etat = 0;
	void Reinitialiser() {
		etat = 0;
	}
};
struct ReserveDuFil {
	NkVector<Objet *> libres;
	nk_int32 creations = 0;
};
NkThreadLocal<ReserveDuFil> gReserve;

Objet *AcquerirObjet() {
	ReserveDuFil &reserve = *gReserve;
	if (reserve.libres.Size() > 0) {
		Objet *objet = reserve.libres.Back();
		reserve.libres.PopBack();
		return objet;
	}
	++reserve.creations;
	return new Objet(); // repli : nouvelle allocation
}

void RendreObjet(Objet *objet) {
	if (objet != nullptr) {
		objet->Reinitialiser();
		gReserve->libres.PushBack(objet);
	}
}

void VidangerReserve() {
	ReserveDuFil &reserve = *gReserve;
	for (nk_size i = 0; i < reserve.libres.Size(); ++i) {
		delete reserve.libres[i];
	}
	reserve.libres.Clear();
}
// [/extrait]

// [extrait:ancien_nom]
// Le nom hérité nkentseu::NkThreadLocal<T> désigne le même type que nkentseu::threading::NkThreadLocal<T>.
static_assert(traits::NkIsSame<nkentseu::NkThreadLocal<nk_int32>, nkentseu::threading::NkThreadLocal<nk_int32>>::value,
              "l'ancien nom doit désigner le même type");
// [/extrait]

// [extrait:instrumentation]
// Une enveloppe qui compte les accès (le fragment journalisait avec NK_LOG_DEBUG, qui n'existe pas dans ce module).
NkAtomic<nk_uint32> gAccesCompte{0};

template <typename T> class NkThreadLocalCompte : public NkThreadLocal<T> {
	public:
		using NkThreadLocal<T>::NkThreadLocal; // hérite des constructeurs
		T &Get() const noexcept {
			gAccesCompte.FetchAdd(1);
			return NkThreadLocal<T>::Get();
		}
};
// [/extrait]

NkThreadLocalCompte<Entier<6>> gCompteurInstrumente;

int main() {
	// [extrait:de_base_usage]
	nk_int32 vusParLesFils[3] = {};
	NkThread incrementeurs[3];
	for (nk_int32 t = 0; t < 3; ++t) {
		incrementeurs[t].Start([&vusParLesFils, t](void *) {
			for (nk_int32 i = 0; i < 1000 * (t + 1); ++i) {
				IncrementerCompteur();
			}
			vusParLesFils[t] = gCompteurDuFil->valeur;
		});
	}
	for (nk_int32 t = 0; t < 3; ++t) {
		incrementeurs[t].Join();
	}
	NkPrintln("compteurs des fils : {} {} {}, compteur du fil principal : {}", vusParLesFils[0], vusParLesFils[1], vusParLesFils[2], gCompteurDuFil->valeur);
	// [/extrait]

	// [extrait:valeur_initiale_usage]
	nk_int32 premiersAppels[2] = {};
	NkThread decales[2];
	for (nk_int32 t = 0; t < 2; ++t) {
		decales[t].Start([&premiersAppels, t](void *) { premiersAppels[t] = TraiterAvecDecalage(); });
	}
	for (nk_int32 t = 0; t < 2; ++t) {
		decales[t].Join();
	}
	const nk_int32 premierPrincipal = TraiterAvecDecalage();
	const nk_int32 secondPrincipal = TraiterAvecDecalage();
	NkPrintln("premier appel dans chaque fil : {} {} ; fil principal : {} puis {}", premiersAppels[0], premiersAppels[1], premierPrincipal, secondPrincipal);
	// [/extrait]

	// [extrait:tampon_usage]
	NkPrintln("tampon : {} puis {} caractères (le même tampon, vidé entre deux)", FormaterMessage("bonjour"), FormaterMessage("salut"));
	// [/extrait]

	// [extrait:fleche_usage]
	MettreEnFile(10);
	MettreEnFile(20);
	nk_int32 sommeAutre = -1;
	NkThread autreFile([&sommeAutre](void *) {
		MettreEnFile(5);
		sommeAutre = TraiterLaFile();
	});
	autreFile.Join();
	NkPrintln("file du fil principal : {}, file de l'autre fil : {}, file principale vidée : {}", TraiterLaFile(), sommeAutre, TraiterLaFile());
	// [/extrait]

	// [extrait:statistiques_usage]
	StatistiquesDuFil resultats[4];
	NkThread mesureurs[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		mesureurs[t].Start([&resultats, t](void *) { TravaillerEtMesurer(10 * (t + 1), resultats[t]); });
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		mesureurs[t].Join();
	}
	const StatistiquesDuFil total = Agreger(resultats, 4);
	NkPrintln("statistiques agrégées : {} traitées, {} erreurs", total.traitees, total.erreurs);
	// [/extrait]

	// [extrait:contexte_usage]
	NkString lignes[2];
	NkThread journalistes[2];
	for (nk_int32 t = 0; t < 2; ++t) {
		journalistes[t].Start([&lignes, t](void *) {
			FixerContexte(t == 0 ? "R-100" : "R-200", t == 0 ? "alice" : "bruno");
			lignes[t] = FormaterLigne(1, "requête traitée");
		});
	}
	for (nk_int32 t = 0; t < 2; ++t) {
		journalistes[t].Join();
	}
	NkPrintln("{}", lignes[0].CStr());
	NkPrintln("{}", lignes[1].CStr());
	NkPrintln("ligne du fil principal, qui n'a pas fixé de contexte : {}", FormaterLigne(1, "x").CStr());
	// [/extrait]

	// [extrait:cache_usage]
	nk_int32 calculsFil[2] = {};
	NkThread chercheurs[2];
	for (nk_int32 t = 0; t < 2; ++t) {
		chercheurs[t].Start([&calculsFil, t](void *) {
			for (nk_int32 i = 0; i < 20; ++i) {
				(void)RechercheCouteuse(i % 4); // 4 clés, 20 requêtes
			}
			calculsFil[t] = gCache->calculs;
		});
	}
	for (nk_int32 t = 0; t < 2; ++t) {
		chercheurs[t].Join();
	}
	NkPrintln("calculs par fil pour 20 requêtes sur 4 clés : {} et {} (le cache de chaque fil est le sien)", calculsFil[0], calculsFil[1]);
	// [/extrait]

	// [extrait:comparaison_usage]
	nk_int32 sansVerrou[4] = {};
	NkThread comparateurs[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		comparateurs[t].Start([&sansVerrou, t](void *) {
			for (nk_int32 i = 0; i < 500; ++i) {
				IncrementMauvais();
				IncrementBon();
			}
			sansVerrou[t] = gCompteurSansVerrou->valeur;
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		comparateurs[t].Join();
	}
	NkPrintln("compteur global sous mutex : {}, copies par fil : {} {} {} {}", gCompteurGlobal, sansVerrou[0], sansVerrou[1], sansVerrou[2], sansVerrou[3]);
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkPrintln("valeur écrite à 42 dans le fil principal, vue par un autre fil : {} ; compteur sûr : {}", LireDansUnAutreFil(), gCompteurSur->valeur);
	// [/extrait]

	// [extrait:reserve_usage]
	Objet *premier = AcquerirObjet();
	premier->etat = 9;
	RendreObjet(premier);
	Objet *second = AcquerirObjet(); // le même objet, réinitialisé
	NkPrintln("objet réutilisé : {}, état remis à zéro : {}, créations : {}", second == premier ? "oui" : "non", second->etat == 0 ? "oui" : "non", gReserve->creations);
	RendreObjet(second);
	VidangerReserve();
	// [/extrait]

	// [extrait:ancien_nom_usage]
	// Le static_assert ci-dessus a passé à la compilation.
	nkentseu::NkThreadLocal<nk_int32> ancienNom(7);
	NkPrintln("ancien nom : valeur initiale {}", *ancienNom);
	// [/extrait]

	// [extrait:verifications_usage]
	// Les deux tests de la page, devenus des vérifications affichées.
	struct Valeur {
		nk_int32 valeur = 0;
	};
	NkThreadLocal<Entier<7>> locale(Entier<7>(10));
	NkAtomic<nk_int32> termines{0};
	NkThread quatre[4];
	for (nk_int32 t = 0; t < 4; ++t) {
		quatre[t].Start([t, &locale, &termines](void *) {
			const nk_int32 initial = locale->valeur; // 10 pour tous
			locale->valeur = initial + t;            // modification propre au fil
			termines.FetchAdd(1);
		});
	}
	for (nk_int32 t = 0; t < 4; ++t) {
		quatre[t].Join();
	}
	NkPrintln("isolation : le fil principal voit {} (initial 10), {} fils terminés", locale->valeur, termines.Load());
	NkThreadLocal<Valeur> locale2;
	locale2->valeur += 1;
	const nk_int32 apresIncrement = locale2->valeur;
	(*locale2).valeur = 42;
	const NkThreadLocal<Valeur> &constante = locale2;
	NkPrintln("opérateurs : {}, {}, {}, {}", apresIncrement, locale2->valeur, constante->valeur, (*constante).valeur);
	// [/extrait]

	// [extrait:instrumentation_usage]
	gCompteurInstrumente.Get().valeur = 3;
	(void)gCompteurInstrumente.Get();
	NkPrintln("accès comptés par l'enveloppe : {}", gAccesCompte.Load());
	// [/extrait]
	return 0;
}
