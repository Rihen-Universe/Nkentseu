// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUI_H__
#define __NKENTSEU_NKGUI_NKGUI_H__
// -----------------------------------------------------------------------------
// @File    NKGui.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NKGui.h
 * @brief L'en-tête unique du mode immédiat : types, entrées, liste de dessin, police, contexte, introspection et
 * widgets (les en-têtes du format `.nkgui`, dans Doc/, s'incluent à part).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui.md
 * @ingroup NKGui
 */

#include "NKPlatform/NkX11Clean.h"

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"
#include "NKGui/Core/NkGuiInput.h"
#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiFont.h"
#include "NKGui/Core/NkGuiContext.h"
#include "NKGui/Core/NkGuiIntrospect.h" // introspection : lire ce qui a ete dessine
#include "NKGui/Widgets/NkGuiWidgets.h"

#endif // __NKENTSEU_NKGUI_NKGUI_H__
