/**
 * @file global_et_registre.cpp
 * @brief Exemple de la documentation (NKLogger) : le logger global (la macro logger), puis le registre de loggers nommés.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à global_et_registre.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkRegistry.h" // avant NkLog.h : la macro logger de NkLog.h renomme tout mot « logger » qui suit
#include "NKLogger/NkLog.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:global]
	// Le logger global : un seul pour tout le programme. Au départ, il a déjà une console et deux fichiers.
	// Ici, on enlève ces destinations et on met la nôtre : la sortie ne dépend plus de la configuration.
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	NkLog::Instance().ClearSinks();
	NkLog::Instance().AddSink(console);
	// Initialize règle son nom, son motif et son seuil. Le motif "%n" donne le nom du logger.
	NkLog::Initialize("Jeu", "[%L] %n : %v", NkLogLevel::NK_LogLevel_Info);
	logger.Info("le jeu démarre");
	logger.Info("niveau {0} chargé", 3);
	logger.Debug("ce détail est ignoré, car le seuil est Info");
	// [/extrait]

	// [extrait:chaine]
	// Named change le nom du logger global, et on peut chaîner l'appel suivant. Ce nom RESTE jusqu'au prochain Named.
	logger.Named("Reseau").Info("paquet reçu : {0} octets", 512);
	logger.Named("Jeu").Info("retour au nom Jeu");
	// [/extrait]

	// [extrait:registre]
	// Le registre garde des loggers par leur nom. GetOrCreate rend celui qui existe, ou en crée un.
	NkRegistry &registre = NkRegistry::Instance();
	NkPrintln("Audio existe : {}", registre.Exists("Audio") ? "oui" : "non");
	auto audio = registre.GetOrCreate("Audio");
	NkPrintln("Audio existe maintenant : {}", registre.Exists("Audio") ? "oui" : "non");
	NkPrintln("même logger à la deuxième demande : {}", registre.GetOrCreate("Audio").Get() == audio.Get() ? "oui" : "non");
	// [/extrait]
	return 0;
}
