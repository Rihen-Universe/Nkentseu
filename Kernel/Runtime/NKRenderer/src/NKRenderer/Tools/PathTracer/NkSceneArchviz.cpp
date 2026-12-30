// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/PathTracer/NkSceneArchviz.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La description de scene commune (voir l'en-tete). Aucune bibliotheque standard.

#include "NKRenderer/Tools/PathTracer/NkSceneArchviz.h"
#include "NKRenderer/Tools/PathTracer/NkMatieresProcedurales.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h" // (13/11) NkSkyNuages : la couche de nuages du temps reel
#include "NKRenderer/Materials/NkPeintureCarrosserie.h"
#include "NKMemory/NkAllocator.h"
#include "NKPlatform/NkEnv.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace renderer {

		namespace {
			// ── petits outils de texte ──────────────────────────────────────────
			bool Equal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			bool Commence(const char *a, const char *pref) {
				while (*pref) {
					if (*a != *pref)
						return false;
					++a;
					++pref;
				}
				return true;
			}

			bool Contains(const char *a, const char *m) {
				for (const char *p = a; *p; ++p) {
					const char *x = p, *y = m;
					while (*y && *x == *y) {
						++x;
						++y;
					}
					if (!*y)
						return true;
				}
				return false;
			}

			void Copy(char *d, int32 cap, const char *s, int32 n = -1) {
				int32 i = 0;
				while (s[i] && i < cap - 1 && (n < 0 || i < n)) {
					d[i] = s[i];
					++i;
				}
				d[i] = 0;
			}

			const char *Whites(const char *c) {
				while (*c == ' ' || *c == '\t')
					++c;
				return c;
			}

			const char *Word(const char *c, char *out, int32 cap) {
				c = Whites(c);
				int32 n = 0;
				while (*c && *c != ' ' && *c != '\t' && *c != '\r' && *c != '\n') {
					if (n < cap - 1)
						out[n++] = *c;
					++c;
				}
				out[n] = 0;
				return c;
			}

			const char *Line(const char *c, char *out, int32 cap) {
				int32 n = 0;
				while (*c && *c != '\n') {
					if (n < cap - 1 && *c != '\r')
						out[n++] = *c;
					++c;
				}
				out[n] = 0;
				return *c ? c + 1 : c;
			}

			const char *Real(const char *c, float64 &out) {
				c = Whites(c);
				float64 s = 1.0, v = 0.0;
				if (*c == '-') {
					s = -1.0;
					++c;
				} else if (*c == '+')
					++c;
				while (*c >= '0' && *c <= '9')
					v = v * 10.0 + (float64)(*c++ - '0');
				if (*c == '.') {
					++c;
					float64 f = 0.1;
					while (*c >= '0' && *c <= '9') {
						v += f * (float64)(*c++ - '0');
						f *= 0.1;
					}
				}
				if (*c == 'e' || *c == 'E') {
					++c;
					int32 es = 1, e = 0;
					if (*c == '-') {
						es = -1;
						++c;
					} else if (*c == '+')
						++c;
					while (*c >= '0' && *c <= '9')
						e = e * 10 + (*c++ - '0');
					v *= math::NkPow(10.0, (float64)(es * e));
				}
				out = s * v;
				return c;
			}

			const char *Real32(const char *c, float32 &out) {
				float64 d = 0.0;
				c = Real(c, d);
				out = (float32)d;
				return c;
			}

			const char *Entier(const char *c, int32 &out) {
				c = Whites(c);
				int32 s = 1, v = 0;
				if (*c == '-') {
					s = -1;
					++c;
				}
				while (*c >= '0' && *c <= '9')
					v = v * 10 + (*c++ - '0');
				out = s * v;
				return c;
			}

			// =====================================================================
			//  JSON : un arbre dans un tableau ; chaines decodees dans un reservoir
			// =====================================================================
			struct JNode {
					int32 t = 0; // 0 nul, 1 booleen, 2 nombre, 3 chaine, 4 tableau, 5 objet
					float64 n = 0.0;
					int32 so = 0;			   // chaine : debut dans le reservoir
					int32 premier = 0, nb = 0; // enfants (objet : cle, valeur, cle, valeur...)
			};

			struct Json {
					NkVector<JNode> v;
					NkVector<int32> links;
					NkVector<char> res;
					const char *c = nullptr;
					bool ok = true;

					void Espaces() {
						while (*c == ' ' || *c == '\t' || *c == '\n' || *c == '\r')
							++c;
					}

					int32 Chain() {
						JNode j;
						j.t = 3;
						j.so = (int32)res.Size();
						++c; // "
						while (*c && *c != '"') {
							char x = *c++;
							if (x == '\\' && *c) {
								const char e = *c++;
								x = e == 'n' ? '\n' : (e == 't' ? '\t' : e);
								if (e == 'u') { // \uXXXX : remplace par '?'
									for (int32 k = 0; k < 4 && *c; ++k)
										++c;
									x = '?';
								}
							}
							res.PushBack(x);
						}
						res.PushBack(0);
						if (*c == '"')
							++c;
						else
							ok = false;
						v.PushBack(j);
						return (int32)v.Size() - 1;
					}

					int32 Value() {
						Espaces();
						if (*c == '"')
							return Chain();
						if (*c == '{' || *c == '[') {
							const bool obj = *c == '{';
							const char end = obj ? '}' : ']';
							++c;
							NkVector<int32> enf;
							Espaces();
							while (*c && *c != end && ok) {
								if (obj) {
									Espaces();
									if (*c != '"') {
										ok = false;
										break;
									}
									enf.PushBack(Chain());
									Espaces();
									if (*c == ':')
										++c;
								}
								enf.PushBack(Value());
								Espaces();
								if (*c == ',')
									++c;
								Espaces();
							}
							if (*c == end)
								++c;
							else
								ok = false;
							JNode j;
							j.t = obj ? 5 : 4;
							j.premier = (int32)links.Size();
							j.nb = (int32)enf.Size();
							for (usize k = 0; k < enf.Size(); ++k)
								links.PushBack(enf[k]);
							v.PushBack(j);
							return (int32)v.Size() - 1;
						}
						JNode j;
						if (*c == 't' || *c == 'f') {
							j.t = 1;
							j.n = *c == 't' ? 1.0 : 0.0;
							while (*c >= 'a' && *c <= 'z')
								++c;
						} else if (*c == 'n') {
							j.t = 0;
							while (*c >= 'a' && *c <= 'z')
								++c;
						} else {
							j.t = 2;
							const char *a = c;
							c = Real(c, j.n);
							if (c == a) {
								ok = false;
								++c;
							}
						}
						v.PushBack(j);
						return (int32)v.Size() - 1;
					}

					int32 Read(const char *text) {
						c = text;
						return Value();
					}

					const char *Txt(int32 i) const {
						return (i >= 0 && v[(usize)i].t == 3) ? &res[(usize)v[(usize)i].so] : "";
					}

					float64 Num(int32 i, float64 d = 0.0) const {
						return (i >= 0 && (v[(usize)i].t == 2 || v[(usize)i].t == 1)) ? v[(usize)i].n : d;
					}

					int32 Nb(int32 i) const {
						if (i < 0)
							return 0;
						const JNode &j = v[(usize)i];
						return j.t == 5 ? j.nb / 2 : (j.t == 4 ? j.nb : 0);
					}

					int32 Elem(int32 i, int32 k) const { // k-ieme element d'un tableau
						return (i >= 0 && v[(usize)i].t == 4 && k < v[(usize)i].nb)
								   ? links[(usize)(v[(usize)i].premier + k)]
								   : -1;
					}

					int32 Key(int32 i, int32 k) const { // k-ieme cle d'un objet
						return (i >= 0 && v[(usize)i].t == 5) ? links[(usize)(v[(usize)i].premier + 2 * k)] : -1;
					}

					int32 ValK(int32 i, int32 k) const {
						return (i >= 0 && v[(usize)i].t == 5) ? links[(usize)(v[(usize)i].premier + 2 * k + 1)] : -1;
					}

					int32 Get(int32 i, const char *key) const {
						for (int32 k = 0; k < Nb(i); ++k)
							if (Equal(Txt(Key(i, k)), key))
								return ValK(i, k);
						return -1;
					}

					void Vec3(int32 i, float32 *o) const {
						for (int32 k = 0; k < 3; ++k)
							o[k] = (float32)Num(Elem(i, k), o[k]);
					}
			};

			// =====================================================================
			//  REGEX : ^ $ | ( ) . [..] \d, sans quantificateur, recherche
			// =====================================================================
			struct RNode {
					int32 t = 0; // 0 car, 1 point, 2 classe, 3 chiffre, 4 debut, 5 fin, 6 groupe
					char ch = 0;
					uint8 cl[32] = {0}; // classe : 256 bits
					int32 alt = -1;		// groupe : l'alternative
			};

			struct Regex {
					NkVector<RNode> n;
					NkVector<NkVector<int32>> seqs; // une sequence = des noeuds
					NkVector<NkVector<int32>> alts; // une alternative = des sequences
					int32 root = -1;
					const char *p = nullptr;
					const char *text = nullptr;
					int32 lg = 0;

					int32 Alt() {
						NkVector<int32> a;
						a.PushBack(Seq());
						while (*p == '|') {
							++p;
							a.PushBack(Seq());
						}
						alts.PushBack(a);
						return (int32)alts.Size() - 1;
					}

					int32 Seq() {
						NkVector<int32> s;
						while (*p && *p != '|' && *p != ')') {
							RNode r;
							const char x = *p++;
							if (x == '(') {
								r.t = 6;
								r.alt = Alt();
								if (*p == ')')
									++p;
							} else if (x == '.')
								r.t = 1;
							else if (x == '^')
								r.t = 4;
							else if (x == '$')
								r.t = 5;
							else if (x == '\\' && *p) {
								const char e = *p++;
								if (e == 'd')
									r.t = 3;
								else {
									r.t = 0;
									r.ch = e;
								}
							} else if (x == '[') {
								r.t = 2;
								while (*p && *p != ']') {
									const uint8 a = (uint8)*p++;
									uint8 b = a;
									if (*p == '-' && p[1] && p[1] != ']') {
										b = (uint8)p[1];
										p += 2;
									}
									for (int32 k = a; k <= b; ++k)
										r.cl[k >> 3] |= (uint8)(1u << (k & 7));
								}
								if (*p == ']')
									++p;
							} else {
								r.t = 0;
								r.ch = x;
							}
							n.PushBack(r);
							s.PushBack((int32)n.Size() - 1);
						}
						seqs.PushBack(s);
						return (int32)seqs.Size() - 1;
					}

					void Compiler(const char *pattern) {
						p = pattern;
						root = Alt();
					}

					struct Suffix {
							int32 seq, idx;
							const Suffix *after;
					};

					bool Seq(int32 s, int32 idx, int32 pos, const Suffix *k) const {
						const NkVector<int32> &S = seqs[(usize)s];
						if (idx >= (int32)S.Size())
							return k ? Seq(k->seq, k->idx, pos, k->after) : true;
						const RNode &r = n[(usize)S[(usize)idx]];
						switch (r.t) {
							case 4:
								return pos == 0 && Seq(s, idx + 1, pos, k);
							case 5:
								return pos == lg && Seq(s, idx + 1, pos, k);
							case 6: {
								const Suffix c{s, idx + 1, k};
								const NkVector<int32> &A = alts[(usize)r.alt];
								for (usize a = 0; a < A.Size(); ++a)
									if (Seq(A[a], 0, pos, &c))
										return true;
								return false;
							}
							default: {
								if (pos >= lg)
									return false;
								const uint8 x = (uint8)text[pos];
								bool ok = false;
								if (r.t == 0)
									ok = x == (uint8)r.ch;
								else if (r.t == 1)
									ok = true;
								else if (r.t == 3)
									ok = x >= '0' && x <= '9';
								else
									ok = (r.cl[x >> 3] >> (x & 7)) & 1u;
								return ok && Seq(s, idx + 1, pos + 1, k);
							}
						}
					}

					bool Cherche(const char *t) {
						text = t;
						lg = 0;
						while (t[lg])
							++lg;
						const NkVector<int32> &A = alts[(usize)root];
						for (int32 d = 0; d <= lg; ++d)
							for (usize a = 0; a < A.Size(); ++a)
								if (Seq(A[a], 0, d, nullptr))
									return true;
						return false;
					}
			};

			// la classe de carte procedurale d'une matiere nommee de l'archviz
			int32 ClasseDe(const char *name, float32 &tile) {
				struct C {
						const char *word;
						int32 classe;
				};

				static const C k[] = {{"enduit", NK_MaterialClass_Plaster},
									  {"laque", NK_MaterialClass_Paint},
									  {"peinture", NK_MaterialClass_Paint},
									  {"beton", NK_MaterialClass_Concrete},
									  {"mortier", NK_MaterialClass_Concrete},
									  {"pierre", NK_MaterialClass_Stone},
									  {"brique", NK_MaterialClass_Stone},
									  {"parquet", NK_MaterialClass_Wood},
									  {"bois", NK_MaterialClass_Wood},
									  {"carrelage", NK_MaterialClass_Tiles},
									  {"carreau", NK_MaterialClass_Tiles},
									  {"ceramique", NK_MaterialClass_Ceramic},
									  {"marbre", NK_MaterialClass_Ceramic},
									  {"quartz", NK_MaterialClass_Ceramic},
									  {"metal", NK_MaterialClass_Metal},
									  {"laiton", NK_MaterialClass_Metal},
									  {"plante", NK_MaterialClass_Foliage},
									  {"gazon", NK_MaterialClass_Grass},
									  {"terre_vegetale", NK_MaterialClass_Grass},
									  {"cuir", NK_MaterialClass_Leather},
									  // (10/11/2026, pour le film de l'archviz) les ETOFFES et les PLACAGES ont
									  // leurs classes : velours AVANT textile (« textile_velours_vert » contient
									  // les deux) ; toile, laine, voilage, abat-jour : la trame ; placage : le fil
									  // continu des grands panneaux (le bois, lui, reste en lames)
									  {"velours", NK_MaterialClass_Velvet},
									  {"textile", NK_MaterialClass_Fabric},
									  {"tissu", NK_MaterialClass_Fabric},
									  {"laine", NK_MaterialClass_Fabric},
									  {"voilage", NK_MaterialClass_Fabric},
									  {"abat_jour", NK_MaterialClass_Fabric},
									  {"placage", NK_MaterialClass_Veneer},
									  {"terre_cuite", NK_MaterialClass_Stone}};
				for (usize i = 0; i < sizeof(k) / sizeof(k[0]); ++i)
					if (Contains(name, k[i].word)) {
						tile = NkMatiereDe(k[i].classe).tileM;
						return k[i].classe;
					}
				tile = 1.f;
				return -1;
			}

			struct Doc {
					char scene[96];
					char doc[96];
			};

			struct Piece {
					char file[520];
					float32 o[3];
					char doc[96];
					// (10/11/2026) LA ROTATION de la partie (`rotation rx ry rz`, degres) : R = Rz Ry Rx, autour
					// de l'origine de la piece, puis la translation `origine` -- la convention de l'atelier
					// (HostSetNodeEuler, Z*Y*X ; l'export d'essai_rotation : y 90 donne x' = z, z' = -x)
					float32 R[9];
					bool rotated;
			};
		} // namespace

		// =====================================================================
		//  (10/11/2026) L'ATTRIBUTION DES MATIERES, partagee par le traceur et le temps reel
		//  (le code est celui de NkScArchvizCharger, deplace ici tel quel)
		// =====================================================================
		struct NkScAttribution::Internal {
				Json jm;
				int32 jpieces = -1;

				struct Rule {
						Regex doc, piece;
						int32 mat;
				};

				NkVector<Rule> rules;
				NkVector<Doc> docs;
		};

		NkScAttribution::~NkScAttribution() {
			Close();
		}

		void NkScAttribution::Close() {
			if (mI) {
				mI->~Internal();
				memory::NkFree(mI);
				mI = nullptr;
			}
			mats.Clear();
			nBib = byName = byRule = parMtl = 0;
			jsonLu = false;
		}

		bool NkScAttribution::Open(const char *assembly, const char *matieres) {
			Close();
			void *place = memory::NkAlloc((nk_size)sizeof(Internal));
			if (!place)
				return false;
			mI = new (place) Internal();
			// ── les documents : `scene X` de <dossier>/<document>.nkscene ──────
			char folder[520];
			Copy(folder, 520, assembly ? assembly : "");
			{
				int32 n = 0, der = -1;
				while (folder[n]) {
					if (folder[n] == '/' || folder[n] == '\\')
						der = n;
					++n;
				}
				if (der >= 0)
					folder[der] = 0;
				else
					Copy(folder, 520, ".");
			}
			{
				const NkVector<NkString> fs = NkDirectory::GetFiles(folder, "*.nkscene");
				for (usize i = 0; i < fs.Size(); ++i) {
					const char *path = fs[i].CStr();
					char fullPath[600];
					// GetFiles peut rendre un nom seul ou un chemin : on accepte les deux
					if (Contains(path, "/") || Contains(path, "\\"))
						Copy(fullPath, 600, path);
					else
						NkSnprintf(fullPath, sizeof(fullPath), "%s/%s", folder, path);
					const NkString t = NkFile::ReadAllText(fullPath);
					const char *c = t.CStr();
					char l[512], word[64];
					for (int32 k = 0; k < 12 && c && *c; ++k) {
						c = Line(c, l, 512);
						const char *q = Word(l, word, 64);
						if (Equal(word, "scene")) {
							Doc d;
							(void)Word(q, d.scene, 96);
							// le document : le nom du fichier sans dossier ni extension
							const char *b = fullPath;
							for (const char *x = fullPath; *x; ++x)
								if (*x == '/' || *x == '\\')
									b = x + 1;
							int32 n = 0;
							while (b[n] && !(b[n] == '.' && Equal(b + n, ".nkscene")))
								++n;
							Copy(d.doc, 96, b, n);
							mI->docs.PushBack(d);
							break;
						}
					}
				}
			}
			// ── les matieres ───────────────────────────────────────────────────
			Json &jm = mI->jm;
			const NkString tm = NkFile::ReadAllText(matieres ? matieres : "");
			const int32 rm = tm.Empty() ? -1 : jm.Read(tm.CStr());
			const int32 bib = jm.Get(rm, "bibliotheque"), jregles = jm.Get(rm, "regles");
			mI->jpieces = jm.Get(rm, "pieces");
			for (int32 k = 0; k < jm.Nb(bib); ++k) {
				NkScMateriau m;
				Copy(m.name, 48, jm.Txt(jm.Key(bib, k)));
				const int32 v = jm.ValK(bib, k);
				jm.Vec3(jm.Get(v, "couleur"), m.color);
				m.rugosite = (float32)jm.Num(jm.Get(v, "rugosite"), 0.8);
				m.metal = (float32)jm.Num(jm.Get(v, "metal"), 0.0);
				m.transmission = (float32)jm.Num(jm.Get(v, "transmission"), 0.0);
				// (02/12/2026) l'indice du dielectrique : « ior » (l'eau 1,333) ; absent : 0, le verre (1,5)
				m.indice = (float32)jm.Num(jm.Get(v, "ior"), 0.0);
				// (05/12/2026) la VITRE MINCE a faces paralleles : « vitre_mince » (1) ; absente : 0, rien ne change
				m.vitreMince = (float32)jm.Num(jm.Get(v, "vitre_mince"), 0.0);
				// (03/12/2026) l'absorption en volume : « absorption » [r, g, b] en 1/m (l'eau : 0,30 0,050
				// 0,010) ; absente : 0, rien ne change. Une valeur negative compte pour 0.
				jm.Vec3(jm.Get(v, "absorption"), m.absorption);
				for (int32 a = 0; a < 3; ++a)
					m.absorption[a] = m.absorption[a] > 0.f ? m.absorption[a] : 0.f;
				m.emission = (float32)jm.Num(jm.Get(v, "emission"), 0.0);
				m.classe = (m.transmission > 0.5f || m.emission > 0.f) ? -1 : ClasseDe(m.name, m.tile);
				// (10/11) le LUSTRE des fibres : le velours le porte pleinement (reflet rasant serre), une
				// toile un peu ; « lustre » dans la bibliotheque l'emporte s'il est ecrit
				if (m.classe == NK_MaterialClass_Velvet) {
					m.lustre = 1.f;
					m.lustreRug = 0.3f;
				} else if (m.classe == NK_MaterialClass_Fabric) {
					m.lustre = 0.35f;
					m.lustreRug = 0.5f;
				}
				m.lustre = (float32)jm.Num(jm.Get(v, "lustre"), (float64)m.lustre);
				// (02/12/2026) la FEUILLE MINCE d'une matiere de la bibliotheque (toile de parasol) : « translucide »
				// (0 a 1, la part transmise en diffus vers l'autre face) ; absente : la valeur d'avant (0 : rien ne
				// change)
				m.translucide = (float32)jm.Num(jm.Get(v, "translucide"), (float64)m.translucide);
				// (10/11) la peinture de carrosserie (agent vehicules : « vernis », « paillettes » ; la
				// rugosite du vernis, la densite ou la taille des paillettes s'il les ecrit) : les
				// parametres du type NK_MaterialType_Car_Paint (NkPeintureCarrosserie.h). Densite par defaut 1 : les
				// paillettes les plus fines (0,5 mm).
				m.vernis = (float32)jm.Num(jm.Get(v, "vernis"), 0.0);
				m.vernisRug = (float32)jm.Num(jm.Get(v, "vernis_rugosite"), 0.03);
				m.paillettes = (float32)jm.Num(jm.Get(v, "paillettes"), 0.0);
				m.paillettesDensite = (float32)jm.Num(jm.Get(v, "paillettes_densite"), 1.0);
				if (jm.Get(v, "paillettes_taille_mm") >= 0)
					m.paillettesDensite =
						NkCpDensityFromSize((float32)(jm.Num(jm.Get(v, "paillettes_taille_mm"), 0.5) * 1e-3));
				m.vernis = m.vernis < 0.f ? 0.f : (m.vernis > 1.f ? 1.f : m.vernis);
				m.paillettes = m.paillettes < 0.f ? 0.f : (m.paillettes > 1.f ? 1.f : m.paillettes);
				m.paillettesDensite =
					m.paillettesDensite < 0.f ? 0.f : (m.paillettesDensite > 1.f ? 1.f : m.paillettesDensite);
				// (13/11) la PHOTO CC0 de la matiere (« source/nom » sous la racine des textures : NkMatieresPhoto)
				if (jm.Get(v, "texture") >= 0)
					Copy(m.texture, 64, jm.Txt(jm.Get(v, "texture")));
				m.scaleTexture = (float32)jm.Num(jm.Get(v, "texture_echelle"), 0.0);
				m.textureContraste = (float32)jm.Num(jm.Get(v, "texture_contraste"), 1.0);
				mats.PushBack(m);
			}
			nBib = (int32)mats.Size();
			// regles compilees une fois
			mI->rules.Resize((usize)jm.Nb(jregles));
			for (int32 k = 0; k < jm.Nb(jregles); ++k) {
				const int32 r = jm.Elem(jregles, k);
				mI->rules[(usize)k].doc.Compiler(jm.Txt(jm.Elem(r, 0)));
				mI->rules[(usize)k].piece.Compiler(jm.Txt(jm.Elem(r, 1)));
				mI->rules[(usize)k].mat = -1;
				const char *nm = jm.Txt(jm.Elem(r, 2));
				for (int32 i = 0; i < nBib; ++i)
					if (Equal(mats[(usize)i].name, nm)) {
						mI->rules[(usize)k].mat = i;
						break;
					}
			}
			jsonLu = rm >= 0 && jm.ok;
			return rm >= 0 || !mI->docs.Empty();
		}

		void NkScAttribution::Document(const char *scene, char *doc, int32 cap) const {
			if (cap <= 0)
				return;
			// `doc` entre avec le document courant de la piece (vide au debut) : un objet inconnu le garde
			// (la regle de NkScArchvizCharger depuis le 09/11)
			if (mI)
				for (usize d = 0; d < mI->docs.Size(); ++d)
					if (Equal(mI->docs[d].scene, scene))
						Copy(doc, cap, mI->docs[d].doc);
			if (!doc[0])
				Copy(doc, cap, scene);
		}

		int32 NkScAttribution::Index(const char *name) const {
			for (int32 i = 0; i < nBib; ++i)
				if (Equal(mats[(usize)i].name, name))
					return i;
			return -1;
		}

		int32 NkScAttribution::Fallback(const float32 *kd) {
			// matieres de repli (teinte du .mtl), une par teinte
			for (usize i = (usize)nBib; i < mats.Size(); ++i)
				if (mats[i].color[0] == kd[0] && mats[i].color[1] == kd[1] && mats[i].color[2] == kd[2])
					return (int32)i;
			NkScMateriau m;
			NkSnprintf(m.name, sizeof(m.name), "repli_%d", (int)(mats.Size() - (usize)nBib));
			m.color[0] = kd[0];
			m.color[1] = kd[1];
			m.color[2] = kd[2];
			m.classe = NK_MaterialClass_Plaster;
			m.tile = NkMatiereDe(NK_MaterialClass_Plaster).tileM;
			mats.PushBack(m);
			return (int32)mats.Size() - 1;
		}

		int32 NkScAttribution::Matiere(const char *doc, const char *piece, const float32 *kd) {
			if (mI) {
				Json &jm = mI->jm;
				const int32 dp = jm.Get(mI->jpieces, doc);
				if (dp >= 0) {
					const int32 v = jm.Get(dp, piece);
					if (v >= 0) {
						const int32 i = Index(jm.Txt(v));
						if (i >= 0) {
							++byName;
							return i;
						}
					}
				}
				for (usize k = 0; k < mI->rules.Size(); ++k)
					if (mI->rules[k].mat >= 0 && mI->rules[k].doc.Cherche(doc) && mI->rules[k].piece.Cherche(piece)) {
						++byRule;
						return mI->rules[k].mat;
					}
			}
			++parMtl;
			return Fallback(kd);
		}

		void NkScCielDegrade(const NkScArchviz &s, float32 dx, float32 dy, float32 dz, float32 rgb[3]) {
			(void)dx;
			(void)dz;
			// sous l'horizon : la teinte d'horizon (le terrain cache ces directions dans la maison)
			if (dy < 0.f) {
				for (int32 q = 0; q < 3; ++q)
					rgb[q] = s.cielHorizon[q];
				return;
			}
			const float32 k = math::NkSqrt(dy > 0.f ? dy : 0.f);
			for (int32 q = 0; q < 3; ++q)
				rgb[q] = s.cielHorizon[q] * (1.f - k) + s.cielZenith[q] * k;
		}

		// (03/12/2026) LE TYPE DE CIEL : les formules de l'IES (voir NkSceneArchviz.h), une seule
		// ecriture, lue par la description (le soleil), le ciel physique du moteur (NkRrCielPhysique : traceur et temps
		// reel) et NKCraft (la couche de nuages et la douceur des ombres du temps reel).
		int32 NkScSkyTypeRead(const char *word) {
			if (!word || !*word)
				return kNkScCielClair;
			if (Commence(word, "voil") || Commence(word, "partiel") || Commence(word, "intermediaire"))
				return kNkScCielVoile;
			if (Commence(word, "couvert"))
				return kNkScCielCouvert;
			return kNkScCielClair;
		}

		const char *NkScSkyTypeName(int32 type) {
			return type == kNkScCielVoile ? "voile" : type == kNkScCielCouvert ? "couvert" : "clair";
		}

		float32 NkScCielTypeEkh(int32 type, float32 sinH) {
			const float32 s = sinH > 0.f ? sinH : 0.f;
			if (type == kNkScCielVoile)
				return 0.3f + 45.0f * s;
			if (type == kNkScCielCouvert)
				return 0.3f + 21.0f * s;
			return 0.8f + 15.5f * math::NkSqrt(s);
		}

		float32 NkScCielTypeSoleil(int32 type, float32 sinH) {
			if (type == kNkScCielCouvert)
				return 0.f;
			if (type != kNkScCielVoile)
				return 1.f; // le ciel clair : exactement 1 (au bit)
			// la masse d'air m = 1 / sin h (2 deg au moins, comme le ciel physique) ; c clair 0,21, voile 0,80 (IES)
			static const bool mutation = env::GetEnvVar("NK_CIEL_TYPE_MUTATION") != nullptr;
			const float32 s = sinH > 0.0349f ? sinH : 0.0349f;
			const float32 cVoile = mutation ? 0.21f : 0.80f;
			return (float32)math::NkExp(-(cVoile - 0.21f) / s);
		}

		float32 NkScSkyTypeCosHalfAngle(int32 type) {
			if (type == kNkScCielVoile)
				return math::NkCos(2.5f * 0.017453292519943295f);
			return 0.99998918f; // 0,2665 deg : la valeur d'avant des deux traceurs
		}

		float32 NkScSkyTypeCoverage(int32 type) {
			return type == kNkScCielVoile ? 0.5f : type == kNkScCielCouvert ? 1.f : 0.f;
		}

		float32 NkScCielTypeCouvertPart(int32 type) {
			return type == kNkScCielVoile ? 0.5f : type == kNkScCielCouvert ? 1.f : 0.f;
		}

		int32 NkScCielTypeBanc() {
			// les attendus, calcules a la main AVANT d'apres les formules de l'IES (h = 58 deg, sin h = 0,84805) :
			// E_kh clair 0,8 + 15,5 x 0,92090 = 15,074 ; voile 0,3 + 45 x 0,84805 = 38,462 ; couvert 0,3 + 21 x 0,84805
			// = 18,109 klux ; soleil voile exp(-0,59 / 0,84805) = 0,49870 ; clair 1, couvert 0 ; demi-angle voile 2,5
			// deg : cos 0,999048 ; lecture des mots
			int32 ko = 0;
			auto nearby = [](float32 a, float32 b, float32 tol) {
				const float32 d = a - b;
				return (d < 0.f ? -d : d) <= tol;
			};
			const float32 s = 0.84805f;

			struct TestCase {
					const char *name;
					float32 lu, expected, tol;
			};

			const TestCase cas[] = {
				{"E_kh clair", NkScCielTypeEkh(kNkScCielClair, s), 15.074f, 0.01f},
				{"E_kh voile", NkScCielTypeEkh(kNkScCielVoile, s), 38.462f, 0.01f},
				{"E_kh couvert", NkScCielTypeEkh(kNkScCielCouvert, s), 18.109f, 0.01f},
				{"soleil clair", NkScCielTypeSoleil(kNkScCielClair, s), 1.f, 0.f},
				{"soleil voile", NkScCielTypeSoleil(kNkScCielVoile, s), 0.4987f, 0.001f},
				{"soleil couvert", NkScCielTypeSoleil(kNkScCielCouvert, s), 0.f, 0.f},
				{"cos demi-angle clair", NkScSkyTypeCosHalfAngle(kNkScCielClair), 0.99998918f, 0.f},
				{"cos demi-angle voile", NkScSkyTypeCosHalfAngle(kNkScCielVoile), 0.999048f, 0.000002f},
				{"lire clair", (float32)NkScSkyTypeRead("clair"), 0.f, 0.f},
				{"lire nuit", (float32)NkScSkyTypeRead("nuit"), 0.f, 0.f},
				{"lire voile", (float32)NkScSkyTypeRead("voile"), 1.f, 0.f},
				{"lire voil\xC3\xA9", (float32)NkScSkyTypeRead("voil\xC3\xA9"), 1.f, 0.f},
				{"lire couvert", (float32)NkScSkyTypeRead("couvert"), 2.f, 0.f},
			};
			for (const TestCase &c : cas) {
				const bool ok = nearby(c.lu, c.expected, c.tol);
				if (!ok)
					++ko;
				NkPrintfOutput("[ciel-type-banc] %-22s lu %.6f attendu %.6f : %s\n", c.name, (double)c.lu,
							   (double)c.expected, ok ? "VERT" : "ROUGE");
			}
			NkPrintfOutput("[ciel-type-banc] %d echec(s) sur %d\n", (int)ko, (int)(sizeof(cas) / sizeof(cas[0])));
			return ko;
		}

		void NkScRotationEuler(const float32 deg[3], float32 R[9]) {
			const float32 k = 0.017453292519943295f;
			const float32 cx = math::NkCos(deg[0] * k), sx = math::NkSin(deg[0] * k);
			const float32 cy = math::NkCos(deg[1] * k), sy = math::NkSin(deg[1] * k);
			const float32 cz = math::NkCos(deg[2] * k), sz = math::NkSin(deg[2] * k);
			// Rz Ry Rx (lignes)
			R[0] = cz * cy;
			R[1] = cz * sy * sx - sz * cx;
			R[2] = cz * sy * cx + sz * sx;
			R[3] = sz * cy;
			R[4] = sz * sy * sx + cz * cx;
			R[5] = sz * sy * cx - cz * sx;
			R[6] = -sy;
			R[7] = cy * sx;
			R[8] = cy * cx;
			const char *mu = env::GetEnvVar("NK_ROTATION_MUTATION");
			if (mu && mu[0] == '1') {
				// contre-epreuve : la transposee (la rotation inverse)
				float32 t;
				t = R[1];
				R[1] = R[3];
				R[3] = t;
				t = R[2];
				R[2] = R[6];
				R[6] = t;
				t = R[5];
				R[5] = R[7];
				R[7] = t;
			}
		}

		bool NkScRegexCherche(const char *pattern, const char *text) {
			Regex r;
			r.Compiler(pattern);
			return r.Cherche(text);
		}

		int32 NkScArchvizBanc() {
			struct TestCase {
					const char *m, *t;
					bool expected;
			};

			static const TestCase k[] = {
				{"(cadre|meneau|dormant|chassis)", "sam_dormant_bas", true},
				{"^(v2_rdc_e_menuiseries|e3_etage_d_vitrages)$", "v2_rdc_e_menuiseries", true},
				{"^(v2_rdc_e_menuiseries|e3_etage_d_vitrages)$", "v2_rdc_e_menuiseries_x", false},
				{"(^v_|vitre|_vitre$)", "v_salon", true},
				{"(^v_|vitre|_vitre$)", "salon_v_", false},
				{"(lum$|lampe$)", "plafonnier_lum", true},
				{"(lum$|lampe$)", "lumiere", false},
				{"marche_\\d\\d$", "marche_07", true},
				{"marche_\\d\\d$", "marche_7", false},
				{"^(v2_rdc_[abcd]|e4_toit_e)", "v2_rdc_c_cloisons", true},
				{"^(v2_rdc_[abcd]|e4_toit_e)", "v2_rdc_e_menuiseries", false},
				{".", "x", true},
				{"(_pot$)", "sej_plante_pot", true},
			};
			int32 failures = 0;
			for (usize i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
				const bool r = NkScRegexCherche(k[i].m, k[i].t);
				if (r != k[i].expected) {
					++failures;
					NkPrintfOutput("[scene] BANC regex ROUGE : '%s' dans '%s' -> %d (attendu %d)\n", k[i].m, k[i].t,
								   (int)r, (int)k[i].expected);
				}
			}
			Json j;
			const int32 r = j.Read("{\"a\": [1, 2.5e1, -3], \"b\": {\"c\": \"x\\\\dy\"}, \"d\": true, \"e\": null}");
			if (!j.ok || j.Num(j.Elem(j.Get(r, "a"), 1)) != 25.0 || !Equal(j.Txt(j.Get(j.Get(r, "b"), "c")), "x\\dy") ||
				j.Num(j.Get(r, "d")) != 1.0 || j.Nb(j.Get(r, "a")) != 3) {
				++failures;
				NkPrintfOutput("[scene] BANC json ROUGE\n");
			}
			NkPrintfOutput("[scene] BANC regex + json : %d echec(s) sur %d cas\n", (int)failures,
						   (int)(sizeof(k) / sizeof(k[0]) + 1));
			// (03/12/2026) les formules du type de ciel (IES), dans le meme banc (NK_REALISTE=banc_traceur)
			failures += NkScCielTypeBanc();
			return failures;
		}

		// (20/11/2026) LES PIECES SOMBRES posees (NkScDarkRooms) : les noms a la suite, chacun termine par 0
		namespace {
			char gDarkRooms[4096] = {0};
			int32 gDarkRoomsN = 0;

			bool PieceSombre(const char *piece) {
				if (!piece || !piece[0])
					return false;
				const char *p = gDarkRooms;
				for (int32 i = 0; i < gDarkRoomsN; ++i) {
					if (Equal(p, piece))
						return true;
					while (*p)
						++p;
					++p;
				}
				return false;
			}
		} // namespace

		void NkScDarkRooms(const char *text) {
			gDarkRoomsN = 0;
			gDarkRooms[0] = 0;
			if (!text || env::GetEnvVar("NK_PIECES_SOMBRES_MUTATION"))
				return;
			usize w = 0;
			const char *q = text;
			while (*q) {
				const char *d = q;
				while (*q && *q != '\n' && *q != '\r')
					++q;
				const char *f = d;
				while (f < q && *f != '#')
					++f;
				while (d < f && (*d == ' ' || *d == '\t'))
					++d;
				while (f > d && (f[-1] == ' ' || f[-1] == '\t'))
					--f;
				if (f > d && w + (usize)(f - d) + 1u < sizeof(gDarkRooms)) {
					for (const char *c = d; c < f; ++c)
						gDarkRooms[w++] = *c;
					gDarkRooms[w++] = 0;
					++gDarkRoomsN;
				}
				while (*q == '\n' || *q == '\r')
					++q;
			}
		}

		int32 NkScDarkRoomCount() {
			return gDarkRoomsN;
		}

		bool NkScArchvizCharger(NkScArchviz &s, const char *assembly, const char *matieres, const char *lumieres,
								const char *ambiance, float32 terrain) {
			// ── l'assemblage : pieces, origines ───────────────────────────────
			// (le dossier de l'assemblage, ou vivent les documents, est lu par NkScAttribution::Ouvrir)
			NkVector<Piece> pieces;
			{
				const NkString t = NkFile::ReadAllText(assembly);
				if (t.Empty())
					return false;
				const char *c = t.CStr();
				char l[1024], word[128];
				while (*c) {
					c = Line(c, l, 1024);
					const char *q = Word(l, word, 128);
					if (!Equal(word, "partie") || !Contains(q, "forme maillage"))
						continue;
					const char *f = q;
					while (*f && !Commence(f, "fichier "))
						++f;
					if (!*f)
						continue;
					Piece p;
					(void)Word(f + 8, p.file, 520);
					p.o[0] = p.o[1] = p.o[2] = 0.f;
					p.doc[0] = 0;
					const char *o = f;
					while (*o && !Commence(o, "origine "))
						++o;
					if (*o) {
						o += 8;
						o = Real32(o, p.o[0]);
						o = Real32(o, p.o[1]);
						(void)Real32(o, p.o[2]);
					}
					// (10/11) la rotation de la partie (ignoree jusqu'ici : l'archviz tournait ses motos a
					// la main avant l'export)
					{
						float32 deg[3] = {0.f, 0.f, 0.f};
						const char *r = f;
						while (*r && !Commence(r, "rotation "))
							++r;
						if (*r) {
							r += 9;
							r = Real32(r, deg[0]);
							r = Real32(r, deg[1]);
							(void)Real32(r, deg[2]);
						}
						NkScRotationEuler(deg, p.R);
						p.rotated = deg[0] != 0.f || deg[1] != 0.f || deg[2] != 0.f;
					}
					int32 n = 0;
					while (p.file[n])
						++n;
					if (n > 6 && Equal(p.file + n - 6, ".nkgeo")) {
						p.file[n - 5] = 'o';
						p.file[n - 4] = 'b';
						p.file[n - 3] = 'j';
						p.file[n - 2] = 0;
					}
					pieces.PushBack(p);
				}
			}
			// ── les documents et les matieres : L'ATTRIBUTION partagee avec le temps reel (10/11) ──
			NkScAttribution at;
			(void)at.Open(assembly, matieres);
			auto matDe = [&](const char *doc, const char *piece, const float32 *kd) -> int32 {
				const int32 m = at.Matiere(doc, piece, kd);
				// la piece attribuee, une fois par (document, groupe, matiere) : le banc des matieres exactes
				bool vu = false;
				for (usize k = s.attribues.Size(); k > 0 && !vu; --k) {
					const NkScAssigned &x = s.attribues[k - 1];
					vu = x.mat == m && Equal(x.doc, doc) && Equal(x.piece, piece);
				}
				if (!vu) {
					NkScAssigned x;
					Copy(x.doc, 96, doc);
					Copy(x.piece, 128, piece);
					x.mat = m;
					s.attribues.PushBack(x);
				}
				return m;
			};

			// (11/11/2026, nkcraft-arbres) LA MATIERE A CARTE : la matiere attribuee (bibliotheque, regle ou
			// teinte du .mtl) copiee avec la carte de l'objet, son masque et sa translucidite -- une copie par
			// (matiere, carte, masque, translucide), ajoutee a la bibliotheque de la scene.
			struct Variant {
					int32 base, idx;
					char map[260];
					float32 mask, trans;
			};

			NkVector<Variant> variants;
			auto variant = [&](int32 base, const char *map, float32 mask, float32 trans) -> int32 {
				if (base < 0 || (usize)base >= at.mats.Size())
					return base;
				for (usize k = 0; k < variants.Size(); ++k)
					if (variants[k].base == base && Equal(variants[k].map, map) && variants[k].mask == mask &&
						variants[k].trans == trans)
						return variants[k].idx;
				NkScMateriau m = at.mats[(usize)base];
				Copy(m.map, 260, map);
				m.mask = mask;
				m.translucide = trans;
				at.mats.PushBack(m);
				Variant w;
				w.base = base;
				w.idx = (int32)at.mats.Size() - 1;
				Copy(w.map, 260, map);
				w.mask = mask;
				w.trans = trans;
				variants.PushBack(w);
				return w.idx;
			};
			// ── la geometrie, piece par piece ─────────────────────────────────
			int32 triangles = 0;
			for (usize ip = 0; ip < pieces.Size(); ++ip) {
				Piece &pc = pieces[ip];
				const NkString t = NkFile::ReadAllText(pc.file);
				if (t.Empty()) {
					NkPrintfOutput("[scene] piece illisible : %s\n", pc.file);
					continue;
				}

				// le .mtl (teintes de repli ; (11/11) et les cartes d'objet : map_Kd, map_d, nk_translucide)
				struct Kd {
						char name[96];
						float32 c[3];
						char map[260];
						float32 mask;
						float32 trans;
				};

				NkVector<Kd> kds;
				{
					char cm[520];
					Copy(cm, 520, pc.file);
					int32 n = 0;
					while (cm[n])
						++n;
					if (n > 4) {
						cm[n - 3] = 'm';
						cm[n - 2] = 't';
						cm[n - 1] = 'l';
					}
					const NkString tt = NkFile::ReadAllText(cm);
					const char *c = tt.CStr();
					char l[512], word[96];
					while (c && *c) {
						c = Line(c, l, 512);
						const char *q = Word(l, word, 96);
						if (Equal(word, "newmtl")) {
							Kd k;
							(void)Word(q, k.name, 96);
							k.c[0] = k.c[1] = k.c[2] = 0.8f;
							k.map[0] = 0;
							k.mask = 0.f;
							k.trans = 0.f;
							kds.PushBack(k);
						} else if (Equal(word, "Kd") && !kds.Empty()) {
							Kd &k = kds[kds.Size() - 1];
							q = Real32(q, k.c[0]);
							q = Real32(q, k.c[1]);
							(void)Real32(q, k.c[2]);
						} else if (Equal(word, "map_Kd") && !kds.Empty()) {
							// (11/11/2026) LA CARTE DE L'OBJET : le reste de la ligne ; relative, elle se lit a cote du
							// .mtl
							Kd &k = kds[kds.Size() - 1];
							q = Whites(q);
							char ch[260];
							int32 n2 = 0;
							while (q[n2] && q[n2] != '\r' && q[n2] != '\n' && n2 < 259) {
								ch[n2] = q[n2];
								++n2;
							}
							while (n2 > 0 && (ch[n2 - 1] == ' ' || ch[n2 - 1] == '\t'))
								--n2;
							ch[n2] = 0;
							const bool absoluteValue = ch[0] == '/' || ch[0] == '\\' || (ch[0] && ch[1] == ':');
							if (absoluteValue)
								Copy(k.map, 260, ch);
							else {
								char folder[520];
								Copy(folder, 520, cm);
								int32 end = -1;
								for (int32 i = 0; folder[i]; ++i)
									if (folder[i] == '/' || folder[i] == '\\')
										end = i;
								folder[end >= 0 ? end : 0] = 0;
								NkSnprintf(k.map, 260, "%s%s%s", folder, folder[0] ? "/" : "", ch);
							}
						} else if (Equal(word, "map_d") && !kds.Empty()) {
							kds[kds.Size() - 1].mask = 0.5f; // le detourage : l'alpha de la carte, coupe a mi-hauteur
						} else if (Equal(word, "nk_translucide") && !kds.Empty()) {
							(void)Real32(q, kds[kds.Size() - 1].trans);
						}
					}
				}
				NkVector<float32> V, VN, VT;
				const char *c = t.CStr();
				char l[1024], word[128], group[128] = {0}, mtl[96] = {0};
				float32 kd[3] = {0.8f, 0.8f, 0.8f};
				int32 mat = -1;
				int32 ikd = -1; // (11/11) l'entree du .mtl courante (sa carte d'objet)
				while (*c) {
					c = Line(c, l, 1024);
					const char *q = Word(l, word, 128);
					if (Equal(word, "vt")) {
						// (11/11/2026) UV du maillage : l'OBJ les ecrit v = 0 en BAS ; la scene les garde v = 0 en HAUT
						float32 u = 0.f, v = 0.f;
						q = Real32(q, u);
						(void)Real32(q, v);
						VT.PushBack(u);
						VT.PushBack(1.f - v);
					} else if (Equal(word, "o")) {
						char sc[96];
						(void)Word(q, sc, 96);
						at.Document(sc, pc.doc, 96);
					} else if (Equal(word, "v") || Equal(word, "vn")) {
						float32 x, y, z;
						q = Real32(q, x);
						q = Real32(q, y);
						(void)Real32(q, z);
						if (pc.rotated) {
							const float32 *R = pc.R;
							const float32 rx = R[0] * x + R[1] * y + R[2] * z, ry = R[3] * x + R[4] * y + R[5] * z,
										  rz = R[6] * x + R[7] * y + R[8] * z;
							x = rx;
							y = ry;
							z = rz;
						}
						if (word[1] == 'n') {
							VN.PushBack(x);
							VN.PushBack(y);
							VN.PushBack(z);
						} else {
							V.PushBack(x + pc.o[0]);
							V.PushBack(y + pc.o[1]);
							V.PushBack(z + pc.o[2]);
						}
					} else if (Equal(word, "g")) {
						(void)Word(q, group, 128);
						mat = -1;
					} else if (Equal(word, "usemtl")) {
						(void)Word(q, mtl, 96);
						ikd = -1;
						for (usize k = 0; k < kds.Size(); ++k)
							if (Equal(kds[k].name, mtl)) {
								kd[0] = kds[k].c[0];
								kd[1] = kds[k].c[1];
								kd[2] = kds[k].c[2];
								ikd = (int32)k;
							}
						mat = -1;
					} else if (Equal(word, "f")) {
						if (mat < 0) {
							mat = matDe(pc.doc, group, kd);
							// (11/11/2026) une entree du .mtl a carte : la matiere attribuee la RECOIT (copie
							// marquee : carte, masque, translucide) -- la feuille detouree garde son contour
							if (ikd >= 0 && kds[(usize)ikd].map[0])
								mat = variant(mat, kds[(usize)ikd].map, kds[(usize)ikd].mask, kds[(usize)ikd].trans);
						}
						const bool cartee = ikd >= 0 && kds[(usize)ikd].map[0] != 0;
						int32 iv[32], in[32], it[32], nr = 0;
						while (*q && nr < 32) {
							q = Whites(q);
							if (!*q)
								break;
							int32 a = 0, nn = 0, tt = 0;
							q = Entier(q, a);
							if (*q == '/') {
								++q;
								if (*q != '/')
									q = Entier(q, tt);
								if (*q == '/') {
									++q;
									q = Entier(q, nn);
								}
							}
							while (*q && *q != ' ' && *q != '\t')
								++q;
							iv[nr] = a > 0 ? a - 1 : (int32)(V.Size() / 3) + a;
							in[nr] = nn > 0 ? nn - 1 : -1;
							it[nr] = tt > 0 ? tt - 1 : (tt < 0 ? (int32)(VT.Size() / 2) + tt : -1);
							++nr;
						}
						for (int32 k = 1; k + 1 < nr; ++k) {
							const int32 ids[3] = {iv[0], iv[k], iv[k + 1]};
							const int32 nds[3] = {in[0], in[k], in[k + 1]};
							const int32 tds[3] = {it[0], it[k], it[k + 1]};
							bool ok = true;
							for (int32 j = 0; j < 3; ++j)
								if (ids[j] < 0 || ids[j] >= (int32)(V.Size() / 3))
									ok = false;
							if (!ok)
								continue;
							const float32 *a = &V[(usize)ids[0] * 3], *b = &V[(usize)ids[1] * 3],
										  *cc = &V[(usize)ids[2] * 3];
							const float32 e0[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
							const float32 e1[3] = {cc[0] - a[0], cc[1] - a[1], cc[2] - a[2]};
							// ordre du moteur (horaire autour de la normale sortante) : on retourne
							float32 g[3] = {-(e0[1] * e1[2] - e0[2] * e1[1]), -(e0[2] * e1[0] - e0[0] * e1[2]),
											-(e0[0] * e1[1] - e0[1] * e1[0])};
							const float32 gl = math::NkSqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
							if (gl < 1e-12f)
								continue;
							g[0] /= gl;
							g[1] /= gl;
							g[2] /= gl;
							const uint32 base = (uint32)(s.P.Size() / 3);
							for (int32 j = 0; j < 3; ++j) {
								const float32 *p = &V[(usize)ids[j] * 3];
								float32 nv[3] = {g[0], g[1], g[2]};
								if (nds[j] >= 0 && nds[j] < (int32)(VN.Size() / 3))
									for (int32 m = 0; m < 3; ++m)
										nv[m] = VN[(usize)nds[j] * 3 + (usize)m];
								// projection en boite, en metres (axe dominant de la normale geometrique)
								const float32 ax = g[0] < 0.f ? -g[0] : g[0], ay = g[1] < 0.f ? -g[1] : g[1],
											  az = g[2] < 0.f ? -g[2] : g[2];
								float32 u, v;
								if (ay >= ax && ay >= az) {
									u = p[0];
									v = -p[2] * (g[1] >= 0.f ? 1.f : -1.f);
								} else if (ax >= az) {
									u = -p[2] * (g[0] >= 0.f ? 1.f : -1.f);
									v = p[1];
								} else {
									u = p[0] * (g[2] >= 0.f ? 1.f : -1.f);
									v = p[1];
								}
								// (11/11/2026) une carte d'objet se lit aux UV DU MAILLAGE, pas en metres
								if (cartee && tds[j] >= 0 && tds[j] < (int32)(VT.Size() / 2)) {
									u = VT[(usize)tds[j] * 2];
									v = VT[(usize)tds[j] * 2 + 1];
								}
								for (int32 m = 0; m < 3; ++m) {
									s.P.PushBack(p[m]);
									s.N.PushBack(nv[m]);
									if (p[m] < s.mn[m])
										s.mn[m] = p[m];
									if (p[m] > s.mx[m])
										s.mx[m] = p[m];
								}
								s.UV.PushBack(u);
								s.UV.PushBack(v);
							}
							s.sorting.PushBack(base);
							s.sorting.PushBack(base + 1u);
							s.sorting.PushBack(base + 2u);
							s.triMat.PushBack(mat);
							++triangles;
						}
					}
				}
			}
			// ── le terrain ─────────────────────────────────────────────────────
			if (terrain > 0.f && triangles > 0) {
				int32 mt = at.Index("gazon");
				if (mt < 0) // (15/12/2026) kScDefaultGrass : la meme couleur que les sondes ; avant : {0.12f, 0.20f,
							// 0.06f} ecrit ici
					mt = at.Fallback(kScDefaultGrass);
				const float32 cx = 0.5f * (s.mn[0] + s.mx[0]), cz = 0.5f * (s.mn[2] + s.mx[2]), y = s.mn[1] - 0.02f;
				// EN DALLES de 20 x 20 : deux triangles de 300 m avaient une boite qui contenait
				// toute la maison -- le BVH ne separait plus rien (0,05 Mrayon/s par fil, mesure).
				const int32 nd = 20;
				const float32 pas = 2.f * terrain / (float32)nd;
				for (int32 iz = 0; iz < nd; ++iz)
					for (int32 ix = 0; ix < nd; ++ix) {
						const float32 x0 = cx - terrain + pas * (float32)ix, z0 = cz - terrain + pas * (float32)iz;
						const float32 c4[4][3] = {
							{x0, y, z0}, {x0 + pas, y, z0}, {x0 + pas, y, z0 + pas}, {x0, y, z0 + pas}};
						const int32 order[6] = {0, 2, 1, 0, 3, 2};
						for (int32 t2 = 0; t2 < 2; ++t2) {
							const uint32 base = (uint32)(s.P.Size() / 3);
							for (int32 j = 0; j < 3; ++j) {
								const float32 *p = c4[order[t2 * 3 + j]];
								for (int32 m = 0; m < 3; ++m)
									s.P.PushBack(p[m]);
								s.N.PushBack(0.f);
								s.N.PushBack(1.f);
								s.N.PushBack(0.f);
								s.UV.PushBack(p[0]);
								s.UV.PushBack(-p[2]);
							}
							s.sorting.PushBack(base);
							s.sorting.PushBack(base + 1u);
							s.sorting.PushBack(base + 2u);
							s.triMat.PushBack(mt);
						}
					}
			}
			// ── les lumieres et l'ambiance ────────────────────────────────────
			Json jl;
			const NkString tl = NkFile::ReadAllText(lumieres);
			const int32 rl = tl.Empty() ? -1 : jl.Read(tl.CStr());
			int32 outOfScene = 0;
			const int32 jsrc = jl.Get(rl, "sources");
			auto origineDe = [&](const char *doc, float32 *o) -> bool {
				for (usize i = 0; i < pieces.Size(); ++i)
					if (Equal(pieces[i].doc, doc)) {
						o[0] = pieces[i].o[0];
						o[1] = pieces[i].o[1];
						o[2] = pieces[i].o[2];
						return true;
					}
				return false;
			};
			const float32 kPi = 3.14159265f;
			const bool day = Equal(ambiance, "jour");
			for (int32 k = 0; k < jl.Nb(jsrc); ++k) {
				const int32 src = jl.Elem(jsrc, k);
				const char *objet = jl.Txt(jl.Get(src, "objet"));
				char doc[96];
				int32 nd = 0;
				while (objet[nd] && objet[nd] != ':')
					++nd;
				Copy(doc, 96, objet, nd);
				float32 o[3] = {0.f, 0.f, 0.f};
				const bool inScene = origineDe(doc, o);
				// (20/11/2026) chaque lampe et sa piece, allumee ou non (la mesure de la piece sombre) : sa
				// position, ou chaque sommet de son ruban
				const char *piece = jl.Txt(jl.Get(src, "piece"));
				if (inScene) {
					const int32 ch = jl.Get(src, "chemin");
					const bool ruban = Equal(jl.Txt(jl.Get(src, "forme")), "ruban");
					const int32 nPts = ruban ? jl.Nb(ch) : 1;
					for (int32 i = 0; i < nPts; ++i) {
						NkScRoomLamp lp;
						Copy(lp.piece, 64, piece);
						float32 q[3] = {0.f, 0.f, 0.f};
						jl.Vec3(ruban ? jl.Elem(ch, i) : jl.Get(src, "position"), q);
						for (int32 m = 0; m < 3; ++m)
							lp.p[m] = q[m] + o[m];
						s.lampesPieces.PushBack(lp);
					}
				}
				float32 f = (float32)jl.Num(jl.Get(jl.Get(src, "ambiances"), ambiance), 1.0);
				// (20/11/2026) LA PIECE SOMBRE : le jour, ses sources restent allumees (au flux du « soir »)
				if (f <= 0.f && day && PieceSombre(piece)) {
					f = (float32)jl.Num(jl.Get(jl.Get(src, "ambiances"), "soir"), 1.0);
					if (f > 0.f && inScene)
						++s.darkRoomSources;
				}
				if (f <= 0.f)
					continue;
				if (!inScene) {
					++outOfScene;
					continue;
				}
				NkScSource S;
				Copy(S.objet, 64, objet);
				jl.Vec3(jl.Get(src, "couleur"), S.color);
				S.radius = (float32)jl.Num(jl.Get(src, "rayon"), 0.02);
				const char *shape = jl.Txt(jl.Get(src, "forme"));
				const float32 P = (float32)jl.Num(jl.Get(src, "flux_lm"), 0.0) * 1e-3f * f;
				if (Equal(shape, "ruban")) {
					const int32 ch = jl.Get(src, "chemin");
					const float32 parM = (float32)jl.Num(jl.Get(src, "flux_lm_par_m"), 0.0) * 1e-3f * f;
					for (int32 seg = 0; seg + 1 < jl.Nb(ch); ++seg) {
						float32 a[3] = {0.f, 0.f, 0.f}, b[3] = {0.f, 0.f, 0.f};
						jl.Vec3(jl.Elem(ch, seg), a);
						jl.Vec3(jl.Elem(ch, seg + 1), b);
						const float32 d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
						const float32 lg = math::NkSqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
						const int32 n = (int32)(lg / 0.25f) + 1;
						for (int32 i = 0; i < n; ++i) {
							NkScSource R = S;
							const float32 tt = ((float32)i + 0.5f) / (float32)n;
							for (int32 m = 0; m < 3; ++m)
								R.p[m] = a[m] + d[m] * tt + o[m];
							R.type = 0;
							R.radius = 0.01f;
							R.puissance = parM * lg / (float32)n;
							R.intensite = R.puissance / (4.f * kPi);
							s.sources.PushBack(R);
						}
					}
					continue;
				}
				float32 pos[3] = {0.f, 0.f, 0.f};
				jl.Vec3(jl.Get(src, "position"), pos);
				for (int32 m = 0; m < 3; ++m)
					S.p[m] = pos[m] + o[m];
				if (Equal(shape, "spot")) {
					float32 dir[3] = {0.f, -1.f, 0.f};
					jl.Vec3(jl.Get(src, "direction"), dir);
					const float32 dl = math::NkSqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
					const float32 half = (float32)jl.Num(jl.Get(src, "angle_deg"), 60.0) * 0.5f * kPi / 180.f;
					S.type = 1;
					S.cosExt = math::NkCos(half);
					const bool two = jl.Num(jl.Get(src, "haut_et_bas"), 0.0) > 0.5;
					S.puissance = two ? P * 0.5f : P;
					S.intensite = S.puissance / (2.f * kPi * (1.f - S.cosExt) + 1e-4f);
					for (int32 m = 0; m < 3; ++m)
						S.dir[m] = dl > 1e-6f ? dir[m] / dl : (m == 1 ? -1.f : 0.f);
					s.sources.PushBack(S);
					if (two) {
						for (int32 m = 0; m < 3; ++m)
							S.dir[m] = -S.dir[m];
						s.sources.PushBack(S);
					}
				} else {
					S.type = 0;
					S.puissance = P;
					S.intensite = P / (4.f * kPi);
					s.sources.PushBack(S);
				}
			}
			const int32 amb = jl.Get(jl.Get(rl, "ambiances"), ambiance);
			if (amb >= 0) {
				const int32 so = jl.Get(amb, "soleil"), ci = jl.Get(amb, "ciel");
				const float32 az = (float32)jl.Num(jl.Get(so, "azimut"), 0.0) * kPi / 180.f;
				const float32 el = (float32)jl.Num(jl.Get(so, "elevation"), 45.0) * kPi / 180.f;
				// convention de NK_SOLEIL : azimut 0 = soleil au +Z, 90 = au +X
				s.soleilDir[0] = math::NkCos(el) * math::NkSin(az);
				s.soleilDir[1] = math::NkSin(el);
				s.soleilDir[2] = math::NkCos(el) * math::NkCos(az);
				jl.Vec3(jl.Get(so, "couleur"), s.sunColor);
				s.soleilE = (float32)jl.Num(jl.Get(so, "eclairement_lux"), 0.0) * 1e-3f;
				jl.Vec3(jl.Get(ci, "zenith"), s.cielZenith);
				jl.Vec3(jl.Get(ci, "horizon"), s.cielHorizon);
				s.cielIntensite = (float32)jl.Num(jl.Get(ci, "intensite"), 1.0);
				// (08/12/2026) L'ALBEDO DU SOL DU CIEL : « ciel.sol_matiere » (le nom d'une matiere de la
				// bibliotheque : sa couleur, une seule source) ou « ciel.sol » (r g b lineaires). UNE description lue
				// par le traceur (NkRrCielPhysique : sa table et le facteur du temps reel) et par le temps reel (le
				// cube du ciel). Avant : le cube prenait 0,25 0,22 0,20 (l'hote), la table 0,10 0,08 0,06 (NkSkyParams)
				// ; CIEL-B ROUGE (horizon du reflet x1,15). Absent : le defaut, rien ne change
				// (au bit). NK_EAU25_SOL_MUTATION=1 : la description du sol ignoree, l'etat d'avant (la
				// contre-epreuve).
				if (!env::GetEnvVar("NK_EAU25_SOL_MUTATION")) {
					const char *groundName = jl.Txt(jl.Get(ci, "sol_matiere"));
					if (groundName[0]) {
						const int32 im = at.Index(groundName);
						if (im >= 0 && (usize)im < at.mats.Size()) {
							for (int32 q = 0; q < 3; ++q)
								s.cielSol[q] = at.mats[(usize)im].color[q];
							s.cielSolDecrit = true;
						} else
							NkPrintfOutput(
								"[archviz] ciel.sol_matiere '%s' inconnue de la bibliotheque : sol par defaut\n",
								groundName);
					} else if (jl.Get(ci, "sol") >= 0) {
						jl.Vec3(jl.Get(ci, "sol"), s.cielSol);
						s.cielSolDecrit = true;
					}
					if (s.cielSolDecrit)
						NkPrintfOutput("[archviz] ciel de '%s' : sol (albedo de Hosek) %.4f %.4f %.4f%s%s\n", ambiance,
									   (double)s.cielSol[0], (double)s.cielSol[1], (double)s.cielSol[2],
									   groundName[0] ? ", matiere " : "", groundName);
				}
				s.expositionEV = (float32)jl.Num(jl.Get(amb, "exposition_EV"), 10.0);
				// (03/12/2026) LE TYPE DE CIEL de l'ambiance (« ciel.type » : clair, voile, couvert ; IES) :
				// le soleil de la description est celui d'un jour clair, le type l'attenue (NkScCielTypeSoleil) et
				// elargit le soleil vu (NkScSkyTypeCosHalfAngle : un voile adoucit les ombres) ; «
				// ciel.soleil_demi_angle » (deg) le remplace ; la luminance du degrade suit l'eclairement du type (le
				// ciel physique, lui, est normalise dans NkRrCielPhysique). Absent, « clair » ou « nuit » : rien ne
				// change (au bit).
				s.cielType = NkScSkyTypeRead(jl.Txt(jl.Get(ci, "type")));
				const float64 halfAngle = jl.Num(jl.Get(ci, "soleil_demi_angle"), -1.0);
				if (halfAngle > 0.0)
					s.sunCosHalfAngle = math::NkCos((float32)halfAngle * kPi / 180.f);
				if (s.cielType != kNkScCielClair) {
					const float32 sinH = s.soleilDir[1];
					s.soleilE *= NkScCielTypeSoleil(s.cielType, sinH);
					if (halfAngle <= 0.0)
						s.sunCosHalfAngle = NkScSkyTypeCosHalfAngle(s.cielType);
					s.cielIntensite *= NkScCielTypeEkh(s.cielType, sinH) / NkScCielTypeEkh(kNkScCielClair, sinH);
					NkPrintfOutput("[scene] CIEL %s (ambiance %s) : soleil direct x%.4f -> %.3f klux, demi-angle du "
								   "soleil %.3f deg, "
								   "degrade x%.3f, nuages %.2f\n",
								   NkScSkyTypeName(s.cielType), ambiance, (double)NkScCielTypeSoleil(s.cielType, sinH),
								   (double)s.soleilE, (double)(math::NkAcos(s.sunCosHalfAngle) * 180.f / kPi),
								   (double)(NkScCielTypeEkh(s.cielType, sinH) / NkScCielTypeEkh(kNkScCielClair, sinH)),
								   (double)NkScSkyTypeCoverage(s.cielType));
				}
				// (13/11/2026, Rodolf : « pour le ciel, ajouter les nuages et tout, c'est déjà possible sur NKCraft »)
				// LES NUAGES : « ciel.nuages » {couverture, densite, echelle, couleur} (les curseurs du ciel de
				// NKCraft). A couverture > 0, le ciel devient une TABLE lat-long (le degrade, puis la couche de nuages
				// du temps reel, NkSkyNuages : la meme fonction), que le traceur lit deja (processeur et carte
				// graphique, fond et eclairage). 4096 x 2048 : 11 pixels par degre, des bords de nuages nets en fond (a
				// 512 x 256, 1,4 pixel par degre : flous). NK_CIEL_NUAGES_LARGEUR force la largeur (contre-epreuve du
				// banc de nettete). Couverture nulle ou absente : aucune table, le degrade d'avant, a l'identique.
				const int32 nu = jl.Get(ci, "nuages");
				// (03/12/2026) sans couverture ecrite, celle du type de ciel (0 au clair : comme avant)
				const int32 nuCov = nu >= 0 ? jl.Get(nu, "couverture") : -1;
				const float32 cov = nuCov >= 0 ? (float32)jl.Num(nuCov, 0.0) : NkScSkyTypeCoverage(s.cielType);
				if (cov > 0.f) {
					NkSkyParams P;
					P.clouds = true;
					P.cloudCoverage = cov;
					P.cloudDensity = (float32)jl.Num(jl.Get(nu, "densite"), 1.0);
					P.cloudScale = (float32)jl.Num(jl.Get(nu, "echelle"), 2.0);
					float32 col[3] = {1.f, 1.f, 1.f};
					jl.Vec3(jl.Get(nu, "couleur"), col);
					P.cloudColor = {col[0], col[1], col[2]};
					int32 W = 4096;
					if (const char *e = env::GetEnvVar("NK_CIEL_NUAGES_LARGEUR")) {
						int32 v = 0;
						for (int32 q = 0; e[q] >= '0' && e[q] <= '9' && q < 6; ++q)
							v = v * 10 + (e[q] - '0');
						if (v >= 64)
							W = v;
					}
					const int32 H = W / 2;
					s.cielTable.Resize((usize)W * (usize)H * 3u);
					for (int32 j = 0; j < H; ++j) {
						const float32 th = kPi * ((float32)j + 0.5f) / (float32)H;
						const float32 st = math::NkSin(th), ct = math::NkCos(th);
						for (int32 i = 0; i < W; ++i) {
							const float32 ph = 2.f * kPi * ((float32)i + 0.5f) / (float32)W;
							const float32 dx = st * math::NkCos(ph), dz = st * math::NkSin(ph);
							float32 c[3];
							NkScCielDegrade(s, dx, ct, dz, c);
							const NkVec3f r = NkSkyNuages({c[0], c[1], c[2]}, dx, ct, dz, P);
							const usize o = ((usize)j * (usize)W + (usize)i) * 3u;
							s.cielTable[o] = r.x;
							s.cielTable[o + 1] = r.y;
							s.cielTable[o + 2] = r.z;
						}
					}
					s.cielW = W;
					s.cielH = H;
					NkPrintfOutput(
						"[scene] ciel a nuages : couverture %.2f, densite %.2f, echelle %.2f, table %d x %d\n",
						(double)cov, (double)P.cloudDensity, (double)P.cloudScale, (int)W, (int)H);
				}
			}
			// (10/11) les matieres de l'attribution partagee, et son compte rendu
			s.mats = at.mats;
			s.partsByName = at.byName;
			s.partsByRule = at.byRule;
			s.piecesParMtl = at.parMtl;
			const int32 nBib = at.nBib;
			NkPrintfOutput(
				"[scene] %d piece(s), %d triangle(s) ; matieres : %d nommees, %d par nom d'objet, %d par regle, %d par "
				"repli .mtl ; %d source(s) (ambiance %s, %d hors scene) ; json %s/%s\n",
				(int)pieces.Size(), (int)triangles, (int)nBib, (int)s.partsByName, (int)s.partsByRule,
				(int)s.piecesParMtl, (int)s.sources.Size(), ambiance, (int)outOfScene, at.jsonLu ? "ok" : "ERREUR",
				jl.ok ? "ok" : "ERREUR");
			if (day && gDarkRoomsN > 0)
				NkPrintfOutput(
					"[scene] JOUR : %d source(s) allumee(s) dans %d piece(s) sombre(s) (NK_PIECES_SOMBRES_MUTATION=1 : "
					"aucune)\n",
					(int)s.darkRoomSources, (int)gDarkRoomsN);
			return triangles > 0;
		}

	} // namespace renderer
} // namespace nkentseu
