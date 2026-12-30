/**
 * @file registre.cpp
 * @brief Exemple de la documentation (NKLogger) : NkRegistry, d'après le fragment de NkRegistry.h (a_compiler/NkRegistry.md)
 *        rendu compilable, puis le reste de l'interface du registre : enregistrer, chercher, niveau et motif globaux,
 *        logger par défaut, fonctions globales.
 * @details Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à registre.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkRegistry.h"
#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:fragment]
	// Le fragment de la page : le registre crée un logger nommé. La page écrivait NkRegistry::CreateLogger, qui
	// n'existe pas : CreateLogger est une fonction libre (elle appelle GetOrCreate du registre). Un logger créé par le
	// registre n'a AUCUNE destination : on lui en donne une pour voir ses messages.
	// NkRegistry::Initialize() se bloque à jamais (défaut du CODE, signalé : il tient le mutex puis le reprend dans
	// Register) : l'exemple s'en passe, le registre se crée tout seul au premier usage.
	memory::NkSharedPtr<NkLogger> core = CreateLogger("core");
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	if (core) {
		core->AddSink(console);
		core->SetPattern("[%L] %n : %v");
		core->Info("Registry OK");
	}
	// [/extrait]

	// [extrait:recherche]
	NkRegistry &registre = NkRegistry::Instance();
	auto reseau = registre.GetOrCreate("reseau");
	auto audio = registre.GetOrCreate("audio");
	NkPrintln("loggers : {}", static_cast<nk_uint64>(registre.GetLoggerCount()));
	NkVector<NkString> noms = registre.GetLoggerNames();
	for (usize i = 0; i < noms.Size(); ++i) {
		if (noms[i] == "core" || noms[i] == "reseau" || noms[i] == "audio") {
			NkPrintln("  nom : {}", noms[i].CStr());
		}
	}
	NkPrintln("core existe : {}, video existe : {}", registre.Exists("core") ? "oui" : "non", registre.Exists("video") ? "oui" : "non");
	NkPrintln("même objet pour GetOrCreate et Get : {}", registre.Get("audio").Get() == audio.Get() ? "oui" : "non");
	NkPrintln("Get d'un nom inconnu : {}", registre.Get("video") ? "trouvé" : "absent");
	// [/extrait]

	// [extrait:enregistrer]
	// Register refuse un nom déjà pris ; Unregister retire par le nom.
	auto personnel = memory::NkMakeShared<NkLogger>("personnel");
	const bool premiere = registre.Register(personnel);
	const bool doublon = registre.Register(memory::NkMakeShared<NkLogger>("personnel"));
	NkPrintln("Register : {}, doublon : {}", premiere ? "accepté" : "refusé", doublon ? "accepté" : "refusé");
	NkPrintln("Unregister : {}, puis existe : {}", registre.Unregister("personnel") ? "oui" : "non", registre.Exists("personnel") ? "oui" : "non");
	// [/extrait]

	// [extrait:global]
	// Niveau et motif globaux : appliqués aux loggers créés ensuite par le registre.
	registre.SetGlobalLevel(NkLogLevel::NK_LogLevel_Warn);
	registre.SetGlobalPattern("[%L] %v");
	auto neuf = registre.GetOrCreate("neuf");
	NkPrintln("niveau du nouveau logger : {}, il laisse passer Info : {}, Error : {}", NkLogLevelToString(neuf->GetLevel()),
		neuf->ShouldLog(NkLogLevel::NK_LogLevel_Info) ? "oui" : "non", neuf->ShouldLog(NkLogLevel::NK_LogLevel_Error) ? "oui" : "non");
	NkPrintln("niveau global relu : {}, motif global relu : {}", NkLogLevelToString(registre.GetGlobalLevel()), registre.GetGlobalPattern().CStr());
	// [/extrait]

	// [extrait:defaut]
	auto principal = memory::NkMakeShared<NkLogger>("principal");
	principal->AddSink(console);
	principal->SetPattern("[%L] %n : %v");
	registre.SetDefaultLogger(principal);
	GetDefaultLogger()->Warn("message par le logger par défaut");
	NkPrintln("GetDefaultLogger rend le logger fixé : {}", GetDefaultLogger().Get() == principal.Get() ? "oui" : "non");
	// [/extrait]

	// [extrait:fonctions]
	NkPrintln("GetLogger(\"core\") trouvé : {}", GetLogger("core") ? "oui" : "non");
	Drop("core");
	NkPrintln("après Drop : {}", GetLogger("core") ? "présent" : "absent");
	registre.FlushAll();
	DropAll();
	NkPrintln("après DropAll : {} logger(s)", static_cast<nk_uint64>(registre.GetLoggerCount()));
	NkRegistry::Shutdown();
	// [/extrait]
	return 0;
}
