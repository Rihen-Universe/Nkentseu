// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsNattes.cpp
 * @brief Les nattes (lot 3 du createur, 25/12/2026) : la methode est decrite dans NkCsNattes.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsNattes.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr float32 kPiN = 3.14159265358979f;
			constexpr float32 LINE_STEP = 0.002f;	   ///< pas d'echantillonnage de la ligne d'une natte (metres)
			constexpr float32 STRAND_MARGIN = 0.0008f; ///< distance a la peau d'un point de meche repousse
			/// (25/12, banc_nattes1) le jeu entre la ligne d'une natte et la peau, en plus de sa demi-epaisseur. Avec
			/// 1,5 mm (pendantes) et 0 (collees), les brins du cote de la peau la touchaient la ou la natte s'y pose
			/// (le crane au depart, l'epaule a la pointe) : repousses un a un, ils perdaient leur tresse et des
			/// croisements manquaient (diag_tip : natte 5 a 7,5 mm de la peau de 200 a 300 mm, un croisement sur deux
			/// perdu). Valeurs d'avant : demi + 0,0015 (pendantes) ; demi (collees).
			constexpr float32 CLEARANCE = 0.003f;
			constexpr float32 GLUED_CLEARANCE = 0.002f;

			bool EqualsN(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Les contre-epreuves de criteres_nattes.json (meme variable que celles du lot 1).
			bool MutationN(const char *name) {
				return EqualsN(env::GetEnvVar("NK_CS_MECHES_MUTATION"), name);
			}

			/// Un tirage pseudo-aleatoire a graine (splitmix64) : meme graine, meme suite au bit.
			struct Tirage {
					uint64 s;

					explicit Tirage(uint64 g) : s(g * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {
					}

					uint64 Next() {
						uint64 z = (s += 0x9E3779B97F4A7C15ull);
						z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
						z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
						return z ^ (z >> 31);
					}

					float32 Unif() {
						return (float32)((float64)(Next() >> 40) * (1.0 / 16777216.0));
					}
			};

			/// Sort `q` du corps a `marge` de la peau (s'il est dedans ou plus pres). Vrai si deplace.
			bool PushOut(const NkCsMaillage &m, NkCsV3 &q, float32 margin, float32 radius) {
				const NkCsProche pr = m.PlusProche(q, radius);
				if (!pr.trouve)
					return false;
				if (pr.signe < 0.f || pr.distance < margin) {
					q = pr.point + pr.normale * margin;
					return true;
				}
				return false;
			}

			/// La ligne d'une natte, echantillonnee a LINE_STEP, avec son repere transporte parallelement.
			struct Line {
					NkVector<NkCsV3> G, T, D, W;
					float32 L = 0.f;

					/// Echantillonne la polyligne `p` (n points) ; `d0` donne la direction D au depart (l'exterieur).
					void Build(const NkCsV3 *p, uint32 n, const NkCsV3 &d0) {
						G.Clear();
						T.Clear();
						D.Clear();
						W.Clear();
						float32 total = 0.f;
						for (uint32 i = 1u; i < n; ++i)
							total += NkCsLong(p[i] - p[i - 1u]);
						L = total;
						const uint32 M = (uint32)(total / LINE_STEP) + 2u;
						uint32 k = 1u;
						float32 s0 = 0.f, seg = n > 1u ? NkCsLong(p[1] - p[0]) : 0.f;
						for (uint32 j = 0u; j < M; ++j) {
							const float32 s = total * (float32)j / (float32)(M - 1u);
							while (k < n - 1u && s0 + seg < s) {
								s0 += seg;
								++k;
								seg = NkCsLong(p[k] - p[k - 1u]);
							}
							const float32 a = seg > 0.f ? (s - s0) / seg : 0.f;
							const float32 b = a < 0.f ? 0.f : (a > 1.f ? 1.f : a);
							G.PushBack(n > 1u ? p[k - 1u] + (p[k] - p[k - 1u]) * b : p[0]);
						}
						for (uint32 j = 0u; j < M; ++j) {
							const uint32 ja = j > 0u ? j - 1u : 0u, jb = j + 1u < M ? j + 1u : M - 1u;
							T.PushBack(NkCsNorme(G[jb] - G[ja], NkCsV3(0.f, -1.f, 0.f)));
						}
						NkCsV3 d = d0;
						for (uint32 j = 0u; j < M; ++j) {
							const NkCsV3 dd = d - T[j] * NkCsDot(d, T[j]);
							d = NkCsNorme(dd, NkCsNorme(NkCsCross(T[j], NkCsV3(1.f, 0.f, 0.f)), NkCsV3(0.f, 0.f, 1.f)));
							D.PushBack(d);
							W.PushBack(NkCsCross(T[j], d));
						}
					}

					/// Le point et le repere a l'abscisse s (bornee a la ligne).
					void En(float32 s, NkCsV3 &g, NkCsV3 &d, NkCsV3 &w) const {
						const uint32 M = (uint32)G.Size();
						float32 f = L > 0.f ? s / L * (float32)(M - 1u) : 0.f;
						f = f < 0.f ? 0.f : (f > (float32)(M - 1u) ? (float32)(M - 1u) : f);
						uint32 j = (uint32)f;
						j = j + 1u < M ? j : (M > 1u ? M - 2u : 0u);
						const float32 a = M > 1u ? f - (float32)j : 0.f;
						const uint32 j1 = M > 1u ? j + 1u : j;
						g = G[j] + (G[j1] - G[j]) * a;
						d = NkCsNorme(D[j] + (D[j1] - D[j]) * a, D[j]);
						w = NkCsNorme(W[j] + (W[j1] - W[j]) * a, W[j]);
					}
			};

			/// Les parametres d'une natte et de ses brins.
			struct Tresse {
					Line line;
					float32 width = 0.012f, step = 0.012f, affinement = 0.4f;
					float32 taperStart = 0.f; ///< abscisse ou la largeur commence a decroitre
					bool samePhase = false, serre = false, constante = false;

					float32 Radius(float32 s) const {
						float32 tau = 1.f;
						if (!constante && s > taperStart && line.L > taperStart)
							tau = 1.f - (1.f - affinement) * (s - taperStart) / (line.L - taperStart);
						return width * tau / 5.6f; // 2 a + 2 r = 5,6 r (avant : 5,2 r avec a = 1,6 r)
					}

					/// Le centre du brin b a l'abscisse s, et le repere en travers (d, w).
					NkCsV3 Brin(uint32 b, float32 s, NkCsV3 &d, NkCsV3 &w) const {
						NkCsV3 g;
						line.En(s, g, d, w);
						const float32 r = Radius(s);
						// (25/12, banc_nattes2) une natte plus plate (a = 1,8 r, p = 1,15 r ; avant 1,6 r et 1,3 r) :
						// comme une vraie tresse, plus large que profonde ; les brins s'ecartent toujours d'au moins
						// 1,84 r (1,76 r avant) et l'axe de la largeur se lit sans ambiguite (rapport des variances
						// 2,45 au lieu de 1,5 : avec 1,5, l'axe mesure tournait et des croisements se perdaient, natte
						// 20 de banc_nattes2)
						const float32 a = (serre ? 0.25f : 1.f) * 1.8f * r, p = (serre ? 0.25f : 1.f) * 1.15f * r;
						const float32 phi = samePhase ? 0.f : 2.f * kPiN * (float32)b / 3.f;
						const float32 t = kPiN * s / (3.f * step) + phi;
						return g + w * (a * math::NkSin(t)) + d * (p * math::NkSin(2.f * t));
					}
			};

			/// Une meche : sa racine, puis la natte de `sInput` a `sFin` dans son brin, a sa place dans le disque du
			/// brin.
			void Meche(const NkCsMaillage &m, const Tresse &tr, uint32 brin, const NkCsV3 &root, float32 sInput,
					   float32 sEnd, float32 rho, float32 theta, bool collision, NkVector<float32> &pts,
					   uint32 &count) {
				const float32 h = tr.step / 4.f < 0.003f ? tr.step / 4.f : 0.003f;
				const float32 cr = math::NkCos(theta), sr = math::NkSin(theta);
				NkCsV3 d, w;
				NkCsV3 q0 = tr.Brin(brin, sInput, d, w);
				q0 += (w * cr + d * sr) * (rho * tr.Radius(sInput));
				// de la racine a l'entree dans la natte : sur la peau, repoussee
				const float32 gap = NkCsLong(q0 - root);
				uint32 n = (uint32)(gap / 0.003f);
				n = n < 2u ? 2u : n;
				count = 0u;
				for (uint32 j = 0u; j < n; ++j) {
					NkCsV3 P = root + (q0 - root) * ((float32)j / (float32)n);
					if (j > 0u && collision)
						PushOut(m, P, STRAND_MARGIN, 0.012f);
					pts.PushBack(P.x);
					pts.PushBack(P.y);
					pts.PushBack(P.z);
					++count;
				}
				// dans la natte
				for (float32 s = sInput; s <= sEnd + 1e-6f; s += h) {
					NkCsV3 P = tr.Brin(brin, s, d, w);
					P += (w * cr + d * sr) * (rho * tr.Radius(s));
					if (collision)
						PushOut(m, P, STRAND_MARGIN, 0.006f);
					pts.PushBack(P.x);
					pts.PushBack(P.y);
					pts.PushBack(P.z);
					++count;
				}
			}

			void Material(const NkCsCoiffure &k, Tirage &A, NkVector<float32> &attr) {
				float32 eu = k.eumelanine * (1.f + k.variationCouleur * (2.f * A.Unif() - 1.f));
				float32 ph = k.pheomelanine * (1.f + k.variationCouleur * (2.f * A.Unif() - 1.f));
				if (A.Unif() < k.gris)
					eu = ph = 0.f;
				float32 rgb[3] = {};
				NkCsCouleurCheveux(eu, ph, rgb);
				attr.PushBack(k.epaisseur);
				attr.PushBack(rgb[0]);
				attr.PushBack(rgb[1]);
				attr.PushBack(rgb[2]);
			}

			void AddLine(NkCsNattesInfo &info, const NkVector<NkCsV3> &p, uint32 collee, float32 width, float32 step) {
				info.startLine.PushBack((uint32)(info.lines.Size() / 3u));
				info.lineCount.PushBack((uint32)p.Size());
				info.gluedCount.PushBack(collee);
				info.width.PushBack(width);
				info.step.PushBack(step);
				for (usize i = 0u; i < p.Size(); ++i) {
					info.lines.PushBack(p[i].x);
					info.lines.PushBack(p[i].y);
					info.lines.PushBack(p[i].z);
				}
			}

		} // namespace

		bool NkCsTresser(const NkCsMaillage &m, const NkCsCoiffure &k, const NkCsBraidSettings &r,
						 const NkCsSkullFrame &c, const NkVector<NkCsV3> &rac, const NkVector<NkCsV3> &nrm, uint64 seed,
						 NkCsMechesCalculees &out, NkCsNattesInfo &info, char *pq, uint32 cap) {
			const uint32 N = (uint32)rac.Size();
			if (N == 0u || r.count == 0u || r.count > N || r.width <= 0.f || r.step <= 0.f) {
				NkSnprintf(pq, cap, "nattes : aucune racine, ou nombre, largeur, pas invalides");
				return false;
			}
			const bool collision = !MutationN("natte_crane");
			Tirage A(seed);
			info = NkCsNattesInfo();
			info.type = r.type;
			NkVector<uint32> nbpOut;
			NkVector<float32> attr, pts;
			pts.Reserve((usize)N * 120u * 3u);
			const NkCsV3 bottom(0.f, -1.f, 0.f);

			// ---- les sections : un groupe de racines par natte ----------------------------------------------------
			NkVector<uint32> natte;
			natte.Resize(N, 0u);
			uint32 count = 0u;
			if (r.type == 0u) {
				// pendantes : le point le plus eloigne (depart : la racine la plus haute), puis la section la plus
				// proche
				NkVector<NkCsV3> ancre;
				NkVector<float32> dmin;
				dmin.Resize(N, 3.4e38f);
				uint32 chosen = 0u;
				for (uint32 i = 1u; i < N; ++i)
					chosen = rac[i].y > rac[chosen].y ? i : chosen;
				for (uint32 g = 0u; g < r.count; ++g) {
					// (25/12, planche nattes1) l'ancre est fixee AVANT la boucle : `choisi` change dans la boucle (le
					// point le plus eloigne), et la distance se prenait a un point qui bougeait ; une seule natte
					// prenait presque toutes les meches. Ligne d'avant : const NkCsV3 e = rac[i] - rac[choisi];
					const NkCsV3 a = rac[chosen];
					ancre.PushBack(a);
					float32 farthest = -1.f;
					for (uint32 i = 0u; i < N; ++i) {
						const NkCsV3 e = rac[i] - a;
						const float32 d2 = NkCsDot(e, e);
						if (d2 < dmin[i]) {
							dmin[i] = d2;
							natte[i] = g;
						}
						if (dmin[i] > farthest) {
							farthest = dmin[i];
							chosen = i;
						}
					}
				}
				count = r.count;
			} else {
				// collees : des quartiers de meme angle autour de l'axe avant-arriere de la tete (comme les cotes d'un
				// melon), de l'avant vers l'arriere. (25/12, planche nattes1) Des bandes de meme largeur en x mettaient
				// tout le cote de la tete (presque vertical) dans une seule bande : sa raie faisait le tour de
				// l'oreille. Lignes d'avant : u = (x - cx) / ax ; bande = (u - umin) / ((umax - umin) / nombre).
				float32 pmin = 3.4e38f, pmax = -3.4e38f;
				NkVector<float32> psi;
				psi.Resize(N, 0.f);
				for (uint32 i = 0u; i < N; ++i) {
					// l'angle autour de l'axe avant-arriere, compte depuis le sommet, sur le crane rendu rond
					psi[i] = math::NkAtan2((rac[i].x - c.cx) / c.ax, (rac[i].y - (c.ys - 0.03f)) / c.ax);
					pmin = psi[i] < pmin ? psi[i] : pmin;
					pmax = psi[i] > pmax ? psi[i] : pmax;
				}
				const float32 dp = (pmax - pmin) / (float32)r.count;
				for (uint32 i = 0u; i < N; ++i) {
					uint32 g = dp > 0.f ? (uint32)((psi[i] - pmin) / dp) : 0u;
					natte[i] = g < r.count ? g : r.count - 1u;
				}
				count = r.count;
			}
			NkVector<uint32> counts;
			counts.Resize(count, 0u);
			for (uint32 i = 0u; i < N; ++i)
				counts[natte[i]]++;

			// ---- chaque natte : sa ligne, puis ses meches ---------------------------------------------------------
			uint32 faites = 0u;
			NkVector<uint32> members;
			for (uint32 g = 0u; g < count; ++g) {
				if (counts[g] < 6u)
					continue; // trop peu de meches pour trois brins : elles restent sans natte (voir plus bas)
				members.Clear();
				for (uint32 i = 0u; i < N; ++i)
					if (natte[i] == g)
						members.PushBack(i);
				const uint32 nm = (uint32)members.Size();
				NkCsV3 center, normal;
				for (uint32 a = 0u; a < nm; ++a) {
					center += rac[members[a]];
					normal += nrm[members[a]];
				}
				center = center * (1.f / (float32)nm);
				normal = NkCsNorme(normal, NkCsV3(0.f, 1.f, 0.f));
				const float32 half = 0.5f * r.width; // demi-epaisseur de la natte (sa largeur sur deux)
				Tresse tr;
				tr.width = r.width;
				tr.step = r.step;
				tr.affinement = r.affinement;
				tr.samePhase = MutationN("natte_phase");
				tr.serre = MutationN("natte_serre");
				tr.constante = MutationN("natte_epaisseur");
				NkVector<NkCsV3> declared, followed; // la ligne ecrite dans _nattes.txt, et celle que la natte suit
				uint32 collee = 0u;
				NkVector<float32> sInput;
				sInput.Resize(nm, 0.f);
				if (r.type == 0u) {
					// ---- pendante : la ligne guide part du centre de la section, tombe et sort du corps
					NkCsV3 pos = center;
					PushOut(m, pos, half + CLEARANCE, 0.03f);
					pos += normal * 0.0005f;
					// (25/12) OPTION « nattes_avant derriere » : une section de la moitie avant du crane part vers
					// l'arriere et vers son cote (le visage regarde +z), les autres vers le bas. Par defaut (« devant
					// »), toutes partent vers le bas, comme la planche nattes2 que Rodolf a aimee.
					const bool before = r.frontBack && center.z > c.cz; // option « nattes_avant derriere »
					const NkCsV3 voulu = before ? NkCsV3((center.x >= c.cx ? 1.f : -1.f) * 0.7f, -0.6f, -1.f) : bottom;
					NkCsV3 tan = voulu - normal * NkCsDot(voulu, normal);
					tan = NkCsNorme(tan, NkCsNorme(NkCsCross(normal, NkCsV3(1.f, 0.f, 0.f)), NkCsV3(0.f, 0.f, -1.f)));
					NkCsV3 d = NkCsNorme(normal * k.soulevement + tan * (1.f - k.soulevement), normal);
					const uint32 ns = 48u;
					const float32 ell = k.longueur / (float32)ns;
					declared.PushBack(pos);
					for (uint32 s = 1u; s <= ns; ++s) {
						const float32 u = (float32)(s - 1u) / (float32)ns;
						const float32 kap = k.gravite * 5.f * (1.f / (float32)ns) * (1.1f - u) * 2.f;
						d = NkCsNorme(d + (bottom - d * NkCsDot(bottom, d)) * kap, d);
						NkCsV3 q = pos + d * ell;
						if (collision && PushOut(m, q, half + CLEARANCE, ell + half + 0.01f)) {
							d = NkCsNorme(q - pos, d);
							q = pos + d * ell;
							PushOut(m, q, half + CLEARANCE, ell + half + 0.01f);
						}
						pos = q;
						declared.PushBack(pos);
					}
					followed = declared;
					tr.taperStart = 0.f;
				} else {
					// ---- collee : la raie suit le milieu de la bande sur la peau, de l'avant vers l'arriere, relevee
					// de la demi-epaisseur ; puis la natte pend derriere la nuque
					const uint32 nbin = 60u;
					NkVector<NkCsV3> sum, sumN;
					NkVector<uint32> binCount;
					sum.Resize(nbin);
					sumN.Resize(nbin);
					binCount.Resize(nbin, 0u);
					NkVector<uint32> binDe;
					binDe.Resize(nm, 0u);
					for (uint32 a = 0u; a < nm; ++a) {
						const NkCsV3 &p = rac[members[a]];
						float32 beta = math::NkAtan2(p.y - c.ys, p.z - c.cz) * (180.f / kPiN);
						beta = beta < -45.f ? beta + 360.f
											: beta; // l'avant vers 0, le sommet vers 90, la nuque au-dela de 180
						int32 bi = (int32)((beta + 45.f) / (360.f / (float32)nbin));
						bi = bi < 0 ? 0 : (bi >= (int32)nbin ? (int32)nbin - 1 : bi);
						binDe[a] = (uint32)bi;
						sum[(uint32)bi] += p;
						sumN[(uint32)bi] += nrm[members[a]];
						binCount[(uint32)bi]++;
					}
					NkVector<uint32> binIndex;
					binIndex.Resize(nbin, 0xFFFFFFFFu);
					NkVector<NkCsV3> nrmRaie;
					for (uint32 b = 0u; b < nbin; ++b) {
						if (binCount[b] < 3u)
							continue;
						NkCsV3 p = sum[b] * (1.f / (float32)binCount[b]);
						const NkCsV3 n = NkCsNorme(sumN[b], NkCsV3(0.f, 1.f, 0.f));
						PushOut(m, p, half + GLUED_CLEARANCE, 0.03f);
						binIndex[b] = (uint32)declared.Size();
						declared.PushBack(p);
						nrmRaie.PushBack(n);
					}
					if (declared.Size() < 3u)
						continue;
					// un lissage d'un point de part et d'autre (la moyenne d'une tranche est bruitee)
					NkVector<NkCsV3> smoothed = declared;
					for (usize i = 1u; i + 1u < declared.Size(); ++i) {
						smoothed[i] = (declared[i - 1u] + declared[i] + declared[i + 1u]) * (1.f / 3.f);
						PushOut(m, smoothed[i], half + GLUED_CLEARANCE, 0.03f);
					}
					declared = smoothed;
					collee = (uint32)declared.Size();
					// la contre-epreuve « natte_raie » : la natte suit sa raie decalee de 2 cm en travers
					followed = declared;
					if (MutationN("natte_raie"))
						for (usize i = 0u; i < followed.Size(); ++i) {
							followed[i] += NkCsV3(0.02f, 0.f, 0.f);
							PushOut(m, followed[i], half + GLUED_CLEARANCE, 0.05f);
						}
					// la partie pendante
					const NkCsV3 dern = followed[followed.Size() - 1u], before = followed[followed.Size() - 2u];
					NkCsV3 d = NkCsNorme(dern - before, bottom);
					const uint32 nq = 16u;
					const float32 ell = r.queue / (float32)nq;
					NkCsV3 pos = dern;
					for (uint32 s = 1u; s <= nq; ++s) {
						d = NkCsNorme(d + (bottom - d * NkCsDot(bottom, d)) * 0.25f, d);
						NkCsV3 q = pos + d * ell;
						if (collision)
							PushOut(m, q, half + CLEARANCE, ell + half + 0.01f);
						pos = q;
						followed.PushBack(pos);
						declared.PushBack(pos);
					}
					// l'abscisse d'entree de chaque meche : celle du point de la raie de sa tranche
					NkVector<float32> sPoint;
					sPoint.Resize(followed.Size(), 0.f);
					for (usize i = 1u; i < followed.Size(); ++i)
						sPoint[i] = sPoint[i - 1u] + NkCsLong(followed[i] - followed[i - 1u]);
					// l'entree de chaque meche. Par defaut (« entree_meches commun », la planche nattes2 que Rodolf a
					// aimee) : au point de la tranche de sa racine, ou au debut de la natte si sa tranche n'a pas de
					// point (l'eventail de meches sur le cote). OPTION « proche » : au point de la raie le plus proche.
					for (uint32 a = 0u; a < nm && !r.nearestEntry; ++a) {
						const uint32 ix = binIndex[binDe[a]];
						sInput[a] = ix != 0xFFFFFFFFu ? sPoint[ix] : 0.f;
					}
					for (uint32 a = 0u; a < nm && r.nearestEntry; ++a) {
						float32 best = 3.4e38f;
						uint32 ix = 0u;
						for (uint32 q = 0u; q < collee; ++q) {
							const NkCsV3 e = followed[q] - rac[members[a]];
							const float32 d2 = NkCsDot(e, e);
							if (d2 < best) {
								best = d2;
								ix = q;
							}
						}
						sInput[a] = sPoint[ix];
					}
					tr.taperStart = sPoint[collee - 1u];
				}
				tr.line.Build(followed.Data(), (uint32)followed.Size(), normal);
				AddLine(info, declared, collee, r.width, r.step);
				// ---- les meches : leur brin, leur place dans le brin, leur longueur
				NkCsV3 g0, d0, w0;
				tr.line.En(0.f, g0, d0, w0);
				const NkCsV3 t0 = NkCsNorme(NkCsCross(d0, w0), bottom);
				for (uint32 a = 0u; a < nm; ++a) {
					const uint32 i = members[a];
					uint32 brin = a % 3u;
					if (r.type == 0u) {
						// pendante : le tiers de la section ou est la racine, autour du centre
						const NkCsV3 v = rac[i] - center;
						const float32 x = NkCsDot(v, w0), y = NkCsDot(v, t0);
						if (x * x + y * y > 1e-12f) {
							float32 ang = math::NkAtan2(y, x);
							ang = ang < 0.f ? ang + 2.f * kPiN : ang;
							brin = (uint32)(ang / (2.f * kPiN / 3.f));
							brin = brin > 2u ? 2u : brin;
						}
					} else {
						// collee : une meche sur trois au milieu (brin 1), les autres au brin de leur cote (0 ou 2).
						// (25/12, essai du banc sur nattes1) le brin du milieu restait vide : une meche sur trois
						// gardait `a % 3` = 0, le brin 0. Ligne d'avant : } else if (a % 3u != 0u) { brin = cote ; }
						brin = a % 3u == 0u
								   ? 1u
								   : ((rac[i].x - center.x) * NkCsDot(w0, NkCsV3(1.f, 0.f, 0.f)) < 0.f ? 0u : 2u);
					}
					const float32 rho = 0.9f * math::NkSqrt(A.Unif());
					const float32 theta = 2.f * kPiN * A.Unif();
					const float32 end = tr.line.L * (1.f - 0.12f * A.Unif());
					const float32 start = sInput[a] < end ? sInput[a] : end;
					uint32 n = 0u;
					Meche(m, tr, brin, rac[i], start, end, rho, theta, collision, pts, n);
					// les meches sont ecrites natte par natte : leur numero dans le fichier est leur ordre d'ecriture
					nbpOut.PushBack(n);
					info.brinDeMeche.PushBack(faites * 3u + brin);
					Material(k, A, attr);
				}
				++faites;
			}
			if (faites == 0u) {
				NkSnprintf(pq, cap, "nattes : aucune natte de six meches au moins");
				return false;
			}
			// les racines d'une section de moins de six meches restent sans meche (aucune natte ne les prend)
			info.count = faites;
			out.nbPoints = nbpOut;
			out.attributs = attr;
			out.points = pts;
			out.guides = faites;
			return true;
		}

		bool NkCsWriteBraids(const char *path, const NkCsNattesInfo &info) {
			NkVector<char> o;
			char l[160];
			auto text = [&o](const char *s) {
				while (*s)
					o.PushBack(*s++);
			};
			NkSnprintf(l, sizeof(l), "NKNATTES 1\nnattes %u type %s\n", info.count,
					   info.type == 0u ? "pendantes" : "collees");
			text(l);
			for (uint32 g = 0u; g < info.count; ++g) {
				NkSnprintf(l, sizeof(l), "natte %u largeur %.6f pas %.6f ligne %u collee %u\n", g,
						   (float64)info.width[g], (float64)info.step[g], info.lineCount[g], info.gluedCount[g]);
				text(l);
				for (uint32 j = 0u; j < info.lineCount[g]; ++j) {
					const usize b = 3u * ((usize)info.startLine[g] + j);
					NkSnprintf(l, sizeof(l), "%.6f %.6f %.6f\n", (float64)info.lines[b], (float64)info.lines[b + 1u],
							   (float64)info.lines[b + 2u]);
					text(l);
				}
				for (uint32 b = 0u; b < 3u; ++b) {
					NkSnprintf(l, sizeof(l), "brin %u", b);
					text(l);
					for (usize i = 0u; i < info.brinDeMeche.Size(); ++i)
						if (info.brinDeMeche[i] == g * 3u + b) {
							NkSnprintf(l, sizeof(l), " %u", (uint32)i);
							text(l);
						}
					text("\n");
				}
			}
			NkFile f(path, NkFileMode::NK_FileMode_Write_Binary);
			if (!f.IsOpen())
				return false;
			const bool ok = f.Write(o.Data(), o.Size()) == o.Size();
			f.Close();
			return ok;
		}

	} // namespace studio
} // namespace nkentseu
