// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkCsMeches.cpp
 * @brief Les cheveux en meches proceduraux (voir NkCsMeches.h : la chaine, le format, les sources).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCsCreateur/NkCsMeches.h"

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKCsCreateur/NkCsMaillage.h"
#include "NKCsCreateur/NkCsNattes.h"
#include "NKFileSystem/NkFile.h"
#include "NKGeometry/NkGeoText.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace studio {

		namespace {

			constexpr float32 kPi = 3.14159265358979323846f;
			constexpr float32 kDeg = kPi / 180.f;

			// ---------------------------------------------------------------------------------------------------------
			// le hasard reproductible (SplitMix64, Steele, Lea, Flood 2014, domaine public) : la meme graine, le meme
			// fichier
			struct Alea {
					uint64 s;

					explicit Alea(uint64 g) : s(g * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {
					}

					uint64 Suivant() {
						uint64 z = (s += 0x9E3779B97F4A7C15ull);
						z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
						z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
						return z ^ (z >> 31);
					}

					/// uniforme dans [0 ; 1[
					float32 Unif() {
						return (float32)((float64)(Suivant() >> 40) * (1.0 / 16777216.0));
					}
			};

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// La mutation demandee par NK_CS_MECHES_MUTATION (contre-epreuves de criteres_meches.json).
			bool Mutation(const char *nom) {
				return Egal(env::GetEnvVar("NK_CS_MECHES_MUTATION"), nom);
			}

			float32 Lisse(float32 t) {
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				return t * t * (3.f - 2.f * t);
			}

			// ---------------------------------------------------------------------------------------------------------
			// 1. le repere du crane (voir l'en-tete)
			struct Crane {
					float32 cx = 0.f, cz = 0.f, ax = 0.1f, az = 0.1f, ys = 0.f, ay = 0.09f;
					bool retourne = false; // mutation « visage »
			};

			bool RepereCrane(const NkCsMaillage &m, Crane &c) {
				const float32 haut = m.bmax.y;
				c.ys = haut - 0.09f;
				c.ay = 0.09f;
				float32 x0 = 0.f, x1 = 0.f, z0 = 0.f, z1 = 0.f;
				uint32 vus = 0u;
				for (usize i = 0u; i < m.p.Size(); ++i) {
					const NkCsV3 &q = m.p[i];
					if (math::NkFabs(q.y - c.ys) > 0.008f)
						continue;
					if (vus == 0u) {
						x0 = x1 = q.x;
						z0 = z1 = q.z;
					}
					x0 = q.x < x0 ? q.x : x0;
					x1 = q.x > x1 ? q.x : x1;
					z0 = q.z < z0 ? q.z : z0;
					z1 = q.z > z1 ? q.z : z1;
					++vus;
				}
				if (vus < 8u || x1 - x0 < 0.05f || z1 - z0 < 0.05f)
					return false;
				c.cx = 0.5f * (x0 + x1);
				c.cz = 0.5f * (z0 + z1);
				c.ax = 0.5f * (x1 - x0);
				c.az = 0.5f * (z1 - z0);
				c.retourne = Mutation("visage");
				return true;
			}

			/// Azimut (0 : la face) et elevation, en degres.
			void Angles(const Crane &c, const NkCsV3 &p, float32 &phi, float32 &theta) {
				const float32 u = (p.x - c.cx) / c.ax, w = (p.z - c.cz) / c.az, v = (p.y - c.ys) / c.ay;
				phi = math::NkAtan2(u, c.retourne ? -w : w) / kDeg;
				theta = math::NkAtan2(v, math::NkSqrt(u * u + w * w)) / kDeg;
			}

			/// Le point du crane (ellipsoide du repere) a l'azimut et a l'elevation donnes (degres).
			NkCsV3 PointCrane(const Crane &c, float32 phi, float32 theta) {
				const float32 ct = math::NkCos(theta * kDeg);
				return NkCsV3(c.cx + c.ax * ct * math::NkSin(phi * kDeg), c.ys + c.ay * math::NkSin(theta * kDeg),
							  c.cz + c.az * ct * math::NkCos(phi * kDeg));
			}

			// 2. la ligne des cheveux : une elevation par azimut, interpolee par cosinus entre des points de controle
			float32 LigneCheveux(const NkCsCoiffure &k, float32 phi) {
				const float32 a = math::NkFabs(phi);
				const float32 az[7] = {0.f, 40.f, 68.f, 78.f, 88.f, 115.f, 180.f};
				const float32 el[7] = {k.ligneFront, k.ligneTempe, k.ligneCote, k.ligneCote - k.pattes,
									   k.ligneCote,	 k.ligneCote,  k.ligneNuque};
				for (uint32 i = 0u; i + 1u < 7u; ++i) {
					if (a <= az[i + 1u]) {
						const float32 t = (a - az[i]) / (az[i + 1u] - az[i]);
						const float32 s = 0.5f * (1.f - math::NkCos(kPi * t));
						return el[i] + (el[i + 1u] - el[i]) * s;
					}
				}
				return k.ligneNuque;
			}

			float32 Densite(const NkCsCoiffure &k, const Crane &c, const NkCsV3 &p) {
				float32 phi = 0.f, theta = 0.f;
				Angles(c, p, phi, theta);
				const float32 h = LigneCheveux(k, phi);
				const float32 f = k.fondu > 0.01f ? k.fondu : 0.01f;
				return Lisse((theta - (h - f)) / (2.f * f));
			}

			// le sens du peigne a la racine (dans le plan tangent)
			NkCsV3 Peigne(const NkCsCoiffure &k, const Crane &c, const NkCsV3 &p, const NkCsV3 &n) {
				const NkCsV3 bas(0.f, -1.f, 0.f);
				NkCsV3 d;
				const float32 u = (p.x - c.cx) / c.ax;
				if (k.raie == 1u)
					d = NkCsV3(u >= 0.f ? 1.f : -1.f, -0.3f, 0.f);
				else if (k.raie == 2u)
					d = NkCsV3(u >= 0.45f ? 1.f : -1.f, -0.3f, 0.f);
				else if (k.raie == 3u)
					d = NkCsV3(u >= -0.45f ? 1.f : -1.f, -0.3f, 0.f);
				else if (k.raie == 4u)
					d = NkCsV3(0.f, -0.3f, -1.f);
				else {
					// l'epi : au sommet, a l'arriere ; les meches s'en eloignent, avec un tourbillon pres de lui
					const NkCsV3 W = PointCrane(c, 180.f, 60.f);
					const NkCsV3 e = p - W;
					const float32 r = NkCsLong(e);
					d = e + NkCsCross(n, e) * (0.35f * math::NkExp(-r / 0.04f)) + bas * (0.25f * r);
				}
				NkCsV3 t = d - n * NkCsDot(d, n);
				if (NkCsLong(t) < 1e-6f)
					t = bas - n * NkCsDot(bas, n);
				return NkCsNorme(t, NkCsV3(0.f, 0.f, -1.f));
			}

			/// Repousse q hors du corps a la distance `marge` (si q est dedans ou plus pres que la marge). Vrai si
			/// deplace.
			bool Repousser(const NkCsMaillage &m, NkCsV3 &q, float32 marge, float32 rayon) {
				const NkCsProche pr = m.PlusProche(q, rayon);
				if (!pr.trouve)
					return false;
				if (pr.signe < 0.f || pr.distance < marge) {
					q = pr.point + pr.normale * marge;
					return true;
				}
				return false;
			}

			/// (24/12) LE VISAGE DEGAGE : la zone que les lignes moyennes contournent. Le bord en azimut
			/// (degres) laisse 15 degres a la boucle de l'ondulee (12 mm a 8 cm de l'axe), a la spline et a la
			/// collision finale avant la zone du banc (30) ; sa hauteur va d'un fondu au-dessus de la ligne du front
			/// (la frange part de cote des la racine) a kBasVisage sous le repere (le haut de la poitrine). Premiere
			/// version : bord a 40 degres, haut a la ligne du front ; banc_meches5 : ondulee encore a 6,9 %, points a
			/// 25-30 degres.
			constexpr float32 kAzVisage = 45.f;
			constexpr float32 kBasVisage = 0.25f;

			/// Si p est dans la zone du visage (|azimut| < kAzVisage, sous la ligne du front, au-dessus de kBasVisage),
			/// le tourne autour de l'axe vertical du crane jusqu'au bord, du cote donne, a la meme distance de l'axe
			/// (dans l'ellipse du repere) et a la meme hauteur. Renvoie le deplacement (0 hors de la zone).
			float32 DegagerVisage(const NkCsCoiffure &k, const Crane &c, float32 cote, NkCsV3 &p) {
				if (p.y < c.ys - kBasVisage)
					return 0.f;
				float32 phi = 0.f, theta = 0.f;
				Angles(c, p, phi, theta);
				if (math::NkFabs(phi) >= kAzVisage || theta >= k.ligneFront + k.fondu) // avant : theta >= k.ligneFront
					return 0.f;
				const float32 u = (p.x - c.cx) / c.ax, w = (p.z - c.cz) / c.az;
				const float32 rho = math::NkSqrt(u * u + w * w);
				const float32 a = cote * kAzVisage * kDeg;
				const float32 sens = c.retourne ? -1.f : 1.f; // Angles lit -w sous la mutation « visage »
				const NkCsV3 avant = p;
				p = NkCsV3(c.cx + c.ax * rho * math::NkSin(a), p.y, c.cz + c.az * sens * rho * math::NkCos(a));
				return NkCsLong(p - avant);
			}

			/// (24/12) Un point porte au bord du visage peut tomber dans la pommette : on le sort en s'eloignant de
			/// l'axe du crane (et non le long de la normale, qui au bord de la pommette regarde en avant et le
			/// ramenerait devant le visage ; banc_meches6 : ondulee, points revenus a 29 degres a hauteur des yeux), a
			/// `marge` de la peau.
			void SortirRadial(const NkCsMaillage &m, const Crane &c, NkCsV3 &p, float32 marge, float32 rayon) {
				for (uint32 n = 0u; n < 4u; ++n) {
					const NkCsProche pr = m.PlusProche(p, rayon);
					if (!pr.trouve || (pr.signe >= 0.f && pr.distance >= marge))
						return;
					const NkCsV3 r = NkCsNorme(NkCsV3(p.x - c.cx, 0.f, p.z - c.cz), pr.normale);
					p += r * ((pr.signe < 0.f ? pr.distance : -pr.distance) + marge);
				}
			}

			// ---------------------------------------------------------------------------------------------------------
			// l'ecriture (un tampon d'octets)
			struct Octets {
					NkVector<char> o;

					void Ajouter(const void *d, usize n) {
						const char *c = (const char *)d;
						for (usize i = 0u; i < n; ++i)
							o.PushBack(c[i]);
					}

					void Texte(const char *s) {
						while (*s)
							o.PushBack(*s++);
					}
			};

			bool Ecrire(const char *chemin, const NkVector<char> &o) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!f.IsOpen())
					return false;
				const usize n = o.Size();
				const usize ecrit = n > 0u ? f.Write(o.Data(), n) : 0u;
				f.Close();
				return ecrit == n;
			}

			// la position sur une polyligne a pas regulier, a l'indice fractionnaire t (Catmull-Rom, extremites
			// bornees)
			NkCsV3 CatmullRom(const NkCsV3 *c, uint32 n, float32 t, NkCsV3 *tangente) {
				if (t < 0.f)
					t = 0.f;
				const float32 tmax = (float32)(n - 1u);
				if (t > tmax)
					t = tmax;
				uint32 k = (uint32)t;
				if (k >= n - 1u)
					k = n - 2u;
				const float32 f = t - (float32)k;
				const NkCsV3 &p1 = c[k], &p2 = c[k + 1u];
				const NkCsV3 p0 = k > 0u ? c[k - 1u] : p1 * 2.f - p2;
				const NkCsV3 p3 = k + 2u < n ? c[k + 2u] : p2 * 2.f - p1;
				const float32 f2 = f * f, f3 = f2 * f;
				const NkCsV3 r = (p1 * 2.f + (p2 - p0) * f + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * f2 +
								  (p1 * 3.f - p0 - p2 * 3.f + p3) * f3) *
								 0.5f;
				if (tangente)
					*tangente = ((p2 - p0) + (p0 * 2.f - p1 * 5.f + p2 * 4.f - p3) * (2.f * f) +
								 (p1 * 3.f - p0 - p2 * 3.f + p3) * (3.f * f2)) *
								0.5f;
				return r;
			}

		} // namespace

		// =============================================================================================================
		bool NkCsLireCoiffure(const char *chemin, NkCsCoiffure &c) {
			NkFile fe(chemin, NkFileMode::NK_FileMode_Read_Binary);
			if (!fe.IsOpen()) {
				NkPrintfOutput("[meches] ECHEC : %s illisible\n", chemin);
				return false;
			}
			NkString t = fe.ReadAll();
			fe.Close();
			geometry::text::NkLines L(t.Data(), t.Length());
			char j[geometry::text::kTokens][geometry::text::kTokenSize];
			uint32 nj = 0u;
			while (L.Next(j, nj)) {
				if (nj == 0u || j[0][0] == '#')
					continue;
				if (nj < 2u) {
					NkPrintfOutput("[meches] ECHEC : %s ligne %u : cle sans valeur\n", chemin, L.number);
					return false;
				}
				const char *cle = j[0];
				// (25/12, lot 3) les deux options des nattes, en mots
				if (Egal(cle, "nattes_avant") || Egal(cle, "entree_meches")) {
					const char *v = j[1];
					const bool nattes = Egal(cle, "nattes_avant");
					uint32 &o = nattes ? c.braidsBefore : c.strandsInput;
					if (Egal(v, nattes ? "devant" : "commun") || Egal(v, "0"))
						o = 0u;
					else if (Egal(v, nattes ? "derriere" : "proche") || Egal(v, "1"))
						o = 1u;
					else {
						NkPrintfOutput("[meches] ECHEC : %s ligne %u : %s inconnu (%s)\n", chemin, L.number, cle, v);
						return false;
					}
					continue;
				}
				if (Egal(cle, "raie")) {
					const char *v = j[1];
					if (Egal(v, "epi") || Egal(v, "0"))
						c.raie = 0u;
					else if (Egal(v, "milieu") || Egal(v, "1"))
						c.raie = 1u;
					else if (Egal(v, "gauche") || Egal(v, "2"))
						c.raie = 2u;
					else if (Egal(v, "droite") || Egal(v, "3"))
						c.raie = 3u;
					else if (Egal(v, "arriere") || Egal(v, "4"))
						c.raie = 4u;
					else {
						NkPrintfOutput("[meches] ECHEC : %s ligne %u : raie inconnue (%s)\n", chemin, L.number, v);
						return false;
					}
					continue;
				}
				float64 x = 0.0;
				if (!geometry::text::Real(j[1], x)) {
					NkPrintfOutput("[meches] ECHEC : %s ligne %u : valeur illisible (%s)\n", chemin, L.number, j[1]);
					return false;
				}
				const float32 f = (float32)x;
				const uint32 e = x > 0.0 ? (uint32)(x + 0.5) : 0u;
				if (Egal(cle, "ligne_front"))
					c.ligneFront = f;
				else if (Egal(cle, "ligne_tempe"))
					c.ligneTempe = f;
				else if (Egal(cle, "ligne_cote"))
					c.ligneCote = f;
				else if (Egal(cle, "pattes"))
					c.pattes = f;
				else if (Egal(cle, "ligne_nuque"))
					c.ligneNuque = f;
				else if (Egal(cle, "fondu"))
					c.fondu = f;
				else if (Egal(cle, "densite"))
					c.densite = f;
				else if (Egal(cle, "longueur"))
					c.longueur = f;
				else if (Egal(cle, "variation"))
					c.variation = f;
				else if (Egal(cle, "gravite"))
					c.gravite = f;
				else if (Egal(cle, "soulevement"))
					c.soulevement = f;
				else if (Egal(cle, "volume"))
					c.volume = f;
				else if (Egal(cle, "guides"))
					c.guides = e;
				else if (Egal(cle, "segments"))
					c.segments = e;
				else if (Egal(cle, "touffes"))
					c.touffes = e;
				else if (Egal(cle, "force_touffes"))
					c.forceTouffes = f;
				else if (Egal(cle, "touffes_fines"))
					c.touffesFines = f;
				else if (Egal(cle, "rayon_boucle"))
					c.rayonBoucle = f;
				else if (Egal(cle, "pas_boucle"))
					c.pasBoucle = f;
				else if (Egal(cle, "coherence"))
					c.coherence = f;
				else if (Egal(cle, "frisottis"))
					c.frisottis = f;
				else if (Egal(cle, "meches_folles"))
					c.mechesFolles = f;
				else if (Egal(cle, "epaisseur"))
					c.epaisseur = f;
				else if (Egal(cle, "eumelanine"))
					c.eumelanine = f;
				else if (Egal(cle, "pheomelanine"))
					c.pheomelanine = f;
				else if (Egal(cle, "variation_couleur"))
					c.variationCouleur = f;
				else if (Egal(cle, "gris"))
					c.gris = f;
				else if (Egal(cle, "graine"))
					c.graine = e;
				else if (Egal(cle, "nattes"))
					c.nattes = e;
				else if (Egal(cle, "natte_type"))
					c.natteType = e;
				else if (Egal(cle, "largeur_natte"))
					c.braidWidth = f;
				else if (Egal(cle, "pas_natte"))
					c.braidStep = f;
				else if (Egal(cle, "affinement_natte"))
					c.affinementNatte = f;
				else if (Egal(cle, "queue_natte"))
					c.queueNatte = f;
				else {
					NkPrintfOutput("[meches] ECHEC : %s ligne %u : cle inconnue (%s)\n", chemin, L.number, cle);
					return false;
				}
			}
			if (c.longueur <= 0.002f || c.segments < 4u || c.segments > 200u || c.densite <= 0.f) {
				NkPrintfOutput("[meches] ECHEC : %s : longueur > 2 mm, segments 4 a 200, densite > 0\n", chemin);
				return false;
			}
			if (c.rayonBoucle > 0.f && c.pasBoucle < 0.0005f) {
				NkPrintfOutput("[meches] ECHEC : %s : rayon_boucle sans pas_boucle (>= 0,5 mm)\n", chemin);
				return false;
			}
			return true;
		}

		void NkCsCouleurCheveux(float32 eumelanine, float32 pheomelanine, float32 rgb[3]) {
			// Chiang, Bitterli, Tappan, Burley 2016 (coefficients repris par un moteur de rendu libre, licence BSD)
			float32 eu[3] = {0.419f, 0.697f, 1.37f};
			float32 ph[3] = {0.187f, 0.4f, 1.05f};
			if (Mutation("couleur")) { // contre-epreuve : les deux pigments echanges
				for (uint32 i = 0u; i < 3u; ++i) {
					const float32 x = eu[i];
					eu[i] = ph[i];
					ph[i] = x;
				}
			}
			// l'inverse de SigmaAFromReflectance (meme source) a beta_n = 0,3 : c = exp(-racine(sigma_a) x f(beta_n))
			const float32 b = 0.3f;
			const float32 fb = 5.969f - 0.215f * b + 2.532f * b * b - 10.73f * b * b * b + 5.574f * b * b * b * b +
							   0.245f * b * b * b * b * b;
			for (uint32 i = 0u; i < 3u; ++i) {
				float32 s = eumelanine * eu[i] + pheomelanine * ph[i];
				s = s > 0.f ? s : 0.f;
				rgb[i] = math::NkExp(-math::NkSqrt(s) * fb);
			}
		}

		int32 NkCsCouleurCommande(const char *eu, const char *pheo) {
			float64 a = 0.0, b = 0.0;
			if (!geometry::text::Real(eu, a) || !geometry::text::Real(pheo, b)) {
				NkPrintfOutput("[couleur-cheveux] ECHEC : deux nombres attendus\n");
				return 2;
			}
			float32 c[3] = {};
			NkCsCouleurCheveux((float32)a, (float32)b, c);
			float32 s[3] = {};
			for (uint32 i = 0u; i < 3u; ++i)
				s[i] = c[i] <= 0.0031308f ? 12.92f * c[i] : 1.055f * math::NkPow(c[i], 1.f / 2.4f) - 0.055f;
			NkPrintfOutput("[couleur-cheveux] eumelanine %.4f pheomelanine %.4f lineaire %.6f %.6f %.6f srgb %.6f %.6f "
						   "%.6f\n",
						   a, b, (float64)c[0], (float64)c[1], (float64)c[2], (float64)s[0], (float64)s[1],
						   (float64)s[2]);
			return 0;
		}

		// =============================================================================================================
		// (24/12) le coeur de --meches, separe de la lecture et de l'ecriture des fichiers pour que la fenetre du
		// studio l'appelle sur le corps qu'elle vient de construire (le code de la chaine n'a pas change)
		bool NkCsPushStrands(NkCsMaillage &m, const NkCsCoiffure &k, NkCsMechesCalculees &out, char *pq, uint32 cap,
							 NkCsNattesInfo *nattes) {
			Crane c;
			if (!RepereCrane(m, c)) {
				NkSnprintf(pq, cap, "pas de crane lisible a 9 cm sous le sommet");
				return false;
			}
			const bool sansCollision = Mutation("collision");
			const bool sansGravite = Mutation("gravite");
			const float32 Lg = k.longueur * (1.f + k.variation);
			// la grille couvre ce que les meches peuvent toucher : du sommet jusqu'a la longueur la plus grande (+ 10
			// cm)
			m.Grille(0.015f, m.bmax.y - Lg - 0.30f);
			Alea A((uint64)k.graine);

			// ---- 3. les racines -----------------------------------------------------------------------------------
			const uint32 nt = (uint32)(m.tri.Size() / 3u);
			NkVector<uint32> cand;
			NkVector<float32> cumul;
			float32 aire = 0.f, aireUtile = 0.f;
			for (uint32 t = 0u; t < nt; ++t) {
				const NkCsV3 g = (m.p[m.tri[3u * t]] + m.p[m.tri[3u * t + 1u]] + m.p[m.tri[3u * t + 2u]]) * (1.f / 3.f);
				if (g.y < m.bmax.y - 0.24f)
					continue;
				const float32 a = m.Aire(t);
				aire += a;
				aireUtile += a * Densite(k, c, g);
				cand.PushBack(t);
				cumul.PushBack(aire);
			}
			if (cand.Size() == 0u || aireUtile <= 0.f) {
				NkSnprintf(pq, cap, "aucun triangle sous la ligne des cheveux");
				return false;
			}
			float32 dens = k.densite * (Mutation("densite") ? 0.8f : 1.f);
			const uint32 essais = (uint32)(dens * aire * 1e4f + 0.5f);
			NkVector<NkCsV3> rac, nrm;
			for (uint32 e = 0u; e < essais; ++e) {
				const float32 x = A.Unif() * aire;
				// la recherche dichotomique du triangle
				uint32 lo = 0u, hi = (uint32)cand.Size() - 1u;
				while (lo < hi) {
					const uint32 mi = (lo + hi) / 2u;
					if (cumul[mi] < x)
						lo = mi + 1u;
					else
						hi = mi;
				}
				const uint32 t = cand[lo];
				float32 r1 = A.Unif(), r2 = A.Unif();
				if (r1 + r2 > 1.f) {
					r1 = 1.f - r1;
					r2 = 1.f - r2;
				}
				const uint32 ia = m.tri[3u * t], ib = m.tri[3u * t + 1u], ic = m.tri[3u * t + 2u];
				NkCsV3 q = m.p[ia] * (1.f - r1 - r2) + m.p[ib] * r1 + m.p[ic] * r2;
				const float32 garde = A.Unif();
				if (garde >= Densite(k, c, q))
					continue;
				const NkCsV3 nq = NkCsNorme(m.n[ia] * (1.f - r1 - r2) + m.n[ib] * r1 + m.n[ic] * r2);
				if (Mutation("racine"))
					q += nq * 0.001f;
				rac.PushBack(q);
				nrm.PushBack(nq);
			}
			const uint32 N = (uint32)rac.Size();
			if (N == 0u) {
				NkSnprintf(pq, cap, "aucune racine");
				return false;
			}

			// ---- (25/12, lot 3) les nattes : les racines sont tressees (NkCsNattes.cpp) au lieu des guides et des
			// boucles
			if (k.nattes > 0u) {
				NkCsBraidSettings rg;
				rg.count = k.nattes;
				rg.type = k.natteType;
				rg.width = k.braidWidth;
				rg.step = k.braidStep;
				rg.affinement = k.affinementNatte;
				rg.queue = k.queueNatte;
				rg.frontBack = k.braidsBefore == 1u;
				rg.nearestEntry = k.strandsInput == 1u;
				NkCsSkullFrame rc;
				rc.cx = c.cx;
				rc.cz = c.cz;
				rc.ax = c.ax;
				rc.az = c.az;
				rc.ys = c.ys;
				NkCsNattesInfo local;
				if (!NkCsTresser(m, k, rg, rc, rac, nrm, (uint64)k.graine, out, nattes ? *nattes : local, pq, cap))
					return false;
				out.aireUtile = aireUtile;
				out.aire = aire;
				out.craneCx = c.cx;
				out.craneCz = c.cz;
				out.craneAx = c.ax;
				out.craneAz = c.az;
				out.craneYs = c.ys;
				return true;
			}

			// ---- 4. les guides ------------------------------------------------------------------------------------
			const uint32 ns = k.segments;
			const float32 ell = Lg / (float32)ns;
			uint32 voulu = k.guides > 0u ? k.guides : (uint32)(aireUtile * 1e4f / 2.f + 0.5f);
			voulu = voulu < 4u ? 4u : voulu;
			const float32 rmin = 0.75f * math::NkSqrt(aireUtile / (float32)voulu);
			NkVector<uint32> gr; // indices des racines guides
			for (uint32 i = 0u; i < N && gr.Size() < voulu; ++i) {
				bool libre = true;
				for (usize g = 0u; g < gr.Size() && libre; ++g) {
					const NkCsV3 d = rac[i] - rac[gr[g]];
					libre = NkCsDot(d, d) >= rmin * rmin;
				}
				if (libre)
					gr.PushBack(i);
			}
			const uint32 G = (uint32)gr.Size();
			float32 thetaMin = k.ligneNuque < k.ligneCote - k.pattes ? k.ligneNuque : k.ligneCote - k.pattes;
			thetaMin -= k.fondu;
			NkVector<NkCsV3> gp; // G x (ns + 1)
			gp.Resize((usize)G * (ns + 1u));
			for (uint32 g = 0u; g < G; ++g) {
				const NkCsV3 r = rac[gr[g]], n = nrm[gr[g]];
				float32 phi = 0.f, theta = 0.f;
				Angles(c, r, phi, theta);
				const float32 rang = Lisse((theta - thetaMin) / (90.f - thetaMin));
				const float32 marge = 0.0015f + k.volume * rang;
				NkCsV3 d = NkCsNorme(n * k.soulevement + Peigne(k, c, r, n) * (1.f - k.soulevement), n);
				NkCsV3 pos = r;
				gp[(usize)g * (ns + 1u)] = pos;
				const NkCsV3 bas(0.f, -1.f, 0.f);
				for (uint32 s = 1u; s <= ns; ++s) {
					const float32 u = (float32)(s - 1u) / (float32)ns;
					const float32 kap = sansGravite ? 0.f : k.gravite * 5.f * (1.f / (float32)ns) * (1.1f - u) * 2.f;
					d = NkCsNorme(d + (bas - d * NkCsDot(bas, d)) * kap, d);
					NkCsV3 q = pos + d * ell;
					if (!sansCollision) {
						const float32 rayon = (ell > marge ? ell : marge) + 0.01f;
						if (Repousser(m, q, marge, rayon)) {
							d = NkCsNorme(q - pos, d);
							q = pos + d * ell;
							Repousser(m, q, marge, rayon);
						}
					}
					pos = q;
					gp[(usize)g * (ns + 1u) + s] = pos;
				}
			}

			// ---- 5. l'interpolation -------------------------------------------------------------------------------
			NkVector<NkCsV3> ct; // N x (ns + 1) : les lignes moyennes
			ct.Resize((usize)N * (ns + 1u));
			NkVector<float32> Ls;
			Ls.Resize(N, 0.f);
			for (uint32 i = 0u; i < N; ++i) {
				const float32 lam = 1.f + k.variation * (2.f * A.Unif() - 1.f);
				Ls[i] = k.longueur * lam;
				const float32 f = Ls[i] / Lg;
				uint32 best[4] = {0u, 0u, 0u, 0u};
				float32 bd[4] = {1e30f, 1e30f, 1e30f, 1e30f};
				for (uint32 g = 0u; g < G; ++g) {
					const NkCsV3 e = rac[i] - gp[(usize)g * (ns + 1u)];
					const float32 d2 = NkCsDot(e, e);
					if (d2 >= bd[3])
						continue;
					uint32 j = 3u;
					while (j > 0u && bd[j - 1u] > d2) {
						bd[j] = bd[j - 1u];
						best[j] = best[j - 1u];
						--j;
					}
					bd[j] = d2;
					best[j] = g;
				}
				const uint32 K = G < 4u ? G : 4u;
				float32 w[4] = {}, sw = 0.f;
				for (uint32 j = 0u; j < K; ++j) {
					w[j] = 1.f / (bd[j] + 4e-6f);
					sw += w[j];
				}
				for (uint32 s = 0u; s <= ns; ++s) {
					const float32 tg = (float32)s / (float32)ns * f * (float32)ns;
					uint32 i0 = (uint32)tg;
					if (i0 >= ns)
						i0 = ns - 1u;
					const float32 fr = tg - (float32)i0;
					NkCsV3 o(0.f, 0.f, 0.f);
					for (uint32 j = 0u; j < K; ++j) {
						const NkCsV3 *q = &gp[(usize)best[j] * (ns + 1u)];
						const NkCsV3 pj = q[i0] * (1.f - fr) + q[i0 + 1u] * fr;
						o += (pj - q[0]) * (w[j] / sw);
					}
					ct[(usize)i * (ns + 1u) + s] = rac[i] + o;
				}
			}

			// les touffes : deux niveaux, centres pris parmi les racines (a pas regulier : elles sont deja au hasard)
			NkVector<uint32> touffe;
			touffe.Resize(N, 0u);
			NkVector<float32> phaseTouffe;
			for (uint32 niveau = 0u; niveau < 2u; ++niveau) {
				const uint32 M = niveau == 0u ? k.touffes : k.touffes * 4u;
				const float32 force = niveau == 0u ? k.forceTouffes : k.touffesFines;
				if (M == 0u || M >= N)
					continue;
				NkVector<uint32> centre;
				for (uint32 j = 0u; j < M; ++j)
					centre.PushBack((uint32)(((uint64)j * N) / M));
				NkVector<NkCsV3> courbe; // les lignes moyennes des centres, avant ce niveau
				courbe.Resize((usize)M * (ns + 1u));
				for (uint32 j = 0u; j < M; ++j)
					for (uint32 s = 0u; s <= ns; ++s)
						courbe[(usize)j * (ns + 1u) + s] = ct[(usize)centre[j] * (ns + 1u) + s];
				if (niveau == 0u) {
					phaseTouffe.Resize(M, 0.f);
					for (uint32 j = 0u; j < M; ++j)
						phaseTouffe[j] = 2.f * kPi * A.Unif();
				}
				for (uint32 i = 0u; i < N; ++i) {
					uint32 bj = 0u;
					float32 bd = 1e30f;
					for (uint32 j = 0u; j < M; ++j) {
						const NkCsV3 e = rac[i] - rac[centre[j]];
						const float32 d2 = NkCsDot(e, e);
						if (d2 < bd) {
							bd = d2;
							bj = j;
						}
					}
					if (niveau == 0u)
						touffe[i] = bj;
					for (uint32 s = 1u; s <= ns; ++s) {
						const float32 u = (float32)s / (float32)ns;
						const float32 a = force * (niveau == 0u ? math::NkPow(u, 1.5f) : math::NkPow(u, 1.2f));
						NkCsV3 &q = ct[(usize)i * (ns + 1u) + s];
						q += (courbe[(usize)bj * (ns + 1u) + s] - q) * a;
					}
				}
			}

			// la longueur exacte segment par segment, puis la collision des lignes moyennes
			// (24/12 vers 10 h 50) ENTRE LES DEUX, LE VISAGE DEGAGE. Des meches de la ligne du front
			// tombaient droit devant le visage (planche3 ; banc M11 : 3,5 % des meches de la raide, 7,4 % de l'ondulee,
			// 3,1 % de la bouclee) : une meche pres de la raie melange des guides des deux cotes (l'interpolation, puis
			// les touffes) et la moyenne descend tout droit ; M2 ne regardait que les racines. Un point entre dans la
			// zone est porte au bord, du cote de sa racine ; le segment s'allonge d'autant (la meche passe a cote du
			// visage). La collision cherche ensuite la peau a cette distance de plus. Lignes d'avant, dans la boucle :
			//   q[s] = q[s - 1u] + d * l;
			//   if (!sansCollision) Repousser(m, q[s], 0.0008f, l + 0.004f);
			const bool sansDegagement = Mutation("degager");
			for (uint32 i = 0u; i < N; ++i) {
				NkCsV3 *q = &ct[(usize)i * (ns + 1u)];
				const float32 l = Ls[i] / (float32)ns;
				float32 phiR = 0.f, thetaR = 0.f;
				Angles(c, q[0], phiR, thetaR);
				const float32 cote = phiR < 0.f ? -1.f : 1.f;
				// la boucle tourne autour de la ligne moyenne : au bord du visage, la ligne garde son rayon de la peau
				const float32 rb = k.rayonBoucle > 0.f && k.pasBoucle > 0.f ? k.rayonBoucle : 0.f;
				for (uint32 s = 1u; s <= ns; ++s) {
					const NkCsV3 d = NkCsNorme(q[s] - q[s - 1u], nrm[i]);
					q[s] = q[s - 1u] + d * l;
					const float32 ecart = sansDegagement ? 0.f : DegagerVisage(k, c, cote, q[s]);
					if (ecart > 0.f && !sansCollision)
						SortirRadial(m, c, q[s], 0.0008f + rb, l + 0.004f + ecart + rb);
					if (!sansCollision)
						Repousser(m, q[s], 0.0008f, l + 0.004f + ecart);
				}
			}

			// ---- 6. les boucles, l'echantillonnage fin, la collision finale ; 7. la matiere
			// --------------------------
			const bool boucle = k.rayonBoucle > 0.f && k.pasBoucle > 0.f;
			const float32 rayon = k.rayonBoucle * (Mutation("boucle") ? 2.f : 1.f);
			NkVector<uint32> nbp;
			nbp.Resize(N, 0u);
			NkVector<float32> attr;
			attr.Resize((usize)N * 4u, 0.f);
			NkVector<float32> pts;
			pts.Reserve((usize)N * 64u * 3u);
			for (uint32 i = 0u; i < N; ++i) {
				const NkCsV3 *q = &ct[(usize)i * (ns + 1u)];
				const float32 L = Ls[i];
				const float32 pasC = L / (float32)ns; // le pas de la ligne moyenne
				const float32 h = boucle ? k.pasBoucle / 12.f : pasC * 0.5f;
				uint32 mpts = (uint32)(L / h) + 1u;
				const bool reste = L - (float32)(mpts - 1u) * h > 1e-5f;
				if (reste)
					++mpts;
				// la phase : partagee par la touffe selon la coherence
				const float32 phase =
					(k.touffes > 0u && !phaseTouffe.IsEmpty() ? phaseTouffe[touffe[i]] : 0.f) * k.coherence +
					2.f * kPi * A.Unif() * (1.f - k.coherence);
				// le frisottis et les meches folles : tires par meche
				const float32 k1 = 2.f * kPi * (2.f + 3.f * A.Unif()) / L, b1 = 2.f * kPi * A.Unif();
				const float32 k2 = 2.f * kPi * (2.f + 3.f * A.Unif()) / L, b2 = 2.f * kPi * A.Unif();
				const bool folle = A.Unif() < k.mechesFolles;
				const NkCsV3 ef = NkCsNorme(NkCsV3(A.Unif() - 0.5f, A.Unif() - 0.5f, A.Unif() - 0.5f));
				// le repere transporte parallelement
				NkCsV3 T0;
				CatmullRom(q, ns + 1u, 0.f, &T0);
				T0 = NkCsNorme(T0, nrm[i]);
				NkCsV3 Nf = NkCsNorme(nrm[i] - T0 * NkCsDot(nrm[i], T0), NkCsV3(1.f, 0.f, 0.f));
				NkCsV3 Tprec = T0;
				for (uint32 j = 0u; j < mpts; ++j) {
					const float32 s = (reste && j == mpts - 1u) ? L : (float32)j * h;
					NkCsV3 T;
					NkCsV3 P = CatmullRom(q, ns + 1u, s / pasC, &T);
					T = NkCsNorme(T, Tprec);
					// transport parallele : on retire de N sa composante le long de la nouvelle tangente
					Nf = NkCsNorme(Nf - T * NkCsDot(Nf, T), NkCsNorme(NkCsCross(T, NkCsV3(0.f, 1.f, 0.f))));
					const NkCsV3 B = NkCsCross(T, Nf);
					Tprec = T;
					if (j > 0u) {
						const float32 u = s / L;
						const NkCsV3 P0 = P; // le point de la ligne moyenne, avant boucle, frisottis et meche folle
						if (boucle) {
							const float32 r = rayon * Lisse(s / 0.01f);
							const float32 al = 2.f * kPi * s / k.pasBoucle + phase;
							P += (Nf * math::NkCos(al) + B * math::NkSin(al)) * r;
						}
						if (k.frisottis > 0.f)
							P += (Nf * math::NkSin(k1 * s + b1) + B * math::NkSin(k2 * s + b2)) * (k.frisottis * u * u);
						if (folle && u > 0.5f) {
							const float32 a = (u - 0.5f) / 0.5f;
							P += ef * (0.3f * L * a * a);
						}
						// (24/12) LA RECHERCHE DE LA PEAU COUVRE L'ECART AJOUTE. La boucle (jusqu'a 12 mm
						// pour l'ondulee), le frisottis et la meche folle ecartent le point de la ligne moyenne, deja
						// sortie du corps : un point enfonce de plus de 4 mm n'etait pas trouve par PlusProche (rayon 4
						// mm) et restait dedans (banc_meches2 : M3 jusqu'a -25 mm, 2,7 % des points de l'ondulee sous
						// -0,5 mm). Le rayon est maintenant 4 mm + l'ecart. Ligne d'avant : Repousser(m, P, 0.0008f,
						// 0.004f); (24/12 vers 08 h 50) + LA CORDE DE LA SPLINE : entre deux points de controle sortis
						// du corps, la ligne moyenne interpolee coupe un creux (sous le menton, homme_africain
						// raide_longue : -11 mm, diag_m3) ; elle s'en ecarte d'environ un demi-pas au plus. Ligne
						// d'avant : Repousser(m, P, 0.0008f, 0.004f + NkCsLong(P - P0)); (24/12 vers 11 h 20) le
						// demi-pas REEL du segment de la ligne moyenne : le degagement du visage allonge des segments
						// (une corde de plusieurs cm coupait le front : -16 mm, banc_meches6). Ligne d'avant :
						// Repousser(m, P, 0.0008f, 0.004f + NkCsLong(P - P0) + 0.5f * pasC);
						if (!sansCollision) {
							uint32 i0 = (uint32)(s / pasC);
							i0 = i0 < ns ? i0 : ns - 1u;
							const float32 demi = 0.5f * NkCsLong(q[i0 + 1u] - q[i0]);
							Repousser(m, P, 0.0008f,
									  0.004f + NkCsLong(P - P0) + (demi > 0.5f * pasC ? demi : 0.5f * pasC));
						}
					} else {
						P = rac[i];
					}
					pts.PushBack(P.x);
					pts.PushBack(P.y);
					pts.PushBack(P.z);
				}
				nbp[i] = mpts;
				// la matiere
				float32 eu = k.eumelanine * (1.f + k.variationCouleur * (2.f * A.Unif() - 1.f));
				float32 ph = k.pheomelanine * (1.f + k.variationCouleur * (2.f * A.Unif() - 1.f));
				if (A.Unif() < k.gris)
					eu = ph = 0.f;
				float32 rgb[3] = {};
				NkCsCouleurCheveux(eu, ph, rgb);
				attr[(usize)i * 4u] = k.epaisseur;
				attr[(usize)i * 4u + 1u] = rgb[0];
				attr[(usize)i * 4u + 2u] = rgb[1];
				attr[(usize)i * 4u + 3u] = rgb[2];
			}

			// ---- le resultat ---------------------------------------------------------------------------------------
			out.nbPoints = nbp;
			out.attributs = attr;
			out.points = pts;
			out.guides = G;
			out.aireUtile = aireUtile;
			out.aire = aire;
			out.craneCx = c.cx;
			out.craneCz = c.cz;
			out.craneAx = c.ax;
			out.craneAz = c.az;
			out.craneYs = c.ys;
			return true;
		}

		bool NkCsEcrireMeches(const char *chemin, const NkCsMechesCalculees &r) {
			const uint32 N = r.NbMeches();
			const uint32 P = (uint32)(r.points.Size() / 3u);
			Octets b;
			b.Texte("NKMECHES");
			const uint32 ent[3] = {1u, N, P};
			b.Ajouter(ent, sizeof(ent));
			b.Ajouter(r.nbPoints.Data(), (usize)N * sizeof(uint32));
			b.Ajouter(r.attributs.Data(), r.attributs.Size() * sizeof(float32));
			b.Ajouter(r.points.Data(), r.points.Size() * sizeof(float32));
			return Ecrire(chemin, b.o);
		}

		// (25/12) Deplace tel quel de NkCsApercu.cpp (LireMeches, espace anonyme) : l'apercu et les cartes lisent par
		// ici.
		bool NkCsLireMeches(const char *chemin, NkCsMechesLues &m) {
			NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
			if (!f.IsOpen())
				return false;
			// ReadAll s'arrete au premier octet nul : un binaire se lit par sa taille
			const nk_int64 taille = f.GetSize();
			if (taille < 20)
				return false;
			NkVector<uint8> o;
			o.Resize((usize)taille);
			const usize lu = f.Read(o.Data(), (usize)taille);
			f.Close();
			if (lu != (usize)taille)
				return false;
			const char *sig = "NKMECHES";
			for (uint32 i = 0u; i < 8u; ++i)
				if (o[i] != (uint8)sig[i])
					return false;
			uint32 ent[3];
			for (uint32 k = 0u; k < 3u; ++k)
				ent[k] = (uint32)o[8u + 4u * k] | ((uint32)o[9u + 4u * k] << 8) | ((uint32)o[10u + 4u * k] << 16) |
						 ((uint32)o[11u + 4u * k] << 24);
			if (ent[0] != 1u)
				return false;
			m.n = ent[1];
			m.p = ent[2];
			const usize attendu = 20u + (usize)m.n * 4u + (usize)m.n * 16u + (usize)m.p * 12u;
			if ((usize)taille != attendu)
				return false;
			m.nb.Resize(m.n);
			m.debut.Resize(m.n);
			m.attr.Resize((usize)m.n * 4u);
			m.pts.Resize((usize)m.p * 3u);
			const uint8 *c = o.Data() + 20;
			for (uint32 i = 0u; i < m.n; ++i, c += 4)
				m.nb[i] = (uint32)c[0] | ((uint32)c[1] << 8) | ((uint32)c[2] << 16) | ((uint32)c[3] << 24);
			// les reels sont petit-boutistes comme la machine (x86, ARM) : copie octet par octet
			uint8 *a = (uint8 *)m.attr.Data();
			for (usize i = 0u; i < (usize)m.n * 16u; ++i)
				a[i] = *c++;
			uint8 *q = (uint8 *)m.pts.Data();
			for (usize i = 0u; i < (usize)m.p * 12u; ++i)
				q[i] = *c++;
			uint32 s = 0u;
			for (uint32 i = 0u; i < m.n; ++i) {
				m.debut[i] = s;
				s += m.nb[i];
			}
			return s == m.p;
		}

		int32 NkCsMechesCommande(const char *corps, const char *coiffure, const char *sortie, const char *obj) {
			NkCsCoiffure k;
			if (!NkCsLireCoiffure(coiffure, k))
				return 2;
			NkCsMaillage m;
			if (!m.Charger(corps))
				return 2;
			NkCsMechesCalculees r;
			NkCsNattesInfo nattes;
			char pq[256] = {0};
			if (!NkCsPushStrands(m, k, r, pq, sizeof(pq), &nattes)) {
				NkPrintfOutput("[meches] ECHEC : %s : %s\n", corps, pq);
				return 2;
			}
			const NkVector<uint32> &nbp = r.nbPoints;
			const NkVector<float32> &pts = r.points;
			const uint32 N = r.NbMeches();
			const uint32 G = r.guides;

			// ---- les sorties --------------------------------------------------------------------------------------
			const uint32 P = (uint32)(pts.Size() / 3u);
			// (24/12) l'ecriture du .nkmeches est passee dans NkCsEcrireMeches (la fenetre du studio
			// ecrit le meme format) ; le code d'ici, deplace tel quel :
			//   Octets b; b.Texte("NKMECHES"); const uint32 ent[3] = {1u, N, P}; b.Ajouter(ent, sizeof(ent));
			//   b.Ajouter(nbp.Data(), N * 4); b.Ajouter(r.attributs.Data(), ...); b.Ajouter(pts.Data(), ...);
			//   Ecrire(sortie, b.o)
			if (!NkCsEcrireMeches(sortie, r)) {
				NkPrintfOutput("[meches] ECHEC : %s non ecrit\n", sortie);
				return 2;
			}
			// (25/12, lot 3) les nattes a cote : <sortie sans .nkmeches>_nattes.txt
			if (nattes.count > 0u) {
				char path[600];
				usize l = 0u;
				while (sortie[l] && l + 1u < sizeof(path)) {
					path[l] = sortie[l];
					++l;
				}
				path[l] = 0;
				if (l > 9u && Egal(path + l - 9u, ".nkmeches"))
					path[l - 9u] = 0;
				char fullCommand[640];
				NkSnprintf(fullCommand, sizeof(fullCommand), "%s_nattes.txt", path);
				if (!NkCsWriteBraids(fullCommand, nattes)) {
					NkPrintfOutput("[meches] ECHEC : %s non ecrit\n", fullCommand);
					return 2;
				}
			}
			if (obj && *obj) {
				Octets t;
				char ligne[160];
				t.Texte("# NKCharacter Studio : meches (une ligne l par meche)\n");
				for (uint32 v = 0u; v < P; ++v) {
					NkSnprintf(ligne, sizeof(ligne), "v %.6f %.6f %.6f\n", (float64)pts[3u * v],
							   (float64)pts[3u * v + 1u], (float64)pts[3u * v + 2u]);
					t.Texte(ligne);
				}
				uint32 base = 1u;
				for (uint32 i = 0u; i < N; ++i) {
					t.Texte("l");
					for (uint32 j = 0u; j < nbp[i]; ++j) {
						NkSnprintf(ligne, sizeof(ligne), " %u", base + j);
						t.Texte(ligne);
					}
					t.Texte("\n");
					base += nbp[i];
				}
				if (!Ecrire(obj, t.o)) {
					NkPrintfOutput("[meches] ECHEC : %s non ecrit\n", obj);
					return 2;
				}
			}
			NkPrintfOutput(
				"[meches] %s : %u meches, %u guides, %u points ; cuir chevelu %.1f cm2 (densite 1) sur %.1f cm2 "
				"candidats ; crane cx %.4f cz %.4f ax %.4f az %.4f ys %.4f%s\n",
				sortie, N, G, P, (float64)(r.aireUtile * 1e4f), (float64)(r.aire * 1e4f), (float64)r.craneCx,
				(float64)r.craneCz, (float64)r.craneAx, (float64)r.craneAz, (float64)r.craneYs,
				env::GetEnvVar("NK_CS_MECHES_MUTATION") ? " (MUTATION)" : "");
			return 0;
		}

	} // namespace studio
} // namespace nkentseu
