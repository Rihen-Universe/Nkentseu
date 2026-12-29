// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_corrections.cpp — les défauts relevés pendant la refonte de NKPhysics (25/12/2026), un témoin
// chacun, rouge avant sa correction et vert après (Tests/agents_14-10/refonte_defauts_trouves.md).
// Appelé depuis le main() de test_physics.cpp, mêmes compteurs ; seul : NKPHYSICS_TESTS=corrections.
// =============================================================================
#include "NKPhysics/NKPhysics.h"
#include "NKPhysics/NkVehicle.h"
#include "NKPhysics/NkParticles2D.h"
#include "NKPhysics/NkParticles2DFactory.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::physics;

namespace {

	int *gPass = nullptr;
	int *gFail = nullptr;

	void Check(bool condition, const char *message) {
		if (condition) {
			++*gPass;
		} else {
			++*gFail;
			logger.Errorf("  [FAIL] %s\n", message);
		}
	}

	NkBodyId MakeBox(NkPhysicsWorld &world, NkBodyType type, const NkVec3f &position) {
		NkBodyDef def;
		def.type = type;
		def.position = position;
		return world.CreateBody(def, collision::NkShape::Box3D(position, {0.5f, 0.5f, 0.5f}));
	}

	// L'articulation dont le corps B est `b`, ou nullptr.
	const NkJoint *JointOf(const NkPhysicsWorld &world, NkBodyId b) {
		const NkVector<NkJoint> &joints = world.Joints();
		for (uint32 i = 0; i < (uint32)joints.Size(); ++i) {
			if (joints[i].b == b) {
				return &joints[i];
			}
		}
		return nullptr;
	}

	// Défaut : DestroyJoint décalait les identifiants des articulations suivantes (identifiant = indice + 1).
	// Après le retrait de la première, l'identifiant de la troisième doit encore viser la troisième, et une
	// articulation créée ensuite doit recevoir un identifiant neuf qui la vise, elle.
	void JointIdsSurviveDestroy() {
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		const NkBodyId anchor = MakeBox(world, NkBodyType::NK_BodyType_Static, {0.f, 5.f, 0.f});
		const NkBodyId b1 = MakeBox(world, NkBodyType::NK_BodyType_Dynamic, {1.f, 5.f, 0.f});
		const NkBodyId b2 = MakeBox(world, NkBodyType::NK_BodyType_Dynamic, {2.f, 5.f, 0.f});
		const NkBodyId b3 = MakeBox(world, NkBodyType::NK_BodyType_Dynamic, {3.f, 5.f, 0.f});
		const NkBodyId b4 = MakeBox(world, NkBodyType::NK_BodyType_Dynamic, {4.f, 5.f, 0.f});
		const NkJointId j1 = world.CreateRevoluteJoint(anchor, b1, {0.5f, 5.f, 0.f}, {0, 0, 1});
		const NkJointId j2 = world.CreateRevoluteJoint(anchor, b2, {1.5f, 5.f, 0.f}, {0, 0, 1});
		const NkJointId j3 = world.CreateRevoluteJoint(anchor, b3, {2.5f, 5.f, 0.f}, {0, 0, 1});
		Check(j1 != NK_INVALID_JOINT && j2 != NK_INVALID_JOINT && j3 != NK_INVALID_JOINT,
			  "articulations : trois créées");

		world.DestroyJoint(j1);
		Check(world.Joints().Size() == 2u, "articulations : une retirée, deux restent");
		Check(JointOf(world, b1) == nullptr, "articulations : DestroyJoint(j1) retire bien celle de b1");

		world.SetRevoluteMotor(j3, 0.25f, 5.f, 100.f);
		const NkJoint *third = JointOf(world, b3);
		const NkJoint *second = JointOf(world, b2);
		Check(third != nullptr && third->motorEnabled && third->targetAngle == 0.25f,
			  "articulations : après un retrait, SetRevoluteMotor(j3) règle encore la troisième");
		Check(second != nullptr && !second->motorEnabled,
			  "articulations : SetRevoluteMotor(j3) ne touche pas la deuxième");

		const NkJointId j4 = world.CreateRevoluteJoint(anchor, b4, {3.5f, 5.f, 0.f}, {0, 0, 1});
		Check(j4 != j1 && j4 != j2 && j4 != j3, "articulations : la suivante reçoit un identifiant neuf");
		world.SetRevoluteLimit(j4, -0.5f, 0.5f);
		const NkJoint *fourth = JointOf(world, b4);
		Check(fourth != nullptr && fourth->limitEnabled, "articulations : SetRevoluteLimit(j4) règle la quatrième");
		world.DestroyJoint(j2);
		Check(JointOf(world, b2) == nullptr && JointOf(world, b3) != nullptr && JointOf(world, b4) != nullptr,
			  "articulations : DestroyJoint(j2) retire celle de b2, et elle seule");
	}

	// Défaut : NkVehicle::SetChassisBox appelé deux fois créait un second corps (le premier restait dans
	// le monde, sans voiture). Le second appel doit remplacer la caisse.
	void ChassisReplacedNotDuplicated() {
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkVehicle car(world);
		const uint32 before = (uint32)world.Bodies().Size();
		car.SetChassisBox({0.f, 1.f, 0.f}, {1.f, 0.5f, 2.f}, 1200.f);
		const NkBodyId first = car.Chassis();
		car.SetChassisBox({0.f, 2.f, 0.f}, {1.f, 0.5f, 2.f}, 1300.f);
		Check((uint32)world.Bodies().Size() == before + 1u, "voiture : deux SetChassisBox laissent UNE caisse");
		Check(car.Chassis() != NK_INVALID_BODY && world.GetBody(car.Chassis()) != nullptr,
			  "voiture : la caisse courante existe");
		Check(car.Chassis() == first || world.GetBody(first) == nullptr,
			  "voiture : l'ancienne caisse ne reste pas dans le monde");
	}

	// Défaut : les événements de contact et de zone étaient vidés à CHAQUE sous-pas : un contact commencé au
	// premier des quatre sous-pas d'un Step n'était plus lisible après le Step. Ici, la boule touche le sol et
	// la zone dès le premier sous-pas (elle les chevauche au départ) : l'entrée doit se lire après le Step.
	// Avec advance vrai, même scène avancée par Advance, qui exécute deux Step d'un sous-pas : le jeu appelle
	// Advance, et l'entrée du premier Step doit encore se lire après l'Advance.
	void EventsKeptAcrossSubsteps(bool advance) {
		NkPhysicsConfig config{{0.f, -9.81f, 0.f}};
		config.subSteps = advance ? 1 : 4;
		config.fixedTimeStep = 1.f / 60.f;
		NkPhysicsWorld world(config);
		NkBodyDef groundDef;
		groundDef.type = NkBodyType::NK_BodyType_Static;
		groundDef.position = {0.f, -0.5f, 0.f};
		const NkBodyId ground =
			world.CreateBody(groundDef, collision::NkShape::Box3D({0.f, -0.5f, 0.f}, {5.f, 0.5f, 5.f}));
		NkBodyDef zoneDef;
		zoneDef.type = NkBodyType::NK_BodyType_Static;
		zoneDef.flags = NK_BodyFlags_Trigger;
		zoneDef.position = {0.f, 0.5f, 0.f};
		const NkBodyId zone = world.CreateBody(zoneDef, collision::NkShape::Box3D({0.f, 0.5f, 0.f}, {1.f, 1.f, 1.f}));
		NkBodyDef ballDef;
		ballDef.type = NkBodyType::NK_BodyType_Dynamic;
		ballDef.position = {0.f, 0.45f, 0.f};
		const NkBodyId ball = world.CreateBody(ballDef, collision::NkShape::Sphere({0.f, 0.45f, 0.f}, 0.5f));
		int32 steps = 1;
		if (advance) {
			steps = world.Advance(2.5f / 60.f);
		} else {
			world.Step(1.f / 60.f);
		}
		bool solid = false;
		for (uint32 i = 0; i < (uint32)world.ContactEnter().Size(); ++i) {
			const NkTriggerEvent &e = world.ContactEnter()[i];
			solid = solid || (e.trigger == ground && e.other == ball) || (e.trigger == ball && e.other == ground);
		}
		bool trigger = false;
		for (uint32 i = 0; i < (uint32)world.TriggerEnter().Size(); ++i) {
			const NkTriggerEvent &e = world.TriggerEnter()[i];
			trigger = trigger || (e.trigger == zone && e.other == ball);
		}
		if (advance) {
			Check(steps == 2, "événements : Advance(2,5 pas) exécute deux Step (témoin de la scène)");
			Check(solid, "événements : le contact commencé au premier Step se lit après l'Advance");
			Check(trigger, "événements : l'entrée dans la zone au premier Step se lit après l'Advance");
		} else {
			Check(solid, "événements : le contact commencé au premier sous-pas se lit après le Step");
			Check(trigger, "événements : l'entrée dans la zone au premier sous-pas se lit après le Step");
		}
	}

	// Défaut : PartContact rendait le rigide de la DERNIÈRE particule en contact, pas le plus touché comme
	// BodyContact. Une gelée de 7 colonnes repose sur deux boîtes : cinq colonnes sur A, deux sur B (les deux
	// dernières de la rangée du bas). Le rigide le plus touché par la rangée du bas est A.
	void PartContactMostTouched() {
		NkPhysicsWorld world;
		NkBodyDef defA;
		defA.type = NkBodyType::NK_BodyType_Static;
		defA.position = {-0.2f, -0.5f, 0.f};
		const NkBodyId boxA = world.CreateBody(defA, collision::NkShape::Box2D({-0.2f, -0.5f}, {0.4f, 0.5f}));
		NkBodyDef defB;
		defB.type = NkBodyType::NK_BodyType_Static;
		defB.position = {0.4f, -0.5f, 0.f};
		const NkBodyId boxB = world.CreateBody(defB, collision::NkShape::Box2D({0.4f, -0.5f}, {0.2f, 0.5f}));
		NkParticles2D p;
		p.settings.limits.active = false;
		const uint32 g = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(0.f, 0.45f), 7, 5, 0.13f));
		uint32 low[7];
		for (uint32 x = 0; x < 7u; ++x) {
			low[x] = x; // rangée du bas : la particule (x, 0)
		}
		const uint32 idLow = p.CreatePart(g, "bas", low, 7u);
		for (int32 i = 0; i < 60; ++i) {
			p.Step(1.f / 60.f, &world);
			world.Step(1.f / 60.f);
		}
		const NkBodyContactP2D body = p.BodyContact(g, 0.7f);
		const NkBodyContactP2D part = p.PartContact(idLow, 0.7f);
		Check(body.Touches() && body.rigid == boxA, "contacts 2D : le corps touche surtout A (témoin de la scène)");
		Check(part.Touches() && part.rigid == boxA, "contacts 2D : PartContact rend le rigide le plus touché (A)");
		Check(boxB != boxA, "contacts 2D : deux boîtes");
	}

} // namespace

// Vrai pour NKPHYSICS_TESTS=corrections.
bool CorrectionsFilter(const char *filter) {
	const char *m = "corrections";
	if (!filter) {
		return false;
	}
	int i = 0;
	for (; m[i] && filter[i]; ++i) {
		if (m[i] != filter[i]) {
			return false;
		}
	}
	return m[i] == 0 && filter[i] == 0;
}

// Vrai pour NKPHYSICS_TESTS=corrections_a_faire : les témoins des défauts relevés mais PAS encore corrigés.
bool PendingCorrectionsFilter(const char *filter) {
	const char *m = "corrections_a_faire";
	if (!filter) {
		return false;
	}
	int i = 0;
	for (; m[i] && filter[i]; ++i) {
		if (m[i] != filter[i]) {
			return false;
		}
	}
	return m[i] == 0 && filter[i] == 0;
}

// Les défauts corrigés : dans la suite complète, ils doivent rester verts.
int RunCorrectionsTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	JointIdsSurviveDestroy();
	ChassisReplacedNotDuplicated();
	return fail;
}

// Les défauts relevés, pas encore corrigés (fin de la vague du 25/12/2026, 3 h 23) : rouges tant que le correctif
// n'est pas écrit. Hors de la suite complète ; le correctif qui les rend verts les passe dans RunCorrectionsTests.
int RunPendingCorrectionsTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	EventsKeptAcrossSubsteps(false);
	EventsKeptAcrossSubsteps(true);
	PartContactMostTouched();
	return fail;
}
