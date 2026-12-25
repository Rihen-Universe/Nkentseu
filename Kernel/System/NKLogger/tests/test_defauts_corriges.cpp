// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Défauts du code de NKLogger corrigés, chacun avec son essai (rouge avant la correction, vert après).
#include <Unitest/TestMacro.h>
#include <Unitest/Unitest.h>

#include "NKLogger/NkLogger.h"
#include "NKLogger/NkRegistry.h"

using namespace nkentseu;

// Initialize() prenait le verrou du registre puis appelait CreateDefaultLogger(), qui appelait Register(), qui reprenait le
// même verrou (non récursif) : le fil appelant s'interbloquait. Avant la correction cet essai ne rend jamais la main.
TEST_CASE(NKLoggerRegistry, InitializeRendLaMain) {
	NkRegistry::Initialize();
	ASSERT_TRUE(NkRegistry::Instance().GetDefaultLogger().IsValid());
}

// NkLogger a des fonctions virtuelles : son destructeur doit l'être aussi, sinon détruire un dérivé par un NkLogger* perd
// le destructeur du dérivé (comportement indéfini). Avant la correction le drapeau restait faux.
static bool gDeriveDetruit = false;
class JournalDeriveEssai : public NkLogger {
	public:
		JournalDeriveEssai() : NkLogger("essai") {}
		~JournalDeriveEssai() { gDeriveDetruit = true; }
};

TEST_CASE(NKLoggerLogger, DestructeurVirtuel) {
	gDeriveDetruit = false;
	NkLogger *journal = new JournalDeriveEssai();
	delete journal;
	ASSERT_TRUE(gDeriveDetruit);
}
