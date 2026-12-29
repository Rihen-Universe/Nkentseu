// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkStream.cpp
// =============================================================================
// Description :
//   Version du module : le seul symbole global de la bibliothèque.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "pch.h"
#include "NKStream/NkStream.h"

// Avant le 18/12/2026 : « namespace nkentseu {} » seul (les flux sont dans les en-têtes).
namespace nkentseu {

	// (18/12/2026) Ancre de traduction, comme NkConverseVersion : le module n'avait AUCUN symbole global
	// (quatre .cpp vides), et le ranlib du Mac Intel le disait à chaque construction (« the table of contents is
	// empty », l'avertissement sans texte du run 50337035261). Un avertissement qu'on apprend à ignorer finit par en
	// cacher un vrai.
	const char *NkStreamVersion() {
		return "NKStream 1.0";
	}

} // namespace nkentseu
