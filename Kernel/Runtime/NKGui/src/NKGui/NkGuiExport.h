// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUIEXPORT_H__
#define __NKENTSEU_NKGUI_NKGUIEXPORT_H__

/**
 * @file NkGuiExport.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Un alias de NkGuiApi.h (export et import de NKGui).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 */

#include "NKGui/NkGuiApi.h"

// X11 (`X11/X.h`) fait `#define None 0L`, et NKGui emploie `None` comme énumérateur : X.h est inclus ICI, puis
// `None` effacé, pour que l'ordre des #include ne compte plus. Pourquoi ici : nkgui.md, « Le piège de X11 ».
#if defined(__linux__) && !defined(__ANDROID__) && defined(__has_include)
#if __has_include(<X11/X.h>)
#include <X11/X.h>
#endif
#endif
#if defined(None)
#undef None
#endif

#endif // __NKENTSEU_NKGUI_NKGUIEXPORT_H__
