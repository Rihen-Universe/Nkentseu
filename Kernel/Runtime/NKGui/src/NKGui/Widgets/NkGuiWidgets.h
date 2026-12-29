// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIWIDGETS_H__
#define __NKENTSEU_NKGUI_NKGUIWIDGETS_H__
// -----------------------------------------------------------------------------
// @File    NkGuiWidgets.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiWidgets.h
 * @brief Les widgets immédiats : boutons, cases, champs, curseurs, conteneurs, fenêtres, docks, tables, menus,
 * popups.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 */

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiContext.h"

namespace nkentseu {
	namespace nkgui {

		// ── Convention `##id` des libelles (2026-08-17) ──────────────────────
		// Tout ce qui suit `##` dans un libelle sert a l'IDENTITE, jamais a
		// l'AFFICHAGE : `Rechercher##filtre` s'affiche « Rechercher » et reste
		// identifie par la chaine complete (GetId hache tout, INCHANGE — deux
		// widgets « OK##a » / « OK##b » restent distincts). Renvoie la borne de
		// fin de la partie AFFICHEE : premier `##`, ou fin de chaine. Un libelle
		// entierement `##...` a une partie affichee VIDE (widget sans texte).
		/**
		 * @fn LabelEnd
		 * @brief Fin de la partie affichée d'un libellé : ce qui suit `##` sert à l'identité, jamais à l'affichage.
		 * @param label Le libellé (peut être nul).
		 * @return Le premier `##` du libellé, ou sa fin s'il n'en a pas ; nullptr si `label` est nul.
		 */
		NKENTSEU_NKGUI_API const char *LabelEnd(const char *label) noexcept;

		// ── Glisser-deposer (2026-08-17) — API minimale ──────────────────────
		// La bibliotheque porte l'etat, gere le survol, le fantome et la
		// livraison ; l'application DECLARE (meme conception que l'occultation
		// par couches). Pas de multi-selection glissee, pas d'annulation
		// animee : le minimum qui debloque le reparentage d'arbre et le
		// glisser d'assets.
		//
		// True tant qu'un glisser DEPUIS le dernier widget soumis est en cours
		// (demarre apres ~4 px de mouvement souris maintenue sur ce widget).
		/**
		 * @fn BeginDragSource
		 * @brief Ouvre la source d'un glisser sur le dernier widget soumis (`lastItemId`).
		 * @param ctx Le contexte NKGui.
		 * @return Vrai tant qu'un glisser parti de ce widget est en cours ; le glisser démarre quand la souris,
		 *         appuyée sur le widget (`activeId`), s'est éloignée de plus de 4 px.
		 * @note Exemples non compilés : Docs/exemples/Runtime/NKGui/a_compiler/NkGuiWidgets.md (glisser-déposer).
		 */
		NKENTSEU_NKGUI_API bool BeginDragSource(NkGuiContext &ctx) noexcept;
		// Charge TYPEE, copiee (taille max NkGuiContext::DragPayloadMax octets).
		// `ghostLabel` = texte du fantome que la bibliotheque dessine sous la
		// souris (couche overlay). A appeler chaque frame du glisser.
		/**
		 * @fn SetDragPayload
		 * @brief Pose la charge typée du glisser en cours, copiée par la bibliothèque, et dessine son fantôme sous la
		 * souris.
		 * @param ctx Le contexte NKGui ; sans glisser actif, l'appel ne fait rien.
		 * @param type Le type de la charge, comparé à l'acceptation ; nul = appel ignoré.
		 * @param data Les octets à copier ; nul = des zéros.
		 * @param size La taille en octets, ramenée entre 0 et `NkGuiContext::DragPayloadMax`.
		 * @param ghostLabel Le texte du fantôme (sa partie `##` n'est pas affichée) ; nul ou vide = pas de fantôme.
		 * @note À appeler à chaque image du glisser, dans le bloc ouvert par `BeginDragSource`.
		 */
		NKENTSEU_NKGUI_API void SetDragPayload(NkGuiContext &ctx, const char *type, const void *data, int32 size,
											   const char *ghostLabel) noexcept;
		/**
		 * @fn EndDragSource
		 * @brief Ferme le bloc de la source ; ne fait rien aujourd'hui (symétrie de l'API).
		 * @param ctx Le contexte NKGui (inutilisé).
		 */
		NKENTSEU_NKGUI_API void EndDragSource(NkGuiContext &ctx) noexcept;
		// True si un glisser survole le dernier widget soumis (la bibliotheque
		// surligne le rect en accent). Le TYPE se verifie a l'acceptation.
		/**
		 * @fn BeginDropTarget
		 * @brief Ouvre la cible d'un dépôt sur le dernier widget soumis, et le surligne en accent quand un glisser le
		 * survole.
		 * @param ctx Le contexte NKGui.
		 * @return Vrai si un glisser est en cours, venu d'un autre widget, et que la souris est dans le rectangle du
		 *         dernier widget ; le type se vérifie ensuite par `AcceptDragPayload`.
		 */
		NKENTSEU_NKGUI_API bool BeginDropTarget(NkGuiContext &ctx) noexcept;
		// CIBLE EXPLICITE (2026-08-17, NKCraft) : pour une ZONE qui n'est pas
		// un widget -- un panneau entier, un fond de liste -- et qui contient deja
		// des widgets. `ButtonBehavior` sur une telle zone capturerait le clic
		// (soumis avant eux : activeId bloque leur ItemHoverable) ou volerait
		// hotId (soumis apres : le greedy les prive du survol). Cette forme ne
		// capture RIEN : elle pose seulement ce que la livraison consomme
		// (lastItemId/lastItemRect) puis suit le meme chemin que BeginDropTarget.
		// Une source reste un widget (BeginDragSource a besoin d'activeId).
		/**
		 * @fn BeginDropTarget
		 * @brief Ouvre la cible d'un dépôt sur une zone qui n'est pas un widget (un panneau, un fond de liste), sans
		 * rien capturer.
		 * @param ctx Le contexte NKGui ; `lastItemId` et `lastItemRect` reçoivent `id` et `rect`, `activeId` et
		 *        `hotId` ne bougent pas.
		 * @param id L'identifiant de la zone.
		 * @param rect Le rectangle de la zone, en pixels.
		 * @return Comme `BeginDropTarget(ctx)` pour cette zone.
		 */
		NKENTSEU_NKGUI_API bool BeginDropTarget(NkGuiContext &ctx, NkGuiId id, const NkRect &rect) noexcept;
		// SOURCE A ZONE EXPLICITE (2026-09-03, NkUIDesign) : la jumelle de la cible a
		// zone, pour la meme raison -- une ligne d'arbre ou une case peinte par un
		// composant n'est pas un widget, donc `activeId` ne la designera jamais.
		// Arme sur un appui DANS `rect`, demarre au-dela du meme seuil de ~4 px que
		// la forme widget, et alimente LA MEME machine d'etat du contexte. Ne touche
		// ni a activeId ni a hotId : les widgets contenus gardent survol et clic.
		// True tant qu'un glisser DEPUIS cette zone est en cours ; appeler
		// SetDragPayload + EndDragSource dans le bloc, comme pour la forme widget.
		/**
		 * @fn BeginDragSource
		 * @brief Ouvre la source d'un glisser sur une zone qui n'est pas un widget (une ligne d'arbre peinte par un
		 * composant).
		 * @param ctx Le contexte NKGui ; `activeId` et `hotId` ne bougent pas, les widgets contenus gardent survol et
		 *        clic.
		 * @param id L'identifiant de la zone ; `NKGUI_ID_NONE` rend faux.
		 * @param rect Le rectangle de la zone, en pixels ; un appui dedans arme le glisser.
		 * @return Vrai tant qu'un glisser parti de cette zone est en cours ; il démarre au-delà de 4 px, comme la
		 *         forme widget, et un relâcher avant ce seuil reste un clic.
		 */
		NKENTSEU_NKGUI_API bool BeginDragSource(NkGuiContext &ctx, NkGuiId id, const NkRect &rect) noexcept;
		// Livraison : non-nul UNE frame — au relachement sur la cible, si le
		// type correspond. Un lacher HORS de toute cible ne livre rien.
		/**
		 * @fn AcceptDragPayload
		 * @brief Prend livraison de la charge du glisser en cours, si son type est celui demandé.
		 * @param ctx Le contexte NKGui.
		 * @param type Le type attendu, comparé caractère par caractère au type posé par la source.
		 * @param outSize Reçoit la taille de la charge (0 si rien n'est livré) ; peut être nul.
		 * @return La charge, à l'image où le bouton gauche est relâché, une seule fois par glisser ; nullptr sinon
		 *         (pas de glisser, type différent, déjà livrée, pas encore relâché).
		 */
		NKENTSEU_NKGUI_API const void *AcceptDragPayload(NkGuiContext &ctx, const char *type,
														 int32 *outSize = nullptr) noexcept;
		/**
		 * @fn EndDropTarget
		 * @brief Ferme le bloc de la cible ; ne fait rien aujourd'hui (symétrie de l'API).
		 * @param ctx Le contexte NKGui (inutilisé).
		 */
		NKENTSEU_NKGUI_API void EndDropTarget(NkGuiContext &ctx) noexcept;

		// Fond de panneau (rectangle thème + bord).
		/**
		 * @fn PanelBackground
		 * @brief Peint un fond de panneau : rectangle plein `theme.panel` et bord `theme.border`, aux coins
		 * `theme.rounding`.
		 * @param ctx Le contexte NKGui.
		 * @param r Le rectangle, en pixels.
		 */
		NKENTSEU_NKGUI_API void PanelBackground(NkGuiContext &ctx, const NkRect &r) noexcept;

		// Texte à une position (coin haut-gauche). Utilise ctx.font. col par défaut
		// = thème. Renvoie la largeur dessinée.
		/**
		 * @fn TextAt
		 * @brief Écrit un texte à une position, dans la couleur `theme.text`.
		 * @param ctx Le contexte NKGui ; sa police `ctx.font` doit être valide.
		 * @param topLeft Le coin haut-gauche du texte, en pixels.
		 * @param s Le texte (nul = rien n'est écrit).
		 * @return La largeur du texte en pixels ; 0 sans police valide ou sans texte.
		 */
		NKENTSEU_NKGUI_API float32 TextAt(NkGuiContext &ctx, const NkVec2 &topLeft, const char *s) noexcept;
		/**
		 * @fn TextAt
		 * @brief Écrit un texte à une position, dans une couleur donnée.
		 * @param ctx Le contexte NKGui ; sa police `ctx.font` doit être valide.
		 * @param topLeft Le coin haut-gauche du texte, en pixels ; la ligne de base est à `topLeft.y` plus
		 *        l'ascendante.
		 * @param s Le texte (nul = rien n'est écrit).
		 * @param col La couleur du texte.
		 * @return La largeur du texte en pixels ; 0 sans police valide ou sans texte.
		 */
		NKENTSEU_NKGUI_API float32 TextAt(NkGuiContext &ctx, const NkVec2 &topLeft, const char *s,
										  const NkColor &col) noexcept;

		// Bouton standard : true au clic (relâche dans le rect). `label` = identité
		// (texte rendu en Phase 3).
		/**
		 * @fn Button
		 * @brief Bouton à un rectangle donné, libellé centré.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité du bouton (convention `##id`).
		 * @param r Le rectangle du bouton, en pixels.
		 * @return Vrai à l'image du clic (relâché dans le rectangle).
		 * @note Le commentaire « texte rendu en Phase 3 » est daté : le libellé est bien dessiné aujourd'hui.
		 */
		NKENTSEU_NKGUI_API bool Button(NkGuiContext &ctx, const char *label, const NkRect &r) noexcept;

		// Bouton étendu : flags (ex. Repeat) + délai/cadence de rafale PAR BOUTON
		// (-1 = défauts du contexte ctx.repeatDelay / ctx.repeatRate).
		/**
		 * @fn ButtonEx
		 * @brief Bouton étendu : drapeaux (par exemple la rafale) et délai et cadence de rafale propres à ce bouton.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, centré ; il donne aussi l'identité du bouton.
		 * @param r Le rectangle du bouton, en pixels.
		 * @param flags Les drapeaux de comportement (`NkGuiButtonFlags`).
		 * @param repeatDelay Délai avant la rafale, en secondes ; -1 = `ctx.repeatDelay`.
		 * @param repeatRate Intervalle entre deux coups de la rafale, en secondes ; -1 = `ctx.repeatRate`.
		 * @return Vrai à l'image du clic, et à chaque coup de rafale avec `Repeat`.
		 * @note Un style du thème (`StyleDraw`) peut peindre le bouton à la place du dessin par défaut ; le résultat
		 *       ne change pas.
		 */
		NKENTSEU_NKGUI_API bool ButtonEx(NkGuiContext &ctx, const char *label, const NkRect &r, NkGuiButtonFlags flags,
										 float32 repeatDelay = -1.f, float32 repeatRate = -1.f) noexcept;

		// Raccourci : bouton à rafale (Repeat) avec délai/cadence optionnels.
		/**
		 * @fn RepeatButton
		 * @brief Bouton à rafale : `ButtonEx` avec le drapeau `Repeat`.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité du bouton.
		 * @param r Le rectangle du bouton, en pixels.
		 * @param repeatDelay Délai avant la rafale, en secondes ; -1 = `ctx.repeatDelay`.
		 * @param repeatRate Intervalle entre deux coups, en secondes ; -1 = `ctx.repeatRate`.
		 * @return Vrai au clic puis à chaque coup de rafale tant que le bouton reste enfoncé.
		 */
		NKENTSEU_NKGUI_API bool RepeatButton(NkGuiContext &ctx, const char *label, const NkRect &r,
											 float32 repeatDelay = -1.f, float32 repeatRate = -1.f) noexcept;

		// ── Widgets AUTO-LAYOUT (positionnés via ctx.layout / NextItemRect) ──────
		// À utiliser entre BeginPanel/EndPanel (ou après ctx.BeginLayout).
		/**
		 * @fn Text
		 * @brief Ligne de texte placée par la disposition courante (`NextItemRect`), grisée dans un bloc désactivé.
		 * @param ctx Le contexte NKGui.
		 * @param s Le texte ; il donne aussi l'identité notée pour l'introspection.
		 */
		NKENTSEU_NKGUI_API void Text(NkGuiContext &ctx, const char *s) noexcept;
		// Texte avec RETOUR À LA LIGNE : coupe aux mots (repli caractère), respecte les
		// '\n'. `wrapWidth <= 0` → largeur de contenu restante. Avance le curseur de
		// N lignes. Base des libellés longs, tooltips multi-lignes, multi-ligne InputText.
		/**
		 * @fn TextWrapped
		 * @brief Texte avec retour à la ligne : coupe aux mots (repli au caractère), respecte les `\n` et avance le
		 * curseur d'autant de lignes.
		 * @param ctx Le contexte NKGui ; sans police valide, rien n'est écrit.
		 * @param text Le texte (nul ou vide = rien) ; 256 lignes au plus.
		 * @param wrapWidth La largeur de coupe en pixels ; 0 ou moins = la largeur de contenu restante (8 px au
		 *        moins).
		 */
		NKENTSEU_NKGUI_API void TextWrapped(NkGuiContext &ctx, const char *text, float32 wrapWidth = -1.f) noexcept;
		/**
		 * @fn Button
		 * @brief Bouton placé par la disposition courante, à la largeur de son libellé plus les marges du thème.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité du bouton.
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool Button(NkGuiContext &ctx, const char *label) noexcept; // rect auto
		/**
		 * @fn Checkbox
		 * @brief Case à cocher avec libellé, placée par la disposition courante.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité de la case.
		 * @param value L'état, inversé au clic.
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool Checkbox(NkGuiContext &ctx, const char *label, bool &value) noexcept;
		// Case à cocher TRI-ÉTAT. Clic : Off→On, On→Off, Mixed→On (sémantique
		// standard ; l'état Mixed est en général posé par l'app, ex. select-all).
		/**
		 * @fn CheckboxTristate
		 * @brief Case à cocher à trois états avec libellé : un clic fait Off vers On, On vers Off, Mixed vers On.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité de la case.
		 * @param state L'état ; Mixed est en général posé par l'application (une sélection partielle).
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool CheckboxTristate(NkGuiContext &ctx, const char *label, NkGuiCheck &state) noexcept;
		// Case TRI-ÉTAT COMPACTE (sans libellé) — à composer dans une ligne d'arbre
		// (CheckBox3 + SameLine + TreeNodeEditable/SelectableEditable). Bascule
		// Off↔On (Mixed→Off) et retourne true au clic ; l'app applique alors la
		// cascade via NkGuiTreeCascade si elle le souhaite.
		/**
		 * @fn CheckBox3
		 * @brief Case à trois états compacte, sans libellé, à composer dans une ligne d'arbre.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la case.
		 * @param state L'état ; un clic fait On vers Off, et Off ou Mixed vers On.
		 * @return Vrai à l'image du clic ; l'application applique alors la cascade (`NkGuiTreeCascade`) si elle le
		 *         veut.
		 * @note Le commentaire au-dessus dit « Mixed→Off » : le code fait Mixed vers On, comme `CheckboxTristate`.
		 */
		NKENTSEU_NKGUI_API bool CheckBox3(NkGuiContext &ctx, const char *idStr, NkGuiCheck &state) noexcept;

		// ── Helpers OPTIONNELS de sélection hiérarchique (modèle hybride) ──────
		// NKGui ne stocke PAS la hiérarchie (façon ImGui) : l'app possède `states[]`
		// (1 NkGuiCheck par nœud) + `parent[]` (index du parent, -1 = racine). Ces
		// utilitaires agissent sur ces tableaux quand l'app le décide (ex. Alt+clic).
		// Cascade RÉCURSIVE : met `node` + toute sa sous-arborescence à `value`.
		/**
		 * @fn NkGuiTreeCascade
		 * @brief Cascade : met un nœud et toute sa sous-arborescence à une même valeur.
		 * @param states Les états, un par nœud, tenus par l'application.
		 * @param parent L'indice du parent de chaque nœud (-1 = racine).
		 * @param count Le nombre de nœuds.
		 * @param node L'indice du nœud ; hors de [0, count), l'appel ne fait rien.
		 * @param value La valeur à poser ; Mixed est posé comme On.
		 */
		NKENTSEU_NKGUI_API void NkGuiTreeCascade(NkGuiCheck *states, const int32 *parent, int32 count, int32 node,
												 NkGuiCheck value) noexcept;
		// Agrège l'état tri-état des nœuds internes (On/Off/Mixed) depuis leurs
		// enfants, bottom-up. Les feuilles ne sont pas modifiées.
		/**
		 * @fn NkGuiTreeRecomputeMixed
		 * @brief Recalcule l'état des nœuds internes d'un arbre d'après leurs enfants : tous On = On, tous Off = Off,
		 * sinon Mixed.
		 * @param states Les états, un par nœud ; les feuilles ne sont pas modifiées.
		 * @param parent L'indice du parent de chaque nœud (-1 = racine).
		 * @param count Le nombre de nœuds ; 0 ou moins = rien.
		 * @note Les passes se répètent jusqu'à ce que plus rien ne change (au plus `count` passes).
		 */
		NKENTSEU_NKGUI_API void NkGuiTreeRecomputeMixed(NkGuiCheck *states, const int32 *parent, int32 count) noexcept;
		/**
		 * @fn SliderFloat
		 * @brief Curseur horizontal sur toute la largeur : piste (55 % de la ligne), valeur à deux décimales, puis
		 * libellé.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité du curseur.
		 * @param value La valeur, posée par le glisser sur la piste.
		 * @param vmin La borne basse.
		 * @param vmax La borne haute.
		 * @return Vrai à chaque image où la valeur a changé.
		 */
		NKENTSEU_NKGUI_API bool SliderFloat(NkGuiContext &ctx, const char *label, float32 &value, float32 vmin,
											float32 vmax) noexcept;

		// ── Graphiques (data-viz) ─────────────────────────────────────────────
		// Barre de progression. `fraction` ∈ [0,1] ; `overlay` = texte centré (nullptr
		// → pourcentage auto). Hauteur = ItemHeight, pleine largeur du contenu.
		/**
		 * @fn ProgressBar
		 * @brief Barre de progression sur toute la largeur du contenu, à la hauteur d'un élément.
		 * @param ctx Le contexte NKGui.
		 * @param fraction L'avancement, ramené dans [0, 1].
		 * @param overlay Le texte centré ; nullptr = le pourcentage arrondi.
		 */
		NKENTSEU_NKGUI_API void ProgressBar(NkGuiContext &ctx, float32 fraction,
											const char *overlay = nullptr) noexcept;
		// Courbe (PlotLines) / histogramme (PlotHistogram) d'un tableau de valeurs.
		// `minV>=maxV` → échelle AUTO (min/max des données). `height<=0` → 60px.
		// AMÉLIORATION vs ImGui : la valeur sous le curseur s'affiche en direct (survol).
		/**
		 * @fn PlotLines
		 * @brief Courbe d'un tableau de valeurs, sur toute la largeur ; la valeur sous la souris s'affiche au survol.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, écrit en haut à gauche du cadre (nul ou vide = aucun).
		 * @param values Les valeurs (nul = cadre vide).
		 * @param count Le nombre de valeurs (moins de 1 = cadre vide).
		 * @param minV Le bas de l'échelle ; si `maxV` <= `minV`, l'échelle suit le min et le max des données.
		 * @param maxV Le haut de l'échelle.
		 * @param height La hauteur en pixels ; 0 ou moins = 60.
		 */
		NKENTSEU_NKGUI_API void PlotLines(NkGuiContext &ctx, const char *label, const float32 *values, int32 count,
										  float32 minV = 0.f, float32 maxV = 0.f, float32 height = 0.f) noexcept;
		/**
		 * @fn PlotHistogram
		 * @brief Histogramme d'un tableau de valeurs, sur toute la largeur ; la valeur sous la souris s'affiche au
		 * survol.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, écrit en haut à gauche du cadre (nul ou vide = aucun).
		 * @param values Les valeurs (nul = cadre vide).
		 * @param count Le nombre de valeurs (moins de 1 = cadre vide).
		 * @param minV Le bas de l'échelle ; si `maxV` <= `minV`, l'échelle suit le min et le max des données.
		 * @param maxV Le haut de l'échelle.
		 * @param height La hauteur en pixels ; 0 ou moins = 60.
		 */
		NKENTSEU_NKGUI_API void PlotHistogram(NkGuiContext &ctx, const char *label, const float32 *values, int32 count,
											  float32 minV = 0.f, float32 maxV = 0.f, float32 height = 0.f) noexcept;

		// ── Couleur (ColorButton / ColorEdit / ColorPicker) ───────────────────
		// `col` = RGBA float ∈ [0,1] (4 composantes ; NoAlpha → 3 lues/écrites).
		// Pastille de couleur cliquable. `w/h <= 0` → tailles par défaut.
		/**
		 * @fn ColorButton
		 * @brief Pastille de couleur cliquable, peinte opaque.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la pastille.
		 * @param col La couleur, composantes flottantes dans [0, 1] ; seules les trois premières sont lues.
		 * @param w La largeur en pixels ; 0 ou moins = 1,6 fois la hauteur.
		 * @param h La hauteur en pixels ; 0 ou moins = la hauteur d'un élément.
		 * @param flags Inutilisé aujourd'hui.
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool ColorButton(NkGuiContext &ctx, const char *idStr, const float32 *col, float32 w = 0.f,
											float32 h = 0.f,
											NkGuiColorFlags flags = NkGuiColorFlags::NK_GuiColorFlags_None) noexcept;
		// Sélecteur complet : carré Saturation/Valeur + barre de Teinte (+ barre Alpha).
		// Glisser dans chaque zone modifie la couleur. La TEINTE est préservée même au
		// noir/blanc (HSV mémorisé par id). Retourne true si la couleur a changé.
		/**
		 * @fn ColorPicker4
		 * @brief Sélecteur de couleur complet : carré saturation et valeur (ou roue), barre de teinte, barre d'alpha.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité, sous laquelle la teinte est retenue (elle survit au
		 *        noir et au blanc).
		 * @param col La couleur RGBA, flottants dans [0, 1] ; avec `NoAlpha`, seules trois composantes sont lues et
		 *        écrites.
		 * @param flags `NoAlpha`, `Wheel` (roue de teinte), `NoInputs` (sans champs numériques).
		 * @return Vrai à chaque image où la couleur a changé.
		 */
		NKENTSEU_NKGUI_API bool ColorPicker4(NkGuiContext &ctx, const char *label, float32 *col,
											 NkGuiColorFlags flags = NkGuiColorFlags::NK_GuiColorFlags_None) noexcept;
		// Pastille + code hexadécimal sur une ligne ; clic sur la pastille → ouvre le
		// ColorPicker en popup (overlay). Retourne true si la couleur a changé.
		/**
		 * @fn ColorEdit4
		 * @brief Pastille et code hexadécimal sur une ligne ; un clic sur la pastille ouvre `ColorPicker4` en
		 * surimpression.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @param col La couleur RGBA, flottants dans [0, 1] ; avec `NoAlpha`, seules trois composantes comptent.
		 * @param flags Les drapeaux de couleur, transmis au sélecteur.
		 * @return Vrai à chaque image où la couleur a changé.
		 */
		NKENTSEU_NKGUI_API bool ColorEdit4(NkGuiContext &ctx, const char *label, float32 *col,
										   NkGuiColorFlags flags = NkGuiColorFlags::NK_GuiColorFlags_None) noexcept;

		// ── Image / Icône (quad texturé) ──────────────────────────────────────
		// Dessine la texture `texId` (id backend) à la taille w×h. `tint` multiplie
		// (blanc = telle quelle) ; `uv0/uv1` = sous-région (atlas/sprite). Auto-layout.
		/**
		 * @fn Image
		 * @brief Peint une texture à la taille demandée, placée par la disposition courante, avec un bord du thème.
		 * @param ctx Le contexte NKGui.
		 * @param texId L'identifiant de texture du dorsal.
		 * @param w La largeur en pixels ; 0 ou moins = la largeur de contenu.
		 * @param h La hauteur en pixels ; 0 ou moins = la largeur (image carrée).
		 * @param tint La teinte qui multiplie l'image (blanc = telle quelle).
		 * @param uv0 Le coin haut-gauche de la sous-région, en coordonnées de texture.
		 * @param uv1 Le coin bas-droit de la sous-région.
		 */
		NKENTSEU_NKGUI_API void Image(NkGuiContext &ctx, uint32 texId, float32 w, float32 h,
									  NkColor tint = NkColor{255, 255, 255, 255}, NkVec2 uv0 = NkVec2{0.f, 0.f},
									  NkVec2 uv1 = NkVec2{1.f, 1.f}) noexcept;
		// Bouton-image (icône cliquable) : fond + image centrée + survol. Retourne true au clic.
		/**
		 * @fn ImageButton
		 * @brief Bouton-image : fond de bouton, image centrée avec une marge de 4 px, bord accent au survol.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité du bouton.
		 * @param texId L'identifiant de texture du dorsal.
		 * @param w La largeur de l'image en pixels ; 0 ou moins = la hauteur d'un élément.
		 * @param h La hauteur de l'image en pixels ; 0 ou moins = la hauteur d'un élément.
		 * @param tint La teinte qui multiplie l'image.
		 * @param uv0 Le coin haut-gauche de la sous-région, en coordonnées de texture.
		 * @param uv1 Le coin bas-droit de la sous-région.
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool ImageButton(NkGuiContext &ctx, const char *idStr, uint32 texId, float32 w, float32 h,
											NkColor tint = NkColor{255, 255, 255, 255}, NkVec2 uv0 = NkVec2{0.f, 0.f},
											NkVec2 uv1 = NkVec2{1.f, 1.f}) noexcept;
		// Champs numériques façon ImGui. DragFloat/DragInt : GLISSER sur le champ pour
		// changer la valeur (vitesse `speed`/pixel) + DOUBLE-CLIC pour saisir au clavier.
		// InputFloat/InputInt : idem + boutons -/+ (pas `step`). `dir` = direction du
		// glissement (Horizontal défaut / Vertical / Both). Pendant le survol/glisser,
		// le widget pose `ctx.wantCursor` (↔ ou ↕) que l'app peut appliquer. Bornés
		// [vmin, vmax]. Retourne true si la valeur a changé.
		/**
		 * @fn DragFloat
		 * @brief Champ flottant qu'on change en glissant dessus ; un double-clic ouvre la saisie au clavier.
		 * @param ctx Le contexte NKGui ; pendant le survol et le glisser, `ctx.wantCursor` dit le curseur à montrer.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param v La valeur, bornée à [vmin, vmax].
		 * @param speed Le changement par pixel glissé.
		 * @param vmin La borne basse.
		 * @param vmax La borne haute.
		 * @param dir Le sens du glisser (horizontal, vertical ou les deux).
		 * @return Vrai à chaque image où la valeur a changé.
		 */
		NKENTSEU_NKGUI_API bool DragFloat(NkGuiContext &ctx, const char *label, float32 &v, float32 speed = 0.1f,
										  float32 vmin = -1.0e30f, float32 vmax = 1.0e30f,
										  NkGuiDragDir dir = NkGuiDragDir::NK_GuiDragDir_Horizontal) noexcept;
		/**
		 * @fn DragInt
		 * @brief Champ entier qu'on change en glissant dessus ; un double-clic ouvre la saisie au clavier.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param v La valeur, bornée à [vmin, vmax] et arrondie à l'entier le plus proche.
		 * @param speed Le changement par pixel glissé.
		 * @param vmin La borne basse.
		 * @param vmax La borne haute.
		 * @param dir Le sens du glisser.
		 * @return Vrai à chaque image où la valeur a changé.
		 */
		NKENTSEU_NKGUI_API bool DragInt(NkGuiContext &ctx, const char *label, int32 &v, float32 speed = 0.25f,
										int32 vmin = -2147483640, int32 vmax = 2147483640,
										NkGuiDragDir dir = NkGuiDragDir::NK_GuiDragDir_Horizontal) noexcept;
		/**
		 * @fn InputFloat
		 * @brief Champ flottant avec boutons - et + ; il se glisse aussi (vitesse = quart du pas) et se saisit au
		 * double-clic.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param v La valeur, bornée à [vmin, vmax].
		 * @param step Le pas des boutons ; 0 ou moins = pas de boutons.
		 * @param vmin La borne basse.
		 * @param vmax La borne haute.
		 * @param dir Le sens du glisser.
		 * @return Vrai à chaque image où la valeur a changé.
		 */
		NKENTSEU_NKGUI_API bool InputFloat(NkGuiContext &ctx, const char *label, float32 &v, float32 step = 1.f,
										   float32 vmin = -1.0e30f, float32 vmax = 1.0e30f,
										   NkGuiDragDir dir = NkGuiDragDir::NK_GuiDragDir_Horizontal) noexcept;
		/**
		 * @fn InputInt
		 * @brief Champ entier avec boutons - et + ; il se glisse aussi (vitesse = quart du pas) et se saisit au
		 * double-clic.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param v La valeur, bornée à [vmin, vmax] et arrondie à l'entier le plus proche.
		 * @param step Le pas des boutons ; 0 ou moins = pas de boutons.
		 * @param vmin La borne basse.
		 * @param vmax La borne haute.
		 * @param dir Le sens du glisser.
		 * @return Vrai à chaque image où la valeur a changé.
		 */
		NKENTSEU_NKGUI_API bool InputInt(NkGuiContext &ctx, const char *label, int32 &v, int32 step = 1,
										 int32 vmin = -2147483640, int32 vmax = 2147483640,
										 NkGuiDragDir dir = NkGuiDragDir::NK_GuiDragDir_Horizontal) noexcept;
		// Champ de saisie mono-ligne (focus, caret UTF-8, défilement, blink).
		// `buf`/`bufSize` = tampon C éditable. Retourne true à la pression d'Entrée.
		/**
		 * @fn InputText
		 * @brief Champ de saisie d'une ligne (focus, curseur UTF-8, défilement, clignotement) sur toute la largeur.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param buf Le tampon C édité sur place.
		 * @param bufSize La taille du tampon en octets, zéro final compris.
		 * @return Vrai à l'image où Entrée est pressée dans le champ ; faux si `buf` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool InputText(NkGuiContext &ctx, const char *label, char *buf, int32 bufSize) noexcept;
		// Variante avec FLAGS (mot de passe, décimal, hexa, majuscules, sans espace,
		// lecture seule) + limite de CARACTÈRES (`maxChars`, -1 = pas de limite, en
		// codepoints — distinct de bufSize qui borne les octets).
		/**
		 * @fn InputTextEx
		 * @brief Champ de saisie d'une ligne avec drapeaux (mot de passe, décimal, hexadécimal, majuscules, sans
		 * espace, lecture seule) et limite de caractères.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, à droite du champ ; il donne aussi l'identité.
		 * @param buf Le tampon C édité sur place.
		 * @param bufSize La taille du tampon en octets, zéro final compris.
		 * @param flags Les drapeaux de saisie (`NkGuiInputFlags`).
		 * @param maxChars Le nombre de caractères au plus, en points de code ; -1 = pas de limite (`bufSize` borne
		 *        les octets).
		 * @return Vrai à l'image où Entrée est pressée dans le champ ; faux si `buf` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool InputTextEx(NkGuiContext &ctx, const char *label, char *buf, int32 bufSize,
											NkGuiInputFlags flags, int32 maxChars = -1) noexcept;
		// Champ de saisie MULTI-LIGNE dans `rect` : Entrée = saut de ligne, flèches
		// ↑/↓ entre lignes, clic 2D, auto-scroll vers le caret + molette + scrollbar.
		// Flags (ReadOnly/filtres) + maxChars. Retourne true si le texte a changé.
		// (25/10) La règle de coupe d'InputTextMultiline (`wrap`), PUBLIQUE pour qu'un texte peint HORS du champ
		// garde les coupures qu'il avait DANS le champ : le tableau blanc de NKCode peint ses notes adhésives avec
		// elle (une note posée a les mêmes lignes que pendant la frappe ; un seul chemin, pas une copie).
		// Découpe `b` (`len` octets) en LIGNES VISUELLES à `wrapW` px de la police `face` : l'offset de début de
		// chaque ligne (toujours au moins une entrée) ; un '\n' force une ligne ; coupe au dernier espace, sinon au
		// caractère ; sans face ou wrapW <= 1 : une entrée par ligne LOGIQUE.
		/**
		 * @fn MlWrapStarts
		 * @brief Découpe un texte en lignes visuelles, avec la même règle que le champ multiligne : un `\n` force une
		 * ligne, la coupe tombe au dernier espace, sinon au caractère.
		 * @param face La police de mesure ; nulle = une ligne par ligne logique.
		 * @param b Le texte.
		 * @param len Sa longueur en octets.
		 * @param wrapW La largeur de coupe en pixels ; 1 ou moins = une ligne par ligne logique.
		 * @param out Reçoit le décalage de début de chaque ligne ; il est vidé d'abord et garde toujours au moins
		 *        l'entrée 0.
		 * @note Publique pour qu'un texte peint hors du champ garde les coupures qu'il avait dedans (les notes du
		 *       tableau blanc de NKCode).
		 */
		NKENTSEU_NKGUI_API void MlWrapStarts(const NkFont *face, const char *b, int32 len, float32 wrapW,
											 NkVector<int32> &out) noexcept;
		// `wrap` : retour à la ligne AUTOMATIQUE (word-wrap) à la largeur du champ (sinon les
		// longues lignes débordent horizontalement). Défaut off (compatibilité).
		/**
		 * @fn InputTextMultiline
		 * @brief Champ de saisie multiligne dans un rectangle : Entrée coupe la ligne, flèches entre lignes, clic à
		 * deux dimensions, défilement vers le curseur, molette et barre.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité du champ.
		 * @param buf Le tampon C édité sur place.
		 * @param bufSize La taille du tampon en octets, zéro final compris.
		 * @param rect Le rectangle du champ, en pixels.
		 * @param flags Les drapeaux de saisie (lecture seule, filtres).
		 * @param maxChars Le nombre de caractères au plus, en points de code ; -1 = pas de limite.
		 * @param wrap Vrai = retour à la ligne automatique à la largeur du champ ; faux (défaut) = les longues lignes
		 *        débordent.
		 * @return Vrai à chaque image où le texte a changé ; faux si `buf` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool InputTextMultiline(NkGuiContext &ctx, const char *idStr, char *buf, int32 bufSize,
												   const NkRect &rect,
												   NkGuiInputFlags flags = NkGuiInputFlags::NK_GuiInputFlags_None,
												   int32 maxChars = -1, bool wrap = false) noexcept;
		/**
		 * @fn Separator
		 * @brief Trait de séparation : horizontal sur toute la largeur, vertical dans une ligne horizontale (flux 1).
		 * @param ctx Le contexte NKGui ; dans un menu stylé (`menuStyle`), le trait prend la hauteur et la couleur du
		 *        style, et compte dans la hauteur mesurée du menu.
		 */
		NKENTSEU_NKGUI_API void Separator(NkGuiContext &ctx) noexcept;

		// ════════════════ CONTENEURS DE LAYOUT ════════════════
		// Empilent un sous-flux au curseur courant ; End* restaure le parent et l'avance du
		// bloc consommé. Composables (HBox dans une cellule de Grid, VBox dans un HBox…).
		// `gap < 0` (défaut) = garder l'espacement courant ; sinon impose l'espacement.
		/**
		 * @fn BeginVBox
		 * @brief Ouvre un empilement vertical au curseur courant.
		 * @param ctx Le contexte NKGui.
		 * @param gap L'espacement entre éléments en pixels ; négatif (défaut) = garder l'espacement courant.
		 * @note Les conteneurs s'imbriquent sur `NkGuiContext::ContainerMax` niveaux au plus ; au-delà, l'ouverture
		 *       ne fait rien.
		 */
		NKENTSEU_NKGUI_API void BeginVBox(NkGuiContext &ctx, float32 gap = -1.f) noexcept; ///< empilement vertical
		/**
		 * @fn EndVBox
		 * @brief Ferme l'empilement vertical : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndVBox(NkGuiContext &ctx) noexcept;
		/**
		 * @fn BeginHBox
		 * @brief Ouvre un alignement horizontal au curseur courant.
		 * @param ctx Le contexte NKGui.
		 * @param gap L'espacement entre éléments en pixels ; négatif (défaut) = garder l'espacement courant.
		 */
		NKENTSEU_NKGUI_API void BeginHBox(NkGuiContext &ctx, float32 gap = -1.f) noexcept; ///< alignement horizontal
		/**
		 * @fn EndHBox
		 * @brief Ferme l'alignement horizontal : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndHBox(NkGuiContext &ctx) noexcept;
		/**
		 * @fn BeginGrid
		 * @brief Ouvre une grille à N colonnes au curseur courant.
		 * @param ctx Le contexte NKGui.
		 * @param columns Le nombre de colonnes (0 ou moins = 1) ; la largeur restante est partagée entre elles.
		 * @param gap L'espacement en pixels ; négatif (défaut) = garder l'espacement courant.
		 */
		NKENTSEU_NKGUI_API void BeginGrid(NkGuiContext &ctx, int32 columns,
										  float32 gap = -1.f) noexcept; ///< grille N colonnes
		/**
		 * @fn EndGrid
		 * @brief Ferme la grille : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndGrid(NkGuiContext &ctx) noexcept;
		/**
		 * @fn BeginGroup
		 * @brief Ouvre un groupe : un empilement vertical, à l'espacement courant, qui compte comme un seul bloc.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void BeginGroup(NkGuiContext &ctx) noexcept; ///< groupe (traite N widgets comme 1 bloc)
		/**
		 * @fn EndGroup
		 * @brief Ferme le groupe : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndGroup(NkGuiContext &ctx) noexcept;
		/**
		 * @fn BeginFlow
		 * @brief Ouvre un flux horizontal qui passe à la ligne tout seul quand l'élément suivant déborde (étiquettes,
		 * barres d'outils).
		 * @param ctx Le contexte NKGui.
		 * @param gap L'espacement en pixels ; négatif (défaut) = garder l'espacement courant.
		 * @note Dans ce flux, un élément de largeur 0 ou moins prend 120 px.
		 */
		NKENTSEU_NKGUI_API void
		BeginFlow(NkGuiContext &ctx,
				  float32 gap = -1.f) noexcept; ///< horizontal avec retour ligne auto (tags, toolbars)
		/**
		 * @fn EndFlow
		 * @brief Ferme le flux : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndFlow(NkGuiContext &ctx) noexcept;
		// FLEX À POIDS (flex-grow / stretch / fill). `sizes[i] > 0` = px fixes ; `sizes[i] < 0` =
		// poids (-1 = poids 1) qui se partagent l'espace RESTANT. Single-pass exact (total connu).
		// BeginRow : rangée horizontale, hauteur `height` (<=0 = ItemHeight), les widgets remplissent
		//            chaque cellule (largeur = cellule, hauteur étirée).
		/**
		 * @fn BeginRow
		 * @brief Ouvre une rangée à cases pondérées : chaque élément remplit sa case, en largeur et en hauteur.
		 * @param ctx Le contexte NKGui.
		 * @param height La hauteur de la rangée en pixels, mise à l'échelle ; 0 ou moins = la hauteur d'un élément.
		 * @param sizes La taille de chaque case : positive = pixels fixes (mis à l'échelle), négative = poids qui
		 *        partage la place restante (-1 = poids 1).
		 * @param count Le nombre de cases ; 12 au plus, le reste est ignoré.
		 * @param gap L'espacement en pixels ; négatif (défaut) = garder l'espacement courant.
		 */
		NKENTSEU_NKGUI_API void BeginRow(NkGuiContext &ctx, float32 height, const float32 *sizes, int32 count,
										 float32 gap = -1.f) noexcept;
		/**
		 * @fn EndRow
		 * @brief Ferme la rangée : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndRow(NkGuiContext &ctx) noexcept;
		// BeginColumn : colonne verticale sur `totalHeight` (<=0 = hauteur restante de la région →
		//               « prend tout ce qui reste »), largeur `width` (<=0 = pleine largeur).
		/**
		 * @fn BeginColumn
		 * @brief Ouvre une colonne à cases pondérées, la jumelle verticale de `BeginRow`.
		 * @param ctx Le contexte NKGui.
		 * @param width La largeur de la colonne en pixels, mise à l'échelle ; 0 ou moins = toute la largeur de
		 *        contenu.
		 * @param sizes La hauteur de chaque case : positive = pixels fixes (mis à l'échelle), négative = poids qui
		 *        partage la place restante (-1 = poids 1).
		 * @param count Le nombre de cases ; 12 au plus, le reste est ignoré.
		 * @param totalHeight La hauteur totale en pixels, mise à l'échelle ; 0 ou moins = la hauteur restante de la
		 *        région.
		 * @param gap L'espacement en pixels ; négatif (défaut) = garder l'espacement courant.
		 */
		NKENTSEU_NKGUI_API void BeginColumn(NkGuiContext &ctx, float32 width, const float32 *sizes, int32 count,
											float32 totalHeight = -1.f, float32 gap = -1.f) noexcept;
		/**
		 * @fn EndColumn
		 * @brief Ferme la colonne : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndColumn(NkGuiContext &ctx) noexcept;
		// ÉCHELLE UI (DPI/HiDPI) : SetUiScale multiplie padding/rounding/espacement ; l'app recharge
		// la police à tailleBase*scale. Scaled(px) = px * ctx.scale (pour tailles explicites).
		/**
		 * @fn SetUiScale
		 * @brief Pose l'échelle de l'interface (écrans à haute densité) : arrondis, marges, espacements et épaisseurs
		 * de trait suivent.
		 * @param ctx Le contexte NKGui.
		 * @param s La nouvelle échelle ; 0 ou moins = appel ignoré. Le facteur s'applique depuis l'échelle courante :
		 *        l'appel se répète sans cumul.
		 * @note La police n'est pas rechargée : l'application la recharge à `tailleBase * s` pour un atlas net.
		 */
		NKENTSEU_NKGUI_API void SetUiScale(NkGuiContext &ctx, float32 s) noexcept;
		/**
		 * @fn Scaled
		 * @brief Met une taille explicite à l'échelle de l'interface.
		 * @param ctx Le contexte NKGui.
		 * @param px La taille en pixels à l'échelle 1.
		 * @return `px * ctx.scale`.
		 */
		NKENTSEU_NKGUI_API float32 Scaled(NkGuiContext &ctx, float32 px) noexcept;
		/**
		 * @fn SpringRight
		 * @brief Ressort horizontal : pousse les éléments suivants contre le bord droit de la région, en leur
		 * réservant une largeur.
		 * @param ctx Le contexte NKGui.
		 * @param width La largeur réservée aux éléments suivants, en pixels ; si le curseur est déjà plus à droite,
		 *        rien ne bouge.
		 */
		NKENTSEU_NKGUI_API void
		SpringRight(NkGuiContext &ctx,
					float32 width) noexcept; ///< pousse les items suivants à droite (réserve `width`)
		// Poignée de redimensionnement : glisse *value (px) entre min/max. vertical=true → barre verticale (glisse X).
		// `grabPx` (2026-08-18) : LARGEUR DE PREHENSION, en px. La zone attrapable
		// est elargie a `grabPx` sans que le trait dessine change. 0 = comportement
		// historique (on attrape exactement ce qu'on voit). Dette recuperee de
		// `NkUILayout::DrawSplitter`, que l'extinction de NKUI va supprimer : sans
		// zone elargie, on attrape la barre d'onglets voisine par erreur — et un
		// clic manque devient un desancrage au lieu d'un redimensionnement.
		/**
		 * @fn Splitter
		 * @brief Poignée de redimensionnement qui fait glisser une position en pixels entre deux bornes.
		 * @param ctx Le contexte NKGui ; au survol et au glisser, `ctx.wantCursor` reçoit le curseur de
		 *        redimensionnement.
		 * @param idStr La chaîne d'identité de la poignée.
		 * @param handle Le rectangle visible de la poignée, en pixels.
		 * @param vertical Vrai = barre verticale, qui glisse en X ; faux = barre horizontale, qui glisse en Y.
		 * @param value La position, changée du déplacement de la souris et bornée à [minV, maxV] ; nulle = rien ne
		 *        change.
		 * @param minV La borne basse.
		 * @param maxV La borne haute.
		 * @param grabPx La largeur de préhension en pixels (mise à l'échelle) ; plus large que le trait, elle élargit
		 *        la zone attrapable sans changer le dessin ; 0 = on attrape ce qu'on voit.
		 * @return Vrai à chaque image où la position a changé.
		 */
		NKENTSEU_NKGUI_API bool Splitter(NkGuiContext &ctx, const char *idStr, const NkRect &handle, bool vertical,
										 float32 *value, float32 minV, float32 maxV, float32 grabPx = 0.f) noexcept;
		// Geometrie PURE d'un separateur : depuis la zone entiere et un RATIO,
		// rend le rectangle VISUEL et le rectangle de PREHENSION. Extraite pour
		// etre verifiable sans GPU — les deux formes de Splitter l'utilisent.
		// `grabPx` <= `thickness` : la prehension vaut le visuel.
		/**
		 * @fn SplitterRects
		 * @brief Géométrie pure d'un séparateur : depuis la zone entière et un ratio, le rectangle visible et le
		 * rectangle de préhension.
		 * @param area La zone entière que le séparateur coupe.
		 * @param vertical Vrai = barre verticale, qui coupe en X.
		 * @param ratio La position de la barre, en fraction de la zone, ramenée dans [0, 1].
		 * @param thickness L'épaisseur visible en pixels (1 au moins).
		 * @param grabPx La largeur de préhension en pixels ; plus petite que `thickness`, elle vaut `thickness`.
		 * @param visual Reçoit le rectangle visible (nul = ignoré).
		 * @param grab Reçoit le rectangle de préhension (nul = ignoré).
		 * @note Sans GPU, donc vérifiable par un banc ; `Splitter` et `SplitterRatio` s'en servent.
		 */
		NKENTSEU_NKGUI_API void SplitterRects(const NkRect &area, bool vertical, float32 ratio, float32 thickness,
											  float32 grabPx, NkRect *visual, NkRect *grab) noexcept;
		// Separateur pilote par un RATIO dans [minR, maxR] (fraction de la zone),
		// et non par une position en pixels. Seconde propriete recuperee de NKUI :
		// un ratio survit au redimensionnement de la fenetre, une position en px
		// non. `area` est la zone ENTIERE que le separateur coupe.
		/**
		 * @fn SplitterRatio
		 * @brief Séparateur piloté par un ratio de la zone, qui survit au redimensionnement de la fenêtre (une
		 * position en pixels, non).
		 * @param ctx Le contexte NKGui ; au survol et au glisser, `ctx.wantCursor` reçoit le curseur de
		 *        redimensionnement.
		 * @param idStr La chaîne d'identité du séparateur.
		 * @param area La zone entière que le séparateur coupe ; vide = rien.
		 * @param vertical Vrai = barre verticale, qui coupe en X.
		 * @param ratio Le ratio, suivi de la position absolue de la souris et borné à [minR, maxR] ; nul = rien.
		 * @param minR Le ratio le plus bas.
		 * @param maxR Le ratio le plus haut.
		 * @param thickness L'épaisseur visible en pixels, mise à l'échelle.
		 * @param grabPx La largeur de préhension en pixels, mise à l'échelle.
		 * @return Vrai à chaque image où le ratio a changé ; faux si `ratio` est nul ou la zone vide.
		 */
		NKENTSEU_NKGUI_API bool SplitterRatio(NkGuiContext &ctx, const char *idStr, const NkRect &area, bool vertical,
											  float32 *ratio, float32 minR = 0.1f, float32 maxR = 0.9f,
											  float32 thickness = 4.f, float32 grabPx = 12.f) noexcept;
		// Stack : enfants superposés dans une boîte width×height ; ancrer le prochain via StackAnchor.
		/**
		 * @fn BeginStack
		 * @brief Ouvre une pile : les enfants se superposent dans une boîte, chacun à l'ancre choisie par
		 * `StackAnchor`.
		 * @param ctx Le contexte NKGui ; l'ancre repart du coin haut-gauche.
		 * @param width La largeur de la boîte en pixels ; 0 ou moins = la largeur de contenu.
		 * @param height La hauteur de la boîte en pixels ; 0 ou moins = la hauteur d'un élément.
		 */
		NKENTSEU_NKGUI_API void BeginStack(NkGuiContext &ctx, float32 width, float32 height) noexcept;
		/**
		 * @fn StackAnchor
		 * @brief Choisit l'ancre du prochain enfant de la pile.
		 * @param ctx Le contexte NKGui.
		 * @param anchor 0 = haut-gauche, 1 = haut-centre, 2 = haut-droite, 3 = centre-gauche, 4 = centre, 5 =
		 *        centre-droite, 6 = bas-gauche, 7 = bas-centre, 8 = bas-droite ; ramenée dans [0, 8].
		 */
		NKENTSEU_NKGUI_API void StackAnchor(NkGuiContext &ctx,
											int32 anchor) noexcept; ///< 0=HG 1=HC 2=HD 3=CG 4=C 5=CD 6=BG 7=BC 8=BD
		/**
		 * @fn EndStack
		 * @brief Ferme la pile : le flux parent est rétabli et avancé du bloc consommé.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndStack(NkGuiContext &ctx) noexcept;
		/**
		 * @fn Spacer
		 * @brief Espace invisible, pris dans le flux courant pour pousser ou aérer.
		 * @param ctx Le contexte NKGui.
		 * @param w La largeur en pixels.
		 * @param h La hauteur en pixels.
		 */
		NKENTSEU_NKGUI_API void Spacer(NkGuiContext &ctx, float32 w, float32 h) noexcept; ///< espace invisible
		// Couche overlay : dessin AU-DESSUS du contenu courant entre Push/Pop (badges, surbrillances).
		/**
		 * @fn PushOverlay
		 * @brief Fait passer le dessin qui suit au-dessus du contenu courant (badges, surbrillances), jusqu'à
		 * `PopOverlay`.
		 * @param ctx Le contexte NKGui ; les appels s'imbriquent (`overlayDepth`).
		 */
		NKENTSEU_NKGUI_API void PushOverlay(NkGuiContext &ctx) noexcept;
		/**
		 * @fn PopOverlay
		 * @brief Referme un `PushOverlay` ; sans ouverture en cours, ne fait rien.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void PopOverlay(NkGuiContext &ctx) noexcept;
		// En-tête repliable (accordéon) : true si ouvert → l'app dessine le contenu de la section.
		/**
		 * @fn CollapsingHeader
		 * @brief En-tête repliable (accordéon) sur toute la largeur ; son identité vient du libellé.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, qui donne aussi l'identité (préférer `CollapsingHeaderEx` si le texte peut
		 *        changer).
		 * @return Vrai si la section est ouverte : l'application dessine alors son contenu.
		 */
		NKENTSEU_NKGUI_API bool CollapsingHeader(NkGuiContext &ctx, const char *label) noexcept;
		/**
		 * @fn CollapsingHeaderEx
		 * @brief Un en-tete repliable dont l'IDENTITE et le TEXTE sont distincts.
		 * Meme raison que `TreeNodeEx` : un libelle traduit change a chaud, et
		 * l'identite ne doit pas changer avec lui.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité, stable ; nulle ou vide = le libellé.
		 * @param label Le texte affiché.
		 * @return Vrai si la section est ouverte ; l'état ouvert est retenu par identité.
		 */
		NKENTSEU_NKGUI_API bool CollapsingHeaderEx(NkGuiContext &ctx, const char *idStr, const char *label) noexcept;

		// Arbre repliable : true si ouvert (dessiner les enfants puis TreePop).
		/**
		 * @fn TreeNode
		 * @brief Nœud d'arbre repliable ; son identité vient du libellé.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé, qui donne aussi l'identité (préférer `TreeNodeEx` si le texte peut changer).
		 * @return Vrai si le nœud est ouvert : dessiner ses enfants, puis `TreePop`.
		 */
		NKENTSEU_NKGUI_API bool TreeNode(NkGuiContext &ctx, const char *label) noexcept;
		/**
		 * @fn TreeNodeEx
		 * @brief Un noeud d'arbre dont l'IDENTITE et le TEXTE sont distincts.
		 *
		 * 🔴 A EMPLOYER DES QU'UN LIBELLE PEUT CHANGER -- et depuis le multilingue
		 *    du 27/09, c'est le cas de tous. `TreeNode(ctx, label)` derive son
		 *    identite du TEXTE : basculer la langue rouvrirait toutes les sections
		 *    repliees, EN PLEINE SESSION, puisque la bascule est a chaud.
		 *    Meme forme que `TreeNodeEditable`, qui separe les deux depuis toujours.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité, stable ; nulle ou vide = le libellé.
		 * @param label Le texte affiché.
		 * @return Vrai si le nœud est ouvert ; le retrait de 18 px est alors posé, à refermer par `TreePop`.
		 */
		NKENTSEU_NKGUI_API bool TreeNodeEx(NkGuiContext &ctx, const char *idStr, const char *label) noexcept;
		/**
		 * @fn TreePop
		 * @brief Referme un nœud ouvert : retire le retrait de 18 px posé par le nœud.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void TreePop(NkGuiContext &ctx) noexcept;

		// Nœud d'arbre RENOMMABLE : clic ouvre/ferme, double-clic (ou Maj+Entrée)
		// édite le libellé inline dans `label` (tampon mutable). `idStr` = id STABLE.
		// Entrée valide, Échap annule. À refermer par TreePop si ouvert.
		/**
		 * @fn TreeNodeEditable
		 * @brief Nœud d'arbre renommable : un clic ouvre ou ferme, un double-clic (ou Maj+Entrée au survol) édite le
		 * libellé sur place.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité, stable pendant que le libellé change.
		 * @param label Le tampon du libellé, écrit par le renommage ; Entrée ou un clic ailleurs valide, Échap rend
		 *        l'ancien texte (127 caractères au plus).
		 * @param bufSize La taille du tampon en octets.
		 * @param allowRename Faux = ce nœud refuse le renommage (il reste ouvrable).
		 * @return Vrai si le nœud est ouvert (à refermer par `TreePop`) ; faux si `label` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool TreeNodeEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize,
												 bool allowRename = true) noexcept;

		// Élément SÉLECTIONNABLE (ligne pleine largeur). Surligné si `selected`,
		// survol mis en évidence. Retourne true au clic. Respecte BeginDisabled
		// (non cliquable + grisé) → permet de décider du sélectionnable par contexte.
		/**
		 * @fn Selectable
		 * @brief Ligne sélectionnable sur toute la largeur, surlignée si sélectionnée, mise en évidence au survol.
		 * @param ctx Le contexte NKGui ; dans un bloc désactivé, elle est grisée et ne se clique pas.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @param selected Vrai = dessinée sélectionnée (l'application tient l'état).
		 * @return Vrai à l'image du clic.
		 */
		NKENTSEU_NKGUI_API bool Selectable(NkGuiContext &ctx, const char *label, bool selected) noexcept;

		// Comme Selectable mais RENOMMABLE : double-clic (ou Maj+Entrée pendant
		// survol) édite le libellé inline dans `label` (tampon mutable). `idStr` =
		// id STABLE. Entrée valide, Échap annule. Pour feuilles d'arbre / listes.
		// `allowRename=false` refuse le renommage de CET élément (décision dynamique
		// par appelant) tout en gardant la sélection.
		/**
		 * @fn SelectableEditable
		 * @brief Ligne sélectionnable renommable : un double-clic (ou Maj+Entrée au survol) édite le libellé sur
		 * place.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité, stable pendant que le libellé change.
		 * @param label Le tampon du libellé ; Entrée ou un clic ailleurs valide, Échap rend l'ancien texte (127
		 *        caractères au plus).
		 * @param bufSize La taille du tampon en octets.
		 * @param selected Vrai = dessinée sélectionnée.
		 * @param allowRename Faux = cette ligne refuse le renommage et garde la sélection.
		 * @return Vrai à l'image du clic ; faux pendant le renommage, ou si `label` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool SelectableEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize,
												   bool selected, bool allowRename = true) noexcept;

		// Item d'une liste sélectionnable (entre ctx.BeginSelectList / EndSelectList).
		// Distingue survol / sélection (fond bleu) / FOCUS clavier (liseré accent).
		/**
		 * @fn SelectItem
		 * @brief Élément d'une liste de sélection (entre `BeginSelectList` et `EndSelectList`) : survol, sélection et
		 * focus clavier se distinguent.
		 * @param ctx Le contexte NKGui ; la liste tient la sélection (`selMask`) et le focus.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @return Vrai à l'image du clic ; le clic est appliqué à la sélection de la liste.
		 */
		NKENTSEU_NKGUI_API bool SelectItem(NkGuiContext &ctx, const char *label) noexcept;

		// Item sélectionnable RENOMMABLE : double-clic (ou Maj+Entrée sur l'item
		// focalisé) ouvre une édition inline dans le tampon `label`. `idStr` est un
		// identifiant STABLE (indépendant du libellé édité). Entrée valide, Échap
		// annule. Retourne true au clic de sélection.
		/**
		 * @fn SelectItemEditable
		 * @brief Élément de liste de sélection renommable : un double-clic au survol (ou Maj+Entrée sur l'élément au
		 * focus) édite le libellé sur place.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité, stable pendant que le libellé change.
		 * @param label Le tampon du libellé ; Entrée valide, Échap rend l'ancien texte.
		 * @param bufSize La taille du tampon en octets.
		 * @param allowRename Faux = cet élément refuse le renommage.
		 * @return Vrai à l'image du clic de sélection ; faux pendant le renommage, ou si `label` est nul ou `bufSize`
		 *         <= 1.
		 * @note Le commentaire du .cpp cite F2 : le code ne réagit pas à F2.
		 */
		NKENTSEU_NKGUI_API bool SelectItemEditable(NkGuiContext &ctx, const char *idStr, char *label, int32 bufSize,
												   bool allowRename = true) noexcept;

		// Barre d'onglets : dessine les onglets, gère la sélection (persistante par
		// `id`), retourne l'index sélectionné. Le contenu se dessine APRÈS l'appel.
		/**
		 * @fn TabBar
		 * @brief Barre d'onglets horizontale ; la sélection est retenue par identité de barre. Le contenu se dessine
		 * après l'appel.
		 * @param ctx Le contexte NKGui.
		 * @param id La chaîne d'identité de la barre.
		 * @param labels Les libellés des onglets.
		 * @param count Le nombre d'onglets.
		 * @return L'indice de l'onglet sélectionné ; 0 si aucun onglet ou si l'indice retenu sort de la barre.
		 */
		NKENTSEU_NKGUI_API int32 TabBar(NkGuiContext &ctx, const char *id, const char *const *labels,
										int32 count) noexcept;
		// Variante : `enabled[i] == false` => onglet grisé et NON sélectionnable
		// (enabled peut être nullptr = tous actifs).
		/**
		 * @fn TabBarEx
		 * @brief Barre d'onglets dont certains peuvent être grisés et non sélectionnables.
		 * @param ctx Le contexte NKGui.
		 * @param id La chaîne d'identité de la barre.
		 * @param labels Les libellés des onglets.
		 * @param count Le nombre d'onglets.
		 * @param enabled Un booléen par onglet (faux = grisé) ; nullptr = tous actifs.
		 * @return L'indice de l'onglet sélectionné ; 0 si aucun onglet ou si l'indice retenu sort de la barre.
		 */
		NKENTSEU_NKGUI_API int32 TabBarEx(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count,
										  const bool *enabled) noexcept;
		/**
		 * @fn TabBarOriented
		 * @brief La MÊME barre, en colonne quand `vertical` est vrai.
		 *
		 * 🔴 UNE OPTION, PAS UNE SECONDE FONCTION. Rodolf, 28/09 : « on a déjà
		 *    des onglets horizontaux, on doit aussi avoir des onglets
		 *    verticaux ». Écrire `TabBarVertical` à côté aurait donné deux
		 *    dessins d'onglet, deux gestions de sélection et deux jeux de
		 *    couleurs — et le jour où l'onglet actif change d'apparence, une
		 *    seule des deux suivrait. *Deux chemins qui peignent le même widget.*
		 *
		 * ⚠️ SEULES LA GÉOMÉTRIE ET LA PLACE DU LISERÉ CHANGENT : en colonne, un
		 *    onglet prend toute la largeur de la région et son liseré passe à
		 *    GAUCHE — posé en bas, il se lirait comme une séparation entre deux
		 *    onglets, pas comme un état.
		 * @param ctx Le contexte NKGui.
		 * @param id La chaîne d'identité de la barre.
		 * @param labels Les libellés des onglets.
		 * @param count Le nombre d'onglets.
		 * @param enabled Un booléen par onglet (faux = grisé) ; nullptr = tous actifs.
		 * @param vertical Vrai = en colonne, chaque onglet sur toute la largeur et son liseré à gauche.
		 * @return L'indice de l'onglet sélectionné ; 0 si aucun onglet ou si l'indice retenu sort de la barre.
		 */
		NKENTSEU_NKGUI_API int32 TabBarOriented(NkGuiContext &ctx, const char *id, const char *const *labels,
												int32 count, const bool *enabled, bool vertical) noexcept;

		/**
		 * @struct NkGuiTabBarOptions
		 * @brief Ce qu'une barre d'onglets doit savoir en plus pour être AUSSI le rail
		 * de pastilles d'une coquille d'éditeur.
		 *
		 * 🔴 POURQUOI CES CHAMPS EXISTENT. Rodolf, 28/09 : « ce tiroir est aussi
		 *    un ensemble de fenêtres, dont les onglets verticaux ont été
		 *    remplacés par les pastilles ». Il a raison, et le rail le prouvait
		 *    à sa manière : il refaisait à la main la géométrie, le survol, la
		 *    sélection et l'infobulle d'une barre d'onglets — sans jamais rien
		 *    noter dans le relevé. **Les pastilles n'étaient mesurables par
		 *    personne.**
		 *
		 *    Mais une substitution directe aurait perdu trois choses que le rail
		 *    dit et qu'une barre ordinaire ne sait pas dire. Les voici, et elles
		 *    ne sont pas des options de confort :
		 */
		struct NkGuiTabBarOptions {
				/// En colonne plutôt qu'en ligne.
				bool vertical = false;
				/// ① PASTILLE : l'onglet est un CARRÉ de `cote` px et son contenu
				///    est dessiné par l'appelant (icône vectorielle, badge…) au
				///    lieu d'un libellé. 0 = onglet ordinaire à libellé.
				float32 side = 0.f;
				void (*icon)(NkGuiContext &ui, const NkRect &r, int32 index, bool active, bool hover,
							 void *user) = nullptr;
				void *iconUser = nullptr;
				/// ② REFERMABLE : cliquer l'onglet ACTIF le désélectionne et la
				///    barre rend −1. Un tiroir se referme par sa propre pastille ;
				///    une barre d'onglets ordinaire garde toujours une sélection.
				bool closable = false;
				/// ③ SÉLECTION DÉTENUE PAR L'APPELANT. La coquille possède déjà
				///    `mRailOuvert` et le sauvegarde dans l'état d'interface ;
				///    laisser la barre tenir une SECONDE vérité en aurait fait
				///    deux qui divergent au premier rechargement.
				///    −2 = la barre garde la sienne ; sinon la valeur est imposée.
				int32 forcedSelection = -2;
				/// Infobulles par onglet (nullptr = le libellé).
				const char *const *tooltips = nullptr;
				/// Écart entre deux onglets, en px (0 = le défaut de l'orientation).
				float32 gap = 0.f;
		};

		/**
		 * @fn TabBarOpt
		 * @brief La barre d'onglets COMPLÈTE — celle dont `TabBar`, `TabBarEx` et
		 * `TabBarOriented` ne sont que des portes. Rend l'index sélectionné, ou
		 * −1 si `refermable` et que l'onglet actif vient d'être refermé.
		 * @param ctx Le contexte NKGui.
		 * @param id La chaîne d'identité de la barre ; la sélection est retenue sous elle, sauf si
		 *        `opt.forcedSelection` la donne.
		 * @param labels Les libellés des onglets (nul = libellés vides).
		 * @param count Le nombre d'onglets.
		 * @param enabled Un booléen par onglet (faux = grisé, non sélectionnable) ; nullptr = tous actifs.
		 * @param opt Les options : orientation, pastilles, refermable, sélection imposée, infobulles, écart.
		 * @return L'indice sélectionné ; -1 si `refermable` et qu'aucun onglet n'est ouvert ; sans onglet, -1 si
		 *         `refermable`, 0 sinon.
		 */
		NKENTSEU_NKGUI_API int32 TabBarOpt(NkGuiContext &ctx, const char *id, const char *const *labels, int32 count,
										   const bool *enabled, const NkGuiTabBarOptions &opt) noexcept;
		// Onglets RENOMMABLES : `labels` = tableau de tampons MUTABLES (chacun de
		// taille `labelBufSize`), double-clic sur un onglet l'édite inline. `enabled`
		// et `allowRename` (nullptr = défauts) permettent de griser / refuser le
		// renommage onglet par onglet, dynamiquement.
		/**
		 * @fn TabBarEditable
		 * @brief Barre d'onglets renommables : un double-clic sur un onglet édite son libellé sur place.
		 * @param ctx Le contexte NKGui.
		 * @param id La chaîne d'identité de la barre ; la sélection est retenue sous elle.
		 * @param labels Les tampons des libellés, modifiables, chacun de `labelBufSize` octets.
		 * @param count Le nombre d'onglets.
		 * @param labelBufSize La taille de chaque tampon en octets.
		 * @param enabled Un booléen par onglet (faux = grisé) ; nullptr = tous actifs.
		 * @param allowRename Un booléen par onglet (faux = renommage refusé) ; nullptr = tous renommables.
		 * @return L'indice de l'onglet sélectionné ; 0 si `count` <= 0 ou `labelBufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API int32 TabBarEditable(NkGuiContext &ctx, const char *id, char *const *labels, int32 count,
												int32 labelBufSize, const bool *enabled = nullptr,
												const bool *allowRename = nullptr) noexcept;

		// Conteneur : fond + barre de titre + ouvre la région de layout (clip).
		// (Niveau unique pour l'instant ; l'imbrication viendra avec une pile.)
		/**
		 * @fn BeginPanel
		 * @brief Ouvre un panneau : fond, barre de titre, puis une zone de contenu qui défile si les widgets
		 * débordent.
		 * @param ctx Le contexte NKGui.
		 * @param title Le titre, qui donne aussi l'identité ; nul ou vide = pas de barre de titre (identité
		 *        `##panel`).
		 * @param r Le rectangle du panneau entier, en pixels.
		 * @return Vrai si la zone est ouverte (fermer par `EndPanel`) ; faux seulement quand les zones défilables
		 *         sont déjà imbriquées `NkGuiContext::ChildMax` fois.
		 */
		NKENTSEU_NKGUI_API bool BeginPanel(NkGuiContext &ctx, const char *title, const NkRect &r) noexcept;
		/**
		 * @fn EndPanel
		 * @brief Ferme le panneau : la découpe et la disposition d'avant sont rétablies.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndPanel(NkGuiContext &ctx) noexcept;

		// ── Fenêtres FLOTTANTES (multi-fenêtres façon ImGui) ──────────────────
		// Fenêtre déplaçable (barre de titre) + redimensionnable (coin bas-droit) +
		// repliable (chevron) + fermable (`open` → croix). Plusieurs fenêtres
		// coexistent dans la fenêtre OS, avec Z-ORDER : cliquer en passe une devant
		// (occlusion gérée). Position/taille/repli PERSISTÉS par titre. Appeler End
		// UNIQUEMENT si Begin retourne true (convention NKGui, comme BeginPanel).
		//   if (Begin(ctx,"Inspecteur",&open)) { …widgets… EndWindow(ctx); }
		// (sortie en fenêtre OS séparée = multi-viewport, viendra avec les backends.)
		// Pos/taille de la PROCHAINE fenêtre, appliquées à sa CRÉATION (FirstUseEver) —
		// l'utilisateur peut ensuite la bouger/redimensionner. Idéal pour le layout par
		// défaut des panneaux d'un éditeur.
		/**
		 * @fn SetNextWindowPos
		 * @brief Position de la prochaine fenêtre, appliquée à sa création seulement ; l'utilisateur peut ensuite la
		 * déplacer.
		 * @param ctx Le contexte NKGui.
		 * @param x L'abscisse du coin haut-gauche, en pixels.
		 * @param y L'ordonnée du coin haut-gauche, en pixels.
		 */
		NKENTSEU_NKGUI_API void SetNextWindowPos(NkGuiContext &ctx, float32 x, float32 y) noexcept;
		/**
		 * @fn SetNextWindowSize
		 * @brief Taille de la prochaine fenêtre, appliquée à sa création seulement ; l'utilisateur peut ensuite la
		 * redimensionner.
		 * @param ctx Le contexte NKGui.
		 * @param w La largeur, en pixels.
		 * @param h La hauteur, en pixels.
		 */
		NKENTSEU_NKGUI_API void SetNextWindowSize(NkGuiContext &ctx, float32 w, float32 h) noexcept;
		/**
		 * @fn Begin
		 * @brief Ouvre une fenêtre flottante : déplaçable, redimensionnable, repliable, fermable, au-dessus des
		 * autres au clic ; position, taille et repli retenus par titre.
		 * @param ctx Le contexte NKGui.
		 * @param title Le titre, qui donne aussi l'identité.
		 * @param open L'état ouvert (nullptr = pas de croix) ; faux = la fenêtre n'est pas affichée, la croix le met
		 *        à faux.
		 * @param flags Les drapeaux de fenêtre (`NkGuiWindowFlags`).
		 * @return Vrai si le contenu est à dessiner, puis `EndWindow` ; faux si la fenêtre est fermée, repliée,
		 *         onglet inactif d'un dock, ou si `NkGuiContext::WinMax` fenêtres sont déjà ouvertes dans l'image.
		 */
		NKENTSEU_NKGUI_API bool Begin(NkGuiContext &ctx, const char *title, bool *open = nullptr,
									  NkGuiWindowFlags flags = NkGuiWindowFlags::NK_GuiWindowFlags_None) noexcept;
		/**
		 * @fn EndWindow
		 * @brief Ferme la fenêtre ouverte par `Begin` (seulement si `Begin` a rendu vrai).
		 * @param ctx Le contexte NKGui ; sans fenêtre courante, l'appel ne fait rien.
		 */
		NKENTSEU_NKGUI_API void EndWindow(NkGuiContext &ctx) noexcept;

		// ── DOCKING : ancrer des fenêtres ensemble (splits + onglets) ─────────
		// Région où ancrer des fenêtres. À appeler AVANT les Begin des fenêtres
		// dockables. Glisser une fenêtre flottante par sa barre de titre sur le
		// DockSpace → boussole (centre = onglet, bords = split) ; relâcher = ancre.
		// Glisser un onglet vers le bas/dehors = désancre (redevient flottante).
		// Splitters draggables entre régions ancrées. (Mode v1.)
		/**
		 * @fn DockSpace
		 * @brief Région où ancrer des fenêtres ; une fenêtre glissée dessus par son titre montre une boussole (centre
		 * = onglet, bords = scission).
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la région.
		 * @param rect Le rectangle de la région, en pixels.
		 * @note À appeler avant les `Begin` des fenêtres ancrables. Glisser un onglet dehors détache la fenêtre.
		 */
		NKENTSEU_NKGUI_API void DockSpace(NkGuiContext &ctx, const char *idStr, const NkRect &rect) noexcept;
		// Ancre une fenêtre dans le DockSpace PAR PROGRAMME (layout par défaut au boot).
		// `zone` : 0 = onglet, 1 = gauche, 2 = droite, 3 = haut, 4 = bas (sur la 1re feuille).
		/**
		 * @fn DockBuilderDock
		 * @brief Ancre une fenêtre par programme (disposition par défaut au démarrage) ; une fenêtre déjà ancrée ne
		 * bouge pas.
		 * @param ctx Le contexte NKGui ; la racine des docks est créée au besoin.
		 * @param windowTitle Le titre de la fenêtre.
		 * @param zone 0 = onglet dans la première feuille, 1 = gauche, 2 = droite, 3 = haut, 4 = bas ; dans un dock
		 *        vide, toujours en onglet.
		 */
		NKENTSEU_NKGUI_API void DockBuilderDock(NkGuiContext &ctx, const char *windowTitle, int32 zone) noexcept;
		// Ancre `windowTitle` en ONGLET dans le nœud de `targetTitle` (même barre).
		/**
		 * @fn DockBuilderDockTab
		 * @brief Ancre une fenêtre en onglet dans la feuille d'une autre ; une fenêtre déjà ancrée ne bouge pas.
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre à ancrer.
		 * @param targetTitle Le titre de la fenêtre cible ; si elle n'est pas ancrée, la fenêtre va en bas
		 *        (`DockBuilderDock` zone 4).
		 */
		NKENTSEU_NKGUI_API void DockBuilderDockTab(NkGuiContext &ctx, const char *windowTitle,
												   const char *targetTitle) noexcept;
		/**
		 * @fn DockBuilderDockSplit
		 * @brief Ancre `windowTitle` en **SCINDANT** le nœud de `targetTitle`, au lieu d'y
		 * poser un onglet. `zone` : 1 = gauche, 2 = droite, 3 = haut, 4 = bas.
		 *
		 * 🔴 ELLE MANQUAIT, ET C'EST TOUT L'ÉCART ENTRE « DEUX ONGLETS » ET « DEUX
		 *    PANNEAUX ». Rodolf, 28/09 : « il faut en faire deux panneaux
		 *    redimensionnables au lieu d'un avec deux sections ». Deux panneaux
		 *    déclarant le même côté devenaient DEUX ONGLETS — on n'en voit alors
		 *    qu'un, et rien ne se redimensionne. Le moteur savait déjà scinder
		 *    (`DockWindow(..., zone)`) ; seule la porte publique manquait.
		 *
		 * ⚠️ SI LA CIBLE N'EST PAS ANCRÉE, on retombe sur le côté demandé plutôt
		 *    que de ne rien faire : un panneau qui n'apparaît pas est pire qu'un
		 *    panneau mal placé.
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre à ancrer ; déjà ancrée, elle ne bouge pas.
		 * @param targetTitle Le titre de la fenêtre dont la feuille est scindée.
		 * @param zone 1 = gauche, 2 = droite, 3 = haut, 4 = bas.
		 */
		NKENTSEU_NKGUI_API void DockBuilderDockSplit(NkGuiContext &ctx, const char *windowTitle,
													 const char *targetTitle, int32 zone) noexcept;
		// Sélectionne l'ONGLET d'une fenêtre ancrée (révéler un panneau par raccourci) :
		// la feuille qui la contient bascule son `activeTab` dessus. false si non ancrée.
		/**
		 * @fn DockFocusWindow
		 * @brief Rend actif l'onglet d'une fenêtre ancrée (révéler un panneau par raccourci).
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 * @return Vrai si la fenêtre est ancrée et son onglet activé ; faux sinon.
		 */
		NKENTSEU_NKGUI_API bool DockFocusWindow(NkGuiContext &ctx, const char *windowTitle) noexcept;
		// Vrai si la fenêtre est ANCRÉE dans une feuille de dock (la meta survit à la
		// fermeture -> une fenêtre fermée puis rouverte retrouve sa place).
		/**
		 * @fn DockIsWindowDocked
		 * @brief Dit si une fenêtre est ancrée dans une feuille de dock (l'ancrage survit à la fermeture de la
		 * fenêtre).
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 * @return Vrai si elle est ancrée dans une feuille existante.
		 */
		NKENTSEU_NKGUI_API bool DockIsWindowDocked(NkGuiContext &ctx, const char *windowTitle) noexcept;
		// Feuille de dock où la fenêtre est ancrée (-1 = flottante / non ancrée).
		/**
		 * @fn DockWindowNode
		 * @brief Indice de la feuille de dock où une fenêtre est ancrée.
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 * @return L'indice de la feuille ; -1 si la fenêtre flotte ou est inconnue.
		 */
		NKENTSEU_NKGUI_API int32 DockWindowNode(NkGuiContext &ctx, const char *windowTitle) noexcept;
		// Retire la fenêtre de sa feuille SANS drag (meta dockNode = -1) ; une feuille
		// vidée collapse -> la zone disparaît (fermeture de sidebar façon VSCode).
		/**
		 * @fn DockDetachWindow
		 * @brief Retire une fenêtre de sa feuille sans glisser ; une feuille vidée se replie et sa zone disparaît.
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 */
		NKENTSEU_NKGUI_API void DockDetachWindow(NkGuiContext &ctx, const char *windowTitle) noexcept;
		// (25/09) ELAGUE LES FEUILLES VIDES de l'arbre de docks, et rend leur nombre.
		//
		// ⚠️ CE N'EST PAS UN ALGORITHME NEUF : elle appelle `DockCollapseLeaf`, qui
		//    existe depuis toujours et que `DockDetachWindow` utilise deja. Il vivait
		//    seulement dans un espace anonyme, donc hors d'atteinte d'un appelant -- et
		//    une coquille qui en avait besoin s'est vu refuser le geste plutot que d'en
		//    ecrire une seconde version. Cette ligne DECLARE ce qui existe.
		//
		// A QUOI CA SERT : une disposition RELUE d'un fichier peut contenir des feuilles
		//    auxquelles plus aucune fenetre n'est liee (un panneau que l'hote refuse
		//    desormais d'ouvrir). Une feuille sans fenetre RESERVE QUAND MEME SA
		//    LARGEUR : a l'ecran, une colonne vide. `DockDetachWindow` collapse a la
		//    detache ; ceci collapse ce qui n'a jamais ete rempli.
		//
		// ⚠️ ELLE NE TOUCHE JAMAIS UNE FEUILLE QUI PORTE UNE FENETRE. C'est LE risque
		//    de cette fonction, et il se paie en fenetres perdues : le negatif du banc
		//    l'eprouve explicitement.
		/**
		 * @fn DockPruneEmpty
		 * @brief Élague les feuilles vides de l'arbre des docks (une disposition relue peut en contenir) ; ne touche
		 * jamais une feuille qui porte une fenêtre.
		 * @param ctx Le contexte NKGui.
		 * @return Le nombre de feuilles élaguées.
		 */
		NKENTSEU_NKGUI_API int32 DockPruneEmpty(NkGuiContext &ctx) noexcept;
		// Marque une fenêtre « barre d'onglets masquée quand elle est SEULE dans sa
		// feuille » (crée la meta au besoin). Réservé au panneau central (éditeur) :
		// les autres (Terminal, Sortie, sidebars) gardent TOUJOURS leurs onglets.
		/**
		 * @fn DockWindowHideSingleTab
		 * @brief Masque la barre d'onglets d'une fenêtre quand elle est seule dans sa feuille (réservé au panneau
		 * central).
		 * @param ctx Le contexte NKGui ; la fiche de la fenêtre est créée au besoin.
		 * @param windowTitle Le titre de la fenêtre.
		 * @param hide Vrai = barre masquée quand la fenêtre est seule (si `ctx.dockHideSingleTab` est aussi vrai).
		 */
		NKENTSEU_NKGUI_API void DockWindowHideSingleTab(NkGuiContext &ctx, const char *windowTitle, bool hide) noexcept;
		// (08/11) LA CROIX D'ONGLET, OPT-IN (une app qui n'appelle rien ne change pas) : l'onglet de la fenetre porte
		// une croix, dessinee sur l'onglet actif et au survol des autres (facon VS Code) ; un clic la rend dans
		// `ctx.dockTabCloseWin` (l'app ferme, puis remet NONE). La place de la croix est toujours reservee : rien ne
		// bouge au survol.
		/**
		 * @fn DockWindowClosableTab
		 * @brief Donne une croix à l'onglet d'une fenêtre ancrée ; un clic sur la croix la rend dans
		 * `ctx.dockTabCloseWin`.
		 * @param ctx Le contexte NKGui ; la fiche de la fenêtre est créée au besoin.
		 * @param windowTitle Le titre de la fenêtre.
		 * @param closable Vrai = croix dessinée sur l'onglet actif et au survol des autres ; sa place est toujours
		 *        réservée.
		 * @note L'application ferme la fenêtre puis remet `ctx.dockTabCloseWin` à NONE.
		 */
		NKENTSEU_NKGUI_API void DockWindowClosableTab(NkGuiContext &ctx, const char *windowTitle,
													  bool closable) noexcept;
		// La croix de l'onglet a-t-elle ete dessinee depuis la derniere lecture ? `out` : son rectangle (bancs).
		/**
		 * @fn DockWindowTabCloseRect
		 * @brief Dit si la croix de l'onglet d'une fenêtre a été dessinée depuis la dernière lecture, et où (pour les
		 * bancs).
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 * @param out Reçoit le rectangle de la croix quand la réponse est vraie.
		 * @return Vrai si la croix a été dessinée ; la marque est alors remise à faux.
		 */
		NKENTSEU_NKGUI_API bool DockWindowTabCloseRect(NkGuiContext &ctx, const char *windowTitle,
													   NkRect &out) noexcept;
		// La fenetre est-elle ancree dans une feuille dont la barre d'onglets est DESSINEE (plus d'une fenetre, ou une
		// fenetre seule qui ne masque pas sa barre) ?
		/**
		 * @fn DockWindowTabBarShown
		 * @brief Dit si la feuille d'une fenêtre ancrée dessine sa barre d'onglets.
		 * @param ctx Le contexte NKGui.
		 * @param windowTitle Le titre de la fenêtre.
		 * @return Vrai si la feuille porte plusieurs fenêtres, ou une seule qui ne masque pas sa barre ; faux si la
		 *         fenêtre n'est pas ancrée.
		 */
		NKENTSEU_NKGUI_API bool DockWindowTabBarShown(NkGuiContext &ctx, const char *windowTitle) noexcept;
		// DockSpace qui remplit TOUT le viewport (responsive : suit la taille de la
		// fenêtre OS → le dock + les fenêtres ancrées s'agrandissent avec elle).
		// `topMargin` = hauteur réservée en haut (ex. barre de menus).
		/**
		 * @fn DockSpaceOverViewport
		 * @brief Région d'ancrage qui remplit tout le viewport et suit sa taille.
		 * @param ctx Le contexte NKGui.
		 * @param topMargin La hauteur réservée en haut (une barre de menus), en pixels.
		 */
		NKENTSEU_NKGUI_API void DockSpaceOverViewport(NkGuiContext &ctx, float32 topMargin = 0.f) noexcept;
		// Bouton « + » d'onglet (opt-in : l'app pose `ctx.dockTabAddButton = true`).
		// Après DockSpace, `DockTabAddRequest` renvoie la FEUILLE où « + » a été cliqué
		// (-1 = aucun) ; l'app crée alors une fenêtre et l'ancre via `DockAddTab`.
		// #3 : fusionne `winTitle` dans `hostTitle` PAR PROGRAMME → `hostTitle` devient
		// un hôte de dock flottant à onglets (layout par défaut au boot).
		/**
		 * @fn DockWindowIntoWindow
		 * @brief Fusionne une fenêtre dans une autre par programme : l'hôte devient une fenêtre flottante à onglets.
		 * @param ctx Le contexte NKGui ; les fiches des deux fenêtres sont créées au besoin.
		 * @param hostTitle Le titre de la fenêtre hôte.
		 * @param winTitle Le titre de la fenêtre à fusionner ; déjà ancrée, elle ne bouge pas.
		 */
		NKENTSEU_NKGUI_API void DockWindowIntoWindow(NkGuiContext &ctx, const char *hostTitle,
													 const char *winTitle) noexcept;
		/**
		 * @fn DockTabAddRequest
		 * @brief Feuille où le bouton « + » d'onglet a été cliqué (bouton activé par `ctx.dockTabAddButton = true`).
		 * @param ctx Le contexte NKGui.
		 * @return L'indice de la feuille, à lire après `DockSpace` ; -1 = aucun clic. L'application crée alors une
		 *         fenêtre et l'ancre par `DockAddTab`.
		 */
		NKENTSEU_NKGUI_API int32 DockTabAddRequest(NkGuiContext &ctx) noexcept;
		/**
		 * @fn DockAddTab
		 * @brief Ancre une fenêtre en onglet dans une feuille donnée (après un clic « + », voir `DockTabAddRequest`).
		 * @param ctx Le contexte NKGui ; la fiche de la fenêtre est créée au besoin.
		 * @param windowTitle Le titre de la fenêtre ; déjà ancrée, elle ne bouge pas.
		 * @param node L'indice de la feuille ; un indice qui n'est pas une feuille = rien.
		 */
		NKENTSEU_NKGUI_API void DockAddTab(NkGuiContext &ctx, const char *windowTitle, int32 node) noexcept;

		// ── Zone défilable + ListBox ──────────────────────────────────────────
		// Région à défilement VERTICAL : clippe son contenu à `rect`, gère la molette
		// (survol) + une scrollbar draggable a droite, scroll persistant par `idStr`.
		// L'app dessine ses widgets entre Begin/EndChild ; ce qui déborde défile.
		// (v1 : un seul niveau, pas d'imbrication.) Brique du multi-ligne, longues listes…
		// `horizontal=true` active aussi le défilement HORIZONTAL (scrollbar basse +
		// Maj/molette horizontale), pour du contenu à largeur fixe plus large que la vue.
		/**
		 * @fn BeginChild
		 * @brief Ouvre une zone défilable : contenu découpé au rectangle, molette au survol, barre glissable à
		 * droite, défilement retenu par identité.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la zone.
		 * @param rect Le rectangle de la zone, en pixels.
		 * @param border Vrai = un cadre est peint autour.
		 * @param horizontal Vrai = défile aussi en largeur (barre en bas, Maj+molette ou molette horizontale).
		 * @return Vrai si la zone est ouverte (fermer par `EndChild`) ; faux quand les zones sont déjà imbriquées
		 *         `NkGuiContext::ChildMax` fois.
		 */
		NKENTSEU_NKGUI_API bool BeginChild(NkGuiContext &ctx, const char *idStr, const NkRect &rect, bool border = true,
										   bool horizontal = false) noexcept;
		/**
		 * @fn EndChild
		 * @brief Ferme la zone défilable : la découpe et la disposition d'avant sont rétablies.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndChild(NkGuiContext &ctx) noexcept;
		// La largeur VISUELLE d'un séparateur redimensionnable, en pixels.
		//
		// ⚠️ UN SEUL NOMBRE, PARCE QUE DEUX ONT DÉJÀ DIVERGÉ. Le séparateur du
		//    dock se peignait sur 4 px ; la poignée d'un tiroir ancré, sur 1.
		//    Même fonction, même geste, deux épaisseurs — Rodolf, 28/09 : « le
		//    séparateur à droite n'est toujours pas correct ». Tout bord
		//    redimensionnable de l'écosystème lit cette valeur, et aucun ne la
		//    réécrit. La zone de PRÉHENSION reste plus large que le trait (on
		//    attrape 10 px, on en voit 4) : c'est délibéré, et c'est la même
		//    marge des deux côtés.
		/**
		 * @fn NkGuiSplitterWidth
		 * @brief Largeur visible d'un séparateur redimensionnable, la même pour tout bord redimensionnable de
		 * l'écosystème.
		 * @return 4 pixels.
		 */
		NKENTSEU_NKGUI_API float32 NkGuiSplitterWidth() noexcept;
		// Réserve une BANDE FIXE en haut de la zone défilable courante : elle ne
		// défile pas, et le contenu commence dessous. C'est ce qui fait qu'une
		// fenêtre garde son en-tête — donc sa poignée, donc la possibilité d'être
		// détachée. Un en-tête dessiné avec `NextItemRect` part avec le contenu.
		//
		// ⚠️ DEUX APPELS : la bande se peint avec SON découpage, que la fin
		//    remplace par celui du contenu. À poser juste après `Begin`/`BeginChild`.
		//
		//      NkRect bande;
		//      if (NkGuiFixedBandStart(ctx, 34.f, bande)) { … ; NkGuiFixedBandEnd(ctx); }
		//
		// Rend `false` s'il n'y a aucun cadre, ou si la bande mange toute la zone.
		/**
		 * @fn NkGuiFixedBandStart
		 * @brief Réserve en haut de la zone défilable courante une bande qui ne défile pas ; le contenu commence
		 * dessous.
		 * @param ctx Le contexte NKGui ; à appeler juste après `Begin` ou `BeginChild`.
		 * @param height La hauteur de la bande, en pixels.
		 * @param bandOut Reçoit le rectangle de la bande, à peindre avant `NkGuiFixedBandEnd`.
		 * @return Vrai si la bande est posée ; faux sans zone défilable, si `hauteur` <= 0 ou si la bande mangerait
		 *         toute la zone.
		 */
		NKENTSEU_NKGUI_API bool NkGuiFixedBandStart(NkGuiContext &ctx, float32 height, NkRect &bandOut) noexcept;
		/**
		 * @fn NkGuiFixedBandEnd
		 * @brief Termine la bande fixe : la découpe du contenu remplace celle de la bande.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void NkGuiFixedBandEnd(NkGuiContext &ctx) noexcept;
		// L'ordonnée du BAS de la zone défilable courante, en coordonnées de
		// CONTENU — ce qu'il faut pour qu'un panneau partage sa hauteur (« la
		// liste prend tout ce qui reste ») sans que le fond recule quand on
		// descend. Le bas ÉCRAN (`area.y + area.h`) ferait une boucle : il
		// s'éloigne du curseur d'exactement le défilement, donc la borne de
		// défilement suit le défilement et ne l'arrête jamais.
		// Rend `false` s'il n'y a aucun cadre : sans cadre il n'y a pas de bas
		// visible, et un chiffre inventé rendrait le montage indétectable.
		// Mesuré par le banc b21 (CasDefilementFondMouvant).
		/**
		 * @fn NkGuiBottomVisible
		 * @brief Ordonnée du bas visible de la zone défilable courante, en coordonnées de contenu (pour qu'une liste
		 * « prenne tout ce qui reste »).
		 * @param ctx Le contexte NKGui.
		 * @param bottomOut Reçoit l'ordonnée.
		 * @return Vrai si une zone défilable est ouverte ; faux sinon (`bottomOut` n'est pas écrit).
		 */
		NKENTSEU_NKGUI_API bool NkGuiBottomVisible(NkGuiContext &ctx, float32 &bottomOut) noexcept;
		// ListBox = cadre défilable ; l'app dessine ses Selectable()/SelectItem() dedans.
		/**
		 * @fn BeginListBox
		 * @brief Ouvre une liste : une zone défilable encadrée où l'application dessine ses `Selectable` ou
		 * `SelectItem`.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la liste.
		 * @param rect Le rectangle de la liste, en pixels.
		 * @return Comme `BeginChild` : vrai si la zone est ouverte (fermer par `EndListBox`).
		 */
		NKENTSEU_NKGUI_API bool BeginListBox(NkGuiContext &ctx, const char *idStr, const NkRect &rect) noexcept;
		/**
		 * @fn EndListBox
		 * @brief Ferme la liste.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndListBox(NkGuiContext &ctx) noexcept;

		// ── Table (colonnes redimensionnables, zébrures, en-tête) ─────────────
		// Idiome ImGui amélioré « à notre sauce » (l'exemple d'emploi est dans
		// Docs/exemples/Runtime/NKGui/a_compiler/NkGuiWidgets.md).
		// AMÉLIORATIONS vs ImGui : colonnes redimensionnables PAR DÉFAUT (glisser les
		// séparateurs d'en-tête, largeurs persistées par id) ; la table vit dans le
		// LAYOUT courant (donc scrolle naturellement si placée dans un panneau/child).
		// La table occupe toute la largeur du contenu au curseur. Tri = à venir.
		/**
		 * @fn BeginTable
		 * @brief Ouvre une table sur toute la largeur du contenu : colonnes redimensionnables (largeurs et tri
		 * retenus par identité), zébrures, en-tête.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la table.
		 * @param columns Le nombre de colonnes, ramené à `NkGuiTableMaxCols` au plus.
		 * @param flags Les drapeaux de table (bords, zébrures, redimensionnable, triable).
		 * @return Vrai si la table est ouverte (fermer par `EndTable`) ; faux si `columns` < 1.
		 * @note Exemples non compilés : Docs/exemples/Runtime/NKGui/a_compiler/NkGuiWidgets.md (table).
		 * @note Le commentaire au-dessus dit « Tri = à venir » : le tri existe (`TableGetSortColumn`).
		 */
		NKENTSEU_NKGUI_API bool BeginTable(NkGuiContext &ctx, const char *idStr, int32 columns,
										   NkGuiTableFlags flags = NkGuiTableFlags::NK_GuiTableFlags_Borders) noexcept;
		// Définit une colonne (libellé + largeur souhaitée px ; <=0 = étirable). À
		// appeler `columns` fois juste après BeginTable, avant TableHeadersRow.
		/**
		 * @fn TableSetupColumn
		 * @brief Déclare une colonne : libellé et largeur souhaitée ; à appeler `columns` fois juste après
		 * `BeginTable`.
		 * @param ctx Le contexte NKGui ; hors table, ou au-delà de `columns` appels, rien.
		 * @param label Le libellé de l'en-tête.
		 * @param width La largeur en pixels ; 0 ou moins = colonne étirable.
		 */
		NKENTSEU_NKGUI_API void TableSetupColumn(NkGuiContext &ctx, const char *label, float32 width = 0.f) noexcept;
		// Dessine la ligne d'en-tête (libellés) + gère le redimensionnement des colonnes.
		/**
		 * @fn TableHeadersRow
		 * @brief Dessine la ligne d'en-tête et gère le redimensionnement des colonnes (et le tri, avec le drapeau
		 * triable).
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void TableHeadersRow(NkGuiContext &ctx) noexcept;
		// Démarre une nouvelle ligne (fond alterné si RowBg).
		/**
		 * @fn TableNextRow
		 * @brief Commence une nouvelle ligne de la table, au fond alterné avec le drapeau de zébrures.
		 * @param ctx Le contexte NKGui ; hors table, rien.
		 * @param minHeight La hauteur minimale en pixels ; la ligne fait au moins la hauteur d'un élément.
		 */
		NKENTSEU_NKGUI_API void TableNextRow(NkGuiContext &ctx, float32 minHeight = 0.f) noexcept;
		// Passe à la cellule suivante (revient à la 1re colonne de la ligne suivante
		// si on était au bout). Ouvre la région de layout sur la cellule : les widgets
		// dessinés ensuite remplissent la cellule. Retourne true (cellule visible).
		/**
		 * @fn TableNextColumn
		 * @brief Passe à la cellule suivante (à la première de la ligne suivante en bout de ligne) et y ouvre la
		 * disposition.
		 * @param ctx Le contexte NKGui.
		 * @return Vrai si une cellule est ouverte ; faux hors table.
		 */
		NKENTSEU_NKGUI_API bool TableNextColumn(NkGuiContext &ctx) noexcept;
		// Positionne explicitement sur la colonne `n` de la ligne courante.
		/**
		 * @fn TableSetColumnIndex
		 * @brief Se place sur la colonne `n` de la ligne courante et y ouvre la disposition.
		 * @param ctx Le contexte NKGui.
		 * @param n L'indice de la colonne.
		 * @return Vrai si la cellule est ouverte ; faux hors table ou si `n` sort de [0, columns).
		 */
		NKENTSEU_NKGUI_API bool TableSetColumnIndex(NkGuiContext &ctx, int32 n) noexcept;
		/**
		 * @fn EndTable
		 * @brief Ferme la table : la disposition d'avant est rétablie et avancée de la hauteur de la table.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndTable(NkGuiContext &ctx) noexcept;
		// Tri (flag Sortable) : renvoie la colonne triée (`*outCol`) + le sens (`*outAscending`),
		// et true si un tri est actif (sinon col=-1). À appeler APRÈS TableHeadersRow ; l'app
		// trie ses données puis dessine les lignes dans l'ordre. La sélection est persistée.
		/**
		 * @fn TableGetSortColumn
		 * @brief Lit le tri de la table (drapeau triable), à appeler après `TableHeadersRow` ; l'application trie
		 * puis dessine ses lignes.
		 * @param ctx Le contexte NKGui.
		 * @param outCol Reçoit la colonne triée (-1 = aucune) ; peut être nul.
		 * @param outAscending Reçoit vrai pour un tri croissant ; peut être nul.
		 * @return Vrai si un tri est actif.
		 */
		NKENTSEU_NKGUI_API bool TableGetSortColumn(NkGuiContext &ctx, int32 *outCol, bool *outAscending) noexcept;
		// Contenu de cellule TEXTE, OPTIONNELLEMENT éditable par double-clic. À appeler
		// dans une cellule (après TableNextColumn). `idStr` = id STABLE et unique par
		// cellule (≠ texte édité). `editable=false` → simple affichage centré ; `true` →
		// survol surligné + double-clic = éditeur inline (TextEditField, Entrée valide,
		// Échap annule). Retourne true quand l'édition est validée (valeur modifiée).
		/**
		 * @fn TableCellText
		 * @brief Texte d'une cellule, éditable sur place au double-clic si demandé ; à appeler dans une cellule
		 * ouverte.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité de la cellule, stable et unique.
		 * @param buf Le tampon du texte, écrit par l'édition.
		 * @param bufSize La taille du tampon en octets.
		 * @param editable Faux = simple affichage ; vrai = survol surligné et double-clic pour éditer (Entrée ou clic
		 *        ailleurs valide, Échap rend l'ancien texte).
		 * @return Vrai à l'image où l'édition est validée ; faux sinon, et si `buf` est nul ou `bufSize` <= 1.
		 */
		NKENTSEU_NKGUI_API bool TableCellText(NkGuiContext &ctx, const char *idStr, char *buf, int32 bufSize,
											  bool editable = false) noexcept;

		// ── Popups / overlay ──────────────────────────────────────────────────
		// Liste déroulante. `preview` = texte affiché dans le champ ; `itemCount` =
		// nb d'éléments (dimensionne le popup). Si ouvert, retourne true : l'app
		// dessine ses Selectable() à l'intérieur (clic → fermer via ctx.ClosePopup())
		// puis appelle EndCombo. Le popup est rendu DANS LA COUCHE OVERLAY (au-dessus).
		// heightOverride > 0 : hauteur du champ imposee (sinon ItemHeight standard).
		/**
		 * @fn BeginCombo
		 * @brief Liste déroulante : un champ qui montre `preview`, et un clic ouvre la liste en surimpression.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @param preview Le texte affiché dans le champ.
		 * @param itemCount Le nombre d'éléments, qui dimensionne la liste.
		 * @param heightOverride La hauteur du champ en pixels ; 0 ou moins = la hauteur d'un élément.
		 * @return Vrai si la liste est ouverte : l'application y dessine ses `Selectable` (un choix ferme par
		 *         `ctx.ClosePopup()`), puis `EndCombo`.
		 */
		NKENTSEU_NKGUI_API bool BeginCombo(NkGuiContext &ctx, const char *label, const char *preview, int32 itemCount,
										   float32 heightOverride = 0.f) noexcept;
		/**
		 * @fn EndCombo
		 * @brief Ferme la liste déroulante (seulement si `BeginCombo` a rendu vrai).
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndCombo(NkGuiContext &ctx) noexcept;
		// Primitif de popup générique (fermé au clic-dehors / Échap). Ouvre avec
		// ctx.OpenPopup(ctx.GetId(idStr)). À refermer par EndPopup si true.
		// `rect` = où le popup se dessine (couche overlay) ; `ancre` = le widget
		// qui l'a ouvert (un clic dedans ne le referme pas). Retourne true tant
		// qu'il est ouvert : l'app dessine SES widgets dedans, puis EndPopup.
		/**
		 * @fn BeginPopup
		 * @brief Popup générique en surimpression, ouvert par `ctx.OpenPopup(ctx.GetId(idStr))` et fermé par un clic
		 * dehors ou Échap.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité du popup.
		 * @param rect Où le popup se dessine, en pixels.
		 * @param anchor Le rectangle du widget qui l'a ouvert ; un clic dedans ne le referme pas.
		 * @return Vrai tant qu'il est ouvert : l'application y dessine ses widgets, puis `EndPopup`.
		 */
		NKENTSEU_NKGUI_API bool BeginPopup(NkGuiContext &ctx, const char *idStr, const NkRect &rect,
										   const NkRect &anchor) noexcept;
		// La meme porte, par ID deja calcule : indispensable quand celui qui OUVRE
		// et celui qui DESSINE ne sont pas dans la meme pile d'identites (un
		// panneau ouvre, le crochet d'overlay dessine).
		/**
		 * @fn BeginPopupId
		 * @brief Le même popup, désigné par un identifiant déjà calculé (quand celui qui ouvre et celui qui dessine
		 * n'ont pas la même pile d'identités).
		 * @param ctx Le contexte NKGui.
		 * @param id L'identifiant du popup.
		 * @param rect Où le popup se dessine, en pixels.
		 * @param anchor Le rectangle du widget qui l'a ouvert.
		 * @return Vrai tant qu'il est ouvert ; fermer alors par `EndPopup`.
		 */
		NKENTSEU_NKGUI_API bool BeginPopupId(NkGuiContext &ctx, NkGuiId id, const NkRect &rect,
											 const NkRect &anchor) noexcept;
		/**
		 * @fn EndPopup
		 * @brief Ferme le popup courant : la molette ne passe pas à ce qui suit, la disposition du parent est
		 * rétablie.
		 * @param ctx Le contexte NKGui ; sans popup courant, rien.
		 */
		NKENTSEU_NKGUI_API void EndPopup(NkGuiContext &ctx) noexcept;

		// ── Menus (barre + sous-menus imbriqués + contextuel) ─────────────────
		// Barre de menus horizontale (titres via BeginMenu). À fermer par EndMenuBar.
		/**
		 * @fn BeginMenuBar
		 * @brief Barre de menus horizontale ; ses titres viennent de `BeginMenu`. À fermer par `EndMenuBar`.
		 * @param ctx Le contexte NKGui ; la politique de dépassement repart à « pas de plafond ».
		 * @param rect Le rectangle de la barre, en pixels.
		 * @return Toujours vrai.
		 */
		NKENTSEU_NKGUI_API bool BeginMenuBar(NkGuiContext &ctx, const NkRect &rect) noexcept;
		/**
		 * @fn BeginMenuBar
		 * @brief Même bande, mais les TITRES s'arrêtent à `limitTitles` (x absolu) : ce
		 * qui ne tient plus descend sous un bouton « … » déroulant, sous-menus
		 * compris.
		 *
		 * 🔴 POURQUOI DEUX NOMBRES PLUTÔT QU'UNE BANDE PLUS COURTE. Le `rect`
		 *    peint le FOND (il doit couvrir toute la bande, sinon un trou se voit
		 *    au milieu du bandeau) ; `limitTitles` dit jusqu'où les titres ont le
		 *    DROIT d'aller (avant le titre du document, centré par l'hôte). Une
		 *    bande raccourcie confondrait les deux et laisserait le fond troué.
		 *
		 * ⚠️ La limite est bornée des deux côtés : jamais au-delà de la bande,
		 *    jamais en deçà de quoi poser le « … » — une limite trop courte
		 *    rendrait les menus INATTEIGNABLES, ce qui est pire que serré.
		 * @param ctx Le contexte NKGui.
		 * @param rect Le rectangle de la barre, peint en entier.
		 * @param limitTitles L'abscisse absolue où les titres s'arrêtent, bornée entre la bande et la place du « …
		 *        ».
		 * @return Toujours vrai.
		 */
		NKENTSEU_NKGUI_API bool BeginMenuBar(NkGuiContext &ctx, const NkRect &rect, float32 limitTitles) noexcept;
		/**
		 * @fn NkGuiMenuBarPolicy
		 * @brief La politique de dépassement, à poser JUSTE APRÈS `BeginMenuBar`.
		 *
		 * `limitTitles` : x absolu, TOUJOURS une position — il n'y a pas de
		 *                  sentinelle. Qui ne veut pas la changer passe
		 *                  `ctx.menuBarLimit`. (Un « ≤ 0 = ne change rien »
		 *                  avalait en silence les limites légitimement
		 *                  négatives : *une sentinelle n'est pas une position*.)
		 * `maxTitles`    : nombre de titres tolérés dans la bande (-1 = pas de
		 *                  plafond ; 0 = AUCUN titre : un menu unique « ☰ » les
		 *                  porte tous -- la maquette validée, 17/12/2026 ; il
		 *                  était ramené à 1 avant).
		 * Après `EndMenuBar`, `ctx.menuBarWidths[0..menuBarTitleCount)` donne la
		 * largeur de chaque titre déclaré (texte + 20), versés compris.
		 *
		 * 🔴 DEUX RÈGLES, PAS UNE, ET LA SECONDE N'EST PAS UN DOUBLON : sur un
		 *    grand écran quinze menus TIENNENT en largeur et restent illisibles.
		 *    La largeur protège la mise en page, le nombre protège la lecture.
		 *
		 * ⚠️ ELLE SE REDÉCLARE À CHAQUE BANDE. `BeginMenuBar` la remet à « pas de
		 *    plafond » : une politique rémanente s'appliquerait à la barre d'une
		 *    autre fenêtre sans que rien ne le dise.
		 *
		 * Les documents `.nkgui` n'appellent pas ceci : leur nœud `MenuBar` porte
		 * les clés `maxMenus` / `reserveDroite`, et le monteur les traduit ici.
		 * @param ctx Le contexte NKGui.
		 * @param limitTitles L'abscisse absolue où les titres s'arrêtent (pas de sentinelle : `ctx.menuBarLimit`
		 *        pour la garder).
		 * @param maxTitles Le nombre de titres tolérés : -1 = pas de plafond, 0 = un seul menu « ☰ » les porte tous.
		 */
		NKENTSEU_NKGUI_API void NkGuiMenuBarPolicy(NkGuiContext &ctx, float32 limitTitles, int32 maxTitles) noexcept;
		/**
		 * @fn EndMenuBar
		 * @brief Ferme la barre de menus, et le menu « … » de dépassement s'il était ouvert.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndMenuBar(NkGuiContext &ctx) noexcept;
		// Menu déroulant. Appelé dans une MenuBar (titre) OU dans un autre menu
		// (SOUS-MENU, flyout à droite) — imbrication à profondeur arbitraire. Si
		// ouvert, retourne true : l'app dessine MenuItem()/BeginMenu()/Separator()
		// ou TOUT widget (graphismes custom) à l'intérieur, puis appelle EndMenu.
		/**
		 * @fn BeginMenu
		 * @brief Menu déroulant : titre dans une barre de menus, ou sous-menu qui s'ouvre à droite dans un autre
		 * menu, à toute profondeur.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @return Vrai si le menu est ouvert : l'application y dessine `MenuItem`, `BeginMenu`, `Separator` ou tout
		 *         widget, puis `EndMenu`.
		 */
		NKENTSEU_NKGUI_API bool BeginMenu(NkGuiContext &ctx, const char *label) noexcept;
		/**
		 * @fn EndMenu
		 * @brief Ferme le menu (seulement si `BeginMenu` a rendu vrai) et retient sa taille mesurée pour l'image
		 * suivante.
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndMenu(NkGuiContext &ctx) noexcept;
		// Élément de menu cliquable (+ raccourci affiché à droite, optionnel).
		// Retourne true au clic (et ferme la chaîne de menus).
		// `checked` : l'entrée porte une COCHE à droite (état booléen). ⚠️ Une entrée
		// qui bascule un état DOIT porter une coche plutôt qu'un libellé qui
		// s'inverse — « Afficher la grille » devenant « Masquer la grille » oblige à
		// déduire l'état courant du libellé proposé, et on se trompe une fois sur
		// deux. Ajouté en DERNIER avec une valeur par défaut : aucun appelant
		// existant ne bouge, et le dessin est inchangé tant que `checked` est faux.
		/**
		 * @fn MenuItem
		 * @brief Entrée de menu cliquable, avec un raccourci affiché à droite et une coche facultatifs.
		 * @param ctx Le contexte NKGui.
		 * @param label Le libellé ; il donne aussi l'identité.
		 * @param shortcut Le raccourci affiché (nullptr = aucun) ; il n'est pas écouté.
		 * @param enabled Faux = grisée et non cliquable.
		 * @param checked Vrai = une coche est dessinée (une entrée qui bascule un état porte une coche, pas un
		 *        libellé qui s'inverse).
		 * @return Vrai à l'image du clic ; toute la chaîne de menus se ferme alors.
		 */
		NKENTSEU_NKGUI_API bool MenuItem(NkGuiContext &ctx, const char *label, const char *shortcut = nullptr,
										 bool enabled = true, bool checked = false) noexcept;
		// Menu CONTEXTUEL (clic droit) : l'app appelle
		// ctx.OpenPopupAt(ctx.GetId(idStr), mousePos) au clic droit, puis dessine
		// le contenu entre BeginPopupMenu/EndPopupMenu (mêmes MenuItem/BeginMenu).
		/**
		 * @fn BeginPopupMenu
		 * @brief Menu contextuel : ouvert par `ctx.OpenPopupAt(ctx.GetId(idStr), position)` au clic droit, gardé dans
		 * la vue.
		 * @param ctx Le contexte NKGui.
		 * @param idStr La chaîne d'identité du menu.
		 * @return Vrai s'il est ouvert : l'application y dessine ses `MenuItem` et `BeginMenu`, puis `EndPopupMenu`.
		 */
		NKENTSEU_NKGUI_API bool BeginPopupMenu(NkGuiContext &ctx, const char *idStr) noexcept;
		/**
		 * @fn EndPopupMenu
		 * @brief Ferme le menu contextuel (comme `EndMenu`).
		 * @param ctx Le contexte NKGui.
		 */
		NKENTSEU_NKGUI_API void EndPopupMenu(NkGuiContext &ctx) noexcept;

		// Infobulle au survol (couche overlay, au-dessus de tout). À appeler quand le
		// dernier widget est survolé : `if (ctx.IsItemHovered()) SetTooltip(ctx, "…");`.
		/**
		 * @fn SetTooltip
		 * @brief Infobulle en surimpression, au-dessus de tout ; à appeler quand le dernier widget est survolé
		 * (`ctx.IsItemHovered()`).
		 * @param ctx Le contexte NKGui ; sans police valide, rien.
		 * @param text Le texte (nul ou vide = rien).
		 */
		NKENTSEU_NKGUI_API void SetTooltip(NkGuiContext &ctx, const char *text) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUIWIDGETS_H__
