// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// =============================================================================
// Description :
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
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
/**
 * @file NkLuaMachine.h
 * @brief La machine Lua commune, et les fonctions de bas niveau dont les hôtes de Noge se servent.
 * @ingroup NKScripting
 */

#pragma once

#include "NKScripting/NkScriptMachine.h"

struct lua_State;

namespace nkentseu {
	namespace scripting {

		/**
		 * @fn NkLuaOpen
		 * @brief Ouvre un état Lua neuf avec les bibliothèques sûres (base, coroutine, math, string, table, utf8).
		 * @return L'état, à fermer par lua_close ; nul : échec.
		 * @ingroup NKScripting
		 */
		lua_State *NkLuaOpen() noexcept;
		/**
		 * @fn NkLuaProtectedCall
		 * @brief lua_pcall de `argCount` arguments, `countResults` résultats ; en échec, le message est copié dans
		 * `error` (tronqué à `size`) et retiré de la pile.
		 * @param L L'état Lua, la fonction et ses arguments déjà sur la pile.
		 * @param argCount Le nombre d'arguments empilés.
		 * @param countResults Le nombre de résultats attendus (LUA_MULTRET : tous).
		 * @param error Reçoit le message d'erreur (terminé par un zéro).
		 * @param size La place de `error`, en octets.
		 * @return Vrai : l'appel a réussi ; faux : une erreur, dont le message est dans `error`.
		 * @ingroup NKScripting
		 */
		bool NkLuaProtectedCall(lua_State *L, int argCount, int countResults, char *error, uint32 size) noexcept;

		/**
		 * @fn NkCreateLuaMachine
		 * @brief Crée la machine Lua (celle que rend NkCreateMachine(« lua »)).
		 * @return La machine, à rendre par NkDestroyMachine.
		 * @ingroup NKScripting
		 */
		NkScriptMachine *NkCreateLuaMachine() noexcept;

	} // namespace scripting
} // namespace nkentseu
