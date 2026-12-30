// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKUI_NKUI_H__
#define __NKENTSEU_NKUI_NKUI_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Public NKUI umbrella API and module-level usage contract.
 * Main data: Top-level includes and integration notes.
 * Change this file when: You add/remove exposed NKUI subsystems or update public integration examples.
 */
/**
 * @file    NKUI.h
 * @brief   En-tête unique de NKUI : inclut tout le module (contexte, dessin, mise en page, polices, widgets,
 *          fenêtres, ancrage, menus, animations).
 * @author  TEUGUIA TADJUIDJE Rodolf Séderis
 * @defgroup NKUI NKUI : interface graphique en mode immédiat (dépréciée au profit de NKGui)
 * @note    Présentation, dépendances et défauts connus : Kernel/Runtime/NKUI/README.md. L'ancien commentaire, avec
 *          son exemple d'usage non compilé, est gardé dans Docs/exemples/Runtime/NKUI/a_compiler/NKUI.md.
 */

// ── Session 1 — Core ─────────────────────────────────────────────────────────
#include "NKUI/NkUIExport.h"
#include "NKUI/NkUIInput.h"
#include "NKUI/NkUITheme.h"
#include "NKUI/NkUIDrawList.h"
#include "NKUI/NkUIContext.h"
#include "NKUI/NkUIRenderer.h"

// ── Session 2 — Layout + Font + Widgets ──────────────────────────────────────
#include "NKUI/NkUILayout.h"
#include "NKUI/NkUIFont.h"
#include "NKUI/NkUIWidgets.h"

// ── Session 3 — Fenêtres + Docking ───────────────────────────────────────────
#include "NKUI/NkUIWindow.h"
#include "NKUI/NkUIDock.h"

// ── Session 4 — MenuBar, Animations, ColorPicker, SaveLayout, OpenGL ─────────
#include "NKUI/NkUIMenu.h"
#include "NKUI/NkUIAnimation.h"
#include "NKUI/NkUILayout2.h"

#endif // __NKENTSEU_NKUI_NKUI_H__
