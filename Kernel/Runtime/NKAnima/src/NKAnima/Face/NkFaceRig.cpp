// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/Runtime/NKAnima/src/NKAnima/Face/NkFaceRig.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//  Le rig facial (voir NkFaceRig.h). Sans bibliotheque standard.
// -----------------------------------------------------------------------------
#include "NKAnima/Face/NkFaceRig.h"
#include "NKAnima/Face/NkFaceHandles.h"
#include "NKAnima/Rig/NkRigDocument.h"
#include "NKAnima/Skin/NkSkinMesh.h"

namespace nkentseu {
	namespace anim {

		namespace {

			using math::NkVec3f;

			// Les 52 formes standard (ARKit) : HasStandardFace en compte au moins 40.
			const char *const kArkit[] = {
				"browDownLeft",		 "browDownRight",	   "browInnerUp",		  "browOuterUpLeft",
				"browOuterUpRight",	 "cheekPuff",		   "cheekSquintLeft",	  "cheekSquintRight",
				"eyeBlinkLeft",		 "eyeBlinkRight",	   "eyeLookDownLeft",	  "eyeLookDownRight",
				"eyeLookInLeft",	 "eyeLookInRight",	   "eyeLookOutLeft",	  "eyeLookOutRight",
				"eyeLookUpLeft",	 "eyeLookUpRight",	   "eyeSquintLeft",		  "eyeSquintRight",
				"eyeWideLeft",		 "eyeWideRight",	   "jawForward",		  "jawLeft",
				"jawOpen",			 "jawRight",		   "mouthClose",		  "mouthDimpleLeft",
				"mouthDimpleRight",	 "mouthFrownLeft",	   "mouthFrownRight",	  "mouthFunnel",
				"mouthLeft",		 "mouthLowerDownLeft", "mouthLowerDownRight", "mouthPressLeft",
				"mouthPressRight",	 "mouthPucker",		   "mouthRight",		  "mouthRollLower",
				"mouthRollUpper",	 "mouthShrugLower",	   "mouthShrugUpper",	  "mouthSmileLeft",
				"mouthSmileRight",	 "mouthStretchLeft",   "mouthStretchRight",	  "mouthUpperUpLeft",
				"mouthUpperUpRight", "noseSneerLeft",	   "noseSneerRight",	  "tongueOut"};
			constexpr uint32 kArkitCount = (uint32)(sizeof(kArkit) / sizeof(kArkit[0]));

			// LES RAYONS DES ZONES LIBRES (metres, pour une tete de kNkFaceHeadRef d'ecart des paupieres). Une paupiere
			// ne touche ni l'autre paupiere ni le sourcil (le chemin sur la peau fait le tour de l'oeil) ; une levre
			// ne touche pas l'autre (le chemin passe par le coin).
			struct FreeRow {
					const char *id;
					float32 radius;
			};

			const FreeRow kFree[] = {
				{"brow_center", 0.022f}, {"brow_L", 0.026f},	  {"brow_R", 0.026f},	   {"lid_upper_L", 0.012f},
				{"lid_upper_R", 0.012f}, {"lid_lower_L", 0.010f}, {"lid_lower_R", 0.010f}, {"cheek_L", 0.024f},
				{"cheek_R", 0.024f},	 {"puff_L", 0.030f},	  {"puff_R", 0.030f},	   {"mouth", 0.012f},
				{"lip_upper", 0.014f},	 {"lip_lower", 0.014f},	  {"nose_L", 0.012f},	   {"nose_R", 0.012f},
				{"corner_L", 0.016f},	 {"corner_R", 0.016f},	  {"jaw", 0.045f},
			};
			constexpr uint32 kFreeCount = (uint32)(sizeof(kFree) / sizeof(kFree[0]));

			/// Le correctif de combinaison : la joue remonte de 0,6 x cheekSquint quand sourire ET oeil plisse.
			constexpr float32 kFixCheekGain = 0.6f;
			/// La demi-largeur du fondu du milieu de cheekPuff (metres, avant l'echelle).
			constexpr float32 kPuffSeam = 0.008f;

			bool SameText(const char *a, const char *b) {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				while (*a != 0 && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool StartsWith(const char *a, const char *p) {
				if (a == nullptr || p == nullptr) {
					return false;
				}
				while (*p != 0) {
					if (*a != *p) {
						return false;
					}
					++a;
					++p;
				}
				return true;
			}

			NkVec3f V(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			NkVec3f Add(const NkVec3f &a, const NkVec3f &b) {
				return V(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f Sub(const NkVec3f &a, const NkVec3f &b) {
				return V(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f Mul(const NkVec3f &a, float32 s) {
				return V(a.x * s, a.y * s, a.z * s);
			}

			float32 Dot(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Cross(const NkVec3f &a, const NkVec3f &b) {
				return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			float32 Len(const NkVec3f &a) {
				const float32 d = Dot(a, a);
				return d > 0.f ? math::NkSqrt(d) : 0.f;
			}

			NkVec3f Norm(const NkVec3f &a, const NkVec3f &fallback) {
				const float32 l = Len(a);
				return l > 1e-12f ? Mul(a, 1.f / l) : fallback;
			}

			float32 Clamp01(float32 v) {
				return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			}

			/// Rodrigues : `r` tourne de `ang` radians autour de l'axe unitaire `a`.
			NkVec3f Rotate(const NkVec3f &r, const NkVec3f &a, float32 ang) {
				const float32 c = math::NkCos(ang), s = math::NkSin(ang);
				return Add(Add(Mul(r, c), Mul(Cross(a, r), s)), Mul(a, Dot(a, r) * (1.f - c)));
			}

			int32 RefOf(const NkShapeKeySet &s, uint32 k) {
				const int32 r = s.keys[k].relativeTo;
				return (r >= 0 && (uint32)r < s.Count() && r != (int32)k) ? r : 0;
			}

			NkVec3f DeltaAt(const NkShapeKeySet &s, uint32 k, uint32 v) {
				return Sub(s.keys[k].positions[v], s.keys[(uint32)RefOf(s, k)].positions[v]);
			}

			/// Le tas binaire (le plus petit en tete) du plus court chemin.
			struct HeapItem {
					float32 d;
					uint32 n;
			};

			void HeapPush(NkVector<HeapItem> &h, const HeapItem &it) {
				h.PushBack(it);
				uint32 i = (uint32)h.Size() - 1u;
				while (i > 0u) {
					const uint32 p = (i - 1u) >> 1u;
					if (h[p].d <= h[i].d) {
						break;
					}
					const HeapItem t = h[p];
					h[p] = h[i];
					h[i] = t;
					i = p;
				}
			}

			HeapItem HeapPop(NkVector<HeapItem> &h) {
				const HeapItem top = h[0];
				h[0] = h[(uint32)h.Size() - 1u];
				h.PopBack();
				const uint32 n = (uint32)h.Size();
				uint32 i = 0u;
				for (;;) {
					const uint32 l = 2u * i + 1u, r = l + 1u;
					uint32 m = i;
					if (l < n && h[l].d < h[m].d) {
						m = l;
					}
					if (r < n && h[r].d < h[m].d) {
						m = r;
					}
					if (m == i) {
						break;
					}
					const HeapItem t = h[m];
					h[m] = h[i];
					h[i] = t;
					i = m;
				}
				return top;
			}

		} // namespace

		bool NkFaceRig::HasStandardFace(const NkShapeKeySet &s) {
			uint32 n = 0u;
			for (uint32 i = 0; i < kArkitCount; ++i) {
				n += s.Find(kArkit[i]) > 0 ? 1u : 0u;
			}
			return n >= 40u;
		}

		bool NkFaceRig::Built(const NkShapeKeySet &s) {
			for (uint32 k = 1; k < s.Count(); ++k) {
				if (StartsWith(s.keys[k].name.CStr(), "face.")) {
					return true;
				}
			}
			return false;
		}

		bool NkFaceRig::IsDerived(const char *name) {
			return StartsWith(name, "face.fix.") || SameText(name, "face.jaw.teeth") || StartsWith(name, "eyeLook");
		}

		bool NkFaceRig::IsFree(const char *name) {
			if (!StartsWith(name, "face.")) {
				return false;
			}
			const char *e = name;
			while (*e != 0) {
				++e;
			}
			return e - name > 7 && e[-2] == '.' && (e[-1] == 'u' || e[-1] == 'v') && !IsDerived(name);
		}

		float32 NkFaceRig::FreeRadius(const char *handleId) {
			for (uint32 i = 0; i < kFreeCount; ++i) {
				if (SameText(kFree[i].id, handleId)) {
					return kFree[i].radius;
				}
			}
			return 0.f;
		}

		float32 NkFaceRig::Falloff(float32 s) {
			if (s < 0.f || s >= 1.f) {
				return 0.f;
			}
			const float32 q = 1.f - s * s;
			return q * q;
		}

		void NkFaceRig::Piece(const NkSkinMesh &m, uint32 seed, NkVector<uint8> &out) {
			const uint32 nv = m.VertexCount();
			out.Resize(nv, 0);
			for (uint32 v = 0; v < nv; ++v) {
				out[v] = 0;
			}
			if (seed >= nv || (uint32)m.rep.Size() != nv || m.adjStart.Size() < 2u) {
				return;
			}
			const uint32 nr = (uint32)m.welded.Size();
			NkVector<uint8> vu;
			vu.Resize(nr, 0);
			NkVector<uint32> stack;
			const uint32 r0 = m.rep[seed];
			if (r0 >= nr) {
				return;
			}
			vu[r0] = 1;
			stack.PushBack(r0);
			while (!stack.Empty()) {
				const uint32 r = stack[(uint32)stack.Size() - 1u];
				stack.PopBack();
				for (uint32 e = m.adjStart[r]; e < m.adjStart[r + 1u]; ++e) {
					const uint32 q = m.adj[e];
					if (q < nr && vu[q] == 0) {
						vu[q] = 1;
						stack.PushBack(q);
					}
				}
			}
			for (uint32 v = 0; v < nv; ++v) {
				out[v] = m.rep[v] < nr ? vu[m.rep[v]] : 0;
			}
		}

		void NkFaceRig::Geodesic(const NkSkinMesh &m, const NkVector<NkVec3f> &pos, uint32 seed, float32 limit,
								 NkVector<float32> &out) {
			const uint32 nv = (uint32)pos.Size();
			out.Resize(nv, -1.f);
			for (uint32 v = 0; v < nv; ++v) {
				out[v] = -1.f;
			}
			if (seed >= nv || (uint32)m.rep.Size() != nv || m.adjStart.Size() < 2u) {
				return;
			}
			const uint32 nr = (uint32)m.welded.Size();
			NkVector<float32> dr;
			dr.Resize(nr, -1.f);
			NkVector<HeapItem> heap;
			const uint32 r0 = m.rep[seed];
			if (r0 >= nr) {
				return;
			}
			dr[r0] = 0.f;
			HeapPush(heap, HeapItem{0.f, r0});
			while (!heap.Empty()) {
				const HeapItem it = HeapPop(heap);
				if (it.d > dr[it.n]) {
					continue; // une entree perimee
				}
				const NkVec3f &p = pos[m.welded[it.n]];
				for (uint32 e = m.adjStart[it.n]; e < m.adjStart[it.n + 1u]; ++e) {
					const uint32 q = m.adj[e];
					if (q >= nr) {
						continue;
					}
					const float32 nd = it.d + Len(Sub(pos[m.welded[q]], p));
					if (nd > limit) {
						continue;
					}
					if (dr[q] < 0.f || nd < dr[q]) {
						dr[q] = nd;
						HeapPush(heap, HeapItem{nd, q});
					}
				}
			}
			for (uint32 v = 0; v < nv; ++v) {
				out[v] = m.rep[v] < nr ? dr[m.rep[v]] : -1.f;
			}
		}

		uint32 NkFaceRig::Generate(NkRigDocument &d, uint32 mutation) {
			NkShapeKeySet &s = d.shapes;
			const uint32 nv = s.VertexCount();
			if (nv == 0u || !HasStandardFace(s) || Built(s) || d.mesh.VertexCount() != nv) {
				return 0u;
			}
			if ((uint32)d.mesh.rep.Size() != nv) {
				d.mesh.BuildTopology();
			}
			if ((uint32)d.mesh.normals.Size() != nv) {
				d.mesh.ComputeNormals();
			}
			// La base COPIEE : chaque forme ajoutee peut deplacer le tableau des formes.
			NkVector<NkVec3f> base;
			base.Resize(nv);
			for (uint32 v = 0; v < nv; ++v) {
				base[v] = s.keys[0].positions[v];
			}
			NkFaceHandleSet hs;
			if (hs.Build(s) == 0u) {
				return 0u;
			}
			auto anchorOf = [&hs](const char *id) -> int32 {
				const int32 h = hs.Find(id);
				return h >= 0 ? (int32)hs.Handle((uint32)h).anchor : -1;
			};
			// L'echelle de la tete et le cote gauche (x du sourcil gauche).
			const int32 aLG = anchorOf("lid_upper_L"), aLD = anchorOf("lid_upper_R");
			const float32 gap = (aLG >= 0 && aLD >= 0) ? Len(Sub(base[(uint32)aLG], base[(uint32)aLD])) : 0.f;
			const float32 scale = gap > 1e-4f ? gap / kNkFaceHeadRef : 1.f;
			float32 xmin = base[0].x, xmax = base[0].x;
			for (uint32 v = 1; v < nv; ++v) {
				xmin = base[v].x < xmin ? base[v].x : xmin;
				xmax = base[v].x > xmax ? base[v].x : xmax;
			}
			const float32 xMid = 0.5f * (xmin + xmax);
			const int32 aBG = anchorOf("brow_L");
			const float32 leftSide = (aBG >= 0 && base[(uint32)aBG].x < xMid) ? -1.f : 1.f;
			// LA PEAU : la piece de l'ancre du milieu des sourcils (le corps ; ni yeux, ni dents, ni langue a part).
			NkVector<uint8> peau;
			Piece(d.mesh, (uint32)(anchorOf("brow_center") >= 0 ? anchorOf("brow_center") : (int32)hs.Handle(0).anchor),
				  peau);

			uint32 made = 0u;
			NkVector<NkVec3f> p;
			p.Resize(nv);
			auto add = [&](const char *name, float32 lo, float32 hi) {
				const int32 k = s.AddFromPositions(name, p.Data(), nv);
				if (k > 0) {
					s.keys[(uint32)k].sliderMin = lo;
					s.keys[(uint32)k].sliderMax = hi;
					s.keys[(uint32)k].value = 0.f;
					++made;
				}
			};
			const char *side[2] = {"L", "R"};

			// 1. cheekPuff EN DEUX MOITIES (fondu en S sur kPuffSeam de part et d'autre du milieu).
			const int32 kPuff = s.Find("cheekPuff");
			if (kPuff > 0) {
				for (uint32 c = 0; c < 2u; ++c) {
					const float32 w = kPuffSeam * scale;
					for (uint32 v = 0; v < nv; ++v) {
						const float32 t = Clamp01(((base[v].x - xMid) * leftSide + w) / (2.f * w));
						const float32 mG = t * t * (3.f - 2.f * t);
						const float32 m = c == 0u ? mG : 1.f - mG;
						p[v] = Add(base[v], Mul(DeltaAt(s, (uint32)kPuff, v), m));
					}
					add(c == 0u ? "face.cheekPuff.L" : "face.cheekPuff.R", 0.f, 1.f);
				}
			}

			// 2. LES CORRECTIFS : 0,6 x cheekSquint du cote, derive de mouthSmile x eyeSquint.
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 kc = s.Find(c == 0u ? "cheekSquintLeft" : "cheekSquintRight");
				if (kc <= 0 || s.Find(c == 0u ? "mouthSmileLeft" : "mouthSmileRight") <= 0 ||
					s.Find(c == 0u ? "eyeSquintLeft" : "eyeSquintRight") <= 0) {
					continue;
				}
				for (uint32 v = 0; v < nv; ++v) {
					p[v] = Add(base[v], Mul(DeltaAt(s, (uint32)kc, v), kFixCheekGain));
				}
				add(c == 0u ? "face.fix.smileSquint_L" : "face.fix.smileSquint_R", 0.f, 1.f);
			}

			// 3. LES OS DU VISAGE. L'oeil : lacet autour de Y (positif : le regard vers +x), tangage autour de X
			// (positif : vers le bas), sur les sommets de l'os HORS de la peau (les paupieres suivent par eyeLook*).
			const float32 angle = kNkFaceEyeAngle * 3.14159265f / 180.f;
			for (uint32 c = 0; c < 2u; ++c) {
				const int32 b = d.armature.Find(c == 0u ? "oeil_g" : "oeil_d");
				if (b < 0 || d.weights.VertexCount() != nv) {
					continue;
				}
				const NkVec3f centre = d.armature.bones[(uint32)b].head;
				for (uint32 axe = 0; axe < 2u; ++axe) {
					const NkVec3f a = axe == 0u ? V(0.f, 1.f, 0.f) : V(1.f, 0.f, 0.f);
					uint32 bouges = 0u;
					for (uint32 v = 0; v < nv; ++v) {
						const float32 w = peau[v] != 0 ? 0.f : d.weights.Get(v, b);
						if (w <= 0.f) {
							p[v] = base[v];
							continue;
						}
						const NkVec3f r = Sub(base[v], centre);
						p[v] = Add(base[v], Mul(Sub(Rotate(r, a, angle), r), w));
						++bouges;
					}
					if (bouges > 0u) {
						const NkString name =
							NkString("face.eye_") + NkString(side[c]) + NkString(axe == 0u ? ".yaw" : ".pitch");
						add(name.CStr(), -1.f, 1.f);
					}
				}
			}
			// La machoire : l'angle qui suit le mieux jawOpen sur la peau de l'os (moindres carres, pas de 0,25 deg),
			// applique aux sommets de l'os hors de la peau (dents du bas, langue a part).
			const int32 bj = d.armature.Find("machoire");
			const int32 kJaw = s.Find("jawOpen");
			if (bj >= 0 && kJaw > 0 && d.weights.VertexCount() == nv) {
				const NkVec3f centre = d.armature.bones[(uint32)bj].head;
				const NkVec3f a = V(1.f, 0.f, 0.f);
				float32 best = 0.f, minError = -1.f;
				for (int32 pas = -180; pas <= 180; ++pas) {
					const float32 th = (float32)pas * 0.25f * 3.14159265f / 180.f;
					float32 e = 0.f;
					uint32 n = 0u;
					for (uint32 v = 0; v < nv; ++v) {
						if (peau[v] == 0) {
							continue;
						}
						const float32 w = d.weights.Get(v, bj);
						const NkVec3f dj = DeltaAt(s, (uint32)kJaw, v);
						if (w < 0.5f || Len(dj) < 0.001f) {
							continue;
						}
						const NkVec3f r = Sub(base[v], centre);
						const NkVec3f verticalGap = Sub(Mul(Sub(Rotate(r, a, th), r), w), dj);
						e += Dot(verticalGap, verticalGap);
						++n;
					}
					if (n > 0u && (minError < 0.f || e < minError)) {
						minError = e;
						best = th;
					}
				}
				uint32 bouges = 0u;
				for (uint32 v = 0; v < nv; ++v) {
					const float32 w = peau[v] != 0 ? 0.f : d.weights.Get(v, bj);
					if (w <= 0.f || best == 0.f) {
						p[v] = base[v];
						continue;
					}
					const NkVec3f r = Sub(base[v], centre);
					p[v] = Add(base[v], Mul(Sub(Rotate(r, a, best), r), w));
					++bouges;
				}
				if (bouges > 0u) {
					add("face.jaw.teeth", 0.f, 1.f);
				}
			}

			// 4. LA ZONE PONDEREE ET LA PEAU QUI GLISSE, sur les ancres de la table (lues sur les formes neuves aussi :
			// puff_L, eye_L).
			(void)hs.Build(s);
			NkVector<float32> dist;
			for (uint32 h = 0; h < hs.Count(); ++h) {
				const NkFaceHandle &f = hs.Handle(h);
				const float32 R = FreeRadius(f.id) * scale;
				if (R <= 0.f) {
					continue;
				}
				const bool withoutBorder = (mutation & NK_FaceRigMutation_Unbounded) != 0u;
				Geodesic(d.mesh, base, f.anchor, withoutBorder ? 3.f * R : R, dist);
				const NkVec3f na = Norm(d.mesh.normals[f.anchor], V(0.f, 0.f, 1.f));
				NkVec3f u = Sub(V(1.f, 0.f, 0.f), Mul(na, na.x));
				if (Len(u) < 0.2f) {
					u = Sub(V(0.f, 1.f, 0.f), Mul(na, na.y));
				}
				u = Norm(u, V(1.f, 0.f, 0.f));
				NkVec3f w = Norm(Cross(na, u), V(0.f, 1.f, 0.f));
				if (w.y < 0.f) {
					w = Mul(w, -1.f);
				}
				for (uint32 axe = 0; axe < 2u; ++axe) {
					const NkVec3f e = axe == 0u ? u : w;
					for (uint32 v = 0; v < nv; ++v) {
						const float32 dd = dist[v];
						float32 fo = 0.f;
						if (dd >= 0.f) {
							const float32 q = dd / R;
							if ((mutation & NK_FaceRigMutation_StepFalloff) != 0u) {
								fo = q < 1.f ? 1.f : 0.f;
							} else if (withoutBorder) {
								fo = math::NkExp(-3.f * q * q);
							} else {
								fo = Falloff(q);
							}
						}
						if (fo <= 0.f) {
							p[v] = base[v];
							continue;
						}
						const NkVec3f n = Norm(d.mesh.normals[v], na);
						const NkVec3f g = (mutation & NK_FaceRigMutation_NoSlide) != 0u ? e : Sub(e, Mul(n, Dot(e, n)));
						p[v] = Add(base[v], Mul(g, kNkFaceFreeUnit * scale * fo));
					}
					const NkString name = NkString("face.") + NkString(f.id) + NkString(axe == 0u ? ".u" : ".v");
					add(name.CStr(), -kNkFaceFreeRange, kNkFaceFreeRange);
				}
			}
			return made;
		}

		uint32 NkFaceRig::ApplyDerived(NkShapeKeySet &s, uint32 mutation) {
			if (!Built(s)) {
				return 0u;
			}
			uint32 changed = 0u;
			auto val = [&s](const char *n) -> float32 {
				const int32 k = s.Find(n);
				return k > 0 ? s.keys[(uint32)k].value : 0.f;
			};
			auto set = [&s, &changed](const char *n, float32 v) {
				const int32 k = s.Find(n);
				if (k > 0 && s.keys[(uint32)k].value != v) {
					s.keys[(uint32)k].value = v;
					++changed;
				}
			};
			// Les correctifs : le produit (nul si l'un des deux est nul).
			for (uint32 c = 0; c < 2u; ++c) {
				const float32 a = Clamp01(val(c == 0u ? "mouthSmileLeft" : "mouthSmileRight"));
				const float32 b = Clamp01(val(c == 0u ? "eyeSquintLeft" : "eyeSquintRight"));
				const float32 v = (mutation & NK_FaceRigMutation_Additive) != 0u ? 0.5f * (a + b) : a * b;
				set(c == 0u ? "face.fix.smileSquint_L" : "face.fix.smileSquint_R", v);
			}
			// Le regard : eyeLook* depuis l'angle de chaque oeil (seulement si l'oeil est rige).
			if ((mutation & NK_FaceRigMutation_NoGazeShapes) == 0u) {
				if (s.Find("face.eye_L.yaw") > 0) {
					const float32 yaw = val("face.eye_L.yaw"), pitch = val("face.eye_L.pitch");
					set("eyeLookOutLeft", Clamp01(yaw));
					set("eyeLookInLeft", Clamp01(-yaw));
					set("eyeLookDownLeft", Clamp01(pitch));
					set("eyeLookUpLeft", Clamp01(-pitch));
				}
				if (s.Find("face.eye_R.yaw") > 0) {
					const float32 yaw = val("face.eye_R.yaw"), pitch = val("face.eye_R.pitch");
					set("eyeLookInRight", Clamp01(yaw));
					set("eyeLookOutRight", Clamp01(-yaw));
					set("eyeLookDownRight", Clamp01(pitch));
					set("eyeLookUpRight", Clamp01(-pitch));
				}
			}
			// Les dents du bas suivent la machoire.
			if (s.Find("face.jaw.teeth") > 0) {
				set("face.jaw.teeth", Clamp01(val("jawOpen")));
			}
			return changed;
		}

	} // namespace anim
} // namespace nkentseu
