// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_parse_integer.cpp
// =============================================================================
// Description :
//   Banc de la lecture des entiers écrits en texte de NkStringAlgorithms, faite
//   sans la bibliothèque C depuis le 29/12/2026 (strtol, strtoll, strtoul et
//   strtoull retirés). Il fixe la syntaxe et les bornes de la bibliothèque C de
//   Windows, que le module suivait jusque-là (long et unsigned long y font 32 bits).
//
// Caractéristiques :
//   - (p1) syntaxe : blancs de tête et signe admis ; vide, lettres, chiffres suivis
//     d'autre chose et blancs de fin refusés
//   - (p2) bornes signées : saturation à INT32_MAX / INT32_MIN et INT64_MAX / INT64_MIN
//   - (p3) non signés : saturation au maximum ; « -1 » donne le maximum (complément)
//   - (p4) hexadécimal : « 0x » facultatif, majuscules et minuscules, « 0x » seul refusé
//   - (p5) un texte de plus de 63 caractères est lu en entier (l'ancien tampon le tronquait)
//   - (p6) %XX de NkURLDecode, \xHH et \ooo de NkCUnescape
//   Contre-épreuve : dans NkScanInteger, ne plus sauter les blancs de tête : (p1) rouge.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/String/NkStringAlgorithms.h"

using namespace nkentseu;
using namespace nkentseu::string;

TEST_CASE(NKContainersParseInteger, P1_Syntax) {
	int32 v = 0;
	ASSERT_TRUE(NkParseInt("42", v));
	ASSERT_EQUAL(42, v);
	ASSERT_TRUE(NkParseInt("  \t-17", v));
	ASSERT_EQUAL(-17, v);
	ASSERT_TRUE(NkParseInt("+8", v));
	ASSERT_EQUAL(8, v);
	ASSERT_FALSE(NkParseInt("", v));
	ASSERT_FALSE(NkParseInt("abc", v));
	ASSERT_FALSE(NkParseInt("12a", v));
	ASSERT_FALSE(NkParseInt("12 ", v));
	ASSERT_FALSE(NkParseInt("-", v));
	ASSERT_FALSE(NkParseInt(" ", v));
}

TEST_CASE(NKContainersParseInteger, P2_SignedBounds) {
	int32 v = 0;
	ASSERT_TRUE(NkParseInt("2147483647", v));
	ASSERT_EQUAL(2147483647, v);
	ASSERT_TRUE(NkParseInt("2147483648", v));
	ASSERT_EQUAL(2147483647, v);
	ASSERT_TRUE(NkParseInt("-2147483648", v));
	ASSERT_TRUE(v == -2147483647 - 1);
	ASSERT_TRUE(NkParseInt("-99999999999999999999", v));
	ASSERT_TRUE(v == -2147483647 - 1);
	int64 w = 0;
	ASSERT_TRUE(NkParseInt64("9223372036854775807", w));
	ASSERT_TRUE(w == 9223372036854775807ll);
	ASSERT_TRUE(NkParseInt64("9223372036854775808", w));
	ASSERT_TRUE(w == 9223372036854775807ll);
	ASSERT_TRUE(NkParseInt64("-9223372036854775808", w));
	ASSERT_TRUE(w == -9223372036854775807ll - 1);
}

TEST_CASE(NKContainersParseInteger, P3_Unsigned) {
	uint32 v = 0u;
	ASSERT_TRUE(NkParseUInt("4294967295", v));
	ASSERT_TRUE(v == 4294967295u);
	ASSERT_TRUE(NkParseUInt("4294967296", v));
	ASSERT_TRUE(v == 4294967295u);
	ASSERT_TRUE(NkParseUInt("-1", v));
	ASSERT_TRUE(v == 4294967295u);
	ASSERT_TRUE(NkParseUInt("-4294967295", v));
	ASSERT_TRUE(v == 1u);
	uint64 w = 0u;
	ASSERT_TRUE(NkParseUInt64("18446744073709551615", w));
	ASSERT_TRUE(w == 18446744073709551615ull);
	ASSERT_TRUE(NkParseUInt64("18446744073709551616", w));
	ASSERT_TRUE(w == 18446744073709551615ull);
	ASSERT_TRUE(NkParseUInt64("-2", w));
	ASSERT_TRUE(w == 18446744073709551614ull);
}

TEST_CASE(NKContainersParseInteger, P4_Hex) {
	uint32 v = 0u;
	ASSERT_TRUE(NkParseHex("ff", v));
	ASSERT_TRUE(v == 255u);
	ASSERT_TRUE(NkParseHex("  0x1A ", v));
	ASSERT_TRUE(v == 26u);
	ASSERT_TRUE(NkParseHex("DEADBEEF", v));
	ASSERT_TRUE(v == 0xDEADBEEFu);
	ASSERT_FALSE(NkParseHex("0x", v));
	ASSERT_FALSE(NkParseHex("0xG1", v));
	uint64 w = 0u;
	ASSERT_TRUE(NkParseHex("0xFFFFFFFFFFFFFFFF", w));
	ASSERT_TRUE(w == 0xFFFFFFFFFFFFFFFFull);
}

TEST_CASE(NKContainersParseInteger, P5_LongText) {
	// 70 caractères : 66 blancs puis « 1234 ». L'ancien tampon de 63 ne gardait que des blancs.
	const char *text = "                                                                  1234";
	int32 v = 0;
	ASSERT_TRUE(NkParseInt(text, v));
	ASSERT_EQUAL(1234, v);
}

TEST_CASE(NKContainersParseInteger, P6_Escapes) {
	ASSERT_TRUE(NkURLDecode("a%41b%2f") == "aAb/");
	ASSERT_TRUE(NkCUnescape("\\x41\\101") == "AA");
}

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================
