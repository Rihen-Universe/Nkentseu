// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCloth.cpp — tissu XPBD sur le CPU. Formules et sources : NkCloth.h.
// =============================================================================
#include "NKPhysics/NkCloth.h"
#include "NKPhysics/NkPhysicsWorld.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace physics {

		// clang-format off
		// L'ordre d'origine des déclarations est gardé.
		using nkentseu::math::NkSqrt;
		using nkentseu::math::NkMin;
		using nkentseu::math::NkMax;
		// clang-format on

		// ── Construction ─────────────────────────────────────────────────────
		void NkCloth::Clear() {
			mPos.Clear();
			mPrev.Clear();
			mVel.Clear();
			mNormal.Clear();
			mInvMass.Clear();
			mMass.Clear();
			mMassDry.Clear();
			mWet.Clear();
			mContact.Clear();
			mContactN.Clear();
			mCA.Clear();
			mCB.Clear();
			mRest.Clear();
			mLambda.Clear();
			mKind.Clear();
			mBendMid.Clear(); // (04/12/2026) refait au premier amortissement de flexion
			mAdjStart.Clear();
			mAdjIdx.Clear();
			mPairA.Clear();
			mPairB.Clear();
			mPairBase.Clear();
			mShiftCol.Clear(); // (04/12/2026) contactNoInjectionVelocity
			mShiftColN.Clear();
			mShiftColRel.Clear();
			mShiftPair.Clear();
			mShiftPairs.Clear();
			mPinTarget.Clear();
			mPinStart.Clear();
			mPinHas.Clear();
			mTri.Clear();
			collidersPrev.Clear();
			mAdjDirty = true;
			mGridW = mGridH = 0;
			mStats = NkClothStats{};
		}

		uint32 NkCloth::AddParticle(const NkVec3f &p, float32 mass) {
			mPos.PushBack(p);
			mPrev.PushBack(p);
			mVel.PushBack(NkVec3f{0.f, 0.f, 0.f});
			mNormal.PushBack(NkVec3f{0.f, 1.f, 0.f});
			mMass.PushBack(mass);
			mMassDry.PushBack(mass);
			mWet.PushBack(0.f);
			mInvMass.PushBack(mass > 0.f ? 1.f / mass : 0.f);
			mContact.PushBack((uint8)0);
			mContactN.PushBack(NkVec3f{0.f, 1.f, 0.f});
			mPinTarget.PushBack(p);
			mPinStart.PushBack(p);
			mPinHas.PushBack((uint8)0);
			return (uint32)mPos.Size() - 1u;
		}

		void NkCloth::AddDistance(uint32 a, uint32 b, Kind kind) {
			if (a >= (uint32)mPos.Size() || b >= (uint32)mPos.Size() || a == b)
				return;
			mCA.PushBack(a);
			mCB.PushBack(b);
			mRest.PushBack((mPos[a] - mPos[b]).Len());
			mLambda.PushBack(0.f);
			mKind.PushBack((uint8)kind);
			mAdjDirty = true;
		}

		void NkCloth::BuildGrid(uint32 nx, uint32 ny, const NkVec3f &origin, const NkVec3f &du, const NkVec3f &dv,
								float32 totalMass) {
			Clear();
			if (nx < 2 || ny < 2)
				return;
			mGridW = nx;
			mGridH = ny;
			const float32 m = totalMass / (float32)(nx * ny);
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i)
					AddParticle(origin + du * (float32)i + dv * (float32)j, m);
			// structurelles : arêtes en i et en j
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (i + 1 < nx)
						AddDistance(GridIndex(i, j), GridIndex(i + 1, j), NK_Cloth_Structural);
					if (j + 1 < ny)
						AddDistance(GridIndex(i, j), GridIndex(i, j + 1), NK_Cloth_Structural);
				}
			// cisaillement : les deux diagonales de chaque quad
			for (uint32 j = 0; j + 1 < ny; ++j)
				for (uint32 i = 0; i + 1 < nx; ++i) {
					AddDistance(GridIndex(i, j), GridIndex(i + 1, j + 1), NK_Cloth_Shear);
					AddDistance(GridIndex(i + 1, j), GridIndex(i, j + 1), NK_Cloth_Shear);
				}
			// flexion : sommets à deux arêtes d'écart (Provot 1995)
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (i + 2 < nx)
						AddDistance(GridIndex(i, j), GridIndex(i + 2, j), NK_Cloth_Bend);
					if (j + 2 < ny)
						AddDistance(GridIndex(i, j), GridIndex(i, j + 2), NK_Cloth_Bend);
				}
		}

		void NkCloth::BuildPinRings() {
			const uint32 n = (uint32)mPos.Size();
			mPinRing.Resize(n);
			uint8 *R = mPinRing.Data();
			for (uint32 i = 0; i < n; ++i)
				R[i] = 255u;
			if (mAdjDirty)
				BuildAdjacency();
			// parcours en largeur depuis toutes les épingles, sur l'adjacence des contraintes
			NkVector<uint32> front, next;
			const float32 *W = mInvMass.Data();
			for (uint32 i = 0; i < n; ++i)
				if (W[i] <= 0.f) {
					R[i] = 0u;
					front.PushBack(i);
				}
			const uint32 *S = mAdjStart.Data(), *A = mAdjIdx.Data();
			uint8 ring = 0;
			while (!front.Empty() && ring < 254u) {
				++ring;
				next.Clear();
				for (uint32 q = 0; q < (uint32)front.Size(); ++q) {
					const uint32 a = front[q];
					for (uint32 e = S[a]; e < S[a + 1]; ++e) {
						const uint32 b = A[e];
						if (R[b] == 255u) {
							R[b] = ring;
							next.PushBack(b);
						}
					}
				}
				front.Clear();
				for (uint32 q = 0; q < (uint32)next.Size(); ++q)
					front.PushBack(next[q]);
			}
			mPinRingDirty = false;
		}

		void NkCloth::Pin(uint32 i, bool pinned) {
			if (i >= (uint32)mPos.Size())
				return;
			mInvMass[i] = pinned ? 0.f : (mMass[i] > 0.f ? 1.f / mMass[i] : 0.f);
			mPinRingDirty = true;
			if (pinned)
				mVel[i] = {0.f, 0.f, 0.f};
		}

		void NkCloth::SetPosition(uint32 i, const NkVec3f &p) {
			if (i >= (uint32)mPos.Size())
				return;
			mPos[i] = p;
			mPrev[i] = p;
			mVel[i] = {0.f, 0.f, 0.f};
			mPinTarget[i] = p;
			mPinStart[i] = p;
		}

		void NkCloth::SetPinTarget(uint32 i, const NkVec3f &target) {
			if (i >= (uint32)mPos.Size())
				return;
			if (mInvMass[i] > 0.f)
				Pin(i, true);
			mPinTarget[i] = target;
			mPinHas[i] = 1;
		}

		void NkCloth::ClearPinTarget(uint32 i) {
			if (i < (uint32)mPos.Size())
				mPinHas[i] = 0;
		}

		void NkCloth::SetTriangles(const uint32 *indices, uint32 count) {
			mTri.Clear();
			const uint32 n = (uint32)mPos.Size();
			for (uint32 k = 0; k + 2 < count; k += 3) {
				if (indices[k] < n && indices[k + 1] < n && indices[k + 2] < n) {
					mTri.PushBack(indices[k]);
					mTri.PushBack(indices[k + 1]);
					mTri.PushBack(indices[k + 2]);
				}
			}
		}

		void NkCloth::AddTriangle(uint32 a, uint32 b, uint32 c) {
			const uint32 n = (uint32)mPos.Size();
			if (a >= n || b >= n || c >= n)
				return;
			mTri.PushBack(a);
			mTri.PushBack(b);
			mTri.PushBack(c);
		}

		bool NkCloth::Bounds(NkVec3f &outMin, NkVec3f &outMax) const noexcept {
			const uint32 n = (uint32)mPos.Size();
			if (n == 0)
				return false;
			const NkVec3f *X = mPos.Data();
			NkVec3f mn = X[0], mx = X[0];
			for (uint32 i = 1; i < n; ++i) {
				const NkVec3f &q = X[i];
				if (q.x < mn.x)
					mn.x = q.x;
				if (q.y < mn.y)
					mn.y = q.y;
				if (q.z < mn.z)
					mn.z = q.z;
				if (q.x > mx.x)
					mx.x = q.x;
				if (q.y > mx.y)
					mx.y = q.y;
				if (q.z > mx.z)
					mx.z = q.z;
			}
			outMin = mn;
			outMax = mx;
			return true;
		}

		uint32 NkCloth::AppendGrid(uint32 nx, uint32 ny, const NkVec3f &origin, const NkVec3f &du, const NkVec3f &dv,
								   float32 totalMass, bool wrapU) {
			if (nx < 2 || ny < 2)
				return (uint32)mPos.Size();
			NkVector<NkVec3f> rows;
			rows.Resize(nx * ny);
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i)
					rows[j * nx + i] = origin + du * (float32)i + dv * (float32)j;
			return AppendPanel(nx, ny, rows.Data(), totalMass, wrapU);
		}

		uint32 NkCloth::AppendPanelMasked(uint32 nx, uint32 ny, const NkVec3f *rows, const uint8 *mask,
										  float32 totalMass, bool wrapU, NkVector<int32> *indexOf) {
			const uint32 first = (uint32)mPos.Size();
			if (nx < 2 || ny < 2 || !mask)
				return first;
			if (mGridW >= 2 && mGridH >= 2 && mTri.Empty())
				Triangles(mTri);
			mGridW = mGridH = 0;
			uint32 present = 0;
			for (uint32 k = 0; k < nx * ny; ++k)
				if (mask[k])
					++present;
			if (present == 0)
				return first;
			const float32 m = totalMass / (float32)present;
			NkVector<int32> map;
			map.Resize(nx * ny, -1);
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i)
					if (mask[j * nx + i])
						map[j * nx + i] = (int32)AddParticle(rows[j * nx + i], m);
			auto id = [&](uint32 i, uint32 j) -> int32 {
				// L'indice de la particule (i, j), par la table des indices.
				return map[j * nx + (wrapU ? (i % nx) : i)];
			};
			const uint32 lastI = wrapU ? nx : nx - 1;
			auto dist = [&](int32 a, int32 b, Kind k) {
				if (a >= 0 && b >= 0)
					AddDistance((uint32)a, (uint32)b, k);
			};
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (i < lastI)
						dist(id(i, j), id(i + 1, j), NK_Cloth_Structural);
					if (j + 1 < ny)
						dist(id(i, j), id(i, j + 1), NK_Cloth_Structural);
				}
			for (uint32 j = 0; j + 1 < ny; ++j)
				for (uint32 i = 0; i < lastI; ++i) {
					dist(id(i, j), id(i + 1, j + 1), NK_Cloth_Shear);
					dist(id(i + 1, j), id(i, j + 1), NK_Cloth_Shear);
				}
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if ((wrapU ? (nx > 2) : (i + 2 < nx)) && id(i + 1, j) >= 0)
						dist(id(i, j), id(i + 2, j), NK_Cloth_Bend);
					if (j + 2 < ny && id(i, j + 1) >= 0)
						dist(id(i, j), id(i, j + 2), NK_Cloth_Bend);
				}
			for (uint32 j = 0; j + 1 < ny; ++j)
				for (uint32 i = 0; i < lastI; ++i) {
					const int32 a = id(i, j), b = id(i + 1, j), c = id(i + 1, j + 1), d = id(i, j + 1);
					if (a >= 0 && c >= 0 && b >= 0)
						AddTriangle((uint32)a, (uint32)c, (uint32)b);
					if (a >= 0 && d >= 0 && c >= 0)
						AddTriangle((uint32)a, (uint32)d, (uint32)c);
				}
			if (indexOf) {
				indexOf->Resize(nx * ny);
				for (uint32 k = 0; k < nx * ny; ++k)
					(*indexOf)[k] = map[k];
			}
			return first;
		}

		uint32 NkCloth::AppendPanel(uint32 nx, uint32 ny, const NkVec3f *rows, float32 totalMass, bool wrapU) {
			const uint32 first = (uint32)mPos.Size();
			if (nx < 2 || ny < 2)
				return first;
			// une grille explicite (BuildGrid) et des panneaux ne se mélangent pas : les triangles
			// passent par la liste explicite dès qu'un panneau existe
			if (mGridW >= 2 && mGridH >= 2 && mTri.Empty())
				Triangles(mTri);
			mGridW = mGridH = 0;
			const float32 m = totalMass / (float32)(nx * ny);
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i)
					AddParticle(rows[j * nx + i], m);
			auto id = [&](uint32 i, uint32 j) {
				// L'indice de la particule (i, j), colonne repliée si le tube est fermé.
				return first + j * nx + (wrapU ? (i % nx) : i);
			};
			const uint32 lastI = wrapU ? nx : nx - 1; // arêtes en i : nx si fermé (la dernière rejoint la première)
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (i < lastI)
						AddDistance(id(i, j), id(i + 1, j), NK_Cloth_Structural);
					if (j + 1 < ny)
						AddDistance(id(i, j), id(i, j + 1), NK_Cloth_Structural);
				}
			for (uint32 j = 0; j + 1 < ny; ++j)
				for (uint32 i = 0; i < lastI; ++i) {
					AddDistance(id(i, j), id(i + 1, j + 1), NK_Cloth_Shear);
					AddDistance(id(i + 1, j), id(i, j + 1), NK_Cloth_Shear);
				}
			for (uint32 j = 0; j < ny; ++j)
				for (uint32 i = 0; i < nx; ++i) {
					if (wrapU ? (nx > 2) : (i + 2 < nx))
						AddDistance(id(i, j), id(i + 2, j), NK_Cloth_Bend);
					if (j + 2 < ny)
						AddDistance(id(i, j), id(i, j + 2), NK_Cloth_Bend);
				}
			for (uint32 j = 0; j + 1 < ny; ++j)
				for (uint32 i = 0; i < lastI; ++i) {
					const uint32 a = id(i, j), b = id(i + 1, j), c = id(i + 1, j + 1), d = id(i, j + 1);
					AddTriangle(a, c, b);
					AddTriangle(a, d, c);
				}
			return first;
		}

		void NkCloth::AddCollidersFromWorld(const NkPhysicsWorld &world, uint32 layerMask) {
			const NkVector<NkRigidBody> &bodies = world.Bodies();
			for (uint32 k = 0; k < (uint32)bodies.Size(); ++k) {
				const NkRigidBody &b = bodies[k];
				if ((b.layer & layerMask) == 0)
					continue;
				// la même transformation que la synchronisation du monde (NkRigidBody.h)
				colliders.PushBack(NkTransformShape(b.restShape, b.position, b.orientation));
			}
		}

		// (04/12/2026) le sommet du MILIEU de chaque contrainte de flexion (a, b) : le voisin STRUCTUREL
		// commun de a et de b (Provot : a et b sont à deux arêtes d'écart) ; s'il y en a plusieurs, le plus proche du
		// milieu de (a, b) ; aucun : 0xFFFFFFFF (la contrainte n'est pas amortie). Pour l'amortissement de la flèche
		// (NkClothParams::bendDamping, UpdateVelocities).
		void NkCloth::BuildBendMid() {
			const uint32 n = (uint32)mPos.Size(), nc = (uint32)mCA.Size();
			const uint32 nothing = 0xFFFFFFFFu;
			mBendMid.Resize(nc);
			uint32 *M = mBendMid.Data();
			// l'adjacence des seules arêtes structurelles (CSR)
			NkVector<uint32> st, ix, fill;
			st.Resize(n + 1);
			for (uint32 i = 0; i <= n; ++i)
				st[i] = 0;
			for (uint32 c = 0; c < nc; ++c)
				if (mKind[c] == NK_Cloth_Structural) {
					++st[mCA[c] + 1];
					++st[mCB[c] + 1];
				}
			for (uint32 i = 0; i < n; ++i)
				st[i + 1] += st[i];
			ix.Resize(st[n]);
			fill.Resize(n, 0u);
			for (uint32 c = 0; c < nc; ++c)
				if (mKind[c] == NK_Cloth_Structural) {
					const uint32 a = mCA[c], b = mCB[c];
					ix[st[a] + fill[a]++] = b;
					ix[st[b] + fill[b]++] = a;
				}
			const NkVec3f *X = mPos.Data();
			for (uint32 c = 0; c < nc; ++c) {
				M[c] = nothing;
				if (mKind[c] != NK_Cloth_Bend)
					continue;
				const uint32 a = mCA[c], b = mCB[c];
				const NkVec3f mid = (X[a] + X[b]) * 0.5f;
				float32 best = 0.f;
				for (uint32 e = st[a]; e < st[a + 1]; ++e) {
					const uint32 m = ix[e];
					bool common = false;
					for (uint32 f = st[b]; f < st[b + 1] && !common; ++f)
						common = ix[f] == m;
					if (!common || m == a || m == b)
						continue;
					const float32 d2 = (X[m] - mid).LenSq();
					if (M[c] == nothing || d2 < best) {
						M[c] = m;
						best = d2;
					}
				}
			}
		}

		// (25/12/2026) la borne des paires de flexion (NkCloth.h, bendStretchLimit) : pour chaque
		// contrainte de flexion (a, b), le plus court chemin de DEUX arêtes structurelles a - m - b (somme des
		// longueurs de repos) ; toute pose sans allongement a |x_a - x_b| <= cette somme. 0 = aucun milieu.
		void NkCloth::BuildBendMax() {
			const uint32 n = (uint32)mPos.Size(), nc = (uint32)mCA.Size();
			mBendMax.Resize(nc);
			float32 *M = mBendMax.Data();
			NkVector<uint32> st, ix, fill;
			NkVector<float32> rl;
			st.Resize(n + 1);
			for (uint32 i = 0; i <= n; ++i)
				st[i] = 0;
			for (uint32 c = 0; c < nc; ++c)
				if (mKind[c] == NK_Cloth_Structural) {
					++st[mCA[c] + 1];
					++st[mCB[c] + 1];
				}
			for (uint32 i = 0; i < n; ++i)
				st[i + 1] += st[i];
			ix.Resize(st[n]);
			rl.Resize(st[n]);
			fill.Resize(n, 0u);
			for (uint32 c = 0; c < nc; ++c)
				if (mKind[c] == NK_Cloth_Structural) {
					const uint32 a = mCA[c], b = mCB[c];
					rl[st[a] + fill[a]] = mRest[c];
					ix[st[a] + fill[a]++] = b;
					rl[st[b] + fill[b]] = mRest[c];
					ix[st[b] + fill[b]++] = a;
				}
			for (uint32 c = 0; c < nc; ++c) {
				M[c] = 0.f;
				if (mKind[c] != NK_Cloth_Bend)
					continue;
				const uint32 a = mCA[c], b = mCB[c];
				float32 best = 0.f;
				for (uint32 e = st[a]; e < st[a + 1]; ++e) {
					const uint32 m = ix[e];
					if (m == a || m == b)
						continue;
					for (uint32 f = st[b]; f < st[b + 1]; ++f) {
						if (ix[f] != m)
							continue;
						const float32 s = rl[e] + rl[f];
						if (best == 0.f || s < best)
							best = s;
					}
				}
				M[c] = best;
			}
		}

		void NkCloth::BuildAdjacency() {
			const uint32 n = (uint32)mPos.Size(), nc = (uint32)mCA.Size();
			mAdjStart.Resize(n + 1);
			uint32 *S = mAdjStart.Data();
			for (uint32 i = 0; i <= n; ++i)
				S[i] = 0;
			for (uint32 c = 0; c < nc; ++c) {
				++S[mCA[c] + 1];
				++S[mCB[c] + 1];
			}
			for (uint32 i = 0; i < n; ++i)
				S[i + 1] += S[i];
			mAdjIdx.Resize(S[n]);
			NkVector<uint32> fill;
			fill.Resize(n, 0u);
			uint32 *A = mAdjIdx.Data(), *F = fill.Data();
			for (uint32 c = 0; c < nc; ++c) {
				const uint32 a = mCA[c], b = mCB[c];
				A[S[a] + F[a]++] = b;
				A[S[b] + F[b]++] = a;
			}
			mAdjDirty = false;
			// bornes par type pour le profil : valables seulement si les contraintes sont groupées
			// (structurelles, puis cisaillement, puis flexion -- ce que BuildGrid produit)
			mKindsGrouped = true;
			uint32 last = 0;
			for (uint32 c = 0; c < nc; ++c) {
				if (mKind[c] < last)
					mKindsGrouped = false;
				last = mKind[c];
			}
			mKindStart[0] = 0;
			mKindStart[3] = nc;
			uint32 k = 1;
			for (uint32 c = 0; c < nc && k < 3; ++c)
				while (k < 3 && mKind[c] >= k)
					mKindStart[k++] = c;
			while (k < 3)
				mKindStart[k++] = nc;
		}

		bool NkCloth::Adjacent(uint32 a, uint32 b) const noexcept {
			const uint32 *S = mAdjStart.Data(), *A = mAdjIdx.Data();
			for (uint32 q = S[a]; q < S[a + 1]; ++q)
				if (A[q] == b)
					return true;
			return false;
		}

		// ── Topologie de dessin ──────────────────────────────────────────────
		void NkCloth::Triangles(NkVector<uint32> &out) const {
			out.Clear();
			if (!mTri.Empty()) {
				out.Reserve((uint32)mTri.Size());
				for (uint32 k = 0; k < (uint32)mTri.Size(); ++k)
					out.PushBack(mTri[k]);
				return;
			}
			if (mGridW < 2 || mGridH < 2)
				return;
			out.Reserve((mGridW - 1) * (mGridH - 1) * 6);
			for (uint32 j = 0; j + 1 < mGridH; ++j)
				for (uint32 i = 0; i + 1 < mGridW; ++i) {
					const uint32 a = GridIndex(i, j), b = GridIndex(i + 1, j), c = GridIndex(i + 1, j + 1),
								 d = GridIndex(i, j + 1);
					out.PushBack(a);
					out.PushBack(c);
					out.PushBack(b);
					out.PushBack(a);
					out.PushBack(d);
					out.PushBack(c);
				}
		}

		void NkCloth::ComputeNormals(NkVector<NkVec3f> &out) const {
			const uint32 n = (uint32)mPos.Size();
			out.Resize(n, NkVec3f{0.f, 0.f, 0.f});
			NkVec3f *N = out.Data();
			for (uint32 i = 0; i < n; ++i)
				N[i] = {0.f, 0.f, 0.f};
			const NkVec3f *X = mPos.Data();
			if (!mTri.Empty()) {
				const uint32 *T = mTri.Data();
				for (uint32 k = 0; k + 2 < (uint32)mTri.Size(); k += 3) {
					const uint32 a = T[k], b = T[k + 1], c = T[k + 2];
					const NkVec3f nn = (X[b] - X[a]).Cross(X[c] - X[a]);
					N[a] += nn;
					N[b] += nn;
					N[c] += nn;
				}
			} else if (mGridW >= 2 && mGridH >= 2) {
				for (uint32 j = 0; j + 1 < mGridH; ++j)
					for (uint32 i = 0; i + 1 < mGridW; ++i) {
						const uint32 a = GridIndex(i, j), b = GridIndex(i + 1, j), c = GridIndex(i + 1, j + 1),
									 d = GridIndex(i, j + 1);
						const NkVec3f n1 = (X[c] - X[a]).Cross(X[b] - X[a]);
						const NkVec3f n2 = (X[d] - X[a]).Cross(X[c] - X[a]);
						N[a] += n1 + n2;
						N[b] += n1;
						N[c] += n1 + n2;
						N[d] += n2;
					}
			}
			for (uint32 i = 0; i < n; ++i) {
				const float32 l = N[i].Len();
				N[i] = (l > 1e-12f) ? N[i] * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
			}
		}

		// ── Un pas ───────────────────────────────────────────────────────────
		// =====================================================================
		// ApplyWetness — ce que la carte fait au tissu, une fois par pas.
		//
		// La masse du pas se recalcule TOUJOURS depuis `mMassDry`, jamais depuis
		// `mMass` : un accumulateur qui s'écrit sur sa propre source dérive à chaque
		// pas, et la nappe pèserait une tonne en dix secondes sans qu'aucun témoin
		// ne s'en aperçoive tant qu'il ne regarde qu'un seul pas.
		//
		// Une particule ÉPINGLÉE (masse inverse nulle) le reste : son invMass ne se
		// recalcule pas. Sa masse, elle, monte quand même -- elle compte dans la
		// masse totale que le témoin lit.
		// =====================================================================
		void NkCloth::ApplyWetness() {
			const uint32 n = (uint32)mPos.Size();
			if ((uint32)mMassDry.Size() != n || (uint32)mWet.Size() != n)
				return;
			float32 dry = 0.f;
			for (uint32 i = 0; i < n; ++i)
				dry += mMassDry[i];
			mStats.dryMass = dry;
			if (wetness == nullptr || wetness->Width() == 0) {
				for (uint32 i = 0; i < n; ++i) {
					mWet[i] = 0.f;
					if (mMass[i] != mMassDry[i]) {
						mMass[i] = mMassDry[i];
						if (mInvMass[i] > 0.f)
							mInvMass[i] = mMassDry[i] > 0.f ? 1.f / mMassDry[i] : 0.f;
					}
				}
				mComplianceScale = 1.f;
				mStats.wetMean = 0.f;
				mStats.complianceScale = 1.f;
				return;
			}
			const math::NkWetMaterial &mat = wetness->material;
			const float32 du = mGridW > 1u ? 1.f / (float32)(mGridW - 1u) : 0.f;
			const float32 dv = mGridH > 1u ? 1.f / (float32)(mGridH - 1u) : 0.f;
			float32 wsum = 0.f;
			for (uint32 i = 0; i < n; ++i) {
				float32 u = 0.5f, v = 0.5f;
				if (mGridW > 0u && mGridH > 0u && n == mGridW * mGridH) {
					u = (float32)(i % mGridW) * du;
					v = (float32)(i / mGridW) * dv;
				}
				const float32 w = wetness->Sample(u, v);
				mWet[i] = w;
				wsum += w;
				const float32 m = mMassDry[i] * (1.f + mat.saturatedMassGain * w);
				mMass[i] = m;
				if (mInvMass[i] > 0.f) // épinglée = reste épinglée
					mInvMass[i] = m > 0.f ? 1.f / m : 0.f;
			}
			const float32 wmean = n ? wsum / (float32)n : 0.f;
			mComplianceScale = 1.f + (mat.saturatedComplianceGain - 1.f) * wmean;
			mStats.wetMean = wmean;
			mStats.complianceScale = mComplianceScale;
		}

		void NkCloth::Step(float32 dt, float32 time) {
			const uint32 n = (uint32)mPos.Size();
			if (n == 0 || dt <= 0.f)
				return;
			ApplyWetness(); // masse et compliances du pas (2026-09-06, §6.6 palier 3)
			if (mAdjDirty)
				BuildAdjacency();
			// (25/12/2026) l'ordre par distance aux épingles suit les anneaux et les contraintes ; avant :
			//   if (mPinRingDirty || (uint32)mPinRing.Size() != n) BuildPinRings();
			bool ringsBuilt = false;
			if (mPinRingDirty || (uint32)mPinRing.Size() != n) {
				BuildPinRings();
				ringsBuilt = true;
			}
			if (params.pinOrderedSolve && (ringsBuilt || (uint32)mPinOrder.Size() != (uint32)mCA.Size()))
				BuildPinOrder();
			if (params.bendStretchLimit && (uint32)mBendMax.Size() != (uint32)mCA.Size())
				BuildBendMax();
			if (params.pinRingSweeps > 0 &&
				(ringsBuilt || mNearPinDepth != params.pinRingDepth || mNearPinCount != (uint32)mCA.Size()))
				BuildNearPin();
			if (params.longRangeAttachment && (ringsBuilt || (uint32)mLraDist.Size() != n))
				BuildLra();
			// le rythme de CE pas : mesuré au pas précédent, jamais deviné (en-tête)
			bool everyIteration = params.collidersEveryIteration;
			if (params.adaptiveColliders)
				everyIteration = mContactRate >= params.contactRateThreshold;
			mStats.collidersEveryIterationUsed = everyIteration;
			const uint32 sub = params.substeps > 0 ? params.substeps : 1;
			const uint32 iters = params.iterations > 0 ? params.iterations : 1;
			const float32 h = dt / (float32)sub;
			float64 (*clk)() = params.clock;
			mProfile = NkClothProfile{};
			const float64 t0 = clk ? clk() : 0.0;
			float64 tm = t0;
			auto lap = [&](float64 &slot) {
				if (!clk)
					return;
				const float64 t = clk();
				slot += (t - tm) * 1000.0;
				tm = t;
			};
			mStats.contacts = 0;
			mStats.selfContacts = 0;
			mStats.selfBuilds = 0;
			mStats.frictionKineticPassUses = 0; // (04/12/2026) cumulé sur les sous-pas du pas
			mStats.collidersCulled = 0;
			// épingles à cible : la position de départ du pas
			{
				const NkVec3f *X0 = mPos.Data();
				NkVec3f *PS = mPinStart.Data();
				const uint8 *PH = mPinHas.Data();
				for (uint32 i = 0; i < n; ++i)
					if (PH[i])
						PS[i] = X0[i];
			}
			const float32 invDt = 1.f / dt;
			// marge de la liste de paires : au moins 2r, plus une part de ce que la nappe parcourt en un pas
			float32 margin = 2.f * params.thickness;
			const float32 mv = params.selfMarginK * mStats.maxSpeed * dt;
			if (mv > margin)
				margin = mv;
			// LA TRACE (04/12/2026, NkCloth.h) : une particule, phase par phase ; ne fait que lire
			NkClothTrace *TR = params.trace;
			const uint32 tp = (TR && TR->particle < n) ? TR->particle : 0xFFFFFFFFu;
			NkClothTraceSub ts;
			NkVec3f tx;
			auto mark = [&](NkVec3f &acc) {
				if (tp == 0xFFFFFFFFu)
					return;
				const NkVec3f x = mPos[tp];
				acc += x - tx;
				tx = x;
			};
			for (uint32 s = 0; s < sub; ++s) {
				if (params.selfCollision && ((uint32)mPairBase.Size() != n || SelfPairsStale()))
					BuildSelfPairs(margin);
				lap(mProfile.selfBuild);
				const float32 alpha = (float32)(s + 1) / (float32)sub;
				// (25/12/2026) la pré-stabilisation (NkCloth.h, preStabilize), AVANT le départ du sous-pas
				if (params.preStabilize > 0)
					PreStabilize(params.preStabilize);
				if (tp != 0xFFFFFFFFu) {
					ts = NkClothTraceSub{};
					ts.start = mPos[tp];
				}
				Predict(h, time + (float32)s * h, alpha, invDt);
				if (tp != 0xFFFFFFFFu) {
					ts.predicted = mPos[tp];
					tx = ts.predicted;
					mTraceSub = &ts;
				}
				if (params.collisions)
					PrepareColliderStep(alpha, invDt);
				const collision::NkShape *CS = mColStep.Data();
				const NkVec3f *CV0 = mColV0.Data(), *CV1 = mColV1.Data();
				const uint32 nk = (uint32)mColStep.Size();
				float32 *L = mLambda.Data();
				for (uint32 c = 0; c < (uint32)mLambda.Size(); ++c)
					L[c] = 0.f;	  // XPBD 2016 §3.3 : lambda repart de zéro à chaque sous-pas (le chaud est instable,
								  // en-tête)
				mVolLambda = 0.f; // la contrainte de volume suit la même règle (03/12/2026)
				mVolH = h;
				mNotInjected = 0.f;
				uint8 *CT = mContact.Data();
				for (uint32 i = 0; i < n; ++i)
					CT[i] = 0;
				// (04/12/2026) les contacts qui décaleront le départ ce sous-pas (contactNoInjectionVelocity) :
				// tailles suivies (la liste des paires a pu être refaite au début du sous-pas), tout repart de zéro
				{
					if ((uint32)mShiftCol.Size() != n) {
						mShiftCol.Resize(n, 0);
						mShiftColN.Resize(n, NkVec3f{0.f, 0.f, 0.f});
						mShiftColRel.Resize(n, NkVec3f{0.f, 0.f, 0.f});
					}
					uint8 *SC = mShiftCol.Data();
					for (uint32 i = 0; i < n; ++i)
						SC[i] = 0;
					const uint32 npair = (uint32)mPairA.Size();
					if ((uint32)mShiftPair.Size() != npair)
						mShiftPair.Resize(npair, 0);
					uint8 *SP = mShiftPair.Data();
					for (uint32 q = 0; q < npair; ++q)
						SP[q] = 0;
					mShiftPairs.Clear();
					mStats.contactVelocityClamped = 0;
					mStats.contactVelocityClampedMax = 0.f;
				}
				// (04/12/2026) la poussée normale cumulée du sous-pas (NkCloth.h, frictionSubstepDepth) repart de zéro
				if ((uint32)mPushSum.Size() != n)
					mPushSum.Resize(n, 0.f);
				{
					float32 *PS2 = mPushSum.Data();
					for (uint32 i = 0; i < n; ++i)
						PS2[i] = 0.f;
				}
				lap(mProfile.predict);
				const bool volume = params.volumeTarget > 0.f && mTri.Size() >= 12;
				for (uint32 it = 0; it < iters; ++it) {
					// (25/12/2026) le sens du balayage ordonné (NkCloth.h, pinOrderDirection)
					mSolveInward =
						params.pinOrderDirection == 1u || (params.pinOrderDirection == 2u && (it & 1u) != 0u);
					if (clk && mKindsGrouped) {
						SolveDistances(h, mKindStart[0], mKindStart[1]);
						lap(mProfile.structural);
						SolveDistances(h, mKindStart[1], mKindStart[2]);
						lap(mProfile.shear);
						SolveDistances(h, mKindStart[2], mKindStart[3]);
						lap(mProfile.bend);
					} else {
						SolveDistances(h, 0, (uint32)mCA.Size());
						lap(mProfile.structural);
					}
					// (25/12/2026) NkCloth.h : les balayages près des épingles, puis les attaches longues
					for (uint32 q = 0; q < params.pinRingSweeps; ++q)
						SweepNearPin();
					if (params.longRangeAttachment)
						SolveLra();
					mark(ts.dist);
					if (volume)
						SolveVolume(h); // la pression : après les distances, avant les contacts (03/12/2026)
					mark(ts.volume);
					if (params.selfCollision && params.selfEveryIteration) {
						SolveSelf();
						lap(mProfile.selfSolve);
					}
					mark(ts.self);
					if (params.collisions && everyIteration) {
						SolveColliders(CS, nk, CV0, CV1, h, alpha); // en dernier : l'état final ne pénètre pas
						lap(mProfile.colliders);
						if (tp != 0xFFFFFFFFu && CT[tp])
							++ts.contactPasses;
					}
					mark(ts.col);
				}
				if (params.collisions && !everyIteration) {
					SolveColliders(CS, nk, CV0, CV1, h, alpha); // une fois par sous-pas, après les itérations
					lap(mProfile.colliders);
					if (tp != 0xFFFFFFFFu && CT[tp])
						++ts.contactPasses;
				}
				mark(ts.col);
				if (params.selfCollision && !params.selfEveryIteration) {
					// une résolution par sous-pas, après les itérations ; puis les colliders, en dernier
					SolveSelf();
					lap(mProfile.selfSolve);
					mark(ts.self);
					if (params.collisions) {
						SolveColliders(CS, nk, CV0, CV1, h, alpha);
						lap(mProfile.colliders);
					}
					mark(ts.col);
				}
				UpdateVelocities(h);
				lap(mProfile.velocities);
				if (tp != 0xFFFFFFFFu) {
					mTraceSub = nullptr;
					ts.prevShift = mPrev[tp] - ts.start;
					ts.end = mPos[tp];
					ts.vel = mVel[tp];
					TR->ring[TR->count % 64u] = ts;
					++TR->count;
				}
			}
			// la pose de fin de ce pas est la pose de début du suivant (colliders en mouvement, en-tête)
			collidersPrev.Resize((uint32)colliders.Size());
			for (uint32 k = 0; k < (uint32)colliders.Size(); ++k)
				collidersPrev[k] = colliders[k];
			mStats.substeps = sub;
			mStats.iterations = iters;
			mStats.dt = dt;
			Measure(dt);
			lap(mProfile.measure);
			if (clk)
				mProfile.total = (clk() - t0) * 1000.0;
		}

		void NkCloth::Predict(float32 h, float32 time, float32 alpha, float32 invDt) {
			const uint32 n = (uint32)mPos.Size();
			NkVec3f *X = mPos.Data(), *P = mPrev.Data(), *V = mVel.Data();
			const float32 *W = mInvMass.Data(), *M = mMass.Data();
			const NkVec3f *PT = mPinTarget.Data(), *PS = mPinStart.Data();
			const uint8 *PH = mPinHas.Data();
			const NkVec3f g = params.gravity;
			const bool wind = forceField != nullptr;
			if (wind && params.forceOnNormal)
				ComputeNormals(mNormal);
			const NkVec3f *NN = mNormal.Data();
			for (uint32 i = 0; i < n; ++i) {
				P[i] = X[i];
				if (W[i] <= 0.f) {
					if (PH[i]) {
						// épingle à cible : trajet linéaire sur le pas, vitesse (cible - départ) / dt
						const NkVec3f d = PT[i] - PS[i];
						X[i] = PS[i] + d * alpha;
						V[i] = d * invDt;
					} else {
						V[i] = {0.f, 0.f, 0.f};
					}
					continue;
				}
				NkVec3f a = g;
				if (wind) {
					NkVec3f f = forceField->Force(X[i], time);
					if (params.forceOnNormal)
						f = NN[i] * NN[i].Dot(f);
					a += f * (1.f / M[i]);
				}
				V[i] += a * h;
				X[i] += V[i] * h;
			}
		}

		void NkCloth::SolveDistances(float32 h, uint32 c0, uint32 c1) {
			const uint32 nc = c1 <= (uint32)mCA.Size() ? c1 : (uint32)mCA.Size();
			NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const float32 *R = mRest.Data();
			const uint8 *K = mKind.Data();
			float32 *L = mLambda.Data();
			const float32 invH2 = 1.f / (h * h);
			// Mouillage : un tissu gorgé d'eau cède davantage. Le facteur est GLOBAL et
			// vaut 1 quand aucune carte n'est branchée (NkCloth.h : nommé, pas par contrainte).
			const float32 cs = mComplianceScale;
			const float32 at[3] = {params.compliance * cs * invH2, params.shearCompliance * cs * invH2,
								   params.bendCompliance * cs * invH2};
			const bool xpbd = params.xpbd;
			// (04/12/2026, 09:40-10:00) ESSAI ÉCARTÉ, gardé en commentaire : l'éq. 26 de XPBD (l'amortissement DANS la
			// résolution de Gauss-Seidel) pour la flexion. Il posait le plaid des sillons (zeta 5 : 0,008 m/s) mais
			// DIVERGEAIT ailleurs : beta 2 N.s/m sur ce plaid -> NaN dès 0,5 s (DIAG 6d) ; zeta 5 sur le revers du lit
			// (percale légère, maille 8 mm) -> 1083 m/s (cuits/v6/revers.txt). L'amortissement est désormais en
			// VITESSE, après le sous-pas (UpdateVelocities) : il ne peut qu'ôter de l'énergie.
			//   gamma = alpha beta / h avec beta = zeta 2 racine(1 / (alpha wsum)) : gamma = (2 zeta / h) racine(alpha
			//   / wsum). const float32 aBend = params.bendCompliance * cs; const float32 gz = (xpbd &&
			//   params.bendDamping > 0.f && aBend > 0.f) ? 2.f * params.bendDamping / h : 0.f; const NkVec3f *P =
			//   mPrev.Data(); (dans la boucle, avant l'éq. 18) if (gz > 0.f && K[c] == 2) {
			//       // dlambda = (-C - alpha~ lambda - gamma grad C . (x - x_n)) / ((1 + gamma) somme w + alpha~)
			//       const float32 alpha = at[2];
			//       const float32 gBend = gz * NkSqrt(aBend / wsum);
			//       const NkVec3f nrm0 = d * (1.f / l);
			//       const float32 vrel = nrm0.Dot((X[a] - P[a]) - (X[b] - P[b]));
			//       dl = (-C - alpha * L[c] - gBend * vrel) / ((1.f + gBend) * wsum + alpha);
			//       L[c] += dl;
			//   } else if (xpbd) { ...
			// (25/12/2026) NkCloth.h, « la convergence des contraintes raides » : l'ordre par distance
			// aux épingles (une permutation), le poids de l'extrémité la plus proche, la sur-relaxation des raides.
			// Éteints : c = k, w inchangées, dl inchangé (au bit près). Avant : for (uint32 c = c0; c < nc; ++c) et
			// const float32 wa = W[a], wb = W[b].
			const uint32 *O =
				(params.pinOrderedSolve && (uint32)mPinOrder.Size() == (uint32)mCA.Size()) ? mPinOrder.Data() : nullptr;
			const uint8 *PR = (O && (uint32)mPinRing.Size() == (uint32)mPos.Size()) ? mPinRing.Data() : nullptr;
			const float32 ow = params.pinOrderWeight < 0.f ? 0.f : params.pinOrderWeight;
			const bool weigh = PR != nullptr && ow < 1.f;
			const float32 sor = params.stretchRelaxation;
			const bool relax = sor != 1.f;
			const bool inward =
				O != nullptr && mSolveInward; // pinOrderDirection : le balayage des bords vers les épingles
			const float32 *BM =
				(params.bendStretchLimit && (uint32)mBendMax.Size() == (uint32)mCA.Size()) ? mBendMax.Data() : nullptr;
			for (uint32 k = c0; k < nc; ++k) {
				const uint32 c = O ? O[inward ? (c0 + nc - 1u - k) : k] : k;
				const uint32 a = A[c], b = B[c];
				float32 wa = W[a], wb = W[b];
				if (weigh) {
					if (PR[a] < PR[b])
						wa *= ow;
					else if (PR[b] < PR[a])
						wb *= ow;
				}
				const float32 wsum = wa + wb;
				if (wsum <= 0.f)
					continue;
				NkVec3f d = X[a] - X[b];
				const float32 l = d.Len();
				if (l < 1e-9f)
					continue;
				const float32 C = l - R[c];
				float32 dl;
				if (BM && K[c] == 2 && BM[c] > 0.f && l > BM[c]) {
					// (25/12/2026) la borne raide de la paire de flexion (bendStretchLimit) : au-delà de
					// l0(a, m) + l0(m, b), la paire est projetée comme une distance raide ; lambda (souple) n'est pas
					// touché
					dl = -(l - BM[c]) / wsum;
				} else if (xpbd) {
					// XPBD éq. 18 : dlambda = (-C - alpha~ lambda) / (w_a + w_b + alpha~)
					const float32 alpha = at[K[c]];
					dl = (-C - alpha * L[c]) / (wsum + alpha);
					if (relax && alpha == 0.f && K[c] != 2)
						dl *= sor;
					L[c] += dl;
				} else {
					// MUTATION PBD pur (Müller 2007 §4.1, k = 1) : la compliance est ignorée
					dl = -C / wsum;
					if (relax && K[c] != 2)
						dl *= sor;
				}
				const NkVec3f nrm = d * (1.f / l);
				X[a] += nrm * (wa * dl);
				X[b] -= nrm * (wb * dl);
			}
		}

		// (25/12/2026) l'ordre par distance aux épingles (NkCloth.h, pinOrderedSolve) : tri par
		// comptage sur la clé (type si les types sont groupés, puis le plus petit anneau des deux extrémités) ;
		// stable : à clé égale, l'ordre de création est gardé.
		void NkCloth::BuildPinOrder() {
			const uint32 nc = (uint32)mCA.Size();
			const uint32 n = (uint32)mPos.Size();
			mPinOrder.Resize(nc);
			if (nc == 0 || (uint32)mPinRing.Size() != n)
				return;
			const uint8 *PR = mPinRing.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const uint8 *K = mKind.Data();
			constexpr uint32 kKeys = 4u * 256u;
			NkVector<uint32> count;
			count.Resize(kKeys + 1u, 0u);
			auto key = [&](uint32 c) -> uint32 {
				const uint32 ra = PR[A[c]], rb = PR[B[c]];
				const uint32 r = ra < rb ? ra : rb;
				const uint32 kind = mKindsGrouped ? (uint32)(K[c] < 3 ? K[c] : 3) : 0u;
				return kind * 256u + r;
			};
			for (uint32 c = 0; c < nc; ++c)
				++count[key(c) + 1u];
			for (uint32 q = 0; q < kKeys; ++q)
				count[q + 1u] += count[q];
			uint32 *O = mPinOrder.Data();
			for (uint32 c = 0; c < nc; ++c)
				O[count[key(c)]++] = c;
		}

		// (25/12/2026) la pré-stabilisation des distances raides (NkCloth.h, preStabilize) : appelée
		// AVANT Predict, qui prend la position corrigée comme départ du sous-pas ; la vitesse n'est pas touchée.
		// Seules les contraintes de compliance nulle (structure, cisaillement raides) : une souple porte un écart
		// voulu. PBD (k = 1), avec l'ordre, le poids et la sur-relaxation des mêmes réglages.
		void NkCloth::PreStabilize(uint32 sweeps) {
			const uint32 nc = (uint32)mCA.Size();
			NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const float32 *R = mRest.Data();
			const uint8 *K = mKind.Data();
			const float32 cs = mComplianceScale;
			const bool stiff[3] = {params.compliance * cs == 0.f, params.shearCompliance * cs == 0.f, false};
			const uint32 *O = (params.pinOrderedSolve && (uint32)mPinOrder.Size() == nc) ? mPinOrder.Data() : nullptr;
			const uint8 *PR = (O && (uint32)mPinRing.Size() == (uint32)mPos.Size()) ? mPinRing.Data() : nullptr;
			const float32 ow = params.pinOrderWeight < 0.f ? 0.f : params.pinOrderWeight;
			const bool weigh = PR != nullptr && ow < 1.f;
			const float32 sor = params.stretchRelaxation;
			const bool inward = O != nullptr && params.pinOrderDirection != 0; // la charge remonte vers les épingles
			for (uint32 s = 0; s < sweeps; ++s) {
				for (uint32 k = 0; k < nc; ++k) {
					const uint32 c = O ? O[inward ? (nc - 1u - k) : k] : k;
					if (K[c] > 1 || !stiff[K[c]])
						continue;
					const uint32 a = A[c], b = B[c];
					float32 wa = W[a], wb = W[b];
					if (weigh) {
						if (PR[a] < PR[b])
							wa *= ow;
						else if (PR[b] < PR[a])
							wb *= ow;
					}
					const float32 wsum = wa + wb;
					if (wsum <= 0.f)
						continue;
					const NkVec3f d = X[a] - X[b];
					const float32 l = d.Len();
					if (l < 1e-9f)
						continue;
					const float32 dl = -(l - R[c]) / wsum * sor;
					const NkVec3f nrm = d * (1.f / l);
					X[a] += nrm * (wa * dl);
					X[b] -= nrm * (wb * dl);
				}
			}
		}

		// (25/12/2026) les distances raides proches des épingles (NkCloth.h, pinRingSweeps) : les
		// deux types raides (structure, cisaillement), plus petit anneau des extrémités <= pinRingDepth, rangées du
		// plus lointain anneau au plus proche (la charge remonte vers l'épingle) ; tri par comptage, stable.
		void NkCloth::BuildNearPin() {
			const uint32 nc = (uint32)mCA.Size();
			const uint32 n = (uint32)mPos.Size();
			mNearPin.Clear();
			mNearPinDepth = params.pinRingDepth;
			mNearPinCount = nc;
			if (nc == 0 || (uint32)mPinRing.Size() != n)
				return;
			const uint32 depth = params.pinRingDepth < 254u ? params.pinRingDepth : 254u;
			const uint8 *PR = mPinRing.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const uint8 *K = mKind.Data();
			NkVector<uint32> count;
			count.Resize(depth + 2u, 0u);
			auto ring = [&](uint32 c) -> uint32 {
				const uint32 ra = PR[A[c]], rb = PR[B[c]];
				return ra < rb ? ra : rb;
			};
			// clé = depth - anneau : le plus lointain d'abord
			for (uint32 c = 0; c < nc; ++c)
				if (K[c] <= 1 && ring(c) <= depth)
					++count[depth - ring(c) + 1u];
			for (uint32 q = 0; q <= depth; ++q)
				count[q + 1u] += count[q];
			mNearPin.Resize(count[depth + 1u]);
			uint32 *O = mNearPin.Data();
			for (uint32 c = 0; c < nc; ++c)
				if (K[c] <= 1 && ring(c) <= depth)
					O[count[depth - ring(c)]++] = c;
		}

		// un balayage PBD (k = 1) des distances raides proches des épingles ; une contrainte souple (compliance non
		// nulle) est sautée : elle porte un écart voulu. Lambda n'est pas touché (compliance nulle : sans effet).
		void NkCloth::SweepNearPin() {
			const uint32 m = (uint32)mNearPin.Size();
			if (m == 0)
				return;
			NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const float32 *R = mRest.Data();
			const uint8 *K = mKind.Data();
			const uint32 *O = mNearPin.Data();
			const float32 cs = mComplianceScale;
			const bool stiff[2] = {params.compliance * cs == 0.f, params.shearCompliance * cs == 0.f};
			for (uint32 k = 0; k < m; ++k) {
				const uint32 c = O[k];
				if (!stiff[K[c]])
					continue;
				const uint32 a = A[c], b = B[c];
				const float32 wa = W[a], wb = W[b];
				const float32 wsum = wa + wb;
				if (wsum <= 0.f)
					continue;
				const NkVec3f d = X[a] - X[b];
				const float32 l = d.Len();
				if (l < 1e-9f)
					continue;
				const float32 dl = -(l - R[c]) / wsum;
				const NkVec3f nrm = d * (1.f / l);
				X[a] += nrm * (wa * dl);
				X[b] -= nrm * (wb * dl);
			}
		}

		// (25/12/2026) les attaches longues (NkCloth.h, longRangeAttachment) : la longueur de repos du
		// plus court chemin vers une épingle, par relaxations successives sur les distances raides (Bellman et Ford :
		// chaque passe allonge les chemins exacts d'une arête ; arrêt quand plus rien ne change). Une fois, à la
		// construction des anneaux.
		void NkCloth::BuildLra() {
			const uint32 n = (uint32)mPos.Size();
			const uint32 nc = (uint32)mCA.Size();
			mLraPin.Resize(n);
			mLraDist.Resize(n);
			uint32 *P = mLraPin.Data();
			float32 *D = mLraDist.Data();
			const float32 *W = mInvMass.Data();
			constexpr float32 kInf = 3.0e38f;
			for (uint32 i = 0; i < n; ++i) {
				P[i] = W[i] <= 0.f ? i : 0xFFFFFFFFu;
				D[i] = W[i] <= 0.f ? 0.f : kInf;
			}
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const float32 *R = mRest.Data();
			const uint8 *K = mKind.Data();
			const float32 cs = mComplianceScale;
			const bool stiff[2] = {params.compliance * cs == 0.f, params.shearCompliance * cs == 0.f};
			bool changed = true;
			for (uint32 pass = 0; changed && pass < n; ++pass) {
				changed = false;
				for (uint32 c = 0; c < nc; ++c) {
					if (K[c] > 1 || !stiff[K[c]])
						continue;
					const uint32 a = A[c], b = B[c];
					const float32 r = R[c];
					if (D[a] < kInf && D[a] + r < D[b]) {
						D[b] = D[a] + r;
						P[b] = P[a];
						changed = true;
					}
					if (D[b] < kInf && D[b] + r < D[a]) {
						D[a] = D[b] + r;
						P[a] = P[b];
						changed = true;
					}
				}
			}
		}

		// la contrainte unilatérale |x_i - x_p| <= s d_i : seule la particule libre bouge (l'épingle a une masse
		// inverse nulle), vers l'épingle, le long de la droite qui les joint.
		void NkCloth::SolveLra() {
			const uint32 n = (uint32)mPos.Size();
			if ((uint32)mLraDist.Size() != n)
				return;
			NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *P = mLraPin.Data();
			const float32 *D = mLraDist.Data();
			const float32 s = params.longRangeScale > 0.f ? params.longRangeScale : 1.f;
			for (uint32 i = 0; i < n; ++i) {
				const uint32 p = P[i];
				if (p == 0xFFFFFFFFu || p == i || W[i] <= 0.f)
					continue;
				const NkVec3f d = X[i] - X[p];
				const float32 l = d.Len();
				const float32 lim = s * D[i];
				if (l <= lim || l < 1e-9f)
					continue;
				X[i] -= d * ((l - lim) / l);
			}
		}

		// (25/12/2026) la projection des vitesses (NkCloth.h, velocityProjection) : pour chaque
		// distance raide (compliance nulle), la vitesse relative le long de l'arête est annulée, l'impulsion
		// répartie selon les masses inverses (la quantité de mouvement est conservée ; l'énergie ne fait que
		// baisser). Une épingle (masse inverse nulle) garde sa vitesse imposée.
		void NkCloth::ProjectVelocities(uint32 sweeps) {
			const uint32 nc = (uint32)mCA.Size();
			const NkVec3f *X = mPos.Data();
			NkVec3f *V = mVel.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *A = mCA.Data(), *B = mCB.Data();
			const uint8 *K = mKind.Data();
			const float32 cs = mComplianceScale;
			const bool stiff[3] = {params.compliance * cs == 0.f, params.shearCompliance * cs == 0.f, false};
			const uint32 *O = (params.pinOrderedSolve && (uint32)mPinOrder.Size() == nc) ? mPinOrder.Data() : nullptr;
			for (uint32 s = 0; s < sweeps; ++s) {
				for (uint32 k = 0; k < nc; ++k) {
					const uint32 c = O ? O[k] : k;
					if (K[c] > 1 || !stiff[K[c]])
						continue;
					const uint32 a = A[c], b = B[c];
					const float32 wa = W[a], wb = W[b];
					const float32 wsum = wa + wb;
					if (wsum <= 0.f)
						continue;
					const NkVec3f d = X[a] - X[b];
					const float32 l = d.Len();
					if (l < 1e-9f)
						continue;
					const NkVec3f nrm = d * (1.f / l);
					const float32 vr = nrm.Dot(V[a] - V[b]);
					const float32 dv = -vr / wsum;
					V[a] += nrm * (wa * dv);
					V[b] -= nrm * (wb * dv);
				}
			}
		}

		// Frottement EN POSITION (Macklin, Müller, Chentanez, Kim, « Unified Particle
		// Physics for Real-Time Applications », SIGGRAPH 2014, §6.1, éq. 23) : après la
		// projection d'un contact de profondeur d, le déplacement TANGENTIEL depuis le
		// début du sous-pas, dx_t, est annulé s'il est plus petit que mu d (frottement
		// STATIQUE : le drapé tient sur la sphère), sinon réduit de mu d (cinétique).
		// Mesuré avant (04/09 nuit) avec un frottement en VITESSE (v_t *= 1 - mu) : la
		// nappe posée sur la sphère glissait de 3 cm/s et tombait à t = 4 s -- un
		// frottement en vitesse ne sait pas produire d'adhérence.
		static NK_FORCE_INLINE NkVec3f NkClothFriction(const NkVec3f &dx, const NkVec3f &nrm, float32 depth,
													   float32 mu) noexcept {
			const NkVec3f dxT = dx - nrm * dx.Dot(nrm);
			const float32 lt = dxT.Len();
			if (lt < 1e-12f)
				return {0.f, 0.f, 0.f};
			const float32 lim = mu * depth;
			if (lt <= lim)
				return dxT * -1.f;	  // statique : tout le glissement est annulé
			return dxT * (-lim / lt); // cinétique : réduit de mu d
		}

		// LE CONTACT SANS INJECTION (03/12/2026 ; NkCloth.h, contactNoInjection). Une poussée
		// `push` le long de `nrm` vient d'être appliquée à une particule qui était en `xBefore`, partie de `prev`
		// au début du sous-pas ; `rel` est le déplacement de ce qu'elle touche sur le sous-pas (le collider,
		// l'autre particule ; 0 pour un corps immobile). L'approche = ce que la particule a fait VERS la surface,
		// en mouvement relatif. Ce que la poussée rend AU-DELÀ de l'approche défait une pénétration déjà là au
		// début du sous-pas : cette part déplace aussi `prev`, elle ne devient pas une vitesse. Contact
		// inélastique : après lui, la vitesse normale relative est nulle (approche > 0) ou celle que la particule
		// avait déjà en s'éloignant (approche <= 0). Rend la part rendue (m), pour Stats.
		static NK_FORCE_INLINE float32 NkClothNoInjection(NkVec3f &prev, const NkVec3f &xBefore, const NkVec3f &rel,
														  const NkVec3f &nrm, float32 push) noexcept {
			const float32 approach = -((xBefore - prev) - rel).Dot(nrm);
			const float32 excess = push - (approach > 0.f ? approach : 0.f);
			if (excess <= 0.f)
				return 0.f;
			prev += nrm * excess;
			return excess;
		}

		void NkCloth::PrepareColliderStep(float32 alpha, float32 invDt) {
			const uint32 nk = (uint32)colliders.Size();
			mColStep.Resize(nk);
			mColV0.Resize(nk);
			mColV1.Resize(nk);
			mColSkip.Resize(nk);
			if (nk == 0)
				return;
			const bool motion = params.colliderMotion && (uint32)collidersPrev.Size() == nk;
			collision::NkShape *S = mColStep.Data();
			NkVec3f *V0 = mColV0.Data(), *V1 = mColV1.Data();
			uint8 *SK = mColSkip.Data();
			for (uint32 k = 0; k < nk; ++k) {
				const collision::NkShape &c = colliders[k];
				S[k] = c;
				V0[k] = {0.f, 0.f, 0.f};
				V1[k] = {0.f, 0.f, 0.f};
				SK[k] = 0;
				if (motion) {
					const collision::NkShape &p = collidersPrev[k];
					if (p.type == c.type) {
						S[k].p0 = p.p0 + (c.p0 - p.p0) * alpha;
						S[k].p1 = (c.type == collision::NkShapeType::NK_ShapeType_Plane_3D)
									  ? c.p1
									  : p.p1 + (c.p1 - p.p1) * alpha;
						S[k].radius = p.radius + (c.radius - p.radius) * alpha;
						V0[k] = (c.p0 - p.p0) * invDt;
						V1[k] =
							(c.type == collision::NkShapeType::NK_ShapeType_Plane_3D) ? V0[k] : (c.p1 - p.p1) * invDt;
					}
				}
			}
			if (!params.colliderCulling)
				return;
			// élagage par boîtes : la boîte du tissu (positions prédites) contre celle du collider
			NkVec3f mn, mx;
			if (!Bounds(mn, mx))
				return;
			const float32 r = params.thickness;
			uint32 culled = 0;
			for (uint32 k = 0; k < nk; ++k) {
				const collision::NkShape &c = S[k];
				NkVec3f cmn, cmx;
				switch (c.type) {
					case collision::NkShapeType::NK_ShapeType_Sphere:
						cmn = c.p0 - NkVec3f{c.radius + r, c.radius + r, c.radius + r};
						cmx = c.p0 + NkVec3f{c.radius + r, c.radius + r, c.radius + r};
						break;
					case collision::NkShapeType::NK_ShapeType_Capsule_3D: {
						const float32 R = c.radius + r;
						cmn = {NkMin(c.p0.x, c.p1.x) - R, NkMin(c.p0.y, c.p1.y) - R, NkMin(c.p0.z, c.p1.z) - R};
						cmx = {NkMax(c.p0.x, c.p1.x) + R, NkMax(c.p0.y, c.p1.y) + R, NkMax(c.p0.z, c.p1.z) + R};
						break;
					}
					case collision::NkShapeType::NK_ShapeType_Box_3D:
						cmn = c.p0 - c.p1 - NkVec3f{r, r, r};
						cmx = c.p0 + c.p1 + NkVec3f{r, r, r};
						break;
					default:
						continue; // plan et types inconnus : jamais élagués
				}
				if (cmx.x < mn.x || cmn.x > mx.x || cmx.y < mn.y || cmn.y > mx.y || cmx.z < mn.z || cmn.z > mx.z) {
					SK[k] = 1;
					++culled;
				}
			}
			mStats.collidersCulled = culled;
		}

		bool NkCloth::SampleBody(const NkVec3f &p, float32 alpha, float32 &outDist, NkVec3f &outNormal) const {
			// la distance EXACTE d'abord (en-tête) : rayon de recherche = l'épaisseur plus la marge
			// d'un pas ; au-delà, la particule est loin du corps et rien ne la pousse
			if (bodyProx && bodyProx->Valid()) {
				// rayon COURT : on ne veut savoir que si la particule touche (épaisseur + ce qu'elle
				// parcourt en un sous-pas). Un rayon de 8 cm faisait visiter 5³ cellules par requête,
				// 12 M de tests de triangle par image, 600 ms par pas -- mesuré.
				const float32 reach = params.thickness * 2.f + 0.004f;
				float32 d1 = 0.f;
				NkVec3f n1{0.f, 1.f, 0.f};
				const bool ok1 = bodyProx->Query(p, reach, d1, n1);
				if (bodyProxPrev && bodyProxPrev->Valid()) {
					float32 d0 = 0.f;
					NkVec3f n0{0.f, 1.f, 0.f};
					if (bodyProxPrev->Query(p, reach, d0, n0) && ok1) {
						outDist = d0 + (d1 - d0) * alpha;
						NkVec3f g = n0 + (n1 - n0) * alpha;
						const float32 l = g.Len();
						outNormal = l > 1e-9f ? g * (1.f / l) : n1;
						return true;
					}
				}
				if (ok1) {
					outDist = d1;
					outNormal = n1;
					return true;
				}
				return false; // rien de proche : les capsules restent en secours
			}
			if (!bodySDF || !bodySDF->Valid())
				return false;
			const bool two = bodySDFPrev && bodySDFPrev->Valid();
			if (!two) {
				outDist = bodySDF->Sample(p);
				outNormal = bodySDF->Gradient(p);
				return true;
			}
			// interpolation linéaire des deux champs (en-tête) : la distance signée d'un corps qui se
			// déplace peu entre deux images est bien approchée par le mélange de ses deux champs
			const float32 d0 = bodySDFPrev->Sample(p), d1 = bodySDF->Sample(p);
			outDist = d0 + (d1 - d0) * alpha;
			const NkVec3f g0 = bodySDFPrev->Gradient(p), g1 = bodySDF->Gradient(p);
			NkVec3f g = g0 + (g1 - g0) * alpha;
			const float32 l = g.Len();
			outNormal = l > 1e-9f ? g * (1.f / l) : g1;
			return true;
		}

		void NkCloth::SolveColliders(const collision::NkShape *S, uint32 nk, const NkVec3f *V0, const NkVec3f *V1,
									 float32 h, float32 alpha) {
			const uint32 n = (uint32)mPos.Size();
			// ── LE CHAMP DE DISTANCE D'ABORD : il décrit le corps, les capsules le complètent ──
			// La vitesse du corps au point de contact est celle de la capsule la plus proche (même
			// corps, mêmes os) : le champ, lui, ne porte pas de vitesse. Dit.
			const bool hasBody = (bodyProx && bodyProx->Valid()) || (bodySDF && bodySDF->Valid());
			// (03/12/2026) Avant : `if (nk == 0) return;` -- un corps (champ ou maillage exact) SANS aucune forme
			// était ignoré en silence (NkDrapeCuit devait ajouter un plan pour que le maillage soit lu).
			if (nk == 0 && !(params.sdfCollision && hasBody))
				return;
			NkVec3f *X = mPos.Data();
			NkVec3f *P = mPrev.Data(); // non const depuis le 03/12/2026 : le contact sans injection y rend sa part
			const float32 *W = mInvMass.Data();
			uint8 *CT = mContact.Data();
			NkVec3f *CN = mContactN.Data();
			const uint8 *SK = mColSkip.Data();
			const float32 r = params.thickness;
			const float32 mu = params.friction < 0.f ? 0.f : params.friction;
			const bool noInj = params.contactNoInjection;
			float32 notInjected = 0.f;
			uint32 ignored = 0, contacts = 0, sdfContacts = 0;
			// (04/12/2026) la profondeur du frottement : la poussée cumulée du sous-pas (NkCloth.h,
			// frictionSubstepDepth), sinon celle du seul passage (mutation)
			float32 *PU = ((uint32)mPushSum.Size() == n) ? mPushSum.Data() : nullptr;
			const bool subDepth = params.frictionSubstepDepth;
			// (09:55) passPush : la poussée du SEUL passage, retenue pour le frottement cinétique (frictionKineticPass)
			float32 passPush = 0.f;
			auto depth = [&](uint32 i, float32 push) -> float32 {
				passPush = push;
				if (!PU)
					return push;
				PU[i] += push;
				return subDepth ? PU[i] : push;
			};
			// (04/12/2026, 09:55) le frottement des colliders : le seuil STATIQUE sur la poussée cumulée (profondeur),
			// la réduction CINÉTIQUE sur la poussée du passage (NkCloth.h, frictionKineticPass) ; les arguments sont
			// évalués avant l'appel : passPush est celui de la profondeur passée.
			const bool kinPass = subDepth && params.frictionKineticPass && params.frictionTrueDepth;
			auto rubs = [&](const NkVec3f &dx, const NkVec3f &nrm, float32 depth) -> NkVec3f {
				if (!kinPass)
					return NkClothFriction(dx, nrm, depth, mu);
				const NkVec3f dxT = dx - nrm * dx.Dot(nrm);
				const float32 lt = dxT.Len();
				if (lt < 1e-12f)
					return {0.f, 0.f, 0.f};
				if (lt <= mu * depth)
					return dxT * -1.f;
				const float32 lk = mu * passPush;
				++mStats.frictionKineticPassUses; // (04/12/2026) le témoin : le glissement jugé au passage
				return lk < lt ? dxT * (-lk / lt) : dxT * -1.f;
			};
			const uint32 rings = params.sdfPinBlendRings;
			const uint8 *PR = ((uint32)mPinRing.Size() == n) ? mPinRing.Data() : nullptr;
			// la borne de projection : une cellule quand c'est un champ, l'épaisseur quand c'est exact
			const float32 pushMax = (bodyProx && bodyProx->Valid())
										? params.thickness
										: ((bodySDF && bodySDF->Valid()) ? bodySDF->Stats().cellSize : 0.f);
			if (params.sdfCollision && hasBody) {
				for (uint32 i = 0; i < n; ++i) {
					if (W[i] <= 0.f)
						continue;
					NkVec3f nrm{0.f, 1.f, 0.f};
					float32 d = 0.f;
					if (!SampleBody(X[i], alpha, d, nrm) || d >= r)
						continue;
					// projection à l'isosurface + l'épaisseur, BORNÉE : deux champs interpolés donnent une
					// distance incohérente là où le corps a beaucoup bougé entre les deux poses, et une
					// projection non bornée téléporte la particule -- mesuré le 05/09 : la cape passait
					// de 8,7 % à 269 % d'étirement le jour où les deux champs sont arrivés. La borne est
					// la taille d'une cellule : au-delà, le champ ne sait plus de quoi il parle.
					float32 push = r - d;
					if (push > pushMax)
						push = pushMax;
					// pondération près des épingles (en-tête) : l'arête entre une épingle fixe et sa
					// voisine poussée ne peut pas absorber tout l'écart
					if (rings > 0u && PR) {
						const uint8 ring = PR[i];
						if (ring < rings)
							push *= (float32)ring / (float32)rings;
					}
					if (push <= 0.f)
						continue;
					const NkVec3f xb = X[i];
					X[i] += nrm * push;
					// vitesse du corps : celle de la capsule la plus proche (secours), sinon zéro
					NkVec3f dc{0.f, 0.f, 0.f};
					float32 best = 1e30f;
					for (uint32 k = 0; k < nk; ++k) {
						const collision::NkShape &s = S[k];
						if (s.type != collision::NkShapeType::NK_ShapeType_Sphere &&
							s.type != collision::NkShapeType::NK_ShapeType_Capsule_3D)
							continue;
						const NkVec3f ab = s.p1 - s.p0;
						const float32 ab2 = ab.Dot(ab);
						NkVec3f c = s.p0;
						float32 t = 0.f;
						if (s.type == collision::NkShapeType::NK_ShapeType_Capsule_3D && ab2 > 1e-12f) {
							t = (X[i] - s.p0).Dot(ab) / ab2;
							t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
							c = s.p0 + ab * t;
						}
						const float32 d2 = (X[i] - c).LenSq();
						if (d2 < best) {
							best = d2;
							dc = (V0[k] + (V1[k] - V0[k]) * t) * h;
						}
					}
					// (03/12/2026) la profondeur du frottement est la poussée RÉELLE ; l'ancien passait
					// l'épaisseur r (mutation frictionTrueDepth = faux, NkCloth.h)
					// (04/12/2026) la poussée du passage AJOUTÉE à celle du sous-pas (frictionSubstepDepth) ; avant :
					//   X[i] += NkClothFriction((X[i] - P[i]) - dc, nrm, params.frictionTrueDepth ? push : r, mu);
					const float32 dfr = depth(i, push);
					X[i] += rubs((X[i] - P[i]) - dc, nrm,
								 params.frictionTrueDepth ? dfr : r); // (09:55 ; avant : NkClothFriction(..., mu))
					float32 ex = 0.f;
					if (noInj) {
						ex = NkClothNoInjection(P[i], xb, dc, nrm, push);
						notInjected += ex;
						if (ex > 0.f)
							MarkShiftCollider(i, nrm, dc); // (04/12/2026) contactNoInjectionVelocity
					}
					// la trace (04/12/2026, NkCloth.h) : ce passage, pour la particule tracée
					if (mTraceSub && i == params.trace->particle && mTraceSub->bodyPasses < 4u) {
						const uint32 m = mTraceSub->bodyPasses++;
						mTraceSub->bodyX[m] = xb;
						mTraceSub->bodyN[m] = nrm;
						mTraceSub->bodyD[m] = d;
						mTraceSub->bodyPush[m] = push;
						mTraceSub->bodyExcess[m] = ex;
					}
					CT[i] = 1;
					CN[i] = nrm;
					++sdfContacts;
				}
			}
			for (uint32 k = 0; k < nk; ++k) {
				if (SK[k])
					continue;
				const collision::NkShape &s = S[k];
				// déplacement du collider sur le sous-pas, aux deux extrémités (frottement relatif)
				const NkVec3f d0 = V0[k] * h, d1 = V1[k] * h;
				switch (s.type) {
					case collision::NkShapeType::NK_ShapeType_Sphere:
					case collision::NkShapeType::NK_ShapeType_Capsule_3D: {
						const bool cap = s.type == collision::NkShapeType::NK_ShapeType_Capsule_3D;
						const NkVec3f ab = s.p1 - s.p0;
						const float32 ab2 = ab.Dot(ab);
						const float32 R = s.radius + r;
						for (uint32 i = 0; i < n; ++i) {
							if (W[i] <= 0.f)
								continue;
							NkVec3f c = s.p0;
							NkVec3f dc = d0;
							if (cap && ab2 > 1e-12f) {
								float32 t = (X[i] - s.p0).Dot(ab) / ab2;
								t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
								c = s.p0 + ab * t;
								dc = d0 + (d1 - d0) * t;
							}
							NkVec3f d = X[i] - c;
							const float32 l = d.Len();
							if (l < R) {
								const NkVec3f nrm = (l > 1e-9f) ? d * (1.f / l) : NkVec3f{0.f, 1.f, 0.f};
								const NkVec3f xb = X[i];
								X[i] = c + nrm * R;
								X[i] += rubs((X[i] - P[i]) - dc, nrm,
											 depth(i, R - l)); // (04/12 ; avant : R - l ; 09:55 : frotte)
								// (04/12/2026) le décalage marqué (contactNoInjectionVelocity) ; avant :
								//   if (noInj) notInjected += NkClothNoInjection(P[i], xb, dc, nrm, R - l);
								if (noInj) {
									const float32 exm = NkClothNoInjection(P[i], xb, dc, nrm, R - l);
									notInjected += exm;
									if (exm > 0.f)
										MarkShiftCollider(i, nrm, dc);
								}
								CT[i] = 1;
								CN[i] = nrm;
								++contacts;
							}
						}
						break;
					}
					case collision::NkShapeType::NK_ShapeType_Plane_3D: {
						const NkVec3f nrm = s.p1;
						for (uint32 i = 0; i < n; ++i) {
							if (W[i] <= 0.f)
								continue;
							const float32 d = (X[i] - s.p0).Dot(nrm) - r;
							if (d < 0.f) {
								const NkVec3f xb = X[i];
								X[i] -= nrm * d;
								X[i] += rubs((X[i] - P[i]) - d0, nrm,
											 depth(i, -d)); // (04/12 ; avant : -d ; 09:55 : frotte)
								// (04/12/2026) le décalage marqué ; avant :
								//   if (noInj) notInjected += NkClothNoInjection(P[i], xb, d0, nrm, -d);
								if (noInj) {
									const float32 exm = NkClothNoInjection(P[i], xb, d0, nrm, -d);
									notInjected += exm;
									if (exm > 0.f)
										MarkShiftCollider(i, nrm, d0);
								}
								CT[i] = 1;
								CN[i] = nrm;
								++contacts;
							}
						}
						break;
					}
					case collision::NkShapeType::NK_ShapeType_Box_3D: {
						// boîte ALIGNÉE seulement (orientation identité) ; sinon comptée comme ignorée
						const nkentseu::math::NkQuatf &q = s.orientation;
						const bool aligned = (q.x == 0.f && q.y == 0.f && q.z == 0.f);
						if (!aligned) {
							++ignored;
							break;
						}
						const NkVec3f mn = s.p0 - s.p1 - NkVec3f{r, r, r}, mx = s.p0 + s.p1 + NkVec3f{r, r, r};
						for (uint32 i = 0; i < n; ++i) {
							if (W[i] <= 0.f)
								continue;
							const NkVec3f p = X[i];
							if (p.x <= mn.x || p.x >= mx.x || p.y <= mn.y || p.y >= mx.y || p.z <= mn.z || p.z >= mx.z)
								continue;
							// pousser le long de l'axe de moindre pénétration
							float32 best = p.x - mn.x;
							NkVec3f nrm = {-1.f, 0.f, 0.f};
							if (mx.x - p.x < best) {
								best = mx.x - p.x;
								nrm = {1.f, 0.f, 0.f};
							}
							if (p.y - mn.y < best) {
								best = p.y - mn.y;
								nrm = {0.f, -1.f, 0.f};
							}
							if (mx.y - p.y < best) {
								best = mx.y - p.y;
								nrm = {0.f, 1.f, 0.f};
							}
							if (p.z - mn.z < best) {
								best = p.z - mn.z;
								nrm = {0.f, 0.f, -1.f};
							}
							if (mx.z - p.z < best) {
								best = mx.z - p.z;
								nrm = {0.f, 0.f, 1.f};
							}
							X[i] += nrm * best;
							X[i] += rubs((X[i] - P[i]) - d0, nrm,
										 depth(i, best)); // (04/12 ; avant : best ; 09:55 : frotte)
							// (04/12/2026) le décalage marqué ; avant :
							//   if (noInj) notInjected += NkClothNoInjection(P[i], p, d0, nrm, best);
							if (noInj) {
								const float32 exm = NkClothNoInjection(P[i], p, d0, nrm, best);
								notInjected += exm;
								if (exm > 0.f)
									MarkShiftCollider(i, nrm, d0);
							}
							CT[i] = 1;
							CN[i] = nrm;
							++contacts;
						}
						break;
					}
					default:
						++ignored;
						break;
				}
			}
			mStats.collidersIgnored = ignored;
			mStats.contacts = contacts;
			mStats.sdfContacts = sdfContacts;
			mNotInjected += notInjected;
		}

		bool NkCloth::SelfPairsStale() const {
			// borne EXACTE du rapprochement de deux particules depuis la dernière liste :
			// 2 x max_i |d_i - d_moyen|, d_i = x_i - x_i(liste)
			const uint32 n = (uint32)mPos.Size();
			const NkVec3f *X = mPos.Data(), *B = mPairBase.Data();
			NkVec3f mean = {0.f, 0.f, 0.f};
			for (uint32 i = 0; i < n; ++i)
				mean += X[i] - B[i];
			mean *= 1.f / (float32)n;
			const float32 lim2 = 0.25f * mPairMargin * mPairMargin; // (marge / 2)²
			for (uint32 i = 0; i < n; ++i) {
				const NkVec3f d = X[i] - B[i] - mean;
				if (d.Dot(d) >= lim2)
					return true;
			}
			return false;
		}

		void NkCloth::BuildSelfPairs(float32 margin) {
			const uint32 n = (uint32)mPos.Size();
			const NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			// rayon de recherche = contact (2r) + marge : la liste reste valable tant que deux
			// particules n'ont pas pu se rapprocher de plus que la marge (SelfPairsStale)
			const float32 radius = 2.f * params.thickness + margin;
			const float32 r2 = radius * radius;
			mPairRadius = radius;
			mPairMargin = margin;
			mPairBase.Resize(n);
			NkVec3f *PB = mPairBase.Data();
			for (uint32 i = 0; i < n; ++i)
				PB[i] = X[i];
			++mStats.selfBuilds;
			mHash.Build(X, n, radius);
			mPairA.Clear();
			mPairB.Clear();
			for (uint32 i = 0; i < n; ++i) {
				const NkVec3f pi = X[i];
				mHash.Query(pi, [&](uint32 j) {
					if (j <= i)
						return; // chaque paire une fois
					if (W[i] + W[j] <= 0.f)
						return;
					const NkVec3f d = pi - X[j];
					if (d.Dot(d) >= r2)
						return;
					if (Adjacent(i, j))
						return; // voisines de maillage : ce sont les contraintes qui les tiennent
					mPairA.PushBack(i);
					mPairB.PushBack(j);
				});
			}
			mStats.selfPairs = (uint32)mPairA.Size();
		}

		void NkCloth::SolveSelf() {
			NkVec3f *X = mPos.Data();
			NkVec3f *P = mPrev.Data(); // non const depuis le 03/12/2026 (contact sans injection)
			const float32 *W = mInvMass.Data();
			const float32 mu = params.friction < 0.f ? 0.f : params.friction;
			const float32 dmin = 2.f * params.thickness;
			const float32 dmin2 = dmin * dmin;
			const uint32 np = (uint32)mPairA.Size();
			const uint32 *PA = mPairA.Data(), *PB = mPairB.Data();
			const bool noInj = params.contactNoInjection;
			// (04/12/2026) le marquage des paires qui décalent le départ (la taille suivie par Step ;
			// SolveSelf appelé hors de Step, sans elle, ne marque rien)
			uint8 *SPF = mShiftPair.Data();
			const bool markPairs = noInj && params.contactNoInjectionVelocity && (uint32)mShiftPair.Size() == np;
			float32 notInjected = 0.f;
			uint32 contacts = 0;
			for (uint32 q = 0; q < np; ++q) {
				const uint32 i = PA[q], j = PB[q];
				const float32 wsum = W[i] + W[j];
				NkVec3f d = X[i] - X[j];
				const float32 l2 = d.Dot(d);
				if (l2 >= dmin2 || l2 < 1e-18f)
					continue;
				const float32 l = NkSqrt(l2);
				// contrainte d'inégalité C = l - dmin < 0, rigide (Müller 2007 §4.4)
				const float32 dl = (dmin - l) / wsum;
				const NkVec3f nrm = d * (1.f / l);
				// (03/12/2026) le contact sans injection, en mouvement RELATIF des deux pans (NkCloth.h)
				if (noInj && wsum > 0.f) {
					const float32 approach = -((X[i] - P[i]) - (X[j] - P[j])).Dot(nrm);
					const float32 excess = (dmin - l) - (approach > 0.f ? approach : 0.f);
					if (excess > 0.f) {
						P[i] += nrm * (excess * W[i] / wsum);
						P[j] -= nrm * (excess * W[j] / wsum);
						notInjected += excess;
						// (04/12/2026) la paire a décalé le départ : sa vitesse normale relative vers le
						// contact sera ramenée à 0 en fin de sous-pas (contactNoInjectionVelocity, UpdateVelocities)
						if (markPairs && SPF[q] == 0) {
							SPF[q] = 1;
							mShiftPairs.PushBack(q);
						}
					}
				}
				X[i] += nrm * (W[i] * dl);
				X[j] -= nrm * (W[j] * dl);
				// frottement en position sur le glissement RELATIF des deux pans (même règle)
				const NkVec3f f = NkClothFriction((X[i] - P[i]) - (X[j] - P[j]), nrm, dmin - l, mu);
				X[i] += f * (W[i] / wsum);
				X[j] -= f * (W[j] / wsum);
				++contacts;
			}
			mStats.selfContacts = contacts;
			mNotInjected += notInjected;
		}

		// ── La pression : la contrainte de volume (03/12/2026 ; NkCloth.h, volumeTarget) ──
		float32 NkCloth::EnclosedVolume() const {
			const uint32 nt = (uint32)mTri.Size() / 3;
			const uint32 n = (uint32)mPos.Size();
			if (nt == 0 || n == 0)
				return 0.f;
			const NkVec3f *X = mPos.Data();
			const uint32 *T = mTri.Data();
			NkVec3f c{0.f, 0.f, 0.f};
			for (uint32 i = 0; i < n; ++i)
				c += X[i];
			c = c * (1.f / (float32)n);
			float64 v6 = 0.0;
			for (uint32 t = 0; t < nt; ++t) {
				const NkVec3f a = X[T[3 * t]] - c, b = X[T[3 * t + 1]] - c, e = X[T[3 * t + 2]] - c;
				v6 += (float64)a.Cross(b).Dot(e);
			}
			return (float32)(v6 / 6.0);
		}

		void NkCloth::SolveVolume(float32 h) {
			const uint32 nt = (uint32)mTri.Size() / 3;
			const uint32 n = (uint32)mPos.Size();
			if (nt < 4 || n == 0)
				return;
			NkVec3f *X = mPos.Data();
			const float32 *W = mInvMass.Data();
			const uint32 *T = mTri.Data();
			// le gradient par particule : 6 dV/dx_a = somme sur ses triangles de (x_b - c) x (x_c - c), dans
			// l'ordre du triangle (a, b, c) -> (b, c, a) -> (c, a, b) ; le centre c ne change rien sur un
			// maillage fermé (la somme de ses normales d'aire est nulle) et garde la précision du float32
			mVolGrad.Resize(n);
			NkVec3f *G = mVolGrad.Data();
			NkVec3f c{0.f, 0.f, 0.f};
			for (uint32 i = 0; i < n; ++i) {
				c += X[i];
				G[i] = {0.f, 0.f, 0.f};
			}
			c = c * (1.f / (float32)n);
			float64 v6 = 0.0;
			for (uint32 t = 0; t < nt; ++t) {
				const uint32 ia = T[3 * t], ib = T[3 * t + 1], ic = T[3 * t + 2];
				const NkVec3f a = X[ia] - c, b = X[ib] - c, e = X[ic] - c;
				v6 += (float64)a.Cross(b).Dot(e);
				G[ia] += b.Cross(e);
				G[ib] += e.Cross(a);
				G[ic] += a.Cross(b);
			}
			const float32 C = (float32)(v6 / 6.0) - params.volumeTarget;
			float32 den = 0.f;
			for (uint32 i = 0; i < n; ++i) {
				G[i] = G[i] * (1.f / 6.f);
				den += W[i] * G[i].Dot(G[i]);
			}
			const float32 at = params.volumeCompliance / (h * h);
			if (den + at <= 1e-20f)
				return;
			// XPBD éq. 18, comme les distances : dlambda = (-C - alpha~ lambda) / (somme w |grad|² + alpha~)
			const float32 dl = (-C - at * mVolLambda) / (den + at);
			mVolLambda += dl;
			for (uint32 i = 0; i < n; ++i)
				if (W[i] > 0.f)
					X[i] += G[i] * (W[i] * dl);
		}

		// ── La vitesse normale après le décalage (04/12/2026 ; NkCloth.h, contactNoInjectionVelocity) ──
		// Un contact aux colliders qui a décalé le départ de la particule i : sa normale et le déplacement du collider
		// au point de contact sur le sous-pas (le dernier contact décalant l'emporte).
		void NkCloth::MarkShiftCollider(uint32 i, const NkVec3f &nrm, const NkVec3f &rel) noexcept {
			if (!params.contactNoInjectionVelocity || i >= (uint32)mShiftCol.Size())
				return;
			mShiftCol[i] = 1;
			mShiftColN[i] = nrm;
			mShiftColRel[i] = rel;
		}

		// Après v = (x - départ) / h : pour chaque contact qui a décalé le départ ce sous-pas, la vitesse normale
		// RELATIVE vers le contact est ramenée à 0 (une vitesse qui s'éloigne est gardée). Aux colliders : relative
		// au collider (son déplacement / h), la normale du contact. À l'auto-collision : la normale de la paire
		// recalculée sur les positions finales, l'impulsion répartie selon les masses inverses (la quantité de
		// mouvement de la paire est conservée). Les épingles (masse inverse nulle) ne bougent pas.
		void NkCloth::ClampShiftedVelocities(float32 h) {
			const uint32 n = (uint32)mPos.Size();
			const NkVec3f *X = mPos.Data();
			NkVec3f *V = mVel.Data();
			const float32 *W = mInvMass.Data();
			const float32 invH = 1.f / h;
			uint32 clamped = 0;
			float32 vmaxRemoved = 0.f;
			if ((uint32)mShiftCol.Size() == n) {
				const uint8 *SC = mShiftCol.Data();
				const NkVec3f *SN = mShiftColN.Data(), *SR = mShiftColRel.Data();
				for (uint32 i = 0; i < n; ++i) {
					if (!SC[i] || W[i] <= 0.f)
						continue;
					const float32 vn = (V[i] - SR[i] * invH).Dot(SN[i]);
					if (vn >= 0.f)
						continue;
					V[i] -= SN[i] * vn;
					++clamped;
					vmaxRemoved = -vn > vmaxRemoved ? -vn : vmaxRemoved;
				}
			}
			const uint32 np = (uint32)mPairA.Size();
			const uint32 *PA = mPairA.Data(), *PB = mPairB.Data();
			const uint32 *L = mShiftPairs.Data();
			for (uint32 k = 0; k < (uint32)mShiftPairs.Size(); ++k) {
				const uint32 q = L[k];
				if (q >= np)
					continue;
				const uint32 i = PA[q], j = PB[q];
				const float32 wsum = W[i] + W[j];
				if (wsum <= 0.f)
					continue;
				NkVec3f d = X[i] - X[j];
				const float32 l = d.Len();
				if (l < 1e-9f)
					continue;
				const NkVec3f nrm = d * (1.f / l);
				const float32 vn = (V[i] - V[j]).Dot(nrm);
				if (vn >= 0.f)
					continue;
				V[i] -= nrm * (vn * W[i] / wsum);
				V[j] += nrm * (vn * W[j] / wsum);
				++clamped;
				vmaxRemoved = -vn > vmaxRemoved ? -vn : vmaxRemoved;
			}
			mStats.contactVelocityClamped = clamped;
			mStats.contactVelocityClampedMax = vmaxRemoved;
		}

		void NkCloth::UpdateVelocities(float32 h) {
			const uint32 n = (uint32)mPos.Size();
			const NkVec3f *X = mPos.Data(), *P = mPrev.Data();
			NkVec3f *V = mVel.Data();
			const float32 *W = mInvMass.Data();
			const float32 invH = 1.f / h;
			float32 damp = 1.f - params.damping * h;
			if (damp < 0.f)
				damp = 0.f;
			// le frottement est déjà dans les positions (NkClothFriction) : la vitesse le reflète
			for (uint32 i = 0; i < n; ++i) {
				if (W[i] <= 0.f) {
					V[i] = (X[i] - P[i]) * invH; // épingle : 0 si immobile, (cible - départ) / dt si à cible
					continue;
				}
				V[i] = (X[i] - P[i]) * (invH * damp);
			}
			// (04/12/2026) la vitesse normale des contacts qui ont décalé le départ, AVANT l'amortissement
			// de flexion (qui la répartissait sur les voisines) ; NkCloth.h, contactNoInjectionVelocity
			if (params.contactNoInjection && params.contactNoInjectionVelocity)
				ClampShiftedVelocities(h);
			// (25/12/2026) la projection des vitesses sur les distances raides (NkCloth.h,
			// velocityProjection), avant l'amortissement de flexion
			if (params.velocityProjection > 0)
				ProjectVelocities(params.velocityProjection);
			// (04/12/2026, 10:00) L'AMORTISSEMENT PROPRE DE LA FLEXION, en vitesse (NkCloth.h, bendDamping = zeta) :
			// pour chaque contrainte de flexion (a, b), la vitesse RELATIVE le long de son axe décroît comme celle d'un
			// ressort amorti au rapport zeta, dv/dt = -2 zeta omega v, omega = racine((w_a + w_b) / alpha) : sur le
			// sous-pas, elle est multipliée par exp(-2 zeta omega h), répartie selon les masses (l'impulsion est
			// conservée). Un facteur entre 0 et 1 ne fait qu'ôter de l'énergie : stable pour tout zeta (Müller et al.
			// 2007, « Position Based Dynamics », §3.5, l'amortissement le long des contraintes). 0 = rien, au bit près.
			const float32 aBend = params.bendCompliance * mComplianceScale;
			// (04/12/2026) DEUXIÈME ESSAI, ÉCARTÉ (NkCloth.h, bendDamping) : la vitesse relative le long
			// de l'AXE de (a, b). Mesuré (DIAG 6v) : zeta 5 -> 0,092 m/s, zeta 15 -> 0,096 (base 0,146), étirement 4,2
			// % (3,1 sans) ; l'axe ne voit pas la vibration transverse d'une flexion. Gardé pour la comparaison :
			//   for (c) { if (K[c] != 2) continue; a = A[c], b = B[c]; wsum = W[a] + W[b]; (épingle : continue)
			//     nrm = (X[a] - X[b]) / |X[a] - X[b]| ; vr = nrm.(V[a] - V[b]) ;
			//     f = 1 - exp(-2 zeta h racine(wsum / aBend)) ; dv = -f vr / wsum ; V[a] += nrm wa dv ; V[b] -= nrm wb
			//     dv }
			// LE GESTE RETENU : la vitesse de la FLÈCHE s = x_m - (x_a + x_b) / 2, projetée sur s (la vitesse de |s|,
			// nulle pour tout mouvement rigide), réduite du facteur f par une impulsion J sur m et -J/2 sur a et b
			// (l'impulsion est conservée ; l'énergie baisse de (f - f²/2) u² / w, jamais ne monte).
			if (params.bendDamping > 0.f && aBend > 0.f) {
				const uint32 nc = (uint32)mCA.Size();
				if ((uint32)mBendMid.Size() != nc)
					BuildBendMid();
				const uint32 *A = mCA.Data(), *B = mCB.Data(), *Mi = mBendMid.Data();
				const uint8 *K = mKind.Data();
				const float32 k2 = 2.f * params.bendDamping * h;
				for (uint32 c = 0; c < nc; ++c) {
					if (K[c] != 2 || Mi[c] == 0xFFFFFFFFu)
						continue;
					const uint32 a = A[c], b = B[c], m = Mi[c];
					const float32 wa = W[a], wb = W[b], wm = W[m];
					const float32 weff = wm + 0.25f * (wa + wb); // l'inverse de la masse du mode de flèche
					if (wm <= 0.f || weff <= 0.f)
						continue; // le milieu épinglé : sa vitesse est imposée
					const NkVec3f s = X[m] - (X[a] + X[b]) * 0.5f;
					const NkVec3f u = V[m] - (V[a] + V[b]) * 0.5f;
					const float32 ls = s.Len();
					NkVec3f dir{0.f, 0.f, 0.f};
					float32 ur = 0.f;
					if (ls > 1e-7f) {
						dir = s * (1.f / ls); // la vitesse de |s|
						ur = dir.Dot(u);
					} else {
						// à plat, s ne donne pas de direction : la vitesse relative hors de l'axe (a, b) ; un mouvement
						// rigide y donne u = 0 (le milieu est sur l'axe)
						NkVec3f e = X[a] - X[b];
						const float32 le = e.Len();
						if (le < 1e-9f)
							continue;
						e = e * (1.f / le);
						const NkVec3f up = u - e * e.Dot(u);
						ur = up.Len();
						if (ur < 1e-12f)
							continue;
						dir = up * (1.f / ur);
					}
					const float32 f = 1.f - math::NkExp(-k2 * NkSqrt(weff / aBend));
					const float32 J = -f * ur / weff;
					V[m] += dir * (wm * J);
					V[a] -= dir * (0.5f * wa * J);
					V[b] -= dir * (0.5f * wb * J);
				}
			}
		}

		// ── Mesure ───────────────────────────────────────────────────────────
		void NkCloth::Measure(float32 dt) {
			(void)dt;
			const uint32 n = (uint32)mPos.Size(), nc = (uint32)mCA.Size();
			const NkVec3f *X = mPos.Data(), *V = mVel.Data();
			const float32 *W = mInvMass.Data(), *M = mMass.Data();
			mStats.particles = n;
			mStats.constraints = nc;
			uint32 pinned = 0, ns = 0, nsh = 0, nb = 0;
			float32 mass = 0.f, ke = 0.f, pe = 0.f, vmax2 = 0.f;
			const NkVec3f g = params.gravity;
			for (uint32 i = 0; i < n; ++i) {
				if (W[i] <= 0.f)
					++pinned;
				mass += M[i];
				const float32 v2 = V[i].Dot(V[i]);
				ke += 0.5f * M[i] * v2;
				pe -= M[i] * g.Dot(X[i]);
				if (v2 > vmax2)
					vmax2 = v2;
			}
			float32 maxS = 0.f, sumS = 0.f;
			uint32 cnt = 0, maxC = 0, degenerate = 0;
			const float32 restMin = params.thickness;
			for (uint32 c = 0; c < nc; ++c) {
				switch (mKind[c]) {
					case NK_Cloth_Structural:
						++ns;
						break;
					case NK_Cloth_Shear:
						++nsh;
						break;
					default:
						++nb;
						break;
				}
				if (mKind[c] != NK_Cloth_Structural || mRest[c] <= 0.f)
					continue;
				if (mRest[c] < restMin) {
					++degenerate; // un rapport sur 0,3 mm ne mesure rien ; l'effondrement se compte à part
					continue;
				}
				const float32 l = (X[mCA[c]] - X[mCB[c]]).Len();
				float32 e = (l - mRest[c]) / mRest[c];
				if (e < 0.f)
					e = -e;
				if (e > maxS) {
					maxS = e;
					maxC = c;
				}
				sumS += e;
				++cnt;
			}
			mStats.pinned = pinned;
			mStats.structural = ns;
			mStats.shear = nsh;
			mStats.bend = nb;
			// la pression et le contact (03/12/2026) : le volume se mesure dès qu'il y a des triangles explicites
			mStats.volume = mTri.Empty() ? 0.f : EnclosedVolume();
			mStats.pressure = (params.volumeTarget > 0.f && mVolH > 0.f) ? mVolLambda / (mVolH * mVolH) : 0.f;
			mStats.contactNotInjected = mNotInjected;
			mStats.mass = mass;
			mStats.kineticEnergy = ke;
			mStats.potentialEnergy = pe;
			mStats.maxSpeed = NkSqrt(vmax2);
			mStats.maxStretch = maxS;
			mStats.maxStretchEdge = maxC;
			mStats.degenerateEdges = degenerate;
			mStats.meanStretch = cnt ? sumS / (float32)cnt : 0.f;
			// pénétration des CENTRES sous la surface des colliders (0 attendu après la projection)
			float32 pen = 0.f;
			for (uint32 k = 0; k < (uint32)colliders.Size(); ++k) {
				const collision::NkShape &s = colliders[k];
				if (s.type == collision::NkShapeType::NK_ShapeType_Sphere ||
					s.type == collision::NkShapeType::NK_ShapeType_Capsule_3D) {
					const bool cap = s.type == collision::NkShapeType::NK_ShapeType_Capsule_3D;
					const NkVec3f ab = s.p1 - s.p0;
					const float32 ab2 = ab.Dot(ab);
					for (uint32 i = 0; i < n; ++i) {
						if (W[i] <= 0.f)
							continue; // épinglée : dans la capsule de son os, par construction
						NkVec3f c = s.p0;
						if (cap && ab2 > 1e-12f) {
							float32 t = (X[i] - s.p0).Dot(ab) / ab2;
							t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
							c = s.p0 + ab * t;
						}
						const float32 d = s.radius - (X[i] - c).Len();
						if (d > pen)
							pen = d;
					}
				} else if (s.type == collision::NkShapeType::NK_ShapeType_Plane_3D) {
					for (uint32 i = 0; i < n; ++i) {
						if (W[i] <= 0.f)
							continue;
						const float32 d = -(X[i] - s.p0).Dot(s.p1);
						if (d > pen)
							pen = d;
					}
				}
			}
			mStats.maxPenetration = pen;
			// pénétration dans le CHAMP : l'épaisseur moins la distance signée (0 attendu après le pas)
			float32 sdfPen = 0.f;
			if (params.sdfCollision)
				for (uint32 i = 0; i < n; ++i) {
					if (W[i] <= 0.f)
						continue; // épinglée : elle suit son os, elle EST sous la peau (en-tête)
					float32 dist = 0.f;
					NkVec3f nn{0.f, 1.f, 0.f};
					if (!SampleBody(X[i], 1.f, dist, nn))
						continue;
					const float32 d = params.thickness - dist;
					if (d > sdfPen)
						sdfPen = d;
				}
			mStats.maxSdfPenetration = sdfPen;
			// TAUX DE CONTACT : la population comptée est celle des particules LIBRES (une épinglée est
			// dans le corps par construction, elle ne dit rien du frottement).
			{
				const uint8 *CT = mContact.Data();
				uint32 free = 0, touching = 0;
				for (uint32 i = 0; i < n; ++i) {
					if (W[i] <= 0.f)
						continue;
					++free;
					if (CT[i])
						++touching;
				}
				const float32 rate = free ? (float32)touching / (float32)free : 0.f;
				const float32 a = params.contactRateSmoothing;
				mContactRate = mContactRate * (1.f - a) + rate * a;
				mStats.contactRate = mContactRate;
				mStats.freeParticles = free;
			}
			// épingles à cible : où sont-elles par rapport à leur cible (0 attendu en fin de pas)
			float32 pinErr = 0.f;
			uint32 pinT = 0;
			{
				const NkVec3f *PT = mPinTarget.Data();
				const uint8 *PH = mPinHas.Data();
				for (uint32 i = 0; i < n; ++i) {
					if (!PH[i] || W[i] > 0.f)
						continue;
					++pinT;
					const float32 e = (X[i] - PT[i]).Len();
					if (e > pinErr)
						pinErr = e;
				}
			}
			mStats.maxPinError = pinErr;
			mStats.pinTargets = pinT;
			// distance minimale entre particules NON voisines (si auto-collision) : lue sur la LISTE DE
			// PAIRES du pas (mesuré : une seconde traversée ici coûtait 0,47 ms sur 3,7 à 32 x 32) ;
			// aucune paire dans le rayon de recherche -> on rend ce plancher (le rayon), pas 0
			float32 dminSelf = 0.f;
			if (params.selfCollision && n > 0) {
				float32 best2 = 1e30f;
				const uint32 np = (uint32)mPairA.Size();
				const uint32 *PA = mPairA.Data(), *PB = mPairB.Data();
				for (uint32 q = 0; q < np; ++q) {
					const NkVec3f d = X[PA[q]] - X[PB[q]];
					const float32 l2 = d.Dot(d);
					if (l2 < best2)
						best2 = l2;
				}
				dminSelf = best2 < 1e30f ? NkSqrt(best2) : mPairRadius;
			}
			mStats.minSelfDistance = dminSelf;
		}

	} // namespace physics
} // namespace nkentseu
