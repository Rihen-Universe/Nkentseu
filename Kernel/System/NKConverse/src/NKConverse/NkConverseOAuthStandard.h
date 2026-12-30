/**
 * @file NkConverseOAuthStandard.h
 * @brief OAuth 2 dans sa forme standard : échange de code (formulaire, PKCE) et connexion par code d'appareil.
 * @details OAUTH 2.0 « STANDARD » : LE CODE PAR LE NAVIGATEUR (RFC 6749 + PKCE RFC 7636) ET LE
 *          CODE D'APPAREIL (RFC 8628) (11/12/2026).
 *
 *          Demande (11/12) : « qu'on clique ça nous permet de générer un code à taper et valider ». OpenRouter a SA forme
 *          (NkConverseOAuth.h : JSON, une clé en retour) ; les autres parlent la forme standard, en formulaire :
 *            - le code du navigateur : POST <jeton> grant_type=authorization_code&code&redirect_uri&client_id&code_verifier
 *              -> {"access_token": ...} (Hugging Face, OpenAI « Sign in with ChatGPT », Google, Microsoft Entra) ;
 *            - le code d'appareil : POST <appareil> client_id&scope -> {device_code, user_code, verification_uri,
 *              verification_uri_complete?, interval, expires_in} ; puis POST <jeton>
 *              grant_type=urn:ietf:params:oauth:grant-type:device_code&device_code&client_id, jusqu'à la réponse :
 *              authorization_pending (attendre), slow_down (+5 s, RFC 8628 § 3.5), access_denied, expired_token, ou le jeton.
 *          Qui l'offre SANS inscrire notre application : personne parmi les grands (vérifié le
 *          11/12/2026). Ces fonctions servent donc « ton application OAuth » (l'utilisateur donne SON identifiant
 *          client) et, après accord, les fournisseurs inscrits.
 *          ⚠️ Le jeton, le code et le vérificateur ne sont JAMAIS journalisés ; `why` ne porte qu'un statut et un motif.
 *          Contre-épreuve du banc : NK_CONVERSE_MUTATION=appareil-sans-attente (« authorization_pending » pris pour un oui).
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEOAUTHSTANDARD_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEOAUTHSTANDARD_H__

#include "NKConverse/NkConverseOAuth.h"
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseLocalCallback.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @enum NkOAuthDeviceState
	 * @brief L'état d'un sondage du code d'appareil. Les valeurs sont celles de NkAiConnectionServices::deviceProbe.
	 */
	enum class NkOAuthDeviceState : uint8 {
		NK_OAuthDeviceState_Ready = 0, ///< l'utilisateur a accordé : le jeton est rendu
		NK_OAuthDeviceState_Pending,   ///< pas encore accordé : sonder plus tard
		NK_OAuthDeviceState_Slow_Down, ///< le serveur demande de sonder moins souvent
		NK_OAuthDeviceState_Refused,   ///< l'utilisateur a refusé
		NK_OAuthDeviceState_Expired,   ///< le code d'appareil a expiré
		NK_OAuthDeviceState_Error	   ///< une autre erreur (réseau, réponse illisible, refus du service)
	};

	namespace oauthstd {
		/**
		 * @fn Field
		 * @brief Ajoute « cle=valeur » à un corps de formulaire (application/x-www-form-urlencoded).
		 * Les caractères non réservés de la RFC 3986 restent intacts, les autres sont encodés en %XX ; un « & »
		 * sépare les champs.
		 * @param o le corps du formulaire, complété sur place.
		 * @param key le nom du champ (écrit tel quel).
		 * @param v la valeur, encodée.
		 */
		inline void Field(NkString &o, const char *key, const NkString &v) {
			static const char *hex = "0123456789ABCDEF";
			if (!o.Empty())
				o.PushBack('&');
			o.Append(key);
			o.PushBack('=');
			for (usize i = 0; i < v.Length(); ++i) {
				const uint8 c = static_cast<uint8>(v.CStr()[i]);
				const bool free = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
								  c == '-' || c == '_' || c == '.' || c == '~';
				if (free) {
					o.PushBack(static_cast<char>(c));
				} else {
					o.PushBack('%');
					o.PushBack(hex[c >> 4]);
					o.PushBack(hex[c & 15u]);
				}
			}
		}

		/**
		 * @fn Post
		 * @brief Envoie un formulaire en POST (délai 20 s) et demande une réponse JSON.
		 * Le corps est effacé de la mémoire après l'envoi : il porte un code ou un vérificateur.
		 * @param url l'adresse du service.
		 * @param body le corps du formulaire ; il est effacé au retour.
		 * @param res reçoit le statut, le corps et l'erreur de transport.
		 * @return true si le service a répondu (un statut HTTP quelconque, même une erreur).
		 */
		inline bool Post(const NkString &url, NkString &body, NkAIHttpResult &res) {
			NkAIHttpRequest rq;
			rq.post = true;
			rq.url = url;
			rq.timeoutMs = 20000u;
			rq.headers.PushBack({NkString("Content-Type"), NkString("application/x-www-form-urlencoded")});
			rq.headers.PushBack({NkString("Accept"), NkString("application/json")});
			rq.body = body;
			const bool joined = NkAIHttp(rq, res);
			oauthdetail::Clear(rq.body);
			oauthdetail::Clear(body);
			return joined && res.status != 0u;
		}

		/**
		 * @fn Status
		 * @brief Écrit un statut HTTP en décimal.
		 * @param s le statut.
		 * @return le texte décimal du statut.
		 */
		inline NkString Status(uint32 s) {
			return callbackdetail::Number(s);
		}
	} // namespace oauthstd

	/**
	 * @fn NkOAuthExchangeCodeStandard
	 * @brief Échange le code reçu du navigateur contre un jeton d'accès, dans la forme OAuth 2 standard (formulaire,
	 *        PKCE).
	 * @param tokenAddress l'adresse du service qui délivre le jeton.
	 * @param code le code d'autorisation reçu par le retour local.
	 * @param checker le vérificateur PKCE dont le défi a été envoyé dans la demande d'autorisation.
	 * @param redirectAddress l'adresse de retour, la même que dans la demande d'autorisation (vide : non envoyée).
	 * @param clientId l'identifiant public de l'application auprès du fournisseur.
	 * @param token reçoit le jeton d'accès (champ « access_token ») : à ranger au coffre, puis à effacer.
	 * @param why en cas d'échec, la raison (service muet, statut et erreur du service, réponse sans jeton).
	 * @return true si un jeton a été reçu.
	 */
	inline bool NkOAuthExchangeCodeStandard(const NkString &tokenAddress, const NkString &code, const NkString &checker,
											const NkString &redirectAddress, const NkString &clientId, NkString &token,
											NkString &why) {
		NkString body;
		oauthstd::Field(body, "grant_type", NkString("authorization_code"));
		oauthstd::Field(body, "code", code);
		if (!redirectAddress.Empty())
			oauthstd::Field(body, "redirect_uri", redirectAddress);
		oauthstd::Field(body, "client_id", clientId);
		oauthstd::Field(body, "code_verifier", checker);
		NkAIHttpResult res;
		if (!oauthstd::Post(tokenAddress, body, res)) {
			why = NkString("Le service ne répond pas : ") + res.error;
			return false;
		}
		NkJsonDoc d;
		const bool read = d.Read(res.body);
		oauthdetail::Clear(res.body);
		if (res.status != 200u || !read) {
			const NkString e = read ? d.TextOf(d.Root(), "error") : NkString();
			why = NkString("Code refusé par le service (statut ") + oauthstd::Status(res.status) +
				  (e.Empty() ? "" : ", ") + e + ").";
			return false;
		}
		token = d.TextOf(d.Root(), "access_token");
		if (token.Empty()) {
			why = "Réponse sans jeton d'accès.";
			return false;
		}
		return true;
	}

	/**
	 * @fn NkOAuthDeviceRequest
	 * @brief Connexion par code d'appareil, première étape : demande un code que l'utilisateur tapera sur une page.
	 * Seul le code d'appareil est secret : il reste en mémoire et ne s'affiche jamais.
	 * @param deviceAddress l'adresse du service qui délivre les codes d'appareil.
	 * @param clientId l'identifiant public de l'application auprès du fournisseur.
	 * @param scope les droits demandés (champ « scope ») ; vide : non envoyé.
	 * @param deviceCode reçoit le code d'appareil, à donner ensuite à NkOAuthDeviceProbe.
	 * @param userCode reçoit le code à montrer à l'utilisateur.
	 * @param pageAddress reçoit l'adresse de la page où taper le code.
	 * @param fullPageAddress reçoit l'adresse de la page avec le code déjà rempli, si le service la donne.
	 * @param intervalS reçoit l'intervalle entre deux sondages, en secondes (5 par défaut, 1 au moins).
	 * @param expiresInS reçoit la durée de vie du code, en secondes (900 par défaut, 1 au moins).
	 * @param why en cas d'échec, la raison.
	 * @return true si les trois champs utiles (code d'appareil, code utilisateur, page) sont arrivés.
	 */
	inline bool NkOAuthDeviceRequest(const NkString &deviceAddress, const NkString &clientId, const NkString &scope,
									 NkString &deviceCode, NkString &userCode, NkString &pageAddress,
									 NkString &fullPageAddress, uint32 &intervalS, uint32 &expiresInS, NkString &why) {
		NkString body;
		oauthstd::Field(body, "client_id", clientId);
		if (!scope.Empty())
			oauthstd::Field(body, "scope", scope);
		NkAIHttpResult res;
		if (!oauthstd::Post(deviceAddress, body, res)) {
			why = NkString("Le service ne répond pas : ") + res.error;
			return false;
		}
		NkJsonDoc d;
		const bool read = d.Read(res.body);
		oauthdetail::Clear(res.body); // le code d'appareil y était
		if (res.status != 200u || !read) {
			why = NkString("Demande de code refusée (statut ") + oauthstd::Status(res.status) + ").";
			return false;
		}
		const int32 r = d.Root();
		deviceCode = d.TextOf(r, "device_code");
		userCode = d.TextOf(r, "user_code");
		pageAddress = d.TextOf(r, "verification_uri");
		if (pageAddress.Empty())
			pageAddress = d.TextOf(r, "verification_url"); // l'ancienne orthographe de Google
		fullPageAddress = d.TextOf(r, "verification_uri_complete");
		const double iv = d.Number(d.Member(r, "interval"), 5.0);
		const double ex = d.Number(d.Member(r, "expires_in"), 900.0);
		intervalS = iv < 1.0 ? 1u : static_cast<uint32>(iv);
		expiresInS = ex < 1.0 ? 1u : static_cast<uint32>(ex);
		if (deviceCode.Empty() || userCode.Empty() || pageAddress.Empty()) {
			oauthdetail::Clear(deviceCode);
			why = "Réponse incomplète : il manque le code ou l'adresse de la page.";
			return false;
		}
		return true;
	}

	/**
	 * @fn NkOAuthDeviceProbe
	 * @brief Connexion par code d'appareil, deuxième étape : un seul sondage du service.
	 * @param tokenAddress l'adresse du service qui délivre le jeton.
	 * @param clientId l'identifiant public de l'application.
	 * @param deviceCode le code rendu par NkOAuthDeviceRequest.
	 * @param token reçoit le jeton d'accès quand l'utilisateur a accepté.
	 * @param why en cas d'échec, la raison.
	 * @return l'état : prêt (jeton reçu), en attente, ralentir, refusé, expiré ou erreur.
	 * @note L'appelant attend intervalS entre deux sondages, et 5 s de plus après NK_OAuthDeviceState_Slow_Down.
	 */
	inline NkOAuthDeviceState NkOAuthDeviceProbe(const NkString &tokenAddress, const NkString &clientId,
												 const NkString &deviceCode, NkString &token, NkString &why) {
		NkString body;
		oauthstd::Field(body, "grant_type", NkString("urn:ietf:params:oauth:grant-type:device_code"));
		oauthstd::Field(body, "device_code", deviceCode);
		oauthstd::Field(body, "client_id", clientId);
		NkAIHttpResult res;
		if (!oauthstd::Post(tokenAddress, body, res)) {
			why = NkString("Le service ne répond pas : ") + res.error;
			return NkOAuthDeviceState::NK_OAuthDeviceState_Error;
		}
		NkJsonDoc d;
		const bool read = d.Read(res.body);
		oauthdetail::Clear(res.body);
		if (!read) {
			why = NkString("Réponse illisible (statut ") + oauthstd::Status(res.status) + ").";
			return NkOAuthDeviceState::NK_OAuthDeviceState_Error;
		}
		const NkString e = d.TextOf(d.Root(), "error");
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		if (e == "authorization_pending") {
			if (mut && NkString(mut) == "appareil-sans-attente") // CONTRE-EPREUVE : l'attente prise pour un oui
				return NkOAuthDeviceState::NK_OAuthDeviceState_Ready;
			return NkOAuthDeviceState::NK_OAuthDeviceState_Pending;
		}
		if (e == "slow_down")
			return NkOAuthDeviceState::NK_OAuthDeviceState_Slow_Down;
		if (e == "access_denied") {
			why = "Tu as refusé la connexion sur la page.";
			return NkOAuthDeviceState::NK_OAuthDeviceState_Refused;
		}
		if (e == "expired_token") {
			why = "Le code a expiré : recommence.";
			return NkOAuthDeviceState::NK_OAuthDeviceState_Expired;
		}
		if (!e.Empty() || res.status != 200u) {
			why = NkString("Refus du service (statut ") + oauthstd::Status(res.status) + (e.Empty() ? "" : ", ") + e +
				  ").";
			return NkOAuthDeviceState::NK_OAuthDeviceState_Error;
		}
		token = d.TextOf(d.Root(), "access_token");
		if (token.Empty()) {
			why = "Réponse sans jeton d'accès.";
			return NkOAuthDeviceState::NK_OAuthDeviceState_Error;
		}
		return NkOAuthDeviceState::NK_OAuthDeviceState_Ready;
	}

	/**
	 * @fn NkOAuthDeviceProbeKit
	 * @brief NkOAuthDeviceProbe sous la forme qu'attend le kit (NkAiConnectionServices::deviceProbe).
	 * @param tokenAddress l'adresse du service qui délivre le jeton.
	 * @param clientId l'identifiant public de l'application.
	 * @param deviceCode le code rendu par NkOAuthDeviceRequest.
	 * @param token reçoit le jeton d'accès quand l'utilisateur a accepté.
	 * @param why en cas d'échec, la raison.
	 * @return l'état de NkOAuthDeviceState, converti en entier.
	 */
	inline uint8 NkOAuthDeviceProbeKit(const NkString &tokenAddress, const NkString &clientId,
									   const NkString &deviceCode, NkString &token, NkString &why) {
		return static_cast<uint8>(NkOAuthDeviceProbe(tokenAddress, clientId, deviceCode, token, why));
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEOAUTHSTANDARD_H__
