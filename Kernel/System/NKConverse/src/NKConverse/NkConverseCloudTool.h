/**
 * @file NkConverseCloudTool.h
 * @brief Les grands nuages SANS CLÉ, par leur outil officiel déjà connecté (« az » de Microsoft Azure, « gcloud » de
 *        Google Cloud) : un jeton court, demandé à l'outil au moment d'envoyer.
 * @details Demande de Rodolf (30/12/2026) : « claude et les autre peuvent se connecter avec ou sans cles d'api je vous
 *          toutes les methodes supporter par chaque entreprise dia. » Relevé des méthodes :
 *          Tests/agents_14-10/connexion-ia-4/RELEVE_METHODES.md (pages officielles lues le 30/12/2026).
 *
 *          CE QUI EST PERMIS, ET COMMENT (pages officielles du 30/12/2026) :
 *            - Claude sur Microsoft Foundry, et OpenAI sur Azure, par Entra ID : « Authorization: Bearer $(az account
 *              get-access-token --resource https://ai.azure.com --query accessToken -o tsv) »
 *              (platform.claude.com/docs/en/build-with-claude/claude-in-microsoft-foundry, § Microsoft Entra
 *              authentication ; learn.microsoft.com, OpenAI sur Azure, portée https://ai.azure.com/.default) ;
 *            - Gemini sur Vertex AI (point d'accès compatible OpenAI) : « Authorization: Bearer $(gcloud auth
 *              print-access-token) » (docs.cloud.google.com/vertex-ai/generative-ai/docs/migrate/openai/examples ;
 *              jeton d'une heure).
 *
 *          LE CHEMIN, LE MÊME QUE CELUI DE « ant » (NkConverseAnt.h) :
 *            - l'utilisateur connecte l'outil LUI-MÊME, dans SON terminal (« az login », « gcloud auth login ») : nos
 *              logiciels ne lancent jamais cette connexion et ne lisent aucun fichier de l'outil ;
 *            - à chaque envoi, l'application demande un jeton court (NkCloudToolToken) ; l'outil le renouvelle lui-même ;
 *            - le jeton passe par un TUYAU (le lanceur posé par l'application, NkConverseAppLauncher) : jamais par un
 *              fichier, jamais dans un journal, jamais au coffre ; qui le reçoit l'efface (octets à zéro) après usage.
 *          L'EXÉCUTABLE : sous Windows, l'outil officiel est un script (« az.cmd », « gcloud.cmd ») ; ailleurs, « az » et
 *          « gcloud » du PATH. BANC : NK_AZ et NK_GCLOUD désignent un FAUX outil (un script du banc), jamais le vrai.
 *          Rien n'est installé : absent, la raison le dit avec la page d'installation officielle.
 *          CONTRE-ÉPREUVES (NK_BANC_NUAGE_MUTATION) : « portee-ancienne » (az demande l'ancienne ressource
 *          cognitiveservices) et « gcloud-adc » (gcloud demande le jeton des identifiants par défaut) : le faux outil
 *          refuse, le banc doit rougir.
 *          EN: keyless cloud access through the official, already signed-in cloud CLI (short-lived bearer token).
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSECLOUDTOOL_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSECLOUDTOOL_H__

#include "NKConverse/NkConverseAnt.h" // antdetail::Clear, IsBlank, LooksLikeToken, Showable ; NkConverseAppLauncher
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @struct NkCloudToolSpec
	 * @brief Un outil officiel d'un grand nuage : comment le trouver, comment lui demander un jeton court, comment
	 *        l'utilisateur le connecte.
	 */
	struct NkCloudToolSpec {
			const char *id;			  ///< stable : « az », « gcloud »
			const char *name;		  ///< ce qui s'affiche : « Azure CLI », « Google Cloud CLI »
			const char *fakeVariable; ///< la variable d'un banc qui désigne un FAUX outil : « NK_AZ », « NK_GCLOUD »
			const char *baseName;	  ///< le nom de l'exécutable sans extension : « az », « gcloud »
			const char *tokenArgs;	  ///< les arguments qui écrivent le jeton seul sur la sortie
			const char *loginCommand; ///< ce que l'utilisateur tape dans SON terminal pour se connecter
			const char *installPage;  ///< la page d'installation officielle
	};

	namespace clouddetail {
		/**
		 * @fn Specs
		 * @brief La table des outils connus, dans un ordre stable.
		 * @param n reçoit le nombre d'outils.
		 * @return un tableau statique (ne pas libérer).
		 */
		inline const NkCloudToolSpec *Specs(int32 &n) {
			static const NkCloudToolSpec k[] = {
				{"az", "Azure CLI", "NK_AZ", "az",
				 "account get-access-token --resource https://ai.azure.com --query accessToken -o tsv", "az login",
				 "https://learn.microsoft.com/cli/azure/install-azure-cli"},
				{"gcloud", "Google Cloud CLI", "NK_GCLOUD", "gcloud", "auth print-access-token", "gcloud auth login",
				 "https://cloud.google.com/sdk/docs/install"},
			};
			n = static_cast<int32>(sizeof(k) / sizeof(k[0]));
			return k;
		}

		/**
		 * @fn Mutation
		 * @brief Dit si la contre-épreuve `name` est demandée (NK_BANC_NUAGE_MUTATION).
		 * @param name le nom de la contre-épreuve.
		 * @return true si elle est demandée.
		 */
		inline bool Mutation(const char *name) {
			const char *m = env::GetEnvVar("NK_BANC_NUAGE_MUTATION");
			return m != nullptr && NkString(m) == name;
		}

		/**
		 * @fn TokenArgs
		 * @brief Les arguments de la demande de jeton, contre-épreuves comprises.
		 * @param spec l'outil.
		 * @return les arguments à placer après l'exécutable.
		 */
		inline NkString TokenArgs(const NkCloudToolSpec &spec) {
			const NkString id(spec.id);
			// CONTRE-ÉPREUVE portee-ancienne : la ressource d'avant (cognitiveservices), que le relevé écarte
			if (id == "az" && Mutation("portee-ancienne"))
				return NkString(
					"account get-access-token --resource https://cognitiveservices.azure.com --query accessToken -o tsv");
			// CONTRE-ÉPREUVE gcloud-adc : le jeton des identifiants par défaut, qui n'est pas celui de la page
			if (id == "gcloud" && Mutation("gcloud-adc"))
				return NkString("auth application-default print-access-token");
			return NkString(spec.tokenArgs);
		}

		/**
		 * @fn Resolve
		 * @brief Trouve l'outil : sa variable de banc d'abord, sinon le PATH.
		 * @param spec l'outil cherché.
		 * @param cmd reçoit le chemin de l'outil, entre guillemets.
		 * @param why en cas d'échec, la raison (avec la page d'installation officielle).
		 * @return true si l'outil est trouvé.
		 */
		inline bool Resolve(const NkCloudToolSpec &spec, NkString &cmd, NkString &why) {
			const char *fake = env::GetEnvVar(spec.fakeVariable);
			if (fake != nullptr && fake[0] != 0) {
				if (!NkFile::Exists(fake)) {
					why = NkString(spec.fakeVariable) + " ne désigne aucun fichier : " + fake;
					return false;
				}
				cmd = NkString("\"") + fake + "\"";
				return true;
			}
			const char *path = env::GetEnvVar("PATH");
			const NkString p(path ? path : "");
#if defined(_WIN32)
			const char sep = ';';
			// l'outil officiel est un script sous Windows (az.cmd, gcloud.cmd) ; un .exe est accepté aussi
			const char *extensions[3] = {".cmd", ".exe", ".bat"};
			const int32 nExtensions = 3;
#else
			const char sep = ':';
			const char *extensions[1] = {""};
			const int32 nExtensions = 1;
#endif
			usize a = 0;
			while (a <= p.Length() && !p.Empty()) {
				usize f = p.Find(sep, a);
				if (f == NkString::npos)
					f = p.Length();
				NkString d = p.SubStr(a, f - a);
				a = f + 1;
				if (d.Length() >= 2u && d.CStr()[0] == '"' && d.CStr()[d.Length() - 1] == '"')
					d = d.SubStr(1, d.Length() - 2);
				if (d.Empty())
					continue;
				for (int32 k = 0; k < nExtensions; ++k) {
					const NkString c = d + "/" + spec.baseName + extensions[k];
					if (NkFile::Exists(c.CStr())) {
						cmd = NkString("\"") + c + "\"";
						return true;
					}
				}
			}
			why = NkString("« ") + spec.baseName + " » est introuvable : installe " + spec.name + " (" +
				  spec.installPage + "), puis « " + spec.loginCommand + " » dans ton terminal";
			return false;
		}
	} // namespace clouddetail

	/**
	 * @fn NkCloudToolFind
	 * @brief L'outil officiel d'un nuage, par son identifiant.
	 * @param id « az » ou « gcloud ».
	 * @return l'outil, ou nullptr s'il n'est pas connu.
	 */
	inline const NkCloudToolSpec *NkCloudToolFind(const NkString &id) {
		int32 n = 0;
		const NkCloudToolSpec *k = clouddetail::Specs(n);
		for (int32 i = 0; i < n; ++i)
			if (id == k[i].id)
				return &k[i];
		return nullptr;
	}

	/**
	 * @fn NkCloudToolToken
	 * @brief Demande à l'outil officiel d'un nuage un jeton court, à envoyer en « Authorization: Bearer ».
	 * @param toolId « az » ou « gcloud ».
	 * @param token vidé, puis reçoit le jeton quand tout va bien ; l'appelant l'efface dès qu'il a servi.
	 * @param why en cas d'échec, la raison (jamais une ligne qui ressemble à un jeton).
	 * @return 0 prêt, 1 pas connecté (ou plus connecté : l'utilisateur tape la commande de connexion dans son
	 *         terminal), 2 outil introuvable, 4 aucun lanceur posé par l'application, 5 outil inconnu.
	 * @note Le jeton ne passe par aucun fichier ; rien n'est lancé sans un geste (un envoi, une vérification).
	 */
	inline uint8 NkCloudToolToken(const NkString &toolId, NkString &token, NkString &why) {
		antdetail::Clear(token);
		const NkCloudToolSpec *spec = NkCloudToolFind(toolId);
		if (spec == nullptr) {
			why = NkString("outil de nuage inconnu : ") + toolId;
			return 5u;
		}
		NkString cmd;
		if (!clouddetail::Resolve(*spec, cmd, why))
			return 2u;
		NkLauncherEntry f = NkConverseAppLauncher();
		if (!f) {
			why = "cette application ne sait pas lancer un outil (aucun lanceur posé)";
			return 4u;
		}
		NkString output;
		int32 code = -1;
		if (!f(cmd + " " + clouddetail::TokenArgs(*spec), "", 0u, output, code)) {
			why = NkString("« ") + spec->baseName + " » n'a pas pu être lancé";
			return 2u;
		}
		// le jeton est seul sur la sortie : les blancs de tête et de queue (dont la fin de ligne) sont retirés
		NkString t = output;
		while (!t.Empty() && antdetail::IsBlank(t.CStr()[t.Length() - 1]))
			t.PopBack();
		usize a = 0;
		while (a < t.Length() && antdetail::IsBlank(t.CStr()[a]))
			++a;
		NkString s = t.SubStr(a);
		antdetail::Clear(t);
		uint8 r = 1u;
		if (code == 9009 || code == 127) {
			r = 2u;
			why = NkString("« ") + spec->baseName + " » est introuvable";
		} else if (code == 0 && antdetail::LooksLikeToken(s)) {
			token = s;
			r = 0u;
		} else {
			const NkString m = antdetail::Showable(s);
			why = (m.Empty() ? NkString::Format("« %s » n'a rendu aucun jeton (code %d)", spec->baseName, code) : m) +
				  " ; connecte-le dans ton terminal : « " + spec->loginCommand + " »";
		}
		antdetail::Clear(s);
		antdetail::Clear(output);
		return r;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSECLOUDTOOL_H__
