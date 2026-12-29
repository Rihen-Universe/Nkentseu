// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkParticles2DGame.cpp
// =============================================================================
// Description :
//   Ce qu'il faut a NkParticles2D pour qu'un corps mou soit un PERSONNAGE de
//   jeu (demande R15 de Rihen, Applications/UnkenyEditor/design/00, § 4) :
//   pousser sans ecraser, savoir ce qu'on touche sur tout le pas, des evenements
//   DEBUT / FIN (rigides, zones, autres corps mous), des parties nommees, des
//   attaches particule <-> rigide, des saisies par pointeur, relier deux corps.
//
// Caracteristiques :
//   - Tout AJOUTE : aucune fonction existante ne change de sens. ApplyVelocity
//     remplace toujours la vitesse ; GrabStart/Vers/Fin tiennent toujours UNE
//     saisie pour tous. Les crochets poses dans NkParticles2D.cpp (RecordContact,
//     RecordPair, SolveAttachments, RemapGame) sont des APPELS, pas des
//     changements de calcul -- sauf les attaches, qui n'agissent que si l'on en
//     pose.
//   - Aucune allocation par pas en regime etabli : les tampons grandissent puis
//     restent, comme ceux du solveur.
//   - Tout ce qui tient une PARTICULE la tient par index, remappe a chaque
//     compaction (RemapGame) ; tout ce qui tient un CORPS le tient par id stable.
//
// Algorithmes implementes :
//   - Attache : contrainte XPBD d'ecart nul (Macklin 2016) cote particule ; cote
//     rigide, impulse sur la vitesse RELATIVE (comme les contacts de ce solveur,
//     voir SolveRigids : convertir l'erreur de position en impulse lambda / h
//     faisait EXPLOSER le couplage) plus un biais de position etale sur le pas.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKPhysics/NkParticles2D.h"
#include "NKPhysics/NkPhysicsWorld.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		namespace {
			NK_FORCE_INLINE float32 Cross2(const NkVec2f &a, const NkVec2f &b) noexcept {
				return a.x * b.y - a.y * b.x;
			}

			NK_FORCE_INLINE float32 Len2d(const NkVec2f &v) noexcept {
				return math::NkSqrt(v.x * v.x + v.y * v.y);
			}

			NK_FORCE_INLINE NkVec2f Perp2(const NkVec2f &v) noexcept {
				return NkVec2f(-v.y, v.x);
			}

			NK_FORCE_INLINE NkVec2f Rot2(const NkVec2f &v, float32 c, float32 s) noexcept {
				return NkVec2f(v.x * c - v.y * s, v.x * s + v.y * c);
			}

			NK_FORCE_INLINE float32 Clamp01(float32 v) noexcept {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			bool SameName(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				uint32 i = 0;
				for (; a[i] != '\0' && b[i] != '\0'; ++i) {
					if (a[i] != b[i]) {
						return false;
					}
				}
				return a[i] == b[i];
			}

			bool SamePair(const NkEventP2D &x, const NkEventP2D &y) noexcept {
				return x.body == y.body && x.other == y.other && x.kind == y.kind;
			}

			bool Contains(const NkVector<NkEventP2D> &v, const NkEventP2D &e) noexcept {
				for (uint32 i = 0; i < v.Size(); ++i) {
					if (SamePair(v[i], e)) {
						return true;
					}
				}
				return false;
			}
		} // namespace

		// =====================================================================
		// Contacts tenus sur le pas
		// =====================================================================
		void NkParticles2D::OpenStepContacts() noexcept {
			const uint32 n = static_cast<uint32>(particles.Size());
			mContactNature.Resize(n);
			mContactNormal.Resize(n);
			mRigidContact.Resize(n);
			mSoftContact.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				mContactNature[i] = 0u;
				mContactNormal[i] = NkVec2f(0.f, 0.f);
				mRigidContact[i] = 0u;
				mSoftContact[i] = 0u;
			}
			mStepPairs.Clear();
		}

		void NkParticles2D::RecordContact(uint32 i, uint8 nature, const NkVec2f &n, uint32 other) noexcept {
			// Hors d'un Step (une edition appelle Contact ? non -- mais un tampon
			// plus court que le monde est possible juste apres un chargement).
			if (i >= mContactNature.Size()) {
				return;
			}
			mContactNature[i] = static_cast<uint8>(mContactNature[i] | nature);
			mContactNormal[i] += n;
			if ((nature & (NK_ContactKindP2D_Static | NK_ContactKindP2D_Kinematic | NK_ContactKindP2D_Dynamic)) != 0u) {
				mRigidContact[i] = other;
			}
			if ((nature & NK_ContactKindP2D_Soft) != 0u) {
				mSoftContact[i] = other;
			}
		}

		void NkParticles2D::RecordPair(uint32 bodyId, uint32 other, NkEventKindP2D kind) noexcept {
			NkEventP2D e;
			e.body = bodyId;
			e.other = other;
			e.kind = kind;
			if (kind == NkEventKindP2D::NK_EventKindP2D_Soft_Body && other < bodyId) {
				e.body = other;
				e.other = bodyId;
			}
			// Le cas courant : la meme paire que la derniere notee (un corps pose
			// sur un sol donne des centaines de contacts par pas, tous identiques).
			if (mStepPairs.Size() > 0u && SamePair(mStepPairs[mStepPairs.Size() - 1u], e)) {
				return;
			}
			if (!Contains(mStepPairs, e)) {
				mStepPairs.PushBack(e);
			}
		}

		void NkParticles2D::CloseStepEvents() noexcept {
			mStarts.Clear();
			mEnds.Clear();
			for (uint32 i = 0; i < mStepPairs.Size(); ++i) {
				if (!Contains(mPrevPairs, mStepPairs[i])) {
					mStarts.PushBack(mStepPairs[i]);
				}
			}
			for (uint32 i = 0; i < mPrevPairs.Size(); ++i) {
				if (!Contains(mStepPairs, mPrevPairs[i])) {
					mEnds.PushBack(mPrevPairs[i]);
				}
			}
			mPrevPairs = mStepPairs;
		}

		void NkParticles2D::DetectZones() noexcept {
			if (mZones.Size() == 0u) {
				return;
			}
			for (uint32 ci = 0; ci < bodies.Size(); ++ci) {
				const NkBodyP2D &c = bodies[ci];
				if (c.count == 0u || !c.active) {
					continue; // un corps eteint n'entre dans aucune zone
				}
				NkVec2f mn;
				NkVec2f mx;
				BodyBox(ci, mn, mx);
				for (uint32 zi = 0; zi < mZones.Size(); ++zi) {
					const Rigid &z = mZones[zi];
					if (mx.x < z.mnx || mn.x > z.mxx || mx.y < z.mny || mn.y > z.mxy) {
						continue;
					}
					const float32 cB = math::NkCos(z.angle);
					const float32 sB = math::NkSin(z.angle);
					bool inside = false;
					for (uint32 i = c.start; i < c.start + c.count && !inside; ++i) {
						const NkParticle2D &p = particles[i];
						// La particule TOUCHE la zone : distance de son centre a la
						// forme sous son rayon.
						if (z.shape == 0) {
							const NkVec2f d = p.pos - z.center;
							const float32 rr = z.radius + p.radius;
							inside = d.x * d.x + d.y * d.y < rr * rr;
						} else if (z.shape == 1) {
							const NkVec2f d = p.pos - z.center;
							const NkVec2f loc = Rot2(d, cB, -sB);
							const float32 qx = (loc.x < 0.f ? -loc.x : loc.x) - z.half.x;
							const float32 qy = (loc.y < 0.f ? -loc.y : loc.y) - z.half.y;
							const float32 ex = qx > 0.f ? qx : 0.f;
							const float32 ey = qy > 0.f ? qy : 0.f;
							inside = ex * ex + ey * ey < p.radius * p.radius;
						} else {
							const NkVec2f ab = z.b - z.a;
							const float32 l2 = ab.x * ab.x + ab.y * ab.y;
							const float32 u =
								l2 > 1.0e-12f ? Clamp01(((p.pos - z.a).x * ab.x + (p.pos - z.a).y * ab.y) / l2) : 0.f;
							const NkVec2f d = p.pos - (z.a + ab * u);
							const float32 rr = z.radius + p.radius;
							inside = d.x * d.x + d.y * d.y < rr * rr;
						}
					}
					if (inside) {
						RecordPair(c.id, z.id, NkEventKindP2D::NK_EventKindP2D_Zone);
					}
				}
			}
		}

		NkBodyContactP2D NkParticles2D::BodyContact(uint32 ci, float32 normalYMin) const noexcept {
			NkBodyContactP2D r;
			if (ci >= bodies.Size()) {
				return r;
			}
			const NkBodyP2D &c = bodies[ci];
			// Meme calcul que PartContact, sur la plage du corps.
			NkVec2f sum(0.f, 0.f);
			uint32 rig[8] = {};
			uint32 nRig[8] = {};
			uint32 soft[8] = {};
			uint32 nSoft[8] = {};
			const uint32 n = static_cast<uint32>(mContactNature.Size());
			for (uint32 i = c.start; i < c.start + c.count && i < n; ++i) {
				const uint8 nat = mContactNature[i];
				if (nat == 0u) {
					continue;
				}
				const NkVec2f s = mContactNormal[i];
				const float32 l = Len2d(s);
				const NkVec2f u = l > 1.0e-9f ? s * (1.f / l) : NkVec2f(0.f, 0.f);
				if (u.y < normalYMin) {
					continue;
				}
				r.particles++;
				sum += u;
				r.natures = static_cast<uint8>(r.natures | nat);
				r.statique += (nat & NK_ContactKindP2D_Static) ? 1u : 0u;
				r.kinematic += (nat & NK_ContactKindP2D_Kinematic) ? 1u : 0u;
				r.dynamic += (nat & NK_ContactKindP2D_Dynamic) ? 1u : 0u;
				r.limits += (nat & NK_ContactKindP2D_Limits) ? 1u : 0u;
				r.soft += (nat & NK_ContactKindP2D_Soft) ? 1u : 0u;
				// Les plus touches : huit candidats suffisent a un personnage.
				const uint32 idR = mRigidContact[i];
				for (int32 k = 0; idR != 0u && k < 8; ++k) {
					if (rig[k] == idR || rig[k] == 0u) {
						rig[k] = idR;
						nRig[k]++;
						break;
					}
				}
				const uint32 idM = mSoftContact[i];
				for (int32 k = 0; idM != 0u && k < 8; ++k) {
					if (soft[k] == idM || soft[k] == 0u) {
						soft[k] = idM;
						nSoft[k]++;
						break;
					}
				}
			}
			const float32 l = Len2d(sum);
			r.normal = l > 1.0e-9f ? sum * (1.f / l) : NkVec2f(0.f, 0.f);
			uint32 best = 0;
			for (int32 k = 0; k < 8; ++k) {
				if (nRig[k] > best) {
					best = nRig[k];
					r.rigid = rig[k];
				}
			}
			best = 0;
			for (int32 k = 0; k < 8; ++k) {
				if (nSoft[k] > best) {
					best = nSoft[k];
					r.otherBody = soft[k];
				}
			}
			return r;
		}

		NkBodyContactP2D NkParticles2D::PartContact(uint32 part, float32 normalYMin) const noexcept {
			NkBodyContactP2D r;
			const int32 pi = PartIndex(part);
			if (pi < 0) {
				return r;
			}
			const NkPartP2D &pa = parts[static_cast<uint32>(pi)];
			NkVec2f sum(0.f, 0.f);
			const uint32 n = static_cast<uint32>(mContactNature.Size());
			for (uint32 k = pa.start; k < pa.start + pa.count; ++k) {
				const uint32 i = partParticles[k];
				if (i >= n || mContactNature[i] == 0u) {
					continue;
				}
				const uint8 nat = mContactNature[i];
				const NkVec2f s = mContactNormal[i];
				const float32 l = Len2d(s);
				const NkVec2f u = l > 1.0e-9f ? s * (1.f / l) : NkVec2f(0.f, 0.f);
				if (u.y < normalYMin) {
					continue;
				}
				r.particles++;
				sum += u;
				r.natures = static_cast<uint8>(r.natures | nat);
				r.statique += (nat & NK_ContactKindP2D_Static) ? 1u : 0u;
				r.kinematic += (nat & NK_ContactKindP2D_Kinematic) ? 1u : 0u;
				r.dynamic += (nat & NK_ContactKindP2D_Dynamic) ? 1u : 0u;
				r.limits += (nat & NK_ContactKindP2D_Limits) ? 1u : 0u;
				r.soft += (nat & NK_ContactKindP2D_Soft) ? 1u : 0u;
				if (mRigidContact[i] != 0u) {
					r.rigid = mRigidContact[i];
				}
				if (mSoftContact[i] != 0u) {
					r.otherBody = mSoftContact[i];
				}
			}
			const float32 l = Len2d(sum);
			r.normal = l > 1.0e-9f ? sum * (1.f / l) : NkVec2f(0.f, 0.f);
			return r;
		}

		// =====================================================================
		// Le sol qu'offrent les corps mous a un rigide (2026-12-08)
		// =====================================================================
		NkSoftGroundP2D NkParticles2D::SoftGroundBelow(NkBodyId rigid, float32 normalYMin,
													   uint32 options) const noexcept {
			NkSoftGroundP2D r;
			if (rigid == 0u) {
				return r;
			}
			const uint32 n = static_cast<uint32>(mContactNature.Size());
			const uint8 natRigid =
				static_cast<uint8>(NK_ContactKindP2D_Static | NK_ContactKindP2D_Kinematic | NK_ContactKindP2D_Dynamic);
			NkVec2f sum(0.f, 0.f);
			float32 sumY = 0.f;
			uint32 best = 0u;
			uint32 bestTouches = 0u;
			for (uint32 ci = 0; ci < bodies.Size(); ++ci) {
				const NkBodyP2D &c = bodies[ci];
				if (!c.active) {
					continue;
				}
				if ((options & NK_SOFT_GROUND_FLUIDS) == 0u &&
					(NkIsFluidP2D(c.mat) || c.mat == NkMaterialP2D::NK_MaterialP2D_Sand)) {
					continue;
				}
				uint32 touches = 0u;
				NkVec2f sumC(0.f, 0.f);
				float32 sumYC = 0.f;
				float32 sumVxLocal = 0.f;
				for (uint32 i = c.start; i < c.start + c.count && i < n; ++i) {
					if ((mContactNature[i] & natRigid) == 0u || mRigidContact[i] != rigid) {
						continue;
					}
					const NkVec2f s = mContactNormal[i];
					const float32 l = Len2d(s);
					if (l <= 1.0e-9f) {
						continue;
					}
					// La normale notee va du rigide vers la particule ; le sol est son oppose.
					const NkVec2f u(-s.x / l, -s.y / l);
					if (u.y < normalYMin) {
						continue;
					}
					touches++;
					sumC += u;
					sumYC += particles[i].vel.y;
					sumVxLocal += particles[i].vel.x;
				}
				if (touches > bestTouches) {
					bestTouches = touches;
					best = ci;
					sum = sumC;
					sumY = sumYC;
					r.velocity.x = sumVxLocal / static_cast<float32>(touches);
				}
			}
			if (bestTouches == 0u) {
				return r;
			}
			r.touching = true;
			r.particles = bestTouches;
			const float32 l = Len2d(sum);
			r.normal = l > 1.0e-9f ? sum * (1.f / l) : NkVec2f(0.f, 1.f);
			r.velocity.y = sumY / static_cast<float32>(bestTouches);
			if ((options & NK_SOFT_GROUND_VX_LOCAL) == 0u) {
				// x : le corps mou ENTIER, sans ses epingles (immobiles : elles ne disent rien de sa vitesse).
				// (2026-12-08, suite) Un corps mou EPINGLE ne transporte personne : le sol sur lequel on court est
				// fixe, sa vitesse x vaut 0. La moyenne de ses particules libres n'est que l'entrainement par
				// frottement de la marche elle-meme : la cible `6 + x` courait apres son propre effet (6,43 m/s).
				// NK_SOFT_GROUND_VX_BODY rend l'ancien calcul (banc).
				const NkBodyP2D &c = bodies[best];
				float32 vx = 0.f;
				uint32 m = 0u;
				bool pinned = false;
				for (uint32 i = c.start; i < c.start + c.count; ++i) {
					if (particles[i].invMass > 0.f) {
						vx += particles[i].vel.x;
						m++;
					} else {
						pinned = true;
					}
				}
				r.velocity.x = (pinned && (options & NK_SOFT_GROUND_VX_BODY) == 0u)
								   ? 0.f
								   : (m > 0u ? vx / static_cast<float32>(m) : 0.f);
			}
			if ((options & NK_SOFT_GROUND_X_ZERO) != 0u) {
				r.velocity.x = 0.f; // contre-epreuve de banc : x toujours nul, meme pour un corps libre
			}
			return r;
		}

		// =====================================================================
		// Pousser sans ecraser
		// =====================================================================
		void NkParticles2D::AddVelocity(uint32 ci, const NkVec2f &dv) noexcept {
			if (ci >= bodies.Size()) {
				return;
			}
			const NkBodyP2D &c = bodies[ci];
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					particles[i].vel += dv;
				}
			}
		}

		void NkParticles2D::ApplyAcceleration(uint32 ci, const NkVec2f &a, float32 dt) noexcept {
			AddVelocity(ci, a * dt);
		}

		void NkParticles2D::ApplyForce(uint32 ci, const NkVec2f &f, float32 dt) noexcept {
			if (ci >= bodies.Size()) {
				return;
			}
			const NkBodyP2D &c = bodies[ci];
			float32 m = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					m += particles[i].mass;
				}
			}
			if (m <= 0.f) {
				return; // tout epingle : rien a pousser
			}
			AddVelocity(ci, f * (dt / m));
		}

		void NkParticles2D::ApplyTorque(uint32 ci, float32 torque, float32 dt) noexcept {
			if (ci >= bodies.Size()) {
				return;
			}
			const NkBodyP2D &c = bodies[ci];
			NkVec2f center(0.f, 0.f);
			float32 m = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					center += particles[i].pos * particles[i].mass;
					m += particles[i].mass;
				}
			}
			if (m <= 0.f) {
				return;
			}
			center = center * (1.f / m);
			float32 inertia = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					const NkVec2f r = particles[i].pos - center;
					inertia += particles[i].mass * (r.x * r.x + r.y * r.y);
				}
			}
			if (inertia <= 1.0e-12f) {
				return;
			}
			// Acceleration angulaire alpha = couple / I ; chaque particule recoit la
			// vitesse tangentielle alpha dt x r (sens trigonometrique).
			const float32 dw = torque / inertia * dt;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					particles[i].vel += Perp2(particles[i].pos - center) * dw;
				}
			}
		}

		float32 NkParticles2D::BodyAngularVelocity(uint32 ci) const noexcept {
			if (ci >= bodies.Size()) {
				return 0.f;
			}
			const NkBodyP2D &c = bodies[ci];
			NkVec2f center(0.f, 0.f);
			NkVec2f vm(0.f, 0.f);
			float32 m = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				center += particles[i].pos * particles[i].mass;
				vm += particles[i].vel * particles[i].mass;
				m += particles[i].mass;
			}
			if (m <= 0.f) {
				return 0.f;
			}
			center = center * (1.f / m);
			vm = vm * (1.f / m);
			float32 L = 0.f;
			float32 I = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				const NkVec2f r = particles[i].pos - center;
				L += particles[i].mass * Cross2(r, particles[i].vel - vm);
				I += particles[i].mass * (r.x * r.x + r.y * r.y);
			}
			return I > 1.0e-12f ? L / I : 0.f;
		}

		void NkParticles2D::BrakeRotation(uint32 ci, float32 fraction) noexcept {
			if (ci >= bodies.Size() || fraction <= 0.f) {
				return;
			}
			const float32 w = BodyAngularVelocity(ci) * Clamp01(fraction);
			if (w == 0.f) {
				return;
			}
			const NkBodyP2D &c = bodies[ci];
			NkVec2f center(0.f, 0.f);
			float32 m = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				center += particles[i].pos * particles[i].mass;
				m += particles[i].mass;
			}
			center = center * (1.f / m);
			// La rotation rigide d'ensemble est v = w x r : on en retire la part voulue.
			// La somme des m (w x r) est nulle autour du centre de masse : la
			// translation n'est pas touchee.
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					particles[i].vel -= Perp2(particles[i].pos - center) * w;
				}
			}
		}

		// =====================================================================
		// Parties nommees
		// =====================================================================
		int32 NkParticles2D::PartIndex(uint32 id) const noexcept {
			if (id == 0u) {
				return -1;
			}
			for (uint32 i = 0; i < parts.Size(); ++i) {
				if (parts[i].id == id) {
					return static_cast<int32>(i);
				}
			}
			return -1;
		}

		uint32 NkParticles2D::FindPart(uint32 bodyId, const char *name) const noexcept {
			for (uint32 i = 0; i < parts.Size(); ++i) {
				if (parts[i].body == bodyId && SameName(parts[i].name, name)) {
					return parts[i].id;
				}
			}
			return 0u;
		}

		uint32 NkParticles2D::CreatePart(uint32 ci, const char *name, const uint32 *relatives, uint32 count) noexcept {
			if (ci >= bodies.Size() || name == nullptr || name[0] == '\0' || relatives == nullptr || count == 0u) {
				return 0u;
			}
			const NkBodyP2D &c = bodies[ci];
			if (FindPart(c.id, name) != 0u) {
				return 0u; // un nom est une CLE : deux « bras » dans un corps seraient ambigus
			}
			NkPartP2D p;
			p.id = nextPartId++;
			p.body = c.id;
			uint32 k = 0;
			for (; k + 1u < sizeof(p.name) && name[k] != '\0'; ++k) {
				p.name[k] = name[k];
			}
			p.name[k] = '\0';
			p.start = static_cast<uint32>(partParticles.Size());
			for (uint32 i = 0; i < count; ++i) {
				if (relatives[i] < c.count) {
					partParticles.PushBack(c.start + relatives[i]);
				}
			}
			p.count = static_cast<uint32>(partParticles.Size()) - p.start;
			if (p.count == 0u) {
				return 0u;
			}
			parts.PushBack(p);
			return p.id;
		}

		uint32 NkParticles2D::CreatePartZone(uint32 ci, const char *name, const NkVec2f &center,
											 float32 radius) noexcept {
			if (ci >= bodies.Size()) {
				return 0u;
			}
			const NkBodyP2D &c = bodies[ci];
			NkVector<uint32> rel;
			for (uint32 i = 0; i < c.count; ++i) {
				const NkVec2f d = particles[c.start + i].pos - center;
				if (d.x * d.x + d.y * d.y <= radius * radius) {
					rel.PushBack(i);
				}
			}
			return rel.Size() > 0u ? CreatePart(ci, name, rel.Data(), static_cast<uint32>(rel.Size())) : 0u;
		}

		uint32 NkParticles2D::CreatePartBox(uint32 ci, const char *name, const NkVec2f &mn,
											const NkVec2f &mx) noexcept {
			if (ci >= bodies.Size()) {
				return 0u;
			}
			const NkBodyP2D &c = bodies[ci];
			NkVector<uint32> rel;
			for (uint32 i = 0; i < c.count; ++i) {
				const NkVec2f &q = particles[c.start + i].pos;
				if (q.x >= mn.x && q.x <= mx.x && q.y >= mn.y && q.y <= mx.y) {
					rel.PushBack(i);
				}
			}
			return rel.Size() > 0u ? CreatePart(ci, name, rel.Data(), static_cast<uint32>(rel.Size())) : 0u;
		}

		void NkParticles2D::RemovePart(uint32 id) noexcept {
			const int32 pi = PartIndex(id);
			if (pi < 0) {
				return;
			}
			const NkPartP2D p = parts[static_cast<uint32>(pi)];
			// Les indices de la partie sortent du tableau commun, les suivantes
			// reculent d'autant.
			partParticles.RemoveAt(p.start, p.count);
			for (uint32 i = 0; i < parts.Size(); ++i) {
				if (parts[i].start > p.start) {
					parts[i].start -= p.count;
				}
			}
			parts.RemoveAt(static_cast<uint32>(pi));
		}

		void NkParticles2D::AddPartVelocity(uint32 id, const NkVec2f &dv) noexcept {
			const int32 pi = PartIndex(id);
			if (pi < 0) {
				return;
			}
			const NkPartP2D &p = parts[static_cast<uint32>(pi)];
			for (uint32 k = p.start; k < p.start + p.count; ++k) {
				NkParticle2D &q = particles[partParticles[k]];
				if (q.invMass > 0.f) {
					q.vel += dv;
				}
			}
		}

		void NkParticles2D::ApplyPartForce(uint32 id, const NkVec2f &f, float32 dt) noexcept {
			const int32 pi = PartIndex(id);
			if (pi < 0) {
				return;
			}
			const NkPartP2D &p = parts[static_cast<uint32>(pi)];
			float32 m = 0.f;
			for (uint32 k = p.start; k < p.start + p.count; ++k) {
				const NkParticle2D &q = particles[partParticles[k]];
				if (q.invMass > 0.f) {
					m += q.mass;
				}
			}
			if (m > 0.f) {
				AddPartVelocity(id, f * (dt / m));
			}
		}

		NkVec2f NkParticles2D::PartCenter(uint32 id) const noexcept {
			const int32 pi = PartIndex(id);
			NkVec2f s(0.f, 0.f);
			if (pi < 0) {
				return s;
			}
			const NkPartP2D &p = parts[static_cast<uint32>(pi)];
			for (uint32 k = p.start; k < p.start + p.count; ++k) {
				s += particles[partParticles[k]].pos;
			}
			return p.count > 0u ? s * (1.f / static_cast<float32>(p.count)) : s;
		}

		NkVec2f NkParticles2D::PartVelocity(uint32 id) const noexcept {
			const int32 pi = PartIndex(id);
			NkVec2f s(0.f, 0.f);
			if (pi < 0) {
				return s;
			}
			const NkPartP2D &p = parts[static_cast<uint32>(pi)];
			for (uint32 k = p.start; k < p.start + p.count; ++k) {
				s += particles[partParticles[k]].vel;
			}
			return p.count > 0u ? s * (1.f / static_cast<float32>(p.count)) : s;
		}

		// =====================================================================
		// Attaches particule <-> rigide
		// =====================================================================
		int32 NkParticles2D::Attach(uint32 i, const NkPhysicsWorld &world, NkBodyId rigid, float32 stiffness,
									float32 rupture) noexcept {
			const NkRigidBody *b = world.GetBody(rigid);
			if (b == nullptr || i >= particles.Size()) {
				return -1;
			}
			NkAttachmentP2D a;
			a.body = bodies[particles[i].body].id;
			a.particle = i;
			a.rigid = rigid;
			// L'ancre : la particule, ramenee dans le repere du corps rigide.
			const float32 ang = 2.f * math::NkAtan2(b->orientation.z, b->orientation.w);
			const NkVec2f d = particles[i].pos - NkVec2f(b->position.x, b->position.y);
			a.anchor = Rot2(d, math::NkCos(ang), -math::NkSin(ang));
			a.stiffness = Clamp01(stiffness);
			a.rupture = rupture > 0.f ? rupture : 0.f;
			attachments.PushBack(a);
			return static_cast<int32>(attachments.Size() - 1u);
		}

		uint32 NkParticles2D::AttachZone(uint32 ci, const NkVec2f &point, float32 radius, const NkPhysicsWorld &world,
										 NkBodyId rigid, float32 stiffness, float32 rupture) noexcept {
			if (ci >= bodies.Size()) {
				return 0u;
			}
			const NkBodyP2D &c = bodies[ci];
			uint32 n = 0;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				const NkVec2f d = particles[i].pos - point;
				if (d.x * d.x + d.y * d.y <= radius * radius && Attach(i, world, rigid, stiffness, rupture) >= 0) {
					++n;
				}
			}
			return n;
		}

		uint32 NkParticles2D::Detach(NkBodyId rigid) noexcept {
			uint32 w = 0;
			uint32 removed = 0;
			for (uint32 i = 0; i < attachments.Size(); ++i) {
				if (rigid == 0u || attachments[i].rigid == rigid) {
					++removed;
					continue;
				}
				attachments[w++] = attachments[i];
			}
			attachments.Resize(w);
			return removed;
		}

		uint32 NkParticles2D::ActiveAttachments() const noexcept {
			uint32 n = 0;
			for (uint32 i = 0; i < attachments.Size(); ++i) {
				n += attachments[i].broken ? 0u : 1u;
			}
			return n;
		}

		void NkParticles2D::RemapRigids(const NkBodyId *old, const NkBodyId *newIndices, uint32 n) noexcept {
			if (old == nullptr || newIndices == nullptr) {
				return;
			}
			auto remap = [&](uint32 id) {
				for (uint32 k = 0; k < n; ++k) {
					if (old[k] == id) {
						return newIndices[k];
					}
				}
				return id;
			};
			for (uint32 i = 0; i < attachments.Size(); ++i) {
				attachments[i].rigid = remap(attachments[i].rigid);
			}
			// Les paires en cours aussi : sans cela, une photo restauree donnerait
			// une FIN (ancien id) et un DEBUT (nouveau) pour un contact qui dure.
			for (uint32 i = 0; i < mPrevPairs.Size(); ++i) {
				if (mPrevPairs[i].kind != NkEventKindP2D::NK_EventKindP2D_Soft_Body) {
					mPrevPairs[i].other = remap(mPrevPairs[i].other);
				}
			}
			for (uint32 i = 0; i < mStepPairs.Size(); ++i) {
				if (mStepPairs[i].kind != NkEventKindP2D::NK_EventKindP2D_Soft_Body) {
					mStepPairs[i].other = remap(mStepPairs[i].other);
				}
			}
			for (uint32 i = 0; i < mRigidContact.Size(); ++i) {
				mRigidContact[i] = remap(mRigidContact[i]);
			}
		}

		void NkParticles2D::PrepareAttachments(NkPhysicsWorld *world) noexcept {
			mRigidAttachment.Resize(attachments.Size());
			for (uint32 k = 0; k < attachments.Size(); ++k) {
				mRigidAttachment[k] = -1;
				const NkAttachmentP2D &a = attachments[k];
				if (a.broken || world == nullptr || a.particle >= particles.Size() ||
					bodies[particles[a.particle].body].id != a.body) {
					continue;
				}
				for (uint32 ri = 0; ri < mRigids.Size(); ++ri) {
					if (mRigids[ri].id == a.rigid) {
						mRigidAttachment[k] = static_cast<int32>(ri);
						break;
					}
				}
				if (mRigidAttachment[k] >= 0) {
					continue;
				}
				// Un rigide dont la forme n'est pas couplee (polygone, 3D, zone) peut
				// quand meme porter des attaches : il entre dans mRigids en forme 3,
				// que SolveRigids saute.
				NkRigidBody *b = world->GetBody(a.rigid);
				if (b == nullptr) {
					continue;
				}
				Rigid r;
				r.body = b;
				r.id = b->id;
				r.type = static_cast<uint8>(b->type);
				r.shape = 3;
				r.bodyAngle = 2.f * math::NkAtan2(b->orientation.z, b->orientation.w);
				r.bodyPos = NkVec2f(b->position.x, b->position.y);
				r.center = r.bodyPos;
				const bool dyn = b->type == NkBodyType::NK_BodyType_Dynamic;
				const bool moves = b->type != NkBodyType::NK_BodyType_Static;
				r.velocity = moves ? NkVec2f(b->linearVelocity.x, b->linearVelocity.y) : NkVec2f(0.f, 0.f);
				r.omega = moves ? b->angularVelocity.z : 0.f;
				r.velocityPose = r.velocity;
				r.omegaPose = r.omega;
				r.invMass = dyn ? b->invMass : 0.f;
				r.invInertia = (dyn && (b->flags & NK_BodyFlags_Fixed_Rot) == 0u) ? b->invInertiaDiag.z : 0.f;
				mRigids.PushBack(r);
				mRigidAttachment[k] = static_cast<int32>(mRigids.Size() - 1u);
			}
		}

		void NkParticles2D::RigidPose(const Rigid &r, float32 t, NkVec2f &pivot, float32 &dA) const noexcept {
			// La MEME extrapolation que SolveRigids (voir son commentaire : moitie
			// vitesse du debut, moitie vitesse apres impulses) -- une attache et un
			// contact sur le meme corps doivent voir la meme pose.
			dA = r.omegaPose * t;
			pivot = r.bodyPos + (r.velocityPose + (r.velocity - r.velocityPose) * 0.5f) * t;
		}

		void NkParticles2D::SolveAttachments(float32 h, float32 t, int32 subStep) noexcept {
			if (attachments.Size() == 0u || mRigidAttachment.Size() != attachments.Size()) {
				return;
			}
			const float32 h2 = h * h;
			const float32 dtStep = h * static_cast<float32>(subStep > 0 ? subStep : 1);
			for (uint32 k = 0; k < attachments.Size(); ++k) {
				NkAttachmentP2D &a = attachments[k];
				const int32 ri = mRigidAttachment[k];
				if (a.broken || ri < 0 || a.particle >= particles.Size()) {
					continue;
				}
				Rigid &r = mRigids[static_cast<uint32>(ri)];
				NkParticle2D &p = particles[a.particle];
				NkVec2f pivot;
				float32 dA = 0.f;
				RigidPose(r, t, pivot, dA);
				const float32 ang = r.bodyAngle + dA;
				const NkVec2f arm = Rot2(a.anchor, math::NkCos(ang), math::NkSin(ang));
				const NkVec2f A = pivot + arm;
				const NkVec2f d = p.pos - A;
				const float32 len = Len2d(d);
				// `ecart` = ce qui RESTE apres correction (plus bas) : c'est l'ecart
				// qui se voit. La rupture, elle, se juge sur la tension AVANT.
				a.gap = len;
				a.tension = len;
				if (a.rupture > 0.f && len > a.rupture) {
					a.broken = true;
					stats.attachmentRuptures++;
					continue;
				}
				if (p.invMass == 0.f || len < 1.0e-7f || !bodies[p.body].active) {
					continue;
				}
				const NkVec2f n = d * (1.f / len);
				const float32 rn = Cross2(arm, n);
				const float32 wP = p.invMass;
				const float32 wB = r.invMass + rn * rn * r.invInertia;
				const float32 alpha = NkComplianceP2D(a.stiffness) / h2;
				const float32 denom = wP + wB + alpha;
				// Vitesse de la particule AVANT correction : c'est elle que le rigide
				// doit rattraper (ou freiner).
				const NkVec2f vP = (p.pos - p.prec) * (1.f / h);
				// POSITION : la particule prend SA part de l'ecart (toute, si le
				// rigide est statique ou cinematique).
				p.pos -= n * (len * wP / denom);
				a.gap = len * (1.f - wP / denom);

				NkRigidBody *bodyR = static_cast<NkRigidBody *>(r.body);
				if (bodyR == nullptr || r.invMass <= 0.f) {
					continue;
				}
				// IMPULSION sur le rigide, en deux termes :
				//  1. la vitesse RELATIVE particule / point d'ancre, annulee comme par
				//     un contact bilateral : c'est l'echange de quantite de mouvement ;
				//  2. la part d'ecart du rigide, etalee sur le PAS et divisee par le
				//     nombre de sous-pas -- chaque sous-pas voit presque le meme ecart
				//     (le rigide n'avance qu'a son Step), et sans la division il le
				//     rattrapait N fois (le lambda / h que SolveRigids a mesure
				//     explosif).
				const NkVec2f vPoint = r.velocity + Perp2(arm) * r.omega;
				const NkVec2f vRel = vP - vPoint;
				const float32 lv = Len2d(vRel);
				NkVec2f J(0.f, 0.f);
				if (lv > 1.0e-9f) {
					const NkVec2f u = vRel * (1.f / lv);
					const float32 ru = Cross2(arm, u);
					const float32 wBu = r.invMass + ru * ru * r.invInertia;
					J = vRel * (1.f / (wP + wBu));
				}
				J += n * (len / (denom * dtStep * static_cast<float32>(subStep > 0 ? subStep : 1)));
				const NkVec2f point = A;
				NkApplyImpulseAtPoint(*bodyR, NkVec3f(J.x, J.y, 0.f), NkVec3f(point.x, point.y, 0.f));
				r.velocity += J * r.invMass;
				r.omega += Cross2(point - pivot, J) * r.invInertia;
				bodyR->flags &= ~static_cast<uint32>(NK_BodyFlags_Sleeping);
				bodyR->sleepTimer = 0.f;
			}
		}

		// =====================================================================
		// Relier deux corps
		// =====================================================================
		uint32 NkParticles2D::LinkBodies(uint32 a, uint32 b, float32 range) noexcept {
			if (a >= bodies.Size() || b >= bodies.Size() || a == b || range <= 0.f) {
				return 0u;
			}
			const NkBodyP2D ca = bodies[a];
			const NkBodyP2D cb = bodies[b];
			uint32 n = 0;
			for (uint32 i = ca.start; i < ca.start + ca.count; ++i) {
				int32 best = -1;
				float32 d2Min = range * range;
				for (uint32 j = cb.start; j < cb.start + cb.count; ++j) {
					const NkVec2f d = particles[j].pos - particles[i].pos;
					const float32 d2 = d.x * d.x + d.y * d.y;
					if (d2 <= d2Min) {
						d2Min = d2;
						best = static_cast<int32>(j);
					}
				}
				if (best >= 0 && Link(i, static_cast<uint32>(best), math::NkSqrt(d2Min))) {
					++n;
				}
			}
			return n;
		}

		// =====================================================================
		// Saisies par pointeur
		// =====================================================================
		uint32 NkParticles2D::GrabPointerStart(uint32 pointer, const NkVec2f &p, float32 radius, int32 ci) noexcept {
			GrabPointerEnd(pointer); // un pointeur ne tient qu'une poignee a la fois
			uint32 grabs = 0;
			auto free = [&](uint32 i) {
				const NkParticle2D &q = particles[i];
				if (q.grabbed || !bodies[q.body].active) {
					return false; // tenue (jamais volee), ou d'un corps eteint (jamais prise)
				}
				return ci < 0 || q.body == static_cast<uint32>(ci);
			};
			for (uint32 i = 0; i < particles.Size(); ++i) {
				if (free(i) && Len2d(particles[i].pos - p) <= radius) {
					mPtrId.PushBack(pointer);
					mPtrParticle.PushBack(i);
					// Decalage RESSERRE, comme GrabStart : une poignee de matiere.
					mPtrOffset.PushBack((particles[i].pos - p) * 0.6f);
					particles[i].grabbed = true;
					++grabs;
				}
			}
			if (grabs == 0u) {
				// Rien dans le disque : la plus proche LIBRE a 2,5 rayons, comme
				// GrabStart -- un doigt est moins precis qu'une souris.
				int32 k = -1;
				float32 best = (radius * 2.5f) * (radius * 2.5f);
				for (uint32 i = 0; i < particles.Size(); ++i) {
					if (!free(i)) {
						continue;
					}
					const float32 r = particles[i].radius;
					const NkVec2f d = particles[i].pos - p;
					const float32 d2 = d.x * d.x + d.y * d.y - r * r;
					if (d2 < best) {
						best = d2;
						k = static_cast<int32>(i);
					}
				}
				if (k < 0) {
					return 0u;
				}
				mPtrId.PushBack(pointer);
				mPtrParticle.PushBack(static_cast<uint32>(k));
				mPtrOffset.PushBack((particles[static_cast<uint32>(k)].pos - p) * 0.6f);
				particles[static_cast<uint32>(k)].grabbed = true;
				grabs = 1u;
			}
			Pointer ptr;
			ptr.id = pointer;
			ptr.target = p;
			mPointers.PushBack(ptr);
			return grabs;
		}

		void NkParticles2D::GrabPointerTo(uint32 pointer, const NkVec2f &p) noexcept {
			for (uint32 i = 0; i < mPointers.Size(); ++i) {
				if (mPointers[i].id == pointer) {
					mPointers[i].target = p;
					return;
				}
			}
		}

		void NkParticles2D::GrabPointerEnd(uint32 pointer) noexcept {
			uint32 w = 0;
			for (uint32 k = 0; k < mPtrId.Size(); ++k) {
				if (mPtrId[k] == pointer) {
					if (mPtrParticle[k] < particles.Size()) {
						particles[mPtrParticle[k]].grabbed = false;
					}
					continue;
				}
				mPtrId[w] = mPtrId[k];
				mPtrParticle[w] = mPtrParticle[k];
				mPtrOffset[w] = mPtrOffset[k];
				++w;
			}
			mPtrId.Resize(w);
			mPtrParticle.Resize(w);
			mPtrOffset.Resize(w);
			for (uint32 i = 0; i < mPointers.Size(); ++i) {
				if (mPointers[i].id == pointer) {
					mPointers.RemoveAt(i);
					break;
				}
			}
			// La saisie historique garde ses drapeaux : une particule qu'elle tient
			// aussi ne doit pas etre relachee par ce pointeur.
			for (uint32 k = 0; k < mGrabbed.Size(); ++k) {
				if (mGrabbed[k] < particles.Size()) {
					particles[mGrabbed[k]].grabbed = true;
				}
			}
		}

		void NkParticles2D::GrabPointersEnd() noexcept {
			while (mPointers.Size() > 0u) {
				GrabPointerEnd(mPointers[0].id);
			}
		}

		bool NkParticles2D::IsPointerGrabbing(uint32 pointer) const noexcept {
			for (uint32 i = 0; i < mPointers.Size(); ++i) {
				if (mPointers[i].id == pointer) {
					return true;
				}
			}
			return false;
		}

		uint32 NkParticles2D::GrabbedParticles(uint32 pointer) const noexcept {
			uint32 n = 0;
			for (uint32 k = 0; k < mPtrId.Size(); ++k) {
				n += mPtrId[k] == pointer ? 1u : 0u;
			}
			return n;
		}

		void NkParticles2D::SolvePointerGrabs() noexcept {
			for (uint32 k = 0; k < mPtrParticle.Size(); ++k) {
				const uint32 i = mPtrParticle[k];
				if (i >= particles.Size()) {
					continue;
				}
				NkVec2f target(0.f, 0.f);
				bool found = false;
				for (uint32 q = 0; q < mPointers.Size(); ++q) {
					if (mPointers[q].id == mPtrId[k]) {
						target = mPointers[q].target + mPtrOffset[k];
						found = true;
						break;
					}
				}
				if (!found) {
					continue;
				}
				NkParticle2D &p = particles[i];
				p.grabbed = true; // la saisie historique a pu remettre le drapeau a faux
				if (p.pinned) {
					p.pos = target;
					p.prec = target;
				} else {
					p.pos += (target - p.pos) * 0.35f;
				}
			}
		}

		// =====================================================================
		// Compaction
		// =====================================================================
		void NkParticles2D::RemapGame(const NkVector<uint32> &remap) noexcept {
			const uint32 n = static_cast<uint32>(remap.Size());
			auto remapped = [&](uint32 i) {
				// Le nouvel indice de la particule, ou aucun.
				return i < n ? remap[i] : NK_P2D_NONE;
			};

			// Attaches : une particule disparue emporte son attache.
			uint32 w = 0;
			for (uint32 k = 0; k < attachments.Size(); ++k) {
				NkAttachmentP2D a = attachments[k];
				a.particle = remapped(a.particle);
				if (a.particle == NK_P2D_NONE) {
					continue;
				}
				attachments[w++] = a;
			}
			attachments.Resize(w);
			mRigidAttachment.Clear(); // refait au prochain Step

			// Parties : le tableau commun est reconstruit, sans trou.
			NkVector<uint32> redone;
			redone.Reserve(partParticles.Size());
			uint32 wp = 0;
			for (uint32 k = 0; k < parts.Size(); ++k) {
				NkPartP2D p = parts[k];
				const uint32 start = static_cast<uint32>(redone.Size());
				for (uint32 q = p.start; q < p.start + p.count; ++q) {
					const uint32 j = remapped(partParticles[q]);
					if (j != NK_P2D_NONE) {
						redone.PushBack(j);
					}
				}
				p.start = start;
				p.count = static_cast<uint32>(redone.Size()) - start;
				if (p.count == 0u) {
					continue; // plus une particule : la partie n'a plus d'objet
				}
				parts[wp++] = p;
			}
			parts.Resize(wp);
			partParticles = redone;

			// Saisies par pointeur.
			uint32 ws = 0;
			for (uint32 k = 0; k < mPtrParticle.Size(); ++k) {
				const uint32 j = remapped(mPtrParticle[k]);
				if (j == NK_P2D_NONE) {
					continue;
				}
				mPtrId[ws] = mPtrId[k];
				mPtrParticle[ws] = j;
				mPtrOffset[ws] = mPtrOffset[k];
				++ws;
			}
			mPtrId.Resize(ws);
			mPtrParticle.Resize(ws);
			mPtrOffset.Resize(ws);

			// Contacts du pas : ils suivent leurs particules, pour qu'une requete
			// faite APRES un Step qui a compacte (chute hors du monde) reste juste.
			if (mContactNature.Size() == n) {
				uint32 wc = 0;
				for (uint32 i = 0; i < n; ++i) {
					if (remap[i] == NK_P2D_NONE) {
						continue;
					}
					mContactNature[wc] = mContactNature[i];
					mContactNormal[wc] = mContactNormal[i];
					mRigidContact[wc] = mRigidContact[i];
					mSoftContact[wc] = mSoftContact[i];
					++wc;
				}
				mContactNature.Resize(wc);
				mContactNormal.Resize(wc);
				mRigidContact.Resize(wc);
				mSoftContact.Resize(wc);
			} else {
				mContactNature.Clear();
				mContactNormal.Clear();
				mRigidContact.Clear();
				mSoftContact.Clear();
			}
		}

	} // namespace physics
} // namespace nkentseu
