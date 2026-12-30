/**
 * @file futur_pool.cpp
 * @brief Exemple de la documentation (NKThreading) : NkFuture et NkPromise, d'après les fragments de NkFuture.h
 *        (a_compiler/NkFuture.md) rendus compilables : une valeur d'un fil à l'autre, un futur au bout d'un NkThreadPool,
 *        une erreur transmise, la fin d'une tâche, plusieurs lecteurs, le chaînage, le délai avec repli, les bonnes
 *        pratiques, un lanceur de tâches.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à futur_pool.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKThreading/NkFuture.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::threading;

// [extrait:fonctions]
// Les fonctions que les fragments laissaient indéfinies, remplacées par de petits corps réels.
nk_int32 CalculCouteux() {
	nk_int32 somme = 0;
	for (nk_int32 i = 1; i <= 1000; ++i) {
		somme += i;
	}
	return somme; // 500500
}
// [/extrait]

// [extrait:enchainer]
// Chaîner deux futurs : un fil attend l'entrée, applique la suite et satisfait la sortie. Sans bibliothèque
// standard, le type du résultat est un paramètre du modèle (le fragment le déduisait de decltype(Func{}(T{}))),
// et l'appelant joint le fil.
template <typename T, typename TResultat, typename TSuite>
void Enchainer(NkFuture<T> entree, NkPromise<TResultat> &sortie, TSuite &&suite) {
	entree.Wait(); // Attend le résultat d'entrée
	sortie.SetValue(suite(entree.Get()));
}
// [/extrait]

// [extrait:delai]
// Attendre un futur avec un délai et un repli.
bool EssayerAvecRepli(NkFuture<nk_int32> &futur, nk_int32 valeurParDefaut, nk_uint32 delaiMs, nk_int32 &sortie) {
	if (futur.WaitFor(delaiMs)) {
		sortie = futur.Get();
		return true; // Succès dans le délai
	}
	sortie = valeurParDefaut;
	return false; // Délai écoulé : repli utilisé
}
// [/extrait]

// [extrait:bonnes_pratiques]
// Bon : vérifier IsReady() avant Get() quand on ne veut pas bloquer.
bool VerifierSansBloquer(NkFuture<nk_int32> &futur, nk_int32 &sortie) {
	if (futur.IsReady()) {
		sortie = futur.Get(); // ne bloque pas
		return true;
	}
	return false;
}

// Bon : transférer la responsabilité d'une promesse par déplacement. Une NkPromise ne se copie pas (supprimé).
void Transferer(NkPromise<nk_int32> &&promesse) {
	NkPromise<nk_int32> propriete(traits::NkMove(promesse));
	propriete.SetValue(CalculCouteux());
}

// Bon : un futur se copie, tous les exemplaires partagent le même état.
nk_int32 LireDeuxFois(NkFuture<nk_int32> futur) {
	NkFuture<nk_int32> copie = futur;
	return futur.Get() + copie.Get();
}
// [/extrait]

// [extrait:lanceur]
// Un lanceur de tâches : Soumettre rend un futur ; le résultat est écrit par une tâche du pool. NkThreadPool::Enqueue
// ne rend rien : c'est le lanceur qui fabrique la promesse et le futur.
class LanceurDeTaches {
	public:
		explicit LanceurDeTaches(nk_uint32 travailleurs) : mPool(travailleurs) {}

		template <typename TFonction> NkFuture<nk_int32> Soumettre(TFonction fonction) {
			Emplacement *emplacement = new Emplacement();
			NkFuture<nk_int32> futur = emplacement->promesse.GetFuture();
			mPool.Enqueue([emplacement, fonction]() mutable {
				emplacement->promesse.SetValue(fonction());
				delete emplacement;
			});
			return futur;
		}
		void Arreter() {
			mPool.Shutdown();
		}

	private:
		struct Emplacement {
			NkPromise<nk_int32> promesse;
		};
		NkThreadPool mPool;
};
// [/extrait]

int main() {
	// [extrait:valeur_usage]
	// Un fil producteur calcule et satisfait la promesse ; un fil consommateur attend le résultat.
	NkPromise<nk_int32> promesse;
	NkFuture<nk_int32> futur = promesse.GetFuture();
	nk_int32 recu = 0;
	NkThread producteur([&promesse](void *) { promesse.SetValue(CalculCouteux()); });
	NkThread consommateur([&futur, &recu](void *) { recu = futur.Get(); });
	producteur.Join();
	consommateur.Join();
	NkPrintln("valeur reçue par le consommateur : {}", recu);
	// [/extrait]

	// [extrait:pool_usage]
	// Un futur au bout d'un NkThreadPool : la tâche du pool satisfait la promesse.
	NkThreadPool pool(4);
	NkPromise<NkString> promesseDonnees;
	NkFuture<NkString> futurDonnees = promesseDonnees.GetFuture();
	pool.Enqueue([&promesseDonnees]() { promesseDonnees.SetValue(NkString("données reçues")); });
	// Le fil qui soumet peut faire autre chose, puis récupérer le résultat
	NkPrintln("{}", futurDonnees.Get().CStr());
	pool.Shutdown();
	// [/extrait]

	// [extrait:erreur_usage]
	// Une erreur d'un fil à l'autre : le futur est prêt, mais il porte un handle d'erreur au lieu d'une valeur.
	// Le handle est opaque (void *) ; le fragment appelait une fonction qui n'existe pas, CaptureCurrentException.
	NkPromise<void> promesseErreur;
	NkFuture<void> futurErreur = promesseErreur.GetFuture();
	nk_int32 codeErreur = 41;
	NkThread travailleur([&promesseErreur, &codeErreur](void *) { promesseErreur.SetException(&codeErreur); });
	futurErreur.Wait();
	travailleur.Join();
	NkPrintln("futur prêt après SetException : {}", futurErreur.IsReady() ? "oui" : "non");
	// [/extrait]

	// [extrait:fin_de_tache_usage]
	NkPromise<void> signalFin;
	NkFuture<void> futurFin = signalFin.GetFuture();
	nk_int32 travail = 0;
	NkThread arrierePlan([&signalFin, &travail](void *) {
		travail = 7; // tâche d'arrière-plan
		signalFin.SetValue(); // Notifie la fin
	});
	futurFin.Wait(); // attend la fin sans valeur de retour
	NkPrintln("tâche terminée, travail = {}", travail);
	arrierePlan.Join();
	// [/extrait]

	// [extrait:lecteurs_usage]
	// Deux lecteurs sur le même futur : l'un attend par Get, l'autre scrute par IsReady.
	NkPromise<nk_int32> promesseLecteurs;
	NkFuture<nk_int32> futurLecteurs = promesseLecteurs.GetFuture();
	nk_int32 lu1 = 0;
	nk_int32 lu2 = 0;
	NkThread lecteur1([&futurLecteurs, &lu1](void *) { lu1 = futurLecteurs.Get(); });
	NkThread lecteur2([&futurLecteurs, &lu2](void *) {
		while (!futurLecteurs.IsReady()) {
			// travail léger
		}
		lu2 = futurLecteurs.Get(); // ne bloque pas ici
	});
	promesseLecteurs.SetValue(42); // tous les lecteurs sont notifiés
	lecteur1.Join();
	lecteur2.Join();
	NkPrintln("lecteurs : {} {}", lu1, lu2);
	// [/extrait]

	// [extrait:enchainer_usage]
	NkPromise<nk_int32> promesseEntree;
	NkPromise<nk_int32> promesseSortie;
	NkFuture<nk_int32> futurSortie = promesseSortie.GetFuture();
	NkThread chaineur([&](void *) { Enchainer(promesseEntree.GetFuture(), promesseSortie, [](nk_int32 v) { return v * 2 + 1; }); });
	promesseEntree.SetValue(20);
	chaineur.Join();
	NkPrintln("après la suite : {}", futurSortie.Get());
	// [/extrait]

	// [extrait:delai_usage]
	NkPromise<nk_int32> promesseLente;
	NkFuture<nk_int32> futurLent = promesseLente.GetFuture();
	nk_int32 resultat = 0;
	const bool dansLeDelai = EssayerAvecRepli(futurLent, -1, 30, resultat);
	NkPrintln("sans promesse satisfaite : {} (résultat {})", dansLeDelai ? "obtenu" : "repli", resultat);
	promesseLente.SetValue(9);
	const bool apres = EssayerAvecRepli(futurLent, -1, 30, resultat);
	NkPrintln("promesse satisfaite : {} (résultat {})", apres ? "obtenu" : "repli", resultat);
	// [/extrait]

	// [extrait:bonnes_pratiques_usage]
	NkPromise<nk_int32> promesseBonne;
	NkFuture<nk_int32> futurBon = promesseBonne.GetFuture();
	nk_int32 lueSansBloquer = 0;
	const bool avant = VerifierSansBloquer(futurBon, lueSansBloquer);
	NkThread transfert([&promesseBonne](void *) { Transferer(traits::NkMove(promesseBonne)); });
	transfert.Join();
	const bool apresTransfert = VerifierSansBloquer(futurBon, lueSansBloquer);
	NkPrintln("prêt avant : {}, après le transfert : {} (valeur {}), lu deux fois : {}", avant ? "oui" : "non",
	          apresTransfert ? "oui" : "non", lueSansBloquer, LireDeuxFois(futurBon));
	// [/extrait]

	// [extrait:lanceur_usage]
	LanceurDeTaches lanceur(2);
	NkFuture<nk_int32> futurs[3];
	for (nk_int32 i = 0; i < 3; ++i) {
		futurs[i] = lanceur.Soumettre([i]() { return CalculCouteux() + i; });
	}
	NkPrintln("résultats du lanceur : {} {} {}", futurs[0].Get(), futurs[1].Get(), futurs[2].Get());
	lanceur.Arreter();
	// [/extrait]
	return 0;
}
