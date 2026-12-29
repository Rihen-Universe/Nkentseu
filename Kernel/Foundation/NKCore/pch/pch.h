/**
 * @file pch.h
 * @brief En-tête précompilé pour la compilation.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_CORE_PCH_H__
#define __NKENTSEU_CORE_PCH_H__

// PCH NKCore : les types du noyau seulement. (29/12/2026) <cstddef>, <cstdint>, <cstdlib> et <cstring> retirés :
// jamais la bibliothèque standard ; un .cpp qui appelle le système inclut lui-même ce qu'il appelle.
#include "NKCore/NkTypes.h"

#endif // __NKENTSEU_CORE_PCH_H__
