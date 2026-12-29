// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// test_env.cpp
// =============================================================================
// Description :
//   Témoin des fonctions de variables d'environnement de NKPlatform.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// -----------------------------------------------------------------------------
// (19/10/2026) Le temoin de env::SetEnvVar et env::UnsetEnvVar (NKPlatform/NkEnv.h) : une variable absente,
// posee, changee, puis retiree, lue a chaque fois par env::GetEnvVar (le meme environnement). Contre-epreuve
// dans le meme temoin : une variable jamais posee reste absente (le temoin sait voir une absence).
// -----------------------------------------------------------------------------
#include <Unitest/Unitest.h>
#include <Unitest/TestMacro.h>

#include "NKPlatform/NkEnv.h"

using namespace nkentseu;

namespace {
	bool SameString(const char *a, const char *b) {
		if (a == nullptr || b == nullptr) {
			return a == b;
		}
		while (*a != 0 && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}
} // namespace

TEST_CASE(NKPlatformEnv, SetGetUnset) {
	const char *name = "NK_TEMOIN_ENV_19_10";
	ASSERT_TRUE(env::GetEnvVar(name) == nullptr);
	ASSERT_TRUE(env::SetEnvVar(name, "03:00"));
	ASSERT_TRUE(SameString(env::GetEnvVar(name), "03:00"));
	ASSERT_TRUE(env::SetEnvVar(name, "10:10"));
	ASSERT_TRUE(SameString(env::GetEnvVar(name), "10:10"));
	ASSERT_TRUE(env::UnsetEnvVar(name));
	ASSERT_TRUE(env::GetEnvVar(name) == nullptr);
	// Les entrees refusees.
	ASSERT_TRUE(!env::SetEnvVar(nullptr, "x"));
	ASSERT_TRUE(!env::SetEnvVar("", "x"));
	ASSERT_TRUE(!env::SetEnvVar(name, nullptr));
	// Contre-epreuve : une variable jamais posee est vue absente.
	ASSERT_TRUE(env::GetEnvVar("NK_TEMOIN_ENV_JAMAIS_POSEE_19_10") == nullptr);
}
