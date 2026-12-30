/**
 * @file dates_et_heures.cpp
 * @brief Exemple de la documentation (NKTime) : le calendrier avec NkDate (jour), NkTime (heure du jour) et NkTimeSpan (écart).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à dates_et_heures.attendu.
 *        Aucune date du jour n'est affichée : la sortie doit rester la même demain.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTime/NkDate.h"
#include "NKTime/NkTimeOfDay.h"
#include "NKTime/NkTimeSpan.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:date]
	// Une NkDate est une date du calendrier grégorien : année, mois, jour. Elle doit être valide.
	NkDate jour(2024, 2, 29);
	NkPrintln("date : {}", jour.ToString().CStr());
	NkPrintln("année {}, mois {}, jour {}", jour.GetYear(), jour.GetMonth(), jour.GetDay());
	NkPrintln("nom du mois : {}", jour.GetMonthName().CStr());
	// [/extrait]

	// [extrait:calendrier]
	// Deux fonctions statiques répondent sans créer de date.
	NkPrintln("jours de février 2024 : {}", NkDate::DaysInMonth(2024, 2));
	NkPrintln("jours de février 2025 : {}", NkDate::DaysInMonth(2025, 2));
	NkPrintln("2000 est bissextile : {}", NkDate::IsLeapYear(2000));
	NkPrintln("1900 est bissextile : {}", NkDate::IsLeapYear(1900));
	// [/extrait]

	// [extrait:comparer_dates]
	// Les dates se comparent.
	NkDate avant(2026, 1, 15);
	NkDate apres(2026, 3, 1);
	NkPrintln("avant < apres : {}", avant < apres);
	NkPrintln("avant == apres : {}", avant == apres);
	// [/extrait]

	// [extrait:heure]
	// Une NkTime est une heure du jour : heure, minute, seconde, milliseconde.
	NkTime midi(12, 30, 15, 250);
	NkPrintln("heure : {}", midi.ToString().CStr());
	NkPrintln("{} h {} min {} s {} ms", midi.GetHour(), midi.GetMinute(), midi.GetSecond(), midi.GetMillisecond());
	// [/extrait]

	// [extrait:normaliser]
	// Une valeur trop grande est reportée sur l'unité du dessus : 75 minutes font 1 h 15.
	NkTime reporte(10, 75, 0);
	NkPrintln("10 h 75 min : {}", reporte.ToString().CStr());
	// Une addition qui dépasse minuit repart de zéro.
	NkTime tard(23, 0, 0);
	NkTime lendemain = tard + NkTime(2, 0, 0);
	NkPrintln("23 h + 2 h : {}", lendemain.ToString().CStr());
	// [/extrait]

	// [extrait:ecart]
	// Un NkTimeSpan est un écart de temps signé, avec jours, heures, minutes, secondes.
	NkTimeSpan trajet(1, 2, 30, 0);   // 1 jour, 2 heures, 30 minutes, 0 seconde
	NkPrintln("écart : {}", trajet.ToString().CStr());
	NkPrintln("{} j {} h {} min", trajet.GetDays(), trajet.GetHours(), trajet.GetMinutes());
	NkPrintln("total en secondes : {}", trajet.ToSeconds());
	// [/extrait]

	// [extrait:fabriques]
	// Les fabriques prennent un seul nombre entier. Écris-le avec LL (int64).
	NkTimeSpan deux_jours = NkTimeSpan::FromDays(2LL);
	NkTimeSpan quarante_neuf = NkTimeSpan::FromHours(49LL);
	NkPrintln("2 jours : {}", deux_jours.ToString().CStr());
	NkPrintln("49 heures : {}", quarante_neuf.ToString().CStr());
	NkPrintln("49 heures, partie heures : {} (le reste après 2 jours)", quarante_neuf.GetHours());
	NkPrintln("-90 minutes : {}", NkTimeSpan::FromMinutes(-90LL).ToString().CStr());
	// [/extrait]

	// [extrait:calcul_ecart]
	// Les opérateurs + et / rendent un nouvel écart. Add, Subtract, Multiply et Divide modifient l'écart lui-même.
	NkTimeSpan somme = deux_jours + NkTimeSpan::FromHours(3LL);
	NkTimeSpan moitie = deux_jours / 2.0;
	NkPrintln("2 jours + 3 heures : {}", somme.ToString().CStr());
	NkPrintln("2 jours / 2 : {}", moitie.ToString().CStr());
	NkPrintln("2 jours < 49 heures : {}", deux_jours < quarante_neuf);
	// [/extrait]
	return 0;
}
