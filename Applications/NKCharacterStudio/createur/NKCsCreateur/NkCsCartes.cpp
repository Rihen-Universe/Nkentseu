// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsCartes.cpp
 * @brief Les cheveux en cartes tirees des meches (lot 2 du createur, 25/12/2026) : la methode est decrite dans
 * NkCsCartes.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsCartes.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsMeches.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr uint32 S = 24u; ///< echantillons le long d'une carte (et d'une meche reechantillonnee)
			/// reels du descripteur d'une meche : quatre points, et (25/12, lot 3) la longueur de son trajet. Sur les
			/// nattes collees, des meches de longueurs tres differentes (entrees tot ou tard dans la natte) tombaient
			/// dans la meme carte : leur moyenne, prise a la meme fraction de longueur, raccourcissait la ligne du
			/// milieu (C4 0,89, banc_nattes3). Avant : 12 (les quatre points seuls).
			constexpr uint32 D = 13u;
			constexpr uint32 ATLAS = 4096u;			///< cote de l'atlas (pixels)
			constexpr uint32 TRACEES = 24u;			///< meches tracees au plus dans la tuile d'une carte (voir l'atlas)
			constexpr uint32 MIN_MEMBRES = 8u;		///< un groupe plus petit est dissous dans les groupes voisins
			constexpr uint32 ITERATIONS = 8u;		///< iterations des k-moyennes (nombre fixe : meme resultat au bit)
			constexpr uint32 ENTRAINEMENT = 12000u; ///< meches au plus pour placer les centres (toutes sont rangees)
			constexpr float32 MARGE = 0.001f;		///< distance a la peau d'un sommet repousse (metres)
			constexpr float32 DEMI_MIN = 0.0015f;	///< demi-largeur minimale d'une carte (metres)

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// La contre-epreuve demandee par NK_CS_CARTES_MUTATION (voir criteres_cartes.json).
			bool Mutation(const char *nom) {
				return Egal(env::GetEnvVar("NK_CS_CARTES_MUTATION"), nom);
			}

			uint32 LireEntier(const char *s, uint32 defaut) {
				if (!s || !*s)
					return defaut;
				uint32 v = 0u;
				for (; *s >= '0' && *s <= '9'; ++s)
					v = v * 10u + (uint32)(*s - '0');
				return v > 0u ? v : defaut;
			}

			float32 Borner(float32 v, float32 a, float32 b) {
				return v < a ? a : (v > b ? b : v);
			}

			uint8 VersSrgb(float32 c) {
				c = Borner(c, 0.f, 1.f);
				const float32 s = c <= 0.0031308f ? 12.92f * c : 1.055f * math::NkPow(c, 1.f / 2.4f) - 0.055f;
				return (uint8)(s * 255.f + 0.5f);
			}

			NkCsV3 Point(const float32 *p, uint32 k) {
				return NkCsV3(p[3u * k], p[3u * k + 1u], p[3u * k + 2u]);
			}

			/// Les S points d'une polyligne de `n` points a pas d'arc regulier, du debut (t = 0) a la fraction `tmax`
			/// de sa longueur. Renvoie sa longueur d'arc (0 pour un seul point : les S points sont ce point).
			float32 ReechantillonnerPoints(const float32 *p, uint32 n, float32 tmax, NkCsV3 *out) {
				float32 L = 0.f;
				for (uint32 k = 1u; k < n; ++k)
					L += NkCsLong(Point(p, k) - Point(p, k - 1u));
				if (n < 2u || L <= 0.f) {
					const NkCsV3 r = n > 0u ? Point(p, 0u) : NkCsV3();
					for (uint32 j = 0u; j < S; ++j)
						out[j] = r;
					return 0.f;
				}
				uint32 k = 1u;
				float32 s0 = 0.f; // l'arc au point k - 1
				float32 seg = NkCsLong(Point(p, 1u) - Point(p, 0u));
				for (uint32 j = 0u; j < S; ++j) {
					const float32 cible = L * tmax * (float32)j / (float32)(S - 1u);
					while (k < n - 1u && s0 + seg < cible) {
						s0 += seg;
						++k;
						seg = NkCsLong(Point(p, k) - Point(p, k - 1u));
					}
					const float32 a = seg > 0.f ? Borner((cible - s0) / seg, 0.f, 1.f) : 0.f;
					out[j] = Point(p, k - 1u) + (Point(p, k) - Point(p, k - 1u)) * a;
				}
				return L;
			}

			/// (25/12) La polyligne lissee par une moyenne glissante de `fenetre` metres d'arc, tronquee aux deux
			/// bouts. Une fenetre d'une spire efface les boucles et garde le trajet : une carte ne suit pas une boucle
			/// de 2 a 12 mm, sa texture la porte (banc_cartes2 : la ligne du milieu, moyenne de meches presque en
			/// phase, gardait une part des boucles ; C4 rouge sur ondulee, mediane 1,28, et bouclee, 0,76 des cartes).
			/// `cumul` et `sortie` : tampons.
			void Lisser(const float32 *p, uint32 n, float32 fenetre, NkVector<float32> &cumul,
						NkVector<float32> &sortie) {
				cumul.Resize(n);
				sortie.Resize((usize)n * 3u);
				float32 s = 0.f;
				for (uint32 k = 0u; k < n; ++k) {
					if (k > 0u)
						s += NkCsLong(Point(p, k) - Point(p, k - 1u));
					cumul[k] = s;
				}
				// (25/12, banc_cartes3) la fenetre se resserre symetriquement aux deux bouts (demi-fenetre bornee par
				// l'arc qui reste de chaque cote) : la racine et la pointe restent en place. Tronquee d'un seul cote,
				// elle tirait les bouts vers le milieu : ondulee (spire de 11 cm sur 18 cm de meche), ligne du milieu a
				// 0,80 de la longueur. Les deux bornes de la fenetre ne font que croitre avec k : deux curseurs
				// suffisent.
				const float32 L = s;
				uint32 a = 0u, b = 0u; // les points [a, b) sont dans la fenetre du point k
				float32 sx = 0.f, sy = 0.f, sz = 0.f;
				for (uint32 k = 0u; k < n; ++k) {
					float32 h = 0.5f * fenetre;
					h = cumul[k] < h ? cumul[k] : h;
					h = L - cumul[k] < h ? L - cumul[k] : h;
					while (b < n && cumul[b] <= cumul[k] + h) {
						sx += p[3u * b];
						sy += p[3u * b + 1u];
						sz += p[3u * b + 2u];
						++b;
					}
					while (cumul[a] < cumul[k] - h) {
						sx -= p[3u * a];
						sy -= p[3u * a + 1u];
						sz -= p[3u * a + 2u];
						++a;
					}
					const float32 inv = 1.f / (float32)(b - a);
					sortie[3u * (usize)k] = sx * inv;
					sortie[3u * (usize)k + 1u] = sy * inv;
					sortie[3u * (usize)k + 2u] = sz * inv;
				}
			}

			/// Les S points de la meche `i` : `brut` sur la meche telle quelle, `out` sur la meche lissee sur `fenetre`
			/// metres d'arc (les memes si `fenetre` = 0). Renvoie la longueur d'arc de la meche BRUTE (l'atlas y place
			/// ses points).
			float32 Reechantillonner(const NkCsMechesLues &m, uint32 i, float32 tmax, float32 fenetre,
									 NkVector<float32> &cumul, NkVector<float32> &lisse, NkCsV3 *out, NkCsV3 *brut) {
				const uint32 n = m.nb[i];
				const float32 *p = m.pts.Data() + 3u * (usize)m.debut[i];
				const float32 L = ReechantillonnerPoints(p, n, tmax, brut);
				if (fenetre > 0.f && L > 0.f) {
					Lisser(p, n, fenetre, cumul, lisse);
					ReechantillonnerPoints(lisse.Data(), n, tmax, out);
				} else
					for (uint32 j = 0u; j < S; ++j)
						out[j] = brut[j];
				return L;
			}

			/// Le carre de la distance entre deux descripteurs (les `nq` premiers reels), arrete des qu'il depasse
			/// `borne`.
			float32 Ecart(const float32 *a, const float32 *b, float32 borne, uint32 nq = D) {
				float32 s = 0.f;
				for (uint32 q = 0u; q < nq; ++q) {
					const float32 d = a[q] - b[q];
					s += d * d;
					if (s > borne)
						return s;
				}
				return s;
			}

			/// Le centre actif le plus proche d'un descripteur (le premier en cas d'egalite).
			uint32 CentreProche(const float32 *f, const NkVector<float32> &centres, const NkVector<uint8> &actif) {
				uint32 meilleur = 0u;
				float32 b = 3.4e38f;
				const uint32 K = (uint32)actif.Size();
				for (uint32 c = 0u; c < K; ++c) {
					if (!actif[c])
						continue;
					const float32 e = Ecart(f, centres.Data() + (usize)D * c, b);
					if (e < b) {
						b = e;
						meilleur = c;
					}
				}
				return meilleur;
			}

			/// Range les `n` meches en groupes (k-moyennes sur les descripteurs) ; `groupe[i]` recoit le numero de la
			/// carte, de 0 au nombre rendu moins un. Les groupes de moins de MIN_MEMBRES meches sont dissous dans leurs
			/// voisins.
			uint32 Regrouper(const NkVector<float32> &desc, uint32 n, uint32 K, NkVector<uint32> &groupe) {
				// les meches d'entrainement : une sur `pas`, dans l'ordre du fichier
				const uint32 pas = n > ENTRAINEMENT ? (n + ENTRAINEMENT - 1u) / ENTRAINEMENT : 1u;
				NkVector<uint32> T;
				for (uint32 i = 0u; i < n; i += pas)
					T.PushBack(i);
				const uint32 nt = (uint32)T.Size();
				if (K > nt)
					K = nt;
				if (K == 0u)
					return 0u;
				NkVector<float32> centres;
				centres.Resize((usize)K * D, 0.f);
				// les graines : la meche dont la RACINE est la plus eloignee des graines deja posees (la premiere en
				// cas d'egalite). (25/12, banc_cartes1) Sur les quatre points, les graines allaient aux meches extremes
				// (pointes des bouclees) : bouclee, 185 groupes de moins de 8 meches dissous, 415 cartes pour 600. Les
				// racines couvrent le cuir chevelu sans valeur aberrante : les graines s'y repartissent.
				NkVector<float32> dmin;
				dmin.Resize(nt, 3.4e38f);
				uint32 choisi = 0u;
				for (uint32 c = 0u; c < K; ++c) {
					const float32 *f = desc.Data() + (usize)D * T[choisi];
					for (uint32 q = 0u; q < D; ++q)
						centres[(usize)D * c + q] = f[q];
					float32 loin = -1.f;
					for (uint32 t = 0u; t < nt; ++t) {
						const float32 e = Ecart(desc.Data() + (usize)D * T[t], f, dmin[t], 3u);
						if (e < dmin[t])
							dmin[t] = e;
						if (dmin[t] > loin) {
							loin = dmin[t];
							choisi = t;
						}
					}
				}
				// les iterations
				NkVector<uint8> actif;
				actif.Resize(K, (uint8)1);
				NkVector<float32> somme;
				NkVector<uint32> compte;
				for (uint32 it = 0u; it < ITERATIONS; ++it) {
					somme.Resize((usize)K * D);
					compte.Resize(K);
					for (usize q = 0u; q < somme.Size(); ++q)
						somme[q] = 0.f;
					for (uint32 c = 0u; c < K; ++c)
						compte[c] = 0u;
					for (uint32 t = 0u; t < nt; ++t) {
						const float32 *f = desc.Data() + (usize)D * T[t];
						const uint32 c = CentreProche(f, centres, actif);
						compte[c]++;
						for (uint32 q = 0u; q < D; ++q)
							somme[(usize)D * c + q] += f[q];
					}
					for (uint32 c = 0u; c < K; ++c)
						if (compte[c] > 0u)
							for (uint32 q = 0u; q < D; ++q)
								centres[(usize)D * c + q] = somme[(usize)D * c + q] / (float32)compte[c];
				}
				// toutes les meches, puis la dissolution des petits groupes (une passe)
				groupe.Resize(n);
				for (uint32 c = 0u; c < K; ++c)
					compte[c] = 0u;
				for (uint32 i = 0u; i < n; ++i) {
					groupe[i] = CentreProche(desc.Data() + (usize)D * i, centres, actif);
					compte[groupe[i]]++;
				}
				uint32 grands = 0u;
				for (uint32 c = 0u; c < K; ++c) {
					actif[c] = compte[c] >= MIN_MEMBRES ? (uint8)1 : (uint8)0;
					grands += actif[c];
				}
				if (grands == 0u)
					for (uint32 c = 0u; c < K; ++c)
						actif[c] = compte[c] > 0u ? (uint8)1 : (uint8)0;
				for (uint32 i = 0u; i < n; ++i)
					if (!actif[groupe[i]])
						groupe[i] = CentreProche(desc.Data() + (usize)D * i, centres, actif);
				// la numerotation sans trou, dans l'ordre des centres
				for (uint32 c = 0u; c < K; ++c)
					compte[c] = 0u;
				for (uint32 i = 0u; i < n; ++i)
					compte[groupe[i]]++;
				NkVector<uint32> numero;
				numero.Resize(K, 0u);
				uint32 nb = 0u;
				for (uint32 c = 0u; c < K; ++c)
					if (compte[c] > 0u)
						numero[c] = nb++;
				for (uint32 i = 0u; i < n; ++i)
					groupe[i] = numero[groupe[i]];
				return nb;
			}

			/// Le produit d'une covariance 3 x 3 symetrique (xx, xy, xz, yy, yz, zz) par un vecteur.
			NkCsV3 Produit(const float32 *c, const NkCsV3 &v) {
				return NkCsV3(c[0] * v.x + c[1] * v.y + c[2] * v.z, c[1] * v.x + c[3] * v.y + c[4] * v.z,
							  c[2] * v.x + c[4] * v.y + c[5] * v.z);
			}

			NkCsV3 Projeter(const NkCsV3 &v, const NkCsV3 &t) {
				return v - t * NkCsDot(v, t);
			}

			/// Repousse un sommet entre dans le corps (ou a moins de MARGE de sa peau) le long de la normale de la
			/// peau.
			bool Pousser(const NkCsMaillage &m, NkCsV3 &p) {
				bool bouge = false;
				for (uint32 n = 0u; n < 4u; ++n) {
					NkCsProche pr = m.PlusProche(p, 0.03f);
					// (25/12, banc_cartes1) un sommet a plus de 3 cm SOUS la peau n'etait pas vu (bouclee : -31,8 mm) :
					// sans peau a 3 cm, on cherche a 12 cm et on ne pousse que s'il est dedans
					if (!pr.trouve) {
						pr = m.PlusProche(p, 0.12f);
						if (!pr.trouve || pr.signe >= 0.f)
							return bouge;
					}
					if (pr.signe >= 0.f && pr.distance >= MARGE)
						return bouge;
					p += pr.normale * ((pr.signe < 0.f ? pr.distance : -pr.distance) + MARGE);
					bouge = true;
				}
				return bouge;
			}

			bool EcrireImage(const char *chemin, const char *entete, const uint8 *d, usize taille) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!f.IsOpen())
					return false;
				usize ne = 0u;
				while (entete[ne])
					++ne;
				const bool ok = f.Write(entete, ne) == ne && f.Write(d, taille) == taille;
				f.Close();
				return ok;
			}

			void Texte(NkVector<char> &o, const char *s) {
				while (*s)
					o.PushBack(*s++);
			}

		} // namespace

		int32 NkCsCartesCommande(const char *corpsChemin, const char *mechesChemin, const char *sortie,
								 const char *nombreTexte, const char *coiffureTexte) {
			NkCsMechesLues m;
			if (!NkCsLireMeches(mechesChemin, m) || m.n == 0u) {
				NkPrintfOutput("[cartes] ECHEC : %s illisible ou vide\n", mechesChemin);
				return 2;
			}
			NkCsMaillage corps;
			if (!corps.Charger(corpsChemin)) {
				NkPrintfOutput("[cartes] ECHEC : %s illisible\n", corpsChemin);
				return 2;
			}
			const bool mLargeur = Mutation("largeur"), mPoussee = Mutation("poussee"), mLongueur = Mutation("longueur");
			const bool mUv = Mutation("uv"), mAtlas = Mutation("atlas");
			const uint32 n = m.n;
			uint32 defaut = n / 80u;
			defaut = defaut < 64u ? 64u : (defaut > 1024u ? 1024u : defaut);
			const uint32 demande = LireEntier(nombreTexte, defaut);
			// (25/12) la spire de la coiffure (rayon_boucle, pas_boucle) : la fenetre du lissage de la ligne du milieu
			float32 fenetre = 0.f;
			if (coiffureTexte) {
				NkCsCoiffure k;
				if (!NkCsLireCoiffure(coiffureTexte, k)) {
					NkPrintfOutput("[cartes] ECHEC : coiffure %s illisible\n", coiffureTexte);
					return 2;
				}
				if (k.rayonBoucle > 0.f && k.pasBoucle > 0.f) {
					const float32 tour = 2.f * 3.14159265f * k.rayonBoucle;
					fenetre = math::NkSqrt(tour * tour + k.pasBoucle * k.pasBoucle);
				}
			}
			if (Mutation("lissage"))
				fenetre = 0.f;
			NkVector<float32> cumul, lisse;

			// 1. les meches reechantillonnees, et leurs descripteurs (points 0, S/3, 2S/3, S-1)
			// ech : la ligne du milieu et le regroupement (meches lissees) ; echBrut : la largeur (les boucles y sont,
			// la carte doit les contenir : banc_cartes3, ondulee lissee, C8 a 0,56 avec la largeur tiree des meches
			// lissees)
			NkVector<NkCsV3> ech, echBrut;
			ech.Resize((usize)n * S);
			echBrut.Resize((usize)n * S);
			NkVector<float32> longueur;
			longueur.Resize(n);
			for (uint32 i = 0u; i < n; ++i)
				longueur[i] = Reechantillonner(m, i, 1.f, fenetre, cumul, lisse, ech.Data() + (usize)S * i,
											   echBrut.Data() + (usize)S * i);
			NkVector<float32> desc;
			desc.Resize((usize)n * D);
			const uint32 pris[4] = {0u, S / 3u, (2u * S) / 3u, S - 1u};
			for (uint32 i = 0u; i < n; ++i)
				for (uint32 a = 0u; a < 4u; ++a) {
					const NkCsV3 &q = ech[(usize)S * i + pris[a]];
					desc[(usize)D * i + 3u * a] = q.x;
					desc[(usize)D * i + 3u * a + 1u] = q.y;
					desc[(usize)D * i + 3u * a + 2u] = q.z;
				}
			for (uint32 i = 0u; i < n; ++i) {
				float32 trajet = 0.f; // la longueur du trajet (meche lissee sur une spire s'il y a des boucles)
				for (uint32 j = 1u; j < S; ++j)
					trajet += NkCsLong(ech[(usize)S * i + j] - ech[(usize)S * i + j - 1u]);
				desc[(usize)D * i + 12u] = trajet;
			}
			// la contre-epreuve « longueur » : la ligne du milieu s'arrete a 60 % (le regroupement ne change pas)
			const float32 tmax = mLongueur ? 0.6f : 1.f;
			if (mLongueur)
				for (uint32 i = 0u; i < n; ++i)
					Reechantillonner(m, i, tmax, fenetre, cumul, lisse, ech.Data() + (usize)S * i,
									 echBrut.Data() + (usize)S * i);

			// 2. le regroupement, puis les membres de chaque carte (tri par comptage, ordre des meches garde)
			NkVector<uint32> groupe;
			const uint32 K = Regrouper(desc, n, demande, groupe);
			if (K == 0u) {
				NkPrintfOutput("[cartes] ECHEC : aucune carte\n");
				return 2;
			}
			NkVector<uint32> debutG, nbG, ordre;
			debutG.Resize(K + 1u, 0u);
			nbG.Resize(K, 0u);
			for (uint32 i = 0u; i < n; ++i)
				nbG[groupe[i]]++;
			for (uint32 g = 0u; g < K; ++g)
				debutG[g + 1u] = debutG[g] + nbG[g];
			ordre.Resize(n);
			{
				NkVector<uint32> pos;
				pos.Resize(K);
				for (uint32 g = 0u; g < K; ++g)
					pos[g] = debutG[g];
				for (uint32 i = 0u; i < n; ++i)
					ordre[pos[groupe[i]]++] = i;
			}

			// le centre des racines : la direction « vers l'exterieur » quand l'etalement ne dit rien
			NkCsV3 G;
			for (uint32 i = 0u; i < n; ++i)
				G += ech[(usize)S * i];
			G = G * (1.f / (float32)n);
			float32 yMin = 3.4e38f;
			for (uint32 k = 0u; k < m.p; ++k)
				yMin = m.pts[3u * (usize)k + 1u] < yMin ? m.pts[3u * (usize)k + 1u] : yMin;
			corps.Grille(0.015f, yMin - 0.10f);

			// 3. la ligne du milieu, la direction et la demi-largeur de chaque carte, puis ses sommets
			NkVector<NkCsV3> C, W, sommets;
			NkVector<float32> B, rgb;
			C.Resize((usize)K * S);
			W.Resize((usize)K * S);
			B.Resize((usize)K * S);
			sommets.Resize((usize)K * S * 2u);
			rgb.Resize((usize)K * 3u, 0.f);
			uint32 pousses = 0u;
			float32 rapport = 0.f;
			for (uint32 g = 0u; g < K; ++g) {
				const uint32 d0 = debutG[g], nm = nbG[g];
				NkCsV3 *c = C.Data() + (usize)S * g;
				NkCsV3 *w = W.Data() + (usize)S * g;
				float32 *b = B.Data() + (usize)S * g;
				for (uint32 j = 0u; j < S; ++j) {
					NkCsV3 s;
					for (uint32 a = 0u; a < nm; ++a)
						s += ech[(usize)S * ordre[d0 + a] + j];
					c[j] = s * (1.f / (float32)nm);
				}
				for (uint32 a = 0u; a < nm; ++a)
					for (uint32 q = 0u; q < 3u; ++q)
						rgb[3u * (usize)g + q] += m.attr[4u * (usize)ordre[d0 + a] + 1u + q];
				for (uint32 q = 0u; q < 3u; ++q)
					rgb[3u * (usize)g + q] /= (float32)nm;
				NkCsV3 avant;
				float32 longueurC = 0.f, largeurC = 0.f;
				for (uint32 j = 0u; j < S; ++j) {
					const uint32 ja = j > 0u ? j - 1u : 0u, jb = j + 1u < S ? j + 1u : S - 1u;
					const NkCsV3 t = NkCsNorme(c[jb] - c[ja], NkCsV3(0.f, -1.f, 0.f));
					if (j == 0u)
						avant = NkCsNorme(NkCsCross(t, c[0] - G), NkCsNorme(Projeter(NkCsV3(1.f, 0.f, 0.f), t)));
					// l'etalement des meches dans le plan perpendiculaire a la ligne
					float32 cov[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
					for (uint32 a = 0u; a < nm; ++a) {
						const NkCsV3 d = Projeter(echBrut[(usize)S * ordre[d0 + a] + j] - c[j], t);
						cov[0] += d.x * d.x;
						cov[1] += d.x * d.y;
						cov[2] += d.x * d.z;
						cov[3] += d.y * d.y;
						cov[4] += d.y * d.z;
						cov[5] += d.z * d.z;
					}
					NkCsV3 v = NkCsNorme(Projeter(avant, t), avant);
					for (uint32 it = 0u; it < 16u; ++it) {
						const NkCsV3 u = Projeter(Produit(cov, v), t);
						const float32 l = NkCsLong(u);
						if (l < 1e-20f)
							break;
						v = u * (1.f / l);
					}
					if (NkCsDot(v, avant) < 0.f)
						v = v * -1.f;
					const float32 var = NkCsDot(v, Produit(cov, v)) / (float32)nm;
					float32 demi = 2.f * math::NkSqrt(var > 0.f ? var : 0.f);
					demi = demi < DEMI_MIN ? DEMI_MIN : demi;
					if (mLargeur)
						demi *= 0.2f;
					w[j] = v;
					b[j] = demi;
					avant = v;
					largeurC += 2.f * demi;
					if (j > 0u)
						longueurC += NkCsLong(c[j] - c[j - 1u]);
				}
				rapport += largeurC > 0.f ? Borner(longueurC / (largeurC / (float32)S), 1.f, 16.f) : 1.f;
				for (uint32 j = 0u; j < S; ++j) {
					NkCsV3 gauche = c[j] - w[j] * b[j], droite = c[j] + w[j] * b[j];
					if (!mPoussee) {
						pousses += Pousser(corps, gauche) ? 1u : 0u;
						pousses += Pousser(corps, droite) ? 1u : 0u;
					}
					sommets[((usize)S * g + j) * 2u] = gauche;
					sommets[((usize)S * g + j) * 2u + 1u] = droite;
				}
			}
			rapport /= (float32)K;

			// 4. les tuiles : des pixels a peu pres carres dans le repere de la carte (hauteur / largeur = rapport
			// moyen)
			uint32 cols = (uint32)math::NkCeil(math::NkSqrt((float32)K * rapport));
			cols = cols < 1u ? 1u : (cols > K ? K : cols);
			const uint32 rows = (K + cols - 1u) / cols;
			const uint32 TW = ATLAS / cols, TH = ATLAS / rows;
			if (TW < 4u || TH < 4u) {
				NkPrintfOutput("[cartes] ECHEC : %u cartes ne tiennent pas dans l'atlas\n", K);
				return 2;
			}

			// 5. l'atlas
			NkVector<uint8> image, alpha;
			image.Resize((usize)ATLAS * ATLAS * 3u, (uint8)0);
			alpha.Resize((usize)ATLAS * ATLAS, (uint8)0);
			NkVector<float32> acc; // par pixel de la tuile : r, g, b, nombre, couverture
			NkVector<uint32> X0, Y0;
			X0.Resize(K);
			Y0.Resize(K);
			const uint32 Wd = TW - 2u, Hd = TH - 2u; // la boite UV : la tuile moins un pixel de bord
			acc.Resize((usize)Wd * Hd * 5u);
			for (uint32 g = 0u; g < K; ++g) {
				const uint32 cx = mUv ? 0u : g % cols, cy = mUv ? 0u : g / cols;
				X0[g] = cx * TW + 1u;
				Y0[g] = cy * TH + 1u;
				for (usize q = 0u; q < acc.Size(); ++q)
					acc[q] = 0.f;
				const NkCsV3 *c = C.Data() + (usize)S * g;
				const NkCsV3 *w = W.Data() + (usize)S * g;
				const float32 *b = B.Data() + (usize)S * g;
				const uint32 d0 = debutG[g], nm = nbG[g];
				// au plus TRACEES meches, a pas regulier dans l'ordre du groupe : la texture garde des jours entre les
				// meches, comme une carte dessinee ; toutes les meches comptent pour la forme de la carte
				const uint32 saut = nm > TRACEES ? (nm + TRACEES - 1u) / TRACEES : 1u;
				for (uint32 a = 0u; a < nm; a += saut) {
					const uint32 i = ordre[d0 + a];
					const uint32 np = m.nb[i];
					const float32 *p = m.pts.Data() + 3u * (usize)m.debut[i];
					const float32 L = longueur[i];
					const float32 e = m.attr[4u * (usize)i];
					const float32 cr = m.attr[4u * (usize)i + 1u], cg = m.attr[4u * (usize)i + 2u],
								  cb = m.attr[4u * (usize)i + 3u];
					float32 arc = 0.f, px0 = 0.f, py0 = 0.f;
					int32 dernier = -1;
					for (uint32 k = 0u; k < np; ++k) {
						if (k > 0u)
							arc += NkCsLong(Point(p, k) - Point(p, k - 1u));
						const float32 tv = L > 0.f ? arc / (L * tmax) : 0.f;
						if (tv > 1.f)
							break;
						const float32 f = tv * (float32)(S - 1u);
						uint32 j0 = (uint32)f;
						j0 = j0 > S - 2u ? S - 2u : j0;
						const float32 frac = f - (float32)j0;
						const NkCsV3 cc = c[j0] + (c[j0 + 1u] - c[j0]) * frac;
						const NkCsV3 ww = NkCsNorme(w[j0] + (w[j0 + 1u] - w[j0]) * frac, w[j0]);
						const float32 bb = b[j0] + (b[j0 + 1u] - b[j0]) * frac;
						const float32 u = 0.5f + NkCsDot(Point(p, k) - cc, ww) / (2.f * bb);
						const float32 px = u * (float32)Wd, py = tv * (float32)Hd;
						const float32 cA = Borner(e / (2.f * bb / (float32)Wd), 0.02f, 1.f);
						uint32 pasT = 1u;
						if (k > 0u) {
							const float32 dx = px - px0, dy = py - py0;
							const float32 mx = (dx < 0.f ? -dx : dx) > (dy < 0.f ? -dy : dy) ? (dx < 0.f ? -dx : dx)
																							 : (dy < 0.f ? -dy : dy);
							pasT = (uint32)math::NkCeil(mx);
							pasT = pasT < 1u ? 1u : pasT;
						}
						for (uint32 s = 1u; s <= pasT; ++s) {
							const float32 x = k > 0u ? px0 + (px - px0) * (float32)s / (float32)pasT : px;
							const float32 y = k > 0u ? py0 + (py - py0) * (float32)s / (float32)pasT : py;
							if (x < 0.f || y < 0.f || x >= (float32)Wd || y >= (float32)Hd)
								continue;
							const int32 ix = (int32)((uint32)y * Wd + (uint32)x);
							if (ix == dernier)
								continue;
							dernier = ix;
							float32 *q = acc.Data() + (usize)ix * 5u;
							q[0] += cr;
							q[1] += cg;
							q[2] += cb;
							q[3] += 1.f;
							q[4] = 1.f - (1.f - q[4]) * (1.f - cA);
						}
						px0 = px;
						py0 = py;
					}
				}
				// la tuile entiere prend la couleur moyenne de la carte (le filtrage ne ramene pas de noir), puis les
				// pixels traverses prennent la couleur des meches qui y passent
				const uint8 fr = VersSrgb(rgb[3u * (usize)g]), fg = VersSrgb(rgb[3u * (usize)g + 1u]),
							fb = VersSrgb(rgb[3u * (usize)g + 2u]);
				for (uint32 y = cy * TH; y < (cy + 1u) * TH; ++y)
					for (uint32 x = cx * TW; x < (cx + 1u) * TW; ++x) {
						const usize o = ((usize)y * ATLAS + x);
						image[o * 3u] = fr;
						image[o * 3u + 1u] = fg;
						image[o * 3u + 2u] = fb;
						alpha[o] = 0u;
					}
				for (uint32 y = 0u; y < Hd; ++y)
					for (uint32 x = 0u; x < Wd; ++x) {
						const float32 *q = acc.Data() + ((usize)y * Wd + x) * 5u;
						if (q[3] <= 0.f)
							continue;
						const usize o = ((usize)(Y0[g] + y) * ATLAS + (X0[g] + x));
						image[o * 3u] = VersSrgb(q[0] / q[3]);
						image[o * 3u + 1u] = VersSrgb(q[1] / q[3]);
						image[o * 3u + 2u] = VersSrgb(q[2] / q[3]);
						const float32 av = q[4] * 255.f + 0.5f;
						alpha[o] = av < 1.f ? (uint8)1 : (av > 255.f ? (uint8)255 : (uint8)av);
					}
			}
			if (mAtlas)
				for (usize o = 0u; o < alpha.Size(); ++o)
					alpha[o] = 255u;

			// 6. les fichiers : l'OBJ, puis l'atlas a cote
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
			char cheminPpm[600], cheminPgm[600], nomPpm[600];
			NkSnprintf(cheminPpm, sizeof(cheminPpm), "%s_atlas.ppm", base);
			NkSnprintf(cheminPgm, sizeof(cheminPgm), "%s_atlas_alpha.pgm", base);
			{
				const char *nom = cheminPpm;
				for (const char *s = cheminPpm; *s; ++s)
					if (*s == '/' || *s == '\\')
						nom = s + 1;
				NkSnprintf(nomPpm, sizeof(nomPpm), "%s", nom);
			}
			NkVector<char> obj;
			obj.Reserve((usize)K * S * 140u + (usize)n * 7u);
			char ligne[256];
			NkSnprintf(ligne, sizeof(ligne),
					   "# NKCsCreateur --cartes : %u cartes, %u echantillons par carte, %u meches ; atlas %s "
					   "(%u x %u, v = 0 en bas de l'image)\n",
					   K, S, n, nomPpm, ATLAS, ATLAS);
			Texte(obj, ligne);
			for (uint32 g = 0u; g < K; ++g) {
				NkSnprintf(ligne, sizeof(ligne), "g carte_%u\n# meches", g);
				Texte(obj, ligne);
				for (uint32 a = 0u; a < nbG[g]; ++a) {
					NkSnprintf(ligne, sizeof(ligne), " %u", ordre[debutG[g] + a]);
					Texte(obj, ligne);
				}
				Texte(obj, "\n");
				const float32 u0 = (float32)X0[g] / (float32)ATLAS, u1 = (float32)(X0[g] + Wd) / (float32)ATLAS;
				const float32 vHaut = 1.f - (float32)Y0[g] / (float32)ATLAS;
				const float32 vBas = 1.f - (float32)(Y0[g] + Hd) / (float32)ATLAS;
				for (uint32 j = 0u; j < S; ++j)
					for (uint32 cote = 0u; cote < 2u; ++cote) {
						const NkCsV3 &v = sommets[((usize)S * g + j) * 2u + cote];
						NkSnprintf(ligne, sizeof(ligne), "v %.6f %.6f %.6f\n", (float64)v.x, (float64)v.y,
								   (float64)v.z);
						Texte(obj, ligne);
					}
				for (uint32 j = 0u; j < S; ++j) {
					const float32 v = vHaut - (vHaut - vBas) * (float32)j / (float32)(S - 1u);
					NkSnprintf(ligne, sizeof(ligne), "vt %.7f %.7f\nvt %.7f %.7f\n", (float64)u0, (float64)v,
							   (float64)u1, (float64)v);
					Texte(obj, ligne);
				}
				const uint32 o = g * S * 2u + 1u; // les indices de l'OBJ commencent a 1
				for (uint32 j = 0u; j + 1u < S; ++j) {
					const uint32 a = o + 2u * j, bd = a + 1u, cd = a + 3u, dg = a + 2u;
					NkSnprintf(ligne, sizeof(ligne), "f %u/%u %u/%u %u/%u %u/%u\n", a, a, bd, bd, cd, cd, dg, dg);
					Texte(obj, ligne);
				}
			}
			bool ok = false;
			{
				NkFile f(sortie, NkFileMode::NK_FileMode_Write_Binary);
				if (f.IsOpen()) {
					ok = f.Write(obj.Data(), obj.Size()) == obj.Size();
					f.Close();
				}
			}
			char entete[64];
			NkSnprintf(entete, sizeof(entete), "P6\n%u %u\n255\n", ATLAS, ATLAS);
			ok = ok && EcrireImage(cheminPpm, entete, image.Data(), image.Size());
			NkSnprintf(entete, sizeof(entete), "P5\n%u %u\n255\n", ATLAS, ATLAS);
			ok = ok && EcrireImage(cheminPgm, entete, alpha.Data(), alpha.Size());
			if (!ok) {
				NkPrintfOutput("[cartes] ECHEC : %s ou son atlas non ecrit\n", sortie);
				return 2;
			}
			NkPrintfOutput("[cartes] %s : %u cartes (demande %u), %u meches, tuiles %u x %u (rapport %.2f), %u sommets "
						   "repousses, lissage %.1f mm%s\n",
						   sortie, K, demande, n, TW, TH, (float64)rapport, pousses, (float64)(fenetre * 1000.f),
						   env::GetEnvVar("NK_CS_CARTES_MUTATION") ? " (MUTATION)" : "");
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
