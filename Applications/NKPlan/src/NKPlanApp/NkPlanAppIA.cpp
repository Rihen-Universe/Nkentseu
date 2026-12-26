// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppIA.cpp — la partie IA des dispositions (voir l'en-tête). (25/12/2026)
// =============================================================================
#include "NKPlanApp/NkPlanAppIA.h"
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {
	namespace planapp {

		namespace {
			bool Mutation(const char *nom) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
					return v ? NkString(v) : NkString();
				}();
				return m == nom;
			}

			bool Chiffre(char c) {
				return c >= '0' && c <= '9';
			}

			/// Minuscules ASCII, accents retirés, « × » en « x », « ² » en « 2 » ; la ponctuation devient une espace, sauf la
			/// virgule ou le point entre deux chiffres. Le texte est entouré d'espaces (pour chercher « mot »).
			void Normaliser(const char *s, char *out, nk_size taille) {
				nk_size k = 0;
				out[k++] = ' ';
				for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); p && *p && k + 3 < taille; ++p) {
					unsigned char c = *p;
					if (c == 0xC3 && p[1]) {
						const unsigned char d = p[1];
						++p;
						char r = ' ';
						if ((d >= 0xA0 && d <= 0xA5) || (d >= 0x80 && d <= 0x85))
							r = 'a';
						else if (d == 0xA7 || d == 0x87)
							r = 'c';
						else if ((d >= 0xA8 && d <= 0xAB) || (d >= 0x88 && d <= 0x8B))
							r = 'e';
						else if ((d >= 0xAC && d <= 0xAF) || (d >= 0x8C && d <= 0x8F))
							r = 'i';
						else if ((d >= 0xB2 && d <= 0xB6) || (d >= 0x92 && d <= 0x96))
							r = 'o';
						else if ((d >= 0xB9 && d <= 0xBC) || (d >= 0x99 && d <= 0x9C))
							r = 'u';
						else if (d == 0x97)
							r = 'x';
						out[k++] = r;
						continue;
					}
					if (c == 0xC2 && p[1]) {
						const unsigned char d = p[1];
						++p;
						out[k++] = d == 0xB2 ? '2' : ' ';
						continue;
					}
					if (c >= 0x80) {
						out[k++] = ' ';
						continue;
					}
					if (c >= 'A' && c <= 'Z')
						c = static_cast<unsigned char>(c - 'A' + 'a');
					if ((c >= 'a' && c <= 'z') || Chiffre(static_cast<char>(c)) || c == ',' || c == '.')
						out[k++] = static_cast<char>(c);
					else
						out[k++] = ' ';
				}
				out[k++] = ' ';
				out[k] = '\0';
				for (nk_size i = 1; i + 1 < k; ++i)
					if ((out[i] == ',' || out[i] == '.') && !(Chiffre(out[i - 1]) && Chiffre(out[i + 1])))
						out[i] = ' ';
				// « 4x4 » : un x collé entre deux nombres devient un mot
				char tmp[512];
				nk_size j = 0;
				for (nk_size i = 0; out[i] && j + 3 < sizeof(tmp); ++i) {
					if (out[i] == 'x' && i > 0 && Chiffre(out[i - 1]) && Chiffre(out[i + 1])) {
						tmp[j++] = ' ';
						tmp[j++] = 'x';
						tmp[j++] = ' ';
					} else {
						tmp[j++] = out[i];
					}
				}
				tmp[j] = '\0';
				for (nk_size i = 0; i <= j && i < taille; ++i)
					out[i] = tmp[i];
			}

			/// La position de « mot » (entre deux espaces) dans un texte normalisé ; -1 sinon.
			nk_int32 Mot(const char *t, const char *mot) {
				char cle[96];
				nk_size k = 0;
				cle[k++] = ' ';
				for (const char *m = mot; *m && k + 2 < sizeof(cle); ++m)
					cle[k++] = *m;
				cle[k++] = ' ';
				cle[k] = '\0';
				for (nk_size i = 0; t[i]; ++i) {
					nk_size j = 0;
					while (cle[j] && t[i + j] == cle[j])
						++j;
					if (!cle[j])
						return static_cast<nk_int32>(i);
				}
				return -1;
			}

			/// (26/12) Les mots qui DEMANDENT un ajout (texte normalisé : minuscules, sans accents). Sans l'un d'eux, une phrase
			/// qui cite un type de pièce n'en crée pas : « j'aimerais aller de la chambre à l'escalier » devenait « ajoute une
			/// chambre ». Les noms communs ambigus sont écartés (« la place », « une trace »). Contre-épreuve « ajout_sans_verbe ».
			const char *const kMotsAjout[] = {"ajoute", "ajouter", "ajoutes", "ajoutez", "ajoutons", "rajoute", "rajouter", "rajoutez",
											  "cree",	"creer",	 "crees",	"creez",	 "creons",	 "mets",	 "met",		 "mettre",
											  "mettez", "mettons",	 "placer",	"placez",	 "placons",	 "construis", "construire", "construisez",
											  "insere", "inserer",	 "inserez", "dessine",	 "dessiner", "nouvelle",  "nouveau"};
			bool DemandeAjout(const char *t) {
				for (const char *m : kMotsAjout)
					if (Mot(t, m) >= 0)
						return true;
				return false;
			}

			struct Nombre {
					double v = 0.0;
					nk_int32 pos = 0, fin = 0;
			};
			nk_int32 Nombres(const char *t, Nombre *sortie, nk_int32 max) {
				nk_int32 n = 0;
				for (nk_int32 i = 0; t[i] && n < max; ++i) {
					if (!Chiffre(t[i]) || (i > 0 && (Chiffre(t[i - 1]) || t[i - 1] == ',' || t[i - 1] == '.')))
						continue;
					double v = 0.0, f = 0.0;
					nk_int32 j = i;
					bool virgule = false;
					for (; t[j] && (Chiffre(t[j]) || ((t[j] == ',' || t[j] == '.') && !virgule && Chiffre(t[j + 1]))); ++j) {
						if (t[j] == ',' || t[j] == '.') {
							virgule = true;
							f = 1.0;
							continue;
						}
						if (virgule) {
							f *= 0.1;
							v += static_cast<double>(t[j] - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(t[j] - '0');
						}
					}
					sortie[n].v = v;
					sortie[n].pos = i;
					sortie[n].fin = j;
					++n;
					i = j;
				}
				return n;
			}

			nk_int64 Entier(const NkString &s) {
				int64 v = 0;
				return s.ToInt64(v) ? static_cast<nk_int64>(v) : 0;
			}
			nk_int64 Unites(double metres) {
				return static_cast<nk_int64>(metres * 10000.0 + (metres >= 0.0 ? 0.5 : -0.5));
			}
			nk_int64 AuPas(nk_int64 v, nk_int64 pas) {
				return v >= 0 ? ((v + pas / 2) / pas) * pas : -(((-v) + pas / 2) / pas) * pas;
			}

			/// Les directions écrites : « au nord », « au sud », « à l'est », « à l'ouest » (« est » seul est un verbe).
			const char *Direction(const char *t, nk_int32 &pos) {
				struct D {
						const char *mot, *dir;
				};
				const D L[] = {{"au nord", "nord"}, {"au sud", "sud"}, {"a l est", "est"}, {"a l ouest", "ouest"}, {"cote nord", "nord"},
							   {"cote sud", "sud"}, {"cote est", "est"}, {"cote ouest", "ouest"}, {"nord", "nord"}, {"sud", "sud"}, {"ouest", "ouest"}};
				for (const D &d : L) {
					const nk_int32 p = Mot(t, d.mot);
					if (p >= 0) {
						pos = p;
						return d.dir;
					}
				}
				pos = -1;
				return nullptr;
			}

			struct NkPlanTypeMot {
					const char *mot, *type, *libelle;
			};
			const NkPlanTypeMot kTypesMots[] = {{"chambre", "chambre", "Chambre"}, {"bureau", "bureau", "Bureau"},		{"cuisine", "cuisine", "Cuisine"},
												{"salle d eau", "eau", "Salle d'eau"}, {"salle de bain", "eau", "Salle d'eau"}, {"douche", "eau", "Salle d'eau"},
												{"rangement", "rangement", "Rangement"}, {"cellier", "rangement", "Rangement"}, {"piece", "autre", "Pièce"}};

			/// Les pièces du niveau montré citées dans le texte, dans l'ordre où elles apparaissent (au plus 4).
			nk_int32 PiecesCitees(const plan::NkPlanLevel &n, const char *t, nk_int32 *rangs, nk_int32 *positions, nk_int32 apres = -1) {
				nk_int32 k = 0;
				for (nk_size i = 0; i < n.rooms.Size() && k < 4; ++i) {
					char nom[160];
					Normaliser(n.rooms[i].name.CStr(), nom, sizeof(nom));
					// le nom sans ses espaces de bord
					nk_size a = 0, b = 0;
					while (nom[a] == ' ')
						++a;
					b = a;
					while (nom[b])
						++b;
					while (b > a && nom[b - 1] == ' ')
						--b;
					nom[b] = '\0';
					nk_int32 p = -1;
					if (b > a) {
						// la dernière occurrence après « apres »
						for (nk_int32 q = 0; t[q]; ++q) {
							const nk_int32 r = Mot(t + q, nom + a);
							if (r < 0)
								break;
							if (q + r > apres) {
								p = q + r;
								break;
							}
							q += r;
						}
					}
					if (p < 0)
						continue;
					// une pièce plus longue au même endroit l'emporte (« chambre 2 » contre « chambre »)
					bool remplace = false;
					for (nk_int32 j = 0; j < k; ++j)
						if (positions[j] == p) {
							if (n.rooms[i].name.Length() > n.rooms[static_cast<nk_size>(rangs[j])].name.Length())
								rangs[j] = static_cast<nk_int32>(i);
							remplace = true;
						}
					if (remplace)
						continue;
					rangs[k] = static_cast<nk_int32>(i);
					positions[k] = p;
					++k;
				}
				// dans l'ordre du texte
				for (nk_int32 i = 1; i < k; ++i)
					for (nk_int32 j = i; j > 0 && positions[j] < positions[j - 1]; --j) {
						const nk_int32 pr = positions[j], rr = rangs[j];
						positions[j] = positions[j - 1];
						rangs[j] = rangs[j - 1];
						positions[j - 1] = pr;
						rangs[j - 1] = rr;
					}
				return k;
			}

			NkString Guillemets(const NkString &s) {
				return NkString("«\xC2\xA0") + s + "\xC2\xA0»";
			}

			const plan::NkPlanRoom *PieceParId(const plan::NkPlanLevel &n, const NkString &id, nk_int32 &rang) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					if (n.rooms[i].id == id) {
						rang = static_cast<nk_int32>(i);
						return &n.rooms[i];
					}
				rang = -1;
				return nullptr;
			}

			/// Le côté « dir » d'un rectangle : le mur (sens, position, milieu).
			void Cote(const plan::NkPlanRect &r, const NkString &dir, plan::NkPlanOrientation &sens, nk_int64 &pos, nk_int64 &le) {
				if (dir == "nord" || dir == "sud") {
					sens = plan::NkPlanOrientation::NK_PlanOrientation_H;
					pos = dir == "nord" ? r.y1 : r.y0;
					le = (r.x0 + r.x1) / 2;
				} else {
					sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
					pos = dir == "est" ? r.x1 : r.x0;
					le = (r.y0 + r.y1) / 2;
				}
				le = AuPas(le, NK_PLAN_APP_PAS_OUVERTURE);
			}

			/// Un état neuf qui porte une copie du document, sur le même niveau (pour essayer sans toucher l'original).
			void Copie(const NkPlanAppEtat &e, NkPlanAppEtat &c) {
				c.doc = e.doc;
				c.chemin = e.chemin;
				c.ouvert = e.ouvert;
				c.batiment = e.batiment;
				c.niveau = e.niveau;
				c.masse = false;
			}

			bool Faire(NkPlanAppEtat &e, const NkPlanAppProposition &p) {
				switch (p.verbe) {
					case NkPlanAppVerbe::NK_PlanAppVerbe_AjouterPiece: {
						const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
						const nk_size avant = n ? n->rooms.Size() : 0;
						if (!NkPlanAppAjouterPiece(e, p.x0, p.y0, p.x1, p.y1))
							return false;
						(void)NkPlanAppNommerPiece(e, avant, p.type.CStr(), p.nom.CStr());
						return true;
					}
					case NkPlanAppVerbe::NK_PlanAppVerbe_PoserPorte:
						return NkPlanAppAjouterPorte(e, p.sens, p.pos, p.le);
					case NkPlanAppVerbe::NK_PlanAppVerbe_PoserFenetre:
						return NkPlanAppAjouterFenetre(e, p.sens, p.pos, p.le);
					case NkPlanAppVerbe::NK_PlanAppVerbe_CoterPiece:
						return p.rang >= 0 && NkPlanAppCoterPiece(e, static_cast<nk_size>(p.rang), p.largeur, p.valeur);
					default:
						return false;
				}
			}
		} // namespace

		bool NkPlanAppLireVerbe(const NkPlanAppEtat &e, const char *ligne, NkPlanAppProposition &p) {
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (!n || !ligne) {
				p.raison = "Aucun niveau n'est montré.";
				return false;
			}
			// les mots de la ligne
			NkString m[8];
			nk_int32 nb = 0;
			for (const char *c = ligne; *c && nb < 8;) {
				while (*c == ' ')
					++c;
				if (!*c)
					break;
				NkString w;
				while (*c && *c != ' ')
					w += *c++;
				m[nb++] = w;
			}
			p.ligne = ligne;
			if (nb >= 3 && m[0] == "porte") {
				nk_int32 ra = -1, rb = -1;
				const plan::NkPlanRoom *a = PieceParId(*n, m[1], ra);
				const plan::NkPlanRoom *b = PieceParId(*n, m[2], rb);
				if (!a || a->rects.Empty()) {
					p.raison = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verbe = NkPlanAppVerbe::NK_PlanAppVerbe_PoserPorte;
				if (!b) { // une porte vers le dehors, du côté dit
					Cote(a->rects[0], m[2], p.sens, p.pos, p.le);
					p.compris = NkString("Une porte de 0,90 m au ") + m[2] + " de " + Guillemets(a->name) + ", vers le dehors.";
					return true;
				}
				// le mur commun : deux rectangles qui se touchent, sur plus que la largeur d'une porte
				for (nk_size i = 0; i < a->rects.Size(); ++i)
					for (nk_size j = 0; j < b->rects.Size(); ++j) {
						const plan::NkPlanRect &u = a->rects[i], &v = b->rects[j];
						const nk_int64 marge = NK_PLAN_APP_PORTE_LARGEUR + 2000;
						if (u.x1 == v.x0 || v.x1 == u.x0) {
							const nk_int64 lo = u.y0 > v.y0 ? u.y0 : v.y0, hi = u.y1 < v.y1 ? u.y1 : v.y1;
							if (hi - lo >= marge) {
								p.sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
								p.pos = u.x1 == v.x0 ? u.x1 : u.x0;
								if (Mutation("ia_mauvais_mur"))
									p.pos = u.x1 == v.x0 ? u.x0 : u.x1; // contre-épreuve : l'autre mur de la première pièce
								p.le = AuPas((lo + hi) / 2, NK_PLAN_APP_PAS_OUVERTURE);
								p.compris = NkString("Une porte de 0,90 m entre ") + Guillemets(a->name) + " et " + Guillemets(b->name) + ", au milieu de leur mur commun.";
								return true;
							}
						}
						if (u.y1 == v.y0 || v.y1 == u.y0) {
							const nk_int64 lo = u.x0 > v.x0 ? u.x0 : v.x0, hi = u.x1 < v.x1 ? u.x1 : v.x1;
							if (hi - lo >= marge) {
								p.sens = plan::NkPlanOrientation::NK_PlanOrientation_H;
								p.pos = u.y1 == v.y0 ? u.y1 : u.y0;
								if (Mutation("ia_mauvais_mur"))
									p.pos = u.y1 == v.y0 ? u.y0 : u.y1;
								p.le = AuPas((lo + hi) / 2, NK_PLAN_APP_PAS_OUVERTURE);
								p.compris = NkString("Une porte de 0,90 m entre ") + Guillemets(a->name) + " et " + Guillemets(b->name) + ", au milieu de leur mur commun.";
								return true;
							}
						}
					}
				p.raison = Guillemets(a->name) + " et " + Guillemets(b->name) + " n'ont pas de mur commun assez long pour une porte.";
				return false;
			}
			if (nb >= 3 && m[0] == "fenetre") {
				nk_int32 ra = -1;
				const plan::NkPlanRoom *a = PieceParId(*n, m[1], ra);
				if (!a || a->rects.Empty()) {
					p.raison = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verbe = NkPlanAppVerbe::NK_PlanAppVerbe_PoserFenetre;
				Cote(a->rects[0], m[2], p.sens, p.pos, p.le);
				p.compris = NkString("Une fenêtre de 1,20 m au ") + m[2] + " de " + Guillemets(a->name) + ".";
				return true;
			}
			if (nb >= 6 && m[0] == "piece") {
				const nk_int64 lx = AuPas(Entier(m[2]), NK_PLAN_APP_PAS_MUR), ly = AuPas(Entier(m[3]), NK_PLAN_APP_PAS_MUR);
				if (lx < NK_PLAN_APP_COTE_MIN || ly < NK_PLAN_APP_COTE_MIN) {
					p.raison = "Une pièce fait au moins 0,50 m de côté.";
					return false;
				}
				// le rectangle de référence : la pièce dite, sinon tout le niveau (hors terrasses)
				plan::NkPlanRect r;
				bool trouve = false;
				nk_int32 rr = -1;
				const plan::NkPlanRoom *ref = PieceParId(*n, m[5], rr);
				if (ref && !ref->rects.Empty()) {
					r = ref->rects[0];
					trouve = true;
				} else {
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &q = n->rooms[i].rects[k];
							if (!trouve) {
								r = q;
								trouve = true;
								continue;
							}
							r.x0 = q.x0 < r.x0 ? q.x0 : r.x0;
							r.y0 = q.y0 < r.y0 ? q.y0 : r.y0;
							r.x1 = q.x1 > r.x1 ? q.x1 : r.x1;
							r.y1 = q.y1 > r.y1 ? q.y1 : r.y1;
						}
				}
				if (!trouve) {
					r = plan::NkPlanRect();
				}
				const NkString &dir = m[4];
				if (dir == "nord") {
					p.x0 = r.x0;
					p.y0 = r.y1;
				} else if (dir == "sud") {
					p.x0 = r.x0;
					p.y0 = r.y0 - ly;
				} else if (dir == "ouest") {
					p.x0 = r.x0 - lx;
					p.y0 = r.y0;
				} else {
					p.x0 = r.x1;
					p.y0 = r.y0;
				}
				p.x1 = p.x0 + lx;
				p.y1 = p.y0 + ly;
				p.type = m[1];
				p.nom = "Pièce";
				for (const NkPlanTypeMot &t : kTypesMots)
					if (m[1] == t.type) {
						p.nom = t.libelle;
						break;
					}
				p.verbe = NkPlanAppVerbe::NK_PlanAppVerbe_AjouterPiece;
				p.compris = NkString("Une pièce ") + Guillemets(p.nom) + " de " + NkPlanAppMetres(lx) + " × " + NkPlanAppMetres(ly) + " m au " + dir +
							(ref ? NkString(" de ") + Guillemets(ref->name) : NkString(" du niveau")) + ".";
				return true;
			}
			if (nb >= 4 && m[0] == "cote") {
				nk_int32 ra = -1;
				const plan::NkPlanRoom *a = PieceParId(*n, m[1], ra);
				if (!a) {
					p.raison = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verbe = NkPlanAppVerbe::NK_PlanAppVerbe_CoterPiece;
				p.rang = ra;
				p.largeur = !(m[2] == "profondeur");
				p.valeur = AuPas(Entier(m[3]), NK_PLAN_APP_PAS_MUR);
				p.compris = Guillemets(a->name) + " passe à " + NkPlanAppMetres(p.valeur) + (p.largeur ? " m de large (le mur est glisse)." : " m de profondeur (le mur nord glisse).");
				return true;
			}
			p.raison = NkString("Verbe inconnu : ") + ligne;
			return false;
		}

		bool NkPlanAppComprendre(const NkPlanAppEtat &e, const char *phrase, NkPlanAppProposition &p) {
			p = NkPlanAppProposition();
			p.phrase = phrase ? phrase : "";
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (!n) {
				p.raison = "Montre d'abord un niveau (pas le plan de masse).";
				return false;
			}
			char t[512];
			Normaliser(phrase, t, sizeof(t));
			nk_int32 rangs[4] = {}, positions[4] = {};
			Nombre nb[6];
			const nk_int32 nn = Nombres(t, nb, 6);
			nk_int32 pd = -1;
			const char *dir = Direction(t, pd);
			const bool porte = Mot(t, "porte") >= 0, fenetre = Mot(t, "fenetre") >= 0;
			const bool coteL = Mot(t, "large") >= 0 || Mot(t, "largeur") >= 0;
			const bool coteP = Mot(t, "profond") >= 0 || Mot(t, "profondeur") >= 0 || Mot(t, "long") >= 0 || Mot(t, "longueur") >= 0;
			NkString ligne;
			if (porte) {
				const nk_int32 k = PiecesCitees(*n, t, rangs, positions);
				if (k >= 2)
					ligne = NkString("porte ") + n->rooms[static_cast<nk_size>(rangs[0])].id + " " + n->rooms[static_cast<nk_size>(rangs[1])].id;
				else if (k == 1 && dir)
					ligne = NkString("porte ") + n->rooms[static_cast<nk_size>(rangs[0])].id + " " + dir;
				else {
					p.raison = "Pour une porte, nomme les deux pièces (« entre la chambre et l'escalier ») ou une pièce et un côté (« au sud du séjour »).";
					return false;
				}
			} else if (fenetre) {
				const nk_int32 k = PiecesCitees(*n, t, rangs, positions);
				if (k < 1) {
					p.raison = "Pour une fenêtre, nomme la pièce et son côté (« au sud du bureau »).";
					return false;
				}
				ligne = NkString("fenetre ") + n->rooms[static_cast<nk_size>(rangs[0])].id + " " + (dir ? dir : "sud");
			} else if ((coteL || coteP) && nn >= 1) {
				const nk_int32 k = PiecesCitees(*n, t, rangs, positions);
				if (k < 1) {
					p.raison = "Nomme la pièce dont la cote change (« la chambre fait 4,50 de large »).";
					return false;
				}
				ligne = NkString("cote ") + n->rooms[static_cast<nk_size>(rangs[0])].id + (coteP && !coteL ? " profondeur " : " largeur ") +
						NkString::Format("%lld", static_cast<long long>(Unites(nb[nn - 1].v)));
			} else {
				// une pièce à ajouter : son type, sa taille (L x P, ou une surface), son côté et sa voisine
				const NkPlanTypeMot *type = nullptr;
				nk_int32 ptype = -1;
				for (const NkPlanTypeMot &tm : kTypesMots) {
					const nk_int32 q = Mot(t, tm.mot);
					if (q >= 0 && (ptype < 0 || q < ptype)) {
						type = &tm;
						ptype = q;
					}
				}
				if (!type) {
					p.raison = "Je n'ai pas compris. Essaie : « ajoute une chambre de 4 x 4 au nord du rangement », « pose une porte entre la chambre et "
							   "l'escalier », « la chambre fait 4,50 de large ».";
					return false;
				}
				// (26/12) un type de pièce cité ne suffit pas : il faut un verbe (ou un « nouvelle ») qui demande l'ajout
				if (!DemandeAjout(t) && !Mutation("ajout_sans_verbe")) {
					p.raison = NkString("Je n'ajoute une pièce que si on me le demande (« ajoute une chambre de 4 x 4 au nord du rangement », "
										"« crée un bureau… »). Pour le reste, essaie « Demander à Ilyana ».");
					return false;
				}
				nk_int64 lx = 0, ly = 0;
				// « 4 x 4 », « 4 sur 3,5 », ou « 12 m2 »
				for (nk_int32 i = 0; i + 1 < nn && lx == 0; ++i) {
					const nk_int32 entre = nb[i].fin;
					const char *x = t + entre;
					if (Mot(x, "x") == 0 || Mot(x, "sur") == 0 || Mot(x, "par") == 0) {
						lx = Unites(nb[i].v);
						ly = Unites(nb[i + 1].v);
					}
				}
				if (lx == 0)
					for (nk_int32 i = 0; i < nn && lx == 0; ++i)
						if (Mot(t + nb[i].fin, "m2") == 0 || Mot(t + nb[i].fin, "metres carres") == 0) {
							const double c = math::NkSqrt(static_cast<float32>(nb[i].v));
							lx = ly = Unites(c);
						}
				if (lx == 0) {
					// la taille de départ du catalogue
					lx = 30000;
					ly = 30000;
					if (NkString(type->type) == "chambre") {
						lx = 30000;
						ly = 40000;
					} else if (NkString(type->type) == "bureau") {
						lx = ly = 40000;
					}
				}
				// la voisine : une pièce citée après le côté
				nk_int32 voisine = -1;
				if (dir) {
					const nk_int32 k = PiecesCitees(*n, t, rangs, positions, pd);
					if (k >= 1)
						voisine = rangs[0];
				}
				ligne = NkString("piece ") + type->type + NkString::Format(" %lld %lld ", static_cast<long long>(lx), static_cast<long long>(ly)) + (dir ? dir : "est") + " " +
						(voisine >= 0 ? n->rooms[static_cast<nk_size>(voisine)].id : NkString("tout"));
			}
			p.comprise = NkPlanAppLireVerbe(e, ligne.CStr(), p);
			p.phrase = phrase ? phrase : "";
			return p.comprise;
		}

		void NkPlanAppEssayer(const NkPlanAppEtat &e, NkPlanAppProposition &p) {
			p.admise = false;
			p.regles.Clear();
			p.cassees = 0;
			if (!p.comprise)
				return;
			NkPlanAppEtat c;
			Copie(e, c);
			NkPlanAppReconstruire(c);
			NkVector<NkPlanAppVueRegle> avant;
			nk_int32 ta = 0, va = 0;
			NkPlanAppReglesEnMots(c.doc, avant, ta, va);
			p.admise = Faire(c, p);
			if (!p.admise) {
				p.raison = c.message.Empty() ? NkString("Refusé par le plan.") : c.message;
				return;
			}
			NkPlanAppReglesEnMots(c.doc, p.regles, p.tenues, p.verifiees);
			for (nk_size i = 0; i < p.regles.Size() && i < avant.Size(); ++i)
				if (avant[i].etat != NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur && p.regles[i].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur)
					++p.cassees;
		}

		bool NkPlanAppAppliquer(NkPlanAppEtat &e, const NkPlanAppProposition &p) {
			if (!p.comprise || !p.admise)
				return false;
			return Faire(e, p);
		}

	} // namespace planapp
} // namespace nkentseu
