// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkWindowAudit.cpp
//
// Voir NkWindowAudit.h pour le pourquoi. Ici, le comment.
// =============================================================================

#include "NKPlatform/NkPlatformDetect.h"

#include "NKWindow/Core/NkWindowAudit.h"
#include "NKWindow/Core/NkWindowConfig.h"

#include "NKLogger/NkLog.h"

namespace nkentseu {

	namespace {

		// Les noms sont ceux des CHAMPS de NkWindowConfig, pas des paraphrases :
		// l'utilisateur doit pouvoir chercher la chaîne du journal dans son code
		// et tomber sur la ligne qu'il a écrite.
		const char *const kNames[static_cast<uint32>(NkWindowProp::NK_WindowProp_Count)] = {
			"resizable",		  "movable",		   "closable",		  "minimizable",
			"maximizable",		  "canFullscreen",	   "fullscreen",	  "modal",
			"centered",			  "dropEnabled",	   "frame",			  "hasShadow",
			"transparent",		  "visible",		   "bgColor",		  "alwaysOnTop",
			"clickThrough",		  "opacity",		   "noActivate",	  "minWidth/minHeight",
			"maxWidth/maxHeight", "screenOrientation", "respectSafeArea", "hideSystemUI",
			"lockOrientation",
		};

		// « Déjà dit » : un seul dorsal est compilé par processus, donc un
		// tableau plat par propriété suffit — le couple (propriété, plateforme)
		// est déterminé par la propriété seule.
		bool gAlreadyReported[static_cast<uint32>(NkWindowProp::NK_WindowProp_Count)] = {};

		// Les methodes refusees deja dites. Un tableau de pointeurs sur les
		// litteraux suffit : ils sont peu nombreux et vivent tout le programme.
		// ⚠️ ON COMPARE LES CHAINES, pas les pointeurs : deux litteraux identiques
		//    dans deux unites de compilation ne sont pas garantis d'etre la meme
		//    adresse, et le refus se repeterait une fois par fichier appelant.
		const char *gMethodsReported[16] = {};
		uint32 gMethCount = 0;

		void Report(NkWindowProp p, const char *platform, const char *reason) {
			const uint32 i = static_cast<uint32>(p);
			if (i >= static_cast<uint32>(NkWindowProp::NK_WindowProp_Count) || gAlreadyReported[i])
				return;
			gAlreadyReported[i] = true;
			NkLog::Instance().Warnf("[NkWindow] REFUS : NkWindowConfig::%s n'est pas tenu par le dorsal %s — %s. "
									"Le reglage a ete accepte, il n'aura AUCUN effet. "
									"Table complete : wiki/Runtime/NKWindow/Proprietes-par-dorsal.md",
									kNames[i], platform ? platform : "?", reason);
		}

		// Demandé ≠ défaut. On compare au `NkWindowConfig` par défaut plutôt qu'à
		// des constantes recopiées ici : une constante recopiée se périme le jour
		// où le défaut du struct change, et le refus se mettrait à crier sur des
		// applications qui n'ont rien demandé.
		bool IsRequested(NkWindowProp p, const NkWindowConfig &c, const NkWindowConfig &d) {
			switch (p) {
				case NkWindowProp::NK_WindowProp_Resizable:
					return c.resizable != d.resizable;
				case NkWindowProp::NK_WindowProp_Movable:
					return c.movable != d.movable;
				case NkWindowProp::NK_WindowProp_Closable:
					return c.closable != d.closable;
				case NkWindowProp::NK_WindowProp_Minimizable:
					return c.minimizable != d.minimizable;
				case NkWindowProp::NK_WindowProp_Maximizable:
					return c.maximizable != d.maximizable;
				case NkWindowProp::NK_WindowProp_Can_Fullscreen:
					return c.canFullscreen != d.canFullscreen;
				case NkWindowProp::NK_WindowProp_Fullscreen:
					return c.fullscreen != d.fullscreen;
				case NkWindowProp::NK_WindowProp_Modal:
					return c.modal != d.modal;
				case NkWindowProp::NK_WindowProp_Centered:
					return c.centered != d.centered;
				case NkWindowProp::NK_WindowProp_Drop_Enabled:
					return c.dropEnabled != d.dropEnabled;
				case NkWindowProp::NK_WindowProp_Frame:
					return c.frame != d.frame;
				case NkWindowProp::NK_WindowProp_Has_Shadow:
					return c.hasShadow != d.hasShadow;
				case NkWindowProp::NK_WindowProp_Transparent:
					return c.transparent != d.transparent;
				case NkWindowProp::NK_WindowProp_Visible:
					return c.visible != d.visible;
				case NkWindowProp::NK_WindowProp_Bg_Color:
					return c.bgColor != d.bgColor;
				case NkWindowProp::NK_WindowProp_Always_On_Top:
					return c.alwaysOnTop != d.alwaysOnTop;
				case NkWindowProp::NK_WindowProp_Click_Through:
					return c.clickThrough != d.clickThrough;
				case NkWindowProp::NK_WindowProp_Opacity:
					return c.opacity < 1.0f;
				case NkWindowProp::NK_WindowProp_No_Activate:
					return c.noActivate != d.noActivate;
				case NkWindowProp::NK_WindowProp_Min_Size:
					return c.minWidth != d.minWidth || c.minHeight != d.minHeight;
				case NkWindowProp::NK_WindowProp_Max_Size:
					return c.maxWidth != d.maxWidth || c.maxHeight != d.maxHeight;
				case NkWindowProp::NK_WindowProp_Screen_Orientation:
					return c.screenOrientation != d.screenOrientation;
				case NkWindowProp::NK_WindowProp_Respect_Safe_Area:
					return c.respectSafeArea != d.respectSafeArea;
				case NkWindowProp::NK_WindowProp_Hide_System_UI:
					return c.hideSystemUI != d.hideSystemUI;
				case NkWindowProp::NK_WindowProp_Lock_Orientation:
					return c.lockOrientation != d.lockOrientation;
				default:
					return false;
			}
		}

	} // namespace

	const char *NkWindowPropName(NkWindowProp p) {
		const uint32 i = static_cast<uint32>(p);
		return i < static_cast<uint32>(NkWindowProp::NK_WindowProp_Count) ? kNames[i] : "?";
	}

	void NkWindowRefuseMethod(const char *method, const char *platform, const char *reason) {
		if (!method)
			return;
		for (uint32 i = 0; i < gMethCount; ++i) {
			const char *a = gMethodsReported[i];
			const char *b = method;
			while (*a && *a == *b) {
				++a;
				++b;
			}
			if (*a == *b)
				return; // deja dit
		}
		if (gMethCount < 16)
			gMethodsReported[gMethCount++] = method;
		NkLog::Instance().Warnf("[NkWindow] REFUS : NkWindow::%s n'agit pas sur le dorsal %s. %s "
								"L'appel a ete accepte, il n'aura AUCUN effet. "
								"Table complete : wiki/Runtime/NKWindow/Curseur-par-dorsal.md",
								method, platform ? platform : "?", reason ? reason : "");
	}

	void NkWindowAuditConfig(const NkWindowConfig &config, const char *platform, uint64 held, uint64 withoutObject) {
		// ⚠️ La référence est un défaut CONSTRUIT, pas une copie de `config` :
		// tirer la référence de l'objet mesuré rendrait « rien n'a été demandé »
		// quelle que soit la demande.
		const NkWindowConfig defaults{};

		for (uint32 i = 0; i < static_cast<uint32>(NkWindowProp::NK_WindowProp_Count); ++i) {
			const NkWindowProp p = static_cast<NkWindowProp>(i);
			const uint64 bit = NkWindowPropBit(p);
			if (held & bit)
				continue; // le dorsal l'honore : rien à dire
			if (!IsRequested(p, config, defaults))
				continue; // valeur par défaut : l'appelant n'a rien demandé
			Report(p, platform,
				   (withoutObject & bit) ? "cette plateforme n'a pas la notion correspondante"
										 : "ce dorsal ne l'implemente pas encore");
		}
	}

	// =========================================================================
	// NkWindowAuditCurrentBackend — LA TABLE DE VERITE, EN CODE
	//
	// Un SEUL endroit declare ce que chaque dorsal tient. La table lisible
	// (wiki/Runtime/NKWindow/Proprietes-par-dorsal.md) et ce bloc doivent dire
	// la meme chose ; si l'un des deux change, l'autre est faux.
	//
	// Appele depuis NkWESystem::RegisterWindow, que TOUS les dorsaux traversent
	// dans leur `Create`. Un appel par dorsal aurait voulu douze fichiers edites
	// dont onze qu'aucune construction d'ici ne compile — et un refus qui ne
	// compile pas est un silence de plus.
	//
	// ⚠️ Ecrire une propriete dans `tenues` sans l'implementer remet le silence
	//    en place par la porte de service. Ce masque est une PROMESSE.
	// =========================================================================
	void NkWindowAuditCurrentBackend(const NkWindowConfig &config) {
		// Communs a tous les dorsaux qui ont une fenetre : le plein ecran et la
		// visibilite sont honores partout.
		constexpr uint64 kBase = NK_WPROP(NK_WindowProp_Fullscreen) | NK_WPROP(NK_WindowProp_Visible);

		// Ce qu'un appareil sans bureau n'a pas : cadre, barre de titre, bords,
		// empilement, curseur qui traverse. Une application plein ecran unique.
		constexpr uint64 kWithoutDesktop =
			NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Movable) | NK_WPROP(NK_WindowProp_Closable) |
			NK_WPROP(NK_WindowProp_Minimizable) | NK_WPROP(NK_WindowProp_Maximizable) |
			NK_WPROP(NK_WindowProp_Can_Fullscreen) | NK_WPROP(NK_WindowProp_Modal) | NK_WPROP(NK_WindowProp_Centered) |
			NK_WPROP(NK_WindowProp_Frame) | NK_WPROP(NK_WindowProp_Has_Shadow) | NK_WPROP(NK_WindowProp_Drop_Enabled) |
			NK_WPROP(NK_WindowProp_Min_Size) | NK_WPROP(NK_WindowProp_Max_Size) |
			NK_WPROP(NK_WindowProp_Always_On_Top) | NK_WPROP(NK_WindowProp_Click_Through) |
			NK_WPROP(NK_WindowProp_Opacity) | NK_WPROP(NK_WindowProp_No_Activate);

		// Ce qu'un bureau n'a pas : rotation d'ecran, barre systeme, encoche.
		constexpr uint64 kWithoutMobile =
			NK_WPROP(NK_WindowProp_Screen_Orientation) | NK_WPROP(NK_WindowProp_Respect_Safe_Area) |
			NK_WPROP(NK_WindowProp_Hide_System_UI) | NK_WPROP(NK_WindowProp_Lock_Orientation);

#if defined(NKENTSEU_FORCE_WINDOWING_NOOP_ONLY)
		NkWindowAuditConfig(config, "Noop", kBase,
							kWithoutDesktop | kWithoutMobile | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Bg_Color));

#elif defined(NKENTSEU_PLATFORM_UWP)
		NkWindowAuditConfig(config, "UWP", kBase, kWithoutDesktop | kWithoutMobile);

#elif defined(NKENTSEU_PLATFORM_XBOX)
		NkWindowAuditConfig(config, "Xbox",
							kBase | NK_WPROP(NK_WindowProp_Transparent) | NK_WPROP(NK_WindowProp_Bg_Color),
							kWithoutDesktop | kWithoutMobile);

#elif defined(NKENTSEU_PLATFORM_WINDOWS)
		// Win32 apres le correctif du 25/09 : le style DESCEND de la config, et
		// `bgColor` alimente la brosse de la classe.
		// `modal` et `canFullscreen` sont tenus depuis le 25/09 (consigne ecrite) :
		// modal desactive la fenetre parent designee et la reactive a la fermeture
		// (refus nomme s'il n'y a pas de parent) ; canFullscreen=false refuse le
		// passage plein ecran par l'UTILISATEUR sans brider SetFullscreen.
		// Plus rien n'est en silence sur ce dorsal.
		// ⚠️ `bgColor` est TENU, mais il porte une reserve que l'audit global ne
		//    sait pas exprimer : la brosse appartient a la CLASSE de fenetre. Le
		//    cas « deja enregistree avec une autre couleur » est donc refuse a son
		//    propre site, dans NkWin32Window.cpp, la ou il se constate.
		NkWindowAuditConfig(config, "Win32",
							kBase | NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Movable) |
								NK_WPROP(NK_WindowProp_Closable) | NK_WPROP(NK_WindowProp_Minimizable) |
								NK_WPROP(NK_WindowProp_Maximizable) | NK_WPROP(NK_WindowProp_Centered) |
								NK_WPROP(NK_WindowProp_Drop_Enabled) | NK_WPROP(NK_WindowProp_Frame) |
								NK_WPROP(NK_WindowProp_Has_Shadow) | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Always_On_Top) | NK_WPROP(NK_WindowProp_Click_Through) |
								NK_WPROP(NK_WindowProp_Opacity) | NK_WPROP(NK_WindowProp_No_Activate) |
								NK_WPROP(NK_WindowProp_Min_Size) | NK_WPROP(NK_WindowProp_Max_Size) |
								NK_WPROP(NK_WindowProp_Bg_Color) | NK_WPROP(NK_WindowProp_Modal) |
								NK_WPROP(NK_WindowProp_Can_Fullscreen),
							kWithoutMobile);

#elif defined(NKENTSEU_PLATFORM_MACOS)
		// Cocoa lit resizable et minimizable ; closable est pose SANS CONDITION
		// avec le cadre (le champ n'est jamais relu), donc il n'est pas promis.
		NkWindowAuditConfig(config, "Cocoa",
							kBase | NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Minimizable) |
								NK_WPROP(NK_WindowProp_Centered) | NK_WPROP(NK_WindowProp_Frame) |
								NK_WPROP(NK_WindowProp_Has_Shadow) | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Always_On_Top) | NK_WPROP(NK_WindowProp_Click_Through) |
								NK_WPROP(NK_WindowProp_Opacity),
							kWithoutMobile);

#elif defined(NKENTSEU_PLATFORM_IOS)
		NkWindowAuditConfig(config, "UIKit",
							kBase | NK_WPROP(NK_WindowProp_Transparent) | NK_WPROP(NK_WindowProp_Screen_Orientation),
							kWithoutDesktop);

#elif defined(NKENTSEU_PLATFORM_ANDROID)
		NkWindowAuditConfig(config, "Android",
							kBase | NK_WPROP(NK_WindowProp_Screen_Orientation) |
								NK_WPROP(NK_WindowProp_Respect_Safe_Area) | NK_WPROP(NK_WindowProp_Hide_System_UI) |
								NK_WPROP(NK_WindowProp_Lock_Orientation),
							kWithoutDesktop);

#elif defined(NKENTSEU_PLATFORM_HARMONYOS)
		NkWindowAuditConfig(config, "HarmonyOS",
							kBase | NK_WPROP(NK_WindowProp_Screen_Orientation) |
								NK_WPROP(NK_WindowProp_Hide_System_UI) | NK_WPROP(NK_WindowProp_Lock_Orientation),
							kWithoutDesktop);

#elif defined(NKENTSEU_WINDOWING_WAYLAND)
		// Wayland est le seul a honorer maxWidth/maxHeight. En revanche
		// xdg-shell n'a ni positionnement client (centered), ni « toujours
		// au-dessus », ni opacite par fenetre : ce sont des protocoles
		// d'extension que nous n'implementons pas.
		NkWindowAuditConfig(config, "Wayland",
							kBase | NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Frame) |
								NK_WPROP(NK_WindowProp_Transparent) | NK_WPROP(NK_WindowProp_Drop_Enabled) |
								NK_WPROP(NK_WindowProp_Click_Through) | NK_WPROP(NK_WindowProp_Min_Size) |
								NK_WPROP(NK_WindowProp_Max_Size),
							kWithoutMobile | NK_WPROP(NK_WindowProp_Centered));

#elif defined(NKENTSEU_WINDOWING_XCB)
		NkWindowAuditConfig(config, "XCB",
							kBase | NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Centered) |
								NK_WPROP(NK_WindowProp_Frame) | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Bg_Color) | NK_WPROP(NK_WindowProp_Always_On_Top) |
								NK_WPROP(NK_WindowProp_Click_Through) | NK_WPROP(NK_WindowProp_Opacity) |
								NK_WPROP(NK_WindowProp_Min_Size),
							kWithoutMobile);

#elif defined(NKENTSEU_WINDOWING_XLIB)
		NkWindowAuditConfig(config, "XLib",
							kBase | NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Centered) |
								NK_WPROP(NK_WindowProp_Frame) | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Bg_Color) | NK_WPROP(NK_WindowProp_Always_On_Top) |
								NK_WPROP(NK_WindowProp_Click_Through) | NK_WPROP(NK_WindowProp_Opacity) |
								NK_WPROP(NK_WindowProp_Min_Size),
							kWithoutMobile);

#elif defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		NkWindowAuditConfig(config, "Emscripten",
							kBase | NK_WPROP(NK_WindowProp_Transparent) | NK_WPROP(NK_WindowProp_Screen_Orientation),
							kWithoutDesktop);

#else
		NkWindowAuditConfig(config, "Noop", kBase,
							kWithoutDesktop | kWithoutMobile | NK_WPROP(NK_WindowProp_Transparent) |
								NK_WPROP(NK_WindowProp_Bg_Color));
#endif
	}

	void NkWindowRefuseOnce(NkWindowProp p, const char *platform, const char *reason) {
		Report(p, platform, reason ? reason : "non implemente");
	}

	void NkWindowAuditReset() {
		for (uint32 i = 0; i < static_cast<uint32>(NkWindowProp::NK_WindowProp_Count); ++i)
			gAlreadyReported[i] = false;
	}

} // namespace nkentseu
