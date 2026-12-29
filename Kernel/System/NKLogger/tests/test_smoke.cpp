// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_smoke.cpp
// =============================================================================
// Description :
//   Essai de fumée de NKLogger : conversion des niveaux et formatage d'un message.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKLogger/NkLogLevel.h"
#include "NKLogger/NkLoggerFormatter.h" // NkFormatter -> NkLoggerFormatter (2026-09-04)
#include "NKLogger/NkLogMessage.h"

using namespace nkentseu;

TEST_CASE(NKLoggerSmoke, LogLevelRoundTrip) {
	ASSERT_EQUAL(NkLogLevel::NK_LogLevel_Info, NkStringToLogLevel("info"));
	ASSERT_EQUAL(NkLogLevel::NK_LogLevel_Warn, NkStringToLogLevel("warning"));
	ASSERT_TRUE(NkString(NkLogLevelToShortString(NkLogLevel::NK_LogLevel_Error)) == "ERR");
}

TEST_CASE(NKLoggerSmoke, FormatterIncludesMessageAndLevel) {
	NkLoggerFormatter formatter("[%L] %v");
	NkLogMessage msg(NkLogLevel::NK_LogLevel_Debug, "hello-log", "", 0, "", "test");

	NkString out = formatter.Format(msg);
	ASSERT_TRUE(out.Find("hello-log") != NkString::npos);
	ASSERT_TRUE(out.Find("DBG") != NkString::npos || out.Find("debug") != NkString::npos);
}
