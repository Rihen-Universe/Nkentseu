#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseOutilsCli.h — LE PONT VERS LES OUTILS OFFICIELS EN LIGNE DE COMMANDE DES FOURNISSEURS (11/12/2026,
// connexion-ia-3).
//
// Rodolf (11/12) : NKAgency et NKCode peuvent se servir de Claude Code, Codex, Gemini CLI, Grok… quand l'utilisateur y
// est DÉJÀ connecté, mais SEULEMENT après un geste explicite de sa part. GBS fait de travers ce qu'on fait ici :
// à son premier lancement, SANS geste, il lance ces outils et lit l'usage des comptes (gbs-essai-1, 11/12).
//
// LE CONTRAT (et il est tenu par le code, pas par une consigne) :
//   1. RIEN AU DÉMARRAGE. Aucune fonction de ce fichier n'est appelée à la construction d'un objet ou à l'ouverture
//      d'une fenêtre : ni recherche des outils installés, ni « --version », ni lecture d'un fichier de l'outil.
//   2. LE GESTE OUVRE, ET LUI SEUL. `NkOutilCliAccorder(id)` est appelé par l'interface quand l'utilisateur clique
//      « Utiliser cet outil » ; sans lui, `NkOutilCliVerifier` et le dorsal REFUSENT (et ne lancent rien). L'accord
//      vit le temps de la session : il ne s'écrit nulle part, il se redonne au prochain lancement.
//   3. JAMAIS SES COMPTES. On ne lit, ne copie, ne déplace aucun identifiant de l'outil (~/.claude, ~/.codex,
//      ~/.grok/auth.json…) : on LANCE le binaire officiel, non modifié, qui garde SA connexion. C'est la condition
//      d'Anthropic (code.claude.com/docs/en/legal-and-compliance, lu le 11/12 : binaire non modifié, l'utilisateur
//      se connecte lui-même) et de Google (geminicli.com, conditions du 10/04/2026 : accéder aux services de Gemini
//      CLI par un logiciel tiers est interdit ; lancer Gemini CLI lui-même ne l'est pas).
//   4. L'INVITE PAR L'ENTRÉE STANDARD quand l'outil la lit (jamais un secret sur la ligne de commande) ; sinon en
//      argument, nettoyée des caractères qu'interprète l'interpréteur de commandes, et bornée.
//   5. EN MODE RÉPONSE SEULE : les drapeaux qui retirent les outils d'écriture quand l'outil en a.
// LE LANCEUR est celui de l'application (NkConverseLanceurApp, NkConverseMcp.h) : sans fenêtre, entrée par tuyau.
// Contre-épreuve du banc : NK_CONVERSE_MUTATION=outil-sans-geste (le dorsal lance sans accord : le banc rougit).
// =============================================================================

/**
 * @file NkConverseOutilsCli.h
 * @brief Le pont vers les outils officiels en ligne de commande des fournisseurs, lancés après l'accord de l'utilisateur.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverse.h"
#include "NKConverse/NkConverseMcp.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @brief Un outil officiel. Les drapeaux viennent de la documentation de chaque éditeur (date dans `source`).
	 * @ingroup ConverseModule
	 */
	struct NkOutilCli {
			const char *id;			 ///< stable : « claude-code », « codex », « gemini-cli », « grok-build », « copilot-cli »
			const char *nom;		 ///< ce qui s'affiche (le nom exact de l'outil : mention permise, en texte simple)
			const char *executable;	 ///< le nom de la commande
			const char *args;		 ///< les arguments d'une réponse sans tête ; « {invite} » = l'invite en argument
			const char *connexion;	 ///< comment l'utilisateur se connecte, dans SON terminal (nous ne le faisons pas)
			const char *source;		 ///< où ces drapeaux sont écrits, et quand on l'a lu
	};

	/**
	 * @brief Les outils officiels en ligne de commande connus : Claude Code, Codex, Gemini CLI, Grok Build et Copilot
	 *        CLI.
	 * Pour chacun : identifiant, nom, exécutable, arguments du mode sans tête, geste de connexion et source vérifiée.
	 * @param n reçoit le nombre d'outils.
	 * @return un tableau statique de n outils (ne pas libérer).
	 */
	inline const NkOutilCli *NkOutilsCli(int32 &n) {
		static const NkOutilCli k[] = {
			{"claude-code", "Claude Code (Anthropic)", "claude", "-p --safe-mode --tools \"\" --strict-mcp-config --no-session-persistence --output-format text",
			 "claude, puis /login", "drapeaux vérifiés sur le binaire (NkConverseClaude.h) ; conditions lues le 11/12"},
			{"codex", "Codex (OpenAI)", "codex", "exec --skip-git-repo-check --sandbox read-only -", "codex login (ou codex login --device-auth)",
			 "developers.openai.com/codex (11/12) ; « - » = invite lue sur l'entrée"},
			{"gemini-cli", "Gemini CLI (Google)", "gemini", "", "gemini, puis « Login with Google »",
			 "geminicli.com (11/12) : entrée par tuyau = mode non interactif"},
			{"grok-build", "Grok Build (xAI)", "grok", "-p \"{invite}\"", "grok login (ou grok login --device-auth)",
			 "xai-org/grok-build, guide 02-authentication (11/12) : grok -p sans tête"},
			{"copilot-cli", "Copilot CLI (GitHub)", "copilot", "-p \"{invite}\"", "copilot, puis /login", "docs.github.com/copilot (11/12)"},
		};
		n = static_cast<int32>(sizeof(k) / sizeof(k[0]));
		return k;
	}
	/**
	 * @brief Cherche un outil connu par son identifiant (« codex », « gemini-cli »...).
	 * @param id l'identifiant.
	 * @return l'outil, ou nullptr s'il est inconnu.
	 */
	inline const NkOutilCli *NkOutilCliTrouver(const NkString &id) {
		int32 n = 0;
		const NkOutilCli *k = NkOutilsCli(n);
		for (int32 i = 0; i < n; ++i)
			if (id == k[i].id)
				return &k[i];
		return nullptr;
	}

	namespace outilsdetail {
		constexpr int32 kMax = 16;
		/**
		 * @brief L'état partagé des outils : ceux que l'utilisateur a accordés, les remplacements des bancs, le
		 *        compte des lancements.
		 */
		struct Etat {
				NkString accordes[kMax];
				int32 nAccordes = 0;
				NkString remplacesId[kMax], remplacesPar[kMax];
				int32 nRemplaces = 0;
				uint32 lancements = 0; ///< combien de fois un outil a été lancé (le banc le lit)
		};
		/**
		 * @brief L'état unique des outils.
		 * @return une référence vers l'instance unique.
		 */
		inline Etat &E() {
			static Etat e;
			return e;
		}
		/**
		 * @brief Prépare une invite pour la passer en argument : guillemets, %, ^, !, retours et tabulations
		 *        neutralisés.
		 * @param invite l'invite.
		 * @param o vidé, puis reçoit l'argument neutralisé.
		 * @return false si l'argument dépasse 6 000 caractères (cmd.exe s'arrête à 8 191).
		 */
		inline bool ArgumentSur(const NkString &invite, NkString &o) {
			o.Clear();
			for (usize i = 0; i < invite.Length(); ++i) {
				const char c = invite.CStr()[i];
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
	} // namespace outilsdetail

	/**
	 * @brief Accorde le droit de lancer un outil ; à appeler au seul clic « Utiliser cet outil » de l'interface.
	 * @param id l'identifiant de l'outil.
	 */
	inline void NkOutilCliAccorder(const NkString &id) {
		outilsdetail::Etat &e = outilsdetail::E();
		for (int32 i = 0; i < e.nAccordes; ++i)
			if (e.accordes[i] == id)
				return;
		if (e.nAccordes < outilsdetail::kMax)
			e.accordes[e.nAccordes++] = id;
	}
	/**
	 * @brief Retire l'accord donné à un outil.
	 * @param id l'identifiant de l'outil.
	 */
	inline void NkOutilCliRetirer(const NkString &id) {
		outilsdetail::Etat &e = outilsdetail::E();
		for (int32 i = 0; i < e.nAccordes; ++i)
			if (e.accordes[i] == id) {
				e.accordes[i] = e.accordes[--e.nAccordes];
				e.accordes[e.nAccordes].Clear();
				return;
			}
	}
	/**
	 * @brief Dit si l'utilisateur a accordé un outil.
	 * @param id l'identifiant de l'outil.
	 * @return true si l'outil a été accordé et pas retiré.
	 */
	inline bool NkOutilCliAccorde(const NkString &id) {
		const outilsdetail::Etat &e = outilsdetail::E();
		for (int32 i = 0; i < e.nAccordes; ++i)
			if (e.accordes[i] == id)
				return true;
		return false;
	}
	/**
	 * @brief Combien de fois un outil a été lancé depuis le démarrage (les bancs le lisent).
	 * @return le nombre de lancements.
	 */
	inline uint32 NkOutilCliLancements() {
		return outilsdetail::E().lancements;
	}
	/**
	 * @brief Bancs seulement : remplace l'exécutable d'un outil par un faux outil (jamais le vrai dans un banc).
	 * @param id l'identifiant de l'outil.
	 * @param commande le début de ligne complet, déjà entre guillemets (« "C:/.../NKCode.exe" --faux-outil-cli »).
	 */
	inline void NkOutilCliRemplacer(const NkString &id, const NkString &commande) {
		outilsdetail::Etat &e = outilsdetail::E();
		for (int32 i = 0; i < e.nRemplaces; ++i)
			if (e.remplacesId[i] == id) {
				e.remplacesPar[i] = commande;
				return;
			}
		if (e.nRemplaces < outilsdetail::kMax) {
			e.remplacesId[e.nRemplaces] = id;
			e.remplacesPar[e.nRemplaces++] = commande;
		}
	}

	namespace outilsdetail {
		/**
		 * @brief Le début de la ligne de commande d'un outil : son remplacement de banc s'il existe, sinon son
		 *        exécutable.
		 * @param o l'outil.
		 * @return l'exécutable, entre guillemets.
		 */
		inline NkString Executable(const NkOutilCli &o) {
			const Etat &e = E();
			for (int32 i = 0; i < e.nRemplaces; ++i)
				if (e.remplacesId[i] == o.id)
					return e.remplacesPar[i];
			return NkString("\"") + o.executable + "\"";
		}
		/**
		 * @brief Le seul portail de lancement d'un outil : il vérifie l'accord, puis passe par le lanceur de
		 *        l'application.
		 * @param o l'outil.
		 * @param args les arguments, ajoutés après l'exécutable.
		 * @param entree le texte envoyé sur l'entrée standard de l'outil.
		 * @param sortie reçoit la sortie de l'outil.
		 * @param code reçoit le code de sortie.
		 * @param pourquoi reçoit la raison d'un refus (outil non accordé, aucun lanceur).
		 * @return true si l'outil a été lancé.
		 */
		inline bool Lancer(const NkOutilCli &o, const NkString &args, const NkString &entree, NkString &sortie, int32 &code, NkString &pourquoi) {
			const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
			const bool sansGeste = mut && NkString(mut) == "outil-sans-geste"; // CONTRE-EPREUVE : l'accord ignoré
			if (!sansGeste && !NkOutilCliAccorde(NkString(o.id))) {
				pourquoi = NkString("REFUS : « ") + o.nom + " » n'est lancé qu'après ton accord (« Utiliser cet outil »).";
				return false;
			}
			NkLanceurEntree f = NkConverseLanceurApp();
			if (!f) {
				pourquoi = "REFUS : cette application ne sait pas lancer un outil (aucun lanceur posé).";
				return false;
			}
			const NkString cmd = Executable(o) + (args.Empty() ? NkString() : NkString(" ") + args);
			++E().lancements;
			if (!f(cmd, entree.CStr(), entree.Length(), sortie, code)) {
				pourquoi = NkString("« ") + o.executable + " » n'a pas pu être lancé : est-il installé ?";
				return false;
			}
			return true;
		}
	} // namespace outilsdetail

	/**
	 * @brief Après l'accord, vérifie qu'un outil répond à « --version » (service outilVerifier du kit).
	 * Aucun fichier de l'outil n'est lu : sa connexion se vérifie au premier message, où son propre refus s'affiche.
	 * @param id l'identifiant de l'outil.
	 * @param version reçoit la version annoncée.
	 * @param pourquoi en cas d'échec, la raison.
	 * @return true si l'outil s'est lancé et a rendu 0.
	 */
	inline bool NkOutilCliVerifier(const NkString &id, NkString &version, NkString &pourquoi) {
		const NkOutilCli *o = NkOutilCliTrouver(id);
		if (!o) {
			pourquoi = "Outil inconnu.";
			return false;
		}
		NkString sortie;
		int32 code = -1;
		if (!outilsdetail::Lancer(*o, NkString("--version"), NkString(), sortie, code, pourquoi))
			return false;
		if (code != 0) {
			pourquoi = NkString("« ") + o->executable + " --version » a échoué : l'outil est-il installé ?";
			return false;
		}
		const usize fin = sortie.Find('\n');
		version = fin == NkString::npos ? sortie : sortie.SubStr(0, fin);
		return true;
	}

	/**
	 * @brief LE DORSAL : une conversation passe par l'outil choisi, avec SA connexion.
	 * @ingroup ConverseModule
	 */
	class NkConverseBackendOutilCli final : public NkIConverseBackend {
		public:
			NkString id; ///< l'outil (NkOutilsCli)
			int32 dernierCode = -1;

			bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
				out.success = false;
				out.text.Clear();
				const NkOutilCli *o = NkOutilCliTrouver(id);
				if (!o) {
					out.error = "REFUS : outil inconnu.";
					return false;
				}
				NkString invite;
				NkConverseBackendProcessus::EcrireRequete(req, invite);
				mDerniereInvite = invite; // les octets réellement partis chez le fournisseur, comptés par l'interface
				NkString args(o->args), entree;
				const usize trou = args.Find("{invite}");
				if (trou != NkString::npos) {
					NkString sur;
					if (!outilsdetail::ArgumentSur(invite, sur)) {
						out.error = NkString("REFUS : invite trop longue pour « ") + o->executable + " » (passée en argument, 6 000 caractères au plus).";
						return false;
					}
					args = args.SubStr(0, trou) + sur + args.SubStr(trou + 8u);
				} else {
					entree = invite;
				}
				NkString sortie, pourquoi;
				dernierCode = -1;
				if (!outilsdetail::Lancer(*o, args, entree, sortie, dernierCode, pourquoi)) {
					out.error = pourquoi;
					return false;
				}
				if (dernierCode != 0) {
					out.error = NkString("« ") + o->executable + " » a rendu une erreur (est-il connecté ? " + o->connexion + ") : " + sortie;
					return false;
				}
				out.text = sortie;
				out.success = !sortie.Empty();
				if (!out.success)
					out.error = "L'outil n'a rien répondu.";
				return out.success;
			}
			bool IsAvailable() const override {
				return NkOutilCliAccorde(id); // indisponible tant que l'utilisateur n'a rien accordé
			}
			const char *Name() const override {
				const NkOutilCli *o = NkOutilCliTrouver(id);
				return o ? o->nom : "outil";
			}
	};

} // namespace nkentseu::converse
