// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkWindowPlace.cpp — voir NkWindowPlace.h pour le pourquoi (21/12/2026, fenetres-place-1).
// Sans la bibliotheque standard : copies, comparaisons et lectures de nombres a la main, env::GetEnvVar.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkEnv.h"
#include "NKWindow/Core/NkWindowPlace.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowIdentite.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"

#if defined(NKENTSEU_PLATFORM_WINDOWS) && !defined(NKENTSEU_PLATFORM_UWP) && !defined(NKENTSEU_PLATFORM_XBOX)
#define NK_PLACE_WIN32 1
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h> // GetCommandLineW : `--taille=`
#elif defined(__APPLE__)
#include <crt_externs.h> // _NSGetArgc, _NSGetArgv
#elif defined(__linux__)
#include <fcntl.h>
#include <unistd.h> // /proc/self/cmdline
#endif

namespace nkentseu {

	namespace {

		// Les bornes d'une place SAINE : au-dela, le fichier est abime ou ecrit par autre chose que nous, et la
		// fenetre garde la place de sa configuration plutot que d'apparaitre a des millions de pixels.
		constexpr int32 kCoordMax = 1000000;
		constexpr int32 kTailleMin = 64;
		constexpr int32 kTailleMax = 100000;

		NkPlaceVerdict gDernierVerdict = NkPlaceVerdict::NK_PLACE_AUCUNE;

		void Copier(char *dst, usize cap, const char *src) noexcept {
			if (dst == nullptr || cap == 0)
				return;
			usize i = 0;
			if (src != nullptr)
				for (; src[i] != 0 && i + 1 < cap; ++i)
					dst[i] = (src[i] == '\n' || src[i] == '\r') ? '_' : src[i]; // une ligne de fichier reste une ligne
			dst[i] = 0;
		}

		bool Egaux(const char *a, const char *b) noexcept {
			if (a == nullptr || b == nullptr)
				return false;
			usize i = 0;
			for (; a[i] != 0 && b[i] != 0; ++i)
				if (a[i] != b[i])
					return false;
			return a[i] == b[i];
		}

		bool CommencePar(const char *s, const char *debut) noexcept {
			usize i = 0;
			for (; debut[i] != 0; ++i)
				if (s[i] != debut[i])
					return false;
			return true;
		}

		int64 Intersection(int32 ax, int32 ay, int32 al, int32 ah, int32 bx, int32 by, int32 bl, int32 bh) noexcept {
			const int64 x0 = ax > bx ? ax : bx, y0 = ay > by ? ay : by;
			const int64 x1 = ((int64)ax + al) < ((int64)bx + bl) ? ((int64)ax + al) : ((int64)bx + bl);
			const int64 y1 = ((int64)ay + ah) < ((int64)by + bh) ? ((int64)ay + ah) : ((int64)by + bh);
			if (x1 <= x0 || y1 <= y0)
				return 0;
			return (x1 - x0) * (y1 - y0);
		}

		bool Saine(const NkPlaceFenetre &p) noexcept {
			return p.valide && p.largeur >= kTailleMin && p.hauteur >= kTailleMin && p.largeur <= kTailleMax &&
				   p.hauteur <= kTailleMax && p.x > -kCoordMax && p.x < kCoordMax && p.y > -kCoordMax && p.y < kCoordMax;
		}

		int32 Borner(int32 v, int32 bas, int32 haut) noexcept {
			if (haut < bas)
				return bas;
			return v < bas ? bas : (v > haut ? haut : v);
		}

		/// Lit un entier signe ; avance `p`. Faux si aucun chiffre.
		bool LireEntier(const char *&p, int32 &v) noexcept {
			bool negatif = false;
			if (*p == '-' || *p == '+') {
				negatif = *p == '-';
				++p;
			}
			if (*p < '0' || *p > '9')
				return false;
			int64 n = 0;
			while (*p >= '0' && *p <= '9') {
				n = n * 10 + (*p - '0');
				if (n > 2000000000)
					return false;
				++p;
			}
			v = (int32)(negatif ? -n : n);
			return true;
		}

		/// « a|b|c|d » jusqu'a la fin de la valeur.
		bool LireQuatre(const char *p, int32 (&v)[4]) noexcept {
			for (int32 k = 0; k < 4; ++k) {
				if (!LireEntier(p, v[k]))
					return false;
				if (k < 3) {
					if (*p != '|')
						return false;
					++p;
				}
			}
			return *p == 0;
		}

		/// Un nom rendu sur pour un nom de fichier : lettres, chiffres, '-', '_', '.' ; le reste devient '_'.
		NkString Segment(const char *nom) noexcept {
			NkString s;
			if (nom == nullptr)
				return s;
			for (usize i = 0; nom[i] != 0 && i < 64; ++i) {
				const char c = nom[i];
				const bool garde = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
								   c == '_' || c == '.';
				s.Append(garde ? c : '_');
			}
			return s;
		}

		bool EnvPosee(const char *nom) noexcept {
			const char *v = env::GetEnvVar(nom);
			return v != nullptr && v[0] != 0 && !(v[0] == '0' && v[1] == 0);
		}

		bool EnvNonVide(const char *nom) noexcept {
			const char *v = env::GetEnvVar(nom);
			return v != nullptr && v[0] != 0;
		}

		bool DossierDeBanc() noexcept {
			return EnvNonVide("NK_PLACE_DOSSIER");
		}

		/// `--taille=` sur la ligne de commande de CE processus : l'application impose sa taille.
		bool LigneImposeTaille() noexcept {
#if defined(NK_PLACE_WIN32)
			const wchar_t *l = GetCommandLineW();
			if (l == nullptr)
				return false;
			const wchar_t *motif = L"--taille=";
			for (const wchar_t *p = l; *p != 0; ++p) {
				usize i = 0;
				while (motif[i] != 0 && p[i] == motif[i])
					++i;
				if (motif[i] == 0)
					return true;
			}
			return false;
#elif defined(__APPLE__)
			const int n = *_NSGetArgc();
			char **v = *_NSGetArgv();
			for (int i = 1; i < n; ++i)
				if (v[i] != nullptr && CommencePar(v[i], "--taille="))
					return true;
			return false;
#elif defined(__linux__)
			const int f = open("/proc/self/cmdline", O_RDONLY);
			if (f < 0)
				return false;
			char tampon[4096];
			const ssize_t n = read(f, tampon, sizeof(tampon) - 1);
			close(f);
			if (n <= 0)
				return false;
			tampon[n] = 0;
			// les arguments sont separes par des zeros
			for (ssize_t i = 0; i < n; ++i)
				if ((i == 0 || tampon[i - 1] == 0) && CommencePar(tampon + i, "--taille="))
					return true;
			return false;
#else
			return false;
#endif
		}

		uint32 EcransGeneriques(const NkWindow &w, NkPlaceEcran *out, uint32 cap) noexcept {
			const NkVector<NkDisplayInfo> liste = w.EnumerateMonitors();
			uint32 n = 0;
			for (usize i = 0; i < liste.Size() && n < cap; ++i) {
				const NkDisplayInfo &d = liste[i];
				if (d.width == 0u || d.height == 0u)
					continue;
				NkPlaceEcran &e = out[n++];
				Copier(e.nom, sizeof(e.nom), d.name);
				e.x = d.posX;
				e.y = d.posY;
				e.largeur = (int32)d.width;
				e.hauteur = (int32)d.height;
				e.tx = e.ty = e.tlargeur = e.thauteur = 0; // l'interface publique ne dit pas la zone de travail
				e.principal = d.isPrimary;
			}
			return n;
		}

	} // namespace

	const char *NkPlaceNomVerdict(NkPlaceVerdict v) noexcept {
		switch (v) {
			case NkPlaceVerdict::NK_PLACE_INTACTE:
				return "intacte";
			case NkPlaceVerdict::NK_PLACE_ECRAN_DISPARU:
				return "ecran-disparu";
			case NkPlaceVerdict::NK_PLACE_RAMENEE:
				return "ramenee";
			default:
				return "aucune";
		}
	}

	NkPlaceVerdict NkPlaceRamener(const NkPlaceFenetre &retenue, const NkPlaceEcran *ecrans, uint32 nombre,
								  NkPlaceFenetre &rendue) noexcept {
		rendue = retenue;
		uint32 valides = 0;
		for (uint32 i = 0; ecrans != nullptr && i < nombre; ++i)
			if (ecrans[i].largeur > 0 && ecrans[i].hauteur > 0)
				++valides;
		if (!Saine(retenue) || valides == 0) {
			rendue.valide = false;
			return NkPlaceVerdict::NK_PLACE_AUCUNE;
		}
		// 1. ENTIEREMENT VISIBLE sur les ecrans branches (la somme des recouvrements : deux ecrans ne se chevauchent pas,
		//    une fenetre a cheval sur deux ecrans branches reste ou l'utilisateur l'a mise).
		const int64 aire = (int64)retenue.largeur * (int64)retenue.hauteur;
		int64 vue = 0;
		for (uint32 i = 0; i < nombre; ++i) {
			const NkPlaceEcran &e = ecrans[i];
			if (e.largeur > 0 && e.hauteur > 0)
				vue += Intersection(retenue.x, retenue.y, retenue.largeur, retenue.hauteur, e.x, e.y, e.largeur, e.hauteur);
		}
		// ⚠️ LA CONTRE-EPREUVE `sans-ramener` : la place est rendue telle quelle, meme hors des ecrans. Le banc doit
		//    alors rougir sur l'ecran disparu et sur la fenetre qui deborde.
		if (vue >= aire || NkPlaceMutation("sans-ramener"))
			return NkPlaceVerdict::NK_PLACE_INTACTE;

		// 2. L'ECRAN RETENU EST-IL LA ? Par son nom systeme, puis par son rectangle (un nom peut changer d'un
		//    branchement a l'autre, pas un ecran qui reste a la meme place).
		int32 cible = -1;
		for (uint32 i = 0; i < nombre && cible < 0; ++i)
			if (ecrans[i].largeur > 0 && ecrans[i].hauteur > 0 && retenue.ecran[0] != 0 && Egaux(retenue.ecran, ecrans[i].nom))
				cible = (int32)i;
		for (uint32 i = 0; i < nombre && cible < 0 && retenue.elargeur > 0; ++i)
			if (ecrans[i].largeur > 0 && ecrans[i].x == retenue.ex && ecrans[i].y == retenue.ey &&
				ecrans[i].largeur == retenue.elargeur && ecrans[i].hauteur == retenue.ehauteur)
				cible = (int32)i;
		NkPlaceVerdict verdict = NkPlaceVerdict::NK_PLACE_RAMENEE;
		if (cible < 0) {
			// 3. IL N'EXISTE PLUS : l'ecran principal (le premier ecran valide si aucun ne se dit principal).
			verdict = NkPlaceVerdict::NK_PLACE_ECRAN_DISPARU;
			for (uint32 i = 0; i < nombre && cible < 0; ++i)
				if (ecrans[i].largeur > 0 && ecrans[i].hauteur > 0 && ecrans[i].principal)
					cible = (int32)i;
			for (uint32 i = 0; i < nombre && cible < 0; ++i)
				if (ecrans[i].largeur > 0 && ecrans[i].hauteur > 0)
					cible = (int32)i;
		}
		const NkPlaceEcran &e = ecrans[cible];
		// 4. ENTIEREMENT DANS SA ZONE DE TRAVAIL (sans la barre des taches), la taille bornee a cette zone.
		const bool zone = e.tlargeur > 0 && e.thauteur > 0;
		const int32 zx = zone ? e.tx : e.x, zy = zone ? e.ty : e.y;
		const int32 zl = zone ? e.tlargeur : e.largeur, zh = zone ? e.thauteur : e.hauteur;
		const int32 l = retenue.largeur < zl ? retenue.largeur : zl;
		const int32 h = retenue.hauteur < zh ? retenue.hauteur : zh;
		int32 x = retenue.x, y = retenue.y;
		if (verdict == NkPlaceVerdict::NK_PLACE_ECRAN_DISPARU && retenue.elargeur > 0 && retenue.ehauteur > 0) {
			// la meme place relative, sur l'ecran d'arrivee
			x = zx + (retenue.x - retenue.ex);
			y = zy + (retenue.y - retenue.ey);
		}
		rendue.x = Borner(x, zx, zx + zl - l);
		rendue.y = Borner(y, zy, zy + zh - h);
		rendue.largeur = l;
		rendue.hauteur = h;
		Copier(rendue.ecran, sizeof(rendue.ecran), e.nom);
		rendue.ex = e.x;
		rendue.ey = e.y;
		rendue.elargeur = e.largeur;
		rendue.ehauteur = e.hauteur;
		rendue.valide = true;
		return verdict;
	}

	NkString NkPlaceEcrire(const NkPlaceFenetre &p) noexcept {
		NkString s("# NKWindow : la place de cette fenetre, retenue a sa fermeture et rendue a son ouverture\n");
		s += "version=1\n";
		char nom[64];
		Copier(nom, sizeof(nom), p.ecran);
		s += "ecran=";
		s += nom;
		s += "\n";
		s += NkString::Fmtf("ecran_rect=%d|%d|%d|%d\n", (int)p.ex, (int)p.ey, (int)p.elargeur, (int)p.ehauteur);
		s += NkString::Fmtf("fenetre=%d|%d|%d|%d\n", (int)p.x, (int)p.y, (int)p.largeur, (int)p.hauteur);
		s += p.agrandie ? "agrandie=1\n" : "agrandie=0\n";
		return s;
	}

	bool NkPlaceLire(const char *texte, NkPlaceFenetre &place) noexcept {
		place = NkPlaceFenetre{};
		if (texte == nullptr)
			return false;
		bool version = false, fenetre = false;
		char ligne[256];
		const char *p = texte;
		while (*p != 0) {
			usize n = 0;
			while (*p != 0 && *p != '\n' && *p != '\r') {
				if (n + 1 < sizeof(ligne))
					ligne[n++] = *p;
				++p;
			}
			ligne[n] = 0;
			while (*p == '\n' || *p == '\r')
				++p;
			if (ligne[0] == '#' || ligne[0] == 0)
				continue;
			int32 v[4] = {0, 0, 0, 0};
			if (CommencePar(ligne, "version=")) {
				version = Egaux(ligne + 8, "1");
			} else if (CommencePar(ligne, "ecran_rect=")) {
				if (LireQuatre(ligne + 11, v)) {
					place.ex = v[0];
					place.ey = v[1];
					place.elargeur = v[2];
					place.ehauteur = v[3];
				}
			} else if (CommencePar(ligne, "ecran=")) {
				Copier(place.ecran, sizeof(place.ecran), ligne + 6);
			} else if (CommencePar(ligne, "fenetre=")) {
				if (LireQuatre(ligne + 8, v)) {
					place.x = v[0];
					place.y = v[1];
					place.largeur = v[2];
					place.hauteur = v[3];
					fenetre = true;
				}
			} else if (CommencePar(ligne, "agrandie=")) {
				place.agrandie = ligne[9] == '1';
			}
		}
		place.valide = version && fenetre;
		place.valide = Saine(place);
		return place.valide;
	}

	bool NkPlaceFenetrePrincipale(const NkWindowConfig &c) noexcept {
		return c.resizable && !c.fullscreen && !c.modal && !c.noActivate && !c.transparent &&
			   !c.alwaysOnTop && !c.clickThrough && !c.native.useExternalWindow && c.native.parentWindowHandle == 0 &&
			   !c.native.utilityWindow;
	}

	bool NkPlaceAutorisee(const NkWindowConfig &c, const char **raison) noexcept {
		const char *motif = "autorisee";
		bool oui = true;
		if (!NkPlaceFenetrePrincipale(c)) {
			oui = false;
			motif = "fenetre secondaire (externe, enfant, outil, modale, plein ecran, sans activation, transparente, "
					"toujours devant, traversee ou fixe)";
		} else if (EnvNonVide("NK_PLACE") && env::GetEnvVar("NK_PLACE")[0] == '0') {
			oui = false;
			motif = "NK_PLACE=0";
		} else if (LigneImposeTaille()) {
			oui = false;
			motif = "--taille= : l'application impose sa taille";
		} else if (!DossierDeBanc() && (EnvPosee("NK_FENETRE_CACHEE") || EnvPosee("NK_SONDE") || EnvNonVide("NK_FENETRE_TAILLE"))) {
			oui = false;
			motif = "banc ou sonde (NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE) : la place de l'utilisateur n'est ni lue "
					"ni ecrite";
		}
		if (raison != nullptr)
			*raison = motif;
		return oui;
	}

	NkString NkPlaceChemin(const NkWindowConfig &c) noexcept {
		NkString dossier;
		if (DossierDeBanc()) {
			dossier = NkString(env::GetEnvVar("NK_PLACE_DOSSIER"));
		} else {
			const NkString base = NkDirectory::GetAppDataDirectory().ToString();
			if (base.Empty())
				return NkString();
			NkString app = Segment(NkWindowNomExecutable().CStr());
			if (app.Empty())
				app = NkString("Nkentseu");
			dossier = base + "/" + app;
		}
		NkString cle = Segment(c.name.CStr());
		if (cle.Empty())
			cle = NkString("fenetre");
		return dossier + "/fenetre_" + cle + ".place";
	}

	bool NkPlaceCharger(const NkWindowConfig &c, NkPlaceFenetre &place) noexcept {
		place = NkPlaceFenetre{};
		const NkString chemin = NkPlaceChemin(c);
		if (chemin.Empty() || !NkFile::Exists(chemin.CStr()))
			return false;
		const NkString texte = NkFile::ReadAllText(NkPath(chemin));
		return NkPlaceLire(texte.CStr(), place);
	}

	bool NkPlaceEnregistrer(const NkWindowConfig &c, const NkPlaceFenetre &place) noexcept {
		// ⚠️ LA CONTRE-EPREUVE `sans-sauvegarde` : rien n'est ecrit, le banc doit rougir sur « place enregistree ».
		if (NkPlaceMutation("sans-sauvegarde") || !Saine(place))
			return false;
		const NkString chemin = NkPlaceChemin(c);
		if (chemin.Empty())
			return false;
		const NkPath fichier(chemin);
		(void)NkDirectory::CreateRecursive(fichier.GetParent());
		return NkFile::WriteAllText(fichier, NkPlaceEcrire(place));
	}

	bool NkPlaceMutation(const char *nom) noexcept {
		const char *v = env::GetEnvVar("NK_PLACE_MUTATION");
		return v != nullptr && nom != nullptr && Egaux(v, nom);
	}

	NkPlaceVerdict NkPlaceDernierVerdict() noexcept {
		return gDernierVerdict;
	}

	void NkPlaceNoterVerdict(NkPlaceVerdict v) noexcept {
		gDernierVerdict = v;
	}

	void NkPlaceRendreGenerique(NkWindow &fenetre, const NkWindowConfig &config) noexcept {
		NkPlaceNoterVerdict(NkPlaceVerdict::NK_PLACE_AUCUNE);
		if (!NkPlaceAutorisee(config))
			return;
		NkPlaceFenetre retenue;
		if (!NkPlaceCharger(config, retenue))
			return;
		NkPlaceEcran ecrans[16];
		const uint32 n = EcransGeneriques(fenetre, ecrans, 16);
		NkPlaceFenetre rendue;
		const NkPlaceVerdict v = NkPlaceRamener(retenue, ecrans, n, rendue);
		NkPlaceNoterVerdict(v);
		if (v == NkPlaceVerdict::NK_PLACE_AUCUNE)
			return;
		fenetre.SetSize((uint32)rendue.largeur, (uint32)rendue.hauteur);
		fenetre.SetPosition(rendue.x, rendue.y);
		// ⚠️ UNE FENETRE CACHEE NE S'AGRANDIT PAS ICI : `Maximize` la montrerait.
		if (rendue.agrandie && config.visible && !fenetre.IsMaximized())
			fenetre.Maximize();
	}

	void NkPlaceRetenirGenerique(NkWindow &fenetre, const NkWindowConfig &config) noexcept {
		if (!NkPlaceAutorisee(config))
			return;
		NkPlaceFenetre place;
		const bool agrandie = fenetre.IsMaximized();
		NkPlaceFenetre ancienne;
		if (agrandie && NkPlaceCharger(config, ancienne)) {
			// L'interface publique ne dit pas la taille NORMALE d'une fenetre agrandie : on garde celle de la place
			// precedente, l'etat agrandi change seul.
			place = ancienne;
		} else {
			const auto pos = fenetre.GetPosition();
			const auto taille = fenetre.GetSize();
			place.x = (int32)pos.x; // une position negative (ecran a gauche du principal) revient par le transtypage
			place.y = (int32)pos.y;
			place.largeur = (int32)taille.x;
			place.hauteur = (int32)taille.y;
		}
		const NkDisplayInfo e = fenetre.GetCurrentMonitor();
		Copier(place.ecran, sizeof(place.ecran), e.name);
		place.ex = e.posX;
		place.ey = e.posY;
		place.elargeur = (int32)e.width;
		place.ehauteur = (int32)e.height;
		place.agrandie = agrandie;
		place.valide = true;
		(void)NkPlaceEnregistrer(config, place);
	}

} // namespace nkentseu
