// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoParametres.cpp
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// Description :
// Les parametres versionnes (voir NkGeoParametres.h).
// -----------------------------------------------------------------------------
#include "NKGeometry/NkGeoParametres.h"
#include "NKGeometry/NkGeoTexte.h"

namespace nkentseu {
	namespace geometry {

		namespace {

			/// `a,b,c` : 1 a 3 reels ; faux si mal forme.
			bool Liste(const char *s, float32 k[3], uint32 &n) {
				n = 0u;
				char m[48];
				uint32 j = 0u;
				for (const char *c = s;; ++c) {
					if (*c == ',' || *c == 0) {
						m[j] = 0;
						float64 v = 0.0;
						if (n >= 3u || !text::Real(m, v))
							return false;
						k[n++] = (float32)v;
						j = 0u;
						if (*c == 0)
							break;
					} else if (j + 1u < sizeof(m)) {
						m[j++] = *c;
					} else {
						return false;
					}
				}
				return n > 0u;
			}

		} // namespace

		bool NkGeoReadDefinitions(const char *text, usize n, NkGeoDefinitions &d, char *reason, uint32 cap) {
			d = NkGeoDefinitions();
			text::Lines L(text, n);
			char j[text::kTokens][text::kTokenSize];
			uint32 tokenCount = 0u;
			while (L.Next(j, tokenCount)) {
				if (tokenCount == 0u)
					continue;
				if (text::Equal(j[0], "nkparams") && tokenCount == 2u) {
					float64 v = 0.0;
					if (!text::Real(j[1], v) || v < 1.0) {
						NkSnprintf(reason, cap, "ligne %u : version illisible", L.number);
						return false;
					}
					d.version = (uint32)v;
					continue;
				}
				if (d.version == 0u) {
					NkSnprintf(reason, cap, "ligne %u : le fichier doit commencer par « nkparams <version> »",
							   L.number);
					return false;
				}
				if (text::Equal(j[0], "param") && (tokenCount == 6u || tokenCount == 7u)) {
					NkGeoParameter p;
					text::Copy(p.id, sizeof(p.id), j[1]);
					text::Copy(p.category, sizeof(p.category), j[2]);
					float64 a = 0.0, b = 0.0, c = 0.0;
					if (!text::Real(j[3], a) || !text::Real(j[4], b) || !text::Real(j[5], c) || a > c || c > b ||
						(tokenCount == 7u && !text::Equal(j[6], "symetrie")) || NkGeoParameterIndex(d, p.id) >= 0) {
						NkSnprintf(reason, cap, "ligne %u : parametre illisible ou en double (%s)", L.number, j[1]);
						return false;
					}
					p.minValue = (float32)a;
					p.maxValue = (float32)b;
					p.defaultValue = (float32)c;
					p.symmetric = tokenCount == 7u;
					d.params.PushBack(p);
					continue;
				}
				if (text::Equal(j[0], "pilote") && (tokenCount == 4u || tokenCount == 6u) && d.params.Size() > 0u &&
					(j[1][0] >= 'A' && j[1][0] <= 'Z') && j[1][1] == 0) {
					NkGeoDriver pi;
					pi.source = j[1][0];
					text::Copy(pi.target, sizeof(pi.target), j[2]);
					uint32 np = 0u, nn = 0u;
					bool ok = Liste(j[3], pi.kPos, np);
					if (ok && tokenCount == 6u)
						ok = text::Equal(j[4], "neg") && Liste(j[5], pi.kNeg, nn) && nn == np;
					else
						for (uint32 k = 0; k < 3u; ++k)
							pi.kNeg[k] = pi.kPos[k];
					if (!ok) {
						NkSnprintf(reason, cap, "ligne %u : pilote illisible", L.number);
						return false;
					}
					pi.outputCount = np;
					d.params[d.params.Size() - 1u].drivers.PushBack(pi);
					continue;
				}
				NkSnprintf(reason, cap, "ligne %u : ligne inconnue (%s)", L.number, j[0]);
				return false;
			}
			if (d.version == 0u) {
				NkSnprintf(reason, cap, "fichier vide (pas de « nkparams <version> »)");
				return false;
			}
			return true;
		}

		int32 NkGeoParameterIndex(const NkGeoDefinitions &d, const char *id) {
			for (usize i = 0; i < d.params.Size(); ++i)
				if (text::Equal(d.params[i].id, id))
					return (int32)i;
			return -1;
		}

		void NkGeoEvaluate(const NkGeoDefinitions &d, const float32 *values, char source, NkVector<NkGeoCommand> &out,
						   uint32 &clamped, const char *disable) {
			out.Clear();
			for (usize i = 0; i < d.params.Size(); ++i) {
				const NkGeoParameter &p = d.params[i];
				if (disable && text::Equal(disable, p.id))
					continue;
				float32 v = values[i];
				if (v < p.minValue || v > p.maxValue) {
					v = v < p.minValue ? p.minValue : p.maxValue;
					++clamped;
				}
				const float32 e = v - p.defaultValue;
				if (e == 0.f)
					continue;
				for (usize k = 0; k < p.drivers.Size(); ++k) {
					const NkGeoDriver &pi = p.drivers[k];
					if (pi.source != source)
						continue;
					const float32 *kk = e < 0.f ? pi.kNeg : pi.kPos;
					usize c = 0;
					while (c < out.Size() && !text::Equal(out[c].target, pi.target))
						++c;
					if (c == out.Size()) {
						NkGeoCommand nc;
						nc.source = source;
						text::Copy(nc.target, sizeof(nc.target), pi.target);
						nc.valueCount = pi.outputCount;
						out.PushBack(nc);
					}
					NkGeoCommand &cm = out[c];
					if (pi.outputCount > cm.valueCount)
						cm.valueCount = pi.outputCount;
					for (uint32 q = 0; q < pi.outputCount; ++q)
						cm.v[q] += e * kk[q];
				}
			}
		}

	} // namespace geometry
} // namespace nkentseu
