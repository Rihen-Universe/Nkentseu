// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexBlendNodes.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES NOEUDS « MELANGER ET CALCULER » (16/12/2026) : poser une matiere sur une autre par le relief, choisir une part
// des gris, les etirer, les comparer, ou ecrire sa propre formule. Regles du fichier : voir NkTexInternal.h.

#include "NKCore/Text/NkSnprintf.h"
#include "NKTexture/NkTexInternal.h"

namespace nkentseu {
	namespace textures {

		using namespace texcompute;

		namespace {
			using G = NkTexCategory;

			bool BlendHeight(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 T = e.size;
				const float32 soft = e.r[0], level = e.r[1];
				o[1].Create(T, T, 1);
				o[2].Create(T, T, 1);
				ForEachPixel(o[0], T, 3, [&](int32 x, int32 y, float32, float32, float32 *p) {
					// masque noir : le fond ; blanc : le dessus ; entre les deux, le plus HAUT des deux gagne
					const float32 a = e.Gray(2, x, y), b = e.Gray(3, x, y);
					const float32 k =
						SmoothStep(-soft, soft, b - a + level + 2.f * Clamp(e.Gray(4, x, y), 0.f, 1.f) - 1.f);
					for (int32 q = 0; q < 3; ++q)
						p[q] = Blend(e.Channel(0, x, y, q), e.Channel(1, x, y, q), k);
					o[1].px[(usize)(y * T + x)] = Blend(a, b, k);
					o[2].px[(usize)(y * T + x)] = k;
				});
				return true;
			}

			bool Curve(const View &e, float32, NkTexImage *o, NkString &) {
				float32 m[5]; // les pentes : jamais de bosse entre deux points (une courbe qui monte ne redescend pas)
				for (int32 i = 0; i < 5; ++i) {
					const float32 g = i > 0 ? e.r[i] - e.r[i - 1] : e.r[1] - e.r[0],
								  d = i < 4 ? e.r[i + 1] - e.r[i] : e.r[4] - e.r[3];
					m[i] = g * d > 0.f ? 2.f * g * d / (g + d) : 0.f;
				}
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 t = Clamp(e.Gray(0, x, y), 0.f, 1.f) * 4.f;
					const int32 i = t >= 4.f ? 3 : (int32)t;
					const float32 f = t - (float32)i, f2 = f * f, f3 = f2 * f;
					p[0] = Clamp((2.f * f3 - 3.f * f2 + 1.f) * e.r[i] + (f3 - 2.f * f2 + f) * m[i] +
									 (3.f * f2 - 2.f * f3) * e.r[i + 1] + (f3 - f2) * m[i + 1],
								 0.f, 1.f);
				});
				return true;
			}

			bool Range(const View &e, float32, NkTexImage *o, NkString &) {
				const float32 c = e.r[0], half = 0.5f * e.r[1], soft = e.r[2];
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					p[0] = 1.f - SmoothStep(half, half + soft + 1e-4f, Absolute(e.Gray(0, x, y) - c));
				});
				return true;
			}

			/// Le gris que `part` des points ne depassent pas (compte sur toute l'image, en 4096 paliers).
			struct Distributed {
					NkVector<int32> n;
					float32 bottom = 1e30f, top = -1e30f;
					int32 all = 0;

					explicit Distributed(const View &e) {
						const int32 T = e.size;
						for (int32 y = 0; y < T; ++y)
							for (int32 x = 0; x < T; ++x) {
								const float32 g = e.Gray(0, x, y);
								bottom = g < bottom ? g : bottom;
								top = g > top ? g : top;
							}
						n.Resize(4096u, 0);
						all = T * T;
						if (top > bottom)
							for (int32 y = 0; y < T; ++y)
								for (int32 x = 0; x < T; ++x)
									++n[(usize)Clamp((e.Gray(0, x, y) - bottom) / (top - bottom) * 4096.f, 0.f,
													 4095.f)];
					}

					float32 Gray(float32 part) const {
						const float32 aim = part * (float32)all;
						float32 s = 0.f;
						for (int32 i = 0; i < 4096; ++i) {
							const float32 c = (float32)n[(usize)i];
							if (s + c >= aim)
								return bottom +
									   (top - bottom) * ((float32)i + (c > 0.f ? (aim - s) / c : 0.f)) / 4096.f;
							s += c;
						}
						return top;
					}
			};

			bool Quantity(const View &e, float32, NkTexImage *o, NkString &) {
				const Distributed h(e);
				const float32 q = e.r[0], soft = e.r[1] * 0.5f * (h.top - h.bottom) + 1e-5f;
				const float32 threshold = q <= 0.f	 ? h.top + 2.f * soft
										  : q >= 1.f ? h.bottom - 2.f * soft
													 : h.Gray(1.f - q);
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					p[0] = SmoothStep(threshold - soft, threshold + soft, e.Gray(0, x, y));
				});
				return true;
			}

			bool Stretch(const View &e, float32, NkTexImage *o, NkString &) {
				const Distributed h(e);
				const float32 a = h.Gray(e.r[0]), b = h.Gray(1.f - e.r[0]);
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					p[0] = b > a ? Clamp((e.Gray(0, x, y) - a) / (b - a), 0.f, 1.f) : 0.5f;
				});
				return true;
			}

			bool Function(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				const float32 k = e.r[1], more = e.r[2];
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 t = e.Gray(0, x, y) * k + more;
					float32 q = 0.f;
					switch (category) {
						case 1:
							q = 1.f - Absolute(2.f * Frac(t) - 1.f);
							break;
						case 2:
							q = Frac(t);
							break;
						case 3:
							q = math::NkSqrt(t > 0.f ? t : 0.f);
							break;
						case 4:
							q = t * t;
							break;
						case 5:
							q = Absolute(2.f * t - 1.f);
							break;
						case 6:
							q = math::NkFloor(t + 0.5f);
							break;
						default:
							q = 0.5f + 0.5f * math::NkSin(2.f * kPi * t);
							break;
					}
					p[0] = Clamp(q, 0.f, 1.f);
				});
				return true;
			}

			bool Compare(const View &e, float32, NkTexImage *o, NkString &) {
				const int32 category = e.Integer(0);
				const float32 soft = e.r[1];
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 d = e.Gray(0, x, y) - e.Gray(1, x, y);
					p[0] = category == 2 ? 1.f - SmoothStep(0.f, soft > 0.f ? 2.f * soft : 1e-4f, Absolute(d))
										 : SmoothStep(-soft, soft, category == 1 ? -d : d);
				});
				return true;
			}

			bool Adjust(const View &e, float32, NkTexImage *o, NkString &) {
				const bool clamp = e.Integer(2) == 0;
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32, float32, float32 *p) {
					const float32 q = e.Gray(0, x, y) * e.r[0] + e.r[1];
					p[0] = clamp ? Clamp(q, 0.f, 1.f) : q;
				});
				return true;
			}

			// ── LA FORMULE ─────────────────────────────────────────────────────────────
			/// Une petite formule (« a * (1 - b) + 0.2 »), mise a plat une fois, puis jouee sur chaque point avec une
			/// pile.
			struct FormulaRead {
					struct Step {
							uint8 op;
							float32 v;
					};

					enum : uint8 {
						NK_NUMBER,
						NK_LETTER,
						NK_PLUS,
						NK_MOINS,
						NK_TIMES,
						NK_DIVISE,
						NK_PUISSANCE,
						NK_OPPOSE,
						NK_GRAND,
						NK_SMALLER,
						NK_FONCTION
					};

					NkVector<Step> step;
					const char *p = nullptr, *start = nullptr;
					NkString fault;
					int32 stack = 0, deep = 0;

					static constexpr int32 kStack = 32;

					struct Fct {
							const char *name;
							int32 args;
					};

					static const Fct *Fcts(int32 &n) {
						static const Fct k[] = {{"sin", 1},		  {"cos", 1},		{"abs", 1},		{"racine", 1},
												{"sqrt", 1},	  {"plancher", 1},	{"floor", 1},	{"fraction", 1},
												{"frac", 1},	  {"borne", 1},		{"min", 2},		{"max", 2},
												{"puissance", 2}, {"pow", 2},		{"melange", 3}, {"mix", 3},
												{"marche", 3},	  {"smoothstep", 3}};
						n = (int32)(sizeof(k) / sizeof(k[0]));
						return k;
					}

					void Rate(const char *what) {
						if (!fault.Empty())
							return;
						char b[160];
						NkSnprintf(b, sizeof(b), "formule : %s, a la lettre %d", what, (int)(p - start) + 1);
						fault = NkString(b);
					}

					void Place(uint8 op, float32 v, int32 effect) {
						step.PushBack({op, v});
						stack += effect;
						if (stack > kStack)
							Rate("trop longue");
					}

					bool Consume(char c) {
						while (*p == ' ')
							++p;
						if (*p != c)
							return false;
						++p;
						return true;
					}

					void Atom() {
						if (Consume('(')) {
							Comparison();
							if (!Consume(')'))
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
							return Place(NK_NUMBER, v, 1);
						}
						char word[16] = {};
						int32 l = 0;
						const char *const before = p;
						for (; (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z'); ++p)
							if (l < 15)
								word[l++] = (char)(*p | 32);
						if (l == 1 && word[0] >= 'a' && word[0] <= 'd')
							return Place(NK_LETTER, (float32)(word[0] - 'a'), 1);
						if (Equals(word, "u") || Equals(word, "v") || Equals(word, "pi"))
							return Equals(word, "pi") ? Place(NK_NUMBER, kPi, 1)
													  : Place(NK_LETTER, word[0] == 'u' ? 4.f : 5.f, 1);
						int32 n = 0;
						const Fct *const k = Fcts(n);
						for (int32 i = 0; i < n; ++i)
							if (Equals(word, k[i].name)) {
								if (!Consume('('))
									return Rate("il faut une parenthese apres ce mot");
								for (int32 a = 0; a < k[i].args; ++a) {
									if (a && !Consume(',') && !Consume(';'))
										return Rate("il manque une valeur");
									Comparison();
								}
								if (!Consume(')'))
									return Rate("il manque une parenthese");
								return Place(NK_FONCTION, (float32)i, 1 - k[i].args);
							}
						p = before;
						Rate(*p ? "mot inconnu (a b c d u v, un nombre, sin, abs, min, max...)"
								: "elle s'arrete trop tot");
					}

					void Factor() {
						if (++deep > 64)
							return Rate("trop de parentheses");
						if (Consume('-')) {
							Factor();
							Place(NK_OPPOSE, 0.f, 0);
						} else {
							Atom();
							if (fault.Empty() && Consume('^')) {
								Factor();
								Place(NK_PUISSANCE, 0.f, -1);
							}
						}
						--deep;
					}

					void Produce() {
						Factor();
						while (fault.Empty()) {
							const bool times = Consume('*');
							if (!times && !Consume('/'))
								return;
							Factor();
							Place(times ? NK_TIMES : NK_DIVISE, 0.f, -1);
						}
					}

					void Sum() {
						Produce();
						while (fault.Empty()) {
							const bool more = Consume('+');
							if (!more && !Consume('-'))
								return;
							Produce();
							Place(more ? NK_PLUS : NK_MOINS, 0.f, -1);
						}
					}

					void Comparison() {
						Sum();
						const bool big = fault.Empty() && Consume('>');
						if (!big && !(fault.Empty() && Consume('<')))
							return;
						Sum();
						Place(big ? NK_GRAND : NK_SMALLER, 0.f, -1);
					}

					bool Read(const char *text) {
						p = start = text ? text : "";
						Comparison();
						while (*p == ' ')
							++p;
						if (*p)
							Rate("un signe manque ou est en trop");
						return fault.Empty();
					}

					float32 Apply(const float32 letters[6]) const {
						float32 s[kStack + 4] = {};
						int32 n = 0;
						for (const Step &q : step) {
							float32 *const t = s + n; // t[-1] : le dernier pose
							switch (q.op) {
								case NK_NUMBER:
									s[n++] = q.v;
									break;
								case NK_LETTER:
									s[n++] = letters[(int32)q.v];
									break;
								case NK_PLUS:
									t[-2] += t[-1];
									--n;
									break;
								case NK_MOINS:
									t[-2] -= t[-1];
									--n;
									break;
								case NK_TIMES:
									t[-2] *= t[-1];
									--n;
									break;
								case NK_DIVISE:
									t[-2] = t[-1] != 0.f ? t[-2] / t[-1] : 0.f;
									--n;
									break;
								case NK_PUISSANCE:
									t[-2] = t[-2] > 0.f ? math::NkPow(t[-2], t[-1]) : 0.f;
									--n;
									break;
								case NK_OPPOSE:
									t[-1] = -t[-1];
									break;
								case NK_GRAND:
									t[-2] = t[-2] > t[-1] ? 1.f : 0.f;
									--n;
									break;
								case NK_SMALLER:
									t[-2] = t[-2] < t[-1] ? 1.f : 0.f;
									--n;
									break;
								default:
									switch ((int32)q.v) {
										case 0:
											t[-1] = math::NkSin(t[-1]);
											break;
										case 1:
											t[-1] = math::NkCos(t[-1]);
											break;
										case 2:
											t[-1] = Absolute(t[-1]);
											break;
										case 3:
										case 4:
											t[-1] = math::NkSqrt(t[-1] > 0.f ? t[-1] : 0.f);
											break;
										case 5:
										case 6:
											t[-1] = math::NkFloor(t[-1]);
											break;
										case 7:
										case 8:
											t[-1] = t[-1] - math::NkFloor(t[-1]);
											break;
										case 9:
											t[-1] = Clamp(t[-1], 0.f, 1.f);
											break;
										case 10:
											t[-2] = t[-2] < t[-1] ? t[-2] : t[-1];
											--n;
											break;
										case 11:
											t[-2] = t[-2] > t[-1] ? t[-2] : t[-1];
											--n;
											break;
										case 12:
										case 13:
											t[-2] = t[-2] > 0.f ? math::NkPow(t[-2], t[-1]) : 0.f;
											--n;
											break;
										case 14:
										case 15:
											t[-3] = Blend(t[-3], t[-2], t[-1]);
											n -= 2;
											break;
										default:
											t[-3] = SmoothStep(t[-3], t[-2], t[-1]);
											n -= 2;
											break;
									}
									break;
							}
						}
						return s[0];
					}
			};

			bool Formula(const View &e, float32, NkTexImage *o, NkString &err) {
				FormulaRead f;
				if (!f.Read(e.t[0])) {
					err = f.fault;
					return false;
				}
				const bool clamp = e.Integer(1) == 0;
				ForEachPixel(o[0], e.size, 1, [&](int32 x, int32 y, float32 u, float32 v, float32 *p) {
					const float32 l[6] = {e.Gray(0, x, y), e.Gray(1, x, y), e.Gray(2, x, y), e.Gray(3, x, y), u, v};
					const float32 q = f.Apply(l);
					p[0] = clamp ? Clamp(q, 0.f, 1.f) : q;
				});
				return true;
			}

#define NK_INPUT {{"entree", false, 0.5f}}, 0, {{"valeur"}}, 0
			const NkTexKind kBlend[] = {
				{"melange_hauteur",
				 "Mélange par la hauteur",
				 "Melange",
				 "Pose une matière sur une autre en commençant par les creux : sable entre les pavés, mousse, neige, "
				 "boue.",
				 "height_blend|height_lerp|melanger_matieres|material_blend",
				 {{"fond", true, 0.3f},
				  {"dessus", true, 0.7f},
				  {"haut_fond", false, 0.5f},
				  {"haut_dessus", false, 0.5f},
				  {"masque", false, 0.5f}},
				 0,
				 {{"couleur", true}, {"hauteur"}, {"masque"}},
				 0,
				 {{"douceur", G::NK_TexCategory_Real, 0.001f, 1.f, 0.08f, nullptr, "bord net ou fondu entre les deux"},
				  {"niveau", G::NK_TexCategory_Real, -1.f, 1.f, 0.f, nullptr,
				   "fait monter le dessus, comme l'eau dans un bassin"}},
				 0,
				 BlendHeight},
				{"courbe",
				 "Courbe de profil",
				 "Base",
				 "Redessine les gris en cinq points : du plus sombre au plus clair.",
				 "curve|curves|courbes|profil_libre|tone",
				 NK_INPUT,
				 {{"noir", G::NK_TexCategory_Real, 0.f, 1.f, 0.f, nullptr, "ce que devient le noir"},
				  {"sombre", G::NK_TexCategory_Real, 0.f, 1.f, 0.1f, nullptr, "ce que devient le gris sombre"},
				  {"moyen", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr, "ce que devient le gris moyen"},
				  {"clair", G::NK_TexCategory_Real, 0.f, 1.f, 0.9f, nullptr, "ce que devient le gris clair"},
				  {"blanc", G::NK_TexCategory_Real, 0.f, 1.f, 1.f, nullptr, "ce que devient le blanc"}},
				 0,
				 Curve},
				{"tranche",
				 "Choisir une tranche de gris",
				 "Melange",
				 "Blanc pour les gris proches d'un gris choisi, noir ailleurs : une seule couche, une seule hauteur.",
				 "histogram_select|isoler|plage_de_gris",
				 NK_INPUT,
				 {{"centre", G::NK_TexCategory_Real, 0.f, 1.f, 0.5f, nullptr, "le gris à garder"},
				  {"largeur", G::NK_TexCategory_Real, 0.f, 1.f, 0.1f, nullptr, "combien de gris autour"},
				  {"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.05f, nullptr, "bord net ou fondu"}},
				 0,
				 Range},
				{"quantite",
				 "Quantité de blanc",
				 "Melange",
				 "Garde exactement la part voulue des points les plus clairs : 30 % de rouille, 10 % de trous.",
				 "histogram_scan|couverture|pourcentage|coverage|part",
				 NK_INPUT,
				 {{"quantite", G::NK_TexCategory_Real, 0.f, 1.f, 0.3f, nullptr, "part de l'image qui devient blanche"},
				  {"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.1f, nullptr, "bord net ou fondu"}},
				 0,
				 Quantity},
				{"etirer",
				 "Étirer les gris",
				 "Melange",
				 "Ramène le point le plus sombre au noir et le plus clair au blanc, tout seul.",
				 "auto_levels|normalize|normaliser|niveaux_auto|stretch",
				 NK_INPUT,
				 {{"coupe", G::NK_TexCategory_Real, 0.f, 0.4f, 0.005f, nullptr,
				   "part des points extrêmes qu'on laisse saturer"}},
				 0,
				 Stretch},
				{"fonction",
				 "Fonction",
				 "Melange",
				 "Passe les gris dans une fonction : anneaux, courbes de niveau, rayures qui suivent un relief.",
				 "sinus|sine|frac|racine|function|anneaux",
				 NK_INPUT,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f,
				   "sinus|triangle|fraction|racine|carre|absolu|arrondi", "la fonction"},
				  {"fois", G::NK_TexCategory_Real, -64.f, 64.f, 6.f, nullptr, "multiplie avant : le nombre d'anneaux"},
				  {"plus", G::NK_TexCategory_Real, -8.f, 8.f, 0.f, nullptr, "ajoute avant : décale les anneaux"}},
				 0,
				 Function},
				{"comparer",
				 "Comparer",
				 "Melange",
				 "Blanc là où une image dépasse l'autre.",
				 "greater|less|plus_grand|plus_petit|compare",
				 {{"a", false, 0.5f}, {"b", false, 0.5f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"genre", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "plus_grand|plus_petit|egal", "a par rapport à b"},
				  {"douceur", G::NK_TexCategory_Real, 0.f, 1.f, 0.02f, nullptr, "bord net ou fondu"}},
				 0,
				 Compare},
				{"ajuster",
				 "Multiplier et ajouter",
				 "Melange",
				 "Multiplie un gris par un nombre, puis en ajoute un autre.",
				 "multiply_add|scale_bias|gain|offset|doser",
				 NK_INPUT,
				 {{"fois", G::NK_TexCategory_Real, -8.f, 8.f, 1.5f, nullptr, "multiplie"},
				  {"plus", G::NK_TexCategory_Real, -4.f, 4.f, 0.f, nullptr, "ajoute ensuite"},
				  {"borner", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "garder le résultat entre 0 et 1"}},
				 0,
				 Adjust},
				{"formule",
				 "Formule",
				 "Melange",
				 "Ta propre opération sur quatre images, écrite comme en maths : a * (1 - b) + 0.2",
				 "expression|custom|pixel_processor|equation|script",
				 {{"a", false, 0.5f}, {"b", false, 0.5f}, {"c", false, 0.5f}, {"d", false, 0.5f}},
				 0,
				 {{"valeur"}},
				 0,
				 {{"formule", G::NK_TexCategory_Text, 0.f, 1.f, 0.f, "max(a, b) * (0.5 + 0.5 * c)",
				   "a b c d : les images ; + - * / ^ < > ; sin cos abs racine fraction plancher min max melange marche "
				   "borne"},
				  {"borner", G::NK_TexCategory_Choice, 0.f, 1.f, 0.f, "oui|non", "garder le résultat entre 0 et 1"}},
				 0,
				 Formula},
			};
#undef NK_INPUT
		} // namespace

		const NkTexKind *NkTexBlendNodes(uint32 &n) {
			n = (uint32)(sizeof(kBlend) / sizeof(kBlend[0]));
			return kBlend;
		}

	} // namespace textures
} // namespace nkentseu
