// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoParametres.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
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
						if (n >= 3u || !texte::Reel(m, v))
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

		bool NkGeoLireDefinitions(const char *t, usize n, NkGeoDefinitions &d, char *pq, uint32 cap) {
			d = NkGeoDefinitions();
			texte::Lignes L(t, n);
			char j[texte::kJetons][texte::kTailleJeton];
			uint32 nj = 0u;
			while (L.Suivante(j, nj)) {
				if (nj == 0u)
					continue;
				if (texte::Egal(j[0], "nkparams") && nj == 2u) {
					float64 v = 0.0;
					if (!texte::Reel(j[1], v) || v < 1.0) {
						NkSnprintf(pq, cap, "ligne %u : version illisible", L.numero);
						return false;
					}
					d.version = (uint32)v;
					continue;
				}
				if (d.version == 0u) {
					NkSnprintf(pq, cap, "ligne %u : le fichier doit commencer par « nkparams <version> »", L.numero);
					return false;
				}
				if (texte::Egal(j[0], "param") && (nj == 6u || nj == 7u)) {
					NkGeoParametre p;
					texte::Copier(p.id, sizeof(p.id), j[1]);
					texte::Copier(p.categorie, sizeof(p.categorie), j[2]);
					float64 a = 0.0, b = 0.0, c = 0.0;
					if (!texte::Reel(j[3], a) || !texte::Reel(j[4], b) || !texte::Reel(j[5], c) || a > c || c > b ||
						(nj == 7u && !texte::Egal(j[6], "symetrie")) || NkGeoIndiceParametre(d, p.id) >= 0) {
						NkSnprintf(pq, cap, "ligne %u : parametre illisible ou en double (%s)", L.numero, j[1]);
						return false;
					}
					p.mn = (float32)a;
					p.mx = (float32)b;
					p.defaut = (float32)c;
					p.symetrie = nj == 7u;
					d.params.PushBack(p);
					continue;
				}
				if (texte::Egal(j[0], "pilote") && (nj == 4u || nj == 6u) && d.params.Size() > 0u &&
					(j[1][0] >= 'A' && j[1][0] <= 'Z') && j[1][1] == 0) {
					NkGeoPilote pi;
					pi.source = j[1][0];
					texte::Copier(pi.cible, sizeof(pi.cible), j[2]);
					uint32 np = 0u, nn = 0u;
					bool ok = Liste(j[3], pi.kPos, np);
					if (ok && nj == 6u)
						ok = texte::Egal(j[4], "neg") && Liste(j[5], pi.kNeg, nn) && nn == np;
					else
						for (uint32 k = 0; k < 3u; ++k)
							pi.kNeg[k] = pi.kPos[k];
					if (!ok) {
						NkSnprintf(pq, cap, "ligne %u : pilote illisible", L.numero);
						return false;
					}
					pi.nk = np;
					d.params[d.params.Size() - 1u].pilotes.PushBack(pi);
					continue;
				}
				NkSnprintf(pq, cap, "ligne %u : ligne inconnue (%s)", L.numero, j[0]);
				return false;
			}
			if (d.version == 0u) {
				NkSnprintf(pq, cap, "fichier vide (pas de « nkparams <version> »)");
				return false;
			}
			return true;
		}

		int32 NkGeoIndiceParametre(const NkGeoDefinitions &d, const char *id) {
			for (usize i = 0; i < d.params.Size(); ++i)
				if (texte::Egal(d.params[i].id, id))
					return (int32)i;
			return -1;
		}

		void NkGeoEvaluer(const NkGeoDefinitions &d, const float32 *valeurs, char source, NkVector<NkGeoCommande> &out,
						  uint32 &ramenees, const char *couper) {
			out.Clear();
			for (usize i = 0; i < d.params.Size(); ++i) {
				const NkGeoParametre &p = d.params[i];
				if (couper && texte::Egal(couper, p.id))
					continue;
				float32 v = valeurs[i];
				if (v < p.mn || v > p.mx) {
					v = v < p.mn ? p.mn : p.mx;
					++ramenees;
				}
				const float32 e = v - p.defaut;
				if (e == 0.f)
					continue;
				for (usize k = 0; k < p.pilotes.Size(); ++k) {
					const NkGeoPilote &pi = p.pilotes[k];
					if (pi.source != source)
						continue;
					const float32 *kk = e < 0.f ? pi.kNeg : pi.kPos;
					usize c = 0;
					while (c < out.Size() && !texte::Egal(out[c].cible, pi.cible))
						++c;
					if (c == out.Size()) {
						NkGeoCommande nc;
						nc.source = source;
						texte::Copier(nc.cible, sizeof(nc.cible), pi.cible);
						nc.nv = pi.nk;
						out.PushBack(nc);
					}
					NkGeoCommande &cm = out[c];
					if (pi.nk > cm.nv)
						cm.nv = pi.nk;
					for (uint32 q = 0; q < pi.nk; ++q)
						cm.v[q] += e * kk[q];
				}
			}
		}

	} // namespace geometry
} // namespace nkentseu
