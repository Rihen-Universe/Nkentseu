// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkGuiIntrospect.cpp — le releve : ce que NKGui vient de dessiner.
// Critere d'acceptation : Kernel/Runtime/NKGui/INTROSPECTION.md
// =============================================================================
#include "NKGui/Core/NkGuiIntrospect.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKContainers/String/NkString.h"

#include <cstdio>  // snprintf, fopen, fwrite — PAS de formateur a marqueurs
#include <cstring> // strcmp

namespace nkentseu {
	namespace nkgui {

		namespace {

			// Copie bornee, toujours terminee. `dst` de taille `cap`.
			void CopyClamped(char *dst, int32 cap, const char *src) noexcept {
				if (!dst || cap <= 0)
					return;
				int32 i = 0;
				if (src) {
					// ⚠️ LE LIBELLE EST COUPE A `##`, comme a l'affichage. NKGui
					//    utilise la convention `Texte##identifiant` : la partie
					//    apres `##` n'est jamais peinte. Un releve qui la
					//    montrerait ferait chercher a l'ecran un texte qui n'y
					//    est pas — exactement le contraire de ce qu'on demande a
					//    cet instrument.
					for (; i < cap - 1 && src[i]; ++i) {
						if (src[i] == '#' && src[i + 1] == '#')
							break;
						dst[i] = src[i];
					}
				}

				dst[i] = '\0';
			}

			const char *const kStateNames[NK_GUI_STATE_COUNT] = {
				"grise", "coche", "selectionne", "survole", "enfonce", "ouvert", "replie", "mixte", "hors-vue", "vide",
			};

			const char *const kNatureNames[static_cast<int32>(NkGuiNature::NK_GuiNature_Count)] = {
				"inconnu", "fenetre", "panneau", "barre-menus", "menu",	   "entree", "separateur", "bouton", "case",
				"texte",   "element", "onglet",	 "champ",		"reglage", "region", "section",	   "mesure",
			};

		} // namespace

		void NkGuiIntrospectEnable(NkGuiContext &ctx, bool active) noexcept {
			ctx.introspect.active = active;
			if (!active) {
				ctx.introspect.notes.Clear();
				ctx.introspect.lost = 0;
			}
		}

		bool NkGuiIntrospectActive(const NkGuiContext &ctx) noexcept {
			return ctx.introspect.active;
		}

		void NkGuiRecord(NkGuiContext &ctx, NkGuiNature nature, NkGuiId id, const char *label, const NkRect &rect,
						 uint16 states, const char *annex) noexcept {
			if (!ctx.introspect.active)
				return; // C5 : eteint = rien d'observable, un test de booleen
			if (static_cast<int32>(ctx.introspect.notes.Size()) >= NkGuiIntrospect::Max) {
				++ctx.introspect.lost; // ⚠️ ca se compte, et l'en-tete le dit
				return;
			}

			// ⚠️ LE MARQUAGE DE L'INVISIBLE — C'EST LE CRITERE C2, ET C'EST ICI
			//    QU'IL SE JOUE. `UiRects` REFUSAIT de publier ce qui n'etait pas
			//    visible ; le releve confondait alors « absent » et « invisible »,
			//    et un controle cable mais jamais peint restait indetectable. On
			//    note TOUJOURS, et on MARQUE.
			//    Le hors-vue se juge sur la vue, pas sur un panneau : un panneau
			//    peut legitimement deborder et se faire rogner, alors qu'un
			//    rectangle entierement dehors n'a aucune chance d'etre vu.
			// ⚠️ SAUF POUR `Mesure` : quatre nombres qui ne sont pas une
			//    geometrie ne se jugent pas comme une geometrie. Un zoom de 1 et un
			//    deplacement nul sortiraient « vide,hors-vue » — une fausse alerte,
			//    et une fausse alerte apprend a ne plus lire l'instrument.
			uint16 e = states;
			if (nature != NkGuiNature::NK_GuiNature_Measure) {
				if (rect.w <= 0.f || rect.h <= 0.f)
					e |= NK_GUI_STATE_EMPTY;
				const float32 vw = static_cast<float32>(ctx.viewW);
				const float32 vh = static_cast<float32>(ctx.viewH);
				if (vw > 0.f && vh > 0.f &&
					(rect.x + rect.w <= 0.f || rect.y + rect.h <= 0.f || rect.x >= vw || rect.y >= vh))
					e |= NK_GUI_STATE_OUT_OF_VIEW;
			}

			NkGuiNote n;
			n.id = id;
			n.nature = nature;
			n.states = e;
			// `curPopupLevel` vaut -1 sur la couche principale, 0..N dans un
			// popup : c'est deja la profondeur d'imbrication qu'on veut lire, et
			// elle ne se recalcule pas.
			n.level = static_cast<int16>(ctx.curPopupLevel);
			n.rect = rect;
			CopyClamped(n.label, NkGuiNote::LabelMax, label);
			CopyClamped(n.annex, NkGuiNote::AnnexMax, annex);
			ctx.introspect.notes.PushBack(n);
		}

		void NkGuiRecordMeasure(NkGuiContext &ctx, const char *key, float32 a, float32 b, float32 c,
								float32 d) noexcept {
			if (!ctx.introspect.active)
				return;
			NkGuiRecord(ctx, NkGuiNature::NK_GuiNature_Measure, NkGuiHashStr(key ? key : ""), key, {a, b, c, d},
						NK_GUI_STATE_NONE);
			NkGuiIntrospectCler(ctx, key);
		}

		void NkGuiIntrospectCler(NkGuiContext &ctx, const char *key) noexcept {
			if (!ctx.introspect.active || ctx.introspect.notes.Empty())
				return;
			NkGuiNote &n = ctx.introspect.notes[ctx.introspect.notes.Size() - 1];
			CopyClamped(n.key, NkGuiNote::KeyMax, key);
		}

		const NkGuiNote *NkGuiIntrospectFindKey(const NkGuiContext &ctx, const char *key) noexcept {
			if (!key)
				return nullptr;
			const int32 n = static_cast<int32>(ctx.introspect.notes.Size());
			for (int32 i = 0; i < n; ++i) {
				const NkGuiNote &no = ctx.introspect.notes[static_cast<uint32>(i)];
				if (std::strcmp(no.key, key) == 0)
					return &no;
			}

			return nullptr;
		}

		const NkGuiNote *NkGuiIntrospectNotes(const NkGuiContext &ctx, int32 &count) noexcept {
			count = static_cast<int32>(ctx.introspect.notes.Size());
			return count > 0 ? &ctx.introspect.notes[0] : nullptr;
		}

		const NkGuiNote *NkGuiIntrospectFind(const NkGuiContext &ctx, const char *label, NkGuiNature nature) noexcept {
			if (!label)
				return nullptr;
			const int32 n = static_cast<int32>(ctx.introspect.notes.Size());
			for (int32 i = 0; i < n; ++i) {
				const NkGuiNote &no = ctx.introspect.notes[static_cast<uint32>(i)];
				if (nature != NkGuiNature::NK_GuiNature_Count && no.nature != nature)
					continue;
				if (std::strcmp(no.label, label) == 0)
					return &no;
			}

			return nullptr;
		}

		const char *NkGuiNatureName(NkGuiNature nature) noexcept {
			const int32 i = static_cast<int32>(nature);
			if (i < 0 || i >= static_cast<int32>(NkGuiNature::NK_GuiNature_Count))
				return "inconnu";
			return kNatureNames[i];
		}

		int32 NkGuiStatesText(uint16 states, char *buf, int32 capacity) noexcept {
			if (!buf || capacity <= 0)
				return 0;
			int32 n = 0;
			for (int32 b = 0; b < NK_GUI_STATE_COUNT; ++b) {
				if (!(states & (1u << b)))
					continue;
				const char *name = kStateNames[b];
				if (n > 0 && n < capacity - 1)
					buf[n++] = ',';
				for (int32 k = 0; name[k] && n < capacity - 1; ++k)
					buf[n++] = name[k];
			}

			if (n == 0) {
				// ⚠️ « normal » PLUTOT QU'UNE COLONNE VIDE. Une colonne vide se
				//    lit comme une donnee manquante ; ici c'est une donnee
				//    presente qui vaut « aucun etat particulier ».
				const char *name = "normal";
				for (int32 k = 0; name[k] && n < capacity - 1; ++k)
					buf[n++] = name[k];
			}

			buf[n] = '\0';
			return n;
		}

		bool NkGuiIntrospectWrite(const NkGuiContext &ctx, const char *path, bool always) noexcept {
			if (!ctx.introspect.active || !path || !*path)
				return false;

			// ── Construction du texte, par snprintf sur des champs SIMPLES ─────
			// Le libelle, lui, est ecrit tel quel : il peut contenir n'importe
			// quoi, accolades comprises.
			NkString output;
			char buffer[256];
			char statesTxt[192];

			const int32 n = static_cast<int32>(ctx.introspect.notes.Size());
			int32 nOutsideView = 0, nEmpty = 0;

			for (int32 i = 0; i < n; ++i) {
				const uint16 e = ctx.introspect.notes[static_cast<uint32>(i)].states;
				if (e & NK_GUI_STATE_OUT_OF_VIEW)
					++nOutsideView;
				if (e & NK_GUI_STATE_EMPTY)
					++nEmpty;
			}

			// ⚠️ L'EN-TETE COMPTE, ET C'EST LE CRITERE C1. « 0 controle » doit se
			//    lire comme un VERDICT, pas comme un fichier qu'on soupconne
			//    tronque. C'est la difference entre « l'application ne montre
			//    rien » et « l'application montre autre chose que prevu » —
			//    personne n'a su la faire pendant trois etapes.
			snprintf(buffer, sizeof(buffer),
					 "# NKGui introspection : %d controle(s), %d hors-vue, %d degenere(s), %d perdue(s)\n"
					 "# vue %dx%d\n"
					 "# nature niveau rect=[x y w h] etats id \"libelle\" [annexe] {cle}\n",
					 n, nOutsideView, nEmpty, ctx.introspect.lost, ctx.viewW, ctx.viewH);
			output.Append(buffer);

			for (int32 i = 0; i < n; ++i) {
				const NkGuiNote &no = ctx.introspect.notes[static_cast<uint32>(i)];
				NkGuiStatesText(no.states, statesTxt, static_cast<int32>(sizeof(statesTxt)));
				snprintf(buffer, sizeof(buffer), "%-11s n%-3d [%7.1f %7.1f %7.1f %7.1f] %-24s 0x%08x \"",
						 NkGuiNatureName(no.nature), static_cast<int>(no.level), no.rect.x, no.rect.y, no.rect.w,
						 no.rect.h, statesTxt, static_cast<unsigned>(no.id));
				output.Append(buffer);
				output.Append(no.label); // ⚠️ tel quel : jamais a travers un format
				output.Append("\"");
				if (no.annex[0]) {
					output.Append(" [");
					output.Append(no.annex);
					output.Append("]");
				}

				if (no.key[0]) {
					output.Append(" {");
					output.Append(no.key);
					output.Append("}");
				}

				output.Append("\n");
			}

			// ── N'ecrire que si ca a change ───────────────────────────────────
			static NkString previous;
			if (!always && previous.Size() == output.Size() &&
				std::strcmp(previous.Data() ? previous.Data() : "", output.Data() ? output.Data() : "") == 0)
				return true;
			previous = output;

			// ⚠️ fwrite, PAS un formateur : cf. l'avertissement de l'en-tete.
			//    NKGui ne depend pas de NKFileSystem et n'a pas a en dependre
			//    pour ecrire un releve de diagnostic — ajouter une dependance de
			//    module pour un fopen serait payer cher une ligne.
			FILE *f = std::fopen(path, "wb");
			if (!f)
				return false;
			const char *d = output.Data();
			const usize size = d ? output.Size() : 0;
			const bool ok = (size == 0) || (std::fwrite(d, 1, size, f) == size);
			std::fclose(f);
			return ok;
		}

	} // namespace nkgui
} // namespace nkentseu
