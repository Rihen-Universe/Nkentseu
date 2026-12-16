// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexNoeudsMelange.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « MELANGER ET CALCULER » (16/12/2026) : poser une matiere sur une autre par le relief, choisir une part des
// gris, les etirer, les comparer, ou ecrire sa propre formule. Regles du fichier : voir NkTexInterne.h.

#include "NKCore/Text/NkSnprintf.h"
#include "NKTexture/NkTexInterne.h"

namespace nkentseu {
	namespace textures {

		using namespace texcalcul;

		namespace {
			using G = NkTexGenre;

			bool MelangeHauteur(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 T = e.taille;
				const float32 doux = e.r[0], niveau = e.r[1];
				o[1].Creer(T, T, 1);
				o[2].Creer(T, T, 1);
				ParPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					// masque noir : le fond ; blanc : le dessus ; entre les deux, le plus HAUT des deux gagne
					const float32 a = e.Gris(2, x, y), b = e.Gris(3, x, y);
					const float32 k = Marche(-doux, doux, b - a + niveau + 2.f * Borne(e.Gris(4, x, y), 0.f, 1.f) - 1.f);
					for (int32 q = 0; q < 3; ++q)
						p[q] = Melange(e.Canal(0, x, y, q), e.Canal(1, x, y, q), k);
					o[1].px[(usize)(y * T + x)] = Melange(a, b, k);
					o[2].px[(usize)(y * T + x)] = k;
				});
				return true;
			}

			bool Courbe(const Vue &e, float32, NkTexImage *o, NkString &) {
				float32 m[5]; // les pentes : jamais de bosse entre deux points (une courbe qui monte ne redescend pas)
				for (int32 i = 0; i < 5; ++i) {
					const float32 g = i > 0 ? e.r[i] - e.r[i - 1] : e.r[1] - e.r[0], d = i < 4 ? e.r[i + 1] - e.r[i] : e.r[4] - e.r[3];
					m[i] = g * d > 0.f ? 2.f * g * d / (g + d) : 0.f;
				}
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 t = Borne(e.Gris(0, x, y), 0.f, 1.f) * 4.f;
					const int32 i = t >= 4.f ? 3 : (int32)t;
					const float32 f = t - (float32)i, f2 = f * f, f3 = f2 * f;
					p[0] = Borne((2.f * f3 - 3.f * f2 + 1.f) * e.r[i] + (f3 - 2.f * f2 + f) * m[i] + (3.f * f2 - 2.f * f3) * e.r[i + 1] + (f3 - f2) * m[i + 1], 0.f, 1.f);
				});
				return true;
			}

			bool Plage(const Vue &e, float32, NkTexImage *o, NkString &) {
				const float32 c = e.r[0], demi = 0.5f * e.r[1], doux = e.r[2];
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = 1.f - Marche(demi, demi + doux + 1e-4f, Absolu(e.Gris(0, x, y) - c)); });
				return true;
			}

			/// Le gris que `part` des points ne depassent pas (compte sur toute l'image, en 4096 paliers).
			struct Repartis {
					NkVector<int32> n;
					float32 bas = 1e30f, haut = -1e30f;
					int32 tout = 0;
					explicit Repartis(const Vue &e) {
						const int32 T = e.taille;
						for (int32 y = 0; y < T; ++y)
							for (int32 x = 0; x < T; ++x) {
								const float32 g = e.Gris(0, x, y);
								bas = g < bas ? g : bas;
								haut = g > haut ? g : haut;
							}
						n.Resize(4096u, 0);
						tout = T * T;
						if (haut > bas)
							for (int32 y = 0; y < T; ++y)
								for (int32 x = 0; x < T; ++x)
									++n[(usize)Borne((e.Gris(0, x, y) - bas) / (haut - bas) * 4096.f, 0.f, 4095.f)];
					}
					float32 Gris(float32 part) const {
						const float32 vise = part * (float32)tout;
						float32 s = 0.f;
						for (int32 i = 0; i < 4096; ++i) {
							const float32 c = (float32)n[(usize)i];
							if (s + c >= vise)
								return bas + (haut - bas) * ((float32)i + (c > 0.f ? (vise - s) / c : 0.f)) / 4096.f;
							s += c;
						}
						return haut;
					}
			};

			bool Quantite(const Vue &e, float32, NkTexImage *o, NkString &) {
				const Repartis h(e);
				const float32 q = e.r[0], doux = e.r[1] * 0.5f * (h.haut - h.bas) + 1e-5f;
				const float32 seuil = q <= 0.f ? h.haut + 2.f * doux : q >= 1.f ? h.bas - 2.f * doux : h.Gris(1.f - q);
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = Marche(seuil - doux, seuil + doux, e.Gris(0, x, y)); });
				return true;
			}

			bool Etirer(const Vue &e, float32, NkTexImage *o, NkString &) {
				const Repartis h(e);
				const float32 a = h.Gris(e.r[0]), b = h.Gris(1.f - e.r[0]);
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) { p[0] = b > a ? Borne((e.Gris(0, x, y) - a) / (b - a), 0.f, 1.f) : 0.5f; });
				return true;
			}

			bool Fonction(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0);
				const float32 k = e.r[1], plus = e.r[2];
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 t = e.Gris(0, x, y) * k + plus;
					float32 q = 0.f;
					switch (genre) {
						case 1: q = 1.f - Absolu(2.f * Frac(t) - 1.f); break;
						case 2: q = Frac(t); break;
						case 3: q = math::NkSqrt(t > 0.f ? t : 0.f); break;
						case 4: q = t * t; break;
						case 5: q = Absolu(2.f * t - 1.f); break;
						case 6: q = math::NkFloor(t + 0.5f); break;
						default: q = 0.5f + 0.5f * math::NkSin(2.f * kPi * t); break;
					}
					p[0] = Borne(q, 0.f, 1.f);
				});
				return true;
			}

			bool Comparer(const Vue &e, float32, NkTexImage *o, NkString &) {
				const int32 genre = e.Entier(0);
				const float32 doux = e.r[1];
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 d = e.Gris(0, x, y) - e.Gris(1, x, y);
					p[0] = genre == 2 ? 1.f - Marche(0.f, doux > 0.f ? 2.f * doux : 1e-4f, Absolu(d)) : Marche(-doux, doux, genre == 1 ? -d : d);
				});
				return true;
			}

			bool Ajuster(const Vue &e, float32, NkTexImage *o, NkString &) {
				const bool borner = e.Entier(2) == 0;
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 q = e.Gris(0, x, y) * e.r[0] + e.r[1];
					p[0] = borner ? Borne(q, 0.f, 1.f) : q;
				});
				return true;
			}

			// ── LA FORMULE ─────────────────────────────────────────────────────────────
			/// Une petite formule (« a * (1 - b) + 0.2 »), mise a plat une fois, puis jouee sur chaque point avec une pile.
			struct FormuleLue {
					struct Pas {
							uint8 op;
							float32 v;
					};
					enum : uint8 { NK_NOMBRE, NK_LETTRE, NK_PLUS, NK_MOINS, NK_FOIS, NK_DIVISE, NK_PUISSANCE, NK_OPPOSE, NK_GRAND, NK_PETIT, NK_FONCTION };
					NkVector<Pas> pas;
					const char *p = nullptr, *debut = nullptr;
					NkString faute;
					int32 pile = 0, profond = 0;

					static constexpr int32 kPile = 32;
					struct Fct {
							const char *nom;
							int32 args;
					};
					static const Fct *Fcts(int32 &n) {
						static const Fct k[] = {{"sin", 1}, {"cos", 1}, {"abs", 1}, {"racine", 1}, {"sqrt", 1}, {"plancher", 1}, {"floor", 1}, {"fraction", 1}, {"frac", 1},
												{"borne", 1}, {"min", 2}, {"max", 2}, {"puissance", 2}, {"pow", 2}, {"melange", 3}, {"mix", 3}, {"marche", 3}, {"smoothstep", 3}};
						n = (int32)(sizeof(k) / sizeof(k[0]));
						return k;
					}
					void Rate(const char *quoi) {
						if (!faute.Empty())
							return;
						char b[160];
						NkSnprintf(b, sizeof(b), "formule : %s, a la lettre %d", quoi, (int)(p - debut) + 1);
						faute = NkString(b);
					}
					void Poser(uint8 op, float32 v, int32 effet) {
						pas.PushBack({op, v});
						pile += effet;
						if (pile > kPile)
							Rate("trop longue");
					}
					bool Mange(char c) {
						while (*p == ' ')
							++p;
						if (*p != c)
							return false;
						++p;
						return true;
					}
					void Atome() {
						if (Mange('(')) {
							Comparaison();
							if (!Mange(')'))
								Rate("il manque une parenthese");
							return;
						}
						if ((*p >= '0' && *p <= '9') || *p == '.') {
							float32 v = 0.f, f = 1.f;
							for (; *p >= '0' && *p <= '9'; ++p)
								v = v * 10.f + (float32)(*p - '0');
							if (*p == '.')
								for (++p; *p >= '0' && *p <= '9'; ++p)
									v += (f *= 0.1f) * (float32)(*p - '0');
							return Poser(NK_NOMBRE, v, 1);
						}
						char mot[16] = {};
						int32 l = 0;
						const char *const avant = p;
						for (; (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z'); ++p)
							if (l < 15)
								mot[l++] = (char)(*p | 32);
						if (l == 1 && mot[0] >= 'a' && mot[0] <= 'd')
							return Poser(NK_LETTRE, (float32)(mot[0] - 'a'), 1);
						if (Est(mot, "u") || Est(mot, "v") || Est(mot, "pi"))
							return Est(mot, "pi") ? Poser(NK_NOMBRE, kPi, 1) : Poser(NK_LETTRE, mot[0] == 'u' ? 4.f : 5.f, 1);
						int32 n = 0;
						const Fct *const k = Fcts(n);
						for (int32 i = 0; i < n; ++i)
							if (Est(mot, k[i].nom)) {
								if (!Mange('('))
									return Rate("il faut une parenthese apres ce mot");
								for (int32 a = 0; a < k[i].args; ++a) {
									if (a && !Mange(',') && !Mange(';'))
										return Rate("il manque une valeur");
									Comparaison();
								}
								if (!Mange(')'))
									return Rate("il manque une parenthese");
								return Poser(NK_FONCTION, (float32)i, 1 - k[i].args);
							}
						p = avant;
						Rate(*p ? "mot inconnu (a b c d u v, un nombre, sin, abs, min, max...)" : "elle s'arrete trop tot");
					}
					void Facteur() {
						if (++profond > 64)
							return Rate("trop de parentheses");
						if (Mange('-')) {
							Facteur();
							Poser(NK_OPPOSE, 0.f, 0);
						} else {
							Atome();
							if (faute.Empty() && Mange('^')) {
								Facteur();
								Poser(NK_PUISSANCE, 0.f, -1);
							}
						}
						--profond;
					}
					void Produit() {
						Facteur();
						while (faute.Empty()) {
							const bool fois = Mange('*');
							if (!fois && !Mange('/'))
								return;
							Facteur();
							Poser(fois ? NK_FOIS : NK_DIVISE, 0.f, -1);
						}
					}
					void Somme() {
						Produit();
						while (faute.Empty()) {
							const bool plus = Mange('+');
							if (!plus && !Mange('-'))
								return;
							Produit();
							Poser(plus ? NK_PLUS : NK_MOINS, 0.f, -1);
						}
					}
					void Comparaison() {
						Somme();
						const bool grand = faute.Empty() && Mange('>');
						if (!grand && !(faute.Empty() && Mange('<')))
							return;
						Somme();
						Poser(grand ? NK_GRAND : NK_PETIT, 0.f, -1);
					}
					bool Lire(const char *texte) {
						p = debut = texte ? texte : "";
						Comparaison();
						while (*p == ' ')
							++p;
						if (*p)
							Rate("un signe manque ou est en trop");
						return faute.Empty();
					}
					float32 Jouer(const float32 lettres[6]) const {
						float32 s[kPile + 4] = {};
						int32 n = 0;
						for (const Pas &q : pas) {
							float32 *const t = s + n; // t[-1] : le dernier pose
							switch (q.op) {
								case NK_NOMBRE: s[n++] = q.v; break;
								case NK_LETTRE: s[n++] = lettres[(int32)q.v]; break;
								case NK_PLUS: t[-2] += t[-1]; --n; break;
								case NK_MOINS: t[-2] -= t[-1]; --n; break;
								case NK_FOIS: t[-2] *= t[-1]; --n; break;
								case NK_DIVISE: t[-2] = t[-1] != 0.f ? t[-2] / t[-1] : 0.f; --n; break;
								case NK_PUISSANCE: t[-2] = t[-2] > 0.f ? math::NkPow(t[-2], t[-1]) : 0.f; --n; break;
								case NK_OPPOSE: t[-1] = -t[-1]; break;
								case NK_GRAND: t[-2] = t[-2] > t[-1] ? 1.f : 0.f; --n; break;
								case NK_PETIT: t[-2] = t[-2] < t[-1] ? 1.f : 0.f; --n; break;
								default:
									switch ((int32)q.v) {
										case 0: t[-1] = math::NkSin(t[-1]); break;
										case 1: t[-1] = math::NkCos(t[-1]); break;
										case 2: t[-1] = Absolu(t[-1]); break;
										case 3:
										case 4: t[-1] = math::NkSqrt(t[-1] > 0.f ? t[-1] : 0.f); break;
										case 5:
										case 6: t[-1] = math::NkFloor(t[-1]); break;
										case 7:
										case 8: t[-1] = t[-1] - math::NkFloor(t[-1]); break;
										case 9: t[-1] = Borne(t[-1], 0.f, 1.f); break;
										case 10: t[-2] = t[-2] < t[-1] ? t[-2] : t[-1]; --n; break;
										case 11: t[-2] = t[-2] > t[-1] ? t[-2] : t[-1]; --n; break;
										case 12:
										case 13: t[-2] = t[-2] > 0.f ? math::NkPow(t[-2], t[-1]) : 0.f; --n; break;
										case 14:
										case 15: t[-3] = Melange(t[-3], t[-2], t[-1]); n -= 2; break;
										default: t[-3] = Marche(t[-3], t[-2], t[-1]); n -= 2; break;
									}
									break;
							}
						}
						return s[0];
					}
			};

			bool Formule(const Vue &e, float32, NkTexImage *o, NkString &err) {
				FormuleLue f;
				if (!f.Lire(e.t[0])) {
					err = f.faute;
					return false;
				}
				const bool borner = e.Entier(1) == 0;
				ParPixel(o[0], e.taille, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
					const float32 l[6] = {e.Gris(0, x, y), e.Gris(1, x, y), e.Gris(2, x, y), e.Gris(3, x, y), u, v};
					const float32 q = f.Jouer(l);
					p[0] = borner ? Borne(q, 0.f, 1.f) : q;
				});
				return true;
			}

#define NK_ENTREE {{"entree", false, 0.5f}}, 0, {{"valeur"}}, 0
			const NkTexNature kMelange[] = {
				{"melange_hauteur", "Mélange par la hauteur", "Melange", "Pose une matière sur une autre en commençant par les creux : sable entre les pavés, mousse, neige, boue.", "height_blend|height_lerp|melanger_matieres|material_blend", {{"fond", true, 0.3f}, {"dessus", true, 0.7f}, {"haut_fond", false, 0.5f}, {"haut_dessus", false, 0.5f}, {"masque", false, 0.5f}}, 0,
				 {{"couleur", true}, {"hauteur"}, {"masque"}}, 0, {{"douceur", G::NK_REEL, 0.001f, 1.f, 0.08f, nullptr, "bord net ou fondu entre les deux"}, {"niveau", G::NK_REEL, -1.f, 1.f, 0.f, nullptr, "fait monter le dessus, comme l'eau dans un bassin"}}, 0, MelangeHauteur},
				{"courbe", "Courbe de profil", "Base", "Redessine les gris en cinq points : du plus sombre au plus clair.", "curve|curves|courbes|profil_libre|tone", NK_ENTREE,
				 {{"noir", G::NK_REEL, 0.f, 1.f, 0.f, nullptr, "ce que devient le noir"}, {"sombre", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "ce que devient le gris sombre"}, {"moyen", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "ce que devient le gris moyen"},
				  {"clair", G::NK_REEL, 0.f, 1.f, 0.9f, nullptr, "ce que devient le gris clair"}, {"blanc", G::NK_REEL, 0.f, 1.f, 1.f, nullptr, "ce que devient le blanc"}}, 0, Courbe},
				{"tranche", "Choisir une tranche de gris", "Melange", "Blanc pour les gris proches d'un gris choisi, noir ailleurs : une seule couche, une seule hauteur.", "histogram_select|isoler|plage_de_gris", NK_ENTREE,
				 {{"centre", G::NK_REEL, 0.f, 1.f, 0.5f, nullptr, "le gris à garder"}, {"largeur", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "combien de gris autour"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.05f, nullptr, "bord net ou fondu"}}, 0, Plage},
				{"quantite", "Quantité de blanc", "Melange", "Garde exactement la part voulue des points les plus clairs : 30 % de rouille, 10 % de trous.", "histogram_scan|couverture|pourcentage|coverage|part", NK_ENTREE,
				 {{"quantite", G::NK_REEL, 0.f, 1.f, 0.3f, nullptr, "part de l'image qui devient blanche"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.1f, nullptr, "bord net ou fondu"}}, 0, Quantite},
				{"etirer", "Étirer les gris", "Melange", "Ramène le point le plus sombre au noir et le plus clair au blanc, tout seul.", "auto_levels|normalize|normaliser|niveaux_auto|stretch", NK_ENTREE,
				 {{"coupe", G::NK_REEL, 0.f, 0.4f, 0.005f, nullptr, "part des points extrêmes qu'on laisse saturer"}}, 0, Etirer},
				{"fonction", "Fonction", "Melange", "Passe les gris dans une fonction : anneaux, courbes de niveau, rayures qui suivent un relief.", "sinus|sine|frac|racine|function|anneaux", NK_ENTREE,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "sinus|triangle|fraction|racine|carre|absolu|arrondi", "la fonction"}, {"fois", G::NK_REEL, -64.f, 64.f, 6.f, nullptr, "multiplie avant : le nombre d'anneaux"}, {"plus", G::NK_REEL, -8.f, 8.f, 0.f, nullptr, "ajoute avant : décale les anneaux"}}, 0, Fonction},
				{"comparer", "Comparer", "Melange", "Blanc là où une image dépasse l'autre.", "greater|less|plus_grand|plus_petit|compare", {{"a", false, 0.5f}, {"b", false, 0.5f}}, 0, {{"valeur"}}, 0,
				 {{"genre", G::NK_CHOIX, 0.f, 1.f, 0.f, "plus_grand|plus_petit|egal", "a par rapport à b"}, {"douceur", G::NK_REEL, 0.f, 1.f, 0.02f, nullptr, "bord net ou fondu"}}, 0, Comparer},
				{"ajuster", "Multiplier et ajouter", "Melange", "Multiplie un gris par un nombre, puis en ajoute un autre.", "multiply_add|scale_bias|gain|offset|doser", NK_ENTREE,
				 {{"fois", G::NK_REEL, -8.f, 8.f, 1.5f, nullptr, "multiplie"}, {"plus", G::NK_REEL, -4.f, 4.f, 0.f, nullptr, "ajoute ensuite"}, {"borner", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "garder le résultat entre 0 et 1"}}, 0, Ajuster},
				{"formule", "Formule", "Melange", "Ta propre opération sur quatre images, écrite comme en maths : a * (1 - b) + 0.2", "expression|custom|pixel_processor|equation|script", {{"a", false, 0.5f}, {"b", false, 0.5f}, {"c", false, 0.5f}, {"d", false, 0.5f}}, 0, {{"valeur"}}, 0,
				 {{"formule", G::NK_TEXTE, 0.f, 1.f, 0.f, "max(a, b) * (0.5 + 0.5 * c)", "a b c d : les images ; + - * / ^ < > ; sin cos abs racine fraction plancher min max melange marche borne"}, {"borner", G::NK_CHOIX, 0.f, 1.f, 0.f, "oui|non", "garder le résultat entre 0 et 1"}}, 0, Formule},
			};
#undef NK_ENTREE
		} // namespace

		const NkTexNature *NkTexNoeudsMelange(uint32 &n) {
			n = (uint32)(sizeof(kMelange) / sizeof(kMelange[0]));
			return kMelange;
		}

	} // namespace textures
} // namespace nkentseu
