// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsModele.cpp
 * @brief Les cheveux modelises (lot 4 du createur, 25/12/2026) : la methode est decrite dans NkCsModele.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsModele.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"
#include "NKCsCreateur/NkCsModeleDetail.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr float32 kPiM = 3.14159265358979f;
			/// le seuil de la surface dans le champ flou (0 a 1). (25/12, banc_modele1) 0,3 avec un flou en boite 3 x 3
			/// x 3 gonflait la forme d'une case (1 cm) tout autour : silhouette de la raide longue a 0,75 de Jaccard,
			/// la forme debordant partout (diag_h1_raide.png). Avec le flou [1 2 1] / 4 par axe et 0,45, la surface
			/// passe a un dixieme de case de la derniere case occupee, et une nappe d'une seule case (0,5) reste.
			/// Valeur d'avant : 0.3f
			constexpr float32 SEUIL = 0.45f;
			constexpr float32 RENTREE = 0.5f; ///< la forme rentre d'une demi-case vers les meches (voir Extraire)
			/// (26/12, seconde coque, decision du coordinateur) Premier essai (voile2) : un voile au seuil 0,10 sur une
			/// grille 1,5 fois plus lache, cuit des points hors de la forme ; ils n'etaient que 1 176 (crepue) et 167
			/// (ondulee) : la forme est deja l'enveloppe des meches. Valeurs de cet essai : SEUIL_VOILE 0,10, PAS_VOILE
			/// 1,5. Maintenant le voile prend la place de l'ancienne forme (SEUIL, RENTREE, meme grille) et la forme
			/// opaque rentre au seuil SEUIL_INTERIEUR, sans rentree : le voile porte les meches de la bande entre les
			/// deux.
			constexpr float32 SEUIL_VOILE = SEUIL;
			constexpr float32 PAS_VOILE = 1.0f;
			constexpr float32 SEUIL_INTERIEUR = 0.85f;
			constexpr uint32 PAS_PARTICULES = 30u; ///< une meche du dessus sur 30 devient particule
			constexpr uint32 POINTS_PARTICULE = 8u;
			constexpr float32 BUDGET = 1.5f * 600.f * 23.f * 2.f; ///< 1,5 x les triangles de 600 cartes du lot 2

			bool EgalM(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// (26/12, essais du lot 4) vrai si `mot` est l'un des mots de `liste`, separes par « + » (nullptr : faux).
			/// (26/12 vers 20h) plus appelee : NK_CS_MODELE_ESSAI retire ; gardee pour de prochains essais.
			[[maybe_unused]] bool EssaiMotM(const char *liste, const char *mot) {
				if (!liste || !mot)
					return false;
				const char *p = liste;
				while (*p) {
					const char *q = mot, *r = p;
					while (*q && *r == *q) {
						++q;
						++r;
					}
					if (!*q && (*r == 0 || *r == '+'))
						return true;
					while (*p && *p != '+')
						++p;
					if (*p == '+')
						++p;
				}
				return false;
			}

			/// Les contre-epreuves de criteres_modelises.json.
			bool MutationM(const char *nom) {
				return EgalM(env::GetEnvVar("NK_CS_MODELE_MUTATION"), nom);
			}

			bool SortirM(const NkCsMaillage &m, NkCsV3 &q, float32 marge, float32 rayon) {
				const NkCsProche pr = m.PlusProche(q, rayon);
				if (!pr.trouve)
					return false;
				if (pr.signe < 0.f || pr.distance < marge) {
					q = pr.point + pr.normale * marge;
					return true;
				}
				return false;
			}

			NkCsV3 PointM(const NkCsMechesLues &ml, usize k) {
				return NkCsV3(ml.pts[3u * k], ml.pts[3u * k + 1u], ml.pts[3u * k + 2u]);
			}

			/// La forme extraite d'un champ : sommets, triangles (indices).
			struct Forme {
					NkVector<NkCsV3> v;
					NkVector<uint32> t;
			};

			/// (26/12 22h45, H21 c : le coeur dense) une copie du champ d'Extraire, lue en trilineaire (comme Val
			/// la-bas).
			struct ChampLu {
					NkVector<float32> champ;
					NkCsV3 o;
					float32 h = 1.f;
					int32 nx = 0, ny = 0, nz = 0;

					float32 Val(const NkCsV3 &p) const {
						if (nx < 2 || ny < 2 || nz < 2)
							return 0.f;
						const NkCsV3 q = (p - o) * (1.f / h);
						int32 i = (int32)math::NkFloor(q.x), j = (int32)math::NkFloor(q.y),
							  k = (int32)math::NkFloor(q.z);
						i = i < 0 ? 0 : (i > nx - 2 ? nx - 2 : i);
						j = j < 0 ? 0 : (j > ny - 2 ? ny - 2 : j);
						k = k < 0 ? 0 : (k > nz - 2 ? nz - 2 : k);
						const float32 fx = q.x - (float32)i, fy = q.y - (float32)j, fz = q.z - (float32)k;
						float32 s = 0.f;
						for (uint32 c = 0u; c < 8u; ++c) {
							const int32 ci = (int32)(c & 1u), cj = (int32)((c >> 1u) & 1u),
										ck = (int32)((c >> 2u) & 1u);
							const float32 wx = ci ? fx : 1.f - fx, wy = cj ? fy : 1.f - fy, wz = ck ? fz : 1.f - fz;
							s += wx * wy * wz *
								 champ[((usize)(k + ck) * (usize)ny + (usize)(j + cj)) * (usize)nx + (usize)(i + ci)];
						}
						return s;
					}
			};

			/// Le champ de densite des meches sur une grille de pas h, puis sa surface au SEUIL (surface nets).
			/// (25/12, tubes) `masque` : les points des nattes, laisses aux tubes (nullptr : tous les points).
			/// (26/12, seconde coque) `seuil` et `rentree` en parametres (la forme : SEUIL et RENTREE ; le voile : plus
			/// bas et sans rentree) ; `dehors` (nullptr : non calcule) : 1 pour chaque point de meche ou le champ est
			/// sous le seuil, hors de la forme (les meches du voile). (26/12 22h45, H21 c) `sature` : le nombre de
			/// points qui remplit une case (3 : une meche suffit, le champ est l'occupation ; plus : le champ suit la
			/// densite) ; `sortieChamp` (nullptr : rien) recoit une copie du champ.
			void Extraire(const NkCsMechesLues &ml, const NkVector<uint8> *masque, const NkCsV3 &bmin,
						  const NkCsV3 &bmax, float32 h, Forme &f, float32 seuil, float32 rentree,
						  NkVector<uint8> *dehors, float32 sature = 3.f, ChampLu *sortieChamp = nullptr) {
				f.v.Clear();
				f.t.Clear();
				const NkCsV3 o = bmin - NkCsV3(2.f * h, 2.f * h, 2.f * h);
				const int32 nx = (int32)((bmax.x - bmin.x) / h) + 5, ny = (int32)((bmax.y - bmin.y) / h) + 5,
							nz = (int32)((bmax.z - bmin.z) / h) + 5;
				const usize nn = (usize)nx * ny * nz;
				auto I = [nx, ny](int32 i, int32 j, int32 k) {
					// Corps de la fonction locale.
					return ((usize)k * ny + j) * nx + i;
				};
				NkVector<float32> compte, champ;
				compte.Resize(nn, 0.f);
				champ.Resize(nn, 0.f);
				for (usize p = 0u; p < (usize)ml.p; ++p) {
					if (masque && (*masque)[p])
						continue;
					const NkCsV3 q = PointM(ml, p) - o;
					const int32 i = (int32)(q.x / h + 0.5f), j = (int32)(q.y / h + 0.5f), k = (int32)(q.z / h + 0.5f);
					if (i >= 0 && j >= 0 && k >= 0 && i < nx && j < ny && k < nz)
						compte[I(i, j, k)] += 1.f;
				}
				// (26/12 22h45, H21 c) la saturation en parametre ; ligne d'avant :
				//   compte[c] = compte[c] >= 3.f ? 1.f : compte[c] / 3.f;
				const float32 sat = sature >= 1.f ? sature : 1.f;
				for (usize c = 0u; c < nn; ++c)
					compte[c] = compte[c] >= sat ? 1.f : compte[c] / sat;
				// le flou [1 2 1] / 4 sur chaque axe (avant : une boite 3 x 3 x 3, voir SEUIL)
				// (26/12, contre-epreuve durcie) « brut » retire aussi ce flou : la surface brute des cases
				for (usize c = 0u; c < nn; ++c)
					champ[c] = compte[c];
				const uint32 axesFlou = MutationM("brut") ? 0u : 3u;
				for (uint32 ax = 0u; ax < axesFlou; ++ax) {
					const int32 di = ax == 0u ? 1 : 0, dj = ax == 1u ? 1 : 0, dk = ax == 2u ? 1 : 0;
					for (usize c = 0u; c < nn; ++c)
						compte[c] = champ[c];
					for (int32 k = dk; k + dk < nz; ++k)
						for (int32 j = dj; j + dj < ny; ++j)
							for (int32 i = di; i + di < nx; ++i)
								champ[I(i, j, k)] = 0.25f * compte[I(i - di, j - dj, k - dk)] +
													0.5f * compte[I(i, j, k)] +
													0.25f * compte[I(i + di, j + dj, k + dk)];
				}
				// un sommet par cube traverse : la moyenne des passages du seuil sur ses aretes
				NkVector<int32> sommet;
				sommet.Resize(nn, -1);
				const int32 coin[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0},
										  {0, 0, 1}, {1, 0, 1}, {0, 1, 1}, {1, 1, 1}};
				const int32 arete[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
											{4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
				for (int32 k = 0; k + 1 < nz; ++k)
					for (int32 j = 0; j + 1 < ny; ++j)
						for (int32 i = 0; i + 1 < nx; ++i) {
							float32 val[8];
							uint32 dedans = 0u;
							for (uint32 c = 0u; c < 8u; ++c) {
								val[c] = champ[I(i + coin[c][0], j + coin[c][1], k + coin[c][2])];
								dedans += val[c] >= seuil ? 1u : 0u;
							}
							if (dedans == 0u || dedans == 8u)
								continue;
							NkCsV3 s;
							uint32 n = 0u;
							for (uint32 e = 0u; e < 12u; ++e) {
								const int32 a = arete[e][0], b = arete[e][1];
								if ((val[a] >= seuil) == (val[b] >= seuil))
									continue;
								const float32 t = (seuil - val[a]) / (val[b] - val[a]);
								s += NkCsV3((float32)coin[a][0] + t * (float32)(coin[b][0] - coin[a][0]),
											(float32)coin[a][1] + t * (float32)(coin[b][1] - coin[a][1]),
											(float32)coin[a][2] + t * (float32)(coin[b][2] - coin[a][2]));
								++n;
							}
							s = s * (1.f / (float32)n);
							sommet[I(i, j, k)] = (int32)f.v.Size();
							f.v.PushBack(
								o + NkCsV3(((float32)i + s.x) * h, ((float32)j + s.y) * h, ((float32)k + s.z) * h));
						}
				// (25/12, banc_modele2 : la forme debordait encore d'environ une case, H1 0,80 a 0,84 sur la raide
				// longue, la crepue et les nattes ; diag_h1_deux.png) chaque sommet rentre d'une demi-case vers
				// l'interieur, le long du gradient du champ (qui monte vers les meches) : une case occupee l'est par un
				// point de meche jusqu'a une demi-case de son centre
				auto Val = [&](const NkCsV3 &p) {
					const NkCsV3 q = (p - o) * (1.f / h);
					int32 i = (int32)math::NkFloor(q.x), j = (int32)math::NkFloor(q.y), k = (int32)math::NkFloor(q.z);
					i = i < 0 ? 0 : (i > nx - 2 ? nx - 2 : i);
					j = j < 0 ? 0 : (j > ny - 2 ? ny - 2 : j);
					k = k < 0 ? 0 : (k > nz - 2 ? nz - 2 : k);
					const float32 fx = q.x - (float32)i, fy = q.y - (float32)j, fz = q.z - (float32)k;
					float32 s = 0.f;
					for (uint32 c = 0u; c < 8u; ++c) {
						const float32 wx = coin[c][0] ? fx : 1.f - fx, wy = coin[c][1] ? fy : 1.f - fy,
									  wz = coin[c][2] ? fz : 1.f - fz;
						s += wx * wy * wz * champ[I(i + coin[c][0], j + coin[c][1], k + coin[c][2])];
					}
					return s;
				};
				for (usize v = 0u; v < f.v.Size(); ++v) {
					const NkCsV3 p = f.v[v];
					const float32 e = 0.5f * h;
					const NkCsV3 g(Val(p + NkCsV3(e, 0.f, 0.f)) - Val(p - NkCsV3(e, 0.f, 0.f)),
								   Val(p + NkCsV3(0.f, e, 0.f)) - Val(p - NkCsV3(0.f, e, 0.f)),
								   Val(p + NkCsV3(0.f, 0.f, e)) - Val(p - NkCsV3(0.f, 0.f, e)));
					if (NkCsLong(g) > 1e-6f)
						f.v[v] = p + NkCsNorme(g) * (rentree * h);
				}
				if (dehors) {
					dehors->Clear();
					dehors->Resize((usize)ml.p, 0u);
					for (usize p = 0u; p < (usize)ml.p; ++p)
						(*dehors)[p] = Val(PointM(ml, p)) < seuil ? 1u : 0u;
				}
				if (sortieChamp) { // (26/12 22h45, H21 c)
					sortieChamp->champ = champ;
					sortieChamp->o = o;
					sortieChamp->h = h;
					sortieChamp->nx = nx;
					sortieChamp->ny = ny;
					sortieChamp->nz = nz;
				}
				// un quad par arete de la grille traversee, entre les quatre cubes qui la partagent
				for (int32 k = 1; k + 1 < nz; ++k)
					for (int32 j = 1; j + 1 < ny; ++j)
						for (int32 i = 1; i + 1 < nx; ++i) {
							const bool in0 = champ[I(i, j, k)] >= seuil;
							for (uint32 ax = 0u; ax < 3u; ++ax) {
								const int32 di = ax == 0u ? 1 : 0, dj = ax == 1u ? 1 : 0, dk = ax == 2u ? 1 : 0;
								if (i + di >= nx || j + dj >= ny || k + dk >= nz)
									continue;
								const bool in1 = champ[I(i + di, j + dj, k + dk)] >= seuil;
								if (in0 == in1)
									continue;
								// les deux autres axes (b, c) dans l'ordre circulaire
								const int32 bi = ax == 2u ? 1 : 0, bj = ax == 0u ? 1 : 0, bk = ax == 1u ? 1 : 0;
								const int32 ci = ax == 1u ? 1 : 0, cj = ax == 2u ? 1 : 0, ck = ax == 0u ? 1 : 0;
								const int32 q[4] = {sommet[I(i - bi - ci, j - bj - cj, k - bk - ck)],
													sommet[I(i - ci, j - cj, k - ck)], sommet[I(i, j, k)],
													sommet[I(i - bi, j - bj, k - bk)]};
								if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0)
									continue;
								const uint32 a = (uint32)q[0], b = (uint32)(in0 ? q[1] : q[3]), c = (uint32)q[2],
											 d = (uint32)(in0 ? q[3] : q[1]);
								f.t.PushBack(a);
								f.t.PushBack(b);
								f.t.PushBack(c);
								f.t.PushBack(a);
								f.t.PushBack(c);
								f.t.PushBack(d);
							}
						}
			}

			/// La corde de la meche autour du point p : du point `demi` avant au point `demi` apres (bornes a la
			/// meche).
			NkCsV3 Corde(const NkCsMechesLues &ml, const NkVector<uint32> &mecheDe, usize p, uint32 demi) {
				const uint32 i = mecheDe[p];
				const usize d0 = ml.debut[i], k = p - d0, n = ml.nb[i];
				const usize a = k > demi ? k - demi : 0u, b = k + demi < n ? k + demi : n - 1u;
				return NkCsNorme(PointM(ml, d0 + b) - PointM(ml, d0 + a), NkCsV3(0.f, 0.f, 0.f));
			}

			/// Les voisins de chaque sommet par ses triangles (liste compacte : debut[v] a debut[v + 1]) ; un voisin
			/// partage par deux triangles compte deux fois, ce qui garde des poids egaux d'une arete a l'autre.
			void Voisinage(const Forme &f, NkVector<uint32> &debut, NkVector<uint32> &voisins) {
				const usize nv = f.v.Size();
				debut.Clear();
				debut.Resize(nv + 1u, 0u);
				for (usize t = 0u; t + 2u < f.t.Size(); t += 3u)
					for (uint32 e = 0u; e < 3u; ++e)
						debut[f.t[t + e] + 1u] += 2u;
				for (usize v = 0u; v < nv; ++v)
					debut[v + 1u] += debut[v];
				voisins.Clear();
				voisins.Resize(debut[nv], 0u);
				NkVector<uint32> pos = debut;
				for (usize t = 0u; t + 2u < f.t.Size(); t += 3u)
					for (uint32 e = 0u; e < 3u; ++e) {
						const uint32 a = f.t[t + e];
						voisins[pos[a]++] = f.t[t + (e + 1u) % 3u];
						voisins[pos[a]++] = f.t[t + (e + 2u) % 3u];
					}
			}

			/// (25/12, H10) le lissage de Taubin : un pas lambda (0,5) vers la moyenne des voisins, puis un pas mu
			/// (-0,53) qui regonfle ; il ote les bosses d'une case sans faire fondre la forme.
			void Taubin(Forme &f, const NkVector<uint32> &debut, const NkVector<uint32> &voisins, uint32 tours) {
				NkVector<NkCsV3> tmp;
				tmp.Resize(f.v.Size());
				for (uint32 k = 0u; k < 2u * tours; ++k) {
					const float32 facteur = (k & 1u) ? -0.53f : 0.5f;
					for (usize v = 0u; v < f.v.Size(); ++v) {
						const uint32 a = debut[v], b = debut[v + 1u];
						if (b == a) {
							tmp[v] = f.v[v];
							continue;
						}
						NkCsV3 m;
						for (uint32 e = a; e < b; ++e)
							m += f.v[voisins[e]];
						m = m * (1.f / (float32)(b - a));
						tmp[v] = f.v[v] + (m - f.v[v]) * facteur;
					}
					for (usize v = 0u; v < f.v.Size(); ++v)
						f.v[v] = tmp[v];
				}
			}

			/// (25/12, H9) les directions des cheveux moyennees avec celles des voisins, chacune retournee dans le sens
			/// du sommet avant la somme (une direction de cheveux n'a de sens que le long de la meche).
			void LisserTangentes(NkVector<NkCsV3> &tan, const NkVector<uint32> &debut, const NkVector<uint32> &voisins,
								 uint32 tours) {
				NkVector<NkCsV3> tmp;
				tmp.Resize(tan.Size());
				for (uint32 k = 0u; k < tours; ++k) {
					for (usize v = 0u; v < tan.Size(); ++v) {
						NkCsV3 s = tan[v];
						for (uint32 e = debut[v]; e < debut[v + 1u]; ++e) {
							const NkCsV3 w = tan[voisins[e]];
							s += NkCsDot(w, tan[v]) < 0.f ? w * -1.f : w;
						}
						tmp[v] = NkCsNorme(s, tan[v]);
					}
					for (usize v = 0u; v < tan.Size(); ++v)
						tan[v] = tmp[v];
				}
			}

			void Texte(NkVector<char> &o, const char *s) {
				while (*s)
					o.PushBack(*s++);
			}

			/// (25/12) une image PPM binaire carree (P6, A x A) ; `rgb` vide : un fichier vide (l'apercu l'ignore).
			bool EcrirePpm(const char *chemin, uint32 A, const NkVector<uint8> &rgb) {
				NkVector<char> pa;
				if (rgb.Size() > 0u) {
					char en[64];
					NkSnprintf(en, sizeof(en), "P6\n%u %u\n255\n", A, A);
					Texte(pa, en);
					for (usize q = 0u; q < rgb.Size(); ++q)
						pa.PushBack((char)rgb[q]);
				}
				NkFile fa(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!fa.IsOpen())
					return false;
				const bool ok = pa.Size() == 0u || fa.Write(pa.Data(), pa.Size()) == pa.Size();
				fa.Close();
				return ok;
			}

			/// (26/12) les uv d'une coque (la forme, puis le voile) : u l'azimut autour de `centre` dans [kCsUCoque0 ;
			/// kCsUCoque0 + kCsUEtendue], v la longueur d'arc depuis le sommet (calotte de RAYON_CALOTTE au-dessus de
			/// ys, puis la hauteur), les sommets de la couture du dos dedoubles (u + kCsUEtendue, bornes a 0,495).
			/// Deplace tel quel du corps de NkCsModelerCommande (voir le commentaire du 25/12 vers 23h10 la-bas).
			void UvCalotte(Forme &f, NkVector<NkCsV3> &nrm, NkVector<NkCsV3> &tan, NkVector<float32> &uvs,
						   const NkCsV3 &centre, float32 ys) {
				// (26/12) l'etendue et le debut de u sont partages avec la cuisson (NkCsModeleDetail.h), qui recopie la
				// couture
				constexpr float32 RAYON_CALOTTE = 0.09f, ETENDUE_U = kCsUEtendue;
				float32 smin = 3.4e38f, smax = -3.4e38f;
				for (usize v = 0u; v < f.v.Size(); ++v) {
					const float32 dx = f.v[v].x - centre.x, dz = f.v[v].z - centre.z;
					const float32 rho = math::NkSqrt(dx * dx + dz * dz);
					const float32 s = f.v[v].y >= ys ? RAYON_CALOTTE * math::NkAtan2(rho, f.v[v].y - ys)
													 : RAYON_CALOTTE * 0.5f * kPiM + (ys - f.v[v].y);
					smin = s < smin ? s : smin;
					smax = s > smax ? s : smax;
					float32 u = math::NkAtan2(dx, dz) / (2.f * kPiM) + 0.5f;
					u = u < 0.f ? 0.f : (u > 1.f ? 1.f : u);
					uvs.PushBack(kCsUCoque0 + ETENDUE_U * u);
					uvs.PushBack(s);
				}
				const float32 etendueS = smax - smin > 1e-6f ? smax - smin : 1.f;
				for (usize v = 0u; v < f.v.Size(); ++v) {
					const float32 w = (uvs[2u * v + 1u] - smin) / etendueS;
					uvs[2u * v + 1u] = 0.005f + 0.99f * (w < 0.f ? 0.f : (w > 1.f ? 1.f : w));
				}
				const usize nv0 = f.v.Size();
				NkVector<uint32> dedouble;
				dedouble.Resize(nv0, 0xFFFFFFFFu);
				for (usize t = 0u; t + 2u < f.t.Size(); t += 3u) {
					float32 umin = 1.f, umax = 0.f;
					for (uint32 q = 0u; q < 3u; ++q) {
						const float32 u = uvs[2u * f.t[t + q]];
						umin = u < umin ? u : umin;
						umax = u > umax ? u : umax;
					}
					if (umax - umin <= 0.5f * ETENDUE_U)
						continue;
					const float32 milieu = kCsUCoque0 + 0.5f * ETENDUE_U;
					for (uint32 q = 0u; q < 3u; ++q) {
						const uint32 s = f.t[t + q];
						if (uvs[2u * s] >= milieu)
							continue;
						if (dedouble[s] == 0xFFFFFFFFu) {
							dedouble[s] = (uint32)f.v.Size();
							const NkCsV3 ps = f.v[s], ns = nrm[s], ts = tan[s];
							const float32 us = uvs[2u * s] + ETENDUE_U, ws = uvs[2u * s + 1u];
							f.v.PushBack(ps);
							nrm.PushBack(ns);
							tan.PushBack(ts);
							uvs.PushBack(us < 0.495f ? us : 0.495f);
							uvs.PushBack(ws);
						}
						f.t[t + q] = dedouble[s];
					}
				}
			}

			/// (26/12) une coque en OBJ : sommets et directions (« # t »), uv, normales, triangles ; `entete` en
			/// commentaire de tete. Faux si le fichier n'est pas ecrit.
			bool EcrireCoque(const char *chemin, const char *entete, const Forme &f, const NkVector<NkCsV3> &tan,
							 const NkVector<float32> &uvs, const NkVector<NkCsV3> &nrm) {
				NkVector<char> o;
				char l[200];
				Texte(o, entete);
				for (usize v = 0u; v < f.v.Size(); ++v) {
					NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n# t %.5f %.5f %.5f\n", (float64)f.v[v].x,
							   (float64)f.v[v].y, (float64)f.v[v].z, (float64)tan[v].x, (float64)tan[v].y,
							   (float64)tan[v].z);
					Texte(o, l);
				}
				for (usize v = 0u; v < f.v.Size(); ++v) {
					NkSnprintf(l, sizeof(l), "vt %.6f %.6f\n", (float64)uvs[2u * v], (float64)uvs[2u * v + 1u]);
					Texte(o, l);
				}
				for (usize v = 0u; v < f.v.Size(); ++v) {
					const NkCsV3 n = NkCsNorme(nrm[v], NkCsV3(0.f, 1.f, 0.f));
					NkSnprintf(l, sizeof(l), "vn %.5f %.5f %.5f\n", (float64)n.x, (float64)n.y, (float64)n.z);
					Texte(o, l);
				}
				for (usize t = 0u; t + 2u < f.t.Size(); t += 3u) {
					const uint32 a = f.t[t] + 1u, b = f.t[t + 1u] + 1u, c = f.t[t + 2u] + 1u;
					NkSnprintf(l, sizeof(l), "f %u/%u/%u %u/%u/%u %u/%u/%u\n", a, a, a, b, b, b, c, c, c);
					Texte(o, l);
				}
				NkFile fo(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!fo.IsOpen())
					return false;
				const bool ok = o.Size() == 0u || fo.Write(o.Data(), o.Size()) == o.Size();
				fo.Close();
				return ok;
			}

			// ---- (27/12, decision du coordinateur : la « coque de verre » de la crepue) LES AILETTES
			// ------------------- Les « fins » de Lengyel, Praun, Finkelstein et Hoppe (2001). Vu de biais, le voile
			// n'etait qu'une teinte uniforme : son atlas y est ecrase, aucune touffe n'y survit, quand les meches,
			// elles, depassent DANS le plan de l'image. Pour chaque arete du coeur, un quadrilatere part de PIED x e
			// sous la surface et monte le long de la normale jusqu'a HAUT x e au-dessus (e : l'ecart du sommet entre le
			// voile et le coeur rentre) ; il lit une tuile de touffes crepues (TuileAilettes). Prototype :
			// c8/ailettes_proto.py (essai f6 : H21 c de 5,3 a 3,5 px, H23 de 0,27 a 0,08, le liseré de verre disparu).
			// SOUS-PARTIE A PART, AVEC SA PROPRE MATIERE : « <base>_ailettes.obj », « _ailettes_atlas.ppm »,
			// « _ailettes_alpha.pgm » ; un lecteur qui ne connait pas le fondu les ignore (sinon il dessine des
			// plaques). LE MOTEUR DE JEU DOIT APPLIQUER LE MEME FONDU QUE L'APERCU (NkCsApercu, FONDU_AILETTES) : la
			// couverture de l'ailette multipliee par clamp((n.v - 0,85) / 0,15, 0, 1), n la normale de l'ailette (les
			// deux faces), v la direction vers la camera ; une ailette ne se montre qu'au contour. Les ailettes
			// n'ecrivent pas la profondeur.
			constexpr float32 PIED_AILETTE = 0.3f; ///< le pied, sous la surface du coeur, en part de l'ecart
			constexpr float32 HAUT_AILETTE = 0.8f; ///< le haut, au-dessus, en part de l'ecart
			constexpr float32 RENTREE_AILETTES =
				0.010f; ///< le coeur rentre de 10 mm de plus (les ailettes font le bord)
			constexpr float32 TEXEL_AILETTE = 0.00025f; ///< 0,25 mm par texel le long de l'arete
			constexpr uint32 A_AILETTES = 1024u;		///< le cote de leur atlas (leur matiere a elles)

			/// (27/12) un hasard reproductible, sans bibliotheque standard (xorshift 32 bits).
			struct HasardAilettes {
					uint32 s;

					float32 Unif(float32 a, float32 b) {
						s ^= s << 13;
						s ^= s >> 17;
						s ^= s << 5;
						return a + (b - a) * (float32)(s & 0xFFFFFFu) / 16777215.f;
					}

					/// une loi en cloche d'ecart type `sigma` (somme de quatre uniformes)
					float32 Cloche(float32 sigma) {
						return (Unif(0.f, 1.f) + Unif(0.f, 1.f) + Unif(0.f, 1.f) + Unif(0.f, 1.f) - 2.f) * 1.7320508f *
							   sigma;
					}
			};

			/// (27/12) la tuile des ailettes, A x A : des touffes de meches crepues plantees en bas (v = 0, le pied) et
			/// montant vers le haut (v = 1) ; touffes espacees de 4 a 9 mm, de 18 a 34 meches, spires de 0,4 a 1 mm. Le
			/// pied (12 % du bas) est plein : il se fond dans le coeur. `couleur` en sRGB. Repris de
			/// c8/ailettes_proto.py (les longueurs le long de v a l'echelle A / 256).
			void TuileAilettes(uint32 A, const uint8 couleur[3], NkVector<uint8> &rgb, NkVector<uint8> &alpha) {
				const usize n = (usize)A * A;
				NkVector<float32> trans;
				trans.Resize(n, 1.f);
				HasardAilettes h{0x9E3779B9u};
				const float32 e = (float32)A / 256.f, fa = (float32)A;
				float32 x = 0.f;
				while (x < fa) {
					const float32 cx = x;
					x += h.Unif(16.f, 36.f);
					const float32 ht = h.Unif(0.45f, 1.f);
					const uint32 nm = (uint32)h.Unif(18.f, 35.f);
					for (uint32 m = 0u; m < nm; ++m) {
						const float32 r0 = cx + h.Cloche(5.f), lg = ht * h.Unif(0.55f, 1.f) * fa;
						const float32 amp = h.Unif(1.5f, 4.f), per = h.Unif(9.f, 16.f) * e,
									  ph = h.Unif(0.f, 6.2831853f);
						const float32 pen = h.Cloche(0.12f) / e, cov = h.Unif(0.25f, 0.45f);
						for (float32 t = 0.f; t < lg; t += 0.7f) {
							const float32 px = r0 + pen * t + amp * math::NkSin(ph + t / per * 6.2831853f);
							int32 ix = (int32)math::NkFloor(px) % (int32)A;
							ix = ix < 0 ? ix + (int32)A : ix;
							const uint32 iy = (uint32)t;
							if (iy < A)
								trans[(usize)iy * A + (usize)ix] *= 1.f - cov;
						}
					}
				}
				rgb.Clear();
				rgb.Resize(3u * n, 0u);
				alpha.Clear();
				alpha.Resize(n, 0u);
				for (uint32 iy = 0u; iy < A; ++iy) {
					const float32 pied = 1.f - (float32)iy / (0.12f * fa);
					const float32 plein = pied > 0.f ? pied : 0.f;
					for (uint32 ix = 0u; ix < A; ++ix) {
						const usize i = (usize)iy * A + ix;
						const float32 a = 1.f - trans[i] * (1.f - plein);
						alpha[i] = (uint8)(255.f * (a < 1.f ? a : 1.f) + 0.5f);
						for (uint32 k = 0u; k < 3u; ++k)
							rgb[3u * i + k] = couleur[k];
					}
				}
			}

			// (27/12 03h40) NON RETENU, garde en commentaire : le reflet des spires que cet histogramme nourrissait
			// (voir TableSpires dans NkCsApercu.cpp, la raison y est ecrite) ; la forme de la crepue n'a plus de ligne
			// « # spires ».
			/*
			/// (27/12 03h15, H24 : l'interieur de la crepue noir, 0,76 a 0,92 fois la luminance des meches) LES SPIRES.
			Une
			/// meche crepue est une helice : sa tangente tourne autour de l'axe de la meche, a ~65 degres de lui (|t.r|
			/// median 0,42 sur la crepue du banc 19), quand l'axe cuit dans la carte des directions, lui, est presque
			radial.
			/// Le reflet moyen de von Mises-Fisher (des tangentes serrees autour de l'axe) assombrit alors tout ce qui
			se
			/// presente de face. Ici, l'histogramme (16 classes de 0 a 1) de |t.r| : t la tangente d'un trait de meche,
			r la
			/// direction du centre du crane vers son debut, sur les traits de la couche exterieure (les 30 % les plus
			loin
			/// du centre : ceux qu'on voit). L'apercu en tire le reflet des spires (NkCsApercu, TableSpires). Ecrit
			dans la
			/// forme, ligne « # spires h0 ... h15 » (somme 1).
			void HistogrammeSpires(const NkCsMechesLues &ml, const NkCsV3 &centreCrane, float32 hist[16]) {
				for (uint32 b = 0u; b < 16u; ++b)
					hist[b] = 0.f;
				// le rayon du 70e centile par un histogramme de 512 classes jusqu'au rayon maximal (sans tri)
				float32 rmax = 0.f;
				for (uint32 i = 0u; i < ml.n; ++i)
					for (uint32 k = 0u; k + 1u < ml.nb[i]; ++k) {
						const float32 r = NkCsLong(PointM(ml, (usize)ml.debut[i] + k) - centreCrane);
						rmax = r > rmax ? r : rmax;
					}
				if (rmax <= 0.f)
					return;
				NkVector<uint32> compte;
				compte.Resize(512u, 0u);
				uint32 total = 0u;
				for (uint32 i = 0u; i < ml.n; ++i)
					for (uint32 k = 0u; k + 1u < ml.nb[i]; ++k) {
						const float32 r = NkCsLong(PointM(ml, (usize)ml.debut[i] + k) - centreCrane);
						uint32 c = (uint32)(r / rmax * 511.f);
						compte[c > 511u ? 511u : c]++;
						++total;
					}
				uint32 cumul = 0u, c70 = 0u;
				while (c70 < 511u && (float32)(cumul + compte[c70]) < 0.7f * (float32)total)
					cumul += compte[c70++];
				const float32 r70 = rmax * (float32)c70 / 511.f;
				float32 somme = 0.f;
				for (uint32 i = 0u; i < ml.n; ++i)
					for (uint32 k = 0u; k + 1u < ml.nb[i]; ++k) {
						const NkCsV3 a = PointM(ml, (usize)ml.debut[i] + k), b = PointM(ml, (usize)ml.debut[i] + k +
			1u); const NkCsV3 rv = a - centreCrane, t = b - a; const float32 lr = NkCsLong(rv), lt = NkCsLong(t); if (lr
			< r70 || lr <= 0.f || lt <= 0.f) continue; float32 c = NkCsDot(t, rv) / (lr * lt); c = c < 0.f ? -c : c;
						uint32 b16 = (uint32)(c * 16.f);
						hist[b16 > 15u ? 15u : b16] += 1.f;
						somme += 1.f;
					}
				if (somme > 0.f)
					for (uint32 b = 0u; b < 16u; ++b)
						hist[b] /= somme;
			}
			*/

			/// (27/12) les ailettes du coeur `f` (avant la couture des uv : chaque arete une fois, de son plus petit
			/// sommet), avec ses normales `nrm` et l'ecart `ecart` de chaque sommet. Chaque ailette a ses quatre
			/// sommets a elle, ses uv dans une fenetre de la tuile (largeur : la longueur de l'arete a TEXEL_AILETTE
			/// par texel, debut tire de son numero), sa normale (celle du quadrilatere) et la tangente de sa hauteur
			/// (le reflet des meches qui sortent). (27/12 03h05, e10 : le liseré gris sous la nuque vu de dos et le
			/// trait clair a la lisiere du front) une arete de la nappe du coeur tournee vers le cuir (sa normale
			/// moyenne pointe vers `centreCrane`) avait une ailette dont le pied plein, 0,3 e sous la surface,
			/// depassait du coeur au bord de la chevelure, vu a plat. Son ailette est RETOURNEE : pied a la surface,
			/// haut 0,8 e vers l'exterieur, dans le coeur ; aux bords (nuque, lisiere) elle depasse en pointes
			/// pendantes. `retournerInterieures` faux (la contre-epreuve « ailettes_interieures ») garde l'ailette
			/// d'avant. Prototypes hors produit e3 (retirees), e4 (retournees avec pied), e5 (retournees sans pied,
			/// retenu : H21 a de profil 0,297 -> 0,120). Declaration d'avant :
			///   void FaireAilettes(const Forme &f, const NkVector<NkCsV3> &nrm, const NkVector<float32> &ecart,
			///                      const NkVector<uint32> &debut, const NkVector<uint32> &voisins, uint32 A, Forme
			///                      &ail, NkVector<NkCsV3> &nrmA, NkVector<NkCsV3> &tanA, NkVector<float32> &uvsA)
			void FaireAilettes(const Forme &f, const NkVector<NkCsV3> &nrm, const NkVector<float32> &ecart,
							   const NkVector<uint32> &debut, const NkVector<uint32> &voisins, uint32 A, Forme &ail,
							   NkVector<NkCsV3> &nrmA, NkVector<NkCsV3> &tanA, NkVector<float32> &uvsA,
							   const NkCsV3 &centreCrane, bool retournerInterieures) {
				ail.v.Clear();
				ail.t.Clear();
				nrmA.Clear();
				tanA.Clear();
				uvsA.Clear();
				if (ecart.Size() != f.v.Size() || nrm.Size() != f.v.Size())
					return;
				for (usize a = 0u; a < f.v.Size(); ++a)
					for (uint32 e = debut[a]; e < debut[a + 1u]; ++e) {
						const uint32 b = voisins[e];
						if (b <= (uint32)a)
							continue;
						bool deja = false; // la liste des voisins repete chaque voisin (un par triangle)
						for (uint32 g = debut[a]; g < e && !deja; ++g)
							deja = voisins[g] == b;
						if (deja)
							continue;
						// (27/12 02h05, e10 : un liseré gris au bas de la nuque vu de dos, et un trait clair a la
						// lisiere du front) une arete du BORD du coeur (un seul triangle : la nuque, la lisiere) n'est
						// pas un contour : son ailette s'y voit a plat, a travers. Pas d'ailette au bord. (02h00, c27 :
						// AUCUN effet, memes mesures au bit et meme cout : le coeur de la crepue est FERME, le liseré
						// vient d'un repli de la coque sous la nuque, pas d'un bord ; RETIRE.) Code essaye :
						//   uint32 fois = 0u;
						//   for (uint32 g = debut[a]; g < debut[a + 1u]; ++g) fois += voisins[g] == b ? 1u : 0u;
						//   if (fois < 2u) continue;
						const NkCsV3 na = NkCsNorme(nrm[a], NkCsV3(0.f, 1.f, 0.f)),
									 nb = NkCsNorme(nrm[b], NkCsV3(0.f, 1.f, 0.f));
						// (27/12 03h05) l'ailette d'une arete tournee vers le cuir est retournee (voir la declaration)
						// ; lignes d'avant :
						//   const NkCsV3 pa = f.v[a] - na * (PIED_AILETTE * ecart[a]), pb = f.v[b] - nb * (PIED_AILETTE
						//   * ecart[b]); const NkCsV3 ta = f.v[a] + na * (HAUT_AILETTE * ecart[a]), tb = f.v[b] + nb *
						//   (HAUT_AILETTE * ecart[b]);
						const NkCsV3 milieu = (f.v[a] + f.v[b]) * 0.5f;
						const bool versCuir = retournerInterieures && NkCsDot(na + nb, milieu - centreCrane) < 0.f;
						// (27/12 06h05, essais du coeur rond, homme_africain : HAUT_AILETTE 0,9 a 1,2 rend une frange
						// plus longue et herissee, mais elle deborde des meches, H21 c de 3,4 a 4,4 (0,9), 5,2 (1,0),
						// 6,9 (1,2) : NON RETENU, 0,8 garde)
						const float32 pied = versCuir ? 0.f : PIED_AILETTE, sens = versCuir ? -1.f : 1.f;
						const NkCsV3 pa = f.v[a] - na * (pied * ecart[a]), pb = f.v[b] - nb * (pied * ecart[b]);
						const NkCsV3 ta = f.v[a] + na * (sens * HAUT_AILETTE * ecart[a]),
									 tb = f.v[b] + nb * (sens * HAUT_AILETTE * ecart[b]);
						const float32 L = NkCsLong(f.v[b] - f.v[a]);
						float32 w = L / (TEXEL_AILETTE * (float32)A);
						w = w < 0.5f ? w : 0.5f;
						uint32 hs = (uint32)ail.t.Size() * 2654435761u + 0x7F4A7C15u;
						hs ^= hs >> 15;
						const float32 u0 = 0.002f + (0.996f - w) * (float32)(hs & 0xFFFFu) / 65535.f;
						const NkCsV3 nf = NkCsNorme(NkCsCross(pb - pa, (ta + tb) * 0.5f - (pa + pb) * 0.5f), na);
						const NkCsV3 tga = NkCsNorme(ta - pa, na), tgb = NkCsNorme(tb - pb, nb);
						const uint32 i0 = (uint32)ail.v.Size();
						const NkCsV3 p4[4] = {pa, pb, tb, ta}, t4[4] = {tga, tgb, tgb, tga};
						const float32 u4[4] = {u0, u0 + w, u0 + w, u0}, v4[4] = {0.002f, 0.002f, 0.998f, 0.998f};
						for (uint32 q = 0u; q < 4u; ++q) {
							ail.v.PushBack(p4[q]);
							nrmA.PushBack(nf);
							tanA.PushBack(t4[q]);
							uvsA.PushBack(u4[q]);
							uvsA.PushBack(v4[q]);
						}
						const uint32 tri[6] = {i0, i0 + 1u, i0 + 2u, i0, i0 + 2u, i0 + 3u};
						for (uint32 q = 0u; q < 6u; ++q)
							ail.t.PushBack(tri[q]);
					}
			}

			/// (26/12, contre-epreuve « sans_detail ») l'atlas ramene a sa couleur moyenne.
			void MoyenneAtlas(NkVector<uint8> &rgb) {
				if (rgb.Size() < 3u)
					return;
				float64 s[3] = {0.0, 0.0, 0.0};
				for (usize q = 0u; q < rgb.Size(); ++q)
					s[q % 3u] += (float64)rgb[q];
				const float64 n = (float64)(rgb.Size() / 3u);
				for (usize q = 0u; q < rgb.Size(); ++q)
					rgb[q] = (uint8)(s[q % 3u] / n + 0.5);
			}

			/// (26/12 19h30, essai « forme_alpha », planche c4_essais3 : une ligne claire au milieu du dos) les traits
			/// qui franchissent la couture ne sont pas cuits (saut de u) : de part et d'autre, l'opacite manque sur
			/// quelques texels. Pres des deux bords de la coque (u = kCsUCoque0 et kCsUCoque0 + kCsUEtendue), chaque
			/// texel prend le maximum de son jumeau de l'autre cote et de ses voisins sur la ligne (6 texels). (26/12
			/// vers 19h50) plus appelee (la fusion de la couture est dans NkCsCuireAtlas) ; gardee pour memoire.
			[[maybe_unused]] void OpaciteCouture(NkVector<uint8> &a, uint32 A) {
				if (a.Size() != (usize)A * A)
					return;
				const int32 cA = (int32)A, bande = 14, r = 6;
				const int32 x0 = (int32)(kCsUCoque0 * (float32)A), decal = (int32)(kCsUEtendue * (float32)A + 0.5f);
				const NkVector<uint8> src = a;
				for (int32 y = 0; y < cA; ++y)
					for (int32 x = 0; x < cA / 2; ++x) {
						const bool pres0 = x - x0 < bande && x0 - x < bande,
								   pres1 = x - x0 - decal < bande && x0 + decal - x < bande;
						if (!pres0 && !pres1)
							continue;
						uint8 m = 0u;
						for (int32 dx = -r; dx <= r; ++dx) {
							const int32 xs = x + dx, xj = pres0 ? xs + decal : xs - decal;
							if (xs >= 0 && xs < cA / 2) {
								const uint8 v = src[(usize)y * A + (usize)xs];
								m = v > m ? v : m;
							}
							if (xj >= 0 && xj < cA / 2) {
								const uint8 v = src[(usize)y * A + (usize)xj];
								m = v > m ? v : m;
							}
						}
						a[(usize)y * A + (usize)x] = m;
					}
			}

			/// (26/12, contre-epreuve « sans_detail ») une carte A x A floutee par une boite de (2 r + 1) texels de
			/// cote.
			void FlouBoite(NkVector<uint8> &a, uint32 A, int32 r) {
				if (a.Size() != (usize)A * A)
					return;
				NkVector<float32> tmp, src;
				src.Resize(a.Size());
				tmp.Resize(a.Size());
				for (usize q = 0u; q < a.Size(); ++q)
					src[q] = (float32)a[q];
				const int32 cA = (int32)A;
				for (uint32 passe = 0u; passe < 2u; ++passe) {
					for (int32 y = 0; y < cA; ++y)
						for (int32 x = 0; x < cA; ++x) {
							float32 s = 0.f;
							int32 n = 0;
							for (int32 d = -r; d <= r; ++d) {
								const int32 xx = passe == 0u ? x + d : x, yy = passe == 0u ? y : y + d;
								if (xx < 0 || yy < 0 || xx >= cA || yy >= cA)
									continue;
								s += src[(usize)yy * A + (usize)xx];
								++n;
							}
							tmp[(usize)y * A + (usize)x] = n > 0 ? s / (float32)n : 0.f;
						}
					src = tmp;
				}
				for (usize q = 0u; q < a.Size(); ++q)
					a[q] = (uint8)(src[q] + 0.5f);
			}

			/// (26/12) une image PGM binaire carree (P5, A x A) ; `a` vide : un fichier vide.
			bool EcrirePgm(const char *chemin, uint32 A, const NkVector<uint8> &a) {
				NkVector<char> pa;
				if (a.Size() > 0u) {
					char en[64];
					NkSnprintf(en, sizeof(en), "P5\n%u %u\n255\n", A, A);
					Texte(pa, en);
					for (usize q = 0u; q < a.Size(); ++q)
						pa.PushBack((char)a[q]);
				}
				NkFile fa(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!fa.IsOpen())
					return false;
				const bool ok = pa.Size() == 0u || fa.Write(pa.Data(), pa.Size()) == pa.Size();
				fa.Close();
				return ok;
			}

		} // namespace

		int32 NkCsModelerCommande(const char *corpsChemin, const char *mechesChemin, const char *sortie,
								  const char *coiffure) {
			// (25/12) la coiffure dit si les meches bouclent : la direction des cheveux se prend alors sur une spire
			// (12 points par tour au lot 1 : 6 de part et d'autre), sinon sur 2 points de part et d'autre
			uint32 demiCorde = 2u;
			uint32 nattesCoiffure = 0u;
			// (27/12, decision du coordinateur apres le banc 20 : le coeur dense faisait rougir la bouclee, H17 et H13
			// a) le coeur dense est reserve aux cheveux CREPUS : des boucles serrees, de rayon 3 mm au plus (crepue 2
			// mm ; bouclee 6 mm, qui reprend la forme d'avant)
			bool crepus = false;
			if (coiffure) {
				NkCsCoiffure k;
				if (!NkCsLireCoiffure(coiffure, k))
					return 2;
				if (k.rayonBoucle > 0.f && k.pasBoucle > 0.f)
					demiCorde = 6u;
				crepus = demiCorde == 6u && k.rayonBoucle <= 0.003f;
				nattesCoiffure = k.nattes;
			}
			NkCsMechesLues ml;
			if (!NkCsLireMeches(mechesChemin, ml) || ml.n == 0u) {
				NkPrintfOutput("[modeler] ECHEC : %s illisible ou vide\n", mechesChemin);
				return 2;
			}
			NkCsMaillage corps;
			if (!corps.Charger(corpsChemin)) {
				NkPrintfOutput("[modeler] ECHEC : %s illisible\n", corpsChemin);
				return 2;
			}
			NkCsV3 bmin(3.4e38f, 3.4e38f, 3.4e38f), bmax(-3.4e38f, -3.4e38f, -3.4e38f), centre;
			for (usize p = 0u; p < (usize)ml.p; ++p) {
				const NkCsV3 q = PointM(ml, p);
				bmin = NkCsV3(q.x < bmin.x ? q.x : bmin.x, q.y < bmin.y ? q.y : bmin.y, q.z < bmin.z ? q.z : bmin.z);
				bmax = NkCsV3(q.x > bmax.x ? q.x : bmax.x, q.y > bmax.y ? q.y : bmax.y, q.z > bmax.z ? q.z : bmax.z);
			}
			for (uint32 i = 0u; i < ml.n; ++i)
				centre += PointM(ml, ml.debut[i]);
			centre = centre * (1.f / (float32)ml.n);
			const float32 ys = corps.bmax.y - 0.09f; // le repere du crane : 9 cm sous le sommet (comme le lot 1)
			corps.Grille(0.015f, bmin.y - 0.10f);

			// ---- les particules : une meche du dessus sur 30, en 8 points, sorties du corps -------------------------
			const bool toutes = MutationM("toutes"), sansPoussee = MutationM("poussee");
			NkCsMechesCalculees part;
			uint32 vues = 0u;
			for (uint32 i = 0u; i < ml.n; ++i) {
				const NkCsV3 r = PointM(ml, ml.debut[i]);
				if (!toutes) {
					if (r.y <= ys || ml.nb[i] < 2u)
						continue;
					if ((vues++) % PAS_PARTICULES != 0u)
						continue;
				}
				const uint32 n = ml.nb[i];
				const usize d0 = ml.debut[i];
				float32 L = 0.f;
				for (uint32 k = 1u; k < n; ++k)
					L += NkCsLong(PointM(ml, d0 + k) - PointM(ml, d0 + k - 1u));
				// (25/12, tubes) une natte a peu de meches folles : 5 points par particule (le budget va aux tubes)
				// (27/12, decision du coordinateur) la crepue paie ses ailettes : 6 points par particule pour elle
				// SEULE (les autres coiffures restent au bit). Ligne d'avant :
				//   const uint32 np = toutes ? n : (nattesCoiffure > 0u ? 5u : POINTS_PARTICULE);
				// (27/12, essai demande par le coordinateur) 5 points pour la crepue rendent le pas de 14,9 mm (17,9
				// avec 6), mais H21a de profil recule (0,297 -> 0,310), H17 et H18 rougissent et la lisiere du front
				// devient un trait gris net : NON RETENU, la crepue garde 6 points. Ligne essayee :
				//   const uint32 np = toutes ? n : (nattesCoiffure > 0u ? 5u : (crepus ? 5u : POINTS_PARTICULE));
				const uint32 np = toutes ? n : (nattesCoiffure > 0u ? 5u : (crepus ? 6u : POINTS_PARTICULE));
				uint32 k = 1u;
				float32 s0 = 0.f, seg = n > 1u ? NkCsLong(PointM(ml, d0 + 1u) - PointM(ml, d0)) : 0.f;
				for (uint32 j = 0u; j < np; ++j) {
					NkCsV3 P;
					if (toutes)
						P = PointM(ml, d0 + j);
					else {
						const float32 cible = L * (float32)j / (float32)(np - 1u);
						while (k < n - 1u && s0 + seg < cible) {
							s0 += seg;
							++k;
							seg = NkCsLong(PointM(ml, d0 + k) - PointM(ml, d0 + k - 1u));
						}
						const float32 a = seg > 0.f ? (cible - s0) / seg : 0.f;
						const float32 b = a < 0.f ? 0.f : (a > 1.f ? 1.f : a);
						P = PointM(ml, d0 + k - 1u) + (PointM(ml, d0 + k) - PointM(ml, d0 + k - 1u)) * b;
					}
					if (j > 0u && !sansPoussee)
						SortirM(corps, P, 0.0008f, 0.01f);
					// (25/12, banc_modele1 : « poussee » ne faisait pas rougir H2, les meches d'origine etant deja hors
					// du corps) la contre-epreuve enfonce chaque point de 5 mm vers le centre du crane, sans le
					// ressortir
					if (j > 0u && sansPoussee)
						P += NkCsNorme(NkCsV3(centre.x, ys, centre.z) - P, NkCsV3(0.f, -1.f, 0.f)) * 0.005f;
					part.points.PushBack(P.x);
					part.points.PushBack(P.y);
					part.points.PushBack(P.z);
				}
				part.nbPoints.PushBack(np);
				for (uint32 q = 0u; q < 4u; ++q)
					part.attributs.PushBack(ml.attr[4u * (usize)i + q]);
			}
			uint32 segments = 0u;
			for (usize i = 0u; i < part.nbPoints.Size(); ++i)
				segments += part.nbPoints[i] > 0u ? part.nbPoints[i] - 1u : 0u;

			// ---- (25/12, remarques sur modele4 ; H14, H15) les nattes en tubes, le long des lignes de --meches
			// ------- leurs points sont retires du champ de la coque ; la contre-epreuve « sans_tubes » les y laisse
			NkCsLignesNattes lignes;
			NkCsTubes tubes;
			NkVector<uint8> masque;
			bool tubesFaits = false;
			if (nattesCoiffure > 0u && !MutationM("sans_tubes")) {
				char cheminNattes[600];
				usize l = 0u;
				while (mechesChemin[l] && l + 1u < 560u) {
					cheminNattes[l] = mechesChemin[l];
					++l;
				}
				if (l > 9u && cheminNattes[l - 9u] == '.')
					l -= 9u; // sans « .nkmeches »
				cheminNattes[l] = 0;
				NkSnprintf(cheminNattes + l, sizeof(cheminNattes) - l, "_nattes.txt");
				if (NkCsLireLignesNattes(cheminNattes, lignes)) {
					NkCsTuberNattes(ml, lignes, masque, tubes);
					tubesFaits = tubes.tri.Size() > 0u;
				} else
					NkPrintfOutput("[modeler] (les nattes de %s sont illisibles : pas de tubes)\n", cheminNattes);
			}
			const uint32 triTubes = tubesFaits ? (uint32)(tubes.tri.Size() / 3u) : 0u;

			// ---- la forme : le pas grandit jusqu'a tenir dans le budget ---------------------------------------------
			const float32 budgetForme = 0.95f * BUDGET - 2.f * (float32)segments - (float32)triTubes;
			// (26/12) avec le voile (hors nattes ; la contre-epreuve « sans_voile » l'omet), la forme et le voile
			// tiennent ensemble dans le budget ; « dehors » marque les points de meches hors de la forme, cuits sur le
			// voile
			const bool avecVoile = nattesCoiffure == 0u && !MutationM("sans_voile");
			Forme f, voile;
			NkVector<uint8> dehors;
			float32 h = 0.005f;
			// (26/12, planche modele10 : la raie de la raide ouvrait la forme interieure, tiree du champ au seuil 0,85,
			// jusqu'au cuir) la forme opaque est le voile lui-meme, rentre de REPLI x h le long de ses normales (puis
			// sortie du corps plus bas) : meme topologie, elle suit la raie sans s'ouvrir. La contre-epreuve
			// « raie_ouverte » garde la forme du champ au seuil SEUIL_INTERIEUR (la version de modele10). « dehors »
			// (les meches de la bande, cuites sur le voile) vient toujours du champ au seuil SEUIL_INTERIEUR.
			const bool raieOuverte = MutationM("raie_ouverte");
			constexpr float32 REPLI = 0.6f;
			// (26/12 22h45, critere H21 c ecrit avant le code : l'afro rond, pas un bloc) une coiffure a boucles est un
			// volume aere : son voile, enveloppe d'OCCUPATION (une case pleine des 3 points, une seule meche), englobe
			// les pointes clairsemees des epaules du dome, et la forme opaque, rentree d'une profondeur fixe, gardait
			// ces epaules (le « bloc »). Le COEUR DENSE : le champ interieur sature a DENSE points par case (plusieurs
			// meches), et la forme opaque rentre depuis le voile, le long de sa normale, jusqu'a ce champ >=
			// SEUIL_INTERIEUR (de REPLI x h a au plus REPLI_MAX x h, profondeur lissee sur les voisins) ; « dehors »
			// (cuit sur le voile) vient du meme champ : les pointes clairsemees passent au voile. Les cheveux sans
			// boucles (nappes minces, ou le voile EST la nappe) ne changent pas. La contre-epreuve « coeur_enveloppe »
			// redonne la forme d'avant. (26/12 vers 22h55, essais14 et essais15) DENSE = 12 : H21 c de la crepue 3,5 px
			// (8 : 4,1 ; 16 : 3,0 mais H21 a rouge ; 30 : 4,1 ; 80 : 5,4, la forme passe sous les meches). L'essai de
			// reglage NK_CS_MODELE_DENSE est RETIRE ; lignes d'avant :
			//   float32 dense = 12.f;
			//   { const char *ed = env::GetEnvVar("NK_CS_MODELE_DENSE"); float64 x = 0.0;
			//     if (ed && *ed && geometry::texte::Reel(ed, x) && x >= 1.0 && x < 1000.0) dense = (float32)x; }
			constexpr float32 REPLI_MAX = 3.f;
			constexpr float32 dense = 12.f;
			// (27/12, decision du coordinateur) la crepue seule ; ligne d'avant :
			//   const bool coeurDense = demiCorde == 6u && !raieOuverte && !MutationM("coeur_enveloppe");
			const bool coeurDense = crepus && !raieOuverte && !MutationM("coeur_enveloppe");
			// (27/12, decision du coordinateur) les AILETTES (voir FaireAilettes) : la crepue seule, avec son voile
			// calcule (il donne l'ecart de chaque sommet) mais NON ecrit ; le coeur rentre de RENTREE_AILETTES de plus.
			// La contre-epreuve « sans_ailettes » les retire, rien d'autre (le coeur reste rentre, le voile non ecrit)
			// ; « sans_texture » et « uv » aussi (comme le voile, non cuit, n'est pas peint).
			const bool coeurAilettes =
				crepus && avecVoile && !raieOuverte && !MutationM("sans_texture") && !MutationM("uv");
			const bool avecAilettes = coeurAilettes && !MutationM("sans_ailettes");
			NkVector<float32> ecartAilettes;
			ChampLu champDense;
			Forme champInterieur;
			for (uint32 essai = 0u; essai < 8u; ++essai) {
				if (avecVoile) {
					// (26/12 22h45) ligne d'avant : Extraire(ml, nullptr, bmin, bmax, h, champInterieur,
					// SEUIL_INTERIEUR, 0.f, &dehors);
					Extraire(ml, nullptr, bmin, bmax, h, champInterieur, SEUIL_INTERIEUR, 0.f, &dehors,
							 coeurDense ? dense : 3.f, coeurDense ? &champDense : nullptr);
					Extraire(ml, nullptr, bmin, bmax, PAS_VOILE * h, voile, SEUIL_VOILE, RENTREE, nullptr);
					if (raieOuverte)
						f = champInterieur;
					else {
						f = voile;
						NkVector<NkCsV3> nv;
						nv.Resize(voile.v.Size());
						for (usize t = 0u; t + 2u < voile.t.Size(); t += 3u) {
							const NkCsV3 a = voile.v[voile.t[t]], b = voile.v[voile.t[t + 1u]],
										 c = voile.v[voile.t[t + 2u]];
							const NkCsV3 n = NkCsCross(b - a, c - a);
							nv[voile.t[t]] += n;
							nv[voile.t[t + 1u]] += n;
							nv[voile.t[t + 2u]] += n;
						}
						// (26/12 22h45, H21 c) le coeur dense : la profondeur de chaque sommet cherchee dans le champ
						// dense par quarts de case, puis lissee deux fois sur les voisins (moitie soi, moitie la
						// moyenne des voisins). Ligne d'avant (gardee pour les cheveux sans boucles et «
						// coeur_enveloppe ») :
						//   f.v[i] = f.v[i] - NkCsNorme(nv[i], NkCsV3(0.f, 0.f, 0.f)) * (REPLI * h);
						NkVector<float32> prof;
						prof.Resize(f.v.Size(), REPLI * h);
						// (27/12 06h00, essais du coeur rond, homme_africain : REPLI_MAX 1,5 au lieu de 3, ou 8 passes
						// du lissage de la profondeur au lieu de 2 : aucun changement visible, la profondeur reste pres
						// de REPLI x h presque partout, le champ dense sature ; NON RETENUS)
						if (coeurDense) {
							for (usize i = 0u; i < f.v.Size(); ++i) {
								const NkCsV3 n = NkCsNorme(nv[i], NkCsV3(0.f, 0.f, 0.f));
								float32 s = REPLI * h;
								while (s < REPLI_MAX * h && champDense.Val(voile.v[i] - n * s) < SEUIL_INTERIEUR)
									s += 0.25f * h;
								prof[i] = s;
							}
							NkVector<float32> somme, nb;
							for (uint32 passe = 0u; passe < 2u; ++passe) {
								somme.Clear();
								somme.Resize(f.v.Size(), 0.f);
								nb.Clear();
								nb.Resize(f.v.Size(), 0.f);
								for (usize t = 0u; t + 2u < voile.t.Size(); t += 3u)
									for (uint32 e = 0u; e < 3u; ++e) {
										const uint32 a = voile.t[t + e], b = voile.t[t + (e + 1u) % 3u];
										somme[a] += prof[b];
										nb[a] += 1.f;
										somme[b] += prof[a];
										nb[b] += 1.f;
									}
								for (usize i = 0u; i < f.v.Size(); ++i)
									if (nb[i] > 0.f)
										prof[i] = 0.5f * prof[i] + 0.5f * somme[i] / nb[i];
							}
						}
						// (27/12, les ailettes) le coeur rentre de RENTREE_AILETTES de plus ; l'ecart (voile - coeur)
						// de chaque sommet donne la hauteur de ses ailettes
						if (coeurAilettes)
							for (usize i = 0u; i < f.v.Size(); ++i)
								prof[i] += RENTREE_AILETTES;
						ecartAilettes = prof;
						for (usize i = 0u; i < f.v.Size(); ++i)
							f.v[i] = f.v[i] - NkCsNorme(nv[i], NkCsV3(0.f, 0.f, 0.f)) * prof[i];
						// (27/12 06h00, ordre du coordinateur : un coeur plus rond, sans l'octogone vu de dos) ESSAI du
						// COEUR ROND, NON RETENU. La distance au centre du crane de la nappe exterieure du coeur
						// (normale a moins de 72 degres du rayon) moyennee N fois avec ses voisines exterieures : les
						// coins rentrent, les pans plats sortent ; l'ecart des ailettes suit (au moins
						// RENTREE_AILETTES). A l'oeil (homme_africain, N = 10 a 30) : plus d'octogone, un dome de dos ;
						// mais le bord reste dur, et les mesures reculent sur les trois corps (N = 15 : H21 a face
						// 0,160 -> 0,193 et H17 dos 0,52 -> 0,44 sur femme_asiatique ; H21 a 0,055/0,098/0,055 ->
						// 0,082/0,108/0,110 sur rond_gras ; H21 c face 3,39 -> 3,67 sur homme_africain). Code essaye
						// (si coeurDense, N = rondE, juste apres la ligne ci-dessus) :
						//   const NkCsV3 cc(centre.x, ys, centre.z);
						//   NkVector<float32> r, sr, nr; NkVector<NkCsV3> dr; NkVector<uint8> ext;
						//   r.Resize(f.v.Size(), 0.f); dr.Resize(f.v.Size(), NkCsV3(0.f, 1.f, 0.f));
						//   ext.Resize(f.v.Size(), 0u); for (usize i = 0u; i < f.v.Size(); ++i) {
						//       const NkCsV3 d = f.v[i] - cc;
						//       r[i] = NkCsLong(d); dr[i] = NkCsNorme(d, NkCsV3(0.f, 1.f, 0.f));
						//       ext[i] = NkCsDot(NkCsNorme(nv[i], NkCsV3(0.f, 0.f, 0.f)), dr[i]) > 0.3f ? 1u : 0u;
						//   }
						//   const NkVector<float32> r0 = r;
						//   for (uint32 tour = 0u; tour < rondE; ++tour) {
						//       sr.Clear(); sr.Resize(f.v.Size(), 0.f); nr.Clear(); nr.Resize(f.v.Size(), 0.f);
						//       for (usize t = 0u; t + 2u < voile.t.Size(); t += 3u)
						//           for (uint32 e = 0u; e < 3u; ++e) {
						//               const uint32 a = voile.t[t + e], b = voile.t[t + (e + 1u) % 3u];
						//               if (!ext[a] || !ext[b]) continue;
						//               sr[a] += r[b]; nr[a] += 1.f; sr[b] += r[a]; nr[b] += 1.f;
						//           }
						//       for (usize i = 0u; i < f.v.Size(); ++i)
						//           if (ext[i] && nr[i] > 0.f) r[i] = 0.5f * r[i] + 0.5f * sr[i] / nr[i];
						//   }
						//   for (usize i = 0u; i < f.v.Size(); ++i)
						//       if (ext[i]) {
						//           f.v[i] = cc + dr[i] * r[i];
						//           const float32 e = ecartAilettes[i] + (r0[i] - r[i]);
						//           ecartAilettes[i] = e > RENTREE_AILETTES ? e : RENTREE_AILETTES;
						//       }
					}
				} else
					Extraire(ml, tubesFaits ? &masque : nullptr, bmin, bmax, h, f, SEUIL, RENTREE, nullptr);
				// (27/12, les ailettes) la crepue n'ecrit pas son voile ; ses ailettes, deux triangles par arete (trois
				// aretes pour deux triangles), comptent a sa place. Ligne d'avant :
				//   if ((float32)(f.t.Size() / 3u + voile.t.Size() / 3u) <= budgetForme)
				// (« sans_ailettes » compte aussi leurs triangles : le meme pas, seules les ailettes manquent)
				const usize triAutour = coeurAilettes ? 3u * (f.t.Size() / 3u) : voile.t.Size() / 3u;
				if ((float32)(f.t.Size() / 3u + triAutour) <= budgetForme)
					break;
				h *= 1.2f;
			}
			// sans forme interieure (aucune case assez dense), le voile redevient la forme, opaque, sans voile
			if (avecVoile && (f.v.Size() == 0u || f.t.Size() == 0u)) {
				f = voile;
				voile.v.Clear();
				voile.t.Clear();
			}
			if (f.v.Size() == 0u || f.t.Size() == 0u) {
				NkPrintfOutput("[modeler] ECHEC : aucune surface\n");
				return 2;
			}
			const bool retrecie = MutationM("retrecie");
			NkCsV3 cf;
			for (usize i = 0u; i < f.v.Size(); ++i)
				cf += f.v[i];
			cf = cf * (1.f / (float32)f.v.Size());
			for (usize i = 0u; i < f.v.Size(); ++i) {
				if (retrecie)
					f.v[i] = cf + (f.v[i] - cf) * 0.8f;
				SortirM(corps, f.v[i], 0.001f, 0.03f);
			}
			// (25/12, planche modele3 : eclairage bossele et reflet en taches ; criteres H9 et H10 ecrits avant) la
			// forme lissee (Taubin, 6 tours) puis ressortie du corps ; les directions des cheveux lissees plus bas (4
			// tours). La contre-epreuve « brut » garde la forme et les directions d'avant.
			const bool brut = MutationM("brut");
			NkVector<uint32> debutV, voisinsV;
			Voisinage(f, debutV, voisinsV);
			if (!brut) {
				Taubin(f, debutV, voisinsV, 6u);
				for (usize i = 0u; i < f.v.Size(); ++i)
					SortirM(corps, f.v[i], 0.001f, 0.03f);
			}
			// les normales : la somme des normales des triangles
			NkVector<NkCsV3> nrm;
			nrm.Resize(f.v.Size());
			for (usize t = 0u; t + 2u < f.t.Size(); t += 3u) {
				const NkCsV3 a = f.v[f.t[t]], b = f.v[f.t[t + 1u]], c = f.v[f.t[t + 2u]];
				const NkCsV3 n = NkCsCross(b - a, c - a);
				nrm[f.t[t]] += n;
				nrm[f.t[t + 1u]] += n;
				nrm[f.t[t + 2u]] += n;
			}
			// la direction des cheveux : celle du point de meche le plus proche (grille de 1 cm)
			const float32 hc = 0.01f;
			const NkCsV3 og = bmin - NkCsV3(0.05f, 0.05f, 0.05f);
			const int32 gx = (int32)((bmax.x - og.x + 0.05f) / hc) + 1, gy = (int32)((bmax.y - og.y + 0.05f) / hc) + 1,
						gz = (int32)((bmax.z - og.z + 0.05f) / hc) + 1;
			auto G = [gx, gy](int32 i, int32 j, int32 k) {
				// Corps de la fonction locale.
				return ((usize)k * gy + j) * gx + i;
			};
			NkVector<uint32> debutG, listeG;
			debutG.Resize((usize)gx * gy * gz + 1u, 0u);
			NkVector<uint32> caseDe, mecheDe;
			caseDe.Resize(ml.p, 0xFFFFFFFFu);
			mecheDe.Resize(ml.p, 0u);
			for (uint32 i = 0u; i < ml.n; ++i)
				for (uint32 k = 0u; k < ml.nb[i]; ++k)
					mecheDe[(usize)ml.debut[i] + k] = i;
			for (uint32 i = 0u; i < ml.n; ++i)
				for (uint32 k = 1u; k < ml.nb[i]; k += 2u) {
					const usize p = (usize)ml.debut[i] + k;
					const NkCsV3 q = PointM(ml, p) - og;
					const int32 a = (int32)(q.x / hc), b = (int32)(q.y / hc), c = (int32)(q.z / hc);
					if (a < 0 || b < 0 || c < 0 || a >= gx || b >= gy || c >= gz)
						continue;
					caseDe[p] = (uint32)G(a, b, c);
					debutG[caseDe[p] + 1u]++;
				}
			for (usize c = 1u; c < debutG.Size(); ++c)
				debutG[c] += debutG[c - 1u];
			listeG.Resize(debutG[debutG.Size() - 1u]);
			{
				NkVector<uint32> pos = debutG;
				for (usize p = 0u; p < (usize)ml.p; ++p)
					if (caseDe[p] != 0xFFFFFFFFu)
						listeG[pos[caseDe[p]]++] = (uint32)p;
			}
			const bool hasard = MutationM("reflet");
			uint64 graine = 0x9E3779B97F4A7C15ull;
			NkVector<NkCsV3> tan;
			tan.Resize(f.v.Size());
			for (usize v = 0u; v < f.v.Size(); ++v) {
				if (hasard) {
					float32 r[3];
					for (uint32 q = 0u; q < 3u; ++q) {
						graine = graine * 6364136223846793005ull + 1442695040888963407ull;
						r[q] = (float32)((graine >> 40) & 0xFFFFFFull) / 16777216.f - 0.5f;
					}
					tan[v] = NkCsNorme(NkCsV3(r[0], r[1], r[2]), NkCsV3(0.f, -1.f, 0.f));
					continue;
				}
				const NkCsV3 q = f.v[v] - og;
				const int32 a = (int32)(q.x / hc), b = (int32)(q.y / hc), c = (int32)(q.z / hc);
				float32 meilleur = 3.4e38f;
				usize pm = 0u;
				for (int32 r = 1; r <= 3 && meilleur > (float32)((r - 1) * (r - 1)) * hc * hc; ++r)
					for (int32 dc = -r; dc <= r; ++dc)
						for (int32 db = -r; db <= r; ++db)
							for (int32 da = -r; da <= r; ++da) {
								const int32 x = a + da, y = b + db, z = c + dc;
								if (x < 0 || y < 0 || z < 0 || x >= gx || y >= gy || z >= gz)
									continue;
								const usize g = G(x, y, z);
								for (uint32 e = debutG[g]; e < debutG[g + 1u]; ++e) {
									const NkCsV3 d = PointM(ml, listeG[e]) - f.v[v];
									const float32 d2 = NkCsDot(d, d);
									if (d2 < meilleur) {
										meilleur = d2;
										pm = listeG[e];
									}
								}
							}
				// (25/12, planche modele1 : reflet en taches sur la bouclee) la moyenne des cordes des points de meches
				// a moins de 1 cm, et non la direction d'un seul point de boucle. Ligne d'avant : tan[v] =
				// NkCsNorme(PointM(ml, pm) - PointM(ml, pm - 1u)) ;
				NkCsV3 somme;
				for (int32 dc = -1; dc <= 1 && meilleur < 3.4e38f; ++dc)
					for (int32 db = -1; db <= 1; ++db)
						for (int32 da = -1; da <= 1; ++da) {
							const int32 x = a + da, y = b + db, z = c + dc;
							if (x < 0 || y < 0 || z < 0 || x >= gx || y >= gy || z >= gz)
								continue;
							const usize g = G(x, y, z);
							for (uint32 e = debutG[g]; e < debutG[g + 1u]; ++e) {
								const NkCsV3 d = PointM(ml, listeG[e]) - f.v[v];
								if (NkCsDot(d, d) <= hc * hc)
									somme += Corde(ml, mecheDe, listeG[e], demiCorde);
							}
						}
				if (NkCsLong(somme) < 1e-9f && meilleur < 3.4e38f)
					somme = Corde(ml, mecheDe, pm, demiCorde);
				tan[v] = NkCsNorme(somme, NkCsV3(0.f, -1.f, 0.f));
			}
			if (!brut)
				LisserTangentes(tan, debutV, voisinsV, 4u);

			// ---- (25/12) les uv : la coque en cylindre dans u [0 ; 0,5), les tubes en bandes dans [0,5 ; 1]
			// ---------- (25/12 vers 23h10, planche modele6 : une couture verticale au dos et des rayures sur le
			// dessus) v n'est plus la hauteur, ecrasee sur le dessus du crane, mais la longueur d'arc depuis le sommet
			// : sur une sphere de rayon RAYON_CALOTTE au-dessus de ys, puis la hauteur en dessous (continue en ys) ; u
			// (l'azimut) tient dans [0,005 ; 0,455] et les triangles qui enjambent la couture du dos recoivent des
			// sommets dedoubles, u + 0,45 (bornes a 0,495). Lignes d'avant : w = (y - ymin) / hy ; u range dans [0,005
			// ; 0,495], sans dedoublement. (26/12) le calcul est deplace dans UvCalotte (plus haut), partage avec le
			// voile ; rien n'y change
			const bool uvNulles = MutationM("uv");
			// (27/12) les ailettes, tirees du coeur avant la couture de ses uv (chaque arete une fois)
			Forme ail;
			NkVector<NkCsV3> nrmA, tanA;
			NkVector<float32> uvsA;
			// (27/12 03h05) les ailettes tournees vers le cuir retournees, le crane centre comme la contre-epreuve
			// « poussee » (9 cm sous le sommet du corps) ; « ailettes_interieures » les garde. Ligne d'avant :
			//   FaireAilettes(f, nrm, ecartAilettes, debutV, voisinsV, A_AILETTES, ail, nrmA, tanA, uvsA);
			if (avecAilettes)
				FaireAilettes(f, nrm, ecartAilettes, debutV, voisinsV, A_AILETTES, ail, nrmA, tanA, uvsA,
							  NkCsV3(centre.x, ys, centre.z), !MutationM("ailettes_interieures"));
			NkVector<float32> uvs;
			UvCalotte(f, nrm, tan, uvs, centre, ys);
			if (tubesFaits) {
				const uint32 dec = (uint32)f.v.Size();
				for (usize v = 0u; v < tubes.v.Size(); ++v) {
					NkCsV3 q = tubes.v[v];
					SortirM(corps, q, 0.001f, 0.03f);
					f.v.PushBack(q);
					nrm.PushBack(tubes.n[v]);
					tan.PushBack(tubes.t[v]);
					uvs.PushBack(tubes.uv[2u * v]);
					uvs.PushBack(tubes.uv[2u * v + 1u]);
				}
				for (usize t = 0u; t < tubes.tri.Size(); ++t)
					f.t.PushBack(dec + tubes.tri[t]);
			}
			if (uvNulles)
				for (usize q = 0u; q < uvs.Size(); ++q)
					uvs[q] = 0.f;
			// la contre-epreuve « trouee » (H13 a) : un triangle sur 20 retire
			if (MutationM("trouee")) {
				NkVector<uint32> garde;
				for (usize t = 0u; t + 2u < f.t.Size(); t += 3u)
					if ((t / 3u) % 20u != 0u)
						for (uint32 q = 0u; q < 3u; ++q)
							garde.PushBack(f.t[t + q]);
				f.t = garde;
			}

			// ---- l'OBJ et les particules ----------------------------------------------------------------------------
			char base[512];
			{
				usize l = 0u;
				while (sortie[l] && l + 1u < sizeof(base)) {
					base[l] = sortie[l];
					++l;
				}
				base[l] = 0;
				if (l > 4u && base[l - 4u] == '.')
					base[l - 4u] = 0;
			}
			char cheminPart[600];
			NkSnprintf(cheminPart, sizeof(cheminPart), "%s_particules.nkmeches", base);
			const uint32 nt = (uint32)(f.t.Size() / 3u);
			// (26/12) le cout compte aussi les triangles du voile (« <base>_voile.obj »)
			// (27/12) la crepue a ailettes n'ecrit pas son voile ; ses ailettes comptent. Lignes d'avant :
			//   const uint32 ntVoile = avecVoile ? (uint32)(voile.t.Size() / 3u) : 0u;
			//   const float32 cout = (float32)(nt + ntVoile) + 2.f * (float32)segments;
			const uint32 ntVoile = avecVoile && !coeurAilettes ? (uint32)(voile.t.Size() / 3u) : 0u;
			const uint32 ntAilettes = (uint32)(ail.t.Size() / 3u);
			const float32 cout = (float32)(nt + ntVoile + ntAilettes) + 2.f * (float32)segments;
			NkVector<char> o;
			char l[200];
			// (27/12) et les triangles des ailettes, s'il y en a (sans ailettes, la ligne d'avant, au bit)
			if (ntAilettes > 0u)
				NkSnprintf(l, sizeof(l),
						   "# NKCsCreateur --modeler : %u triangles (pas %.4f m), %u au voile, %u aux ailettes, %u "
						   "particules (%u "
						   "segments), cout %.0f pour un budget de %.0f (1,5 x 600 cartes)\n",
						   nt, (float64)h, ntVoile, ntAilettes, (uint32)part.nbPoints.Size(), segments, (float64)cout,
						   (float64)BUDGET);
			else
				NkSnprintf(l, sizeof(l),
						   "# NKCsCreateur --modeler : %u triangles (pas %.4f m), %u au voile, %u particules (%u "
						   "segments), cout "
						   "%.0f pour un budget de %.0f (1,5 x 600 cartes)\n",
						   nt, (float64)h, ntVoile, (uint32)part.nbPoints.Size(), segments, (float64)cout,
						   (float64)BUDGET);
			Texte(o, l);
			// (27/12 03h15, H24) la crepue (son coeur a ailettes) ecrivait l'histogramme de ses spires ; 03h40 : NON
			// RETENU (voir HistogrammeSpires), la forme de la crepue reste au bit. Code essaye :
			//   if (coeurAilettes) {
			//       float32 hs[16];
			//       HistogrammeSpires(ml, NkCsV3(centre.x, ys, centre.z), hs);
			//       NkSnprintf(l, sizeof(l), "# spires %.4f ... %.4f\n", (16 reels hs[0] a hs[15]));
			//       Texte(o, l);
			//   }
			for (usize v = 0u; v < f.v.Size(); ++v) {
				NkSnprintf(l, sizeof(l), "v %.6f %.6f %.6f\n# t %.5f %.5f %.5f\n", (float64)f.v[v].x, (float64)f.v[v].y,
						   (float64)f.v[v].z, (float64)tan[v].x, (float64)tan[v].y, (float64)tan[v].z);
				Texte(o, l);
			}
			// (25/12) les uv viennent du tableau uvs (coque dans [0 ; 0,5), tubes dans [0,5 ; 1]) ; l'ancien calcul en
			// ligne (u = atan2/(2 pi) + 0,5, w = (y - ymin)/hy) est maintenant fait plus haut (u sur 0,45 et la couture
			// dedoublee, v en longueur d'arc depuis le sommet).
			for (usize v = 0u; v < f.v.Size(); ++v) {
				NkSnprintf(l, sizeof(l), "vt %.6f %.6f\n", (float64)uvs[2u * v], (float64)uvs[2u * v + 1u]);
				Texte(o, l);
			}
			for (usize v = 0u; v < f.v.Size(); ++v) {
				const NkCsV3 n = NkCsNorme(nrm[v], NkCsV3(0.f, 1.f, 0.f));
				NkSnprintf(l, sizeof(l), "vn %.5f %.5f %.5f\n", (float64)n.x, (float64)n.y, (float64)n.z);
				Texte(o, l);
			}
			for (usize t = 0u; t + 2u < f.t.Size(); t += 3u) {
				const uint32 a = f.t[t] + 1u, b = f.t[t + 1u] + 1u, c = f.t[t + 2u] + 1u;
				NkSnprintf(l, sizeof(l), "f %u/%u/%u %u/%u/%u %u/%u/%u\n", a, a, a, b, b, b, c, c, c);
				Texte(o, l);
			}
			bool ok = false;
			{
				NkFile fo(sortie, NkFileMode::NK_FileMode_Write_Binary);
				if (fo.IsOpen()) {
					ok = fo.Write(o.Data(), o.Size()) == o.Size();
					fo.Close();
				}
			}
			ok = ok && NkCsEcrireMeches(cheminPart, part);
			if (!ok) {
				NkPrintfOutput("[modeler] ECHEC : %s ou %s non ecrit\n", sortie, cheminPart);
				return 2;
			}
			// ---- (25/12) l'atlas : les meches elles-memes cuites dans les uv (sens, nattes, frisure)
			// --------------------- La contre-epreuve « sans_texture » (H12) ne l'ecrit pas, et efface un atlas d'un
			// passage precedent. (25/12, 22h29) et la carte des directions des memes meches, « <base>_direction.ppm » :
			// chez les cheveux sombres l'albedo est sous 1/255, ce qu'on voit est le reflet de chaque meche, qui suit
			// sa direction ; la contre-epreuve « sans_direction » (H12) ecrit un fichier vide.
			char cheminAtlas[600], cheminDir[600];
			NkSnprintf(cheminAtlas, sizeof(cheminAtlas), "%s_atlas.ppm", base);
			NkSnprintf(cheminDir, sizeof(cheminDir), "%s_direction.ppm", base);
			const uint32 A = 1024u;
			NkVector<uint8> rgb, dirs;
			// (26/12, garde H19) la contre-epreuve « scintille » ne lisse pas non plus les directions de la forme ;
			// (26/12 18h, essais des plaques, H18) NK_CS_MODELE_ESSAI « forme_brute » ou « brute_et_lobe » non plus
			// (26/12 vers 20h, decision du coordinateur : NK_CS_MODELE_ESSAI retire, les essais ecartes en commentaire)
			// Lignes d'avant :
			//   const char *essai = env::GetEnvVar("NK_CS_MODELE_ESSAI");
			//   const bool formeBrute = EssaiMotM(essai, "forme_brute") || EssaiMotM(essai, "brute_et_lobe");
			// (26/12, essai « forme_alpha » : la forme opaque cachait la raie et le cuir chevelu ou les meches sont
			// clairsemees, et finissait d'un bord dur sous les pointes) l'opacite de la forme, cuite comme la
			// couverture du voile (1 - exp(-tau)) de toutes les meches, dans « <base>_opacite.pgm » (26/12 vers 20h,
			// decision du coordinateur : OUI, forme_alpha devient le DEFAUT) la contre-epreuve « opaque » ecrit une
			// opacite vide (la forme opaque d'avant). Ligne d'avant :
			//   const bool formeAlpha = EssaiMotM(essai, "forme_alpha");
			// (26/12 vers 20h25, essais6 et essais9 : H19 des nattes collees de face 1,3 sans l'opacite, 3,5 avec, 2,4
			// avec des tubes opaques) pas d'opacite pour les coiffures a nattes : leur coque, vue de face en incidence
			// rasante sur le dessus du crane, ou les rangs alternent tresse et cuir chevelu, scintille (minification
			// sans prefiltrage) ; elle reste opaque, comme avant. Ligne d'avant :
			//   const bool formeAlpha = !MutationM("opaque");
			// (26/12 vers 20h45, ecrit avant le rejeu) la contre-epreuve « nattes_opacite » redonne l'opacite aux
			// nattes (H19 des nattes collees doit rougir). Ligne d'avant :
			//   const bool formeAlpha = !MutationM("opaque") && nattesCoiffure == 0u;
			const bool formeAlpha = !MutationM("opaque") && (nattesCoiffure == 0u || MutationM("nattes_opacite"));
			NkVector<uint8> opaciteF;
			// (vers 20h) ligne d'avant, avec l'essai « forme_brute » :
			//   NkCsCuireAtlas(ml, f.v, f.t, uvs, A, rgb, MutationM("sans_direction") ? nullptr : &dirs, nullptr,
			//                  formeAlpha ? &opaciteF : nullptr, !MutationM("scintille") && !formeBrute);
			// (27/12, ordre du coordinateur : le grain des directions de la crepue a l'echelle du MONDE) la fenetre du
			// lissage et de la coherence des directions de la crepue fait FENETRE_DIRECTIONS_CREPUE dans le monde (ses
			// demi-largeurs en texels tirees rangee par rangee de la taille d'un texel, voir NkCsCuireAtlas) au lieu de
			// 5 x 5 texels (~10 mm en u x 1,5 mm en v sur sa calotte : des trainees horizontales). Essais
			// (homme_africain, H25 ecrit apres les essais, avant ce code) : 2 mm (H19 de profil 1,27), 3 mm (retenu :
			// plus de trainees, grain frise ; H17 0,58/0,63/0,58 -> 0,67/0,74/0,71, et VERT sur femme_asiatique et
			// rond_gras), 4 et 6 mm (plus unis). La contre-epreuve « fenetre_texels » garde les 5 x 5 texels (H25 doit
			// rougir).
			constexpr float32 FENETRE_DIRECTIONS_CREPUE = 0.003f;
			const float32 fenetreDirections = crepus && !MutationM("fenetre_texels") ? FENETRE_DIRECTIONS_CREPUE : 0.f;
			// (27/12, ordre du coordinateur : des nappes separees dans l'atlas) ESSAI NON RETENU : la nappe du coeur
			// tournee vers le cuir (memes uv que la nappe exterieure) ne cuit plus de direction (NkCsCuireAtlas,
			// `triExclus`). Essai 1 (le point n'etait pas cuit du tout) : coque marbree de veines claires, ecarte.
			// Essai 2 (direction seule) : plus clair, H24 VERT sur homme_africain et femme_asiatique, H13 vert ; mais
			// l'interieur de profil plus uni : H17 de profil 0,74 -> 0,52 (homme_africain), 0,73 -> 0,62
			// (femme_asiatique) apres la fenetre de 3 mm ; la regle du coordinateur (H17 ne recule pas) l'ecarte. Code
			// essaye :
			//   NkVector<uint8> triInterieurs;
			//   const NkCsV3 cc(centre.x, ys, centre.z);
			//   triInterieurs.Resize(f.t.Size() / 3u, 0u);
			//   for (usize t = 0u; t + 2u < f.t.Size(); t += 3u) {
			//       const NkCsV3 a = f.v[f.t[t]], b = f.v[f.t[t + 1u]], c = f.v[f.t[t + 2u]];
			//       const NkCsV3 m = (a + b + c) * (1.f / 3.f);
			//       triInterieurs[t / 3u] = NkCsDot(NkCsCross(b - a, c - a), m - cc) < 0.f ? 1u : 0u;
			//   }
			//   (et &triInterieurs en dernier argument de NkCsCuireAtlas, pour la crepue)
			if (!MutationM("sans_texture") && !uvNulles)
				// (27/12 01h00) la couverture cuite en aire ; « couverture_texel » garde l'ancien compte (dernier
				// argument ; depuis la fenetre dans le monde, c'est l'argument couvertureTexel, avant
				// fenetreDirections) (27/12, la fenetre dans le monde) appel d'avant :
				//   NkCsCuireAtlas(ml, f.v, f.t, uvs, A, rgb, MutationM("sans_direction") ? nullptr : &dirs, nullptr,
				//                  formeAlpha ? &opaciteF : nullptr, !MutationM("scintille"), true);
				NkCsCuireAtlas(ml, f.v, f.t, uvs, A, rgb, MutationM("sans_direction") ? nullptr : &dirs, nullptr,
							   formeAlpha ? &opaciteF : nullptr, !MutationM("scintille"), true, fenetreDirections);
			// (27/12 01h05, ordre du coordinateur : le banc complet d'abord sur sa seule decision) EN ATTENTE :
			// l'ancien compte (true) reste le defaut tant que la couverture en aire n'est pas jugee ; dernier argument
			// a reprendre :
			//   MutationM("couverture_texel")
			// (26/12 vers 20h, precision ecrite avant le rejeu) la contre-epreuve « sans_detail » (H12) floute aussi
			// l'opacite de la forme, comme la couverture du voile : ses trous de meches sont du detail
			if (MutationM("sans_detail"))
				FlouBoite(opaciteF, A, 15);
			// (vers 20h) l'opacite est toujours ecrite (vide sous « opaque », « sans_texture » ou « uv ») : un fichier
			// d'un passage precedent ne reste pas. Ligne d'avant : if (formeAlpha) {
			{
				// (19h30) la couture du dos. (26/12 vers 19h50) RETIRE : NkCsCuireAtlas fusionne maintenant les deux
				// cotes de la couture et cuit les traits qui la franchissent ; le maximum sur 6 texels laissait des
				// rayures (planche_essai5, plaque claire au bas du dos de la bouclee). Appel d'avant :
				//   OpaciteCouture(opaciteF, A);
				char cheminOp[600];
				NkSnprintf(cheminOp, sizeof(cheminOp), "%s_opacite.pgm", base);
				if (!EcrirePgm(cheminOp, A, opaciteF)) {
					NkPrintfOutput("[modeler] ECHEC : %s non ecrit\n", cheminOp);
					return 2;
				}
			}
			const bool sansDetail = MutationM("sans_detail"); // (26/12) contre-epreuve de H12, remplace sans_direction
			if (sansDetail) {
				MoyenneAtlas(rgb);
				dirs.Clear();
			}
			if (!EcrirePpm(cheminAtlas, A, rgb) || !EcrirePpm(cheminDir, A, dirs)) {
				NkPrintfOutput("[modeler] ECHEC : %s ou %s non ecrit\n", cheminAtlas, cheminDir);
				return 2;
			}
			// ---- (26/12, decision du coordinateur) le voile : une seconde coque, semi-transparente, autour des meches
			// clairsemees du dehors (bord vaporeux, et le gris des meches que l'on voit a travers). Ses quatre fichiers
			// : « <base>_voile.obj », son atlas, ses directions et sa couverture (« _voile_alpha.pgm »), cuits des
			// seuls points de meches hors de la forme ; vides sans voile (nattes, contre-epreuve « sans_voile »).
			char cheminVoile[600], cheminVAtlas[600], cheminVDir[600], cheminVAlpha[600];
			NkSnprintf(cheminVoile, sizeof(cheminVoile), "%s_voile.obj", base);
			NkSnprintf(cheminVAtlas, sizeof(cheminVAtlas), "%s_voile_atlas.ppm", base);
			NkSnprintf(cheminVDir, sizeof(cheminVDir), "%s_voile_direction.ppm", base);
			NkSnprintf(cheminVAlpha, sizeof(cheminVAlpha), "%s_voile_alpha.pgm", base);
			NkVector<uint8> rgbV, dirsV, alphaV;
			NkVector<NkCsV3> nrmV, tanV;
			NkVector<float32> uvsV;
			Forme voileEcrit;
			if (ntVoile > 0u) {
				// (26/12, banc_modele11 : quatre contre-epreuves aveugles, le voile restant intact) les contre-epreuves
				// de la forme agissent aussi sur le voile : « retrecie » le retrecit (H1 voit forme et voile), « brut »
				// ne le lisse pas, « sans_texture » et « uv » ne le cuisent pas (il n'est alors pas peint), «
				// sans_direction » le cuit sans directions
				for (usize i = 0u; i < voile.v.Size(); ++i) {
					if (retrecie)
						voile.v[i] = cf + (voile.v[i] - cf) * 0.8f;
					SortirM(corps, voile.v[i], 0.001f, 0.03f);
				}
				NkVector<uint32> debutVV, voisinsVV;
				Voisinage(voile, debutVV, voisinsVV);
				if (!brut) {
					Taubin(voile, debutVV, voisinsVV, 6u);
					for (usize i = 0u; i < voile.v.Size(); ++i)
						SortirM(corps, voile.v[i], 0.001f, 0.03f);
				}
				nrmV.Resize(voile.v.Size());
				for (usize t = 0u; t + 2u < voile.t.Size(); t += 3u) {
					const NkCsV3 a = voile.v[voile.t[t]], b = voile.v[voile.t[t + 1u]], c = voile.v[voile.t[t + 2u]];
					const NkCsV3 n = NkCsCross(b - a, c - a);
					nrmV[voile.t[t]] += n;
					nrmV[voile.t[t + 1u]] += n;
					nrmV[voile.t[t + 2u]] += n;
				}
				// les directions des sommets ne servent que la ou aucune meche n'est cuite, et la la couverture est
				// nulle
				tanV.Resize(voile.v.Size(), NkCsV3(0.f, -1.f, 0.f));
				UvCalotte(voile, nrmV, tanV, uvsV, centre, ys);
				if (!MutationM("sans_texture") && !uvNulles)
					// (26/12, decision du coordinateur, garde H19 ecrite avant) le voile ne lisse plus ses directions :
					// chaque texel garde la direction de sa meche. Appel d'avant (lissage 5 x 5) :
					//   NkCsCuireAtlas(ml, voile.v, voile.t, uvsV, A, rgbV, MutationM("sans_direction") ? nullptr :
					//   &dirsV,
					//                  &dehors, &alphaV);
					// (26/12 vers 18h) l'essai « voile_lisse » redonne le lissage d'avant, pour comparer H19
					// (26/12 vers 20h, NK_CS_MODELE_ESSAI retire) l'essai « voile_lisse » ecarte ; dernier argument
					// d'avant :
					//   EssaiMotM(essai, "voile_lisse")
					NkCsCuireAtlas(ml, voile.v, voile.t, uvsV, A, rgbV, MutationM("sans_direction") ? nullptr : &dirsV,
								   &dehors, &alphaV, false, true); // (27/12 01h05) EN ATTENTE, comme pour la forme
				// dernier argument a reprendre : MutationM("couverture_texel")
				if (sansDetail) {
					MoyenneAtlas(rgbV);
					dirsV.Clear();
					FlouBoite(alphaV, A, 15);
				}
				voileEcrit = voile;
			}
			uint32 nbDehors = 0u;
			for (usize p = 0u; p < dehors.Size(); ++p)
				nbDehors += dehors[p];
			char enteteV[240];
			NkSnprintf(
				enteteV, sizeof(enteteV),
				"# NKCsCreateur --modeler : le voile de %s, %u triangles (pas %.4f m, seuil %.2f), %u points de meches "
				"hors de la forme sur %u\n",
				sortie, ntVoile, (float64)(PAS_VOILE * h), (float64)SEUIL_VOILE, nbDehors, ml.p);
			if (!EcrireCoque(cheminVoile, ntVoile > 0u ? enteteV : "", voileEcrit, tanV, uvsV, nrmV) ||
				!EcrirePpm(cheminVAtlas, A, rgbV) || !EcrirePpm(cheminVDir, A, dirsV) ||
				!EcrirePgm(cheminVAlpha, A, alphaV)) {
				NkPrintfOutput("[modeler] ECHEC : le voile %s non ecrit\n", cheminVoile);
				return 2;
			}
			// ---- (27/12, decision du coordinateur) les AILETTES de la crepue (voir FaireAilettes) : une sous-partie a
			// part, avec sa propre matiere, « <base>_ailettes.obj », « _ailettes_atlas.ppm », « _ailettes_alpha.pgm » ;
			// vides sans ailettes (les autres coiffures, et « sans_ailettes »), pour qu'aucun fichier d'une course
			// d'avant ne reste. LE MOTEUR DE JEU DOIT APPLIQUER LEUR FONDU : couverture x clamp((n.v - 0,85) / 0,15, 0,
			// 1).
			char cheminAil[600], cheminAAtlas[600], cheminAAlpha[600];
			NkSnprintf(cheminAil, sizeof(cheminAil), "%s_ailettes.obj", base);
			NkSnprintf(cheminAAtlas, sizeof(cheminAAtlas), "%s_ailettes_atlas.ppm", base);
			NkSnprintf(cheminAAlpha, sizeof(cheminAAlpha), "%s_ailettes_alpha.pgm", base);
			NkVector<uint8> rgbA, alphaA;
			if (ntAilettes > 0u) {
				// la couleur des touffes : la moyenne des meches (lineaire), en sRGB
				float32 moy[3] = {0.f, 0.f, 0.f};
				for (uint32 i = 0u; i < ml.n; ++i)
					for (uint32 k = 0u; k < 3u; ++k)
						moy[k] += ml.attr[4u * (usize)i + 1u + k] / (float32)ml.n;
				uint8 couleur[3];
				for (uint32 k = 0u; k < 3u; ++k) {
					const float32 c = moy[k] < 0.f ? 0.f : (moy[k] > 1.f ? 1.f : moy[k]);
					const float32 s = c <= 0.0031308f ? 12.92f * c : 1.055f * math::NkPow(c, 1.f / 2.4f) - 0.055f;
					couleur[k] = (uint8)(255.f * s + 0.5f);
				}
				TuileAilettes(A_AILETTES, couleur, rgbA, alphaA);
				// la contre-epreuve « sans_detail » (H12) : la tuile floutee, comme la couverture du voile
				if (sansDetail)
					FlouBoite(alphaA, A_AILETTES, 15);
			}
			char enteteA[400];
			NkSnprintf(
				enteteA, sizeof(enteteA),
				"# NKCsCreateur --modeler : les ailettes de %s, %u triangles (pied %.2f, haut %.2f de l'ecart voile - "
				"coeur)\n# FONDU OBLIGATOIRE : couverture x clamp((n.v - 0.85) / 0.15, 0, 1), n la normale de "
				"l'ailette, "
				"les deux faces ; sans ce fondu, ignorer ce fichier\no ailettes\nusemtl NkCsAilettes_fondu\n",
				sortie, ntAilettes, (float64)PIED_AILETTE, (float64)HAUT_AILETTE);
			if (!EcrireCoque(cheminAil, ntAilettes > 0u ? enteteA : "", ail, tanA, uvsA, nrmA) ||
				!EcrirePpm(cheminAAtlas, A_AILETTES, rgbA) || !EcrirePgm(cheminAAlpha, A_AILETTES, alphaA)) {
				NkPrintfOutput("[modeler] ECHEC : les ailettes %s non ecrites\n", cheminAil);
				return 2;
			}
			NkPrintfOutput(
				"[modeler] %s : %u sommets, %u triangles (pas %.1f mm), %u au voile ; %u particules sur %u meches, "
				"%u segments ; cout %.0f pour un budget de %.0f%s\n",
				sortie, (uint32)f.v.Size(), nt, (float64)(h * 1000.f), ntVoile, (uint32)part.nbPoints.Size(), ml.n,
				segments, (float64)cout, (float64)BUDGET, env::GetEnvVar("NK_CS_MODELE_MUTATION") ? " (MUTATION)" : "");
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
