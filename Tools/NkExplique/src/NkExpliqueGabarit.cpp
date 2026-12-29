// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// Tools/NkExplique/src/NkExpliqueGabarit.cpp : la lecture du gabarit .nkexplique (voir NkExpliqueGabarit.h et le
// README.md de l'outil pour le format).
// =============================================================================
#include "NkExpliqueGabarit.h"
#include "NkExpliqueMutation.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace explique {

		namespace {

			bool Egal(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			void Copier(char *dst, usize cap, const char *src) {
				usize i = 0;
				for (; src[i] && i + 1 < cap; ++i)
					dst[i] = src[i];
				dst[i] = 0;
			}

			int32 Hex(char c) {
				if (c >= '0' && c <= '9')
					return c - '0';
				if (c >= 'a' && c <= 'f')
					return c - 'a' + 10;
				if (c >= 'A' && c <= 'F')
					return c - 'A' + 10;
				return -1;
			}

			// Découpe une ligne en mots ; « "..." » garde les espaces ; « # » hors guillemets finit la ligne.
			void Decouper(const char *l, NkVector<NkString> &mots) {
				char mot[1024];
				while (*l) {
					while (*l == ' ' || *l == '\t')
						++l;
					if (!*l || *l == '#')
						return;
					int32 n = 0;
					if (*l == '"') {
						++l;
						while (*l && *l != '"' && n < 1023)
							mot[n++] = *l++;
						if (*l == '"')
							++l;
					} else {
						while (*l && *l != ' ' && *l != '\t' && n < 1023)
							mot[n++] = *l++;
					}
					mot[n] = 0;
					mots.PushBack(NkString(mot));
				}
			}

			bool Absolu(const char *p) {
				return p[0] == '/' || p[0] == '\\' || (p[0] && p[1] == ':');
			}

			NkString Resoudre(const NkString &dossier, const char *chemin) {
				if (Absolu(chemin) || dossier.CStr()[0] == 0)
					return NkString(chemin);
				NkString r(dossier);
				r += "/";
				r += chemin;
				return r;
			}

			/// Le contexte de lecture : la ligne courante et l'erreur à écrire.
			struct Lecture {
					int32 ligne = 0;
					NkString *erreur = nullptr;
					bool Refuser(const char *raison) {
						char b[512];
						NkSnprintf(b, sizeof(b), "ligne %d : %s", (int)ligne, raison);
						*erreur = NkString(b);
						return false;
					}
			};

			bool Nombres(const NkVector<NkString> &m, usize depuis, usize combien, float32 *out) {
				if (m.Size() < depuis + combien)
					return false;
				for (usize i = 0; i < combien; ++i)
					if (!LireNombre(m[depuis + i].CStr(), out[i]))
						return false;
				return true;
			}

			// Une position ou une taille en pixels, ou en pour cent de `reference` (« 50% » : la moitié) : une même ligne
			// sert alors aux deux formats.
			bool Position(const char *s, float32 reference, float32 &v) {
				char b[64];
				usize n = 0;
				while (s[n] && n + 1 < sizeof(b)) {
					b[n] = s[n];
					++n;
				}
				b[n] = 0;
				if (n > 1 && b[n - 1] == '%') {
					b[n - 1] = 0;
					float32 p = 0.f;
					if (!LireNombre(b, p))
						return false;
					v = p * 0.01f * reference;
					return true;
				}
				return LireNombre(b, v);
			}

			// Le nom du film d'un format : « video.mp4 » devient « video_vertical.mp4 ».
			NkString AvecFormat(const NkString &sortie, const char *format) {
				const char *s = sortie.CStr();
				int32 point = -1;
				for (int32 i = 0; s[i]; ++i) {
					if (s[i] == '.')
						point = i;
					else if (s[i] == '/' || s[i] == '\\')
						point = -1;
				}
				char b[1024];
				if (point < 0)
					NkSnprintf(b, sizeof(b), "%s_%s", s, format);
				else
					NkSnprintf(b, sizeof(b), "%.*s_%s%s", (int)point, s, format, s + point);
				return NkString(b);
			}

		} // namespace

		Gabarit::Gabarit() {
			fondHaut.r = 0x0B;
			fondHaut.g = 0x0C;
			fondHaut.b = 0x0E;
			fondBas.r = 0x1E;
			fondBas.g = 0x20;
			fondBas.b = 0x24;
			policeTexte = "inter";
			policeGrasse = "inter";
			policeCode = "cousine";
			motsPasses.r = motsPasses.g = motsPasses.b = 0x9A;
			cadre.r = 0xC8;
			cadre.g = 0x88;
			cadre.b = 0x5A;
		}

		bool LireNombre(const char *s, float32 &v) {
			const char *d = s;
			float32 signe = 1.f;
			if (*d == '-') {
				signe = -1.f;
				++d;
			} else if (*d == '+')
				++d;
			bool chiffre = false;
			float32 x = 0.f;
			while (*d >= '0' && *d <= '9') {
				x = x * 10.f + (float32)(*d++ - '0');
				chiffre = true;
			}
			if (*d == '.' || *d == ',') {
				++d;
				float32 k = 0.1f;
				while (*d >= '0' && *d <= '9') {
					x += k * (float32)(*d++ - '0');
					k *= 0.1f;
					chiffre = true;
				}
			}
			if (!chiffre || *d != 0)
				return false;
			v = signe * x;
			return true;
		}

		bool LireCouleur(const char *s, Couleur &c) {
			int32 n = 0;
			while (s[n])
				++n;
			if (n != 6 && n != 8)
				return false;
			int32 v[4] = {0, 0, 0, 255};
			for (int32 i = 0; i < n / 2; ++i) {
				const int32 a = Hex(s[2 * i]), b = Hex(s[2 * i + 1]);
				if (a < 0 || b < 0)
					return false;
				v[i] = a * 16 + b;
			}
			c.r = (uint8)v[0];
			c.g = (uint8)v[1];
			c.b = (uint8)v[2];
			c.a = (uint8)v[3];
			return true;
		}

		bool LireGabarit(const char *chemin, Gabarit &g, NkString &erreur, const char *formatVoulu) {
			const NkString texte = NkFile::ReadAllText(chemin);
			Lecture L;
			L.erreur = &erreur;
			if (texte.CStr()[0] == 0)
				return L.Refuser("gabarit illisible ou vide");
			// le dossier du gabarit : les chemins relatifs s'y résolvent
			{
				char d[512];
				Copier(d, sizeof(d), chemin);
				int32 dernier = -1;
				for (int32 i = 0; d[i]; ++i)
					if (d[i] == '/' || d[i] == '\\')
						dernier = i;
				if (dernier >= 0)
					d[dernier] = 0;
				else
					d[0] = 0;
				g.dossier = NkString(d);
			}
			NkString sceneCourante; // la scène du plan d'avant (un plan sans « scene » la garde)
			float32 temps = 0.f;
			Element *code = nullptr; // la carte de code qui reçoit les lignes « | »
			bool sauterCode = false; // les lignes « | » d'une carte d'un AUTRE format
			bool formatChoisi = false;
			const char *c = texte.CStr();
			while (*c) {
				++L.ligne;
				char l[2048];
				usize n = 0;
				while (*c && *c != '\n') {
					if (n + 1 < sizeof(l) && *c != '\r')
						l[n++] = *c;
					++c;
				}
				l[n] = 0;
				if (*c == '\n')
					++c;
				// une ligne de code : « | texte » (l'espace après la barre est mangée, le reste est gardé tel quel)
				{
					const char *q = l;
					while (*q == ' ' || *q == '\t')
						++q;
					if (*q == '|') {
						if (sauterCode)
							continue;
						if (!code)
							return L.Refuser("une ligne « | » hors d'une carte « code »");
						++q;
						if (*q == ' ')
							++q;
						code->lignes.PushBack(NkString(q));
						continue;
					}
				}
				NkVector<NkString> m;
				Decouper(l, m);
				if (m.Size() == 0)
					continue;
				Element *codeAvant = code; // la carte de CE format juste au-dessus (voir les cartes d'un autre format)
				code = nullptr;
				sauterCode = false;
				// (24/12/2026) le préfixe de format « <nom>: » : la ligne ne vaut que pour ce format
				{
					const char *p0 = m[0].CStr();
					usize lp = 0;
					while (p0[lp])
						++lp;
					if (lp > 1 && p0[lp - 1] == ':') {
						char nom[32];
						Copier(nom, sizeof(nom) < lp ? sizeof(nom) : lp, p0); // sans les deux-points
						bool connu = false;
						for (usize k = 0; k < g.formats.Size(); ++k)
							if (Egal(g.formats[k].nom, nom))
								connu = true;
						if (!connu)
							return L.Refuser("préfixe de format inconnu (déclarer d'abord « format <nom> L H ips »)");
						if (!Egal(nom, g.format)) {
							// les lignes « | » qui suivent des cartes consécutives (une par format) valent pour chacune :
							// la carte d'un autre format les laisse à celle de ce format écrite juste avant, s'il y en a une
							const bool estCode = m.Size() > 1 && Egal(m[1].CStr(), "code");
							if (estCode && codeAvant)
								code = codeAvant;
							else
								sauterCode = estCode;
							continue;
						}
						// la suite de la ligne, après le préfixe
						const char *q = l;
						while (*q == ' ' || *q == '\t')
							++q;
						while (*q && *q != ':')
							++q;
						if (*q == ':')
							++q;
						m.Clear();
						Decouper(q, m);
						if (m.Size() == 0)
							continue;
					}
				}
				const char *v = m[0].CStr();
				Plan *plan = g.plans.Size() > 0 ? &g.plans[g.plans.Size() - 1] : nullptr;
				if (Egal(v, "format")) {
					// `format <nom> L H ips` (plusieurs formats) ou `format L H ips` (un seul, nommé « unique »)
					Format fm;
					usize i0 = 1;
					float32 f[3];
					if (m.Size() == 5) {
						Copier(fm.nom, sizeof(fm.nom), m[1].CStr());
						i0 = 2;
					} else
						Copier(fm.nom, sizeof(fm.nom), "unique");
					if (!Nombres(m, i0, 3, f) || f[0] < 16.f || f[1] < 16.f || f[2] < 1.f || f[0] > 4096.f || f[1] > 4096.f)
						return L.Refuser("« format » attend [nom] <largeur> <hauteur> <images par seconde>");
					if (plan)
						return L.Refuser("« format » se déclare avant le premier plan");
					fm.l = (int32)f[0];
					fm.h = (int32)f[1];
					fm.ips = (int32)f[2];
					if ((fm.l & 1) || (fm.h & 1))
						return L.Refuser("« format » : largeur et hauteur paires (l'encodage 4:2:0 l'exige)");
					g.formats.PushBack(fm);
					const bool voulu = (formatVoulu && formatVoulu[0]) ? Egal(formatVoulu, fm.nom) : !formatChoisi;
					if (voulu && !formatChoisi) {
						formatChoisi = true;
						g.l = fm.l;
						g.h = fm.h;
						g.ips = fm.ips;
						Copier(g.format, sizeof(g.format), fm.nom);
					}
				} else if (Egal(v, "qualite")) {
					float32 f = 0.f;
					if (!Nombres(m, 1, 1, &f) || f < 0.f || f > 51.f)
						return L.Refuser("« qualite » attend un qp entre 0 et 51");
					g.qp = (int32)f;
				} else if (Egal(v, "sortie")) {
					if (m.Size() < 2)
						return L.Refuser("« sortie » attend <chemin.mp4>");
					// (24/12) un nom relatif ne se résout plus dans le dossier du gabarit (le film tombait dans le dépôt) :
					// CheminFilm le place dans le dossier de travail
					// g.sortie = Resoudre(g.dossier, m[1].CStr());
					g.sortieRelative = !Absolu(m[1].CStr());
					g.sortie = m[1];
				} else if (Egal(v, "fond")) {
					if (m.Size() < 3 || !LireCouleur(m[1].CStr(), g.fondHaut) || !LireCouleur(m[2].CStr(), g.fondBas))
						return L.Refuser("« fond » attend <RRGGBB haut> <RRGGBB bas>");
				} else if (Egal(v, "vignette")) {
					if (!Nombres(m, 1, 1, &g.vignette) || g.vignette < 0.f || g.vignette > 1.f)
						return L.Refuser("« vignette » attend une force entre 0 et 1");
				} else if (Egal(v, "polices")) {
					if (m.Size() < 4)
						return L.Refuser("« polices » attend <texte> <grasse> <code> (inter, cousine ou un chemin)");
					const char *p[3] = {m[1].CStr(), m[2].CStr(), m[3].CStr()};
					NkString *dst[3] = {&g.policeTexte, &g.policeGrasse, &g.policeCode};
					for (int32 i = 0; i < 3; ++i)
						*dst[i] = (Egal(p[i], "inter") || Egal(p[i], "cousine")) ? NkString(p[i]) : Resoudre(g.dossier, p[i]);
				} else if (Egal(v, "mots")) {
					float32 f[2];
					if (m.Size() < 6 || !Position(m[1].CStr(), (float32)g.h, f[0]) || !LireNombre(m[2].CStr(), f[1]) ||
						!LireCouleur(m[3].CStr(), g.motsPasses) ||
						!LireCouleur(m[4].CStr(), g.motsCourant) || !LireCouleur(m[5].CStr(), g.cadre))
						return L.Refuser("« mots » attend <y> <taille> <RRGGBB passés> <RRGGBB courant> <RRGGBB cadre>");
					g.motsY = f[0];
					g.motsTaille = f[1];
				} else if (Egal(v, "atelier_fond")) {
					if (!Nombres(m, 1, 3, g.atelierFond))
						return L.Refuser("« atelier_fond » attend r g b (linéaires, 0 à 1)");
				} else if (Egal(v, "atelier_sol")) {
					if (m.Size() == 2 && Egal(m[1].CStr(), "aucun"))
						g.atelierSolActif = false;
					else if (!Nombres(m, 1, 3, g.atelierSol))
						return L.Refuser("« atelier_sol » attend r g b (linéaires, 0 à 1) ou « aucun »");
				} else if (Egal(v, "plan")) {
					Plan p;
					p.ligne = L.ligne;
					if (m.Size() < 3 || !LireNombre(m[2].CStr(), p.duree) || p.duree <= 0.f)
						return L.Refuser("« plan » attend <nom> <durée en s> [scene <document>|aucune] [fondu <s>]");
					Copier(p.nom, sizeof(p.nom), m[1].CStr());
					NkString scene = sceneCourante;
					for (usize i = 3; i < m.Size(); ++i) {
						if (Egal(m[i].CStr(), "scene") && i + 1 < m.Size()) {
							++i;
							scene = Egal(m[i].CStr(), "aucune") ? NkString("") : Resoudre(g.dossier, m[i].CStr());
						} else if (Egal(m[i].CStr(), "fondu") && i + 1 < m.Size()) {
							++i;
							if (!LireNombre(m[i].CStr(), p.fondu) || p.fondu < 0.f || p.fondu > p.duree)
								return L.Refuser("« fondu » attend une durée en s, plus courte que le plan");
						} else
							return L.Refuser("« plan » : mot non compris");
					}
					p.debut = temps;
					temps += p.duree;
					// le groupe de scène : le même document que le plan d'avant prolonge son groupe
					if (scene.CStr()[0] != 0) {
						const bool memeGroupe = plan && plan->groupe >= 0 && Egal(sceneCourante.CStr(), scene.CStr());
						if (!memeGroupe) {
							Groupe gr;
							gr.scene = scene;
							gr.debut = p.debut;
							g.groupes.PushBack(gr);
						}
						p.groupe = (int32)g.groupes.Size() - 1;
						g.groupes[(usize)p.groupe].fin = temps;
					}
					sceneCourante = scene;
					g.plans.PushBack(p);
				} else if (!plan) {
					return L.Refuser("élément ou verbe hors d'un plan (ou verbe inconnu avant le premier « plan »)");
				} else if (Egal(v, "camera")) {
					CleCamera k;
					float32 f[7];
					if (!Nombres(m, 1, 7, f))
						return L.Refuser("« camera » attend <t> ox oy oz cx cy cz [focale <mm>] [arret]");
					k.t = plan->debut + f[0];
					for (int32 a = 0; a < 3; ++a) {
						k.oeil[a] = f[1 + a];
						k.cible[a] = f[4 + a];
					}
					for (usize i = 8; i < m.Size(); ++i) {
						if (Egal(m[i].CStr(), "focale") && i + 1 < m.Size()) {
							++i;
							if (!LireNombre(m[i].CStr(), k.focale) || k.focale < 1.f || k.focale > 2000.f)
								return L.Refuser("« focale » attend des millimètres entre 1 et 2000");
						} else if (Egal(m[i].CStr(), "arret"))
							k.arret = true;
						else
							return L.Refuser("« camera » : mot non compris");
					}
					if (plan->groupe < 0)
						return L.Refuser("« camera » dans un plan sans scène");
					Groupe &gr = g.groupes[(usize)plan->groupe];
					if (gr.cles.Size() > 0 && k.t <= gr.cles[gr.cles.Size() - 1].t)
						return L.Refuser("« camera » : les clés d'une scène vont dans l'ordre du temps");
					gr.cles.PushBack(k);
				} else if (Egal(v, "decaler")) {
					Mouvement mv;
					float32 f[5];
					if (m.Size() != 7 || !Nombres(m, 2, 5, f) || f[1] < f[0])
						return L.Refuser("« decaler » attend <partie> <t0> <t1> dx dy dz (t1 >= t0)");
					if (plan->groupe < 0)
						return L.Refuser("« decaler » dans un plan sans scène");
					Copier(mv.partie, sizeof(mv.partie), m[1].CStr());
					mv.t0 = plan->debut + f[0];
					mv.t1 = plan->debut + f[1];
					mv.d[0] = f[2];
					mv.d[1] = f[3];
					mv.d[2] = f[4];
					mv.ligne = L.ligne;
					g.groupes[(usize)plan->groupe].mouvements.PushBack(mv);
				} else if (Egal(v, "dit") || Egal(v, "etiquette") || Egal(v, "pastille") || Egal(v, "code")) {
					Element e;
					e.ligne = L.ligne;
					float32 t[2];
					if (!Nombres(m, 1, 2, t) || t[1] <= t[0])
						return L.Refuser("un élément attend <t0> <t1> (t1 > t0, relatifs au plan)");
					e.t0 = t[0];
					e.t1 = t[1];
					usize i = 3;
					if (Egal(v, "dit")) {
						e.genre = Genre::Dit;
						if (m.Size() != 4)
							return L.Refuser("« dit » attend <t0> <t1> \"les mots\"");
						e.texte = m[3];
						i = 4;
					} else if (Egal(v, "etiquette")) {
						e.genre = Genre::Etiquette;
						if (m.Size() < 7 || !Nombres(m, 4, 3, e.ancre))
							return L.Refuser("« etiquette » attend <t0> <t1> \"texte\" ax ay az [suit <partie>] [vers dx dy]");
						e.texte = m[3];
						i = 7;
					} else if (Egal(v, "pastille")) {
						e.genre = Genre::Pastille;
						float32 f[2];
						if (m.Size() < 6 || !Position(m[4].CStr(), (float32)g.l, f[0]) || !Position(m[5].CStr(), (float32)g.h, f[1]))
							return L.Refuser("« pastille » attend <t0> <t1> \"texte\" x y [couleur RRGGBB] (px ou %)");
						e.texte = m[3];
						e.x = f[0];
						e.y = f[1];
						i = 6;
					} else {
						e.genre = Genre::Code;
						float32 f[4];
						const float32 ref[4] = {(float32)g.l, (float32)g.h, (float32)g.l, (float32)g.h};
						bool lu = m.Size() >= 8;
						for (int32 a = 0; a < 4 && lu; ++a)
							lu = Position(m[(usize)(3 + a)].CStr(), ref[a], f[a]);
						if (!lu || f[2] < 40.f || f[3] < 40.f)
							return L.Refuser("« code » attend <t0> <t1> x y l h \"titre\" [couleur RRGGBB] (px ou %)");
						e.x = f[0];
						e.y = f[1];
						e.l = f[2];
						e.h = f[3];
						e.texte = m[7];
						i = 8;
					}
					for (; i < m.Size(); ++i) {
						const char *o = m[i].CStr();
						if (Egal(o, "couleur") && i + 1 < m.Size()) {
							if (!LireCouleur(m[++i].CStr(), e.couleur))
								return L.Refuser("« couleur » attend RRGGBB");
						} else if (e.genre == Genre::Etiquette && Egal(o, "suit") && i + 1 < m.Size()) {
							Copier(e.suit, sizeof(e.suit), m[++i].CStr());
						} else if (e.genre == Genre::Etiquette && Egal(o, "vers") && i + 2 < m.Size()) {
							if (!Nombres(m, i + 1, 2, e.vers))
								return L.Refuser("« vers » attend dx dy en pixels");
							i += 2;
						} else
							return L.Refuser("mot non compris dans l'élément");
					}
					if (e.t1 > plan->duree + 1e-4f)
						return L.Refuser("l'élément finit après la fin de son plan");
					plan->elements.PushBack(e);
					if (e.genre == Genre::Code)
						code = &plan->elements[plan->elements.Size() - 1];
				} else
					return L.Refuser("verbe non compris");
			}
			if (g.plans.Size() == 0) {
				L.ligne = 0;
				return L.Refuser("aucun « plan »");
			}
			for (usize k = 0; k < g.groupes.Size(); ++k)
				if (g.groupes[k].cles.Size() == 0) {
					L.ligne = 0;
					char b[400];
					NkSnprintf(b, sizeof(b), "la scène %s n'a aucune clé « camera »", g.groupes[k].scene.CStr());
					return L.Refuser(b);
				}
			if (g.formats.Size() == 0) {
				L.ligne = 0;
				return L.Refuser("aucun « format »");
			}
			if (!formatChoisi) {
				L.ligne = 0;
				return L.Refuser("le format demandé n'est pas déclaré par le gabarit");
			}
			if (g.sortie.CStr()[0] == 0) {
				g.sortie = NkString("video.mp4");
				g.sortieRelative = true;
			}
			if (g.formats.Size() > 1)
				g.sortie = AvecFormat(g.sortie, g.format);
			return true;
		}

		NkString CheminFilm(const Gabarit &g, const char *travail) {
			if (!g.sortieRelative || travail == nullptr || travail[0] == 0)
				return g.sortie;
			// MUTATION film-a-cote-du-gabarit : l'ancien comportement (le film tombait dans le dépôt du gabarit)
			if (Mute("film-a-cote-du-gabarit"))
				return Resoudre(g.dossier, g.sortie.CStr());
			return Resoudre(NkString(travail), g.sortie.CStr());
		}

	} // namespace explique
} // namespace nkentseu
