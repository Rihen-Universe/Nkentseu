/**
 * @file pch.h
 * @brief En-tête précompilé du module.
 * @details En-tête précompilé pour la compilation
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONTAINERS_PCH_H__
#define __NKENTSEU_NKCONTAINERS_PCH_H__

// Ajoutez ici les en-têtes rarement modifiés (du noyau seulement : jamais la bibliothèque standard).
// Avant le 2026-12-29, dix en-têtes standard (cstdint à cassert) étaient imposés à chaque fichier du module
// et cachaient ses dépendances à la bibliothèque standard ; comme NKCore et NKMemory, il ne reste que NkTypes.
#include "NKCore/NkTypes.h"

#endif // __NKENTSEU_NKCONTAINERS_PCH_H__
