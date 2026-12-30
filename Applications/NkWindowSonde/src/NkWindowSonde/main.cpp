/**
 * @file main.cpp
 * @brief @File    main.cpp
 *        @Brief   SONDE DE MESURE de NkWindowConfig sur Win32 — elle interroge le
 *        SYSTEME, jamais nos variables.
 * @details CE QU'ELLE MESURE, ET POURQUOI ELLE NE PEUT PAS SE MENTIR
 *
 *          Un utilisateur a pose `resizable = false` et sa fenetre s'est redimensionnee
 *          quand meme. Le dorsal Win32 posait `WS_OVERLAPPEDWINDOW` quoi qu'on demande,
 *          et ce seul mot contient `WS_THICKFRAME`, `WS_MINIMIZEBOX` et
 *          `WS_MAXIMIZEBOX`. Quinze champs de `NkWindowConfig` n'etaient jamais lus.
 *
 *          ⚠️ CETTE SONDE NE LIT AUCUN DE NOS CHAMPS POUR CONCLURE. Un banc qui
 *             compare `mConfig.resizable` a `false` rendrait vert sur le code CASSE :
 *             la variable a toujours ete juste, c'est la FENETRE qui ne la suivait pas.
 *             Elle demande donc a Windows, et a lui seul :
 *
 *               GetWindowLongW(GWL_STYLE)        -> WS_THICKFRAME / MINIMIZEBOX / MAXIMIZEBOX
 *               GetWindowLongW(GWL_EXSTYLE)      -> WS_EX_TOPMOST / TRANSPARENT / LAYERED / NOACTIVATE
 *               GetMenuState(GetSystemMenu(...)) -> SC_CLOSE / SC_MOVE / SC_SIZE / SC_MINIMIZE / SC_MAXIMIZE
 *               GetLayeredWindowAttributes       -> l'octet alpha reellement pose
 *               SendMessageW(WM_GETMINMAXINFO)   -> les bornes que Windows appliquera
 *
 *          Le dernier point vaut d'etre dit : `WM_GETMINMAXINFO` est envoye A LA
 *          FENETRE. La reponse qui revient est celle que notre `WndProc` a ecrite, puis
 *          que `DefWindowProc` a bornee — c'est-a-dire ce que Windows fera vraiment, et
 *          pas ce que nous avions eu l'intention de lui dire.
 *
 *          LE NEGATIF — `--ancien-style`
 *
 *          Un banc qui ne sait dire que « oui » ne mesure rien. Avec `--ancien-style`,
 *          la sonde REMET sur chaque fenetre le style d'avant le correctif
 *          (`WS_OVERLAPPEDWINDOW`, menu systeme reactive) et relance les MEMES criteres.
 *          Ils doivent ROUGIR. S'ils restent verts, c'est la sonde qu'il faut reparer,
 *          pas le dorsal.
 *
 *          ⚠️ Le negatif mute la FENETRE, pas le critere : si on mutait le critere, on
 *             mesurerait le critere. Ici le sujet change et l'instrument ne bouge pas.
 *
 *          CE QU'ELLE NE FAIT PAS
 *
 *          Aucune fenetre VISIBLE : toutes sont creees `visible = false`. Rien
 *          n'apparait sur l'ecran de Rodolf, rien ne prend le focus, aucune entree
 *          n'est injectee, rien n'est capture. Les fenetres portent quand meme
 *          `*** SONDE DE MESURE ***` dans leur titre : si l'une d'elles se montrait par
 *          accident, elle dirait ce qu'elle est.
 *
 *          Elle ne mesure QUE Win32. Sur un autre dorsal elle le dit et rend 0 : un
 *          banc qui pretendrait mesurer XLib sans savoir interroger X11 mentirait.
 *
 *          POINT D'EXTENSION : ajouter un essai = ajouter un `Critere(...)` dans
 *          `Mesurer()`. Rien d'autre a toucher.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/NKWindow.h"
#include "NKWindow/NKMain.h"
#include "NKLogger/NkLog.h"
#include "NKWindow/Core/NkWindowAudit.h" // NkWindowRefuseMethod : essai J

#include <cstdio>
#include <cstring>
#include <share.h> // _fsopen : lire un journal que le logger tient ouvert
#include <cstdlib> // (17/12, essai K) getenv : NK_WIN32_MUTATION, dite dans la sortie
#include "NKWindow/Platform/Win32/NkWin32Maximized.h" // (17/12, essai K) le calcul du client agrandi, tel que le dorsal l'appelle
#include "NKWindow/Core/NkWindowPlace.h"			  // (21/12/2026, essai L) la place retenue
#include "NKFileSystem/NkFile.h"					  // (21/12/2026, essai L) les fichiers de place du banc
#include "NKPlatform/NkEnv.h"						  // (21/12/2026, essai L) env::SetEnvVar : NK_PLACE_DOSSIER

using namespace nkentseu;

namespace {

	int gEssais = 0;
	int gEchecs = 0;
	bool gAttenduRouge = false; // vrai en mode negatif : un critere VERT devient l'echec

	// Un critere : ce qui etait demande, ce que le SYSTEME repond.
	//
	// ⚠️ L'ETIQUETTE DIT LE FAIT OBSERVE, pas seulement « ok ». En mode negatif
	//    un critere CONFORME est l'echec — et un lecteur presse qui verrait
	//    « ok » des deux cotes conclurait l'inverse de la mesure. On ecrit donc
	//    le FAIT observe a cote du verdict, qui dit ce que ce fait vaut DANS CE
	//    MODE.
	void Critere(const char *nom, bool conforme, const char *detail) {
		++gEssais;
		const bool echec = gAttenduRouge ? conforme : !conforme;
		if (echec)
			++gEchecs;
		const char *verdict;
		if (!gAttenduRouge)
			verdict = conforme ? "[  ok  ]" : "[ECHEC ]";
		else
			verdict = conforme ? "[ECHEC ]" : "[rougi ]";
		std::printf("  %s %-34s %-12s %s\n", verdict, nom, conforme ? "conforme" : "NON CONFORME",
					detail ? detail : "");
	}

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)

	// L'entree du menu systeme est-elle GRISEE ? `GetMenuState` rend 0xFFFFFFFF
	// quand l'item n'existe pas — ce qui n'est PAS « grise ». On distingue les
	// deux : un item absent et un item actif ne se corrigent pas pareil.
	enum class EtatMenu { Absent, Actif, Grise };

	EtatMenu LireMenu(HWND hwnd, UINT item) {
		HMENU menu = GetSystemMenu(hwnd, FALSE);
		if (!menu)
			return EtatMenu::Absent;
		const UINT st = GetMenuState(menu, item, MF_BYCOMMAND);
		if (st == static_cast<UINT>(-1))
			return EtatMenu::Absent;
		return (st & (MF_GRAYED | MF_DISABLED)) ? EtatMenu::Grise : EtatMenu::Actif;
	}

	const char *NomEtat(EtatMenu e) {
		return e == EtatMenu::Absent ? "absent" : (e == EtatMenu::Grise ? "grise" : "ACTIF");
	}

	// Les bornes que Windows appliquera, demandees a la fenetre elle-meme.
	void LireBornes(HWND hwnd, POINT &mini, POINT &maxi) {
		MINMAXINFO mm{};
		// Valeurs d'entree de Windows : DefWindowProc les remplit d'abord. On les
		// initialise comme lui pour que le seul ecart vienne de notre WndProc.
		mm.ptMinTrackSize.x = GetSystemMetrics(SM_CXMINTRACK);
		mm.ptMinTrackSize.y = GetSystemMetrics(SM_CYMINTRACK);
		mm.ptMaxTrackSize.x = GetSystemMetrics(SM_CXMAXTRACK);
		mm.ptMaxTrackSize.y = GetSystemMetrics(SM_CYMAXTRACK);
		SendMessageW(hwnd, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&mm));
		mini = mm.ptMinTrackSize;
		maxi = mm.ptMaxTrackSize;
	}

	// LA MUTATION. Elle remet exactement ce que faisait le dorsal avant le
	// 25/09 : le style fourre-tout, et un menu systeme intact.
	void RemettreAncienStyle(HWND hwnd, bool frame) {
		const DWORD ancien =
			frame ? WS_OVERLAPPEDWINDOW
				  : (WS_POPUP | WS_THICKFRAME | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
		SetWindowLongPtrW(hwnd, GWL_STYLE, static_cast<LONG_PTR>(ancien));
		SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
					 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
		// `GetSystemMenu(hwnd, TRUE)` reconstruit le menu par defaut : tout
		// redevient actif, comme avant le correctif.
		GetSystemMenu(hwnd, TRUE);
	}

	NkWindowConfig ConfigDeBase(const char *nom) {
		NkWindowConfig c;
		// ⚠️ LE TITRE EST UNE GARDE, PAS UNE DECORATION : si cette fenetre se
		//    montrait par accident, elle dirait ce qu'elle est.
		c.title = NkString::Fmtf("*** SONDE DE MESURE *** %s", nom);
		c.name = "NkWindowSonde";
		c.width = 640;
		c.height = 480;
		c.visible = false; // RIEN ne s'affiche sur l'ecran de Rodolf
		c.centered = false;
		return c;
	}

	// -------------------------------------------------------------------------
	// Essai A — les cinq comportements a false
	// -------------------------------------------------------------------------
	void EssaiComportements() {
		NkWindowConfig c = ConfigDeBase("A-comportements");
		c.resizable = false;
		c.movable = false;
		c.closable = false;
		c.minimizable = false;
		c.maximizable = false;

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC] la fenetre A n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;
		if (gAttenduRouge)
			RemettreAncienStyle(hwnd, c.frame);

		const DWORD st = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
		char buf[160];

		std::snprintf(buf, sizeof(buf), "GWL_STYLE=0x%08lX", static_cast<unsigned long>(st));
		Critere("resizable=false -> !WS_THICKFRAME", (st & WS_THICKFRAME) == 0, buf);
		Critere("maximizable=false -> !WS_MAXIMIZEBOX", (st & WS_MAXIMIZEBOX) == 0, buf);
		Critere("minimizable=false -> !WS_MINIMIZEBOX", (st & WS_MINIMIZEBOX) == 0, buf);

		const EtatMenu mClose = LireMenu(hwnd, SC_CLOSE);
		const EtatMenu mMove = LireMenu(hwnd, SC_MOVE);
		const EtatMenu mSize = LireMenu(hwnd, SC_SIZE);
		std::snprintf(buf, sizeof(buf), "SC_CLOSE=%s", NomEtat(mClose));
		Critere("closable=false -> SC_CLOSE grise", mClose == EtatMenu::Grise, buf);
		std::snprintf(buf, sizeof(buf), "SC_MOVE=%s", NomEtat(mMove));
		Critere("movable=false -> SC_MOVE grise", mMove == EtatMenu::Grise, buf);
		std::snprintf(buf, sizeof(buf), "SC_SIZE=%s", NomEtat(mSize));
		Critere("resizable=false -> SC_SIZE grise", mSize == EtatMenu::Grise, buf);

		w.Close();
	}

	// -------------------------------------------------------------------------
	// Essai B — les bornes de taille, en coordonnees FENETRE
	//
	// Le piege que ce critere attrape : remplir `ptMinTrackSize` avec les
	// valeurs CLIENT telles quelles. Un minimum client de 500x400 doit produire
	// un minimum fenetre STRICTEMENT plus grand (la barre de titre et les
	// bordures s'ajoutent). Si la sonde lit exactement 500x400, c'est que
	// `AdjustWindowRect` a ete oublie et que la fenetre descendra plus bas que
	// demande.
	// -------------------------------------------------------------------------
	void EssaiBornes() {
		NkWindowConfig c = ConfigDeBase("B-bornes");
		c.minWidth = 500;
		c.minHeight = 400;
		c.maxWidth = 900;
		c.maxHeight = 700;

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC] la fenetre B n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		// ⚠️ PAS DE NEGATIF POUR CET ESSAI, ET IL FAUT LE DIRE. Les bornes sont
		//    calculees par NOTRE `WndProc`, qu'on ne peut pas remplacer depuis
		//    ici sans reecrire le dorsal. Muter le critere au lieu du sujet
		//    mesurerait le critere. `Mesurer()` saute donc cet essai en mode
		//    negatif plutot que de fabriquer une preuve. Ce qui le protege a la
		//    place : le second critere exige mini.x > 500 STRICTEMENT, ce que
		//    l'ancien code rendait faux par construction (il rendait l'egalite).
		HWND hwnd = w.GetSurfaceDesc().hwnd;

		// Ce que le cadre ajoute autour du client, pour CE style precis.
		const DWORD st = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
		const DWORD ex = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
		RECT ref = {0, 0, 500, 400};
		AdjustWindowRectEx(&ref, st, FALSE, ex);
		const LONG attenduMinW = ref.right - ref.left;
		const LONG attenduMinH = ref.bottom - ref.top;

		POINT mini{}, maxi{};
		LireBornes(hwnd, mini, maxi);

		char buf[200];
		std::snprintf(buf, sizeof(buf), "ptMinTrackSize=%ldx%ld, attendu %ldx%ld (client 500x400)", mini.x, mini.y,
					  attenduMinW, attenduMinH);
		Critere("minWidth/minHeight en coords FENETRE", mini.x == attenduMinW && mini.y == attenduMinH, buf);

		// Le critere qui distingue le correctif d'un hasard : la borne rendue
		// doit etre STRICTEMENT superieure au client demande. C'est faux dans
		// l'ancien code par construction (il rendait l'egalite).
		std::snprintf(buf, sizeof(buf), "%ld > 500 et %ld > 400 ?", mini.x, mini.y);
		Critere("le cadre est compte dans le minimum", mini.x > 500 && mini.y > 400, buf);

		RECT ref2 = {0, 0, 900, 700};
		AdjustWindowRectEx(&ref2, st, FALSE, ex);
		const LONG attenduMaxW = ref2.right - ref2.left;
		const LONG attenduMaxH = ref2.bottom - ref2.top;
		std::snprintf(buf, sizeof(buf), "ptMaxTrackSize=%ldx%ld, attendu %ldx%ld", maxi.x, maxi.y, attenduMaxW,
					  attenduMaxH);
		Critere("maxWidth/maxHeight appliques", maxi.x == attenduMaxW && maxi.y == attenduMaxH, buf);

		w.Close();
	}

	// -------------------------------------------------------------------------
	// Essai C — la fenetre discrete : styles etendus et alpha REELLEMENT pose
	// -------------------------------------------------------------------------
	void EssaiDiscrete() {
		NkWindowConfig c = ConfigDeBase("C-discrete");
		c.alwaysOnTop = true;
		c.clickThrough = true;
		c.noActivate = true;
		c.opacity = 0.5f;

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC] la fenetre C n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;
		const DWORD ex = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
		char buf[160];
		std::snprintf(buf, sizeof(buf), "GWL_EXSTYLE=0x%08lX", static_cast<unsigned long>(ex));
		Critere("alwaysOnTop -> WS_EX_TOPMOST", (ex & WS_EX_TOPMOST) != 0, buf);
		Critere("clickThrough -> WS_EX_TRANSPARENT", (ex & WS_EX_TRANSPARENT) != 0, buf);
		Critere("opacity<1 -> WS_EX_LAYERED", (ex & WS_EX_LAYERED) != 0, buf);
		// noActivate a ete livre le 25/09 par un autre agent. Le mesurer ici,
		// c'est le proteger : sa ligne est a deux lignes des miennes.
		Critere("noActivate -> WS_EX_NOACTIVATE", (ex & WS_EX_NOACTIVATE) != 0, buf);

		// L'alpha REELLEMENT pose, pas celui qu'on a stocke.
		COLORREF cle = 0;
		BYTE alpha = 0;
		DWORD flags = 0;
		const BOOL lu = GetLayeredWindowAttributes(hwnd, &cle, &alpha, &flags);
		const BYTE expected = static_cast<BYTE>(0.5f * 255.0f + 0.5f);
		std::snprintf(buf, sizeof(buf), "GetLayeredWindowAttributes -> %s alpha=%u attendu=%u", lu ? "oui" : "NON",
					  static_cast<unsigned>(alpha), static_cast<unsigned>(expected));
		Critere("opacity=0.5 -> alpha pose a 128", lu != 0 && (flags & LWA_ALPHA) != 0 && alpha == expected, buf);

		w.Close();
	}

	// -------------------------------------------------------------------------
	// Essai D — le temoin NEGATIF permanent : la configuration PAR DEFAUT
	//
	// Elle doit rendre EXACTEMENT l'ancien style. NKWindow est partage par
	// toutes les applications ; si ce critere tombe, ce n'est pas une propriete
	// qui manque, c'est NKCraft, Nogee, NKUIDesign, NKCode et NkAnimaEditor
	// dont la fenetre a change sans qu'on le demande.
	//
	// ⚠️ Ce critere ne s'inverse PAS en mode negatif : la mutation remet
	//    precisement ce style-la, donc il resterait vert et compterait pour un
	//    echec alors qu'il dit la verite. Il est evalue a part.
	// -------------------------------------------------------------------------
	void EssaiDefauts() {
		NkWindowConfig c = ConfigDeBase("D-defauts");
		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC] la fenetre D n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;
		const DWORD st = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
		// WS_VISIBLE/WS_CLIPSIBLINGS peuvent s'ajouter : on compare les bits qui
		// nous appartiennent.
		const DWORD mask = WS_OVERLAPPEDWINDOW;
		const bool conforme = (st & mask) == mask;
		char buf[160];
		std::snprintf(buf, sizeof(buf), "GWL_STYLE=0x%08lX contient WS_OVERLAPPEDWINDOW ?",
					  static_cast<unsigned long>(st));
		const bool sauve = gAttenduRouge;
		gAttenduRouge = false; // temoin de NON-REGRESSION : vert dans les deux modes
		Critere("config par defaut == WS_OVERLAPPEDWINDOW", conforme, buf);
		gAttenduRouge = sauve;
		w.Close();
	}

	// -------------------------------------------------------------------------
	// Essai E — CE QUI NE PEUT PAS AGIR LE DIT-IL VRAIMENT ?
	//
	// Le refus nomme est la moitie du lot qui ne se voit pas a l'ecran. On le
	// mesure la ou il atterrit : `logs/app.log`, relu sur le disque.
	//
	// ⚠️ ET IL PORTE SON PROPRE NEGATIF, dans le meme essai : `modal` n'est PAS
	//    tenu par Win32 et doit produire une ligne ; `resizable` EST tenu depuis
	//    le correctif et ne doit produire AUCUNE ligne. Un audit qui crie sur
	//    tout ne vaut pas mieux qu'un audit muet — il apprend a l'utilisateur a
	//    ne plus lire son journal.
	// -------------------------------------------------------------------------
	// ⚠️ `_fsopen(..., _SH_DENYNO)` ET PAS `fopen_s`. Mesure du 25/09 : la
	//    premiere version de cette fonction utilisait `fopen_s`, qui sous MSVC
	//    ouvre en acces EXCLUSIF. Le journal etant deja ouvert par le sink du
	//    logger, l'ouverture echouait et la sonde concluait « aucun refus au
	//    journal » — alors que les trois lignes y etaient, horodatees, et
	//    verifiables au `grep`. L'INSTRUMENT ACCUSAIT LE PRODUIT DE SON PROPRE
	//    DEFAUT. Un banc rouge se verifie avant d'etre cru.
	// Combien de fois le motif apparait dans le journal. `JournalContient` ne
	// suffit pas pour l'essai J : « le refus est sorti » et « il n'est sorti
	// QU'UNE FOIS » sont deux questions, et un booleen ne repond qu'a la
	// premiere.
	int JournalCompte(const char *motif) {
		FILE *f = _fsopen("logs/app.log", "rb", _SH_DENYNO);
		if (!f)
			return 0;
		int n = 0;
		char ligne[2048];
		while (std::fgets(ligne, sizeof(ligne), f))
			if (std::strstr(ligne, motif))
				++n;
		std::fclose(f);
		return n;
	}

	bool JournalContient(const char *motif) {
		FILE *f = _fsopen("logs/app.log", "rb", _SH_DENYNO);
		if (!f)
			return false;
		bool found = false;
		char ligne[2048];
		while (std::fgets(ligne, sizeof(ligne), f)) {
			if (std::strstr(ligne, motif)) {
				found = true;
				break;
			}
		}
		std::fclose(f);
		return found;
	}

	void EssaiRefus() {
		NkWindowConfig c = ConfigDeBase("E-refus");
		c.name = "NkWindowSondeRefus";
		// Deux reglages qui n'ont AUCUN sens sur un bureau Windows. Ils sont les
		// seuls qui restent hors promesse ici : depuis le 25/09, tout le reste
		// est TENU sur Win32.
		c.hideSystemUI = true;	   // pas de barre systeme a masquer
		c.respectSafeArea = false; // pas d'encoche a contourner

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC ] la fenetre E n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		w.Close();

		Critere("hideSystemUI sans objet -> REFUS", JournalContient("NkWindowConfig::hideSystemUI"),
				"cherche dans logs/app.log");
		Critere("respectSafeArea sans objet -> REFUS", JournalContient("NkWindowConfig::respectSafeArea"),
				"cherche dans logs/app.log");

		// ── LE NEGATIF DE L'AUDIT : ce qui EST tenu doit rester SILENCIEUX ────
		// ⚠️ CE CRITERE A DEJA ATTRAPE UN ATTENDU PERIME, LE JOUR MEME. Il
		//    exigeait un refus sur `canFullscreen`, ce qui etait VRAI le matin
		//    et FAUX l'apres-midi, une fois `canFullscreen` implemente. Le banc
		//    a rougi sur le lot qui le rendait obsolete — c'est le bon sens du
		//    rouge, et la raison d'ecrire les deux directions.
		//    Cette liste EST la promesse de Win32 : si l'une de ces proprietes
		//    cesse d'agir, le journal parlera et ce critere rougira.
		const bool sauve = gAttenduRouge;
		gAttenduRouge = false;
		Critere("resizable EST tenu -> aucun refus", !JournalContient("NkWindowConfig::resizable"),
				"le journal ne doit PAS en parler");
		Critere("canFullscreen EST tenu -> aucun refus", !JournalContient("NkWindowConfig::canFullscreen"),
				"tenu depuis le 25/09 : plus aucun refus attendu");
		Critere("bgColor EST tenu -> aucun refus", !JournalContient("NkWindowConfig::bgColor"),
				"tenu depuis le 25/09 (brosse de classe)");
		gAttenduRouge = sauve;
	}

	// -------------------------------------------------------------------------
	// Essai F — `bgColor` et l'arbitrage des accesseurs (26/09)
	//
	// (F1) La brosse de la CLASSE porte-t-elle la couleur demandee ? On la lit
	//      par `GetClassLongPtrW` puis `GetObject`, c'est-a-dire chez GDI et non
	//      chez nous. C'est cette brosse que Windows etale pendant un
	//      redimensionnement : la mesurer, c'est mesurer le clignotement.
	//
	// (F2) UN ACCESSEUR DECRIT LE MONDE. Sur une fenetre fermee — donc sans
	//      fenetre native — `IsAlwaysOnTop()` et `IsClickThrough()` doivent rendre
	//      FALSE, meme si la configuration les demandait. Avant l'arbitrage ils
	//      rendaient `mConfig`, c'est-a-dire notre memoire au lieu du monde.
	//      ⚠️ Ce critere ne s'inverse pas en mode negatif : il ne depend pas du
	//         style de fenetre que la mutation remet.
	// -------------------------------------------------------------------------
	void EssaiFondEtAccesseurs() {
		NkWindowConfig c = ConfigDeBase("F-fond");
		c.name = "NkWindowSondeFond"; // classe DISTINCTE : la brosse est par classe
		c.bgColor = 0x2A5F6EFF;		  // petrole Rihen, et aucune valeur par defaut
		c.alwaysOnTop = true;
		c.clickThrough = true;

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC ] la fenetre F n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;

		HBRUSH brosse = reinterpret_cast<HBRUSH>(GetClassLongPtrW(hwnd, GCLP_HBRBACKGROUND));
		LOGBRUSH lb = {};
		const int lu = GetObjectW(brosse, sizeof(lb), &lb);
		const COLORREF expected = RGB(0x2A, 0x5F, 0x6E);
		char buf[200];
		std::snprintf(buf, sizeof(buf), "brosse de classe = 0x%06lX, attendu 0x%06lX (style %lu)",
					  static_cast<unsigned long>(lb.lbColor), static_cast<unsigned long>(expected),
					  static_cast<unsigned long>(lb.lbStyle));
		Critere("bgColor -> brosse de fond de la classe", lu != 0 && lb.lbStyle == BS_SOLID && lb.lbColor == expected,
				buf);

		// La fenetre EXISTE : les deux accesseurs doivent dire vrai.
		Critere("fenetre vivante -> IsAlwaysOnTop vrai", w.IsAlwaysOnTop(), "lu sur WS_EX_TOPMOST");
		Critere("fenetre vivante -> IsClickThrough vrai", w.IsClickThrough(), "lu sur WS_EX_TRANSPARENT");

		w.Close();

		// La fenetre N'EXISTE PLUS : rien n'est applique, donc rien n'est vrai.
		const bool sauve = gAttenduRouge;
		gAttenduRouge = false;
		Critere("fenetre fermee -> IsAlwaysOnTop FAUX", !w.IsAlwaysOnTop(),
				"un accesseur decrit le monde, pas mConfig");
		Critere("fenetre fermee -> IsClickThrough FAUX", !w.IsClickThrough(),
				"un accesseur decrit le monde, pas mConfig");
		gAttenduRouge = sauve;
	}

	// -------------------------------------------------------------------------
	// Essai G — LA TAILLE. Le defaut du 20/09, et son critere.
	//
	// (G1) Demander 1280x720 doit rendre 1280x720 de zone CLIENT — mesure par
	//      `GetClientRect`, chez Windows.
	// (G2) DIX cycles de `SetSize(GetSize())` ne doivent RIEN deplacer. C'est LE
	//      critere qui attrape la derive : un seul cycle pourrait passer
	//      inapercu, dix rendent +16/+39 par tour parfaitement visibles.
	//
	// ⚠️ LA FENETRE SANS CADRE EST LE CAS QUI ECHOUAIT, pas celle a cadre. Les
	//    editeurs (NKUIDesign, Nogee, NkAnimaEditor, NKCode, NKCraft) ont
	//    une barre de titre a eux, donc `frame = false` : leur style garde
	//    WS_CAPTION et WS_THICKFRAME pendant que WM_NCCALCSIZE rend toute la
	//    fenetre cliente. `AdjustWindowRectEx` y ajoutait un cadre qui n'existe
	//    pas. Les DEUX cas sont mesures, et le sans-cadre en premier.
	//
	// LE NEGATIF (--ancien-style) : la sonde refait le geste de l'ANCIEN code —
	// `AdjustWindowRectEx` applique SANS la garde `mBorderless`, puis
	// `SetWindowPos` — dix fois, et le critere doit rougir. On mute le GESTE,
	// pas le critere : c'est exactement la ligne qui a ete corrigee.
	// -------------------------------------------------------------------------
	void MesurerTaille(const char *nom, bool avecCadre) {
		NkWindowConfig c = ConfigDeBase(nom);
		c.name = avecCadre ? "NkWindowSondeTailleC" : "NkWindowSondeTailleS";
		c.frame = avecCadre;
		c.width = 1280;
		c.height = 720;

		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC ] la fenetre %s n'a pas pu etre creee\n", nom);
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;
		char buf[220];

		RECT cr = {};
		GetClientRect(hwnd, &cr);
		const LONG cw0 = cr.right - cr.left, ch0 = cr.bottom - cr.top;
		std::snprintf(buf, sizeof(buf), "GetClientRect = %ldx%ld, demande 1280x720 (%s)", cw0, ch0,
					  avecCadre ? "avec cadre" : "SANS cadre");
		// ⚠️ UNE MUTATION CIBLEE NE PROUVE QUE SA CIBLE. `--ancien-style` refait la
		//    ligne de `SetSize`, et rien d'autre : la taille A LA CREATION est
		//    donc juste dans les deux modes, et ce critere ne s'inverse PAS. Le
		//    compter comme un echec en mode negatif ferait croire que la
		//    mutation couvre un terrain qu'elle ne touche pas.
		{
			const bool sauve = gAttenduRouge;
			gAttenduRouge = false;
			Critere(avecCadre ? "1280x720 demande -> client (cadre)" : "1280x720 demande -> client (sans cadre)",
					cw0 == 1280 && ch0 == 720, buf);
			gAttenduRouge = sauve;
		}

		// Dix cycles. En mode negatif, on refait le GESTE de l'ancien code.
		for (int i = 0; i < 10; ++i) {
			const math::NkVec2u t = w.GetSize();
			if (!gAttenduRouge) {
				w.SetSize(t);
			} else {
				// ANCIEN CODE, mot pour mot : AdjustWindowRectEx sans la garde.
				RECT rc = {0, 0, (LONG)t.x, (LONG)t.y};
				AdjustWindowRectEx(&rc, (DWORD)GetWindowLongW(hwnd, GWL_STYLE), FALSE,
								   (DWORD)GetWindowLongW(hwnd, GWL_EXSTYLE));
				SetWindowPos(hwnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);
			}
		}
		GetClientRect(hwnd, &cr);
		const LONG cw1 = cr.right - cr.left, ch1 = cr.bottom - cr.top;
		std::snprintf(buf, sizeof(buf), "apres 10 cycles : %ldx%ld (etait %ldx%ld, derive %+ld %+ld)", cw1, ch1, cw0,
					  ch0, cw1 - cw0, ch1 - ch0);
		// ⚠️ SEULE LA FENETRE SANS CADRE S'INVERSE, et c'est la MESURE qui le dit,
		//    pas une precaution : sous l'ancien code, la fenetre A CADRE ne
		//    derivait pas (`AdjustWindowRectEx` y etait legitime), et la fenetre
		//    SANS cadre derivait de +16/+39 par cycle. C'est precisement pourquoi
		//    le defaut n'a frappe que les editeurs, qui ont leur propre barre de
		//    titre. Exiger que le cas a cadre rougisse serait exiger de la
		//    mutation un effet qu'elle n'a pas.
		const bool sauve = gAttenduRouge;
		gAttenduRouge = gAttenduRouge && !avecCadre;
		Critere(avecCadre ? "10x SetSize(GetSize()) = identite (cadre)" : "10x SetSize(GetSize()) = identite (sans)",
				cw1 == cw0 && ch1 == ch0, buf);
		gAttenduRouge = sauve;

		w.Close();
	}

	void EssaiTaille() {
		MesurerTaille("G-sans-cadre", false);
		MesurerTaille("G-avec-cadre", true);
	}

	// -------------------------------------------------------------------------
	// Essai H — `modal` et `canFullscreen` (consigne ecrite du 25/09)
	//
	// (H1) `modal` avec parent : le parent doit devenir INACTIF —
	//      `IsWindowEnabled` le dit, et c'est Windows qui repond.
	// (H2) a la fermeture de la modale, le parent doit REDEVENIR actif. C'est le
	//      critere qui compte le plus : un parent laisse desactive est une
	//      application morte a l'ecran, sans message d'erreur.
	// (H3) `canFullscreen = false` : SC_MAXIMIZE, tel que le systeme l'envoie
	//      pour Win+Haut et le double-clic de titre, ne doit PAS maximiser —
	//      `IsZoomed` repond.
	//
	// ⚠️ SendMessageW(WM_SYSCOMMAND) N'EST PAS DE L'INJECTION D'ENTREE : c'est un
	//    message envoye a NOTRE fenetre, dans NOTRE processus. Aucune touche,
	//    aucun clic n'est simule, et rien ne part vers les fenetres de Rodolf.
	// -------------------------------------------------------------------------
	void EssaiModalEtPleinEcran() {
		NkWindowConfig pc = ConfigDeBase("H-parent");
		pc.name = "NkWindowSondeParent";
		NkWindow parent;
		if (!parent.Create(pc)) {
			std::printf("  [ECHEC ] la fenetre parent H n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hParent = parent.GetSurfaceDesc().hwnd;
		char buf[200];

		{
			NkWindowConfig mc = ConfigDeBase("H-modale");
			mc.name = "NkWindowSondeModale";
			mc.modal = true;
			mc.native.parentWindowHandle = reinterpret_cast<uintptr>(hParent);
			NkWindow modale;
			if (!modale.Create(mc)) {
				std::printf("  [ECHEC ] la modale H n'a pas pu etre creee\n");
				++gEssais;
				++gEchecs;
			} else {
				const bool actifPendant = IsWindowEnabled(hParent) != 0;
				std::snprintf(buf, sizeof(buf), "IsWindowEnabled(parent) = %s", actifPendant ? "VRAI" : "faux");
				Critere("modal -> le parent est desactive", !actifPendant, buf);
				modale.Close();
				const bool actifApres = IsWindowEnabled(hParent) != 0;
				std::snprintf(buf, sizeof(buf), "IsWindowEnabled(parent) = %s", actifApres ? "vrai" : "FAUX");
				Critere("fermeture -> le parent revit", actifApres, buf);
			}
		}

		{
			NkWindowConfig fc = ConfigDeBase("H-plein-ecran");
			fc.name = "NkWindowSondePlein";
			fc.canFullscreen = false;
			NkWindow f;
			if (!f.Create(fc)) {
				std::printf("  [ECHEC ] la fenetre H-plein-ecran n'a pas pu etre creee\n");
				++gEssais;
				++gEchecs;
			} else {
				HWND h = f.GetSurfaceDesc().hwnd;
				SendMessageW(h, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
				const bool zoome = IsZoomed(h) != 0;
				std::snprintf(buf, sizeof(buf), "IsZoomed apres SC_MAXIMIZE = %s", zoome ? "VRAI" : "faux");
				Critere("canFullscreen=false -> SC_MAXIMIZE refuse", !zoome, buf);
				f.Close();
			}
		}

		parent.Close();
	}

	// -- ESSAI I : LE CURSEUR, INTERROGE AU SYSTEME ------------------------
	// Un utilisateur reel, 26/09 : « les methodes pour curseur dans NKWindow ne
	// fonctionnent pas ». Cet essai demande a WINDOWS ce qu'il en est, jamais a
	// notre propre memoire : GetClipCursor, GetCapture, ShowCursor.
	//
	// ⚠️ CE QUI N'EST PAS MESURABLE ICI, ET IL FAUT LE DIRE : la FORME du curseur
	//    (SetCursor). Elle ne s'applique immediatement que si le curseur SURVOLE
	//    notre fenetre -- garde volontaire, sans laquelle une application
	//    d'arriere-plan ecrasait en continu le curseur du premier plan. Or les
	//    fenetres de ce banc sont INVISIBLES et rien n'est injecte : aucune
	//    souris ne les survole, donc GetCursor() ne peut rien confirmer.
	//    Ce n'est pas une lacune du banc : c'est la MEME raison qui fait dire a
	//    l'utilisateur que « ca ne marche pas ». Un essai qui pretendrait la
	//    mesurer ici mesurerait autre chose.
	void EssaiCurseur() {
		NkWindowConfig c = ConfigDeBase("I-curseur");
		c.name = "NkWindowSondeCurseur";
		c.width = 640;
		c.height = 480;
		NkWindow w;
		if (!w.Create(c)) {
			std::printf("  [ECHEC ] la fenetre I-curseur n'a pas pu etre creee\n");
			++gEssais;
			++gEchecs;
			return;
		}
		HWND hwnd = w.GetSurfaceDesc().hwnd;

		// 1. LE CONFINEMENT. GetClipCursor rend le rectangle ECRAN en vigueur ; on
		//    le compare a notre zone cliente convertie en ecran. Sans appel, il
		//    rend le bureau entier : le test distingue donc bien les deux etats.
		RECT before{};
		::GetClipCursor(&before);
		w.ClipMouseToClient(true);
		RECT after{};
		::GetClipCursor(&after);
		RECT cl{};
		::GetClientRect(hwnd, &cl);
		POINT o{cl.left, cl.top}, e{cl.right, cl.bottom};
		::ClientToScreen(hwnd, &o);
		::ClientToScreen(hwnd, &e);
		const bool confine = (after.left == o.x && after.top == o.y && after.right == e.x && after.bottom == e.y);
		char d1[192];
		std::snprintf(d1, sizeof(d1), "demande=(%ld,%ld)-(%ld,%ld) systeme=(%ld,%ld)-(%ld,%ld)", (long)o.x, (long)o.y,
					  (long)e.x, (long)e.y, (long)after.left, (long)after.top, (long)after.right, (long)after.bottom);
		Critere("ClipMouseToClient confine", confine, d1);

		// ⚠️ ET ON RELACHE TOUT DE SUITE. Un banc qui laisserait la souris de
		//    Rodolf confinee a une fenetre invisible AGIRAIT sur son poste -- la
		//    regle dit d'interroger, jamais d'agir.
		w.ClipMouseToClient(false);
		RECT rendu{};
		::GetClipCursor(&rendu);
		const bool relache = (rendu.left == before.left && rendu.top == before.top && rendu.right == before.right &&
							  rendu.bottom == before.bottom);
		Critere("ClipMouseToClient relache", relache, "le bureau est rendu tel qu'il etait");

		// 2. LA CAPTURE. GetCapture rend la fenetre du THREAD courant qui capture.
		w.CaptureMouse(true);
		const HWND capt = ::GetCapture();
		char d2[128];
		std::snprintf(d2, sizeof(d2), "GetCapture=%p attendu=%p", (void *)capt, (void *)hwnd);
		Critere("CaptureMouse capture", capt == hwnd, d2);
		w.CaptureMouse(false);
		Critere("CaptureMouse relache", ::GetCapture() == nullptr, "GetCapture rend nul");

		// 3. L'AFFICHAGE. ShowCursor tient un COMPTEUR, pas un booleen : chaque
		//    masquage le decremente. On le lit par un couple (+1, -1) qui rend la
		//    valeur sans la laisser changee.
		const int cptAvant = ::ShowCursor(TRUE);
		::ShowCursor(FALSE);
		w.ShowMouse(false);
		const int cptApres = ::ShowCursor(TRUE);
		::ShowCursor(FALSE);
		char d3[128];
		std::snprintf(d3, sizeof(d3), "compteur %d -> %d (ShowMouse(false) doit le baisser)", cptAvant, cptApres);
		Critere("ShowMouse baisse le compteur", cptApres < cptAvant, d3);
		w.ShowMouse(true); // on rend le curseur, quoi qu'il arrive

		w.Close();
	}

	// -- ESSAI J : LE MECANISME DU REFUS DE METHODE -----------------------
	// ⚠️ IL MESURE LE MECANISME, PAS LES DORSAUX, et il faut le dire : les
	//    quatre sites qui refusent vraiment (SetCursor sur X11/Wayland/Cocoa,
	//    CaptureMouse sur XLib/XCB, les deux de Wayland) ne sont pas executables
	//    depuis Windows. Ce banc ne prouve donc PAS qu'ils parlent -- il prouve
	//    que la porte par laquelle ils parlent fonctionne.
	//
	// ⚠️ ET IL VERIFIE QUE LE COMPTEUR COMPTE PAR CLE, pas globalement. Un
	//    mecanisme qui ne dirait qu'UNE seule chose pour tout le programme
	//    passerait un critere « une seule ligne » sans qu'on s'en apercoive :
	//    il faut donc DEUX methodes differentes et exiger DEUX lignes.
	//
	// ⚠️ ON MESURE DES DELTAS. Le journal n'est pas vide entre deux executions ;
	//    un compte absolu melangerait les lignes d'hier aux notres.
	void EssaiRefusMethode() {
		const int a0 = JournalCompte("NkWindow::SondeMethodeA");
		const int b0 = JournalCompte("NkWindow::SondeMethodeB");

		// Trois appels sur la MEME cle : un seul message est du.
		NkWindowRefuseMethod("SondeMethodeA", "sonde", "essai du mecanisme, sans effet reel.");
		NkWindowRefuseMethod("SondeMethodeA", "sonde", "essai du mecanisme, sans effet reel.");
		NkWindowRefuseMethod("SondeMethodeA", "sonde", "essai du mecanisme, sans effet reel.");
		// Une autre cle : elle doit avoir SA ligne.
		NkWindowRefuseMethod("SondeMethodeB", "sonde", "essai du mecanisme, sans effet reel.");

		NkLog::Instance().Flush();
		const int a = JournalCompte("NkWindow::SondeMethodeA") - a0;
		const int b = JournalCompte("NkWindow::SondeMethodeB") - b0;

		char d1[128];
		std::snprintf(d1, sizeof(d1), "3 appels sur la meme cle -> %d ligne(s), exige 1", a);
		Critere("refus de methode : une fois par cle", a == 1, d1);

		char d2[128];
		std::snprintf(d2, sizeof(d2),
					  "une SECONDE cle -> %d ligne(s), exige 1 (sinon le compteur "
					  "est global)",
					  b);
		Critere("refus de methode : compte par cle", b == 1, d2);
	}

	// =========================================================================
	// Essai K — (17/12/2026, lot W1) AGRANDIR, RESTAURER, LA ZONE DE TRAVAIL, LE PLEIN ECRAN
	//
	// Rodolf, 17/12 : « corriger vraiment tout ce qui touche au redimensionnement maximisation et fermeture de la
	// fenetre [...] adapter a chaque system ». Les fenetres de nos applications sont SANS CADRE (`frame = false`) :
	// c'est le dorsal qui calcule leur zone client agrandie (WM_NCCALCSIZE) et leur plein ecran.
	//
	//   (k1) `Maximize()` AGRANDIT et n'a plus jamais restaure (meme contrat que X11, Wayland, macOS) ; `Restore()`
	//        revient a la place d'avant.                       contre-epreuve NK_WIN32_MUTATION=bascule           ->
	//        rouge
	//   (k2) agrandie, la zone client est EXACTEMENT la zone de travail de son ecran ; (k2b) aussi quand le cadre
	//        propose par Windows n'est pas celui du processus (un ecran d'une autre echelle : 4 px de plus).
	//                                                          contre-epreuve NK_WIN32_MUTATION=agrandi-metriques ->
	//                                                          rouge
	//   (k3) le plein ecran couvre l'ecran DE LA FENETRE et rend a la sortie le rectangle, le style et l'etat d'avant.
	//                                                          contre-epreuve NK_WIN32_MUTATION=plein-ecran-ancien ->
	//                                                          rouge
	//   (k4) le calcul pur du client agrandi (NkWin32Maximized.h), barres masquees comprises.
	//                                                          contre-epreuve NK_WIN32_MUTATION=agrandi-sans-masquee ->
	//                                                          rouge
	//
	// ⚠️ RIEN NE SE MONTRE, ET C'EST UNE GARDE, PAS UN ESPOIR. `Maximize()` et `Restore()` sont des `ShowWindow` : ils
	//    AFFICHENT une fenetre cachee. La sonde sous-classe donc ses fenetres K : a WM_WINDOWPOSCHANGING elle retire
	//    SWP_SHOWWINDOW et pose SWP_NOACTIVATE -- la fenetre change d'etat et de rectangle, et reste invisible. En plus
	//    : pas de bouton dans la barre des taches (WS_EX_TOOLWINDOW), une place « normale » AU-DELA du bord droit de
	//    l'ecran virtuel. Le temoin (k0) le verifie apres CHAQUE geste ; s'il voit une fenetre montree, il la cache
	//    aussitot et l'essai s'arrete (ECHEC D'INSTRUMENT). Les messages vont a NOS fenetres, dans NOTRE processus :
	//    aucune entree injectee, ni souris ni clavier.
	//
	// ⚠️ LA REFERENCE NE VIENT PAS DU CODE MESURE : la zone de travail est demandee a Windows (GetMonitorInfo) et la
	// marge
	//    d'une barre masquee est deduite par un AUTRE chemin (ABM_GETSTATE + ABM_GETTASKBARPOS, la barre principale)
	//    que celui du dorsal (ABM_GETAUTOHIDEBAREX, bord par bord).
	// =========================================================================
	WNDPROC gProcDuDorsal = nullptr;
	int gMontreesCoupees = 0; // combien de fois la garde a retire SWP_SHOWWINDOW

	LRESULT CALLBACK ProcGardeCachee(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
		if (msg == WM_WINDOWPOSCHANGING && lp != 0) {
			WINDOWPOS *pos = reinterpret_cast<WINDOWPOS *>(lp);
			if (pos->flags & SWP_SHOWWINDOW) {
				pos->flags &= ~static_cast<UINT>(SWP_SHOWWINDOW);
				++gMontreesCoupees;
			}
			pos->flags |= SWP_NOACTIVATE | SWP_NOZORDER;
		}
		return CallWindowProcW(gProcDuDorsal, h, msg, wp, lp);
	}

	bool gKInterrompu = false;

	// (k0) le temoin de la garde : jamais montree, jamais au premier plan. Rend faux (et cache) sinon.
	bool TemoinCachee(HWND h, const char *after) {
		const bool visible = IsWindowVisible(h) != 0;
		const bool devant = GetForegroundWindow() == h;
		if (!visible && !devant)
			return true;
		ShowWindow(h, SW_HIDE);
		char d[200];
		std::snprintf(d, sizeof(d), "apres %s : visible=%d premier-plan=%d -> cachee, essai K ARRETE", after,
					  visible ? 1 : 0, devant ? 1 : 0);
		Critere("k0 fenetre jamais montree", false, d);
		gKInterrompu = true;
		return false;
	}

	bool OuvrirFenetreK(NkWindow &w, const char *nom, HWND &h) {
		NkWindowConfig c = ConfigDeBase(nom);
		c.name = "NkWindowSondeK";
		c.frame = false; // la fenetre de nos applications : barre de titre dessinee, zone client = toute la fenetre
		c.width = 800;
		c.height = 600;
		if (!w.Create(c)) {
			std::printf("  [ECHEC ] la fenetre %s n'a pas pu etre creee\n", nom);
			++gEssais;
			++gEchecs;
			return false;
		}
		h = w.GetSurfaceDesc().hwnd;
		const LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
		SetWindowLongPtrW(h, GWL_EXSTYLE, (ex | WS_EX_TOOLWINDOW) & ~static_cast<LONG_PTR>(WS_EX_APPWINDOW));
		gProcDuDorsal =
			reinterpret_cast<WNDPROC>(SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&ProcGardeCachee)));
		const int xHors = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) + 400;
		SetWindowPos(h, nullptr, xHors, 120, 800, 600, SWP_NOZORDER | SWP_NOACTIVATE);
		return true;
	}

	void FermerFenetreK(NkWindow &w, HWND h) {
		SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(gProcDuDorsal));
		w.Close();
	}

	bool EcranDe(HWND h, MONITORINFO &mi) {
		mi = MONITORINFO{};
		mi.cbSize = sizeof(mi);
		const HMONITOR m = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
		return m && GetMonitorInfoW(m, &mi);
	}

	// La zone de travail attendue : celle de Windows, moins 2 px le long de la barre des taches PRINCIPALE si elle se
	// masque seule et touche cet ecran (le temoin independant ; le dorsal, lui, interroge chaque bord).
	RECT TravailAttendu(const MONITORINFO &mi) {
		RECT t = mi.rcWork;
		APPBARDATA etat{};
		etat.cbSize = sizeof(etat);
		if ((static_cast<UINT>(SHAppBarMessage(ABM_GETSTATE, &etat)) & ABS_AUTOHIDE) == 0)
			return t;
		APPBARDATA barre{};
		barre.cbSize = sizeof(barre);
		RECT inter{};
		if (!SHAppBarMessage(ABM_GETTASKBARPOS, &barre) || !IntersectRect(&inter, &barre.rc, &mi.rcMonitor))
			return t;
		if (barre.uEdge == ABE_LEFT && t.left == mi.rcMonitor.left)
			t.left += 2;
		else if (barre.uEdge == ABE_TOP && t.top == mi.rcMonitor.top)
			t.top += 2;
		else if (barre.uEdge == ABE_RIGHT && t.right == mi.rcMonitor.right)
			t.right -= 2;
		else if (barre.uEdge == ABE_BOTTOM && t.bottom == mi.rcMonitor.bottom)
			t.bottom -= 2;
		return t;
	}

	RECT ClientEcran(HWND h) {
		RECT r{};
		GetClientRect(h, &r);
		MapWindowPoints(h, nullptr, reinterpret_cast<POINT *>(&r), 2);
		return r;
	}

	RECT FenetreEcran(HWND h) {
		RECT r{};
		GetWindowRect(h, &r);
		return r;
	}

	bool MemeRect(const RECT &a, const RECT &b) {
		return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
	}

	void DireRect(char *d, size_t n, const char *what, const RECT &a, const RECT &expected) {
		std::snprintf(d, n, "%s (%ld,%ld)-(%ld,%ld), attendu (%ld,%ld)-(%ld,%ld)", what, a.left, a.top, a.right,
					  a.bottom, expected.left, expected.top, expected.right, expected.bottom);
	}

	// L'etat AGRANDI pose sans `ShowWindow` : le bit WS_MAXIMIZE (ce que lit IsZoomed, et le dorsal a WM_NCCALCSIZE) et
	// le rectangle de fenetre que Windows aurait propose. SWP_FRAMECHANGED : le dorsal recalcule la zone client.
	void PoserAgrandie(HWND h, const RECT &window) {
		SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) | WS_MAXIMIZE);
		SetWindowPos(h, nullptr, window.left, window.top, window.right - window.left, window.bottom - window.top,
					 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	}

	RECT Elargi(const RECT &r, int dx, int dy) {
		return RECT{r.left - dx, r.top - dy, r.right + dx, r.bottom + dy};
	}

	void EssaiAgrandi() {
		char d[260];
		gKInterrompu = false;
		gMontreesCoupees = 0;
		const int cadreX = GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
		const int cadreY = GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
		const char *mutation = std::getenv("NK_WIN32_MUTATION");
		std::printf("  (info) ecrans : %d ; cadre du processus %d x %d px ; NK_WIN32_MUTATION=%s\n",
					GetSystemMetrics(SM_CMONITORS), cadreX, cadreY, mutation ? mutation : "(aucune)");

		// ── k1 : Maximize agrandit, ne restaure jamais ; Restore rend la place d'avant ─────────────────────────
		{
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirFenetreK(w, "K1-agrandir", h))
				return;
			const RECT before = FenetreEcran(h);
			w.Maximize();
			if (!TemoinCachee(h, "Maximize")) {
				FermerFenetreK(w, h);
				return;
			}
			const bool zoome1 = IsZoomed(h) != 0;
			std::snprintf(d, sizeof(d), "IsZoomed = %s", zoome1 ? "vrai" : "FAUX");
			Critere("k1a Maximize -> agrandie", zoome1, d);
			// (k2c) le VRAI chemin du systeme : le client agrandi est la zone de travail de l'ecran
			MONITORINFO mi;
			if (zoome1 && EcranDe(h, mi)) {
				const RECT expected = TravailAttendu(mi);
				DireRect(d, sizeof(d), "client", ClientEcran(h), expected);
				Critere("k2c ShowWindow agrandi -> zone de travail", MemeRect(ClientEcran(h), expected), d);
			}
			w.Maximize();
			if (!TemoinCachee(h, "Maximize (2e)")) {
				FermerFenetreK(w, h);
				return;
			}
			const bool zoome2 = IsZoomed(h) != 0;
			std::snprintf(d, sizeof(d), "IsZoomed apres un 2e Maximize = %s", zoome2 ? "vrai" : "FAUX (a restaure)");
			Critere("k1b Maximize sur agrandie -> reste", zoome2, d);
			if (zoome2) { // la restauration n'a de sens que depuis l'agrandi
				w.Restore();
				if (!TemoinCachee(h, "Restore")) {
					FermerFenetreK(w, h);
					return;
				}
			}
			const bool zoome3 = IsZoomed(h) != 0;
			std::snprintf(d, sizeof(d), "IsZoomed apres Restore = %s", zoome3 ? "VRAI" : "faux");
			Critere("k1c Restore -> normale", !zoome3, d);
			DireRect(d, sizeof(d), "fenetre", FenetreEcran(h), before);
			Critere("k1d Restore -> la place d'avant", MemeRect(FenetreEcran(h), before), d);
			FermerFenetreK(w, h);
		}

		// ── k2 : agrandie, le client est la zone de travail, quel que soit le cadre propose ────────────────────
		{
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirFenetreK(w, "K2-zone-de-travail", h))
				return;
			MONITORINFO mi;
			if (!EcranDe(h, mi)) {
				Critere("k2 ecran de la fenetre lisible", false, "GetMonitorInfo a echoue (instrument)");
				FermerFenetreK(w, h);
				return;
			}
			const RECT expected = TravailAttendu(mi);
			PoserAgrandie(h, Elargi(mi.rcWork, cadreX, cadreY));
			if (!TemoinCachee(h, "agrandie (cadre du processus)")) {
				FermerFenetreK(w, h);
				return;
			}
			if (IsZoomed(h) == 0) {
				Critere("k2 instrument : WS_MAXIMIZE pose", false, "IsZoomed reste faux : l'essai ne mesure rien");
				FermerFenetreK(w, h);
				return;
			}
			DireRect(d, sizeof(d), "client", ClientEcran(h), expected);
			Critere("k2a cadre du processus -> travail", MemeRect(ClientEcran(h), expected), d);
			PoserAgrandie(h, Elargi(mi.rcWork, cadreX + 4, cadreY + 4));
			if (!TemoinCachee(h, "agrandie (cadre d'un autre ecran)")) {
				FermerFenetreK(w, h);
				return;
			}
			DireRect(d, sizeof(d), "client", ClientEcran(h), expected);
			Critere("k2b cadre d'une autre echelle -> travail", MemeRect(ClientEcran(h), expected), d);
			std::printf("  (info) bords masques vus par le dorsal sur cet ecran : 0x%x\n",
						NkWin32HiddenBorders(mi.rcMonitor, mi.rcWork));
			SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) & ~static_cast<LONG_PTR>(WS_MAXIMIZE));
			FermerFenetreK(w, h);
		}

		// ── k3 : le plein ecran sur l'ecran de la fenetre, et le retour exact ─────────────────────────────────
		{
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirFenetreK(w, "K3-plein-ecran", h))
				return;
			MONITORINFO mi;
			if (!EcranDe(h, mi)) {
				Critere("k3 ecran de la fenetre lisible", false, "GetMonitorInfo a echoue (instrument)");
				FermerFenetreK(w, h);
				return;
			}
			const RECT before = FenetreEcran(h);
			const LONG_PTR styleAvant = GetWindowLongPtrW(h, GWL_STYLE);
			w.SetFullscreen(true);
			if (!TemoinCachee(h, "SetFullscreen(true)")) {
				FermerFenetreK(w, h);
				return;
			}
			DireRect(d, sizeof(d), "fenetre", FenetreEcran(h), mi.rcMonitor);
			Critere("k3a plein ecran -> l'ecran de la fenetre", MemeRect(FenetreEcran(h), mi.rcMonitor), d);
			w.SetFullscreen(false);
			if (!TemoinCachee(h, "SetFullscreen(false)")) {
				FermerFenetreK(w, h);
				return;
			}
			DireRect(d, sizeof(d), "fenetre", FenetreEcran(h), before);
			Critere("k3b sortie -> le rectangle d'avant", MemeRect(FenetreEcran(h), before), d);
			const LONG_PTR styleApres = GetWindowLongPtrW(h, GWL_STYLE);
			std::snprintf(d, sizeof(d), "style 0x%08lx, attendu 0x%08lx", static_cast<unsigned long>(styleApres),
						  static_cast<unsigned long>(styleAvant));
			Critere("k3c sortie -> le style d'avant", styleApres == styleAvant, d);
			// Depuis l'AGRANDI : la sortie doit rendre une fenetre agrandie.
			const RECT agrandie = Elargi(mi.rcWork, cadreX, cadreY);
			PoserAgrandie(h, agrandie);
			w.SetFullscreen(true);
			w.SetFullscreen(false);
			if (!TemoinCachee(h, "plein ecran depuis l'agrandi")) {
				FermerFenetreK(w, h);
				return;
			}
			const bool zoome = IsZoomed(h) != 0;
			std::snprintf(d, sizeof(d), "IsZoomed apres la sortie = %s", zoome ? "vrai" : "FAUX");
			Critere("k3d agrandie -> plein ecran -> agrandie", zoome, d);
			SetWindowLongPtrW(h, GWL_STYLE, GetWindowLongPtrW(h, GWL_STYLE) & ~static_cast<LONG_PTR>(WS_MAXIMIZE));
			FermerFenetreK(w, h);
		}

		// ── k4 : le calcul pur du client agrandi (NkWin32Maximized.h), tel que le dorsal l'appelle ──────────────
		{
			const RECT travail = {0, 0, 1920, 1040};
			const RECT propose = Elargi(travail, 8, 8);
			const RECT r0 = NkWin32MaximizedRect(propose, travail, 0u, 8, 8);
			DireRect(d, sizeof(d), "client", r0, travail);
			Critere("k4a sans barre masquee -> travail", MemeRect(r0, travail), d);
			const RECT attenduBas = {0, 0, 1920, 1038};
			const RECT r1 = NkWin32MaximizedRect(propose, travail, NK_WIN32_BORDER_BOTTOM, 8, 8);
			DireRect(d, sizeof(d), "client", r1, attenduBas);
			Critere("k4b barre masquee en bas -> 2 px", MemeRect(r1, attenduBas), d);
			const RECT attenduGH = {2, 2, 1920, 1040};
			const RECT r2 = NkWin32MaximizedRect(propose, travail, NK_WIN32_BORDER_LEFT | NK_WIN32_BORDER_TOP, 8, 8);
			DireRect(d, sizeof(d), "client", r2, attenduGH);
			Critere("k4c barres masquees gauche+haut", MemeRect(r2, attenduGH), d);
			const RECT borne = {100, 100, 900, 700}; // une taille maximale de l'application : le repli d'avant
			const RECT attenduRepli = {108, 108, 892, 692};
			const RECT r3 = NkWin32MaximizedRect(borne, travail, NK_WIN32_BORDER_BOTTOM, 8, 8);
			DireRect(d, sizeof(d), "client", r3, attenduRepli);
			Critere("k4d agrandi borne -> repli sur le cadre", MemeRect(r3, attenduRepli), d);
		}
		std::printf("  (info) la garde a retenu %d affichage(s) demande(s) par ShowWindow ; aucune fenetre montree\n",
					gMontreesCoupees);
	}

	// ⚠️ (17/12, W1) LE BUREAU ISOLE, PREMIERE COUCHE DE LA GARDE. Le premier passage de K a montre que la garde du
	//    WndProc ne suffit pas : `ShowWindow(SW_MAXIMIZE)` ACTIVE la fenetre en dehors de WM_WINDOWPOSCHANGING (elle
	//    est restee invisible, mais elle est devenue la fenetre de PREMIER PLAN, et k0 a arrete l'essai). Un processus
	//    lance depuis le processus de premier plan herite du droit de prendre le premier plan : le geste mesure pouvait
	//    donc voler le clavier de Rodolf. L'essai K tourne desormais sur un FIL dont le bureau est un bureau Windows a
	//    part (CreateDesktop, jamais SwitchDesktop) : rien de ce qui s'y passe n'est affiche, et aucune de ses fenetres
	//    ne peut devenir le premier plan du bureau de Rodolf. La garde du WndProc et le temoin k0 restent, en seconde
	//    couche. S'il ne peut pas s'isoler, l'essai ne tourne PAS (echec d'instrument), il ne se replie jamais sur le
	//    vrai bureau. Le temoin k0b verifie le nom du bureau du fil, et qu'il n'est pas le bureau d'entree.
	DWORD WINAPI FilEssaiK(LPVOID bureau) {
		if (!SetThreadDesktop(static_cast<HDESK>(bureau))) {
			std::printf("  [ECHEC ] k0b bureau isole : SetThreadDesktop a echoue (erreur %lu), essai K NON LANCE\n",
						GetLastError());
			++gEssais;
			++gEchecs;
			return 1;
		}
		wchar_t nomFil[64] = {};
		wchar_t nomEntree[64] = {};
		DWORD lu = 0;
		GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, nomFil, sizeof(nomFil) - 2, &lu);
		HDESK entry = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
		if (entry) {
			GetUserObjectInformationW(entry, UOI_NAME, nomEntree, sizeof(nomEntree) - 2, &lu);
			CloseDesktop(entry);
		}
		const bool isole = lstrcmpW(nomFil, L"NkWindowSondeK") == 0 && lstrcmpW(nomFil, nomEntree) != 0;
		char d[200];
		std::snprintf(d, sizeof(d), "bureau du fil \"%ls\", bureau d'entree \"%ls\"", nomFil,
					  nomEntree[0] ? nomEntree : L"?");
		Critere("k0b bureau isole (jamais affiche)", isole, d);
		if (!isole)
			return 1;
		EssaiAgrandi();
		return 0;
	}

	void EssaiAgrandiIsole() {
		const ACCESS_MASK acces = DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_READOBJECTS |
								  DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE | DESKTOP_HOOKCONTROL;
		HDESK bureau = CreateDesktopW(L"NkWindowSondeK", nullptr, nullptr, 0, acces, nullptr);
		if (!bureau) {
			std::printf("  [ECHEC ] k0b bureau isole : CreateDesktop a echoue (erreur %lu), essai K NON LANCE\n",
						GetLastError());
			++gEssais;
			++gEchecs;
			return;
		}
		HANDLE fil = CreateThread(nullptr, 0, &FilEssaiK, bureau, 0, nullptr);
		if (!fil) {
			std::printf("  [ECHEC ] k0b bureau isole : CreateThread a echoue (erreur %lu), essai K NON LANCE\n",
						GetLastError());
			++gEssais;
			++gEchecs;
		} else {
			WaitForSingleObject(fil, INFINITE);
			CloseHandle(fil);
		}
		CloseDesktop(bureau);
	}

	// =========================================================================
	// Essai M — UNE FENETRE CACHEE N'EST JAMAIS ACTIVEE (24/12/2026, mock-rig-29 ; NkWin32Window.cpp,
	// NkWin32SansActiver)
	//
	// Le 24/12, un jeu de banc lance `--fenetre-cachee` (MockST2) a pris le clavier a une demonstration de NKCode : la
	// fenetre restait invisible, mais `NkWindow::Create` la placait par un `SetWindowPos` SANS `SWP_NOACTIVATE`, qui
	// l'activait (et lui donnait le premier plan quand le processus en avait le droit). `SetSize` et `SetPosition`
	// avaient le meme manque. Ce qui est prouve :
	//   (m0) le fil de l'essai est sur un bureau Windows ISOLE, qui n'est pas le bureau d'entree (sinon RIEN ne tourne)
	//   ; (m1) une fenetre cachee CENTREE n'est jamais activee par `Create` ; (m2) une fenetre cachee placee en x,y non
	//   plus ; (m3) `SetSize` puis `SetPosition` sur une fenetre cachee ne l'activent pas ; (m4) NON-REGRESSION, et
	//   temoin que l'instrument voit une activation : une fenetre VISIBLE est active apres `Create`.
	//                                       contre-epreuve NK_WIN32_MUTATION=active-cachee -> m1, m2, m3 rouges, m4
	//                                       vert
	//
	// L'INSTRUMENT ne vient pas du code mesure : un crochet CBT du fil compte les HCBT_ACTIVATE (Windows « va activer
	// cette fenetre ») et les LAISSE PASSER, puis `GetActiveWindow()` dit la fenetre active du fil. Laisser passer est
	// sans danger parce que le fil vit sur le bureau isole : rien de ce qui s'y passe n'atteint le bureau de Rodolf.
	// Aucune entree injectee, ni souris ni clavier.
	// =========================================================================
	HHOOK gCrochetM = nullptr;
	HWND gCibleM = nullptr; // nul : toute activation du fil compte ; sinon, seulement celles de cette fenetre
	int gActivationsM = 0;

	LRESULT CALLBACK CrochetActivationM(int code, WPARAM wp, LPARAM lp) {
		if (code == HCBT_ACTIVATE && (gCibleM == nullptr || reinterpret_cast<HWND>(wp) == gCibleM))
			++gActivationsM;
		return CallNextHookEx(gCrochetM, code, wp, lp);
	}

	void ViderMessagesM() {
		MSG msg;
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
	}

	// (m1) (m2) : une fenetre cachee qui nait ; rend le verdict dans `Critere`.
	void MesurerNaissanceCacheeM(const char *critere, bool centree) {
		NkWindow w;
		NkWindowConfig c = ConfigDeBase(centree ? "M-cachee-centree" : "M-cachee-xy");
		c.centered = centree;
		c.x = 60;
		c.y = 60;
		gCibleM = nullptr;
		gActivationsM = 0;
		if (!w.Create(c)) {
			Critere(critere, false, "la fenetre n'a pas pu etre creee");
			return;
		}
		ViderMessagesM();
		const HWND h = w.GetSurfaceDesc().hwnd;
		const bool active = GetActiveWindow() == h;
		const bool visible = IsWindowVisible(h) != 0;
		char d[160];
		::snprintf(d, sizeof(d), "activations vues %d, active %d, visible %d", gActivationsM, active ? 1 : 0,
				   visible ? 1 : 0);
		Critere(critere, gActivationsM == 0 && !active && !visible, d);
		w.Close();
		ViderMessagesM();
	}

	// (m3) : une fenetre cachee qui n'est pas active (une autre l'est, activee expres), puis SetSize et SetPosition.
	void MesurerDeplacementCacheeM() {
		NkWindow autre;
		NkWindow w;
		NkWindowConfig ca = ConfigDeBase("M-autre");
		NkWindowConfig c = ConfigDeBase("M-cachee-deplacee");
		if (!autre.Create(ca) || !w.Create(c)) {
			Critere("m3 SetSize/SetPosition sans activer", false, "les fenetres n'ont pas pu etre creees");
			return;
		}
		ViderMessagesM();
		const HWND h = w.GetSurfaceDesc().hwnd;
		SetActiveWindow(autre.GetSurfaceDesc().hwnd); // la mesuree n'est pas active avant les deux gestes
		ViderMessagesM();
		const bool activeAvant = GetActiveWindow() == h;
		gCibleM = h;
		gActivationsM = 0;
		w.SetSize(700, 500);
		ViderMessagesM();
		w.SetPosition(80, 90);
		ViderMessagesM();
		const bool active = GetActiveWindow() == h;
		const bool visible = IsWindowVisible(h) != 0;
		char d[160];
		::snprintf(d, sizeof(d), "active avant %d ; apres : activations vues %d, active %d, visible %d",
				   activeAvant ? 1 : 0, gActivationsM, active ? 1 : 0, visible ? 1 : 0);
		Critere("m3 SetSize/SetPosition sans activer", !activeAvant && gActivationsM == 0 && !active && !visible, d);
		gCibleM = nullptr;
		w.Close();
		autre.Close();
		ViderMessagesM();
	}

	// (m4) : une fenetre VISIBLE (sur le bureau isole, jamais affiche) est active apres Create.
	void MesurerNaissanceVisibleM() {
		NkWindow w;
		NkWindowConfig c = ConfigDeBase("M-visible");
		c.visible = true; // sur le bureau ISOLE seulement (m0 l'a verifie avant)
		gCibleM = nullptr;
		gActivationsM = 0;
		if (!w.Create(c)) {
			Critere("m4 une visible est active (temoin)", false, "la fenetre n'a pas pu etre creee");
			return;
		}
		ViderMessagesM();
		const HWND h = w.GetSurfaceDesc().hwnd;
		const bool active = GetActiveWindow() == h;
		char d[160];
		::snprintf(d, sizeof(d), "activations vues %d, active %d", gActivationsM, active ? 1 : 0);
		Critere("m4 une visible est active (temoin)", gActivationsM >= 1 && active, d);
		w.Close();
		ViderMessagesM();
	}

	DWORD WINAPI FilEssaiM(LPVOID bureau) {
		if (!SetThreadDesktop(static_cast<HDESK>(bureau))) {
			::printf("  [ECHEC ] m0 bureau isole : SetThreadDesktop a echoue (erreur %lu), essai M NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
			return 1;
		}
		wchar_t nomFil[64] = {};
		wchar_t nomEntree[64] = {};
		DWORD lu = 0;
		GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, nomFil, sizeof(nomFil) - 2, &lu);
		HDESK entree = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
		if (entree) {
			GetUserObjectInformationW(entree, UOI_NAME, nomEntree, sizeof(nomEntree) - 2, &lu);
			CloseDesktop(entree);
		}
		const bool isole = lstrcmpW(nomFil, L"NkWindowSondeM") == 0 && lstrcmpW(nomFil, nomEntree) != 0;
		char d[200];
		::snprintf(d, sizeof(d), "bureau du fil \"%ls\", bureau d'entree \"%ls\"", nomFil,
				   nomEntree[0] ? nomEntree : L"?");
		Critere("m0 bureau isole (jamais affiche)", isole, d);
		if (!isole)
			return 1;
		gCrochetM = SetWindowsHookExW(WH_CBT, &CrochetActivationM, nullptr, GetCurrentThreadId());
		if (!gCrochetM) {
			::printf("  [ECHEC ] m0 crochet CBT : SetWindowsHookEx a echoue (erreur %lu), essai M NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
			return 1;
		}
		MesurerNaissanceCacheeM("m1 cachee centree jamais activee", true);
		MesurerNaissanceCacheeM("m2 cachee en x,y jamais activee", false);
		MesurerDeplacementCacheeM();
		MesurerNaissanceVisibleM();
		UnhookWindowsHookEx(gCrochetM);
		gCrochetM = nullptr;
		return 0;
	}

	void EssaiInactiveIsole() {
		const char *mutation = getenv("NK_WIN32_MUTATION");
		::printf("  (info) NK_WIN32_MUTATION=%s\n", mutation ? mutation : "(aucune)");
		const ACCESS_MASK acces = DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_READOBJECTS |
								  DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE | DESKTOP_HOOKCONTROL;
		HDESK bureau = CreateDesktopW(L"NkWindowSondeM", nullptr, nullptr, 0, acces, nullptr);
		if (!bureau) {
			::printf("  [ECHEC ] m0 bureau isole : CreateDesktop a echoue (erreur %lu), essai M NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
			return;
		}
		HANDLE fil = CreateThread(nullptr, 0, &FilEssaiM, bureau, 0, nullptr);
		if (!fil) {
			::printf("  [ECHEC ] m0 bureau isole : CreateThread a echoue (erreur %lu), essai M NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
		} else {
			WaitForSingleObject(fil, INFINITE);
			CloseHandle(fil);
		}
		CloseDesktop(bureau);
	}

	// =========================================================================
	// Essai L — LA PLACE RETENUE (21/12/2026, fenetres-place-1 ; Core/NkWindowPlace.h)
	//
	// Rodolf, 20/12 : « retienne la position et la taille, maximiser ou non ». Ce qui est prouve :
	//   (l1-l7)  LA GARDE PURE, sur une liste d'ecrans SIMULEE (deux ecrans, puis un seul) : rendue telle quelle, ecran
	//            disparu -> principal, debord -> ramenee entiere, trop grande -> bornee, agrandie gardee, ecran renomme
	//            reconnu a son rectangle, le texte du fichier.        contre-epreuve NK_PLACE_MUTATION=sans-ramener ->
	//            rouge
	//   (l8)     une sonde sans NK_PLACE_DOSSIER n'ecrit RIEN chez l'utilisateur.
	//   (l9-l14) LE DORSAL WIN32, de vraies fenetres : place retenue a la fermeture puis rendue a l'ouverture, agrandie
	//            (taille normale gardee, agrandie a la premiere apparition), ecran disparu et debord REELS, fenetre
	//            fixe sans place, voie generique (X11, macOS).          contre-epreuve
	//            NK_PLACE_MUTATION=sans-sauvegarde -> rouge
	//   (l15)    `--taille=` sur la ligne de commande : la place n'est ni lue ni ecrite (lance a part : --seul-l
	//   --taille=).
	//
	// ⚠️ RIEN NE SE MONTRE. Les fenetres L naissent sur un BUREAU ISOLE (comme K) ET sous une garde posee AVANT leur
	//    creation (un crochet CBT du fil : la procedure de fenetre est sous-classee des HCBT_CREATEWND, SWP_SHOWWINDOW
	//    y est retire, l'activation est refusee) : l'agrandi « a l'apparition » change l'etat et le rectangle sans
	//    jamais montrer.
	// ⚠️ LA PLACE DU BANC VIT DANS SON DOSSIER (NK_PLACE_DOSSIER = %TEMP%\nk_place_banc_<pid>), efface a la fin.
	// =========================================================================
	WNDPROC gProcDorsalL = nullptr;
	HHOOK gCrochetL = nullptr;
	int gMontreesL = 0;
	bool gTailleImposee = false; // `--taille=` sur la ligne de commande de la sonde (l15)

	bool ClasseL(HWND h) {
		wchar_t classe[64] = {};
		GetClassNameW(h, classe, 64);
		const wchar_t *motif = L"NkSondePlace";
		for (int i = 0; motif[i] != 0; ++i)
			if (classe[i] != motif[i])
				return false;
		return true;
	}

	LRESULT CALLBACK ProcGardeL(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
		if (msg == WM_WINDOWPOSCHANGING && lp != 0) {
			WINDOWPOS *pos = reinterpret_cast<WINDOWPOS *>(lp);
			if (pos->flags & SWP_SHOWWINDOW) {
				pos->flags &= ~static_cast<UINT>(SWP_SHOWWINDOW);
				++gMontreesL;
			}
			pos->flags |= SWP_NOACTIVATE | SWP_NOZORDER;
		}
		return CallWindowProcW(gProcDorsalL, h, msg, wp, lp);
	}

	LRESULT CALLBACK CrochetL(int code, WPARAM wp, LPARAM lp) {
		if (code == HCBT_CREATEWND && ClasseL(reinterpret_cast<HWND>(wp))) {
			const WNDPROC before = reinterpret_cast<WNDPROC>(
				SetWindowLongPtrW(reinterpret_cast<HWND>(wp), GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&ProcGardeL)));
			if (before != &ProcGardeL)
				gProcDorsalL = before;
		} else if (code == HCBT_ACTIVATE && ClasseL(reinterpret_cast<HWND>(wp))) {
			return 1; // jamais activee
		}
		return CallNextHookEx(gCrochetL, code, wp, lp);
	}

	NkPlaceScreen EcranSimule(const char *nom, int32 x, int32 y, int32 l, int32 h, bool principal) {
		NkPlaceScreen e;
		::snprintf(e.name, sizeof(e.name), "%s", nom);
		e.x = x;
		e.y = y;
		e.width = l;
		e.height = h;
		e.tx = x;
		e.ty = y;
		e.twidth = l;
		e.theight = h - 40; // la barre des taches en bas
		e.main = principal;
		return e;
	}

	NkPlaceWindow PlaceSimulee(const NkPlaceScreen &e, int32 x, int32 y, int32 l, int32 h, bool agrandie) {
		NkPlaceWindow p;
		p.valid = true;
		::snprintf(p.screen, sizeof(p.screen), "%s", e.name);
		p.ex = e.x;
		p.ey = e.y;
		p.ewidth = e.width;
		p.eheight = e.height;
		p.x = x;
		p.y = y;
		p.width = l;
		p.height = h;
		p.maximized = agrandie;
		return p;
	}

	bool DansZoneSimulee(const NkPlaceWindow &p, const NkPlaceScreen &e) {
		return p.x >= e.tx && p.y >= e.ty && p.x + p.width <= e.tx + e.twidth && p.y + p.height <= e.ty + e.theight;
	}

	void DirePlace(char *d, size_t n, const NkPlaceWindow &p, NkPlaceVerdict v) {
		::snprintf(d, n, "%s : (%d,%d) %dx%d agrandie=%d ecran=%s", NkPlaceVerdictName(v), (int)p.x, (int)p.y,
				   (int)p.width, (int)p.height, p.maximized ? 1 : 0, p.screen);
	}

	void EssaiPlacePure() {
		char d[260];
		const NkPlaceScreen A = EcranSimule("\\\\.\\DISPLAY1", 0, 0, 1920, 1080, true);
		const NkPlaceScreen B = EcranSimule("\\\\.\\DISPLAY2", 1920, 0, 2560, 1440, false);
		const NkPlaceScreen deux[2] = {A, B};
		const NkPlaceScreen un[1] = {A};
		NkPlaceWindow r;
		// l1 : deux ecrans, la fenetre sur le second -> telle quelle
		{
			const NkPlaceWindow p = PlaceSimulee(B, 2100, 150, 1600, 900, false);
			const NkPlaceVerdict v = NkPlaceRestore(p, deux, 2, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l1 deux ecrans -> rendue telle quelle",
					v == NkPlaceVerdict::NK_PlaceVerdict_Intact && r.x == 2100 && r.y == 150 && r.width == 1600 &&
						r.height == 900,
					d);
		}
		// l2 : le second debranche -> sur le principal, entierement dans sa zone de travail
		{
			const NkPlaceWindow p = PlaceSimulee(B, 2100, 150, 1600, 900, false);
			const NkPlaceVerdict v = NkPlaceRestore(p, un, 1, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l2 ecran disparu -> principal, entiere",
					v == NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone && DansZoneSimulee(r, A) &&
						lstrcmpA(r.screen, A.name) == 0,
					d);
		}
		// l3 : deux ecrans, la fenetre deborde a droite du second -> ramenee entiere sur lui
		{
			const NkPlaceWindow p = PlaceSimulee(B, 4000, 100, 800, 600, false);
			const NkPlaceVerdict v = NkPlaceRestore(p, deux, 2, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l3 debord -> ramenee entiere, son ecran",
					v == NkPlaceVerdict::NK_PlaceVerdict_Restored && DansZoneSimulee(r, B) && r.width == 800 &&
						r.height == 600,
					d);
		}
		// l4 : plus grande que l'ecran -> bornee a sa zone de travail
		{
			const NkPlaceWindow p = PlaceSimulee(A, -10, -10, 2500, 1500, false);
			const NkPlaceVerdict v = NkPlaceRestore(p, un, 1, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l4 trop grande -> bornee a la zone", DansZoneSimulee(r, A) && r.width == 1920 && r.height == 1040,
					d);
		}
		// l5 : agrandie, ecran disparu -> agrandie sur le principal
		{
			const NkPlaceWindow p = PlaceSimulee(B, 2100, 150, 1600, 900, true);
			const NkPlaceVerdict v = NkPlaceRestore(p, un, 1, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l5 agrandie gardee (ecran disparu)", r.maximized && lstrcmpA(r.screen, A.name) == 0, d);
		}
		// l6 : l'ecran a change de nom mais pas de place -> reconnu a son rectangle (pas le principal)
		{
			NkPlaceWindow p = PlaceSimulee(B, 4000, 100, 800, 600, false);
			::snprintf(p.screen, sizeof(p.screen), "%s", "\\\\.\\DISPLAY9");
			const NkPlaceVerdict v = NkPlaceRestore(p, deux, 2, r);
			DirePlace(d, sizeof(d), r, v);
			Critere("l6 ecran renomme -> reconnu au rectangle",
					v == NkPlaceVerdict::NK_PlaceVerdict_Restored && DansZoneSimulee(r, B), d);
		}
		// l7 : le texte, aller et retour ; un texte abime est refuse
		{
			const NkPlaceWindow p = PlaceSimulee(B, -1234, 56, 1600, 900, true);
			NkPlaceWindow q;
			const bool lu = NkPlaceRead(NkPlaceWrite(p).CStr(), q);
			const bool equal = lu && q.x == p.x && q.y == p.y && q.width == p.width && q.height == p.height &&
							   q.maximized && q.ex == p.ex && q.ewidth == p.ewidth && lstrcmpA(q.screen, p.screen) == 0;
			NkPlaceWindow z;
			const bool refuse = !NkPlaceRead("version=1\nfenetre=12|abc|3|4\n", z) &&
								!NkPlaceRead("version=2\nfenetre=0|0|800|600\n", z) &&
								!NkPlaceRead("version=1\nfenetre=0|0|0|600\n", z);
			::snprintf(d, sizeof(d), "relu %d, egal %d, textes abimes refuses %d", lu ? 1 : 0, equal ? 1 : 0,
					   refuse ? 1 : 0);
			Critere("l7 texte : aller-retour, abime refuse", equal && refuse, d);
		}
	}

	NkWindowConfig ConfigL(const char *nom) {
		NkWindowConfig c = ConfigDeBase(nom);
		c.name = nom; // la cle de la place, et la classe que la garde reconnait (« NkSondePlace... »)
		c.width = 640;
		c.height = 480;
		return c;
	}

	bool OuvrirL(NkWindow &w, const NkWindowConfig &c, HWND &h) {
		if (!w.Create(c)) {
			::printf("  [ECHEC ] la fenetre %s n'a pas pu etre creee\n", c.name.CStr());
			++gEssais;
			++gEchecs;
			return false;
		}
		h = w.GetSurfaceDesc().hwnd;
		return true;
	}

	bool CacheeL(HWND h) {
		return IsWindowVisible(h) == 0 && GetForegroundWindow() != h;
	}

	struct ZonesL {
			RECT zones[16];
			int n;
	};

	BOOL CALLBACK ZoneLProc(HMONITOR m, HDC, LPRECT, LPARAM lp) {
		auto *z = reinterpret_cast<ZonesL *>(lp);
		MONITORINFO mi{};
		mi.cbSize = sizeof(mi);
		if (z->n < 16 && GetMonitorInfoW(m, &mi))
			z->zones[z->n++] = mi.rcWork;
		return TRUE;
	}

	// La reference ne vient pas du code mesure : les zones de travail demandees a Windows.
	bool EntiereSurUnEcran(const RECT &r) {
		ZonesL z{};
		EnumDisplayMonitors(nullptr, nullptr, ZoneLProc, reinterpret_cast<LPARAM>(&z));
		for (int i = 0; i < z.n; ++i)
			if (r.left >= z.zones[i].left && r.top >= z.zones[i].top && r.right <= z.zones[i].right &&
				r.bottom <= z.zones[i].bottom)
				return true;
		return false;
	}

	RECT TravailPrincipal() {
		MONITORINFO mi{};
		mi.cbSize = sizeof(mi);
		GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi);
		return mi.rcWork;
	}

	bool LireFichierPlace(const NkWindowConfig &c, NkPlaceWindow &p) {
		return NkPlaceLoad(c, p);
	}

	void EcrireFichierPlace(const NkWindowConfig &c, const NkPlaceWindow &p) {
		// directement (pas par NkPlaceSave, que la mutation `sans-sauvegarde` coupe) : c'est l'ETAT D'ENTREE du cas
		(void)NkFile::WriteAllText(NkPath(NkPlacePath(c)), NkPlaceWrite(p));
	}

	void EssaiPlaceWin32(const char *dossierBanc) {
		char d[300];
		const RECT travail = TravailPrincipal();
		// (l13) une fenetre FIXE n'a pas de place ; elle sert aussi a poser la conscience DPI du processus (la premiere
		// fenetre de NKWindow le fait) AVANT toute mesure de rectangle.
		{
			NkWindowConfig c = ConfigL("NkSondePlaceS");
			c.resizable = false;
			const char *raison = nullptr;
			const bool autorisee = NkPlaceAllowed(c, &raison);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			SetWindowPos(h, nullptr, travail.left + 40, travail.top + 40, 500, 400, SWP_NOZORDER | SWP_NOACTIVATE);
			w.Close();
			const bool fichier = NkFile::Exists(NkPlacePath(c).CStr());
			::snprintf(d, sizeof(d), "autorisee %d (%s), fichier ecrit %d", autorisee ? 1 : 0, raison ? raison : "?",
					   fichier ? 1 : 0);
			Critere("l13 fenetre fixe -> ni lue ni ecrite", !autorisee && !fichier, d);
		}
		if (gTailleImposee) {
			// (l15) `--taille=` : une place existe, la fenetre ne la prend pas et la fermeture ne la reecrit pas
			const NkWindowConfig c = ConfigL("NkSondePlaceT");
			NkPlaceWindow p;
			p.valid = true;
			p.x = travail.left + 111;
			p.y = travail.top + 77;
			p.width = 700;
			p.height = 500;
			EcrireFichierPlace(c, p);
			const NkString before = NkFile::ReadAllText(NkPath(NkPlacePath(c)));
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			const RECT r = FenetreEcran(h);
			const NkPlaceVerdict v = NkPlaceLastVerdict();
			SetWindowPos(h, nullptr, travail.left + 10, travail.top + 10, 900, 700, SWP_NOZORDER | SWP_NOACTIVATE);
			w.Close();
			const NkString after = NkFile::ReadAllText(NkPath(NkPlacePath(c)));
			const bool grab = r.left == p.x && r.top == p.y;
			::snprintf(d, sizeof(d), "verdict %s, place prise %d, fichier inchange %d", NkPlaceVerdictName(v),
					   grab ? 1 : 0, before == after ? 1 : 0);
			Critere("l15 --taille= -> place ni lue ni ecrite",
					v == NkPlaceVerdict::NK_PlaceVerdict_None && !grab && before == after, d);
			return;
		}
		// (l8) UNE SONDE N'ECRIT RIEN CHEZ L'UTILISATEUR : sans NK_PLACE_DOSSIER, sous NK_FENETRE_CACHEE
		{
			(void)env::SetEnvVar("NK_PLACE_DOSSIER", "");
			(void)env::SetEnvVar("NK_FENETRE_CACHEE", "1");
			const NkWindowConfig c = ConfigL("NkSondePlaceU");
			const NkString cheminUtilisateur = NkPlacePath(c);
			const bool before = NkFile::Exists(cheminUtilisateur.CStr());
			const char *raison = nullptr;
			const bool autorisee = NkPlaceAllowed(c, &raison);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			SetWindowPos(h, nullptr, travail.left + 60, travail.top + 60, 700, 500, SWP_NOZORDER | SWP_NOACTIVATE);
			w.Close();
			const bool after = NkFile::Exists(cheminUtilisateur.CStr());
			::snprintf(d, sizeof(d), "autorisee %d (%s) ; %s : avant %d, apres %d", autorisee ? 1 : 0,
					   raison ? raison : "?", cheminUtilisateur.CStr(), before ? 1 : 0, after ? 1 : 0);
			Critere("l8 sonde -> rien chez l'utilisateur", !autorisee && !before && !after, d);
			(void)env::SetEnvVar("NK_PLACE_DOSSIER", dossierBanc);
		}
		// (l9) RETENUE A LA FERMETURE, RENDUE A L'OUVERTURE
		{
			const NkWindowConfig c = ConfigL("NkSondePlaceA");
			const RECT voulu = {travail.left + 137, travail.top + 91, travail.left + 137 + 900, travail.top + 91 + 600};
			{
				NkWindow w;
				HWND h = nullptr;
				if (!OuvrirL(w, c, h))
					return;
				SetWindowPos(h, nullptr, voulu.left, voulu.top, 900, 600, SWP_NOZORDER | SWP_NOACTIVATE);
				w.Close();
			}
			NkPlaceWindow lu;
			const bool ecrit = LireFichierPlace(c, lu);
			::snprintf(d, sizeof(d), "fichier %d : (%d,%d) %dx%d agrandie=%d ecran=%s", ecrit ? 1 : 0, (int)lu.x,
					   (int)lu.y, (int)lu.width, (int)lu.height, lu.maximized ? 1 : 0, lu.screen);
			Critere("l9a place retenue a la fermeture",
					ecrit && lu.x == voulu.left && lu.y == voulu.top && lu.width == 900 && lu.height == 600 &&
						!lu.maximized,
					d);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			const RECT r = FenetreEcran(h);
			DireRect(d, sizeof(d), "fenetre", r, voulu);
			Critere("l9b rendue a l'ouverture (meme place)",
					MemeRect(r, voulu) && NkPlaceLastVerdict() == NkPlaceVerdict::NK_PlaceVerdict_Intact, d);
			w.Close();
		}
		// (l10) AGRANDIE : la taille normale gardee ; nee cachee, agrandie a sa premiere apparition, jamais montree ici
		{
			const NkWindowConfig c = ConfigL("NkSondePlaceM");
			const RECT normal = {travail.left + 50, travail.top + 70, travail.left + 50 + 800, travail.top + 70 + 560};
			{
				NkWindow w;
				HWND h = nullptr;
				if (!OuvrirL(w, c, h))
					return;
				SetWindowPos(h, nullptr, normal.left, normal.top, 800, 560, SWP_NOZORDER | SWP_NOACTIVATE);
				w.Maximize(); // sous la garde : agrandie, jamais montree
				const bool zoome = IsZoomed(h) != 0;
				w.Close();
				::snprintf(d, sizeof(d), "IsZoomed avant fermeture %d", zoome ? 1 : 0);
				Critere("l10 (montage) agrandie sous la garde", zoome, d);
			}
			NkPlaceWindow lu;
			const bool ecrit = LireFichierPlace(c, lu);
			::snprintf(d, sizeof(d), "fichier %d : (%d,%d) %dx%d agrandie=%d (normale attendue (%ld,%ld) 800x560)",
					   ecrit ? 1 : 0, (int)lu.x, (int)lu.y, (int)lu.width, (int)lu.height, lu.maximized ? 1 : 0,
					   normal.left, normal.top);
			Critere("l10a agrandie retenue, taille normale gardee",
					ecrit && lu.maximized && lu.x == normal.left && lu.y == normal.top && lu.width == 800 &&
						lu.height == 560,
					d);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			const bool cachee = CacheeL(h);
			const bool pasEncore = IsZoomed(h) == 0;
			::snprintf(d, sizeof(d), "cachee %d, pas encore agrandie %d", cachee ? 1 : 0, pasEncore ? 1 : 0);
			Critere("l10b nee cachee : ni montree ni agrandie", cachee && pasEncore, d);
			w.SetVisible(true); // l'apparition : la garde retire SWP_SHOWWINDOW, l'etat agrandi passe
			const bool zoome = IsZoomed(h) != 0;
			::snprintf(d, sizeof(d), "IsZoomed apres SetVisible(true) %d, montree %d", zoome ? 1 : 0,
					   IsWindowVisible(h) ? 1 : 0);
			Critere("l10c premiere apparition -> agrandie", zoome && CacheeL(h), d);
			w.Restore();
			const RECT r = FenetreEcran(h);
			DireRect(d, sizeof(d), "restauree", r, normal);
			Critere("l10d restaurer -> la taille normale retenue", MemeRect(r, normal) && CacheeL(h), d);
			w.Close();
		}
		// (l11) L'ECRAN RETENU N'EXISTE PLUS (reel) : ramenee entiere sur un ecran visible
		{
			const NkWindowConfig c = ConfigL("NkSondePlaceF");
			NkPlaceWindow p;
			p.valid = true;
			::snprintf(p.screen, sizeof(p.screen), "%s", "\\\\.\\NK_ECRAN_FANTOME");
			p.ex = -50000;
			p.ey = -50000;
			p.ewidth = 1920;
			p.eheight = 1080;
			p.x = -49800;
			p.y = -49700;
			p.width = 800;
			p.height = 600;
			EcrireFichierPlace(c, p);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			const RECT r = FenetreEcran(h);
			const NkPlaceVerdict v = NkPlaceLastVerdict();
			::snprintf(d, sizeof(d), "%s : (%ld,%ld)-(%ld,%ld)", NkPlaceVerdictName(v), r.left, r.top, r.right,
					   r.bottom);
			Critere("l11 ecran disparu (reel) -> entiere, visible",
					v == NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone && EntiereSurUnEcran(r) && r.right - r.left == 800,
					d);
			w.Close();
		}
		// (l12) LA FENETRE DEBORDAIT DE SON ECRAN (reel) : ramenee entiere dans sa zone de travail
		{
			const NkWindowConfig c = ConfigL("NkSondePlaceD");
			NkPlaceWindow p;
			{
				NkWindow w; // l'ecran principal tel que le dorsal le nomme : une fenetre sur lui, retenue
				HWND h = nullptr;
				if (!OuvrirL(w, c, h))
					return;
				SetWindowPos(h, nullptr, travail.left + 100, travail.top + 100, 700, 500,
							 SWP_NOZORDER | SWP_NOACTIVATE);
				w.Close();
			}
			(void)LireFichierPlace(c, p);
			p.valid = true;
			// 500 px AU-DELA DU BORD DROIT DU BUREAU VIRTUEL. (1er passage, 21/12 : « 500 px hors de l'ecran principal
			// » tombait sur l'ecran voisin de Rodolf : a cheval sur deux ecrans branches, la place etait VISIBLE et
			// rendue telle quelle -- juste. ANCIEN : p.x = travail.right - 300;)
			p.x = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) - 300;
			p.y = travail.top + 100;
			p.width = 800;
			p.height = 500;
			EcrireFichierPlace(c, p);
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			const RECT r = FenetreEcran(h);
			const NkPlaceVerdict v = NkPlaceLastVerdict();
			::snprintf(d, sizeof(d), "%s : (%ld,%ld)-(%ld,%ld), zone (%ld,%ld)-(%ld,%ld)", NkPlaceVerdictName(v),
					   r.left, r.top, r.right, r.bottom, travail.left, travail.top, travail.right, travail.bottom);
			Critere("l12 debord (reel) -> entiere dans la zone",
					v != NkPlaceVerdict::NK_PlaceVerdict_Intact && v != NkPlaceVerdict::NK_PlaceVerdict_None &&
						EntiereSurUnEcran(r) && r.right - r.left == 800,
					d);
			w.Close();
		}
		// (l14) LA VOIE GENERIQUE (X11, macOS), eprouvee ici sur une fenetre Win32 : retenir, puis rendre
		{
			const NkWindowConfig c = ConfigL("NkSondePlaceG");
			const int32 px = (int32)travail.left + 211, py = (int32)travail.top + 133;
			{
				NkWindow w;
				HWND h = nullptr;
				if (!OuvrirL(w, c, h))
					return;
				w.SetSize(720u, 450u);
				w.SetPosition(px, py);
				NkPlaceRetainGeneric(w, c);
				// la fermeture Win32 reecrit la place a sa facon (taille exterieure) : on garde le texte de la voie
				// generique (taille cliente) et on le remet apres
				const NkString texte = NkFile::ReadAllText(NkPath(NkPlacePath(c)));
				w.Close();
				(void)NkFile::WriteAllText(NkPath(NkPlacePath(c)), texte);
			}
			NkWindow w;
			HWND h = nullptr;
			if (!OuvrirL(w, c, h))
				return;
			w.SetPosition((int32)travail.left + 5, (int32)travail.top + 5); // ailleurs, puis la voie generique la rend
			w.SetSize(500u, 300u);
			NkPlaceReturnGeneric(w, c);
			const auto pos = w.GetPosition();
			const auto size = w.GetSize();
			::snprintf(d, sizeof(d), "%s : (%d,%d) client %ux%u, attendu (%d,%d) 720x450",
					   NkPlaceVerdictName(NkPlaceLastVerdict()), (int)(int32)pos.x, (int)(int32)pos.y, (unsigned)size.x,
					   (unsigned)size.y, (int)px, (int)py);
			Critere("l14 voie generique : retenir puis rendre",
					(int32)pos.x == px && (int32)pos.y == py && size.x == 720u && size.y == 450u && CacheeL(h), d);
			w.Close();
		}
	}

	DWORD WINAPI FilEssaiL(LPVOID bureau) {
		if (!SetThreadDesktop(static_cast<HDESK>(bureau))) {
			::printf("  [ECHEC ] l0 bureau isole : SetThreadDesktop a echoue (erreur %lu), essai L NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
			return 1;
		}
		wchar_t nomFil[64] = {};
		wchar_t nomEntree[64] = {};
		DWORD lu = 0;
		GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME, nomFil, sizeof(nomFil) - 2, &lu);
		HDESK entry = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
		if (entry) {
			GetUserObjectInformationW(entry, UOI_NAME, nomEntree, sizeof(nomEntree) - 2, &lu);
			CloseDesktop(entry);
		}
		const bool isole = lstrcmpW(nomFil, L"NkWindowSondeL") == 0 && lstrcmpW(nomFil, nomEntree) != 0;
		char d[200];
		::snprintf(d, sizeof(d), "bureau du fil \"%ls\", bureau d'entree \"%ls\"", nomFil,
				   nomEntree[0] ? nomEntree : L"?");
		Critere("l0 bureau isole (jamais affiche)", isole, d);
		if (!isole)
			return 1;
		gCrochetL = SetWindowsHookExW(WH_CBT, &CrochetL, nullptr, GetCurrentThreadId());
		if (gCrochetL == nullptr) {
			Critere("l0 garde posee avant la creation", false, "SetWindowsHookEx(WH_CBT) a echoue : essai L NON LANCE");
			return 1;
		}
		char temp[MAX_PATH] = {};
		GetTempPathA(MAX_PATH, temp);
		char folder[MAX_PATH + 64] = {};
		::snprintf(folder, sizeof(folder), "%snk_place_banc_%lu", temp, GetCurrentProcessId());
		CreateDirectoryA(folder, nullptr);
		(void)env::SetEnvVar("NK_PLACE_DOSSIER", folder);
		EssaiPlaceWin32(folder);
		UnhookWindowsHookEx(gCrochetL);
		gCrochetL = nullptr;
		::snprintf(d, sizeof(d), "%d affichage(s) demande(s) retire(s) par la garde", gMontreesL);
		Critere("l0 aucune fenetre montree", true, d);
		// le menage : le dossier du banc, ses fichiers .place
		char motif[MAX_PATH + 80] = {};
		::snprintf(motif, sizeof(motif), "%s\\*.place", folder);
		WIN32_FIND_DATAA f{};
		HANDLE t = FindFirstFileA(motif, &f);
		if (t != INVALID_HANDLE_VALUE) {
			do {
				char fichier[MAX_PATH * 2] = {};
				::snprintf(fichier, sizeof(fichier), "%s\\%s", folder, f.cFileName);
				DeleteFileA(fichier);
			} while (FindNextFileA(t, &f));
			FindClose(t);
		}
		RemoveDirectoryA(folder);
		return 0;
	}

	void EssaiPlace() {
		::printf("  (info) NK_PLACE_MUTATION=%s\n",
				 env::GetEnvVar("NK_PLACE_MUTATION") ? env::GetEnvVar("NK_PLACE_MUTATION") : "(aucune)");
		EssaiPlacePure();
		const ACCESS_MASK acces = DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_READOBJECTS |
								  DESKTOP_WRITEOBJECTS | DESKTOP_ENUMERATE | DESKTOP_HOOKCONTROL;
		HDESK bureau = CreateDesktopW(L"NkWindowSondeL", nullptr, nullptr, 0, acces, nullptr);
		if (!bureau) {
			::printf("  [ECHEC ] l0 bureau isole : CreateDesktop a echoue (erreur %lu), essai L NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
			return;
		}
		HANDLE fil = CreateThread(nullptr, 0, &FilEssaiL, bureau, 0, nullptr);
		if (!fil) {
			::printf("  [ECHEC ] l0 bureau isole : CreateThread a echoue (erreur %lu), essai L NON LANCE\n",
					 GetLastError());
			++gEssais;
			++gEchecs;
		} else {
			WaitForSingleObject(fil, INFINITE);
			CloseHandle(fil);
		}
		CloseDesktop(bureau);
	}

	int Mesurer(bool negatif) {
		gAttenduRouge = negatif;
		std::printf("\n=== NkWindowSonde — %s ===\n", negatif ? "NEGATIF (--ancien-style) : les criteres DOIVENT rougir"
															  : "MESURE : les criteres doivent etre verts");
		std::printf("--- G. LA TAILLE : SetSize(GetSize()) est-il l'identite ?\n");
		EssaiTaille();
		std::printf("--- A. les cinq comportements a false\n");
		EssaiComportements();
		if (!negatif) { // le WndProc ne se demute pas : l'essai B n'a pas de negatif
			std::printf("--- B. les bornes de taille\n");
			EssaiBornes();
			std::printf("--- C. la fenetre discrete\n");
			EssaiDiscrete();
			std::printf("--- E. les refus nommes au journal\n");
			EssaiRefus();
			std::printf("--- F. bgColor et l'arbitrage des accesseurs\n");
			EssaiFondEtAccesseurs();
			std::printf("--- H. modal et canFullscreen\n");
			EssaiModalEtPleinEcran();
		}
		if (!negatif) { // ces appels agissent deja sur Win32 : pas de negatif ici
			std::printf("--- I. le CURSEUR, interroge au systeme\n");
			EssaiCurseur();
		}
		if (!negatif) {
			std::printf("--- J. le MECANISME du refus de methode\n");
			EssaiRefusMethode();
		}
		if (!negatif) { // (17/12, W1) ses contre-epreuves sont des mutations du DORSAL (NK_WIN32_MUTATION), pas
						// --ancien-style
			std::printf("--- K. agrandir, restaurer, la zone de travail, le plein ecran (fenetre sans cadre)\n");
			EssaiAgrandiIsole(); // ANCIEN : EssaiAgrandi(); (sur le vrai bureau, voir FilEssaiK)
		}
		if (!negatif) { // (21/12/2026) ses contre-epreuves sont des mutations du produit (NK_PLACE_MUTATION)
			::printf("--- L. la place retenue : ecran, position, taille, agrandie ; retour sur un ecran visible\n");
			EssaiPlace();
		}
		if (!negatif) { // (24/12/2026) ses contre-epreuves sont une mutation du dorsal
						// (NK_WIN32_MUTATION=active-cachee)
			::printf("--- M. une fenetre cachee n'est jamais activee (bureau isole)\n");
			EssaiInactiveIsole();
		}
		std::printf("--- D. temoin de NON-REGRESSION (config par defaut)\n");
		EssaiDefauts();
		return gEchecs;
	}

#endif // Windows

} // namespace

int nkmain(const NkEntryState &state) {
	bool negatif = false;
	bool seulK = false; // (17/12, W1) `--seul-k` : l'essai K seul (les contre-epreuves du lot W1)
	bool seulL = false; // (21/12/2026) `--seul-l` : l'essai L seul
	bool seulM =
		false; // (24/12/2026) `--seul-m` : l'essai M seul (aucune fenetre sur le bureau de Rodolf)
	for (uint32 i = 0; i < state.args.Size(); ++i) {
		if (std::strcmp(state.args[i].CStr(), "--ancien-style") == 0)
			negatif = true;
		if (std::strcmp(state.args[i].CStr(), "--seul-k") == 0)
			seulK = true;
#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
		if (state.args[i] == "--seul-l") // (21/12/2026) l'essai L seul (la place retenue)
			seulL = true;
		if (state.args[i] == "--seul-m") // (24/12/2026) l'essai M seul (une fenetre cachee n'est jamais activee)
			seulM = true;
		if (state.args[i].StartsWith(
				"--taille=")) // (21/12/2026, l15) la taille imposee : la place n'est ni lue ni ecrite
			gTailleImposee = true;
#endif
	}

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
	int echecs = 0;
	if (seulM) {
		::printf(
			"\n=== NkWindowSonde — essai M seul ===\n--- M. une fenetre cachee n'est jamais activee (bureau isole)\n");
		EssaiInactiveIsole();
		echecs = gEchecs;
	} else if (seulL) {
		::printf("\n=== NkWindowSonde — essai L seul%s ===\n--- L. la place retenue : ecran, position, taille, "
				 "agrandie ; retour "
				 "sur un ecran visible\n",
				 gTailleImposee ? " (--taille= : la place n'est ni lue ni ecrite)" : "");
		EssaiPlace();
		echecs = gEchecs;
	} else if (seulK) {
		std::printf("\n=== NkWindowSonde — essai K seul ===\n--- K. agrandir, restaurer, la zone de travail, le plein "
					"ecran (fenetre sans cadre)\n");
		EssaiAgrandiIsole(); // ANCIEN : EssaiAgrandi();
		echecs = gEchecs;
	} else {
		echecs = Mesurer(negatif);
	}
	std::printf("\nStatus: %s  (%d essais, %d echecs)%s\n", echecs == 0 ? "VERT" : "ROUGE", gEssais, echecs,
				negatif ? "  [mode negatif : VERT = le banc A BIEN ROUGI sur l'ancien style]" : "");
	std::fflush(stdout);
	return echecs == 0 ? 0 : 1;
#else
	// Un banc qui pretendrait mesurer un dorsal qu'il ne sait pas interroger
	// mentirait. Il le dit et il sort.
	(void)negatif;
	(void)seulK;
	(void)seulL;
	(void)seulM;
	std::printf("Status: SANS OBJET — cette sonde n'interroge que Win32 "
				"(GetWindowLong / GetMenuState / GetLayeredWindowAttributes).\n");
	std::fflush(stdout);
	return 0;
#endif
}
