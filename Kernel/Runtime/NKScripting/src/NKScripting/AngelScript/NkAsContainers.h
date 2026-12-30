/**
 * @file NkAsContainers.h
 * @brief Le tableau d'AngelScript (array<T>, T[]) et les méthodes de texte de `string`, écrits sur NkVector et
 *        NkString.
 * @details NkAsContainers : le TABLEAU d'AngelScript (array<T>, et la syntaxe T[]) et les MÉTHODES DE TEXTE de `string`
 *          (s[i], substr, find, findFirst, findLast, isEmpty, opCmp), écrits sur NOS conteneurs (NkVector, NkString), jamais
 *          par les modules d'extension d'AngelScript (scriptarray, scriptstdstring : std::vector, std::string).
 *          (06/12/2026 ; décidé pour qu'UKBlob se joue en AngelScript comme en C#.)
 *
 *          Mêmes noms et même sens que les modules d'extension d'AngelScript, pour qu'un script écrit ailleurs se lise ici :
 *            array<T> : length, resize, isEmpty, insertLast, insertAt, removeLast, removeAt, opIndex, opAssign, la liste
 *                       d'initialisation { a, b, c }, les fabriques array<T>(n) et array<T>(n, valeur).
 *            string   : opIndex (un octet, uint8, en lecture et en écriture), substr(début, nombre = -1), find et findFirst
 *                       (premier, -1 si absent), findLast, isEmpty, opCmp (<, >, <=, >=).
 *          Un index hors du tableau ou du texte lève l'exception de script « Index out of range » (jamais une lecture hors
 *          mémoire). Le banc : les sondes AngelScript d'UKBlob.
 * @ingroup NKScripting
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

class asIScriptEngine;

namespace nkentseu {
	namespace scripting {
		/**
		 * @fn NkAsRegisterContainers
		 * @brief Enregistre array<T> (et T[]) et les méthodes de texte. `string` (NkString) doit DÉJÀ être enregistré
		 * (NkAsRegisterCore). Faux : un enregistrement refusé (la configuration du moteur est alors invalide).
		 * @param engine Le moteur AngelScript à équiper.
		 * @return Vrai : tout est enregistré ; faux : un enregistrement refusé.
		 * @ingroup NKScripting
		 */
		bool NkAsRegisterContainers(asIScriptEngine *engine) noexcept;
	} // namespace scripting
} // namespace nkentseu
