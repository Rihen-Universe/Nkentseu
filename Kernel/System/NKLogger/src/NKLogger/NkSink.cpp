// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkSink.cpp
// =============================================================================
// Description :
//   Implémentation des méthodes communes de NkISink (niveau, activation, nom).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#include "pch.h"
#include "NKLogger/NkSink.h"

namespace nkentseu {

	NkISink::~NkISink() {
	}

	void NkISink::SetLevel(NkLogLevel level) {
		mLevel = level;
	}

	NkLogLevel NkISink::GetLevel() const {
		return mLevel;
	}

	bool NkISink::ShouldLog(NkLogLevel level) const {
		return mEnabled && (static_cast<int>(level) >= static_cast<int>(mLevel));
	}

	void NkISink::SetEnabled(bool enabled) {
		mEnabled = enabled;
	}

	bool NkISink::IsEnabled() const {
		return mEnabled;
	}

	NkString NkISink::GetName() const {
		return mName;
	}

	void NkISink::SetName(const NkString &name) {
		mName = name;
	}

} // namespace nkentseu
