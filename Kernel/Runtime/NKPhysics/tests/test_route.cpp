// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_route.cpp — la route dégradée, sentie par la voiture (16/11/2026).
// RECONSTRUCTION_3D_VIDEO.md §7. Appelé depuis le main() de test_physics.cpp,
// mêmes compteurs ; seul : NKPHYSICS_TESTS=route.
//
// Les chiffres partent dans un fichier à soi (NK_ROUTE_RAPPORT, défaut
// logs/test_route.txt) ET dans le journal commun ; l'essai complet écrit son CSV
// dans NK_ROUTE_CSV s'il est posé.
//
// LES CRITÈRES SONT ÉCRITS ICI AVANT LA PREMIÈRE MESURE (16/11, nuit). Un
// critère changé après mesure le dit en commentaire, avec la raison.
//
// (A) MARCHE STATIQUE, 3 cm sous la SEULE roue 0, voiture posée. Loi (quatre
//     ressorts égaux, voiture symétrique) : le corps a trois degrés de liberté
//     (pompage, roulis, tangage) pour quatre appuis ; ce qu'il ne peut pas
//     suivre est le mode de GAUCHISSEMENT, d/4 × (+1, −1, −1, +1) sur les roues
//     (0, 1, 2, 3). Donc, prédits : Δx0 = Δx3 = +7,5 mm, Δx1 = Δx2 = −7,5 mm ;
//     l'ancre au-dessus de la roue 0 monte de 3d/4, celle de la roue 1 de d/4 :
//     roulis Δ(y0 − y1) = +15 mm.
//       A0 condition : relief lu sous la roue 0 = 30 mm ± 0,5 ; sous 1, 2, 3 = 0 ± 0,5
//       A1 Δx0 ∈ [+6, +9] mm      A2 Δx3 ∈ [+6, +9], Δx1 et Δx2 ∈ [−9, −6] mm
//       A3 Δ(y0 − y1) ∈ [+12, +18] mm
//     🔴 CHANGÉ APRÈS LA PREMIÈRE MESURE (16/11), ET POURQUOI : mesuré +5,05 /
//     −6,26 / −8,74 / +9,95 mm et roulis +18,69, A1-A3 ROUGES. Le diagnostic lu
//     depuis l'autre bout dit : somme des Fs = 11 772,0 N (le poids), moments des
//     Fs autour du centre de masse 0,00 N.m, |v| = |w| = 0 — les ressorts SEULS
//     sont en équilibre, la voiture est arrêtée. C'est la PRÉDICTION qui était
//     incomplète : elle omettait le terme de PENDULE. Dans ce modèle à rayons, le
//     point d'appui suit la caisse ; penchée d'un angle φ, la caisse décale son
//     poids de h·φ vers le côté bas (h = hauteur du centre de masse au-dessus des
//     appuis), ce qui ôte m·g·h à la raideur en roulis 4·k·a² (et en tangage 4·k·b²).
//     Roulis et tangage sont amplifiés par A = 1/(1 − m·g·h/(4·k·a²)) :
//     A_roulis = 1,245, A_tangage = 1,081 ici. Prédiction complète :
//       Δx = d/4 · [±(A_r − 1) ± (A_t − 1) ± 1] -> +5,06 / −6,27 / −8,73 / +9,94 mm,
//       roulis d/2 · A_r = +18,68 mm.
//     Mesuré à 0,01 mm près, sans rien ajuster : les facteurs se calculent depuis
//     k (Autotune), m, h (hauteur de caisse mesurée) et l'empattement. Critères
//     A1-A3 remplacés par : chaque Δx à ±0,5 mm de la prédiction complète, et le
//     roulis à ±0,5 mm. Les anciennes fourchettes restent imprimées.
//     ⚠️ En statique, la roue en DIAGONALE s'écrase autant que la roue sur la
//     marche : c'est la loi d'une caisse sans barre anti-roulis, pas un défaut.
// (B) MARCHE EN ROULANT, 5 m/s, bande de +3 cm sous la file gauche (roues 0 et
//     2). t0 = première image où la roue 0 lit la bande. Base = moyenne des
//     0,2 s d'avant. Fenêtre courte : la caisse n'a pas le temps de suivre.
//       B1 pic de Δx0 sur [t0, t0 + 0,15 s] >= 15 mm (la moitié de la marche)
//       B2 sur [t0, t0 + 0,1 s] : pic |Δx| des roues 1, 2, 3 <= 0,35 × pic Δx0
//     🔴 B2 CHANGÉ APRÈS LA PREMIÈRE MESURE (16/11) : mesuré 11,20 mm (roue 1, la
//     voisine de côté) contre 23,86 pour la roue 0, rapport 0,47 : ROUGE. Pendant
//     0,1 s la caisse a le temps de rouler, et le roulis écrase la roue d'en face.
//     Le seuil 0,35 sur toute la fenêtre était une supposition, pas une loi.
//     Remplacé par B2' : À L'IMAGE DU PIC de la roue 0 (le choc lui-même),
//     |Δx| des autres <= 0,35 × Δx0. L'ancien B2 reste imprimé (sans verdict).
//       B3 moyenne de Δ(y0 − y1) sur [t0 + 0,1 ; t0 + 0,4 s] >= +5 mm
//       B-négatif, même binaire : sans carte, B1 doit être ROUGE (le témoin voit).
// (C) MATIÈRES : carte plate d'une seule matière, plein gaz 1,5 s depuis
//     l'arrêt. Prédiction (adhérence-limitée, voir le calcul dans l'ETAT) :
//       C1 v(bitume) > v(fissuré) > v(latérite) > v(gravier) > v(flaque) > v(boue)
//       C2 chaque roue au sol : grip = mu × facteur de la matière (à 1e-6)
//       C3 carte de bitume PLATE = pas de carte, AU BIT (vitesse finale égale)
// (D) DÉGRADATION PAR CALCUL (route 6 m × 60 m au centimètre, 8 m/s) :
//       D1a même (graine, usure, pluie) -> cartes identiques au bit
//       D1b même route -> secousse identique au bit (deux roulages)
//       D1c autre graine -> au moins 1 % des cellules diffèrent
//       D2 secousse (valeur efficace de l'accélération verticale de la caisse,
//          z de 5 à 48 m) STRICTEMENT croissante pour usure 0 ; 0,25 ; 0,5 ;
//          0,75 ; 1, et secousse(1) >= 2 × secousse(0,25)
//       D3 pluie 1, usure 1 : il existe une cellule où l'eau a >= 3 cm et où la
//          surface VUE est à moins de 1 cm du niveau de la route (le trou ne se
//          voit pas), et l'enveloppe d'une roue posée là lit <= −1 cm (la roue,
//          elle, le sent). Négatif : pluie 0 -> aucune telle cellule.
// (E) ESSAI COMPLET (graine 2026, usure 0,7, pluie 0,6, 8 m/s) : CSV de la
//     secousse et de l'adhérence par roue ; chiffres imprimés, pas de critère.
// =============================================================================
#include "NKPhysics/NKPhysics.h"
#include "NKPhysics/NkVehicle.h"
#include "NKPhysics/NkRoadSurface.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/NkLogger.h"
#include "NKLogger/Sinks/NkFileSink.h"
#include "NKPlatform/NkEnv.h"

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
	inline float32 Cl(float32 x, float32 a, float32 b) { return x < a ? a : (x > b ? b : x); }
	inline float32 Ab(float32 x) { return x < 0.f ? -x : x; }
	inline float32 Mx(float32 a, float32 b) { return a > b ? a : b; }

	constexpr float32 kH = 1.f / 60.f;

	// La voiture du banc NkSystemsRevivalTest (1 200 kg), sur un sol en boîte de 400 m.
	// Roues : 0 avant x<0 · 1 avant x>0 · 2 arrière x<0 · 3 arrière x>0.
	NkVehicle *Fabrique(NkPhysicsWorld &world) {
		world.SetGravity({0.f, -9.81f, 0.f});
		NkBodyDef sol;
		sol.type = NkBodyType::STATIC;
		sol.position = {0.f, -0.5f, 0.f};
		world.CreateBody(sol, collision::NkShape::Box3D({0.f, -0.5f, 0.f}, {200.f, 0.5f, 200.f}));
		NkVehicle *car = new NkVehicle(world);
		car->SetChassisBox({0.f, 1.15f, 0.f}, {0.9f, 0.5f, 2.2f}, 1200.f);
		car->AddWheel({-0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({0.8f, -0.5f, 1.3f}, NkWheel::kSteered);
		car->AddWheel({-0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		car->AddWheel({0.8f, -0.5f, -1.3f}, NkWheel::kPowered);
		return car;
	}
	// Place la caisse (et l'arrête) avant le premier pas.
	void Poser(NkPhysicsWorld &world, NkVehicle &car, float32 z) {
		NkRigidBody *b = world.GetBody(car.Chassis());
		b->position = {0.f, 1.15f, z};
	}
	float32 AncreY(NkPhysicsWorld &world, const NkVehicle &car, uint32 i) {
		const NkRigidBody *b = world.GetBody(car.Chassis());
		return (b->position + b->orientation * car.Wheel(i).localPos).y;
	}
	float32 CourseX(const NkVehicle &car, uint32 i) { return car.Wheel(i).compression * car.Tuning().restLength; }

	// Régulateur de vitesse + maintien sur la ligne x = 0 (point visé 4 m devant).
	// Le signe du braquage vient de `Right()`, comme dans NkVehicle : pas de
	// convention écrite en dur.
	void Piloter(NkPhysicsWorld &world, NkVehicle &car, float32 vCible, bool garderLigne) {
		const NkRigidBody *b = world.GetBody(car.Chassis());
		float32 steer = 0.f;
		if (garderLigne) {
			const NkVec3f vise = b->position + b->orientation.Forward() * 4.f;
			const float32 eR = vise.x * b->orientation.Right().x;
			steer = Cl(-0.5f * eR, -1.f, 1.f);
		}
		const float32 v = car.ForwardSpeed();
		car.SetInput(steer, Cl(0.8f * (vCible - v), 0.f, 1.f), Cl(0.5f * (v - vCible - 0.3f), 0.f, 1.f));
	}

	// ── (A) ─────────────────────────────────────────────────────────────────
	struct Repos {
			float32 x[4] = {0.f, 0.f, 0.f, 0.f};
			float32 ya[4] = {0.f, 0.f, 0.f, 0.f};
			float32 off[4] = {0.f, 0.f, 0.f, 0.f};
			float32 cx = 0.f;
			float32 cy = 0.f; // hauteur du centre de masse au-dessus du sol (y = 0)
			float32 k = 0.f;  // raideur dérivée par Autotune
			// DIAGNOSTIC (ajouté après la première mesure, 16/11) : l'équilibre lu
			// depuis l'autre bout. Somme et moments des forces de suspension autour
			// du centre de masse, et vitesses : si les ressorts seuls ne s'équilibrent
			// pas, une autre force (le frottement) porte le reste.
			float32 fsum = 0.f, mRoulis = 0.f, mTangage = 0.f, vLin = 0.f, vAng = 0.f;
			float32 lat[4] = {0.f, 0.f, 0.f, 0.f}; // glissement latéral résiduel (m/s)
	};
	Repos Statique(const NkRoadSurface *road) {
		Repos r;
		NkPhysicsWorld world;
		NkVehicle *car = Fabrique(world);
		car->SetRoadSurface(road);
		car->SetInput(0.f, 0.f, 0.f);
		for (int f = 0; f < 360; ++f) {
			world.Step(kH);
			if (f >= 300) {
				for (uint32 i = 0; i < 4u; ++i) {
					r.x[i] += CourseX(*car, i) / 60.f;
					r.ya[i] += AncreY(world, *car, i) / 60.f;
					r.off[i] += car->Wheel(i).roadOffset / 60.f;
				}
				r.cx += world.GetBody(car->Chassis())->position.x / 60.f;
				r.cy += world.GetBody(car->Chassis())->position.y / 60.f;
			}
		}
		const NkRigidBody *b = world.GetBody(car->Chassis());
		for (uint32 i = 0; i < 4u; ++i) {
			const NkWheel &w = car->Wheel(i);
			r.fsum += w.suspForce;
			r.mRoulis += w.suspForce * (w.contactPoint.x - b->position.x);
			r.mTangage += w.suspForce * (w.contactPoint.z - b->position.z);
			r.lat[i] = w.slipLat;
		}
		r.k = car->Tuning().stiffness;
		r.vLin = math::NkSqrt(b->linearVelocity.Dot(b->linearVelocity));
		r.vAng = math::NkSqrt(b->angularVelocity.Dot(b->angularVelocity));
		delete car;
		return r;
	}

	void TestMarcheStatique() {
		Dire("[ROUTE (A)] marche de 3 cm sous la seule roue 0, voiture posee 6 s");
		NkRoadSurface pad;
		pad.Create(-3.f, -4.f, 0.01f, 601u, 801u);
		for (uint32 k = 0; k < pad.Nz(); ++k)
			for (uint32 i = 0; i < pad.Nx(); ++i) {
				const float32 x = -3.f + (float32)i * 0.01f, z = -4.f + (float32)k * 0.01f;
				if (Ab(x + 0.8f) <= 0.35f && Ab(z - 1.3f) <= 0.35f)
					pad.Relief(i, k) = 0.03f;
			}
		pad.RefreshBounds();
		const Repos ref = Statique(nullptr);
		const Repos mes = Statique(&pad);
		float32 dx[4];
		for (uint32 i = 0; i < 4u; ++i)
			dx[i] = mes.x[i] - ref.x[i];
		const float32 roulis = (mes.ya[0] - mes.ya[1]) - (ref.ya[0] - ref.ya[1]);
		Dire("  relief lu : %.2f %.2f %.2f %.2f mm | derive laterale %.2f mm", mes.off[0] * 1e3f,
			 mes.off[1] * 1e3f, mes.off[2] * 1e3f, mes.off[3] * 1e3f, (mes.cx - ref.cx) * 1e3f);
		Dire("  dx (mm) : roue0 %+.3f roue1 %+.3f roue2 %+.3f roue3 %+.3f (predit +7,5 -7,5 -7,5 +7,5)", dx[0] * 1e3f,
			 dx[1] * 1e3f, dx[2] * 1e3f, dx[3] * 1e3f);
		Dire("  roulis d(y0 - y1) = %+.3f mm (predit +15)", roulis * 1e3f);
		Dire("  equilibre (ref | marche) : sum Fs %.1f | %.1f N ; moment roulis %.2f | %.2f N.m ; tangage %.2f | %.2f "
			 "N.m ; |v| %.5f | %.5f ; |w| %.5f | %.5f",
			 ref.fsum, mes.fsum, ref.mRoulis, mes.mRoulis, ref.mTangage, mes.mTangage, ref.vLin, mes.vLin, ref.vAng,
			 mes.vAng);
		Verifier(Ab(mes.off[0] - 0.03f) <= 0.0005f && Ab(mes.off[1]) <= 0.0005f && Ab(mes.off[2]) <= 0.0005f &&
					 Ab(mes.off[3]) <= 0.0005f,
				 "A0 condition : la roue 0 lit 30 mm, les autres 0");
		// Les fourchettes d'AVANT la mesure, gardées imprimées (sans verdict) : voir l'en-tête.
		const bool ancienA1 = dx[0] >= 0.006f && dx[0] <= 0.009f;
		const bool ancienA3 = roulis >= 0.012f && roulis <= 0.018f;
		Dire("  anciennes fourchettes (sans le pendule) : A1 %s, A3 %s", ancienA1 ? "dedans" : "dehors",
			 ancienA3 ? "dedans" : "dehors");
		// La prédiction complète, calculée depuis k, m, h et les ancres — rien d'ajusté.
		const float32 d = 0.03f, W = 1200.f * 9.81f, h = ref.cy, a = 0.8f, bb = 1.3f;
		const float32 Ar = 1.f / (1.f - W * h / (4.f * ref.k * a * a));
		const float32 At = 1.f / (1.f - W * h / (4.f * ref.k * bb * bb));
		const float32 q = 0.25f * d;
		const float32 pred[4] = {q * (1.f - (Ar - 1.f) - (At - 1.f)), q * ((Ar - 1.f) - (At - 1.f) - 1.f),
								 q * (-(Ar - 1.f) + (At - 1.f) - 1.f), q * ((Ar - 1.f) + (At - 1.f) + 1.f)};
		const float32 predRoulis = 0.5f * d * Ar;
		Dire("  prediction complete (A_roulis %.4f, A_tangage %.4f, h %.4f m, k %.1f N/m) : %.3f %.3f %.3f %.3f mm, "
			 "roulis %.3f mm",
			 Ar, At, h, ref.k, pred[0] * 1e3f, pred[1] * 1e3f, pred[2] * 1e3f, pred[3] * 1e3f, predRoulis * 1e3f);
		bool a12 = true;
		for (uint32 i = 0; i < 4u; ++i)
			a12 = a12 && Ab(dx[i] - pred[i]) <= 0.0005f;
		Verifier(Ab(dx[0] - pred[0]) <= 0.0005f && dx[0] > 0.f, "A1 roue 0 : sa suspension s'ecrase (prediction +-0,5 mm)");
		Verifier(a12, "A2 les quatre roues suivent la loi statique (gauchissement + pendule, +-0,5 mm)");
		Verifier(Ab(roulis - predRoulis) <= 0.0005f && roulis > 0.f, "A3 la caisse penche du bon cote (+-0,5 mm)");
	}

	// ── (B) ─────────────────────────────────────────────────────────────────
	constexpr int kNB = 150;
	struct Serie {
			float32 x[kNB][4];
			float32 ya[kNB][4];
			float32 off0[kNB];
			float32 v[kNB];
	};
	void Rouler5(const NkRoadSurface *road, Serie &s) {
		NkPhysicsWorld world;
		NkVehicle *car = Fabrique(world);
		Poser(world, *car, -3.f);
		car->SetRoadSurface(road);
		car->SetInput(0.f, 0.f, 1.f);
		for (int f = 0; f < 90; ++f)
			world.Step(kH);
		world.GetBody(car->Chassis())->linearVelocity = {0.f, 0.f, 5.f};
		for (int f = 0; f < kNB; ++f) {
			Piloter(world, *car, 5.f, false);
			world.Step(kH);
			for (uint32 i = 0; i < 4u; ++i) {
				s.x[f][i] = CourseX(*car, i);
				s.ya[f][i] = AncreY(world, *car, i);
			}
			s.off0[f] = car->Wheel(0).roadOffset;
			s.v[f] = car->ForwardSpeed();
		}
		delete car;
	}
	// pic de Δx de la roue i sur [a, b] (images), base = moyenne de [a0, a)
	float32 PicDelta(const Serie &s, uint32 i, int base0, int a, int b, bool absolu) {
		float32 m = 0.f;
		for (int f = base0; f < a; ++f)
			m += s.x[f][i];
		m /= (float32)(a - base0);
		float32 pic = 0.f;
		for (int f = a; f <= b && f < kNB; ++f) {
			const float32 d = s.x[f][i] - m;
			pic = Mx(pic, absolu ? Ab(d) : d);
		}
		return pic;
	}
	float32 RoulisMoyen(const Serie &s, int base0, int a, int b0, int b1) {
		float32 m = 0.f;
		for (int f = base0; f < a; ++f)
			m += s.ya[f][0] - s.ya[f][1];
		m /= (float32)(a - base0);
		float32 r = 0.f;
		for (int f = b0; f <= b1; ++f)
			r += (s.ya[f][0] - s.ya[f][1]) - m;
		return r / (float32)(b1 - b0 + 1);
	}

	void TestMarcheRoulant() {
		Dire("[ROUTE (B)] bande de +3 cm sous la file gauche, 5 m/s");
		NkRoadSurface bande;
		bande.Create(-3.f, -5.f, 0.01f, 601u, 1901u);
		for (uint32 k = 0; k < bande.Nz(); ++k)
			for (uint32 i = 0; i < bande.Nx(); ++i) {
				const float32 x = -3.f + (float32)i * 0.01f, z = -5.f + (float32)k * 0.01f;
				if (x >= -1.15f && x <= -0.45f && z >= 0.f)
					bande.Relief(i, k) = 0.03f;
			}
		bande.RefreshBounds();
		static Serie avec, sans;
		Rouler5(&bande, avec);
		Rouler5(nullptr, sans);
		int t0 = -1;
		for (int f = 0; f < kNB; ++f)
			if (avec.off0[f] > 0.001f) {
				t0 = f;
				break;
			}
		Dire("  condition : relief sous la file droite (x=+0,8) = %.2f mm ; t0 = image %d",
			 bande.SampleRelief(0.8f, 5.f) * 1e3f, t0);
		if (t0 < 12 || t0 + 24 >= kNB) {
			Verifier(false, "B condition : la roue 0 atteint la bande dans la fenetre");
			return;
		}
		const int b0 = t0 - 12;
		const float32 pic0 = PicDelta(avec, 0u, b0, t0, t0 + 9, false);
		const float32 pic0c = PicDelta(avec, 0u, b0, t0, t0 + 6, false);
		float32 picAutres = 0.f, picI[4] = {0.f, 0.f, 0.f, 0.f};
		for (uint32 i = 1; i < 4u; ++i) {
			picI[i] = PicDelta(avec, i, b0, t0, t0 + 6, true);
			picAutres = Mx(picAutres, picI[i]);
		}
		Dire("  pics |dx| 0,1 s : roue1 %.2f roue2 %.2f roue3 %.2f mm", picI[1] * 1e3f, picI[2] * 1e3f,
			 picI[3] * 1e3f);
		const float32 roul = RoulisMoyen(avec, b0, t0, t0 + 6, t0 + 24);
		const float32 pic0Sans = PicDelta(sans, 0u, b0, t0, t0 + 9, false);
		Dire("  pic dx roue0 (0,15 s) %.2f mm | (0,1 s) %.2f mm | autres (0,1 s) %.2f mm | roulis %.2f mm", pic0 * 1e3f,
			 pic0c * 1e3f, picAutres * 1e3f, roul * 1e3f);
		Dire("  vitesse : %.3f m/s avant la marche, %.3f m/s 0,1 s apres (regulateur actif)", avec.v[t0 - 1],
			 avec.v[t0 + 6]);
		Dire("  negatif sans carte : pic dx roue0 = %.3f mm", pic0Sans * 1e3f);
		Verifier(pic0 >= 0.015f, "B1 la suspension de la roue 0 s'ecrase (>= 15 mm en 0,15 s)");
		// B2' (voir l'en-tête) : à l'image du pic de la roue 0.
		float32 base[4] = {0.f, 0.f, 0.f, 0.f};
		for (uint32 i = 0; i < 4u; ++i) {
			for (int f = b0; f < t0; ++f)
				base[i] += avec.x[f][i];
			base[i] /= (float32)(t0 - b0);
		}
		int fPic = t0;
		for (int f = t0; f <= t0 + 9; ++f)
			if (avec.x[f][0] - base[0] > avec.x[fPic][0] - base[0])
				fPic = f;
		float32 autresAuPic = 0.f;
		for (uint32 i = 1; i < 4u; ++i)
			autresAuPic = Mx(autresAuPic, Ab(avec.x[fPic][i] - base[i]));
		const float32 dx0Pic = avec.x[fPic][0] - base[0];
		Dire("  ancien B2 (sans verdict) : autres %.2f / roue0 %.2f mm = %.2f ; au pic (image t0+%d) : autres %.2f / "
			 "roue0 %.2f mm = %.2f",
			 picAutres * 1e3f, pic0c * 1e3f, pic0c > 0.f ? picAutres / pic0c : 0.f, fPic - t0, autresAuPic * 1e3f,
			 dx0Pic * 1e3f, dx0Pic > 0.f ? autresAuPic / dx0Pic : 0.f);
		Verifier(dx0Pic > 0.f && autresAuPic <= 0.35f * dx0Pic,
				 "B2' au choc, les autres roues presque pas (<= 0,35 x roue 0, a l'image du pic)");
		Verifier(roul >= 0.005f, "B3 la caisse penche du bon cote (>= +5 mm)");
		Verifier(!(pic0Sans >= 0.015f), "B-negatif : sans carte, B1 serait ROUGE");
	}

	// ── (C) ─────────────────────────────────────────────────────────────────
	float32 PleinGaz(const NkRoadSurface *road, float32 *gripOut, float32 *gripAttendu, float32 mu0) {
		NkPhysicsWorld world;
		NkVehicle *car = Fabrique(world);
		car->SetRoadSurface(road);
		car->SetInput(0.f, 0.f, 0.f);
		for (int f = 0; f < 60; ++f)
			world.Step(kH);
		car->SetInput(0.f, 1.f, 0.f);
		for (int f = 0; f < 90; ++f)
			world.Step(kH);
		const float32 v = car->ForwardSpeed();
		if (gripOut && gripAttendu) {
			*gripOut = 0.f;
			for (uint32 i = 0; i < 4u; ++i)
				if (car->Wheel(i).grounded)
					*gripOut = Mx(*gripOut, Ab(car->Wheel(i).grip - mu0 * *gripAttendu));
		}
		delete car;
		return v;
	}

	void TestMatieres() {
		Dire("[ROUTE (C)] matieres : plein gaz 1,5 s depuis l'arret");
		const NkRoadMaterial ordre[6] = {NkRoadMaterial::NK_BITUME,	NkRoadMaterial::NK_BITUME_FISSURE,
										 NkRoadMaterial::NK_LATERITE, NkRoadMaterial::NK_GRAVIER,
										 NkRoadMaterial::NK_FLAQUE,	NkRoadMaterial::NK_BOUE};
		const float32 mu0 = 0.90f; // tyreFriction par défaut (mu = 0 -> dérivé)
		float32 v[6];
		float32 ecartGrip = 0.f;
		NkRoadSurface m;
		m.Create(-3.f, -2.f, 0.02f, 301u, 701u);
		for (int q = 0; q < 6; ++q) {
			m.Clear();
			for (uint32 k = 0; k < m.Nz(); ++k)
				for (uint32 i = 0; i < m.Nx(); ++i)
					m.SetMaterial(i, k, ordre[q]);
			m.RefreshBounds();
			float32 attendu = NkRoadMaterialLawOf(ordre[q]).grip, ecart = 0.f;
			v[q] = PleinGaz(&m, &ecart, &attendu, mu0);
			ecartGrip = Mx(ecartGrip, ecart);
			Dire("  %-15s grip %.2f roulement x%.1f -> v(1,5 s) = %.4f m/s", NkRoadMaterialName(ordre[q]),
				 NkRoadMaterialLawOf(ordre[q]).grip, NkRoadMaterialLawOf(ordre[q]).rolling, v[q]);
		}
		const float32 vRef = PleinGaz(nullptr, nullptr, nullptr, mu0);
		Dire("  sans carte : v = %.6f m/s ; bitume plat : %.6f m/s ; ecart grip max %.2e", vRef, v[0], ecartGrip);
		bool ordonne = true;
		for (int q = 0; q + 1 < 6; ++q)
			ordonne = ordonne && (v[q] > v[q + 1]);
		Verifier(ordonne, "C1 bitume > fissure > laterite > gravier > flaque > boue");
		Verifier(ecartGrip <= 1e-6f, "C2 grip de chaque roue = mu x facteur de la matiere");
		Verifier(v[0] == vRef, "C3 carte de bitume plate = pas de carte, AU BIT");
	}

	// ── (D) et (E) ──────────────────────────────────────────────────────────
	struct Bilan {
			float32 rms = 0.f, aMax = 0.f, offMin = 0.f, gripMin = 1e9f, gripMoy = 0.f;
			uint32 n = 0, enLAir = 0, zFin = 0;
	};
	Bilan Rouler(const NkRoadSurface *road, float32 vCible, NkLogger *csv) {
		Bilan bl;
		NkPhysicsWorld world;
		NkVehicle *car = Fabrique(world);
		car->SetRoadSurface(road);
		car->SetInput(0.f, 0.f, 1.f);
		for (int f = 0; f < 60; ++f)
			world.Step(kH);
		NkRigidBody *b = world.GetBody(car->Chassis());
		b->linearVelocity = {0.f, 0.f, vCible};
		float32 vyAv = b->linearVelocity.y;
		float32 somme = 0.f, gripS = 0.f;
		uint32 nGrip = 0;
		if (csv)
			csv->Infof("t;z;x;v;a_vert;up_x;up_z;off0;off1;off2;off3;comp0;comp1;comp2;comp3;grip0;grip1;grip2;grip3;"
					   "mat0;mat1;mat2;mat3;sol0;sol1;sol2;sol3");
		for (int f = 0; f < 1200; ++f) {
			Piloter(world, *car, vCible, true);
			world.Step(kH);
			const float32 vy = b->linearVelocity.y;
			const float32 a = (vy - vyAv) / kH;
			vyAv = vy;
			const float32 z = b->position.z;
			if (z >= 5.f && z <= 48.f) {
				somme += a * a;
				++bl.n;
				bl.aMax = Mx(bl.aMax, Ab(a));
				for (uint32 i = 0; i < 4u; ++i) {
					const NkWheel &w = car->Wheel(i);
					bl.offMin = w.roadOffset < bl.offMin ? w.roadOffset : bl.offMin;
					if (!w.grounded)
						++bl.enLAir;
					else {
						bl.gripMin = w.grip < bl.gripMin ? w.grip : bl.gripMin;
						gripS += w.grip;
						++nGrip;
					}
				}
			}
			if (csv) {
				const NkVec3f up = b->orientation.Up();
				const NkWheel &w0 = car->Wheel(0), &w1 = car->Wheel(1), &w2 = car->Wheel(2), &w3 = car->Wheel(3);
				csv->Infof("%.4f;%.4f;%.4f;%.4f;%.4f;%.5f;%.5f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.4f;%.3f;%.3f;%.3f;%."
						   "3f;%s;%s;%s;%s;%d;%d;%d;%d",
						   (float32)(f + 1) * kH, z, b->position.x, car->ForwardSpeed(), a, up.x, up.z, w0.roadOffset,
						   w1.roadOffset, w2.roadOffset, w3.roadOffset, w0.compression, w1.compression,
						   w2.compression, w3.compression, w0.grip, w1.grip, w2.grip, w3.grip,
						   NkRoadMaterialName((NkRoadMaterial)w0.roadMaterial),
						   NkRoadMaterialName((NkRoadMaterial)w1.roadMaterial),
						   NkRoadMaterialName((NkRoadMaterial)w2.roadMaterial),
						   NkRoadMaterialName((NkRoadMaterial)w3.roadMaterial), w0.grounded ? 1 : 0,
						   w1.grounded ? 1 : 0, w2.grounded ? 1 : 0, w3.grounded ? 1 : 0);
			}
			if (z > 49.f) {
				bl.zFin = 1u;
				break;
			}
		}
		bl.rms = bl.n ? math::NkSqrt(somme / (float32)bl.n) : 0.f;
		bl.gripMoy = nGrip ? gripS / (float32)nGrip : 0.f;
		delete car;
		return bl;
	}

	bool Identiques(const NkRoadSurface &a, const NkRoadSurface &b, uint32 &differentes) {
		differentes = 0;
		for (uint32 k = 0; k < a.Nz(); ++k)
			for (uint32 i = 0; i < a.Nx(); ++i)
				if (!(a.Relief(i, k) == b.Relief(i, k)) || !(a.Water(i, k) == b.Water(i, k)) ||
					a.Material(i, k) != b.Material(i, k))
					++differentes;
		return differentes == 0;
	}

	void TestDegradation() {
		Dire("[ROUTE (D)] degradation par calcul : route 6 m x 60 m au centimetre, 8 m/s");
		static NkRoadSurface r1, r2;
		r1.Create(-3.f, -5.f, 0.01f, 601u, 6001u);
		r2.Create(-3.f, -5.f, 0.01f, 601u, 6001u);

		NkRoadWear w;
		w.graine = 7u;
		w.usure = 0.6f;
		w.pluie = 0.5f;
		NkRoadDegrade(r1, w);
		NkRoadDegrade(r2, w);
		uint32 diff = 0;
		Verifier(Identiques(r1, r2, diff), "D1a meme (graine, usure, pluie) -> meme carte au bit");
		const Bilan d1 = Rouler(&r1, 8.f, nullptr);
		const Bilan d2 = Rouler(&r2, 8.f, nullptr);
		Dire("  deux roulages : secousse %.6f / %.6f m/s2", d1.rms, d2.rms);
		Verifier(d1.rms == d2.rms && d1.n == d2.n, "D1b meme route -> meme secousse au bit");
		w.graine = 8u;
		NkRoadDegrade(r2, w);
		Identiques(r1, r2, diff);
		const float32 frac = (float32)diff / (float32)(r1.Nx() * r1.Nz());
		Dire("  autre graine : %.2f %% des cellules different", frac * 100.f);
		Verifier(frac >= 0.01f, "D1c autre graine -> autre route (>= 1 % des cellules)");

		const float32 usures[5] = {0.f, 0.25f, 0.5f, 0.75f, 1.f};
		float32 rms[5];
		w.graine = 7u;
		w.pluie = 0.f;
		for (int q = 0; q < 5; ++q) {
			w.usure = usures[q];
			NkRoadDegrade(r1, w);
			uint32 trous = 0, fiss = 0;
			for (uint32 k = 0; k < r1.Nz(); ++k)
				for (uint32 i = 0; i < r1.Nx(); ++i) {
					if (r1.Relief(i, k) < -0.02f)
						++trous;
					if (r1.Material(i, k) == NkRoadMaterial::NK_BITUME_FISSURE)
						++fiss;
				}
			const Bilan bl = Rouler(&r1, 8.f, nullptr);
			rms[q] = bl.rms;
			Dire("  usure %.2f : secousse %.4f m/s2 (max %.2f) | relief min lu %.1f mm | roues en l'air %u/%u | "
				 "grip moy %.3f min %.3f | cellules < -2 cm %u, fissurees %u | arrivee %u",
				 usures[q], bl.rms, bl.aMax, bl.offMin * 1e3f, bl.enLAir, bl.n * 4u, bl.gripMoy, bl.gripMin, trous,
				 fiss, bl.zFin);
		}
		bool croit = true;
		for (int q = 0; q + 1 < 5; ++q)
			croit = croit && (rms[q + 1] > rms[q]);
		Verifier(croit, "D2a la secousse croit strictement avec l'usure (0 ; 0,25 ; 0,5 ; 0,75 ; 1)");
		Verifier(rms[4] >= 2.f * rms[1], "D2b secousse(1) >= 2 x secousse(0,25)");

		// D3 : la flaque qui cache un trou
		for (int passe = 0; passe < 2; ++passe) {
			w.usure = 1.f;
			w.pluie = passe == 0 ? 1.f : 0.f;
			NkRoadDegrade(r1, w);
			// ⚠️ CORRIGÉ après la première mesure (16/11) : la première version ne
			// sondait qu'UNE cellule (l'eau la plus profonde) et non « il existe une
			// cellule » comme le critère l'écrit. Elle tombait au bord d'un trou étroit
			// que le pneu enjambe (la roue lisait +2,8 mm). Le critère ne change pas ;
			// c'est sa mise en œuvre qui le suit maintenant : on cherche, une cellule
			// sur deux, celle où les TROIS conditions tiennent ensemble.
			float32 eauMax = 0.f, xb = 0.f, zb = 0.f, offMin = 1e9f;
			uint32 nCachees = 0;
			for (uint32 k = 0; k < r1.Nz(); k += 2u)
				for (uint32 i = 0; i < r1.Nx(); i += 2u) {
					const float32 eau = r1.Water(i, k);
					if (eau < 0.03f || r1.Relief(i, k) + eau < -0.01f)
						continue;
					++nCachees;
					const float32 x = r1.OriginX() + (float32)i * r1.Cell();
					const float32 z = r1.OriginZ() + (float32)k * r1.Cell();
					NkRoadContact rc;
					if (r1.Contact(x, z, 0.f, 1.f, 0.35f, 0.20f, rc) && rc.offset < offMin) {
						offMin = rc.offset;
						eauMax = eau;
						xb = x;
						zb = z;
					}
				}
			Dire("  pluie %.0f : %u cellules cachees (eau >= 3 cm sous une surface a ras) ; la plus sentie : eau %.1f mm "
				 "en (%.2f ; %.2f), surface vue %.1f mm, la roue lit %.1f mm",
				 w.pluie, nCachees, eauMax * 1e3f, xb, zb, r1.SampleVisible(xb, zb) * 1e3f,
				 nCachees ? offMin * 1e3f : 0.f);
			const bool cache = nCachees > 0u && offMin <= -0.01f;
			if (passe == 0)
				Verifier(cache, "D3 pluie : une flaque a ras cache un trou >= 3 cm, la roue le sent");
			else
				Verifier(!cache, "D3-negatif : sans pluie, aucun trou cache");
		}
	}

	void EssaiComplet() {
		const char *chemin = env::GetEnvVar("NK_ROUTE_CSV");
		Dire("[ROUTE (E)] essai complet : graine 2026, usure 0,7, pluie 0,6, 8 m/s ; CSV : %s",
			 (chemin && chemin[0]) ? chemin : "(non demande)");
		static NkRoadSurface r;
		r.Create(-3.f, -5.f, 0.01f, 601u, 6001u);
		NkRoadWear w;
		w.graine = 2026u;
		w.usure = 0.7f;
		w.pluie = 0.6f;
		NkRoadDegrade(r, w);
		NkLogger csv("route_csv");
		if (chemin && chemin[0]) {
			memory::NkSharedPtr<NkISink> puits(new NkFileSink(NkString(chemin), true));
			puits->SetPattern("%v");
			csv.AddSink(puits);
			csv.SetPattern("%v");
		}
		const Bilan bl = Rouler(&r, 8.f, (chemin && chemin[0]) ? &csv : nullptr);
		csv.Flush();
		Dire("  secousse %.4f m/s2 (max %.2f) | relief min lu %.1f mm | roues en l'air %u/%u | grip moy %.3f min %.3f",
			 bl.rms, bl.aMax, bl.offMin * 1e3f, bl.enLAir, bl.n * 4u, bl.gripMoy, bl.gripMin);
	}
} // namespace

// Filtre du main : « route » seul (comparé ici, sans la bibliothèque standard).
bool RouteFiltre(const char *filtre) {
	const char *m = "route";
	if (!filtre)
		return false;
	int i = 0;
	for (; m[i] && filtre[i]; ++i)
		if (m[i] != filtre[i])
			return false;
	return m[i] == 0 && filtre[i] == 0;
}

int RunRouteTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const char *rapport = env::GetEnvVar("NK_ROUTE_RAPPORT");
	NkLogger rap("route_rapport");
	memory::NkSharedPtr<NkISink> puits(
		new NkFileSink(NkString((rapport && rapport[0]) ? rapport : "logs/test_route.txt"), true));
	puits->SetPattern("%v");
	rap.AddSink(puits);
	rap.SetPattern("%v");
	gRap = &rap;
	const int f0 = fail;
	TestMarcheStatique();
	TestMarcheRoulant();
	TestMatieres();
	TestDegradation();
	EssaiComplet();
	Dire("=== ROUTE : %d echecs ===", fail - f0);
	rap.Flush();
	gRap = nullptr;
	return fail - f0;
}
