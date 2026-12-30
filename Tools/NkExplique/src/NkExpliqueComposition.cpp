/**
 * @file NkExpliqueComposition.cpp
 * @brief la liste de l'atelier, la composition et l'encodage (voir
 *        NkExpliqueComposition.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NkExpliqueComposition.h"
#include "NkExpliqueMutation.h"
#include "NkExpliqueTemps.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKMedia/Codecs/Video/H264/NkH264Encoder.h"

namespace nkentseu {
	namespace explique {

		namespace {

			template <typename T> T Maxi(T a, T b) {
				return a > b ? a : b;
			}

			float32 Absolu(float32 v) {
				return v < 0.f ? -v : v;
			}

			// (24/12) un chemin pour l'atelier : il résout un chemin relatif depuis le dossier de SA liste, pas depuis
			// la racine où l'outil tourne ; on lui écrit donc des chemins absolus
			NkString CheminAbsolu(const char *p) {
				const bool absolu = p[0] == '/' || p[0] == '\\' || (p[0] && p[1] == ':');
				if (absolu)
					return NkString(p);
				NkString r(NkDirectory::GetCurrentDirectory().ToString());
				r += "/";
				r += p;
				return r;
			}

			bool MemeNom(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			Couleur Rvb(uint8 r, uint8 g, uint8 b) {
				Couleur c;
				c.r = r;
				c.g = g;
				c.b = b;
				return c;
			}

			// La présence d'un élément à l'instant tPlan : une rampe d'entrée et de sortie (0 hors de sa fenêtre).
			float32 Presence(const Element &e, float32 tPlan, float32 entree, float32 sortie) {
				if (tPlan < e.t0 || tPlan >= e.t1)
					return 0.f;
				const float32 a = entree > 0.f ? Doux((tPlan - e.t0) / entree) : 1.f;
				const float32 b = sortie > 0.f ? Doux((e.t1 - tPlan) / sortie) : 1.f;
				return a < b ? a : b;
			}

			// Les noms de partie distincts des mouvements d'un groupe (au plus 8 : la borne d'une vue de l'atelier).
			int32 Parties(const Groupe &gr, const char *noms[8]) {
				int32 n = 0;
				for (usize i = 0; i < gr.mouvements.Size(); ++i) {
					bool vu = false;
					for (int32 k = 0; k < n; ++k)
						if (MemeNom(noms[k], gr.mouvements[i].partie))
							vu = true;
					if (vu)
						continue;
					if (n >= 8)
						return -1;
					noms[n++] = gr.mouvements[i].partie;
				}
				return n;
			}

			// ── la coloration d'une ligne de code (thème clair des cartes) ──
			bool Lettre(char c) {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (c >= '0' && c <= '9');
			}

			bool MotCle(const char *d, const char *f) {
				static const char *const kMots[] = {
					"namespace", "struct", "class",	  "return",	  "if",		  "else",  "for",	  "while",
					"const",	 "inline", "static",  "template", "typename", "using", "include", "auto",
					"true",		 "false",  "nullptr", "public",	  "private",  "enum",  "void",	  "bool",
					"int32",	 "uint32", "float32", "float64",  "usize",	  "uint8", "char",	  "int",
					"with",		 "def",	   "import",  "from",	  "noexcept", "int64", "uint64",  "constexpr"};
				const usize n = (usize)(f - d);
				for (usize i = 0; i < sizeof(kMots) / sizeof(kMots[0]); ++i) {
					usize k = 0;
					while (k < n && kMots[i][k] && kMots[i][k] == d[k])
						++k;
					if (k == n && kMots[i][k] == 0)
						return true;
				}
				return false;
			}

			// (24/12, v2) Les genres de couleur d'un morceau de code (GenreDuCode les rend au banc).
			constexpr int32 kGenreTexte = 0, kGenreMotCle = 1, kGenreFonction = 2, kGenreNombre = 3, kGenreChaine = 4,
							kGenreCommentaire = 5, kGenreBalise = 6, kGenreConstante = 7;

			// Une ligne d'un bloc de commentaire : elle commence (après ses blancs) par « /* », « * » ou « */ ».
			bool LigneDeBloc(const char *ligne) {
				const char *s = ligne;
				while (*s == ' ' || *s == '\t')
					++s;
				// MUTATION commentaire-bloc-muet : le bloc de documentation se peint comme du code (le banc le voit)
				if (Mute("commentaire-bloc-muet"))
					return false;
				return (s[0] == '/' && s[1] == '*') || s[0] == '*';
			}

			// Un nom tout en capitales (lettres, chiffres, « _ », deux caractères au moins) : une constante ou une
			// macro.
			bool NomEnCapitales(const char *d, const char *f) {
				if (f - d < 2)
					return false;
				for (const char *c = d; c < f; ++c) {
					if (*c >= 'a' && *c <= 'z')
						return false;
				}
				return true;
			}

			// Avance d'un morceau dans `s` et rend sa fin ; `genre` reçoit sa couleur. `bloc` : la ligne est dans un
			// bloc de commentaire, où seules les balises « @mot » se distinguent du reste.
			const char *MorceauDeCode(const char *s, bool bloc, int32 &genre) {
				genre = kGenreTexte;
				if (bloc) {
					if (*s == '@') {
						++s;
						while (Lettre(*s))
							++s;
						genre = kGenreBalise;
						return s;
					}
					while (*s && *s != '@')
						++s;
					genre = kGenreCommentaire;
					return s;
				}
				const char *d = s;
				if ((s[0] == '/' && s[1] == '/') || s[0] == '#') {
					while (*s)
						++s;
					genre = kGenreCommentaire;
				} else if (*s == '"') {
					++s;
					while (*s && *s != '"')
						++s;
					if (*s)
						++s;
					genre = kGenreChaine;
				} else if (*s >= '0' && *s <= '9') {
					while (Lettre(*s) || *s == '.')
						++s;
					genre = kGenreNombre;
				} else if (Lettre(*s)) {
					while (Lettre(*s))
						++s;
					if (MotCle(d, s))
						genre = kGenreMotCle;
					else if (*s == '(')
						genre = kGenreFonction;
					else if (NomEnCapitales(d, s))
						genre = kGenreConstante;
				} else
					++s;
				return s;
			}

			// Peint une ligne de code : les mots-clés, les fonctions (un nom suivi de « ( »), les nombres, les chaînes,
			// les constantes en capitales et les commentaires ont chacun leur couleur ; dans un bloc de documentation
			// (« /** ... */ »), le texte est gris et ses balises (@brief, @param, @return) ressortent.
			void PeindreLigneCode(Image &im, const Police &p, float32 taille, float32 x, float32 base,
								  const char *ligne, float32 op) {
				const Couleur kTexte = Rvb(0x2A, 0x2E, 0x35), kMotCle = Rvb(0xC0, 0x39, 0x5B),
							  kFonction = Rvb(0x2F, 0x5F, 0xC4), kNombre = Rvb(0x8A, 0x4F, 0xC9),
							  kChaine = Rvb(0x2E, 0x8B, 0x57), kComment = Rvb(0x8A, 0x8F, 0x98);
				const Couleur kParGenre[8] = {kTexte,  kMotCle,	 kFonction, kNombre,
											  kChaine, kComment, kFonction, kNombre};
				const bool bloc = LigneDeBloc(ligne);
				char morceau[512];
				const char *s = ligne;
				float32 cx = x;
				while (*s) {
					const char *d = s;
					int32 genre = kGenreTexte;
					s = MorceauDeCode(s, bloc, genre);
					const Couleur c = kParGenre[genre];
					usize n = (usize)(s - d);
					if (n > sizeof(morceau) - 1)
						n = sizeof(morceau) - 1;
					for (usize i = 0; i < n; ++i)
						morceau[i] = d[i];
					morceau[n] = 0;
					PeindreTexte(im, p, taille, cx, base, morceau, c, op);
					cx += LargeurTexte(p, taille, morceau);
				}
			}

		} // namespace

		int32 GenreDuCode(const char *ligne, usize i) {
			const bool bloc = LigneDeBloc(ligne);
			const char *s = ligne;
			while (*s) {
				int32 genre = kGenreTexte;
				const char *f = MorceauDeCode(s, bloc, genre);
				if ((usize)(f - ligne) > i)
					return genre;
				s = f;
			}
			return -1;
		}

		float32 BoutDuTrait(float32 px, float32 versX, float32 u, int32 largeurImage, float32 largeurTexte) {
			float32 bout = px + versX * u;
			// MUTATION trait-entier : le trait garde sa longueur écrite, le texte se range alors sur lui (le banc le
			// voit)
			if (Mute("trait-entier"))
				return bout;
			const float32 marge = 24.f * u;
			if (versX > 0.f) {
				const float32 maxi = (float32)largeurImage - marge - 12.f * u - largeurTexte;
				if (bout > maxi)
					bout = maxi > px + 16.f * u ? maxi : px + 16.f * u;
			} else if (versX < 0.f) {
				const float32 mini = marge + 12.f * u + largeurTexte;
				if (bout < mini)
					bout = mini < px - 16.f * u ? mini : px - 16.f * u;
			}
			return bout;
		}

		void CheminRendu(const char *travail, int32 groupe, int32 image, char *out, usize cap) {
			NkSnprintf(out, cap, "%s/rendus/s%d_f%05d.png", travail, (int)(groupe + 1), (int)image);
		}

		bool EcrireListeAtelier(const Gabarit &g, const char *travail, NkString &erreur, int32 pas) {
			char b[1024];
			NkSnprintf(b, sizeof(b), "%s/rendus", travail);
			if (!NkDirectory::CreateRecursive(b)) {
				erreur = NkString("dossier de travail impossible a creer");
				return false;
			}
			NkString liste(
				"# Liste de l'atelier de NKCraft ecrite par NkExplique (ne pas modifier a la main : regenerer)\n");
			const int32 total = ImagesTotales(g);
			int32 vues = 0;
			for (usize k = 0; k < g.groupes.Size(); ++k) {
				const Groupe &gr = g.groupes[k];
				const char *noms[8] = {};
				const int32 np = Parties(gr, noms);
				if (np < 0) {
					NkSnprintf(b, sizeof(b), "la scene %s fait bouger plus de 8 parties distinctes (borne d'une vue)",
							   gr.scene.CStr());
					erreur = NkString(b);
					return false;
				}
				NkSnprintf(b, sizeof(b), "objet %s %s/rendus/s%d\n", CheminAbsolu(gr.scene.CStr()).CStr(),
						   CheminAbsolu(travail).CStr(), (int)(k + 1));
				liste += b;
				for (int32 i = 0; i < total; ++i) {
					const Instant in = InstantDe(g, i);
					if (g.plans[(usize)in.plan].groupe != (int32)k || (pas > 1 && i % pas != 0))
						continue;
					float32 oe[3], ci[3], fo = 50.f;
					CameraA(gr, in.t, oe, ci, fo);
					NkSnprintf(b, sizeof(b), "camera f%05d %.4f %.4f %.4f %.4f %.4f %.4f focale %.3f", (int)i,
							   (double)oe[0], (double)oe[1], (double)oe[2], (double)ci[0], (double)ci[1], (double)ci[2],
							   (double)fo);
					liste += b;
					// MUTATION liste-sans-decaler : les vues ne portent aucun décalage (le banc doit le voir)
					for (int32 q = 0; q < np && !Mute("liste-sans-decaler"); ++q) {
						float32 d[3];
						DecalageA(gr, noms[q], in.t, d);
						if (Absolu(d[0]) < 1e-5f && Absolu(d[1]) < 1e-5f && Absolu(d[2]) < 1e-5f)
							continue;
						NkSnprintf(b, sizeof(b), " decaler %s %.5f %.5f %.5f", noms[q], (double)d[0], (double)d[1],
								   (double)d[2]);
						liste += b;
					}
					liste += "\n";
					++vues;
				}
			}
			NkSnprintf(b, sizeof(b), "%s/atelier.txt", travail);
			if (!NkFile::WriteAllText(b, liste.CStr())) {
				erreur = NkString("atelier.txt impossible a ecrire");
				return false;
			}
			// les réglages de la course : taille de sortie, fond et sol de la scène (linéaires)
			char env[1024];
			if (g.atelierSolActif)
				NkSnprintf(env, sizeof(env),
						   "export NK_ATELIER_TAILLE=%dx%d\nexport NK_ATELIER_FOND=%.4f,%.4f,%.4f\nexport "
						   "NK_ATELIER_SOL=%.4f,%.4f,%.4f\n",
						   (int)g.l, (int)g.h, (double)g.atelierFond[0], (double)g.atelierFond[1],
						   (double)g.atelierFond[2], (double)g.atelierSol[0], (double)g.atelierSol[1],
						   (double)g.atelierSol[2]);
			else
				NkSnprintf(
					env, sizeof(env),
					"export NK_ATELIER_TAILLE=%dx%d\nexport NK_ATELIER_FOND=%.4f,%.4f,%.4f\nexport NK_ATELIER_SOL=0\n",
					(int)g.l, (int)g.h, (double)g.atelierFond[0], (double)g.atelierFond[1], (double)g.atelierFond[2]);
			NkSnprintf(b, sizeof(b), "%s/atelier.env", travail);
			if (!NkFile::WriteAllText(b, env)) {
				erreur = NkString("atelier.env impossible a ecrire");
				return false;
			}
			NkPrintfOutput("[NkExplique] liste de l'atelier : %d groupe(s) de scene, %d vue(s) sur %d image(s) -> "
						   "%s/atelier.txt\n",
						   (int)g.groupes.Size(), vues, total, travail);
			return true;
		}

		bool Compositeur::Ouvrir(const Gabarit &gab, NkString &erreur) {
			g = &gab;
			if (!ChargerPolice(texte, gab.policeTexte.CStr()) || !ChargerPolice(grasse, gab.policeGrasse.CStr()) ||
				!ChargerPolice(code, gab.policeCode.CStr())) {
				erreur = NkString("une police est illisible (texte, grasse ou code)");
				return false;
			}
			grasseSimulee = MemeNom(gab.policeTexte.CStr(), gab.policeGrasse.CStr());
			derniere.Creer(gab.l, gab.h);
			avantFondu.Creer(gab.l, gab.h);
			degrade.Creer(gab.l, gab.h);
			Degrade(degrade, gab.fondHaut, gab.fondBas);
			return true;
		}

		bool Compositeur::Composer(int32 image, const char *rendu3D, Image &im) {
			const Gabarit &G = *g;
			const Instant in = InstantDe(G, image);
			const Plan &pl = G.plans[(usize)in.plan];
			// le fondu d'entrée d'un plan part de la dernière image du plan d'avant
			if (in.plan != planCourant) {
				if (planCourant >= 0 && pl.fondu > 0.f)
					avantFondu.px = derniere.px;
				planCourant = in.plan;
			}
			// 1. le fond : le rendu 3D de l'atelier, ou le dégradé
			if (rendu3D) {
				if (!PoserPng(im, rendu3D)) {
					NkPrintfOutput("[NkExplique] ECHEC : rendu 3D illisible ou d'une autre taille : %s\n", rendu3D);
					return false;
				}
				// (24/12) sans sol, le fond du rendu est uni : sa couleur (lue au coin haut gauche, après la conversion
				// du moteur) est remplacée par le dégradé du gabarit. Les bords des objets gardent leur mélange avec le
				// fond uni : il est choisi proche du dégradé (atelier_fond), le liseré ne se voit pas.
				// MUTATION fond-uni : le remplacement n'a pas lieu (le banc doit le voir)
				if (!G.atelierSolActif && !Mute("fond-uni")) {
					const uint8 *c0 = im.P(0, 0);
					const int32 r0 = c0[0], v0 = c0[1], b0 = c0[2];
					for (int32 y = 0; y < im.h; ++y)
						for (int32 x = 0; x < im.l; ++x) {
							uint8 *p = im.P(x, y);
							const int32 dr = p[0] - r0, dv = p[1] - v0, db = p[2] - b0;
							if (dr <= 3 && dr >= -3 && dv <= 3 && dv >= -3 && db <= 3 && db >= -3) {
								const uint8 *q = degrade.P(x, y);
								p[0] = q[0];
								p[1] = q[1];
								p[2] = q[2];
							}
						}
				}
			} else
				Degrade(im, G.fondHaut, G.fondBas);
			Vignette(im, G.vignette);
			const Groupe *gr = pl.groupe >= 0 ? &G.groupes[(usize)pl.groupe] : nullptr;
			float32 oe[3] = {0.f, 0.f, 0.f}, ci[3] = {0.f, 0.f, 0.f}, fo = 50.f;
			if (gr)
				CameraA(*gr, in.t, oe, ci, fo);
			// les tailles du gabarit sont écrites pour un petit côté de 1080 px : elles suivent le format
			const float32 u = (float32)(G.l < G.h ? G.l : G.h) / 1080.f;
			const Couleur blanc = Rvb(0xF2, 0xF2, 0xF2), sombre = Rvb(0x10, 0x12, 0x14);
			// 2. les éléments, dans l'ordre du gabarit
			for (usize ei = 0; ei < pl.elements.Size(); ++ei) {
				const Element &e = pl.elements[ei];
				if (e.genre == Genre::Etiquette) {
					const float32 op = Presence(e, in.tPlan, 0.25f, 0.2f);
					if (op <= 0.f || !gr)
						continue;
					float32 a[3] = {e.ancre[0], e.ancre[1], e.ancre[2]};
					if (e.suit[0]) {
						float32 d[3];
						DecalageA(*gr, e.suit, in.t, d);
						for (int32 k = 0; k < 3; ++k)
							a[k] += d[k];
					}
					float32 px = 0.f, py = 0.f;
					if (!Projeter(oe, ci, fo, G.l, G.h, a, px, py))
						continue;
					const float32 taille = 34.f * u;
					// (24/12) « Titre · suite » s'écrit sur deux lignes : le titre en gras, la suite plus petite et
					// grise dessous (un bloc étroit, qui tient à côté de la pile au format vertical)
					char titre[160], suite[160];
					titre[0] = suite[0] = 0;
					{
						const char *s = e.texte.CStr();
						const char *sep = nullptr;
						for (const char *c = s; *c; ++c)
							if (c[0] == ' ' && (uint8)c[1] == 0xC2 && (uint8)c[2] == 0xB7 && c[3] == ' ') {
								sep = c;
								break;
							}
						if (sep) {
							usize n = (usize)(sep - s);
							if (n > sizeof(titre) - 1)
								n = sizeof(titre) - 1;
							for (usize k = 0; k < n; ++k)
								titre[k] = s[k];
							titre[n] = 0;
							NkSnprintf(suite, sizeof(suite), "%s", sep + 4);
						}
					}
					// la largeur du texte, pour que le trait lui laisse la place
					float32 largeurTexte = 0.f;
					if (titre[0] && suite[0]) {
						const float32 l1 = LargeurTexte(grasse, taille, titre),
									  l2 = LargeurTexte(texte, 27.f * u, suite);
						largeurTexte = l1 > l2 ? l1 : l2;
					} else
						largeurTexte = LargeurTexte(grasse, taille, e.texte.CStr());
					// le trait se trace de l'ancre vers le texte pendant l'entrée. (24/12) Il RACCOURCIT quand le texte
					// sortirait de l'image de son côté (au plus court : 16 px pour 1080) ; sans cela le texte, rangé
					// contre la marge, se posait SUR le trait (constaté sur « Noge » pendant le zoom des applications)
					const float32 bout = BoutDuTrait(px, e.vers[0], u, G.l, largeurTexte);
					const float32 trace = Doux((in.tPlan - e.t0) / 0.3f);
					const float32 qx = px + (bout - px) * trace, qy = py + e.vers[1] * u * trace;
					Trait(im, px, py, qx, qy, 2.2f * u, blanc, 0.85f * op);
					Disque(im, px, py, 6.f * u, blanc, op);
					Disque(im, px, py, 3.f * u, sombre, op);
					if (titre[0] && suite[0]) {
						const float32 taille2 = 27.f * u, pas = 36.f * u;
						const float32 l1 = LargeurTexte(grasse, taille, titre),
									  l2 = LargeurTexte(texte, taille2, suite);
						const float32 lb = l1 > l2 ? l1 : l2;
						const bool centreB = e.vers[0] == 0.f && e.vers[1] != 0.f;
						const bool gauche = !centreB && e.vers[0] < 0.f;
						float32 bx = centreB ? qx - 0.5f * lb : (gauche ? qx - 12.f * u - lb : qx + 12.f * u);
						float32 y1 = qy - 4.f * u;
						if (centreB)
							y1 = e.vers[1] > 0.f ? qy + 12.f * u + 0.76f * taille
												 : qy - 12.f * u - 0.22f * taille2 - pas;
						const float32 marge = 24.f * u;
						if (bx + lb > (float32)G.l - marge)
							bx = (float32)G.l - marge - lb;
						if (bx < marge)
							bx = marge;
						// chaque ligne s'aligne sur le côté du trait (à droite du bloc quand le texte est à gauche)
						const float32 x1 = centreB ? bx + 0.5f * (lb - l1) : (gauche ? bx + lb - l1 : bx);
						const float32 x2 = centreB ? bx + 0.5f * (lb - l2) : (gauche ? bx + lb - l2 : bx);
						const Couleur c1 =
							(e.couleur.r == 255 && e.couleur.g == 255 && e.couleur.b == 255) ? blanc : e.couleur;
						PeindreTexte(im, grasse, taille, x1, y1, titre, c1, op * trace, grasseSimulee ? 1 : 0);
						PeindreTexte(im, texte, taille2, x2, y1 + pas, suite, G.motsPasses, op * trace, 0);
						continue;
					}
					const float32 lt = LargeurTexte(grasse, taille, e.texte.CStr());
					float32 tx = e.vers[0] >= 0.f ? qx + 12.f * u : qx - 12.f * u - lt;
					float32 ty = qy + 0.34f * taille; // la ligne de base : le texte à côté du bout du trait
					// (24/12) `vers 0 <dy>` : un trait vertical, le texte centré au-dessus ou au-dessous de son bout
					// (utile au format vertical, où la place manque sur les côtés)
					const bool centre = e.vers[0] == 0.f && e.vers[1] != 0.f;
					if (centre) {
						tx = qx - 0.5f * lt;
						ty = e.vers[1] > 0.f ? qy + 12.f * u + 0.76f * taille : qy - 12.f * u - 0.22f * taille;
					}
					// le texte ne sort pas de l'image : il passe de l'autre côté du trait, puis se range contre la
					// marge
					const float32 marge = 24.f * u;
					if (!centre && tx + lt > (float32)G.l - marge && e.vers[0] >= 0.f)
						tx = qx - 12.f * u - lt;
					else if (!centre && tx < marge && e.vers[0] < 0.f)
						tx = qx + 12.f * u;
					if (tx + lt > (float32)G.l - marge)
						tx = (float32)G.l - marge - lt;
					if (tx < marge)
						tx = marge;
					const Couleur ct =
						(e.couleur.r == 255 && e.couleur.g == 255 && e.couleur.b == 255) ? blanc : e.couleur;
					PeindreTexte(im, grasse, taille, tx, ty, e.texte.CStr(), ct, op * trace, grasseSimulee ? 1 : 0);
				} else if (e.genre == Genre::Pastille) {
					const float32 op = Presence(e, in.tPlan, 0.25f, 0.2f);
					if (op <= 0.f)
						continue;
					const float32 taille = 36.f * u;
					const float32 lt = LargeurTexte(grasse, taille, e.texte.CStr());
					const float32 hh = 72.f * u, ll = lt + 64.f * u;
					const float32 monte =
						(1.f - Doux((in.tPlan - e.t0) / 0.3f)) * 20.f * u; // une entrée qui monte un peu
					const float32 x0 = e.x - 0.5f * ll, y0 = e.y - 0.5f * hh + monte;
					RectangleArrondi(im, x0, y0, x0 + ll, y0 + hh, 0.5f * hh, sombre, 0.88f, e.couleur, 3.f * u, op);
					PeindreTexte(im, grasse, taille, x0 + 32.f * u, y0 + 0.5f * hh + 0.36f * taille, e.texte.CStr(),
								 e.couleur, op, grasseSimulee ? 1 : 0);
				} else if (e.genre == Genre::Code) {
					const float32 op = Presence(e, in.tPlan, 0.35f, 0.25f);
					if (op <= 0.f)
						continue;
					const float32 monte = (1.f - Doux((in.tPlan - e.t0) / 0.35f)) * 36.f * u;
					const float32 x0 = e.x, y0 = e.y + monte;
					// le texte grandit pour remplir la largeur de la carte (de 22 à 44 px pour 1080), et la carte se
					// resserre sur ses lignes : sa hauteur écrite est un plafond
					float32 large = LargeurTexte(code, 31.f * u, e.texte.CStr()) * (27.f / 31.f);
					for (usize k = 0; k < e.lignes.Size(); ++k) {
						const float32 lk = LargeurTexte(code, 27.f * u, e.lignes[k].CStr());
						if (lk > large)
							large = lk;
					}
					float32 s = large > 0.f ? (e.l - 72.f * u) / large : 1.f;
					if (s > 44.f / 27.f)
						s = 44.f / 27.f;
					if (s < 22.f / 27.f)
						s = 22.f / 27.f;
					float32 hc =
						(122.f + 40.f * (float32)(e.lignes.Size() > 0 ? e.lignes.Size() - 1 : 0) + 44.f) * u * s;
					if (hc > e.h)
						hc = e.h;
					RectangleArrondi(im, x0, y0, x0 + e.l, y0 + hc, 24.f * u, Rvb(0xE9, 0xE6, 0xDF), 1.f, e.couleur,
									 4.5f * u, op);
					PeindreTexte(im, code, 31.f * u * s, x0 + 36.f * u, y0 + 64.f * u * s, e.texte.CStr(), e.couleur,
								 op, 1);
					float32 base = y0 + 122.f * u * s;
					for (usize k = 0; k < e.lignes.Size() && base < y0 + hc - 20.f * u * s; ++k) {
						PeindreLigneCode(im, code, 27.f * u * s, x0 + 36.f * u, base, e.lignes[k].CStr(), op);
						base += 40.f * u * s;
					}
				} else { // Dit : les mots, le courant surligné dans un cadre à poignées d'angle
					if (in.tPlan < e.t0 || in.tPlan >= e.t1)
						continue;
					Mots m;
					CouperMots(e, m);
					const int32 k = MotCourant(m, in.tPlan);
					if (k < 0)
						continue;
					const float32 taille = G.motsTaille, espace = 0.28f * taille;
					const int32 gras = grasseSimulee ? 1 : 0;
					// le morceau du mot courant (les mots de même numéro de morceau, consécutifs)
					const int32 mc = m.morceau[(usize)k];
					usize premier = (usize)k, dernier = (usize)k + 1;
					while (premier > 0 && m.morceau[premier - 1] == mc)
						--premier;
					while (dernier < m.mots.Size() && m.morceau[dernier] == mc)
						++dernier;
					NkVector<float32> largeur;
					for (usize i = premier; i < dernier; ++i) {
						const float32 lr = LargeurTexte(texte, taille, m.mots[i].CStr());
						const float32 lg = LargeurTexte(grasse, taille, m.mots[i].CStr()) + 2.f * (float32)gras;
						largeur.PushBack(lr > lg ? lr : lg);
					}
					// coupé en lignes qui tiennent dans la largeur : on montre celle du mot courant
					const float32 maxi = (float32)G.l - 120.f * u;
					usize debutLigne = premier, finLigne = premier;
					float32 lLigne = 0.f;
					for (usize i = premier; i < dernier; ++i) {
						const float32 w = largeur[i - premier];
						const float32 avec = lLigne > 0.f ? lLigne + espace + w : w;
						if (avec > maxi && lLigne > 0.f) {
							if ((usize)k < i)
								break; // le mot courant est dans la ligne en cours : elle est complète
							debutLigne = i;
							lLigne = w;
						} else
							lLigne = avec;
						finLigne = i + 1;
					}
					float32 x = 0.5f * ((float32)G.l - lLigne);
					for (usize i = debutLigne; i < finLigne && (int32)i <= k; ++i) {
						const float32 w = largeur[i - premier];
						if ((int32)i == k) {
							// le cadre et ses quatre poignées, puis le mot en gras
							const float32 pad = 10.f * u, poignee = 6.5f * u;
							// le trait garde au moins 1,5 pixel : plus fin, il se fond dans le fond aux petits formats
							const float32 epCadre = 2.2f * u < 1.5f ? 1.5f : 2.2f * u;
							const float32 epPoignee = 2.f * u < 1.5f ? 1.5f : 2.f * u;
							const float32 bx0 = x - pad, bx1 = x + w + pad;
							const float32 by0 = G.motsY - 0.76f * taille - pad, by1 = G.motsY + 0.22f * taille + pad;
							// MUTATION cadre-muet : le cadre n'est pas peint (le banc doit le voir)
							if (!Mute("cadre-muet")) {
								Cadre(im, bx0, by0, bx1, by1, epCadre, G.cadre, 1.f);
								const float32 cx[2] = {bx0, bx1}, cy[2] = {by0, by1};
								for (int32 a = 0; a < 2; ++a)
									for (int32 b2 = 0; b2 < 2; ++b2) {
										Remplir(im, cx[a] - poignee, cy[b2] - poignee, cx[a] + poignee,
												cy[b2] + poignee, sombre, 1.f);
										Cadre(im, cx[a] - poignee, cy[b2] - poignee, cx[a] + poignee, cy[b2] + poignee,
											  epPoignee, G.cadre, 1.f);
									}
							}
							PeindreTexte(im, grasse, taille, x + (float32)gras, G.motsY, m.mots[i].CStr(),
										 G.motsCourant, 1.f, gras);
						} else
							PeindreTexte(im, texte, taille, x, G.motsY, m.mots[i].CStr(), G.motsPasses, 1.f, 0);
						x += w + espace;
					}
				}
			}
			// 3. le fondu d'entrée du plan
			if (pl.fondu > 0.f && in.tPlan < pl.fondu && in.plan > 0)
				Fondu(im, avantFondu, 1.f - Doux(in.tPlan / pl.fondu));
			derniere.px = im.px;
			return true;
		}

		int32 Monter(const Gabarit &g, const char *travail, const OptionsMontage &o) {
			Compositeur c;
			NkString err;
			if (!c.Ouvrir(g, err)) {
				NkPrintfOutput("[NkExplique] ECHEC : %s\n", err.CStr());
				return 2;
			}
			int32 total = ImagesTotales(g);
			// MUTATION une-image-de-moins : la vidéo perd sa dernière image (le banc doit le voir)
			if (Mute("une-image-de-moins"))
				total -= 1;
			if (o.images.CStr()[0])
				(void)NkDirectory::CreateRecursive(o.images.CStr());
			media::NkH264Encoder enc;
			const bool encoder = o.encoder && o.seule < 0;
			const NkString film = CheminFilm(g, travail); // (24/12) un nom relatif va dans le dossier de travail
			if (encoder && !enc.Open(film.CStr(), g.l, g.h, g.ips, 1, g.qp, g.ips)) {
				NkPrintfOutput("[NkExplique] ECHEC : encodeur (%s, %dx%d)\n", film.CStr(), g.l, g.h);
				return 2;
			}
			// la planche : 12 images régulièrement espacées, au quart : 4 colonnes en vertical, 3 en horizontal
			const int32 nPl = 12, colonnes = g.l < g.h ? 4 : 3;
			const int32 vl = g.l / 4, vh = g.h / 4;
			Image planche;
			if (o.planche.CStr()[0])
				planche.Creer(colonnes * vl, ((nPl + colonnes - 1) / colonnes) * vh);
			Image im;
			im.Creer(g.l, g.h);
			char chemin[1024];
			int32 code = 0;
			int32 dernierPlan = -1;
			// (une image seule, pour un aperçu : elle est composée sans les précédentes ; un fondu d'entrée y part du
			// noir)
			for (int32 i = 0; i < total && code == 0; ++i) {
				if (o.seule >= 0 && i != o.seule)
					continue;
				const Instant in = InstantDe(g, i);
				const Plan &pl = g.plans[(usize)in.plan];
				const char *rendu = nullptr;
				if (pl.groupe >= 0 && !o.sans3D) {
					CheminRendu(travail, pl.groupe, i, chemin, sizeof(chemin));
					rendu = chemin;
				}
				if (!c.Composer(i, rendu, im)) {
					code = 2;
					break;
				}
				if (in.plan != dernierPlan) {
					NkPrintfOutput("[NkExplique] plan %d « %s » : depuis l'image %d (%.2f s)\n", (int)(in.plan + 1),
								   pl.nom, (int)i, (double)in.t);
					dernierPlan = in.plan;
				}
				if (o.images.CStr()[0] && (o.seule < 0 || i == o.seule)) {
					char ci[1024];
					NkSnprintf(ci, sizeof(ci), "%s/img_%05d.png", o.images.CStr(), (int)i);
					if (!EcrirePng(im, ci)) {
						NkPrintfOutput("[NkExplique] ECHEC : image %s\n", ci);
						code = 2;
					}
				}
				if (encoder && !enc.WriteFrame(&im.px[0], media::NkVideoInputFormat::NK_VideoInputFormat_RGB24)) {
					NkPrintfOutput("[NkExplique] ECHEC : encodage de l'image %d\n", (int)i);
					code = 2;
				}
				if (planche.l > 0)
					for (int32 q = 0; q < nPl; ++q) {
						const int32 voulue = (int32)(((float32)q + 0.5f) * (float32)total / (float32)nPl);
						if (voulue == i)
							Reduire(im, planche, (q % colonnes) * vl, (q / colonnes) * vh, vl, vh);
					}
			}
			if (encoder && !enc.Close() && code == 0) {
				NkPrintfOutput("[NkExplique] ECHEC : fermeture du mp4\n");
				code = 2;
			}
			if (code == 0 && planche.l > 0 && !EcrirePng(planche, o.planche.CStr())) {
				NkPrintfOutput("[NkExplique] ECHEC : planche %s\n", o.planche.CStr());
				code = 2;
			}
			if (code == 0)
				NkPrintfOutput("[NkExplique] OK : %d image(s), %.3f s, %dx%d a %d ips%s%s\n", total,
							   (double)total / (double)Maxi(1, g.ips), g.l, g.h, g.ips, encoder ? " -> " : "",
							   encoder ? film.CStr() : "");
			return code;
		}

	} // namespace explique
} // namespace nkentseu
