/**
 * @file fuseaux_et_horloge_murale.cpp
 * @brief Exemple de la documentation (NKTime) : les fuseaux horaires (NkTimeZone) et l'horloge du calendrier (NkSystemClock).
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fuseaux_et_horloge_murale.attendu.
 *        L'heure du jour change : l'exemple n'affiche que des formes et des comparaisons qui restent vraies.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKTime/NkTimeZone.h"
#include "NKTime/NkSystemClock.h"
#include "NKTime/NkDate.h"
#include "NKTime/NkTimeOfDay.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:fuseaux]
	// Trois façons d'obtenir un fuseau : le fuseau de la machine, UTC, ou un écart fixe écrit en texte.
	NkTimeZone local = NkTimeZone::GetLocal();
	NkTimeZone utc = NkTimeZone::GetUtc();
	NkTimeZone inde = NkTimeZone::FromName(NkString("UTC+5:30"));
	NkPrintln("UTC : {}", utc.GetName().CStr());
	NkPrintln("fuseau fixe : {}, écart {} secondes", inde.GetName().CStr(), inde.GetFixedOffsetSeconds());
	NkPrintln("la machine a un fuseau : {}", local.GetName().Length() > 0);
	// [/extrait]

	// [extrait:convertir]
	// ToLocal passe de UTC à l'heure du fuseau. ToUtc fait le chemin inverse. Il faut aussi donner une date.
	NkDate jour(2026, 1, 1);
	NkTime en_utc(10, 0, 0);
	NkTime chez_eux = inde.ToLocal(en_utc, jour);
	NkTime retour = inde.ToUtc(chez_eux, jour);
	NkPrintln("10 h UTC devient : {}", chez_eux.ToString().CStr());
	NkPrintln("et revient à : {}", retour.ToString().CStr());
	NkPrintln("écart à cette date : {}", inde.GetUtcOffset(jour).ToString().CStr());
	// [/extrait]

	// [extrait:ete]
	// Un fuseau fixe ne change pas avec l'heure d'été. UTC non plus.
	NkPrintln("UTC a l'heure d'été en juillet : {}", utc.IsDaylightSavingTime(NkDate(2026, 7, 1)));
	NkPrintln("fuseau fixe a l'heure d'été en juillet : {}", inde.IsDaylightSavingTime(NkDate(2026, 7, 1)));
	// [/extrait]

	// [extrait:nom_inconnu]
	// FromName ne connaît que UTC, GMT, Z et les écarts de la forme UTC+h ou UTC+h:mm.
	// Un nom comme Europe/Paris n'est pas reconnu : tu obtiens le fuseau de la machine.
	NkTimeZone inconnu = NkTimeZone::FromName(NkString("Europe/Paris"));
	NkPrintln("même genre que le fuseau de la machine : {}", inconnu.GetKind() == local.GetKind());
	// [/extrait]

	// [extrait:murale]
	// NkSystemClock donne l'heure du calendrier. Elle sert à dater, jamais à mesurer une durée (elle peut reculer).
	NkSystemDateTime maintenant = NkSystemClock::UtcNow();
	NkPrintln("lecture réussie : {}", maintenant.valid);
	NkPrintln("année plausible : {}", maintenant.year >= 2026);
	NkPrintln("mois entre 1 et 12 : {}", maintenant.month >= 1 && maintenant.month <= 12);
	NkPrintln("secondes Unix positives : {}", NkSystemClock::UnixSeconds() > 0);
	// [/extrait]

	// [extrait:horodatage]
	// StampCompact écrit un texte AAAAMMJJ_HHMMSS, pratique pour nommer un fichier.
	char nom[32];
	bool ok = NkSystemClock::StampCompact(nom, sizeof(nom), true);
	NkString texte(nom);
	NkPrintln("écrit : {}", ok);
	NkPrintln("longueur : {}", texte.Length());
	NkPrintln("séparateur à la position 8 : {}", nom[8] == '_');
	// [/extrait]
	return 0;
}
