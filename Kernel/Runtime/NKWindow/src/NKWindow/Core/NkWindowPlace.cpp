// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWindowPlace.cpp — voir NkWindowPlace.h pour le pourquoi (21/12/2026).
// Sans la bibliotheque standard : copies, comparaisons et lectures de nombres a la main, env::GetEnvVar.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"
#include "NKPlatform/NkEnv.h"
#include "NKWindow/Core/NkWindowPlace.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowIdentity.h"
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
		constexpr int32 kSizeMin = 64;
		constexpr int32 kSizeMax = 100000;

		NkPlaceVerdict gLastVerdict = NkPlaceVerdict::NK_PlaceVerdict_None;

		void Copy(char *dst, usize cap, const char *src) noexcept {
			if (dst == nullptr || cap == 0)
				return;
			usize i = 0;
			if (src != nullptr)
				for (; src[i] != 0 && i + 1 < cap; ++i)
					dst[i] = (src[i] == '\n' || src[i] == '\r') ? '_' : src[i]; // une ligne de fichier reste une ligne
			dst[i] = 0;
		}

		bool AllEqual(const char *a, const char *b) noexcept {
			if (a == nullptr || b == nullptr)
				return false;
			usize i = 0;
			for (; a[i] != 0 && b[i] != 0; ++i)
				if (a[i] != b[i])
					return false;
			return a[i] == b[i];
		}

		bool StartsWith(const char *s, const char *start) noexcept {
			usize i = 0;
			for (; start[i] != 0; ++i)
				if (s[i] != start[i])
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

		bool Healthy(const NkPlaceWindow &p) noexcept {
			return p.valid && p.width >= kSizeMin && p.height >= kSizeMin && p.width <= kSizeMax &&
				   p.height <= kSizeMax && p.x > -kCoordMax && p.x < kCoordMax && p.y > -kCoordMax && p.y < kCoordMax;
		}

		int32 Clamp(int32 v, int32 bottom, int32 top) noexcept {
			if (top < bottom)
				return bottom;
			return v < bottom ? bottom : (v > top ? top : v);
		}

		/// Lit un entier signe ; avance `p`. Faux si aucun chiffre.
		bool ReadInteger(const char *&p, int32 &v) noexcept {
			bool negative = false;
			if (*p == '-' || *p == '+') {
				negative = *p == '-';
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
			v = (int32)(negative ? -n : n);
			return true;
		}

		/// « a|b|c|d » jusqu'a la fin de la valeur.
		bool ReadFour(const char *p, int32 (&v)[4]) noexcept {
			for (int32 k = 0; k < 4; ++k) {
				if (!ReadInteger(p, v[k]))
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
		NkString Segment(const char *name) noexcept {
			NkString s;
			if (name == nullptr)
				return s;
			for (usize i = 0; name[i] != 0 && i < 64; ++i) {
				const char c = name[i];
				const bool guard = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
								   c == '-' || c == '_' || c == '.';
				s.Append(guard ? c : '_');
			}
			return s;
		}

		bool EnvIsSet(const char *name) noexcept {
			const char *v = env::GetEnvVar(name);
			return v != nullptr && v[0] != 0 && !(v[0] == '0' && v[1] == 0);
		}

		bool EnvNotEmpty(const char *name) noexcept {
			const char *v = env::GetEnvVar(name);
			return v != nullptr && v[0] != 0;
		}

		bool BenchFolder() noexcept {
			return EnvNotEmpty("NK_PLACE_DOSSIER");
		}

		/// `--taille=` sur la ligne de commande de CE processus : l'application impose sa taille.
		bool LineImposesSize() noexcept {
#if defined(NK_PLACE_WIN32)
			const wchar_t *l = GetCommandLineW();
			if (l == nullptr)
				return false;
			const wchar_t *pattern = L"--taille=";
			for (const wchar_t *p = l; *p != 0; ++p) {
				usize i = 0;
				while (pattern[i] != 0 && p[i] == pattern[i])
					++i;
				if (pattern[i] == 0)
					return true;
			}
			return false;
#elif defined(__APPLE__)
			const int n = *_NSGetArgc();
			char **v = *_NSGetArgv();
			for (int i = 1; i < n; ++i)
				if (v[i] != nullptr && StartsWith(v[i], "--taille="))
					return true;
			return false;
#elif defined(__linux__)
			const int f = open("/proc/self/cmdline", O_RDONLY);
			if (f < 0)
				return false;
			char buffer[4096];
			const ssize_t n = read(f, buffer, sizeof(buffer) - 1);
			close(f);
			if (n <= 0)
				return false;
			buffer[n] = 0;
			// les arguments sont separes par des zeros
			for (ssize_t i = 0; i < n; ++i)
				if ((i == 0 || buffer[i - 1] == 0) && StartsWith(buffer + i, "--taille="))
					return true;
			return false;
#else
			return false;
#endif
		}

		uint32 GenericScreens(const NkWindow &w, NkPlaceScreen *out, uint32 cap) noexcept {
			const NkVector<NkDisplayInfo> list = w.EnumerateMonitors();
			uint32 n = 0;
			for (usize i = 0; i < list.Size() && n < cap; ++i) {
				const NkDisplayInfo &d = list[i];
				if (d.width == 0u || d.height == 0u)
					continue;
				NkPlaceScreen &e = out[n++];
				Copy(e.name, sizeof(e.name), d.name);
				e.x = d.posX;
				e.y = d.posY;
				e.width = (int32)d.width;
				e.height = (int32)d.height;
				e.tx = e.ty = e.twidth = e.theight = 0; // l'interface publique ne dit pas la zone de travail
				e.main = d.isPrimary;
			}
			return n;
		}

	} // namespace

	const char *NkPlaceVerdictName(NkPlaceVerdict v) noexcept {
		switch (v) {
			case NkPlaceVerdict::NK_PlaceVerdict_Intact:
				return "intacte";
			case NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone:
				return "ecran-disparu";
			case NkPlaceVerdict::NK_PlaceVerdict_Restored:
				return "ramenee";
			default:
				return "aucune";
		}
	}

	NkPlaceVerdict NkPlaceRestore(const NkPlaceWindow &retained, const NkPlaceScreen *screens, uint32 count,
								  NkPlaceWindow &returned) noexcept {
		returned = retained;
		uint32 valid = 0;
		for (uint32 i = 0; screens != nullptr && i < count; ++i)
			if (screens[i].width > 0 && screens[i].height > 0)
				++valid;
		if (!Healthy(retained) || valid == 0) {
			returned.valid = false;
			return NkPlaceVerdict::NK_PlaceVerdict_None;
		}
		// 1. ENTIEREMENT VISIBLE sur les ecrans branches (la somme des recouvrements : deux ecrans ne se chevauchent
		// pas,
		//    une fenetre a cheval sur deux ecrans branches reste ou l'utilisateur l'a mise).
		const int64 area = (int64)retained.width * (int64)retained.height;
		int64 view = 0;
		for (uint32 i = 0; i < count; ++i) {
			const NkPlaceScreen &e = screens[i];
			if (e.width > 0 && e.height > 0)
				view +=
					Intersection(retained.x, retained.y, retained.width, retained.height, e.x, e.y, e.width, e.height);
		}
		// ⚠️ LA CONTRE-EPREUVE `sans-ramener` : la place est rendue telle quelle, meme hors des ecrans. Le banc doit
		//    alors rougir sur l'ecran disparu et sur la fenetre qui deborde.
		if (view >= area || NkPlaceMutation("sans-ramener"))
			return NkPlaceVerdict::NK_PlaceVerdict_Intact;

		// 2. L'ECRAN RETENU EST-IL LA ? Par son nom systeme, puis par son rectangle (un nom peut changer d'un
		//    branchement a l'autre, pas un ecran qui reste a la meme place).
		int32 target = -1;
		for (uint32 i = 0; i < count && target < 0; ++i)
			if (screens[i].width > 0 && screens[i].height > 0 && retained.screen[0] != 0 &&
				AllEqual(retained.screen, screens[i].name))
				target = (int32)i;
		for (uint32 i = 0; i < count && target < 0 && retained.ewidth > 0; ++i)
			if (screens[i].width > 0 && screens[i].x == retained.ex && screens[i].y == retained.ey &&
				screens[i].width == retained.ewidth && screens[i].height == retained.eheight)
				target = (int32)i;
		NkPlaceVerdict verdict = NkPlaceVerdict::NK_PlaceVerdict_Restored;
		if (target < 0) {
			// 3. IL N'EXISTE PLUS : l'ecran principal (le premier ecran valide si aucun ne se dit principal).
			verdict = NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone;
			for (uint32 i = 0; i < count && target < 0; ++i)
				if (screens[i].width > 0 && screens[i].height > 0 && screens[i].main)
					target = (int32)i;
			for (uint32 i = 0; i < count && target < 0; ++i)
				if (screens[i].width > 0 && screens[i].height > 0)
					target = (int32)i;
		}
		const NkPlaceScreen &e = screens[target];
		// 4. ENTIEREMENT DANS SA ZONE DE TRAVAIL (sans la barre des taches), la taille bornee a cette zone.
		const bool zone = e.twidth > 0 && e.theight > 0;
		const int32 zx = zone ? e.tx : e.x, zy = zone ? e.ty : e.y;
		const int32 zl = zone ? e.twidth : e.width, zh = zone ? e.theight : e.height;
		const int32 l = retained.width < zl ? retained.width : zl;
		const int32 h = retained.height < zh ? retained.height : zh;
		int32 x = retained.x, y = retained.y;
		if (verdict == NkPlaceVerdict::NK_PlaceVerdict_Screen_Gone && retained.ewidth > 0 && retained.eheight > 0) {
			// la meme place relative, sur l'ecran d'arrivee
			x = zx + (retained.x - retained.ex);
			y = zy + (retained.y - retained.ey);
		}
		returned.x = Clamp(x, zx, zx + zl - l);
		returned.y = Clamp(y, zy, zy + zh - h);
		returned.width = l;
		returned.height = h;
		Copy(returned.screen, sizeof(returned.screen), e.name);
		returned.ex = e.x;
		returned.ey = e.y;
		returned.ewidth = e.width;
		returned.eheight = e.height;
		returned.valid = true;
		return verdict;
	}

	NkString NkPlaceWrite(const NkPlaceWindow &p) noexcept {
		NkString s("# NKWindow : la place de cette fenetre, retenue a sa fermeture et rendue a son ouverture\n");
		s += "version=1\n";
		char name[64];
		Copy(name, sizeof(name), p.screen);
		s += "ecran=";
		s += name;
		s += "\n";
		s += NkString::Fmtf("ecran_rect=%d|%d|%d|%d\n", (int)p.ex, (int)p.ey, (int)p.ewidth, (int)p.eheight);
		s += NkString::Fmtf("fenetre=%d|%d|%d|%d\n", (int)p.x, (int)p.y, (int)p.width, (int)p.height);
		s += p.maximized ? "agrandie=1\n" : "agrandie=0\n";
		return s;
	}

	bool NkPlaceRead(const char *text, NkPlaceWindow &place) noexcept {
		place = NkPlaceWindow{};
		if (text == nullptr)
			return false;
		bool version = false, window = false;
		char line[256];
		const char *p = text;
		while (*p != 0) {
			usize n = 0;
			while (*p != 0 && *p != '\n' && *p != '\r') {
				if (n + 1 < sizeof(line))
					line[n++] = *p;
				++p;
			}
			line[n] = 0;
			while (*p == '\n' || *p == '\r')
				++p;
			if (line[0] == '#' || line[0] == 0)
				continue;
			int32 v[4] = {0, 0, 0, 0};
			if (StartsWith(line, "version=")) {
				version = AllEqual(line + 8, "1");
			} else if (StartsWith(line, "ecran_rect=")) {
				if (ReadFour(line + 11, v)) {
					place.ex = v[0];
					place.ey = v[1];
					place.ewidth = v[2];
					place.eheight = v[3];
				}
			} else if (StartsWith(line, "ecran=")) {
				Copy(place.screen, sizeof(place.screen), line + 6);
			} else if (StartsWith(line, "fenetre=")) {
				if (ReadFour(line + 8, v)) {
					place.x = v[0];
					place.y = v[1];
					place.width = v[2];
					place.height = v[3];
					window = true;
				}
			} else if (StartsWith(line, "agrandie=")) {
				place.maximized = line[9] == '1';
			}
		}
		place.valid = version && window;
		place.valid = Healthy(place);
		return place.valid;
	}

	bool NkPlaceMainWindow(const NkWindowConfig &c) noexcept {
		return c.resizable && !c.fullscreen && !c.modal && !c.noActivate && !c.transparent && !c.alwaysOnTop &&
			   !c.clickThrough && !c.native.useExternalWindow && c.native.parentWindowHandle == 0 &&
			   !c.native.utilityWindow;
	}

	bool NkPlaceAllowed(const NkWindowConfig &c, const char **reason) noexcept {
		const char *cause = "autorisee";
		bool yes = true;
		if (!NkPlaceMainWindow(c)) {
			yes = false;
			cause = "fenetre secondaire (externe, enfant, outil, modale, plein ecran, sans activation, transparente, "
					"toujours devant, traversee ou fixe)";
		} else if (EnvNotEmpty("NK_PLACE") && env::GetEnvVar("NK_PLACE")[0] == '0') {
			yes = false;
			cause = "NK_PLACE=0";
		} else if (LineImposesSize()) {
			yes = false;
			cause = "--taille= : l'application impose sa taille";
		} else if (!BenchFolder() &&
				   (EnvIsSet("NK_FENETRE_CACHEE") || EnvIsSet("NK_SONDE") || EnvNotEmpty("NK_FENETRE_TAILLE"))) {
			yes = false;
			cause = "banc ou sonde (NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE) : la place de l'utilisateur n'est "
					"ni lue "
					"ni ecrite";
		}
		if (reason != nullptr)
			*reason = cause;
		return yes;
	}

	NkString NkPlacePath(const NkWindowConfig &c) noexcept {
		NkString folder;
		if (BenchFolder()) {
			folder = NkString(env::GetEnvVar("NK_PLACE_DOSSIER"));
		} else {
			const NkString base = NkDirectory::GetAppDataDirectory().ToString();
			if (base.Empty())
				return NkString();
			NkString app = Segment(NkWindowExecutableName().CStr());
			if (app.Empty())
				app = NkString("Nkentseu");
			folder = base + "/" + app;
		}
		NkString key = Segment(c.name.CStr());
		if (key.Empty())
			key = NkString("fenetre");
		return folder + "/fenetre_" + key + ".place";
	}

	bool NkPlaceLoad(const NkWindowConfig &c, NkPlaceWindow &place) noexcept {
		place = NkPlaceWindow{};
		const NkString path = NkPlacePath(c);
		if (path.Empty() || !NkFile::Exists(path.CStr()))
			return false;
		const NkString text = NkFile::ReadAllText(NkPath(path));
		return NkPlaceRead(text.CStr(), place);
	}

	bool NkPlaceSave(const NkWindowConfig &c, const NkPlaceWindow &place) noexcept {
		// ⚠️ LA CONTRE-EPREUVE `sans-sauvegarde` : rien n'est ecrit, le banc doit rougir sur « place enregistree ».
		if (NkPlaceMutation("sans-sauvegarde") || !Healthy(place))
			return false;
		const NkString path = NkPlacePath(c);
		if (path.Empty())
			return false;
		const NkPath file(path);
		(void)NkDirectory::CreateRecursive(file.GetParent());
		return NkFile::WriteAllText(file, NkPlaceWrite(place));
	}

	bool NkPlaceMutation(const char *name) noexcept {
		const char *v = env::GetEnvVar("NK_PLACE_MUTATION");
		return v != nullptr && name != nullptr && AllEqual(v, name);
	}

	NkPlaceVerdict NkPlaceLastVerdict() noexcept {
		return gLastVerdict;
	}

	void NkPlaceRecordVerdict(NkPlaceVerdict v) noexcept {
		gLastVerdict = v;
	}

	void NkPlaceReturnGeneric(NkWindow &window, const NkWindowConfig &config) noexcept {
		NkPlaceRecordVerdict(NkPlaceVerdict::NK_PlaceVerdict_None);
		if (!NkPlaceAllowed(config))
			return;
		NkPlaceWindow retained;
		if (!NkPlaceLoad(config, retained))
			return;
		NkPlaceScreen screens[16];
		const uint32 n = GenericScreens(window, screens, 16);
		NkPlaceWindow returned;
		const NkPlaceVerdict v = NkPlaceRestore(retained, screens, n, returned);
		NkPlaceRecordVerdict(v);
		if (v == NkPlaceVerdict::NK_PlaceVerdict_None)
			return;
		window.SetSize((uint32)returned.width, (uint32)returned.height);
		window.SetPosition(returned.x, returned.y);
		// ⚠️ UNE FENETRE CACHEE NE S'AGRANDIT PAS ICI : `Maximize` la montrerait.
		if (returned.maximized && config.visible && !window.IsMaximized())
			window.Maximize();
	}

	void NkPlaceRetainGeneric(NkWindow &window, const NkWindowConfig &config) noexcept {
		if (!NkPlaceAllowed(config))
			return;
		NkPlaceWindow place;
		const bool maximized = window.IsMaximized();
		NkPlaceWindow old;
		if (maximized && NkPlaceLoad(config, old)) {
			// L'interface publique ne dit pas la taille NORMALE d'une fenetre agrandie : on garde celle de la place
			// precedente, l'etat agrandi change seul.
			place = old;
		} else {
			const auto pos = window.GetPosition();
			const auto size = window.GetSize();
			place.x = (int32)pos.x; // une position negative (ecran a gauche du principal) revient par le transtypage
			place.y = (int32)pos.y;
			place.width = (int32)size.x;
			place.height = (int32)size.y;
		}
		const NkDisplayInfo e = window.GetCurrentMonitor();
		Copy(place.screen, sizeof(place.screen), e.name);
		place.ex = e.posX;
		place.ey = e.posY;
		place.ewidth = (int32)e.width;
		place.eheight = (int32)e.height;
		place.maximized = maximized;
		place.valid = true;
		(void)NkPlaceSave(config, place);
	}

} // namespace nkentseu
