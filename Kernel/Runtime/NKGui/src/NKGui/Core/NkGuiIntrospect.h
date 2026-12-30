/**
 * @file NkGuiIntrospect.h
 * @brief L'introspection : demander ce qui est à l'écran (chaque widget noté avec sa nature, son rectangle et son
 *        état).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-introspection.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIINTROSPECT_H__
#define __NKENTSEU_NKGUI_NKGUIINTROSPECT_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiContext; // le releve vit dans le contexte

		// Nature du controle releve. Volontairement GROSSIERE : elle doit
		// permettre de dire « j'attendais un menu, j'ai trouve un bouton », pas
		// de reconstituer l'arbre d'appel. Une nature de plus se paie en
		// instrumentation dans NkGuiWidgets.cpp : on n'en ajoute que sur besoin.
		/**
		 * @enum NkGuiNature
		 * @brief Nature d'un contrôle noté par l'introspection (fenêtre, panneau, bouton, case...).
		 * @note `Count` sert aussi de « toute nature » dans NkGuiIntrospectFind.
		 */
		enum class NkGuiNature : uint8 {
			NK_GuiNature_Unknown = 0, ///< Nature non précisée.
			NK_GuiNature_Window,	 ///< Begin/End (fenetre flottante ou ancree)
			NK_GuiNature_Panel,		 ///< BeginPanel/BeginChild (zone titree)
			NK_GuiNature_Menu_Bar,	 ///< BeginMenuBar
			NK_GuiNature_Menu,		 ///< BeginMenu (titre de barre OU sous-menu)
			NK_GuiNature_Menu_Entry, ///< MenuItem
			NK_GuiNature_Separator, ///< Séparateur.
			NK_GuiNature_Button, ///< Bouton.
			NK_GuiNature_Checkbox, ///< Checkbox / tri-etat
			NK_GuiNature_Text,	   ///< Text (libelle non interactif)
			NK_GuiNature_Element,  ///< Selectable (ligne de liste, item d'arbre)
			NK_GuiNature_Tab, ///< Onglet.
			NK_GuiNature_Field, ///< saisie texte
			NK_GuiNature_Setting, ///< Réglage.
			NK_GuiNature_Region,  ///< zone CALCULEE par l'application (region d'un panneau hote,
								  ///< aire de dessin) : un vrai rectangle, mais pas un widget
			NK_GuiNature_Section, ///< CollapsingHeader (en-tete repliable) -- ajoute le 29/08,
								  ///< le jour ou l'inspecteur a eu besoin de prouver ses
								  ///< sections ouvertes : la regle « trois lignes le jour ou un
								  ///< chantier en a besoin », appliquee
			NK_GuiNature_Measure, ///< ⚠️ QUATRE NOMBRES QUI NE SONT PAS UNE GEOMETRIE (zoom,
								  ///< deplacement, compte...). Une application publie parfois un
								  ///< etat interne dans le releve parce qu'aucun banc ne peut
								  ///< l'atteindre autrement : le cas mesure est `canvas.vue`, qui
								  ///< portait zoom/panX/panY/selection dans un `NkRect`. Sans cette
								  ///< nature, `NkGuiRecord` jugerait ces nombres comme une
								  ///< geometrie et crierait « vide » sur un zoom de 1 et un
								  ///< deplacement nul. **Une fausse alerte dans un instrument coute
								  ///< plus cher que pas d'alerte du tout** : elle apprend a ne plus
								  ///< le lire.
			NK_GuiNature_Count ///< Nombre de natures.
		};

		// Etats, en MASQUE : ils se cumulent (une entree peut etre grisee ET
		// cochee : c'est meme le cas interessant). Seuls des FAITS POSITIFS sont
		// poses : l'absence de NK_GUI_STATE_DISABLED veut dire « actif », et il n'y a
		// donc qu'une source de verite par etat.
		/**
		 * @enum (anonyme)
		 * @brief Drapeaux d'état d'une note (NK_GUI_STATE_*), combinés par OU ; l'absence d'un drapeau vaut l'état
		 * contraire.
		 */
		enum : uint16 {
			NK_GUI_STATE_NONE = 0, ///< Aucun état.
			NK_GUI_STATE_DISABLED = 1u << 0,	///< non interactif (exige par le critere C3)
			NK_GUI_STATE_CHECKED = 1u << 1,		///< coche visible (exige par le critere C3)
			NK_GUI_STATE_SELECTED = 1u << 2,	///< selectionne (liste, onglet)
			NK_GUI_STATE_HOVERED = 1u << 3,		///< sous le pointeur, occlusion resolue
			NK_GUI_STATE_PRESSED = 1u << 4,		///< maintenu
			NK_GUI_STATE_OPEN = 1u << 5,		///< menu deroule, noeud deplie : etat INTERMEDIAIRE (C4)
			NK_GUI_STATE_COLLAPSED = 1u << 6,	///< a du contenu, ferme
			NK_GUI_STATE_MIXED = 1u << 7,		///< tri-etat indetermine
			NK_GUI_STATE_OUT_OF_VIEW = 1u << 8, ///< pose hors de la vue -> invisible (C2)
			NK_GUI_STATE_EMPTY = 1u << 9,		///< rectangle degenere (w<=0 ou h<=0) (C2)
			NK_GUI_STATE_COUNT = 10 ///< Nombre de bits d'état.
		};

		// ⚠️ DEUX ETATS ONT ETE DECLARES PUIS RETIRES, LE 2026-08-29 :
		//    `NK_GUI_ETAT_ATTENTE` (« un apercu attend confirmation ») et
		//    `NK_GUI_ETAT_FOCALISE`. Ils etaient dans l'enumeration et **aucune
		//    ligne ne les emettait** : ni le jour ou ils ont ete ecrits, ni
		//    depuis. Un etat qui existe dans le type et jamais dans les faits est
		//    pire qu'un manque : le lecteur du releve voit l'absence du mot et
		//    conclut « ce controle n'attend rien », alors que la verite est
		//    « personne n'a jamais mesure ca ». C'est la meme famille que le zero
		//    d'un champ mort, qu'on ne distingue pas du zero d'un champ vivant.
		//    Le critere C4 (l'etat INTERMEDIAIRE) reste tenu : par
		//    `NK_GUI_STATE_OPEN`, qui, lui, est pose par `BeginMenu` et prouve.
		//    Les remettre demandera un producteur reel : `ctx.inputId` pour le
		//    focus d'un champ texte, une notion d'apercu que NKGui n'a pas.

		// Une note = un controle soumis pendant la trame.
		// ⚠️ TAILLES FIXES, PAS DE NkString : une note se copie, se compare et
		//    ne provoque aucune allocation apres la premiere trame. NKGui est
		//    zero-STL et le reste.
		/**
		 * @struct NkGuiNote
		 * @brief Une note : un contrôle soumis pendant l'image, avec sa nature, son id, son rectangle, ses états et
		 * ses textes.
		 * @note Tailles fixes, sans NkString : une note se copie et se compare sans allocation après la première
		 *       image.
		 */
		struct NkGuiNote {
				static constexpr int32 LabelMax = 64; ///< Capacité du libellé.
				static constexpr int32 AnnexMax = 32; ///< Capacité de l'annexe.

				static constexpr int32 KeyMax = 48; ///< Capacité de la clé.

				NkGuiId id = NKGUI_ID_NONE; ///< Identifiant du widget.
				NkGuiNature nature = NkGuiNature::NK_GuiNature_Unknown; ///< Nature du widget.
				uint16 states = NK_GUI_STATE_NONE; ///< Drapeaux d'état du widget.
				int16 level = 0; ///< imbrication : -1 = couche principale, 0..N = niveau de popup
				NkRect rect = {0.f, 0.f, 0.f, 0.f}; ///< Rectangle occupé par le widget.
				char label[LabelMax] = {}; ///< Libellé du widget.
				char annex[AnnexMax] = {}; ///< raccourci, valeur affichee : vide si sans objet
				/// @brief ⚠️ LA CLE STABLE DE L'APPLICATION, et elle a une raison
				///    precise : le libelle CHANGE. « Poser » devient « Ajouter »,
				///    « auto » devient « automatique », et tout banc qui visait le
				///    libelle casse : en silence, parce qu'un controle introuvable
				///    ressemble a un controle absent. L'application pose donc une
				///    cle qui ne bouge pas (`prefs.gfx.vulkan`) A COTE du libelle,
				///    sans creer une seconde note. Vide par defaut : la plupart des
				///    controles n'en ont pas besoin.
				char key[KeyMax] = {};
		};

		// Le releve d'UNE trame. Vit dans NkGuiContext.
		/**
		 * @struct NkGuiIntrospect
		 * @brief Le relevé d'une image : les notes de tous les contrôles soumis ; il vit dans NkGuiContext.
		 * @note Plafond dur : `perdues` compte les notes qui n'ont pas tenu, et l'en-tête du relevé l'annonce.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiIntrospect {
				/// @brief Plafond dur. ⚠️ IL SE DIT : `perdues` compte ce qui n'a pas
				/// tenu, et l'en-tete du releve l'annonce. Un releve tronque en
				/// silence serait pire qu'un releve absent : il aurait l'air
				/// complet.
				static constexpr int32 Max = 4096;

				bool active = false; ///< Vrai si le relevé est en marche.
				NkVector<NkGuiNote> notes; ///< Relevé des widgets de l'image.
				int32 lost = 0; ///< notes refusees faute de place, cette trame
		};

		// ── Activation ────────────────────────────────────────────────────────
		/**
		 * @fn NkGuiIntrospectEnable
		 * @brief Allume ou éteint l'introspection du contexte.
		 * @param ctx Le contexte NKGui.
		 * @param active Vrai pour noter les contrôles des images suivantes.
		 */
		NKENTSEU_NKGUI_API void NkGuiIntrospectEnable(NkGuiContext &ctx, bool active) noexcept;
		/**
		 * @fn NkGuiIntrospectActive
		 * @brief Indique si l'introspection du contexte est allumée.
		 * @param ctx Le contexte NKGui.
		 * @return Vrai si elle est allumée.
		 */
		NKENTSEU_NKGUI_API bool NkGuiIntrospectActive(const NkGuiContext &ctx) noexcept;

		// ── Depot d'une note (appele par les widgets) ─────────────────────────
		// Sans frais quand l'introspection est eteinte : un test de booleen.
		// `rect` est pris TEL QUEL : degenere ou hors-vue, il est note et
		// marque, jamais filtre (critere C2).
		/**
		 * @fn NkGuiRecord
		 * @brief Dépose la note d'un contrôle soumis (appelé par les widgets).
		 * @param ctx Le contexte NKGui.
		 * @param nature La nature du contrôle.
		 * @param id L'id du contrôle.
		 * @param label Le libellé affiché, copié et tronqué à NkGuiNote::LabelMax - 1 octets.
		 * @param rect Le rectangle du contrôle, pris tel quel : dégénéré ou hors vue, il est noté et marqué, jamais
		 *        filtré.
		 * @param states Les drapeaux NK_GUI_STATE_* posés.
		 * @param annex Texte annexe (raccourci, valeur affichée) ; nul : aucun.
		 * @note Sans frais quand l'introspection est éteinte : un test de booléen.
		 */
		NKENTSEU_NKGUI_API void NkGuiRecord(NkGuiContext &ctx, NkGuiNature nature, NkGuiId id, const char *label,
											const NkRect &rect, uint16 states, const char *annex = nullptr) noexcept;

		/**
		 * @fn NkGuiRecordMeasure
		 * @brief Publie QUATRE NOMBRES qui ne sont pas une geometrie (nature `Mesure`).
		 * Aucun jugement geometrique n'est porte sur eux : ni « vide », ni
		 * « hors-vue ». Sert a ce qu'une application expose un etat interne
		 * qu'aucun banc ne peut atteindre autrement : le zoom et le deplacement
		 * d'une toile, par exemple, qui vivent dans `OnUI`.
		 * @param ctx Le contexte NKGui.
		 * @param key La clé stable de la mesure.
		 * @param a Premier nombre.
		 * @param b Deuxième nombre.
		 * @param c Troisième nombre.
		 * @param d Quatrième nombre.
		 */
		NKENTSEU_NKGUI_API void NkGuiRecordMeasure(NkGuiContext &ctx, const char *key, float32 a, float32 b, float32 c,
												   float32 d) noexcept;

		/**
		 * @fn NkGuiIntrospectKey
		 * @brief Donne une CLE STABLE a la DERNIERE note enregistree.
		 * ⚠️ A APPELER JUSTE APRES LE WIDGET, et le contrat est exactement
		 *    celui que `ctx.lastItemRect` impose deja : c'est la derniere note
		 *    posee qui est nommee. Un widget composite qui en pose plusieurs
		 *    verrait sa DERNIERE nommee, pas la premiere.
		 * ⚠️ ELLE NE CREE PAS DE NOTE. C'est tout l'interet : l'ancien
		 *    `UiRects::Note` ajoutait une entree a lui, en parallele de celle du
		 *    widget : deux lignes pour un seul bouton, qui divergent des que
		 *    l'une des deux se corrige. Ici il n'y a qu'une note, avec deux noms.
		 * @param ctx Le contexte NKGui.
		 * @param key La clé stable, copiée et tronquée à NkGuiNote::KeyMax - 1 octets.
		 */
		NKENTSEU_NKGUI_API void NkGuiIntrospectKey(NkGuiContext &ctx, const char *key) noexcept;

		/**
		 * @fn NkGuiIntrospectFindKey
		 * @brief Premiere note portant cette CLE stable (≠ `NkGuiIntrospectFind`,
		 * qui cherche par libelle affiche).
		 * @param ctx Le contexte NKGui, après EndFrame.
		 * @param key La clé cherchée, comparée exactement.
		 * @return La note, ou nul si aucune ne porte cette clé.
		 */
		NKENTSEU_NKGUI_API const NkGuiNote *NkGuiIntrospectFindKey(const NkGuiContext &ctx, const char *key) noexcept;

		// ── Lecture (apres EndFrame) ──────────────────────────────────────────
		/**
		 * @fn NkGuiIntrospectNotes
		 * @brief Les notes de la dernière image, à lire après EndFrame.
		 * @param ctx Le contexte NKGui.
		 * @param count Reçoit le nombre de notes.
		 * @return Le tableau des notes, possédé par le contexte et valable jusqu'à l'image suivante.
		 */
		NKENTSEU_NKGUI_API const NkGuiNote *NkGuiIntrospectNotes(const NkGuiContext &ctx, int32 &count) noexcept;

		/**
		 * @fn NkGuiIntrospectFind
		 * @brief Premiere note dont le libelle est exactement `libelle` (et, si
		 * `nature != Count`, de cette nature). nullptr si absente.
		 * ⚠️ RENDRE nullptr N'EST PAS « le controle est cache » : c'est « aucun
		 *    controle de ce nom ne s'est soumis ». Un controle invisible, lui,
		 *    EST dans le releve avec NK_GUI_STATE_EMPTY ou NK_GUI_STATE_OUT_OF_VIEW.
		 * @param ctx Le contexte NKGui, après EndFrame.
		 * @param label Le libellé cherché, comparé exactement.
		 * @param nature La nature exigée ; NkGuiNature::NK_GuiNature_Count : toute nature.
		 * @return La première note trouvée, ou nul si aucun contrôle de ce nom ne s'est soumis.
		 */
		NKENTSEU_NKGUI_API const NkGuiNote *
		NkGuiIntrospectFind(const NkGuiContext &ctx, const char *label,
							NkGuiNature nature = NkGuiNature::NK_GuiNature_Count) noexcept;

		// ── Rendu texte ───────────────────────────────────────────────────────
		/**
		 * @fn NkGuiNatureName
		 * @brief Le nom texte d'une nature, pour le relevé.
		 * @param nature La nature.
		 * @return Une chaîne statique ; « inconnu » hors des natures connues.
		 */
		NKENTSEU_NKGUI_API const char *NkGuiNatureName(NkGuiNature nature) noexcept;

		/**
		 * @fn NkGuiStatesText
		 * @brief Ecrit les etats poses sous forme « coche,grise » dans `buf`.
		 * Aucun etat pose -> « normal ». Rend le nombre d'octets ecrits.
		 * @param states Les drapeaux NK_GUI_STATE_* posés.
		 * @param buf Le tampon qui reçoit le texte, terminé par zéro.
		 * @param capacity Taille du tampon, en octets ; 0 ou moins : rien n'est écrit.
		 * @return Le nombre d'octets écrits, sans le zéro final.
		 */
		NKENTSEU_NKGUI_API int32 NkGuiStatesText(uint16 states, char *buf, int32 capacity) noexcept;

		/**
		 * @fn NkGuiIntrospectWrite
		 * @brief Ecrit le releve dans un fichier, une ligne par controle, precede d'un
		 * en-tete qui COMPTE. Rend false si l'introspection est eteinte ou si
		 * l'ecriture echoue.
		 *
		 * ⚠️ ECRIT PAR fwrite, JAMAIS PAR UN FORMATEUR A MARQUEURS. Un libelle
		 *    contenant une accolade : un extrait de code, une regle CSS, un
		 *    JSON dans un champ : verrait son corps disparaitre en silence si
		 *    ce releve passait par NkFormat. La porte du depot le dit, et un
		 *    instrument de mesure est precisement le dernier endroit ou l'on
		 *    peut se permettre de perdre du texte.
		 *
		 * ⚠️ N'ECRIT QUE SI LE CONTENU A CHANGE depuis le dernier appel : une
		 *    ecriture par trame saturerait le disque, et un fichier reecrit en
		 *    permanence est illisible par le script qui le lit au meme moment.
		 *    Passer `toujours = true` force l'ecriture (releve unique de banc).
		 * @param ctx Le contexte NKGui, après EndFrame.
		 * @param path Le fichier à écrire.
		 * @param always Vrai pour écrire même si le contenu n'a pas changé (relevé unique de banc).
		 * @return Faux si l'introspection est éteinte ou si l'écriture échoue ; vrai sinon, y compris quand rien n'a
		 *         changé.
		 */
		NKENTSEU_NKGUI_API bool NkGuiIntrospectWrite(const NkGuiContext &ctx, const char *path,
													 bool always = false) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIINTROSPECT_H__
