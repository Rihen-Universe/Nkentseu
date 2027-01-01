/**
 * @file main.cpp
 * @brief NKPLAN, L'APPLICATION À FENÊTRE (coquille, composants et thème de NKEditorKit).
 * @details - à gauche, « Réglages » : ouvrir et enregistrer un .nkplan (la boîte de fichiers du kit), la vue 2D (un niveau
 *              ou le plan de masse), le niveau montré et sa hauteur, l'acrotère des toits plats, le côté de la rue, les
 *              chiffres (emprise au nu extérieur, CES, volumes, règles des pièces). Chaque réglage passe par UNE porte
 *              (NkPlanAppRegler..., NkPlanAppEtat.h) qui change le document et reconstruit la maquette : le plan et le volume
 *              suivent à l'image suivante ;
 *            - au centre, « Plan et volume » : le plan 2D (molette : zoom, glisser : déplacer) et le volume 3D (glisser :
 *              tourner, molette : rapprocher), voir NkPlanAppVues.h.
 *
 *          Lancement (depuis la racine Nkentseu) : NKPlan.exe [fichier.nkplan] [--backend=<auto|opengl|dx11|software...>].
 *          Sans fichier : l'exemple livré, un plan INVENTÉ (Applications/NKPlan/exemples/maison_exemple.nkplan).
 *
 *          LA SONDE DES BANCS (NK_PLAN_SONDE=<dossier>, avec NK_FENETRE_CACHEE=1 et NK_SONDE=1 : aucune fenêtre visible, la
 *          vraie souris n'entre pas) : elle enregistre le plan ouvert et compare les octets (aller-retour), photographie le
 *          niveau et le plan de masse, change trois réglages par les MÊMES portes que le panneau (acrotère 1,50 m, hauteur du
 *          premier niveau + 0,50 m, rue à l'est), rephotographie, compare les empreintes du dessin avant et après, enregistre
 *          le plan changé, le relit et le compare. Tout va dans <dossier>/journal.txt ; la fenêtre se ferme seule.
 *          (24/12) PUIS LA SOURIS ET LE CLAVIER, par les gestes de NK_EVENEMENTS (rejoués DANS le processus, après
 *          chaque image ; « @sejour.est-1 » vise un bord de pièce par son nom, NkPlanAppPointNomme) : le banc glisse un mur du
 *          rez-de-chaussée d'un mètre, vérifie les pièces, les ouvertures et les empreintes, puis enregistre par Ctrl+S et relit
 *          le fichier. Le banc ouvre une COPIE de l'exemple : Ctrl+S n'écrit jamais dans exemples/.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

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
#include "Common/NkAppLogo.h" // (01/01/2027) le logo, lu dans Resources/logo
#include "NKEditorKit/NkEditorCanvasRenderer.h"
#include "NKEditorKit/NkFileDialog.h"
#include "NKEditorKit/NkThemeToGui.h"
#include "NKEditorKit/NkEditorEventScript.h" // (24/12) les gestes de la sonde, rejoués dans le processus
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
			planapp::NkPlanAppState e;
			planapp::NkPlanAppTints tints;
			planapp::NkPlanAppFingerprint planFingerprint, volumeFingerprint;
			NkFileDialogState box;
			int goalBox = 0; ///< 1 : ouvrir ; 2 : enregistrer sous
			// la sonde
			NkString probe;
			nk_int32 image = 0;
			nk_uint64 levelBefore = 0, massBefore = 0, volumeBefore = 0, levelAfter = 0, massAfter = 0, volumeAfter = 0;
			double boxesBefore = 0.0, parapetsBefore = 0.0;
			// (26/12, lot 7) la copie d'un niveau : le document et le niveau source d'avant la copie (textes canoniques), et le
			// décalage attendu d'une copie sur un autre bâtiment, lu avant le clic
			NkString textBeforeCopy, textSource;
			nk_int64 copyDx = 0, copyDy = 0;
			// (24/12) les gestes de NK_EVENEMENTS (souris et clavier rejoués DANS le processus, jamais la vraie
			// souris), et les empreintes avant et après le mur glissé
			NkEditorEventScript script;
			nk_uint64 mousePlanBefore = 0, mouseVolumeBefore = 0;
			nkgui::NkRect zonePlan{0.f, 0.f, 0.f, 0.f}, zoneVolume{0.f, 0.f, 0.f, 0.f}; ///< les deux vues, à la dernière image
			// (24/12, lot 2) les lignes du panneau que la sonde vise par leur nom (« @outil.porte »,
			// « @niveau.1.0 ») : leur rectangle à l'écran, posé à chaque image, et s'il tient dans la découpe du panneau
			struct Target {
					NkString name;
					nkgui::NkRect r{0.f, 0.f, 0.f, 0.f};
					bool visible = false;
			};
			NkVector<Target> targets;
			nk_uint64 roomPlanBefore = 0, roomVolumeBefore = 0;
			// (25/12, dispositions) la disposition montrée (Origine : l'écran d'avant), le panneau des réglages qu'elle
			// ferme, les polices du socle (chargées à la première image d'une disposition), et la sonde des dispositions
			// (NK_PLAN_DISPO_SONDE : photos et changements de disposition aux images dites par le banc)
			planapp::NkPlanAppLayoutState dispo;
			NkEditorPanel *settingsPanel = nullptr;
			bool baseFonts = false;
			NkString layoutProbe;
			nk_int32 imageDispo = 0;
			// (26/12) les boutons du fichier au panneau Réglages, en pixels, pour la sonde : le haut d'« Ouvrir... », le
			// rectangle d'« Enregistrer sous... », la limite du contenu et le bord du panneau (le banc regarde la capture
			// entre les deux : rien ne doit y déborder)
			float32 topFile = 0.f, contentRight = 0.f, panelRight = 0.f;
			nkgui::NkRect subRect{0.f, 0.f, 0.f, 0.f};
			// (26/12) la sonde de la poignée du volume : la hauteur et les annulations avant le geste, le lacet avant la rotation
			nk_int64 handleHeight = 0;
			nk_int32 handleCancel = 0;
			float32 handleYaw = 0.f;
			// (26/12) la sonde du pousser-tirer : les annulations, la hauteur, la largeur de l'ouverture, l'empreinte du plan
			// avant chaque geste, et l'ouverture tenue
			nk_int32 pushCancel = 0;
			nk_int64 pushHeight = 0, pushWidth = 0;
			nk_uint64 pushFingerprint = 0;
			planapp::NkPlanAppOpening pushOpening;
			// (26/12, lot 8) la sonde de l'ouverture tracée sur un mur : les annulations, portes et fenêtres avant le geste
			nk_int32 traceCancel = 0;
			nk_int32 traceDoors = 0, traceWindows = 0;
			// (27/12, lot 10) la sonde de l'élévation : les empreintes du plan et du volume avant une pose
			nk_uint64 elevPlanFingerprint = 0, elevVolumeFingerprint = 0;
	};

	NkPlanApp *gApp = nullptr; ///< pour le résolveur des noms de la sonde (« @sejour.est »)

	/// Le nom du fichier sans son dossier.
	NkString ShortName(const NkString &path) {
		nk_size start = 0;
		for (nk_size i = 0; i < path.Length(); ++i)
			if (path[i] == '/' || path[i] == '\\')
				start = i + 1;
		return path.SubStr(start);
	}

	/// Des mètres (un champ du panneau) en unités du plan (0,1 mm), arrondis.
	nk_int64 Units(float32 meters) {
		return plan::NkPlanRound(static_cast<double>(meters) * 10000.0);
	}

	void Recadrer(planapp::NkPlanAppState &e) {
		e.zoom2D = 1.f;
		e.panX = e.panY = 0.f;
		e.distance = 0.f;
	}

	void OpenBox(NkPlanApp &a, int goal) {
		a.goalBox = goal;
		const NkString start = a.e.path.Empty() ? NkString("Applications/NKPlan/exemples") : a.e.path;
		if (goal == 1) {
			a.box.Open(NkFileDialogMode::NK_FileDialogMode_Open_File, start.CStr(), "Ouvrir un plan");
		} else {
			const NkString name = a.e.path.Empty() ? NkString("plan.nkplan") : ShortName(a.e.path);
			a.box.Open(NkFileDialogMode::NK_FileDialogMode_Save, start.CStr(), "Enregistrer le plan", name.CStr());
		}
		a.box.AddFilter("Plans NKPlan (.nkplan)", "nkplan");
		a.box.AddFilter("Tous les fichiers", "*");
		if (a.shell)
			a.shell->WakeUp(1.f);
	}

	void Save(NkPlanApp &a) {
		if (a.e.path.Empty())
			OpenBox(a, 2);
		else
			(void)planapp::NkPlanAppSave(a.e, a.e.path.CStr());
	}

	/// (24/12, lot 2) Le rectangle de la dernière ligne du panneau, sous un nom que la sonde peut viser.
	void SetTarget(NkPlanApp &a, nkgui::NkGuiContext &ui, const NkString &name) {
		const nkgui::NkRect r = ui.lastItemRect;
		const nkgui::NkRect d = ui.DL().CurrentClip();
		const bool visible = r.w > 0.f && r.h > 0.f && r.x >= d.x && r.y >= d.y && r.x + r.w <= d.x + d.w + 0.5f && r.y + r.h <= d.y + d.h + 0.5f;
		for (nk_size k = 0; k < a.targets.Size(); ++k)
			if (a.targets[k].name == name) { // (26/12) .name : faux renommage d'avant la fusion, le champ de Cible est « nom »
				a.targets[k].r = r;
				a.targets[k].visible = visible;
				return;
			}
		NkPlanApp::Target c;
		c.name = name;
		c.r = r;
		c.visible = visible;
		a.targets.PushBack(c);
	}

	void SetTints(NkPlanApp &a) {
		const NkTheme &t = a.shell->KitTheme();
		a.tints.background = NkThemeUnpack(t.Get(NkRole::NK_Role_Window_Bg));
		a.tints.panneau = NkThemeUnpack(t.Get(NkRole::NK_Role_Panel_Bg));
		a.tints.text = NkThemeUnpack(t.Get(NkRole::NK_Role_Text));
		a.tints.softText = NkThemeUnpack(t.Get(NkRole::NK_Role_Text_Muted));
		a.tints.accent = NkThemeUnpack(t.Get(NkRole::NK_Role_Accent_UI));
	}

	// ── (25/12, dispositions) LES DISPOSITIONS : le choix, les polices du socle, les cibles de la sonde ────────────
	/// Un composant de la disposition, sous un nom que la sonde peut viser (« @dispo.outil.piece »).
	void LayoutTarget(void *u, const char *name, const nkgui::NkRect &r) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(u);
		const NkString n(name);
		for (nk_size k = 0; k < a.targets.Size(); ++k)
			if (a.targets[k].name == n) {
				a.targets[k].r = r;
				a.targets[k].visible = r.w > 0.f && r.h > 0.f;
				return;
			}
		NkPlanApp::Target c;
		c.name = n;
		c.r = r;
		c.visible = r.w > 0.f && r.h > 0.f;
		a.targets.PushBack(c);
	}

	bool UploadFont(void *u, const nkgui::NkGuiFont &f) {
		NkEditorShell *shell = static_cast<NkEditorShell *>(u);
		return shell && shell->Renderer() && shell->Renderer()->UploadFontGray8(f.TexId(), f.pixels, f.atlasW, f.atlasH);
	}

	bool MutationDispo(const char *name) {
		const char *v = env::GetEnvVar("NK_PLAN_DISPO_MUTATION");
		return v != nullptr && NkString(v) == name;
	}

	/// La porte du menu « Affichage > Disposition » (et de la sonde) : montre la disposition, ferme ou rouvre le panneau
	/// des réglages et la barre d'état du kit, et garde le choix si « garder ».
	void ChooseLayout(NkPlanApp &a, planapp::NkPlanAppLayout d, bool keep) {
		if (!planapp::NkPlanAppLayoutReady(d) || MutationDispo("menu_debranche"))
			return;
		a.dispo.layout = d;
		const bool origin = d == planapp::NkPlanAppLayout::NK_PlanAppLayout_Origin;
		// le panneau des réglages : retiré de son ancrage hors d'Origine (sa feuille se replie), rouvert en Origine ; la
		// barre de défilement du dock se tait hors d'Origine ; la barre d'état du kit reste, la disposition y écrit
		// (25/12, lot 3) FocusPanel seulement quand le panneau REVIENT (il était fermé par A, B ou C). Au départ en Origine, le
		// panneau est déjà ouvert et la coquille l'ancre à gauche à son premier tour (BootstrapDocking) ; FocusPanel appelé
		// AVANT ce premier tour l'ancrait seul, et les vues arrivaient ensuite en ONGLET à côté de lui (banc 14 : VUES
		// plan=10,76,785,798 au lieu de 330,48,606,826, et les lignes du panneau cachées sous l'onglet « Plan et volume »).
		// Avant :
		//   a.settingsPanel->SetOpen(origine);
		//   if (origine && a.shell)
		//       (void)a.shell->FocusPanel(a.settingsPanel->Title());
		// Contre-épreuve NK_PLAN_APP_MUTATION=reglages_au_depart : FocusPanel comme avant, le banc doit rougir (reglages_a_gauche).
		if (a.settingsPanel) {
			if (!origin && a.shell)
				a.shell->DetachPanel(a.settingsPanel->Title());
			const char *mut = env::GetEnvVar("NK_PLAN_APP_MUTATION");
			const bool sameAsBefore = mut != nullptr && NkString(mut) == "reglages_au_depart";
			const bool returns = origin && (sameAsBefore || !a.settingsPanel->IsOpen());
			a.settingsPanel->SetOpen(origin);
			if (returns && a.shell)
				(void)a.shell->FocusPanel(a.settingsPanel->Title());
		}
		if (a.shell) {
			a.shell->SetDockScrollbarVisible(origin);
			if (origin)
				a.shell->SetFooter("", "");
		}
		if (keep)
			(void)planapp::NkPlanAppLayoutWrite(d);
	}

	/// La disposition choisie, sur tout le panneau du centre (sa découpe), à la place des deux vues d'origine.
	void DrawLayout(NkPlanApp &a, nkgui::NkGuiContext &ui) {
		if (!a.baseFonts) {
			a.baseFonts = true;
			const nk_int32 n = planapp::NkPlanBaseFonts(ui.font, (ui.font && ui.font->sizeLoaded > 1.f) ? ui.font->sizeLoaded : 14.f,
														   &UploadFont, a.shell);
			if (!a.layoutProbe.Empty())
				(void)NkFile::AppendAllText((a.layoutProbe + "/journal.txt").CStr(), NkString::Format("POLICES socle=%d\n", static_cast<int>(n)).CStr());
		}
		const nkgui::NkRect split = ui.DL().CurrentClip();
		// la hauteur visible est réservée, comme le panneau d'origine : le panneau ne défile pas
		const float32 visible = (split.y + split.h) - ui.layout.cursor.y - 4.f;
		(void)ui.NextItemRect(0.f, visible > 60.f ? visible : 60.f);
		planapp::NkPlanAppDispoCtx c;
		c.e = &a.e;
		c.planFingerprint = &a.planFingerprint;
		c.volumeFingerprint = &a.volumeFingerprint;
		c.setTarget = &LayoutTarget;
		c.u = &a;
		c.foot = +[](void *u, const char *g, const char *d) { static_cast<NkPlanApp *>(u)->shell->SetFooter(g, d); };
		planapp::NkPlanAppDispoIntention it;
		planapp::NkPlanAppDrawLayout(ui, split, a.dispo, c, it);
		a.zonePlan = a.dispo.zonePlan;
		a.zoneVolume = a.dispo.zoneVolume;
		if (it.open)
			OpenBox(a, 1);
		if (it.save)
			Save(a);
	}

	// ── LE PANNEAU DES RÉGLAGES ───────────────────────────────────────────────────────────────────────────────
	class NkPlanSettingsPanel : public NkEditorPanel {
		public:
			explicit NkPlanSettingsPanel(NkPlanApp &a) : NkEditorPanel("nkplan.reglages", "Réglages", NkEditorDockSide::NK_EditorDockSide_Left), mA(a) {
			}
			void OnUI(NkEditorFrameContext &ec) override {
				nkgui::NkGuiContext &ui = ec.Ui();
				planapp::NkPlanAppState &e = mA.e;
				plan::NkPlanDocument &d = e.doc;
				// le fichier
				ec.Text(e.path.Empty() ? "Aucun fichier" : ShortName(e.path).CStr());
				if (e.modified)
					ec.Text("modifié, non enregistré");
				if (ec.Button("Ouvrir..."))
					OpenBox(mA, 1);
				mA.topFile = ui.layout.prevItem.y; // (26/12) pour la sonde
				ui.SameLine();
				if (ec.Button("Enregistrer"))
					Save(mA);
				// (26/12) « Enregistrer sous... » passe à la ligne quand il ne tient plus à droite d'« Enregistrer » : le
				// bord du panneau le coupait (capture du banc 15). Sa largeur est celle que nkgui::Button lui donne (texte,
				// deux marges, 6 px). Contre-épreuve NK_PLAN_APP_MUTATION=sous_coupe : toujours sur la même ligne.
				// Avant : ui.SameLine(); sans condition.
				{
					const char *sub = "Enregistrer sous...";
					const float32 lSub = ((ui.font && ui.font->Valid()) ? ui.font->MeasureWidth(sub) : 40.f) + ui.theme.framePadX * 2.f + 6.f;
					const float32 rest = (ui.layout.region.x + ui.layout.region.w - ui.layout.padding) -
										  (ui.layout.prevItem.x + ui.layout.prevItem.w + ui.layout.itemSpacingX);
					const char *mut = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					if (lSub <= rest || (mut != nullptr && NkString(mut) == "sous_coupe"))
						ui.SameLine();
				}
				if (ec.Button("Enregistrer sous..."))
					OpenBox(mA, 2);
				mA.subRect = ui.layout.prevItem; // (26/12) pour la sonde
				mA.panelRight = ui.layout.region.x + ui.layout.region.w;
				mA.contentRight = mA.panelRight - ui.layout.padding;
				// (24/12) le dernier changement (mur glissé, réglage) se défait
				if (!e.annulations.Empty() && ec.Button(NkString::Format("Annuler (%d)", static_cast<int>(e.annulations.Size())).CStr()))
					(void)planapp::NkPlanAppCancel(e);
				if (!e.message.Empty())
					nkgui::TextWrapped(ui, e.message.CStr());
				if (!e.open)
					return;
				ec.Separator();
				// la vue 2D
				ec.Text("Vue 2D");
				if (nkgui::Selectable(ui, "Le niveau choisi", !e.mass))
					e.mass = false;
				if (d.hasTerrain && nkgui::Selectable(ui, "Le plan de masse", e.mass))
					e.mass = true;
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
				static const char *const kTools[] = {"Sélection##outil_selection", "Porte##outil_porte", "Fenêtre##outil_fenetre", "Gomme##outil_gomme",
													  "Pièce##outil_piece",			"Pousser-tirer##outil_pousser"};
				static const char *const kTargets[] = {"outil.selection", "outil.porte", "outil.fenetre", "outil.gomme", "outil.piece", "outil.pousser"};
				for (nk_uint8 k = 0; k < 6; ++k) {
					const planapp::NkPlanAppTool o = static_cast<planapp::NkPlanAppTool>(k);
					if (nkgui::Selectable(ui, kTools[k], e.tool == o))
						e.tool = o;
					SetTarget(mA, ui, NkString(kTargets[k]));
				}
				static const char *const kHelps[] = {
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
				nkgui::TextWrapped(ui, kHelps[static_cast<nk_size>(e.tool)]);
				// (26/12, lot 5) LE MUR CHOISI (un clic sur un mur, Sélection) : la commande « Doubler le mur »
				// les boutons se suivent sur une ligne tant qu'ils tiennent (le panneau ne défile pas au banc : les
				// derniers boutons d'une colonne sortaient de la fenêtre, essai 7) ; le texte avant « ## » seul compte
				// (27/12, lot 10) définie ici, avant le mur choisi (son bouton « Vue de face ») ; elle était plus bas, dans la copie
				// d'un niveau, qui s'en sert toujours
				auto appendAfter = [&](const char *label) {
					nk_size n = 0;
					while (label[n] && !(label[n] == '#' && label[n + 1] == '#'))
						++n;
					const NkString vu = NkString(label).SubStr(0, n);
					const float32 l = ((ui.font && ui.font->Valid()) ? ui.font->MeasureWidth(vu.CStr()) : 40.f) + ui.theme.framePadX * 2.f + 6.f;
					const float32 rest = (ui.layout.region.x + ui.layout.region.w - ui.layout.padding) -
										  (ui.layout.prevItem.x + ui.layout.prevItem.w + ui.layout.itemSpacingX);
					if (l <= rest)
						ui.SameLine();
				};
				// (27/12, lot 10) le texte dit aussi la vue de face (double-clic sur le mur, ou le bouton) ; avant : « ... puis Entrée. »
				if (e.chosenWall) {
					nkgui::TextWrapped(ui, (NkString("Mur choisi : ") + planapp::NkPlanAppMeters(e.chosen.a - e.chosen.de) +
											" m. Taper la distance (la souris sur le plan) puis Entrée ; double-clic : sa vue de face.")
											   .CStr());
					nk_int64 distance = 10000; // 1 m tant que rien n'est tapé
					double input = 0.0, rank = 1.0;
					bool comma = false;
					for (nk_size q = 0; q < e.doubleInput.Length(); ++q) {
						const char ch = e.doubleInput.CStr()[q];
						if (ch == ',')
							comma = true;
						else if (comma)
							input += static_cast<double>(ch - '0') * (rank *= 0.1);
						else
							input = input * 10.0 + static_cast<double>(ch - '0');
					}
					if (!e.doubleInput.Empty())
						distance = plan::NkPlanRound(input * 10000.0);
					const bool doubleClicked = ec.Button((NkString("Doubler le mur (") + planapp::NkPlanAppMeters(distance) + " m)##mur_doubler").CStr());
					SetTarget(mA, ui, NkString("mur.doubler"));
					// (27/12, lot 10) LA VUE DE FACE du mur choisi, sur la même ligne si elle y tient ; le mur reste choisi
					{
						const char *label = "Vue de face##mur_elevation";
						appendAfter(label);
						const bool face = ec.Button(label);
						SetTarget(mA, ui, NkString("mur.elevation"));
						if (face) {
							const planapp::NkPlanAppWall chosen = e.chosen;
							(void)planapp::NkPlanAppOpenElevation(e, chosen, 1, "panneau");
						}
					}
					if (doubleClicked) {
						const planapp::NkPlanAppWall chosen = e.chosen;
						e.chosenWall = !planapp::NkPlanAppDoubleWall(e, chosen, distance);
					}
				}
				// (26/12, lot 6) LA HAUTEUR DU MUR CHOISI : muret, garde-corps, mur plus haut ; le mur reste choisi
				if (e.chosenWall) {
					const planapp::NkPlanAppWall chosen = e.chosen;
					const plan::NkPlanLevel *lvl = planapp::NkPlanAppLevel(e);
					const nk_int64 propre = planapp::NkPlanAppWallHeight(e, chosen);
					float32 h = static_cast<float32>(propre ? propre : (lvl ? lvl->h : 0)) / 10000.f;
					nk_int64 wanted = -1;
					if (nkgui::InputFloat(ui, "Hauteur du mur (m)", h, 0.05f, 0.2f, 8.f))
						wanted = Units(h);
					const bool lowWallClicked = ec.Button("Muret (1,00 m)##mur_muret");
					SetTarget(mA, ui, NkString("mur.muret"));
					const bool usage = ec.Button("Hauteur du niveau##mur_usage");
					SetTarget(mA, ui, NkString("mur.usage"));
					wanted = lowWallClicked ? 10000 : (usage ? 0 : wanted);
					if (wanted >= 0 && planapp::NkPlanAppSetWallHeight(e, chosen, wanted))
						e.chosenRevision = e.revision;
				}
				nkgui::TextWrapped(ui, "Glisser ailleurs déplace la vue ; molette : zoom. Sur le volume : glisser pour tourner. Ctrl+Z annule.");
				ec.Separator();
				// les niveaux, et la hauteur du niveau montré
				ec.Text("Niveaux");
				for (nk_size b = 0; b < d.buildings.Size(); ++b)
					for (nk_size n = 0; n < d.buildings[b].levels.Size(); ++n) {
						const NkString label = NkString::Format("%s · %s##niv%d_%d", d.buildings[b].name.CStr(), d.buildings[b].levels[n].name.CStr(),
															  static_cast<int>(b), static_cast<int>(n));
						const bool chosen = !e.mass && static_cast<nk_int32>(b) == e.building && static_cast<nk_int32>(n) == e.level;
						if (nkgui::Selectable(ui, label.CStr(), chosen)) {
							e.building = static_cast<nk_int32>(b);
							e.level = static_cast<nk_int32>(n);
							e.mass = false;
						}
						SetTarget(mA, ui, NkString::Format("niveau.%d.%d", static_cast<int>(b), static_cast<int>(n))); // (24/12)
					}
				if (const plan::NkPlanLevel *lvl = planapp::NkPlanAppLevel(e)) {
					float32 h = static_cast<float32>(lvl->h) / 10000.f;
					if (nkgui::InputFloat(ui, "Hauteur du niveau (m)", h, 0.05f, 2.f, 8.f))
						(void)planapp::NkPlanAppSetLevelHeight(e, static_cast<nk_size>(e.building), static_cast<nk_size>(e.level),
																	Units(h));
				}
				// (26/12, lot 7) LA COPIE DU NIVEAU MONTRÉ : au-dessus (les niveaux du dessus montent), dans un bâtiment neuf
				// (décalé : 3 m à l'est de tout ce qui est bâti tant que rien n'est tapé), ou sur un autre bâtiment (au-dessus de
				// son niveau le plus haut, coin bas-gauche calé sur le sien). La copie devient le niveau montré.
				if (planapp::NkPlanAppLevel(e) && !e.mass) {
					const nk_size bldg = static_cast<nk_size>(e.building), lvl = static_cast<nk_size>(e.level);
					// (27/12, lot 10) appendAfter est définie plus haut (avant le mur choisi) ; elle était ici, à l'identique
					ec.Text("Copier ce niveau :");
					const bool above = ec.Button("Au-dessus##niv_copier_dessus");
					SetTarget(mA, ui, NkString("niveau.copier"));
					appendAfter("Bâtiment neuf##niv_copier_neuf");
					const bool newBuilding = ec.Button("Bâtiment neuf##niv_copier_neuf");
					SetTarget(mA, ui, NkString("niveau.neuf"));
					nk_int32 sur = -1;
					bool first = true;
					for (nk_size b = 0; b < d.buildings.Size(); ++b) {
						if (b == bldg)
							continue;
						// l'identifiant, court, plutôt que le nom (un nom long sortirait du panneau)
						const NkString label = NkString("Sur « ") + d.buildings[b].id + NkString::Format(" »##niv_copier_sur%d", static_cast<int>(b));
						if (!first)
							appendAfter(label.CStr());
						first = false;
						if (ec.Button(label.CStr()))
							sur = static_cast<nk_int32>(b);
						SetTarget(mA, ui, NkString::Format("niveau.sur.%d", static_cast<int>(b)));
					}
					// le décalage du bâtiment neuf, sous les boutons
					if (!e.typedOffset)
						planapp::NkPlanAppNewOffset(e, bldg, lvl, e.offsetX, e.offsetY);
					float32 dxm = static_cast<float32>(e.offsetX) / 10000.f, dym = static_cast<float32>(e.offsetY) / 10000.f;
					if (nkgui::InputFloat(ui, "Neuf : décalage x (m)", dxm, 0.5f, -500.f, 500.f))
						e.offsetX = Units(dxm), e.typedOffset = true;
					if (nkgui::InputFloat(ui, "Neuf : décalage y (m)", dym, 0.5f, -500.f, 500.f))
						e.offsetY = Units(dym), e.typedOffset = true;
					if (above) {
						(void)planapp::NkPlanAppDuplicateLevel(e, bldg, lvl, bldg, 0, 0);
					} else if (newBuilding) {
						if (planapp::NkPlanAppDuplicateLevel(e, bldg, lvl, d.buildings.Size(), e.offsetX, e.offsetY))
							e.typedOffset = false;
					} else if (sur >= 0) {
						nk_int64 dx = 0, dy = 0;
						if (planapp::NkPlanAppOffsetOn(e, bldg, lvl, static_cast<nk_size>(sur), dx, dy))
							(void)planapp::NkPlanAppDuplicateLevel(e, bldg, lvl, static_cast<nk_size>(sur), dx, dy);
					}
				}
				ec.Separator();
				// l'acrotère des toits plats
				ec.Text("Acrotère des toits plats");
				bool rule = d.hasParapet;
				if (ec.Checkbox("Hauteur écrite dans le plan", rule))
					(void)planapp::NkPlanAppSetParapet(e, rule, rule ? plan::NK_PLAN_PARAPET_HEIGHT : 0);
				if (d.hasParapet) {
					float32 h = static_cast<float32>(d.parapetHeight) / 10000.f;
					if (nkgui::InputFloat(ui, "Hauteur de l'acrotère (m)", h, 0.05f, 0.f, 3.f))
						(void)planapp::NkPlanAppSetParapet(e, true, Units(h));
				} else {
					ec.Text("0,50 m par défaut (0 : aucun acrotère)");
				}
				// le côté de la rue
				if (d.hasTerrain) {
					ec.Separator();
					ec.Text("Côté de la rue");
					const NkString c = d.terrain.streetSide.Empty() ? NkString("sud") : d.terrain.streetSide;
					static const char *kDimensions[4] = {"sud", "nord", "est", "ouest"};
					for (const char *k : kDimensions)
						if (nkgui::Selectable(ui, NkString::Format("Rue au %s##rue_%s", k, k).CStr(), c == k))
							(void)planapp::NkPlanAppSetStreetSide(e, k);
				}
				// les chiffres
				ec.Separator();
				ec.Text("Chiffres");
				ec.Text((NkString("Emprise au sol : ") + plan::NkPlanQuartersFr(e.totalFootprint) + " m²").CStr());
				if (d.hasTerrain)
					ec.Text((NkString("CES : ") + planapp::NkPlanAppMeters(e.ces)).CStr());
				ec.Text(NkString::Format("Volume des boîtes : %.2f m³", e.volumeBoxes).CStr());
				ec.Text(NkString::Format("Volume des acrotères : %.2f m³", e.volumeAcrotere).CStr());
				ec.Text(NkString::Format("%d boîtes, %d solides", static_cast<int>(e.model.boxes.Size()), static_cast<int>(e.solides)).CStr());
				nkgui::TextWrapped(ui, e.rules.CStr());
			}

		private:
			NkPlanApp &mA;
	};

	// ── LE PANNEAU DES VUES ───────────────────────────────────────────────────────────────────────────────────
	class NkPlanViewsPanel : public NkEditorPanel {
		public:
			explicit NkPlanViewsPanel(NkPlanApp &a) : NkEditorPanel("nkplan.vues", "Plan et volume", NkEditorDockSide::NK_EditorDockSide_Center), mA(a) {
			}
			void OnUI(NkEditorFrameContext &ec) override {
				nkgui::NkGuiContext &ui = ec.Ui();
				SetTints(mA);
				// (25/12, dispositions) hors d'« Origine », la disposition choisie occupe tout le panneau
				if (mA.dispo.layout != planapp::NkPlanAppLayout::NK_PlanAppLayout_Origin) {
					DrawLayout(mA, ui);
					return;
				}
				// (24/12) LA HAUTEUR QUI SE VOIT. La région d'un panneau ancré qui défile mesure 1 000 000 px de
				// haut : AvailHeight seul donnait un cadre d'un million de pixels, le plan et le volume centrés à y = 500 000,
				// hors de l'écran (capture pendant_souris.bmp du premier banc : les deux vues vides). On la coupe par le
				// rectangle de découpe, comme NKCode (Panels.h) et NKCharacterStudio (NkCsfPanneaux.cpp). Avant :
				//   const float32 h = ui.AvailHeight();
				// Contre-épreuve NK_PLAN_APP_MUTATION=hauteur_brute : la hauteur d'avant, le banc doit rougir (VUES dedans=0).
				float32 h = ui.AvailHeight();
				const nkgui::NkRect split = ui.DL().CurrentClip();
				const float32 visible = (split.y + split.h) - ui.layout.cursor.y - 4.f;
				static const bool rawHeight = []() {
					const char *v = env::GetEnvVar("NK_PLAN_APP_MUTATION");
					return v != nullptr && NkString(v) == "hauteur_brute";
				}();
				if (visible > 1.f && visible < h && !rawHeight)
					h = visible;
				const nkgui::NkRect r = ui.NextItemRect(0.f, h > 60.f ? h : 60.f);
				const float32 w2 = r.w * 0.56f;
				const nkgui::NkRect left{r.x, r.y, w2 - 3.f, r.h};
				const nkgui::NkRect right{r.x + w2 + 3.f, r.y, r.w - w2 - 3.f, r.h};
				mA.zonePlan = left;
				mA.zoneVolume = right;
				planapp::NkPlanAppDrawPlan(ui, left, mA.e, mA.tints, mA.planFingerprint);
				planapp::NkPlanAppDrawVolume(ui, right, mA.e, mA.tints, mA.volumeFingerprint);
			}

		private:
			NkPlanApp &mA;
	};

	// ── LE MENU, LA SURCOUCHE (la boîte de fichiers), LES COMMANDES ─────────────────────────────────────────────
	void NkPlanMenus(NkEditorFrameContext &ec, void *user) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		nkgui::NkGuiContext &ui = ec.Ui();
		// (01/01/2027) la marque du logo dans la barre de titre : le kit la pose dans un carré de 62 % de la barre
		static apps::NkAppLogoCache logo;
		const int32 place = static_cast<int32>((ui.ItemHeight() + ui.S(10.f)) * 0.62f + 0.5f);
		int32 used = 0;
		const uint32 mark = logo.Texture(*a.shell, "Applications/NKPlan/Resources/logo/", "nkplan", place, place, used);
		if (mark != 0u)
			a.shell->SetTitleLogo(mark);
		if (nkgui::BeginMenu(ui, "Fichier")) {
			if (nkgui::MenuItem(ui, "Ouvrir...", "Ctrl+O"))
				OpenBox(a, 1);
			if (nkgui::MenuItem(ui, "Enregistrer", "Ctrl+S", a.e.open))
				Save(a);
			if (nkgui::MenuItem(ui, "Enregistrer sous...", nullptr, a.e.open))
				OpenBox(a, 2);
			if (nkgui::MenuItem(ui, "Quitter"))
				a.shell->RequestClose();
			nkgui::EndMenu(ui);
		}
		if (nkgui::BeginMenu(ui, "Édition")) { // (24/12)
			if (nkgui::MenuItem(ui, "Annuler", "Ctrl+Z", !a.e.annulations.Empty()))
				(void)planapp::NkPlanAppCancel(a.e);
			nkgui::EndMenu(ui);
		}
		if (nkgui::BeginMenu(ui, "Affichage")) {
			if (nkgui::MenuItem(ui, "Le niveau choisi", nullptr, true, !a.e.mass))
				a.e.mass = false;
			if (nkgui::MenuItem(ui, "Le plan de masse", nullptr, a.e.doc.hasTerrain, a.e.mass))
				a.e.mass = true;
			if (nkgui::MenuItem(ui, "Recadrer les vues"))
				Recadrer(a.e);
			// (25/12, dispositions) les dispositions de l'écran ; le choix est gardé (%USERPROFILE%/.nkplan_reglages.cfg)
			for (nk_size k = 0; k < static_cast<nk_size>(planapp::NkPlanAppLayout::NK_PlanAppLayout_Count); ++k) {
				const planapp::NkPlanAppLayout d = static_cast<planapp::NkPlanAppLayout>(k);
				const NkString label = NkString("Disposition : ") + planapp::NkPlanAppLayoutName(d);
				if (nkgui::MenuItem(ui, label.CStr(), nullptr, planapp::NkPlanAppLayoutReady(d), a.dispo.layout == d))
					ChooseLayout(a, d, true);
			}
			nkgui::EndMenu(ui);
		}
	}

	void NkPlanOverlay(NkEditorFrameContext &ec, void *user) {
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		if (!a.box.opened || ec.ui == nullptr)
			return;
		(void)NkFileDialogDraw(ec.Ui(), a.box, NkFileDialogStyleFromTheme(a.shell->KitTheme()));
		if (a.box.cancelled)
			a.box.cancelled = false;
		if (!a.box.confirmed)
			return;
		a.box.confirmed = false;
		if (a.box.results.Empty())
			return;
		const NkString path = a.box.results[0];
		if (a.goalBox == 1 && planapp::NkPlanAppOpen(a.e, path.CStr()))
			Recadrer(a.e);
		else if (a.goalBox == 2)
			(void)planapp::NkPlanAppSave(a.e, path.CStr());
		a.goalBox = 0;
	}

	// ── LA SONDE ──────────────────────────────────────────────────────────────────────────────────────────────
	void Journal(NkPlanApp &a, const NkString &line) {
		const NkString path = a.probe + "/journal.txt";
		(void)NkFile::AppendAllText(path.CStr(), (line + "\n").CStr());
	}

	NkString Photo(NkPlanApp &a, const char *name) {
		const NkString path = a.probe + "/" + name;
		const bool ok = a.shell->Renderer() && a.shell->Renderer()->CaptureNext(path.CStr());
		return NkString::Format("CAPTURE %s %s", name, ok ? "demandee" : "refusee");
	}

	NkString Digits(const NkPlanApp &a) {
		return NkString::Format("boites=%.6f acroteres=%.6f emprise=%lld ces=%lld primitives_plan=%d primitives_volume=%d", a.e.volumeBoxes,
								a.e.volumeAcrotere, static_cast<long long>(a.e.totalFootprint), static_cast<long long>(a.e.ces), a.planFingerprint.primitives,
								a.volumeFingerprint.primitives);
	}

	/// (27/12, lot 10) L'ÉLÉVATION vue par la sonde : d'où elle a été ouverte, le mur, le côté regardé, le sens de l'écran MESURÉ
	/// (+1 : le bout « a » du mur est à droite du bout « de », par la porte des points de l'élévation), le niveau, la longueur, la
	/// hauteur du niveau, les ouvertures qu'elle a DESSINÉES (« f:centre,largeur,allège,hauteur » ou « p:… », dans l'ordre du
	/// dessin) et les axes des niveaux voisins dessinés en repère.
	NkString ElevationLine(const planapp::NkPlanAppState &e) {
		const planapp::NkPlanAppElevation &v = e.elev;
		const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
		NkString list;
		for (nk_int32 k = 0; k < v.openings && k < planapp::NK_PLAN_APP_ELEV_OPENINGS_MAX; ++k) {
			const planapp::NkPlanAppOpeningElev &d = v.drawn[static_cast<nk_size>(k)];
			if (!list.Empty())
				list += ";";
			list += NkString::Format("%s:%lld,%lld,%lld,%lld", d.door ? "p" : "f", static_cast<long long>((d.u0 + d.u1) / 2), static_cast<long long>(d.u1 - d.u0),
									  static_cast<long long>(d.z0), static_cast<long long>(d.z1 - d.z0));
		}
		float32 xd = 0.f, yd = 0.f, xa = 0.f, ya = 0.f;
		int right = 0;
		if (planapp::NkPlanAppPointElevation(e, static_cast<double>(v.wall.de) / 10000.0, 0.0, xd, yd) &&
			planapp::NkPlanAppPointElevation(e, static_cast<double>(v.wall.a) / 10000.0, 0.0, xa, ya))
			right = xa > xd ? 1 : -1;
		return NkString::Format("ouverte=%d par=%s mur=%s,%lld,%lld,%lld cote=%d droite=%d vue=%d.%d longueur=%lld hauteur=%lld ouvertures=%d liste=%s reperes=%d",
								v.open ? 1 : 0, v.par.Empty() ? "aucun" : v.par.CStr(), v.wall.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h",
								static_cast<long long>(v.wall.pos), static_cast<long long>(v.wall.de), static_cast<long long>(v.wall.a), static_cast<int>(v.dimension), right,
								static_cast<int>(e.building), static_cast<int>(e.level), static_cast<long long>(v.wall.a - v.wall.de), static_cast<long long>(n ? n->h : -1),
								static_cast<int>(v.openings), list.Empty() ? "aucune" : list.CStr(), static_cast<int>(v.marks));
	}

	/// (27/12, lot 10) La dernière fenêtre du niveau montré se retrouve-t-elle PAREIL dans le plan et dans le volume ? Le plan :
	/// la porte de la souris (NkPlanAppOpeningUnderPoint) au point nommé « pointPlan » la trouve, et c'est elle (même ligne, même
	/// centre, même largeur) ; le volume : la maquette (que le volume dessine) a son vitrage sur ce mur, au rang du niveau montré,
	/// dans la largeur de la fenêtre (ses bornes, en unités, au-dessus du sol du niveau).
	NkString SamePlanAndVolume(const planapp::NkPlanAppState &e, const char *pointPlan) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
		if (!n || n->windows.Empty())
			return NkString("plan=0 volume=0 vitrage=aucun");
		const plan::NkPlanWindow &f = n->windows[n->windows.Size() - 1];
		float32 px = 0.f, py = 0.f;
		planapp::NkPlanAppOpening o;
		bool vuPlan = false;
		if (planapp::NkPlanAppPointNomme(e, pointPlan, px, py) && planapp::NkPlanAppOpeningUnderPoint(e, px, py, o) && o.found && !o.door &&
			o.index < n->windows.Size()) {
			const plan::NkPlanWindow &g = n->windows[o.index];
			vuPlan = g.orientation == f.orientation && g.pos == f.pos && g.center == f.center && g.width == f.width;
		}
		const nk_int32 rank = planapp::NkPlanAppLevelRank(e);
		const bool vert = f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
		const nk_int64 axis2 = 2 * f.pos, b0 = 2 * (f.center - f.width / 2), b1 = 2 * (f.center + f.width / 2);
		nk_int32 glazing = 0;
		nk_int64 v0 = 0, v1 = 0, w0 = 0, w1 = 0;
		for (nk_size i = 0; i < e.model.boxes.Size(); ++i) {
			const plan::NkPlanBox &b = e.model.boxes[i];
			const nk_int64 n0 = vert ? b.x0 : b.y0, n1 = vert ? b.x1 : b.y1, l0 = vert ? b.y0 : b.x0, l1 = vert ? b.y1 : b.x1;
			if (b.kind != plan::NkPlanBoxKind::NK_PlanBoxKind_Glazing || b.level != rank || n0 < axis2 - 4000 || n1 > axis2 + 4000 || l0 < b0 || l1 > b1)
				continue;
			if (glazing == 0) {
				v0 = l0 / 2, v1 = l1 / 2;
				w0 = b.z0 / 2 - n->z, w1 = b.z1 / 2 - n->z;
			}
			++glazing;
		}
		return NkString::Format("plan=%d volume=%d vitrage=%lld,%lld,%lld,%lld", vuPlan ? 1 : 0, static_cast<int>(glazing), static_cast<long long>(v0),
								static_cast<long long>(v1), static_cast<long long>(w0), static_cast<long long>(w1));
	}

	/// (26/12, lot 7) Le texte canonique d'un niveau seul (un document d'un bâtiment, d'un niveau), id, noms et z mis à part :
	/// deux niveaux identiques à cela près ont le même texte.
	NkString LevelText(const plan::NkPlanDocument &d, const plan::NkPlanLevel &n) {
		plan::NkPlanDocument single;
		single.version = d.version;
		single.exteriorWall = d.exteriorWall;
		single.interiorWall = d.interiorWall;
		plan::NkPlanBuilding b;
		b.id = "b";
		b.name = "b";
		b.levels.PushBack(n);
		b.levels[0].id = "n";
		b.levels[0].name = "n";
		b.levels[0].shortName = "n";
		b.levels[0].z = 0;
		single.buildings.PushBack(b);
		return plan::NkPlanWrite(single);
	}

	/// (26/12, lot 7) La copie « c » est-elle la source « s » décalée de (dx, dy) EXACTEMENT, champ par champ ? Ce calcul
	/// est celui de la sonde, écrit à part de la porte (NkPlanAppDuplicateLevel) : il rend la première liste fautive, vide
	/// si tout tombe juste.
	NkString OffsetFault(const plan::NkPlanLevel &s, const plan::NkPlanLevel &c, nk_int64 dx, nk_int64 dy) {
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
			const bool roof = f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Gable_Roof || f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Hip_Roof ||
							  f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Vault_Roof;
			const bool poly = f.kind == plan::NkPlanShapeKind::NK_PlanShapeKind_Polygon_Hall;
			if (roof && (g.rect.x0 != f.rect.x0 + dx || g.rect.x1 != f.rect.x1 + dx || g.rect.y0 != f.rect.y0 + dy || g.rect.y1 != f.rect.y1 + dy))
				return "formes_toits";
			if (!roof && !poly && (g.cx != f.cx + dx || g.cy != f.cy + dy))
				return "formes_centres";
		}
		if (s.curvedOpenings.Size() != c.curvedOpenings.Size())
			return "ouvertures_courbes";
		for (nk_size i = 0; i < s.curvedOpenings.Size(); ++i)
			if (!(s.curvedOpenings[i].shape == c.curvedOpenings[i].shape) || s.curvedOpenings[i].angle != c.curvedOpenings[i].angle ||
				s.curvedOpenings[i].center != c.curvedOpenings[i].center || s.curvedOpenings[i].width != c.curvedOpenings[i].width)
				return "ouvertures_courbes";
		if (s.wallHeights.Size() != c.wallHeights.Size())
			return "hauteurs";
		for (nk_size i = 0; i < s.wallHeights.Size(); ++i) {
			const plan::NkPlanWallHeight &m = s.wallHeights[i], &w = c.wallHeights[i];
			const bool v = m.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
			if (w.h != m.h || w.pos != m.pos + (v ? dx : dy) || w.from != m.from + (v ? dy : dx) || w.to != m.to + (v ? dy : dx))
				return "hauteurs";
		}
		return NkString();
	}

	/// (26/12, lot 7) Les identifiants de niveau du document sont-ils tous différents ?
	bool UniqueLevelIds(const plan::NkPlanDocument &d) {
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size n = 0; n < d.buildings[b].levels.Size(); ++n)
				for (nk_size c = 0; c < d.buildings.Size(); ++c)
					for (nk_size m = 0; m < d.buildings[c].levels.Size(); ++m)
						if ((b != c || n != m) && d.buildings[b].levels[n].id == d.buildings[c].levels[m].id)
							return false;
		return true;
	}

	/// (24/12) Les rectangles d'une pièce d'un niveau, en unités : « x0,y0,x1,y1 » (« absente » sinon).
	NkString RoomRects(const plan::NkPlanLevel *n, const char *id) {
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
	int OpeningsOnX(const planapp::NkPlanAppState &e, nk_int64 pos) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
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
	NkString DoorsBetween(const plan::NkPlanLevel *n, const char *a, const char *b) {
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
	NkString WindowsOf(const plan::NkPlanLevel *n, const char *room) {
		NkString s;
		for (nk_size i = 0; n && i < n->windows.Size(); ++i) {
			const plan::NkPlanWindow &f = n->windows[i];
			if (!(f.room == room))
				continue;
			s += NkString::Format("%s%s,%lld,%lld,%lld", s.Empty() ? "" : "+", f.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(f.pos),
								  static_cast<long long>(f.center), static_cast<long long>(f.width));
		}
		return s.Empty() ? NkString("aucune") : s;
	}

	/// (24/12, lot 2) Combien de portes et de fenêtres compte le niveau montré.
	NkString Openings(const planapp::NkPlanAppState &e) {
		const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
		return NkString::Format("portes=%d fenetres=%d", n ? static_cast<int>(n->doors.Size()) : -1, n ? static_cast<int>(n->windows.Size()) : -1);
	}

	/// (24/12) Le résolveur des noms de NK_EVENEMENTS (« @sejour.est-1 », voir NkPlanAppPointNomme).
	bool Resolve(const char *name, float32 &x, float32 &y) {
		// (24/12, lot 2) d'abord les lignes du panneau (« @outil.porte », « @niveau.1.0 ») : leur milieu
		for (nk_size k = 0; gApp && k < gApp->targets.Size(); ++k) {
			const NkPlanApp::Target &c = gApp->targets[k];
			if (!(c.name == name))
				continue;
			x = static_cast<float32>(plan::NkPlanRound(static_cast<double>(c.r.x + c.r.w * 0.5f))) + 0.25f;
			y = static_cast<float32>(plan::NkPlanRound(static_cast<double>(c.r.y + c.r.h * 0.5f))) + 0.25f;
			if (!gApp->probe.Empty())
				Journal(*gApp, NkString::Format("CIBLE @%s -> %.2f %.2f visible=%d", name, static_cast<double>(x), static_cast<double>(y), c.visible ? 1 : 0));
			return true;
		}
		// (27/12, lot 10) les points de l'ÉLÉVATION ouverte : « elevation.u<m>/z<m> » (u mètres le long du plan, z au-dessus du
		// sol du niveau ; un demi-pixel ajouté, le script tronque les positions) ; « elevation.fermer », le bouton de l'en-tête
		if (gApp && name[0] == 'e' && NkString(name).StartsWith("elevation.")) {
			const NkString all(name);
			const planapp::NkPlanAppElevation &v = gApp->e.elev;
			if (all == "elevation.fermer") {
				if (!v.open || !v.frame)
					return false;
				x = static_cast<float32>(plan::NkPlanRound(static_cast<double>(v.closeX + v.closeW * 0.5f))) + 0.25f;
				y = static_cast<float32>(plan::NkPlanRound(static_cast<double>(v.closeY + v.closeH * 0.5f))) + 0.25f;
			} else {
				double u = 0.0, z = 0.0;
				bool aU = false, aZ = false;
				for (nk_size i = 10; i < all.Length();) {
					const char axis = all.CStr()[i];
					nk_size j = i + 1;
					double signe = 1.0, val = 0.0, f = 0.1;
					if (j < all.Length() && (all.CStr()[j] == '+' || all.CStr()[j] == '-'))
						signe = all.CStr()[j++] == '-' ? -1.0 : 1.0;
					bool fraction = false;
					for (; j < all.Length() && all.CStr()[j] != '/'; ++j) {
						const char ch = all.CStr()[j];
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
					if (axis == 'u') {
						u = signe * val;
						aU = true;
					} else if (axis == 'z') {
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
			const bool inElev = x >= v.zx && y >= v.zy && x <= v.zx + v.zw && y <= v.zy + v.zh;
			if (!gApp->probe.Empty())
				Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_elevation=%d", name, static_cast<double>(x), static_cast<double>(y), inElev ? 1 : 0));
			return true;
		}
		// (26/12) les points du VOLUME : « volume.poignee[/h<±m>] », la poignée de la hauteur du niveau (décalée de tant de
		// mètres le long de sa verticale à l'écran) ; « volume.coin[/x<±px>][/y<±px>] », un coin vide de la vue du volume
		if (gApp && name[0] == 'v' && NkString(name).StartsWith("volume.")) {
			const NkString all(name);
			nk_size bar = 0;
			while (bar < all.Length() && all.CStr()[bar] != '/')
				++bar;
			const NkString base = all.SubStr(0, bar);
			const planapp::NkPlanAppState &e = gApp->e;
			const nkgui::NkRect &zv = gApp->zoneVolume;
			nk_int32 gFace = 0; // (26/12) le genre de la face visée (« volume.face.* »), pour le décalage « /n »
			if (base == "volume.poignee") {
				if (!e.validHandle)
					return false;
				x = e.handleX;
				y = e.handleY;
			} else if (base == "volume.coin") {
				x = zv.x + 40.f;
				y = zv.y + zv.h - 70.f;
			} else if (base.StartsWith("volume.face.")) {
				// (26/12) un point d'une face poussable de ce genre (calculé par le dessin du volume quand la caméra change),
				// « /n±m » : décalé de tant de mètres le long de sa normale à l'écran, au gain du geste
				static const char *const kKinds[8] = {"", "mur", "plafond", "sol", "ouverture", "haut", "bas", "hautmur"}; // (lot 6) « hautmur »
				nk_int32 g = 0;
				for (nk_int32 q = 1; q < 8; ++q)
					if (base == NkString("volume.face.") + kKinds[q])
						g = q;
				if (g == 0 || !e.pointsFaces[g].found)
					return false;
				x = e.pointsFaces[g].x;
				y = e.pointsFaces[g].y;
				gFace = g;
			} else if (base.StartsWith("volume.mur.") && base.Length() > 13) {
				// (26/12, lot 8) « volume.mur.<v|h>.<pos>/u<m>/z<m> » : le point du mur (sens, pos en unités) du niveau montré, à
				// u mètres le long du plan et z mètres au-dessus de son sol, sur la face tournée vers la caméra. Un demi-pixel
				// ajouté : le script tronque les positions, l'arrondi au pixel le plus proche reste à un demi-pixel du point
				const char orientationC = base.CStr()[11];
				nk_int64 pos = 0;
				for (nk_size i = 13; i < base.Length(); ++i)
					if (base.CStr()[i] >= '0' && base.CStr()[i] <= '9')
						pos = pos * 10 + (base.CStr()[i] - '0');
				double u = 0.0, z = 0.0;
				for (nk_size i = bar; i < all.Length();) {
					const char axis = i + 1 < all.Length() ? all.CStr()[i + 1] : '\0';
					nk_size j = i + 2;
					double signe = 1.0, v = 0.0, f = 0.1;
					if (j < all.Length() && (all.CStr()[j] == '+' || all.CStr()[j] == '-'))
						signe = all.CStr()[j++] == '-' ? -1.0 : 1.0;
					bool fraction = false;
					for (; j < all.Length() && all.CStr()[j] != '/'; ++j) {
						const char ch = all.CStr()[j];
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
					if (axis == 'u')
						u = signe * v;
					else if (axis == 'z')
						z = signe * v;
					i = j;
				}
				if ((orientationC != 'v' && orientationC != 'h') ||
					!planapp::NkPlanAppWallPointToScreen(e, orientationC == 'v' ? plan::NkPlanOrientation::NK_PlanOrientation_V : plan::NkPlanOrientation::NK_PlanOrientation_H, pos, u, z, x, y))
					return false;
				x += 0.5f;
				y += 0.5f;
			} else {
				return false;
			}
			// les décalages : /h en mètres (le long de la verticale de la poignée), /x et /y en pixels
			for (nk_size i = bar; i < all.Length();) {
				const char axis = i + 1 < all.Length() ? all.CStr()[i + 1] : '\0';
				nk_size j = i + 2;
				double signe = 1.0, v = 0.0, f = 0.1;
				if (j < all.Length() && (all.CStr()[j] == '+' || all.CStr()[j] == '-'))
					signe = all.CStr()[j++] == '-' ? -1.0 : 1.0;
				bool fraction = false;
				for (; j < all.Length() && all.CStr()[j] != '/'; ++j) {
					const char ch = all.CStr()[j];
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
				if (axis == 'h') { // en mètres de hauteur, au gain du geste (pixels par mètre, au moins 37)
					const float32 g = e.handlePxPerM > 0.f ? e.handleGain / e.handlePxPerM : 0.f;
					x += static_cast<float32>(v) * e.handleVX * g;
					y += static_cast<float32>(v) * e.handleVY * g;
				} else if (axis == 'n' && gFace > 0) { // (26/12) en mètres le long de la normale de la face visée, au gain du geste
					x += static_cast<float32>(v) * e.pointsFaces[gFace].gain * e.pointsFaces[gFace].vx;
					y += static_cast<float32>(v) * e.pointsFaces[gFace].gain * e.pointsFaces[gFace].vy;
				} else if (axis == 'x') {
					x += static_cast<float32>(v);
				} else if (axis == 'y') {
					y += static_cast<float32>(v);
				}
				i = j;
			}
			const bool inVolume = x >= zv.x && y >= zv.y && x <= zv.x + zv.w && y <= zv.y + zv.h;
			if (!gApp->probe.Empty())
				Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_volume=%d", name, static_cast<double>(x), static_cast<double>(y), inVolume ? 1 : 0));
			return true;
		}
		if (!gApp || !planapp::NkPlanAppPointNomme(gApp->e, name, x, y))
			return false;
		const nkgui::NkRect &z = gApp->zonePlan; // le point visé doit tomber DANS la vue du plan, à l'écran
		const bool inView = x >= z.x && y >= z.y && x <= z.x + z.w && y <= z.y + z.h && z.h < 100000.f;
		if (!gApp->probe.Empty())
			Journal(*gApp, NkString::Format("POINT @%s -> %.2f %.2f dans_vue=%d", name, static_cast<double>(x), static_cast<double>(y), inView ? 1 : 0));
		return true;
	}

	/// (24/12) Une vue tient-elle dans la fenêtre (largeur x hauteur) ? Le premier banc a vu les deux vues
	/// d'un million de pixels de haut, centrées hors de l'écran.
	bool InWindow(const nkgui::NkRect &z, int32 width, int32 height) {
		return z.w > 100.f && z.h > 100.f && z.x >= 0.f && z.y >= 0.f && z.x + z.w <= static_cast<float32>(width) + 0.5f &&
			   z.y + z.h <= static_cast<float32>(height) + 0.5f;
	}

	// (25/12, dispositions) LA SONDE DES DISPOSITIONS (NK_PLAN_DISPO_SONDE=<dossier>, fenêtre cachée, NK_SONDE=1). Le banc
	// dit, par image : NK_PLAN_DISPO_SUITE « 10:a;60:ar » (la disposition choisie par la porte du menu, puis relue dans le
	// fichier des réglages NK_PLAN_REGLAGES), NK_PLAN_DISPO_PHOTOS « 40:A_e1;80:A_e2 » (une capture et l'état), et
	// NK_PLAN_DISPO_FIN (la dernière image). Les gestes viennent de NK_EVENEMENTS (« @dispo.outil.piece »).
	struct NkPlanProbeStep {
			nk_int32 image = 0;
			NkString value;
	};
	void ReadProbeStep(const char *variable, NkVector<NkPlanProbeStep> &output) {
		const char *v = env::GetEnvVar(variable);
		if (!v)
			return;
		NkPlanProbeStep p;
		NkString current;
		bool image = true;
		for (const char *c = v;; ++c) {
			if (*c == ':' && image) {
				p.image = 0;
				for (nk_size k = 0; k < current.Length(); ++k)
					p.image = p.image * 10 + (current[k] - '0');
				current = NkString();
				image = false;
			} else if (*c == ';' || *c == '\0') {
				if (!image) {
					p.value = current;
					output.PushBack(p);
				}
				current = NkString();
				image = true;
				if (*c == '\0')
					break;
			} else {
				current += *c;
			}
		}
	}

	void LayoutsProbe(NkPlanApp &a, nkgui::NkGuiContext &ui) {
		(void)ui;
		static NkVector<NkPlanProbeStep> rest, photos;
		static nk_int32 end = -1;
		if (end < 0) {
			ReadProbeStep("NK_PLAN_DISPO_SUITE", rest);
			ReadProbeStep("NK_PLAN_DISPO_PHOTOS", photos);
			const char *f = env::GetEnvVar("NK_PLAN_DISPO_FIN");
			end = 0;
			for (const char *c = f; c && *c; ++c)
				end = end * 10 + (*c - '0');
			if (end <= 0)
				end = 60;
		}
		a.shell->WakeUp(1.f);
		const nk_int32 i = ++a.imageDispo;
		const NkString journal = a.layoutProbe + "/journal.txt";
		auto write = [&](const NkString &line) { (void)NkFile::AppendAllText(journal.CStr(), (line + "\n").CStr()); };
		if (i == 3) {
			// la couche de données, à côté du cœur : les pièces du niveau, leurs surfaces nettes, les règles
			planapp::NkPlanAppView v;
			planapp::NkPlanAppBuildView(a.e, v);
			write(NkString::Format("VUE pieces=%d total=%lld regles=%d/%d regles_coeur=%d niveaux=%d batiments=%d", static_cast<int>(v.rooms.Size()),
									static_cast<long long>(v.totalQuarters), static_cast<int>(v.metRules), static_cast<int>(v.checkedRules),
									a.e.rulesOk ? 1 : 0, static_cast<int>(v.levels.Size()), static_cast<int>(v.buildings.Size())));
			for (nk_size k = 0; k < v.rooms.Size(); ++k)
				write(NkString::Format("PIECE %d ", static_cast<int>(v.rooms[k].rank)) + v.rooms[k].name + " " + v.rooms[k].type + " " +
					   plan::NkPlanQuartersFr(v.rooms[k].quarters));
			for (nk_size k = 0; k < v.rules.Size(); ++k)
				write(NkString::Format("REGLE etat=%d ", static_cast<int>(v.rules[k].state)) + v.rules[k].text + " | " + v.rules[k].measure);
			// (26/12) le banc des phrases (NK_PLAN_PHRASES : un fichier, une phrase par ligne) : ce que les règles en
			// comprennent, sur le niveau montré, sans rien changer au document
			const char *fp = env::GetEnvVar("NK_PLAN_PHRASES");
			if (fp && *fp) {
				const NkString all = NkFile::ReadAllText(fp);
				const char *c = all.CStr();
				while (*c) {
					const char *f = c;
					while (*f && *f != '\n' && *f != '\r')
						++f;
					const NkString phrase(c, static_cast<NkString::SizeType>(f - c));
					if (!phrase.Empty()) {
						planapp::NkPlanAppProposition pr;
						const bool ok = planapp::NkPlanAppComprendre(a.e, phrase.CStr(), pr);
						write(NkString::Format("PHRASE comprise=%d verbe=%d ligne=", ok ? 1 : 0, static_cast<int>(pr.verb)) + pr.line + " | phrase=" + phrase);
					}
					c = *f ? f + 1 : f;
				}
			}
		}
		for (nk_size k = 0; k < rest.Size(); ++k)
			if (rest[k].image == i) {
				planapp::NkPlanAppLayout d = planapp::NkPlanAppLayout::NK_PlanAppLayout_Origin;
				(void)planapp::NkPlanAppLayoutFromKey(rest[k].value.CStr(), d);
				ChooseLayout(a, d, true);
				planapp::NkPlanAppLayout reread = planapp::NkPlanAppLayout::NK_PlanAppLayout_Origin;
				const bool read = planapp::NkPlanAppLayoutRead(reread);
				write(NkString("CHOIX ") + rest[k].value + " montree=" + planapp::NkPlanAppLayoutKey(a.dispo.layout) +
					   " relue=" + (read ? planapp::NkPlanAppLayoutKey(reread) : "aucune") + " reglages=" + (a.settingsPanel && a.settingsPanel->IsOpen() ? "ouvert" : "ferme"));
			}
		for (nk_size k = 0; k < photos.Size(); ++k)
			if (photos[k].image == i) {
				const NkString path = a.layoutProbe + "/" + photos[k].value + ".bmp";
				const bool ok = a.shell->Renderer() && a.shell->Renderer()->CaptureNext(path.CStr());
				const NkString msg = a.e.message;
				const plan::NkPlanLevel *nv = planapp::NkPlanAppLevel(a.e);
				write(NkString::Format("PHOTO %s capture=%d image=%d dispo=%s outil=%d pieces=%d portes=%d choisie=%d modifie=%d polices=%d plan=%016llx volume=%016llx ",
										photos[k].value.CStr(), ok ? 1 : 0, static_cast<int>(i), planapp::NkPlanAppLayoutKey(a.dispo.layout),
										static_cast<int>(a.e.tool), static_cast<int>(a.dispo.view.rooms.Size()), nv ? static_cast<int>(nv->doors.Size()) : -1,
										static_cast<int>(a.dispo.chosen),
										a.e.modified ? 1 : 0, planapp::NkPlanBaseFontsLoaded() ? 1 : 0, static_cast<unsigned long long>(a.planFingerprint.h),
										static_cast<unsigned long long>(a.volumeFingerprint.h)) +
					   NkString::Format("horsbornes=%d ", static_cast<int>(a.dispo.outOfBounds)) + "message=" + msg);
				write(NkString::Format("  PROPOSITION ouverte=%d comprise=%d admise=%d cassees=%d ligne=", a.dispo.proposalOpen ? 1 : 0, a.dispo.prop.comprise ? 1 : 0,
										a.dispo.prop.allowed ? 1 : 0, static_cast<int>(a.dispo.prop.broken)) +
					   a.dispo.prop.line + " | phrase=" + a.dispo.prop.phrase + " | raison=" + a.dispo.prop.reason);
				{
					// (26/12) « Demander à Ilyana » : la phase, les demandes (confiées à NKConverse, écrites d'avance), la consigne (pièces nommées
					// sur les pièces du niveau, verbes), la réponse sur une ligne
					const planapp::NkPlanAppIlyana &il = a.dispo.ilyana;
					nk_int32 roomCount = 0;
					for (nk_size q = 0; nv && q < nv->rooms.Size(); ++q)
						roomCount += nv->rooms[q].rects.Empty() ? 0 : 1;
					NkString rep;
					for (nk_size q = 0; q < il.reply.Length(); ++q) {
						const char c = il.reply.CStr()[q];
						if (c == '\n')
							rep += "\\n";
						else if (c != '\r')
							rep += c;
					}
					write(NkString::Format("  ILYANA phase=%d demandes=%d envois_ecrits=%d consigne_pieces=%d/%d verbes=%d diag=", static_cast<int>(il.phase),
											static_cast<int>(il.requests), static_cast<int>(il.scriptedReplies), static_cast<int>(il.roomsInstruction),
											static_cast<int>(roomCount), static_cast<int>(il.verbsInstruction)) +
						   il.diag + " | reponse=" + rep + " | raison=" + il.reason);
				}
				for (nk_size q = 0; nv && q < nv->doors.Size(); ++q)
					write(NkString("  PORTE ") + nv->doors[q].a + " " + nv->doors[q].b + NkString::Format(" %lld %lld", static_cast<long long>(nv->doors[q].pos),
																												   static_cast<long long>(nv->doors[q].center)));
				for (nk_size q = 0; q < a.dispo.view.rooms.Size(); ++q)
					write(NkString::Format("  PIECE %d ", static_cast<int>(a.dispo.view.rooms[q].rank)) + a.dispo.view.rooms[q].name + " " +
						   a.dispo.view.rooms[q].type + " " + plan::NkPlanQuartersFr(a.dispo.view.rooms[q].quarters) + " " +
						   planapp::NkPlanAppMeters(a.dispo.view.rooms[q].width) + "x" + planapp::NkPlanAppMeters(a.dispo.view.rooms[q].depth));
			}
		if (i >= end) {
			write("FIN");
			a.shell->RequestClose();
		}
	}

	void NkPlanAfterImage(nkgui::NkGuiContext &ui, int32 width, int32 height, void *user) {
		(void)ui;
		NkPlanApp &a = *static_cast<NkPlanApp *>(user);
		// (24/12) les gestes de cette image (NK_EVENEMENTS), rejoués APRÈS l'image comme le système livre les
		// siens entre deux images : l'image suivante les lit. Sans la variable, rien n'est joué.
		a.script.Tick();
		// (25/12, dispositions) la sonde des dispositions, à part de celle d'avant
		if (!a.layoutProbe.Empty()) {
			LayoutsProbe(a, ui);
			return;
		}
		if (a.probe.Empty())
			return;
		a.shell->WakeUp(1.f);
		const nk_int32 i = ++a.image;
		planapp::NkPlanAppState &e = a.e;
		// (25/12, lot 3) le témoin du clic perdu au panneau juste après une pièce retirée : à chaque image de 113 à
		// 123, l'outil, le widget survolé (et celui de l'image d'avant), la fenêtre survolée, le widget actif, la souris
		if (i >= 113 && i <= 123)
			Journal(a, NkString::Format("IMAGE %d outil=%d hot=%u hot_avant=%u fenetre=%u actif=%u souris=%.0f,%.0f appui=%d", static_cast<int>(i),
										static_cast<int>(e.tool), static_cast<unsigned>(ui.hotId), static_cast<unsigned>(ui.hotIdPrev),
										static_cast<unsigned>(ui.hoveredWindowId), static_cast<unsigned>(ui.activeId), static_cast<double>(ui.input.mousePos.x),
										static_cast<double>(ui.input.mousePos.y), ui.input.mouseDown[0] ? 1 : 0));
		if (i == 4) {
			// 1. l'aller-retour : le plan ouvert, réécrit tel quel, doit redonner les mêmes octets
			const NkString output = a.probe + "/aller_retour.nkplan";
			const bool written = plan::NkPlanWriteFile(output.CStr(), e.doc);
			const NkVector<nk_uint8> x = NkFile::ReadAllBytes(e.path.CStr()), y = NkFile::ReadAllBytes(output.CStr());
			bool same = written && x.Size() == y.Size() && x.Size() > 0;
			for (nk_size k = 0; same && k < x.Size(); ++k)
				same = x[k] == y[k];
			Journal(a, NkString::Format("ALLER_RETOUR %s octets=%d/%d", same ? "identique" : "different", static_cast<int>(x.Size()),
										static_cast<int>(y.Size())));
			Journal(a, NkString("OUVERT ") + ShortName(e.path) + " titre=" + e.doc.title);
			// (24/12, lot 2) les règles des pièces À L'OUVERTURE (le pied disait « à revoir » sur l'exemple livré)
			Journal(a, NkString::Format("REGLES_OUVERTURE ok=%d", e.rulesOk ? 1 : 0));
			e.mass = false;
		} else if (i == 7) {
			a.levelBefore = a.planFingerprint.h;
			a.volumeBefore = a.volumeFingerprint.h;
			a.boxesBefore = e.volumeBoxes;
			a.parapetsBefore = e.volumeAcrotere;
			Journal(a, NkString::Format("VUES plan=%.0f,%.0f,%.0f,%.0f volume=%.0f,%.0f,%.0f,%.0f fenetre=%dx%d dedans=%d", static_cast<double>(a.zonePlan.x),
										static_cast<double>(a.zonePlan.y), static_cast<double>(a.zonePlan.w), static_cast<double>(a.zonePlan.h),
										static_cast<double>(a.zoneVolume.x), static_cast<double>(a.zoneVolume.y), static_cast<double>(a.zoneVolume.w),
										static_cast<double>(a.zoneVolume.h), static_cast<int>(width), static_cast<int>(height),
										(InWindow(a.zonePlan, width, height) && InWindow(a.zoneVolume, width, height)) ? 1 : 0));
			Journal(a, Photo(a, "avant_niveau.bmp"));
			// (26/12) les boutons du fichier (le banc regarde la capture entre la limite du contenu et le bord du panneau)
			Journal(a, NkString::Format("BOUTONS_FICHIER haut=%.0f bas=%.0f contenu=%.0f bord=%.0f sous=%.0f,%.0f", static_cast<double>(a.topFile),
										static_cast<double>(a.subRect.y + a.subRect.h), static_cast<double>(a.contentRight),
										static_cast<double>(a.panelRight), static_cast<double>(a.subRect.x),
										static_cast<double>(a.subRect.x + a.subRect.w)));
			// (26/12) les étiquettes que ce dessin a posées : le banc compte, sur la capture, les pixels de l'escalier dessous
			for (nk_size k = 0; k < e.labels.Size(); ++k)
				Journal(a, NkString::Format("ETIQUETTE %.0f %.0f %.0f %.0f deplacee=%d nom=", static_cast<double>(e.labels[k].x0),
											static_cast<double>(e.labels[k].y0), static_cast<double>(e.labels[k].x1),
											static_cast<double>(e.labels[k].y1), e.labels[k].moved ? 1 : 0) +
						   e.labels[k].name);
			Journal(a, NkString::Format("AVANT_NIVEAU plan=%016llx volume=%016llx ", static_cast<unsigned long long>(a.levelBefore),
										static_cast<unsigned long long>(a.volumeBefore)) +
						   Digits(a));
			e.mass = e.doc.hasTerrain;
		} else if (i == 10) {
			a.massBefore = a.planFingerprint.h;
			Journal(a, Photo(a, "avant_masse.bmp"));
			Journal(a, NkString::Format("AVANT_MASSE plan=%016llx", static_cast<unsigned long long>(a.massBefore)));
			// 2. les trois réglages, par les portes du panneau
			const plan::NkPlanLevel *n0 = (e.doc.buildings.Size() > 0 && e.doc.buildings[0].levels.Size() > 0) ? &e.doc.buildings[0].levels[0] : nullptr;
			const bool r1 = planapp::NkPlanAppSetParapet(e, true, 15000);
			const bool r2 = n0 != nullptr && planapp::NkPlanAppSetLevelHeight(e, 0, 0, n0->h + 5000);
			const bool r3 = planapp::NkPlanAppSetStreetSide(e, "est");
			Journal(a, NkString::Format("REGLAGES acrotere=%d hauteur_niveau=%d cote_rue=%d mutation=%s", r1 ? 1 : 0, r2 ? 1 : 0, r3 ? 1 : 0,
										planapp::NkPlanAppSettingUnplugged() ? "reglage_debranche" : "aucune"));
		} else if (i == 13) {
			a.massAfter = a.planFingerprint.h;
			Journal(a, Photo(a, "apres_masse.bmp"));
			Journal(a, NkString::Format("APRES_MASSE plan=%016llx", static_cast<unsigned long long>(a.massAfter)));
			e.mass = false;
			e.building = 0;
			e.level = 0;
		} else if (i == 16) {
			a.levelAfter = a.planFingerprint.h;
			a.volumeAfter = a.volumeFingerprint.h;
			Journal(a, Photo(a, "apres_niveau.bmp"));
			Journal(a, NkString::Format("APRES_NIVEAU plan=%016llx volume=%016llx ", static_cast<unsigned long long>(a.levelAfter),
										static_cast<unsigned long long>(a.volumeAfter)) +
						   Digits(a));
			// 3. le plan changé, enregistré puis relu : le même document
			const NkString output = a.probe + "/modifie.nkplan";
			const bool written = plan::NkPlanWriteFile(output.CStr(), e.doc);
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = written && plan::NkPlanReadFile(output.CStr(), reread, err);
			const bool docsEqual = read && plan::NkPlanEqual(e.doc, reread, ou);
			Journal(a, NkString::Format("RELU %s", docsEqual ? "identique" : "different") + (ou.Empty() ? NkString() : NkString(" ") + ou));
			Journal(a, NkString::Format("VERDICT plan_niveau=%s plan_masse=%s volume=%s volume_boites=%s volume_acroteres=%s",
										a.levelAfter != a.levelBefore ? "change" : "identique", a.massAfter != a.massBefore ? "change" : "identique",
										a.volumeAfter != a.volumeBefore ? "change" : "identique", e.volumeBoxes != a.boxesBefore ? "change" : "identique",
										e.volumeAcrotere != a.parapetsBefore ? "change" : "identique"));
		} else if (i == 19) {
			// 4. (24/12) LA SOURIS : le banc glisse le mur x = 14 m du rez-de-chaussée (séjour | chambre et
			// escalier) d'un mètre vers l'ouest par les gestes de NK_EVENEMENTS (appui image 22, glisser 24 et 26,
			// relâchement 28), puis Ctrl+S (image 34) l'enregistre dans le fichier ouvert (une COPIE de l'exemple)
			a.mousePlanBefore = a.planFingerprint.h;
			a.mouseVolumeBefore = a.volumeFingerprint.h;
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("SOURIS_AVANT sejour=%s ch=%s esc=%s ouvertures_x14=%d ouvertures_x13=%d cadrage=%d", RoomRects(n, "sejour").CStr(),
										RoomRects(n, "ch").CStr(), RoomRects(n, "esc").CStr(), OpeningsOnX(e, 140000), OpeningsOnX(e, 130000),
										e.cadrage.valid ? 1 : 0));
		} else if (i == 27) {
			// le glisser à -1 m (joué à l'image 26) est vu ; la photo prend l'image suivante, bouton toujours tenu
			Journal(a, Photo(a, "pendant_souris.bmp"));
			Journal(a, NkString::Format("PENDANT_SOURIS tenu=%d delta=%lld", e.wallDrag ? 1 : 0, static_cast<long long>(e.wallDelta)));
		} else if (i == 31) {
			Journal(a, Photo(a, "apres_souris.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("SOURIS_APRES sejour=%s ch=%s esc=%s ouvertures_x14=%d ouvertures_x13=%d modifie=%d plan=%s volume=%s",
										RoomRects(n, "sejour").CStr(), RoomRects(n, "ch").CStr(), RoomRects(n, "esc").CStr(), OpeningsOnX(e, 140000),
										OpeningsOnX(e, 130000), e.modified ? 1 : 0, a.planFingerprint.h != a.mousePlanBefore ? "change" : "identique",
										a.volumeFingerprint.h != a.mouseVolumeBefore ? "change" : "identique") +
						   " message=" + e.message);
		} else if (i == 38) {
			// 5. ce que Ctrl+S a écrit : le fichier ouvert, relu, doit être le document à l'écran
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = plan::NkPlanReadFile(e.path.CStr(), reread, err);
			const bool docsEqual = read && plan::NkPlanEqual(e.doc, reread, ou);
			// le séjour relu : le même niveau (bâtiment et rang) que celui montré
			const nk_size b = static_cast<nk_size>(e.building), nv = static_cast<nk_size>(e.level);
			const plan::NkPlanLevel *n = (read && b < reread.buildings.Size() && nv < reread.buildings[b].levels.Size()) ? &reread.buildings[b].levels[nv] : nullptr;
			Journal(a, NkString::Format("ENREGISTRE_CLAVIER %s modifie=%d relu_sejour=%s fichier=%s", docsEqual ? "identique" : "different", e.modified ? 1 : 0,
										RoomRects(n, "sejour").CStr(), ShortName(e.path).CStr()));
		} else if (i == 44) {
			// 6. Ctrl+Z (image 40) : le mur revient à x = 14 m, le document redevient « modifié »
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("ANNULE sejour=%s ch=%s ouvertures_x14=%d modifie=%d reste=%d", RoomRects(n, "sejour").CStr(), RoomRects(n, "ch").CStr(),
										OpeningsOnX(e, 140000), e.modified ? 1 : 0, static_cast<int>(e.annulations.Size())));
		} else if (i == 51) {
			// 7. (24/12, lot 2) LA PIÈCE ENTIÈRE : le niveau « Jardin » est choisi au panneau par la souris de la
			// sonde (appui 46, relâchement 48 sur « @niveau.1.0 »), puis le local est glissé de -0,50 m en x et +1 m en y
			// (appui 52 au centre, glisser 54 et 56, relâchement 58) ; sa porte vers le dehors le suit
			a.roomPlanBefore = a.planFingerprint.h;
			a.roomVolumeBefore = a.volumeFingerprint.h;
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("PIECE_AVANT niveau=%d.%d loc=%s porte_loc=%s gar=%s cadrage=%d", static_cast<int>(e.building), static_cast<int>(e.level),
										RoomRects(n, "loc").CStr(), DoorsBetween(n, "loc", "dehors").CStr(), RoomRects(n, "gar").CStr(), e.cadrage.valid ? 1 : 0));
		} else if (i == 57) {
			Journal(a, Photo(a, "pendant_piece.bmp"));
			Journal(a, NkString::Format("PENDANT_PIECE tenu=%d dx=%lld dy=%lld", e.roomDrag ? 1 : 0, static_cast<long long>(e.deltaPX),
										static_cast<long long>(e.deltaPY)));
		} else if (i == 61) {
			Journal(a, Photo(a, "apres_piece.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("PIECE_APRES loc=%s porte_loc=%s gar=%s modifie=%d plan=%s volume=%s", RoomRects(n, "loc").CStr(),
										DoorsBetween(n, "loc", "dehors").CStr(), RoomRects(n, "gar").CStr(), e.modified ? 1 : 0,
										a.planFingerprint.h != a.roomPlanBefore ? "change" : "identique", a.volumeFingerprint.h != a.roomVolumeBefore ? "change" : "identique") +
							   " message=" + e.message);
		} else if (i == 69) {
			// 8. LES OUVERTURES : retour au rez-de-chaussée (62-64), l'outil Fenêtre (66-68) ; une fenêtre au clic sur le
			// mur est de l'escalier (70), l'outil Porte (74-76), une porte au clic sur le mur nord de la chambre (78),
			// l'outil Gomme (82-84), la souris amenée sur la fenêtre de l'escalier (85), qui est retirée d'un clic (88-90)
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("OUTILS_AVANT niveau=%d.%d outil=%d fenetres_esc=%s portes_ch_esc=%s ", static_cast<int>(e.building), static_cast<int>(e.level),
										static_cast<int>(e.tool), WindowsOf(n, "esc").CStr(), DoorsBetween(n, "ch", "esc").CStr()) +
						   Openings(e));
		} else if (i == 73) {
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("FENETRE_POSEE fenetres_esc=%s ", WindowsOf(n, "esc").CStr()) + Openings(e) + " message=" + e.message);
			// (25/12, lot 3) la souris n'a pas bougé depuis la pose : le fantôme se tait (avant : « Refusé » sur la fenêtre posée)
			Journal(a, NkString::Format("FANTOME_APRES_POSE quoi=fenetre fantome=%d admis=%d raison=", e.ghost ? 1 : 0, e.allowedGhost ? 1 : 0) + e.ghostReason);
		} else if (i == 81) {
			Journal(a, Photo(a, "apres_outils.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("PORTE_POSEE outil=%d portes_ch_esc=%s ", static_cast<int>(e.tool), DoorsBetween(n, "ch", "esc").CStr()) + Openings(e) +
						   " message=" + e.message);
			// (25/12, lot 3) même témoin pour la porte (le défaut vu par l'audit du design dans la capture apres_outils)
			Journal(a, NkString::Format("FANTOME_APRES_POSE quoi=porte fantome=%d admis=%d raison=", e.ghost ? 1 : 0, e.allowedGhost ? 1 : 0) + e.ghostReason);
		} else if (i == 86) {
			// la souris amenée sur la fenêtre de l'escalier (85), sans appui : la gomme la surligne
			Journal(a, Photo(a, "gomme_survol.bmp"));
			Journal(a, NkString::Format("GOMME_SURVOL trouve=%d porte=%d", e.hoveredOpening.found ? 1 : 0, e.hoveredOpening.door ? 1 : 0));
		} else if (i == 92) {
			Journal(a, Photo(a, "apres_gomme.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("GOMME outil=%d fenetres_esc=%s portes_ch_esc=%s ", static_cast<int>(e.tool), WindowsOf(n, "esc").CStr(),
										DoorsBetween(n, "ch", "esc").CStr()) +
						   Openings(e) + NkString::Format(" annulations=%d message=", static_cast<int>(e.annulations.Size())) + e.message);
		} else if (i == 103) {
			// 9. (25/12, lot 3) LE REFUS : l'outil Sélection (93-96), le rangement saisi en son centre (98) et lâché 1 m plus
			// au sud, sur le séjour (104) : refusé, rien ne bouge. Ici, pendant le glisser, son contour est sur le séjour.
			Journal(a, Photo(a, "pendant_refus.bmp"));
			Journal(a, NkString::Format("PENDANT_REFUS tenu=%d dx=%lld dy=%lld", e.roomDrag ? 1 : 0, static_cast<long long>(e.deltaPX),
										static_cast<long long>(e.deltaPY)));
		} else if (i == 106) {
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("REFUS outil=%d rang=%s sejour=%s annulations=%d message=", static_cast<int>(e.tool), RoomRects(n, "rang").CStr(),
										RoomRects(n, "sejour").CStr(), static_cast<int>(e.annulations.Size())) +
						   e.message);
		} else if (i == 113) {
			// 10. LA PIÈCE RETIRÉE : la gomme (107-110), la souris sur le rangement (111) le surligne, le clic (114-116)
			// le retire avec sa porte vers le séjour
			Journal(a, Photo(a, "gomme_piece_survol.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("GOMME_PIECE_SURVOL outil=%d piece=%s ouverture=%d", static_cast<int>(e.tool),
										(n && e.hoveredRoom >= 0 && static_cast<nk_size>(e.hoveredRoom) < n->rooms.Size()) ? n->rooms[static_cast<nk_size>(e.hoveredRoom)].id.CStr()
																														   : "aucune",
										e.hoveredOpening.found ? 1 : 0));
		} else if (i == 118) {
			Journal(a, Photo(a, "apres_retrait.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("PIECE_RETIREE rang=%s portes_sejour_rang=%s pieces=%d ", RoomRects(n, "rang").CStr(), DoorsBetween(n, "sejour", "rang").CStr(),
										n ? static_cast<int>(n->rooms.Size()) : -1) +
						   Openings(e) + NkString::Format(" annulations=%d message=", static_cast<int>(e.annulations.Size())) + e.message);
		} else if (i == 129) {
			// 11. LA PIÈCE AJOUTÉE : l'outil Pièce (119-122), un rectangle tracé de (9 ; 17) à (6 ; 15) m, là où était le
			// rangement (124-130) ; ici, pendant le tracé, le rectangle et ses mesures sont dessinés
			Journal(a, Photo(a, "pendant_trace.bmp"));
			Journal(a, NkString::Format("PENDANT_TRACE outil=%d tenu=%d de=%lld,%lld a=%lld,%lld", static_cast<int>(e.tool), e.traceRoom ? 1 : 0,
										static_cast<long long>(e.traceX0), static_cast<long long>(e.traceY0), static_cast<long long>(e.traceX1),
										static_cast<long long>(e.traceY1)));
		} else if (i == 132) {
			Journal(a, Photo(a, "apres_ajout.bmp"));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("PIECE_AJOUTEE p1=%s pieces=%d annulations=%d modifie=%d message=", RoomRects(n, "p1").CStr(),
										n ? static_cast<int>(n->rooms.Size()) : -1, static_cast<int>(e.annulations.Size()), e.modified ? 1 : 0) +
						   e.message);
		} else if (i == 139 || i == 142) {
			// 12. (25/12, lot 3) LE FANTÔME : l'outil Fenêtre (133-136), la souris sur le mur ouest de la pièce ajoutée (137,
			// un mur extérieur : la fenêtre serait posée), puis sur le mur séjour | chambre (140, intérieur : refusée)
			Journal(a, Photo(a, i == 139 ? "fantome_admis.bmp" : "fantome_refuse.bmp"));
			Journal(a, NkString::Format("%s outil=%d fantome=%d admis=%d sens=%s pos=%lld le=%lld raison=", i == 139 ? "FANTOME_ADMIS" : "FANTOME_REFUSE",
										static_cast<int>(e.tool), e.ghost ? 1 : 0, e.allowedGhost ? 1 : 0,
										e.wallGhost.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.wallGhost.pos),
										static_cast<long long>(e.ghostAlong)) +
						   e.ghostReason);
		} else if (i == 146) {
			// 13. (26/12) LA POIGNÉE DU VOLUME : avant le geste (sa place, son échelle, la hauteur du niveau montré)
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.handleHeight = n ? n->h : -1;
			a.handleCancel = static_cast<nk_int32>(e.annulations.Size());
			Journal(a, NkString::Format("POIGNEE_AVANT valide=%d x=%.0f y=%.0f ppm=%.1f gain=%.1f h=%lld annulations=%d", e.validHandle ? 1 : 0,
										static_cast<double>(e.handleX), static_cast<double>(e.handleY), static_cast<double>(e.handlePxPerM),
										static_cast<double>(e.handleGain),
										static_cast<long long>(a.handleHeight), static_cast<int>(a.handleCancel)));
		} else if (i == 159) {
			// la poignée tenue un demi-mètre plus haut (152-158) : le document ne change pas avant le relâchement
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, Photo(a, "poignee.bmp"));
			Journal(a, NkString::Format("POIGNEE_PENDANT tenu=%d delta=%lld h=%lld annulations=%d", e.heightDrag ? 1 : 0, static_cast<long long>(e.deltaHeight),
										static_cast<long long>(n ? n->h : -1), static_cast<int>(e.annulations.Size())));
		} else if (i == 163) {
			// relâchée (160) : la hauteur a changé par la porte du panneau, une annulation de plus
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const nk_int64 h = n ? n->h : -1;
			Journal(a, NkString::Format("POIGNEE_APRES tenu=%d h=%lld delta=%lld annulations=%d modifie=%d", e.heightDrag ? 1 : 0, static_cast<long long>(h),
										static_cast<long long>(h - a.handleHeight), static_cast<int>(e.annulations.Size()) - a.handleCancel, e.modified ? 1 : 0));
		} else if (i == 169) {
			// Ctrl+Z (166) : la hauteur d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("POIGNEE_ANNULEE h=%lld revenue=%d", static_cast<long long>(n ? n->h : -1), (n && n->h == a.handleHeight) ? 1 : 0));
		} else if (i == 171) {
			a.handleYaw = e.yaw;
		} else if (i == 182) {
			// un glisser AILLEURS dans le volume (172-180) tourne toujours la caméra, et ne touche pas la hauteur
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const float32 dl = e.yaw - a.handleYaw;
			Journal(a, NkString::Format("TOURNE lacet_change=%d tenu=%d h=%lld", (dl > 0.05f || dl < -0.05f) ? 1 : 0, e.heightDrag ? 1 : 0,
										static_cast<long long>(n ? n->h : -1)));
		} else if (i == 190 || i == 211 || i == 237) {
			// 14. (26/12) LE POUSSER-TIRER : l'outil choisi au panneau (186-189) ; avant chaque geste, ce qui va être comparé
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.pushCancel = static_cast<nk_int32>(e.annulations.Size());
			a.pushHeight = n ? n->h : -1;
			a.pushFingerprint = a.planFingerprint.h;
			if (i == 190)
				Journal(a, NkString::Format("POUSSE_FACES outil=%d mur=%d plafond=%d sol=%d ouverture=%d haut=%d bas=%d", static_cast<int>(e.tool),
											e.pointsFaces[1].found ? 1 : 0, e.pointsFaces[2].found ? 1 : 0, e.pointsFaces[3].found ? 1 : 0,
											e.pointsFaces[4].found ? 1 : 0, e.pointsFaces[5].found ? 1 : 0, e.pointsFaces[6].found ? 1 : 0));
		} else if (i == 199 || i == 241) {
			// la face tenue, à mi-geste : le document n'a pas changé
			if (i == 241 && e.heldFace.opening.found) {
				const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
				a.pushOpening = e.heldFace.opening;
				a.pushWidth = n ? (e.heldFace.opening.door ? n->doors[e.heldFace.opening.index].width : n->windows[e.heldFace.opening.index].width) : -1;
			}
			if (i == 199)
				Journal(a, Photo(a, "pousse.bmp"));
			Journal(a, NkString::Format("POUSSE_PENDANT tenu=%d genre=%d signe=%d delta=%lld annulations=%d", e.push ? 1 : 0, static_cast<int>(e.heldFace.kind),
										static_cast<int>(e.heldFace.signe), static_cast<long long>(e.pushDelta),
										static_cast<int>(e.annulations.Size()) - a.pushCancel));
		} else if (i == 203) {
			// relâché (200) : le mur s'est déplacé par sa porte (son message), une annulation de plus
			Journal(a, NkString::Format("POUSSE_MUR tenu=%d annulations=%d plan=%s message=", e.push ? 1 : 0, static_cast<int>(e.annulations.Size()) - a.pushCancel,
										a.planFingerprint.h != a.pushFingerprint ? "change" : "identique") +
					   e.message);
		} else if (i == 209 || i == 235) {
			// Ctrl+Z (206, 232) : le plan d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("POUSSE_ANNULE annulations=%d plan=%s h=%lld", static_cast<int>(e.annulations.Size()) - a.pushCancel,
										a.planFingerprint.h == a.pushFingerprint ? "identique" : "change", static_cast<long long>(n ? n->h : -1)));
		} else if (i == 229) {
			// le mur tenu, « 1,25 » tapé puis Entrée (218-224) : exactement 1,25 m (le message du mur le dit)
			Journal(a, NkString::Format("POUSSE_SAISIE tenu=%d annulations=%d message=", e.push ? 1 : 0, static_cast<int>(e.annulations.Size()) - a.pushCancel) +
					   e.message);
		} else if (i == 247) {
			// le bord d'une ouverture tiré d'un quart de mètre (238-244) : sa largeur a changé d'autant
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const planapp::NkPlanAppOpening &o = a.pushOpening;
			const nk_int64 l = (n && o.found) ? (o.door ? n->doors[o.index].width : n->windows[o.index].width) : -1;
			Journal(a, NkString::Format("POUSSE_OUVERTURE trouvee=%d porte=%d avant=%lld apres=%lld annulations=%d message=", o.found ? 1 : 0, o.door ? 1 : 0,
										static_cast<long long>(a.pushWidth), static_cast<long long>(l), static_cast<int>(e.annulations.Size()) - a.pushCancel) +
					   e.message);
		} else if (i == 250) {
			// le sol et la hauteur d'une porte, par la porte du pousser-tirer (sans souris) : le sol du rez-de-chaussée ne
			// descend pas sous le terrain ; il monte de 0,50 m (le niveau rapetisse d'autant) ; la hauteur d'une porte est fixe
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const nk_int64 z0 = n ? n->z : -1, h0 = n ? n->h : -1;
			planapp::NkPlanAppFace floor;
			floor.kind = planapp::NkPlanAppFaceKind::NK_PlanAppFace_Floor;
			floor.axis = 2;
			floor.signe = -1;
			NkString r1, r2, r3;
			const bool descend = planapp::NkPlanAppPush(e, floor, 5000, &r1); // vers le bas : sous le terrain
			const bool monte = planapp::NkPlanAppPush(e, floor, -5000, &r2);  // vers le haut
			n = planapp::NkPlanAppLevel(e);
			const nk_int64 z1 = n ? n->z : -1, h1 = n ? n->h : -1;
			if (monte)
				(void)planapp::NkPlanAppCancel(e);
			n = planapp::NkPlanAppLevel(e); // (banc 23) Annuler remplace le document : l'ancien pointeur ne vaut plus rien
			planapp::NkPlanAppFace top;
			top.kind = planapp::NkPlanAppFaceKind::NK_PlanAppFace_OpeningTop;
			top.axis = 2;
			top.signe = 1;
			top.opening.found = n && !n->doors.Empty();
			top.opening.door = true;
			top.opening.index = 0;
			const bool highDoor = planapp::NkPlanAppPush(e, top, 2000, &r3);
			// le plafond, par la même porte : 1,25 m de plus exactement, puis Annuler
			planapp::NkPlanAppFace ceiling;
			ceiling.kind = planapp::NkPlanAppFaceKind::NK_PlanAppFace_Ceiling;
			ceiling.axis = 2;
			ceiling.signe = 1;
			n = planapp::NkPlanAppLevel(e);
			const nk_int64 hp0 = n ? n->h : -1;
			const bool ceilingOk = planapp::NkPlanAppPush(e, ceiling, 12500, nullptr);
			n = planapp::NkPlanAppLevel(e);
			const nk_int64 hp1 = n ? n->h : -1;
			if (ceilingOk)
				(void)planapp::NkPlanAppCancel(e);
			Journal(a, NkString::Format("POUSSE_SOL descend=%d monte=%d dz=%lld dh=%lld porte_haute=%d plafond=%d dplafond=%lld refus=", descend ? 1 : 0,
										monte ? 1 : 0, static_cast<long long>(z1 - z0), static_cast<long long>(h1 - h0), highDoor ? 1 : 0, ceilingOk ? 1 : 0,
										static_cast<long long>(hp1 - hp0)) +
					   r1 + " | " + r3);
		} else if (i == 270 || i == 278 || i == 294 || i == 304 || i == 308 || i == 316) {
			// 15. (26/12, lot 2) L'ACCROCHAGE du tracé (outil Pièce, 262-265) : ce qui accroche sous la souris, et où
			Journal(a, NkString::Format("ACCROCHE image=%d outil=%d genre=%d x=%lld y=%lld trace=%d de=%lld,%lld", static_cast<int>(i), static_cast<int>(e.tool),
										static_cast<int>(e.snap), static_cast<long long>(e.snapX), static_cast<long long>(e.snapY), e.traceRoom ? 1 : 0,
										static_cast<long long>(e.traceX0), static_cast<long long>(e.traceY0)));
			if (i == 278)
				Journal(a, Photo(a, "accroche.bmp"));
			// (26/12, lot 3) les lignes de guidage actives à cette image
			if (i >= 308) {
				Journal(a, NkString::Format("GUIDES image=%d gx=%d x=%lld gy=%d y=%lld", static_cast<int>(i), e.guideX ? 1 : 0, static_cast<long long>(e.guideXPos),
											e.guideY ? 1 : 0, static_cast<long long>(e.guideYPos)));
				if (i == 316) {
					// (26/12, lot 5) l'étiquette « guide » s'écarte de la cote qu'elle couvrait
					Journal(a, NkString::Format("CURSEUR nombre=%d chevauche=%d", static_cast<int>(e.cursorCount), static_cast<int>(e.cursorOverlapCount)));
					Journal(a, Photo(a, "guides.bmp"));
				}
			}
		} else if (i == 337) {
			// (26/12, lot 3) le mur ouest de la pièce p3 tenu près de la ligne du mur est de p1 (330-336) : il s'y cale
			Journal(a, NkString::Format("GUIDE_MUR tenu=%d guide=%d pos=%lld delta=%lld", e.wallDrag ? 1 : 0, e.guideWall ? 1 : 0,
										static_cast<long long>(e.guideWallPos), static_cast<long long>(e.wallDelta)));
		} else if (i == 341) {
			Journal(a, NkString("MUR_GUIDE message=") + e.message);
		} else if (i == 283 || i == 299 || i == 321) {
			// le rectangle relâché (280, 296) : la dernière pièce du niveau, ses mesures exactes
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			Journal(a, NkString::Format("PIECE_TRACEE image=%d pieces=%d ", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1) +
					   (q && !q->rects.Empty() ? NkString::Format("rect=%lld,%lld,%lld,%lld", static_cast<long long>(q->rects[0].x0), static_cast<long long>(q->rects[0].y0),
																  static_cast<long long>(q->rects[0].x1), static_cast<long long>(q->rects[0].y1))
											: NkString("rect=aucun")) +
					   " message=" + e.message);
		} else if (i == 370 || i == 398 || i == 404) {
			// 17. (26/12, lot 4) LA LONGUEUR TAPÉE et MAJ : la cote du tracé tenu (largeur et profondeur signées)
			Journal(a, NkString::Format("TRACE_TENUE image=%d tenu=%d champ=%d l=%lld p=%lld", static_cast<int>(i), e.traceRoom ? 1 : 0, static_cast<int>(e.traceField),
										static_cast<long long>(e.traceX1 - e.traceX0), static_cast<long long>(e.traceY1 - e.traceY0)));
			if (i == 370)
				Journal(a, Photo(a, "saisie.bmp"));
		} else if (i == 376 || i == 392 || i == 410) {
			// la pièce ajoutée : ses mesures exactes, et le coin de l'appui resté à sa place (tracée vers l'est et le sud)
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			const bool r = q && !q->rects.Empty();
			Journal(a, NkString::Format("PIECE_TAPEE image=%d pieces=%d l=%lld p=%lld coin=%d", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1,
										r ? static_cast<long long>(q->rects[0].x1 - q->rects[0].x0) : -1LL,
										r ? static_cast<long long>(q->rects[0].y1 - q->rects[0].y0) : -1LL,
										r && q->rects[0].x0 == e.traceX0 && q->rects[0].y1 == e.traceY0 ? 1 : 0));
		} else if (i == 426) {
			// le mur ouest de p3 tenu, « 1,15 » tapé
			Journal(a, NkString::Format("MUR_TAPE_PENDANT tenu=%d delta=%lld", e.wallDrag ? 1 : 0, static_cast<long long>(e.wallDelta)));
		} else if (i == 432) {
			Journal(a, NkString::Format("MUR_TAPE tenu=%d message=", e.wallDrag ? 1 : 0) + e.message);
		} else if (i == 463 || i == 468 || i == 472 || i == 496 || i == 502 || i == 520 || i == 536) {
			// 18. (26/12, lot 5) LA ZONE REMPLIE au double-clic et LE MUR DOUBLÉ : le nombre de pièces et la dernière
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanRoom *q = (n && !n->rooms.Empty()) ? &n->rooms[n->rooms.Size() - 1] : nullptr;
			const bool r = q && !q->rects.Empty();
			Journal(a, NkString::Format("LOT5 image=%d pieces=%d l=%lld p=%lld message=", static_cast<int>(i), n ? static_cast<int>(n->rooms.Size()) : -1,
										r ? static_cast<long long>(q->rects[0].x1 - q->rects[0].x0) : -1LL,
										r ? static_cast<long long>(q->rects[0].y1 - q->rects[0].y0) : -1LL) +
					   e.message);
		} else if (i == 490 || i == 530) {
			Journal(a, NkString::Format("MUR_CHOISI image=%d choisi=%d long=%lld", static_cast<int>(i), e.chosenWall ? 1 : 0,
										static_cast<long long>(e.chosen.a - e.chosen.de)));
			if (i == 490)
				Journal(a, Photo(a, "doubler.bmp"));
		} else if (i == 562 || i == 570 || i == 578 || i == 600 || i == 618) {
			// 19. (26/12, lot 6) LA HAUTEUR D'UN MUR : ce que le niveau écrit, ce que le plan enregistré dirait
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const bool a_ = n && !n->wallHeights.Empty();
			const NkString t = plan::NkPlanWrite(e.doc);
			Journal(a, NkString::Format("HAUTEUR_MUR image=%d nombre=%d h=%lld long=%lld v4=%d annulations=%d message=", static_cast<int>(i),
										n ? static_cast<int>(n->wallHeights.Size()) : -1, a_ ? static_cast<long long>(n->wallHeights[0].h) : 0LL,
										a_ ? static_cast<long long>(n->wallHeights[0].to - n->wallHeights[0].from) : 0LL,
										t.Length() > 9 && t.SubStr(0, 9) == "nkplan 4\n" ? 1 : 0, static_cast<int>(e.annulations.Size())) +
					   e.message);
			if (i == 578)
				Journal(a, Photo(a, "muret.bmp"));
		} else if (i == 630) {
			// 20. (26/12, lot 7) LA COPIE D'UN NIVEAU. Le rez-de-chaussée porte un muret (bouton, 622-625) ; le document et le
			// niveau source sont gardés en texte canonique, avant la copie au-dessus (632-635)
			a.textBeforeCopy = plan::NkPlanWrite(e.doc);
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.textSource = n ? LevelText(e.doc, *n) : NkString();
			Journal(a, NkString::Format("COPIE_AVANT vue=%d.%d niveaux=%d hm=%d annulations=%d", static_cast<int>(e.building), static_cast<int>(e.level),
										e.doc.buildings.Empty() ? -1 : static_cast<int>(e.doc.buildings[0].levels.Size()), n ? static_cast<int>(n->wallHeights.Size()) : -1,
										static_cast<int>(e.annulations.Size())));
		} else if (i == 640) {
			// la copie juste au-dessus : même texte que la source (id, noms et z à part), les niveaux du dessus montés de h
			const plan::NkPlanLevel *c = planapp::NkPlanAppLevel(e);
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const bool equal = c && b0 && b0->levels.Size() > 1 && LevelText(e.doc, *c) == a.textSource && LevelText(e.doc, b0->levels[0]) == a.textSource;
			NkString above;
			for (nk_size k = 2; b0 && k < b0->levels.Size(); ++k)
				above += NkString::Format(k > 2 ? ",%lld" : "%lld", static_cast<long long>(b0->levels[k].z));
			Journal(a, NkString::Format("COPIE_DESSUS vue=%d.%d niveaux=%d id=%s z=%lld h=%lld hm=%d egal=%d dessus=%s ids_uniques=%d annulations=%d message=",
										static_cast<int>(e.building), static_cast<int>(e.level), b0 ? static_cast<int>(b0->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, c ? static_cast<long long>(c->h) : -1LL,
										c ? static_cast<int>(c->wallHeights.Size()) : -1, equal ? 1 : 0, above.CStr(), UniqueLevelIds(e.doc) ? 1 : 0,
										static_cast<int>(e.annulations.Size())) +
					   e.message);
			Journal(a, Photo(a, "copie.bmp"));
		} else if (i == 656) {
			// la terrasse retirée de la copie seule (Gomme, 642-652) : la source n'a pas bougé
			const plan::NkPlanLevel *c = planapp::NkPlanAppLevel(e);
			const plan::NkPlanLevel *s = e.doc.buildings.Empty() || e.doc.buildings[0].levels.Empty() ? nullptr : &e.doc.buildings[0].levels[0];
			Journal(a, NkString::Format("COPIE_MODIFIEE vue=%d.%d source_egale=%d copie_ter0=", static_cast<int>(e.building), static_cast<int>(e.level),
										s && LevelText(e.doc, *s) == a.textSource ? 1 : 0) +
					   RoomRects(c, "ter0") + " source_ter0=" + RoomRects(s, "ter0") + " message=" + e.message);
		} else if (i == 666) {
			// deux Ctrl+Z (658, 662) : la terrasse revient, puis la copie s'en va ; le document est celui d'avant la copie
			Journal(a, NkString::Format("COPIE_ANNULEE niveaux=%d egal_avant=%d annulations=%d",
										e.doc.buildings.Empty() ? -1 : static_cast<int>(e.doc.buildings[0].levels.Size()),
										plan::NkPlanWrite(e.doc) == a.textBeforeCopy ? 1 : 0, static_cast<int>(e.annulations.Size())));
		} else if (i == 674) {
			// le rez-de-chaussée choisi au panneau (668-671) : le décalage par défaut d'une copie dans un bâtiment neuf
			planapp::NkPlanAppNewOffset(e, 0, 0, a.copyDx, a.copyDy);
			Journal(a, NkString::Format("COPIE_DECALAGE vue=%d.%d dx=%lld dy=%lld panneau=%lld,%lld", static_cast<int>(e.building), static_cast<int>(e.level),
										static_cast<long long>(a.copyDx), static_cast<long long>(a.copyDy), static_cast<long long>(e.offsetX),
										static_cast<long long>(e.offsetY)));
		} else if (i == 684) {
			// la copie dans un bâtiment neuf (676-679) : chaque coordonnée décalée de (dx, dy) exacts, vérifiée par la sonde
			const plan::NkPlanBuilding *bn = e.doc.buildings.Size() > 2 ? &e.doc.buildings[e.doc.buildings.Size() - 1] : nullptr;
			const plan::NkPlanLevel *c = bn && !bn->levels.Empty() ? &bn->levels[0] : nullptr;
			const plan::NkPlanLevel *s = e.doc.buildings.Empty() || e.doc.buildings[0].levels.Empty() ? nullptr : &e.doc.buildings[0].levels[0];
			const NkString fault = c && s ? OffsetFault(*s, *c, a.copyDx, a.copyDy) : NkString("absente");
			Journal(a, NkString::Format("COPIE_NEUF batiments=%d id=%s niveaux=%d niv=%s z=%lld faute=%s vue=%d.%d ids_uniques=%d message=",
										static_cast<int>(e.doc.buildings.Size()), bn ? bn->id.CStr() : "aucun", bn ? static_cast<int>(bn->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, fault.Empty() ? "aucune" : fault.CStr(),
										static_cast<int>(e.building), static_cast<int>(e.level), UniqueLevelIds(e.doc) ? 1 : 0) +
					   e.message);
			Journal(a, Photo(a, "neuf.bmp"));
		} else if (i == 694) {
			// le Jardin choisi (688-691) : le décalage qui cale son coin sur celui du niveau le plus haut de la maison
			const bool ok = planapp::NkPlanAppOffsetOn(e, 1, 0, 0, a.copyDx, a.copyDy);
			Journal(a, NkString::Format("COPIE_SUR_AVANT vue=%d.%d ok=%d dx=%lld dy=%lld", static_cast<int>(e.building), static_cast<int>(e.level), ok ? 1 : 0,
										static_cast<long long>(a.copyDx), static_cast<long long>(a.copyDy)));
		} else if (i == 704) {
			// la copie sur la maison (696-699) : au-dessus de son niveau le plus haut, décalée, son coin calé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const plan::NkPlanLevel *c = b0 && b0->levels.Size() > 3 ? &b0->levels[3] : nullptr;
			const plan::NkPlanLevel *s = e.doc.buildings.Size() > 1 && !e.doc.buildings[1].levels.Empty() ? &e.doc.buildings[1].levels[0] : nullptr;
			const NkString fault = c && s ? OffsetFault(*s, *c, a.copyDx, a.copyDy) : NkString("absente");
			plan::NkPlanRect rc, rh;
			const bool corner = c && planapp::NkPlanAppLevelBox(*c, rc) && planapp::NkPlanAppLevelBox(b0->levels[2], rh) && rc.x0 == rh.x0 && rc.y0 == rh.y0;
			Journal(a, NkString::Format("COPIE_SUR niveaux=%d id=%s z=%lld faute=%s coin=%d vue=%d.%d message=", b0 ? static_cast<int>(b0->levels.Size()) : -1,
										c ? c->id.CStr() : "aucun", c ? static_cast<long long>(c->z) : -1LL, fault.Empty() ? "aucune" : fault.CStr(), corner ? 1 : 0,
										static_cast<int>(e.building), static_cast<int>(e.level)) +
					   e.message);
		} else if (i == 708) {
			// le plan avec ses copies, écrit puis relu : le même document, par les lignes de toujours
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = plan::NkPlanRead(t.CStr(), t.Length(), reread, err);
			const bool same = read && plan::NkPlanEqual(e.doc, reread, ou);
			Journal(a, NkString::Format("RELU_COPIES %s batiments=%d version=%d ", same ? "identique" : "different", static_cast<int>(reread.buildings.Size()),
										static_cast<int>(reread.version)) +
					   (read ? ou : err.message));
		} else if (i == 714) {
			// 21. (26/12, lot 8) L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR. Une copie vierge de l'exemple, rouverte par la porte de
			// l'ouverture (le volume redevient la maison et l'annexe, le rez-de-chaussée est montré) ; puis la caméra du banc, à
			// l'ouest-sud-ouest, face au mur ouest du séjour (la vue seule : le tracé passe ensuite par la souris)
			const bool ok = planapp::NkPlanAppOpen(e, (a.probe + "/vierge.nkplan").CStr());
			e.yaw = -2.83f;
			e.tangage = 0.15f;
			e.distance = 26.8f;
			Journal(a, NkString::Format("VIERGE ok=%d vue=%d.%d batiments=%d annulations=%d", ok ? 1 : 0, static_cast<int>(e.building), static_cast<int>(e.level),
										static_cast<int>(e.doc.buildings.Size()), static_cast<int>(e.annulations.Size())));
		} else if (i == 724 || i == 774) {
			Journal(a, NkString::Format("OUTIL image=%d outil=%d", i, static_cast<int>(e.tool)));
		} else if (i == 730) {
			// la souris sur la face du mur ouest (726) : le point visé, au pas de 5 cm
			Journal(a, NkString::Format("SURVOL_MUR vise=%d sens=%s pos=%lld de=%lld a=%lld u=%lld z=%lld", e.aimedWall ? 1 : 0,
										e.openingWall.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.openingWall.pos), static_cast<long long>(e.openingWall.de),
										static_cast<long long>(e.openingWall.a), static_cast<long long>(e.aimedWallU), static_cast<long long>(e.aimedWallZ)));
			Journal(a, Photo(a, "survol_mur.bmp"));
		} else if (i == 740 || i == 762) {
			// le rectangle tenu (fenêtre 732-736, porte 756-758) : ses coins, et les cotes dessinées à l'image d'avant
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceDoors = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			Journal(a, NkString::Format("%s tenu=%d u0=%lld z0=%lld u1=%lld z1=%lld cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld", i == 740 ? "TRACE_FENETRE" : "TRACE_PORTE",
										e.traceWall ? 1 : 0, static_cast<long long>(e.traceWallU0), static_cast<long long>(e.traceWallZ0),
										static_cast<long long>(e.traceWallU1), static_cast<long long>(e.traceWallZ1), static_cast<int>(e.dimensionsTraceCount),
										static_cast<long long>(e.dimensionsTrace[0]), static_cast<long long>(e.dimensionsTrace[1]), static_cast<long long>(e.dimensionsTrace[2]),
										static_cast<long long>(e.dimensionsTrace[3]), static_cast<long long>(e.dimensionsTrace[4])));
			if (i == 740)
				Journal(a, Photo(a, "trace_mur.bmp"));
		} else if (i == 746) {
			// relâché (742) : la fenêtre posée, aux mesures exactes du rectangle, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_TRACEE tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", e.traceWall ? 1 : 0,
										n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99, static_cast<int>(e.annulations.Size()) - a.traceCancel,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL,
										f ? static_cast<long long>(f->height) : -1LL) +
					   e.message);
		} else if (i == 768) {
			// relâchée (764) : la porte posée, du rangement vers le dehors, une annulation de plus
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanDoor *p = n && !n->doors.Empty() ? &n->doors[n->doors.Size() - 1] : nullptr;
			Journal(a, NkString::Format("PORTE_TRACEE tenu=%d portes=%d annulations=%d derniere=%s,%s,%s,%lld,%lld,%lld message=", e.traceWall ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.traceDoors : -99, static_cast<int>(e.annulations.Size()) - a.traceCancel,
										p ? p->a.CStr() : "aucune", p ? p->b.CStr() : "aucune", p && p->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h",
										p ? static_cast<long long>(p->pos) : -1LL, p ? static_cast<long long>(p->center) : -1LL, p ? static_cast<long long>(p->width) : -1LL) +
					   e.message);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceDoors = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 786 || i == 796) {
			// refus : la fenêtre tracée sur la fenêtre du séjour (776-782), un clic sans glisser (788-792) : rien de posé
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("%s tenu=%d portes=%d fenetres=%d annulations=%d message=", i == 786 ? "REFUS_TRACE" : "PETIT_TRACE", e.traceWall ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.traceDoors : -99, n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99,
										static_cast<int>(e.annulations.Size()) - a.traceCancel) +
					   e.message);
		} else if (i == 802) {
			// Ctrl+Z (798) : la porte s'en va, la fenêtre reste (une annulation par ouverture)
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("ANNULE_TRACE portes=%d fenetres=%d annulations=%d", n ? static_cast<int>(n->doors.Size()) : -1,
										n ? static_cast<int>(n->windows.Size()) : -1, static_cast<int>(e.annulations.Size())));
		} else if (i == 804) {
			// les refus de la règle, par la même porte que le tracé (sans souris) : une fenêtre sur la cloison du séjour et de la
			// chambre, une fenêtre qui sortirait du niveau (haut à 3,40 m sous un plafond à 3 m), 0,30 m et 4,50 m de large, une
			// porte hors du mur ; rien ne change. Puis le plan s'écrit (la ligne de la fenêtre tracée y est) et se relit égal.
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const int p0 = n ? static_cast<int>(n->doors.Size()) : -1, f0 = n ? static_cast<int>(n->windows.Size()) : -1;
			const int a0 = static_cast<int>(e.annulations.Size());
			NkString r1, r2, r3, r4, r5;
			const bool inner = planapp::NkPlanAppAddTracedOpening(e, false, plan::NkPlanOrientation::NK_PlanOrientation_V, 140000, 110000, 12000, 9000, 13000, &r1);
			const bool offLevel = planapp::NkPlanAppAddTracedOpening(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 10000, 25000, 9000, &r2);
			const bool narrow = planapp::NkPlanAppAddTracedOpening(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 3000, 9000, 12000, &r3);
			const bool large = planapp::NkPlanAppAddTracedOpening(e, false, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 132500, 45000, 9000, 12000, &r4);
			const bool offWall = planapp::NkPlanAppAddTracedOpening(e, true, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, 180000, 9000, 0, plan::NK_PLAN_DOOR_HEIGHT, &r5);
			n = planapp::NkPlanAppLevel(e);
			const bool unchanged = n && static_cast<int>(n->doors.Size()) == p0 && static_cast<int>(n->windows.Size()) == f0 && static_cast<int>(e.annulations.Size()) == a0;
			Journal(a, NkString::Format("REGLES_TRACE interieur=%d hors_niveau=%d etroite=%d large=%d hors_mur=%d inchange=%d raisons=", inner ? 1 : 0,
										offLevel ? 1 : 0, narrow ? 1 : 0, large ? 1 : 0, offWall ? 1 : 0, unchanged ? 1 : 0) +
					   r1 + " | " + r2 + " | " + r3 + " | " + r4 + " | " + r5);
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = plan::NkPlanRead(t.CStr(), t.Length(), reread, err);
			const bool same = read && plan::NkPlanEqual(e.doc, reread, ou);
			Journal(a, NkString::Format("RELU_TRACE %s version=%d ligne_fenetre=%d ", same ? "identique" : "different", static_cast<int>(reread.version),
										t.Contains("fenetre sejour mur v pos 6 centre 13.5 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors") ? 1 : 0) +
					   (read ? ou : err.message));
		} else if (i == 810) {
			// 22. (27/12, lot 9) LA FENÊTRE EN COLONNE. Le rez-de-chaussée montré, par la porte du calage (sans souris) : au-dessus,
			// l'Étage a sa fenêtre du bureau sur la ligne h 8 (centre 10) et une sur la ligne v 6 (centre 11,50). À 10,15 : calée sur
			// 10 ; à 10,30 (0,30 m, plus de 0,20 m) : rien ; v 6 à 11,60 : calée sur 11,50 ; la ligne h 8,40 (0,40 m de la ligne) : rien.
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			auto idRef = [&](const planapp::NkPlanAppColumn &r) {
				return b0 && r.found && r.level >= 0 && static_cast<nk_size>(r.level) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.level)].id
																											 : NkString("aucun");
			};
			planapp::NkPlanAppColumn r1, r2, r3, r4;
			nk_int64 l1 = 101500, l2 = 103000, l3 = 116000, l4 = 101000;
			const bool c1 = planapp::NkPlanAppSnapToColumn(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, l1, &r1);
			const bool c2 = planapp::NkPlanAppSnapToColumn(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 80000, l2, &r2);
			const bool c3 = planapp::NkPlanAppSnapToColumn(e, plan::NkPlanOrientation::NK_PlanOrientation_V, 60000, l3, &r3);
			const bool c4 = planapp::NkPlanAppSnapToColumn(e, plan::NkPlanOrientation::NK_PlanOrientation_H, 84000, l4, &r4);
			Journal(a, NkString::Format("COLONNE_DESSUS vue=%d.%d h10.15=%lld,%d,", static_cast<int>(e.building), static_cast<int>(e.level), static_cast<long long>(l1),
										c1 ? 1 : 0) +
						   idRef(r1) + NkString::Format(" h10.30=%lld,%d v11.60=%lld,%d,", static_cast<long long>(l2), c2 ? 1 : 0, static_cast<long long>(l3), c3 ? 1 : 0) +
						   idRef(r3) + NkString::Format(" ligne8.40=%lld,%d", static_cast<long long>(l4), c4 ? 1 : 0));
		} else if (i == 818) {
			// l'Étage choisi au panneau (812-815) ; l'outil Fenêtre reste choisi (770-773)
			Journal(a, NkString::Format("ETAGE vue=%d.%d outil=%d", static_cast<int>(e.building), static_cast<int>(e.level), static_cast<int>(e.tool)));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 834) {
			// le rectangle tenu sur le mur ouest de l'Étage (826-830), de 12,95 à 14,25 : son centre 13,60 se cale sur 13,50 (la
			// fenêtre tracée au rez à l'image 742), la largeur reste 1,30 ; le pointillé et les cotes du rectangle calé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const planapp::NkPlanAppColumn &r = e.columnTrace;
			const NkString ref = b0 && r.found && r.level >= 0 && static_cast<nk_size>(r.level) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.level)].id
																														 : NkString("aucun");
			Journal(a, NkString::Format("COLONNE_TRACE tenu=%d calee=%d ref=", e.traceWall ? 1 : 0, r.found ? 1 : 0) + ref +
						   NkString::Format(" centre=%lld pointilles=%d cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld", static_cast<long long>(r.found ? r.center : -1),
											static_cast<int>(e.dashesTrace), static_cast<int>(e.dimensionsTraceCount), static_cast<long long>(e.dimensionsTrace[0]),
											static_cast<long long>(e.dimensionsTrace[1]), static_cast<long long>(e.dimensionsTrace[2]), static_cast<long long>(e.dimensionsTrace[3]),
											static_cast<long long>(e.dimensionsTrace[4])));
			Journal(a, Photo(a, "colonne_3d.bmp"));
		} else if (i == 840) {
			// relâché (836) : la fenêtre posée au centre calé, à la largeur tracée, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_COLONNE tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", e.traceWall ? 1 : 0,
										n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99, static_cast<int>(e.annulations.Size()) - a.traceCancel,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL,
										f ? static_cast<long long>(f->height) : -1LL) +
					   e.message);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 848) {
			// la souris sur le plan de l'Étage (844), mur sud du bureau à 7,62 (le pas de 10 cm : 7,60) : le fantôme se cale sur
			// 7,50 (la fenêtre du séjour, au rez), son axe en pointillé
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const planapp::NkPlanAppColumn &r = e.columnPlan;
			const NkString ref = b0 && r.found && r.level >= 0 && static_cast<nk_size>(r.level) < b0->levels.Size() ? b0->levels[static_cast<nk_size>(r.level)].id
																														 : NkString("aucun");
			Journal(a, NkString::Format("COLONNE_PLAN fantome=%d mur=%s,%lld le=%lld admis=%d colonne=%d ref=", e.ghost ? 1 : 0,
										e.wallGhost.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", static_cast<long long>(e.wallGhost.pos),
										static_cast<long long>(e.ghostAlong), e.allowedGhost ? 1 : 0, r.found ? 1 : 0) +
					   ref + NkString::Format(" pointilles=%d", static_cast<int>(e.dashesPlan)));
			Journal(a, Photo(a, "colonne_2d.bmp"));
		} else if (i == 856) {
			// cliqué (850-852) : la fenêtre posée au centre calé, de la largeur des fenêtres posées au clic (1,20 m)
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("FENETRE_PLAN fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld message=",
										n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99, static_cast<int>(e.annulations.Size()) - a.traceCancel,
										f ? f->room.CStr() : "aucune", f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL,
										f ? static_cast<long long>(f->center) : -1LL, f ? static_cast<long long>(f->width) : -1LL) +
					   e.message);
		} else if (i == 858) {
			// le plan avec ces deux fenêtres en colonne, écrit puis relu : le même document, par les lignes de toujours (version 3)
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = plan::NkPlanRead(t.CStr(), t.Length(), reread, err);
			const bool same = read && plan::NkPlanEqual(e.doc, reread, ou);
			const int lines = (t.Contains("fenetre bur mur v pos 6 centre 13.5 largeur 1.3 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre bur mur h pos 8 centre 7.5 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0);
			Journal(a, NkString::Format("RELU_COLONNE %s version=%d lignes=%d ", same ? "identique" : "different", static_cast<int>(reread.version), lines) +
						   (read ? ou : err.message));
		} else if (i == 876) {
			// 23. (27/12, lot 10) L'ÉLÉVATION D'UN MUR. Sélection choisie (864-867), double-clic sur le mur est de l'Étage dans le plan
			// (@pal.est, 870-872) : sa vue de face s'ouvre au-dessus du volume, regardée du dehors (l'est), à l'échelle ; la fenêtre
			// de la chambre 2 y est, l'axe de celle du rez (10,00) en repère ; le mur est surligné sur le plan
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			float32 x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f, x2 = 0.f, y2 = 0.f;
			bool scale = false;
			if (n && planapp::NkPlanAppPointElevation(e, static_cast<double>(v.wall.de) / 10000.0, 0.0, x0, y0) &&
				planapp::NkPlanAppPointElevation(e, static_cast<double>(v.wall.a) / 10000.0, 0.0, x1, y1) &&
				planapp::NkPlanAppPointElevation(e, static_cast<double>(v.wall.de) / 10000.0, static_cast<double>(n->h) / 10000.0, x2, y2)) {
				const double ppmU = static_cast<double>(x1 > x0 ? x1 - x0 : x0 - x1) / (static_cast<double>(v.wall.a - v.wall.de) / 10000.0);
				const double ppmZ = static_cast<double>(y0 - y2) / (static_cast<double>(n->h) / 10000.0);
				scale = ppmU > 1.0 && (ppmU - ppmZ < 0.01 * ppmU) && (ppmZ - ppmU < 0.01 * ppmU);
			}
			const nkgui::NkRect &zv = a.zoneVolume;
			const bool inView = v.zx >= zv.x - 0.5f && v.zy >= zv.y - 0.5f && v.zx + v.zw <= zv.x + zv.w + 0.5f && v.zy + v.zh <= zv.y + zv.h + 0.5f && v.vh > 100.f &&
								 v.zh > 100.f;
			Journal(a, NkString("ELEV_OUVERTE ") + ElevationLine(e) +
						   NkString::Format(" echelle=%d trait_plan=%d dans_vue=%d", scale ? 1 : 0, v.strokePlan ? 1 : 0, inView ? 1 : 0));
			Journal(a, Photo(a, "elevation.bmp"));
		} else if (i == 888) {
			// l'outil Fenêtre (878-881), la souris sur l'élévation à u 12,80 z 0,90 (884) : le point visé, au pas de 5 cm ; les
			// empreintes du plan et du volume avant la pose
			const planapp::NkPlanAppElevation &v = e.elev;
			Journal(a, NkString::Format("ELEV_SURVOL vise=%d u=%lld z=%lld outil=%d", v.aimed ? 1 : 0, static_cast<long long>(v.aimedU), static_cast<long long>(v.aimedZ),
										static_cast<int>(e.tool)));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceDoors = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			a.elevPlanFingerprint = a.planFingerprint.h;
			a.elevVolumeFingerprint = a.volumeFingerprint.h;
		} else if (i == 898 || i == 914 || i == 930 || i == 982 || i == 1006) {
			// le rectangle tenu en élévation : jugé, calé ou non, et ses cotes (898 : la fenêtre du palier ; 914 : sur la fenêtre de
			// la chambre 2 ; 930 : plus haut que le plafond ; 982 : sur l'escalier du rez, calée en colonne ; 1006 : la porte)
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanBuilding *b0 = e.doc.buildings.Empty() ? nullptr : &e.doc.buildings[0];
			const NkString ref = b0 && v.column.found && v.column.level >= 0 && static_cast<nk_size>(v.column.level) < b0->levels.Size()
									 ? b0->levels[static_cast<nk_size>(v.column.level)].id
									 : NkString("aucun");
			const char *name = i == 898 ? "ELEV_TRACE" : (i == 914 ? "ELEV_REFUS_PENDANT" : (i == 930 ? "ELEV_HORS_PENDANT" : (i == 982 ? "ELEV_COLONNE" : "ELEV_TRACE_PORTE")));
			Journal(a, NkString::Format("%s tenu=%d admis=%d calee=%d ref=", name, v.trace ? 1 : 0, v.allowed ? 1 : 0, v.column.found ? 1 : 0) + ref +
						   NkString::Format(" centre=%lld pointilles=%d cotes=%d valeurs=%lld,%lld,%lld,%lld,%lld raison=", static_cast<long long>(v.column.found ? v.column.center : -1),
											static_cast<int>(v.dashes), static_cast<int>(v.dimensionCount), static_cast<long long>(v.dimensions[0]), static_cast<long long>(v.dimensions[1]),
											static_cast<long long>(v.dimensions[2]), static_cast<long long>(v.dimensions[3]), static_cast<long long>(v.dimensions[4])) +
						   v.refusal);
			if (i == 898)
				Journal(a, Photo(a, "elevation_trace.bmp"));
			if (i == 982)
				Journal(a, Photo(a, "elevation_colonne.bmp"));
		} else if (i == 904 || i == 988) {
			// relâché (900, 984) : la fenêtre posée aux mesures du rectangle (calé en colonne à 988), une annulation ; PAREIL dans
			// le plan (la souris l'y trouve) et dans le volume (le vitrage de la maquette) ; l'élévation la dessine
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanWindow *f = n && !n->windows.Empty() ? &n->windows[n->windows.Size() - 1] : nullptr;
			Journal(a, NkString::Format("%s tenu=%d fenetres=%d annulations=%d derniere=%s,%s,%lld,%lld,%lld,%lld,%lld message=", i == 904 ? "ELEV_POSEE" : "ELEV_FENETRE_COLONNE",
										e.elev.trace ? 1 : 0, n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99,
										static_cast<int>(e.annulations.Size()) - a.traceCancel, f ? f->room.CStr() : "aucune",
										f && f->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", f ? static_cast<long long>(f->pos) : -1LL, f ? static_cast<long long>(f->center) : -1LL,
										f ? static_cast<long long>(f->width) : -1LL, f ? static_cast<long long>(f->sill) : -1LL, f ? static_cast<long long>(f->height) : -1LL) +
						   e.message);
			Journal(a, NkString(i == 904 ? "ELEV_PAREIL " : "ELEV_PAREIL_REZ ") + SamePlanAndVolume(e, i == 904 ? "pal.est" : "esc.est") +
						   NkString::Format(" plan_change=%d volume_change=%d elevation=%d", a.planFingerprint.h != a.elevPlanFingerprint ? 1 : 0, a.volumeFingerprint.h != a.elevVolumeFingerprint ? 1 : 0,
											static_cast<int>(e.elev.openings)));
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceDoors = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
		} else if (i == 920 || i == 936 || i == 950 || i == 960) {
			// les refus en élévation : mord (916), sort du niveau (932), Échap (944), clic sans glisser (956) : rien de posé
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const char *name = i == 920 ? "ELEV_REFUS" : (i == 936 ? "ELEV_HORS" : (i == 950 ? "ELEV_ECHAP" : "ELEV_PETIT"));
			Journal(a, NkString::Format("%s tenu=%d portes=%d fenetres=%d annulations=%d message=", name, e.elev.trace ? 1 : 0,
										n ? static_cast<int>(n->doors.Size()) - a.traceDoors : -99, n ? static_cast<int>(n->windows.Size()) - a.traceWindows : -99,
										static_cast<int>(e.annulations.Size()) - a.traceCancel) +
						   e.message);
		} else if (i == 970) {
			// le Rez choisi au panneau (962-965) : l'élévation suit la même ligne sur le rez ; les axes des deux fenêtres de l'Étage
			// sur cette ligne (10,00, et 13,50 posée à 900) en repère
			Journal(a, NkString("ELEV_SUIT ") + ElevationLine(e));
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			a.traceCancel = static_cast<nk_int32>(e.annulations.Size());
			a.traceDoors = n ? static_cast<nk_int32>(n->doors.Size()) : -1;
			a.traceWindows = n ? static_cast<nk_int32>(n->windows.Size()) : -1;
			a.elevPlanFingerprint = a.planFingerprint.h;
			a.elevVolumeFingerprint = a.volumeFingerprint.h;
		} else if (i == 1012) {
			// la porte relâchée (1008) : posée de la chambre vers le dehors, une annulation
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			const plan::NkPlanDoor *q = n && !n->doors.Empty() ? &n->doors[n->doors.Size() - 1] : nullptr;
			Journal(a, NkString::Format("ELEV_PORTE portes=%d annulations=%d derniere=%s,%s,%s,%lld,%lld,%lld message=", n ? static_cast<int>(n->doors.Size()) - a.traceDoors : -99,
										static_cast<int>(e.annulations.Size()) - a.traceCancel, q ? q->a.CStr() : "aucune", q ? q->b.CStr() : "aucune",
										q && q->orientation == plan::NkPlanOrientation::NK_PlanOrientation_V ? "v" : "h", q ? static_cast<long long>(q->pos) : -1LL, q ? static_cast<long long>(q->center) : -1LL,
										q ? static_cast<long long>(q->width) : -1LL) +
						   e.message);
		} else if (i == 1018) {
			// Ctrl+Z (1014) : la porte s'en va, les fenêtres restent ; l'élévation ne dessine plus la porte
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			Journal(a, NkString::Format("ELEV_ANNULE portes=%d fenetres=%d elevation=%d", n ? static_cast<int>(n->doors.Size()) : -1, n ? static_cast<int>(n->windows.Size()) : -1,
										static_cast<int>(e.elev.openings)));
		} else if (i == 1032) {
			// Sélection (1020-1023), double-clic sur la face ouest du séjour dans le VOLUME (1026-1028) : la vue de face de ce mur,
			// regardée de l'ouest ; la fenêtre tracée sur le volume au lot 8 (13,50) y est. Le sens de l'écran est celui du volume :
			// la caméra du volume projette les deux bouts du mur, à mi-hauteur
			Journal(a, NkString("ELEV_VOLUME ") + ElevationLine(e));
			const planapp::NkPlanAppElevation &v = e.elev;
			const plan::NkPlanLevel *n = planapp::NkPlanAppLevel(e);
			float32 xd = 0.f, yd = 0.f, xa = 0.f, ya = 0.f, ed = 0.f, fd = 0.f, ea = 0.f, fa = 0.f;
			int volume = 0, elevation = 0;
			if (n && v.open) {
				const float32 zm = static_cast<float32>(n->z + n->h / 2) / 10000.f, p0 = static_cast<float32>(v.wall.pos) / 10000.f;
				const float32 d0 = static_cast<float32>(v.wall.de) / 10000.f, d1 = static_cast<float32>(v.wall.a) / 10000.f;
				const bool vert = v.wall.orientation == plan::NkPlanOrientation::NK_PlanOrientation_V;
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
			const planapp::NkPlanAppOpeningElev *d = v.openings > 0 && v.openings <= planapp::NK_PLAN_APP_ELEV_OPENINGS_MAX
														   ? &v.drawn[static_cast<nk_size>(v.openings - 1)]
														   : nullptr;
			Journal(a, NkString::Format("ELEV_INVERSE ouvertures=%d derniere=%s:%lld,%lld,%lld,%lld message=", static_cast<int>(v.openings), d && d->door ? "p" : "f",
										d ? static_cast<long long>((d->u0 + d->u1) / 2) : -1LL, d ? static_cast<long long>(d->u1 - d->u0) : -1LL,
										d ? static_cast<long long>(d->z0) : -1LL, d ? static_cast<long long>(d->z1 - d->z0) : -1LL) +
						   e.message);
			Journal(a, Photo(a, "elevation_inverse.bmp"));
		} else if (i == 1058) {
			// le bouton « Fermer » de l'en-tête (1052-1055) : l'élévation se ferme, le volume reprend toute sa zone
			Journal(a, NkString::Format("ELEV_FERMEE ouverte=%d volume_plein=%d message=", e.elev.open ? 1 : 0,
										(e.camera.valid && e.camera.oy > a.zoneVolume.y + a.zoneVolume.h * 0.45f && e.camera.oy < a.zoneVolume.y + a.zoneVolume.h * 0.55f) ? 1 : 0) +
						   e.message);
		} else if (i == 1080) {
			// Sélection (1060-1063), un clic sur le mur sud du séjour (1066-1070 : le mur choisi), le bouton « Vue de face » du
			// panneau (1074-1077)
			Journal(a, NkString::Format("ELEV_PANNEAU choisi=%d ", e.chosenWall ? 1 : 0) + ElevationLine(e));
		} else if (i == 1082) {
			// le plan avec les trois fenêtres posées par l'élévation et par le plan, écrit puis relu : le même document, par les
			// lignes de toujours (version 3)
			const NkString t = plan::NkPlanWrite(e.doc);
			plan::NkPlanDocument reread;
			plan::NkPlanError err;
			NkString ou;
			const bool read = plan::NkPlanRead(t.CStr(), t.Length(), reread, err);
			const bool same = read && plan::NkPlanEqual(e.doc, reread, ou);
			const int lines = (t.Contains("fenetre pal mur v pos 18 centre 13.5 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre esc mur v pos 18 centre 13.5 largeur 1.3 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0) +
							   (t.Contains("fenetre rang mur v pos 6 centre 16 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors") ? 1 : 0);
			Journal(a, NkString::Format("RELU_ELEVATION %s version=%d lignes=%d ", same ? "identique" : "different", static_cast<int>(reread.version), lines) +
						   (read ? ou : err.message));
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
	NkEventScriptResolver() = &Resolve; // « @<pièce>.<côté>[±m] » dans NK_EVENEMENTS

	NkString file("Applications/NKPlan/exemples/maison_exemple.nkplan");
	NkString backend;
	for (nk_size ai = 1; ai < state.args.Size(); ++ai) {
		if (state.args[ai].StartsWith("--backend="))
			backend = NkString(state.args[ai].SubStr(10));
		else if (!state.args[ai].StartsWith("--"))
			file = state.args[ai];
	}
	const char *probe = env::GetEnvVar("NK_PLAN_SONDE");
	if (probe && *probe) {
		a.probe = NkString(probe);
		(void)NkFile::WriteAllText((a.probe + "/journal.txt").CStr(), "NKPlan sonde\n");
	}
	// (25/12, dispositions) la sonde des dispositions
	const char *layoutProbe = env::GetEnvVar("NK_PLAN_DISPO_SONDE");
	if (layoutProbe && *layoutProbe) {
		a.layoutProbe = NkString(layoutProbe);
		(void)NkFile::WriteAllText((a.layoutProbe + "/journal.txt").CStr(), "NKPlan sonde des dispositions\n");
	}

	NkEditorShellConfig cfg;
	cfg.title = "NKPlan";
	cfg.iconImagePath = "Applications/NKPlan/Resources/logo/nkplan_icon_256.png"; // X11 ; sous Windows, l'icône de l'exe
	cfg.width = 1440;
	cfg.height = 900;
	static NkEditorCanvasRenderer canvasRenderer; // le shell ne possède pas le dorsal : il doit lui survivre
	cfg.renderer = &canvasRenderer;
	if (!backend.Empty() && !NkEditorGfxApiFromName(backend.CStr(), cfg.graphicsApi))
		NkFprintf(NkStdStream::NK_StdStream_Error, "[NKPlan] dorsal « %s » inconnu (%s) : dorsal auto\n", backend.CStr(), NkEditorGfxApiChoices());
	if (!shell->Init(cfg))
		return -1;
	shell->ApplyTheme(NkTheme::Dark());
	shell->SetActivityBars(false, false);
	SetTints(a);

	if (!planapp::NkPlanAppOpen(a.e, file.CStr())) {
		NkFprintf(NkStdStream::NK_StdStream_Error, "[NKPlan] %s\n", a.e.message.CStr());
		if (!a.probe.Empty())
			Journal(a, NkString("OUVERTURE refusee ") + a.e.message);
	}

	static NkPlanSettingsPanel settings(a);
	static NkPlanViewsPanel views(a);
	shell->AddPanel(&settings);
	shell->AddPanel(&views);
	shell->SetMenuBar(&NkPlanMenus, &a);
	shell->SetOverlay(&NkPlanOverlay, &a);
	shell->RemoveKitCommands();
	shell->RegisterCommand("Ouvrir un plan", +[](void *u) { OpenBox(*static_cast<NkPlanApp *>(u), 1); }, &a, "Ctrl+O");
	shell->RegisterCommand("Enregistrer le plan", +[](void *u) { Save(*static_cast<NkPlanApp *>(u)); }, &a, "Ctrl+S");
	shell->RegisterCommand("Enregistrer le plan sous", +[](void *u) { OpenBox(*static_cast<NkPlanApp *>(u), 2); }, &a);
	shell->RegisterCommand("Recadrer les vues", +[](void *u) { Recadrer(static_cast<NkPlanApp *>(u)->e); }, &a);
	shell->RegisterCommand("Annuler le dernier changement", +[](void *u) { (void)planapp::NkPlanAppCancel(static_cast<NkPlanApp *>(u)->e); }, &a,
						   "Ctrl+Z"); // (24/12)
	shell->SetAfterFrame(&NkPlanAfterImage, &a);
	// (25/12, dispositions) la disposition du départ : NK_PLAN_DISPOSITION si elle est donnée ; sinon celle gardée dans les
	// réglages, sauf pour une sonde (les bancs d'avant restent sur « Origine », l'écran qu'ils connaissent)
	a.settingsPanel = &settings;
	{
		planapp::NkPlanAppLayout d0 = planapp::NkPlanAppLayout::NK_PlanAppLayout_Origin;
		const char *force = env::GetEnvVar("NK_PLAN_DISPOSITION");
		if (force && *force)
			(void)planapp::NkPlanAppLayoutFromKey(force, d0);
		else if (a.probe.Empty() && a.layoutProbe.Empty())
			(void)planapp::NkPlanAppLayoutRead(d0);
		ChooseLayout(a, d0, false);
		if (!a.layoutProbe.Empty())
			(void)NkFile::AppendAllText((a.layoutProbe + "/journal.txt").CStr(),
										(NkString("DEPART dispo=") + planapp::NkPlanAppLayoutKey(a.dispo.layout) + "\n").CStr());
	}
	return shell->Run();
}
