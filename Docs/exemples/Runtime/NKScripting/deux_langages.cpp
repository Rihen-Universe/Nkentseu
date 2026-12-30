/**
 * @file deux_langages.cpp
 * @brief Exemple de la documentation (NKScripting) : le MÊME code C++ pilote une classe écrite en Lua puis en Python.
 * @details Les natives, le chargement, la création d'une instance, l'appel par nom, la méthode absente et l'erreur passent par
 *          la seule interface NkScriptMachine. Compilé et exécuté à chaque construction de la documentation ; sa sortie est
 *          comparée à deux_langages.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKScripting/NkScriptMachine.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::scripting;

namespace {

	// La native « Journal » : écrit son premier argument (un texte) et compte ses appels dans `data`. Ne rend rien.
	bool Journal(void *data, const NkValue *args, uint32 argCount, NkValue &result) {
		(void)result;
		int32 *appels = static_cast<int32 *>(data);
		++*appels;
		NkPrintln("  [script] {}", (argCount > 0u && args[0].text != nullptr) ? args[0].text : "");
		return true;
	}

	// La native « Plafond » : rend son argument, mais refuse un nombre au-dessus de 100. Un refus (false) devient une
	// erreur DANS le script ; son texte est `result.text`.
	bool Plafond(void *data, const NkValue *args, uint32 argCount, NkValue &result) {
		(void)data;
		if (argCount < 1u || args[0].x > 100.0) {
			result.text = "au-dessus de 100";
			return false;
		}
		result = NkValue::Integer(static_cast<int64>(args[0].x));
		return true;
	}

	const char *NomDuResultat(NkCallResult r) {
		switch (r) {
			case NkCallResult::NK_CallResult_Done:
				return "faite";
			case NkCallResult::NK_CallResult_Missing:
				return "absente";
			default:
				return "erreur";
		}
	}

	// Le parcours commun : il ne sait pas quel langage il pilote. Rend vrai si chaque étape donne ce qu'on attend.
	bool Piloter(const char *langage, const char *section, const char *source, const char *sourceFausse) {
		NkScriptMachine *machine = NkCreateMachine(langage);
		if (machine == nullptr || !machine->IsReady()) {
			NkPrintln("{} : machine absente de cette construction", langage);
			NkDestroyMachine(machine);
			return false;
		}
		NkPrintln("== machine « {} »", machine->Language());

		// Les natives d'abord : la machine garde le nom, la fonction et la donnée de chacune.
		int32 appels = 0;
		const NkNative natives[2] = {{"Journal", &Journal, &appels}, {"Plafond", &Plafond, nullptr}};
		const bool nativesOk = machine->SetNatives("jeu", "Script", natives, 2u);

		// Le texte déclare la classe Porte ; NkSectionClassName tire le même nom du nom de la section.
		const bool chargeOk = machine->Load(section, source);
		char classe[32] = {};
		NkSectionClassName(section, classe, 32u);
		NkPrintln("natives posées : {} ; chargé : {} ; classe « {} » connue : {}", nativesOk ? "oui" : "non",
				  chargeOk ? "oui" : "non", static_cast<const char *>(classe), machine->HasClass(classe) ? "oui" : "non");

		void *porte = machine->Create(classe);

		// Un appel par nom, avec un argument entier, et la valeur rendue.
		NkValue force = NkValue::Integer(21);
		NkValue rendu;
		const NkCallResult r1 = machine->CallWithValue(porte, "Ouvrir", &force, 1u, rendu);
		const int64 valeur = static_cast<int64>(rendu.x);
		NkPrintln("Ouvrir(21) : {}, rend {} ; Journal appelée {} fois", NomDuResultat(r1), valeur, appels);

		// Une méthode que la classe n'a pas : ce n'est pas une erreur.
		const NkCallResult r2 = machine->Call(porte, "Fermer", nullptr, 0u);
		NkPrintln("Fermer() : {}", NomDuResultat(r2));

		// Ouvrir(80) demande Plafond(160) : la native refuse, l'appel rend une erreur, LastError la dit.
		NkValue trop = NkValue::Integer(80);
		const NkCallResult r3 = machine->Call(porte, "Ouvrir", &trop, 1u);
		NkPrintln("Ouvrir(80) : {} ; l'erreur cite le refus : {}", NomDuResultat(r3),
				  NkStringView(machine->LastError()).Contains("au-dessus de 100") ? "oui" : "non");
		machine->Release(porte);

		// Un texte faux ne se charge pas, et la machine reste utilisable.
		const bool fauxCharge = machine->Load("Casse", sourceFausse);
		NkPrintln("texte faux chargé : {} ; erreur non vide : {}", fauxCharge ? "oui" : "non",
				  machine->LastError()[0] != '\0' ? "oui" : "non");

		NkDestroyMachine(machine);
		return nativesOk && chargeOk && porte != nullptr && r1 == NkCallResult::NK_CallResult_Done && valeur == 42 &&
			   appels == 2 && r2 == NkCallResult::NK_CallResult_Missing && r3 == NkCallResult::NK_CallResult_Error &&
			   !fauxCharge;
	}

} // namespace

int main() {
	// Le langage se lit dans le nom d'un script : son extension, ou un préfixe « langage: ».
	NkPrintln("Contenu/Scripts/Porte.lua -> {}", NkLanguageFromName("Contenu/Scripts/Porte.lua"));
	NkPrintln("py:Porte -> {}", NkLanguageFromName("py:Porte"));

	const char *lua = "local Porte = jeu.Script(\"Porte\")\n"
					  "function Porte:Ouvrir(force)\n"
					  "  jeu.Journal(\"la porte s'ouvre, force \" .. force)\n"
					  "  return jeu.Plafond(force * 2)\n"
					  "end\n";
	const char *python = "class Porte(jeu.Script):\n"
						 "    def Ouvrir(self, force):\n"
						 "        jeu.Journal(\"la porte s'ouvre, force \" + str(force))\n"
						 "        return jeu.Plafond(force * 2)\n";

	const bool luaOk = Piloter("lua", "Contenu/Scripts/Porte.lua", lua, "function (");
	const bool pyOk = Piloter("py", "Contenu/Scripts/Porte.py", python, "def (:");
	NkPrintln("les deux langages : {}", (luaOk && pyOk) ? "conformes" : "NON conformes");
	return (luaOk && pyOk) ? 0 : 1;
}
