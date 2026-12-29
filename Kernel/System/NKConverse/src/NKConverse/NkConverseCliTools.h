#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkConverseCliTools.h — LE PONT VERS LES OUTILS OFFICIELS EN LIGNE DE COMMANDE DES FOURNISSEURS (11/12/2026).
//
//
// Rodolf (11/12) : NKAgency et NKCode peuvent se servir de Claude Code, Codex, Gemini CLI, Grok… quand l'utilisateur y
// est DÉJÀ connecté, mais SEULEMENT après un geste explicite de sa part. Un outil tiers observé le 11/12 fait de
// travers ce qu'on fait ici : à son premier lancement, SANS geste, il lance ces outils et lit l'usage des comptes.
//
// LE CONTRAT (et il est tenu par le code, pas par une consigne) :
//   1. RIEN AU DÉMARRAGE. Aucune fonction de ce fichier n'est appelée à la construction d'un objet ou à l'ouverture
//      d'une fenêtre : ni recherche des outils installés, ni « --version », ni lecture d'un fichier de l'outil.
//   2. LE GESTE OUVRE, ET LUI SEUL. `NkCliToolGrant(id)` est appelé par l'interface quand l'utilisateur clique
//      « Utiliser cet outil » ; sans lui, `NkCliToolVerify` et le dorsal REFUSENT (et ne lancent rien). L'accord
//      vit le temps de la session : il ne s'écrit nulle part, il se redonne au prochain lancement.
//   3. JAMAIS SES COMPTES. On ne lit, ne copie, ne déplace aucun identifiant de l'outil (~/.claude, ~/.codex,
//      ~/.grok/auth.json…) : on LANCE le binaire officiel, non modifié, qui garde SA connexion. C'est la condition
//      d'Anthropic (code.claude.com/docs/en/legal-and-compliance, lu le 11/12 : binaire non modifié, l'utilisateur
//      se connecte lui-même) et de Google (geminicli.com, conditions du 10/04/2026 : accéder aux services de Gemini
//      CLI par un logiciel tiers est interdit ; lancer Gemini CLI lui-même ne l'est pas).
//   4. L'INVITE PAR L'ENTRÉE STANDARD quand l'outil la lit (jamais un secret sur la ligne de commande) ; sinon en
//      argument, nettoyée des caractères qu'interprète l'interpréteur de commandes, et bornée.
//   5. EN MODE RÉPONSE SEULE : les drapeaux qui retirent les outils d'écriture quand l'outil en a.
// LE LANCEUR est celui de l'application (NkConverseAppLauncher, NkConverseMcp.h) : sans fenêtre, entrée par tuyau.
// Contre-épreuve du banc : NK_CONVERSE_MUTATION=outil-sans-geste (le dorsal lance sans accord : le banc rougit).
// =============================================================================

/**
 * @file NkConverseCliTools.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le pont vers les outils officiels en ligne de commande des fournisseurs, lancés après l'accord de
 * l'utilisateur.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverse.h"
#include "NKConverse/NkConverseMcp.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @struct NkCliTool
	 * @brief Un outil officiel. Les drapeaux viennent de la documentation de chaque éditeur (date dans `source`).
	 * @ingroup ConverseModule
	 */
	struct NkCliTool {
			const char *id;	  ///< stable : « claude-code », « codex », « gemini-cli », « grok-build », « copilot-cli »
			const char *name; ///< ce qui s'affiche (le nom exact de l'outil : mention permise, en texte simple)
			const char *executable; ///< le nom de la commande
			const char *args;		///< les arguments d'une réponse sans tête ; « {invite} » = l'invite en argument
			const char *connection; ///< comment l'utilisateur se connecte, dans SON terminal (nous ne le faisons pas)
			const char *source;		///< où ces drapeaux sont écrits, et quand on l'a lu
	};

	/**
	 * @fn NkCliTools
	 * @brief Les outils officiels en ligne de commande connus : Claude Code, Codex, Gemini CLI, Grok Build et Copilot
	 *        CLI.
	 * Pour chacun : identifiant, nom, exécutable, arguments du mode sans tête, geste de connexion et source vérifiée.
	 * @param n reçoit le nombre d'outils.
	 * @return un tableau statique de n outils (ne pas libérer).
	 */
	inline const NkCliTool *NkCliTools(int32 &n) {
		static const NkCliTool k[] = {
			{"claude-code", "Claude Code (Anthropic)", "claude",
			 "-p --safe-mode --tools \"\" --strict-mcp-config --no-session-persistence --output-format text",
			 "claude, puis /login", "drapeaux vérifiés sur le binaire (NkConverseClaude.h) ; conditions lues le 11/12"},
			{"codex", "Codex (OpenAI)", "codex", "exec --skip-git-repo-check --sandbox read-only -",
			 "codex login (ou codex login --device-auth)",
			 "developers.openai.com/codex (11/12) ; « - » = invite lue sur l'entrée"},
			{"gemini-cli", "Gemini CLI (Google)", "gemini", "", "gemini, puis « Login with Google »",
			 "geminicli.com (11/12) : entrée par tuyau = mode non interactif"},
			{"grok-build", "Grok Build (xAI)", "grok", "-p \"{invite}\"", "grok login (ou grok login --device-auth)",
			 "xai-org/grok-build, guide 02-authentication (11/12) : grok -p sans tête"},
			{"copilot-cli", "Copilot CLI (GitHub)", "copilot", "-p \"{invite}\"", "copilot, puis /login",
			 "docs.github.com/copilot (11/12)"},
		};
		n = static_cast<int32>(sizeof(k) / sizeof(k[0]));
		return k;
	}

	/**
	 * @fn NkCliToolFind
	 * @brief Cherche un outil connu par son identifiant (« codex », « gemini-cli »...).
	 * @param id l'identifiant.
	 * @return l'outil, ou nullptr s'il est inconnu.
	 */
	inline const NkCliTool *NkCliToolFind(const NkString &id) {
		int32 n = 0;
		const NkCliTool *k = NkCliTools(n);
		for (int32 i = 0; i < n; ++i)
			if (id == k[i].id)
				return &k[i];
		return nullptr;
	}

	namespace toolsdetail {
		constexpr int32 kMax = 16;

		/**
		 * @struct State
		 * @brief L'état partagé des outils : ceux que l'utilisateur a accordés, les remplacements des bancs, le
		 *        compte des lancements.
		 */
		struct State {
				NkString granted[kMax];
				int32 nGranted = 0;
				NkString replacedId[kMax], replacedBy[kMax];
				int32 nReplaced = 0;
				uint32 launches = 0; ///< combien de fois un outil a été lancé (le banc le lit)
		};

		/**
		 * @fn E
		 * @brief L'état unique des outils.
		 * @return une référence vers l'instance unique.
		 */
		inline State &E() {
			static State e;
			return e;
		}

		/**
		 * @fn SafeArgument
		 * @brief Prépare une invite pour la passer en argument : guillemets, %, ^, !, retours et tabulations
		 *        neutralisés.
		 * @param prompt l'invite.
		 * @param o vidé, puis reçoit l'argument neutralisé.
		 * @return false si l'argument dépasse 6 000 caractères (cmd.exe s'arrête à 8 191).
		 */
		inline bool SafeArgument(const NkString &prompt, NkString &o) {
			o.Clear();
			for (usize i = 0; i < prompt.Length(); ++i) {
				const char c = prompt.CStr()[i];
				if (c == '"')
					o.PushBack('\'');
				else if (c == '%' || c == '^' || c == '!')
					o.PushBack(' ');
				else if (c == '\r' || c == '\n' || c == '\t')
					o.PushBack(' ');
				else
					o.PushBack(c);
			}
			return o.Length() <= 6000u;
		}
	} // namespace toolsdetail

	/**
	 * @fn NkCliToolGrant
	 * @brief Accorde le droit de lancer un outil ; à appeler au seul clic « Utiliser cet outil » de l'interface.
	 * @param id l'identifiant de l'outil.
	 */
	inline void NkCliToolGrant(const NkString &id) {
		toolsdetail::State &e = toolsdetail::E();
		for (int32 i = 0; i < e.nGranted; ++i)
			if (e.granted[i] == id)
				return;
		if (e.nGranted < toolsdetail::kMax)
			e.granted[e.nGranted++] = id;
	}

	/**
	 * @fn NkCliToolRemove
	 * @brief Retire l'accord donné à un outil.
	 * @param id l'identifiant de l'outil.
	 */
	inline void NkCliToolRemove(const NkString &id) {
		toolsdetail::State &e = toolsdetail::E();
		for (int32 i = 0; i < e.nGranted; ++i)
			if (e.granted[i] == id) {
				e.granted[i] = e.granted[--e.nGranted];
				e.granted[e.nGranted].Clear();
				return;
			}
	}

	/**
	 * @fn NkCliToolGranted
	 * @brief Dit si l'utilisateur a accordé un outil.
	 * @param id l'identifiant de l'outil.
	 * @return true si l'outil a été accordé et pas retiré.
	 */
	inline bool NkCliToolGranted(const NkString &id) {
		const toolsdetail::State &e = toolsdetail::E();
		for (int32 i = 0; i < e.nGranted; ++i)
			if (e.granted[i] == id)
				return true;
		return false;
	}

	/**
	 * @fn NkCliToolLaunches
	 * @brief Combien de fois un outil a été lancé depuis le démarrage (les bancs le lisent).
	 * @return le nombre de lancements.
	 */
	inline uint32 NkCliToolLaunches() {
		return toolsdetail::E().launches;
	}

	/**
	 * @fn NkCliToolReplace
	 * @brief Bancs seulement : remplace l'exécutable d'un outil par un faux outil (jamais le vrai dans un banc).
	 * @param id l'identifiant de l'outil.
	 * @param command le début de ligne complet, déjà entre guillemets (« "C:/.../NKCode.exe" --faux-outil-cli »).
	 */
	inline void NkCliToolReplace(const NkString &id, const NkString &command) {
		toolsdetail::State &e = toolsdetail::E();
		for (int32 i = 0; i < e.nReplaced; ++i)
			if (e.replacedId[i] == id) {
				e.replacedBy[i] = command;
				return;
			}
		if (e.nReplaced < toolsdetail::kMax) {
			e.replacedId[e.nReplaced] = id;
			e.replacedBy[e.nReplaced++] = command;
		}
	}

	namespace toolsdetail {
		/**
		 * @fn Executable
		 * @brief Le début de la ligne de commande d'un outil : son remplacement de banc s'il existe, sinon son
		 *        exécutable.
		 * @param o l'outil.
		 * @return l'exécutable, entre guillemets.
		 */
		inline NkString Executable(const NkCliTool &o) {
			const State &e = E();
			for (int32 i = 0; i < e.nReplaced; ++i)
				if (e.replacedId[i] == o.id)
					return e.replacedBy[i];
			return NkString("\"") + o.executable + "\"";
		}

		/**
		 * @fn Launch
		 * @brief Le seul portail de lancement d'un outil : il vérifie l'accord, puis passe par le lanceur de
		 *        l'application.
		 * @param o l'outil.
		 * @param args les arguments, ajoutés après l'exécutable.
		 * @param input le texte envoyé sur l'entrée standard de l'outil.
		 * @param output reçoit la sortie de l'outil.
		 * @param code reçoit le code de sortie.
		 * @param why reçoit la raison d'un refus (outil non accordé, aucun lanceur).
		 * @return true si l'outil a été lancé.
		 */
		inline bool Launch(const NkCliTool &o, const NkString &args, const NkString &input, NkString &output,
						   int32 &code, NkString &why) {
			const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
			const bool withoutGesture = mut && NkString(mut) == "outil-sans-geste"; // CONTRE-EPREUVE : l'accord ignoré
			if (!withoutGesture && !NkCliToolGranted(NkString(o.id))) {
				why = NkString("REFUS : « ") + o.name + " » n'est lancé qu'après ton accord (« Utiliser cet outil »).";
				return false;
			}
			NkLauncherEntry f = NkConverseAppLauncher();
			if (!f) {
				why = "REFUS : cette application ne sait pas lancer un outil (aucun lanceur posé).";
				return false;
			}
			const NkString cmd = Executable(o) + (args.Empty() ? NkString() : NkString(" ") + args);
			++E().launches;
			if (!f(cmd, input.CStr(), input.Length(), output, code)) {
				why = NkString("« ") + o.executable + " » n'a pas pu être lancé : est-il installé ?";
				return false;
			}
			return true;
		}
	} // namespace toolsdetail

	/**
	 * @fn NkCliToolVerify
	 * @brief Après l'accord, vérifie qu'un outil répond à « --version » (service outilVerifier du kit).
	 * Aucun fichier de l'outil n'est lu : sa connexion se vérifie au premier message, où son propre refus s'affiche.
	 * @param id l'identifiant de l'outil.
	 * @param version reçoit la version annoncée.
	 * @param why en cas d'échec, la raison.
	 * @return true si l'outil s'est lancé et a rendu 0.
	 */
	inline bool NkCliToolVerify(const NkString &id, NkString &version, NkString &why) {
		const NkCliTool *o = NkCliToolFind(id);
		if (!o) {
			why = "Outil inconnu.";
			return false;
		}
		NkString output;
		int32 code = -1;
		if (!toolsdetail::Launch(*o, NkString("--version"), NkString(), output, code, why))
			return false;
		if (code != 0) {
			why = NkString("« ") + o->executable + " --version » a échoué : l'outil est-il installé ?";
			return false;
		}
		const usize end = output.Find('\n');
		version = end == NkString::npos ? output : output.SubStr(0, end);
		return true;
	}

	/**
	 * @class NkConverseBackendCliTool
	 * @brief LE DORSAL : une conversation passe par l'outil choisi, avec SA connexion.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendCliTool final : public NkIConverseBackend {
		public:
			NkString id; ///< l'outil (NkCliTools)
			int32 lastCode = -1;

			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				out.success = false;
				out.text.Clear();
				const NkCliTool *o = NkCliToolFind(id);
				if (!o) {
					out.error = "REFUS : outil inconnu.";
					return false;
				}
				NkString prompt;
				NkConverseBackendProcess::WriteRequest(req, prompt);
				mLastPrompt = prompt; // les octets réellement partis chez le fournisseur, comptés par l'interface
				NkString args(o->args), input;
				const usize hole = args.Find("{invite}");
				if (hole != NkString::npos) {
					NkString safeArg;
					if (!toolsdetail::SafeArgument(prompt, safeArg)) {
						out.error = NkString("REFUS : invite trop longue pour « ") + o->executable +
									" » (passée en argument, 6 000 caractères au plus).";
						return false;
					}
					args = args.SubStr(0, hole) + safeArg + args.SubStr(hole + 8u);
				} else {
					input = prompt;
				}
				NkString output, why;
				lastCode = -1;
				if (!toolsdetail::Launch(*o, args, input, output, lastCode, why)) {
					out.error = why;
					return false;
				}
				if (lastCode != 0) {
					out.error = NkString("« ") + o->executable + " » a rendu une erreur (est-il connecté ? " +
								o->connection + ") : " + output;
					return false;
				}
				out.text = output;
				out.success = !output.Empty();
				if (!out.success)
					out.error = "L'outil n'a rien répondu.";
				return out.success;
			}

			bool IsAvailable() const override {
				return NkCliToolGranted(id); // indisponible tant que l'utilisateur n'a rien accordé
			}

			const char *Name() const override {
				const NkCliTool *o = NkCliToolFind(id);
				return o ? o->name : "outil";
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__
