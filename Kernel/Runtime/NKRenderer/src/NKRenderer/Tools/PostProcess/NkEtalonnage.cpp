// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkEtalonnage.cpp — (02/12/2026, temps-reel-realiste-24) l'etalonnage des couleurs : voir NkEtalonnage.h.
#include "NKRenderer/Tools/PostProcess/NkEtalonnage.h"
#include "NKRenderer/Tools/PostProcess/NkLireReel.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkSortie.h"
#include "NKThreading/NkMutex.h" // (trr25) la table du traceur final, gardee sous un verrou

namespace nkentseu {
	namespace renderer {

		namespace {

			// la contre-epreuve du banc : la saturation et la courbe maitresse ignorees
			bool EtalonnageMutation() {
				static const bool sMutation = env::GetEnvVar("NK_ETALONNAGE_MUTATION") != nullptr;
				return sMutation;
			}

			// borne a [0, 1] ; un NaN (aucune comparaison vraie) devient 0
			float32 Borne01(float32 v) {
				if (!(v > 0.f))
					return 0.f;
				return v < 1.f ? v : 1.f;
			}

			float32 Positif(float32 v) {
				return (v > 0.f) ? v : 0.f; // NaN -> 0
			}

			float32 Abs(float32 v) {
				return v < 0.f ? -v : v;
			}

			// (archviz-photos-30) le passage lisse de a a b (0 sous a, 1 au-dessus de b)
			float32 Lisse(float32 a, float32 b, float32 x) {
				float32 t = (x - a) / (b - a);
				t = !(t > 0.f) ? 0.f : (t < 1.f ? t : 1.f);
				return t * t * (3.f - 2.f * t);
			}

			// sRGB (IEC 61966-2-1)
			float32 Encoder(float32 x) {
				x = Borne01(x);
				return x <= 0.0031308f ? 12.92f * x : 1.055f * math::NkPow(x, 1.f / 2.4f) - 0.055f;
			}

			float32 Decoder(float32 x) {
				x = Borne01(x);
				return x <= 0.04045f ? x / 12.92f : math::NkPow((x + 0.055f) / 1.055f, 2.4f);
			}

			// la table 3D lue en trilineaire : `donnees` taille^3 entrees de `pas` reels (3 : .cube ; 4 : table cuite)
			void Trilineaire(const float32 *donnees, uint32 taille, uint32 pas, const float32 entree[3], float32 sortie[3]) {
				const float32 m = (float32)(taille - 1u);
				uint32 i0[3], i1[3];
				float32 f[3];
				for (uint32 k = 0; k < 3u; ++k) {
					const float32 x = Borne01(entree[k]) * m;
					uint32 a = (uint32)x;
					if (a >= taille - 1u)
						a = taille - 2u;
					i0[k] = a;
					i1[k] = a + 1u;
					f[k] = x - (float32)a;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					float32 acc = 0.f;
					for (uint32 coin = 0; coin < 8u; ++coin) {
						const uint32 ir = (coin & 1u) ? i1[0] : i0[0];
						const uint32 ig = (coin & 2u) ? i1[1] : i0[1];
						const uint32 ib = (coin & 4u) ? i1[2] : i0[2];
						const float32 w = ((coin & 1u) ? f[0] : 1.f - f[0]) * ((coin & 2u) ? f[1] : 1.f - f[1]) *
										  ((coin & 4u) ? f[2] : 1.f - f[2]);
						acc += w * donnees[((ib * taille + ig) * taille + ir) * pas + c];
					}
					sortie[c] = acc;
				}
			}

			bool EstEspace(char c) {
				return c == ' ' || c == '\t' || c == '\r';
			}

			bool MemeMot(const char *a, usize na, const char *b) {
				usize i = 0;
				for (; i < na && b[i]; ++i)
					if (a[i] != b[i])
						return false;
				return i == na && b[i] == 0;
			}

			void Ecrire(char *erreur, usize nErreur, const char *texte) {
				if (!erreur || nErreur == 0)
					return;
				usize i = 0;
				for (; texte && texte[i] && i + 1 < nErreur; ++i)
					erreur[i] = texte[i];
				erreur[i] = 0;
			}

			// un mot de la ligne [p, fin) : saute les espaces ; rend sa longueur (0 : plus de mot)
			usize MotSuivant(const char *&p, const char *fin, const char *&mot) {
				while (p < fin && EstEspace(*p))
					++p;
				mot = p;
				while (p < fin && !EstEspace(*p))
					++p;
				return (usize)(p - mot);
			}

			bool LireNombre(const char *mot, usize n, float32 &v) {
				char tampon[48];
				if (n == 0 || n >= sizeof(tampon))
					return false;
				for (usize i = 0; i < n; ++i)
					tampon[i] = mot[i];
				tampon[n] = 0;
				return NkLireReelSigne(tampon, v);
			}

		} // namespace

		bool NkCourbeTons::EstIdentite() const {
			if (n < 2u)
				return true;
			for (uint32 i = 0; i < n && i < 8u; ++i)
				if (Abs(p[i].x - p[i].y) > 1e-6f)
					return false;
			return true;
		}

		float32 NkCourbeTons::Evaluer(float32 x) const {
			x = Borne01(x);
			const uint32 m = n < 8u ? n : 8u;
			if (m < 2u)
				return x;
			// les abscisses doivent croitre strictement : sinon, la courbe est ignoree (l'identite), jamais une division par 0
			for (uint32 k = 0; k + 1u < m; ++k)
				if (!(p[k + 1u].x > p[k].x))
					return x;
			if (x <= p[0].x)
				return Borne01(p[0].y);
			if (x >= p[m - 1u].x)
				return Borne01(p[m - 1u].y);
			// pentes de Fritsch-Carlson (une courbe monotone le reste)
			float32 d[8], t[8];
			for (uint32 k = 0; k + 1u < m; ++k)
				d[k] = (p[k + 1u].y - p[k].y) / (p[k + 1u].x - p[k].x);
			t[0] = d[0];
			t[m - 1u] = d[m - 2u];
			for (uint32 k = 1; k + 1u < m; ++k)
				t[k] = (d[k - 1u] * d[k] <= 0.f) ? 0.f : 0.5f * (d[k - 1u] + d[k]);
			for (uint32 k = 0; k + 1u < m; ++k) {
				if (Abs(d[k]) < 1e-12f) {
					t[k] = 0.f;
					t[k + 1u] = 0.f;
					continue;
				}
				const float32 a = t[k] / d[k], b = t[k + 1u] / d[k];
				const float32 s = a * a + b * b;
				if (s > 9.f) {
					const float32 r = 3.f / math::NkSqrt(s);
					t[k] = r * a * d[k];
					t[k + 1u] = r * b * d[k];
				}
			}
			uint32 k = 0;
			while (k + 2u < m && x > p[k + 1u].x)
				++k;
			const float32 h = p[k + 1u].x - p[k].x;
			const float32 u = (x - p[k].x) / h;
			const float32 u2 = u * u, u3 = u2 * u;
			const float32 y = (2.f * u3 - 3.f * u2 + 1.f) * p[k].y + (u3 - 2.f * u2 + u) * h * t[k] +
							  (-2.f * u3 + 3.f * u2) * p[k + 1u].y + (u3 - u2) * h * t[k + 1u];
			return Borne01(y);
		}

		void NkTableCube::Lire(const float32 entree[3], float32 sortie[3]) const {
			if (taille < 2u || rgb.Size() < (usize)taille * taille * taille * 3u) {
				for (uint32 c = 0; c < 3u; ++c)
					sortie[c] = entree[c];
				return;
			}
			Trilineaire(rgb.Data(), taille, 3u, entree, sortie);
		}

		bool NkEtalonnage::EstNeutre(const NkTableCube *table) const {
			if (Abs(exposition) > 1e-6f || Abs(temperature) > 1e-6f || Abs(teinte) > 1e-6f ||
				Abs(contraste - 1.f) > 1e-6f || Abs(saturation - 1.f) > 1e-6f || Abs(vibrance) > 1e-6f)
				return false;
			for (uint32 c = 0; c < 3u; ++c)
				if (Abs(releve[c]) > 1e-6f || Abs(gamma[c] - 1.f) > 1e-6f || Abs(gain[c] - 1.f) > 1e-6f ||
					Abs(balance[c] - 1.f) > 1e-6f || !courbeCanal[c].EstIdentite())
					return false;
			if (!courbe.EstIdentite())
				return false;
			// (archviz-photos-30) les elements de couleur du style cinema
			if (ombres > 1e-6f || epaule > 1e-6f || courbeS > 1e-6f || chaudFroid > 1e-6f)
				return false;
			return !(table && table->taille >= 2u && lutForce > 1e-6f);
		}

		bool NkEtalonnage::PixelNeutre() const {
			return !(grain > 0.f) && !(vignette > 0.f) && !(cadre > 1.f);
		}

		void NkEtalonnerCouleur(const NkEtalonnage &e, const NkTableCube *table, float32 c[3]) {
			const bool mutation = EtalonnageMutation();
			float32 v[3] = {Positif(c[0]), Positif(c[1]), Positif(c[2])};
			// 1. exposition
			if (Abs(e.exposition) > 1e-6f) {
				const float32 k = math::NkPow(2.f, e.exposition);
				for (uint32 i = 0; i < 3u; ++i)
					v[i] *= k;
			}
			// 2. balance des blancs (trr25 : et ses gains lineaires par canal)
			v[0] *= Positif(1.f + 0.2f * e.temperature) * Positif(e.balance[0]);
			v[1] *= Positif(1.f - 0.2f * e.teinte) * Positif(e.balance[1]);
			v[2] *= Positif(1.f - 0.2f * e.temperature) * Positif(e.balance[2]);
			// 3. contraste (log autour de 0,18)
			if (Abs(e.contraste - 1.f) > 1e-6f)
				for (uint32 i = 0; i < 3u; ++i)
					if (v[i] > 1e-8f)
						v[i] = 0.18f * math::NkPow(v[i] / 0.18f, Positif(e.contraste));
			// 3b. (archviz-photos-30) le releve des ombres : la couleur x 2^(ombres w), w tire de la LUMINANCE (la teinte
			// gardee) et lisse en logarithme sur 3 diaphragmes sous le seuil ; borne a 1,9 (la pente reste > 0)
			if (e.ombres > 1e-6f) {
				const float32 o = e.ombres < 1.9f ? e.ombres : 1.9f;
				const float32 l = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				const float32 uh = math::NkLog2(e.ombresSeuil > 1e-4f ? e.ombresSeuil : 1e-4f);
				const float32 u = math::NkLog2(l > 1e-6f ? l : 1e-6f);
				const float32 k = math::NkPow(2.f, o * (1.f - Lisse(uh - 3.f, uh, u)));
				for (uint32 i = 0; i < 3u; ++i)
					v[i] *= k;
			}
			// 4. saturation et vibrance (luminance Rec. 709)
			if (!mutation && (Abs(e.saturation - 1.f) > 1e-6f || Abs(e.vibrance) > 1e-6f)) {
				const float32 lum = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				float32 mx = v[0], mn = v[0];
				for (uint32 i = 1; i < 3u; ++i) {
					mx = v[i] > mx ? v[i] : mx;
					mn = v[i] < mn ? v[i] : mn;
				}
				const float32 satCourante = mx > 1e-8f ? (mx - mn) / mx : 0.f;
				const float32 s = Positif(e.saturation) * Positif(1.f + e.vibrance * (1.f - satCourante));
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Positif(lum + (v[i] - lum) * s);
			}
			// 5. les valeurs affichees
			for (uint32 i = 0; i < 3u; ++i)
				v[i] = Encoder(v[i]);
			// 5b. (archviz-photos-30) l'epaule filmique : au-dessus du genou 0,7, k + t / (1 + e t / 0,3) (pente 1 au genou)
			if (e.epaule > 1e-6f)
				for (uint32 i = 0; i < 3u; ++i)
					if (v[i] > 0.7f) {
						const float32 t = v[i] - 0.7f;
						v[i] = 0.7f + t / (1.f + e.epaule * t / 0.3f);
					}
			// 5c. la courbe en S (pivot 0,5 ; pentes 1 - s aux bouts, 1 + s / 2 au milieu)
			if (e.courbeS > 1e-6f) {
				const float32 s = e.courbeS < 1.f ? e.courbeS : 1.f;
				for (uint32 i = 0; i < 3u; ++i)
					v[i] += s * (v[i] * v[i] * (3.f - 2.f * v[i]) - v[i]);
			}
			// 5d. l'accord chaud-froid : ambre dans les lumieres et la peau (rouge > vert > bleu), bleu-vert dans les ombres
			// (le noir reste noir) ; le decalage est rendu de luminance nulle
			if (e.chaudFroid > 1e-6f) {
				const float32 l = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				const float32 wh = Lisse(0.55f, 0.95f, l);
				const float32 ws = Lisse(0.f, 0.1f, l) * (1.f - Lisse(0.25f, 0.65f, l));
				const float32 sk = Borne01((v[0] - v[1]) * 5.f) * Borne01((v[1] - v[2]) * 5.f);
				const float32 wa = wh > 0.35f * sk ? wh : 0.35f * sk;
				const float32 wt = ws * (1.f - sk);
				const float32 ambre[3] = {0.05f, 0.012f, -0.05f}, bleuVert[3] = {-0.05f, 0.012f, 0.04f};
				float32 o[3];
				for (uint32 i = 0; i < 3u; ++i)
					o[i] = e.chaudFroid * (wa * ambre[i] + wt * bleuVert[i]);
				const float32 y = 0.2126f * o[0] + 0.7152f * o[1] + 0.0722f * o[2];
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Borne01(v[i] + o[i] - y);
			}
			// 6. releve, gain, gamma
			for (uint32 i = 0; i < 3u; ++i) {
				v[i] = Borne01(e.gain[i] * (v[i] + e.releve[i] * (1.f - v[i])));
				if (Abs(e.gamma[i] - 1.f) > 1e-6f && e.gamma[i] > 1e-4f && v[i] > 0.f)
					v[i] = math::NkPow(v[i], 1.f / e.gamma[i]);
			}
			// 7. les courbes
			for (uint32 i = 0; i < 3u; ++i) {
				if (!mutation)
					v[i] = e.courbe.Evaluer(v[i]);
				v[i] = e.courbeCanal[i].Evaluer(v[i]);
			}
			// 8. la table .cube
			if (table && table->taille >= 2u && e.lutForce > 1e-6f) {
				float32 t[3];
				table->Lire(v, t);
				const float32 f = Borne01(e.lutForce);
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Borne01(v[i] + (t[i] - v[i]) * f);
			}
			// 9. retour au lineaire
			for (uint32 i = 0; i < 3u; ++i)
				c[i] = Decoder(v[i]);
		}

		bool NkEtalonnageCuire(const NkEtalonnage &e, const NkTableCube *table, uint32 taille, float32 *sortie,
							   float32 gammaCouleur, bool indexRacine) {
			if (!sortie || taille < 2u || taille > 64u)
				return false;
			// (trr25) l'encodage : 1 (lineaire, la chaine sRGB) n'appelle aucune puissance (la table d'avant, au bit)
			const bool encodee = gammaCouleur > 1e-3f && Abs(gammaCouleur - 1.f) > 1e-6f;
			const float32 g = encodee ? gammaCouleur : 1.f;
			// (15/12/2026, A1-bis) la vraie courbe sRGB (pp_tonemap, gamma > 8,5) : Decoder et Encoder, pas une puissance
			const bool srgb = gammaCouleur > 8.5f;
			const float32 m = (float32)(taille - 1u);
			for (uint32 b = 0; b < taille; ++b)
				for (uint32 gv = 0; gv < taille; ++gv)
					for (uint32 r = 0; r < taille; ++r) {
						float32 c[3] = {(float32)r / m, (float32)gv / m, (float32)b / m};
						for (uint32 k = 0; k < 3u; ++k) {
							if (indexRacine && !EtalonnageMutation()) // (contre-epreuve : la racine oubliee a la cuisson)
								c[k] = c[k] * c[k];
							if (encodee && c[k] > 0.f)
								c[k] = srgb ? Decoder(c[k]) : math::NkPow(c[k], g);
						}
						NkEtalonnerCouleur(e, table, c);
						if (encodee)
							for (uint32 k = 0; k < 3u; ++k)
								c[k] = c[k] > 0.f ? (srgb ? Encoder(c[k]) : math::NkPow(c[k], 1.f / g)) : 0.f;
						float32 *o = sortie + ((usize)(b * taille + gv) * taille + r) * 4u;
						o[0] = c[0];
						o[1] = c[1];
						o[2] = c[2];
						o[3] = 1.f;
					}
			return true;
		}

		void NkEtalonnageLireTable(const float32 *table, uint32 taille, float32 c[3], bool indexRacine) {
			if (!table || taille < 2u)
				return;
			float32 e[3] = {c[0], c[1], c[2]};
			if (indexRacine)
				for (uint32 k = 0; k < 3u; ++k)
					e[k] = math::NkSqrt(Borne01(e[k]));
			Trilineaire(table, taille, 4u, e, c);
		}

		// ── (02/12/2026, trr25) la table du traceur final, gardee sous un verrou ─────────────────────────────────────
		namespace {
			threading::NkMutex &TraceurVerrou() {
				static threading::NkMutex sVerrou;
				return sVerrou;
			}
			NkVector<float32> &TraceurTable() {
				static NkVector<float32> sTable;
				return sTable;
			}
			uint32 &TraceurTaille() {
				static uint32 sTaille = 0u;
				return sTaille;
			}
			// (archviz-photos-30) la vignette et le cadre du style cinema (le grain a sa propre voie : TraceurGrain)
			NkEtalonnagePixel &TraceurPixel() {
				static NkEtalonnagePixel sPixel;
				return sPixel;
			}
		} // namespace

		void NkEtalonnageTraceurPoser(const NkEtalonnage &e, const NkTableCube *table, bool forcer) {
			NkVector<float32> t;
			uint32 n = 0u;
			if (forcer || !e.EstNeutre(table)) {
				n = kNkEtalonnageTaille;
				t.Resize((usize)n * n * n * 4u);
				if (!NkEtalonnageCuire(e, table, n, t.Data(), 1.f, true))
					n = 0u;
			}
			threading::NkScopedLockMutex verrou(TraceurVerrou());
			TraceurTable() = t;
			TraceurTaille() = n;
			TraceurPixel().vignette = e.vignette > 0.f ? (e.vignette < 1.f ? e.vignette : 1.f) : 0.f;
			TraceurPixel().cadre = e.cadre > 1.f ? e.cadre : 0.f;
		}

		void NkEtalonnagePixelAppliquer(const NkEtalonnagePixel &f, float32 px, float32 py, uint32 L, uint32 H, float32 c[3]) {
			if (!c || L == 0u || H == 0u)
				return;
			if (f.vignette > 0.f) { // x (1 - v d^3), d = 1 au coin
				const float32 dx = (px + 0.5f) / (float32)L * 2.f - 1.f, dy = (py + 0.5f) / (float32)H * 2.f - 1.f;
				const float32 d = math::NkSqrt((dx * dx + dy * dy) * 0.5f);
				const float32 k = 1.f - f.vignette * d * d * d;
				for (uint32 i = 0; i < 3u; ++i)
					c[i] *= k;
			}
			if (f.grain > 0.f)
				NkGrainFilm(px, py, f.grain, c); // la loi d'avant, au bit
			if (f.cadre > 1.f) { // bandes noires : la hauteur utile L / cadre, centree
				const float32 hu = (float32)(uint32)((float32)L / f.cadre + 0.5f);
				if (hu < (float32)H) {
					const float32 haut = (float32)(uint32)(((float32)H - hu) * 0.5f);
					if (py < haut || py >= haut + hu)
						c[0] = c[1] = c[2] = 0.f;
				}
			}
		}

		bool NkEtalonnageTraceurCopier(NkVector<float32> &table, uint32 &taille) {
			threading::NkScopedLockMutex verrou(TraceurVerrou());
			taille = TraceurTaille();
			if (taille < 2u)
				return false;
			table = TraceurTable();
			return true;
		}

		// ── (02/12/2026, trr26) LE GRAIN DE FILM (voir NkEtalonnage.h) : la loi de pp_tonemap, ecrite une seconde fois pour
		// le traceur final et le banc. Le hachage de Dave Hoskins sans trigonometrie (un sinus varie d'une carte a l'autre).
		namespace {
			float32 GrainFract(float32 x) {
				return x - math::NkFloor(x);
			}
			float32 GrainHachage(float32 px, float32 py) {
				// p3 = fract(p.xyx x 0,1031) ; p3 += dot(p3, p3.yzx + 33,33) ; fract((p3.x + p3.y) x p3.z)
				float32 a = GrainFract(px * 0.1031f);
				float32 b = GrainFract(py * 0.1031f);
				float32 c = a;
				const float32 d = a * (b + 33.33f) + b * (c + 33.33f) + c * (a + 33.33f);
				a += d;
				b += d;
				c += d;
				return GrainFract((a + b) * c);
			}
			float32 &TraceurGrain() {
				static float32 sGrain = 0.f;
				return sGrain;
			}
		} // namespace

		float32 NkGrainBruit(float32 px, float32 py) {
			if (EtalonnageMutation()) // (contre-epreuve du banc : un seul tirage, un bruit uniforme et non triangulaire)
				return 2.f * GrainHachage(px, py) - 1.f;
			return GrainHachage(px, py) + GrainHachage(px + 57.f, py + 113.f) - 1.f;
		}

		void NkGrainFilm(float32 px, float32 py, float32 force, float32 c[3]) {
			if (!(force > 0.f) || !c)
				return;
			if (force > 1.f)
				force = 1.f;
			float32 l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			l = l < 0.f ? 0.f : (l > 1.f ? 1.f : l);
			const float32 k = 1.f + 0.25f * force * NkGrainBruit(px, py) * (1.f - l);
			for (uint32 i = 0; i < 3u; ++i) {
				const float32 v = c[i] * k;
				c[i] = v > 0.f ? v : 0.f;
			}
		}

		void NkEtalonnageTraceurGrain(float32 force) {
			threading::NkScopedLockMutex verrou(TraceurVerrou());
			TraceurGrain() = (force > 0.f) ? (force > 1.f ? 1.f : force) : 0.f;
		}

		float32 NkEtalonnageTraceurGrainForce() {
			threading::NkScopedLockMutex verrou(TraceurVerrou());
			return TraceurGrain();
		}

		NkEtalonnagePixel NkEtalonnageTraceurPixel() {
			threading::NkScopedLockMutex verrou(TraceurVerrou());
			NkEtalonnagePixel p = TraceurPixel();
			p.grain = TraceurGrain();
			return p;
		}

		bool NkTableCubeLire(const char *texte, usize n, NkTableCube &table, char *erreur, usize nErreur) {
			table.taille = 0;
			table.rgb.Clear();
			for (uint32 c = 0; c < 3u; ++c) {
				table.domaineMin[c] = 0.f;
				table.domaineMax[c] = 1.f;
			}
			if (!texte || n == 0) {
				Ecrire(erreur, nErreur, "texte vide");
				return false;
			}
			uint32 taille = 0;
			usize attendus = 0, lus = 0;
			NkVector<float32> valeurs;
			const char *p = texte;
			const char *fin = texte + n;
			while (p < fin) {
				const char *debut = p;
				while (p < fin && *p != '\n')
					++p;
				const char *finLigne = p;
				if (p < fin)
					++p;
				const char *q = debut;
				const char *mot = nullptr;
				const usize nm = MotSuivant(q, finLigne, mot);
				if (nm == 0 || mot[0] == '#')
					continue;
				if (MemeMot(mot, nm, "TITLE") || MemeMot(mot, nm, "LUT_1D_SIZE") || MemeMot(mot, nm, "LUT_1D_INPUT_RANGE")) {
					if (!MemeMot(mot, nm, "TITLE")) {
						Ecrire(erreur, nErreur, "table 1D : seules les tables 3D sont lues");
						return false;
					}
					continue;
				}
				if (MemeMot(mot, nm, "LUT_3D_SIZE")) {
					const char *m2 = nullptr;
					const usize n2 = MotSuivant(q, finLigne, m2);
					float32 t = 0.f;
					if (!LireNombre(m2, n2, t) || t < 2.f || t > 65.f || (float32)(uint32)t != t) {
						Ecrire(erreur, nErreur, "LUT_3D_SIZE absente ou hors de 2 a 65");
						return false;
					}
					taille = (uint32)t;
					attendus = (usize)taille * taille * taille * 3u;
					valeurs.Reserve(attendus);
					continue;
				}
				if (MemeMot(mot, nm, "DOMAIN_MIN") || MemeMot(mot, nm, "DOMAIN_MAX")) {
					float32 *dst = MemeMot(mot, nm, "DOMAIN_MIN") ? table.domaineMin : table.domaineMax;
					for (uint32 c = 0; c < 3u; ++c) {
						const char *m2 = nullptr;
						const usize n2 = MotSuivant(q, finLigne, m2);
						if (!LireNombre(m2, n2, dst[c])) {
							Ecrire(erreur, nErreur, "DOMAIN_MIN / DOMAIN_MAX illisible");
							return false;
						}
					}
					continue;
				}
				// une ligne de valeurs : trois nombres
				if (taille == 0) {
					Ecrire(erreur, nErreur, "des valeurs avant LUT_3D_SIZE");
					return false;
				}
				const char *m1 = mot;
				usize n1 = nm;
				for (uint32 c = 0; c < 3u; ++c) {
					float32 v = 0.f;
					if (c > 0)
						n1 = MotSuivant(q, finLigne, m1);
					if (!LireNombre(m1, n1, v)) {
						Ecrire(erreur, nErreur, "une valeur illisible ou manquante");
						return false;
					}
					if (lus >= attendus) {
						Ecrire(erreur, nErreur, "plus de valeurs que LUT_3D_SIZE^3");
						return false;
					}
					valeurs.PushBack(v);
					++lus;
				}
				const char *m4 = nullptr;
				if (MotSuivant(q, finLigne, m4) != 0) {
					Ecrire(erreur, nErreur, "plus de trois nombres sur une ligne");
					return false;
				}
			}
			if (taille == 0 || lus != attendus) {
				Ecrire(erreur, nErreur, taille == 0 ? "LUT_3D_SIZE absente" : "moins de valeurs que LUT_3D_SIZE^3");
				return false;
			}
			// le domaine ramene a [0, 1] (l'entree de Lire), les valeurs aussi
			for (uint32 c = 0; c < 3u; ++c)
				if (!(table.domaineMax[c] > table.domaineMin[c])) {
					Ecrire(erreur, nErreur, "DOMAIN_MAX doit depasser DOMAIN_MIN");
					return false;
				}
			for (usize i = 0; i < attendus; ++i) {
				const uint32 c = (uint32)(i % 3u);
				valeurs[i] = (valeurs[i] - table.domaineMin[c]) / (table.domaineMax[c] - table.domaineMin[c]);
			}
			table.rgb = valeurs;
			table.taille = taille;
			Ecrire(erreur, nErreur, "");
			return true;
		}

		namespace {
			// (archviz-photos-30) « cinema » ajoute ; v d'avant, gardee : kPreregles[3] = {neutre, archviz_chaude, crepuscule}
			const char *const kPreregles[4] = {"neutre", "archviz_chaude", "crepuscule", "cinema"};
			constexpr uint32 kNbPreregles = 4u;
		}

		uint32 NkEtalonnageNbPreregles() {
			return kNbPreregles;
		}

		const char *NkEtalonnageNomPreregle(uint32 i) {
			return i < kNbPreregles ? kPreregles[i] : nullptr;
		}

		bool NkEtalonnagePreregle(const char *nom, NkEtalonnage &e) {
			if (!nom)
				return false;
			uint32 k = kNbPreregles;
			for (uint32 i = 0; i < kNbPreregles; ++i) {
				const char *a = nom;
				const char *b = kPreregles[i];
				while (*a && *a == *b) {
					++a;
					++b;
				}
				if (*a == 0 && *b == 0)
					k = i;
			}
			if (k == kNbPreregles)
				return false;
			e = NkEtalonnage{};
			if (k == 3u) { // (archviz-photos-30 ; Rodolf, 03/12 : « je veux un style cinema hollywoodien »)
				e.ombres = 1.f;
				e.ombresSeuil = 0.3f;
				e.epaule = 0.25f;
				e.courbeS = 0.3f;
				e.chaudFroid = 0.6f;
				e.grain = 0.12f;
				e.vignette = 0.15f;
				e.cadre = 0.f; // en option : cadre=2.39
			}
			if (k == 1u) { // archviz chaude : un interieur ensoleille, des blancs chauds, un peu de contraste
				e.temperature = 0.25f;
				e.contraste = 1.08f;
				e.vibrance = 0.15f;
				e.gain[0] = 1.03f;
				e.gain[2] = 0.97f;
			} else if (k == 2u) { // crepuscule : des ombres bleutees, des lumieres orangees
				e.temperature = 0.1f;
				e.contraste = 1.12f;
				e.saturation = 1.08f;
				e.releve[2] = 0.03f;
				e.gain[0] = 1.05f;
				e.gain[1] = 0.98f;
				e.gain[2] = 0.9f;
				e.exposition = -0.25f;
			}
			return true;
		}

		bool NkEtalonnageLireTexte(const char *texte, NkEtalonnage &e, char *erreur, usize nErreur) {
			e = NkEtalonnage{};
			if (!texte) {
				Ecrire(erreur, nErreur, "texte absent");
				return false;
			}
			const char *p = texte;
			const char *fin = texte;
			while (*fin)
				++fin;
			const char *mot = nullptr;
			usize n = MotSuivant(p, fin, mot);
			char nom[48];
			if (n == 0 || n >= sizeof(nom)) {
				Ecrire(erreur, nErreur, "preregle absent ou trop long");
				return false;
			}
			for (usize i = 0; i < n; ++i)
				nom[i] = mot[i];
			nom[n] = 0;
			if (!NkEtalonnagePreregle(nom, e)) {
				Ecrire(erreur, nErreur, "preregle inconnu");
				return false;
			}
			struct Cle {
					const char *nom;
					float32 *champ;
			};
			const Cle cles[14] = {{"exposition", &e.exposition}, {"temperature", &e.temperature}, {"teinte", &e.teinte},
								  {"contraste", &e.contraste},	 {"saturation", &e.saturation},	  {"vibrance", &e.vibrance},
								  {"ombres", &e.ombres},		 {"ombres_seuil", &e.ombresSeuil}, {"epaule", &e.epaule},
								  {"courbe_s", &e.courbeS},		 {"chaud_froid", &e.chaudFroid},  {"grain", &e.grain},
								  {"vignette", &e.vignette},	 {"cadre", &e.cadre}};
			while ((n = MotSuivant(p, fin, mot)) != 0) {
				usize eg = 0;
				while (eg < n && mot[eg] != '=')
					++eg;
				float32 v = 0.f;
				bool lu = false;
				if (eg > 0 && eg < n && LireNombre(mot + eg + 1, n - eg - 1, v))
					for (uint32 k = 0; k < 14u && !lu; ++k)
						if (MemeMot(mot, eg, cles[k].nom)) {
							*cles[k].champ = v;
							lu = true;
						}
				if (!lu) {
					e = NkEtalonnage{};
					Ecrire(erreur, nErreur, "cle inconnue ou valeur illisible (cle=valeur)");
					return false;
				}
			}
			Ecrire(erreur, nErreur, "");
			return true;
		}

		int32 NkEtalonnageBancCinema(); // (archviz-photos-30) plus bas

		int32 NkEtalonnageBanc() {
			int32 echecs = 0;
			NkPrintfSortie("[etalonnage-banc] contre-epreuve NK_ETALONNAGE_MUTATION : %s\n",
						   EtalonnageMutation() ? "POSEE (saturation et courbe ignorees : le banc doit rougir)" : "absente");
			auto verdict = [&](bool ok, const char *quoi, float64 mesure, float64 attendu) {
				NkPrintfSortie("[etalonnage-banc] %-66s mesure %.7g attendu %.7g : %s\n", quoi, mesure, attendu,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};
			auto proche = [](float32 a, float32 b, float32 tol) { return Abs(a - b) <= tol; };
			auto essai = [&](const char *quoi, const NkEtalonnage &e, const NkTableCube *t, float32 r, float32 g, float32 b,
							 float32 ar, float32 ag, float32 ab) {
				float32 c[3] = {r, g, b};
				NkEtalonnerCouleur(e, t, c);
				const float32 ecart = Abs(c[0] - ar) + Abs(c[1] - ag) + Abs(c[2] - ab);
				verdict(ecart <= 2e-4f, quoi, (float64)ecart, 0.0);
			};
			// (1) neutre par defaut, les preregles
			{
				NkEtalonnage e;
				verdict(e.EstNeutre(), "defaut : neutre (rien n'est applique, le rendu reste au bit)", e.EstNeutre() ? 1 : 0, 1);
				NkEtalonnage p;
				bool neutreOk = NkEtalonnagePreregle("neutre", p) && p.EstNeutre();
				verdict(neutreOk, "preregle « neutre » : neutre", neutreOk ? 1 : 0, 1);
				bool autres = NkEtalonnagePreregle("archviz_chaude", p) && !p.EstNeutre() &&
							  NkEtalonnagePreregle("crepuscule", p) && !p.EstNeutre();
				verdict(autres, "preregles archviz_chaude, crepuscule : non neutres", autres ? 1 : 0, 1);
				verdict(!NkEtalonnagePreregle("inconnu", p), "preregle inconnu : refuse", 1, 1);
			}
			// (2) la cuisson neutre est l'identite
			{
				NkEtalonnage e;
				const uint32 n = 17u;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				const bool cuit = NkEtalonnageCuire(e, nullptr, n, t.Data());
				float32 pire = 0.f;
				for (uint32 b = 0; b < n; ++b)
					for (uint32 g = 0; g < n; ++g)
						for (uint32 r = 0; r < n; ++r) {
							const float32 *o = t.Data() + ((usize)(b * n + g) * n + r) * 4u;
							const float32 a[3] = {(float32)r / 16.f, (float32)g / 16.f, (float32)b / 16.f};
							for (uint32 c = 0; c < 3u; ++c)
								pire = Abs(o[c] - a[c]) > pire ? Abs(o[c] - a[c]) : pire;
						}
				verdict(cuit && pire <= 1e-5f, "cuisson neutre (17^3) = identite, pire ecart", (float64)pire, 0.0);
				verdict(!NkEtalonnageCuire(e, nullptr, 1u, t.Data()) && !NkEtalonnageCuire(e, nullptr, 65u, t.Data()) &&
							!NkEtalonnageCuire(e, nullptr, 8u, nullptr),
						"cuisson : taille hors 2..64 ou sortie nulle refusees", 1, 1);
			}
			// (3) des valeurs connues (calculees d'avance, hors de ce code : sRGB 0,25 -> 0,0508761 ; 0,5 -> 0,2140411 ;
			//     0,75 -> 0,5225216)
			{
				NkEtalonnage e;
				e.saturation = 0.f;
				essai("saturation 0 : (0,5 0,2 0,1) -> la luminance 0,25656", e, nullptr, 0.5f, 0.2f, 0.1f, 0.25656f,
					  0.25656f, 0.25656f);
				e = NkEtalonnage{};
				e.exposition = 1.f;
				essai("exposition +1 : (0,2 0,1 0,05) -> le double", e, nullptr, 0.2f, 0.1f, 0.05f, 0.4f, 0.2f, 0.1f);
				e = NkEtalonnage{};
				e.temperature = 1.f;
				essai("temperature +1 : gris 0,2 -> (0,24 0,2 0,16)", e, nullptr, 0.2f, 0.2f, 0.2f, 0.24f, 0.2f, 0.16f);
				e = NkEtalonnage{};
				e.contraste = 2.f;
				essai("contraste 2 : 0,36 -> 0,72 (0,18 x 2^2)", e, nullptr, 0.36f, 0.36f, 0.36f, 0.72f, 0.72f, 0.72f);
				e = NkEtalonnage{};
				e.vibrance = 1.f;
				essai("vibrance 1 : (0,4 0,2 0,2) -> (0,47874 0,17874 0,17874)", e, nullptr, 0.4f, 0.2f, 0.2f, 0.47874f,
					  0.17874f, 0.17874f);
				e = NkEtalonnage{};
				e.gain[0] = e.gain[1] = e.gain[2] = 2.f;
				essai("gain 2 : affiche 0,25 -> 0,5", e, nullptr, 0.0508761f, 0.0508761f, 0.0508761f, 0.2140411f, 0.2140411f,
					  0.2140411f);
				e = NkEtalonnage{};
				e.releve[0] = e.releve[1] = e.releve[2] = 0.5f;
				essai("releve 0,5 : noir -> affiche 0,5", e, nullptr, 0.f, 0.f, 0.f, 0.2140411f, 0.2140411f, 0.2140411f);
				e = NkEtalonnage{};
				e.gamma[0] = e.gamma[1] = e.gamma[2] = 2.f;
				essai("gamma 2 : affiche 0,25 -> 0,5", e, nullptr, 0.0508761f, 0.0508761f, 0.0508761f, 0.2140411f,
					  0.2140411f, 0.2140411f);
				e = NkEtalonnage{};
				e.courbe.n = 3;
				e.courbe.p[0] = {0.f, 0.f};
				e.courbe.p[1] = {0.5f, 0.75f};
				e.courbe.p[2] = {1.f, 1.f};
				essai("courbe (0,0) (0,5 0,75) (1,1) : affiche 0,5 -> 0,75", e, nullptr, 0.2140411f, 0.2140411f,
					  0.2140411f, 0.5225216f, 0.5225216f, 0.5225216f);
				// monotone : la courbe ne redescend jamais
				bool monotone = true;
				float32 avant = -1.f;
				for (uint32 i = 0; i <= 100u; ++i) {
					const float32 y = e.courbe.Evaluer((float32)i / 100.f);
					monotone = monotone && y >= avant - 1e-6f;
					avant = y;
				}
				verdict(monotone, "courbe monotone (101 points)", monotone ? 1 : 0, 1);
				e = NkEtalonnage{};
				e.courbeCanal[0].n = 2;
				e.courbeCanal[0].p[0] = {0.f, 0.5f};
				e.courbeCanal[0].p[1] = {1.f, 1.f};
				essai("courbe du rouge (0 -> 0,5) : noir -> (affiche 0,5, 0, 0)", e, nullptr, 0.f, 0.f, 0.f, 0.2140411f, 0.f,
					  0.f);
			}
			// (4) les tables .cube : identite, inverse, textes mal formes
			{
				const char *ident = "# identite\nTITLE \"identite\"\nLUT_3D_SIZE 2\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n"
									"0 1 1\n1 1 1\n";
				NkTableCube t;
				char err[96];
				usize n = 0;
				while (ident[n])
					++n;
				const bool lu = NkTableCubeLire(ident, n, t, err, sizeof(err));
				verdict(lu && t.taille == 2u, "table .cube d'identite lue (taille 2)", (float64)t.taille, 2.0);
				NkEtalonnage e;
				e.lutForce = 1.f;
				verdict(!e.EstNeutre(&t), "lutForce 1 avec une table : non neutre", 1, 1);
				essai("table d'identite, force 1 : (0,3 0,6 0,1) inchangee", e, &t, 0.3f, 0.6f, 0.1f, 0.3f, 0.6f, 0.1f);
				const char *inv = "LUT_3D_SIZE 2\n1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n";
				n = 0;
				while (inv[n])
					++n;
				NkTableCube ti;
				NkTableCubeLire(inv, n, ti, err, sizeof(err));
				essai("table inverse (1 - x) : affiche 0,25 -> 0,75", e, &ti, 0.0508761f, 0.0508761f, 0.0508761f, 0.5225216f,
					  0.5225216f, 0.5225216f);
				const char *mauvais[6] = {"", "LUT_3D_SIZE 2\n0 0 0\n", "LUT_3D_SIZE 1\n0 0 0\n", "LUT_3D_SIZE 99\n",
										  "LUT_3D_SIZE 2\n0 0 x\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n",
										  "0 0 0\nLUT_3D_SIZE 2\n"};
				uint32 refuses = 0;
				for (uint32 k = 0; k < 6u; ++k) {
					usize m = 0;
					while (mauvais[k][m])
						++m;
					NkTableCube tm;
					if (!NkTableCubeLire(mauvais[k], m, tm, err, sizeof(err)) && tm.taille == 0u)
						++refuses;
				}
				verdict(refuses == 6u, "textes .cube mal formes refuses (vide, tronque, 1, 99, x, ordre)", refuses, 6);
			}
			// (5) le chemin du traceur : la table cuite lue en trilineaire = le calcul direct aux noeuds, et proche entre eux
			{
				NkEtalonnage e;
				NkEtalonnagePreregle("archviz_chaude", e);
				const uint32 n = 17u;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				NkEtalonnageCuire(e, nullptr, n, t.Data());
				float32 pireNoeud = 0.f, pireEntre = 0.f;
				for (uint32 i = 0; i < 64u; ++i) {
					const float32 a[3] = {(float32)(i % 4u) / 3.f, (float32)((i / 4u) % 4u) / 3.f, (float32)(i / 16u) / 3.f};
					// aux noeuds de la grille 17 (x / 16)
					float32 g[3] = {(float32)((i * 5u) % 17u) / 16.f, (float32)((i * 3u) % 17u) / 16.f,
									(float32)((i * 7u) % 17u) / 16.f};
					float32 d[3] = {g[0], g[1], g[2]};
					NkEtalonnageLireTable(t.Data(), n, g);
					NkEtalonnerCouleur(e, nullptr, d);
					for (uint32 c = 0; c < 3u; ++c)
						pireNoeud = Abs(g[c] - d[c]) > pireNoeud ? Abs(g[c] - d[c]) : pireNoeud;
					float32 h[3] = {a[0] * 0.9f + 0.03f, a[1] * 0.9f + 0.03f, a[2] * 0.9f + 0.03f};
					float32 k[3] = {h[0], h[1], h[2]};
					NkEtalonnageLireTable(t.Data(), n, h);
					NkEtalonnerCouleur(e, nullptr, k);
					for (uint32 c = 0; c < 3u; ++c)
						pireEntre = Abs(h[c] - k[c]) > pireEntre ? Abs(h[c] - k[c]) : pireEntre;
				}
				verdict(pireNoeud <= 1e-5f, "table cuite (archviz_chaude) aux noeuds = calcul direct", (float64)pireNoeud, 0.0);
				verdict(pireEntre <= 0.01f, "table cuite entre les noeuds : ecart <= 0,01", (float64)pireEntre, 0.01);
			}
			// (7) (02/12/2026, trr25) LA BALANCE LINEAIRE, L'ENCODAGE DE LA TABLE, LE TRACEUR FINAL
			{
				// la balance : gains lineaires par canal (0,5 x 1,2 = 0,6 ; 0,5 x 0,8 = 0,4 ; le vert garde 0,5)
				NkEtalonnage b;
				b.balance[0] = 1.2f;
				b.balance[2] = 0.8f;
				essai("balance (1,2 ; 1 ; 0,8) sur 0,5 gris", b, nullptr, 0.5f, 0.5f, 0.5f, 0.6f, 0.5f, 0.4f);
				verdict(!b.EstNeutre(), "balance != 1 : non neutre", b.EstNeutre() ? 0 : 1, 1);
				// l'index racine, table neutre : l'identite a l'interpolation pres (x^2 entre les noeuds de la racine)
				const uint32 n = kNkEtalonnageTaille;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				NkEtalonnage neutre;
				const bool cuit = NkEtalonnageCuire(neutre, nullptr, n, t.Data(), 1.f, true);
				float32 pire = 0.f, pireOmbre = 0.f;
				for (uint32 i = 0; i < 997u; ++i) {
					// des couleurs de 0 a 1, serrees dans les ombres (x^3)
					const float32 a = (float32)i / 996.f;
					float32 c[3] = {a * a * a, a * a, a};
					const float32 d[3] = {c[0], c[1], c[2]};
					NkEtalonnageLireTable(t.Data(), n, c, true);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 ec = Abs(c[k] - d[k]);
						pire = ec > pire ? ec : pire;
						if (d[k] < 0.02f)
							pireOmbre = ec > pireOmbre ? ec : pireOmbre;
					}
				}
				verdict(cuit && pire <= 3e-4f, "index racine, table neutre : l'identite (<= 3e-4, h^2 / 4)", (float64)pire, 3e-4);
				verdict(cuit && pireOmbre <= 3e-4f, "index racine, ombres (< 0,02) : l'identite (<= 3e-4)", (float64)pireOmbre,
						3e-4);
				// l'encodage gamma 2,2 (pp_tonemap sans chaine sRGB) : la table lue a la couleur encodee rend la couleur
				// etalonnee encodee, calculee directement. Index = la couleur encodee (sans racine : NKCraft ne la prend
				// que sur une couleur lineaire ; avec, 0,0133 : les noeuds des lumieres trop espaces)
				NkEtalonnage w;
				NkEtalonnagePreregle("archviz_chaude", w);
				const bool cuitG = NkEtalonnageCuire(w, nullptr, n, t.Data(), 2.2f, false);
				float32 pireG = 0.f;
				for (uint32 i = 1; i < 60u; ++i) {
					const float32 lin[3] = {(float32)i / 60.f, (float32)((i * 7u) % 60u) / 60.f, (float32)((i * 13u) % 60u) / 60.f};
					float32 enc[3], dir[3] = {lin[0], lin[1], lin[2]};
					for (uint32 k = 0; k < 3u; ++k)
						enc[k] = math::NkPow(lin[k], 1.f / 2.2f);
					NkEtalonnageLireTable(t.Data(), n, enc, false);
					NkEtalonnerCouleur(w, nullptr, dir);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 attendu = math::NkPow(dir[k], 1.f / 2.2f);
						pireG = Abs(enc[k] - attendu) > pireG ? Abs(enc[k] - attendu) : pireG;
					}
				}
				verdict(cuitG && pireG <= 0.01f, "encodage gamma 2,2 : table(encodee) = encode(etalonne) (<= 0,01)", (float64)pireG,
						0.01);
				// (15/12/2026, A1-bis) la meme loi sous la vraie courbe sRGB (kNkGammaSortieSrgb). TEMOIN : la table cuite en
				// puissance 2,2 et lue par une couleur sRGB doit s'en ecarter davantage (sinon ce critere ne verrait rien).
				const bool cuitS = NkEtalonnageCuire(w, nullptr, n, t.Data(), kNkGammaSortieSrgb, false);
				NkVector<float32> tP;
				tP.Resize((usize)n * n * n * 4u);
				const bool cuitP = NkEtalonnageCuire(w, nullptr, n, tP.Data(), 2.2f, false);
				float32 pireS = 0.f, pireP = 0.f;
				for (uint32 i = 1; i < 60u; ++i) {
					const float32 lin[3] = {(float32)i / 600.f, (float32)((i * 7u) % 60u) / 600.f, (float32)((i * 13u) % 60u) / 600.f};
					float32 encS[3], encP[3], dir[3] = {lin[0], lin[1], lin[2]};
					for (uint32 k = 0; k < 3u; ++k)
						encS[k] = encP[k] = Encoder(lin[k]);
					NkEtalonnageLireTable(t.Data(), n, encS, false);
					NkEtalonnageLireTable(tP.Data(), n, encP, false);
					NkEtalonnerCouleur(w, nullptr, dir);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 attendu = Encoder(dir[k]);
						pireS = Abs(encS[k] - attendu) > pireS ? Abs(encS[k] - attendu) : pireS;
						pireP = Abs(encP[k] - attendu) > pireP ? Abs(encP[k] - attendu) : pireP;
					}
				}
				verdict(cuitS && pireS <= 0.01f, "encodage sRGB vrai, ombres (< 0,1) : table(encodee) = encode(etalonne) (<= 0,01)",
						(float64)pireS, 0.01);
				verdict(cuitP && pireP > pireS, "temoin : la table en puissance lue en sRGB s'ecarte davantage", (float64)pireP,
						(float64)pireS);
				// le traceur final : neutre -> aucune table ; un preregle -> 33^3 ; « forcer » -> l'identite ; neutre de
				// nouveau -> retiree (le rechargement) ; une avalanche de poses : la derniere compte
				NkVector<float32> tt;
				uint32 nt = 7u;
				NkEtalonnageTraceurPoser(neutre, nullptr);
				const bool sansTable = !NkEtalonnageTraceurCopier(tt, nt) && nt == 0u;
				verdict(sansTable, "traceur : neutre -> aucune table (son image au bit)", sansTable ? 1 : 0, 1);
				NkEtalonnageTraceurPoser(w, nullptr);
				const bool avec = NkEtalonnageTraceurCopier(tt, nt) && nt == n && tt.Size() == (usize)n * n * n * 4u;
				float32 ecT = 1.f;
				if (avec) {
					float32 c[3] = {0.3f, 0.2f, 0.7f}, d[3] = {0.3f, 0.2f, 0.7f};
					NkEtalonnageLireTable(tt.Data(), nt, c, true);
					NkEtalonnerCouleur(w, nullptr, d);
					ecT = Abs(c[0] - d[0]) + Abs(c[1] - d[1]) + Abs(c[2] - d[2]);
				}
				verdict(avec && ecT <= 0.01f, "traceur : preregle -> table 33^3, lue = calcul direct (<= 0,01)", (float64)ecT, 0.01);
				NkEtalonnageTraceurPoser(neutre, nullptr, true);
				// la borne : x^2 interpole entre deux noeuds de la racine (pas h = 1/32) s'ecarte d'au plus h^2/4 = 2,44e-4,
				// PAR CANAL (le premier critere sommait les trois canaux : 4,86e-4, ETAT trr25 08 h 16)
				float32 ecI = 1.f;
				if (NkEtalonnageTraceurCopier(tt, nt)) {
					float32 c[3] = {0.004f, 0.18f, 0.9f};
					const float32 a[3] = {0.004f, 0.18f, 0.9f};
					NkEtalonnageLireTable(tt.Data(), nt, c, true);
					ecI = 0.f;
					for (uint32 k = 0; k < 3u; ++k)
						ecI = Abs(c[k] - a[k]) > ecI ? Abs(c[k] - a[k]) : ecI;
				}
				verdict(ecI <= 2.5e-4f, "traceur : forcer -> table d'identite (par canal <= h^2/4)", (float64)ecI, 2.5e-4);
				for (uint32 i = 0; i < 40u; ++i)
					NkEtalonnageTraceurPoser((i & 1u) ? w : neutre, nullptr);
				const bool derniere = NkEtalonnageTraceurCopier(tt, nt) && nt == n; // la 40e pose (i = 39) : le preregle
				verdict(derniere, "traceur : avalanche de 40 poses -> la derniere (le preregle) compte", derniere ? 1 : 0, 1);
				NkEtalonnageTraceurPoser(neutre, nullptr);
				const bool retiree = !NkEtalonnageTraceurCopier(tt, nt) && nt == 0u;
				verdict(retiree, "traceur : avalanche de 40 poses puis neutre -> retiree", retiree ? 1 : 0, 1);
			}
			// (6) robustesse : NaN, infini, negatifs, la meme entree deux fois (sans etat)
			{
				NkEtalonnage e;
				NkEtalonnagePreregle("crepuscule", e);
				volatile float32 zero = 0.f; // volatile : le NaN se fait a l'execution (aucune division constante)
				const float32 nan0 = zero / zero;
				float32 c[3] = {nan0, 1e30f, -5.f};
				NkEtalonnerCouleur(e, nullptr, c);
				bool fini = true;
				for (uint32 i = 0; i < 3u; ++i)
					fini = fini && c[i] >= 0.f && c[i] <= 1.f;
				verdict(fini, "NaN, 1e30, -5 : une couleur finie dans [0, 1]", fini ? 1 : 0, 1);
				float32 a[3] = {0.3f, 0.2f, 0.7f}, b[3] = {0.3f, 0.2f, 0.7f};
				NkEtalonnerCouleur(e, nullptr, a);
				NkEtalonnerCouleur(e, nullptr, b);
				const bool meme = a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
				verdict(meme, "sans etat : deux appels, le meme resultat au bit", meme ? 1 : 0, 1);
			}
			// (8) (02/12/2026, trr26) LE GRAIN. Valeurs connues CALCULEES HORS DU C++ (Python, double precision, la loi
			// reecrite) : n(0, 0) = -0,66361 ; n(17, 5) = 0,60140 ; n(640, 360) = -0,11268 ; n(1279, 719) = -0,40969 ; sur
			// 256 x 256 pixels : moyenne -0,0054, ecart-type 0,4096 (deux uniformes : racine de 1/6 = 0,408).
			{
				const float32 px[4] = {0.f, 17.f, 640.f, 1279.f}, py[4] = {0.f, 5.f, 360.f, 719.f};
				// const float32 attendu[4] = {-0.66361f, 0.60140f, -0.11268f, -0.40969f};
				// (15/12/2026, rendu-tr-socle-12) CE BANC NE POUVAIT PAS ETRE VERT : la loi finit par fract((a + b) x c), un produit
				// de l'ordre de 10 000 ; en simple precision (le C++, le nuanceur) son quatrieme chiffre apres la virgule n'existe
				// pas, et l'arrondi de px x 0,1031 (x 1 279) en deplace le premier. Les attendus ci-dessus sont ceux de la DOUBLE
				// precision : jusqu'a 0,19 d'ecart, pour la meme loi. Recalcules hors du C++ (Python) avec un arrondi en simple
				// precision apres chaque operation ; la tolerance (1e-2) couvre une multiplication-addition fusionnee du compilateur.
				const float32 attendu[4] = {-0.66309f, 0.60986f, -0.01172f, -0.21680f};
				float32 pire = 0.f;
				for (uint32 i = 0; i < 4u; ++i) {
					const float32 ec = Abs(NkGrainBruit(px[i], py[i]) - attendu[i]);
					pire = ec > pire ? ec : pire;
				}
				// verdict(pire <= 2e-3f, "grain : 4 valeurs connues (Python) a 2e-3 pres", (float64)pire, 0.0);
				verdict(pire <= 1e-2f, "grain : 4 valeurs connues (Python, simple precision) a 1e-2 pres", (float64)pire, 0.0);
				float64 s = 0.0, s2 = 0.0, mn = 1.0, mx = -1.0;
				for (uint32 y = 0; y < 256u; ++y)
					for (uint32 x = 0; x < 256u; ++x) {
						const float64 v = (float64)NkGrainBruit((float32)x, (float32)y);
						s += v;
						s2 += v * v;
						mn = v < mn ? v : mn;
						mx = v > mx ? v : mx;
					}
				const float64 moy = s / 65536.0, et = math::NkSqrt((float32)(s2 / 65536.0 - moy * moy));
				verdict(Abs((float32)moy) <= 0.01f, "grain : moyenne du bruit sur 256 x 256 (|m| <= 0,01)", moy, -0.0054);
				verdict(Abs((float32)et - 0.4096f) <= 0.01f, "grain : ecart-type du bruit (triangulaire, 0,41 +- 0,01)", et,
						0.4096);
				verdict(mn > -1.0 && mx < 1.0, "grain : le bruit reste dans ]-1, 1[", mx - mn, 2.0);
				// la loi sur un gris 0,18 a force 1 : moyenne du rapport ~1, ecart-type 0,25 x 0,82 x 0,41 = 0,084
				float64 r = 0.0, r2 = 0.0;
				for (uint32 y = 0; y < 128u; ++y)
					for (uint32 x = 0; x < 128u; ++x) {
						float32 c[3] = {0.18f, 0.18f, 0.18f};
						NkGrainFilm((float32)x, (float32)y, 1.f, c);
						const float64 q = (float64)c[1] / 0.18;
						r += q;
						r2 += q * q;
					}
				const float64 rm = r / 16384.0, re = math::NkSqrt((float32)(r2 / 16384.0 - rm * rm));
				verdict(Abs((float32)rm - 1.f) <= 0.005f && Abs((float32)re - 0.0840f) <= 0.006f,
						"grain : gris 0,18 a force 1, rapport moyen 1 et ecart-type 0,084", re, 0.0840);
				float32 n0[3] = {0.31f, 0.52f, 0.73f}, noir[3] = {0.f, 0.f, 0.f};
				NkGrainFilm(12.f, 34.f, 0.f, n0);
				NkGrainFilm(12.f, 34.f, 1.f, noir);
				const bool zeroOk = n0[0] == 0.31f && n0[1] == 0.52f && n0[2] == 0.73f;
				verdict(zeroOk, "grain : force 0, la couleur au bit", zeroOk ? 1 : 0, 1);
				verdict(noir[0] == 0.f && noir[1] == 0.f && noir[2] == 0.f, "grain : le noir reste noir", noir[1], 0.0);
				NkEtalonnageTraceurGrain(0.4f);
				const float32 g1 = NkEtalonnageTraceurGrainForce();
				NkEtalonnageTraceurGrain(7.f);
				const float32 g2 = NkEtalonnageTraceurGrainForce();
				NkEtalonnageTraceurGrain(-1.f);
				const float32 g3 = NkEtalonnageTraceurGrainForce();
				verdict(g1 == 0.4f && g2 == 1.f && g3 == 0.f, "grain du traceur : pose, borne a 1, negatif = 0", g2, 1.0);
			}
			echecs += NkEtalonnageBancCinema();
			NkPrintfSortie("[etalonnage-banc] FIN : %d echec(s)\n", (int)echecs);
			return echecs;
		}

		// ── (03/12/2026, archviz-photos-30) LE BANC DU STYLE CINEMA : chaque element mesure sur un temoin connu (gris, peau,
		// champ uni, image L x H), avec le preregle entier (VERT attendu) puis avec CET element coupe (ROUGE attendu : la
		// contre-epreuve) ; puis le neutre et la lecture du texte au bit. ─────────────────────────────────────────────────
		namespace {
			float32 LumAff(const float32 c[3]) { // la luminance des valeurs affichees
				return 0.2126f * Encoder(c[0]) + 0.7152f * Encoder(c[1]) + 0.0722f * Encoder(c[2]);
			}
			float32 Gris(const NkEtalonnage &e, float32 lin, float32 sortie[3]) {
				sortie[0] = sortie[1] = sortie[2] = lin;
				NkEtalonnerCouleur(e, nullptr, sortie);
				return 0.2126f * sortie[0] + 0.7152f * sortie[1] + 0.0722f * sortie[2];
			}
		} // namespace

		int32 NkEtalonnageBancCinema() {
			int32 echecs = 0;
			auto verdict = [&](bool ok, const char *quoi, float64 mesure, const char *attendu) {
				NkPrintfSortie("[etalonnage-banc] cinema : %-58s mesure %.5g (%s) : %s\n", quoi, mesure, attendu, ok ? "VERT" : "ROUGE");
				if (!ok)
					++echecs;
			};
			NkEtalonnage cin;
			const bool lu = NkEtalonnagePreregle("cinema", cin);
			verdict(lu && !cin.EstNeutre() && !cin.PixelNeutre(), "preregle cinema : connu, non neutre", lu ? 1 : 0, "1");
			// les mesures : m[k] avec le preregle entier, mc[k] avec l'element k coupe
			const char *noms[7] = {"ombres", "epaule", "courbe_s", "chaud_froid", "grain", "vignette", "cadre"};
			for (uint32 coupe = 0; coupe < 8u; ++coupe) { // 0 : rien de coupe ; k + 1 : l'element k coupe
				NkEtalonnage e = cin;
				e.cadre = 2.39f;
				float32 *champs[7] = {&e.ombres, &e.epaule, &e.courbeS, &e.chaudFroid, &e.grain, &e.vignette, &e.cadre};
				if (coupe > 0u)
					*champs[coupe - 1u] = 0.f;
				const bool attendu = (coupe == 0u); // les criteres de l'element coupe doivent rougir
				float32 t[3], u[3];
				// 1 ombres : le rapport ombre / soleil (0,042 / 0,4154 : la v3.1) releve d'au moins 1,4 fois
				const float32 r = Gris(e, 0.042f, t) / Gris(e, 0.4154f, u) / (0.042f / 0.4154f);
				// 2 epaule : le blanc affiche descend sous 0,97 (et reste au-dessus de 0,9)
				float32 w[3];
				(void)Gris(e, 1.f, w);
				const float32 blanc = LumAff(w);
				// 3 courbe en S : la pente affichee entre les gris affiches 0,60 et 0,70 (hors releve, hors epaule) >= 1,06
				float32 a[3], b[3];
				(void)Gris(e, Decoder(0.60f), a);
				(void)Gris(e, Decoder(0.70f), b);
				const float32 pente = (LumAff(b) - LumAff(a)) / 0.1f;
				// 4 chaud-froid : un gris clair (affiche 0,85) vire a l'ambre, un gris d'ombre (0,35) au bleu-vert (>= 0,02)
				float32 hc[3], oc[3];
				(void)Gris(e, Decoder(0.85f), hc);
				(void)Gris(e, Decoder(0.35f), oc);
				const float32 ambre = Encoder(hc[0]) - Encoder(hc[2]), bleu = Encoder(oc[2]) - Encoder(oc[0]);
				// 5 6 7 au pixel, sur une image temoin 239 x 135 d'un gris uni 0,18 : le grain (ecart-type relatif, et
				// la meme image deux fois), la vignette (coin / centre), le cadre (lignes noires = 135 - 100)
				NkEtalonnagePixel f;
				f.grain = e.grain;
				f.vignette = e.vignette;
				f.cadre = e.cadre;
				const uint32 L = 239u, H = 135u, hu = 100u;
				float64 s = 0.0, s2 = 0.0;
				uint32 nGrain = 0u, lignesNoires = 0u;
				bool stable = true;
				float32 centre = 0.f, coin = 0.f;
				for (uint32 y = 0; y < H; ++y) {
					bool noire = true;
					for (uint32 x = 0; x < L; ++x) {
						float32 c[3] = {0.18f, 0.18f, 0.18f}, c2[3] = {0.18f, 0.18f, 0.18f};
						NkEtalonnagePixelAppliquer(f, (float32)x, (float32)y, L, H, c);
						NkEtalonnagePixelAppliquer(f, (float32)x, (float32)y, L, H, c2); // « l'image suivante »
						stable = stable && c[0] == c2[0] && c[1] == c2[1] && c[2] == c2[2];
						noire = noire && c[1] == 0.f;
						if (y >= 60u && y < 76u && x >= 100u && x < 140u) { // le centre : le grain seul y agit (d ~ 0)
							const float64 q = (float64)c[1] / 0.18;
							s += q;
							s2 += q * q;
							++nGrain;
						}
					}
					lignesNoires += noire ? 1u : 0u;
				}
				{ // la vignette mesuree sans le grain (son bruit de +-2 % au bord brouillerait le seuil)
					NkEtalonnagePixel fv = f;
					fv.grain = 0.f;
					float32 cc[3] = {0.18f, 0.18f, 0.18f}, cb[3] = {0.18f, 0.18f, 0.18f};
					NkEtalonnagePixelAppliquer(fv, (float32)(L / 2u), (float32)(H / 2u), L, H, cc);
					NkEtalonnagePixelAppliquer(fv, 0.f, 20.f, L, H, cb); // le bord gauche, dans l'image utile
					centre = cc[1];
					coin = cb[1];
				}
				const float64 moy = s / (float64)nGrain;
				const float32 et = math::NkSqrt((float32)(s2 / (float64)nGrain - moy * moy));
				const float32 vign = centre > 0.f ? coin / centre : 0.f;
				const bool ok[7] = {r >= 1.4f,
									blanc < 0.97f && blanc > 0.9f,
									pente >= 1.06f,
									ambre >= 0.02f && bleu >= 0.02f,
									et >= 0.004f && et <= 0.03f && stable,
									vign <= 0.92f && vign >= 0.6f,
									lignesNoires == H - hu};
				const float64 mes[7] = {r, blanc, pente, ambre < bleu ? ambre : bleu, et, vign, (float64)lignesNoires};
				const char *bornes[7] = {">= 1,4", "]0,9 ; 0,97[", ">= 1,06", "ambre et bleu >= 0,02", "[0,004 ; 0,03] et stable",
										 "[0,6 ; 0,92]", "= 35"};
				char quoi[96];
				for (uint32 k = 0; k < 7u; ++k) {
					if (coupe != 0u && coupe - 1u != k)
						continue; // l'element coupe : seul son critere est rejoue
					usize i = 0;
					const char *pre = coupe == 0u ? "" : "COUPE ";
					for (const char *q = pre; *q && i + 1 < sizeof(quoi); ++q)
						quoi[i++] = *q;
					for (const char *q = noms[k]; *q && i + 1 < sizeof(quoi); ++q)
						quoi[i++] = *q;
					quoi[i] = 0;
					verdict(ok[k] == attendu, quoi, mes[k], coupe == 0u ? bornes[k] : "doit sortir des bornes");
				}
			}
			// AU BIT : le neutre, la lecture du texte, le grain seul au pixel
			NkEtalonnage n0;
			verdict(n0.EstNeutre() && n0.PixelNeutre(), "neutre par defaut (couleur et pixel)", 1, "1");
			NkEtalonnage p1, p2;
			bool memes = NkEtalonnagePreregle("archviz_chaude", p1) && NkEtalonnageLireTexte("archviz_chaude", p2);
			const float32 essais[4][3] = {{0.02f, 0.05f, 0.1f}, {0.18f, 0.18f, 0.18f}, {0.6f, 0.3f, 0.1f}, {0.9f, 0.95f, 1.f}};
			for (uint32 k = 0; k < 4u; ++k) {
				float32 c1[3] = {essais[k][0], essais[k][1], essais[k][2]}, c2[3] = {essais[k][0], essais[k][1], essais[k][2]};
				NkEtalonnerCouleur(p1, nullptr, c1);
				NkEtalonnerCouleur(p2, nullptr, c2);
				memes = memes && c1[0] == c2[0] && c1[1] == c2[1] && c1[2] == c2[2];
			}
			verdict(memes, "texte « archviz_chaude » = le preregle, au bit", memes ? 1 : 0, "1");
			NkEtalonnage t1;
			const bool tl = NkEtalonnageLireTexte("cinema ombres=1.85 cadre=2.39 grain=0", t1);
			verdict(tl && t1.ombres == 1.85f && t1.cadre == 2.39f && t1.grain == 0.f && t1.epaule == cin.epaule,
					"texte « cinema ombres=1.85 cadre=2.39 grain=0 » lu", t1.ombres, "1,85");
			NkEtalonnage t2;
			const bool refus = !NkEtalonnageLireTexte("cinema inconnu=1", t2) && t2.EstNeutre() &&
							   !NkEtalonnageLireTexte("cinema ombres=abc", t2) && !NkEtalonnageLireTexte("hollywood", t2);
			verdict(refus, "cle inconnue, valeur illisible, preregle inconnu : refuses", refus ? 1 : 0, "1");
			bool grainBit = true;
			NkEtalonnagePixel g;
			g.grain = 0.37f;
			for (uint32 k = 0; k < 64u; ++k) {
				float32 c1[3] = {0.3f, 0.2f, 0.1f}, c2[3] = {0.3f, 0.2f, 0.1f};
				NkEtalonnagePixelAppliquer(g, (float32)(k * 7u), (float32)k, 640u, 480u, c1);
				NkGrainFilm((float32)(k * 7u), (float32)k, 0.37f, c2);
				grainBit = grainBit && c1[0] == c2[0] && c1[1] == c2[1] && c1[2] == c2[2];
			}
			verdict(grainBit, "grain seul au pixel = NkGrainFilm, au bit", grainBit ? 1 : 0, "1");
			// la table du traceur (index racine, 33^3) contre le calcul direct, sur le preregle cinema (le releve est raide)
			NkVector<float32> tab;
			tab.Resize((usize)kNkEtalonnageTaille * kNkEtalonnageTaille * kNkEtalonnageTaille * 4u);
			float32 pire = 0.f;
			NkEtalonnage cour = cin;
			cour.ombres = 1.85f;
			if (NkEtalonnageCuire(cour, nullptr, kNkEtalonnageTaille, tab.Data(), 1.f, true))
				for (uint32 i = 0; i < 40u; ++i) {
					const float32 v = 0.002f + 0.998f * (float32)i * (float32)i / 1521.f;
					float32 d[3] = {v, v * 0.8f, v * 0.6f}, tt[3] = {v, v * 0.8f, v * 0.6f};
					NkEtalonnerCouleur(cour, nullptr, d);
					NkEtalonnageLireTable(tab.Data(), kNkEtalonnageTaille, tt, true);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 ec = Abs(Encoder(d[k]) - Encoder(tt[k]));
						pire = ec > pire ? ec : pire;
					}
				}
			verdict(pire <= 0.01f, "table du traceur (ombres 1,85) = calcul direct (affiche, <= 0,01)", pire, "<= 0,01");
			NkPrintfSortie("[etalonnage-banc] cinema : %d echec(s)\n", (int)echecs);
			return echecs;
		}

	} // namespace renderer
} // namespace nkentseu
