// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKPlan/NkPlanDocument.cpp — le lecteur et l'écrivain du format .nkplan (voir l'en-tête), sans std.
// =============================================================================
#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanShapes.h" // (FORMES-2) les côtés d'une salle polygonale, pour vérifier ses ouvertures
#include "NKPlan/NkPlanModel.h"	 // (FORMES-2) la hauteur des portes, pour une salle sphérique
#include "NKPlatform/NkEnv.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace plan {

		namespace {
			bool Equal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			NkString Integer(nk_int64 v) {
				char tmp[24];
				int k = 0;
				const bool neg = v < 0;
				nk_uint64 a = neg ? static_cast<nk_uint64>(-(v + 1)) + 1u : static_cast<nk_uint64>(v);
				do {
					tmp[k++] = static_cast<char>('0' + static_cast<int>(a % 10u));
					a /= 10u;
				} while (a);
				char buf[26];
				int n = 0;
				if (neg)
					buf[n++] = '-';
				while (k)
					buf[n++] = tmp[--k];
				return NkString(buf, static_cast<nk_size>(n));
			}

			NkString Line(nk_int32 l) {
				return NkString("ligne ") + Integer(l) + " : ";
			}

			/// Un mot de la ligne : nu (un mot-clé, un identifiant, un nombre) ou cité (un texte entre guillemets).
			struct Token {
					NkString text;
					bool cites = false;
			};

			bool IsSpace(char c) {
				return c == ' ' || c == '\t';
			}

			/// Coupe une ligne en jetons. Faux (et la phrase) si un guillemet n'est pas fermé ou un échappement
			/// inconnu.
			bool Split(const char *l, nk_size n, NkVector<Token> &output, NkString &sentence) {
				output.Clear();
				nk_size i = 0;
				while (i < n) {
					while (i < n && IsSpace(l[i]))
						++i;
					if (i >= n)
						break;
					Token j;
					if (l[i] == '"') {
						j.cites = true;
						++i;
						bool closed = false;
						while (i < n) {
							const char c = l[i];
							if (c == '"') {
								closed = true;
								++i;
								break;
							}
							if (c == '\\') {
								if (i + 1 >= n) {
									sentence = "un « \\ » termine la ligne dans un texte";
									return false;
								}
								const char e = l[i + 1];
								if (e == '\\' || e == '"')
									j.text.Append(e);
								else if (e == 'n')
									j.text.Append('\n');
								else {
									sentence = NkString("échappement inconnu « \\") + NkString(&l[i + 1], 1) +
											   " » (seuls \\\\, \\\" et \\n existent)";
									return false;
								}
								i += 2;
								continue;
							}
							j.text.Append(c);
							++i;
						}
						if (!closed) {
							sentence = "guillemet non fermé";
							return false;
						}
						if (i < n && !IsSpace(l[i])) {
							sentence = "un texte entre guillemets doit être suivi d'un espace";
							return false;
						}
					} else {
						const nk_size d = i;
						while (i < n && !IsSpace(l[i])) {
							if (l[i] == '"') {
								sentence = "guillemet au milieu d'un mot";
								return false;
							}
							++i;
						}
						j.text = NkString(l + d, i - d);
					}
					output.PushBack(j);
				}
				return true;
			}

			bool IsIdent(const NkString &s) {
				if (s.Empty())
					return false;
				const char *p = s.CStr();
				for (nk_size i = 0; i < s.Length(); ++i) {
					const char c = p[i];
					const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
									c == '_' || c == '-';
					if (!ok)
						return false;
				}
				return true;
			}

			/// Le curseur sur les jetons d'une ligne : chaque lecture qui échoue écrit une phrase claire.
			struct Cursor {
					const NkVector<Token> &t;
					nk_size i;
					nk_int32 line;
					NkPlanError &err;

					bool Finished() const {
						return i >= t.Size();
					}

					bool Failure(const NkString &sentence) {
						err.line = line;
						err.message = Line(line) + sentence;
						return false;
					}

					bool Missing(const char *quoi) {
						return Failure(NkString("il manque ") + quoi + " après « " + t[0].text + " »");
					}

					/// Le mot-clé attendu, nu.
					bool Word(const char *expected) {
						if (Finished())
							return Failure(NkString("il manque « ") + expected + " » dans « " + t[0].text + " »");
						if (t[i].cites || !(t[i].text == expected))
							return Failure(NkString("« ") + expected + " » attendu, lu « " + t[i].text + " »");
						++i;
						return true;
					}

					/// Le prochain mot est-il ce mot-clé (nu) ? S'il l'est, il est consommé.
					bool Si(const char *word) {
						if (!Finished() && !t[i].cites && t[i].text == word) {
							++i;
							return true;
						}
						return false;
					}

					bool Ident(NkString &output, const char *quoi) {
						if (Finished())
							return Missing(quoi);
						if (t[i].cites || !IsIdent(t[i].text))
							return Failure(NkString("« ") + t[i].text + " » n'est pas un identifiant valide pour " +
										   quoi + " (lettres sans accent, chiffres, _ et -)");
						output = t[i].text;
						++i;
						return true;
					}

					bool Text(NkString &output, const char *quoi) {
						if (Finished())
							return Missing(quoi);
						if (!t[i].cites)
							return Failure(NkString(quoi) + " s'écrit entre guillemets (lu « " + t[i].text + " »)");
						output = t[i].text;
						++i;
						return true;
					}

					bool Number(nk_int64 &output, const char *quoi) {
						if (Finished())
							return Missing(quoi);
						if (t[i].cites || !NkPlanParseNumber(t[i].text.CStr(), output))
							return Failure(NkString("« ") + t[i].text + " » n'est pas un nombre pour " + quoi +
										   " (point décimal, quatre décimales au plus)");
						++i;
						return true;
					}

					bool Direction(NkPlanOrientation &output) {
						if (Finished())
							return Missing("le sens du mur (v ou h)");
						if (!t[i].cites && t[i].text == "v")
							output = NkPlanOrientation::NK_PlanOrientation_V;
						else if (!t[i].cites && t[i].text == "h")
							output = NkPlanOrientation::NK_PlanOrientation_H;
						else
							return Failure(NkString("le mur est « v » (x constant) ou « h » (y constant), pas « ") +
										   t[i].text + " »");
						++i;
						return true;
					}

					bool Rect(NkPlanRect &r, const char *quoi) {
						if (!Number(r.x0, quoi) || !Number(r.y0, quoi) || !Number(r.x1, quoi) || !Number(r.y1, quoi))
							return false;
						if (r.x0 >= r.x1 || r.y0 >= r.y1)
							return Failure(NkString(quoi) + " est vide ou retourné (il faut x0 < x1 et y0 < y1)");
						return true;
					}

					bool End() {
						if (!Finished())
							return Failure(NkString("mot en trop « ") + t[i].text + " » à la fin de « " + t[0].text +
										   " »");
						return true;
					}
			};

			void Escape(NkString &out, const NkString &s) {
				out.Append('"');
				const char *p = s.CStr();
				for (nk_size i = 0; i < s.Length(); ++i) {
					const char c = p[i];
					if (c == '\\')
						out.Append("\\\\");
					else if (c == '"')
						out.Append("\\\"");
					else if (c == '\n')
						out.Append("\\n");
					else
						out.Append(c);
				}
				out.Append('"');
			}

			const char *DirectionText(NkPlanOrientation s) {
				return s == NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h";
			}

			NkString N(nk_int64 v) {
				return NkPlanNumberText(v);
			}

			// ---------------- (version 3) les formes
			/// Le prochain jeton est-il un nombre (sans le consommer) ?
			bool NumberFollows(const Cursor &c) {
				nk_int64 v = 0;
				return !c.Finished() && !c.t[c.i].cites && NkPlanParseNumber(c.t[c.i].text.CStr(), v);
			}

			/// Un polygone est-il convexe et non dégénéré (chaque côté laisse tous les autres sommets du même côté, au
			/// sens strict pour ses voisins) ? En entiers : les produits vectoriels tiennent (coordonnées < 1e9).
			bool Convex(const NkVector<NkPlanPoint> &p) {
				const nk_size n = p.Size();
				if (n < 3)
					return false;
				int sign = 0;
				for (nk_size i = 0; i < n; ++i) {
					const NkPlanPoint &a = p[i], &b = p[(i + 1) % n];
					if (a.x == b.x && a.y == b.y)
						return false;
					for (nk_size k = 0; k < n; ++k) {
						if (k == i || k == (i + 1) % n)
							continue;
						const nk_int64 cr = (b.x - a.x) * (p[k].y - a.y) - (b.y - a.y) * (p[k].x - a.x);
						const int s = cr > 0 ? 1 : (cr < 0 ? -1 : 0);
						if (s == 0)
							return false; // trois sommets alignés : un sommet de trop ou un polygone plat
						if (sign == 0)
							sign = s;
						else if (s != sign)
							return false;
					}
				}
				return true;
			}

			/// Lit la suite d'une ligne « forme » (après le mot « forme »). Le niveau sert aux vérifications de nom.
			bool ReadShape(Cursor &c, const NkPlanLevel &nv, NkPlanShape &f) {
				if (!c.Ident(f.id, "la forme"))
					return false;
				if (f.id == "dehors")
					return c.Failure("« dehors » est réservé à l'extérieur : ce n'est pas un nom de forme");
				if (NkPlanShapeIndex(nv, f.id) >= 0 || NkPlanRoomIndex(nv, f.id) >= 0)
					return c.Failure(NkString("le nom « ") + f.id + " » est déjà pris dans ce niveau (pièce ou forme)");
				NkString kind;
				if (!c.Ident(kind, "le genre de la forme"))
					return false;
				bool hall = false;
				if (kind == "salle") {
					hall = true;
					if (!c.Ident(f.type, "le type de la salle") || !c.Text(f.name, "le nom de la salle"))
						return false;
					// (FORMES-2) « sphere » : une salle ronde dont le mur est une demi-sphère posée au sol
					const bool sphere = c.Si("sphere");
					if (sphere || c.Si("cercle")) {
						f.kind = NkPlanShapeKind::NK_PlanShapeKind_Round_Hall;
						f.sphere = sphere;
						if (!c.Number(f.cx, "le centre") || !c.Number(f.cy, "le centre") || !c.Number(f.r, "le rayon"))
							return false;
						if (f.r <= 0)
							return c.Failure(sphere ? "le rayon d'une salle sphérique doit être positif"
													: "le rayon d'une salle ronde doit être positif");
					} else if (c.Si("poly")) {
						f.kind = NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
						while (NumberFollows(c)) {
							NkPlanPoint p;
							if (!c.Number(p.x, "un sommet") || !c.Number(p.y, "un sommet"))
								return false;
							f.points.PushBack(p);
						}
						if (f.points.Size() < 3)
							return c.Failure("une salle polygonale a au moins trois sommets (« poly x y x y x y »)");
						if (!Convex(f.points))
							return c.Failure(
								"une salle polygonale doit être CONVEXE, sans sommet aligné ni répété (une pièce "
								"en L s'écrit en rectangles)");
					} else
						return c.Failure(
							"une salle est « cercle cx cy r », « sphere cx cy r » ou « poly x y x y ... »");
				} else if (kind == "mur") {
					if (!c.Word("arc"))
						return false;
					f.kind = NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall;
					if (!c.Number(f.cx, "le centre") || !c.Number(f.cy, "le centre") || !c.Number(f.r, "le rayon") ||
						!c.Number(f.a0, "l'angle de départ") || !c.Number(f.a1, "l'angle d'arrivée"))
						return false;
					if (f.r <= 0)
						return c.Failure("le rayon d'un mur en arc doit être positif");
					if (f.a1 <= f.a0 || f.a1 - f.a0 > 360 * NK_PLAN_UNITS_PER_METER)
						return c.Failure("un mur en arc va de a0 à a1 > a0, sur un tour au plus");
				} else if (kind == "colonne" || kind == "coupole") {
					f.kind = kind == "colonne" ? NkPlanShapeKind::NK_PlanShapeKind_Column
											   : NkPlanShapeKind::NK_PlanShapeKind_Dome;
					if (!c.Number(f.cx, "le centre") || !c.Number(f.cy, "le centre") || !c.Number(f.r, "le rayon"))
						return false;
					if (f.r <= 0)
						return c.Failure(NkString("le rayon d'une ") + kind + " doit être positif");
				} else if (kind == "toit") {
					if (c.Si("deux_pans"))
						f.kind = NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof;
					else if (c.Si("quatre_pans"))
						f.kind = NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof;
					else if (c.Si("voute")) // (FORMES-2) une voûte en berceau : pas de pente, un axe (« faitage »)
						f.kind = NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof;
					else
						return c.Failure("un toit est « deux_pans », « quatre_pans » ou « voute »");
					// (avant FORMES-2 : la pente toujours lue)
					// if (!c.Rect(f.rect, "le rectangle du toit") || !c.Mot("pente") || !c.Nombre(f.pente, "la pente"))
					//	return false;
					if (!c.Rect(f.rect, "le rectangle du toit"))
						return false;
					if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof) {
						if (!c.Word("pente") || !c.Number(f.pitch, "la pente"))
							return false;
						if (f.pitch <= 0 || f.pitch >= 80 * NK_PLAN_UNITS_PER_METER)
							return c.Failure("la pente d'un toit est entre 0 et 80 degrés");
					}
					if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof ||
						f.kind == NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof) {
						if (!c.Word("faitage"))
							return false;
						if (c.Si("x"))
							f.ridge = NkPlanOrientation::NK_PlanOrientation_H;
						else if (c.Si("y"))
							f.ridge = NkPlanOrientation::NK_PlanOrientation_V;
						else
							return c.Failure("le faîtage est parallèle à « x » ou à « y »");
					}
				} else if (kind == "escalier") {
					if (!c.Word("tournant"))
						return false;
					f.kind = NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair;
					nk_int64 steps = 0;
					if (!c.Number(f.cx, "le centre") || !c.Number(f.cy, "le centre") ||
						!c.Number(f.r, "le rayon intérieur") || !c.Number(f.r2, "le rayon extérieur") ||
						!c.Word("depart") || !c.Number(f.a0, "l'angle de départ") || !c.Word("tour") ||
						!c.Number(f.a1, "l'angle parcouru") || !c.Word("marches") ||
						!c.Number(steps, "le nombre de marches"))
						return false;
					if (f.r < 0 || f.r2 <= f.r)
						return c.Failure("un escalier tournant a 0 <= rayon intérieur < rayon extérieur");
					if (f.a1 == 0 || f.a1 > 720 * NK_PLAN_UNITS_PER_METER || f.a1 < -720 * NK_PLAN_UNITS_PER_METER)
						return c.Failure("un escalier tournant parcourt un angle non nul, deux tours au plus");
					if (steps % NK_PLAN_UNITS_PER_METER != 0 || steps < 2 * NK_PLAN_UNITS_PER_METER ||
						steps > 200 * NK_PLAN_UNITS_PER_METER)
						return c.Failure("un escalier tournant a un nombre entier de marches, de 2 à 200");
					f.steps = static_cast<nk_int32>(steps / NK_PLAN_UNITS_PER_METER);
				} else
					return c.Failure(NkString("forme inconnue « ") + kind +
									 " » (attendus : salle, mur arc, colonne, coupole, toit, escalier tournant)");
				// les options, dans un ordre libre
				while (!c.Finished()) {
					if (c.Si("ep")) {
						// (FORMES-2) aussi l'épaisseur de la coque d'une voûte
						if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Dome &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof)
							return c.Failure(
								"« ep » ne vaut que pour une salle, un mur en arc, une coupole ou une voûte");
						if (!c.Number(f.thickness, "l'épaisseur"))
							return false;
						if (f.thickness <= 0)
							return c.Failure("l'épaisseur doit être positive");
					} else if (c.Si("h")) {
						if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Column)
							return c.Failure("« h » ne vaut que pour une colonne");
						if (!c.Number(f.height, "la hauteur"))
							return false;
						if (f.height <= 0)
							return c.Failure("la hauteur d'une colonne doit être positive");
					} else if (c.Si("debord")) {
						if (f.kind != NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof &&
							f.kind != NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof)
							return c.Failure("« debord » ne vaut que pour un toit");
						if (!c.Number(f.overhang, "le débord"))
							return false;
						if (f.overhang < 0)
							return c.Failure("le débord d'un toit ne peut pas être négatif");
					} else if (hall && c.Si("logement")) {
						if (!c.Ident(f.dwelling, "le logement"))
							return false;
					} else if (hall && c.Si("matiere")) {
						if (!c.Ident(f.material, "la matière"))
							return false;
					} else if (hall && c.Si("muet")) {
						f.nameHidden = true;
					} else
						return c.Failure(NkString("mot inconnu « ") + c.t[c.i].text + " » dans une forme");
				}
				if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Dome && f.thickness >= f.r)
					return c.Failure("l'épaisseur d'une coupole doit être plus petite que son rayon");
				if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Round_Hall && 2 * f.r <= f.thickness)
					return c.Failure("le mur d'une salle ronde est plus épais que son diamètre");
				// (FORMES-2) la coque d'une voûte est moins épaisse que sa demi-portée
				if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof) {
					const nk_int64 span = f.ridge == NkPlanOrientation::NK_PlanOrientation_H ? f.rect.y1 - f.rect.y0
																							 : f.rect.x1 - f.rect.x0;
					if (span <= 0 || 2 * f.thickness >= span)
						return c.Failure(
							"une voûte couvre un rectangle de portée positive, plus large que deux fois son épaisseur");
				}
				return true;
			}

			/// Lit la suite d'une ligne « ouverture » (après le mot « ouverture »).
			bool ReadCurvedOpening(Cursor &c, NkPlanCurvedOpening &o) {
				if (c.Si("porte")) {
					o.door = true;
					if (!c.Ident(o.type, "le type de porte"))
						return false;
				} else if (!c.Si("fenetre"))
					return c.Failure("une ouverture est « porte <type> » ou « fenetre »");
				// (FORMES-2) sur une salle polygonale, l'ouverture se place par « cote k centre c » au lieu de « angle
				// a » (avant : « angle » seul, voir la ligne en commentaire) if (!c.Mot("sur") || !c.Ident(o.forme, "la
				// forme percée") || !c.Mot("angle") || !c.Nombre(o.angle, "l'angle") ||
				//	!c.Mot("largeur") || !c.Nombre(o.largeur, "la largeur"))
				//	return false;
				if (!c.Word("sur") || !c.Ident(o.shape, "la forme percée"))
					return false;
				if (c.Si("cote")) {
					nk_int64 k = 0;
					if (!c.Number(k, "le numéro du côté"))
						return false;
					if (k % NK_PLAN_UNITS_PER_METER != 0 || k < NK_PLAN_UNITS_PER_METER ||
						k > 1000 * NK_PLAN_UNITS_PER_METER)
						return c.Failure("le côté percé est un numéro entier, 1 pour le côté du 1er sommet au 2e");
					o.side = static_cast<nk_int32>(k / NK_PLAN_UNITS_PER_METER);
					if (!c.Word("centre") || !c.Number(o.center, "la distance du 1er sommet du côté au milieu"))
						return false;
				} else if (!c.Word("angle") || !c.Number(o.angle, "l'angle"))
					return false;
				if (!c.Word("largeur") || !c.Number(o.width, "la largeur"))
					return false;
				if (o.width <= 0)
					return c.Failure("la largeur d'une ouverture doit être positive");
				if (!o.door) {
					if (!c.Word("allege") || !c.Number(o.sill, "l'allège") || !c.Word("hauteur") ||
						!c.Number(o.height, "la hauteur"))
						return false;
					if (o.sill < 0 || o.height <= 0)
						return c.Failure("une fenêtre a une allège positive ou nulle et une hauteur positive");
				}
				while (!c.Finished()) {
					if (o.door && c.Si("hauteur")) {
						if (!c.Number(o.height, "la hauteur"))
							return false;
						if (o.height <= 0)
							return c.Failure("la hauteur d'une porte doit être positive");
					} else if (c.Si("vers")) {
						if (!c.Ident(o.toward, "ce sur quoi elle donne"))
							return false;
					} else if (c.Si("nom")) {
						if (!c.Text(o.name, "le nom de l'ouverture"))
							return false;
					} else
						return c.Failure(NkString("mot inconnu « ") + c.t[c.i].text + " » dans une ouverture");
				}
				return true;
			}

			bool RoomOrOutside(const NkPlanLevel &n, const NkString &id) {
				return id == "dehors" || NkPlanRoomIndex(n, id) >= 0;
			}

			/// Les références d'un niveau, vérifiées quand il est entièrement lu.
			/// (FORMES-2) « murExt » : l'épaisseur des murs extérieurs du plan, pour les côtés percés d'une salle
			/// polygonale.
			bool CheckLevel(const NkPlanLevel &n, nk_int64 wallExt, NkPlanError &err) {
				auto failure = [&err](nk_int32 l, const NkString &sentence) {
					err.line = l;
					err.message = Line(l) + sentence;
					return false;
				};
				// (23/12, vu sur un plan réel) « dehors » peut être cité : un muret entre une pièce et l'extérieur
				for (nk_size i = 0; i < n.noWallPairs.Size(); ++i) {
					const NkPlanPair &p = n.noWallPairs[i];
					if (!RoomOrOutside(n, p.a) || !RoomOrOutside(n, p.b))
						return failure(p.line,
									   NkString("« sans_mur » cite une pièce inconnue du niveau « ") + n.id + " »");
				}
				for (nk_size i = 0; i < n.lowWalls.Size(); ++i) {
					const NkPlanPair &p = n.lowWalls[i];
					if (!RoomOrOutside(n, p.a) || !RoomOrOutside(n, p.b))
						return failure(p.line,
									   NkString("« muret » cite une pièce inconnue du niveau « ") + n.id + " »");
				}
				for (nk_size i = 0; i < n.solidWalls.Size(); ++i)
					if (NkPlanRoomIndex(n, n.solidWalls[i].room) < 0)
						return failure(n.solidWalls[i].line,
									   NkString("« plein » cite une pièce inconnue « ") + n.solidWalls[i].room + " »");
				for (nk_size i = 0; i < n.doors.Size(); ++i) {
					const NkPlanDoor &d = n.doors[i];
					if (!RoomOrOutside(n, d.a))
						return failure(d.line, NkString("la porte cite une pièce inconnue « ") + d.a + " »");
					if (!RoomOrOutside(n, d.b))
						return failure(d.line, NkString("la porte cite une pièce inconnue « ") + d.b + " »");
					if (!d.toward.Empty() && !(d.toward == d.a) && !(d.toward == d.b))
						return failure(d.line, NkString("la porte s'ouvre vers « ") + d.toward + " », qui n'est ni « " +
												   d.a + " » ni « " + d.b + " »");
				}
				for (nk_size i = 0; i < n.windows.Size(); ++i) {
					const NkPlanWindow &f = n.windows[i];
					if (NkPlanRoomIndex(n, f.room) < 0)
						return failure(f.line, NkString("la fenêtre cite une pièce inconnue « ") + f.room + " »");
					if (!f.toward.Empty() && !RoomOrOutside(n, f.toward))
						return failure(f.line,
									   NkString("la fenêtre donne sur une pièce inconnue « ") + f.toward + " »");
				}
				for (nk_size i = 0; i < n.rooms.Size(); ++i) {
					const NkPlanRoom &q = n.rooms[i];
					if (!q.bedroom.Empty() && NkPlanRoomIndex(n, q.bedroom) < 0)
						return failure(q.line, NkString("la pièce « ") + q.id + " » dépend d'une chambre inconnue « " +
												   q.bedroom + " »");
				}
				// (version 3) une forme ne porte pas le nom d'une pièce écrite après elle ; une ouverture courbe perce
				// le mur d'une salle ronde ou d'un mur en arc, dans son étendue, sans chevaucher une autre ouverture
				for (nk_size i = 0; i < n.shapes.Size(); ++i)
					if (NkPlanRoomIndex(n, n.shapes[i].id) >= 0)
						return failure(n.shapes[i].line,
									   NkString("le nom « ") + n.shapes[i].id + " » est déjà pris par une pièce");
				const double kHalfTurnTenThousandths = 1800000.0, kPi = 3.14159265358979323846;
				for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
					const NkPlanCurvedOpening &o = n.curvedOpenings[i];
					const nk_int32 k = NkPlanShapeIndex(n, o.shape);
					if (k < 0)
						return failure(o.line, NkString("l'ouverture perce une forme inconnue « ") + o.shape + " »");
					const NkPlanShape &f = n.shapes[static_cast<nk_size>(k)];
					// (FORMES-2) une salle polygonale se perce par « cote k centre c » ; avant : salle ronde ou mur en
					// arc seuls if (f.genre != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall && f.genre !=
					// NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall)
					//	return echec(o.ligne, NkString("une ouverture courbe perce une salle ronde ou un mur en arc, pas
					// « ") + f.id + " »");
					if (o.side > 0 && f.kind != NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall)
						return failure(o.line,
									   NkString("« cote » place une ouverture sur une salle polygonale, pas sur « ") +
										   f.id + " »");
					if (o.side == 0 && f.kind != NkPlanShapeKind::NK_PlanShapeKind_Round_Hall &&
						f.kind != NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall)
						return failure(
							o.line,
							NkString("une ouverture par angle perce une salle ronde ou un mur en arc ; une salle "
									 "polygonale se perce par « cote k centre c », pas « ") +
								f.id + " »");
					if (!o.toward.Empty() && !RoomOrOutside(n, o.toward) && NkPlanShapeIndex(n, o.toward) < 0)
						return failure(o.line,
									   NkString("l'ouverture donne sur une pièce inconnue « ") + o.toward + " »");
					if (!o.door && o.sill + o.height > n.h)
						return failure(o.line,
									   NkString("la fenêtre dépasse la hauteur d'étage du niveau « ") + n.id + " »");
					// (FORMES-2) dans une salle sphérique, une ouverture reste sous les quatre cinquièmes du rayon (le
					// mur y est encore assez droit pour porter un cadre)
					if (f.sphere) {
						const nk_int64 top =
							o.door ? (o.height > 0 ? o.height : NK_PLAN_DOOR_HEIGHT) : o.sill + o.height;
						if (5 * top > 4 * f.r)
							return failure(o.line, NkString("l'ouverture monte trop haut dans la salle sphérique « ") +
													   f.id + " » (aux quatre cinquièmes de son rayon au plus)");
					}
					if (o.side > 0) {
						// le côté existe ; l'ouverture tient dans sa partie sans onglet ; elle ne chevauche pas une
						// autre ouverture du même côté (en demi-unités : milieu 2 c, demi-largeur l)
						NkPlanPolySide cc;
						if (!NkPlanPolySideAt(f, o.side, f.thickness > 0 ? f.thickness : wallExt, cc))
							return failure(o.line, NkString("la salle « ") + f.id + " » n'a pas de côté " +
													   N(static_cast<nk_int64>(o.side) * NK_PLAN_UNITS_PER_METER));
						const double m2 = 2.0 * static_cast<double>(o.center), l = static_cast<double>(o.width);
						if (m2 - l < cc.sMin - 0.5 || m2 + l > cc.sMax + 0.5)
							return failure(o.line, NkString("l'ouverture sort du côté ") +
													   N(static_cast<nk_int64>(o.side) * NK_PLAN_UNITS_PER_METER) +
													   " de « " + f.id + " » (onglets des angles compris)");
						for (nk_size j = 0; j < i; ++j) {
							const NkPlanCurvedOpening &p = n.curvedOpenings[j];
							if (!(p.shape == o.shape) || p.side != o.side)
								continue;
							const double gap = m2 - 2.0 * static_cast<double>(p.center);
							if ((gap < 0 ? -gap : gap) < l + static_cast<double>(p.width))
								return failure(
									o.line, NkString("l'ouverture chevauche une autre ouverture du même côté de « ") +
												f.id + " »");
						}
						continue;
					}
					// sa demi-largeur angulaire, en dix-millièmes de degré
					const double half =
						static_cast<double>(o.width) / (2.0 * static_cast<double>(f.r)) * kHalfTurnTenThousandths / kPi;
					if (half >= 900000.0)
						return failure(o.line,
									   NkString("l'ouverture est plus large que le demi-tour du mur « ") + f.id + " »");
					if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall &&
						(static_cast<double>(o.angle) - half < static_cast<double>(f.a0) ||
						 static_cast<double>(o.angle) + half > static_cast<double>(f.a1)))
						return failure(o.line, NkString("l'ouverture sort du mur en arc « ") + f.id + " »");
					for (nk_size j = 0; j < i; ++j) {
						const NkPlanCurvedOpening &p = n.curvedOpenings[j];
						if (!(p.shape == o.shape))
							continue;
						const double halfP = static_cast<double>(p.width) / (2.0 * static_cast<double>(f.r)) *
											 kHalfTurnTenThousandths / kPi;
						double gap = static_cast<double>(o.angle - p.angle);
						while (gap > kHalfTurnTenThousandths)
							gap -= 2.0 * kHalfTurnTenThousandths;
						while (gap < -kHalfTurnTenThousandths)
							gap += 2.0 * kHalfTurnTenThousandths;
						if ((gap < 0 ? -gap : gap) < half + halfP)
							return failure(o.line, NkString("l'ouverture chevauche une autre ouverture du mur « ") +
													   f.id + " »");
					}
				}
				return true;
			}
		} // namespace

		NkPlanMutation NkPlanActiveMutation() {
			static int read = -1;
			static NkPlanMutation m = NkPlanMutation::NK_PlanMutation_None;
			if (read < 0) {
				const char *v = env::GetEnvVar("NK_PLAN_MUTATION");
				if (Equal(v, "ecrivain_oublie_sens"))
					m = NkPlanMutation::NK_PlanMutation_Writer_Forgets_Direction;
				else if (Equal(v, "lecteur_laxiste"))
					m = NkPlanMutation::NK_PlanMutation_Lax_Reader;
				else if (Equal(v, "murs_non_deduits"))
					m = NkPlanMutation::NK_PlanMutation_Walls_Not_Subtracted;
				else if (Equal(v, "sans_mur_ignore"))
					m = NkPlanMutation::NK_PlanMutation_No_Wall_Ignored;
				else if (Equal(v, "cloison_comme_mur"))
					m = NkPlanMutation::NK_PlanMutation_Partition_As_Wall;
				else if (Equal(v, "regles_muettes"))
					m = NkPlanMutation::NK_PlanMutation_Silent_Rules;
				else if (Equal(v, "logements_ignores"))
					m = NkPlanMutation::NK_PlanMutation_Dwellings_Ignored;
				else if (Equal(v, "ouverts_ignores"))
					m = NkPlanMutation::NK_PlanMutation_Open_Types_Ignored;
				else if (Equal(v, "dessin_surface_brute"))
					m = NkPlanMutation::NK_PlanMutation_Drawing_Gross_Area;
				else if (Equal(v, "dessin_cotes_serrees"))
					m = NkPlanMutation::NK_PlanMutation_Drawing_Tight_Dimensions;
				else if (Equal(v, "dessin_sans_logement"))
					m = NkPlanMutation::NK_PlanMutation_Drawing_Without_Dwelling;
				else if (Equal(v, "maquette_ouverture_pleine"))
					m = NkPlanMutation::NK_PlanMutation_Model_Openings_Filled;
				else if (Equal(v, "maquette_face_manquante"))
					m = NkPlanMutation::NK_PlanMutation_Model_Missing_Face;
				else if (Equal(v, "dessin_meubles_sans_garde"))
					m = NkPlanMutation::NK_PlanMutation_Drawing_Unguarded_Furniture;
				else if (Equal(v, "maquette_sans_normales"))
					m = NkPlanMutation::NK_PlanMutation_Model_Without_Normals;
				else if (Equal(v, "escalier_monte_ignore"))
					m = NkPlanMutation::NK_PlanMutation_Stair_Rise_Ignored;
				else if (Equal(v, "usages_naifs"))
					m = NkPlanMutation::NK_PlanMutation_Naive_Uses;
				else if (Equal(v, "maquette_rainure"))
					m = NkPlanMutation::NK_PlanMutation_Model_Groove;
				else if (Equal(v, "maquette_toit_dernier_seul"))
					m = NkPlanMutation::NK_PlanMutation_Model_Roof_Last_Only;
				else if (Equal(v, "maquette_matiere_unique"))
					m = NkPlanMutation::NK_PlanMutation_Model_Single_Material;
				else if (Equal(v, "maquette_sans_vitrage"))
					m = NkPlanMutation::NK_PlanMutation_Model_Without_Glazing;
				else if (Equal(v, "maquette_etages_sans_ouverture"))
					m = NkPlanMutation::NK_PlanMutation_Model_Storeys_Without_Openings;
				else if (Equal(v, "elevation_hauteur_fixe"))
					m = NkPlanMutation::NK_PlanMutation_Elevation_Fixed_Height;
				else if (Equal(v, "elevation_face_inversee"))
					m = NkPlanMutation::NK_PlanMutation_Elevation_Inverted_Face;
				else if (Equal(v, "elevation_sans_occultation"))
					m = NkPlanMutation::NK_PlanMutation_Elevation_Without_Occlusion;
				else {
					// (version 3) les contre-épreuves des formes
					struct Name {
							const char *text;
							NkPlanMutation value;
					};

					static const Name kShapes[] = {
						{"forme_ecrivain_oublie", NkPlanMutation::NK_PlanMutation_Shape_Writer_Forgets},
						{"forme_cercle_diametre", NkPlanMutation::NK_PlanMutation_Shape_Circle_Diameter},
						{"forme_poly_sans_retrait", NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Inset},
						{"forme_arc_sans_ouverture", NkPlanMutation::NK_PlanMutation_Shape_Arc_Without_Opening},
						{"forme_colonne_carree", NkPlanMutation::NK_PlanMutation_Shape_Square_Column},
						{"forme_coupole_aplatie", NkPlanMutation::NK_PlanMutation_Shape_Flattened_Dome},
						{"forme_toit_pente_ignoree", NkPlanMutation::NK_PlanMutation_Shape_Roof_Pitch_Ignored},
						{"forme_quatre_pans_en_deux", NkPlanMutation::NK_PlanMutation_Shape_Hip_Roof_As_Gable},
						{"forme_escalier_sens_ignore", NkPlanMutation::NK_PlanMutation_Shape_Stair_Direction_Ignored},
						{"forme_marches_absentes", NkPlanMutation::NK_PlanMutation_Shape_Steps_Missing},
						{"forme_solides_retournes", NkPlanMutation::NK_PlanMutation_Shape_Flipped_Solids},
						{"forme_coupe_ignoree", NkPlanMutation::NK_PlanMutation_Shape_Section_Ignored},
						{"forme_facade_ignoree", NkPlanMutation::NK_PlanMutation_Shape_Facade_Ignored},
						{"forme_plan_ignore", NkPlanMutation::NK_PlanMutation_Shape_Plan_Ignored},
						{"forme_tremie_absente", NkPlanMutation::NK_PlanMutation_Shape_Stairwell_Missing},
						{"forme_toit_plein", NkPlanMutation::NK_PlanMutation_Shape_Roof_Solid},
						{"forme_pignon_tuile", NkPlanMutation::NK_PlanMutation_Shape_Tiled_Gable},
						{"forme_poly_sans_ouverture", NkPlanMutation::NK_PlanMutation_Shape_Poly_Without_Opening},
						{"forme_sphere_aplatie", NkPlanMutation::NK_PlanMutation_Shape_Flattened_Sphere},
						{"forme_voute_sans_tympan", NkPlanMutation::NK_PlanMutation_Shape_Vault_Without_Tympanum},
						{"forme_voute_aplatie", NkPlanMutation::NK_PlanMutation_Shape_Flattened_Vault},
						{"forme_garde_corps_absent", NkPlanMutation::NK_PlanMutation_Shape_Railing_Missing},
						{"forme_acrotere_absent", NkPlanMutation::NK_PlanMutation_Shape_Parapet_Missing},
						{"forme_trait_coupe_absent", NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Missing},
						{"forme_masse_absente", NkPlanMutation::NK_PlanMutation_Shape_Site_Plan_Missing},
						{"forme_trait_coupe_demi", NkPlanMutation::NK_PlanMutation_Shape_Section_Line_Half},
						{"forme_garde_corps_sur_axe", NkPlanMutation::NK_PlanMutation_Shape_Railing_On_Axis},
						{"forme_acrotere_ligne_ignoree", NkPlanMutation::NK_PlanMutation_Shape_Parapet_Line_Ignored},
						{"forme_recul_englobant", NkPlanMutation::NK_PlanMutation_Shape_Setback_Bounding},
						{"forme_rue_cote_ignore", NkPlanMutation::NK_PlanMutation_Shape_Street_Side_Ignored},
						{"forme_emprise_axe", NkPlanMutation::NK_PlanMutation_Shape_Footprint_Axis},
						{"trou_boite_unique", NkPlanMutation::NK_PlanMutation_Hole_Single_Box}, // (24/12)
						{"hauteur_mur_ignoree", NkPlanMutation::NK_PlanMutation_Wall_Height_Ignored},
					};
					for (const Name &x : kShapes)
						if (Equal(v, x.text))
							m = x.value;
				}
				read = 1;
			}
			return m;
		}

		NkString NkPlanNumberText(nk_int64 v) {
			const bool neg = v < 0;
			const nk_uint64 a = neg ? static_cast<nk_uint64>(-(v + 1)) + 1u : static_cast<nk_uint64>(v);
			const nk_uint64 ent = a / static_cast<nk_uint64>(NK_PLAN_UNITS_PER_METER);
			nk_uint64 frac = a % static_cast<nk_uint64>(NK_PLAN_UNITS_PER_METER);
			NkString s;
			if (neg)
				s.Append('-');
			s.Append(Integer(static_cast<nk_int64>(ent)));
			if (frac) {
				char f[4];
				for (int i = 3; i >= 0; --i) {
					f[i] = static_cast<char>('0' + static_cast<int>(frac % 10u));
					frac /= 10u;
				}
				int end = 3;
				while (end > 0 && f[end] == '0')
					--end;
				s.Append('.');
				s.Append(f, static_cast<nk_size>(end + 1));
			}
			return s;
		}

		bool NkPlanParseNumber(const char *text, nk_int64 &output) {
			if (!text)
				return false;
			const char *p = text;
			bool neg = false;
			if (*p == '-') {
				neg = true;
				++p;
			}
			nk_int64 ent = 0;
			int digits = 0;
			while (*p >= '0' && *p <= '9') {
				if (++digits > 12) // un million de kilomètres : au-delà, ce n'est pas un plan
					return false;
				ent = ent * 10 + (*p - '0');
				++p;
			}
			if (digits == 0)
				return false;
			nk_int64 frac = 0;
			int dec = 0;
			if (*p == '.') {
				++p;
				while (*p >= '0' && *p <= '9') {
					if (++dec > 4)
						return false;
					frac = frac * 10 + (*p - '0');
					++p;
				}
				if (dec == 0)
					return false;
			}
			if (*p != '\0')
				return false;
			for (int k = dec; k < 4; ++k)
				frac *= 10;
			const nk_int64 v = ent * NK_PLAN_UNITS_PER_METER + frac;
			output = neg ? -v : v;
			return true;
		}

		nk_int32 NkPlanRoomIndex(const NkPlanLevel &n, const NkString &id) {
			for (nk_size i = 0; i < n.rooms.Size(); ++i)
				if (n.rooms[i].id == id)
					return static_cast<nk_int32>(i);
			return -1;
		}

		nk_int32 NkPlanShapeIndex(const NkPlanLevel &n, const NkString &id) {
			for (nk_size i = 0; i < n.shapes.Size(); ++i)
				if (n.shapes[i].id == id)
					return static_cast<nk_int32>(i);
			return -1;
		}

		bool NkPlanRule(const NkPlanDocument &doc, const char *key, nk_int64 &output) {
			for (nk_size i = 0; i < doc.rules.Size(); ++i)
				if (doc.rules[i].key == key && doc.rules[i].numbers.Size() > 0) {
					output = doc.rules[i].numbers[0];
					return true;
				}
			return false;
		}

		// =============================================================================
		// Lecture
		// =============================================================================
		bool NkPlanRead(const char *text, nk_size length, NkPlanDocument &doc, NkPlanError &err) {
			doc = NkPlanDocument();
			err = NkPlanError();
			const bool lax = NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Lax_Reader;
			nk_size pos = 0;
			if (length >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
				static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
				pos = 3; // la marque d'ordre des octets UTF-8 d'un éditeur Windows
			nk_int32 number = 0;
			bool header = false;
			nk_int32 bldg = -1, level = -1; // le bâtiment et le niveau en cours (indices)
			NkVector<Token> t;
			while (pos < length) {
				nk_size end = pos;
				while (end < length && text[end] != '\n')
					++end;
				nk_size n = end - pos;
				if (n > 0 && text[pos + n - 1] == '\r')
					--n;
				const char *l = text + pos;
				pos = end + 1;
				++number;
				nk_size head = 0; // les espaces de tête (l'indentation de l'écrivain)
				while (head < n && IsSpace(l[head]))
					++head;
				if (head == n || l[head] == '#')
					continue;
				NkString sentence;
				if (!Split(l, n, t, sentence)) {
					err.line = number;
					err.message = Line(number) + sentence;
					return false;
				}
				Cursor c{t, 1, number, err};
				if (t[0].cites)
					return c.Failure(NkString("une ligne commence par un mot-clé, pas par un texte entre guillemets"));
				const NkString &word = t[0].text;
				if (!header) {
					if (!(word == "nkplan"))
						return c.Failure("l'en-tête « nkplan 1 » manque : ce n'est pas un fichier de plan");
					nk_int64 v = 0;
					if (c.Finished() || t[1].cites || !NkPlanParseNumber(t[1].text.CStr(), v))
						return c.Failure("l'en-tête doit donner la version du format (« nkplan 1 »)");
					// Première version : seule la 1 était lue (« ce lecteur lit la version 1 ») ; puis la 1 et la 2
					// (avant la version 3 : « v != NK_PLAN_UNITS_PER_METER && v != NK_PLAN_VERSION *
					// NK_PLAN_UNITS_PER_METER »)
					if (v % NK_PLAN_UNITS_PER_METER != 0 || v < NK_PLAN_UNITS_PER_METER ||
						v > static_cast<nk_int64>(NK_PLAN_VERSION) * NK_PLAN_UNITS_PER_METER)
						return c.Failure(NkString("version « ") + t[1].text +
										 " » inconnue (ce lecteur lit les versions 1, 2, 3 et 4)");
					doc.version = static_cast<nk_int32>(v / NK_PLAN_UNITS_PER_METER);
					c.i = 2;
					if (!c.End())
						return false;
					header = true;
					continue;
				}
				if (word == "titre" || word == "etat" || word == "date") {
					NkString &dst = word == "titre" ? doc.title : (word == "etat" ? doc.status : doc.date);
					if (!c.Text(dst, word.CStr()) || !c.End())
						return false;
				} else if (word == "terrain") {
					NkPlanTerrain &tr = doc.terrain;
					if (!c.Word("largeur") || !c.Number(tr.width, "la largeur") || !c.Word("profondeur") ||
						!c.Number(tr.depth, "la profondeur") || !c.Word("rue") || !c.Number(tr.street, "la rue") ||
						!c.Word("nord") || !c.Number(tr.north, "le nord"))
						return false;
					if (tr.width <= 0 || tr.depth <= 0)
						return c.Failure("le terrain doit avoir une largeur et une profondeur positives");
					// (FORMES-3, version 3) le côté de la rue, et le segment de la limite qu'elle longe
					if (c.Si("cote_rue")) {
						if (doc.version < 3)
							return c.Failure("« cote_rue » demande la version 3 du format (« nkplan 3 » en tête)");
						if (!c.Ident(tr.streetSide, "le côté de la rue"))
							return false;
						if (!(tr.streetSide == "sud") && !(tr.streetSide == "nord") && !(tr.streetSide == "est") &&
							!(tr.streetSide == "ouest"))
							return c.Failure(
								NkString("le côté de la rue est « sud », « nord », « est » ou « ouest », pas « ") +
								tr.streetSide + " »");
						if (c.Si("de")) {
							if (!c.Number(tr.streetFrom, "le début de la rue") || !c.Word("a") ||
								!c.Number(tr.streetTo, "la fin de la rue"))
								return false;
							const nk_int64 lim =
								tr.streetSide == "sud" || tr.streetSide == "nord" ? tr.width : tr.depth;
							if (tr.streetFrom < 0 || tr.streetTo <= tr.streetFrom || tr.streetTo > lim)
								return c.Failure(
									"le segment de la rue doit aller de 0 à la longueur de sa limite, dans l'ordre");
							tr.hasStreetSegment = true;
						}
					}
					if (!c.End())
						return false;
					doc.hasTerrain = true;
				} else if (word == "murs") {
					if (!c.Word("ext") || !c.Number(doc.exteriorWall, "l'épaisseur des murs") || !c.Word("int") ||
						!c.Number(doc.interiorWall, "l'épaisseur des cloisons") || !c.End())
						return false;
					if (doc.exteriorWall <= 0 || doc.interiorWall <= 0)
						return c.Failure("les épaisseurs des murs et des cloisons doivent être positives");
				} else if (word == "acrotere") {
					// (FORMES-3, version 3) la hauteur des acrotères des toits plats ; 0 : aucun
					if (doc.version < 3)
						return c.Failure("« acrotere » demande la version 3 du format (« nkplan 3 » en tête)");
					if (doc.hasParapet)
						return c.Failure("« acrotere » est écrit deux fois");
					if (!c.Number(doc.parapetHeight, "la hauteur des acrotères") || !c.End())
						return false;
					if (doc.parapetHeight < 0)
						return c.Failure("la hauteur des acrotères ne peut pas être négative");
					doc.hasParapet = true;
				} else if (word == "ouverts") {
					if (doc.hasOpenTypes)
						return c.Failure("« ouverts » est écrit deux fois");
					while (!c.Finished()) {
						NkString ty;
						if (!c.Ident(ty, "un type ouvert"))
							return false;
						for (nk_size i = 0; i < doc.openTypes.Size(); ++i)
							if (doc.openTypes[i] == ty)
								return c.Failure(NkString("le type « ") + ty +
												 " » est cité deux fois dans « ouverts »");
						doc.openTypes.PushBack(ty);
					}
					if (doc.openTypes.Empty())
						return c.Missing("au moins un type de pièce");
					doc.hasOpenTypes = true;
				} else if (word == "besoin" || word == "regle") {
					NkPlanValue v;
					if (!c.Ident(v.key, word == "besoin" ? "le besoin" : "la règle"))
						return false;
					while (!c.Finished()) {
						nk_int64 x = 0;
						if (!c.Number(x, v.key.CStr()))
							return false;
						v.numbers.PushBack(x);
					}
					if (v.numbers.Empty())
						return c.Failure(NkString("« ") + v.key + " » n'a pas de valeur");
					NkVector<NkPlanValue> &list = word == "besoin" ? doc.needs : doc.rules;
					for (nk_size i = 0; i < list.Size(); ++i)
						if (list[i].key == v.key)
							return c.Failure(NkString("« ") + v.key + " » est écrit deux fois");
					list.PushBack(v);
				} else if (word == "batiment") {
					if (level >= 0 &&
						!CheckLevel(doc.buildings[static_cast<nk_size>(bldg)].levels[static_cast<nk_size>(level)],
									doc.exteriorWall, err))
						return false;
					NkPlanBuilding b;
					if (!c.Ident(b.id, "le bâtiment") || !c.Text(b.name, "le nom du bâtiment"))
						return false;
					if (c.Si("emprise")) {
						if (!c.Rect(b.footprint, "l'emprise"))
							return false;
						b.hasFootprint = true;
					}
					if (!c.End())
						return false;
					for (nk_size i = 0; i < doc.buildings.Size(); ++i)
						if (doc.buildings[i].id == b.id)
							return c.Failure(NkString("le bâtiment « ") + b.id + " » existe déjà");
					doc.buildings.PushBack(b);
					bldg = static_cast<nk_int32>(doc.buildings.Size()) - 1;
					level = -1;
				} else if (word == "niveau") {
					if (bldg < 0)
						return c.Failure("« niveau » hors d'un bâtiment (écrire « batiment » avant)");
					NkPlanBuilding &b = doc.buildings[static_cast<nk_size>(bldg)];
					if (level >= 0 && !CheckLevel(b.levels[static_cast<nk_size>(level)], doc.exteriorWall, err))
						return false;
					NkPlanLevel nv;
					if (!c.Ident(nv.id, "le niveau") || !c.Text(nv.name, "le nom du niveau") || !c.Word("court") ||
						!c.Text(nv.shortName, "le nom court") || !c.Word("z") || !c.Number(nv.z, "l'altitude") ||
						!c.Word("h") || !c.Number(nv.h, "la hauteur d'étage") || !c.End())
						return false;
					if (nv.h <= 0)
						return c.Failure("la hauteur d'étage doit être positive");
					for (nk_size i = 0; i < b.levels.Size(); ++i)
						if (b.levels[i].id == nv.id)
							return c.Failure(NkString("le niveau « ") + nv.id + " » existe déjà dans « " + b.id + " »");
					b.levels.PushBack(nv);
					level = static_cast<nk_int32>(b.levels.Size()) - 1;
				} else if (word == "piece" || word == "sans_mur" || word == "muret" || word == "plein" ||
						   word == "porte" || word == "fenetre" || word == "cote" || word == "forme" ||
						   word == "ouverture" || word == "hauteur_mur") {
					if (level < 0)
						return c.Failure(NkString("« ") + word + " » hors d'un niveau (écrire « niveau » avant)");
					NkPlanLevel &nv = doc.buildings[static_cast<nk_size>(bldg)].levels[static_cast<nk_size>(level)];
					if ((word == "forme" || word == "ouverture") && doc.version < 3)
						return c.Failure(NkString("« ") + word +
										 " » demande la version 3 du format (« nkplan 3 » en tête)");
					if (word == "forme") {
						NkPlanShape fo;
						fo.line = number;
						if (!ReadShape(c, nv, fo))
							return false;
						nv.shapes.PushBack(fo);
					} else if (word == "ouverture") {
						NkPlanCurvedOpening oc;
						oc.line = number;
						if (!ReadCurvedOpening(c, oc))
							return false;
						nv.curvedOpenings.PushBack(oc);
					} else if (word == "piece") {
						NkPlanRoom q;
						q.line = number;
						if (!c.Ident(q.id, "la pièce") || !c.Ident(q.type, "le type de pièce") ||
							!c.Text(q.name, "le nom de la pièce"))
							return false;
						if (q.id == "dehors")
							return c.Failure("« dehors » est réservé à l'extérieur : ce n'est pas un nom de pièce");
						while (c.Si("rect")) {
							NkPlanRect r;
							if (!c.Rect(r, "le rectangle"))
								return false;
							q.rects.PushBack(r);
						}
						if (q.rects.Empty())
							return c.Failure(NkString("la pièce « ") + q.id +
											 " » n'a aucun rectangle (« rect x0 y0 x1 y1 »)");
						while (!c.Finished()) {
							if (c.Si("etiquette")) {
								if (!c.Number(q.label.x, "l'étiquette") || !c.Number(q.label.y, "l'étiquette"))
									return false;
								q.hasLabel = true;
							} else if (c.Si("chambre")) {
								if (!c.Ident(q.bedroom, "la chambre"))
									return false;
							} else if (c.Si("wc")) {
								q.wc = true;
							} else if (c.Si("courbe")) {
								if (!c.Ident(q.curve, "la courbe"))
									return false;
							} else if (c.Si("logement")) {
								if (!c.Ident(q.dwelling, "le logement"))
									return false;
							} else if (c.Si("matiere")) {
								if (!c.Ident(q.material, "la matière"))
									return false;
							} else if (c.Si("muet")) {
								q.nameHidden = true;
							} else if (doc.version >= 2 && c.Si("monte")) {
								if (c.Finished())
									return c.Failure(
										NkString("le sens de montée manque après « monte » (+x, -x, +y ou -y)"));
								const NkString s = t[c.i].text;
								if (!(s == "+x" || s == "-x" || s == "+y" || s == "-y"))
									return c.Failure(NkString("sens de montée « ") + s +
													 " » inconnu (+x, -x, +y ou -y)");
								q.riseDirection = s;
								++c.i;
							} else if (doc.version < 2 && !c.Finished() && t[c.i].text == "monte") {
								return c.Failure(
									NkString("« monte » demande la version 2 du format (« nkplan 2 » en tête)"));
							} else if (lax) {
								++c.i;
							} else
								return c.Failure(NkString("mot inconnu « ") + t[c.i].text + " » dans la pièce « " +
												 q.id + " »");
						}
						if (NkPlanRoomIndex(nv, q.id) >= 0)
							return c.Failure(NkString("la pièce « ") + q.id + " » existe déjà dans le niveau « " +
											 nv.id + " »");
						nv.rooms.PushBack(q);
					} else if (word == "sans_mur" || word == "muret") {
						NkPlanPair p;
						p.line = number;
						if (!c.Ident(p.a, "la première pièce") || !c.Ident(p.b, "la seconde pièce") || !c.End())
							return false;
						(word == "muret" ? nv.lowWalls : nv.noWallPairs).PushBack(p);
					} else if (word == "hauteur_mur") {
						if (doc.version < 4)
							return c.Failure("« hauteur_mur » demande la version 4 du format (« nkplan 4 » en tête)");
						NkPlanWallHeight m;
						m.line = number;
						if (!c.Direction(m.orientation) || !c.Number(m.pos, "la position") ||
							!c.Number(m.de, "le début") || !c.Number(m.a, "la fin") || !c.Number(m.h, "la hauteur") ||
							!c.End())
							return false;
						if (m.a <= m.de || m.h <= 0)
							return c.Failure("« hauteur_mur » : une étendue et une hauteur positives");
						nv.wallHeights.PushBack(m);
					} else if (word == "plein") {
						NkPlanSolidWall p;
						p.line = number;
						if (!c.Ident(p.room, "la pièce") || !c.Direction(p.orientation) ||
							!c.Number(p.pos, "la position") || !c.End())
							return false;
						nv.solidWalls.PushBack(p);
					} else if (word == "porte") {
						NkPlanDoor d;
						d.line = number;
						if (!c.Ident(d.type, "le type de porte") || !c.Word("entre") ||
							!c.Ident(d.a, "la première pièce") || !c.Ident(d.b, "la seconde pièce") || !c.Word("mur") ||
							!c.Direction(d.orientation) || !c.Word("pos") || !c.Number(d.pos, "la position") ||
							!c.Word("centre") || !c.Number(d.center, "le centre") || !c.Word("largeur") ||
							!c.Number(d.width, "la largeur"))
							return false;
						if (d.width <= 0)
							return c.Failure("la largeur d'une porte doit être positive");
						while (!c.Finished()) {
							if (c.Si("vers")) {
								if (!c.Ident(d.toward, "le sens d'ouverture"))
									return false;
							} else if (c.Si("charniere")) {
								if (!c.Ident(d.hinge, "la charnière"))
									return false;
								if (!(d.hinge == "min") && !(d.hinge == "max"))
									return c.Failure(NkString("la charnière est « min » ou « max », pas « ") + d.hinge +
													 " »");
							} else if (c.Si("nom")) {
								if (!c.Text(d.name, "le nom de la porte"))
									return false;
							} else if (c.Si("cle")) {
								d.locked = true;
							} else if (c.Si("public")) {
								d.publicAccess = true;
							} else if (lax) {
								++c.i;
							} else
								return c.Failure(NkString("mot inconnu « ") + t[c.i].text + " » dans une porte");
						}
						nv.doors.PushBack(d);
					} else if (word == "fenetre") {
						NkPlanWindow f;
						f.line = number;
						if (!c.Ident(f.room, "la pièce") || !c.Word("mur") || !c.Direction(f.orientation) ||
							!c.Word("pos") || !c.Number(f.pos, "la position") || !c.Word("centre") ||
							!c.Number(f.center, "le centre") || !c.Word("largeur") ||
							!c.Number(f.width, "la largeur") || !c.Word("allege") || !c.Number(f.sill, "l'allège") ||
							!c.Word("hauteur") || !c.Number(f.height, "la hauteur"))
							return false;
						if (f.width <= 0 || f.height <= 0)
							return c.Failure("une fenêtre doit avoir une largeur et une hauteur positives");
						while (!c.Finished()) {
							if (c.Si("vers")) {
								if (!c.Ident(f.toward, "ce sur quoi elle donne"))
									return false;
							} else if (c.Si("nom")) {
								if (!c.Text(f.name, "le nom de la fenêtre"))
									return false;
							} else if (lax) {
								++c.i;
							} else
								return c.Failure(NkString("mot inconnu « ") + t[c.i].text + " » dans une fenêtre");
						}
						nv.windows.PushBack(f);
					} else { // cote
						NkPlanDimension k;
						if (!c.Number(k.a.x, "la cote") || !c.Number(k.a.y, "la cote") || !c.Number(k.b.x, "la cote") ||
							!c.Number(k.b.y, "la cote") || !c.Word("decalage") || !c.Number(k.offset, "le décalage"))
							return false;
						if (!c.Finished() && !c.Text(k.text, "le texte de la cote"))
							return false;
						if (!c.End())
							return false;
						nv.dimensions.PushBack(k);
					}
				} else if (lax) {
					continue; // contre-épreuve : un mot inconnu passe en silence
				} else
					return c.Failure(NkString("mot inconnu « ") + word +
									 " » (attendus : titre, etat, date, terrain, murs, ouverts, besoin, "
									 "regle, batiment, niveau, piece, sans_mur, muret, plein, porte, fenetre, cote, "
									 "forme, ouverture)");
			}
			if (!header) {
				err.line = 0;
				err.message = "le fichier est vide : l'en-tête « nkplan 1 » manque";
				return false;
			}
			if (level >= 0 && !CheckLevel(doc.buildings[static_cast<nk_size>(bldg)].levels[static_cast<nk_size>(level)],
										  doc.exteriorWall, err))
				return false;
			return true;
		}

		// =============================================================================
		// Écriture (la forme canonique)
		// =============================================================================
		NkString NkPlanWrite(const NkPlanDocument &doc) {
			const bool forgetsDirection =
				NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Writer_Forgets_Direction;
			NkString o;
			o.Append("nkplan ");
			// la version du document, sauf si une pièce porte « monte » (version 2) ; première version :
			// NK_PLAN_VERSION
			nk_int32 version = doc.version >= 1 && doc.version <= NK_PLAN_VERSION ? doc.version : NK_PLAN_VERSION;
			// (version 3) une forme ou une ouverture courbe fait passer à 3 ; « monte » ne fait plus redescendre une 3
			// à 2 (avant : « version = 2 » sans condition, quand il n'y avait que deux versions)
			for (nk_size b = 0; b < doc.buildings.Size(); ++b)
				for (nk_size k = 0; k < doc.buildings[b].levels.Size(); ++k) {
					const NkPlanLevel &nv = doc.buildings[b].levels[k];
					for (nk_size i = 0; i < nv.rooms.Size(); ++i)
						if (!nv.rooms[i].riseDirection.Empty() && version < 2)
							version = 2;
					if ((!nv.shapes.Empty() || !nv.curvedOpenings.Empty()) && version < 3)
						version = 3;
					if (!nv.wallHeights.Empty())
						version = 4;
				}
			o.Append(Integer(version));
			o.Append('\n');
			if (!doc.title.Empty()) {
				o.Append("titre ");
				Escape(o, doc.title);
				o.Append('\n');
			}
			if (!doc.status.Empty()) {
				o.Append("etat ");
				Escape(o, doc.status);
				o.Append('\n');
			}
			if (!doc.date.Empty()) {
				o.Append("date ");
				Escape(o, doc.date);
				o.Append('\n');
			}
			if (doc.hasTerrain) {
				const NkPlanTerrain &t = doc.terrain;
				o += NkString("terrain largeur ") + N(t.width) + " profondeur " + N(t.depth) + " rue " + N(t.street) +
					 " nord " + N(t.north);
				// (FORMES-3) le côté de la rue et son segment, seulement s'ils ont été lus (les plans d'avant restent
				// égaux)
				if (!t.streetSide.Empty())
					o += NkString(" cote_rue ") + t.streetSide;
				if (t.hasStreetSegment)
					o += NkString(" de ") + N(t.streetFrom) + " a " + N(t.streetTo);
				o.Append('\n');
			}
			o += NkString("murs ext ") + N(doc.exteriorWall) + " int " + N(doc.interiorWall) + "\n";
			if (doc.hasParapet)
				o += NkString("acrotere ") + N(doc.parapetHeight) + "\n";
			if (doc.hasOpenTypes) {
				o.Append("ouverts");
				for (nk_size i = 0; i < doc.openTypes.Size(); ++i)
					o += NkString(" ") + doc.openTypes[i];
				o.Append('\n');
			}
			for (int list = 0; list < 2; ++list) {
				const NkVector<NkPlanValue> &L = list == 0 ? doc.needs : doc.rules;
				for (nk_size i = 0; i < L.Size(); ++i) {
					o += NkString(list == 0 ? "besoin " : "regle ") + L[i].key;
					for (nk_size k = 0; k < L[i].numbers.Size(); ++k)
						o += NkString(" ") + N(L[i].numbers[k]);
					o.Append('\n');
				}
			}
			for (nk_size ib = 0; ib < doc.buildings.Size(); ++ib) {
				const NkPlanBuilding &b = doc.buildings[ib];
				o += NkString("batiment ") + b.id + " ";
				Escape(o, b.name);
				if (b.hasFootprint)
					o += NkString(" emprise ") + N(b.footprint.x0) + " " + N(b.footprint.y0) + " " + N(b.footprint.x1) +
						 " " + N(b.footprint.y1);
				o.Append('\n');
				for (nk_size in = 0; in < b.levels.Size(); ++in) {
					const NkPlanLevel &n = b.levels[in];
					o += NkString("  niveau ") + n.id + " ";
					Escape(o, n.name);
					o.Append(" court ");
					Escape(o, n.shortName);
					o += NkString(" z ") + N(n.z) + " h " + N(n.h) + "\n";
					for (nk_size i = 0; i < n.rooms.Size(); ++i) {
						const NkPlanRoom &q = n.rooms[i];
						o += NkString("    piece ") + q.id + " " + q.type + " ";
						Escape(o, q.name);
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &r = q.rects[k];
							o += NkString(" rect ") + N(r.x0) + " " + N(r.y0) + " " + N(r.x1) + " " + N(r.y1);
						}
						if (q.hasLabel)
							o += NkString(" etiquette ") + N(q.label.x) + " " + N(q.label.y);
						if (!q.bedroom.Empty())
							o += NkString(" chambre ") + q.bedroom;
						if (q.wc)
							o.Append(" wc");
						if (!q.curve.Empty())
							o += NkString(" courbe ") + q.curve;
						if (!q.dwelling.Empty())
							o += NkString(" logement ") + q.dwelling;
						if (!q.material.Empty())
							o += NkString(" matiere ") + q.material;
						if (q.nameHidden)
							o.Append(" muet");
						if (!q.riseDirection.Empty())
							o += NkString(" monte ") + q.riseDirection;
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.noWallPairs.Size(); ++i)
						o += NkString("    sans_mur ") + n.noWallPairs[i].a + " " + n.noWallPairs[i].b + "\n";
					for (nk_size i = 0; i < n.lowWalls.Size(); ++i)
						o += NkString("    muret ") + n.lowWalls[i].a + " " + n.lowWalls[i].b + "\n";
					for (nk_size i = 0; i < n.solidWalls.Size(); ++i)
						o += NkString("    plein ") + n.solidWalls[i].room + " " +
							 DirectionText(n.solidWalls[i].orientation) + " " + N(n.solidWalls[i].pos) + "\n";
					for (nk_size i = 0; i < n.wallHeights.Size(); ++i) {
						const NkPlanWallHeight &m = n.wallHeights[i];
						o += NkString("    hauteur_mur ") + DirectionText(m.orientation) + " " + N(m.pos) + " " +
							 N(m.de) + " " + N(m.a) + " " + N(m.h) + "\n";
					}
					for (nk_size i = 0; i < n.doors.Size(); ++i) {
						const NkPlanDoor &d = n.doors[i];
						o += NkString("    porte ") + d.type + " entre " + d.a + " " + d.b + " mur " +
							 DirectionText(d.orientation) + " pos " + N(d.pos) + " centre " + N(d.center) +
							 " largeur " + N(d.width);
						if (!d.toward.Empty() && !forgetsDirection)
							o += NkString(" vers ") + d.toward;
						if (!d.hinge.Empty())
							o += NkString(" charniere ") + d.hinge;
						if (!d.name.Empty()) {
							o.Append(" nom ");
							Escape(o, d.name);
						}
						if (d.locked)
							o.Append(" cle");
						if (d.publicAccess)
							o.Append(" public");
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.windows.Size(); ++i) {
						const NkPlanWindow &f = n.windows[i];
						o += NkString("    fenetre ") + f.room + " mur " + DirectionText(f.orientation) + " pos " +
							 N(f.pos) + " centre " + N(f.center) + " largeur " + N(f.width) + " allege " + N(f.sill) +
							 " hauteur " + N(f.height);
						if (!f.toward.Empty())
							o += NkString(" vers ") + f.toward;
						if (!f.name.Empty()) {
							o.Append(" nom ");
							Escape(o, f.name);
						}
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.dimensions.Size(); ++i) {
						const NkPlanDimension &k = n.dimensions[i];
						o += NkString("    cote ") + N(k.a.x) + " " + N(k.a.y) + " " + N(k.b.x) + " " + N(k.b.y) +
							 " decalage " + N(k.offset);
						if (!k.text.Empty()) {
							o.Append(' ');
							Escape(o, k.text);
						}
						o.Append('\n');
					}
					// (version 3) les formes, puis les ouvertures dans les murs courbes
					const bool forgetsEp =
						NkPlanActiveMutation() == NkPlanMutation::NK_PlanMutation_Shape_Writer_Forgets;
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &f = n.shapes[i];
						o += NkString("    forme ") + f.id + " ";
						switch (f.kind) {
							case NkPlanShapeKind::NK_PlanShapeKind_Round_Hall:
							case NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall:
								o += NkString("salle ") + f.type + " ";
								Escape(o, f.name);
								if (f.kind ==
									NkPlanShapeKind::NK_PlanShapeKind_Round_Hall) // (FORMES-2) « sphere » ou « cercle »
									o += NkString(f.sphere ? " sphere " : " cercle ") + N(f.cx) + " " + N(f.cy) + " " +
										 N(f.r);
								else {
									o.Append(" poly");
									for (nk_size k = 0; k < f.points.Size(); ++k)
										o += NkString(" ") + N(f.points[k].x) + " " + N(f.points[k].y);
								}
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Arc_Wall:
								o += NkString("mur arc ") + N(f.cx) + " " + N(f.cy) + " " + N(f.r) + " " + N(f.a0) +
									 " " + N(f.a1);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Column:
							case NkPlanShapeKind::NK_PlanShapeKind_Dome:
								o += NkString(f.kind == NkPlanShapeKind::NK_PlanShapeKind_Column ? "colonne "
																								 : "coupole ") +
									 N(f.cx) + " " + N(f.cy) + " " + N(f.r);
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof:
							case NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof:
								o += NkString(f.kind == NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof
												  ? "toit deux_pans "
												  : "toit quatre_pans ") +
									 N(f.rect.x0) + " " + N(f.rect.y0) + " " + N(f.rect.x1) + " " + N(f.rect.y1) +
									 " pente " + N(f.pitch);
								if (f.kind == NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof)
									o += f.ridge == NkPlanOrientation::NK_PlanOrientation_H ? " faitage x"
																							: " faitage y";
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof: // (FORMES-2)
								o += NkString("toit voute ") + N(f.rect.x0) + " " + N(f.rect.y0) + " " + N(f.rect.x1) +
									 " " + N(f.rect.y1) +
									 (f.ridge == NkPlanOrientation::NK_PlanOrientation_H ? " faitage x" : " faitage y");
								break;
							case NkPlanShapeKind::NK_PlanShapeKind_Spiral_Stair:
								o += NkString("escalier tournant ") + N(f.cx) + " " + N(f.cy) + " " + N(f.r) + " " +
									 N(f.r2) + " depart " + N(f.a0) + " tour " + N(f.a1) + " marches " +
									 Integer(f.steps);
								break;
						}
						if (f.thickness > 0 && !forgetsEp)
							o += NkString(" ep ") + N(f.thickness);
						if (f.height > 0)
							o += NkString(" h ") + N(f.height);
						if (f.overhang > 0)
							o += NkString(" debord ") + N(f.overhang);
						if (!f.dwelling.Empty())
							o += NkString(" logement ") + f.dwelling;
						if (!f.material.Empty())
							o += NkString(" matiere ") + f.material;
						if (f.nameHidden)
							o.Append(" muet");
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
						const NkPlanCurvedOpening &q = n.curvedOpenings[i];
						// (FORMES-2) une salle polygonale : « cote k centre c » à la place de « angle a »
						o += NkString("    ouverture ") + (q.door ? NkString("porte ") + q.type : NkString("fenetre")) +
							 " sur " + q.shape +
							 (q.side > 0
								  ? NkString(" cote ") + N(static_cast<nk_int64>(q.side) * NK_PLAN_UNITS_PER_METER) +
										" centre " + N(q.center)
								  : NkString(" angle ") + N(q.angle)) +
							 " largeur " + N(q.width);
						if (!q.door)
							o += NkString(" allege ") + N(q.sill) + " hauteur " + N(q.height);
						else if (q.height > 0)
							o += NkString(" hauteur ") + N(q.height);
						if (!q.toward.Empty())
							o += NkString(" vers ") + q.toward;
						if (!q.name.Empty()) {
							o.Append(" nom ");
							Escape(o, q.name);
						}
						o.Append('\n');
					}
				}
			}
			return o;
		}

		bool NkPlanReadFile(const char *path, NkPlanDocument &doc, NkPlanError &err) {
			if (!NkFile::Exists(path)) {
				err.line = 0;
				err.message = NkString("le fichier « ") + path + " » n'existe pas";
				return false;
			}
			const NkVector<nk_uint8> o = NkFile::ReadAllBytes(path);
			return NkPlanRead(reinterpret_cast<const char *>(o.Data()), o.Size(), doc, err);
		}

		bool NkPlanWriteFile(const char *path, const NkPlanDocument &doc) {
			const NkString s = NkPlanWrite(doc);
			NkVector<nk_uint8> o;
			o.Resize(s.Length());
			const char *p = s.CStr();
			for (nk_size i = 0; i < s.Length(); ++i)
				o[i] = static_cast<nk_uint8>(p[i]);
			return NkFile::WriteAllBytes(path, o);
		}

		// =============================================================================
		// Égalité (tout ce qui s'écrit)
		// =============================================================================
		namespace {
			bool RectEqual(const NkPlanRect &a, const NkPlanRect &b) {
				return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1;
			}

			bool EqualValues(const NkVector<NkPlanValue> &a, const NkVector<NkPlanValue> &b) {
				if (a.Size() != b.Size())
					return false;
				for (nk_size i = 0; i < a.Size(); ++i) {
					if (!(a[i].key == b[i].key) || a[i].numbers.Size() != b[i].numbers.Size())
						return false;
					for (nk_size k = 0; k < a[i].numbers.Size(); ++k)
						if (a[i].numbers[k] != b[i].numbers[k])
							return false;
				}
				return true;
			}

			bool EqualRooms(const NkPlanRoom &a, const NkPlanRoom &b) {
				if (!(a.id == b.id) || !(a.type == b.type) || !(a.name == b.name) || a.rects.Size() != b.rects.Size() ||
					a.hasLabel != b.hasLabel || !(a.bedroom == b.bedroom) || a.wc != b.wc || !(a.curve == b.curve) ||
					!(a.dwelling == b.dwelling) || !(a.material == b.material) || a.nameHidden != b.nameHidden ||
					!(a.riseDirection == b.riseDirection))
					return false;
				if (a.hasLabel && (a.label.x != b.label.x || a.label.y != b.label.y))
					return false;
				for (nk_size k = 0; k < a.rects.Size(); ++k)
					if (!RectEqual(a.rects[k], b.rects[k]))
						return false;
				return true;
			}

			bool EqualDoors(const NkPlanDoor &a, const NkPlanDoor &b) {
				return a.type == b.type && a.a == b.a && a.b == b.b && a.orientation == b.orientation &&
					   a.pos == b.pos && a.center == b.center && a.width == b.width && a.toward == b.toward &&
					   a.hinge == b.hinge && a.name == b.name && a.locked == b.locked &&
					   a.publicAccess == b.publicAccess;
			}

			bool EqualWindows(const NkPlanWindow &a, const NkPlanWindow &b) {
				return a.room == b.room && a.orientation == b.orientation && a.pos == b.pos && a.center == b.center &&
					   a.width == b.width && a.sill == b.sill && a.height == b.height && a.toward == b.toward &&
					   a.name == b.name;
			}
		} // namespace

		bool NkPlanEqual(const NkPlanDocument &a, const NkPlanDocument &b, NkString &where) {
			where = NkString();
			if (!(a.title == b.title) || !(a.status == b.status) || !(a.date == b.date)) {
				where = "titre, état ou date";
				return false;
			}
			if (a.hasTerrain != b.hasTerrain || a.terrain.width != b.terrain.width ||
				a.terrain.depth != b.terrain.depth || a.terrain.street != b.terrain.street ||
				a.terrain.north != b.terrain.north || !(a.terrain.streetSide == b.terrain.streetSide) ||
				a.terrain.hasStreetSegment != b.terrain.hasStreetSegment ||
				a.terrain.streetFrom != b.terrain.streetFrom || a.terrain.streetTo != b.terrain.streetTo) {
				where = "terrain";
				return false;
			}
			if (a.hasParapet != b.hasParapet || a.parapetHeight != b.parapetHeight) {
				where = "acrotere";
				return false;
			}
			if (a.exteriorWall != b.exteriorWall || a.interiorWall != b.interiorWall) {
				where = "épaisseurs des murs";
				return false;
			}
			bool openEqual = a.hasOpenTypes == b.hasOpenTypes && a.openTypes.Size() == b.openTypes.Size();
			for (nk_size i = 0; openEqual && i < a.openTypes.Size(); ++i)
				openEqual = a.openTypes[i] == b.openTypes[i];
			if (!openEqual) {
				where = "types ouverts";
				return false;
			}
			if (!EqualValues(a.needs, b.needs)) {
				where = "programme (besoins)";
				return false;
			}
			if (!EqualValues(a.rules, b.rules)) {
				where = "règles";
				return false;
			}
			if (a.buildings.Size() != b.buildings.Size()) {
				where = "nombre de bâtiments";
				return false;
			}
			for (nk_size ib = 0; ib < a.buildings.Size(); ++ib) {
				const NkPlanBuilding &A = a.buildings[ib], &B = b.buildings[ib];
				const NkString place = NkString("batiment ") + A.id;
				if (!(A.id == B.id) || !(A.name == B.name) || A.hasFootprint != B.hasFootprint ||
					(A.hasFootprint && !RectEqual(A.footprint, B.footprint)) || A.levels.Size() != B.levels.Size()) {
					where = place;
					return false;
				}
				for (nk_size in = 0; in < A.levels.Size(); ++in) {
					const NkPlanLevel &n = A.levels[in], &m = B.levels[in];
					const NkString l2 = place + ", niveau " + n.id;
					if (!(n.id == m.id) || !(n.name == m.name) || !(n.shortName == m.shortName) || n.z != m.z ||
						n.h != m.h) {
						where = l2;
						return false;
					}
					if (n.rooms.Size() != m.rooms.Size()) {
						where = l2 + " : nombre de pièces";
						return false;
					}
					for (nk_size i = 0; i < n.rooms.Size(); ++i)
						if (!EqualRooms(n.rooms[i], m.rooms[i])) {
							where = l2 + ", piece " + n.rooms[i].id;
							return false;
						}
					if (n.noWallPairs.Size() != m.noWallPairs.Size() || n.lowWalls.Size() != m.lowWalls.Size() ||
						n.solidWalls.Size() != m.solidWalls.Size()) {
						where = l2 + " : sans_mur, muret ou plein";
						return false;
					}
					for (nk_size i = 0; i < n.noWallPairs.Size(); ++i)
						if (!(n.noWallPairs[i].a == m.noWallPairs[i].a) ||
							!(n.noWallPairs[i].b == m.noWallPairs[i].b)) {
							where = l2 + " : sans_mur";
							return false;
						}
					for (nk_size i = 0; i < n.lowWalls.Size(); ++i)
						if (!(n.lowWalls[i].a == m.lowWalls[i].a) || !(n.lowWalls[i].b == m.lowWalls[i].b)) {
							where = l2 + " : muret";
							return false;
						}
					for (nk_size i = 0; i < n.solidWalls.Size(); ++i)
						if (!(n.solidWalls[i].room == m.solidWalls[i].room) ||
							n.solidWalls[i].orientation != m.solidWalls[i].orientation ||
							n.solidWalls[i].pos != m.solidWalls[i].pos) {
							where = l2 + " : plein";
							return false;
						}
					bool heights = n.wallHeights.Size() == m.wallHeights.Size();
					for (nk_size i = 0; i < n.wallHeights.Size() && heights; ++i) {
						const NkPlanWallHeight &p = n.wallHeights[i], &q = m.wallHeights[i];
						heights = p.orientation == q.orientation && p.pos == q.pos && p.de == q.de && p.a == q.a &&
								  p.h == q.h;
					}
					if (!heights) {
						where = l2 + " : hauteur_mur";
						return false;
					}
					if (n.doors.Size() != m.doors.Size()) {
						where = l2 + " : nombre de portes";
						return false;
					}
					for (nk_size i = 0; i < n.doors.Size(); ++i)
						if (!EqualDoors(n.doors[i], m.doors[i])) {
							where = l2 + " : porte " + Integer(static_cast<nk_int64>(i + 1));
							return false;
						}
					if (n.windows.Size() != m.windows.Size()) {
						where = l2 + " : nombre de fenêtres";
						return false;
					}
					for (nk_size i = 0; i < n.windows.Size(); ++i)
						if (!EqualWindows(n.windows[i], m.windows[i])) {
							where = l2 + " : fenetre " + Integer(static_cast<nk_int64>(i + 1));
							return false;
						}
					if (n.dimensions.Size() != m.dimensions.Size()) {
						where = l2 + " : nombre de cotes";
						return false;
					}
					for (nk_size i = 0; i < n.dimensions.Size(); ++i) {
						const NkPlanDimension &x = n.dimensions[i], &y = m.dimensions[i];
						if (x.a.x != y.a.x || x.a.y != y.a.y || x.b.x != y.b.x || x.b.y != y.b.y ||
							x.offset != y.offset || !(x.text == y.text)) {
							where = l2 + " : cote " + Integer(static_cast<nk_int64>(i + 1));
							return false;
						}
					}
					// (version 3)
					if (n.shapes.Size() != m.shapes.Size()) {
						where = l2 + " : nombre de formes";
						return false;
					}
					for (nk_size i = 0; i < n.shapes.Size(); ++i) {
						const NkPlanShape &x = n.shapes[i], &y = m.shapes[i];
						bool equal = x.id == y.id && x.kind == y.kind && x.type == y.type && x.name == y.name &&
									 x.dwelling == y.dwelling && x.material == y.material &&
									 x.nameHidden == y.nameHidden && x.points.Size() == y.points.Size() &&
									 x.cx == y.cx && x.cy == y.cy && x.r == y.r && x.r2 == y.r2 && x.a0 == y.a0 &&
									 x.a1 == y.a1 && x.thickness == y.thickness && x.height == y.height &&
									 x.rect.x0 == y.rect.x0 && x.rect.y0 == y.rect.y0 && x.rect.x1 == y.rect.x1 &&
									 x.rect.y1 == y.rect.y1 && x.pitch == y.pitch && x.ridge == y.ridge &&
									 x.overhang == y.overhang && x.steps == y.steps && x.sphere == y.sphere;
						for (nk_size k = 0; equal && k < x.points.Size(); ++k)
							equal = x.points[k].x == y.points[k].x && x.points[k].y == y.points[k].y;
						if (!equal) {
							where = l2 + ", forme " + x.id;
							return false;
						}
					}
					if (n.curvedOpenings.Size() != m.curvedOpenings.Size()) {
						where = l2 + " : nombre d'ouvertures courbes";
						return false;
					}
					for (nk_size i = 0; i < n.curvedOpenings.Size(); ++i) {
						const NkPlanCurvedOpening &x = n.curvedOpenings[i], &y = m.curvedOpenings[i];
						if (!(x.shape == y.shape) || x.door != y.door || !(x.type == y.type) || x.angle != y.angle ||
							x.width != y.width || x.sill != y.sill || x.height != y.height || !(x.toward == y.toward) ||
							!(x.name == y.name) || x.side != y.side || x.center != y.center) {
							where = l2 + " : ouverture courbe " + Integer(static_cast<nk_int64>(i + 1));
							return false;
						}
					}
				}
			}
			return true;
		}

	} // namespace plan
} // namespace nkentseu
