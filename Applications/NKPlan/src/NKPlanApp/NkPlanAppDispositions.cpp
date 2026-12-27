// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppDispositions.cpp — les dispositions de l'écran principal de NKPlan (voir l'en-tête). (25/12/2026)
// =============================================================================
#include "NKPlanApp/NkPlanAppDispositions.h"
#include "NKPlanApp/NkPlanAppIA.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRules.h"
#include "NKMath/NKMath.h"
#include "NKPlatform/NkEnv.h"
#include "NKFileSystem/NkFile.h"

namespace nkentseu {
	namespace planapp {

		using nkgui::NkColor;
		using nkgui::NkRect;
		using nkgui::NkVec2;

		// ── LES NOMS, LE RÉGLAGE ──────────────────────────────────────────────────────────────────────────────────
		namespace {
			const char *const kNames[] = {"Origine (l'écran d'avant)", "A · Atelier", "A avec les règles", "B · Pas à pas", "C · Plan, volume et règles"};
			const char *const kKeys[] = {"origine", "a", "ar", "b", "c"};
			constexpr nk_size kLayoutCount = static_cast<nk_size>(NkPlanAppLayout::NK_PlanAppLayout_Count);

			bool Equal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// La contre-épreuve des dispositions (NK_PLAN_DISPO_MUTATION), lue une fois.
			bool Mutation(const char *name) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
					return v ? NkString(v) : NkString();
				}();
				return m == name;
			}
		} // namespace

		const char *NkPlanAppLayoutName(NkPlanAppLayout d) noexcept {
			const nk_size k = static_cast<nk_size>(d);
			return k < kLayoutCount ? kNames[k] : kNames[0];
		}

		const char *NkPlanAppLayoutKey(NkPlanAppLayout d) noexcept {
			const nk_size k = static_cast<nk_size>(d);
			return k < kLayoutCount ? kKeys[k] : kKeys[0];
		}

		bool NkPlanAppLayoutFromKey(const char *key, NkPlanAppLayout &d) noexcept {
			for (nk_size k = 0; k < kLayoutCount; ++k)
				if (Equal(key, kKeys[k])) {
					d = static_cast<NkPlanAppLayout>(k);
					return true;
				}
			return false;
		}

		bool NkPlanAppLayoutReady(NkPlanAppLayout d) noexcept {
			return static_cast<nk_size>(d) < kLayoutCount; // toutes dessinées (avant : Origine, A et AR seulement)
			// return d == NkPlanAppLayout::NK_PlanAppLayout_Origin || d == NkPlanAppLayout::NK_PlanAppLayout_A ||
			//	   d == NkPlanAppLayout::NK_PlanAppLayout_AR;
		}

		NkString NkPlanAppSettingsPath() {
			// les bancs écrivent leurs réglages à part (jamais dans ceux de l'utilisateur)
			const char *bench = env::GetEnvVar("NK_PLAN_REGLAGES");
			if (bench && *bench)
				return NkString(bench);
#if defined(_WIN32)
			const char *maison = env::GetEnvVar("USERPROFILE");
#else
			const char *maison = env::GetEnvVar("HOME");
#endif
			if (maison && *maison)
				return NkString(maison) + "/.nkplan_reglages.cfg";
			return NkString(".nkplan_reglages.cfg");
		}

		bool NkPlanAppLayoutRead(NkPlanAppLayout &d) {
			const NkVector<nk_uint8> o = NkFile::ReadAllBytes(NkPlanAppSettingsPath().CStr());
			if (o.Empty())
				return false;
			// « disposition=<clé> » sur une ligne
			const char *key = "disposition=";
			for (nk_size i = 0; i < o.Size(); ++i) {
				if (i > 0 && o[i - 1] != '\n')
					continue;
				nk_size k = 0;
				while (key[k] && i + k < o.Size() && static_cast<char>(o[i + k]) == key[k])
					++k;
				if (key[k])
					continue;
				char v[16] = {};
				nk_size j = 0;
				for (nk_size p = i + k; p < o.Size() && j + 1 < sizeof(v); ++p) {
					const char c = static_cast<char>(o[p]);
					if (c == '\n' || c == '\r' || c == ' ')
						break;
					v[j++] = c;
				}
				return NkPlanAppLayoutFromKey(v, d);
			}
			return false;
		}

		bool NkPlanAppLayoutWrite(NkPlanAppLayout d) {
			if (Mutation("reglage_oublie"))
				return true; // contre-épreuve : le choix n'est pas gardé
			return NkFile::WriteAllText(NkPlanAppSettingsPath().CStr(), (NkString("disposition=") + NkPlanAppLayoutKey(d) + "\n").CStr());
		}

		// ── LA COUCHE DE DONNÉES ─────────────────────────────────────────────────────────────────────────────────
		bool NkPlanAppIsExteriorType(const NkString &type) noexcept {
			return type.Contains("terrasse") || type.Contains("loggia") || type.Contains("balcon") || type.Contains("jardin") ||
				   type.Contains("cour") || type.Contains("exterieur");
		}

		namespace {
			/// La règle dont la phrase d'écart finit par « (cle) », et son premier écart.
			void AreaRule(const plan::NkPlanDocument &doc, const NkVector<plan::NkPlanDeviation> &E, const char *key, const char *text, bool meters,
							  NkVector<NkPlanAppRuleView> &output) {
				NkPlanAppRuleView r;
				nk_int64 v = 0;
				if (!plan::NkPlanRule(doc, key, v)) {
					r.text = NkString(text) + " ...";
					r.measure = NkString("pas vérifiée : la valeur « ") + key + " » n'est pas écrite dans le plan";
					r.state = NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Unchecked;
					output.PushBack(r);
					return;
				}
				const nk_int64 perUnit = plan::NK_PLAN_QUARTERS_PER_M2 / plan::NK_PLAN_UNITS_PER_METER;
				r.text = NkString(text) + " " + (meters ? NkPlanAppMeters(v) + " m de large" : plan::NkPlanQuartersFr(v * perUnit) + " m²");
				const NkString end = NkString("(") + key + ")";
				nk_int32 n = 0;
				for (nk_size i = 0; i < E.Size(); ++i)
					if (E[i].sentence.Contains(end.CStr())) {
						if (n == 0)
							r.measure = E[i].sentence;
						++n;
					}
				r.state = n ? NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error : NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Ok;
				if (!n)
					r.measure = "tenue partout";
				else if (n > 1)
					r.measure += NkString::Format(" (et %d autres)", static_cast<int>(n - 1));
				output.PushBack(r);
			}

			void WordRule(const NkVector<plan::NkPlanDeviation> &E, const char *keyWord, const char *text, NkVector<NkPlanAppRuleView> &output) {
				NkPlanAppRuleView r;
				r.text = text;
				r.measure = "tenue partout";
				for (nk_size i = 0; i < E.Size(); ++i)
					if (E[i].sentence.Contains(keyWord)) {
						r.state = NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error;
						r.measure = E[i].sentence;
						break;
					}
				output.PushBack(r);
			}
		} // namespace

		/// Les règles du cœur, en mots, pour un document (servent aussi à l'aperçu d'un changement).
		void NkPlanAppRulesInWords(const plan::NkPlanDocument &doc, NkVector<NkPlanAppRuleView> &output, nk_int32 &met, nk_int32 &checked) {
			output.Clear();
			NkVector<plan::NkPlanDeviation> E;
			NkString resume;
			(void)plan::NkPlanCheckRooms(doc, E, resume);
			WordRule(E, "se recouvrent", "Deux pièces ne se recouvrent pas", output);
			WordRule(E, "un trou de", "Pas de trou entre les pièces", output);
			AreaRule(doc, E, "chambre_min", "Chaque chambre fait au moins", false, output);
			AreaRule(doc, E, "douche_min", "Chaque salle d'eau fait au moins", false, output);
			AreaRule(doc, E, "wc_min", "Chaque WC fait au moins", false, output);
			AreaRule(doc, E, "couloir", "Chaque passage fait au moins", true, output);
			met = checked = 0;
			for (nk_size i = 0; i < output.Size(); ++i) {
				if (output[i].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Unchecked)
					continue;
				++checked;
				if (output[i].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Ok)
					++met;
			}
		}

		void NkPlanAppBuildView(const NkPlanAppState &e, NkPlanAppView &v) {
			const nk_int32 key = e.revision * 1000 + e.building * 50 + e.level * 2 + (e.mass ? 1 : 0);
			if (v.revision == key)
				return;
			if (Mutation("vue_figee") && v.revision >= 0)
				return; // contre-épreuve : la vue ne suit plus le document
			v = NkPlanAppView();
			v.revision = key;
			const plan::NkPlanDocument &d = e.doc;
			v.title = d.title.Empty() ? NkString("Plan sans titre") : d.title;
			for (nk_size b = 0; b < d.buildings.Size(); ++b)
				v.buildings.PushBack(d.buildings[b].name);
			if (d.hasTerrain)
				v.terrain = NkPlanAppMeters(d.terrain.width) + " × " + NkPlanAppMeters(d.terrain.depth) + " m";
			if (e.building >= 0 && static_cast<nk_size>(e.building) < d.buildings.Size()) {
				const plan::NkPlanBuilding &bt = d.buildings[static_cast<nk_size>(e.building)];
				for (nk_size n = 0; n < bt.levels.Size(); ++n) {
					NkPlanAppLevelView nv;
					nv.name = bt.levels[n].name;
					nv.z = bt.levels[n].z;
					nv.building = e.building;
					nv.level = static_cast<nk_int32>(n);
					nv.rooms = static_cast<nk_int32>(bt.levels[n].rooms.Size());
					// du plus haut au plus bas (insertion)
					nk_size k = v.levels.Size();
					v.levels.PushBack(nv);
					while (k > 0 && v.levels[k - 1].z < nv.z) {
						v.levels[k] = v.levels[k - 1];
						--k;
					}
					v.levels[k] = nv;
				}
			}
			if (const plan::NkPlanLevel *n = NkPlanAppLevel(e)) {
				NkVector<nk_int64> S;
				plan::NkPlanSurfaces(d, *n, S);
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					NkPlanAppRoomView p;
					p.name = q.name.Empty() ? q.id : q.name;
					p.type = q.type;
					p.quarters = i < S.Size() ? S[i] : 0;
					p.rank = static_cast<nk_int32>(i);
					p.exterior = NkPlanAppIsExteriorType(q.type);
					if (!q.rects.Empty()) {
						p.width = q.rects[0].x1 - q.rects[0].x0;
						p.depth = q.rects[0].y1 - q.rects[0].y0;
					}
					if (!p.exterior)
						v.totalQuarters += p.quarters;
					v.rooms.PushBack(p);
				}
			}
			NkPlanAppRulesInWords(d, v.rules, v.metRules, v.checkedRules);
		}

		// ── LES PORTES NEUVES ────────────────────────────────────────────────────────────────────────────────────
		namespace {
			plan::NkPlanLevel *ShownLevelForWrite(NkPlanAppState &e) {
				if (e.mass || e.building < 0 || static_cast<nk_size>(e.building) >= e.doc.buildings.Size())
					return nullptr;
				plan::NkPlanBuilding &b = e.doc.buildings[static_cast<nk_size>(e.building)];
				if (e.level < 0 || static_cast<nk_size>(e.level) >= b.levels.Size())
					return nullptr;
				return &b.levels[static_cast<nk_size>(e.level)];
			}
			/// Le document tel qu'il est, juste avant un changement accepté (le même patron que NkPlanAppEtat.cpp).
			void Remember(NkPlanAppState &e) {
				if (e.annulations.Size() >= NK_PLAN_APP_ANNULATIONS_MAX)
					e.annulations.Erase(e.annulations.Begin());
				e.annulations.PushBack(e.doc);
			}
		} // namespace

		bool NkPlanAppNameRoom(NkPlanAppState &e, nk_size rank, const char *type, const char *name) {
			if (Mutation("nommer_debranche"))
				return false;
			plan::NkPlanLevel *n = ShownLevelForWrite(e);
			if (!n || rank >= n->rooms.Size() || !type || !name || !*name)
				return false;
			plan::NkPlanRoom &q = n->rooms[rank];
			if (q.type == type && q.name == name)
				return false;
			Remember(e);
			n = ShownLevelForWrite(e);
			n->rooms[rank].type = type;
			n->rooms[rank].name = name;
			e.modified = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + name + " » (" + type + ").";
			return true;
		}

		bool NkPlanAppDimensionRoom(NkPlanAppState &e, nk_size rank, bool width, nk_int64 wanted) {
			const plan::NkPlanLevel *n = NkPlanAppLevel(e);
			if (!n || rank >= n->rooms.Size() || n->rooms[rank].rects.Empty())
				return false;
			const plan::NkPlanRect r = n->rooms[rank].rects[0];
			const nk_int64 before = width ? r.x1 - r.x0 : r.y1 - r.y0;
			// au pas des murs (5 cm), comme la souris
			const nk_int64 step = NK_PLAN_APP_WALL_STEP;
			wanted = ((wanted + step / 2) / step) * step;
			if (wanted == before)
				return false;
			NkPlanAppWall m;
			const bool found = width ? NkPlanAppExtendWall(*n, plan::NkPlanOrientation::NK_PlanOrientation_V, r.x1, r.y0, r.y1, m)
										: NkPlanAppExtendWall(*n, plan::NkPlanOrientation::NK_PlanOrientation_H, r.y1, r.x0, r.x1, m);
			if (!found) {
				e.message = "Refusé : le mur à glisser n'a pas été trouvé.";
				return false;
			}
			return NkPlanAppMoveWall(e, m, Mutation("cote_ignoree") ? 0 : wanted - before);
		}

		// ── LE DESSIN ──────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			constexpr NkPlanTextStyle kLeg = NkPlanTextStyle::NK_PlanTextStyle_Caption;
			constexpr NkPlanTextStyle kSmall = NkPlanTextStyle::NK_PlanTextStyle_Small;
			constexpr NkPlanTextStyle kSmallM = NkPlanTextStyle::NK_PlanTextStyle_SmallMedium;
			constexpr NkPlanTextStyle kSmallF = NkPlanTextStyle::NK_PlanTextStyle_SmallStrong;
			constexpr NkPlanTextStyle kBody = NkPlanTextStyle::NK_PlanTextStyle_Body;
			constexpr NkPlanTextStyle kLabel = NkPlanTextStyle::NK_PlanTextStyle_Label;
			constexpr NkPlanTextStyle kSub = NkPlanTextStyle::NK_PlanTextStyle_Subtitle;
			constexpr NkPlanTextStyle kTitle = NkPlanTextStyle::NK_PlanTextStyle_Title;
			constexpr NkPlanTextStyle kDigit = NkPlanTextStyle::NK_PlanTextStyle_Digit;

			struct NkPlanRoomType {
					const char *type;
					const char *label;
			};
			const NkPlanRoomType kTypes[] = {{"chambre", "Chambre"}, {"bureau", "Bureau"},		  {"cuisine", "Cuisine"},
											  {"eau", "Salle d'eau"}, {"rangement", "Rangement"}, {"autre", "Autre"}};
			constexpr nk_int32 kTypeCount = 6;

			/// La teinte d'une pièce dans les listes (la même famille que les sols du plan).
			NkColor TypeTint(const NkString &t) {
				if (t.Contains("chambre"))
					return NkColor{141, 184, 234, 255};
				if (t.Contains("sejour") || t.Contains("salon") || t.Contains("cuisine") || t.Contains("repas"))
					return NkColor{232, 201, 154, 255};
				if (t.Contains("circ") || t.Contains("escalier") || t.Contains("couloir") || t.Contains("hall") || t.Contains("entree"))
					return NkColor{184, 182, 200, 255};
				if (NkPlanAppIsExteriorType(t))
					return NkColor{156, 201, 138, 255};
				if (t.Contains("bureau"))
					return NkColor{196, 168, 234, 255};
				return NkColor{189, 184, 174, 255};
			}

			const char *TypeLabel(const NkString &t) {
				for (nk_int32 k = 0; k < kTypeCount; ++k)
					if (t == kTypes[k].type)
						return kTypes[k].label;
				return nullptr;
			}

			/// Un texte en lignes dans la largeur w (au plus maxLines) ; rend la hauteur prise.
			float32 Paragraph(nkgui::NkGuiDrawList &dl, NkPlanTextStyle t, float32 x, float32 y, float32 w, const char *text, const NkColor &c,
							   nk_int32 maxLines = 4) {
				char line[256];
				nk_size n = 0;
				nk_int32 lines = 0;
				const float32 h = NkPlanLeading(t);
				const char *p = text;
				while (p && *p && lines < maxLines) {
					// le prochain mot
					const char *m = p;
					while (*m == ' ')
						++m;
					const char *f = m;
					while (*f && *f != ' ')
						++f;
					char trial[256];
					nk_size k = 0;
					for (; k < n && k + 1 < sizeof(trial); ++k)
						trial[k] = line[k];
					if (n > 0 && k + 1 < sizeof(trial))
						trial[k++] = ' ';
					for (const char *q = m; q < f && k + 1 < sizeof(trial); ++q)
						trial[k++] = *q;
					trial[k] = '\0';
					if (n > 0 && NkPlanTextWidth(t, trial) > w) {
						line[n] = '\0';
						NkPlanText(dl, t, x, y + h * static_cast<float32>(lines), line, c, 0, w);
						++lines;
						n = 0;
						continue; // le même mot ouvre la ligne suivante
					}
					for (nk_size q = 0; q < k && q + 1 < sizeof(line); ++q)
						line[q] = trial[q];
					n = k < sizeof(line) - 1 ? k : sizeof(line) - 1;
					p = f;
				}
				if (n > 0 && lines < maxLines) {
					line[n] = '\0';
					NkPlanText(dl, t, x, y + h * static_cast<float32>(lines), line, c, 0, w);
					++lines;
				}
				return h * static_cast<float32>(lines);
			}

			/// Une ligne de liste : icône (ou pastille de teinte), texte, valeur à droite ; vrai au clic.
			bool Line(NkPlanBase &s, const char *id, const NkRect &r, const char *icon, const NkColor *tint, const char *text, const char *val,
					   bool active, bool strong = false) {
				const NkPlanPalette &p = *s.p;
				bool hov = false;
				const bool click = NkPlanZone(s, id, r, &hov);
				nkgui::NkGuiDrawList &dl = s.DL();
				if (active)
					dl.AddRectFilled(r, p.softAccent, NkPlanRadius::Md);
				else if (hov)
					dl.AddRectFilled(r, p.softNeutral, NkPlanRadius::Md);
				float32 x = r.x + NkPlanSpace::E2;
				if (icon) {
					NkPlanIcon(dl, icon, NkRect{x, r.y + (r.h - 16.f) * 0.5f, 16.f, 16.f}, active ? p.accentText : p.subtle);
					x += 16.f + NkPlanSpace::E2;
				} else if (tint) {
					dl.AddRectFilled(NkRect{x, r.y + (r.h - 10.f) * 0.5f, 10.f, 10.f}, *tint, 3.f);
					x += 10.f + NkPlanSpace::E2;
				}
				const float32 wv = val ? NkPlanTextWidth(kLeg, val) : 0.f;
				NkPlanText(dl, kSmallM, x, r.y + (r.h - 18.f) * 0.5f, text, (active || strong) ? p.text : p.subtle, 0, r.x + r.w - x - wv - NkPlanSpace::E3);
				if (val)
					NkPlanText(dl, kLeg, r.x + r.w - NkPlanSpace::E2, r.y + (r.h - 16.f) * 0.5f, val, p.inactive, 2);
				return click;
			}

			/// Une tuile chiffrée : étiquette, chiffre (et son unité), une ligne dessous.
			void Tile(NkPlanBase &s, const NkRect &r, const char *label, const char *digit, const char *unit, const char *below,
					   const NkColor *digitColor = nullptr, const NkColor *belowColor = nullptr) {
				const NkPlanPalette &p = *s.p;
				NkPlanCard(s, r);
				nkgui::NkGuiDrawList &dl = s.DL();
				NkPlanText(dl, kLeg, r.x + NkPlanSpace::E4, r.y + NkPlanSpace::E3, label, p.subtle, 0, r.w - 32.f);
				const float32 w = NkPlanText(dl, kDigit, r.x + NkPlanSpace::E4, r.y + NkPlanSpace::E3 + 18.f, digit, digitColor ? *digitColor : p.text);
				if (unit)
					NkPlanText(dl, kLeg, r.x + NkPlanSpace::E4 + w + 3.f, r.y + NkPlanSpace::E3 + 30.f, unit, p.subtle);
				if (below)
					NkPlanText(dl, kLeg, r.x + NkPlanSpace::E4, r.y + NkPlanSpace::E3 + 52.f, below, belowColor ? *belowColor : p.subtle, 0, r.w - 32.f);
			}

			/// Les couleurs du champ de saisie de NKGui prises au socle (le temps d'un appel ; l'appelant remet le thème).
			void ThemeInput(nkgui::NkGuiContext &ui, const NkPlanPalette &p) {
				ui.theme.text = p.text;
				ui.theme.textMuted = p.subtle;
				ui.theme.border = p.edge;
				ui.theme.bgPrimary = p.input;
				ui.theme.track = p.input;
				ui.theme.panel = p.input;
				ui.theme.card = p.input;
				ui.theme.button = p.input;
				ui.theme.buttonHover = p.input;
				ui.theme.buttonActive = p.input;
				ui.theme.selection = p.softAccent;
				ui.theme.accent = p.accent;
			}

			/// Un champ de saisie (InputText de NKGui) posé en (r) ; vrai à Entrée.
			bool Field(NkPlanBase &s, const char *id, const NkRect &r, char *buf, nk_int32 size, const char *unit, bool focus) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiContext &ui = *s.ui;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.input, NkPlanRadius::Md);
				dl.AddRect(r, focus ? p.accent : p.edge, focus ? 1.5f : 1.f, NkPlanRadius::Md);
				const nkgui::NkGuiLayout savedLayout = ui.layout;
				const nkgui::NkGuiTheme savedTheme = ui.theme;
				ThemeInput(ui, p);
				ui.layout.region = NkRect{r.x + 2.f, r.y + 2.f, r.w - 30.f, r.h - 4.f};
				ui.layout.cursor = NkVec2{r.x + 2.f, r.y + 2.f};
				ui.layout.lineStartX = r.x + 2.f;
				ui.layout.curLineH = 0.f;
				const bool input = nkgui::InputText(ui, id, buf, size);
				s.Target(id, r);
				ui.layout = savedLayout;
				ui.theme = savedTheme;
				if (unit)
					NkPlanText(dl, kLeg, r.x + r.w - NkPlanSpace::E3, r.y + (r.h - 16.f) * 0.5f, unit, p.subtle, 2);
				return input;
			}

			/// « 4,50 » ou « 4.5 » en unités (0,1 mm) ; faux si ce n'est pas un nombre.
			bool ReadMeters(const char *t, nk_int64 &u) {
				double v = 0.0, f = 0.0;
				bool digit = false, comma = false;
				for (const char *p = t; p && *p; ++p) {
					if (*p >= '0' && *p <= '9') {
						digit = true;
						if (comma) {
							f *= 0.1;
							v += static_cast<double>(*p - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(*p - '0');
						}
					} else if ((*p == ',' || *p == '.') && !comma) {
						comma = true;
						f = 1.0;
					} else if (*p != ' ') {
						return false;
					}
				}
				if (!digit)
					return false;
				u = static_cast<nk_int64>(v * 10000.0 + 0.5);
				return true;
			}

			void Copy(char *dst, nk_size size, const char *src) {
				nk_size i = 0;
				for (; src && src[i] && i + 1 < size; ++i)
					dst[i] = src[i];
				dst[i] = '\0';
			}

			// (les fonctions de la partie IA, écrites plus bas, servent aussi à la toile de A)
			NkRect AiCard(const NkRect &bar, bool above, const NkPlanAppLayoutState &d);
			void AiPreview(NkPlanBase &s, const NkPlanAppState &e, const NkPlanAppLayoutState &d);
			void AiBar(NkPlanBase &s, const NkRect &r, const NkRect &card, NkPlanAppLayoutState &d, NkPlanAppState &e);

			// ── la toile du plan, commune à A et à A avec les règles ─────────────────────────────────────────────
			struct NkPlanCanvas {
					NkRect breadcrumb{}, segment{}, tools{}, thumbnail{}, zoom{};
			};

			const char *ToolName(NkPlanAppTool o) {
				switch (o) {
					case NkPlanAppTool::NK_PlanAppTool_Door:
						return "Porte";
					case NkPlanAppTool::NK_PlanAppTool_Window:
						return "Fenêtre";
					case NkPlanAppTool::NK_PlanAppTool_Eraser:
						return "Gomme";
					case NkPlanAppTool::NK_PlanAppTool_Room:
						return "Pièce";
					default:
						return "Sélection";
				}
			}

			/// Le nord et l'échelle graphique de 5 m, d'après le cadrage de la dernière image.
			void NorthAndScale(NkPlanBase &s, const NkRect &canvas, const NkPlanAppState &e, bool lightPaper) {
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkColor stroke = lightPaper ? NkColor{61, 65, 72, 255} : NkColor{198, 202, 208, 255};
				const NkColor soft = lightPaper ? NkColor{138, 143, 151, 255} : NkColor{111, 117, 126, 255};
				const NkColor background = lightPaper ? NkColor{251, 250, 247, 255} : NkColor{24, 25, 28, 255};
				const NkVec2 n{canvas.x + canvas.w - 40.f, canvas.y + 112.f};
				dl.AddCircle(n, 16.f, soft, 1.f);
				dl.AddTriangleFilled(NkVec2{n.x, n.y - 12.f}, NkVec2{n.x + 5.f, n.y + 6.f}, NkVec2{n.x, n.y + 2.f}, stroke);
				dl.AddTriangleFilled(NkVec2{n.x, n.y - 12.f}, NkVec2{n.x, n.y + 2.f}, NkVec2{n.x - 5.f, n.y + 6.f}, stroke);
				NkPlanText(dl, kLeg, n.x, n.y - 38.f, "N", stroke, 1);
				if (!e.cadrage.valid || e.cadrage.s <= 0.0)
					return;
				const float32 m = static_cast<float32>(e.cadrage.s * 20000.0); // un mètre à l'écran
				if (m < 2.f || m > 200.f)
					return;
				const float32 x0 = canvas.x + 76.f, y0 = canvas.y + canvas.h - 44.f;
				for (int i = 0; i < 5; ++i) {
					const NkRect c{x0 + m * static_cast<float32>(i), y0, m, 5.f};
					dl.AddRectFilled(c, (i % 2) ? background : stroke);
					dl.AddRect(c, stroke, 1.f);
				}
				NkPlanText(dl, kLeg, x0, y0 + 9.f, "0", soft);
				NkPlanText(dl, kLeg, x0 + 5.f * m, y0 + 9.f, "5 m", soft, 1);
			}

			NkPlanCanvas PlaceCanvas(const NkRect &t, const NkPlanAppLayoutState &d) {
				NkPlanCanvas o;
				o.breadcrumb = NkRect{t.x + 12.f, t.y + 12.f, 300.f, 38.f};
				o.segment = NkRect{t.x + t.w - 12.f - 444.f, t.y + 12.f, 444.f, 38.f};
				o.tools = NkRect{t.x + 12.f, t.y + 64.f, 48.f, 5.f * 40.f + 9.f + 12.f};
				o.thumbnail = d.scaleVolume ? NkRect{t.x + t.w - 12.f - 248.f, t.y + t.h - 56.f - 172.f, 248.f, 172.f} : NkRect{0.f, 0.f, 0.f, 0.f};
				o.zoom = NkRect{t.x + t.w - 12.f - 186.f, t.y + t.h - 12.f - 38.f, 186.f, 38.f};
				return o;
			}

			bool In(const NkRect &r, const NkVec2 &m) {
				return r.w > 0.f && m.x >= r.x && m.x < r.x + r.w && m.y >= r.y && m.y < r.y + r.h;
			}

			void DrawCanvas(NkPlanBase &s, const NkRect &t, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c) {
				NkPlanAppState &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				const NkPlanCanvas o = PlaceCanvas(t, d);
				// 1. le plan, sous les cartes flottantes : un appui ou une molette SUR une carte n'atteint pas le plan
				NkPlanAppTints tints;
				tints.background = p.page;
				tints.panneau = p.panneau;
				tints.text = p.text;
				tints.softText = p.subtle;
				tints.accent = p.accent;
				tints.noHeader = true;
				tints.noFooter = true;
				tints.grid = !Mutation("grille_absente");
				const NkVec2 m = ui.input.mousePos;
				// la barre IA en bas de la toile, sa carte au-dessus (moins large que la vignette du volume)
				const NkRect bar{t.x + 72.f, t.y + t.h - 12.f - 44.f, t.w - 72.f - 12.f - 186.f - 12.f, 44.f};
				const NkRect card = AiCard(NkRect{bar.x, bar.y, d.scaleVolume ? t.w - 72.f - 272.f - 12.f : bar.w, bar.h}, true, d);
				const bool onCard = In(o.breadcrumb, m) || In(o.segment, m) || In(o.tools, m) || In(o.thumbnail, m) || In(o.zoom, m) || In(bar, m) ||
									  In(card, m);
				// le niveau se cadre entre le fil d'Ariane, le rail des outils et la barre IA (ses cotes restent visibles)
				if (!Mutation("plan_sous_cartes")) {
					tints.topIndent = o.breadcrumb.y + o.breadcrumb.h - t.y;
					tints.leftIndent = o.tools.x + o.tools.w - t.x;
					tints.bottomIndent = t.y + t.h - bar.y;
				}
				const bool click0 = ui.input.mouseClicked[0];
				const float32 wheel = ui.input.wheel;
				if (onCard && !Mutation("cartes_transparentes")) {
					ui.input.mouseClicked[0] = false;
					ui.input.wheel = 0.f;
				}
				NkPlanAppFingerprint localFingerprint;
				NkPlanAppDrawPlan(ui, t, e, tints, c.planFingerprint ? *c.planFingerprint : localFingerprint);
				ui.input.mouseClicked[0] = click0;
				ui.input.wheel = wheel;
				d.zonePlan = t;
				// la pièce choisie à la souris (Sélection, un clic sans glisser)
				if (e.tool == NkPlanAppTool::NK_PlanAppTool_Selection && click0 && !onCard && In(t, m) && !e.mass) {
					const nk_int32 q = NkPlanAppRoomUnderPoint(e, m.x, m.y);
					d.chosen = q;
					d.roomField = -1;
				}
				AiPreview(s, e, d);
				NorthAndScale(s, NkRect{t.x, t.y, t.w, t.h - 56.f}, e, true);
				nkgui::NkGuiDrawList &dl = s.DL();
				// 2. le fil d'Ariane : le bâtiment et le niveau (ou le plan de masse)
				{
					NkString a, b;
					if (e.mass) {
						a = "Terrain";
						b = "Plan de masse";
					} else {
						a = (e.building >= 0 && static_cast<nk_size>(e.building) < d.view.buildings.Size()) ? d.view.buildings[static_cast<nk_size>(e.building)] : NkString("");
						const plan::NkPlanLevel *n = NkPlanAppLevel(e);
						b = n ? n->name : NkString("");
					}
					const float32 wa = NkPlanTextWidth(kSmallM, a.CStr()), wb = NkPlanTextWidth(kSmallF, b.CStr());
					const NkRect r{o.breadcrumb.x, o.breadcrumb.y, 12.f + 16.f + 6.f + wa + 6.f + 16.f + 6.f + wb + 12.f, o.breadcrumb.h};
					NkPlanFloatingPanel(s, r);
					float32 x = r.x + 12.f;
					NkPlanIcon(dl, e.mass ? "parcelle" : "maison", NkRect{x, r.y + 11.f, 16.f, 16.f}, p.subtle);
					x += 22.f;
					NkPlanText(dl, kSmallM, x, r.y + 10.f, a.CStr(), p.subtle);
					x += wa + 6.f;
					NkPlanIcon(dl, "chevron", NkRect{x, r.y + 11.f, 16.f, 16.f}, p.subtle);
					x += 22.f;
					NkPlanText(dl, kSmallF, x, r.y + 10.f, b.CStr(), p.text);
				}
				// 3. les échelles : la pièce, le niveau, la parcelle ; le quartier et la ville viendront (étape 6 de la note)
				{
					NkPlanFloatingPanel(s, o.segment);
					static const char *const kEchelles[] = {"Pièce", "Niveau", "Parcelle", "Quartier", "Ville"};
					static const char *const kIc[] = {"pieceSeule", "niveaux", "parcelle", "quartier", "ville"};
					static const char *const kCib[] = {"dispo.echelle.piece", "dispo.echelle.niveau", "dispo.echelle.parcelle", "dispo.echelle.quartier", "dispo.echelle.ville"};
					float32 x = o.segment.x + 4.f;
					for (int k = 0; k < 5; ++k) {
						const float32 w = 16.f + 6.f + NkPlanTextWidth(kSmallM, kEchelles[k]) + 24.f;
						const NkRect r{x, o.segment.y + 4.f, w, 30.f};
						const bool dispo = k == 1 || (k == 2 && e.doc.hasTerrain);
						const bool active = (k == 1 && !e.mass) || (k == 2 && e.mass);
						bool hov = false;
						if (NkPlanZone(s, kCib[k], r, &hov) && dispo)
							e.mass = (k == 2);
						if (active) {
							dl.AddRectFilled(r, p.eleve, NkPlanRadius::Md);
							dl.AddRect(r, p.edge, 1.f, NkPlanRadius::Md);
						} else if (hov && dispo) {
							dl.AddRectFilled(r, p.softNeutral, NkPlanRadius::Md);
						}
						const NkColor col = active ? p.text : (dispo ? p.subtle : p.inactive);
						NkPlanIcon(dl, kIc[k], NkRect{r.x + 12.f, r.y + 7.f, 16.f, 16.f}, col);
						NkPlanText(dl, kSmallM, r.x + 34.f, r.y + 6.f, kEchelles[k], col);
						if (hov && !dispo)
							NkPlanBulle(s, r.x, r.y + r.h + 8.f, k == 0 ? "À venir : une pièce seule, en grand" : "À venir : le quartier et la ville (étape 6)");
						x += w + 2.f;
					}
				}
				// 4. les outils, au trait, avec leur nom en bulle
				{
					NkPlanFloatingPanel(s, o.tools);
					struct O {
							NkPlanAppTool o;
							const char *ic, *target;
					};
					const O L[] = {{NkPlanAppTool::NK_PlanAppTool_Selection, "fleche", "dispo.outil.selection"},
								   {NkPlanAppTool::NK_PlanAppTool_Room, "piece", "dispo.outil.piece"},
								   {NkPlanAppTool::NK_PlanAppTool_Door, "porte", "dispo.outil.porte"},
								   {NkPlanAppTool::NK_PlanAppTool_Window, "fenetre", "dispo.outil.fenetre"},
								   {NkPlanAppTool::NK_PlanAppTool_Eraser, "gomme", "dispo.outil.gomme"}};
					float32 y = o.tools.y + 6.f;
					for (int k = 0; k < 5; ++k) {
						if (k == 4) {
							NkPlanRuleH(s, o.tools.x + 8.f, y + 2.f, o.tools.w - 16.f);
							y += 9.f;
						}
						const NkRect r{o.tools.x + 6.f, y, 36.f, 36.f};
						const bool chosen = e.tool == L[k].o;
						if (NkPlanButtonIcon(s, L[k].target, r, L[k].ic, chosen) && !Mutation("outil_ignore"))
							e.tool = L[k].o;
						if (chosen)
							NkPlanBulle(s, o.tools.x + o.tools.w + 6.f, r.y + 4.f, ToolName(L[k].o));
						y += 40.f;
					}
				}
				// 5. la vignette du volume, et le zoom
				if (d.scaleVolume) {
					NkPlanFloatingPanel(s, o.thumbnail);
					NkPlanText(dl, kLeg, o.thumbnail.x + 10.f, o.thumbnail.y + 8.f, "Volume · coupe à 1,20 m", p.subtle);
					const NkRect v{o.thumbnail.x + 8.f, o.thumbnail.y + 30.f, o.thumbnail.w - 16.f, o.thumbnail.h - 38.f};
					NkPlanAppTints tv;
					tv.background = p.input;
					tv.panneau = p.panneau;
					tv.text = p.text;
					tv.softText = p.subtle;
					tv.accent = p.accent;
					tv.noHeader = true;
					tv.noFooter = true;
					NkPlanAppFingerprint localFingerprint2;
					dl.PushClipRect(v);
					NkPlanAppDrawVolume(ui, v, e, tv, c.volumeFingerprint ? *c.volumeFingerprint : localFingerprint2);
					dl.PopClipRect();
					d.zoneVolume = v;
				}
				{
					NkPlanFloatingPanel(s, o.zoom);
					float32 x = o.zoom.x + 4.f;
					const float32 y = o.zoom.y + 4.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.moins", NkRect{x, y, 30.f, 30.f}, "moins", false, 16.f))
						e.zoom2D = e.zoom2D / 1.25f < 0.2f ? 0.2f : e.zoom2D / 1.25f;
					x += 32.f;
					const NkString z = NkString::Format("%d %%", static_cast<int>(e.zoom2D * 100.f + 0.5f));
					NkPlanText(dl, kSmallM, x + 24.f, y + 6.f, z.CStr(), p.subtle, 1);
					x += 50.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.plus", NkRect{x, y, 30.f, 30.f}, "plus", false, 16.f))
						e.zoom2D = e.zoom2D * 1.25f > 20.f ? 20.f : e.zoom2D * 1.25f;
					x += 32.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.recadrer", NkRect{x, y, 30.f, 30.f}, "recadrer", false, 16.f)) {
						e.zoom2D = 1.f;
						e.panX = e.panY = 0.f;
						e.distance = 0.f;
					}
					x += 32.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.volume", NkRect{x, y, 30.f, 30.f}, "cube", d.scaleVolume, 16.f))
						d.scaleVolume = !d.scaleVolume;
				}
				// 6. la partie IA
				AiBar(s, bar, card, d, e);
			}

			// ── la colonne de gauche de A : projet, niveaux, pièces, règles ──────────────────────────────────────
			void DrawLeft(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e, bool rulesCard) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleV(s, r.x + r.w - 1.f, r.y, r.h);
				const float32 x = r.x + 12.f, w = r.w - 24.f;
				float32 y = r.y + 16.f;
				NkPlanText(dl, kLeg, x + 8.f, y, "PROJET", p.subtle);
				y += 24.f;
				(void)Line(s, "dispo.projet", NkRect{x, y, w, 28.f}, "plan", nullptr, d.view.title.CStr(), nullptr, false, true);
				y += 30.f;
				if (!d.view.terrain.Empty()) {
					if (Line(s, "dispo.terrain", NkRect{x + 8.f, y, w - 8.f, 28.f}, "parcelle", nullptr, "Terrain", d.view.terrain.CStr(), e.mass))
						e.mass = true;
					y += 30.f;
				}
				for (nk_size b = 0; b < d.view.buildings.Size(); ++b) {
					const NkString id = NkString::Format("dispo.batiment.%d", static_cast<int>(b));
					const bool current = !e.mass && static_cast<nk_int32>(b) == e.building;
					if (Line(s, id.CStr(), NkRect{x + 16.f, y, w - 16.f, 28.f}, "maison", nullptr, d.view.buildings[b].CStr(), nullptr, false, current)) {
						e.building = static_cast<nk_int32>(b);
						e.level = 0;
						e.mass = false;
						d.chosen = -1;
					}
					y += 30.f;
				}
				NkPlanRuleH(s, x, y + 6.f, w);
				y += 18.f;
				NkPlanText(dl, kLeg, x + 8.f, y, "NIVEAUX", p.subtle);
				y += 24.f;
				for (nk_size k = 0; k < d.view.levels.Size(); ++k) {
					const NkPlanAppLevelView &nv = d.view.levels[k];
					const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.building), static_cast<int>(nv.level));
					const NkString alt = (nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMeters(nv.z);
					const bool chosen = !e.mass && nv.level == e.level;
					if (Line(s, id.CStr(), NkRect{x, y, w, 28.f}, "niveaux", nullptr, nv.name.CStr(), alt.CStr(), chosen)) {
						e.level = nv.level;
						e.mass = false;
						d.chosen = -1;
					}
					y += 30.f;
				}
				NkPlanRuleH(s, x, y + 6.f, w);
				y += 18.f;
				NkPlanText(dl, kLeg, x + 8.f, y, e.mass ? "BÂTIMENTS DU TERRAIN" : "PIÈCES DU NIVEAU", p.subtle);
				NkPlanText(dl, kLeg, x + w - 8.f, y, NkString::Format("%d", static_cast<int>(e.mass ? d.view.buildings.Size() : d.view.rooms.Size())).CStr(), p.subtle, 2);
				y += 24.f;
				const float32 listBottom = r.y + r.h - (rulesCard ? 140.f : 16.f) - 30.f;
				if (!e.mass) {
					for (nk_size k = 0; k < d.view.rooms.Size() && y + 28.f <= listBottom; ++k) {
						const NkPlanAppRoomView &q = d.view.rooms[k];
						const NkString id = NkString::Format("dispo.piece.%d", static_cast<int>(q.rank));
						const NkString val = plan::NkPlanQuartersFr(q.quarters) + " m²";
						const NkColor t = TypeTint(q.type);
						if (Line(s, id.CStr(), NkRect{x, y, w, 28.f}, nullptr, &t, q.name.CStr(), val.CStr(), d.chosen == q.rank, true)) {
							d.chosen = q.rank;
							d.roomField = -1;
							e.tool = NkPlanAppTool::NK_PlanAppTool_Selection;
						}
						y += 28.f;
					}
					NkPlanText(dl, kLeg, x + 8.f, y + 10.f, "Total hors terrasse", p.subtle);
					NkPlanText(dl, kLabel, x + w - 8.f, y + 8.f, (plan::NkPlanQuartersFr(d.view.totalQuarters) + " m²").CStr(), p.text, 2);
				}
				if (!rulesCard)
					return;
				// la carte des règles, en bas
				const NkRect cr{x, r.y + r.h - 16.f - 124.f, w, 124.f};
				NkPlanCard(s, cr);
				NkPlanIcon(dl, "regles", NkRect{cr.x + 12.f, cr.y + 14.f, 16.f, 16.f}, p.text);
				NkPlanText(dl, kLabel, cr.x + 36.f, cr.y + 12.f, "Règles du plan", p.text);
				const nk_int32 faults = d.view.checkedRules - d.view.metRules;
				const NkString word = faults ? NkString::Format("%d à revoir", static_cast<int>(faults)) : NkString::Format("%d vérifiées", static_cast<int>(d.view.metRules));
				NkPlanBadge(s, cr.x + 12.f, cr.y + 42.f, faults ? NkPlanTone::NK_PlanTone_Attention : NkPlanTone::NK_PlanTone_Ok, word.CStr());
				const char *phrase = "Toutes les règles écrites dans le plan tiennent.";
				for (nk_size k = 0; k < d.view.rules.Size(); ++k)
					if (d.view.rules[k].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error) {
						phrase = d.view.rules[k].measure.CStr();
						break;
					}
				(void)Paragraph(dl, kLeg, cr.x + 12.f, cr.y + 72.f, cr.w - 24.f, phrase, p.subtle, 3);
			}

			// ── la colonne de droite : l'inspecteur (A) ──────────────────────────────────────────────────────────
			void TracedRoomBlock(NkPlanBase &s, float32 x, float32 &y, float32 w, NkPlanAppLayoutState &d, NkPlanAppState &e, bool dense) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const nk_int64 lx = e.traceX1 > e.traceX0 ? e.traceX1 - e.traceX0 : e.traceX0 - e.traceX1;
				const nk_int64 ly = e.traceY1 > e.traceY0 ? e.traceY1 - e.traceY0 : e.traceY0 - e.traceY1;
				if (e.traceRoom) {
					if (!dense) {
						Tile(s, NkRect{x, y, (w - 8.f) * 0.5f, 78.f}, "Largeur", NkPlanAppMeters(lx).CStr(), "m", nullptr);
						Tile(s, NkRect{x + (w + 8.f) * 0.5f, y, (w - 8.f) * 0.5f, 78.f}, "Profondeur", NkPlanAppMeters(ly).CStr(), "m", nullptr);
						y += 86.f;
						const NkString aire = plan::NkPlanQuartersFr(4 * lx * ly) + " m²";
						Tile(s, NkRect{x, y, w, 96.f}, "Surface, murs compris", aire.CStr(), nullptr, "Le pas est de 5 cm ; une pièce ne chevauche pas une autre.", &p.accentText);
						y += 112.f;
					} else {
						const NkString l = NkPlanAppMeters(lx) + " × " + NkPlanAppMeters(ly) + " m · " + plan::NkPlanQuartersFr(4 * lx * ly) + " m²";
						NkPlanText(dl, kLeg, x + w, y + 2.f, l.CStr(), p.subtle, 2);
						y += 24.f;
					}
				}
				NkPlanText(dl, kLabel, x, y, "Que sera cette pièce ?", p.text);
				y += 28.f;
				float32 px = x;
				for (nk_int32 k = 0; k < kTypeCount; ++k) {
					const float32 pw = NkPlanChipWidth(kTypes[k].label);
					if (px + pw > x + w) {
						px = x;
						y += 36.f;
					}
					const NkString id = NkString::Format("dispo.type.%s", kTypes[k].type);
					if (NkPlanChip(s, id.CStr(), px, y, kTypes[k].label, d.typeTrace == k))
						d.typeTrace = k;
					px += pw + 8.f;
				}
				y += 40.f;
				y += Paragraph(dl, kLeg, x, y, w, "Choisis-le avant ou après le tracé : le nom suit le type, tu pourras le changer.", p.subtle, 2) + 8.f;
			}

			void ChosenRoomBlock(NkPlanBase &s, float32 x, float32 &y, float32 w, NkPlanAppLayoutState &d, NkPlanAppState &e, bool dense) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkPlanAppRoomView *q = nullptr;
				for (nk_size k = 0; k < d.view.rooms.Size(); ++k)
					if (d.view.rooms[k].rank == d.chosen)
						q = &d.view.rooms[k];
				if (!q)
					return;
				if (!dense) {
					const NkString aire = plan::NkPlanQuartersFr(q->quarters) + " m²";
					Tile(s, NkRect{x, y, w, 96.f}, q->exterior ? "Surface (extérieure)" : "Surface habitable", aire.CStr(), nullptr,
						  (NkString("Rang ") + NkString::Format("%d", static_cast<int>(q->rank + 1)) + " du niveau · type « " + q->type + " »").CStr());
					y += 112.f;
				}
				// les cotes : un champ par axe, Entrée applique (par le mur est ou nord, NkPlanAppMoveWall)
				if (d.roomField != q->rank) {
					d.roomField = q->rank;
					Copy(d.field, sizeof(d.field), NkPlanAppMeters(q->width).CStr());
					Copy(d.field + 16, 16, NkPlanAppMeters(q->depth).CStr());
				}
				const float32 cw = (w - 8.f) * 0.5f;
				NkPlanText(dl, kLabel, x, y, "Largeur", p.text);
				NkPlanText(dl, kLabel, x + cw + 8.f, y, "Profondeur", p.text);
				y += 24.f;
				const bool inputL = Field(s, "##dispo.cote.largeur", NkRect{x, y, cw, 32.f}, d.field, 16, "m", false);
				const bool inputP = Field(s, "##dispo.cote.profondeur", NkRect{x + cw + 8.f, y, cw, 32.f}, d.field + 16, 16, "m", false);
				y += 36.f;
				NkPlanText(dl, kLeg, x, y, (NkString("était ") + NkPlanAppMeters(q->width)).CStr(), p.subtle);
				NkPlanText(dl, kLeg, x + cw + 8.f, y, (NkString("était ") + NkPlanAppMeters(q->depth)).CStr(), p.subtle);
				y += 22.f;
				nk_int64 vl = 0, vp = 0;
				const bool okL = ReadMeters(d.field, vl), okP = ReadMeters(d.field + 16, vp);
				const bool changeL = okL && vl != q->width, changeP = okP && vp != q->depth;
				const nk_size rank = static_cast<nk_size>(q->rank);
				const nk_int64 widthBefore = q->width, depthBefore = q->depth;
				bool apply = (inputL && changeL) || (inputP && changeP);
				y += Paragraph(dl, kLeg, x, y, w, "Le mur est (ou nord) glisse ; les pièces voisines et les ouvertures suivent. Entrée applique.", p.subtle, 2) + 8.f;
				if (changeL || changeP) {
					if (NkPlanButton(s, "dispo.cote.annuler", NkRect{x, y, 96.f, 32.f}, "Annuler", NkPlanKind::NK_PlanKind_Secondary))
						d.roomField = -1;
					const NkString label = NkString("Appliquer ") + (changeL ? NkPlanAppMeters(vl) : NkPlanAppMeters(vp)) + " m";
					if (NkPlanButton(s, "dispo.cote.appliquer", NkRect{x + 104.f, y, w - 104.f, 32.f}, label.CStr(), NkPlanKind::NK_PlanKind_Primary))
						apply = true;
					y += 44.f;
				}
				if (apply) {
					if (changeL)
						(void)NkPlanAppDimensionRoom(e, rank, true, vl);
					else if (changeP)
						(void)NkPlanAppDimensionRoom(e, rank, false, vp);
					(void)widthBefore;
					(void)depthBefore;
					d.roomField = -1; // les champs se recalent sur le document
				}
				// le type de la pièce
				NkPlanText(dl, kLabel, x, y, "Type", p.text);
				y += 28.f;
				float32 px = x;
				for (nk_int32 k = 0; k < kTypeCount; ++k) {
					const float32 pw = NkPlanChipWidth(kTypes[k].label);
					if (px + pw > x + w) {
						px = x;
						y += 36.f;
					}
					const NkString id = NkString::Format("dispo.typepiece.%s", kTypes[k].type);
					if (NkPlanChip(s, id.CStr(), px, y, kTypes[k].label, q->type == kTypes[k].type)) {
						// le nom suit le type s'il était le nom par défaut (« Pièce 3 ») ou l'ancien libellé du type
						const char *old = TypeLabel(q->type);
						const bool defaultName = q->name.StartsWith("Pièce ") || (old && q->name == old);
						(void)NkPlanAppNameRoom(e, rank, kTypes[k].type, defaultName ? kTypes[k].label : q->name.CStr());
						return; // la vue est périmée : la suite se dessine à l'image suivante
					}
					px += pw + 8.f;
				}
				y += 40.f;
			}

			void ToolBlock(NkPlanBase &s, float32 x, float32 &y, float32 w, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const bool door = e.tool == NkPlanAppTool::NK_PlanAppTool_Door;
				Tile(s, NkRect{x, y, (w - 8.f) * 0.5f, 78.f}, "Largeur", door ? "0,90" : "1,20", "m", nullptr);
				Tile(s, NkRect{x + (w + 8.f) * 0.5f, y, (w - 8.f) * 0.5f, 78.f}, door ? "Hauteur" : "Allège", door ? "2,10" : "0,90", "m", nullptr);
				y += 94.f;
				NkPlanText(dl, kLeg, x, y, "CE QUE LE CLIC VA FAIRE", p.subtle);
				y += 24.f;
				if (e.ghost) {
					const bool ok = e.allowedGhost;
					NkPlanIcon(dl, ok ? "coche" : "alerte", NkRect{x, y + 1.f, 16.f, 16.f}, ok ? p.ok : p.error);
					y += Paragraph(dl, kSmall, x + 24.f, y, w - 24.f, ok ? (door ? "Poser la porte ici, au pas de 10 cm." : "Poser la fenêtre ici, au pas de 10 cm.") : e.ghostReason.CStr(),
									ok ? p.text : p.error, 3) + 8.f;
				} else {
					y += Paragraph(dl, kSmall, x, y, w, door ? "Survole un mur : le fantôme montre la porte avant le clic." : "Survole un mur extérieur : le fantôme montre la fenêtre avant le clic.", p.subtle, 3) + 8.f;
				}
			}

			void LevelBlock(NkPlanBase &s, float32 x, float32 &y, float32 w, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const plan::NkPlanLevel *n = NkPlanAppLevel(e);
				const NkString aire = plan::NkPlanQuartersFr(d.view.totalQuarters) + " m²";
				Tile(s, NkRect{x, y, w, 96.f}, "Surface hors terrasse", aire.CStr(), nullptr,
					  NkString::Format("%d pièces · hauteur d'étage %s m", static_cast<int>(d.view.rooms.Size()), n ? NkPlanAppMeters(n->h).CStr() : "?").CStr());
				y += 112.f;
				y += Paragraph(dl, kSmall, x, y, w, "Clique une pièce, sur le plan ou dans la liste, pour la choisir : ses cotes se changent ici.", p.subtle, 3) + 8.f;
			}

			void DrawInspector(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleV(s, r.x, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 16.f;
				const bool room = e.tool == NkPlanAppTool::NK_PlanAppTool_Room;
				const bool opening = e.tool == NkPlanAppTool::NK_PlanAppTool_Door || e.tool == NkPlanAppTool::NK_PlanAppTool_Window;
				const char *sur = "NIVEAU";
				NkString title;
				if (room) {
					sur = e.traceRoom ? "PIÈCE EN COURS DE TRACÉ" : "OUTIL PIÈCE";
					title = "Nouvelle pièce";
				} else if (opening) {
					sur = e.tool == NkPlanAppTool::NK_PlanAppTool_Door ? "OUTIL PORTE" : "OUTIL FENÊTRE";
					title = e.tool == NkPlanAppTool::NK_PlanAppTool_Door ? "Porte battante" : "Fenêtre";
				} else if (d.chosen >= 0 && static_cast<nk_size>(d.chosen) < d.view.rooms.Size()) {
					sur = "PIÈCE CHOISIE";
					title = d.view.rooms[static_cast<nk_size>(d.chosen)].name;
				} else if (const plan::NkPlanLevel *n = NkPlanAppLevel(e)) {
					title = n->name;
				}
				NkPlanText(dl, kLeg, x, y, sur, p.subtle);
				y += 20.f;
				NkPlanText(dl, kTitle, x, y, title.CStr(), p.text, 0, w);
				y += 40.f;
				if (room)
					TracedRoomBlock(s, x, y, w, d, e, false);
				else if (opening)
					ToolBlock(s, x, y, w, e);
				else if (d.chosen >= 0 && static_cast<nk_size>(d.chosen) < d.view.rooms.Size())
					ChosenRoomBlock(s, x, y, w, d, e, false);
				else if (!e.mass)
					LevelBlock(s, x, y, w, d, e);
			}

			// ── la colonne des règles (A avec les règles, et C) ──────────────────────────────────────────────────
			void DrawRules(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleV(s, r.x, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 16.f;
				NkPlanText(dl, kSub, x, y, "Règles du plan", p.text);
				y += 34.f;
				const nk_int32 faults = d.view.checkedRules - d.view.metRules;
				const NkString digit = NkString::Format("%d", static_cast<int>(d.view.metRules));
				const float32 wc = NkPlanText(dl, kDigit, x, y, digit.CStr(), p.text);
				NkPlanText(dl, kBody, x + wc + 6.f, y + 9.f, NkString::Format("sur %d vérifiées", static_cast<int>(d.view.checkedRules)).CStr(), p.subtle);
				y += 40.f;
				NkPlanBadge(s, x, y, faults ? NkPlanTone::NK_PlanTone_Error : NkPlanTone::NK_PlanTone_Ok,
							   faults ? NkString::Format("%d à revoir", static_cast<int>(faults)).CStr() : "Toutes tiennent");
				y += 34.f;
				for (nk_size k = 0; k < d.view.rules.Size(); ++k) {
					const NkPlanAppRuleView &g = d.view.rules[k];
					const bool err = g.state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error;
					const bool nv = g.state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Unchecked;
					const float32 hText = NkPlanLeading(kSmall);
					// la hauteur de la ligne : le texte (une ligne, abrégé) et la mesure (deux lignes au plus)
					const float32 top = y;
					if (err)
						dl.AddRectFilled(NkRect{x - 8.f, top - 4.f, w + 16.f, 56.f}, p.softError, NkPlanRadius::Md);
					NkPlanIcon(dl, err ? "alerte" : (nv ? "moins" : "coche"), NkRect{x, top + 1.f, 16.f, 16.f}, err ? p.error : (nv ? p.inactive : p.ok));
					NkPlanText(dl, kSmall, x + 24.f, top, (NkString("«\xC2\xA0") + g.text + "\xC2\xA0»").CStr(), nv ? p.subtle : p.text, 0, w - 24.f);
					const float32 hm = Paragraph(dl, kLeg, x + 24.f, top + hText, w - 24.f, g.measure.CStr(), p.subtle, 2);
					y = top + hText + hm + 12.f;
				}
				NkPlanRuleH(s, x, y, w);
				y += 16.f;
				// la sélection, en dense
				const bool room = e.tool == NkPlanAppTool::NK_PlanAppTool_Room;
				if (room) {
					NkPlanText(dl, kLabel, x, y, e.traceRoom ? "Pièce tracée" : "Outil Pièce", p.text);
					y += 28.f;
					TracedRoomBlock(s, x, y, w, d, e, true);
				} else if (e.tool == NkPlanAppTool::NK_PlanAppTool_Door || e.tool == NkPlanAppTool::NK_PlanAppTool_Window) {
					NkPlanText(dl, kLabel, x, y, e.tool == NkPlanAppTool::NK_PlanAppTool_Door ? "Outil Porte" : "Outil Fenêtre", p.text);
					y += 28.f;
					ToolBlock(s, x, y, w, e);
				} else if (d.chosen >= 0 && static_cast<nk_size>(d.chosen) < d.view.rooms.Size()) {
					NkPlanText(dl, kLabel, x, y, d.view.rooms[static_cast<nk_size>(d.chosen)].name.CStr(), p.text, 0, w);
					y += 28.f;
					ChosenRoomBlock(s, x, y, w, d, e, true);
				}
			}

			// ── la barre d'état (28 px) ──────────────────────────────────────────────────────────────────────────
			void DrawStatusBar(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e, const NkPlanAppDispoCtx &c) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				static const char *const kHelps[] = {
					"Sélection : clique une pièce pour la choisir ; glisse un mur ou une pièce pour la déplacer (pas de 5 cm).",
					"Porte : clique un mur ; la porte se pose au point visé.", "Fenêtre : clique un mur extérieur ; la fenêtre se pose au point visé.",
					"Gomme : clique une porte, une fenêtre ou l'intérieur d'une pièce pour la retirer.",
					"Pièce : glisse d'un coin à l'autre, hors des pièces ; le pas est de 5 cm."};
				const nk_size k = static_cast<nk_size>(e.tool) < 5 ? static_cast<nk_size>(e.tool) : 0;
				const NkString left = e.message.Empty() ? NkString(kHelps[k]) : e.message;
				const NkString right = (e.modified ? NkString("Modifié, non enregistré") : NkString("Enregistré")) +
										NkString::Format(" · %d pièces · Ctrl+Z annule", static_cast<int>(d.view.rooms.Size()));
				// (la barre d'état du kit, s'il la prête : une seule barre d'état dans la fenêtre)
				if (c.foot) {
					c.foot(c.u, left.CStr(), right.CStr());
					return;
				}
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleH(s, r.x, r.y, r.w);
				const float32 wd = NkPlanTextWidth(kLeg, right.CStr());
				NkPlanText(dl, kLeg, r.x + 12.f, r.y + 6.f, left.CStr(), p.subtle, 0, r.w - wd - 48.f);
				NkPlanText(dl, kLeg, r.x + r.w - 12.f, r.y + 6.f, right.CStr(), p.subtle, 2);
			}

			/// Le type choisi pour la pièce qui vient d'être tracée lui est donné (une fois, dès qu'elle existe).
			void FollowTrace(NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const plan::NkPlanLevel *n = NkPlanAppLevel(e);
				if (!n)
					return;
				const nk_int32 count = static_cast<nk_int32>(n->rooms.Size());
				if (e.traceRoom && d.roomsBeforeTrace < 0)
					d.roomsBeforeTrace = count;
				if (!e.traceRoom && d.roomsBeforeTrace >= 0) {
					if (count == d.roomsBeforeTrace + 1 && d.typeTrace >= 0 && d.typeTrace < kTypeCount && !Mutation("type_oublie")) {
						const nk_size rank = static_cast<nk_size>(count - 1);
						// le nom : le libellé du type, numéroté s'il existe déjà
						NkString name = kTypes[d.typeTrace].label;
						nk_int32 already = 0;
						for (nk_size i = 0; i + 1 < n->rooms.Size(); ++i)
							if (n->rooms[i].name.StartsWith(kTypes[d.typeTrace].label))
								++already;
						if (already)
							name += NkString::Format(" %d", static_cast<int>(already + 1));
						(void)NkPlanAppNameRoom(e, rank, kTypes[d.typeTrace].type, name.CStr());
						d.chosen = static_cast<nk_int32>(rank);
						d.roomField = -1;
					}
					d.roomsBeforeTrace = -1;
				}
			}
			// ── commun à B et à C ─────────────────────────────────────────────────────────────────────────────────
			/// Un point de l'écran en unités du plan (0,1 mm), d'après le cadrage de la dernière image.
			bool ScreenToPlan(const NkPlanAppState &e, float32 px, float32 py, nk_int64 &xu, nk_int64 &yu) {
				if (!e.cadrage.valid || e.cadrage.s <= 0.0)
					return false;
				const double xd = e.cadrage.mx + (static_cast<double>(px) - e.cadrage.cx) / e.cadrage.s;
				const double yd = e.cadrage.my - (static_cast<double>(py) - e.cadrage.cy) / e.cadrage.s;
				xu = static_cast<nk_int64>(xd * 0.5 + (xd >= 0.0 ? 0.5 : -0.5));
				yu = static_cast<nk_int64>(yd * 0.5 + (yd >= 0.0 ? 0.5 : -0.5));
				return true;
			}
			NkVec2 PlanToScreen(const NkPlanAppState &e, nk_int64 xu, nk_int64 yu) {
				return NkVec2{static_cast<float32>(e.cadrage.cx + (2.0 * static_cast<double>(xu) - e.cadrage.mx) * e.cadrage.s),
							  static_cast<float32>(e.cadrage.cy - (2.0 * static_cast<double>(yu) - e.cadrage.my) * e.cadrage.s)};
			}
			nk_int64 RoundToStep(nk_int64 v, nk_int64 step) {
				return v >= 0 ? ((v + step / 2) / step) * step : -(((-v) + step / 2) / step) * step;
			}

			/// Le plan dans « t », sous des cartes qui lui retirent l'appui et la molette ; rend vrai si la souris est sur
			/// une carte. « bloquer » coupe aussi l'appui partout (la pièce du catalogue qui suit la souris).
			bool PlanUnderCards(NkPlanBase &s, const NkRect &t, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c, const NkPlanAppTints &tints,
								const NkRect *cards, nk_int32 n, bool bloquer) {
				nkgui::NkGuiContext &ui = *s.ui;
				const NkVec2 m = ui.input.mousePos;
				bool sur = false;
				for (nk_int32 k = 0; k < n; ++k)
					sur = sur || In(cards[k], m);
				const bool click0 = ui.input.mouseClicked[0];
				const float32 wheel = ui.input.wheel;
				if ((sur && !Mutation("cartes_transparentes")) || bloquer)
					ui.input.mouseClicked[0] = false;
				if (sur && !Mutation("cartes_transparentes"))
					ui.input.wheel = 0.f;
				NkPlanAppFingerprint localFingerprint;
				NkPlanAppDrawPlan(ui, t, *c.e, tints, c.planFingerprint ? *c.planFingerprint : localFingerprint);
				ui.input.mouseClicked[0] = click0;
				ui.input.wheel = wheel;
				d.zonePlan = t;
				return sur;
			}

			/// Un clic sur le plan : l'appui et le relâchement au même endroit (à 4 px), hors des cartes.
			bool PlanClick(nkgui::NkGuiContext &ui, NkPlanAppLayoutState &d, const NkRect &t, bool onCard) {
				const NkVec2 m = ui.input.mousePos;
				if (ui.input.mouseClicked[0] && In(t, m) && !onCard) {
					d.pressX = m.x;
					d.pressY = m.y;
				}
				if (!ui.input.mouseReleased[0] || onCard || !In(t, m))
					return false;
				const float32 dx = m.x - d.pressX, dy = m.y - d.pressY;
				return dx * dx + dy * dy <= 16.f;
			}

			NkPlanAppTints PaperTints(const NkPlanPalette &p) {
				NkPlanAppTints t;
				t.background = p.page;
				t.panneau = p.panneau;
				t.text = p.text;
				t.softText = p.subtle;
				t.accent = p.accent;
				t.noHeader = true;
				t.noFooter = true;
				t.grid = !Mutation("grille_absente");
				return t;
			}

			/// La taille de départ d'une pièce du catalogue (unités) : largeur et profondeur.
			void StartSize(nk_int32 type, nk_int64 &lx, nk_int64 &ly) {
				static const nk_int64 kSizes[kTypeCount][2] = {{30000, 40000}, {40000, 40000}, {30000, 35000}, {20000, 25000}, {20000, 20000}, {30000, 30000}};
				const nk_int32 k = type >= 0 && type < kTypeCount ? type : kTypeCount - 1;
				lx = kSizes[k][0];
				ly = kSizes[k][1];
			}

			// ── LA PARTIE IA, commune aux quatre : la barre, la carte de la proposition, l'aperçu sur le plan ───────────
			NkRect AiCard(const NkRect &bar, bool above, const NkPlanAppLayoutState &d) {
				if (!d.proposalOpen || bar.w <= 0.f)
					return NkRect{0.f, 0.f, 0.f, 0.f};
				const float32 h = 156.f;
				return above ? NkRect{bar.x, bar.y - 8.f - h, bar.w, h} : NkRect{bar.x, bar.y + bar.h + 8.f, bar.w, h};
			}

			/// La proposition dessinée sur le plan, avant « Accepter » (rouge si le plan la refuse).
			void AiPreview(NkPlanBase &s, const NkPlanAppState &e, const NkPlanAppLayoutState &d) {
				const NkPlanAppProposition &p = d.prop;
				if (!d.proposalOpen || !p.comprise || !e.cadrage.valid || e.mass)
					return;
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkColor c = p.allowed && p.broken == 0 ? s.p->ia : s.p->error;
				const NkColor background = NkPlanAlpha(c, 40);
				if (p.verb == NkPlanAppVerb::NK_PlanAppVerb_AddRoom) {
					const NkVec2 a = PlanToScreen(e, p.x0, p.y1), b = PlanToScreen(e, p.x1, p.y0);
					const NkRect g{a.x, a.y, b.x - a.x, b.y - a.y};
					dl.AddRectFilled(g, background);
					dl.AddRect(g, c, 2.f);
					NkPlanText(dl, kSmallF, g.x + g.w * 0.5f, g.y + g.h * 0.5f - 18.f, p.name.CStr(), c, 1);
					NkPlanText(dl, kLeg, g.x + g.w * 0.5f, g.y + g.h * 0.5f, (NkPlanAppMeters(p.x1 - p.x0) + " × " + NkPlanAppMeters(p.y1 - p.y0) + " m").CStr(), c, 1);
				} else if (p.verb == NkPlanAppVerb::NK_PlanAppVerb_SetDoor || p.verb == NkPlanAppVerb::NK_PlanAppVerb_SetWindow) {
					const nk_int64 w = (p.verb == NkPlanAppVerb::NK_PlanAppVerb_SetDoor ? NK_PLAN_APP_DOOR_WIDTH : NK_PLAN_APP_WINDOW_WIDTH) / 2;
					const bool v = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const NkVec2 a = v ? PlanToScreen(e, p.pos, p.le - w) : PlanToScreen(e, p.le - w, p.pos);
					const NkVec2 b = v ? PlanToScreen(e, p.pos, p.le + w) : PlanToScreen(e, p.le + w, p.pos);
					dl.AddLine(a, b, c, 7.f);
					dl.AddCircle(NkVec2{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, 18.f, c, 1.5f);
				} else if (p.verb == NkPlanAppVerb::NK_PlanAppVerb_DimensionRoom) {
					const plan::NkPlanLevel *n = NkPlanAppLevel(e);
					if (n && p.rank >= 0 && static_cast<nk_size>(p.rank) < n->rooms.Size() && !n->rooms[static_cast<nk_size>(p.rank)].rects.Empty()) {
						const plan::NkPlanRect r = n->rooms[static_cast<nk_size>(p.rank)].rects[0];
						const NkVec2 a = p.width ? PlanToScreen(e, r.x0 + p.value, r.y0) : PlanToScreen(e, r.x0, r.y0 + p.value);
						const NkVec2 b = p.width ? PlanToScreen(e, r.x0 + p.value, r.y1) : PlanToScreen(e, r.x1, r.y0 + p.value);
						dl.AddLine(a, b, c, 3.f);
						const NkVec2 o = p.width ? PlanToScreen(e, r.x1, (r.y0 + r.y1) / 2) : PlanToScreen(e, (r.x0 + r.x1) / 2, r.y1);
						dl.AddLine(o, NkVec2{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, c, 1.5f);
					}
				}
			}

			/// La barre où l'on écrit en mots, et la carte de la proposition (Accepter ou Refuser). Rien ne change avant « Accepter ».
			void AiBar(NkPlanBase &s, const NkRect &r, const NkRect &card, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiContext &ui = *s.ui;
				nkgui::NkGuiDrawList &dl = s.DL();
				NkPlanFloatingPanel(s, r, 10.f);
				dl.AddRect(NkRect{r.x + 1.f, r.y + 1.f, r.w - 2.f, r.h - 2.f}, NkPlanAlpha(p.ia, 90), 1.f, 9.f);
				NkPlanIcon(dl, "ia", NkRect{r.x + 12.f, r.y + (r.h - 18.f) * 0.5f, 18.f, 18.f}, p.ia);
				const nkgui::NkGuiLayout savedLayout = ui.layout;
				const nkgui::NkGuiTheme savedTheme = ui.theme;
				ThemeInput(ui, p);
				ui.layout.region = NkRect{r.x + 38.f, r.y + (r.h - 28.f) * 0.5f, r.w - 38.f - 84.f, 28.f};
				ui.layout.cursor = NkVec2{ui.layout.region.x, ui.layout.region.y};
				ui.layout.lineStartX = ui.layout.region.x;
				ui.layout.curLineH = 0.f;
				const bool input = nkgui::InputText(ui, "##dispo.ia", d.ia, static_cast<int32>(sizeof(d.ia)));
				s.Target("##dispo.ia", NkRect{r.x + 38.f, r.y, r.w - 38.f - 84.f, r.h});
				ui.layout = savedLayout;
				ui.theme = savedTheme;
				if (!d.ia[0])
					NkPlanText(dl, kBody, r.x + 44.f, r.y + (r.h - 20.f) * 0.5f, "Décris un changement : « pose une porte entre la chambre et l'escalier »",
								p.inactive, 0, r.w - 44.f - 96.f);
				const bool sendClicked = NkPlanButton(s, "dispo.ia.envoyer", NkRect{r.x + r.w - 80.f, r.y + (r.h - 30.f) * 0.5f, 72.f, 30.f}, "Envoyer",
												  NkPlanKind::NK_PlanKind_Secondary, nullptr, d.ia[0] != '\0');
				if ((input || sendClicked) && d.ia[0]) {
					(void)NkPlanAppComprendre(e, d.ia, d.prop);
					NkPlanAppEssayer(e, d.prop);
					d.proposalOpen = true;
					if (Mutation("ia_sans_accepter") && d.prop.allowed) // contre-épreuve : le changement passe sans « Accepter »
						(void)NkPlanAppApply(e, d.prop);
				}
				// (26/12) la réponse d'Ilyana arrive : relue par la même porte que les verbes (NkPlanAppParseVerb), essayée sur
				// une copie, montrée dans la même carte ; rien ne change avant « Accepter »
				if (NkPlanAppIlyanaFrame(d.ilyana)) {
					NkPlanAppProposition r;
					r.phrase = d.ilyana.phrase;
					if (d.ilyana.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Delivered) {
						if (NkPlanAppIlyanaParse(e, d.ilyana.reply, r))
							NkPlanAppEssayer(e, r);
					} else {
						r.reason = NkString("Ilyana n'a pas répondu : ") + d.ilyana.reason;
					}
					d.prop = r;
					d.proposalOpen = true;
					if (NkPlanAppIlyanaAppliesImmediately() && d.prop.comprise && d.prop.allowed) // contre-épreuve : sans « Accepter »
						(void)NkPlanAppApply(e, d.prop);
				}
				if (!d.proposalOpen || card.w <= 0.f)
					return;
				// la carte de la proposition
				const NkPlanAppProposition &q = d.prop;
				NkPlanFloatingPanel(s, card, 12.f);
				dl.AddRect(NkRect{card.x + 1.f, card.y + 1.f, card.w - 2.f, card.h - 2.f}, NkPlanAlpha(p.ia, 110), 1.f, 11.f);
				float32 y = card.y + 12.f;
				NkPlanIcon(dl, "ia", NkRect{card.x + 14.f, y + 2.f, 16.f, 16.f}, p.ia);
				NkPlanText(dl, kLabel, card.x + 38.f, y, "Proposition", p.text);
				const NkPlanTone tone = !q.comprise ? NkPlanTone::NK_PlanTone_Neutral
										: (!q.allowed || q.broken) ? NkPlanTone::NK_PlanTone_Error
																	  : NkPlanTone::NK_PlanTone_Ai;
				const char *word = !q.comprise ? "pas comprise" : (!q.allowed ? "refusée par le plan" : (q.broken ? "casse une règle" : "à valider"));
				NkPlanBadge(s, card.x + card.w - 14.f - NkPlanBadgeWidth(word, true), y - 1.f, tone, word);
				y += 28.f;
				y += Paragraph(dl, kSmall, card.x + 14.f, y, card.w - 28.f, (q.comprise ? q.compris : q.reason).CStr(), q.comprise ? p.text : p.subtle, 3) + 4.f;
				if (q.comprise) {
					NkString verdict;
					NkColor vc = p.ok;
					if (!q.allowed) {
						verdict = q.reason;
						vc = p.error;
					} else if (q.broken) {
						for (nk_size i = 0; i < q.rules.Size(); ++i)
							if (q.rules[i].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error) {
								verdict = NkString("Casserait : «\xC2\xA0") + q.rules[i].text + "\xC2\xA0» (" + q.rules[i].measure + ")";
								break;
							}
						vc = p.error;
					} else {
						verdict = NkString::Format("Les règles tiennent après le changement (%d sur %d vérifiées).", static_cast<int>(q.met), static_cast<int>(q.checked));
					}
					(void)Paragraph(dl, kLeg, card.x + 14.f, y, card.w - 28.f, verdict.CStr(), vc, 2);
				}
				const float32 by = card.y + card.h - 12.f - 32.f;
				// le bouton de droite (Accepter, ou Demander à Ilyana quand la phrase n'est pas comprise) fixe la place de
				// Refuser (Fermer quand il n'y a rien à refuser). Avant : Refuser toujours à 112 px du bord, il passait sous
				// « Demander à Ilyana ».
				const float32 wRight = q.comprise ? 112.f : 160.f;
				if (NkPlanButton(s, "dispo.ia.refuser", NkRect{card.x + card.w - 14.f - wRight - 8.f - 96.f, by, 96.f, 32.f}, q.comprise ? "Refuser" : "Fermer",
								 NkPlanKind::NK_PlanKind_Secondary))
					d.proposalOpen = false;
				if (q.comprise) {
					if (NkPlanButton(s, "dispo.ia.accepter", NkRect{card.x + card.w - 14.f - 112.f, by, 112.f, 32.f}, "Accepter", NkPlanKind::NK_PlanKind_Primary, "coche", q.allowed)) {
						const plan::NkPlanLevel *n = NkPlanAppLevel(e);
						const nk_int32 before = n ? static_cast<nk_int32>(n->rooms.Size()) : 0;
						if (NkPlanAppApply(e, q)) {
							if (q.verb == NkPlanAppVerb::NK_PlanAppVerb_AddRoom)
								d.chosen = before;
							else if (q.verb == NkPlanAppVerb::NK_PlanAppVerb_DimensionRoom)
								d.chosen = q.rank;
							d.roomField = -1;
							d.proposalOpen = false;
							d.ia[0] = '\0';
						}
					}
				} else {
					// (26/12) branché : la phrase part chez Ilyana (NkPlanAppIlyana, réglages partagés des fournisseurs). Avant,
					// un bouton éteint et sa bulle :
					//   (void)NkPlanButton(s, "dispo.ia.ilyana", ri, "Demander à Ilyana", NkPlanKind::NK_PlanKind_Secondary, "ia", false);
					//   (void)NkPlanZone(s, "dispo.ia.ilyana.bulle", ri, &hov);
					//   if (hov)
					//       NkPlanBulle(s, ri.x - 120.f, ri.y - 34.f, "À brancher : le panneau IA du kit et Ilyana (NKConverse)");
					const bool enVol = d.ilyana.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Waiting;
					const NkRect ri{card.x + card.w - 14.f - 160.f, by, 160.f, 32.f};
					if (NkPlanButton(s, "dispo.ia.ilyana", ri, enVol ? "Ilyana réfléchit..." : "Demander à Ilyana", NkPlanKind::NK_PlanKind_Secondary, "ia",
									 !enVol && d.ia[0] != '\0'))
						(void)NkPlanAppIlyanaAsk(d.ilyana, e, d.ia);
				}
			}

			// ── B : PAS À PAS ─────────────────────────────────────────────────────────────────────────────────────
			const char *const kSteps[] = {"Programme", "Plan de masse", "Les pièces", "Portes et fenêtres", "Coupes et façades", "Maquette 3D"};
			bool LayoutStep(nk_int32 k, const NkPlanAppState &e) {
				return k == 2 || k == 3 || k == 5 || (k == 1 && e.doc.hasTerrain);
			}
			void GoToStep(NkPlanAppLayoutState &d, NkPlanAppState &e, nk_int32 k) {
				if (!LayoutStep(k, e))
					return;
				d.step = k;
				d.plateau = d.set = d.aimedWall = false;
				e.mass = k == 1;
				e.tool = NkPlanAppTool::NK_PlanAppTool_Selection;
			}

			void DrawSteps(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleH(s, r.x, r.y + r.h - 1.f, r.w);
				float32 x = r.x + 24.f;
				const bool program = !e.doc.needs.Empty();
				for (nk_int32 k = 0; k < 6; ++k) {
					if (k) {
						dl.AddRectFilled(NkRect{x, r.y + r.h * 0.5f - 1.f, 24.f, 1.5f}, p.edge);
						x += 32.f;
					}
					const bool done = k < d.step && (k != 0 || program);
					const bool active = k == d.step;
					const float32 w = 24.f + 8.f + NkPlanTextWidth(kLabel, kSteps[k]);
					const NkRect zr{x - 4.f, r.y + 10.f, w + 8.f, r.h - 20.f};
					bool hov = false;
					const NkString id = NkString::Format("dispo.etape.%d", static_cast<int>(k));
					if (NkPlanZone(s, id.CStr(), zr, &hov))
						GoToStep(d, e, k);
					const NkVec2 c{x + 12.f, r.y + r.h * 0.5f};
					if (done) {
						dl.AddCircleFilled(c, 12.f, p.ok);
						NkPlanIcon(dl, "coche", NkRect{c.x - 7.f, c.y - 7.f, 14.f, 14.f}, NkColor{255, 255, 255, 255}, 2.f);
					} else if (active) {
						dl.AddCircleFilled(c, 12.f, p.accent);
						NkPlanText(dl, kLeg, c.x, c.y - 8.f, NkString::Format("%d", static_cast<int>(k + 1)).CStr(), NkColor{255, 255, 255, 255}, 1);
					} else {
						dl.AddCircle(c, 11.f, p.edge, 1.5f);
						NkPlanText(dl, kLeg, c.x, c.y - 8.f, NkString::Format("%d", static_cast<int>(k + 1)).CStr(), p.subtle, 1);
					}
					NkPlanText(dl, kLabel, x + 32.f, r.y + (r.h - 20.f) * 0.5f, kSteps[k], (done || active) ? p.text : (LayoutStep(k, e) ? p.subtle : p.inactive));
					if (hov && !LayoutStep(k, e))
						NkPlanBulle(s, zr.x, zr.y + zr.h + 6.f, k == 0 ? "À venir : le programme à l'écran" : "À venir : les coupes et les façades");
					x += w;
				}
				// l'action primaire : l'étape suivante
				nk_int32 rest = d.step + 1;
				while (rest < 6 && !LayoutStep(rest, e))
					++rest;
				if (rest < 6) {
					const NkString label = NkString("Continuer : ") + kSteps[rest];
					const float32 w = NkPlanButtonWidth(label.CStr(), true) + 16.f;
					if (NkPlanButton(s, "dispo.continuer", NkRect{r.x + r.w - 16.f - w, r.y + 8.f, w, 40.f}, label.CStr(), NkPlanKind::NK_PlanKind_Primary, "chevron"))
						GoToStep(d, e, rest);
				}
			}

			void DrawLeftB(NkPlanBase &s, const NkRect &r, NkPlanAppLayoutState &d, NkPlanAppState &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanRuleV(s, r.x + r.w - 1.f, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 24.f;
				const NkString bldg = (e.building >= 0 && static_cast<nk_size>(e.building) < d.view.buildings.Size()) ? d.view.buildings[static_cast<nk_size>(e.building)] : NkString("");
				NkPlanText(dl, kSub, x, y, bldg.CStr(), p.text, 0, w);
				y += 26.f;
				const NkString sub = NkString::Format("%d niveaux", static_cast<int>(d.view.levels.Size())) + (d.view.terrain.Empty() ? NkString("") : NkString(" · terrain ") + d.view.terrain);
				y += Paragraph(dl, kLeg, x, y, w, sub.CStr(), p.subtle, 2) + 12.f;
				const nk_size nn = d.view.levels.Size();
				for (nk_size k = 0; k < nn; ++k) {
					const NkPlanAppLevelView &nv = d.view.levels[k];
					const NkRect c{x, y, w, 52.f};
					const bool chosen = !e.mass && nv.level == e.level;
					bool hov = false;
					const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.building), static_cast<int>(nv.level));
					if (NkPlanZone(s, id.CStr(), c, &hov)) {
						e.level = nv.level;
						e.mass = false;
						d.chosen = -1;
						if (d.step < 2)
							d.step = 2;
					}
					if (chosen) {
						dl.AddRectFilled(c, p.softAccent, NkPlanRadius::Lg);
						dl.AddRect(c, p.accent, 2.f, NkPlanRadius::Lg);
					} else {
						dl.AddRectFilled(c, hov ? p.eleve : p.card, NkPlanRadius::Lg);
						dl.AddRect(c, p.edge, 1.f, NkPlanRadius::Lg);
					}
					// la dalle : plus étroite en montant (une coupe du bâtiment)
					const float32 dw = 40.f - 6.f * static_cast<float32>(k);
					dl.AddRectFilled(NkRect{c.x + 12.f + (40.f - dw) * 0.5f, c.y + 19.f, dw, 14.f}, chosen ? p.accent : NkColor{203, 213, 225, 255}, 3.f);
					NkPlanText(dl, kLabel, c.x + 64.f, c.y + 7.f, nv.name.CStr(), p.text, 0, c.w - 140.f);
					NkPlanText(dl, kLeg, c.x + 64.f, c.y + 28.f, ((nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMeters(nv.z) + " m").CStr(), p.subtle);
					NkPlanText(dl, kLeg, c.x + c.w - 12.f, c.y + 18.f, NkString::Format("%d pièces", static_cast<int>(nv.rooms)).CStr(), p.subtle, 2);
					y += 60.f;
				}
				NkPlanRuleH(s, x, y + 4.f, w);
				y += 20.f;
				const plan::NkPlanLevel *n = NkPlanAppLevel(e);
				NkPlanText(dl, kLabel, x, y, e.mass ? "Le terrain" : (NkString("Pièces du niveau ") + (n ? n->name : NkString(""))).CStr(), p.text, 0, w - 24.f);
				NkPlanText(dl, kLeg, x + w, y + 2.f, NkString::Format("%d", static_cast<int>(d.view.rooms.Size())).CStr(), p.subtle, 2);
				y += 28.f;
				const float32 bottom = r.y + r.h - 16.f - 140.f;
				if (!e.mass)
					for (nk_size k = 0; k < d.view.rooms.Size() && y + 36.f <= bottom; ++k) {
						const NkPlanAppRoomView &q = d.view.rooms[k];
						const NkString id = NkString::Format("dispo.piece.%d", static_cast<int>(q.rank));
						const NkString val = plan::NkPlanQuartersFr(q.quarters) + " m²";
						const NkColor t = TypeTint(q.type);
						if (Line(s, id.CStr(), NkRect{x, y, w, 36.f}, nullptr, &t, q.name.CStr(), val.CStr(), d.chosen == q.rank, true)) {
							d.chosen = q.rank;
							d.roomField = -1;
							d.aimedWall = false;
						}
						y += 36.f;
					}
				// ce que NKPlan vérifie
				const NkRect cr{x, r.y + r.h - 16.f - 132.f, w, 132.f};
				NkPlanCard(s, cr);
				NkPlanText(dl, kLabel, cr.x + 12.f, cr.y + 12.f, "Ce que NKPlan vérifie", p.text);
				const nk_int32 faults = d.view.checkedRules - d.view.metRules;
				NkPlanBadge(s, cr.x + 12.f, cr.y + 40.f, faults ? NkPlanTone::NK_PlanTone_Attention : NkPlanTone::NK_PlanTone_Ok, faults ? "Une chose à revoir" : "Tout est bon");
				const char *phrase = "Les règles écrites dans le plan tiennent.";
				for (nk_size k = 0; k < d.view.rules.Size(); ++k)
					if (d.view.rules[k].state == NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Error) {
						phrase = d.view.rules[k].measure.CStr();
						break;
					}
				(void)Paragraph(dl, kLeg, cr.x + 12.f, cr.y + 70.f, cr.w - 24.f, phrase, p.subtle, 3);
			}

			void DrawB(NkPlanBase &s, const NkRect &zone, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c) {
				NkPlanAppState &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				if (e.mass)
					d.step = 1;
				const NkRect re{zone.x, zone.y, zone.w, 56.f};
				const NkRect rg{zone.x, zone.y + 56.f, 280.f, zone.h - 56.f};
				const NkRect t{zone.x + 280.f, zone.y + 56.f, zone.w - 280.f, zone.h - 56.f};
				// les cartes de la toile (placées avant le plan : elles lui coupent la souris)
				// l'indication (et la barre IA dessous) se centre à gauche de la colonne de la carte de la pièce choisie
				// (300 px) : la carte ne la recouvre jamais. Avant : NkRect{t.x + (t.w - 640.f) * 0.5f, t.y + 16.f, 640.f, 56.f}
				const float32 free = t.w - 16.f - 300.f - 32.f;
				const float32 wIndex = free < 640.f ? (free < 360.f ? 360.f : free) : 640.f;
				const NkRect index{t.x + 16.f + (free > wIndex ? (free - wIndex) * 0.5f : 0.f), t.y + 16.f, wIndex, 56.f};
				const float32 wDock = 6.f * 72.f + 16.f + 72.f;
				const NkRect dock{t.x + (t.w - wDock) * 0.5f, t.y + t.h - 16.f - 72.f, wDock, 72.f};
				const NkRect tray{t.x + (t.w - 860.f) * 0.5f, dock.y - 12.f - 112.f, 860.f, 112.f};
				const NkRect zoom{t.x + t.w - 16.f - 186.f, t.y + 16.f, 186.f, 40.f};
				NkRect wallCard{0.f, 0.f, 0.f, 0.f}, choiceCard{t.x + t.w - 16.f - 300.f, t.y + 72.f, 300.f, 300.f};
				if (d.aimedWall)
					wallCard = NkRect{d.wallX - 120.f, d.wallY - 60.f, 240.f, 48.f};
				const bool choice = d.step >= 2 && d.step <= 3 && !d.set && d.chosen >= 0 && static_cast<nk_size>(d.chosen) < d.view.rooms.Size();
				if (!choice)
					choiceCard = NkRect{0.f, 0.f, 0.f, 0.f};
				const NkRect bar{index.x, index.y + index.h + 8.f, index.w, 44.f};
				const NkRect card = AiCard(bar, false, d);
				const NkRect cards[] = {index, dock, d.plateau ? tray : NkRect{0.f, 0.f, 0.f, 0.f}, zoom, wallCard, choiceCard, bar, card};
				bool sur = false;
				if (d.step == 5) {
					// la maquette 3D occupe la toile
					NkPlanAppTints tv = PaperTints(p);
					NkPlanAppFingerprint localFingerprint;
					dl.PushClipRect(t);
					NkPlanAppDrawVolume(ui, t, e, tv, c.volumeFingerprint ? *c.volumeFingerprint : localFingerprint);
					dl.PopClipRect();
					d.zoneVolume = t;
				} else {
					dl.PushClipRect(t);
					// le niveau se cadre dans ce que l'indication, la barre IA et le dock laissent voir (le plateau du
					// catalogue, ouvert un instant, ne fait pas sauter le plan). Avant : PaperTints(p) seul.
					NkPlanAppTints tp = PaperTints(p);
					if (!Mutation("plan_sous_cartes")) {
						tp.topIndent = bar.y + bar.h - t.y;
						tp.bottomIndent = t.y + t.h - dock.y;
						// B pose les pièces d'un clic à côté des autres : le cadrage laisse un quart de place autour
						tp.ampleur = 0.75f;
					}
					sur = PlanUnderCards(s, t, d, c, tp, cards, 8, d.set);
					AiPreview(s, e, d);
					dl.PopClipRect();
					NorthAndScale(s, NkRect{t.x, t.y + 40.f, t.w, t.h - 120.f}, e, true);
				}
				const NkVec2 m = ui.input.mousePos;
				const bool click = d.step != 5 && PlanClick(ui, d, t, sur);
				// la pièce du catalogue qui suit la souris : un fantôme, le clic la pose
				if (d.set && In(t, m) && !sur && !e.mass) {
					nk_int64 xu = 0, yu = 0, lx = 0, ly = 0;
					if (ScreenToPlan(e, m.x, m.y, xu, yu)) {
						StartSize(d.typePose, lx, ly);
						const nk_int64 x0 = RoundToStep(xu - lx / 2, NK_PLAN_APP_WALL_STEP), y0 = RoundToStep(yu - ly / 2, NK_PLAN_APP_WALL_STEP);
						const NkVec2 a = PlanToScreen(e, x0, y0 + ly), b = PlanToScreen(e, x0 + lx, y0);
						const NkRect g{a.x, a.y, b.x - a.x, b.y - a.y};
						dl.AddRectFilled(g, NkPlanAlpha(p.accent, 30));
						dl.AddRect(g, p.accent, 2.f);
						const NkString l = NkString(kTypes[d.typePose].label) + " · " + NkPlanAppMeters(lx) + " × " + NkPlanAppMeters(ly) + " m · clic pour poser";
						NkPlanBulle(s, g.x + g.w + 8.f, g.y + g.h * 0.5f - 14.f, l.CStr());
						if (click && !Mutation("pose_debranchee")) {
							const plan::NkPlanLevel *n = NkPlanAppLevel(e);
							const nk_size before = n ? n->rooms.Size() : 0;
							if (NkPlanAppAddRoom(e, x0, y0, x0 + lx, y0 + ly)) {
								const plan::NkPlanLevel *n2 = NkPlanAppLevel(e);
								if (n2 && n2->rooms.Size() == before + 1) {
									(void)NkPlanAppNameRoom(e, before, kTypes[d.typePose].type, kTypes[d.typePose].label);
									d.chosen = static_cast<nk_int32>(before);
									d.roomField = -1;
								}
								d.set = false;
								d.plateau = false;
							}
						}
					}
				} else if (click && !d.set && !e.mass && e.tool == NkPlanAppTool::NK_PlanAppTool_Selection) {
					// l'objet d'abord : un mur ouvre la carte Porte / Fenêtre, une pièce se choisit
					NkPlanAppWall wall;
					nk_int64 xu = 0, yu = 0;
					if (NkPlanAppWallUnderPoint(e, m.x, m.y, wall) && ScreenToPlan(e, m.x, m.y, xu, yu)) {
						d.aimedWall = true;
						d.wall = wall;
						d.wallAlong = wall.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? yu : xu;
						d.wallX = m.x;
						d.wallY = m.y;
						d.chosen = -1;
						if (d.step == 2)
							d.step = 3;
					} else {
						d.aimedWall = false;
						d.chosen = NkPlanAppRoomUnderPoint(e, m.x, m.y);
						d.roomField = -1;
					}
				}
				// la carte d'aide
				NkPlanFloatingPanel(s, index, 12.f);
				dl.AddCircleFilled(NkVec2{index.x + 32.f, index.y + 28.f}, 16.f, p.softAccent);
				NkPlanIcon(dl, "souris", NkRect{index.x + 24.f, index.y + 20.f, 16.f, 16.f}, p.accentText);
				const char *help = "Clique une pièce pour changer ses cotes ou son type ; « Pièce », en bas, en ajoute une.";
				if (d.step == 1)
					help = "Le terrain, la rue et l'emprise des bâtiments. Choisis un niveau à gauche pour dessiner ses pièces.";
				else if (d.step == 5)
					help = "La maquette 3D du niveau, coupée à 1,20 m : glisse pour tourner, molette pour rapprocher.";
				else if (d.set || d.plateau)
					help = "Choisis une pièce en bas, puis clique où la poser : elle prend sa taille de départ, tu la changeras après.";
				else if (d.step == 3)
					help = "Clique un mur, puis choisis ce que tu y mets : une porte ou une fenêtre.";
				(void)Paragraph(dl, kBody, index.x + 60.f, index.y + 8.f, index.w - 76.f, help, p.text, 2);
				// le plateau des pièces
				if (d.plateau) {
					NkPlanFloatingPanel(s, tray, 12.f);
					NkPlanText(dl, kLabel, tray.x + 12.f, tray.y + 10.f, "Quelle pièce ajouter ?", p.text);
					NkPlanText(dl, kLeg, tray.x + tray.w - 12.f, tray.y + 12.f, "taille de départ, modifiable", p.subtle, 2);
					float32 x = tray.x + 12.f;
					for (nk_int32 k = 0; k < kTypeCount; ++k) {
						const NkRect tp{x, tray.y + 38.f, 128.f, 62.f};
						const bool taken = d.set && d.typePose == k;
						bool hov = false;
						const NkString id = NkString::Format("dispo.catalogue.%s", kTypes[k].type);
						if (NkPlanZone(s, id.CStr(), tp, &hov)) {
							d.typePose = k;
							d.set = true;
						}
						dl.AddRectFilled(tp, taken ? p.softAccent : (hov ? p.eleve : p.card), 8.f);
						dl.AddRect(tp, taken ? p.accent : p.edge, taken ? 2.f : 1.f, 8.f);
						nk_int64 lx = 0, ly = 0;
						StartSize(k, lx, ly);
						dl.AddRectFilled(NkRect{tp.x + 10.f, tp.y + 10.f, 10.f, 10.f}, TypeTint(kTypes[k].type), 3.f);
						NkPlanText(dl, kSmallM, tp.x + 10.f, tp.y + 24.f, kTypes[k].label, p.text, 0, tp.w - 16.f);
						NkPlanText(dl, kLeg, tp.x + 10.f, tp.y + 42.f, (plan::NkPlanQuartersFr(4 * lx * ly) + " m²").CStr(), p.subtle);
						x += 136.f;
					}
				}
				// la carte du mur cliqué : ce qu'on y met
				if (d.aimedWall) {
					NkPlanFloatingPanel(s, wallCard, 10.f);
					const float32 bw = 110.f;
					if (NkPlanButton(s, "dispo.mur.porte", NkRect{wallCard.x + 8.f, wallCard.y + 8.f, bw, 32.f}, "Porte", NkPlanKind::NK_PlanKind_Primary, "porte")) {
						if (NkPlanAppAddDoor(e, d.wall.orientation, d.wall.pos, d.wallAlong))
							d.aimedWall = false;
					}
					if (NkPlanButton(s, "dispo.mur.fenetre", NkRect{wallCard.x + 8.f + bw + 4.f, wallCard.y + 8.f, bw, 32.f}, "Fenêtre", NkPlanKind::NK_PlanKind_Secondary, "fenetre")) {
						if (NkPlanAppAddWindow(e, d.wall.orientation, d.wall.pos, d.wallAlong))
							d.aimedWall = false;
					}
				}
				// la pièce choisie : ses cotes et son type, dans une carte à droite. Le rang se relit ICI : le clic de cette
				// image a pu le changer (un mur cliqué le met à -1, une pose le met au rang neuf que la vue n'a pas encore).
				// Avant : if (choix) seul, et pieces[-1] lu quand on cliquait un mur avec une pièce choisie (plantage).
				const bool choiceInBounds = d.chosen >= 0 && static_cast<nk_size>(d.chosen) < d.view.rooms.Size();
				if (choice && !choiceInBounds && Mutation("choix_perime"))
					++d.outOfBounds; // la contre-épreuve : l'ancien test aurait lu ici hors du tableau (compté, pas lu)
				if (choice && choiceInBounds) {
					NkPlanFloatingPanel(s, choiceCard, 12.f);
					float32 y = choiceCard.y + 14.f;
					NkPlanText(dl, kSub, choiceCard.x + 16.f, y, d.view.rooms[static_cast<nk_size>(d.chosen)].name.CStr(), p.text, 0, choiceCard.w - 32.f);
					y += 34.f;
					ChosenRoomBlock(s, choiceCard.x + 16.f, y, choiceCard.w - 32.f, d, e, true);
				}
				// le message du dernier changement, au-dessus du dock
				if (!e.message.Empty() && !d.plateau) {
					const float32 wm = NkPlanTextWidth(kBody, e.message.CStr()) + 32.f;
					const NkRect tm{t.x + (t.w - wm) * 0.5f, dock.y - 12.f - 44.f, wm, 44.f};
					NkPlanFloatingPanel(s, tm, 10.f);
					NkPlanText(dl, kBody, tm.x + 16.f, tm.y + 12.f, e.message.CStr(), e.message.StartsWith("Refusé") ? p.error : p.text);
				}
				// le dock des outils
				{
					NkPlanFloatingPanel(s, dock, 12.f);
					struct O {
							const char *ic, *label, *target;
							nk_int32 kind; // 0 choisir, 1 pièce, 2 porte, 3 fenêtre, 4 gomme
					};
					const O L[] = {{"fleche", "Choisir", "dispo.dock.choisir", 0}, {"piece", "Pièce", "dispo.dock.piece", 1}, {"porte", "Porte", "dispo.dock.porte", 2},
								   {"fenetre", "Fenêtre", "dispo.dock.fenetre", 3}, {"gomme", "Effacer", "dispo.dock.effacer", 4}};
					float32 x = dock.x + 8.f;
					for (int k = 0; k < 5; ++k) {
						const NkRect r{x, dock.y + 8.f, 68.f, 56.f};
						bool active = false;
						switch (L[k].kind) {
							case 0:
								active = e.tool == NkPlanAppTool::NK_PlanAppTool_Selection && !d.plateau && !d.set;
								break;
							case 1:
								active = d.plateau || d.set;
								break;
							case 2:
								active = e.tool == NkPlanAppTool::NK_PlanAppTool_Door;
								break;
							case 3:
								active = e.tool == NkPlanAppTool::NK_PlanAppTool_Window;
								break;
							default:
								active = e.tool == NkPlanAppTool::NK_PlanAppTool_Eraser;
								break;
						}
						bool hov = false;
						if (NkPlanZone(s, L[k].target, r, &hov)) {
							d.aimedWall = false;
							d.plateau = L[k].kind == 1 ? !d.plateau : false;
							d.set = false;
							e.tool = L[k].kind == 2   ? NkPlanAppTool::NK_PlanAppTool_Door
									  : L[k].kind == 3 ? NkPlanAppTool::NK_PlanAppTool_Window
									  : L[k].kind == 4 ? NkPlanAppTool::NK_PlanAppTool_Eraser
														: NkPlanAppTool::NK_PlanAppTool_Selection;
							if (L[k].kind == 1 || L[k].kind == 0)
								d.step = d.step == 1 || d.step == 5 ? 2 : d.step;
							if (L[k].kind == 2 || L[k].kind == 3)
								d.step = 3;
							e.mass = false;
						}
						if (active) {
							dl.AddRectFilled(r, p.softAccent, 8.f);
							dl.AddRect(r, p.accent, 1.f, 8.f);
						} else if (hov) {
							dl.AddRectFilled(r, p.softNeutral, 8.f);
						}
						const NkColor col = active ? p.accentText : p.subtle;
						NkPlanIcon(dl, L[k].ic, NkRect{r.x + 24.f, r.y + 8.f, 20.f, 20.f}, col);
						NkPlanText(dl, kLeg, r.x + 34.f, r.y + 34.f, L[k].label, col, 1);
						x += 72.f;
					}
					NkPlanRuleV(s, x + 4.f, dock.y + 16.f, 40.f);
					x += 16.f;
					const NkRect r{x, dock.y + 8.f, 68.f, 56.f};
					bool hov = false;
					const bool can = !e.annulations.Empty();
					if (NkPlanZone(s, "dispo.dock.annuler", r, &hov) && can)
						(void)NkPlanAppCancel(e);
					if (hov && can)
						dl.AddRectFilled(r, p.softNeutral, 8.f);
					NkPlanIcon(dl, "annuler", NkRect{r.x + 24.f, r.y + 8.f, 20.f, 20.f}, can ? p.subtle : p.inactive);
					NkPlanText(dl, kLeg, r.x + 34.f, r.y + 34.f, "Annuler", can ? p.subtle : p.inactive, 1);
				}
				// le zoom
				{
					NkPlanFloatingPanel(s, zoom, 10.f);
					float32 x = zoom.x + 4.f;
					const float32 y = zoom.y + 4.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.moins", NkRect{x, y, 32.f, 32.f}, "moins", false, 16.f))
						e.zoom2D = e.zoom2D / 1.25f < 0.2f ? 0.2f : e.zoom2D / 1.25f;
					x += 34.f;
					NkPlanText(dl, kSmallM, x + 24.f, y + 7.f, NkString::Format("%d %%", static_cast<int>(e.zoom2D * 100.f + 0.5f)).CStr(), p.subtle, 1);
					x += 50.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.plus", NkRect{x, y, 32.f, 32.f}, "plus", false, 16.f))
						e.zoom2D = e.zoom2D * 1.25f > 20.f ? 20.f : e.zoom2D * 1.25f;
					x += 34.f;
					if (NkPlanButtonIcon(s, "dispo.zoom.recadrer", NkRect{x, y, 32.f, 32.f}, "recadrer", false, 16.f)) {
						e.zoom2D = 1.f;
						e.panX = e.panY = 0.f;
						e.distance = 0.f;
					}
				}
				if (d.step != 5)
					AiBar(s, bar, card, d, e);
				DrawSteps(s, re, d, e);
				DrawLeftB(s, rg, d, e);
				// la barre d'état du kit dit aussi l'état de B (sinon elle gardait celui de la disposition d'avant) ; sans
				// elle, B n'a que son message flottant
				if (c.foot)
					DrawStatusBar(s, NkRect{0.f, 0.f, 0.f, 0.f}, d, e, c);
			}

			// ── C : PLAN, VOLUME ET RÈGLES ────────────────────────────────────────────────────────────────────────
			void DrawC(NkPlanBase &s, const NkRect &zone, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c) {
				NkPlanAppState &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const float32 hState = c.foot ? 0.f : 28.f;
				const NkRect rb{zone.x, zone.y, zone.w, 44.f};
				const NkRect rr{zone.x, zone.y + 44.f, 72.f, zone.h - 44.f - hState};
				const NkRect rd{zone.x + zone.w - 336.f, zone.y + 44.f, 336.f, zone.h - 44.f - hState};
				const NkRect center{zone.x + 72.f, zone.y + 44.f, zone.w - 72.f - 336.f, zone.h - 44.f - hState};
				const NkRect state{zone.x, zone.y + zone.h - hState, zone.w, hState};
				// les vues : le plan, le volume, ou les deux côte à côte ; dessous, la barre de commande (la partie IA)
				const NkRect views{center.x, center.y, center.w, center.h - 56.f};
				const NkRect command{center.x, center.y + center.h - 56.f, center.w, 56.f};
				const NkRect bar{command.x + 12.f, command.y + 8.f, command.w - 24.f, 40.f};
				NkRect vp = views, vv{0.f, 0.f, 0.f, 0.f};
				if (d.views == 1) {
					vp.w = math::NkFloor(views.w * 0.58f);
					vv = NkRect{views.x + vp.w + 1.f, views.y, views.w - vp.w - 1.f, views.h};
				} else if (d.views == 2) {
					vp = NkRect{0.f, 0.f, 0.f, 0.f};
					vv = views;
				}
				const NkRect card = AiCard(NkRect{bar.x, bar.y, vp.w > 0.f ? vp.w - 24.f : bar.w, bar.h}, true, d);
				const float32 hn = 8.f + 30.f * static_cast<float32>(d.view.levels.Size());
				const NkRect levels{vp.x + 12.f, vp.y + vp.h - 12.f - hn, 216.f, hn};
				if (vp.w > 0.f) {
					const NkRect cards[] = {levels, card};
					dl.PushClipRect(vp);
					const bool sur = PlanUnderCards(s, vp, d, c, PaperTints(p), cards, 2, false);
					AiPreview(s, e, d);
					dl.PopClipRect();
					if (e.tool == NkPlanAppTool::NK_PlanAppTool_Selection && PlanClick(ui, d, vp, sur) && !e.mass) {
						d.chosen = NkPlanAppRoomUnderPoint(e, ui.input.mousePos.x, ui.input.mousePos.y);
						d.roomField = -1;
					}
					NorthAndScale(s, vp, e, true);
					// les niveaux du bâtiment, en bas à gauche
					NkPlanFloatingPanel(s, levels);
					float32 y = levels.y + 4.f;
					for (nk_size k = 0; k < d.view.levels.Size(); ++k) {
						const NkPlanAppLevelView &nv = d.view.levels[k];
						const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.building), static_cast<int>(nv.level));
						const NkString alt = (nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMeters(nv.z);
						if (Line(s, id.CStr(), NkRect{levels.x + 4.f, y, levels.w - 8.f, 30.f}, "niveaux", nullptr, nv.name.CStr(), alt.CStr(), !e.mass && nv.level == e.level)) {
							e.level = nv.level;
							e.mass = false;
							d.chosen = -1;
						}
						y += 30.f;
					}
				}
				if (vv.w > 0.f) {
					NkPlanAppTints tv = PaperTints(p);
					NkPlanAppFingerprint localFingerprint;
					dl.PushClipRect(vv);
					NkPlanAppDrawVolume(ui, vv, e, tv, c.volumeFingerprint ? *c.volumeFingerprint : localFingerprint);
					dl.PopClipRect();
					d.zoneVolume = vv;
					if (d.views == 1)
						NkPlanRuleV(s, vv.x - 1.f, vv.y, vv.h);
					NkPlanIcon(dl, "cube", NkRect{vv.x + 12.f, vv.y + 14.f, 16.f, 16.f}, p.subtle);
					NkPlanText(dl, kLeg, vv.x + 34.f, vv.y + 14.f, "Volume · coupe à 1,20 m · glisse pour tourner", p.subtle, 0, vv.w - 48.f);
				}
				// le rail des échelles, de la ville à la pièce
				{
					dl.AddRectFilled(rr, p.panneau);
					NkPlanRuleV(s, rr.x + rr.w - 1.f, rr.y, rr.h);
					NkPlanText(dl, kLeg, rr.x + rr.w * 0.5f, rr.y + 10.f, "Échelle", p.subtle, 1);
					static const char *const kN[] = {"Ville", "Quartier", "Parcelle", "Bâtiment", "Niveau", "Pièce"};
					static const char *const kI[] = {"ville", "quartier", "parcelle", "maison", "niveaux", "pieceSeule"};
					float32 y = rr.y + 34.f;
					for (int k = 0; k < 6; ++k) {
						if (k) {
							dl.AddRectFilled(NkRect{rr.x + rr.w * 0.5f - 0.75f, y, 1.5f, 6.f}, p.edge);
							y += 8.f;
						}
						const NkRect r{rr.x + 6.f, y, 60.f, 54.f};
						const bool dispo = (k == 2 && e.doc.hasTerrain) || k == 3 || k == 4;
						const bool active = (k == 2 && e.mass) || (k == 4 && !e.mass);
						bool hov = false;
						const NkString id = NkString::Format("dispo.echelle.%d", static_cast<int>(k));
						if (NkPlanZone(s, id.CStr(), r, &hov) && dispo) {
							e.mass = k == 2;
							if (k == 3)
								e.level = 0;
						}
						if (active)
							dl.AddRectFilled(r, p.softAccent, 8.f);
						else if (hov && dispo)
							dl.AddRectFilled(r, p.softNeutral, 8.f);
						const NkColor col = active ? p.accentText : (dispo ? p.subtle : p.inactive);
						NkPlanIcon(dl, kI[k], NkRect{r.x + 20.f, r.y + 8.f, 20.f, 20.f}, col);
						NkPlanText(dl, kLeg, r.x + 30.f, r.y + 32.f, kN[k], active ? p.text : col, 1);
						if (hov && !dispo)
							NkPlanBulle(s, r.x + r.w + 6.f, r.y + 12.f, k < 2 ? "À venir : le quartier et la ville (étape 6)" : "À venir : une pièce seule, en grand");
						y += 54.f;
					}
				}
				// la barre d'outils : le fil, les outils, annuler, les vues
				{
					dl.AddRectFilled(rb, p.panneau);
					NkPlanRuleH(s, rb.x, rb.y + rb.h - 1.f, rb.w);
					float32 x = rb.x + 12.f;
					NkPlanIcon(dl, "maison", NkRect{x, rb.y + 14.f, 16.f, 16.f}, p.subtle);
					x += 22.f;
					const NkString bldg = (e.building >= 0 && static_cast<nk_size>(e.building) < d.view.buildings.Size()) ? d.view.buildings[static_cast<nk_size>(e.building)] : NkString("");
					x += NkPlanText(dl, kSmallM, x, rb.y + 13.f, bldg.CStr(), p.subtle) + 6.f;
					NkPlanIcon(dl, "chevron", NkRect{x, rb.y + 14.f, 16.f, 16.f}, p.subtle);
					x += 22.f;
					const plan::NkPlanLevel *n = NkPlanAppLevel(e);
					(void)NkPlanText(dl, kSmallF, x, rb.y + 13.f, e.mass ? "Plan de masse" : (n ? n->name.CStr() : ""), p.text);
					struct O {
							NkPlanAppTool o;
							const char *ic, *target;
					};
					const O L[] = {{NkPlanAppTool::NK_PlanAppTool_Selection, "fleche", "dispo.outil.selection"},
								   {NkPlanAppTool::NK_PlanAppTool_Room, "piece", "dispo.outil.piece"},
								   {NkPlanAppTool::NK_PlanAppTool_Door, "porte", "dispo.outil.porte"},
								   {NkPlanAppTool::NK_PlanAppTool_Window, "fenetre", "dispo.outil.fenetre"},
								   {NkPlanAppTool::NK_PlanAppTool_Eraser, "gomme", "dispo.outil.gomme"}};
					const float32 wg = 5.f * 34.f + 4.f;
					const NkRect g{rb.x + (rb.w - wg) * 0.5f - 60.f, rb.y + 7.f, wg, 30.f};
					dl.AddRectFilled(g, p.input, 8.f);
					dl.AddRect(g, p.edge, 1.f, 8.f);
					for (int k = 0; k < 5; ++k)
						if (NkPlanButtonIcon(s, L[k].target, NkRect{g.x + 2.f + 34.f * static_cast<float32>(k), g.y + 1.f, 32.f, 28.f}, L[k].ic, e.tool == L[k].o, 16.f))
							e.tool = L[k].o;
					const NkRect ga{g.x + g.w + 8.f, g.y, 36.f, 30.f};
					dl.AddRectFilled(ga, p.input, 8.f);
					dl.AddRect(ga, p.edge, 1.f, 8.f);
					if (NkPlanButtonIcon(s, "dispo.annuler", NkRect{ga.x + 2.f, ga.y + 1.f, 32.f, 28.f}, "annuler", false, 16.f) && !e.annulations.Empty())
						(void)NkPlanAppCancel(e);
					static const char *const kV[] = {"Plan", "Plan + volume", "Volume"};
					static const char *const kVi[] = {"plan", "plan", "cube"};
					float32 wv = 4.f;
					for (int k = 0; k < 3; ++k)
						wv += 16.f + 6.f + NkPlanTextWidth(kSmallM, kV[k]) + 20.f + 2.f;
					const NkRect sv{rb.x + rb.w - 12.f - wv, rb.y + 6.f, wv, 32.f};
					dl.AddRectFilled(sv, p.input, 8.f);
					dl.AddRect(sv, p.edge, 1.f, 8.f);
					float32 vx = sv.x + 2.f;
					for (int k = 0; k < 3; ++k) {
						const float32 w = 16.f + 6.f + NkPlanTextWidth(kSmallM, kV[k]) + 20.f;
						const NkRect r{vx, sv.y + 2.f, w, 28.f};
						const NkString id = NkString::Format("dispo.vues.%d", static_cast<int>(k));
						if (NkPlanZone(s, id.CStr(), r))
							d.views = k;
						if (d.views == k) {
							dl.AddRectFilled(r, p.eleve, 6.f);
							dl.AddRect(r, p.edge, 1.f, 6.f);
						}
						const NkColor col = d.views == k ? p.text : p.subtle;
						NkPlanIcon(dl, kVi[k], NkRect{r.x + 10.f, r.y + 6.f, 16.f, 16.f}, col);
						NkPlanText(dl, kSmallM, r.x + 32.f, r.y + 5.f, kV[k], col);
						vx += w + 2.f;
					}
				}
				// la barre de commande
				dl.AddRectFilled(command, p.panneau);
				NkPlanRuleH(s, command.x, command.y, command.w);
				AiBar(s, bar, card, d, e);
				DrawRules(s, rd, d, e);
				DrawStatusBar(s, state, d, e, c);
			}
		} // namespace

		void NkPlanAppDrawLayout(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c,
										  NkPlanAppDispoIntention &output) {
			(void)output;
			if (!c.e)
				return;
			NkPlanAppState &e = *c.e;
			NkPlanAppBuildView(e, d.view);
			FollowTrace(d, e);
			if (d.chosen >= static_cast<nk_int32>(d.view.rooms.Size()))
				d.chosen = -1;
			// B est en clair (sa maquette), les autres en sombre neutre
			const bool b = d.layout == NkPlanAppLayout::NK_PlanAppLayout_B;
			const NkPlanPalette pal = b ? NkPlanLightPalette() : NkPlanDarkPalette();
			NkPlanBase s;
			s.ui = &ui;
			s.p = &pal;
			s.setTarget = c.setTarget;
			s.u = c.u;
			nkgui::NkGuiDrawList &dl = ui.DL();
			dl.PushClipRect(zone);
			dl.AddRectFilled(zone, pal.page);
			if (b || d.layout == NkPlanAppLayout::NK_PlanAppLayout_C) {
				if (b)
					DrawB(s, zone, d, c);
				else
					DrawC(s, zone, d, c);
				dl.PopClipRect();
				return;
			}
			const bool rules = d.layout == NkPlanAppLayout::NK_PlanAppLayout_AR;
			const float32 left = 232.f, right = rules ? 336.f : 320.f, state = c.foot ? 0.f : 28.f;
			const NkRect rg{zone.x, zone.y, left, zone.h - state};
			const NkRect rd{zone.x + zone.w - right, zone.y, right, zone.h - state};
			const NkRect rt{zone.x + left, zone.y, zone.w - left - right, zone.h - state};
			const NkRect rb{zone.x, zone.y + zone.h - state, zone.w, state};
			// la toile d'abord (le plan), puis les colonnes : leurs zones passent au-dessus pour la souris
			dl.PushClipRect(rt);
			DrawCanvas(s, rt, d, c);
			dl.PopClipRect();
			DrawLeft(s, rg, d, e, !rules);
			if (rules)
				DrawRules(s, rd, d, e);
			else
				DrawInspector(s, rd, d, e);
			DrawStatusBar(s, rb, d, e, c);
			dl.PopClipRect();
		}

	} // namespace planapp
} // namespace nkentseu
