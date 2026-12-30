// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkZonesReglage.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (18/12/2026) Le grain par paquets, le critere d'arret, les zones de reglage et leur format.
// La conception est dans l'en-tete ; le banc (NkZrBanc) a la fin du fichier.
// -----------------------------------------------------------------------------

#include "NKRenderer/Tools/PathTracer/NkZonesReglage.h"
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKRenderer/Tools/PathTracer/NkSceneArchviz.h"
#include "NKSerialization/NkArchive.h"
#include "NKSerialization/JSON/NkJSONWriter.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKImage/Core/NkImage.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			// LES CONTRE-EPREUVES (NK_ADAPTATIF_MUTATION), lues une fois
			int32 Mutation() {
				static int32 m = -1;
				if (m < 0) {
					m = 0;
					const char *v = env::GetEnvVar("NK_ADAPTATIF_MUTATION");
					if (v) {
						// (18/12/2026) + « coins » : les coins du volume dans la vue sans la rotation
						// const char *mots[3] = {"seuil", "zone", "format"};
						const char *words[4] = {"seuil", "zone", "format", "coins"};
						for (int32 k = 0; k < 4; ++k) {
							int32 i = 0;
							while (words[k][i] && v[i] == words[k][i])
								++i;
							if (!words[k][i] && !v[i])
								m = k + 1;
						}
					}
				}
				return m;
			}

			bool MutThreshold() {
				return Mutation() == 1;
			}

			bool MutZone() {
				return Mutation() == 2;
			}

			bool MutFormat() {
				return Mutation() == 3;
			}

			bool MutCorners() {
				return Mutation() == 4;
			}

			bool Equal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			const char *Whites(const char *c) {
				while (*c == ' ' || *c == '\t' || *c == '\r')
					++c;
				return c;
			}

			// un mot (jusqu'au blanc ou a la fin de ligne) ; rend la suite
			const char *Word(const char *c, char *word, int32 cap) {
				c = Whites(c);
				int32 n = 0;
				while (*c && *c != ' ' && *c != '\t' && *c != '\r' && *c != '\n') {
					if (n + 1 < cap)
						word[n++] = *c;
					++c;
				}
				word[n] = 0;
				return c;
			}

			// UN REEL lu sans la locale (le separateur est toujours le point) : les chiffres en entier, la puissance de
			// dix a part, une seule multiplication en double. Un flottant ecrit en %.9g se relit AU BIT : l'erreur du
			// double (1e-16) est tres loin de la demi-unite du flottant (3e-8). Faux si aucun chiffre.
			const char *Real(const char *c, float32 &out, bool &ok) {
				c = Whites(c);
				bool neg = false;
				if (*c == '-' || *c == '+')
					neg = *c++ == '-';
				uint64 m = 0;
				int32 e10 = 0, digits = 0;
				while (*c >= '0' && *c <= '9') {
					if (m < 100000000000000000ULL)
						m = m * 10u + (uint64)(*c - '0');
					else
						++e10;
					++c;
					++digits;
				}
				if (*c == '.') {
					++c;
					while (*c >= '0' && *c <= '9') {
						if (m < 100000000000000000ULL) {
							m = m * 10u + (uint64)(*c - '0');
							--e10;
						}
						++c;
						++digits;
					}
				}
				if (digits == 0) {
					ok = false;
					return c;
				}
				if (*c == 'e' || *c == 'E') {
					++c;
					bool en = false;
					if (*c == '-' || *c == '+')
						en = *c++ == '-';
					int32 e = 0;
					while (*c >= '0' && *c <= '9')
						e = e * 10 + (*c++ - '0');
					e10 += en ? -e : e;
				}
				static const float64 p10[23] = {1e0,  1e1,	1e2,  1e3,	1e4,  1e5,	1e6,  1e7,	1e8,  1e9,	1e10, 1e11,
												1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
				float64 v = (float64)m;
				if (e10 >= 0)
					v = e10 <= 22 ? v * p10[e10] : v * math::NkPow(10.0, (float64)e10);
				else
					v = -e10 <= 22 ? v / p10[-e10] : v / math::NkPow(10.0, (float64)-e10);
				out = (float32)(neg ? -v : v);
				return c;
			}

			const char *Entier(const char *c, int32 &out, bool &ok) {
				c = Whites(c);
				bool neg = false;
				if (*c == '-' || *c == '+')
					neg = *c++ == '-';
				if (!(*c >= '0' && *c <= '9')) {
					ok = false;
					return c;
				}
				int64 v = 0;
				while (*c >= '0' && *c <= '9') {
					if (v < 1000000000)
						v = v * 10 + (*c - '0');
					++c;
				}
				out = (int32)(neg ? -v : v);
				return c;
			}

			bool SameReal(float32 a, float32 b) {
				// au bit (les deux zeros signes a part, egaux)
				union {
						float32 f;
						uint32 u;
				} x, y;

				x.f = a;
				y.f = b;
				return x.u == y.u || (a == 0.f && b == 0.f);
			}

			float32 Lisse(float32 t) {
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				return t * t * (3.f - 2.f * t);
			}

			float32 Volume(const NkZrZone &z) {
				return 8.f * z.half[0] * z.half[1] * z.half[2];
			}
		} // namespace

		// ── A. LE GRAIN PAR PAQUETS ────────────────────────────────────────────────────
		void NkAdAddPacket(NkAdPixel &p, float32 lumSum, int32 b) {
			if (b <= 0)
				return;
			const float32 y = lumSum / (float32)b;
			p.n += (float32)b;
			p.s1 += lumSum;
			p.q += (float32)b * y * y;
			p.k += 1.f;
		}

		float32 NkAdSampleVariance(const NkAdPixel &p) {
			if (p.k < 2.f || p.n <= 0.f)
				return -1.f;
			// somme de b_j (Y_j - m)^2 = Q - S1^2 / n, d'esperance (k - 1) sigma^2 : sans biais, tailles egales ou non
			const float32 dispersion = p.q - p.s1 * p.s1 / p.n;
			return (dispersion > 0.f ? dispersion : 0.f) / (p.k - 1.f);
		}

		float32 NkAdStandardError(const NkAdPixel &p) {
			const float32 v = NkAdSampleVariance(p);
			if (v < 0.f)
				return -1.f;
			return math::NkSqrt(v / p.n);
		}

		int32 NkAdState(const NkAdPixel &p, const NkAdCriterion &c) {
			if (c.plafond > 0 && p.n >= (float32)c.plafond)
				return kNkAdPlafond;
			if (MutThreshold()) // contre-epreuve : le seuil ignore, tout pixel va au plafond
				return kNkAdActive;
			if (p.n < (float32)c.minimum || p.k < 2.f || c.threshold <= 0.f)
				return kNkAdActive;
			const float32 m = p.s1 / p.n;
			const float32 e = NkAdStandardError(p);
			return e <= c.threshold * (m > c.floorValue ? m : c.floorValue) ? kNkAdConverge : kNkAdActive;
		}

		int32 NkAdMask(const NkAdPixel *px, int32 L, int32 H, const NkAdCriterion &c, uint8 *active) {
			const usize n = (usize)L * (usize)H;
			// 1 : l'etat brut (bit 0 : actif ; bit 2 : au plafond)
			for (usize i = 0; i < n; ++i) {
				const int32 e = NkAdState(px[i], c);
				active[i] = (uint8)(e == kNkAdActive ? 1u : (e == kNkAdPlafond ? 4u : 0u));
			}
			// 2 : un pixel dont un voisin (3 x 3) est actif le devient (bit 1), sauf au plafond
			for (int32 y = 0; y < H; ++y)
				for (int32 x = 0; x < L; ++x) {
					const usize i = (usize)y * (usize)L + (usize)x;
					if (active[i] & 4u)
						continue;
					bool v = false;
					for (int32 dy = -1; dy <= 1 && !v; ++dy)
						for (int32 dx = -1; dx <= 1 && !v; ++dx) {
							const int32 xx = x + dx, yy = y + dy;
							if (xx >= 0 && yy >= 0 && xx < L && yy < H)
								v = (active[(usize)yy * (usize)L + (usize)xx] & 1u) != 0;
						}
					if (v)
						active[i] = (uint8)(active[i] | 2u);
				}
			// 3 : le masque
			int32 nb = 0;
			for (usize i = 0; i < n; ++i) {
				active[i] = (uint8)((active[i] & 2u) ? 1u : 0u);
				nb += active[i];
			}
			return nb;
		}

		// ── C. LA ZONE DE REGLAGE ──────────────────────────────────────────────────────
		const char *NkZrDenoiseName(int32 d) {
			switch (d) {
				case 0:
					return "aucun";
				case 1:
					return "ancien";
				case 2:
					return "svgf";
				case 3:
					return "oidn";
				default:
					return "herite";
			}
		}

		bool NkZrEgales(const NkZrZone &a, const NkZrZone &b) {
			if (!Equal(a.name, b.name))
				return false;
			for (int32 k = 0; k < 3; ++k)
				if (!SameReal(a.centre[k], b.centre[k]) || !SameReal(a.half[k], b.half[k]) ||
					!SameReal(a.rotation[k], b.rotation[k]))
					return false;
			return SameReal(a.fade, b.fade) && a.priorite == b.priorite && SameReal(a.qualite, b.qualite) &&
				   a.plafond == b.plafond && SameReal(a.ev, b.ev) && a.debruitage == b.debruitage;
		}

		float32 NkZrDistanceInterieure(const NkZrZone &z, const float32 p[3]) {
			// le point dans le repere de la boite : v' = R v + centre, donc v = R^T (p - centre)
			float32 R[9];
			NkScRotationEuler(z.rotation, R);
			const float32 d[3] = {p[0] - z.centre[0], p[1] - z.centre[1], p[2] - z.centre[2]};
			float32 q[3];
			for (int32 k = 0; k < 3; ++k) {
				const float32 l = R[k] * d[0] + R[3 + k] * d[1] + R[6 + k] * d[2];
				q[k] = (l < 0.f ? -l : l) - z.half[k];
			}
			// la distance signee d'une boite (positive dehors), puis son oppose
			float32 outside2 = 0.f, mx = q[0];
			for (int32 k = 0; k < 3; ++k) {
				if (q[k] > 0.f)
					outside2 += q[k] * q[k];
				mx = q[k] > mx ? q[k] : mx;
			}
			const float32 outsideIt = math::NkSqrt(outside2) + (mx < 0.f ? mx : 0.f);
			return -outsideIt;
		}

		void NkZrCorners(const NkZrZone &z, float32 corners[24]) {
			// (18/12/2026) le coin k (bit 0 : x, bit 1 : y, bit 2 : z ; bit pose : +demi) = R c + centre,
			// la MEME rotation que NkZrDistanceInterieure (un coin dessine est donc sur le bord que le rendu lit)
			float32 R[9];
			NkScRotationEuler(z.rotation, R);
			if (MutCorners()) { // contre-epreuve : la boite dessinee sans sa rotation
				for (int32 k = 0; k < 9; ++k)
					R[k] = (k % 4 == 0) ? 1.f : 0.f;
			}
			for (int32 k = 0; k < 8; ++k) {
				const float32 c[3] = {(k & 1) ? z.half[0] : -z.half[0], (k & 2) ? z.half[1] : -z.half[1],
									  (k & 4) ? z.half[2] : -z.half[2]};
				for (int32 a = 0; a < 3; ++a)
					corners[k * 3 + a] = z.centre[a] + R[a * 3] * c[0] + R[a * 3 + 1] * c[1] + R[a * 3 + 2] * c[2];
			}
		}

		float32 NkZrWeights(const NkZrZone &z, const float32 p[3]) {
			const float32 d = NkZrDistanceInterieure(z, p);
			if (z.fade <= 0.f)
				return d >= 0.f ? 1.f : 0.f;
			return Lisse((d + 0.5f * z.fade) / z.fade);
		}

		NkZrEffect NkZrSolve(const NkZrZone *zones, int32 n, const float32 p[3], int32 plafondBase, float32 qualiteBase,
							 float32 evBase, int32 debruitageBase) {
			NkZrEffect e;
			e.plafond = plafondBase;
			e.qualite = qualiteBase;
			e.ev = evBase;
			e.debruitage = debruitageBase;
			if (!zones || n <= 0 || MutZone()) // contre-epreuve : aucune zone ne s'applique
				return e;
			// les zones qui touchent le point, empilees : priorite croissante, puis la plus grande d'abord (la plus
			// petite au-dessus), puis l'ordre du fichier
			NkVector<int32> order;
			NkVector<float32> weights;
			for (int32 i = 0; i < n; ++i) {
				const float32 w = NkZrWeights(zones[i], p);
				if (w <= 0.f)
					continue;
				order.PushBack(i);
				weights.PushBack(w);
			}
			auto before = [&](int32 a, int32 b) { // vrai si a s'empile AVANT b (sous b)
				const NkZrZone &za = zones[a], &zb = zones[b];
				if (za.priorite != zb.priorite)
					return za.priorite < zb.priorite;
				const float32 va = Volume(za), vb = Volume(zb);
				if (va != vb)
					return va > vb;
				return a < b;
			};
			for (usize i = 1; i < order.Size(); ++i) // insertion : peu de zones
				for (usize j = i; j > 0 && before(order[j], order[j - 1]); --j) {
					const int32 t = order[j];
					order[j] = order[j - 1];
					order[j - 1] = t;
					const float32 tw = weights[j];
					weights[j] = weights[j - 1];
					weights[j - 1] = tw;
				}
			float32 plaf = (float32)plafondBase;
			bool evConnue = evBase > -100.f;
			for (usize i = 0; i < order.Size(); ++i) {
				const NkZrZone &z = zones[order[i]];
				const float32 w = weights[i];
				bool hit = false;
				if (z.plafond > 0) {
					plaf += ((float32)z.plafond - plaf) * w;
					e.plafondPose = hit = true;
				}
				if (z.qualite >= 0.f) {
					e.qualite += (z.qualite - e.qualite) * w;
					e.qualitePosee = hit = true;
				}
				if (z.ev > -100.f) {
					if (evConnue) {
						e.ev += (z.ev - e.ev) * w;
						e.evPose = hit = true;
					} else if (w >= 0.5f) {
						e.ev = z.ev;
						evConnue = e.evPose = hit = true;
					}
				}
				if (z.debruitage >= 0 && w >= 0.5f) {
					e.debruitage = z.debruitage;
					e.debruitagePose = hit = true;
				}
				if (hit)
					e.dominante = order[i];
			}
			if (e.plafondPose) {
				const int32 r = (int32)(plaf + 0.5f);
				e.plafond = r > 1 ? r : 1;
			}
			return e;
		}

		int32 NkZrAppliquer(const NkZrZone *zones, int32 n, const float32 oeil[3], NkTcSettings &r, float32 evScene) {
			if (!zones || n <= 0)
				return -1; // sans zone : rien n'est lu ni ecrit
			const float32 evBase = r.evManuel > -100.f ? r.evManuel : (!r.expoAuto ? evScene : -1000.f);
			const int32 debBase = r.debruiter ? r.debruiteur : 0;
			const NkZrEffect e = NkZrSolve(zones, n, oeil, r.spp, r.adaptThreshold, evBase, debBase);
			if (!e.plafondPose && !e.qualitePosee && !e.evPose && !e.debruitagePose)
				return -1; // hors de toute zone : `r` n'est pas ecrit
			if (e.plafondPose)
				r.spp = e.plafond;
			if (e.qualitePosee) {
				r.adaptThreshold = e.qualite;
				if (e.qualite > 0.f && r.adaptPaquet <= 0)
					r.adaptPaquet = 4; // la qualite d'une zone se juge par paquets
			}
			if (e.evPose) {
				r.evManuel = e.ev;
				r.expoAuto = false;
			}
			if (e.debruitagePose) {
				r.debruiter = e.debruitage > 0;
				if (e.debruitage > 0)
					r.debruiteur = e.debruitage;
			}
			return e.dominante;
		}

		// ── D. LE FORMAT ───────────────────────────────────────────────────────────────
		int32 NkZrWriteLine(const NkZrZone &z, char *buf, int32 cap) {
			if (!buf || cap <= 0)
				return -1;
			// le nom : un mot (les blancs deviennent _), « zone » s'il est vide
			char name[64];
			int32 k = 0;
			for (; z.name[k] && k < 63; ++k)
				name[k] =
					(z.name[k] == ' ' || z.name[k] == '\t' || z.name[k] == '\r' || z.name[k] == '\n') ? '_' : z.name[k];
			name[k] = 0;
			int32 n = NkSnprintf(buf, (usize)cap, "zone %s centre %.9g %.9g %.9g demi %.9g %.9g %.9g",
								 k ? name : "zone", (double)z.centre[0], (double)z.centre[1], (double)z.centre[2],
								 (double)z.half[0], (double)z.half[1], (double)z.half[2]);
			auto added = [&](int32 m) {
				if (n >= 0)
					n = (m < 0 || n + m >= cap) ? -1 : n + m;
			};
			if (n >= cap)
				n = -1;
			if (n >= 0 && (z.rotation[0] != 0.f || z.rotation[1] != 0.f || z.rotation[2] != 0.f))
				added(NkSnprintf(buf + n, (usize)(cap - n), " rotation %.9g %.9g %.9g", (double)z.rotation[0],
								 (double)z.rotation[1], (double)z.rotation[2]));
			if (n >= 0 && z.fade > 0.f && !MutFormat()) // contre-epreuve : le fondu n'est plus ecrit
				added(NkSnprintf(buf + n, (usize)(cap - n), " fondu %.9g", (double)z.fade));
			if (n >= 0 && z.priorite != 0)
				added(NkSnprintf(buf + n, (usize)(cap - n), " priorite %d", (int)z.priorite));
			if (n >= 0 && z.qualite >= 0.f)
				added(NkSnprintf(buf + n, (usize)(cap - n), " qualite %.9g", (double)z.qualite));
			if (n >= 0 && z.plafond > 0)
				added(NkSnprintf(buf + n, (usize)(cap - n), " plafond %d", (int)z.plafond));
			if (n >= 0 && z.ev > -100.f)
				added(NkSnprintf(buf + n, (usize)(cap - n), " ev %.9g", (double)z.ev));
			if (n >= 0 && z.debruitage >= 0 && z.debruitage <= 3)
				added(NkSnprintf(buf + n, (usize)(cap - n), " debruitage %s", NkZrDenoiseName(z.debruitage)));
			return n;
		}

		bool NkZrReadLine(const char *line, NkZrZone &z, const char **error) {
			const char *bidon = nullptr;
			const char **err = error ? error : &bidon;
			*err = "";
			z = NkZrZone{};
			char word[64];
			const char *c = Word(line, word, 64);
			if (!Equal(word, "zone")) {
				*err = "la ligne ne commence pas par zone";
				return false;
			}
			c = Word(c, z.name, 64);
			if (!z.name[0]) {
				*err = "zone sans nom";
				return false;
			}
			bool centre = false, half = false, ok = true;
			for (;;) {
				c = Word(c, word, 64);
				if (!word[0])
					break;
				if (Equal(word, "centre") || Equal(word, "demi") || Equal(word, "rotation")) {
					float32 *v = Equal(word, "centre") ? z.centre : Equal(word, "demi") ? z.half : z.rotation;
					for (int32 k = 0; k < 3; ++k)
						c = Real(c, v[k], ok);
					centre = centre || Equal(word, "centre");
					half = half || Equal(word, "demi");
				} else if (Equal(word, "fondu"))
					c = Real(c, z.fade, ok);
				else if (Equal(word, "priorite"))
					c = Entier(c, z.priorite, ok);
				else if (Equal(word, "qualite"))
					c = Real(c, z.qualite, ok);
				else if (Equal(word, "plafond"))
					c = Entier(c, z.plafond, ok);
				else if (Equal(word, "ev"))
					c = Real(c, z.ev, ok);
				else if (Equal(word, "debruitage")) {
					char d[16];
					c = Word(c, d, 16);
					z.debruitage = -2;
					for (int32 k = 0; k < 4; ++k)
						if (Equal(d, NkZrDenoiseName(k)))
							z.debruitage = k;
					if (z.debruitage < -1) {
						*err = "debruitage inconnu (aucun, ancien, svgf, oidn)";
						return false;
					}
				} else {
					*err = "mot inconnu dans la ligne zone";
					return false;
				}
				if (!ok) {
					*err = "nombre attendu";
					return false;
				}
			}
			if (!centre || !half) {
				*err = "centre et demi sont obligatoires";
				return false;
			}
			if (!(z.half[0] > 0.f && z.half[1] > 0.f && z.half[2] > 0.f)) {
				*err = "les demi-tailles doivent etre positives";
				return false;
			}
			if (z.fade < 0.f || z.plafond < 0) {
				*err = "fondu et plafond ne sont pas negatifs";
				return false;
			}
			return true;
		}

		int32 NkZrReadText(const char *text, NkVector<NkZrZone> &zones) {
			zones.Clear();
			if (!text)
				return 0;
			const char *c = text;
			char line[1024];
			int32 numero = 0;
			while (*c) {
				int32 n = 0;
				while (*c && *c != '\n') {
					if (n + 1 < (int32)sizeof(line))
						line[n++] = *c;
					++c;
				}
				if (*c == '\n')
					++c;
				line[n] = 0;
				++numero;
				char word[16];
				(void)Word(line, word, 16);
				if (!Equal(word, "zone"))
					continue;
				NkZrZone z;
				const char *err = nullptr;
				if (NkZrReadLine(line, z, &err))
					zones.PushBack(z);
				else
					NkPrintfOutput("[zones-reglage] ligne %d ECARTEE : %s\n", (int)numero, err ? err : "?");
			}
			return (int32)zones.Size();
		}

		void NkZrCapturer(const NkZrZone *zones, int32 n, NkArchive &rendered) {
			if (!zones || n <= 0)
				return; // un document sans zone s'ecrit comme avant
			NkVector<NkArchive> tab;
			for (int32 i = 0; i < n; ++i) {
				const NkZrZone &z = zones[i];
				NkArchive o;
				o.SetString("nom", z.name);
				const char *keys[9] = {"cx", "cy", "cz", "dx", "dy", "dz", "rx", "ry", "rz"};
				for (int32 k = 0; k < 3; ++k) {
					o.SetFloat32(keys[k], z.centre[k]);
					o.SetFloat32(keys[3 + k], z.half[k]);
					o.SetFloat32(keys[6 + k], z.rotation[k]);
				}
				if (!MutFormat()) // contre-epreuve : le fondu n'est plus ecrit
					o.SetFloat32("fondu", z.fade);
				o.SetInt32("priorite", z.priorite);
				o.SetFloat32("qualite", z.qualite);
				o.SetInt32("plafond", z.plafond);
				o.SetFloat32("ev", z.ev);
				o.SetInt32("debruitage", z.debruitage);
				tab.PushBack(o);
			}
			NkArchive zr;
			zr.SetInt32("version", 1);
			zr.SetObjectArray("zones", tab);
			rendered.SetObject("zonesReglage", zr);
		}

		int32 NkZrRestaurer(const NkArchive &rendered, NkVector<NkZrZone> &zones) {
			zones.Clear();
			NkArchive zr;
			if (!rendered.GetObject("zonesReglage", zr))
				return 0; // un document sans zone (ou d'avant) : aucune
			NkVector<NkArchive> tab;
			if (!zr.GetObjectArray("zones", tab))
				return 0;
			for (usize i = 0; i < tab.Size(); ++i) {
				const NkArchive &o = tab[i];
				NkZrZone z;
				NkString s;
				if (o.GetString("nom", s)) {
					int32 k = 0;
					for (; k < 63 && s.CStr()[k]; ++k)
						z.name[k] = s.CStr()[k];
					z.name[k] = 0;
				}
				nk_float32 f = 0.f;
				nk_int32 v = 0;
				const char *keys[9] = {"cx", "cy", "cz", "dx", "dy", "dz", "rx", "ry", "rz"};
				for (int32 k = 0; k < 3; ++k) {
					if (o.GetFloat32(keys[k], f))
						z.centre[k] = (float32)f;
					if (o.GetFloat32(keys[3 + k], f))
						z.half[k] = (float32)f;
					if (o.GetFloat32(keys[6 + k], f))
						z.rotation[k] = (float32)f;
				}
				if (o.GetFloat32("fondu", f))
					z.fade = (float32)f;
				if (o.GetInt32("priorite", v))
					z.priorite = (int32)v;
				if (o.GetFloat32("qualite", f))
					z.qualite = (float32)f;
				if (o.GetInt32("plafond", v))
					z.plafond = (int32)v;
				if (o.GetFloat32("ev", f))
					z.ev = (float32)f;
				if (o.GetInt32("debruitage", v))
					z.debruitage = (int32)v;
				zones.PushBack(z);
			}
			return (int32)zones.Size();
		}

		// ── LE BANC ────────────────────────────────────────────────────────────────────
		namespace {
			// un tirage reproductible (xorshift64*) dans [0, 1[
			struct Alea {
					uint64 s;

					float32 U() {
						s ^= s >> 12;
						s ^= s << 25;
						s ^= s >> 27;
						return (float32)((float64)((s * 2685821657736338717ULL) >> 11) * (1.0 / 9007199254740992.0));
					}
			};

			// un quadrilatere (deux triangles) de normale n (comme NkRealisticRenderBench.cpp)
			void Quad(NkScArchviz &s, const float32 *a, const float32 *b, const float32 *c, const float32 *d,
					  const float32 *n, uint32 mat) {
				const uint32 base = (uint32)(s.P.Size() / 3u);
				const float32 *p[4] = {a, b, c, d};
				for (int32 k = 0; k < 4; ++k) {
					for (int32 q = 0; q < 3; ++q) {
						s.P.PushBack(p[k][q]);
						s.N.PushBack(n[q]);
					}
					s.UV.PushBack(0.f);
					s.UV.PushBack(0.f);
				}
				const uint32 t[6] = {0, 1, 2, 0, 2, 3};
				for (int32 k = 0; k < 6; ++k)
					s.sorting.PushBack(base + t[k]);
				s.triMat.PushBack(mat);
				s.triMat.PushBack(mat);
			}

			// un sol gris de 20 m, une boite claire d'un metre, le soleil et un ciel en degrade
			void Scene(NkScArchviz &s) {
				NkScMateriau sol, boite;
				sol.color[0] = sol.color[1] = sol.color[2] = 0.5f;
				sol.rugosite = 0.9f;
				boite.color[0] = boite.color[1] = boite.color[2] = 0.75f;
				boite.rugosite = 0.8f;
				s.mats.PushBack(sol);
				s.mats.PushBack(boite);
				{
					const float32 a[3] = {-10.f, 0.f, -10.f}, b[3] = {-10.f, 0.f, 10.f}, c[3] = {10.f, 0.f, 10.f},
								  d[3] = {10.f, 0.f, -10.f};
					const float32 n[3] = {0.f, 1.f, 0.f};
					Quad(s, a, b, c, d, n, 0);
				}
				const float32 x0 = -0.5f, x1 = 0.5f, y0 = 0.f, y1 = 1.f, z0 = -0.5f, z1 = 0.5f;
				const float32 v[8][3] = {{x0, y0, z0}, {x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0},
										 {x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}};
				const int32 f[6][4] = {{4, 5, 6, 7}, {1, 0, 3, 2}, {5, 1, 2, 6},
									   {0, 4, 7, 3}, {7, 6, 2, 3}, {0, 1, 5, 4}};
				const float32 nf[6][3] = {{0.f, 0.f, 1.f},	{0.f, 0.f, -1.f}, {1.f, 0.f, 0.f},
										  {-1.f, 0.f, 0.f}, {0.f, 1.f, 0.f},  {0.f, -1.f, 0.f}};
				for (int32 k = 0; k < 6; ++k)
					Quad(s, v[f[k][0]], v[f[k][1]], v[f[k][2]], v[f[k][3]], nf[k], 1);
				s.soleilDir[0] = 0.4f;
				s.soleilDir[1] = 0.8f;
				s.soleilDir[2] = 0.45f;
				s.soleilE = 60.f;
				for (int32 q = 0; q < 3; ++q) {
					s.sunColor[q] = 1.f;
					s.mn[q] = q == 1 ? 0.f : -10.f;
					s.mx[q] = q == 1 ? 1.f : 10.f;
				}
				const float32 zen[3] = {0.25f, 0.4f, 0.8f}, hor[3] = {0.7f, 0.78f, 0.9f};
				for (int32 q = 0; q < 3; ++q) {
					s.cielZenith[q] = zen[q];
					s.cielHorizon[q] = hor[q];
				}
				s.cielIntensite = 1.f;
			}

			// la luminance moyenne (0..1) d'une image PNG ; < 0 si elle ne se lit pas
			float64 MeanLum(const char *png) {
				NkImage im;
				if (!im.Load(png, 3) || !im.IsValid() || im.Channels() < 3)
					return -1.0;
				const int32 W = im.Width(), H = im.Height(), C = im.Channels();
				float64 s = 0.0;
				for (int32 y = 0; y < H; ++y) {
					const uint8 *p = im.RowPtr(y);
					for (int32 x = 0; x < W; ++x) {
						const uint8 *q = p + (usize)x * (usize)C;
						s += (0.2126 * q[0] + 0.7152 * q[1] + 0.0722 * q[2]) / 255.0;
					}
				}
				return W > 0 && H > 0 ? s / ((float64)W * (float64)H) : -1.0;
			}

			bool SameBytes(const char *a, const char *b) {
				const NkVector<nk_uint8> x = NkFile::ReadAllBytes(a), y = NkFile::ReadAllBytes(b);
				if (x.Size() == 0 || x.Size() != y.Size())
					return false;
				for (usize i = 0; i < x.Size(); ++i)
					if (x[i] != y[i])
						return false;
				return true;
			}
		} // namespace

		int32 NkZrBanc(const char *folder) {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[zones-banc] %-62s mesure %10.4f attendu %10.4f : %s\n", what, mesure, expected,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			const char *mu = env::GetEnvVar("NK_ADAPTATIF_MUTATION");
			NkPrintfOutput("[zones-banc] LE GRAIN PAR PAQUETS ET LES ZONES DE REGLAGE (processeur)%s%s\n",
						   mu ? " -- MUTATION " : "", mu ? mu : "");

			// ── 1. L'ESTIMATEUR, sur des pixels a variance connue ──
			// 1a. un pixel PLAT (variance nulle) s'arrete au minimum
			{
				NkAdCriterion c;
				c.threshold = 0.02f;
				c.minimum = 16;
				c.plafond = 1024;
				NkAdPixel p;
				int32 e = kNkAdActive;
				while (e == kNkAdActive) {
					NkAdAddPacket(p, 4.f * 0.5f, 4);
					e = NkAdState(p, c);
				}
				verdict(e == kNkAdConverge && p.n == 16.f, "1a. pixel plat : arrete au minimum (16 ech.)", (float64)p.n,
						16.0);
			}
			// 1b. un pixel BRUITE (luminance 1,5 U^4 : moyenne 0,3, ecart type 0,4 ; il faudrait (0,4 / (0,02 x
			// 0,3))^2, soit 4 444 echantillons) va au plafond de 1 024
			{
				NkAdCriterion c;
				c.threshold = 0.02f;
				c.minimum = 16;
				c.plafond = 1024;
				Alea a{0x9E3779B97F4A7C15ULL};
				int32 auPlafond = 0;
				for (int32 px = 0; px < 64; ++px) {
					NkAdPixel p;
					int32 e = kNkAdActive;
					while (e == kNkAdActive) {
						float32 s = 0.f;
						for (int32 j = 0; j < 4; ++j) {
							const float32 u = a.U();
							s += 1.5f * u * u * u * u;
						}
						NkAdAddPacket(p, s, 4);
						e = NkAdState(p, c);
					}
					auPlafond += (e == kNkAdPlafond && p.n == 1024.f) ? 1 : 0;
				}
				verdict(auPlafond == 64, "1b. pixels bruites (n attendu 4 444) : tous au plafond 1 024",
						(float64)auPlafond, 64.0);
			}
			// 1c. un pixel MOYEN (moyenne 1, ecart type 0,2 : somme de 12 uniformes) s'arrete pres de (0,2 / 0,02)^2 =
			// 100
			{
				NkAdCriterion c;
				c.threshold = 0.02f;
				c.minimum = 16;
				c.plafond = 1024;
				Alea a{0x1234567887654321ULL};
				NkVector<float32> arrets;
				int32 converges = 0;
				for (int32 px = 0; px < 400; ++px) {
					NkAdPixel p;
					int32 e = kNkAdActive;
					while (e == kNkAdActive) {
						float32 s = 0.f;
						for (int32 j = 0; j < 4; ++j) {
							float32 g = 0.f;
							for (int32 t = 0; t < 12; ++t)
								g += a.U();
							s += 1.f + 0.2f * (g - 6.f);
						}
						NkAdAddPacket(p, s, 4);
						e = NkAdState(p, c);
					}
					converges += e == kNkAdConverge ? 1 : 0;
					arrets.PushBack(p.n);
				}
				for (usize i = 1; i < arrets.Size(); ++i) // la mediane
					for (usize j = i; j > 0 && arrets[j] < arrets[j - 1]; --j) {
						const float32 t = arrets[j];
						arrets[j] = arrets[j - 1];
						arrets[j - 1] = t;
					}
				// l'arret au premier passage sous le seuil tombe un peu AVANT 100 (une estimation basse de la variance
				// arrete plus tot) : l'intervalle [70 ; 125] le tient, le minimum (16) et le plafond (1 024) en sont
				// loin
				const float64 med = (float64)arrets[arrets.Size() / 2];
				verdict(converges == 400 && med >= 70.0 && med <= 125.0,
						"1c. pixels moyens : mediane de l'arret pres de 100 ech.", med, 100.0);
			}
			// 1d. L'ESTIMATEUR SANS BIAIS, paquets de tailles INEGALES (1 a 8) : la variance d'un echantillon estimee,
			// en moyenne sur 2 000 pixels, retombe sur la vraie (0,04). Une formule non ponderee s'en ecarterait.
			{
				Alea a{0xA5A5A5A5DEADBEEFULL};
				float64 sum = 0.0;
				const int32 N = 2000;
				for (int32 px = 0; px < N; ++px) {
					NkAdPixel p;
					for (int32 j = 0; j < 12; ++j) {
						const int32 b = 1 + (int32)(a.U() * 8.f);
						float32 s = 0.f;
						for (int32 t = 0; t < b; ++t) {
							float32 g = 0.f;
							for (int32 u = 0; u < 12; ++u)
								g += a.U();
							s += 1.f + 0.2f * (g - 6.f);
						}
						NkAdAddPacket(p, s, b);
					}
					sum += (float64)NkAdSampleVariance(p);
				}
				const float64 v = sum / (float64)N;
				verdict(v > 0.04 * 0.95 && v < 0.04 * 1.05, "1d. variance estimee (paquets inegaux), moyenne sur 2 000",
						v, 0.04);
			}
			// 1e. LE MASQUE : une image 5 x 5 de pixels plats, le seul pixel central bruite ; apres le masque, le carre
			// 3 x 3 autour de lui reste actif (9 pixels), les autres sont arretes
			{
				NkAdCriterion c;
				c.threshold = 0.02f;
				c.minimum = 8;
				c.plafond = 1024;
				NkAdPixel px[25];
				for (int32 i = 0; i < 25; ++i)
					for (int32 j = 0; j < 4; ++j)
						NkAdAddPacket(px[i], i == 12 ? (j & 1 ? 8.f : 0.f) : 2.f, 4);
				uint8 m[25];
				const int32 nb = NkAdMask(px, 5, 5, c, m);
				const bool carre =
					m[6] && m[7] && m[8] && m[11] && m[12] && m[13] && m[16] && m[17] && m[18] && !m[0] && !m[24];
				verdict(nb == 9 && carre, "1e. masque : le pixel bruite et ses 8 voisins actifs", (float64)nb, 9.0);
			}

			// ── 2. LES ZONES ──
			// 2a. une BOITE TOURNEE de 30 degres autour de y : un point a l'interieur pres d'un coin (repere de la
			// boite (1,8 ; 0 ; 0,9)) est dedans ; la meme boite sans rotation le mettrait dehors (x = 2,009 > 2)
			{
				NkZrZone z;
				z.centre[0] = 2.f;
				z.centre[1] = 1.f;
				z.centre[2] = 3.f;
				z.half[0] = 2.f;
				z.half[1] = 1.5f;
				z.half[2] = 1.f;
				z.rotation[1] = 30.f;
				float32 R[9];
				NkScRotationEuler(z.rotation, R);
				const float32 loc[3] = {1.8f, 0.f, 0.9f}, locD[3] = {2.1f, 0.f, 0.f};
				float32 p[3], q[3];
				for (int32 k = 0; k < 3; ++k) {
					p[k] = z.centre[k] + R[k * 3] * loc[0] + R[k * 3 + 1] * loc[1] + R[k * 3 + 2] * loc[2];
					q[k] = z.centre[k] + R[k * 3] * locD[0] + R[k * 3 + 1] * locD[1] + R[k * 3 + 2] * locD[2];
				}
				NkZrZone rightSide = z;
				rightSide.rotation[1] = 0.f;
				const float32 wIn = NkZrWeights(z, p), wOut = NkZrWeights(z, q), wRight = NkZrWeights(rightSide, p);
				const float32 d = NkZrDistanceInterieure(z, p);
				verdict(wIn == 1.f && wOut == 0.f && wRight == 0.f && d > 0.099f && d < 0.101f,
						"2a. boite tournee : dedans 1, dehors 0, distance au bord 0,1 m", (float64)d, 0.1);
				// 2f. (18/12/2026) LES COINS DU VOLUME DANS LA VUE (NkZrCorners), boite tournee sur les trois
				// axes : chaque coin est SUR le bord que le rendu lit (distance 0 a 1e-4 pres), la diagonale vaut deux
				// fois la demi-diagonale, et le milieu des coins est le centre (NK_ADAPTATIF_MUTATION=coins : sans
				// rotation, ROUGE)
				NkZrZone zc = z;
				zc.rotation[0] = 10.f;
				zc.rotation[2] = -20.f;
				float32 co[24];
				NkZrCorners(zc, co);
				float32 worst = 0.f, mil[3] = {0.f, 0.f, 0.f};
				for (int32 k = 0; k < 8; ++k) {
					const float32 dk = NkZrDistanceInterieure(zc, &co[k * 3]);
					worst = (dk < 0.f ? -dk : dk) > worst ? (dk < 0.f ? -dk : dk) : worst;
					for (int32 a = 0; a < 3; ++a)
						mil[a] += co[k * 3 + a] * 0.125f;
				}
				const float32 dx = co[21] - co[0], dy = co[22] - co[1], dz = co[23] - co[2];
				const float32 diag = math::NkSqrt(dx * dx + dy * dy + dz * dz);
				const float32 expectedDiagonal =
					2.f * math::NkSqrt(zc.half[0] * zc.half[0] + zc.half[1] * zc.half[1] + zc.half[2] * zc.half[2]);
				const float32 ecMil = (mil[0] - zc.centre[0]) * (mil[0] - zc.centre[0]) +
									  (mil[1] - zc.centre[1]) * (mil[1] - zc.centre[1]) +
									  (mil[2] - zc.centre[2]) * (mil[2] - zc.centre[2]);
				verdict(worst < 1e-4f && diag > expectedDiagonal - 1e-4f && diag < expectedDiagonal + 1e-4f &&
							ecMil < 1e-8f,
						"2f. coins du volume (boite tournee sur trois axes) : sur le bord, diagonale, milieu",
						(float64)worst, 0.0);
			}
			// 2b. LE FONDU (1 m) : poids 0,5 sur la face, 0 a 0,5 m dehors, 1 a 0,5 m dedans, 0,84375 a 0,25 m dedans
			{
				NkZrZone z;
				z.half[0] = z.half[1] = z.half[2] = 2.f;
				z.fade = 1.f;
				const float32 face[3] = {2.f, 0.f, 0.f}, outsideIt[3] = {2.5f, 0.f, 0.f}, within[3] = {1.5f, 0.f, 0.f},
							  quarter[3] = {1.75f, 0.f, 0.f};
				const float32 a = NkZrWeights(z, face), b = NkZrWeights(z, outsideIt), c = NkZrWeights(z, within),
							  d = NkZrWeights(z, quarter);
				const bool ok = a > 0.4999f && a < 0.5001f && b == 0.f && c == 1.f && d > 0.8437f && d < 0.8438f;
				verdict(ok, "2b. fondu : 0,5 sur la face, 0 et 1 a 0,5 m, 0,84375 a 0,25 m", (float64)d, 0.84375);
			}
			// 2c. LE RECOUVREMENT : la maison (priorite 0, plafond 512) et la piece sombre dedans (priorite 1, plafond
			// 64, qualite 1 %, ev 7, oidn) ; la piece l'emporte chez elle, la maison ailleurs, la base hors des deux. A
			// priorite egale, la plus petite boite l'emporte.
			NkZrZone maison, piece;
			{
				const char m[] = "maison", pc[] = "piece_sombre";
				for (int32 k = 0; k < (int32)sizeof(m); ++k)
					maison.name[k] = m[k];
				for (int32 k = 0; k < (int32)sizeof(pc); ++k)
					piece.name[k] = pc[k];
				maison.half[0] = 10.f;
				maison.half[1] = 3.f;
				maison.half[2] = 8.f;
				maison.plafond = 512;
				piece.centre[0] = 6.f;
				piece.centre[1] = 1.5f;
				piece.centre[2] = 4.f;
				piece.half[0] = 2.f;
				piece.half[1] = 1.5f;
				piece.half[2] = 2.f;
				piece.priorite = 1;
				piece.plafond = 64;
				piece.qualite = 0.01f;
				piece.ev = 7.f;
				piece.debruitage = 3;
				const NkZrZone two[2] = {piece, maison}; // la piece d'abord dans le fichier : la priorite decide
				const float32 chezPiece[3] = {6.f, 1.5f, 4.f}, chezMaison[3] = {-5.f, 1.5f, 0.f},
							  outsideIt[3] = {30.f, 1.5f, 0.f};
				const NkZrEffect a = NkZrSolve(two, 2, chezPiece, 128, 0.f, 10.f, 2);
				const NkZrEffect b = NkZrSolve(two, 2, chezMaison, 128, 0.f, 10.f, 2);
				const NkZrEffect c = NkZrSolve(two, 2, outsideIt, 128, 0.f, 10.f, 2);
				const bool okA =
					a.plafond == 64 && a.qualite == 0.01f && a.ev == 7.f && a.debruitage == 3 && a.dominante == 0;
				const bool okB = b.plafond == 512 && b.plafondPose && !b.qualitePosee && b.ev == 10.f &&
								 b.debruitage == 2 && b.dominante == 1;
				const bool okC = !c.plafondPose && !c.qualitePosee && !c.evPose && !c.debruitagePose &&
								 c.plafond == 128 && c.dominante == -1;
				verdict(okA, "2c. piece sombre (priorite 1) : plafond 64, 1 %, ev 7, oidn", (float64)a.plafond, 64.0);
				verdict(okB, "2c. maison seule : plafond 512, le reste herite", (float64)b.plafond, 512.0);
				verdict(okC, "2c. hors des deux : la base (128), rien de pose", (float64)c.plafond, 128.0);
				NkZrZone egale = piece;
				egale.priorite = 0;
				const NkZrZone two2[2] = {egale, maison};
				const NkZrEffect d = NkZrSolve(two2, 2, chezPiece, 128, 0.f, 10.f, 2);
				verdict(d.plafond == 64 && d.dominante == 0, "2c. priorite egale : la plus petite boite au-dessus",
						(float64)d.plafond, 64.0);
			}
			// 2d. LE MELANGE dans le fondu : au poids 0,5 (sur la face), plafond (128 + 512) / 2 = 320 ; ev a mi-chemin
			{
				NkZrZone z;
				z.half[0] = z.half[1] = z.half[2] = 2.f;
				z.fade = 1.f;
				z.plafond = 512;
				z.ev = 6.f;
				const float32 face[3] = {2.f, 0.f, 0.f};
				const NkZrEffect e = NkZrSolve(&z, 1, face, 128, 0.f, 10.f, 2);
				verdict(e.plafond == 320 && e.ev > 7.999f && e.ev < 8.001f, "2d. fondu : plafond 320, ev 8 a mi-chemin",
						(float64)e.plafond, 320.0);
			}
			// 2e. L'APPLICATION aux reglages du traceur : sans zone et hors zone, rien n'est ecrit ; dans la piece,
			// tout
			{
				NkTcSettings base;
				base.spp = 128;
				base.evManuel = -1000.f;
				base.debruiter = true;
				base.debruiteur = 2;
				NkTcSettings r0 = base, r1 = base, r2 = base;
				const float32 outsideIt[3] = {30.f, 1.5f, 0.f}, chezPiece[3] = {6.f, 1.5f, 4.f};
				const NkZrZone two[2] = {piece, maison};
				const int32 i0 = NkZrAppliquer(two, 0, chezPiece, r0, 10.f);
				const int32 i1 = NkZrAppliquer(two, 2, outsideIt, r1, 10.f);
				const int32 i2 = NkZrAppliquer(two, 2, chezPiece, r2, 10.f);
				auto sameOnes = [&](const NkTcSettings &a) {
					return a.spp == base.spp && a.adaptThreshold == base.adaptThreshold &&
						   a.adaptPaquet == base.adaptPaquet && a.evManuel == base.evManuel &&
						   a.expoAuto == base.expoAuto && a.debruiter == base.debruiter &&
						   a.debruiteur == base.debruiteur;
				};
				verdict(i0 == -1 && sameOnes(r0), "2e. sans zone : reglages intouches", (float64)i0, -1.0);
				verdict(i1 == -1 && sameOnes(r1), "2e. hors zone : reglages intouches", (float64)i1, -1.0);
				const bool ok2 = i2 == 0 && r2.spp == 64 && r2.adaptThreshold == 0.01f && r2.adaptPaquet == 4 &&
								 r2.evManuel == 7.f && !r2.expoAuto && r2.debruiter && r2.debruiteur == 3;
				verdict(ok2, "2e. dans la piece : spp 64, seuil 1 %, paquets 4, ev 7, oidn", (float64)r2.spp, 64.0);
			}

			// ── 3. LE FORMAT ──
			{
				NkZrZone a = piece, b = maison, c;
				a.rotation[0] = 0.1f;
				a.rotation[1] = 33.333333f;
				a.fade = 0.75f;
				b.centre[0] = -2.75e-3f;
				b.centre[2] = 1234.5678f;
				b.qualite = 0.f;
				const char cn[] = "salle a manger";
				for (int32 k = 0; k < (int32)sizeof(cn); ++k)
					c.name[k] = cn[k];
				c.centre[0] = 1.f / 3.f;
				c.half[0] = 0.1f;
				c.half[1] = 1e-3f;
				c.half[2] = 7.f;
				c.debruitage = 0;
				c.fade = 2.f;
				const NkZrZone three[3] = {a, b, c};
				// 3a. le texte de l'assemblage : des lignes `partie` et des commentaires autour, puis la relecture
				NkString text("# AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen\nscene essai\n"
							  "partie sol forme maillage fichier sol.nkgeo origine 0 0 0\n");
				bool written = true;
				for (int32 i = 0; i < 3; ++i) {
					char l[512];
					const int32 n = NkZrWriteLine(three[i], l, (int32)sizeof(l));
					written = written && n > 0;
					text += l;
					text += "\n";
				}
				text += "partie mur forme maillage fichier mur.nkgeo origine 1 0 0\n";
				NkVector<NkZrZone> relues;
				const int32 nr = NkZrReadText(text.CStr(), relues);
				NkZrZone cExpected = c;
				for (int32 k = 0; cExpected.name[k]; ++k)
					if (cExpected.name[k] == ' ')
						cExpected.name[k] = '_'; // le nom est un mot dans le texte
				const bool ok = written && nr == 3 && NkZrEgales(relues[0], a) && NkZrEgales(relues[1], b) &&
								NkZrEgales(relues[2], cExpected);
				verdict(ok, "3a. texte : trois zones ecrites puis relues AU BIT", (float64)nr, 3.0);
				// 3b. une scene d'avant (sans ligne zone) : aucune zone ; une ligne fausse est ecartee, pas lue a
				// moitie
				NkVector<NkZrZone> none;
				const int32 n0 = NkZrReadText("scene x\npartie a forme maillage fichier a.nkgeo origine 0 0 0\n", none);
				const int32 n1 = NkZrReadText(
					"zone z centre 0 0 0 demi 1 0 1\nzone y centre 0 0 0\nzone w centre 1 2 3 demi 1 1 1 lumiere 3\n",
					none);
				verdict(n0 == 0 && n1 == 0, "3b. scene sans zone : 0 ; trois lignes fausses ecartees",
						(float64)(n0 + n1), 0.0);
				// 3c. le document JSON : capture, ecriture, relecture, restauration -- au bit
				NkArchive rendered;
				rendered.SetFloat32("ambiance", 0.3f);
				const NkString before = NkJSONWriter::WriteArchive(rendered, true, 2);
				NkZrCapturer(three, 0, rendered);
				const NkString withoutZone = NkJSONWriter::WriteArchive(rendered, true, 2);
				verdict(before == withoutZone, "3c. JSON sans zone : document identique a l'octet",
						(float64)withoutZone.Length(), (float64)before.Length());
				NkZrCapturer(three, 3, rendered);
				const NkString json = NkJSONWriter::WriteArchive(rendered, true, 2);
				NkArchive readBack;
				NkString err;
				const bool lu = NkJSONReader::ReadArchive(NkStringView(json.CStr()), readBack, &err);
				NkVector<NkZrZone> zj;
				const int32 nj = lu ? NkZrRestaurer(readBack, zj) : -1;
				const bool okj = nj == 3 && NkZrEgales(zj[0], a) && NkZrEgales(zj[1], b) && NkZrEgales(zj[2], c);
				verdict(okj, "3c. JSON : trois zones capturees puis restaurees AU BIT", (float64)nj, 3.0);
				NkArchive vieux;
				vieux.SetFloat32("ambiance", 0.3f);
				const int32 nv = NkZrRestaurer(vieux, zj);
				verdict(nv == 0 && zj.Size() == 0, "3c. JSON d'avant (sans zonesReglage) : aucune zone", (float64)nv,
						0.0);
			}

			// ── 4. LE TRACEUR DU PROCESSEUR, sur une petite scene programmee ──
			{
				const char *dos = (folder && folder[0]) ? folder : "logs/banc_zones_reglage";
				(void)NkDirectory::CreateRecursive(dos);
				NkScArchviz s;
				Scene(s);
				NkTcStats st;
				if (!NkTcPreparer(s, nullptr, &st)) {
					verdict(false, "4. scene preparee par le traceur", 0.0, 1.0);
				} else {
					NkTcCamera cam;
					const float32 oeil[3] = {-3.5f, 0.8f, 1.2f}, target[3] = {0.f, 0.45f, 0.f};
					for (int32 q = 0; q < 3; ++q) {
						cam.oeil[q] = oeil[q];
						cam.target[q] = target[q];
					}
					cam.focaleMM = 40.f;
					cam.L = 64;
					cam.H = 36;
					NkTcSettings r0;
					r0.spp = 16;
					r0.debruiter = false;
					// une image en demi-teintes (luminance moyenne vers 0,5) : a l'EV de la scene (10), elle sortait
					// presque blanche (0,91 au premier essai), et le blanc cache un ecart de moyenne
					r0.evManuel = 12.5f;
					char pa[600], pb[600], pc[600];
					NkSnprintf(pa, sizeof(pa), "%s/sans_zone.png", dos);
					NkSnprintf(pb, sizeof(pb), "%s/zone_loin.png", dos);
					NkSnprintf(pc, sizeof(pc), "%s/zone_vide.png", dos);
					// 4a. sans zone, zone loin de l'oeil, liste de zones vide : la MEME image, a l'octet
					NkZrZone loin;
					loin.centre[0] = 50.f;
					loin.plafond = 4;
					loin.qualite = 0.05f;
					loin.ev = 3.f;
					loin.debruitage = 3;
					NkTcSettings rb = r0, rc = r0;
					const int32 ib = NkZrAppliquer(&loin, 1, cam.oeil, rb, s.expositionEV);
					const int32 ic = NkZrAppliquer(&loin, 0, cam.oeil, rc, s.expositionEV);
					const bool ra = NkTcRendre(cam, r0, pa, &st);
					const bool rbOk = NkTcRendre(cam, rb, pb, &st);
					const bool rcOk = NkTcRendre(cam, rc, pc, &st);
					const bool sameOnes =
						ra && rbOk && rcOk && ib == -1 && ic == -1 && SameBytes(pa, pb) && SameBytes(pa, pc);
					verdict(sameOnes, "4a. traceur : sans zone = zone loin = liste vide (octets)", sameOnes ? 1.0 : 0.0,
							1.0);
					// 4b. une zone AUTOUR DE L'OEIL (plafond 8) : le traceur s'arrete a 8 echantillons par pixel
					NkZrZone ici;
					for (int32 q = 0; q < 3; ++q)
						ici.centre[q] = oeil[q];
					ici.plafond = 8;
					NkTcSettings rz = r0;
					char pz[600];
					NkSnprintf(pz, sizeof(pz), "%s/zone_oeil.png", dos);
					(void)NkZrAppliquer(&ici, 1, cam.oeil, rz, s.expositionEV);
					const bool rzOk = NkTcRendre(cam, rz, pz, &st);
					verdict(rzOk && st.sppFaits == 8, "4b. traceur : zone sur l'oeil, plafond 8 lu",
							(float64)st.sppFaits, 8.0);
					// 4c. LES PAQUETS dans le traceur : seuil 3 %, plafond 512 -- moins de la moitie des echantillons
					// du rendu uniforme, et la meme image en moyenne (a 2 %) ; le ciel lisse s'arrete tot, le sol
					// bruite non
					NkTcSettings ru = r0, rp = r0;
					ru.spp = 512;
					rp.spp = 512;
					rp.adaptThreshold = 0.03f;
					rp.adaptMin = 16;
					rp.adaptPaquet = 4;
					char pu[600], pp[600];
					NkSnprintf(pu, sizeof(pu), "%s/uniforme_512.png", dos);
					NkSnprintf(pp, sizeof(pp), "%s/paquets_3pc.png", dos);
					NkTcStats su, sp;
					const bool ruOk = NkTcRendre(cam, ru, pu, &su);
					const bool rpOk = NkTcRendre(cam, rp, pp, &sp);
					const float64 lu = ruOk ? MeanLum(pu) : -1.0, lp = rpOk ? MeanLum(pp) : -1.0;
					NkPrintfOutput("[zones-banc] 4c. uniforme : %.1f ech./pixel, %.0f ms ; paquets : %.1f ech./pixel "
								   "en moyenne, %d pixel(s) au "
								   "plafond, %.0f ms ; luminance moyenne %.4f contre %.4f\n",
								   (double)su.meanSpp, su.msRender, (double)sp.meanSpp, (int)sp.pixelsPlafond,
								   sp.msRender, lp, lu);
					verdict(rpOk && sp.meanSpp < 0.5f * 512.f,
							"4c. paquets : echantillons moyens < la moitie du plafond", (float64)sp.meanSpp, 256.0);
					const float64 deviation = (lu > 0.0 && lp > 0.0) ? (lp - lu) / lu : 1.0;
					verdict(deviation > -0.02 && deviation < 0.02,
							"4c. paquets : meme luminance moyenne (ecart relatif)", deviation, 0.0);
				}
			}

			NkPrintfOutput("[zones-banc] BANC DU GRAIN PAR PAQUETS ET DES ZONES DE REGLAGE : %s (%d echec(s))\n",
						   failures == 0 ? "VERT" : "ROUGE", (int)failures);
			NkFflush(NkStdStream::NK_StdStream_Output);
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
