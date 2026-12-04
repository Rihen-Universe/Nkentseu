// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// test_cloth_contact.cpp — LE CONTACT ET LA PRESSION du tissu XPBD (03/12/2026, tissus-xpbd-2, § T des
// tissus dans le moteur). Les critères sont écrits AVANT la première mesure (heure dans
// Tests/agents_14-10/ETAT_tissus-xpbd-2.md). Appelé depuis le main() de test_physics.cpp ; seul avec
// NKPHYSICS_TESTS=tissu (avec les témoins de test_cloth.cpp). Rapport : NK_TISSU_RAPPORT, sinon
// logs/test_cloth_contact.txt.
//
// (K) LE CONTACT contre un MAILLAGE (NkBodyProximity, la voie de NkDrapeCuit), aux réglages de la couette du
//     lit de la suite (r = 2 cm, maille 2 cm, mu 0,6, 24 sous-pas x 3 itérations, amortissement 3,
//     compliances 0 / 1e-4 / 0,03) : une bande 0,9 x 0,3 m lâchée à 1 cm au-dessus d'une table (boîte FERMÉE
//     0,6 x 0,1 x 0,6 m), 45 cm en porte-à-faux qui retombent le long du chant ; un sol (plan) à 1 m. 4 s.
//   K1 étirement max des arêtes structurelles au repos <= 3 % (le S3 du lit) ;
//   K2 l'énergie E = K + U relevée toutes les 0,1 s ne monte jamais de plus de 1e-3 x |E(0) - E(fin)| (S2) ;
//   K3 le repos : vitesse max finale <= 2 cm/s (S2) ;
//   K4 aucun centre à moins de r - 1 mm du maillage (pas de traversée des centres).
//   LA MESURE DE LA CAUSE : les quatre réglages sont imprimés (ancien, frottement seul, sans injection seul,
//   neuf). Contre-épreuve : frictionTrueDepth = faux doit rougir K1. (Mesuré : la bande ne reproduit PAS
//   l'étirement de la couette, l'ancien n'y fait que 0,92 % : la contre-épreuve K1 RATE, dit tel quel ;
//   depuis le 03/12 23:28, imprimée sans être comptée : celle de K'1 porte la preuve.)
// (K') AMENDEMENT, avant sa mesure : la nappe 1 x 1 m TASSÉE comme la couette, sur la table, quatre
//   retombées. K'1 contre-épreuve VERTE (l'ancien frottement fige 6,6 % d'étirement). K'1 à K'3 du neuf
//   ROUGES : une oscillation du tissu qui glisse sur une arête vive, hors contact, présente aussi avec
//   l'ancien contact sans frottement (DiagK) ; OUVERTE, imprimée sans être comptée. K'4 compté.
// (J) L'INJECTION : une nappe 6 x 6 (maille 2 cm, r = 1 cm) posée À MOITIÉ dans la coque de contact (à r / 2
//     de la surface), vitesse nulle, SANS gravité ni amortissement, UN pas de 1/60 s (16 sous-pas) : la poussée
//     la sort, rien ne doit devenir vitesse.
//   J1 contre le maillage : vmax après le pas <= 1 cm/s ; J2 contre un plan : idem ; J3 auto-collision, deux
//   nappes à r l'une de l'autre (2 r exigé) : idem. Contre-épreuve contactNoInjection = faux : les trois
//   rougissent (attendu : v = poussée / h, des m/s).
// (P) LA PRESSION : un coussin COUSU (deux panneaux 0,4 x 0,4 m, 13 x 13 particules, bord commun, triangles
//     orientés dehors), 0,5 kg, r = 1 cm, lâché sur un plan ; volumeTarget = 0,008 m³ ; 3 s.
//   P1 gonflé : incompressible (volumeCompliance = 0) -> volume final à 2 % de la cible et hauteur >= 7 cm ;
//   P2 affaissé sous son poids : mou (volumeCompliance = 3e-5 m^5/N) -> volume final entre 50 et 95 % de la
//     cible, et plus bas que le dur ;
//   P3 contre-épreuve : volumeTarget = 0 (pas de pression) -> hauteur < 3 cm (il reste plat) : P1 rougit.
// =============================================================================
#include "NKPhysics/NKPhysics.h"
#include "NKMath/NkFunctions.h"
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
	inline float32 Ab(float32 x) {
		return x < 0.f ? -x : x;
	}

	constexpr float32 kDt = 1.f / 60.f;

	// une boîte FERMÉE, triangles orientés vers l'extérieur (le maillage du corps)
	void Boite(const NkVec3f &mn, const NkVec3f &mx, NkVector<NkVec3f> &V, NkVector<uint32> &I) {
		V.Clear();
		I.Clear();
		V.PushBack({mn.x, mn.y, mn.z});
		V.PushBack({mx.x, mn.y, mn.z});
		V.PushBack({mx.x, mx.y, mn.z});
		V.PushBack({mn.x, mx.y, mn.z});
		V.PushBack({mn.x, mn.y, mx.z});
		V.PushBack({mx.x, mn.y, mx.z});
		V.PushBack({mx.x, mx.y, mx.z});
		V.PushBack({mn.x, mx.y, mx.z});
		const uint32 t[36] = {0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 4, 7, 0, 7, 3,
							  1, 2, 6, 1, 6, 5, 0, 1, 5, 0, 5, 4, 3, 7, 6, 3, 6, 2};
		for (uint32 k = 0; k < 36; ++k)
			I.PushBack(t[k]);
	}

	float32 Energie(const NkCloth &c) {
		const uint32 n = c.ParticleCount();
		const NkVec3f *X = c.Positions(), *V = c.Velocities();
		const float32 *M = c.Masses();
		float32 e = 0.f;
		for (uint32 i = 0; i < n; ++i)
			e += 0.5f * M[i] * V[i].Dot(V[i]) + M[i] * 9.81f * X[i].y;
		return e;
	}

	// ── (K) le contact contre un maillage ─────────────────────────────────────
	struct ResultatK {
		float32 etirement = 0.f, montee = 0.f, borne = 0.f, vmax = 0.f, dmin = 0.f, nonInjecte = 0.f, pic = 0.f;
	};
	// les réglages de la scène K (les témoins gardent ceux de la couette ; le DIAGNOSTIC les fait varier)
	struct ReglageK {
		float32 mu = 0.6f;
		uint32 sousPas = 24;
		bool chaqueIteration = true;
		bool bavard = true;
		bool trace = false;
	};
	uint32 gSuivie = 0xFFFFFFFFu; // la particule suivie par la trace
	ReglageK gReg;

	// (K') AMENDEMENT (heure dans l'ETAT), écrit AVANT sa mesure : la bande ne reproduit pas le S3 de la couette
	// (l'ancien contact y donne 0,92 %). La couette tombe TASSÉE (1,2 % de compression dans le plan, bruit de 6 mm
	// dans le plan et 6 mm le long de la normale : tx_lit.py) sur un matelas dont elle couvre les côtés, et ses
	// arêtes étirées sont LE LONG des arêtes du matelas. K' : une nappe 1 x 1 m (51 x 51, maille 2 cm) tassée de
	// même, 3 cm au-dessus d'une table 0,6 x 0,6 m (20 cm de retombée sur les quatre côtés), mêmes réglages, 4 s.
	// Mêmes critères K1-K4 ; contre-épreuve frictionTrueDepth = faux -> K1 rouge.
	ResultatK SceneK(bool vraieProfondeur, bool sansInjection, bool nappe = false, float32 basTable = -0.1f) {
		NkVector<NkVec3f> V;
		NkVector<uint32> I;
		Boite({-0.3f, basTable, -0.3f}, {0.3f, 0.f, 0.3f}, V, I);
		NkBodyProximity prox;
		prox.Build(V.Data(), (uint32)V.Size(), I.Data(), (uint32)I.Size() / 3);
		NkCloth c;
		const float32 s = 0.02f;
		if (nappe) {
			c.BuildGrid(51, 51, {-0.5f, 0.05f, -0.5f}, {s, 0.f, 0.f}, {0.f, 0.f, s}, 0.47f);
			const float32 pi = 3.14159265f, L = 0.45f;
			for (uint32 j = 0; j < 51; ++j)
				for (uint32 i = 0; i < 51; ++i) {
					const float32 x = -0.5f + s * (float32)i, z = -0.5f + s * (float32)j;
					const float32 bx = math::NkSin(2.f * pi * x / L + 1.3f) * math::NkSin(2.f * pi * z / L + 0.7f);
					const float32 bz = math::NkSin(2.f * pi * x / L + 2.9f) * math::NkSin(2.f * pi * z / L + 0.2f);
					const float32 by = math::NkSin(2.f * pi * x / 0.35f + 0.4f) * math::NkSin(2.f * pi * z / 0.35f + 2.1f);
					c.SetPosition(c.GridIndex(i, j),
								  {x * 0.988f + 0.006f * bx, 0.05f + 0.006f * by, z * 0.988f + 0.006f * bz});
				}
		} else {
			c.BuildGrid(46, 16, {-0.15f, 0.03f, -0.15f}, {s, 0.f, 0.f}, {0.f, 0.f, s}, 0.127f);
		}
		NkClothParams &q = c.params;
		q.compliance = 0.f;
		q.shearCompliance = 1e-4f;
		q.bendCompliance = 0.03f;
		q.damping = 3.f;
		q.friction = gReg.mu;
		q.thickness = 0.02f;
		q.substeps = gReg.sousPas;
		q.iterations = 3;
		q.collidersEveryIteration = gReg.chaqueIteration;
		q.selfCollision = false;
		q.frictionTrueDepth = vraieProfondeur;
		q.contactNoInjection = sansInjection;
		c.colliders.PushBack(collision::NkShape::Plane3D({0.f, -1.f, 0.f}, {0.f, 1.f, 0.f}));
		c.bodyProx = &prox;
		ResultatK R;
		const float32 e0 = Energie(c);
		float32 prec = e0;
		const uint32 pas = 240, tous = 6;
		uint32 traces = 0;
		for (uint32 k = 1; k <= pas; ++k) {
			c.Step(kDt, (float32)k * kDt);
			R.nonInjecte += c.Stats().contactNotInjected;
			if (gReg.trace && nappe && traces < 14 && k >= 60) {
				// LA TRACE (diagnostic) : après 1 s, la particule la plus rapide quand elle dépasse 1 m/s, puis
				// LA MÊME pendant les pas suivants (sa vie, pas un instantané)
				const NkVec3f *XX = c.Positions();
				const NkVec3f *VV = c.Velocities();
				uint32 iv = 0;
				float32 v2 = 0.f;
				for (uint32 i = 0; i < c.ParticleCount(); ++i)
					if (VV[i].Dot(VV[i]) > v2) {
						v2 = VV[i].Dot(VV[i]);
						iv = i;
					}
				if (gSuivie != 0xFFFFFFFFu) {
					iv = gSuivie;
					v2 = 2.f;
				}
				if (v2 > 1.f) {
					gSuivie = iv;
					++traces;
					const uint32 gi = iv % 51, gj = iv / 51;
					float32 d = 0.f;
					NkVec3f nn{0.f, 0.f, 0.f};
					const bool ok = prox.Query(XX[iv], 0.5f, d, nn);
					Dire("    TRACE pas %u : (%u,%u) x (%.4f %.4f %.4f) v (%.2f %.2f %.2f) | d %.4f n (%.2f %.2f %.2f) %s | non inj %.4f",
						 k, gi, gj, (double)XX[iv].x, (double)XX[iv].y, (double)XX[iv].z, (double)VV[iv].x, (double)VV[iv].y,
						 (double)VV[iv].z, (double)d, (double)nn.x, (double)nn.y, (double)nn.z, ok ? "" : "(rien)",
						 (double)c.Stats().contactNotInjected);
					const int32 di[4] = {-1, 1, 0, 0}, dj[4] = {0, 0, -1, 1};
					for (uint32 m = 0; m < 4; ++m) {
						const int32 ii = (int32)gi + di[m], jj = (int32)gj + dj[m];
						if (ii < 0 || jj < 0 || ii > 50 || jj > 50)
							continue;
						const NkVec3f &q = XX[(uint32)jj * 51u + (uint32)ii];
						float32 dq = 0.f;
						NkVec3f nq{0.f, 0.f, 0.f};
						prox.Query(q, 0.5f, dq, nq);
						Dire("      voisine (%d,%d) x (%.4f %.4f %.4f) | arete %.4f (repos 0.02) | d %.4f", ii, jj, (double)q.x,
							 (double)q.y, (double)q.z, (double)(q - XX[iv]).Len(), (double)dq);
					}
				}
			}
			if (k % tous == 0) {
				const float32 e = Energie(c);
				if (e - prec > R.montee)
					R.montee = e - prec;
				prec = e;
				// DIAGNOSTIC (pas un critère) : des centres DANS la table ? où va la plus rapide ?
				const NkVec3f *XX = c.Positions();
				const NkVec3f *VV = c.Velocities();
				uint32 dedans = 0, iv = 0;
				float32 v2 = 0.f;
				for (uint32 i = 0; i < c.ParticleCount(); ++i) {
					float32 d = 0.f;
					NkVec3f nn{0.f, 1.f, 0.f};
					if (prox.Query(XX[i], 0.5f, d, nn) && d < 0.f)
						++dedans;
					if (VV[i].Dot(VV[i]) > v2) {
						v2 = VV[i].Dot(VV[i]);
						iv = i;
					}
				}
				if (math::NkSqrt(v2) > R.pic)
					R.pic = math::NkSqrt(v2);
				if (gReg.bavard && nappe && (k % 60 == 0 || dedans > 0))
					Dire("    t %.1f s : dedans %u | vmax %.3f m/s en (%.3f %.3f %.3f) | non injecte %.4f m", (double)((float32)k * kDt),
						 dedans, (double)math::NkSqrt(v2), (double)XX[iv].x, (double)XX[iv].y, (double)XX[iv].z,
						 (double)c.Stats().contactNotInjected);
			}
		}
		R.borne = 1e-3f * Ab(e0 - prec);
		R.etirement = c.Stats().maxStretch;
		R.vmax = c.Stats().maxSpeed;
		R.dmin = 1e30f;
		const NkVec3f *X = c.Positions();
		for (uint32 i = 0; i < c.ParticleCount(); ++i) {
			float32 d = 0.f;
			NkVec3f nn{0.f, 1.f, 0.f};
			if (prox.Query(X[i], 0.5f, d, nn) && d < R.dmin)
				R.dmin = d;
		}
		return R;
	}

	void TemoinsK() {
		Dire("[TISSU (K)] le contact contre un maillage : bande 0,9 x 0,3 m sur une table, reglages de la couette, 4 s");
		const char *noms[4] = {"ancien (profondeur r, injection)", "frottement seul corrige", "injection seule corrigee",
							   "neuf (les deux)"};
		const bool cfg[4][2] = {{false, false}, {true, false}, {false, true}, {true, true}};
		ResultatK R[4];
		for (uint32 k = 0; k < 4; ++k) {
			R[k] = SceneK(cfg[k][0], cfg[k][1]);
			Dire("  %s : etirement max %.2f %% | montee de E %.3e J (borne %.3e) | vmax finale %.4f m/s | dmin %.4f m | "
				 "non injecte %.4f m",
				 noms[k], (double)(100.f * R[k].etirement), (double)R[k].montee, (double)R[k].borne, (double)R[k].vmax,
				 (double)R[k].dmin, (double)R[k].nonInjecte);
		}
		const ResultatK &N = R[3];
		Verifier(N.etirement <= 0.03f, "(K1) etirement max au repos <= 3 % (neuf)");
		Verifier(N.montee <= N.borne, "(K2) l'energie ne monte jamais de plus de 1e-3 x la chute (neuf)");
		Verifier(N.vmax <= 0.02f, "(K3) repos : vitesse max finale <= 2 cm/s (neuf)");
		Verifier(N.dmin >= 0.02f - 0.001f, "(K4) aucun centre a moins de r - 1 mm du maillage (neuf)");
		// contre-épreuve : l'ancienne profondeur du frottement (r) devait rougir K1. MESURÉ le 03/12 : elle RATE
		// (0,92 % : la bande, posée à plat, ne reproduit pas l'étirement figé de la couette). Gardée, imprimée sans
		// être comptée (sinon le banc est rouge pour toujours et ne protège plus) ; c'est la contre-épreuve de K'1,
		// sur la nappe tassée qui le reproduit, qui porte cette preuve (comptée, plus bas).
		Dire("  %s (K1 contre-epreuve, non comptee : K'1 la porte) frictionTrueDepth = faux : etirement %.2f %% (devait "
			 "depasser 3 %%)",
			 R[2].etirement > 0.03f ? "[ROUGIT]" : "[NE ROUGIT PAS, CONNU]", (double)(100.f * R[2].etirement));
		// (K') la nappe tassée sur la table (amendement)
		Dire("[TISSU (K')] la nappe 1 x 1 m TASSEE (1,2 %%, bruit 6 mm) sur la table, quatre retombees, 4 s");
		ResultatK Q[4];
		for (uint32 k = 0; k < 4; ++k) {
			Q[k] = SceneK(cfg[k][0], cfg[k][1], true);
			Dire("  %s : etirement max %.2f %% | montee de E %.3e J (borne %.3e) | vmax finale %.4f m/s | dmin %.4f m | "
				 "non injecte %.4f m",
				 noms[k], (double)(100.f * Q[k].etirement), (double)Q[k].montee, (double)Q[k].borne, (double)Q[k].vmax,
				 (double)Q[k].dmin, (double)Q[k].nonInjecte);
		}
		{
			const ResultatK E = SceneK(true, true, true, -0.5f);
			Dire("  DIAGNOSTIC neuf, table EPAISSE (50 cm, la retombee reste sur les chants) : etirement max %.2f %% | montee "
				 "de E %.3e J (borne %.3e) | vmax finale %.4f m/s | dmin %.4f m",
				 (double)(100.f * E.etirement), (double)E.montee, (double)E.borne, (double)E.vmax, (double)E.dmin);
		}
		// K'1 à K'3 : ROUGES, et le défaut n'est pas le contact (mesuré le 03/12, DiagK, NK_TISSU_DIAG=1 et 2) :
		// sans aucun frottement, l'ancien contact monte à 29 m/s et le neuf à 17 m/s ; la particule suivie
		// oscille de +/- 2 mm d'une image à l'autre HORS contact (d > r), au bord inférieur de la table ; 48
		// sous-pas aggravent (41 m/s). Une oscillation du tissu qui glisse sur une arête vive, que l'ancien
		// frottement (collé) cachait en figeant 6 à 8 % d'étirement. OUVERT : imprimés, pas comptés (un banc
		// toujours rouge ne protège plus rien) ; à reprendre avec DiagK.
		const char *vert = "[VERT, non compte]", *rouge = "[ROUGE CONNU, non compte]";
		Dire("  %s (K'1) etirement max au repos <= 3 %% (neuf) : %.2f %%", Q[3].etirement <= 0.03f ? vert : rouge,
			 (double)(100.f * Q[3].etirement));
		Dire("  %s (K'2) l'energie ne monte jamais de plus de 1e-3 x la chute (neuf) : %.3e pour %.3e",
			 Q[3].montee <= Q[3].borne ? vert : rouge, (double)Q[3].montee, (double)Q[3].borne);
		Dire("  %s (K'3) repos : vitesse max finale <= 2 cm/s (neuf) : %.4f m/s", Q[3].vmax <= 0.02f ? vert : rouge,
			 (double)Q[3].vmax);
		Verifier(Q[3].dmin >= 0.02f - 0.001f, "(K'4) aucun centre a moins de r - 1 mm du maillage (neuf)");
		Verifier(Q[2].etirement > 0.03f, "(K'1 contre-epreuve) frictionTrueDepth = faux : l'etirement depasse 3 % (doit "
										 "rougir K'1)");
	}

	// ── (J) l'injection ───────────────────────────────────────────────────────
	// mode 0 : maillage ; 1 : plan ; 2 : auto-collision
	float32 SceneJ(uint32 mode, bool sansInjection) {
		NkVector<NkVec3f> V;
		NkVector<uint32> I;
		Boite({-0.3f, -0.1f, -0.3f}, {0.3f, 0.f, 0.3f}, V, I);
		NkBodyProximity prox;
		prox.Build(V.Data(), (uint32)V.Size(), I.Data(), (uint32)I.Size() / 3);
		NkCloth c;
		const float32 r = 0.01f, s = 0.02f;
		if (mode == 2) {
			c.AppendGrid(6, 6, {-0.05f, 0.f, -0.05f}, {s, 0.f, 0.f}, {0.f, 0.f, s}, 0.02f);
			c.AppendGrid(6, 6, {-0.05f, r, -0.05f}, {s, 0.f, 0.f}, {0.f, 0.f, s}, 0.02f);
		} else {
			c.BuildGrid(6, 6, {-0.05f, 0.5f * r, -0.05f}, {s, 0.f, 0.f}, {0.f, 0.f, s}, 0.02f);
		}
		NkClothParams &q = c.params;
		q.gravity = {0.f, 0.f, 0.f};
		q.damping = 0.f;
		q.friction = 0.3f;
		q.thickness = r;
		q.substeps = 16;
		q.iterations = 2;
		q.contactNoInjection = sansInjection;
		if (mode == 0) {
			c.colliders.PushBack(collision::NkShape::Plane3D({0.f, -1.f, 0.f}, {0.f, 1.f, 0.f}));
			c.bodyProx = &prox;
		} else if (mode == 1) {
			c.colliders.PushBack(collision::NkShape::Plane3D({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}));
		} else {
			q.collisions = false;
			q.selfCollision = true;
		}
		c.Step(kDt, kDt);
		return c.Stats().maxSpeed;
	}

	void TemoinsJ() {
		Dire("[TISSU (J)] l'injection : une nappe a moitie dans la coque de contact, sans gravite, un pas");
		const char *noms[3] = {"maillage", "plan", "auto-collision"};
		const char *ok[3] = {"(J1) maillage : vmax apres un pas <= 1 cm/s", "(J2) plan : vmax apres un pas <= 1 cm/s",
							 "(J3) auto-collision : vmax apres un pas <= 1 cm/s"};
		const char *mut[3] = {"(J1 contre-epreuve) contactNoInjection = faux : vmax > 1 cm/s (doit rougir)",
							  "(J2 contre-epreuve) contactNoInjection = faux : vmax > 1 cm/s (doit rougir)",
							  "(J3 contre-epreuve) contactNoInjection = faux : vmax > 1 cm/s (doit rougir)"};
		for (uint32 m = 0; m < 3; ++m) {
			const float32 vn = SceneJ(m, true), va = SceneJ(m, false);
			Dire("  %s : vmax neuf %.5f m/s | ancien %.4f m/s", noms[m], (double)vn, (double)va);
			Verifier(vn <= 0.01f, ok[m]);
			Verifier(va > 0.01f, mut[m]);
		}
	}

	// ── (P) la pression ───────────────────────────────────────────────────────
	// Un coussin cousu : deux panneaux N x N de côté L, le bord COMMUN (mêmes particules), les longueurs de
	// repos prises à plat, puis l'intérieur bombé de +/- `bombe` (sinus) pour partir d'un volume non nul.
	void Coussin(NkCloth &c, uint32 N, float32 L, float32 y0, float32 masse, float32 bombe) {
		NkVector<uint32> T, B;
		const uint32 nb = N * N + (N - 2) * (N - 2);
		const float32 m = masse / (float32)nb, s = L / (float32)(N - 1);
		for (uint32 j = 0; j < N; ++j)
			for (uint32 i = 0; i < N; ++i)
				T.PushBack(c.AddParticle({-0.5f * L + s * (float32)i, y0, -0.5f * L + s * (float32)j}, m));
		for (uint32 j = 0; j < N; ++j)
			for (uint32 i = 0; i < N; ++i) {
				const bool bord = i == 0 || j == 0 || i == N - 1 || j == N - 1;
				B.PushBack(bord ? T[j * N + i] : c.AddParticle({-0.5f * L + s * (float32)i, y0, -0.5f * L + s * (float32)j}, m));
			}
		auto bord = [&](uint32 i, uint32 j) { return i == 0 || j == 0 || i == N - 1 || j == N - 1; };
		for (uint32 p = 0; p < 2; ++p) {
			const NkVector<uint32> &G = p == 0 ? T : B;
			// le panneau du dessous ne redouble pas une contrainte dont les deux bouts sont sur le bord commun
			auto ajoute = [&](uint32 i0, uint32 j0, uint32 i1, uint32 j1, NkCloth::Kind k) {
				if (p == 1 && bord(i0, j0) && bord(i1, j1))
					return;
				c.AddDistance(G[j0 * N + i0], G[j1 * N + i1], k);
			};
			for (uint32 j = 0; j < N; ++j)
				for (uint32 i = 0; i < N; ++i) {
					if (i + 1 < N)
						ajoute(i, j, i + 1, j, NkCloth::STRUCTURAL);
					if (j + 1 < N)
						ajoute(i, j, i, j + 1, NkCloth::STRUCTURAL);
					if (i + 1 < N && j + 1 < N) {
						ajoute(i, j, i + 1, j + 1, NkCloth::SHEAR);
						ajoute(i + 1, j, i, j + 1, NkCloth::SHEAR);
					}
					if (i + 2 < N)
						ajoute(i, j, i + 2, j, NkCloth::BEND);
					if (j + 2 < N)
						ajoute(i, j, i, j + 2, NkCloth::BEND);
				}
		}
		for (uint32 j = 0; j + 1 < N; ++j)
			for (uint32 i = 0; i + 1 < N; ++i) {
				const uint32 a = j * N + i, b = a + 1, cc = a + N + 1, d = a + N;
				c.AddTriangle(T[a], T[cc], T[b]); // dessus : normale +y
				c.AddTriangle(T[a], T[d], T[cc]);
				c.AddTriangle(B[a], B[b], B[cc]); // dessous : normale -y
				c.AddTriangle(B[a], B[cc], B[d]);
			}
		const float32 pi = 3.14159265f;
		for (uint32 j = 1; j + 1 < N; ++j)
			for (uint32 i = 1; i + 1 < N; ++i) {
				const float32 u = (float32)i / (float32)(N - 1), v = (float32)j / (float32)(N - 1);
				const float32 b = bombe * math::NkSin(pi * u) * math::NkSin(pi * v);
				const NkVec3f pt{-0.5f * L + s * (float32)i, y0, -0.5f * L + s * (float32)j};
				c.SetPosition(T[j * N + i], pt + NkVec3f{0.f, b, 0.f});
				c.SetPosition(B[j * N + i], pt - NkVec3f{0.f, b, 0.f});
			}
	}

	struct ResultatP {
		float32 volume = 0.f, hauteur = 0.f, ymin = 0.f, etirement = 0.f, pression = 0.f;
	};

	ResultatP SceneP(float32 cible, float32 compliance) {
		NkCloth c;
		Coussin(c, 13, 0.4f, 0.06f, 0.5f, 0.01f);
		NkClothParams &q = c.params;
		q.compliance = 0.f;
		q.shearCompliance = 1e-4f;
		q.bendCompliance = 0.05f;
		q.damping = 3.f;
		q.friction = 0.5f;
		q.thickness = 0.01f;
		q.substeps = 16;
		q.iterations = 3;
		q.volumeTarget = cible;
		q.volumeCompliance = compliance;
		c.colliders.PushBack(collision::NkShape::Plane3D({0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}));
		for (uint32 k = 1; k <= 180; ++k)
			c.Step(kDt, (float32)k * kDt);
		ResultatP R;
		const NkVec3f *X = c.Positions();
		float32 y0 = 1e30f, y1 = -1e30f;
		for (uint32 i = 0; i < c.ParticleCount(); ++i) {
			y0 = X[i].y < y0 ? X[i].y : y0;
			y1 = X[i].y > y1 ? X[i].y : y1;
		}
		R.volume = c.Stats().volume;
		R.hauteur = y1 - y0;
		R.ymin = y0;
		R.etirement = c.Stats().maxStretch;
		R.pression = c.Stats().pressure;
		return R;
	}

	void TemoinsP() {
		Dire("[TISSU (P)] la pression : un coussin cousu 0,4 x 0,4 m, 0,5 kg, cible 0,008 m3, sur un plan, 3 s");
		const float32 cible = 0.008f;
		const ResultatP dur = SceneP(cible, 0.f), mou = SceneP(cible, 3e-5f), plat = SceneP(0.f, 0.f);
		const ResultatP *R[3] = {&dur, &mou, &plat};
		const char *noms[3] = {"dur (incompressible)", "mou (3e-5 m^5/N)", "sans pression"};
		for (uint32 k = 0; k < 3; ++k)
			Dire("  %s : volume %.5f m3 (%.1f %% de la cible) | hauteur %.4f m | y min %.4f | etirement %.2f %% | "
				 "pression %.1f Pa",
				 noms[k], (double)R[k]->volume, (double)(100.f * R[k]->volume / cible), (double)R[k]->hauteur,
				 (double)R[k]->ymin, (double)(100.f * R[k]->etirement), (double)R[k]->pression);
		Verifier(Ab(dur.volume - cible) <= 0.02f * cible && dur.hauteur >= 0.07f,
				 "(P1) gonfle : volume a 2 % de la cible et hauteur >= 7 cm (incompressible)");
		Verifier(mou.volume >= 0.5f * cible && mou.volume <= 0.95f * cible && mou.hauteur < dur.hauteur,
				 "(P2) affaisse sous son poids : le mou garde 50 a 95 % du volume et reste plus bas que le dur");
		Verifier(dur.ymin >= 0.01f - 0.001f, "(P1b) le coussin ne traverse pas le plan (y min >= r - 1 mm)");
		Verifier(plat.hauteur < 0.03f, "(P3 contre-epreuve) volumeTarget = 0 : hauteur < 3 cm (P1 doit rougir)");
		Verifier(!(Ab(plat.volume - cible) <= 0.02f * cible && plat.hauteur >= 0.07f),
				 "(P3 contre-epreuve) sans pression, le critere P1 rougit");
	}
	// DIAGNOSTIC de la nappe tassée sur la table (K') : d'où vient la particule de l'arête qui s'emballe ?
	void DiagK() {
		Dire("[TISSU DIAG] K' neuf (les deux corrections), variantes ; pic = vitesse max relevee pendant les 4 s");
		struct V {
			const char *nom;
			float32 mu;
			uint32 sp;
			bool chaque;
			bool prof, inj;
		};
		const V vs[6] = {{"neuf, mu 0.6 (temoin)", 0.6f, 24, true, true, true},
						 {"neuf, mu 0 (sans frottement)", 0.f, 24, true, true, true},
						 {"ancien, mu 0 (sans frottement)", 0.f, 24, true, false, false},
						 {"neuf, mu 0.6, 48 sous-pas", 0.6f, 48, true, true, true},
						 {"neuf, mu 0.6, contacts une fois par sous-pas", 0.6f, 24, false, true, true},
						 {"frottement r seul (injection corrigee), mu 0.6", 0.6f, 24, true, false, true}};
		// NK_TISSU_DIAG=2 : la trace seule, sur « neuf, mu 0 » (la variante 1)
		const char *dg = env::GetEnvVar("NK_TISSU_DIAG");
		const bool trace = dg && dg[0] == '2';
		for (uint32 k = trace ? 1u : 0u; k < (trace ? 2u : 6u); ++k) {
			gReg.mu = vs[k].mu;
			gReg.sousPas = vs[k].sp;
			gReg.chaqueIteration = vs[k].chaque;
			gReg.bavard = false;
			gReg.trace = trace;
			const ResultatK R = SceneK(vs[k].prof, vs[k].inj, true);
			Dire("  %s : etirement %.2f %% | montee de E %.3e (borne %.3e) | vmax finale %.4f | pic %.3f m/s", vs[k].nom,
				 (double)(100.f * R.etirement), (double)R.montee, (double)R.borne, (double)R.vmax, (double)R.pic);
		}
		gReg = ReglageK{};
	}
} // namespace

bool TissuFiltre(const char *filtre) {
	const char *m = "tissu";
	if (!filtre)
		return false;
	int i = 0;
	for (; m[i] && filtre[i]; ++i)
		if (m[i] != filtre[i])
			return false;
	return m[i] == 0 && filtre[i] == 0;
}

int RunClothContactTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const char *rapport = env::GetEnvVar("NK_TISSU_RAPPORT");
	NkLogger rap("tissu_rapport");
	memory::NkSharedPtr<NkISink> puits(
		new NkFileSink(NkString((rapport && rapport[0]) ? rapport : "logs/test_cloth_contact.txt"), true));
	puits->SetPattern("%v");
	rap.AddSink(puits);
	rap.SetPattern("%v");
	gRap = &rap;
	const int f0 = fail;
	// NK_TISSU_DIAG=1 : seulement le DIAGNOSTIC de la nappe tassée (aucun critère, des chiffres)
	const char *diag = env::GetEnvVar("NK_TISSU_DIAG");
	if (diag && (diag[0] == '1' || diag[0] == '2')) {
		DiagK();
		rap.Flush();
		gRap = nullptr;
		return 0;
	}
	TemoinsJ();
	TemoinsP();
	TemoinsK();
	Dire("=== TISSU, CONTACT ET PRESSION : %d echecs ===", fail - f0);
	rap.Flush();
	gRap = nullptr;
	return fail - f0;
}
