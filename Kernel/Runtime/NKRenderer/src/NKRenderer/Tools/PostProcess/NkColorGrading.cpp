/**
 * @file NkColorGrading.cpp
 * @brief NkColorGrading.cpp — (02/12/2026) l'etalonnage des couleurs : voir NkColorGrading.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/PostProcess/NkColorGrading.h"
#include "NKRenderer/Tools/PostProcess/NkReadReal.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkOutput.h"
#include "NKThreading/NkMutex.h" // la table du traceur final, gardee sous un verrou

namespace nkentseu {
	namespace renderer {

		namespace {

			// la contre-epreuve du banc : la saturation et la courbe maitresse ignorees
			bool ColorGradingMutation() {
				static const bool sMutation = env::GetEnvVar("NK_ETALONNAGE_MUTATION") != nullptr;
				return sMutation;
			}

			// borne a [0, 1] ; un NaN (aucune comparaison vraie) devient 0
			float32 Clamp01(float32 v) {
				if (!(v > 0.f))
					return 0.f;
				return v < 1.f ? v : 1.f;
			}

			float32 Positive(float32 v) {
				return (v > 0.f) ? v : 0.f; // NaN -> 0
			}

			float32 Abs(float32 v) {
				return v < 0.f ? -v : v;
			}

			// le passage lisse de a a b (0 sous a, 1 au-dessus de b)
			float32 Lisse(float32 a, float32 b, float32 x) {
				float32 t = (x - a) / (b - a);
				t = !(t > 0.f) ? 0.f : (t < 1.f ? t : 1.f);
				return t * t * (3.f - 2.f * t);
			}

			// sRGB (IEC 61966-2-1)
			float32 Encoder(float32 x) {
				x = Clamp01(x);
				return x <= 0.0031308f ? 12.92f * x : 1.055f * math::NkPow(x, 1.f / 2.4f) - 0.055f;
			}

			float32 Decoder(float32 x) {
				x = Clamp01(x);
				return x <= 0.04045f ? x / 12.92f : math::NkPow((x + 0.055f) / 1.055f, 2.4f);
			}

			// la table 3D lue en trilineaire : `donnees` taille^3 entrees de `pas` reels (3 : .cube ; 4 : table cuite)
			void Trilineaire(const float32 *data, uint32 size, uint32 pas, const float32 entry[3], float32 output[3]) {
				const float32 m = (float32)(size - 1u);
				uint32 i0[3], i1[3];
				float32 f[3];
				for (uint32 k = 0; k < 3u; ++k) {
					const float32 x = Clamp01(entry[k]) * m;
					uint32 a = (uint32)x;
					if (a >= size - 1u)
						a = size - 2u;
					i0[k] = a;
					i1[k] = a + 1u;
					f[k] = x - (float32)a;
				}
				for (uint32 c = 0; c < 3u; ++c) {
					float32 acc = 0.f;
					for (uint32 corner = 0; corner < 8u; ++corner) {
						const uint32 ir = (corner & 1u) ? i1[0] : i0[0];
						const uint32 ig = (corner & 2u) ? i1[1] : i0[1];
						const uint32 ib = (corner & 4u) ? i1[2] : i0[2];
						const float32 w = ((corner & 1u) ? f[0] : 1.f - f[0]) * ((corner & 2u) ? f[1] : 1.f - f[1]) *
										  ((corner & 4u) ? f[2] : 1.f - f[2]);
						acc += w * data[((ib * size + ig) * size + ir) * pas + c];
					}
					output[c] = acc;
				}
			}

			bool IsSpace(char c) {
				return c == ' ' || c == '\t' || c == '\r';
			}

			bool SameWord(const char *a, usize na, const char *b) {
				usize i = 0;
				for (; i < na && b[i]; ++i)
					if (a[i] != b[i])
						return false;
				return i == na && b[i] == 0;
			}

			void Write(char *error, usize nError, const char *text) {
				if (!error || nError == 0)
					return;
				usize i = 0;
				for (; text && text[i] && i + 1 < nError; ++i)
					error[i] = text[i];
				error[i] = 0;
			}

			// un mot de la ligne [p, fin) : saute les espaces ; rend sa longueur (0 : plus de mot)
			usize NextWord(const char *&p, const char *end, const char *&word) {
				while (p < end && IsSpace(*p))
					++p;
				word = p;
				while (p < end && !IsSpace(*p))
					++p;
				return (usize)(p - word);
			}

			bool ReadNumber(const char *word, usize n, float32 &v) {
				char buffer[48];
				if (n == 0 || n >= sizeof(buffer))
					return false;
				for (usize i = 0; i < n; ++i)
					buffer[i] = word[i];
				buffer[n] = 0;
				return NkReadSignedReal(buffer, v);
			}

		} // namespace

		bool NkToneCurve::IsIdentity() const {
			if (n < 2u)
				return true;
			for (uint32 i = 0; i < n && i < 8u; ++i)
				if (Abs(p[i].x - p[i].y) > 1e-6f)
					return false;
			return true;
		}

		float32 NkToneCurve::Evaluate(float32 x) const {
			x = Clamp01(x);
			const uint32 m = n < 8u ? n : 8u;
			if (m < 2u)
				return x;
			// les abscisses doivent croitre strictement : sinon, la courbe est ignoree (l'identite), jamais une
			// division par 0
			for (uint32 k = 0; k + 1u < m; ++k)
				if (!(p[k + 1u].x > p[k].x))
					return x;
			if (x <= p[0].x)
				return Clamp01(p[0].y);
			if (x >= p[m - 1u].x)
				return Clamp01(p[m - 1u].y);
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
			return Clamp01(y);
		}

		void NkTableCube::Read(const float32 entry[3], float32 output[3]) const {
			if (size < 2u || rgb.Size() < (usize)size * size * size * 3u) {
				for (uint32 c = 0; c < 3u; ++c)
					output[c] = entry[c];
				return;
			}
			Trilineaire(rgb.Data(), size, 3u, entry, output);
		}

		bool NkColorGrading::IsNeutral(const NkTableCube *table) const {
			if (Abs(exposition) > 1e-6f || Abs(temperature) > 1e-6f || Abs(tint) > 1e-6f ||
				Abs(contraste - 1.f) > 1e-6f || Abs(saturation - 1.f) > 1e-6f || Abs(vibrance) > 1e-6f)
				return false;
			for (uint32 c = 0; c < 3u; ++c)
				if (Abs(report[c]) > 1e-6f || Abs(gamma[c] - 1.f) > 1e-6f || Abs(gain[c] - 1.f) > 1e-6f ||
					Abs(balance[c] - 1.f) > 1e-6f || !channelCurve[c].IsIdentity())
					return false;
			if (!curve.IsIdentity())
				return false;
			// les elements de couleur du style cinema
			if (shadows > 1e-6f || shoulder > 1e-6f || sCurve > 1e-6f || chaudFroid > 1e-6f)
				return false;
			return !(table && table->size >= 2u && lutForce > 1e-6f);
		}

		bool NkColorGrading::PixelNeutre() const {
			return !(grain > 0.f) && !(vignette > 0.f) && !(frame > 1.f);
		}

		void NkGradeColor(const NkColorGrading &e, const NkTableCube *table, float32 c[3]) {
			const bool mutation = ColorGradingMutation();
			float32 v[3] = {Positive(c[0]), Positive(c[1]), Positive(c[2])};
			// 1. exposition
			if (Abs(e.exposition) > 1e-6f) {
				const float32 k = math::NkPow(2.f, e.exposition);
				for (uint32 i = 0; i < 3u; ++i)
					v[i] *= k;
			}
			// 2. balance des blancs (et ses gains lineaires par canal)
			v[0] *= Positive(1.f + 0.2f * e.temperature) * Positive(e.balance[0]);
			v[1] *= Positive(1.f - 0.2f * e.tint) * Positive(e.balance[1]);
			v[2] *= Positive(1.f - 0.2f * e.temperature) * Positive(e.balance[2]);
			// 3. contraste (log autour de 0,18)
			if (Abs(e.contraste - 1.f) > 1e-6f)
				for (uint32 i = 0; i < 3u; ++i)
					if (v[i] > 1e-8f)
						v[i] = 0.18f * math::NkPow(v[i] / 0.18f, Positive(e.contraste));
			// 3b. le releve des ombres : la couleur x 2^(ombres w), w tire de la LUMINANCE (la teinte
			// gardee) et lisse en logarithme sur 3 diaphragmes sous le seuil ; borne a 1,9 (la pente reste > 0)
			if (e.shadows > 1e-6f) {
				const float32 o = e.shadows < 1.9f ? e.shadows : 1.9f;
				const float32 l = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				const float32 uh = math::NkLog2(e.shadowsThreshold > 1e-4f ? e.shadowsThreshold : 1e-4f);
				const float32 u = math::NkLog2(l > 1e-6f ? l : 1e-6f);
				const float32 k = math::NkPow(2.f, o * (1.f - Lisse(uh - 3.f, uh, u)));
				for (uint32 i = 0; i < 3u; ++i)
					v[i] *= k;
			}
			// 4. saturation et vibrance (luminance Rec. 709)
			if (!mutation && (Abs(e.saturation - 1.f) > 1e-6f || Abs(e.vibrance) > 1e-6f)) {
				const float32 lightValue = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				float32 mx = v[0], mn = v[0];
				for (uint32 i = 1; i < 3u; ++i) {
					mx = v[i] > mx ? v[i] : mx;
					mn = v[i] < mn ? v[i] : mn;
				}
				const float32 currentSaturation = mx > 1e-8f ? (mx - mn) / mx : 0.f;
				const float32 s = Positive(e.saturation) * Positive(1.f + e.vibrance * (1.f - currentSaturation));
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Positive(lightValue + (v[i] - lightValue) * s);
			}
			// 5. les valeurs affichees
			for (uint32 i = 0; i < 3u; ++i)
				v[i] = Encoder(v[i]);
			// 5b. l'epaule filmique : au-dessus du genou 0,7, k + t / (1 + e t / 0,3) (pente 1 au genou)
			if (e.shoulder > 1e-6f)
				for (uint32 i = 0; i < 3u; ++i)
					if (v[i] > 0.7f) {
						const float32 t = v[i] - 0.7f;
						v[i] = 0.7f + t / (1.f + e.shoulder * t / 0.3f);
					}
			// 5c. la courbe en S (pivot 0,5 ; pentes 1 - s aux bouts, 1 + s / 2 au milieu)
			if (e.sCurve > 1e-6f) {
				const float32 s = e.sCurve < 1.f ? e.sCurve : 1.f;
				for (uint32 i = 0; i < 3u; ++i)
					v[i] += s * (v[i] * v[i] * (3.f - 2.f * v[i]) - v[i]);
			}
			// 5d. l'accord chaud-froid : ambre dans les lumieres et la peau (rouge > vert > bleu), bleu-vert dans les
			// ombres (le noir reste noir) ; le decalage est rendu de luminance nulle
			if (e.chaudFroid > 1e-6f) {
				const float32 l = 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
				const float32 wh = Lisse(0.55f, 0.95f, l);
				const float32 ws = Lisse(0.f, 0.1f, l) * (1.f - Lisse(0.25f, 0.65f, l));
				const float32 sk = Clamp01((v[0] - v[1]) * 5.f) * Clamp01((v[1] - v[2]) * 5.f);
				const float32 wa = wh > 0.35f * sk ? wh : 0.35f * sk;
				const float32 wt = ws * (1.f - sk);
				const float32 ambre[3] = {0.05f, 0.012f, -0.05f}, blueGreen[3] = {-0.05f, 0.012f, 0.04f};
				float32 o[3];
				for (uint32 i = 0; i < 3u; ++i)
					o[i] = e.chaudFroid * (wa * ambre[i] + wt * blueGreen[i]);
				const float32 y = 0.2126f * o[0] + 0.7152f * o[1] + 0.0722f * o[2];
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Clamp01(v[i] + o[i] - y);
			}
			// 6. releve, gain, gamma
			for (uint32 i = 0; i < 3u; ++i) {
				v[i] = Clamp01(e.gain[i] * (v[i] + e.report[i] * (1.f - v[i])));
				if (Abs(e.gamma[i] - 1.f) > 1e-6f && e.gamma[i] > 1e-4f && v[i] > 0.f)
					v[i] = math::NkPow(v[i], 1.f / e.gamma[i]);
			}
			// 7. les courbes
			for (uint32 i = 0; i < 3u; ++i) {
				if (!mutation)
					v[i] = e.curve.Evaluate(v[i]);
				v[i] = e.channelCurve[i].Evaluate(v[i]);
			}
			// 8. la table .cube
			if (table && table->size >= 2u && e.lutForce > 1e-6f) {
				float32 t[3];
				table->Read(v, t);
				const float32 f = Clamp01(e.lutForce);
				for (uint32 i = 0; i < 3u; ++i)
					v[i] = Clamp01(v[i] + (t[i] - v[i]) * f);
			}
			// 9. retour au lineaire
			for (uint32 i = 0; i < 3u; ++i)
				c[i] = Decoder(v[i]);
		}

		bool NkGradingBake(const NkColorGrading &e, const NkTableCube *table, uint32 size, float32 *output,
						   float32 colorGamma, bool rootIndex) {
			if (!output || size < 2u || size > 64u)
				return false;
			// l'encodage : 1 (lineaire, la chaine sRGB) n'appelle aucune puissance (la table d'avant, au bit)
			const bool encodee = colorGamma > 1e-3f && Abs(colorGamma - 1.f) > 1e-6f;
			const float32 g = encodee ? colorGamma : 1.f;
			// (15/12/2026, A1-bis) la vraie courbe sRGB (pp_tonemap, gamma > 8,5) : Decoder et Encoder, pas une
			// puissance
			const bool srgb = colorGamma > 8.5f;
			const float32 m = (float32)(size - 1u);
			for (uint32 b = 0; b < size; ++b)
				for (uint32 gv = 0; gv < size; ++gv)
					for (uint32 r = 0; r < size; ++r) {
						float32 c[3] = {(float32)r / m, (float32)gv / m, (float32)b / m};
						for (uint32 k = 0; k < 3u; ++k) {
							if (rootIndex && !ColorGradingMutation()) // (contre-epreuve : la racine oubliee a la cuisson)
								c[k] = c[k] * c[k];
							if (encodee && c[k] > 0.f)
								c[k] = srgb ? Decoder(c[k]) : math::NkPow(c[k], g);
						}
						NkGradeColor(e, table, c);
						if (encodee)
							for (uint32 k = 0; k < 3u; ++k)
								c[k] = c[k] > 0.f ? (srgb ? Encoder(c[k]) : math::NkPow(c[k], 1.f / g)) : 0.f;
						float32 *o = output + ((usize)(b * size + gv) * size + r) * 4u;
						o[0] = c[0];
						o[1] = c[1];
						o[2] = c[2];
						o[3] = 1.f;
					}
			return true;
		}

		void NkGradingReadTable(const float32 *table, uint32 size, float32 c[3], bool rootIndex) {
			if (!table || size < 2u)
				return;
			float32 e[3] = {c[0], c[1], c[2]};
			if (rootIndex)
				for (uint32 k = 0; k < 3u; ++k)
					e[k] = math::NkSqrt(Clamp01(e[k]));
			Trilineaire(table, size, 4u, e, c);
		}

		// ── (02/12/2026) la table du traceur final, gardee sous un verrou ─────────────────────────────────────
		namespace {
			threading::NkMutex &TracerLock() {
				static threading::NkMutex sLock;
				return sLock;
			}

			NkVector<float32> &TracerTable() {
				static NkVector<float32> sTable;
				return sTable;
			}

			uint32 &TracerSize() {
				static uint32 sSize = 0u;
				return sSize;
			}

			// la vignette et le cadre du style cinema (le grain a sa propre voie : TracerGrain)
			NkColorGradingPixel &TracerPixel() {
				static NkColorGradingPixel sPixel;
				return sPixel;
			}
		} // namespace

		void NkTracerGradingSet(const NkColorGrading &e, const NkTableCube *table, bool force) {
			NkVector<float32> t;
			uint32 n = 0u;
			if (force || !e.IsNeutral(table)) {
				n = kNkGradingSize;
				t.Resize((usize)n * n * n * 4u);
				if (!NkGradingBake(e, table, n, t.Data(), 1.f, true))
					n = 0u;
			}
			threading::NkScopedLockMutex lock(TracerLock());
			TracerTable() = t;
			TracerSize() = n;
			TracerPixel().vignette = e.vignette > 0.f ? (e.vignette < 1.f ? e.vignette : 1.f) : 0.f;
			TracerPixel().frame = e.frame > 1.f ? e.frame : 0.f;
		}

		void NkColorGradingApplyPixel(const NkColorGradingPixel &f, float32 px, float32 py, uint32 L, uint32 H,
										float32 c[3]) {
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
			if (f.frame > 1.f) {				 // bandes noires : la hauteur utile L / cadre, centree
				const float32 hu = (float32)(uint32)((float32)L / f.frame + 0.5f);
				if (hu < (float32)H) {
					const float32 top = (float32)(uint32)(((float32)H - hu) * 0.5f);
					if (py < top || py >= top + hu)
						c[0] = c[1] = c[2] = 0.f;
				}
			}
		}

		bool NkTracerGradingCopy(NkVector<float32> &table, uint32 &size) {
			threading::NkScopedLockMutex lock(TracerLock());
			size = TracerSize();
			if (size < 2u)
				return false;
			table = TracerTable();
			return true;
		}

		// ── (02/12/2026) LE GRAIN DE FILM (voir NkColorGrading.h) : la loi de pp_tonemap, ecrite une seconde
		// fois pour le traceur final et le banc. Le hachage de Dave Hoskins sans trigonometrie (un sinus varie d'une
		// carte a l'autre).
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

			float32 &TracerGrain() {
				static float32 sGrain = 0.f;
				return sGrain;
			}
		} // namespace

		float32 NkGrainBruit(float32 px, float32 py) {
			if (ColorGradingMutation()) // (contre-epreuve du banc : un seul tirage, un bruit uniforme et non
									  // triangulaire)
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

		void NkTracerGradingGrain(float32 force) {
			threading::NkScopedLockMutex lock(TracerLock());
			TracerGrain() = (force > 0.f) ? (force > 1.f ? 1.f : force) : 0.f;
		}

		float32 NkTracerGradingGrainStrength() {
			threading::NkScopedLockMutex lock(TracerLock());
			return TracerGrain();
		}

		NkColorGradingPixel NkTracerGradingPixel() {
			threading::NkScopedLockMutex lock(TracerLock());
			NkColorGradingPixel p = TracerPixel();
			p.grain = TracerGrain();
			return p;
		}

		bool NkCubeTableRead(const char *text, usize n, NkTableCube &table, char *error, usize nError) {
			table.size = 0;
			table.rgb.Clear();
			for (uint32 c = 0; c < 3u; ++c) {
				table.domainMin[c] = 0.f;
				table.domainMax[c] = 1.f;
			}
			if (!text || n == 0) {
				Write(error, nError, "texte vide");
				return false;
			}
			uint32 size = 0;
			usize expected = 0, readCount = 0;
			NkVector<float32> values;
			const char *p = text;
			const char *end = text + n;
			while (p < end) {
				const char *begin = p;
				while (p < end && *p != '\n')
					++p;
				const char *lineEnd = p;
				if (p < end)
					++p;
				const char *q = begin;
				const char *word = nullptr;
				const usize nm = NextWord(q, lineEnd, word);
				if (nm == 0 || word[0] == '#')
					continue;
				if (SameWord(word, nm, "TITLE") || SameWord(word, nm, "LUT_1D_SIZE") ||
					SameWord(word, nm, "LUT_1D_INPUT_RANGE")) {
					if (!SameWord(word, nm, "TITLE")) {
						Write(error, nError, "table 1D : seules les tables 3D sont lues");
						return false;
					}
					continue;
				}
				if (SameWord(word, nm, "LUT_3D_SIZE")) {
					const char *m2 = nullptr;
					const usize n2 = NextWord(q, lineEnd, m2);
					float32 t = 0.f;
					if (!ReadNumber(m2, n2, t) || t < 2.f || t > 65.f || (float32)(uint32)t != t) {
						Write(error, nError, "LUT_3D_SIZE absente ou hors de 2 a 65");
						return false;
					}
					size = (uint32)t;
					expected = (usize)size * size * size * 3u;
					values.Reserve(expected);
					continue;
				}
				if (SameWord(word, nm, "DOMAIN_MIN") || SameWord(word, nm, "DOMAIN_MAX")) {
					float32 *dst = SameWord(word, nm, "DOMAIN_MIN") ? table.domainMin : table.domainMax;
					for (uint32 c = 0; c < 3u; ++c) {
						const char *m2 = nullptr;
						const usize n2 = NextWord(q, lineEnd, m2);
						if (!ReadNumber(m2, n2, dst[c])) {
							Write(error, nError, "DOMAIN_MIN / DOMAIN_MAX illisible");
							return false;
						}
					}
					continue;
				}
				// une ligne de valeurs : trois nombres
				if (size == 0) {
					Write(error, nError, "des valeurs avant LUT_3D_SIZE");
					return false;
				}
				const char *m1 = word;
				usize n1 = nm;
				for (uint32 c = 0; c < 3u; ++c) {
					float32 v = 0.f;
					if (c > 0)
						n1 = NextWord(q, lineEnd, m1);
					if (!ReadNumber(m1, n1, v)) {
						Write(error, nError, "une valeur illisible ou manquante");
						return false;
					}
					if (readCount >= expected) {
						Write(error, nError, "plus de valeurs que LUT_3D_SIZE^3");
						return false;
					}
					values.PushBack(v);
					++readCount;
				}
				const char *m4 = nullptr;
				if (NextWord(q, lineEnd, m4) != 0) {
					Write(error, nError, "plus de trois nombres sur une ligne");
					return false;
				}
			}
			if (size == 0 || readCount != expected) {
				Write(error, nError, size == 0 ? "LUT_3D_SIZE absente" : "moins de valeurs que LUT_3D_SIZE^3");
				return false;
			}
			// le domaine ramene a [0, 1] (l'entree de Lire), les valeurs aussi
			for (uint32 c = 0; c < 3u; ++c)
				if (!(table.domainMax[c] > table.domainMin[c])) {
					Write(error, nError, "DOMAIN_MAX doit depasser DOMAIN_MIN");
					return false;
				}
			for (usize i = 0; i < expected; ++i) {
				const uint32 c = (uint32)(i % 3u);
				values[i] = (values[i] - table.domainMin[c]) / (table.domainMax[c] - table.domainMin[c]);
			}
			table.rgb = values;
			table.size = size;
			Write(error, nError, "");
			return true;
		}

		namespace {
			// « cinema » ajoute ; v d'avant, gardee : kPreregles[3] = {neutre, archviz_chaude, crepuscule}
			const char *const kPreregles[4] = {"neutre", "archviz_chaude", "crepuscule", "cinema"};
			constexpr uint32 kNbPreregles = 4u;
		} // namespace

		uint32 NkColorGradingPresetCount() {
			return kNbPreregles;
		}

		const char *NkGradingPresetName(uint32 i) {
			return i < kNbPreregles ? kPreregles[i] : nullptr;
		}

		bool NkColorGradingPreset(const char *name, NkColorGrading &e) {
			if (!name)
				return false;
			uint32 k = kNbPreregles;
			for (uint32 i = 0; i < kNbPreregles; ++i) {
				const char *a = name;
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
			e = NkColorGrading{};
			if (k == 3u) { // (Rodolf, 03/12 : « je veux un style cinema hollywoodien »)
				e.shadows = 1.f;
				e.shadowsThreshold = 0.3f;
				e.shoulder = 0.25f;
				e.sCurve = 0.3f;
				e.chaudFroid = 0.6f;
				e.grain = 0.12f;
				e.vignette = 0.15f;
				e.frame = 0.f; // en option : cadre=2.39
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
				e.report[2] = 0.03f;
				e.gain[0] = 1.05f;
				e.gain[1] = 0.98f;
				e.gain[2] = 0.9f;
				e.exposition = -0.25f;
			}
			return true;
		}

		bool NkGradingReadText(const char *text, NkColorGrading &e, char *error, usize nError) {
			e = NkColorGrading{};
			if (!text) {
				Write(error, nError, "texte absent");
				return false;
			}
			const char *p = text;
			const char *end = text;
			while (*end)
				++end;
			const char *word = nullptr;
			usize n = NextWord(p, end, word);
			char name[48];
			if (n == 0 || n >= sizeof(name)) {
				Write(error, nError, "preregle absent ou trop long");
				return false;
			}
			for (usize i = 0; i < n; ++i)
				name[i] = word[i];
			name[n] = 0;
			if (!NkColorGradingPreset(name, e)) {
				Write(error, nError, "preregle inconnu");
				return false;
			}

			struct Key {
					const char *name;
					float32 *field;
			};

			const Key keys[14] = {{"exposition", &e.exposition},  {"temperature", &e.temperature},
								  {"teinte", &e.tint},		  {"contraste", &e.contraste},
								  {"saturation", &e.saturation},  {"vibrance", &e.vibrance},
								  {"ombres", &e.shadows},		  {"ombres_seuil", &e.shadowsThreshold},
								  {"epaule", &e.shoulder},		  {"courbe_s", &e.sCurve},
								  {"chaud_froid", &e.chaudFroid}, {"grain", &e.grain},
								  {"vignette", &e.vignette},	  {"cadre", &e.frame}};
			while ((n = NextWord(p, end, word)) != 0) {
				usize eg = 0;
				while (eg < n && word[eg] != '=')
					++eg;
				float32 v = 0.f;
				bool lu = false;
				if (eg > 0 && eg < n && ReadNumber(word + eg + 1, n - eg - 1, v))
					for (uint32 k = 0; k < 14u && !lu; ++k)
						if (SameWord(word, eg, keys[k].name)) {
							*keys[k].field = v;
							lu = true;
						}
				if (!lu) {
					e = NkColorGrading{};
					Write(error, nError, "cle inconnue ou valeur illisible (cle=valeur)");
					return false;
				}
			}
			Write(error, nError, "");
			return true;
		}

		int32 NkColorGradingCinemaBench(); // plus bas

		int32 NkColorGradingBench() {
			int32 failures = 0;
			NkPrintfOutput("[etalonnage-banc] contre-epreuve NK_ETALONNAGE_MUTATION : %s\n",
						   ColorGradingMutation() ? "POSEE (saturation et courbe ignorees : le banc doit rougir)"
												: "absente");
			auto verdict = [&](bool ok, const char *what, float64 mesure, float64 expected) {
				NkPrintfOutput("[etalonnage-banc] %-66s mesure %.7g attendu %.7g : %s\n", what, mesure, expected,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			auto nearby = [](float32 a, float32 b, float32 tol) {
				// Égalité à une tolérance près.
				return Abs(a - b) <= tol;
			};
			auto attempt = [&](const char *what, const NkColorGrading &e, const NkTableCube *t, float32 r, float32 g,
							   float32 b, float32 ar, float32 ag, float32 ab) {
				float32 c[3] = {r, g, b};
				NkGradeColor(e, t, c);
				const float32 deviation = Abs(c[0] - ar) + Abs(c[1] - ag) + Abs(c[2] - ab);
				verdict(deviation <= 2e-4f, what, (float64)deviation, 0.0);
			};
			// (1) neutre par defaut, les preregles
			{
				NkColorGrading e;
				verdict(e.IsNeutral(), "defaut : neutre (rien n'est applique, le rendu reste au bit)",
						e.IsNeutral() ? 1 : 0, 1);
				NkColorGrading p;
				bool neutreOk = NkColorGradingPreset("neutre", p) && p.IsNeutral();
				verdict(neutreOk, "preregle « neutre » : neutre", neutreOk ? 1 : 0, 1);
				bool others = NkColorGradingPreset("archviz_chaude", p) && !p.IsNeutral() &&
							  NkColorGradingPreset("crepuscule", p) && !p.IsNeutral();
				verdict(others, "preregles archviz_chaude, crepuscule : non neutres", others ? 1 : 0, 1);
				verdict(!NkColorGradingPreset("inconnu", p), "preregle inconnu : refuse", 1, 1);
			}
			// (2) la cuisson neutre est l'identite
			{
				NkColorGrading e;
				const uint32 n = 17u;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				const bool baked = NkGradingBake(e, nullptr, n, t.Data());
				float32 worst = 0.f;
				for (uint32 b = 0; b < n; ++b)
					for (uint32 g = 0; g < n; ++g)
						for (uint32 r = 0; r < n; ++r) {
							const float32 *o = t.Data() + ((usize)(b * n + g) * n + r) * 4u;
							const float32 a[3] = {(float32)r / 16.f, (float32)g / 16.f, (float32)b / 16.f};
							for (uint32 c = 0; c < 3u; ++c)
								worst = Abs(o[c] - a[c]) > worst ? Abs(o[c] - a[c]) : worst;
						}
				verdict(baked && worst <= 1e-5f, "cuisson neutre (17^3) = identite, pire ecart", (float64)worst, 0.0);
				verdict(!NkGradingBake(e, nullptr, 1u, t.Data()) && !NkGradingBake(e, nullptr, 65u, t.Data()) &&
							!NkGradingBake(e, nullptr, 8u, nullptr),
						"cuisson : taille hors 2..64 ou sortie nulle refusees", 1, 1);
			}
			// (3) des valeurs connues (calculees d'avance, hors de ce code : sRGB 0,25 -> 0,0508761 ; 0,5 -> 0,2140411
			// ;
			//     0,75 -> 0,5225216)
			{
				NkColorGrading e;
				e.saturation = 0.f;
				attempt("saturation 0 : (0,5 0,2 0,1) -> la luminance 0,25656", e, nullptr, 0.5f, 0.2f, 0.1f, 0.25656f,
						0.25656f, 0.25656f);
				e = NkColorGrading{};
				e.exposition = 1.f;
				attempt("exposition +1 : (0,2 0,1 0,05) -> le double", e, nullptr, 0.2f, 0.1f, 0.05f, 0.4f, 0.2f, 0.1f);
				e = NkColorGrading{};
				e.temperature = 1.f;
				attempt("temperature +1 : gris 0,2 -> (0,24 0,2 0,16)", e, nullptr, 0.2f, 0.2f, 0.2f, 0.24f, 0.2f,
						0.16f);
				e = NkColorGrading{};
				e.contraste = 2.f;
				attempt("contraste 2 : 0,36 -> 0,72 (0,18 x 2^2)", e, nullptr, 0.36f, 0.36f, 0.36f, 0.72f, 0.72f,
						0.72f);
				e = NkColorGrading{};
				e.vibrance = 1.f;
				attempt("vibrance 1 : (0,4 0,2 0,2) -> (0,47874 0,17874 0,17874)", e, nullptr, 0.4f, 0.2f, 0.2f,
						0.47874f, 0.17874f, 0.17874f);
				e = NkColorGrading{};
				e.gain[0] = e.gain[1] = e.gain[2] = 2.f;
				attempt("gain 2 : affiche 0,25 -> 0,5", e, nullptr, 0.0508761f, 0.0508761f, 0.0508761f, 0.2140411f,
						0.2140411f, 0.2140411f);
				e = NkColorGrading{};
				e.report[0] = e.report[1] = e.report[2] = 0.5f;
				attempt("releve 0,5 : noir -> affiche 0,5", e, nullptr, 0.f, 0.f, 0.f, 0.2140411f, 0.2140411f,
						0.2140411f);
				e = NkColorGrading{};
				e.gamma[0] = e.gamma[1] = e.gamma[2] = 2.f;
				attempt("gamma 2 : affiche 0,25 -> 0,5", e, nullptr, 0.0508761f, 0.0508761f, 0.0508761f, 0.2140411f,
						0.2140411f, 0.2140411f);
				e = NkColorGrading{};
				e.curve.n = 3;
				e.curve.p[0] = {0.f, 0.f};
				e.curve.p[1] = {0.5f, 0.75f};
				e.curve.p[2] = {1.f, 1.f};
				attempt("courbe (0,0) (0,5 0,75) (1,1) : affiche 0,5 -> 0,75", e, nullptr, 0.2140411f, 0.2140411f,
						0.2140411f, 0.5225216f, 0.5225216f, 0.5225216f);
				// monotone : la courbe ne redescend jamais
				bool monotone = true;
				float32 before = -1.f;
				for (uint32 i = 0; i <= 100u; ++i) {
					const float32 y = e.curve.Evaluate((float32)i / 100.f);
					monotone = monotone && y >= before - 1e-6f;
					before = y;
				}
				verdict(monotone, "courbe monotone (101 points)", monotone ? 1 : 0, 1);
				e = NkColorGrading{};
				e.channelCurve[0].n = 2;
				e.channelCurve[0].p[0] = {0.f, 0.5f};
				e.channelCurve[0].p[1] = {1.f, 1.f};
				attempt("courbe du rouge (0 -> 0,5) : noir -> (affiche 0,5, 0, 0)", e, nullptr, 0.f, 0.f, 0.f,
						0.2140411f, 0.f, 0.f);
			}
			// (4) les tables .cube : identite, inverse, textes mal formes
			{
				const char *ident =
					"# identite\nTITLE \"identite\"\nLUT_3D_SIZE 2\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n"
					"0 1 1\n1 1 1\n";
				NkTableCube t;
				char err[96];
				usize n = 0;
				while (ident[n])
					++n;
				const bool lu = NkCubeTableRead(ident, n, t, err, sizeof(err));
				verdict(lu && t.size == 2u, "table .cube d'identite lue (taille 2)", (float64)t.size, 2.0);
				NkColorGrading e;
				e.lutForce = 1.f;
				verdict(!e.IsNeutral(&t), "lutForce 1 avec une table : non neutre", 1, 1);
				attempt("table d'identite, force 1 : (0,3 0,6 0,1) inchangee", e, &t, 0.3f, 0.6f, 0.1f, 0.3f, 0.6f,
						0.1f);
				const char *inv = "LUT_3D_SIZE 2\n1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n";
				n = 0;
				while (inv[n])
					++n;
				NkTableCube ti;
				NkCubeTableRead(inv, n, ti, err, sizeof(err));
				attempt("table inverse (1 - x) : affiche 0,25 -> 0,75", e, &ti, 0.0508761f, 0.0508761f, 0.0508761f,
						0.5225216f, 0.5225216f, 0.5225216f);
				const char *mauvais[6] = {"",
										  "LUT_3D_SIZE 2\n0 0 0\n",
										  "LUT_3D_SIZE 1\n0 0 0\n",
										  "LUT_3D_SIZE 99\n",
										  "LUT_3D_SIZE 2\n0 0 x\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n",
										  "0 0 0\nLUT_3D_SIZE 2\n"};
				uint32 refuses = 0;
				for (uint32 k = 0; k < 6u; ++k) {
					usize m = 0;
					while (mauvais[k][m])
						++m;
					NkTableCube tm;
					if (!NkCubeTableRead(mauvais[k], m, tm, err, sizeof(err)) && tm.size == 0u)
						++refuses;
				}
				verdict(refuses == 6u, "textes .cube mal formes refuses (vide, tronque, 1, 99, x, ordre)", refuses, 6);
			}
			// (5) le chemin du traceur : la table cuite lue en trilineaire = le calcul direct aux noeuds, et proche
			// entre eux
			{
				NkColorGrading e;
				NkColorGradingPreset("archviz_chaude", e);
				const uint32 n = 17u;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				NkGradingBake(e, nullptr, n, t.Data());
				float32 worstNode = 0.f, worstBetween = 0.f;
				for (uint32 i = 0; i < 64u; ++i) {
					const float32 a[3] = {(float32)(i % 4u) / 3.f, (float32)((i / 4u) % 4u) / 3.f,
										  (float32)(i / 16u) / 3.f};
					// aux noeuds de la grille 17 (x / 16)
					float32 g[3] = {(float32)((i * 5u) % 17u) / 16.f, (float32)((i * 3u) % 17u) / 16.f,
									(float32)((i * 7u) % 17u) / 16.f};
					float32 d[3] = {g[0], g[1], g[2]};
					NkGradingReadTable(t.Data(), n, g);
					NkGradeColor(e, nullptr, d);
					for (uint32 c = 0; c < 3u; ++c)
						worstNode = Abs(g[c] - d[c]) > worstNode ? Abs(g[c] - d[c]) : worstNode;
					float32 h[3] = {a[0] * 0.9f + 0.03f, a[1] * 0.9f + 0.03f, a[2] * 0.9f + 0.03f};
					float32 k[3] = {h[0], h[1], h[2]};
					NkGradingReadTable(t.Data(), n, h);
					NkGradeColor(e, nullptr, k);
					for (uint32 c = 0; c < 3u; ++c)
						worstBetween = Abs(h[c] - k[c]) > worstBetween ? Abs(h[c] - k[c]) : worstBetween;
				}
				verdict(worstNode <= 1e-5f, "table cuite (archviz_chaude) aux noeuds = calcul direct",
						(float64)worstNode, 0.0);
				verdict(worstBetween <= 0.01f, "table cuite entre les noeuds : ecart <= 0,01", (float64)worstBetween,
						0.01);
			}
			// (7) (02/12/2026) LA BALANCE LINEAIRE, L'ENCODAGE DE LA TABLE, LE TRACEUR FINAL
			{
				// la balance : gains lineaires par canal (0,5 x 1,2 = 0,6 ; 0,5 x 0,8 = 0,4 ; le vert garde 0,5)
				NkColorGrading b;
				b.balance[0] = 1.2f;
				b.balance[2] = 0.8f;
				attempt("balance (1,2 ; 1 ; 0,8) sur 0,5 gris", b, nullptr, 0.5f, 0.5f, 0.5f, 0.6f, 0.5f, 0.4f);
				verdict(!b.IsNeutral(), "balance != 1 : non neutre", b.IsNeutral() ? 0 : 1, 1);
				// l'index racine, table neutre : l'identite a l'interpolation pres (x^2 entre les noeuds de la racine)
				const uint32 n = kNkGradingSize;
				NkVector<float32> t;
				t.Resize((usize)n * n * n * 4u);
				NkColorGrading neutre;
				const bool baked = NkGradingBake(neutre, nullptr, n, t.Data(), 1.f, true);
				float32 worst = 0.f, worstShadow = 0.f;
				for (uint32 i = 0; i < 997u; ++i) {
					// des couleurs de 0 a 1, serrees dans les ombres (x^3)
					const float32 a = (float32)i / 996.f;
					float32 c[3] = {a * a * a, a * a, a};
					const float32 d[3] = {c[0], c[1], c[2]};
					NkGradingReadTable(t.Data(), n, c, true);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 ec = Abs(c[k] - d[k]);
						worst = ec > worst ? ec : worst;
						if (d[k] < 0.02f)
							worstShadow = ec > worstShadow ? ec : worstShadow;
					}
				}
				verdict(baked && worst <= 3e-4f, "index racine, table neutre : l'identite (<= 3e-4, h^2 / 4)",
						(float64)worst, 3e-4);
				verdict(baked && worstShadow <= 3e-4f, "index racine, ombres (< 0,02) : l'identite (<= 3e-4)",
						(float64)worstShadow, 3e-4);
				// l'encodage gamma 2,2 (pp_tonemap sans chaine sRGB) : la table lue a la couleur encodee rend la
				// couleur etalonnee encodee, calculee directement. Index = la couleur encodee (sans racine : NKCraft ne
				// la prend que sur une couleur lineaire ; avec, 0,0133 : les noeuds des lumieres trop espaces)
				NkColorGrading w;
				NkColorGradingPreset("archviz_chaude", w);
				const bool bakedG = NkGradingBake(w, nullptr, n, t.Data(), 2.2f, false);
				float32 worstG = 0.f;
				for (uint32 i = 1; i < 60u; ++i) {
					const float32 lin[3] = {(float32)i / 60.f, (float32)((i * 7u) % 60u) / 60.f,
											(float32)((i * 13u) % 60u) / 60.f};
					float32 enc[3], dir[3] = {lin[0], lin[1], lin[2]};
					for (uint32 k = 0; k < 3u; ++k)
						enc[k] = math::NkPow(lin[k], 1.f / 2.2f);
					NkGradingReadTable(t.Data(), n, enc, false);
					NkGradeColor(w, nullptr, dir);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 expected = math::NkPow(dir[k], 1.f / 2.2f);
						worstG = Abs(enc[k] - expected) > worstG ? Abs(enc[k] - expected) : worstG;
					}
				}
				verdict(bakedG && worstG <= 0.01f, "encodage gamma 2,2 : table(encodee) = encode(etalonne) (<= 0,01)",
						(float64)worstG, 0.01);
				// (15/12/2026, A1-bis) la meme loi sous la vraie courbe sRGB (kNkOutputGammaSrgb). TEMOIN : la table
				// cuite en puissance 2,2 et lue par une couleur sRGB doit s'en ecarter davantage (sinon ce critere ne
				// verrait rien).
				const bool bakedS = NkGradingBake(w, nullptr, n, t.Data(), kNkOutputGammaSrgb, false);
				NkVector<float32> tP;
				tP.Resize((usize)n * n * n * 4u);
				const bool bakedP = NkGradingBake(w, nullptr, n, tP.Data(), 2.2f, false);
				float32 worstS = 0.f, worstP = 0.f;
				for (uint32 i = 1; i < 60u; ++i) {
					const float32 lin[3] = {(float32)i / 600.f, (float32)((i * 7u) % 60u) / 600.f,
											(float32)((i * 13u) % 60u) / 600.f};
					float32 encS[3], encP[3], dir[3] = {lin[0], lin[1], lin[2]};
					for (uint32 k = 0; k < 3u; ++k)
						encS[k] = encP[k] = Encoder(lin[k]);
					NkGradingReadTable(t.Data(), n, encS, false);
					NkGradingReadTable(tP.Data(), n, encP, false);
					NkGradeColor(w, nullptr, dir);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 expected = Encoder(dir[k]);
						worstS = Abs(encS[k] - expected) > worstS ? Abs(encS[k] - expected) : worstS;
						worstP = Abs(encP[k] - expected) > worstP ? Abs(encP[k] - expected) : worstP;
					}
				}
				verdict(bakedS && worstS <= 0.01f,
						"encodage sRGB vrai, ombres (< 0,1) : table(encodee) = encode(etalonne) (<= 0,01)",
						(float64)worstS, 0.01);
				verdict(bakedP && worstP > worstS, "temoin : la table en puissance lue en sRGB s'ecarte davantage",
						(float64)worstP, (float64)worstS);
				// le traceur final : neutre -> aucune table ; un preregle -> 33^3 ; « forcer » -> l'identite ; neutre
				// de nouveau -> retiree (le rechargement) ; une avalanche de poses : la derniere compte
				NkVector<float32> tt;
				uint32 nt = 7u;
				NkTracerGradingSet(neutre, nullptr);
				const bool withoutTable = !NkTracerGradingCopy(tt, nt) && nt == 0u;
				verdict(withoutTable, "traceur : neutre -> aucune table (son image au bit)", withoutTable ? 1 : 0, 1);
				NkTracerGradingSet(w, nullptr);
				const bool withIt = NkTracerGradingCopy(tt, nt) && nt == n && tt.Size() == (usize)n * n * n * 4u;
				float32 ecT = 1.f;
				if (withIt) {
					float32 c[3] = {0.3f, 0.2f, 0.7f}, d[3] = {0.3f, 0.2f, 0.7f};
					NkGradingReadTable(tt.Data(), nt, c, true);
					NkGradeColor(w, nullptr, d);
					ecT = Abs(c[0] - d[0]) + Abs(c[1] - d[1]) + Abs(c[2] - d[2]);
				}
				verdict(withIt && ecT <= 0.01f, "traceur : preregle -> table 33^3, lue = calcul direct (<= 0,01)",
						(float64)ecT, 0.01);
				NkTracerGradingSet(neutre, nullptr, true);
				// la borne : x^2 interpole entre deux noeuds de la racine (pas h = 1/32) s'ecarte d'au plus h^2/4 =
				// 2,44e-4, PAR CANAL (le premier critere sommait les trois canaux : 4,86e-4)
				float32 ecI = 1.f;
				if (NkTracerGradingCopy(tt, nt)) {
					float32 c[3] = {0.004f, 0.18f, 0.9f};
					const float32 a[3] = {0.004f, 0.18f, 0.9f};
					NkGradingReadTable(tt.Data(), nt, c, true);
					ecI = 0.f;
					for (uint32 k = 0; k < 3u; ++k)
						ecI = Abs(c[k] - a[k]) > ecI ? Abs(c[k] - a[k]) : ecI;
				}
				verdict(ecI <= 2.5e-4f, "traceur : forcer -> table d'identite (par canal <= h^2/4)", (float64)ecI,
						2.5e-4);
				for (uint32 i = 0; i < 40u; ++i)
					NkTracerGradingSet((i & 1u) ? w : neutre, nullptr);
				const bool lastOne = NkTracerGradingCopy(tt, nt) && nt == n; // la 40e pose (i = 39) : le preregle
				verdict(lastOne, "traceur : avalanche de 40 poses -> la derniere (le preregle) compte", lastOne ? 1 : 0,
						1);
				NkTracerGradingSet(neutre, nullptr);
				const bool removed = !NkTracerGradingCopy(tt, nt) && nt == 0u;
				verdict(removed, "traceur : avalanche de 40 poses puis neutre -> retiree", removed ? 1 : 0, 1);
			}
			// (6) robustesse : NaN, infini, negatifs, la meme entree deux fois (sans etat)
			{
				NkColorGrading e;
				NkColorGradingPreset("crepuscule", e);
				volatile float32 zero = 0.f; // volatile : le NaN se fait a l'execution (aucune division constante)
				const float32 nan0 = zero / zero;
				float32 c[3] = {nan0, 1e30f, -5.f};
				NkGradeColor(e, nullptr, c);
				bool finished = true;
				for (uint32 i = 0; i < 3u; ++i)
					finished = finished && c[i] >= 0.f && c[i] <= 1.f;
				verdict(finished, "NaN, 1e30, -5 : une couleur finie dans [0, 1]", finished ? 1 : 0, 1);
				float32 a[3] = {0.3f, 0.2f, 0.7f}, b[3] = {0.3f, 0.2f, 0.7f};
				NkGradeColor(e, nullptr, a);
				NkGradeColor(e, nullptr, b);
				const bool same = a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
				verdict(same, "sans etat : deux appels, le meme resultat au bit", same ? 1 : 0, 1);
			}
			// (8) (02/12/2026) LE GRAIN. Valeurs connues CALCULEES HORS DU C++ (Python, double precision, la loi
			// reecrite) : n(0, 0) = -0,66361 ; n(17, 5) = 0,60140 ; n(640, 360) = -0,11268 ; n(1279, 719) = -0,40969 ;
			// sur 256 x 256 pixels : moyenne -0,0054, ecart-type 0,4096 (deux uniformes : racine de 1/6 = 0,408).
			{
				const float32 px[4] = {0.f, 17.f, 640.f, 1279.f}, py[4] = {0.f, 5.f, 360.f, 719.f};
				// const float32 attendu[4] = {-0.66361f, 0.60140f, -0.11268f, -0.40969f};
				// (15/12/2026) CE BANC NE POUVAIT PAS ETRE VERT : la loi finit par fract((a + b) x c), un produit
				// de l'ordre de 10 000 ; en simple precision (le C++, le nuanceur) son quatrieme chiffre apres la
				// virgule n'existe pas, et l'arrondi de px x 0,1031 (x 1 279) en deplace le premier. Les attendus
				// ci-dessus sont ceux de la DOUBLE precision : jusqu'a 0,19 d'ecart, pour la meme loi. Recalcules hors
				// du C++ (Python) avec un arrondi en simple precision apres chaque operation ; la tolerance (1e-2)
				// couvre une multiplication-addition fusionnee du compilateur.
				const float32 expected[4] = {-0.66309f, 0.60986f, -0.01172f, -0.21680f};
				float32 worst = 0.f;
				for (uint32 i = 0; i < 4u; ++i) {
					const float32 ec = Abs(NkGrainBruit(px[i], py[i]) - expected[i]);
					worst = ec > worst ? ec : worst;
				}
				// verdict(pire <= 2e-3f, "grain : 4 valeurs connues (Python) a 2e-3 pres", (float64)pire, 0.0);
				verdict(worst <= 1e-2f, "grain : 4 valeurs connues (Python, simple precision) a 1e-2 pres",
						(float64)worst, 0.0);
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
				verdict(Abs((float32)moy) <= 0.01f, "grain : moyenne du bruit sur 256 x 256 (|m| <= 0,01)", moy,
						-0.0054);
				verdict(Abs((float32)et - 0.4096f) <= 0.01f, "grain : ecart-type du bruit (triangulaire, 0,41 +- 0,01)",
						et, 0.4096);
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
				NkTracerGradingGrain(0.4f);
				const float32 g1 = NkTracerGradingGrainStrength();
				NkTracerGradingGrain(7.f);
				const float32 g2 = NkTracerGradingGrainStrength();
				NkTracerGradingGrain(-1.f);
				const float32 g3 = NkTracerGradingGrainStrength();
				verdict(g1 == 0.4f && g2 == 1.f && g3 == 0.f, "grain du traceur : pose, borne a 1, negatif = 0", g2,
						1.0);
			}
			failures += NkColorGradingCinemaBench();
			NkPrintfOutput("[etalonnage-banc] FIN : %d echec(s)\n", (int)failures);
			return failures;
		}

		// ── (03/12/2026) LE BANC DU STYLE CINEMA : chaque element mesure sur un temoin connu (gris, peau,
		// champ uni, image L x H), avec le preregle entier (VERT attendu) puis avec CET element coupe (ROUGE attendu :
		// la contre-epreuve) ; puis le neutre et la lecture du texte au bit.
		// ─────────────────────────────────────────────────
		namespace {
			float32 DisplayLuminance(const float32 c[3]) { // la luminance des valeurs affichees
				return 0.2126f * Encoder(c[0]) + 0.7152f * Encoder(c[1]) + 0.0722f * Encoder(c[2]);
			}

			float32 Grey(const NkColorGrading &e, float32 lin, float32 output[3]) {
				output[0] = output[1] = output[2] = lin;
				NkGradeColor(e, nullptr, output);
				return 0.2126f * output[0] + 0.7152f * output[1] + 0.0722f * output[2];
			}
		} // namespace

		int32 NkColorGradingCinemaBench() {
			int32 failures = 0;
			auto verdict = [&](bool ok, const char *what, float64 mesure, const char *expected) {
				NkPrintfOutput("[etalonnage-banc] cinema : %-58s mesure %.5g (%s) : %s\n", what, mesure, expected,
							   ok ? "VERT" : "ROUGE");
				if (!ok)
					++failures;
			};
			NkColorGrading cin;
			const bool lu = NkColorGradingPreset("cinema", cin);
			verdict(lu && !cin.IsNeutral() && !cin.PixelNeutre(), "preregle cinema : connu, non neutre", lu ? 1 : 0,
					"1");
			// les mesures : m[k] avec le preregle entier, mc[k] avec l'element k coupe
			const char *names[7] = {"ombres", "epaule", "courbe_s", "chaud_froid", "grain", "vignette", "cadre"};
			for (uint32 cut = 0; cut < 8u; ++cut) { // 0 : rien de coupe ; k + 1 : l'element k coupe
				NkColorGrading e = cin;
				e.frame = 2.39f;
				float32 *fields[7] = {&e.shadows, &e.shoulder, &e.sCurve, &e.chaudFroid, &e.grain, &e.vignette, &e.frame};
				if (cut > 0u)
					*fields[cut - 1u] = 0.f;
				const bool expected = (cut == 0u); // les criteres de l'element coupe doivent rougir
				float32 t[3], u[3];
				// 1 ombres : le rapport ombre / soleil (0,042 / 0,4154 : la v3.1) releve d'au moins 1,4 fois
				const float32 r = Grey(e, 0.042f, t) / Grey(e, 0.4154f, u) / (0.042f / 0.4154f);
				// 2 epaule : le blanc affiche descend sous 0,97 (et reste au-dessus de 0,9)
				float32 w[3];
				(void)Grey(e, 1.f, w);
				const float32 white = DisplayLuminance(w);
				// 3 courbe en S : la pente affichee entre les gris affiches 0,60 et 0,70 (hors releve, hors epaule) >=
				// 1,06
				float32 a[3], b[3];
				(void)Grey(e, Decoder(0.60f), a);
				(void)Grey(e, Decoder(0.70f), b);
				const float32 pente = (DisplayLuminance(b) - DisplayLuminance(a)) / 0.1f;
				// 4 chaud-froid : un gris clair (affiche 0,85) vire a l'ambre, un gris d'ombre (0,35) au bleu-vert (>=
				// 0,02)
				float32 hc[3], oc[3];
				(void)Grey(e, Decoder(0.85f), hc);
				(void)Grey(e, Decoder(0.35f), oc);
				const float32 ambre = Encoder(hc[0]) - Encoder(hc[2]), blue = Encoder(oc[2]) - Encoder(oc[0]);
				// 5 6 7 au pixel, sur une image temoin 239 x 135 d'un gris uni 0,18 : le grain (ecart-type relatif, et
				// la meme image deux fois), la vignette (coin / centre), le cadre (lignes noires = 135 - 100)
				NkColorGradingPixel f;
				f.grain = e.grain;
				f.vignette = e.vignette;
				f.frame = e.frame;
				const uint32 L = 239u, H = 135u, hu = 100u;
				float64 s = 0.0, s2 = 0.0;
				uint32 nGrain = 0u, blackLines = 0u;
				bool stable = true;
				float32 center = 0.f, corner = 0.f;
				for (uint32 y = 0; y < H; ++y) {
					bool noire = true;
					for (uint32 x = 0; x < L; ++x) {
						float32 c[3] = {0.18f, 0.18f, 0.18f}, c2[3] = {0.18f, 0.18f, 0.18f};
						NkColorGradingApplyPixel(f, (float32)x, (float32)y, L, H, c);
						NkColorGradingApplyPixel(f, (float32)x, (float32)y, L, H, c2); // « l'image suivante »
						stable = stable && c[0] == c2[0] && c[1] == c2[1] && c[2] == c2[2];
						noire = noire && c[1] == 0.f;
						if (y >= 60u && y < 76u && x >= 100u && x < 140u) { // le centre : le grain seul y agit (d ~ 0)
							const float64 q = (float64)c[1] / 0.18;
							s += q;
							s2 += q * q;
							++nGrain;
						}
					}
					blackLines += noire ? 1u : 0u;
				}
				{ // la vignette mesuree sans le grain (son bruit de +-2 % au bord brouillerait le seuil)
					NkColorGradingPixel fv = f;
					fv.grain = 0.f;
					float32 cc[3] = {0.18f, 0.18f, 0.18f}, cb[3] = {0.18f, 0.18f, 0.18f};
					NkColorGradingApplyPixel(fv, (float32)(L / 2u), (float32)(H / 2u), L, H, cc);
					NkColorGradingApplyPixel(fv, 0.f, 20.f, L, H, cb); // le bord gauche, dans l'image utile
					center = cc[1];
					corner = cb[1];
				}
				const float64 moy = s / (float64)nGrain;
				const float32 et = math::NkSqrt((float32)(s2 / (float64)nGrain - moy * moy));
				const float32 vign = center > 0.f ? corner / center : 0.f;
				const bool ok[7] = {r >= 1.4f,
									white < 0.97f && white > 0.9f,
									pente >= 1.06f,
									ambre >= 0.02f && blue >= 0.02f,
									et >= 0.004f && et <= 0.03f && stable,
									vign <= 0.92f && vign >= 0.6f,
									blackLines == H - hu};
				const float64 measure[7] = {r, white, pente, ambre < blue ? ambre : blue, et, vign, (float64)blackLines};
				const char *bornes[7] = {
					">= 1,4",		"]0,9 ; 0,97[", ">= 1,06", "ambre et bleu >= 0,02", "[0,004 ; 0,03] et stable",
					"[0,6 ; 0,92]", "= 35"};
				char what[96];
				for (uint32 k = 0; k < 7u; ++k) {
					if (cut != 0u && cut - 1u != k)
						continue; // l'element coupe : seul son critere est rejoue
					usize i = 0;
					const char *pre = cut == 0u ? "" : "COUPE ";
					for (const char *q = pre; *q && i + 1 < sizeof(what); ++q)
						what[i++] = *q;
					for (const char *q = names[k]; *q && i + 1 < sizeof(what); ++q)
						what[i++] = *q;
					what[i] = 0;
					verdict(ok[k] == expected, what, measure[k], cut == 0u ? bornes[k] : "doit sortir des bornes");
				}
			}
			// AU BIT : le neutre, la lecture du texte, le grain seul au pixel
			NkColorGrading n0;
			verdict(n0.IsNeutral() && n0.PixelNeutre(), "neutre par defaut (couleur et pixel)", 1, "1");
			NkColorGrading p1, p2;
			bool sameOnes = NkColorGradingPreset("archviz_chaude", p1) && NkGradingReadText("archviz_chaude", p2);
			const float32 essais[4][3] = {
				{0.02f, 0.05f, 0.1f}, {0.18f, 0.18f, 0.18f}, {0.6f, 0.3f, 0.1f}, {0.9f, 0.95f, 1.f}};
			for (uint32 k = 0; k < 4u; ++k) {
				float32 c1[3] = {essais[k][0], essais[k][1], essais[k][2]},
						c2[3] = {essais[k][0], essais[k][1], essais[k][2]};
				NkGradeColor(p1, nullptr, c1);
				NkGradeColor(p2, nullptr, c2);
				sameOnes = sameOnes && c1[0] == c2[0] && c1[1] == c2[1] && c1[2] == c2[2];
			}
			verdict(sameOnes, "texte « archviz_chaude » = le preregle, au bit", sameOnes ? 1 : 0, "1");
			NkColorGrading t1;
			const bool tl = NkGradingReadText("cinema ombres=1.85 cadre=2.39 grain=0", t1);
			verdict(tl && t1.shadows == 1.85f && t1.frame == 2.39f && t1.grain == 0.f && t1.shoulder == cin.shoulder,
					"texte « cinema ombres=1.85 cadre=2.39 grain=0 » lu", t1.shadows, "1,85");
			NkColorGrading t2;
			const bool refusal = !NkGradingReadText("cinema inconnu=1", t2) && t2.IsNeutral() &&
								 !NkGradingReadText("cinema ombres=abc", t2) && !NkGradingReadText("hollywood", t2);
			verdict(refusal, "cle inconnue, valeur illisible, preregle inconnu : refuses", refusal ? 1 : 0, "1");
			bool grainBit = true;
			NkColorGradingPixel g;
			g.grain = 0.37f;
			for (uint32 k = 0; k < 64u; ++k) {
				float32 c1[3] = {0.3f, 0.2f, 0.1f}, c2[3] = {0.3f, 0.2f, 0.1f};
				NkColorGradingApplyPixel(g, (float32)(k * 7u), (float32)k, 640u, 480u, c1);
				NkGrainFilm((float32)(k * 7u), (float32)k, 0.37f, c2);
				grainBit = grainBit && c1[0] == c2[0] && c1[1] == c2[1] && c1[2] == c2[2];
			}
			verdict(grainBit, "grain seul au pixel = NkGrainFilm, au bit", grainBit ? 1 : 0, "1");
			// la table du traceur (index racine, 33^3) contre le calcul direct, sur le preregle cinema (le releve est
			// raide)
			NkVector<float32> tab;
			tab.Resize((usize)kNkGradingSize * kNkGradingSize * kNkGradingSize * 4u);
			float32 worst = 0.f;
			NkColorGrading cour = cin;
			cour.shadows = 1.85f;
			if (NkGradingBake(cour, nullptr, kNkGradingSize, tab.Data(), 1.f, true))
				for (uint32 i = 0; i < 40u; ++i) {
					const float32 v = 0.002f + 0.998f * (float32)i * (float32)i / 1521.f;
					float32 d[3] = {v, v * 0.8f, v * 0.6f}, tt[3] = {v, v * 0.8f, v * 0.6f};
					NkGradeColor(cour, nullptr, d);
					NkGradingReadTable(tab.Data(), kNkGradingSize, tt, true);
					for (uint32 k = 0; k < 3u; ++k) {
						const float32 ec = Abs(Encoder(d[k]) - Encoder(tt[k]));
						worst = ec > worst ? ec : worst;
					}
				}
			verdict(worst <= 0.01f, "table du traceur (ombres 1,85) = calcul direct (affiche, <= 0,01)", worst,
					"<= 0,01");
			NkPrintfOutput("[etalonnage-banc] cinema : %d echec(s)\n", (int)failures);
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
