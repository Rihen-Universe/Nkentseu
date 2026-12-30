// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Description :
// tests/test_collision.cpp — Self-test NKCollision (standalone, ZÉRO stdlib).
// Journalisation via NKLogger (pas de printf/<cstdio>). Couvre narrowphase
// 2D/3D, world (broadphase+narrow), raycast, filtrage de layers.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
#include "NKCollision/NKCollision.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::collision;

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

static bool Near(float32 a, float32 b, float32 e = 1e-3f) {
	float32 d = a - b;
	return (d < 0 ? -d : d) <= e;
}

// (23/12/2026) argc/argv : « --sans-garde-sat » coupe le levier des 15 axes de NkCollideBoxBox3D pour
// TOUTE la suite (le chemin d'avant la correction : la vague 14 doit alors rougir). Avant : int main() {
int main(int argc, char **argv) {
	for (int i = 1; i < argc; ++i) {
		const char *a = argv[i];
		const char *s = "--sans-garde-sat";
		int k = 0;
		while (a[k] && a[k] == s[k])
			++k;
		if (a[k] == 0 && s[k] == 0)
			NkBoxBox3DSATGuard() = false;
	}
	logger.Info("=== NKCollision self-test ===\n");
	logger.Infof("  levier des 15 axes (box-box) : %s\n", NkBoxBox3DSATGuard() ? "ALLUME" : "COUPE (--sans-garde-sat)");

	// ── 3D narrowphase ───────────────────────────────────────────────────────
	{
		NkManifold3D m;
		CHECK(NkSphereSphere({0, 0, 0}, 1.f, {1.5f, 0, 0}, 1.f, m), "sphere-sphere overlap");
		CHECK(m.count == 1 && Near(m.points[0].depth, 0.5f), "sphere-sphere depth=0.5");
		CHECK(Near(m.normal.x, 1.f), "sphere-sphere normal +X");
		NkManifold3D m2;
		CHECK(!NkSphereSphere({0, 0, 0}, 1.f, {3, 0, 0}, 1.f, m2), "sphere-sphere separated");
	}
	{
		NkManifold3D m;
		CHECK(NkSphereBox({0, 2.4f, 0}, 1.f, {0, 0, 0}, {1, 2, 1}, m), "sphere-box overlap");
		CHECK(Near(m.points[0].depth, 0.6f), "sphere-box depth");
		NkManifold3D m2;
		CHECK(!NkSphereBox({0, 5, 0}, 1.f, {0, 0, 0}, {1, 2, 1}, m2), "sphere-box separated");
	}
	{
		NkManifold3D m;
		CHECK(NkBoxBox3D({0, 0, 0}, {1, 1, 1}, {1.5f, 0, 0}, {1, 1, 1}, m), "box-box overlap");
		CHECK(Near(m.points[0].depth, 0.5f) && Near(m.normal.x, 1.f), "box-box axis X depth 0.5");
		NkManifold3D m2;
		CHECK(!NkBoxBox3D({0, 0, 0}, {1, 1, 1}, {3, 0, 0}, {1, 1, 1}, m2), "box-box separated");
	}
	{
		NkManifold3D m; // capsules verticales proches
		CHECK(NkCapsuleCapsule({0, -1, 0}, {0, 1, 0}, 0.5f, {0.8f, -1, 0}, {0.8f, 1, 0}, 0.5f, m),
			  "capsule-capsule overlap");
		NkManifold3D m2;
		CHECK(!NkCapsuleCapsule({0, -1, 0}, {0, 1, 0}, 0.5f, {3, -1, 0}, {3, 1, 0}, 0.5f, m2),
			  "capsule-capsule separated");
	}

	// ── 2D narrowphase ───────────────────────────────────────────────────────
	{
		NkManifold2D m;
		CHECK(NkCircleCircle({0, 0}, 1.f, {1.5f, 0}, 1.f, m), "circle-circle overlap");
		CHECK(Near(m.points[0].depth, 0.5f), "circle-circle depth");
		NkManifold2D m2;
		CHECK(NkBoxBox2D({0, 0}, {1, 1}, {1.5f, 0}, {1, 1}, m2), "box2D-box2D overlap");
		CHECK(!NkBoxBox2D({0, 0}, {1, 1}, {3, 0}, {1, 1}, m), "box2D-box2D separated");
	}

	// ── 2D OBB (boîtes orientées, SAT) ───────────────────────────────────────
	{
		const float32 PI4 = 0.785398f; // 45°
		NkManifold2D m;
		// Deux boîtes unité, l'une tournée à 45°, centres à 1.3 : se touchent en OBB.
		CHECK(NkOBB2DvsOBB2D({0, 0}, {1, 1}, 0.f, {1.3f, 0}, {1, 1}, PI4, m), "OBB-OBB overlap (45deg)");
		NkManifold2D m2;
		// Séparées nettement.
		CHECK(!NkOBB2DvsOBB2D({0, 0}, {1, 1}, 0.f, {5, 0}, {1, 1}, PI4, m2), "OBB-OBB separated");
		// OBB tournée 45° : son coin pointe vers +X (portée ~sqrt(2)). À x=2.2 un cercle
		// r=0.3 touche le coin, alors qu'une AABB (portée 1) ne toucherait pas.
		NkManifold2D mc;
		CHECK(NkOBB2DvsCircle({0, 0}, {1, 1}, PI4, {1.6f, 0}, 0.3f, mc), "OBB-cercle touche le coin (45deg)");
		NkManifold2D mc2;
		CHECK(!NkOBB2DvsCircle({0, 0}, {1, 1}, 0.f, {1.6f, 0}, 0.3f, mc2), "AABB-cercle (0deg) ne touche pas a 1.6");
	}

	// ── Raycast ──────────────────────────────────────────────────────────────
	{
		NkRay3D ray;
		ray.origin = {-5, 0, 0};
		ray.dir = {1, 0, 0};
		ray.maxT = 100.f;
		NkRayHit3D h;
		CHECK(NkRaySphere(ray, {0, 0, 0}, 1.f, h) && Near(h.t, 4.f), "ray-sphere t=4");
		NkRayHit3D hb;
		CHECK(NkRayAABB3D(ray, {-1, -1, -1}, {1, 1, 1}, hb) && Near(hb.t, 4.f), "ray-aabb t=4");
		NkRay3D miss;
		miss.origin = {-5, 5, 0};
		miss.dir = {1, 0, 0};
		miss.maxT = 100.f;
		NkRayHit3D hm;
		CHECK(!NkRaySphere(miss, {0, 0, 0}, 1.f, hm), "ray-sphere miss");
	}

	// ── World : broadphase + narrowphase + filtrage layers ───────────────────
	{
		NkWorld world;
		world.AddBody(NkShape::Sphere({0, 0, 0}, 1.f));
		world.AddBody(NkShape::Sphere({1.5f, 0, 0}, 1.f));
		world.AddBody(NkShape::Sphere({100, 0, 0}, 1.f)); // loin
		world.Step();
		CHECK(world.Pairs().Size() == 1, "world: 1 paire (a-b, c isole)");

		NkWorld w2;
		w2.AddBody(NkShape::Sphere({0, 0, 0}, 1.f), 0x1, 0x1);	  // layer 1 seulement
		w2.AddBody(NkShape::Sphere({1.5f, 0, 0}, 1.f), 0x2, 0x2); // layer 2 seulement
		w2.Step();
		CHECK(w2.Pairs().Size() == 0, "world: filtrage layers (pas de paire)");

		NkRay3D ray;
		ray.origin = {-5, 0, 0};
		ray.dir = {1, 0, 0};
		ray.maxT = 100.f;
		NkRayHit3D h;
		CHECK(world.Raycast3D(ray, h) && Near(h.t, 4.f), "world raycast hit sphere");
	}

	// ── GJK/EPA 3D : cohérence vs analytique + nouveaux types convexes ────────
	{
		// sphere-sphere via GJK/EPA == analytique (depth 0.5, normale +X)
		NkShape sa = NkShape::Sphere({0, 0, 0}, 1.f), sb = NkShape::Sphere({1.5f, 0, 0}, 1.f);
		NkManifold3D m;
		CHECK(NkGJKEPA3D(sa, sb, m), "gjk3d sphere-sphere overlap");
		CHECK(Near(m.points[0].depth, 0.5f, 2e-2f) && m.normal.x > 0.9f,
			  "gjk3d sphere-sphere depth/normal ~ analytique");
		NkShape sc = NkShape::Sphere({3, 0, 0}, 1.f);
		NkManifold3D m2;
		CHECK(!NkGJKEPA3D(sa, sc, m2), "gjk3d sphere-sphere separated");

		// box-box via GJK/EPA == analytique
		NkShape ba = NkShape::Box3D({0, 0, 0}, {1, 1, 1}), bb = NkShape::Box3D({1.5f, 0, 0}, {1, 1, 1});
		NkManifold3D mb;
		CHECK(NkGJKEPA3D(ba, bb, mb) && Near(mb.points[0].depth, 0.5f, 3e-2f) && mb.normal.x > 0.9f,
			  "gjk3d box-box depth/normal");

		// box-capsule (paire NON gérée analytiquement -> fallback GJK)
		NkShape box = NkShape::Box3D({0, 0, 0}, {1, 1, 1});
		NkShape cap =
			NkShape::Capsule3D({1.2f, -0.5f, 0}, {1.2f, 0.5f, 0}, 0.5f); // surface x=0.7 vs face x=1 -> depth 0.3
		NkManifold3D mc;
		CHECK(NkGJKEPA3D(box, cap, mc) && mc.normal.x > 0.8f, "gjk3d box-capsule overlap");
		CHECK(Near(mc.points[0].depth, 0.3f, 6e-2f), "gjk3d box-capsule depth ~0.3");

		// cylindre-sphère
		NkShape cyl = NkShape::Cylinder3D({0, 0, 0}, {0, 1, 0}, 1.f, 1.f); // axe Y, rayon 1
		NkShape cs = NkShape::Sphere({1.5f, 0, 0}, 1.f);				   // côté x=1 vs surface x=0.5 -> depth 0.5
		NkManifold3D mcy;
		CHECK(NkGJKEPA3D(cyl, cs, mcy) && mcy.normal.x > 0.8f, "gjk3d cylinder-sphere overlap");
		CHECK(Near(mcy.points[0].depth, 0.5f, 6e-2f), "gjk3d cylinder-sphere depth ~0.5");
		NkShape csf = NkShape::Sphere({3, 0, 0}, 1.f);
		NkManifold3D mcy2;
		CHECK(!NkGJKEPA3D(cyl, csf, mcy2), "gjk3d cylinder-sphere separated");

		// cône-sphère (booléens)
		NkShape cone = NkShape::Cone3D({0, 0, 0}, {0, 1, 0}, 2.f, 1.f);
		NkShape cos1 = NkShape::Sphere({1.1f, 0, 0}, 0.5f);
		NkManifold3D mco;
		CHECK(NkGJKEPA3D(cone, cos1, mco), "gjk3d cone-sphere overlap");
		NkShape cosf = NkShape::Sphere({3, 0, 0}, 0.5f);
		NkManifold3D mco2;
		CHECK(!NkGJKEPA3D(cone, cosf, mco2), "gjk3d cone-sphere separated");

		// convexe (tétraèdre) - sphère
		static const NkVec3f tet[4] = {{0, 0, 0}, {2, 0, 0}, {0, 2, 0}, {0, 0, 2}};
		NkShape cv = NkShape::Convex3D(tet, 4);
		NkShape cvs = NkShape::Sphere({-0.3f, 0.3f, 0.3f}, 0.5f);
		NkManifold3D mcv;
		CHECK(NkGJKEPA3D(cv, cvs, mcv), "gjk3d convex(tetra)-sphere overlap");
		NkShape cvsf = NkShape::Sphere({5, 5, 5}, 0.5f);
		NkManifold3D mcv2;
		CHECK(!NkGJKEPA3D(cv, cvsf, mcv2), "gjk3d convex-sphere separated");

		// triangle 3D - sphère
		static const NkVec3f tri[3] = {{-1, 0, -1}, {1, 0, -1}, {0, 0, 1}};
		NkShape t3 = NkShape::Triangle3D(tri);
		NkShape t3s = NkShape::Sphere({0, 0.3f, 0}, 0.5f);
		NkManifold3D mt3;
		CHECK(NkGJKEPA3D(t3, t3s, mt3), "gjk3d triangle-sphere overlap");
	}

	// ── Plan / half-space (analytique) via le world ──────────────────────────
	{
		NkWorld pw;
		pw.AddBody(NkShape::Plane3D({0, 0, 0}, {0, 1, 0})); // sol y=0, solide en dessous
		pw.AddBody(NkShape::Sphere({0, 0.5f, 0}, 1.f));		// s'enfonce de 0.5
		pw.Step();
		CHECK(pw.Pairs().Size() == 1, "world plane-sphere : 1 paire");
		if (pw.Pairs().Size() == 1) {
			const NkManifold3D &pm = pw.Pairs()[0].manifold;
			CHECK(pm.normal.y > 0.8f && Near(pm.points[0].depth, 0.5f, 6e-2f),
				  "world plane-sphere normale +Y depth 0.5");
		}
		NkWorld pw2;
		pw2.AddBody(NkShape::Plane3D({0, 0, 0}, {0, 1, 0}));
		pw2.AddBody(NkShape::Sphere({0, 5, 0}, 1.f)); // au-dessus, pas de contact
		pw2.Step();
		CHECK(pw2.Pairs().Size() == 0, "world plane-sphere separes");
	}

	// ── GJK/EPA 2D : polygone, triangle, fallback world ──────────────────────
	{
		static const NkVec3f sq1[4] = {{-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, {-1, 1, 0}};
		static const NkVec3f sq2[4] = {{0.5f, -1, 0}, {2.5f, -1, 0}, {2.5f, 1, 0}, {0.5f, 1, 0}};
		NkShape p1 = NkShape::Polygon2D(sq1, 4), p2 = NkShape::Polygon2D(sq2, 4);
		NkManifold2D m2d;
		CHECK(NkGJKEPA2D(p1, p2, m2d) && Near(m2d.points[0].depth, 0.5f, 6e-2f) && m2d.normal.x > 0.8f,
			  "gjk2d polygone-polygone depth 0.5");
		static const NkVec3f sq3[4] = {{5, -1, 0}, {7, -1, 0}, {7, 1, 0}, {5, 1, 0}};
		NkShape p3 = NkShape::Polygon2D(sq3, 4);
		NkManifold2D m2s;
		CHECK(!NkGJKEPA2D(p1, p3, m2s), "gjk2d polygone-polygone separes");

		static const NkVec3f tr2[3] = {{0, 0, 0}, {2, 0, 0}, {0, 2, 0}};
		NkShape tt = NkShape::Triangle2D(tr2);
		NkShape circ = NkShape::Circle2D({-0.3f, 0.3f}, 0.5f);
		NkManifold2D mt2;
		CHECK(NkGJKEPA2D(tt, circ, mt2), "gjk2d triangle-cercle overlap");
	}

	// ── World : nouveaux types convexes (dispatch -> GJK/EPA) ────────────────
	{
		NkWorld cw;
		cw.AddBody(NkShape::Cylinder3D({0, 0, 0}, {0, 1, 0}, 1.f, 1.f));
		cw.AddBody(NkShape::Sphere({1.4f, 0, 0}, 0.5f)); // côté x=1 vs surface x=0.9 -> overlap
		cw.Step();
		CHECK(cw.Pairs().Size() == 1, "world cylindre-sphere : 1 paire (dispatch GJK)");
	}

	// ── VAGUE 3 : concaves par décomposition + compound + événements ─────────
	{
		// Triangle mesh (quad XZ à y=0) vs sphère
		static const NkVec3f quad[4] = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}};
		static const uint32 idx[6] = {0, 1, 2, 0, 2, 3};
		NkShape mesh = NkShape::Trimesh3D(quad, 4, idx, 6);
		NkManifold3D m;
		CHECK(NkConvexVsTrimesh3D(mesh, NkShape::Sphere({0, 0.3f, 0}, 0.5f), m), "trimesh-sphere overlap");
		NkManifold3D m2;
		CHECK(!NkConvexVsTrimesh3D(mesh, NkShape::Sphere({0, 5, 0}, 0.5f), m2), "trimesh-sphere separated");

		// Heightfield plat (2x2, y=0) vs sphère
		static const float32 hh[4] = {0, 0, 0, 0};
		NkShape hf = NkShape::Heightfield3D({-1, 0, -1}, 2.f, 2.f, hh, 2, 2);
		NkManifold3D mh;
		CHECK(NkConvexVsHeightfield3D(hf, NkShape::Sphere({0, 0.3f, 0}, 0.5f), mh), "heightfield-sphere overlap");
		NkManifold3D mh2;
		CHECK(!NkConvexVsHeightfield3D(hf, NkShape::Sphere({0, 5, 0}, 0.5f), mh2), "heightfield-sphere separated");

		// Chain 2D (polyligne y=0) vs cercle
		static const NkVec3f chainV[3] = {{-2, 0, 0}, {0, 0, 0}, {2, 0, 0}};
		NkShape chain = NkShape::Chain2D(chainV, 3);
		NkManifold2D mc;
		CHECK(NkConvexVsChain2D(chain, NkShape::Circle2D({0, 0.3f}, 0.5f), mc), "chain2D-cercle overlap");
		NkManifold2D mc2;
		CHECK(!NkConvexVsChain2D(chain, NkShape::Circle2D({0, 5}, 0.5f), mc2), "chain2D-cercle separated");
	}

	// ── World : trimesh + compound (dispatch) ────────────────────────────────
	{
		static const NkVec3f quad[4] = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}};
		static const uint32 idx[6] = {0, 1, 2, 0, 2, 3};
		NkWorld w;
		w.AddBody(NkShape::Trimesh3D(quad, 4, idx, 6));
		w.AddBody(NkShape::Sphere({0, 0.3f, 0}, 0.5f));
		w.Step();
		CHECK(w.Pairs().Size() == 1, "world trimesh-sphere : 1 paire");

		// Compound (2 sphères) vs sphère touchant l'une d'elles
		static const NkShape kids[2] = {NkShape::Sphere({-1, 0, 0}, 0.5f), NkShape::Sphere({1, 0, 0}, 0.5f)};
		NkWorld wc;
		wc.AddBody(NkShape::Compound(kids, 2));
		wc.AddBody(NkShape::Sphere({1.f, 0.6f, 0}, 0.5f)); // proche du child (1,0,0)
		wc.Step();
		CHECK(wc.Pairs().Size() == 1, "world compound-sphere : 1 paire (sous-forme)");
	}

	// ── Événements : enter / stay / exit ─────────────────────────────────────
	{
		NkWorld w;
		w.AddBody(NkShape::Sphere({0, 0, 0}, 1.f));
		uint32 b = w.AddBody(NkShape::Sphere({1.5f, 0, 0}, 1.f));
		w.Step(); // frame 1 : entrée
		CHECK(w.EnterEvents().Size() == 1 && w.StayEvents().Size() == 0 && w.ExitEvents().Size() == 0,
			  "events: ENTER frame 1");
		w.Step(); // frame 2 : maintien
		CHECK(w.EnterEvents().Size() == 0 && w.StayEvents().Size() == 1 && w.ExitEvents().Size() == 0,
			  "events: STAY frame 2");
		w.SetShape(b, NkShape::Sphere({5, 0, 0}, 1.f)); // on écarte b
		w.Step();										// frame 3 : sortie
		CHECK(w.EnterEvents().Size() == 0 && w.StayEvents().Size() == 0 && w.ExitEvents().Size() == 1,
			  "events: EXIT frame 3");
	}

	// ── VAGUE 4 : OBB 3D orientée + broadphase Sweep-and-Prune ───────────────
	{
		// OBB tournée 45° autour de Z : son coin porte à ~1.41 sur +X ; une AABB ne
		// porte qu'à 1.0. Une sphère à x=1.3 (surface 1.1) touche l'OBB, pas l'AABB.
		const float32 s22 = 0.38268343f, c22 = 0.92387953f; // quat 45° autour de Z
		NkShape obb = NkShape::OBB3D({0, 0, 0}, {1, 1, 1}, math::NkQuatf(0.f, 0.f, s22, c22));
		NkShape aabb = NkShape::Box3D({0, 0, 0}, {1, 1, 1});
		NkShape sp = NkShape::Sphere({1.3f, 0, 0}, 0.2f);
		NkManifold3D mo, ma;
		CHECK(NkGJKEPA3D(obb, sp, mo), "OBB3D 45deg vs sphere : overlap (coin ~1.41)");
		CHECK(!NkGJKEPA3D(aabb, sp, ma), "AABB vs sphere : pas de contact a 1.3 (portee 1.0)");

		// Dispatch world : l'OBB orientée doit être routée vers GJK (pas l'analytique AABB).
		NkWorld wo;
		wo.AddBody(NkShape::OBB3D({0, 0, 0}, {1, 1, 1}, math::NkQuatf(0.f, 0.f, s22, c22)));
		wo.AddBody(NkShape::Sphere({1.3f, 0, 0}, 0.2f));
		wo.Step();
		CHECK(wo.Pairs().Size() == 1, "world OBB3D-sphere : 1 paire (dispatch GJK)");
	}
	{
		// Sweep-and-Prune : chaîne de 5 sphères, seules les adjacentes se touchent.
		NkWorld sw;
		for (int32 i = 0; i < 5; ++i)
			sw.AddBody(NkShape::Sphere({(float32)i, 0.f, 0.f}, 0.6f));
		sw.Step();
		CHECK(sw.Pairs().Size() == 4, "SAP : 4 paires adjacentes (chaine de 5 spheres)");

		// Sphères toutes éloignées -> 0 paire (le balayage prune tout).
		NkWorld sw2;
		for (int32 i = 0; i < 6; ++i)
			sw2.AddBody(NkShape::Sphere({(float32)i * 10.f, 0.f, 0.f}, 0.6f));
		sw2.Step();
		CHECK(sw2.Pairs().Size() == 0, "SAP : 0 paire (spheres eloignees)");
	}

	// ── VAGUE 5 : requêtes de scène (raycast exact + overlap) ────────────────
	{
		const float32 s22 = 0.38268343f, c22 = 0.92387953f; // 45° autour de Z
		// OBB identité == AABB : rayon +X vers boîte à l'origine -> t=4
		NkRay3D rx;
		rx.origin = {-5, 0, 0};
		rx.dir = {1, 0, 0};
		rx.maxT = 100.f;
		NkRayHit3D h;
		CHECK(NkRayOBB3D(rx, {0, 0, 0}, {1, 1, 1}, math::NkQuatf(), h) && Near(h.t, 4.f),
			  "ray-OBB(identite)==AABB t=4");
		// OBB tournée 45° : portée en Y = ~1.414 -> rayon +Y depuis y=-5 entre à t~3.586
		NkRay3D ry;
		ry.origin = {0, -5, 0};
		ry.dir = {0, 1, 0};
		ry.maxT = 100.f;
		NkRayHit3D h2;
		CHECK(NkRayOBB3D(ry, {0, 0, 0}, {1, 1, 1}, math::NkQuatf(0.f, 0.f, s22, c22), h2) && Near(h2.t, 3.5858f, 1e-2f),
			  "ray-OBB 45deg t~3.586");
		// ray-plane
		NkRayHit3D hp;
		CHECK(NkRayPlane3D(ry, {0, 0, 0}, {0, 1, 0}, hp) && Near(hp.t, 5.f), "ray-plane t=5");
		// ray-triangle (Möller-Trumbore)
		NkRayHit3D ht;
		CHECK(NkRayTriangle3D(ry, {-1, 0, -1}, {1, 0, -1}, {0, 0, 1}, ht) && Near(ht.t, 5.f), "ray-triangle t=5");
	}

	// ── World : raycast exact (OBB/plan/trimesh) + Overlap ───────────────────
	{
		NkWorld w;
		w.AddBody(NkShape::Plane3D({0, 0, 0}, {0, 1, 0}));
		NkRay3D ray;
		ray.origin = {0, 5, 0};
		ray.dir = {0, -1, 0};
		ray.maxT = 100.f;
		NkRayHit3D h;
		CHECK(w.Raycast3D(ray, h) && Near(h.t, 5.f) && h.normal.y > 0.8f, "world raycast plane t=5 normale+Y");

		static const NkVec3f quad[4] = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}};
		static const uint32 idx[6] = {0, 1, 2, 0, 2, 3};
		NkWorld wm;
		wm.AddBody(NkShape::Trimesh3D(quad, 4, idx, 6));
		NkRayHit3D hm;
		CHECK(wm.Raycast3D(ray, hm) && Near(hm.t, 5.f), "world raycast trimesh t=5");

		// Overlap : forme arbitraire vs monde
		NkWorld wo;
		wo.AddBody(NkShape::Sphere({0, 0, 0}, 1.f));
		wo.AddBody(NkShape::Sphere({1.5f, 0, 0}, 1.f));
		wo.AddBody(NkShape::Sphere({100, 0, 0}, 1.f));
		NkVector<uint32> ids;
		const uint32 cnt = wo.Overlap(NkShape::Sphere({0.7f, 0, 0}, 1.f), ids);
		CHECK(cnt == 2, "Overlap sphere : 2 corps touches (pas le lointain)");
	}

	// ── VAGUE 6 : ray-cast convexe générique (GJK/CA) + shape cast ───────────
	{
		NkRay3D ray;
		ray.origin = {-5, 0, 0};
		ray.dir = {1, 0, 0};
		ray.maxT = 100.f;
		// ray vs sphère via CA == analytique (t=4)
		NkRayHit3D h;
		CHECK(NkRayConvex3D(ray, NkShape::Sphere({0, 0, 0}, 1.f), h) && Near(h.t, 4.f, 1e-2f),
			  "ray-convexe sphere t=4 (CA)");
		// ray vs capsule (côté à x=-0.5) -> t=4.5
		NkRayHit3D hc;
		CHECK(NkRayConvex3D(ray, NkShape::Capsule3D({0, -1, 0}, {0, 1, 0}, 0.5f), hc) && Near(hc.t, 4.5f, 2e-2f),
			  "ray-convexe capsule t=4.5 (CA)");
		// ray vs cône (booléen : touche)
		NkRayHit3D hco;
		CHECK(NkRayConvex3D(ray, NkShape::Cone3D({0, -1, 0}, {0, 1, 0}, 2.f, 1.f), hco),
			  "ray-convexe cone (CA) touche");

		// World : raycast exact sur un corps capsule
		NkWorld w;
		w.AddBody(NkShape::Capsule3D({0, -1, 0}, {0, 1, 0}, 0.5f));
		NkRayHit3D hw;
		CHECK(w.Raycast3D(ray, hw) && Near(hw.t, 4.5f, 2e-2f), "world raycast capsule t=4.5 (exact)");
	}
	{
		// Shape cast : sphère r=0.5 partant de x=-5 vers +X, cible sphère r=1 à l'origine.
		// Contact quand |centre| = 1.5 -> centre à x=-1.5 -> distance parcourue 3.5.
		NkWorld w;
		w.AddBody(NkShape::Sphere({0, 0, 0}, 1.f));
		NkRayHit3D hit;
		CHECK(w.ShapeCast(NkShape::Sphere({-5, 0, 0}, 0.5f), {1, 0, 0}, 100.f, hit) && Near(hit.t, 3.5f, 2e-2f),
			  "shapecast sphere TOI=3.5");
		// Passe au-dessus -> rate
		NkRayHit3D hit2;
		CHECK(!w.ShapeCast(NkShape::Sphere({-5, 5, 0}, 0.5f), {1, 0, 0}, 100.f, hit2),
			  "shapecast sphere rate (passe au-dessus)");
	}

	// ── VAGUE 7 : Dynamic AABB Tree (DBVH) — requêtes accélérées ─────────────
	{
		NkDbvh tree(0.f); // marge 0 -> Query exacte (== brute force)
		int32 proxies[9];
		uint32 k = 0;
		for (int32 i = 0; i < 3; ++i)
			for (int32 j = 0; j < 3; ++j) {
				NkAABB3D b;
				NkVec3f c{(float32)i * 2.f, (float32)j * 2.f, 0.f};
				b.min = c - NkVec3f{0.4f, 0.4f, 0.4f};
				b.max = c + NkVec3f{0.4f, 0.4f, 0.4f};
				proxies[k] = tree.Insert(b, k);
				++k;
			}
		NkVector<uint32> res;
		// toute la grille
		tree.Query(NkAABB3D{{-1, -1, -1}, {5, 5, 1}}, res);
		CHECK(res.Size() == 9, "DBVH Query : 9 boites (toute la grille)");
		// coin 2x2 (centres (0,0)(0,2)(2,0)(2,2))
		tree.Query(NkAABB3D{{-0.5f, -0.5f, -0.5f}, {2.5f, 2.5f, 0.5f}}, res);
		CHECK(res.Size() == 4, "DBVH Query : 4 boites (coin 2x2)");
		// région lointaine -> 0
		tree.Query(NkAABB3D{{100, 100, -1}, {101, 101, 1}}, res);
		CHECK(res.Size() == 0, "DBVH Query : 0 boite (loin)");
		// raycast le long de la rangée y=0 -> 3 boites
		NkRay3D ray;
		ray.origin = {-5, 0, 0};
		ray.dir = {1, 0, 0};
		ray.maxT = 100.f;
		tree.RayCast(ray, res);
		CHECK(res.Size() == 3, "DBVH RayCast : 3 boites (rangee y=0)");
		// retrait d'une boite -> 8 dans la grille
		tree.Remove(proxies[0]);
		tree.Query(NkAABB3D{{-1, -1, -1}, {5, 5, 1}}, res);
		CHECK(res.Size() == 8, "DBVH Remove : 8 boites restantes");
		// update : déplacer une boite hors grille puis requêter la grille -> 7
		NkAABB3D away;
		away.min = {50, 50, -0.4f};
		away.max = {50.8f, 50.8f, 0.4f};
		tree.Update(proxies[4], away);
		tree.Query(NkAABB3D{{-1, -1, -1}, {5, 5, 1}}, res);
		CHECK(res.Size() == 7, "DBVH Update : boite deplacee hors grille");
		tree.Query(NkAABB3D{{49, 49, -1}, {52, 52, 1}}, res);
		CHECK(res.Size() == 1, "DBVH Update : boite retrouvee a sa nouvelle position");
	}

	// ── VAGUE 9 : équilibrage DBVH (AVL) + queries world via l'arbre ─────────
	{
		// Insertion de 64 boîtes EN ORDRE TRIÉ (pire cas sans équilibrage -> arbre
		// dégénéré de hauteur ~63). Avec rotations AVL, hauteur ~log2(64)=6 (<= ~12).
		NkDbvh tree(0.f);
		for (int32 i = 0; i < 64; ++i) {
			NkAABB3D b;
			NkVec3f c{(float32)i, 0.f, 0.f};
			b.min = c - NkVec3f{0.3f, 0.3f, 0.3f};
			b.max = c + NkVec3f{0.3f, 0.3f, 0.3f};
			tree.Insert(b, (uint32)i);
		}
		CHECK(tree.Height() <= 12, "DBVH equilibrage : hauteur bornee apres 64 inserts tries");
		// requête correcte malgré l'équilibrage
		NkVector<uint32> res;
		tree.Query(NkAABB3D{{9.5f, -1, -1}, {12.5f, 1, 1}}, res);
		CHECK(res.Size() == 3, "DBVH equilibre : Query exacte (boites 10,11,12)");
	}
	{
		// Queries du world accélérées par le DBVH (résultats inchangés).
		NkWorld w;
		w.AddBody(NkShape::Sphere({0, 0, 0}, 1.f));
		w.AddBody(NkShape::Sphere({1.5f, 0, 0}, 1.f));
		w.AddBody(NkShape::Sphere({100, 0, 0}, 1.f));
		NkRay3D ray;
		ray.origin = {-5, 0, 0};
		ray.dir = {1, 0, 0};
		ray.maxT = 100.f;
		NkRayHit3D h;
		CHECK(w.Raycast3D(ray, h) && Near(h.t, 4.f), "world raycast via DBVH t=4");
		NkVector<uint32> ids;
		CHECK(w.Overlap(NkShape::Sphere({0.7f, 0, 0}, 1.f), ids) == 2, "world Overlap via DBVH : 2 corps");
	}

	// ── VAGUE 10 : manifolds MULTI-POINTS 2D (clipping polygones) ────────────
	{
		// box2D vs box2D côte à côte -> 2 points de contact (face contre face).
		NkManifold2D m;
		CHECK(NkCollidePolygons2D(NkShape::Box2D({0, 0}, {1, 1}), NkShape::Box2D({1.5f, 0}, {1, 1}), m),
			  "clip box2D overlap");
		CHECK(m.count == 2, "clip box2D : 2 points de contact");
		CHECK(m.normal.x > 0.8f && Near(m.points[0].depth, 0.5f, 2e-2f), "clip box2D normale +X depth 0.5");

		// empilement : caisse posée sur une autre -> 2 points, normale +Y (stabilité).
		NkManifold2D ms;
		CHECK(NkCollidePolygons2D(NkShape::Box2D({0, 0}, {1, 1}), NkShape::Box2D({0, 1.9f}, {1, 1}), ms) &&
				  ms.count == 2 && ms.normal.y > 0.8f,
			  "clip box2D empilement : 2 pts normale +Y");

		// séparées -> pas de collision
		NkManifold2D m2;
		CHECK(!NkCollidePolygons2D(NkShape::Box2D({0, 0}, {1, 1}), NkShape::Box2D({5, 0}, {1, 1}), m2),
			  "clip box2D separes");

		// triangle vs boîte (polygone général)
		static const NkVec3f tri[3] = {{0, 0, 0}, {2, 0, 0}, {0, 2, 0}};
		NkManifold2D mt;
		CHECK(NkCollidePolygons2D(NkShape::Triangle2D(tri), NkShape::Box2D({-0.3f, 0.3f}, {0.5f, 0.5f}), mt),
			  "clip triangle2D-box overlap");

		// World : box2D-box2D passe par le clipping -> manifold 2 points
		NkWorld w;
		w.AddBody(NkShape::Box2D({0, 0}, {1, 1}));
		w.AddBody(NkShape::Box2D({1.5f, 0}, {1, 1}));
		w.Step();
		CHECK(w.Pairs().Size() == 1 && w.Pairs()[0].manifold.count == 2, "world box2D-box2D : manifold 2 points");
	}

	// ── VAGUE 11 : manifolds MULTI-POINTS 3D (box-box, EPA + clipping de face) ─
	{
		// Empilement : caisse posée sur une autre -> 4 points, normale +Y.
		NkManifold3D m;
		CHECK(NkCollideBoxBox3D(NkShape::Box3D({0, 0, 0}, {1, 1, 1}), NkShape::Box3D({0, 1.9f, 0}, {1, 1, 1}), m),
			  "boxbox3D empilement overlap");
		CHECK(m.count == 4, "boxbox3D : 4 points de contact");
		CHECK(m.normal.y > 0.8f && Near(m.points[0].depth, 0.1f, 3e-2f), "boxbox3D normale +Y depth ~0.1");

		// côte à côte sur X -> 4 points, normale +X.
		NkManifold3D mx;
		CHECK(NkCollideBoxBox3D(NkShape::Box3D({0, 0, 0}, {1, 1, 1}), NkShape::Box3D({1.8f, 0, 0}, {1, 1, 1}), mx) &&
				  mx.count == 4 && mx.normal.x > 0.8f,
			  "boxbox3D cote-a-cote X : 4 pts normale +X");

		// séparées -> pas de collision
		NkManifold3D m2;
		CHECK(!NkCollideBoxBox3D(NkShape::Box3D({0, 0, 0}, {1, 1, 1}), NkShape::Box3D({5, 0, 0}, {1, 1, 1}), m2),
			  "boxbox3D separes");

		// World : box3D-box3D passe par le clipping -> manifold 4 points
		NkWorld w;
		w.AddBody(NkShape::Box3D({0, 0, 0}, {1, 1, 1}));
		w.AddBody(NkShape::Box3D({0, 1.9f, 0}, {1, 1, 1}));
		w.Step();
		CHECK(w.Pairs().Size() == 1 && w.Pairs()[0].manifold.count == 4, "world box3D-box3D : manifold 4 points");
	}

	// ── VAGUE 12 : CCD (SweepBody, anti-tunneling) ───────────────────────────
	{
		NkWorld w;
		// mur fin à x=5 (demi-épaisseur 0.1) + petite sphère rapide partant de x=0.
		w.AddBody(NkShape::Box3D({5, 0, 0}, {0.1f, 5, 5}));
		const uint32 ball = w.AddBody(NkShape::Sphere({0, 0, 0}, 0.2f));
		NkRayHit3D hit;
		// déplacement de +10 en X : doit toucher le mur AVANT de le traverser.
		// face mur x=4.9 ; surface sphère atteint 4.9 quand centre=4.7 -> distance 4.7.
		CHECK(w.SweepBody(ball, {10, 0, 0}, hit) && Near(hit.t, 4.7f, 3e-2f),
			  "CCD SweepBody : impact mur a 4.7 (anti-tunneling)");
		// déplacement vers le bas : aucun obstacle -> pas d'impact.
		NkRayHit3D hit2;
		CHECK(!w.SweepBody(ball, {0, -10, 0}, hit2), "CCD SweepBody : pas d'impact (direction libre)");
	}

	// ── VAGUE 13 : contacts persistants (IDs de feature + warm-starting) ─────
	{
		// IDs de contact stables : même config -> mêmes ids (matchables entre frames).
		NkManifold3D m1, m2;
		NkCollideBoxBox3D(NkShape::Box3D({0, 0, 0}, {1, 1, 1}), NkShape::Box3D({0, 1.9f, 0}, {1, 1, 1}), m1);
		NkCollideBoxBox3D(NkShape::Box3D({0, 0, 0}, {1, 1, 1}), NkShape::Box3D({0, 1.9f, 0}, {1, 1, 1}), m2);
		bool sameIds = (m1.count == m2.count);
		for (int32 i = 0; i < m1.count; ++i)
			sameIds = sameIds && (m1.points[i].id == m2.points[i].id);
		CHECK(sameIds && m1.count == 4, "contacts : IDs de feature stables (4 pts identiques)");
		// ids distincts entre les 4 points
		bool distinct = m1.points[0].id != m1.points[1].id && m1.points[1].id != m1.points[2].id;
		CHECK(distinct, "contacts : IDs distincts par point");

		// Persistance world : 2 caisses, 2 Step -> warm + manifold précédent.
		NkWorld w;
		const uint32 a = w.AddBody(NkShape::Box3D({0, 0, 0}, {1, 1, 1}));
		const uint32 b = w.AddBody(NkShape::Box3D({0, 1.9f, 0}, {1, 1, 1}));
		w.Step();
		CHECK(w.Pairs().Size() == 1 && !w.Pairs()[0].warm, "warm : frame 1 = NOUVELLE paire (warm=false)");
		w.Step();
		CHECK(w.Pairs().Size() == 1 && w.Pairs()[0].warm, "warm : frame 2 = paire PERSISTANTE (warm=true)");
		NkManifold3D prev;
		CHECK(w.GetPreviousManifold(a, b, prev) && prev.count == 4, "warm : manifold precedent recupere (4 pts)");
	}

	// ── VAGUE 14 (23/12/2026) : le contact FANTÔME du box-box ──────────────────────
	// Deux boîtes de châssis de jouet (60 x 20 x 120 mm et 66 x 20 x 130 mm), même cap à
	// 1,4 degré près, 40 mm flanc à flanc : AUCUN contact n'est possible (les axes séparateurs
	// le prouvent). Mesuré le 23/12 dans un banc de petits véhicules : NkCollideBoxBox3D, qui
	// croit le GJK de NkGJKEPA3D, en annonçait un sur 5 des 45 poses (hauteurs différentes, caps
	// 30, 60, 106, 135 degrés) : un mur invisible jusqu'à 58 mm entre deux châssis de jouet en virage.
	{
		const float32 kDegRad = 0.01745329f;
		const float32 caps[9] = {0.f, 15.f, 30.f, 45.f, 60.f, 90.f, 106.f, 135.f, 170.f};
		const float32 decs[5] = {0.f, 0.019f, 0.019f, 0.019f, 0.019f};
		const float32 dys[5] = {0.f, 0.f, 0.0039f, 0.f, 0.0039f};
		const float32 dpsis[5] = {0.f, 0.f, 0.f, -1.4f, -1.4f};
		const NkVec3f hA{0.030f, 0.010f, 0.060f}, hB{0.033f, 0.010f, 0.065f};
		// Compte les poses où NkCollideBoxBox3D rend un contact (journal : les nomme).
		auto compterFantomes = [&](bool journal) -> int32 {
			int32 fantomes = 0;
			for (int32 v = 0; v < 5; ++v)
				for (int32 c = 0; c < 9; ++c) {
					const float32 th = caps[c] * kDegRad, thB = (caps[c] + dpsis[v]) * kDegRad;
					const math::NkQuatf qA(0.f, math::NkSin(0.5f * th), 0.f, math::NkCos(0.5f * th));
					const math::NkQuatf qB(0.f, math::NkSin(0.5f * thB), 0.f, math::NkCos(0.5f * thB));
					const NkVec3f av = qA * NkVec3f{0.f, 0.f, 1.f}, dr = qA * NkVec3f{1.f, 0.f, 0.f};
					const NkVec3f pA{0.f, 0.05f, 0.f};
					const NkVec3f pB = pA + dr * (hA.x + hB.x + 0.040f) + av * decs[v] + NkVec3f{0.f, dys[v], 0.f};
					NkShape sA = NkShape::Box3D(pA, hA), sB = NkShape::Box3D(pB, hB);
					sA.orientation = qA;
					sB.orientation = qB;
					NkManifold3D m;
					if (NkCollideBoxBox3D(sA, sB, m) && m.count > 0) {
						++fantomes;
						if (journal)
							logger.Errorf("  [fantome] cap %.0f deg, decalage %.0f mm, dy %.1f mm, dpsi %.1f deg\n",
										  caps[c], 1000.f * decs[v], 1000.f * dys[v], dpsis[v]);
					}
				}
			return fantomes;
		};
		const int32 fantomes = compterFantomes(true);
		logger.Infof("  vague 14 : %d contact(s) fantome(s) sur 45 poses separees de 40 mm\n", fantomes);
		CHECK(fantomes == 0, "box-box OBB : aucun contact fantome sur 45 poses separees de 40 mm");
		// Contre-épreuve DANS la suite : le levier des 15 axes coupé, le GJK seul (le chemin d'avant la
		// correction) doit rendre des fantômes ; sinon ce banc ne prouve rien. (Sauté si la suite tourne
		// déjà levier coupé, --sans-garde-sat : c'est alors le CHECK ci-dessus qui rougit.)
		if (NkBoxBox3DSATGuard()) {
			NkBoxBox3DSATGuard() = false;
			const int32 unguarded = compterFantomes(false);
			NkBoxBox3DSATGuard() = true;
			logger.Infof("  vague 14, contre-epreuve levier coupe : %d fantome(s) (le GJK seul)\n", unguarded);
			CHECK(unguarded > 0, "contre-epreuve : levier des 15 axes coupe, les fantomes du GJK reviennent");
		}
		// Et deux boîtes qui se touchent VRAIMENT (2 mm de recouvrement, mêmes poses tournées) restent
		// en contact : la correction ne doit pas tout couper.
		int32 touches = 0;
		const float32 capsT[2] = {30.f, 60.f};
		for (int32 c = 0; c < 2; ++c) {
			const float32 th = capsT[c] * kDegRad;
			const math::NkQuatf q(0.f, math::NkSin(0.5f * th), 0.f, math::NkCos(0.5f * th));
			const NkVec3f av = q * NkVec3f{0.f, 0.f, 1.f}, dr = q * NkVec3f{1.f, 0.f, 0.f};
			const NkVec3f pA{0.f, 0.05f, 0.f};
			const NkVec3f pB = pA + dr * (hA.x + hB.x - 0.002f) + av * 0.019f + NkVec3f{0.f, 0.0039f, 0.f};
			NkShape sA = NkShape::Box3D(pA, hA), sB = NkShape::Box3D(pB, hB);
			sA.orientation = q;
			sB.orientation = q;
			NkManifold3D m;
			if (NkCollideBoxBox3D(sA, sB, m) && m.count > 0)
				++touches;
		}
		CHECK(touches == 2, "box-box OBB : deux boites qui se recouvrent de 2 mm restent en contact");
	}

	logger.Info("=== NKCollision : {0} passes, {1} echecs ===\n", g_pass, g_fail);
	return g_fail == 0 ? 0 : 1;
}
