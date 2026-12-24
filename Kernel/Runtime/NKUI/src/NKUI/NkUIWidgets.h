// -----------------------------------------------------------------------------
// @File    NkUIWidgets.h
// @Brief   Tous les widgets NkUI — API immédiat-mode.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// @Paradigme
//  Chaque widget est une fonction qui :
//    1. Calcule son rect (via NkUILayout)
//    2. Gère les interactions (hover, clic, drag, clavier)
//    3. Délègue le dessin au DrawList (ou au ShapeOverride si défini)
//    4. Retourne un résultat (bool pressé, float modifié, etc.)
//
//  Convention d'ID :
//    Les widgets prennent un "label" : "Mon Bouton" ou "Mon Bouton##id_unique"
//    La partie après ## sert uniquement à l'ID (invisible à l'écran).
//    "##hidden" : pas d'étiquette, ID = "hidden".
//
//  ShapeOverride :
//    Si l'utilisateur a enregistré un override pour ce type de widget,
//    le dessin par défaut est remplacé par son callback. L'interaction
//    (hover/clic) fonctionne toujours normalement.
// -----------------------------------------------------------------------------

#pragma once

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
		 * @brief Sépare "Label##ID" → label visuel + ID unique
		 */
		struct NkUILabelParts {
				char label[256] = {};
				char id[128] = {};
		};

		/**
		 * @brief À ÉCRIRE
		 * @param raw À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_API NkUILabelParts NkParseLabel(const char *raw) noexcept;
		/**
		 * @brief À ÉCRIRE
		 * @param ctx À ÉCRIRE
		 * @param raw À ÉCRIRE
		 * @return À ÉCRIRE
		 */
		NKUI_API NkUIID NkLabelToID(NkUIContext &ctx, const char *raw) noexcept;

		// ============================================================
		// Options pour les widgets
		// ============================================================

		/**
		 * @brief À ÉCRIRE
		 */
		enum class NkUISliderValuePlacement : uint8 {
			NK_ABOVE_THUMB = 0,
			NK_BELOW_THUMB = 1,
			NK_LEFT_OF_SLIDER = 2,
			NK_RIGHT_OF_SLIDER = 3,
			NK_IN_LABEL = 4,
			NK_HIDDEN = 5
		};

		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUISliderValueOptions {
				NkUISliderValuePlacement placement = NkUISliderValuePlacement::NK_ABOVE_THUMB;
				NkVec2 offset = {0.f, 0.f}; // Décalage relatif final (pixels)
				float32 gap = 4.f;			// Espacement de base vis-à-vis du slider
				bool followThumb = true;	// Above/Below: suit le thumb si true, sinon centré sur slider
		};

		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUITextInputOptions {
				bool allowTextInput = true;
				bool repeatBackspace = true;
				bool repeatDelete = true;
				bool allowEnterNewLine = true;
				float32 repeatDelay = 0.35f;
				float32 repeatRate = 0.05f;
				float32 multilineLineSpacing = 1.2f;
				float32 multilineCharSpacing = 0.35f;
				bool multilineWrap = true;
		};

		/**
		 * @brief À ÉCRIRE
		 */
		struct NkUIListBoxOptions {
				bool multiSelect = false;
				bool toggleSelection = true;
				bool requireCtrlForMulti = false;
				bool *selectedMask = nullptr;
				int32 selectedMaskCount = 0;
		};

		// ============================================================
		// NkUIWidgets — namespace de tous les widgets
		// ============================================================

		/**
		 * @brief À ÉCRIRE
		 */
		struct NKUI_API NkUI {
				// ── Layout ────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param height À ÉCRIRE
				 */
				static void BeginRow(NkUIContext &ctx, NkUILayoutStack &ls, float32 height = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndRow(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param width À ÉCRIRE
				 */
				static void BeginColumn(NkUIContext &ctx, NkUILayoutStack &ls, float32 width = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndColumn(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param border À ÉCRIRE
				 */
				static void BeginGroup(NkUIContext &ctx, NkUILayoutStack &ls, const char *label = nullptr,
									   bool border = true) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndGroup(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param columns À ÉCRIRE
				 * @param cellH À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool BeginGrid(NkUIContext &ctx, NkUILayoutStack &ls, int32 columns, float32 cellH = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndGrid(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param scrollX À ÉCRIRE
				 * @param scrollY À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool BeginScrollRegion(NkUIContext &ctx, NkUILayoutStack &ls, const char *id, NkRect rect,
											  float32 *scrollX = nullptr, float32 *scrollY = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndScrollRegion(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param rect À ÉCRIRE
				 * @param vertical À ÉCRIRE
				 * @param ratio À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool BeginSplit(NkUIContext &ctx, NkUILayoutStack &ls, const char *id, NkRect rect,
									   bool vertical = true, float32 *ratio = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool BeginSplitPane2(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void EndSplit(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;

				// Contrainte du prochain item
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param w À ÉCRIRE
				 */
				static void SetNextWidth(NkUIContext &ctx, NkUILayoutStack &ls, float32 w) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param h À ÉCRIRE
				 */
				static void SetNextHeight(NkUIContext &ctx, NkUILayoutStack &ls, float32 h) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param p À ÉCRIRE
				 */
				static void SetNextWidthPct(NkUIContext &ctx, NkUILayoutStack &ls, float32 p) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void SetNextGrow(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param offset À ÉCRIRE
				 * @param spacing À ÉCRIRE
				 */
				static void SameLine(NkUIContext &ctx, NkUILayoutStack &ls, float32 offset = 0,
									 float32 spacing = -1.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void NewLine(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param px À ÉCRIRE
				 */
				static void Spacing(NkUIContext &ctx, NkUILayoutStack &ls, float32 px = -1.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 */
				static void Separator(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl) noexcept;

				// ── Texte / Labels ────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param text À ÉCRIRE
				 * @param col À ÉCRIRE
				 */
				static void Text(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								 const char *text, NkColor col = {0, 0, 0, 0}) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				static void TextSmall(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *text) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				static void TextColored(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										NkColor col, const char *text) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				static void TextWrapped(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *text) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 */
				static void LabelValue(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *label, const char *value) noexcept;

				// ── Boutons ───────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Button(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								   const char *label, NkVec2 size = {0, 0}) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool ButtonSmall(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param texId À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param tint À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool ButtonImage(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, uint32 texId,
										NkVec2 size, NkColor tint = NkColor::White) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool InvisibleButton(NkUIContext &ctx, NkUILayoutStack &ls, const char *id,
											NkVec2 size) noexcept;

				// ── Checkbox / Radio / Toggle ─────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Checkbox(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, bool &value) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param selected À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool RadioButton(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, int32 &selected, int32 value) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Toggle(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								   const char *label, bool &value) noexcept;

				// ── Sliders ───────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param vmin À ÉCRIRE
				 * @param vmax À ÉCRIRE
				 * @param fmt À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param valueOpts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool SliderFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, float32 &value, float32 vmin, float32 vmax,
										const char *fmt = "%.2f", float32 width = 0,
										const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param vmin À ÉCRIRE
				 * @param vmax À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param valueOpts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool SliderInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, int32 &value, int32 vmin, int32 vmax, float32 width = 0,
									  const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param values À ÉCRIRE
				 * @param vmin À ÉCRIRE
				 * @param vmax À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param valueOpts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool SliderFloat2(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										 const char *label, float32 *values, float32 vmin, float32 vmax,
										 float32 width = 0, const NkUISliderValueOptions *valueOpts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param speed À ÉCRIRE
				 * @param vmin À ÉCRIRE
				 * @param vmax À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool DragFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, float32 &value, float32 speed = 0.01f, float32 vmin = -1e9f,
									  float32 vmax = 1e9f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param speed À ÉCRIRE
				 * @param vmin À ÉCRIRE
				 * @param vmax À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool DragInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									const char *label, int32 &value, float32 speed = 1.f, int32 vmin = INT32_MIN,
									int32 vmax = INT32_MAX) noexcept;

				// ── Input texte ───────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param buf À ÉCRIRE
				 * @param bufSize À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @param opts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool InputText(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									  const char *label, char *buf, int32 bufSize, float32 width = 0,
									  const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param opts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool InputInt(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, int32 &value,
									 const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param value À ÉCRIRE
				 * @param fmt À ÉCRIRE
				 * @param opts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool InputFloat(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *label, float32 &value, const char *fmt = "%.3f",
									   const NkUITextInputOptions *opts = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param buf À ÉCRIRE
				 * @param bufSize À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param opts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool InputMultiline(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										   const char *label, char *buf, int32 bufSize, NkVec2 size = {0, 0},
										   const NkUITextInputOptions *opts = nullptr) noexcept;

				// ── Combo / List ──────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param selected À ÉCRIRE
				 * @param items À ÉCRIRE
				 * @param numItems À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool Combo(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
								  const char *label, int32 &selected, const char *const *items, int32 numItems,
								  float32 width = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param selected À ÉCRIRE
				 * @param items À ÉCRIRE
				 * @param numItems À ÉCRIRE
				 * @param visibleCount À ÉCRIRE
				 * @param opts À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool ListBox(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									const char *label, int32 &selected, const char *const *items, int32 numItems,
									int32 visibleCount = 6, const NkUIListBoxOptions *opts = nullptr) noexcept;

				// ── ProgressBar ───────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param fraction À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param overlay À ÉCRIRE
				 */
				static void ProgressBar(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, float32 fraction,
										NkVec2 size = {0, 0}, const char *overlay = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param fraction À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @param overlay À ÉCRIRE
				 */
				static void ProgressBarVertical(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl,
												float32 fraction, NkVec2 size = {0, 0},
												const char *overlay = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param fraction À ÉCRIRE
				 * @param diameter À ÉCRIRE
				 * @param overlay À ÉCRIRE
				 */
				static void ProgressBarCircular(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
												float32 fraction, float32 diameter = 0.f,
												const char *overlay = nullptr) noexcept;

				// ── ColorPicker ───────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @param size À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool ColorButton(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, NkColor &col, float32 size = 20.f) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param col À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool ColorPicker(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label, NkColor &col) noexcept;

				// ── Tree ──────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 * @param open À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool TreeNode(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									 const char *label, bool *open = nullptr) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void TreePop(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;

				// ── Table ─────────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param columns À ÉCRIRE
				 * @param width À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool BeginTable(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
									   const char *id, int32 columns, float32 width = 0) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param label À ÉCRIRE
				 */
				static void TableHeader(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl, NkUIFont &font,
										const char *label) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param striped À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static bool TableNextRow(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl,
										 bool striped = true) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 */
				static void TableNextCell(NkUIContext &ctx, NkUILayoutStack &ls) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param ls À ÉCRIRE
				 * @param dl À ÉCRIRE
				 */
				static void EndTable(NkUIContext &ctx, NkUILayoutStack &ls, NkUIDrawList &dl) noexcept;

				// ── Tooltip ───────────────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param font À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				static void Tooltip(NkUIContext &ctx, NkUIDrawList &dl, NkUIFont &font, const char *text) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param text À ÉCRIRE
				 */
				static void SetTooltip(NkUIContext &ctx, const char *text) noexcept;

				// ── Helpers de dessin ─────────────────────────────────────────────────────
				/**
				 * @brief À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param t À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param type À ÉCRIRE
				 * @param state À ÉCRIRE
				 */
				static void DrawWidgetBg(NkUIDrawList &dl, const NkUITheme &t, NkRect r, NkUIWidgetType type,
										 NkUIWidgetState state) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param dl À ÉCRIRE
				 * @param f À ÉCRIRE
				 * @param t À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param text À ÉCRIRE
				 * @param centered À ÉCRIRE
				 */
				static void DrawLabel(NkUIDrawList &dl, NkUIFont &f, const NkUITheme &t, NkRect r, const char *text,
									  bool centered = false) noexcept;
				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param id À ÉCRIRE
				 * @param r À ÉCRIRE
				 * @param enabled À ÉCRIRE
				 * @return À ÉCRIRE
				 */
				static NkUIWidgetState CalcState(NkUIContext &ctx, NkUIID id, NkRect r, bool enabled = true) noexcept;

				/**
				 * @brief À ÉCRIRE
				 * @param ctx À ÉCRIRE
				 * @param font À ÉCRIRE
				 */
				static void FlushPendingTooltip(NkUIContext &ctx, NkUIFont &font) noexcept;
		};

	} // namespace nkui
} // namespace nkentseu