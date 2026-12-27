// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/main.cpp — NKPLAN, L'APPLICATION À FENÊTRE (coquille, composants et thème de NKEditorKit).
//
//   - à gauche, « Réglages » : ouvrir et enregistrer un .nkplan (la boîte de fichiers du kit), la vue 2D (un niveau
//     ou le plan de masse), le niveau montré et sa hauteur, l'acrotère des toits plats, le côté de la rue, les
//     chiffres (emprise au nu extérieur, CES, volumes, règles des pièces). Chaque réglage passe par UNE porte
//     (NkPlanAppRegler..., NkPlanAppEtat.h) qui change le document et reconstruit la maquette : le plan et le volume
//     suivent à l'image suivante ;
//   - au centre, « Plan et volume » : le plan 2D (molette : zoom, glisser : déplacer) et le volume 3D (glisser :
//     tourner, molette : rapprocher), voir NkPlanAppVues.h.
//
// Lancement (depuis la racine Nkentseu) : NKPlan.exe [fichier.nkplan] [--backend=<auto|opengl|dx11|software...>].
// Sans fichier : l'exemple livré, un plan INVENTÉ (Applications/NKPlan/exemples/maison_exemple.nkplan).
//
// LA SONDE DES BANCS (NK_PLAN_SONDE=<dossier>, avec NK_FENETRE_CACHEE=1 et NK_SONDE=1 : aucune fenêtre visible, la
// vraie souris n'entre pas) : elle enregistre le plan ouvert et compare les octets (aller-retour), photographie le
// niveau et le plan de masse, change trois réglages par les MÊMES portes que le panneau (acrotère 1,50 m, hauteur du
// premier niveau + 0,50 m, rue à l'est), rephotographie, compare les empreintes du dessin avant et après, enregistre
// le plan changé, le relit et le compare. Tout va dans <dossier>/journal.txt ; la fenêtre se ferme seule.
// (24/12) PUIS LA SOURIS ET LE CLAVIER, par les gestes de NK_EVENEMENTS (rejoués DANS le processus, après
// chaque image ; « @sejour.est-1 » vise un bord de pièce par son nom, NkPlanAppPointNomme) : le banc glisse un mur du
// rez-de-chaussée d'un mètre, vérifie les pièces, les ouvertures et les empreintes, puis enregistre par Ctrl+S et relit
// le fichier. Le banc ouvre une COPIE de l'exemple : Ctrl+S n'écrit jamais dans exemples/.
// =============================================================================
#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKPlanApp/NkPlanAppDispositions.h" // (25/12, dispositions) les quatre dispositions choisies par Rodolf
#include "NKPlanApp/NkPlanAppIA.h"			 // (26/12) NkPlanAppComprendre, pour le banc des phrases
#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanModel.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanShapes.h"
#include "NKWindow/NKWindow.h"
#include "NKWindow/NKMain.h"
#include "NKEditorKit/NkEditorKit.h"
#include "NKEditorKit/NkEditorCanvasRenderer.h"
#include "NKEditorKit/NkBoiteFichiers.h"
#include "NKEditorKit/NkThemeToGui.h"
#include "NKEditorKit/NkEditorScriptEvenements.h" // (24/12) les gestes de la sonde, rejoués dans le processus
#include "NKMemory/NkUniquePtr.h"
#include "NKPlatform/NkEnv.h"
#include "NKCore/Text/NkOutput.h"
#include "NKFileSystem/NkFile.h"

using namespace nkentseu;
using namespace nkentseu::editorkit;

NKENTSEU_DEFINE_APP_DATA(([]() {
	NkAppData d{};
	d.appName = "NKPlan";
	d.appVersion = "0.1.0";
	return d;
})());

namespace {

	struct NkPlanApp {
			NkEditorShell *shell = nullptr;
			planapp::NkPlanAppEtat e;
			planapp::NkPlanAppTeintes teintes;
			planapp::NkPlanAppEmpreinte empPlan, empVolume;
			NkBoiteFichiersEtat boite;
			int boiteBut = 0; ///< 1 : ouvrir ; 2 : enregistrer sous
			// la sonde
			NkString sonde;
			nk_int32 image = 0;
			nk_uint64 avantNiveau = 0, avantMasse = 0, avantVolume = 0, apresNiveau = 0, apresMasse = 0, apresVolume = 0;
			double avantBoites = 0.0, avantAcroteres = 0.0;
			// (26/12, lot 7) la copie d'un niveau : le document et le niveau source d'avant la copie (textes canoniques), et le
			// décalage attendu d'une copie sur un autre bâtiment, lu avant le clic
			NkString texteAvantCopie, texteSource;
			nk_int64 copieDx = 0, copieDy = 0;
			// (24/12) les gestes de NK_EVENEMENTS (souris et clavier rejoués DANS le processus, jamais la vraie
			// souris), et les empreintes avant et après le mur glissé
			NkEditorScriptEvenements script;
			nk_uint64 avantSourisPlan = 0, avantSourisVolume = 0;
			nkgui::NkRect zonePlan{0.f, 0.f, 0.f, 0.f}, zoneVolume{0.f, 0.f, 0.f, 0.f}; ///< les deux vues, à la dernière image
			// (24/12, lot 2) les lignes du panneau que la sonde vise par leur nom (« @outil.porte »,
			// « @niveau.1.0 ») : leur rectangle à l'écran, posé à chaque image, et s'il tient dans la découpe du panneau
			struct Cible {
					NkString nom;
					nkgui::NkRect r{0.f, 0.f, 0.f, 0.f};
					bool visible = false;
			};
			NkVector<Cible> cibles;
			nk_uint64 avantPiecePlan = 0, avantPieceVolume = 0;
			// (25/12, dispositions) la disposition montrée (Origine : l'écran d'avant), le panneau des réglages qu'elle
			// ferme, les polices du socle (chargées à la première image d'une disposition), et la sonde des dispositions
			// (NK_PLAN_DISPO_SONDE : photos et changements de disposition aux images dites par le banc)
			planapp::NkPlanAppDispoEtat dispo;
			NkEditorPanel *panneauReglages = nullptr;
			bool policesSocle = false;
			NkString sondeDispo;
			nk_int32 imageDispo = 0;
			// (26/12) les boutons du fichier au panneau Réglages, en pixels, pour la sonde : le haut d'« Ouvrir... », le
			// rectangle d'« Enregistrer sous... », la limite du contenu et le bord du panneau (le banc regarde la capture
			// entre les deux : rien ne doit y déborder)
			float32 fichierHaut = 0.f, contenuDroit = 0.f, panneauDroit = 0.f;
			nkgui::NkRect sousRect{0.f, 0.f, 0.f, 0.f};
			// (26/12) la sonde de la poignée du volume : la hauteur et les annulations avant le geste, le lacet avant la rotation
			nk_int64 hauteurPoignee = 0;
			nk_int32 annulPoignee = 0;
			float32 lacetPoignee = 0.f;
			// (26/12) la sonde du pousser-tirer : les annulations, la hauteur, la largeur de l'ouverture, l'empreinte du plan
			// avant chaque geste, et l'ouverture tenue
			nk_int32 pousseAnnul = 0;
			nk_int64 pousseH = 0, pousseLargeur = 0;
			nk_uint64 pousseEmp = 0;
			planapp::NkPlanAppOuverture pousseOuverture;
			// (26/12, lot 8) la sonde de l'ouverture tracée sur un mur : les annulations, portes et fenêtres avant le geste
			nk_int32 traceAnnul = 0;
			nk_int32 tracePortes = 0, traceFenetres = 0;
			// (27/12, lot 10) la sonde de l'élévation : les empreintes du plan et du volume avant une pose
			nk_uint64 elevEmpPlan = 0, elevEmpVolume = 0;
	};

	NkPlanApp *gApp = nullptr; ///< pour le résolveur des noms de la sonde (« @sejour.est »)

	/// Le nom du fichier sans son dossier.
	NkString NomCourt(const NkString &chemin) {
		nk_size debut = 0;
		for (nk_size i = 0; i < chemin.Length(); ++i)
			if (chemin[i] == '/' || chemin[i] == '\\')
				debut = i + 1;
		return chemin.SubStr(debut);
	}

	/// Des mètres (un champ du panneau) en unités du plan (0,1 mm), arrondis.
	nk_int64 Unites(float32 metres) {
		return plan::NkPlanRound(static_cast<double>(metres) * 10000.0);
	}

	void Recadrer(planapp::NkPlanAppEtat &e) {
		e.zoom2D = 1.f;
		e.panX = e.panY = 0.f;
		e.distance = 0.f;
	}

	void OuvrirBoite(NkPlanApp &a, int but) {
		a.boiteBut = but;
		const NkString depart = a.e.chemin.Empty() ? NkString("Applications/NKPlan/exemples") : a.e.chemin;
		if (but == 1) {
			a.boite.Ouvrir(NkModeBoiteFichiers::NK_ModeBoiteFichiers_Ouvrir_Fichier, depart.CStr(), "Ouvrir un plan");
		} else {
			const NkString nom = a.e.chemin.Empty() ? NkString("plan.nkplan") : NomCourt(a.e.chemin);
			a.boite.Ouvrir(NkModeBoiteFichiers::NK_ModeBoiteFichiers_Enregistrer, depart.CStr(), "Enregistrer le plan", nom.CStr());
		}
		a.boite.AjouterFiltre("Plans NKPlan (.nkplan)", "nkplan");
		a.boite.AjouterFiltre("Tous les fichiers", "*");
		if (a.shell)
			a.shell->Reveiller(1.f);
	}

	void Enregistrer(NkPlanApp &a) {
		if (a.e.chemin.Empty())
			OuvrirBoite(a, 2);
		else
			(void)planapp::NkPlanAppEnregistrer(a.e, a.e.chemin.CStr());
	}

	/// (24/12, lot 2) Le rectangle de la dernière ligne du panneau, sous un nom que la sonde peut viser.
	void PoserCible(NkPlanApp &a, nkgui::NkGuiContext &ui, const NkString &nom) {
		const nkgui::NkRect r = ui.lastItemRect;
		const nkgui::NkRect d = ui.DL().CurrentClip();
		const bool visible = r.w > 0.f && r.h > 0.f && r.x >= d.x && r.y >= d.y && r.x + r.w <= d.x + d.w + 0.5f && r.y + r.h <= d.y + d.h + 0.5f;
		for (nk_size k = 0; k < a.cibles.Size(); ++k)
			if (a.cibles[k].nom == nom) { // (26/12) .name : faux renommage d'avant la fusion, le champ de Cible est « nom »
				a.cibles[k].r = r;
				a.cibles[k].visible = visible;
				return;
			}
		NkPlanApp::Cible c;
		c.nom = nom;
		c.r = r;
		c.visible = visible;
		a.cibles.PushBack(c);
	}

	void PoserTeintes(NkPlanApp &a) {
		const NkTheme &t = a.shell->KitTheme();
		a.teintes.fond = NkThemeUnpack(t.Get(NkRole::WindowBg));
		a.teintes.panneau = NkThemeUnpack(t.Get(NkRole::PanelBg));
		a.teintes.texte = NkThemeUnpack(t.Get(NkRole::Text));
		a.teintes.texteDoux = NkThemeUnpack(t.Get(NkRole::TextMuted));
		a.teintes.accent = NkThemeUnpack(t.Get(NkRole::AccentUi));
	}

	// ── (25/12, dispositions) LES DISPOSITIONS : le choix, les polices du socle, les cibles de la sonde ────────────
	/// Un composant de la disposition, sous un nom que la sonde peut viser (« @dispo.outil.piece »).
	void CibleDispo(void *u, const char *nom, const nkgui::NkRect &r) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(u);
		const NkString n(nom);
		for (nk_size k = 0; k < a.cibles.Size(); ++k)
			if (a.cibles[k].nom == n) {
				a.cibles[k].r = r;
				a.cibles[k].visible = r.w > 0.f && r.h > 0.f;
				return;
			}
		NkPlanApp::Cible c;
		c.nom = n;
		c.r = r;
		c.visible = r.w > 0.f && r.h > 0.f;
		a.cibles.PushBack(c);
	}

	bool TeleverserPolice(void *u, const nkgui::NkGuiFont &f) {
		NkEditorShell *shell = static_cast<NkEditorShell *>(u);
		return shell && shell->Renderer() && shell->Renderer()->UploadFontGray8(f.TexId(), f.pixels, f.atlasW, f.atlasH);
	}

	bool MutationDispo(const char *nom) {
		const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
		return v != nullptr && NkString(v) == nom;
	}

	/// La porte du menu « Affichage > Disposition » (et de la sonde) : montre la disposition, ferme ou rouvre le panneau
	/// des réglages et la barre d'état du kit, et garde le choix si « garder ».
	void ChoisirDisposition(NkPlanApp &a, planapp::NkPlanAppDisposition d, bool garder) {
		if (!planapp::NkPlanAppDispositionPrete(d) || MutationDispo("menu_debranche"))
			return;
		a.dispo.disposition = d;
		const bool origine = d == planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Origine;
		// le panneau des réglages : retiré de son ancrage hors d'Origine (sa feuille se replie), rouvert en Origine ; la
		// barre de défilement du dock se tait hors d'Origine ; la barre d'état du kit reste, la disposition y écrit
		// (25/12, lot 3) FocusPanel seulement quand le panneau REVIENT (il était fermé par A, B ou C). Au départ en Origine, le
		// panneau est déjà ouvert et la coquille l'ancre à gauche à son premier tour (BootstrapDocking) ; FocusPanel appelé
		// AVANT ce premier tour l'ancrait seul, et les vues arrivaient ensuite en ONGLET à côté de lui (banc 14 : VUES
		// plan=10,76,785,798 au lieu de 330,48,606,826, et les lignes du panneau cachées sous l'onglet « Plan et volume »).
		// Avant :
		//   a.panneauReglages->SetOpen(origine);
		//   if (origine && a.shell)
		//       (void)a.shell->FocusPanel(a.panneauReglages->Title());
		// Contre-épreuve NK_PLAN_APP_MUTATION=reglages_au_depart : FocusPanel comme avant, le banc doit rougir (reglages_a_gauche).
		if (a.panneauReglages) {
			if (!origine && a.shell)
				a.shell->DetachPanel(a.panneauReglages->Title());
			const char *mut = env::GetEnvVar("NK_PLAN_APP_MUTATION");
			const bool commeAvant = mut != nullptr && NkString(mut) == "reglages_au_depart";
			const bool revient = origine && (commeAvant || !a.panneauReglages->IsOpen());
			a.panneauReglages->SetOpen(origine);
			if (revient && a.shell)
				(void)a.shell->FocusPanel(a.panneauReglages->Title());
		}
		if (a.shell) {
			a.shell->SetDockScrollbarVisible(origine);
			if (origine)
				a.shell->SetFooter("", "");
		}
		if (garder)
			(void)planapp::NkPlanAppDispositionEcrire(d);
	}

	/// La disposition choisie, sur tout le panneau du centre (sa découpe), à la place des deux vues d'origine.
	void DessinerDispo(NkPlanApp &a, nkgui::NkGuiContext &ui) {
		if (!a.policesSocle) {
			a.policesSocle = true;
			const nk_int32 n = planapp::NkPlanSoclePolices(ui.font, (ui.font && ui.font->sizeLoaded > 1.f) ? ui.font->sizeLoaded : 14.f,
														   &TeleverserPolice, a.shell);
			if (!a.sondeDispo.Empty())
				(void)NkFile::AppendAllText((a.sondeDispo + "/journal.txt").CStr(), NkString::Format("POLICES socle=%d\n", static_cast<int>(n)).CStr());
		}
		const nkgui::NkRect decoupe = ui.DL().CurrentClip();
		// la hauteur visible est réservée, comme le panneau d'origine : le panneau ne défile pas
		const float32 visible = (decoupe.y + decoupe.h) - ui.layout.cursor.y - 4.f;
		(void)ui.NextItemRect(0.f, visible > 60.f ? visible : 60.f);
		planapp::NkPlanAppDispoCtx c;
		c.e = &a.e;
		c.empPlan = &a.empPlan;
		c.empVolume = &a.empVolume;
		c.poserCible = &CibleDispo;
		c.u = &a;
		c.pied = +[](void *u, const char *g, const char *d) { static_cast<NkPlanApp *>(u)->shell->SetFooter(g, d); };
		planapp::NkPlanAppDispoIntention it;
		planapp::NkPlanAppDessinerDisposition(ui, decoupe, a.dispo, c, it);
		a.zonePlan = a.dispo.zonePlan;
		a.zoneVolume = a.dispo.zoneVolume;
		if (it.ouvrir)
			OuvrirBoite(a, 1);
		if (it.enregistrer)
			Enregistrer(a);
	}

	// ── LE PANNEAU DES RÉGLAGES ───────────────────────────────────────────────────────────────────────────────
	class NkPlanPanneauReglages : public NkEditorPanel {
		public:
			explicit NkPlanPanneauReglages(NkPlanApp &a) : NkEditorPanel("nkplan.reglages", "Réglages", NkEditorDockSide::NK_LEFT), mA(a) {
			}
			void OnUI(NkEditorFrameContext &ec) override {
				nkgui::NkGuiContext &ui = ec.Ui();
				planapp::NkPlanAppEtat &e = mA.e;
				plan::NkPlanDocument &d = e.doc;
				// le fichier
				ec.Text(e.chemin.Empty() ? "Aucun fichier" : NomCourt(e.chemin).CStr());
				if (e.modifie)
					ec.Text("modifié, non enregistré");
				if (ec.Button("Ouvrir..."))
					OuvrirBoite(mA, 1);
				mA.fichierHaut = ui.layout.prevItem.y; // (26/12) pour la sonde
				ui.SameLine();
				if (ec.Button("Enregistrer"))
					Enregistrer(mA);
				// (26/12) « Enregistrer sous... » passe à la ligne quand il ne tient plus à droite d'« Enregistrer » : le
				// bord du panneau le coupait (capture du banc 15). Sa largeur est celle que nkgui::Button lui donne (texte,
				// deux marges, 6 px). Contre-épreuve NK_PLAN_APP_MUTATION=sous_coupe : toujours sur la même ligne.
				// Avant : ui.SameLine(); sans condition.
				{
					const char *sous = "Enregistrer sous...";
					const float32 lSous = ((ui.font && ui.font->Valid()) ? ui.font->MeasureWidth(sous) : 40.f) + ui.theme.framePadX * 2.f + 6.f;
					const float32 reste = (ui.layout.region.x + ui.layout.region.w - ui.layout.padding) -
										  (ui.layout.prevItem.x + ui.layout.prevItem.w + ui.layout.itemSpacingX);
					const char *mut = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					if (lSous <= reste || (mut != nullptr && NkString(mut) == "sous_coupe"))
						ui.SameLine();
				}
				if (ec.Button("Enregistrer sous..."))
					OuvrirBoite(mA, 2);
				mA.sousRect = ui.layout.prevItem; // (26/12) pour la sonde
				mA.panneauDroit = ui.layout.region.x + ui.layout.region.w;
				mA.contenuDroit = mA.panneauDroit - ui.layout.padding;
				// (24/12) le dernier changement (mur glissé, réglage) se défait
				if (!e.annulations.Empty() && ec.Button(NkString::Format("Annuler (%d)", static_cast<int>(e.annulations.Size())).CStr()))
					(void)planapp::NkPlanAppAnnuler(e);
				if (!e.message.Empty())
					nkgui::TextWrapped(ui, e.message.CStr());
				if (!e.ouvert)
					return;
				ec.Separator();
				// la vue 2D
				ec.Text("Vue 2D");
				if (nkgui::Selectable(ui, "Le niveau choisi", !e.masse))
					e.masse = false;
				if (d.hasTerrain && nkgui::Selectable(ui, "Le plan de masse", e.masse))
					e.masse = true;
				if (ec.Button("Recadrer les vues"))
					Recadrer(e);
				// (24/12) ce que fait la souris sur le plan
				// (24/12, lot 2) l'aide suit l'outil ; avant, une seule phrase :
				//   "Sur le plan : glisser un mur le déplace (pas de 5 cm), les pièces voisines et les ouvertures suivent ; "
				//   "glisser ailleurs déplace la vue ; molette : zoom. Sur le volume : glisser pour tourner."
				ec.Separator();
				ec.Text("Outil de la souris sur le plan");
				// (25/12, lot 3) un cinquième outil, Pièce ; avant : quatre lignes (Sélection, Porte, Fenêtre, Gomme)
				// (26/12) 6e outil : Pousser-tirer (sur le volume) ; avant, 5 lignes
				static const char *const kOutils[] = {"Sélection##outil_selection", "Porte##outil_porte", "Fenêtre##outil_fenetre", "Gomme##outil_gomme",
													  "Pièce##outil_piece",			"Pousser-tirer##outil_pousser"};
				static const char *const kCibles[] = {"outil.selection", "outil.porte", "outil.fenetre", "outil.gomme", "outil.piece", "outil.pousser"};
				for (nk_uint8 k = 0; k < 6; ++k) {
					const planapp::NkPlanAppOutil o = static_cast<planapp::NkPlanAppOutil>(k);
					if (nkgui::Selectable(ui, kOutils[k], e.outil == o))
						e.outil = o;
					PoserCible(mA, ui, NkString(kCibles[k]));
				}
				static const char *const kAides[] = {
					("Glisser un mur le déplace, les pièces voisines et les ouvertures suivent ; glisser l'intérieur d'une pièce la "
					 "déplace tout entière, ses fenêtres et ses portes vers le dehors avec elle (pas de 5 cm, plus gros de loin)."),
					// (26/12, lot 8) le tracé sur la face d'un mur du volume ; avant, la première phrase seule :
					//   "Cliquer un mur y pose une porte de 0,90 m (entre les deux pièces, ou vers le dehors)."
					//   "Cliquer un mur extérieur y pose une fenêtre de 1,20 m (allège 0,90 m, hauteur 1,30 m)."
					("Cliquer un mur y pose une porte de 0,90 m (entre les deux pièces, ou vers le dehors). Sur le volume : appuyer sur "
					 "la face d'un mur et glisser trace sa largeur (pas de 5 cm, hauteur 2,10 m), cotes en direct ; Échap abandonne."),
					("Cliquer un mur extérieur y pose une fenêtre de 1,20 m (allège 0,90 m, hauteur 1,30 m). Sur le volume : appuyer sur "
					 "la face d'un mur et glisser trace son rectangle (pas de 5 cm), avec ses cotes depuis les bouts du mur et le sol."),
					// (25/12, lot 3) la gomme retire aussi une pièce ; avant : "Cliquer une porte ou une fenêtre la retire."
					"Cliquer une porte ou une fenêtre la retire ; cliquer l'intérieur d'une pièce la retire, avec ses ouvertures.",
					// (26/12, lot 4) la longueur tapée et Maj ; avant : la première phrase seule
					("Tracer un rectangle hors des pièces ajoute une pièce (pas de 5 cm, 0,50 m de côté au moins). En tenant le coin : "
					 "taper la largeur, puis « ; », Tab ou Entrée et la profondeur, puis Entrée ; Maj fige la première dimension ; "
					 "Échap abandonne. Un double-clic dans une zone vide fermée par des murs la remplit d'une pièce."),
					("Sur le volume : glisser une face (un mur, le plafond, le sol, le bord d'une porte ou d'une fenêtre) la pousse ou la "
					 "tire, au pas de 5 cm ; taper une longueur pendant le geste puis Entrée la donne exactement ; Échap abandonne. "
					 "Sur le plan, il fait comme Sélection.")};
				nkgui::TextWrapped(ui, kAides[static_cast<nk_size>(e.outil)]);
				// (26/12, lot 5) LE MUR CHOISI (un clic sur un mur, Sélection) : la commande « Doubler le mur »
				// les boutons se suivent sur une ligne tant qu'ils tiennent (le panneau ne défile pas au banc : les
				// derniers boutons d'une colonne sortaient de la fenêtre, essai 7) ; le texte avant « ## » seul compte
				// (27/12, lot 10) définie ici, avant le mur choisi (son bouton « Vue de face ») ; elle était plus bas, dans la copie
				// d'un niveau, qui s'en sert toujours
				auto aLaSuite = [&](const char *lib) {
					nk_size n = 0;
					while (lib[n] && !(lib[n] == '#' && lib[n + 1] == '#'))
						++n;
					const NkString vu = NkString(lib).SubStr(0, n);
					const float32 l = ((ui.font && ui.font->Valid()) ? ui.font->MeasureWidth(vu.CStr()) : 40.f) + ui.theme.framePadX * 2.f + 6.f;
					const float32 reste = (ui.layout.region.x + ui.layout.region.w - ui.layout.padding) -
										  (ui.layout.prevItem.x + ui.layout.prevItem.w + ui.layout.itemSpacingX);
					if (l <= reste)
						ui.SameLine();
				};
				// (27/12, lot 10) le texte dit aussi la vue de face (double-clic sur le mur, ou le bouton) ; avant : « ... puis Entrée. »
				if (e.murChoisi) {
					nkgui::TextWrapped(ui, (NkString("Mur choisi : ") + planapp::NkPlanAppMetres(e.choisi.a - e.choisi.de) +
											" m. Taper la distance (la souris sur le plan) puis Entrée ; double-clic : sa vue de face.")
											   .CStr());
					nk_int64 distance = 10000; // 1 m tant que rien n'est tapé
					double saisie = 0.0, rang = 1.0;
					bool virgule = false;
					for (nk_size q = 0; q < e.doubleSaisie.Length(); ++q) {
						const char ch = e.doubleSaisie.CStr()[q];
						if (ch == ',')
							virgule = true;
						else if (virgule)
							saisie += static_cast<double>(ch - '0') * (rang *= 0.1);
						else
							saisie = saisie * 10.0 + static_cast<double>(ch - '0');
					}
					if (!e.doubleSaisie.Empty())
						distance = plan::NkPlanRound(saisie * 10000.0);
					const bool doubler = ec.Button((NkString("Doubler le mur (") + planapp::NkPlanAppMetres(distance) + " m)##mur_doubler").CStr());
					PoserCible(mA, ui, NkString("mur.doubler"));
					// (27/12, lot 10) LA VUE DE FACE du mur choisi, sur la même ligne si elle y tient ; le mur reste choisi
					{
						const char *lib = "Vue de face##mur_elevation";
						aLaSuite(lib);
						const bool face = ec.Button(lib);
						PoserCible(mA, ui, NkString("mur.elevation"));
						if (face) {
							const planapp::NkPlanAppMur choisi = e.choisi;
							(void)planapp::NkPlanAppOuvrirElevation(e, choisi, 1, "panneau");
						}
					}
					if (doubler) {
						const planapp::NkPlanAppMur choisi = e.choisi;
						e.murChoisi = !planapp::NkPlanAppDoublerMur(e, choisi, distance);
					}
				}
				// (26/12, lot 6) LA HAUTEUR DU MUR CHOISI : muret, garde-corps, mur plus haut ; le mur reste choisi
				if (e.murChoisi) {
					const planapp::NkPlanAppMur choisi = e.choisi;
					const plan::NkPlanLevel *niv = planapp::NkPlanAppNiveau(e);
					const nk_int64 propre = planapp::NkPlanAppHauteurMur(e, choisi);
					float32 h = static_cast<float32>(propre ? propre : (niv ? niv->h : 0)) / 10000.f;
					nk_int64 voulue = -1;
					if (nkgui::InputFloat(ui, "Hauteur du mur (m)", h, 0.05f, 0.2f, 8.f))
						voulue = Unites(h);
					const bool muret = ec.Button("Muret (1,00 m)##mur_muret");
					PoserCible(mA, ui, NkString("mur.muret"));
					const bool usage = ec.Button("Hauteur du niveau##mur_usage");
					PoserCible(mA, ui, NkString("mur.usage"));
					voulue = muret ? 10000 : (usage ? 0 : voulue);
					if (voulue >= 0 && planapp::NkPlanAppReglerHauteurMur(e, choisi, voulue))
						e.choisiRevision = e.revision;
				}
				nkgui::TextWrapped(ui, "Glisser ailleurs déplace la vue ; molette : zoom. Sur le volume : glisser pour tourner. Ctrl+Z annule.");
				ec.Separator();
				// les niveaux, et la hauteur du niveau montré
				ec.Text("Niveaux");
				for (nk_size b = 0; b < d.buildings.Size(); ++b)
					for (nk_size n = 0; n < d.buildings[b].levels.Size(); ++n) {
						const NkString lib = NkString::Format("%s · %s##niv%d_%d", d.buildings[b].name.CStr(), d.buildings[b].levels[n].name.CStr(),
															  static_cast<int>(b), static_cast<int>(n));
						const bool choisi = !e.masse && static_cast<nk_int32>(b) == e.batiment && static_cast<nk_int32>(n) == e.niveau;
						if (nkgui::Selectable(ui, lib.CStr(), choisi)) {
							e.batiment = static_cast<nk_int32>(b);
							e.niveau = static_cast<nk_int32>(n);
							e.masse = false;
						}
						PoserCible(mA, ui, NkString::Format("niveau.%d.%d", static_cast<int>(b), static_cast<int>(n))); // (24/12)
					}
				if (const plan::NkPlanLevel *niv = planapp::NkPlanAppNiveau(e)) {
					float32 h = static_cast<float32>(niv->h) / 10000.f;
					if (nkgui::InputFloat(ui, "Hauteur du niveau (m)", h, 0.05f, 2.f, 8.f))
						(void)planapp::NkPlanAppReglerHauteurNiveau(e, static_cast<nk_size>(e.batiment), static_cast<nk_size>(e.niveau),
																	Unites(h));
				}
				// (26/12, lot 7) LA COPIE DU NIVEAU MONTRÉ : au-dessus (les niveaux du dessus montent), dans un bâtiment neuf
				// (décalé : 3 m à l'est de tout ce qui est bâti tant que rien n'est tapé), ou sur un autre bâtiment (au-dessus de
				// son niveau le plus haut, coin bas-gauche calé sur le sien). La copie devient le niveau montré.
				if (planapp::NkPlanAppNiveau(e) && !e.masse) {
					const nk_size bat = static_cast<nk_size>(e.batiment), niv = static_cast<nk_size>(e.niveau);
					// (27/12, lot 10) aLaSuite est définie plus haut (avant le mur choisi) ; elle était ici, à l'identique
					ec.Text("Copier ce niveau :");
					const bool dessus = ec.Button("Au-dessus##niv_copier_dessus");
					PoserCible(mA, ui, NkString("niveau.copier"));
					aLaSuite("Bâtiment neuf##niv_copier_neuf");
					const bool neuf = ec.Button("Bâtiment neuf##niv_copier_neuf");
					PoserCible(mA, ui, NkString("niveau.neuf"));
					nk_int32 sur = -1;
					bool premier = true;
					for (nk_size b = 0; b < d.buildings.Size(); ++b) {
						if (b == bat)
							continue;
						// l'identifiant, court, plutôt que le nom (un nom long sortirait du panneau)
						const NkString lib = NkString("Sur « ") + d.buildings[b].id + NkString::Format(" »##niv_copier_sur%d", static_cast<int>(b));
						if (!premier)
							aLaSuite(lib.CStr());
						premier = false;
						if (ec.Button(lib.CStr()))
							sur = static_cast<nk_int32>(b);
						PoserCible(mA, ui, NkString::Format("niveau.sur.%d", static_cast<int>(b)));
					}
					// le décalage du bâtiment neuf, sous les boutons
					if (!e.decalageTape)
						planapp::NkPlanAppDecalageNeuf(e, bat, niv, e.decalageX, e.decalageY);
					float32 dxm = static_cast<float32>(e.decalageX) / 10000.f, dym = static_cast<float32>(e.decalageY) / 10000.f;
					if (nkgui::InputFloat(ui, "Neuf : décalage x (m)", dxm, 0.5f, -500.f, 500.f))
						e.decalageX = Unites(dxm), e.decalageTape = true;
					if (nkgui::InputFloat(ui, "Neuf : décalage y (m)", dym, 0.5f, -500.f, 500.f))
						e.decalageY = Unites(dym), e.decalageTape = true;
					if (dessus) {
						(void)planapp::NkPlanAppDupliquerNiveau(e, bat, niv, bat, 0, 0);
					} else if (neuf) {
						if (planapp::NkPlanAppDupliquerNiveau(e, bat, niv, d.buildings.Size(), e.decalageX, e.decalageY))
							e.decalageTape = false;
					} else if (sur >= 0) {
						nk_int64 dx = 0, dy = 0;
						if (planapp::NkPlanAppDecalageSur(e, bat, niv, static_cast<nk_size>(sur), dx, dy))
							(void)planapp::NkPlanAppDupliquerNiveau(e, bat, niv, static_cast<nk_size>(sur), dx, dy);
					}
				}
				ec.Separator();
				// l'acrotère des toits plats
				ec.Text("Acrotère des toits plats");
				bool regle = d.hasParapet;
				if (ec.Checkbox("Hauteur écrite dans le plan", regle))
					(void)planapp::NkPlanAppReglerAcrotere(e, regle, regle ? plan::NK_PLAN_PARAPET_HEIGHT : 0);
				if (d.hasParapet) {
					float32 h = static_cast<float32>(d.parapetHeight) / 10000.f;
					if (nkgui::InputFloat(ui, "Hauteur de l'acrotère (m)", h, 0.05f, 0.f, 3.f))
						(void)planapp::NkPlanAppReglerAcrotere(e, true, Unites(h));
				} else {
					ec.Text("0,50 m par défaut (0 : aucun acrotère)");
				}
				// le côté de la rue
				if (d.hasTerrain) {
					ec.Separator();
					ec.Text("Côté de la rue");
					const NkString c = d.terrain.streetSide.Empty() ? NkString("sud") : d.terrain.streetSide;
					static const char *kCotes[4] = {"sud", "nord", "est", "ouest"};
					for (const char *k : kCotes)
						if (nkgui::Selectable(ui, NkString::Format("Rue au %s##rue_%s", k, k).CStr(), c == k))
							(void)planapp::NkPlanAppReglerCoteRue(e, k);
				}
				// les chiffres
				ec.Separator();
				ec.Text("Chiffres");
				ec.Text((NkString("Emprise au sol : ") + plan::NkPlanQuartersFr(e.empriseTotale) + " m²").CStr());
				if (d.hasTerrain)
					ec.Text((NkString("CES : ") + planapp::NkPlanAppMetres(e.ces)).CStr());
				ec.Text(NkString::Format("Volume des boîtes : %.2f m³", e.volumeBoites).CStr());
				ec.Text(NkString::Format("Volume des acrotères : %.2f m³", e.volumeAcrotere).CStr());
				ec.Text(NkString::Format("%d boîtes, %d solides", static_cast<int>(e.maquette.boxes.Size()), static_cast<int>(e.solides)).CStr());
				nkgui::TextWrapped(ui, e.regles.CStr());
			}

		private:
			NkPlanApp &mA;
	};

	// ── LE PANNEAU DES VUES ───────────────────────────────────────────────────────────────────────────────────
	class NkPlanPanneauVues : public NkEditorPanel {
		public:
			explicit NkPlanPanneauVues(NkPlanApp &a) : NkEditorPanel("nkplan.vues", "Plan et volume", NkEditorDockSide::NK_CENTER), mA(a) {
			}
			void OnUI(NkEditorFrameContext &ec) override {
				nkgui::NkGuiContext &ui = ec.Ui();
				PoserTeintes(mA);
				// (25/12, dispositions) hors d'« Origine », la disposition choisie occupe tout le panneau
				if (mA.dispo.disposition != planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Origine) {
					DessinerDispo(mA, ui);
					return;
				}
				// (24/12) LA HAUTEUR QUI SE VOIT. La région d'un panneau ancré qui défile mesure 1 000 000 px de
				// haut : AvailHeight seul donnait un cadre d'un million de pixels, le plan et le volume centrés à y = 500 000,
				// hors de l'écran (capture pendant_souris.bmp du premier banc : les deux vues vides). On la coupe par le
				// rectangle de découpe, comme NKCode (Panels.h) et NKCharacterStudio (NkCsfPanneaux.cpp). Avant :
				//   const float32 h = ui.AvailHeight();
				// Contre-épreuve NK_PLAN_APP_MUTATION=hauteur_brute : la hauteur d'avant, le banc doit rougir (VUES dedans=0).
				float32 h = ui.AvailHeight();
				const nkgui::NkRect decoupe = ui.DL().CurrentClip();
				const float32 visible = (decoupe.y + decoupe.h) - ui.layout.cursor.y - 4.f;
				static const bool hauteurBrute = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr && NkString(v) == "hauteur_brute";
				}();
				if (visible > 1.f && visible < h && !hauteurBrute)
					h = visible;
				const nkgui::NkRect r = ui.NextItemRect(0.f, h > 60.f ? h : 60.f);
				const float32 w2 = r.w * 0.56f;
				const nkgui::NkRect gauche{r.x, r.y, w2 - 3.f, r.h};
				const nkgui::NkRect droite{r.x + w2 + 3.f, r.y, r.w - w2 - 3.f, r.h};
				mA.zonePlan = gauche;
				mA.zoneVolume = droite;
				planapp::NkPlanAppDessinerPlan(ui, gauche, mA.e, mA.teintes, mA.empPlan);
				planapp::NkPlanAppDessinerVolume(ui, droite, mA.e, mA.teintes, mA.empVolume);
			}

		private:
			NkPlanApp &mA;
	};

	// ── LE MENU, LA SURCOUCHE (la boîte de fichiers), LES COMMANDES ─────────────────────────────────────────────
	void NkPlanMenus(NkEditorFrameContext &ec, void *user) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		nkgui::NkGuiContext &ui = ec.Ui();
		if (nkgui::BeginMenu(ui, "Fichier")) {
			if (nkgui::MenuItem(ui, "Ouvrir...", "Ctrl+O"))
				OuvrirBoite(a, 1);
			if (nkgui::MenuItem(ui, "Enregistrer", "Ctrl+S", a.e.ouvert))
				Enregistrer(a);
			if (nkgui::MenuItem(ui, "Enregistrer sous...", nullptr, a.e.ouvert))
				OuvrirBoite(a, 2);
			if (nkgui::MenuItem(ui, "Quitter"))
				a.shell->RequestClose();
			nkgui::EndMenu(ui);
		}
		if (nkgui::BeginMenu(ui, "Édition")) { // (24/12)
			if (nkgui::MenuItem(ui, "Annuler", "Ctrl+Z", !a.e.annulations.Empty()))
				(void)planapp::NkPlanAppAnnuler(a.e);
			nkgui::EndMenu(ui);
		}
		if (nkgui::BeginMenu(ui, "Affichage")) {
			if (nkgui::MenuItem(ui, "Le niveau choisi", nullptr, true, !a.e.masse))
				a.e.masse = false;
			if (nkgui::MenuItem(ui, "Le plan de masse", nullptr, a.e.doc.hasTerrain, a.e.masse))
				a.e.masse = true;
			if (nkgui::MenuItem(ui, "Recadrer les vues"))
				Recadrer(a.e);
			// (25/12, dispositions) les dispositions de l'écran ; le choix est gardé (%USERPROFILE%/.nkplan_reglages.cfg)
			for (nk_size k = 0; k < static_cast<nk_size>(planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Nombre); ++k) {
				const planapp::NkPlanAppDisposition d = static_cast<planapp::NkPlanAppDisposition>(k);
				const NkString lib = NkString("Disposition : ") + planapp::NkPlanAppDispositionNom(d);
				if (nkgui::MenuItem(ui, lib.CStr(), nullptr, planapp::NkPlanAppDispositionPrete(d), a.dispo.disposition == d))
					ChoisirDisposition(a, d, true);
			}
			nkgui::EndMenu(ui);
		}
	}

	void NkPlanSurcouche(NkEditorFrameContext &ec, void *user) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		if (!a.boite.ouverte || ec.ui == nullptr)
			return;
		(void)NkBoiteFichiersDessiner(ec.Ui(), a.boite, NkBoiteFichiersStyleDepuisTheme(a.shell->KitTheme()));
		if (a.boite.annulee)
			a.boite.annulee = false;
		if (!a.boite.confirmee)
			return;
		a.boite.confirmee = false;
		if (a.boite.resultats.Empty())
			return;
		const NkString chemin = a.boite.resultats[0];
		if (a.boiteBut == 1 && planapp::NkPlanAppOuvrir(a.e, chemin.CStr()))
			Recadrer(a.e);
		else if (a.boiteBut == 2)
			(void)planapp::NkPlanAppEnregistrer(a.e, chemin.CStr());
		a.boiteBut = 0;
	}

	// ── LA SONDE ──────────────────────────────────────────────────────────────────────────────────────────────
	void Journal(NkPlanApp &a, const NkString &ligne) {
		const NkString chemin = a.sonde + "/journal.txt";
		(void)NkFile::AppendAllText(chemin.CStr(), (ligne + "\n").CStr());
	}

	NkString Photo(NkPlanApp &a, const char *nom) {
		const NkString chemin = a.sonde + "/" + nom;
		const bool ok = a.shell->Renderer() && a.shell->Renderer()->CaptureNext(chemin.CStr());
		return NkString::Format("CAPTURE %s %s", nom, ok ? "demandee" : "refusee");
	}

	NkString Chiffres(const NkPlanApp &a) {
		return NkString::Format("boites=%.6f acroteres=%.6f emprise=%lld ces=%lld primitives_plan=%d primitives_volume=%d", a.e.volumeBoites,
								a.e.volumeAcrotere, static_cast<long long>(a.e.empriseTotale), static_cast<long long>(a.e.ces), a.empPlan.primitives,
								a.empVolume.primitives);
	}

	/// (27/12, lot 10) L'ÉLÉVATION vue par la sonde : d'où elle a été ouverte, le mur, le côté regardé, le sens de l'écran MESURÉ
	/// (+1 : le bout « a » du mur est à droite du bout « de », par la porte des points de l'élévation), le niveau, la longueur, la
	/// hauteur du niveau, les ouvertures qu'elle a DESSINÉES (« f:centre,largeur,allège,hauteur » ou « p:… », dans l'ordre du
	/// dessin) et les axes des niveaux voisins dessinés en repère.
	NkString LigneElevation(const planapp::NkPlanAppEtat &e) {
		const planapp::NkPlanAppElevation &v = e.elev;
		const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
		NkString liste;
		for (nk_int32 k = 0; k < v.ouvertures && k < planapp::NK_PLAN_APP_ELEV_OUVERTURES_MAX; ++k) {
			const planapp::NkPlanAppOuvertureElev &d = v.dessinees[static_cast<nk_size>(k)];
			if (!liste.Empty())
				liste += ";";
			liste += NkString::Format("%s:%lld,%lld,%lld,%lld", d.porte ? "p" : "f", static_cast<long long>((d.u0 + d.u1) / 2), static_cast<long long>(d.u1 - d.u0),
									  static_cast<long long>(d.z0), static_cast<long long>(d.z1 - d.z0));
		}
		float32 xd = 0.f, yd = 0.f, xa = 0.f, ya = 0.f;
		int droite = 0;
		if (planapp::NkPlanAppPointElevation(e, static_cast<double>(v.mur.de) / 10000.0, 0.0, xd, yd) &&
			planapp::NkPlanAppPointElevation(e, static_cast<double>(v.mur.a) / 10000.0, 0.0, xa, ya))
			droite = xa > xd ? 1 : -1;
		return NkString::Format("ouverte=%d par=%s mur=%s,%lld,%lld,%lld cote=%d droite=%d vue=%d.%d longueur=%lld hauteur=%lld ouvertures=%d liste=%s reperes=%d",
								v.ouverte ? 1 : 0, v.par.Empty() ? "aucun" : v.par.CStr(), v.mur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h",
								static_cast<long long>(v.mur.pos), static_cast<long long>(v.mur.de), static_cast<long long>(v.mur.a), static_cast<int>(v.cote), droite,
								static_cast<int>(e.batiment), static_cast<int>(e.niveau), static_cast<long long>(v.mur.a - v.mur.de), static_cast<long long>(n ? n->h : -1),
								static_cast<int>(v.ouvertures), liste.Empty() ? "aucune" : liste.CStr(), static_cast<int>(v.reperes));
	}

	/// (27/12, lot 10) La dernière fenêtre du niveau montré se retrouve-t-elle PAREIL dans le plan et dans le volume ? Le plan :
	/// la porte de la souris (NkPlanAppOuvertureSousPoint) au point nommé « pointPlan » la trouve, et c'est elle (même ligne, même
	/// centre, même largeur) ; le volume : la maquette (que le volume dessine) a son vitrage sur ce mur, au rang du niveau montré,
	/// dans la largeur de la fenêtre (ses bornes, en unités, au-dessus du sol du niveau).
	NkString PareilPlanVolume(const planapp::NkPlanAppEtat &e, const char *pointPlan) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
		if (!n || n->windows.Empty())
			return NkString("plan=0 volume=0 vitrage=aucun");
		const plan::NkPlanWindow &f = n->windows[n->windows.Size() - 1];
		float32 px = 0.f, py = 0.f;
		planapp::NkPlanAppOuverture o;
		bool vuPlan = false;
		if (planapp::NkPlanAppPointNomme(e, pointPlan, px, py) && planapp::NkPlanAppOuvertureSousPoint(e, px, py, o) && o.trouve && !o.porte &&
			o.indice < n->windows.Size()) {
			const plan::NkPlanWindow &g = n->windows[o.indice];
			vuPlan = g.orientation == f.orientation && g.pos == f.pos && g.center == f.center && g.width == f.width;
		}
		const nk_int32 rang = planapp::NkPlanAppRangNiveau(e);
		const bool vert = f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
		const nk_int64 axe2 = 2 * f.pos, b0 = 2 * (f.center - f.width / 2), b1 = 2 * (f.center + f.width / 2);
		nk_int32 vitrages = 0;
		nk_int64 v0 = 0, v1 = 0, w0 = 0, w1 = 0;
		for (nk_size i = 0; i < e.maquette.boxes.Size(); ++i) {
			const plan::NkPlanBox &b = e.maquette.boxes[i];
			const nk_int64 n0 = vert ? b.x0 : b.y0, n1 = vert ? b.x1 : b.y1, l0 = vert ? b.y0 : b.x0, l1 = vert ? b.y1 : b.x1;
			if (b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing || b.level != rang || n0 < axe2 - 4000 || n1 > axe2 + 4000 || l0 < b0 || l1 > b1)
				continue;
			if (vitrages == 0) {
				v0 = l0 / 2, v1 = l1 / 2;
				w0 = b.z0 / 2 - n->z, w1 = b.z1 / 2 - n->z;
			}
			++vitrages;
		}
		return NkString::Format("plan=%d volume=%d vitrage=%lld,%lld,%lld,%lld", vuPlan ? 1 : 0, static_cast<int>(vitrages), static_cast<long long>(v0),
								static_cast<long long>(v1), static_cast<long long>(w0), static_cast<long long>(w1));
	}

	/// (26/12, lot 7) Le texte canonique d'un niveau seul (un document d'un bâtiment, d'un niveau), id, noms et z mis à part :
	/// deux niveaux identiques à cela près ont le même texte.
	NkString TexteNiveau(const plan::NkPlanDocument &d, const plan::NkPlanLevel &n) {
		plan::NkPlanDocument seul;
		seul.version = d.version;
		seul.exteriorWall = d.exteriorWall;
		seul.interiorWall = d.interiorWall;
		plan::NkPlanBuilding b;
		b.id = "b";
		b.name = "b";
		b.levels.PushBack(n);
		b.levels[0].id = "n";
		b.levels[0].name = "n";
		b.levels[0].shortName = "n";
		b.levels[0].z = 0;
		seul.buildings.PushBack(b);
		return plan::NkPlanWrite(seul);
	}

	/// (26/12, lot 7) La copie « c » est-elle la source « s » décalée de (dx, dy) EXACTEMENT, champ par champ ? Ce calcul
	/// est celui de la sonde, écrit à part de la porte (NkPlanAppDupliquerNiveau) : il rend la première liste fautive, vide
	/// si tout tombe juste.
	NkString FauteDecalage(const plan::NkPlanLevel &s, const plan::NkPlanLevel &c, nk_int64 dx, nk_int64 dy) {
		if (s.rooms.Size() != c.rooms.Size())
			return "pieces";
		for (nk_size i = 0; i < s.rooms.Size(); ++i) {
			const plan::NkPlanRoom &p = s.rooms[i], &q = c.rooms[i];
			if (!(p.id == q.id) || p.rects.Size() != q.rects.Size() || p.hasLabel != q.hasLabel)
				return "pieces";
			for (nk_size k = 0; k < p.rects.Size(); ++k)
				if (q.rects[k].x0 != p.rects[k].x0 + dx || q.rects[k].x1 != p.rects[k].x1 + dx || q.rects[k].y0 != p.rects[k].y0 + dy ||
					q.rects[k].y1 != p.rects[k].y1 + dy)
					return "rects";
			if (p.hasLabel && (q.label.x != p.label.x + dx || q.label.y != p.label.y + dy))
				return "etiquettes";
		}
		if (s.doors.Size() != c.doors.Size())
			return "portes";
		for (nk_size i = 0; i < s.doors.Size(); ++i) {
			const plan::NkPlanDoor &p = s.doors[i], &q = c.doors[i];
			const bool v = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			if (p.orientation != q.orientation || q.pos != p.pos + (v ? dx : dy) || q.center != p.center + (v ? dy : dx) || q.width != p.width)
				return "portes";
		}
		if (s.windows.Size() != c.windows.Size())
			return "fenetres";
		for (nk_size i = 0; i < s.windows.Size(); ++i) {
			const plan::NkPlanWindow &p = s.windows[i], &q = c.windows[i];
			const bool v = p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			if (p.orientation != q.orientation || q.pos != p.pos + (v ? dx : dy) || q.center != p.center + (v ? dy : dx) || q.width != p.width ||
				q.sill != p.sill || q.height != p.height)
				return "fenetres";
		}
		if (s.solidWalls.Size() != c.solidWalls.Size())
			return "pleins";
		for (nk_size i = 0; i < s.solidWalls.Size(); ++i)
			if (c.solidWalls[i].pos != s.solidWalls[i].pos + (s.solidWalls[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? dx : dy))
				return "pleins";
		if (s.dimensions.Size() != c.dimensions.Size())
			return "cotes";
		for (nk_size i = 0; i < s.dimensions.Size(); ++i)
			if (c.dimensions[i].a.x != s.dimensions[i].a.x + dx || c.dimensions[i].a.y != s.dimensions[i].a.y + dy || c.dimensions[i].b.x != s.dimensions[i].b.x + dx ||
				c.dimensions[i].b.y != s.dimensions[i].b.y + dy)
				return "cotes";
		if (s.shapes.Size() != c.shapes.Size())
			return "formes";
		for (nk_size i = 0; i < s.shapes.Size(); ++i) {
			const plan::NkPlanShape &f = s.shapes[i], &g = c.shapes[i];
			if (f.kind != g.kind || f.r != g.r || f.r2 != g.r2 || f.a0 != g.a0 || f.a1 != g.a1 || f.points.Size() != g.points.Size())
				return "formes";
			for (nk_size k = 0; k < f.points.Size(); ++k)
				if (g.points[k].x != f.points[k].x + dx || g.points[k].y != f.points[k].y + dy)
					return "formes_points";
			const bool toit = f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof || f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof ||
							  f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof;
			const bool poly = f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
			if (toit && (g.rect.x0 != f.rect.x0 + dx || g.rect.x1 != f.rect.x1 + dx || g.rect.y0 != f.rect.y0 + dy || g.rect.y1 != f.rect.y1 + dy))
				return "formes_toits";
			if (!toit && !poly && (g.cx != f.cx + dx || g.cy != f.cy + dy))
				return "formes_centres";
		}
		if (s.curvedOpenings.Size() != c.curvedOpenings.Size())
			return "ouvertures_courbes";
		for (nk_size i = 0; i < s.curvedOpenings.Size(); ++i)
			if (!(s.curvedOpenings[i].shape == c.curvedOpenings[i].shape) || s.curvedOpenings[i].angle != c.curvedOpenings[i].angle ||
				s.curvedOpenings[i].center != c.curvedOpenings[i].center || s.curvedOpenings[i].width != c.curvedOpenings[i].width)
				return "ouvertures_courbes";
		if (s.hauteursMurs.Size() != c.hauteursMurs.Size())
			return "hauteurs";
		for (nk_size i = 0; i < s.hauteursMurs.Size(); ++i) {
			const plan::NkPlanHauteurMur &m = s.hauteursMurs[i], &w = c.hauteursMurs[i];
			const bool v = m.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
			if (w.h != m.h || w.pos != m.pos + (v ? dx : dy) || w.de != m.de + (v ? dy : dx) || w.a != m.a + (v ? dy : dx))
				return "hauteurs";
		}
		return NkString();
	}

	/// (26/12, lot 7) Les identifiants de niveau du document sont-ils tous différents ?
	bool IdsNiveauUniques(const plan::NkPlanDocument &d) {
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size n = 0; n < d.buildings[b].levels.Size(); ++n)
				for (nk_size c = 0; c < d.buildings.Size(); ++c)
					for (nk_size m = 0; m < d.buildings[c].levels.Size(); ++m)
						if ((b != c || n != m) && d.buildings[b].levels[n].id == d.buildings[c].levels[m].id)
							return false;
		return true;
	}

	/// (24/12) Les rectangles d'une pièce d'un niveau, en unités : « x0,y0,x1,y1 » (« absente » sinon).
	NkString RectsPiece(const plan::NkPlanLevel *n, const char *id) {
		if (!n)
			return NkString("absente");
		for (nk_size i = 0; i < n->rooms.Size(); ++i) {
			if (!(n->rooms[i].id == id))
				continue;
			NkString s;
			for (nk_size k = 0; k < n->rooms[i].rects.Size(); ++k) {
				const plan::NkPlanRect &r = n->rooms[i].rects[k];
				s += NkString::Format("%s%lld,%lld,%lld,%lld", k ? "+" : "", static_cast<long long>(r.x0), static_cast<long long>(r.y0),
									  static_cast<long long>(r.x1), static_cast<long long>(r.y1));
			}
			return s;
		}
		return NkString("absente");
	}

	/// (24/12) Les portes et fenêtres du niveau montré posées sur le mur vertical x = pos (unités).
	int OuverturesSurX(const planapp::NkPlanAppEtat &e, nk_int64 pos) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
		int c = 0;
		if (n) {
			for (nk_size i = 0; i < n->doors.Size(); ++i)
				c += (n->doors[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V && n->doors[i].pos == pos) ? 1 : 0;
			for (nk_size i = 0; i < n->windows.Size(); ++i)
				c += (n->windows[i].orientation == plan::NkPlanOrientation::NK_PlanOrientation_V && n->windows[i].pos == pos) ? 1 : 0;
		}
		return c;
	}

	/// (24/12, lot 2) Les portes entre deux pièces (dans un sens ou l'autre ; « dehors » compris) :
	/// « v,pos,centre,largeur » jointes par « + », « aucune » sinon.
	NkString PortesEntre(const plan::NkPlanLevel *n, const char *a, const char *b) {
		NkString s;
		for (nk_size i = 0; n && i < n->doors.Size(); ++i) {
			const plan::NkPlanDoor &p = n->doors[i];
			if (!((p.a == a && p.b == b) || (p.a == b && p.b == a)))
				continue;
			s += NkString::Format("%s%s,%lld,%lld,%lld", s.Empty() ? "" : "+", p.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(p.pos),
								  static_cast<long long>(p.center), static_cast<long long>(p.width));
		}
		return s.Empty() ? NkString("aucune") : s;
	}

	/// (24/12, lot 2) Les fenêtres d'une pièce, même écriture.
	NkString FenetresDe(const plan::NkPlanLevel *n, const char *piece) {
		NkString s;
		for (nk_size i = 0; n && i < n->windows.Size(); ++i) {
			const plan::NkPlanWindow &f = n->windows[i];
			if (!(f.room == piece))
				continue;
			s += NkString::Format("%s%s,%lld,%lld,%lld", s.Empty() ? "" : "+", f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(f.pos),
								  static_cast<long long>(f.center), static_cast<long long>(f.width));
		}
		return s.Empty() ? NkString("aucune") : s;
	}

	/// (24/12, lot 2) Combien de portes et de fenêtres compte le niveau montré.
	NkString Ouvertures(const planapp::NkPlanAppEtat &e) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
		return NkString::Format("portes=%d fenetres=%d", n ? static_cast<int>(n->doors.Size()) : -1, n ? static_cast<int>(n->windows.Size()) : -1);
	}

	/// (24/12) Le résolveur des noms de NK_EVENEMENTS (« @sejour.est-1 », voir NkPlanAppPointNomme).
	bool Resoudre(const char *nom, float32 &x, float32 &y) {
		// (24/12, lot 2) d'abord les lignes du panneau (« @outil.porte », « @niveau.1.0 ») : leur milieu
		for (nk_size k = 0; gApp && k < gApp->cibles.Size(); ++k) {
			const NkPlanApp::Cible &c = gApp->cibles[k];
			if (!(c.nom == nom))
				continue;
			x = static_cast<float32>(plan::NkPlanRound(static_cast<double>(c.r.x + c.r.w * 0.5f))) + 0.25f;
			y = static_cast<float32>(plan::NkPlanRound(static_cast<double>(c.r.y + c.r.h * 0.5f))) + 0.25f;
			if (!gApp->sonde.Empty())
				Journal(*gApp, NkString::Format("CIBLE @%s -> %.2f %.2f visible=%d", nom, static_cast<double>(x), static_cast<double>(y), c.visible ? 1 : 0));
			return true;
		}
		// (27/12, lot 10) les points de l'ÉLÉVATION ouverte : « elevation.u<m>/z<m> » (u mètres le long du plan, z au-dessus du
		// sol du niveau ; un demi-pixel ajouté, le script tronque les positions) ; « elevation.fermer », le bouton de l'en-tête
		if (gApp && nom[0] == 'e' && NkString(nom).StartsWith("elevation.")) {
			const NkString tout(nom);
			const planapp::NkPlanAppElevation &v = gApp->e.elev;
			if (tout == "elevation.fermer") {
				if (!v.ouverte || !v.cadre)
					return false;
				x = static_cast<float32>(plan::NkPlanRound(static_cast<double>(v.fermerX + v.fermerW * 0.5f))) + 0.25f;
				y = static_cast<float32>(plan::NkPlanRound(static_cast<double>(v.fermerY + v.fermerH * 0.5f))) + 0.25f;
			} else {
				double u = 0.0, z = 0.0;
				bool aU = false, aZ = false;
				for (nk_size i = 10; i < tout.Length();) {
					const char axe = tout.CStr()[i];
					nk_size j = i + 1;
					double signe = 1.0, val = 0.0, f = 0.1;
					if (j < tout.Length() && (tout.CStr()[j] == '+' || tout.CStr()[j] == '-'))
						signe = tout.CStr()[j++] == '-' ? -1.0 : 1.0;
					bool fraction = false;
					for (; j < tout.Length() && tout.CStr()[j] != '/'; ++j) {
						const char ch = tout.CStr()[j];
						if (ch == '.') {
							fraction = true;
						} else if (ch >= '0' && ch <= '9') {
							if (fraction) {
								val += (ch - '0') * f;
								f *= 0.1;
							} else {
								val = val * 10.0 + (ch - '0');
							}
						}
					}
					if (axe == 'u') {
						u = signe * val;
						aU = true;
					} else if (axe == 'z') {
						z = signe * val;
						aZ = true;
					}
					i = j + 1;
				}
				if (!aU || !aZ || !planapp::NkPlanAppPointElevation(gApp->e, u, z, x, y))
					return false;
				x += 0.5f;
				y += 0.5f;
			}
			const bool dansElev = x >= v.zx && y >= v.zy && x <= v.zx + v.zw && y <= v.zy + v.zh;
			if (!gApp->sonde.Empty())
				Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_elevation=%d", nom, static_cast<double>(x), static_cast<double>(y), dansElev ? 1 : 0));
			return true;
		}
		// (26/12) les points du VOLUME : « volume.poignee[/h<±m>] », la poignée de la hauteur du niveau (décalée de tant de
		// mètres le long de sa verticale à l'écran) ; « volume.coin[/x<±px>][/y<±px>] », un coin vide de la vue du volume
		if (gApp && nom[0] == 'v' && NkString(nom).StartsWith("volume.")) {
			const NkString tout(nom);
			nk_size barre = 0;
			while (barre < tout.Length() && tout.CStr()[barre] != '/')
				++barre;
			const NkString base = tout.SubStr(0, barre);
			const planapp::NkPlanAppEtat &e = gApp->e;
			const nkgui::NkRect &zv = gApp->zoneVolume;
			nk_int32 gFace = 0; // (26/12) le genre de la face visée (« volume.face.* »), pour le décalage « /n »
			if (base == "volume.poignee") {
				if (!e.poigneeValide)
					return false;
				x = e.poigneeX;
				y = e.poigneeY;
			} else if (base == "volume.coin") {
				x = zv.x + 40.f;
				y = zv.y + zv.h - 70.f;
			} else if (base.StartsWith("volume.face.")) {
				// (26/12) un point d'une face poussable de ce genre (calculé par le dessin du volume quand la caméra change),
				// « /n±m » : décalé de tant de mètres le long de sa normale à l'écran, au gain du geste
				static const char *const kGenres[8] = {"", "mur", "plafond", "sol", "ouverture", "haut", "bas", "hautmur"}; // (lot 6) « hautmur »
				nk_int32 g = 0;
				for (nk_int32 q = 1; q < 8; ++q)
					if (base == NkString("volume.face.") + kGenres[q])
						g = q;
				if (g == 0 || !e.pointsFaces[g].trouve)
					return false;
				x = e.pointsFaces[g].x;
				y = e.pointsFaces[g].y;
				gFace = g;
			} else if (base.StartsWith("volume.mur.") && base.Length() > 13) {
				// (26/12, lot 8) « volume.mur.<v|h>.<pos>/u<m>/z<m> » : le point du mur (sens, pos en unités) du niveau montré, à
				// u mètres le long du plan et z mètres au-dessus de son sol, sur la face tournée vers la caméra. Un demi-pixel
				// ajouté : le script tronque les positions, l'arrondi au pixel le plus proche reste à un demi-pixel du point
				const char sensC = base.CStr()[11];
				nk_int64 pos = 0;
				for (nk_size i = 13; i < base.Length(); ++i)
					if (base.CStr()[i] >= '0' && base.CStr()[i] <= '9')
						pos = pos * 10 + (base.CStr()[i] - '0');
				double u = 0.0, z = 0.0;
				for (nk_size i = barre; i < tout.Length();) {
					const char axe = i + 1 < tout.Length() ? tout.CStr()[i + 1] : '\0';
					nk_size j = i + 2;
					double signe = 1.0, v = 0.0, f = 0.1;
					if (j < tout.Length() && (tout.CStr()[j] == '+' || tout.CStr()[j] == '-'))
						signe = tout.CStr()[j++] == '-' ? -1.0 : 1.0;
					bool fraction = false;
					for (; j < tout.Length() && tout.CStr()[j] != '/'; ++j) {
						const char ch = tout.CStr()[j];
						if (ch == '.')
							fraction = true;
						else if (ch >= '0' && ch <= '9') {
							if (fraction) {
								v += (ch - '0') * f;
								f *= 0.1;
							} else
								v = v * 10.0 + (ch - '0');
						}
					}
					if (axe == 'u')
						u = signe * v;
					else if (axe == 'z')
						z = signe * v;
					i = j;
				}
				if ((sensC != 'v' && sensC != 'h') ||
					!planapp::NkPlanAppPointMurVolume(e, sensC == 'v' ? plan::NkPlanOrientation::NK_PlanOrientation_V : plan::NkPlanOrientation::NK_PlanOrientation_H, pos, u, z, x, y))
					return false;
				x += 0.5f;
				y += 0.5f;
			} else {
				return false;
			}
			// les décalages : /h en mètres (le long de la verticale de la poignée), /x et /y en pixels
			for (nk_size i = barre; i < tout.Length();) {
				const char axe = i + 1 < tout.Length() ? tout.CStr()[i + 1] : '\0';
				nk_size j = i + 2;
				double signe = 1.0, v = 0.0, f = 0.1;
				if (j < tout.Length() && (tout.CStr()[j] == '+' || tout.CStr()[j] == '-'))
					signe = tout.CStr()[j++] == '-' ? -1.0 : 1.0;
				bool fraction = false;
				for (; j < tout.Length() && tout.CStr()[j] != '/'; ++j) {
					const char ch = tout.CStr()[j];
					if (ch == '.') {
						fraction = true;
					} else if (ch >= '0' && ch <= '9') {
						if (fraction) {
							v += (ch - '0') * f;
							f *= 0.1;
						} else {
							v = v * 10.0 + (ch - '0');
						}
					}
				}
				v *= signe;
				if (axe == 'h') { // en mètres de hauteur, au gain du geste (pixels par mètre, au moins 37)
					const float32 g = e.poigneePxParM > 0.f ? e.poigneeGain / e.poigneePxParM : 0.f;
					x += static_cast<float32>(v) * e.poigneeVX * g;
					y += static_cast<float32>(v) * e.poigneeVY * g;
				} else if (axe == 'n' && gFace > 0) { // (26/12) en mètres le long de la normale de la face visée, au gain du geste
					x += static_cast<float32>(v) * e.pointsFaces[gFace].gain * e.pointsFaces[gFace].vx;
					y += static_cast<float32>(v) * e.pointsFaces[gFace].gain * e.pointsFaces[gFace].vy;
				} else if (axe == 'x') {
					x += static_cast<float32>(v);
				} else if (axe == 'y') {
					y += static_cast<float32>(v);
				}
				i = j;
			}
			const bool dansVolume = x >= zv.x && y >= zv.y && x <= zv.x + zv.w && y <= zv.y + zv.h;
			if (!gApp->sonde.Empty())
				Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_volume=%d", nom, static_cast<double>(x), static_cast<double>(y), dansVolume ? 1 : 0));
			return true;
		}
		if (!gApp || !planapp::NkPlanAppPointNomme(gApp->e, nom, x, y))
			return false;
		const nkgui::NkRect &z = gApp->zonePlan; // le point visé doit tomber DANS la vue du plan, à l'écran
		const bool dansVue = x >= z.x && y >= z.y && x <= z.x + z.w && y <= z.y + z.h && z.h < 100000.f;
		if (!gApp->sonde.Empty())
			Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_vue=%d", nom, static_cast<double>(x), static_cast<double>(y), dansVue ? 1 : 0));
		return true;
	}

	/// (24/12) Une vue tient-elle dans la fenêtre (largeur x hauteur) ? Le premier banc a vu les deux vues
	/// d'un million de pixels de haut, centrées hors de l'écran.
	bool DansFenetre(const nkgui::NkRect &z, int32 largeur, int32 hauteur) {
		return z.w > 100.f && z.h > 100.f && z.x >= 0.f && z.y >= 0.f && z.x + z.w <= static_cast<float32>(largeur) + 0.5f &&
			   z.y + z.h <= static_cast<float32>(hauteur) + 0.5f;
	}

	// (25/12, dispositions) LA SONDE DES DISPOSITIONS (NK_PLAN_DISPO_SONDE=<dossier>, fenêtre cachée, NK_SONDE=1). Le banc
	// dit, par image : NK_PLAN_DISPO_SUITE « 10:a;60:ar » (la disposition choisie par la porte du menu, puis relue dans le
	// fichier des réglages NK_PLAN_REGLAGES), NK_PLAN_DISPO_PHOTOS « 40:A_e1;80:A_e2 » (une capture et l'état), et
	// NK_PLAN_DISPO_FIN (la dernière image). Les gestes viennent de NK_EVENEMENTS (« @dispo.outil.piece »).
	struct NkPlanPasSonde {
			nk_int32 image = 0;
			NkString valeur;
	};
	void LirePasSonde(const char *variable, NkVector<NkPlanPasSonde> &sortie) {
		const char *v = env::GetEnvVar(variable);
		if (!v)
			return;
		NkPlanPasSonde p;
		NkString courant;
		bool image = true;
		for (const char *c = v;; ++c) {
			if (*c == ':' && image) {
				p.image = 0;
				for (nk_size k = 0; k < courant.Length(); ++k)
					p.image = p.image * 10 + (courant[k] - '0');
				courant = NkString();
				image = false;
			} else if (*c == ';' || *c == '\0') {
				if (!image) {
					p.valeur = courant;
					sortie.PushBack(p);
				}
				courant = NkString();
				image = true;
				if (*c == '\0')
					break;
			} else {
				courant += *c;
			}
		}
	}

	void SondeDispositions(NkPlanApp &a, nkgui::NkGuiContext &ui) {
		(void)ui;
		static NkVector<NkPlanPasSonde> suite, photos;
		static nk_int32 fin = -1;
		if (fin < 0) {
			LirePasSonde("NK_PLAN_DISPO_SUITE", suite);
			LirePasSonde("NK_PLAN_DISPO_PHOTOS", photos);
			const char *f = env::GetEnvVar("NK_PLAN_DISPO_FIN");
			fin = 0;
			for (const char *c = f; c && *c; ++c)
				fin = fin * 10 + (*c - '0');
			if (fin <= 0)
				fin = 60;
		}
		a.shell->Reveiller(1.f);
		const nk_int32 i = ++a.imageDispo;
		const NkString journal = a.sondeDispo + "/journal.txt";
		auto ecrire = [&](const NkString &ligne) { (void)NkFile::AppendAllText(journal.CStr(), (ligne + "\n").CStr()); };
		if (i == 3) {
			// la couche de données, à côté du cœur : les pièces du niveau, leurs surfaces nettes, les règles
			planapp::NkPlanAppVue v;
			planapp::NkPlanAppConstruireVue(a.e, v);
			ecrire(NkString::Format("VUE pieces=%d total=%lld regles=%d/%d regles_coeur=%d niveaux=%d batiments=%d", static_cast<int>(v.pieces.Size()),
									static_cast<long long>(v.totalQuarts), static_cast<int>(v.reglesTenues), static_cast<int>(v.reglesVerifiees),
									a.e.reglesOk ? 1 : 0, static_cast<int>(v.niveaux.Size()), static_cast<int>(v.batiments.Size())));
			for (nk_size k = 0; k < v.pieces.Size(); ++k)
				ecrire(NkString::Format("PIECE %d ", static_cast<int>(v.pieces[k].rang)) + v.pieces[k].nom + " " + v.pieces[k].type + " " +
					   plan::NkPlanQuartersFr(v.pieces[k].quarts));
			for (nk_size k = 0; k < v.regles.Size(); ++k)
				ecrire(NkString::Format("REGLE etat=%d ", static_cast<int>(v.regles[k].etat)) + v.regles[k].texte + " | " + v.regles[k].mesure);
			// (26/12) le banc des phrases (NK_PLAN_PHRASES : un fichier, une phrase par ligne) : ce que les règles en
			// comprennent, sur le niveau montré, sans rien changer au document
			const char *fp = env::GetEnvVar("NK_PLAN_PHRASES");
			if (fp && *fp) {
				const NkString tout = NkFile::ReadAllText(fp);
				const char *c = tout.CStr();
				while (*c) {
					const char *f = c;
					while (*f && *f != '\n' && *f != '\r')
						++f;
					const NkString phrase(c, static_cast<NkString::SizeType>(f - c));
					if (!phrase.Empty()) {
						planapp::NkPlanAppProposition pr;
						const bool ok = planapp::NkPlanAppComprendre(a.e, phrase.CStr(), pr);
						ecrire(NkString::Format("PHRASE comprise=%d verbe=%d ligne=", ok ? 1 : 0, static_cast<int>(pr.verbe)) + pr.ligne + " | phrase=" + phrase);
					}
					c = *f ? f + 1 : f;
				}
			}
		}
		for (nk_size k = 0; k < suite.Size(); ++k)
			if (suite[k].image == i) {
				planapp::NkPlanAppDisposition d = planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Origine;
				(void)planapp::NkPlanAppDispositionDepuisCle(suite[k].valeur.CStr(), d);
				ChoisirDisposition(a, d, true);
				planapp::NkPlanAppDisposition relue = planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Origine;
				const bool lu = planapp::NkPlanAppDispositionLire(relue);
				ecrire(NkString("CHOIX ") + suite[k].valeur + " montree=" + planapp::NkPlanAppDispositionCle(a.dispo.disposition) +
					   " relue=" + (lu ? planapp::NkPlanAppDispositionCle(relue) : "aucune") + " reglages=" + (a.panneauReglages && a.panneauReglages->IsOpen() ? "ouvert" : "ferme"));
			}
		for (nk_size k = 0; k < photos.Size(); ++k)
			if (photos[k].image == i) {
				const NkString chemin = a.sondeDispo + "/" + photos[k].valeur + ".bmp";
				const bool ok = a.shell->Renderer() && a.shell->Renderer()->CaptureNext(chemin.CStr());
				const NkString msg = a.e.message;
				const plan::NkPlanLevel *nv = planapp::NkPlanAppNiveau(a.e);
				ecrire(NkString::Format("PHOTO %s capture=%d image=%d dispo=%s outil=%d pieces=%d portes=%d choisie=%d modifie=%d polices=%d plan=%016llx volume=%016llx ",
										photos[k].valeur.CStr(), ok ? 1 : 0, static_cast<int>(i), planapp::NkPlanAppDispositionCle(a.dispo.disposition),
										static_cast<int>(a.e.outil), static_cast<int>(a.dispo.vue.pieces.Size()), nv ? static_cast<int>(nv->doors.Size()) : -1,
										static_cast<int>(a.dispo.choisie),
										a.e.modifie ? 1 : 0, planapp::NkPlanSoclePolicesPrises() ? 1 : 0, static_cast<unsigned long long>(a.empPlan.h),
										static_cast<unsigned long long>(a.empVolume.h)) +
					   NkString::Format("horsbornes=%d ", static_cast<int>(a.dispo.horsBornes)) + "message=" + msg);
				ecrire(NkString::Format("  PROPOSITION ouverte=%d comprise=%d admise=%d cassees=%d ligne=", a.dispo.propOuverte ? 1 : 0, a.dispo.prop.comprise ? 1 : 0,
										a.dispo.prop.admise ? 1 : 0, static_cast<int>(a.dispo.prop.cassees)) +
					   a.dispo.prop.ligne + " | phrase=" + a.dispo.prop.phrase + " | raison=" + a.dispo.prop.raison);
				{
					// (26/12) « Demander à Ilyana » : la phase, les demandes (confiées à NKConverse, écrites d'avance), la consigne (pièces nommées
					// sur les pièces du niveau, verbes), la réponse sur une ligne
					const planapp::NkPlanAppIlyana &il = a.dispo.ilyana;
					nk_int32 nbPieces = 0;
					for (nk_size q = 0; nv && q < nv->rooms.Size(); ++q)
						nbPieces += nv->rooms[q].rects.Empty() ? 0 : 1;
					NkString rep;
					for (nk_size q = 0; q < il.reponse.Length(); ++q) {
						const char c = il.reponse.CStr()[q];
						if (c == '\n')
							rep += "\\n";
						else if (c != '\r')
							rep += c;
					}
					ecrire(NkString::Format("  ILYANA phase=%d demandes=%d envois_ecrits=%d consigne_pieces=%d/%d verbes=%d diag=", static_cast<int>(il.phase),
											static_cast<int>(il.demandes), static_cast<int>(il.envoisEcrits), static_cast<int>(il.consignePieces),
											static_cast<int>(nbPieces), static_cast<int>(il.consigneVerbes)) +
						   il.diag + " | reponse=" + rep + " | raison=" + il.raison);
				}
				for (nk_size q = 0; nv && q < nv->doors.Size(); ++q)
					ecrire(NkString("  PORTE ") + nv->doors[q].a + " " + nv->doors[q].b + NkString::Format(" %lld %lld", static_cast<long long>(nv->doors[q].pos),
																												   static_cast<long long>(nv->doors[q].center)));
				for (nk_size q = 0; q < a.dispo.vue.pieces.Size(); ++q)
					ecrire(NkString::Format("  PIECE %d ", static_cast<int>(a.dispo.vue.pieces[q].rang)) + a.dispo.vue.pieces[q].nom + " " +
						   a.dispo.vue.pieces[q].type + " " + plan::NkPlanQuartersFr(a.dispo.vue.pieces[q].quarts) + " " +
						   planapp::NkPlanAppMetres(a.dispo.vue.pieces[q].largeur) + "x" + planapp::NkPlanAppMetres(a.dispo.vue.pieces[q].profondeur));
			}
		if (i >= fin) {
			ecrire("FIN");
			a.shell->RequestClose();
		}
	}

	void NkPlanApresImage(nkgui::NkGuiContext &ui, int32 largeur, int32 hauteur, void *user) {
		(void)ui;
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		// (24/12) les gestes de cette image (NK_EVENEMENTS), rejoués APRÈS l'image comme le système livre les
		// siens entre deux images : l'image suivante les lit. Sans la variable, rien n'est joué.
		a.script.Tick();
		// (25/12, dispositions) la sonde des dispositions, à part de celle d'avant
		if (!a.sondeDispo.Empty()) {
			SondeDispositions(a, ui);
			return;
		}
		if (a.sonde.Empty())
			return;
		a.shell->Reveiller(1.f);
		const nk_int32 i = ++a.image;
		planapp::NkPlanAppEtat &e = a.e;
		// (25/12, lot 3) le témoin du clic perdu au panneau juste après une pièce retirée : à chaque image de 113 à
		// 123, l'outil, le widget survolé (et celui de l'image d'avant), la fenêtre survolée, le widget actif, la souris
		if (i >= 113 && i <= 123)
			Journal(a, NkString::Format("IMAGE %d outil=%d hot=%u hot_avant=%u fenetre=%u actif=%u souris=%.0f,%.0f appui=%d", static_cast<int>(i),
										static_cast<int>(e.outil), static_cast<unsigned>(ui.hotId), static_cast<unsigned>(ui.hotIdPrev),
										static_cast<unsigned>(ui.hoveredWindowId), static_cast<unsigned>(ui.activeId), static_cast<double>(ui.input.mousePos.x),
										static_cast<double>(ui.input.mousePos.y), ui.input.mouseDown[0] ? 1 : 0));
		if (i == 4) {
			// 1. l'aller-retour : le plan ouvert, réécrit tel quel, doit redonner les mêmes octets
			const NkString sortie = a.sonde + "/aller_retour.nkplan";
			const bool ecrit = plan::NkPlanWriteFile(sortie.CStr(), e.doc);
			const NkVector<nk_uint8> x = NkFile::ReadAllBytes(e.chemin.CStr()), y = NkFile::ReadAllBytes(sortie.CStr());
			bool memes = ecrit && x.Size() == y.Size() && x.Size() > 0;
			for (nk_size k = 0; memes && k < x.Size(); ++k)
				memes = x[k] == y[k];
			Journal(a, NkString::Format("ALLER_RETOUR %s octets=%d/%d", memes ? "identique" : "different", static_cast<int>(x.Size()),
										static_cast<int>(y.Size())));
			Journal(a, NkString("OUVERT ") + NomCourt(e.chemin) + " titre=" + e.doc.title);
			// (24/12, lot 2) les règles des pièces À L'OUVERTURE (le pied disait « à revoir » sur l'exemple livré)
			Journal(a, NkString::Format("REGLES_OUVERTURE ok=%d", e.reglesOk ? 1 : 0));
			e.masse = false;
		} else if (i == 7) {
			a.avantNiveau = a.empPlan.h;
			a.avantVolume = a.empVolume.h;
			a.avantBoites = e.volumeBoites;
			a.avantAcroteres = e.volumeAcrotere;
			Journal(a, NkString::Format("VUES plan=%.0f,%.0f,%.0f,%.0f volume=%.0f,%.0f,%.0f,%.0f fenetre=%dx%d dedans=%d", static_cast<double>(a.zonePlan.x),
										static_cast<double>(a.zonePlan.y), static_cast<double>(a.zonePlan.w), static_cast<double>(a.zonePlan.h),
										static_cast<double>(a.zoneVolume.x), static_cast<double>(a.zoneVolume.y), static_cast<double>(a.zoneVolume.w),
										static_cast<double>(a.zoneVolume.h), static_cast<int>(largeur), static_cast<int>(hauteur),
										(DansFenetre(a.zonePlan, largeur, hauteur) && DansFenetre(a.zoneVolume, largeur, hauteur)) ? 1 : 0));
			Journal(a, Photo(a, "avant_niveau.bmp"));
			// (26/12) les boutons du fichier (le banc regarde la capture entre la limite du contenu et le bord du panneau)
			Journal(a, NkString::Format("BOUTONS_FICHIER haut=%.0f bas=%.0f contenu=%.0f bord=%.0f sous=%.0f,%.0f", static_cast<double>(a.fichierHaut),
										static_cast<double>(a.sousRect.y + a.sousRect.h), static_cast<double>(a.contenuDroit),
										static_cast<double>(a.panneauDroit), static_cast<double>(a.sousRect.x),
										static_cast<double>(a.sousRect.x + a.sousRect.w)));
			// (26/12) les étiquettes que ce dessin a posées : le banc compte, sur la capture, les pixels de l'escalier dessous
			for (nk_size k = 0; k < e.etiquettes.Size(); ++k)
				Journal(a, NkString::Format("ETIQUETTE %.0f %.0f %.0f %.0f deplacee=%d nom=", static_cast<double>(e.etiquettes[k].x0),
											static_cast<double>(e.etiquettes[k].y0), static_cast<double>(e.etiquettes[k].x1),
											static_cast<double>(e.etiquettes[k].y1), e.etiquettes[k].deplacee ? 1 : 0) +
						   e.etiquettes[k].nom);
			Journal(a, NkString::Format("AVANT_NIVEAU plan=%016llx volume=%016llx ", static_cast<unsigned long long>(a.avantNiveau),
										static_cast<unsigned long long>(a.avantVolume)) +
						   Chiffres(a));
			e.masse = e.doc.hasTerrain;
		} else if (i == 10) {
			a.avantMasse = a.empPlan.h;
			Journal(a, Photo(a, "avant_masse.bmp"));
			Journal(a, NkString::Format("AVANT_MASSE plan=%016llx", static_cast<unsigned long long>(a.avantMasse)));
			// 2. les trois réglages, par les portes du panneau
			const plan::NkPlanLevel *n0 = (e.doc.buildings.Size() > 0 && e.doc.buildings[0].levels.Size() > 0) ? &e.doc.buildings[0].levels[0] : nullptr;
			const bool r1 = planapp::NkPlanAppReglerAcrotere(e, true, 15000);
			const bool r2 = n0 != nullptr && planapp::NkPlanAppReglerHauteurNiveau(e, 0, 0, n0->h + 5000);
			const bool r3 = planapp::NkPlanAppReglerCoteRue(e, "est");
			Journal(a, NkString::Format("REGLAGES acrotere=%d hauteur_niveau=%d cote_rue=%d mutation=%s", r1 ? 1 : 0, r2 ? 1 : 0, r3 ? 1 : 0,
										planapp::NkPlanAppReglageDebranche() ? "reglage_debranche" : "aucune"));
		} else if (i == 13) {
			a.apresMasse = a.empPlan.h;
			Journal(a, Photo(a, "apres_masse.bmp"));
			Journal(a, NkString::Format("APRES_MASSE plan=%016llx", static_cast<unsigned long long>(a.apresMasse)));
			e.masse = false;
			e.batiment = 0;
			e.niveau = 0;
		} else if (i == 16) {
			a.apresNiveau = a.empPlan.h;
			a.apresVolume = a.empVolume.h;
			Journal(a, Photo(a, "apres_niveau.bmp"));
			Journal(a, NkString::Format("APRES_NIVEAU plan=%016llx volume=%016llx ", static_cast<unsigned long long>(a.apresNiveau),
										static_cast<unsigned long long>(a.apresVolume)) +
						   Chiffres(a));
			// 3. le plan changé, enregistré puis relu : le même document
			const NkString sortie = a.sonde + "/modifie.nkplan";
			const bool ecrit = plan::NkPlanWriteFile(sortie.CStr(), e.doc);
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = ecrit && plan::NkPlanReadFile(sortie.CStr(), relu, err);
			const bool egaux = lu && plan::NkPlanEqual(e.doc, relu, ou);
			Journal(a, NkString::Format("RELU %s", egaux ? "identique" : "different") + (ou.Empty() ? NkString() : NkString(" ") + ou));
			Journal(a, NkString::Format("VERDICT plan_niveau=%s plan_masse=%s volume=%s volume_boites=%s volume_acroteres=%s",
										a.apresNiveau != a.avantNiveau ? "change" : "identique", a.apresMasse != a.avantMasse ? "change" : "identique",
										a.apresVolume != a.avantVolume ? "change" : "identique", e.volumeBoites != a.avantBoites ? "change" : "identique",
										e.volumeAcrotere != a.avantAcroteres ? "change" : "identique"));
		} else if (i == 19) {
			// 4. (24/12) LA SOURIS : le banc glisse le mur x = 14 m du rez-de-chaussée (séjour | chambre et
			// escalier) d'un mètre vers l'ouest par les gestes de NK_EVENEMENTS (appui image 22, glisser 24 et 26,
			// relâchement 28), puis Ctrl+S (image 34) l'enregistre dans le fichier ouvert (une COPIE de l'exemple)
			a.avantSourisPlan = a.empPlan.h;
			a.avantSourisVolume = a.empVolume.h;
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("SOURIS_AVANT sejour=%s ch=%s esc=%s ouvertures_x14=%d ouvertures_x13=%d cadrage=%d", RectsPiece(n, "sejour").CStr(),
										RectsPiece(n, "ch").CStr(), RectsPiece(n, "esc").CStr(), OuverturesSurX(e, 140000), OuverturesSurX(e, 130000),
										e.cadrage.valide ? 1 : 0));
		} else if (i == 27) {
			// le glisser à -1 m (joué à l'image 26) est vu ; la photo prend l'image suivante, bouton toujours tenu
			Journal(a, Photo(a, "pendant_souris.bmp"));
			Journal(a, NkString::Format("PENDANT_SOURIS tenu=%d delta=%lld", e.glisseMur ? 1 : 0, static_cast<long long>(e.deltaMur)));
		} else if (i == 31) {
			Journal(a, Photo(a, "apres_souris.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("SOURIS_APRES sejour=%s ch=%s esc=%s ouvertures_x14=%d ouvertures_x13=%d modifie=%d plan=%s volume=%s",
										RectsPiece(n, "sejour").CStr(), RectsPiece(n, "ch").CStr(), RectsPiece(n, "esc").CStr(), OuverturesSurX(e, 140000),
										OuverturesSurX(e, 130000), e.modifie ? 1 : 0, a.empPlan.h != a.avantSourisPlan ? "change" : "identique",
										a.empVolume.h != a.avantSourisVolume ? "change" : "identique") +
						   " message=" + e.message);
		} else if (i == 38) {
			// 5. ce que Ctrl+S a écrit : le fichier ouvert, relu, doit être le document à l'écran
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = plan::NkPlanReadFile(e.chemin.CStr(), relu, err);
			const bool egaux = lu && plan::NkPlanEqual(e.doc, relu, ou);
			// le séjour relu : le même niveau (bâtiment et rang) que celui montré
			const nk_size b = static_cast<nk_size>(e.batiment), nv = static_cast<nk_size>(e.niveau);
			const plan::NkPlanLevel *n = (lu && b < relu.buildings.Size() && nv < relu.buildings[b].levels.Size()) ? &relu.buildings[b].levels[nv] : nullptr;
			Journal(a, NkString::Format("ENREGISTRE_CLAVIER %s modifie=%d relu_sejour=%s fichier=%s", egaux ? "identique" : "different", e.modifie ? 1 : 0,
										RectsPiece(n, "sejour").CStr(), NomCourt(e.chemin).CStr()));
		} else if (i == 44) {
			// 6. Ctrl+Z (image 40) : le mur revient à x = 14 m, le document redevient « modifié »
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("ANNULE sejour=%s ch=%s ouvertures_x14=%d modifie=%d reste=%d", RectsPiece(n, "sejour").CStr(), RectsPiece(n, "ch").CStr(),
										OuverturesSurX(e, 140000), e.modifie ? 1 : 0, static_cast<int>(e.annulations.Size())));
		} else if (i == 51) {
			// 7. (24/12, lot 2) LA PIÈCE ENTIÈRE : le niveau « Jardin » est choisi au panneau par la souris de la
			// sonde (appui 46, relâchement 48 sur « @niveau.1.0 »), puis le local est glissé de -0,50 m en x et +1 m en y
			// (appui 52 au centre, glisser 54 et 56, relâchement 58) ; sa porte vers le dehors le suit
			a.avantPiecePlan = a.empPlan.h;
			a.avantPieceVolume = a.empVolume.h;
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("PIECE_AVANT niveau=%d.%d loc=%s porte_loc=%s gar=%s cadrage=%d", static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										RectsPiece(n, "loc").CStr(), PortesEntre(n, "loc", "dehors").CStr(), RectsPiece(n, "gar").CStr(), e.cadrage.valide ? 1 : 0));
		} else if (i == 57) {
			Journal(a, Photo(a, "pendant_piece.bmp"));
			Journal(a, NkString::Format("PENDANT_PIECE tenu=%d dx=%lld dy=%lld", e.glissePiece ? 1 : 0, static_cast<long long>(e.deltaPX),
										static_cast<long long>(e.deltaPY)));
		} else if (i == 61) {
			Journal(a, Photo(a, "apres_piece.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("PIECE_APRES loc=%s porte_loc=%s gar=%s modifie=%d plan=%s volume=%s", RectsPiece(n, "loc").CStr(),
										PortesEntre(n, "loc", "dehors").CStr(), RectsPiece(n, "gar").CStr(), e.modifie ? 1 : 0,
										a.empPlan.h != a.avantPiecePlan ? "change" : "identique", a.empVolume.h != a.avantPieceVolume ? "change" : "identique") +
							   " message=" + e.message);
		} else if (i == 69) {
			// 8. LES OUVERTURES : retour au rez-de-chaussée (62-64), l'outil Fenêtre (66-68) ; une fenêtre au clic sur le
			// mur est de l'escalier (70), l'outil Porte (74-76), une porte au clic sur le mur nord de la chambre (78),
			// l'outil Gomme (82-84), la souris amenée sur la fenêtre de l'escalier (85), qui est retirée d'un clic (88-90)
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("OUTILS_AVANT niveau=%d.%d outil=%d fenetres_esc=%s portes_ch_esc=%s ", static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										static_cast<int>(e.outil), FenetresDe(n, "esc").CStr(), PortesEntre(n, "ch", "esc").CStr()) +
						   Ouvertures(e));
		} else if (i == 73) {
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("FENETRE_POSEE fenetres_esc=%s ", FenetresDe(n, "esc").CStr()) + Ouvertures(e) + " message=" + e.message);
			// (25/12, lot 3) la souris n'a pas bougé depuis la pose : le fantôme se tait (avant : « Refusé » sur la fenêtre posée)
			Journal(a, NkString::Format("FANTOME_APRES_POSE quoi=fenetre fantome=%d admis=%d raison=", e.fantome ? 1 : 0, e.fantomeAdmis ? 1 : 0) + e.fantomeRaison);
		} else if (i == 81) {
			Journal(a, Photo(a, "apres_outils.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("PORTE_POSEE outil=%d portes_ch_esc=%s ", static_cast<int>(e.outil), PortesEntre(n, "ch", "esc").CStr()) + Ouvertures(e) +
						   " message=" + e.message);
			// (25/12, lot 3) même témoin pour la porte (le défaut vu par l'audit du design dans la capture apres_outils)
			Journal(a, NkString::Format("FANTOME_APRES_POSE quoi=porte fantome=%d admis=%d raison=", e.fantome ? 1 : 0, e.fantomeAdmis ? 1 : 0) + e.fantomeRaison);
		} else if (i == 86) {
			// la souris amenée sur la fenêtre de l'escalier (85), sans appui : la gomme la surligne
			Journal(a, Photo(a, "gomme_survol.bmp"));
			Journal(a, NkString::Format("GOMME_SURVOL trouve=%d porte=%d", e.ouvertureSurvol.trouve ? 1 : 0, e.ouvertureSurvol.porte ? 1 : 0));
		} else if (i == 92) {
			Journal(a, Photo(a, "apres_gomme.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("GOMME outil=%d fenetres_esc=%s portes_ch_esc=%s ", static_cast<int>(e.outil), FenetresDe(n, "esc").CStr(),
										PortesEntre(n, "ch", "esc").CStr()) +
						   Ouvertures(e) + NkString::Format(" annulations=%d message=", static_cast<int>(e.annulations.Size())) + e.message);
		} else if (i == 103) {
			// 9. (25/12, lot 3) LE REFUS : l'outil Sélection (93-96), le rangement saisi en son centre (98) et lâché 1 m plus
			// au sud, sur le séjour (104) : refusé, rien ne bouge. Ici, pendant le glisser, son contour est sur le séjour.
			Journal(a, Photo(a, "pendant_refus.bmp"));
			Journal(a, NkString::Format("PENDANT_REFUS tenu=%d dx=%lld dy=%lld", e.glissePiece ? 1 : 0, static_cast<long long>(e.deltaPX),
										static_cast<long long>(e.deltaPY)));
		} else if (i == 106) {
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("REFUS outil=%d rang=%s sejour=%s annulations=%d message=", static_cast<int>(e.outil), RectsPiece(n, "rang").CStr(),
										RectsPiece(n, "sejour").CStr(), static_cast<int>(e.annulations.Size())) +
						   e.message);
		} else if (i == 113) {
			// 10. LA PIÈCE RETIRÉE : la gomme (107-110), la souris sur le rangement (111) le surligne, le clic (114-116)
			// le retire avec sa porte vers le séjour
			Journal(a, Photo(a, "gomme_piece_survol.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("GOMME_PIECE_SURVOL outil=%d piece=%s ouverture=%d", static_cast<int>(e.outil),
										(n && e.pieceSurvol >= 0 && static_cast<nk_size>(e.pieceSurvol) < n->rooms.Size()) ? n->rooms[static_cast<nk_size>(e.pieceSurvol)].id.CStr()
																														   : "aucune",
										e.ouvertureSurvol.trouve ? 1 : 0));
		} else if (i == 118) {
			Journal(a, Photo(a, "apres_retrait.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("PIECE_RETIREE rang=%s portes_sejour_rang=%s pieces=%d ", RectsPiece(n, "rang").CStr(), PortesEntre(n, "sejour", "rang").CStr(),
										n ? static_cast<int>(n->rooms.Size()) : -1) +
						   Ouvertures(e) + NkString::Format(" annulations=%d message=", static_cast<int>(e.annulations.Size())) + e.message);
		} else if (i == 129) {
			// 11. LA PIÈCE AJOUTÉE : l'outil Pièce (119-122), un rectangle tracé de (9 ; 17) à (6 ; 15) m, là où était le
			// rangement (124-130) ; ici, pendant le tracé, le rectangle et ses mesures sont dessinés
			Journal(a, Photo(a, "pendant_trace.bmp"));
			Journal(a, NkString::Format("PENDANT_TRACE outil=%d tenu=%d de=%lld,%lld a=%lld,%lld", static_cast<int>(e.outil), e.tracePiece ? 1 : 0,
										static_cast<long long>(e.traceX0), static_cast<long long>(e.traceY0), static_cast<long long>(e.traceX1),
										static_cast<long long>(e.traceY1)));
		} else if (i == 132) {
			Journal(a, Photo(a, "apres_ajout.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("PIECE_AJOUTEE p1=%s pieces=%d annulations=%d modifie=%d message=", RectsPiece(n, "p1").CStr(),
										n ? static_cast<int>(n->rooms.Size()) : -1, static_cast<int>(e.annulations.Size()), e.modifie ? 1 : 0) +
						   e.message);
		} else if (i == 139 || i == 142) {
			// 12. (25/12, lot 3) LE FANTÔME : l'outil Fenêtre (133-136), la souris sur le mur ouest de la pièce ajoutée (137,
			// un mur extérieur : la fenêtre serait posée), puis sur le mur séjour | chambre (140, intérieur : refusée)
			Journal(a, Photo(a, i == 139 ? "fantome_admis.bmp" : "fantome_refuse.bmp"));
			Journal(a, NkString::Format("%s outil=%d fantome=%d admis=%d sens=%s pos=%lld le=%lld raison=", i == 139 ? "FANTOME_ADMIS" : "FANTOME_REFUSE",
										static_cast<int>(e.outil), e.fantome ? 1 : 0, e.fantomeAdmis ? 1 : 0,
										e.fantomeMur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.fantomeMur.pos),
										static_cast<long long>(e.fantomeLe)) +
						   e.fantomeRaison);
		} else if (i == 146) {
			// 13. (26/12) LA POIGNÉE DU VOLUME : avant le geste (sa place, son échelle, la hauteur du niveau montré)
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.hauteurPoignee = n ? n->h : -1;
			a.annulPoignee = static_cast<nk_int32>(e.annulations.Size());
			Journal(a, NkString::Format("POIGNEE_AVANT valide=%d x=%.0f y=%.0f ppm=%.1f gain=%.1f h=%lld annulations=%d", e.poigneeValide ? 1 : 0,
										static_cast<double>(e.poigneeX), static_cast<double>(e.poigneeY), static_cast<double>(e.poigneePxParM),
										static_cast<double>(e.poigneeGain),
										static_cast<long long>(a.hauteurPoignee), static_cast<int>(a.annulPoignee)));
		} else if (i == 159) {
			// la poignée tenue un demi-mètre plus haut (152-158) : le document ne change pas avant le relâchement
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, Photo(a, "poignee.bmp"));
			Journal(a, NkString::Format("POIGNEE_PENDANT tenu=%d delta=%lld h=%lld annulations=%d", e.glisseHauteur ? 1 : 0, static_cast<long long>(e.deltaHauteur),
										static_cast<long long>(n ? n->h : -1), static_cast<int>(e.annulations.Size())));
		} else if (i == 163) {
			// relâchée (160) : la hauteur a changé par la porte du panneau, une annulation de plus
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const nk_int64 h = n ? n->h : -1;
			Journal(a, NkString::Format("POIGNEE_APRES tenu=%d h=%lld delta=%lld annulations=%d modifie=%d", e.glisseHauteur ? 1 : 0, static_cast<long long>(h),
										static_cast<long long>(h - a.hauteurPoignee), static_cast<int>(e.annulations.Size()) - a.annulPoignee, e.modifie ? 1 : 0));
		} else if (i == 169) {
			// Ctrl+Z (166) : la hauteur d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("POIGNEE_ANNULEE h=%lld revenue=%d", static_cast<long long>(n ? n->h : -1), (n && n->h == a.hauteurPoignee) ? 1 : 0));
		} else if (i == 171) {
			a.lacetPoignee = e.lacet;
		} else if (i == 182) {
			// un glisser AILLEURS dans le volume (172-180) tourne toujours la caméra, et ne touche pas la hauteur
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const float32 dl = e.lacet - a.lacetPoignee;
			Journal(a, NkString::Format("TOURNE lacet_change=%d tenu=%d h=%lld", (dl > 0.05f || dl < -0.05f) ? 1 : 0, e.glisseHauteur ? 1 : 0,
										static_cast<long long>(n ? n->h : -1)));
		} else if (i == 190 || i == 211 || i == 237) {
			// 14. (26/12) LE POUSSER-TIRER : l'outil choisi au panneau (186-189) ; avant chaque geste, ce qui va être comparé
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.pousseAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.pousseH = n ? n->h : -1;
			a.pousseEmp = a.empPlan.h;
			if (i == 190)
				Journal(a, NkString::Format("POUSSE_FACES outil=%d mur=%d plafond=%d sol=%d ouverture=%d haut=%d bas=%d", static_cast<int>(e.outil),
											e.pointsFaces[1].trouve ? 1 : 0, e.pointsFaces[2].trouve ? 1 : 0, e.pointsFaces[3].trouve ? 1 : 0,
											e.pointsFaces[4].trouve ? 1 : 0, e.pointsFaces[5].trouve ? 1 : 0, e.pointsFaces[6].trouve ? 1 : 0));
		} else if (i == 199 || i == 241) {
			// la face tenue, à mi-geste : le document n'a pas changé
			if (i == 241 && e.faceTenue.ouverture.trouve) {
				const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
				a.pousseOuverture = e.faceTenue.ouverture;
				a.pousseLargeur = n ? (e.faceTenue.ouverture.porte ? n->doors[e.faceTenue.ouverture.indice].width : n->windows[e.faceTenue.ouverture.indice].width) : -1;
			}
			if (i == 199)
				Journal(a, Photo(a, "pousse.bmp"));
			Journal(a, NkString::Format("POUSSE_PENDANT tenu=%d genre=%d signe=%d delta=%lld annulations=%d", e.pousse ? 1 : 0, static_cast<int>(e.faceTenue.genre),
										static_cast<int>(e.faceTenue.signe), static_cast<long long>(e.pousseDelta),
										static_cast<int>(e.annulations.Size()) - a.pousseAnnul));
		} else if (i == 203) {
			// relâché (200) : le mur s'est déplacé par sa porte (son message), une annulation de plus
			Journal(a, NkString::Format("POUSSE_MUR tenu=%d annulations=%d plan=%s message=", e.pousse ? 1 : 0, static_cast<int>(e.annulations.Size()) - a.pousseAnnul,
										a.empPlan.h != a.pousseEmp ? "change" : "identique") +
					   e.message);
		} else if (i == 209 || i == 235) {
			// Ctrl+Z (206, 232) : le plan d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("POUSSE_ANNULE annulations=%d plan=%s h=%lld", static_cast<int>(e.annulations.Size()) - a.pousseAnnul,
										a.empPlan.h == a.pousseEmp ? "identique" : "change", static_cast<long long>(n ? n->h : -1)));
		} else if (i == 229) {
			// le mur tenu, « 1,25 » tapé puis Entrée (218-224) : exactement 1,25 m (le message du mur le dit)
			Journal(a, NkString::Format("POUSSE_SAISIE tenu=%d annulations=%d message=", e.pousse ? 1 : 0, static_cast<int>(e.annulations.Size()) - a.pousseAnnul) +
					   e.message);
		} else if (i == 247) {
			// le bord d'une ouverture tiré d'un quart de mètre (238-244) : sa largeur a changé d'autant
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const planapp::NkPlanAppOuverture &o = a.pousseOuverture;
			const nk_int64 l = (n && o.trouve) ? (o.porte ? n->doors[o.indice].width : n->windows[o.indice].width) : -1;
			Journal(a, NkString::Format("POUSSE_OUVERTURE trouvee=%d porte=%d avant=%lld apres=%lld annulations=%d message=", o.trouve ? 1 : 0, o.porte ? 1 : 0,
										static_cast<long long>(a.pousseLargeur), static_cast<long long>(l), static_cast<int>(e.annulations.Size()) - a.pousseAnnul) +
					   e.message);
		} else if (i == 250) {
			// le sol et la hauteur d'une porte, par la porte du pousser-tirer (sans souris) : le sol du rez-de-chaussée ne
			// descend pas sous le terrain ; il monte de 0,50 m (le niveau rapetisse d'autant) ; la hauteur d'une porte est fixe
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const nk_int64 z0 = n ? n->z : -1, h0 = n ? n->h : -1;
			planapp::NkPlanAppFace sol;
			sol.genre = planapp::NkPlanAppGenreFace::NK_PlanAppFace_Sol;
			sol.axe = 2;
			sol.signe = -1;
			NkString r1, r2, r3;
			const bool descend = planapp::NkPlanAppPousser(e, sol, 5000, &r1); // vers le bas : sous le terrain
			const bool monte = planapp::NkPlanAppPousser(e, sol, -5000, &r2);  // vers le haut
			n = planapp::NkPlanAppNiveau(e);
			const nk_int64 z1 = n ? n->z : -1, h1 = n ? n->h : -1;
			if (monte)
				(void)planapp::NkPlanAppAnnuler(e);
			n = planapp::NkPlanAppNiveau(e); // (banc 23) Annuler remplace le document : l'ancien pointeur ne vaut plus rien
			planapp::NkPlanAppFace haut;
			haut.genre = planapp::NkPlanAppGenreFace::NK_PlanAppFace_OuvertureHaut;
			haut.axe = 2;
			haut.signe = 1;
			haut.ouverture.trouve = n && !n->doors.Empty();
			haut.ouverture.porte = true;
			haut.ouverture.indice = 0;
			const bool porteHaute = planapp::NkPlanAppPousser(e, haut, 2000, &r3);
			// le plafond, par la même porte : 1,25 m de plus exactement, puis Annuler
			planapp::NkPlanAppFace plafond;
			plafond.genre = planapp::NkPlanAppGenreFace::NK_PlanAppFace_Plafond;
			plafond.axe = 2;
			plafond.signe = 1;
			n = planapp::NkPlanAppNiveau(e);
			const nk_int64 hp0 = n ? n->h : -1;
			const bool plafondOk = planapp::NkPlanAppPousser(e, plafond, 12500, nullptr);
			n = planapp::NkPlanAppNiveau(e);
			const nk_int64 hp1 = n ? n->h : -1;
			if (plafondOk)
				(void)planapp::NkPlanAppAnnuler(e);
			Journal(a, NkString::Format("POUSSE_SOL descend=%d monte=%d dz=%lld dh=%lld porte_haute=%d plafond=%d dplafond=%lld refus=", descend ? 1 : 0,
										monte ? 1 : 0, static_cast<long long>(z1 - z0), static_cast<long long>(h1 - h0), porteHaute ? 1 : 0, plafondOk ? 1 : 0,
										static_cast<long long>(hp1 - hp0)) +
					   r1 + " | " + r3);
		} else if (i == 270 || i == 278 || i == 294 || i == 304 || i == 308 || i == 316) {
			// 15. (26/12, lot 2) L'ACCROCHAGE du tracé (outil Pièce, 262-265) : ce qui accroche sous la souris, et où
			Journal(a, NkString::Format("ACCROCHE image=%d outil=%d genre=%d x=%lld y=%lld trace=%d de=%lld,%lld", static_cast<int>(i), static_cast<int>(e.outil),
										static_cast<int>(e.accroche), static_cast<long long>(e.accrocheX), static_cast<long long>(e.accrocheY), e.tracePiece ? 1 : 0,
										static_cast<long long>(e.traceX0), static_cast<long long>(e.traceY0)));
			if (i == 278)
				Journal(a, Photo(a, "accroche.bmp"));
			// (26/12, lot 3) les lignes de guidage actives à cette image
			if (i >= 308) {
				Journal(a, NkString::Format("GUIDES image=%d gx=%d x=%lld gy=%d y=%lld", static_cast<int>(i), e.guideX ? 1 : 0, static_cast<long long>(e.guideXPos),
											e.guideY ? 1 : 0, static_cast<long long>(e.guideYPos)));
				if (i == 316) {
					// (26/12, lot 5) l'étiquette « guide » s'écarte de la cote qu'elle couvrait
					Journal(a, NkString::Format("CURSEUR nombre=%d chevauche=%d", static_cast<int>(e.curseurNombre), static_cast<int>(e.curseurChevauche)));
					Journal(a, Photo(a, "guides.bmp"));
				}
			}
		} else if (i == 337) {
			// (26/12, lot 3) le mur ouest de la pièce p3 tenu près de la ligne du mur est de p1 (330-336) : il s'y cale
			Journal(a, NkString::Format("GUIDE_MUR tenu=%d guide=%d pos=%lld delta=%lld", e.glisseMur ? 1 : 0, e.guideMur ? 1 : 0,
										static_cast<long long>(e.guideMurPos), static_cast<long long>(e.deltaMur)));
		} else if (i == 341) {
			Journal(a, NkString("MUR_GUIDE message=") + e.message);
		} else if (i == 283 || i == 299 || i == 321) {
			// le rectangle relâché (280, 296) : la dernière pièce du niveau, ses mesures exactes
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			Journal(a, NkString::Format("PIECE_TRACEE image=%d pieces=%d ", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1) +
					   (q && !q->rects.Empty() ? NkString::Format("rect=%lld,%lld,%lld,%lld", static_cast<long long>(q->rects[0].x0), static_cast<long long>(q->rects[0].y0),
																  static_cast<long long>(q->rects[0].x1), static_cast<long long>(q->rects[0].y1))
											: NkString("rect=aucun")) +
					   " message=" + e.message);
		} else if (i == 370 || i == 398 || i == 404) {
			// 17. (26/12, lot 4) LA LONGUEUR TAPÉE et MAJ : la cote du tracé tenu (largeur et profondeur signées)
			Journal(a, NkString::Format("TRACE_TENUE image=%d tenu=%d champ=%d l=%lld p=%lld", static_cast<int>(i), e.tracePiece ? 1 : 0, static_cast<int>(e.traceChamp),
										static_cast<long long>(e.traceX1 - e.traceX0), static_cast<long long>(e.traceY1 - e.traceY0)));
			if (i == 370)
				Journal(a, Photo(a, "saisie.bmp"));
		} else if (i == 376 || i == 392 || i == 410) {
			// la pièce ajoutée : ses mesures exactes, et le coin de l'appui resté à sa place (tracée vers l'est et le sud)
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			const bool r = q && !q->rects.Empty();
			Journal(a, NkString::Format("PIECE_TAPEE image=%d pieces=%d l=%lld p=%lld coin=%d", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1,
										r ? static_cast<long long>(q->rects[0].x1 - q->rects[0].x0) : -1LL,
										r ? static_cast<long long>(q->rects[0].y1 - q->rects[0].y0) : -1LL,
										r && q->rects[0].x0 == e.traceX0 && q->rects[0].y1 == e.traceY0 ? 1 : 0));
		} else if (i == 426) {
			// le mur ouest de p3 tenu, « 1,15 » tapé
			Journal(a, NkString::Format("MUR_TAPE_PENDANT tenu=%d delta=%lld", e.glisseMur ? 1 : 0, static_cast<long long>(e.deltaMur)));
		} else if (i == 432) {
			Journal(a, NkString::Format("MUR_TAPE tenu=%d message=", e.glisseMur ? 1 : 0) + e.message);
		} else if (i == 463 || i == 468 || i == 472 || i == 496 || i == 502 || i == 520 || i == 536) {
			// 18. (26/12, lot 5) LA ZONE REMPLIE au double-clic et LE MUR DOUBLÉ : le nombre de pièces et la dernière
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			const bool r = q && !q->rects.Empty();
			Journal(a, NkString::Format("LOT5 image=%d pieces=%d l=%lld p=%lld message=", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1,
										r ? static_cast<long long>(q->rects[0].x1 - q->rects[0].x0) : -1LL,
										r ? static_cast<long long>(q->rects[0].y1 - q->rects[0].y0) : -1LL) +
					   e.message);
		} else if (i == 490 || i == 530) {
			Journal(a, NkString::Format("MUR_CHOISI image=%d choisi=%d long=%lld", static_cast<int>(i), e.murChoisi ? 1 : 0,
										static_cast<long long>(e.choisi.a - e.choisi.de)));
			if (i == 490)
				Journal(a, Photo(a, "doubler.bmp"));
		} else if (i == 562 || i == 570 || i == 578 || i == 600 || i == 618) {
			// 19. (26/12, lot 6) LA HAUTEUR D'UN MUR : ce que le niveau écrit, ce que le plan enregistré dirait
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const bool a_ = n && !n->hauteursMurs.Empty();
			const NkString t = plan::NkPlanWrite(e.doc);
			Journal(a, NkString::Format("HAUTEUR_MUR image=%d nombre=%d h=%lld long=%lld v4=%d annulations=%d message=", static_cast<int>(i),
										n ? static_cast<int>(n->hauteursMurs.Size()) : -1, a_ ? static_cast<long long>(n->hauteursMurs[0].h) : 0LL,
										a_ ? static_cast<long long>(n->hauteursMurs[0].a - n->hauteursMurs[0].de) : 0LL,
										t.Length() > 9 && t.SubStr(0, 9) == "nkplan 4\n" ? 1 : 0, static_cast<int>(e.annulations.Size())) +
					   e.message);
			if (i == 578)
				Journal(a, Photo(a, "muret.bmp"));
		} else if (i == 630) {
			// 20. (26/12, lot 7) LA COPIE D'UN NIVEAU. Le rez-de-chaussée porte un muret (bouton, 622-625) ; le document et le
			// niveau source sont gardés en texte canonique, avant la copie au-dessus (632-635)
			a.texteAvantCopie = plan::NkPlanWrite(e.doc);
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.texteSource = n ? TexteNiveau(e.doc, *n) : NkString();
			Journal(a, NkString::Format("COPIE_AVANT vue=%d.%d niveaux=%d hm=%d annulations=%d", static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										e.doc.buildings.Empty() ? -1 : static_cast<int>(e.doc.buildings[0].levels.Size()), n ? static_cast<int>(n->hauteursMurs.Size()) : -1,
										static_cast<int>(e.annulations.Size())));
		} else if (i == 640) {
			// la copie juste au-dessus : même texte que la source (id, noms et z à part), les niveaux du dessus montés de h
			const plan::NkPlanLevel *c = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const bool egal = c && b0 && b0->levels.Size() > 1 && TexteNiveau(e.doc, *c) == a.texteSource && TexteNiveau(e.doc, b0->levels[0]) == a.texteSource;
			NkString dessus;
			for (nk_size k = 2; b0 && k < b0->levels.Size(); ++k)
				dessus += NkString::Format(k > 2 ? ",%lld" : "%lld", static_cast<long long>(b0->levels[k].z));
			Journal(a, NkString::Format("COPIE_DESSUS vue=%d.%d niveaux=%d id=%s z=%lld h=%lld hm=%d egal=%d dessus=%s ids_uniques=%d annulations=%d message=",
										static_cast<int>(e.batiment), static_cast<int>(e.niveau), b0 ? static_cast<int>(b0->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, c ? static_cast<long long>(c->h) : -1LL,
										c ? static_cast<int>(c->hauteursMurs.Size()) : -1, egal ? 1 : 0, dessus.CStr(), IdsNiveauUniques(e.doc) ? 1 : 0,
										static_cast<int>(e.annulations.Size())) +
					   e.message);
			Journal(a, Photo(a, "copie.bmp"));
		} else if (i == 656) {
			// la terrasse retirée de la copie seule (Gomme, 642-652) : la source n'a pas bougé
			const plan::NkPlanLevel *c = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanLevel *s = e.doc.buildings.Empty() || e.doc.buildings[0].levels.Empty() ? nullptr : &e.doc.buildings[0].levels[0];
			Journal(a, NkString::Format("COPIE_MODIFIEE vue=%d.%d source_egale=%d copie_ter0=", static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										s && TexteNiveau(e.doc, *s) == a.texteSource ? 1 : 0) +
					   RectsPiece(c, "ter0") + " source_ter0=" + RectsPiece(s, "ter0") + " message=" + e.message);
		} else if (i == 666) {
			// deux Ctrl+Z (658, 662) : la terrasse revient, puis la copie s'en va ; le document est celui d'avant la copie
			Journal(a, NkString::Format("COPIE_ANNULEE niveaux=%d egal_avant=%d annulations=%d",
										e.doc.buildings.Empty() ? -1 : static_cast<int>(e.doc.buildings[0].levels.Size()),
										plan::NkPlanWrite(e.doc) == a.texteAvantCopie ? 1 : 0, static_cast<int>(e.annulations.Size())));
		} else if (i == 674) {
			// le rez-de-chaussée choisi au panneau (668-671) : le décalage par défaut d'une copie dans un bâtiment neuf
			planapp::NkPlanAppDecalageNeuf(e, 0, 0, a.copieDx, a.copieDy);
			Journal(a, NkString::Format("COPIE_DECALAGE vue=%d.%d dx=%lld dy=%lld panneau=%lld,%lld", static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										static_cast<long long>(a.copieDx), static_cast<long long>(a.copieDy), static_cast<long long>(e.decalageX),
										static_cast<long long>(e.decalageY)));
		} else if (i == 684) {
			// la copie dans un bâtiment neuf (676-679) : chaque coordonnée décalée de (dx, dy) exacts, vérifiée par la sonde
			const plan::NkPlanBuilding *bn = e.doc.buildings.Size() > 2 ? &e.doc.buildings[e.doc.buildings.Size() - 1] : nullptr;
			const plan::NkPlanLevel *c = bn && !bn->levels.Empty() ? &bn->levels[0] : nullptr;
			const plan::NkPlanLevel *s = e.doc.buildings.Empty() || e.doc.buildings[0].levels.Empty() ? nullptr : &e.doc.buildings[0].levels[0];
			const NkString faute = c && s ? FauteDecalage(*s, *c, a.copieDx, a.copieDy) : NkString("absente");
			Journal(a, NkString::Format("COPIE_NEUF batiments=%d id=%s niveaux=%d niv=%s z=%lld faute=%s vue=%d.%d ids_uniques=%d message=",
										static_cast<int>(e.doc.buildings.Size()), bn ? bn->id.CStr() : "aucun", bn ? static_cast<int>(bn->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, faute.Empty() ? "aucune" : faute.CStr(),
										static_cast<int>(e.batiment), static_cast<int>(e.niveau), IdsNiveauUniques(e.doc) ? 1 : 0) +
					   e.message);
			Journal(a, Photo(a, "neuf.bmp"));
		} else if (i == 694) {
			// le Jardin choisi (688-691) : le décalage qui cale son coin sur celui du niveau le plus haut de la maison
			const bool ok = planapp::NkPlanAppDecalageSur(e, 1, 0, 0, a.copieDx, a.copieDy);
			Journal(a, NkString::Format("COPIE_SUR_AVANT vue=%d.%d ok=%d dx=%lld dy=%lld", static_cast<int>(e.batiment), static_cast<int>(e.niveau), ok ? 1 : 0,
										static_cast<long long>(a.copieDx), static_cast<long long>(a.copieDy)));
		} else if (i == 704) {
			// la copie sur la maison (696-699) : au-dessus de son niveau le plus haut, décalée, son coin calé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const plan::NkPlanLevel *c = b0 && b0->levels.Size() > 3 ? &b0->levels[3] : nullptr;
			const plan::NkPlanLevel *s = e.doc.buildings.Size() > 1 && !e.doc.buildings[1].levels.Empty() ? &e.doc.buildings[1].levels[0] : nullptr;
			const NkString faute = c && s ? FauteDecalage(*s, *c, a.copieDx, a.copieDy) : NkString("absente");
			plan::NkPlanRect rc, rh;
			const bool coin = c && planapp::NkPlanAppBoiteNiveau(*c, rc) && planapp::NkPlanAppBoiteNiveau(b0->levels[2], rh) && rc.x0 == rh.x0 && rc.y0 == rh.y0;
			Journal(a, NkString::Format("COPIE_SUR niveaux=%d id=%s z=%lld faute=%s coin=%d vue=%d.%d message=", b0 ? static_cast<int>(b0->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, faute.Empty() ? "aucune" : faute.CStr(), coin ? 1 : 0,
										static_cast<int>(e.batiment), static_cast<int>(e.niveau)) +
					   e.message);
		} else if (i == 708) {
			// le plan avec ses copies, écrit puis relu : le même document, par les lignes de toujours
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = plan::NkPlanRead(t.CStr(), t.Length(), relu, err);
			const bool memes = lu && plan::NkPlanEqual(e.doc, relu, ou);
			Journal(a, NkString::Format("RELU_COPIES %s batiments=%d version=%d ", memes ? "identique" : "different", static_cast<int>(relu.buildings.Size()),
										static_cast<int>(relu.version)) +
					   (lu ? ou : err.message));
		} else if (i == 714) {
			// 21. (26/12, lot 8) L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR. Une copie vierge de l'exemple, rouverte par la porte de
			// l'ouverture (le volume redevient la maison et l'annexe, le rez-de-chaussée est montré) ; puis la caméra du banc, à
			// l'ouest-sud-ouest, face au mur ouest du séjour (la vue seule : le tracé passe ensuite par la souris)
			const bool ok = planapp::NkPlanAppOuvrir(e, (a.sonde + "/vierge.nkplan").CStr());
			e.lacet = -2.83f;
			e.tangage = 0.15f;
			e.distance = 26.8f;
			Journal(a, NkString::Format("VIERGE ok=%d vue=%d.%d batiments=%d annulations=%d", ok ? 1 : 0, static_cast<int>(e.batiment), static_cast<int>(e.niveau),
										static_cast<int>(e.doc.buildings.Size()), static_cast<int>(e.annulations.Size())));
		} else if (i == 724 || i == 774) {
			Journal(a, NkString::Format("OUTIL image=%d outil=%d", i, static_cast<int>(e.outil)));
		} else if (i == 730) {
			// la souris sur la face du mur ouest (726) : le point visé, au pas de 5 cm
			Journal(a, NkString::Format("SURVOL_MUR vise=%d sens=%s pos=%lld de=%lld a=%lld u=%lld z=%lld", e.murVise ? 1 : 0,
										e.murOuv.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.murOuv.pos), static_cast<long long>(e.murOuv.de),
										static_cast<long long>(e.murOuv.a), static_cast<long long>(e.murViseU), static_cast<long long>(e.murViseZ)));
			Journal(a, Photo(a, "survol_mur.bmp"));
		} else if (i == 740 || i == 762) {
			// le rectangle tenu (fenêtre 732-736, porte 756-758) : ses coins, et les cotes dessinées à l'image d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.tracePortes = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			Journal(a, NkString::Format("%s tenu=%d u0=%lld z0=%lld u1=%lld z1=%lld cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld", i == 740 ? "TRACE_FENETRE" : "TRACE_PORTE",
										e.traceMur ? 1 : 0, static_cast<long long>(e.traceMurU0), static_cast<long long>(e.traceMurZ0),
										static_cast<long long>(e.traceMurU1), static_cast<long long>(e.traceMurZ1), static_cast<int>(e.cotesTraceNombre),
										static_cast<long long>(e.cotesTrace[0]), static_cast<long long>(e.cotesTrace[1]), static_cast<long long>(e.cotesTrace[2]),
										static_cast<long long>(e.cotesTrace[3]), static_cast<long long>(e.cotesTrace[4])));
			if (i == 740)
				Journal(a, Photo(a, "trace_mur.bmp"));
		} else if (i == 746) {
			// relâché (742) : la fenêtre posée, aux mesures exactes du rectangle, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_TRACEE tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", e.traceMur ? 1 : 0,
										n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99, static_cast<int>(e.annulations.Size()) - a.traceAnnul,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL,
										f ? static_cast<long long>(f->height) : -1LL) +
					   e.message);
		} else if (i == 768) {
			// relâchée (764) : la porte posée, du rangement vers le dehors, une annulation de plus
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanDoor *p = n && !n->doors.Empty() ? &n->doors[n->doors.Size() - 1] : nullptr;
			Journal(a, NkString::Format("PORTE_TRACEE tenu=%d portes=%d annulations=%d derniere=%s,%s,%s,%lld,%lld,%lld message=", e.traceMur ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.tracePortes : -99, static_cast<int>(e.annulations.Size()) - a.traceAnnul,
										p ? p->a.CStr() : "aucune", p ? p->b.CStr() : "aucune", p && p->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h",
										p ? static_cast<long long>(p->pos) : -1LL, p ? static_cast<long long>(p->center) : -1LL, p ? static_cast<long long>(p->width) : -1LL) +
					   e.message);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.tracePortes = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 786 || i == 796) {
			// refus : la fenêtre tracée sur la fenêtre du séjour (776-782), un clic sans glisser (788-792) : rien de posé
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("%s tenu=%d portes=%d fenetres=%d annulations=%d message=", i == 786 ? "REFUS_TRACE" : "PETIT_TRACE", e.traceMur ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.tracePortes : -99, n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99,
										static_cast<int>(e.annulations.Size()) - a.traceAnnul) +
					   e.message);
		} else if (i == 802) {
			// Ctrl+Z (798) : la porte s'en va, la fenêtre reste (une annulation par ouverture)
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("ANNULE_TRACE portes=%d fenetres=%d annulations=%d", n ? static_cast<int>(n->doors.Size()) : -1,
										n ? static_cast<int>(n->windows.Size()) : -1, static_cast<int>(e.annulations.Size())));
		} else if (i == 804) {
			// les refus de la règle, par la même porte que le tracé (sans souris) : une fenêtre sur la cloison du séjour et de la
			// chambre, une fenêtre qui sortirait du niveau (haut à 3,40 m sous un plafond à 3 m), 0,30 m et 4,50 m de large, une
			// porte hors du mur ; rien ne change. Puis le plan s'écrit (la ligne de la fenêtre tracée y est) et se relit égal.
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const int p0 = n ? static_cast<int>(n->doors.Size()) : -1, f0 = n ? static_cast<int>(n->windows.Size()) : -1;
			const int a0 = static_cast<int>(e.annulations.Size());
			NkString r1, r2, r3, r4, r5;
			const bool interieur = planapp::NkPlanAppAjouterOuvertureTracee(e, false, plan::NkPlanOrientation::NK_PlanOrientation_V, 140000, 110000, 12000, 9000, 13000, &r1);
			const bool horsNiveau = planapp::NkPlanAppAjouterOuvertureTracee(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 10000, 25000, 9000, &r2);
			const bool etroite = planapp::NkPlanAppAjouterOuvertureTracee(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 3000, 9000, 12000, &r3);
			const bool large = planapp::NkPlanAppAjouterOuvertureTracee(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 45000, 9000, 12000, &r4);
			const bool horsMur = planapp::NkPlanAppAjouterOuvertureTracee(e, true, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 180000, 9000, 0, plan::NK_PLAN_DOOR_HEIGHT, &r5);
			n = planapp::NkPlanAppNiveau(e);
			const bool inchange = n && static_cast<int>(n->doors.Size()) == p0 && static_cast<int>(n->windows.Size()) == f0 && static_cast<int>(e.annulations.Size()) == a0;
			Journal(a, NkString::Format("REGLES_TRACE interieur=%d hors_niveau=%d etroite=%d large=%d hors_mur=%d inchange=%d raisons=", interieur ? 1 : 0,
										horsNiveau ? 1 : 0, etroite ? 1 : 0, large ? 1 : 0, horsMur ? 1 : 0, inchange ? 1 : 0) +
					   r1 + " | " + r2 + " | " + r3 + " | " + r4 + " | " + r5);
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = plan::NkPlanRead(t.CStr(), t.Length(), relu, err);
			const bool memes = lu && plan::NkPlanEqual(e.doc, relu, ou);
			Journal(a, NkString::Format("RELU_TRACE %s version=%d ligne_fenetre=%d ", memes ? "identique" : "different", static_cast<int>(relu.version),
										t.Contains("fenetre sejour mur v pos 6 centre 13.5 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors") ? 1 : 0) +
					   (lu ? ou : err.message));
		} else if (i == 810) {
			// 22. (27/12, lot 9) LA FENÊTRE EN COLONNE. Le rez-de-chaussée montré, par la porte du calage (sans souris) : au-dessus,
			// l'Étage a sa fenêtre du bureau sur la ligne h 8 (centre 10) et une sur la ligne v 6 (centre 11,50). À 10,15 : calée sur
			// 10 ; à 10,30 (0,30 m, plus de 0,20 m) : rien ; v 6 à 11,60 : calée sur 11,50 ; la ligne h 8,40 (0,40 m de la ligne) : rien.
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			auto idRef = [&](const planapp::NkPlanAppColonne &r) {
				return b0 && r.trouve && r.niveau >= 0 && static_cast<nk_size>(r.niveau) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.niveau)].id
																											 : NkString("aucun");
			};
			planapp::NkPlanAppColonne r1, r2, r3, r4;
			nk_int64 l1 = 101500, l2 = 103000, l3 = 116000, l4 = 101000;
			const bool c1 = planapp::NkPlanAppCalerColonne(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, l1, &r1);
			const bool c2 = planapp::NkPlanAppCalerColonne(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, l2, &r2);
			const bool c3 = planapp::NkPlanAppCalerColonne(e, plan::NkPlanOrientation::NK_PlanOrientation_V, 60000, l3, &r3);
			const bool c4 = planapp::NkPlanAppCalerColonne(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 84000, l4, &r4);
			Journal(a, NkString::Format("COLONNE_DESSUS vue=%d.%d h10.15=%lld,%d,", static_cast<int>(e.batiment), static_cast<int>(e.niveau), static_cast<long long>(l1),
										c1 ? 1 : 0) +
						   idRef(r1) + NkString::Format(" h10.30=%lld,%d v11.60=%lld,%d,", static_cast<long long>(l2), c2 ? 1 : 0, static_cast<long long>(l3), c3 ? 1 : 0) +
						   idRef(r3) + NkString::Format(" ligne8.40=%lld,%d", static_cast<long long>(l4), c4 ? 1 : 0));
		} else if (i == 818) {
			// l'Étage choisi au panneau (812-815) ; l'outil Fenêtre reste choisi (770-773)
			Journal(a, NkString::Format("ETAGE vue=%d.%d outil=%d", static_cast<int>(e.batiment), static_cast<int>(e.niveau), static_cast<int>(e.outil)));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 834) {
			// le rectangle tenu sur le mur ouest de l'Étage (826-830), de 12,95 à 14,25 : son centre 13,60 se cale sur 13,50 (la
			// fenêtre tracée au rez à l'image 742), la largeur reste 1,30 ; le pointillé et les cotes du rectangle calé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const planapp::NkPlanAppColonne &r = e.colonneTrace;
			const NkString ref = b0 && r.trouve && r.niveau >= 0 && static_cast<nk_size>(r.niveau) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.niveau)].id
																														 : NkString("aucun");
			Journal(a, NkString::Format("COLONNE_TRACE tenu=%d calee=%d ref=", e.traceMur ? 1 : 0, r.trouve ? 1 : 0) + ref +
						   NkString::Format(" centre=%lld pointilles=%d cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld", static_cast<long long>(r.trouve ? r.centre : -1),
											static_cast<int>(e.pointillesTrace), static_cast<int>(e.cotesTraceNombre), static_cast<long long>(e.cotesTrace[0]),
											static_cast<long long>(e.cotesTrace[1]), static_cast<long long>(e.cotesTrace[2]), static_cast<long long>(e.cotesTrace[3]),
											static_cast<long long>(e.cotesTrace[4])));
			Journal(a, Photo(a, "colonne_3d.bmp"));
		} else if (i == 840) {
			// relâché (836) : la fenêtre posée au centre calé, à la largeur tracée, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_COLONNE tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", e.traceMur ? 1 : 0,
										n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99, static_cast<int>(e.annulations.Size()) - a.traceAnnul,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL,
										f ? static_cast<long long>(f->height) : -1LL) +
					   e.message);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 848) {
			// la souris sur le plan de l'Étage (844), mur sud du bureau à 7,62 (le pas de 10 cm : 7,60) : le fantôme se cale sur
			// 7,50 (la fenêtre du séjour, au rez), son axe en pointillé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const planapp::NkPlanAppColonne &r = e.colonnePlan;
			const NkString ref = b0 && r.trouve && r.niveau >= 0 && static_cast<nk_size>(r.niveau) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.niveau)].id
																														 : NkString("aucun");
			Journal(a, NkString::Format("COLONNE_PLAN fantome=%d mur=%s,%lld le=%lld admis=%d colonne=%d ref=", e.fantome ? 1 : 0,
										e.fantomeMur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.fantomeMur.pos),
										static_cast<long long>(e.fantomeLe), e.fantomeAdmis ? 1 : 0, r.trouve ? 1 : 0) +
					   ref + NkString::Format(" pointilles=%d", static_cast<int>(e.pointillesPlan)));
			Journal(a, Photo(a, "colonne_2d.bmp"));
		} else if (i == 856) {
			// cliqué (850-852) : la fenêtre posée au centre calé, de la largeur des fenêtres posées au clic (1,20 m)
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_PLAN fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld message=",
										n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99, static_cast<int>(e.annulations.Size()) - a.traceAnnul,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL) +
					   e.message);
		} else if (i == 858) {
			// le plan avec ces deux fenêtres en colonne, écrit puis relu : le même document, par les lignes de toujours (version 3)
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = plan::NkPlanRead(t.CStr(), t.Length(), relu, err);
			const bool memes = lu && plan::NkPlanEqual(e.doc, relu, ou);
			const int lignes = (t.Contains("fenetre bur mur v pos 6 centre 13.5 largeur 1.3 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre bur mur h pos 8 centre 7.5 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0);
			Journal(a, NkString::Format("RELU_COLONNE %s version=%d lignes=%d ", memes ? "identique" : "different", static_cast<int>(relu.version), lignes) +
						   (lu ? ou : err.message));
		} else if (i == 876) {
			// 23. (27/12, lot 10) L'ÉLÉVATION D'UN MUR. Sélection choisie (864-867), double-clic sur le mur est de l'Étage dans le plan
			// (@pal.est, 870-872) : sa vue de face s'ouvre au-dessus du volume, regardée du dehors (l'est), à l'échelle ; la fenêtre
			// de la chambre 2 y est, l'axe de celle du rez (10,00) en repère ; le mur est surligné sur le plan
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			float32 x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f, x2 = 0.f, y2 = 0.f;
			bool echelle = false;
			if (n && planapp::NkPlanAppPointElevation(e, static_cast<double>(v.mur.de) / 10000.0, 0.0, x0, y0) &&
				planapp::NkPlanAppPointElevation(e, static_cast<double>(v.mur.a) / 10000.0, 0.0, x1, y1) &&
				planapp::NkPlanAppPointElevation(e, static_cast<double>(v.mur.de) / 10000.0, static_cast<double>(n->h) / 10000.0, x2, y2)) {
				const double ppmU = static_cast<double>(x1 > x0 ? x1 - x0 : x0 - x1) / (static_cast<double>(v.mur.a - v.mur.de) / 10000.0);
				const double ppmZ = static_cast<double>(y0 - y2) / (static_cast<double>(n->h) / 10000.0);
				echelle = ppmU > 1.0 && (ppmU - ppmZ < 0.01 * ppmU) && (ppmZ - ppmU < 0.01 * ppmU);
			}
			const nkgui::NkRect &zv = a.zoneVolume;
			const bool dansVue = v.zx >= zv.x - 0.5f && v.zy >= zv.y - 0.5f && v.zx + v.zw <= zv.x + zv.w + 0.5f && v.zy + v.zh <= zv.y + zv.h + 0.5f && v.vh > 100.f &&
								 v.zh > 100.f;
			Journal(a, NkString("ELEV_OUVERTE ") + LigneElevation(e) +
						   NkString::Format(" echelle=%d trait_plan=%d dans_vue=%d", echelle ? 1 : 0, v.traitPlan ? 1 : 0, dansVue ? 1 : 0));
			Journal(a, Photo(a, "elevation.bmp"));
		} else if (i == 888) {
			// l'outil Fenêtre (878-881), la souris sur l'élévation à u 12,80 z 0,90 (884) : le point visé, au pas de 5 cm ; les
			// empreintes du plan et du volume avant la pose
			const planapp::NkPlanAppElevation &v = e.elev;
			Journal(a, NkString::Format("ELEV_SURVOL vise=%d u=%lld z=%lld outil=%d", v.vise ? 1 : 0, static_cast<long long>(v.viseU), static_cast<long long>(v.viseZ),
										static_cast<int>(e.outil)));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.tracePortes = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			a.elevEmpPlan = a.empPlan.h;
			a.elevEmpVolume = a.empVolume.h;
		} else if (i == 898 || i == 914 || i == 930 || i == 982 || i == 1006) {
			// le rectangle tenu en élévation : jugé, calé ou non, et ses cotes (898 : la fenêtre du palier ; 914 : sur la fenêtre de
			// la chambre 2 ; 930 : plus haut que le plafond ; 982 : sur l'escalier du rez, calée en colonne ; 1006 : la porte)
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const NkString ref = b0 && v.colonne.trouve && v.colonne.niveau >= 0 && static_cast<nk_size>(v.colonne.niveau) < b0->levels.Size()
									 ? b0->levels[static_cast<nk_size>(v.colonne.niveau)].id
									 : NkString("aucun");
			const char *nom = i == 898 ? "ELEV_TRACE" : (i == 914 ? "ELEV_REFUS_PENDANT" : (i == 930 ? "ELEV_HORS_PENDANT" : (i == 982 ? "ELEV_COLONNE" : "ELEV_TRACE_PORTE")));
			Journal(a, NkString::Format("%s tenu=%d admis=%d calee=%d ref=", nom, v.trace ? 1 : 0, v.admis ? 1 : 0, v.colonne.trouve ? 1 : 0) + ref +
						   NkString::Format(" centre=%lld pointilles=%d cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld raison=", static_cast<long long>(v.colonne.trouve ? v.colonne.centre : -1),
											static_cast<int>(v.pointilles), static_cast<int>(v.cotesNombre), static_cast<long long>(v.cotes[0]), static_cast<long long>(v.cotes[1]),
											static_cast<long long>(v.cotes[2]), static_cast<long long>(v.cotes[3]), static_cast<long long>(v.cotes[4])) +
						   v.refus);
			if (i == 898)
				Journal(a, Photo(a, "elevation_trace.bmp"));
			if (i == 982)
				Journal(a, Photo(a, "elevation_colonne.bmp"));
		} else if (i == 904 || i == 988) {
			// relâché (900, 984) : la fenêtre posée aux mesures du rectangle (calé en colonne à 988), une annulation ; PAREIL dans
			// le plan (la souris l'y trouve) et dans le volume (le vitrage de la maquette) ; l'élévation la dessine
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("%s tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", i == 904 ? "ELEV_POSEE" : "ELEV_FENETRE_COLONNE",
										e.elev.trace ? 1 : 0, n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99,
										static_cast<int>(e.annulations.Size()) - a.traceAnnul, f ? f->room.CStr() : "aucune",
										f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL, f ? static_cast<long long>(f->center) : -1LL,
										f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL, f ? static_cast<long long>(f->height) : -1LL) +
						   e.message);
			Journal(a, NkString(i == 904 ? "ELEV_PAREIL " : "ELEV_PAREIL_REZ ") + PareilPlanVolume(e, i == 904 ? "pal.est" : "esc.est") +
						   NkString::Format(" plan_change=%d volume_change=%d elevation=%d", a.empPlan.h != a.elevEmpPlan ? 1 : 0, a.empVolume.h != a.elevEmpVolume ? 1 : 0,
											static_cast<int>(e.elev.ouvertures)));
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.tracePortes = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 920 || i == 936 || i == 950 || i == 960) {
			// les refus en élévation : mord (916), sort du niveau (932), Échap (944), clic sans glisser (956) : rien de posé
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const char *nom = i == 920 ? "ELEV_REFUS" : (i == 936 ? "ELEV_HORS" : (i == 950 ? "ELEV_ECHAP" : "ELEV_PETIT"));
			Journal(a, NkString::Format("%s tenu=%d portes=%d fenetres=%d annulations=%d message=", nom, e.elev.trace ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.tracePortes : -99, n ? static_cast<int>(n->windows.Size()) - a.traceFenetres : -99,
										static_cast<int>(e.annulations.Size()) - a.traceAnnul) +
						   e.message);
		} else if (i == 970) {
			// le Rez choisi au panneau (962-965) : l'élévation suit la même ligne sur le rez ; les axes des deux fenêtres de l'Étage
			// sur cette ligne (10,00, et 13,50 posée à 900) en repère
			Journal(a, NkString("ELEV_SUIT ") + LigneElevation(e));
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			a.traceAnnul = static_cast<nk_int32>(e.annulations.Size());
			a.tracePortes = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceFenetres = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			a.elevEmpPlan = a.empPlan.h;
			a.elevEmpVolume = a.empVolume.h;
		} else if (i == 1012) {
			// la porte relâchée (1008) : posée de la chambre vers le dehors, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			const plan::NkPlanDoor *q = n && !n->doors.Empty() ? &n->doors[n->doors.Size() - 1] : nullptr;
			Journal(a, NkString::Format("ELEV_PORTE portes=%d annulations=%d derniere=%s,%s,%s,%lld,%lld,%lld message=", n ? static_cast<int>(n->doors.Size()) - a.tracePortes : -99,
										static_cast<int>(e.annulations.Size()) - a.traceAnnul, q ? q->a.CStr() : "aucune", q ? q->b.CStr() : "aucune",
										q && q->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", q ? static_cast<long long>(q->pos) : -1LL, q ? static_cast<long long>(q->center) : -1LL,
										q ? static_cast<long long>(q->width) : -1LL) +
						   e.message);
		} else if (i == 1018) {
			// Ctrl+Z (1014) : la porte s'en va, les fenêtres restent ; l'élévation ne dessine plus la porte
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			Journal(a, NkString::Format("ELEV_ANNULE portes=%d fenetres=%d elevation=%d", n ? static_cast<int>(n->doors.Size()) : -1, n ? static_cast<int>(n->windows.Size()) : -1,
										static_cast<int>(e.elev.ouvertures)));
		} else if (i == 1032) {
			// Sélection (1020-1023), double-clic sur la face ouest du séjour dans le VOLUME (1026-1028) : la vue de face de ce mur,
			// regardée de l'ouest ; la fenêtre tracée sur le volume au lot 8 (13,50) y est. Le sens de l'écran est celui du volume :
			// la caméra du volume projette les deux bouts du mur, à mi-hauteur
			Journal(a, NkString("ELEV_VOLUME ") + LigneElevation(e));
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanLevel *n = planapp::NkPlanAppNiveau(e);
			float32 xd = 0.f, yd = 0.f, xa = 0.f, ya = 0.f, ed = 0.f, fd = 0.f, ea = 0.f, fa = 0.f;
			int volume = 0, elevation = 0;
			if (n && v.ouverte) {
				const float32 zm = static_cast<float32>(n->z + n->h / 2) / 10000.f, p0 = static_cast<float32>(v.mur.pos) / 10000.f;
				const float32 d0 = static_cast<float32>(v.mur.de) / 10000.f, d1 = static_cast<float32>(v.mur.a) / 10000.f;
				const bool vert = v.mur.sens == plan::NkPlanOrientation::NK_PlanOrientation_V;
				if ((vert ? planapp::NkPlanAppProjeter(e.camera, p0, d0, zm, xd, yd) : planapp::NkPlanAppProjeter(e.camera, d0, p0, zm, xd, yd)) &&
					(vert ? planapp::NkPlanAppProjeter(e.camera, p0, d1, zm, xa, ya) : planapp::NkPlanAppProjeter(e.camera, d1, p0, zm, xa, ya)))
					volume = xa > xd ? 1 : -1;
				if (planapp::NkPlanAppPointElevation(e, static_cast<double>(d0), 1.0, ed, fd) && planapp::NkPlanAppPointElevation(e, static_cast<double>(d1), 1.0, ea, fa))
					elevation = ea > ed ? 1 : -1;
			}
			Journal(a, NkString::Format("ELEV_SENS elevation=%d volume=%d", elevation, volume));
			Journal(a, Photo(a, "elevation_volume.bmp"));
		} else if (i == 1050) {
			// l'outil Fenêtre (1034-1037), un clic sur le PLAN, mur ouest du rangement (1040-1046) : la fenêtre posée là apparaît dans
			// l'élévation ouverte
			const planapp::NkPlanAppElevation &v = e.elev;
			const planapp::NkPlanAppOuvertureElev *d = v.ouvertures > 0 && v.ouvertures <= planapp::NK_PLAN_APP_ELEV_OUVERTURES_MAX
														   ? &v.dessinees[static_cast<nk_size>(v.ouvertures - 1)]
														   : nullptr;
			Journal(a, NkString::Format("ELEV_INVERSE ouvertures=%d derniere=%s:%lld,%lld,%lld,%lld message=", static_cast<int>(v.ouvertures), d && d->porte ? "p" : "f",
										d ? static_cast<long long>((d->u0 + d->u1) / 2) : -1LL, d ? static_cast<long long>(d->u1 - d->u0) : -1LL,
										d ? static_cast<long long>(d->z0) : -1LL, d ? static_cast<long long>(d->z1 - d->z0) : -1LL) +
						   e.message);
			Journal(a, Photo(a, "elevation_inverse.bmp"));
		} else if (i == 1058) {
			// le bouton « Fermer » de l'en-tête (1052-1055) : l'élévation se ferme, le volume reprend toute sa zone
			Journal(a, NkString::Format("ELEV_FERMEE ouverte=%d volume_plein=%d message=", e.elev.ouverte ? 1 : 0,
										(e.camera.valide && e.camera.oy > a.zoneVolume.y + a.zoneVolume.h * 0.45f && e.camera.oy < a.zoneVolume.y + a.zoneVolume.h * 0.55f) ? 1 : 0) +
						   e.message);
		} else if (i == 1080) {
			// Sélection (1060-1063), un clic sur le mur sud du séjour (1066-1070 : le mur choisi), le bouton « Vue de face » du
			// panneau (1074-1077)
			Journal(a, NkString::Format("ELEV_PANNEAU choisi=%d ", e.murChoisi ? 1 : 0) + LigneElevation(e));
		} else if (i == 1082) {
			// le plan avec les trois fenêtres posées par l'élévation et par le plan, écrit puis relu : le même document, par les
			// lignes de toujours (version 3)
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument relu;
			plan::NkPlanError err;
			NkString ou;
			const bool lu = plan::NkPlanRead(t.CStr(), t.Length(), relu, err);
			const bool memes = lu && plan::NkPlanEqual(e.doc, relu, ou);
			const int lignes = (t.Contains("fenetre pal mur v pos 18 centre 13.5 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre esc mur v pos 18 centre 13.5 largeur 1.3 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre rang mur v pos 6 centre 16 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0);
			Journal(a, NkString::Format("RELU_ELEVATION %s version=%d lignes=%d ", memes ? "identique" : "different", static_cast<int>(relu.version), lignes) +
						   (lu ? ou : err.message));
		} else if (i == 1086) {
			// avant le 25/12 (lot 3), la fin venait à l'image 95, puis 135, puis 145, puis 185, puis 260 (avant l'accrochage),
			// puis 325 (avant les lignes de guidage), puis 350 (avant la longueur tapée), puis 440 (avant le mur doublé), puis 545 (avant la hauteur d'un mur),
			// puis 630 (avant la copie d'un niveau), puis 712 (avant l'ouverture tracée sur un mur), puis 808 (avant les colonnes),
			// puis 862 (avant l'élévation d'un mur)
			Journal(a, NkString("FIN"));
			a.shell->RequestClose();
		}
	}

} // namespace

int nkmain(const NkEntryState &state) {
	// l'application tient le document et la maquette : sur le TAS, jamais sur la pile
	auto shell = memory::NkMakeUnique<NkEditorShell>();
	auto app = memory::NkMakeUnique<NkPlanApp>();
	if (!shell || !app)
		return -1;
	NkPlanApp &a = *app;
	a.shell = shell.Get();
	gApp = &a;
	NkScriptEvenementsResolveur() = &Resoudre; // « @<pièce>.<côté>[±m] » dans NK_EVENEMENTS

	NkString fichier("Applications/NKPlan/exemples/maison_exemple.nkplan");
	NkString dorsal;
	for (nk_size ai = 1; ai < state.args.Size(); ++ai) {
		if (state.args[ai].StartsWith("--backend="))
			dorsal = NkString(state.args[ai].SubStr(10));
		else if (!state.args[ai].StartsWith("--"))
			fichier = state.args[ai];
	}
	const char *sonde = env::GetEnvVar("NK_PLAN_SONDE");
	if (sonde && *sonde) {
		a.sonde = NkString(sonde);
		(void)NkFile::WriteAllText((a.sonde + "/journal.txt").CStr(), "NKPlan sonde\n");
	}
	// (25/12, dispositions) la sonde des dispositions
	const char *sondeDispo = env::GetEnvVar("NK_PLAN_DISPO_SONDE");
	if (sondeDispo && *sondeDispo) {
		a.sondeDispo = NkString(sondeDispo);
		(void)NkFile::WriteAllText((a.sondeDispo + "/journal.txt").CStr(), "NKPlan sonde des dispositions\n");
	}

	NkEditorShellConfig cfg;
	cfg.title = "NKPlan";
	cfg.width = 1440;
	cfg.height = 900;
	static NkEditorCanvasRenderer canvasRenderer; // le shell ne possède pas le dorsal : il doit lui survivre
	cfg.renderer = &canvasRenderer;
	if (!dorsal.Empty() && !NkEditorGfxApiFromName(dorsal.CStr(), cfg.graphicsApi))
		NkFprintf(NkStdStream::NK_StdStream_Error, "[NKPlan] dorsal « %s » inconnu (%s) : dorsal auto\n", dorsal.CStr(), NkEditorGfxApiChoices());
	if (!shell->Init(cfg))
		return -1;
	shell->ApplyTheme(NkTheme::Dark());
	shell->SetActivityBars(false, false);
	PoserTeintes(a);

	if (!planapp::NkPlanAppOuvrir(a.e, fichier.CStr())) {
		NkFprintf(NkStdStream::NK_StdStream_Error, "[NKPlan] %s\n", a.e.message.CStr());
		if (!a.sonde.Empty())
			Journal(a, NkString("OUVERTURE refusee ") + a.e.message);
	}

	static NkPlanPanneauReglages reglages(a);
	static NkPlanPanneauVues vues(a);
	shell->AddPanel(&reglages);
	shell->AddPanel(&vues);
	shell->SetMenuBar(&NkPlanMenus, &a);
	shell->SetOverlay(&NkPlanSurcouche, &a);
	shell->RetirerCommandesDuKit();
	shell->RegisterCommand("Ouvrir un plan", +[](void *u) { OuvrirBoite(*static_cast<NkPlanApp *>(u), 1); }, &a, "Ctrl+O");
	shell->RegisterCommand("Enregistrer le plan", +[](void *u) { Enregistrer(*static_cast<NkPlanApp *>(u)); }, &a, "Ctrl+S");
	shell->RegisterCommand("Enregistrer le plan sous", +[](void *u) { OuvrirBoite(*static_cast<NkPlanApp *>(u), 2); }, &a);
	shell->RegisterCommand("Recadrer les vues", +[](void *u) { Recadrer(static_cast<NkPlanApp *>(u)->e); }, &a);
	shell->RegisterCommand("Annuler le dernier changement", +[](void *u) { (void)planapp::NkPlanAppAnnuler(static_cast<NkPlanApp *>(u)->e); }, &a,
						   "Ctrl+Z"); // (24/12)
	shell->SetApresImage(&NkPlanApresImage, &a);
	// (25/12, dispositions) la disposition du départ : NK_PLAN_DISPOSITION si elle est donnée ; sinon celle gardée dans les
	// réglages, sauf pour une sonde (les bancs d'avant restent sur « Origine », l'écran qu'ils connaissent)
	a.panneauReglages = &reglages;
	{
		planapp::NkPlanAppDisposition d0 = planapp::NkPlanAppDisposition::NK_PlanAppDisposition_Origine;
		const char *force = env::GetEnvVar("NK_PLAN_DISPOSITION");
		if (force && *force)
			(void)planapp::NkPlanAppDispositionDepuisCle(force, d0);
		else if (a.sonde.Empty() && a.sondeDispo.Empty())
			(void)planapp::NkPlanAppDispositionLire(d0);
		ChoisirDisposition(a, d0, false);
		if (!a.sondeDispo.Empty())
			(void)NkFile::AppendAllText((a.sondeDispo + "/journal.txt").CStr(),
										(NkString("DEPART dispo=") + planapp::NkPlanAppDispositionCle(a.dispo.disposition) + "\n").CStr());
	}
	return shell->Run();
}
