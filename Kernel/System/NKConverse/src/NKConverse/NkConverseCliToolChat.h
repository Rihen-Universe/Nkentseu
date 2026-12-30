/**
 * @file NkConverseCliToolChat.h
 * @brief Un tour d'agent par l'outil officiel déjà connecté, rendu sous la forme commune NkAIResponse (29/12/2026).
 * @details Demande (28/12) : « oui l'outil officiel connecté dans le terminal dans tout nos outils qui utilise le
 *          panneau IA. »
 *          CE QUE FAIT CE FICHIER : il donne à la boucle d'agent (NKAgency, et tout hote de NkAIChat) la même forme de
 *          réponse que les autres fournisseurs (NkAIResponse), en passant par NkConverseBackendCliTool. La requête est
 *          transcrite comme pour les dorsaux à réponse entière (NkAITranscription) ; l'outil est lancé en réponse
 *          seule, SES outils retirés (« --tools "" ») : il n'exécute rien. Les blocs <outil> qu'il écrit reviennent à
 *          l'HOTE (NkAIToolsFromText), qui les juge, les fait valider et les exécute comme pour un modèle sans appel
 *          d'outils natif.
 *          CE QU'IL NE FAIT PAS : il ne fabrique aucun signal. Une erreur de l'outil n'est pas déguisée en code HTTP :
 *          la fin du tour est dite par NkCliToolChatEnd. Les jetons sont ceux que l'outil a comptés, ou une estimation
 *          MARQUÉE (NkCliToolChatUsage::measured faux).
 *          L'hote appelle NkAICliToolChat directement : NkAIChat n'a pas de genre « outil officiel » (un genre neuf
 *          changerait chaque aiguillage sur NkProviderKind, jusque dans UnkenyEditor ; à faire seulement si un
 *          deuxième hote en a besoin).
 *          Contre-épreuves (NK_CONVERSE_MUTATION) : verbes-perdus (les blocs <outil> ne reviennent pas à l'hote),
 *          limite-tue (une erreur du service est dite « panne »), plus celles du dorsal (NkConverseCliTools.h).
 *          EN: one agent turn through the official tool already signed in, as a common NkAIResponse.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLCHAT_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLCHAT_H__
#include "NKConverse/NkConverseCliTools.h"
#include "NKConverse/NkConverseProviders.h"

namespace nkentseu::converse {

	/**
	 * @enum NkCliToolChatEnd
	 * @brief Comment le tour a fini, sans rien déguiser.
	 */
	enum class NkCliToolChatEnd : nkentseu::uint8 {
		NK_CliToolChatEnd_Ok = 0,		 ///< le tour a fini normalement
		NK_CliToolChatEnd_Refused,		 ///< pas d'accord (« Utiliser cet outil »), ou aucun lanceur : rien n'est parti
		NK_CliToolChatEnd_Tool_Failed,	 ///< l'outil n'a pas pu partir, ou a rendu un code d'erreur
		NK_CliToolChatEnd_Service_Error, ///< le service a refusé (« is_error » : connexion ou LIMITE)
		NK_CliToolChatEnd_Stopped,		 ///< « Arrêter »
		NK_CliToolChatEnd_Timeout,		 ///< le délai de garde
		NK_CliToolChatEnd_Empty			 ///< l'outil a fini sans rien écrire
	};

	/**
	 * @struct NkCliToolChatUsage
	 * @brief Les jetons du tour et la façon dont il a fini.
	 */
	struct NkCliToolChatUsage {
			nkentseu::int64 inputTokens = 0;  ///< les jetons d'entrée du tour
			nkentseu::int64 outputTokens = 0; ///< les jetons de sortie du tour
			bool measured = false; ///< vrai : comptés par l'outil ; faux : une estimation, à écrire « estimé »
			NkCliToolChatEnd end = NkCliToolChatEnd::NK_CliToolChatEnd_Refused; ///< comment le tour a fini

			/// @brief Vrai si l'hote peut suivre la conduite « limite » de l'agent (basculer sur son secours, attendre) :
			/// seulement quand c'est le SERVICE qui a refusé. Un outil absent, non connecté ou arrêté n'est pas une
			/// limite.
			bool MayBeLimit() const {
				return end == NkCliToolChatEnd::NK_CliToolChatEnd_Service_Error;
			}
	};

	namespace clitoolchatdetail {
		inline bool CancelAsked(void *atomic) {
			const nkentseu::NkAtomicBool *c = static_cast<const nkentseu::NkAtomicBool *>(atomic);
			return c != nullptr && c->Load();
		}
	} // namespace clitoolchatdetail

	/**
	 * @fn NkAICliToolChat
	 * @brief Un tour par l'outil officiel `toolId` ; bloquante, elle s'appelle sur un fil de travail comme NkAIChat.
	 * @param toolId l'identifiant de l'outil (NkCliTools).
	 * @param q la requête (messages, outils décrits au format texte par l'hote).
	 * @param resp reçoit le texte, les appels <outil> lus dans le texte, les jetons, le diagnostic.
	 * @param usage reçoit les jetons, s'ils sont mesurés, et la fin du tour.
	 * @param cancel s'il n'est pas nul, l'arrêt demandé par l'hote : l'outil lancé est tué.
	 * @param timeoutMs le délai de garde du tour.
	 * @return true si l'outil a répondu.
	 */
	inline bool NkAICliToolChat(const NkString &toolId, const NkAIRequest &q, NkAIResponse &resp,
								NkCliToolChatUsage &usage, const nkentseu::NkAtomicBool *cancel = nullptr,
								nkentseu::int32 timeoutMs = 300000) {
		resp = NkAIResponse();
		usage = NkCliToolChatUsage();
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		const NkString mutation(mut ? mut : "");
		NkConverseBackendCliTool b;
		b.id = toolId;
		b.timeoutMs = timeoutMs;
		if (cancel != nullptr) {
			b.externalStop = &clitoolchatdetail::CancelAsked;
			b.externalStopContext = const_cast<nkentseu::NkAtomicBool *>(cancel);
		}
		const nkentseu::uint32 before = NkCliToolLaunches();
		NkConverseRequest req;
		req.prompt = NkAITranscription(q);
		NkConverseReply out;
		const bool ok = b.Complete(req, out);
		resp.sentBody = b.LastPrompt();
		usage.inputTokens = b.lastInputTokens;
		usage.outputTokens = b.lastOutputTokens;
		usage.measured = b.lastTokensMeasured;
		if (!ok) {
			resp.error = out.error;
			// CONTRE-ÉPREUVE (limite-tue) : l'erreur du service est dite « panne »
			const bool serviceError = b.lastServiceError && mutation != "limite-tue";
			if (b.lastEnd == 1u) {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Stopped;
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_Cancelled;
			} else if (b.lastEnd == 2u) {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Timeout;
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_Timeout;
			} else if (NkCliToolLaunches() == before) {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Refused; // rien n'est parti
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
			} else if (serviceError) {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Service_Error;
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_Error;
			} else if (b.lastCode == 0 && !b.lastServiceError) {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Empty;
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_Unreadable;
			} else {
				usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Tool_Failed;
				resp.diag = NkAIDiagnosis::NK_AIDiagnosis_No_Transport;
			}
			return false;
		}
		usage.end = NkCliToolChatEnd::NK_CliToolChatEnd_Ok;
		resp.text = out.text;
		// les blocs <outil> écrits par le modèle REVIENNENT À L'HOTE : l'outil officiel n'a rien exécuté
		if (mutation != "verbes-perdus")
			NkAIToolsFromText(out.text, resp.calls);
		resp.inputTokens = static_cast<nkentseu::uint64>(usage.inputTokens);
		resp.outputTokens = static_cast<nkentseu::uint64>(usage.outputTokens);
		resp.ok = true;
		resp.diag = NkAIDiagnosis::NK_AIDiagnosis_OK;
		return true;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECLITOOLCHAT_H__
