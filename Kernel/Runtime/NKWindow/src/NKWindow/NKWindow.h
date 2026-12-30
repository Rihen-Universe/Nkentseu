// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKWINDOW_UMBRELLA_H__
#define __NKENTSEU_NKWINDOW_UMBRELLA_H__

// =============================================================================
// NkWindow.h — Header principal NkWindow v2
// =============================================================================

/**
 * @file NKWindow.h
 * @brief En-tête principal de NKWindow : fenêtre, configuration, surface, contexte graphique, système global,
 * événements et boîtes de dialogue.
 * @ingroup NKWindow
 * @note NKRenderer n'est volontairement pas inclus ici, pour éviter la dépendance inverse NKWindow vers NKRenderer.
 */

#include "NKPlatform/NkPlatformDetect.h"

#include "Core/NkTypes.h"
#include "Core/NkWindowConfig.h"
#include "Core/NkSurface.h"
#include "Core/NkContext.h"
#include "Core/NkWESystem.h"
#include "Core/NkEvent.h"
#include "Core/NkWindow.h"

#include "NKEvent/NkGamepadSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkTouchEvent.h"
#include "NKEvent/NkGamepadEvent.h"
#include "NKEvent/NkDropEvent.h"
#include "NKEvent/NkEventSystem.h"
// NKRenderer is intentionally not included here to avoid reverse dependency
// NKWindow -> NKRenderer. Include NKRenderer headers explicitly where needed.

#include "Core/NkDialogs.h"
#include "Core/NkEntry.h"

#endif // __NKENTSEU_NKWINDOW_UMBRELLA_H__
