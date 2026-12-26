// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanDocument.cpp — le lecteur et l'écrivain du format .nkplan (voir l'en-tête), sans std.
// =============================================================================
#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanFormes.h" // (FORMES-2) les côtés d'une salle polygonale, pour vérifier ses ouvertures
#include "NKPlan/NkPlanMaquette.h" // (FORMES-2) la hauteur des portes, pour une salle sphérique
#include "NKPlatform/NkEnv.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace plan {

		namespace {
			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			NkString Entier(nk_int64 v) {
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

			NkString Ligne(nk_int32 l) {
				return NkString("ligne ") + Entier(l) + " : ";
			}

			/// Un mot de la ligne : nu (un mot-clé, un identifiant, un nombre) ou cité (un texte entre guillemets).
			struct Jeton {
				NkString texte;
				bool cite = false;
			};

			bool EstEspace(char c) {
				return c == ' ' || c == '\t';
			}

			/// Coupe une ligne en jetons. Faux (et la phrase) si un guillemet n'est pas fermé ou un échappement inconnu.
			bool Decouper(const char *l, nk_size n, NkVector<Jeton> &sortie, NkString &phrase) {
				sortie.Clear();
				nk_size i = 0;
				while (i < n) {
					while (i < n && EstEspace(l[i]))
						++i;
					if (i >= n)
						break;
					Jeton j;
					if (l[i] == '"') {
						j.cite = true;
						++i;
						bool ferme = false;
						while (i < n) {
							const char c = l[i];
							if (c == '"') {
								ferme = true;
								++i;
								break;
							}
							if (c == '\\') {
								if (i + 1 >= n) {
									phrase = "un « \\ » termine la ligne dans un texte";
									return false;
								}
								const char e = l[i + 1];
								if (e == '\\' || e == '"')
									j.texte.Append(e);
								else if (e == 'n')
									j.texte.Append('\n');
								else {
									phrase = NkString("échappement inconnu « \\") + NkString(&l[i + 1], 1) +
											 " » (seuls \\\\, \\\" et \\n existent)";
									return false;
								}
								i += 2;
								continue;
							}
							j.texte.Append(c);
							++i;
						}
						if (!ferme) {
							phrase = "guillemet non fermé";
							return false;
						}
						if (i < n && !EstEspace(l[i])) {
							phrase = "un texte entre guillemets doit être suivi d'un espace";
							return false;
						}
					} else {
						const nk_size d = i;
						while (i < n && !EstEspace(l[i])) {
							if (l[i] == '"') {
								phrase = "guillemet au milieu d'un mot";
								return false;
							}
							++i;
						}
						j.texte = NkString(l + d, i - d);
					}
					sortie.PushBack(j);
				}
				return true;
			}

			bool EstIdent(const NkString &s) {
				if (s.Empty())
					return false;
				const char *p = s.CStr();
				for (nk_size i = 0; i < s.Length(); ++i) {
					const char c = p[i];
					const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
									c == '-';
					if (!ok)
						return false;
				}
				return true;
			}

			/// Le curseur sur les jetons d'une ligne : chaque lecture qui échoue écrit une phrase claire.
			struct Curseur {
				const NkVector<Jeton> &t;
				nk_size i;
				nk_int32 ligne;
				NkPlanErreur &err;

				bool Fini() const {
					return i >= t.Size();
				}
				bool Echec(const NkString &phrase) {
					err.ligne = ligne;
					err.message = Ligne(ligne) + phrase;
					return false;
				}
				bool Manque(const char *quoi) {
					return Echec(NkString("il manque ") + quoi + " après « " + t[0].texte + " »");
				}
				/// Le mot-clé attendu, nu.
				bool Mot(const char *attendu) {
					if (Fini())
						return Echec(NkString("il manque « ") + attendu + " » dans « " + t[0].texte + " »");
					if (t[i].cite || !(t[i].texte == attendu))
						return Echec(NkString("« ") + attendu + " » attendu, lu « " + t[i].texte + " »");
					++i;
					return true;
				}
				/// Le prochain mot est-il ce mot-clé (nu) ? S'il l'est, il est consommé.
				bool Si(const char *mot) {
					if (!Fini() && !t[i].cite && t[i].texte == mot) {
						++i;
						return true;
					}
					return false;
				}
				bool Ident(NkString &sortie, const char *quoi) {
					if (Fini())
						return Manque(quoi);
					if (t[i].cite || !EstIdent(t[i].texte))
						return Echec(NkString("« ") + t[i].texte + " » n'est pas un identifiant valide pour " + quoi +
									 " (lettres sans accent, chiffres, _ et -)");
					sortie = t[i].texte;
					++i;
					return true;
				}
				bool Texte(NkString &sortie, const char *quoi) {
					if (Fini())
						return Manque(quoi);
					if (!t[i].cite)
						return Echec(NkString(quoi) + " s'écrit entre guillemets (lu « " + t[i].texte + " »)");
					sortie = t[i].texte;
					++i;
					return true;
				}
				bool Nombre(nk_int64 &sortie, const char *quoi) {
					if (Fini())
						return Manque(quoi);
					if (t[i].cite || !NkPlanNombreLire(t[i].texte.CStr(), sortie))
						return Echec(NkString("« ") + t[i].texte + " » n'est pas un nombre pour " + quoi +
									 " (point décimal, quatre décimales au plus)");
					++i;
					return true;
				}
				bool Sens(NkPlanSens &sortie) {
					if (Fini())
						return Manque("le sens du mur (v ou h)");
					if (!t[i].cite && t[i].texte == "v")
						sortie = NkPlanSens::NK_V;
					else if (!t[i].cite && t[i].texte == "h")
						sortie = NkPlanSens::NK_H;
					else
						return Echec(NkString("le mur est « v » (x constant) ou « h » (y constant), pas « ") + t[i].texte +
									 " »");
					++i;
					return true;
				}
				bool Rect(NkPlanRect &r, const char *quoi) {
					if (!Nombre(r.x0, quoi) || !Nombre(r.y0, quoi) || !Nombre(r.x1, quoi) || !Nombre(r.y1, quoi))
						return false;
					if (r.x0 >= r.x1 || r.y0 >= r.y1)
						return Echec(NkString(quoi) + " est vide ou retourné (il faut x0 < x1 et y0 < y1)");
					return true;
				}
				bool Fin() {
					if (!Fini())
						return Echec(NkString("mot en trop « ") + t[i].texte + " » à la fin de « " + t[0].texte + " »");
					return true;
				}
			};

			void Echapper(NkString &out, const NkString &s) {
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

			const char *SensTexte(NkPlanSens s) {
				return s == NkPlanSens::NK_V ? "v" : "h";
			}

			NkString N(nk_int64 v) {
				return NkPlanNombreTexte(v);
			}

			// ---------------- (version 3) les formes
			/// Le prochain jeton est-il un nombre (sans le consommer) ?
			bool NombreSuit(const Curseur &c) {
				nk_int64 v = 0;
				return !c.Fini() && !c.t[c.i].cite && NkPlanNombreLire(c.t[c.i].texte.CStr(), v);
			}

			/// Un polygone est-il convexe et non dégénéré (chaque côté laisse tous les autres sommets du même côté, au
			/// sens strict pour ses voisins) ? En entiers : les produits vectoriels tiennent (coordonnées < 1e9).
			bool Convexe(const NkVector<NkPlanPoint> &p) {
				const nk_size n = p.Size();
				if (n < 3)
					return false;
				int signe = 0;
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
						if (signe == 0)
							signe = s;
						else if (s != signe)
							return false;
					}
				}
				return true;
			}

			/// Lit la suite d'une ligne « forme » (après le mot « forme »). Le niveau sert aux vérifications de nom.
			bool LireForme(Curseur &c, const NkPlanNiveau &nv, NkPlanForme &f) {
				if (!c.Ident(f.id, "la forme"))
					return false;
				if (f.id == "dehors")
					return c.Echec("« dehors » est réservé à l'extérieur : ce n'est pas un nom de forme");
				if (NkPlanFormeIndex(nv, f.id) >= 0 || NkPlanPieceIndex(nv, f.id) >= 0)
					return c.Echec(NkString("le nom « ") + f.id + " » est déjà pris dans ce niveau (pièce ou forme)");
				NkString genre;
				if (!c.Ident(genre, "le genre de la forme"))
					return false;
				bool salle = false;
				if (genre == "salle") {
					salle = true;
					if (!c.Ident(f.type, "le type de la salle") || !c.Texte(f.nom, "le nom de la salle"))
						return false;
					// (FORMES-2) « sphere » : une salle ronde dont le mur est une demi-sphère posée au sol
					const bool sphere = c.Si("sphere");
					if (sphere || c.Si("cercle")) {
						f.genre = NkPlanGenreForme::NK_SALLE_CERCLE;
						f.sphere = sphere;
						if (!c.Nombre(f.cx, "le centre") || !c.Nombre(f.cy, "le centre") || !c.Nombre(f.r, "le rayon"))
							return false;
						if (f.r <= 0)
							return c.Echec(sphere ? "le rayon d'une salle sphérique doit être positif" : "le rayon d'une salle ronde doit être positif");
					} else if (c.Si("poly")) {
						f.genre = NkPlanGenreForme::NK_SALLE_POLY;
						while (NombreSuit(c)) {
							NkPlanPoint p;
							if (!c.Nombre(p.x, "un sommet") || !c.Nombre(p.y, "un sommet"))
								return false;
							f.points.PushBack(p);
						}
						if (f.points.Size() < 3)
							return c.Echec("une salle polygonale a au moins trois sommets (« poly x y x y x y »)");
						if (!Convexe(f.points))
							return c.Echec("une salle polygonale doit être CONVEXE, sans sommet aligné ni répété (une pièce "
										   "en L s'écrit en rectangles)");
					} else
						return c.Echec("une salle est « cercle cx cy r », « sphere cx cy r » ou « poly x y x y ... »");
				} else if (genre == "mur") {
					if (!c.Mot("arc"))
						return false;
					f.genre = NkPlanGenreForme::NK_MUR_ARC;
					if (!c.Nombre(f.cx, "le centre") || !c.Nombre(f.cy, "le centre") || !c.Nombre(f.r, "le rayon") ||
						!c.Nombre(f.a0, "l'angle de départ") || !c.Nombre(f.a1, "l'angle d'arrivée"))
						return false;
					if (f.r <= 0)
						return c.Echec("le rayon d'un mur en arc doit être positif");
					if (f.a1 <= f.a0 || f.a1 - f.a0 > 360 * NK_PLAN_PAR_METRE)
						return c.Echec("un mur en arc va de a0 à a1 > a0, sur un tour au plus");
				} else if (genre == "colonne" || genre == "coupole") {
					f.genre = genre == "colonne" ? NkPlanGenreForme::NK_COLONNE : NkPlanGenreForme::NK_COUPOLE;
					if (!c.Nombre(f.cx, "le centre") || !c.Nombre(f.cy, "le centre") || !c.Nombre(f.r, "le rayon"))
						return false;
					if (f.r <= 0)
						return c.Echec(NkString("le rayon d'une ") + genre + " doit être positif");
				} else if (genre == "toit") {
					if (c.Si("deux_pans"))
						f.genre = NkPlanGenreForme::NK_TOIT_DEUX_PANS;
					else if (c.Si("quatre_pans"))
						f.genre = NkPlanGenreForme::NK_TOIT_QUATRE_PANS;
					else if (c.Si("voute")) // (FORMES-2) une voûte en berceau : pas de pente, un axe (« faitage »)
						f.genre = NkPlanGenreForme::NK_TOIT_VOUTE;
					else
						return c.Echec("un toit est « deux_pans », « quatre_pans » ou « voute »");
					// (avant FORMES-2 : la pente toujours lue)
					// if (!c.Rect(f.rect, "le rectangle du toit") || !c.Mot("pente") || !c.Nombre(f.pente, "la pente"))
					//	return false;
					if (!c.Rect(f.rect, "le rectangle du toit"))
						return false;
					if (f.genre != NkPlanGenreForme::NK_TOIT_VOUTE) {
						if (!c.Mot("pente") || !c.Nombre(f.pente, "la pente"))
							return false;
						if (f.pente <= 0 || f.pente >= 80 * NK_PLAN_PAR_METRE)
							return c.Echec("la pente d'un toit est entre 0 et 80 degrés");
					}
					if (f.genre == NkPlanGenreForme::NK_TOIT_DEUX_PANS || f.genre == NkPlanGenreForme::NK_TOIT_VOUTE) {
						if (!c.Mot("faitage"))
							return false;
						if (c.Si("x"))
							f.faitage = NkPlanSens::NK_H;
						else if (c.Si("y"))
							f.faitage = NkPlanSens::NK_V;
						else
							return c.Echec("le faîtage est parallèle à « x » ou à « y »");
					}
				} else if (genre == "escalier") {
					if (!c.Mot("tournant"))
						return false;
					f.genre = NkPlanGenreForme::NK_ESCALIER_TOURNANT;
					nk_int64 marches = 0;
					if (!c.Nombre(f.cx, "le centre") || !c.Nombre(f.cy, "le centre") || !c.Nombre(f.r, "le rayon intérieur") ||
						!c.Nombre(f.r2, "le rayon extérieur") || !c.Mot("depart") || !c.Nombre(f.a0, "l'angle de départ") ||
						!c.Mot("tour") || !c.Nombre(f.a1, "l'angle parcouru") || !c.Mot("marches") ||
						!c.Nombre(marches, "le nombre de marches"))
						return false;
					if (f.r < 0 || f.r2 <= f.r)
						return c.Echec("un escalier tournant a 0 <= rayon intérieur < rayon extérieur");
					if (f.a1 == 0 || f.a1 > 720 * NK_PLAN_PAR_METRE || f.a1 < -720 * NK_PLAN_PAR_METRE)
						return c.Echec("un escalier tournant parcourt un angle non nul, deux tours au plus");
					if (marches % NK_PLAN_PAR_METRE != 0 || marches < 2 * NK_PLAN_PAR_METRE || marches > 200 * NK_PLAN_PAR_METRE)
						return c.Echec("un escalier tournant a un nombre entier de marches, de 2 à 200");
					f.marches = static_cast<nk_int32>(marches / NK_PLAN_PAR_METRE);
				} else
					return c.Echec(NkString("forme inconnue « ") + genre +
								   " » (attendus : salle, mur arc, colonne, coupole, toit, escalier tournant)");
				// les options, dans un ordre libre
				while (!c.Fini()) {
					if (c.Si("ep")) {
						// (FORMES-2) aussi l'épaisseur de la coque d'une voûte
						if (f.genre != NkPlanGenreForme::NK_SALLE_CERCLE && f.genre != NkPlanGenreForme::NK_SALLE_POLY &&
							f.genre != NkPlanGenreForme::NK_MUR_ARC && f.genre != NkPlanGenreForme::NK_COUPOLE && f.genre != NkPlanGenreForme::NK_TOIT_VOUTE)
							return c.Echec("« ep » ne vaut que pour une salle, un mur en arc, une coupole ou une voûte");
						if (!c.Nombre(f.epaisseur, "l'épaisseur"))
							return false;
						if (f.epaisseur <= 0)
							return c.Echec("l'épaisseur doit être positive");
					} else if (c.Si("h")) {
						if (f.genre != NkPlanGenreForme::NK_COLONNE)
							return c.Echec("« h » ne vaut que pour une colonne");
						if (!c.Nombre(f.hauteur, "la hauteur"))
							return false;
						if (f.hauteur <= 0)
							return c.Echec("la hauteur d'une colonne doit être positive");
					} else if (c.Si("debord")) {
						if (f.genre != NkPlanGenreForme::NK_TOIT_DEUX_PANS && f.genre != NkPlanGenreForme::NK_TOIT_QUATRE_PANS &&
							f.genre != NkPlanGenreForme::NK_TOIT_VOUTE)
							return c.Echec("« debord » ne vaut que pour un toit");
						if (!c.Nombre(f.debord, "le débord"))
							return false;
						if (f.debord < 0)
							return c.Echec("le débord d'un toit ne peut pas être négatif");
					} else if (salle && c.Si("logement")) {
						if (!c.Ident(f.logement, "le logement"))
							return false;
					} else if (salle && c.Si("matiere")) {
						if (!c.Ident(f.matiere, "la matière"))
							return false;
					} else if (salle && c.Si("muet")) {
						f.muet = true;
					} else
						return c.Echec(NkString("mot inconnu « ") + c.t[c.i].texte + " » dans une forme");
				}
				if (f.genre == NkPlanGenreForme::NK_COUPOLE && f.epaisseur >= f.r)
					return c.Echec("l'épaisseur d'une coupole doit être plus petite que son rayon");
				if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE && 2 * f.r <= f.epaisseur)
					return c.Echec("le mur d'une salle ronde est plus épais que son diamètre");
				// (FORMES-2) la coque d'une voûte est moins épaisse que sa demi-portée
				if (f.genre == NkPlanGenreForme::NK_TOIT_VOUTE) {
					const nk_int64 portee = f.faitage == NkPlanSens::NK_H ? f.rect.y1 - f.rect.y0 : f.rect.x1 - f.rect.x0;
					if (portee <= 0 || 2 * f.epaisseur >= portee)
						return c.Echec("une voûte couvre un rectangle de portée positive, plus large que deux fois son épaisseur");
				}
				return true;
			}

			/// Lit la suite d'une ligne « ouverture » (après le mot « ouverture »).
			bool LireOuvertureCourbe(Curseur &c, NkPlanOuvertureCourbe &o) {
				if (c.Si("porte")) {
					o.porte = true;
					if (!c.Ident(o.type, "le type de porte"))
						return false;
				} else if (!c.Si("fenetre"))
					return c.Echec("une ouverture est « porte <type> » ou « fenetre »");
				// (FORMES-2) sur une salle polygonale, l'ouverture se place par « cote k centre c » au lieu de « angle a »
				// (avant : « angle » seul, voir la ligne en commentaire)
				// if (!c.Mot("sur") || !c.Ident(o.forme, "la forme percée") || !c.Mot("angle") || !c.Nombre(o.angle, "l'angle") ||
				//	!c.Mot("largeur") || !c.Nombre(o.largeur, "la largeur"))
				//	return false;
				if (!c.Mot("sur") || !c.Ident(o.forme, "la forme percée"))
					return false;
				if (c.Si("cote")) {
					nk_int64 k = 0;
					if (!c.Nombre(k, "le numéro du côté"))
						return false;
					if (k % NK_PLAN_PAR_METRE != 0 || k < NK_PLAN_PAR_METRE || k > 1000 * NK_PLAN_PAR_METRE)
						return c.Echec("le côté percé est un numéro entier, 1 pour le côté du 1er sommet au 2e");
					o.cote = static_cast<nk_int32>(k / NK_PLAN_PAR_METRE);
					if (!c.Mot("centre") || !c.Nombre(o.centre, "la distance du 1er sommet du côté au milieu"))
						return false;
				} else if (!c.Mot("angle") || !c.Nombre(o.angle, "l'angle"))
					return false;
				if (!c.Mot("largeur") || !c.Nombre(o.largeur, "la largeur"))
					return false;
				if (o.largeur <= 0)
					return c.Echec("la largeur d'une ouverture doit être positive");
				if (!o.porte) {
					if (!c.Mot("allege") || !c.Nombre(o.allege, "l'allège") || !c.Mot("hauteur") || !c.Nombre(o.hauteur, "la hauteur"))
						return false;
					if (o.allege < 0 || o.hauteur <= 0)
						return c.Echec("une fenêtre a une allège positive ou nulle et une hauteur positive");
				}
				while (!c.Fini()) {
					if (o.porte && c.Si("hauteur")) {
						if (!c.Nombre(o.hauteur, "la hauteur"))
							return false;
						if (o.hauteur <= 0)
							return c.Echec("la hauteur d'une porte doit être positive");
					} else if (c.Si("vers")) {
						if (!c.Ident(o.vers, "ce sur quoi elle donne"))
							return false;
					} else if (c.Si("nom")) {
						if (!c.Texte(o.nom, "le nom de l'ouverture"))
							return false;
					} else
						return c.Echec(NkString("mot inconnu « ") + c.t[c.i].texte + " » dans une ouverture");
				}
				return true;
			}

			bool PieceOuDehors(const NkPlanNiveau &n, const NkString &id) {
				return id == "dehors" || NkPlanPieceIndex(n, id) >= 0;
			}

			/// Les références d'un niveau, vérifiées quand il est entièrement lu.
			/// (FORMES-2) « murExt » : l'épaisseur des murs extérieurs du plan, pour les côtés percés d'une salle polygonale.
			bool VerifierNiveau(const NkPlanNiveau &n, nk_int64 murExt, NkPlanErreur &err) {
				auto echec = [&err](nk_int32 l, const NkString &phrase) {
					err.ligne = l;
					err.message = Ligne(l) + phrase;
					return false;
				};
				// (23/12, vu sur un plan réel) « dehors » peut être cité : un muret entre une pièce et l'extérieur
				for (nk_size i = 0; i < n.sansMur.Size(); ++i) {
					const NkPlanPaire &p = n.sansMur[i];
					if (!PieceOuDehors(n, p.a) || !PieceOuDehors(n, p.b))
						return echec(p.ligne, NkString("« sans_mur » cite une pièce inconnue du niveau « ") + n.id + " »");
				}
				for (nk_size i = 0; i < n.murets.Size(); ++i) {
					const NkPlanPaire &p = n.murets[i];
					if (!PieceOuDehors(n, p.a) || !PieceOuDehors(n, p.b))
						return echec(p.ligne, NkString("« muret » cite une pièce inconnue du niveau « ") + n.id + " »");
				}
				for (nk_size i = 0; i < n.pleins.Size(); ++i)
					if (NkPlanPieceIndex(n, n.pleins[i].piece) < 0)
						return echec(n.pleins[i].ligne, NkString("« plein » cite une pièce inconnue « ") + n.pleins[i].piece + " »");
				for (nk_size i = 0; i < n.portes.Size(); ++i) {
					const NkPlanPorte &d = n.portes[i];
					if (!PieceOuDehors(n, d.a))
						return echec(d.ligne, NkString("la porte cite une pièce inconnue « ") + d.a + " »");
					if (!PieceOuDehors(n, d.b))
						return echec(d.ligne, NkString("la porte cite une pièce inconnue « ") + d.b + " »");
					if (!d.vers.Empty() && !(d.vers == d.a) && !(d.vers == d.b))
						return echec(d.ligne, NkString("la porte s'ouvre vers « ") + d.vers + " », qui n'est ni « " + d.a +
												  " » ni « " + d.b + " »");
				}
				for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
					const NkPlanFenetre &f = n.fenetres[i];
					if (NkPlanPieceIndex(n, f.piece) < 0)
						return echec(f.ligne, NkString("la fenêtre cite une pièce inconnue « ") + f.piece + " »");
					if (!f.vers.Empty() && !PieceOuDehors(n, f.vers))
						return echec(f.ligne, NkString("la fenêtre donne sur une pièce inconnue « ") + f.vers + " »");
				}
				for (nk_size i = 0; i < n.pieces.Size(); ++i) {
					const NkPlanPiece &q = n.pieces[i];
					if (!q.chambre.Empty() && NkPlanPieceIndex(n, q.chambre) < 0)
						return echec(q.ligne, NkString("la pièce « ") + q.id + " » dépend d'une chambre inconnue « " +
												  q.chambre + " »");
				}
				// (version 3) une forme ne porte pas le nom d'une pièce écrite après elle ; une ouverture courbe perce le mur
				// d'une salle ronde ou d'un mur en arc, dans son étendue, sans chevaucher une autre ouverture
				for (nk_size i = 0; i < n.formes.Size(); ++i)
					if (NkPlanPieceIndex(n, n.formes[i].id) >= 0)
						return echec(n.formes[i].ligne, NkString("le nom « ") + n.formes[i].id + " » est déjà pris par une pièce");
				const double kDemiTourDixMilliemes = 1800000.0, kPi = 3.14159265358979323846;
				for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
					const NkPlanOuvertureCourbe &o = n.ouverturesCourbes[i];
					const nk_int32 k = NkPlanFormeIndex(n, o.forme);
					if (k < 0)
						return echec(o.ligne, NkString("l'ouverture perce une forme inconnue « ") + o.forme + " »");
					const NkPlanForme &f = n.formes[static_cast<nk_size>(k)];
					// (FORMES-2) une salle polygonale se perce par « cote k centre c » ; avant : salle ronde ou mur en arc seuls
					// if (f.genre != NkPlanGenreForme::NK_SALLE_CERCLE && f.genre != NkPlanGenreForme::NK_MUR_ARC)
					//	return echec(o.ligne, NkString("une ouverture courbe perce une salle ronde ou un mur en arc, pas « ") + f.id + " »");
					if (o.cote > 0 && f.genre != NkPlanGenreForme::NK_SALLE_POLY)
						return echec(o.ligne, NkString("« cote » place une ouverture sur une salle polygonale, pas sur « ") + f.id + " »");
					if (o.cote == 0 && f.genre != NkPlanGenreForme::NK_SALLE_CERCLE && f.genre != NkPlanGenreForme::NK_MUR_ARC)
						return echec(o.ligne, NkString("une ouverture par angle perce une salle ronde ou un mur en arc ; une salle "
													   "polygonale se perce par « cote k centre c », pas « ") +
												  f.id + " »");
					if (!o.vers.Empty() && !PieceOuDehors(n, o.vers) && NkPlanFormeIndex(n, o.vers) < 0)
						return echec(o.ligne, NkString("l'ouverture donne sur une pièce inconnue « ") + o.vers + " »");
					if (!o.porte && o.allege + o.hauteur > n.h)
						return echec(o.ligne, NkString("la fenêtre dépasse la hauteur d'étage du niveau « ") + n.id + " »");
					// (FORMES-2) dans une salle sphérique, une ouverture reste sous les quatre cinquièmes du rayon (le mur y est
					// encore assez droit pour porter un cadre)
					if (f.sphere) {
						const nk_int64 haut = o.porte ? (o.hauteur > 0 ? o.hauteur : NK_PLAN_PORTE_HAUTEUR) : o.allege + o.hauteur;
						if (5 * haut > 4 * f.r)
							return echec(o.ligne, NkString("l'ouverture monte trop haut dans la salle sphérique « ") + f.id +
													  " » (aux quatre cinquièmes de son rayon au plus)");
					}
					if (o.cote > 0) {
						// le côté existe ; l'ouverture tient dans sa partie sans onglet ; elle ne chevauche pas une autre
						// ouverture du même côté (en demi-unités : milieu 2 c, demi-largeur l)
						NkPlanCotePoly cc;
						if (!NkPlanPolyCote(f, o.cote, f.epaisseur > 0 ? f.epaisseur : murExt, cc))
							return echec(o.ligne, NkString("la salle « ") + f.id + " » n'a pas de côté " + N(static_cast<nk_int64>(o.cote) * NK_PLAN_PAR_METRE));
						const double m2 = 2.0 * static_cast<double>(o.centre), l = static_cast<double>(o.largeur);
						if (m2 - l < cc.sMin - 0.5 || m2 + l > cc.sMax + 0.5)
							return echec(o.ligne, NkString("l'ouverture sort du côté ") + N(static_cast<nk_int64>(o.cote) * NK_PLAN_PAR_METRE) +
													  " de « " + f.id + " » (onglets des angles compris)");
						for (nk_size j = 0; j < i; ++j) {
							const NkPlanOuvertureCourbe &p = n.ouverturesCourbes[j];
							if (!(p.forme == o.forme) || p.cote != o.cote)
								continue;
							const double ecart = m2 - 2.0 * static_cast<double>(p.centre);
							if ((ecart < 0 ? -ecart : ecart) < l + static_cast<double>(p.largeur))
								return echec(o.ligne, NkString("l'ouverture chevauche une autre ouverture du même côté de « ") + f.id + " »");
						}
						continue;
					}
					// sa demi-largeur angulaire, en dix-millièmes de degré
					const double demi = static_cast<double>(o.largeur) / (2.0 * static_cast<double>(f.r)) * kDemiTourDixMilliemes / kPi;
					if (demi >= 900000.0)
						return echec(o.ligne, NkString("l'ouverture est plus large que le demi-tour du mur « ") + f.id + " »");
					if (f.genre == NkPlanGenreForme::NK_MUR_ARC &&
						(static_cast<double>(o.angle) - demi < static_cast<double>(f.a0) || static_cast<double>(o.angle) + demi > static_cast<double>(f.a1)))
						return echec(o.ligne, NkString("l'ouverture sort du mur en arc « ") + f.id + " »");
					for (nk_size j = 0; j < i; ++j) {
						const NkPlanOuvertureCourbe &p = n.ouverturesCourbes[j];
						if (!(p.forme == o.forme))
							continue;
						const double demiP = static_cast<double>(p.largeur) / (2.0 * static_cast<double>(f.r)) * kDemiTourDixMilliemes / kPi;
						double ecart = static_cast<double>(o.angle - p.angle);
						while (ecart > kDemiTourDixMilliemes)
							ecart -= 2.0 * kDemiTourDixMilliemes;
						while (ecart < -kDemiTourDixMilliemes)
							ecart += 2.0 * kDemiTourDixMilliemes;
						if ((ecart < 0 ? -ecart : ecart) < demi + demiP)
							return echec(o.ligne, NkString("l'ouverture chevauche une autre ouverture du mur « ") + f.id + " »");
					}
				}
				return true;
			}
		} // namespace

		NkPlanMutation NkPlanMutationActive() {
			static int lue = -1;
			static NkPlanMutation m = NkPlanMutation::NK_AUCUNE;
			if (lue < 0) {
				const char *v = env::GetEnvVar("NK_PLAN_MUTATION");
				if (Egal(v, "ecrivain_oublie_sens"))
					m = NkPlanMutation::NK_ECRIVAIN_OUBLIE_SENS;
				else if (Egal(v, "lecteur_laxiste"))
					m = NkPlanMutation::NK_LECTEUR_LAXISTE;
				else if (Egal(v, "murs_non_deduits"))
					m = NkPlanMutation::NK_MURS_NON_DEDUITS;
				else if (Egal(v, "sans_mur_ignore"))
					m = NkPlanMutation::NK_SANS_MUR_IGNORE;
				else if (Egal(v, "cloison_comme_mur"))
					m = NkPlanMutation::NK_CLOISON_COMME_MUR;
				else if (Egal(v, "regles_muettes"))
					m = NkPlanMutation::NK_REGLES_MUETTES;
				else if (Egal(v, "logements_ignores"))
					m = NkPlanMutation::NK_LOGEMENTS_IGNORES;
				else if (Egal(v, "ouverts_ignores"))
					m = NkPlanMutation::NK_OUVERTS_IGNORES;
				else if (Egal(v, "dessin_surface_brute"))
					m = NkPlanMutation::NK_DESSIN_SURFACE_BRUTE;
				else if (Egal(v, "dessin_cotes_serrees"))
					m = NkPlanMutation::NK_DESSIN_COTES_SERREES;
				else if (Egal(v, "dessin_sans_logement"))
					m = NkPlanMutation::NK_DESSIN_SANS_LOGEMENT;
				else if (Egal(v, "maquette_ouverture_pleine"))
					m = NkPlanMutation::NK_MAQUETTE_OUVERTURE_PLEINE;
				else if (Egal(v, "maquette_face_manquante"))
					m = NkPlanMutation::NK_MAQUETTE_FACE_MANQUANTE;
				else if (Egal(v, "dessin_meubles_sans_garde"))
					m = NkPlanMutation::NK_DESSIN_MEUBLES_SANS_GARDE;
				else if (Egal(v, "maquette_sans_normales"))
					m = NkPlanMutation::NK_MAQUETTE_SANS_NORMALES;
				else if (Egal(v, "escalier_monte_ignore"))
					m = NkPlanMutation::NK_ESCALIER_MONTE_IGNORE;
				else if (Egal(v, "usages_naifs"))
					m = NkPlanMutation::NK_USAGES_NAIFS;
				else if (Egal(v, "maquette_rainure"))
					m = NkPlanMutation::NK_MAQUETTE_RAINURE;
				else if (Egal(v, "maquette_toit_dernier_seul"))
					m = NkPlanMutation::NK_MAQUETTE_TOIT_DERNIER_SEUL;
				else if (Egal(v, "maquette_matiere_unique"))
					m = NkPlanMutation::NK_MAQUETTE_MATIERE_UNIQUE;
				else if (Egal(v, "maquette_sans_vitrage"))
					m = NkPlanMutation::NK_MAQUETTE_SANS_VITRAGE;
				else if (Egal(v, "maquette_etages_sans_ouverture"))
					m = NkPlanMutation::NK_MAQUETTE_ETAGES_SANS_OUVERTURE;
				else if (Egal(v, "elevation_hauteur_fixe"))
					m = NkPlanMutation::NK_ELEVATION_HAUTEUR_FIXE;
				else if (Egal(v, "elevation_face_inversee"))
					m = NkPlanMutation::NK_ELEVATION_FACE_INVERSEE;
				else if (Egal(v, "elevation_sans_occultation"))
					m = NkPlanMutation::NK_ELEVATION_SANS_OCCULTATION;
				else {
					// (version 3) les contre-épreuves des formes
					struct Nom {
						const char *texte;
						NkPlanMutation valeur;
					};
					static const Nom kFormes[] = {
						{"forme_ecrivain_oublie", NkPlanMutation::NK_FORME_ECRIVAIN_OUBLIE},
						{"forme_cercle_diametre", NkPlanMutation::NK_FORME_CERCLE_DIAMETRE},
						{"forme_poly_sans_retrait", NkPlanMutation::NK_FORME_POLY_SANS_RETRAIT},
						{"forme_arc_sans_ouverture", NkPlanMutation::NK_FORME_ARC_SANS_OUVERTURE},
						{"forme_colonne_carree", NkPlanMutation::NK_FORME_COLONNE_CARREE},
						{"forme_coupole_aplatie", NkPlanMutation::NK_FORME_COUPOLE_APLATIE},
						{"forme_toit_pente_ignoree", NkPlanMutation::NK_FORME_TOIT_PENTE_IGNOREE},
						{"forme_quatre_pans_en_deux", NkPlanMutation::NK_FORME_QUATRE_PANS_EN_DEUX},
						{"forme_escalier_sens_ignore", NkPlanMutation::NK_FORME_ESCALIER_SENS_IGNORE},
						{"forme_marches_absentes", NkPlanMutation::NK_FORME_MARCHES_ABSENTES},
						{"forme_solides_retournes", NkPlanMutation::NK_FORME_SOLIDES_RETOURNES},
						{"forme_coupe_ignoree", NkPlanMutation::NK_FORME_COUPE_IGNOREE},
						{"forme_facade_ignoree", NkPlanMutation::NK_FORME_FACADE_IGNOREE},
						{"forme_plan_ignore", NkPlanMutation::NK_FORME_PLAN_IGNORE},
						{"forme_tremie_absente", NkPlanMutation::NK_FORME_TREMIE_ABSENTE},
						{"forme_toit_plein", NkPlanMutation::NK_FORME_TOIT_PLEIN},
						{"forme_pignon_tuile", NkPlanMutation::NK_FORME_PIGNON_TUILE},
						{"forme_poly_sans_ouverture", NkPlanMutation::NK_FORME_POLY_SANS_OUVERTURE},
						{"forme_sphere_aplatie", NkPlanMutation::NK_FORME_SPHERE_APLATIE},
						{"forme_voute_sans_tympan", NkPlanMutation::NK_FORME_VOUTE_SANS_TYMPAN},
						{"forme_voute_aplatie", NkPlanMutation::NK_FORME_VOUTE_APLATIE},
						{"forme_garde_corps_absent", NkPlanMutation::NK_FORME_GARDE_CORPS_ABSENT},
						{"forme_acrotere_absent", NkPlanMutation::NK_FORME_ACROTERE_ABSENT},
						{"forme_trait_coupe_absent", NkPlanMutation::NK_FORME_TRAIT_COUPE_ABSENT},
						{"forme_masse_absente", NkPlanMutation::NK_FORME_MASSE_ABSENTE},
						{"forme_trait_coupe_demi", NkPlanMutation::NK_FORME_TRAIT_COUPE_DEMI},
						{"forme_garde_corps_sur_axe", NkPlanMutation::NK_FORME_GARDE_CORPS_SUR_AXE},
						{"forme_acrotere_ligne_ignoree", NkPlanMutation::NK_FORME_ACROTERE_LIGNE_IGNOREE},
						{"forme_recul_englobant", NkPlanMutation::NK_FORME_RECUL_ENGLOBANT},
						{"forme_rue_cote_ignore", NkPlanMutation::NK_FORME_RUE_COTE_IGNORE},
						{"forme_emprise_axe", NkPlanMutation::NK_FORME_EMPRISE_AXE},
						{"trou_boite_unique", NkPlanMutation::NK_TROU_BOITE_UNIQUE}, // (24/12, nkplan-2)
						{"hauteur_mur_ignoree", NkPlanMutation::NK_HAUTEUR_MUR_IGNOREE},
					};
					for (const Nom &x : kFormes)
						if (Egal(v, x.texte))
							m = x.valeur;
				}
				lue = 1;
			}
			return m;
		}

		NkString NkPlanNombreTexte(nk_int64 v) {
			const bool neg = v < 0;
			const nk_uint64 a = neg ? static_cast<nk_uint64>(-(v + 1)) + 1u : static_cast<nk_uint64>(v);
			const nk_uint64 ent = a / static_cast<nk_uint64>(NK_PLAN_PAR_METRE);
			nk_uint64 frac = a % static_cast<nk_uint64>(NK_PLAN_PAR_METRE);
			NkString s;
			if (neg)
				s.Append('-');
			s.Append(Entier(static_cast<nk_int64>(ent)));
			if (frac) {
				char f[4];
				for (int i = 3; i >= 0; --i) {
					f[i] = static_cast<char>('0' + static_cast<int>(frac % 10u));
					frac /= 10u;
				}
				int fin = 3;
				while (fin > 0 && f[fin] == '0')
					--fin;
				s.Append('.');
				s.Append(f, static_cast<nk_size>(fin + 1));
			}
			return s;
		}

		bool NkPlanNombreLire(const char *texte, nk_int64 &sortie) {
			if (!texte)
				return false;
			const char *p = texte;
			bool neg = false;
			if (*p == '-') {
				neg = true;
				++p;
			}
			nk_int64 ent = 0;
			int chiffres = 0;
			while (*p >= '0' && *p <= '9') {
				if (++chiffres > 12) // un million de kilomètres : au-delà, ce n'est pas un plan
					return false;
				ent = ent * 10 + (*p - '0');
				++p;
			}
			if (chiffres == 0)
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
			const nk_int64 v = ent * NK_PLAN_PAR_METRE + frac;
			sortie = neg ? -v : v;
			return true;
		}

		nk_int32 NkPlanPieceIndex(const NkPlanNiveau &n, const NkString &id) {
			for (nk_size i = 0; i < n.pieces.Size(); ++i)
				if (n.pieces[i].id == id)
					return static_cast<nk_int32>(i);
			return -1;
		}

		nk_int32 NkPlanFormeIndex(const NkPlanNiveau &n, const NkString &id) {
			for (nk_size i = 0; i < n.formes.Size(); ++i)
				if (n.formes[i].id == id)
					return static_cast<nk_int32>(i);
			return -1;
		}

		bool NkPlanRegle(const NkPlanDocument &doc, const char *cle, nk_int64 &sortie) {
			for (nk_size i = 0; i < doc.regles.Size(); ++i)
				if (doc.regles[i].cle == cle && doc.regles[i].nombres.Size() > 0) {
					sortie = doc.regles[i].nombres[0];
					return true;
				}
			return false;
		}

		// =============================================================================
		// Lecture
		// =============================================================================
		bool NkPlanLire(const char *texte, nk_size longueur, NkPlanDocument &doc, NkPlanErreur &err) {
			doc = NkPlanDocument();
			err = NkPlanErreur();
			const bool laxiste = NkPlanMutationActive() == NkPlanMutation::NK_LECTEUR_LAXISTE;
			nk_size pos = 0;
			if (longueur >= 3 && static_cast<unsigned char>(texte[0]) == 0xEF &&
				static_cast<unsigned char>(texte[1]) == 0xBB && static_cast<unsigned char>(texte[2]) == 0xBF)
				pos = 3; // la marque d'ordre des octets UTF-8 d'un éditeur Windows
			nk_int32 numero = 0;
			bool entete = false;
			nk_int32 bat = -1, niv = -1; // le bâtiment et le niveau en cours (indices)
			NkVector<Jeton> t;
			while (pos < longueur) {
				nk_size fin = pos;
				while (fin < longueur && texte[fin] != '\n')
					++fin;
				nk_size n = fin - pos;
				if (n > 0 && texte[pos + n - 1] == '\r')
					--n;
				const char *l = texte + pos;
				pos = fin + 1;
				++numero;
				nk_size tete = 0; // les espaces de tête (l'indentation de l'écrivain)
				while (tete < n && EstEspace(l[tete]))
					++tete;
				if (tete == n || l[tete] == '#')
					continue;
				NkString phrase;
				if (!Decouper(l, n, t, phrase)) {
					err.ligne = numero;
					err.message = Ligne(numero) + phrase;
					return false;
				}
				Curseur c{t, 1, numero, err};
				if (t[0].cite)
					return c.Echec(NkString("une ligne commence par un mot-clé, pas par un texte entre guillemets"));
				const NkString &mot = t[0].texte;
				if (!entete) {
					if (!(mot == "nkplan"))
						return c.Echec("l'en-tête « nkplan 1 » manque : ce n'est pas un fichier de plan");
					nk_int64 v = 0;
					if (c.Fini() || t[1].cite || !NkPlanNombreLire(t[1].texte.CStr(), v))
						return c.Echec("l'en-tête doit donner la version du format (« nkplan 1 »)");
					// Première version : seule la 1 était lue (« ce lecteur lit la version 1 ») ; puis la 1 et la 2 (avant la
					// version 3 : « v != NK_PLAN_PAR_METRE && v != NK_PLAN_VERSION * NK_PLAN_PAR_METRE »)
					if (v % NK_PLAN_PAR_METRE != 0 || v < NK_PLAN_PAR_METRE ||
						v > static_cast<nk_int64>(NK_PLAN_VERSION) * NK_PLAN_PAR_METRE)
						return c.Echec(NkString("version « ") + t[1].texte + " » inconnue (ce lecteur lit les versions 1, 2, 3 et 4)");
					doc.version = static_cast<nk_int32>(v / NK_PLAN_PAR_METRE);
					c.i = 2;
					if (!c.Fin())
						return false;
					entete = true;
					continue;
				}
				if (mot == "titre" || mot == "etat" || mot == "date") {
					NkString &dst = mot == "titre" ? doc.titre : (mot == "etat" ? doc.etat : doc.date);
					if (!c.Texte(dst, mot.CStr()) || !c.Fin())
						return false;
				} else if (mot == "terrain") {
					NkPlanTerrain &tr = doc.terrain;
					if (!c.Mot("largeur") || !c.Nombre(tr.largeur, "la largeur") || !c.Mot("profondeur") ||
						!c.Nombre(tr.profondeur, "la profondeur") || !c.Mot("rue") || !c.Nombre(tr.rue, "la rue") ||
						!c.Mot("nord") || !c.Nombre(tr.nord, "le nord"))
						return false;
					if (tr.largeur <= 0 || tr.profondeur <= 0)
						return c.Echec("le terrain doit avoir une largeur et une profondeur positives");
					// (FORMES-3, version 3) le côté de la rue, et le segment de la limite qu'elle longe
					if (c.Si("cote_rue")) {
						if (doc.version < 3)
							return c.Echec("« cote_rue » demande la version 3 du format (« nkplan 3 » en tête)");
						if (!c.Ident(tr.coteRue, "le côté de la rue"))
							return false;
						if (!(tr.coteRue == "sud") && !(tr.coteRue == "nord") && !(tr.coteRue == "est") && !(tr.coteRue == "ouest"))
							return c.Echec(NkString("le côté de la rue est « sud », « nord », « est » ou « ouest », pas « ") + tr.coteRue + " »");
						if (c.Si("de")) {
							if (!c.Nombre(tr.rueDe, "le début de la rue") || !c.Mot("a") || !c.Nombre(tr.rueA, "la fin de la rue"))
								return false;
							const nk_int64 lim = tr.coteRue == "sud" || tr.coteRue == "nord" ? tr.largeur : tr.profondeur;
							if (tr.rueDe < 0 || tr.rueA <= tr.rueDe || tr.rueA > lim)
								return c.Echec("le segment de la rue doit aller de 0 à la longueur de sa limite, dans l'ordre");
							tr.aSegmentRue = true;
						}
					}
					if (!c.Fin())
						return false;
					doc.aTerrain = true;
				} else if (mot == "murs") {
					if (!c.Mot("ext") || !c.Nombre(doc.murExt, "l'épaisseur des murs") || !c.Mot("int") ||
						!c.Nombre(doc.murInt, "l'épaisseur des cloisons") || !c.Fin())
						return false;
					if (doc.murExt <= 0 || doc.murInt <= 0)
						return c.Echec("les épaisseurs des murs et des cloisons doivent être positives");
				} else if (mot == "acrotere") {
					// (FORMES-3, version 3) la hauteur des acrotères des toits plats ; 0 : aucun
					if (doc.version < 3)
						return c.Echec("« acrotere » demande la version 3 du format (« nkplan 3 » en tête)");
					if (doc.aAcrotere)
						return c.Echec("« acrotere » est écrit deux fois");
					if (!c.Nombre(doc.acrotere, "la hauteur des acrotères") || !c.Fin())
						return false;
					if (doc.acrotere < 0)
						return c.Echec("la hauteur des acrotères ne peut pas être négative");
					doc.aAcrotere = true;
				} else if (mot == "ouverts") {
					if (doc.aOuverts)
						return c.Echec("« ouverts » est écrit deux fois");
					while (!c.Fini()) {
						NkString ty;
						if (!c.Ident(ty, "un type ouvert"))
							return false;
						for (nk_size i = 0; i < doc.ouverts.Size(); ++i)
							if (doc.ouverts[i] == ty)
								return c.Echec(NkString("le type « ") + ty + " » est cité deux fois dans « ouverts »");
						doc.ouverts.PushBack(ty);
					}
					if (doc.ouverts.Empty())
						return c.Manque("au moins un type de pièce");
					doc.aOuverts = true;
				} else if (mot == "besoin" || mot == "regle") {
					NkPlanValeur v;
					if (!c.Ident(v.cle, mot == "besoin" ? "le besoin" : "la règle"))
						return false;
					while (!c.Fini()) {
						nk_int64 x = 0;
						if (!c.Nombre(x, v.cle.CStr()))
							return false;
						v.nombres.PushBack(x);
					}
					if (v.nombres.Empty())
						return c.Echec(NkString("« ") + v.cle + " » n'a pas de valeur");
					NkVector<NkPlanValeur> &liste = mot == "besoin" ? doc.besoins : doc.regles;
					for (nk_size i = 0; i < liste.Size(); ++i)
						if (liste[i].cle == v.cle)
							return c.Echec(NkString("« ") + v.cle + " » est écrit deux fois");
					liste.PushBack(v);
				} else if (mot == "batiment") {
					if (niv >= 0 && !VerifierNiveau(doc.batiments[static_cast<nk_size>(bat)].niveaux[static_cast<nk_size>(niv)], doc.murExt, err))
						return false;
					NkPlanBatiment b;
					if (!c.Ident(b.id, "le bâtiment") || !c.Texte(b.nom, "le nom du bâtiment"))
						return false;
					if (c.Si("emprise")) {
						if (!c.Rect(b.emprise, "l'emprise"))
							return false;
						b.aEmprise = true;
					}
					if (!c.Fin())
						return false;
					for (nk_size i = 0; i < doc.batiments.Size(); ++i)
						if (doc.batiments[i].id == b.id)
							return c.Echec(NkString("le bâtiment « ") + b.id + " » existe déjà");
					doc.batiments.PushBack(b);
					bat = static_cast<nk_int32>(doc.batiments.Size()) - 1;
					niv = -1;
				} else if (mot == "niveau") {
					if (bat < 0)
						return c.Echec("« niveau » hors d'un bâtiment (écrire « batiment » avant)");
					NkPlanBatiment &b = doc.batiments[static_cast<nk_size>(bat)];
					if (niv >= 0 && !VerifierNiveau(b.niveaux[static_cast<nk_size>(niv)], doc.murExt, err))
						return false;
					NkPlanNiveau nv;
					if (!c.Ident(nv.id, "le niveau") || !c.Texte(nv.nom, "le nom du niveau") || !c.Mot("court") ||
						!c.Texte(nv.court, "le nom court") || !c.Mot("z") || !c.Nombre(nv.z, "l'altitude") || !c.Mot("h") ||
						!c.Nombre(nv.h, "la hauteur d'étage") || !c.Fin())
						return false;
					if (nv.h <= 0)
						return c.Echec("la hauteur d'étage doit être positive");
					for (nk_size i = 0; i < b.niveaux.Size(); ++i)
						if (b.niveaux[i].id == nv.id)
							return c.Echec(NkString("le niveau « ") + nv.id + " » existe déjà dans « " + b.id + " »");
					b.niveaux.PushBack(nv);
					niv = static_cast<nk_int32>(b.niveaux.Size()) - 1;
				} else if (mot == "piece" || mot == "sans_mur" || mot == "muret" || mot == "plein" || mot == "porte" ||
						   mot == "fenetre" || mot == "cote" || mot == "forme" || mot == "ouverture" || mot == "hauteur_mur") {
					if (niv < 0)
						return c.Echec(NkString("« ") + mot + " » hors d'un niveau (écrire « niveau » avant)");
					NkPlanNiveau &nv = doc.batiments[static_cast<nk_size>(bat)].niveaux[static_cast<nk_size>(niv)];
					if ((mot == "forme" || mot == "ouverture") && doc.version < 3)
						return c.Echec(NkString("« ") + mot + " » demande la version 3 du format (« nkplan 3 » en tête)");
					if (mot == "forme") {
						NkPlanForme fo;
						fo.ligne = numero;
						if (!LireForme(c, nv, fo))
							return false;
						nv.formes.PushBack(fo);
					} else if (mot == "ouverture") {
						NkPlanOuvertureCourbe oc;
						oc.ligne = numero;
						if (!LireOuvertureCourbe(c, oc))
							return false;
						nv.ouverturesCourbes.PushBack(oc);
					} else if (mot == "piece") {
						NkPlanPiece q;
						q.ligne = numero;
						if (!c.Ident(q.id, "la pièce") || !c.Ident(q.type, "le type de pièce") || !c.Texte(q.nom, "le nom de la pièce"))
							return false;
						if (q.id == "dehors")
							return c.Echec("« dehors » est réservé à l'extérieur : ce n'est pas un nom de pièce");
						while (c.Si("rect")) {
							NkPlanRect r;
							if (!c.Rect(r, "le rectangle"))
								return false;
							q.rects.PushBack(r);
						}
						if (q.rects.Empty())
							return c.Echec(NkString("la pièce « ") + q.id + " » n'a aucun rectangle (« rect x0 y0 x1 y1 »)");
						while (!c.Fini()) {
							if (c.Si("etiquette")) {
								if (!c.Nombre(q.etiquette.x, "l'étiquette") || !c.Nombre(q.etiquette.y, "l'étiquette"))
									return false;
								q.aEtiquette = true;
							} else if (c.Si("chambre")) {
								if (!c.Ident(q.chambre, "la chambre"))
									return false;
							} else if (c.Si("wc")) {
								q.wc = true;
							} else if (c.Si("courbe")) {
								if (!c.Ident(q.courbe, "la courbe"))
									return false;
							} else if (c.Si("logement")) {
								if (!c.Ident(q.logement, "le logement"))
									return false;
							} else if (c.Si("matiere")) {
								if (!c.Ident(q.matiere, "la matière"))
									return false;
							} else if (c.Si("muet")) {
								q.muet = true;
							} else if (doc.version >= 2 && c.Si("monte")) {
								if (c.Fini())
									return c.Echec(NkString("le sens de montée manque après « monte » (+x, -x, +y ou -y)"));
								const NkString s = t[c.i].texte;
								if (!(s == "+x" || s == "-x" || s == "+y" || s == "-y"))
									return c.Echec(NkString("sens de montée « ") + s + " » inconnu (+x, -x, +y ou -y)");
								q.monte = s;
								++c.i;
							} else if (doc.version < 2 && !c.Fini() && t[c.i].texte == "monte") {
								return c.Echec(NkString("« monte » demande la version 2 du format (« nkplan 2 » en tête)"));
							} else if (laxiste) {
								++c.i;
							} else
								return c.Echec(NkString("mot inconnu « ") + t[c.i].texte + " » dans la pièce « " + q.id + " »");
						}
						if (NkPlanPieceIndex(nv, q.id) >= 0)
							return c.Echec(NkString("la pièce « ") + q.id + " » existe déjà dans le niveau « " + nv.id + " »");
						nv.pieces.PushBack(q);
					} else if (mot == "sans_mur" || mot == "muret") {
						NkPlanPaire p;
						p.ligne = numero;
						if (!c.Ident(p.a, "la première pièce") || !c.Ident(p.b, "la seconde pièce") || !c.Fin())
							return false;
						(mot == "muret" ? nv.murets : nv.sansMur).PushBack(p);
					} else if (mot == "hauteur_mur") {
						if (doc.version < 4)
							return c.Echec("« hauteur_mur » demande la version 4 du format (« nkplan 4 » en tête)");
						NkPlanHauteurMur m;
						m.ligne = numero;
						if (!c.Sens(m.sens) || !c.Nombre(m.pos, "la position") || !c.Nombre(m.de, "le début") || !c.Nombre(m.a, "la fin") ||
							!c.Nombre(m.h, "la hauteur") || !c.Fin())
							return false;
						if (m.a <= m.de || m.h <= 0)
							return c.Echec("« hauteur_mur » : une étendue et une hauteur positives");
						nv.hauteursMurs.PushBack(m);
					} else if (mot == "plein") {
						NkPlanPlein p;
						p.ligne = numero;
						if (!c.Ident(p.piece, "la pièce") || !c.Sens(p.sens) || !c.Nombre(p.pos, "la position") || !c.Fin())
							return false;
						nv.pleins.PushBack(p);
					} else if (mot == "porte") {
						NkPlanPorte d;
						d.ligne = numero;
						if (!c.Ident(d.type, "le type de porte") || !c.Mot("entre") || !c.Ident(d.a, "la première pièce") ||
							!c.Ident(d.b, "la seconde pièce") || !c.Mot("mur") || !c.Sens(d.sens) || !c.Mot("pos") ||
							!c.Nombre(d.pos, "la position") || !c.Mot("centre") || !c.Nombre(d.centre, "le centre") ||
							!c.Mot("largeur") || !c.Nombre(d.largeur, "la largeur"))
							return false;
						if (d.largeur <= 0)
							return c.Echec("la largeur d'une porte doit être positive");
						while (!c.Fini()) {
							if (c.Si("vers")) {
								if (!c.Ident(d.vers, "le sens d'ouverture"))
									return false;
							} else if (c.Si("charniere")) {
								if (!c.Ident(d.charniere, "la charnière"))
									return false;
								if (!(d.charniere == "min") && !(d.charniere == "max"))
									return c.Echec(NkString("la charnière est « min » ou « max », pas « ") + d.charniere + " »");
							} else if (c.Si("nom")) {
								if (!c.Texte(d.nom, "le nom de la porte"))
									return false;
							} else if (c.Si("cle")) {
								d.cle = true;
							} else if (c.Si("public")) {
								d.publique = true;
							} else if (laxiste) {
								++c.i;
							} else
								return c.Echec(NkString("mot inconnu « ") + t[c.i].texte + " » dans une porte");
						}
						nv.portes.PushBack(d);
					} else if (mot == "fenetre") {
						NkPlanFenetre f;
						f.ligne = numero;
						if (!c.Ident(f.piece, "la pièce") || !c.Mot("mur") || !c.Sens(f.sens) || !c.Mot("pos") ||
							!c.Nombre(f.pos, "la position") || !c.Mot("centre") || !c.Nombre(f.centre, "le centre") ||
							!c.Mot("largeur") || !c.Nombre(f.largeur, "la largeur") || !c.Mot("allege") ||
							!c.Nombre(f.allege, "l'allège") || !c.Mot("hauteur") || !c.Nombre(f.hauteur, "la hauteur"))
							return false;
						if (f.largeur <= 0 || f.hauteur <= 0)
							return c.Echec("une fenêtre doit avoir une largeur et une hauteur positives");
						while (!c.Fini()) {
							if (c.Si("vers")) {
								if (!c.Ident(f.vers, "ce sur quoi elle donne"))
									return false;
							} else if (c.Si("nom")) {
								if (!c.Texte(f.nom, "le nom de la fenêtre"))
									return false;
							} else if (laxiste) {
								++c.i;
							} else
								return c.Echec(NkString("mot inconnu « ") + t[c.i].texte + " » dans une fenêtre");
						}
						nv.fenetres.PushBack(f);
					} else { // cote
						NkPlanCote k;
						if (!c.Nombre(k.a.x, "la cote") || !c.Nombre(k.a.y, "la cote") || !c.Nombre(k.b.x, "la cote") ||
							!c.Nombre(k.b.y, "la cote") || !c.Mot("decalage") || !c.Nombre(k.decalage, "le décalage"))
							return false;
						if (!c.Fini() && !c.Texte(k.texte, "le texte de la cote"))
							return false;
						if (!c.Fin())
							return false;
						nv.cotes.PushBack(k);
					}
				} else if (laxiste) {
					continue; // contre-épreuve : un mot inconnu passe en silence
				} else
					return c.Echec(NkString("mot inconnu « ") + mot + " » (attendus : titre, etat, date, terrain, murs, ouverts, besoin, "
														   "regle, batiment, niveau, piece, sans_mur, muret, plein, porte, fenetre, cote, forme, ouverture)");
			}
			if (!entete) {
				err.ligne = 0;
				err.message = "le fichier est vide : l'en-tête « nkplan 1 » manque";
				return false;
			}
			if (niv >= 0 && !VerifierNiveau(doc.batiments[static_cast<nk_size>(bat)].niveaux[static_cast<nk_size>(niv)], doc.murExt, err))
				return false;
			return true;
		}

		// =============================================================================
		// Écriture (la forme canonique)
		// =============================================================================
		NkString NkPlanEcrire(const NkPlanDocument &doc) {
			const bool oublieSens = NkPlanMutationActive() == NkPlanMutation::NK_ECRIVAIN_OUBLIE_SENS;
			NkString o;
			o.Append("nkplan ");
			// la version du document, sauf si une pièce porte « monte » (version 2) ; première version : NK_PLAN_VERSION
			nk_int32 version = doc.version >= 1 && doc.version <= NK_PLAN_VERSION ? doc.version : NK_PLAN_VERSION;
			// (version 3) une forme ou une ouverture courbe fait passer à 3 ; « monte » ne fait plus redescendre une 3 à 2
			// (avant : « version = 2 » sans condition, quand il n'y avait que deux versions)
			for (nk_size b = 0; b < doc.batiments.Size(); ++b)
				for (nk_size k = 0; k < doc.batiments[b].niveaux.Size(); ++k) {
					const NkPlanNiveau &nv = doc.batiments[b].niveaux[k];
					for (nk_size i = 0; i < nv.pieces.Size(); ++i)
						if (!nv.pieces[i].monte.Empty() && version < 2)
							version = 2;
					if ((!nv.formes.Empty() || !nv.ouverturesCourbes.Empty()) && version < 3)
						version = 3;
					if (!nv.hauteursMurs.Empty())
						version = 4;
				}
			o.Append(Entier(version));
			o.Append('\n');
			if (!doc.titre.Empty()) {
				o.Append("titre ");
				Echapper(o, doc.titre);
				o.Append('\n');
			}
			if (!doc.etat.Empty()) {
				o.Append("etat ");
				Echapper(o, doc.etat);
				o.Append('\n');
			}
			if (!doc.date.Empty()) {
				o.Append("date ");
				Echapper(o, doc.date);
				o.Append('\n');
			}
			if (doc.aTerrain) {
				const NkPlanTerrain &t = doc.terrain;
				o += NkString("terrain largeur ") + N(t.largeur) + " profondeur " + N(t.profondeur) + " rue " + N(t.rue) +
					 " nord " + N(t.nord);
				// (FORMES-3) le côté de la rue et son segment, seulement s'ils ont été lus (les plans d'avant restent égaux)
				if (!t.coteRue.Empty())
					o += NkString(" cote_rue ") + t.coteRue;
				if (t.aSegmentRue)
					o += NkString(" de ") + N(t.rueDe) + " a " + N(t.rueA);
				o.Append('\n');
			}
			o += NkString("murs ext ") + N(doc.murExt) + " int " + N(doc.murInt) + "\n";
			if (doc.aAcrotere)
				o += NkString("acrotere ") + N(doc.acrotere) + "\n";
			if (doc.aOuverts) {
				o.Append("ouverts");
				for (nk_size i = 0; i < doc.ouverts.Size(); ++i)
					o += NkString(" ") + doc.ouverts[i];
				o.Append('\n');
			}
			for (int liste = 0; liste < 2; ++liste) {
				const NkVector<NkPlanValeur> &L = liste == 0 ? doc.besoins : doc.regles;
				for (nk_size i = 0; i < L.Size(); ++i) {
					o += NkString(liste == 0 ? "besoin " : "regle ") + L[i].cle;
					for (nk_size k = 0; k < L[i].nombres.Size(); ++k)
						o += NkString(" ") + N(L[i].nombres[k]);
					o.Append('\n');
				}
			}
			for (nk_size ib = 0; ib < doc.batiments.Size(); ++ib) {
				const NkPlanBatiment &b = doc.batiments[ib];
				o += NkString("batiment ") + b.id + " ";
				Echapper(o, b.nom);
				if (b.aEmprise)
					o += NkString(" emprise ") + N(b.emprise.x0) + " " + N(b.emprise.y0) + " " + N(b.emprise.x1) + " " +
						 N(b.emprise.y1);
				o.Append('\n');
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					o += NkString("  niveau ") + n.id + " ";
					Echapper(o, n.nom);
					o.Append(" court ");
					Echapper(o, n.court);
					o += NkString(" z ") + N(n.z) + " h " + N(n.h) + "\n";
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						o += NkString("    piece ") + q.id + " " + q.type + " ";
						Echapper(o, q.nom);
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &r = q.rects[k];
							o += NkString(" rect ") + N(r.x0) + " " + N(r.y0) + " " + N(r.x1) + " " + N(r.y1);
						}
						if (q.aEtiquette)
							o += NkString(" etiquette ") + N(q.etiquette.x) + " " + N(q.etiquette.y);
						if (!q.chambre.Empty())
							o += NkString(" chambre ") + q.chambre;
						if (q.wc)
							o.Append(" wc");
						if (!q.courbe.Empty())
							o += NkString(" courbe ") + q.courbe;
						if (!q.logement.Empty())
							o += NkString(" logement ") + q.logement;
						if (!q.matiere.Empty())
							o += NkString(" matiere ") + q.matiere;
						if (q.muet)
							o.Append(" muet");
						if (!q.monte.Empty())
							o += NkString(" monte ") + q.monte;
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.sansMur.Size(); ++i)
						o += NkString("    sans_mur ") + n.sansMur[i].a + " " + n.sansMur[i].b + "\n";
					for (nk_size i = 0; i < n.murets.Size(); ++i)
						o += NkString("    muret ") + n.murets[i].a + " " + n.murets[i].b + "\n";
					for (nk_size i = 0; i < n.pleins.Size(); ++i)
						o += NkString("    plein ") + n.pleins[i].piece + " " + SensTexte(n.pleins[i].sens) + " " +
							 N(n.pleins[i].pos) + "\n";
					for (nk_size i = 0; i < n.hauteursMurs.Size(); ++i) {
						const NkPlanHauteurMur &m = n.hauteursMurs[i];
						o += NkString("    hauteur_mur ") + SensTexte(m.sens) + " " + N(m.pos) + " " + N(m.de) + " " + N(m.a) + " " + N(m.h) + "\n";
					}
					for (nk_size i = 0; i < n.portes.Size(); ++i) {
						const NkPlanPorte &d = n.portes[i];
						o += NkString("    porte ") + d.type + " entre " + d.a + " " + d.b + " mur " + SensTexte(d.sens) +
							 " pos " + N(d.pos) + " centre " + N(d.centre) + " largeur " + N(d.largeur);
						if (!d.vers.Empty() && !oublieSens)
							o += NkString(" vers ") + d.vers;
						if (!d.charniere.Empty())
							o += NkString(" charniere ") + d.charniere;
						if (!d.nom.Empty()) {
							o.Append(" nom ");
							Echapper(o, d.nom);
						}
						if (d.cle)
							o.Append(" cle");
						if (d.publique)
							o.Append(" public");
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.fenetres.Size(); ++i) {
						const NkPlanFenetre &f = n.fenetres[i];
						o += NkString("    fenetre ") + f.piece + " mur " + SensTexte(f.sens) + " pos " + N(f.pos) +
							 " centre " + N(f.centre) + " largeur " + N(f.largeur) + " allege " + N(f.allege) +
							 " hauteur " + N(f.hauteur);
						if (!f.vers.Empty())
							o += NkString(" vers ") + f.vers;
						if (!f.nom.Empty()) {
							o.Append(" nom ");
							Echapper(o, f.nom);
						}
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.cotes.Size(); ++i) {
						const NkPlanCote &k = n.cotes[i];
						o += NkString("    cote ") + N(k.a.x) + " " + N(k.a.y) + " " + N(k.b.x) + " " + N(k.b.y) +
							 " decalage " + N(k.decalage);
						if (!k.texte.Empty()) {
							o.Append(' ');
							Echapper(o, k.texte);
						}
						o.Append('\n');
					}
					// (version 3) les formes, puis les ouvertures dans les murs courbes
					const bool oublieEp = NkPlanMutationActive() == NkPlanMutation::NK_FORME_ECRIVAIN_OUBLIE;
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &f = n.formes[i];
						o += NkString("    forme ") + f.id + " ";
						switch (f.genre) {
						case NkPlanGenreForme::NK_SALLE_CERCLE:
						case NkPlanGenreForme::NK_SALLE_POLY:
							o += NkString("salle ") + f.type + " ";
							Echapper(o, f.nom);
							if (f.genre == NkPlanGenreForme::NK_SALLE_CERCLE) // (FORMES-2) « sphere » ou « cercle »
								o += NkString(f.sphere ? " sphere " : " cercle ") + N(f.cx) + " " + N(f.cy) + " " + N(f.r);
							else {
								o.Append(" poly");
								for (nk_size k = 0; k < f.points.Size(); ++k)
									o += NkString(" ") + N(f.points[k].x) + " " + N(f.points[k].y);
							}
							break;
						case NkPlanGenreForme::NK_MUR_ARC:
							o += NkString("mur arc ") + N(f.cx) + " " + N(f.cy) + " " + N(f.r) + " " + N(f.a0) + " " + N(f.a1);
							break;
						case NkPlanGenreForme::NK_COLONNE:
						case NkPlanGenreForme::NK_COUPOLE:
							o += NkString(f.genre == NkPlanGenreForme::NK_COLONNE ? "colonne " : "coupole ") + N(f.cx) + " " + N(f.cy) +
								 " " + N(f.r);
							break;
						case NkPlanGenreForme::NK_TOIT_DEUX_PANS:
						case NkPlanGenreForme::NK_TOIT_QUATRE_PANS:
							o += NkString(f.genre == NkPlanGenreForme::NK_TOIT_DEUX_PANS ? "toit deux_pans " : "toit quatre_pans ") +
								 N(f.rect.x0) + " " + N(f.rect.y0) + " " + N(f.rect.x1) + " " + N(f.rect.y1) + " pente " + N(f.pente);
							if (f.genre == NkPlanGenreForme::NK_TOIT_DEUX_PANS)
								o += f.faitage == NkPlanSens::NK_H ? " faitage x" : " faitage y";
							break;
						case NkPlanGenreForme::NK_TOIT_VOUTE: // (FORMES-2)
							o += NkString("toit voute ") + N(f.rect.x0) + " " + N(f.rect.y0) + " " + N(f.rect.x1) + " " + N(f.rect.y1) +
								 (f.faitage == NkPlanSens::NK_H ? " faitage x" : " faitage y");
							break;
						case NkPlanGenreForme::NK_ESCALIER_TOURNANT:
							o += NkString("escalier tournant ") + N(f.cx) + " " + N(f.cy) + " " + N(f.r) + " " + N(f.r2) + " depart " +
								 N(f.a0) + " tour " + N(f.a1) + " marches " + Entier(f.marches);
							break;
						}
						if (f.epaisseur > 0 && !oublieEp)
							o += NkString(" ep ") + N(f.epaisseur);
						if (f.hauteur > 0)
							o += NkString(" h ") + N(f.hauteur);
						if (f.debord > 0)
							o += NkString(" debord ") + N(f.debord);
						if (!f.logement.Empty())
							o += NkString(" logement ") + f.logement;
						if (!f.matiere.Empty())
							o += NkString(" matiere ") + f.matiere;
						if (f.muet)
							o.Append(" muet");
						o.Append('\n');
					}
					for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
						const NkPlanOuvertureCourbe &q = n.ouverturesCourbes[i];
						// (FORMES-2) une salle polygonale : « cote k centre c » à la place de « angle a »
						o += NkString("    ouverture ") + (q.porte ? NkString("porte ") + q.type : NkString("fenetre")) + " sur " + q.forme +
							 (q.cote > 0 ? NkString(" cote ") + N(static_cast<nk_int64>(q.cote) * NK_PLAN_PAR_METRE) + " centre " + N(q.centre)
										 : NkString(" angle ") + N(q.angle)) +
							 " largeur " + N(q.largeur);
						if (!q.porte)
							o += NkString(" allege ") + N(q.allege) + " hauteur " + N(q.hauteur);
						else if (q.hauteur > 0)
							o += NkString(" hauteur ") + N(q.hauteur);
						if (!q.vers.Empty())
							o += NkString(" vers ") + q.vers;
						if (!q.nom.Empty()) {
							o.Append(" nom ");
							Echapper(o, q.nom);
						}
						o.Append('\n');
					}
				}
			}
			return o;
		}

		bool NkPlanLireFichier(const char *chemin, NkPlanDocument &doc, NkPlanErreur &err) {
			if (!NkFile::Exists(chemin)) {
				err.ligne = 0;
				err.message = NkString("le fichier « ") + chemin + " » n'existe pas";
				return false;
			}
			const NkVector<nk_uint8> o = NkFile::ReadAllBytes(chemin);
			return NkPlanLire(reinterpret_cast<const char *>(o.Data()), o.Size(), doc, err);
		}

		bool NkPlanEcrireFichier(const char *chemin, const NkPlanDocument &doc) {
			const NkString s = NkPlanEcrire(doc);
			NkVector<nk_uint8> o;
			o.Resize(s.Length());
			const char *p = s.CStr();
			for (nk_size i = 0; i < s.Length(); ++i)
				o[i] = static_cast<nk_uint8>(p[i]);
			return NkFile::WriteAllBytes(chemin, o);
		}

		// =============================================================================
		// Égalité (tout ce qui s'écrit)
		// =============================================================================
		namespace {
			bool RectEgal(const NkPlanRect &a, const NkPlanRect &b) {
				return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1;
			}
			bool ValeursEgales(const NkVector<NkPlanValeur> &a, const NkVector<NkPlanValeur> &b) {
				if (a.Size() != b.Size())
					return false;
				for (nk_size i = 0; i < a.Size(); ++i) {
					if (!(a[i].cle == b[i].cle) || a[i].nombres.Size() != b[i].nombres.Size())
						return false;
					for (nk_size k = 0; k < a[i].nombres.Size(); ++k)
						if (a[i].nombres[k] != b[i].nombres[k])
							return false;
				}
				return true;
			}
			bool PiecesEgales(const NkPlanPiece &a, const NkPlanPiece &b) {
				if (!(a.id == b.id) || !(a.type == b.type) || !(a.nom == b.nom) || a.rects.Size() != b.rects.Size() ||
					a.aEtiquette != b.aEtiquette || !(a.chambre == b.chambre) || a.wc != b.wc || !(a.courbe == b.courbe) ||
					!(a.logement == b.logement) || !(a.matiere == b.matiere) || a.muet != b.muet || !(a.monte == b.monte))
					return false;
				if (a.aEtiquette && (a.etiquette.x != b.etiquette.x || a.etiquette.y != b.etiquette.y))
					return false;
				for (nk_size k = 0; k < a.rects.Size(); ++k)
					if (!RectEgal(a.rects[k], b.rects[k]))
						return false;
				return true;
			}
			bool PortesEgales(const NkPlanPorte &a, const NkPlanPorte &b) {
				return a.type == b.type && a.a == b.a && a.b == b.b && a.sens == b.sens && a.pos == b.pos &&
					   a.centre == b.centre && a.largeur == b.largeur && a.vers == b.vers && a.charniere == b.charniere &&
					   a.nom == b.nom && a.cle == b.cle && a.publique == b.publique;
			}
			bool FenetresEgales(const NkPlanFenetre &a, const NkPlanFenetre &b) {
				return a.piece == b.piece && a.sens == b.sens && a.pos == b.pos && a.centre == b.centre &&
					   a.largeur == b.largeur && a.allege == b.allege && a.hauteur == b.hauteur && a.vers == b.vers &&
					   a.nom == b.nom;
			}
		} // namespace

		bool NkPlanEgaux(const NkPlanDocument &a, const NkPlanDocument &b, NkString &ou) {
			ou = NkString();
			if (!(a.titre == b.titre) || !(a.etat == b.etat) || !(a.date == b.date)) {
				ou = "titre, état ou date";
				return false;
			}
			if (a.aTerrain != b.aTerrain || a.terrain.largeur != b.terrain.largeur ||
				a.terrain.profondeur != b.terrain.profondeur || a.terrain.rue != b.terrain.rue || a.terrain.nord != b.terrain.nord ||
				!(a.terrain.coteRue == b.terrain.coteRue) || a.terrain.aSegmentRue != b.terrain.aSegmentRue || a.terrain.rueDe != b.terrain.rueDe ||
				a.terrain.rueA != b.terrain.rueA) {
				ou = "terrain";
				return false;
			}
			if (a.aAcrotere != b.aAcrotere || a.acrotere != b.acrotere) {
				ou = "acrotere";
				return false;
			}
			if (a.murExt != b.murExt || a.murInt != b.murInt) {
				ou = "épaisseurs des murs";
				return false;
			}
			bool ouvertsEgaux = a.aOuverts == b.aOuverts && a.ouverts.Size() == b.ouverts.Size();
			for (nk_size i = 0; ouvertsEgaux && i < a.ouverts.Size(); ++i)
				ouvertsEgaux = a.ouverts[i] == b.ouverts[i];
			if (!ouvertsEgaux) {
				ou = "types ouverts";
				return false;
			}
			if (!ValeursEgales(a.besoins, b.besoins)) {
				ou = "programme (besoins)";
				return false;
			}
			if (!ValeursEgales(a.regles, b.regles)) {
				ou = "règles";
				return false;
			}
			if (a.batiments.Size() != b.batiments.Size()) {
				ou = "nombre de bâtiments";
				return false;
			}
			for (nk_size ib = 0; ib < a.batiments.Size(); ++ib) {
				const NkPlanBatiment &A = a.batiments[ib], &B = b.batiments[ib];
				const NkString lieu = NkString("batiment ") + A.id;
				if (!(A.id == B.id) || !(A.nom == B.nom) || A.aEmprise != B.aEmprise ||
					(A.aEmprise && !RectEgal(A.emprise, B.emprise)) || A.niveaux.Size() != B.niveaux.Size()) {
					ou = lieu;
					return false;
				}
				for (nk_size in = 0; in < A.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = A.niveaux[in], &m = B.niveaux[in];
					const NkString l2 = lieu + ", niveau " + n.id;
					if (!(n.id == m.id) || !(n.nom == m.nom) || !(n.court == m.court) || n.z != m.z || n.h != m.h) {
						ou = l2;
						return false;
					}
					if (n.pieces.Size() != m.pieces.Size()) {
						ou = l2 + " : nombre de pièces";
						return false;
					}
					for (nk_size i = 0; i < n.pieces.Size(); ++i)
						if (!PiecesEgales(n.pieces[i], m.pieces[i])) {
							ou = l2 + ", piece " + n.pieces[i].id;
							return false;
						}
					if (n.sansMur.Size() != m.sansMur.Size() || n.murets.Size() != m.murets.Size() ||
						n.pleins.Size() != m.pleins.Size()) {
						ou = l2 + " : sans_mur, muret ou plein";
						return false;
					}
					for (nk_size i = 0; i < n.sansMur.Size(); ++i)
						if (!(n.sansMur[i].a == m.sansMur[i].a) || !(n.sansMur[i].b == m.sansMur[i].b)) {
							ou = l2 + " : sans_mur";
							return false;
						}
					for (nk_size i = 0; i < n.murets.Size(); ++i)
						if (!(n.murets[i].a == m.murets[i].a) || !(n.murets[i].b == m.murets[i].b)) {
							ou = l2 + " : muret";
							return false;
						}
					for (nk_size i = 0; i < n.pleins.Size(); ++i)
						if (!(n.pleins[i].piece == m.pleins[i].piece) || n.pleins[i].sens != m.pleins[i].sens ||
							n.pleins[i].pos != m.pleins[i].pos) {
							ou = l2 + " : plein";
							return false;
						}
					bool hauteurs = n.hauteursMurs.Size() == m.hauteursMurs.Size();
					for (nk_size i = 0; i < n.hauteursMurs.Size() && hauteurs; ++i) {
						const NkPlanHauteurMur &p = n.hauteursMurs[i], &q = m.hauteursMurs[i];
						hauteurs = p.sens == q.sens && p.pos == q.pos && p.de == q.de && p.a == q.a && p.h == q.h;
					}
					if (!hauteurs) {
						ou = l2 + " : hauteur_mur";
						return false;
					}
					if (n.portes.Size() != m.portes.Size()) {
						ou = l2 + " : nombre de portes";
						return false;
					}
					for (nk_size i = 0; i < n.portes.Size(); ++i)
						if (!PortesEgales(n.portes[i], m.portes[i])) {
							ou = l2 + " : porte " + Entier(static_cast<nk_int64>(i + 1));
							return false;
						}
					if (n.fenetres.Size() != m.fenetres.Size()) {
						ou = l2 + " : nombre de fenêtres";
						return false;
					}
					for (nk_size i = 0; i < n.fenetres.Size(); ++i)
						if (!FenetresEgales(n.fenetres[i], m.fenetres[i])) {
							ou = l2 + " : fenetre " + Entier(static_cast<nk_int64>(i + 1));
							return false;
						}
					if (n.cotes.Size() != m.cotes.Size()) {
						ou = l2 + " : nombre de cotes";
						return false;
					}
					for (nk_size i = 0; i < n.cotes.Size(); ++i) {
						const NkPlanCote &x = n.cotes[i], &y = m.cotes[i];
						if (x.a.x != y.a.x || x.a.y != y.a.y || x.b.x != y.b.x || x.b.y != y.b.y || x.decalage != y.decalage ||
							!(x.texte == y.texte)) {
							ou = l2 + " : cote " + Entier(static_cast<nk_int64>(i + 1));
							return false;
						}
					}
					// (version 3)
					if (n.formes.Size() != m.formes.Size()) {
						ou = l2 + " : nombre de formes";
						return false;
					}
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &x = n.formes[i], &y = m.formes[i];
						bool egal = x.id == y.id && x.genre == y.genre && x.type == y.type && x.nom == y.nom && x.logement == y.logement &&
									x.matiere == y.matiere && x.muet == y.muet && x.points.Size() == y.points.Size() && x.cx == y.cx &&
									x.cy == y.cy && x.r == y.r && x.r2 == y.r2 && x.a0 == y.a0 && x.a1 == y.a1 &&
									x.epaisseur == y.epaisseur && x.hauteur == y.hauteur && x.rect.x0 == y.rect.x0 &&
									x.rect.y0 == y.rect.y0 && x.rect.x1 == y.rect.x1 && x.rect.y1 == y.rect.y1 && x.pente == y.pente &&
									x.faitage == y.faitage && x.debord == y.debord && x.marches == y.marches && x.sphere == y.sphere;
						for (nk_size k = 0; egal && k < x.points.Size(); ++k)
							egal = x.points[k].x == y.points[k].x && x.points[k].y == y.points[k].y;
						if (!egal) {
							ou = l2 + ", forme " + x.id;
							return false;
						}
					}
					if (n.ouverturesCourbes.Size() != m.ouverturesCourbes.Size()) {
						ou = l2 + " : nombre d'ouvertures courbes";
						return false;
					}
					for (nk_size i = 0; i < n.ouverturesCourbes.Size(); ++i) {
						const NkPlanOuvertureCourbe &x = n.ouverturesCourbes[i], &y = m.ouverturesCourbes[i];
						if (!(x.forme == y.forme) || x.porte != y.porte || !(x.type == y.type) || x.angle != y.angle ||
							x.largeur != y.largeur || x.allege != y.allege || x.hauteur != y.hauteur || !(x.vers == y.vers) ||
							!(x.nom == y.nom) || x.cote != y.cote || x.centre != y.centre) {
							ou = l2 + " : ouverture courbe " + Entier(static_cast<nk_int64>(i + 1));
							return false;
						}
					}
				}
			}
			return true;
		}

	} // namespace plan
} // namespace nkentseu
