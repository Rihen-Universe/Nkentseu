/**
 * @file asynchrone.cpp
 * @brief Exemple de la documentation (NKLogger) : un logger asynchrone, plusieurs destinations et une destination qui jette tout.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à asynchrone.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkAsyncSink.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkNullSink.h"
#include "NKLogger/Sinks/NkDistributingSink.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:asynchrone]
	// Un NkAsyncLogger met les messages dans une file. Un fil de travail les écrit pendant que ton programme continue.
	NkAsyncLogger journal("Asynchrone", 1024, 50);
	auto console = memory::NkMakeShared<NkConsoleSink>();
	console->SetColorEnabled(false);
	journal.AddSink(console);
	journal.SetPattern("[%L] %v");
	journal.Start();
	NkPrintln("fil de travail démarré : {}", journal.IsRunning() ? "oui" : "non");
	for (nk_int32 i = 1; i <= 3; ++i) {
		journal.Info("message asynchrone {0}", i);
	}
	journal.Flush(); // attend que la file soit vidée
	journal.Stop();
	NkPrintln("fil de travail arrêté : {}", journal.IsRunning() ? "non, il tourne" : "oui");
	// [/extrait]

	// [extrait:distribuer]
	// Un NkDistributingSink envoie chaque message à plusieurs destinations, un NkNullSink ne garde rien.
	auto vers1 = memory::NkMakeShared<NkNullSink>();
	auto vers2 = memory::NkMakeShared<NkNullSink>();
	NkDistributingSink distributeur;
	distributeur.AddSink(vers1);
	distributeur.AddSink(vers2);
	NkPrintln("destinations du distributeur : {}", distributeur.GetSinkCount());
	NkPrintln("vers1 en fait partie : {}", distributeur.ContainsSink(vers1) ? "oui" : "non");
	distributeur.RemoveSink(vers1);
	NkPrintln("après retrait : {}", distributeur.GetSinkCount());
	// [/extrait]
	return 0;
}
