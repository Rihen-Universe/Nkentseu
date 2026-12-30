/**
 * @file NkClaySettings.cpp
 * @brief les reglages du mode argile (voir
 *        l'en-tete). (13/11/2026) DEPLACE depuis Applications/NKCraft/src/NKCraft/Render/ (espace nk3d -> renderer).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKRenderer/Tools/Realistic/NkClaySettings.h"
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKSerialization/NkArchive.h"
#include "NKSerialization/JSON/NkJSONWriter.h"
#include "NKSerialization/JSON/NkJSONReader.h"
#include "NKImage/Core/NkImage.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			bool Equal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			const char *Whites(const char *s) {
				while (s && (*s == ' ' || *s == '\t' || *s == ',' || *s == ';'))
					++s;
				return s;
			}

			const char *Word(const char *s, char *out, int32 cap) {
				s = Whites(s);
				int32 n = 0;
				while (s && *s && *s != ' ' && *s != '\t' && *s != ',' && *s != ';' && *s != '\r' && *s != '\n') {
					if (n + 1 < cap)
						out[n++] = *s;
					++s;
				}
				out[n] = 0;
				return s;
			}

			// un reel decimal (signe, partie entiere, virgule ou point) ; faux s'il n'y en a pas
			bool Real(const char *&s, float32 &v) {
				s = Whites(s);
				bool neg = false;
				if (*s == '-' || *s == '+') {
					neg = *s == '-';
					++s;
				}
				if (!((*s >= '0' && *s <= '9') || *s == '.'))
					return false;
				float64 x = 0.0;
				while (*s >= '0' && *s <= '9')
					x = x * 10.0 + (float64)(*s++ - '0');
				if (*s == '.') {
					++s;
					float64 p = 0.1;
					while (*s >= '0' && *s <= '9') {
						x += p * (float64)(*s++ - '0');
						p *= 0.1;
					}
				}
				v = (float32)(neg ? -x : x);
				return true;
			}

			float32 Lin(uint8 c) {
				const float32 x = (float32)c / 255.f;
				return x <= 0.04045f ? x / 12.92f : (float32)math::NkPow((float64)((x + 0.055f) / 1.055f), 2.4);
			}

			uint8 Srgb(float32 c) {
				c = c < 0.f ? 0.f : (c > 1.f ? 1.f : c);
				const float32 s =
					c <= 0.0031308f ? 12.92f * c : 1.055f * (float32)math::NkPow((float64)c, 1.0 / 2.4) - 0.055f;
				return (uint8)(int32)(s * 255.f + 0.5f);
			}

			float32 Luminance(float32 r, float32 g, float32 b) {
				return 0.2126f * r + 0.7152f * g + 0.0722f * b;
			}

			bool Mutation() {
				const char *m = env::GetEnvVar("NK_ARGILE_MUTATION");
				return m && m[0] == '1';
			}
		} // namespace

		NkClaySettings NkArgilePrereglage(int32 k) {
			NkClaySettings a;
			if (k == kNkArgileChaude) {
				a.lighting = 1;
				a.balance = 2;
				a.exposition = 0;
				a.key = 0.16f;
				a.grey = false;
			} else {
				a.lighting = 0;
				a.balance = 0;
				a.exposition = 0;
				a.key = kNkClayReferenceKey; // (13/11) 0,13 -> 0,24 : la mesure est dans NkClaySettings.h
				a.grey = true;
			}
			return a;
		}

		float32 NkClayRealtimeKey(const NkClaySettings &a) {
			const float32 k = (a.key > 0.f ? a.key : kNkClayReferenceKey) * kNkClayRealtimeKey;
			return k > 1.f ? 1.f : k;
		}

		const char *NkClayPresetName(int32 k) {
			return k == kNkArgileChaude ? "Argile chaude" : "Argile de reference";
		}

		bool NkArgileEgaux(const NkClaySettings &a, const NkClaySettings &b) {
			auto pres = [](float32 x, float32 y) {
				// Égalité à une tolérance près.
				return math::NkFabs(x - y) < 1e-4f;
			};
			return a.lighting == b.lighting && a.balance == b.balance && pres(a.pipette[0], b.pipette[0]) &&
				   pres(a.pipette[1], b.pipette[1]) && pres(a.temperatureK, b.temperatureK) &&
				   a.exposition == b.exposition && pres(a.key, b.key) && pres(a.ev, b.ev) && a.grey == b.grey;
		}

		int32 NkArgileQuelPrereglage(const NkClaySettings &a) {
			for (int32 k = 0; k < kNkArgilePrereglages; ++k)
				if (NkArgileEgaux(a, NkArgilePrereglage(k)))
					return k;
			return -1;
		}

		bool NkClayReadLine(NkClaySettings &a, const char *word, const char *remaining) {
			char m[48];
			const char *q = Word(remaining, m, 48);
			if (Equal(word, "argile_prereglage")) {
				a = NkArgilePrereglage(Equal(m, "chaude") ? kNkArgileChaude : kNkArgileReference);
				return true;
			}
			if (Equal(word, "argile_eclairage")) {
				a.lighting = Equal(m, "ambiance") ? 1 : 0;
				return true;
			}
			if (Equal(word, "argile_balance")) {
				if (Equal(m, "aucune")) {
					a.balance = 2;
				} else if (Equal(m, "auto") || Equal(m, "automatique")) {
					a.balance = 0;
					float32 x = -1.f, y = -1.f;
					if (Real(q, x) && Real(q, y)) {
						a.pipette[0] = x;
						a.pipette[1] = y;
					} else {
						a.pipette[0] = a.pipette[1] = -1.f;
					}
				} else {
					const char *r = m;
					float32 k = 0.f;
					if (Real(r, k) && k > 500.f) {
						a.balance = 1;
						a.temperatureK = k;
					}
				}
				return true;
			}
			if (Equal(word, "argile_exposition")) {
				float32 v = 0.f;
				if (Equal(m, "manuelle")) {
					a.exposition = 1;
					if (Real(q, v))
						a.ev = v;
				} else {
					a.exposition = 0;
					if (Real(q, v) && v > 0.f)
						a.key = v;
				}
				return true;
			}
			if (Equal(word, "argile_couleur")) {
				a.grey = Equal(m, "gris");
				return true;
			}
			return false;
		}

		void NkClayReadEnv(NkClaySettings &a) {
			static const char *const kVars[5][2] = {{"NK_REALISTE_ARGILE_PREREGLAGE", "argile_prereglage"},
													{"NK_REALISTE_ARGILE_ECLAIRAGE", "argile_eclairage"},
													{"NK_REALISTE_ARGILE_BALANCE", "argile_balance"},
													{"NK_REALISTE_ARGILE_EXPOSITION", "argile_exposition"},
													{"NK_REALISTE_ARGILE_COULEUR", "argile_couleur"}};
			for (int32 i = 0; i < 5; ++i)
				if (const char *v = env::GetEnvVar(kVars[i][0]))
					if (v[0])
						(void)NkClayReadLine(a, kVars[i][1], v);
		}

		void NkClayCapture(const NkClaySettings &a, bool active, NkArchive &out) {
			NkArchive o;
			o.SetInt32("version", 1);
			o.SetBool("actif", active);
			o.SetInt32("eclairage", a.lighting);
			o.SetInt32("balance", a.balance);
			o.SetFloat32("pipetteX", a.pipette[0]);
			o.SetFloat32("pipetteY", a.pipette[1]);
			o.SetFloat32("temperatureK", a.temperatureK);
			o.SetInt32("exposition", a.exposition);
			if (!Mutation()) // contre-epreuve du banc : la cle n'est plus ecrite
				o.SetFloat32("cle", a.key);
			o.SetFloat32("ev", a.ev);
			o.SetBool("gris", a.grey);
			out.SetObject("argile", o);
		}

		bool NkClayRestore(const NkArchive &in, NkClaySettings &a, bool &active) {
			NkArchive o;
			if (!in.GetObject("argile", o))
				return false;
			NkClaySettings d;
			nk_bool b = false;
			active = o.GetBool("actif", b) ? (bool)b : false;
			nk_int32 i = 0;
			a.lighting = o.GetInt32("eclairage", i) ? (int32)i : d.lighting;
			a.balance = o.GetInt32("balance", i) ? (int32)i : d.balance;
			a.exposition = o.GetInt32("exposition", i) ? (int32)i : d.exposition;
			nk_float32 f = 0.f;
			a.pipette[0] = o.GetFloat32("pipetteX", f) ? (float32)f : d.pipette[0];
			a.pipette[1] = o.GetFloat32("pipetteY", f) ? (float32)f : d.pipette[1];
			a.temperatureK = o.GetFloat32("temperatureK", f) ? (float32)f : d.temperatureK;
			a.key = o.GetFloat32("cle", f) ? (float32)f : d.key;
			a.ev = o.GetFloat32("ev", f) ? (float32)f : d.ev;
			a.grey = o.GetBool("gris", b) ? (bool)b : d.grey;
			return true;
		}

		void NkClayToTracer(const NkClaySettings &a, int32 L, int32 H, renderer::NkTcSettings &r) {
			r.balanceK = 0.f;
			r.balanceX = r.balanceY = -1;
			r.worldBalance = false;
			if (a.balance == 0) {
				if (a.pipette[0] >= 0.f && a.pipette[1] >= 0.f) {
					r.balanceX = (int32)(a.pipette[0] * (float32)L);
					r.balanceY = (int32)(a.pipette[1] * (float32)H);
					r.balanceR = L / 100 > 4 ? L / 100 : 4;
				} else
					r.worldBalance = true;
			} else if (a.balance == 1)
				r.balanceK = a.temperatureK;
			r.expoAuto = a.exposition == 0;
			r.expoKey = a.key > 0.f ? a.key : kNkClayReferenceKey;
			r.evManuel = a.exposition == 1 ? a.ev : -1000.f;
			r.grey = a.grey;
		}

		void NkArgileGainsTemperature(const NkClaySettings &a, float32 *g) {
			g[0] = g[1] = g[2] = 1.f;
			if (a.balance != 1)
				return;
			renderer::NkLightDesc ld;
			ld.color = {1.f, 1.f, 1.f};
			ld.temperatureK = a.temperatureK;
			const math::NkVec3f t = renderer::NkLightEffectiveColor(ld);
			ld.temperatureK = 6500.f;
			const math::NkVec3f b = renderer::NkLightEffectiveColor(ld);
			const float32 tr = t.x / (b.x > 1e-4f ? b.x : 1e-4f), tg = t.y / (b.y > 1e-4f ? b.y : 1e-4f),
						  tb = t.z / (b.z > 1e-4f ? b.z : 1e-4f);
			const float32 lt = Luminance(tr, tg, tb);
			g[0] = lt / (tr > 1e-6f ? tr : 1e-6f);
			g[1] = lt / (tg > 1e-6f ? tg : 1e-6f);
			g[2] = lt / (tb > 1e-6f ? tb : 1e-6f);
		}

		bool NkArgileCorrigerImage(const NkClaySettings &a, const char *png, float32 *seenGains) {
			NkImage im;
			if (!im.Load(png, 3) || !im.IsValid())
				return false;
			const int32 W = im.Width(), H = im.Height(), C = im.Channels();
			if (C < 3)
				return false;
			float32 g[3] = {1.f, 1.f, 1.f};
			if (a.balance == 1)
				NkArgileGainsTemperature(a, g);
			else if (a.balance == 0) {
				// la teinte moyenne des pixels ni brules ni noirs (en argile : la lumiere), ou d'une fenetre a la
				// pipette
				float64 s[3] = {0.0, 0.0, 0.0};
				int32 n = 0;
				int32 x0 = 0, x1 = W - 1, y0 = 0, y1 = H - 1;
				if (a.pipette[0] >= 0.f && a.pipette[1] >= 0.f) {
					const int32 cx = (int32)(a.pipette[0] * (float32)W), cy = (int32)(a.pipette[1] * (float32)H),
								rr = W / 100 > 4 ? W / 100 : 4;
					x0 = cx - rr;
					x1 = cx + rr;
					y0 = cy - rr;
					y1 = cy + rr;
				}
				for (int32 y = (y0 < 0 ? 0 : y0); y <= y1 && y < H; ++y) {
					const uint8 *p = im.RowPtr(y);
					for (int32 x = (x0 < 0 ? 0 : x0); x <= x1 && x < W; ++x) {
						const uint8 *q = p + (usize)x * (usize)C;
						const uint8 mx = q[0] > q[1] ? (q[0] > q[2] ? q[0] : q[2]) : (q[1] > q[2] ? q[1] : q[2]);
						const uint8 mn = q[0] < q[1] ? (q[0] < q[2] ? q[0] : q[2]) : (q[1] < q[2] ? q[1] : q[2]);
						if (mx > 250 || mn < 8)
							continue;
						for (int32 k = 0; k < 3; ++k)
							s[k] += (float64)Lin(q[k]);
						++n;
					}
				}
				if (n > 0) {
					const float32 tr = (float32)(s[0] / n), tg = (float32)(s[1] / n), tb = (float32)(s[2] / n);
					const float32 lt = Luminance(tr, tg, tb);
					g[0] = lt / (tr > 1e-6f ? tr : 1e-6f);
					g[1] = lt / (tg > 1e-6f ? tg : 1e-6f);
					g[2] = lt / (tb > 1e-6f ? tb : 1e-6f);
				}
			}
			if (seenGains)
				for (int32 k = 0; k < 3; ++k)
					seenGains[k] = g[k];
			const bool nothing = g[0] == 1.f && g[1] == 1.f && g[2] == 1.f && !a.grey;
			if (nothing)
				return false;
			for (int32 y = 0; y < H; ++y) {
				uint8 *p = im.RowPtr(y);
				for (int32 x = 0; x < W; ++x) {
					uint8 *q = p + (usize)x * (usize)C;
					float32 c[3] = {Lin(q[0]) * g[0], Lin(q[1]) * g[1], Lin(q[2]) * g[2]};
					if (a.grey)
						c[0] = c[1] = c[2] = Luminance(c[0], c[1], c[2]);
					for (int32 k = 0; k < 3; ++k)
						q[k] = Srgb(c[k]);
				}
			}
			return im.SavePNG(png);
		}

		int32 NkClayDocumentBench() {
			NkClaySettings testCase[4];
			testCase[0] = NkClaySettings{};
			testCase[1] = NkArgilePrereglage(kNkArgileReference);
			testCase[2] = NkArgilePrereglage(kNkArgileChaude);
			testCase[3].lighting = 1;
			testCase[3].balance = 0;
			testCase[3].pipette[0] = 0.62f;
			testCase[3].pipette[1] = 0.37f;
			testCase[3].temperatureK = 3200.f;
			testCase[3].exposition = 1;
			testCase[3].key = 0.21f;
			testCase[3].ev = 12.5f;
			testCase[3].grey = false;
			int32 failures = 0;
			for (int32 i = 0; i < 4; ++i) {
				NkArchive rendered;
				NkClayCapture(testCase[i], (i & 1) != 0, rendered);
				const NkString json = NkJSONWriter::WriteArchive(rendered, true, 2);
				NkArchive readBack;
				NkString err;
				const bool lu = NkJSONReader::ReadArchive(NkStringView(json.CStr()), readBack, &err);
				NkClaySettings r;
				bool active = false;
				const bool ok = lu && NkClayRestore(readBack, r, active) && NkArgileEgaux(r, testCase[i]) &&
								active == ((i & 1) != 0);
				if (!ok)
					++failures;
				NkPrintfOutput("[argile] BANC DOCUMENT cas %d (%s) : %s\n", (int)i,
							   NkArgileQuelPrereglage(testCase[i]) >= 0 ? NkClayPresetName(NkArgileQuelPrereglage(testCase[i]))
																   : "reglages libres",
							   ok ? "IDENTIQUE apres JSON" : "DIFFERENT apres JSON");
			}
			// les lignes de liste (et donc les variables, meme syntaxe)
			{
				NkClaySettings a;
				(void)NkClayReadLine(a, "argile_prereglage", "chaude");
				(void)NkClayReadLine(a, "argile_balance", "auto 0.25 0.5");
				(void)NkClayReadLine(a, "argile_exposition", "manuelle 13.5");
				(void)NkClayReadLine(a, "argile_couleur", "gris");
				const bool ok = a.lighting == 1 && a.balance == 0 && math::NkFabs(a.pipette[0] - 0.25f) < 1e-4f &&
								a.exposition == 1 && math::NkFabs(a.ev - 13.5f) < 1e-4f && a.grey;
				if (!ok)
					++failures;
				NkPrintfOutput("[argile] BANC LIGNES DE LISTE : %s\n", ok ? "VERT" : "ROUGE");
			}
			NkPrintfOutput("[argile] BANC DOCUMENT : %d echec(s)%s\n", (int)failures,
						   Mutation() ? " (NK_ARGILE_MUTATION=1 : la cle n'est pas ecrite -- doit etre ROUGE)" : "");
			NkFflush(NkStdStream::NK_StdStream_Output);
			return failures;
		}

	} // namespace renderer
} // namespace nkentseu
