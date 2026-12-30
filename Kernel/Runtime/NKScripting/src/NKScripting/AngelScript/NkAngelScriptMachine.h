// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
/**
 * @file NkAngelScriptMachine.h
 * @brief La machine AngelScript commune, son socle (string, min, max) et la profondeur de son contexte.
 * @ingroup NKScripting
 */
// =============================================================================
// NkAngelScriptMachine : la machine AngelScript (2.39.0) commune (02/12/2026).
//
// REPRISE de l'hôte AngelScript de Noge (Engine/Noge/src/Noge/ECS/Scripting/AngelScript/NkHoteAngelScript.cpp),
// pas une réécriture : le type `string` (notre NkString) et sa fabrique de constantes, min et max (l. 114-213,
// 1024-1049), les messages de compilation (l. 933), l'appel imbriqué dans le contexte actif (l. 1683-1738) sont
// REPRIS ici. Le socle (NkAsRegisterCore) est public : l'hôte de Noge le prendra ici quand il passera sur
// NKScripting (ETAT_scripts-communs-7.md, étape 2).
//
// Un script implémente la classe de base du moteur (une interface partagée, posée par SetNatives) et appelle
// les natives par leur espace de noms :
//
//     class Porte : Unkeny::Script {
//         void WhenEnteringZone(int64 other, bool selfIsZone) {
//             if (selfIsZone && Unkeny::NameIs(other, "Joueur")) {
//                 auto porte = Unkeny::FindByName("Porte");
//                 auto p = Unkeny::GetPosition(porte);
//                 Unkeny::Teleport(porte, Unkeny::Vec2(p.x, p.y + 2));
//                 Unkeny::Print("La porte s'ouvre");
//             }
//         }
//     }
//
// - Une native est VARIADIQUE (`Unkeny::Valeur Nom(const ?&in ...)`, AngelScript 2.37 et plus) : elle reçoit
//   ce que le script lui donne (bool, entiers, réels, string, Valeur ; le reste : rien), comme en Lua.
// - Elle rend une `Unkeny::Valeur` (x, y en double ; elle se convertit seule en double, float, int64, int, bool,
//   string). Une entité est un int64.
// - Une méthode est trouvée par son NOM ; elle reçoit au plus ce qu'elle déclare (le surplus est ignoré, le
//   manque vaut zéro, faux ou vide : la règle de Python) ; ses paramètres sont convertis à leur type.
// - Une native qui refuse lève une exception, que le script peut rattraper (try / catch).
// - Chaque Load construit un MODULE neuf : la classe rechargée sert les instances nouvelles, les anciennes
//   gardent leur code ; un rechargement cassé ne retire rien (la dernière bonne reste).
// - Une instance est une CASE à génération : une instance libérée ne se relit jamais (NK_CallResult_Missing).
// - Réentrance : une native qui rappelle la même machine passe par PushState (le script appelant reprend où il
//   était) ; la pile d'un contexte est bornée (kMaxStack) : une récursion sans fin lève « Stack overflow ».
// Appels GÉNÉRIQUES seulement (AS_MAX_PORTABILITY) : le même chemin partout. Un seul fil.
// Notre code : aucun std::, zéro avertissement. AngelScript reste tiers (Externals/Libs/NKAngelScript).
// =============================================================================
#pragma once

#include "NKScripting/NkScriptMachine.h"

class asIScriptEngine;

namespace nkentseu {
	namespace scripting {

		/**
		 * @fn NkCreateAngelScriptMachine
		 * @brief (02/12/2026) La machine AngelScript (NkCreateMachine(« as »)).
		 * @return Une machine neuve, jamais nulle, à rendre par NkDestroyMachine ; IsReady() est faux si AngelScript
		 *         n'a pas pu naître.
		 * @ingroup NKScripting
		 */
		NkScriptMachine *NkCreateAngelScriptMachine() noexcept;

		/**
		 * @fn NkAsRegisterCore
		 * @brief Le SOCLE commun d'un moteur AngelScript : le type valeur `string` (NkString), sa fabrique de
		 * constantes, `float min(float, float)` et `float max(float, float)`, dans l'espace global.
		 * @param engine Le moteur à équiper (avant toute compilation).
		 * @return Faux si AngelScript refuse une seule déclaration.
		 * @ingroup NKScripting
		 */
		bool NkAsRegisterCore(asIScriptEngine *engine) noexcept;

		/**
		 * @fn NkAsDepth
		 * @brief La profondeur du contexte de `machine` au repos : les états empilés par les appels imbriqués,
		 * plus un si une exécution est en cours. Au repos, après n'importe quel appel (même en erreur), elle vaut 0 :
		 * un banc la lit après une avalanche et après une réentrance.
		 * @param machine Une machine de NkCreateMachine(« as »).
		 * @return La profondeur ; -1 si `machine` est nulle, d'un autre langage, ou pas prête.
		 * @ingroup NKScripting
		 */
		int64 NkAsDepth(NkScriptMachine *machine) noexcept;

	} // namespace scripting
} // namespace nkentseu
