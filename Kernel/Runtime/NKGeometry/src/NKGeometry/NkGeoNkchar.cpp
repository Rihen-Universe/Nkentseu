// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/Runtime/NKGeometry/src/NKGeometry/NkGeoNkchar.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Le format .nkchar (voir NkGeoNkchar.h).
// -----------------------------------------------------------------------------
#include "NKGeometry/NkGeoNkchar.h"
#include "NKGeometry/NkGeoTexte.h"

namespace nkentseu {
	namespace geometry {

		bool NkGeoLireNkchar(const char *t, usize n, NkGeoPersonnage &p, char *pq, uint32 cap) {
			p = NkGeoPersonnage();
			p.version = 0u;
			texte::Lignes L(t, n);
			char j[texte::kJetons][texte::kTailleJeton];
			uint32 nj = 0u;
			const char *debutLigne = t;
			while (true) {
				const char *avant = L.c;
				if (!L.Suivante(j, nj))
					break;
				debutLigne = avant;
				if (nj == 0u)
					continue;
				if (p.version == 0u) {
					float64 v = 0.0;
					if (!texte::Egal(j[0], "nkchar") || nj != 2u || !texte::Reel(j[1], v) || v < 1.0) {
						NkSnprintf(pq, cap, "ligne %u : le fichier doit commencer par « nkchar <version> »", L.numero);
						return false;
					}
					p.version = (uint32)v;
					continue;
				}
				if (texte::Egal(j[0], "source") && nj == 2u && j[1][1] == 0 && j[1][0] >= 'A' && j[1][0] <= 'Z') {
					p.source = j[1][0];
				} else if (texte::Egal(j[0], "definitions") && nj == 2u) {
					texte::Copier(p.definitions, sizeof(p.definitions), j[1]);
				} else if (texte::Egal(j[0], "base") && nj == 2u) {
					texte::Copier(p.base, sizeof(p.base), j[1]);
				} else if (texte::Egal(j[0], "zones") && nj == 2u) {
					texte::Copier(p.zones, sizeof(p.zones), j[1]);
				} else if (texte::Egal(j[0], "style") && nj == 2u) {
					texte::Copier(p.style, sizeof(p.style), j[1]);
				} else if (texte::Egal(j[0], "subdivision") && nj == 2u) {
					float64 n = 0.0;
					if (!texte::Reel(j[1], n) || n < 0.0 || n > 4.0 || n != (float64)(uint32)n) {
						NkSnprintf(pq, cap, "ligne %u : subdivision illisible (%s ; un entier de 0 a 4)", L.numero, j[1]);
						return false;
					}
					p.subdivision = (uint32)n;
				} else if (texte::Egal(j[0], "valeur") && nj == 3u) {
					float64 v = 0.0;
					if (!texte::Reel(j[2], v)) {
						NkSnprintf(pq, cap, "ligne %u : valeur illisible (%s)", L.numero, j[2]);
						return false;
					}
					for (usize k = 0; k < p.valeurs.Size(); ++k)
						if (texte::Egal(p.valeurs[k].id, j[1])) {
							NkSnprintf(pq, cap, "ligne %u : %s donne deux fois", L.numero, j[1]);
							return false;
						}
					NkGeoValeur gv;
					texte::Copier(gv.id, sizeof(gv.id), j[1]);
					gv.v = (float32)v;
					p.valeurs.PushBack(gv);
				} else {
					// une ligne d'une version plus recente : gardee telle quelle (sans sa fin de ligne)
					const char *e = debutLigne;
					while (e < L.fin && *e != '\n' && *e != '\r')
						++e;
					p.inconnues.PushBack(NkString(debutLigne, (usize)(e - debutLigne)));
				}
			}
			if (p.version == 0u) {
				NkSnprintf(pq, cap, "fichier vide (pas de « nkchar <version> »)");
				return false;
			}
			return true;
		}

		void NkGeoEcrireNkchar(const NkGeoPersonnage &p, NkString &out) {
			out = NkString();
			char l[400];
			NkSnprintf(l, sizeof(l), "nkchar %u\nsource %c\n", (unsigned)(p.version ? p.version : kNkGeoNkcharVersion),
					   p.source);
			out.Append(l);
			if (p.definitions[0]) {
				NkSnprintf(l, sizeof(l), "definitions %s\n", p.definitions);
				out.Append(l);
			}
			if (p.base[0]) {
				NkSnprintf(l, sizeof(l), "base %s\n", p.base);
				out.Append(l);
			}
			if (p.zones[0]) {
				NkSnprintf(l, sizeof(l), "zones %s\n", p.zones);
				out.Append(l);
			}
			if (p.style[0]) {
				NkSnprintf(l, sizeof(l), "style %s\n", p.style);
				out.Append(l);
			}
			if (p.subdivision) {
				NkSnprintf(l, sizeof(l), "subdivision %u\n", (unsigned)p.subdivision);
				out.Append(l);
			}
			for (usize i = 0; i < p.valeurs.Size(); ++i) {
				NkSnprintf(l, sizeof(l), "valeur %s %.9g\n", p.valeurs[i].id, (double)p.valeurs[i].v);
				out.Append(l);
			}
			for (usize i = 0; i < p.inconnues.Size(); ++i) {
				out.Append(p.inconnues[i].CStr());
				out.Append("\n");
			}
		}

		float32 NkGeoValeurDe(const NkGeoPersonnage &p, const char *id, float32 defaut) {
			for (usize i = 0; i < p.valeurs.Size(); ++i)
				if (texte::Egal(p.valeurs[i].id, id))
					return p.valeurs[i].v;
			return defaut;
		}

	} // namespace geometry
} // namespace nkentseu
