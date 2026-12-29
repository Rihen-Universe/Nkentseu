// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkGuiNavigation.cpp
// =============================================================================
// Description :
//   La navigation au focus, sur le releve de l'introspection. Voir
//   NkGuiNavigation.h.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "NKGui/Core/NkGuiNavigation.h"

#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiIntrospect.h"

namespace nkentseu {
	namespace nkgui {

		namespace {

			/// Ce qu'on peut viser : ce qu'on peut ACTIVER. Un libelle, une
			/// region calculee ou une mesure ne se focalisent pas.
			bool Focusable(const NkGuiNote &n) noexcept {
				if ((n.states & (NK_GUI_STATE_DISABLED | NK_GUI_STATE_EMPTY | NK_GUI_STATE_OUT_OF_VIEW)) != 0) {
					return false;
				}

				switch (n.nature) {
					case NkGuiNature::NK_GuiNature_Button:
					case NkGuiNature::NK_GuiNature_Checkbox:
					case NkGuiNature::NK_GuiNature_Element:
					case NkGuiNature::NK_GuiNature_Tab:
					case NkGuiNature::NK_GuiNature_Field:
					case NkGuiNature::NK_GuiNature_Setting:
					case NkGuiNature::NK_GuiNature_Menu_Entry:
					case NkGuiNature::NK_GuiNature_Menu:
					case NkGuiNature::NK_GuiNature_Section:
						return true;
					default:
						return false;
				}
			}

			NkVec2 Center(const NkRect &r) noexcept {
				return NkVec2{r.x + r.w * 0.5f, r.y + r.h * 0.5f};
			}

		} // namespace

		void NkGuiNavMouseMoved(NkGuiNavigation &nav) noexcept {
			nav.pilote = false;
			nav.phase = 0;
		}

		void NkGuiNavAdvance(NkGuiContext &ctx, NkGuiNavigation &nav, NkGuiNavDirection direction, bool enable,
							 bool cancel) noexcept {
			if (!nav.active) {
				return;
			}

			// Le releve est la carte de l'ecran : sans lui, rien a viser. Il se
			// remplit a partir de l'image SUIVANTE.
			if (!NkGuiIntrospectActive(ctx)) {
				NkGuiIntrospectEnable(ctx, true);
			}

			int32 count = 0;
			const NkGuiNote *notes = NkGuiIntrospectNotes(ctx, count);

			// ── Un menu ou une fenetre surgissante ouverte garde le focus pour
			//    elle : on ne navigue que dans la couche la plus haute. ──
			int32 levelTop = -1000;
			for (int32 i = 0; i < count; ++i) {
				if (Focusable(notes[i]) && notes[i].level > levelTop) {
					levelTop = notes[i].level;
				}
			}

			// ── Le focus existe-t-il encore ? ──
			const NkGuiNote *current = nullptr;
			for (int32 i = 0; i < count; ++i) {
				if (notes[i].id == nav.focus && Focusable(notes[i]) && notes[i].level == levelTop) {
					current = &notes[i];
					break;
				}
			}

			const bool request = direction != NkGuiNavDirection::NK_GuiNavDirection_None || enable;
			if (current == nullptr && request) {
				// Premier geste : on montre OU l'on est, sans encore bouger. Le
				// premier controle, en haut a gauche.
				for (int32 i = 0; i < count; ++i) {
					if (!Focusable(notes[i]) || notes[i].level != levelTop) {
						continue;
					}

					if (current == nullptr || notes[i].rect.y < current->rect.y ||
						(notes[i].rect.y == current->rect.y && notes[i].rect.x < current->rect.x)) {
						current = &notes[i];
					}
				}

				direction = NkGuiNavDirection::NK_GuiNavDirection_None;
				enable = false;
			} else if (current != nullptr && direction != NkGuiNavDirection::NK_GuiNavDirection_None) {
				// ── Le plus proche dans la direction : ecart dans l'axe + deux
				//    fois l'ecart de travers. Sans le facteur 2, « en bas » sautait
				//    a un controle lointain en diagonale plutot qu'a celui dessous. ──
				const NkVec2 c0 = Center(current->rect);
				const NkGuiNote *best = nullptr;
				float32 bestScore = 1.0e30f;

				for (int32 i = 0; i < count; ++i) {
					const NkGuiNote &n = notes[i];
					if (!Focusable(n) || n.level != levelTop || n.id == current->id) {
						continue;
					}

					const NkVec2 c = Center(n.rect);
					const float32 dx = c.x - c0.x;
					const float32 dy = c.y - c0.y;
					float32 axis = 0.f;
					float32 through = 0.f;

					switch (direction) {
						case NkGuiNavDirection::NK_GuiNavDirection_Down:
							axis = dy;
							through = dx;
							break;
						case NkGuiNavDirection::NK_GuiNavDirection_Up:
							axis = -dy;
							through = dx;
							break;
						case NkGuiNavDirection::NK_GuiNavDirection_Right:
							axis = dx;
							through = dy;
							break;
						case NkGuiNavDirection::NK_GuiNavDirection_Left:
							axis = -dx;
							through = dy;
							break;
						default:
							break;
					}

					if (axis <= 1.f) {
						continue; // pas dans la direction demandee
					}

					const float32 score = axis + 2.f * (through < 0.f ? -through : through);
					if (score < bestScore) {
						bestScore = score;
						best = &n;
					}
				}

				if (best != nullptr) {
					current = best;
				}
			}

			if (current != nullptr) {
				nav.focus = current->id;
				nav.focusRect = current->rect;
			}

			if (request) {
				nav.pilote = true;
			}

			if (!nav.pilote || nav.focus == NKGUI_ID_NONE) {
				return;
			}

			// ── Le pointeur virtuel : le controle focalise est SURVOLE ──
			ctx.input.mousePos = Center(nav.focusRect);

			// ── L'activation : viser, appuyer, relacher (trois images) ──
			if (enable && nav.phase == 0) {
				nav.phase = 1;
			}

			switch (nav.phase) {
				case 1:
					ctx.input.mouseDown[0] = false;
					nav.phase = 2;
					break;
				case 2:
					ctx.input.mouseDown[0] = true;
					nav.phase = 3;
					break;
				case 3:
					ctx.input.mouseDown[0] = false;
					nav.phase = 0;
					break;
				default:
					break;
			}

			// ── Annuler : Echap, pose une image puis relache ──
			if (nav.escapeSet) {
				ctx.input.SetKey(NkGuiKey::NK_GuiKey_Escape, false);
				nav.escapeSet = false;
			} else if (cancel) {
				ctx.input.SetKey(NkGuiKey::NK_GuiKey_Escape, true);
				nav.escapeSet = true;
			}
		}

		void NkGuiNavDraw(NkGuiContext &ctx, const NkGuiNavigation &nav) noexcept {
			if (!nav.active || !nav.pilote || nav.focus == NKGUI_ID_NONE) {
				return;
			}

			const NkRect r{nav.focusRect.x - 2.f, nav.focusRect.y - 2.f, nav.focusRect.w + 4.f, nav.focusRect.h + 4.f};
			ctx.dlOverlay.AddRect(r, ctx.theme.accent, 2.f, ctx.theme.rounding);
		}

	} // namespace nkgui
} // namespace nkentseu
