// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanElevations.cpp — les façades et les coupes (voir l'en-tête). Tout est en entiers : la maquette en
// demi-unités (0,05 mm), la feuille en centièmes de millimètre. Une vue est une projection orthogonale : U, la
// position le long de la vue (de gauche à droite pour qui regarde), Z, la hauteur, et la profondeur, qui ordonne
// les boîtes de la plus lointaine à la plus proche (l'algorithme du peintre, exact ici : deux boîtes disjointes et
// alignées sur les axes qui se recouvrent en projection sont l'une devant l'autre).
// La charte reprend le prototype Python des coupes et façades (coupes_facades.py, 27/11/2026) : le sol #EFE6D6, la
// ligne du sol #5A4A32, l'enduit #F4F1EA, les vitrages #BFD9EE, la porte d'entrée #8A6A4A, les dalles #BDB6A6, les
// pièces coupées teintées par usage à 0,55, les cotes de niveau à gauche.
// =============================================================================
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanFeuille.h"
#include "NKPlan/NkPlanFormes.h"

namespace nkentseu {
	namespace plan {
		using namespace feuille;

		namespace {
			// ---------------- la mise en page (centièmes de mm)
			static constexpr nk_int64 kGauche = 1300, kHaut = 3000; // le coin de la zone des vues
			static constexpr nk_int64 kMargeG = 3200, kMargeD = 400, kMargeH = 900, kMargeB = 1000;
			static constexpr nk_int64 kSolProfond = 12000; // 0,60 m de terre dessinée sous le sol fini (demi-unités)
			static constexpr nk_int64 kSolDeborde = 30000; // le sol déborde de 1,50 m de chaque côté (demi-unités)

			/// L'étendue des boîtes d'un bâtiment (demi-unités).
			struct Etendue {
				nk_int64 x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
				bool vide = true;
				void Ajouter(const NkPlanBoite &b) {
					if (vide) {
						x0 = b.x0, y0 = b.y0, z0 = b.z0, x1 = b.x1, y1 = b.y1, z1 = b.z1;
						vide = false;
						return;
					}
					x0 = b.x0 < x0 ? b.x0 : x0;
					y0 = b.y0 < y0 ? b.y0 : y0;
					z0 = b.z0 < z0 ? b.z0 : z0;
					x1 = b.x1 > x1 ? b.x1 : x1;
					y1 = b.y1 > y1 ? b.y1 : y1;
					z1 = b.z1 > z1 ? b.z1 : z1;
				}
				/// (version 3) un sommet de solide
				void Ajouter(const NkPlanSommet3 &p) {
					NkPlanBoite b;
					b.x0 = b.x1 = p.x;
					b.y0 = b.y1 = p.y;
					b.z0 = b.z1 = p.z;
					Ajouter(b);
				}
			};

			/// Le rang de maquette du premier niveau du bâtiment (les niveaux sont numérotés bâtiment après bâtiment).
			nk_int32 PremierRang(const NkPlanDocument &doc, nk_size ib) {
				nk_int32 r = 0;
				for (nk_size i = 0; i < ib; ++i)
					r += static_cast<nk_int32>(doc.batiments[i].niveaux.Size());
				return r;
			}

			/// Les boîtes du bâtiment et leur étendue ; (version 3) ses solides aussi, dans « idxS », et leurs sommets dans
			/// l'étendue (une coupole dépasse le toit).
			void BoitesDu(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size ib, NkVector<nk_size> &idx, Etendue &e,
						  NkVector<nk_size> &idxS) {
				const nk_int32 r0 = PremierRang(doc, ib), r1 = r0 + static_cast<nk_int32>(doc.batiments[ib].niveaux.Size());
				idx.Clear();
				for (nk_size i = 0; i < m.boites.Size(); ++i)
					if (m.boites[i].niveau >= r0 && m.boites[i].niveau < r1) {
						idx.PushBack(i);
						e.Ajouter(m.boites[i]);
					}
				idxS.Clear();
				for (nk_size i = 0; i < m.solides.Size(); ++i)
					if (m.solides[i].niveau >= r0 && m.solides[i].niveau < r1) {
						idxS.PushBack(i);
						for (nk_size k = 0; k < m.solides[i].sommets.Size(); ++k)
							e.Ajouter(m.solides[i].sommets[k]);
					}
			}

			// ---------------- (version 3) les solides vus et coupés
			struct P2 {
				nk_int64 u = 0, z = 0;
			};
			/// L'enveloppe convexe (chaîne monotone d'Andrew), dans le sens trigonométrique du plan (u, z).
			void EnveloppeConvexe(NkVector<P2> p, NkVector<P2> &h) {
				h.Clear();
				for (nk_size i = 1; i < p.Size(); ++i) {
					const P2 x = p[i];
					nk_size j = i;
					while (j > 0 && (p[j - 1].u > x.u || (p[j - 1].u == x.u && p[j - 1].z > x.z))) {
						p[j] = p[j - 1];
						--j;
					}
					p[j] = x;
				}
				nk_size n = 0;
				for (nk_size i = 0; i < p.Size(); ++i)
					if (n == 0 || p[n - 1].u != p[i].u || p[n - 1].z != p[i].z)
						p[n++] = p[i];
				p.Resize(n);
				if (n < 3) {
					h = p;
					return;
				}
				auto tourne = [](const P2 &o, const P2 &a, const P2 &b) {
					return static_cast<double>(a.u - o.u) * static_cast<double>(b.z - o.z) - static_cast<double>(a.z - o.z) * static_cast<double>(b.u - o.u);
				};
				for (nk_size i = 0; i < n; ++i) { // le bas
					while (h.Size() >= 2 && tourne(h[h.Size() - 2], h[h.Size() - 1], p[i]) <= 0.0)
						h.Resize(h.Size() - 1);
					h.PushBack(p[i]);
				}
				const nk_size bas = h.Size() + 1;
				for (nk_size i = n - 1; i-- > 0;) { // le haut
					while (h.Size() >= bas && tourne(h[h.Size() - 2], h[h.Size() - 1], p[i]) <= 0.0)
						h.Resize(h.Size() - 1);
					h.PushBack(p[i]);
				}
				h.Resize(h.Size() - 1); // le premier point revient à la fin
			}
			void Projeter(int face, const Etendue &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, nk_int64 &u0, nk_int64 &u1,
						  nk_int64 &pres, nk_int64 &loin); // plus bas
			/// Un sommet de solide dans la vue « face » : sa place u et sa profondeur (le Projeter des boîtes, sur une boîte
			/// réduite au point : une seule règle pour les deux, mutation de face comprise).
			void ProjeterPoint(int face, const Etendue &e, const NkPlanSommet3 &s, nk_int64 &u, nk_int64 &p) {
				nk_int64 u1, p1;
				Projeter(face, e, s.x, s.y, s.x, s.y, u, u1, p, p1);
			}
			/// Le contour d'un solide vu de face (l'enveloppe de ses sommets projetés : il est convexe) et sa profondeur.
			void ProjeterSolide(int face, const Etendue &e, const NkPlanSolide &s, NkVector<P2> &h, nk_int64 &p0, nk_int64 &p1) {
				NkVector<P2> pts;
				p0 = p1 = 0;
				for (nk_size k = 0; k < s.sommets.Size(); ++k) {
					P2 q;
					nk_int64 p;
					ProjeterPoint(face, e, s.sommets[k], q.u, p);
					q.z = s.sommets[k].z;
					pts.PushBack(q);
					p0 = k == 0 || p < p0 ? p : p0;
					p1 = k == 0 || p > p1 ? p : p1;
				}
				EnveloppeConvexe(pts, h);
			}
			/// La section d'un solide par le plan de profondeur P : l'enveloppe des points où ses arêtes le traversent.
			void SectionSolide(int face, const Etendue &e, const NkPlanSolide &s, nk_int64 P, NkVector<P2> &h) {
				NkVector<P2> pts;
				for (nk_size f = 0; f < s.faces.Size(); f += static_cast<nk_size>(s.faces[f]) + 1) {
					const nk_size n = static_cast<nk_size>(s.faces[f]);
					for (nk_size i = 0; i < n; ++i) {
						const NkPlanSommet3 &a = s.sommets[static_cast<nk_size>(s.faces[f + 1 + i])];
						const NkPlanSommet3 &b = s.sommets[static_cast<nk_size>(s.faces[f + 1 + (i + 1) % n])];
						nk_int64 ua, pa, ub, pb;
						ProjeterPoint(face, e, a, ua, pa);
						ProjeterPoint(face, e, b, ub, pb);
						if (pa == P)
							pts.PushBack(P2{ua, a.z});
						if ((pa < P && P < pb) || (pb < P && P < pa)) {
							const double t = static_cast<double>(P - pa) / static_cast<double>(pb - pa);
							pts.PushBack(P2{NkPlanArrondi(static_cast<double>(ua) + t * static_cast<double>(ub - ua)),
											NkPlanArrondi(static_cast<double>(a.z) + t * static_cast<double>(b.z - a.z))});
						}
					}
				}
				EnveloppeConvexe(pts, h);
			}

			/// L'altitude d'un niveau telle que les vues l'écrivent (unités). La mutation NK_ELEVATION_HAUTEUR_FIXE
			/// imite le défaut craint : des étages de 3,00 m supposés, au lieu des hauteurs du plan.
			nk_int64 ZDuNiveau(const NkPlanBatiment &b, nk_size in) {
				if (NkPlanMutationActive() != NkPlanMutation::NK_ELEVATION_HAUTEUR_FIXE)
					return b.niveaux[in].z;
				nk_int64 zmin = b.niveaux[in].z, rang = 0;
				for (nk_size j = 0; j < b.niveaux.Size(); ++j) {
					zmin = b.niveaux[j].z < zmin ? b.niveaux[j].z : zmin;
					rang += b.niveaux[j].z < b.niveaux[in].z ? 1 : 0;
				}
				return zmin + rang * 30000;
			}

			// ---------------- les vues. Une façade : 0 regardée depuis -y, 1 depuis +y, 2 depuis +x, 3 depuis -x.
			const char *const kFaceAxe[4] = {"-y", "+y", "+x", "-x"};

			/// Projette le rectangle de plan [x0, x1] x [y0, y1] (demi-unités) sur la vue « face » : [u0, u1] le long
			/// de la vue, « pres » et « loin » ses profondeurs (plus petit : plus proche de qui regarde).
			void Projeter(int face, const Etendue &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1, nk_int64 &u0,
						  nk_int64 &u1, nk_int64 &pres, nk_int64 &loin) {
				// la mutation NK_ELEVATION_FACE_INVERSEE : les vues depuis +y et -x ne sont pas retournées (la gauche de
				// qui regarde devient sa droite)
				const bool inv = NkPlanMutationActive() == NkPlanMutation::NK_ELEVATION_FACE_INVERSEE;
				switch (face) {
					case 0:
						u0 = x0 - e.x0, u1 = x1 - e.x0, pres = y0, loin = y1;
						break;
					case 1:
						u0 = inv ? x0 - e.x0 : e.x1 - x1, u1 = inv ? x1 - e.x0 : e.x1 - x0, pres = -y1, loin = -y0;
						break;
					case 2:
						u0 = y0 - e.y0, u1 = y1 - e.y0, pres = -x1, loin = -x0;
						break;
					default:
						u0 = inv ? y0 - e.y0 : e.y1 - y1, u1 = inv ? y1 - e.y0 : e.y1 - y0, pres = x0, loin = x1;
						break;
				}
			}
			nk_int64 LongueurVue(int face, const Etendue &e) {
				return face < 2 ? e.x1 - e.x0 : e.y1 - e.y0;
			}

			/// Le nom d'un côté d'après le nord du terrain, arrondi au quart de tour (sans terrain : +y est le nord).
			const char *NomDuCote(const NkPlanDocument &doc, int face) {
				static const char *const kNoms[4] = {"nord", "ouest", "sud", "est"}; // en tournant à gauche depuis +y
				static const int kRang[4] = {2, 0, 3, 1};						   // -y, +y, +x, -x dans ce tour
				nk_int64 q = doc.aTerrain ? DivArr(doc.terrain.nord, 900000) : 0;	   // dix-millièmes de degré
				q = ((q % 4) + 4) % 4;
				return kNoms[static_cast<nk_size>((kRang[face] - static_cast<int>(q) + 4) % 4)];
			}

			/// Le repère d'une vue sur la feuille : « ox » le x de U = 0, « oy » le y du sol fini (Z = 0).
			struct Repere {
				nk_int64 ox = 0, oy = 0, ech = 100;
				nk_int64 X(nk_int64 ud) const {
					return ox + DivArr(ud * 10, 2 * ech);
				}
				nk_int64 Z(nk_int64 zd) const {
					return oy - DivArr(zd * 10, 2 * ech);
				}
			};

			/// Un rectangle de vue [u0, u1] x [z0, z1] (demi-unités), rien s'il fait moins de 0,01 mm.
			void RectVue(Feuille &f, const Repere &r, nk_int64 u0, nk_int64 u1, nk_int64 z0, nk_int64 z1, const char *fond,
						 const NkString &extra) {
				const nk_int64 xa = r.X(u0), xb = r.X(u1), ya = r.Z(z1), yb = r.Z(z0);
				if (xb <= xa || yb <= ya)
					return;
				f.RectF(xa, ya, xb - xa, yb - ya, fond, extra.CStr());
			}

			/// (version 3) Un polygone de vue (u, z en demi-unités), rien s'il a moins de trois sommets.
			void PolyVue(Feuille &f, const Repere &r, const NkVector<P2> &h, const char *fond, const NkString &extra) {
				if (h.Size() < 3)
					return;
				NkVector<nk_int64> xy;
				for (nk_size i = 0; i < h.Size(); ++i) {
					xy.PushBack(r.X(h[i].u));
					xy.PushBack(r.Z(h[i].z));
				}
				f.PolyF(xy, fond, extra.CStr());
			}
			/// (version 3) La boîte « témoin » d'un solide, pour les couleurs (genre et objet).
			NkPlanBoite Temoin(const NkPlanSolide &s) {
				NkPlanBoite b;
				b.genre = s.genre;
				b.objet = s.objet;
				b.niveau = s.niveau;
				return b;
			}
			/// (version 3) Un point (pu, pz) est-il strictement dans un polygone convexe trigonométrique ?
			bool DansPoly(const NkVector<P2> &h, nk_int64 pu, nk_int64 pz) {
				if (h.Size() < 3)
					return false;
				for (nk_size i = 0; i < h.Size(); ++i) {
					const P2 &a = h[i], &b = h[(i + 1) % h.Size()];
					if (static_cast<double>(b.u - a.u) * static_cast<double>(pz - a.z) - static_cast<double>(b.z - a.z) * static_cast<double>(pu - a.u) <= 0.0)
						return false;
				}
				return true;
			}

			/// Le tri des indices par clé croissante (insertion : stable, et les vues ont quelques milliers de boîtes).
			void TrierPar(NkVector<nk_size> &ordre, const NkVector<nk_int64> &cle) {
				for (nk_size i = 1; i < ordre.Size(); ++i) {
					const nk_size v = ordre[i];
					nk_size j = i;
					while (j > 0 && cle[ordre[j - 1]] > cle[v]) {
						ordre[j] = ordre[j - 1];
						--j;
					}
					ordre[j] = v;
				}
			}

			bool Opaque(NkPlanGenreBoite g) {
				return g != NkPlanGenreBoite::NK_MENUISERIE && g != NkPlanGenreBoite::NK_VITRAGE;
			}

			/// La teinte d'un mur vu, d'après son recul « d » sur le plan le plus proche (demi-unités) : plus loin, plus
			/// sombre, pour que les retraits se lisent sans trait.
			const char *TonMur(nk_int64 d) {
				if (d < 10000)
					return "#F4F1EA"; // moins de 0,50 m
				if (d < 40000)
					return "#E8E2D6"; // moins de 2 m
				if (d < 100000)
					return "#DCD5C7"; // moins de 5 m
				return "#D0C8B9";
			}

			/// La couleur d'une boîte vue en élévation.
			const char *CouleurVue(const NkPlanMaquette &m, const NkPlanBoite &b, nk_int64 recul) {
				// (version 3) les genres des formes ; les autres comme avant
				if (b.genre == NkPlanGenreBoite::NK_TOITURE)
					return m.matieres[static_cast<nk_size>(b.objet)] == "ceramique_tuile" ? "#C9846A" : "#E6E1D6";
				if (b.genre == NkPlanGenreBoite::NK_MARCHE)
					return "#D9C3A0";
				if (b.genre == NkPlanGenreBoite::NK_COLONNE)
					return "#EFEBE3";
				switch (b.genre) {
					case NkPlanGenreBoite::NK_SOL:
					case NkPlanGenreBoite::NK_PLAFOND:
						return "#BDB6A6";
					case NkPlanGenreBoite::NK_MENUISERIE:
						return m.matieres[static_cast<nk_size>(b.objet)] == "bois_porte" ? "#8A6A4A" : "#3C3C3C";
					case NkPlanGenreBoite::NK_VITRAGE:
						return "#BFD9EE";
					default:
						return TonMur(recul);
				}
			}

			/// La couleur d'une boîte coupée.
			const char *CouleurCoupee(NkPlanGenreBoite g) {
				switch (g) {
					case NkPlanGenreBoite::NK_SOL:
					case NkPlanGenreBoite::NK_PLAFOND:
						return "#6E6A64";
					case NkPlanGenreBoite::NK_MENUISERIE:
						return "#1E1E1E";
					case NkPlanGenreBoite::NK_VITRAGE:
						return "#7FB2D9";
					default:
						return "#2B2B2B";
				}
			}

			NkString Trait(const char *couleur) {
				return NkString(" stroke=\"") + couleur + "\" stroke-width=\"0.08\"";
			}

			/// Une hauteur écrite : « +2,80 », « ±0,00 », « -3,00 ».
			NkString HauteurFr(nk_int64 z) {
				if (z == 0)
					return NkString("±0,00");
				return z > 0 ? NkString("+") + Metres(z) : Metres(z);
			}

			/// Le côté d'un mur où se tient une pièce : -1 (du côté des petites coordonnées), +1, 0 (elle n'y touche
			/// pas au droit de « centre »).
			int CoteDeLaPiece(const NkPlanNiveau &n, const NkString &id, NkPlanSens s, nk_int64 pos, nk_int64 centre) {
				const nk_int32 i = NkPlanPieceIndex(n, id);
				if (i < 0)
					return 0;
				const NkPlanPiece &q = n.pieces[static_cast<nk_size>(i)];
				for (nk_size k = 0; k < q.rects.Size(); ++k) {
					const NkPlanRect &r = q.rects[k];
					if (s == NkPlanSens::NK_H && r.x0 <= centre && centre <= r.x1) {
						if (r.y1 == pos)
							return -1;
						if (r.y0 == pos)
							return 1;
					}
					if (s == NkPlanSens::NK_V && r.y0 <= centre && centre <= r.y1) {
						if (r.x1 == pos)
							return -1;
						if (r.x0 == pos)
							return 1;
					}
				}
				return 0;
			}

			bool Exterieur(const NkPlanDocument &doc, const NkPlanNiveau &n, const NkString &id) {
				if (id.Empty() || id == "dehors")
					return true;
				const nk_int32 i = NkPlanPieceIndex(n, id);
				return i >= 0 && NkPlanTypeOuvert(doc, n.pieces[static_cast<nk_size>(i)].type);
			}

			/// Une ouverture d'une façade : entre une pièce fermée et l'extérieur (dehors ou une pièce ouverte).
			struct OuvertureVue {
				NkString id;			 ///< « <niveau>/<nom> », le nom de la maquette (porte_baie_2, fenetre_3)
				int face = 0;			 ///< le côté d'où on la voit
				nk_int64 x0, y0, x1, y1; ///< son empreinte sur la ligne du mur (demi-unités ; une dimension nulle)
				nk_int64 z0, z1;		 ///< son bas et son haut (demi-unités)
				nk_size niveau = 0;
			};

			void OuverturesDeFacade(const NkPlanDocument &doc, const NkPlanBatiment &b, NkVector<OuvertureVue> &O) {
				O.Clear();
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					const nk_int64 zb = 2 * ZDuNiveau(b, in), sousDalle = 2 * (n.h - NK_PLAN_DALLE);
					auto poser = [&](const NkString &nom, const NkString &fermee, NkPlanSens s, nk_int64 pos, nk_int64 centre,
									 nk_int64 largeur, nk_int64 bas, nk_int64 haut) {
						const int cote = CoteDeLaPiece(n, fermee, s, pos, centre);
						if (cote == 0 || haut <= bas)
							return;
						OuvertureVue o;
						o.id = n.id + "/" + nom;
						o.face = s == NkPlanSens::NK_H ? (cote < 0 ? 1 : 0) : (cote < 0 ? 2 : 3);
						if (s == NkPlanSens::NK_H)
							o.x0 = 2 * centre - largeur, o.x1 = 2 * centre + largeur, o.y0 = o.y1 = 2 * pos;
						else
							o.y0 = 2 * centre - largeur, o.y1 = 2 * centre + largeur, o.x0 = o.x1 = 2 * pos;
						o.z0 = zb + bas;
						o.z1 = zb + (haut < sousDalle ? haut : sousDalle);
						o.niveau = in;
						O.PushBack(o);
					};
					for (nk_size k = 0; k < n.portes.Size(); ++k) {
						const NkPlanPorte &p = n.portes[k];
						const bool ea = Exterieur(doc, n, p.a), eb = Exterieur(doc, n, p.b);
						if (ea == eb)
							continue; // entre deux pièces fermées (dedans) ou deux extérieurs : sur aucune façade
						poser(NkString("porte_") + p.type + "_" + Ent(static_cast<nk_int64>(k + 1)), ea ? p.b : p.a, p.sens, p.pos,
							  p.centre, p.largeur, 0, 2 * NK_PLAN_PORTE_HAUTEUR);
					}
					for (nk_size k = 0; k < n.fenetres.Size(); ++k) {
						const NkPlanFenetre &w = n.fenetres[k];
						if (Exterieur(doc, n, w.piece) || !Exterieur(doc, n, w.vers))
							continue;
						poser(NkString("fenetre_") + Ent(static_cast<nk_int64>(k + 1)), w.piece, w.sens, w.pos, w.centre, w.largeur,
							  2 * w.allege, 2 * (w.allege + w.hauteur));
					}
				}
			}

			/// Une ouverture est cachée si aucun point de sa grille 3 x 3 n'est vu : chacun tombe sur une boîte posée
			/// DEVANT le nu extérieur de son mur, verre et cadres compris (derrière la fenêtre d'une aile posée devant, on
			/// voit cette fenêtre-là). (Première version : les boîtes opaques seules ; deux fenêtres alignées se voyaient
			/// l'une à travers l'autre.) La mutation NK_ELEVATION_SANS_OCCULTATION ne cache rien.
			bool Cachee(const NkPlanDocument &doc, const NkPlanMaquette &m, const NkVector<nk_size> &idx, const Etendue &e,
						const OuvertureVue &o, const NkVector<nk_size> &idxS) {
				if (NkPlanMutationActive() == NkPlanMutation::NK_ELEVATION_SANS_OCCULTATION)
					return false;
				nk_int64 u0, u1, pres, loin;
				Projeter(o.face, e, o.x0, o.y0, o.x1, o.y1, u0, u1, pres, loin);
				const nk_int64 seuil = pres - doc.murExt; // le nu extérieur (demi-épaisseur ext, en demi-unités)
				// (version 3) les solides posés devant cachent aussi (une colonne, une tour) : leur contour vu, s'ils sont
				// entièrement devant le nu
				NkVector<NkVector<P2>> contours;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<P2> h;
					nk_int64 p0, p1;
					ProjeterSolide(o.face, e, m.solides[idxS[k]], h, p0, p1);
					if (p1 <= seuil) {
						contours.PushBack(h);
					}
				}
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j) {
						const nk_int64 pu = u0 + (u1 - u0) * (2 * i + 1) / 6, pz = o.z0 + (o.z1 - o.z0) * (2 * j + 1) / 6;
						bool couvert = false;
						for (nk_size k = 0; k < idx.Size() && !couvert; ++k) {
							const NkPlanBoite &b = m.boites[idx[k]];
							if (!(b.z0 < pz && pz < b.z1)) // (avant : « !Opaque(b.genre) || ... », voir plus haut)
								continue;
							nk_int64 a0, a1, p0, p1;
							Projeter(o.face, e, b.x0, b.y0, b.x1, b.y1, a0, a1, p0, p1);
							couvert = p1 <= seuil && a0 < pu && pu < a1;
						}
						for (nk_size k = 0; k < contours.Size() && !couvert; ++k)
							couvert = DansPoly(contours[k], pu, pz);
						if (!couvert)
							return false;
					}
				return true;
			}

			/// L'en-tête d'une feuille de vues.
			void Entete(NkString &o, const char *quoi, const NkString &id, nk_int64 ech) {
				o += NkString("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"420mm\" height=\"297mm\" viewBox=\"0 0 420 297\" "
							  "font-family=\"Segoe UI, Arial, sans-serif\" ") +
					 quoi + "=\"" + id + "\" data-echelle=\"" + Ent(ech) + "\">\n";
				o += "<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/>\n";
			}

			/// L'échelle commune de vues de longueur « lmax » et de hauteur « hmax » (demi-unités, sol et débords compris)
			/// dans des cases de « cw » x « ch ».
			nk_int64 EchelleVues(nk_int64 lmax, nk_int64 hmax, nk_int64 cw, nk_int64 ch) {
				for (nk_int64 e : kEchelles)
					if (DivArr(lmax * 10, 2 * e) <= cw - kMargeG - kMargeD && DivArr(hmax * 10, 2 * e) <= ch - kMargeH - kMargeB)
						return e;
				return kEchelles[sizeof(kEchelles) / sizeof(kEchelles[0]) - 1];
			}

			/// La terre sous le sol fini, et sa ligne.
			void Sol(Feuille &f, const Repere &r, nk_int64 longueur, nk_int64 zbas) {
				RectVue(f, r, -kSolDeborde, longueur + kSolDeborde, zbas, 0, "#EFE6D6", NkString());
				f.LigneF(r.X(-kSolDeborde), r.Z(0), r.X(longueur + kSolDeborde), r.Z(0), "#5A4A32", "0.5");
			}

			/// Les cotes de niveau à gauche : chaque niveau (data-hauteur, son altitude en mètres) et le sommet.
			void CotesDeNiveau(Feuille &f, const Repere &r, const NkPlanBatiment &b, nk_int64 sommetD, bool hauteurs) {
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					const nk_int64 z = ZDuNiveau(b, in), y = r.Z(2 * z);
					f.LigneF(r.ox - 1200, y, r.ox - 300, y, "#3A3A3A", "0.25",
							 (NkString(" data-hauteur=\"") + NkPlanNombreTexte(z) + "\" data-niveau=\"" + n.id + "\"").CStr());
					f.TexteF(r.ox - 1350, y - 90, (n.court.Empty() ? n.id : n.court) + " " + HauteurFr(z), "2", "#3A3A3A", "end");
					if (hauteurs)
						f.TexteF(r.ox - 450, r.Z(2 * z + n.h), Metres(n.h), "1.8", "#0A4F57", "end");
				}
				const nk_int64 y = r.Z(sommetD);
				f.LigneF(r.ox - 1200, y, r.ox - 300, y, "#3A3A3A", "0.25",
						 (NkString(" data-sommet=\"") + NkPlanNombreTexte(sommetD / 2) + "\"").CStr());
				f.TexteF(r.ox - 1350, y - 90, NkString("sommet ") + HauteurFr(sommetD / 2), "2", "#3A3A3A", "end");
			}

			/// Une façade dans sa case (cx, cy) de cw x ch.
			void Facade(Feuille &f, const NkPlanDocument &doc, const NkPlanBatiment &b, const NkPlanMaquette &m,
						const NkVector<nk_size> &idx, const Etendue &e, const NkVector<OuvertureVue> &O, int face, nk_int64 cx,
						nk_int64 cy, nk_int64 cw, nk_int32 r0, const NkVector<nk_size> &idxS) {
				NkString &o = f.o;
				const nk_int64 longueur = LongueurVue(face, e);
				// (version 3) les solides vus : leur contour et leur profondeur, une fois ; la contre-épreuve
				// « forme_facade_ignoree » les oublie
				const bool sansSolides = NkPlanMutationActive() == NkPlanMutation::NK_FORME_FACADE_IGNOREE;
				const nk_size nb = m.boites.Size();
				NkVector<NkVector<P2>> contourS;
				NkVector<nk_int64> presS;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<P2> h;
					nk_int64 p0 = 0, p1 = 0;
					if (!sansSolides)
						ProjeterSolide(face, e, m.solides[idxS[k]], h, p0, p1);
					contourS.PushBack(h);
					presS.PushBack(p0);
				}
				Repere r;
				r.ech = f.ech;
				r.ox = cx + kMargeG + (cw - kMargeG - kMargeD - DivArr(longueur * 10, 2 * f.ech)) / 2;
				r.oy = cy + kMargeH + DivArr(e.z1 * 10, 2 * f.ech);
				const char *nom = NomDuCote(doc, face);
				o += NkString("<g data-face=\"") + kFaceAxe[face] + "\" data-nom=\"" + nom + "\" data-ox=\"" + C(r.ox) + "\" data-oy=\"" +
					 C(r.oy) + "\">\n";
				f.TexteF(cx, cy + 450, NkString("Façade ") + nom + " (vue depuis " + kFaceAxe[face] + ")", "3", "#0A4F57", "start", true);

				// 1. la silhouette : toutes les boîtes opaques, cernées d'un trait que la passe suivante recouvre à
				// moitié ; seul le contour extérieur reste
				o += "<g data-silhouette=\"1\" stroke=\"#1E1E1E\" stroke-width=\"0.5\">\n";
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBoite &bt = m.boites[idx[k]];
					if (!Opaque(bt.genre))
						continue;
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					RectVue(f, r, u0, u1, bt.z0, bt.z1, "#1E1E1E", NkString());
				}
				for (nk_size k = 0; k < idxS.Size(); ++k)
					if (Opaque(m.solides[idxS[k]].genre))
						PolyVue(f, r, contourS[k], "#1E1E1E", NkString());
				o += "</g>\n";

				// 2. les boîtes, de la plus lointaine à la plus proche ; (version 3) les solides avec elles, rangés après
				// les boîtes dans les clés (indice nb + k)
				NkVector<nk_int64> cle, pres;
				cle.Resize(m.boites.Size() + idxS.Size());
				pres.Resize(m.boites.Size() + idxS.Size());
				nk_int64 plusProche = 0;
				bool aMur = false;
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBoite &bt = m.boites[idx[k]];
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					pres[idx[k]] = p0;
					cle[idx[k]] = -p0;
					// le recul se compte depuis le mur le plus proche (pas depuis une dalle de terrasse posée devant)
					const bool mur = bt.genre == NkPlanGenreBoite::NK_MUR || bt.genre == NkPlanGenreBoite::NK_AUTOUR_OUVERTURE;
					if (mur && (!aMur || p0 < plusProche))
						plusProche = p0, aMur = true;
				}
				NkVector<nk_size> ordre = idx;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					if (contourS[k].Size() < 3)
						continue;
					pres[nb + k] = presS[k];
					cle[nb + k] = -presS[k];
					ordre.PushBack(nb + k);
					const NkPlanGenreBoite g = m.solides[idxS[k]].genre;
					if ((g == NkPlanGenreBoite::NK_MUR || g == NkPlanGenreBoite::NK_AUTOUR_OUVERTURE) && (!aMur || presS[k] < plusProche))
						plusProche = presS[k], aMur = true;
				}
				TrierPar(ordre, cle);
				o += "<g data-vue=\"1\">\n";
				for (nk_size k = 0; k < ordre.Size(); ++k) {
					if (ordre[k] >= nb) { // un solide
						const NkPlanSolide &s = m.solides[idxS[ordre[k] - nb]];
						const char *fond = CouleurVue(m, Temoin(s), pres[ordre[k]] - plusProche);
						PolyVue(f, r, contourS[ordre[k] - nb], fond,
								s.genre == NkPlanGenreBoite::NK_VITRAGE ? NkString(" stroke=\"#3B6E99\" stroke-width=\"0.12\"") : Trait(fond));
						continue;
					}
					const NkPlanBoite &bt = m.boites[ordre[k]];
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *fond = CouleurVue(m, bt, pres[ordre[k]] - plusProche);
					RectVue(f, r, u0, u1, bt.z0, bt.z1, fond,
							bt.genre == NkPlanGenreBoite::NK_VITRAGE ? NkString(" stroke=\"#3B6E99\" stroke-width=\"0.12\"") : Trait(fond));
				}
				o += "</g>\n";

				// 3. la terre, puis les niveaux enterrés en tirets
				const nk_int64 zbas = (e.z0 < 0 ? e.z0 : 0) - kSolProfond;
				Sol(f, r, longueur, zbas);
				// (r0 : le rang de maquette du premier niveau du bâtiment)
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					if (b.niveaux[in].z + b.niveaux[in].h > 0)
						continue;
					bool premier = true;
					nk_int64 a0 = 0, a1 = 0, z0 = 0, z1 = 0;
					for (nk_size k = 0; k < idx.Size(); ++k) {
						const NkPlanBoite &bt = m.boites[idx[k]];
						if (bt.niveau != r0 + static_cast<nk_int32>(in))
							continue;
						nk_int64 u0, u1, p0, p1;
						Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
						a0 = premier || u0 < a0 ? u0 : a0;
						a1 = premier || u1 > a1 ? u1 : a1;
						z0 = premier || bt.z0 < z0 ? bt.z0 : z0;
						z1 = premier || bt.z1 > z1 ? bt.z1 : z1;
						premier = false;
					}
					if (!premier)
						RectVue(f, r, a0, a1, z0, z1, "none", NkString(" stroke=\"#8A7A62\" stroke-width=\"0.25\" stroke-dasharray=\"1.2,0.8\""));
				}

				// 4. les ouvertures de ce côté, avec leur place exacte (pour le banc) ; une ouverture cachée l'est aussi
				// sur le dessin, puisque ce qui est devant est peint après
				for (nk_size k = 0; k < O.Size(); ++k) {
					const OuvertureVue &w = O[k];
					if (w.face != face)
						continue;
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, w.x0, w.y0, w.x1, w.y1, u0, u1, p0, p1);
					const bool cachee = Cachee(doc, m, idx, e, w, idxS);
					RectVue(f, r, u0, u1, w.z0, w.z1, "none",
							NkString(" stroke=\"none\" data-ouverture=\"") + w.id + "\" data-u0=\"" + Ent(u0) + "\" data-u1=\"" + Ent(u1) +
								"\" data-z0=\"" + Ent(w.z0) + "\" data-z1=\"" + Ent(w.z1) + "\"" + (cachee ? " data-cachee=\"1\"" : ""));
				}

				// 5. les cotes de niveau et la longueur
				CotesDeNiveau(f, r, b, e.z1, false);
				f.TexteF(r.X(longueur / 2), r.Z(zbas) + 450, Metres(longueur / 2) + " m", "2", "#3A3A3A", "middle");
				o += "</g>\n";
			}

			/// (version 3) La corde d'une salle sur le plan de coupe : là où le plan traverse son sol (nu intérieur), en u
			/// de la vue. Faux si le plan ne la traverse pas.
			bool CordeSalle(const NkPlanDocument &doc, const NkPlanForme &s, int face, const Etendue &e, bool coupeA, nk_int64 plan,
							nk_int64 &u0, nk_int64 &u1) {
				NkVector<NkPlanPoint> c;
				NkPlanFormeSol(doc, s, c);
				const nk_int64 L = 2 * plan; // la ligne, en demi-unités
				bool vu = false;
				nk_int64 lo = 0, hi = 0;
				for (nk_size i = 0; i < c.Size(); ++i) {
					const NkPlanPoint &a = c[i], &b = c[(i + 1) % c.Size()];
					const nk_int64 pa = coupeA ? a.x : a.y, pb = coupeA ? b.x : b.y; // de part et d'autre de la ligne ?
					const nk_int64 qa = coupeA ? a.y : a.x, qb = coupeA ? b.y : b.x;
					if ((pa < L && L < pb) || (pb < L && L < pa) || pa == L) {
						const nk_int64 q = pa == L ? qa : NkPlanArrondi(static_cast<double>(qa) + static_cast<double>(L - pa) / static_cast<double>(pb - pa) * static_cast<double>(qb - qa));
						lo = !vu || q < lo ? q : lo;
						hi = !vu || q > hi ? q : hi;
						vu = true;
					}
				}
				if (!vu || hi <= lo)
					return false;
				nk_int64 ua, ub, p;
				NkPlanSommet3 A, B;
				A.x = coupeA ? L : lo;
				A.y = coupeA ? lo : L;
				B.x = coupeA ? L : hi;
				B.y = coupeA ? hi : L;
				ProjeterPoint(face, e, A, ua, p);
				ProjeterPoint(face, e, B, ub, p);
				u0 = ua < ub ? ua : ub;
				u1 = ua < ub ? ub : ua;
				return true;
			}

			/// L'escalier d'une pièce, marche par marche, s'il monte dans le plan de la coupe.
			void Escalier(Feuille &f, const Repere &r, const NkPlanNiveau &n, const NkPlanPiece &q, nk_int64 ua, nk_int64 ub,
						  nk_int64 zb, bool coupeA) {
				const bool monte = coupeA ? (q.monte == "+y" || q.monte == "-y") : (q.monte == "+x" || q.monte == "-x");
				if (!monte || ub <= ua)
					return;
				const bool croissant = q.monte == "+y" || q.monte == "+x";
				// (23/12, soir) la règle est dans NkPlanMarchesDroites, que la maquette suit aussi ; avant : ici, en clair
				// « (n.h + 1799) / 1800 > 8 ? (n.h + 1799) / 1800 : 8 » (18 cm au plus, 8 au moins)
				const nk_int64 marches = NkPlanMarchesDroites(n);
				NkString pts;
				auto point = [&](nk_int64 u, nk_int64 z) {
					pts += C(r.X(u)) + "," + C(r.Z(z)) + " ";
				};
				const nk_int64 depart = croissant ? ua : ub, sensU = croissant ? 1 : -1;
				point(depart, zb);
				for (nk_int64 i = 1; i <= marches; ++i) {
					const nk_int64 z = zb + 2 * n.h * i / marches;
					point(depart + sensU * (ub - ua) * (i - 1) / marches, z);
					point(depart + sensU * (ub - ua) * i / marches, z);
				}
				f.o += NkString("<polyline data-escalier=\"") + n.id + "/" + q.id + "\" data-marches=\"" + Ent(marches) + "\" points=\"" +
					   pts + "\" fill=\"none\" stroke=\"#3A3A3A\" stroke-width=\"0.3\"/>\n";
			}

			/// Une coupe dans sa case : A (coupeA : le plan x = « plan », vue vers -x) ou B (y = « plan », vue vers +y).
			void Coupe(Feuille &f, const NkPlanDocument &doc, const NkPlanBatiment &b, const NkPlanMaquette &m,
					   const NkVector<nk_size> &idx, const Etendue &e, bool coupeA, nk_int64 plan, nk_int64 cx, nk_int64 cy, nk_int64 cw,
					   const NkVector<nk_size> &idxS) {
				NkString &o = f.o;
				const nk_size nb = m.boites.Size();
				const int face = coupeA ? 2 : 0; // même projection que la façade vue depuis +x, ou depuis -y
				const nk_int64 longueur = LongueurVue(face, e);
				const nk_int64 P = coupeA ? -2 * plan : 2 * plan; // le plan, en profondeur de la vue
				Repere r;
				r.ech = f.ech;
				r.ox = cx + kMargeG + (cw - kMargeG - kMargeD - DivArr(longueur * 10, 2 * f.ech)) / 2;
				r.oy = cy + kMargeH + DivArr(e.z1 * 10, 2 * f.ech);
				o += NkString("<g data-coupe=\"") + (coupeA ? "A" : "B") + "\" data-plan=\"" + NkPlanNombreTexte(plan) + "\" data-ox=\"" +
					 C(r.ox) + "\" data-oy=\"" + C(r.oy) + "\">\n";
				f.TexteF(cx, cy + 450,
						 NkString(coupeA ? "Coupe A : plan x = " : "Coupe B : plan y = ") + Metres(plan) + " m, vue vers " +
							 (coupeA ? "-x (" : "+y (") + NomDuCote(doc, coupeA ? 3 : 1) + ")",
						 "3", "#0A4F57", "start", true);
				const nk_int64 zbas = (e.z0 < 0 ? e.z0 : 0) - kSolProfond;
				Sol(f, r, longueur, zbas);

				// 1. au-delà du plan : en élévation, de la plus lointaine à la plus proche
				NkVector<nk_int64> cle;
				cle.Resize(m.boites.Size() + idxS.Size());
				NkVector<nk_size> loin, coupees;
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBoite &bt = m.boites[idx[k]];
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					if (p1 <= P)
						continue; // entre qui regarde et le plan : enlevé
					cle[idx[k]] = -p0;
					if (p0 < P)
						coupees.PushBack(idx[k]);
					else
						loin.PushBack(idx[k]);
				}
				// (version 3) les solides : enlevés, coupés ou au-delà, comme les boîtes ; la contre-épreuve
				// « forme_coupe_ignoree » ne les coupe pas (ils restent en élévation)
				NkVector<NkVector<P2>> contourS;
				NkVector<nk_size> coupeesS;
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					NkVector<P2> h;
					nk_int64 p0, p1;
					ProjeterSolide(face, e, m.solides[idxS[k]], h, p0, p1);
					contourS.PushBack(h);
					if (p1 <= P)
						continue;
					cle[nb + k] = -p0;
					if (p0 < P && NkPlanMutationActive() != NkPlanMutation::NK_FORME_COUPE_IGNOREE)
						coupeesS.PushBack(k);
					else
						loin.PushBack(nb + k);
				}
				TrierPar(loin, cle);
				o += "<g data-vue=\"1\">\n";
				for (nk_size k = 0; k < loin.Size(); ++k) {
					if (loin[k] >= nb) {
						const NkPlanSolide &s = m.solides[idxS[loin[k] - nb]];
						const char *fond = CouleurVue(m, Temoin(s), -cle[loin[k]] - P);
						PolyVue(f, r, contourS[loin[k] - nb], fond, Trait(fond));
						continue;
					}
					const NkPlanBoite &bt = m.boites[loin[k]];
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *fond = CouleurVue(m, bt, p0 - P);
					RectVue(f, r, u0, u1, bt.z0, bt.z1, fond, Trait(fond));
				}
				o += "</g>\n";

				// 2. les pièces que le plan traverse, teintées par usage, du sol au-dessous de la dalle
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					const nk_int64 zb = 2 * ZDuNiveau(b, in), zh = zb + 2 * (n.h - NK_PLAN_DALLE);
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &rc = q.rects[k];
							if (coupeA ? !(rc.x0 < plan && plan < rc.x1) : !(rc.y0 < plan && plan < rc.y1))
								continue;
							nk_int64 u0, u1, p0, p1;
							Projeter(face, e, 2 * rc.x0, 2 * rc.y0, 2 * rc.x1, 2 * rc.y1, u0, u1, p0, p1);
							RectVue(f, r, u0, u1, zb, zh, UsageDe(q.type).fond,
									NkString(" fill-opacity=\"0.55\" data-piece=\"") + n.id + "/" + q.id + "\" data-u0=\"" + Ent(u0) + "\" data-u1=\"" +
										Ent(u1) + "\" data-z0=\"" + Ent(zb) + "\" data-z1=\"" + Ent(zh) + "\"");
							if (q.type == "escalier")
								Escalier(f, r, n, q, u0, u1, zb, coupeA);
						}
					}
					// (version 3) les salles que le plan traverse : la corde de leur sol (nu intérieur), « data-salle »
					for (nk_size i = 0; i < n.formes.Size(); ++i) {
						const NkPlanForme &s = n.formes[i];
						if (s.genre != NkPlanGenreForme::NK_SALLE_CERCLE && s.genre != NkPlanGenreForme::NK_SALLE_POLY)
							continue;
						nk_int64 u0, u1;
						if (!CordeSalle(doc, s, face, e, coupeA, plan, u0, u1))
							continue;
						RectVue(f, r, u0, u1, zb, zh, UsageDe(s.type).fond,
								NkString(" fill-opacity=\"0.55\" data-salle=\"") + n.id + "/" + s.id + "\" data-u0=\"" + Ent(u0) + "\" data-u1=\"" +
									Ent(u1) + "\" data-z0=\"" + Ent(zb) + "\" data-z1=\"" + Ent(zh) + "\"");
						if (!s.muet && !s.nom.Empty() && r.X(u1) - r.X(u0) >= 1200)
							f.TexteF(r.X((u0 + u1) / 2), r.Z(zb + n.h) + 70, SurUneLigne(s.nom), "2", "#2B2B2B", "middle", false, true);
					}
				}

				// 3. ce que le plan coupe, noirci
				o += "<g data-coupees=\"1\">\n";
				for (nk_size k = 0; k < coupees.Size(); ++k) {
					const NkPlanBoite &bt = m.boites[coupees[k]];
					nk_int64 u0, u1, p0, p1;
					Projeter(face, e, bt.x0, bt.y0, bt.x1, bt.y1, u0, u1, p0, p1);
					const char *fond = CouleurCoupee(bt.genre);
					RectVue(f, r, u0, u1, bt.z0, bt.z1, fond, Trait(fond));
				}
				// (version 3) la section de chaque solide coupé, avec le nom de son objet (le banc la mesure contre l'OBJ)
				for (nk_size k = 0; k < coupeesS.Size(); ++k) {
					const NkPlanSolide &s = m.solides[idxS[coupeesS[k]]];
					NkVector<P2> h;
					SectionSolide(face, e, s, P, h);
					const char *fond = CouleurCoupee(s.genre);
					PolyVue(f, r, h, fond, Trait(fond) + " data-objet=\"" + m.objets[static_cast<nk_size>(s.objet)] + "\"");
				}
				o += "</g>\n";

				// 4. les noms des pièces coupées
				for (nk_size in = 0; in < b.niveaux.Size(); ++in) {
					const NkPlanNiveau &n = b.niveaux[in];
					const nk_int64 zb = 2 * ZDuNiveau(b, in);
					for (nk_size i = 0; i < n.pieces.Size(); ++i) {
						const NkPlanPiece &q = n.pieces[i];
						if (q.muet || q.nom.Empty())
							continue;
						for (nk_size k = 0; k < q.rects.Size(); ++k) {
							const NkPlanRect &rc = q.rects[k];
							if (coupeA ? !(rc.x0 < plan && plan < rc.x1) : !(rc.y0 < plan && plan < rc.y1))
								continue;
							nk_int64 u0, u1, p0, p1;
							Projeter(face, e, 2 * rc.x0, 2 * rc.y0, 2 * rc.x1, 2 * rc.y1, u0, u1, p0, p1);
							if (r.X(u1) - r.X(u0) >= 1200)
								f.TexteF(r.X((u0 + u1) / 2), r.Z(zb + n.h) + 70, SurUneLigne(q.nom), "2", "#2B2B2B", "middle", false, true);
							break; // un nom par pièce
						}
					}
				}

				// 5. les cotes de niveau, avec la hauteur de chaque étage
				CotesDeNiveau(f, r, b, e.z1, true);
				o += "</g>\n";
			}
		} // namespace

		void NkPlanPlansDeCoupe(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size ib, nk_int64 &xA, nk_int64 &yB) {
			const NkPlanBatiment &b = doc.batiments[ib];
			NkVector<nk_size> idx;
			Etendue e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoitesDu(doc, m, ib, idx, e, idxS);
			// la cible : le milieu de l'escalier le plus grand ; sans escalier, celui de la plus grande pièce fermée.
			// (Première version, 23/12 : le milieu du bâtiment ; sur la maison inventée il tombait DANS le mur entre les
			// deux logements, et tout le dernier étage sortait noirci.)
			nk_int64 aire = 0, aireP = 0, px = (e.x0 + e.x1) / 4, py = (e.y0 + e.y1) / 4;
			xA = px;
			yB = py;
			for (nk_size in = 0; in < b.niveaux.Size(); ++in)
				for (nk_size i = 0; i < b.niveaux[in].pieces.Size(); ++i) {
					const NkPlanPiece &q = b.niveaux[in].pieces[i];
					const bool escalier = q.type == "escalier";
					if (!escalier && NkPlanTypeOuvert(doc, q.type))
						continue;
					for (nk_size k = 0; k < q.rects.Size(); ++k) {
						const NkPlanRect &rc = q.rects[k];
						const nk_int64 a = (rc.x1 - rc.x0) * (rc.y1 - rc.y0);
						if (escalier && a > aire) {
							aire = a;
							xA = (rc.x0 + rc.x1) / 2;
							yB = (rc.y0 + rc.y1) / 2;
						}
						if (!escalier && a > aireP) {
							aireP = a;
							px = (rc.x0 + rc.x1) / 2;
							py = (rc.y0 + rc.y1) / 2;
						}
					}
				}
			// (version 3) les formes comptent aussi : un escalier tournant comme un escalier, une salle comme une pièce
			// (leur aire en unités², arrondie : la comparaison seule compte)
			for (nk_size in = 0; in < b.niveaux.Size(); ++in)
				for (nk_size i = 0; i < b.niveaux[in].formes.Size(); ++i) {
					const NkPlanForme &s = b.niveaux[in].formes[i];
					const bool escalier = s.genre == NkPlanGenreForme::NK_ESCALIER_TOURNANT;
					const bool salle = s.genre == NkPlanGenreForme::NK_SALLE_CERCLE || s.genre == NkPlanGenreForme::NK_SALLE_POLY;
					if (!escalier && (!salle || NkPlanTypeOuvert(doc, s.type)))
						continue;
					NkVector<NkPlanPoint> c;
					nk_int64 a = 0, sx = s.cx, sy = s.cy;
					if (escalier)
						a = NkPlanArrondi(NK_PLAN_PI * static_cast<double>(s.r2) * static_cast<double>(s.r2));
					else {
						NkPlanFormeContour(s, 0, c);
						a = NkPlanArrondi(NkPlanAireDemi(c) * 1e8); // m² -> unités²
						if (s.genre == NkPlanGenreForme::NK_SALLE_POLY) {
							nk_int64 tx = 0, ty = 0;
							for (nk_size k = 0; k < s.points.Size(); ++k)
								tx += s.points[k].x, ty += s.points[k].y;
							sx = tx / static_cast<nk_int64>(s.points.Size());
							sy = ty / static_cast<nk_int64>(s.points.Size());
						}
					}
					if (escalier && a > aire) {
						aire = a;
						xA = sx;
						yB = sy;
					}
					if (!escalier && a > aireP) {
						aireP = a;
						px = sx;
						py = sy;
					}
				}
			if (aire == 0)
				xA = px, yB = py;
			// un plan valable ne rase aucune face de boîte et ne court dans aucun mur qui le longe (un mur parallèle au
			// plan, coupé sur sa longueur, noircirait tout un étage) ; on cherche le plus proche par pas de 2,5 cm.
			// (version 3) Il ne passe par aucun sommet de solide : une arête posée dans le plan ne se coupe pas.
			auto valable = [&](nk_int64 c, bool selonX) {
				for (nk_size k = 0; k < idxS.Size(); ++k) {
					const NkPlanSolide &s = m.solides[idxS[k]];
					for (nk_size j = 0; j < s.sommets.Size(); ++j)
						if ((selonX ? s.sommets[j].x : s.sommets[j].y) == 2 * c)
							return false;
				}
				for (nk_size k = 0; k < idx.Size(); ++k) {
					const NkPlanBoite &bt = m.boites[idx[k]];
					const nk_int64 a0 = selonX ? bt.x0 : bt.y0, a1 = selonX ? bt.x1 : bt.y1;
					const nk_int64 long0 = selonX ? bt.y0 : bt.x0, long1 = selonX ? bt.y1 : bt.x1;
					if (a0 == 2 * c || a1 == 2 * c)
						return false;
					const bool mur = bt.genre == NkPlanGenreBoite::NK_MUR || bt.genre == NkPlanGenreBoite::NK_AUTOUR_OUVERTURE ||
									 bt.genre == NkPlanGenreBoite::NK_MURET;
					if (mur && a0 < 2 * c && 2 * c < a1 && long1 - long0 > a1 - a0)
						return false;
				}
				return true;
			};
			for (int axe = 0; axe < 2; ++axe) {
				nk_int64 &c = axe == 0 ? xA : yB;
				const nk_int64 depart = c;
				for (nk_int64 pas = 0; pas <= 400; ++pas) {
					const nk_int64 essai = depart + (pas % 2 == 0 ? pas / 2 : -(pas + 1) / 2) * 250;
					if (valable(essai, axe == 0)) {
						c = essai;
						break;
					}
				}
			}
		}

		NkString NkPlanSvgFacades(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size ib, nk_int32 numero, nk_int32 total) {
			const NkPlanBatiment &b = doc.batiments[ib];
			NkVector<nk_size> idx;
			Etendue e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoitesDu(doc, m, ib, idx, e, idxS);
			static constexpr nk_int64 cw = 19700, ch = 11500; // quatre cases, deux par deux
			Feuille f;
			const nk_int64 lmax = (e.x1 - e.x0 > e.y1 - e.y0 ? e.x1 - e.x0 : e.y1 - e.y0) + 2 * kSolDeborde;
			f.ech = EchelleVues(lmax, e.z1 - (e.z0 < 0 ? e.z0 : 0) + kSolProfond, cw, ch);
			Entete(f.o, "data-facades", b.id, f.ech);
			if (!e.vide) {
				NkVector<OuvertureVue> O;
				OuverturesDeFacade(doc, b, O);
				static const char *const kOrdre[4] = {"sud", "nord", "est", "ouest"};
				for (int k = 0; k < 4; ++k)
					for (int face = 0; face < 4; ++face)
						if (NkString(NomDuCote(doc, face)) == kOrdre[k])
							Facade(f, doc, b, m, idx, e, O, face, kGauche + (k % 2) * cw, kHaut + (k / 2) * ch, cw, PremierRang(doc, ib), idxS);
			}
			CadreEtCartouche(f, doc, b.nom, b.nom + " · les quatre façades, vues de face, à la même échelle", numero, total);
			f.o += "</svg>\n";
			return f.o;
		}

		NkString NkPlanSvgCoupes(const NkPlanDocument &doc, const NkPlanMaquette &m, nk_size ib, nk_int32 numero, nk_int32 total) {
			const NkPlanBatiment &b = doc.batiments[ib];
			NkVector<nk_size> idx;
			Etendue e;
			NkVector<nk_size> idxS; // (version 3) les solides du bâtiment
			BoitesDu(doc, m, ib, idx, e, idxS);
			static constexpr nk_int64 cw = 39400, ch = 11500; // deux cases, l'une sous l'autre
			Feuille f;
			const nk_int64 lmax = (e.x1 - e.x0 > e.y1 - e.y0 ? e.x1 - e.x0 : e.y1 - e.y0) + 2 * kSolDeborde;
			f.ech = EchelleVues(lmax, e.z1 - (e.z0 < 0 ? e.z0 : 0) + kSolProfond, cw, ch);
			Entete(f.o, "data-coupes", b.id, f.ech);
			if (!e.vide) {
				nk_int64 xA = 0, yB = 0;
				NkPlanPlansDeCoupe(doc, m, ib, xA, yB);
				Coupe(f, doc, b, m, idx, e, true, xA, kGauche, kHaut, cw, idxS);
				Coupe(f, doc, b, m, idx, e, false, yB, kGauche, kHaut + ch, cw, idxS);
			}
			CadreEtCartouche(f, doc, b.nom, b.nom + " · les coupes A et B", numero, total);
			f.o += "</svg>\n";
			return f.o;
		}

	} // namespace plan
} // namespace nkentseu
