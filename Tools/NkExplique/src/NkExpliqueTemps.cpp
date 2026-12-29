// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Tools/NkExplique/src/NkExpliqueTemps.cpp : les temps, la caméra, les mouvements, la projection et les mots (voir
// NkExpliqueTemps.h).
// =============================================================================
#include "NkExpliqueTemps.h"
#include "NkExpliqueMutation.h"

#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace explique {

		namespace {

			int32 Arrondi(float32 v) {
				return (int32)(v >= 0.f ? v + 0.5f : v - 0.5f);
			}

			bool MemeNom(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			// La valeur de la clé k pour la composante c (0..2 l'œil, 3..5 la cible, 6 la focale).
			float32 Valeur(const CleCamera &k, int32 c) {
				return c < 3 ? k.oeil[c] : (c < 6 ? k.cible[c - 3] : k.focale);
			}

			// La tangente (par seconde) de la clé i : Catmull-Rom à temps non uniformes ; nulle aux bouts et aux arrêts.
			float32 Tangente(const NkVector<CleCamera> &K, usize i, int32 c) {
				if (i == 0 || i + 1 >= K.Size() || K[i].arret)
					return 0.f;
				const float32 dt = K[i + 1].t - K[i - 1].t;
				return dt > 1e-6f ? (Valeur(K[i + 1], c) - Valeur(K[i - 1], c)) / dt : 0.f;
			}

			// Le nombre de caractères (UTF-8) d'un mot : son poids dans le partage du temps d'un « dit ».
			int32 Caracteres(const char *s) {
				int32 n = 0;
				for (; *s; ++s)
					if (((uint8)*s & 0xC0u) != 0x80u)
						++n;
				return n;
			}

		} // namespace

		int32 ImagesDuPlan(const Gabarit &g, const Plan &p) {
			const int32 n = Arrondi(p.duree * (float32)g.ips);
			return n < 1 ? 1 : n;
		}

		int32 ImagesTotales(const Gabarit &g) {
			int32 n = 0;
			for (usize i = 0; i < g.plans.Size(); ++i)
				n += ImagesDuPlan(g, g.plans[i]);
			return n;
		}

		Instant InstantDe(const Gabarit &g, int32 image) {
			Instant r;
			int32 reste = image;
			for (usize i = 0; i < g.plans.Size(); ++i) {
				const int32 n = ImagesDuPlan(g, g.plans[i]);
				if (reste < n || i + 1 == g.plans.Size()) {
					r.plan = (int32)i;
					r.imageDansPlan = reste;
					r.tPlan = (float32)reste / (float32)g.ips;
					r.t = g.plans[i].debut + r.tPlan;
					return r;
				}
				reste -= n;
			}
			return r;
		}

		float32 Doux(float32 x) {
			if (x <= 0.f)
				return 0.f;
			if (x >= 1.f)
				return 1.f;
			// « smootherstep » : vitesse ET accélération nulles aux deux bouts (un départ et un arrêt sans à-coup)
			return x * x * x * (x * (x * 6.f - 15.f) + 10.f);
		}

		void CameraA(const Groupe &gr, float32 t, float32 oeil[3], float32 cible[3], float32 &focale) {
			const NkVector<CleCamera> &K = gr.cles;
			float32 v[7];
			if (K.Size() == 0) {
				for (int32 c = 0; c < 7; ++c)
					v[c] = 0.f;
				v[6] = 50.f;
			} else if (t <= K[0].t || K.Size() == 1) {
				for (int32 c = 0; c < 7; ++c)
					v[c] = Valeur(K[0], c);
			} else if (t >= K[K.Size() - 1].t) {
				for (int32 c = 0; c < 7; ++c)
					v[c] = Valeur(K[K.Size() - 1], c);
			} else {
				usize i = 0;
				while (i + 1 < K.Size() && K[i + 1].t <= t)
					++i;
				const float32 h = K[i + 1].t - K[i].t;
				const float32 s = h > 1e-6f ? (t - K[i].t) / h : 1.f;
				// MUTATION camera-marches : la caméra saute de clé en clé, sans courbe (le banc doit le voir)
				if (Mute("camera-marches")) {
					for (int32 c = 0; c < 7; ++c)
						v[c] = Valeur(K[i], c);
				} else {
					const float32 s2 = s * s, s3 = s2 * s;
					const float32 h00 = 2.f * s3 - 3.f * s2 + 1.f, h10 = s3 - 2.f * s2 + s;
					const float32 h01 = -2.f * s3 + 3.f * s2, h11 = s3 - s2;
					for (int32 c = 0; c < 7; ++c)
						v[c] = h00 * Valeur(K[i], c) + h10 * h * Tangente(K, i, c) + h01 * Valeur(K[i + 1], c) +
							   h11 * h * Tangente(K, i + 1, c);
				}
			}
			for (int32 a = 0; a < 3; ++a) {
				oeil[a] = v[a];
				cible[a] = v[3 + a];
			}
			focale = v[6];
		}

		void DecalageA(const Groupe &gr, const char *partie, float32 t, float32 d[3]) {
			float32 cur[3] = {0.f, 0.f, 0.f};
			for (usize i = 0; i < gr.mouvements.Size(); ++i) {
				const Mouvement &mv = gr.mouvements[i];
				if (!MemeNom(mv.partie, partie))
					continue;
				if (t <= mv.t0)
					break;
				if (t >= mv.t1) {
					// MUTATION decalage-non-garde : la partie ne garde pas son décalage après le mouvement
					if (!Mute("decalage-non-garde"))
						for (int32 a = 0; a < 3; ++a)
							cur[a] = mv.d[a];
					continue;
				}
				const float32 e = Doux((t - mv.t0) / (mv.t1 - mv.t0));
				for (int32 a = 0; a < 3; ++a)
					cur[a] = cur[a] + (mv.d[a] - cur[a]) * e;
				break;
			}
			for (int32 a = 0; a < 3; ++a)
				d[a] = cur[a];
		}

		bool Projeter(const float32 oeil[3], const float32 cible[3], float32 focale, int32 l, int32 h, const float32 p[3],
					  float32 &x, float32 &y) {
			// le repère de la caméra : avant f (vers la cible), droite r = f x haut, haut u = r x f (haut du monde : +Y)
			float32 f[3] = {cible[0] - oeil[0], cible[1] - oeil[1], cible[2] - oeil[2]};
			float32 nf = math::NkSqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
			if (nf < 1e-6f)
				return false;
			for (int32 a = 0; a < 3; ++a)
				f[a] /= nf;
			float32 r[3] = {-f[2], 0.f, f[0]}; // f x (0, 1, 0)
			const float32 nr = math::NkSqrt(r[0] * r[0] + r[2] * r[2]);
			if (nr < 1e-6f)
				return false; // la caméra regarde à la verticale : le repère n'est pas défini (l'atelier borne à 89°)
			r[0] /= nr;
			r[2] /= nr;
			const float32 u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
			const float32 v[3] = {p[0] - oeil[0], p[1] - oeil[1], p[2] - oeil[2]};
			const float32 z = v[0] * f[0] + v[1] * f[1] + v[2] * f[2];
			if (z <= 1e-4f)
				return false;
			const float32 xc = v[0] * r[0] + v[1] * r[1] + v[2] * r[2];
			const float32 yc = v[0] * u[0] + v[1] * u[1] + v[2] * u[2];
			// l'angle vertical de la focale (capteur de 36 mm) : tan(a/2) = 18 / focale
			const float32 tanDemi = 18.f / (focale > 0.f ? focale : 50.f);
			// MUTATION projection-sans-aspect : l'image est traitée comme carrée (le banc doit le voir)
			const float32 aspect = Mute("projection-sans-aspect") ? 1.f : (float32)l / (float32)h;
			const float32 xn = xc / (z * tanDemi * aspect), yn = yc / (z * tanDemi);
			x = (xn + 1.f) * 0.5f * (float32)l;
			y = (1.f - yn) * 0.5f * (float32)h;
			return true;
		}

		void CouperMots(const Element &e, Mots &out) {
			out.mots.Clear();
			out.debut.Clear();
			out.morceau.Clear();
			NkVector<int32> poids;
			int32 morceau = 0, total = 0;
			const char *s = e.texte.CStr();
			char mot[256];
			while (*s) {
				while (*s == ' ')
					++s;
				if (!*s)
					break;
				int32 n = 0;
				while (*s && *s != ' ' && n < 255)
					mot[n++] = *s++;
				mot[n] = 0;
				if (n == 1 && mot[0] == '|') {
					if (out.mots.Size() > 0)
						++morceau;
					continue;
				}
				out.mots.PushBack(NkString(mot));
				out.morceau.PushBack(morceau);
				const int32 w = Caracteres(mot) + 2; // une courte pause entre deux mots
				poids.PushBack(w);
				total += w;
			}
			int32 cumul = 0;
			for (usize k = 0; k < out.mots.Size(); ++k) {
				out.debut.PushBack(e.t0 + (e.t1 - e.t0) * (float32)cumul / (float32)(total > 0 ? total : 1));
				cumul += poids[k];
			}
		}

		int32 MotCourant(const Mots &m, float32 tPlan) {
			int32 k = -1;
			for (usize i = 0; i < m.debut.Size(); ++i)
				if (m.debut[i] <= tPlan + 1e-5f)
					k = (int32)i;
			// MUTATION mot-fige : le premier mot reste le mot courant (le banc doit le voir)
			if (k > 0 && Mute("mot-fige"))
				k = 0;
			return k;
		}

	} // namespace explique
} // namespace nkentseu
