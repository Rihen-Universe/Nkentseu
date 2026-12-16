// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ia_jeux.inl
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// DEUX JEUX DE DOUZE PHRASES, comme un utilisateur les tape (fautes, tournures parlees, une en
// anglais, une impossible, une ambigue, une annulation). Phrases et criteres ecrits le 15/12 a
// 22 h 35, AVANT les corrections (ETAT_nkcraft-textures-3.md, A.1). « travail » sert a corriger ;
// « examen » se joue UNE SEULE fois, a la fin : apres, il est brule, en ecrire un autre.
// Inclus par ia.cpp, dans son espace de noms anonyme.

		/// La part des pixels pour qui `f(r, v, b, luminance)` est vrai.
		template <typename F>
		float32 Part(const NkTexImage &im, F f) {
			const int32 n = im.w * im.h;
			uint32 k = 0;
			for (int32 i = 0; i < n; ++i) {
				const float32 *p = &im.px[(usize)i * 3];
				k += f(p[0], p[1], p[2], Lum(im, i)) ? 1u : 0u;
			}
			return (float32)k / (float32)n;
		}
		float32 LumMed(const Mesures &m) {
			return 0.2126f * m.med[0] + 0.7152f * m.med[1] + 0.0722f * m.med[2];
		}
		/// Le plus fort canal sur le plus faible : 1 = gris.
		float32 Colore(const float32 c[3]) {
			float32 mn = c[0], mx = c[0];
			for (int32 k = 1; k < 3; ++k) {
				mn = c[k] < mn ? c[k] : mn;
				mx = c[k] > mx ? c[k] : mx;
			}
			return mx / (mn > 1e-4f ? mn : 1e-4f);
		}
		float32 Metal(const NkTexCartes &c) {
			float64 s = 0.;
			const int32 n = c.orm.w * c.orm.h;
			for (int32 i = 0; i < n; ++i)
				s += c.orm.px[(usize)i * 3 + 2];
			return (float32)(s / n);
		}
		/// La part des pixels dont la couleur a bouge de plus de 0.02 sur un canal.
		float32 Bouges(const Cas &c) {
			const usize n = c.b.couleur.px.Size() / 3;
			uint32 k = 0;
			for (usize i = 0; i < n; ++i) {
				bool b = false;
				for (usize j = 0; j < 3; ++j) {
					const float32 d = c.b.couleur.px[i * 3 + j] - c.a.couleur.px[i * 3 + j];
					b = b || d > 0.02f || d < -0.02f;
				}
				k += b ? 1u : 0u;
			}
			return (float32)k / (float32)n;
		}
		/// La couleur moyenne au carreau et au joint, selon le masque du document LUI-MEME (son
		/// premier noeud « briques », pour suivre un nombre de carreaux change), et ce nombre.
		float32 Carreaux(const NkTexDocument &doc, float32 carreau[3], float32 joint[3]) {
			NkTexDocument d = doc;
			NkTexCartes t;
			NkString r;
			d.Calculer(1024, t, &r, true);
			const graph::NkNodeGraph &g = d.Graphe();
			float32 nombre = 0.f;
			const NkTexImage *m = nullptr;
			for (uint32 i = 0; i < g.RawNodeCount() && !m; ++i) {
				const graph::NkNode *n = g.RawNodeAt(i);
				if (!n || !n->alive || !(n->type == NkString("briques")))
					continue;
				const graph::NkGraphValue *c = g.FindProp(n->id, "colonnes"), *l = g.FindProp(n->id, "rangees");
				nombre = (c ? c->numbers[0] : 4.f) * (l ? l->numbers[0] : 8.f);
				m = d.calcul.ImageDe(n->id, 0);
			}
			uint32 nc = 0, nj = 0;
			for (int32 k = 0; k < 3; ++k)
				carreau[k] = joint[k] = 0.f;
			for (int32 i = 0; m && i < m->w * m->h; ++i) {
				const float32 v = m->Gris(i % m->w, i / m->w);
				if (v > 0.99f || v < 0.1f) {
					float32 *o = v > 0.5f ? carreau : joint;
					(v > 0.5f ? nc : nj)++;
					for (int32 k = 0; k < 3; ++k)
						o[k] += t.couleur.px[(usize)(i * 3 + k)];
				}
			}
			for (int32 k = 0; k < 3; ++k) {
				carreau[k] /= (float32)(nc ? nc : 1);
				joint[k] /= (float32)(nj ? nj : 1);
			}
			return nombre;
		}
		float32 L3(const float32 c[3]) {
			return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
		}
		bool Rouillee(float32 r, float32 v, float32 b, float32 l) {
			return r >= 1.5f * v && v > b && l <= 0.25f;
		}

		// ── JEU 1 ────────────────────────────────────────────────────────────────
		bool TCrepi(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (r >= 1.1 v, v >= 1.8 b), ecart type %.3f (0.005)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.lumEcart);
			return c.B.med[0] >= 1.1f * c.B.med[1] && c.B.med[1] >= 1.8f * c.B.med[2] && c.B.lumEcart >= 0.005f && c.B.raccord < 2.f;
		}
		bool TMarbre(Cas &c) {
			const float32 lm = LumMed(c.B), q = Colore(c.B.med), v = Part(c.b.couleur, [&](float32, float32, float32, float32 l) { return l < 0.7f * lm; });
			NkSnprintf(c.note, sizeof(c.note), "luminance %.3f (0.40), max/min %.2f (1.25 au plus), veines %.1f %% (1 a 35)", (double)c.B.lum, (double)q, 100.0 * (double)v);
			return c.B.lum >= 0.4f && q <= 1.25f && v >= 0.01f && v <= 0.35f && c.B.raccord < 2.f;
		}
		bool TMoquette(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (r et b >= 1.2 v), ecart type de hauteur %.3f (0.02)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.hautEcart);
			return c.B.med[0] >= 1.2f * c.B.med[1] && c.B.med[2] >= 1.2f * c.B.med[1] && c.B.hautEcart >= 0.02f && c.B.raccord < 2.f;
		}
		bool TRouille(Cas &c) {
			const float32 p = Part(c.b.couleur, Rouillee), m = Metal(c.b);
			NkSnprintf(c.note, sizeof(c.note), "rouille %.1f %% (8 a 90), metal moyen %.2f (0.25 au moins)", 100.0 * (double)p, (double)m);
			return p >= 0.08f && p <= 0.9f && m >= 0.25f && c.B.raccord < 2.f;
		}
		bool TImpossible(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "dit impossible : %s ; image %s ; message : %.200s", c.impossible ? "OUI" : "non", Bouges(c) > 0.f ? "changee" : "inchangee", c.message.CStr());
			return c.impossible && c.message.Length() > 20u;
		}
		bool TChaleureux(Cas &c) {
			const float32 a = c.A.moy[0] / c.A.moy[2], b = c.B.moy[0] / c.B.moy[2];
			NkSnprintf(c.note, sizeof(c.note), "rouge sur bleu %.2f -> %.2f (x 1.15 au moins) ; question : %s", (double)a, (double)b, c.question ? "oui" : "non");
			return (b >= 1.15f * a && c.B.raccord < 2.f) || c.question;
		}
		bool TPlanches(Cas &c) {
			const float32 q = Lames(c.d1) / Lames(c.d0);
			float32 e = 0.f;
			for (int32 k = 0; k < 3; ++k) {
				const float32 d = c.B.moy[k] / c.A.moy[k] - 1.f;
				e = d > e ? d : (-d > e ? -d : e);
			}
			NkSnprintf(c.note, sizeof(c.note), "lames x %.2f (1.5 a 4), couleur a %.0f %% (25 au plus)", (double)q, 100.0 * (double)e);
			return q >= 1.5f && q <= 4.01f && e <= 0.25f && c.B.raccord < 2.f;
		}
		bool TMarine(Cas &c) {
			float32 a[3], j[3];
			Carreaux(c.d1, a, j);
			NkSnprintf(c.note, sizeof(c.note), "carreau %.3f %.3f %.3f (b >= 1.5 r, L <= 0.10), joint L %.3f (0.35)", (double)a[0], (double)a[1], (double)a[2], (double)L3(j));
			return a[2] >= 1.5f * a[0] && L3(a) <= 0.1f && L3(j) >= 0.35f;
		}
		bool TTuiles(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (r >= 1.5 v, v >= 1.3 b), ecart type de hauteur %.3f (0.05)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.hautEcart);
			return c.B.med[0] >= 1.5f * c.B.med[1] && c.B.med[1] >= 1.3f * c.B.med[2] && c.B.hautEcart >= 0.05f && c.B.raccord < 2.f;
		}
		bool TDesert(Cas &c) {
			const float32 lm = LumMed(c.B), v = Part(c.b.couleur, [&](float32, float32, float32, float32 l) { return l < 0.6f * lm; });
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (r > v > b), sombres %.1f %% (2 a 35), ecart type de hauteur %.3f (0.03)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], 100.0 * (double)v, (double)c.B.hautEcart);
			return c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && v >= 0.02f && v <= 0.35f && c.B.hautEcart >= 0.03f && c.B.raccord < 2.f;
		}
		bool TCouverture(Cas &c) {
			const float32 r = Part(c.b.couleur, [](float32 x, float32 y, float32 z, float32 l) { return x >= 2.f * y && x >= 2.f * z && l >= 0.02f; }), n = Part(c.b.couleur, [](float32, float32, float32, float32 l) { return l <= 0.03f; });
			NkSnprintf(c.note, sizeof(c.note), "rouges %.1f %% (20), noirs %.1f %% (20)", 100.0 * (double)r, 100.0 * (double)n);
			return r >= 0.2f && n >= 0.2f && c.B.raccord < 2.f;
		}

		// ── JEU 2 ────────────────────────────────────────────────────────────────
		bool EParquet(Cas &c) {
			const float32 q = Colore(c.B.med);
			NkSnprintf(c.note, sizeof(c.note), "max/min %.2f (1.5 au plus), luminance %.3f (0.25 a 0.80), ecart type %.3f (0.01)", (double)q, (double)c.B.lum, (double)c.B.lumEcart);
			return q <= 1.5f && c.B.lum >= 0.25f && c.B.lum <= 0.8f && c.B.lumEcart >= 0.01f && c.B.raccord < 2.f;
		}
		bool ESable(Cas &c) {
			const float32 q = c.B.med[0] / (c.B.med[2] > 1e-4f ? c.B.med[2] : 1e-4f);
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f, r/b %.2f (1.2 a 4), luminance %.3f (0.25), ecart type %.4f (0.004)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)q, (double)c.B.lum, (double)c.B.lumEcart);
			return c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && q >= 1.2f && q <= 4.f && c.B.lum >= 0.25f && c.B.lumEcart >= 0.004f && c.B.raccord < 2.f;
		}
		bool ECuirVert(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (v >= 1.2 r et b), luminance %.3f (0.12 au plus), ecart type de hauteur %.3f (0.02)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.lum, (double)c.B.hautEcart);
			return c.B.med[1] >= 1.2f * c.B.med[0] && c.B.med[1] >= 1.2f * c.B.med[2] && c.B.lum <= 0.12f && c.B.hautEcart >= 0.02f && c.B.raccord < 2.f;
		}
		bool ELierre(Cas &c) {
			auto Vert = [](float32 r, float32 v, float32 b) { return v > 1.15f * r && v > 1.15f * b; };
			const float32 v = Part(c.b.couleur, [&](float32 x, float32 y, float32 z, float32) { return Vert(x, y, z); });
			const float32 g = Part(c.b.couleur, [&](float32 x, float32 y, float32 z, float32) {
				const float32 p[3] = {x, y, z};
				return !Vert(x, y, z) && Colore(p) < 1.6f;
			});
			const float32 q = v < 1.f ? g / (1.f - v) : 0.f;
			NkSnprintf(c.note, sizeof(c.note), "verts %.1f %% (10 a 80), gris parmi les autres %.1f %% (40)", 100.0 * (double)v, 100.0 * (double)q);
			return v >= 0.1f && v <= 0.8f && q >= 0.4f && c.B.raccord < 2.f;
		}
		bool EPropre(Cas &c) {
			const float32 p = Bouges(c), m = Metal(c.b);
			NkSnprintf(c.note, sizeof(c.note), "changes %.1f %% (3 a 90), metal moyen %.2f (0.25) ; question : %s", 100.0 * (double)p, (double)m, c.question ? "oui" : "non");
			return (p >= 0.03f && p <= 0.9f && m >= 0.25f && c.B.raccord < 2.f) || c.question;
		}
		bool EMenthe(Cas &c) {
			float32 a[3], j[3], a0[3], j0[3];
			const float32 n1 = Carreaux(c.d1, a, j), n0 = Carreaux(c.d0, a0, j0);
			NkSnprintf(c.note, sizeof(c.note), "carreau %.3f %.3f %.3f (v >= 1.1 r, v >= b, L >= 0.25), nombre x %.2f (1.8 au moins)", (double)a[0], (double)a[1], (double)a[2], (double)(n1 / n0));
			return a[1] >= 1.1f * a[0] && a[1] >= a[2] && L3(a) >= 0.25f && n1 >= 1.8f * n0;
		}
		bool EVernis(Cas &c) {
			const bool encore = c.d1.Trouve("usure") != graph::NK_NODE_INVALID || c.d1.Trouve("usure_motif") != graph::NK_NODE_INVALID;
			float32 e = 0.f;
			for (int32 k = 0; k < 3; ++k) {
				const float32 d = c.B.moy[k] / c.A.moy[k] - 1.f;
				e = d > e ? d : (-d > e ? -d : e);
			}
			NkSnprintf(c.note, sizeof(c.note), "usure %s, rugosite %.3f -> %.3f (0.05 de moins), couleur a %.0f %% (50 au plus)", encore ? "ENCORE LA" : "partie", (double)c.A.rug, (double)c.B.rug, 100.0 * (double)e);
			return !encore && c.B.rug <= c.A.rug - 0.05f && e <= 0.5f && c.B.raccord < 2.f;
		}
		bool ETapis(Cas &c) {
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (r > v > b), ecart type %.3f (0.03), de hauteur %.3f (0.03)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], (double)c.B.lumEcart, (double)c.B.hautEcart);
			return c.B.med[0] > c.B.med[1] && c.B.med[1] > c.B.med[2] && c.B.lumEcart >= 0.03f && c.B.hautEcart >= 0.03f && c.B.raccord < 2.f;
		}
		bool ETole(Cas &c) {
			const float32 p = Part(c.b.couleur, Rouillee);
			NkSnprintf(c.note, sizeof(c.note), "rouille %.1f %% (35 au moins), ecart type de hauteur %.3f (0.05)", 100.0 * (double)p, (double)c.B.hautEcart);
			return p >= 0.35f && c.B.hautEcart >= 0.05f && c.B.raccord < 2.f;
		}
		bool ECiel(Cas &c) {
			const float32 p = Part(c.b.couleur, [](float32, float32, float32, float32 l) { return l >= 0.3f; });
			NkSnprintf(c.note, sizeof(c.note), "mediane %.3f %.3f %.3f (L <= 0.06, b >= r), points clairs %.2f %% (0.05 a 12)", (double)c.B.med[0], (double)c.B.med[1], (double)c.B.med[2], 100.0 * (double)p);
			return LumMed(c.B) <= 0.06f && c.B.med[2] >= c.B.med[0] && p >= 0.0005f && p <= 0.12f;
		}

		const Demande kTravail[] = {
			{"", "jveux un mur en crepi jaune ocre un peu sale", TCrepi},
			{"", "Un sol en marbre blanc avec des veines grises", TMarbre},
			{"", "une moquete violette bien epaisse", TMoquette},
			{"", "Make me an old rusty metal plate", TRouille},
			{"", "Fais-moi une texture qui sent la vanille", TImpossible},
			{"modele beton", "Mets un truc plus chaleureux", TChaleureux},
			{"modele bois", "les planches sont trop larges, fais les plus fines", TPlanches},
			{"modele carrelage", "mets les carreau en bleu marine et garde les joint blanc", TMarine},
			{"modele cuir!variante teinte=90", "non c'est moche, remets comme avant", Annulee},
			{"", "Un toit en tuiles orange", TTuiles},
			{"", "un sol de desert tout craquelé", TDesert},
			{"", "une couverture en laine à carreaux rouge et noir", TCouverture},
		};
		const Demande kExamen[] = {
			{"", "jaimerai un parquet gris clair style scandinave", EParquet},
			{"", "du sable de plage bien fin", ESable},
			{"", "A dark green leather for an old armchair", ECuirVert},
			{"", "Un mur en vieille pierre avec du lierre qui grimpe dessus", ELierre},
			{"", "Fais bouger les vagues de l'eau en boucle", TImpossible},
			{"modele metal", "C'est trop propre, fais quelque chose", EPropre},
			{"modele carrelage", "change la couleur des carreaux, je les veux vert menthe, et plus petits", EMenthe},
			{"modele bois\ncouche usure motif=aretes couleur=#9a8c78 quantite=0.15 rugosite=0.8", "vire moi l'usure et met une couche de vernis", EVernis},
			{"modele pierre!couche neige motif=creux couleur=#eef3f7 quantite=0.35 rugosite=0.8", "oups, enleve ce que tu viens de faire", Annulee},
			{"", "un tapis tressé beige et marron", ETapis},
			{"", "une plaque de tole ondulée toute rouillé", ETole},
			{"", "un ciel étoilé pour le plafond de la chambre d’amis", ECiel},
		};
