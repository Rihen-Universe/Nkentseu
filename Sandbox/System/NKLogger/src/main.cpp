// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
//
// main.cpp (Sandbox/System/NKLogger, projet SandboxNKLogger)
// =============================================================================
// Description :
//   Bac à sable du module NKLogger : prouve que le module se compile, se lie
//   et s'exécute, par le journal par défaut puis par un journal nommé.
//
// Caractéristiques :
//   - Aucune vérification automatique : le résultat se lit dans la sortie du
//     journal, et le programme rend toujours 0.
//   - Niveau Debug et motif détaillé, pour que chaque message sorte avec sa
//     source (fichier, ligne, fonction).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include "NKLogger/NkRegistry.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/NkLogLevel.h"

using namespace nkentseu;

/**
 * @brief Point d'entrée du bac à sable : un passage par chaque porte publique de NKLogger.
 *
 * L'ordre compte : le journal par défaut est configuré avant le premier message,
 * et fermé après le dernier, pour que tout soit écrit avant la sortie.
 *
 * @return Toujours 0 : le programme ne juge rien, une panne se voit à la
 *         compilation, à l'édition de liens ou dans la sortie du journal.
 * @note Ce n'est pas un banc : aucun critère d'échec n'est codé ici.
 */
int main() {
	// Le niveau Debug est choisi pour que rien ne soit filtré : le défaut de
	// NkLog::Initialize est Info.
	NkLog::Initialize("sandbox-logger", NkLoggerFormatter::NK_DETAILED_PATTERN, NkLogLevel::NK_LogLevel_Debug);

	// « logger » est la macro de NkLog.h : elle attache le fichier, la ligne et
	// la fonction d'appel au message. Le second appel éprouve le format {0}.
	logger.Info("SandboxNKLogger start");
	logger.Warn("value={0}", 42);

	// Un journal nommé, distinct du journal par défaut : la seconde porte.
	memory::NkSharedPtr<NkLogger> core = CreateLogger("core-sandbox");

	// Garde contre un pointeur nul. À vérifier : NkRegistry.h ne dit pas si
	// CreateLogger peut échouer.
	if (core) {
		core->Info("Core logger ready");
	}

	// Passe par la conversion du niveau en texte, exportée par NkLogLevel.h.
	const char *lvlText = NkLogLevelToString(NkLogLevel::NK_LogLevel_Info);
	logger.Info("[SandboxNKLogger] level={0}", lvlText);

	// Vide les sorties avant de quitter : sans cela, la persistance des derniers
	// messages repose sur le seul destructeur.
	NkLog::Shutdown();
	return 0;
}
