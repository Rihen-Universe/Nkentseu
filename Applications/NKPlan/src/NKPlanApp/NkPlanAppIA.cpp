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

			bool Digit(char c) {
				return c >= '0' && c <= '9';
			}

			/// Minuscules ASCII, accents retirés, « × » en « x », « ² » en « 2 » ; la ponctuation devient une espace, sauf la
			/// virgule ou le point entre deux chiffres. Le texte est entouré d'espaces (pour chercher « mot »).
			void Normalize(const char *s, char *out, nk_size size) {
				nk_size k = 0;
				out[k++] = ' ';
				for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); p && *p && k + 3 < size; ++p) {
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
					if ((c >= 'a' && c <= 'z') || Digit(static_cast<char>(c)) || c == ',' || c == '.')
						out[k++] = static_cast<char>(c);
					else
						out[k++] = ' ';
				}
				out[k++] = ' ';
				out[k] = '\0';
				for (nk_size i = 1; i + 1 < k; ++i)
					if ((out[i] == ',' || out[i] == '.') && !(Digit(out[i - 1]) && Digit(out[i + 1])))
						out[i] = ' ';
				// « 4x4 » : un x collé entre deux nombres devient un mot
				char tmp[512];
				nk_size j = 0;
				for (nk_size i = 0; out[i] && j + 3 < sizeof(tmp); ++i) {
					if (out[i] == 'x' && i > 0 && Digit(out[i - 1]) && Digit(out[i + 1])) {
						tmp[j++] = ' ';
						tmp[j++] = 'x';
						tmp[j++] = ' ';
					} else {
						tmp[j++] = out[i];
					}
				}
				tmp[j] = '\0';
				for (nk_size i = 0; i <= j && i < size; ++i)
					out[i] = tmp[i];
			}

			/// La position de « mot » (entre deux espaces) dans un texte normalisé ; -1 sinon.
			nk_int32 Word(const char *t, const char *word) {
				char key[96];
				nk_size k = 0;
				key[k++] = ' ';
				for (const char *m = word; *m && k + 2 < sizeof(key); ++m)
					key[k++] = *m;
				key[k++] = ' ';
				key[k] = '\0';
				for (nk_size i = 0; t[i]; ++i) {
					nk_size j = 0;
					while (key[j] && t[i + j] == key[j])
						++j;
					if (!key[j])
						return static_cast<nk_int32>(i);
				}
				return -1;
			}

			/// (26/12) Les mots qui DEMANDENT un ajout (texte normalisé : minuscules, sans accents). Sans l'un d'eux, une phrase
			/// qui cite un type de pièce n'en crée pas : « j'aimerais aller de la chambre à l'escalier » devenait « ajoute une
			/// chambre ». Les noms communs ambigus sont écartés (« la place », « une trace »). Contre-épreuve « ajout_sans_verbe ».
			const char *const kAddWords[] = {"ajoute", "ajouter", "ajoutes", "ajoutez", "ajoutons", "rajoute", "rajouter", "rajoutez",
											  "cree",	"creer",	 "crees",	"creez",	 "creons",	 "mets",	 "met",		 "mettre",
											  "mettez", "mettons",	 "placer",	"placez",	 "placons",	 "construis", "construire", "construisez",
											  "insere", "inserer",	 "inserez", "dessine",	 "dessiner", "nouvelle",  "nouveau"};
			bool AddRequest(const char *t) {
				for (const char *m : kAddWords)
					if (Word(t, m) >= 0)
						return true;
				return false;
			}

			struct Count {
					double v = 0.0;
					nk_int32 pos = 0, end = 0;
			};
			nk_int32 Numbers(const char *t, Count *output, nk_int32 max) {
				nk_int32 n = 0;
				for (nk_int32 i = 0; t[i] && n < max; ++i) {
					if (!Digit(t[i]) || (i > 0 && (Digit(t[i - 1]) || t[i - 1] == ',' || t[i - 1] == '.')))
						continue;
					double v = 0.0, f = 0.0;
					nk_int32 j = i;
					bool comma = false;
					for (; t[j] && (Digit(t[j]) || ((t[j] == ',' || t[j] == '.') && !comma && Digit(t[j + 1]))); ++j) {
						if (t[j] == ',' || t[j] == '.') {
							comma = true;
							f = 1.0;
							continue;
						}
						if (comma) {
							f *= 0.1;
							v += static_cast<double>(t[j] - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(t[j] - '0');
						}
					}
					output[n].v = v;
					output[n].pos = i;
					output[n].end = j;
					++n;
					i = j;
				}
				return n;
			}

			nk_int64 Integer(const NkString &s) {
				int64 v = 0;
				return s.ToInt64(v) ? static_cast<nk_int64>(v) : 0;
			}
			nk_int64 Units(double meters) {
				return static_cast<nk_int64>(meters * 10000.0 + (meters >= 0.0 ? 0.5 : -0.5));
			}
			nk_int64 AuPas(nk_int64 v, nk_int64 pas) {
				return v >= 0 ? ((v + pas / 2) / pas) * pas : -(((-v) + pas / 2) / pas) * pas;
			}

			/// Les directions écrites : « au nord », « au sud », « à l'est », « à l'ouest » (« est » seul est un verbe).
			const char *Direction(const char *t, nk_int32 &pos) {
				struct D {
						const char *word, *dir;
				};
				const D L[] = {{"au nord", "nord"}, {"au sud", "sud"}, {"a l est", "est"}, {"a l ouest", "ouest"}, {"cote nord", "nord"},
							   {"cote sud", "sud"}, {"cote est", "est"}, {"cote ouest", "ouest"}, {"nord", "nord"}, {"sud", "sud"}, {"ouest", "ouest"}};
				for (const D &d : L) {
					const nk_int32 p = Word(t, d.word);
					if (p >= 0) {
						pos = p;
						return d.dir;
					}
				}
				pos = -1;
				return nullptr;
			}

			struct NkPlanTypeWord {
					const char *word, *type, *label;
			};
			const NkPlanTypeWord kTypeWords[] = {{"chambre", "chambre", "Chambre"}, {"bureau", "bureau", "Bureau"},		{"cuisine", "cuisine", "Cuisine"},
												{"salle d eau", "eau", "Salle d'eau"}, {"salle de bain", "eau", "Salle d'eau"}, {"douche", "eau", "Salle d'eau"},
												{"rangement", "rangement", "Rangement"}, {"cellier", "rangement", "Rangement"}, {"piece", "autre", "Pièce"}};

			/// Les pièces du niveau montré citées dans le texte, dans l'ordre où elles apparaissent (au plus 4).
			nk_int32 CitedRooms(const plan::NkPlanLevel &n, const char *t, nk_int32 *ranks, nk_int32 *positions, nk_int32 after = -1) {
				nk_int32 k = 0;
				for (nk_size i = 0; i < n.rooms.Size() && k < 4; ++i) {
					char name[160];
					Normalize(n.rooms[i].name.CStr(), name, sizeof(name));
					// le nom sans ses espaces de bord
					nk_size a = 0, b = 0;
					while (name[a] == ' ')
						++a;
					b = a;
					while (name[b])
						++b;
					while (b > a && name[b - 1] == ' ')
						--b;
					name[b] = '\0';
					nk_int32 p = -1;
					if (b > a) {
						// la dernière occurrence après « apres »
						for (nk_int32 q = 0; t[q]; ++q) {
							const nk_int32 r = Word(t + q, name + a);
							if (r < 0)
								break;
							if (q + r > after) {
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
							if (n.rooms[i].name.Length() > n.rooms[static_cast<nk_size>(ranks[j])].name.Length())
								ranks[j] = static_cast<nk_int32>(i);
							remplace = true;
						}
					if (remplace)
						continue;
					ranks[k] = static_cast<nk_int32>(i);
					positions[k] = p;
					++k;
				}
				// dans l'ordre du texte
				for (nk_int32 i = 1; i < k; ++i)
					for (nk_int32 j = i; j > 0 && positions[j] < positions[j - 1]; --j) {
						const nk_int32 pr = positions[j], rr = ranks[j];
						positions[j] = positions[j - 1];
						ranks[j] = ranks[j - 1];
						positions[j - 1] = pr;
						ranks[j - 1] = rr;
					}
				return k;
			}

			NkString Quotes(const NkString &s) {
				return NkString("«\xC2\xA0") + s + "\xC2\xA0»";
			}

			const plan::NkPlanRoom *RoomById(const plan::NkPlanLevel &n, const NkString &id, nk_int32 &rank) {
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					if (n.rooms[i].id == id) {
						rank = static_cast<nk_int32>(i);
						return &n.rooms[i];
					}
				rank = -1;
				return nullptr;
			}

			/// Le côté « dir » d'un rectangle : le mur (sens, position, milieu).
			void Dimension(const plan::NkPlanRect &r, const NkString &dir, plan::NkPlanOrientation &orientation, nk_int64 &pos, nk_int64 &le) {
				if (dir == "nord" || dir == "sud") {
					orientation = plan::NkPlanOrientation::NK_PlanOrientation_H;
					pos = dir == "nord" ? r.y1 : r.y0;
					le = (r.x0 + r.x1) / 2;
				} else {
					orientation = plan::NkPlanOrientation::NK_PlanOrientation_V;
					pos = dir == "est" ? r.x1 : r.x0;
					le = (r.y0 + r.y1) / 2;
				}
				le = AuPas(le, NK_PLAN_APP_OPENING_STEP);
			}

			/// Un état neuf qui porte une copie du document, sur le même niveau (pour essayer sans toucher l'original).
			void CopyState(const NkPlanAppState &e, NkPlanAppState &c) {
				c.doc = e.doc;
				c.path = e.path;
				c.open = e.open;
				c.building = e.building;
				c.level = e.level;
				c.mass = false;
			}

			bool Make(NkPlanAppState &e, const NkPlanAppProposition &p) {
				switch (p.verb) {
					case NkPlanAppVerb::NK_PlanAppVerb_AddRoom: {
						const plan::NkPlanLevel *n = NkPlanAppLevel(e);
						const nk_size before = n ? n->rooms.Size() : 0;
						if (!NkPlanAppAddRoom(e, p.x0, p.y0, p.x1, p.y1))
							return false;
						(void)NkPlanAppNameRoom(e, before, p.type.CStr(), p.name.CStr());
						return true;
					}
					case NkPlanAppVerb::NK_PlanAppVerb_SetDoor:
						return NkPlanAppAddDoor(e, p.orientation, p.pos, p.le);
					case NkPlanAppVerb::NK_PlanAppVerb_SetWindow:
						return NkPlanAppAddWindow(e, p.orientation, p.pos, p.le);
					case NkPlanAppVerb::NK_PlanAppVerb_DimensionRoom:
						return p.rank >= 0 && NkPlanAppDimensionRoom(e, static_cast<nk_size>(p.rank), p.width, p.value);
					default:
						return false;
				}
			}
		} // namespace

		bool NkPlanAppParseVerb(const NkPlanAppState &e, const char *line, NkPlanAppProposition &p) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || !line) {
				p.reason = "Aucun niveau n'est montré.";
				return false;
			}
			// les mots de la ligne
			NkString m[8];
			nk_int32 count = 0;
			for (const char *c = line; *c && count < 8;) {
				while (*c == ' ')
					++c;
				if (!*c)
					break;
				NkString w;
				while (*c && *c != ' ')
					w += *c++;
				m[count++] = w;
			}
			p.line = line;
			if (count >= 3 && m[0] == "porte") {
				nk_int32 ra = -1, rb = -1;
				const plan::NkPlanRoom *a = RoomById(*n, m[1], ra);
				const plan::NkPlanRoom *b = RoomById(*n, m[2], rb);
				if (!a || a->rects.Empty()) {
					p.reason = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verb = NkPlanAppVerb::NK_PlanAppVerb_SetDoor;
				if (!b) { // une porte vers le dehors, du côté dit
					Dimension(a->rects[0], m[2], p.orientation, p.pos, p.le);
					p.compris = NkString("Une porte de 0,90 m au ") + m[2] + " de " + Quotes(a->name) + ", vers le dehors.";
					return true;
				}
				// le mur commun : deux rectangles qui se touchent, sur plus que la largeur d'une porte
				for (nk_size i = 0; i < a->rects.Size(); ++i)
					for (nk_size j = 0; j < b->rects.Size(); ++j) {
						const plan::NkPlanRect &u = a->rects[i], &v = b->rects[j];
						const nk_int64 margin = NK_PLAN_APP_DOOR_WIDTH + 2000;
						if (u.x1 == v.x0 || v.x1 == u.x0) {
							const nk_int64 lo = u.y0 > v.y0 ? u.y0 : v.y0, hi = u.y1 < v.y1 ? u.y1 : v.y1;
							if (hi - lo >= margin) {
								p.orientation = plan::NkPlanOrientation::NK_PlanOrientation_V;
								p.pos = u.x1 == v.x0 ? u.x1 : u.x0;
								if (Mutation("ia_mauvais_mur"))
									p.pos = u.x1 == v.x0 ? u.x0 : u.x1; // contre-épreuve : l'autre mur de la première pièce
								p.le = AuPas((lo + hi) / 2, NK_PLAN_APP_OPENING_STEP);
								p.compris = NkString("Une porte de 0,90 m entre ") + Quotes(a->name) + " et " + Quotes(b->name) + ", au milieu de leur mur commun.";
								return true;
							}
						}
						if (u.y1 == v.y0 || v.y1 == u.y0) {
							const nk_int64 lo = u.x0 > v.x0 ? u.x0 : v.x0, hi = u.x1 < v.x1 ? u.x1 : v.x1;
							if (hi - lo >= margin) {
								p.orientation = plan::NkPlanOrientation::NK_PlanOrientation_H;
								p.pos = u.y1 == v.y0 ? u.y1 : u.y0;
								if (Mutation("ia_mauvais_mur"))
									p.pos = u.y1 == v.y0 ? u.y0 : u.y1;
								p.le = AuPas((lo + hi) / 2, NK_PLAN_APP_OPENING_STEP);
								p.compris = NkString("Une porte de 0,90 m entre ") + Quotes(a->name) + " et " + Quotes(b->name) + ", au milieu de leur mur commun.";
								return true;
							}
						}
					}
				p.reason = Quotes(a->name) + " et " + Quotes(b->name) + " n'ont pas de mur commun assez long pour une porte.";
				return false;
			}
			if (count >= 3 && m[0] == "fenetre") {
				nk_int32 ra = -1;
				const plan::NkPlanRoom *a = RoomById(*n, m[1], ra);
				if (!a || a->rects.Empty()) {
					p.reason = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verb = NkPlanAppVerb::NK_PlanAppVerb_SetWindow;
				Dimension(a->rects[0], m[2], p.orientation, p.pos, p.le);
				p.compris = NkString("Une fenêtre de 1,20 m au ") + m[2] + " de " + Quotes(a->name) + ".";
				return true;
			}
			if (count >= 6 && m[0] == "piece") {
				const nk_int64 lx = AuPas(Integer(m[2]), NK_PLAN_APP_WALL_STEP), ly = AuPas(Integer(m[3]), NK_PLAN_APP_WALL_STEP);
				if (lx < NK_PLAN_APP_DIMENSION_MIN || ly < NK_PLAN_APP_DIMENSION_MIN) {
					p.reason = "Une pièce fait au moins 0,50 m de côté.";
					return false;
				}
				// le rectangle de référence : la pièce dite, sinon tout le niveau (hors terrasses)
				plan::NkPlanRect r;
				bool found = false;
				nk_int32 rr = -1;
				const plan::NkPlanRoom *ref = RoomById(*n, m[5], rr);
				if (ref && !ref->rects.Empty()) {
					r = ref->rects[0];
					found = true;
				} else {
					for (nk_size i = 0; i < n->rooms.Size(); ++i)
						for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
							const plan::NkPlanRect &q = n->rooms[i].rects[k];
							if (!found) {
								r = q;
								found = true;
								continue;
							}
							r.x0 = q.x0 < r.x0 ? q.x0 : r.x0;
							r.y0 = q.y0 < r.y0 ? q.y0 : r.y0;
							r.x1 = q.x1 > r.x1 ? q.x1 : r.x1;
							r.y1 = q.y1 > r.y1 ? q.y1 : r.y1;
						}
				}
				if (!found) {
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
				p.name = "Pièce";
				for (const NkPlanTypeWord &t : kTypeWords)
					if (m[1] == t.type) {
						p.name = t.label;
						break;
					}
				p.verb = NkPlanAppVerb::NK_PlanAppVerb_AddRoom;
				p.compris = NkString("Une pièce ") + Quotes(p.name) + " de " + NkPlanAppMeters(lx) + " × " + NkPlanAppMeters(ly) + " m au " + dir +
							(ref ? NkString(" de ") + Quotes(ref->name) : NkString(" du niveau")) + ".";
				return true;
			}
			if (count >= 4 && m[0] == "cote") {
				nk_int32 ra = -1;
				const plan::NkPlanRoom *a = RoomById(*n, m[1], ra);
				if (!a) {
					p.reason = NkString("Pièce inconnue : ") + m[1];
					return false;
				}
				p.verb = NkPlanAppVerb::NK_PlanAppVerb_DimensionRoom;
				p.rank = ra;
				p.width = !(m[2] == "profondeur");
				p.value = AuPas(Integer(m[3]), NK_PLAN_APP_WALL_STEP);
				p.compris = Quotes(a->name) + " passe à " + NkPlanAppMeters(p.value) + (p.width ? " m de large (le mur est glisse)." : " m de profondeur (le mur nord glisse).");
				return true;
			}
			p.reason = NkString("Verbe inconnu : ") + line;
			return false;
		}

		bool NkPlanAppComprendre(const NkPlanAppState &e, const char *phrase, NkPlanAppProposition &p) {
			p = NkPlanAppProposition();
			p.phrase = phrase ? phrase : "";
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n) {
				p.reason = "Montre d'abord un niveau (pas le plan de masse).";
				return false;
			}
			char t[512];
			Normalize(phrase, t, sizeof(t));
			nk_int32 ranks[4] = {}, positions[4] = {};
			Count count[6];
			const nk_int32 nn = Numbers(t, count, 6);
			nk_int32 pd = -1;
			const char *dir = Direction(t, pd);
			const bool door = Word(t, "porte") >= 0, window = Word(t, "fenetre") >= 0;
			const bool dimensionW = Word(t, "large") >= 0 || Word(t, "largeur") >= 0;
			const bool dimensionD = Word(t, "profond") >= 0 || Word(t, "profondeur") >= 0 || Word(t, "long") >= 0 || Word(t, "longueur") >= 0;
			NkString line;
			if (door) {
				const nk_int32 k = CitedRooms(*n, t, ranks, positions);
				if (k >= 2)
					line = NkString("porte ") + n->rooms[static_cast<nk_size>(ranks[0])].id + " " + n->rooms[static_cast<nk_size>(ranks[1])].id;
				else if (k == 1 && dir)
					line = NkString("porte ") + n->rooms[static_cast<nk_size>(ranks[0])].id + " " + dir;
				else {
					p.reason = "Pour une porte, nomme les deux pièces (« entre la chambre et l'escalier ») ou une pièce et un côté (« au sud du séjour »).";
					return false;
				}
			} else if (window) {
				const nk_int32 k = CitedRooms(*n, t, ranks, positions);
				if (k < 1) {
					p.reason = "Pour une fenêtre, nomme la pièce et son côté (« au sud du bureau »).";
					return false;
				}
				line = NkString("fenetre ") + n->rooms[static_cast<nk_size>(ranks[0])].id + " " + (dir ? dir : "sud");
			} else if ((dimensionW || dimensionD) && nn >= 1) {
				const nk_int32 k = CitedRooms(*n, t, ranks, positions);
				if (k < 1) {
					p.reason = "Nomme la pièce dont la cote change (« la chambre fait 4,50 de large »).";
					return false;
				}
				line = NkString("cote ") + n->rooms[static_cast<nk_size>(ranks[0])].id + (dimensionD && !dimensionW ? " profondeur " : " largeur ") +
						NkString::Format("%lld", static_cast<long long>(Units(count[nn - 1].v)));
			} else {
				// une pièce à ajouter : son type, sa taille (L x P, ou une surface), son côté et sa voisine
				const NkPlanTypeWord *type = nullptr;
				nk_int32 ptype = -1;
				for (const NkPlanTypeWord &tm : kTypeWords) {
					const nk_int32 q = Word(t, tm.word);
					if (q >= 0 && (ptype < 0 || q < ptype)) {
						type = &tm;
						ptype = q;
					}
				}
				if (!type) {
					p.reason = "Je n'ai pas compris. Essaie : « ajoute une chambre de 4 x 4 au nord du rangement », « pose une porte entre la chambre et "
							   "l'escalier », « la chambre fait 4,50 de large ».";
					return false;
				}
				// (26/12) un type de pièce cité ne suffit pas : il faut un verbe (ou un « nouvelle ») qui demande l'ajout
				if (!AddRequest(t) && !Mutation("ajout_sans_verbe")) {
					p.reason = NkString("Je n'ajoute une pièce que si on me le demande (« ajoute une chambre de 4 x 4 au nord du rangement », "
										"« crée un bureau… »). Pour le reste, essaie « Demander à Ilyana ».");
					return false;
				}
				nk_int64 lx = 0, ly = 0;
				// « 4 x 4 », « 4 sur 3,5 », ou « 12 m2 »
				for (nk_int32 i = 0; i + 1 < nn && lx == 0; ++i) {
					const nk_int32 between = count[i].end;
					const char *x = t + between;
					if (Word(x, "x") == 0 || Word(x, "sur") == 0 || Word(x, "par") == 0) {
						lx = Units(count[i].v);
						ly = Units(count[i + 1].v);
					}
				}
				if (lx == 0)
					for (nk_int32 i = 0; i < nn && lx == 0; ++i)
						if (Word(t + count[i].end, "m2") == 0 || Word(t + count[i].end, "metres carres") == 0) {
							const double c = math::NkSqrt(static_cast<float32>(count[i].v));
							lx = ly = Units(c);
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
				nk_int32 neighbor = -1;
				if (dir) {
					const nk_int32 k = CitedRooms(*n, t, ranks, positions, pd);
					if (k >= 1)
						neighbor = ranks[0];
				}
				line = NkString("piece ") + type->type + NkString::Format(" %lld %lld ", static_cast<long long>(lx), static_cast<long long>(ly)) + (dir ? dir : "est") + " " +
						(neighbor >= 0 ? n->rooms[static_cast<nk_size>(neighbor)].id : NkString("tout"));
			}
			p.comprise = NkPlanAppParseVerb(e, line.CStr(), p);
			p.phrase = phrase ? phrase : "";
			return p.comprise;
		}

		void NkPlanAppEssayer(const NkPlanAppState &e, NkPlanAppProposition &p) {
			p.allowed = false;
			p.rules.Clear();
			p.broken = 0;
			if (!p.comprise)
				return;
			NkPlanAppState c;
			CopyState(e, c);
			NkPlanAppReconstruire(c);
			NkVector<NkPlanAppRuleView> before;
			nk_int32 ta = 0, va = 0;
			NkPlanAppRulesInWords(c.doc, before, ta, va);
			p.allowed = Make(c, p);
			if (!p.allowed) {
				p.reason = c.message.Empty() ? NkString("Refusé par le plan.") : c.message;
				return;
			}
			NkPlanAppRulesInWords(c.doc, p.rules, p.met, p.checked);
			for (nk_size i = 0; i < p.rules.Size() && i < before.Size(); ++i)
				if (before[i].state != NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error && p.rules[i].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error)
					++p.broken;
		}

		bool NkPlanAppApply(NkPlanAppState &e, const NkPlanAppProposition &p) {
			if (!p.comprise || !p.allowed)
				return false;
			return Make(e, p);
		}

	} // namespace planapp
} // namespace nkentseu
