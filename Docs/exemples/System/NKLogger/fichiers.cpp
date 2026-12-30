/**
 * @file fichiers.cpp
 * @brief Exemple de la documentation (NKLogger) : écrire le journal dans un fichier, puis dans des fichiers qui tournent.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à fichiers.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKLogger/Sinks/NkRotatingFileSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"
#include <stdio.h>

using namespace nkentseu;

// Petite aide : affiche les lignes d'un fichier texte, ou dit qu'il n'existe pas.
static void MontrerFichier(const char *chemin) {
	FILE *fichier = ::fopen(chemin, "rb");
	if (fichier == nullptr) {
		NkPrintln("  {} : absent", chemin);
		return;
	}
	NkPrintln("  {} :", chemin);
	char ligne[256];
	while (::fgets(ligne, sizeof(ligne), fichier) != nullptr) {
		for (char *c = ligne; *c != '\0'; ++c) {
			if (*c == '\n' || *c == '\r') {
				*c = '\0'; // retire la fin de ligne
				break;
			}
		}
		NkPrintln("    {}", ligne);
	}
	::fclose(fichier);
}

// Petite aide : dit si un fichier existe.
static bool Existe(const char *chemin) {
	FILE *fichier = ::fopen(chemin, "rb");
	if (fichier == nullptr) {
		return false;
	}
	::fclose(fichier);
	return true;
}

int main() {
	// [extrait:fichier]
	// Un NkFileSink écrit dans un fichier. Le second paramètre vrai efface l'ancien contenu au départ.
	NkLogger journal("Fichier");
	auto sinkFichier = memory::NkMakeShared<NkFileSink>("Build/DocExemples/journal.log", true);
	journal.AddSink(sinkFichier);
	journal.SetPattern("[%L] %v");
	journal.Info("premier message");
	journal.Warn("deuxième message");
	journal.Error("troisième message");
	journal.Flush(); // force l'écriture sur le disque
	MontrerFichier("Build/DocExemples/journal.log");
	NkPrintln("taille : {} octets", sinkFichier->GetFileSize());
	// [/extrait]

	// [extrait:tournant]
	// Un NkRotatingFileSink change de fichier quand il devient trop gros.
	// Ici : 120 octets de limite, et 2 anciens fichiers gardés (.0 est le plus récent, il n'y aura jamais de .2).
	::remove("Build/DocExemples/tournant.log");
	::remove("Build/DocExemples/tournant.log.0");
	::remove("Build/DocExemples/tournant.log.1");
	::remove("Build/DocExemples/tournant.log.2");
	NkLogger tournant("Tournant");
	tournant.AddSink(memory::NkMakeShared<NkRotatingFileSink>("Build/DocExemples/tournant.log", 120, 2));
	tournant.SetPattern("%v");
	for (nk_int32 i = 1; i <= 22; ++i) {
		tournant.Info("message numero {0} du journal tournant", i);
	}
	tournant.Flush();
	NkPrintln("tournant.log   : {}", Existe("Build/DocExemples/tournant.log") ? "existe" : "absent");
	NkPrintln("tournant.log.0 : {}", Existe("Build/DocExemples/tournant.log.0") ? "existe" : "absent");
	NkPrintln("tournant.log.1 : {}", Existe("Build/DocExemples/tournant.log.1") ? "existe" : "absent");
	NkPrintln("tournant.log.2 : {}", Existe("Build/DocExemples/tournant.log.2") ? "existe" : "absent");
	// [/extrait]
	return 0;
}
