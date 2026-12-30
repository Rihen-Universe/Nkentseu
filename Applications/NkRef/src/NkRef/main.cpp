/**
 * @file main.cpp
 * @brief NkRef, Étape 1 : des IMAGES sur la planche.
 * @details GLUE fenêtre + boucle + entrées + rendu. Le modèle vit dans NkRefBoard.h
 *          (pur), la caméra dans NkRefView.h (pure) : c'est eux qu'on garde.
 *
 *          Ce que fait l'Étape 1 (et rien de plus) :
 *            - glisser-déposer des fichiers image → NkSprite posé au point de dépôt ;
 *            - Ctrl+V : colle l'image du presse-papiers (GetClipboardImage, chantier
 *              NKWindow de cette branche) sous le curseur ;
 *            - clic = sélection (Ctrl = ajouter), glisser = déplacer la sélection,
 *              glisser sur le vide = rectangle de sélection ;
 *            - poignées d'échelle aux coins (ancre = coin opposé, échelle UNIFORME),
 *              poignée de rotation au-dessus (Maj = crans de 15°) ;
 *            - X / Y = miroir, Suppr = supprimer, PgUp/PgDn ou Ctrl+molette = ordre Z ;
 *            - pan (clic milieu, Espace+glisser), zoom molette centré curseur, grille
 *              adaptative, Début = origine — l'Étape 0 inchangée.
 *
 *          Rendu en ESPACE ÉCRAN (la vue transforme elle-même, pas de SetView) : les
 *          sprites reçoivent position/échelle/rotation en pixels — un seul chemin de
 *          transformation, vérifiable au pixel sur les captures.
 *
 *          L'ordre du tableau d'items EST l'ordre de profondeur ; la glue tient un
 *          tableau de NkTexture* ALIGNÉ SUR LES INDEX — toute opération qui réordonne
 *          ou supprime applique le même mouvement aux deux (cf. NkRefBoard.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/NKWindow.h"
#include "NKWindow/NKMain.h"
#include "NKEvent/NkEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkDropEvent.h"
#include "NKLogger/NkLog.h"
#include "NKTime/NkTime.h"

#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCanvas/Core/NkContextDesc.h"
#include "NKCanvas/Core/NkGraphicsApi.h"
#include "NKCanvas/Renderer/Resources/NkTexture.h"
#include "NKCanvas/Renderer/Resources/NkSprite.h" // contient aussi NkText
#include "NKCanvas/Renderer/Resources/NkFont.h"

// Captures agent : dossier + numérotation + photographie de la fenêtre.
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/NKImage.h"
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#include <windows.h>
#endif

// Le panneau de propriétés escamotable : NKGui (immediate mode) + son pont
// canvas header-only. NKGui.h inclut NkX11Clean en tête (macros Xlib) — le
// laisser APRÈS les includes fenêtre/canvas, jamais avant un X11 « sale ».
#include "NKGui/NKGui.h"
#include "NKCanvas/UI/NkGuiCanvasBackend.h"
#include "NKMemory/NkUniquePtr.h"
#include "NKTime/NkClock.h"

#include "NKWindow/Core/NkDialogs.h" // Ouvrir/Enregistrer natifs
#include "NKCore/NkTraits.h"		 // NkMove (transferts d'octets sans copie)
#include "NKPlatform/NkEnv.h"	  // (20/11/2026) env::GetEnvVar : NK_AGENT_DEPOT, NK_FENETRE_CACHEE, NK_NKREF_MUTATION
#include "NKCore/Text/NkOutput.h" // (20/11/2026) NkPrintfOutput : la ligne du depot simule, sans libc

#include "NkRef/NkRefView.h"
#include "NkRef/NkRefBoard.h"
#include "NkRef/NkRefFile.h"

// (01/12/2026) Plus aucune bibliothèque standard dans NkRef : le dépôt de départ du projet de décembre d'AN 2
// impose « aucune bibliothèque standard, nulle part ». Les trois en-têtes d'avant, gardés pour mémoire :
//   #include <cstdio>  // snprintf, printf  -> NkSnprintf, NkPrintfOutput
//   #include <cstdlib> // getenv, atoi       -> env::GetEnvVar, NkRefEntier (plus bas)
//   #include <cstring> // strchr, strlen, memcpy -> NkRefTrouver, NkRefLongueur, memory::NkMemCopy
#include "NKCore/Text/NkSnprintf.h" // NkSnprintf (chemins, titre)
#include "NKMemory/NkUtils.h"		// memory::NkMemCopy

using namespace nkentseu;
using namespace nkentseu::renderer;

namespace {

	// ── PETITS OUTILS DE TEXTE, SANS LIBC (01/12/2026) ─────────────────────
	// Les crochets d'agent (NK_AGENT_*) lisent des listes « 12,30 » ou « 40:x:y ». Ces trois outils remplacent
	// strchr, strlen et atoi, avec le même comportement.
	const char *NkRefTrouver(const char *s, char c) {
		if (!s)
			return nullptr;
		for (; *s; ++s)
			if (*s == c)
				return s;
		return nullptr;
	}

	usize NkRefLongueur(const char *s) {
		usize n = 0;
		if (s)
			while (s[n])
				++n;
		return n;
	}

	// Comme atoi : espaces de tête sautés, un signe, puis les chiffres jusqu'au premier autre caractère.
	int32 NkRefEntier(const char *s) {
		if (!s)
			return 0;
		while (*s == ' ' || *s == '\t')
			++s;
		bool negatif = false;
		if (*s == '-' || *s == '+') {
			negatif = (*s == '-');
			++s;
		}
		int32 v = 0;
		while (*s >= '0' && *s <= '9') {
			v = v * 10 + (int32)(*s - '0');
			++s;
		}
		return negatif ? -v : v;
	}

	// Comme sscanf(s, "%d:%f:%f", ...) : lit au plus n nombres séparés par ':', et rend combien ont été lus. Un
	// nombre : un signe, des chiffres, une partie décimale après un point. On s'arrête au premier écart.
	int32 NkRefNombres(const char *s, float64 *out, int32 n) {
		int32 lus = 0;
		while (s && lus < n) {
			while (*s == ' ' || *s == '\t')
				++s;
			bool negatif = false;
			if (*s == '-' || *s == '+') {
				negatif = (*s == '-');
				++s;
			}
			float64 v = 0.0;
			bool chiffre = false;
			while (*s >= '0' && *s <= '9') {
				v = v * 10.0 + (float64)(*s - '0');
				++s;
				chiffre = true;
			}
			if (*s == '.') {
				++s;
				float64 echelle = 0.1;
				while (*s >= '0' && *s <= '9') {
					v += echelle * (float64)(*s - '0');
					echelle *= 0.1;
					++s;
					chiffre = true;
				}
			}
			if (!chiffre)
				break;
			out[lus++] = negatif ? -v : v;
			if (lus < n) {
				if (*s != ':')
					break;
				++s;
			}
		}
		return lus;
	}

	// ── CAPTURES ────────────────────────────────────────────────────────────
	// Premier chemin LIBRE captures/<prefixe>_NNN.png : numérotation simple,
	// sans horloge — l'ordre des fichiers EST l'ordre des prises (même
	// convention que le modeleur).
	bool NkNextCapturePath(const char *prefix, char *out, int32 cap) {
		NkDirectory::CreateRecursive("captures");
		for (int32 i = 1; i < 1000; ++i) {
			NkSnprintf(out, (usize)cap, "captures/%s_%03d.png", prefix, (int)i);
			if (!NkFile::Exists(out))
				return true;
		}
		return false;
	}

#if defined(NKENTSEU_PLATFORM_WINDOWS)
	// Photographie de TOUTE la fenêtre par l'OS (PrintWindow) : indépendante du
	// backend graphique — NkRenderWindow::Capture ne lit que DX11 et nous
	// tournons en OpenGL. Recopié du modeleur (le chemin qui a fait ses preuves).
	bool NkCaptureWholeWindow(NkWindow &win, const char *path) {
		const NkSurfaceDesc sd = win.GetSurfaceDesc();
		HWND hwnd = sd.hwnd;
		if (!hwnd)
			return false;
		RECT rc{};
		if (!GetWindowRect(hwnd, &rc))
			return false;
		const int32 w = rc.right - rc.left, h = rc.bottom - rc.top;
		if (w <= 0 || h <= 0)
			return false;
		HDC hdcWin = GetWindowDC(hwnd);
		HDC hdcMem = CreateCompatibleDC(hdcWin);
		BITMAPINFO bi{};
		bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bi.bmiHeader.biWidth = w;
		bi.bmiHeader.biHeight = -h; // négatif = origine en HAUT (ordre des lignes PNG)
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		void *bits = nullptr;
		HBITMAP hbmp = CreateDIBSection(hdcMem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
		bool ok = false;
		if (hbmp) {
			HGDIOBJ old = SelectObject(hdcMem, hbmp);
			ok = PrintWindow(hwnd, hdcMem, 2 /*PW_RENDERFULLCONTENT*/) != 0;
			if (!ok)
				ok = BitBlt(hdcMem, 0, 0, w, h, hdcWin, 0, 0, SRCCOPY | CAPTUREBLT) != 0;
			if (ok && bits) {
				NkImage img;
				ok = img.Create((uint32)w, (uint32)h, math::NkColor(0, 0, 0, 255), 4);
				if (ok) {
					const uint8 *src = (const uint8 *)bits;
					uint8 *dst = img.Pixels();
					for (int32 i = 0; i < w * h; ++i) { // BGRA -> RGBA, alpha opaque
						dst[i * 4 + 0] = src[i * 4 + 2];
						dst[i * 4 + 1] = src[i * 4 + 1];
						dst[i * 4 + 2] = src[i * 4 + 0];
						dst[i * 4 + 3] = 255;
					}
					ok = img.Save(path);
				}
			}
			SelectObject(hdcMem, old);
			DeleteObject(hbmp);
		}
		DeleteDC(hdcMem);
		ReleaseDC(hwnd, hdcWin);
		return ok;
	}
#else
	bool NkCaptureWholeWindow(NkWindow &, const char *) {
		NkPrintfOutput("[NkRef] capture : pas encore portee sur cette plateforme\n");
		return false;
	}
#endif

	// ── CROCHETS D'AGENT ────────────────────────────────────────────────────
	// Même doctrine que le modeleur : les crochets n'ARMENT que ce que
	// l'interface arme déjà — DROP/CLICK/MOVE appellent les MÊMES fonctions
	// que le glisser-déposer et la souris. Si personne ne les pose, rien ne
	// change.
	//   NK_AGENT_SHOT="n[,n...]"                  captures aux frames n…
	//   NK_AGENT_EXIT=n                           sortie propre à la frame >= n
	//   NK_AGENT_PAN="n:dx:dy"                    pan de (dx,dy) pixels
	//   NK_AGENT_ZOOM="n:facteur:px:py"           zoom au pixel (px,py)
	//   NK_AGENT_DROP="n:px:py:chemin[;...]"      dépose une image au pixel
	//   NK_AGENT_CLICK="n:px:py[;...]"            clic gauche de sélection
	//   NK_AGENT_MOVE="n:dx:dy"                   déplace la sélection (pixels)
	//   NK_AGENT_GRID="n:0|1"                     grille affichée (1) ou cachée (0)
	struct NkAgentHooks {
			static constexpr int32 kMax = 8;
			int32 shotFrames[kMax] = {};
			int32 shotCount = 0;
			int32 exitFrame = -1;
			int32 panFrame = -1;
			float32 panDx = 0.0f, panDy = 0.0f;
			int32 zoomFrame = -1;
			float32 zoomFactor = 1.0f, zoomPx = 0.0f, zoomPy = 0.0f;

			struct Drop {
					int32 frame = -1;
					float32 px = 0.0f, py = 0.0f;
					char path[260] = {};
			};

			Drop drops[kMax];
			int32 dropCount = 0;

			struct Click {
					int32 frame = -1;
					float32 px = 0.0f, py = 0.0f;
			};

			Click clicks[kMax];
			int32 clickCount = 0;

			int32 moveFrame = -1;
			float32 moveDx = 0.0f, moveDy = 0.0f;
			int32 packFrame = -1;  ///< NK_AGENT_PACK=n : Pack à la frame n
			int32 panelFrame = -1; ///< NK_AGENT_PANEL=n : ouvre le tiroir à la frame n
			int32 themeFrame = -1; ///< NK_AGENT_THEME="n:0|1" : bascule le thème (1=sombre)
			int32 gridFrame = -1;  ///< NK_AGENT_GRID="n:0|1" : grille (1=affichée)
			bool gridShow = true;
			bool themeDark = true;
			int32 menuFrame = -1; ///< NK_AGENT_MENU="n:px:py" : ouvre le menu clic droit
			float32 menuPx = 0.0f, menuPy = 0.0f;
			int32 settingsFrame = -1; ///< NK_AGENT_SETTINGS=n : ouvre Réglages
			int32 saveFrame = -1;	  ///< NK_AGENT_SAVEAS="n:chemin" : enregistre (même chemin que Ctrl+S)
			char savePath[260] = {};
			int32 openFrame = -1; ///< NK_AGENT_OPEN="n:chemin" : ouvre (même chemin que Ctrl+O)
			char openPath[260] = {};
			/// (20/11/2026) NK_AGENT_DEPOT="n:px:py:chemin" : un VRAI evenement de depot (NkDropFileEvent) pose a la
			/// frame n dans la file d'evenements de la fenetre, comme Windows la remplit : il passe par le MEME
			/// traitement que le glisser-deposer de la souris (NK_AGENT_DROP, lui, appelle addImageFromFile sans passer
			/// par l'evenement).
			int32 depotFrame = -1;
			int32 depotPx = 0, depotPy = 0;
			char depotPath[520] = {};

			/// Lit « n:px:py:chemin » sans libc ; le chemin garde ses « : » (D:\...).
			void LireDepot(const char *v) {
				int32 nombres[3] = {0, 0, 0};
				const char *p = v;
				for (int32 k = 0; k < 3; ++k) {
					bool neg = false;
					if (*p == '-') {
						neg = true;
						++p;
					}
					if (*p < '0' || *p > '9')
						return;
					int32 n = 0;
					for (; *p >= '0' && *p <= '9'; ++p)
						n = n * 10 + (*p - '0');
					nombres[k] = neg ? -n : n;
					if (*p != ':')
						return;
					++p;
				}
				usize n = 0;
				for (; p[n] && n + 1 < sizeof(depotPath); ++n)
					depotPath[n] = p[n];
				depotPath[n] = '\0';
				if (n == 0)
					return;
				depotFrame = nombres[0];
				depotPx = nombres[1];
				depotPy = nombres[2];
			}

			void Read() {
				if (const char *v = env::GetEnvVar("NK_AGENT_DEPOT"))
					LireDepot(v);
				if (const char *v = env::GetEnvVar("NK_AGENT_SHOT")) {
					const char *p = v;
					while (*p && shotCount < kMax) {
						shotFrames[shotCount++] = NkRefEntier(p);
						while (*p && *p != ',')
							++p;
						if (*p == ',')
							++p;
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_EXIT"))
					exitFrame = NkRefEntier(v);
				if (const char *v = env::GetEnvVar("NK_AGENT_PAN")) {
					float64 n[3] = {0, 0, 0};
					if (NkRefNombres(v, n, 3) == 3) {
						panFrame = (int32)n[0];
						panDx = (float32)n[1];
						panDy = (float32)n[2];
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_ZOOM")) {
					float64 n[4] = {0, 1, 0, 0};
					if (NkRefNombres(v, n, 4) == 4) {
						zoomFrame = (int32)n[0];
						zoomFactor = (float32)n[1];
						zoomPx = (float32)n[2];
						zoomPy = (float32)n[3];
					}
				}
				// Le CHEMIN peut contenir des ':' (D:\...) : on coupe NOUS-MÊMES
				// après le 3e deux-points, sscanf s'y tromperait.
				if (const char *v = env::GetEnvVar("NK_AGENT_DROP")) {
					const char *tok = v;
					while (tok && *tok && dropCount < kMax) {
						const char *end = NkRefTrouver(tok, ';');
						Drop &d = drops[dropCount];
						float64 nb[3] = {0, 0, 0};
						const char *c1 = NkRefTrouver(tok, ':');
						const char *c2 = c1 ? NkRefTrouver(c1 + 1, ':') : nullptr;
						const char *c3 = c2 ? NkRefTrouver(c2 + 1, ':') : nullptr;
						if (c3 && NkRefNombres(tok, nb, 3) == 3) {
							d.frame = (int32)nb[0];
							d.px = (float32)nb[1];
							d.py = (float32)nb[2];
							const char *p0 = c3 + 1;
							const usize len = end ? (usize)(end - p0) : NkRefLongueur(p0);
							const usize n = len < sizeof(d.path) - 1 ? len : sizeof(d.path) - 1;
							memory::NkMemCopy(d.path, p0, n);
							d.path[n] = '\0';
							++dropCount;
						}
						tok = end ? end + 1 : nullptr;
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_CLICK")) {
					const char *tok = v;
					while (tok && *tok && clickCount < kMax) {
						const char *end = NkRefTrouver(tok, ';');
						float64 nb[3] = {0, 0, 0};
						if (NkRefNombres(tok, nb, 3) == 3) {
							clicks[clickCount].frame = (int32)nb[0];
							clicks[clickCount].px = (float32)nb[1];
							clicks[clickCount].py = (float32)nb[2];
							++clickCount;
						}
						tok = end ? end + 1 : nullptr;
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_MOVE")) {
					float64 nb[3] = {0, 0, 0};
					if (NkRefNombres(v, nb, 3) == 3) {
						moveFrame = (int32)nb[0];
						moveDx = (float32)nb[1];
						moveDy = (float32)nb[2];
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_PACK"))
					packFrame = NkRefEntier(v);
				if (const char *v = env::GetEnvVar("NK_AGENT_PANEL"))
					panelFrame = NkRefEntier(v);
				if (const char *v = env::GetEnvVar("NK_AGENT_MENU")) {
					float64 nb[3] = {0, 0, 0};
					if (NkRefNombres(v, nb, 3) == 3) {
						menuFrame = (int32)nb[0];
						menuPx = (float32)nb[1];
						menuPy = (float32)nb[2];
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_SETTINGS"))
					settingsFrame = NkRefEntier(v);
				// "n:chemin" — split au PREMIER ':' seulement (D:\... en contient).
				if (const char *v = env::GetEnvVar("NK_AGENT_SAVEAS")) {
					const char *c = NkRefTrouver(v, ':');
					if (c && c[1]) {
						saveFrame = NkRefEntier(v);
						NkSnprintf(savePath, sizeof(savePath), "%s", c + 1);
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_OPEN")) {
					const char *c = NkRefTrouver(v, ':');
					if (c && c[1]) {
						openFrame = NkRefEntier(v);
						NkSnprintf(openPath, sizeof(openPath), "%s", c + 1);
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_THEME")) {
					float64 nb[2] = {0, 1};
					if (NkRefNombres(v, nb, 2) == 2) {
						themeFrame = (int32)nb[0];
						themeDark = nb[1] != 0.0;
					}
				}
				if (const char *v = env::GetEnvVar("NK_AGENT_GRID")) {
					float64 nb[2] = {0, 1};
					if (NkRefNombres(v, nb, 2) == 2) {
						gridFrame = (int32)nb[0];
						gridShow = nb[1] != 0.0;
					}
				}
			}
	};

	// Ce que la souris est en train de faire. Un seul mode à la fois : c'est
	// ce qui rend le canevas prévisible (pas de drag+zoom+rect simultanés).
	enum class NkMode { Idle, Pan, DragItems, ScaleCorner, Rotate, RectSelect, Draw };

	// ── Thèmes (demande Rihen : un sombre ET un clair) ──────────────────────
	// Toutes les couleurs de l'app (canevas, grille, en-tête, sélection) dans
	// UNE struct — deux presets. Le panneau NKGui a sa bascule au même moment.
	// L'orange #F79A28 et le pétrole #0A555F de la charte tiennent les deux rôles.
	struct NkRefColors {
			NkColor2D clear, gridMinor, gridMajor, axis;
			NkColor2D barBg, barLine, barText, barGlyph, barHover, barClose;
			NkColor2D tabBg, tabGlyph;
			NkColor2D selected, active, rectFill, rectRim;
	};

	// Sombre = palette « GitHub Dark Pro » (demande Rihen) : fond #0d1117,
	// surfaces #161b22/#21262d, bordures #30363d, texte #e6edf3, accent #58a6ff.
	// L'orange charte Rihen ne garde que deux rôles : la pastille de marque et
	// les poignées de l'item ACTIF.
	NkRefColors MakeDarkColors() {
		NkRefColors c;
		c.clear = {13, 17, 23, 255}; // #0d1117
		c.gridMinor = {240, 246, 252, 10};
		c.gridMajor = {240, 246, 252, 24};
		c.axis = {247, 154, 40, 80};
		c.barBg = {22, 27, 34, 242};	   // #161b22
		c.barLine = {48, 54, 61, 255};	   // #30363d
		c.barText = {230, 237, 243, 255};  // #e6edf3
		c.barGlyph = {201, 209, 217, 255}; // #c9d1d9
		c.barHover = {48, 54, 61, 200};
		c.barClose = {218, 54, 51, 235};  // #da3633
		c.tabBg = {33, 38, 45, 240};	  // #21262d
		c.tabGlyph = {88, 166, 255, 255}; // #58a6ff
		c.selected = {88, 166, 255, 255}; // sélection bleue GitHub
		c.active = {247, 154, 40, 255};	  // actif = orange Rihen
		c.rectFill = {88, 166, 255, 24};
		c.rectRim = {88, 166, 255, 160};
		return c;
	}

	NkRefColors MakeLightColors() {
		NkRefColors c;
		c.clear = {236, 238, 240, 255};
		c.gridMinor = {0, 0, 0, 12};
		c.gridMajor = {0, 0, 0, 30};
		c.axis = {235, 130, 12, 110};
		c.barBg = {246, 247, 249, 242};
		c.barLine = {0, 0, 0, 30};
		c.barText = {32, 38, 44, 255};
		c.barGlyph = {40, 48, 56, 255};
		c.barHover = {0, 0, 0, 20};
		c.barClose = {210, 55, 50, 235};
		c.tabBg = {10, 85, 95, 235}; // le pétrole reste lisible sur clair
		c.tabGlyph = {240, 244, 247, 255};
		c.selected = {12, 105, 118, 255};
		c.active = {225, 122, 8, 255};
		c.rectFill = {12, 105, 118, 26};
		c.rectRim = {12, 105, 118, 170};
		return c;
	}

	// Le thème NKGui assorti (le panneau doit suivre le canevas).
	void ApplyGuiTheme(nkgui::NkGuiContext &gui, bool dark) {
		if (dark) {
			// GitHub Dark Pro, fidèle : surfaces #161b22/#21262d, accent #58a6ff.
			gui.theme.bgPrimary = {13, 17, 23, 255};
			gui.theme.panel = {22, 27, 34, 248};
			gui.theme.header = {33, 38, 45, 255};
			gui.theme.button = {33, 38, 45, 255};
			gui.theme.buttonHover = {48, 54, 61, 255};
			gui.theme.buttonActive = {31, 111, 235, 255}; // #1f6feb (pressed)
			gui.theme.border = {48, 54, 61, 255};
			gui.theme.text = {230, 237, 243, 255};
			gui.theme.textDisabled = {139, 148, 158, 255}; // #8b949e
			gui.theme.selection = {31, 111, 235, 180};
			gui.theme.accent = {88, 166, 255, 255}; // #58a6ff
			gui.theme.track = {1, 4, 9, 255};		// #010409
		} else {
			gui.theme.bgPrimary = {240, 242, 244, 255};
			gui.theme.panel = {248, 249, 251, 248};
			gui.theme.header = {205, 226, 230, 255}; // pétrole pâle
			gui.theme.button = {222, 226, 230, 255};
			gui.theme.buttonHover = {186, 214, 219, 255};
			gui.theme.buttonActive = {247, 154, 40, 255};
			gui.theme.border = {150, 168, 172, 220};
			gui.theme.text = {28, 33, 38, 255};
			gui.theme.textDisabled = {130, 138, 144, 255};
			gui.theme.selection = {166, 205, 211, 235};
			gui.theme.accent = {225, 122, 8, 255};
			gui.theme.track = {214, 218, 222, 255};
		}
		gui.theme.rounding = 6.0f;
	}

} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	NkAppData d{};
	d.appName = "NkRef";
	d.appVersion = "0.3.1";
	return d;
})());

int nkmain(const NkEntryState &state) {
	(void)state;

	NkWindowConfig cfg;
	cfg.title = "NkRef";
	cfg.width = 1280;
	cfg.height = 800;
	cfg.centered = true;
	cfg.resizable = true;
	cfg.dropEnabled = true; // glisser-déposer OLE complet (Enter/Leave/File)
	// SANS BORDURE, comme PureRef : le canevas jusqu'au pixel. NKWindow garde
	// les styles snap/min/max sous le capot (WM_NCCALCSIZE) ; notre en-tête
	// escamotable et les bords de redimensionnement font le reste.
	cfg.frame = false;
	// (20/11/2026) NK_FENETRE_CACHEE=1 (les bancs, comme NKCode et NKCraft) : la fenetre existe, la boucle tourne, mais
	// rien ne surgit a l'ecran. Sans la variable, rien ne change.
	if (const char *fc = env::GetEnvVar("NK_FENETRE_CACHEE"))
		if (fc[0] && fc[0] != '0')
			cfg.visible = false;
	NkWindow window(cfg);
	if (!window.IsOpen()) {
		logger.Error("[NkRef] creation fenetre echouee");
		return -1;
	}

	NkContextDesc desc;
	desc.api = NkGraphicsApi::NK_GraphicsApi_OpenGL; // seul backend Renderer2D validé à ce jour
	NkRenderWindow target(window, desc);
	if (!target.IsValid()) {
		logger.Error("[NkRef] cible de rendu invalide");
		return -2;
	}

	// Police de l'en-tête custom (la fenêtre n'a plus de barre de titre OS —
	// zoom, compte d'images et avis d'échec se lisent ICI). NkFont existe dans
	// deux namespaces → on qualifie (piège documenté par ConquerorProto).
	renderer::NkFont uiFont;
	// Police EMBARQUÉE (config optimale du module NKFont — netteté demandée par
	// Rihen), repli fichier si les données embarquées manquent du build.
	bool hasFont = uiFont.LoadEmbedded(*target.GetRenderer(), NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans);
	if (!hasFont)
		hasFont = uiFont.LoadFromFile(*target.GetRenderer(), "Resources/Fonts/Karla-Regular.ttf");
	NkPrintfOutput("[NkRef] police en-tete : %s\n", hasFont ? "chargee" : "INTROUVABLE (lancer depuis la racine)");

	nkref::NkRefView view;
	nkref::NkRefBoard board;
	// Textures GPU, INDEX ALIGNÉ sur board.items (cf. en-tête du fichier).
	NkVector<NkTexture *> textures;
	// Les OCTETS SOURCE de chaque image (fichier d'origine intact, ou PNG
	// encodé pour un collage) — même index que board.items/textures. C'est ce
	// que le .nkref embarque : l'affichage peut être réduit, les données non.
	NkVector<NkVector<uint8>> sources;
	auto &alloc = memory::NkGetDefaultAllocator();

	// ── La planche en tant que FICHIER ──────────────────────────────────────
	NkString boardPath;		 // vide = « sans titre »
	bool boardDirty = false; // l'étoile du titre (indicateur non-enregistré)
	NkVector<NkString> recents;

	// ── NKGui : le panneau de propriétés escamotable ────────────────────────
	// Contexte sur le TAS (piège ConquerorLab : un contexte GUI complet sur la
	// pile = débordement muet au démarrage). Le NkGuiFont doit SURVIVRE à la
	// boucle : ctx.font est un pointeur non possédé.
	auto guiCtxPtr = memory::NkMakeUnique<nkgui::NkGuiContext>();
	nkgui::NkGuiContext &gui = *guiCtxPtr;
	gui.Init((int32)cfg.width, (int32)cfg.height);
	// Charte Rihen (pétrole/orange) déclinée en SOMBRE (défaut) et CLAIR —
	// bascule dans le panneau (demande Rihen).
	bool darkTheme = true;
	bool showGrid = true; // grille (et axes) du canevas — persistée dans le .nkref
	NkRefColors th = MakeDarkColors();
	ApplyGuiTheme(gui, darkTheme);
	nkgui::SetCurrentContext(&gui);
	renderer::NkGuiCanvasBackend guiBackend;
	const bool hasGui = guiBackend.Init(target.GetRenderer());
	auto guiFontPtr = memory::NkMakeUnique<nkgui::NkGuiFont>();
	// EMBARQUÉE d'abord : le binaire empaqueté pour les testeurs doit être
	// autonome (aucun dossier Resources requis) ; le fichier n'est qu'un repli.
	bool hasGuiFont = guiFontPtr->LoadEmbedded(NkEmbeddedFontId::NK_EmbeddedFontId_Droid_Sans, 17.0f);
	if (!hasGuiFont)
		hasGuiFont = guiFontPtr->LoadFromFile("Resources/Fonts/Karla-Regular.ttf", 17.0f);
	if (hasGui && hasGuiFont && guiFontPtr->Valid()) {
		gui.font = guiFontPtr.Get();
		guiBackend.UploadFontGray8(guiFontPtr->TexId(), guiFontPtr->pixels, guiFontPtr->atlasW, guiFontPtr->atlasH);
	}
	bool panelOpen = false;				// le tiroir ne gâche l'espace QUE s'il est ouvert
	constexpr float32 kPanelW = 340.0f; // largeur du tiroir (les sliders NKGui ont un label à droite)
	// Le conflit « glisser le vide » (question de Rihen) tranché par un RÉGLAGE :
	// coché (défaut, geste PureRef) = déplacer la FENÊTRE, et le rectangle passe
	// par Ctrl+glisser ; décoché = glisser trace le rectangle directement.
	bool dragEmptyMovesWindow = true;
	// Le crayon : n'importe quelle marque colorée sur la planche (demande
	// Rihen). Épaisseur choisie en PIXELS, convertie en monde à la pose du
	// trait : le trait zoome ensuite avec la planche, comme une image.
	bool penMode = false;
	uint8 penR = 247, penG = 154, penB = 40; // orange Rihen par défaut
	float32 penWidthPx = 4.0f;
	// Menu clic droit + fenêtre Réglages — la STRUCTURE PureRef (menu du
	// canevas, Réglages à onglets Préférences/Couleurs/Raccourcis) avec NOS
	// propriétés dedans (demande Rihen, captures des Settings PureRef en
	// référence). Règle maison : n'afficher QUE ce qui fonctionne réellement.
	bool ctxMenuOpen = false;
	math::NkVec2f ctxMenuPix{0.0f, 0.0f};
	int32 ctxSub = 0; // 0 aucun, 1 Fenêtre, 3 Image
	bool settingsOpen = false;
	int32 settingsTab = 0;	   // 0 Préférences, 1 Couleurs, 2 Raccourcis
	bool autoDownscale = true; // préférence réelle : plafond d'import 4096 px
	// Largeurs relevees apres le test d'usage du 14/09 : "Nouvelle planche
	// (Ctrl+K)" debordait du menu, et le tiroir coupait "Opacite fen..." et
	// "Epaisseur (p...".
	constexpr float32 kMenuW = 228.0f, kMenuH = 620.0f, kSubW = 210.0f, kSubH = 250.0f;
	NkClock clock;

	NkAgentHooks agent;
	agent.Read();
	int32 agentFrame = 0;

	auto &events = NkEvents();
	math::NkVec2u lastSize = target.GetSize();

	NkMode mode = NkMode::Idle;
	math::NkVec2f mousePix{640.0f, 400.0f}; // dernière position curseur (client)
	math::NkVec2f rectStartPix{0.0f, 0.0f}; // départ du rectangle de sélection
	bool rectAdditive = false;
	int32 grabCorner = -1;				 // coin d'échelle saisi (0..3)
	math::NkVec2f grabAnchorWorld{0, 0}; // coin OPPOSÉ (ancre d'échelle)
	math::NkVec2f grabCenterWorld{0, 0}; // centre de l'item à la prise
	float32 grabScale = 1.0f;			 // échelle à la prise
	float32 grabDist = 1.0f;			 // distance ancre→souris à la prise
	float32 grabRotDeg = 0.0f;			 // rotation à la prise
	float32 grabAngleDeg = 0.0f;		 // angle centre→souris à la prise
	bool homeWasDown = false;
	int32 titleCooldown = 0;
	// Ce que le titre AFFICHE deja : sans ces deux temoins il gardait jusqu'a
	// quinze images de retard, et un testeur a lu « 0 image » dans le titre
	// pendant que le panneau disait « 1 image », juste apres un collage.
	// Un avis passager, pour les actions qui n'ont VISIBLEMENT rien fait :
	// sans lui, `Pack` sur une seule image ne bouge rien et laisse croire que
	// le clic s'est perdu.
	char avisTexte[64] = "";
	int32 avisTicks = 0;
	int32 dernierTitreImages = -1;
	bool dernierTitreDirty = false;
	// Échecs de chargement VISIBLES : sans console, un fichier illisible était
	// un échec muet (retour Rihen : « 8 déposés, 6 pris en compte » — les deux
	// autres étaient des formats non décodés). Compté, affiché dans le titre.
	int32 loadFailCount = 0;
	int32 loadFailTicks = 0;
	// La CAUSE du dernier échec, en clair. « format ? » était le seul mot
	// affiché, y compris quand le fichier avait été déplacé.
	char loadFailWhy[32] = "";
	char windowTitle[192] = "NkRef"; // partagé : SetTitle (barre des tâches) + en-tête custom
	bool running = true;
	// Fermer ne detruit plus le travail en silence : un testeur a perdu sa
	// planche le 14/09, la fenetre s'etant fermee sans rien demander alors que
	// le titre portait l'etoile du « non enregistre ».
	bool demandeFermeture = false;

	// ── Les ACTIONS, partagées entre la souris et les crochets d'agent ──────
	// (un seul chemin : le crochet appelle exactement ce que l'événement appelle)

	// Charge une image et la pose centrée sur `world`. Retourne l'index (-1 si échec).
	auto addImageFromFile = [&](const char *path, const math::NkVec2f &world) -> int32 {
		// Les OCTETS D'ABORD : c'est eux que le .nkref embarquera, intacts —
		// le décodage et la réduction d'affichage n'y touchent pas.
		NkVector<nk_uint8> srcBytes = NkFile::ReadAllBytes(path);
		NkImage img;
		if (srcBytes.Empty() || !img.LoadFromMemory(srcBytes.Data(), (usize)srcBytes.Size())) {
			logger.Warn("[NkRef] image illisible : %s", path);
			NkSnprintf(loadFailWhy, sizeof(loadFailWhy), "image illisible");
			++loadFailCount;
			loadFailTicks = 400; // ~4 s d'affichage dans le titre
			return -1;
		}
		// PLAFOND D'IMPORT : une photo smartphone (24-48 Mpx) en texture brute
		// pèse 100-200 Mo de VRAM — quelques-unes suffisent à mettre le GPU à
		// genoux (machine qui s'éteint sous pic GPU : contrainte documentée du
		// dépôt ; crash rapporté par Rihen au-delà de 6 images). PureRef fait
		// pareil (« Auto downscale large images » — préférence débrayable dans
		// Réglages, comme chez eux). RIEN n'est perdu : l'Étape 2 embarquera
		// les OCTETS SOURCE dans le .nkref, pas la texture.
		constexpr int32 kMaxSide = 4096;
		// NkImage::Resize rend une image PAR VALEUR, pas un pointeur : il n'y a
		// donc rien a liberer a la main, et NkImage n'a pas de Free(). Ce code
		// tenait un NkImage* et appelait resized->Free() ; il ne compilait plus, et
		// NkRef avec lui. Repare le 2026-09-05.
		NkImage resized;
		bool aReduit = false;
		if (autoDownscale && (img.Width() > kMaxSide || img.Height() > kMaxSide)) {
			const int32 big = img.Width() > img.Height() ? img.Width() : img.Height();
			const float32 s = (float32)kMaxSide / (float32)big;
			// Resize RETOURNE une NOUVELLE image (il ne modifie pas l'objet —
			// piège documenté par le modeleur).
			resized = img.Resize((int32)((float32)img.Width() * s), (int32)((float32)img.Height() * s),
								 NkResizeFilter::NK_ResizeFilter_Bicubic);
			aReduit = resized.IsValid();
			if (aReduit)
				logger.Info("[NkRef] image reduite %dx%d -> %dx%d : %s", img.Width(), img.Height(), resized.Width(),
							resized.Height(), path);
		}
		const NkImage &srcImg = aReduit ? resized : img;
		NkTexture *tex = alloc.New<NkTexture>();
		const bool okTex = tex && tex->LoadFromImage(*target.GetRenderer(), srcImg);
		const uint32 w = (uint32)srcImg.Width(), h = (uint32)srcImg.Height();
		if (!okTex) {
			logger.Warn("[NkRef] upload GPU echoue : %s", path);
			NkSnprintf(loadFailWhy, sizeof(loadFailWhy), "envoi GPU");
			if (tex)
				alloc.Delete(tex);
			++loadFailCount;
			loadFailTicks = 400;
			return -1;
		}
		board.AddItem(world, w, h, NkString(path));
		textures.PushBack(tex);
		sources.PushBack(traits::NkMove(srcBytes));
		boardDirty = true;
		logger.Info("[NkRef] image posee : %s (%ux%u)", path, w, h);
		return (int32)board.items.Size() - 1;
	};

	// Colle l'image du presse-papiers centrée sur `world`.
	auto pasteClipboard = [&](const math::NkVec2f &world) {
		NkClipboardImage clip;
		if (!window.GetClipboardImage(clip)) {
			logger.Info("[NkRef] presse-papiers : pas d'image");
			return;
		}
		NkImage img;
		if (!img.Create(clip.width, clip.height, math::NkColor(0, 0, 0, 0), 4))
			return;
		uint8 *dst = img.Pixels();
		const uint8 *src = clip.pixels.Data();
		const usize total = (usize)clip.width * clip.height * 4u;
		for (usize i = 0; i < total; ++i)
			dst[i] = src[i];
		NkTexture *tex = alloc.New<NkTexture>();
		if (!tex || !tex->LoadFromImage(*target.GetRenderer(), img)) {
			if (tex)
				alloc.Delete(tex);
			return;
		}
		// Un collage n'a pas de fichier source : on encode les pixels en PNG
		// (lossless) — ce sont ces octets que le .nkref embarquera.
		NkVector<uint8> srcBytes;
		{
			uint8 *png = nullptr;
			usize pngLen = 0;
			if (img.SaveToMemory(png, pngLen) && png) {
				srcBytes.Resize(pngLen);
				for (usize i = 0; i < pngLen; ++i)
					srcBytes[i] = png[i];
				memory::NkFree(png); // alloué via NkAlloc (contrat NkIResource)
			}
		}
		board.AddItem(world, clip.width, clip.height, NkString());
		textures.PushBack(tex);
		sources.PushBack(traits::NkMove(srcBytes));
		boardDirty = true;
		logger.Info("[NkRef] collage presse-papiers : %ux%u", clip.width, clip.height);
	};

	// Clic gauche de sélection au pixel (px,py) — la partie « choisir » du
	// press ; le démarrage du drag reste dans le gestionnaire souris.
	auto selectAtPixel = [&](float32 px, float32 py, bool additive) -> int32 {
		const math::NkVec2u sz = target.GetSize();
		const math::NkVec2f w = view.PixelToWorld({px, py}, {(float32)sz.x, (float32)sz.y});
		const int32 hit = board.HitTest(w);
		if (hit >= 0) {
			// Re-cliquer un item DÉJÀ sélectionné sans Ctrl ne désélectionne
			// pas les autres : c'est ce qui permet de déplacer un groupe.
			if (!board.items[(usize)hit].selected)
				board.Select(hit, additive);
			else
				board.active = hit;
		} else if (!additive) {
			board.ClearSelection();
		}
		return hit;
	};

	auto moveSelectionByPixels = [&](float32 dx, float32 dy) {
		// Le déplacement en pixels est ramené à l'échelle du tableau.
		board.MoveSelected({dx / view.zoom, dy / view.zoom});
	};

	auto removeSelected = [&]() {
		NkVector<nkref::int32> removed;
		board.RemoveSelected(removed);
		for (int32 k = (int32)removed.Size() - 1; k >= 0; --k) {
			const usize idx = (usize)removed[(usize)k];
			alloc.Delete(textures[idx]);
			textures.RemoveAt(idx);
			sources.RemoveAt(idx);
		}
		if (!removed.Empty())
			boardDirty = true;
	};

	// Copier l'image ACTIVE dans le presse-papiers OS (SetClipboardImage —
	// le chantier NKWindow sert dans les deux sens maintenant). Les pixels
	// CPU sont déjà en mémoire : NkTexture les garde pour le backend Software.
	auto copyActive = [&]() {
		if (board.active < 0 || board.active >= (int32)board.items.Size())
			return;
		NkTexture *tex = textures[(usize)board.active];
		if (!tex || !tex->HasCPUPixels())
			return;
		NkClipboardImage img;
		img.width = tex->GetWidth();
		img.height = tex->GetHeight();
		img.pixels.Resize((usize)img.width * img.height * 4u);
		const uint8 *src = tex->GetCPUPixels();
		for (usize i = 0; i < img.pixels.Size(); ++i)
			img.pixels[i] = src[i];
		if (window.SetClipboardImage(img))
			logger.Info("[NkRef] image copiee au presse-papiers (%ux%u)", img.width, img.height);
	};

	auto reorderActive = [&](bool up) {
		const int32 old = board.active;
		const int32 other = board.RaiseActive(up);
		if (other >= 0 && old >= 0) {
			NkTexture *tmp = textures[(usize)old];
			textures[(usize)old] = textures[(usize)other];
			textures[(usize)other] = tmp;
			NkVector<uint8> tmpSrc = traits::NkMove(sources[(usize)old]);
			sources[(usize)old] = traits::NkMove(sources[(usize)other]);
			sources[(usize)other] = traits::NkMove(tmpSrc);
			boardDirty = true;
		}
	};

	// ── Fenêtre sans bordure : en-tête escamotable + bords de resize ────────
	// L'en-tête (30 px) n'apparaît que quand le curseur s'approche du haut —
	// le reste du temps, le canevas EST la fenêtre (philosophie PureRef).
	constexpr float32 kBarH = 30.0f;	// hauteur de l'en-tête
	constexpr float32 kBtnW = 40.0f;	// largeur d'un bouton (− □ ×)
	constexpr float32 kEdge = 6.0f;		// épaisseur des bords de redimensionnement
	constexpr float32 kBarShow = 40.0f; // zone d'approche qui révèle l'en-tête

	// 0 = rien, 1 = zone de drag, 2 = réduire, 3 = agrandir, 4 = fermer.
	auto barHit = [&](float32 px, float32 py, const math::NkVec2f &vp) -> int32 {
		if (py > kBarH)
			return 0;
		if (px >= vp.x - kBtnW)
			return 4;
		if (px >= vp.x - 2.0f * kBtnW)
			return 3;
		if (px >= vp.x - 3.0f * kBtnW)
			return 2;
		return 1;
	};

	// Bord de resize sous le curseur. -1 si aucun (ou fenêtre maximisée : les
	// bords d'une fenêtre maximisée appartiennent aux écrans voisins).
	auto edgeHit = [&](float32 px, float32 py, const math::NkVec2f &vp) -> int32 {
		if (window.IsMaximized())
			return -1;
		const bool l = px <= kEdge, r = px >= vp.x - kEdge;
		const bool t = py <= kEdge, b = py >= vp.y - kEdge;
		if (t && l)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Left;
		if (t && r)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Right;
		if (b && l)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Left;
		if (b && r)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Right;
		if (l)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Left;
		if (r)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Right;
		if (t)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top;
		if (b)
			return (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom;
		return -1;
	};

	// L'onglet du tiroir de propriétés : petit chevron centré verticalement.
	// Panneau FERMÉ : collé au bord droit. Panneau OUVERT : collé au bord
	// GAUCHE DU PANNEAU — le laisser sous le panneau le rendait invisible et
	// donc « le panneau ne se referme pas » (retour Rihen).
	auto tabX = [&](const math::NkVec2f &vp) -> float32 {
		return panelOpen ? (vp.x - kPanelW - 20.0f) : (vp.x - 22.0f);
	};
	auto tabHit = [&](float32 px, float32 py, const math::NkVec2f &vp) -> bool {
		const float32 tx = tabX(vp), ty = vp.y * 0.5f - 32.0f;
		return px >= tx && px <= tx + 18.0f && py >= ty && py <= ty + 64.0f;
	};

	// Le clic est-il dans le menu contextuel (colonne principale + sous-menu) ?
	auto menuHit = [&](float32 px, float32 py) -> bool {
		if (!ctxMenuOpen)
			return false;
		if (px >= ctxMenuPix.x && px <= ctxMenuPix.x + kMenuW && py >= ctxMenuPix.y && py <= ctxMenuPix.y + kMenuH)
			return true;
		if (ctxSub != 0 && px >= ctxMenuPix.x + kMenuW && px <= ctxMenuPix.x + kMenuW + kSubW && py >= ctxMenuPix.y &&
			py <= ctxMenuPix.y + kSubH)
			return true;
		return false;
	};

	// Le curseur est-il au-dessus de l'INTERFACE (tiroir, onglet, menu,
	// Réglages) ? Si oui, la souris appartient à NKGui — pan/zoom/sélection du
	// canevas ne doivent PAS se déclencher dessous (piège d'occlusion documenté
	// par NKGui : pas de WantCaptureMouse global, c'est l'app qui route).
	auto overUi = [&](float32 px, float32 py, const math::NkVec2f &vp) -> bool {
		if (panelOpen && px >= vp.x - kPanelW && py >= kBarH)
			return true;
		if (menuHit(px, py))
			return true;
		if (settingsOpen) {
			// La fenêtre Réglages est DÉPLAÇABLE : son rect vit dans les
			// métadonnées NKGui (titre mémorisé par Begin).
			for (usize i = 0; i < gui.windowMeta.Size(); ++i) {
				const auto &m = gui.windowMeta[i];
				bool same = true;
				const char *t = "Reglages";
				for (int32 k = 0; k < 47 && (t[k] || m.title[k]); ++k)
					if (t[k] != m.title[k]) {
						same = false;
						break;
					}
				if (same && px >= m.rect.x && px <= m.rect.x + m.rect.w && py >= m.rect.y && py <= m.rect.y + m.rect.h)
					return true;
			}
		}
		return tabHit(px, py, vp);
	};

	// ── Enregistrer / Ouvrir / Récents ──────────────────────────────────────

	// Récents : un chemin par ligne, dans le dossier de travail (comme
	// captures/). Simple, lisible, suffisant.
	auto saveRecents = [&]() {
		NkVector<nk_uint8> out;
		for (usize i = 0; i < recents.Size(); ++i) {
			const char *s = recents[i].CStr();
			for (usize k = 0; s[k]; ++k)
				out.PushBack((nk_uint8)s[k]);
			out.PushBack('\n');
		}
		NkFile::WriteAllBytes("nkref_recents.txt", out);
	};
	auto addRecent = [&](const NkString &p) {
		NkVector<NkString> next;
		next.PushBack(p); // le plus récent devant
		for (usize i = 0; i < recents.Size() && next.Size() < 6; ++i)
			if (!(recents[i] == p))
				next.PushBack(recents[i]);
		recents = traits::NkMove(next);
		saveRecents();
	};
	auto loadRecents = [&]() {
		NkVector<nk_uint8> in = NkFile::ReadAllBytes("nkref_recents.txt");
		NkString cur;
		for (usize i = 0; i < in.Size(); ++i) {
			if (in[i] == '\n' || in[i] == '\r') {
				if (!cur.Empty()) {
					recents.PushBack(cur);
					cur = NkString();
				}
			} else {
				const char one[2] = {(char)in[i], '\0'};
				cur += one;
			}
		}
		if (!cur.Empty())
			recents.PushBack(cur);
	};
	loadRecents();

	// Enregistre la planche à `path`. Sérialisation DÉTERMINISTE : deux
	// enregistrements de la même planche = mêmes octets (test de round-trip).
	auto saveBoardTo = [&](const NkString &path) -> bool {
		NkVector<uint8> out;
		NkVector<nkref::NkRefFileImage> imgs;
		for (usize i = 0; i < sources.Size(); ++i) {
			nkref::NkRefFileImage im;
			im.data = sources[i].Data();
			im.size = sources[i].Size();
			imgs.PushBack(im);
		}
		nkref::NkRefSerialize(out, board, imgs.Data(), view, darkTheme, showGrid);
		NkVector<nk_uint8> bytes;
		bytes.Resize(out.Size());
		for (usize i = 0; i < out.Size(); ++i)
			bytes[i] = out[i];
		if (!NkFile::WriteAllBytes(path.CStr(), bytes)) {
			logger.Warn("[NkRef] ecriture impossible : %s", path.CStr());
			return false;
		}
		boardPath = path;
		boardDirty = false;
		titleCooldown = 0;
		addRecent(path);
		NkPrintfOutput("[NkRef] planche enregistree -> %s (%u octets)\n", path.CStr(), (unsigned)out.Size());
		return true;
	};

	auto doSaveAs = [&]() {
		NkDialogResult res = NkDialogs::SaveFileDialog("nkref", "Enregistrer la planche");
		if (res.confirmed && !res.path.Empty())
			saveBoardTo(res.path);
	};
	auto doSave = [&]() {
		if (boardPath.Empty())
			doSaveAs();
		else
			saveBoardTo(boardPath);
	};

	// Vide la planche courante (textures comprises).
	auto clearBoard = [&]() {
		for (usize i = 0; i < textures.Size(); ++i)
			alloc.Delete(textures[i]);
		textures.Clear();
		sources.Clear();
		board.items.Clear();
		board.strokes.Clear();
		board.active = -1;
	};

	auto openBoardFrom = [&](const NkString &path) -> bool {
		NkVector<nk_uint8> bytes = NkFile::ReadAllBytes(path.CStr());
		NkVector<nkref::NkRefLoadedItem> items;
		NkVector<nkref::NkRefStroke> strokes;
		nkref::NkRefView loadedView;
		bool loadedDark = darkTheme;
		bool loadedGrid = showGrid;
		// Deux échecs très différents portaient le MÊME avis, « format ? ».
		// Un testeur l'a signalé sur un récent : le message accusait le format
		// alors que le fichier avait simplement été déplacé. Nommer la cause
		// coûte une ligne et évite de chercher au mauvais endroit.
		if (bytes.Empty()) {
			logger.Warn("[NkRef] planche introuvable ou vide : %s", path.CStr());
			NkSnprintf(loadFailWhy, sizeof(loadFailWhy), "introuvable");
			++loadFailCount;
			loadFailTicks = 400;
			return false; // la planche courante n'est PAS touchée
		}
		if (!nkref::NkRefDeserialize(bytes.Data(), (usize)bytes.Size(), items, strokes, loadedView, loadedDark,
									 loadedGrid)) {
			logger.Warn("[NkRef] ce fichier n'est pas une planche NkRef : %s", path.CStr());
			NkSnprintf(loadFailWhy, sizeof(loadFailWhy), "pas une planche");
			++loadFailCount;
			loadFailTicks = 400;
			return false;
		}
		clearBoard();
		for (usize i = 0; i < items.Size(); ++i) {
			nkref::NkRefLoadedItem &li = items[i];
			NkImage img;
			NkTexture *tex = nullptr;
			if (!li.src.Empty() && img.LoadFromMemory(li.src.Data(), (usize)li.src.Size())) {
				tex = alloc.New<NkTexture>();
				if (tex && !tex->LoadFromImage(*target.GetRenderer(), img)) {
					alloc.Delete(tex);
					tex = nullptr;
				}
			}
			if (!tex) { // image du fichier corrompue : on la saute, on le dit
				logger.Warn("[NkRef] image %u du .nkref illisible, ignoree", (unsigned)i);
				NkSnprintf(loadFailWhy, sizeof(loadFailWhy), "image du fichier");
				++loadFailCount;
				loadFailTicks = 400;
				continue;
			}
			board.items.PushBack(li.item);
			textures.PushBack(tex);
			sources.PushBack(traits::NkMove(li.src));
		}
		board.strokes = traits::NkMove(strokes);
		view = loadedView;
		showGrid = loadedGrid;
		if (loadedDark != darkTheme) {
			darkTheme = loadedDark;
			th = darkTheme ? MakeDarkColors() : MakeLightColors();
			ApplyGuiTheme(gui, darkTheme);
		}
		boardPath = path;
		boardDirty = false;
		titleCooldown = 0;
		addRecent(path);
		NkPrintfOutput("[NkRef] planche ouverte <- %s (%u images)\n", path.CStr(), (unsigned)board.items.Size());
		return true;
	};

	// (20/11/2026) Un fichier depose est-il une PLANCHE (.nkref, casse quelconque) ? Elle s'ouvre alors par
	// openBoardFrom, la porte de Ctrl+O. Contre-epreuve : NK_NKREF_MUTATION=depot-planche-comme-image (l'etat
	// d'avant : tout fichier depose va au decodeur d'images).
	auto estPlanche = [](const NkString &p) -> bool {
		static const bool commeImage = []() {
			const char *m = env::GetEnvVar("NK_NKREF_MUTATION");
			const char *attendu = "depot-planche-comme-image";
			if (!m)
				return false;
			for (; *m && *m == *attendu; ++m, ++attendu) {
			}
			return *m == '\0' && *attendu == '\0';
		}();
		if (commeImage)
			return false;
		const char *ext = ".nkref";
		const usize n = p.Length();
		if (n < 6)
			return false;
		for (usize i = 0; i < 6; ++i) {
			char c = p[n - 6 + i];
			if (c >= 'A' && c <= 'Z')
				c = (char)(c - 'A' + 'a');
			if (c != ext[i])
				return false;
		}
		return true;
	};

	auto doOpen = [&]() {
		NkDialogResult res = NkDialogs::OpenFileDialog("*.nkref", "Ouvrir une planche");
		if (res.confirmed && !res.path.Empty())
			openBoardFrom(res.path);
	};
	auto doNew = [&]() {
		clearBoard();
		view.Reset();
		boardPath = NkString();
		boardDirty = false;
		titleCooldown = 0;
	};

	// Position pixel de la poignée de rotation de l'item actif (au-dessus du
	// milieu du bord haut, à 26 px écran — constant quel que soit le zoom).
	auto rotationHandlePix = [&](const nkref::NkRefItem &it, const math::NkVec2f &vp) -> math::NkVec2f {
		math::NkVec2f c[4];
		nkref::NkRefBoard::Corners(it, c);
		const math::NkVec2f topMid = view.WorldToPixel({(c[0].x + c[1].x) * 0.5f, (c[0].y + c[1].y) * 0.5f}, vp);
		const math::NkVec2f center = view.WorldToPixel(it.pos, vp);
		math::NkVec2f dir{topMid.x - center.x, topMid.y - center.y};
		const float32 len = math::NkSqrt(dir.x * dir.x + dir.y * dir.y);
		if (len > 0.001f) {
			dir.x /= len;
			dir.y /= len;
		} else {
			dir = {0.0f, -1.0f};
		}
		return {topMid.x + dir.x * 26.0f, topMid.y + dir.y * 26.0f};
	};

	while (running && window.IsOpen()) {
		const float32 dt = clock.Tick().delta;
		const bool spaceDown = events.GetInputState().keyboard.IsKeyPressed(NkKey::NK_Key_Space);
		const math::NkVec2u szNow = target.GetSize();
		const math::NkVec2f vp{(float32)szNow.x, (float32)szNow.y};

		// ── Événements ──────────────────────────────────────────────────────
		while (NkEvent *ev = events.PollEvent()) {
			if (ev->Is<NkWindowCloseEvent>()) {
				demandeFermeture = true;
				break;
			}

			if (auto *mw = ev->As<NkMouseWheelVerticalEvent>()) {
				const float32 wx = (float32)mw->GetX(), wy = (float32)mw->GetY();
				if (overUi(wx, wy, vp)) {
					gui.input.wheel += (float32)mw->GetDeltaY(); // défilement du panneau
				} else if (mw->GetModifiers().ctrl) {
					// Ctrl+molette = ordre de profondeur de l'item actif.
					reorderActive(mw->GetDeltaY() > 0.0);
				} else {
					const float32 factor = math::NkPow(1.15f, (float32)mw->GetDeltaY());
					view.ZoomAtPixel(factor, {wx, wy}, vp);
				}
			}

			if (auto *mb = ev->As<NkMouseButtonPressEvent>()) {
				const float32 px = (float32)mb->GetX(), py = (float32)mb->GetY();
				mousePix = {px, py};
				// NKGui reçoit TOUJOURS l'état souris (il ne réagit que survolé).
				gui.input.mousePos = {px, py};
				if (mb->IsLeft())
					gui.input.mouseDown[0] = true;
				if (mb->IsRight())
					gui.input.mouseDown[1] = true;
				if (mb->IsMiddle())
					gui.input.mouseDown[2] = true;
				gui.input.ctrlDown = mb->GetModifiers().ctrl;
				gui.input.shiftDown = mb->GetModifiers().shift;
				if (mb->IsRight() && !overUi(px, py, vp)) {
					// Clic droit sur le canevas = LE menu (philosophie PureRef :
					// pas de barre de menus, tout vit ici). Recalé pour ne pas
					// sortir de l'écran.
					ctxMenuOpen = true;
					ctxSub = 0;
					ctxMenuPix = {px, py};
					if (ctxMenuPix.x + kMenuW + kSubW > vp.x)
						ctxMenuPix.x = vp.x - kMenuW - kSubW;
					if (ctxMenuPix.y + kMenuH > vp.y)
						ctxMenuPix.y = vp.y - kMenuH;
					if (ctxMenuPix.y < kBarH)
						ctxMenuPix.y = kBarH;
				} else if (mb->IsLeft() && ctxMenuOpen && !menuHit(px, py)) {
					ctxMenuOpen = false; // clic ailleurs = fermer, sans agir dessous
				} else if (mb->IsLeft() && tabHit(px, py, vp)) {
					panelOpen = !panelOpen; // l'onglet du tiroir a priorité sur tout
				} else if (mb->IsLeft() && overUi(px, py, vp)) {
					// Le clic appartient au panneau : rien côté canevas.
				} else if (mb->IsMiddle() || (mb->IsLeft() && spaceDown)) {
					mode = NkMode::Pan;
				} else if (mb->IsLeft() && edgeHit(px, py, vp) >= 0) {
					// Bord de la fenêtre sans bordure : hand-off natif du resize
					// (l'OS prend la main jusqu'au relâchement — snap compris).
					window.BeginResize((NkWindow::NkResizeEdge)edgeHit(px, py, vp));
				} else if (mb->IsLeft() && barHit(px, py, vp) != 0) {
					// L'en-tête escamotable : boutons − □ ×, sinon déplacement natif.
					const int32 bh = barHit(px, py, vp);
					if (bh == 4)
						demandeFermeture = true;
					else if (bh == 3)
						(window.IsMaximized()
							 ? window.Restore()
							 : window.Maximize()); // (17/12, W1) explicite : Maximize() ne bascule plus (ANCIEN :
												   // window.Maximize(); // bascule agrandir/restaurer (Win32))
					else if (bh == 2)
						window.Minimize();
					else
						window.BeginDragMove();
				} else if (mb->IsLeft() && penMode) {
					// Mode crayon : le glisser TRACE (pas de sélection, pas de
					// déplacement de fenêtre — on ressort par D ou le panneau).
					const math::NkVec2f w = view.PixelToWorld({px, py}, vp);
					board.BeginStroke(penR, penG, penB, penWidthPx / view.zoom, w);
					mode = NkMode::Draw;
				} else if (mb->IsLeft()) {
					const bool ctrl = mb->GetModifiers().ctrl;
					// 1) Les poignées de l'item actif ont priorité sur tout.
					bool onHandle = false;
					if (board.active >= 0 && board.active < (int32)board.items.Size()) {
						const nkref::NkRefItem &it = board.items[(usize)board.active];
						math::NkVec2f c[4];
						nkref::NkRefBoard::Corners(it, c);
						for (int32 k = 0; k < 4 && !onHandle; ++k) {
							const math::NkVec2f hp = view.WorldToPixel(c[k], vp);
							if (math::NkAbs(hp.x - px) <= 7.0f && math::NkAbs(hp.y - py) <= 7.0f) {
								mode = NkMode::ScaleCorner;
								grabCorner = k;
								grabAnchorWorld = c[(k + 2) % 4]; // le coin OPPOSÉ ne bouge pas
								grabCenterWorld = it.pos;
								grabScale = it.scale;
								const math::NkVec2f mw2 = view.PixelToWorld({px, py}, vp);
								const float32 ddx = mw2.x - grabAnchorWorld.x, ddy = mw2.y - grabAnchorWorld.y;
								grabDist = math::NkSqrt(ddx * ddx + ddy * ddy);
								if (grabDist < 0.0001f)
									grabDist = 0.0001f;
								onHandle = true;
							}
						}
						if (!onHandle) {
							const math::NkVec2f rh = rotationHandlePix(it, vp);
							if (math::NkAbs(rh.x - px) <= 8.0f && math::NkAbs(rh.y - py) <= 8.0f) {
								mode = NkMode::Rotate;
								grabRotDeg = it.rotationDeg;
								const math::NkVec2f mw2 = view.PixelToWorld({px, py}, vp);
								grabAngleDeg =
									math::NkAtan2(mw2.y - it.pos.y, mw2.x - it.pos.x) * (180.0f / math::NK_PI_F);
								onHandle = true;
							}
						}
					}
					// 2) Sinon : item → drag ; VIDE → selon le réglage : déplacer
					//    la FENÊTRE (geste PureRef, Ctrl+glisser = rectangle) ou
					//    tracer directement le rectangle de sélection.
					if (!onHandle) {
						const int32 hit = selectAtPixel(px, py, ctrl);
						if (hit >= 0) {
							mode = NkMode::DragItems;
						} else if (ctrl || !dragEmptyMovesWindow) {
							mode = NkMode::RectSelect;
							rectStartPix = {px, py};
							rectAdditive = ctrl;
						} else {
							window.BeginDragMove(); // la sélection a déjà été vidée
						}
					}
				}
			}

			if (auto *dc = ev->As<NkMouseDoubleClickEvent>()) {
				// Double-clic dans la zone de drag de l'en-tête = agrandir/restaurer,
				// le geste universel des barres de titre.
				if (dc->IsLeft() && barHit((float32)dc->GetX(), (float32)dc->GetY(), vp) == 1)
					(window.IsMaximized()
						 ? window.Restore()
						 : window.Maximize()); // (17/12, W1) ANCIEN : window.Maximize(); (bascule Win32)
			}

			if (auto *mr = ev->As<NkMouseButtonReleaseEvent>()) {
				if (mr->IsLeft())
					gui.input.mouseDown[0] = false;
				if (mr->IsRight())
					gui.input.mouseDown[1] = false;
				if (mr->IsMiddle())
					gui.input.mouseDown[2] = false;
				// Fin d'un geste qui MODIFIE la planche → étoile du titre.
				if (mr->IsLeft() && (mode == NkMode::DragItems || mode == NkMode::ScaleCorner ||
									 mode == NkMode::Rotate || mode == NkMode::Draw))
					boardDirty = true;
				if (mode == NkMode::RectSelect && mr->IsLeft()) {
					const math::NkVec2f a = view.PixelToWorld(rectStartPix, vp);
					const math::NkVec2f b = view.PixelToWorld(mousePix, vp);
					board.SelectInRect(a, b, rectAdditive);
				}
				if (mr->IsMiddle() || mr->IsLeft())
					mode = NkMode::Idle;
			}

			if (auto *mm = ev->As<NkMouseMoveEvent>()) {
				const float32 px = (float32)mm->GetX(), py = (float32)mm->GetY();
				mousePix = {px, py};
				gui.input.mousePos = {px, py};
				const float32 dx = (float32)mm->GetDeltaX(), dy = (float32)mm->GetDeltaY();
				switch (mode) {
					case NkMode::Pan:
						view.PanByPixels(dx, dy);
						break;
					case NkMode::Draw:
						// 2 px écran de pas minimum : assez fin pour une écriture,
						// assez grossier pour ne pas pondre 10000 points.
						board.AppendStrokePoint(view.PixelToWorld({px, py}, vp), 2.0f / view.zoom);
						break;
					case NkMode::DragItems:
						moveSelectionByPixels(dx, dy);
						break;
					case NkMode::ScaleCorner:
						if (board.active >= 0 && board.active < (int32)board.items.Size()) {
							nkref::NkRefItem &it = board.items[(usize)board.active];
							const math::NkVec2f mw2 = view.PixelToWorld({px, py}, vp);
							const float32 ddx = mw2.x - grabAnchorWorld.x, ddy = mw2.y - grabAnchorWorld.y;
							const float32 dist = math::NkSqrt(ddx * ddx + ddy * ddy);
							float32 s = grabScale * (dist / grabDist);
							if (s < 0.01f)
								s = 0.01f;
							if (s > 100.0f)
								s = 100.0f;
							// L'ancre (coin opposé) reste FIXE : le centre suit
							// linéairement le rapport d'échelle.
							const float32 r = s / grabScale;
							it.scale = s;
							it.pos = {grabAnchorWorld.x + (grabCenterWorld.x - grabAnchorWorld.x) * r,
									  grabAnchorWorld.y + (grabCenterWorld.y - grabAnchorWorld.y) * r};
						}
						break;
					case NkMode::Rotate:
						if (board.active >= 0 && board.active < (int32)board.items.Size()) {
							nkref::NkRefItem &it = board.items[(usize)board.active];
							const math::NkVec2f mw2 = view.PixelToWorld({px, py}, vp);
							const float32 a =
								math::NkAtan2(mw2.y - it.pos.y, mw2.x - it.pos.x) * (180.0f / math::NK_PI_F);
							float32 rot = grabRotDeg + (a - grabAngleDeg);
							if (mm->GetModifiers().shift) { // Maj = crans de 15°
								rot = (float32)((int32)(rot / 15.0f + (rot >= 0 ? 0.5f : -0.5f))) * 15.0f;
							}
							it.rotationDeg = rot;
						}
						break;
					default:
						break;
				}
			}

			if (auto *kp = ev->As<NkKeyPressEvent>()) {
				const NkKey k = kp->GetKey();
				const bool ctrl = kp->GetModifiers().ctrl;
				if (k == NkKey::NK_Key_Delete) {
					removeSelected();
				} else if (k == NkKey::NK_Key_X && board.HasSelection()) {
					board.MirrorSelected(true);
					boardDirty = true;
				} else if (k == NkKey::NK_Key_Y && board.HasSelection()) {
					board.MirrorSelected(false);
					boardDirty = true;
				} else if (k == NkKey::NK_Key_Page_Up) {
					reorderActive(true);
				} else if (k == NkKey::NK_Key_Page_Down) {
					reorderActive(false);
				} else if (k == NkKey::NK_Key_V && ctrl) {
					pasteClipboard(view.PixelToWorld(mousePix, vp));
				} else if (k == NkKey::NK_Key_C && ctrl) {
					copyActive();
				} else if (k == NkKey::NK_Key_S && ctrl) {
					if (kp->GetModifiers().shift)
						doSaveAs();
					else
						doSave();
				} else if (k == NkKey::NK_Key_O && ctrl) {
					doOpen();
				} else if (k == NkKey::NK_Key_K && ctrl) {
					doNew(); // Nouvelle planche — Ctrl+K, comme PureRef (New Scene)
				} else if (k == NkKey::NK_Key_D && !ctrl) {
					penMode = !penMode; // bascule crayon (aussi dans le panneau)
				} else if (k == NkKey::NK_Key_G && !ctrl) {
					showGrid = !showGrid; // grille (aussi dans panneau/Réglages)
				} else if (k == NkKey::NK_Key_P && ctrl) {
					// « Pack » : rangement compact (sélection ≥ 2, sinon tout).
					board.Pack(16.0f);
					boardDirty = true;
				} else if (k == NkKey::NK_Key_T) {
					// Toujours-devant — l'API « fenêtre discrète » de NKWindow.
					// Une bascule clavier en attendant le menu clic droit (Étape 3/4).
					window.SetAlwaysOnTop(!window.IsAlwaysOnTop());
					titleCooldown = 0; // reflète l'état dans le titre tout de suite
				} else if (k >= NkKey::NK_Key_Num_1 && k <= NkKey::NK_Key_Num_0) {
					// Opacité de fenêtre : 1..9 = 10..90 %, 0 = opaque (comme les
					// presets PureRef). Enum contigu NUM1..NUM9 puis NUM0.
					const int32 n = (int32)k - (int32)NkKey::NK_Key_Num_1 + 1; // 1..10
					window.SetOpacity(n >= 10 ? 1.0f : (float32)n * 0.1f);
					titleCooldown = 0;
				}
			}

			if (auto *df = ev->As<NkDropFileEvent>()) {
				// (20/11/2026) UNE PLANCHE DEPOSEE S'OUVRE. Rodolf : « quand je glisse un .nkref, rien ne se charge ;
				// avec Ctrl+O, ca marche ». Cause : CHAQUE fichier depose allait a addImageFromFile, qui decode une
				// IMAGE ; un .nkref n'en est pas une (refuse, « image illisible »), et la planche ne s'ouvrait jamais.
				// Un .nkref passe desormais par la MEME porte que Ctrl+O (openBoardFrom) ; le premier s'ouvre, les
				// images deposees avec lui se posent ensuite sur la planche ouverte. Banc : tools/banc_depot.sh (un
				// vrai NkDropFileEvent, NK_AGENT_DEPOT) ; contre-epreuve NK_NKREF_MUTATION=depot-planche-comme-image.
				bool plancheOuverte = false;
				for (uint32 i = 0; i < df->data.Count(); ++i) {
					if (!estPlanche(df->data.paths[i]))
						continue;
					if (!plancheOuverte)
						plancheOuverte = openBoardFrom(df->data.paths[i]);
					else
						logger.Warn("[NkRef] une seule planche s'ouvre a la fois : %s ignoree",
									df->data.paths[i].CStr());
				}
				// Chaque image au point de dépôt, en cascade de 24 px pour
				// que plusieurs fichiers ne s'empilent pas exactement (la vue est
				// lue APRES l'ouverture : une planche ouverte apporte la sienne).
				const math::NkVec2f base = view.PixelToWorld({(float32)df->data.x, (float32)df->data.y}, vp);
				int32 k = 0;
				for (uint32 i = 0; i < df->data.Count(); ++i) {
					if (estPlanche(df->data.paths[i]))
						continue;
					const float32 off = (float32)k++ * 24.0f / view.zoom;
					addImageFromFile(df->data.paths[i].CStr(), {base.x + off, base.y + off});
				}
			}
		}
		if (!running || !window.IsOpen())
			break;

		// Début (Home) = revenir à l'origine (front montant seulement).
		const bool homeDown = events.GetInputState().keyboard.IsKeyPressed(NkKey::NK_Key_Home);
		if (homeDown && !homeWasDown)
			view.Reset();
		homeWasDown = homeDown;

		// ── Resize (garde-fou WM_SIZE au démarrage, piège documenté) ────────
		const math::NkVec2u sz = target.GetSize();
		if (sz.x != lastSize.x || sz.y != lastSize.y) {
			if (lastSize.x != 0 && sz.x > 0 && sz.y > 0)
				target.OnResize(sz.x, sz.y);
			lastSize = sz;
		}

		// ── Crochets d'agent : mêmes fonctions que la souris ────────────────
		if (agent.panFrame > 0 && agentFrame == agent.panFrame)
			view.PanByPixels(agent.panDx, agent.panDy);
		if (agent.zoomFrame > 0 && agentFrame == agent.zoomFrame)
			view.ZoomAtPixel(agent.zoomFactor, {agent.zoomPx, agent.zoomPy}, vp);
		for (int32 i = 0; i < agent.dropCount; ++i) {
			if (agent.drops[i].frame > 0 && agentFrame == agent.drops[i].frame)
				addImageFromFile(agent.drops[i].path, view.PixelToWorld({agent.drops[i].px, agent.drops[i].py}, vp));
		}
		for (int32 i = 0; i < agent.clickCount; ++i) {
			if (agent.clicks[i].frame > 0 && agentFrame == agent.clicks[i].frame)
				selectAtPixel(agent.clicks[i].px, agent.clicks[i].py, false);
		}
		if (agent.moveFrame > 0 && agentFrame == agent.moveFrame)
			moveSelectionByPixels(agent.moveDx, agent.moveDy);
		if (agent.packFrame > 0 && agentFrame == agent.packFrame) {
			board.Pack(16.0f);
			boardDirty = true;
		}
		if (agent.panelFrame > 0 && agentFrame == agent.panelFrame)
			panelOpen = true; // même variable que le clic sur l'onglet
		if (agent.menuFrame > 0 && agentFrame == agent.menuFrame) {
			ctxMenuOpen = true; // mêmes variables que le clic droit
			ctxSub = 0;
			ctxMenuPix = {agent.menuPx, agent.menuPy};
		}
		if (agent.settingsFrame > 0 && agentFrame == agent.settingsFrame)
			settingsOpen = true;
		if (agent.saveFrame > 0 && agentFrame == agent.saveFrame)
			saveBoardTo(NkString(agent.savePath)); // même chemin que Ctrl+S
		if (agent.openFrame > 0 && agentFrame == agent.openFrame)
			openBoardFrom(NkString(agent.openPath)); // même chemin que Ctrl+O
		if (agent.depotFrame > 0 && agentFrame == agent.depotFrame) {
			// (20/11/2026) LE DEPOT : la file d'evenements de la fenetre, comme Windows la remplit (NkWin32DropTarget)
			// ; l'evenement est lu a la prochaine PollEvent par le traitement de NkDropFileEvent ci-dessus.
			NkDropFileData dd;
			dd.x = agent.depotPx;
			dd.y = agent.depotPy;
			dd.AddPath(NkString(agent.depotPath));
			NkDropFileEvent e(dd, window.GetId());
			events.Enqueue_Public(e, window.GetId());
			NkPrintfOutput("[NkRef] depot simule : %s au pixel (%d, %d)\n", agent.depotPath, (int)agent.depotPx,
						   (int)agent.depotPy);
			NkFflush(NkStdStream::NK_StdStream_Output);
		}
		if (agent.themeFrame > 0 && agentFrame == agent.themeFrame) {
			darkTheme = agent.themeDark; // même chemin que la case du panneau
			th = darkTheme ? MakeDarkColors() : MakeLightColors();
			ApplyGuiTheme(gui, darkTheme);
		}
		if (agent.gridFrame > 0 && agentFrame == agent.gridFrame)
			showGrid = agent.gridShow; // même état que la case / touche G

		// ── NKGui : le tiroir de propriétés (logique seulement, rendu au Submit) ──
		gui.viewW = (int32)sz.x;
		gui.viewH = (int32)sz.y;
		gui.BeginFrame(dt);
		if (panelOpen && hasGui) {
			const nkgui::NkRect pr{vp.x - kPanelW, kBarH, kPanelW, vp.y - kBarH};
			if (nkgui::BeginPanel(gui, "Proprietes", pr)) {
				// La bascule sombre/clair, en tête : elle rethème TOUT
				// (canevas, grille, en-tête, panneau) d'un coup.
				if (nkgui::Checkbox(gui, "Theme sombre", darkTheme)) {
					th = darkTheme ? MakeDarkColors() : MakeLightColors();
					ApplyGuiTheme(gui, darkTheme);
				}
				nkgui::Checkbox(gui, "Afficher la grille (G)", showGrid);
				nkgui::Separator(gui);
				nkgui::Text(gui, "Fenetre");
				bool onTop = window.IsAlwaysOnTop();
				if (nkgui::Checkbox(gui, "Toujours devant (T)", onTop))
					window.SetAlwaysOnTop(onTop);
				float32 wop = window.GetOpacity();
				if (nkgui::SliderFloat(gui, "Opacite", wop, 0.2f, 1.0f))
					window.SetOpacity(wop);
				nkgui::Checkbox(gui, "Glisser le fond = fenetre", dragEmptyMovesWindow);
				nkgui::Separator(gui);
				nkgui::Text(gui, "Planche");
				{
					// Le COMPTE des fichiers ouverts, demandé par Rihen — ici, et
					// toujours dans l'en-tête escamotable.
					int32 selCount = 0;
					for (usize i = 0; i < board.items.Size(); ++i)
						if (board.items[i].selected)
							++selCount;
					char line[96];
					NkSnprintf(line, sizeof(line), "%d image%s - %d selectionnee%s - %d trait%s",
							   (int)board.items.Size(), board.items.Size() > 1 ? "s" : "", (int)selCount,
							   selCount > 1 ? "s" : "", (int)board.strokes.Size(), board.strokes.Size() > 1 ? "s" : "");
					nkgui::Text(gui, line);
				}
				if (nkgui::Button(gui, "Pack (Ctrl+P)")) {
					board.Pack(16.0f);
					boardDirty = true;
				}
				if (nkgui::Button(gui, "Origine (Debut)"))
					view.Reset();
				nkgui::Separator(gui);
				nkgui::Text(gui, "Crayon");
				nkgui::Checkbox(gui, "Mode crayon (D)", penMode);
				{
					// Palette : la couleur ACTIVE est marquée [x]. Des pastilles
					// colorées viendront quand NKGui saura teinter un bouton.
					struct PenColor {
							const char *name;
							uint8 r, g, b;
					};

					static const PenColor kPen[] = {
						{"Orange", 247, 154, 40}, {"Petrole", 22, 140, 155}, {"Rouge", 225, 60, 50},
						{"Vert", 80, 190, 100},	  {"Bleu", 70, 130, 230},	 {"Blanc", 240, 242, 245},
						{"Noir", 15, 16, 18},
					};
					for (int32 c = 0; c < (int32)(sizeof(kPen) / sizeof(kPen[0])); ++c) {
						const bool active = penR == kPen[c].r && penG == kPen[c].g && penB == kPen[c].b;
						char lbl[24];
						NkSnprintf(lbl, sizeof(lbl), "%s%s", active ? "[x] " : "", kPen[c].name);
						if (nkgui::Button(gui, lbl)) {
							penR = kPen[c].r;
							penG = kPen[c].g;
							penB = kPen[c].b;
							penMode = true; // choisir une couleur = vouloir dessiner
						}
					}
				}
				nkgui::SliderFloat(gui, "Epaisseur", penWidthPx, 1.0f, 24.0f);
				if (nkgui::Button(gui, "Annuler le dernier trait")) {
					board.UndoStroke();
					boardDirty = true;
				}
				if (nkgui::Button(gui, "Effacer tous les traits")) {
					board.ClearStrokes();
					boardDirty = true;
				}
				nkgui::Separator(gui);
				if (board.active >= 0 && board.active < (int32)board.items.Size()) {
					nkref::NkRefItem &it = board.items[(usize)board.active];
					nkgui::Text(gui, "Image active");
					if (nkgui::SliderFloat(gui, "Opacite", it.opacity, 0.05f, 1.0f))
						boardDirty = true;
					if (nkgui::Checkbox(gui, "Miroir X (X)", it.mirrorX))
						boardDirty = true;
					if (nkgui::Checkbox(gui, "Miroir Y (Y)", it.mirrorY))
						boardDirty = true;
					if (nkgui::Button(gui, "Supprimer (Suppr)"))
						removeSelected();
				} else {
					nkgui::Text(gui, "(aucune image active)");
				}
				if (nkgui::CollapsingHeader(gui, "Gestes")) {
					nkgui::Text(gui, "Molette : zoom au curseur");
					nkgui::Text(gui, "Milieu / Espace+glisser : pan");
					nkgui::Text(gui, "Ctrl+glisser : rectangle");
					nkgui::Text(gui, "Coins : echelle - Rond : rotation");
					nkgui::Text(gui, "PgUp/PgDn : ordre - Ctrl+V : coller");
				}
				nkgui::EndPanel(gui);
			}
		}

		// ── Fenêtre Réglages — la STRUCTURE des Settings PureRef (onglets
		// Préférences / Couleurs / Raccourcis), remplie de NOS propriétés.
		// Déplaçable, fermable par la croix.
		if (settingsOpen && hasGui) {
			nkgui::SetNextWindowPos(gui, (vp.x - 500.0f) * 0.5f, (vp.y - 470.0f) * 0.5f);
			nkgui::SetNextWindowSize(gui, 500.0f, 470.0f);
			if (nkgui::Begin(gui, "Reglages", &settingsOpen, nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Collapse)) {
				if (nkgui::Button(gui, settingsTab == 0 ? "[ Preferences ]" : "Preferences"))
					settingsTab = 0;
				gui.SameLine();
				if (nkgui::Button(gui, settingsTab == 1 ? "[ Couleurs ]" : "Couleurs"))
					settingsTab = 1;
				gui.SameLine();
				if (nkgui::Button(gui, settingsTab == 2 ? "[ Raccourcis ]" : "Raccourcis"))
					settingsTab = 2;
				nkgui::Separator(gui);
				if (settingsTab == 0) {
					// Que des préférences RÉELLES (règle maison : une entrée UI
					// ne naît que quand ses outils existent).
					nkgui::Checkbox(gui, "Glisser le fond deplace la fenetre", dragEmptyMovesWindow);
					nkgui::Checkbox(gui, "Reduire les grandes images a l'import (4096 px)", autoDownscale);
					nkgui::Checkbox(gui, "Afficher la grille (G)", showGrid);
					bool onTop = window.IsAlwaysOnTop();
					if (nkgui::Checkbox(gui, "Toujours devant (T)", onTop))
						window.SetAlwaysOnTop(onTop);
					nkgui::Checkbox(gui, "Mode crayon (D)", penMode);
					nkgui::Separator(gui);
					nkgui::Text(gui, "A venir avec le fichier .nkref (Etape 2) :");
					nkgui::Text(gui, "images embarquees, recents, sauvegarde auto.");
				} else if (settingsTab == 1) {
					nkgui::Text(gui, "Prereglages :");
					if (nkgui::Button(gui, darkTheme ? "[ Sombre - GitHub Dark Pro ]" : "Sombre - GitHub Dark Pro")) {
						darkTheme = true;
						th = MakeDarkColors();
						ApplyGuiTheme(gui, true);
					}
					gui.SameLine();
					if (nkgui::Button(gui, !darkTheme ? "[ Clair ]" : "Clair")) {
						darkTheme = false;
						th = MakeLightColors();
						ApplyGuiTheme(gui, false);
					}
					nkgui::Separator(gui);
					float32 wop = window.GetOpacity();
					if (nkgui::SliderFloat(gui, "Opacite generale", wop, 0.2f, 1.0f))
						window.SetOpacity(wop);
					nkgui::Separator(gui);
					nkgui::Text(gui, darkTheme ? "Fond #0D1117 - surfaces #161B22" : "Fond clair #F0F2F4");
					nkgui::Text(gui, darkTheme ? "Accent #58A6FF - actif #F79A28" : "Accent orange #E17A08");
					nkgui::Text(gui, "(prereglages personnalises : avec le");
					nkgui::Text(gui, " selecteur de couleurs, a venir)");
				} else {
					// Raccourcis RÉELS, lecture seule (rebind : chantier futur,
					// NkShortcutTable du modeleur en reference).
					struct Bind {
							const char *action, *keys;
					};

					static const Bind kBinds[] = {
						{"Coller une image", "Ctrl+V"},
						{"Copier l'image active", "Ctrl+C"},
						{"Pack (rangement)", "Ctrl+P"},
						{"Crayon", "D"},
						{"Miroir X / Y", "X / Y"},
						{"Supprimer", "Suppr"},
						{"Ordre : monter/descendre", "PgUp / PgDn"},
						{"Ordre (souris)", "Ctrl+molette"},
						{"Origine", "Debut"},
						{"Toujours devant", "T"},
						{"Opacite fenetre", "1..9, 0"},
						{"Zoom", "Molette"},
						{"Pan", "Milieu ou Espace+glisser"},
						{"Rectangle de selection", "Ctrl+glisser"},
						{"Agrandir/Restaurer", "Double-clic en-tete"},
					};
					for (int32 b = 0; b < (int32)(sizeof(kBinds) / sizeof(kBinds[0])); ++b) {
						char line[96];
						NkSnprintf(line, sizeof(line), "%-28s  %s", kBinds[b].action, kBinds[b].keys);
						nkgui::Text(gui, line);
					}
					nkgui::Separator(gui);
					nkgui::Text(gui, "(reassignation des touches : a venir)");
				}
				nkgui::EndWindow(gui);
			}
		}

		// ── Menu clic droit — structure PureRef, items réels uniquement ──
		if (ctxMenuOpen && hasGui) {
			const nkgui::NkRect mr{ctxMenuPix.x, ctxMenuPix.y, kMenuW, kMenuH};
			if (nkgui::BeginPanel(gui, "Menu", mr)) {
				if (nkgui::Button(gui, "Ouvrir...  (Ctrl+O)")) {
					ctxMenuOpen = false;
					doOpen();
				}
				if (nkgui::Button(gui, "Enregistrer  (Ctrl+S)")) {
					ctxMenuOpen = false;
					doSave();
				}
				if (nkgui::Button(gui, "Enregistrer sous...")) {
					ctxMenuOpen = false;
					doSaveAs();
				}
				if (nkgui::Button(gui, "Nouvelle planche  (Ctrl+K)")) {
					ctxMenuOpen = false;
					doNew();
				}
				if (!recents.Empty() && nkgui::Button(gui, ctxSub == 2 ? "Recents  <" : "Recents  >"))
					ctxSub = (ctxSub == 2) ? 0 : 2;
				nkgui::Separator(gui);
				if (nkgui::Button(gui, "Coller  (Ctrl+V)")) {
					pasteClipboard(view.PixelToWorld(ctxMenuPix, vp));
					ctxMenuOpen = false;
				}
				if (board.active >= 0 && nkgui::Button(gui, "Copier l'image  (Ctrl+C)")) {
					copyActive();
					ctxMenuOpen = false;
				}
				if (nkgui::Button(gui, penMode ? "Crayon : arreter  (D)" : "Crayon : dessiner  (D)")) {
					penMode = !penMode;
					ctxMenuOpen = false;
				}
				nkgui::Separator(gui);
				if (nkgui::Button(gui, "Pack  (Ctrl+P)")) {
					board.Pack(16.0f);
					boardDirty = true;
					ctxMenuOpen = false;
				}
				if (nkgui::Button(gui, "Origine  (Debut)")) {
					view.Reset();
					ctxMenuOpen = false;
				}
				nkgui::Separator(gui);
				if (nkgui::Button(gui, ctxSub == 1 ? "Fenetre  <" : "Fenetre  >"))
					ctxSub = (ctxSub == 1) ? 0 : 1;
				if (board.active >= 0 && nkgui::Button(gui, ctxSub == 3 ? "Image  <" : "Image  >"))
					ctxSub = (ctxSub == 3) ? 0 : 3;
				nkgui::Separator(gui);
				if (nkgui::Button(gui, "Proprietes (tiroir)")) {
					panelOpen = true;
					ctxMenuOpen = false;
				}
				if (nkgui::Button(gui, "Reglages...")) {
					settingsOpen = true;
					ctxMenuOpen = false;
				}
				nkgui::Separator(gui);
				if (nkgui::Button(gui, "Fermer NkRef")) {
					// Le menu se referme AVANT : il restait sinon affiche par-dessus la
					// demande de confirmation, et le bouton passait pour sans effet.
					ctxMenuOpen = false;
					demandeFermeture = true;
				}
				nkgui::EndPanel(gui);
			}
			if (ctxSub == 2) {
				const nkgui::NkRect sr{ctxMenuPix.x + kMenuW, ctxMenuPix.y, kSubW + 40.0f, kSubH};
				if (nkgui::BeginPanel(gui, "Recents", sr)) {
					for (usize ri = 0; ri < recents.Size(); ++ri) {
						// Afficher le nom de fichier seul (le chemin complet
						// déborderait) — le bouton ouvre le chemin complet.
						const char *full = recents[ri].CStr();
						const char *base = full;
						for (const char *c = full; *c; ++c)
							if (*c == '/' || *c == '\\')
								base = c + 1;
						if (nkgui::Button(gui, base)) {
							ctxMenuOpen = false;
							// Une entrée qui ne s'ouvre plus SORT de la liste.
							// Sans cela, un fichier déplacé restait proposé
							// indéfiniment et rejouait le même avis à chaque
							// clic, sans qu'on puisse s'en débarrasser.
							const NkString choisi = recents[ri];
							if (!openBoardFrom(choisi)) {
								NkVector<NkString> restants;
								for (usize k = 0; k < recents.Size(); ++k)
									if (!(recents[k] == choisi))
										restants.PushBack(recents[k]);
								recents = traits::NkMove(restants);
								saveRecents();
							}
							break; // recents vient d'être réordonné
						}
					}
					nkgui::EndPanel(gui);
				}
			} else if (ctxSub == 1) {
				const nkgui::NkRect sr{ctxMenuPix.x + kMenuW, ctxMenuPix.y, kSubW, kSubH};
				if (nkgui::BeginPanel(gui, "Fenetre", sr)) {
					bool onTop = window.IsAlwaysOnTop();
					if (nkgui::Checkbox(gui, "Toujours devant (T)", onTop))
						window.SetAlwaysOnTop(onTop);
					if (nkgui::Button(gui, "Opacite 100 %"))
						window.SetOpacity(1.0f);
					if (nkgui::Button(gui, "Opacite 70 %"))
						window.SetOpacity(0.7f);
					if (nkgui::Button(gui, "Opacite 40 %"))
						window.SetOpacity(0.4f);
					if (nkgui::Checkbox(gui, "Theme sombre", darkTheme)) {
						th = darkTheme ? MakeDarkColors() : MakeLightColors();
						ApplyGuiTheme(gui, darkTheme);
					}
					nkgui::EndPanel(gui);
				}
			} else if (ctxSub == 3 && board.active >= 0 && board.active < (int32)board.items.Size()) {
				const nkgui::NkRect sr{ctxMenuPix.x + kMenuW, ctxMenuPix.y, kSubW, kSubH};
				if (nkgui::BeginPanel(gui, "Image", sr)) {
					nkref::NkRefItem &it = board.items[(usize)board.active];
					if (nkgui::SliderFloat(gui, "Opacite", it.opacity, 0.05f, 1.0f))
						boardDirty = true;
					if (nkgui::Checkbox(gui, "Miroir X (X)", it.mirrorX))
						boardDirty = true;
					if (nkgui::Checkbox(gui, "Miroir Y (Y)", it.mirrorY))
						boardDirty = true;
					if (nkgui::Button(gui, "Monter  (PgUp)"))
						reorderActive(true);
					if (nkgui::Button(gui, "Descendre  (PgDn)"))
						reorderActive(false);
					if (nkgui::Button(gui, "Supprimer  (Suppr)")) {
						removeSelected();
						ctxMenuOpen = false;
					}
					nkgui::EndPanel(gui);
				}
			}
		}
		// ── Fermer sans perdre : toute demande de sortie passe par ici ──────
		//
		// Retour d'usage du 14/09 : « Fermer NkRef ne ferme rien », puis
		// « fermer la fenetre perd la planche sans prevenir ». Les deux sont le
		// meme manque : aucune etape entre le geste et la perte du travail.
		//
		// Une planche INTACTE se ferme sans rien demander : confirmer ce qui ne
		// risque rien apprend surtout a cliquer sans lire.
		if (demandeFermeture) {
			if (!boardDirty || !hasGui) {
				running = false;
			} else {
				nkgui::SetNextWindowPos(gui, (vp.x - 470.0f) * 0.5f, (vp.y - 180.0f) * 0.5f);
				nkgui::SetNextWindowSize(gui, 470.0f, 180.0f);
				bool ouverte = true;
				if (nkgui::Begin(gui, "Fermer NkRef", &ouverte,
								 nkgui::NkGuiWindowFlags::NK_GuiWindowFlags_No_Collapse)) {
					nkgui::Text(gui, "Cette planche a change depuis le dernier enregistrement.");
					nkgui::Separator(gui);
					if (nkgui::Button(gui, "Enregistrer et fermer")) {
						doSave();
						// `doSave` ouvre un dialogue natif qui peut etre annule : on ne
						// ferme que si la planche est REELLEMENT enregistree.
						if (!boardDirty)
							running = false;
						else
							demandeFermeture = false;
					}
					gui.SameLine();
					if (nkgui::Button(gui, "Fermer sans enregistrer"))
						running = false;
					gui.SameLine();
					if (nkgui::Button(gui, "Annuler"))
						demandeFermeture = false;
					nkgui::EndWindow(gui);
				}
				if (!ouverte)
					demandeFermeture = false; // la croix de la boite vaut « Annuler »
			}
		}

		gui.EndFrame();

		// ── Rendu : fond + grille + images + sélection, en espace écran ─────
		target.Clear(th.clear);
		NkRenderer2D &r = target.GetRenderer2D();

		// Grille ET axes sous le même drapeau : « cacher la grille » veut dire
		// un fond nu, pas un fond nu barré de deux axes.
		if (showGrid) {
			const float32 spacing = view.GridSpacing(32.0f);
			const math::NkVec2f wMin = view.PixelToWorld({0.0f, 0.0f}, vp);
			const math::NkVec2f wMax = view.PixelToWorld(vp, vp);
			const NkColor2D minor = th.gridMinor;
			const NkColor2D major = th.gridMajor;
			const int64 ix0 = (int64)math::NkFloor(wMin.x / spacing);
			const int64 ix1 = (int64)math::NkCeil(wMax.x / spacing);
			for (int64 i = ix0; i <= ix1; ++i) {
				const float32 xPix = view.WorldToPixel({(float32)i * spacing, 0.0f}, vp).x;
				r.DrawLine({xPix, 0.0f}, {xPix, vp.y}, (i % 8) == 0 ? major : minor, 1.0f);
			}
			const int64 iy0 = (int64)math::NkFloor(wMin.y / spacing);
			const int64 iy1 = (int64)math::NkCeil(wMax.y / spacing);
			for (int64 i = iy0; i <= iy1; ++i) {
				const float32 yPix = view.WorldToPixel({0.0f, (float32)i * spacing}, vp).y;
				r.DrawLine({0.0f, yPix}, {vp.x, yPix}, (i % 8) == 0 ? major : minor, 1.0f);
			}
			const math::NkVec2f origin = view.WorldToPixel({0.0f, 0.0f}, vp);
			const NkColor2D axis = th.axis;
			if (origin.x >= 0.0f && origin.x <= vp.x)
				r.DrawLine({origin.x, 0.0f}, {origin.x, vp.y}, axis, 1.0f);
			if (origin.y >= 0.0f && origin.y <= vp.y)
				r.DrawLine({0.0f, origin.y}, {vp.x, origin.y}, axis, 1.0f);
		}

		// Les images, du fond vers le dessus (l'ordre du tableau). CULLING :
		// une planche de dizaines de photos ne doit coûter que ce qui est
		// VISIBLE (le GPU de cette machine n'aime pas les pics — et dessiner
		// hors écran ne sert à rien).
		for (usize i = 0; i < board.items.Size(); ++i) {
			const nkref::NkRefItem &it = board.items[i];
			NkTexture *tex = textures[i];
			if (!tex || !tex->IsValid())
				continue;
			{
				math::NkVec2f c[4];
				nkref::NkRefBoard::Corners(it, c);
				float32 minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
				for (int32 k = 0; k < 4; ++k) {
					const math::NkVec2f p = view.WorldToPixel(c[k], vp);
					if (p.x < minX)
						minX = p.x;
					if (p.x > maxX)
						maxX = p.x;
					if (p.y < minY)
						minY = p.y;
					if (p.y > maxY)
						maxY = p.y;
				}
				if (maxX < 0.0f || minX > vp.x || maxY < 0.0f || minY > vp.y)
					continue; // entièrement hors écran
			}
			NkSprite sp(*tex);
			sp.SetOrigin({(float32)it.texW * 0.5f, (float32)it.texH * 0.5f});
			sp.SetPosition(view.WorldToPixel(it.pos, vp));
			sp.SetRotation(math::NkAngle(it.rotationDeg)); // NkAngle : l'unite est dans le type
			sp.SetScale({it.scale * view.zoom, it.scale * view.zoom});
			sp.SetFlipX(it.mirrorX);
			sp.SetFlipY(it.mirrorY);
			// Opacité PAR IMAGE (propriété PureRef) : modulée par la couleur.
			sp.SetColor(NkColor2D{255, 255, 255, (uint8)(it.opacity * 255.0f + 0.5f)});
			// NkSprite hérite de NkIDrawable2D ET NkDrawable → on lève
			// l'ambiguïté de Draw() en ciblant le chemin NkDrawable.
			target.Draw(sp); // plus de cast : NkSprite n'implemente plus qu'une interface
		}

		// Les traits de crayon, par-dessus les images (annotations). Culling
		// AABB par trait, comme les images.
		for (usize si = 0; si < board.strokes.Size(); ++si) {
			const nkref::NkRefStroke &st = board.strokes[si];
			if (st.points.Empty())
				continue;
			float32 minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
			for (usize p = 0; p < st.points.Size(); ++p) {
				if (st.points[p].x < minX)
					minX = st.points[p].x;
				if (st.points[p].x > maxX)
					maxX = st.points[p].x;
				if (st.points[p].y < minY)
					minY = st.points[p].y;
				if (st.points[p].y > maxY)
					maxY = st.points[p].y;
			}
			const math::NkVec2f pMin = view.WorldToPixel({minX, minY}, vp);
			const math::NkVec2f pMax = view.WorldToPixel({maxX, maxY}, vp);
			const float32 wpx = st.widthWorld * view.zoom;
			if (pMax.x + wpx < 0.0f || pMin.x - wpx > vp.x || pMax.y + wpx < 0.0f || pMin.y - wpx > vp.y)
				continue;
			const NkColor2D col{st.r, st.g, st.b, st.a};
			if (st.points.Size() == 1) { // simple point = pastille
				r.DrawFilledCircle(view.WorldToPixel(st.points[0], vp), wpx * 0.5f + 1.0f, col, 12);
			} else {
				for (usize p = 0; p + 1 < st.points.Size(); ++p)
					r.DrawLine(view.WorldToPixel(st.points[p], vp), view.WorldToPixel(st.points[p + 1], vp), col,
							   wpx < 1.0f ? 1.0f : wpx);
			}
		}

		// Contours de sélection + poignées (par-dessus les images).
		const NkColor2D selCol = th.selected;  // sélectionné
		const NkColor2D activeCol = th.active; // actif (porte les poignées)
		for (usize i = 0; i < board.items.Size(); ++i) {
			const nkref::NkRefItem &it = board.items[i];
			if (!it.selected)
				continue;
			math::NkVec2f c[4];
			nkref::NkRefBoard::Corners(it, c);
			math::NkVec2f p[4];
			for (int32 k = 0; k < 4; ++k)
				p[k] = view.WorldToPixel(c[k], vp);
			const NkColor2D col = ((int32)i == board.active) ? activeCol : selCol;
			for (int32 k = 0; k < 4; ++k)
				r.DrawLine(p[k], p[(k + 1) % 4], col, 1.5f);
			// **Une selection qu'on ne voit pas n'existe pas.** Le contour suit les
			// bords de l'image : une image plus grande que la fenetre a donc ses
			// quatre cotes hors champ, et l'utilisateur ne sait plus ce qui est
			// selectionne (retour de deux testeurs le 14/09, sur une image de
			// 5238x1929). On redessine alors le cadre RAMENE a l'ecran.
			float32 bx0 = p[0].x, by0 = p[0].y, bx1 = p[0].x, by1 = p[0].y;
			for (int32 k = 1; k < 4; ++k) {
				bx0 = p[k].x < bx0 ? p[k].x : bx0;
				by0 = p[k].y < by0 ? p[k].y : by0;
				bx1 = p[k].x > bx1 ? p[k].x : bx1;
				by1 = p[k].y > by1 ? p[k].y : by1;
			}
			const bool deborde = bx0 < 0.0f || by0 < kBarH || bx1 > vp.x || by1 > vp.y;
			if (deborde) {
				const float32 m = 3.0f; // le cadre reste lisible contre le bord
				const float32 cx0 = bx0 < m ? m : bx0;
				const float32 cy0 = by0 < kBarH + m ? kBarH + m : by0;
				const float32 cx1 = bx1 > vp.x - m ? vp.x - m : bx1;
				const float32 cy1 = by1 > vp.y - m ? vp.y - m : by1;
				if (cx1 > cx0 && cy1 > cy0) {
					r.DrawLine({cx0, cy0}, {cx1, cy0}, col, 1.5f);
					r.DrawLine({cx1, cy0}, {cx1, cy1}, col, 1.5f);
					r.DrawLine({cx1, cy1}, {cx0, cy1}, col, 1.5f);
					r.DrawLine({cx0, cy1}, {cx0, cy0}, col, 1.5f);
				}
			}
			if ((int32)i == board.active) {
				for (int32 k = 0; k < 4; ++k)
					r.DrawFilledRect({p[k].x - 4.0f, p[k].y - 4.0f, 8.0f, 8.0f}, activeCol);
				const math::NkVec2f topMid{(p[0].x + p[1].x) * 0.5f, (p[0].y + p[1].y) * 0.5f};
				const math::NkVec2f rh = rotationHandlePix(it, vp);
				r.DrawLine(topMid, rh, activeCol, 1.5f);
				r.DrawCircle(rh, 5.0f, activeCol, 24);
			}
		}

		// Rectangle de sélection en cours.
		if (mode == NkMode::RectSelect) {
			const float32 x0 = rectStartPix.x < mousePix.x ? rectStartPix.x : mousePix.x;
			const float32 y0 = rectStartPix.y < mousePix.y ? rectStartPix.y : mousePix.y;
			const float32 w = math::NkAbs(mousePix.x - rectStartPix.x);
			const float32 h = math::NkAbs(mousePix.y - rectStartPix.y);
			const NkColor2D rimCol = th.rectRim;
			r.DrawFilledRect({x0, y0, w, h}, th.rectFill);
			r.DrawLine({x0, y0}, {x0 + w, y0}, rimCol, 1.0f);
			r.DrawLine({x0 + w, y0}, {x0 + w, y0 + h}, rimCol, 1.0f);
			r.DrawLine({x0 + w, y0 + h}, {x0, y0 + h}, rimCol, 1.0f);
			r.DrawLine({x0, y0 + h}, {x0, y0}, rimCol, 1.0f);
		}

		// ── La planche vide dit quoi faire ──────────────────────────────────
		//
		// Une grille nue, aucun bouton, et l'action principale cachee dans le
		// menu du clic droit : dix-neuf secondes d'hesitation mesurees avant le
		// premier geste, chez quelqu'un qui cherchait justement quoi faire.
		//
		// Le texte dispara\u00eet des qu'il y a quelque chose sur la planche : il
		// aide au debut, il n'encombre jamais ensuite.
		if (hasFont && board.items.Empty() && board.strokes.Empty()) {
			struct Ligne {
					const char *texte;
					uint32 taille;
			};

			static const Ligne kAccueil[] = {
				{"Collez une image : Ctrl+V", 20},
				{"ou ouvrez une planche : Ctrl+O", 16},
				{"Clic droit : tout le menu", 16},
			};
			float32 y = vp.y * 0.5f - 34.0f;
			for (int32 i = 0; i < (int32)(sizeof(kAccueil) / sizeof(kAccueil[0])); ++i) {
				NkText txt(uiFont, kAccueil[i].texte, kAccueil[i].taille);
				txt.SetFillColor(th.barText);
				// Centrage sur la largeur mesuree du texte, pas sur une estimation :
				// la police embarquee n'est pas monospace. NkText n'expose pas de
				// GetSize() : la mesure passe par la boite englobante locale, dont
				// l'union donne `size` (largeur, hauteur) aussi bien que `width`.
				const float32 largeur = txt.GetLocalBounds().size.x;
				txt.SetPosition({(vp.x - largeur) * 0.5f, y});
				target.Draw(txt);
				y += (float32)kAccueil[i].taille + 12.0f;
			}
		}

		// ── L'en-tête escamotable (par-dessus tout) ─────────────────────────
		// Révélé quand le curseur s'approche du haut, ou pendant qu'un avis
		// d'échec est actif (il faut bien le LIRE quelque part).
		const bool barVisible = mousePix.y <= kBarShow || loadFailTicks > 0;
		if (barVisible) {
			r.DrawFilledRect({0.0f, 0.0f, vp.x, kBarH}, th.barBg);
			r.DrawLine({0.0f, kBarH}, {vp.x, kBarH}, th.barLine, 1.0f);
			// La pastille de marque (petit carré orange), à défaut de logo.
			r.DrawFilledRect({10.0f, 10.0f, 10.0f, 10.0f}, NkColor2D{247, 154, 40, 255});
			if (hasFont) {
				NkText txt(uiFont, windowTitle, 15);
				txt.SetFillColor(th.barText);
				// La position d'un NkText est sa LIGNE DE BASE : à y=6 le texte
				// montait HORS fenêtre (invisible, vécu) — on vise le bas de la barre.
				txt.SetPosition({30.0f, 21.0f});
				target.Draw(txt);
			}
			// Boutons − □ × : survol surligné, glyphes en primitives.
			const int32 hov = barHit(mousePix.x, mousePix.y, vp);
			const float32 bx2 = vp.x - 3.0f * kBtnW, bx1 = vp.x - 2.0f * kBtnW, bx0 = vp.x - kBtnW;
			if (hov == 2)
				r.DrawFilledRect({bx2, 0.0f, kBtnW, kBarH}, th.barHover);
			if (hov == 3)
				r.DrawFilledRect({bx1, 0.0f, kBtnW, kBarH}, th.barHover);
			if (hov == 4)
				r.DrawFilledRect({bx0, 0.0f, kBtnW, kBarH}, th.barClose);
			const NkColor2D glyph = th.barGlyph;
			const float32 cy = kBarH * 0.5f;
			// − (réduire)
			r.DrawLine({bx2 + kBtnW * 0.5f - 5.0f, cy}, {bx2 + kBtnW * 0.5f + 5.0f, cy}, glyph, 1.5f);
			// □ (agrandir/restaurer)
			{
				const float32 cx = bx1 + kBtnW * 0.5f;
				r.DrawLine({cx - 5.0f, cy - 5.0f}, {cx + 5.0f, cy - 5.0f}, glyph, 1.5f);
				r.DrawLine({cx + 5.0f, cy - 5.0f}, {cx + 5.0f, cy + 5.0f}, glyph, 1.5f);
				r.DrawLine({cx + 5.0f, cy + 5.0f}, {cx - 5.0f, cy + 5.0f}, glyph, 1.5f);
				r.DrawLine({cx - 5.0f, cy + 5.0f}, {cx - 5.0f, cy - 5.0f}, glyph, 1.5f);
			}
			// × (fermer)
			{
				const float32 cx = bx0 + kBtnW * 0.5f;
				r.DrawLine({cx - 5.0f, cy - 5.0f}, {cx + 5.0f, cy + 5.0f}, glyph, 1.5f);
				r.DrawLine({cx - 5.0f, cy + 5.0f}, {cx + 5.0f, cy - 5.0f}, glyph, 1.5f);
			}
		}

		// Le panneau NKGui par-dessus le canevas (DEUX Submit, jamais un
		// seul : dlOverlay porte popups/combos — piège documenté du pont).
		if (hasGui) {
			guiBackend.Submit(gui.dl, (uint32)sz.x, (uint32)sz.y);
			guiBackend.Submit(gui.dlOverlay, (uint32)sz.x, (uint32)sz.y);
		}

		// L'onglet du tiroir — APRÈS les Submit : il doit rester visible
		// au-dessus du panneau ouvert (sinon impossible de refermer, vécu).
		{
			const float32 tx = tabX(vp), ty = vp.y * 0.5f - 32.0f;
			r.DrawFilledRect({tx, ty, 18.0f, 64.0f}, th.tabBg); // pétrole Rihen
			const NkColor2D ch = th.tabGlyph;
			const float32 cy2 = ty + 32.0f;
			if (panelOpen) { // chevron vers la droite = refermer le tiroir
				r.DrawLine({tx + 6.0f, cy2 - 6.0f}, {tx + 12.0f, cy2}, ch, 1.5f);
				r.DrawLine({tx + 12.0f, cy2}, {tx + 6.0f, cy2 + 6.0f}, ch, 1.5f);
			} else { // chevron vers la gauche = ouvrir
				r.DrawLine({tx + 12.0f, cy2 - 6.0f}, {tx + 6.0f, cy2}, ch, 1.5f);
				r.DrawLine({tx + 6.0f, cy2}, {tx + 12.0f, cy2 + 6.0f}, ch, 1.5f);
			}
		}

		// Curseur : flèches de redimensionnement sur les bords de la fenêtre
		// sans bordure (persistant : à rappeler chaque frame, cf. NkWindow.h).
		{
			NkWindow::NkCursorType cur = NkWindow::NkCursorType::NK_CursorType_Arrow;
			switch (edgeHit(mousePix.x, mousePix.y, vp)) {
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Left:
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Right:
					cur = NkWindow::NkCursorType::NK_CursorType_Resize_We;
					break;
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top:
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom:
					cur = NkWindow::NkCursorType::NK_CursorType_Resize_Ns;
					break;
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Left:
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Right:
					cur = NkWindow::NkCursorType::NK_CursorType_Resize_Nwse;
					break;
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Top_Right:
				case (int32)NkWindow::NkResizeEdge::NK_ResizeEdge_Bottom_Left:
					cur = NkWindow::NkCursorType::NK_CursorType_Resize_Nesw;
					break;
				default:
					break;
			}
			window.SetCursor(cur);
		}

		target.Display();

		if (avisTicks > 0 && --avisTicks == 0) {
			avisTexte[0] = '\0';
			titleCooldown = 0;
		}
		if (loadFailTicks > 0 && --loadFailTicks == 0) {
			loadFailCount = 0; // l'avis expire, le compteur repart
			titleCooldown = 0;
		}
		if ((int32)board.items.Size() != dernierTitreImages || boardDirty != dernierTitreDirty)
			titleCooldown = 0; // ce qu'il annonce a change : on n'attend pas
		if (--titleCooldown <= 0) {
			dernierTitreImages = (int32)board.items.Size();
			dernierTitreDirty = boardDirty;
			char extra[96] = "";
			// L'état « fenêtre discrète » se lit dans le titre (pas encore de menu).
			if (window.IsAlwaysOnTop() && window.GetOpacity() < 1.0f)
				NkSnprintf(extra, sizeof(extra), " - devant - opacite %d%%",
						   (int)(window.GetOpacity() * 100.0f + 0.5f));
			else if (window.IsAlwaysOnTop())
				NkSnprintf(extra, sizeof(extra), " - devant");
			else if (window.GetOpacity() < 1.0f)
				NkSnprintf(extra, sizeof(extra), " - opacite %d%%", (int)(window.GetOpacity() * 100.0f + 0.5f));
			char avis[80] = "";
			if (avisTicks > 0 && avisTexte[0])
				NkSnprintf(avis, sizeof(avis), " - %s", avisTexte);
			char fails[64] = "";
			if (loadFailCount > 0 && loadFailTicks > 0)
				NkSnprintf(fails, sizeof(fails), " - %d fichier%s refuse%s (%s)", (int)loadFailCount,
						   loadFailCount > 1 ? "s" : "", loadFailCount > 1 ? "s" : "",
						   loadFailWhy[0] ? loadFailWhy : "format");
			// Nom de la planche + étoile « non enregistré » (même langage
			// visuel que le modeleur), avant le zoom et le compte.
			const char *bn = "sans titre";
			if (!boardPath.Empty()) {
				const char *full = boardPath.CStr();
				bn = full;
				for (const char *c = full; *c; ++c)
					if (*c == '/' || *c == '\\')
						bn = c + 1;
			}
			char t2[160];
			NkSnprintf(t2, sizeof(t2), "NkRef - %s%s - %d%% - %d image%s", bn, boardDirty ? "*" : "",
					   (int)(view.zoom * 100.0f + 0.5f), (int)board.items.Size(), board.items.Size() > 1 ? "s" : "");
			NkSnprintf(windowTitle, sizeof(windowTitle), "%s%s%s%s", t2, extra, avis, fails);
			window.SetTitle(windowTitle); // barre des tâches / Alt+Tab
			titleCooldown = 15;
		}

		// ── Crochets d'agent : capture et sortie à la frame demandée ────────
		++agentFrame;
		for (int32 s = 0; s < agent.shotCount; ++s) {
			if (agent.shotFrames[s] > 0 && agentFrame == agent.shotFrames[s]) {
				char capPath[256];
				if (NkNextCapturePath("nkref", capPath, (int32)sizeof(capPath))) {
					const bool okCap = NkCaptureWholeWindow(window, capPath);
					NkPrintfOutput("[NkRef] capture -> %s : %s\n", capPath, okCap ? "ecrite" : "ECHEC");
				}
			}
		}
		if (agent.exitFrame > 0 && agentFrame >= agent.exitFrame)
			running = false; // >= : même si une frame saute, on sort toujours

		NkChrono::Sleep(8.0);
	}

	// Libération des textures AVANT la mort du contexte GL (target vit encore).
	for (usize i = 0; i < textures.Size(); ++i)
		alloc.Delete(textures[i]);
	textures.Clear();

	// PAS de window.Close() explicite ici : `target` (déclaré APRÈS `window`)
	// doit mourir AVANT la fenêtre — glXDestroyContext sur un Display X11 déjà
	// fermé segfaultait sous WSLg (backtrace _XSend/XInitExtension, vécu le
	// 2026-08-11). L'ordre de destruction C++ inverse fait exactement ça, et
	// ~NkWindow appelle Close() lui-même.
	return 0;
}
