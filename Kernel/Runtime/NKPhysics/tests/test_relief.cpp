// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_relief.cpp — la voiture sur le relief (25/11/2026, monde ouvert, étape 2).
// MONDE_OUVERT_PLAN_25-11.md. Appelé depuis le main() de test_physics.cpp, mêmes
// compteurs ; seul : NKPHYSICS_TESTS=relief. Les chiffres partent dans un fichier
// à soi (NK_RELIEF_RAPPORT, défaut logs/test_relief.txt) ET dans le journal commun.
//
// LE DÉFAUT : le rayon du monde lisait un champ de hauteur comme sa boîte
// englobante (NkCollisionWorld.cpp, « concave non géré -> AABB »). Le rayon exact
// est NkRayHeightfield3D (NkColConcave.h) ; l'ancien chemin reste joignable par
// NkUseLegacyHeightfieldRay(true), pour la contre-épreuve DANS CE BINAIRE.
//
// LES CRITÈRES SONT ÉCRITS ICI AVANT LA PREMIÈRE MESURE (25/11, recopiés de
// Tests/agents_14-10/ETAT_monde-ouvert-1.md). Un critère changé après mesure le dit
// en commentaire, avec la raison.
// (R1) Carte 4097² au pas de 1 m, relief en bruit de valeurs à 5 octaves (graine
//      fixe). 10 000 rayons d'une graine fixe : 4 000 verticaux de roue (0,2 à 1,5 m
//      au-dessus du sol, maxT 2 m), 4 000 obliques (1,7 à 30 m, vers le bas de 5 à
//      60°, maxT 1 000 m), 2 000 rasants (1,7 m, de −10° à +5°, maxT 1 000 m).
//      Référence INDÉPENDANTE, en double : la surface relue à sa façon (poids
//      barycentriques des deux triangles de la cellule), le rayon avancé par pas de
//      Lipschitz (jamais plus loin que la surface ne peut l'atteindre), puis une
//      bissection. Accord touché / manqué sur les 10 000 ; erreur max du point ≤ 1 mm.
// (R2) Coût moyen ≤ 2 µs par rayon, par NkWorld::Raycast3D (le chemin que paie la
//      roue), en Release ; en Debug le chiffre est donné, sans verdict.
// (R3) Un pas NkPhysicsWorld::Step(1/60) avec la voiture posée sur ce champ :
//      ≤ 1 ms en Release ; en Debug, sans verdict.
// (V1) Pente de 10 %, frein serré : déplacement de la caisse ≤ 1 cm de t = 2 s à
//      12 s ; tangage à ± 1° de atan(0,1) = 5,71° (elle est bien SUR la pente).
// (V2) Bosse lisse de 3 m (gaussienne, σ = 15 m), montée puis descendue à 8 m/s :
//      pour chaque roue au sol, |bas de la roue − sol exact| ≤ 2 cm ; aucune roue à
//      plus de 2 cm sous le sol ; roues en l'air ≤ 1 % des images-roues ; la voiture
//      finit au-delà de la bosse (z ≥ +60 m). La file gauche roule EXACTEMENT sur
//      une ligne de la grille (x local = 32,0) : l'arête entre deux cellules ne doit
//      pas la laisser passer.
// Contre-épreuve, même binaire : avec l'ancien chemin, R1 et V2 sont ROUGES, et V1
// perd son tangage (la caisse repose à plat sur la boîte). 🔴 Ce dernier point était
// faux, mesuré le 25/11 : voir TestPente (remplacé par « couchée sur le ventre »).
// =============================================================================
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
	NkLogger *gRap = nullptr;

	template <typename... A> void Dire(const char *fmt, A &&...a) {
		if (gRap)
			gRap->Infof(fmt, static_cast<A &&>(a)...);
		logger.Infof(fmt, static_cast<A &&>(a)...);
	}
	void Verifier(bool ok, const char *msg) {
		if (ok) {
			++*gPass;
			Dire("  [OK]   %s", msg);
		} else {
			++*gFail;
			Dire("  [FAIL] %s", msg);
		}
	}
	inline float64 Ab(float64 x) { return x < 0.0 ? -x : x; }
	inline float32 Cl(float32 x, float32 a, float32 b) { return x < a ? a : (x > b ? b : x); }
	constexpr float32 kH = 1.f / 60.f;
	constexpr float64 kPi = 3.14159265358979323846;

	// ── Le champ, et sa surface relue en double (la référence) ────────────────
	struct Champ {
			NkVector<float32> h; // n × n, ligne j (z) puis colonne i (x)
			uint32 n = 0;
			float64 x0 = 0.0, z0 = 0.0, pas = 1.0;
			collision::NkShape Forme() const {
				return collision::NkShape::Heightfield3D({(float32)x0, 0.f, (float32)z0}, (float32)pas, (float32)pas,
														 h.Data(), n, n);
			}
	};
	// Hauteur exacte de la surface triangulée : poids barycentriques du triangle
	// (P00, P10, P11) si fx >= fz, sinon (P00, P11, P01) — la même surface que le
	// contact (NkConvexVsHeightfield3D), écrite autrement que le code éprouvé.
	float64 HD(const Champ &c, float64 x, float64 z) {
		const float64 u = (x - c.x0) / c.pas, w = (z - c.z0) / c.pas;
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
	float64 Lipschitz(const Champ &c) {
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
		return math::NkSqrt(l2) / c.pas;
	}
	// Premier contact du rayon (o, v), t dans [0, maxT] : -1 si aucun.
	float64 RayonRef(const Champ &c, float64 L, const float64 o[3], const float64 v[3], float64 maxT) {
		float64 ta = 0.0, tb = maxT;
		const float64 hi = (float64)(c.n - 1u) * c.pas;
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
		auto F = [&](float64 t) { return (o[1] + v[1] * t) - HD(c, o[0] + v[0] * t, o[2] + v[2] * t); };
		float64 K = Ab(v[1]) + L * math::NkSqrt(v[0] * v[0] + v[2] * v[2]);
		if (K < 1e-12)
			K = 1e-12;
		float64 t = ta, f = F(t);
		if (f == 0.0)
			return t;
		const bool dessus = f > 0.0;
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
			if ((f2 > 0.0) != dessus) {
				float64 lo = t, hi2 = t2;
				for (int32 it = 0; it < 80; ++it) {
					const float64 mi = 0.5 * (lo + hi2);
					if ((F(mi) > 0.0) == dessus)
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
	inline uint32 Hache(int32 x, int32 z, uint32 s) {
		uint32 h = (uint32)x * 374761393u + (uint32)z * 668265263u + s * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return h ^ (h >> 16);
	}
	inline float64 Valeur(int32 x, int32 z, uint32 s) {
		return (float64)(Hache(x, z, s) & 0xFFFFFFu) / 8388607.5 - 1.0;
	}
	float64 Bruit(float64 x, float64 z, uint32 s) {
		const float64 fx = math::NkFloor(x), fz = math::NkFloor(z);
		const int32 ix = (int32)fx, iz = (int32)fz;
		float64 ux = x - fx, uz = z - fz;
		ux = ux * ux * (3.0 - 2.0 * ux);
		uz = uz * uz * (3.0 - 2.0 * uz);
		const float64 a = Valeur(ix, iz, s), b = Valeur(ix + 1, iz, s);
		const float64 c = Valeur(ix, iz + 1, s), d = Valeur(ix + 1, iz + 1, s);
		return (a + (b - a) * ux) * (1.0 - uz) + (c + (d - c) * ux) * uz;
	}
	void GrandeCarte(Champ &c) {
		c.n = 4097u;
		c.x0 = c.z0 = -2048.0;
		c.pas = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		const float64 lon[5] = {512.0, 128.0, 32.0, 8.0, 2.0};
		const float64 amp[5] = {80.0, 20.0, 5.0, 1.2, 0.3};
		for (uint32 j = 0; j < c.n; ++j)
			for (uint32 i = 0; i < c.n; ++i) {
				float64 y = 0.0;
				for (uint32 k = 0; k < 5u; ++k)
					y += amp[k] * Bruit((float64)i / lon[k], (float64)j / lon[k], k + 1u);
				c.h[(NkVector<float32>::SizeType)j * c.n + i] = (float32)y;
			}
	}

	// Générateur fixe (xorshift 64), sans la bibliothèque standard.
	struct Alea {
			nkentseu::uint64 s = 0x9E3779B97F4A7C15ull;
			float64 U() {
				s ^= s << 13;
				s ^= s >> 7;
				s ^= s << 17;
				return (float64)(s >> 11) * (1.0 / 9007199254740992.0);
			}
			float64 U(float64 a, float64 b) { return a + (b - a) * U(); }
	};

	struct Rayons {
			NkVector<collision::NkRay3D> r;
			uint32 debut[4] = {0u, 0u, 0u, 0u}; // V, O, H, fin
	};
	void Tirer(const Champ &c, Rayons &R) {
		Alea g;
		const float64 lo = c.x0 + 100.0, hi = c.x0 + (float64)(c.n - 1u) * c.pas - 100.0;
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
		R.debut[0] = 0u;
		for (uint32 i = 0; i < 4000u; ++i)
			un(0.2, 1.5, 0.0, 0.0, 2.f, true);
		R.debut[1] = (uint32)R.r.Size();
		for (uint32 i = 0; i < 4000u; ++i)
			un(1.7, 30.0, 5.0, 60.0, 1000.f, false);
		R.debut[2] = (uint32)R.r.Size();
		for (uint32 i = 0; i < 2000u; ++i)
			un(1.7, 1.7, -5.0, 10.0, 1000.f, false); // de +5° (vers le haut) à −10°
		R.debut[3] = (uint32)R.r.Size();
	}

	struct Bilan1 {
			uint32 desaccords = 0, touches = 0;
			float64 errMax = 0.0, errT = 0.0;
			uint32 pire = 0;
	};
	Bilan1 Comparer(const collision::NkWorld &w, const Champ &c, float64 L, const Rayons &R, uint32 a, uint32 b) {
		Bilan1 bl;
		for (uint32 i = a; i < b; ++i) {
			const collision::NkRay3D &ray = R.r[i];
			const float64 o[3] = {ray.origin.x, ray.origin.y, ray.origin.z}, v[3] = {ray.dir.x, ray.dir.y, ray.dir.z};
			const float64 tr = RayonRef(c, L, o, v, ray.maxT);
			collision::NkRayHit3D h;
			const bool ok = w.Raycast3D(ray, h);
			if (ok != (tr >= 0.0)) {
				++bl.desaccords;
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
				bl.pire = i;
			}
			const float64 et = Ab((float64)h.t - tr);
			bl.errT = et > bl.errT ? et : bl.errT;
		}
		return bl;
	}
	// Coût moyen d'un rayon (µs), le meilleur de cinq passages (le bruit de la machine
	// ne peut qu'ajouter du temps).
	float64 Cout(const collision::NkWorld &w, const Rayons &R, uint32 a, uint32 b, uint32 &garde) {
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
			garde += n;
		}
		return best;
	}

	// ── La voiture du banc NkSystemsRevivalTest (1 200 kg), comme test_route ──
	// Roues : 0 avant x<0 · 1 avant x>0 · 2 arrière x<0 · 3 arrière x>0.
	NkVehicle *Voiture(NkPhysicsWorld &world, const NkVec3f &pos) {
		NkVehicle *car = new NkVehicle(world);
		car->SetChassisBox(pos, {0.9f, 0.5f, 2.2f}, 1200.f);
		car->AddWheel({-0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({-0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		car->AddWheel({0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		return car;
	}
	void PoserChamp(NkPhysicsWorld &world, const Champ &c) {
		world.SetGravity({0.f, -9.81f, 0.f});
		NkBodyDef sol;
		sol.type = NkBodyType::STATIC;
		sol.position = {0.f, 0.f, 0.f};
		world.CreateBody(sol, c.Forme());
	}

	// ── (R1, R2, R3) la grande carte ──────────────────────────────────────────
	void TestGrandeCarte() {
		Dire("-- (R1-R3) carte 4097 x 4097 au pas de 1 m --");
		static Champ c; // 67 Mo : hors de la pile
		GrandeCarte(c);
		const float64 L = Lipschitz(c);
		static Rayons R;
		Tirer(c, R);
		collision::NkWorld w;
		w.AddBody(c.Forme());
		const char *noms[3] = {"verticaux", "obliques", "rasants"};

		// R1 : l'exactitude
		Bilan1 tout;
		for (uint32 f = 0; f < 3u; ++f) {
			const Bilan1 b = Comparer(w, c, L, R, R.debut[f], R.debut[f + 1u]);
			Dire("  R1 %s : %u rayons, %u touchés, %u désaccords, erreur max du point %.4f mm, de t %.4f mm", noms[f],
				 R.debut[f + 1u] - R.debut[f], b.touches, b.desaccords, b.errMax * 1e3, b.errT * 1e3);
			tout.desaccords += b.desaccords;
			tout.touches += b.touches;
			tout.errMax = b.errMax > tout.errMax ? b.errMax : tout.errMax;
		}
		Dire("  R1 pente max de la surface (Lipschitz) %.3f", L);
		Verifier(tout.desaccords == 0u, "R1 accord touché / manqué sur les 10 000 rayons");
		Verifier(tout.errMax <= 1e-3, "R1 erreur max du point <= 1 mm");

		// R2 : le coût
		uint32 garde = 0;
		float64 total = 0.0;
		for (uint32 f = 0; f < 3u; ++f) {
			const float64 us = Cout(w, R, R.debut[f], R.debut[f + 1u], garde);
			total += us * (float64)(R.debut[f + 1u] - R.debut[f]);
			Dire("  R2 %s : %.3f µs par rayon", noms[f], us);
		}
		const float64 moyen = total / (float64)R.debut[3];
		Dire("  R2 moyenne des 10 000 : %.3f µs par rayon (garde %u)", moyen, garde);
#if defined(NDEBUG)
		Verifier(moyen <= 2.0, "R2 coût moyen <= 2 µs par rayon (Release)");
#else
		Dire("  R2 Debug : pas de verdict (critère en Release)");
#endif

		// R1 contre-épreuve : l'ancien chemin, même binaire
		// 50 rayons verticaux seulement : l'ancien chemin parcourt les 16,8 M hauteurs à
		// CHAQUE rayon (NkComputeAABB3D), 4 000 rayons dureraient des heures en Debug.
		collision::NkUseLegacyHeightfieldRay(true);
		const Bilan1 anc = Comparer(w, c, L, R, R.debut[0], R.debut[0] + 50u);
		collision::NkRayHit3D h0;
		collision::NkRay3D haut = R.r[0];
		haut.origin.y = 1000.f; // un rayon venu d'au-dessus de la boîte
		haut.maxT = 2000.f;
		const bool ok0 = w.Raycast3D(haut, h0);
		collision::NkUseLegacyHeightfieldRay(false);
		const collision::NkAABB3D boite = collision::NkComputeAABB3D(c.Forme());
		Dire("  contre-épreuve (ancien chemin) : verticaux %u désaccords, erreur max %.1f mm ; d'en haut, touché à "
			 "y = %.3f (sommet de la boîte %.3f)",
			 anc.desaccords, anc.errMax * 1e3, ok0 ? (float64)h0.point.y : -1.0, (float64)boite.max.y);
		Verifier(anc.desaccords != 0u || anc.errMax > 1e-3, "R1 contre-épreuve : l'ancien chemin est ROUGE");
		Verifier(ok0 && Ab((float64)h0.point.y - (float64)boite.max.y) < 1e-3,
				 "R1 contre-épreuve : l'ancien chemin rend la hauteur max");

		// R3 : un pas de monde, la voiture posée au centre de la carte
		{
			NkPhysicsWorld world;
			PoserChamp(world, c);
			const float32 y0 = (float32)HD(c, 0.0, 0.0);
			NkVehicle *car = Voiture(world, {0.f, y0 + 1.15f, 0.f});
			car->SetInput(0.f, 0.f, 1.f);
			for (int32 f = 0; f < 30; ++f)
				world.Step(kH);
			NkChrono ch;
			for (int32 f = 0; f < 60; ++f)
				world.Step(kH);
			const float64 ms = ch.Elapsed().milliseconds / 60.0;
			uint32 sol = 0;
			for (uint32 i = 0; i < 4u; ++i)
				sol += car->Wheel(i).grounded ? 1u : 0u;
			Dire("  R3 un pas de monde (1/60 s) avec la voiture : %.3f ms ; roues au sol %u/4", ms, sol);
#if defined(NDEBUG)
			Verifier(ms <= 1.0, "R3 un pas de monde <= 1 ms (Release)");
#else
			Dire("  R3 Debug : pas de verdict (critère en Release)");
#endif
			delete car;
		}
	}

	// ── (V1) la pente de 10 % ─────────────────────────────────────────────────
	struct Pente {
			float64 depl = 0.0, tangage = 0.0, garde = 0.0, depl2 = 0.0;
			uint32 sol = 0;
	};
	// `boite` : la même pente faite d'une BOÎTE ORIENTÉE (le sol que la voiture
	// connaissait déjà) — le témoin qui sépare « le rayon du champ » de « la voiture ».
	// `ancienne` (25/11, monde-ouvert-2) : la retenue d'avant le 25/11, qui n'anticipe que
	// la gravité (`staticFrictionForces = false`). `travers` : la pente monte vers +x, la
	// voiture la prend EN TRAVERS (champ seulement).
	Pente RoulerPente(bool frein, bool boite = false, int32 sousPas = 1, bool ancienne = false, bool travers = false) {
		Pente p;
		static Champ c;
		c.n = 129u;
		c.x0 = c.z0 = -64.0;
		c.pas = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		for (uint32 j = 0; j < c.n; ++j)
			for (uint32 i = 0; i < c.n; ++i)
				c.h[(NkVector<float32>::SizeType)j * c.n + i] =
					(float32)(0.1 * (travers ? (c.x0 + (float64)i) : (c.z0 + (float64)j)));
		NkPhysicsConfig cfg;
		cfg.subSteps = sousPas;
		NkPhysicsWorld world(cfg);
		if (boite) {
			world.SetGravity({0.f, -9.81f, 0.f});
			const float64 th = math::NkAtan2(0.1, 1.0); // rotation de −θ autour de x : le dessus monte vers +z
			const NkVec3f n{0.f, (float32)math::NkCos(th), (float32)(-math::NkSin(th))};
			collision::NkShape s = collision::NkShape::Box3D(n * -0.5f, {40.f, 0.5f, 60.f});
			s.orientation = NkQuatf((float32)math::NkSin(-0.5 * th), 0.f, 0.f, (float32)math::NkCos(-0.5 * th));
			NkBodyDef sol;
			sol.type = NkBodyType::STATIC;
			sol.position = n * -0.5f;
			world.CreateBody(sol, s);
		} else
			PoserChamp(world, c);
		NkVehicle *car = Voiture(world, {0.f, 1.15f, 0.f});
		if (ancienne)
			car->Tuning().staticFrictionForces = false;
		car->SetInput(0.f, 0.f, frein ? 1.f : 0.f);
		NkVec3f p2{}, p7{};
		for (int32 f = 1; f <= 720; ++f) {
			world.Step(kH);
			if (f == 120)
				p2 = world.GetBody(car->Chassis())->position;
			if (f == 420)
				p7 = world.GetBody(car->Chassis())->position;
			if (travers && !ancienne && f >= 120 && f <= 480 && (f % 30) == 0) { // DIAGNOSTIC (25/11) : le profil du tassement
				const NkRigidBody *bb = world.GetBody(car->Chassis());
				Dire("    (en travers) t %.1f s : x %.4f y %.4f mm ; roulis %.4f° ; roues tenues au sol %u%u%u%u",
					 (float64)f * (float64)kH, (float64)(bb->position.x - p2.x) * 1e3,
					 (float64)(bb->position.y - p2.y) * 1e3,
					 math::NkAsin((float64)bb->orientation.Right().y) * 180.0 / kPi, car->Wheel(0).grounded ? 1u : 0u,
					 car->Wheel(1).grounded ? 1u : 0u, car->Wheel(2).grounded ? 1u : 0u, car->Wheel(3).grounded ? 1u : 0u);
			}
		}
		const NkRigidBody *b = world.GetBody(car->Chassis());
		const NkVec3f d = b->position - p2;
		{ // DIAGNOSTIC (25/11) : la seconde moitié seule (7 s à 12 s) sépare un tassement qui s'éteint d'un fluage
			const NkVec3f d7 = b->position - p7;
			p.depl2 = math::NkSqrt((float64)(d7.x * d7.x + d7.y * d7.y + d7.z * d7.z));
		}
		Dire("    (pente%s, frein %s) déplacement x %.2f y %.2f z %.2f mm ; v %.4f m/s", boite ? " en boîte" : "",
			 frein ? "serré" : "libre", (float64)d.x * 1e3, (float64)d.y * 1e3, (float64)d.z * 1e3,
			 (float64)car->ForwardSpeed());
		p.depl = math::NkSqrt((float64)(d.x * d.x + d.y * d.y + d.z * d.z));
		p.tangage = math::NkAsin((float64)b->orientation.Forward().y) * 180.0 / kPi;
		for (uint32 i = 0; i < 4u; ++i)
			p.sol += car->Wheel(i).grounded ? 1u : 0u;
		p.garde = (float64)b->position.y - 0.1 * (float64)(travers ? b->position.x : b->position.z); // centre au-dessus du sol
		delete car;
		return p;
	}
	void TestPente() {
		Dire("-- (V1) pente de 10 %%, frein serré --");
		const float64 cible = math::NkAtan2(0.1, 1.0) * 180.0 / kPi;
		const Pente p = RoulerPente(true);
		Dire("  V1 déplacement de t = 2 s à 12 s : %.3f mm ; tangage %.3f° (attendu %.3f°) ; roues au sol %u/4 ; "
			 "centre %.3f m au-dessus du sol",
			 p.depl * 1e3, p.tangage, cible, p.sol, p.garde);
		Verifier(p.depl <= 0.01, "V1 garée sur 10 % : déplacement <= 1 cm en 10 s");
		// ── V1b (25/11, monde-ouvert-2, critère du coordinateur annoncé AVANT la mesure) ──
		// La retenue anticipe aussi les forces et couples du pas (`staticFrictionForces`,
		// NkVehicle.h). Critère : <= 1 mm en 10 s, sur le champ ET sur la boîte (le défaut
		// était celui de la voiture, pas du sol). Contre-épreuve, même binaire : l'ancienne
		// retenue glisse toujours de ~112 mm (>= 100 mm).
		Verifier(p.depl <= 0.001, "V1b garée sur 10 % : déplacement <= 1 mm en 10 s (champ)");
		{
			const Pente bt1 = RoulerPente(true, true);
			Dire("  V1b la même pente en boîte : déplacement %.4f mm", bt1.depl * 1e3);
			Verifier(bt1.depl <= 0.001, "V1b garée sur 10 % : déplacement <= 1 mm en 10 s (boîte)");
			const Pente pa = RoulerPente(true, false, 1, true);
			Dire("  V1b contre-épreuve, l'ancienne retenue (gravité seule) : déplacement %.3f mm", pa.depl * 1e3);
			Verifier(pa.depl >= 0.1, "V1b contre-épreuve : l'ancienne retenue glisse toujours (>= 100 mm)");
			const Pente pt = RoulerPente(true, false, 1, false, true);
			const Pente pta = RoulerPente(true, false, 1, true, true);
			Dire("  V1b information, garée EN TRAVERS de la pente : déplacement %.3f mm (ancienne retenue : %.3f mm)",
				 pt.depl * 1e3, pta.depl * 1e3);
			Dire("  V1b diagnostic, seconde moitié (7 à 12 s) : dans la pente %.4f mm, en boîte %.4f mm, en travers %.4f mm",
				 p.depl2 * 1e3, bt1.depl2 * 1e3, pt.depl2 * 1e3);
			// V1c, ANNONCÉ APRÈS la première mesure de V1b (qui a révélé 672 mm en travers)
			// et AVANT celle des passes de retenue (NkVehicle.cpp, bloc d.) : en travers,
			// <= 1 mm en 10 s ; contre-épreuve, l'ancienne retenue glisse (>= 100 mm).
			Verifier(pt.depl <= 0.001, "V1c garée EN TRAVERS de 10 % : déplacement <= 1 mm en 10 s");
			Verifier(pta.depl >= 0.1, "V1c contre-épreuve : en travers, l'ancienne retenue glisse (>= 100 mm)");
			const Pente p4b = RoulerPente(true, false, 4);
			Dire("  V1b information, 4 sous-pas : déplacement %.4f mm", p4b.depl * 1e3);
		}
		Verifier(Ab(p.tangage - cible) <= 1.0, "V1 la caisse est SUR la pente (tangage à ± 1°)");
		// 🔴 AJOUTÉ APRÈS LA PREMIÈRE MESURE (25/11), ET POURQUOI : la contre-épreuve
		// « l'ancien chemin perd la pente » était FAUSSE. Mesuré : avec l'ancien rayon, la
		// caisse penche quand même (5,79°), parce que le CONTACT caisse-champ était déjà
		// exact (NkConvexVsHeightfield3D) : les roues ne portent plus rien (rayon à t = 0,
		// normale nulle) et la voiture se couche sur le VENTRE. Le témoin qui voit la
		// différence est donc la hauteur de caisse : sur ses roues, son centre est à
		// ~1,08 m du sol ; sur le ventre, à 0,5 m. Critère : centre >= 0,9 m.
		Verifier(p.garde >= 0.9, "V1 la voiture repose sur ses ROUES (centre >= 0,9 m au-dessus du sol)");
		const Pente libre = RoulerPente(false);
		Dire("  V1 information, frein desserré : déplacement %.3f m en 10 s", libre.depl);
		const Pente bt = RoulerPente(true, true);
		Dire("  V1 témoin, la même pente en BOÎTE orientée, frein serré : déplacement %.3f mm, tangage %.3f°",
			 bt.depl * 1e3, bt.tangage);
		// DIAGNOSTIC (ajouté après la première mesure) : si le fluage vient du solveur
		// séquentiel des roues, il est en O(h) : quatre sous-pas doivent le diviser par ~4.
		const Pente p4 = RoulerPente(true, false, 4);
		Dire("  V1 diagnostic, 4 sous-pas par pas : déplacement %.3f mm (1 sous-pas : %.3f mm)", p4.depl * 1e3,
			 p.depl * 1e3);
		collision::NkUseLegacyHeightfieldRay(true);
		const Pente anc = RoulerPente(true);
		collision::NkUseLegacyHeightfieldRay(false);
		Dire("  contre-épreuve (ancien chemin) : tangage %.3f°, déplacement %.3f mm, roues au sol %u/4, centre %.3f m",
			 anc.tangage, anc.depl * 1e3, anc.sol, anc.garde);
		Dire("  (l'ancienne contre-épreuve « perd la pente », fausse, voir plus haut : %s)",
			 Ab(anc.tangage - cible) > 1.0 ? "rouge" : "verte");
		Verifier(anc.garde < 0.9, "V1 contre-épreuve : avec l'ancien chemin, la voiture est couchée sur le ventre");
	}

	// ── (V2) la colline ───────────────────────────────────────────────────────
	struct Colline {
			float64 ecartMax = 0.0, sousMin = 0.0, zFin = 0.0, garde = 1e30;
			uint32 enLAir = 0, imagesRoues = 0, contacts = 0;
	};
	Colline RoulerColline() {
		Colline r;
		static Champ c;
		c.n = 241u; // carré : 241 × 241, x de −32,8 à 207,2 (seule la bande x ∈ [−5, 5] sert)
		c.x0 = -32.8;
		c.z0 = -120.0;
		c.pas = 1.0;
		c.h.Resize((NkVector<float32>::SizeType)c.n * c.n);
		for (uint32 j = 0; j < c.n; ++j) {
			const float64 z = c.z0 + (float64)j;
			const float32 y = (float32)(3.0 * math::NkExp(-(z * z) / (2.0 * 15.0 * 15.0)));
			for (uint32 i = 0; i < c.n; ++i)
				c.h[(NkVector<float32>::SizeType)j * c.n + i] = y;
		}
		NkPhysicsWorld world;
		PoserChamp(world, c);
		NkVehicle *car = Voiture(world, {0.f, (float32)HD(c, 0.0, -80.0) + 1.15f, -80.f});
		const float32 R = car->Tuning().wheelRadius;
		for (int32 f = 0; f < 60 * 40; ++f) {
			const NkRigidBody *b = world.GetBody(car->Chassis());
			// régulateur de vitesse et maintien sur x = 0 (point visé 4 m devant), comme test_route
			const NkVec3f vise = b->position + b->orientation.Forward() * 4.f;
			const float32 steer = Cl(-0.5f * vise.x * b->orientation.Right().x, -1.f, 1.f);
			const float32 v = car->ForwardSpeed();
			car->SetInput(steer, Cl(0.8f * (8.f - v), 0.f, 1.f), Cl(0.5f * (v - 8.f - 0.3f), 0.f, 1.f));
			world.Step(kH);
			r.contacts += (uint32)world.ContactEnter().Size(); // la caisse touche-t-elle le sol ?
			if (f < 60)
				continue; // la mise en appui
			const NkVec3f up = b->orientation.Up();
			for (uint32 i = 0; i < 4u; ++i) {
				const NkWheel &w = car->Wheel(i);
				const NkVec3f bas = w.worldPos - up * R; // le bas de la roue
				const float64 e = (float64)bas.y - HD(c, bas.x, bas.z);
				++r.imagesRoues;
				if (w.grounded) {
					r.ecartMax = Ab(e) > r.ecartMax ? Ab(e) : r.ecartMax;
				} else
					++r.enLAir;
				r.sousMin = e < r.sousMin ? e : r.sousMin;
			}
			// information : la garde au sol de la caisse (son centre moins la hauteur sous lui)
			const float64 g = (float64)b->position.y - HD(c, b->position.x, b->position.z);
			r.garde = g < r.garde ? g : r.garde;
			if (f % 240 == 0) // trace : toutes les 4 s
				Dire("    t %.0f s : z %.2f m, v %.2f m/s, contacts entrés %u, roues au sol %u%u%u%u", (float64)f / 60.0,
					 (float64)b->position.z, (float64)v, r.contacts, car->Wheel(0).grounded ? 1u : 0u,
					 car->Wheel(1).grounded ? 1u : 0u, car->Wheel(2).grounded ? 1u : 0u,
					 car->Wheel(3).grounded ? 1u : 0u);
			if (b->position.z > 80.f)
				break;
		}
		r.zFin = world.GetBody(car->Chassis())->position.z;
		{ // DIAGNOSTIC (ajouté après la première mesure, 25/11) : la caisse touche-t-elle VRAIMENT ?
			const NkRigidBody *b = world.GetBody(car->Chassis());
			float64 coin = 1e30;
			for (int32 k = 0; k < 8; ++k) {
				const NkVec3f loc{(k & 1) ? 0.9f : -0.9f, (k & 2) ? 0.5f : -0.5f, (k & 4) ? 2.2f : -2.2f};
				const NkVec3f p = b->position + b->orientation * loc;
				const float64 e = (float64)p.y - HD(c, p.x, p.z);
				coin = e < coin ? e : coin;
			}
			collision::NkShape boite = collision::NkShape::Box3D(b->position, {0.9f, 0.5f, 2.2f});
			boite.orientation = b->orientation;
			collision::NkManifold3D m;
			const bool t = collision::NkConvexVsHeightfield3D(c.Forme(), boite, m);
			Dire("    fin : coin le plus bas de la caisse %.3f m au-dessus du sol ; contact direct %s (profondeur %.3f, "
				 "normale %.3f %.3f %.3f)",
				 coin, t ? "OUI" : "non", t ? (float64)m.points[0].depth : 0.0, (float64)m.normal.x,
				 (float64)m.normal.y, (float64)m.normal.z);
		}
		delete car;
		return r;
	}
	void TestColline() {
		Dire("-- (V2) bosse de 3 m montée puis descendue à 8 m/s --");
		const Colline r = RoulerColline();
		const float64 air = r.imagesRoues ? (float64)r.enLAir / (float64)r.imagesRoues : 1.0;
		Dire("  V2 écart max roue au sol %.3f mm ; plus bas sous le sol %.3f mm ; en l'air %.2f %% (%u/%u) ; z final "
			 "%.1f m ; centre de la caisse au plus bas %.3f m au-dessus du sol",
			 r.ecartMax * 1e3, r.sousMin * 1e3, air * 100.0, r.enLAir, r.imagesRoues, r.zFin, r.garde);
		const bool ok1 = r.ecartMax <= 0.02, ok2 = r.sousMin >= -0.02, ok3 = air <= 0.01, ok4 = r.zFin >= 60.0;
		Verifier(ok1, "V2 roue au sol : |bas de la roue - sol exact| <= 2 cm");
		Verifier(ok2, "V2 aucune roue à plus de 2 cm sous le sol");
		Verifier(ok3, "V2 roues en l'air <= 1 % des images-roues");
		Verifier(ok4, "V2 la voiture a passé la bosse (z >= +60 m)");
		collision::NkUseLegacyHeightfieldRay(true);
		const Colline a = RoulerColline();
		collision::NkUseLegacyHeightfieldRay(false);
		const float64 airA = a.imagesRoues ? (float64)a.enLAir / (float64)a.imagesRoues : 1.0;
		Dire("  contre-épreuve (ancien chemin) : écart max %.1f mm ; plus bas %.1f mm ; en l'air %.2f %% ; z final %.1f m",
			 a.ecartMax * 1e3, a.sousMin * 1e3, airA * 100.0, a.zFin);
		const bool vertA = a.ecartMax <= 0.02 && a.sousMin >= -0.02 && airA <= 0.01 && a.zFin >= 60.0;
		Verifier(!vertA, "V2 contre-épreuve : l'ancien chemin est ROUGE (la voiture flotte)");
	}
} // namespace

// Filtre du main : « relief » seul (comparé ici, sans la bibliothèque standard).
bool ReliefFiltre(const char *filtre) {
	const char *m = "relief";
	if (!filtre)
		return false;
	int i = 0;
	for (; m[i] && filtre[i]; ++i)
		if (m[i] != filtre[i])
			return false;
	return m[i] == 0 && filtre[i] == 0;
}

int RunReliefTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const char *rapport = env::GetEnvVar("NK_RELIEF_RAPPORT");
	NkLogger rap("relief_rapport");
	memory::NkSharedPtr<NkISink> puits(
		new NkFileSink(NkString((rapport && rapport[0]) ? rapport : "logs/test_relief.txt"), true));
	puits->SetPattern("%v");
	rap.AddSink(puits);
	rap.SetPattern("%v");
	gRap = &rap;
	const int f0 = fail;
	TestPente();
	TestColline();
	TestGrandeCarte();
	Dire("=== RELIEF : %d echecs ===", fail - f0);
	rap.Flush();
	gRap = nullptr;
	return fail - f0;
}
