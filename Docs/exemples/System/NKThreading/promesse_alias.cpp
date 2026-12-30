/**
 * @file promesse_alias.cpp
 * @brief Exemple de la documentation (NKThreading) : NkPromise.h, le fichier des alias de compatibilité
 *        nkentseu::NkPromise<T> et nkentseu::NkFuture<T>, d'après les fragments de a_compiler/NkPromise.md rendus
 *        compilables : ancien et nouveau nom, alias de transition, vérification de type, fonction générique.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à promesse_alias.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKThreading/NkThread.h"
#include "NKThreading/NkPromise.h"
#include "NKThreading/NkFuture.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTraits.h"
#include "NKCore/NkTypes.h"

using nkentseu::nk_int32;
using nkentseu::nk_float64;

// [extrait:ancien_nom]
// Le code existant garde l'ancien nom : nkentseu::NkPromise<T> est un alias de nkentseu::threading::NkPromise<T>.
nk_int32 FonctionAncienne() {
	nkentseu::NkPromise<nk_int32> promesse;
	nkentseu::NkFuture<nk_int32> futur = promesse.GetFuture();
	nkentseu::threading::NkThread travailleur([&promesse](void *) { promesse.SetValue(42); });
	const nk_int32 resultat = futur.Get();
	travailleur.Join();
	return resultat;
}
// [/extrait]

// [extrait:nouveau_nom]
// Le nouveau code recommandé : le namespace cible, sans alias.
nkentseu::NkString FonctionModerne() {
	nkentseu::threading::NkPromise<nkentseu::NkString> promesse;
	nkentseu::threading::NkFuture<nkentseu::NkString> futur = promesse.GetFuture();
	nkentseu::threading::NkThread travailleur([&promesse](void *) { promesse.SetValue(nkentseu::NkString("Bonjour le monde")); });
	nkentseu::NkString resultat = futur.Get();
	travailleur.Join();
	return resultat;
}
// [/extrait]

// [extrait:migration]
// Migration progressive : un macro de contrôle défini par le projet (il n'existe pas dans NKThreading), et un
// alias de namespace qui bascule d'un nom à l'autre.
#ifndef NKENTSEU_DISABLE_LEGACY_ALIASES
	#define NKENTSEU_USE_LEGACY_ASYNC 1
#endif

#if NKENTSEU_USE_LEGACY_ASYNC
	namespace async = nkentseu;           // Ancien nom pendant la transition
#else
	namespace async = nkentseu::threading; // Nom moderne après la migration
#endif

// Code indifférent au namespace réel : il marche dans les deux cas.
nk_float64 FonctionAgnostique() {
	async::NkPromise<nk_float64> promesse;
	auto futur = promesse.GetFuture();
	promesse.SetValue(2.5);
	return futur.Get();
}
// [/extrait]

// [extrait:verification_de_type]
// Les alias pointent bien vers les types cibles (vérifié à la compilation, sans bibliothèque standard).
static_assert(nkentseu::traits::NkIsSame<nkentseu::NkPromise<nk_int32>, nkentseu::threading::NkPromise<nk_int32>>::value,
              "L'alias NkPromise<nk_int32> doit pointer vers threading::NkPromise<nk_int32>");
static_assert(nkentseu::traits::NkIsSame<nkentseu::NkFuture<void>, nkentseu::threading::NkFuture<void>>::value,
              "L'alias NkFuture<void> doit pointer vers threading::NkFuture<void>");
// [/extrait]

// [extrait:generique]
// Un modèle de fonction qui accepte les promesses des deux namespaces.
template <typename TPromesse> void TraiterAsynchrone(TPromesse &promesse, nk_int32 valeur) {
	promesse.SetValue(valeur);
}
// [/extrait]

int main() {
	// [extrait:ancien_nom_usage]
	nkentseu::NkPrintln("ancien nom : {}", FonctionAncienne());
	// [/extrait]

	// [extrait:nouveau_nom_usage]
	nkentseu::NkPrintln("nouveau nom : {}", FonctionModerne().CStr());
	// [/extrait]

	// [extrait:migration_usage]
	nkentseu::NkPrintln("valeur par l'alias de namespace async : {}", FonctionAgnostique());
	// [/extrait]

	// [extrait:verification_de_type_usage]
	// Les deux static_assert ci-dessus ont passé à la compilation.
	nkentseu::NkPrintln("alias identiques aux types cibles : oui");
	// [/extrait]

	// [extrait:generique_usage]
	nkentseu::NkPromise<nk_int32> promesseAncienne;
	TraiterAsynchrone(promesseAncienne, 100);
	nkentseu::threading::NkPromise<nk_int32> promesseModerne;
	TraiterAsynchrone(promesseModerne, 200);
	nkentseu::NkPrintln("fonction générique : {} et {}", promesseAncienne.GetFuture().Get(), promesseModerne.GetFuture().Get());
	// [/extrait]

	// [extrait:equivalence_usage]
	// Un déplacement entre l'alias et le type cible, et le futur d'une promesse neuve n'est pas prêt.
	nkentseu::NkPromise<nk_int32> ancienne;
	nkentseu::threading::NkPromise<nk_int32> moderne = nkentseu::traits::NkMove(ancienne);
	nkentseu::NkPrintln("futur d'une promesse neuve prêt : {}", moderne.GetFuture().IsReady() ? "oui" : "non");
	// [/extrait]
	return 0;
}
