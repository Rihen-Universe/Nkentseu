/**
 * @file NkGuiInteraction.h
 * @brief Ce qui s'exécute dans un document `.nkgui` : l'état d'apparence, les comportements et leurs actions.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-interaction.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIINTERACTION_H__
#define __NKENTSEU_NKGUI_NKGUIINTERACTION_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/String/NkStringAlgorithms.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKGui/Doc/NkGuiGraph.h" // le Blueprint nodal, compile vers le script
#include "NKGui/Doc/NkGuiBuilder.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKSerialization/NkGui/NkGuiArchive.h"

namespace nkentseu {
	namespace nkgui {

		// =====================================================================
		//  LES CINQ ETATS (six graphies) -- la liste fermee du 2026-08-27
		// =====================================================================
		/**
		 * @enum NkGuiAppState
		 * @brief État d'apparence d'un widget du document : Normal, Hover, Pressed, Focus, FocusVisible, Disabled.
		 */
		enum class NkGuiAppState : uint8 {
			NK_GuiAppState_Normal = 0, ///< État au repos.
			NK_GuiAppState_Hover, ///< État survolé.
			NK_GuiAppState_Pressed, ///< État enfoncé.
			NK_GuiAppState_Focus, ///< État focalisé.
			NK_GuiAppState_Focus_Visible, ///< Focus à montrer (atteint au clavier).
			NK_GuiAppState_Disabled, ///< État désactivé.
			NK_GuiAppState_Count ///< Nombre d'états.
		};
		/// @brief Nombre d'états, sous forme d'entier.
		static constexpr uint32 kNkGuiStateCount = (uint32)NkGuiAppState::NK_GuiAppState_Count;

		/**
		 * @fn NkGuiStateName
		 * @brief Le nom d'un état, pour les traces et les relevés.
		 * @param e L'état.
		 * @return Son nom, une chaîne statique.
		 */
		inline const char *NkGuiStateName(NkGuiAppState e) noexcept {
			switch (e) {
				case NkGuiAppState::NK_GuiAppState_Normal:
					return "Normal";
				case NkGuiAppState::NK_GuiAppState_Hover:
					return "Hover";
				case NkGuiAppState::NK_GuiAppState_Pressed:
					return "Pressed";
				case NkGuiAppState::NK_GuiAppState_Focus:
					return "Focus";
				case NkGuiAppState::NK_GuiAppState_Focus_Visible:
					return "FocusVisible";
				case NkGuiAppState::NK_GuiAppState_Disabled:
					return "Disabled";
				default:
					return "?";
			}
		}

		/**
		 * @fn NkGuiStateFromLexeme
		 * @brief L'etat nomme dans `$state`, qui porte la PARENTHESE telle qu'ecrite :
		 * `(Hover)`, `(  Normal  )`. Une absence de `$state` vaut `Normal` --
		 * `appearance { }` et `appearance(Normal) { }` sont le meme etat, le
		 * fichier 10 du corpus le tranche.
		 * @param lex Le lexème, parenthèse comprise (« (Hover) ») ; vide : Normal.
		 * @return L'état reconnu.
		 */
		inline NkGuiAppState NkGuiStateFromLexeme(NkStringView lex) noexcept {
			if (lex.Size() == 0)
				return NkGuiAppState::NK_GuiAppState_Normal;
			// FocusVisible AVANT Focus : « Focus » est un prefixe de l'autre, et
			// chercher le court d'abord rendrait `Focus` pour `(FocusVisible)`.
			static const char *kNames[] = {"FocusVisible", "Disabled", "Pressed", "Hover", "Focus", "Normal"};
			static const NkGuiAppState kVals[] = {
				NkGuiAppState::NK_GuiAppState_Focus_Visible, NkGuiAppState::NK_GuiAppState_Disabled,
				NkGuiAppState::NK_GuiAppState_Pressed,		 NkGuiAppState::NK_GuiAppState_Hover,
				NkGuiAppState::NK_GuiAppState_Focus,		 NkGuiAppState::NK_GuiAppState_Normal};
			for (uint32 k = 0; k < 6u; ++k) {
				const char *m = kNames[k];
				uint32 lm = 0;
				while (m[lm])
					++lm;
				for (uint32 i = 0; i + lm <= (uint32)lex.Size(); ++i) {
					bool ok = true;
					for (uint32 j = 0; j < lm; ++j)
						if (lex.Data()[i + j] != m[j]) {
							ok = false;
							break;
						}
					if (ok)
						return kVals[k];
				}
			}
			return NkGuiAppState::NK_GuiAppState_Normal;
		}

		// =====================================================================
		//  UNE COULEUR DU DOCUMENT
		// =====================================================================
		/**
		 * @fn NkGuiColorFromLexeme
		 * @brief `#RRGGBB` ou `#RRGGBBAA`, et rien d'autre (`NkGuiValueKind::Color`).
		 * Le `#` est retire puis la conversion passe par `NkParseHex`, celui de
		 * NKContainers -- je n'en ecris pas un second.
		 * 🔴 CETTE FONCTION ÉTAIT UN SECOND ANALYSEUR (corrigé le 27/09). Elle
		 *    lisait la même syntaxe que `NkGuiColor` du monteur, par un autre
		 *    chemin : `NkParseHex` et des décalages écrits à la main contre
		 *    `NkColorF::FromHex`. Les deux s'accordaient ; **rien ne les y
		 *    obligeait**, et il a suffi que P1 ajoute `@nom` pour que la question
		 *    devienne « où faut-il l'ajouter ? ». La réponse n'est jamais
		 *    « dans les deux ».
		 *
		 *    Elle garde son nom parce que trois appelants l'emploient, et parce
		 *    que le nom dit ce qu'elle fait. Elle ne garde pas son corps.
		 * @param lex Le lexème de couleur.
		 * @param out Reçoit la couleur.
		 * @return Le résultat de NkGuiColor : faux si le lexème ne se lit pas.
		 */
		inline bool NkGuiColorFromLexeme(NkStringView lex, NkColor &out) noexcept {
			return NkGuiColor(lex, out);
		}

		// =====================================================================
		//  CE QU'UN ETAT DEMANDE DE PEINDRE
		// =====================================================================
		/**
		 * @struct NkGuiPaint
		 * @brief Ce qu'un état demande de peindre (fond, bordure, texte, arrondi...), propriété par propriété, avec
		 * ce qui est déclaré.
		 */
		struct NkGuiPaint {
				bool declared = false; ///< un bloc `appearance` existe pour cet etat
				bool aBackground = false; ///< Vrai si la peinture fixe un fond.
				NkColor background{0, 0, 0, 255}; ///< Couleur de fond.
				bool aContour = false; ///< Vrai si la peinture fixe un contour.
				NkColor contour{0, 0, 0, 255}; ///< Couleur du contour.
				float32 contourWidth = 1.f; ///< Épaisseur du contour, en pixels.
				bool aRadius = false; ///< Vrai si la peinture fixe un rayon.
				float32 radius = 0.f; ///< Rayon des coins, en pixels.
				// ── L'ENCRE (2026-09-26) ─────────────────────────────────────
				/// @brief 🔴 CE QUI MANQUAIT, ET CE QUE CA COUTAIT. `text { color }` etait LU
				///    par le format et honore par le monteur sur un `Text`
				///    (`NkGuiRestAppearance::encre`) -- et ce chemin-ci n'en savait
				///    rien. Or des qu'un widget declare UNE apparence, c'est CE chemin
				///    qui peint, y compris AU REPOS. Le bouton orange de NkAnimaEditor
				///    demandait donc une encre sombre (#10222B) et recevait celle du
				///    theme : mesure du 26/09, **0 pixel** de la couleur demandee pour
				///    2 420 pixels d'orange. *Le document ecrivait, personne ne lisait.*
				///
				/// ⚠️ ET ELLE SE PORTE PAR ETAT, comme le fond. Un bouton dont le repos
				///    est clair et le survol sombre a besoin des deux encres, sinon le
				///    libelle disparait dans l'un des deux etats.
				bool hasInk = false;
				NkColor ink{0, 0, 0, 255}; ///< Couleur du texte et des traits.
				/// @brief Les couleurs de cet état que le lecteur n'a pas su lire
				/// écriture fautive, ou jeton `@nom` que le thème ne connaît pas.
				/// ⚠️ Comptées, jamais tues : une couleur illisible rendait ce
				///    widget exactement comme s'il n'avait rien demandé.
				uint32 unread = 0;
		};

		/**
		 * @struct NkGuiInfoWidget
		 * @brief Ce que le document dit d'UN widget : son identite, sa cle d'etat, son
		 * role, s'il est actif, et ses six apparences.
		 */
		struct NkGuiInfoWidget {
				NkString id;		///< `Button "valider"` -> "valider"
				NkString key;		///< son `bind` s'il en a un, sinon son id (meme regle que le monteur)
				NkString role;		///< "Button", "TextField"...
				bool active = true; ///< `enabled = false` le met a faux
				NkGuiPaint states[kNkGuiStateCount]; ///< Peinture du widget pour chaque état.
		};

		// =====================================================================
		//  LIRE LES APPARENCES -- une passe, sur la meme structure que le monteur
		// =====================================================================
		/**
		 * @class NkGuiInfosDoc
		 * @brief Les apparences de chaque widget d'un document, lues en une passe sur la même structure que le
		 * monteur.
		 */
		class NkGuiInfosDoc {
			public:
				/**
				 * @fn Read
				 * @brief Lit les apparences de tous les widgets du document ; la lecture précédente est oubliée.
				 * @param doc Le document .nkgui lu.
				 */
				void Read(const NkArchive &doc) noexcept {
					mW.Clear();
					const NkArchiveNode *body = NkGMountBody(doc);
					if (!body)
						return;
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						if (!body->array[i].IsObject() || !body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						if (NkGWordEqual(NkGuiArchive::TypeOf(sec), "widgets"))
							ReadBody(sec);
					}
				}

				/**
				 * @fn Find
				 * @brief Les informations d'un widget, par son identifiant.
				 * @param id L'identifiant du widget.
				 * @return Les informations, possédées par l'objet, ou nul si l'identifiant est inconnu.
				 */
				const NkGuiInfoWidget *Find(NkStringView id) const noexcept {
					for (uint32 i = 0; i < (uint32)mW.Size(); ++i)
						if (mW[i].id.Compare(NkString(id)) == 0)
							return &mW[i];
					return nullptr;
				}

				/**
				 * @fn FindMod
				 * @brief Les informations modifiables d'un widget, par son identifiant.
				 * @param id L'identifiant du widget.
				 * @return Les informations, possédées par l'objet, ou nul si l'identifiant est inconnu.
				 */
				NkGuiInfoWidget *FindMod(NkStringView id) noexcept {
					for (uint32 i = 0; i < (uint32)mW.Size(); ++i)
						if (mW[i].id.Compare(NkString(id)) == 0)
							return &mW[i];
					return nullptr;
				}

				/**
				 * @fn Size
				 * @brief Nombre de widgets lus.
				 * @return Le nombre de widgets.
				 */
				uint32 Size() const noexcept {
					return (uint32)mW.Size();
				}

				/**
				 * @fn operator[]
				 * @brief Les informations d'un widget par indice.
				 * @param i L'indice, de 0 à Taille() - 1 (non vérifié).
				 * @return Les informations.
				 */
				const NkGuiInfoWidget &operator[](uint32 i) const noexcept {
					return mW[i];
				}

				/**
				 * @fn NonRestStates
				 * @brief Combien d'apparences hors repos le document declare. Ce nombre doit
				 * recouper `NkGuiMountReport::etatsNonAppliques` -- deux chemins
				 * independants vers le meme fait, ce qui rend un ecart lisible.
				 * @return Le nombre d'apparences hors repos déclarées, tous widgets confondus.
				 */
				uint32 NonRestStates() const noexcept {
					uint32 n = 0;
					for (uint32 i = 0; i < (uint32)mW.Size(); ++i)
						for (uint32 s = 1; s < kNkGuiStateCount; ++s)
							if (mW[i].states[s].declared)
								++n;
					return n;
				}

			private:
				void ReadBody(const NkArchive &block) noexcept {
					const NkArchiveNode *c = NkGMountBody(block);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &w = *c->array[k].object;
						const NkStringView t = NkGuiArchive::TypeOf(w);
						if (NkGIsAppearance(t))
							continue;
						if (NkGuiRoleFromName(t) == NkGuiRole::NK_GuiRole_Unknown)
							continue;
						NkGuiInfoWidget info;
						info.id = NkString(NkGuiArchive::IdOf(w));
						info.role = NkString(t);
						const NkArchiveNode *b = w.FindNode(NkStringView("bind"));
						info.key = b ? NkString(b->Lexeme()) : info.id;
						info.active = NkGBoolean(w, "enabled", true);
						ReadAppearances(w, info);
						mW.PushBack(info);
						ReadBody(w);
					}
				}

				static void ReadAppearances(const NkArchive &w, NkGuiInfoWidget &info) noexcept {
					const NkArchiveNode *c = NkGMountBody(w);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &a = *c->array[k].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(a), "appearance"))
							continue;
						const NkGuiAppState e = NkGuiStateFromLexeme(NkGuiArchive::StateOf(a));
						NkGuiPaint &p = info.states[(uint32)e];
						p.declared = true;
						float32 rad = 0.f;
						if (a.GetFloat32(NkStringView("radius"), rad)) {
							p.aRadius = true;
							p.radius = rad;
						}
						ReadEffects(a, p);
					}
				}

				/// `fill { color = ... }` et `stroke { color = ..., width = ... }`
				/// sont des BLOCS, pas des proprietes : ils vivent dans le `$body`.
				static void ReadEffects(const NkArchive &app, NkGuiPaint &p) noexcept {
					const NkArchiveNode *c = NkGMountBody(app);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						if (!c->array[k].IsObject() || !c->array[k].object)
							continue;
						const NkArchive &eff = *c->array[k].object;
						const NkStringView t = NkGuiArchive::TypeOf(eff);
						const NkArchiveNode *col = eff.FindNode(NkStringView("color"));
						// ⚠️ MÊME CORRECTIF QUE CÔTÉ MONTEUR (27/09) : une couleur
						//    illisible : ou un jeton `@nom` inconnu du thème, se
						//    COMPTE. Sans ce compteur, l'état d'un widget dont la
						//    couleur est mal écrite se rendrait comme s'il n'avait
						//    rien déclaré, et rien ne le dirait.
						if (NkGWordEqual(t, "fill")) {
							if (col && NkGuiColorFromLexeme(col->Lexeme(), p.background))
								p.aBackground = true;
							else
								++p.unread;
						} else if (NkGWordEqual(t, "stroke")) {
							if (col && NkGuiColorFromLexeme(col->Lexeme(), p.contour))
								p.aContour = true;
							float32 lw = 1.f;
							if (eff.GetFloat32(NkStringView("width"), lw))
								p.contourWidth = lw;
						} else if (NkGWordEqual(t, "text")) {
							// ⚠️ MEME PORTE QUE LE MONTEUR : `text { color }`. Le monteur
							//    l'appelle « encre » et l'applique a `theme.text` sur un
							//    `Text` ; ici elle sert le LIBELLE du widget repeint.
							if (col && NkGuiColorFromLexeme(col->Lexeme(), p.ink))
								p.hasInk = true;
							else
								++p.unread;
						}
						// `shadow` et `blur` sont LUS par le format et NON peints ici :
						// le rasteriseur de ce chantier n'a ni flou ni ombre portee.
						// Le dire vaut mieux que de peindre autre chose a leur place.
					}
				}

				NkVector<NkGuiInfoWidget> mW;
		};

		// =====================================================================
		//  LA RESOLUTION D'ETAT -- l'ordre du document 10, et rien d'autre
		// =====================================================================
		/**
		 * @struct NkGuiCondition
		 * @brief Les conditions d'un widget à cette image (survolé, enfoncé, focalisé, désactivé), entrée de
		 * NkGuiResolveState.
		 */
		struct NkGuiCondition {
				bool hovered = false; ///< Vrai pour exiger le survol.
				bool pressed = false; ///< Vrai pour exiger l'appui.
				bool focused = false; ///< Vrai pour exiger le focus.
				bool keyboardFocus = false; ///< le focus vient-il du CLAVIER ?
				bool disabled = false; ///< Vrai pour exiger l'état désactivé.
		};

		/**
		 * @fn NkGuiEffectivePaint
		 * @brief L'apparence EFFECTIVE d'un etat : le repos comme socle, l'etat
		 *        par-dessus, propriete par propriete.
		 *
		 * 🔴 CE QUE L'IMAGE A MONTRE, ET QU'AUCUN COMPTEUR N'AVAIT VU. La premiere
		 *    version peignait l'etat SEUL. `appearance(FocusVisible)` du fichier 10
		 *    ne declare qu'un `stroke` : le bouton perdait donc son fond teal
		 *    (#2F6F7A) et retombait sur le gris du theme des qu'il prenait le focus.
		 *    Les onze criteres de (b1.c) etaient VERTS -- ils comptaient l'anneau,
		 *    et l'anneau etait bien la. **C'est la capture qui a parle.**
		 *
		 * ET LA REGLE N'EST PAS INVENTEE ICI, elle est citee. `10_etats_apparence`
		 * dit : « chez tous les outils qui NOMMENT le repos -- Unity, Godot, WPF,
		 * Figma -- le repos nomme EST le socle ». Un socle, c'est exactement ca :
		 * ce qui reste quand l'etat ne dit rien.
		 *
		 * ⚠️ ET CA NE CONTREDIT PAS « UN SEUL ETAT S'APPLIQUE ». Le fichier interdit
		 *    de CUMULER Hover et Pressed -- deux etats concurrents dont la somme ne
		 *    serait dessinee par personne. Le repos, lui, n'est pas concurrent : il
		 *    est le dessous de tous. Hover ne se melange jamais a Pressed ; les deux
		 *    se posent sur Normal.
		 * @param info Les informations du widget.
		 * @param state L'état.
		 * @return La peinture du repos, recouverte propriété par propriété par celle de l'état.
		 */
		inline NkGuiPaint NkGuiEffectivePaint(const NkGuiInfoWidget &info, NkGuiAppState state) noexcept {
			const NkGuiPaint &base = info.states[(uint32)NkGuiAppState::NK_GuiAppState_Normal];
			if (state == NkGuiAppState::NK_GuiAppState_Normal)
				return base;
			const NkGuiPaint &over = info.states[(uint32)state];
			NkGuiPaint r = base;
			r.declared = base.declared || over.declared;
			if (over.aBackground) {
				r.aBackground = true;
				r.background = over.background;
			}
			if (over.aContour) {
				r.aContour = true;
				r.contour = over.contour;
				r.contourWidth = over.contourWidth;
			}
			if (over.aRadius) {
				r.aRadius = true;
				r.radius = over.radius;
			}
			// L'encre suit la MEME regle de socle : l'etat la remplace s'il en
			// declare une, sinon celle du repos reste. Un `appearance(Hover)` qui ne
			// parle que du fond ne doit pas faire disparaitre le libelle.
			//
			// ⚠️ ET CETTE LIGNE-CI N'A AUJOURD'HUI AUCUN EFFET OBSERVABLE -- c'est
			//    MESURE, pas suppose. La supprimer laisse le banc a 172/172. Raison :
			//    quand le REPOS declare une encre, le monteur l'a deja posee dans
			//    `theme.text` autour du widget (`DocumentInk`), et le repli de
			//    `Style()` retombe donc sur la meme couleur. Les deux chemins lisent
			//    le MEME `text { color }` du MEME document : il n'existe pas de cas
			//    ou l'un l'aurait et pas l'autre, donc **aucun temoin ne peut les
			//    separer**. *Une propriete garantie deux fois est une propriete dont
			//    l'echec est masque* -- ici on ne peut pas construire le second
			//    temoin, alors on ecrit la redondance au lieu de la croire prouvee.
			//    Elle reste parce que cette fonction doit etre COMPLETE en
			//    elle-meme : fond, contour, rayon et encre s'y heritent pareil, et un
			//    appelant futur qui n'aurait pas le monteur derriere lui trouverait
			//    l'encre a sa place. (L'encre d'un ETAT, elle, n'a que ce chemin-la,
			//    et le cas (b1.i) la mesure.)
			if (over.hasInk) {
				r.hasInk = true;
				r.ink = over.ink;
			}
			return r;
		}

		/**
		 * @fn NkGuiResolveState
		 * @brief Choisit l'état à peindre : le premier état déclaré dont la condition tient, dans l'ordre Disabled,
		 * Pressed, Hover, FocusVisible, Focus.
		 *
		 * ⚠️ UN ETAT QUE LE DOCUMENT NE DECLARE PAS N'EST PAS ATTEINT, il RETOMBE.
		 *    Un bouton survole dont le fichier n'ecrit aucun `appearance(Hover)`
		 *    doit garder son repos -- pas devenir invisible parce qu'un etat vide
		 *    a ete elu. La priorite parcourt donc les etats DECLARES.
		 * @param info Les informations du widget.
		 * @param c Ses conditions à cette image.
		 * @return L'état choisi ; Normal si aucun état déclaré ne tient.
		 */
		inline NkGuiAppState NkGuiResolveState(const NkGuiInfoWidget &info, const NkGuiCondition &c) noexcept {
			const NkGuiAppState order[] = {NkGuiAppState::NK_GuiAppState_Disabled,
										   NkGuiAppState::NK_GuiAppState_Pressed, NkGuiAppState::NK_GuiAppState_Hover,
										   NkGuiAppState::NK_GuiAppState_Focus_Visible,
										   NkGuiAppState::NK_GuiAppState_Focus};
			const bool trueValue[] = {c.disabled, c.pressed, c.hovered, c.focused && c.keyboardFocus, c.focused};
			for (uint32 i = 0; i < 5u; ++i)
				if (trueValue[i] && info.states[(uint32)order[i]].declared)
					return order[i];
			return NkGuiAppState::NK_GuiAppState_Normal;
		}

		// =====================================================================
		//  UNE VALEUR DU LANGAGE DE COMPORTEMENT
		// =====================================================================
		/**
		 * @struct NkGuiValue
		 * @brief ⚠️ TROIS TYPES, ET LE TROISIEME N'EST PAS UN REPLI. `Enum.Haut` n'est ni
		 *    un nombre ni un booleen : c'est un JETON, et le critere demande de
		 *    verifier l'argument RECU, pas seulement l'appel. Le reduire a 0.0
		 *    aurait rendu un compteur vert sur un argument perdu.
		 */
		struct NkGuiValue {
				/**
				 * @enum Type
				 * @brief Type d'une valeur de l'évaluateur : nombre, booléen ou jeton (texte).
				 */
				enum class Type : uint8 { NK_GuiValue_Number = 0, NK_GuiValue_Boolean, NK_GuiValue_Token };
				Type type = Type::NK_GuiValue_Number; ///< Genre de la valeur.
				float32 number = 0.f; ///< Valeur numérique.
				bool boolean = false; ///< Valeur booléenne.
				NkString token; ///< Valeur textuelle.

				/**
				 * @fn FromNumber
				 * @brief Fabrique une valeur numérique.
				 * @param v Le nombre.
				 * @return La valeur.
				 */
				static NkGuiValue FromNumber(float32 v) noexcept {
					NkGuiValue r;
					r.type = Type::NK_GuiValue_Number;
					r.number = v;
					return r;
				}

				/**
				 * @fn FromBool
				 * @brief Fabrique une valeur booléenne.
				 * @param v Le booléen.
				 * @return La valeur.
				 */
				static NkGuiValue FromBool(bool v) noexcept {
					NkGuiValue r;
					r.type = Type::NK_GuiValue_Boolean;
					r.boolean = v;
					r.number = v ? 1.f : 0.f;
					return r;
				}

				/**
				 * @fn FromToken
				 * @brief Fabrique une valeur texte.
				 * @param s Le texte, copié.
				 * @return La valeur.
				 */
				static NkGuiValue FromToken(NkStringView s) noexcept {
					NkGuiValue r;
					r.type = Type::NK_GuiValue_Token;
					r.token = NkString(s);
					return r;
				}

				/**
				 * @fn AsNumber
				 * @brief La valeur en nombre.
				 * @return Le nombre ; 1 ou 0 pour un booléen ; le champ `nombre` pour un jeton.
				 */
				float32 AsNumber() const noexcept {
					return type == Type::NK_GuiValue_Boolean ? (boolean ? 1.f : 0.f) : number;
				}

				/**
				 * @fn AsBool
				 * @brief La valeur en booléen.
				 * @return Le booléen ; pour un jeton, vrai s'il n'est pas vide ; pour un nombre, vrai s'il n'est pas
				 *         nul.
				 */
				bool AsBool() const noexcept {
					if (type == Type::NK_GuiValue_Boolean)
						return boolean;
					if (type == Type::NK_GuiValue_Token)
						return token.Size() > 0;
					return number != 0.f;
				}
		};

		/**
		 * @struct NkGuiCallCallback
		 * @brief Un appel de `Callback` qui a REELLEMENT atteint l'application.
		 */
		struct NkGuiCallCallback {
				NkString name;	   ///< `Callback "alerte"` -> "alerte"
				NkString behavior; ///< le `behavior` d'ou il part
				static constexpr uint32 ArgMax = 4; ///< Nombre maximal d'arguments d'un appel.
				NkGuiValue args[ArgMax]; ///< Arguments de l'appel.
				uint32 nbArgs = 0; ///< Nombre d'arguments remplis.
		};

		/**
		 * @typedef NkGuiCallbackFn
		 * @brief Rappel de l'application pour un `Callback` du document : reçoit l'appel et la donnée de
		 * l'application.
		 */
		using NkGuiCallbackFn = void (*)(const NkGuiCallCallback &, void *);

		// =====================================================================
		//  LE MODELE -- la donnee VIVANTE derriere `bind = modele.valeur`
		// =====================================================================
		/**
		 * @class NkGuiTemplate
		 * @brief Les chemins de donnees que le document lie, et leur valeur.
		 *
		 * ⚠️ IL EST DEHORS, ET C'EST LE POINT. Le monteur garde deja la valeur
		 *    editee dans `NkGuiMountState`, cle par `bind` -- mais cette valeur
		 *    naissait du FICHIER et y restait. Un modele est ce que l'application
		 *    possede : elle peut l'ecrire (le widget bouge) et le relire (le
		 *    widget l'a change). Sans lui, `bind` n'est qu'un nom de rangement.
		 */
		class NkGuiTemplate {
			public:
				/**
				 * @fn Set
				 * @brief Écrit la valeur d'un chemin de données (le widget lié bouge) ; un chemin inconnu est ajouté.
				 * @param path Le chemin, tel qu'écrit dans `bind`.
				 * @param v La valeur.
				 */
				void Set(NkStringView path, float32 v) noexcept {
					const int32 i = Index(path);
					if (i >= 0) {
						mV[(uint32)i].value = v;
						++mV[(uint32)i].writes;
						return;
					}
					Entry e;
					e.path = NkString(path);
					e.value = v;
					e.writes = 1u;
					mV.PushBack(e);
				}

				/**
				 * @fn Read
				 * @brief Lit la valeur d'un chemin de données.
				 * @param path Le chemin.
				 * @param out Reçoit la valeur.
				 * @return Faux si le chemin est inconnu.
				 */
				bool Read(NkStringView path, float32 &out) const noexcept {
					const int32 i = Index(path);
					if (i < 0)
						return false;
					out = mV[(uint32)i].value;
					return true;
				}

				/**
				 * @fn Exists
				 * @brief Indique si un chemin de données est connu.
				 * @param path Le chemin.
				 * @return Vrai s'il est dans le modèle.
				 */
				bool Exists(NkStringView path) const noexcept {
					return Index(path) >= 0;
				}

				/**
				 * @fn Writes
				 * @brief Combien de fois ce chemin a ete ECRIT. Le compteur du critere (b4) :
				 * « bouger le widget -> la donnee change » se mesure sur une ecriture
				 * de plus, pas sur une valeur qui se trouve egale.
				 * @param path Le chemin.
				 * @return Le nombre d'écritures de ce chemin ; 0 s'il est inconnu.
				 */
				uint32 Writes(NkStringView path) const noexcept {
					const int32 i = Index(path);
					return i < 0 ? 0u : mV[(uint32)i].writes;
				}

				/**
				 * @fn Size
				 * @brief Nombre de chemins du modèle.
				 * @return Le nombre de chemins.
				 */
				uint32 Size() const noexcept {
					return (uint32)mV.Size();
				}

			private:
				struct Entry {
						NkString path;
						float32 value = 0.f;
						uint32 writes = 0u;
				};

				int32 Index(NkStringView c) const noexcept {
					for (uint32 i = 0; i < (uint32)mV.Size(); ++i)
						if (mV[i].path.Compare(NkString(c)) == 0)
							return (int32)i;
					return -1;
				}

				NkVector<Entry> mV;
		};

		// =====================================================================
		//  L'EVALUATEUR -- la grammaire du document 2 §4, et elle seule
		// =====================================================================
		/**
		 * @struct NkGuiEvalReport
		 * @brief Ce qu'une passe d'evaluation a fait. Un evaluateur qui n'a rien lu doit
		 * annoncer autre chose qu'un evaluateur dont tout a echoue.
		 */
		struct NkGuiEvalReport {
				uint32 instructions = 0;  ///< instructions RECONNUES et executees
				uint32 assignments = 0;	  ///< `set`
				uint32 conditions = 0;	  ///< `if` rencontres
				uint32 takenBranches = 0; ///< `if` dont la condition etait vraie
				uint32 branchesElse = 0;  ///< `else` empruntes
				uint32 calls = 0;		  ///< `Callback` reellement appeles
				uint32 rejected = 0;	  ///< instructions non reconnues (compte, jamais devinees)
				uint32 ignoredGraph = 0;  ///< sections `behavior ... graph`, refusees en bloc
				uint32 variables = 0;	  ///< variables locales posees par `set`
				// ── P25 : LES INSTRUCTIONS D'INTERFACE (27/09) ───────────────
				/// @brief ⚠️ TROIS COMPTEURS, PARCE QUE TROIS ISSUES DIFFERENTES.
				///    `recognizedUi` : l'evaluateur a compris l'instruction.
				///    `servedUi`   : l'hote l'a faite. **La difference entre les
				///                    deux est exactement ce que l'application ne
				///                    sait pas encore faire** : et c'est la seule
				///                    facon de le voir sans lancer l'application.
				///    `uiWithoutHost`  : aucun hote pose. Ce n'est pas un refus de
				///                    l'hote, c'est son absence : les confondre
				///                    ferait chercher un defaut la ou il n'y a
				///                    qu'un cablage manquant.
				uint32 recognizedUi = 0;
				uint32 servedUi = 0; ///< Nombre de demandes d'interface servies.
				uint32 uiWithoutHost = 0; ///< Nombre de demandes d'interface restées sans hôte.
				/// @brief Ce que la compilation des graphes a produit et refuse.
				/// ⚠️ Il vit DANS le rapport de l'evaluateur parce qu'un graphe
				///    compile devient du script : ses instructions se comptent avec
				///    les autres, et c'est ce qui prouve qu'il n'y a qu'un moteur.
				NkGuiGraphReport graph;
		};

		// =====================================================================
		//  P25 : CE QUE L'INTERFACE **FAIT** EN REPONSE
		// =====================================================================
		//  « Un comportement sait calculer et appeler l'application ; il ne sait
		//  pas encore agir sur l'interface. » C'est le chantier O du document 19,
		//  et ce sont les instructions du §5.4 du document 2.
		//
		//  ⚠️ L'EVALUATEUR NE TOUCHE RIEN LUI-MEME, et c'est ce qui le garde
		//     mesurable. Il ne connait ni les widgets, ni l'ecran courant, ni les
		//     services : il RECONNAIT l'instruction, evalue ses arguments, et la
		//     remet a l'hote. La meme separation que `resolveur` pour la lecture.
		/**
		 * @enum NkGuiInstruction
		 * @brief Instruction d'interface reconnue par l'évaluateur et remise à l'hôte (`show`, `hide`, `toggle`,
		 * `set`...).
		 */
		enum class NkGuiInstruction : uint8 {
			NK_GuiInstruction_Show = 0,		///< `show x`
			NK_GuiInstruction_Hide,			///< Instruction `hide x`
			NK_GuiInstruction_Toggle,		///< Instruction `toggle x`
			NK_GuiInstruction_Enable,		///< Instruction `enable x`
			NK_GuiInstruction_Disable,		///< Instruction `disable x because "raison"`
			NK_GuiInstruction_Focus,		///< Instruction `focus x`
			NK_GuiInstruction_Set_Property, ///< Instruction `set x.prop = expr`
			NK_GuiInstruction_Open,			///< Instruction `open "ecran"` ou `as modal`
			NK_GuiInstruction_Close,		///< Instruction `close` ou `close "ecran"`
			NK_GuiInstruction_Return,		///< Instruction `back`
			NK_GuiInstruction_Message,		///< Instruction `message titre texte buttons [...]`
			NK_GuiInstruction_Notify,		///< Instruction `toast "texte"`
			NK_GuiInstruction_Emit,			///< Instruction `emit "evenement"(args)`
			NK_GuiInstruction_Defer,		///< Instruction `after ms { ... }`
			NK_GuiInstruction_Service,		///< Instruction `call "service"(args)`
			NK_GuiInstruction_Theme			///< Instruction `theme "Nom"`
		};

		/**
		 * @struct NkGuiRequest
		 * @brief Ce qu'une instruction demande. Les champs inutiles a l'instruction
		 * restent vides : leur presence ne se devine pas, elle se lit.
		 */
		struct NkGuiRequest {
				NkGuiInstruction what = NkGuiInstruction::NK_GuiInstruction_Show; ///< Instruction demandée.
				NkString target;	 ///< widget, ecran, service, evenement ou theme
				NkString property;	 ///< `set x.PROP = ...`
				NkGuiValue value;	 ///< la valeur de `set`, le texte d'un `toast`…
				NkString reason;	 ///< `disable ... because` : jamais invente
				bool modal = false;	 ///< `open ... as modal`
				float32 delay = 0.f; ///< `after MS { ... }`
				/// @brief Le corps d'un `after` / `message -> r { }` / `call -> r { }`,
				/// en SOURCE VERBATIM. ⚠️ Il n'est pas evalue ici : l'hote decide
				/// QUAND, et le rejouera par `RunSlice`.
				NkString body;
				NkString variable; ///< le `-> r` qui recevra la reponse
		};

		/**
		 * @typedef NkGuiActFn
		 * @brief L'hote sert l'instruction. Faux = « je ne sais pas faire ceci » : et
		 * l'evaluateur le COMPTE au lieu de croire que c'est fait.
		 */
		using NkGuiActFn = bool (*)(const NkGuiRequest &d, void *user);

		/**
		 * @typedef NkGuiResolverFn
		 * @brief Resolution d'un chemin pointe vers une valeur. Rendue par l'hote.
		 */
		using NkGuiResolverFn = bool (*)(NkStringView path, NkGuiValue &out, void *user);

		/**
		 * @class NkGuiEvaluator
		 * @brief L'évaluateur des `behavior` d'un document : il calcule, appelle l'application et remet les
		 * instructions d'interface à l'hôte, sans rien toucher lui-même.
		 */
		class NkGuiEvaluator {
			public:
				NkGuiResolverFn resolver = nullptr; ///< Fonction qui résout un nom en valeur.
				void *resolverUser = nullptr; ///< Pointeur libre rendu au résolveur.
				NkGuiCallbackFn callback = nullptr; ///< Fonction qui exécute un appel de service.
				void *callbackUser = nullptr; ///< Pointeur libre rendu à la fonction d'appel.
				/// @brief P25 : l'hôte qui SERT les instructions d'interface. Absent, elles
				/// sont reconnues et comptées (`uiWithoutHost`), jamais devinées.
				NkGuiActFn act = nullptr;
				void *actUser = nullptr; ///< Pointeur libre rendu à la fonction d'action.

				/// @brief Les appels emis pendant la derniere execution (pour les mesurer).
				NkVector<NkGuiCallCallback> calls;
				NkGuiEvalReport report; ///< Bilan de l'évaluation.

				/**
				 * @fn Reset
				 * @brief Vide les appels, les variables et le rapport avant une exécution.
				 */
				void Reset() noexcept {
					calls.Clear();
					mVars.Clear();
					report = NkGuiEvalReport();
				}

				/**
				 * @fn RunDocument
				 * @brief Toutes les sections `behavior` du document, dans l'ordre du fichier.
				 * @param doc Le document .nkgui lu ; sans corps : rien.
				 */
				void RunDocument(const NkArchive &doc) noexcept {
					const NkArchiveNode *body = NkGMountBody(doc);
					if (!body)
						return;
					for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
						// ── LE GRAPHE ARRIVE EN TRANCHE BRUTE (27/09) ────────
						//  🔴 `behavior "x" graph { … }` n'est PAS un bloc pour le
						//     lecteur d'archive : le mot `graph` s'intercale entre
						//     l'identifiant et l'accolade, et la forme tombe en
						//     SOURCE VERBATIM (règle T11). C'est ici, et nulle part
						//     ailleurs, qu'on peut la voir.
						//
						//  ⚠️ IL SE COMPILE VERS LE SCRIPT, PUIS LE MÊME ÉVALUATEUR
						//     L'EXÉCUTE (décision de Rodolf, §6.2). Un second
						//     interpréteur aurait eu ses propres priorités
						//     d'opérateurs et sa propre idée de « vide » : le jour
						//     où les deux auraient divergé, personne n'aurait su
						//     lequel avait raison.
						if (!body->array[i].IsObject()) {
							NkString nameG, evtG, scriptG;
							if (NkGuiCompileGraph(body->array[i].Lexeme(), nameG, evtG, scriptG, report.graph)) {
								mBehavior = nameG;
								if (scriptG.Size() > 0u)
									RunSlice(NkStringView(scriptG.Data(), (usize)scriptG.Size()));
							}
							continue;
						}
						if (!body->array[i].object)
							continue;
						const NkArchive &sec = *body->array[i].object;
						if (!NkGWordEqual(NkGuiArchive::TypeOf(sec), "behavior"))
							continue;
						RunSection(sec);
					}
					report.variables = (uint32)mVars.Size();
				}

				/**
				 * @fn RunSection
				 * @brief Une section `behavior "nom" { ... }`.
				 * @param sec La section, une archive.
				 */
				void RunSection(const NkArchive &sec) noexcept {
					// ⚠️ `behavior "x" graph { ... }` : le mot `graph` s'intercale entre
					//    l'identifiant et l'accolade. Le lecteur, purement syntaxique,
					//    ne reconnait pas cette forme comme un bloc -- elle tombe donc
					//    en tranche brute et n'arrive meme pas ici. Le controle reste,
					//    parce qu'une evolution du lecteur la ferait arriver, et qu'un
					//    graphe evalue a moitie est pire que pas evalue du tout.
					// ✅ DEPUIS LE 27/09, UN GRAPHE SE COMPILE (voir `RunSlice`,
					//    qui reçoit les tranches brutes). Cette garde reste pour la
					//    forme BLOC : si le lecteur d'archive évoluait au point de
					//    reconnaître `behavior "x" graph {`, il arriverait ici sans
					//    être passé par le compilateur : et *un graphe évalué à
					//    moitié est pire que pas évalué du tout*.
					if (sec.FindNode(NkStringView("graph"))) {
						++report.ignoredGraph;
						return;
					}
					mBehavior = NkString(NkGuiArchive::IdOf(sec));
					const NkArchiveNode *c = NkGMountBody(sec);
					if (!c)
						return;
					for (uint32 k = 0; k < (uint32)c->array.Size(); ++k) {
						const NkArchiveNode &n = c->array[k];
						if (!n.IsScalar())
							continue; // un BLOC dans un behavior : pas une instruction
						RunSlice(n.Lexeme());
					}
				}

				/**
				 * @fn RunSlice
				 * @brief Une tranche de source verbatim : `set r = ...`, ou le `if` ENTIER
				 * (corps compris -- `SpanEnd` court jusqu'a l'equilibre des accolades).
				 * @param src Le source, copié.
				 */
				void RunSlice(NkStringView src) noexcept {
					mSrc = NkString(src);
					mI = 0;
					Lexer();
					mT = 0;
					RunBlock(true);
				}

				/**
				 * @fn Variable
				 * @brief Valeur d'une variable locale posee par `set` (pour la mesurer).
				 * @param name Le nom de la variable.
				 * @param out Reçoit sa valeur.
				 * @return Faux si la variable n'a pas été posée.
				 */
				bool Variable(NkStringView name, NkGuiValue &out) const noexcept {
					for (uint32 i = 0; i < (uint32)mVars.Size(); ++i)
						if (mVars[i].name.Compare(NkString(name)) == 0) {
							out = mVars[i].v;
							return true;
						}
					return false;
				}

			private:
				// ── jetons ───────────────────────────────────────────────────
				enum class Tk : uint8 { NK_Tk_End = 0, NK_Tk_Ident, NK_Tk_Number, NK_Tk_String, NK_Tk_Sym };

				struct Token {
						Tk k = Tk::NK_Tk_End;
						NkString t;
						float32 n = 0.f;
				};

				struct Var {
						NkString name;
						NkGuiValue v;
				};

				NkString mSrc;
				uint32 mI = 0;
				NkVector<Token> mJ;
				uint32 mT = 0;
				NkVector<Var> mVars;
				NkString mBehavior;

				static bool IsLetter(char c) noexcept {
					return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
				}

				static bool IsDigit(char c) noexcept {
					return c >= '0' && c <= '9';
				}

				void Lexer() noexcept {
					mJ.Clear();
					const char *p = mSrc.Data();
					const uint32 n = (uint32)mSrc.Size();
					uint32 i = 0;
					while (i < n) {
						const char c = p[i];
						if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
							++i;
							continue;
						}
						// Un commentaire `//` peut suivre une instruction sur sa ligne.
						if (c == '/' && i + 1 < n && p[i + 1] == '/') {
							while (i < n && p[i] != '\n')
								++i;
							continue;
						}
						Token j;
						if (IsLetter(c)) {
							const uint32 d = i;
							while (i < n && (IsLetter(p[i]) || IsDigit(p[i]) || p[i] == '.'))
								++i;
							j.k = Tk::NK_Tk_Ident;
							j.t = NkString(p + d, (NkString::SizeType)(i - d));
						} else if (IsDigit(c) || (c == '-' && i + 1 < n && IsDigit(p[i + 1]) && PreviousIsOperator())) {
							const uint32 d = i;
							if (p[i] == '-')
								++i;
							while (i < n && IsDigit(p[i]))
								++i;
							if (i < n && p[i] == '.') {
								++i;
								while (i < n && IsDigit(p[i]))
									++i;
							}
							j.k = Tk::NK_Tk_Number;
							j.t = NkString(p + d, (NkString::SizeType)(i - d));
							j.n = AsFloat(j.t);
						} else if (c == '"') {
							++i;
							const uint32 d = i;
							while (i < n && p[i] != '"') {
								if (p[i] == '\\' && i + 1 < n)
									++i;
								++i;
							}
							j.k = Tk::NK_Tk_String;
							j.t = NkString(p + d, (NkString::SizeType)(i - d));
							if (i < n)
								++i; // le guillemet fermant
						} else {
							// Les operateurs a deux caracteres d'abord : sinon `>=` se
							// lirait `>` puis `=`, et la comparaison changerait de sens.
							// ⚠️ `!=` EST ENTRE DANS CETTE LISTE LE 27/09, et son absence
							//    n'etait pas benigne : `a != b` se lisait `!` puis `=`,
							//    donc une negation suivie d'une affectation dans une
							//    EXPRESSION : du charabia que l'evaluateur comptait en
							//    `refusees` sans dire lequel.
							const bool two =
								(i + 1 < n) && ((c == '>' && p[i + 1] == '=') || (c == '<' && p[i + 1] == '=') ||
												(c == '=' && p[i + 1] == '=') || (c == '!' && p[i + 1] == '=') ||
												(c == '&' && p[i + 1] == '&') || (c == '|' && p[i + 1] == '|'));
							j.k = Tk::NK_Tk_Sym;
							j.t = NkString(p + i, (NkString::SizeType)(two ? 2u : 1u));
							i += two ? 2u : 1u;
						}
						mJ.PushBack(j);
					}
					Token f;
					f.k = Tk::NK_Tk_End;
					mJ.PushBack(f);
				}

				/// Un `-` colle a un chiffre est un SIGNE quand ce qui precede est un
				/// operateur ou une ouverture, une SOUSTRACTION sinon. Sans cette
				/// question, `a - 1` se lisait `a` puis `-1` -- deux valeurs de suite,
				/// et l'expression s'arretait la sans rien dire.
				bool PreviousIsOperator() const noexcept {
					if (mJ.Empty())
						return true;
					const Token &d = mJ[(uint32)mJ.Size() - 1u];
					if (d.k == Tk::NK_Tk_Sym)
						return !Sym(d, ")");
					return false;
				}

				static float32 AsFloat(const NkString &s) noexcept {
					const char *p = s.Data();
					const uint32 n = (uint32)s.Size();
					uint32 i = 0;
					float32 sign = 1.f;
					if (i < n && p[i] == '-') {
						sign = -1.f;
						++i;
					}
					float32 v = 0.f;
					while (i < n && IsDigit(p[i]))
						v = v * 10.f + (float32)(p[i++] - '0');
					if (i < n && p[i] == '.') {
						++i;
						float32 d = 0.1f;
						while (i < n && IsDigit(p[i])) {
							v += (float32)(p[i++] - '0') * d;
							d *= 0.1f;
						}
					}
					return sign * v;
				}

				static bool Sym(const Token &j, const char *s) noexcept {
					return j.k == Tk::NK_Tk_Sym && NkGWordEqual(NkStringView(j.t.Data(), (usize)j.t.Size()), s);
				}

				static bool Word(const Token &j, const char *s) noexcept {
					return j.k == Tk::NK_Tk_Ident && NkGWordEqual(NkStringView(j.t.Data(), (usize)j.t.Size()), s);
				}

				const Token &J() const noexcept {
					return mJ[mT];
				}

				const Token &J(uint32 d) const noexcept {
					const uint32 i = mT + d;
					return mJ[i < (uint32)mJ.Size() ? i : (uint32)mJ.Size() - 1u];
				}

				// ── instructions ─────────────────────────────────────────────
				/// `racine` : la tranche entiere (pas de `}` fermante a consommer).
				void RunBlock(bool root) noexcept {
					while (J().k != Tk::NK_Tk_End) {
						if (!root && Sym(J(), "}")) {
							++mT;
							return;
						}
						if (!Instruction())
							return;
					}
				}

				/// Avance jusqu'apres le bloc `{ ... }` courant SANS rien executer --
				/// c'est la branche non prise d'un `if`. Un saut naif sur la premiere
				/// `}` sauterait le mauvais bloc des qu'un `if` en imbrique un autre.
				void SkipBlock() noexcept {
					if (!Sym(J(), "{"))
						return;
					++mT;
					uint32 depth = 1;
					while (J().k != Tk::NK_Tk_End && depth > 0) {
						if (Sym(J(), "{"))
							++depth;
						else if (Sym(J(), "}"))
							--depth;
						++mT;
					}
				}

				bool Instruction() noexcept {
					if (Word(J(), "set"))
						return Assignment();
					if (Word(J(), "if"))
						return Condition();
					if (Word(J(), "Callback"))
						return Call();
					// ── P25 : LES INSTRUCTIONS D'INTERFACE ───────────────────
					//  ⚠️ ELLES SONT ESSAYEES APRES LES TROIS ANCIENNES, et l'ordre
					//     n'est pas indifferent : `set` a deux formes désormais
					//     (`set var = ...` et `set "x".prop = ...`), et c'est
					//     `Affectation` qui les distingue : une seule porte pour un
					//     seul mot.
					if (InstructionInterface())
						return true;
					// Rien de connu : on COMPTE et on s'arrete, on ne devine pas.
					++report.rejected;
					return false;
				}

				/// Les quinze instructions du §5.4. Rend faux si le mot courant n'en
				/// est pas une : sans rien consommer.
				bool InstructionInterface() noexcept {
					if (J().k != Tk::NK_Tk_Ident)
						return false;
					const NkStringView word(J().t.Data(), (usize)J().t.Size());

					// ── Celles qui prennent UN widget ────────────────────────
					NkGuiInstruction q = NkGuiInstruction::NK_GuiInstruction_Show;
					bool onWidget = false;
					if (NkGWordEqual(word, "show")) {
						q = NkGuiInstruction::NK_GuiInstruction_Show;
						onWidget = true;
					} else if (NkGWordEqual(word, "hide")) {
						q = NkGuiInstruction::NK_GuiInstruction_Hide;
						onWidget = true;
					} else if (NkGWordEqual(word, "toggle")) {
						q = NkGuiInstruction::NK_GuiInstruction_Toggle;
						onWidget = true;
					} else if (NkGWordEqual(word, "enable")) {
						q = NkGuiInstruction::NK_GuiInstruction_Enable;
						onWidget = true;
					} else if (NkGWordEqual(word, "focus")) {
						q = NkGuiInstruction::NK_GuiInstruction_Focus;
						onWidget = true;
					}
					if (onWidget) {
						++mT;
						NkGuiRequest d;
						d.what = q;
						if (!ReadWidgetReference(d.target))
							return TrueAfterRefusal();
						return Serve(d);
					}

					// ── `disable x because "raison"` ─────────────────────────
					//  ⚠️ LA RAISON N'EST PAS FACULTATIVE DANS L'ESPRIT DE LA
					//     FAMILLE : « un element desactive dit pourquoi » (doc 3
					//     §14quater). La grammaire la rend optionnelle ; l'absence
					//     se COMPTE donc, au lieu de passer inapercue.
					if (NkGWordEqual(word, "disable")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Disable;
						if (!ReadWidgetReference(d.target))
							return TrueAfterRefusal();
						if (J().k == Tk::NK_Tk_Ident &&
							NkGWordEqual(NkStringView(J().t.Data(), (usize)J().t.Size()), "because")) {
							++mT;
							const NkGuiValue r = Expression();
							d.reason = NkString(TextOf(r));
						}
						return Serve(d);
					}

					// ── `open "ecran" [as modal]` ────────────────────────────
					if (NkGWordEqual(word, "open")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Open;
						if (J().k != Tk::NK_Tk_String)
							return TrueAfterRefusal();
						d.target = J().t;
						++mT;
						if (J().k == Tk::NK_Tk_Ident &&
							NkGWordEqual(NkStringView(J().t.Data(), (usize)J().t.Size()), "as")) {
							++mT;
							if (J().k == Tk::NK_Tk_Ident &&
								NkGWordEqual(NkStringView(J().t.Data(), (usize)J().t.Size()), "modal")) {
								d.modal = true;
								++mT;
							} else {
								return TrueAfterRefusal();
							}
						}
						return Serve(d);
					}

					// ── `close` / `close "ecran"` / `back` ───────────────────
					if (NkGWordEqual(word, "close")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Close;
						if (J().k == Tk::NK_Tk_String) {
							d.target = J().t;
							++mT;
						}
						return Serve(d);
					}
					if (NkGWordEqual(word, "back")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Return;
						return Serve(d);
					}

					// ── `toast expr` et `theme expr` ─────────────────────────
					if (NkGWordEqual(word, "toast") || NkGWordEqual(word, "theme")) {
						const bool isToast = NkGWordEqual(word, "toast");
						++mT;
						NkGuiRequest d;
						d.what = isToast ? NkGuiInstruction::NK_GuiInstruction_Notify
										 : NkGuiInstruction::NK_GuiInstruction_Theme;
						d.value = Expression();
						d.target = NkString(TextOf(d.value));
						return Serve(d);
					}

					// ── `emit "evt"(args)` et `call "service"(args) -> r { }` ─
					if (NkGWordEqual(word, "emit") || NkGWordEqual(word, "call")) {
						const bool isEmit = NkGWordEqual(word, "emit");
						++mT;
						NkGuiRequest d;
						d.what = isEmit ? NkGuiInstruction::NK_GuiInstruction_Emit
										: NkGuiInstruction::NK_GuiInstruction_Service;
						if (J().k != Tk::NK_Tk_String)
							return TrueAfterRefusal();
						d.target = J().t;
						++mT;
						if (!Sym(J(), "("))
							return TrueAfterRefusal();
						++mT;
						// Les arguments sont EVALUES : leur effet de bord compte
						// puis le premier sert de valeur portee a l'hote.
						bool first = true;
						while (!Sym(J(), ")") && J().k != Tk::NK_Tk_End) {
							const NkGuiValue a = Expression();
							if (first) {
								d.value = a;
								first = false;
							}
							if (Sym(J(), ","))
								++mT;
						}
						if (Sym(J(), ")"))
							++mT;
						ReadNextAndBody(d);
						return Serve(d);
					}

					// ── `message titre texte buttons [...] -> r { }` ─────────
					if (NkGWordEqual(word, "message")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Message;
						const NkGuiValue title = Expression();
						d.target = NkString(TextOf(title));
						d.value = Expression();
						if (J().k == Tk::NK_Tk_Ident &&
							NkGWordEqual(NkStringView(J().t.Data(), (usize)J().t.Size()), "buttons")) {
							++mT;
							// La liste des boutons : `[ "a", "b" ]`. Elle voyage dans
							// `raison`, faute d'un champ de liste : et c'est ecrit
							// plutot que devine.
							if (Sym(J(), "["))
								d.reason = ReadTextList();
						}
						ReadNextAndBody(d);
						return Serve(d);
					}

					// ── `after ms { ... }` ───────────────────────────────────
					if (NkGWordEqual(word, "after")) {
						++mT;
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Defer;
						d.delay = Expression().AsNumber();
						d.body = ReadBodyVerbatim();
						return Serve(d);
					}

					return false;
				}

				/// Un `widget_ref` : un identifiant nu, ou une chaine quand il
				/// contient un point.
				bool ReadWidgetReference(NkString &out) noexcept {
					if (J().k == Tk::NK_Tk_String || J().k == Tk::NK_Tk_Ident) {
						out = J().t;
						++mT;
						return true;
					}
					return false;
				}

				/// ⚠️ ON COMPTE ET ON CONTINUE, plutot que de rendre faux : le mot
				///    ETAIT une instruction d'interface, c'est sa suite qui est
				///    fautive. Rendre faux la ferait compter une seconde fois en
				///    `refusees` par l'appelant, et deux compteurs pour une faute
				///    laisseraient croire a deux fautes.
				bool TrueAfterRefusal() noexcept {
					++report.rejected;
					SkipToEndOfStatement();
					return true;
				}

				/// Jusqu'a la fin de la ligne logique : la tranche verbatim d'une
				/// instruction ne porte qu'elle, donc la fin des jetons suffit.
				void SkipToEndOfStatement() noexcept {
					while (J().k != Tk::NK_Tk_End)
						++mT;
				}

				/// `[ "a", "b" ]` rendu tel quel, separe par des barres verticales.
				NkString ReadTextList() noexcept {
					NkString out;
					if (!Sym(J(), "["))
						return out;
					++mT;
					while (!Sym(J(), "]") && J().k != Tk::NK_Tk_End) {
						if (J().k == Tk::NK_Tk_String || J().k == Tk::NK_Tk_Ident) {
							if (out.Size() > 0u)
								out.Append("|");
							out.Append(J().t.CStr());
						}
						++mT;
						if (Sym(J(), ","))
							++mT;
					}
					if (Sym(J(), "]"))
						++mT;
					return out;
				}

				/// `-> r { ... }` et son `else e { ... }` eventuel.
				///
				/// ⚠️ LE CORPS N'EST PAS EVALUE ICI. `message`, `call` et `after`
				///    repondent PLUS TARD : evaluer leur corps maintenant
				///    l'executerait avant la reponse, c'est-a-dire toujours, et dans
				///    les deux branches a la fois.
				void ReadNextAndBody(NkGuiRequest &d) noexcept {
					if (Sym(J(), "-") && mT + 1u < (uint32)mJ.Size() && Sym(mJ[mT + 1u], ">"))
						mT += 2u;
					else if (!Sym(J(), "->"))
						return;
					else
						++mT;
					if (J().k == Tk::NK_Tk_Ident) {
						d.variable = J().t;
						++mT;
					}
					d.body = ReadBodyVerbatim();
				}

				/// Le texte d'un `{ ... }`, accolades comprises, sans l'evaluer.
				NkString ReadBodyVerbatim() noexcept {
					NkString out;
					if (!Sym(J(), "{"))
						return out;
					int32 depth = 0;
					for (;;) {
						if (J().k == Tk::NK_Tk_End)
							break;
						if (Sym(J(), "{"))
							++depth;
						else if (Sym(J(), "}"))
							--depth;
						if (out.Size() > 0u)
							out.Append(" ");
						out.Append(J().t.CStr());
						++mT;
						if (depth == 0)
							break;
					}
					return out;
				}

				/// Remet la demande a l'hote, et COMPTE les trois issues.
				bool Serve(const NkGuiRequest &d) noexcept {
					++report.recognizedUi;
					++report.instructions;
					if (!act) {
						++report.uiWithoutHost;
						return true;
					}
					if (act(d, actUser))
						++report.servedUi;
					return true;
				}

				bool Assignment() noexcept {
					++mT; // `set`
					// ⚠️ `set` A DEUX FORMES, ET UNE SEULE PORTE LES DISTINGUE.
					//    `set r = ...` pose une VARIABLE locale ; `set "titre".text
					//    = ...` regle une PROPRIETE d'un autre widget (P25). La
					//    difference se lit au point qui suit la cible : et elle se
					//    lit ICI, parce que deux portes pour un meme mot finiraient
					//    par ne plus s'accorder sur laquelle prend la main.
					if (J().k != Tk::NK_Tk_Ident && J().k != Tk::NK_Tk_String) {
						++report.rejected;
						return false;
					}
					const NkString target = J().t;
					const bool quoted = (J().k == Tk::NK_Tk_String);
					++mT;

					if (Sym(J(), ".")) {
						++mT;
						if (J().k != Tk::NK_Tk_Ident) {
							++report.rejected;
							return false;
						}
						NkGuiRequest d;
						d.what = NkGuiInstruction::NK_GuiInstruction_Set_Property;
						d.target = target;
						d.property = J().t;
						++mT;
						if (!Sym(J(), "=")) {
							++report.rejected;
							return false;
						}
						++mT;
						d.value = Expression();
						return Serve(d);
					}

					// ⚠️ UNE CIBLE CITEE SANS POINT N'EST PAS UNE VARIABLE. Les noms
					//    de variables sont des identifiants nus ; `set "x" = 1`
					//    n'est ni l'une ni l'autre forme, et se compte.
					if (quoted) {
						++report.rejected;
						return false;
					}
					if (!Sym(J(), "=")) {
						++report.rejected;
						return false;
					}
					++mT;
					const NkGuiValue v = Expression();
					SetVar(target, v);
					++report.assignments;
					++report.instructions;
					return true;
				}

				bool Condition() noexcept {
					++mT; // `if`
					const NkGuiValue c = Expression();
					++report.conditions;
					++report.instructions;
					if (!Sym(J(), "{")) {
						++report.rejected;
						return false;
					}
					if (c.AsBool()) {
						++report.takenBranches;
						++mT; // `{`
						RunBlock(false);
						if (Word(J(), "else")) {
							++mT;
							SkipBlock();
						}
					} else {
						SkipBlock();
						if (Word(J(), "else")) {
							++mT;
							if (Sym(J(), "{")) {
								++report.branchesElse;
								++mT;
								RunBlock(false);
							}
						}
					}
					return true;
				}

				bool Call() noexcept {
					++mT; // `Callback`
					if (J().k != Tk::NK_Tk_String) {
						++report.rejected;
						return false;
					}
					NkGuiCallCallback a;
					a.name = J().t;
					a.behavior = mBehavior;
					++mT;
					if (!Sym(J(), "(")) {
						++report.rejected;
						return false;
					}
					++mT;
					while (!Sym(J(), ")") && J().k != Tk::NK_Tk_End) {
						const NkGuiValue v = Expression();
						if (a.nbArgs < NkGuiCallCallback::ArgMax)
							a.args[a.nbArgs] = v;
						++a.nbArgs;
						if (Sym(J(), ","))
							++mT;
						else
							break;
					}
					if (Sym(J(), ")"))
						++mT;
					calls.PushBack(a);
					++report.calls;
					++report.instructions;
					if (callback)
						callback(a, callbackUser);
					return true;
				}

				// ── expressions (precedence du document 2 §4) ────────────────
				NkGuiValue Expression() noexcept {
					return LogicalOr();
				}

				NkGuiValue LogicalOr() noexcept {
					NkGuiValue a = LogicalAnd();
					while (Sym(J(), "||")) {
						++mT;
						const NkGuiValue b = LogicalAnd();
						a = NkGuiValue::FromBool(a.AsBool() || b.AsBool());
					}
					return a;
				}

				NkGuiValue LogicalAnd() noexcept {
					NkGuiValue a = LogicalNot();
					while (Sym(J(), "&&")) {
						++mT;
						const NkGuiValue b = LogicalNot();
						a = NkGuiValue::FromBool(a.AsBool() && b.AsBool());
					}
					return a;
				}

				/// `not expr` et `! expr` : la meme chose, deux graphies.
				///
				/// ⚠️ IL EST AU-DESSUS DE LA COMPARAISON, PAS AU-DESSOUS. La grammaire
				///    l'ecrit ainsi (`and_expr := not_expr ("&&" not_expr)*`), et ce
				///    n'est pas un detail : `not a == b` doit nier LA COMPARAISON, pas
				///    `a`. Le mettre dans `Primaire` aurait donne `(not a) == b`, qui
				///    est une autre question et rend souvent l'inverse.
				NkGuiValue LogicalNot() noexcept {
					const bool word = (J().k == Tk::NK_Tk_Ident) &&
									  NkGWordEqual(NkStringView(J().t.Data(), (usize)J().t.Size()), "not");
					if (word || Sym(J(), "!")) {
						++mT;
						return NkGuiValue::FromBool(!LogicalNot().AsBool());
					}
					return Equality();
				}

				NkGuiValue Equality() noexcept {
					NkGuiValue a = Comparison();
					for (;;) {
						const bool equal = Sym(J(), "==");
						const bool different = Sym(J(), "!=");
						if (!equal && !different)
							return a;
						++mT;
						const NkGuiValue b = Comparison();
						a = CompareEquality(a, b);
						if (different)
							a = NkGuiValue::FromBool(!a.AsBool());
					}
				}

				/// ⚠️ UNE SEULE REGLE D'EGALITE, PARTAGEE PAR `==` ET `!=`. Deux
				///    ecritures de la meme comparaison finiraient par ne plus etre
				///    d'accord : et `a != b` cesserait d'etre l'exact contraire de
				///    `a == b`, ce que personne ne penserait a verifier.
				/// @param a Première valeur.
				/// @param b Seconde valeur.
				static NkGuiValue CompareEquality(const NkGuiValue &a, const NkGuiValue &b) noexcept {
					// Deux JETONS se comparent par leur texte : `Enum.Haut == Enum.Haut`
					// est vrai, et le reduire a un nombre l'aurait rendu vrai pour
					// n'importe quelle paire de jetons.
					if (a.type == NkGuiValue::Type::NK_GuiValue_Token && b.type == NkGuiValue::Type::NK_GuiValue_Token)
						return NkGuiValue::FromBool(a.token.Compare(b.token) == 0);
					return NkGuiValue::FromBool(a.AsNumber() == b.AsNumber());
				}

				NkGuiValue Comparison() noexcept {
					NkGuiValue a = Sum();
					for (;;) {
						const char *op = nullptr;
						if (Sym(J(), ">="))
							op = ">=";
						else if (Sym(J(), "<="))
							op = "<=";
						else if (Sym(J(), ">"))
							op = ">";
						else if (Sym(J(), "<"))
							op = "<";
						else
							return a;
						++mT;
						const NkGuiValue b = Sum();
						const float32 x = a.AsNumber(), y = b.AsNumber();
						bool r = false;
						if (op[0] == '>')
							r = (op[1] == '=') ? (x >= y) : (x > y);
						else
							r = (op[1] == '=') ? (x <= y) : (x < y);
						a = NkGuiValue::FromBool(r);
					}
				}

				NkGuiValue Sum() noexcept {
					NkGuiValue a = Produced();
					for (;;) {
						if (Sym(J(), "+")) {
							++mT;
							a = NkGuiValue::FromNumber(a.AsNumber() + Produced().AsNumber());
						} else if (Sym(J(), "-")) {
							++mT;
							a = NkGuiValue::FromNumber(a.AsNumber() - Produced().AsNumber());
						} else
							return a;
					}
				}

				NkGuiValue Produced() noexcept {
					NkGuiValue a = Primary();
					for (;;) {
						if (Sym(J(), "*")) {
							++mT;
							a = NkGuiValue::FromNumber(a.AsNumber() * Primary().AsNumber());
						} else if (Sym(J(), "/")) {
							++mT;
							const float32 d = Primary().AsNumber();
							// Une division par zero rend zero ET se compte : la taire
							// donnerait un infini qui se propage sans laisser de trace.
							if (d == 0.f) {
								++report.rejected;
								a = NkGuiValue::FromNumber(0.f);
							} else
								a = NkGuiValue::FromNumber(a.AsNumber() / d);
						} else
							return a;
					}
				}

				NkGuiValue Primary() noexcept {
					if (Sym(J(), "(")) {
						++mT;
						const NkGuiValue v = Expression();
						if (Sym(J(), ")"))
							++mT;
						return v;
					}
					if (Sym(J(), "-")) {
						++mT;
						return NkGuiValue::FromNumber(-Primary().AsNumber());
					}
					if (J().k == Tk::NK_Tk_Number) {
						const float32 v = J().n;
						++mT;
						return NkGuiValue::FromNumber(v);
					}
					if (J().k == Tk::NK_Tk_String) {
						const NkString s = J().t;
						++mT;
						// ⚠️ UNE CHAINE SUIVIE D'UN POINT EST UN WIDGET, PAS UN JETON.
						//    C'est la graphie que la grammaire impose aux identifiants
						//    qui CONTIENNENT un point : ceux que les composants
						//    prefixent : `"transport.lecture".enabled`. Sans ce cas, le
						//    resolveur couperait au dernier point et chercherait un
						//    widget nomme `"transport`.
						if (Sym(J(), ".") && mT + 1u < (uint32)mJ.Size() && mJ[mT + 1u].k == Tk::NK_Tk_Ident) {
							const NkString field = mJ[mT + 1u].t;
							mT += 2u;
							NkString path = s;
							path.Append(".");
							path.Append(field.CStr());
							NkGuiValue v;
							if (resolver && resolver(NkStringView(path.Data(), (usize)path.Size()), v, resolverUser))
								return v;
							++report.rejected;
							return NkGuiValue::FromNumber(0.f);
						}
						return NkGuiValue::FromToken(NkStringView(s.Data(), (usize)s.Size()));
					}
					if (J().k == Tk::NK_Tk_Ident) {
						const NkString name = J().t;
						++mT;
						// ── LES QUATRE FONCTIONS DE LA GRAMMAIRE ─────────────
						//  `empty` `length` `matches` `contains` : §3.4.
						//
						//  ⚠️ ELLES SONT ICI ET NON DANS L'HOTE, parce qu'elles ne
						//     touchent a RIEN : elles lisent leurs arguments et
						//     rendent une valeur. Les confier a l'application
						//     donnerait autant de definitions de « vide » que
						//     d'applications.
						if (Sym(J(), "(") && IsFunction(NkStringView(name.Data(), (usize)name.Size()))) {
							++mT;
							NkVector<NkGuiValue> args;
							while (!Sym(J(), ")") && J().k != Tk::NK_Tk_End) {
								args.PushBack(Expression());
								if (Sym(J(), ","))
									++mT;
							}
							if (Sym(J(), ")"))
								++mT;
							return CallFunction(NkStringView(name.Data(), (usize)name.Size()), args);
						}
						if (NkGWordEqual(NkStringView(name.Data(), (usize)name.Size()), "true"))
							return NkGuiValue::FromBool(true);
						if (NkGWordEqual(NkStringView(name.Data(), (usize)name.Size()), "false"))
							return NkGuiValue::FromBool(false);
						NkGuiValue v;
						if (Variable(NkStringView(name.Data(), (usize)name.Size()), v))
							return v;
						if (resolver && resolver(NkStringView(name.Data(), (usize)name.Size()), v, resolverUser))
							return v;
						// Non resolu : un JETON de son propre nom. Voir la limite (4)
						// de l'en-tete -- faux comme nombre, mais VISIBLE.
						return NkGuiValue::FromToken(NkStringView(name.Data(), (usize)name.Size()));
					}
					++report.rejected;
					return NkGuiValue::FromNumber(0.f);
				}

				/// Les quatre noms que la grammaire réserve (§3.4 `func_call`).
				static bool IsFunction(NkStringView n) noexcept {
					return NkGWordEqual(n, "empty") || NkGWordEqual(n, "length") || NkGWordEqual(n, "matches") ||
						   NkGWordEqual(n, "contains");
				}

				/// ⚠️ LE TEXTE D'UNE VALEUR, ET IL N'Y EN A QU'UN. Un jeton porte son
				///    texte ; un nombre n'en a pas : le convertir ici donnerait une
				///    graphie (« 1 » ou « 1.000000 » ?) que personne n'a choisie, et
				///    `empty(x)` répondrait sur cette graphie plutôt que sur la valeur.
				///    Un nombre n'est donc jamais « vide », et sa longueur est 0.
				/// @param v La valeur.
				static NkStringView TextOf(const NkGuiValue &v) noexcept {
					if (v.type == NkGuiValue::Type::NK_GuiValue_Token)
						return NkStringView(v.token.Data(), (usize)v.token.Size());
					return NkStringView("", 0u);
				}

				/// `contains(a, b)` et `matches(a, b)` sur des textes.
				///
				/// ⚠️ `matches` EST UNE ÉGALITÉ EXACTE, PAS UNE EXPRESSION RÉGULIÈRE,
				///    et c'est écrit plutôt que supposé. La grammaire ne dit pas
				///    laquelle des deux ; implémenter des expressions régulières
				///    ferait entrer un moteur entier par la petite porte, et un
				///    document écrit pour l'égalité se mettrait à correspondre à
				///    autre chose le jour où on l'ajouterait. *Le plus petit sens
				///    défendable, écrit.*
				static bool Contains(NkStringView a, NkStringView b) noexcept {
					if (b.Size() == 0u)
						return true;
					if (b.Size() > a.Size())
						return false;
					for (usize i = 0; i + b.Size() <= a.Size(); ++i) {
						usize k = 0;
						while (k < b.Size() && a.Data()[i + k] == b.Data()[k])
							++k;
						if (k == b.Size())
							return true;
					}
					return false;
				}

				NkGuiValue CallFunction(NkStringView name, const NkVector<NkGuiValue> &args) noexcept {
					const uint32 n = (uint32)args.Size();
					if (NkGWordEqual(name, "empty")) {
						if (n != 1u) {
							++report.rejected;
							return NkGuiValue::FromBool(true);
						}
						return NkGuiValue::FromBool(TextOf(args[0]).Size() == 0u);
					}
					if (NkGWordEqual(name, "length")) {
						if (n != 1u) {
							++report.rejected;
							return NkGuiValue::FromNumber(0.f);
						}
						return NkGuiValue::FromNumber((float32)TextOf(args[0]).Size());
					}
					// `matches` et `contains` prennent DEUX arguments : en donner un
					// autre nombre est une faute d'écriture, et elle se compte.
					if (n != 2u) {
						++report.rejected;
						return NkGuiValue::FromBool(false);
					}
					const NkStringView a = TextOf(args[0]), b = TextOf(args[1]);
					if (NkGWordEqual(name, "contains"))
						return NkGuiValue::FromBool(Contains(a, b));
					// `matches` : égalité exacte.
					if (a.Size() != b.Size())
						return NkGuiValue::FromBool(false);
					for (usize i = 0; i < a.Size(); ++i)
						if (a.Data()[i] != b.Data()[i])
							return NkGuiValue::FromBool(false);
					return NkGuiValue::FromBool(true);
				}

				void SetVar(const NkString &name, const NkGuiValue &v) noexcept {
					for (uint32 i = 0; i < (uint32)mVars.Size(); ++i)
						if (mVars[i].name.Compare(name) == 0) {
							mVars[i].v = v;
							return;
						}
					Var nv;
					nv.name = name;
					nv.v = v;
					mVars.PushBack(nv);
				}
		};

		// =====================================================================
		//  L'EXECUTION -- ce qui relie tout, et le seul objet que l'hote voit
		// =====================================================================
		/**
		 * @class NkGuiExecution
		 * @brief Le document monte, PUIS execute : etats peints, comportement
		 *        evalue, callbacks appeles, liaisons vivantes.
		 *
		 * ⚠️ RIEN ICI N'INJECTE D'ENTREE. `SetPointer` et `SetButton` ecrivent
		 *    dans `ctx.input.mousePos` / `ctx.input.mouseDown[]`, c'est-a-dire
		 *    exactement les champs que `NkGuiInput.h` declare « brut, pose par
		 *    l'app ». Ce sont les fonctions que la boucle d'evenements appelle ;
		 *    aucune API systeme n'est touchee, aucun clic n'est simule au niveau
		 *    de l'OS.
		 */
		class NkGuiExecution : public NkGuiMountHooks {
			public:
				NkGuiInfosDoc infos; ///< Informations de widgets lues dans le document.
				NkGuiTemplate templateDoc; ///< Gabarit lu dans le document.
				NkGuiEvaluator eval; ///< Évaluateur des instructions.
				NkGuiMountState *state = nullptr; ///< pose par l'hote (le magasin du monteur)

				/// @brief Combien de widgets ont ete peints avec l'apparence du DOCUMENT, et
				/// dans quel etat. Le compteur du critere (b1) : il commence a zero et
				/// ce zero se prouve (aucun widget peint tant qu'on n'a pas monte).
				uint32 paintedByState[kNkGuiStateCount] = {};
				uint32 painted = 0; ///< Nombre de widgets peints.
				/// @brief Widgets pour lesquels le crochet a ete appele mais dont le document
				/// ne declare AUCUNE apparence : NKGui garde son defaut, et ca se
				/// compte au lieu de se deviner.
				uint32 leftToTheme = 0;

				// ── ce que l'evenement appelle, et rien d'autre ──────────────
				/**
				 * @fn SetPointer
				 * @brief Pose la position du pointeur dans l'entrée du contexte.
				 * @param ctx Le contexte NKGui.
				 * @param x Abscisse, en pixels.
				 * @param y Ordonnée, en pixels.
				 */
				void SetPointer(NkGuiContext &ctx, float32 x, float32 y) noexcept {
					ctx.input.mousePos.x = x;
					ctx.input.mousePos.y = y;
				}

				/**
				 * @fn SetButton
				 * @brief Pose l'état d'un bouton de souris dans l'entrée du contexte.
				 * @param ctx Le contexte NKGui.
				 * @param button Le bouton : 0 gauche, 1 droit, 2 milieu ; autre : ignoré.
				 * @param pressed Vrai s'il est enfoncé.
				 */
				void SetButton(NkGuiContext &ctx, int32 button, bool pressed) noexcept {
					if (button >= 0 && button < 3)
						ctx.input.mouseDown[button] = pressed;
				}

				/**
				 * @fn GiveFocus
				 * @brief Le focus. NKGui n'en a pas pour un bouton (`inputId` ne vaut que
				 * pour un champ de saisie) : il vit donc ici, et il porte SON ORIGINE.
				 * ⚠️ L'ORIGINE N'EST PAS UN DETAIL. `10_etats_apparence.nkgui` :
				 *    « un anneau qui apparaitrait au clic de souris est precisement
				 *    ce que `:focus-visible` a ete invente pour eviter ». Un focus
				 *    pris a la souris ne doit donc PAS peindre `FocusVisible`.
				 * @param id L'identifiant du widget.
				 * @param parKeyboard Vrai si le focus vient du clavier (il peint alors FocusVisible).
				 */
				void GiveFocus(NkStringView id, bool parKeyboard) noexcept {
					mFocus = NkString(id);
					mKeyboardFocus = parKeyboard;
				}

				/**
				 * @fn RemoveFocus
				 * @brief Retire le focus.
				 */
				void RemoveFocus() noexcept {
					mFocus.Clear();
					mKeyboardFocus = false;
				}

				/**
				 * @fn Focus
				 * @brief Le widget qui a le focus.
				 * @return Son identifiant, vide sans focus ; vue sur une chaîne de l'objet.
				 */
				NkStringView Focus() const noexcept {
					return NkStringView(mFocus.Data(), (usize)mFocus.Size());
				}

				/**
				 * @fn Connect
				 * @brief A appeler une fois, apres `infos.Lire(doc)` : branche le crochet de
				 * style et les resolveurs de l'evaluateur.
				 * @param ctx Le contexte NKGui, dont `styleFn` et `styleUser` sont posés.
				 */
				void Connect(NkGuiContext &ctx) noexcept {
					ctx.styleFn = &NkGuiExecution::Style;
					ctx.styleUser = this;
					eval.resolver = &NkGuiExecution::Resolve;
					eval.resolverUser = this;
					eval.act = &NkGuiExecution::Act;
					eval.actUser = this;
				}

				/**
				 * @struct HostServices
				 * @brief Ce que l'hôte sert des instructions d'interface (P25).
				 *
				 * ⚠️ IL NE SERT QUE CE QUI TOUCHE AUX WIDGETS, et c'est une limite
				 *    ÉCRITE, pas un oubli. `open`, `close`, `back`, `message`,
				 *    `toast`, `emit`, `after`, `call` et `theme` parlent de
				 *    NAVIGATION, de DIALOGUES et de SERVICES : des choses que cette
				 *    couche ne possède pas. Elles sont reconnues, comptées
				 *    (`recognizedUi` sans `servedUi`), et **la différence entre les
				 *    deux chiffres est exactement ce que l'application ne sait pas
				 *    encore faire**. C'est visible sans lancer l'application.
				 */
				struct HostServices {
						/// @brief Détruit l'interface des services de l'hôte.
						virtual ~HostServices() = default;

						/**
						 * @fn Serve
						 * @brief Sert une instruction d'interface que l'exécution ne traite pas elle-même ; à
						 * redéfinir par l'hôte.
						 *
						 * Rendre faux = « je ne sais pas faire ceci ». L'évaluateur
						 * le compte ; il ne le devine pas.
						 * @return Faux par défaut : « je ne sais pas faire ceci ».
						 */
						virtual bool Serve(const NkGuiRequest &) noexcept {
							return false;
						}
				};

				HostServices *services = nullptr; ///< Services fournis par l'hôte, ou nul.

				/**
				 * @fn Act
				 * @brief Pont de l'évaluateur vers l'exécution : traite `set` sur un widget, sinon passe la demande
				 * aux services de l'hôte.
				 * @param d La demande.
				 * @param user L'exécution (NkGuiExecution) ; nulle : faux.
				 * @return Vrai si la demande a été servie.
				 */
				static bool Act(const NkGuiRequest &d, void *user) noexcept {
					NkGuiExecution *self = (NkGuiExecution *)user;
					if (!self || !self->state)
						return false;

					// ── CE QUI TOUCHE UN WIDGET ─────────────────────────────
					switch (d.what) {
						case NkGuiInstruction::NK_GuiInstruction_Show:
						case NkGuiInstruction::NK_GuiInstruction_Hide:
						case NkGuiInstruction::NK_GuiInstruction_Toggle:
						case NkGuiInstruction::NK_GuiInstruction_Enable:
						case NkGuiInstruction::NK_GuiInstruction_Disable:
						case NkGuiInstruction::NK_GuiInstruction_Focus:
						case NkGuiInstruction::NK_GuiInstruction_Set_Property:
							break;
						default:
							// Navigation, dialogue, service : à l'hôte, s'il y en a un.
							return self->services ? self->services->Serve(d) : false;
					}

					// ⚠️ LE WIDGET SE TROUVE PAR SON IDENTIFIANT, ET SON ÉTAT PAR SA
					//    CLÉ. Les deux diffèrent dès qu'un `bind` existe : écrire
					//    dans l'entrée de l'identifiant laisserait le widget lire
					//    celle du `bind`, et l'instruction n'aurait aucun effet
					//    VISIBLE tout en paraissant réussir.
					const NkGuiInfoWidget *info =
						self->infos.Find(NkStringView(d.target.Data(), (usize)d.target.Size()));
					if (!info)
						return false; // widget inconnu : compté par l'évaluateur
					NkGuiMountState::Entry *e =
						self->state->Get(NkStringView(info->key.Data(), (usize)info->key.Size()));
					if (!e)
						return false;

					switch (d.what) {
						case NkGuiInstruction::NK_GuiInstruction_Show:
							e->visible = true;
							e->namedVisibility = true;
							return true;
						case NkGuiInstruction::NK_GuiInstruction_Hide:
							e->visible = false;
							e->namedVisibility = true;
							return true;
						case NkGuiInstruction::NK_GuiInstruction_Toggle:
							e->visible = !e->visible;
							e->namedVisibility = true;
							return true;
						case NkGuiInstruction::NK_GuiInstruction_Enable:
							e->active = true;
							e->namedActivity = true;
							e->reason[0] = '\0';
							return true;
						case NkGuiInstruction::NK_GuiInstruction_Disable: {
							e->active = false;
							e->namedActivity = true;
							// La raison VOYAGE jusqu'à l'infobulle. Sans elle, un
							// élément grisé ne dit pas pourquoi : ce que la famille
							// interdit.
							const char *r = d.reason.CStr();
							uint32 k = 0;
							for (; r && r[k] && k + 1u < sizeof(e->reason); ++k)
								e->reason[k] = r[k];
							e->reason[k] = '\0';
							return true;
						}
						case NkGuiInstruction::NK_GuiInstruction_Focus:
							self->mFocus = info->id;
							// ⚠️ LE FOCUS PAR INSTRUCTION N'EST PAS UN FOCUS CLAVIER.
							//    `FocusVisible` ne doit s'allumer qu'au clavier ;
							//    `focus x` vient d'un comportement, donc il pose le
							//    focus sans prétendre à l'anneau.
							self->mKeyboardFocus = false;
							return true;
						case NkGuiInstruction::NK_GuiInstruction_Set_Property:
							return SetWidgetProperty(*e, d);
						default:
							return false;
					}
				}

				/**
				 * @fn CopyText
				 * @brief La valeur d'un `set`, recopiee dans un tampon de taille fixe et
				 * TOUJOURS terminee.
				 *
				 * ⚠️ ELLE EST ICI, ET PAS RECOPIEE DANS CHAQUE CAS. Trois proprietes
				 *    (`text`, `icon`, `image`) posent une chaine dans un tampon ; la
				 *    meme boucle ecrite trois fois finirait par diverger -- la
				 *    troisieme copie oublierait la borne, ou le terminateur, et le
				 *    defaut ne se verrait qu'au tampon plein.
				 * @param d La demande.
				 * @param dst Le tampon de destination.
				 * @param cap Sa capacité, en octets.
				 */
				static void CopyText(const NkGuiRequest &d, char *dst, usize cap) noexcept {
					const NkStringView t = (d.value.type == NkGuiValue::Type::NK_GuiValue_Token)
											   ? NkStringView(d.value.token.Data(), (usize)d.value.token.Size())
											   : NkStringView("", 0u);
					usize k = 0;
					for (; k < (usize)t.Size() && k + 1u < cap; ++k)
						dst[k] = t.Data()[k];
					dst[k] = '\0';
				}

				/**
				 * @fn SetWidgetProperty
				 * @brief `set x.prop = expr` : les propriétés qu'un état peut porter.
				 * @param e L'entrée d'état du widget.
				 * @param d La demande `set`.
				 * @return Faux si la propriété n'est pas connue.
				 */
				static bool SetWidgetProperty(NkGuiMountState::Entry &e, const NkGuiRequest &d) noexcept {
					const NkStringView p(d.property.Data(), (usize)d.property.Size());
					if (NkGWordEqual(p, "text")) {
						CopyText(d, e.text, sizeof(e.text));
						e.initialized = true;
						return true;
					}
					if (NkGWordEqual(p, "value")) {
						e.f = d.value.AsNumber();
						e.initialized = true;
						return true;
					}
					if (NkGWordEqual(p, "checked")) {
						e.b = d.value.AsBool();
						e.initialized = true;
						return true;
					}
					if (NkGWordEqual(p, "visible")) {
						e.visible = d.value.AsBool();
						e.namedVisibility = true;
						return true;
					}
					if (NkGWordEqual(p, "enabled")) {
						e.active = d.value.AsBool();
						e.namedActivity = true;
						return true;
					}
					// ── `icon` ET `image` (Rodolf, 27/09) ────────────────────
					// Un chevron d'accordeon qui passe de `>` a `v` est une ICONE :
					// sans ces deux-la, le document devait ecrire deux widgets et
					// les `show`/`hide`. Voir `NkGuiMountState::Entree::icone`.
					//
					// ⚠️ LA CHAINE VIDE EST UNE VALEUR, PAS UNE ABSENCE. `set
					//    x.icon = ""` veut dire « retire l'icone », et le drapeau
					//    `namedIcon` est ce qui permet de le dire.
					if (NkGWordEqual(p, "icon")) {
						CopyText(d, e.icon, sizeof(e.icon));
						e.namedIcon = true;
						return true;
					}
					if (NkGWordEqual(p, "image")) {
						CopyText(d, e.image, sizeof(e.image));
						e.namedImage = true;
						return true;
					}
					// ⚠️ UNE PROPRIÉTÉ QU'ON NE SAIT PAS POSER N'EST PAS POSÉE. La
					//    ranger « quelque part » donnerait un document qui croit
					//    avoir réglé ce qu'il n'a pas réglé.
					return false;
				}

				/**
				 * @fn Disconnect
				 * @brief Retire le crochet de style du contexte, s'il est encore le sien.
				 * @param ctx Le contexte NKGui.
				 */
				void Disconnect(NkGuiContext &ctx) noexcept {
					if (ctx.styleUser == this) {
						ctx.styleFn = nullptr;
						ctx.styleUser = nullptr;
					}
				}

				/**
				 * @fn ResetCounters
				 * @brief Remet à zéro les compteurs de peinture (peints, laissés au thème, par état).
				 */
				void ResetCounters() noexcept {
					painted = 0;
					leftToTheme = 0;
					for (uint32 i = 0; i < kNkGuiStateCount; ++i)
						paintedByState[i] = 0;
				}

				/**
				 * @fn RunBehaviors
				 * @brief Les comportements, APRES le montage -- voir la limite (5).
				 * @param doc Le document .nkgui lu.
				 */
				void RunBehaviors(const NkArchive &doc) noexcept {
					eval.Reset();
					eval.RunDocument(doc);
				}

				// ── crochet du monteur ───────────────────────────────────────
				/// @brief Crochet du monteur appelé avant un widget.
				/// @param ctx Le contexte NKGui.
				/// @param w Le bloc du widget.
				/// @param role Le rôle du widget.
				/// @param e L'entrée de montage du widget, ou nul.
				void Before(NkGuiContext &ctx, const NkArchive &w, NkStringView role,
							NkGuiMountState::Entry *e) noexcept override {
					(void)role;
					mCurrent = infos.FindMod(NkGuiArchive::IdOf(w));
					mDisabledPushed = false;
					// ⚠️ DEUX SOURCES, ET L'ORDRE COMPTE : le DOCUMENT pose l'etat de
					//    depart (`enabled = false`), un COMPORTEMENT le change ensuite
					//    (`enable` / `disable ... because`). Le second l'emporte, sinon
					//    l'instruction n'aurait aucun effet visible : et c'est la seule
					//    lecture, il n'y en a pas une seconde ailleurs.
					const bool activeCurrent =
						(e && e->namedActivity) ? e->active : (mCurrent ? mCurrent->active : true);
					if (!activeCurrent) {
						ctx.BeginDisabled(true);
						mDisabledPushed = true;
					}
					// La donnee vivante entre dans la valeur editee AVANT le widget.
					if (e && mCurrent) {
						float32 v = 0.f;
						if (templateDoc.Read(NkStringView(mCurrent->key.Data(), (usize)mCurrent->key.Size()), v)) {
							e->f = v;
							e->initialized = true; // le modele fait foi, pas le fichier
						}
					}
				}

				/// @brief Crochet du monteur appelé après un widget.
				/// @param ctx Le contexte NKGui.
				/// @param w Le bloc du widget.
				/// @param role Le rôle du widget.
				/// @param e L'entrée de montage du widget, ou nul.
				void After(NkGuiContext &ctx, const NkArchive &w, NkStringView role,
						   NkGuiMountState::Entry *e) noexcept override {
					// L'anneau de focus d'un champ de saisie : `InputText` n'a AUCUN
					// appel a `StyleDraw` (mesure : 4 sites, aucun n'est le sien).
					// Il se peint donc ici, par-dessus, et seulement s'il est focalise.
					if (mCurrent && NkGWordEqual(role, "TextField"))
						PaintFieldContour(ctx);

					// Et ce que l'utilisateur en a fait ressort vers la donnee vivante.
					if (e && mCurrent && e->initialized) {
						const NkStringView key(mCurrent->key.Data(), (usize)mCurrent->key.Size());
						if (templateDoc.Exists(key)) {
							float32 v = 0.f;
							templateDoc.Read(key, v);
							if (v != e->f)
								templateDoc.Set(key, e->f);
						}
					}
					if (mDisabledPushed) {
						ctx.EndDisabled();
						mDisabledPushed = false;
					}
					mCurrent = nullptr;
					(void)w;
				}

			private:
				NkGuiInfoWidget *mCurrent = nullptr;
				bool mDisabledPushed = false;
				NkString mFocus;
				bool mKeyboardFocus = false;

				bool IsFocused(const NkGuiInfoWidget &i) const noexcept {
					return mFocus.Size() > 0 && mFocus.Compare(i.id) == 0;
				}

				void PaintFieldContour(NkGuiContext &ctx) noexcept {
					NkGuiCondition c;
					c.focused = IsFocused(*mCurrent);
					c.keyboardFocus = mKeyboardFocus;
					c.disabled = !mCurrent->active;
					const NkGuiAppState s = NkGuiResolveState(*mCurrent, c);
					const NkGuiPaint p = NkGuiEffectivePaint(*mCurrent, s);
					if (!p.declared || !p.aContour)
						return;
					// `layout.prevItem` est le rectangle du dernier widget auto-place --
					// le monteur a paye la lecon : `lastItemRect` n'est pose QUE par les
					// widgets interactifs, et il rendrait le rect du dernier BOUTON.
					//
					// 🔴 MAIS `prevItem` EST LA RANGEE ENTIERE, PAS LE CHAMP. Vu sur
					//    l'image `b1_d_champ_focus.png` : l'anneau orange debordait sur
					//    le libelle « recherche » ecrit a sa droite. `InputTextEx`
					//    (NkGuiWidgets.cpp l. 958-963) coupe la rangee :
					//        labelW = MeasureWidth(label, LabelEnd(label)) + 14
					//        field  = { row.x, row.y, row.w - labelW, row.h }
					//    Le meme calcul, ici, et l'anneau epouse le champ. Un compteur
					//    de pixels de la couleur orange etait vert dans les deux cas.
					const char *lbl = mCurrent->id.CStr();
					const NkRect rank = ctx.layout.prevItem;
					float32 widthLbl = 0.f;
					if (ctx.font && ctx.font->Valid() && lbl && LabelEnd(lbl) != lbl)
						widthLbl = ctx.font->MeasureWidth(lbl, LabelEnd(lbl)) + 14.f;
					const NkRect field{rank.x, rank.y, rank.w - widthLbl, rank.h};
					ctx.DL().AddRect(field, p.contour, p.contourWidth, p.aRadius ? p.radius : ctx.theme.rounding);
					++painted;
					++paintedByState[(uint32)s];
				}

				/// Le crochet de style de NKGui. Vrai = j'ai peint, NKGui saute son
				/// defaut ; faux = il peint comme d'habitude.
				static bool Style(NkGuiContext &ctx, const NkGuiStyleItem &it, void *user) noexcept {
					NkGuiExecution *self = (NkGuiExecution *)user;
					if (!self || !self->mCurrent)
						return false;
					NkGuiInfoWidget &info = *self->mCurrent;

					NkGuiCondition c;
					c.hovered = it.hovered;
					c.pressed = it.active;
					c.disabled = it.disabled;
					c.focused = self->IsFocused(info);
					c.keyboardFocus = self->mKeyboardFocus;
					const NkGuiAppState s = NkGuiResolveState(info, c);
					// Le repos est le SOCLE : l'etat se pose dessus, propriete par
					// propriete. Voir `NkGuiEffectivePaint` et l'image qui l'a exige.
					const NkGuiPaint p = NkGuiEffectivePaint(info, s);

					// Aucune apparence declaree pour AUCUN etat : le document n'a rien a
					// dire sur ce widget, NKGui garde la main. C'est le cas de neuf des
					// onze widgets de `01_panneau_reglages`, et c'est normal.
					bool aSomeThing = false;
					for (uint32 k = 0; k < kNkGuiStateCount; ++k)
						if (info.states[k].declared) {
							aSomeThing = true;
							break;
						}
					if (!aSomeThing) {
						++self->leftToTheme;
						return false;
					}
					if (!p.declared && s == NkGuiAppState::NK_GuiAppState_Normal) {
						// Etats hors repos declares mais pas de repos : le repos reste
						// celui du theme, les autres sont peints. Rien n'est invente.
						++self->leftToTheme;
						return false;
					}

					const float32 radius = p.aRadius ? p.radius : ctx.theme.rounding;
					if (p.aBackground)
						ctx.DL().AddRectFilled(it.rect, p.background, radius);
					else
						ctx.DL().AddRectFilled(it.rect, ctx.theme.button, radius);
					if (p.aContour)
						ctx.DL().AddRect(it.rect, p.contour, p.contourWidth, radius);
					else
						ctx.DL().AddRect(it.rect, ctx.theme.border, 1.f, radius);

					// Le libelle -- sans lui, re-peindre un bouton le rendrait muet.
					if (ctx.font && ctx.font->Valid() && it.label) {
						const char *end = LabelEnd(it.label);
						const float32 tw = ctx.font->MeasureWidth(it.label, end);
						const float32 tx = it.rect.x + (it.rect.w - tw) * 0.5f;
						const float32 by = it.rect.y + (it.rect.h - ctx.font->LineHeight()) * 0.5f + ctx.font->Ascent();
						// ── QUELLE ENCRE, ET L'ARBITRAGE QUE CA DEMANDE ──────────
						//  L'encre du document passe devant celle du theme. Mais un
						//  widget DESACTIVE pose une question que le fond ne posait pas :
						//  le document a-t-il dit a quoi ressemble son etat desactive ?
						//
						//  ⚠️ S'IL NE L'A PAS DIT, LE THEME GRISE. Herite de `Normal`,
						//     l'encre rendrait un libelle pleine force sur un bouton
						//     grise -- il se lirait comme actif, et c'est exactement le
						//     genre de rendu que *personne n'a dessine*.
						//     S'il l'a dit (`appearance(Disabled)` existe), son choix
						//     vaut, y compris l'encre heritee du repos : la, quelqu'un a
						//     regarde.
						const bool disabledDeclared =
							info.states[(uint32)NkGuiAppState::NK_GuiAppState_Disabled].declared;
						const NkColor lc =
							(it.disabled && !disabledDeclared)
								? ctx.theme.textDisabled
								: (p.hasInk ? p.ink : (it.disabled ? ctx.theme.textDisabled : ctx.theme.text));
						ctx.DL().AddText(ctx.font->Face(), ctx.font->TexId(), {tx, by}, it.label, lc, it.rect.w - 6.f,
										 0.f, end);
					}
					++self->painted;
					++self->paintedByState[(uint32)s];
					return true;
				}

				/// `n1.value` -> la valeur montee du widget `n1` ; `modele.x` -> le
				/// modele ; sinon, non resolu (et l'evaluateur en fait un jeton).
				static bool Resolve(NkStringView path, NkGuiValue &out, void *user) noexcept {
					NkGuiExecution *self = (NkGuiExecution *)user;
					if (!self)
						return false;
					// 1. Le modele repond en premier quand le chemin y est ecrit tel quel
					//    (`modele.valeur`). C'est le chemin que `bind` designe.
					float32 v = 0.f;
					if (self->templateDoc.Read(path, v)) {
						out = NkGuiValue::FromNumber(v);
						return true;
					}
					// 2. `<id>.value` / `<id>.checked` : l'identifiant d'un widget, suivi
					//    de ce qu'on lui demande. On coupe au DERNIER point : un id ne
					//    contient pas de point, mais un chemin de modele, si.
					int32 pt = -1;
					for (int32 i = (int32)path.Size() - 1; i >= 0; --i)
						if (path.Data()[i] == '.') {
							pt = i;
							break;
						}
					if (pt <= 0 || !self->state)
						return false;
					const NkStringView id(path.Data(), (usize)pt);
					const NkStringView field(path.Data() + pt + 1, (usize)((int32)path.Size() - pt - 1));
					const NkGuiInfoWidget *info = self->infos.Find(id);
					if (!info)
						return false;
					NkGuiMountState::Entry *e =
						self->state->Get(NkStringView(info->key.Data(), (usize)info->key.Size()));
					if (!e)
						return false;
					if (NkGWordEqual(field, "value")) {
						out = NkGuiValue::FromNumber(e->f);
						return true;
					}
					if (NkGWordEqual(field, "checked")) {
						out = NkGuiValue::FromBool(e->b);
						return true;
					}
					// ── LES SIX CHAMPS DE PLUS (27/09, §3.4 `Field`) ─────────
					//  ⚠️ ILS LISENT L'ETAT DU MONTAGE, PAS LE DOCUMENT. Un
					//     `behavior` demande « ce champ est-il vide MAINTENANT ? »,
					//     pas « qu'est-ce que le fichier disait au depart ? ». Lire
					//     le document rendrait la condition toujours identique, et
					//     `if empty("nom".text)` serait vrai a jamais.
					if (NkGWordEqual(field, "text")) {
						out = NkGuiValue::FromToken(NkStringView(e->text));
						return true;
					}
					if (NkGWordEqual(field, "selected")) {
						// Un choix dans une liste : l'indice vit dans `f`, la case
						// dans `b`. Les deux disent « celui-ci est choisi ».
						out = NkGuiValue::FromBool(e->b || e->f > 0.5f);
						return true;
					}
					if (NkGWordEqual(field, "visible")) {
						out = NkGuiValue::FromBool(e->visible);
						return true;
					}
					if (NkGWordEqual(field, "enabled")) {
						out = NkGuiValue::FromBool(e->active);
						return true;
					}
					if (NkGWordEqual(field, "focused")) {
						// ⚠️ `Resoudre` EST STATIQUE (c'est un rappel), donc le focus
						//    se lit sur `self`, qui le porte. Passer par `IsFocused`
						//    demanderait une instance ; la comparaison est la meme.
						out = NkGuiValue::FromBool(self->mFocus.Size() > 0u && self->mFocus.Compare(info->id) == 0);
						return true;
					}
					if (NkGWordEqual(field, "count")) {
						// ⚠️ `count` EST LE NOMBRE D'ELEMENTS D'UNE LISTE, et le
						//    magasin n'en tient pas. Le rendre a 0 ferait passer une
						//    liste pleine pour vide ; on REFUSE, donc l'expression
						//    se compte en `refusees` et le document sait que sa
						//    question n'a pas ete servie.
						return false;
					}
					// Un champ que je ne connais pas ne se devine pas.
					return false;
				}
		};

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIINTERACTION_H__
