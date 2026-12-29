/**
 * @file test_particles2d.cpp
 * @brief les temoins de NkParticles2D (2026-09-29).
 * @details ⚠️ POURQUOI ICI : comme test_water_coupling.cpp, `NKPhysics_Tests` ramasse
 *          les .cpp de `tests/` et est deja dans la liste `allow` : aucune cible neuve.
 *
 *          PRE-ENREGISTREMENT — ecrit AVANT d'avoir lu un chiffre. Chaque temoin qui
 *          peut etre vert par accident a son NEGATIF, qui doit rougir s'il ne mesure
 *          rien :
 *            (q1) chaque preset seul, 10 s : positions finies, dans la boite, au repos
 *            (q2) eau : densite INTERIEURE entre 0,85 et 1,45 rho0 (ni gaz, ni ecrasee)
 *            (q3) ballon : aire / aire de repos entre 0,8 et 1,15 ;
 *                 (q3n) COUPE, il se degonfle sous 0,6
 *            (q4) blob : il COULE — sa hauteur perd plus de 12 % entre 0,5 s et 10 s ;
 *                 (q4n) plasticite nulle : il en perd moins de 8 % (elastique)
 *            (q5) cristal a T = 100 : plus de 20 liaisons rompues ;
 *                 (q5n) a T = 0 : AUCUNE
 *            (q6) couplage, apesanteur : un blob lance sur une caisse rigide libre la
 *                 met en mouvement ET la quantite de mouvement totale est conservee a
 *                 10 % pres ; (q6n) couplage coupe : la caisse ne bouge pas
 *            (q7) eau versee sur une boite STATIQUE inclinee : a AUCUNE image une
 *                 particule n'a son centre dans la boite ; (q7n) sans le monde rigide, oui
 *            (q8) boite 2D inclinee de 0,6 rad lachee sur un sol : elle bascule a plat
 *                 (correctif NkTransformShape du 2026-09-29, NkRigidBody.h)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPhysics/NkParticles2D.h"
#include "NKPhysics/NkParticles2DFactory.h"
#include "NKPhysics/NkPhysicsWorld.h"
#include "NKMath/NkFunctions.h"

#include <cstdio>

using namespace nkentseu;
using namespace nkentseu::physics;

namespace {
	int *gPass = nullptr;
	int *gFail = nullptr;

	void Probe(bool ok, const char *what, float32 value) {
		std::fprintf(stderr, "  [%s] %-70s %9.3f\n", ok ? "ok" : "FAIL", what, static_cast<double>(value));
		if (ok) {
			++*gPass;
		} else {
			++*gFail;
		}
	}

	void Advance(NkParticles2D &p, float32 seconds, NkPhysicsWorld *w = nullptr) {
		const int32 n = static_cast<int32>(seconds * 60.f + 0.5f);
		for (int32 k = 0; k < n; ++k) {
			p.Step(1.f / 60.f, w);
			if (w != nullptr) {
				w->Step(1.f / 60.f);
			}
		}
	}

	float32 Absf(float32 v) {
		return v < 0.f ? -v : v;
	}

	float32 AngleZ(const math::NkQuatf &q) {
		return 2.f * math::NkAtan2(q.z, q.w);
	}

	void ProbePresets() {
		struct Case {
				const char *name;
				int32 (*create)(NkParticles2D &);
		};

		const Case testCase[] = {
			{"(q1) ballon", [](NkParticles2D &p) { return NkCreateBalloonP2D(p, NkVec2f(0.f, 2.f)); }},
			{"(q1) blob",
			 [](NkParticles2D &p) {
				 return NkCreateBlobP2D(p, NkVec2f(0.f, 1.f), 0.42f, NkPresetP2D::NK_PresetP2D_Blob);
			 }},
			{"(q1) gelee", [](NkParticles2D &p) { return NkCreateJellyP2D(p, NkVec2f(0.f, 2.f)); }},
			{"(q1) eau",
			 [](NkParticles2D &p) {
				 return NkCreateFluidP2D(p, NkVec2f(0.f, 1.f), 0.6f, NkPresetP2D::NK_PresetP2D_Water);
			 }},
			{"(q1) miel",
			 [](NkParticles2D &p) {
				 return NkCreateFluidP2D(p, NkVec2f(0.f, 1.f), 0.5f, NkPresetP2D::NK_PresetP2D_Honey);
			 }},
			{"(q1) sable",
			 [](NkParticles2D &p) {
				 return NkCreateFluidP2D(p, NkVec2f(0.f, 1.f), 0.5f, NkPresetP2D::NK_PresetP2D_Sand);
			 }},
			{"(q1) cristal", [](NkParticles2D &p) { return NkCreateCrystalP2D(p, NkVec2f(0.f, 0.6f), false); }},
			{"(q1) tissu", [](NkParticles2D &p) { return NkCreateFabricP2D(p, NkVec2f(0.f, 10.f)); }},
			{"(q1) corde", [](NkParticles2D &p) { return NkCreateRopeP2D(p, NkVec2f(0.f, 10.f)); }},
			{"(q1) pont", [](NkParticles2D &p) { return NkCreateBridgeP2D(p, NkVec2f(-2.f, 3.f), NkVec2f(2.f, 3.f)); }},
		};
		for (const Case &c : testCase) {
			NkParticles2D p;
			const int32 ci = c.create(p);
			const uint32 n0 = static_cast<uint32>(p.particles.Size());
			Advance(p, 10.f);
			bool finished = ci >= 0 && n0 > 0;
			bool inside = true;
			float32 vmax = 0.f;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				const NkParticle2D &q = p.particles[i];
				finished = finished && q.pos.x == q.pos.x && q.pos.y == q.pos.y;
				inside = inside && q.pos.y > -0.01f && q.pos.y < 14.01f;
				vmax = vmax > q.vel.Len() ? vmax : q.vel.Len();
			}
			char what[96];
			std::snprintf(what, sizeof(what), "%s : fini, dans la boite, au repos (vmax m/s)", c.name);
			Probe(finished && inside && vmax < 4.f && p.particles.Size() == n0, what, vmax);
		}
	}

	void ProbeWater() {
		NkParticles2D p;
		const int32 ci = NkCreateFluidP2D(p, NkVec2f(0.f, 0.8f), 0.8f, NkPresetP2D::NK_PresetP2D_Water);
		p.settings.limits.left = -1.5f; // un bac etroit : de la profondeur
		p.settings.limits.right = 1.5f;
		Advance(p, 8.f);
		const NkBodyP2D &c = p.bodies[static_cast<uint32>(ci)];
		const float32 rho0 = p.FluidParams(NkMaterialP2D::NK_MaterialP2D_Water).rho0;
		float32 sum = 0.f;
		uint32 n = 0;
		for (uint32 i = c.start; i < c.start + c.count; ++i) {
			if (p.particles[i].density > 0.8f * rho0) {
				sum += p.particles[i].density;
				++n;
			}
		}
		const float32 r = n > 0 ? sum / static_cast<float32>(n) / rho0 : 0.f;
		Probe(r > 0.85f && r < 1.45f && n > c.count / 3u, "(q2) eau : densite interieure / rho0", r);
	}

	float32 BalloonArea(const NkParticles2D &p, uint32 ci) {
		const NkBodyP2D &c = p.bodies[ci];
		float32 a = 0.f;
		for (uint32 k = 0; k < c.count; ++k) {
			const NkVec2f &p0 = p.particles[c.start + k].pos;
			const NkVec2f &p1 = p.particles[c.start + (k + 1) % c.count].pos;
			a += p0.x * p1.y - p0.y * p1.x;
		}
		return 0.5f * a / c.restArea;
	}

	void ProbeBalloon() {
		{
			NkParticles2D p;
			const int32 ci = NkCreateBalloonP2D(p, NkVec2f(0.f, 2.f));
			Advance(p, 6.f);
			const float32 r = BalloonArea(p, static_cast<uint32>(ci));
			Probe(r > 0.8f && r < 1.15f, "(q3) ballon pose : aire / aire de repos", r);
		}
		{
			NkParticles2D p;
			const int32 ci = NkCreateBalloonP2D(p, NkVec2f(0.f, 2.f));
			p.Cut(NkVec2f(-1.f, 2.f), NkVec2f(1.f, 2.05f));
			Advance(p, 6.f);
			const float32 r = BalloonArea(p, static_cast<uint32>(ci));
			Probe(r < 0.6f && p.bodies[static_cast<uint32>(ci)].pressure == 0.f, "(q3n) ballon coupe : il se degonfle",
				  r);
		}
	}

	float32 BlobHeight(float32 plasticity, float32 &h05) {
		NkParticles2D p;
		const int32 ci = NkCreateBlobP2D(p, NkVec2f(0.f, 0.6f), 0.42f, NkPresetP2D::NK_PresetP2D_Blob);
		p.bodies[static_cast<uint32>(ci)].plasticity = plasticity;
		NkVec2f mn, mx;
		Advance(p, 0.5f);
		p.BodyBox(static_cast<uint32>(ci), mn, mx);
		h05 = mx.y - mn.y;
		Advance(p, 9.5f);
		p.BodyBox(static_cast<uint32>(ci), mn, mx);
		return mx.y - mn.y;
	}

	void ProbeBlob() {
		float32 h0 = 0.f;
		const float32 h1 = BlobHeight(7.f, h0);
		const float32 loss = 1.f - h1 / h0;
		Probe(loss > 0.12f, "(q4) blob : il coule (perte de hauteur 0,5 s -> 10 s)", loss);
		const float32 h1e = BlobHeight(0.f, h0);
		const float32 lossE = 1.f - h1e / h0;
		Probe(lossE < 0.08f, "(q4n) blob sans plasticite : il reste (perte de hauteur)", lossE);
	}

	void ProbeHeat() {
		for (int32 k = 0; k < 2; ++k) {
			NkParticles2D p;
			NkCreateCrystalP2D(p, NkVec2f(0.f, 0.6f), false);
			Advance(p, 2.f);
			const uint32 before = p.rupturesTotal;
			p.settings.temperature = k == 0 ? 100.f : 0.f;
			Advance(p, 10.f);
			const float32 n = static_cast<float32>(p.rupturesTotal - before);
			if (k == 0) {
				Probe(n > 20.f, "(q5) cristal a T = 100 : liaisons rompues", n);
			} else {
				Probe(n == 0.f, "(q5n) cristal a T = 0 : aucune rupture", n);
			}
		}
	}

	void ProbeCoupling() {
		for (int32 k = 0; k < 2; ++k) {
			const bool torque = k == 0;
			NkPhysicsConfig cfg;
			cfg.gravity = NkVec3f(0.f, 0.f, 0.f);
			NkPhysicsWorld w(cfg);
			NkBodyDef def;
			def.position = NkVec3f(1.2f, 5.f, 0.f);
			def.material.dynamicFriction = 0.f;
			def.material.staticFriction = 0.f;
			const NkBodyId id = w.CreateBody(def, collision::NkShape::Box2D(NkVec2f(1.2f, 5.f), NkVec2f(0.3f, 0.3f)));
			NkRigidBody *b = w.GetBody(id);
			const float32 mCrate = b->invMass > 0.f ? 1.f / b->invMass : 0.f;

			NkParticles2D p;
			p.settings.gravity = NkVec2f(0.f, 0.f);
			p.settings.limits.active = false;
			p.settings.airDamp = 0.f;
			const int32 ci = NkCreateBlobP2D(p, NkVec2f(0.f, 5.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob);
			p.bodies[static_cast<uint32>(ci)].rigidCoupling = torque;
			p.bodies[static_cast<uint32>(ci)].friction = 0.f;
			p.ApplyVelocity(static_cast<uint32>(ci), NkVec2f(2.f, 0.f));
			float32 mBlob = 0.f;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				mBlob += p.particles[i].mass;
			}
			const float32 qBefore = mBlob * 2.f;
			Advance(p, 1.5f, &w);
			b = w.GetBody(id);
			const float32 vCrate = b->linearVelocity.x;
			float32 qBlob = 0.f;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				qBlob += p.particles[i].mass * p.particles[i].vel.x;
			}
			const float32 qAfter = qBlob + mCrate * vCrate;
			if (torque) {
				const float32 gap = Absf(qAfter - qBefore) / qBefore;
				Probe(vCrate > 0.1f, "(q6) couplage : la caisse est mise en mouvement (m/s)", vCrate);
				Probe(gap < 0.10f, "(q6) couplage : quantite de mouvement conservee (ecart relatif)", gap);
			} else {
				Probe(Absf(vCrate) < 1.0e-4f, "(q6n) couplage coupe : la caisse ne bouge pas (m/s)", vCrate);
			}
		}
	}

	void ProbeStatic() {
		for (int32 k = 0; k < 2; ++k) {
			const bool withWorld = k == 0;
			NkPhysicsWorld w;
			NkBodyDef def;
			def.type = NkBodyType::NK_BodyType_Static;
			def.position = NkVec3f(0.f, 1.2f, 0.f);
			const float32 a0 = 0.4f;
			def.orientation.x = 0.f;
			def.orientation.y = 0.f;
			def.orientation.z = math::NkSin(a0 * 0.5f);
			def.orientation.w = math::NkCos(a0 * 0.5f);
			w.CreateBody(def, collision::NkShape::Box2D(NkVec2f(0.f, 1.2f), NkVec2f(1.0f, 0.2f)));

			NkParticles2D p;
			NkCreateFluidP2D(p, NkVec2f(0.f, 2.6f), 0.5f, NkPresetP2D::NK_PresetP2D_Water);
			// On compte a CHAQUE image (le maximum) : a la fin, l'eau a glisse au
			// sol dans les deux cas, et un compte final ne mesurerait rien.
			uint32 inside = 0;
			const float32 c = math::NkCos(a0), s = math::NkSin(a0);
			for (int32 image = 0; image < 240; ++image) {
				p.Step(1.f / 60.f, withWorld ? &w : nullptr);
				uint32 n = 0;
				for (uint32 i = 0; i < p.particles.Size(); ++i) {
					const NkVec2f d = p.particles[i].pos - NkVec2f(0.f, 1.2f);
					const float32 lx = d.x * c + d.y * s;
					const float32 ly = -d.x * s + d.y * c;
					n += (Absf(lx) < 1.0f && Absf(ly) < 0.2f) ? 1u : 0u;
				}
				inside = n > inside ? n : inside;
			}
			if (withWorld) {
				Probe(inside == 0, "(q7) eau sur boite statique inclinee : max. de particules dedans",
					  static_cast<float32>(inside));
			} else {
				Probe(inside > 0, "(q7n) sans monde rigide : l'eau traverse (particules dedans)",
					  static_cast<float32>(inside));
			}
		}
	}

	void ProbeBox2D() {
		NkPhysicsWorld w;
		NkBodyDef ground;
		ground.type = NkBodyType::NK_BodyType_Static;
		ground.position = NkVec3f(0.f, -0.5f, 0.f);
		w.CreateBody(ground, collision::NkShape::Box2D(NkVec2f(0.f, -0.5f), NkVec2f(10.f, 0.5f)));
		NkBodyDef b;
		b.position = NkVec3f(0.f, 2.f, 0.f);
		b.orientation.x = 0.f;
		b.orientation.y = 0.f;
		b.orientation.z = math::NkSin(0.3f);
		b.orientation.w = math::NkCos(0.3f);
		const NkBodyId id = w.CreateBody(b, collision::NkShape::Box2D(NkVec2f(0.f, 2.f), NkVec2f(0.3f, 0.3f)));
		for (int32 k = 0; k < 600; ++k) {
			w.Step(1.f / 60.f);
		}
		const NkRigidBody *r = w.GetBody(id);
		float32 a = AngleZ(r->orientation);
		// A plat = un multiple de 90 degres.
		const float32 quarter = 1.5707963f;
		while (a > quarter * 0.5f) {
			a -= quarter;
		}
		while (a < -quarter * 0.5f) {
			a += quarter;
		}
		Probe(Absf(a) < 0.05f && Absf(r->position.y - 0.3f) < 0.03f,
			  "(q8) boite 2D inclinee : bascule a plat (angle residuel rad)", a);
	}
} // namespace

int RunParticles2DTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const int before = fail;
	std::fprintf(stderr, "=== PARTICULES 2D (NkParticules2D) : corps mous, fluides, couplage rigide ===\n");
	ProbePresets();
	ProbeWater();
	ProbeBalloon();
	ProbeBlob();
	ProbeHeat();
	ProbeCoupling();
	ProbeStatic();
	ProbeBox2D();
	std::fprintf(stderr, "=== particules 2D : %d rouge(s) sur ce bloc ===\n", fail - before);
	return fail - before;
}
