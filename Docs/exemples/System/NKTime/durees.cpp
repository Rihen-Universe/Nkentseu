/**
 * @file durees.cpp
 * @brief Exemple de la documentation (NKTime) : dire une durée avec NkDuration (calcul exact en nanosecondes entières).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à durees.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTime/NkDuration.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:creer]
	// Chaque unité a sa fabrique. Avec un entier, écris le nombre avec LL (int64) : un simple 90 est ambigu
	// entre la version entière et la version à virgule.
	NkDuration minutes = NkDuration::FromMinutes(90LL);
	NkDuration secondes = NkDuration::FromSeconds(1.5);   // un nombre à virgule est accepté
	NkDuration rien = NkDuration::Zero();
	NkPrintln("90 minutes : {}", minutes.ToString().CStr());
	NkPrintln("1,5 seconde : {}", secondes.ToString().CStr());
	NkPrintln("zéro : {}", rien.ToString().CStr());
	// [/extrait]

	// [extrait:lire]
	// ToXxx() rend un entier (il coupe), ToXxxF() rend un nombre à virgule.
	NkDuration duree = NkDuration::FromMinutes(90LL) + NkDuration::FromSeconds(30LL);
	NkPrintln("millisecondes : {}", duree.ToMilliseconds());
	NkPrintln("heures entières : {}", duree.ToHours());
	NkPrintln("heures avec virgule : {}", duree.ToHoursF());
	NkPrintln("nanosecondes : {}", duree.ToNanoseconds());
	// [/extrait]

	// [extrait:texte]
	// ToString() choisit l'unité la plus lisible. ToStringPrecise() donne toujours les nanosecondes.
	NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromSeconds(3LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromHours(5LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromDays(2LL).ToString().CStr());
	NkPrintln("{}", NkDuration::FromMilliseconds(250LL).ToStringPrecise().CStr());
	// [/extrait]

	// [extrait:calcul]
	// On additionne, on soustrait, on multiplie par un nombre, on divise par un nombre.
	NkDuration heure = NkDuration::FromHours(1LL);
	NkDuration quart = NkDuration::FromMinutes(15LL);
	NkPrintln("heure + quart = {}", (heure + quart).ToString().CStr());
	NkPrintln("heure - quart = {}", (heure - quart).ToString().CStr());
	NkPrintln("quart * 3 = {}", (quart * 3.0).ToString().CStr());
	NkPrintln("heure / 4 = {}", (heure / 4.0).ToString().CStr());
	// Diviser une durée par une durée donne un nombre : combien de fois l'une tient dans l'autre.
	NkPrintln("heure / quart = {}", heure / quart);
	// [/extrait]

	// [extrait:signe]
	// Une durée peut être négative.
	NkDuration retard = quart - heure;
	NkPrintln("négative : {}", retard.IsNegative());
	NkPrintln("valeur : {}", retard.ToString().CStr());
	NkPrintln("valeur absolue : {}", retard.Abs().ToString().CStr());
	NkPrintln("nulle : {}, positive : {}", rien.IsZero(), heure.IsPositive());
	// [/extrait]

	// [extrait:comparer]
	// Les six comparaisons existent.
	NkPrintln("quart < heure : {}", quart < heure);
	NkPrintln("quart == 15 minutes : {}", quart == NkDuration::FromSeconds(900LL));
	NkPrintln("la plus grande valeur possible : {}", NkDuration::Max().ToString().CStr());
	// [/extrait]
	return 0;
}
