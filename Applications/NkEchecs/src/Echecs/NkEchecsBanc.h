/**
 * @file NkEchecsBanc.h
 * @brief le banc des regles (verdict par code de sortie)
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKECHECS_NKECHECSBANC_H__
#define __NKENTSEU_NKECHECS_NKECHECSBANC_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace jeux {
		namespace echecs {

			/// Rend 0 si tous les cas passent, 1 sinon.
			int32 NkEchecsLancerBanc();

		} // namespace echecs
	} // namespace jeux
} // namespace nkentseu

#endif // __NKENTSEU_NKECHECS_NKECHECSBANC_H__
