/**
 * @file NkUIWidgets.h
 * @brief Tous les widgets NkUI : API immédiat-mode.
 * @details @Paradigme
 *          Chaque widget est une fonction qui :
 *            1. Calcule son rect (via NkUILayout)
 *            2. Gère les interactions (hover, clic, drag, clavier)
 *            3. Délègue le dessin au DrawList (ou au ShapeOverride si défini)
 *            4. Retourne un résultat (bool pressé, float modifié, etc.)
 *
 *          Convention d'ID :
 *            Les widgets prennent un "label" : "Mon Bouton" ou "Mon Bouton##id_unique"
 *            La partie après ## sert uniquement à l'ID (invisible à l'écran).
 *            "##hidden" : pas d'étiquette, ID = "hidden".
 *
 *          ShapeOverride :
 *            Si l'utilisateur a enregistré un override pour ce type de widget,
 *            le dessin par défaut est remplacé par son callback. L'interaction
 *            (hover/clic) fonctionne toujours normalement.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIWIDGETS_H__
#define __NKENTSEU_NKUI_NKUIWIDGETS_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Public widget API declarations.
 * Main data: Buttons, sliders, combo, table, text inputs, helpers.
 * Change this file when: Adding/removing widget APIs or signatures.
 */

#include "NKUI/NkUIContext.h"
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIFont.h"

namespace nkentseu {
	namespace nkui {
		// ============================================================
		// Helpers de label
		// ============================================================

		/**
		 * @struct NkUILabelParts
		 * @brief Les deux parts d'un libellé « Texte##id » : le texte affiché et l'identifiant.
		 */
		struct NkUILabelParts {
				char label[256] = {}; ///< la partie visible de l'étiquette
				char id[128] = {}; ///< la partie qui sert d'identifiant
		};

		/**
		 * @fn NkParseLabel
		 * @brief Sépare un libellé « Texte##id » en texte visible et identifiant ; sans « ## », le texte sert aux deux.
		 * @param raw Libellé brut (nullptr rend deux chaînes vides) ; le texte est coupé à 255 octets, l'identifiant
		 *            à 127.
		 * @return Les deux parties, copiées dans la structure.
		 */
		NKUI_API NkUILabelParts NkParseLabel(const char *raw) noexcept;
		/**
		 * @fn NkLabelToID
		 * @brief L'identifiant d'un libellé : la partie après « ## » si elle existe, sinon le texte, haché par
		 *        ctx.GetID.
		 * @param ctx Contexte dont la pile d'identifiants préfixe le hachage.
		 * @param raw Libellé brut, « Texte » ou « Texte##id ».
		 * @return L'identifiant du widget.
		 */
		NKUI_API NkUIID NkLabelToID(NkUIContext &ctx, const char *raw) noexcept;

		// ============================================================
		// Options pour les widgets
		// ============================================================

		/**
		 * @enum NkUISliderValuePlacement
		 * @brief Où un curseur affiche sa valeur : au-dessus ou au-dessous du bouton, à gauche ou à droite de la piste,
		 *        dans le libellé, ou nulle part.
		 */
		enum class NkUISliderValuePlacement : uint8 {
			NK_UISliderValuePlacement_Above_Thumb = 0, ///< valeur au-dessus du bouton
			NK_UISliderValuePlacement_Below_Thumb = 1, ///< valeur au-dessous du bouton
			NK_UISliderValuePlacement_Left_Of_Slider = 2, ///< valeur à gauche du curseur
			NK_UISliderValuePlacement_Right_Of_Slider = 3, ///< valeur à droite du curseur
			NK_UISliderValuePlacement_In_Label = 4, ///< valeur dans l'étiquette
			NK_UISliderValuePlacement_Hidden = 5 ///< valeur cachée
		};

		/**
		 * @struct NkUISliderValueOptions
		 * @brief Réglages de l'affichage de la valeur d'un curseur (position, décalage, écart, suivi du bouton).
		 */
		struct NkUISliderValueOptions {
				/// @brief où la valeur s'affiche
				NkUISliderValuePlacement placement = NkUISliderValuePlacement::NK_UISliderValuePlacement_Above_Thumb;
				NkVec2 offset = {0.f, 0.f}; ///< Décalage relatif final (pixels)
				float32 gap = 4.f;			///< Espacement de base vis-à-vis du slider
				bool followThumb = true;	///< Above/Below: suit le thumb si true, sinon centré sur slider
		};

		/**
		 * @struct NkUITextInputOptions
		 * @brief Réglages des saisies de texte : texte tapé accepté, répétition des touches d'effacement (délai et
		 *        cadence en secondes), Entrée en multiligne, interligne, espacement et retour à la ligne.
		 */
		struct NkUITextInputOptions {
				bool allowTextInput = true; ///< le texte tapé est accepté
				bool repeatBackspace = true; ///< la touche Retour arrière se répète
				bool repeatDelete = true; ///< la touche Suppr se répète
				bool allowEnterNewLine = true; ///< Entrée ajoute une ligne en multiligne
				float32 repeatDelay = 0.35f; ///< délai avant la répétition, en secondes
				float32 repeatRate = 0.05f; ///< intervalle entre deux répétitions, en secondes
				float32 multilineLineSpacing = 1.2f; ///< interligne en multiligne
				float32 multilineCharSpacing = 0.35f; ///< espacement des caractères en multiligne
				bool multilineWrap = true; ///< retour à la ligne automatique en multiligne
		};

		/**
		 * @struct NkUIListBoxOptions
		 * @brief Réglages d'une liste : sélection multiple dans selectedMask (au moins numItems cases), bascule au
		 *        clic, Ctrl exigé pour ajouter.
		 */
		struct NkUIListBoxOptions {
				bool multiSelect = false; ///< plusieurs éléments peuvent être choisis
				bool toggleSelection = true; ///< un clic sur un élément choisi le retire
				bool requireCtrlForMulti = false; ///< Ctrl est exigé pour ajouter à la sélection
				bool *selectedMask = nullptr; ///< une case par élément, pour la sélection multiple
				int32 selectedMaskCount = 0; ///< nombre de cases de selectedMask
		};

		// ============================================================
		// NkUIWidgets : namespace de tous les widgets
		// ============================================================

		/**
		 * @struct NkUI
		 * @brief Les widgets de NKUI en mode immédiat : des fonctions statiques appelées à chaque image, qui placent,
		 *        dessinent et rendent le résultat de l'interaction.
		 */
		struct NKUI_API NkUI {
				// ── Layout ────────────────────────────────────────────────────────────────
				/**
				 * @fn BeginRow
				 * @brief Ouvre une rangée : les éléments suivants se placent à la suite sur une même ligne.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param height Hauteur de la rangée ; 0 prend la hauteur d'un élément du thème.
				 */
				static void BeginRow(NkUIContext &ctx, NkUILayoutStack &ls, float32 height = 0) noexcept;
				/**
				 * @fn EndRow
				 * @brief Ferme la rangée et avance le curseur parent de sa hauteur plus l'espacement.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndRow(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn BeginColumn
				 * @brief Ouvre une colonne : les éléments suivants s'empilent vers le bas.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param width Largeur de la colonne ; 0 prend la largeur restante du parent.
				 */
				static void BeginColumn(NkUIContext &ctx, NkUILayoutStack &ls, float32 width = 0) noexcept;
				/**
				 * @fn EndColumn
				 * @brief Ferme la colonne et avance le curseur parent de la hauteur remplie.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndColumn(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn BeginGroup
				 * @brief Ouvre un groupe : une colonne avec une marge intérieure.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param label Libellé : s'il n'est pas vide, une ligne est réservée en haut, mais le texte n'est pas
				 *              dessiné.
				 * @param border Ignoré pour l'instant : aucune bordure n'est dessinée.
				 */
				static void BeginGroup(NkUIContext &ctx, NkUILayoutStack &ls, const char *label = nullptr,
									   bool border = true) noexcept;
				/**
				 * @fn EndGroup
				 * @brief Ferme le groupe et avance le curseur parent de sa hauteur, marge du bas comprise.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndGroup(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn BeginGrid
				 * @brief Ouvre une grille de cellules de largeur égale.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param columns Nombre de colonnes ; 0 ou moins en donne 1.
				 * @param cellH Hauteur d'une cellule ; 0 prend la hauteur d'un élément du thème.
				 * @return Faux si la pile de mise en page est pleine (rien n'est ouvert : ne pas appeler EndGrid).
				 */
				static bool BeginGrid(NkUIContext &ctx, NkUILayoutStack &ls, int32 columns, float32 cellH = 0) noexcept;
				/**
				 * @fn EndGrid
				 * @brief Ferme la grille (comme EndColumn).
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndGrid(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn BeginScrollRegion
				 * @brief Ouvre une zone défilante découpée à rect ; la molette la fait défiler quand la souris la
				 *        survole.
				 * @param ctx Contexte de l'interface ; le découpage se fait sur ctx.dl.
				 * @param ls Pile de mise en page.
				 * @param id Identifiant de la zone (haché par ctx.GetID).
				 * @param rect Rectangle de la zone en pixels.
				 * @param scrollX Défilement horizontal, lu ici et mis à jour par EndScrollRegion ; nullptr : il repart
				 *                de 0 à chaque image.
				 * @param scrollY Défilement vertical, lu ici et mis à jour par EndScrollRegion ; nullptr : il repart de
				 *                0 à chaque image.
				 * @return Faux si la pile de mise en page est pleine (rien n'est ouvert : ne pas appeler
				 *         EndScrollRegion).
				 */
				static bool BeginScrollRegion(NkUIContext &ctx, NkUILayoutStack &ls, const char *id, NkRect rect,
											  float32 *scrollX = nullptr, float32 *scrollY = nullptr) noexcept;
				/**
				 * @fn EndScrollRegion
				 * @brief Ferme la zone : applique la molette, borne le défilement au contenu et dessine les barres
				 *        utiles.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndScrollRegion(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn BeginSplit
				 * @brief Ouvre un partage en deux panneaux, dessine la poignée et place le premier panneau.
				 * @param ctx Contexte de l'interface ; la poignée se dessine sur ctx.dl.
				 * @param ls Pile de mise en page.
				 * @param id Identifiant du partage (haché par ctx.GetID).
				 * @param rect Rectangle total en pixels.
				 * @param vertical Vrai : panneaux côte à côte ; faux : l'un au-dessus de l'autre.
				 * @param ratio Part du premier panneau, de 0 à 1, mise à jour quand on tire la poignée ; nullptr prend
				 *              0,5 à chaque image.
				 * @return Faux si la pile de mise en page est pleine.
				 */
				static bool BeginSplit(NkUIContext &ctx, NkUILayoutStack &ls, const char *id, NkRect rect,
									   bool vertical = true, float32 *ratio = nullptr) noexcept;
				/**
				 * @fn BeginSplitPane2
				 * @brief Passe au second panneau du partage ouvert par BeginSplit : de l'autre côté de la poignée, il
				 *        prend le reste du rectangle total (à droite en partage vertical, en dessous sinon).
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @return Faux si le sommet de la pile n'est pas un partage.
				 */
				static bool BeginSplitPane2(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn EndSplit
				 * @brief Ferme le partage ; il ne se ferme que si BeginSplitPane2 a été appelé, sinon il reste sur la
				 *        pile.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void EndSplit(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;

				// Contrainte du prochain item
				/**
				 * @fn SetNextWidth
				 * @brief Fixe la largeur du prochain élément.
				 * @param ctx Inutilisé.
				 * @param ls Pile de mise en page ; sans nœud ouvert, rien ne change.
				 * @param w Largeur en pixels.
				 */
				static void SetNextWidth(NkUIContext &ctx, NkUILayoutStack &ls, float32 w) noexcept;
				/**
				 * @fn SetNextHeight
				 * @brief Fixe la hauteur du prochain élément.
				 * @param ctx Inutilisé.
				 * @param ls Pile de mise en page ; sans nœud ouvert, rien ne change.
				 * @param h Hauteur en pixels.
				 */
				static void SetNextHeight(NkUIContext &ctx, NkUILayoutStack &ls, float32 h) noexcept;
				/**
				 * @fn SetNextWidthPct
				 * @brief Fixe la largeur du prochain élément en part de la largeur disponible.
				 * @param ctx Inutilisé.
				 * @param ls Pile de mise en page ; sans nœud ouvert, rien ne change.
				 * @param p Part de la largeur disponible.
				 */
				static void SetNextWidthPct(NkUIContext &ctx, NkUILayoutStack &ls, float32 p) noexcept;
				/**
				 * @fn SetNextGrow
				 * @brief Le prochain élément prend toute la largeur restante.
				 * @param ctx Inutilisé.
				 * @param ls Pile de mise en page ; sans nœud ouvert, rien ne change.
				 */
				static void SetNextGrow(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn SameLine
				 * @brief Place l'élément suivant sur la même ligne que le précédent.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param offset Décalage horizontal ; s'il est positif, il remplace l'espacement.
				 * @param spacing Espacement horizontal ; négatif prend celui du thème.
				 */
				static void SameLine(NkUIContext &ctx, NkUILayoutStack &ls, float32 offset = 0,
									 float32 spacing = -1.f) noexcept;
				/**
				 * @fn NewLine
				 * @brief Revient à la ligne : le curseur repart au bord gauche, une hauteur d'élément plus bas.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 */
				static void NewLine(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn Spacing
				 * @brief Ajoute un espace vertical.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param px Hauteur en pixels ; 0 ou moins prend l'espacement de section du thème.
				 */
				static void Spacing(NkUIContext &ctx, NkUILayoutStack &ls, float32 px = -1.f) noexcept;
				/**
				 * @fn Separator
				 * @brief Trace une ligne horizontale sur la largeur disponible et descend de 8 pixels.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 */
				static void Separator(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl) noexcept;

				// ── Texte / Labels ────────────────────────────────────────────────────────
				/**
				 * @fn Text
				 * @brief Une ligne de texte ; un texte nul ou vide ne fait rien.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param text Texte en UTF-8.
				 * @param col Couleur ; un alpha nul (la valeur par défaut) prend la couleur de texte du thème.
				 */
				static void Text(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								 const char *text, NkColor col = {0, 0, 0, 0}) noexcept;
				/**
				 * @fn TextSmall
				 * @brief Une ligne de texte dans la couleur secondaire du thème.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param text Texte en UTF-8.
				 */
				static void TextSmall(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *text) noexcept;
				/**
				 * @fn TextColored
				 * @brief Une ligne de texte dans une couleur choisie.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param col Couleur du texte.
				 * @param text Texte en UTF-8.
				 */
				static void TextColored(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										NkColor col, const char *text) noexcept;
				/**
				 * @fn TextWrapped
				 * @brief Texte renvoyé à la ligne dans la largeur disponible ; la hauteur réservée est estimée d'après
				 *        la largeur totale du texte.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param text Texte en UTF-8.
				 */
				static void TextWrapped(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *text) noexcept;
				/**
				 * @fn LabelValue
				 * @brief Une rangée « libellé valeur » : le libellé en couleur secondaire, puis la valeur.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé, affiché tel quel.
				 * @param value Valeur, affichée telle quelle.
				 */
				static void LabelValue(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *label, const char *value) noexcept;

				// ── Boutons ───────────────────────────────────────────────────────────────
				/**
				 * @fn Button
				 * @brief Bouton à libellé.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param size Taille en pixels ; 0 sur un axe s'adapte au texte et à la hauteur du thème.
				 * @return Vrai à l'image où le bouton est relâché sous la souris après avoir été pressé.
				 */
				static bool Button(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								   const char *label, NkVec2 size = {0, 0}) noexcept;
				/**
				 * @fn ButtonSmall
				 * @brief Bouton plus serré (marges de 5 et 3 pixels).
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @return Vrai au clic, comme Button.
				 */
				static bool ButtonSmall(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label) noexcept;
				/**
				 * @fn ButtonImage
				 * @brief Bouton fait d'une image.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param texId Texture ; elle sert aussi d'identifiant : deux boutons de la même texture se confondent.
				 * @param size Taille en pixels.
				 * @param tint Teinte de l'image.
				 * @return Vrai au clic.
				 */
				static bool ButtonImage(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, uint32 texId,
										NkVec2 size, NkColor tint = NkColor::White) noexcept;
				/**
				 * @fn InvisibleButton
				 * @brief Zone cliquable sans dessin.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param id Identifiant, haché tel quel par ctx.GetID (pas de découpe « ## »).
				 * @param size Taille en pixels.
				 * @return Vrai au clic.
				 */
				static bool InvisibleButton(NkUIContext &ctx, NkUILayoutStack &ls, const char *id,
											NkVec2 size) noexcept;

				// ── Checkbox / Radio / Toggle ─────────────────────────────────────────────
				/**
				 * @fn Checkbox
				 * @brief Case à cocher avec son libellé ; un clic inverse value.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value La valeur cochée, lue et modifiée.
				 * @return Vrai à l'image où la valeur a changé.
				 */
				static bool Checkbox(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, bool &value) noexcept;
				/**
				 * @fn RadioButton
				 * @brief Bouton radio : choisi quand selected vaut value.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé ; l'identifiant mêle le libellé et value.
				 * @param selected Le choix courant du groupe ; reçoit value au clic.
				 * @param value La valeur de ce bouton.
				 * @return Vrai à l'image où ce bouton a été choisi.
				 */
				static bool RadioButton(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, int32 &selected, int32 value) noexcept;
				/**
				 * @fn Toggle
				 * @brief Interrupteur avec son libellé ; un clic inverse value.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value L'état, lu et modifié.
				 * @return Vrai à l'image où l'état a changé.
				 */
				static bool Toggle(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								   const char *label, bool &value) noexcept;

				// ── Sliders ───────────────────────────────────────────────────────────────
				/**
				 * @fn SliderFloat
				 * @brief Curseur horizontal sur un réel ; le libellé s'affiche à droite de la piste.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value La valeur, lue et modifiée ; bornée à [vmin, vmax] seulement pendant qu'on tire.
				 * @param vmin Borne basse.
				 * @param vmax Borne haute.
				 * @param fmt Format d'affichage de la valeur (NkSnprintf) ; nullptr prend « %.2f ».
				 * @param width Largeur totale ; 0 prend 200 pixels, plus la place du libellé et de la valeur.
				 * @param valueOpts Affichage de la valeur ; nullptr prend les réglages par défaut (au-dessus du
				 *                  bouton).
				 * @return Vrai aux images où la valeur a changé.
				 */
				static bool SliderFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, float32 &value, float32 vmin, float32 vmax,
										const char *fmt = "%.2f", float32 width = 0,
										const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @fn SliderInt
				 * @brief Curseur sur un entier : SliderFloat au format « %.0f », puis arrondi.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value La valeur, lue et modifiée (arrondie par ajout de 0,5 : une valeur négative est arrondie
				 *              vers zéro).
				 * @param vmin Borne basse.
				 * @param vmax Borne haute.
				 * @param width Largeur totale ; 0 comme SliderFloat.
				 * @param valueOpts Affichage de la valeur ; nullptr prend les réglages par défaut.
				 * @return Vrai aux images où la valeur a changé.
				 */
				static bool SliderInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, int32 &value, int32 vmin, int32 vmax, float32 width = 0,
									  const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @fn SliderFloat2
				 * @brief Deux curseurs côte à côte pour values[0] et values[1].
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé, affiché près du premier curseur ; les deux curseurs prennent les
				 *              identifiants « <label>0 » et « <label>1 ».
				 * @param values Tableau d'au moins deux réels, lus et modifiés.
				 * @param vmin Borne basse.
				 * @param vmax Borne haute.
				 * @param width Largeur totale, partagée en deux moitiés côte à côte (dans une rangée). Avec 0, les deux
				 *              moitiés se partagent la place qui reste à droite du curseur.
				 * @param valueOpts Affichage de la valeur des deux curseurs.
				 * @return Vrai si l'un des deux a changé.
				 */
				static bool SliderFloat2(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										 const char *label, float32 *values, float32 vmin, float32 vmax,
										 float32 width = 0, const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @fn DragFloat
				 * @brief Champ réel qu'on règle en tirant la souris horizontalement ; il affiche la valeur au format «
				 *        %.3f », sans le libellé.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé : sert à l'identifiant et réserve sa largeur, mais n'est pas dessiné.
				 * @param value La valeur, lue et modifiée.
				 * @param speed Variation par pixel de déplacement.
				 * @param vmin Borne basse.
				 * @param vmax Borne haute.
				 * @return Vrai aux images où la souris a bougé pendant qu'on tire.
				 */
				static bool DragFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, float32 &value, float32 speed = 0.01f, float32 vmin = -1e9f,
									  float32 vmax = 1e9f) noexcept;
				/**
				 * @fn DragInt
				 * @brief Champ entier qu'on règle en tirant : DragFloat, puis arrondi et borné.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé : sert à l'identifiant, n'est pas dessiné.
				 * @param value La valeur, lue et modifiée.
				 * @param speed Variation par pixel de déplacement.
				 * @param vmin Borne basse.
				 * @param vmax Borne haute.
				 * @return Vrai aux images où la souris a bougé pendant qu'on tire.
				 */
				static bool DragInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									const char *label, int32 &value, float32 speed = 1.f, int32 vmin = INT32_MIN,
									int32 vmax = INT32_MAX) noexcept;

				// ── Input texte ───────────────────────────────────────────────────────────
				/**
				 * @fn InputText
				 * @brief Champ de texte sur une ligne : clic pour le focus, flèches, Début et Fin, effacement, saisie
				 *        UTF-8 ; Échap ou Tab rend le focus.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id », affiché à droite du champ.
				 * @param buf Tampon du texte, terminé par un zéro, modifié sur place.
				 * @param bufSize Taille du tampon en octets ; 0 ou moins, ou buf nul, ne fait rien.
				 * @param width Largeur du champ ; 0 prend 200 pixels.
				 * @param opts Réglages de saisie ; nullptr prend les valeurs par défaut.
				 * @return Vrai aux images où le texte a changé.
				 */
				static bool InputText(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, char *buf, int32 bufSize, float32 width = 0,
									  const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @fn InputInt
				 * @brief Champ entier tapé au clavier, par InputText.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value La valeur, mise à jour dès que le texte tapé se lit comme un entier.
				 * @param opts Réglages de saisie ; nullptr prend les valeurs par défaut.
				 * @return Vrai aux images où la valeur a été mise à jour.
				 */
				static bool InputInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, int32 &value,
									 const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @fn InputFloat
				 * @brief Champ réel tapé au clavier, par InputText.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param value La valeur, mise à jour dès que le texte tapé se lit comme un réel.
				 * @param fmt Format d'affichage hors saisie (NkSnprintf) ; nullptr prend « %.3f ».
				 * @param opts Réglages de saisie ; nullptr prend les valeurs par défaut.
				 * @return Vrai aux images où la valeur a été mise à jour.
				 */
				static bool InputFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *label, float32 &value, const char *fmt = "%.3f",
									   const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @fn InputMultiline
				 * @brief Zone de texte sur plusieurs lignes, avec défilement à la molette et retour à la ligne au
				 *        choix.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param buf Tampon du texte, terminé par un zéro, modifié sur place.
				 * @param bufSize Taille du tampon en octets.
				 * @param size Taille de la zone ; 0 sur un axe prend 200 de large ou 80 de haut.
				 * @param opts Réglages de saisie (Entrée, interligne, retour à la ligne) ; nullptr prend les valeurs
				 *             par défaut.
				 * @return Vrai aux images où le texte a changé.
				 */
				static bool InputMultiline(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										   const char *label, char *buf, int32 bufSize, NkVec2 size = {0, 0},
										   const NkUITextInputOptions *opts = nullptr) noexcept;

				// ── Combo / List ──────────────────────────────────────────────────────────
				/**
				 * @fn Combo
				 * @brief Liste déroulante : un clic l'ouvre, un clic sur un élément le choisit, un clic ailleurs la
				 *        ferme.
				 * @param ctx Contexte de l'interface ; la liste ouverte se dessine sur la couche des surgissants.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id », affiché à droite.
				 * @param selected Indice choisi, lu et modifié ; hors bornes, rien n'est affiché.
				 * @param items Tableau des textes des éléments.
				 * @param numItems Nombre d'éléments ; la liste en montre 8 au plus et, au-delà, défile à la molette (un
				 *                 élément par cran), avec une barre de défilement.
				 * @param width Largeur du champ ; 0 prend 160 pixels.
				 * @return Vrai à l'image où un élément a été choisi.
				 */
				static bool Combo(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								  const char *label, int32 &selected, const char *const *items, int32 numItems,
								  float32 width = 0) noexcept;
				/**
				 * @fn ListBox
				 * @brief Liste d'éléments, large de 200 pixels, qui défile à la molette.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé : sert à l'identifiant, n'est pas dessiné.
				 * @param selected Indice choisi, lu et modifié (le dernier cliqué en sélection multiple).
				 * @param items Tableau des textes des éléments.
				 * @param numItems Nombre d'éléments.
				 * @param visibleCount Nombre de lignes visibles, qui fixe la hauteur.
				 * @param opts Sélection multiple ; nullptr pour une sélection simple.
				 * @return Vrai à l'image où la sélection a changé.
				 */
				static bool ListBox(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									const char *label, int32 &selected, const char *const *items, int32 numItems,
									int32 visibleCount = 6, const NkUIListBoxOptions *opts = nullptr) noexcept;

				// ── ProgressBar ───────────────────────────────────────────────────────────
				/**
				 * @fn ProgressBar
				 * @brief Barre de progression horizontale.
				 * @param ctx Contexte de l'interface (thème, et police active pour le texte).
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param fraction Avancement, borné à [0, 1].
				 * @param size Taille ; 0 sur un axe prend 200 de large ou une demi-hauteur d'élément.
				 * @param overlay Texte centré sur la barre ; nullptr ou vide pour aucun.
				 */
				static void ProgressBar(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, float32 fraction,
										NkVec2 size = {0, 0}, const char *overlay = nullptr) noexcept;
				/**
				 * @fn ProgressBarVertical
				 * @brief Barre de progression verticale, remplie du bas vers le haut.
				 * @param ctx Contexte de l'interface (thème, et police active pour le texte).
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param fraction Avancement, borné à [0, 1].
				 * @param size Taille ; 0 sur un axe prend 0,7 hauteur d'élément de large ou 140 de haut.
				 * @param overlay Texte centré sur la barre ; nullptr ou vide pour aucun.
				 */
				static void ProgressBarVertical(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl,
												float32 fraction, NkVec2 size = {0, 0},
												const char *overlay = nullptr) noexcept;
				/**
				 * @fn ProgressBarCircular
				 * @brief Anneau de progression, rempli dans le sens horaire à partir du haut.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police du texte central.
				 * @param fraction Avancement, borné à [0, 1].
				 * @param diameter Diamètre ; 0 prend 72 pixels.
				 * @param overlay Texte centré ; nullptr ou vide pour aucun.
				 */
				static void ProgressBarCircular(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
												float32 fraction, float32 diameter = 0.f,
												const char *overlay = nullptr) noexcept;

				// ── ColorPicker ───────────────────────────────────────────────────────────
				/**
				 * @fn ColorButton
				 * @brief Pastille de couleur cliquable, posée sur un damier qui montre la transparence.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id », affiché à droite.
				 * @param col Couleur affichée ; elle n'est pas modifiée.
				 * @param size Côté de la pastille en pixels.
				 * @return Vrai au clic sur la pastille.
				 */
				static bool ColorButton(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, NkColor &col, float32 size = 20.f) noexcept;
				/**
				 * @fn ColorPicker
				 * @brief Sélecteur de couleur, carré de colorPickerW de côté plus 30 pixels : une roue (teinte par
				 *        l'angle, saturation par la distance au centre) et, dessous, une barre de valeur. Un clic dans
				 *        l'une ou l'autre puis un glisser règlent la couleur.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police (inutilisée : rien n'est écrit).
				 * @param label Libellé, qui ne sert qu'à l'identifiant (« Texte » ou « Texte##id »).
				 * @param col Couleur lue et modifiée ; son alpha est gardé.
				 * @return Vrai à l'image où la couleur a changé.
				 */
				static bool ColorPicker(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, NkColor &col) noexcept;

				// ── Tree ──────────────────────────────────────────────────────────────────
				/**
				 * @fn TreeNode
				 * @brief Nœud d'arbre repliable ; un clic l'ouvre ou le ferme, et l'état est gardé d'une image
				 *        à l'autre.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Libellé « Texte » ou « Texte##id ».
				 * @param open État ouvert tenu par l'appelant ; nullptr le garde dans NKUI (8192 nœuds au plus).
				 * @return Vrai si le nœud est ouvert : les éléments suivants sont alors décalés, et TreePop doit
				 *         suivre.
				 */
				static bool TreeNode(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, bool *open = nullptr) noexcept;
				/**
				 * @fn TreePop
				 * @brief Annule le décalage d'un TreeNode ouvert ; à n'appeler que si TreeNode a rendu vrai.
				 * @param ctx Inutilisé.
				 * @param ls Pile de mise en page.
				 */
				static void TreePop(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;

				// ── Table ─────────────────────────────────────────────────────────────────
				/**
				 * @fn BeginTable
				 * @brief Ouvre une table : fond d'en-tête et grille de columns colonnes ; la ligne choisie est gardée
				 *        d'une image à l'autre.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Inutilisée.
				 * @param id Identifiant de la table ; nullptr ou vide prend « ##table ».
				 * @param columns Nombre de colonnes ; 0 ou moins en donne 1.
				 * @param width Largeur ; 0 prend celle du parent, ou 200 pixels sans parent.
				 * @return Faux si 64 tables sont déjà ouvertes l'une dans l'autre.
				 */
				static bool BeginTable(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *id, int32 columns, float32 width = 0) noexcept;
				/**
				 * @fn TableHeader
				 * @brief Une cellule d'en-tête : le texte dans la cellule suivante de la grille.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param font Police.
				 * @param label Texte de l'en-tête.
				 */
				static void TableHeader(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label) noexcept;
				/**
				 * @fn TableNextRow
				 * @brief Commence une ligne : un clic dessus la choisit ; la ligne choisie est surlignée.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Liste de dessin.
				 * @param striped Vrai pour colorer une ligne sur deux.
				 * @return Faux si aucune table n'est ouverte.
				 */
				static bool TableNextRow(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl,
										 bool striped = true) noexcept;
				/**
				 * @fn TableNextCell
				 * @brief Compte la cellule suivante ; la place vient de la grille, au prochain élément.
				 * @param ctx Inutilisé.
				 * @param ls Inutilisé.
				 */
				static void TableNextCell(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @fn EndTable
				 * @brief Ferme la table, garde la ligne choisie et ferme la grille.
				 * @param ctx Contexte de l'interface.
				 * @param ls Pile de mise en page.
				 * @param dl Inutilisée.
				 */
				static void EndTable(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl) noexcept;

				// ── Tooltip ───────────────────────────────────────────────────────────────
				/**
				 * @fn Tooltip
				 * @brief Infobulle près de la souris, après le délai du thème, tant que le même widget est survolé.
				 * @param ctx Contexte ; l'infobulle se dessine sur sa couche du dessus.
				 * @param dl Inutilisée.
				 * @param font Police.
				 * @param text Texte ; nul ou vide ne fait rien.
				 */
				static void Tooltip(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *text) noexcept;
				/**
				 * @fn SetTooltip
				 * @brief Retient le texte d'une infobulle ; FlushPendingTooltip l'affichera.
				 * @param ctx Inutilisé.
				 * @param text Texte, gardé sur 511 octets au plus ; nul ou vide efface l'infobulle en attente.
				 */
				static void SetTooltip(NkUIContext &ctx, const char *text) noexcept;

				// ── Helpers de dessin ─────────────────────────────────────────────────────
				/**
				 * @fn DrawWidgetBg
				 * @brief Dessine le fond et la bordure d'un widget selon son genre et son état.
				 * @param dl Liste de dessin.
				 * @param t Thème.
				 * @param r Rectangle du widget.
				 * @param type Genre : bouton, saisie, case ou radio ; les autres prennent le fond secondaire.
				 * @param state État : survolé, actif, avec le focus ou désactivé.
				 */
				static void DrawWidgetBg(NkUIDrawList &dl, const NkUITheme &t, NkRect r, NkUIWidgetType type,
										 NkUIWidgetState state) noexcept;
				/**
				 * @fn DrawLabel
				 * @brief Dessine un texte centré, ou aligné à gauche avec la marge du thème, coupé à la largeur du
				 *        rectangle.
				 * @param dl Liste de dessin.
				 * @param f Police.
				 * @param t Thème.
				 * @param r Rectangle où écrire.
				 * @param text Texte ; nul ou vide ne fait rien.
				 * @param centered Vrai pour centrer.
				 */
				static void DrawLabel(NkUIDrawList &dl, NkUIFont &f, const NkUITheme &t, NkRect r, const char *text,
									  bool centered = false) noexcept;
				/**
				 * @fn CalcState
				 * @brief Calcule l'état d'un widget et prend la main : survol (hot) et clic (actif) si sa fenêtre
				 *        reçoit les entrées.
				 * @param ctx Contexte de l'interface.
				 * @param id Identifiant du widget.
				 * @param r Rectangle sensible.
				 * @param enabled Faux rend NK_UIWidgetState_Disabled sans rien d'autre.
				 * @return Les drapeaux d'état combinés.
				 */
				static NkUIWidgetState CalcState(NkUIContext &ctx, NkUIID id, NkRect r, bool enabled = true) noexcept;

				/**
				 * @fn FlushPendingTooltip
				 * @brief Affiche l'infobulle retenue par SetTooltip ; à appeler une fois par image, après les widgets.
				 * @param ctx Contexte de l'interface.
				 * @param font Police.
				 */
				static void FlushPendingTooltip(NkUIContext &ctx, NkUIFont &font) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIWIDGETS_H__
