// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkSourceMakeHuman.cpp
 * @brief La source B, MakeHuman (voir NkSourceMakeHuman.h : donnees CC0, doses macro reecrites, zones, sortie). Aucune
 * ligne du code de MakeHuman : les formats sont lus par NkMakeHuman.h, les zones par NkAvatarZonesParam.h, appeles tels
 * quels.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCharacterStudio/Sources/NkSourceMakeHuman.h"
#include "NKAvatar/NkAvatarZonesParam.h"

#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKContainers/String/NkStringView.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace avatar {

		namespace {

			bool LireTexte(const char *chemin, NkString &out) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				if (!f.IsOpen())
					return false;
				out = f.ReadAll();
				f.Close();
				return true;
			}

			bool Existe(const char *chemin) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Read_Binary);
				const bool ok = f.IsOpen();
				if (ok)
					f.Close();
				return ok;
			}

			/// Copie bornee (toujours terminee par 0).
			void Copier(char *dst, uint32 cap, const char *src, uint32 n = 0xFFFFFFFFu) {
				uint32 i = 0u;
				while (src && src[i] && i < n && i + 1u < cap) {
					dst[i] = src[i];
					++i;
				}
				dst[i] = 0;
			}

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool Starts(const char *a, const char *prefixe) {
				while (*prefixe) {
					if (*a != *prefixe)
						return false;
					++a;
					++prefixe;
				}
				return true;
			}

			bool Blanc(char c) {
				return c == ' ' || c == '\t' || c == '\r';
			}

			/// Les jetons d'une ligne (kJetons au plus), copies dans `t` (160 octets chacun) ; `#` commence un
			/// commentaire. (25/11) 10 et non 8 : une ligne de sommet d'un .mhclo en a NEUF (le compilateur l'a vu :
			/// t[8] hors du tableau ; l'ajustement des yeux lisait donc une memoire voisine).
			static constexpr uint32 kJetons = 10u;

			uint32 Jetons(const char *d, const char *f, char t[kJetons][160]) {
				uint32 n = 0u;
				while (d < f && n < kJetons) {
					while (d < f && Blanc(*d))
						++d;
					if (d >= f || *d == '#')
						break;
					const char *e = d;
					while (e < f && !Blanc(*e))
						++e;
					Copier(t[n], 160u, d, (uint32)(e - d));
					++n;
					d = e;
				}
				return n;
			}

			bool Reel(const char *s, float64 &out) {
				uint32 n = 0u;
				while (s[n])
					++n;
				return n > 0u && string::NkParseDouble(NkStringView(s, (usize)n), out);
			}

			bool Entier(const char *s, uint32 &out) {
				uint64 v = 0u;
				if (!s[0])
					return false;
				for (const char *c = s; *c; ++c) {
					if (*c < '0' || *c > '9')
						return false;
					v = v * 10u + (uint64)(*c - '0');
					if (v > 0xFFFFFFFFull)
						return false;
				}
				out = (uint32)v;
				return true;
			}

			/// Pour chaque ligne de [c, fin) : rappel(debut, fin, numero) ; faux des qu'un rappel est faux.
			template <typename F> bool ParLigne(const NkString &texte, F rappel) {
				const char *c = texte.Data(), *fin = c + texte.Length();
				uint32 num = 0u;
				while (c < fin) {
					const char *d = c;
					while (c < fin && *c != '\n')
						++c;
					const char *e = c;
					if (e > d && e[-1] == '\r')
						--e;
					if (c < fin)
						++c;
					++num;
					if (!rappel(d, e, num))
						return false;
				}
				return true;
			}

			const char *const kNomsMacro[kNkAvMhMacros] = {"age",		"genre",	   "poids",		 "muscle",
														   "taille",	"proportions", "poitrine",	 "fermete",
														   "africaine", "asiatique",   "caucasienne"};
			const float32 kNeutre[kNkAvMhMacros] = {25.f, 0.5f, 0.5f,	   0.5f,	  0.5f,		0.5f,
													0.5f, 0.5f, 1.f / 3.f, 1.f / 3.f, 1.f / 3.f};

			int32 IndiceMacro(const char *nom) {
				for (uint32 i = 0; i < kNkAvMhMacros; ++i)
					if (Egal(nom, kNomsMacro[i]))
						return (int32)i;
				return -1;
			}

			/// Trois reperes 0, 0,5, 1 : les poids (min, moyen, max) de x.
			void Trois(float32 x, float64 c[3]) {
				const float64 v = (float64)x;
				c[0] = v < 0.5 ? 1.0 - 2.0 * v : 0.0;
				c[2] = v > 0.5 ? 2.0 * v - 1.0 : 0.0;
				c[1] = 1.0 - c[0] - c[2];
			}

			/// Les quatre reperes d'age (1, 10, 25, 90 ans) : bebe, enfant, jeune, vieux.
			void Ages(float32 annees, float64 c[4]) {
				const float64 r[4] = {1.0, 10.0, 25.0, 90.0};
				const float64 a = (float64)annees;
				c[0] = c[1] = c[2] = c[3] = 0.0;
				if (a <= r[0]) {
					c[0] = 1.0;
					return;
				}
				if (a >= r[3]) {
					c[3] = 1.0;
					return;
				}
				for (uint32 k = 0; k < 3u; ++k)
					if (a <= r[k + 1u]) {
						const float64 t = (a - r[k]) / (r[k + 1u] - r[k]);
						c[k] = 1.0 - t;
						c[k + 1u] = t;
						return;
					}
			}

			void Ajouter(NkVector<NkAvMhDose> &out, const char *rel, float64 w, bool optionnelle = false) {
				if (w <= 1e-9 && w >= -1e-9)
					return;
				NkAvMhDose d;
				Copier(d.rel, sizeof(d.rel), rel);
				d.w = (float32)w;
				d.optionnelle = optionnelle;
				out.PushBack(d);
			}

			/// Les definitions de modificateurs d'un .json (la racine est un tableau de groupes) : chaque objet qui a
			/// une cle "target" en est une ; "min" et "max" du meme objet ; le groupe est le dernier "group" lu.
			void LireDefinitions(const NkString &texte, NkVector<NkAvMhDefinition> &out) {
				const char *c = texte.Data(), *fin = c + texte.Length();
				char groupe[32] = {0};
				char cle[32] = {0};
				bool attendValeur = false;
				int32 profondeur = 0, profDef = -1;
				while (c < fin) {
					const char ch = *c;
					if (ch == '{') {
						++profondeur;
						++c;
					} else if (ch == '}') {
						if (profondeur == profDef)
							profDef = -1;
						--profondeur;
						++c;
					} else if (ch == ':') {
						attendValeur = true;
						++c;
					} else if (ch == ',' || ch == '[' || ch == ']') {
						attendValeur = false;
						++c;
					} else if (ch == '"') {
						const char *d = ++c;
						while (c < fin && *c != '"')
							++c;
						const uint32 n = (uint32)(c - d);
						if (c < fin)
							++c;
						if (!attendValeur) {
							Copier(cle, sizeof(cle), d, n);
						} else {
							attendValeur = false;
							if (Egal(cle, "group")) {
								Copier(groupe, sizeof(groupe), d, n);
							} else if (Egal(cle, "target")) {
								NkAvMhDefinition def;
								Copier(def.groupe, sizeof(def.groupe), groupe);
								Copier(def.nom, sizeof(def.nom), d, n);
								out.PushBack(def);
								profDef = profondeur;
							} else if (profDef == profondeur && out.Size() > 0u) {
								if (Egal(cle, "min"))
									Copier(out[out.Size() - 1u].mn, sizeof(out[0].mn), d, n);
								else if (Egal(cle, "max"))
									Copier(out[out.Size() - 1u].mx, sizeof(out[0].mx), d, n);
							}
						}
					} else {
						++c;
					}
				}
			}

			/// Lit le .mhclo des yeux et son .obj.
			bool LireProxy(const char *dossier, const char *nom, uint32 nbBase, NkAvMhProxy &p, char *pq, uint32 cap) {
				char ch[400];
				NkSnprintf(ch, sizeof(ch), "%s/%s.mhclo", dossier, nom);
				NkString texte;
				if (!LireTexte(ch, texte)) {
					NkSnprintf(pq, cap, "%s : illisible", ch);
					return false;
				}
				bool dansVerts = false;
				uint32 axe = 0u;
				const bool ok = ParLigne(texte, [&](const char *d, const char *f, uint32 num) -> bool {
					char t[kJetons][160];
					const uint32 n = Jetons(d, f, t);
					if (n == 0u)
						return true;
					if (!dansVerts) {
						if (Egal(t[0], "verts")) {
							dansVerts = true;
							return true;
						}
						const bool ex = Egal(t[0], "x_scale"), ey = Egal(t[0], "y_scale"), ez = Egal(t[0], "z_scale");
						if (ex || ey || ez) {
							axe = ex ? 0u : (ey ? 1u : 2u);
							float64 dist = 0.0;
							if (n < 4u || !Entier(t[1], p.echelleSommets[axe][0]) ||
								!Entier(t[2], p.echelleSommets[axe][1]) || !Reel(t[3], dist) || dist <= 0.0 ||
								p.echelleSommets[axe][0] >= nbBase || p.echelleSommets[axe][1] >= nbBase) {
								NkSnprintf(pq, cap, "%s ligne %u : echelle illisible", ch, num);
								return false;
							}
							p.echelleDist[axe] = (float32)dist;
						}
						return true;
					}
					if (n == 1u || n == 9u) {
						uint32 r[3] = {0u, 0u, 0u};
						float64 w[3] = {1.0, 0.0, 0.0}, o[3] = {0.0, 0.0, 0.0};
						bool lu = Entier(t[0], r[0]);
						if (n == 9u)
							lu = lu && Entier(t[1], r[1]) && Entier(t[2], r[2]) && Reel(t[3], w[0]) &&
								 Reel(t[4], w[1]) && Reel(t[5], w[2]) && Reel(t[6], o[0]) && Reel(t[7], o[1]) &&
								 Reel(t[8], o[2]);
						else
							r[1] = r[2] = r[0];
						if (!lu || r[0] >= nbBase || r[1] >= nbBase || r[2] >= nbBase) {
							NkSnprintf(pq, cap, "%s ligne %u : sommet illisible", ch, num);
							return false;
						}
						for (uint32 k = 0; k < 3u; ++k) {
							p.ref.PushBack(r[k]);
							p.poids.PushBack((float32)w[k]);
						}
						p.decalage.PushBack(math::NkVec3f((float32)o[0], (float32)o[1], (float32)o[2]));
						return true;
					}
					dansVerts = false; // une autre section (delete_verts...) : la liste des sommets est finie
					return true;
				});
				if (!ok)
					return false;
				NkSnprintf(ch, sizeof(ch), "%s/%s.obj", dossier, nom);
				if (!NkMhReadMesh(ch, p.maillage, pq, cap))
					return false;
				if (p.maillage.vertices.Size() != p.decalage.Size()) {
					NkSnprintf(pq, cap, "%s : %u sommets, l'ajustement en donne %u", ch,
							   (unsigned)p.maillage.vertices.Size(), (unsigned)p.decalage.Size());
					return false;
				}
				p.pret = true;
				return true;
			}

			/// (25/11) `nom` ou `nom:max` : plusieurs modificateurs portent le meme nom (head-trans : in/out, down/up,
			/// backward/forward) ; `head-trans:up` choisit celui dont l'extremite « max » est up. Sans `:`, le premier.
			const NkAvMhDefinition *Definition(const NkAvMhDonnees &d, const char *nom) {
				char base[64];
				const char *mx = nullptr;
				uint32 i = 0u;
				while (nom[i] && nom[i] != ':' && i + 1u < sizeof(base)) {
					base[i] = nom[i];
					++i;
				}
				base[i] = 0;
				if (nom[i] == ':')
					mx = nom + i + 1u;
				for (usize k = 0; k < d.definitions.Size(); ++k)
					if (Egal(d.definitions[k].nom, base) && (!mx || Egal(d.definitions[k].mx, mx)))
						return &d.definitions[k];
				return nullptr;
			}

			/// La cible `rel` (lue a la demande) ; nullptr si les donnees ne l'ont pas.
			const NkMhTarget *Cible(NkAvMhDonnees &d, const char *rel, char *pq, uint32 cap, bool &erreur) {
				for (usize i = 0; i < d.entrees.Size(); ++i)
					if (Egal(d.entrees[i].rel.CStr(), rel))
						return d.entrees[i].existe ? &d.entrees[i].cible : nullptr;
				NkAvMhEntree e;
				e.rel = NkString(rel);
				char ch[400];
				NkSnprintf(ch, sizeof(ch), "%s/targets/%s.target", d.racine.CStr(), rel);
				if (Existe(ch)) {
					if (!NkMhReadTarget(ch, (uint32)d.base.vertices.Size(), e.cible, pq, cap)) {
						erreur = true;
						return nullptr;
					}
					e.existe = true;
				}
				d.entrees.PushBack(e);
				const NkAvMhEntree &f = d.entrees[d.entrees.Size() - 1u];
				return f.existe ? &f.cible : nullptr;
			}

			void Hash(uint64 &h, float32 v) {
				union {
						float32 f;
						uint32 u;
				} x;

				x.f = v;
				for (uint32 k = 0; k < 4u; ++k) {
					h ^= (uint64)((x.u >> (8u * k)) & 0xFFu);
					h *= 1099511628211ull;
				}
			}

		} // namespace

		const char *NkAvMhNomMacro(uint32 i) {
			return i < kNkAvMhMacros ? kNomsMacro[i] : nullptr;
		}

		uint64 NkAvMhEmpreinte(const NkVector<math::NkVec3f> &pos) {
			uint64 h = 14695981039346656037ull;
			for (usize i = 0; i < pos.Size(); ++i) {
				Hash(h, pos[i].x);
				Hash(h, pos[i].y);
				Hash(h, pos[i].z);
			}
			return h;
		}

		// =====================================================================
		//  LES DONNEES
		// =====================================================================
		bool NkAvMhCharger(const char *racine, NkAvMhDonnees &d, char *pq, uint32 cap) {
			d = NkAvMhDonnees();
			d.racine = NkString(racine);
			char ch[400];
			NkSnprintf(ch, sizeof(ch), "%s/3dobjs/base.obj", racine);
			if (!NkMhReadMesh(ch, d.base, pq, cap))
				return false;
			const usize nb = d.base.vertices.Size();
			int32 gCorps = -1;
			for (usize g = 0; g < d.base.groups.Size(); ++g)
				if (d.base.groups[g] == NkString("body"))
					gCorps = (int32)g;
			if (gCorps < 0) {
				NkSnprintf(pq, cap, "%s : pas de groupe body", ch);
				return false;
			}
			NkVector<uint8> dans;
			dans.Resize(nb, (uint8)0u);
			for (uint32 f = 0; f < d.base.NbFaces(); ++f)
				if (d.base.faceGroup[f] == (uint32)gCorps)
					for (uint32 k = d.base.faceStart[f]; k < d.base.faceStart[f + 1u]; ++k)
						dans[d.base.faceVertices[k]] = 1u;
			d.versCorps.Resize(nb, -1);
			for (usize i = 0; i < nb; ++i)
				if (dans[i]) {
					d.versCorps[i] = (int32)d.corps.Size();
					d.corps.PushBack((uint32)i);
				}
			const char *const jsons[3] = {"modeling_modifiers.json", "measurement_modifiers.json",
										  "bodyshapes_modifiers.json"};
			for (uint32 j = 0; j < 3u; ++j) {
				NkSnprintf(ch, sizeof(ch), "%s/modifiers/%s", racine, jsons[j]);
				NkString texte;
				if (!LireTexte(ch, texte)) {
					NkSnprintf(pq, cap, "%s : illisible", ch);
					return false;
				}
				LireDefinitions(texte, d.definitions);
			}
			NkSnprintf(ch, sizeof(ch), "%s/eyes/high-poly", racine);
			return LireProxy(ch, "high-poly", (uint32)nb, d.yeux, pq, cap);
		}

		// =====================================================================
		//  LES REGLAGES
		// =====================================================================
		bool NkAvMhLireReglages(const char *chemin, NkAvMhPersonnage &p, char *pq, uint32 cap) {
			p = NkAvMhPersonnage();
			NkString texte;
			if (!LireTexte(chemin, texte)) {
				NkSnprintf(pq, cap, "%s : illisible", chemin);
				return false;
			}
			return ParLigne(texte, [&](const char *d, const char *f, uint32 num) -> bool {
				char t[kJetons][160];
				const uint32 n = Jetons(d, f, t);
				if (n == 0u)
					return true;
				float64 v = 0.0;
				const int32 im = IndiceMacro(t[0]);
				if (im >= 0 && n == 2u && Reel(t[1], v)) {
					p.global.macro[im] = (float32)v;
					return true;
				}
				if (Egal(t[0], "cible") && n == 3u && Reel(t[2], v)) {
					NkAvMhModif m;
					Copier(m.nom, sizeof(m.nom), t[1]);
					m.v = (float32)v;
					p.global.cibles.PushBack(m);
					return true;
				}
				if (Egal(t[0], "limite") && n == 2u && Reel(t[1], v) && v > 0.0) {
					p.global.limite = (float32)v;
					return true;
				}
				if (Egal(t[0], "zones") && n == 2u) {
					Copier(p.zones, sizeof(p.zones), t[1]);
					return true;
				}
				// (25/11, nkcharacter-visage-4) la borne du globe qui grandit avec la paupiere (NkAvMhPersonnage)
				if (Egal(t[0], "globe_borne") && n == 2u && Reel(t[1], v)) {
					if (v < 1.0 || v > 2.0) {
						NkSnprintf(pq, cap, "%s ligne %u : globe_borne %g hors de [1 ; 2]", chemin, num, v);
						return false;
					}
					p.globeBorne = (float32)v;
					return true;
				}
				if (Egal(t[0], "zone") && n >= 4u) {
					NkAvMhSurcharge s;
					Copier(s.zone, sizeof(s.zone), t[1]);
					if (Egal(t[2], "cible") && n == 5u && Reel(t[4], v)) {
						s.cible = true;
						Copier(s.reglage, sizeof(s.reglage), t[3]);
					} else if (n == 4u && IndiceMacro(t[2]) >= 0 && Reel(t[3], v)) {
						Copier(s.reglage, sizeof(s.reglage), t[2]);
					} else {
						NkSnprintf(pq, cap, "%s ligne %u : surcharge de zone illisible", chemin, num);
						return false;
					}
					s.v = (float32)v;
					p.surcharges.PushBack(s);
					return true;
				}
				NkSnprintf(pq, cap, "%s ligne %u : ligne inconnue (%s)", chemin, num, t[0]);
				return false;
			});
		}

		// =====================================================================
		//  LES DOSES
		// =====================================================================
		bool NkAvMhDoses(const NkAvMhDonnees &d, const NkAvMhReglages &r, NkVector<NkAvMhDose> &out, NkAvMhBilan &b,
						 char *pq, uint32 cap, const char *couper) {
			out.Clear();
			float32 m[kNkAvMhMacros];
			for (uint32 i = 0; i < kNkAvMhMacros; ++i) {
				m[i] = (couper && Egal(couper, kNomsMacro[i])) ? kNeutre[i] : r.macro[i];
				const float32 mn = (i == kNkAvMhAge) ? 1.f : 0.f, mx = (i == kNkAvMhAge) ? 90.f : 1.f;
				if (m[i] < mn || m[i] > mx) {
					m[i] = m[i] < mn ? mn : mx;
					++b.ramenees;
				}
			}
			float64 asc[3] = {(float64)m[kNkAvMhAfricaine], (float64)m[kNkAvMhAsiatique],
							  (float64)m[kNkAvMhCaucasienne]};
			const float64 sa = asc[0] + asc[1] + asc[2];
			for (uint32 k = 0; k < 3u; ++k)
				asc[k] = sa > 1e-9 ? asc[k] / sa : 1.0 / 3.0;
			float64 G[2] = {1.0 - (float64)m[kNkAvMhGenre], (float64)m[kNkAvMhGenre]};
			float64 A[4], M[3], W[3], H[3], P[3], C[3], F[3];
			Ages(m[kNkAvMhAge], A);
			Trois(m[kNkAvMhMuscle], M);
			Trois(m[kNkAvMhPoids], W);
			Trois(m[kNkAvMhTaille], H);
			Trois(m[kNkAvMhProportions], P);
			Trois(m[kNkAvMhPoitrine], C);
			Trois(m[kNkAvMhFermete], F);
			const char *const gn[2] = {"female", "male"};
			const char *const an[4] = {"baby", "child", "young", "old"};
			const char *const mn3[3] = {"minmuscle", "averagemuscle", "maxmuscle"};
			const char *const wn[3] = {"minweight", "averageweight", "maxweight"};
			const char *const hn[3] = {"minheight", "", "maxheight"};
			const char *const pn[3] = {"uncommonproportions", "", "idealproportions"};
			const char *const cn[3] = {"mincup", "averagecup", "maxcup"};
			const char *const fn[3] = {"minfirmness", "averagefirmness", "maxfirmness"};
			const char *const rn[3] = {"african", "asian", "caucasian"};
			char rel[160];
			for (uint32 g = 0; g < 2u; ++g)
				for (uint32 a = 0; a < 4u; ++a) {
					const float64 ga = G[g] * A[a];
					if (ga <= 0.0)
						continue;
					for (uint32 k = 0; k < 3u; ++k) {
						NkSnprintf(rel, sizeof(rel), "macrodetails/%s-%s-%s", rn[k], gn[g], an[a]);
						Ajouter(out, rel, asc[k] * ga);
					}
					for (uint32 i = 0; i < 3u; ++i)
						for (uint32 j = 0; j < 3u; ++j) {
							const float64 k = ga * M[i] * W[j];
							if (k <= 0.0)
								continue;
							NkSnprintf(rel, sizeof(rel), "macrodetails/universal-%s-%s-%s-%s", gn[g], an[a], mn3[i],
									   wn[j]);
							Ajouter(out, rel, k);
							for (uint32 h = 0; h < 3u; h += 2u) {
								NkSnprintf(rel, sizeof(rel), "macrodetails/height/%s-%s-%s-%s-%s", gn[g], an[a], mn3[i],
										   wn[j], hn[h]);
								Ajouter(out, rel, k * H[h], true);
								NkSnprintf(rel, sizeof(rel), "macrodetails/proportions/%s-%s-%s-%s-%s", gn[g], an[a],
										   mn3[i], wn[j], pn[h]);
								Ajouter(out, rel, k * P[h], true);
							}
							for (uint32 c = 0; c < 3u; ++c)
								for (uint32 f = 0; f < 3u; ++f) {
									if (c == 1u && f == 1u)
										continue;
									NkSnprintf(rel, sizeof(rel), "breast/%s-%s-%s-%s-%s-%s", gn[g], an[a], mn3[i],
											   wn[j], cn[c], fn[f]);
									Ajouter(out, rel, k * C[c] * F[f], true);
								}
						}
				}
			// les modificateurs (dans l'ordre du fichier ; `lr-` : les deux cotes)
			for (usize i = 0; i < r.cibles.Size(); ++i) {
				const NkAvMhModif &mo = r.cibles[i];
				if (couper && Egal(couper, mo.nom))
					continue;
				const bool deux = Starts(mo.nom, "lr-");
				for (uint32 cote = 0; cote < (deux ? 2u : 1u); ++cote) {
					char nom[64];
					if (deux)
						NkSnprintf(nom, sizeof(nom), "%s%s", cote == 0u ? "l-" : "r-", mo.nom + 3);
					else
						Copier(nom, sizeof(nom), mo.nom);
					const NkAvMhDefinition *def = Definition(d, nom);
					if (!def) {
						NkSnprintf(pq, cap, "modificateur inconnu : %s", nom);
						return false;
					}
					float32 v = mo.v;
					const bool simple = def->mn[0] == 0 || def->mx[0] == 0;
					const float32 bas = simple ? 0.f : -r.limite;
					if (v < bas || v > r.limite) {
						v = v < bas ? bas : r.limite;
						++b.ramenees;
					}
					if (simple)
						NkSnprintf(rel, sizeof(rel), "%s/%s", def->groupe, def->nom);
					else
						NkSnprintf(rel, sizeof(rel), "%s/%s-%s", def->groupe, def->nom, v < 0.f ? def->mn : def->mx);
					Ajouter(out, rel, (float64)(v < 0.f ? -v : v));
				}
			}
			return true;
		}

		bool NkAvMhConstruire(NkAvMhDonnees &d, const NkAvMhReglages &r, NkVector<math::NkVec3f> &out, NkAvMhBilan &b,
							  char *pq, uint32 cap, const char *couper, bool identiteSeule) {
			auto Prefixe = [](const char *s, const char *p) -> bool {
				while (*p && *s == *p) {
					++s;
					++p;
				}
				return *p == 0;
			};
			// (25/11, nkcharacter-visage-4) les cibles qui changent VOLONTAIREMENT l'ecart de la paupiere au globe (le
			// pli, la paupiere tombante, les poches : eyes/<cote>-eye-eyefold..., eyes/<cote>-eye-bag...) restent dans
			// la reference « identite seule » : PaupieresSuiventGlobe ne les defait pas. Mesure (planche d'etendue,
			// juger_v3) : paupiere tombante 1, la regle ramenait le capuchon sur le globe : s min 0,41 -> 0,19, bosses
			// 2,65 -> 3,81.
			auto Contient = [](const char *s, const char *m) -> bool {
				for (; *s; ++s) {
					usize k = 0;
					while (m[k] && s[k] == m[k])
						++k;
					if (!m[k])
						return true;
				}
				return false;
			};
			NkVector<NkAvMhDose> doses;
			if (!NkAvMhDoses(d, r, doses, b, pq, cap, couper))
				return false;
			// d'abord toutes les lectures (`entrees` grandit, ses adresses bougent), puis les pointeurs, puis
			// l'application
			NkVector<uint8> presente;
			presente.Resize(doses.Size(), (uint8)0u);
			for (usize i = 0; i < doses.Size(); ++i) {
				bool erreur = false;
				presente[i] = Cible(d, doses[i].rel, pq, cap, erreur) ? 1u : 0u;
				if (erreur)
					return false;
				if (presente[i])
					continue;
				if (doses[i].optionnelle) {
					++b.absentes;
					continue;
				}
				if (b.manquantes == 0u)
					Copier(b.premiereManquante, sizeof(b.premiereManquante), doses[i].rel);
				++b.manquantes;
			}
			NkVector<const NkMhTarget *> cibles;
			NkVector<float32> poids;
			for (usize i = 0; i < doses.Size(); ++i) {
				if (!presente[i])
					continue;
				const bool gardee = Prefixe(doses[i].rel, "macrodetails/") || Prefixe(doses[i].rel, "breast/") ||
									(Prefixe(doses[i].rel, "eyes/") &&
									 (Contient(doses[i].rel, "-eyefold") || Contient(doses[i].rel, "-eye-bag")));
				if (identiteSeule && !gardee)
					continue;
				bool erreur = false;
				cibles.PushBack(Cible(d, doses[i].rel, pq, cap, erreur));
				poids.PushBack(doses[i].w);
			}
			b.dosees = (uint32)cibles.Size();
			NkMhApply(d.base.vertices, cibles.Data(), poids.Data(), (uint32)cibles.Size(), out);
			return true;
		}

		void NkAvMhAjusterYeux(const NkAvMhProxy &p, const NkVector<math::NkVec3f> &B, NkVector<math::NkVec3f> &out) {
			out.Clear();
			if (!p.pret)
				return;
			float64 s[3];
			for (uint32 k = 0; k < 3u; ++k) {
				const math::NkVec3f &a = B[p.echelleSommets[k][0]], &c = B[p.echelleSommets[k][1]];
				const float64 da = k == 0u ? (float64)a.x - (float64)c.x
										   : (k == 1u ? (float64)a.y - (float64)c.y : (float64)a.z - (float64)c.z);
				s[k] = (da < 0.0 ? -da : da) / (float64)p.echelleDist[k];
			}
			for (usize i = 0; i < p.decalage.Size(); ++i) {
				float64 x = 0.0, y = 0.0, z = 0.0;
				for (uint32 k = 0; k < 3u; ++k) {
					const math::NkVec3f &v = B[p.ref[3u * i + k]];
					const float64 w = (float64)p.poids[3u * i + k];
					x += w * (float64)v.x;
					y += w * (float64)v.y;
					z += w * (float64)v.z;
				}
				x += (float64)p.decalage[i].x * s[0];
				y += (float64)p.decalage[i].y * s[1];
				z += (float64)p.decalage[i].z * s[2];
				out.PushBack(math::NkVec3f((float32)x, (float32)y, (float32)z));
			}
		}

		namespace {

#if 0 // (25/11, nkcharacter-visage-3) ESSAI ECARTE, garde pour la trace : une similitude du globe ne suit pas une
	  // paupiere que les cibles des yeux deforment autrement qu'en similitude (femme africaine v2 : Y1 0,76 -> 3,18 mm,
	  // le globe traverse la paupiere superieure). Remplace par PaupieresSuiventGlobe, plus bas.
	  /// (25/11, nkcharacter-visage-3) LE GLOBE SUIT LA PAUPIERE. Constat (criteres_v3.json, Y1) : la cible
	  /// MakeHuman lr-eye-scale deplace 125 sommets aides, mais AUCUN des 96 auxquels le proxy des yeux est accroche
	  /// (14598-14738) : les paupieres s'ouvrent, le globe ne grandit pas (homme carre v2 : 2,6 mm d'ecart au coin
	  /// externe). Regle : sur la REFERENCE `R` = le meme personnage SANS les cibles `eyes/...` (son identite,
	  /// paupieres posees sur le globe telles que MakeHuman les dessine), l'ANNEAU d'un oeil = les sommets du corps
	  /// a moins de 4 mm d'un sommet du globe, et leur distance rho0 au centre du globe. Sur le personnage, le globe
	  /// est REPOSE par une similitude (centre c, facteur s) choisie pour que l'anneau retrouve ces distances (a
	  /// l'echelle de l'oeil ajuste) : moindres carres de |P_k - c| - s * t_k, Gauss-Newton. (Un premier essai
	  /// prenait la base hm08 nue pour reference : il retouchait aussi les identites, facteur 0,92 sur l'homme carre
	  /// sans aucun reglage des yeux ; ecarte.) `rapport[cote]` : s, le deplacement du centre (unites de la base),
	  /// l'ecart quadratique moyen de l'anneau avant et apres (memes unites), la taille de l'anneau, 1 si fait.
			void GlobeSuitPaupiere(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &R, const NkVector<math::NkVec3f> &X,
								   NkVector<math::NkVec3f> &yeux, float64 rapport[2][6]) {
				for (uint32 c = 0; c < 2u; ++c)
					for (uint32 k = 0; k < 6u; ++k)
						rapport[c][k] = 0.0;
				NkVector<math::NkVec3f> y0;
				NkAvMhAjusterYeux(d.yeux, R, y0);
				if (y0.Size() != yeux.Size() || y0.Size() == 0u)
					return;
				const float32 kAnneau = 0.04f; // 4 mm (la base hm08 est en decimetres)
				for (uint32 cote = 0; cote < 2u; ++cote) {
					const float32 signe = cote == 0u ? 1.f : -1.f;
					float64 cb[3] = {0.0, 0.0, 0.0}, ce[3] = {0.0, 0.0, 0.0};
					uint32 n = 0u;
					math::NkVec3f bmin(1e9f, 1e9f, 1e9f), bmax(-1e9f, -1e9f, -1e9f);
					for (usize i = 0; i < y0.Size(); ++i) {
						if (signe * y0[i].x <= 0.f)
							continue;
						cb[0] += y0[i].x;
						cb[1] += y0[i].y;
						cb[2] += y0[i].z;
						ce[0] += yeux[i].x;
						ce[1] += yeux[i].y;
						ce[2] += yeux[i].z;
						bmin.x = y0[i].x < bmin.x ? y0[i].x : bmin.x;
						bmin.y = y0[i].y < bmin.y ? y0[i].y : bmin.y;
						bmin.z = y0[i].z < bmin.z ? y0[i].z : bmin.z;
						bmax.x = y0[i].x > bmax.x ? y0[i].x : bmax.x;
						bmax.y = y0[i].y > bmax.y ? y0[i].y : bmax.y;
						bmax.z = y0[i].z > bmax.z ? y0[i].z : bmax.z;
						++n;
					}
					if (n == 0u)
						continue;
					float64 sb = 0.0, se = 0.0;
					for (uint32 k = 0; k < 3u; ++k) {
						cb[k] /= n;
						ce[k] /= n;
					}
					for (usize i = 0; i < y0.Size(); ++i)
						if (signe * y0[i].x > 0.f) {
							const float64 a0 = y0[i].x - cb[0], a1 = y0[i].y - cb[1], a2 = y0[i].z - cb[2];
							const float64 e0 = yeux[i].x - ce[0], e1 = yeux[i].y - ce[1], e2 = yeux[i].z - ce[2];
							sb += a0 * a0 + a1 * a1 + a2 * a2;
							se += e0 * e0 + e1 * e1 + e2 * e2;
						}
					if (sb <= 0.0)
						continue;
					const float64 echelle = math::NkSqrt(se / sb);
					// l'anneau, sur la base
					NkVector<uint32> anneau;
					NkVector<float64> t;
					for (usize q = 0; q < d.corps.Size(); ++q) {
						const uint32 k = d.corps[q];
						const math::NkVec3f &p = R[k];
						if (p.x < bmin.x - kAnneau || p.x > bmax.x + kAnneau || p.y < bmin.y - kAnneau ||
							p.y > bmax.y + kAnneau || p.z < bmin.z - kAnneau || p.z > bmax.z + kAnneau)
							continue;
						bool proche = false;
						for (usize i = 0; i < y0.Size() && !proche; ++i)
							if (signe * y0[i].x > 0.f) {
								const float32 a0 = p.x - y0[i].x, a1 = p.y - y0[i].y, a2 = p.z - y0[i].z;
								proche = a0 * a0 + a1 * a1 + a2 * a2 <= kAnneau * kAnneau;
							}
						if (!proche)
							continue;
						const float64 a0 = p.x - cb[0], a1 = p.y - cb[1], a2 = p.z - cb[2];
						anneau.PushBack(k);
						t.PushBack(math::NkSqrt(a0 * a0 + a1 * a1 + a2 * a2) * echelle);
					}
					if (anneau.Size() < 8u)
						continue;
					// Gauss-Newton sur (c, s), depart : le globe ajuste (c = ce, s = 1)
					float64 cc[3] = {ce[0], ce[1], ce[2]}, s = 1.0, e2avant = 0.0, e2 = 0.0;
					for (uint32 it = 0; it < 12u; ++it) {
						float64 A[4][5];
						for (uint32 r = 0; r < 4u; ++r)
							for (uint32 k = 0; k < 5u; ++k)
								A[r][k] = 0.0;
						e2 = 0.0;
						for (usize q = 0; q < anneau.Size(); ++q) {
							const math::NkVec3f &p = X[anneau[q]];
							const float64 v0 = p.x - cc[0], v1 = p.y - cc[1], v2 = p.z - cc[2];
							const float64 l = math::NkSqrt(v0 * v0 + v1 * v1 + v2 * v2);
							if (l <= 0.0)
								continue;
							const float64 f = l - s * t[q];
							const float64 J[4] = {-v0 / l, -v1 / l, -v2 / l, -t[q]};
							for (uint32 r = 0; r < 4u; ++r) {
								for (uint32 k = 0; k < 4u; ++k)
									A[r][k] += J[r] * J[k];
								A[r][4] -= J[r] * f;
							}
							e2 += f * f;
						}
						if (it == 0u)
							e2avant = e2;
						// resolution 4 x 4 (pivot partiel)
						bool ok = true;
						for (uint32 col = 0; col < 4u && ok; ++col) {
							uint32 piv = col;
							for (uint32 r = col + 1u; r < 4u; ++r)
								if ((A[r][col] < 0.0 ? -A[r][col] : A[r][col]) > (A[piv][col] < 0.0 ? -A[piv][col] : A[piv][col]))
									piv = r;
							if ((A[piv][col] < 0.0 ? -A[piv][col] : A[piv][col]) < 1e-18) {
								ok = false;
								break;
							}
							for (uint32 k = 0; k < 5u; ++k) {
								const float64 tmp = A[col][k];
								A[col][k] = A[piv][k];
								A[piv][k] = tmp;
							}
							for (uint32 r = 0; r < 4u; ++r)
								if (r != col) {
									const float64 fct = A[r][col] / A[col][col];
									for (uint32 k = col; k < 5u; ++k)
										A[r][k] -= fct * A[col][k];
								}
						}
						if (!ok)
							break;
						cc[0] += A[0][4] / A[0][0];
						cc[1] += A[1][4] / A[1][1];
						cc[2] += A[2][4] / A[2][2];
						s += A[3][4] / A[3][3];
					}
					if (!(s > 0.5 && s < 2.0))
						continue; // un ajustement qui diverge ne touche pas au globe
					for (usize i = 0; i < yeux.Size(); ++i)
						if (signe * y0[i].x > 0.f)
							yeux[i] = math::NkVec3f((float32)(cc[0] + s * (yeux[i].x - ce[0])),
													(float32)(cc[1] + s * (yeux[i].y - ce[1])),
													(float32)(cc[2] + s * (yeux[i].z - ce[2])));
					const float64 dc0 = cc[0] - ce[0], dc1 = cc[1] - ce[1], dc2 = cc[2] - ce[2];
					rapport[cote][0] = s;
					rapport[cote][1] = math::NkSqrt(dc0 * dc0 + dc1 * dc1 + dc2 * dc2);
					rapport[cote][2] = math::NkSqrt(e2avant / (float64)anneau.Size());
					rapport[cote][3] = math::NkSqrt(e2 / (float64)anneau.Size());
					rapport[cote][4] = (float64)anneau.Size();
					rapport[cote][5] = 1.0;
				}
			}
#endif

			/// Resout A x = b (4 x 4, Gauss-Jordan, pivot partiel ; A[r][4] = b). Faux si singuliere.
			bool Resoudre4(float64 A[4][5], float64 x[4]) {
				for (uint32 col = 0; col < 4u; ++col) {
					uint32 piv = col;
					for (uint32 r = col + 1u; r < 4u; ++r)
						if (math::NkFabs(A[r][col]) > math::NkFabs(A[piv][col]))
							piv = r;
					if (math::NkFabs(A[piv][col]) < 1e-30)
						return false;
					for (uint32 k = 0; k < 5u; ++k) {
						const float64 t = A[col][k];
						A[col][k] = A[piv][k];
						A[piv][k] = t;
					}
					for (uint32 r = 0; r < 4u; ++r)
						if (r != col) {
							const float64 f = A[r][col] / A[col][col];
							for (uint32 k = col; k < 5u; ++k)
								A[r][k] -= f * A[col][k];
						}
				}
				for (uint32 r = 0; r < 4u; ++r)
					x[r] = A[r][4] / A[r][r];
				return true;
			}

			/// La sphere (moindres carres algebriques) des sommets d'un cote (signe de x) d'un proxy d'yeux.
			bool SphereOeil(const NkVector<math::NkVec3f> &Y, float32 signe, float64 c[3], float64 &r) {
				float64 A[4][5];
				for (uint32 i = 0; i < 4u; ++i)
					for (uint32 k = 0; k < 5u; ++k)
						A[i][k] = 0.0;
				uint32 n = 0u;
				for (usize i = 0; i < Y.Size(); ++i) {
					if (signe * Y[i].x <= 0.f)
						continue;
					const float64 l[4] = {2.0 * Y[i].x, 2.0 * Y[i].y, 2.0 * Y[i].z, 1.0};
					const float64 q = (float64)Y[i].x * Y[i].x + (float64)Y[i].y * Y[i].y + (float64)Y[i].z * Y[i].z;
					for (uint32 a = 0; a < 4u; ++a) {
						for (uint32 b = 0; b < 4u; ++b)
							A[a][b] += l[a] * l[b];
						A[a][4] += l[a] * q;
					}
					++n;
				}
				float64 s[4];
				if (n < 4u || !Resoudre4(A, s))
					return false;
				c[0] = s[0];
				c[1] = s[1];
				c[2] = s[2];
				const float64 r2 = s[3] + s[0] * s[0] + s[1] * s[1] + s[2] * s[2];
				if (r2 <= 0.0)
					return false;
				r = math::NkSqrt(r2);
				return true;
			}

			/// (25/11, nkcharacter-visage-3) LES PAUPIERES SUIVENT LE GLOBE. Constat (criteres_v3.json, Y1) : la cible
			/// MakeHuman lr-eye-scale deplace 125 sommets aides, mais AUCUN des 96 auxquels le proxy des yeux est
			/// accroche (14598-14738) : les paupieres s'ouvrent, le globe reste (homme carre v2 : 2,6 mm d'ecart au
			/// coin externe). Regle : la REFERENCE `R` = le meme personnage, ses MACROS seules (son identite :
			/// paupieres posees sur le globe telles que MakeHuman les dessine ; une premiere version n'otait que les
			/// cibles `eyes/...` : la cible head-round de crane_rond eloignait aussi la paupiere du globe, rond gras v2
			/// 2,6 mm). Pour chaque oeil, la sphere du globe (c, r) ; le TISSU des paupieres = les sommets du corps a
			/// moins de 85 degres de l'axe avant et a un ecart g0 = |R - c| - r entre -10 et +12 mm. Sur le personnage
			/// `X`, chaque sommet de ce tissu est ramene LE LONG DU RAYON du globe a son ecart de reference (le
			/// glissement le long du globe, qui ouvre ou ferme l'oeil, reste) ; poids 1 de -6 a +3 mm et jusqu'a 55
			/// degres, rampes douces jusqu'a -10 mm, +12 mm et 85 degres. `rapport[cote]` : sommets touches,
			/// deplacement moyen et maximal (unites de la base), 1 si fait, puis (visage-4) le facteur brut du globe et
			/// le facteur applique. (25/11, nkcharacter-visage-4) LE GLOBE GRANDIT AVEC LA PAUPIERE (decision du
			/// coordinateur, apres le v3 : les paupieres ramenees sur un globe fixe rendaient la fente de MakeHuman,
			/// ex-en 26,9 mm pour 27,2 au moins) : le facteur brut f = (rayon quadratique moyen du tissu autour de
			/// l'axe avant, sur X, contre R) / (r1 / r0), poids du tissu ; le facteur applique = f borne a [1/borne ;
			/// borne] ; chaque sommet du tissu va a l'ecart g0 + f r1 du centre (le globe de rayon f r1, meme centre).
			/// L'appelant agrandit le globe du meme facteur.
			void PaupieresSuiventGlobe(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &R,
									   NkVector<math::NkVec3f> &X, float64 borne, float64 rapport[2][6]) {
				for (uint32 c = 0; c < 2u; ++c)
					for (uint32 k = 0; k < 6u; ++k)
						rapport[c][k] = k >= 4u ? 1.0 : 0.0;
				NkVector<math::NkVec3f> y0, y1;
				NkAvMhAjusterYeux(d.yeux, R, y0);
				NkAvMhAjusterYeux(d.yeux, X, y1);
				if (y0.Size() == 0u || y1.Size() != y0.Size())
					return;
				// decimetres : poids 1 de -6 a +3 mm, rampes jusqu'a -10 et +8 mm (un premier reglage, poids 1 de -3 a
				// +3 mm et rampe jusqu'a -6 : le tissu replie DANS le globe, a moitie ramene, s'y enfoncait de 2 mm de
				// plus que sur l'identite, homme carre et homme age, Y1 2,0 et 1,9 mm) (puis, mesure E : la coupure
				// nette a 75 degres et la rampe de 5 mm tiraient la peau, rond gras s 1,31 -> 2,32 : rampe d'angle de
				// 55 a 85 degres, rampe exterieure jusqu'a 12 mm)
				const float64 kPlein = 0.03, kPleinBas = -0.06, kHaut = 0.12, kBas = -0.10;
				const float64 cosPlein = 0.5735764364, cosMax = 0.0871557427; // cos 55 et cos 85 degres
				for (uint32 cote = 0; cote < 2u; ++cote) {
					const float32 signe = cote == 0u ? 1.f : -1.f;
					float64 c0[3], c1[3], r0 = 0.0, r1 = 0.0;
					if (!SphereOeil(y0, signe, c0, r0) || !SphereOeil(y1, signe, c1, r1))
						continue;
					// le tissu des paupieres et son poids, lus sur la reference R (le meme pour le facteur et la
					// projection)
					auto tissu = [&](uint32 k, float64 &w, float64 &g0) -> bool {
						const float64 a0 = R[k].x - c0[0], a1 = R[k].y - c0[1], a2 = R[k].z - c0[2];
						const float64 la = math::NkSqrt(a0 * a0 + a1 * a1 + a2 * a2);
						if (la <= 0.0 || signe * R[k].x <= 0.f || a2 < cosMax * la)
							return false;
						g0 = la - r0;
						if (g0 <= kBas || g0 >= kHaut)
							return false;
						w = 1.0;
						if (g0 > kPlein) {
							const float64 s = (kHaut - g0) / (kHaut - kPlein);
							w = s * s * (3.0 - 2.0 * s);
						} else if (g0 < kPleinBas) {
							const float64 s = (g0 - kBas) / (kPleinBas - kBas);
							w = s * s * (3.0 - 2.0 * s);
						}
						const float64 ca = a2 / la; // cosinus de l'angle a l'axe avant
						if (ca < cosPlein) {
							const float64 s = (ca - cosMax) / (cosPlein - cosMax);
							w *= s * s * (3.0 - 2.0 * s);
						}
						return true;
					};
					// (visage-4) le facteur du globe : de combien la paupiere s'est ouverte autour de l'axe avant,
					// au-dela de ce que le globe a deja grandi (r1 / r0 : la tete entiere a l'echelle laisse f a 1)
					float64 sR = 0.0, sX = 0.0;
					for (usize q = 0; q < d.corps.Size(); ++q) {
						const uint32 k = d.corps[q];
						float64 w = 0.0, g0 = 0.0;
						if (!tissu(k, w, g0))
							continue;
						const float64 a0 = R[k].x - c0[0], a1 = R[k].y - c0[1];
						const float64 b0 = X[k].x - c1[0], b1 = X[k].y - c1[1];
						sR += w * (a0 * a0 + a1 * a1);
						sX += w * (b0 * b0 + b1 * b1);
					}
					float64 fBrut = 1.0;
					if (sR > 0.0 && r1 > 0.0)
						fBrut = math::NkSqrt(sX / sR) * r0 / r1;
					float64 f = fBrut;
					if (borne <= 1.0)
						f = 1.0; // la contre-epreuve (NK_CS_GLOBE_FIXE) : le globe de v3
					else if (f > borne)
						f = borne;
					else if (f < 1.0 / borne)
						f = 1.0 / borne;
					rapport[cote][4] = fBrut;
					rapport[cote][5] = f;
					const float64 rf = f * r1;
					uint32 n = 0u;
					float64 somme = 0.0, pire = 0.0;
					for (usize q = 0; q < d.corps.Size(); ++q) {
						const uint32 k = d.corps[q];
						float64 w = 0.0, g0 = 0.0;
						if (!tissu(k, w, g0))
							continue;
						const float64 b0 = X[k].x - c1[0], b1 = X[k].y - c1[1], b2 = X[k].z - c1[2];
						const float64 lb = math::NkSqrt(b0 * b0 + b1 * b1 + b2 * b2);
						if (lb <= 0.0)
							continue;
						const float64 dl = w * ((g0 + rf) - lb); // vers l'ecart de reference, le long du rayon
						X[k] = math::NkVec3f((float32)(X[k].x + dl * b0 / lb), (float32)(X[k].y + dl * b1 / lb),
											 (float32)(X[k].z + dl * b2 / lb));
						const float64 ad = math::NkFabs(dl);
						somme += ad;
						pire = ad > pire ? ad : pire;
						++n;
					}
					rapport[cote][0] = (float64)n;
					rapport[cote][1] = n ? somme / (float64)n : 0.0;
					rapport[cote][2] = pire;
					rapport[cote][3] = 1.0;
				}
			}

			/// Les normales (non normees) des sommets hm08 : somme des normales des triangles du groupe body (eventail
			/// depuis le premier sommet de chaque face). (06/12) Sortie de LevresEntrouvertes, inchangee.
			void NormalesCorps(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &X, NkVector<float64> &nrm) {
				nrm.Resize(3u * X.Size(), 0.0);
				const NkString corpsNom("body");
				for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa) {
					if (!(d.base.groups[d.base.faceGroup[fa]] == corpsNom))
						continue;
					const uint32 a = d.base.faceStart[fa], z = d.base.faceStart[fa + 1u];
					const math::NkVec3f &p0 = X[d.base.faceVertices[a]];
					for (uint32 c = a + 1u; c + 1u < z; ++c) {
						const math::NkVec3f &p1 = X[d.base.faceVertices[c]], &p2 = X[d.base.faceVertices[c + 1u]];
						const float64 u0 = p1.x - p0.x, u1 = p1.y - p0.y, u2 = p1.z - p0.z;
						const float64 v0 = p2.x - p0.x, v1 = p2.y - p0.y, v2 = p2.z - p0.z;
						const float64 n0 = u1 * v2 - u2 * v1, n1 = u2 * v0 - u0 * v2, n2 = u0 * v1 - u1 * v0;
						const uint32 s3[3] = {d.base.faceVertices[a], d.base.faceVertices[c],
											  d.base.faceVertices[c + 1u]};
						for (uint32 t = 0; t < 3u; ++t) {
							nrm[3u * s3[t]] += n0;
							nrm[3u * s3[t] + 1u] += n1;
							nrm[3u * s3[t] + 2u] += n2;
						}
					}
				}
			}

			/// 0 sous a, 1 au-dessus de b, une marche douce entre les deux.
			float64 Lisse(float64 x, float64 a, float64 b) {
				if (x <= a)
					return 0.0;
				if (x >= b)
					return 1.0;
				const float64 s = (x - a) / (b - a);
				return s * s * (3.0 - 2.0 * s);
			}

			/// (25/11, nkcharacter-visage-4) LA FENTE DES LEVRES ENTROUVERTE de `h` (decision du coordinateur, 25/11
			/// vers 19 h 15 : 0,3 mm, dans NOTRE correction, sans toucher aux donnees de MakeHuman). Constat (sonde,
			/// v3) : l'identite « homme » de MakeHuman croise les levres (8 paires de triangles, de 10 a 17 mm du
			/// stomion, sur la ligne de la bouche ; la femme asiatique aussi, a 19 mm). Regle, prototypee avant ce code
			/// (proto_levres.py) : dans la bande de la bouche (|y - y stomion| <= 5 mm, de 20 mm derriere a 5 mm devant
			/// le stomion, |x| <= la demi-largeur W de la bouche), chaque sommet monte ou descend de -h/2 * clamp(ny /
			/// 0,9) : la face du dessous de la levre superieure (ny < 0) monte, celle du dessus de la levre inferieure
			/// (ny > 0) descend ; poids 1 jusqu'a 2,5 mm du stomion en y, rampe douce jusqu'a 5 mm ; le COIN reste
			/// ferme (rampe en x de 0,75 W a W : le pli du coin relie directement les deux levres, l'ouvrir l'etirait
			/// de x1,81, essai 1). `rapport` : sommets bouges, deplacement maximal (unites de la base).
			void LevresEntrouvertes(const NkAvMhDonnees &d, NkVector<math::NkVec3f> &X, float64 h, float64 rapport[2]) {
				rapport[0] = 0.0;
				rapport[1] = 0.0;
				// les reperes de hm08 dans l'ordre du corps (reperes_hm08_v2.json) : stomion, cheilions gauche et droit
				const uint32 kSto = 520u, kChG = 7128u, kChD = 368u;
				if (d.corps.Size() <= kChG || d.corps.Size() <= kSto || d.corps.Size() <= kChD)
					return;
				const math::NkVec3f st = X[d.corps[kSto]], cg = X[d.corps[kChG]], cd = X[d.corps[kChD]];
				const float64 wg = math::NkFabs((float64)cg.x - (float64)st.x),
							  wd = math::NkFabs((float64)cd.x - (float64)st.x);
				const float64 W = wg > wd ? wg : wd;
				if (W <= 0.0)
					return;
				// les normales des sommets du corps (faces du groupe body, en eventail, comme les bancs) ; (06/12) la
				// boucle a DEMENAGE dans NormalesCorps, inchangee (LevresContactOrigines s'en sert aussi)
				NkVector<float64> nrm;
				NormalesCorps(d, X, nrm);
				auto lisse = [](float64 x, float64 a, float64 b) -> float64 {
					// Corps de la fonction locale.
					return Lisse(x, a, b);
				};
				// decimetres : 2,5 et 5 mm ; 20 mm derriere, 5 mm devant
				const float64 yPlein = 0.025, yMax = 0.05, zArriere = -0.2, zAvant = 0.05, nyPlein = 0.9;
				NkVector<float32> dyv;
				dyv.Resize(d.corps.Size(), 0.f);
				uint32 n = 0u;
				float64 pire = 0.0;
				for (usize q = 0; q < d.corps.Size(); ++q) {
					const uint32 k = d.corps[q];
					const float64 dx = math::NkFabs((float64)X[k].x - (float64)st.x);
					const float64 dyy = math::NkFabs((float64)X[k].y - (float64)st.y);
					const float64 dz = (float64)X[k].z - (float64)st.z;
					if (dx > W || dyy > yMax || dz < zArriere || dz > zAvant)
						continue;
					const float64 l = math::NkSqrt(nrm[3u * k] * nrm[3u * k] + nrm[3u * k + 1u] * nrm[3u * k + 1u] +
												   nrm[3u * k + 2u] * nrm[3u * k + 2u]);
					if (l <= 0.0)
						continue;
					float64 ny = nrm[3u * k + 1u] / l / nyPlein;
					ny = ny > 1.0 ? 1.0 : (ny < -1.0 ? -1.0 : ny);
					const float64 w = (1.0 - lisse(dx, 0.75 * W, W)) * (1.0 - lisse(dyy, yPlein, yMax)) * ny;
					if (w == 0.0)
						continue;
					dyv[q] = (float32)(-0.5 * h * w);
				}
				// appliquee APRES le calcul de toutes les normales (aucun sommet ne voit les normales d'un autre deja
				// bouge)
				for (usize q = 0; q < d.corps.Size(); ++q) {
					if (dyv[q] == 0.f)
						continue;
					const uint32 k = d.corps[q];
					X[k] = math::NkVec3f(X[k].x, (float32)((float64)X[k].y + (float64)dyv[q]), X[k].z);
					const float64 a = math::NkFabs((float64)dyv[q]);
					pire = a > pire ? a : pire;
					++n;
				}
				rapport[0] = (float64)n;
				rapport[1] = pire;
			}

			/// (06/12/2026 ; decision du 06/12) Les cibles ANCREES par la regle des
			/// levres ci-dessous : l'epaisseur et le volume (mouth-upperlip-height, mouth-lowerlip-height,
			/// mouth-upperlip-volume, mouth-lowerlip-volume ; `nom` ou `nom:max`). Toute autre cible (position, taille,
			/// forme de la bouche, menton, machoire) reste dans la reference : la ligne de contact la suit.
			bool LevreAncree(const char *nom) {
				const char *mots[2] = {"lip-height", "lip-volume"};
				for (uint32 m = 0; m < 2u; ++m)
					for (const char *s = nom; *s && *s != ':'; ++s) {
						usize k = 0;
						while (mots[m][k] && s[k] == mots[m][k])
							++k;
						if (!mots[m][k])
							return true;
					}
				return false;
			}

			/// (06/12/2026 ; la question du 25/11, tranchee par l'ordre de Rodolf du 06/12 : « finir
			/// les levres de la femme africaine ») LES FACES DE CONTACT DES LEVRES SUR LES ORIGINES 1/3. Constat
			/// (visage-4, sonde) : la cible d'identite AFRICAINE de MakeHuman epaissit le vermillon vers l'INTERIEUR ;
			/// les deux levres se recouvrent d'environ 2 mm (166 paires de triangles, de 10 a 25 mm du stomion, z -5
			/// mm, jusqu'au coin), ce que les 0,3 mm de LevresEntrouvertes ne reglent pas. Regle (prototype
			/// proto_levres_afr.py du 25/11 : homme africain 168 -> 4 paires) : dans la bande de la bouche de
			/// LevresEntrouvertes (memes bornes, meme coin ferme), le poids w = bande * min(|ny| / 0,9 ; 1) ne prend
			/// que les faces de CONTACT (normale verticale) ; les faces avant (ny ~ 0) gardent le volume africain. La
			/// hauteur de chaque sommet par rapport au stomion perd la part que l'identite y ajoute : y -= w * ((G.y -
			/// G_sto.y) - (R.y - R_sto.y)), G la forme globale de la personne, R son IDENTITE SEULE (macros, sans
			/// modificateur) aux origines 1/3 (voir l'appel). Les zones et les paupieres (deja dans X) ne sont pas
			/// defaites. Origines 1/3 sans modificateur : R = G, rien ne bouge (au bit). `rapport` : sommets bouges,
			/// deplacement maximal (unites de la base). (06/12, decision du coordinateur) R n'est plus l'identite seule
			/// : c'est la personne ENTIERE aux origines 1/3, moins les cibles d'epaisseur et de volume des levres
			/// (LevreAncree). La ligne de contact SUIT donc la position et la taille de la bouche ; seules les
			/// origines, l'epaisseur et le volume sont ancres. L'ancienne reference reste la contre-epreuve
			/// NK_CS_LEVRES_ANCRER_TOUT=1 (voir l'appel).
			void LevresContactOrigines(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &G,
									   const NkVector<math::NkVec3f> &R, NkVector<math::NkVec3f> &X,
									   float64 rapport[2]) {
				rapport[0] = 0.0;
				rapport[1] = 0.0;
				const uint32 kSto = 520u, kChG = 7128u, kChD = 368u;
				if (d.corps.Size() <= kChG || d.corps.Size() <= kSto || d.corps.Size() <= kChD)
					return;
				const math::NkVec3f st = X[d.corps[kSto]], cg = X[d.corps[kChG]], cd = X[d.corps[kChD]];
				const float64 wg = math::NkFabs((float64)cg.x - (float64)st.x);
				const float64 wd = math::NkFabs((float64)cd.x - (float64)st.x);
				const float64 W = wg > wd ? wg : wd;
				if (W <= 0.0)
					return;
				const float64 gSto = (float64)G[d.corps[kSto]].y;
				const float64 rSto = (float64)R[d.corps[kSto]].y;
				NkVector<float64> nrm;
				NormalesCorps(d, X, nrm);
				const float64 yPlein = 0.025, yMax = 0.05, zArriere = -0.2, zAvant = 0.05, nyPlein = 0.9;
				NkVector<float64> dyv;
				dyv.Resize(d.corps.Size(), 0.0);
				for (usize q = 0; q < d.corps.Size(); ++q) {
					const uint32 k = d.corps[q];
					const float64 dx = math::NkFabs((float64)X[k].x - (float64)st.x);
					const float64 dyy = math::NkFabs((float64)X[k].y - (float64)st.y);
					const float64 dz = (float64)X[k].z - (float64)st.z;
					if (dx > W || dyy > yMax || dz < zArriere || dz > zAvant)
						continue;
					const float64 l = math::NkSqrt(nrm[3u * k] * nrm[3u * k] + nrm[3u * k + 1u] * nrm[3u * k + 1u] +
												   nrm[3u * k + 2u] * nrm[3u * k + 2u]);
					if (l <= 0.0)
						continue;
					float64 ny = math::NkFabs(nrm[3u * k + 1u] / l) / nyPlein;
					ny = ny > 1.0 ? 1.0 : ny;
					const float64 w = (1.0 - Lisse(dx, 0.75 * W, W)) * (1.0 - Lisse(dyy, yPlein, yMax)) * ny;
					const float64 part = ((float64)G[k].y - gSto) - ((float64)R[k].y - rSto);
					if (w == 0.0 || part == 0.0)
						continue;
					dyv[q] = -w * part;
				}
				// appliquee APRES le calcul de toutes les normales
				uint32 n = 0u;
				float64 pire = 0.0;
				for (usize q = 0; q < d.corps.Size(); ++q) {
					if (dyv[q] == 0.0)
						continue;
					const uint32 k = d.corps[q];
					X[k] = math::NkVec3f(X[k].x, (float32)((float64)X[k].y + dyv[q]), X[k].z);
					const float64 a = math::NkFabs(dyv[q]);
					pire = a > pire ? a : pire;
					++n;
				}
				rapport[0] = (float64)n;
				rapport[1] = pire;
			}

			/// (06/12/2026) LES PLIS DES ORIGINES. Constat (c1_cause.py, retournees.py, banc_melanges.py) :
			/// les cibles d'ORIGINE de MakeHuman elles-memes retournent des faces, toutes nos regles coupees (femme
			/// africaine pure 14 : commissures et canthus externe ; homme asiatique pur 32 ; caucasienne 6) ; un
			/// melange d'origines n'en a pas. Regle, pour TOUTE personne (toutes origines, tous melanges) : D = G - R,
			/// la part que les origines ajoutent (R : la meme personne aux origines 1/3) ; une face (eventail depuis
			/// son premier sommet, comme la mesure) est PLIEE si sa normale dans X s'oppose a celle de X - D (la meme
			/// personne, nos regles comprises, sans la part des origines). Chaque sommet d'une face pliee perd une
			/// fraction `a` de sa part d'origine (a += 0,1 par tour, au plus 1 : le plus petit facteur qui defait le
			/// pli, au dixieme) ; les autres sommets des faces qui le touchent en perdent au moins a/2 (la reprise
			/// reste douce) ; on recommence tant qu'une face est pliee (a = 1 sur ses trois sommets : elle EST la face
			/// de X - D, donc non pliee). Un sommet que rien ne touche ne bouge pas (au bit). `rapport` : sommets
			/// bouges, deplacement maximal (unites de la base), tours, faces pliees au depart, faces encore pliees a la
			/// fin. (06/12, 1re mesure, levres12/plis) La part d'origine ENTIERE porte aussi la forme d'ensemble du
			/// corps (taille, proportions : jusqu'a 9 cm a la tete) : en reprendre une fraction sur une plaque cisaille
			/// son bord, les plis se propagent (3 187 sommets, 64 tours, C1 8 -> 22). On ne reprend donc que la part
			/// LOCALE : D moins sa moyenne lissee (20 moyennes sur les voisins, une douzaine de mm) ; le pli se juge
			/// toujours contre X - D.
			void PlisOrigines(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &G,
							  const NkVector<math::NkVec3f> &R, NkVector<math::NkVec3f> &X, float64 rapport[5]) {
				for (uint32 k = 0; k < 5u; ++k)
					rapport[k] = 0.0;
				const usize n = X.Size();
				if (G.Size() != n || R.Size() != n)
					return;
				const NkVector<math::NkVec3f> X0 = X;
				NkVector<float64> a;
				a.Resize(n, 0.0);
				NkVector<uint8> pli;
				pli.Resize(n, (uint8)0u);
				const NkString corpsNom("body");
				// la part locale : Dl = D - lisse(D)
				NkVector<float64> Dl, Dm, acc;
				Dl.Resize(3u * n, 0.0);
				for (usize k = 0; k < n; ++k) {
					Dl[3u * k] = (float64)G[k].x - (float64)R[k].x;
					Dl[3u * k + 1u] = (float64)G[k].y - (float64)R[k].y;
					Dl[3u * k + 2u] = (float64)G[k].z - (float64)R[k].z;
				}
				Dm = Dl;
				for (uint32 it = 0; it < 20u; ++it) {
					acc.Clear();
					acc.Resize(4u * n, 0.0);
					for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa) {
						if (!(d.base.groups[d.base.faceGroup[fa]] == corpsNom))
							continue;
						const uint32 deb = d.base.faceStart[fa], fin = d.base.faceStart[fa + 1u];
						for (uint32 c = deb; c < fin; ++c)
							for (uint32 e = deb; e < fin; ++e) {
								const uint32 i = d.base.faceVertices[c], j = d.base.faceVertices[e];
								acc[4u * i] += Dm[3u * j];
								acc[4u * i + 1u] += Dm[3u * j + 1u];
								acc[4u * i + 2u] += Dm[3u * j + 2u];
								acc[4u * i + 3u] += 1.0;
							}
					}
					for (usize k = 0; k < n; ++k)
						if (acc[4u * k + 3u] > 0.0)
							for (uint32 c = 0; c < 3u; ++c)
								Dm[3u * k + c] = acc[4u * k + c] / acc[4u * k + 3u];
				}
				for (usize k = 0; k < 3u * n; ++k)
					Dl[k] -= Dm[k];
				// la position d'un sommet qui a perdu la fraction f de sa part d'origine LOCALE. 1re version (gardee) :
				//   X0 - f * (G - R), la part entiere (voir plus haut pourquoi elle propageait les plis)
				auto Pos = [&](usize k, float64 f) -> math::NkVec3f {
					return math::NkVec3f((float32)((float64)X0[k].x - f * Dl[3u * k]),
										 (float32)((float64)X0[k].y - f * Dl[3u * k + 1u]),
										 (float32)((float64)X0[k].z - f * Dl[3u * k + 2u]));
				};
				// la reference du pli : R, la meme personne aux origines 1/3. (2e mesure, plis_essai : contre X - D,
				// les plis du canthus externe de la femme africaine n'etaient pas vus, X - D portant les regles
				// calculees pour ses origines ; 12 retournees restaient, 0 a la meme personne aux origines 1/3.) 2e
				// version, gardee :
				//   X0 - (G - R), la part d'origine entiere otee de X
				// (3e mesure, plis_essai : contre R, la femme africaine garde 12 retournees au canthus externe : R,
				// SANS nos regles, y est lui-meme plie quand les yeux sont grands ; la regle des paupieres le deplie
				// aux origines 1/3, pas avec les origines africaines : la cause est la RENCONTRE regle des paupieres x
				// origines, pas la part d'origine seule. Essai ecarte, garde : la BASE hm08 comme reference,
				//   return d.base.sommets[k];
				// 28 a 66 faces pliees au depart sur tout le corps, 64 tours sans converger, femme africaine 13.) On
				// garde R.
				auto Ref = [&](usize k) -> math::NkVec3f {
					// Corps de la fonction locale.
					return R[k];
				};
				auto Normale = [](const math::NkVec3f &p0, const math::NkVec3f &p1, const math::NkVec3f &p2,
								  float64 o[3]) {
					const float64 u0 = p1.x - p0.x, u1 = p1.y - p0.y, u2 = p1.z - p0.z;
					const float64 v0 = p2.x - p0.x, v1 = p2.y - p0.y, v2 = p2.z - p0.z;
					o[0] = u1 * v2 - u2 * v1;
					o[1] = u2 * v0 - u0 * v2;
					o[2] = u0 * v1 - u1 * v0;
				};
				// les faces pliees de X contre X - D ; leurs sommets marques dans `pli`
				auto Compter = [&]() -> uint32 {
					uint32 pliees = 0u;
					for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa) {
						if (!(d.base.groups[d.base.faceGroup[fa]] == corpsNom))
							continue;
						const uint32 deb = d.base.faceStart[fa], fin = d.base.faceStart[fa + 1u];
						for (uint32 c = deb + 1u; c + 1u < fin; ++c) {
							const uint32 s3[3] = {d.base.faceVertices[deb], d.base.faceVertices[c],
												  d.base.faceVertices[c + 1u]};
							float64 nx[3], nr[3];
							Normale(X[s3[0]], X[s3[1]], X[s3[2]], nx);
							Normale(Ref(s3[0]), Ref(s3[1]), Ref(s3[2]), nr);
							if (nx[0] * nr[0] + nx[1] * nr[1] + nx[2] * nr[2] < 0.0) {
								++pliees;
								for (uint32 t = 0; t < 3u; ++t)
									pli[s3[t]] = 1u;
							}
						}
					}
					return pliees;
				};
				for (uint32 tour = 0; tour < 64u; ++tour) {
					const uint32 pliees = Compter();
					if (tour == 0u)
						rapport[3] = (float64)pliees;
					if (pliees == 0u)
						break;
					rapport[2] = (float64)(tour + 1u);
					NkVector<float64> a2 = a;
					for (usize k = 0; k < n; ++k)
						if (pli[k])
							a2[k] = a[k] + 0.1 > 1.0 ? 1.0 : a[k] + 0.1;
					for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa) {
						if (!(d.base.groups[d.base.faceGroup[fa]] == corpsNom))
							continue;
						const uint32 deb = d.base.faceStart[fa], fin = d.base.faceStart[fa + 1u];
						float64 m = 0.0;
						for (uint32 c = deb; c < fin; ++c)
							if (pli[d.base.faceVertices[c]] && a2[d.base.faceVertices[c]] > m)
								m = a2[d.base.faceVertices[c]];
						if (m <= 0.0)
							continue;
						for (uint32 c = deb; c < fin; ++c) {
							const uint32 j = d.base.faceVertices[c];
							if (!pli[j] && a2[j] < 0.5 * m)
								a2[j] = 0.5 * m;
						}
					}
					for (usize k = 0; k < n; ++k) {
						pli[k] = 0u;
						a[k] = a2[k];
						if (a[k] > 0.0)
							X[k] = Pos(k, a[k]);
					}
				}
				uint32 bouges = 0u;
				float64 pire = 0.0;
				for (usize k = 0; k < n; ++k) {
					if (a[k] <= 0.0)
						continue;
					const float64 dx = (float64)X[k].x - (float64)X0[k].x, dy = (float64)X[k].y - (float64)X0[k].y,
								  dz = (float64)X[k].z - (float64)X0[k].z;
					const float64 l = math::NkSqrt(dx * dx + dy * dy + dz * dz);
					if (l > 0.0)
						++bouges;
					pire = l > pire ? l : pire;
				}
				rapport[0] = (float64)bouges;
				rapport[1] = pire;
				rapport[4] = (float64)Compter();
			}

		} // namespace

		// =====================================================================
		//  LE MODE
		// =====================================================================
		namespace {

			/// Le corps (et ses UV) en metres, les pieds a y = 0 ; `dy` rend le decalage applique (decimetres).
			void VersMetres(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &hm, NkVector<math::NkVec3f> &corps,
							float64 &dy) {
				float64 ymin = 1e30;
				for (usize i = 0; i < d.corps.Size(); ++i)
					if ((float64)hm[d.corps[i]].y < ymin)
						ymin = (float64)hm[d.corps[i]].y;
				dy = -ymin;
				corps.Clear();
				for (usize i = 0; i < d.corps.Size(); ++i) {
					const math::NkVec3f &p = hm[d.corps[i]];
					corps.PushBack(math::NkVec3f((float32)(0.1 * (float64)p.x), (float32)(0.1 * ((float64)p.y + dy)),
												 (float32)(0.1 * (float64)p.z)));
				}
			}

			bool EcrireCorps(const NkAvMhDonnees &d, const NkVector<math::NkVec3f> &corps, const char *chemin) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!f.IsOpen())
					return false;
				char l[200];
				int k = NkSnprintf(l, sizeof(l), "# NKAvatar voie MakeHuman (hm08, CC0) : %u sommets\n",
								   (unsigned)corps.Size());
				f.Write(l, (usize)k);
				for (usize i = 0; i < corps.Size(); ++i) {
					k = NkSnprintf(l, sizeof(l), "v %.7f %.7f %.7f\n", (double)corps[i].x, (double)corps[i].y,
								   (double)corps[i].z);
					f.Write(l, (usize)k);
				}
				for (usize i = 0; i < d.base.uvs.Size(); ++i) {
					k = NkSnprintf(l, sizeof(l), "vt %.6f %.6f\n", (double)d.base.uvs[i].x, (double)d.base.uvs[i].y);
					f.Write(l, (usize)k);
				}
				const NkString corpsNom("body");
				for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa) {
					if (!(d.base.groups[d.base.faceGroup[fa]] == corpsNom))
						continue;
					k = NkSnprintf(l, sizeof(l), "f");
					f.Write(l, (usize)k);
					for (uint32 c = d.base.faceStart[fa]; c < d.base.faceStart[fa + 1u]; ++c) {
						const uint32 v = (uint32)d.versCorps[d.base.faceVertices[c]] + 1u;
						const uint32 t = d.base.faceUvs[c];
						if (t == kNkMhWithoutUv)
							k = NkSnprintf(l, sizeof(l), " %u", (unsigned)v);
						else
							k = NkSnprintf(l, sizeof(l), " %u/%u", (unsigned)v, (unsigned)(t + 1u));
						f.Write(l, (usize)k);
					}
					f.Write("\n", 1u);
				}
				f.Close();
				return true;
			}

			bool EcrireYeux(const NkAvMhProxy &p, const NkVector<math::NkVec3f> &pts, float64 dy, const char *chemin) {
				NkFile f(chemin, NkFileMode::NK_FileMode_Write_Binary);
				if (!f.IsOpen())
					return false;
				char l[200];
				int k =
					NkSnprintf(l, sizeof(l), "# NKAvatar voie MakeHuman : les yeux (proxy high-poly, CC0)\ng yeux\n");
				f.Write(l, (usize)k);
				for (usize i = 0; i < pts.Size(); ++i) {
					k = NkSnprintf(l, sizeof(l), "v %.7f %.7f %.7f\n", 0.1 * (double)pts[i].x,
								   0.1 * ((double)pts[i].y + dy), 0.1 * (double)pts[i].z);
					f.Write(l, (usize)k);
				}
				for (usize i = 0; i < p.maillage.uvs.Size(); ++i) {
					k = NkSnprintf(l, sizeof(l), "vt %.6f %.6f\n", (double)p.maillage.uvs[i].x,
								   (double)p.maillage.uvs[i].y);
					f.Write(l, (usize)k);
				}
				for (uint32 fa = 0; fa < p.maillage.NbFaces(); ++fa) {
					f.Write("f", 1u);
					for (uint32 c = p.maillage.faceStart[fa]; c < p.maillage.faceStart[fa + 1u]; ++c) {
						const uint32 t = p.maillage.faceUvs[c];
						if (t == kNkMhWithoutUv)
							k = NkSnprintf(l, sizeof(l), " %u", (unsigned)(p.maillage.faceVertices[c] + 1u));
						else
							k = NkSnprintf(l, sizeof(l), " %u/%u", (unsigned)(p.maillage.faceVertices[c] + 1u),
										   (unsigned)(t + 1u));
						f.Write(l, (usize)k);
					}
					f.Write("\n", 1u);
				}
				f.Close();
				return true;
			}

			/// (25/11) Le point soude (NkAvZpMesh::repos) de chaque sommet du corps, par sa position : une grille de
			/// hachage (cellules de 1 mm, les 27 voisines), le plus proche a moins de 10 µm. Rend le nombre de sommets
			/// sans point (0 attendu).
			uint32 PointsDuCorps(const NkAvZpMesh &m, const NkVector<math::NkVec3f> &corps, NkVector<uint32> &out) {
				const uint32 kSeaux = 1u << 16;
				const float64 cel = 0.001;
				auto Cle = [&](int64 ix, int64 iy, int64 iz) -> uint32 {
					const uint64 h = (uint64)(ix * 73856093ll) ^ (uint64)(iy * 19349663ll) ^ (uint64)(iz * 83492791ll);
					return (uint32)(h & (uint64)(kSeaux - 1u));
				};
				auto Cellule = [&](float32 v) -> int64 {
					const float64 q = (float64)v / cel;
					return (int64)(q < 0.0 ? q - 1.0 : q);
				};
				NkVector<uint32> tete, suite;
				tete.Resize(kSeaux, 0xFFFFFFFFu);
				suite.Resize(m.restPose.Size(), 0xFFFFFFFFu);
				for (usize p = 0; p < m.restPose.Size(); ++p) {
					const uint32 k = Cle(Cellule(m.restPose[p].x), Cellule(m.restPose[p].y), Cellule(m.restPose[p].z));
					suite[p] = tete[k];
					tete[k] = (uint32)p;
				}
				uint32 sans = 0u;
				out.Clear();
				for (usize c = 0; c < corps.Size(); ++c) {
					const math::NkVec3f &a = corps[c];
					const int64 ix = Cellule(a.x), iy = Cellule(a.y), iz = Cellule(a.z);
					float64 meilleur = 1e-10; // (10 µm)^2
					uint32 trouve = 0xFFFFFFFFu;
					for (int64 dx = -1; dx <= 1; ++dx)
						for (int64 dy = -1; dy <= 1; ++dy)
							for (int64 dz = -1; dz <= 1; ++dz)
								for (uint32 p = tete[Cle(ix + dx, iy + dy, iz + dz)]; p != 0xFFFFFFFFu; p = suite[p]) {
									const float64 ex = (float64)m.restPose[p].x - a.x,
												  ey = (float64)m.restPose[p].y - a.y,
												  ez = (float64)m.restPose[p].z - a.z;
									const float64 e = ex * ex + ey * ey + ez * ez;
									if (e < meilleur) {
										meilleur = e;
										trouve = p;
									}
								}
					sans += trouve == 0xFFFFFFFFu ? 1u : 0u;
					out.PushBack(trouve == 0xFFFFFFFFu ? 0u : trouve);
				}
				return sans;
			}

			/// Les reglages d'une zone : le global, puis les surcharges de cette zone.
			void ReglagesDeZone(const NkAvMhPersonnage &p, const char *zone, NkAvMhReglages &r) {
				r = p.global;
				for (usize i = 0; i < p.surcharges.Size(); ++i) {
					const NkAvMhSurcharge &s = p.surcharges[i];
					if (!Egal(s.zone, zone))
						continue;
					if (!s.cible) {
						r.macro[IndiceMacro(s.reglage)] = s.v;
						continue;
					}
					bool remplace = false;
					for (usize k = 0; k < r.cibles.Size(); ++k)
						if (Egal(r.cibles[k].nom, s.reglage)) {
							r.cibles[k].v = s.v;
							remplace = true;
						}
					if (!remplace) {
						NkAvMhModif m;
						Copier(m.nom, sizeof(m.nom), s.reglage);
						m.v = s.v;
						r.cibles.PushBack(m);
					}
				}
			}

		} // namespace

		int32 NkAvBancMh(const char *donnees, const char *reglages, const char *sortie) {
			const char *couper = env::GetEnvVar("NK_AV_MH_COUPER");
			if (couper && !couper[0])
				couper = nullptr;
			char pq[512] = {0};
			NkAvMhDonnees d;
			if (!NkAvMhCharger(donnees, d, pq, sizeof(pq))) {
				NkPrintfOutput("[source-mh] ECHEC : %s\n", pq);
				return 2;
			}
			NkAvMhPersonnage p;
			if (!NkAvMhLireReglages(reglages, p, pq, sizeof(pq))) {
				NkPrintfOutput("[source-mh] ECHEC : %s\n", pq);
				return 2;
			}
			NkPrintfOutput(
				"[source-mh] donnees %s : %u sommets hm08, corps %u, %u modificateurs definis, yeux %u sommets%s%s\n",
				donnees, (unsigned)d.base.vertices.Size(), (unsigned)d.corps.Size(), (unsigned)d.definitions.Size(),
				(unsigned)d.yeux.decalage.Size(), couper ? " ; COUPE : " : "", couper ? couper : "");
			NkAvMhBilan b;
			NkVector<math::NkVec3f> G;
			if (!NkAvMhConstruire(d, p.global, G, b, pq, sizeof(pq), couper)) {
				NkPrintfOutput("[source-mh] ECHEC : %s\n", pq);
				return 2;
			}
			NkPrintfOutput(
				"[source-mh] forme globale : %u formes dosees, %u manquantes (la premiere : %s), %u optionnelles "
				"absentes, %u valeurs ramenees\n",
				(unsigned)b.dosees, (unsigned)b.manquantes, b.manquantes ? b.premiereManquante : "aucune",
				(unsigned)b.absentes, (unsigned)b.ramenees);
			// la base nue, au meme repere (metres, pieds a y = 0) : les zones et la garde s'y mesurent
			NkVector<math::NkVec3f> repos;
			float64 dy0 = 0.0;
			VersMetres(d, d.base.vertices, repos, dy0);
			NkString chRepos(sortie);
			chRepos.Append(".repos.obj");
			if (!EcrireCorps(d, repos, chRepos.CStr())) {
				NkPrintfOutput("[source-mh] ECHEC : %s non ecrit\n", chRepos.CStr());
				return 2;
			}
			NkAvZpMesh m;
			if (!NkAvZpLoad(chRepos.CStr(), m, pq, sizeof(pq))) {
				NkPrintfOutput("[source-mh] ECHEC : %s\n", pq);
				return 2;
			}
			// (25/11) le chargeur de NKRenderer dedouble les sommets par UV (14 517 pour 13 380) puis les zones les
			// soudent en points : le point de chaque sommet du corps se retrouve par sa POSITION (la meme base, relue)
			NkVector<uint32> ptCorps;
			const uint32 sansPoint = PointsDuCorps(m, repos, ptCorps);
			if (sansPoint != 0u) {
				NkPrintfOutput("[source-mh] ECHEC : %u sommets du corps sans point dans la base relue (%u points)\n",
							   (unsigned)sansPoint, (unsigned)m.restPose.Size());
				return 2;
			}
			NkVector<math::NkVec3f> X = G; // le melange (tous les sommets hm08, decimetres)
			const bool avecZones = p.zones[0] && p.surcharges.Size() > 0u && !(couper && Egal(couper, "zones"));
			if (avecZones) {
				NkVector<NkAvZpZone> zones;
				if (!NkAvZpReadZones(p.zones, zones, pq, sizeof(pq))) {
					NkPrintfOutput("[source-mh] ECHEC : %s\n", pq);
					return 2;
				}
				// le poids de chaque sommet hm08 par zone : celui du point de son sommet de corps ; un sommet aide (les
				// yeux) prend celui du sommet de corps le plus proche, sur la base nue
				const usize nb = d.base.vertices.Size();
				NkVector<uint32> proche;
				proche.Resize(nb, 0u);
				for (usize i = 0; i < nb; ++i) {
					if (d.versCorps[i] >= 0) {
						proche[i] = (uint32)d.versCorps[i];
						continue;
					}
					float64 meilleur = 1e30;
					const math::NkVec3f &a = d.base.vertices[i];
					for (usize c = 0; c < d.corps.Size(); ++c) {
						const math::NkVec3f &q = d.base.vertices[d.corps[c]];
						const float64 dx = (float64)a.x - q.x, dyy = (float64)a.y - q.y, dz = (float64)a.z - q.z;
						const float64 dd = dx * dx + dyy * dyy + dz * dz;
						if (dd < meilleur) {
							meilleur = dd;
							proche[i] = (uint32)c;
						}
					}
				}
				NkString chPoids(sortie);
				chPoids.Append(".poids.txt");
				NkFile fp(chPoids.CStr(), NkFileMode::NK_FileMode_Write_Binary);
				NkVector<float64> somme;
				somme.Resize(nb, 0.0);
				NkVector<float64> acc;
				acc.Resize(3u * nb, 0.0);
				uint32 zonesUtiles = 0u;
				for (usize z = 0; z < zones.Size(); ++z) {
					NkAvZpZone &zo = zones[z];
					NkAvZpComputeWeights(m, zo);
					NkVector<float32> wc; // par sommet du corps
					wc.Resize(d.corps.Size(), 0.f);
					uint32 touches = 0u;
					for (usize c = 0; c < d.corps.Size(); ++c) {
						const uint32 pt = ptCorps[c];
						float32 w = zo.weight[pt];
						if (zo.symmetry && zo.mirrorWeights[pt] > w)
							w = zo.mirrorWeights[pt];
						wc[c] = w;
						touches += w > 0.f ? 1u : 0u;
					}
					if (fp.IsOpen()) {
						char l[96];
						int k = NkSnprintf(l, sizeof(l), "zone %s %u\n", zo.name, (unsigned)touches);
						fp.Write(l, (usize)k);
						for (usize c = 0; c < d.corps.Size(); ++c)
							if (wc[c] > 0.f) {
								// l'indice du SOMMET du corps (l'ordre des `v` de sortie.obj), pas celui du point soude
								k = NkSnprintf(l, sizeof(l), "p %u %.6f\n", (unsigned)c, (double)wc[c]);
								fp.Write(l, (usize)k);
							}
					}
					bool surchargee = false;
					for (usize s = 0; s < p.surcharges.Size(); ++s)
						surchargee = surchargee || Egal(p.surcharges[s].zone, zo.name);
					if (!surchargee)
						continue;
					++zonesUtiles;
					NkAvMhReglages rz;
					ReglagesDeZone(p, zo.name, rz);
					NkAvMhBilan bz;
					NkVector<math::NkVec3f> S;
					if (!NkAvMhConstruire(d, rz, S, bz, pq, sizeof(pq), couper)) {
						NkPrintfOutput("[source-mh] ECHEC (zone %s) : %s\n", zo.name, pq);
						return 2;
					}
					NkPrintfOutput("[source-mh] zone %s : %u sommets touches, %u formes dosees, %u manquantes\n",
								   zo.name, (unsigned)touches, (unsigned)bz.dosees, (unsigned)bz.manquantes);
					for (usize i = 0; i < nb; ++i) {
						const float64 w = (float64)wc[proche[i]];
						if (w <= 0.0)
							continue;
						somme[i] += w;
						acc[3u * i] += w * (float64)S[i].x;
						acc[3u * i + 1u] += w * (float64)S[i].y;
						acc[3u * i + 2u] += w * (float64)S[i].z;
					}
				}
				if (fp.IsOpen())
					fp.Close();
				for (usize i = 0; i < nb; ++i) {
					float64 s = somme[i];
					if (s <= 0.0)
						continue; // hors des zones : la forme globale au bit
					float64 x = acc[3u * i], y = acc[3u * i + 1u], z = acc[3u * i + 2u];
					if (s > 1.0) { // ramenes a une somme de 1
						x /= s;
						y /= s;
						z /= s;
						s = 1.0;
					}
					const float64 g = 1.0 - s;
					X[i] = math::NkVec3f((float32)(x + g * (float64)G[i].x), (float32)(y + g * (float64)G[i].y),
										 (float32)(z + g * (float64)G[i].z));
				}
				NkPrintfOutput("[source-mh] zones %s : %u zones, %u surchargees, %u surcharges\n", p.zones,
							   (unsigned)zones.Size(), (unsigned)zonesUtiles, (unsigned)p.surcharges.Size());
			}
			// (25/11, nkcharacter-visage-3) les paupieres suivent le globe (PaupieresSuiventGlobe), AVANT d'ecrire le
			// corps ; NK_CS_YEUX_LIBRES=1 : la contre-epreuve (les paupieres telles que les cibles des yeux les posent)
			const char *libres = env::GetEnvVar("NK_CS_YEUX_LIBRES");
			// (visage-4) le facteur du globe de chaque oeil (x>0, x<0), applique aux yeux ecrits plus bas ; 1 :
			// inchange
			float64 facteurGlobe[2] = {1.0, 1.0};
			if (libres && libres[0] == '1') {
				NkPrintfOutput(
					"[source-mh] CONTRE-EPREUVE (NK_CS_YEUX_LIBRES) : les paupieres ne suivent pas le globe\n");
			} else {
				// la reference : le meme personnage, ses macros seules ; s'il n'a aucun modificateur, rien ne bouge (au
				// bit)
				NkAvMhBilan bR;
				NkVector<math::NkVec3f> R;
				float64 rg[2][6] = {{0.0, 0.0, 0.0, 0.0, 1.0, 1.0}, {0.0, 0.0, 0.0, 0.0, 1.0, 1.0}};
				if (!NkAvMhConstruire(d, p.global, R, bR, pq, sizeof(pq), couper, true)) {
					NkPrintfOutput("[source-mh] ECHEC : reference sans les yeux : %s\n", pq);
					return 2;
				}
				// NK_CS_GLOBE_FIXE=1 : la contre-epreuve du globe qui grandit (le globe de v3, au bit)
				const char *fixe = env::GetEnvVar("NK_CS_GLOBE_FIXE");
				const bool globeFixe = fixe && fixe[0] == '1';
				if (globeFixe)
					NkPrintfOutput("[source-mh] CONTRE-EPREUVE (NK_CS_GLOBE_FIXE) : le globe ne grandit pas\n");
				if (bR.dosees < b.dosees)
					PaupieresSuiventGlobe(d, R, X, globeFixe ? 1.0 : (float64)p.globeBorne, rg);
				for (uint32 c = 0; c < 2u; ++c)
					if (rg[c][3] > 0.0) {
						facteurGlobe[c] = rg[c][5];
						NkPrintfOutput(
							"[source-mh] paupieres %s : %u sommets ramenes sur le globe, de %.3f mm en moyenne, "
							"%.3f mm au plus ; globe x%.4f (paupiere x%.4f, borne %.3f)\n",
							c == 0u ? "x>0" : "x<0", (unsigned)rg[c][0], 100.0 * rg[c][1], 100.0 * rg[c][2], rg[c][5],
							rg[c][4], globeFixe ? 1.0 : (double)p.globeBorne);
					}
			}
			// (06/12) les faces de contact des levres sur les origines 1/3 (LevresContactOrigines),
			// AVANT la fente ; NK_CS_LEVRES_ORIGINES_LIBRES=1 : la contre-epreuve (les levres de l'identite, v4 au bit)
			const char *originesLibres = env::GetEnvVar("NK_CS_LEVRES_ORIGINES_LIBRES");
			if (originesLibres && originesLibres[0] == '1') {
				NkPrintfOutput(
					"[source-mh] CONTRE-EPREUVE (NK_CS_LEVRES_ORIGINES_LIBRES) : les levres gardent leurs origines\n");
			} else {
				NkAvMhReglages r13 = p.global;
				r13.macro[kNkAvMhAfricaine] = 1.f / 3.f;
				r13.macro[kNkAvMhAsiatique] = 1.f / 3.f;
				r13.macro[kNkAvMhCaucasienne] = 1.f / 3.f;
				// (06/12, 1re mesure : la reference « origines 1/3 AVEC les modificateurs » laissait 24 paires sur 88
				// chez la femme africaine, toutes a la bouche : levres_epaisseur (mouth-*lip-height) croise aussi les
				// faces de contact. Gardee ici en commentaire :
				//   const bool deja = <les trois origines deja a 1/3> ; if (!deja) NkAvMhConstruire(d, r13, R13, ...) )
				// La reference est donc l'IDENTITE SEULE aux origines 1/3 (les macros, sans modificateur), comme le
				// prototype du 25/11 (88 -> 0). Toute epaisseur de levre va vers l'EXTERIEUR ; un deplacement
				// d'ensemble de la bouche (menton, machoire) ne compte pas (hauteurs relatives au stomion). Origines
				// 1/3 sans modificateur : R = G, rien ne bouge (au bit). (06/12, decision du coordinateur) Cette
				// reference annulait, sur les faces de contact, TOUT modificateur qui deplace les levres (hauteur,
				// largeur, avancee de la bouche, menton...), pour tout le monde. Le principe reste (epaisseur et volume
				// vers l'exterieur) mais la reference est desormais la personne ENTIERE aux origines 1/3, MOINS les
				// cibles d'epaisseur et de volume (LevreAncree) : la ligne de contact suit la position et la taille de
				// la bouche. Sans ancre (origines 1/3, ni epaisseur ni volume) : R = G, rien ne bouge (au bit).
				// NK_CS_LEVRES_ANCRER_TOUT=1 : la contre-epreuve, la reference « identite seule » d'avant.
				const char *ancrerTout = env::GetEnvVar("NK_CS_LEVRES_ANCRER_TOUT");
				const bool toutAncre = ancrerTout && ancrerTout[0] == '1';
				if (toutAncre) {
					NkPrintfOutput(
						"[source-mh] CONTRE-EPREUVE (NK_CS_LEVRES_ANCRER_TOUT) : la reference des levres est "
						"l'identite seule\n");
				} else {
					r13.cibles.Clear();
					for (usize s = 0; s < p.global.cibles.Size(); ++s)
						if (!LevreAncree(p.global.cibles[s].nom))
							r13.cibles.PushBack(p.global.cibles[s]);
				}
				{
					NkAvMhBilan b13;
					NkVector<math::NkVec3f> R13;
					if (!NkAvMhConstruire(d, r13, R13, b13, pq, sizeof(pq), couper, toutAncre)) {
						NkPrintfOutput("[source-mh] ECHEC : reference aux origines 1/3 : %s\n", pq);
						return 2;
					}
					float64 ro[2] = {0.0, 0.0};
					LevresContactOrigines(d, G, R13, X, ro);
					NkPrintfOutput("[source-mh] levres sur les origines 1/3 : %u sommets, %.3f mm au plus\n",
								   (unsigned)ro[0], 100.0 * ro[1]);
				}
			}
			// (visage-4) la fente des levres entrouverte de 0,3 mm (LevresEntrouvertes) ; NK_CS_LEVRES_JOINTES=1 : la
			// contre-epreuve (les levres telles que MakeHuman les pose, v3 au bit)
			const char *jointes = env::GetEnvVar("NK_CS_LEVRES_JOINTES");
			if (jointes && jointes[0] == '1') {
				NkPrintfOutput(
					"[source-mh] CONTRE-EPREUVE (NK_CS_LEVRES_JOINTES) : la fente des levres n'est pas ouverte\n");
			} else {
				float64 rl[2] = {0.0, 0.0};
				LevresEntrouvertes(d, X, 0.003, rl);
				NkPrintfOutput("[source-mh] levres entrouvertes de 0,3 mm : %u sommets, %.3f mm au plus\n",
							   (unsigned)rl[0], 100.0 * rl[1]);
			}
			// (06/12) les faces que les cibles d'origine plient (PlisOrigines), en DERNIER : aucune
			// regle ne les replie apres ; NK_CS_PLIS_LIBRES=1 : la contre-epreuve (les plis des origines restent).
			// Origines deja a 1/3 : la part d'origine est nulle, rien ne bouge (la reference n'est pas construite).
			const char *plisLibres = env::GetEnvVar("NK_CS_PLIS_LIBRES");
			if (plisLibres && plisLibres[0] == '1') {
				NkPrintfOutput("[source-mh] CONTRE-EPREUVE (NK_CS_PLIS_LIBRES) : les plis des origines restent\n");
			} else if (!(p.global.macro[kNkAvMhAfricaine] == 1.f / 3.f &&
						 p.global.macro[kNkAvMhAsiatique] == 1.f / 3.f &&
						 p.global.macro[kNkAvMhCaucasienne] == 1.f / 3.f)) {
				NkAvMhReglages ro = p.global;
				ro.macro[kNkAvMhAfricaine] = 1.f / 3.f;
				ro.macro[kNkAvMhAsiatique] = 1.f / 3.f;
				ro.macro[kNkAvMhCaucasienne] = 1.f / 3.f;
				NkAvMhBilan bo;
				NkVector<math::NkVec3f> Ro;
				if (!NkAvMhConstruire(d, ro, Ro, bo, pq, sizeof(pq), couper)) {
					NkPrintfOutput("[source-mh] ECHEC : reference des plis aux origines 1/3 : %s\n", pq);
					return 2;
				}
				float64 rp[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
				PlisOrigines(d, G, Ro, X, rp);
				NkPrintfOutput(
					"[source-mh] plis des origines : %u faces pliees au depart, %u sommets, %.3f mm au plus, %u "
					"tours, %u encore pliees\n",
					(unsigned)rp[3], (unsigned)rp[0], 100.0 * rp[1], (unsigned)rp[2], (unsigned)rp[4]);
			}
			NkVector<math::NkVec3f> corps;
			float64 dy = 0.0;
			VersMetres(d, X, corps, dy);
			if (!EcrireCorps(d, corps, sortie)) {
				NkPrintfOutput("[source-mh] ECHEC : %s non ecrit\n", sortie);
				return 2;
			}
			NkVector<math::NkVec3f> yeux;
			NkAvMhAjusterYeux(d.yeux, X, yeux);
			// (visage-4) le globe grandit avec la paupiere : chaque oeil a l'echelle de son facteur, autour du centre
			// de sa sphere (le meme centre que PaupieresSuiventGlobe : les aides des yeux ne bougent pas avec la peau)
			for (uint32 cote = 0; cote < 2u; ++cote) {
				if (facteurGlobe[cote] == 1.0)
					continue;
				const float32 signe = cote == 0u ? 1.f : -1.f;
				float64 c[3], r = 0.0;
				if (!SphereOeil(yeux, signe, c, r))
					continue;
				const float64 f = facteurGlobe[cote];
				for (usize i = 0; i < yeux.Size(); ++i)
					if (signe * yeux[i].x > 0.f)
						yeux[i] = math::NkVec3f((float32)(c[0] + f * ((float64)yeux[i].x - c[0])),
												(float32)(c[1] + f * ((float64)yeux[i].y - c[1])),
												(float32)(c[2] + f * ((float64)yeux[i].z - c[2])));
			}
			NkString chYeux(sortie);
			chYeux.Append(".yeux.obj");
			(void)EcrireYeux(d.yeux, yeux, dy, chYeux.CStr());
			// LE TEMOIN de notre lecture du .mhclo (25/11, v2) : le centre de chaque oeil pose contre le centre des
			// sommets aides de son orbite (groupes helper-l-eye, helper-r-eye de hm08), sur le personnage lui-meme. (La
			// v1 comparait au .obj du proxy, qui vit dans un autre repere -- y decale de 8,5 dm : elle accusait un
			// ajustement juste.)
			float64 ecartYeux = 0.0;
			for (uint32 cote = 0; cote < 2u; ++cote) {
				const NkString nomAide(cote == 0u ? "helper-l-eye" : "helper-r-eye");
				float64 a[3] = {0.0, 0.0, 0.0}, e[3] = {0.0, 0.0, 0.0};
				uint32 na = 0u, ne = 0u;
				NkVector<uint8> vu;
				vu.Resize(X.Size(), (uint8)0u);
				for (uint32 fa = 0; fa < d.base.NbFaces(); ++fa)
					if (d.base.groups[d.base.faceGroup[fa]] == nomAide)
						for (uint32 k = d.base.faceStart[fa]; k < d.base.faceStart[fa + 1u]; ++k) {
							const uint32 s = d.base.faceVertices[k];
							if (vu[s])
								continue;
							vu[s] = 1u;
							a[0] += X[s].x;
							a[1] += X[s].y;
							a[2] += X[s].z;
							++na;
						}
				const float32 signeAide = na ? (a[0] > 0.0 ? 1.f : -1.f) : 1.f;
				for (usize i = 0; i < yeux.Size(); ++i)
					if ((yeux[i].x > 0.f) == (signeAide > 0.f)) {
						e[0] += yeux[i].x;
						e[1] += yeux[i].y;
						e[2] += yeux[i].z;
						++ne;
					}
				if (na == 0u || ne == 0u) {
					ecartYeux = 1e9;
					continue;
				}
				float64 dd = 0.0;
				for (uint32 k = 0; k < 3u; ++k) {
					const float64 q = a[k] / (float64)na - e[k] / (float64)ne;
					dd += q * q;
				}
				ecartYeux = dd > ecartYeux ? dd : ecartYeux;
			}
			// la garde (NkAvatarZonesParam) : faces retournees contre la base nue, auto-intersections
			for (usize c = 0; c < corps.Size(); ++c)
				m.pos[ptCorps[c]] = corps[c];
			NkAvZpGuard g;
			NkAvZpKeep(m, g);
			float64 ymax = 0.0;
			for (usize c = 0; c < corps.Size(); ++c)
				ymax = (float64)corps[c].y > ymax ? (float64)corps[c].y : ymax;
			NkPrintfOutput("[source-mh] stature %.4f m ; yeux poses (centre a %.4f dm du centre de l'orbite) ; garde : "
						   "%u faces retournees, "
						   "%u paires de triangles qui se coupent\n",
						   ymax, ecartYeux > 0.0 ? (double)math::NkSqrt(ecartYeux) : 0.0, (unsigned)g.flippedCount,
						   (unsigned)g.intersections);
			NkPrintfOutput("[source-mh] empreinte %016llx (%u sommets du corps) -> %s\n",
						   (unsigned long long)NkAvMhEmpreinte(corps), (unsigned)corps.Size(), sortie);
			return 0;
		}

	} // namespace avatar
} // namespace nkentseu
