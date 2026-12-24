#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseOAuthStandard.h — OAUTH 2.0 « STANDARD » : LE CODE PAR LE NAVIGATEUR (RFC 6749 + PKCE RFC 7636) ET LE
// CODE D'APPAREIL (RFC 8628) (11/12/2026, connexion-ia-3).
//
// Rodolf (11/12) : « qu'on clique ça nous permet de générer un code à taper et valider ». OpenRouter a SA forme
// (NkConverseOAuth.h : JSON, une clé en retour) ; les autres parlent la forme standard, en formulaire :
//   - le code du navigateur : POST <jeton> grant_type=authorization_code&code&redirect_uri&client_id&code_verifier
//     -> {"access_token": ...} (Hugging Face, OpenAI « Sign in with ChatGPT », Google, Microsoft Entra) ;
//   - le code d'appareil : POST <appareil> client_id&scope -> {device_code, user_code, verification_uri,
//     verification_uri_complete?, interval, expires_in} ; puis POST <jeton>
//     grant_type=urn:ietf:params:oauth:grant-type:device_code&device_code&client_id, jusqu'à la réponse :
//     authorization_pending (attendre), slow_down (+5 s, RFC 8628 § 3.5), access_denied, expired_token, ou le jeton.
// Qui l'offre SANS inscrire notre application : personne parmi les grands (vérifié le 11/12 ; tableau dans
// Tests/agents_14-10/ETAT_connexion-ia-3.md). Ces fonctions servent donc « ton application OAuth » (l'utilisateur
// donne SON identifiant client) et, au oui de Rodolf, les fournisseurs inscrits.
// ⚠️ Le jeton, le code et le vérificateur ne sont JAMAIS journalisés ; `pourquoi` ne porte qu'un statut et un motif.
// Contre-épreuve du banc : NK_CONVERSE_MUTATION=appareil-sans-attente (« authorization_pending » pris pour un oui).
// =============================================================================

/**
 * @file NkConverseOAuthStandard.h
 * @brief OAuth 2 dans sa forme standard : échange de code (formulaire, PKCE) et connexion par code d'appareil.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverseOAuth.h"
#include "NKConverse/NkConverseJson.h"
#include "NKConverse/NkConverseRetourLocal.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @brief L'état d'un sondage du code d'appareil. Les valeurs sont celles de NkAiConnexionServices::appareilSonder.
	 */
	enum class NkOAuthEtatAppareil : uint8 { NK_PRET = 0, NK_ATTENTE, NK_RALENTIR, NK_REFUSE, NK_EXPIRE, NK_ERREUR };

	namespace oauthstd {
		/**
		 * @brief Ajoute « cle=valeur » à un corps de formulaire (application/x-www-form-urlencoded).
		 * Les caractères non réservés de la RFC 3986 restent intacts, les autres sont encodés en %XX ; un « & »
		 * sépare les champs.
		 * @param o le corps du formulaire, complété sur place.
		 * @param cle le nom du champ (écrit tel quel).
		 * @param v la valeur, encodée.
		 */
		inline void Champ(NkString &o, const char *cle, const NkString &v) {
			static const char *hex = "0123456789ABCDEF";
			if (!o.Empty())
				o.PushBack('&');
			o.Append(cle);
			o.PushBack('=');
			for (usize i = 0; i < v.Length(); ++i) {
				const uint8 c = static_cast<uint8>(v.CStr()[i]);
				const bool libre = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
								   c == '.' || c == '~';
				if (libre) {
					o.PushBack(static_cast<char>(c));
				} else {
					o.PushBack('%');
					o.PushBack(hex[c >> 4]);
					o.PushBack(hex[c & 15u]);
				}
			}
		}
		/**
		 * @brief Envoie un formulaire en POST (délai 20 s) et demande une réponse JSON.
		 * Le corps est effacé de la mémoire après l'envoi : il porte un code ou un vérificateur.
		 * @param url l'adresse du service.
		 * @param corps le corps du formulaire ; il est effacé au retour.
		 * @param res reçoit le statut, le corps et l'erreur de transport.
		 * @return true si le service a répondu (un statut HTTP quelconque, même une erreur).
		 */
		inline bool Poster(const NkString &url, NkString &corps, NkResultatHttpIA &res) {
			NkRequeteHttpIA rq;
			rq.post = true;
			rq.url = url;
			rq.delaiMs = 20000u;
			rq.entetes.PushBack({NkString("Content-Type"), NkString("application/x-www-form-urlencoded")});
			rq.entetes.PushBack({NkString("Accept"), NkString("application/json")});
			rq.corps = corps;
			const bool joint = NkHttpIA(rq, res);
			oauthdetail::Effacer(rq.corps);
			oauthdetail::Effacer(corps);
			return joint && res.statut != 0u;
		}
		/**
		 * @brief Écrit un statut HTTP en décimal.
		 * @param s le statut.
		 * @return le texte décimal du statut.
		 */
		inline NkString Statut(uint32 s) {
			return retourdetail::Nombre(s);
		}
	} // namespace oauthstd

	/**
	 * @brief Échange le code reçu du navigateur contre un jeton d'accès, dans la forme OAuth 2 standard (formulaire,
	 *        PKCE).
	 * @param adresseJeton l'adresse du service qui délivre le jeton.
	 * @param code le code d'autorisation reçu par le retour local.
	 * @param verificateur le vérificateur PKCE dont le défi a été envoyé dans la demande d'autorisation.
	 * @param adresseRetour l'adresse de retour, la même que dans la demande d'autorisation (vide : non envoyée).
	 * @param clientId l'identifiant public de l'application auprès du fournisseur.
	 * @param jeton reçoit le jeton d'accès (champ « access_token ») : à ranger au coffre, puis à effacer.
	 * @param pourquoi en cas d'échec, la raison (service muet, statut et erreur du service, réponse sans jeton).
	 * @return true si un jeton a été reçu.
	 */
	inline bool NkOAuthEchangerCodeStandard(const NkString &adresseJeton, const NkString &code, const NkString &verificateur,
											const NkString &adresseRetour, const NkString &clientId, NkString &jeton, NkString &pourquoi) {
		NkString corps;
		oauthstd::Champ(corps, "grant_type", NkString("authorization_code"));
		oauthstd::Champ(corps, "code", code);
		if (!adresseRetour.Empty())
			oauthstd::Champ(corps, "redirect_uri", adresseRetour);
		oauthstd::Champ(corps, "client_id", clientId);
		oauthstd::Champ(corps, "code_verifier", verificateur);
		NkResultatHttpIA res;
		if (!oauthstd::Poster(adresseJeton, corps, res)) {
			pourquoi = NkString("Le service ne répond pas : ") + res.erreur;
			return false;
		}
		NkJsonDoc d;
		const bool lu = d.Lire(res.corps);
		oauthdetail::Effacer(res.corps);
		if (res.statut != 200u || !lu) {
			const NkString e = lu ? d.TexteDe(d.Racine(), "error") : NkString();
			pourquoi = NkString("Code refusé par le service (statut ") + oauthstd::Statut(res.statut) + (e.Empty() ? "" : ", ") + e + ").";
			return false;
		}
		jeton = d.TexteDe(d.Racine(), "access_token");
		if (jeton.Empty()) {
			pourquoi = "Réponse sans jeton d'accès.";
			return false;
		}
		return true;
	}

	/**
	 * @brief Connexion par code d'appareil, première étape : demande un code que l'utilisateur tapera sur une page.
	 * Seul le code d'appareil est secret : il reste en mémoire et ne s'affiche jamais.
	 * @param adresseAppareil l'adresse du service qui délivre les codes d'appareil.
	 * @param clientId l'identifiant public de l'application auprès du fournisseur.
	 * @param portee les droits demandés (champ « scope ») ; vide : non envoyé.
	 * @param codeAppareil reçoit le code d'appareil, à donner ensuite à NkOAuthAppareilSonder.
	 * @param codeUtilisateur reçoit le code à montrer à l'utilisateur.
	 * @param adressePage reçoit l'adresse de la page où taper le code.
	 * @param adressePageComplete reçoit l'adresse de la page avec le code déjà rempli, si le service la donne.
	 * @param intervalleS reçoit l'intervalle entre deux sondages, en secondes (5 par défaut, 1 au moins).
	 * @param expireS reçoit la durée de vie du code, en secondes (900 par défaut, 1 au moins).
	 * @param pourquoi en cas d'échec, la raison.
	 * @return true si les trois champs utiles (code d'appareil, code utilisateur, page) sont arrivés.
	 */
	inline bool NkOAuthAppareilDemander(const NkString &adresseAppareil, const NkString &clientId, const NkString &portee,
										NkString &codeAppareil, NkString &codeUtilisateur, NkString &adressePage, NkString &adressePageComplete,
										uint32 &intervalleS, uint32 &expireS, NkString &pourquoi) {
		NkString corps;
		oauthstd::Champ(corps, "client_id", clientId);
		if (!portee.Empty())
			oauthstd::Champ(corps, "scope", portee);
		NkResultatHttpIA res;
		if (!oauthstd::Poster(adresseAppareil, corps, res)) {
			pourquoi = NkString("Le service ne répond pas : ") + res.erreur;
			return false;
		}
		NkJsonDoc d;
		const bool lu = d.Lire(res.corps);
		oauthdetail::Effacer(res.corps); // le code d'appareil y était
		if (res.statut != 200u || !lu) {
			pourquoi = NkString("Demande de code refusée (statut ") + oauthstd::Statut(res.statut) + ").";
			return false;
		}
		const int32 r = d.Racine();
		codeAppareil = d.TexteDe(r, "device_code");
		codeUtilisateur = d.TexteDe(r, "user_code");
		adressePage = d.TexteDe(r, "verification_uri");
		if (adressePage.Empty())
			adressePage = d.TexteDe(r, "verification_url"); // l'ancienne orthographe de Google
		adressePageComplete = d.TexteDe(r, "verification_uri_complete");
		const double iv = d.Nombre(d.Membre(r, "interval"), 5.0);
		const double ex = d.Nombre(d.Membre(r, "expires_in"), 900.0);
		intervalleS = iv < 1.0 ? 1u : static_cast<uint32>(iv);
		expireS = ex < 1.0 ? 1u : static_cast<uint32>(ex);
		if (codeAppareil.Empty() || codeUtilisateur.Empty() || adressePage.Empty()) {
			oauthdetail::Effacer(codeAppareil);
			pourquoi = "Réponse incomplète : il manque le code ou l'adresse de la page.";
			return false;
		}
		return true;
	}

	/**
	 * @brief Connexion par code d'appareil, deuxième étape : un seul sondage du service.
	 * @param adresseJeton l'adresse du service qui délivre le jeton.
	 * @param clientId l'identifiant public de l'application.
	 * @param codeAppareil le code rendu par NkOAuthAppareilDemander.
	 * @param jeton reçoit le jeton d'accès quand l'utilisateur a accepté.
	 * @param pourquoi en cas d'échec, la raison.
	 * @return l'état : prêt (jeton reçu), en attente, ralentir, refusé, expiré ou erreur.
	 * @note L'appelant attend intervalleS entre deux sondages, et 5 s de plus après NK_RALENTIR.
	 */
	inline NkOAuthEtatAppareil NkOAuthAppareilSonder(const NkString &adresseJeton, const NkString &clientId, const NkString &codeAppareil,
													  NkString &jeton, NkString &pourquoi) {
		NkString corps;
		oauthstd::Champ(corps, "grant_type", NkString("urn:ietf:params:oauth:grant-type:device_code"));
		oauthstd::Champ(corps, "device_code", codeAppareil);
		oauthstd::Champ(corps, "client_id", clientId);
		NkResultatHttpIA res;
		if (!oauthstd::Poster(adresseJeton, corps, res)) {
			pourquoi = NkString("Le service ne répond pas : ") + res.erreur;
			return NkOAuthEtatAppareil::NK_ERREUR;
		}
		NkJsonDoc d;
		const bool lu = d.Lire(res.corps);
		oauthdetail::Effacer(res.corps);
		if (!lu) {
			pourquoi = NkString("Réponse illisible (statut ") + oauthstd::Statut(res.statut) + ").";
			return NkOAuthEtatAppareil::NK_ERREUR;
		}
		const NkString e = d.TexteDe(d.Racine(), "error");
		const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
		if (e == "authorization_pending") {
			if (mut && NkString(mut) == "appareil-sans-attente") // CONTRE-EPREUVE : l'attente prise pour un oui
				return NkOAuthEtatAppareil::NK_PRET;
			return NkOAuthEtatAppareil::NK_ATTENTE;
		}
		if (e == "slow_down")
			return NkOAuthEtatAppareil::NK_RALENTIR;
		if (e == "access_denied") {
			pourquoi = "Tu as refusé la connexion sur la page.";
			return NkOAuthEtatAppareil::NK_REFUSE;
		}
		if (e == "expired_token") {
			pourquoi = "Le code a expiré : recommence.";
			return NkOAuthEtatAppareil::NK_EXPIRE;
		}
		if (!e.Empty() || res.statut != 200u) {
			pourquoi = NkString("Refus du service (statut ") + oauthstd::Statut(res.statut) + (e.Empty() ? "" : ", ") + e + ").";
			return NkOAuthEtatAppareil::NK_ERREUR;
		}
		jeton = d.TexteDe(d.Racine(), "access_token");
		if (jeton.Empty()) {
			pourquoi = "Réponse sans jeton d'accès.";
			return NkOAuthEtatAppareil::NK_ERREUR;
		}
		return NkOAuthEtatAppareil::NK_PRET;
	}

	/**
	 * @brief NkOAuthAppareilSonder sous la forme qu'attend le kit (NkAiConnexionServices::appareilSonder).
	 * @param adresseJeton l'adresse du service qui délivre le jeton.
	 * @param clientId l'identifiant public de l'application.
	 * @param codeAppareil le code rendu par NkOAuthAppareilDemander.
	 * @param jeton reçoit le jeton d'accès quand l'utilisateur a accepté.
	 * @param pourquoi en cas d'échec, la raison.
	 * @return l'état de NkOAuthEtatAppareil, converti en entier.
	 */
	inline uint8 NkOAuthAppareilSonderKit(const NkString &adresseJeton, const NkString &clientId, const NkString &codeAppareil,
										  NkString &jeton, NkString &pourquoi) {
		return static_cast<uint8>(NkOAuthAppareilSonder(adresseJeton, clientId, codeAppareil, jeton, pourquoi));
	}

} // namespace nkentseu::converse
