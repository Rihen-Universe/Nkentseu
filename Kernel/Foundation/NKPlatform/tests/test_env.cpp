// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
	bool Egal(const char *a, const char *b) {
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

TEST_CASE(NKPlatformEnv, EcrireLireRetirer) {
	const char *nom = "NK_TEMOIN_ENV_19_10";
	ASSERT_TRUE(env::GetEnvVar(nom) == nullptr);
	ASSERT_TRUE(env::SetEnvVar(nom, "03:00"));
	ASSERT_TRUE(Egal(env::GetEnvVar(nom), "03:00"));
	ASSERT_TRUE(env::SetEnvVar(nom, "10:10"));
	ASSERT_TRUE(Egal(env::GetEnvVar(nom), "10:10"));
	ASSERT_TRUE(env::UnsetEnvVar(nom));
	ASSERT_TRUE(env::GetEnvVar(nom) == nullptr);
	// Les entrees refusees.
	ASSERT_TRUE(!env::SetEnvVar(nullptr, "x"));
	ASSERT_TRUE(!env::SetEnvVar("", "x"));
	ASSERT_TRUE(!env::SetEnvVar(nom, nullptr));
	// Contre-epreuve : une variable jamais posee est vue absente.
	ASSERT_TRUE(env::GetEnvVar("NK_TEMOIN_ENV_JAMAIS_POSEE_19_10") == nullptr);
}
