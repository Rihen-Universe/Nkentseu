/**
 * @file NkConverseCliTools.h
 * @brief Le pont vers les outils officiels en ligne de commande des fournisseurs, lancés après l'accord de
 *        l'utilisateur.
 * @details Demande (11/12) : NKAgency et NKCode peuvent se servir de Claude Code, Codex, Gemini CLI, Grok… quand l'utilisateur y
 *          est DÉJÀ connecté, mais SEULEMENT après un geste explicite de sa part. Un outil tiers observé le 11/12 fait de
 *          travers ce qu'on fait ici : à son premier lancement, SANS geste, il lance ces outils et lit l'usage des comptes.
 *
 *          LE CONTRAT (et il est tenu par le code, pas par une consigne) :
 *            1. RIEN AU DÉMARRAGE. Aucune fonction de ce fichier n'est appelée à la construction d'un objet ou à l'ouverture
 *               d'une fenêtre : ni recherche des outils installés, ni « --version », ni lecture d'un fichier de l'outil.
 *            2. LE GESTE OUVRE, ET LUI SEUL. `NkCliToolGrant(id)` est appelé par l'interface quand l'utilisateur clique
 *               « Utiliser cet outil » ; sans lui, `NkCliToolVerify` et le dorsal REFUSENT (et ne lancent rien). L'accord
 *               vit le temps de la session : il ne s'écrit nulle part, il se redonne au prochain lancement.
 *            3. JAMAIS SES COMPTES. On ne lit, ne copie, ne déplace aucun identifiant de l'outil (~/.claude, ~/.codex,
 *               ~/.grok/auth.json…) : on LANCE le binaire officiel, non modifié, qui garde SA connexion. C'est la condition
 *               d'Anthropic (code.claude.com/docs/en/legal-and-compliance, lu le 11/12 : binaire non modifié, l'utilisateur
 *               se connecte lui-même) et de Google (geminicli.com, conditions du 10/04/2026 : accéder aux services de Gemini
 *               CLI par un logiciel tiers est interdit ; lancer Gemini CLI lui-même ne l'est pas).
 *            4. L'INVITE PAR L'ENTRÉE STANDARD quand l'outil la lit (jamais un secret sur la ligne de commande) ; sinon en
 *               argument, nettoyée des caractères qu'interprète l'interpréteur de commandes, et bornée.
 *            5. EN MODE RÉPONSE SEULE : les drapeaux qui retirent les outils d'écriture quand l'outil en a.
 *          LE LANCEUR est celui de l'application (NkConverseAppLauncher, NkConverseMcp.h) : sans fenêtre, entrée par tuyau.
 *          Contre-épreuve du banc : NK_CONVERSE_MUTATION=outil-sans-geste (le dorsal lance sans accord : le banc rougit).
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__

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
			/// @brief (29/12/2026) Sa COMMANDE D'ÉTAT (« est-il connecté ? »), que l'outil exécute lui-même ; vide : aucune de
			/// vérifiée.
			const char *status = "";
			/// @brief (29/12/2026) Les arguments d'une réponse STRUCTURÉE (la réponse et les jetons comptés par l'outil) ;
			/// vide : texte seul.
			const char *argsJson = "";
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
			 "claude, puis /login", "drapeaux vérifiés sur le binaire (NkConverseClaude.h) ; conditions lues le 11/12",
			 // (29/12/2026) l'état et la sortie structurée : commandes et drapeaux lus dans la référence publique de
			 // l'outil (code.claude.com/docs/en/cli-reference : « claude auth status », « --output-format json », «
			 // --tools "" », « --safe-mode », « --strict-mcp-config », « --no-session-persistence »). Les sources des
			 // champs lus sont écrites là où ils sont lus (NkCliToolStatus, Complete). Aucun vrai message n'a servi à
			 // les établir.
			 "auth status --json",
			 "-p --safe-mode --tools \"\" --strict-mcp-config --no-session-persistence --output-format json"},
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
		/// @brief Le nombre maximal d'outils accordés, et de remplacements.
		constexpr int32 kMax = 16;

		/**
		 * @struct NkCliToolState
		 * @brief L'état partagé des outils : ceux que l'utilisateur a accordés, les remplacements des bancs, le
		 *        compte des lancements.
		 */
		struct NkCliToolState {
				NkString granted[kMax];						 ///< les identifiants des outils accordés
				int32 nGranted = 0;							 ///< combien de cases de granted sont remplies
				NkString replacedId[kMax], replacedBy[kMax]; ///< un outil et la commande qui le remplace (bancs)
				int32 nReplaced = 0;						 ///< combien de remplacements sont posés
				uint32 launches = 0; ///< combien de fois un outil a été lancé (le banc le lit)
		};

		/**
		 * @fn E
		 * @brief L'état unique des outils.
		 * @return une référence vers l'instance unique.
		 */
		inline NkCliToolState &E() {
			static NkCliToolState e;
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
		toolsdetail::NkCliToolState &e = toolsdetail::E();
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
		toolsdetail::NkCliToolState &e = toolsdetail::E();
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
		const toolsdetail::NkCliToolState &e = toolsdetail::E();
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
		toolsdetail::NkCliToolState &e = toolsdetail::E();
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

	/**
	 * @typedef NkStoppableLauncherEntry
	 * @brief (29/12/2026) Un lanceur QUI SE LAISSE ARRÊTER, posé par l'application comme l'autre. `timeoutMs` : le
	 * délai de garde (0 : aucun) ; `stop` : lu pendant l'attente, vrai = arrêter ; `end` reçoit 0 fini, 1 arrêté à la
	 * demande, 2 délai dépassé. Dans les deux derniers cas le lanceur tue LE PROCESSUS QU'IL A LANCÉ, et lui seul.
	 */
	using NkStoppableLauncherEntry = bool (*)(const NkString &command, const char *input, usize n, NkString &output,
											  int32 &code, int32 timeoutMs, bool (*stop)(void *), void *stopContext,
											  uint8 &end);

	// (premier jet : « const volatile bool *stop » ; une fonction de rappel laisse l'hote lire SON signal d'arrêt,
	// atomique ou non)
	/**
	 * @fn NkConverseStoppableLauncher
	 * @brief Le lanceur arrêtable de l'application (nullptr : le dorsal garde le lanceur simple, sans arrêt ni délai).
	 */
	inline NkStoppableLauncherEntry &NkConverseStoppableLauncher() {
		static NkStoppableLauncherEntry f = nullptr;
		return f;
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
			const NkCliToolState &e = E();
			for (int32 i = 0; i < e.nReplaced; ++i)
				if (e.replacedId[i] == o.id)
					return e.replacedBy[i];
			return NkString("\"") + o.executable + "\"";
		}

		/**
		 * @fn BenchAllows
		 * @brief (29/12/2026) Dans un banc (NK_BANC_OUTILS_FAUX posé), seul un outil REMPLACÉ par un faux se lance : le
		 * vrai outil de l'utilisateur, son compte et ses messages ne servent jamais à un essai (même règle que «
		 * 127.0.0.1 seulement »). Contre-épreuve : NK_CONVERSE_MUTATION=banc-outil-reel (la garde est levée).
		 * @param o l'outil.
		 * @return true si l'outil peut être lancé.
		 */
		inline bool BenchAllows(const NkCliTool &o) {
			const char *bench = env::GetEnvVar("NK_BANC_OUTILS_FAUX");
			if (bench == nullptr || bench[0] == 0)
				return true;
			const char *m = env::GetEnvVar("NK_CONVERSE_MUTATION");
			if (m && NkString(m) == "banc-outil-reel")
				return true;
			const NkCliToolState &e = E();
			for (int32 i = 0; i < e.nReplaced; ++i)
				if (e.replacedId[i] == o.id)
					return true;
			return false;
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
		/// (29/12/2026) `timeoutMs`, `stop`, `end` : l'arrêt et le délai de garde, quand l'application a posé un
		/// lanceur arrêtable. Avant : Launch(o, args, input, output, code, why), sans arrêt possible.
		inline bool Launch(const NkCliTool &o, const NkString &args, const NkString &input, NkString &output,
						   int32 &code, NkString &why, int32 timeoutMs = 0, bool (*stop)(void *) = nullptr,
						   void *stopContext = nullptr, uint8 *end = nullptr) {
			const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
			const bool withoutGesture = mut && NkString(mut) == "outil-sans-geste"; // CONTRE-EPREUVE : l'accord ignoré
			if (!withoutGesture && !NkCliToolGranted(NkString(o.id))) {
				why = NkString("REFUS : « ") + o.name + " » n'est lancé qu'après ton accord (« Utiliser cet outil »).";
				return false;
			}
			if (!BenchAllows(o)) {
				why = "REFUS : un banc ne lance jamais le vrai outil (NK_BANC_OUTILS_FAUX).";
				return false;
			}
			NkLauncherEntry f = NkConverseAppLauncher();
			if (!f) {
				why = "REFUS : cette application ne sait pas lancer un outil (aucun lanceur posé).";
				return false;
			}
			const NkString cmd = Executable(o) + (args.Empty() ? NkString() : NkString(" ") + args);
			++E().launches;
			NkStoppableLauncherEntry sf = NkConverseStoppableLauncher();
			if (sf != nullptr && end != nullptr) {
				// CONTRE-ÉPREUVE (NK_CONVERSE_MUTATION=arret-sans-effet) : la demande d'arrêt n'atteint pas le lanceur
				const bool deaf = mut && NkString(mut) == "arret-sans-effet";
				if (!sf(cmd, input.CStr(), input.Length(), output, code, timeoutMs, deaf ? nullptr : stop, stopContext,
						*end)) {
					why = NkString("« ") + o.executable + " » n'a pas pu être lancé : est-il installé ?";
					return false;
				}
				return true;
			}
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
		// (29/12/2026) sous Windows la ligne finit par « \r » : il s'affichait « 1.0? » dans la fenêtre.
		// CONTRE-ÉPREUVE NK_CONVERSE_MUTATION=version-avec-retour : la ligne gardée telle quelle, comme avant.
		const char *mutVersion = env::GetEnvVar("NK_CONVERSE_MUTATION");
		if (!(mutVersion && NkString(mutVersion) == "version-avec-retour"))
			version.TrimRight();
		return true;
	}

	/**
	 * @fn NkCliToolStatus
	 * @brief (29/12/2026) L'état d'un outil officiel, par SA commande d'état (service toolStatus du kit).
	 * Demande (28/12) : « oui l'outil officiel connecté dans le terminal dans tout nos outils qui utilise le panneau IA.
	 * » C'est l'outil qui lit ses identifiants ; nous ne lisons que sa réponse (« loggedIn »), jamais un fichier de
	 * jeton, et la réponse (qui peut nommer un compte) est effacée aussitôt. Rien n'est lancé sans l'accord (« Utiliser
	 * cet outil »). Contre-épreuves : NK_CONVERSE_MUTATION=etat-sans-geste (lancé sans accord), etat-ignore (toujours «
	 * connecté »).
	 * @param id l'identifiant de l'outil.
	 * @param detail reçoit l'état en clair, ou la raison.
	 * @return 0 connecté, 1 installé mais pas connecté, 2 pas installé, 4 on ne sait pas (pas de commande d'état, pas
	 *         d'accord, réponse sans « loggedIn »).
	 */
	inline uint8 NkCliToolStatus(const NkString &id, NkString &detail) {
		const NkCliTool *o = NkCliToolFind(id);
		if (!o || o->status[0] == 0) {
			detail = "cet outil n'a pas de commande d'état : il dira sa connexion à son premier message";
			return 4u;
		}
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		const bool withoutGesture = mut && NkString(mut) == "etat-sans-geste";
		if (!withoutGesture && !NkCliToolGranted(id)) {
			detail = NkString("REFUS : « ") + o->name + " » n'est lancé qu'après ton accord (« Utiliser cet outil »).";
			return 4u;
		}
		if (!toolsdetail::BenchAllows(*o)) {
			detail = "REFUS : un banc ne lance jamais le vrai outil (NK_BANC_OUTILS_FAUX).";
			return 4u;
		}
		NkLauncherEntry f = NkConverseAppLauncher();
		if (!f) {
			detail = "REFUS : cette application ne sait pas lancer un outil (aucun lanceur posé).";
			return 4u;
		}
		NkString output;
		int32 code = -1;
		++toolsdetail::E().launches;
		// « pas installé » ne se dit que si c'est sûr (rien n'est parti, ou le code « commande introuvable ») ; un
		// outil absent lancé par l'interpréteur rend souvent 1 : c'est alors « on ne sait pas », et « --version »
		// (NkCliToolVerify, appelé avant par la fenêtre) a déjà dit qu'il manque.
		if (!f(toolsdetail::Executable(*o) + " " + o->status, "", 0u, output, code) || code == 9009 || code == 127) {
			detail = "l'outil n'est pas installé";
			return 2u;
		}
		uint8 state = 4u;
		{
			NkJsonDoc d;
			if (d.Read(output)) {
				// LES SOURCES DES CHAMPS (lues le 29/12/2026, aucun vrai message) :
				//  - « authMethod » : la référence publique de l'outil (code.claude.com/docs/en/cli-reference, ligne «
				//  claude auth
				//    status ») : « none », « claude.ai », « oauth_token », « api_key », « api_key_helper » ou «
				//    third_party ». « none » = pas connecté ; toute autre valeur = connecté. C'est le champ DOCUMENTÉ :
				//    il passe en premier.
				//  - « loggedIn » : absent de cette page ; relevé sur le binaire par le panneau de NKCode (NkAiPanel.h,
				//    PollAccountStatus). Il ne sert que si « authMethod » manque.
				// Avant (premier jet) : « loggedIn » seul.
				const int32 a = d.Member(d.Root(), "authMethod");
				const int32 m = d.Member(d.Root(), "loggedIn");
				if (d.IsString(a) && !d.Text(a).Empty())
					state = d.Text(a) == "none" ? 1u : 0u;
				else if (d.IsValid(m) && d.KindOf(m) == NkJsonDoc::NK_JsonDoc_Boolean)
					state = d.Boolean(m) ? 0u : 1u;
			}
		} // le document lu disparaît ici
		for (usize i = 0; i < output.Length(); ++i)
			output[i] = 0; // la réponse peut nommer un compte : elle ne reste pas en mémoire
		output.Clear();
		if (mut && NkString(mut) == "etat-ignore")
			state = 0u; // CONTRE-ÉPREUVE
		detail = state == 0u ? "connecté"
							 : (state == 1u ? "pas connecté"
											: NkString::Format("l'outil n'a pas dit son état (code %d)", code));
		return state;
	}

	/**
	 * @class NkConverseBackendCliTool
	 * @brief LE DORSAL : une conversation passe par l'outil choisi, avec SA connexion.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendCliTool final : public NkIConverseBackend {
		public:
			NkString id; ///< l'outil (NkCliTools)
			int32 lastCode = -1; ///< le code de sortie du dernier lancement
			// ════════ (29/12/2026) LES JETONS, L'ARRÊT, LE DÉLAI DE GARDE ════════
			/// @brief Les jetons du dernier tour. `lastTokensMeasured` : vrai = comptés PAR L'OUTIL ; faux = une ESTIMATION
			/// (octets / 4), à écrire « estimé » partout où elle s'affiche : jamais un chiffre estimé présenté comme
			/// mesuré.
			int64 lastInputTokens = 0, lastOutputTokens = 0;
			bool lastTokensMeasured = false; ///< vrai : comptés par l'outil ; faux : estimés
			uint8 lastEnd = 0;		  ///< 0 fini, 1 arrêté à la demande, 2 délai de garde dépassé
			int32 timeoutMs = 300000; ///< le délai de garde d'un tour (0 : aucun)
			bool textOnly =
				false; ///< vrai : la sortie texte d'avant, même si l'outil sait rendre une réponse structurée

			/// @brief « Arrêter » : le tour en cours s'arrête, le processus que NOUS avons lancé est tué (appelable d'un autre
			/// fil).
			void Cancel() {
				mStop = true;
			}

			/// @brief Un signal d'arrêt DE L'HÔTE (son « Arrêter », atomique chez lui), lu pendant l'attente en plus de
			/// Cancel().
			bool (*externalStop)(void *) = nullptr;
			void *externalStopContext = nullptr; ///< le contexte passé à externalStop
			/// @brief Le dernier tour a fini sur une ERREUR DITE PAR LE SERVICE (« is_error » : connexion refusée ou limite,
			/// la sortie ne dit pas laquelle) : l'hôte peut alors suivre la conduite « limite » de l'agent, en le
			/// disant.
			bool lastServiceError = false;

			/// @brief Vrai si l'arrêt est demandé, par Cancel() ou par le signal de l'hôte (`self` : ce dorsal).
			static bool StopAsked(void *self) {
				NkConverseBackendCliTool *b = static_cast<NkConverseBackendCliTool *>(self);
				return b->mStop || (b->externalStop != nullptr && b->externalStop(b->externalStopContext));
			}

			/// @brief Lance l'outil choisi avec l'invite, attend sa fin (arrêt et délai de garde surveillés) et lit sa
			/// réponse.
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
				// Avant (jusqu'au 29/12/2026) : NkString args(o->args), input; (sortie texte seule, sans compte de
				// jetons)
				const bool structured = o->argsJson[0] != 0 && !textOnly;
				NkString args(structured ? o->argsJson : o->args), input;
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
				lastEnd = 0u;
				lastInputTokens = lastOutputTokens = 0;
				lastTokensMeasured = false;
				mStop = false;
				lastServiceError = false;
				// Avant : toolsdetail::Launch(*o, args, input, output, lastCode, why)
				if (!toolsdetail::Launch(*o, args, input, output, lastCode, why, timeoutMs, &StopAsked, this,
										 &lastEnd)) {
					out.error = why;
					return false;
				}
				if (lastEnd == 1u) {
					out.error = "Arrêté à ta demande.";
					return false;
				}
				if (lastEnd == 2u) {
					out.error = NkString("« ") + o->executable +
								NkString::Format(" » n'a pas répondu en %d s : il a été arrêté.", timeoutMs / 1000);
					return false;
				}
				const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
				const NkString mutation(mut ? mut : "");
				// CONTRE-ÉPREUVE (echec-pris-pour-reponse) : le code de sortie et l'erreur dite par l'outil sont
				// ignorés
				const bool blind = mutation == "echec-pris-pour-reponse";
				if (lastCode != 0 && !blind) {
					out.error = NkString("« ") + o->executable + " » a rendu une erreur (est-il connecté ? " +
								o->connection + ") : " + output;
					return false;
				}
				if (structured) {
					// la réponse structurée : le texte, et les jetons que L'OUTIL a comptés. Une sortie qui n'a pas
					// cette forme (une version plus ancienne) reste lue comme du texte : on n'en tire aucun chiffre.
					NkJsonDoc d;
					if (d.Read(output) && d.IsObject(d.Root())) {
						const int32 r = d.Member(d.Root(), "result");
						if (d.Boolean(d.Member(d.Root(), "is_error"), false) && !blind) {
							lastServiceError = true;
							out.error = NkString("« ") + o->executable + " » a rendu une erreur : " + d.Text(r);
							return false;
						}
						const int32 in = d.Path(d.Root(), "usage.input_tokens"),
									ou = d.Path(d.Root(), "usage.output_tokens");
						if (d.IsValid(in) && d.KindOf(in) == NkJsonDoc::NK_JsonDoc_Number && d.IsValid(ou) &&
							d.KindOf(ou) == NkJsonDoc::NK_JsonDoc_Number &&
							mutation != "jetons-inventes") { // CONTRE-ÉPREUVE : les comptes de l'outil sont ignorés
							// LES SOURCES (lues le 29/12/2026) : « result » et « is_error » :
							// code.claude.com/docs/en/headless, « Get structured output » ; « usage.input_tokens », «
							// usage.output_tokens », « usage.cache_creation_input_tokens », «
							// usage.cache_read_input_tokens » sur le message de résultat :
							// code.claude.com/docs/en/agent-sdk/cost-tracking. L'entrée réellement lue par le modèle
							// est la somme des trois comptes d'entrée ; un compte de cache absent vaut 0. «
							// total_cost_usd » n'est PAS lu : la page le dit « estimation du client », à ne pas prendre
							// pour une facture. CONTRE-ÉPREUVE (cache-oublie) : les jetons du cache ne sont pas
							// comptés.
							lastInputTokens = static_cast<int64>(d.Number(in));
							if (mutation != "cache-oublie") {
								const int32 cc = d.Path(d.Root(), "usage.cache_creation_input_tokens"),
											cr = d.Path(d.Root(), "usage.cache_read_input_tokens");
								if (d.IsValid(cc) && d.KindOf(cc) == NkJsonDoc::NK_JsonDoc_Number)
									lastInputTokens += static_cast<int64>(d.Number(cc));
								if (d.IsValid(cr) && d.KindOf(cr) == NkJsonDoc::NK_JsonDoc_Number)
									lastInputTokens += static_cast<int64>(d.Number(cr));
							}
							lastOutputTokens = static_cast<int64>(d.Number(ou));
							lastTokensMeasured = true;
						}
						if (d.IsString(r))
							output = d.Text(r);
						else if (!blind) {
							out.error = NkString("« ") + o->executable + " » n'a rendu aucun texte.";
							return false;
						}
					}
				}
				if (!lastTokensMeasured) {
					lastInputTokens = static_cast<int64>((prompt.Length() + 3u) / 4u);
					lastOutputTokens = static_cast<int64>((output.Length() + 3u) / 4u);
					// CONTRE-ÉPREUVES : une estimation présentée comme une mesure
					lastTokensMeasured = mutation == "jetons-inventes" || mutation == "estimation-non-marquee";
				}
				out.text = output;
				out.success = !output.Empty();
				if (!out.success)
					out.error = "L'outil n'a rien répondu.";
				return out.success;
			}

			/// @brief Disponible seulement si l'utilisateur a accordé cet outil.
			bool IsAvailable() const override {
				return NkCliToolGranted(id); // indisponible tant que l'utilisateur n'a rien accordé
			}

			/// @brief Le nom lisible de l'outil, sinon « outil ».
			const char *Name() const override {
				const NkCliTool *o = NkCliToolFind(id);
				return o ? o->name : "outil";
			}

		private:
			volatile bool mStop = false; ///< (29/12/2026) la demande d'arrêt, lue par le lanceur pendant l'attente
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLS_H__
