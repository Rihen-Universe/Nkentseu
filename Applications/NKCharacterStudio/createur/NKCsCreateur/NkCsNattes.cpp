// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/createur/NKCsCreateur/NkCsNattes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//  Les nattes (lot 3 du createur, 25/12/2026) : la methode est decrite dans NkCsNattes.h.
// -----------------------------------------------------------------------------
#include "NKCsCreateur/NkCsNattes.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr float32 kPiN = 3.14159265358979f;
			constexpr float32 PAS_LIGNE = 0.002f;  ///< pas d'echantillonnage de la ligne d'une natte (metres)
			constexpr float32 MARGE_MECHE = 0.0008f; ///< distance a la peau d'un point de meche repousse
			/// (25/12, banc_nattes1) le jeu entre la ligne d'une natte et la peau, en plus de sa demi-epaisseur. Avec
			/// 1,5 mm (pendantes) et 0 (collees), les brins du cote de la peau la touchaient la ou la natte s'y pose
			/// (le crane au depart, l'epaule a la pointe) : repousses un a un, ils perdaient leur tresse et des
			/// croisements manquaient (diag_tip : natte 5 a 7,5 mm de la peau de 200 a 300 mm, un croisement sur deux
			/// perdu). Valeurs d'avant : demi + 0,0015 (pendantes) ; demi (collees).
			constexpr float32 JEU = 0.003f;
			constexpr float32 JEU_COLLEE = 0.002f;

			bool EgalN(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// Les contre-epreuves de criteres_nattes.json (meme variable que celles du lot 1).
			bool MutationN(const char *nom) { return EgalN(env::GetEnvVar("NK_CS_MECHES_MUTATION"), nom); }

			/// Un tirage pseudo-aleatoire a graine (splitmix64) : meme graine, meme suite au bit.
			struct Tirage {
				uint64 s;
				explicit Tirage(uint64 g) : s(g * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
				uint64 Suivant() {
					uint64 z = (s += 0x9E3779B97F4A7C15ull);
					z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
					z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
					return z ^ (z >> 31);
				}
				float32 Unif() { return (float32)((float64)(Suivant() >> 40) * (1.0 / 16777216.0)); }
			};

			/// Sort `q` du corps a `marge` de la peau (s'il est dedans ou plus pres). Vrai si deplace.
			bool Sortir(const NkCsMaillage &m, NkCsV3 &q, float32 marge, float32 rayon) {
				const NkCsProche pr = m.PlusProche(q, rayon);
				if (!pr.trouve)
					return false;
				if (pr.signe < 0.f || pr.distance < marge) {
					q = pr.point + pr.normale * marge;
					return true;
				}
				return false;
			}

			/// La ligne d'une natte, echantillonnee a PAS_LIGNE, avec son repere transporte parallelement.
			struct Ligne {
				NkVector<NkCsV3> G, T, D, W;
				float32 L = 0.f;

				/// Echantillonne la polyligne `p` (n points) ; `d0` donne la direction D au depart (l'exterieur).
				void Construire(const NkCsV3 *p, uint32 n, const NkCsV3 &d0) {
					G.Clear();
					T.Clear();
					D.Clear();
					W.Clear();
					float32 total = 0.f;
					for (uint32 i = 1u; i < n; ++i)
						total += NkCsLong(p[i] - p[i - 1u]);
					L = total;
					const uint32 M = (uint32)(total / PAS_LIGNE) + 2u;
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
				Ligne ligne;
				float32 largeur = 0.012f, pas = 0.012f, affinement = 0.4f;
				float32 debutAffine = 0.f; ///< abscisse ou la largeur commence a decroitre
				bool memePhase = false, serre = false, constante = false;

				float32 Rayon(float32 s) const {
					float32 tau = 1.f;
					if (!constante && s > debutAffine && ligne.L > debutAffine)
						tau = 1.f - (1.f - affinement) * (s - debutAffine) / (ligne.L - debutAffine);
					return largeur * tau / 5.6f; // 2 a + 2 r = 5,6 r (avant : 5,2 r avec a = 1,6 r)
				}

				/// Le centre du brin b a l'abscisse s, et le repere en travers (d, w).
				NkCsV3 Brin(uint32 b, float32 s, NkCsV3 &d, NkCsV3 &w) const {
					NkCsV3 g;
					ligne.En(s, g, d, w);
					const float32 r = Rayon(s);
					// (25/12, banc_nattes2) une natte plus plate (a = 1,8 r, p = 1,15 r ; avant 1,6 r et 1,3 r) : comme une
					// vraie tresse, plus large que profonde ; les brins s'ecartent toujours d'au moins 1,84 r (1,76 r avant)
					// et l'axe de la largeur se lit sans ambiguite (rapport des variances 2,45 au lieu de 1,5 : avec 1,5,
					// l'axe mesure tournait et des croisements se perdaient, natte 20 de banc_nattes2)
					const float32 a = (serre ? 0.25f : 1.f) * 1.8f * r, p = (serre ? 0.25f : 1.f) * 1.15f * r;
					const float32 phi = memePhase ? 0.f : 2.f * kPiN * (float32)b / 3.f;
					const float32 t = kPiN * s / (3.f * pas) + phi;
					return g + w * (a * math::NkSin(t)) + d * (p * math::NkSin(2.f * t));
				}
			};

			/// Une meche : sa racine, puis la natte de `sEntree` a `sFin` dans son brin, a sa place dans le disque du brin.
			void Meche(const NkCsMaillage &m, const Tresse &tr, uint32 brin, const NkCsV3 &racine, float32 sEntree,
					   float32 sFin, float32 rho, float32 theta, bool collision, NkVector<float32> &pts, uint32 &nb) {
				const float32 h = tr.pas / 4.f < 0.003f ? tr.pas / 4.f : 0.003f;
				const float32 cr = math::NkCos(theta), sr = math::NkSin(theta);
				NkCsV3 d, w;
				NkCsV3 q0 = tr.Brin(brin, sEntree, d, w);
				q0 += (w * cr + d * sr) * (rho * tr.Rayon(sEntree));
				// de la racine a l'entree dans la natte : sur la peau, repoussee
				const float32 ecart = NkCsLong(q0 - racine);
				uint32 n = (uint32)(ecart / 0.003f);
				n = n < 2u ? 2u : n;
				nb = 0u;
				for (uint32 j = 0u; j < n; ++j) {
					NkCsV3 P = racine + (q0 - racine) * ((float32)j / (float32)n);
					if (j > 0u && collision)
						Sortir(m, P, MARGE_MECHE, 0.012f);
					pts.PushBack(P.x);
					pts.PushBack(P.y);
					pts.PushBack(P.z);
					++nb;
				}
				// dans la natte
				for (float32 s = sEntree; s <= sFin + 1e-6f; s += h) {
					NkCsV3 P = tr.Brin(brin, s, d, w);
					P += (w * cr + d * sr) * (rho * tr.Rayon(s));
					if (collision)
						Sortir(m, P, MARGE_MECHE, 0.006f);
					pts.PushBack(P.x);
					pts.PushBack(P.y);
					pts.PushBack(P.z);
					++nb;
				}
			}

			void Matiere(const NkCsCoiffure &k, Tirage &A, NkVector<float32> &attr) {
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

			void AjouterLigne(NkCsNattesInfo &info, const NkVector<NkCsV3> &p, uint32 collee, float32 largeur,
							  float32 pas) {
				info.ligneDebut.PushBack((uint32)(info.lignes.Size() / 3u));
				info.ligneNb.PushBack((uint32)p.Size());
				info.colleeNb.PushBack(collee);
				info.largeur.PushBack(largeur);
				info.pas.PushBack(pas);
				for (usize i = 0u; i < p.Size(); ++i) {
					info.lignes.PushBack(p[i].x);
					info.lignes.PushBack(p[i].y);
					info.lignes.PushBack(p[i].z);
				}
			}

		} // namespace

		bool NkCsTresser(const NkCsMaillage &m, const NkCsCoiffure &k, const NkCsNattesReglages &r,
						 const NkCsRepereCrane &c, const NkVector<NkCsV3> &rac, const NkVector<NkCsV3> &nrm, uint64 graine,
						 NkCsMechesCalculees &out, NkCsNattesInfo &info, char *pq, uint32 cap) {
			const uint32 N = (uint32)rac.Size();
			if (N == 0u || r.nombre == 0u || r.nombre > N || r.largeur <= 0.f || r.pas <= 0.f) {
				NkSnprintf(pq, cap, "nattes : aucune racine, ou nombre, largeur, pas invalides");
				return false;
			}
			const bool collision = !MutationN("natte_crane");
			Tirage A(graine);
			info = NkCsNattesInfo();
			info.type = r.type;
			NkVector<uint32> nbpOut;
			NkVector<float32> attr, pts;
			pts.Reserve((usize)N * 120u * 3u);
			const NkCsV3 bas(0.f, -1.f, 0.f);

			// ---- les sections : un groupe de racines par natte ----------------------------------------------------
			NkVector<uint32> natte;
			natte.Resize(N, 0u);
			uint32 nb = 0u;
			if (r.type == 0u) {
				// pendantes : le point le plus eloigne (depart : la racine la plus haute), puis la section la plus proche
				NkVector<NkCsV3> ancre;
				NkVector<float32> dmin;
				dmin.Resize(N, 3.4e38f);
				uint32 choisi = 0u;
				for (uint32 i = 1u; i < N; ++i)
					choisi = rac[i].y > rac[choisi].y ? i : choisi;
				for (uint32 g = 0u; g < r.nombre; ++g) {
					// (25/12, planche nattes1) l'ancre est fixee AVANT la boucle : `choisi` change dans la boucle (le point
					// le plus eloigne), et la distance se prenait a un point qui bougeait ; une seule natte prenait presque
					// toutes les meches. Ligne d'avant : const NkCsV3 e = rac[i] - rac[choisi];
					const NkCsV3 a = rac[choisi];
					ancre.PushBack(a);
					float32 loin = -1.f;
					for (uint32 i = 0u; i < N; ++i) {
						const NkCsV3 e = rac[i] - a;
						const float32 d2 = NkCsDot(e, e);
						if (d2 < dmin[i]) {
							dmin[i] = d2;
							natte[i] = g;
						}
						if (dmin[i] > loin) {
							loin = dmin[i];
							choisi = i;
						}
					}
				}
				nb = r.nombre;
			} else {
				// collees : des quartiers de meme angle autour de l'axe avant-arriere de la tete (comme les cotes d'un
				// melon), de l'avant vers l'arriere. (25/12, planche nattes1) Des bandes de meme largeur en x mettaient
				// tout le cote de la tete (presque vertical) dans une seule bande : sa raie faisait le tour de l'oreille.
				// Lignes d'avant : u = (x - cx) / ax ; bande = (u - umin) / ((umax - umin) / nombre).
				float32 pmin = 3.4e38f, pmax = -3.4e38f;
				NkVector<float32> psi;
				psi.Resize(N, 0.f);
				for (uint32 i = 0u; i < N; ++i) {
					// l'angle autour de l'axe avant-arriere, compte depuis le sommet, sur le crane rendu rond
					psi[i] = math::NkAtan2((rac[i].x - c.cx) / c.ax, (rac[i].y - (c.ys - 0.03f)) / c.ax);
					pmin = psi[i] < pmin ? psi[i] : pmin;
					pmax = psi[i] > pmax ? psi[i] : pmax;
				}
				const float32 dp = (pmax - pmin) / (float32)r.nombre;
				for (uint32 i = 0u; i < N; ++i) {
					uint32 g = dp > 0.f ? (uint32)((psi[i] - pmin) / dp) : 0u;
					natte[i] = g < r.nombre ? g : r.nombre - 1u;
				}
				nb = r.nombre;
			}
			NkVector<uint32> compte;
			compte.Resize(nb, 0u);
			for (uint32 i = 0u; i < N; ++i)
				compte[natte[i]]++;

			// ---- chaque natte : sa ligne, puis ses meches ---------------------------------------------------------
			uint32 faites = 0u;
			NkVector<uint32> membres;
			for (uint32 g = 0u; g < nb; ++g) {
				if (compte[g] < 6u)
					continue; // trop peu de meches pour trois brins : elles restent sans natte (voir plus bas)
				membres.Clear();
				for (uint32 i = 0u; i < N; ++i)
					if (natte[i] == g)
						membres.PushBack(i);
				const uint32 nm = (uint32)membres.Size();
				NkCsV3 centre, normale;
				for (uint32 a = 0u; a < nm; ++a) {
					centre += rac[membres[a]];
					normale += nrm[membres[a]];
				}
				centre = centre * (1.f / (float32)nm);
				normale = NkCsNorme(normale, NkCsV3(0.f, 1.f, 0.f));
				const float32 demi = 0.5f * r.largeur; // demi-epaisseur de la natte (sa largeur sur deux)
				Tresse tr;
				tr.largeur = r.largeur;
				tr.pas = r.pas;
				tr.affinement = r.affinement;
				tr.memePhase = MutationN("natte_phase");
				tr.serre = MutationN("natte_serre");
				tr.constante = MutationN("natte_epaisseur");
				NkVector<NkCsV3> declaree, suivie; // la ligne ecrite dans _nattes.txt, et celle que la natte suit
				uint32 collee = 0u;
				NkVector<float32> sEntree;
				sEntree.Resize(nm, 0.f);
				if (r.type == 0u) {
					// ---- pendante : la ligne guide part du centre de la section, tombe et sort du corps
					NkCsV3 pos = centre;
					Sortir(m, pos, demi + JEU, 0.03f);
					pos += normale * 0.0005f;
					// (25/12) OPTION « nattes_avant derriere » : une section de la moitie avant du crane part vers l'arriere
					// et vers son cote (le visage regarde +z), les autres vers le bas. Par defaut (« devant »), toutes
					// partent vers le bas, comme la planche nattes2 que Rodolf a aimee.
					const bool avant = r.avantDerriere && centre.z > c.cz; // option « nattes_avant derriere »
					const NkCsV3 voulu = avant ? NkCsV3((centre.x >= c.cx ? 1.f : -1.f) * 0.7f, -0.6f, -1.f) : bas;
					NkCsV3 tan = voulu - normale * NkCsDot(voulu, normale);
					tan = NkCsNorme(tan, NkCsNorme(NkCsCross(normale, NkCsV3(1.f, 0.f, 0.f)), NkCsV3(0.f, 0.f, -1.f)));
					NkCsV3 d = NkCsNorme(normale * k.soulevement + tan * (1.f - k.soulevement), normale);
					const uint32 ns = 48u;
					const float32 ell = k.longueur / (float32)ns;
					declaree.PushBack(pos);
					for (uint32 s = 1u; s <= ns; ++s) {
						const float32 u = (float32)(s - 1u) / (float32)ns;
						const float32 kap = k.gravite * 5.f * (1.f / (float32)ns) * (1.1f - u) * 2.f;
						d = NkCsNorme(d + (bas - d * NkCsDot(bas, d)) * kap, d);
						NkCsV3 q = pos + d * ell;
						if (collision && Sortir(m, q, demi + JEU, ell + demi + 0.01f)) {
							d = NkCsNorme(q - pos, d);
							q = pos + d * ell;
							Sortir(m, q, demi + JEU, ell + demi + 0.01f);
						}
						pos = q;
						declaree.PushBack(pos);
					}
					suivie = declaree;
					tr.debutAffine = 0.f;
				} else {
					// ---- collee : la raie suit le milieu de la bande sur la peau, de l'avant vers l'arriere, relevee
					// de la demi-epaisseur ; puis la natte pend derriere la nuque
					const uint32 nbin = 60u;
					NkVector<NkCsV3> somme, sommeN;
					NkVector<uint32> nbBin;
					somme.Resize(nbin);
					sommeN.Resize(nbin);
					nbBin.Resize(nbin, 0u);
					NkVector<uint32> binDe;
					binDe.Resize(nm, 0u);
					for (uint32 a = 0u; a < nm; ++a) {
						const NkCsV3 &p = rac[membres[a]];
						float32 beta = math::NkAtan2(p.y - c.ys, p.z - c.cz) * (180.f / kPiN);
						beta = beta < -45.f ? beta + 360.f : beta; // l'avant vers 0, le sommet vers 90, la nuque au-dela de 180
						int32 bi = (int32)((beta + 45.f) / (360.f / (float32)nbin));
						bi = bi < 0 ? 0 : (bi >= (int32)nbin ? (int32)nbin - 1 : bi);
						binDe[a] = (uint32)bi;
						somme[(uint32)bi] += p;
						sommeN[(uint32)bi] += nrm[membres[a]];
						nbBin[(uint32)bi]++;
					}
					NkVector<uint32> indexDuBin;
					indexDuBin.Resize(nbin, 0xFFFFFFFFu);
					NkVector<NkCsV3> nrmRaie;
					for (uint32 b = 0u; b < nbin; ++b) {
						if (nbBin[b] < 3u)
							continue;
						NkCsV3 p = somme[b] * (1.f / (float32)nbBin[b]);
						const NkCsV3 n = NkCsNorme(sommeN[b], NkCsV3(0.f, 1.f, 0.f));
						Sortir(m, p, demi + JEU_COLLEE, 0.03f);
						indexDuBin[b] = (uint32)declaree.Size();
						declaree.PushBack(p);
						nrmRaie.PushBack(n);
					}
					if (declaree.Size() < 3u)
						continue;
					// un lissage d'un point de part et d'autre (la moyenne d'une tranche est bruitee)
					NkVector<NkCsV3> lisse = declaree;
					for (usize i = 1u; i + 1u < declaree.Size(); ++i) {
						lisse[i] = (declaree[i - 1u] + declaree[i] + declaree[i + 1u]) * (1.f / 3.f);
						Sortir(m, lisse[i], demi + JEU_COLLEE, 0.03f);
					}
					declaree = lisse;
					collee = (uint32)declaree.Size();
					// la contre-epreuve « natte_raie » : la natte suit sa raie decalee de 2 cm en travers
					suivie = declaree;
					if (MutationN("natte_raie"))
						for (usize i = 0u; i < suivie.Size(); ++i) {
							suivie[i] += NkCsV3(0.02f, 0.f, 0.f);
							Sortir(m, suivie[i], demi + JEU_COLLEE, 0.05f);
						}
					// la partie pendante
					const NkCsV3 dern = suivie[suivie.Size() - 1u], avant = suivie[suivie.Size() - 2u];
					NkCsV3 d = NkCsNorme(dern - avant, bas);
					const uint32 nq = 16u;
					const float32 ell = r.queue / (float32)nq;
					NkCsV3 pos = dern;
					for (uint32 s = 1u; s <= nq; ++s) {
						d = NkCsNorme(d + (bas - d * NkCsDot(bas, d)) * 0.25f, d);
						NkCsV3 q = pos + d * ell;
						if (collision)
							Sortir(m, q, demi + JEU, ell + demi + 0.01f);
						pos = q;
						suivie.PushBack(pos);
						declaree.PushBack(pos);
					}
					// l'abscisse d'entree de chaque meche : celle du point de la raie de sa tranche
					NkVector<float32> sPoint;
					sPoint.Resize(suivie.Size(), 0.f);
					for (usize i = 1u; i < suivie.Size(); ++i)
						sPoint[i] = sPoint[i - 1u] + NkCsLong(suivie[i] - suivie[i - 1u]);
					// l'entree de chaque meche. Par defaut (« entree_meches commun », la planche nattes2 que Rodolf a
					// aimee) : au point de la tranche de sa racine, ou au debut de la natte si sa tranche n'a pas de point
					// (l'eventail de meches sur le cote). OPTION « proche » : au point de la raie le plus proche.
					for (uint32 a = 0u; a < nm && !r.entreeProche; ++a) {
						const uint32 ix = indexDuBin[binDe[a]];
						sEntree[a] = ix != 0xFFFFFFFFu ? sPoint[ix] : 0.f;
					}
					for (uint32 a = 0u; a < nm && r.entreeProche; ++a) {
						float32 meilleur = 3.4e38f;
						uint32 ix = 0u;
						for (uint32 q = 0u; q < collee; ++q) {
							const NkCsV3 e = suivie[q] - rac[membres[a]];
							const float32 d2 = NkCsDot(e, e);
							if (d2 < meilleur) {
								meilleur = d2;
								ix = q;
							}
						}
						sEntree[a] = sPoint[ix];
					}
					tr.debutAffine = sPoint[collee - 1u];
				}
				tr.ligne.Construire(suivie.Data(), (uint32)suivie.Size(), normale);
				AjouterLigne(info, declaree, collee, r.largeur, r.pas);
				// ---- les meches : leur brin, leur place dans le brin, leur longueur
				NkCsV3 g0, d0, w0;
				tr.ligne.En(0.f, g0, d0, w0);
				const NkCsV3 t0 = NkCsNorme(NkCsCross(d0, w0), bas);
				for (uint32 a = 0u; a < nm; ++a) {
					const uint32 i = membres[a];
					uint32 brin = a % 3u;
					if (r.type == 0u) {
						// pendante : le tiers de la section ou est la racine, autour du centre
						const NkCsV3 v = rac[i] - centre;
						const float32 x = NkCsDot(v, w0), y = NkCsDot(v, t0);
						if (x * x + y * y > 1e-12f) {
							float32 ang = math::NkAtan2(y, x);
							ang = ang < 0.f ? ang + 2.f * kPiN : ang;
							brin = (uint32)(ang / (2.f * kPiN / 3.f));
							brin = brin > 2u ? 2u : brin;
						}
					} else {
						// collee : une meche sur trois au milieu (brin 1), les autres au brin de leur cote (0 ou 2).
						// (25/12, essai du banc sur nattes1) le brin du milieu restait vide : une meche sur trois gardait
						// `a % 3` = 0, le brin 0. Ligne d'avant : } else if (a % 3u != 0u) { brin = cote ; }
						brin = a % 3u == 0u ? 1u
											: ((rac[i].x - centre.x) * NkCsDot(w0, NkCsV3(1.f, 0.f, 0.f)) < 0.f ? 0u : 2u);
					}
					const float32 rho = 0.9f * math::NkSqrt(A.Unif());
					const float32 theta = 2.f * kPiN * A.Unif();
					const float32 fin = tr.ligne.L * (1.f - 0.12f * A.Unif());
					const float32 debut = sEntree[a] < fin ? sEntree[a] : fin;
					uint32 n = 0u;
					Meche(m, tr, brin, rac[i], debut, fin, rho, theta, collision, pts, n);
					// les meches sont ecrites natte par natte : leur numero dans le fichier est leur ordre d'ecriture
					nbpOut.PushBack(n);
					info.brinDeMeche.PushBack(faites * 3u + brin);
					Matiere(k, A, attr);
				}
				++faites;
			}
			if (faites == 0u) {
				NkSnprintf(pq, cap, "nattes : aucune natte de six meches au moins");
				return false;
			}
			// les racines d'une section de moins de six meches restent sans meche (aucune natte ne les prend)
			info.nombre = faites;
			out.nbPoints = nbpOut;
			out.attributs = attr;
			out.points = pts;
			out.guides = faites;
			return true;
		}

		bool NkCsEcrireNattes(const char *chemin, const NkCsNattesInfo &info) {
			NkVector<char> o;
			char l[160];
			auto texte = [&o](const char *s) {
				while (*s)
					o.PushBack(*s++);
			};
			NkSnprintf(l, sizeof(l), "NKNATTES 1\nnattes %u type %s\n", info.nombre, info.type == 0u ? "pendantes" : "collees");
			texte(l);
			for (uint32 g = 0u; g < info.nombre; ++g) {
				NkSnprintf(l, sizeof(l), "natte %u largeur %.6f pas %.6f ligne %u collee %u\n", g, (float64)info.largeur[g],
						   (float64)info.pas[g], info.ligneNb[g], info.colleeNb[g]);
				texte(l);
				for (uint32 j = 0u; j < info.ligneNb[g]; ++j) {
					const usize b = 3u * ((usize)info.ligneDebut[g] + j);
					NkSnprintf(l, sizeof(l), "%.6f %.6f %.6f\n", (float64)info.lignes[b], (float64)info.lignes[b + 1u],
							   (float64)info.lignes[b + 2u]);
					texte(l);
				}
				for (uint32 b = 0u; b < 3u; ++b) {
					NkSnprintf(l, sizeof(l), "brin %u", b);
					texte(l);
					for (usize i = 0u; i < info.brinDeMeche.Size(); ++i)
						if (info.brinDeMeche[i] == g * 3u + b) {
							NkSnprintf(l, sizeof(l), " %u", (uint32)i);
							texte(l);
						}
					texte("\n");
				}
			}
			NkFile f(chemin, NkFileMode::NK_WRITE_BINARY);
			if (!f.IsOpen())
				return false;
			const bool ok = f.Write(o.Data(), o.Size()) == o.Size();
			f.Close();
			return ok;
		}

	} // namespace studio
} // namespace nkentseu
