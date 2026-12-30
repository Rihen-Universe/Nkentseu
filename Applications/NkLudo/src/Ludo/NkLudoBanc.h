/**
 * @file NkLudoBanc.h
 * @brief le banc des regles et de la geometrie
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKLUDO_NKLUDOBANC_H__
#define __NKENTSEU_NKLUDO_NKLUDOBANC_H__

#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace jeux {
		namespace ludo {

			/// Rend 0 si tous les cas passent, 1 sinon.
			int32 NkLudoLancerBanc();

		} // namespace ludo
	} // namespace jeux
} // namespace nkentseu

#endif // __NKENTSEU_NKLUDO_NKLUDOBANC_H__
