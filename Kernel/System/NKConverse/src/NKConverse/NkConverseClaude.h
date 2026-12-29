#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECLAUDE_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECLAUDE_H__
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseClaude.h
// @Brief   LE DORSAL CLAUDE -- le CLI de Claude Code, lance comme un processus.
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// =============================================================================
//  CE FICHIER NE REECRIT RIEN. IL COLLE TROIS PIECES QUI EXISTENT DEJA.
// =============================================================================
//  1. LE LANCEUR : `NkConverseBackendProcess` (NkConverse.h). Il ecrit
//     l'invite dans `{invite}`, EFFACE `{sortie}` avant (sans quoi un fichier
//     laisse par le lancement precedent ferait passer un echec pour une
//     reussite), lance la ligne, attend, relit. Ce dorsal-ci le COMPOSE ; il
//     n'ecrit pas un second CreateProcess.
//  2. LE MECANISME DE COMPTES : invente et VERIFIE par NKCode
//     (`Applications/NKCode/src/NKCode/Shell/NkAiAccounts.h`, 374 lignes,
//     « verifie sur le binaire natif du CLI, pas suppose »). Son principe tient
//     en deux lignes : l'authentification vit dans `<config>/.credentials.json`,
//     et `CLAUDE_CONFIG_DIR` deplace CE dossier.
//  3. LA RESOLUTION DE L'EXECUTABLE : les pieges Windows du paquet npm, payes
//     et documentes par NKCode (shim .cmd non lancable par CreateProcessW,
//     script-garde de 500 octets qui ouvre une boite modale bloquante).
//
//  ⚠️ POURQUOI ON NE FAIT PAS `#include "NKCode/Shell/NkAiAccounts.h"` : ce
//     fichier vit dans une APPLICATION et inclut `NkOpenWs.h` et `NkShell.h`.
//     Une application n'est pas une bibliotheque ; NKCraft ne peut pas
//     dependre de NKCode. On reprend donc le MECANISME, pas le fichier -- et on
//     lit LE MEME DOSSIER SUR LE DISQUE, `~/.nkcode/accounts`, pour que les
//     comptes connectes dans NKCode soient ceux d'ici.
//
//  ⚠️ ET CE N'EST PAS UNE SECONDE LISTE QUI POURRAIT DIVERGER. NkAiAccounts.h
//     ecrit lui-meme sa regle : « La liste est donc DERIVEE du disque ». Deux
//     lecteurs d'une meme verite de disque ne divergent pas ; deux REGISTRES
//     tenus separement, si. Ce fichier ne CREE aucun compte et n'en inscrit
//     aucun : il ne fait que LIRE ceux que NKCode a crees. La creation, la
//     jonction de memoire partagee et la commande de connexion restent chez
//     leur proprietaire.
//
// =============================================================================
//  ⚠️⚠️ CE QUE CE FICHIER NE FAIT JAMAIS, ET C'EST LA CONDITION DU LOT
// =============================================================================
//  IL NE TOUCHE AUCUNE CLE, AUCUN IDENTIFIANT, AUCUN JETON.
//    - Il ne LIT jamais `.credentials.json` : il teste seulement s'il EXISTE.
//      Sa presence dit « ce compte est authentifie », et c'est tout ce dont on
//      a besoin. Son contenu ne nous regarde pas.
//    - Il ne passe JAMAIS de secret en argument de ligne de commande. Une cle
//      en argument serait visible dans la table des processus de la machine --
//      c'est la raison pour laquelle cette route a ete ecartee explicitement.
//    - Il ne pose qu'une seule variable d'environnement, `CLAUDE_CONFIG_DIR`,
//      et sa valeur est un CHEMIN DE DOSSIER. C'est le CLI qui detient les
//      identifiants de Rodolf ; nous ne faisons que le lancer au bon endroit.
//  Si une evolution de ce fichier amene a lire, stocker, copier ou passer une
//  cle, c'est que le chemin est faux : il faut s'arreter et le dire.
//
// =============================================================================
//  ⚠️ CLAUDE EST UN SERVICE DISTANT, ET L'INTERFACE DOIT LE DIRE
// =============================================================================
//  Le dorsal local annonce « rien ne quitte cette machine ». Celui-ci fait
//  l'inverse, et l'utilisateur doit pouvoir le choisir EN LE SACHANT, a chaque
//  usage -- pas l'apprendre apres. `NkClaudeWarning()` porte la phrase ;
//  `LastPrompt().Length()` porte le CHIFFRE de ce qui est reellement parti.
//  Un avertissement general se survole ; « 2 431 octets sont partis » se lit.
//
// =============================================================================
//  ⚠️ LES DRAPEAUX DU CLI, ET POURQUOI CHACUN EST LA
// =============================================================================
//  `claude -p` lance par defaut un AGENT : il decouvre le `CLAUDE.md` du
//  repertoire courant, charge competences, greffons, crochets et serveurs MCP,
//  et dispose d'outils qui peuvent ECRIRE SUR LE DISQUE. Rien de tout cela
//  n'est voulu ici : on veut une COMPLETION -- une invite, une ligne.
//    --safe-mode                ni CLAUDE.md, ni competence, ni greffon, ni
//                               crochet, ni MCP. Sans lui, l'outil repondrait
//                               en fonction du projet ouvert a cote.
//    --tools ""                 AUCUN outil. C'est la garde qui empeche une
//                               reponse de devenir une action sur le disque.
//    --strict-mcp-config        aucun serveur MCP, meme configure ailleurs.
//    --no-session-persistence   ne laisse pas de session derriere lui.
//    --output-format text       la reponse brute, pas du JSON a reanalyser.
//  ⚠️ `--model` EST UN REGLAGE, JAMAIS UNE CONSTANTE -- meme regle que
//     `NkConverseBackendOllama` : un nom grave ici ferait un dorsal-a-un-modele
//     qu'il faudrait recompiler pour en essayer un autre.
//
//  ⚠️ POURQUOI UN SCRIPT ET PAS UNE LIGNE DE COMMANDE. `NkConverseBackend-
//     Process::Launch` appelle `CreateProcessW` SANS bloc d'environnement :
//     il n'y a aucun endroit ou poser `CLAUDE_CONFIG_DIR`. Et `set` est une
//     commande interne de cmd, pas un executable -- une ligne
//     `set "X=Y" && exe` ne lancerait donc RIEN. NKCode a paye exactement ce
//     defaut (« [processus termine] » instantane) et sa reponse etait un petit
//     script : on la reprend. Avantage supplementaire, plus aucune imbrication
//     de guillemets a faire survivre a cmd.exe.
//     ⚠️ La forme `cmd.exe /C ""script" "invite" "sortie""` est VERIFIEE a
//        travers CreateProcessW, avec des espaces dans les trois chemins --
//        pas supposee d'apres la documentation de cmd.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseClaude.h
 * @brief Le dorsal Claude par le CLI officiel Claude Code : exécutable, comptes, diagnostic et avertissement.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverse.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkPath.h"

#include <cstdio>
#include <cstdlib>

namespace nkentseu::converse {

	// ═══════════════════════════════════════════════════════════════════════
	//  L'EXECUTABLE DU CLI
	// ═══════════════════════════════════════════════════════════════════════
	//  ⚠️ UN FICHIER .exe QUI EXISTE N'EST PAS FORCEMENT UN EXECUTABLE. Le
	//     paquet npm livre a `bin\claude.exe` un SCRIPT-GARDE de ~500 octets
	//     quand le postinstall n'a pas tourne. Le donner a CreateProcessW ouvre
	//     une boite MODALE Windows « Application 16 bits non prise en charge »,
	//     bloquante. On exige donc la signature PE « MZ ». Piege releve et paye
	//     par NKCode ; on ne le repaye pas.
	/**
	 * @fn NkClaudeNativeExe
	 * @brief Dit si un fichier est un vrai exécutable Windows (signature « MZ »), et pas le petit script de garde de
	 *        npm.
	 * @param path le chemin du fichier à tester.
	 * @return true si le fichier existe et commence par « MZ ».
	 * @note Donner le script de garde à CreateProcessW ouvre une boîte modale bloquante « Application 16 bits ».
	 */
	inline bool NkClaudeNativeExe(const NkString &path) {
		if (path.Length() == 0 || !nkentseu::NkFile::Exists(path.Data()))
			return false;
		std::FILE *f = std::fopen(path.Data(), "rb");
		if (!f)
			return false;
		char sig[2] = {0, 0};
		const nkentseu::usize n = std::fread(sig, 1, 2, f);
		std::fclose(f);
		return n == 2 && sig[0] == 'M' && sig[1] == 'Z';
	}

	/**
	 * @fn NkClaudeExe
	 * @brief Le chemin de l'exécutable natif du CLI Claude, cherché une seule fois.
	 * NK_CLAUDE_EXE passe en premier ; sinon les emplacements habituels de npm.
	 * @return le chemin, ou une chaîne vide quand le CLI est absent (un refus nommé, pas une panne).
	 */
	inline const NkString &NkClaudeExe() {
		static NkString sPath;
		static bool sResolved = false;
		if (sResolved)
			return sPath;
		sResolved = true;
		// Un REGLAGE d'abord : une installation hors des chemins npm usuels se
		// declare, elle ne se devine pas.
		if (const char *e = std::getenv("NK_CLAUDE_EXE"))
			if (*e && NkClaudeNativeExe(NkString(e))) {
				sPath = NkString(e);
				return sPath;
			}
#if defined(_WIN32)
		// ⚠️ Le shim npm « claude.cmd » n'est PAS lancable par CreateProcessW :
		//    CreateProcess n'essaie que l'extension .exe implicite, jamais .cmd
		//    ni PATHEXT. On vise le VRAI binaire natif. Deux emplacements : le
		//    second (la dependance optionnelle par plateforme) est le plus
		//    fiable -- le premier n'est renseigne que si le postinstall a
		//    reussi sa copie finale.
		static const char *const kRel[] = {
			"\\npm\\node_modules\\@anthropic-ai\\claude-code\\bin\\claude.exe",
			"\\npm\\node_modules\\@anthropic-ai\\claude-code\\node_modules\\@anthropic-ai"
			"\\claude-code-win32-x64\\claude.exe",
			"\\npm\\node_modules\\@anthropic-ai\\claude-code\\node_modules\\@anthropic-ai"
			"\\claude-code-win32-arm64\\claude.exe",
		};
		if (const char *appData = std::getenv("APPDATA"))
			if (*appData)
				for (nkentseu::usize i = 0; i < sizeof(kRel) / sizeof(kRel[0]); ++i) {
					NkString c(appData);
					c.Append(kRel[i]);
					if (NkClaudeNativeExe(c)) {
						sPath = c;
						return sPath;
					}
				}
		// Aucun binaire natif VALIDE : on rend une chaine VIDE. Rendre « claude »
		// ferait retomber CreateProcessW sur le script-garde, c'est-a-dire sur la
		// boite modale bloquante. Un refus nomme vaut mieux qu'un lancement qui
		// bloque la fenetre de Rodolf.
		return sPath;
#else
		// Unix : pas de piege d'extension, le shim est executable.
		sPath = NkString("claude");
		return sPath;
#endif
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LES COMPTES -- ON LES LIT, ON N'EN CREE AUCUN
	// ═══════════════════════════════════════════════════════════════════════
	//  Le MEME dossier que NKCode : `~/.nkcode/accounts/<nom>/`. Un compte
	//  connecte dans NKCode est utilisable ici sans rien refaire.

	/**
	 * @fn NkClaudeAccountsRoot
	 * @brief Le dossier qui contient un sous-dossier par compte Claude : ~/.nkcode/accounts.
	 * @return le chemin du dossier (il peut ne pas exister).
	 */
	inline NkString NkClaudeAccountsRoot() {
		return (nkentseu::NkDirectory::GetHomeDirectory() / ".nkcode" / "accounts").ToString();
	}

	/**
	 * @fn NkClaudeAccountDir
	 * @brief Le dossier de configuration d'un compte nommé.
	 * @param name le nom du compte ; vide pour le compte par défaut du CLI.
	 * @return le dossier du compte, ou une chaîne vide pour le dossier par défaut du CLI (~/.claude).
	 */
	inline NkString NkClaudeAccountDir(const NkString &name) {
		if (name.Length() == 0)
			return NkString(); // vide = le dossier par defaut du CLI (~/.claude)
		return (nkentseu::NkPath(NkClaudeAccountsRoot().Data()) / name.Data()).ToString();
	}

	/**
	 * @fn NkClaudeConnectedAccount
	 * @brief Dit si un compte est authentifié, par la seule présence de son fichier .credentials.json.
	 * @param name le nom du compte ; vide pour le compte par défaut (~/.claude).
	 * @return true si le fichier existe.
	 * @note Le fichier n'est jamais lu : son contenu ne nous regarde pas.
	 */
	inline bool NkClaudeConnectedAccount(const NkString &name) {
		const NkString d = NkClaudeAccountDir(name);
		nkentseu::NkPath base =
			d.Length() == 0 ? (nkentseu::NkDirectory::GetHomeDirectory() / ".claude") : nkentseu::NkPath(d.Data());
		return nkentseu::NkFile::Exists((base / ".credentials.json").ToString().Data());
	}

	/**
	 * @fn NkClaudeAccounts
	 * @brief Les comptes nommés qui sont connectés, trouvés sur le disque.
	 * @return les noms des comptes connectés ; le compte par défaut (nom vide) n'y figure pas, il se teste à part.
	 */
	inline nkentseu::NkVector<NkString> NkClaudeAccounts() {
		nkentseu::NkVector<NkString> out;
		const NkString root = NkClaudeAccountsRoot();
		if (!nkentseu::NkDirectory::Exists(root.Data()))
			return out;
		const nkentseu::NkVector<nkentseu::NkDirectoryEntry> e = nkentseu::NkDirectory::GetEntries(root.Data());
		for (nkentseu::usize i = 0; i < e.Size(); ++i) {
			if (!e[i].IsDirectory || e[i].Name == "_shared" || e[i].Name == "." || e[i].Name == "..")
				continue;
			if (NkClaudeConnectedAccount(e[i].Name))
				out.PushBack(e[i].Name);
		}
		return out;
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE ZERO, ET IL DIT LEQUEL
	// ═══════════════════════════════════════════════════════════════════════
	//  ⚠️ TROIS ETATS QUI SE REPARENT A TROIS ENDROITS DIFFERENTS. Les
	//     confondre sous « Claude indisponible » enverrait chercher un defaut
	//     de reseau quand il manque une connexion, et inversement.
	//  ⚠️ ET LE CONSEIL PASSE DEVANT LE DETAIL. Ces motifs s'affichent dans une
	//     ligne d'etat qui TRONQUE. Un motif qui commence par le diagnostic
	//     perd, a la coupure, la seule partie utile : le geste qui repare.
	//     Chaque phrase ci-dessous commence donc par l'imperatif.
	/**
	 * @enum NkClaudeState
	 * @brief Pourquoi Claude répond ou non : prêt, CLI absent, ou personne n'est connecté.
	 * Trois états qui se réparent à trois endroits différents ; ne pas les confondre sous « indisponible ».
	 * @ingroup ConverseModule
	 */
	enum class NkClaudeState : nkentseu::uint8 {
		NK_ClaudeState_Ready = 0,	 ///< binaire natif present ET un compte authentifie
		NK_ClaudeState_No_Cli,		 ///< le paquet npm n'est pas installe (ou pas jusqu'au bout)
		NK_ClaudeState_Not_Connected ///< le CLI est la, personne ne s'est authentifie
	};

	/**
	 * @fn NkClaudeDiagnostic
	 * @brief Dit si Claude peut répondre et, sinon, le geste qui répare.
	 * @param account le compte à tester ; vide pour le compte par défaut.
	 * @param whatToDo reçoit la phrase à afficher, qui commence par le geste (installer, se connecter).
	 * @return l'état trouvé.
	 */
	inline NkClaudeState NkClaudeDiagnostic(const NkString &account, NkString &whatToDo) {
		if (NkClaudeExe().Length() == 0) {
			whatToDo = NkString("Installez Claude Code, puis relancez : "
								"npm install -g @anthropic-ai/claude-code "
								"(le CLI n'est pas sur cette machine, ou son binaire natif manque)");
			return NkClaudeState::NK_ClaudeState_No_Cli;
		}
		if (!NkClaudeConnectedAccount(account)) {
			whatToDo = NkString("Connectez-vous : lancez « claude auth login » dans un terminal "
								"(ou ouvrez Comptes dans NKCode). Aucun compte authentifie");
			if (account.Length() > 0) {
				whatToDo.Append(" pour « ");
				whatToDo.Append(account);
				whatToDo.Append(" »");
			}
			return NkClaudeState::NK_ClaudeState_Not_Connected;
		}
		whatToDo = NkString("");
		return NkClaudeState::NK_ClaudeState_Ready;
	}

	/**
	 * @fn NkClaudeWarning
	 * @brief La phrase d'avertissement que le panneau affiche : l'invite quitte la machine et part chez Anthropic.
	 * @return une chaîne constante.
	 * @note Elle vit ici pour que toutes les applications disent la même chose.
	 */
	inline const char *NkClaudeWarning() {
		// (27/12/2026, aucune marque tierce dans nos interfaces) avant : « ... et part chez Anthropic. »
		return "SERVICE DISTANT : l'invite QUITTE cette machine et part chez le service en ligne.";
	}

	// ═══════════════════════════════════════════════════════════════════════
	//  LE DORSAL
	// ═══════════════════════════════════════════════════════════════════════
	//  Meme forme que `NkConverseBackendOllama`, volontairement : un second
	//  patron pour la meme chose serait une divergence gratuite.
	/**
	 * @class NkConverseBackendClaude
	 * @brief Dorsal Claude : il passe l'invite au CLI officiel Claude Code, lancé comme processus externe.
	 * Même forme que le dorsal Ollama. Le compte, le modèle et l'effort sont des réglages.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendClaude final : public NkIConverseBackend {
		public:
			/**
			 * @brief Le compte. Vide : le dossier de configuration par défaut du CLI. UN RÉGLAGE, par application ou
			 *        par espace de travail.
			 */
			NkString account;
			/** @brief Le modèle. UN RÉGLAGE, jamais une constante (voir l'en-tête). */
			NkString model = NkString("sonnet");
			NkString name = NkString("claude");
			/**
			 * @brief L'effort du panneau, passé au CLI par « --effort <niveau> » (low, medium, high, xhigh, max).
			 *        Vide : non écrit, le CLI garde son défaut.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendClaude.md.
			 */
			NkString effort;
			/**
			 * @brief Les trois fichiers de travail ; l'appelant les pose dans logs/ pour ne pas salir le dossier du
			 *        projet.
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendClaude.md.
			 */
			NkString promptPath = NkString("logs/nkclaude_invite.txt");
			NkString outputPath = NkString("logs/nkclaude_reponse.txt");
			NkString scriptPath = NkString("logs/nkclaude_lance.cmd");
			/**
			 * @brief Publiés pour que l'appelant puisse les IMPRIMER : un temps de réponse sans sa condition ne vaut
			 *        rien.
			 */
			nkentseu::int32 lastCode = -1;

			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				out.success = false;
				out.text = NkString("");
				out.error = NkString("");
				mLastPrompt = NkString("");
				lastCode = -1;

				// ── (21/09, Q8) LA PORTE DE SONDE : INTERCEPTER AVANT L'ENVOI ──────
				// Un appel Claude est FACTURE sur l'abonnement de Rodolf. Pour prouver
				// qu'une demande part bien au modele et a l'Effort choisis, sans rien
				// depenser : `NK_CONVERSE_INTERCEPTE=<dossier>` ecrit le LANCEUR REEL
				// (le meme WriteScript, donc la vraie ligne `--model ... --effort ...`)
				// et l'INVITE COMPLETE (le meme assemblage que l'envoi), puis REFUSE en
				// le disant. Aucun processus n'est lance, aucun octet ne sort.
				if (const char *ic = std::getenv("NK_CONVERSE_INTERCEPTE")) {
					if (*ic) {
						NkString sp = scriptPath;
						scriptPath = NkString(ic);
						scriptPath.Append("/claude_lanceur_intercepte.cmd");
						const bool okS = WriteScript();
						scriptPath = sp;
						NkString full;
						NkConverseBackendProcess::WriteRequest(req, full);
						NkString ip = NkString(ic);
						ip.Append("/claude_requete_interceptee.txt");
						const bool okI = nkentseu::NkFile::WriteAllText(ip.Data(), full.Data());
						mLastPrompt = full;
						out.error = NkString("REFUS : INTERCEPTE avant l'envoi (NK_CONVERSE_INTERCEPTE) -- modele ");
						out.error.Append(model);
						out.error.Append(", effort ");
						out.error.Append(effort.Length() ? effort : NkString("(defaut)"));
						out.error.Append(okS && okI ? " ; lanceur et requete ecrits" : " ; ECRITURE ECHOUEE");
						return false;
					}
				}

				// (1) et (2) LE CLI, ET LE COMPTE. Avant d'ecrire quoi que ce soit :
				//     ecrire l'invite puis echouer laisserait un fichier qui ferait
				//     croire qu'un appel a eu lieu.
				NkString whatToDo;
				const NkClaudeState state = NkClaudeDiagnostic(account, whatToDo);
				if (state != NkClaudeState::NK_ClaudeState_Ready) {
					out.error = NkString("REFUS : ");
					out.error.Append(whatToDo);
					return false;
				}

				if (!WriteScript()) {
					out.error = NkString("REFUS : impossible d'ecrire le lanceur dans ");
					out.error.Append(scriptPath);
					return false;
				}

				// LE LANCEUR EXISTANT FAIT LE RESTE : il ecrit l'invite par la MEME
				// fonction d'assemblage que les autres dorsaux, efface la sortie
				// AVANT, lance, attend, relit. On ne reecrit pas ces gardes.
				mProc.name = name;
				mProc.promptPath = promptPath;
				mProc.outputPath = outputPath;
				mProc.commandTemplate = Template();
				const bool ok = mProc.Complete(req, out);
				lastCode = mProc.lastCode;
				// ⚠️ LES OCTETS REELLEMENT ENVOYES, repris du lanceur et non
				//    reconstruits : deux assemblages de la meme regle avaient deja
				//    diverge de 639 octets le 20/09, et le fichier ne prouvait plus
				//    rien.
				mLastPrompt = mProc.LastPrompt();
				if (!ok && out.error.Length() == 0)
					out.error = NkString("REFUS : le CLI n'a rien rendu");
				return ok;
			}

			/**
			 * @brief Disponible veut dire prêt à répondre : le CLI est là et un compte est connecté, pas seulement
			 *        « le fichier existe ».
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendClaude.md.
			 */
			bool IsAvailable() const override {
				NkString ignored;
				return NkClaudeDiagnostic(account, ignored) == NkClaudeState::NK_ClaudeState_Ready;
			}

			const char *Name() const override {
				return name.Data() ? name.Data() : "claude";
			}

		private:
			NkConverseBackendProcess mProc; ///< LE LANCEUR, deja ecrit et deja garde

			NkString Template() const {
				NkString g;
#if defined(_WIN32)
				// Forme VERIFIEE a travers CreateProcessW, espaces compris.
				g = NkString("cmd.exe /C \"\"");
				g.Append(scriptPath);
				g.Append("\" \"{invite}\" \"{sortie}\"\"");
#else
				g = NkString("/bin/sh \"");
				g.Append(scriptPath);
				g.Append("\" \"{invite}\" \"{sortie}\"");
#endif
				return g;
			}

			/**
			 * @brief Réécrit le script de lancement à chaque appel, pour qu'il corresponde toujours aux réglages
			 *        courants (compte, modèle, effort).
			 * @note Explication longue : Docs/reference/fr/NKConverse/NkConverseBackendClaude.md.
			 */
			bool WriteScript() const {
				const NkString dir = NkClaudeAccountDir(account);
				NkString s;
#if defined(_WIN32)
				s = NkString("@echo off\r\n");
				if (dir.Length() > 0) {
					s.Append("set \"CLAUDE_CONFIG_DIR=");
					s.Append(dir);
					s.Append("\"\r\n");
				}
				s.Append("\"");
				s.Append(NkClaudeExe());
				s.Append("\" -p --model \"");
				s.Append(model);
				if (effort.Length() > 0) {
					s.Append("\" --effort \"");
					s.Append(effort);
				}
				s.Append("\" --safe-mode --tools \"\" --strict-mcp-config"
						 " --no-session-persistence --output-format text"
						 " < \"%~1\" > \"%~2\"\r\n");
#else
				s = NkString("#!/bin/sh\n");
				if (dir.Length() > 0) {
					s.Append("CLAUDE_CONFIG_DIR=\"");
					s.Append(dir);
					s.Append("\"\nexport CLAUDE_CONFIG_DIR\n");
				}
				s.Append("\"");
				s.Append(NkClaudeExe());
				s.Append("\" -p --model \"");
				s.Append(model);
				if (effort.Length() > 0) {
					s.Append("\" --effort \"");
					s.Append(effort);
				}
				s.Append("\" --safe-mode --tools \"\" --strict-mcp-config"
						 " --no-session-persistence --output-format text"
						 " < \"$1\" > \"$2\"\n");
#endif
				return nkentseu::NkFile::WriteAllText(nkentseu::NkPath(scriptPath.Data()), s);
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECLAUDE_H__
