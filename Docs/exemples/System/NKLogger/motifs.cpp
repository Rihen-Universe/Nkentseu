/**
 * @file motifs.cpp
 * @brief Exemple de la documentation (NKLogger) : les motifs (patterns) du formateur et les niveaux de log.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à motifs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkLogMessage.h"
#include "NKLogger/NkLogLevel.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:motif]
	// Un NkLogMessage porte un niveau, un texte, et si tu veux le fichier, la ligne, la fonction et le nom du logger.
	NkLogMessage message(NkLogLevel::NK_LogLevel_Warn, "disque presque plein", "src/stockage.cpp", 42, "VerifierEspace", "stockage");

	// Un motif décrit la forme de la ligne. Chaque lettre après % remplace une information.
	NkLoggerFormatter court("[%L] %v");
	NkLoggerFormatter nomme("%n | %l | %v");
	NkLoggerFormatter source("%s:%# dans %F : %v");
	NkPrintln("{}", court.Format(message).CStr());
	NkPrintln("{}", nomme.Format(message).CStr());
	NkPrintln("{}", source.Format(message).CStr());
	// [/extrait]

	// [extrait:changer]
	// On peut changer le motif d'un formateur déjà créé, et le relire.
	court.SetPattern("<%L> %v");
	NkPrintln("{}", court.Format(message).CStr());
	NkPrintln("motif courant : {}", court.GetPattern().CStr());
	// [/extrait]

	// [extrait:niveaux]
	// Les sept niveaux, du plus bavard au plus grave, et leurs noms.
	const NkLogLevel niveaux[7] = {NkLogLevel::NK_LogLevel_Trace, NkLogLevel::NK_LogLevel_Debug, NkLogLevel::NK_LogLevel_Info, NkLogLevel::NK_LogLevel_Warn,
								   NkLogLevel::NK_LogLevel_Error, NkLogLevel::NK_LogLevel_Critical, NkLogLevel::NK_LogLevel_Fatal};
	for (nk_int32 i = 0; i < 7; ++i) {
		NkPrintln("  {} : court {}, long {}", i, NkLogLevelToShortString(niveaux[i]), NkLogLevelToString(niveaux[i]));
	}
	NkPrintln("\"warning\" se lit comme : {}", NkLogLevelToString(NkStringToLogLevel("warning")));
	// [/extrait]
	return 0;
}
