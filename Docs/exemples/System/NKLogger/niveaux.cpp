/**
 * @file niveaux.cpp
 * @brief Exemple de la documentation (NKLogger) : NkLogLevel, d'après les fragments de NkLogLevel.h
 *        (a_compiler/NkLogLevel.md) rendus compilables : les niveaux et leurs noms, lecture d'un réglage, couleurs,
 *        filtrage, vérification des conversions, priorité entre plusieurs sources de réglage.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à niveaux.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogLevel.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu; // les fonctions sont dans nkentseu (la page écrivait nkentseu::logger, qui n'existe pas)

// [extrait:basique]
// Exemple 1 : noms longs et courts, et test d'un niveau contre un seuil.
void TraiterDonnees(NkLogLevel seuil) {
	NkPrintln("debug se dit {} et info se dit {}", NkLogLevelToString(NkLogLevel::NK_LogLevel_Debug), NkLogLevelToShortString(NkLogLevel::NK_LogLevel_Info));
	// Vérification rapide avant un message coûteux. Le fragment appelait GetCurrentLogLevel et LogTrace (inexistants).
	if (NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Trace, seuil)) {
		NkPrintln("trace activée");
	} else {
		NkPrintln("trace ignorée pour le seuil {}", NkLogLevelToString(seuil));
	}
}
// [/extrait]

// [extrait:lecture]
// Exemple 2 : un réglage lu sous forme de texte devient un niveau, avec repli sûr sur Info.
NkLogLevel LireNiveau(const char *texte) {
	const NkLogLevel niveau = NkStringToLogLevel(texte); // "warn" donne Warn
	NkPrintln("réglage « {} » : niveau {}", texte != nullptr ? texte : "(rien)", NkLogLevelToString(niveau));
	return niveau;
}
// [/extrait]

// [extrait:couleurs]
// Exemple 3 : les couleurs d'un niveau. L'affichage coloré du fragment (printf, windows.h) n'est pas repris : on montre
// les valeurs rendues, qui ne dépendent pas du terminal. Le code ANSI commence par le caractère d'échappement.
void MontrerCouleurs() {
	const NkLogLevel niveaux[3] = {NkLogLevel::NK_LogLevel_Info, NkLogLevel::NK_LogLevel_Warn, NkLogLevel::NK_LogLevel_Error};
	for (nk_int32 i = 0; i < 3; ++i) {
		const NkString ansi(NkLogLevelToANSIColor(niveaux[i]));
		NkPrintln("{} : code ANSI de {} caractères, commence par ESC : {}, couleur Windows {}", NkLogLevelToShortString(niveaux[i]),
			static_cast<nk_uint64>(ansi.Length()), ansi.Length() > 0 && ansi[0] == '\033' ? "oui" : "non", NkLogLevelToWindowsColor(niveaux[i]));
	}
}
// [/extrait]

// [extrait:filtre]
// Exemple 4 : un filtre à seuil réglable. NKENTSEU_LOGGER_API_INLINE et NkLogEntry du fragment n'existent pas pour un
// type utilisateur : une fonction membre ordinaire suffit.
class FiltreDeJournal {
	public:
		explicit FiltreDeJournal(NkLogLevel minimum) : mMinimum(minimum) {}
		bool Accepte(NkLogLevel niveau) const { return NkLogLevelIsEnabled(niveau, mMinimum); }
		void FixerMinimum(NkLogLevel niveau) { mMinimum = niveau; }
		NkLogLevel Minimum() const { return mMinimum; }

	private:
		NkLogLevel mMinimum;
};
// [/extrait]

// [extrait:priorites]
// Exemple 6 : un niveau choisi parmi plusieurs sources, de la plus prioritaire à la moins prioritaire. Le fragment
// lisait la ligne de commande, l'environnement (getenv) et NkConfig, qui n'existent pas ; l'exemple reçoit les valeurs.
NkLogLevel ResoudreNiveau(const char *ligneDeCommande, const char *environnementModule, const char *environnementGlobal, const char *fichier) {
	if (ligneDeCommande != nullptr) {
		return NkStringToLogLevel(ligneDeCommande);
	}
	if (environnementModule != nullptr) {
		return NkStringToLogLevel(environnementModule);
	}
	if (environnementGlobal != nullptr) {
		return NkStringToLogLevel(environnementGlobal);
	}
	if (fichier != nullptr) {
		return NkStringToLogLevel(fichier);
	}
	return NkLogLevel::NK_LogLevel_Info; // valeur par défaut
}
// [/extrait]

int main() {
	// [extrait:basique_usage]
	TraiterDonnees(NkLogLevel::NK_LogLevel_Info);
	TraiterDonnees(NkLogLevel::NK_LogLevel_Trace);
	// [/extrait]

	// [extrait:lecture_usage]
	(void)LireNiveau("warn");
	(void)LireNiveau("ERROR");
	(void)LireNiveau("n'importe quoi");
	(void)LireNiveau(nullptr);
	// [/extrait]

	// [extrait:couleurs_usage]
	MontrerCouleurs();
	// [/extrait]

	// [extrait:filtre_usage]
	{
		FiltreDeJournal filtre(NkLogLevel::NK_LogLevel_Warn);
		NkPrintln("filtre Warn : Info accepté {}, Error accepté {}", filtre.Accepte(NkLogLevel::NK_LogLevel_Info) ? "oui" : "non",
			filtre.Accepte(NkLogLevel::NK_LogLevel_Error) ? "oui" : "non");
		filtre.FixerMinimum(NkLogLevel::NK_LogLevel_Debug);
		NkPrintln("filtre Debug : Info accepté {}, minimum {}", filtre.Accepte(NkLogLevel::NK_LogLevel_Info) ? "oui" : "non",
			NkLogLevelToString(filtre.Minimum()));
	}
	// [/extrait]

	// [extrait:verifications_usage]
	// Exemple 5 : les assertions du fragment, comptées au lieu d'être arrêtées (assert est de <cassert>).
	{
		nk_int32 reussies = 0;
		nk_int32 total = 0;
		auto verifier = [&reussies, &total](bool condition) {
			++total;
			if (condition) {
				++reussies;
			}
		};
		verifier(NkStringToLogLevel(NkLogLevelToString(NkLogLevel::NK_LogLevel_Error)) == NkLogLevel::NK_LogLevel_Error); // aller-retour
		verifier(NkStringToLogLevel("WARNING") == NkLogLevel::NK_LogLevel_Warn);
		verifier(NkStringToLogLevel("warning") == NkLogLevel::NK_LogLevel_Warn);
		verifier(NkStringToLogLevel("WaRnInG") == NkLogLevel::NK_LogLevel_Warn);
		verifier(NkStringToLogLevel("warn") == NkLogLevel::NK_LogLevel_Warn);
		verifier(NkString(NkLogLevelToShortString(NkLogLevel::NK_LogLevel_Critical)) == "CRT");
		verifier(NkShortStringToLogLevel("FTL") == NkLogLevel::NK_LogLevel_Fatal);
		verifier(NkStringToLogLevel(nullptr) == NkLogLevel::NK_LogLevel_Info);
		verifier(NkStringToLogLevel("invalid_level") == NkLogLevel::NK_LogLevel_Info);
		verifier(NkShortStringToLogLevel("XYZ") == NkLogLevel::NK_LogLevel_Info);
		verifier(NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Error, NkLogLevel::NK_LogLevel_Warn));
		verifier(!NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Debug, NkLogLevel::NK_LogLevel_Info));
		verifier(NkLogLevelIsEnabled(NkLogLevel::NK_LogLevel_Info, NkLogLevel::NK_LogLevel_Info));
		NkPrintln("conversions : {} vérifications réussies sur {}", reussies, total);
	}
	// [/extrait]

	// [extrait:priorites_usage]
	NkPrintln("ligne de commande l'emporte : {}", NkLogLevelToString(ResoudreNiveau("error", "debug", "trace", "warn")));
	NkPrintln("sans ligne de commande, l'environnement du module : {}", NkLogLevelToString(ResoudreNiveau(nullptr, "debug", "trace", "warn")));
	NkPrintln("sinon l'environnement global : {}", NkLogLevelToString(ResoudreNiveau(nullptr, nullptr, "trace", "warn")));
	NkPrintln("sinon le fichier : {}", NkLogLevelToString(ResoudreNiveau(nullptr, nullptr, nullptr, "warn")));
	NkPrintln("sinon le défaut : {}", NkLogLevelToString(ResoudreNiveau(nullptr, nullptr, nullptr, nullptr)));
	// [/extrait]
	return 0;
}
