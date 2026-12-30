/**
 * @file systemes.cpp
 * @brief Exemple de la documentation (NKECS) : des systèmes et l'ordonnanceur. Chaque système dit ce qu'il lit et
 *        écrit, et dans quel groupe de l'image il tourne ; NkScheduler les fait tourner groupe par groupe. Compilé et
 *        exécuté à chaque construction de la documentation ; sa sortie est comparée à systemes.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKECS/World/NkWorld.h"
#include "NKECS/System/NkSystem.h"
#include "NKECS/System/NkScheduler.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::ecs;

struct Position {
	nk_int32 x = 0;
};
struct Velocity {
	nk_int32 x = 0;
};
struct Trail {
	nk_int32 steps = 0; // les pas comptés par un système du groupe suivant
};

// [extrait:systeme]
// Un système est une classe : Describe dit ce qu'il lit, ce qu'il écrit et son groupe ; Execute fait son
// travail, une fois par image. L'ordonnanceur s'en sert pour savoir quels systèmes peuvent tourner ensemble.
class MovementSystem final : public NkSystem {
	public:
		NkSystemDesc Describe() const override {
			return NkSystemDesc{}
				.Reads<Velocity>()
				.Writes<Position>()
				.InGroup(NkSystemGroup::NK_SystemGroup_Update)
				.Named("Movement");
		}

		void Execute(NkWorld &world, float32 /*dt*/) override {
			world.Query<Position, const Velocity>().ForEach(
				[](NkEntityId, Position &position, const Velocity &velocity) { position.x += velocity.x; });
		}

		// Appelé une seule fois, quand l'ordonnanceur s'initialise.
		void OnCreate(NkWorld & /*world*/) noexcept override {
			++creations;
		}

		nk_int32 creations = 0;
};
// [/extrait]

int main() {
	// NkWorld est gros (tables de taille fixe) : on le crée sur le tas, jamais sur la pile.
	NkWorld *monde = new NkWorld();
	const NkEntityId balle = monde->Create().With<Position>({0}).With<Velocity>({2}).With<Trail>().Build();

	// Un seul fil de travail : l'exemple reste simple à suivre.
	NkScheduler *planificateur = new NkScheduler(1);

	// [extrait:enregistrer]
	// AddSystem crée le système et le garde ; la référence rendue sert à le lire ensuite.
	MovementSystem &mouvement = planificateur->AddSystem<MovementSystem>();

	// Un système d'une seule fonction, sans classe à écrire : il tourne APRÈS Update (groupe Post_Update).
	nk_int32 passages = 0;
	planificateur->AddLambda(NkSystemDesc{}
								 .Writes<Trail>()
								 .InGroup(NkSystemGroup::NK_SystemGroup_Post_Update)
								 .Named("Trail"),
							 [&passages](NkWorld &world, float32) {
								 world.Query<Trail>().ForEach([](NkEntityId, Trail &trail) { ++trail.steps; });
								 ++passages;
							 });

	// Le groupe Fixed_Update ne tourne que par RunFixed (la physique à pas fixe).
	nk_int32 pasFixes = 0;
	planificateur->AddLambda(NkSystemDesc{}.InGroup(NkSystemGroup::NK_SystemGroup_Fixed_Update).Named("Physics"),
							 [&pasFixes](NkWorld &, float32) { ++pasFixes; });
	NkPrintln("systèmes enregistrés : {}", planificateur->SystemCount());
	NkPrintln("le premier s'appelle : {}", planificateur->GetSystemName(0));
	// [/extrait]

	// [extrait:image]
	// Run fait une image : Pre_Update, Update, Post_Update, Render, puis les changements différés.
	// Le premier Run initialise l'ordonnanceur (OnCreate de chaque système).
	for (nk_int32 image = 0; image < 3; ++image) {
		planificateur->Run(*monde, 0.016f);
	}
	planificateur->RunFixed(*monde, 0.02f);
	planificateur->RunFixed(*monde, 0.02f);
	NkPrintln("OnCreate appelé : {} fois", mouvement.creations);
	NkPrintln("balle en x = {}, pas comptés : {}", monde->Get<Position>(balle)->x, monde->Get<Trail>(balle)->steps);
	NkPrintln("passages de Trail : {}, pas fixes : {}", passages, pasFixes);
	// [/extrait]

	// [extrait:couper]
	// Un système coupé ne tourne plus ; les autres continuent.
	planificateur->SetEnabled<MovementSystem>(false);
	planificateur->Run(*monde, 0.016f);
	NkPrintln("après SetEnabled(false) : x = {}, pas comptés : {}", monde->Get<Position>(balle)->x,
			  monde->Get<Trail>(balle)->steps);
	// [/extrait]

	planificateur->Shutdown(*monde);
	delete planificateur;
	delete monde;
	return 0;
}
