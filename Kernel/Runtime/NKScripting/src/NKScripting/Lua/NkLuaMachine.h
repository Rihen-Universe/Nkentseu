// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkLuaMachine : la machine Lua 5.5 commune (01/12/2026, scripts-communs).
//
// Deux étages :
//   - le BAS NIVEAU, DÉPLACÉ de l'hôte Lua de Noge (NkHoteLua.cpp, scripts-2, 25/11) pour que tous les moteurs
//     ouvrent et appellent Lua de la même façon : NkLuaOpen (les bibliothèques sûres : base, coroutine, math,
//     string, table, utf8 ; ni io ni os), NkLuaProtectedCall (lua_pcall, le message d'erreur copié) ;
//   - la MACHINE (NkScriptMachine) : un script déclare sa classe par `local Porte = unkeny.Script("Porte")`, écrit
//     ses méthodes `function Porte:WhenEnteringZone(other, selfIsZone) ... end` ; une instance est une table dont
//     la métatable est la classe (`self.compteur = 0` y garde l'état). Un vec2 est une table { x = , y = }, une
//     entité un entier.
// Lua calcule en double : un banc compare avec une tolérance.
// =============================================================================
#pragma once

#include "NKScripting/NkScriptMachine.h"

struct lua_State;

namespace nkentseu {
	namespace scripting {

		/// Un état Lua neuf avec les bibliothèques sûres (base, coroutine, math, string, table, utf8). nul : échec.
		lua_State *NkLuaOpen() noexcept;
		/// lua_pcall de `argCount` arguments, `countResults` résultats ; en échec, le message est copié dans `erreur`
		/// (tronqué à `taille`) et retiré de la pile.
		bool NkLuaProtectedCall(lua_State *L, int argCount, int countResults, char *error, uint32 size) noexcept;

		/// La machine (NkCreateMachine(« lua »)).
		NkScriptMachine *NkCreateLuaMachine() noexcept;

	} // namespace scripting
} // namespace nkentseu
