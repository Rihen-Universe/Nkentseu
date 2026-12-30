// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkCreatureVolumes.cpp — les muscles M1 posés sur la peau G2a (voir l'en-tête)
// =============================================================================

#include "NKRenderer/Mesh/NkCreatureVolumes.h"
#include "NKRenderer/Mesh/NkEditMesh.h"
#include "NKMath/NkFunctions.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {
		namespace {
			NkVec3f V3(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			NkVec3f Plus(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			NkVec3f Moins(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			NkVec3f Times(const NkVec3f &a, float32 k) {
				return V3(a.x * k, a.y * k, a.z * k);
			}

			float32 Scal(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			NkVec3f Vect(const NkVec3f &a, const NkVec3f &b) {
				return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			float32 Norme(const NkVec3f &a) {
				return math::NkSqrt(Scal(a, a));
			}

			NkVec3f Unitaire(const NkVec3f &a) {
				const float32 n = Norme(a);
				return n > 1e-20f ? Times(a, 1.f / n) : V3(0.f, 0.f, 0.f);
			}

			float32 Abs(float32 x) {
				return x < 0.f ? -x : x;
			}

			float32 Min(float32 a, float32 b) {
				return a < b ? a : b;
			}

			/**
			 * @brief Distance du point p a la CAPSULE de l'os b (distance a son segment moins
			 *        le rayon de sa section au point le plus proche) ; `radiale` recoit la
			 *        direction unitaire depuis l'axe (nulle si p est sur l'axe).
			 */
			float32 DistanceCapsule(const NkR32Document &doc, const NkVector<NkR32Frame> &reps, uint32 b,
									const NkVec3f &p, NkVec3f *radiale) {
				const NkR32Frame &ro = reps[b];
				const NkVec3f axe = Unitaire(ro.axe);
				float32 ax = Scal(Moins(p, ro.root), axe);
				ax = ax < 0.f ? 0.f : (ax > ro.length ? ro.length : ax);
				const NkVec3f d = Moins(p, Plus(ro.root, Times(axe, ax)));
				const float32 dist = Norme(d);
				float32 dl = 0.f;
				float32 dh = 0.f;
				NkR32Section(doc.os[b], ro.length > 0.f ? ax / ro.length : 0.f, dl, dh);
				if (radiale) {
					*radiale = dist > 1e-9f ? Times(d, 1.f / dist) : V3(0.f, 0.f, 0.f);
				}
				return dist - dl;
			}

			/**
			 * (lot 9) Le rayon de la section de l'os b au point de son axe le plus proche de p
			 * (le meme point que DistanceCapsule).
			 */
			float32 CapsuleRadius(const NkR32Document &doc, const NkVector<NkR32Frame> &reps, uint32 b,
								  const NkVec3f &p) {
				const NkR32Frame &ro = reps[b];
				const NkVec3f axe = Unitaire(ro.axe);
				float32 ax = Scal(Moins(p, ro.root), axe);
				ax = ax < 0.f ? 0.f : (ax > ro.length ? ro.length : ax);
				float32 dl = 0.f;
				float32 dh = 0.f;
				NkR32Section(doc.os[b], ro.length > 0.f ? ax / ro.length : 0.f, dl, dh);
				return dl;
			}

			/**
			 * (lot 9) La largeur du fondu de la DIRECTION de poussee, en rayons de la capsule
			 * la plus proche : NK_G3_NORMALE_LISSE=<f> (decimal ; 0 = l'union dure du lot 2).
			 */
			float32 SmoothNormalWidth(float32 byDefault) {
				const char *e = env::GetEnvVar("NK_G3_NORMALE_LISSE");
				if (!e) {
					return byDefault;
				}
				float32 v = 0.f;
				float32 scale = 0.f;
				for (const char *c = e; *c; ++c) {
					if (*c == '.' || *c == ',') {
						scale = 1.f;
						continue;
					}
					if (*c < '0' || *c > '9') {
						break;
					}
					if (scale > 0.f) {
						scale *= 0.1f;
						v += scale * (float32)(*c - '0');
					} else {
						v = v * 10.f + (float32)(*c - '0');
					}
				}
				return v;
			}

			bool JonctionHarmonique() {
				const char *e = env::GetEnvVar("NK_G3_JONCTION_HARMONIQUE");
				return e && e[0] == '1';
			}

			// (lot 13) LA DIRECTION DE POUSSEE PAR LA NORMALE DE LA PEAU, levier de
			// mesure NK_G3_DIRECTION_PEAU : 0 ou absent : la radiale de la capsule la plus proche
			// (le defaut, lot 2) ; 1 : les sommets de JONCTION (bout d'un os qui porte deux enfants
			// ou plus : le cube et les ponts) suivent la normale de la peau de base (moyenne des
			// faces) ; 3 : la jonction et les anneaux 0 et 1 de ses enfants ; 2 : tous les sommets.
			// MESURE (lot 13, 24/12, sous le raccord compense) : =1 / =3 / =2 : garrot du muscle
			// 70,7 -> 172,6 / 172,8 / 172,8 et 15 auto-intersections (« cou x cou ») : a la jonction
			// la normale de la peau pointe le long d'un os enfant, le rayon traverse le muscle de cet
			// os dans sa longueur. REFUTE, le levier reste ETEINT (la radiale de capsule, perpendiculaire
			// a l'os, sort vite de l'ellipsoide : c'est sa raison d'etre).
			uint32 DirectionPeau() {
				const char *e = env::GetEnvVar("NK_G3_DIRECTION_PEAU");
				if (!e || e[0] < '1' || e[0] > '3') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			bool SameName(const char *a, const char *b); // plus bas : deux noms d'os egaux

			// (lot 13) Le marquage des sommets qui suivent la normale de la peau (voir
			// DirectionPeau) : 1 si le sommet est concerne par le mode.
			void MarquerDirectionPeau(const NkR32Document &doc, const NkR32Skin &peau, uint32 mode,
									  NkVector<uint8> &mark) {
				const uint32 nv = peau.maillage.VertCount();
				const uint32 nOs = (uint32)doc.os.Size();
				mark.Resize(nv);
				NkVector<uint32> nEnf;
				NkVector<int32> parent;
				nEnf.Resize(nOs);
				parent.Resize(nOs);
				for (uint32 o = 0u; o < nOs; ++o) {
					nEnf[o] = 0u;
					parent[o] = -1;
				}
				for (uint32 c = 0u; c < nOs; ++c) {
					for (uint32 o = 0u; o < nOs; ++o) {
						if (doc.os[c].parent[0] && SameName(doc.os[c].parent, doc.os[o].name)) {
							++nEnf[o];
							parent[c] = (int32)o;
						}
					}
				}
				for (uint32 v = 0u; v < nv; ++v) {
					const NkR32VertexAddress &a = peau.sommets[v];
					const bool jonction = a.lieu == NkR32Place::NK_R32Place_Far_End && a.os < nOs && nEnf[a.os] >= 2u;
					const bool nearChild = a.lieu == NkR32Place::NK_R32Place_Tube && a.os < nOs && parent[a.os] >= 0 &&
										   nEnf[(uint32)parent[a.os]] >= 2u && a.ring <= 1;
					uint8 x = 0u;
					if (mode == 2u) {
						x = 1u;
					} else if (mode == 1u) {
						x = jonction ? 1u : 0u;
					} else if (mode == 3u) {
						x = (jonction || nearChild) ? 1u : 0u;
					}
					mark[v] = x;
				}
			}

			bool SameName(const char *a, const char *b) {
				uint32 i = 0u;
				while (a[i] && a[i] == b[i]) {
					++i;
				}
				return a[i] == b[i];
			}

			/**
			 * (lot 9) Le deplacement des sommets de jonction devient la moyenne de celui de
			 * leurs voisins (Jacobi amorti, 200 passes, deterministe) ; les autres sommets
			 * sont le bord fixe. Un deplacement nul partout reste nul au bit pres.
			 */
			void LisserDeplacementsJonction(const NkR32Document &doc, const NkR32Skin &peau,
											NkVector<NkVec3f> &targets) {
				const NkEditMesh &m = peau.maillage;
				const uint32 nv = m.VertCount();
				const uint32 nOs = (uint32)doc.os.Size();
				NkVector<uint32> nEnf;
				nEnf.Resize(nOs);
				for (uint32 o = 0u; o < nOs; ++o) {
					nEnf[o] = 0u;
				}
				for (uint32 c = 0u; c < nOs; ++c) {
					for (uint32 o = 0u; o < nOs; ++o) {
						if (doc.os[c].parent[0] && SameName(doc.os[c].parent, doc.os[o].name)) {
							++nEnf[o];
						}
					}
				}
				NkVector<uint8> free;
				free.Resize(nv);
				uint32 nFree = 0u;
				for (uint32 v = 0u; v < nv; ++v) {
					const NkR32VertexAddress &a = peau.sommets[v];
					free[v] = (a.lieu == NkR32Place::NK_R32Place_Far_End && a.os < nOs && nEnf[a.os] >= 2u) ? 1u : 0u;
					nFree += free[v];
				}
				if (nFree == 0u) {
					return;
				}
				// Les aretes, une fois (chaque arete d'une face ; une arete partagee compte
				// deux fois, des deux cotes : la moyenne reste symetrique).
				NkVector<uint32> aretes;
				NkVector<NkEmId> fv;
				for (uint32 f = 0u; f < m.FaceCount(); ++f) {
					if (!m.faces[f].alive) {
						continue;
					}
					m.GetFaceVerts((NkEmId)f, fv);
					const uint32 c = (uint32)fv.Size();
					for (uint32 k = 0u; k < c; ++k) {
						aretes.PushBack((uint32)fv[k]);
						aretes.PushBack((uint32)fv[(k + 1u) % c]);
					}
				}
				NkVector<NkVec3f> dep;
				NkVector<NkVec3f> sum;
				NkVector<uint32> nb;
				dep.Resize(nv);
				sum.Resize(nv);
				nb.Resize(nv);
				for (uint32 v = 0u; v < nv; ++v) {
					dep[v] = Moins(targets[v], m.verts[v].pos);
				}
				for (uint32 it = 0u; it < 200u; ++it) {
					for (uint32 v = 0u; v < nv; ++v) {
						sum[v] = V3(0.f, 0.f, 0.f);
						nb[v] = 0u;
					}
					for (uint32 e = 0u; e + 1u < (uint32)aretes.Size(); e += 2u) {
						const uint32 a = aretes[e];
						const uint32 b = aretes[e + 1u];
						sum[a] = Plus(sum[a], dep[b]);
						++nb[a];
						sum[b] = Plus(sum[b], dep[a]);
						++nb[b];
					}
					for (uint32 v = 0u; v < nv; ++v) {
						if (free[v] && nb[v]) {
							dep[v] = Plus(Times(dep[v], 0.5f), Times(sum[v], 0.5f / (float32)nb[v]));
						}
					}
				}
				for (uint32 v = 0u; v < nv; ++v) {
					if (free[v]) {
						targets[v] = Plus(m.verts[v].pos, dep[v]);
					}
				}
			}

			uint32 MutationG3() {
				const char *e = env::GetEnvVar("NK_G3_MUTE");
				if (!e || e[0] < '1' || e[0] > '9') {
					return 0u;
				}
				return (uint32)(e[0] - '0');
			}

			// Les refus s'ecrivent avec un format LITTERAL (jamais un format en variable).
			void Refusal(char *pourquoi, uint32 cap, const char *begin, const char *name, const char *end) {
				if (pourquoi && cap) {
					NkSnprintf(pourquoi, cap, "%s%s%s", begin, name, end);
				}
			}

			/** @brief Un volume résolu : son repère monde et ses demi-axes en unités monde. */
			struct Ellipsoid {
					NkVec3f centre;
					NkVec3f u0; ///< le long de l'os
					NkVec3f u1; ///< vers l'avant
					NkVec3f u2; ///< en travers
					float32 a0 = 1.f;
					float32 a1 = 1.f;
					float32 a2 = 1.f;
					float32 k = 0.1f;
			};

			bool Solve(const NkR32Document &doc, const NkVector<NkR32Frame> &reps, const NkCreatureVolume &v,
					   Ellipsoid &e, float32 &r, char *pourquoi, uint32 cap) {
				const int32 i = doc.Find(v.os);
				if (i < 0) {
					Refusal(pourquoi, cap, "volume : l'os `", v.os, "` n'existe pas");
					return false;
				}
				if (v.longHalfAxis <= 0.f || v.forwardHalfAxis <= 0.f || v.crossHalfAxis <= 0.f || v.fusion <= 0.f) {
					Refusal(pourquoi, cap, "volume `", v.name, "` : demi-axes et rayon de fusion doivent etre > 0");
					return false;
				}
				const NkR32Frame &rp = reps[(uint32)i];
				float32 dl = 0.f;
				float32 dh = 0.f;
				NkR32Section(doc.os[(uint32)i], v.s, dl, dh);
				r = dl;
				const NkVec3f axe = Unitaire(rp.axe);
				NkVec3f before = Moins(v.before, Times(axe, Scal(v.before, axe)));
				if (Norme(before) < 1e-6f) {
					Refusal(pourquoi, cap, "volume `", v.name, "` : la direction avant est parallele a l'os");
					return false;
				}
				before = Unitaire(before);
				e.u0 = axe;
				e.u1 = before;
				e.u2 = Vect(axe, before);
				// Contre-epreuve 5 (survie R32) : une longueur FIGEE (0,35, celle de la cuisse
				// du banc) au lieu de celle de l'os : le muscle ne suit plus l'os allonge.
				const float32 length = (MutationG3() == 5u) ? 0.35f : rp.length;
				e.centre = Plus(Plus(rp.root, Times(axe, v.s * length)), Times(before, v.offsetBefore * r));
				e.a0 = v.longHalfAxis * length;
				e.a1 = v.forwardHalfAxis * r;
				e.a2 = v.crossHalfAxis * r;
				e.k = v.fusion * r * (MutationG3() == 3u ? 10.f : 1.f);
				return true;
			}

			/** @brief Distance signée approchée (borne d'Inigo Quilez) du point p à l'ellipsoïde e. */
			float32 Distance(const Ellipsoid &e, const NkVec3f &p) {
				const NkVec3f d = Moins(p, e.centre);
				const float32 x = Scal(d, e.u0);
				const float32 y = Scal(d, e.u1);
				const float32 z = Scal(d, e.u2);
				const float32 x0 = x / e.a0, y0 = y / e.a1, z0 = z / e.a2;
				const float32 x1 = x / (e.a0 * e.a0), y1 = y / (e.a1 * e.a1), z1 = z / (e.a2 * e.a2);
				const float32 k0 = math::NkSqrt(x0 * x0 + y0 * y0 + z0 * z0);
				const float32 k1 = math::NkSqrt(x1 * x1 + y1 * y1 + z1 * z1);
				if (k1 < 1e-20f) {
					const float32 m = e.a0 < e.a1 ? (e.a0 < e.a2 ? e.a0 : e.a2) : (e.a1 < e.a2 ? e.a1 : e.a2);
					return -m;
				}
				return k0 * (k0 - 1.f) / k1;
			}

			/** @brief Le champ le long de la normale : t est la distance a la peau d'origine. */
			float32 Field(const NkVector<Ellipsoid> &es, const NkVec3f &p, const NkVec3f &n, float32 t) {
				const NkVec3f x = Plus(p, Times(n, t));
				float32 f = t;
				// (lot 3, details de la tete) L'union lisse n'est pas associative : pliee
				// dans l'ordre de la liste, deux volumes miroirs PROCHES (orbites, oreilles
				// sur le meme os `tete`) donnaient un ecart de symetrie de 1,6e-5 et 1,6e-4
				// (le sommet miroir voit orbite_d avant orbite_g). Les distances sont donc
				// TRIEES avant le pliage : le resultat ne depend plus que de l'ensemble des
				// valeurs. Contre-epreuve : NK_G3_MUTE=7 (ordre de la liste, ci-dessous).
				static const uint32 mutateField = MutationG3();
				const uint32 nb = (uint32)es.Size();
				if (nb <= 32u && mutateField != 7u) {
					float32 d[32];
					float32 kk[32];
					for (uint32 i = 0u; i < nb; ++i) {
						const float32 di = Distance(es[i], x);
						const float32 ki = es[i].k;
						uint32 j = i;
						while (j > 0u && (d[j - 1u] > di || (d[j - 1u] == di && kk[j - 1u] > ki))) {
							d[j] = d[j - 1u];
							kk[j] = kk[j - 1u];
							--j;
						}
						d[j] = di;
						kk[j] = ki;
					}
					for (uint32 i = 0u; i < nb; ++i) {
						f = NkCreatureUnionLisse(f, d[i], kk[i]);
					}
					return f;
				}
				// Ancien pliage, dans l'ordre de la liste (au-dela de 32 volumes, ou MUTE=7).
				for (uint32 i = 0u; i < nb; ++i) {
					f = NkCreatureUnionLisse(f, Distance(es[i], x), es[i].k);
				}
				return f;
			}
		} // namespace

		float32 NkCreatureUnionLisse(float32 a, float32 b, float32 k) {
			const float32 deviation = Abs(a - b);
			const float32 h = deviation < k ? (k - deviation) / k : 0.f;
			const float32 m = a < b ? a : b;
			return m - h * h * k * 0.25f;
		}

		bool NkCreatureDistanceVolume(const NkR32Document &doc, const NkCreatureVolume &v, const NkVec3f &p,
									  float32 &distance, float32 &sectionRadius) {
			NkVector<NkR32Frame> reps;
			char pq[256];
			if (!NkR32CalculerReperes(doc, reps, pq, sizeof(pq))) {
				return false;
			}
			Ellipsoid e;
			if (!Solve(doc, reps, v, e, sectionRadius, pq, sizeof(pq))) {
				return false;
			}
			distance = Distance(e, p);
			return true;
		}

		bool NkCreatureRepereVolume(const NkR32Document &doc, const NkCreatureVolume &v, NkVec3f &centre,
									NkVec3f axes[3], float32 halfAxes[3]) {
			NkVector<NkR32Frame> reps;
			char pq[256];
			if (!NkR32CalculerReperes(doc, reps, pq, sizeof(pq))) {
				return false;
			}
			Ellipsoid e;
			float32 r = 0.f;
			if (!Solve(doc, reps, v, e, r, pq, sizeof(pq))) {
				return false;
			}
			centre = e.centre;
			axes[0] = e.u0;
			axes[1] = e.u1;
			axes[2] = e.u2;
			halfAxes[0] = e.a0;
			halfAxes[1] = e.a1;
			halfAxes[2] = e.a2;
			return true;
		}

		bool NkCreaturePlaceVolumes(const NkR32Document &doc, NkR32Skin &peau, const NkCreatureVolume *volumes,
									uint32 number, NkCreatureVolumesReport &rapport, char *pourquoi, uint32 cap) {
			rapport = NkCreatureVolumesReport();
			NkVector<NkR32Frame> reps;
			if (!NkR32CalculerReperes(doc, reps, pourquoi, cap)) {
				return false;
			}
			NkVector<Ellipsoid> es;
			for (uint32 i = 0u; i < number; ++i) {
				Ellipsoid e;
				float32 r = 0.f;
				if (!Solve(doc, reps, volumes[i], e, r, pourquoi, cap)) {
					return false;
				}
				es.PushBack(e);
			}
			const uint32 mute = MutationG3();
			// (lot 9) la largeur du fondu de la direction (voir plus bas) ; 0 = l'union dure.
			const float32 fLisse = SmoothNormalWidth(0.f);
			if (mute == 1u || number == 0u) {
				return true; // contre-epreuve 1 : le volume est ignore
			}
			NkEditMesh &m = peau.maillage;
			const uint32 nv = m.VertCount();
			if ((uint32)peau.sommets.Size() != nv) {
				Refusal(pourquoi, cap, "volumes : la peau n'a pas l'adresse de ses sommets (G1 ou plus) ", "", "");
				return false;
			}
			// Normales SORTANTES aux sommets, calculees AVANT tout deplacement (ordre
			// indifferent, donc deterministe). Convention des tubes G1 : la normale de
			// la main droite pointe vers l'INTERIEUR ; la sortante est son oppose.
			NkVector<NkVec3f> normales;
			normales.Resize(nv);
			for (uint32 v = 0u; v < nv; ++v) {
				normales[v] = V3(0.f, 0.f, 0.f);
			}
			NkVector<NkEmId> fv;
			for (uint32 f = 0u; f < m.FaceCount(); ++f) {
				if (!m.faces[f].alive) {
					continue;
				}
				m.GetFaceVerts((NkEmId)f, fv);
				NkVec3f nf = V3(0.f, 0.f, 0.f);
				const uint32 c = (uint32)fv.Size();
				for (uint32 k = 0u; k < c; ++k) {
					const NkVec3f a = m.verts[fv[k]].pos;
					const NkVec3f b = m.verts[fv[(k + 1u) % c]].pos;
					nf.x += (a.y - b.y) * (a.z + b.z);
					nf.y += (a.z - b.z) * (a.x + b.x);
					nf.z += (a.x - b.x) * (a.y + b.y);
				}
				for (uint32 k = 0u; k < c; ++k) {
					normales[fv[k]] = Moins(normales[fv[k]], nf);
				}
			}
			NkVector<NkVec3f> targets;
			targets.Resize(nv);
			// (lot 13) le levier de la direction (eteint par defaut).
			const uint32 modeDirection = DirectionPeau();
			NkVector<uint8> directionMark;
			if (modeDirection != 0u) {
				MarquerDirectionPeau(doc, peau, modeDirection, directionMark);
			}
			for (uint32 v = 0u; v < nv; ++v) {
				const NkVec3f p = m.verts[v].pos;
				targets[v] = p;
				// (lot 2, 23/12) LA DIRECTION : radiale depuis l'os du sommet (le gradient
				// de la capsule de l'os, c'est-a-dire la normale de la peau implicite du
				// §5.9), et non plus la moyenne des normales de faces.
				// POURQUOI : la moyenne des faces depend des LIAISONS, et un pont G2a entre
				// un anneau de M = 12 (un sommet sur le plan median) et le bord d'une face de
				// cube 3 x 3 (aucun sommet sur le plan median) est decale d'un demi-pas :
				// les positions sont symetriques, les liaisons ne le sont pas. Mesure : la
				// normale du sommet median du cou avait x = 0,037 ; le muscle du cou seul
				// rompait la symetrie (ecart 0,006). La direction radiale ne lit que les
				// positions et le squelette : symetrique par construction.
				// L'ancienne ligne, gardee : `const NkVec3f n = Unitaire(normales[v]);`
				// (la moyenne des faces reste le repli d'un sommet pose SUR l'axe).
				// (lot 2, deuxieme essai) Radiale depuis l'os de l'ADRESSE : fausse pres
				// d'une jonction. Les sommets du cube sont adresses au PARENT (s = 1) ; ceux
				// de la face arriere du cube du cou partaient vers l'arriere, le long de la
				// colonne, et traversaient le ventre de bout en bout (0,34 de deplacement,
				// 48 auto-intersections). Gardee en commentaire :
				//   radiale = p - (racine + axe * clamp(<p - racine, axe>, 0, L)) de l'os de l'adresse.
				// RETENUE : la normale de l'UNION DES CAPSULES (le gradient du champ des os) :
				// l'os dont la capsule est la plus proche (distance a l'axe moins le rayon de
				// sa section), et la radiale depuis son axe. A egalite (1e-6), les radiales
				// se moyennent : un sommet median a egale distance des deux epaules garde
				// une direction mediane.
				// (lot 9) L'UNION DURE change de capsule d'un sommet a son voisin : au garrot,
				// les sommets du cube passent de la capsule du cou a celle de colonne.1 et
				// partent dans des directions qui different d'un coup (le muscle du ventre
				// seul y plie la peau a 68,8 deg, 52,1 sans muscle). Le FONDU : chaque
				// capsule pese (1 - (d - dmin) / k)^2, k = fLisse x le rayon de la plus
				// proche ; la direction varie continument (le gradient d'une union lisse).
				// fLisse = 0 (le defaut) : l'union dure (ci-dessous, gardee). MESURE (lot 9) :
				// garrot muscle 77,4 -> 72,9 (f 0,5) et 70,9 (f 1), cible 52,6 non tenue, et
				// 1 a 2 rouges neufs (pli-90 QD) : le levier reste ETEINT.
				NkVec3f n = Unitaire(normales[v]);
				{
					float32 bestOne = 1e30f;
					uint32 bNear = 0u;
					for (uint32 b = 0u; b < (uint32)reps.Size(); ++b) {
						const float32 db = DistanceCapsule(doc, reps, b, p, nullptr);
						if (db < bestOne) {
							bestOne = db;
							bNear = b;
						}
					}
					const float32 kLisse = fLisse * CapsuleRadius(doc, reps, bNear, p);
					NkVec3f sum = V3(0.f, 0.f, 0.f);
					for (uint32 b = 0u; b < (uint32)reps.Size(); ++b) {
						NkVec3f radiale;
						const float32 db = DistanceCapsule(doc, reps, b, p, &radiale);
						if (kLisse > 0.f) {
							const float32 u = 1.f - (db - bestOne) / kLisse;
							if (u > 0.f) {
								sum = Plus(sum, Times(radiale, u * u));
							}
							continue;
						}
						// L'union dure (lot 2) : les seules capsules a egalite (1e-6).
						if (db <= bestOne + 1e-6f) {
							sum = Plus(sum, radiale);
						}
					}
					if (Norme(sum) > 1e-6f) {
						n = Unitaire(sum);
					}
				}
				// (lot 13) le levier NK_G3_DIRECTION_PEAU : la normale de la peau de base pour les
				// sommets marques (voir DirectionPeau) ; le repli reste la radiale si elle est nulle.
				if (modeDirection != 0u && directionMark[v] && Norme(normales[v]) > 1e-12f) {
					n = Unitaire(normales[v]);
				}
				if (mute == 2u) {
					// Contre-epreuve 2 : au point le plus proche de l'ellipsoide, sans union lisse.
					for (uint32 i = 0u; i < (uint32)es.Size(); ++i) {
						const float32 g = Distance(es[i], targets[v]);
						if (g >= 0.f) {
							continue;
						}
						const float32 h = 1e-4f * es[i].a1;
						const NkVec3f q = targets[v];
						const NkVec3f grad = Unitaire(
							V3(Distance(es[i], Plus(q, V3(h, 0.f, 0.f))) - Distance(es[i], Moins(q, V3(h, 0.f, 0.f))),
							   Distance(es[i], Plus(q, V3(0.f, h, 0.f))) - Distance(es[i], Moins(q, V3(0.f, h, 0.f))),
							   Distance(es[i], Plus(q, V3(0.f, 0.f, h))) - Distance(es[i], Moins(q, V3(0.f, 0.f, h)))));
						targets[v] = Moins(q, Times(grad, g));
					}
					continue;
				}
				if (Field(es, p, n, 0.f) >= 0.f) {
					continue; // hors de portee de tout volume : le sommet ne bouge pas
				}
				// Le champ est <= 0 en t = 0 ; on cherche une borne ou il est > 0, puis on
				// coupe en deux (40 pas, deterministe, sans derivee).
				float32 top = 0.f;
				// L'ancienne borne de depart (inutile depuis la marche, voir ci-dessous) :
				//   haut = max sur les volumes de (2 x plus grand demi-axe + k).
				// (lot 2) LA PREMIERE sortie, pas une sortie : la dichotomie entre 0 et une
				// borne lointaine trouvait la DERNIERE racine quand le rayon traversait
				// plusieurs volumes (un sommet de la hanche est parti de 1,3 vers le cou).
				// On avance par petits pas (le quart du plus petit rayon de fusion ou
				// demi-axe) jusqu'au premier champ positif, puis on coupe en deux.
				// Gardee en commentaire, l'ancienne borne : doubler `haut` tant que le champ
				// y est <= 0 (8 fois au plus), puis couper [0, haut] en deux.
				float32 pasMarche = 1e30f;
				for (uint32 i = 0u; i < (uint32)es.Size(); ++i) {
					pasMarche = Min(pasMarche, Min(es[i].k, Min(es[i].a0, Min(es[i].a1, es[i].a2))));
				}
				pasMarche *= 0.25f;
				float32 bas = 0.f;
				uint32 pas = 0u;
				while (Field(es, p, n, bas + pasMarche) <= 0.f && pas < 4096u) {
					bas += pasMarche;
					++pas;
				}
				top = bas + pasMarche;
				for (uint32 it = 0u; it < 40u; ++it) {
					const float32 mil = 0.5f * (bas + top);
					if (Field(es, p, n, mil) <= 0.f) {
						bas = mil;
					} else {
						top = mil;
					}
				}
				targets[v] = Plus(p, Times(n, top));
			}
			// (lot 9) LES MUSCLES SUR LE CUBE. Mesure : le muscle du ventre (colonne.1, s
			// 0,6) finit dans le cube du garrot ; les sommets du cube, gros quads, suivent
			// le bout de l'ellipsoide et la peau plie a 68,8 deg (52,1 sans muscle, 77,4 avec
			// tous). Le deplacement des sommets de JONCTION (bout d'un os porteur de deux
			// enfants ou plus : le cube et le milieu des ponts) devient HARMONIQUE : la
			// moyenne de ses voisins, les autres sommets (tubes, anneaux) gardent le leur.
			// Levier de mesure NK_G3_JONCTION_HARMONIQUE=1 ; contre-epreuve NK_G3_MUTE=8.
			// MESURE (lot 9) : garrot muscle 77,4 -> 58,1 (cible 52,6 non tenue) et 9 rouges
			// neufs (fidelite aux volumes : residu 0,10 / 0,20 / 0,33 r, cible 0,02 ; rien
			// hors de la zone ; survie R32) : la fidelite veut les sommets du cube SUR le
			// muscle, et c'est la que la peau plie. Le levier reste ETEINT.
			if (mute != 8u && JonctionHarmonique()) {
				LisserDeplacementsJonction(doc, peau, targets);
			}
			for (uint32 v = 0u; v < nv; ++v) {
				const float32 d = Norme(Moins(targets[v], m.verts[v].pos));
				if (d > 0.f) {
					++rapport.sommetsDeplaces;
					rapport.maxDisplacement = d > rapport.maxDisplacement ? d : rapport.maxDisplacement;
				}
				m.verts[v].pos = targets[v];
			}
			return true;
		}

	} // namespace renderer
} // namespace nkentseu
