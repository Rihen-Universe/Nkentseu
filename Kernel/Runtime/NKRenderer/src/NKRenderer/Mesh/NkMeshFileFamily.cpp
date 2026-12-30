// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Mesh/NkMeshFileFamily.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'INTERPRETE DES FAMILLES (Q16). Voir l'en-tete pour le format et pourquoi.
//
// ⚠️ IL N'A PAS SA PROPRE GEOMETRIE. Chaque operation appelle la MEME primitive
//    que le C++ appelait (`NkFamOpPave`, `NkFamOpChamfer`, `NkFamOpTournee`,
//    `NkFamOpEmettre`, exposees par NkMeshFamilles.cpp). C'est ce qui rend
//    l'identite au bit possible : si l'interprete refaisait les cubes lui-meme,
//    « identique » ne voudrait rien dire -- on comparerait deux geometries qui
//    n'ont aucune raison de coincider.
//
// ⚠️ ET LE REFUS EST NOMME : fichier, ligne, et le mot fautif. Un interprete qui
//    dit « erreur de syntaxe » oblige a relire cinquante lignes.
// -----------------------------------------------------------------------------
#include "NKRenderer/Mesh/NkMeshFileFamily.h"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKRenderer/Mesh/NkMeshFamilles.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu {
	namespace renderer {

		// Les primitives, exposees par NkMeshFamilles.cpp (elles y vivent deja).
		void *NkFamOpNewSoup();
		void NkFamOpReleaseSoup(void *s);
		void NkFamOpPave(void *s, float32 x0, float32 y0, float32 z0, float32 x1, float32 y1, float32 z1);
		void NkFamOpChamfer(void *s, float32 dx, float32 dy, float32 dz, float32 width, int32 segments);
		void NkFamOpPanneaux(void *s, float32 dx, float32 dy, float32 dz, int32 n, float32 edge, float32 creux);
		bool NkFamOpEmettre(void *output, void *s, const char *name, const char *matiere);
		bool NkFamOpTournee(void *output, const float32 *rh, int32 n, const char *name, const char *matiere, float32 tx,
							float32 ty, float32 tz, float32 rxDeg);
		void *NkFamOpOutput(NkVector<NkFamilyPart> *out);
		void NkFamOpReleaseOutput(void *s);
		bool NkFamOpOutputOk(void *s);
		void NkFamOpJoint(void *output, const char *parent, int32 binding, float32 px, float32 py, float32 pz,
						  float32 ax, float32 ay, float32 az, float32 bmin, float32 bmax);

		namespace {

			// ── LE TEXTE D'UNE FAMILLE, GARDE TEL QUEL ────────────────────────
			// On garde la SOURCE et on la rejoue a chaque construction. Garder un
			// arbre pre-analyse serait plus rapide et rendrait le rechargement a
			// chaud plus difficile a croire : ici, ce qui construit est exactement
			// ce que le fichier dit, a la ligne pres.
			struct Bound {
					char name[24] = {0};
					float32 lo = 0.f, hi = 0.f, def = 0.f;
			};

			struct Fam {
					Bound bornes[8];
					int32 nBornes = 0;
					char name[32] = {0};
					char file[260] = {0};
					char synonymes[256] = {0};
					char formulaire[400] = {0};
					char source[16000] = {0};
					bool cpp = false;			 ///< `implementation cpp` : l'interprete ne la construit pas
					char pourquoiCpp[200] = {0}; ///< et le fichier DIT pourquoi
			};

			NkVector<Fam> &Table() {
				static NkVector<Fam> t;
				return t;
			}

			char gFolder[260] = {0};

			// ── UN EVALUATEUR D'EXPRESSIONS, ET RIEN DE PLUS ──────────────────
			// + - * / parentheses, unaire -, nombres, variables. Pas de fonctions,
			// pas d'appels : une recette de famille n'en a pas besoin, et chaque
			// construction du langage qu'on ajoute est une construction a prouver.
			struct Env {
					char names[48][24];
					float32 vals[48];
					int32 n = 0;

					void Set(const char *name, float32 v) {
						for (int32 i = 0; i < n; ++i)
							if (strcmp(names[i], name) == 0) {
								vals[i] = v;
								return;
							}
						if (n < 48) {
							snprintf(names[n], sizeof(names[0]), "%s", name);
							vals[n++] = v;
						}
					}

					bool Read(const char *name, float32 &v) const {
						for (int32 i = 0; i < n; ++i)
							if (strcmp(names[i], name) == 0) {
								v = vals[i];
								return true;
							}
						return false;
					}
			};

			struct Lex {
					const char *c;
					const Env *env;
					bool ok = true;
					char faute[64] = {0};
			};

			void Sauter(Lex &L) {
				while (*L.c == ' ' || *L.c == '\t')
					++L.c;
			}

			float32 Expr(Lex &L);

			float32 Primaire(Lex &L) {
				Sauter(L);
				if (*L.c == '(') {
					++L.c;
					const float32 v = Expr(L);
					Sauter(L);
					if (*L.c == ')')
						++L.c;
					return v;
				}
				if (*L.c == '-') {
					++L.c;
					return -Primaire(L);
				}
				if ((*L.c >= '0' && *L.c <= '9') || *L.c == '.') {
					char *end = nullptr;
					const double d = strtod(L.c, &end);
					L.c = end;
					return (float32)d;
				}
				char name[24];
				uint32 k = 0;
				while (((*L.c >= 'a' && *L.c <= 'z') || (*L.c >= 'A' && *L.c <= 'Z') || *L.c == '_' ||
						(k && *L.c >= '0' && *L.c <= '9')) &&
					   k + 1u < sizeof(name))
					name[k++] = *L.c++;
				name[k] = 0;
				float32 v = 0.f;
				if (!k || !L.env->Read(name, v)) {
					L.ok = false;
					snprintf(L.faute, sizeof(L.faute), "%s", k ? name : "(vide)");
				}
				return v;
			}

			float32 Term(Lex &L) {
				float32 v = Primaire(L);
				for (;;) {
					Sauter(L);
					if (*L.c == '*') {
						++L.c;
						v *= Primaire(L);
					} else if (*L.c == '/') {
						++L.c;
						const float32 d = Primaire(L);
						v = (d != 0.f) ? v / d : 0.f;
					} else
						return v;
				}
			}

			float32 Expr(Lex &L) {
				float32 v = Term(L);
				for (;;) {
					Sauter(L);
					if (*L.c == '+') {
						++L.c;
						v += Term(L);
					} else if (*L.c == '-') {
						++L.c;
						v -= Term(L);
					} else
						return v;
				}
			}

			/// Lit N expressions separees par des VIRGULES.
			/// ⚠️ LA VIRGULE EST OBLIGATOIRE, ET CE N'EST PAS UN GOUT. Separes par des
			///    espaces, `en -lx 0 -lz` se lit « -lx » puis « 0 - lz » : le moins du
			///    troisieme argument devient la soustraction du deuxieme, l'objet sort
			///    faux, et rien ne le signale. Une ambiguite qu'on contourne revient ;
			///    une virgule la supprime.
			bool ReadN(const char *&c, const Env &env, float32 *out, int32 n, char *faute, uint32 capF) {
				for (int32 i = 0; i < n; ++i) {
					while (*c == ' ' || *c == 0x09 || *c == ',')
						++c;
					char seg[160];
					uint32 k = 0;
					while (*c && *c != ',' && k + 1u < sizeof(seg))
						seg[k++] = *c++;
					while (k > 0 && (seg[k - 1] == ' ' || seg[k - 1] == 0x09))
						--k;
					seg[k] = 0;
					if (!k) {
						snprintf(faute, capF, "argument %d manquant", (int)i + 1);
						return false;
					}
					Lex L{seg, &env};
					out[i] = Expr(L);
					Sauter(L);
					if (!L.ok || *L.c) {
						snprintf(faute, capF, "%s", L.ok ? seg : L.faute);
						return false;
					}
				}
				return true;
			}

			/// Le mot suivant (sans espaces ni virgules).
			bool Word(const char *&c, char *out, uint32 cap) {
				while (*c == ' ' || *c == '\t' || *c == ',')
					++c;
				uint32 k = 0;
				while (*c && *c != ' ' && *c != '\t' && *c != ',' && *c != '\n' && *c != '\r' && k + 1u < cap)
					out[k++] = *c++;
				out[k] = 0;
				return k > 0;
			}

		} // namespace

		const char *NkFamilyFileFolder() {
			return gFolder;
		}

		const char *NkFamilyFileName(int32 i) {
			NkVector<Fam> &t = Table();
			return (i >= 0 && i < (int32)t.Size()) ? t[(usize)i].name : nullptr;
		}

		bool NkFamilyFileKnown(const char *family) {
			if (!family)
				return false;
			NkVector<Fam> &t = Table();
			for (usize i = 0; i < t.Size(); ++i)
				if (strcmp(t[i].name, family) == 0 && !t[i].cpp)
					return true;
			return false;
		}

		bool NkFamilyFileForm(const char *family, char *out, uint32 cap) {
			if (!family || !out)
				return false;
			NkVector<Fam> &t = Table();
			for (usize i = 0; i < t.Size(); ++i)
				if (strcmp(t[i].name, family) == 0 && t[i].formulaire[0]) {
					snprintf(out, cap, "%s", t[i].formulaire);
					return true;
				}
			return false;
		}

		int32 NkFamilyFileLoad(const char *folder, char *pourquoi, uint32 capPourquoi) {
			if (pourquoi && capPourquoi)
				pourquoi[0] = 0;
			if (!folder || !folder[0])
				folder = gFolder;
			if (!folder || !folder[0]) {
				if (pourquoi)
					snprintf(pourquoi, capPourquoi, "aucun dossier de familles n'a ete donne");
				return 0;
			}
			NkVector<NkString> fichiers = NkDirectory::GetFiles(folder, "*.nkfam");
			if (fichiers.Size() == 0) {
				if (pourquoi)
					snprintf(pourquoi, capPourquoi, "aucun fichier .nkfam dans « %s »", folder);
				return 0;
			}
			// ⚠️ ON CONSTRUIT A COTE, ET ON NE REMPLACE QU'A LA FIN. Un fichier
			//    invalide ne doit pas faire perdre les familles qui marchaient : ce
			//    serait le pire des deux mondes pour un rechargement a chaud.
			NkVector<Fam> neuve;
			int32 lus = 0;
			for (usize i = 0; i < fichiers.Size(); ++i) {
				const NkString txt = NkFile::ReadAllText(fichiers[i].CStr());
				if (!txt.Data() || !txt.Data()[0])
					continue;
				Fam f;
				snprintf(f.file, sizeof(f.file), "%s", fichiers[i].CStr());
				snprintf(f.source, sizeof(f.source), "%s", txt.Data());
				int32 line = 0;
				for (const char *c = f.source; *c;) {
					++line;
					char key[24];
					const char *deb = c;
					while (*c && *c != '\n')
						++c;
					const char *end = c;
					if (*c)
						++c;
					char l[600];
					const usize n = (usize)(end - deb) < sizeof(l) - 1u ? (usize)(end - deb) : sizeof(l) - 1u;
					memcpy(l, deb, n);
					l[n] = 0;
					const char *q = l;
					if (!Word(q, key, sizeof(key)) || key[0] == '#')
						continue;
					if (strcmp(key, "famille") == 0)
						Word(q, f.name, sizeof(f.name));
					else if (strcmp(key, "synonymes") == 0)
						snprintf(f.synonymes, sizeof(f.synonymes), "%s", q);
					else if (strcmp(key, "formulaire") == 0)
						snprintf(f.formulaire, sizeof(f.formulaire), "famille %s %s", f.name, q);
					else if (strcmp(key, "implementation") == 0) {
						char v[16];
						Word(q, v, sizeof(v));
						f.cpp = (strcmp(v, "cpp") == 0);
					} else if (strcmp(key, "pourquoi") == 0)
						snprintf(f.pourquoiCpp, sizeof(f.pourquoiCpp), "%s", q);
					else if (strcmp(key, "borne") == 0 && f.nBornes < 8) {
						// ⚠️ LES BORNES SONT LUES *ET* APPLIQUEES. Les declarer sans les
						//    appliquer aurait donne un fichier qui a l'air juste et une
						//    geometrie differente du C++ : l'identite au bit aurait
						//    echoue sans qu'on sache pourquoi.
						Bound &b = f.bornes[f.nBornes];
						char v[32];
						Word(q, b.name, sizeof(b.name));
						Word(q, v, sizeof(v));
						b.lo = (float32)atof(v);
						Word(q, v, sizeof(v));
						b.hi = (float32)atof(v);
						Word(q, v, sizeof(v));
						b.def = (float32)atof(v);
						if (b.name[0])
							++f.nBornes;
					}
				}
				if (!f.name[0]) {
					if (pourquoi && !pourquoi[0])
						snprintf(pourquoi, capPourquoi, "%s : aucune ligne « famille <nom> »", f.file);
					continue;
				}
				neuve.PushBack(f);
				++lus;
			}
			if (lus == 0)
				return 0; // on garde la table precedente, et `pourquoi` dit quoi
			Table() = neuve;
			snprintf(gFolder, sizeof(gFolder), "%s", folder);
			return lus;
		}

		// ── LA CONSTRUCTION ───────────────────────────────────────────────────
		int32 NkFamilyFileBuild(const NkFamilyParams &p, NkVector<NkFamilyPart> &out, char *pourquoi,
								uint32 capPourquoi) {
			const Fam *f = nullptr;
			NkVector<Fam> &t = Table();
			for (usize i = 0; i < t.Size(); ++i)
				if (strcmp(t[i].name, p.family) == 0)
					f = &t[i];
			if (!f) {
				if (pourquoi)
					snprintf(pourquoi, capPourquoi, "famille « %s » : aucun fichier .nkfam", p.family);
				return -1;
			}
			if (f->cpp) {
				if (pourquoi)
					snprintf(pourquoi, capPourquoi, "%s : construite en C++ (%s)", f->name,
							 f->pourquoiCpp[0] ? f->pourquoiCpp : "raison non ecrite dans le fichier");
				return -1;
			}

			// LES BORNES, APPLIQUEES COMME LE C++ : une valeur absente ou negative
			// prend le defaut ; une valeur hors bornes est ramenee.
			auto clamp = [&](const char *name, float32 v) {
				for (int32 i = 0; i < f->nBornes; ++i) {
					if (strcmp(f->bornes[i].name, name) != 0)
						continue;
					if (!(v > 0.f))
						return f->bornes[i].def;
					return v < f->bornes[i].lo ? f->bornes[i].lo : (v > f->bornes[i].hi ? f->bornes[i].hi : v);
				}
				return v;
			};
			Env env;
			env.Set("largeur", clamp("largeur", p.width));
			env.Set("hauteur", clamp("hauteur", p.height));
			env.Set("profondeur", clamp("profondeur", p.depth));
			env.Set("nombre", (float32)p.number);
			env.Set("fenetres", (float32)p.fenetres);
			env.Set("detaille", p.detaille ? 1.f : 0.f);
			env.Set("cote", 1.f); // hors d'un bloc miroir, il n'y a qu'un cote

			void *S = NkFamOpOutput(&out);
			void *soupe = nullptr;
			char partName[24] = {0}, matPiece[24] = {0};
			bool inRoom = false;
			// ── LE MIROIR : LA SYMETRIE EST UNE CONSTRUCTION (25/09) ──────────
			// ⚠️ ET PAS UNE VERIFICATION. Verifier la symetrie apres coup laisse
			//    passer les asymetries d'arrondi, et oblige a ecrire deux fois le
			//    meme membre -- deux ecritures qui divergeront. Ici, le bloc
			//    `miroir ... fin` est EXECUTE DEUX FOIS : `cote` vaut +1 puis -1, et
			//    les pieces recoivent le suffixe `_g` puis `_d`. L'auteur ecrit un
			//    seul bras.
			const char *mirrorStart = nullptr;
			int32 miroirPasse = 0; // 0 hors bloc, 1 premiere passe, 2 seconde
			int32 mirrorLine = 0;
			int32 nPieces = 0, line = 0;
			// La pile de conditions : `si` / `sinon` / `fin`. Trois niveaux suffisent
			// pour ces recettes, et une pile plus profonde serait une recette a
			// relire plutot qu'un interprete a agrandir.
			bool active[4] = {true, true, true, true};
			int32 prof = 0;
			char faute[64] = {0};
			auto refusal = [&](const char *what) {
				if (pourquoi)
					snprintf(pourquoi, capPourquoi, "%s, ligne %d : %s", f->file, (int)line, what);
			};

			for (const char *c = f->source; *c;) {
				++line;
				const char *deb = c;
				while (*c && *c != '\n')
					++c;
				const char *end = c;
				if (*c)
					++c;
				char l[600];
				const usize n = (usize)(end - deb) < sizeof(l) - 1u ? (usize)(end - deb) : sizeof(l) - 1u;
				memcpy(l, deb, n);
				l[n] = 0;
				const char *q = l;
				char key[24];
				if (!Word(q, key, sizeof(key)) || key[0] == '#')
					continue;

				// ── LES MOTS DECLARATIFS SONT LUS AU CHARGEMENT, PAS ICI ──────
				// `famille`, `borne`, `formulaire`... decrivent la famille ; la boucle
				// de construction les rencontre et doit les SAUTER. Sans cela, le
				// premier `borne` faisait « mot-cle inconnu, ligne 10 » -- et comme le
				// repli C++ rendait quand meme le bon objet, le refus ne se voyait pas.
				static const char *const kDeclaratifs[] = {"famille",		 "synonymes", "formulaire",
														   "borne",			 "plausible", "valeurs",
														   "implementation", "pourquoi",  "manque"};
				{
					bool decl = false;
					for (const char *d : kDeclaratifs)
						if (strcmp(d, key) == 0)
							decl = true;
					if (decl)
						continue;
				}

				if (strcmp(key, "miroir") == 0) {
					mirrorStart = c; // juste apres cette ligne
					mirrorLine = line;
					miroirPasse = 1;
					env.Set("cote", 1.f);
					continue;
				}

				// ── le controle de flot d'abord : il vaut meme quand on saute ──
				if (strcmp(key, "si") == 0) {
					float32 v = 0.f;
					if (!ReadN(q, env, &v, 1, faute, sizeof(faute))) {
						refusal(faute);
						NkFamOpReleaseOutput(S);
						return -1;
					}
					if (prof + 1 < 4) {
						++prof;
						active[prof] = active[prof - 1] && (v != 0.f);
					}
					continue;
				}
				if (strcmp(key, "sinon") == 0) {
					if (prof > 0)
						active[prof] = active[prof - 1] && !active[prof];
					continue;
				}
				// ── `piece` EST LU MEME QUAND ON SAUTE, ET C'EST LE CORRECTIF ──
				// Sinon son `fin` est pris pour celui d'un `si`, et la pile des
				// conditions se decale : les quatre pieds de la branche `sinon`
				// refermaient le `si detaille`, et les deux branches sortaient. Mesure
				// avant correctif : 9 pieces et 5 464 sommets contre 6 et 5 392.
				if (strcmp(key, "piece") == 0) {
					inRoom = true;
					Word(q, partName, sizeof(partName));
					if (miroirPasse) {
						const usize ln = strlen(partName);
						if (ln + 2u < sizeof(partName)) {
							partName[ln] = '_';
							partName[ln + 1] = (miroirPasse == 1) ? 'g' : 'd';
							partName[ln + 2] = 0;
						}
					}
					char word[16];
					Word(q, word, sizeof(word)); // « matiere »
					Word(q, matPiece, sizeof(matPiece));
					soupe = active[prof] ? NkFamOpNewSoup() : nullptr;
					continue;
				}
				if (strcmp(key, "fin") == 0) {
					if (inRoom) { // `fin` d'une piece
						inRoom = false;
						if (soupe) {
							if (!NkFamOpEmettre(S, soupe, partName, matPiece)) {
								refusal("la piece n'a pas pu etre emise");
								NkFamOpReleaseSoup(soupe);
								NkFamOpReleaseOutput(S);
								return -1;
							}
							NkFamOpReleaseSoup(soupe);
							soupe = nullptr;
							++nPieces;
						}
					} else if (miroirPasse == 1 && prof == 0) {
						// fin du bloc miroir, premiere passe : on rembobine
						miroirPasse = 2;
						env.Set("cote", -1.f);
						c = mirrorStart;
						line = mirrorLine;
						continue;
					} else if (miroirPasse == 2 && prof == 0) {
						miroirPasse = 0;
						mirrorStart = nullptr;
						continue;
					} else if (prof > 0)
						--prof;
					continue;
				}
				if (!active[prof])
					continue;

				if (strcmp(key, "var") == 0) {
					char name[24];
					if (!Word(q, name, sizeof(name))) {
						refusal("« var » attend un nom");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					while (*q == ' ' || *q == '=')
						++q;
					float32 v = 0.f;
					if (!ReadN(q, env, &v, 1, faute, sizeof(faute))) {
						refusal(faute);
						NkFamOpReleaseOutput(S);
						return -1;
					}
					env.Set(name, v);
				} else if (strcmp(key, "pave") == 0) {
					float32 a[6];
					if (!soupe || !ReadN(q, env, a, 6, faute, sizeof(faute))) {
						refusal(soupe ? faute : "« pave » hors d'une piece");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					NkFamOpPave(soupe, a[0], a[1], a[2], a[3], a[4], a[5]);
				} else if (strcmp(key, "chanfrein") == 0) {
					float32 a[5];
					if (!soupe || !ReadN(q, env, a, 5, faute, sizeof(faute))) {
						refusal(soupe ? faute : "« chanfrein » hors d'une piece");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					NkFamOpChamfer(soupe, a[0], a[1], a[2], a[3], (int32)(a[4] + 0.5f));
				} else if (strcmp(key, "panneaux") == 0) {
					float32 a[6];
					if (!soupe || !ReadN(q, env, a, 6, faute, sizeof(faute))) {
						refusal(soupe ? faute : "« panneaux » hors d'une piece");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					NkFamOpPanneaux(soupe, a[0], a[1], a[2], (int32)(a[3] + 0.5f), a[4], a[5]);
				} else if (strcmp(key, "tournee") == 0) {
					// tournee <nom> matiere <mat> en <x> <y> <z> profil <r h>...
					char name[24], word[16], mat[24];
					Word(q, name, sizeof(name));
					if (miroirPasse) {
						const usize ln = strlen(name);
						if (ln + 2u < sizeof(name)) {
							name[ln] = '_';
							name[ln + 1] = (miroirPasse == 1) ? 'g' : 'd';
							name[ln + 2] = 0;
						}
					}
					Word(q, word, sizeof(word));
					Word(q, mat, sizeof(mat));
					Word(q, word, sizeof(word)); // « en »
					float32 tr[3];
					if (!ReadN(q, env, tr, 3, faute, sizeof(faute))) {
						refusal(faute);
						NkFamOpReleaseOutput(S);
						return -1;
					}
					Word(q, word, sizeof(word)); // « profil »
					float32 rh[32];
					int32 np = 0;
					while (np < 16) {
						while (*q == ' ' || *q == '\t' || *q == ',')
							++q;
						if (!*q)
							break;
						if (!ReadN(q, env, rh + 2 * np, 2, faute, sizeof(faute))) {
							refusal(faute);
							NkFamOpReleaseOutput(S);
							return -1;
						}
						++np;
					}
					if (np < 2) {
						refusal("« tournee » demande au moins deux couples rayon/hauteur");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					if (!NkFamOpTournee(S, rh, np, name, mat, tr[0], tr[1], tr[2], 0.f)) {
						refusal("la revolution a refuse ce profil");
						NkFamOpReleaseOutput(S);
						return -1;
					}
					++nPieces;
				} else if (strcmp(key, "liaison") == 0) {
					// liaison <parent> charniere pivot x y z axe x y z butees a b
					char parent[24], word[16];
					Word(q, parent, sizeof(parent));
					Word(q, word, sizeof(word)); // charniere | glissiere | fixe
					const int32 typ = (strcmp(word, "charniere") == 0) ? 1 : ((strcmp(word, "glissiere") == 0) ? 2 : 0);
					float32 a[8] = {0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f};
					Word(q, word, sizeof(word)); // « pivot »
					if (!ReadN(q, env, a, 3, faute, sizeof(faute))) {
						refusal(faute);
						NkFamOpReleaseOutput(S);
						return -1;
					}
					Word(q, word, sizeof(word)); // « axe »
					if (!ReadN(q, env, a + 3, 3, faute, sizeof(faute))) {
						refusal(faute);
						NkFamOpReleaseOutput(S);
						return -1;
					}
					Word(q, word, sizeof(word)); // « butees »
					(void)ReadN(q, env, a + 6, 2, faute, sizeof(faute));
					NkFamOpJoint(S, parent, typ, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]);
				} else {
					refusal("mot-cle inconnu");
					if (soupe)
						NkFamOpReleaseSoup(soupe);
					NkFamOpReleaseOutput(S);
					return -1;
				}
			}
			if (soupe)
				NkFamOpReleaseSoup(soupe);
			const bool ok = NkFamOpOutputOk(S);
			NkFamOpReleaseOutput(S);
			if (!ok) {
				refusal("la construction a echoue");
				return -1;
			}
			return nPieces;
		}

	} // namespace renderer
} // namespace nkentseu
