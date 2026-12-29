// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkAutoRig.cpp — le rig automatique : reperes, modeles, controles, IK a deux
// os (voir NkAutoRig.h).
// =============================================================================
#include "NKAnima/Rig/NkAutoRig.h"
#include "NKAnima/Rig/NkRigMath.h"
#include "NKContainers/Utilities/NkSort.h"
#include "NKPlatform/NkEnv.h" // (07/12) NK_RIG_TORSION : juger chaque os de torsion avec et sans lui

#include <cmath>
#include <cstdio>
#include <cstring>

namespace nkentseu {
	namespace anim {

		using math::NkMat4f;
		using math::NkVec3f;
		using namespace rigm;

		const char *NkRigTemplateName(NkRigTemplate t) {
			switch (t) {
				case NkRigTemplate::NK_RigTemplate_Humanoid:
					return "Humanoide";
				case NkRigTemplate::NK_RigTemplate_Quadruped:
					return "Quadrupede";
				case NkRigTemplate::NK_RigTemplate_Chain:
					return "Chaine (queue, tentacule, serpent)";
				default:
					return "?";
			}
		}

		const char *NkRigControlKindName(NkRigControlKind k) {
			switch (k) {
				case NkRigControlKind::NK_RigControlKind_IK_Two_Bone:
					return "IK a deux os";
				case NkRigControlKind::NK_RigControlKind_Spine:
					return "Colonne";
				case NkRigControlKind::NK_RigControlKind_Root:
					return "Racine";
				case NkRigControlKind::NK_RigControlKind_Look_At:
					return "Regard";
				default:
					return "?";
			}
		}

		namespace {
			struct Def {
					const char *id;
					const char *label;
			};

			const Def kHumanoid[] = {
				{"sommet_tete", "Sommet de la tête"},
				{"menton", "Menton"},
				{"epaule.L", "Épaule gauche"},
				{"epaule.R", "Épaule droite"},
				{"coude.L", "Coude gauche"},
				{"coude.R", "Coude droit"},
				{"poignet.L", "Poignet gauche"},
				{"poignet.R", "Poignet droit"},
				{"main.L", "Bout de la main gauche"},
				{"main.R", "Bout de la main droite"},
				{"aine", "Aine"},
				{"genou.L", "Genou gauche"},
				{"genou.R", "Genou droit"},
				{"cheville.L", "Cheville gauche"},
				{"cheville.R", "Cheville droite"},
				{"orteils.L", "Orteils gauches"},
				{"orteils.R", "Orteils droits"},
			};
			const Def kQuadruped[] = {
				{"museau", "Bout du museau"},
				{"crane", "Crâne"},
				{"garrot", "Garrot"},
				{"bassin", "Bassin"},
				{"queue_base", "Base de la queue"},
				{"queue_bout", "Bout de la queue"},
				{"epaule_av.L", "Épaule avant gauche"},
				{"epaule_av.R", "Épaule avant droite"},
				{"coude_av.L", "Coude avant gauche"},
				{"coude_av.R", "Coude avant droit"},
				{"poignet_av.L", "Poignet avant gauche"},
				{"poignet_av.R", "Poignet avant droit"},
				{"patte_av.L", "Patte avant gauche"},
				{"patte_av.R", "Patte avant droite"},
				{"hanche_ar.L", "Hanche arrière gauche"},
				{"hanche_ar.R", "Hanche arrière droite"},
				{"genou_ar.L", "Genou arrière gauche"},
				{"genou_ar.R", "Genou arrière droit"},
				{"jarret_ar.L", "Jarret gauche"},
				{"jarret_ar.R", "Jarret droit"},
				{"patte_ar.L", "Patte arrière gauche"},
				{"patte_ar.R", "Patte arrière droite"},
			};
			const Def kChain[] = {{"debut", "Début de la chaîne"}, {"fin", "Fin de la chaîne"}};

			void TemplateDefs(NkRigTemplate t, const Def *&d, uint32 &n) {
				if (t == NkRigTemplate::NK_RigTemplate_Quadruped) {
					d = kQuadruped;
					n = (uint32)(sizeof(kQuadruped) / sizeof(kQuadruped[0]));
				} else if (t == NkRigTemplate::NK_RigTemplate_Chain) {
					d = kChain;
					n = 2;
				} else {
					d = kHumanoid;
					n = (uint32)(sizeof(kHumanoid) / sizeof(kHumanoid[0]));
				}
			}

			void SetLandmark(NkVector<NkRigLandmark> &l, const char *id, const NkVec3f &p) {
				const int32 i = NkRigFindLandmark(l, id);
				if (i >= 0) {
					l[(uint32)i].position = p;
				}
			}

			NkVec3f LandmarkAt(const NkVector<NkRigLandmark> &l, const char *id,
							   const NkVec3f &fallback = V(0.f, 0.f, 0.f)) {
				const int32 i = NkRigFindLandmark(l, id);
				return i >= 0 ? l[(uint32)i].position : fallback;
			}

			/// « coude » + cote -> « coude.L »
			NkString SidedName(const char *base, bool left) {
				NkString s(base);
				s.Append(left ? ".L" : ".R");
				return s;
			}

			// ── LES COUPES horizontales du maillage ───────────────────────────────
			struct Island {
					float32 x0 = 0.f, x1 = 0.f;
					float32 sx = 0.f, sz = 0.f;
					uint32 n = 0;

					float32 Cx() const {
						return n ? sx / (float32)n : (x0 + x1) * 0.5f;
					}

					float32 Cz() const {
						return n ? sz / (float32)n : 0.f;
					}
			};

			/// Les ilots (le long de X) de la coupe y : les aretes qui traversent le
			/// plan donnent des points, rassembles par cases de largeur `pas`.
			void Slice(const NkSkinMesh &m, float32 y, float32 xmin, float32 step, uint32 cases,
					   NkVector<Island> &out) {
				out.Clear();
				NkVector<uint32> count;
				NkVector<float32> sx, sz;
				count.Resize(cases, 0);
				sx.Resize(cases, 0.f);
				sz.Resize(cases, 0.f);
				const uint32 nt = m.TriangleCount();
				for (uint32 t = 0; t < nt; ++t) {
					for (uint32 e = 0; e < 3; ++e) {
						const NkVec3f &p = m.positions[m.indices[t * 3 + e]];
						const NkVec3f &q = m.positions[m.indices[t * 3 + (e + 1) % 3]];
						if ((p.y - y) * (q.y - y) >= 0.f) {
							continue;
						}
						const float32 k = (y - p.y) / (q.y - p.y);
						const float32 x = p.x + (q.x - p.x) * k, z = p.z + (q.z - p.z) * k;
						int32 c = (int32)((x - xmin) / step);
						c = c < 0 ? 0 : (c >= (int32)cases ? (int32)cases - 1 : c);
						count[(uint32)c] += 1;
						sx[(uint32)c] += x;
						sz[(uint32)c] += z;
					}
				}
				// Dilatation d'une case : un trou d'une case n'est pas un vide.
				NkVector<uint8> occ;
				occ.Resize(cases, 0);
				for (uint32 c = 0; c < cases; ++c) {
					if (count[c]) {
						occ[c] = 1;
						if (c > 0) {
							occ[c - 1] = 1;
						}
						if (c + 1 < cases) {
							occ[c + 1] = 1;
						}
					}
				}
				for (uint32 c = 0; c < cases;) {
					if (!occ[c]) {
						++c;
						continue;
					}
					Island il;
					il.x0 = xmin + (float32)c * step;
					while (c < cases && occ[c]) {
						il.n += count[c];
						il.sx += sx[c];
						il.sz += sz[c];
						++c;
					}
					il.x1 = xmin + (float32)c * step;
					if (il.n > 0) {
						out.PushBack(il);
					}
				}
			}

			/// L'ilot qui contient x (ou le plus proche), -1 si aucun.
			int32 IslandOf(const NkVector<Island> &il, float32 x) {
				int32 best = -1;
				float32 d = 1e30f;
				for (uint32 i = 0; i < (uint32)il.Size(); ++i) {
					const float32 e = x < il[i].x0 ? il[i].x0 - x : (x > il[i].x1 ? x - il[i].x1 : 0.f);
					if (e < d) {
						d = e;
						best = (int32)i;
					}
				}
				return best;
			}

			/// L'axe principal d'un nuage (iteration de puissance sur la covariance).
			NkVec3f PrincipalAxis(const NkVector<NkVec3f> &p, const NkVec3f &c) {
				float32 xx = 0, xy = 0, xz = 0, yy = 0, yz = 0, zz = 0;
				for (uint32 i = 0; i < (uint32)p.Size(); ++i) {
					const NkVec3f d = Sub(p[i], c);
					xx += d.x * d.x;
					xy += d.x * d.y;
					xz += d.x * d.z;
					yy += d.y * d.y;
					yz += d.y * d.z;
					zz += d.z * d.z;
				}
				NkVec3f v = V(1.f, 0.3f, 0.1f);
				for (int32 it = 0; it < 64; ++it) {
					v = Norm(V(xx * v.x + xy * v.y + xz * v.z, xy * v.x + yy * v.y + yz * v.z,
							   xz * v.x + yz * v.y + zz * v.z),
							 v);
				}
				return v;
			}

			NkVec3f Center(const NkVector<NkVec3f> &p) {
				NkVec3f s = V(0.f, 0.f, 0.f);
				for (uint32 i = 0; i < (uint32)p.Size(); ++i) {
					s = Add(s, p[i]);
				}
				return p.Empty() ? s : Mul(s, 1.f / (float32)p.Size());
			}

			/// Le centre de la section du membre en P (points proches du plan normal a d).
			NkVec3f SectionCenter(const NkVector<NkVec3f> &p, const NkVec3f &P, const NkVec3f &d, float32 thickness,
								  float32 radius) {
				NkVec3f s = V(0.f, 0.f, 0.f);
				uint32 n = 0;
				for (uint32 i = 0; i < (uint32)p.Size(); ++i) {
					const NkVec3f q = Sub(p[i], P);
					const float32 a = Dot(q, d);
					if (std::fabs(a) < thickness && Len(Sub(q, Mul(d, a))) < radius) {
						s = Add(s, p[i]);
						++n;
					}
				}
				if (n < 3) {
					return P;
				}
				const NkVec3f c = Mul(s, 1.f / (float32)n);
				// Le centre se projette sur le plan de la section : la position le long du
				// membre reste celle demandee.
				return Add(P, Sub(Sub(c, P), Mul(d, Dot(Sub(c, P), d))));
			}
		} // namespace

		int32 NkRigFindLandmark(const NkVector<NkRigLandmark> &l, const char *id) {
			if (id == nullptr) {
				return -1;
			}
			for (uint32 i = 0; i < (uint32)l.Size(); ++i) {
				if (std::strcmp(l[i].id.CStr(), id) == 0) {
					return (int32)i;
				}
			}
			return -1;
		}

		bool NkRigMoveLandmark(NkVector<NkRigLandmark> &l, const char *id, const NkVec3f &p, bool symmetry) {
			const int32 i = NkRigFindLandmark(l, id);
			if (i < 0) {
				return false;
			}
			l[(uint32)i].position = p;
			l[(uint32)i].manual = true;
			if (symmetry) {
				const NkString m = NkArmature::MirrorName(id);
				const int32 j = m.Empty() ? -1 : NkRigFindLandmark(l, m.CStr());
				if (j >= 0) {
					l[(uint32)j].position = MirrorX(p);
					l[(uint32)j].manual = true;
				} else {
					// Un repere du milieu reste sur le plan de symetrie.
					l[(uint32)i].position.x = NkArmature::SideOfName(id) == NkBoneSide::NK_BoneSide_Center ? 0.f : p.x;
				}
			}
			return true;
		}

		void NkRigDefaultLandmarks(NkRigTemplate t, const NkVec3f &bmin, const NkVec3f &bmax,
								   NkVector<NkRigLandmark> &out) {
			const Def *d = nullptr;
			uint32 n = 0;
			TemplateDefs(t, d, n);
			out.Clear();
			for (uint32 i = 0; i < n; ++i) {
				NkRigLandmark r;
				r.id = NkString(d[i].id);
				r.label = NkString(d[i].label);
				out.PushBack(r);
			}
			const NkVec3f e = Sub(bmax, bmin);
			const float32 cx = (bmin.x + bmax.x) * 0.5f, cz = (bmin.z + bmax.z) * 0.5f;
			auto P = [&](float32 fx, float32 fy, float32 fz) {
				return V(cx + fx * e.x * 0.5f, bmin.y + fy * e.y, cz + fz * e.z * 0.5f);
			};
			if (t == NkRigTemplate::NK_RigTemplate_Humanoid) {
				// Un T : proportions moyennes (hauteur 1 ; aine a 0,47 ; epaules a 0,81).
				SetLandmark(out, "sommet_tete", P(0.f, 1.f, 0.f));
				SetLandmark(out, "menton", P(0.f, 0.87f, 0.f));
				SetLandmark(out, "aine", P(0.f, 0.47f, 0.f));
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					const float32 k = g ? 1.f : -1.f;
					SetLandmark(out, SidedName("epaule", g).CStr(), P(k * 0.22f, 0.81f, 0.f));
					SetLandmark(out, SidedName("coude", g).CStr(), P(k * 0.52f, 0.81f, 0.f));
					SetLandmark(out, SidedName("poignet", g).CStr(), P(k * 0.80f, 0.81f, 0.f));
					SetLandmark(out, SidedName("main", g).CStr(), P(k * 1.f, 0.81f, 0.f));
					SetLandmark(out, SidedName("genou", g).CStr(), P(k * 0.11f, 0.25f, 0.f));
					SetLandmark(out, SidedName("cheville", g).CStr(), P(k * 0.11f, 0.04f, 0.f));
					SetLandmark(out, SidedName("orteils", g).CStr(), P(k * 0.11f, 0.01f, 0.9f));
				}
			} else if (t == NkRigTemplate::NK_RigTemplate_Quadruped) {
				SetLandmark(out, "museau", P(0.f, 0.85f, 1.f));
				SetLandmark(out, "crane", P(0.f, 0.95f, 0.75f));
				SetLandmark(out, "garrot", P(0.f, 0.7f, 0.45f));
				SetLandmark(out, "bassin", P(0.f, 0.7f, -0.55f));
				SetLandmark(out, "queue_base", P(0.f, 0.72f, -0.75f));
				SetLandmark(out, "queue_bout", P(0.f, 0.8f, -1.f));
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					const float32 k = g ? 1.f : -1.f;
					SetLandmark(out, SidedName("epaule_av", g).CStr(), P(k * 0.5f, 0.6f, 0.45f));
					SetLandmark(out, SidedName("coude_av", g).CStr(), P(k * 0.5f, 0.35f, 0.4f));
					SetLandmark(out, SidedName("poignet_av", g).CStr(), P(k * 0.5f, 0.12f, 0.45f));
					SetLandmark(out, SidedName("patte_av", g).CStr(), P(k * 0.5f, 0.02f, 0.5f));
					SetLandmark(out, SidedName("hanche_ar", g).CStr(), P(k * 0.5f, 0.6f, -0.55f));
					SetLandmark(out, SidedName("genou_ar", g).CStr(), P(k * 0.5f, 0.38f, -0.45f));
					SetLandmark(out, SidedName("jarret_ar", g).CStr(), P(k * 0.5f, 0.18f, -0.65f));
					SetLandmark(out, SidedName("patte_ar", g).CStr(), P(k * 0.5f, 0.02f, -0.6f));
				}
			} else {
				SetLandmark(out, "debut", P(0.f, 0.5f, -1.f));
				SetLandmark(out, "fin", P(0.f, 0.5f, 1.f));
			}
		}

		// =====================================================================
		// LA DETECTION
		// =====================================================================
		namespace {
			bool DetectHumanoid(const NkSkinMesh &m, const NkAutoRigOptions &opt, NkVector<NkRigLandmark> &l,
								NkAutoRigReport &rp) {
				const NkVec3f bmin = m.bmin, bmax = m.bmax;
				const float32 H = bmax.y - bmin.y, W = bmax.x - bmin.x;
				const float32 cx = (bmin.x + bmax.x) * 0.5f;
				if (!(H > 0.f) || !(W > 0.f)) {
					rp.message = NkString("maillage plat");
					return false;
				}
				rp.height = H;
				const uint32 nc = opt.slices < 24 ? 24 : opt.slices;
				rp.slices = nc;
				const uint32 cases = 200;
				const float32 step = W * 1.02f / (float32)cases;
				const float32 xmin = bmin.x - W * 0.01f;
				NkVector<NkVector<Island>> slices;
				slices.Resize(nc);
				NkVector<float32> ys;
				ys.Resize(nc, 0.f);
				for (uint32 s = 0; s < nc; ++s) {
					ys[s] = bmin.y + H * ((float32)s + 0.5f) / (float32)nc;
					Slice(m, ys[s], xmin, step, cases, slices[s]);
				}
				// ── L'AINE : la plus haute coupe ou les jambes sont SEPAREES (un vide
				//    au milieu, un ilot de chaque cote), en montant depuis le sol.
				float32 groinY = -1e30f;
				uint32 missing = 0;
				for (uint32 s = (uint32)(nc * 0.03f); s < (uint32)(nc * 0.7f); ++s) {
					const NkVector<Island> &il = slices[s];
					bool empty = true, g = false, d = false;
					for (uint32 i = 0; i < (uint32)il.Size(); ++i) {
						if (il[i].x0 <= cx && il[i].x1 >= cx) {
							empty = false;
						}
						g = g || il[i].x0 > cx;
						d = d || il[i].x1 < cx;
					}
					if (empty && g && d) {
						groinY = ys[s] + H * 0.5f / (float32)nc;
						missing = 0;
					} else if (groinY > -1e29f && ++missing >= 2) {
						break;
					}
				}
				if (groinY < -1e29f) {
					rp.message = NkString("aine introuvable : aucune coupe ne montre deux jambes separees (le "
										  "personnage est-il debout, Y en haut ?)");
					return false;
				}
				rp.groinY = groinY;
				// ── LA DEMI-LARGEUR DU TRONC : mediane, entre l'aine et la poitrine.
				NkVector<float32> half;
				for (uint32 s = 0; s < nc; ++s) {
					if (ys[s] < groinY + 0.06f * H || ys[s] > groinY + 0.28f * H) {
						continue;
					}
					const int32 i = IslandOf(slices[s], cx);
					if (i >= 0) {
						const Island &il = slices[s][(uint32)i];
						half.PushBack((cx - il.x0) > (il.x1 - cx) ? (cx - il.x0) : (il.x1 - cx));
					}
				}
				if (half.Empty()) {
					rp.message = NkString("tronc introuvable au-dessus de l'aine");
					return false;
				}
				NkSort(half.Data(), half.Data() + half.Size());
				const float32 halfTrunk = half[(uint32)half.Size() / 2u];
				rp.halfTrunk = halfTrunk;
				// ── LES BRAS : les sommets loin du tronc, au-dessus des hanches.
				NkVec3f shoulder[2], elbow[2], wrist[2], main[2];
				for (int32 s = 0; s < 2; ++s) {
					const float32 k = s == 0 ? 1.f : -1.f;
					NkVector<NkVec3f> pts;
					for (uint32 v = 0; v < m.VertexCount(); ++v) {
						const NkVec3f &p = m.positions[v];
						if (p.y > groinY - 0.08f * H && k * (p.x - cx) > halfTrunk * 1.3f) {
							pts.PushBack(p);
						}
					}
					if (pts.Size() < 12) {
						rp.message = NkString::Format("bras %s introuvable (rien au-dela de 1,3 fois le tronc)",
													  s == 0 ? "gauche" : "droit");
						return false;
					}
					const NkVec3f c = Center(pts);
					NkVec3f d = PrincipalAxis(pts, c);
					if (k * d.x < 0.f) {
						d = Mul(d, -1.f);
					}
					float32 tMax = -1e30f;
					for (uint32 i = 0; i < (uint32)pts.Size(); ++i) {
						const float32 t = Dot(Sub(pts[i], c), d);
						tMax = t > tMax ? t : tMax;
					}
					const NkVec3f tip = Add(c, Mul(d, tMax));
					NkVec3f S;
					if (std::fabs(d.x) > 0.25f) {
						const float32 t = (cx + k * halfTrunk * 0.85f - c.x) / d.x;
						S = Add(c, Mul(d, t));
					} else {
						// Bras le long du corps : l'epaule au haut du nuage.
						float32 top = -1e30f;
						for (uint32 i = 0; i < (uint32)pts.Size(); ++i) {
							top = pts[i].y > top ? pts[i].y : top;
						}
						S = V(cx + k * halfTrunk * 0.85f, top - 0.03f * H, c.z);
					}
					const float32 ep = 0.015f * H, ray = 0.08f * H;
					shoulder[s] = S;
					elbow[s] = SectionCenter(pts, Lerp(S, tip, 0.42f), d, ep, ray);
					wrist[s] = SectionCenter(pts, Lerp(S, tip, 0.755f), d, ep, ray);
					main[s] = Lerp(S, tip, 0.985f);
					// (08/12/2026, D8) landmarksInsideVolume : l'epaule prend la profondeur du
					// milieu du corps dans la tranche |x - S.x| < ep, |y - S.y| < ep de TOUT le maillage (le nuage du
					// bras s'arrete a 1,3 demi-tronc, avant l'epaule). Coude, poignet et main, deja calcules depuis S,
					// ne bougent pas. Moins de 3 sommets dans la tranche : l'epaule d'avant. Premiere version
					// (profondeur seule, mesuree P par l'etude du rig) : l'epaule restait 2 cm AU-DESSUS du dessus
					// de l'epaule (y de l'axe du bras prolonge). Desormais aussi la HAUTEUR : si l'epaule n'est pas a
					// 1,5 ep sous le dessus du corps dans la colonne etroite (|x - S.x| < ep/2, |z - zc| < ep, y de S.y
					// - ray a S.y + 2 ep, sous la tete), elle y descend, et la profondeur est reprise a la nouvelle
					// hauteur.
					if (opt.landmarksInsideVolume) {
						auto middleZ = [&](float32 y0, float32 &zc) {
							float32 zMin = 1e30f, zMax = -1e30f;
							uint32 nSlice = 0;
							for (uint32 v = 0; v < m.VertexCount(); ++v) {
								const NkVec3f &p = m.positions[v];
								const float32 ex = p.x - S.x,
											  ey = p.y - y0; // (sans std:: : bornes ecrites des deux cotes)
								if (ex < ep && ex > -ep && ey < ep && ey > -ep) {
									zMin = p.z < zMin ? p.z : zMin;
									zMax = p.z > zMax ? p.z : zMax;
									++nSlice;
								}
							}
							if (nSlice >= 3) {
								zc = (zMin + zMax) * 0.5f;
							}
							return nSlice >= 3;
						};
						float32 zc = S.z, yc = S.y;
						if (middleZ(S.y, zc)) {
							float32 yAbove = -1e30f;
							uint32 nSpine = 0;
							for (uint32 v = 0; v < m.VertexCount(); ++v) {
								const NkVec3f &p = m.positions[v];
								const float32 ex = p.x - S.x, ez = p.z - zc, ey = p.y - S.y;
								if (ex < 0.5f * ep && ex > -0.5f * ep && ez < ep && ez > -ep && ey > -ray &&
									ey < 2.f * ep) {
									yAbove = p.y > yAbove ? p.y : yAbove;
									++nSpine;
								}
							}
							if (nSpine >= 3 && yc > yAbove - 1.5f * ep) {
								yc = yAbove - 1.5f * ep;
								(void)middleZ(yc, zc);
							}
							shoulder[s] = V(S.x, yc, zc);
						}
					}
				}
				// ── LE COU : la coupe la plus etroite entre les epaules et le sommet.
				const float32 shoulderY = (shoulder[0].y + shoulder[1].y) * 0.5f;
				float32 neckY = shoulderY + 0.05f * H, neckL = 1e30f, neckZ = 0.f;
				for (uint32 s = 0; s < nc; ++s) {
					if (ys[s] < shoulderY + 0.02f * H || ys[s] > shoulderY + 0.55f * (bmax.y - shoulderY)) {
						continue;
					}
					const int32 i = IslandOf(slices[s], cx);
					if (i < 0) {
						continue;
					}
					const Island &il = slices[s][(uint32)i];
					if (il.x1 - il.x0 < neckL) {
						neckL = il.x1 - il.x0;
						neckY = ys[s];
						neckZ = il.Cz();
					}
				}
				float32 headZ = neckZ;
				{
					const uint32 s = nc - 2u;
					const int32 i = IslandOf(slices[s], cx);
					headZ = i >= 0 ? slices[s][(uint32)i].Cz() : neckZ;
				}
				// ── LES JAMBES : le centre de la section de chaque jambe ; les orteils.
				NkVec3f knee[2], ankle[2], toes[2];
				for (int32 s = 0; s < 2; ++s) {
					const float32 k = s == 0 ? 1.f : -1.f;
					auto LegCenter = [&](float32 y) -> NkVec3f {
						NkVector<Island> il;
						Slice(m, y, xmin, step, cases, il);
						int32 best = -1;
						for (uint32 i = 0; i < (uint32)il.Size(); ++i) {
							if (k * (il[i].Cx() - cx) > 0.f && (best < 0 || il[i].n > il[(uint32)best].n)) {
								best = (int32)i;
							}
						}
						return best >= 0 ? V(il[(uint32)best].Cx(), y, il[(uint32)best].Cz())
										 : V(cx + k * halfTrunk * 0.5f, y, 0.f);
					};
					knee[s] = LegCenter(bmin.y + (groinY - bmin.y) * 0.53f);
					ankle[s] = LegCenter(bmin.y + (groinY - bmin.y) * 0.085f);
					// Les orteils : le sommet du pied le plus en avant (+Z).
					float32 zMax = -1e30f;
					NkVec3f tip = ankle[s];
					for (uint32 v = 0; v < m.VertexCount(); ++v) {
						const NkVec3f &p = m.positions[v];
						if (p.y < bmin.y + 0.06f * H && k * (p.x - cx) > 0.f && p.z > zMax) {
							zMax = p.z;
							tip = p;
						}
					}
					toes[s] = V(tip.x, bmin.y + 0.015f * H, tip.z);
				}
				// La profondeur du bassin.
				float32 groinZ = 0.f;
				{
					NkVector<Island> il;
					Slice(m, groinY + 0.03f * H, xmin, step, cases, il);
					const int32 i = IslandOf(il, cx);
					groinZ = i >= 0 ? il[(uint32)i].Cz() : 0.f;
				}
				SetLandmark(l, "sommet_tete", V(cx, bmax.y, headZ));
				SetLandmark(l, "menton", V(cx, neckY + 0.03f * H, neckZ));
				SetLandmark(l, "aine", V(cx, groinY, groinZ));
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					SetLandmark(l, SidedName("epaule", g).CStr(), shoulder[s]);
					SetLandmark(l, SidedName("coude", g).CStr(), elbow[s]);
					SetLandmark(l, SidedName("poignet", g).CStr(), wrist[s]);
					SetLandmark(l, SidedName("main", g).CStr(), main[s]);
					SetLandmark(l, SidedName("genou", g).CStr(), knee[s]);
					SetLandmark(l, SidedName("cheville", g).CStr(), ankle[s]);
					SetLandmark(l, SidedName("orteils", g).CStr(), toes[s]);
				}
				rp.message = NkString::Format(
					"humanoide : hauteur %.3f, aine a %.0f %% de la hauteur, tronc %.3f de large, %u coupes ; "
					"suppose debout, Y en haut, face a +Z",
					(double)H, (double)((groinY - bmin.y) / H * 100.f), (double)(halfTrunk * 2.f), nc);
				return true;
			}

			bool DetectQuadruped(const NkSkinMesh &m, NkVector<NkRigLandmark> &l, NkAutoRigReport &rp) {
				const NkVec3f bmin = m.bmin, bmax = m.bmax;
				const float32 H = bmax.y - bmin.y, W = bmax.x - bmin.x, L = bmax.z - bmin.z;
				const float32 cx = (bmin.x + bmax.x) * 0.5f;
				if (!(H > 0.f) || !(L > 0.f)) {
					rp.message = NkString("maillage plat");
					return false;
				}
				rp.height = H;
				// ── LES QUATRE PATTES : les sommets pres du sol, en quatre quarts.
				NkVector<NkVec3f> lowPoints;
				float32 z0 = 1e30f, z1 = -1e30f;
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const NkVec3f &p = m.positions[v];
					if (p.y < bmin.y + 0.12f * H) {
						lowPoints.PushBack(p);
						z0 = p.z < z0 ? p.z : z0;
						z1 = p.z > z1 ? p.z : z1;
					}
				}
				const float32 zMil = (z0 + z1) * 0.5f;
				NkVec3f sum[4] = {V(0, 0, 0), V(0, 0, 0), V(0, 0, 0), V(0, 0, 0)};
				uint32 count[4] = {0, 0, 0, 0}; // 0 av.L, 1 av.R, 2 ar.L, 3 ar.R
				for (uint32 i = 0; i < (uint32)lowPoints.Size(); ++i) {
					const NkVec3f &p = lowPoints[i];
					const uint32 q = (p.z >= zMil ? 0u : 2u) + (p.x >= cx ? 0u : 1u);
					sum[q] = Add(sum[q], p);
					++count[q];
				}
				for (uint32 q = 0; q < 4; ++q) {
					if (count[q] < 4) {
						rp.message = NkString(
							"quatre pattes introuvables pres du sol (le corps est-il le long de Z, Y en haut ?)");
						return false;
					}
					sum[q] = Mul(sum[q], 1.f / (float32)count[q]);
				}
				const float32 zAv = (sum[0].z + sum[1].z) * 0.5f, zAr = (sum[2].z + sum[3].z) * 0.5f;
				// ── LE VENTRE ET LE DOS entre les pattes.
				float32 belly = 1e30f, back = -1e30f;
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const NkVec3f &p = m.positions[v];
					if (std::fabs(p.x - cx) < W * 0.12f && p.z < zAv && p.z > zAr) {
						belly = p.y < belly ? p.y : belly;
						back = p.y > back ? p.y : back;
					}
				}
				if (belly > 1e29f) {
					belly = bmin.y + 0.45f * H;
					back = bmin.y + 0.75f * H;
				}
				const float32 ys = belly + 0.6f * (back - belly);
				// ── LA TETE (vers +Z) et LA QUEUE (vers -Z).
				NkVec3f snout = V(cx, ys, bmax.z);
				float32 zMax = -1e30f, zMin = 1e30f;
				NkVec3f tail = V(cx, ys, bmin.z);
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const NkVec3f &p = m.positions[v];
					if (p.y > belly && p.z > zMax) {
						zMax = p.z;
						snout = p;
					}
					if (p.y > belly && p.z < zMin) {
						zMin = p.z;
						tail = p;
					}
				}
				NkVector<NkVec3f> head;
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const NkVec3f &p = m.positions[v];
					if (p.z > snout.z - 0.2f * L && p.y > belly) {
						head.PushBack(p);
					}
				}
				const NkVec3f skull = head.Empty() ? snout : Center(head);
				// LA QUEUE : la ou la coupe (en Z) du corps devient ETROITE derriere les
				// pattes arriere, puis les centres de ses deux bouts.
				float32 widthRef = 0.f;
				auto Width = [&](float32 z) -> float32 {
					float32 x0 = 1e30f, x1 = -1e30f;
					for (uint32 v = 0; v < m.VertexCount(); ++v) {
						const NkVec3f &p = m.positions[v];
						if (std::fabs(p.z - z) < L / 120.f && p.y > belly) {
							x0 = p.x < x0 ? p.x : x0;
							x1 = p.x > x1 ? p.x : x1;
						}
					}
					return x1 > x0 ? x1 - x0 : 0.f;
				};
				widthRef = Width(zAr);
				float32 zTail = zAr - 0.1f * L;
				for (float32 z = zAr; z > bmin.z; z -= L / 80.f) {
					if (Width(z) < 0.4f * widthRef) {
						zTail = z;
						break;
					}
				}
				NkVector<NkVec3f> qpts;
				float32 zTip = 1e30f;
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const NkVec3f &p = m.positions[v];
					if (p.z < zTail && p.y > belly) {
						qpts.PushBack(p);
						zTip = p.z < zTip ? p.z : zTip;
					}
				}
				NkVec3f tailBase = V(cx, ys, zTail), tailTip = V(cx, tail.y, tail.z);
				if (qpts.Size() >= 6) {
					NkVector<NkVec3f> start, end;
					for (uint32 i = 0; i < (uint32)qpts.Size(); ++i) {
						if (qpts[i].z > zTail - 0.05f * L) {
							start.PushBack(qpts[i]);
						}
						if (qpts[i].z < zTip + 0.04f * L) {
							end.PushBack(qpts[i]);
						}
					}
					if (!start.Empty()) {
						tailBase = Center(start);
					}
					if (!end.Empty()) {
						tailTip = Center(end);
					}
				}
				SetLandmark(l, "museau", V(cx, snout.y, snout.z));
				SetLandmark(l, "crane", V(cx, skull.y, skull.z));
				SetLandmark(l, "garrot", V(cx, ys, zAv));
				SetLandmark(l, "bassin", V(cx, ys, zAr));
				SetLandmark(l, "queue_base", V(cx, tailBase.y, tailBase.z));
				SetLandmark(l, "queue_bout", V(cx, tailTip.y, tailTip.z));
				const float32 top = belly + 0.35f * (ys - belly);
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					const NkVec3f av = sum[s], ar = sum[2 + s];
					const NkVec3f topAv = V(av.x, top, av.z), pAv = V(av.x, bmin.y + 0.02f * H, av.z);
					const NkVec3f topAr = V(ar.x, top, ar.z), pAr = V(ar.x, bmin.y + 0.02f * H, ar.z);
					SetLandmark(l, SidedName("epaule_av", g).CStr(), topAv);
					SetLandmark(l, SidedName("coude_av", g).CStr(),
								Add(Lerp(topAv, pAv, 0.42f), V(0.f, 0.f, -0.02f * L)));
					SetLandmark(l, SidedName("poignet_av", g).CStr(), Lerp(topAv, pAv, 0.78f));
					SetLandmark(l, SidedName("patte_av", g).CStr(), pAv);
					SetLandmark(l, SidedName("hanche_ar", g).CStr(), topAr);
					SetLandmark(l, SidedName("genou_ar", g).CStr(),
								Add(Lerp(topAr, pAr, 0.38f), V(0.f, 0.f, 0.03f * L)));
					SetLandmark(l, SidedName("jarret_ar", g).CStr(),
								Add(Lerp(topAr, pAr, 0.7f), V(0.f, 0.f, -0.03f * L)));
					SetLandmark(l, SidedName("patte_ar", g).CStr(), pAr);
				}
				rp.message = NkString::Format(
					"quadrupede : longueur %.3f, ventre a %.0f %% de la hauteur ; suppose debout, tete vers +Z",
					(double)L, (double)((belly - bmin.y) / H * 100.f));
				return true;
			}

			bool DetectChain(const NkSkinMesh &m, NkVector<NkRigLandmark> &l, NkAutoRigReport &rp) {
				if (m.VertexCount() < 2) {
					rp.message = NkString("maillage vide");
					return false;
				}
				const NkVec3f c = Center(m.positions);
				const NkVec3f d = PrincipalAxis(m.positions, c);
				float32 t0 = 1e30f, t1 = -1e30f;
				for (uint32 v = 0; v < m.VertexCount(); ++v) {
					const float32 t = Dot(Sub(m.positions[v], c), d);
					t0 = t < t0 ? t : t0;
					t1 = t > t1 ? t : t1;
				}
				const float32 margin = (t1 - t0) * 0.03f;
				SetLandmark(l, "debut", Add(c, Mul(d, t0 + margin)));
				SetLandmark(l, "fin", Add(c, Mul(d, t1 - margin)));
				rp.message = NkString::Format("chaine le long de l'axe principal (%.2f, %.2f, %.2f), longueur %.3f",
											  (double)d.x, (double)d.y, (double)d.z, (double)(t1 - t0));
				return true;
			}
		} // namespace

		bool NkRigDetectLandmarks(const NkSkinMesh &meshIn, NkRigTemplate t, const NkAutoRigOptions &opt,
								  NkVector<NkRigLandmark> &out, NkAutoRigReport *report) {
			NkAutoRigReport local;
			NkAutoRigReport &rp = report != nullptr ? *report : local;
			rp = NkAutoRigReport{};
			NkSkinMesh copy;
			const NkSkinMesh *pm = &meshIn;
			if (!(meshIn.Diagonal() > 0.f) && meshIn.VertexCount() > 0) {
				copy.positions = meshIn.positions;
				copy.indices = meshIn.indices;
				copy.BuildTopology();
				pm = &copy;
			}
			const NkSkinMesh &m = *pm;
			NkRigDefaultLandmarks(t, m.bmin, m.bmax, out);
			if (m.TriangleCount() == 0) {
				rp.message = NkString("maillage sans triangles");
				return false;
			}
			bool ok = false;
			if (t == NkRigTemplate::NK_RigTemplate_Humanoid) {
				ok = DetectHumanoid(m, opt, out, rp);
			} else if (t == NkRigTemplate::NK_RigTemplate_Quadruped) {
				ok = DetectQuadruped(m, out, rp);
			} else {
				ok = DetectChain(m, out, rp);
			}
			rp.ok = ok;
			return ok;
		}

		// =====================================================================
		// LA CONSTRUCTION
		// =====================================================================
		bool NkRigBuildArmature(NkRigTemplate t, const NkVector<NkRigLandmark> &l, const NkAutoRigOptions &opt,
								NkArmature &a) {
			a = NkArmature();
			if (t == NkRigTemplate::NK_RigTemplate_Chain) {
				const NkVec3f d = LandmarkAt(l, "debut"), f = LandmarkAt(l, "fin");
				const uint32 n = opt.chainLinks < 1 ? 1 : (opt.chainLinks > 48 ? 48 : opt.chainLinks);
				int32 prev = -1;
				for (uint32 k = 0; k < n; ++k) {
					prev = a.Add("chaine", Lerp(d, f, (float32)k / (float32)n),
								 Lerp(d, f, (float32)(k + 1) / (float32)n), prev, prev >= 0);
				}
				return a.Count() == n;
			}
			if (t == NkRigTemplate::NK_RigTemplate_Quadruped) {
				const NkVec3f pelvis = LandmarkAt(l, "bassin"), withers = LandmarkAt(l, "garrot"),
							  skull = LandmarkAt(l, "crane"), snout = LandmarkAt(l, "museau");
				const int32 hips = a.Add("hips", pelvis, Lerp(pelvis, withers, 1.f / 3.f));
				const int32 spine =
					a.Add("spine", a.bones[(uint32)hips].tail, Lerp(pelvis, withers, 2.f / 3.f), hips, true);
				const int32 chest = a.Add("chest", a.bones[(uint32)spine].tail, withers, spine, true);
				const int32 neck = a.Add("neck", withers, skull, chest, true);
				(void)a.Add("head", skull, snout, neck, true);
				const NkVec3f qb = LandmarkAt(l, "queue_base"), qf = LandmarkAt(l, "queue_bout");
				int32 prev = hips;
				for (uint32 k = 0; k < 3; ++k) {
					prev = a.Add("tail", Lerp(qb, qf, (float32)k / 3.f), Lerp(qb, qf, (float32)(k + 1) / 3.f), prev,
								 k > 0);
				}
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					const int32 ua =
						a.Add(SidedName("upperarm", g).CStr(), LandmarkAt(l, SidedName("epaule_av", g).CStr()),
							  LandmarkAt(l, SidedName("coude_av", g).CStr()), chest, false);
					const int32 fa = a.Add(SidedName("forearm", g).CStr(), a.bones[(uint32)ua].tail,
										   LandmarkAt(l, SidedName("poignet_av", g).CStr()), ua, true);
					(void)a.Add(SidedName("hand", g).CStr(), a.bones[(uint32)fa].tail,
								LandmarkAt(l, SidedName("patte_av", g).CStr()), fa, true);
					const int32 th =
						a.Add(SidedName("thigh", g).CStr(), LandmarkAt(l, SidedName("hanche_ar", g).CStr()),
							  LandmarkAt(l, SidedName("genou_ar", g).CStr()), hips, false);
					const int32 sh = a.Add(SidedName("shin", g).CStr(), a.bones[(uint32)th].tail,
										   LandmarkAt(l, SidedName("jarret_ar", g).CStr()), th, true);
					(void)a.Add(SidedName("foot", g).CStr(), a.bones[(uint32)sh].tail,
								LandmarkAt(l, SidedName("patte_ar", g).CStr()), sh, true);
				}
				return true;
			}
			// ── HUMANOIDE ───────────────────────────────────────────────────────
			const NkVec3f groin = LandmarkAt(l, "aine"), chin = LandmarkAt(l, "menton"),
						  vertex = LandmarkAt(l, "sommet_tete");
			const NkVec3f epG = LandmarkAt(l, "epaule.L"), epD = LandmarkAt(l, "epaule.R");
			const float32 H =
				vertex.y - LandmarkAt(l, "cheville.L").y > 1e-4f ? vertex.y - LandmarkAt(l, "cheville.L").y : 1.f;
			const float32 zSpine = (groin.z + chin.z) * 0.5f;
			const NkVec3f p0 = V(groin.x, groin.y + 0.04f * H, groin.z);
			const NkVec3f pn = V(groin.x, (epG.y + epD.y) * 0.5f + 0.01f * H, zSpine);
			const uint32 nv = opt.vertebrae < 2 ? 2 : (opt.vertebrae > 6 ? 6 : opt.vertebrae);
			static const char *const kNames[6] = {"hips", "spine", "chest", "chest.001", "chest.002", "chest.003"};
			const char *names[6] = {"hips", "spine", "chest", "chest.001", "chest.002", "chest.003"};
			if (nv == 2) {
				names[1] = "chest";
			}
			(void)kNames;
			int32 prev = -1;
			for (uint32 k = 0; k < nv; ++k) {
				prev = a.Add(names[k], Lerp(p0, pn, (float32)k / (float32)nv),
							 Lerp(p0, pn, (float32)(k + 1) / (float32)nv), prev, prev >= 0);
			}
			const int32 hips = 0, chest = prev;
			const int32 neck = a.Add("neck", pn, V(chin.x, chin.y, chin.z), chest, true);
			(void)a.Add("head", a.bones[(uint32)neck].tail, vertex, neck, true);
			int32 uaS[2] = {-1, -1}; // (07/12) bras et avant-bras, pour leurs os de torsion
			int32 faS[2] = {-1, -1};
			for (int32 s = 0; s < 2; ++s) {
				const bool g = s == 0;
				const NkVec3f ep = LandmarkAt(l, SidedName("epaule", g).CStr()),
							  co = LandmarkAt(l, SidedName("coude", g).CStr());
				const NkVec3f po = LandmarkAt(l, SidedName("poignet", g).CStr()),
							  ma = LandmarkAt(l, SidedName("main", g).CStr());
				const NkVec3f clavicle = V(pn.x + (ep.x - pn.x) * 0.18f, pn.y - 0.015f * H, (pn.z + ep.z) * 0.5f);
				const int32 sh = a.Add(SidedName("shoulder", g).CStr(), clavicle, ep, chest, false);
				const int32 ua = a.Add(SidedName("upperarm", g).CStr(), ep, co, sh, true);
				const int32 fa = a.Add(SidedName("forearm", g).CStr(), co, po, ua, true);
				(void)a.Add(SidedName("hand", g).CStr(), po, ma, fa, true);
				uaS[s] = ua;
				faS[s] = fa;
				const NkVec3f ge = LandmarkAt(l, SidedName("genou", g).CStr()),
							  ch = LandmarkAt(l, SidedName("cheville", g).CStr());
				const NkVec3f ot = LandmarkAt(l, SidedName("orteils", g).CStr());
				const NkVec3f hip = V(ge.x, p0.y - 0.035f * H, (groin.z + ge.z) * 0.5f);
				const int32 th = a.Add(SidedName("thigh", g).CStr(), hip, ge, hips, false);
				const int32 sn = a.Add(SidedName("shin", g).CStr(), ge, ch, th, true);
				const NkVec3f ball = V(Lerp(ch, ot, 0.7f).x, ot.y + 0.01f * H, Lerp(ch, ot, 0.7f).z);
				const int32 ft = a.Add(SidedName("foot", g).CStr(), ch, ball, sn, true);
				(void)a.Add(SidedName("toe", g).CStr(), ball, ot, ft, true);
			}
			// (07/12/2026) LES OS DE TORSION (Rodolf, 07/12 : « ajoute », « partout ou c'est
			// necessaire »). Ajoutes APRES les 21 autres : leurs indices ne bougent pas. Avant-bras (papillote
			// 29,2 % contre 15,4 chez Tripo), bras (26 a 29 contre 24,6), cou (18 contre 16,6) ; cuisse et jambe
			// deja sous 10 % : rien. Criteres de l'etude du rig (F). Masque
			// d'etude NK_RIG_TORSION (1 avant-bras, 2 bras, 4 cou ; 7 par defaut) : chaque os juge avec et sans lui.
			// Os NON connecte, NON deformant pendant le calcul des poids (NkRigDocument::AutoWeights les partage).
			const char *maskText = env::GetEnvVar("NK_RIG_TORSION");
			const int32 mask =
				(maskText != nullptr && maskText[0] >= '0' && maskText[0] <= '7') ? (int32)(maskText[0] - '0') : 7;
			const auto torsion = [&a](const NkString &name, int32 parent, float32 start, float32 end,
									  const NkString &source, float32 fraction) {
				// Copies par VALEUR : Add peut reallouer a.bones.
				const NkVec3f ph = a.bones[(uint32)parent].head, pq = a.bones[(uint32)parent].tail;
				const int32 t = a.Add(name.CStr(), Lerp(ph, pq, start), Lerp(ph, pq, end), parent, false);
				if (t >= 0) {
					a.bones[(uint32)t].twistSource = source;
					a.bones[(uint32)t].twistFraction = fraction;
				}
			};
			for (int32 s = 0; s < 2; ++s) {
				const bool g = s == 0;
				if ((mask & 1) != 0 && faS[s] >= 0) {
					torsion(SidedName("forearm_twist", g), faS[s], 0.5f, 1.f, SidedName("hand", g), 0.5f);
				}
				if ((mask & 2) != 0 && uaS[s] >= 0) {
					torsion(SidedName("upperarm_twist", g), uaS[s], 0.f, 0.5f, SidedName("upperarm", g), -0.5f);
				}
			}
			if ((mask & 4) != 0) {
				torsion(NkString("neck_twist"), neck, 0.5f, 1.f, NkString("head"), 0.5f);
			}
			// (08/12/2026, PLAN_epaule_rig etape 4) L'OS D'AIDE DE L'EPAULE, sous NK_RIG34_AIDE=1
			// SEULEMENT : le squelette Rihen ne change pas par defaut (la decision d'ajouter ces os appartient a
			// Rodolf). Ajoute APRES tous les autres os : leurs indices ne bougent pas. upperarm_swing : parent
			// shoulder, tete a l'epaule, queue au quart du bras, deformant, swingSource upperarm, fraction 0,5 ;
			// NK_RIG34_AIDE_F=0 ou 1 : les contre-epreuves de CRITERES_34.
			const char *varHelper = env::GetEnvVar("NK_RIG34_AIDE");
			if (varHelper != nullptr && varHelper[0] == '1') {
				const char *varHelperF = env::GetEnvVar("NK_RIG34_AIDE_F");
				// (CRITERES_36 section 0) « 0.d » (un chiffre apres la virgule) vaut d/10 ; « 0 »
				// et « 1 » comme avant.
				float32 fHelper = (varHelperF != nullptr && varHelperF[0] == '0')
									  ? 0.f
									  : ((varHelperF != nullptr && varHelperF[0] == '1') ? 1.f : 0.5f);
				if (varHelperF != nullptr && varHelperF[0] == '0' && varHelperF[1] == '.' && varHelperF[2] >= '0' &&
					varHelperF[2] <= '9' && varHelperF[3] == '\0') {
					fHelper = (float32)(varHelperF[2] - '0') / 10.f;
				}
				for (int32 s = 0; s < 2; ++s) {
					const bool g = s == 0;
					const int32 ua = uaS[s];
					if (ua < 0 || a.bones[(uint32)ua].parent < 0) {
						continue;
					}
					// Copies par VALEUR : Add peut reallouer a.bones.
					const int32 shHelper = a.bones[(uint32)ua].parent;
					const NkVec3f epA = a.bones[(uint32)ua].head, coA = a.bones[(uint32)ua].tail;
					const int32 ha =
						a.Add(SidedName("upperarm_swing", g).CStr(), epA, Lerp(epA, coA, 0.25f), shHelper, false);
					if (ha >= 0) {
						a.bones[(uint32)ha].swingSource = SidedName("upperarm", g);
						a.bones[(uint32)ha].swingFraction = fHelper;
					}
				}
			}
			return true;
		}

		// =====================================================================
		// LES CONTROLES
		// =====================================================================
		void NkRigGenerateControls(NkRigTemplate t, const NkArmature &arm, NkVector<NkRigControl> &out) {
			out.Clear();
			auto Ik = [&](const char *name, const char *a, const char *b, const char *c, const NkVec3f &dirPole) {
				const int32 ia = arm.Find(a), ib = arm.Find(b), ic = arm.Find(c);
				if (ia < 0 || ib < 0 || ic < 0) {
					return;
				}
				NkRigControl k;
				k.name = NkString(name);
				k.kind = NkRigControlKind::NK_RigControlKind_IK_Two_Bone;
				k.chain.PushBack(ia);
				k.chain.PushBack(ib);
				k.chain.PushBack(ic);
				k.target = arm.bones[(uint32)ic].head;
				const NkVec3f elbow = arm.bones[(uint32)ib].head;
				const float32 l = arm.Length((uint32)ia) + arm.Length((uint32)ib);
				// Le pole : du cote ou le coude (le genou) est deja plie, sinon `dirPole`.
				const NkVec3f middle = Lerp(arm.bones[(uint32)ia].head, arm.bones[(uint32)ic].head, 0.5f);
				NkVec3f bent = Sub(elbow, middle);
				const NkVec3f axis = Norm(Sub(arm.bones[(uint32)ic].head, arm.bones[(uint32)ia].head));
				bent = Sub(bent, Mul(axis, Dot(bent, axis)));
				const NkVec3f dir = Len(bent) > l * 0.02f ? Norm(bent) : dirPole;
				k.pole = Add(elbow, Mul(dir, l * 0.6f));
				out.PushBack(k);
			};
			auto Chain = [&](const char *name, NkRigControlKind kind, const char *const *bones, uint32 n, bool tip) {
				NkRigControl k;
				k.name = NkString(name);
				k.kind = kind;
				for (uint32 i = 0; i < n; ++i) {
					const int32 b = arm.Find(bones[i]);
					if (b >= 0) {
						k.chain.PushBack(b);
					}
				}
				if (k.chain.Empty()) {
					return;
				}
				const uint32 last = (uint32)k.chain[(uint32)k.chain.Size() - 1u];
				k.target = tip ? arm.bones[last].tail : arm.bones[(uint32)k.chain[0]].head;
				out.PushBack(k);
			};
			const NkVec3f forward = V(0.f, 0.f, 1.f), backward = V(0.f, 0.f, -1.f);
			if (t == NkRigTemplate::NK_RigTemplate_Humanoid) {
				static const char *const kRoot[1] = {"hips"};
				static const char *const kSpine[4] = {"hips", "spine", "chest", "chest.001"};
				Chain("racine", NkRigControlKind::NK_RigControlKind_Root, kRoot, 1, false);
				Chain("colonne", NkRigControlKind::NK_RigControlKind_Spine, kSpine, 4, true);
				Ik("IK_bras.L", "upperarm.L", "forearm.L", "hand.L", backward);
				Ik("IK_bras.R", "upperarm.R", "forearm.R", "hand.R", backward);
				Ik("IK_jambe.L", "thigh.L", "shin.L", "foot.L", forward);
				Ik("IK_jambe.R", "thigh.R", "shin.R", "foot.R", forward);
				static const char *const kHead[1] = {"head"};
				Chain("regard", NkRigControlKind::NK_RigControlKind_Look_At, kHead, 1, true);
			} else if (t == NkRigTemplate::NK_RigTemplate_Quadruped) {
				static const char *const kRoot[1] = {"hips"};
				static const char *const kSpine[3] = {"hips", "spine", "chest"};
				Chain("racine", NkRigControlKind::NK_RigControlKind_Root, kRoot, 1, false);
				Chain("colonne", NkRigControlKind::NK_RigControlKind_Spine, kSpine, 3, true);
				Ik("IK_patte_av.L", "upperarm.L", "forearm.L", "hand.L", backward);
				Ik("IK_patte_av.R", "upperarm.R", "forearm.R", "hand.R", backward);
				Ik("IK_patte_ar.L", "thigh.L", "shin.L", "foot.L", forward);
				Ik("IK_patte_ar.R", "thigh.R", "shin.R", "foot.R", forward);
				static const char *const kHead[1] = {"head"};
				Chain("regard", NkRigControlKind::NK_RigControlKind_Look_At, kHead, 1, true);
			} else {
				NkVector<const char *> bones;
				for (uint32 b = 0; b < arm.Count(); ++b) {
					bones.PushBack(arm.bones[b].name.CStr());
				}
				Chain("chaine", NkRigControlKind::NK_RigControlKind_Spine, bones.Data(), (uint32)bones.Size(), true);
			}
		}

		// =====================================================================
		// L'IK A DEUX OS
		// =====================================================================
		bool NkSolveTwoBoneIK(const NkVec3f &a, const NkVec3f &b, const NkVec3f &c, const NkVec3f &target,
							  const NkVec3f &pole, NkVec3f &bOut, NkVec3f &cOut) {
			const float32 lab = Dist(a, b), lbc = Dist(b, c);
			const NkVec3f at = Sub(target, a);
			float32 lat = Len(at);
			const NkVec3f dir = Norm(at, Norm(Sub(c, a)));
			bool reached = true;
			const float32 maximum = (lab + lbc) * 0.99999f, minimum = std::fabs(lab - lbc) * 1.00001f + 1e-7f;
			if (lat > maximum) {
				lat = maximum;
				reached = false;
			} else if (lat < minimum) {
				lat = minimum;
				reached = false;
			}
			// La direction du coude : le pole projete sur le plan normal a `dir`.
			NkVec3f vp = Sub(pole, a);
			vp = Sub(vp, Mul(dir, Dot(vp, dir)));
			if (Len(vp) < 1e-6f) {
				vp = Sub(b, a);
				vp = Sub(vp, Mul(dir, Dot(vp, dir)));
			}
			if (Len(vp) < 1e-6f) {
				vp = std::fabs(dir.y) < 0.9f ? Cross(dir, V(0.f, 1.f, 0.f)) : Cross(dir, V(1.f, 0.f, 0.f));
			}
			const NkVec3f n = Norm(vp);
			float32 cosA = (lab * lab + lat * lat - lbc * lbc) / (2.f * lab * lat);
			cosA = cosA > 1.f ? 1.f : (cosA < -1.f ? -1.f : cosA);
			const float32 sinA = std::sqrt(1.f - cosA * cosA);
			bOut = Add(a, Add(Mul(dir, lab * cosA), Mul(n, lab * sinA)));
			cOut = Add(a, Mul(dir, lat));
			return reached;
		}

		namespace {
			/// La rotation minimale de u vers v (axe, angle).
			void FromTo(const NkVec3f &u0, const NkVec3f &v0, NkVec3f &axis, float32 &angle) {
				const NkVec3f u = Norm(u0), v = Norm(v0);
				const NkVec3f c = Cross(u, v);
				const float32 s = Len(c), d = Dot(u, v);
				angle = std::atan2(s, d);
				if (s > 1e-7f) {
					axis = Mul(c, 1.f / s);
				} else {
					axis = std::fabs(u.y) < 0.9f ? Norm(Cross(u, V(0.f, 1.f, 0.f))) : Norm(Cross(u, V(1.f, 0.f, 0.f)));
				}
			}

			/// Tourne une matrice monde autour du point p (axes ET position).
			NkMat4f RotateAboutPoint(const NkMat4f &m, const NkVec3f &axis, float32 angle, const NkVec3f &p) {
				if (std::fabs(angle) < 1e-9f) {
					return m;
				}
				NkMat4f r = m;
				const NkVec3f x = RotateVector(AxisX(m), axis, angle), y = RotateVector(AxisY(m), axis, angle),
							  z = RotateVector(AxisZ(m), axis, angle);
				const NkVec3f o = Add(p, RotateVector(Sub(Origin(m), p), axis, angle));
				r.m00 = x.x;
				r.m01 = x.y;
				r.m02 = x.z;
				r.m10 = y.x;
				r.m11 = y.y;
				r.m12 = y.z;
				r.m20 = z.x;
				r.m21 = z.y;
				r.m22 = z.z;
				r.m30 = o.x;
				r.m31 = o.y;
				r.m32 = o.z;
				return r;
			}
		} // namespace

		bool NkApplyTwoBoneIK(NkMat4f *world, uint32 ia, uint32 ib, uint32 ic, const NkVec3f &target,
							  const NkVec3f &pole) {
			const NkVec3f a = Origin(world[ia]), b = Origin(world[ib]), c = Origin(world[ic]);
			NkVec3f b2, c2;
			const bool ok = NkSolveTwoBoneIK(a, b, c, target, pole, b2, c2);
			NkVec3f axis1;
			float32 ang1;
			FromTo(Sub(b, a), Sub(b2, a), axis1, ang1);
			world[ia] = RotateAboutPoint(world[ia], axis1, ang1, a);
			world[ib] = RotateAboutPoint(world[ib], axis1, ang1, a);
			world[ic] = RotateAboutPoint(world[ic], axis1, ang1, a);
			const NkVec3f cAfter = Origin(world[ic]);
			NkVec3f axis2;
			float32 ang2;
			FromTo(Sub(cAfter, b2), Sub(c2, b2), axis2, ang2);
			world[ib] = RotateAboutPoint(world[ib], axis2, ang2, b2);
			world[ic] = RotateAboutPoint(world[ic], axis2, ang2, b2);
			return ok;
		}

	} // namespace anim
} // namespace nkentseu
