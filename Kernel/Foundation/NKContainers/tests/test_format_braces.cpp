/**
 * @file test_format_braces.cpp
 * @brief NkFormat et ses champs « {} » : chaque champ vide prend l'argument SUIVANT.
 * @details POURQUOI (21/10/2026) : des apprenants (devoir ANI-2053) ont vu
 *          NkAddress::ToString() rendre « 172.172.172.172:172 ». NkAddress formate
 *          « {}.{}.{}.{}:{} » ; le moteur des accolades (NkRunBrace, NkFormat.h) lisait
 *          l'index en tete du champ et prenait 0 quand il n'y en avait pas : chaque « {} »
 *          relisait l'argument 0. 172 chaines litterales du depot ont deux « {} » ou plus
 *          (journaux, evenements, NkAddress) : toutes repetaient leur premier argument.
 *
 *          PRE-ENREGISTREMENT (ecrit avant la correction) :
 *            (a1) cinq « {} », cinq valeurs differentes -> chacune a sa place
 *            (a2) « {} » avec specification « {:.2f} » et « {:>5} » -> index suivant
 *            (a3) index explicites « {1}-{0} », « {0}{0}{1} » -> inchanges
 *            (a4) « {{ » et « }} » -> accolades litterales, n'avancent pas l'index
 *            (a5) melange « {} » et « {N} » -> INTERDIT, signale dans le texte (comme
 *                 std::format et Python), le reste du message survit
 *            (a6) plus de « {} » que d'arguments -> signale avec le numero manquant
 *            (a7) champ qui n'est ni vide, ni ':', ni un nombre -> signale
 *          La contre-epreuve (rendre l'index automatique fixe a 0) doit rendre (a1),
 *          (a2), (a4) et (a6) rouges.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKContainers/String/NkFormat.h"

using namespace nkentseu;

namespace {

	// Egalite octet pour octet, en longueur, sans la bibliotheque C.
	bool Equal(const NkString &actual, const char *expected) {
		usize n = 0;
		while (expected[n] != '\0') {
			++n;
		}
		if (static_cast<usize>(actual.Length()) != n) {
			return false;
		}
		const char *o = actual.CStr();
		for (usize i = 0; i < n; ++i) {
			if (o[i] != expected[i]) {
				return false;
			}
		}
		return true;
	}

} // namespace

TEST_CASE(NKContainersFormatBraces, A1_FiveEmptyFields) {
	const NkString s = NkFormat("{}.{}.{}.{}:{}", 172u, 16u, 0u, 1u, 8080u);
	ASSERT_TRUE_MSG(Equal(s, "172.16.0.1:8080"), s.CStr());

	const NkString t = NkFormat("{} {} {}", "un", 2, 'c');
	ASSERT_TRUE_MSG(Equal(t, "un 2 c"), t.CStr());
}

TEST_CASE(NKContainersFormatBraces, A2_EmptyFieldsWithSpec) {
	const NkString s = NkFormat("{} = {:.2f} [{:>5}]", "pi", 3.14159, 42);
	ASSERT_TRUE_MSG(Equal(s, "pi = 3.14 [   42]"), s.CStr());
}

TEST_CASE(NKContainersFormatBraces, A3_ExplicitIndices) {
	const NkString s = NkFormat("{1}-{0}", 1, 2);
	ASSERT_TRUE_MSG(Equal(s, "2-1"), s.CStr());

	const NkString t = NkFormat("{0}{0}{1}", 7, 8);
	ASSERT_TRUE_MSG(Equal(t, "778"), t.CStr());

	const NkString u = NkFormat("{0:>4}|{1:.1f}", 9, 2.25);
	ASSERT_TRUE_MSG(Equal(u, "   9|2.2"), u.CStr());
}

TEST_CASE(NKContainersFormatBraces, A4_DoubledBraces) {
	const NkString s = NkFormat("{{}} {{{}}} {}", 5, 6);
	ASSERT_TRUE_MSG(Equal(s, "{} {5} 6"), s.CStr());

	const NkString t = NkFormat("{{0}} {0}", 3);
	ASSERT_TRUE_MSG(Equal(t, "{0} 3"), t.CStr());
}

TEST_CASE(NKContainersFormatBraces, A5_MixForbiddenAndReported) {
	const NkString s = NkFormat("{0} {}", 1, 2);
	ASSERT_TRUE_MSG(Equal(s, "1 {!format: {} et {N} melanges}"), s.CStr());

	const NkString t = NkFormat("{} {1} fin", 1, 2);
	ASSERT_TRUE_MSG(Equal(t, "1 {!format: {} et {N} melanges} fin"), t.CStr());
}

TEST_CASE(NKContainersFormatBraces, A6_MissingArgument) {
	const NkString s = NkFormat("{} {} {}", 1, 2);
	ASSERT_TRUE_MSG(Equal(s, "1 2 {!format: argument 2 absent}"), s.CStr());

	const NkString t = NkFormat("{3}", 1);
	ASSERT_TRUE_MSG(Equal(t, "{!format: argument 3 absent}"), t.CStr());
}

TEST_CASE(NKContainersFormatBraces, A7_InvalidField) {
	const NkString s = NkFormat("[{x}] {}", 1);
	ASSERT_TRUE_MSG(Equal(s, "[{!format: champ 'x' invalide}] 1"), s.CStr());
}
