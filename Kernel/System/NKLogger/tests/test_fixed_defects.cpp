// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_fixed_defects.cpp
// =============================================================================
// Description :
//   Défauts du code de NKLogger corrigés, chacun avec son essai (rouge avant la correction, vert après).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKLogger/NkLogger.h"
#include "NKLogger/NkLoggerFormatter.h"
#include "NKLogger/NkRegistry.h"
#include "NKLogger/Sinks/NkConsoleSink.h"
#include "NKLogger/Sinks/NkDistributingSink.h"

using namespace nkentseu;

// Initialize() prenait le verrou du registre puis appelait CreateDefaultLogger(), qui appelait Register(), qui
// reprenait le même verrou (non récursif) : le fil appelant s'interbloquait. Avant la correction cet essai ne rend
// jamais la main.
TEST_CASE(NKLoggerRegistry, InitializeReturns) {
	NkRegistry::Initialize();
	ASSERT_TRUE(NkRegistry::Instance().GetDefaultLogger().IsValid());
}

// NkLogger a des fonctions virtuelles : son destructeur doit l'être aussi, sinon détruire un dérivé par un NkLogger*
// perd le destructeur du dérivé (comportement indéfini). Avant la correction le drapeau restait faux.
static bool gDerivedDestroyed = false;

class NkDerivedLoggerProbe : public NkLogger {
	public:
		NkDerivedLoggerProbe() : NkLogger("essai") {
		}

		~NkDerivedLoggerProbe() {
			gDerivedDestroyed = true;
		}
};

TEST_CASE(NKLoggerLogger, VirtualDestructor) {
	gDerivedDestroyed = false;
	NkLogger *testLogger = new NkDerivedLoggerProbe();
	delete testLogger;
	ASSERT_TRUE(gDerivedDestroyed);
}

// Les motifs NK_JSON_PATTERN et NK_DETAILED_PATTERN écrivaient la fonction avec %f, qui est la fraction de
// microsecondes (la fonction est %F) : le champ "function" contenait un nombre. Avant la correction la fonction était
// absente de la ligne.
TEST_CASE(NKLoggerFormatter, JsonPatternWritesFunction) {
	NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "x", "serveur.cpp", 42, "TraiterRequete", "essai");
	message.timestamp = 1705329045123000000ULL;
	NkLoggerFormatter json(NkLoggerFormatter::NK_JSON_PATTERN);
	ASSERT_TRUE(json.Format(message, false).Find("\"function\":\"TraiterRequete\"") != NkString::npos);
	NkLoggerFormatter detaille(NkLoggerFormatter::NK_DETAILED_PATTERN);
	ASSERT_TRUE(detaille.Format(message, false).Find("in TraiterRequete]") != NkString::npos);
}

// NkDistributingSink : SetPattern() ne touchait que les sinks déjà ajoutés, et AddSink() acceptait le même sink deux
// fois (chaque message partait en double). Avant la correction : le motif restait celui par défaut et le compte
// valait 2.
TEST_CASE(NKLoggerDistributingSink, PatternKeptWithoutDuplicate) {
	NkDistributingSink distributeur;
	distributeur.SetPattern("D: %v");
	auto console = memory::NkMakeShared<NkConsoleSink>();
	distributeur.AddSink(console);
	distributeur.AddSink(console);
	ASSERT_EQUAL(static_cast<usize>(1), distributeur.GetSinkCount());
	ASSERT_TRUE(console->GetPattern() == "D: %v");
}

// Le « Z » des motifs JSON et ISO 8601 annonce de l'UTC : l'heure doit être convertie en UTC (elle restait locale).
// 1705329045 s = 2024-01-15 14:30:45 UTC. Sans le Z, l'heure reste locale.
TEST_CASE(NKLoggerFormatter, ZAnnouncesUtc) {
	NkLogMessage message(NkLogLevel::NK_LogLevel_Info, "x", "serveur.cpp", 42, "F", "essai");
	message.timestamp = 1705329045123000000ULL;
	NkLoggerFormatter iso(NkLoggerFormatter::NK_ISO8601_PATTERN);
	ASSERT_TRUE(iso.Format(message, false).Find("2024-01-15T14:30:45.123000Z") != NkString::npos);
	NkLoggerFormatter json(NkLoggerFormatter::NK_JSON_PATTERN);
	ASSERT_TRUE(json.Format(message, false).Find("\"time\":\"2024-01-15T14:30:45.123000Z\"") != NkString::npos);
}

// LogInternal recopiait le motif du logger dans le formateur de chaque sink avant chaque message : un SetPattern fait
// sur un sink était écrasé. Maintenant un sink qui a son propre motif le garde ; un sink sans motif propre suit le
// logger.
TEST_CASE(NKLoggerLogger, SinkOwnPatternHonored) {
	NkLogger testLogger("essai7");
	testLogger.SetPattern("LOGGER: %v");
	auto clean = memory::NkMakeShared<NkConsoleSink>();
	clean->SetColorEnabled(false);
	clean->SetPattern("SINK: %v");
	auto suiveur = memory::NkMakeShared<NkConsoleSink>();
	suiveur->SetColorEnabled(false);
	testLogger.AddSink(clean);
	testLogger.AddSink(suiveur);
	testLogger.Info("message");
	ASSERT_TRUE(clean->GetPattern() == "SINK: %v");
	ASSERT_TRUE(suiveur->GetPattern() == "LOGGER: %v");
	testLogger.SetPattern("AUTRE: %v");
	testLogger.Info("message");
	ASSERT_TRUE(clean->GetPattern() == "SINK: %v");
	ASSERT_TRUE(suiveur->GetPattern() == "AUTRE: %v");
}
