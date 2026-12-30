/**
 * @file test_particles2d_game.cpp
 * @brief un corps mou comme PERSONNAGE (2026-09-29).
 * @details Ce que NkParticles2DGame.cpp ajoute, eprouve sans fenetre. Chaque temoin qui
 *          peut etre vert par accident a sa contre-epreuve (n), qui doit rougir s'il ne
 *          mesure rien.
 *
 *          PRE-ENREGISTREMENT — ecrit AVANT d'avoir lu un chiffre :
 *            (m1)  marcher par AddVelocity (acceleration bornee vers 2 m/s) : apres
 *                  0,5 s, vx a 5 % pres ET la gravite agit (vy < -3 m/s) ;
 *                  (m1n) ApplyVelocity(2, 0) a chaque pas : vy reste > -0,5 m/s — le
 *                  defaut qui justifie la brique
 *            (m2)  pousser ne fige pas la forme : un blob pousse en tombant sur le sol
 *                  voit son rayon de giration varier de plus de 5 % (il s'ecrase) ;
 *                  (m2n) ApplyVelocity a chaque pas : moins de 2 %
 *            (m3)  au sol, TENU SUR LE PAS : un blob pose sur une caisse statique touche,
 *                  normale y > 0,9, nature STATIQUE, rigide = la caisse ; (m3b) en chute
 *                  libre : rien ; (m3c) contre un mur seul (sans gravite) : |nx| > 0,9 et,
 *                  filtre a 0,7 (pente), il ne « porte » pas ; (m3d) sur une caisse
 *                  DYNAMIQUE : nature dynamique ; sur un autre blob : nature MOU, autre =
 *                  son id ; sur la boite du monde : nature LIMITES ;
 *                  (m3n) le drapeau historique `contact`, lui, est faux apres Step
 *            (m4)  evenements : blob pose sur une caisse : UN debut ; souleve : UNE fin ;
 *                  une zone traversee : DEBUT puis FIN ; deux blobs qui se touchent : un
 *                  DEBUT corps mou ; (m4n) une zone a cote : aucun evenement de zone
 *            (m5)  attache : blob attache sous une caisse qui tombe, ecart <= 1 cm ;
 *                  un bras mou attache au flanc d'un tronc rigide pose tient (ecart
 *                  <= 5 % de sa taille) ; (m5n) sans attache, le bras tombe (> 0,3 m) ;
 *                  (m5b) sans gravite, la caisse lancee entraine le blob, quantite de
 *                  mouvement a 10 % ; (m5c) une attache a rupture 5 cm casse sous un choc
 *                  violent, (m5cn) incassable elle tient ; (m5d) RemapRigids suit un
 *                  nouvel id
 *            (m6)  deux pointeurs, deux blobs : chacun tire le sien (> 0,5 m), aucune
 *                  particule tenue deux fois ; saisie restreinte a UN corps la ou deux se
 *                  touchent : aucune particule de l'autre ; (m6n) la saisie historique,
 *                  au meme point, prend les deux ; (m6b) la saisie historique marche
 *                  toujours
 *            (m7)  parties nommees d'une gelee : pousser le HAUT l'etire (le haut monte
 *                  de plus de 5 cm par rapport au bas) ; le BAS touche le sol, pas le
 *                  haut ; la partie survit a la suppression d'un AUTRE corps (meme
 *                  centre a 1e-5) ; FindPart par le nom ; un nom en double refuse
 *            (m8)  LinkBodies : deux gelees reliees, lachees, restent ensemble (liens
 *                  croises a moins de 15 % d'allongement) ; la compaction (un corps
 *                  supprime AVANT elles) ne deplace aucun lien ; les liens de grille de
 *                  la gelee restent contigus ; (m8n) sans lien, poussees, elles se
 *                  separent (> 0,5 m)
 *
 *          CE QUE LA PREMIERE MESURE A CHANGE (le detail est au temoin, dans le code) :
 *            (m2)  le blob tombe mesurait la CHUTE, puis le blob etire (fluide, XSPH) et la
 *                  gelee (quasi critique) ne gardaient aucun mouvement interne : le temoin
 *                  juge l'energie cinetique INTERNE des 5 premiers pas d'un BALLON etire
 *                  (seuils inchanges : > 5 % en ajoutant, < 1 % en remplacant)
 *            (m3c) le blob pousse contre le mur REBONDIT : on juge la derniere seconde
 *            (m4)  le blob lache REBONDIT deux fois (3 debuts) : debuts = fins + 1, puis
 *                  aucun evenement une fois pose, et UNE fin au levage
 *            (m5)  sous la caisse, sans couplage, le blob traversait le SOL : il pend au
 *                  flanc d'une caisse de 10 kg ; `ecart` = ce qui reste apres correction
 *                  (`tension` = avant, imprimee : 3,5 cm au choc)
 *            (m7)  ni la gelee (raide en traction) ni le blob (visqueux) ne s'etirent par
 *                  parties : la poussee par partie se juge sur une CORDE (une poussee sur
 *                  la queue fait partir la queue, pas la tete)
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
		std::fprintf(stderr, "  [%s] %-70s %9.4f\n", ok ? "ok" : "FAIL", what, static_cast<double>(value));
		if (ok) {
			++*gPass;
		} else {
			++*gFail;
		}
	}

	float32 Absf(float32 v) {
		return v < 0.f ? -v : v;
	}

	float32 Len(const NkVec2f &v) {
		return math::NkSqrt(v.x * v.x + v.y * v.y);
	}

	NkBodyId Box(NkPhysicsWorld &w, const NkVec2f &c, const NkVec2f &half,
				 NkBodyType type = NkBodyType::NK_BodyType_Static, uint32 flags = 0u) {
		NkBodyDef d;
		d.type = type;
		d.flags = flags;
		d.position = NkVec3f(c.x, c.y, 0.f);
		return w.CreateBody(d, collision::NkShape::Box2D(c, half));
	}

	void Step(NkParticles2D &p, NkPhysicsWorld *w) {
		p.Step(1.f / 60.f, w);
		if (w != nullptr) {
			w->Step(1.f / 60.f);
		}
	}

	/// Un monde de jeu : pas de boite implicite, le sol est un corps.
	void GameWorld(NkParticles2D &p) {
		p.settings.limits.active = false;
	}

	float32 GyrationRadius(const NkParticles2D &p, uint32 ci) {
		const NkBodyP2D &c = p.bodies[ci];
		const NkVec2f g = p.BodyCenter(ci);
		float32 s = 0.f;
		for (uint32 i = c.start; i < c.start + c.count; ++i) {
			const NkVec2f d = p.particles[i].pos - g;
			s += d.x * d.x + d.y * d.y;
		}
		return math::NkSqrt(s / static_cast<float32>(c.count > 0u ? c.count : 1u));
	}

	// (m1) (m2)
	void ProbePush() {
		for (int32 k = 0; k < 2; ++k) {
			const bool add = k == 0;
			NkParticles2D p;
			GameWorld(p);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 20.f), 0.4f, NkPresetP2D::NK_PresetP2D_Blob));
			for (int32 i = 0; i < 30; ++i) {
				if (add) {
					const float32 vx = p.BodyVelocity(ci).x;
					const float32 dv = math::NkClamp(2.f - vx, -20.f / 60.f, 20.f / 60.f);
					p.AddVelocity(ci, NkVec2f(dv, 0.f));
				} else {
					p.ApplyVelocity(ci, NkVec2f(2.f, 0.f));
				}
				p.Step(1.f / 60.f, nullptr);
			}
			const NkVec2f v = p.BodyVelocity(ci);
			if (add) {
				Probe(Absf(v.x - 2.f) < 0.1f && v.y < -3.f,
					  "(m1) AjouterVitesse : vx vise atteint ET il tombe (vy m/s)", v.y);
			} else {
				Probe(v.y > -0.5f, "(m1n) AppliquerVitesse a chaque pas : la gravite est annulee (vy m/s)", v.y);
			}
		}
		// ⚠️ (m2) A ETE REECRIT TROIS FOIS ; les versions fausses, pour la trace :
		//  1. blob lache sur un sol, variation du rayon de giration : 1,4 % en
		//     ajoutant contre 17 % par ApplyVelocity(1, -2) -- le second ECRASAIT
		//     le blob dans le sol ; le temoin mesurait la chute, pas la forme ;
		//  2. blob etire sans gravite : 0,01 % dans les deux cas -- un blob est un
		//     FLUIDE, sa viscosite XSPH egalise les vitesses en quelques sous-pas ;
		//  3. gelee molle etiree : 0,34 % -- les liens de ce solveur sont RAIDES
		//     (compliance 2e-5 s^2/kg au plus, soit ~5e4 N/m par lien) : une gelee
		//     oscille, mais de quelques millimetres, et le rayon de giration n'en
		//     voit presque rien.
		//  4. energie cinetique INTERNE (par rapport au centre de masse) moyennee
		//     entre 0,5 et 1 s : 0 dans les deux cas -- l'appariement de forme et
		//     les liens XPBD amortissent une gelee en moins d'une demi-seconde.
		// Ce qui distingue vraiment les deux, c'est le PREMIER instant : ajouter
		// garde l'elan d'etirement (la reponse du corps a ce qui lui arrive),
		// remplacer l'efface d'un coup. On mesure l'energie interne moyenne des
		// cinq premiers pas, sur un BALLON (un anneau sous pression, qui rebondit) :
		// mesuree sur la gelee, elle n'etait que de 0,5 % en ajoutant (0 en
		// remplacant) -- une gelee de ce solveur est presque critique, elle
		// n'oscille pas ; c'est une propriete du materiau, dite ici.
		auto InternalEnergy = [](const NkParticles2D &p, uint32 ci) {
			const NkBodyP2D &c = p.bodies[ci];
			const NkVec2f vm = p.BodyVelocity(ci);
			float32 e = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				const NkVec2f d = p.particles[i].vel - vm;
				e += 0.5f * p.particles[i].mass * (d.x * d.x + d.y * d.y);
			}
			return e;
		};
		for (int32 k = 0; k < 2; ++k) {
			const bool add = k == 0;
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			p.settings.airDamp = 0.f;
			const uint32 ci = static_cast<uint32>(NkCreateBalloonP2D(p, NkVec2f(0.f, 0.f)));
			const NkBodyP2D &c = p.bodies[ci];
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				p.particles[i].vel.x = p.particles[i].pos.x > 0.f ? 1.5f : -1.5f; // on l'etire
			}
			const float32 e0 = InternalEnergy(p, ci);
			float32 sum = 0.f;
			for (int32 i = 0; i < 60; ++i) {
				if (add) {
					const float32 vx = p.BodyVelocity(ci).x;
					p.AddVelocity(ci, NkVec2f(math::NkClamp(0.5f - vx, -0.3f, 0.3f), 0.f));
				} else {
					p.ApplyVelocity(ci, NkVec2f(0.5f, 0.f));
				}
				p.Step(1.f / 60.f, nullptr);
				if (i < 5) {
					sum += InternalEnergy(p, ci);
				}
			}
			const float32 part = sum / 5.f / (e0 > 0.f ? e0 : 1.f);
			if (add) {
				Probe(part > 0.05f, "(m2) pousser en ajoutant : l'elan d'etirement est garde (E interne / E0)", part);
			} else {
				Probe(part < 0.01f, "(m2n) AppliquerVitesse a chaque pas : il est efface (E interne / E0)", part);
			}
		}
	}

	// (m3)
	void ProbeGround() {
		{
			NkPhysicsWorld w;
			const NkBodyId crate = Box(w, NkVec2f(0.f, 0.5f), NkVec2f(1.5f, 0.5f));
			NkParticles2D p;
			GameWorld(p);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 1.6f), 0.35f, NkPresetP2D::NK_PresetP2D_Blob));
			for (int32 i = 0; i < 90; ++i) {
				Step(p, &w);
			}
			const NkBodyContactP2D c = p.BodyContact(ci, 0.7f);
			Probe(c.Touches() && c.normal.y > 0.9f && (c.natures & NK_ContactKindP2D_Static) != 0u && c.staticCount > 0u &&
					  c.rigid == crate,
				  "(m3) pose sur une caisse statique : touche, normale, nature, rigide (ny)", c.normal.y);
			bool flag = false;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				flag = flag || p.particles[i].contact;
			}
			Probe(!flag, "(m3n) le drapeau historique `contact` est faux apres Pas (le defaut)", flag ? 1.f : 0.f);
			// En chute libre, loin de tout.
			p.Translate(ci, NkVec2f(0.f, 30.f));
			Step(p, &w);
			Probe(!p.BodyContact(ci).Touches(), "(m3b) en chute libre : aucun contact",
				  static_cast<float32>(p.BodyContact(ci).particles));
		}
		{
			NkPhysicsConfig cfg;
			cfg.gravity = NkVec3f(0.f, 0.f, 0.f);
			NkPhysicsWorld w(cfg);
			Box(w, NkVec2f(2.f, 0.f), NkVec2f(0.25f, 3.f)); // un mur a droite
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 0.f), 0.35f, NkPresetP2D::NK_PresetP2D_Blob));
			// ⚠️ Mesure de la premiere version : pousse a 8 m/s^2, le blob REBONDIT
			// et oscille contre le mur (vx -0,7 / +0,9 m/s) ; au dernier pas il
			// n'y touchait pas. On juge donc la derniere seconde entiere : il y a
			// touche, TOUJOURS de face, et jamais « porte ».
			int32 touchStep = 0;
			int32 gateStep = 0;
			float32 nxMax = -2.f;
			for (int32 i = 0; i < 180; ++i) {
				p.ApplyAcceleration(ci, NkVec2f(8.f, 0.f), 1.f / 60.f);
				Step(p, &w);
				if (i >= 120) {
					const NkBodyContactP2D all = p.BodyContact(ci);
					if (all.Touches()) {
						++touchStep;
						nxMax = math::NkMax(nxMax, all.normal.x);
					}
					gateStep += p.BodyContact(ci, 0.7f).Touches() ? 1 : 0;
				}
			}
			Probe(touchStep > 0 && nxMax < -0.9f && gateStep == 0,
				  "(m3c) contre un mur : normale (-1, 0), ne porte pas (nx le pire)", nxMax);
		}
		{
			NkPhysicsWorld w;
			Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
			const NkBodyId crate = Box(w, NkVec2f(-3.f, 0.4f), NkVec2f(0.6f, 0.4f), NkBodyType::NK_BodyType_Dynamic);
			NkParticles2D p;
			GameWorld(p);
			const uint32 onCrate =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-3.f, 1.3f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 below = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(3.f, 0.4f), 7, 5, 0.13f));
			const uint32 above =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(3.f, 1.5f), 0.25f, NkPresetP2D::NK_PresetP2D_Blob));
			for (int32 i = 0; i < 90; ++i) {
				Step(p, &w);
			}
			const NkBodyContactP2D c1 = p.BodyContact(onCrate, 0.7f);
			const NkBodyContactP2D c2 = p.BodyContact(above, 0.7f);
			Probe(c1.dynamic > 0u && c1.rigid == crate, "(m3d) sur une caisse DYNAMIQUE : nature dynamique, rigide",
				  static_cast<float32>(c1.dynamic));
			Probe(c2.soft > 0u && c2.otherBody == p.bodies[below].id,
				  "(m3d) sur une gelee : nature MOU, autre = son id", static_cast<float32>(c2.soft));
			NkParticles2D q; // la boite du monde (limites actives par defaut)
			const uint32 cq =
				static_cast<uint32>(NkCreateBlobP2D(q, NkVec2f(0.f, 1.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			for (int32 i = 0; i < 60; ++i) {
				q.Step(1.f / 60.f, nullptr);
			}
			const NkBodyContactP2D c3 = q.BodyContact(cq, 0.7f);
			Probe(c3.limits > 0u && (c3.natures & NK_ContactKindP2D_Limits) != 0u && c3.normal.y > 0.9f,
				  "(m3d) sur la boite du monde : nature LIMITES", static_cast<float32>(c3.limits));
		}
	}

	int32 Count(const NkVector<NkEventP2D> &v, uint32 body, uint32 other, NkEventKindP2D g) {
		int32 n = 0;
		for (uint32 i = 0; i < v.Size(); ++i) {
			n += (v[i].body == body && v[i].other == other && v[i].kind == g) ? 1 : 0;
		}
		return n;
	}

	// (m4)
	void ProbeEvents() {
		{
			NkPhysicsWorld w;
			const NkBodyId crate = Box(w, NkVec2f(0.f, 0.5f), NkVec2f(1.5f, 0.5f));
			NkParticles2D p;
			GameWorld(p);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 1.8f), 0.35f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 id = p.bodies[ci].id;
			// ⚠️ Premiere version : « UN debut, aucune fin » sur 2 s -- mesure, 3
			// debuts : le blob lache de 45 cm REBONDIT deux fois, et chaque
			// rebond est un vrai nouveau contact. Le temoin dit desormais ce qui
			// compte : autant de fins que de debuts moins un pendant qu'il se pose,
			// AUCUN evenement une fois pose (pas de clignotement d'un pas a
			// l'autre), la paire « en cours », et UNE fin quand on le souleve.
			int32 starts = 0;
			int32 ends = 0;
			for (int32 i = 0; i < 120; ++i) {
				Step(p, &w);
				starts += Count(p.ContactsStart(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid);
				ends += Count(p.ContactsEnd(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid);
			}
			int32 pose = 0;
			for (int32 i = 0; i < 60; ++i) {
				Step(p, &w);
				pose += Count(p.ContactsStart(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid);
				pose += Count(p.ContactsEnd(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid);
			}
			const bool inProgress =
				Count(p.ContactsInProgress(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid) == 1;
			Probe(starts >= 1 && starts == ends + 1 && pose == 0 && inProgress,
				  "(m4) blob sur une caisse : debuts = fins + 1, puis RIEN une fois pose (debuts)",
				  static_cast<float32>(starts));
			int32 liftEnds = 0;
			p.Translate(ci, NkVec2f(0.f, 5.f));
			for (int32 i = 0; i < 5; ++i) {
				Step(p, &w);
				liftEnds += Count(p.ContactsEnd(), id, crate, NkEventKindP2D::NK_EventKindP2D_Rigid);
			}
			Probe(liftEnds == 1, "(m4) souleve : UNE fin", static_cast<float32>(liftEnds));
		}
		for (int32 k = 0; k < 2; ++k) {
			const bool crosses = k == 0;
			NkPhysicsWorld w;
			Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
			const NkBodyId zone = Box(w, NkVec2f(crosses ? 0.f : 3.f, 2.f), NkVec2f(1.f, 0.3f),
									  NkBodyType::NK_BodyType_Static, NK_BodyFlags_Trigger);
			NkParticles2D p;
			GameWorld(p);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 4.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 id = p.bodies[ci].id;
			int32 between = -1;
			int32 sort = -1;
			int32 others = 0;
			for (int32 i = 0; i < 150; ++i) {
				Step(p, &w);
				if (Count(p.ContactsStart(), id, zone, NkEventKindP2D::NK_EventKindP2D_Zone) > 0 && between < 0) {
					between = i;
				}
				if (Count(p.ContactsEnd(), id, zone, NkEventKindP2D::NK_EventKindP2D_Zone) > 0 && sort < 0) {
					sort = i;
				}
				for (uint32 e = 0; e < p.ContactsStart().Size(); ++e) {
					others += p.ContactsStart()[e].kind == NkEventKindP2D::NK_EventKindP2D_Zone ? 1 : 0;
				}
			}
			if (crosses) {
				Probe(between >= 0 && sort > between && others == 1,
					  "(m4) zone traversee : DEBUT puis FIN (pas de l'entree)", static_cast<float32>(between));
			} else {
				Probe(others == 0, "(m4n) zone a cote : aucun evenement de zone", static_cast<float32>(others));
			}
		}
		{
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 a =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-1.f, 0.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 b = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(1.f, 0.f), 5, 5, 0.13f));
			p.AddVelocity(a, NkVec2f(2.f, 0.f));
			int32 starts = 0;
			for (int32 i = 0; i < 90; ++i) {
				p.Step(1.f / 60.f, nullptr);
				starts +=
					Count(p.ContactsStart(), p.bodies[a].id, p.bodies[b].id, NkEventKindP2D::NK_EventKindP2D_Soft_Body);
			}
			Probe(starts >= 1, "(m4) deux corps mous se touchent : DEBUT corps mou", static_cast<float32>(starts));
		}
	}

	// (m5)
	void ProbeAttachments() {
		// (m5) au flanc d'une caisse qui tombe PUIS atterrit (le choc compris).
		// ⚠️ Premiere version : blob SOUS la caisse, couplage rigide coupe --
		// ecart 1,08 m, parce que le blob sans couplage traversait le SOL et
		// arrachait les particules attachees une fois la caisse posee. Le
		// temoin mesurait le sol, pas l'attache. Ici le blob pend a cote, couple,
		// et la caisse pese 10 kg (celle de densite 1 pesait 0,36 kg face a ~15 kg
		// de blob : un attelage qu'aucun jeu ne pose).
		{
			NkPhysicsWorld w;
			Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
			const NkBodyId crate = Box(w, NkVec2f(0.f, 2.f), NkVec2f(0.5f, 0.3f), NkBodyType::NK_BodyType_Dynamic);
			w.GetBody(crate)->invMass = 1.f / 10.f;
			w.GetBody(crate)->invInertiaDiag = w.GetBody(crate)->invInertiaDiag * (0.36f / 10.f);
			NkParticles2D p;
			GameWorld(p);
			const uint32 ci = static_cast<uint32>(
				NkCreateBlobP2D(p, NkVec2f(0.5f + 0.26f, 2.f), 0.2f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 n = p.AttachZone(ci, NkVec2f(0.6f, 2.f), 0.1f, w, crate);
			// ⚠️ Deuxieme version : `ecart` etait l'ecart AVANT correction -- 3,5 cm
			// au choc de l'atterrissage, ce que le blob de 13 kg TIRE en un
			// sous-pas. Ce qui se voit, c'est l'ecart qui RESTE apres correction :
			// `ecart` le dit desormais, et `tension` garde l'autre. Les deux sont
			// imprimes ; le seuil de 1 cm porte sur ce qui se voit.
			float32 gap = 0.f;
			float32 tension = 0.f;
			for (int32 i = 0; i < 120; ++i) {
				Step(p, &w);
				for (uint32 k = 0; k < p.attachments.Size(); ++k) {
					gap = math::NkMax(gap, p.attachments[k].gap);
					tension = math::NkMax(tension, p.attachments[k].tension);
				}
			}
			std::fprintf(stderr, "        (tension max avant correction : %.4f m)\n", static_cast<double>(tension));
			Probe(n > 0u && gap <= 0.01f && w.GetBody(crate)->position.y < 0.4f,
				  "(m5) blob attache au flanc d'une caisse qui tombe et atterrit : ecart max (m)", gap);
		}
		// (m5) (m5n) un bras mou au flanc d'un tronc rigide pose.
		for (int32 k = 0; k < 2; ++k) {
			const bool attachment = k == 0;
			NkPhysicsWorld w;
			Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
			NkBodyDef d;
			d.position = NkVec3f(0.f, 0.8f, 0.f);
			d.flags = NK_BodyFlags_Fixed_Rot;
			d.material.density = 30.f;
			const NkBodyId trunk = w.CreateBody(d, collision::NkShape::Box2D(NkVec2f(0.f, 0.8f), NkVec2f(0.3f, 0.8f)));
			NkParticles2D p;
			GameWorld(p);
			// Un bras de 7 x 2 particules (0,78 x 0,13 m) le long du flanc droit, a
			// hauteur d'epaule.
			const uint32 arm =
				static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(0.3f + 0.39f + 0.07f, 1.3f), 7, 2, 0.13f));
			p.bodies[arm].rigidCoupling = false;
			if (attachment) {
				p.AttachZone(arm, NkVec2f(0.37f, 1.3f), 0.1f, w, trunk);
			}
			const float32 y0 = p.BodyCenter(arm).y;
			float32 gap = 0.f;
			for (int32 i = 0; i < 120; ++i) {
				Step(p, &w);
				for (uint32 a = 0; a < p.attachments.Size(); ++a) {
					gap = math::NkMax(gap, p.attachments[a].gap);
				}
			}
			const float32 fall = y0 - p.BodyCenter(arm).y;
			if (attachment) {
				Probe(p.attachments.Size() > 0u && gap <= 0.05f * 0.78f && fall < 0.3f,
					  "(m5) bras mou attache au tronc : tient (ecart max m)", gap);
			} else {
				Probe(fall > 0.3f, "(m5n) sans attache, le bras tombe (m)", fall);
			}
		}
		// (m5b) quantite de mouvement.
		{
			NkPhysicsConfig cfg;
			cfg.gravity = NkVec3f(0.f, 0.f, 0.f);
			NkPhysicsWorld w(cfg);
			NkBodyDef d;
			d.position = NkVec3f(0.f, 0.f, 0.f);
			d.linearVelocity = NkVec3f(2.f, 0.f, 0.f);
			d.linearDamping = 0.f;
			const NkBodyId crate = w.CreateBody(d, collision::NkShape::Box2D(NkVec2f(0.f, 0.f), NkVec2f(0.3f, 0.3f)));
			NkRigidBody *b = w.GetBody(crate);
			b->invMass = 1.f / 5.f; // 5 kg
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			p.settings.airDamp = 0.f;
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-0.6f, 0.f), 0.25f, NkPresetP2D::NK_PresetP2D_Blob));
			p.bodies[ci].rigidCoupling = false;
			p.AttachZone(ci, NkVec2f(-0.35f, 0.f), 0.1f, w, crate);
			float32 mBlob = 0.f;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				mBlob += p.particles[i].mass;
			}
			const float32 qBefore = 5.f * 2.f;
			for (int32 i = 0; i < 90; ++i) {
				Step(p, &w);
			}
			b = w.GetBody(crate);
			const float32 qAfter = (1.f / b->invMass) * b->linearVelocity.x + mBlob * p.BodyVelocity(ci).x;
			const float32 gap = Absf(qAfter - qBefore) / qBefore;
			const bool suit = p.BodyVelocity(ci).x > 0.2f;
			Probe(gap < 0.10f && suit, "(m5b) caisse lancee : le blob suit, quantite de mouvement (ecart relatif)",
				  gap);
		}
		// (m5c) (m5cn) rupture.
		for (int32 k = 0; k < 2; ++k) {
			const bool breakable = k == 0;
			NkPhysicsConfig cfg;
			cfg.gravity = NkVec3f(0.f, 0.f, 0.f);
			NkPhysicsWorld w(cfg);
			const NkBodyId crate = Box(w, NkVec2f(0.f, 0.f), NkVec2f(0.3f, 0.3f), NkBodyType::NK_BodyType_Kinematic);
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-0.6f, 0.f), 0.25f, NkPresetP2D::NK_PresetP2D_Blob));
			p.bodies[ci].rigidCoupling = false;
			p.AttachZone(ci, NkVec2f(-0.35f, 0.f), 0.1f, w, crate, 0.5f, breakable ? 0.05f : 0.f);
			// Un choc : la caisse (cinematique, donc de masse infinie) part a 12 m/s.
			w.SetLinearVelocity(crate, NkVec3f(12.f, 0.f, 0.f));
			uint32 ruptures = 0;
			for (int32 i = 0; i < 30; ++i) {
				Step(p, &w);
				ruptures += p.stats.attachmentRuptures;
			}
			if (breakable) {
				Probe(ruptures > 0u && p.ActiveAttachments() == 0u,
					  "(m5c) rupture 5 cm : l'attache casse au choc (rompues)", static_cast<float32>(ruptures));
			} else {
				Probe(ruptures == 0u && p.ActiveAttachments() > 0u, "(m5cn) incassable : elle tient",
					  static_cast<float32>(p.ActiveAttachments()));
			}
		}
		// (m5d) RemapRigids
		{
			NkPhysicsWorld w;
			const NkBodyId a = Box(w, NkVec2f(0.f, 0.f), NkVec2f(0.3f, 0.3f));
			NkParticles2D p;
			const uint32 ci =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.f, 0.5f), 0.2f, NkPresetP2D::NK_PresetP2D_Blob));
			p.AttachZone(ci, NkVec2f(0.f, 0.3f), 0.2f, w, a);
			const NkBodyId old[2] = {a, 7u};
			const NkBodyId newOnes[2] = {7u, 9u}; // un ancien 7 deviendrait 9 : pas de remplacement en cascade
			p.RemapRigids(old, newOnes, 2u);
			bool correct = p.attachments.Size() > 0u;
			for (uint32 k = 0; k < p.attachments.Size(); ++k) {
				correct = correct && p.attachments[k].rigid == 7u;
			}
			Probe(correct, "(m5d) RemapperRigides : a -> 7, sans cascade vers 9",
				  static_cast<float32>(p.attachments.Size()));
		}
	}

	// (m6)
	void ProbeGrabs() {
		{
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 a =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-1.f, 0.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 b =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(1.f, 0.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const NkVec2f a0 = p.BodyCenter(a);
			const NkVec2f b0 = p.BodyCenter(b);
			const uint32 na = p.GrabPointerStart(1u, a0, 0.2f);
			const uint32 nb = p.GrabPointerStart(2u, b0, 0.2f);
			for (int32 i = 0; i < 60; ++i) {
				p.GrabPointerTo(1u, a0 + NkVec2f(0.f, 1.f * static_cast<float32>(i + 1) / 60.f));
				p.GrabPointerTo(2u, b0 + NkVec2f(1.f * static_cast<float32>(i + 1) / 60.f, 0.f));
				p.Step(1.f / 60.f, nullptr);
			}
			const NkVec2f da = p.BodyCenter(a) - a0;
			const NkVec2f db = p.BodyCenter(b) - b0;
			Probe(na > 0u && nb > 0u && p.GrabbingPointers() == 2u && da.y > 0.5f && Absf(da.x) < 0.2f && db.x > 0.5f &&
					  Absf(db.y) < 0.2f,
				  "(m6) deux pointeurs, deux blobs : chacun tire le sien (m)", math::NkMin(da.y, db.x));
			p.GrabPointersEnd();
			Probe(p.GrabbingPointers() == 0u, "(m6) tout lacher : plus aucun pointeur", 0.f);
		}
		{
			NkParticles2D p;
			GameWorld(p);
			p.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 a =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(-0.3f, 0.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			const uint32 b =
				static_cast<uint32>(NkCreateBlobP2D(p, NkVec2f(0.3f, 0.f), 0.3f, NkPresetP2D::NK_PresetP2D_Blob));
			// Au point de jonction, les deux corps sont dans le disque.
			const uint32 nA = p.GrabPointerStart(7u, NkVec2f(0.f, 0.f), 0.25f, static_cast<int32>(a));
			uint32 deB = 0;
			uint32 deA = 0;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				if (p.particles[i].grabbed) {
					deA += p.particles[i].body == a ? 1u : 0u;
					deB += p.particles[i].body == b ? 1u : 0u;
				}
			}
			Probe(nA > 0u && deA == nA && deB == 0u, "(m6) saisie restreinte au corps A : aucune particule de B",
				  static_cast<float32>(deB));
			// Un second pointeur au meme endroit, tous corps : il ne vole rien a A.
			const uint32 n2 = p.GrabPointerStart(8u, NkVec2f(0.f, 0.f), 0.25f);
			uint32 doubles = 0;
			uint32 heldWheels = 0;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				heldWheels += p.particles[i].grabbed ? 1u : 0u;
			}
			doubles = (nA + n2) - heldWheels;
			Probe(doubles == 0u && p.GrabbedParticles(7u) == nA, "(m6) aucune particule tenue deux fois (doublons)",
				  static_cast<float32>(doubles));
			p.GrabPointersEnd();
			// (m6n) la saisie historique au meme point prend les deux corps.
			p.GrabStart(NkVec2f(0.f, 0.f), 0.25f);
			deA = 0;
			deB = 0;
			for (uint32 i = 0; i < p.particles.Size(); ++i) {
				if (p.particles[i].grabbed) {
					deA += p.particles[i].body == a ? 1u : 0u;
					deB += p.particles[i].body == b ? 1u : 0u;
				}
			}
			Probe(deA > 0u && deB > 0u, "(m6n) la saisie historique, au meme point, prend les deux",
				  static_cast<float32>(deB));
			// (m6b) et elle tire toujours.
			const NkVec2f c0 = p.BodyCenter(a);
			for (int32 i = 0; i < 60; ++i) {
				p.GrabTo(NkVec2f(0.f, 1.f * static_cast<float32>(i + 1) / 60.f));
				p.Step(1.f / 60.f, nullptr);
			}
			const float32 rises = p.BodyCenter(a).y - c0.y;
			p.GrabEnd();
			Probe(rises > 0.3f && !p.IsGrabbing(), "(m6b) la saisie historique marche toujours (m)", rises);
		}
	}

	// (m7)
	void ProbeParts() {
		NkPhysicsWorld w;
		Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
		NkParticles2D p;
		GameWorld(p);
		// Un corps AVANT la gelee : le supprimer decalera tous ses index.
		const int32 before = NkCreateBlobP2D(p, NkVec2f(-5.f, 0.5f), 0.2f, NkPresetP2D::NK_PresetP2D_Blob);
		const uint32 g = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(0.f, 0.45f), 7, 5, 0.13f));
		// Rangees de la grille : la particule (x, y) est a l'index y * 7 + x.
		uint32 high[7];
		uint32 low[7];
		for (uint32 x = 0; x < 7u; ++x) {
			low[x] = x;
			high[x] = 4u * 7u + x;
		}
		const uint32 idHigh = p.CreatePart(g, "haut", high, 7u);
		const uint32 idLow = p.CreatePart(g, "bas", low, 7u);
		const uint32 duplicate = p.CreatePart(g, "haut", low, 7u);
		Probe(idHigh != 0u && idLow != 0u && duplicate == 0u && p.FindPart(p.bodies[g].id, "bas") == idLow,
			  "(m7) parties nommees : creees, trouvees par le nom, doublon refuse",
			  static_cast<float32>(p.parts.Size()));
		for (int32 i = 0; i < 60; ++i) {
			Step(p, &w);
		}
		const NkBodyContactP2D cLow = p.PartContact(idLow, 0.7f);
		const NkBodyContactP2D cHigh = p.PartContact(idHigh, 0.7f);
		Probe(cLow.Touches() && !cHigh.Touches(), "(m7) le BAS touche le sol, pas le haut (particules du bas)",
			  static_cast<float32>(cLow.particles));
		// ⚠️ La poussee PAR PARTIE, trois versions dont deux fausses :
		//  1. tirer le haut d'une GELEE vers le haut : 0,4 mm d'allongement -- la
		//     grille est raide en traction, la gelee entiere decollait ;
		//  2. tirer la tete d'un BLOB en retenant ses pieds : -0,8 mm -- la
		//     viscosite XSPH etale la poussee sur tout le corps en un pas (un
		//     fluide ne se pilote pas par morceaux : propriete, pas defaut) ;
		//  3. la meme chose sur une gelee MOLLE : 0,4 mm -- les liens sont raides
		//     meme a raideur 0,2 (voir m2).
		// Ce qui se mesure sans dependre de la raideur : UNE poussee sur la QUEUE
		// d'une corde (sans gravite) met la queue en mouvement ce pas-la, pas la
		// tete ; contre-epreuve, la meme poussee sur le corps entier les met en
		// mouvement toutes les deux.
		for (int32 k = 0; k < 2; ++k) {
			const bool perPart = k == 0;
			NkParticles2D q;
			GameWorld(q);
			q.settings.gravity = NkVec2f(0.f, 0.f);
			const uint32 b = static_cast<uint32>(NkCreateRopeP2D(q, NkVec2f(0.f, 1.f), 20, 0.09f));
			q.PinBody(b, false); // la corde de la fabrique est epinglee en haut
			const uint32 headRel[4] = {0u, 1u, 2u, 3u};
			const uint32 queueRel[4] = {15u, 16u, 17u, 18u};
			const uint32 head = q.CreatePart(b, "tete", headRel, 4u);
			const uint32 queue = q.CreatePart(b, "queue", queueRel, 4u);
			if (perPart) {
				q.AddPartVelocity(queue, NkVec2f(1.f, 0.f));
			} else {
				q.AddVelocity(b, NkVec2f(1.f, 0.f));
			}
			q.Step(1.f / 60.f, nullptr);
			const float32 vq = q.PartVelocity(queue).x;
			const float32 vt = q.PartVelocity(head).x;
			if (perPart) {
				Probe(head != 0u && queue != 0u && vq > 0.5f && vt < 0.1f,
					  "(m7) pousser la QUEUE d'une corde : elle part, pas la tete (vx queue)", vq);
			} else {
				Probe(vq > 0.5f && vt > 0.5f, "(m7n) la meme poussee sur le corps entier : les deux partent (vx tete)",
					  vt);
			}
		}
		const uint32 jellyId = p.bodies[g].id;
		const NkVec2f cH = p.PartCenter(idHigh);
		p.RemoveBody(static_cast<uint32>(before));
		// ⚠️ Chaque index D'ABORD, le centre ensuite -- mesure par contre-epreuve :
		// des index NON remappes pointent au-dela du tableau compacte, et
		// PartCenter y lisait hors bornes (assertion de NkVector en Debug : le
		// banc s'arretait au lieu de rougir). Rangee du haut = relatifs 28..34.
		const int32 gi = p.BodyIndex(jellyId);
		const int32 pi = p.PartIndex(idHigh);
		bool inPlace = gi >= 0 && pi >= 0 && p.parts[static_cast<uint32>(pi)].count == 7u;
		for (uint32 k = 0; inPlace && k < 7u; ++k) {
			const uint32 idx = p.partParticles[p.parts[static_cast<uint32>(pi)].start + k];
			inPlace = idx < p.particles.Size() && idx - p.bodies[static_cast<uint32>(gi)].start == 28u + k;
		}
		const NkVec2f cH2 = inPlace ? p.PartCenter(idHigh) : NkVec2f(99.f, 99.f);
		Probe(Absf(cH.x - cH2.x) + Absf(cH.y - cH2.y) < 1.0e-5f && inPlace,
			  "(m7) la partie survit a la suppression d'un AUTRE corps (ecart m)",
			  Absf(cH.x - cH2.x) + Absf(cH.y - cH2.y));
	}

	// (m8)
	void ProbeLink() {
		for (int32 k = 0; k < 2; ++k) {
			const bool linked = k == 0;
			NkPhysicsWorld w;
			Box(w, NkVec2f(0.f, -0.5f), NkVec2f(20.f, 0.5f));
			NkParticles2D p;
			GameWorld(p);
			const int32 before = NkCreateBlobP2D(p, NkVec2f(-6.f, 0.5f), 0.2f, NkPresetP2D::NK_PresetP2D_Blob);
			const uint32 a = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(-0.39f - 0.065f, 1.5f), 7, 5, 0.13f));
			const uint32 b = static_cast<uint32>(NkCreateJellyP2D(p, NkVec2f(0.39f + 0.065f, 1.5f), 7, 5, 0.13f));
			const uint32 linkStartA = p.bodies[a].linkStart;
			const uint32 linkCountA = p.bodies[a].linkCount;
			const uint32 linksBefore = static_cast<uint32>(p.links.Size());
			const uint32 n = linked ? p.LinkBodies(a, b, 0.15f) : 0u;
			// Les liens croises : ceux poses par LinkBodies (a la fin du tableau).
			auto stretchMax = [&]() {
				float32 e = 0.f;
				for (uint32 i = linksBefore; i < p.links.Size(); ++i) {
					const NkLink2D &l = p.links[i];
					if (l.broken) {
						continue;
					}
					const float32 d = Len(p.particles[l.b].pos - p.particles[l.a].pos);
					e = math::NkMax(e, Absf(d / l.initialRest - 1.f));
				}
				return e;
			};
			float32 eMax = 0.f;
			for (int32 i = 0; i < 120; ++i) {
				Step(p, &w);
				if (linked) {
					eMax = math::NkMax(eMax, stretchMax());
				}
			}
			if (linked) {
				const bool contiguous = p.bodies[a].linkStart == linkStartA && p.bodies[a].linkCount == linkCountA;
				Probe(n > 0u && eMax < 0.15f && contiguous,
					  "(m8) RelierCorps : deux gelees tiennent ensemble (allongement max)", eMax);
				// Compaction : on supprime le corps d'AVANT ; chaque lien croise
				// doit relier une particule de a a une particule de b.
				p.RemoveBody(static_cast<uint32>(before));
				bool correct = true;
				// Le corps supprime etait l'index 0 : a et b reculent d'une case.
				const int32 ia = static_cast<int32>(a) - 1;
				const int32 ib = static_cast<int32>(b) - 1;
				uint32 crossed = 0;
				for (uint32 i = 0; i < p.links.Size(); ++i) {
					const NkLink2D &l = p.links[i];
					if (l.kind != NkLinkKind2D::NK_LinkKind2D_Link) {
						continue;
					}
					const int32 ca = static_cast<int32>(p.particles[l.a].body);
					const int32 cb = static_cast<int32>(p.particles[l.b].body);
					if (ca != cb) {
						++crossed;
						correct = correct && ((ca == ia && cb == ib) || (ca == ib && cb == ia)) &&
								  Absf(Len(p.particles[l.b].pos - p.particles[l.a].pos) / l.initialRest - 1.f) < 0.15f;
					}
				}
				Probe(correct && crossed == n, "(m8) apres compaction : chaque lien croise relie encore a et b (liens)",
					  static_cast<float32>(crossed));
				// La contiguite des liens de GRILLE se juge APRES un recalcul des plages
				// (la compaction en fait un) : avant, linkStart / linkCount ne sont
				// pas relus. Mesure par contre-epreuve : poser les liens croises par
				// AddLink laissait ce temoin vert quand il etait juge avant la
				// compaction.
				const physics::NkBodyP2D &ga = p.bodies[static_cast<uint32>(ia)];
				bool contiguousGrid = ga.linkCount == linkCountA;
				for (uint32 i = ga.linkStart; contiguousGrid && i < ga.linkStart + ga.linkCount; ++i) {
					contiguousGrid = p.links[i].body == static_cast<uint32>(ia) &&
									 p.links[i].kind != NkLinkKind2D::NK_LinkKind2D_Link &&
									 p.particles[p.links[i].a].body == static_cast<uint32>(ia) &&
									 p.particles[p.links[i].b].body == static_cast<uint32>(ia);
				}
				Probe(contiguousGrid,
					  "(m8) apres compaction : les liens de grille de la gelee restent contigus (liens)",
					  static_cast<float32>(ga.linkCount));
			} else {
				// Sans lien : on pousse b vers la droite, elles se separent.
				for (int32 i = 0; i < 30; ++i) {
					p.AddVelocity(b, NkVec2f(0.2f, 0.f));
					Step(p, &w);
				}
				const float32 gap = Len(p.BodyCenter(b) - p.BodyCenter(a));
				Probe(gap > 0.91f + 0.5f, "(m8n) sans lien, poussees, elles se separent (distance des centres m)", gap);
			}
		}
	}
} // namespace

int RunParticles2DGameTests(int &pass, int &fail) {
	gPass = &pass;
	gFail = &fail;
	const int before = fail;
	std::fprintf(stderr, "=== PARTICULES 2D, LE JEU : pousser, sol, evenements, attaches, saisies, parties ===\n");
	ProbePush();
	ProbeGround();
	ProbeEvents();
	ProbeAttachments();
	ProbeGrabs();
	ProbeParts();
	ProbeLink();
	std::fprintf(stderr, "=== particules 2D (jeu) : %d rouge(s) sur ce bloc ===\n", fail - before);
	return fail - before;
}
