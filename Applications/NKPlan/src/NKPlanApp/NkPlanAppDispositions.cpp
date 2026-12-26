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
			const char *const kNoms[] = {"Origine (l'écran d'avant)", "A · Atelier", "A avec les règles", "B · Pas à pas", "C · Plan, volume et règles"};
			const char *const kCles[] = {"origine", "a", "ar", "b", "c"};
			constexpr nk_size kNbDispositions = static_cast<nk_size>(NkPlanAppDisposition::NK_PlanAppDisposition_Nombre);

			bool Egal(const char *a, const char *b) {
				if (!a || !b)
					return false;
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			/// La contre-épreuve des dispositions (NK_PLAN_DISPO_MUTATION), lue une fois.
			bool Mutation(const char *nom) {
				static const NkString m = []() {
					const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
					return v ? NkString(v) : NkString();
				}();
				return m == nom;
			}
		} // namespace

		const char *NkPlanAppDispositionNom(NkPlanAppDisposition d) noexcept {
			const nk_size k = static_cast<nk_size>(d);
			return k < kNbDispositions ? kNoms[k] : kNoms[0];
		}

		const char *NkPlanAppDispositionCle(NkPlanAppDisposition d) noexcept {
			const nk_size k = static_cast<nk_size>(d);
			return k < kNbDispositions ? kCles[k] : kCles[0];
		}

		bool NkPlanAppDispositionDepuisCle(const char *cle, NkPlanAppDisposition &d) noexcept {
			for (nk_size k = 0; k < kNbDispositions; ++k)
				if (Egal(cle, kCles[k])) {
					d = static_cast<NkPlanAppDisposition>(k);
					return true;
				}
			return false;
		}

		bool NkPlanAppDispositionPrete(NkPlanAppDisposition d) noexcept {
			return static_cast<nk_size>(d) < kNbDispositions; // toutes dessinées (avant : Origine, A et AR seulement)
			// return d == NkPlanAppDisposition::NK_PlanAppDisposition_Origine || d == NkPlanAppDisposition::NK_PlanAppDisposition_A ||
			//	   d == NkPlanAppDisposition::NK_PlanAppDisposition_AR;
		}

		NkString NkPlanAppReglagesChemin() {
			// les bancs écrivent leurs réglages à part (jamais dans ceux de l'utilisateur)
			const char *banc = env::GetEnvVar("NK_PLAN_REGLAGES");
			if (banc && *banc)
				return NkString(banc);
#if defined(_WIN32)
			const char *maison = env::GetEnvVar("USERPROFILE");
#else
			const char *maison = env::GetEnvVar("HOME");
#endif
			if (maison && *maison)
				return NkString(maison) + "/.nkplan_reglages.cfg";
			return NkString(".nkplan_reglages.cfg");
		}

		bool NkPlanAppDispositionLire(NkPlanAppDisposition &d) {
			const NkVector<nk_uint8> o = NkFile::ReadAllBytes(NkPlanAppReglagesChemin().CStr());
			if (o.Empty())
				return false;
			// « disposition=<clé> » sur une ligne
			const char *cle = "disposition=";
			for (nk_size i = 0; i < o.Size(); ++i) {
				if (i > 0 && o[i - 1] != '\n')
					continue;
				nk_size k = 0;
				while (cle[k] && i + k < o.Size() && static_cast<char>(o[i + k]) == cle[k])
					++k;
				if (cle[k])
					continue;
				char v[16] = {};
				nk_size j = 0;
				for (nk_size p = i + k; p < o.Size() && j + 1 < sizeof(v); ++p) {
					const char c = static_cast<char>(o[p]);
					if (c == '\n' || c == '\r' || c == ' ')
						break;
					v[j++] = c;
				}
				return NkPlanAppDispositionDepuisCle(v, d);
			}
			return false;
		}

		bool NkPlanAppDispositionEcrire(NkPlanAppDisposition d) {
			if (Mutation("reglage_oublie"))
				return true; // contre-épreuve : le choix n'est pas gardé
			return NkFile::WriteAllText(NkPlanAppReglagesChemin().CStr(), (NkString("disposition=") + NkPlanAppDispositionCle(d) + "\n").CStr());
		}

		// ── LA COUCHE DE DONNÉES ─────────────────────────────────────────────────────────────────────────────────
		bool NkPlanAppTypeExterieur(const NkString &type) noexcept {
			return type.Contains("terrasse") || type.Contains("loggia") || type.Contains("balcon") || type.Contains("jardin") ||
				   type.Contains("cour") || type.Contains("exterieur");
		}

		namespace {
			/// La règle dont la phrase d'écart finit par « (cle) », et son premier écart.
			void RegleSurface(const plan::NkPlanDocument &doc, const NkVector<plan::NkPlanDeviation> &E, const char *cle, const char *texte, bool metres,
							  NkVector<NkPlanAppVueRegle> &sortie) {
				NkPlanAppVueRegle r;
				nk_int64 v = 0;
				if (!plan::NkPlanRule(doc, cle, v)) {
					r.texte = NkString(texte) + " ...";
					r.mesure = NkString("pas vérifiée : la valeur « ") + cle + " » n'est pas écrite dans le plan";
					r.etat = NkPlanAppEtatRegle::NK_PlanAppEtatRegle_NonVerifiee;
					sortie.PushBack(r);
					return;
				}
				const nk_int64 parUnite = plan::NK_PLAN_QUARTERS_PER_M2 / plan::NK_PLAN_UNITS_PER_METER;
				r.texte = NkString(texte) + " " + (metres ? NkPlanAppMetres(v) + " m de large" : plan::NkPlanQuartersFr(v * parUnite) + " m²");
				const NkString fin = NkString("(") + cle + ")";
				nk_int32 n = 0;
				for (nk_size i = 0; i < E.Size(); ++i)
					if (E[i].sentence.Contains(fin.CStr())) {
						if (n == 0)
							r.mesure = E[i].sentence;
						++n;
					}
				r.etat = n ? NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur : NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Ok;
				if (!n)
					r.mesure = "tenue partout";
				else if (n > 1)
					r.mesure += NkString::Format(" (et %d autres)", static_cast<int>(n - 1));
				sortie.PushBack(r);
			}

			void RegleMot(const NkVector<plan::NkPlanDeviation> &E, const char *motCle, const char *texte, NkVector<NkPlanAppVueRegle> &sortie) {
				NkPlanAppVueRegle r;
				r.texte = texte;
				r.mesure = "tenue partout";
				for (nk_size i = 0; i < E.Size(); ++i)
					if (E[i].sentence.Contains(motCle)) {
						r.etat = NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur;
						r.mesure = E[i].sentence;
						break;
					}
				sortie.PushBack(r);
			}
		} // namespace

		/// Les règles du cœur, en mots, pour un document (servent aussi à l'aperçu d'un changement).
		void NkPlanAppReglesEnMots(const plan::NkPlanDocument &doc, NkVector<NkPlanAppVueRegle> &sortie, nk_int32 &tenues, nk_int32 &verifiees) {
			sortie.Clear();
			NkVector<plan::NkPlanDeviation> E;
			NkString resume;
			(void)plan::NkPlanCheckRooms(doc, E, resume);
			RegleMot(E, "se recouvrent", "Deux pièces ne se recouvrent pas", sortie);
			RegleMot(E, "un trou de", "Pas de trou entre les pièces", sortie);
			RegleSurface(doc, E, "chambre_min", "Chaque chambre fait au moins", false, sortie);
			RegleSurface(doc, E, "douche_min", "Chaque salle d'eau fait au moins", false, sortie);
			RegleSurface(doc, E, "wc_min", "Chaque WC fait au moins", false, sortie);
			RegleSurface(doc, E, "couloir", "Chaque passage fait au moins", true, sortie);
			tenues = verifiees = 0;
			for (nk_size i = 0; i < sortie.Size(); ++i) {
				if (sortie[i].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_NonVerifiee)
					continue;
				++verifiees;
				if (sortie[i].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Ok)
					++tenues;
			}
		}

		void NkPlanAppConstruireVue(const NkPlanAppEtat &e, NkPlanAppVue &v) {
			const nk_int32 cle = e.revision * 1000 + e.batiment * 50 + e.niveau * 2 + (e.masse ? 1 : 0);
			if (v.revision == cle)
				return;
			if (Mutation("vue_figee") && v.revision >= 0)
				return; // contre-épreuve : la vue ne suit plus le document
			v = NkPlanAppVue();
			v.revision = cle;
			const plan::NkPlanDocument &d = e.doc;
			v.titre = d.title.Empty() ? NkString("Plan sans titre") : d.title;
			for (nk_size b = 0; b < d.buildings.Size(); ++b)
				v.batiments.PushBack(d.buildings[b].name);
			if (d.hasTerrain)
				v.terrain = NkPlanAppMetres(d.terrain.width) + " × " + NkPlanAppMetres(d.terrain.depth) + " m";
			if (e.batiment >= 0 && static_cast<nk_size>(e.batiment) < d.buildings.Size()) {
				const plan::NkPlanBuilding &bt = d.buildings[static_cast<nk_size>(e.batiment)];
				for (nk_size n = 0; n < bt.levels.Size(); ++n) {
					NkPlanAppVueNiveau nv;
					nv.nom = bt.levels[n].name;
					nv.z = bt.levels[n].z;
					nv.batiment = e.batiment;
					nv.niveau = static_cast<nk_int32>(n);
					nv.pieces = static_cast<nk_int32>(bt.levels[n].rooms.Size());
					// du plus haut au plus bas (insertion)
					nk_size k = v.niveaux.Size();
					v.niveaux.PushBack(nv);
					while (k > 0 && v.niveaux[k - 1].z < nv.z) {
						v.niveaux[k] = v.niveaux[k - 1];
						--k;
					}
					v.niveaux[k] = nv;
				}
			}
			if (const plan::NkPlanLevel *n = NkPlanAppNiveau(e)) {
				NkVector<nk_int64> S;
				plan::NkPlanSurfaces(d, *n, S);
				for (nk_size i = 0; i < n->rooms.Size(); ++i) {
					const plan::NkPlanRoom &q = n->rooms[i];
					NkPlanAppVuePiece p;
					p.nom = q.name.Empty() ? q.id : q.name;
					p.type = q.type;
					p.quarts = i < S.Size() ? S[i] : 0;
					p.rang = static_cast<nk_int32>(i);
					p.exterieur = NkPlanAppTypeExterieur(q.type);
					if (!q.rects.Empty()) {
						p.largeur = q.rects[0].x1 - q.rects[0].x0;
						p.profondeur = q.rects[0].y1 - q.rects[0].y0;
					}
					if (!p.exterieur)
						v.totalQuarts += p.quarts;
					v.pieces.PushBack(p);
				}
			}
			NkPlanAppReglesEnMots(d, v.regles, v.reglesTenues, v.reglesVerifiees);
		}

		// ── LES PORTES NEUVES ────────────────────────────────────────────────────────────────────────────────────
		namespace {
			plan::NkPlanLevel *NiveauMontreEcrit(NkPlanAppEtat &e) {
				if (e.masse || e.batiment < 0 || static_cast<nk_size>(e.batiment) >= e.doc.buildings.Size())
					return nullptr;
				plan::NkPlanBuilding &b = e.doc.buildings[static_cast<nk_size>(e.batiment)];
				if (e.niveau < 0 || static_cast<nk_size>(e.niveau) >= b.levels.Size())
					return nullptr;
				return &b.levels[static_cast<nk_size>(e.niveau)];
			}
			/// Le document tel qu'il est, juste avant un changement accepté (le même patron que NkPlanAppEtat.cpp).
			void Memoriser(NkPlanAppEtat &e) {
				if (e.annulations.Size() >= NK_PLAN_APP_ANNULATIONS_MAX)
					e.annulations.Erase(e.annulations.Begin());
				e.annulations.PushBack(e.doc);
			}
		} // namespace

		bool NkPlanAppNommerPiece(NkPlanAppEtat &e, nk_size rang, const char *type, const char *nom) {
			if (Mutation("nommer_debranche"))
				return false;
			plan::NkPlanLevel *n = NiveauMontreEcrit(e);
			if (!n || rang >= n->rooms.Size() || !type || !nom || !*nom)
				return false;
			plan::NkPlanRoom &q = n->rooms[rang];
			if (q.type == type && q.name == nom)
				return false;
			Memoriser(e);
			n = NiveauMontreEcrit(e);
			n->rooms[rang].type = type;
			n->rooms[rang].name = nom;
			e.modifie = true;
			NkPlanAppReconstruire(e);
			e.message = NkString("« ") + nom + " » (" + type + ").";
			return true;
		}

		bool NkPlanAppCoterPiece(NkPlanAppEtat &e, nk_size rang, bool largeur, nk_int64 voulue) {
			const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
			if (!n || rang >= n->rooms.Size() || n->rooms[rang].rects.Empty())
				return false;
			const plan::NkPlanRect r = n->rooms[rang].rects[0];
			const nk_int64 avant = largeur ? r.x1 - r.x0 : r.y1 - r.y0;
			// au pas des murs (5 cm), comme la souris
			const nk_int64 pas = NK_PLAN_APP_PAS_MUR;
			voulue = ((voulue + pas / 2) / pas) * pas;
			if (voulue == avant)
				return false;
			NkPlanAppMur m;
			const bool trouve = largeur ? NkPlanAppEtendreMur(*n, plan::NkPlanOrientation::NK_PlanOrientation_V, r.x1, r.y0, r.y1, m)
										: NkPlanAppEtendreMur(*n, plan::NkPlanOrientation::NK_PlanOrientation_H, r.y1, r.x0, r.x1, m);
			if (!trouve) {
				e.message = "Refusé : le mur à glisser n'a pas été trouvé.";
				return false;
			}
			return NkPlanAppDeplacerMur(e, m, Mutation("cote_ignoree") ? 0 : voulue - avant);
		}

		// ── LE DESSIN ──────────────────────────────────────────────────────────────────────────────────────────
		namespace {
			constexpr NkPlanTypo kLeg = NkPlanTypo::NK_PlanTypo_Legende;
			constexpr NkPlanTypo kPetit = NkPlanTypo::NK_PlanTypo_Petit;
			constexpr NkPlanTypo kPetitM = NkPlanTypo::NK_PlanTypo_PetitMoyen;
			constexpr NkPlanTypo kPetitF = NkPlanTypo::NK_PlanTypo_PetitFort;
			constexpr NkPlanTypo kCorps = NkPlanTypo::NK_PlanTypo_Corps;
			constexpr NkPlanTypo kLib = NkPlanTypo::NK_PlanTypo_Libelle;
			constexpr NkPlanTypo kSous = NkPlanTypo::NK_PlanTypo_SousTitre;
			constexpr NkPlanTypo kTitre = NkPlanTypo::NK_PlanTypo_Titre;
			constexpr NkPlanTypo kChiffre = NkPlanTypo::NK_PlanTypo_Chiffre;

			struct NkPlanTypePiece {
					const char *type;
					const char *libelle;
			};
			const NkPlanTypePiece kTypes[] = {{"chambre", "Chambre"}, {"bureau", "Bureau"},		  {"cuisine", "Cuisine"},
											  {"eau", "Salle d'eau"}, {"rangement", "Rangement"}, {"autre", "Autre"}};
			constexpr nk_int32 kNbTypes = 6;

			/// La teinte d'une pièce dans les listes (la même famille que les sols du plan).
			NkColor TeinteType(const NkString &t) {
				if (t.Contains("chambre"))
					return NkColor{141, 184, 234, 255};
				if (t.Contains("sejour") || t.Contains("salon") || t.Contains("cuisine") || t.Contains("repas"))
					return NkColor{232, 201, 154, 255};
				if (t.Contains("circ") || t.Contains("escalier") || t.Contains("couloir") || t.Contains("hall") || t.Contains("entree"))
					return NkColor{184, 182, 200, 255};
				if (NkPlanAppTypeExterieur(t))
					return NkColor{156, 201, 138, 255};
				if (t.Contains("bureau"))
					return NkColor{196, 168, 234, 255};
				return NkColor{189, 184, 174, 255};
			}

			const char *LibelleType(const NkString &t) {
				for (nk_int32 k = 0; k < kNbTypes; ++k)
					if (t == kTypes[k].type)
						return kTypes[k].libelle;
				return nullptr;
			}

			/// Un texte en lignes dans la largeur w (au plus maxLignes) ; rend la hauteur prise.
			float32 Paragraphe(nkgui::NkGuiDrawList &dl, NkPlanTypo t, float32 x, float32 y, float32 w, const char *texte, const NkColor &c,
							   nk_int32 maxLignes = 4) {
				char ligne[256];
				nk_size n = 0;
				nk_int32 lignes = 0;
				const float32 h = NkPlanInterligne(t);
				const char *p = texte;
				while (p && *p && lignes < maxLignes) {
					// le prochain mot
					const char *m = p;
					while (*m == ' ')
						++m;
					const char *f = m;
					while (*f && *f != ' ')
						++f;
					char essai[256];
					nk_size k = 0;
					for (; k < n && k + 1 < sizeof(essai); ++k)
						essai[k] = ligne[k];
					if (n > 0 && k + 1 < sizeof(essai))
						essai[k++] = ' ';
					for (const char *q = m; q < f && k + 1 < sizeof(essai); ++q)
						essai[k++] = *q;
					essai[k] = '\0';
					if (n > 0 && NkPlanTexteLargeur(t, essai) > w) {
						ligne[n] = '\0';
						NkPlanTexte(dl, t, x, y + h * static_cast<float32>(lignes), ligne, c, 0, w);
						++lignes;
						n = 0;
						continue; // le même mot ouvre la ligne suivante
					}
					for (nk_size q = 0; q < k && q + 1 < sizeof(ligne); ++q)
						ligne[q] = essai[q];
					n = k < sizeof(ligne) - 1 ? k : sizeof(ligne) - 1;
					p = f;
				}
				if (n > 0 && lignes < maxLignes) {
					ligne[n] = '\0';
					NkPlanTexte(dl, t, x, y + h * static_cast<float32>(lignes), ligne, c, 0, w);
					++lignes;
				}
				return h * static_cast<float32>(lignes);
			}

			/// Une ligne de liste : icône (ou pastille de teinte), texte, valeur à droite ; vrai au clic.
			bool Ligne(NkPlanSocle &s, const char *id, const NkRect &r, const char *icone, const NkColor *teinte, const char *texte, const char *val,
					   bool actif, bool fort = false) {
				const NkPlanPalette &p = *s.p;
				bool hov = false;
				const bool clic = NkPlanZone(s, id, r, &hov);
				nkgui::NkGuiDrawList &dl = s.DL();
				if (actif)
					dl.AddRectFilled(r, p.accentDoux, NkPlanRayon::Md);
				else if (hov)
					dl.AddRectFilled(r, p.neutreDoux, NkPlanRayon::Md);
				float32 x = r.x + NkPlanEspace::E2;
				if (icone) {
					NkPlanIcone(dl, icone, NkRect{x, r.y + (r.h - 16.f) * 0.5f, 16.f, 16.f}, actif ? p.accentTexte : p.discret);
					x += 16.f + NkPlanEspace::E2;
				} else if (teinte) {
					dl.AddRectFilled(NkRect{x, r.y + (r.h - 10.f) * 0.5f, 10.f, 10.f}, *teinte, 3.f);
					x += 10.f + NkPlanEspace::E2;
				}
				const float32 wv = val ? NkPlanTexteLargeur(kLeg, val) : 0.f;
				NkPlanTexte(dl, kPetitM, x, r.y + (r.h - 18.f) * 0.5f, texte, (actif || fort) ? p.texte : p.discret, 0, r.x + r.w - x - wv - NkPlanEspace::E3);
				if (val)
					NkPlanTexte(dl, kLeg, r.x + r.w - NkPlanEspace::E2, r.y + (r.h - 16.f) * 0.5f, val, p.inactif, 2);
				return clic;
			}

			/// Une tuile chiffrée : étiquette, chiffre (et son unité), une ligne dessous.
			void Tuile(NkPlanSocle &s, const NkRect &r, const char *etiquette, const char *chiffre, const char *unite, const char *dessous,
					   const NkColor *couleurChiffre = nullptr, const NkColor *couleurDessous = nullptr) {
				const NkPlanPalette &p = *s.p;
				NkPlanCarte(s, r);
				nkgui::NkGuiDrawList &dl = s.DL();
				NkPlanTexte(dl, kLeg, r.x + NkPlanEspace::E4, r.y + NkPlanEspace::E3, etiquette, p.discret, 0, r.w - 32.f);
				const float32 w = NkPlanTexte(dl, kChiffre, r.x + NkPlanEspace::E4, r.y + NkPlanEspace::E3 + 18.f, chiffre, couleurChiffre ? *couleurChiffre : p.texte);
				if (unite)
					NkPlanTexte(dl, kLeg, r.x + NkPlanEspace::E4 + w + 3.f, r.y + NkPlanEspace::E3 + 30.f, unite, p.discret);
				if (dessous)
					NkPlanTexte(dl, kLeg, r.x + NkPlanEspace::E4, r.y + NkPlanEspace::E3 + 52.f, dessous, couleurDessous ? *couleurDessous : p.discret, 0, r.w - 32.f);
			}

			/// Les couleurs du champ de saisie de NKGui prises au socle (le temps d'un appel ; l'appelant remet le thème).
			void ThemeSaisie(nkgui::NkGuiContext &ui, const NkPlanPalette &p) {
				ui.theme.text = p.texte;
				ui.theme.textMuted = p.discret;
				ui.theme.border = p.bord;
				ui.theme.bgPrimary = p.saisie;
				ui.theme.track = p.saisie;
				ui.theme.panel = p.saisie;
				ui.theme.card = p.saisie;
				ui.theme.button = p.saisie;
				ui.theme.buttonHover = p.saisie;
				ui.theme.buttonActive = p.saisie;
				ui.theme.selection = p.accentDoux;
				ui.theme.accent = p.accent;
			}

			/// Un champ de saisie (InputText de NKGui) posé en (r) ; vrai à Entrée.
			bool Champ(NkPlanSocle &s, const char *id, const NkRect &r, char *buf, nk_int32 taille, const char *unite, bool focus) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiContext &ui = *s.ui;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.saisie, NkPlanRayon::Md);
				dl.AddRect(r, focus ? p.accent : p.bord, focus ? 1.5f : 1.f, NkPlanRayon::Md);
				const nkgui::NkGuiLayout garde = ui.layout;
				const nkgui::NkGuiTheme gardeTheme = ui.theme;
				ThemeSaisie(ui, p);
				ui.layout.region = NkRect{r.x + 2.f, r.y + 2.f, r.w - 30.f, r.h - 4.f};
				ui.layout.cursor = NkVec2{r.x + 2.f, r.y + 2.f};
				ui.layout.lineStartX = r.x + 2.f;
				ui.layout.curLineH = 0.f;
				const bool entree = nkgui::InputText(ui, id, buf, taille);
				s.Cible(id, r);
				ui.layout = garde;
				ui.theme = gardeTheme;
				if (unite)
					NkPlanTexte(dl, kLeg, r.x + r.w - NkPlanEspace::E3, r.y + (r.h - 16.f) * 0.5f, unite, p.discret, 2);
				return entree;
			}

			/// « 4,50 » ou « 4.5 » en unités (0,1 mm) ; faux si ce n'est pas un nombre.
			bool LireMetres(const char *t, nk_int64 &u) {
				double v = 0.0, f = 0.0;
				bool chiffre = false, virgule = false;
				for (const char *p = t; p && *p; ++p) {
					if (*p >= '0' && *p <= '9') {
						chiffre = true;
						if (virgule) {
							f *= 0.1;
							v += static_cast<double>(*p - '0') * f;
						} else {
							v = v * 10.0 + static_cast<double>(*p - '0');
						}
					} else if ((*p == ',' || *p == '.') && !virgule) {
						virgule = true;
						f = 1.0;
					} else if (*p != ' ') {
						return false;
					}
				}
				if (!chiffre)
					return false;
				u = static_cast<nk_int64>(v * 10000.0 + 0.5);
				return true;
			}

			void Copier(char *dst, nk_size taille, const char *src) {
				nk_size i = 0;
				for (; src && src[i] && i + 1 < taille; ++i)
					dst[i] = src[i];
				dst[i] = '\0';
			}

			// (les fonctions de la partie IA, écrites plus bas, servent aussi à la toile de A)
			NkRect CarteIA(const NkRect &barre, bool dessus, const NkPlanAppDispoEtat &d);
			void ApercuIA(NkPlanSocle &s, const NkPlanAppEtat &e, const NkPlanAppDispoEtat &d);
			void BarreIA(NkPlanSocle &s, const NkRect &r, const NkRect &carte, NkPlanAppDispoEtat &d, NkPlanAppEtat &e);

			// ── la toile du plan, commune à A et à A avec les règles ─────────────────────────────────────────────
			struct NkPlanToile {
					NkRect fil{}, segment{}, outils{}, vignette{}, zoom{};
			};

			const char *NomOutil(NkPlanAppOutil o) {
				switch (o) {
					case NkPlanAppOutil::NK_PlanAppOutil_Porte:
						return "Porte";
					case NkPlanAppOutil::NK_PlanAppOutil_Fenetre:
						return "Fenêtre";
					case NkPlanAppOutil::NK_PlanAppOutil_Gomme:
						return "Gomme";
					case NkPlanAppOutil::NK_PlanAppOutil_Piece:
						return "Pièce";
					default:
						return "Sélection";
				}
			}

			/// Le nord et l'échelle graphique de 5 m, d'après le cadrage de la dernière image.
			void NordEchelle(NkPlanSocle &s, const NkRect &toile, const NkPlanAppEtat &e, bool papierClair) {
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkColor trait = papierClair ? NkColor{61, 65, 72, 255} : NkColor{198, 202, 208, 255};
				const NkColor doux = papierClair ? NkColor{138, 143, 151, 255} : NkColor{111, 117, 126, 255};
				const NkColor fond = papierClair ? NkColor{251, 250, 247, 255} : NkColor{24, 25, 28, 255};
				const NkVec2 n{toile.x + toile.w - 40.f, toile.y + 112.f};
				dl.AddCircle(n, 16.f, doux, 1.f);
				dl.AddTriangleFilled(NkVec2{n.x, n.y - 12.f}, NkVec2{n.x + 5.f, n.y + 6.f}, NkVec2{n.x, n.y + 2.f}, trait);
				dl.AddTriangleFilled(NkVec2{n.x, n.y - 12.f}, NkVec2{n.x, n.y + 2.f}, NkVec2{n.x - 5.f, n.y + 6.f}, trait);
				NkPlanTexte(dl, kLeg, n.x, n.y - 38.f, "N", trait, 1);
				if (!e.cadrage.valide || e.cadrage.s <= 0.0)
					return;
				const float32 m = static_cast<float32>(e.cadrage.s * 20000.0); // un mètre à l'écran
				if (m < 2.f || m > 200.f)
					return;
				const float32 x0 = toile.x + 76.f, y0 = toile.y + toile.h - 44.f;
				for (int i = 0; i < 5; ++i) {
					const NkRect c{x0 + m * static_cast<float32>(i), y0, m, 5.f};
					dl.AddRectFilled(c, (i % 2) ? fond : trait);
					dl.AddRect(c, trait, 1.f);
				}
				NkPlanTexte(dl, kLeg, x0, y0 + 9.f, "0", doux);
				NkPlanTexte(dl, kLeg, x0 + 5.f * m, y0 + 9.f, "5 m", doux, 1);
			}

			NkPlanToile PlacerToile(const NkRect &t, const NkPlanAppDispoEtat &d) {
				NkPlanToile o;
				o.fil = NkRect{t.x + 12.f, t.y + 12.f, 300.f, 38.f};
				o.segment = NkRect{t.x + t.w - 12.f - 444.f, t.y + 12.f, 444.f, 38.f};
				o.outils = NkRect{t.x + 12.f, t.y + 64.f, 48.f, 5.f * 40.f + 9.f + 12.f};
				o.vignette = d.echelleVolume ? NkRect{t.x + t.w - 12.f - 248.f, t.y + t.h - 56.f - 172.f, 248.f, 172.f} : NkRect{0.f, 0.f, 0.f, 0.f};
				o.zoom = NkRect{t.x + t.w - 12.f - 186.f, t.y + t.h - 12.f - 38.f, 186.f, 38.f};
				return o;
			}

			bool Dans(const NkRect &r, const NkVec2 &m) {
				return r.w > 0.f && m.x >= r.x && m.x < r.x + r.w && m.y >= r.y && m.y < r.y + r.h;
			}

			void DessinerToile(NkPlanSocle &s, const NkRect &t, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c) {
				NkPlanAppEtat &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				const NkPlanToile o = PlacerToile(t, d);
				// 1. le plan, sous les cartes flottantes : un appui ou une molette SUR une carte n'atteint pas le plan
				NkPlanAppTeintes teintes;
				teintes.fond = p.page;
				teintes.panneau = p.panneau;
				teintes.texte = p.texte;
				teintes.texteDoux = p.discret;
				teintes.accent = p.accent;
				teintes.sansTete = true;
				teintes.sansPied = true;
				teintes.grille = !Mutation("grille_absente");
				const NkVec2 m = ui.input.mousePos;
				// la barre IA en bas de la toile, sa carte au-dessus (moins large que la vignette du volume)
				const NkRect barre{t.x + 72.f, t.y + t.h - 12.f - 44.f, t.w - 72.f - 12.f - 186.f - 12.f, 44.f};
				const NkRect carte = CarteIA(NkRect{barre.x, barre.y, d.echelleVolume ? t.w - 72.f - 272.f - 12.f : barre.w, barre.h}, true, d);
				const bool surCarte = Dans(o.fil, m) || Dans(o.segment, m) || Dans(o.outils, m) || Dans(o.vignette, m) || Dans(o.zoom, m) || Dans(barre, m) ||
									  Dans(carte, m);
				// le niveau se cadre entre le fil d'Ariane, le rail des outils et la barre IA (ses cotes restent visibles)
				if (!Mutation("plan_sous_cartes")) {
					teintes.retraitHaut = o.fil.y + o.fil.h - t.y;
					teintes.retraitGauche = o.outils.x + o.outils.w - t.x;
					teintes.retraitBas = t.y + t.h - barre.y;
				}
				const bool clic0 = ui.input.mouseClicked[0];
				const float32 molette = ui.input.wheel;
				if (surCarte && !Mutation("cartes_transparentes")) {
					ui.input.mouseClicked[0] = false;
					ui.input.wheel = 0.f;
				}
				NkPlanAppEmpreinte empLocal;
				NkPlanAppDessinerPlan(ui, t, e, teintes, c.empPlan ? *c.empPlan : empLocal);
				ui.input.mouseClicked[0] = clic0;
				ui.input.wheel = molette;
				d.zonePlan = t;
				// la pièce choisie à la souris (Sélection, un clic sans glisser)
				if (e.outil == NkPlanAppOutil::NK_PlanAppOutil_Selection && clic0 && !surCarte && Dans(t, m) && !e.masse) {
					const nk_int32 q = NkPlanAppPieceSousPoint(e, m.x, m.y);
					d.choisie = q;
					d.champPiece = -1;
				}
				ApercuIA(s, e, d);
				NordEchelle(s, NkRect{t.x, t.y, t.w, t.h - 56.f}, e, true);
				nkgui::NkGuiDrawList &dl = s.DL();
				// 2. le fil d'Ariane : le bâtiment et le niveau (ou le plan de masse)
				{
					NkString a, b;
					if (e.masse) {
						a = "Terrain";
						b = "Plan de masse";
					} else {
						a = (e.batiment >= 0 && static_cast<nk_size>(e.batiment) < d.vue.batiments.Size()) ? d.vue.batiments[static_cast<nk_size>(e.batiment)] : NkString("");
						const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
						b = n ? n->name : NkString("");
					}
					const float32 wa = NkPlanTexteLargeur(kPetitM, a.CStr()), wb = NkPlanTexteLargeur(kPetitF, b.CStr());
					const NkRect r{o.fil.x, o.fil.y, 12.f + 16.f + 6.f + wa + 6.f + 16.f + 6.f + wb + 12.f, o.fil.h};
					NkPlanFlottant(s, r);
					float32 x = r.x + 12.f;
					NkPlanIcone(dl, e.masse ? "parcelle" : "maison", NkRect{x, r.y + 11.f, 16.f, 16.f}, p.discret);
					x += 22.f;
					NkPlanTexte(dl, kPetitM, x, r.y + 10.f, a.CStr(), p.discret);
					x += wa + 6.f;
					NkPlanIcone(dl, "chevron", NkRect{x, r.y + 11.f, 16.f, 16.f}, p.discret);
					x += 22.f;
					NkPlanTexte(dl, kPetitF, x, r.y + 10.f, b.CStr(), p.texte);
				}
				// 3. les échelles : la pièce, le niveau, la parcelle ; le quartier et la ville viendront (étape 6 de la note)
				{
					NkPlanFlottant(s, o.segment);
					static const char *const kEchelles[] = {"Pièce", "Niveau", "Parcelle", "Quartier", "Ville"};
					static const char *const kIc[] = {"pieceSeule", "niveaux", "parcelle", "quartier", "ville"};
					static const char *const kCib[] = {"dispo.echelle.piece", "dispo.echelle.niveau", "dispo.echelle.parcelle", "dispo.echelle.quartier", "dispo.echelle.ville"};
					float32 x = o.segment.x + 4.f;
					for (int k = 0; k < 5; ++k) {
						const float32 w = 16.f + 6.f + NkPlanTexteLargeur(kPetitM, kEchelles[k]) + 24.f;
						const NkRect r{x, o.segment.y + 4.f, w, 30.f};
						const bool dispo = k == 1 || (k == 2 && e.doc.hasTerrain);
						const bool actif = (k == 1 && !e.masse) || (k == 2 && e.masse);
						bool hov = false;
						if (NkPlanZone(s, kCib[k], r, &hov) && dispo)
							e.masse = (k == 2);
						if (actif) {
							dl.AddRectFilled(r, p.eleve, NkPlanRayon::Md);
							dl.AddRect(r, p.bord, 1.f, NkPlanRayon::Md);
						} else if (hov && dispo) {
							dl.AddRectFilled(r, p.neutreDoux, NkPlanRayon::Md);
						}
						const NkColor col = actif ? p.texte : (dispo ? p.discret : p.inactif);
						NkPlanIcone(dl, kIc[k], NkRect{r.x + 12.f, r.y + 7.f, 16.f, 16.f}, col);
						NkPlanTexte(dl, kPetitM, r.x + 34.f, r.y + 6.f, kEchelles[k], col);
						if (hov && !dispo)
							NkPlanBulle(s, r.x, r.y + r.h + 8.f, k == 0 ? "À venir : une pièce seule, en grand" : "À venir : le quartier et la ville (étape 6)");
						x += w + 2.f;
					}
				}
				// 4. les outils, au trait, avec leur nom en bulle
				{
					NkPlanFlottant(s, o.outils);
					struct O {
							NkPlanAppOutil o;
							const char *ic, *cible;
					};
					const O L[] = {{NkPlanAppOutil::NK_PlanAppOutil_Selection, "fleche", "dispo.outil.selection"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Piece, "piece", "dispo.outil.piece"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Porte, "porte", "dispo.outil.porte"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Fenetre, "fenetre", "dispo.outil.fenetre"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Gomme, "gomme", "dispo.outil.gomme"}};
					float32 y = o.outils.y + 6.f;
					for (int k = 0; k < 5; ++k) {
						if (k == 4) {
							NkPlanFiletH(s, o.outils.x + 8.f, y + 2.f, o.outils.w - 16.f);
							y += 9.f;
						}
						const NkRect r{o.outils.x + 6.f, y, 36.f, 36.f};
						const bool choisi = e.outil == L[k].o;
						if (NkPlanBoutonIcone(s, L[k].cible, r, L[k].ic, choisi) && !Mutation("outil_ignore"))
							e.outil = L[k].o;
						if (choisi)
							NkPlanBulle(s, o.outils.x + o.outils.w + 6.f, r.y + 4.f, NomOutil(L[k].o));
						y += 40.f;
					}
				}
				// 5. la vignette du volume, et le zoom
				if (d.echelleVolume) {
					NkPlanFlottant(s, o.vignette);
					NkPlanTexte(dl, kLeg, o.vignette.x + 10.f, o.vignette.y + 8.f, "Volume · coupe à 1,20 m", p.discret);
					const NkRect v{o.vignette.x + 8.f, o.vignette.y + 30.f, o.vignette.w - 16.f, o.vignette.h - 38.f};
					NkPlanAppTeintes tv;
					tv.fond = p.saisie;
					tv.panneau = p.panneau;
					tv.texte = p.texte;
					tv.texteDoux = p.discret;
					tv.accent = p.accent;
					tv.sansTete = true;
					tv.sansPied = true;
					NkPlanAppEmpreinte empLocal2;
					dl.PushClipRect(v);
					NkPlanAppDessinerVolume(ui, v, e, tv, c.empVolume ? *c.empVolume : empLocal2);
					dl.PopClipRect();
					d.zoneVolume = v;
				}
				{
					NkPlanFlottant(s, o.zoom);
					float32 x = o.zoom.x + 4.f;
					const float32 y = o.zoom.y + 4.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.moins", NkRect{x, y, 30.f, 30.f}, "moins", false, 16.f))
						e.zoom2D = e.zoom2D / 1.25f < 0.2f ? 0.2f : e.zoom2D / 1.25f;
					x += 32.f;
					const NkString z = NkString::Format("%d %%", static_cast<int>(e.zoom2D * 100.f + 0.5f));
					NkPlanTexte(dl, kPetitM, x + 24.f, y + 6.f, z.CStr(), p.discret, 1);
					x += 50.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.plus", NkRect{x, y, 30.f, 30.f}, "plus", false, 16.f))
						e.zoom2D = e.zoom2D * 1.25f > 20.f ? 20.f : e.zoom2D * 1.25f;
					x += 32.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.recadrer", NkRect{x, y, 30.f, 30.f}, "recadrer", false, 16.f)) {
						e.zoom2D = 1.f;
						e.panX = e.panY = 0.f;
						e.distance = 0.f;
					}
					x += 32.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.volume", NkRect{x, y, 30.f, 30.f}, "cube", d.echelleVolume, 16.f))
						d.echelleVolume = !d.echelleVolume;
				}
				// 6. la partie IA
				BarreIA(s, barre, carte, d, e);
			}

			// ── la colonne de gauche de A : projet, niveaux, pièces, règles ──────────────────────────────────────
			void DessinerGauche(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e, bool carteRegles) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletV(s, r.x + r.w - 1.f, r.y, r.h);
				const float32 x = r.x + 12.f, w = r.w - 24.f;
				float32 y = r.y + 16.f;
				NkPlanTexte(dl, kLeg, x + 8.f, y, "PROJET", p.discret);
				y += 24.f;
				(void)Ligne(s, "dispo.projet", NkRect{x, y, w, 28.f}, "plan", nullptr, d.vue.titre.CStr(), nullptr, false, true);
				y += 30.f;
				if (!d.vue.terrain.Empty()) {
					if (Ligne(s, "dispo.terrain", NkRect{x + 8.f, y, w - 8.f, 28.f}, "parcelle", nullptr, "Terrain", d.vue.terrain.CStr(), e.masse))
						e.masse = true;
					y += 30.f;
				}
				for (nk_size b = 0; b < d.vue.batiments.Size(); ++b) {
					const NkString id = NkString::Format("dispo.batiment.%d", static_cast<int>(b));
					const bool courant = !e.masse && static_cast<nk_int32>(b) == e.batiment;
					if (Ligne(s, id.CStr(), NkRect{x + 16.f, y, w - 16.f, 28.f}, "maison", nullptr, d.vue.batiments[b].CStr(), nullptr, false, courant)) {
						e.batiment = static_cast<nk_int32>(b);
						e.niveau = 0;
						e.masse = false;
						d.choisie = -1;
					}
					y += 30.f;
				}
				NkPlanFiletH(s, x, y + 6.f, w);
				y += 18.f;
				NkPlanTexte(dl, kLeg, x + 8.f, y, "NIVEAUX", p.discret);
				y += 24.f;
				for (nk_size k = 0; k < d.vue.niveaux.Size(); ++k) {
					const NkPlanAppVueNiveau &nv = d.vue.niveaux[k];
					const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.batiment), static_cast<int>(nv.niveau));
					const NkString alt = (nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMetres(nv.z);
					const bool choisi = !e.masse && nv.niveau == e.niveau;
					if (Ligne(s, id.CStr(), NkRect{x, y, w, 28.f}, "niveaux", nullptr, nv.nom.CStr(), alt.CStr(), choisi)) {
						e.niveau = nv.niveau;
						e.masse = false;
						d.choisie = -1;
					}
					y += 30.f;
				}
				NkPlanFiletH(s, x, y + 6.f, w);
				y += 18.f;
				NkPlanTexte(dl, kLeg, x + 8.f, y, e.masse ? "BÂTIMENTS DU TERRAIN" : "PIÈCES DU NIVEAU", p.discret);
				NkPlanTexte(dl, kLeg, x + w - 8.f, y, NkString::Format("%d", static_cast<int>(e.masse ? d.vue.batiments.Size() : d.vue.pieces.Size())).CStr(), p.discret, 2);
				y += 24.f;
				const float32 basListe = r.y + r.h - (carteRegles ? 140.f : 16.f) - 30.f;
				if (!e.masse) {
					for (nk_size k = 0; k < d.vue.pieces.Size() && y + 28.f <= basListe; ++k) {
						const NkPlanAppVuePiece &q = d.vue.pieces[k];
						const NkString id = NkString::Format("dispo.piece.%d", static_cast<int>(q.rang));
						const NkString val = plan::NkPlanQuartersFr(q.quarts) + " m²";
						const NkColor t = TeinteType(q.type);
						if (Ligne(s, id.CStr(), NkRect{x, y, w, 28.f}, nullptr, &t, q.nom.CStr(), val.CStr(), d.choisie == q.rang, true)) {
							d.choisie = q.rang;
							d.champPiece = -1;
							e.outil = NkPlanAppOutil::NK_PlanAppOutil_Selection;
						}
						y += 28.f;
					}
					NkPlanTexte(dl, kLeg, x + 8.f, y + 10.f, "Total hors terrasse", p.discret);
					NkPlanTexte(dl, kLib, x + w - 8.f, y + 8.f, (plan::NkPlanQuartersFr(d.vue.totalQuarts) + " m²").CStr(), p.texte, 2);
				}
				if (!carteRegles)
					return;
				// la carte des règles, en bas
				const NkRect cr{x, r.y + r.h - 16.f - 124.f, w, 124.f};
				NkPlanCarte(s, cr);
				NkPlanIcone(dl, "regles", NkRect{cr.x + 12.f, cr.y + 14.f, 16.f, 16.f}, p.texte);
				NkPlanTexte(dl, kLib, cr.x + 36.f, cr.y + 12.f, "Règles du plan", p.texte);
				const nk_int32 fautes = d.vue.reglesVerifiees - d.vue.reglesTenues;
				const NkString mot = fautes ? NkString::Format("%d à revoir", static_cast<int>(fautes)) : NkString::Format("%d vérifiées", static_cast<int>(d.vue.reglesTenues));
				NkPlanPastille(s, cr.x + 12.f, cr.y + 42.f, fautes ? NkPlanTon::NK_PlanTon_Attention : NkPlanTon::NK_PlanTon_Ok, mot.CStr());
				const char *phrase = "Toutes les règles écrites dans le plan tiennent.";
				for (nk_size k = 0; k < d.vue.regles.Size(); ++k)
					if (d.vue.regles[k].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur) {
						phrase = d.vue.regles[k].mesure.CStr();
						break;
					}
				(void)Paragraphe(dl, kLeg, cr.x + 12.f, cr.y + 72.f, cr.w - 24.f, phrase, p.discret, 3);
			}

			// ── la colonne de droite : l'inspecteur (A) ──────────────────────────────────────────────────────────
			void BlocPieceTracee(NkPlanSocle &s, float32 x, float32 &y, float32 w, NkPlanAppDispoEtat &d, NkPlanAppEtat &e, bool dense) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const nk_int64 lx = e.traceX1 > e.traceX0 ? e.traceX1 - e.traceX0 : e.traceX0 - e.traceX1;
				const nk_int64 ly = e.traceY1 > e.traceY0 ? e.traceY1 - e.traceY0 : e.traceY0 - e.traceY1;
				if (e.tracePiece) {
					if (!dense) {
						Tuile(s, NkRect{x, y, (w - 8.f) * 0.5f, 78.f}, "Largeur", NkPlanAppMetres(lx).CStr(), "m", nullptr);
						Tuile(s, NkRect{x + (w + 8.f) * 0.5f, y, (w - 8.f) * 0.5f, 78.f}, "Profondeur", NkPlanAppMetres(ly).CStr(), "m", nullptr);
						y += 86.f;
						const NkString aire = plan::NkPlanQuartersFr(4 * lx * ly) + " m²";
						Tuile(s, NkRect{x, y, w, 96.f}, "Surface, murs compris", aire.CStr(), nullptr, "Le pas est de 5 cm ; une pièce ne chevauche pas une autre.", &p.accentTexte);
						y += 112.f;
					} else {
						const NkString l = NkPlanAppMetres(lx) + " × " + NkPlanAppMetres(ly) + " m · " + plan::NkPlanQuartersFr(4 * lx * ly) + " m²";
						NkPlanTexte(dl, kLeg, x + w, y + 2.f, l.CStr(), p.discret, 2);
						y += 24.f;
					}
				}
				NkPlanTexte(dl, kLib, x, y, "Que sera cette pièce ?", p.texte);
				y += 28.f;
				float32 px = x;
				for (nk_int32 k = 0; k < kNbTypes; ++k) {
					const float32 pw = NkPlanPuceLargeur(kTypes[k].libelle);
					if (px + pw > x + w) {
						px = x;
						y += 36.f;
					}
					const NkString id = NkString::Format("dispo.type.%s", kTypes[k].type);
					if (NkPlanPuce(s, id.CStr(), px, y, kTypes[k].libelle, d.typeTrace == k))
						d.typeTrace = k;
					px += pw + 8.f;
				}
				y += 40.f;
				y += Paragraphe(dl, kLeg, x, y, w, "Choisis-le avant ou après le tracé : le nom suit le type, tu pourras le changer.", p.discret, 2) + 8.f;
			}

			void BlocPieceChoisie(NkPlanSocle &s, float32 x, float32 &y, float32 w, NkPlanAppDispoEtat &d, NkPlanAppEtat &e, bool dense) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkPlanAppVuePiece *q = nullptr;
				for (nk_size k = 0; k < d.vue.pieces.Size(); ++k)
					if (d.vue.pieces[k].rang == d.choisie)
						q = &d.vue.pieces[k];
				if (!q)
					return;
				if (!dense) {
					const NkString aire = plan::NkPlanQuartersFr(q->quarts) + " m²";
					Tuile(s, NkRect{x, y, w, 96.f}, q->exterieur ? "Surface (extérieure)" : "Surface habitable", aire.CStr(), nullptr,
						  (NkString("Rang ") + NkString::Format("%d", static_cast<int>(q->rang + 1)) + " du niveau · type « " + q->type + " »").CStr());
					y += 112.f;
				}
				// les cotes : un champ par axe, Entrée applique (par le mur est ou nord, NkPlanAppDeplacerMur)
				if (d.champPiece != q->rang) {
					d.champPiece = q->rang;
					Copier(d.champ, sizeof(d.champ), NkPlanAppMetres(q->largeur).CStr());
					Copier(d.champ + 16, 16, NkPlanAppMetres(q->profondeur).CStr());
				}
				const float32 cw = (w - 8.f) * 0.5f;
				NkPlanTexte(dl, kLib, x, y, "Largeur", p.texte);
				NkPlanTexte(dl, kLib, x + cw + 8.f, y, "Profondeur", p.texte);
				y += 24.f;
				const bool entreeL = Champ(s, "##dispo.cote.largeur", NkRect{x, y, cw, 32.f}, d.champ, 16, "m", false);
				const bool entreeP = Champ(s, "##dispo.cote.profondeur", NkRect{x + cw + 8.f, y, cw, 32.f}, d.champ + 16, 16, "m", false);
				y += 36.f;
				NkPlanTexte(dl, kLeg, x, y, (NkString("était ") + NkPlanAppMetres(q->largeur)).CStr(), p.discret);
				NkPlanTexte(dl, kLeg, x + cw + 8.f, y, (NkString("était ") + NkPlanAppMetres(q->profondeur)).CStr(), p.discret);
				y += 22.f;
				nk_int64 vl = 0, vp = 0;
				const bool okL = LireMetres(d.champ, vl), okP = LireMetres(d.champ + 16, vp);
				const bool changeL = okL && vl != q->largeur, changeP = okP && vp != q->profondeur;
				const nk_size rang = static_cast<nk_size>(q->rang);
				const nk_int64 largeurAvant = q->largeur, profondeurAvant = q->profondeur;
				bool appliquer = (entreeL && changeL) || (entreeP && changeP);
				y += Paragraphe(dl, kLeg, x, y, w, "Le mur est (ou nord) glisse ; les pièces voisines et les ouvertures suivent. Entrée applique.", p.discret, 2) + 8.f;
				if (changeL || changeP) {
					if (NkPlanBouton(s, "dispo.cote.annuler", NkRect{x, y, 96.f, 32.f}, "Annuler", NkPlanGenre::NK_PlanGenre_Secondaire))
						d.champPiece = -1;
					const NkString lib = NkString("Appliquer ") + (changeL ? NkPlanAppMetres(vl) : NkPlanAppMetres(vp)) + " m";
					if (NkPlanBouton(s, "dispo.cote.appliquer", NkRect{x + 104.f, y, w - 104.f, 32.f}, lib.CStr(), NkPlanGenre::NK_PlanGenre_Primaire))
						appliquer = true;
					y += 44.f;
				}
				if (appliquer) {
					if (changeL)
						(void)NkPlanAppCoterPiece(e, rang, true, vl);
					else if (changeP)
						(void)NkPlanAppCoterPiece(e, rang, false, vp);
					(void)largeurAvant;
					(void)profondeurAvant;
					d.champPiece = -1; // les champs se recalent sur le document
				}
				// le type de la pièce
				NkPlanTexte(dl, kLib, x, y, "Type", p.texte);
				y += 28.f;
				float32 px = x;
				for (nk_int32 k = 0; k < kNbTypes; ++k) {
					const float32 pw = NkPlanPuceLargeur(kTypes[k].libelle);
					if (px + pw > x + w) {
						px = x;
						y += 36.f;
					}
					const NkString id = NkString::Format("dispo.typepiece.%s", kTypes[k].type);
					if (NkPlanPuce(s, id.CStr(), px, y, kTypes[k].libelle, q->type == kTypes[k].type)) {
						// le nom suit le type s'il était le nom par défaut (« Pièce 3 ») ou l'ancien libellé du type
						const char *ancien = LibelleType(q->type);
						const bool nomParDefaut = q->nom.StartsWith("Pièce ") || (ancien && q->nom == ancien);
						(void)NkPlanAppNommerPiece(e, rang, kTypes[k].type, nomParDefaut ? kTypes[k].libelle : q->nom.CStr());
						return; // la vue est périmée : la suite se dessine à l'image suivante
					}
					px += pw + 8.f;
				}
				y += 40.f;
			}

			void BlocOutil(NkPlanSocle &s, float32 x, float32 &y, float32 w, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const bool porte = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte;
				Tuile(s, NkRect{x, y, (w - 8.f) * 0.5f, 78.f}, "Largeur", porte ? "0,90" : "1,20", "m", nullptr);
				Tuile(s, NkRect{x + (w + 8.f) * 0.5f, y, (w - 8.f) * 0.5f, 78.f}, porte ? "Hauteur" : "Allège", porte ? "2,10" : "0,90", "m", nullptr);
				y += 94.f;
				NkPlanTexte(dl, kLeg, x, y, "CE QUE LE CLIC VA FAIRE", p.discret);
				y += 24.f;
				if (e.fantome) {
					const bool ok = e.fantomeAdmis;
					NkPlanIcone(dl, ok ? "coche" : "alerte", NkRect{x, y + 1.f, 16.f, 16.f}, ok ? p.ok : p.erreur);
					y += Paragraphe(dl, kPetit, x + 24.f, y, w - 24.f, ok ? (porte ? "Poser la porte ici, au pas de 10 cm." : "Poser la fenêtre ici, au pas de 10 cm.") : e.fantomeRaison.CStr(),
									ok ? p.texte : p.erreur, 3) + 8.f;
				} else {
					y += Paragraphe(dl, kPetit, x, y, w, porte ? "Survole un mur : le fantôme montre la porte avant le clic." : "Survole un mur extérieur : le fantôme montre la fenêtre avant le clic.", p.discret, 3) + 8.f;
				}
			}

			void BlocNiveau(NkPlanSocle &s, float32 x, float32 &y, float32 w, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
				const NkString aire = plan::NkPlanQuartersFr(d.vue.totalQuarts) + " m²";
				Tuile(s, NkRect{x, y, w, 96.f}, "Surface hors terrasse", aire.CStr(), nullptr,
					  NkString::Format("%d pièces · hauteur d'étage %s m", static_cast<int>(d.vue.pieces.Size()), n ? NkPlanAppMetres(n->h).CStr() : "?").CStr());
				y += 112.f;
				y += Paragraphe(dl, kPetit, x, y, w, "Clique une pièce, sur le plan ou dans la liste, pour la choisir : ses cotes se changent ici.", p.discret, 3) + 8.f;
			}

			void DessinerInspecteur(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletV(s, r.x, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 16.f;
				const bool piece = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Piece;
				const bool ouvrant = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte || e.outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre;
				const char *sur = "NIVEAU";
				NkString titre;
				if (piece) {
					sur = e.tracePiece ? "PIÈCE EN COURS DE TRACÉ" : "OUTIL PIÈCE";
					titre = "Nouvelle pièce";
				} else if (ouvrant) {
					sur = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte ? "OUTIL PORTE" : "OUTIL FENÊTRE";
					titre = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte ? "Porte battante" : "Fenêtre";
				} else if (d.choisie >= 0 && static_cast<nk_size>(d.choisie) < d.vue.pieces.Size()) {
					sur = "PIÈCE CHOISIE";
					titre = d.vue.pieces[static_cast<nk_size>(d.choisie)].nom;
				} else if (const plan::NkPlanLevel *n = NkPlanAppNiveau(e)) {
					titre = n->name;
				}
				NkPlanTexte(dl, kLeg, x, y, sur, p.discret);
				y += 20.f;
				NkPlanTexte(dl, kTitre, x, y, titre.CStr(), p.texte, 0, w);
				y += 40.f;
				if (piece)
					BlocPieceTracee(s, x, y, w, d, e, false);
				else if (ouvrant)
					BlocOutil(s, x, y, w, e);
				else if (d.choisie >= 0 && static_cast<nk_size>(d.choisie) < d.vue.pieces.Size())
					BlocPieceChoisie(s, x, y, w, d, e, false);
				else if (!e.masse)
					BlocNiveau(s, x, y, w, d, e);
			}

			// ── la colonne des règles (A avec les règles, et C) ──────────────────────────────────────────────────
			void DessinerRegles(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletV(s, r.x, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 16.f;
				NkPlanTexte(dl, kSous, x, y, "Règles du plan", p.texte);
				y += 34.f;
				const nk_int32 fautes = d.vue.reglesVerifiees - d.vue.reglesTenues;
				const NkString chiffre = NkString::Format("%d", static_cast<int>(d.vue.reglesTenues));
				const float32 wc = NkPlanTexte(dl, kChiffre, x, y, chiffre.CStr(), p.texte);
				NkPlanTexte(dl, kCorps, x + wc + 6.f, y + 9.f, NkString::Format("sur %d vérifiées", static_cast<int>(d.vue.reglesVerifiees)).CStr(), p.discret);
				y += 40.f;
				NkPlanPastille(s, x, y, fautes ? NkPlanTon::NK_PlanTon_Erreur : NkPlanTon::NK_PlanTon_Ok,
							   fautes ? NkString::Format("%d à revoir", static_cast<int>(fautes)).CStr() : "Toutes tiennent");
				y += 34.f;
				for (nk_size k = 0; k < d.vue.regles.Size(); ++k) {
					const NkPlanAppVueRegle &g = d.vue.regles[k];
					const bool err = g.etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur;
					const bool nv = g.etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_NonVerifiee;
					const float32 hTexte = NkPlanInterligne(kPetit);
					// la hauteur de la ligne : le texte (une ligne, abrégé) et la mesure (deux lignes au plus)
					const float32 top = y;
					if (err)
						dl.AddRectFilled(NkRect{x - 8.f, top - 4.f, w + 16.f, 56.f}, p.erreurDoux, NkPlanRayon::Md);
					NkPlanIcone(dl, err ? "alerte" : (nv ? "moins" : "coche"), NkRect{x, top + 1.f, 16.f, 16.f}, err ? p.erreur : (nv ? p.inactif : p.ok));
					NkPlanTexte(dl, kPetit, x + 24.f, top, (NkString("«\xC2\xA0") + g.texte + "\xC2\xA0»").CStr(), nv ? p.discret : p.texte, 0, w - 24.f);
					const float32 hm = Paragraphe(dl, kLeg, x + 24.f, top + hTexte, w - 24.f, g.mesure.CStr(), p.discret, 2);
					y = top + hTexte + hm + 12.f;
				}
				NkPlanFiletH(s, x, y, w);
				y += 16.f;
				// la sélection, en dense
				const bool piece = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Piece;
				if (piece) {
					NkPlanTexte(dl, kLib, x, y, e.tracePiece ? "Pièce tracée" : "Outil Pièce", p.texte);
					y += 28.f;
					BlocPieceTracee(s, x, y, w, d, e, true);
				} else if (e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte || e.outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre) {
					NkPlanTexte(dl, kLib, x, y, e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte ? "Outil Porte" : "Outil Fenêtre", p.texte);
					y += 28.f;
					BlocOutil(s, x, y, w, e);
				} else if (d.choisie >= 0 && static_cast<nk_size>(d.choisie) < d.vue.pieces.Size()) {
					NkPlanTexte(dl, kLib, x, y, d.vue.pieces[static_cast<nk_size>(d.choisie)].nom.CStr(), p.texte, 0, w);
					y += 28.f;
					BlocPieceChoisie(s, x, y, w, d, e, true);
				}
			}

			// ── la barre d'état (28 px) ──────────────────────────────────────────────────────────────────────────
			void DessinerBarreEtat(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e, const NkPlanAppDispoCtx &c) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				static const char *const kAides[] = {
					"Sélection : clique une pièce pour la choisir ; glisse un mur ou une pièce pour la déplacer (pas de 5 cm).",
					"Porte : clique un mur ; la porte se pose au point visé.", "Fenêtre : clique un mur extérieur ; la fenêtre se pose au point visé.",
					"Gomme : clique une porte, une fenêtre ou l'intérieur d'une pièce pour la retirer.",
					"Pièce : glisse d'un coin à l'autre, hors des pièces ; le pas est de 5 cm."};
				const nk_size k = static_cast<nk_size>(e.outil) < 5 ? static_cast<nk_size>(e.outil) : 0;
				const NkString gauche = e.message.Empty() ? NkString(kAides[k]) : e.message;
				const NkString droite = (e.modifie ? NkString("Modifié, non enregistré") : NkString("Enregistré")) +
										NkString::Format(" · %d pièces · Ctrl+Z annule", static_cast<int>(d.vue.pieces.Size()));
				// (la barre d'état du kit, s'il la prête : une seule barre d'état dans la fenêtre)
				if (c.pied) {
					c.pied(c.u, gauche.CStr(), droite.CStr());
					return;
				}
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletH(s, r.x, r.y, r.w);
				const float32 wd = NkPlanTexteLargeur(kLeg, droite.CStr());
				NkPlanTexte(dl, kLeg, r.x + 12.f, r.y + 6.f, gauche.CStr(), p.discret, 0, r.w - wd - 48.f);
				NkPlanTexte(dl, kLeg, r.x + r.w - 12.f, r.y + 6.f, droite.CStr(), p.discret, 2);
			}

			/// Le type choisi pour la pièce qui vient d'être tracée lui est donné (une fois, dès qu'elle existe).
			void SuivreTrace(NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
				if (!n)
					return;
				const nk_int32 nb = static_cast<nk_int32>(n->rooms.Size());
				if (e.tracePiece && d.piecesAvantTrace < 0)
					d.piecesAvantTrace = nb;
				if (!e.tracePiece && d.piecesAvantTrace >= 0) {
					if (nb == d.piecesAvantTrace + 1 && d.typeTrace >= 0 && d.typeTrace < kNbTypes && !Mutation("type_oublie")) {
						const nk_size rang = static_cast<nk_size>(nb - 1);
						// le nom : le libellé du type, numéroté s'il existe déjà
						NkString nom = kTypes[d.typeTrace].libelle;
						nk_int32 deja = 0;
						for (nk_size i = 0; i + 1 < n->rooms.Size(); ++i)
							if (n->rooms[i].name.StartsWith(kTypes[d.typeTrace].libelle))
								++deja;
						if (deja)
							nom += NkString::Format(" %d", static_cast<int>(deja + 1));
						(void)NkPlanAppNommerPiece(e, rang, kTypes[d.typeTrace].type, nom.CStr());
						d.choisie = static_cast<nk_int32>(rang);
						d.champPiece = -1;
					}
					d.piecesAvantTrace = -1;
				}
			}
			// ── commun à B et à C ─────────────────────────────────────────────────────────────────────────────────
			/// Un point de l'écran en unités du plan (0,1 mm), d'après le cadrage de la dernière image.
			bool EcranVersPlan(const NkPlanAppEtat &e, float32 px, float32 py, nk_int64 &xu, nk_int64 &yu) {
				if (!e.cadrage.valide || e.cadrage.s <= 0.0)
					return false;
				const double xd = e.cadrage.mx + (static_cast<double>(px) - e.cadrage.cx) / e.cadrage.s;
				const double yd = e.cadrage.my - (static_cast<double>(py) - e.cadrage.cy) / e.cadrage.s;
				xu = static_cast<nk_int64>(xd * 0.5 + (xd >= 0.0 ? 0.5 : -0.5));
				yu = static_cast<nk_int64>(yd * 0.5 + (yd >= 0.0 ? 0.5 : -0.5));
				return true;
			}
			NkVec2 PlanVersEcran(const NkPlanAppEtat &e, nk_int64 xu, nk_int64 yu) {
				return NkVec2{static_cast<float32>(e.cadrage.cx + (2.0 * static_cast<double>(xu) - e.cadrage.mx) * e.cadrage.s),
							  static_cast<float32>(e.cadrage.cy - (2.0 * static_cast<double>(yu) - e.cadrage.my) * e.cadrage.s)};
			}
			nk_int64 AuPas(nk_int64 v, nk_int64 pas) {
				return v >= 0 ? ((v + pas / 2) / pas) * pas : -(((-v) + pas / 2) / pas) * pas;
			}

			/// Le plan dans « t », sous des cartes qui lui retirent l'appui et la molette ; rend vrai si la souris est sur
			/// une carte. « bloquer » coupe aussi l'appui partout (la pièce du catalogue qui suit la souris).
			bool PlanSousCartes(NkPlanSocle &s, const NkRect &t, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c, const NkPlanAppTeintes &teintes,
								const NkRect *cartes, nk_int32 n, bool bloquer) {
				nkgui::NkGuiContext &ui = *s.ui;
				const NkVec2 m = ui.input.mousePos;
				bool sur = false;
				for (nk_int32 k = 0; k < n; ++k)
					sur = sur || Dans(cartes[k], m);
				const bool clic0 = ui.input.mouseClicked[0];
				const float32 molette = ui.input.wheel;
				if ((sur && !Mutation("cartes_transparentes")) || bloquer)
					ui.input.mouseClicked[0] = false;
				if (sur && !Mutation("cartes_transparentes"))
					ui.input.wheel = 0.f;
				NkPlanAppEmpreinte empLocal;
				NkPlanAppDessinerPlan(ui, t, *c.e, teintes, c.empPlan ? *c.empPlan : empLocal);
				ui.input.mouseClicked[0] = clic0;
				ui.input.wheel = molette;
				d.zonePlan = t;
				return sur;
			}

			/// Un clic sur le plan : l'appui et le relâchement au même endroit (à 4 px), hors des cartes.
			bool ClicPlan(nkgui::NkGuiContext &ui, NkPlanAppDispoEtat &d, const NkRect &t, bool surCarte) {
				const NkVec2 m = ui.input.mousePos;
				if (ui.input.mouseClicked[0] && Dans(t, m) && !surCarte) {
					d.appuiX = m.x;
					d.appuiY = m.y;
				}
				if (!ui.input.mouseReleased[0] || surCarte || !Dans(t, m))
					return false;
				const float32 dx = m.x - d.appuiX, dy = m.y - d.appuiY;
				return dx * dx + dy * dy <= 16.f;
			}

			NkPlanAppTeintes TeintesPapier(const NkPlanPalette &p) {
				NkPlanAppTeintes t;
				t.fond = p.page;
				t.panneau = p.panneau;
				t.texte = p.texte;
				t.texteDoux = p.discret;
				t.accent = p.accent;
				t.sansTete = true;
				t.sansPied = true;
				t.grille = !Mutation("grille_absente");
				return t;
			}

			/// La taille de départ d'une pièce du catalogue (unités) : largeur et profondeur.
			void TailleDepart(nk_int32 type, nk_int64 &lx, nk_int64 &ly) {
				static const nk_int64 kTailles[kNbTypes][2] = {{30000, 40000}, {40000, 40000}, {30000, 35000}, {20000, 25000}, {20000, 20000}, {30000, 30000}};
				const nk_int32 k = type >= 0 && type < kNbTypes ? type : kNbTypes - 1;
				lx = kTailles[k][0];
				ly = kTailles[k][1];
			}

			// ── LA PARTIE IA, commune aux quatre : la barre, la carte de la proposition, l'aperçu sur le plan ───────────
			NkRect CarteIA(const NkRect &barre, bool dessus, const NkPlanAppDispoEtat &d) {
				if (!d.propOuverte || barre.w <= 0.f)
					return NkRect{0.f, 0.f, 0.f, 0.f};
				const float32 h = 156.f;
				return dessus ? NkRect{barre.x, barre.y - 8.f - h, barre.w, h} : NkRect{barre.x, barre.y + barre.h + 8.f, barre.w, h};
			}

			/// La proposition dessinée sur le plan, avant « Accepter » (rouge si le plan la refuse).
			void ApercuIA(NkPlanSocle &s, const NkPlanAppEtat &e, const NkPlanAppDispoEtat &d) {
				const NkPlanAppProposition &p = d.prop;
				if (!d.propOuverte || !p.comprise || !e.cadrage.valide || e.masse)
					return;
				nkgui::NkGuiDrawList &dl = s.DL();
				const NkColor c = p.admise && p.cassees == 0 ? s.p->ia : s.p->erreur;
				const NkColor fond = NkPlanAlpha(c, 40);
				if (p.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_AjouterPiece) {
					const NkVec2 a = PlanVersEcran(e, p.x0, p.y1), b = PlanVersEcran(e, p.x1, p.y0);
					const NkRect g{a.x, a.y, b.x - a.x, b.y - a.y};
					dl.AddRectFilled(g, fond);
					dl.AddRect(g, c, 2.f);
					NkPlanTexte(dl, kPetitF, g.x + g.w * 0.5f, g.y + g.h * 0.5f - 18.f, p.nom.CStr(), c, 1);
					NkPlanTexte(dl, kLeg, g.x + g.w * 0.5f, g.y + g.h * 0.5f, (NkPlanAppMetres(p.x1 - p.x0) + " × " + NkPlanAppMetres(p.y1 - p.y0) + " m").CStr(), c, 1);
				} else if (p.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_PoserPorte || p.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_PoserFenetre) {
					const nk_int64 w = (p.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_PoserPorte ? NK_PLAN_APP_PORTE_LARGEUR : NK_PLAN_APP_FENETRE_LARGEUR) / 2;
					const bool v = p.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
					const NkVec2 a = v ? PlanVersEcran(e, p.pos, p.le - w) : PlanVersEcran(e, p.le - w, p.pos);
					const NkVec2 b = v ? PlanVersEcran(e, p.pos, p.le + w) : PlanVersEcran(e, p.le + w, p.pos);
					dl.AddLine(a, b, c, 7.f);
					dl.AddCircle(NkVec2{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, 18.f, c, 1.5f);
				} else if (p.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_CoterPiece) {
					const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
					if (n && p.rang >= 0 && static_cast<nk_size>(p.rang) < n->rooms.Size() && !n->rooms[static_cast<nk_size>(p.rang)].rects.Empty()) {
						const plan::NkPlanRect r = n->rooms[static_cast<nk_size>(p.rang)].rects[0];
						const NkVec2 a = p.largeur ? PlanVersEcran(e, r.x0 + p.valeur, r.y0) : PlanVersEcran(e, r.x0, r.y0 + p.valeur);
						const NkVec2 b = p.largeur ? PlanVersEcran(e, r.x0 + p.valeur, r.y1) : PlanVersEcran(e, r.x1, r.y0 + p.valeur);
						dl.AddLine(a, b, c, 3.f);
						const NkVec2 o = p.largeur ? PlanVersEcran(e, r.x1, (r.y0 + r.y1) / 2) : PlanVersEcran(e, (r.x0 + r.x1) / 2, r.y1);
						dl.AddLine(o, NkVec2{(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f}, c, 1.5f);
					}
				}
			}

			/// La barre où l'on écrit en mots, et la carte de la proposition (Accepter ou Refuser). Rien ne change avant « Accepter ».
			void BarreIA(NkPlanSocle &s, const NkRect &r, const NkRect &carte, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiContext &ui = *s.ui;
				nkgui::NkGuiDrawList &dl = s.DL();
				NkPlanFlottant(s, r, 10.f);
				dl.AddRect(NkRect{r.x + 1.f, r.y + 1.f, r.w - 2.f, r.h - 2.f}, NkPlanAlpha(p.ia, 90), 1.f, 9.f);
				NkPlanIcone(dl, "ia", NkRect{r.x + 12.f, r.y + (r.h - 18.f) * 0.5f, 18.f, 18.f}, p.ia);
				const nkgui::NkGuiLayout garde = ui.layout;
				const nkgui::NkGuiTheme gardeTheme = ui.theme;
				ThemeSaisie(ui, p);
				ui.layout.region = NkRect{r.x + 38.f, r.y + (r.h - 28.f) * 0.5f, r.w - 38.f - 84.f, 28.f};
				ui.layout.cursor = NkVec2{ui.layout.region.x, ui.layout.region.y};
				ui.layout.lineStartX = ui.layout.region.x;
				ui.layout.curLineH = 0.f;
				const bool entree = nkgui::InputText(ui, "##dispo.ia", d.ia, static_cast<int32>(sizeof(d.ia)));
				s.Cible("##dispo.ia", NkRect{r.x + 38.f, r.y, r.w - 38.f - 84.f, r.h});
				ui.layout = garde;
				ui.theme = gardeTheme;
				if (!d.ia[0])
					NkPlanTexte(dl, kCorps, r.x + 44.f, r.y + (r.h - 20.f) * 0.5f, "Décris un changement : « pose une porte entre la chambre et l'escalier »",
								p.inactif, 0, r.w - 44.f - 96.f);
				const bool envoyer = NkPlanBouton(s, "dispo.ia.envoyer", NkRect{r.x + r.w - 80.f, r.y + (r.h - 30.f) * 0.5f, 72.f, 30.f}, "Envoyer",
												  NkPlanGenre::NK_PlanGenre_Secondaire, nullptr, d.ia[0] != '\0');
				if ((entree || envoyer) && d.ia[0]) {
					(void)NkPlanAppComprendre(e, d.ia, d.prop);
					NkPlanAppEssayer(e, d.prop);
					d.propOuverte = true;
					if (Mutation("ia_sans_accepter") && d.prop.admise) // contre-épreuve : le changement passe sans « Accepter »
						(void)NkPlanAppAppliquer(e, d.prop);
				}
				// (26/12) la réponse d'Ilyana arrive : relue par la même porte que les verbes (NkPlanAppLireVerbe), essayée sur
				// une copie, montrée dans la même carte ; rien ne change avant « Accepter »
				if (NkPlanAppIlyanaTrame(d.ilyana)) {
					NkPlanAppProposition r;
					r.phrase = d.ilyana.phrase;
					if (d.ilyana.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Rendue) {
						if (NkPlanAppIlyanaLire(e, d.ilyana.reponse, r))
							NkPlanAppEssayer(e, r);
					} else {
						r.raison = NkString("Ilyana n'a pas répondu : ") + d.ilyana.raison;
					}
					d.prop = r;
					d.propOuverte = true;
					if (NkPlanAppIlyanaAppliqueAussitot() && d.prop.comprise && d.prop.admise) // contre-épreuve : sans « Accepter »
						(void)NkPlanAppAppliquer(e, d.prop);
				}
				if (!d.propOuverte || carte.w <= 0.f)
					return;
				// la carte de la proposition
				const NkPlanAppProposition &q = d.prop;
				NkPlanFlottant(s, carte, 12.f);
				dl.AddRect(NkRect{carte.x + 1.f, carte.y + 1.f, carte.w - 2.f, carte.h - 2.f}, NkPlanAlpha(p.ia, 110), 1.f, 11.f);
				float32 y = carte.y + 12.f;
				NkPlanIcone(dl, "ia", NkRect{carte.x + 14.f, y + 2.f, 16.f, 16.f}, p.ia);
				NkPlanTexte(dl, kLib, carte.x + 38.f, y, "Proposition", p.texte);
				const NkPlanTon ton = !q.comprise ? NkPlanTon::NK_PlanTon_Neutre
										: (!q.admise || q.cassees) ? NkPlanTon::NK_PlanTon_Erreur
																	  : NkPlanTon::NK_PlanTon_Ia;
				const char *mot = !q.comprise ? "pas comprise" : (!q.admise ? "refusée par le plan" : (q.cassees ? "casse une règle" : "à valider"));
				NkPlanPastille(s, carte.x + carte.w - 14.f - NkPlanPastilleLargeur(mot, true), y - 1.f, ton, mot);
				y += 28.f;
				y += Paragraphe(dl, kPetit, carte.x + 14.f, y, carte.w - 28.f, (q.comprise ? q.compris : q.raison).CStr(), q.comprise ? p.texte : p.discret, 3) + 4.f;
				if (q.comprise) {
					NkString verdict;
					NkColor vc = p.ok;
					if (!q.admise) {
						verdict = q.raison;
						vc = p.erreur;
					} else if (q.cassees) {
						for (nk_size i = 0; i < q.regles.Size(); ++i)
							if (q.regles[i].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur) {
								verdict = NkString("Casserait : «\xC2\xA0") + q.regles[i].texte + "\xC2\xA0» (" + q.regles[i].mesure + ")";
								break;
							}
						vc = p.erreur;
					} else {
						verdict = NkString::Format("Les règles tiennent après le changement (%d sur %d vérifiées).", static_cast<int>(q.tenues), static_cast<int>(q.verifiees));
					}
					(void)Paragraphe(dl, kLeg, carte.x + 14.f, y, carte.w - 28.f, verdict.CStr(), vc, 2);
				}
				const float32 by = carte.y + carte.h - 12.f - 32.f;
				// le bouton de droite (Accepter, ou Demander à Ilyana quand la phrase n'est pas comprise) fixe la place de
				// Refuser (Fermer quand il n'y a rien à refuser). Avant : Refuser toujours à 112 px du bord, il passait sous
				// « Demander à Ilyana ».
				const float32 wDroite = q.comprise ? 112.f : 160.f;
				if (NkPlanBouton(s, "dispo.ia.refuser", NkRect{carte.x + carte.w - 14.f - wDroite - 8.f - 96.f, by, 96.f, 32.f}, q.comprise ? "Refuser" : "Fermer",
								 NkPlanGenre::NK_PlanGenre_Secondaire))
					d.propOuverte = false;
				if (q.comprise) {
					if (NkPlanBouton(s, "dispo.ia.accepter", NkRect{carte.x + carte.w - 14.f - 112.f, by, 112.f, 32.f}, "Accepter", NkPlanGenre::NK_PlanGenre_Primaire, "coche", q.admise)) {
						const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
						const nk_int32 avant = n ? static_cast<nk_int32>(n->rooms.Size()) : 0;
						if (NkPlanAppAppliquer(e, q)) {
							if (q.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_AjouterPiece)
								d.choisie = avant;
							else if (q.verbe == NkPlanAppVerbe::NK_PlanAppVerbe_CoterPiece)
								d.choisie = q.rang;
							d.champPiece = -1;
							d.propOuverte = false;
							d.ia[0] = '\0';
						}
					}
				} else {
					// (26/12) branché : la phrase part chez Ilyana (NkPlanAppIlyana, réglages partagés des fournisseurs). Avant,
					// un bouton éteint et sa bulle :
					//   (void)NkPlanBouton(s, "dispo.ia.ilyana", ri, "Demander à Ilyana", NkPlanGenre::NK_PlanGenre_Secondaire, "ia", false);
					//   (void)NkPlanZone(s, "dispo.ia.ilyana.bulle", ri, &hov);
					//   if (hov)
					//       NkPlanBulle(s, ri.x - 120.f, ri.y - 34.f, "À brancher : le panneau IA du kit et Ilyana (NKConverse)");
					const bool enVol = d.ilyana.phase == NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Attente;
					const NkRect ri{carte.x + carte.w - 14.f - 160.f, by, 160.f, 32.f};
					if (NkPlanBouton(s, "dispo.ia.ilyana", ri, enVol ? "Ilyana réfléchit..." : "Demander à Ilyana", NkPlanGenre::NK_PlanGenre_Secondaire, "ia",
									 !enVol && d.ia[0] != '\0'))
						(void)NkPlanAppIlyanaDemander(d.ilyana, e, d.ia);
				}
			}

			// ── B : PAS À PAS ─────────────────────────────────────────────────────────────────────────────────────
			const char *const kEtapes[] = {"Programme", "Plan de masse", "Les pièces", "Portes et fenêtres", "Coupes et façades", "Maquette 3D"};
			bool EtapeDispo(nk_int32 k, const NkPlanAppEtat &e) {
				return k == 2 || k == 3 || k == 5 || (k == 1 && e.doc.hasTerrain);
			}
			void AllerEtape(NkPlanAppDispoEtat &d, NkPlanAppEtat &e, nk_int32 k) {
				if (!EtapeDispo(k, e))
					return;
				d.etape = k;
				d.plateau = d.poser = d.murVise = false;
				e.masse = k == 1;
				e.outil = NkPlanAppOutil::NK_PlanAppOutil_Selection;
			}

			void DessinerEtapes(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletH(s, r.x, r.y + r.h - 1.f, r.w);
				float32 x = r.x + 24.f;
				const bool programme = !e.doc.needs.Empty();
				for (nk_int32 k = 0; k < 6; ++k) {
					if (k) {
						dl.AddRectFilled(NkRect{x, r.y + r.h * 0.5f - 1.f, 24.f, 1.5f}, p.bord);
						x += 32.f;
					}
					const bool fait = k < d.etape && (k != 0 || programme);
					const bool actif = k == d.etape;
					const float32 w = 24.f + 8.f + NkPlanTexteLargeur(kLib, kEtapes[k]);
					const NkRect zr{x - 4.f, r.y + 10.f, w + 8.f, r.h - 20.f};
					bool hov = false;
					const NkString id = NkString::Format("dispo.etape.%d", static_cast<int>(k));
					if (NkPlanZone(s, id.CStr(), zr, &hov))
						AllerEtape(d, e, k);
					const NkVec2 c{x + 12.f, r.y + r.h * 0.5f};
					if (fait) {
						dl.AddCircleFilled(c, 12.f, p.ok);
						NkPlanIcone(dl, "coche", NkRect{c.x - 7.f, c.y - 7.f, 14.f, 14.f}, NkColor{255, 255, 255, 255}, 2.f);
					} else if (actif) {
						dl.AddCircleFilled(c, 12.f, p.accent);
						NkPlanTexte(dl, kLeg, c.x, c.y - 8.f, NkString::Format("%d", static_cast<int>(k + 1)).CStr(), NkColor{255, 255, 255, 255}, 1);
					} else {
						dl.AddCircle(c, 11.f, p.bord, 1.5f);
						NkPlanTexte(dl, kLeg, c.x, c.y - 8.f, NkString::Format("%d", static_cast<int>(k + 1)).CStr(), p.discret, 1);
					}
					NkPlanTexte(dl, kLib, x + 32.f, r.y + (r.h - 20.f) * 0.5f, kEtapes[k], (fait || actif) ? p.texte : (EtapeDispo(k, e) ? p.discret : p.inactif));
					if (hov && !EtapeDispo(k, e))
						NkPlanBulle(s, zr.x, zr.y + zr.h + 6.f, k == 0 ? "À venir : le programme à l'écran" : "À venir : les coupes et les façades");
					x += w;
				}
				// l'action primaire : l'étape suivante
				nk_int32 suite = d.etape + 1;
				while (suite < 6 && !EtapeDispo(suite, e))
					++suite;
				if (suite < 6) {
					const NkString lib = NkString("Continuer : ") + kEtapes[suite];
					const float32 w = NkPlanBoutonLargeur(lib.CStr(), true) + 16.f;
					if (NkPlanBouton(s, "dispo.continuer", NkRect{r.x + r.w - 16.f - w, r.y + 8.f, w, 40.f}, lib.CStr(), NkPlanGenre::NK_PlanGenre_Primaire, "chevron"))
						AllerEtape(d, e, suite);
				}
			}

			void DessinerGaucheB(NkPlanSocle &s, const NkRect &r, NkPlanAppDispoEtat &d, NkPlanAppEtat &e) {
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				dl.AddRectFilled(r, p.panneau);
				NkPlanFiletV(s, r.x + r.w - 1.f, r.y, r.h);
				const float32 x = r.x + 16.f, w = r.w - 32.f;
				float32 y = r.y + 24.f;
				const NkString bat = (e.batiment >= 0 && static_cast<nk_size>(e.batiment) < d.vue.batiments.Size()) ? d.vue.batiments[static_cast<nk_size>(e.batiment)] : NkString("");
				NkPlanTexte(dl, kSous, x, y, bat.CStr(), p.texte, 0, w);
				y += 26.f;
				const NkString sous = NkString::Format("%d niveaux", static_cast<int>(d.vue.niveaux.Size())) + (d.vue.terrain.Empty() ? NkString("") : NkString(" · terrain ") + d.vue.terrain);
				y += Paragraphe(dl, kLeg, x, y, w, sous.CStr(), p.discret, 2) + 12.f;
				const nk_size nn = d.vue.niveaux.Size();
				for (nk_size k = 0; k < nn; ++k) {
					const NkPlanAppVueNiveau &nv = d.vue.niveaux[k];
					const NkRect c{x, y, w, 52.f};
					const bool choisi = !e.masse && nv.niveau == e.niveau;
					bool hov = false;
					const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.batiment), static_cast<int>(nv.niveau));
					if (NkPlanZone(s, id.CStr(), c, &hov)) {
						e.niveau = nv.niveau;
						e.masse = false;
						d.choisie = -1;
						if (d.etape < 2)
							d.etape = 2;
					}
					if (choisi) {
						dl.AddRectFilled(c, p.accentDoux, NkPlanRayon::Lg);
						dl.AddRect(c, p.accent, 2.f, NkPlanRayon::Lg);
					} else {
						dl.AddRectFilled(c, hov ? p.eleve : p.carte, NkPlanRayon::Lg);
						dl.AddRect(c, p.bord, 1.f, NkPlanRayon::Lg);
					}
					// la dalle : plus étroite en montant (une coupe du bâtiment)
					const float32 dw = 40.f - 6.f * static_cast<float32>(k);
					dl.AddRectFilled(NkRect{c.x + 12.f + (40.f - dw) * 0.5f, c.y + 19.f, dw, 14.f}, choisi ? p.accent : NkColor{203, 213, 225, 255}, 3.f);
					NkPlanTexte(dl, kLib, c.x + 64.f, c.y + 7.f, nv.nom.CStr(), p.texte, 0, c.w - 140.f);
					NkPlanTexte(dl, kLeg, c.x + 64.f, c.y + 28.f, ((nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMetres(nv.z) + " m").CStr(), p.discret);
					NkPlanTexte(dl, kLeg, c.x + c.w - 12.f, c.y + 18.f, NkString::Format("%d pièces", static_cast<int>(nv.pieces)).CStr(), p.discret, 2);
					y += 60.f;
				}
				NkPlanFiletH(s, x, y + 4.f, w);
				y += 20.f;
				const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
				NkPlanTexte(dl, kLib, x, y, e.masse ? "Le terrain" : (NkString("Pièces du niveau ") + (n ? n->name : NkString(""))).CStr(), p.texte, 0, w - 24.f);
				NkPlanTexte(dl, kLeg, x + w, y + 2.f, NkString::Format("%d", static_cast<int>(d.vue.pieces.Size())).CStr(), p.discret, 2);
				y += 28.f;
				const float32 bas = r.y + r.h - 16.f - 140.f;
				if (!e.masse)
					for (nk_size k = 0; k < d.vue.pieces.Size() && y + 36.f <= bas; ++k) {
						const NkPlanAppVuePiece &q = d.vue.pieces[k];
						const NkString id = NkString::Format("dispo.piece.%d", static_cast<int>(q.rang));
						const NkString val = plan::NkPlanQuartersFr(q.quarts) + " m²";
						const NkColor t = TeinteType(q.type);
						if (Ligne(s, id.CStr(), NkRect{x, y, w, 36.f}, nullptr, &t, q.nom.CStr(), val.CStr(), d.choisie == q.rang, true)) {
							d.choisie = q.rang;
							d.champPiece = -1;
							d.murVise = false;
						}
						y += 36.f;
					}
				// ce que NKPlan vérifie
				const NkRect cr{x, r.y + r.h - 16.f - 132.f, w, 132.f};
				NkPlanCarte(s, cr);
				NkPlanTexte(dl, kLib, cr.x + 12.f, cr.y + 12.f, "Ce que NKPlan vérifie", p.texte);
				const nk_int32 fautes = d.vue.reglesVerifiees - d.vue.reglesTenues;
				NkPlanPastille(s, cr.x + 12.f, cr.y + 40.f, fautes ? NkPlanTon::NK_PlanTon_Attention : NkPlanTon::NK_PlanTon_Ok, fautes ? "Une chose à revoir" : "Tout est bon");
				const char *phrase = "Les règles écrites dans le plan tiennent.";
				for (nk_size k = 0; k < d.vue.regles.Size(); ++k)
					if (d.vue.regles[k].etat == NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Erreur) {
						phrase = d.vue.regles[k].mesure.CStr();
						break;
					}
				(void)Paragraphe(dl, kLeg, cr.x + 12.f, cr.y + 70.f, cr.w - 24.f, phrase, p.discret, 3);
			}

			void DessinerB(NkPlanSocle &s, const NkRect &zone, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c) {
				NkPlanAppEtat &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				if (e.masse)
					d.etape = 1;
				const NkRect re{zone.x, zone.y, zone.w, 56.f};
				const NkRect rg{zone.x, zone.y + 56.f, 280.f, zone.h - 56.f};
				const NkRect t{zone.x + 280.f, zone.y + 56.f, zone.w - 280.f, zone.h - 56.f};
				// les cartes de la toile (placées avant le plan : elles lui coupent la souris)
				// l'indication (et la barre IA dessous) se centre à gauche de la colonne de la carte de la pièce choisie
				// (300 px) : la carte ne la recouvre jamais. Avant : NkRect{t.x + (t.w - 640.f) * 0.5f, t.y + 16.f, 640.f, 56.f}
				const float32 libre = t.w - 16.f - 300.f - 32.f;
				const float32 wIndice = libre < 640.f ? (libre < 360.f ? 360.f : libre) : 640.f;
				const NkRect indice{t.x + 16.f + (libre > wIndice ? (libre - wIndice) * 0.5f : 0.f), t.y + 16.f, wIndice, 56.f};
				const float32 wDock = 6.f * 72.f + 16.f + 72.f;
				const NkRect dock{t.x + (t.w - wDock) * 0.5f, t.y + t.h - 16.f - 72.f, wDock, 72.f};
				const NkRect plat{t.x + (t.w - 860.f) * 0.5f, dock.y - 12.f - 112.f, 860.f, 112.f};
				const NkRect zoom{t.x + t.w - 16.f - 186.f, t.y + 16.f, 186.f, 40.f};
				NkRect carteMur{0.f, 0.f, 0.f, 0.f}, carteChoix{t.x + t.w - 16.f - 300.f, t.y + 72.f, 300.f, 300.f};
				if (d.murVise)
					carteMur = NkRect{d.murX - 120.f, d.murY - 60.f, 240.f, 48.f};
				const bool choix = d.etape >= 2 && d.etape <= 3 && !d.poser && d.choisie >= 0 && static_cast<nk_size>(d.choisie) < d.vue.pieces.Size();
				if (!choix)
					carteChoix = NkRect{0.f, 0.f, 0.f, 0.f};
				const NkRect barre{indice.x, indice.y + indice.h + 8.f, indice.w, 44.f};
				const NkRect carte = CarteIA(barre, false, d);
				const NkRect cartes[] = {indice, dock, d.plateau ? plat : NkRect{0.f, 0.f, 0.f, 0.f}, zoom, carteMur, carteChoix, barre, carte};
				bool sur = false;
				if (d.etape == 5) {
					// la maquette 3D occupe la toile
					NkPlanAppTeintes tv = TeintesPapier(p);
					NkPlanAppEmpreinte empLocal;
					dl.PushClipRect(t);
					NkPlanAppDessinerVolume(ui, t, e, tv, c.empVolume ? *c.empVolume : empLocal);
					dl.PopClipRect();
					d.zoneVolume = t;
				} else {
					dl.PushClipRect(t);
					// le niveau se cadre dans ce que l'indication, la barre IA et le dock laissent voir (le plateau du
					// catalogue, ouvert un instant, ne fait pas sauter le plan). Avant : TeintesPapier(p) seul.
					NkPlanAppTeintes tp = TeintesPapier(p);
					if (!Mutation("plan_sous_cartes")) {
						tp.retraitHaut = barre.y + barre.h - t.y;
						tp.retraitBas = t.y + t.h - dock.y;
						// B pose les pièces d'un clic à côté des autres : le cadrage laisse un quart de place autour
						tp.ampleur = 0.75f;
					}
					sur = PlanSousCartes(s, t, d, c, tp, cartes, 8, d.poser);
					ApercuIA(s, e, d);
					dl.PopClipRect();
					NordEchelle(s, NkRect{t.x, t.y + 40.f, t.w, t.h - 120.f}, e, true);
				}
				const NkVec2 m = ui.input.mousePos;
				const bool clic = d.etape != 5 && ClicPlan(ui, d, t, sur);
				// la pièce du catalogue qui suit la souris : un fantôme, le clic la pose
				if (d.poser && Dans(t, m) && !sur && !e.masse) {
					nk_int64 xu = 0, yu = 0, lx = 0, ly = 0;
					if (EcranVersPlan(e, m.x, m.y, xu, yu)) {
						TailleDepart(d.typePose, lx, ly);
						const nk_int64 x0 = AuPas(xu - lx / 2, NK_PLAN_APP_PAS_MUR), y0 = AuPas(yu - ly / 2, NK_PLAN_APP_PAS_MUR);
						const NkVec2 a = PlanVersEcran(e, x0, y0 + ly), b = PlanVersEcran(e, x0 + lx, y0);
						const NkRect g{a.x, a.y, b.x - a.x, b.y - a.y};
						dl.AddRectFilled(g, NkPlanAlpha(p.accent, 30));
						dl.AddRect(g, p.accent, 2.f);
						const NkString l = NkString(kTypes[d.typePose].libelle) + " · " + NkPlanAppMetres(lx) + " × " + NkPlanAppMetres(ly) + " m · clic pour poser";
						NkPlanBulle(s, g.x + g.w + 8.f, g.y + g.h * 0.5f - 14.f, l.CStr());
						if (clic && !Mutation("pose_debranchee")) {
							const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
							const nk_size avant = n ? n->rooms.Size() : 0;
							if (NkPlanAppAjouterPiece(e, x0, y0, x0 + lx, y0 + ly)) {
								const plan::NkPlanLevel *n2 = NkPlanAppNiveau(e);
								if (n2 && n2->rooms.Size() == avant + 1) {
									(void)NkPlanAppNommerPiece(e, avant, kTypes[d.typePose].type, kTypes[d.typePose].libelle);
									d.choisie = static_cast<nk_int32>(avant);
									d.champPiece = -1;
								}
								d.poser = false;
								d.plateau = false;
							}
						}
					}
				} else if (clic && !d.poser && !e.masse && e.outil == NkPlanAppOutil::NK_PlanAppOutil_Selection) {
					// l'objet d'abord : un mur ouvre la carte Porte / Fenêtre, une pièce se choisit
					NkPlanAppMur mur;
					nk_int64 xu = 0, yu = 0;
					if (NkPlanAppMurSousPoint(e, m.x, m.y, mur) && EcranVersPlan(e, m.x, m.y, xu, yu)) {
						d.murVise = true;
						d.mur = mur;
						d.murLe = mur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? yu : xu;
						d.murX = m.x;
						d.murY = m.y;
						d.choisie = -1;
						if (d.etape == 2)
							d.etape = 3;
					} else {
						d.murVise = false;
						d.choisie = NkPlanAppPieceSousPoint(e, m.x, m.y);
						d.champPiece = -1;
					}
				}
				// la carte d'aide
				NkPlanFlottant(s, indice, 12.f);
				dl.AddCircleFilled(NkVec2{indice.x + 32.f, indice.y + 28.f}, 16.f, p.accentDoux);
				NkPlanIcone(dl, "souris", NkRect{indice.x + 24.f, indice.y + 20.f, 16.f, 16.f}, p.accentTexte);
				const char *aide = "Clique une pièce pour changer ses cotes ou son type ; « Pièce », en bas, en ajoute une.";
				if (d.etape == 1)
					aide = "Le terrain, la rue et l'emprise des bâtiments. Choisis un niveau à gauche pour dessiner ses pièces.";
				else if (d.etape == 5)
					aide = "La maquette 3D du niveau, coupée à 1,20 m : glisse pour tourner, molette pour rapprocher.";
				else if (d.poser || d.plateau)
					aide = "Choisis une pièce en bas, puis clique où la poser : elle prend sa taille de départ, tu la changeras après.";
				else if (d.etape == 3)
					aide = "Clique un mur, puis choisis ce que tu y mets : une porte ou une fenêtre.";
				(void)Paragraphe(dl, kCorps, indice.x + 60.f, indice.y + 8.f, indice.w - 76.f, aide, p.texte, 2);
				// le plateau des pièces
				if (d.plateau) {
					NkPlanFlottant(s, plat, 12.f);
					NkPlanTexte(dl, kLib, plat.x + 12.f, plat.y + 10.f, "Quelle pièce ajouter ?", p.texte);
					NkPlanTexte(dl, kLeg, plat.x + plat.w - 12.f, plat.y + 12.f, "taille de départ, modifiable", p.discret, 2);
					float32 x = plat.x + 12.f;
					for (nk_int32 k = 0; k < kNbTypes; ++k) {
						const NkRect tp{x, plat.y + 38.f, 128.f, 62.f};
						const bool pris = d.poser && d.typePose == k;
						bool hov = false;
						const NkString id = NkString::Format("dispo.catalogue.%s", kTypes[k].type);
						if (NkPlanZone(s, id.CStr(), tp, &hov)) {
							d.typePose = k;
							d.poser = true;
						}
						dl.AddRectFilled(tp, pris ? p.accentDoux : (hov ? p.eleve : p.carte), 8.f);
						dl.AddRect(tp, pris ? p.accent : p.bord, pris ? 2.f : 1.f, 8.f);
						nk_int64 lx = 0, ly = 0;
						TailleDepart(k, lx, ly);
						dl.AddRectFilled(NkRect{tp.x + 10.f, tp.y + 10.f, 10.f, 10.f}, TeinteType(kTypes[k].type), 3.f);
						NkPlanTexte(dl, kPetitM, tp.x + 10.f, tp.y + 24.f, kTypes[k].libelle, p.texte, 0, tp.w - 16.f);
						NkPlanTexte(dl, kLeg, tp.x + 10.f, tp.y + 42.f, (plan::NkPlanQuartersFr(4 * lx * ly) + " m²").CStr(), p.discret);
						x += 136.f;
					}
				}
				// la carte du mur cliqué : ce qu'on y met
				if (d.murVise) {
					NkPlanFlottant(s, carteMur, 10.f);
					const float32 bw = 110.f;
					if (NkPlanBouton(s, "dispo.mur.porte", NkRect{carteMur.x + 8.f, carteMur.y + 8.f, bw, 32.f}, "Porte", NkPlanGenre::NK_PlanGenre_Primaire, "porte")) {
						if (NkPlanAppAjouterPorte(e, d.mur.sens, d.mur.pos, d.murLe))
							d.murVise = false;
					}
					if (NkPlanBouton(s, "dispo.mur.fenetre", NkRect{carteMur.x + 8.f + bw + 4.f, carteMur.y + 8.f, bw, 32.f}, "Fenêtre", NkPlanGenre::NK_PlanGenre_Secondaire, "fenetre")) {
						if (NkPlanAppAjouterFenetre(e, d.mur.sens, d.mur.pos, d.murLe))
							d.murVise = false;
					}
				}
				// la pièce choisie : ses cotes et son type, dans une carte à droite. Le rang se relit ICI : le clic de cette
				// image a pu le changer (un mur cliqué le met à -1, une pose le met au rang neuf que la vue n'a pas encore).
				// Avant : if (choix) seul, et pieces[-1] lu quand on cliquait un mur avec une pièce choisie (plantage).
				const bool choixDansBornes = d.choisie >= 0 && static_cast<nk_size>(d.choisie) < d.vue.pieces.Size();
				if (choix && !choixDansBornes && Mutation("choix_perime"))
					++d.horsBornes; // la contre-épreuve : l'ancien test aurait lu ici hors du tableau (compté, pas lu)
				if (choix && choixDansBornes) {
					NkPlanFlottant(s, carteChoix, 12.f);
					float32 y = carteChoix.y + 14.f;
					NkPlanTexte(dl, kSous, carteChoix.x + 16.f, y, d.vue.pieces[static_cast<nk_size>(d.choisie)].nom.CStr(), p.texte, 0, carteChoix.w - 32.f);
					y += 34.f;
					BlocPieceChoisie(s, carteChoix.x + 16.f, y, carteChoix.w - 32.f, d, e, true);
				}
				// le message du dernier changement, au-dessus du dock
				if (!e.message.Empty() && !d.plateau) {
					const float32 wm = NkPlanTexteLargeur(kCorps, e.message.CStr()) + 32.f;
					const NkRect tm{t.x + (t.w - wm) * 0.5f, dock.y - 12.f - 44.f, wm, 44.f};
					NkPlanFlottant(s, tm, 10.f);
					NkPlanTexte(dl, kCorps, tm.x + 16.f, tm.y + 12.f, e.message.CStr(), e.message.StartsWith("Refusé") ? p.erreur : p.texte);
				}
				// le dock des outils
				{
					NkPlanFlottant(s, dock, 12.f);
					struct O {
							const char *ic, *lib, *cible;
							nk_int32 genre; // 0 choisir, 1 pièce, 2 porte, 3 fenêtre, 4 gomme
					};
					const O L[] = {{"fleche", "Choisir", "dispo.dock.choisir", 0}, {"piece", "Pièce", "dispo.dock.piece", 1}, {"porte", "Porte", "dispo.dock.porte", 2},
								   {"fenetre", "Fenêtre", "dispo.dock.fenetre", 3}, {"gomme", "Effacer", "dispo.dock.effacer", 4}};
					float32 x = dock.x + 8.f;
					for (int k = 0; k < 5; ++k) {
						const NkRect r{x, dock.y + 8.f, 68.f, 56.f};
						bool actif = false;
						switch (L[k].genre) {
							case 0:
								actif = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Selection && !d.plateau && !d.poser;
								break;
							case 1:
								actif = d.plateau || d.poser;
								break;
							case 2:
								actif = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Porte;
								break;
							case 3:
								actif = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Fenetre;
								break;
							default:
								actif = e.outil == NkPlanAppOutil::NK_PlanAppOutil_Gomme;
								break;
						}
						bool hov = false;
						if (NkPlanZone(s, L[k].cible, r, &hov)) {
							d.murVise = false;
							d.plateau = L[k].genre == 1 ? !d.plateau : false;
							d.poser = false;
							e.outil = L[k].genre == 2   ? NkPlanAppOutil::NK_PlanAppOutil_Porte
									  : L[k].genre == 3 ? NkPlanAppOutil::NK_PlanAppOutil_Fenetre
									  : L[k].genre == 4 ? NkPlanAppOutil::NK_PlanAppOutil_Gomme
														: NkPlanAppOutil::NK_PlanAppOutil_Selection;
							if (L[k].genre == 1 || L[k].genre == 0)
								d.etape = d.etape == 1 || d.etape == 5 ? 2 : d.etape;
							if (L[k].genre == 2 || L[k].genre == 3)
								d.etape = 3;
							e.masse = false;
						}
						if (actif) {
							dl.AddRectFilled(r, p.accentDoux, 8.f);
							dl.AddRect(r, p.accent, 1.f, 8.f);
						} else if (hov) {
							dl.AddRectFilled(r, p.neutreDoux, 8.f);
						}
						const NkColor col = actif ? p.accentTexte : p.discret;
						NkPlanIcone(dl, L[k].ic, NkRect{r.x + 24.f, r.y + 8.f, 20.f, 20.f}, col);
						NkPlanTexte(dl, kLeg, r.x + 34.f, r.y + 34.f, L[k].lib, col, 1);
						x += 72.f;
					}
					NkPlanFiletV(s, x + 4.f, dock.y + 16.f, 40.f);
					x += 16.f;
					const NkRect r{x, dock.y + 8.f, 68.f, 56.f};
					bool hov = false;
					const bool peut = !e.annulations.Empty();
					if (NkPlanZone(s, "dispo.dock.annuler", r, &hov) && peut)
						(void)NkPlanAppAnnuler(e);
					if (hov && peut)
						dl.AddRectFilled(r, p.neutreDoux, 8.f);
					NkPlanIcone(dl, "annuler", NkRect{r.x + 24.f, r.y + 8.f, 20.f, 20.f}, peut ? p.discret : p.inactif);
					NkPlanTexte(dl, kLeg, r.x + 34.f, r.y + 34.f, "Annuler", peut ? p.discret : p.inactif, 1);
				}
				// le zoom
				{
					NkPlanFlottant(s, zoom, 10.f);
					float32 x = zoom.x + 4.f;
					const float32 y = zoom.y + 4.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.moins", NkRect{x, y, 32.f, 32.f}, "moins", false, 16.f))
						e.zoom2D = e.zoom2D / 1.25f < 0.2f ? 0.2f : e.zoom2D / 1.25f;
					x += 34.f;
					NkPlanTexte(dl, kPetitM, x + 24.f, y + 7.f, NkString::Format("%d %%", static_cast<int>(e.zoom2D * 100.f + 0.5f)).CStr(), p.discret, 1);
					x += 50.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.plus", NkRect{x, y, 32.f, 32.f}, "plus", false, 16.f))
						e.zoom2D = e.zoom2D * 1.25f > 20.f ? 20.f : e.zoom2D * 1.25f;
					x += 34.f;
					if (NkPlanBoutonIcone(s, "dispo.zoom.recadrer", NkRect{x, y, 32.f, 32.f}, "recadrer", false, 16.f)) {
						e.zoom2D = 1.f;
						e.panX = e.panY = 0.f;
						e.distance = 0.f;
					}
				}
				if (d.etape != 5)
					BarreIA(s, barre, carte, d, e);
				DessinerEtapes(s, re, d, e);
				DessinerGaucheB(s, rg, d, e);
				// la barre d'état du kit dit aussi l'état de B (sinon elle gardait celui de la disposition d'avant) ; sans
				// elle, B n'a que son message flottant
				if (c.pied)
					DessinerBarreEtat(s, NkRect{0.f, 0.f, 0.f, 0.f}, d, e, c);
			}

			// ── C : PLAN, VOLUME ET RÈGLES ────────────────────────────────────────────────────────────────────────
			void DessinerC(NkPlanSocle &s, const NkRect &zone, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c) {
				NkPlanAppEtat &e = *c.e;
				nkgui::NkGuiContext &ui = *s.ui;
				const NkPlanPalette &p = *s.p;
				nkgui::NkGuiDrawList &dl = s.DL();
				const float32 hEtat = c.pied ? 0.f : 28.f;
				const NkRect rb{zone.x, zone.y, zone.w, 44.f};
				const NkRect rr{zone.x, zone.y + 44.f, 72.f, zone.h - 44.f - hEtat};
				const NkRect rd{zone.x + zone.w - 336.f, zone.y + 44.f, 336.f, zone.h - 44.f - hEtat};
				const NkRect centre{zone.x + 72.f, zone.y + 44.f, zone.w - 72.f - 336.f, zone.h - 44.f - hEtat};
				const NkRect etat{zone.x, zone.y + zone.h - hEtat, zone.w, hEtat};
				// les vues : le plan, le volume, ou les deux côte à côte ; dessous, la barre de commande (la partie IA)
				const NkRect vues{centre.x, centre.y, centre.w, centre.h - 56.f};
				const NkRect commande{centre.x, centre.y + centre.h - 56.f, centre.w, 56.f};
				const NkRect barre{commande.x + 12.f, commande.y + 8.f, commande.w - 24.f, 40.f};
				NkRect vp = vues, vv{0.f, 0.f, 0.f, 0.f};
				if (d.vues == 1) {
					vp.w = math::NkFloor(vues.w * 0.58f);
					vv = NkRect{vues.x + vp.w + 1.f, vues.y, vues.w - vp.w - 1.f, vues.h};
				} else if (d.vues == 2) {
					vp = NkRect{0.f, 0.f, 0.f, 0.f};
					vv = vues;
				}
				const NkRect carte = CarteIA(NkRect{barre.x, barre.y, vp.w > 0.f ? vp.w - 24.f : barre.w, barre.h}, true, d);
				const float32 hn = 8.f + 30.f * static_cast<float32>(d.vue.niveaux.Size());
				const NkRect niveaux{vp.x + 12.f, vp.y + vp.h - 12.f - hn, 216.f, hn};
				if (vp.w > 0.f) {
					const NkRect cartes[] = {niveaux, carte};
					dl.PushClipRect(vp);
					const bool sur = PlanSousCartes(s, vp, d, c, TeintesPapier(p), cartes, 2, false);
					ApercuIA(s, e, d);
					dl.PopClipRect();
					if (e.outil == NkPlanAppOutil::NK_PlanAppOutil_Selection && ClicPlan(ui, d, vp, sur) && !e.masse) {
						d.choisie = NkPlanAppPieceSousPoint(e, ui.input.mousePos.x, ui.input.mousePos.y);
						d.champPiece = -1;
					}
					NordEchelle(s, vp, e, true);
					// les niveaux du bâtiment, en bas à gauche
					NkPlanFlottant(s, niveaux);
					float32 y = niveaux.y + 4.f;
					for (nk_size k = 0; k < d.vue.niveaux.Size(); ++k) {
						const NkPlanAppVueNiveau &nv = d.vue.niveaux[k];
						const NkString id = NkString::Format("dispo.niveau.%d.%d", static_cast<int>(nv.batiment), static_cast<int>(nv.niveau));
						const NkString alt = (nv.z > 0 ? NkString("+") : NkString("")) + NkPlanAppMetres(nv.z);
						if (Ligne(s, id.CStr(), NkRect{niveaux.x + 4.f, y, niveaux.w - 8.f, 30.f}, "niveaux", nullptr, nv.nom.CStr(), alt.CStr(), !e.masse && nv.niveau == e.niveau)) {
							e.niveau = nv.niveau;
							e.masse = false;
							d.choisie = -1;
						}
						y += 30.f;
					}
				}
				if (vv.w > 0.f) {
					NkPlanAppTeintes tv = TeintesPapier(p);
					NkPlanAppEmpreinte empLocal;
					dl.PushClipRect(vv);
					NkPlanAppDessinerVolume(ui, vv, e, tv, c.empVolume ? *c.empVolume : empLocal);
					dl.PopClipRect();
					d.zoneVolume = vv;
					if (d.vues == 1)
						NkPlanFiletV(s, vv.x - 1.f, vv.y, vv.h);
					NkPlanIcone(dl, "cube", NkRect{vv.x + 12.f, vv.y + 14.f, 16.f, 16.f}, p.discret);
					NkPlanTexte(dl, kLeg, vv.x + 34.f, vv.y + 14.f, "Volume · coupe à 1,20 m · glisse pour tourner", p.discret, 0, vv.w - 48.f);
				}
				// le rail des échelles, de la ville à la pièce
				{
					dl.AddRectFilled(rr, p.panneau);
					NkPlanFiletV(s, rr.x + rr.w - 1.f, rr.y, rr.h);
					NkPlanTexte(dl, kLeg, rr.x + rr.w * 0.5f, rr.y + 10.f, "Échelle", p.discret, 1);
					static const char *const kN[] = {"Ville", "Quartier", "Parcelle", "Bâtiment", "Niveau", "Pièce"};
					static const char *const kI[] = {"ville", "quartier", "parcelle", "maison", "niveaux", "pieceSeule"};
					float32 y = rr.y + 34.f;
					for (int k = 0; k < 6; ++k) {
						if (k) {
							dl.AddRectFilled(NkRect{rr.x + rr.w * 0.5f - 0.75f, y, 1.5f, 6.f}, p.bord);
							y += 8.f;
						}
						const NkRect r{rr.x + 6.f, y, 60.f, 54.f};
						const bool dispo = (k == 2 && e.doc.hasTerrain) || k == 3 || k == 4;
						const bool actif = (k == 2 && e.masse) || (k == 4 && !e.masse);
						bool hov = false;
						const NkString id = NkString::Format("dispo.echelle.%d", static_cast<int>(k));
						if (NkPlanZone(s, id.CStr(), r, &hov) && dispo) {
							e.masse = k == 2;
							if (k == 3)
								e.niveau = 0;
						}
						if (actif)
							dl.AddRectFilled(r, p.accentDoux, 8.f);
						else if (hov && dispo)
							dl.AddRectFilled(r, p.neutreDoux, 8.f);
						const NkColor col = actif ? p.accentTexte : (dispo ? p.discret : p.inactif);
						NkPlanIcone(dl, kI[k], NkRect{r.x + 20.f, r.y + 8.f, 20.f, 20.f}, col);
						NkPlanTexte(dl, kLeg, r.x + 30.f, r.y + 32.f, kN[k], actif ? p.texte : col, 1);
						if (hov && !dispo)
							NkPlanBulle(s, r.x + r.w + 6.f, r.y + 12.f, k < 2 ? "À venir : le quartier et la ville (étape 6)" : "À venir : une pièce seule, en grand");
						y += 54.f;
					}
				}
				// la barre d'outils : le fil, les outils, annuler, les vues
				{
					dl.AddRectFilled(rb, p.panneau);
					NkPlanFiletH(s, rb.x, rb.y + rb.h - 1.f, rb.w);
					float32 x = rb.x + 12.f;
					NkPlanIcone(dl, "maison", NkRect{x, rb.y + 14.f, 16.f, 16.f}, p.discret);
					x += 22.f;
					const NkString bat = (e.batiment >= 0 && static_cast<nk_size>(e.batiment) < d.vue.batiments.Size()) ? d.vue.batiments[static_cast<nk_size>(e.batiment)] : NkString("");
					x += NkPlanTexte(dl, kPetitM, x, rb.y + 13.f, bat.CStr(), p.discret) + 6.f;
					NkPlanIcone(dl, "chevron", NkRect{x, rb.y + 14.f, 16.f, 16.f}, p.discret);
					x += 22.f;
					const plan::NkPlanLevel *n = NkPlanAppNiveau(e);
					(void)NkPlanTexte(dl, kPetitF, x, rb.y + 13.f, e.masse ? "Plan de masse" : (n ? n->name.CStr() : ""), p.texte);
					struct O {
							NkPlanAppOutil o;
							const char *ic, *cible;
					};
					const O L[] = {{NkPlanAppOutil::NK_PlanAppOutil_Selection, "fleche", "dispo.outil.selection"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Piece, "piece", "dispo.outil.piece"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Porte, "porte", "dispo.outil.porte"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Fenetre, "fenetre", "dispo.outil.fenetre"},
								   {NkPlanAppOutil::NK_PlanAppOutil_Gomme, "gomme", "dispo.outil.gomme"}};
					const float32 wg = 5.f * 34.f + 4.f;
					const NkRect g{rb.x + (rb.w - wg) * 0.5f - 60.f, rb.y + 7.f, wg, 30.f};
					dl.AddRectFilled(g, p.saisie, 8.f);
					dl.AddRect(g, p.bord, 1.f, 8.f);
					for (int k = 0; k < 5; ++k)
						if (NkPlanBoutonIcone(s, L[k].cible, NkRect{g.x + 2.f + 34.f * static_cast<float32>(k), g.y + 1.f, 32.f, 28.f}, L[k].ic, e.outil == L[k].o, 16.f))
							e.outil = L[k].o;
					const NkRect ga{g.x + g.w + 8.f, g.y, 36.f, 30.f};
					dl.AddRectFilled(ga, p.saisie, 8.f);
					dl.AddRect(ga, p.bord, 1.f, 8.f);
					if (NkPlanBoutonIcone(s, "dispo.annuler", NkRect{ga.x + 2.f, ga.y + 1.f, 32.f, 28.f}, "annuler", false, 16.f) && !e.annulations.Empty())
						(void)NkPlanAppAnnuler(e);
					static const char *const kV[] = {"Plan", "Plan + volume", "Volume"};
					static const char *const kVi[] = {"plan", "plan", "cube"};
					float32 wv = 4.f;
					for (int k = 0; k < 3; ++k)
						wv += 16.f + 6.f + NkPlanTexteLargeur(kPetitM, kV[k]) + 20.f + 2.f;
					const NkRect sv{rb.x + rb.w - 12.f - wv, rb.y + 6.f, wv, 32.f};
					dl.AddRectFilled(sv, p.saisie, 8.f);
					dl.AddRect(sv, p.bord, 1.f, 8.f);
					float32 vx = sv.x + 2.f;
					for (int k = 0; k < 3; ++k) {
						const float32 w = 16.f + 6.f + NkPlanTexteLargeur(kPetitM, kV[k]) + 20.f;
						const NkRect r{vx, sv.y + 2.f, w, 28.f};
						const NkString id = NkString::Format("dispo.vues.%d", static_cast<int>(k));
						if (NkPlanZone(s, id.CStr(), r))
							d.vues = k;
						if (d.vues == k) {
							dl.AddRectFilled(r, p.eleve, 6.f);
							dl.AddRect(r, p.bord, 1.f, 6.f);
						}
						const NkColor col = d.vues == k ? p.texte : p.discret;
						NkPlanIcone(dl, kVi[k], NkRect{r.x + 10.f, r.y + 6.f, 16.f, 16.f}, col);
						NkPlanTexte(dl, kPetitM, r.x + 32.f, r.y + 5.f, kV[k], col);
						vx += w + 2.f;
					}
				}
				// la barre de commande
				dl.AddRectFilled(commande, p.panneau);
				NkPlanFiletH(s, commande.x, commande.y, commande.w);
				BarreIA(s, barre, carte, d, e);
				DessinerRegles(s, rd, d, e);
				DessinerBarreEtat(s, etat, d, e, c);
			}
		} // namespace

		void NkPlanAppDessinerDisposition(nkgui::NkGuiContext &ui, const NkRect &zone, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c,
										  NkPlanAppDispoIntention &sortie) {
			(void)sortie;
			if (!c.e)
				return;
			NkPlanAppEtat &e = *c.e;
			NkPlanAppConstruireVue(e, d.vue);
			SuivreTrace(d, e);
			if (d.choisie >= static_cast<nk_int32>(d.vue.pieces.Size()))
				d.choisie = -1;
			// B est en clair (sa maquette), les autres en sombre neutre
			const bool b = d.disposition == NkPlanAppDisposition::NK_PlanAppDisposition_B;
			const NkPlanPalette pal = b ? NkPlanPaletteClaire() : NkPlanPaletteSombre();
			NkPlanSocle s;
			s.ui = &ui;
			s.p = &pal;
			s.poserCible = c.poserCible;
			s.u = c.u;
			nkgui::NkGuiDrawList &dl = ui.DL();
			dl.PushClipRect(zone);
			dl.AddRectFilled(zone, pal.page);
			if (b || d.disposition == NkPlanAppDisposition::NK_PlanAppDisposition_C) {
				if (b)
					DessinerB(s, zone, d, c);
				else
					DessinerC(s, zone, d, c);
				dl.PopClipRect();
				return;
			}
			const bool regles = d.disposition == NkPlanAppDisposition::NK_PlanAppDisposition_AR;
			const float32 gauche = 232.f, droite = regles ? 336.f : 320.f, etat = c.pied ? 0.f : 28.f;
			const NkRect rg{zone.x, zone.y, gauche, zone.h - etat};
			const NkRect rd{zone.x + zone.w - droite, zone.y, droite, zone.h - etat};
			const NkRect rt{zone.x + gauche, zone.y, zone.w - gauche - droite, zone.h - etat};
			const NkRect rb{zone.x, zone.y + zone.h - etat, zone.w, etat};
			// la toile d'abord (le plan), puis les colonnes : leurs zones passent au-dessus pour la souris
			dl.PushClipRect(rt);
			DessinerToile(s, rt, d, c);
			dl.PopClipRect();
			DessinerGauche(s, rg, d, e, !regles);
			if (regles)
				DessinerRegles(s, rd, d, e);
			else
				DessinerInspecteur(s, rd, d, e);
			DessinerBarreEtat(s, rb, d, e, c);
			dl.PopClipRect();
		}

	} // namespace planapp
} // namespace nkentseu
