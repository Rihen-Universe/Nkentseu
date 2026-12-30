/**
 * @file NkGuiWidgets.cpp
 * @brief widgets immédiats NKGui (Phase 2-3 : Button, Panel, Text).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKGui/Core/NkGuiTextUndo.h"	  // (05/11) Ctrl+Z / Ctrl+Maj+Z / Ctrl+Y des champs
#include "NKFont/NkFont.h"				  // NkFontEncodeUTF8 / CalcTextSizeX
#include "NKContainers/String/NkString.h" // NkString : parse (ToFloat) + format (Format)
#include "NKGui/Core/NkGuiIntrospect.h"	  // le releve : ce que cette trame dessine
#include "NKMath/NkFunctions.h"			  // math::NkClamp / NkRound (zéro stdlib)
#include "NKPlatform/NkEnv.h"			  // (06/12/2026) NK_BULLE_MUTATION=une-ligne
#include <cstring>

namespace nkentseu {
	namespace nkgui {

		namespace {
			// Ligne de base centrée verticalement dans un rect, pour la police active.
			float32 CenteredBaseline(const NkGuiContext &ctx, const NkRect &r) noexcept {
				return r.y + (r.h - ctx.font->LineHeight()) * 0.5f + ctx.font->Ascent();
			}

			// Début du codepoint précédent / suivant (UTF-8) — pour le caret.
			int32 PrevCharStart(const char *s, int32 pos) noexcept {
				if (pos <= 0)
					return 0;
				--pos;
				while (pos > 0 && (static_cast<unsigned char>(s[pos]) & 0xC0u) == 0x80u)
					--pos;
				return pos;
			}

			int32 NextCharStart(const char *s, int32 len, int32 pos) noexcept {
				if (pos >= len)
					return len;
				++pos;
				while (pos < len && (static_cast<unsigned char>(s[pos]) & 0xC0u) == 0x80u)
					++pos;
				return pos;
			}

			// Position de caret (octets) la plus proche d'une abscisse `targetX`
			// (relative au début du texte), en mesurant les sous-chaînes.
			int32 CaretFromX(const NkFont *face, const char *buf, int32 len, float32 targetX) noexcept {
				if (!face || targetX <= 0.f)
					return 0;
				int32 pos = 0;
				float32 prevW = 0.f;

				while (pos < len) {
					const int32 nx = NextCharStart(buf, len, pos);
					const float32 w = face->CalcTextSizeX(buf, buf + nx);
					if (w >= targetX)
						return (targetX - prevW < w - targetX) ? pos : nx;
					prevW = w;
					pos = nx;
				}

				return len;
			}
		} // namespace

		// Pré-déclarations (définitions plus bas).
		static bool TextEditField(NkGuiContext &ctx, const NkRect &field, char *buf, int32 bufSize, bool focused,
								  NkGuiInputFlags flags = NkGuiInputFlags::NK_GuiInputFlags_None,
								  int32 maxChars = -1) noexcept;
		// Popup générique (défini plus bas ; utilisé par ColorEdit pour le picker).
		static bool BeginPopupLevel(NkGuiContext &ctx, NkGuiId id, int32 level, const NkRect &rect,
									const NkRect &anchor) noexcept;
		// Frame de zone défilable (définies plus bas ; utilisées par BeginPanel).
		// `fillWidth` : en mode horizontal, l'auto-largeur remplit la LARGEUR VISIBLE
		// (pas 1e6) → le scroll H n'apparaît que si un contenu DÉPASSE réellement
		// (fenêtres). false = contenu à largeur naturelle déborde (boîte H dédiée).
		static bool BeginScrollFrame(NkGuiContext &ctx, NkGuiId id, const NkRect &area, bool horizontal,
									 bool fillWidth = false, bool withoutBar = false) noexcept;
		static void EndScrollFrame(NkGuiContext &ctx) noexcept;
		static NkGuiScrollState ScrollGet(NkGuiContext &ctx, NkGuiId id) noexcept;
		static void ScrollSet(NkGuiContext &ctx, NkGuiId id, const NkGuiScrollState &s) noexcept;

		// Hook de style : retourne true si l'APP a dessiné l'élément (défaut sauté).
		static bool StyleDraw(NkGuiContext &ctx, NkGuiStyleKind kind, const NkRect &r, NkGuiId id, const char *label,
							  bool hovered, bool active, bool selected, bool disabled, int32 value = 0) noexcept {
			if (!ctx.styleFn)
				return false;
			NkGuiStyleItem it;
			it.kind = kind;
			it.rect = r;
			it.id = id;
			it.label = label;
			it.hovered = hovered;
			it.active = active;
			it.selected = selected;
			it.disabled = disabled;
			it.value = value;
			return ctx.styleFn(ctx, it, ctx.styleUser);
		}

		// Variante pour les cibles de dock : route ctx.DL() vers l'OVERLAY le temps du
		// callback (les pastilles se dessinent au-dessus de tout, comme le défaut).
		static bool StyleDrawDockTarget(NkGuiContext &ctx, const NkRect &r, bool targeted, int32 dir) noexcept {
			if (!ctx.styleFn)
				return false;
			const int32 save = ctx.curPopupLevel;
			ctx.curPopupLevel = 0; // → ctx.DL() == dlOverlay
			const bool handled = StyleDraw(ctx, NkGuiStyleKind::NK_GuiStyleKind_Dock_Target, r, NKGUI_ID_NONE, nullptr,
										   targeted, targeted, false, false, dir);
			ctx.curPopupLevel = save;
			return handled;
		}

		const char *LabelEnd(const char *label) noexcept {
			if (!label)
				return nullptr;
			const char *p = label;
			while (*p) {
				if (p[0] == '#' && p[1] == '#')
					return p; // debut de l'identifiant : fin de la partie affichee
				++p;
			}

			return p; // pas de ## : tout est affiche
		}

#include "NKGui/Widgets/NkGuiWidgetsDragDrop.inl"	  // glisser-déposer
#include "NKGui/Widgets/NkGuiWidgetsButtons.inl"	  // fonds, textes, boutons, cases à cocher
#include "NKGui/Widgets/NkGuiWidgetsInput.inl"		  // curseurs, champs de nombre et de texte
#include "NKGui/Widgets/NkGuiWidgetsLayout.inl"		  // séparateurs, boîtes, lignes, colonnes, séparations
#include "NKGui/Widgets/NkGuiWidgetsTreesTabs.inl"	  // en-têtes repliables, arbres, sélectionnables, onglets
#include "NKGui/Widgets/NkGuiWidgetsWindow.inl"		  // panneaux et fenêtres
#include "NKGui/Widgets/NkGuiWidgetsDocking.inl"	  // ancrage des fenêtres
#include "NKGui/Widgets/NkGuiWidgetsScrollTables.inl" // zones défilables, enfants, listes, tableaux
#include "NKGui/Widgets/NkGuiWidgetsPlotsColors.inl"  // barre de progression, graphiques, couleurs
#include "NKGui/Widgets/NkGuiWidgetsPopupsMenus.inl" // images, fenêtres surgissantes, listes déroulantes, menus, bulles
	} // namespace nkgui
} // namespace nkentseu
