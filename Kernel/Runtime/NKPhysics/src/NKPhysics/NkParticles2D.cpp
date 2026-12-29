// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkParticles2D.cpp — le solveur (voir l'en-tete pour la methode et l'ordre)
//
// REGLAGES MESURES, PAS DEVINES (banc de Physic2D, 2026-09-29, avant le portage
// en metres — les grandeurs sans dimension sont inchangees) :
//   fluide    espacement 0,10 m, h = 2,2 s, rho0 calcule sur le reseau ideal ;
//             kPressure 0,24 et kNear 0,07 : densite interieure 0,94 rho0
//             au repos (kNear 0,14 donnait 0,84 : l'eau "gonflait").
//   cohesion  n'agit que DANS la matiere (densite > 0,4 rho0) : sinon l'eau
//             tissait des fils qui pendaient dans le vide.
//   blob      Maxwell : plasticite 7/s -> s'affaisse en dome en ~5 s ; a 0,5/s
//             il restait une boule elastique 20 s (hauteur 79 -> 75 cm).
//   chaleur   agitation T x 0,7 sqrt(h) m/s : a T = 100 un cristal rompt
//             165 liaisons en 10 s et en refait (il est "fondu").
// =============================================================================
#include "NKPhysics/NkParticles2D.h"
#include "NKPhysics/NkPhysicsWorld.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		namespace {
			NK_FORCE_INLINE float32 Dot(const NkVec2f &a, const NkVec2f &b) noexcept {
				return a.x * b.x + a.y * b.y;
			}

			NK_FORCE_INLINE float32 Cross(const NkVec2f &a, const NkVec2f &b) noexcept {
				return a.x * b.y - a.y * b.x;
			}

			NK_FORCE_INLINE float32 Len2(const NkVec2f &v) noexcept {
				return v.x * v.x + v.y * v.y;
			}

			NK_FORCE_INLINE float32 Len(const NkVec2f &v) noexcept {
				return math::NkSqrt(v.x * v.x + v.y * v.y);
			}

			NK_FORCE_INLINE NkVec2f Perp(const NkVec2f &v) noexcept {
				return NkVec2f(-v.y, v.x);
			}

			NK_FORCE_INLINE NkVec2f Rot(const NkVec2f &v, float32 c, float32 s) noexcept {
				return NkVec2f(v.x * c - v.y * s, v.x * s + v.y * c);
			}

			NK_FORCE_INLINE float32 Clampf(float32 v, float32 a, float32 b) noexcept {
				return v < a ? a : (v > b ? b : v);
			}

			NK_FORCE_INLINE float32 Minf(float32 a, float32 b) noexcept {
				return a < b ? a : b;
			}

			NK_FORCE_INLINE float32 Maxf(float32 a, float32 b) noexcept {
				return a > b ? a : b;
			}

			/// Un NaN ne se compare egal a rien : le test ne depend pas d'une
			/// option de compilation (-ffast-math casse isnan).
			NK_FORCE_INLINE bool Finished(float32 v) noexcept {
				return v == v && v < 1.0e30f && v > -1.0e30f;
			}

			template <typename F>
			void ForPairsGrid(const NkVector<NkParticle2D> &ps, const NkVector<int32> &start,
							  const NkVector<int32> &end, const NkVector<uint32> &sort, int32 gx, int32 gy,
							  const NkVec2f &origin, float32 cell, F &&f) {
				const uint32 n = static_cast<uint32>(ps.Size());
				for (uint32 i = 0; i < n; ++i) {
					int32 cx = static_cast<int32>((ps[i].pos.x - origin.x) / cell);
					int32 cy = static_cast<int32>((ps[i].pos.y - origin.y) / cell);
					cx = cx < 0 ? 0 : (cx >= gx ? gx - 1 : cx);
					cy = cy < 0 ? 0 : (cy >= gy ? gy - 1 : cy);
					const int32 y0 = cy > 0 ? cy - 1 : 0;
					const int32 y1 = cy < gy - 1 ? cy + 1 : gy - 1;
					const int32 x0 = cx > 0 ? cx - 1 : 0;
					const int32 x1 = cx < gx - 1 ? cx + 1 : gx - 1;
					for (int32 y = y0; y <= y1; ++y) {
						for (int32 x = x0; x <= x1; ++x) {
							const int32 c = y * gx + x;
							for (int32 k = start[c]; k < end[c]; ++k) {
								const uint32 j = sort[static_cast<uint32>(k)];
								if (j > i) {
									f(i, j);
								}
							}
						}
					}
				}
			}

			bool SegmentsCross(const NkVec2f &p1, const NkVec2f &p2, const NkVec2f &q1, const NkVec2f &q2) noexcept {
				const NkVec2f r = p2 - p1;
				const NkVec2f s = q2 - q1;
				const float32 den = Cross(r, s);
				if (den > -1.0e-12f && den < 1.0e-12f) {
					return false;
				}
				const float32 t = Cross(q1 - p1, s) / den;
				const float32 u = Cross(q1 - p1, r) / den;
				return t >= 0.f && t <= 1.f && u >= 0.f && u <= 1.f;
			}
		} // namespace

		// =====================================================================
		// Materiaux
		// =====================================================================
		const char *NkMaterialP2DName(NkMaterialP2D m) noexcept {
			switch (m) {
				case NkMaterialP2D::NK_MaterialP2D_Balloon:
					return "Ballon";
				case NkMaterialP2D::NK_MaterialP2D_Blob:
					return "Blob";
				case NkMaterialP2D::NK_MaterialP2D_Jelly:
					return "Gelée";
				case NkMaterialP2D::NK_MaterialP2D_Water:
					return "Eau";
				case NkMaterialP2D::NK_MaterialP2D_Honey:
					return "Miel";
				case NkMaterialP2D::NK_MaterialP2D_Sand:
					return "Sable";
				case NkMaterialP2D::NK_MaterialP2D_Atoms:
					return "Atomes";
				case NkMaterialP2D::NK_MaterialP2D_Fabric:
					return "Tissu";
				case NkMaterialP2D::NK_MaterialP2D_Rope:
					return "Corde";
				default:
					return "?";
			}
		}

		bool NkIsFluidP2D(NkMaterialP2D m) noexcept {
			return m == NkMaterialP2D::NK_MaterialP2D_Water || m == NkMaterialP2D::NK_MaterialP2D_Honey ||
				   m == NkMaterialP2D::NK_MaterialP2D_Blob;
		}

		bool NkIsGridP2D(NkMaterialP2D m) noexcept {
			return m == NkMaterialP2D::NK_MaterialP2D_Jelly || m == NkMaterialP2D::NK_MaterialP2D_Fabric;
		}

		bool NkIsWeldableP2D(NkMaterialP2D m) noexcept {
			return m == NkMaterialP2D::NK_MaterialP2D_Atoms || m == NkMaterialP2D::NK_MaterialP2D_Blob;
		}

		float32 NkComplianceP2D(float32 stiffness) noexcept {
			// A h ~ 1/480 s : a 0,5 le lien rattrape ~ un tiers de son ecart par
			// sous-pas, a 0,9 presque tout, a 1 tout. En s^2/kg : l'unite de
			// longueur n'y entre pas.
			const float32 s = 1.f - Clampf(stiffness, 0.f, 1.f);
			return 2.0e-5f * s * s * s + 1.0e-10f;
		}

		float32 NkLatticeDensityP2D(float32 s, float32 h) noexcept {
			float32 rho = 0.f;
			const float32 dy = s * 0.8660254f;
			const int32 n = static_cast<int32>(h / dy) + 2;
			for (int32 r = -n; r <= n; ++r) {
				const float32 offset = (r & 1) ? s * 0.5f : 0.f;
				for (int32 c = -n - 1; c <= n + 1; ++c) {
					if (r == 0 && c == 0) {
						continue;
					}
					const float32 x = static_cast<float32>(c) * s + offset;
					const float32 y = static_cast<float32>(r) * dy;
					const float32 d = math::NkSqrt(x * x + y * y);
					if (d < h) {
						const float32 q = 1.f - d / h;
						rho += q * q;
					}
				}
			}
			return rho;
		}

		// =====================================================================
		// Construction
		// =====================================================================
		NkParticles2D::NkParticles2D() {
			const float32 s = 0.10f;
			const float32 h = 2.2f * s;
			const float32 rho0 = NkLatticeDensityP2D(s, h);
			for (int32 i = 0; i < static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Count); ++i) {
				mFluid[i].h = h;
				mFluid[i].rho0 = rho0;
				mFluid[i].kPressure = 0.20f;
				mFluid[i].kNear = 0.12f;
			}
			mFluid[static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Water)].kPressure = 0.24f;
			mFluid[static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Water)].kNear = 0.07f;
			mFluid[static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Honey)].kPressure = 0.22f;
			mFluid[static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Blob)].kPressure = 0.18f;
		}

		float32 NkParticles2D::Random() noexcept {
			uint32 x = mRandom;
			x ^= x << 13;
			x ^= x >> 17;
			x ^= x << 5;
			mRandom = x;
			return static_cast<float32>(x >> 8) * (2.f / 16777216.f) - 1.f;
		}

		void NkParticles2D::Clear() noexcept {
			particles.Clear();
			links.Clear();
			bodies.Clear();
			mGrabbed.Clear();
			mGrabbedOffset.Clear();
			mRigids.Clear();
			rupturesTotal = 0;
			mBrokenPurgeable = 0;
			mGridValid = false;
			stats = NkStatsP2D{};
			// Le jeu (2026-09-29) : parties, attaches, saisies par pointeur, contacts.
			parts.Clear();
			partParticles.Clear();
			attachments.Clear();
			mPointers.Clear();
			mPtrId.Clear();
			mPtrParticle.Clear();
			mPtrOffset.Clear();
			mContactNature.Clear();
			mContactNormal.Clear();
			mRigidContact.Clear();
			mSoftContact.Clear();
			mStepPairs.Clear();
			mPrevPairs.Clear();
			mStarts.Clear();
			mEnds.Clear();
			mZones.Clear();
			mRigidAttachment.Clear();
		}

		NkFluidParams2D NkParticles2D::FluidParams(NkMaterialP2D m) const noexcept {
			return mFluid[static_cast<int32>(m)];
		}

		uint32 NkParticles2D::NewBody(NkMaterialP2D mat) noexcept {
			NkBodyP2D c;
			c.mat = mat;
			c.id = nextId++;
			c.start = static_cast<uint32>(particles.Size());
			c.count = 0;
			bodies.PushBack(c);
			return static_cast<uint32>(bodies.Size() - 1u);
		}

		uint32 NkParticles2D::AddParticle(uint32 ci, const NkVec2f &pos, float32 radius) noexcept {
			NkParticle2D p;
			p.pos = pos;
			p.prec = pos;
			p.radius = radius;
			p.body = ci;
			p.mass = bodies[ci].particleMass;
			p.invMass = p.mass > 0.f ? 1.f / p.mass : 0.f;
			particles.PushBack(p);
			bodies[ci].count++;
			return static_cast<uint32>(particles.Size() - 1u);
		}

		uint32 NkParticles2D::AddLink(uint32 a, uint32 b, NkLinkKind2D kind) noexcept {
			NkLink2D l;
			l.a = a;
			l.b = b;
			l.body = particles[a].body;
			l.rest = Len(particles[b].pos - particles[a].pos);
			l.initialRest = l.rest;
			l.kind = kind;
			links.PushBack(l);
			return static_cast<uint32>(links.Size() - 1u);
		}

		bool NkParticles2D::Link(uint32 a, uint32 b, float32 rest) noexcept {
			if (a == b) {
				return false;
			}
			NkParticle2D &pa = particles[a];
			NkParticle2D &pb = particles[b];
			if (pa.nbNeighbors >= NK_P2D_MAX_NEIGHBORS || pb.nbNeighbors >= NK_P2D_MAX_NEIGHBORS) {
				return false;
			}
			for (uint8 k = 0; k < pa.nbNeighbors; ++k) {
				if (pa.neighbors[k] == b) {
					return false;
				}
			}
			pa.neighbors[pa.nbNeighbors++] = b;
			pb.neighbors[pb.nbNeighbors++] = a;
			NkLink2D l;
			l.a = a;
			l.b = b;
			l.body = pa.body;
			l.rest = rest;
			l.initialRest = rest;
			l.kind = NkLinkKind2D::NK_LinkKind2D_Link;
			links.PushBack(l);
			return true;
		}

		void NkParticles2D::RemoveNeighbor(uint32 a, uint32 b) noexcept {
			NkParticle2D &pa = particles[a];
			for (uint8 k = 0; k < pa.nbNeighbors; ++k) {
				if (pa.neighbors[k] == b) {
					pa.neighbors[k] = pa.neighbors[--pa.nbNeighbors];
					break;
				}
			}
			NkParticle2D &pb = particles[b];
			for (uint8 k = 0; k < pb.nbNeighbors; ++k) {
				if (pb.neighbors[k] == a) {
					pb.neighbors[k] = pb.neighbors[--pb.nbNeighbors];
					break;
				}
			}
		}

		void NkParticles2D::FinalizeBody(uint32 ci) noexcept {
			NkBodyP2D &c = bodies[ci];
			if (c.count == 0) {
				return;
			}
			NkVec2f center(0.f, 0.f);
			float32 m = 0.f;
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				center += particles[i].pos * particles[i].mass;
				m += particles[i].mass;
			}
			center = center / (m > 0.f ? m : 1.f);
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				particles[i].rest = particles[i].pos - center;
			}
			if (c.mat == NkMaterialP2D::NK_MaterialP2D_Balloon) {
				float32 area = 0.f;
				for (uint32 k = 0; k < c.count; ++k) {
					area += Cross(particles[c.start + k].pos, particles[c.start + (k + 1) % c.count].pos);
				}
				c.restArea = area * 0.5f;
			}
			RecomputeRanges();
		}

		void NkParticles2D::RecomputeRanges() noexcept {
			const uint32 nc = static_cast<uint32>(bodies.Size());
			for (uint32 c = 0; c < nc; ++c) {
				bodies[c].start = NK_P2D_NONE;
				bodies[c].count = 0;
				bodies[c].linkStart = NK_P2D_NONE;
				bodies[c].linkCount = 0;
			}
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkBodyP2D &c = bodies[particles[i].body];
				if (c.start == NK_P2D_NONE) {
					c.start = i;
				}
				c.count++;
			}
			for (uint32 i = 0; i < links.Size(); ++i) {
				const NkLink2D &l = links[i];
				if (l.kind == NkLinkKind2D::NK_LinkKind2D_Link) {
					continue;
				}
				NkBodyP2D &c = bodies[l.body];
				if (c.linkStart == NK_P2D_NONE) {
					c.linkStart = i;
				}
				c.linkCount++;
			}
			for (uint32 c = 0; c < nc; ++c) {
				if (bodies[c].start == NK_P2D_NONE) {
					bodies[c].start = static_cast<uint32>(particles.Size());
				}
				if (bodies[c].linkStart == NK_P2D_NONE) {
					bodies[c].linkStart = 0;
				}
			}
		}

		// =====================================================================
		// Grille spatiale : bornee par les PARTICULES (un monde de jeu n'a pas
		// de boite), tri par comptage, reconstruite a chaque sous-pas.
		// =====================================================================
		void NkParticles2D::BuildGrid() noexcept {
			const uint32 n = static_cast<uint32>(particles.Size());
			float32 rmax = 0.04f;
			float32 mnx = 1.0e30f, mny = 1.0e30f, mxx = -1.0e30f, mxy = -1.0e30f;
			for (uint32 i = 0; i < n; ++i) {
				const NkParticle2D &p = particles[i];
				rmax = Maxf(rmax, p.radius);
				mnx = Minf(mnx, p.pos.x);
				mny = Minf(mny, p.pos.y);
				mxx = Maxf(mxx, p.pos.x);
				mxy = Maxf(mxy, p.pos.y);
			}
			// La cellule couvre a la fois un contact (2 rayons) et le rayon
			// d'interaction des fluides : 3 x 3 cellules suffisent toujours.
			mCell = Maxf(2.f * rmax + 0.01f, mFluid[0].h);
			// Un monde tres etendu grossit la cellule plutot que la memoire.
			while ((mxx - mnx) / mCell > 1000.f || (mxy - mny) / mCell > 1000.f) {
				mCell *= 2.f;
			}
			mOrigin = NkVec2f(mnx - mCell, mny - mCell);
			mGx = static_cast<int32>((mxx - mnx) / mCell) + 3;
			mGy = static_cast<int32>((mxy - mny) / mCell) + 3;
			const uint32 nCell = static_cast<uint32>(mGx * mGy);
			if (mCellStart.Size() < nCell) {
				mCellStart.Resize(nCell);
				mCellEnd.Resize(nCell);
			}
			for (uint32 c = 0; c < nCell; ++c) {
				mCellStart[c] = 0;
				mCellEnd[c] = 0;
			}
			mSort.Resize(n);
			mSortKey.Resize(n);
			// (2026-09-30) Un corps ETEINT n'entre pas dans la grille : ni paire, ni
			// contact rigide, ni viscosite, ni soudure -- tout ce qui passe par elle.
			const uint32 OUTSIDE_GRID = 0xFFFFFFFFu;
			for (uint32 i = 0; i < n; ++i) {
				if (!bodies[particles[i].body].active) {
					mSortKey[i] = OUTSIDE_GRID;
					continue;
				}
				int32 cx = static_cast<int32>((particles[i].pos.x - mOrigin.x) / mCell);
				int32 cy = static_cast<int32>((particles[i].pos.y - mOrigin.y) / mCell);
				cx = cx < 0 ? 0 : (cx >= mGx ? mGx - 1 : cx);
				cy = cy < 0 ? 0 : (cy >= mGy ? mGy - 1 : cy);
				const uint32 key = static_cast<uint32>(cy * mGx + cx);
				mSortKey[i] = key;
				mCellEnd[key]++;
			}
			int32 sum = 0;
			for (uint32 c = 0; c < nCell; ++c) {
				const int32 k = mCellEnd[c];
				mCellStart[c] = sum;
				mCellEnd[c] = sum; // curseur d'ecriture
				sum += k;
			}
			for (uint32 i = 0; i < n; ++i) {
				if (mSortKey[i] != OUTSIDE_GRID) {
					mSort[static_cast<uint32>(mCellEnd[mSortKey[i]]++)] = i;
				}
			}
			mGridValid = true;
			BuildPairs();
		}

		// La liste des paires PROCHES est construite une fois par sous-pas et
		// relue par toutes les passes : parcourir les cellules trois fois coutait
		// plus que les calculs eux-memes (mesure : 9,7 -> 5,4 ms, 1 315 particules).
		void NkParticles2D::BuildPairs() noexcept {
			const uint32 n = static_cast<uint32>(particles.Size());
			mIsFluid.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				mIsFluid[i] = NkIsFluidP2D(bodies[particles[i].body].mat) ? 1u : 0u;
			}
			mPairs.Clear();
			const float32 hF = mFluid[0].h;
			const NkParticle2D *ps = particles.Data();
			const uint8 *fl = mIsFluid.Data();
			ForPairsGrid(particles, mCellStart, mCellEnd, mSort, mGx, mGy, mOrigin, mCell, [&](uint32 i, uint32 j) {
				const NkParticle2D &a = ps[i];
				const NkParticle2D &b = ps[j];
				if (a.invMass + b.invMass <= 0.f) {
					return;
				}
				const bool ff = fl[i] && fl[j];
				if (!ff && a.body == b.body && !bodies[a.body].autoCollision) {
					return;
				}
				const float32 range = ff ? hF * 1.1f : (a.radius + b.radius) * 1.25f;
				if (Len2(b.pos - a.pos) >= range * range) {
					return;
				}
				mPairs.PushBack(i);
				mPairs.PushBack(j);
			});
		}

		template <typename F> void NkParticles2D::ForPairs(F &&f) noexcept {
			const uint32 *pr = mPairs.Data();
			const uint32 np = static_cast<uint32>(mPairs.Size());
			for (uint32 k = 0; k < np; k += 2) {
				f(pr[k], pr[k + 1]);
			}
		}

		template <typename F>
		void NkParticles2D::ForCells(float32 mnx, float32 mny, float32 mxx, float32 mxy, F &&f) noexcept {
			if (!mGridValid || mGx <= 0) {
				return;
			}
			int32 x0 = static_cast<int32>((mnx - mOrigin.x) / mCell);
			int32 y0 = static_cast<int32>((mny - mOrigin.y) / mCell);
			int32 x1 = static_cast<int32>((mxx - mOrigin.x) / mCell);
			int32 y1 = static_cast<int32>((mxy - mOrigin.y) / mCell);
			if (x1 < 0 || y1 < 0 || x0 >= mGx || y0 >= mGy) {
				return;
			}
			x0 = x0 < 0 ? 0 : x0;
			y0 = y0 < 0 ? 0 : y0;
			x1 = x1 >= mGx ? mGx - 1 : x1;
			y1 = y1 >= mGy ? mGy - 1 : y1;
			for (int32 y = y0; y <= y1; ++y) {
				for (int32 x = x0; x <= x1; ++x) {
					const int32 c = y * mGx + x;
					for (int32 k = mCellStart[c]; k < mCellEnd[c]; ++k) {
						f(mSort[static_cast<uint32>(k)]);
					}
				}
			}
		}

		// =====================================================================
		// Step
		// =====================================================================
		void NkParticles2D::Step(float32 dt, NkPhysicsWorld *rigid) noexcept {
			stats.ruptures = 0;
			stats.contacts = 0;
			stats.rigidContacts = 0;
			stats.welds = 0;
			stats.attachmentRuptures = 0;
			const int32 n = settings.subStep < 1 ? 1 : (settings.subStep > 40 ? 40 : settings.subStep);
			const float32 dtEff = dt * settings.timeScale;
			const float32 h = dtEff / static_cast<float32>(n);
			if (h <= 0.f || particles.Size() == 0) {
				stats.kineticEnergy = 0.f;
				// Le jeu : un monde VIDE n'a plus de contacts -- ceux du pas d'avant
				// finissent. Un monde EN PAUSE (h = 0) garde les siens, sans evenement.
				mStarts.Clear();
				mEnds.Clear();
				if (particles.Size() == 0) {
					mStepPairs.Clear();
					CloseStepEvents();
				}
				return;
			}
			OpenStepContacts();
			PrepareRigids(rigid);
			PrepareAttachments(rigid);
			for (int32 k = 0; k < n; ++k) {
				SubStep(h, k);
			}
			FinishSupports(dtEff);
			Weld();
			if (mBrokenPurgeable > 512) {
				PurgeLinks();
			}
			// Le jeu : les zones se jugent sur les positions FINALES du pas, puis
			// les paires du pas deviennent des DEBUT / FIN. AVANT la compaction :
			// un corps qui tombe hors du monde a encore son id ici.
			DetectZones();
			CloseStepEvents();

			// Ce qui est tombe hors du monde disparait.
			const NkLimits2D &L = settings.limits;
			const float32 margin = L.active ? (L.right - L.left) * 0.5f : 0.f;
			auto outside = [&](const NkVec2f &p) {
				if (!L.active) {
					return p.y < -1000.f;
				}
				return p.y < L.bottom - 6.f || p.x < L.left - margin || p.x > L.right + margin;
			};
			bool outsideWorld = false;
			for (uint32 i = 0; i < particles.Size() && !outsideWorld; ++i) {
				outsideWorld = outside(particles[i].pos);
			}
			if (outsideWorld) {
				NkVector<uint8> garder;
				garder.Resize(particles.Size());
				for (uint32 i = 0; i < particles.Size(); ++i) {
					garder[i] = outside(particles[i].pos) ? 0u : 1u;
				}
				Compact(garder);
			}

			float32 e = 0.f;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				e += 0.5f * particles[i].mass * Len2(particles[i].vel);
			}
			stats.kineticEnergy = e;
		}

		void NkParticles2D::SubStep(float32 h, int32 k) noexcept {
			Predict(h);
			BuildGrid();
			SolveGrab();
			SolveLinks(h);
			SolvePressure(h);
			SolveShape();
			SolveParticles();
			SolveRigids(h, h * static_cast<float32>(k + 1));
			SolveSupports(h);
			// 2026-09-29 : les attaches apres les contacts rigides, avec les memes
			// poses extrapolees (voir NkParticles2DGame.cpp).
			SolveAttachments(h, h * static_cast<float32>(k + 1),
							 settings.subStep < 1 ? 1 : (settings.subStep > 40 ? 40 : settings.subStep));
			SolveLimits();
			UpdateVelocities(h);
			Viscosity();
			DampLinks();
		}

		void NkParticles2D::Predict(float32 h) noexcept {
			const float32 damp = Clampf(1.f - settings.airDamp * h, 0.f, 1.f);
			const float32 agitation = settings.temperature * 0.7f * math::NkSqrt(h);
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkParticle2D &p = particles[i];
				p.prec = p.pos;
				if (p.pinned || p.invMass == 0.f || !bodies[p.body].active) {
					p.vel = NkVec2f(0.f, 0.f);
					continue;
				}
				const NkMaterialP2D mat = bodies[p.body].mat;
				NkVec2f a = settings.gravity;
				// Le vent pousse ce qui a de la SURFACE plus que ce qui a du poids.
				const bool sail =
					mat == NkMaterialP2D::NK_MaterialP2D_Fabric || mat == NkMaterialP2D::NK_MaterialP2D_Balloon;
				a.x += settings.wind * (sail ? 1.5f : 0.35f);
				p.vel += a * h;
				if (agitation > 0.f && (mat == NkMaterialP2D::NK_MaterialP2D_Atoms || NkIsFluidP2D(mat))) {
					const float32 f = mat == NkMaterialP2D::NK_MaterialP2D_Atoms ? 1.f : 0.5f;
					p.vel += NkVec2f(Random(), Random()) * (agitation * f);
				}
				const float32 brake = bodies[p.body].airBrake;
				p.vel *= brake != 0.f ? Clampf(1.f - (settings.airDamp + brake) * h, 0.f, 1.f) : damp;
				p.pos += p.vel * h;
			}
		}

		void NkParticles2D::SolveGrab() noexcept {
			for (uint32 k = 0; k < mGrabbed.Size(); ++k) {
				const uint32 i = mGrabbed[k];
				if (i >= particles.Size()) {
					continue;
				}
				NkParticle2D &p = particles[i];
				if (!bodies[p.body].active) {
					continue; // un corps eteint ne se saisit pas
				}
				const NkVec2f target = mGrabTarget + mGrabbedOffset[k];
				if (p.pinned) {
					p.pos = target;
					p.prec = target;
				} else {
					p.pos += (target - p.pos) * 0.35f;
				}
			}
			SolvePointerGrabs(); // 2026-09-29 : les saisies par pointeur, meme regle
		}

		void NkParticles2D::SolveLinks(float32 h) noexcept {
			const float32 h2 = h * h;
			for (uint32 li = 0; li < links.Size(); ++li) {
				NkLink2D &l = links[li];
				if (l.broken) {
					continue;
				}
				NkParticle2D &pa = particles[l.a];
				NkParticle2D &pb = particles[l.b];
				const float32 w = pa.invMass + pb.invMass;
				if (w <= 0.f || !bodies[pa.body].active || !bodies[pb.body].active) {
					continue;
				}
				const NkVec2f d = pb.pos - pa.pos;
				const float32 len = Len(d);
				if (len < 1.0e-8f) {
					continue;
				}
				NkBodyP2D &c = bodies[l.body];
				const float32 stretch = len / (l.rest > 1.0e-6f ? l.rest : 1.0e-6f);
				l.tension = stretch - 1.f;
				// Un ressort PLASTIQUE a une longueur de repos qui derive : sa rupture
				// se juge contre sa longueur de NAISSANCE, sinon il ne romprait jamais
				// et la matiere ne changerait jamais de voisines -- donc ne coulerait pas.
				const bool plastic = l.kind == NkLinkKind2D::NK_LinkKind2D_Link && c.plasticity > 0.f &&
									 c.mat == NkMaterialP2D::NK_MaterialP2D_Blob;
				const float32 ruptureStretch = plastic ? len / Maxf(l.initialRest, 1.0e-6f) : stretch;
				if (c.resistance > 0.f && ruptureStretch > c.resistance) {
					l.broken = true;
					stats.ruptures++;
					rupturesTotal++;
					if (l.kind == NkLinkKind2D::NK_LinkKind2D_Link) {
						RemoveNeighbor(l.a, l.b);
					}
					if (!NkIsGridP2D(c.mat)) {
						mBrokenPurgeable++;
					}
					if (c.mat == NkMaterialP2D::NK_MaterialP2D_Balloon) {
						c.pressure = 0.f; // creve : le gaz s'echappe
					}
					continue;
				}
				float32 factor = 1.f;
				if (l.kind == NkLinkKind2D::NK_LinkKind2D_Shear) {
					factor = 4.f;
				} else if (l.kind == NkLinkKind2D::NK_LinkKind2D_Bending) {
					factor = 20.f;
				}
				const float32 alpha = NkComplianceP2D(c.stiffness) * factor / h2;
				const float32 C = len - l.rest;
				const float32 lambda = -C / (w + alpha);
				const NkVec2f corr = d * (lambda / len);
				pa.pos -= corr * pa.invMass;
				pb.pos += corr * pb.invMass;

				// Maxwell : le ressort OUBLIE peu a peu sa longueur au profit de
				// l'actuelle. Rapide, il est elastique (la gelee tremble) ; lent --
				// sous son propre poids -- il coule. Relaxation ~ 1 / plasticite s.
				if (plastic) {
					// Au-dela du SEUIL d'ecoulement (6 % d'ecart), la matiere cede vingt
					// fois plus vite : un choc S'ECRASE au lieu d'etre rendu en rebond.
					// Mesure, blob lache de 2,5 m (remontee du centre apres l'impact) :
					// sans seuil 0,31 -> 0,99 m (une balle) ; 12 % x 8 : 0,63 ; 6 % x 20 :
					// 0,40 (il tremble, comme une gelee) ; 3 % x 20 : 0,32 (il s'etale).
					// L'amortisseur le long des liens, lui, ne changeait presque rien.
					const float32 gap = (len - l.rest) / Maxf(l.rest, 1.0e-6f);
					const float32 velocity = (gap > 0.06f || gap < -0.06f) ? c.plasticity * 20.f : c.plasticity;
					l.rest += (len - l.rest) * Minf(velocity * h, 1.f);
					l.rest = Clampf(l.rest, 0.6f * l.initialRest, 2.2f * l.initialRest);
				}
			}
		}

		void NkParticles2D::SolvePressure(float32 h) noexcept {
			for (uint32 ci = 0; ci < bodies.Size(); ++ci) {
				NkBodyP2D &c = bodies[ci];
				if (!c.active || c.mat != NkMaterialP2D::NK_MaterialP2D_Balloon || c.count < 3 || c.pressure <= 0.f) {
					continue;
				}
				const uint32 n = c.count;
				const uint32 d0 = c.start;
				float32 area = 0.f;
				for (uint32 k = 0; k < n; ++k) {
					area += Cross(particles[d0 + k].pos, particles[d0 + (k + 1) % n].pos);
				}
				area *= 0.5f;
				const float32 C = area - c.restArea * c.pressure;
				// Gradients de l'aire, calcules sur les positions AVANT correction.
				mTmpV2.Resize(n);
				float32 denom = 0.f;
				for (uint32 k = 0; k < n; ++k) {
					const NkVec2f &pp = particles[d0 + (k + n - 1) % n].pos;
					const NkVec2f &ps = particles[d0 + (k + 1) % n].pos;
					mTmpV2[k] = NkVec2f(0.5f * (ps.y - pp.y), 0.5f * (pp.x - ps.x));
					denom += particles[d0 + k].invMass * Len2(mTmpV2[k]);
				}
				const float32 alpha = NkComplianceP2D(c.stiffness) * 0.02f / (h * h);
				if (denom + alpha <= 1.0e-12f) {
					continue;
				}
				const float32 lambda = -C / (denom + alpha);
				for (uint32 k = 0; k < n; ++k) {
					particles[d0 + k].pos += mTmpV2[k] * (lambda * particles[d0 + k].invMass);
				}
			}
		}

		void NkParticles2D::SolveShape() noexcept {
			for (uint32 ci = 0; ci < bodies.Size(); ++ci) {
				const NkBodyP2D &c = bodies[ci];
				if (!c.active || c.shapeStiffness <= 0.f || c.count < 2) {
					continue;
				}
				NkVec2f center(0.f, 0.f);
				float32 m = 0.f;
				for (uint32 i = c.start; i < c.start + c.count; ++i) {
					center += particles[i].pos * particles[i].mass;
					m += particles[i].mass;
				}
				center = center / (m > 0.f ? m : 1.f);
				float32 sa = 0.f;
				float32 sb = 0.f;
				for (uint32 i = c.start; i < c.start + c.count; ++i) {
					const NkVec2f p = particles[i].pos - center;
					const NkVec2f &q = particles[i].rest;
					sa += particles[i].mass * Dot(q, p);
					sb += particles[i].mass * Cross(q, p);
				}
				const float32 ang = math::NkAtan2(sb, sa);
				const float32 cs = math::NkCos(ang);
				const float32 sn = math::NkSin(ang);
				const float32 k = Clampf(c.shapeStiffness, 0.f, 1.f);
				for (uint32 i = c.start; i < c.start + c.count; ++i) {
					NkParticle2D &p = particles[i];
					if (p.invMass == 0.f) {
						continue;
					}
					const NkVec2f but = center + Rot(p.rest, cs, sn);
					p.pos += (but - p.pos) * k;
				}
			}
		}

		void NkParticles2D::SolveParticles() noexcept {
			const float32 hF = mFluid[0].h;
			const float32 hF2 = hF * hF;

			// --- 1. densites des fluides -------------------------------------
			for (uint32 i = 0; i < particles.Size(); ++i) {
				particles[i].density = 0.f;
				particles[i].nearDensity = 0.f;
			}
			ForPairs([&](uint32 i, uint32 j) {
				if (!mIsFluid[i] || !mIsFluid[j]) {
					return;
				}
				NkParticle2D &a = particles[i];
				NkParticle2D &b = particles[j];
				const float32 r2 = Len2(b.pos - a.pos);
				if (r2 >= hF2) {
					return;
				}
				const float32 q = 1.f - math::NkSqrt(r2) / hF;
				const float32 q2 = q * q;
				a.density += q2;
				b.density += q2;
				a.nearDensity += q2 * q;
				b.nearDensity += q2 * q;
			});

			// --- 2. relaxation des fluides + collisions ------------------------
			const bool collisions = settings.collisions;
			uint32 contacts = 0;
			ForPairs([&](uint32 i, uint32 j) {
				NkParticle2D &a = particles[i];
				NkParticle2D &b = particles[j];
				const float32 w = a.invMass + b.invMass;
				if (w <= 0.f) {
					return;
				}
				const NkBodyP2D &ca = bodies[a.body];
				const NkBodyP2D &cb = bodies[b.body];
				NkVec2f d = b.pos - a.pos;
				float32 r2 = Len2(d);

				if (mIsFluid[i] && mIsFluid[j]) {
					if (r2 >= hF2) {
						return;
					}
					if (r2 < 1.0e-14f) {
						// Deux particules confondues : aucune direction n'existe pour
						// les ecarter, on en tire une au hasard.
						b.pos += NkVec2f(Random(), Random()) * 0.005f;
						return;
					}
					const float32 r = math::NkSqrt(r2);
					const float32 q = 1.f - r / hF;
					const NkFluidParams2D &pa = mFluid[static_cast<int32>(ca.mat)];
					const NkFluidParams2D &pb = mFluid[static_cast<int32>(cb.mat)];
					float32 Pa = pa.kPressure * (a.density - pa.rho0);
					float32 Pb = pb.kPressure * (b.density - pb.rho0);
					// La cohesion autorise une pression NEGATIVE (tension de surface),
					// mais seulement DANS la matiere : un filet isole n'attire plus.
					const float32 ta = a.density > 0.40f * pa.rho0 ? ca.cohesion : 0.f;
					const float32 tb = b.density > 0.40f * pb.rho0 ? cb.cohesion : 0.f;
					Pa = Maxf(Pa, -ta * pa.kPressure * pa.rho0 * 0.5f);
					Pb = Maxf(Pb, -tb * pb.kPressure * pb.rho0 * 0.5f);
					const float32 Pn = 0.5f * (pa.kNear * a.nearDensity + pb.kNear * b.nearDensity);
					const float32 D = (0.5f * (Pa + Pb) * q + Pn * q * q) * hF * 0.5f;
					const NkVec2f n = d / r;
					a.pos -= n * (D * a.invMass / w);
					b.pos += n * (D * b.invMass / w);
					// Le jeu : deux fluides de corps DIFFERENTS qui se touchent (un blob
					// dans l'eau, deux blobs) -- au contact de leurs rayons seulement.
					if (a.body != b.body && r < a.radius + b.radius) {
						RecordContact(i, NK_ContactKindP2D_Soft, NkVec2f(-n.x, -n.y), cb.id);
						RecordContact(j, NK_ContactKindP2D_Soft, n, ca.id);
						RecordPair(ca.id, cb.id, NkEventKindP2D::NK_EventKindP2D_Soft_Body);
					}
					return;
				}
				if (!collisions) {
					return;
				}
				const float32 rr = a.radius + b.radius;
				if (r2 >= rr * rr) {
					return;
				}
				if (r2 < 1.0e-14f) {
					d = NkVec2f(0.f, 1.0e-4f);
					r2 = 1.0e-8f;
				}
				const float32 r = math::NkSqrt(r2);
				const NkVec2f n = d / r;
				const float32 depth = rr - r;
				a.pos -= n * (depth * a.invMass / w);
				b.pos += n * (depth * b.invMass / w);
				++contacts;
				if (a.body != b.body) {
					RecordContact(i, NK_ContactKindP2D_Soft, NkVec2f(-n.x, -n.y), cb.id);
					RecordContact(j, NK_ContactKindP2D_Soft, n, ca.id);
					RecordPair(ca.id, cb.id, NkEventKindP2D::NK_EventKindP2D_Soft_Body);
				}

				// Frottement de Coulomb en positions (Macklin 2014) : le glissement
				// relatif est annule tant qu'il reste sous mu * profondeur.
				const float32 mu = 0.5f * (ca.friction + cb.friction) * 1.2f;
				if (mu > 0.f) {
					const NkVec2f rel = (a.pos - a.prec) - (b.pos - b.prec);
					const NkVec2f tang = rel - n * Dot(rel, n);
					const float32 lt = Len(tang);
					if (lt > 1.0e-9f) {
						const float32 k = (lt < mu * depth) ? 1.f : Minf(mu * depth / lt, 1.f);
						a.pos -= tang * (k * a.invMass / w);
						b.pos += tang * (k * b.invMass / w);
					}
				}
			});
			stats.contacts += contacts;
		}

		// =====================================================================
		// Couplage avec NkPhysicsWorld
		// =====================================================================
		void NkParticles2D::PrepareRigids(NkPhysicsWorld *world) noexcept {
			mRigids.Clear();
			mZones.Clear();
			mSupportPresent = false;
			for (uint32 c = 0; c < bodies.Size() && !mSupportPresent; ++c) {
				mSupportPresent = bodies[c].stableSupport;
			}
			if (world == nullptr) {
				return;
			}
			const float32 dtStep = 1.f / 30.f; // marge de la boite : un pas lent
			NkVector<NkRigidBody> &bodyR = world->Bodies();
			for (uint32 i = 0; i < bodyR.Size(); ++i) {
				NkRigidBody &b = bodyR[i];
				// 2026-09-29 : un declencheur n'est toujours pas REPOUSSANT, mais il
				// est garde a part pour les ZONES (DetectZones).
				const bool zone = (b.flags & NK_BodyFlags_Trigger) != 0u;
				const collision::NkShape s = NkTransformShape(b.restShape, b.position, b.orientation);
				Rigid r;
				r.body = &b;
				r.id = b.id;
				r.bodyAngle = 2.f * math::NkAtan2(b.orientation.z, b.orientation.w);
				r.type = static_cast<uint8>(b.type);
				switch (s.type) {
					case collision::NkShapeType::NK_ShapeType_Circle_2D:
					case collision::NkShapeType::NK_ShapeType_Sphere:
						r.shape = 0;
						r.center = NkVec2f(s.p0.x, s.p0.y);
						r.radius = s.radius;
						break;
					case collision::NkShapeType::NK_ShapeType_Box_2D:
						r.shape = 1;
						r.center = NkVec2f(s.p0.x, s.p0.y);
						r.half = NkVec2f(s.p1.x, s.p1.y);
						r.angle = s.rotation;
						break;
					case collision::NkShapeType::NK_ShapeType_Capsule_2D:
					case collision::NkShapeType::NK_ShapeType_Segment_2D:
						r.shape = 2;
						r.a = NkVec2f(s.p0.x, s.p0.y);
						r.b = NkVec2f(s.p1.x, s.p1.y);
						r.radius = s.type == collision::NkShapeType::NK_ShapeType_Segment_2D ? 0.f : s.radius;
						r.center = (r.a + r.b) * 0.5f;
						break;
					default:
						continue; // formes 3D et polygones : non couples (dit dans l'en-tete)
				}
				if (zone) {
					r.bodyPos = NkVec2f(b.position.x, b.position.y);
					// Sa boite englobante, sans marge de mouvement : une zone se juge
					// sur les positions finales du pas (DetectZones).
					float32 extZ = r.radius;
					if (r.shape == 1) {
						extZ = Len(r.half);
					} else if (r.shape == 2) {
						extZ = Len(r.b - r.a) * 0.5f + r.radius;
					}
					r.mnx = r.center.x - extZ;
					r.mny = r.center.y - extZ;
					r.mxx = r.center.x + extZ;
					r.mxy = r.center.y + extZ;
					mZones.PushBack(r);
					continue;
				}
				r.bodyPos = NkVec2f(b.position.x, b.position.y);
				const bool dyn = b.type == NkBodyType::NK_BodyType_Dynamic;
				const bool moves = b.type != NkBodyType::NK_BodyType_Static;
				r.velocity = moves ? NkVec2f(b.linearVelocity.x, b.linearVelocity.y) : NkVec2f(0.f, 0.f);
				r.omega = moves ? b.angularVelocity.z : 0.f;
				r.velocityPose = r.velocity;
				r.omegaPose = r.omega;
				r.invMass = dyn ? b.invMass : 0.f;
				r.invInertia = (dyn && (b.flags & NK_BodyFlags_Fixed_Rot) == 0u) ? b.invInertiaDiag.z : 0.f;
				r.friction = b.material.dynamicFriction;
				r.rebond = b.material.restitution;
				if (mSupportPresent && r.invMass > 0.f && r.invInertia > 0.f && r.shape != 3) {
					r.support = true;
					r.lPivot = r.bodyPos;
					r.lVel = r.velocity;
					r.lOmega = r.omega;
					r.gravity = NkVec2f(world->Config().gravity.x, world->Config().gravity.y) * b.gravityScale;
				}
				// Boite englobante de la forme sur tout le pas, gonflee d'une
				// particule : c'est elle qui choisit les cellules a visiter.
				float32 ext = r.radius;
				if (r.shape == 1) {
					ext = Len(r.half);
				} else if (r.shape == 2) {
					ext = Len(r.b - r.a) * 0.5f + r.radius;
				}
				const float32 displacement =
					Len(r.velocity) * dtStep + ext * (r.omega < 0.f ? -r.omega : r.omega) * dtStep;
				const float32 margin = ext + displacement + 0.25f;
				r.mnx = r.center.x - margin;
				r.mny = r.center.y - margin;
				r.mxx = r.center.x + margin;
				r.mxy = r.center.y + margin;
				mRigids.PushBack(r);
			}
		}

		void NkParticles2D::SolveRigids(float32 h, float32 t) noexcept {
			if (mRigids.Size() == 0) {
				return;
			}
			for (uint32 ri = 0; ri < mRigids.Size(); ++ri) {
				Rigid &r = mRigids[ri];
				// Pose du corps a la FIN de ce sous-pas, extrapolee de sa vitesse :
				// un corps qui bouge ne laisse pas les particules le traverser entre
				// deux pas du solveur rigide.
				// ⚠️ La vitesse du DEBUT du pas, pas celle que les impulses viennent
				// de lui donner : le solveur rigide annulera ces impulses contre le
				// sol, et une pose extrapolee avec elles faisait s'enfoncer la
				// matiere de 3 cm dans une caisse immobile -- puis l'en ejectait a
				// 13 m/s au sous-pas suivant (le blob REBONDISSAIT sur la caisse).
				// Mais la vitesse du debut SEULE oublie que la matiere pousse le
				// corps : la quantite de mouvement fuyait de 10,8 % (temoin q6).
				// Compromis mesure : moitie debut, moitie apres impulses -- q6 a
				// 9,9 %, u3 (blob sur caisse) stable. La rotation garde la vitesse
				// du debut : c'est elle qui produisait les pics angulaires.
				const float32 dA = r.omegaPose * t;
				const float32 cA = math::NkCos(dA);
				const float32 sA = math::NkSin(dA);
				const NkVec2f pivot = r.bodyPos + (r.velocityPose + (r.velocity - r.velocityPose) * 0.5f) * t;
				auto pose = [&](const NkVec2f &p) {
					// Fait tourner un point autour du pivot avec le corps.
					return pivot + Rot(p - r.bodyPos, cA, sA);
				};
				const NkVec2f center = pose(r.center);
				const NkVec2f A = pose(r.a);
				const NkVec2f B = pose(r.b);
				const float32 angle = r.angle + dA;
				const float32 cB = math::NkCos(angle);
				const float32 sB = math::NkSin(angle);
				NkRigidBody *bodyR = static_cast<NkRigidBody *>(r.body);

				r.contacts = 0;
				if (r.shape == 3) {
					r.contactsPrec = 1u;
					continue; // rigide present pour ses ATTACHES seulement (forme non couplee)
				}
				// Le jeu : la nature du contact, par le type du corps.
				const uint8 nature = r.type == static_cast<uint8>(NkBodyType::NK_BodyType_Static)
										 ? static_cast<uint8>(NK_ContactKindP2D_Static)
										 : (r.type == static_cast<uint8>(NkBodyType::NK_BodyType_Kinematic)
												? static_cast<uint8>(NK_ContactKindP2D_Kinematic)
												: static_cast<uint8>(NK_ContactKindP2D_Dynamic));
				ForCells(r.mnx, r.mny, r.mxx, r.mxy, [&](uint32 i) {
					NkParticle2D &p = particles[i];
					if (p.invMass == 0.f) {
						return;
					}
					const NkBodyP2D &cp = bodies[p.body];
					if (!cp.rigidCoupling) {
						return;
					}
					if (r.support && cp.stableSupport) {
						return; // SolveSupports s'en charge, juste apres
					}
					// --- contact cercle (particule) / forme -----------------------
					NkVec2f n;
					float32 depth = 0.f;
					NkVec2f point;
					if (r.shape == 0) {
						const NkVec2f d = p.pos - center;
						const float32 l2 = Len2(d);
						const float32 rr = r.radius + p.radius;
						if (l2 >= rr * rr) {
							return;
						}
						const float32 l = math::NkSqrt(l2);
						n = l > 1.0e-9f ? d / l : NkVec2f(0.f, 1.f);
						depth = rr - l;
						point = center + n * r.radius;
					} else if (r.shape == 1) {
						const NkVec2f loc = Rot(p.pos - center, cB, -sB);
						const NkVec2f q(Clampf(loc.x, -r.half.x, r.half.x), Clampf(loc.y, -r.half.y, r.half.y));
						NkVec2f dl = loc - q;
						float32 l2 = Len2(dl);
						NkVec2f nl;
						if (l2 > 1.0e-14f) {
							if (l2 >= p.radius * p.radius) {
								return;
							}
							const float32 l = math::NkSqrt(l2);
							nl = dl / l;
							depth = p.radius - l;
						} else {
							// Centre DANS la boite : on sort par la face la plus proche.
							const float32 fx = r.half.x - (loc.x < 0.f ? -loc.x : loc.x);
							const float32 fy = r.half.y - (loc.y < 0.f ? -loc.y : loc.y);
							if (fx < fy) {
								nl = NkVec2f(loc.x < 0.f ? -1.f : 1.f, 0.f);
								depth = fx + p.radius;
							} else {
								nl = NkVec2f(0.f, loc.y < 0.f ? -1.f : 1.f);
								depth = fy + p.radius;
							}
						}
						n = Rot(nl, cB, sB);
						point = center + Rot(q, cB, sB);
					} else {
						const NkVec2f ab = B - A;
						const float32 l2ab = Len2(ab);
						const float32 u = l2ab > 1.0e-12f ? Clampf(Dot(p.pos - A, ab) / l2ab, 0.f, 1.f) : 0.f;
						const NkVec2f nearby = A + ab * u;
						const NkVec2f d = p.pos - nearby;
						const float32 l2 = Len2(d);
						const float32 rr = r.radius + p.radius;
						if (l2 >= rr * rr) {
							return;
						}
						const float32 l = math::NkSqrt(l2);
						n = l > 1.0e-9f ? d / l : Perp(ab / Maxf(math::NkSqrt(l2ab), 1.0e-9f));
						depth = rr - l;
						point = nearby + n * r.radius;
					}

					// --- reponse ------------------------------------------------
					// POSITION : la particule sort de la forme (contrainte d'inegalite
					// PBD ; le corps ne bouge pas en position -- il n'est deplace que par
					// son solveur, a partir de sa vitesse).
					// QUANTITE DE MOUVEMENT : l'echange se fait sur la vitesse RELATIVE
					// d'approche, impulse par impulse, en tenant a jour la vitesse du
					// corps. ⚠️ MESURE (2026-09-29) : convertir la profondeur en impulse
					// (lambda / h) donnait a une caisse de 20 kg, posee au sol, 11 m/s
					// vers le bas sous un blob de 64 kg -- la caisse ne "voit" pas le sol
					// ici --, elle s'enfoncait de 19 cm, rebondissait, et le blob
					// remontait de 70 cm avant d'ejecter la caisse a 10 m.
					const NkVec2f vP = (p.pos - p.prec) / h;
					const NkVec2f arm = point - pivot;
					const float32 rn = Cross(arm, n);
					// PARTAGE DE MASSE : N particules qui touchent le corps au meme
					// sous-pas le voient chacune N fois plus lourd. Sans lui, les
					// impulses sequentielles d'un seul passage se contredisaient (le bras
					// de levier change d'une particule a l'autre) : mesure, une caisse
					// sous un blob prenait +/- 11 rad/s d'une image a l'autre.
					const float32 shared = static_cast<float32>(r.contactsPrec > 1u ? r.contactsPrec : 1u);
					const float32 wB = (r.invMass + rn * rn * r.invInertia) / shared;
					r.contacts++;
					const float32 wP = p.invMass;
					const float32 lambda = depth / (wP + wB);
					p.pos += n * (lambda * wP);
					p.contact = true;
					p.normal = n;
					stats.rigidContacts++;
					RecordContact(i, nature, n, r.id);
					RecordPair(cp.id, r.id, NkEventKindP2D::NK_EventKindP2D_Rigid);

					// Frottement de la particule, relatif au point du corps.
					const NkVec2f vPoint = r.velocity + Perp(arm) * r.omega;
					const float32 mu = 0.5f * (cp.friction + r.friction) * 1.5f;
					if (mu > 0.f) {
						const NkVec2f disp = (p.pos - p.prec) - vPoint * h;
						const NkVec2f tang = disp - n * Dot(disp, n);
						const float32 lt = Len(tang);
						if (lt > 1.0e-9f) {
							const float32 k = (lt < mu * depth) ? 1.f : Minf(mu * depth / lt, 1.f);
							p.pos -= tang * (k * wP / (wP + wB));
						}
					}

					if (bodyR != nullptr && r.invMass > 0.f) {
						const NkVec2f vRel = vP - vPoint;
						const float32 vn = Dot(vRel, n);
						if (vn < 0.f) {
							const float32 jn = -vn / (wP + wB); // sur la particule, selon +n
							NkVec2f J = n * jn;
							const NkVec2f vt = vRel - n * vn;
							const float32 lvt = Len(vt);
							if (lvt > 1.0e-9f && mu > 0.f) {
								const float32 jt = Minf(lvt / (wP + wB), mu * jn);
								J -= vt * (jt / lvt);
							}
							// Le corps recoit l'oppose -- et on tient a jour SA vitesse
							// pour les particules suivantes (impulses sequentielles).
							const NkVec2f Jb = NkVec2f(-J.x, -J.y);
							NkApplyImpulseAtPoint(*bodyR, NkVec3f(Jb.x, Jb.y, 0.f), NkVec3f(point.x, point.y, 0.f));
							r.velocity += Jb * r.invMass;
							r.omega += Cross(arm, Jb) * r.invInertia;
							bodyR->flags &= ~static_cast<uint32>(NK_BodyFlags_Sleeping);
							bodyR->sleepTimer = 0.f;
						}
					}
				});
				r.contactsPrec = r.contacts;
			}
		}

		// Un APPUI : une caisse posee sur un pont. Le contact d'avant tire l'impulse de la VITESSE d'approche et la
		// poussee de la PROFONDEUR : action et reaction inegales, et il ne passe que si la caisse approche. Une caisse
		// posee sur une matiere mobile n'avait donc aucun etat de repos (elle rebondissait de 0,5 a 1,5 m/s). Ici le
		// rigide a une pose et une vitesse LOCALES au pas : a chaque sous-pas, gravite puis deplacement, puis chaque
		// contact corrige la particule ET la pose locale (XPBD a deux cotes, sans partage de masse ni rebond), et la
		// vitesse locale se relit sur le deplacement. A la fin du pas (FinishSupports) le vrai corps ne recoit qu'UNE
		// variation de vitesse. `position` du corps n'est jamais ecrite : seul son solveur le deplace.
		void NkParticles2D::SolveSupports(float32 h) noexcept {
			if (!mSupportPresent) {
				return;
			}
			for (uint32 ri = 0; ri < mRigids.Size(); ++ri) {
				Rigid &r = mRigids[ri];
				if (!r.support) {
					continue;
				}
				r.lVel += r.gravity * h;
				const NkVec2f pivotPrec = r.lPivot;
				const float32 anglePrec = r.lAngle;
				r.lPivot += r.lVel * h;
				r.lAngle += r.lOmega * h;
				const uint8 nature = static_cast<uint8>(NK_ContactKindP2D_Dynamic);
				ForCells(r.mnx, r.mny, r.mxx, r.mxy, [&](uint32 i) {
					NkParticle2D &p = particles[i];
					if (p.invMass == 0.f) {
						return;
					}
					const NkBodyP2D &cp = bodies[p.body];
					if (!cp.rigidCoupling || !cp.stableSupport) {
						return;
					}
					const float32 dA = r.lAngle;
					const float32 cA = math::NkCos(dA);
					const float32 sA = math::NkSin(dA);
					auto pose = [&](const NkVec2f &q) {
						// Fait tourner un point autour du pivot avec le corps.
						return r.lPivot + Rot(q - r.bodyPos, cA, sA);
					};
					const NkVec2f center = pose(r.center);
					const float32 angle = r.angle + dA;
					const float32 cB = math::NkCos(angle);
					const float32 sB = math::NkSin(angle);
					NkVec2f n;
					float32 depth = 0.f;
					NkVec2f point;
					if (r.shape == 0) {
						const NkVec2f d = p.pos - center;
						const float32 l2 = Len2(d);
						const float32 rr = r.radius + p.radius;
						if (l2 >= rr * rr) {
							return;
						}
						const float32 l = math::NkSqrt(l2);
						n = l > 1.0e-9f ? d / l : NkVec2f(0.f, 1.f);
						depth = rr - l;
						point = center + n * r.radius;
					} else if (r.shape == 1) {
						const NkVec2f loc = Rot(p.pos - center, cB, -sB);
						const NkVec2f q(Clampf(loc.x, -r.half.x, r.half.x), Clampf(loc.y, -r.half.y, r.half.y));
						const NkVec2f dl = loc - q;
						const float32 l2 = Len2(dl);
						NkVec2f nl;
						if (l2 > 1.0e-14f) {
							if (l2 >= p.radius * p.radius) {
								return;
							}
							const float32 l = math::NkSqrt(l2);
							nl = dl / l;
							depth = p.radius - l;
						} else {
							const float32 fx = r.half.x - (loc.x < 0.f ? -loc.x : loc.x);
							const float32 fy = r.half.y - (loc.y < 0.f ? -loc.y : loc.y);
							if (fx < fy) {
								nl = NkVec2f(loc.x < 0.f ? -1.f : 1.f, 0.f);
								depth = fx + p.radius;
							} else {
								nl = NkVec2f(0.f, loc.y < 0.f ? -1.f : 1.f);
								depth = fy + p.radius;
							}
						}
						n = Rot(nl, cB, sB);
						point = center + Rot(q, cB, sB);
					} else {
						const NkVec2f A = pose(r.a);
						const NkVec2f ab = pose(r.b) - A;
						const float32 l2ab = Len2(ab);
						const float32 u = l2ab > 1.0e-12f ? Clampf(Dot(p.pos - A, ab) / l2ab, 0.f, 1.f) : 0.f;
						const NkVec2f nearby = A + ab * u;
						const NkVec2f d = p.pos - nearby;
						const float32 l2 = Len2(d);
						const float32 rr = r.radius + p.radius;
						if (l2 >= rr * rr) {
							return;
						}
						const float32 l = math::NkSqrt(l2);
						n = l > 1.0e-9f ? d / l : Perp(ab / Maxf(math::NkSqrt(l2ab), 1.0e-9f));
						depth = rr - l;
						point = nearby + n * r.radius;
					}
					// Contact a deux cotes : la particule monte de lambda*wP, le rigide descend de lambda*wB (rotation
					// comprise).
					const NkVec2f arm = point - r.lPivot;
					const float32 rn = Cross(arm, n);
					const float32 wB = r.invMass + rn * rn * r.invInertia;
					const float32 wP = p.invMass;
					const float32 lambda = depth / (wP + wB);
					p.pos += n * (lambda * wP);
					r.lPivot -= n * (lambda * r.invMass);
					r.lAngle -= rn * lambda * r.invInertia;
					r.supportTouches = true;
					p.normal = n; // p.contact reste faux : pas de rebond de la particule (UpdateVelocities)
					stats.rigidContacts++;
					RecordContact(i, nature, n, r.id);
					RecordPair(cp.id, r.id, NkEventKindP2D::NK_EventKindP2D_Rigid);

					// Frottement en position, borne comme celui des particules (mu x profondeur), partage par les
					// masses.
					const float32 mu = 0.5f * (cp.friction + r.friction) * 1.5f;
					if (mu > 0.f) {
						const NkVec2f arm2 = point - r.lPivot;
						const NkVec2f bodyDisp = (r.lPivot - pivotPrec) + Perp(arm2) * (r.lAngle - anglePrec);
						const NkVec2f disp = (p.pos - p.prec) - bodyDisp;
						const NkVec2f tang = disp - n * Dot(disp, n);
						const float32 lt = Len(tang);
						if (lt > 1.0e-9f) {
							const float32 k = (lt < mu * depth) ? 1.f : Minf(mu * depth / lt, 1.f);
							const float32 w = wP + r.invMass;
							p.pos -= tang * (k * wP / w);
							r.lPivot += tang * (k * r.invMass / w);
						}
					}
				});
				r.lVel = (r.lPivot - pivotPrec) * (1.f / h);
				r.lOmega = (r.lAngle - anglePrec) * (1.f / h);
			}
		}

		void NkParticles2D::FinishSupports(float32 dt) noexcept {
			if (!mSupportPresent || dt <= 0.f) {
				return;
			}
			for (uint32 ri = 0; ri < mRigids.Size(); ++ri) {
				const Rigid &r = mRigids[ri];
				NkRigidBody *c = static_cast<NkRigidBody *>(r.body);
				if (!r.supportTouches || c == nullptr) {
					continue;
				}
				// Le solveur rigide ajoutera g*dt apres nous : on le retire d'avance, pour que sa vitesse de fin de pas
				// soit exactement le deplacement local sur le pas.
				const NkVec2f dv = (r.lPivot - r.bodyPos) * (1.f / dt) - r.velocityPose - r.gravity * dt;
				const float32 dw = r.lAngle / dt - r.omegaPose;
				c->linearVelocity.x += dv.x;
				c->linearVelocity.y += dv.y;
				c->angularVelocity.z += dw;
				c->flags &= ~static_cast<uint32>(NK_BodyFlags_Sleeping);
				c->sleepTimer = 0.f;
			}
		}

		void NkParticles2D::Contact(NkParticle2D &p, const NkVec2f &n, float32 depth, float32 friction) noexcept {
			p.pos += n * depth;
			p.contact = true;
			p.normal = n;
			RecordContact(static_cast<uint32>(&p - particles.Data()), NK_ContactKindP2D_Limits, n, 0u);
			const float32 mu = friction * 1.5f;
			if (mu <= 0.f) {
				return;
			}
			const NkVec2f disp = p.pos - p.prec;
			const NkVec2f tang = disp - n * Dot(disp, n);
			const float32 lt = Len(tang);
			if (lt < 1.0e-9f) {
				return;
			}
			const float32 k = (lt < mu * depth) ? 1.f : Minf(mu * depth / lt, 1.f);
			p.pos -= tang * k;
		}

		void NkParticles2D::SolveLimits() noexcept {
			const NkLimits2D &L = settings.limits;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkParticle2D &p = particles[i];
				if (!L.active) {
					continue;
				}
				if (p.invMass == 0.f || !bodies[p.body].active) {
					continue;
				}
				const float32 r = p.radius;
				const float32 f = bodies[p.body].friction;
				const bool onGround = L.walls || (p.pos.x > L.left && p.pos.x < L.right);
				if (onGround && p.pos.y < L.bottom + r && p.prec.y > L.bottom - r * 2.f) {
					Contact(p, NkVec2f(0.f, 1.f), L.bottom + r - p.pos.y, f);
				}
				if (L.walls) {
					if (p.pos.x < L.left + r) {
						Contact(p, NkVec2f(1.f, 0.f), L.left + r - p.pos.x, f);
					}
					if (p.pos.x > L.right - r) {
						Contact(p, NkVec2f(-1.f, 0.f), p.pos.x - (L.right - r), f);
					}
				}
				if (L.ceiling && p.pos.y > L.top - r) {
					Contact(p, NkVec2f(0.f, -1.f), p.pos.y - (L.top - r), f);
				}
			}
		}

		void NkParticles2D::UpdateVelocities(float32 h) noexcept {
			const float32 invH = 1.f / h;
			const float32 vMax = 80.f;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkParticle2D &p = particles[i];
				if (!bodies[p.body].active) {
					// Eteint : exactement ou il etait, sans vitesse (voir NkBodyP2D::actif).
					p.pos = p.prec;
					p.vel = NkVec2f(0.f, 0.f);
					p.contact = false;
					continue;
				}
				if (p.pinned || p.invMass == 0.f) {
					if (!p.grabbed) {
						p.pos = p.prec;
					}
					p.vel = NkVec2f(0.f, 0.f);
					p.contact = false;
					continue;
				}
				NkVec2f v = (p.pos - p.prec) * invH;
				if (p.contact) {
					const float32 vnBefore = Dot(p.vel, p.normal);
					if (vnBefore < -0.8f) {
						const float32 vn = Dot(v, p.normal);
						v += p.normal * (-bodies[p.body].rebond * vnBefore - vn);
					}
				}
				const float32 l2 = Len2(v);
				if (l2 > vMax * vMax) {
					v *= vMax / math::NkSqrt(l2);
				}
				if (!Finished(v.x) || !Finished(v.y) || !Finished(p.pos.x) || !Finished(p.pos.y)) {
					// Garde-fou : une particule empoisonnee contaminerait ses
					// voisines en un sous-pas. On la ramene a son dernier etat sain.
					p.pos = (Finished(p.prec.x) && Finished(p.prec.y)) ? p.prec : NkVec2f(0.f, 1.f);
					v = NkVec2f(0.f, 0.f);
				}
				p.vel = v;
				p.contact = false;
			}
		}

		void NkParticles2D::Viscosity() noexcept {
			const float32 hF = mFluid[0].h;
			const float32 hF2 = hF * hF;
			const uint32 n = static_cast<uint32>(particles.Size());
			bool fluid = false;
			for (uint32 i = 0; i < n && !fluid; ++i) {
				fluid = mIsFluid[i] != 0;
			}
			if (!fluid) {
				return;
			}
			mTmpV2.Resize(n);
			mTmpF.Resize(n);
			for (uint32 i = 0; i < n; ++i) {
				mTmpV2[i] = NkVec2f(0.f, 0.f);
				mTmpF[i] = 0.f;
			}
			ForPairs([&](uint32 i, uint32 j) {
				if (!mIsFluid[i] || !mIsFluid[j]) {
					return;
				}
				const NkParticle2D &a = particles[i];
				const NkParticle2D &b = particles[j];
				const float32 r2 = Len2(b.pos - a.pos);
				if (r2 >= hF2) {
					return;
				}
				const float32 q = 1.f - math::NkSqrt(r2) / hF;
				const NkVec2f dv = b.vel - a.vel;
				mTmpV2[i] += dv * q;
				mTmpV2[j] -= dv * q;
				mTmpF[i] += q;
				mTmpF[j] += q;
			});
			for (uint32 i = 0; i < n; ++i) {
				if (mTmpF[i] <= 0.f) {
					continue;
				}
				NkParticle2D &p = particles[i];
				if (p.invMass == 0.f) {
					continue;
				}
				// Moyenne ponderee : jamais plus que "prendre la vitesse du
				// voisinage", donc stable quelle que soit la viscosite choisie.
				const float32 c = Clampf(bodies[p.body].viscosity, 0.f, 0.5f);
				p.vel += mTmpV2[i] * (c / Maxf(mTmpF[i], 1.f));
			}
		}

		void NkParticles2D::DampLinks() noexcept {
			for (uint32 li = 0; li < links.Size(); ++li) {
				const NkLink2D &l = links[li];
				if (l.broken) {
					continue;
				}
				const float32 k = bodies[l.body].damping;
				if (k <= 0.f) {
					continue;
				}
				NkParticle2D &a = particles[l.a];
				NkParticle2D &b = particles[l.b];
				const float32 w = a.invMass + b.invMass;
				if (w <= 0.f || !bodies[a.body].active || !bodies[b.body].active) {
					continue;
				}
				const NkVec2f d = b.pos - a.pos;
				const float32 len = Len(d);
				if (len < 1.0e-8f) {
					continue;
				}
				const NkVec2f n = d / len;
				const float32 dv = Dot(b.vel - a.vel, n) * Clampf(k, 0.f, 1.f);
				a.vel += n * (dv * a.invMass / w);
				b.vel -= n * (dv * b.invMass / w);
			}
		}

		void NkParticles2D::Weld() noexcept {
			if (!settings.weld || !mGridValid || mSort.Size() != particles.Size()) {
				return;
			}
			ForPairs([&](uint32 i, uint32 j) {
				NkParticle2D &a = particles[i];
				NkParticle2D &b = particles[j];
				const NkBodyP2D &ca = bodies[a.body];
				const NkBodyP2D &cb = bodies[b.body];
				if (ca.mat != cb.mat || !NkIsWeldableP2D(ca.mat)) {
					return;
				}
				if (a.nbNeighbors >= 6 || b.nbNeighbors >= 6) {
					return;
				}
				const float32 s = 0.5f * (ca.spacing + cb.spacing);
				const float32 r2 = Len2(b.pos - a.pos);
				if (ca.mat == NkMaterialP2D::NK_MaterialP2D_Atoms) {
					// Un atome ne se lie qu'a un voisin PROCHE et LENT : c'est ce qui
					// fait recristalliser un metal refroidi, et pas un gaz.
					if (r2 > (1.08f * s) * (1.08f * s) || Len2(a.vel - b.vel) > 0.7f * 0.7f) {
						return;
					}
					if (Link(i, j, s)) {
						stats.welds++;
					}
				} else {
					if (r2 > (1.2f * s) * (1.2f * s)) {
						return;
					}
					if (Link(i, j, Clampf(math::NkSqrt(r2), 0.9f * s, 1.1f * s))) {
						stats.welds++;
					}
				}
			});
		}

		void NkParticles2D::PurgeLinks() noexcept {
			uint32 w = 0;
			for (uint32 i = 0; i < links.Size(); ++i) {
				const NkLink2D &l = links[i];
				if (l.broken && !NkIsGridP2D(bodies[l.body].mat)) {
					continue;
				}
				links[w++] = l;
			}
			links.Resize(w);
			mBrokenPurgeable = 0;
			RecomputeRanges();
		}

		void NkParticles2D::Compact(const NkVector<uint8> &garder) noexcept {
			const uint32 n = static_cast<uint32>(particles.Size());
			NkVector<uint32> remap;
			remap.Resize(n);
			uint32 w = 0;
			for (uint32 i = 0; i < n; ++i) {
				remap[i] = garder[i] ? w++ : NK_P2D_NONE;
			}
			for (uint32 i = 0; i < n; ++i) {
				if (remap[i] == NK_P2D_NONE) {
					continue;
				}
				NkParticle2D p = particles[i];
				uint8 nv = 0;
				for (uint8 k = 0; k < p.nbNeighbors; ++k) {
					const uint32 v = remap[p.neighbors[k]];
					if (v != NK_P2D_NONE) {
						p.neighbors[nv++] = v;
					}
				}
				p.nbNeighbors = nv;
				particles[remap[i]] = p;
			}
			particles.Resize(w);

			uint32 wl = 0;
			for (uint32 i = 0; i < links.Size(); ++i) {
				NkLink2D l = links[i];
				if (remap[l.a] == NK_P2D_NONE || remap[l.b] == NK_P2D_NONE) {
					continue;
				}
				l.a = remap[l.a];
				l.b = remap[l.b];
				links[wl++] = l;
			}
			links.Resize(wl);

			// Corps devenus vides.
			NkVector<uint32> count;
			count.Resize(bodies.Size());
			for (uint32 c = 0; c < bodies.Size(); ++c) {
				count[c] = 0;
			}
			for (uint32 i = 0; i < particles.Size(); ++i) {
				count[particles[i].body]++;
			}
			NkVector<uint32> remapC;
			remapC.Resize(bodies.Size());
			uint32 wc = 0;
			for (uint32 c = 0; c < bodies.Size(); ++c) {
				if (count[c] == 0) {
					remapC[c] = NK_P2D_NONE;
					continue;
				}
				remapC[c] = wc;
				bodies[wc++] = bodies[c];
			}
			bodies.Resize(wc);
			for (uint32 i = 0; i < particles.Size(); ++i) {
				particles[i].body = remapC[particles[i].body];
			}
			for (uint32 i = 0; i < links.Size(); ++i) {
				NkLink2D &l = links[i];
				l.body = remapC[l.body] == NK_P2D_NONE ? particles[l.a].body : remapC[l.body];
			}

			// Le jeu (2026-09-29) : attaches, parties, saisies par pointeur et
			// contacts du pas SUIVENT leurs particules ; la saisie historique, elle,
			// est lachee comme avant (ligne suivante).
			RemapGame(remap);
			GrabEnd();
			mGridValid = false;
			RecomputeRanges();
			// Un ballon ampute n'est plus un anneau : il se degonfle.
			for (uint32 c = 0; c < bodies.Size(); ++c) {
				if (bodies[c].mat == NkMaterialP2D::NK_MaterialP2D_Balloon &&
					bodies[c].count != static_cast<uint32>(bodies[c].nx)) {
					bodies[c].pressure = 0.f;
				}
			}
		}

		// =====================================================================
		// Requetes
		// =====================================================================
		int32 NkParticles2D::NearestParticle(const NkVec2f &p, float32 radiusMax) const noexcept {
			int32 bestDist2 = -1;
			float32 best = radiusMax * radiusMax;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				if (!bodies[particles[i].body].active) {
					continue; // un corps eteint ne se prend pas
				}
				const float32 r = particles[i].radius;
				const float32 d2 = Len2(particles[i].pos - p) - r * r;
				if (d2 < best) {
					best = d2;
					bestDist2 = static_cast<int32>(i);
				}
			}
			return bestDist2;
		}

		int32 NkParticles2D::BodyIndex(uint32 id) const noexcept {
			if (id == 0) {
				return -1;
			}
			for (uint32 c = 0; c < bodies.Size(); ++c) {
				if (bodies[c].id == id) {
					return static_cast<int32>(c);
				}
			}
			return -1;
		}

		NkVec2f NkParticles2D::BodyCenter(uint32 ci) const noexcept {
			const NkBodyP2D &c = bodies[ci];
			NkVec2f s(0.f, 0.f);
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				s += particles[i].pos;
			}
			return c.count > 0 ? s / static_cast<float32>(c.count) : s;
		}

		NkVec2f NkParticles2D::BodyVelocity(uint32 ci) const noexcept {
			const NkBodyP2D &c = bodies[ci];
			NkVec2f s(0.f, 0.f);
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				s += particles[i].vel;
			}
			return c.count > 0 ? s / static_cast<float32>(c.count) : s;
		}

		void NkParticles2D::BodyBox(uint32 ci, NkVec2f &mn, NkVec2f &mx) const noexcept {
			const NkBodyP2D &c = bodies[ci];
			mn = NkVec2f(1.0e9f, 1.0e9f);
			mx = NkVec2f(-1.0e9f, -1.0e9f);
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				const NkParticle2D &p = particles[i];
				mn.x = Minf(mn.x, p.pos.x - p.radius);
				mn.y = Minf(mn.y, p.pos.y - p.radius);
				mx.x = Maxf(mx.x, p.pos.x + p.radius);
				mx.y = Maxf(mx.y, p.pos.y + p.radius);
			}
		}

		uint32 NkParticles2D::ActiveLinks() const noexcept {
			uint32 n = 0;
			for (uint32 i = 0; i < links.Size(); ++i) {
				n += links[i].broken ? 0u : 1u;
			}
			return n;
		}

		uint32 NkParticles2D::BodyActiveLinks(uint32 ci) const noexcept {
			uint32 n = 0;
			for (uint32 i = 0; i < links.Size(); ++i) {
				n += (!links[i].broken && links[i].body == ci) ? 1u : 0u;
			}
			return n;
		}

		// =====================================================================
		// Editions
		// =====================================================================
		void NkParticles2D::RemoveBody(uint32 ci) noexcept {
			if (ci >= bodies.Size()) {
				return;
			}
			NkVector<uint8> garder;
			garder.Resize(particles.Size());
			for (uint32 i = 0; i < particles.Size(); ++i) {
				garder[i] = particles[i].body == ci ? 0u : 1u;
			}
			Compact(garder);
		}

		uint32 NkParticles2D::Erase(const NkVec2f &p, float32 radius) noexcept {
			NkVector<uint8> garder;
			garder.Resize(particles.Size());
			NkVector<uint8> whole;
			whole.Resize(bodies.Size());
			for (uint32 c = 0; c < bodies.Size(); ++c) {
				whole[c] = 0;
			}
			bool touching = false;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				garder[i] = 1;
				const NkParticle2D &q = particles[i];
				if (Len2(q.pos - p) > (radius + q.radius) * (radius + q.radius)) {
					continue;
				}
				const NkMaterialP2D m = bodies[q.body].mat;
				if (NkIsFluidP2D(m) || m == NkMaterialP2D::NK_MaterialP2D_Sand ||
					m == NkMaterialP2D::NK_MaterialP2D_Atoms) {
					garder[i] = 0;
				} else {
					whole[q.body] = 1;
				}
				touching = true;
			}
			if (!touching) {
				return 0;
			}
			uint32 n = 0;
			for (uint32 i = 0; i < particles.Size(); ++i) {
				if (whole[particles[i].body]) {
					garder[i] = 0;
				}
				n += garder[i] ? 0u : 1u;
			}
			Compact(garder);
			return n;
		}

		uint32 NkParticles2D::Cut(const NkVec2f &a, const NkVec2f &b) noexcept {
			uint32 n = 0;
			for (uint32 i = 0; i < links.Size(); ++i) {
				NkLink2D &l = links[i];
				if (l.broken) {
					continue;
				}
				if (!SegmentsCross(particles[l.a].pos, particles[l.b].pos, a, b)) {
					continue;
				}
				l.broken = true;
				++n;
				NkBodyP2D &c = bodies[l.body];
				if (l.kind == NkLinkKind2D::NK_LinkKind2D_Link) {
					RemoveNeighbor(l.a, l.b);
				}
				if (!NkIsGridP2D(c.mat)) {
					mBrokenPurgeable++;
				}
				if (c.mat == NkMaterialP2D::NK_MaterialP2D_Balloon) {
					c.pressure = 0.f;
				}
			}
			rupturesTotal += n;
			return n;
		}

		void NkParticles2D::Explosion(const NkVec2f &c, float32 radius, float32 velocity) noexcept {
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkParticle2D &p = particles[i];
				if (p.invMass == 0.f) {
					continue;
				}
				const NkVec2f d = p.pos - c;
				const float32 l = Len(d);
				if (l >= radius) {
					continue;
				}
				const NkVec2f dir = l > 1.0e-6f ? d / l : NkVec2f(0.f, 1.f);
				const float32 att = 1.f - l / radius;
				p.vel += dir * (velocity * att * att);
			}
		}

		void NkParticles2D::Magnet(const NkVec2f &c, float32 radius, float32 acceleration, float32 dt) noexcept {
			for (uint32 i = 0; i < particles.Size(); ++i) {
				NkParticle2D &p = particles[i];
				if (p.invMass == 0.f) {
					continue;
				}
				const NkVec2f d = c - p.pos;
				const float32 l = Len(d);
				if (l >= radius || l < 1.0e-5f) {
					continue;
				}
				const float32 att = 1.f - l / radius;
				p.vel += d / l * (acceleration * att * dt);
				// Un aimant qui ne freine pas fait osciller la matiere autour de son
				// centre a l'infini : on dissipe un peu, pres du coeur.
				p.vel *= 1.f - 2.5f * att * dt;
			}
		}

		void NkParticles2D::Translate(uint32 ci, const NkVec2f &delta) noexcept {
			const NkBodyP2D &c = bodies[ci];
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				particles[i].pos += delta;
				particles[i].prec += delta;
			}
		}

		void NkParticles2D::ApplyVelocity(uint32 ci, const NkVec2f &v) noexcept {
			const NkBodyP2D &c = bodies[ci];
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				if (particles[i].invMass > 0.f) {
					particles[i].vel = v;
				}
			}
		}

		void NkParticles2D::TogglePin(uint32 i) noexcept {
			if (i >= particles.Size()) {
				return;
			}
			NkParticle2D &p = particles[i];
			p.pinned = !p.pinned;
			p.invMass = p.pinned ? 0.f : (p.mass > 0.f ? 1.f / p.mass : 0.f);
			p.vel = NkVec2f(0.f, 0.f);
		}

		void NkParticles2D::PinBody(uint32 ci, bool pinned) noexcept {
			const NkBodyP2D &c = bodies[ci];
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				NkParticle2D &p = particles[i];
				p.pinned = pinned;
				p.invMass = pinned ? 0.f : (p.mass > 0.f ? 1.f / p.mass : 0.f);
				p.vel = NkVec2f(0.f, 0.f);
			}
		}

		void NkParticles2D::ApplyMass(uint32 ci) noexcept {
			const NkBodyP2D &c = bodies[ci];
			const float32 m = Maxf(c.particleMass, 0.001f);
			for (uint32 i = c.start; i < c.start + c.count; ++i) {
				NkParticle2D &p = particles[i];
				p.mass = m;
				p.invMass = p.pinned ? 0.f : 1.f / m;
			}
		}

		bool NkParticles2D::GrabStart(const NkVec2f &p, float32 radius) noexcept {
			GrabEnd();
			for (uint32 i = 0; i < particles.Size(); ++i) {
				if (bodies[particles[i].body].active && Len2(particles[i].pos - p) <= radius * radius) {
					mGrabbed.PushBack(i);
				}
			}
			if (mGrabbed.Size() == 0) {
				const int32 k = NearestParticle(p, radius * 2.5f);
				if (k < 0) {
					return false;
				}
				mGrabbed.PushBack(static_cast<uint32>(k));
			}
			mGrabbedOffset.Resize(mGrabbed.Size());
			for (uint32 k = 0; k < mGrabbed.Size(); ++k) {
				NkParticle2D &q = particles[mGrabbed[k]];
				// Decalage RESSERRE : on tient une poignee de matiere, pas un moule
				// rigide. Un fluide se laisse ainsi etirer.
				mGrabbedOffset[k] = (q.pos - p) * 0.6f;
				q.grabbed = true;
			}
			mGrabTarget = p;
			return true;
		}

		void NkParticles2D::GrabTo(const NkVec2f &p) noexcept {
			mGrabTarget = p;
		}

		void NkParticles2D::GrabEnd() noexcept {
			for (uint32 k = 0; k < mGrabbed.Size(); ++k) {
				if (mGrabbed[k] < particles.Size()) {
					particles[mGrabbed[k]].grabbed = false;
				}
			}
			mGrabbed.Clear();
			mGrabbedOffset.Clear();
		}

	} // namespace physics
} // namespace nkentseu
