/**
 * @file test_relief.cpp
 * @brief la voiture sur le relief (25/11/2026, monde ouvert, étape 2).
 * @details MONDE_OUVERT_PLAN_25-11.md. Appelé depuis le main() de test_physics.cpp, mêmes
 *          compteurs ; seul : NKPHYSICS_TESTS=relief. Les chiffres partent dans un fichier
 *          à soi (NK_RELIEF_RAPPORT, défaut logs/test_relief.txt) ET dans le journal commun.
 *
 *          LE DÉFAUT : le rayon du monde lisait un champ de hauteur comme sa boîte
 *          englobante (NkCollisionWorld.cpp, « concave non géré -> AABB »). Le rayon exact
 *          est NkRayHeightfield3D (NkColConcave.h) ; l'ancien chemin reste joignable par
 *          NkUseLegacyHeightfieldRay(true), pour la contre-épreuve DANS CE BINAIRE.
 *
 *          LES CRITÈRES SONT ÉCRITS ICI AVANT LA PREMIÈRE MESURE (25/11, recopiés de
 *          Tests/agents_14-10/ETAT_monde-ouvert-1.md). Un critère changé après mesure le dit
 *          en commentaire, avec la raison.
 *          (R1) Carte 4097² au pas de 1 m, relief en bruit de valeurs à 5 octaves (graine
 *               fixe). 10 000 rayons d'une graine fixe : 4 000 verticaux de roue (0,2 à 1,5 m
 *               au-dessus du sol, maxT 2 m), 4 000 obliques (1,7 à 30 m, vers le bas de 5 à
 *               60°, maxT 1 000 m), 2 000 rasants (1,7 m, de −10° à +5°, maxT 1 000 m).
 *               Référence INDÉPENDANTE, en double : la surface relue à sa façon (poids
 *               barycentriques des deux triangles de la cellule), le rayon avancé par pas de
 *               Lipschitz (jamais plus loin que la surface ne peut l'atteindre), puis une
 *               bissection. Accord touché / manqué sur les 10 000 ; erreur max du point ≤ 1 mm.
 *          (R2) Coût moyen ≤ 2 µs par rayon, par NkWorld::Raycast3D (le chemin que paie la
 *               roue), en Release ; en Debug le chiffre est donné, sans verdict.
 *          (R3) Un pas NkPhysicsWorld::Step(1/60) avec la voiture posée sur ce champ :
 *               ≤ 1 ms en Release ; en Debug, sans verdict.
 *          (V1) Pente de 10 %, frein serré : déplacement de la caisse ≤ 1 cm de t = 2 s à
 *               12 s ; tangage à ± 1° de atan(0,1) = 5,71° (elle est bien SUR la pente).
 *          (V2) Bosse lisse de 3 m (gaussienne, σ = 15 m), montée puis descendue à 8 m/s :
 *               pour chaque roue au sol, |bas de la roue − sol exact| ≤ 2 cm ; aucune roue à
 *               plus de 2 cm sous le sol ; roues en l'air ≤ 1 % des images-roues ; la voiture
 *               finit au-delà de la bosse (z ≥ +60 m). La file gauche roule EXACTEMENT sur
 *               une ligne de la grille (x local = 32,0) : l'arête entre deux cellules ne doit
 *               pas la laisser passer.
 *          Contre-épreuve, même binaire : avec l'ancien chemin, R1 et V2 sont ROUGES, et V1
 *          perd son tangage (la caisse repose à plat sur la boîte). 🔴 Ce dernier point était
 *          faux, mesuré le 25/11 : voir TestSlope (remplacé par « couchée sur le ventre »).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPhysics/NKPhysics.h"
#include "NKPhysics/NkVehicle.h"
#include "NKCollision/NkCollisionWorld.h"
#include "NKCollision/NkColConcave.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::physics;

namespace {
	int *gPass = nullptr;
	int *gFail = nullptr;
	NkLogger *gReport = nullptr;

	template <typename... A> void Say(const char *fmt, A &&...a) {
		if (gReport)
			gReport->Infof(fmt, static_cast<A &&>(a)...);
		logger.Infof(fmt, static_cast<A &&>(a)...);
	}

	void Check(bool ok, const char *msg) {
		if (ok) {
			++*gPass;
			Say("  [OK]   %s", msg);
		} else {
			++*gFail;
			Say("  [FAIL] %s", msg);
		}
	}

	inline float64 Ab(float64 x) {
		return x < 0.0 ? -x : x;
	}

	inline float32 Cl(float32 x, float32 a, float32 b) {
		return x < a ? a : (x > b ? b : x);
	}

	constexpr float32 kH = 1.f / 60.f;
	constexpr float64 kPi = 3.14159265358979323846;

	// ── Le champ, et sa surface relue en double (la référence) ────────────────
	struct NkField {
			NkVector<float32> h; // n × n, ligne j (z) puis colonne i (x)
			uint32 n = 0;
			float64 x0 = 0.0, z0 = 0.0, step = 1.0;

			collision::NkShape Shape() const {
				return collision::NkShape::Heightfield3D({(float32)x0, 0.f, (float32)z0}, (float32)step, (float32)step,
														 h.Data(), n, n);
			}
	};

	// Hauteur exacte de la surface triangulée : poids barycentriques du triangle
	// (P00, P10, P11) si fx >= fz, sinon (P00, P11, P01) — la même surface que le
	// contact (NkConvexVsHeightfield3D), écrite autrement que le code éprouvé.
	float64 HD(const NkField &c, float64 x, float64 z) {
		const float64 u = (x - c.x0) / c.step, w = (z - c.z0) / c.step;
		int32 i = (int32)math::NkFloor(u), j = (int32)math::NkFloor(w);
		const int32 m = (int32)c.n - 2;
		i = i < 0 ? 0 : (i > m ? m : i);
		j = j < 0 ? 0 : (j > m ? m : j);
		const float64 fx = u - (float64)i, fz = w - (float64)j;
		const uint32 k = (uint32)j * c.n + (uint32)i;
		const float64 a = c.h[k], b = c.h[k + 1u], cc = c.h[k + c.n], d = c.h[k + c.n + 1u];
		if (fx >= fz)
			return (1.0 - fx) * a + (fx - fz) * b + fz * d;
		return (1.0 - fz) * a + fx * d + (fz - fx) * cc;
	}

	// Pente maximale de la surface (norme du gradient, sur tous les triangles).
	float64 Lipschitz(const NkField &c) {
		float64 l2 = 0.0;
		for (uint32 j = 0; j + 1u < c.n; ++j)
			for (uint32 i = 0; i + 1u < c.n; ++i) {
				const uint32 k = j * c.n + i;
				const float64 a = c.h[k], b = c.h[k + 1u], cc = c.h[k + c.n], d = c.h[k + c.n + 1u];
				const float64 gA = (b - a) * (b - a) + (d - b) * (d - b);
				const float64 gB = (d - cc) * (d - cc) + (cc - a) * (cc - a);
				l2 = gA > l2 ? gA : l2;
				l2 = gB > l2 ? gB : l2;
			}
		return math::NkSqrt(l2) / c.step;
	}

	// Premier contact du rayon (o, v), t dans [0, maxT] : -1 si aucun.
	float64 RefRadius(const NkField &c, float64 L, const float64 o[3], const float64 v[3], float64 maxT) {
		float64 ta = 0.0, tb = maxT;
		const float64 hi = (float64)(c.n - 1u) * c.step;
		const float64 oo[2] = {o[0] - c.x0, o[2] - c.z0}, vv[2] = {v[0], v[2]};
		for (int32 a = 0; a < 2; ++a) {
			if (Ab(vv[a]) < 1e-12) {
				if (oo[a] < 0.0 || oo[a] > hi)
					return -1.0;
				continue;
			}
			float64 t1 = (0.0 - oo[a]) / vv[a], t2 = (hi - oo[a]) / vv[a];
			if (t1 > t2) {
				const float64 x = t1;
				t1 = t2;
				t2 = x;
			}
			ta = t1 > ta ? t1 : ta;
			tb = t2 < tb ? t2 : tb;
			if (ta > tb)
				return -1.0;
		}
		auto F = [&](float64 t) {
			// L'écart de hauteur entre le rayon et le relief à la distance t.
			return (o[1] + v[1] * t) - HD(c, o[0] + v[0] * t, o[2] + v[2] * t);
		};
		float64 K = Ab(v[1]) + L * math::NkSqrt(v[0] * v[0] + v[2] * v[2]);
		if (K < 1e-12)
			K = 1e-12;
		float64 t = ta, f = F(t);
		if (f == 0.0)
			return t;
		const bool above = f > 0.0;
		for (;;) {
			float64 dt = Ab(f) / K; // la surface ne peut pas être atteinte avant
			if (dt < 1e-5)
				dt = 1e-5; // 0,01 mm : cent fois plus fin que le critère
			float64 t2 = t + dt;
			if (t2 > tb)
				t2 = tb;
			const float64 f2 = F(t2);
			if (f2 == 0.0)
				return t2;
			if ((f2 > 0.0) != above) {
				float64 lo = t, hi2 = t2;
				for (int32 it = 0; it < 80; ++it) {
					const float64 mi = 0.5 * (lo + hi2);
					if ((F(mi) > 0.0) == above)
						lo = mi;
					else
						hi2 = mi;
				}
				return 0.5 * (lo + hi2);
			}
			if (t2 >= tb)
				return -1.0;
			t = t2;
			f = f2;
		}
	}

	// ── Le relief de la grande carte : bruit de valeurs, 5 octaves ────────────
	inline uint32 Hash(int32 x, int32 z, uint32 s) {
		uint32 h = (uint32)x * 374761393u + (uint32)z * 668265263u + s * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return h ^ (h >> 16);
	}

	inline float64 Value(int32 x, int32 z, uint32 s) {
		return (float64)(Hash(x, z, s) & 0xFFFFFFu) / 8388607.5 - 1.0;
	}

	float64 Noise(float64 x, float64 z, uint32 s) {
		const float64 fx = math::NkFloor(x), fz = math::NkFloor(z);
		const int32 ix = (int32)fx, iz = (int32)fz;
		float64 ux = x - fx, uz = z - fz;
		ux = ux * ux * (3.0 - 2.0 * ux);
		uz = uz * uz * (3.0 - 2.0 * uz);
		const float64 a = Value(ix, iz, s), b = Value(ix + 1, iz, s);
		const float64 c = Value(ix, iz + 1, s), d = Value(ix + 1, iz + 1, s);
		return (a + (b - a) * ux) * (1.0 - uz) + (c + (d - c) * ux) * uz;
	}

	void LargeMap(NkField &c) {
		c.n = 4097u;
		c.x0 = c.z0 = -2048.0;
		c.step = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		const float64 lon[5] = {512.0, 128.0, 32.0, 8.0, 2.0};
		const float64 amp[5] = {80.0, 20.0, 5.0, 1.2, 0.3};
		for (uint32 j = 0; j < c.n; ++j)
			for (uint32 i = 0; i < c.n; ++i) {
				float64 y = 0.0;
				for (uint32 k = 0; k < 5u; ++k)
					y += amp[k] * Noise((float64)i / lon[k], (float64)j / lon[k], k + 1u);
				c.h[(NkVector<float32>::SizeType)j * c.n + i] = (float32)y;
			}
	}

	// Générateur fixe (xorshift 64), sans la bibliothèque standard.
	struct NkPhysicsRandom {
			nkentseu::uint64 s = 0x9E3779B97F4A7C15ull;

			float64 U() {
				s ^= s << 13;
				s ^= s >> 7;
				s ^= s << 17;
				return (float64)(s >> 11) * (1.0 / 9007199254740992.0);
			}

			float64 U(float64 a, float64 b) {
				return a + (b - a) * U();
			}
	};

	struct NkRadii {
			NkVector<collision::NkRay3D> r;
			uint32 start[4] = {0u, 0u, 0u, 0u}; // V, O, H, fin
	};

	void Pull(const NkField &c, NkRadii &R) {
		NkPhysicsRandom g;
		const float64 lo = c.x0 + 100.0, hi = c.x0 + (float64)(c.n - 1u) * c.step - 100.0;
		auto un = [&](float64 hMin, float64 hMax, float64 pMin, float64 pMax, float32 maxT, bool vertical) {
			const float64 x = g.U(lo, hi), z = g.U(lo, hi);
			const float64 y = HD(c, x, z) + g.U(hMin, hMax);
			collision::NkRay3D ray;
			ray.origin = {(float32)x, (float32)y, (float32)z};
			if (vertical)
				ray.dir = {0.f, -1.f, 0.f};
			else {
				const float64 az = g.U(0.0, 2.0 * kPi), p = g.U(pMin, pMax) * kPi / 180.0; // p > 0 : vers le bas
				ray.dir = {(float32)(math::NkCos(p) * math::NkCos(az)), (float32)(-math::NkSin(p)),
						   (float32)(math::NkCos(p) * math::NkSin(az))};
			}
			ray.maxT = maxT;
			R.r.PushBack(ray);
		};
		R.start[0] = 0u;
		for (uint32 i = 0; i < 4000u; ++i)
			un(0.2, 1.5, 0.0, 0.0, 2.f, true);
		R.start[1] = (uint32)R.r.Size();
		for (uint32 i = 0; i < 4000u; ++i)
			un(1.7, 30.0, 5.0, 60.0, 1000.f, false);
		R.start[2] = (uint32)R.r.Size();
		for (uint32 i = 0; i < 2000u; ++i)
			un(1.7, 1.7, -5.0, 10.0, 1000.f, false); // de +5° (vers le haut) à −10°
		R.start[3] = (uint32)R.r.Size();
	}

	struct NkBalance1 {
			uint32 mismatches = 0, touches = 0;
			float64 errMax = 0.0, errT = 0.0;
			uint32 worst = 0;
	};

	NkBalance1 Compare(const collision::NkWorld &w, const NkField &c, float64 L, const NkRadii &R, uint32 a, uint32 b) {
		NkBalance1 bl;
		for (uint32 i = a; i < b; ++i) {
			const collision::NkRay3D &ray = R.r[i];
			const float64 o[3] = {ray.origin.x, ray.origin.y, ray.origin.z}, v[3] = {ray.dir.x, ray.dir.y, ray.dir.z};
			const float64 tr = RefRadius(c, L, o, v, ray.maxT);
			collision::NkRayHit3D h;
			const bool ok = w.Raycast3D(ray, h);
			if (ok != (tr >= 0.0)) {
				++bl.mismatches;
				continue;
			}
			if (!ok)
				continue;
			++bl.touches;
			const float64 px = o[0] + v[0] * tr - h.point.x, py = o[1] + v[1] * tr - h.point.y,
						  pz = o[2] + v[2] * tr - h.point.z;
			const float64 e = math::NkSqrt(px * px + py * py + pz * pz);
			if (e > bl.errMax) {
				bl.errMax = e;
				bl.worst = i;
			}
			const float64 et = Ab((float64)h.t - tr);
			bl.errT = et > bl.errT ? et : bl.errT;
		}
		return bl;
	}

	// Coût moyen d'un rayon (µs), le meilleur de cinq passages (le bruit de la machine
	// ne peut qu'ajouter du temps).
	float64 Cost(const collision::NkWorld &w, const NkRadii &R, uint32 a, uint32 b, uint32 &guard) {
		float64 best = 1e30;
		for (int32 p = 0; p < 5; ++p) {
			NkChrono ch;
			uint32 n = 0;
			for (uint32 i = a; i < b; ++i) {
				collision::NkRayHit3D h;
				if (w.Raycast3D(R.r[i], h))
					++n;
			}
			const float64 us = ch.Elapsed().microseconds / (float64)(b - a);
			best = us < best ? us : best;
			guard += n;
		}
		return best;
	}

	// ── La voiture du banc NkSystemsRevivalTest (1 200 kg), comme test_route ──
	// Roues : 0 avant x<0 · 1 avant x>0 · 2 arrière x<0 · 3 arrière x>0.
	NkVehicle *Car(NkPhysicsWorld &world, const NkVec3f &pos) {
		NkVehicle *car = new NkVehicle(world);
		car->SetChassisBox(pos, {0.9f, 0.5f, 2.2f}, 1200.f);
		car->AddWheel({-0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({-0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		car->AddWheel({0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		return car;
	}

	void SetField(NkPhysicsWorld &world, const NkField &c) {
		world.SetGravity({0.f, -9.81f, 0.f});
		NkBodyDef ground;
		ground.type = NkBodyType::NK_BodyType_Static;
		ground.position = {0.f, 0.f, 0.f};
		world.CreateBody(ground, c.Shape());
	}

	// ── (R1, R2, R3) la grande carte ──────────────────────────────────────────
	void TestLargeMap() {
		Say("-- (R1-R3) carte 4097 x 4097 au pas de 1 m --");
		static NkField c; // 67 Mo : hors de la pile
		LargeMap(c);
		const float64 L = Lipschitz(c);
		static NkRadii R;
		Pull(c, R);
		collision::NkWorld w;
		w.AddBody(c.Shape());
		const char *names[3] = {"verticaux", "obliques", "rasants"};

		// R1 : l'exactitude
		NkBalance1 all;
		for (uint32 f = 0; f < 3u; ++f) {
			const NkBalance1 b = Compare(w, c, L, R, R.start[f], R.start[f + 1u]);
			Say("  R1 %s : %u rayons, %u touchés, %u désaccords, erreur max du point %.4f mm, de t %.4f mm", names[f],
				R.start[f + 1u] - R.start[f], b.touches, b.mismatches, b.errMax * 1e3, b.errT * 1e3);
			all.mismatches += b.mismatches;
			all.touches += b.touches;
			all.errMax = b.errMax > all.errMax ? b.errMax : all.errMax;
		}
		Say("  R1 pente max de la surface (Lipschitz) %.3f", L);
		Check(all.mismatches == 0u, "R1 accord touché / manqué sur les 10 000 rayons");
		Check(all.errMax <= 1e-3, "R1 erreur max du point <= 1 mm");

		// R2 : le coût
		uint32 guard = 0;
		float64 total = 0.0;
		for (uint32 f = 0; f < 3u; ++f) {
			const float64 us = Cost(w, R, R.start[f], R.start[f + 1u], guard);
			total += us * (float64)(R.start[f + 1u] - R.start[f]);
			Say("  R2 %s : %.3f µs par rayon", names[f], us);
		}
		const float64 mean = total / (float64)R.start[3];
		Say("  R2 moyenne des 10 000 : %.3f µs par rayon (garde %u)", mean, guard);
#if defined(NDEBUG)
		Check(mean <= 2.0, "R2 coût moyen <= 2 µs par rayon (Release)");
#else
		Say("  R2 Debug : pas de verdict (critère en Release)");
#endif

		// R1 contre-épreuve : l'ancien chemin, même binaire
		// 50 rayons verticaux seulement : l'ancien chemin parcourt les 16,8 M hauteurs à
		// CHAQUE rayon (NkComputeAABB3D), 4 000 rayons dureraient des heures en Debug.
		collision::NkUseLegacyHeightfieldRay(true);
		const NkBalance1 old = Compare(w, c, L, R, R.start[0], R.start[0] + 50u);
		collision::NkRayHit3D h0;
		collision::NkRay3D high = R.r[0];
		high.origin.y = 1000.f; // un rayon venu d'au-dessus de la boîte
		high.maxT = 2000.f;
		const bool ok0 = w.Raycast3D(high, h0);
		collision::NkUseLegacyHeightfieldRay(false);
		const collision::NkAABB3D box = collision::NkComputeAABB3D(c.Shape());
		Say("  contre-épreuve (ancien chemin) : verticaux %u désaccords, erreur max %.1f mm ; d'en haut, touché à "
			"y = %.3f (sommet de la boîte %.3f)",
			old.mismatches, old.errMax * 1e3, ok0 ? (float64)h0.point.y : -1.0, (float64)box.max.y);
		Check(old.mismatches != 0u || old.errMax > 1e-3, "R1 contre-épreuve : l'ancien chemin est ROUGE");
		Check(ok0 && Ab((float64)h0.point.y - (float64)box.max.y) < 1e-3,
			  "R1 contre-épreuve : l'ancien chemin rend la hauteur max");

		// R3 : un pas de monde, la voiture posée au centre de la carte
		{
			NkPhysicsWorld world;
			SetField(world, c);
			const float32 y0 = (float32)HD(c, 0.0, 0.0);
			NkVehicle *car = Car(world, {0.f, y0 + 1.15f, 0.f});
			car->SetInput(0.f, 0.f, 1.f);
			for (int32 f = 0; f < 30; ++f)
				world.Step(kH);
			NkChrono ch;
			for (int32 f = 0; f < 60; ++f)
				world.Step(kH);
			const float64 ms = ch.Elapsed().milliseconds / 60.0;
			uint32 ground = 0;
			for (uint32 i = 0; i < 4u; ++i)
				ground += car->Wheel(i).grounded ? 1u : 0u;
			Say("  R3 un pas de monde (1/60 s) avec la voiture : %.3f ms ; roues au sol %u/4", ms, ground);
#if defined(NDEBUG)
			Check(ms <= 1.0, "R3 un pas de monde <= 1 ms (Release)");
#else
			Say("  R3 Debug : pas de verdict (critère en Release)");
#endif
			delete car;
		}
	}

	// ── (V1) la pente de 10 % ─────────────────────────────────────────────────
	struct NkSlope {
			float64 disp = 0.0, pitch = 0.0, guard = 0.0, disp2 = 0.0;
			uint32 ground = 0;
	};

	// `boite` : la même pente faite d'une BOÎTE ORIENTÉE (le sol que la voiture
	// connaissait déjà) — le témoin qui sépare « le rayon du champ » de « la voiture ».
	// `ancienne` (25/11) : la retenue d'avant le 25/11, qui n'anticipe que
	// la gravité (`staticFrictionForces = false`). `travers` : la pente monte vers +x, la
	// voiture la prend EN TRAVERS (champ seulement).
	NkSlope RollSlope(bool brake, bool box = false, int32 subStep = 1, bool old = false, bool across = false) {
		NkSlope p;
		static NkField c;
		c.n = 129u;
		c.x0 = c.z0 = -64.0;
		c.step = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		for (uint32 j = 0; j < c.n; ++j)
			for (uint32 i = 0; i < c.n; ++i)
				c.h[(NkVector<float32>::SizeType)j * c.n + i] =
					(float32)(0.1 * (across ? (c.x0 + (float64)i) : (c.z0 + (float64)j)));
		NkPhysicsConfig cfg;
		cfg.subSteps = subStep;
		NkPhysicsWorld world(cfg);
		if (box) {
			world.SetGravity({0.f, -9.81f, 0.f});
			const float64 th = math::NkAtan2(0.1, 1.0); // rotation de −θ autour de x : le dessus monte vers +z
			const NkVec3f n{0.f, (float32)math::NkCos(th), (float32)(-math::NkSin(th))};
			collision::NkShape s = collision::NkShape::Box3D(n * -0.5f, {40.f, 0.5f, 60.f});
			s.orientation = NkQuatf((float32)math::NkSin(-0.5 * th), 0.f, 0.f, (float32)math::NkCos(-0.5 * th));
			NkBodyDef ground;
			ground.type = NkBodyType::NK_BodyType_Static;
			ground.position = n * -0.5f;
			world.CreateBody(ground, s);
		} else
			SetField(world, c);
		NkVehicle *car = Car(world, {0.f, 1.15f, 0.f});
		if (old)
			car->Tuning().staticFrictionForces = false;
		car->SetInput(0.f, 0.f, brake ? 1.f : 0.f);
		NkVec3f p2{}, p7{};
		for (int32 f = 1; f <= 720; ++f) {
			world.Step(kH);
			if (f == 120)
				p2 = world.GetBody(car->Chassis())->position;
			if (f == 420)
				p7 = world.GetBody(car->Chassis())->position;
			if (across && !old && f >= 120 && f <= 480 &&
				(f % 30) == 0) { // DIAGNOSTIC (25/11) : le profil du tassement
				const NkRigidBody *bb = world.GetBody(car->Chassis());
				Say("    (en travers) t %.1f s : x %.4f y %.4f mm ; roulis %.4f° ; roues tenues au sol %u%u%u%u",
					(float64)f * (float64)kH, (float64)(bb->position.x - p2.x) * 1e3,
					(float64)(bb->position.y - p2.y) * 1e3,
					math::NkAsin((float64)bb->orientation.Right().y) * 180.0 / kPi, car->Wheel(0).grounded ? 1u : 0u,
					car->Wheel(1).grounded ? 1u : 0u, car->Wheel(2).grounded ? 1u : 0u,
					car->Wheel(3).grounded ? 1u : 0u);
			}
		}
		const NkRigidBody *b = world.GetBody(car->Chassis());
		const NkVec3f d = b->position - p2;
		{ // DIAGNOSTIC (25/11) : la seconde moitié seule (7 s à 12 s) sépare un tassement qui s'éteint d'un fluage
			const NkVec3f d7 = b->position - p7;
			p.disp2 = math::NkSqrt((float64)(d7.x * d7.x + d7.y * d7.y + d7.z * d7.z));
		}
		Say("    (pente%s, frein %s) déplacement x %.2f y %.2f z %.2f mm ; v %.4f m/s", box ? " en boîte" : "",
			brake ? "serré" : "libre", (float64)d.x * 1e3, (float64)d.y * 1e3, (float64)d.z * 1e3,
			(float64)car->ForwardSpeed());
		p.disp = math::NkSqrt((float64)(d.x * d.x + d.y * d.y + d.z * d.z));
		p.pitch = math::NkAsin((float64)b->orientation.Forward().y) * 180.0 / kPi;
		for (uint32 i = 0; i < 4u; ++i)
			p.ground += car->Wheel(i).grounded ? 1u : 0u;
		p.guard =
			(float64)b->position.y - 0.1 * (float64)(across ? b->position.x : b->position.z); // centre au-dessus du sol
		delete car;
		return p;
	}

	void TestSlope() {
		Say("-- (V1) pente de 10 %%, frein serré --");
		const float64 target = math::NkAtan2(0.1, 1.0) * 180.0 / kPi;
		const NkSlope p = RollSlope(true);
		Say("  V1 déplacement de t = 2 s à 12 s : %.3f mm ; tangage %.3f° (attendu %.3f°) ; roues au sol %u/4 ; "
			"centre %.3f m au-dessus du sol",
			p.disp * 1e3, p.pitch, target, p.ground, p.guard);
		Check(p.disp <= 0.01, "V1 garée sur 10 % : déplacement <= 1 cm en 10 s");
		// ── V1b (25/11, critère du coordinateur annoncé AVANT la mesure) ──
		// La retenue anticipe aussi les forces et couples du pas (`staticFrictionForces`,
		// NkVehicle.h). Critère : <= 1 mm en 10 s, sur le champ ET sur la boîte (le défaut
		// était celui de la voiture, pas du sol). Contre-épreuve, même binaire : l'ancienne
		// retenue glisse toujours de ~112 mm (>= 100 mm).
		Check(p.disp <= 0.001, "V1b garée sur 10 % : déplacement <= 1 mm en 10 s (champ)");
		{
			const NkSlope bt1 = RollSlope(true, true);
			Say("  V1b la même pente en boîte : déplacement %.4f mm", bt1.disp * 1e3);
			Check(bt1.disp <= 0.001, "V1b garée sur 10 % : déplacement <= 1 mm en 10 s (boîte)");
			const NkSlope pa = RollSlope(true, false, 1, true);
			Say("  V1b contre-épreuve, l'ancienne retenue (gravité seule) : déplacement %.3f mm", pa.disp * 1e3);
			Check(pa.disp >= 0.1, "V1b contre-épreuve : l'ancienne retenue glisse toujours (>= 100 mm)");
			const NkSlope pt = RollSlope(true, false, 1, false, true);
			const NkSlope pta = RollSlope(true, false, 1, true, true);
			Say("  V1b information, garée EN TRAVERS de la pente : déplacement %.3f mm (ancienne retenue : %.3f mm)",
				pt.disp * 1e3, pta.disp * 1e3);
			Say("  V1b diagnostic, seconde moitié (7 à 12 s) : dans la pente %.4f mm, en boîte %.4f mm, en travers "
				"%.4f mm",
				p.disp2 * 1e3, bt1.disp2 * 1e3, pt.disp2 * 1e3);
			// V1c, ANNONCÉ APRÈS la première mesure de V1b (qui a révélé 672 mm en travers)
			// et AVANT celle des passes de retenue (NkVehicle.cpp, bloc d.) : en travers,
			// <= 1 mm en 10 s ; contre-épreuve, l'ancienne retenue glisse (>= 100 mm).
			Check(pt.disp <= 0.001, "V1c garée EN TRAVERS de 10 % : déplacement <= 1 mm en 10 s");
			Check(pta.disp >= 0.1, "V1c contre-épreuve : en travers, l'ancienne retenue glisse (>= 100 mm)");
			const NkSlope p4b = RollSlope(true, false, 4);
			Say("  V1b information, 4 sous-pas : déplacement %.4f mm", p4b.disp * 1e3);
		}
		Check(Ab(p.pitch - target) <= 1.0, "V1 la caisse est SUR la pente (tangage à ± 1°)");
		// 🔴 AJOUTÉ APRÈS LA PREMIÈRE MESURE (25/11), ET POURQUOI : la contre-épreuve
		// « l'ancien chemin perd la pente » était FAUSSE. Mesuré : avec l'ancien rayon, la
		// caisse penche quand même (5,79°), parce que le CONTACT caisse-champ était déjà
		// exact (NkConvexVsHeightfield3D) : les roues ne portent plus rien (rayon à t = 0,
		// normale nulle) et la voiture se couche sur le VENTRE. Le témoin qui voit la
		// différence est donc la hauteur de caisse : sur ses roues, son centre est à
		// ~1,08 m du sol ; sur le ventre, à 0,5 m. Critère : centre >= 0,9 m.
		Check(p.guard >= 0.9, "V1 la voiture repose sur ses ROUES (centre >= 0,9 m au-dessus du sol)");
		const NkSlope free = RollSlope(false);
		Say("  V1 information, frein desserré : déplacement %.3f m en 10 s", free.disp);
		const NkSlope bt = RollSlope(true, true);
		Say("  V1 témoin, la même pente en BOÎTE orientée, frein serré : déplacement %.3f mm, tangage %.3f°",
			bt.disp * 1e3, bt.pitch);
		// DIAGNOSTIC (ajouté après la première mesure) : si le fluage vient du solveur
		// séquentiel des roues, il est en O(h) : quatre sous-pas doivent le diviser par ~4.
		const NkSlope p4 = RollSlope(true, false, 4);
		Say("  V1 diagnostic, 4 sous-pas par pas : déplacement %.3f mm (1 sous-pas : %.3f mm)", p4.disp * 1e3,
			p.disp * 1e3);
		collision::NkUseLegacyHeightfieldRay(true);
		const NkSlope old = RollSlope(true);
		collision::NkUseLegacyHeightfieldRay(false);
		Say("  contre-épreuve (ancien chemin) : tangage %.3f°, déplacement %.3f mm, roues au sol %u/4, centre %.3f m",
			old.pitch, old.disp * 1e3, old.ground, old.guard);
		Say("  (l'ancienne contre-épreuve « perd la pente », fausse, voir plus haut : %s)",
			Ab(old.pitch - target) > 1.0 ? "rouge" : "verte");
		Check(old.guard < 0.9, "V1 contre-épreuve : avec l'ancien chemin, la voiture est couchée sur le ventre");
	}

	// ── (V2) la colline ───────────────────────────────────────────────────────
	struct NkHill {
			float64 gapMax = 0.0, minBelow = 0.0, zEnd = 0.0, guard = 1e30;
			uint32 inAir = 0, wheelImages = 0, contacts = 0;
	};

	NkHill RollHill() {
		NkHill r;
		static NkField c;
		c.n = 241u; // carré : 241 × 241, x de −32,8 à 207,2 (seule la bande x ∈ [−5, 5] sert)
		c.x0 = -32.8;
		c.z0 = -120.0;
		c.step = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		for (uint32 j = 0; j < c.n; ++j) {
			const float64 z = c.z0 + (float64)j;
			const float32 y = (float32)(3.0 * math::NkExp(-(z * z) / (2.0 * 15.0 * 15.0)));
			for (uint32 i = 0; i < c.n; ++i)
				c.h[(NkVector<float32>::SizeType)j * c.n + i] = y;
		}
		NkPhysicsWorld world;
		SetField(world, c);
		NkVehicle *car = Car(world, {0.f, (float32)HD(c, 0.0, -80.0) + 1.15f, -80.f});
		const float32 R = car->Tuning().wheelRadius;
		for (int32 f = 0; f < 60 * 40; ++f) {
			const NkRigidBody *b = world.GetBody(car->Chassis());
			// régulateur de vitesse et maintien sur x = 0 (point visé 4 m devant), comme test_route
			const NkVec3f aimPoint = b->position + b->orientation.Forward() * 4.f;
			const float32 steer = Cl(-0.5f * aimPoint.x * b->orientation.Right().x, -1.f, 1.f);
			const float32 v = car->ForwardSpeed();
			car->SetInput(steer, Cl(0.8f * (8.f - v), 0.f, 1.f), Cl(0.5f * (v - 8.f - 0.3f), 0.f, 1.f));
			world.Step(kH);
			r.contacts += (uint32)world.ContactEnter().Size(); // la caisse touche-t-elle le sol ?
			if (f < 60)
				continue; // la mise en appui
			const NkVec3f up = b->orientation.Up();
			for (uint32 i = 0; i < 4u; ++i) {
				const NkWheel &w = car->Wheel(i);
				const NkVec3f low = w.worldPos - up * R; // le bas de la roue
				const float64 e = (float64)low.y - HD(c, low.x, low.z);
				++r.wheelImages;
				if (w.grounded) {
					r.gapMax = Ab(e) > r.gapMax ? Ab(e) : r.gapMax;
				} else
					++r.inAir;
				r.minBelow = e < r.minBelow ? e : r.minBelow;
			}
			// information : la garde au sol de la caisse (son centre moins la hauteur sous lui)
			const float64 g = (float64)b->position.y - HD(c, b->position.x, b->position.z);
			r.guard = g < r.guard ? g : r.guard;
			if (f % 240 == 0) // trace : toutes les 4 s
				Say("    t %.0f s : z %.2f m, v %.2f m/s, contacts entrés %u, roues au sol %u%u%u%u", (float64)f / 60.0,
					(float64)b->position.z, (float64)v, r.contacts, car->Wheel(0).grounded ? 1u : 0u,
					car->Wheel(1).grounded ? 1u : 0u, car->Wheel(2).grounded ? 1u : 0u,
					car->Wheel(3).grounded ? 1u : 0u);
			if (b->position.z > 80.f)
				break;
		}
		r.zEnd = world.GetBody(car->Chassis())->position.z;
		{ // DIAGNOSTIC (ajouté après la première mesure, 25/11) : la caisse touche-t-elle VRAIMENT ?
			const NkRigidBody *b = world.GetBody(car->Chassis());
			float64 corner = 1e30;
			for (int32 k = 0; k < 8; ++k) {
				const NkVec3f loc{(k & 1) ? 0.9f : -0.9f, (k & 2) ? 0.5f : -0.5f, (k & 4) ? 2.2f : -2.2f};
				const NkVec3f p = b->position + b->orientation * loc;
				const float64 e = (float64)p.y - HD(c, p.x, p.z);
				corner = e < corner ? e : corner;
			}
			collision::NkShape box = collision::NkShape::Box3D(b->position, {0.9f, 0.5f, 2.2f});
			box.orientation = b->orientation;
			collision::NkManifold3D m;
			const bool t = collision::NkConvexVsHeightfield3D(c.Shape(), box, m);
			Say("    fin : coin le plus bas de la caisse %.3f m au-dessus du sol ; contact direct %s (profondeur %.3f, "
				"normale %.3f %.3f %.3f)",
				corner, t ? "OUI" : "non", t ? (float64)m.points[0].depth : 0.0, (float64)m.normal.x,
				(float64)m.normal.y, (float64)m.normal.z);
		}
		delete car;
		return r;
	}

	void TestHill() {
		Say("-- (V2) bosse de 3 m montée puis descendue à 8 m/s --");
		const NkHill r = RollHill();
		const float64 air = r.wheelImages ? (float64)r.inAir / (float64)r.wheelImages : 1.0;
		Say("  V2 écart max roue au sol %.3f mm ; plus bas sous le sol %.3f mm ; en l'air %.2f %% (%u/%u) ; z final "
			"%.1f m ; centre de la caisse au plus bas %.3f m au-dessus du sol",
			r.gapMax * 1e3, r.minBelow * 1e3, air * 100.0, r.inAir, r.wheelImages, r.zEnd, r.guard);
		const bool ok1 = r.gapMax <= 0.02, ok2 = r.minBelow >= -0.02, ok3 = air <= 0.01, ok4 = r.zEnd >= 60.0;
		Check(ok1, "V2 roue au sol : |bas de la roue - sol exact| <= 2 cm");
		Check(ok2, "V2 aucune roue à plus de 2 cm sous le sol");
		Check(ok3, "V2 roues en l'air <= 1 % des images-roues");
		Check(ok4, "V2 la voiture a passé la bosse (z >= +60 m)");
		collision::NkUseLegacyHeightfieldRay(true);
		const NkHill a = RollHill();
		collision::NkUseLegacyHeightfieldRay(false);
		const float64 airA = a.wheelImages ? (float64)a.inAir / (float64)a.wheelImages : 1.0;
		Say("  contre-épreuve (ancien chemin) : écart max %.1f mm ; plus bas %.1f mm ; en l'air %.2f %% ; z final %.1f "
			"m",
			a.gapMax * 1e3, a.minBelow * 1e3, airA * 100.0, a.zEnd);
		const bool passA = a.gapMax <= 0.02 && a.minBelow >= -0.02 && airA <= 0.01 && a.zEnd >= 60.0;
		Check(!passA, "V2 contre-épreuve : l'ancien chemin est ROUGE (la voiture flotte)");
	}
} // namespace

// Filtre du main : « relief » seul (comparé ici, sans la bibliothèque standard).
bool ReliefFilter(const char *filter) {
	const char *m = "relief";
	if (!filter)
		return false;
	int i = 0;
	for (; m[i] && filter[i]; ++i)
		if (m[i] != filter[i])
			return false;
	return m[i] == 0 && filter[i] == 0;
}

int RunReliefTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const char *reportPath = env::GetEnvVar("NK_RELIEF_RAPPORT");
	NkLogger report("relief_rapport");
	memory::NkSharedPtr<NkISink> wells(
		new NkFileSink(NkString((reportPath && reportPath[0]) ? reportPath : "logs/test_relief.txt"), true));
	wells->SetPattern("%v");
	report.AddSink(wells);
	report.SetPattern("%v");
	gReport = &report;
	const int f0 = fail;
	TestSlope();
	TestHill();
	TestLargeMap();
	Say("=== RELIEF : %d echecs ===", fail - f0);
	report.Flush();
	gReport = nullptr;
	return fail - f0;
}
