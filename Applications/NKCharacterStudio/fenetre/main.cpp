// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/fenetre/main.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LA FENETRE DE NKCHARACTER STUDIO (24/12/2026)
//
// Rodolf a lance NKCharacterStudio.exe le 24/12 : une ligne de commande, aucune fenetre. Cette application est la
// fenetre : la coquille du kit (NKEditorKit : panneaux ancrables, menus, palette, theme), une vue 3D du personnage
// qu'on tourne a la souris, un curseur par parametre du corps et du visage, Fichier > Nouveau, Ouvrir, Enregistrer,
// Enregistrer sous (.nkchar, le format du studio lu aussi par `NKCharacterStudio --visage`), Exporter le maillage.
// Une cible A PART (NKCharacterStudioFenetre) : l'executable en ligne de commande et ses bancs ne changent pas.
// Se lance depuis la racine Nkentseu\ (les donnees du studio y sont relatives). Voir fenetre/README.md.
//
// LES SONDES (aucune entree du systeme : tout passe par les rappels de la coquille ou par les verbes des menus)
//   NK_CS_OUVRIR=<f.nkchar>                le personnage ouvert au demarrage (sinon personnage_defaut.nkchar)
//   NK_EVENEMENTS=...                      le script d'evenements du kit ; points nommes : « @vue » (centre de la vue
//                                          3D), « @vue_d » (100 px a droite), « @c_<id> », « @c_<id>_g », « @c_<id>_d »
//                                          (le curseur du parametre id : sa poignee, 5 %, 95 % de sa piste)
//   NK_CAPTURE_FENETRE=<n>:<f.png>[;...]   la fenetre entiere a l'image n (relecteur du dorsal)
//   NK_CS_MAILLAGE=<n>:<f.obj>[;...]       le maillage courant ecrit a l'image n (instrument)
//   NK_CS_ENREGISTRER=<n>:<f.nkchar>       Enregistrer sous a l'image n (le verbe du menu)
//   NK_CS_RECHARGER=<n>:<f.nkchar>         Ouvrir a l'image n (le verbe du menu)
//   NK_CS_QUITTER=<n>                      ferme a l'image n
//   NK_CS_FENETRE_COUPER=<id>              contre-epreuve : ce curseur est debranche (NkCsfPersonnage.h)
// -----------------------------------------------------------------------------
#include "NKWindow/NKMain.h"
#include "NKWindow/NKWindow.h"
#include "NKEditorKit/NkBoiteFichiers.h"
#include "NKEditorKit/NkEditorCanvasRenderer.h"
#include "NKEditorKit/NkEditorKit.h"
#include "NKEditorKit/NkEditorScriptEvenements.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKCsFenetre/NkCsfPanneaux.h"
#include "NKCsFenetre/NkCsfPersonnage.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkPath.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKPlatform/NkEnv.h"

using namespace nkentseu;
using namespace nkentseu::editorkit;

NKENTSEU_DEFINE_APP_DATA(([]() {
	NkAppData d{};
	d.appName = "NKCharacterStudio";
	d.appVersion = "0.1.0";
	return d;
})());

namespace {

	/// L'etat de l'application : le personnage, les panneaux, la boite de fichiers, le compteur d'images.
	struct Etat {
		studio::NkCsfPersonnage perso;
		studio::NkCsfVue3D *vue = nullptr;
		studio::NkCsfReglages *reglages = nullptr;
		NkEditorShell *shell = nullptr;
		NkBoiteFichiersEtat boite;
		int32 modeBoite = 0; ///< 1 ouvrir, 2 enregistrer sous, 3 exporter le maillage
		int32 image = 0;
		char message[300] = {0};
		/// (24/12) les cheveux, et la version du corps sur laquelle ils ont pousse
		studio::NkCsfCheveux cheveux;
		uint32 corpsCheveux = 0xFFFFFFFFu;
		/// (24/12) le dernier nombre de segments de meches dit au journal (C10 du banc des cheveux)
		uint32 segmentsDits = 0xFFFFFFFFu;
	};

	Etat *gEtat = nullptr;

	bool Egal(const char *a, const char *b) {
		while (*a && *a == *b) {
			++a;
			++b;
		}
		return *a == *b;
	}

	/// Cherche dans « <n>:<texte>;<n>:<texte> » l'entree de l'image `image` ; copie son texte dans `out`.
	bool EntreeImage(const char *v, int32 image, char *out, usize cap) {
		if (!v)
			return false;
		const char *c = v;
		while (*c) {
			int32 n = 0;
			bool chiffre = false;
			while (*c >= '0' && *c <= '9') {
				n = n * 10 + (*c - '0');
				++c;
				chiffre = true;
			}
			if (chiffre && *c == ':') {
				++c;
				usize k = 0u;
				while (*c && *c != ';') {
					if (n == image && k + 1u < cap)
						out[k++] = *c;
					++c;
				}
				if (n == image) {
					out[k] = 0;
					return true;
				}
			}
			while (*c && *c != ';')
				++c;
			if (*c == ';')
				++c;
		}
		return false;
	}

	void Dire(Etat &E, const char *quoi) {
		NkSnprintf(E.message, sizeof(E.message), "%s", quoi);
		NkPrintfSortie("[fenetre] image %d : %s\n", E.image, quoi);
	}

	// ── les verbes des menus (les sondes appellent les memes) ─────────────────────────────────────────────
	void Ouvrir(Etat &E, const char *chemin) {
		char pq[512] = {0}, l[900];
		if (E.perso.Ouvrir(chemin, pq, sizeof(pq))) {
			NkSnprintf(l, sizeof(l), "ouvert %s : %u parametres, %u sommets, empreinte %016llx, taille %.3f m, masse %.1f kg",
					   chemin, E.perso.NbParametres(), (uint32)E.perso.maillage.p.Size(),
					   (unsigned long long)E.perso.maillage.empreinte, (float64)E.perso.maillage.taille,
					   (float64)(E.perso.maillage.volume * 980.f));
			if (E.vue)
				E.vue->Cadrer(0);
		} else
			NkSnprintf(l, sizeof(l), "ECHEC a l'ouverture de %s : %s", chemin, pq);
		Dire(E, l);
		// (24/12) la ligne « cheveux » du personnage (style aucun si elle manque) ; la pousse se fait a l'image suivante
		if (E.perso.pret) {
			char pc[300] = {0};
			E.cheveux.LireDepuis(E.perso.perso, pc, sizeof(pc));
			E.corpsCheveux = 0xFFFFFFFFu;
			NkSnprintf(l, sizeof(l), "cheveux lus : %s%s%s", studio::NkCsfCheveux::NomStyle(E.cheveux.style),
					   pc[0] ? " ; " : "", pc);
			Dire(E, l);
		}
	}

	void EnregistrerSous(Etat &E, const char *chemin) {
		char pq[512] = {0}, l[900];
		E.cheveux.EcrireDans(E.perso.perso); // (24/12) la ligne « cheveux » part avec le personnage
		if (E.perso.Enregistrer(chemin, pq, sizeof(pq)))
			NkSnprintf(l, sizeof(l), "enregistre %s", chemin);
		else
			NkSnprintf(l, sizeof(l), "ECHEC a l'enregistrement : %s", pq);
		Dire(E, l);
	}

	void Exporter(Etat &E, const char *chemin) {
		char l[600];
		if (E.perso.EcrireObj(chemin))
			NkSnprintf(l, sizeof(l), "maillage ecrit %s (empreinte %016llx)", chemin,
					   (unsigned long long)E.perso.maillage.empreinte);
		else
			NkSnprintf(l, sizeof(l), "ECHEC : %s non ecrit", chemin);
		Dire(E, l);
	}

	void OuvrirBoite(Etat &E, int32 mode) {
		const char *depart = "Applications/NKCharacterStudio/donnees";
		E.modeBoite = mode;
		if (mode == 1) {
			E.boite.Ouvrir(NkModeBoiteFichiers::NK_ModeBoiteFichiers_Ouvrir_Fichier, depart, "Ouvrir un personnage");
			E.boite.AjouterFiltre("Personnages (.nkchar)", "nkchar");
			E.boite.libelleConfirmer = "Ouvrir";
		} else if (mode == 2) {
			E.boite.Ouvrir(NkModeBoiteFichiers::NK_ModeBoiteFichiers_Enregistrer, depart, "Enregistrer le personnage sous",
						   "personnage.nkchar");
			E.boite.AjouterFiltre("Personnages (.nkchar)", "nkchar");
			E.boite.extensionDefaut = ".nkchar";
			E.boite.libelleConfirmer = "Enregistrer";
		} else {
			E.boite.Ouvrir(NkModeBoiteFichiers::NK_ModeBoiteFichiers_Enregistrer, depart, "Exporter le maillage",
						   "personnage.obj");
			E.boite.AjouterFiltre("Maillages (.obj)", "obj");
			E.boite.extensionDefaut = ".obj";
			E.boite.libelleConfirmer = "Exporter";
		}
	}

	void CmdNouveau(void *u) {
		Ouvrir(*(Etat *)u, studio::NkCsfPersonnage::kDefaut);
	}
	void CmdOuvrir(void *u) {
		OuvrirBoite(*(Etat *)u, 1);
	}
	void CmdEnregistrer(void *u) {
		Etat &E = *(Etat *)u;
		// le fichier livre avec le studio ne s'ecrase pas : la premiere sauvegarde demande un nom
		if (E.perso.chemin.Empty() || Egal(E.perso.chemin.CStr(), studio::NkCsfPersonnage::kDefaut))
			OuvrirBoite(E, 2);
		else
			EnregistrerSous(E, E.perso.chemin.CStr());
	}
	void CmdEnregistrerSous(void *u) {
		OuvrirBoite(*(Etat *)u, 2);
	}
	void CmdExporter(void *u) {
		OuvrirBoite(*(Etat *)u, 3);
	}

	void MenuFichier(NkEditorFrameContext &ec, void *u) {
		nkgui::NkGuiContext &ctx = ec.Ui();
		if (nkgui::MenuItem(ctx, "Nouveau personnage", "Ctrl+N"))
			CmdNouveau(u);
		if (nkgui::MenuItem(ctx, "Ouvrir...", "Ctrl+O"))
			CmdOuvrir(u);
		if (nkgui::MenuItem(ctx, "Enregistrer", "Ctrl+S"))
			CmdEnregistrer(u);
		if (nkgui::MenuItem(ctx, "Enregistrer sous..."))
			CmdEnregistrerSous(u);
		if (nkgui::MenuItem(ctx, "Exporter le maillage (.obj)..."))
			CmdExporter(u);
	}

	/// La boite de fichiers, peinte au-dessus de tout.
	void Surcouche(NkEditorFrameContext &ec, void *u) {
		Etat &E = *(Etat *)u;
		if (!E.boite.ouverte || !E.shell)
			return;
		if (NkBoiteFichiersDessiner(ec.Ui(), E.boite, E.shell->KitTheme()) && E.boite.resultats.Size() > 0u) {
			const char *c = E.boite.resultats[0].CStr();
			if (E.modeBoite == 1)
				Ouvrir(E, c);
			else if (E.modeBoite == 2)
				EnregistrerSous(E, c);
			else
				Exporter(E, c);
		}
	}

	/// Les points nommes des sondes (« @vue », « @c_<id>[_g|_d] »).
	bool Resoudre(const char *nom, float32 &x, float32 &y) {
		if (!gEtat)
			return false;
		// (24/12) « @vue_corps », « @vue_visage », « @vue_profil » : les trois boutons de cadrage (NkCsfVue3D::OnUI les
		// pose a a.x + 10 + 78 i, a.y + 10, 72 x 24)
		if (gEtat->vue && (Egal(nom, "vue_corps") || Egal(nom, "vue_visage") || Egal(nom, "vue_profil"))) {
			const nkgui::NkRect &z = gEtat->vue->zone;
			if (z.w <= 0.f)
				return false;
			const float32 i = Egal(nom, "vue_corps") ? 0.f : (Egal(nom, "vue_visage") ? 1.f : 2.f);
			x = z.x + 10.f + 78.f * i + 36.f;
			y = z.y + 22.f;
			NkPrintfSortie("[fenetre] point @%s -> (%.1f, %.1f)\n", nom, (float64)x, (float64)y);
			return true;
		}
		if (gEtat->vue && (Egal(nom, "vue") || Egal(nom, "vue_d"))) {
			const nkgui::NkRect &z = gEtat->vue->zone;
			if (z.w <= 0.f)
				return false;
			x = z.x + 0.5f * z.w + (Egal(nom, "vue_d") ? 100.f : 0.f);
			y = z.y + 0.5f * z.h;
			return true;
		}
		if (gEtat->reglages && nom[0] == 'c' && nom[1] == '_') {
			char id[64];
			usize k = 0u;
			const char *s = nom + 2;
			while (s[k] && k + 1u < sizeof(id)) {
				id[k] = s[k];
				++k;
			}
			id[k] = 0;
			// (24/12) « @c_<id> » vise la POIGNEE, « _g » 5 % et « _d » 95 % de la PISTE (pas de la ligne : la premiere
			// version visait 50 % et 90 % de la ligne entiere, dont le texte ; un glisser qui sortait de la piste dans
			// l'image du clic perdait le clic, banc_fenetre1 F2 ROUGE)
			float32 part = -1.f;
			if (k > 2u && id[k - 2u] == '_' && (id[k - 1u] == 'g' || id[k - 1u] == 'd')) {
				part = id[k - 1u] == 'g' ? 0.05f : 0.95f;
				id[k - 2u] = 0;
			}
			if (!gEtat->reglages->PointCurseur(id, part, x, y))
				return false;
			NkPrintfSortie("[fenetre] point @%s -> (%.1f, %.1f)\n", nom, (float64)x, (float64)y);
			return true;
		}
		// (24/12) les cheveux : « @s_<style> » (la ligne du style, par son nom de fichier : crepue, bouclee...) et
		// « @h_<reglage>[_g|_d] » (longueur, eumelanine, pheomelanine ; la poignee, 5 % ou 95 % de la piste)
		if (gEtat->reglages && (nom[0] == 's' || nom[0] == 'h') && nom[1] == '_') {
			char id[64];
			usize k = 0u;
			while (nom[2 + k] && k + 1u < sizeof(id)) {
				id[k] = nom[2 + k];
				++k;
			}
			id[k] = 0;
			bool ok = false;
			if (nom[0] == 's') {
				for (uint32 s = 0u; s < studio::NkCsfCheveux::kNbStyles && !ok; ++s)
					if (Egal(id, studio::NkCsfCheveux::NomStyle(s)))
						ok = gEtat->reglages->PointStyle(s, x, y);
			} else {
				float32 part = -1.f;
				if (k > 2u && id[k - 2u] == '_' && (id[k - 1u] == 'g' || id[k - 1u] == 'd')) {
					part = id[k - 1u] == 'g' ? 0.05f : 0.95f;
					id[k - 2u] = 0;
				}
				ok = gEtat->reglages->PointCheveux(id, part, x, y);
			}
			if (ok)
				NkPrintfSortie("[fenetre] point @%s -> (%.1f, %.1f)\n", nom, (float64)x, (float64)y);
			return ok;
		}
		return false;
	}

	/// A chaque image (le crochet du menu applicatif) : la reconstruction, le script, les sondes.
	void ParImage(NkEditorFrameContext &ec, void *u) {
		(void)ec;
		Etat &E = *(Etat *)u;
		++E.image;
		if (E.reglages && E.reglages->sale) {
			E.reglages->sale = false;
			char pq[512] = {0}, l[700];
			if (E.perso.Construire(pq, sizeof(pq)))
				NkSnprintf(l, sizeof(l), "reconstruit v%u empreinte %016llx en %.1f ms (%u formes dosees), taille %.3f m, masse %.1f kg",
						   E.perso.version, (unsigned long long)E.perso.maillage.empreinte, (float64)E.perso.dureeMs,
						   E.perso.bilan.dosees, (float64)E.perso.maillage.taille, (float64)(E.perso.maillage.volume * 980.f));
			else
				NkSnprintf(l, sizeof(l), "ECHEC de la reconstruction : %s", pq);
			Dire(E, l);
		}
		// (24/12) LES CHEVEUX : le style clique, puis la pousse sur le corps courant quand un reglage
		// des cheveux ou le corps a change. Pas pendant un glisser (un curseur tenu) : la pousse coute plus qu'une
		// reconstruction du corps ; elle se fait au relachement.
		if (E.reglages && E.reglages->styleDemande != 0xFFFFFFFFu) {
			char pq[300] = {0}, l[400];
			const uint32 s = E.reglages->styleDemande;
			E.reglages->styleDemande = 0xFFFFFFFFu;
			if (E.cheveux.Choisir(s, pq, sizeof(pq)))
				NkSnprintf(l, sizeof(l), "style de cheveux : %s", studio::NkCsfCheveux::NomStyle(s));
			else
				NkSnprintf(l, sizeof(l), "ECHEC du style de cheveux : %s", pq);
			Dire(E, l);
		}
		const bool tenu = ec.Ui().activeId != nkgui::NKGUI_ID_NONE;
		if (!tenu && E.perso.pret && (E.cheveux.sale || (E.cheveux.style != 0u && E.corpsCheveux != E.perso.version))) {
			char pq[300] = {0}, l[500];
			E.corpsCheveux = E.perso.version;
			if (E.cheveux.Pousser(E.perso.maillage, pq, sizeof(pq)))
				NkSnprintf(l, sizeof(l), "cheveux %s : %u meches, %u points, en %.0f ms (corps v%u)",
						   studio::NkCsfCheveux::NomStyle(E.cheveux.style), E.cheveux.meches.NbMeches(),
						   (uint32)(E.cheveux.meches.points.Size() / 3u), (float64)E.cheveux.dureeMs, E.perso.version);
			else
				NkSnprintf(l, sizeof(l), "ECHEC de la pousse des cheveux : %s", pq);
			Dire(E, l);
		}
		// (24/12 vers 09 h) ce que la vue envoie au dessin, au journal seulement (le message affiche ne change pas) :
		// le banc verifie que les sommets restent sous la capacite des tampons de NKCanvas (C10)
		if (E.vue && E.vue->segmentsPeints != E.segmentsDits) {
			E.segmentsDits = E.vue->segmentsPeints;
			NkPrintfSortie("[fenetre] image %d : vue : %u segments dessines, %u sommets du corps\n", E.image,
						   E.vue->segmentsPeints, (uint32)E.perso.maillage.p.Size());
		}
		static NkEditorScriptEvenements sScript;
		sScript.Tick();
		char ch[400];
		if (EntreeImage(env::GetEnvVar("NK_CS_MAILLAGE"), E.image, ch, sizeof(ch)))
			Exporter(E, ch);
		// (24/12) les cheveux courants au format .nkmeches (le meme ecrivain que NKCsCreateur --meches)
		if (EntreeImage(env::GetEnvVar("NK_CS_MECHES"), E.image, ch, sizeof(ch))) {
			char l[600];
			NkSnprintf(l, sizeof(l), "%s %s (%u meches)",
					   studio::NkCsEcrireMeches(ch, E.cheveux.meches) ? "meches ecrites" : "ECHEC : meches non ecrites", ch,
					   E.cheveux.meches.NbMeches());
			Dire(E, l);
		}
		if (EntreeImage(env::GetEnvVar("NK_CS_ENREGISTRER"), E.image, ch, sizeof(ch)))
			EnregistrerSous(E, ch);
		if (EntreeImage(env::GetEnvVar("NK_CS_RECHARGER"), E.image, ch, sizeof(ch)))
			Ouvrir(E, ch);
		if (EntreeImage(env::GetEnvVar("NK_CAPTURE_FENETRE"), E.image, ch, sizeof(ch)) && E.shell &&
			E.shell->Renderer()) {
			const bool arme = E.shell->Renderer()->CaptureNext(ch);
			NkPrintfSortie("[fenetre] CAPTURE image=%d -> %s (%s)\n", E.image, ch, arme ? "armee" : "REFUSEE par le dorsal");
		}
		const char *q = env::GetEnvVar("NK_CS_QUITTER");
		if (q && *q) {
			int32 n = 0;
			for (const char *c = q; *c >= '0' && *c <= '9'; ++c)
				n = n * 10 + (*c - '0');
			if (E.image == n && E.shell) {
				NkPrintfSortie("[fenetre] image %d : fermeture demandee (NK_CS_QUITTER)\n", E.image);
				E.shell->RequestClose();
			}
		}
	}

	/// (24/12) LANCEE PAR UN DOUBLE-CLIC. Les chemins des donnees (le personnage livre, le
	/// studio.nkparams qu'il cite) sont relatifs a la racine `Nkentseu\`. Lancee depuis l'explorateur, le dossier courant
	/// est celui de l'exe (Build/Bin/Release-Windows/NKCharacterStudioFenetre) : rien ne s'ouvrait. Si le personnage livre
	/// n'est pas vu depuis le dossier courant, on remonte depuis le dossier de l'exe (8 niveaux au plus) jusqu'au dossier
	/// qui le contient, et on en fait le dossier courant. Lancee depuis la racine (les bancs), rien ne change.
	void TrouverRacine() {
		if (NkFile::Exists(studio::NkCsfPersonnage::kDefaut))
			return;
		NkPath d = NkPath::GetExecutableDirectory();
		for (int32 k = 0; k < 8; ++k) {
			if (NkFile::Exists(d / studio::NkCsfPersonnage::kDefaut)) {
				if (NkDirectory::SetCurrentDirectory(d))
					NkPrintfSortie("[fenetre] racine trouvee depuis l'exe : %s\n", d.CStr());
				return;
			}
			const NkPath parent = d.GetParent();
			if (parent.ToString() == d.ToString())
				break;
			d = parent;
		}
		NkPrintfSortie("[fenetre] racine Nkentseu introuvable depuis l'exe : lancer depuis la racine\n");
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;
	TrouverRacine();
	auto shell = memory::NkMakeUnique<NkEditorShell>();
	NkEditorShellConfig cfg;
	cfg.title = "NKCharacter Studio";
	cfg.width = 1600;
	cfg.height = 900;
	static NkEditorCanvasRenderer rendu;
	cfg.renderer = &rendu;
	if (!shell || !shell->Init(cfg))
		return -1;

	// l'etat est gros (les donnees de la source B) : sur le tas, jamais sur la pile
	auto etat = memory::NkMakeUnique<Etat>();
	Etat &E = *etat;
	gEtat = &E;
	E.shell = shell.Get();
	static studio::NkCsfVue3D vue(&E.perso);
	static studio::NkCsfReglages reglages(&E.perso);
	E.vue = &vue;
	E.reglages = &reglages;
	vue.cheveux = &E.cheveux; // (24/12) les cheveux, dessines par la vue, regles dans les reglages
	reglages.cheveux = &E.cheveux;
	shell->AddPanel(&vue);
	shell->AddPanel(&reglages);

	shell->SetAppMenu(&ParImage, &E);
	shell->SetFileMenu(&MenuFichier, &E);
	shell->SetOverlay(&Surcouche, &E);
	shell->RegisterCommand("Fichier: Nouveau personnage", &CmdNouveau, &E, "Ctrl+N");
	shell->RegisterCommand("Fichier: Ouvrir", &CmdOuvrir, &E, "Ctrl+O");
	shell->RegisterCommand("Fichier: Enregistrer", &CmdEnregistrer, &E, "Ctrl+S");
	shell->RegisterCommand("Fichier: Enregistrer sous", &CmdEnregistrerSous, &E);
	shell->RegisterCommand("Fichier: Exporter le maillage", &CmdExporter, &E);
	NkScriptEvenementsResolveur() = &Resoudre;

	const char *depart = env::GetEnvVar("NK_CS_OUVRIR");
	Ouvrir(E, (depart && *depart) ? depart : studio::NkCsfPersonnage::kDefaut);

	const int r = shell->Run();
	gEtat = nullptr;
	return r;
}
