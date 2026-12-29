// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// test_physics.cpp — Self-test NKPhysics (NKLogger, pas printf). [M0]
// =============================================================================
#include "NKPhysics/NKPhysics.h"
#include "NKLogger/NkLog.h"

#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::physics;

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg)                                                                                               \
	do {                                                                                                               \
		if (cond) {                                                                                                    \
			++g_pass;                                                                                                  \
		} else {                                                                                                       \
			++g_fail;                                                                                                  \
			logger.Errorf("  [FAIL] %s\n", msg);                                                                       \
		}                                                                                                              \
	} while (0)

int RunClothTests(int &pass, int &fail);	   // test_cloth.cpp
int RunWaterTests(int &pass, int &fail);	   // test_water.cpp (2026-09-06, §6.6)
int RunGarmentTests(int &pass, int &fail);	   // test_garment.cpp (vetements sur mannequin, 2026-09-05)
int RunCouplingTests(int &pass, int &fail);	   // test_water_coupling.cpp (2026-09-14, les corps et l eau s influencent)
int RunParticles2DTests(int &pass, int &fail); // test_particles2d.cpp (2026-09-29, corps mous et fluides 2D)
int RunRigid2DTests(int &pass, int &fail);	   // test_rigid2d.cpp (2026-09-29, plan, polygones, rayons, joints)
int RunParticles2DGameTests(int &pass, int &fail); // test_particles2d_game.cpp (2026-09-29, un corps mou personnage)
int RunRoadTests(int &pass, int &fail);	  // test_road.cpp (2026-11-16, la route degradee sentie par la voiture)
bool RoadFilter(const char *filter);	  // test_road.cpp : vrai pour NKPHYSICS_TESTS=route
int RunReliefTests(int &pass, int &fail); // test_relief.cpp (2026-11-25, la voiture sur le relief, monde ouvert)
bool ReliefFilter(const char *filter);	  // test_relief.cpp : vrai pour NKPHYSICS_TESTS=relief
int RunClothContactTests(int &pass,
						 int &fail);	// test_cloth_contact.cpp (2026-12-03, le contact et la pression du tissu)
bool FabricFilter(const char *filter);	// test_cloth_contact.cpp : vrai pour NKPHYSICS_TESTS=tissu
bool ClothesFilter(const char *filter); // test_cloth_contact.cpp : vrai pour NKPHYSICS_TESTS=vetements (04/12)
int RunCorrectionsTests(int &pass, int &fail);		  // test_corrections.cpp (25/12/2026, les défauts de la refonte)
bool CorrectionsFilter(const char *filter);			  // test_corrections.cpp : vrai pour NKPHYSICS_TESTS=corrections
int RunPendingCorrectionsTests(int &pass, int &fail); // test_corrections.cpp : les défauts pas encore corrigés
bool PendingCorrectionsFilter(const char *filter);	  // test_corrections.cpp : NKPHYSICS_TESTS=corrections_a_faire

static bool Near(float32 a, float32 b, float32 eps = 1e-3f) {
	float32 d = a - b;
	return (d < 0 ? -d : d) <= eps;
}

int main() {
	// NKPHYSICS_TESTS=2d : les seuls blocs 2D. La suite entiere dure ~9 min en
	// Debug (les vetements) ; ce filtre sert a iterer, JAMAIS a mesurer un
	// avant / apres -- celui-ci se fait toujours sur la suite complete.
	const char *filter = std::getenv("NKPHYSICS_TESTS");
	if (filter != nullptr && std::strcmp(filter, "2d") == 0) {
		RunParticles2DTests(g_pass, g_fail);
		RunRigid2DTests(g_pass, g_fail);
		RunParticles2DGameTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (2d seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=route : la route degradee seule (2026-11-16), meme regle que « 2d ».
	if (RoadFilter(filter)) {
		RunRoadTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (route seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=tissu : les temoins du tissu seuls (2026-12-03), meme regle.
	if (FabricFilter(filter)) {
		RunClothTests(g_pass, g_fail);
		RunClothContactTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (tissu seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=corrections : les témoins des défauts corrigés après la refonte (25/12/2026), même règle.
	if (CorrectionsFilter(filter)) {
		RunCorrectionsTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (corrections seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=corrections_a_faire : les témoins des défauts relevés, pas encore corrigés (hors suite complète).
	if (PendingCorrectionsFilter(filter)) {
		RunPendingCorrectionsTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (corrections a faire) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=vetements : les vetements sur mannequin seuls (2026-12-04), meme regle.
	if (ClothesFilter(filter)) {
		RunGarmentTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (vetements seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// NKPHYSICS_TESTS=relief : la voiture sur le relief seule (2026-11-25), meme regle.
	if (ReliefFilter(filter)) {
		RunReliefTests(g_pass, g_fail);
		logger.Info("=== NKPhysics (relief seulement) : {0} passes, {1} echecs ===\n", g_pass, g_fail);
		return g_fail == 0 ? 0 : 1;
	}
	// ── M0 : chute libre (Euler semi-implicite) ─────────────────────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{/*gravity*/ {0.f, -9.81f, 0.f}});
		NkBodyDef def;
		def.type = NkBodyType::NK_BodyType_Dynamic;
		def.position = {0.f, 10.f, 0.f};
		const NkBodyId id = world.CreateBody(def, collision::NkShape::Sphere({0, 10, 0}, 0.5f));

		const float32 dt = 1.f / 60.f;
		for (int i = 0; i < 60; ++i)
			world.Step(dt); // 1 s

		const NkRigidBody *b = world.GetBody(id);
		// Euler symplectique : chute = g*dt²*n(n+1)/2 = 9.81*(1/3600)*1830 ≈ 4.987
		CHECK(b && Near(b->position.y, 10.f - 4.9867f, 0.05f), "M0 chute libre : y ~ 5.013 apres 1s");
		CHECK(b && Near(b->linearVelocity.y, -9.81f, 0.05f), "M0 vitesse : vy ~ -9.81 apres 1s");
		// la shape de collision a suivi le corps
		const collision::NkBody *cb = nullptr; // accès indirect via world non exposé -> on valide la pose du body
		(void)cb;
	}

	// ── Corps statique : ne bouge pas ; gravityScale=0 : ne tombe pas ───────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef st;
		st.type = NkBodyType::NK_BodyType_Static;
		st.position = {0.f, 0.f, 0.f};
		const NkBodyId sid = world.CreateBody(st, collision::NkShape::Box3D({0, 0, 0}, {5, 1, 5}));
		NkBodyDef fl;
		fl.type = NkBodyType::NK_BodyType_Dynamic;
		fl.position = {3.f, 2.f, 0.f};
		fl.gravityScale = 0.f;
		const NkBodyId fid = world.CreateBody(fl, collision::NkShape::Sphere({3, 2, 0}, 0.5f));
		for (int i = 0; i < 30; ++i)
			world.Step(1.f / 60.f);
		CHECK(world.GetBody(sid)->position.y == 0.f, "statique immobile");
		CHECK(Near(world.GetBody(fid)->position.y, 2.f), "gravityScale=0 : pas de chute");
	}

	// ── M1 : la bille tombe et REPOSE sur le sol (ne le traverse pas) ────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		// sol statique : sommet à y=1
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {10, 1, 10}));
		// bille dynamique r=0.5 lâchée de y=5 -> repos attendu centre y ≈ 1.5
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 5.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Sphere({0, 5, 0}, 0.5f));

		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f); // 4 s

		const NkRigidBody *b = world.GetBody(id);
		CHECK(b && b->position.y > 1.0f, "M1 : la bille ne traverse PAS le sol (y > 1)");
		CHECK(b && Near(b->position.y, 1.5f, 0.06f), "M1 : la bille REPOSE (centre y ~ 1.5)");
		CHECK(b && Near(b->linearVelocity.y, 0.f, 0.2f), "M1 : au repos (vy ~ 0)");
	}

	// ── M1 : caisse dynamique posée sur le sol ───────────────────────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {10, 1, 10})); // sommet y=1
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 4.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Box3D({0, 4, 0}, {0.5f, 0.5f, 0.5f}));
		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(id);
		CHECK(b && Near(b->position.y, 1.5f, 0.08f), "M1 : la caisse REPOSE (centre y ~ 1.5)");
	}

	// ── M2 : frottement (le glissement s'arrête) ────────────────────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkPhysicsMaterial grippy;
		grippy.dynamicFriction = 0.9f;
		grippy.staticFriction = 0.9f;
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		gd.material = grippy;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {20, 1, 20})); // sommet y=1
		// caisse posée (y=1.5) lancée horizontalement -> le frottement la freine.
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 1.5f, 0.f};
		bd.linearVelocity = {3.f, 0.f, 0.f};
		bd.material = grippy;
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Box3D({0, 1.5f, 0}, {0.5f, 0.5f, 0.5f}));
		for (int i = 0; i < 180; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(id);
		CHECK(b && Near(b->linearVelocity.x, 0.f, 0.2f), "M2 frottement : la caisse s'arrete (vx ~ 0)");
		CHECK(b && b->position.x < 2.0f, "M2 frottement : distance de glissement bornee");
	}

	// ── M2 : restitution (la bille rebondit) ────────────────────────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {20, 1, 20})); // sommet y=1
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 3.f, 0.f};
		bd.material.restitution = 0.8f;
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Sphere({0, 3, 0}, 0.5f));
		float32 maxYAfterImpact = 0.f;
		bool impacted = false;
		for (int i = 0; i < 240; ++i) {
			world.Step(1.f / 60.f);
			const NkRigidBody *b = world.GetBody(id);
			if (b->position.y < 1.7f)
				impacted = true; // proche du sol -> a touché
			if (impacted && b->position.y > maxYAfterImpact)
				maxYAfterImpact = b->position.y;
		}
		CHECK(impacted && maxYAfterImpact > 2.2f, "M2 restitution : la bille rebondit (pic > 2.2)");
	}

	// ── M3 : warm-starting -> pile de 3 caisses STABLE ──────────────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {20, 1, 20})); // sommet y=1
		// 3 caisses empilées (demi 0.5) -> repos 1.5 / 2.5 / 3.5
		NkBodyId ids[3];
		for (int k = 0; k < 3; ++k) {
			NkBodyDef bd;
			bd.type = NkBodyType::NK_BodyType_Dynamic;
			const float32 y = 1.5f + k * 1.0f;
			bd.position = {0.f, y, 0.f};
			ids[k] = world.CreateBody(bd, collision::NkShape::Box3D({0, y, 0}, {0.5f, 0.5f, 0.5f}));
		}
		for (int i = 0; i < 300; ++i)
			world.Step(1.f / 60.f); // 5 s
		const NkRigidBody *bottom = world.GetBody(ids[0]);
		const NkRigidBody *top = world.GetBody(ids[2]);
		CHECK(bottom && Near(bottom->position.y, 1.5f, 0.1f), "M3 pile : caisse du bas tenue (~1.5)");
		CHECK(top && top->position.y > 3.2f && top->position.y < 3.7f,
			  "M3 pile : caisse du haut tenue (~3.5, pas effondree)");
		CHECK(top && Near(top->linearVelocity.y, 0.f, 0.3f), "M3 pile : au repos (vy ~ 0)");
	}

	// ── M4 : split-impulse -> repos PRÉCIS (pénétration ~ slop) et PROPRE ────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {20, 1, 20})); // sommet y=1
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 3.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Box3D({0, 3, 0}, {0.5f, 0.5f, 0.5f}));
		for (int i = 0; i < 300; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(id);
		// centre au repos ≈ 1 + 0.5 - slop ≈ 1.495 -> tolérance serrée
		CHECK(b && Near(b->position.y, 1.5f, 0.03f), "M4 : repos precis (penetration ~ slop)");
		CHECK(b && Near(b->linearVelocity.y, 0.f, 0.05f), "M4 : repos propre (vy ~ 0, pas d'energie injectee)");
	}

	// ── M5 : plateforme NK_BodyType_Kinematic montante porte une caisse dynamique ───────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		// plateforme kinematic (demi 0.5 en Y) montant à 1 m/s, sommet initial y=0.5
		NkBodyDef pd;
		pd.type = NkBodyType::NK_BodyType_Kinematic;
		pd.position = {0.f, 0.f, 0.f};
		pd.linearVelocity = {0.f, 1.f, 0.f};
		const NkBodyId flat = world.CreateBody(pd, collision::NkShape::Box3D({0, 0, 0}, {5, 0.5f, 5}));
		// caisse dynamique posée dessus (centre y=1.0)
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 1.f, 0.f};
		const NkBodyId box = world.CreateBody(bd, collision::NkShape::Box3D({0, 1, 0}, {0.5f, 0.5f, 0.5f}));

		for (int i = 0; i < 60; ++i)
			world.Step(1.f / 60.f); // 1 s

		const NkRigidBody *p = world.GetBody(flat);
		const NkRigidBody *b = world.GetBody(box);
		CHECK(p && Near(p->position.y, 1.0f, 0.05f), "M5 kinematic : la plateforme suit sa vitesse (y ~ 1.0)");
		CHECK(b && b->position.y > 1.7f, "M5 kinematic : la caisse est PORTEE vers le haut (y > 1.7)");
		CHECK(b && b->position.y < 2.2f, "M5 kinematic : la caisse reste posee (pas ejectee)");
	}

	// ── M6 : sommeil (la caisse immobile s'endort) + réveil au choc ─────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {20, 1, 20})); // sommet y=1
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 1.5f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Box3D({0, 1.5f, 0}, {0.5f, 0.5f, 0.5f}));
		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f); // 4 s -> repos puis sommeil
		CHECK(world.GetBody(id) && !world.GetBody(id)->IsAwake(), "M6 sommeil : la caisse immobile s'endort");

		// réveil : on lâche une 2e caisse dessus.
		NkBodyDef d2;
		d2.type = NkBodyType::NK_BodyType_Dynamic;
		d2.position = {0.f, 4.f, 0.f};
		world.CreateBody(d2, collision::NkShape::Box3D({0, 4, 0}, {0.5f, 0.5f, 0.5f}));
		bool woke = false;
		for (int i = 0; i < 120; ++i) {
			world.Step(1.f / 60.f);
			if (world.GetBody(id)->IsAwake())
				woke = true;
		}
		CHECK(woke, "M6 reveil : la caisse se reveille au choc de la 2e");
	}

	// ── M7 : NK_JointType_Distance joint -> pendule (la longueur est maintenue) ──────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {2.f, 5.f, 0.f};
		bd.linearDamping = 0.6f;
		bd.angularDamping = 0.6f;
		const NkBodyId ball = world.CreateBody(bd, collision::NkShape::Sphere({2, 5, 0}, 0.3f));
		world.CreateDistanceJoint(anchor, ball, {0, 5, 0}, {2, 5, 0}); // longueur 2
		for (int i = 0; i < 360; ++i)
			world.Step(1.f / 60.f); // 6 s
		const NkRigidBody *b = world.GetBody(ball);
		const NkVec3f d = b->position - NkVec3f{0, 5, 0};
		const float32 L = math::NkSqrt(d.Dot(d));
		CHECK(Near(L, 2.f, 0.1f), "M7 distance : la longueur du pendule est maintenue (~2)");
		CHECK(b->position.y < 4.f, "M7 distance : le pendule est descendu (swing)");
		CHECK(b->position.x < 1.5f && b->position.y < 3.6f, "M7 distance : descend vers l'equilibre (sous l'ancre)");
	}

	// ── M7 : NK_JointType_Ball joint -> le corps est SUSPENDU au pivot (ne tombe pas) ────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 4.f, 0.f};
		bd.linearDamping = 0.6f;
		bd.angularDamping = 0.6f;
		const NkBodyId body = world.CreateBody(bd, collision::NkShape::Box3D({0, 4, 0}, {0.3f, 0.3f, 0.3f}));
		world.CreateBallJoint(anchor, body, {0, 5, 0}); // pivot au-dessus du corps
		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(body);
		CHECK(b->position.y > 3.5f, "M7 ball : le corps reste SUSPENDU (ne tombe pas)");
		const NkVec3f d = b->position - NkVec3f{0, 5, 0};
		CHECK(Near(math::NkSqrt(d.Dot(d)), 1.f, 0.15f), "M7 ball : distance au pivot ~ 1 (tenu)");
	}

	// ── M7 cut2 : NK_JointType_Revolute (charnière) -> trappe qui bascule dans son plan ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));
		// panneau : centre en (1,5,0), bord gauche au pivot (0,5,0). Charnière axe Z.
		NkBodyDef pd;
		pd.type = NkBodyType::NK_BodyType_Dynamic;
		pd.position = {1.f, 5.f, 0.f};
		pd.linearDamping = 0.6f;
		pd.angularDamping = 0.6f;
		const NkBodyId panel = world.CreateBody(pd, collision::NkShape::Box3D({1, 5, 0}, {1.f, 0.1f, 0.5f}));
		world.CreateRevoluteJoint(anchor, panel, {0, 5, 0}, {0, 0, 1}); // axe Z
		for (int i = 0; i < 360; ++i)
			world.Step(1.f / 60.f); // 6 s
		const NkRigidBody *b = world.GetBody(panel);
		const NkVec3f d = b->position - NkVec3f{0, 5, 0};
		CHECK(Near(math::NkSqrt(d.Dot(d)), 1.f, 0.12f), "M7 revolute : pivot tenu (centre a ~1 du pivot)");
		CHECK(b->position.y < 4.5f, "M7 revolute : la trappe a bascule sous la gravite");
		CHECK(Near(b->position.z, 0.f, 0.08f), "M7 revolute : reste dans le plan (axe Z aligne)");
		CHECK(b->position.x < 0.8f, "M7 revolute : bascule vers l'equilibre (rentre depuis x=1)");
	}

	// ── M7 cut3 : NK_JointType_Weld (soudure rigide) -> corps fige en pose ───────────────
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 0.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 0, 0}, 0.1f));
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {2.f, 0.f, 0.f};
		const NkBodyId box = world.CreateBody(bd, collision::NkShape::Box3D({2, 0, 0}, {0.5f, 0.5f, 0.5f}));
		world.CreateWeldJoint(anchor, box, {1.f, 0.f, 0.f}); // soudé (offset 1 du pivot)
		for (int i = 0; i < 180; ++i)
			world.Step(1.f / 60.f); // 3 s
		const NkRigidBody *b = world.GetBody(box);
		CHECK(Near(b->position.x, 2.f, 0.15f) && Near(b->position.y, 0.f, 0.15f) && Near(b->position.z, 0.f, 0.1f),
			  "M7 weld : le corps reste fige en position (pas de chute)");
		CHECK(Near(b->orientation.w, 1.f, 0.1f), "M7 weld : orientation verrouillee (pas de rotation)");
	}

	// ── M8 : MOTEUR (drive PD) -> un bras se TIENT a l'horizontale (ragdoll actif) ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));
		NkBodyDef pd;
		pd.type = NkBodyType::NK_BodyType_Dynamic;
		pd.position = {1.f, 5.f, 0.f};
		const NkBodyId arm = world.CreateBody(pd, collision::NkShape::Box3D({1, 5, 0}, {1.f, 0.1f, 0.3f}));
		const NkJointId jt = world.CreateRevoluteJoint(anchor, arm, {0, 5, 0}, {0, 0, 1});
		world.SetRevoluteMotor(jt, /*angle cible*/ 0.f, /*kp*/ 25.f, /*couple max*/ 500.f);
		for (int i = 0; i < 180; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(arm);
		// sans moteur le bras tomberait à (0,4,0) ; avec moteur il TIENT l'horizontale (~1,5,0).
		CHECK(Near(b->position.x, 1.f, 0.3f) && Near(b->position.y, 5.f, 0.3f),
			  "M8 moteur : le bras TIENT la pose horizontale");
	}

	// ── M8 : LIMITE d'angle -> la trappe s'arrête à la borne (anti-hyperextension) ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));
		NkBodyDef pd;
		pd.type = NkBodyType::NK_BodyType_Dynamic;
		pd.position = {1.f, 5.f, 0.f};
		pd.angularDamping = 0.6f;
		const NkBodyId panel = world.CreateBody(pd, collision::NkShape::Box3D({1, 5, 0}, {1.f, 0.1f, 0.3f}));
		const NkJointId jt = world.CreateRevoluteJoint(anchor, panel, {0, 5, 0}, {0, 0, 1});
		world.SetRevoluteLimit(jt, /*lower*/ -0.5f, /*upper*/ 1.0f); // ne descend pas sous -0.5 rad
		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(panel);
		// arrêt à ~-0.5 rad -> centre ~ (0.88, 4.52) ; PAS de pleine pente (0,4).
		CHECK(b->position.y > 4.3f, "M8 limite : la trappe s'ARRETE a la borne (ne pend pas a fond)");
		CHECK(b->position.y < 4.85f, "M8 limite : elle a bien bascule jusqu'a la limite");
	}

	// ── M9 : RAGDOLL générique -> chaîne de 3 os suspendue (joints portants) ─
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));

		// Le SQUELETTE (topologie + repos monde) d'un cote, les attributs physiques
		// de l'autre : plus personne ne redit `parent`.
		const int32 parents[3] = {-1, 0, 1};
		NkVec3f rest[3];
		NkRagdollBoneAttr bones[3];
		// os 0 (haut), centre 4.5 ; os 1, centre 3.5 ; os 2, centre 2.5 (demi-hauteur 0.5)
		for (int k = 0; k < 3; ++k) {
			rest[k] = {0.f, 4.5f - k * 1.0f, 0.f};
			bones[k].shape = collision::NkShape::Box3D({0, 4.5f - k * 1.0f, 0}, {0.2f, 0.5f, 0.2f});
			bones[k].jointType = NkJointType::NK_JointType_Ball;
		}
		bones[1].jointPivot = {0.f, 4.f, 0.f};
		bones[2].jointPivot = {0.f, 3.f, 0.f};
		NkSkeletonView skel;
		skel.parent = parents;
		skel.restPos = rest;
		skel.count = 3;

		NkRagdoll ragdoll;
		ragdoll.Build(world, skel, bones);
		// suspendre l'os racine à l'ancre statique.
		world.CreateBallJoint(anchor, ragdoll.Body(0), {0.f, 5.f, 0.f});

		CHECK(ragdoll.Count() == 3, "M9 ragdoll : 3 os crees");
		CHECK(ragdoll.Joint(0) == NK_INVALID_JOINT && ragdoll.Joint(1) != NK_INVALID_JOINT,
			  "M9 ragdoll : joints parent-enfant");

		for (int i = 0; i < 300; ++i)
			world.Step(1.f / 60.f); // 5 s

		const NkRigidBody *b0 = world.GetBody(ragdoll.Body(0));
		const NkRigidBody *b1 = world.GetBody(ragdoll.Body(1));
		const NkRigidBody *b2 = world.GetBody(ragdoll.Body(2));
		CHECK(b0->position.y > 4.f, "M9 ragdoll : la chaine est SUSPENDUE (pas tombee)");
		CHECK(Near(b0->position.y - b1->position.y, 1.f, 0.25f), "M9 ragdoll : os 0-1 restent lies (~1)");
		CHECK(Near(b1->position.y - b2->position.y, 1.f, 0.25f), "M9 ragdoll : os 1-2 restent lies (~1)");
		CHECK(Near(b2->position.x, 0.f, 0.4f), "M9 ragdoll : pend ~droit (self-collision off, pas d'explosion)");
	}

	// ── M10 : centre de masse + vitesse COM + moment angulaire ──────────────
	{
		// COM de 2 masses égales = milieu.
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, 0.f, 0.f}});
		NkBodyDef d;
		d.type = NkBodyType::NK_BodyType_Dynamic;
		d.position = {0.f, 0.f, 0.f};
		world.CreateBody(d, collision::NkShape::Box3D({0, 0, 0}, {0.5f, 0.5f, 0.5f}));
		d.position = {2.f, 0.f, 0.f};
		world.CreateBody(d, collision::NkShape::Box3D({2, 0, 0}, {0.5f, 0.5f, 0.5f}));
		const NkVec3f com = world.CenterOfMass();
		CHECK(world.TotalMass() > 0.f, "M10 : masse totale > 0");
		CHECK(Near(com.x, 1.f) && Near(com.y, 0.f) && Near(com.z, 0.f), "M10 : COM = milieu de 2 masses egales");
	}
	{
		// Vitesse du COM en chute libre = g·t.
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef d;
		d.type = NkBodyType::NK_BodyType_Dynamic;
		d.position = {0.f, 10.f, 0.f};
		world.CreateBody(d, collision::NkShape::Sphere({0, 10, 0}, 0.5f));
		d.position = {3.f, 10.f, 0.f};
		world.CreateBody(d, collision::NkShape::Sphere({3, 10, 0}, 0.5f));
		for (int i = 0; i < 60; ++i)
			world.Step(1.f / 60.f);
		CHECK(Near(world.CenterOfMassVelocity().y, -9.81f, 0.1f), "M10 : vitesse COM chute libre ~ -9.81");
	}
	{
		// Moment angulaire conservé (cube en rotation, sans gravité ni couple ni damping).
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, 0.f, 0.f}});
		NkBodyDef d;
		d.type = NkBodyType::NK_BodyType_Dynamic;
		d.position = {0.f, 0.f, 0.f};
		d.angularVelocity = {0.f, 5.f, 0.f};
		d.angularDamping = 0.f;
		world.CreateBody(d, collision::NkShape::Box3D({0, 0, 0}, {0.3f, 0.3f, 0.3f}));
		const NkVec3f L0 = world.AngularMomentum({0, 0, 0});
		for (int i = 0; i < 120; ++i)
			world.Step(1.f / 60.f);
		const NkVec3f L1 = world.AngularMomentum({0, 0, 0});
		const float32 m0 = math::NkSqrt(L0.Dot(L0)), m1 = math::NkSqrt(L1.Dot(L1));
		CHECK(m0 > 0.01f, "M10 : moment angulaire non nul (corps en rotation)");
		CHECK(Near(m1, m0, 0.1f * m0 + 1e-4f), "M10 : moment angulaire CONSERVE (sans couple externe)");
	}

	// ── M11 : CCD intégré -> une bille rapide (flag CCD) ne traverse pas un mur ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, 0.f, 0.f}}); // pas de gravité (test horizontal pur)
		// mur fin (épaisseur 0.2) à x=5.
		NkBodyDef wd;
		wd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(wd, collision::NkShape::Box3D({5, 0, 0}, {0.1f, 5, 5})); // face gauche x=4.9
		// bille TRÈS rapide vers +X (10 m/pas -> traverserait le mur sans CCD).
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 0.f, 0.f};
		bd.linearVelocity = {600.f, 0.f, 0.f};
		bd.flags = NK_BodyFlags_CCD;
		const NkBodyId ball = world.CreateBody(bd, collision::NkShape::Sphere({0, 0, 0}, 0.2f));
		for (int i = 0; i < 10; ++i)
			world.Step(1.f / 60.f);
		const NkRigidBody *b = world.GetBody(ball);
		CHECK(b->position.x < 5.f, "M11 CCD : la bille rapide ne TRAVERSE PAS le mur");
		CHECK(Near(b->position.x, 4.7f, 0.35f), "M11 CCD : elle s'arrete a la surface (~4.7)");
	}

	// ── M12 : déterminisme (2 runs bit-exact) ───────────────────────────────
	{
		auto runSim = []() -> NkVec3f {
			NkPhysicsWorld w(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
			NkBodyDef gd;
			gd.type = NkBodyType::NK_BodyType_Static;
			w.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {10, 1, 10}));
			NkBodyDef bd;
			bd.type = NkBodyType::NK_BodyType_Dynamic;
			bd.position = {0.3f, 4.f, 0.1f};
			const NkBodyId id = w.CreateBody(bd, collision::NkShape::Box3D({0.3f, 4, 0.1f}, {0.5f, 0.5f, 0.5f}));
			for (int i = 0; i < 240; ++i)
				w.Step(1.f / 60.f);
			return w.GetBody(id)->position;
		};
		const NkVec3f a = runSim(), b = runSim();
		CHECK(a.x == b.x && a.y == b.y && a.z == b.z, "M12 determinisme : 2 runs bit-exact");
	}

	// ── M12 : sous-pas internes (la simulation reste valide) ────────────────
	{
		NkPhysicsConfig cfg{{0.f, -9.81f, 0.f}};
		cfg.subSteps = 4;
		NkPhysicsWorld world(cfg);
		NkBodyDef gd;
		gd.type = NkBodyType::NK_BodyType_Static;
		world.CreateBody(gd, collision::NkShape::Box3D({0, 0, 0}, {10, 1, 10})); // sommet y=1
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 4.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Box3D({0, 4, 0}, {0.5f, 0.5f, 0.5f}));
		for (int i = 0; i < 240; ++i)
			world.Step(1.f / 60.f); // 4 sous-pas par Step
		CHECK(Near(world.GetBody(id)->position.y, 1.5f, 0.1f), "M12 sous-pas (4) : la caisse repose toujours");
	}

	// ── M12 : Advance à pas fixe (accumulateur) ─────────────────────────────
	{
		NkPhysicsConfig cfg{{0.f, -9.81f, 0.f}};
		cfg.fixedTimeStep = 1.f / 60.f;
		cfg.maxSubSteps = 8;
		NkPhysicsWorld world(cfg);
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 10.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Sphere({0, 10, 0}, 0.5f));
		const int32 n = world.Advance(0.055f); // 0.055 / (1/60) = 3.3 -> 3 pas
		CHECK(n == 3, "M12 Advance : 3 pas fixes executes pour 0.055 s");
		CHECK(world.GetBody(id)->position.y < 10.f, "M12 Advance : le corps a bien avance");
	}

	// ── M13 : requêtes physiques (Raycast/Overlap -> NkBodyId) + triggers ───
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, 0.f, 0.f}});
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 0.f, 0.f};
		const NkBodyId id = world.CreateBody(bd, collision::NkShape::Sphere({0, 0, 0}, 1.f));
		collision::NkRay3D ray;
		ray.origin = {-5.f, 0.f, 0.f};
		ray.dir = {1.f, 0.f, 0.f};
		ray.maxT = 100.f;
		NkBodyId hitBody = 0;
		collision::NkRayHit3D hit;
		CHECK(world.Raycast(ray, hitBody, hit) && hitBody == id, "M13 Raycast : renvoie le NkBodyId touche");

		// OverlapShape -> ids
		world.CreateBody(bd, collision::NkShape::Sphere({0, 0, 0}, 1.f)); // (déjà un à 0)
		NkBodyDef b2;
		b2.type = NkBodyType::NK_BodyType_Dynamic;
		b2.position = {1.5f, 0.f, 0.f};
		world.CreateBody(b2, collision::NkShape::Sphere({1.5f, 0, 0}, 1.f));
		NkVector<NkBodyId> ids;
		const uint32 n = world.OverlapShape(collision::NkShape::Sphere({0.7f, 0, 0}, 1.f), ids);
		CHECK(n >= 2, "M13 OverlapShape : renvoie les corps chevauchants");
	}
	{
		// Trigger : une zone détecte un corps qui la traverse (sans réponse physique).
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef td;
		td.type = NkBodyType::NK_BodyType_Static;
		td.flags = NK_BodyFlags_Trigger;
		const NkBodyId trig = world.CreateBody(td, collision::NkShape::Box3D({0, 2, 0}, {2.f, 0.5f, 2.f}));
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 5.f, 0.f};
		const NkBodyId ball = world.CreateBody(bd, collision::NkShape::Sphere({0, 5, 0}, 0.3f));
		bool entered = false;
		NkBodyId trigId = 0, otherId = 0;
		bool passedThrough = false;
		for (int i = 0; i < 180; ++i) {
			world.Step(1.f / 60.f);
			if (world.TriggerEnter().Size() > 0) {
				entered = true;
				trigId = world.TriggerEnter()[0].trigger;
				otherId = world.TriggerEnter()[0].other;
			}
			if (world.GetBody(ball)->position.y < 0.f)
				passedThrough = true; // tombe au travers (trigger = pas de réponse)
		}
		CHECK(entered && trigId == trig && otherId == ball, "M13 trigger : ENTER detecte (zone, corps)");
		CHECK(passedThrough, "M13 trigger : le corps TRAVERSE la zone (pas de reponse physique)");
	}

	// ── Couplage : ReadPose (ragdoll -> skin) + ragdoll ACTIF (tient une pose) ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
		NkBodyDef ad;
		ad.type = NkBodyType::NK_BodyType_Static;
		ad.position = {0.f, 5.f, 0.f};
		const NkBodyId anchor = world.CreateBody(ad, collision::NkShape::Sphere({0, 5, 0}, 0.1f));

		// bras à 2 os (révolute axe Z) tendu horizontalement.
		const int32 parents[2] = {-1, 0};
		const NkVec3f rest[2] = {{1.f, 5.f, 0.f}, {3.f, 5.f, 0.f}};
		NkRagdollBoneAttr bones[2];
		bones[0].shape = collision::NkShape::Box3D({1, 5, 0}, {1.f, 0.15f, 0.15f});
		bones[1].shape = collision::NkShape::Box3D({3, 5, 0}, {1.f, 0.15f, 0.15f});
		bones[1].jointType = NkJointType::NK_JointType_Revolute;
		bones[1].jointPivot = {2.f, 5.f, 0.f};
		bones[1].jointAxis = {0, 0, 1};
		NkSkeletonView skel;
		skel.parent = parents;
		skel.restPos = rest;
		skel.count = 2;

		NkRagdoll ragdoll;
		ragdoll.Build(world, skel, bones);
		// ancrer l'os racine (révolute motorisé) + activer les moteurs du ragdoll.
		const NkJointId aj = world.CreateRevoluteJoint(anchor, ragdoll.Body(0), {0, 5, 0}, {0, 0, 1});
		world.SetRevoluteMotor(aj, 0.f, 30.f, 800.f);
		ragdoll.SetActive(world, 30.f, 800.f); // moteurs PD -> tiennent la pose initiale (angle 0)

		for (int i = 0; i < 180; ++i)
			world.Step(1.f / 60.f); // 3 s

		NkVector<NkVec3f> pos;
		NkVector<NkQuatf> rot;
		ragdoll.ReadPose(world, pos, rot);
		CHECK(pos.Size() == 2 && rot.Size() == 2, "couplage ReadPose : pose lue (2 os)");
		// ReadPose doit coller aux corps physiques.
		CHECK(pos[1].x == world.GetBody(ragdoll.Body(1))->position.x, "couplage ReadPose : colle aux corps");
		// ragdoll ACTIF : le bras reste tendu horizontalement (sans moteurs il s'effondrerait).
		CHECK(pos[0].y > 4.5f && pos[1].y > 4.3f, "couplage : ragdoll ACTIF tient la pose (bras tendu)");
	}

	// ── Synchro générale : une CAPSULE TOURNE correctement (collision suit) ──
	{
		NkPhysicsWorld world(NkPhysicsConfig{{0.f, 0.f, 0.f}}); // pas de gravité
		// capsule verticale (0,4,0)->(0,6,0), tournant à π/2 rad/s autour de Z.
		NkBodyDef bd;
		bd.type = NkBodyType::NK_BodyType_Dynamic;
		bd.position = {0.f, 5.f, 0.f};
		bd.angularVelocity = {0.f, 0.f, 1.5707963f};
		bd.angularDamping = 0.f;
		world.CreateBody(bd, collision::NkShape::Capsule3D({0, 4, 0}, {0, 6, 0}, 0.3f));
		for (int i = 0; i < 60; ++i)
			world.Step(1.f / 60.f); // 1 s -> ~90°, capsule -> horizontale (le long de X)
		NkVector<NkBodyId> ids;
		CHECK(world.OverlapShape(collision::NkShape::Sphere({1.0f, 5.f, 0.f}, 0.15f), ids) >= 1,
			  "capsule tournee : la collision suit (couvre (1,5,0))");
		NkVector<NkBodyId> ids2;
		CHECK(world.OverlapShape(collision::NkShape::Sphere({0.f, 6.0f, 0.f}, 0.1f), ids2) == 0,
			  "capsule tournee : ne couvre plus l'ancien sommet vertical (0,6,0)");
	}

	// Tissu XPBD (2026-09-05) : les temoins vivent dans test_cloth.cpp, memes compteurs.
	RunClothTests(g_pass, g_fail);
	// Le contact et la pression du tissu (2026-12-03) : test_cloth_contact.cpp, memes compteurs.
	RunClothContactTests(g_pass, g_fail);
	// Vetements sur mannequin (2026-09-05) : temoins (h1)-(h7) dans test_garment.cpp, memes compteurs.
	RunGarmentTests(g_pass, g_fail);
	// L'eau au-dela du fluide (2026-09-06) : eclaboussures (§6.6 palier 1) et
	// mouillage (paliers 2-3) -- temoins dans test_water.cpp, memes compteurs.
	RunWaterTests(g_pass, g_fail);
	// LES CORPS ET L EAU S INFLUENCENT (2026-09-14) : flottabilite (moitie A) et
	// perturbation de la surface par les corps (moitie B) -- test_water_coupling.cpp.
	RunCouplingTests(g_pass, g_fail);
	RunParticles2DTests(g_pass, g_fail);
	RunRigid2DTests(g_pass, g_fail);
	RunParticles2DGameTests(g_pass, g_fail);
	// La route degradee (2026-11-16) : test_road.cpp, memes compteurs.
	RunRoadTests(g_pass, g_fail);
	// La voiture sur le relief (2026-11-25) : test_relief.cpp, memes compteurs.
	RunReliefTests(g_pass, g_fail);
	// Les défauts corrigés après la refonte (25/12/2026) : test_corrections.cpp, mêmes compteurs.
	RunCorrectionsTests(g_pass, g_fail);

	logger.Info("=== NKPhysics : {0} passes, {1} echecs ===\n", g_pass, g_fail);
	return g_fail == 0 ? 0 : 1;
}
