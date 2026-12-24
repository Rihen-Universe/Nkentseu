#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseOAuth.h — L'ECHANGE D'UN CODE OAUTH (PKCE) CONTRE UNE CLE (06/12/2026, connexion-ia-1).
//
// Le composant « Connexion IA » (NKEditorKit/NkAiConnexion.h) ne touche pas au reseau : il rend `echanger` avec
// l'adresse du jeton, le code colle par l'utilisateur et le verificateur PKCE. L'hote (NKCode, UnkenyEditor) appelle
// ceci, puis rend le verdict au composant, qui range la cle au coffre.
// Protocole (OpenRouter, verifie le 06/12 : https://openrouter.ai/docs/use-cases/oauth-pkce) :
//   POST <adresse> {"code": ..., "code_verifier": ..., "code_challenge_method": "S256"}  ->  {"key": "..."}
// ⚠️ La cle recue et le verificateur ne sont JAMAIS journalises ; `pourquoi` ne porte que le statut et un motif.
// =============================================================================

/**
 * @file NkConverseOAuth.h
 * @brief L'échange d'un code d'autorisation PKCE contre une clé, sans rien laisser du secret en mémoire.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverseTransport.h"

namespace nkentseu {
	namespace converse {

		namespace oauthdetail {
			/**
			 * @brief Ajoute un texte à une chaîne JSON en échappant guillemets et barres obliques inverses, et en
			 *        retirant les caractères de contrôle.
			 * @param s le texte à ajouter.
			 * @param o la chaîne JSON qui reçoit le texte, à la suite de son contenu.
			 */
			inline void Echapper(const NkString &s, NkString &o) {
				for (usize i = 0; i < s.Length(); ++i) {
					const char c = s.CStr()[i];
					if (c == '"' || c == '\\') {
						o.PushBack('\\');
						o.PushBack(c);
					} else if (static_cast<uint8>(c) >= 32u) {
						o.PushBack(c);
					}
				}
			}
			/**
			 * @brief Lit la valeur texte d'un champ JSON par une recherche simple, sans analyseur.
			 * @param json le texte JSON.
			 * @param nom le nom du champ cherché (sa première occurrence).
			 * @param v reçoit la valeur, sans les guillemets.
			 * @return true si le champ existe et que sa valeur n'est pas vide.
			 * @note Une séquence « \x » est lue comme x : cela suffit pour une clé, pas pour un texte quelconque.
			 */
			inline bool Champ(const NkString &json, const char *nom, NkString &v) {
				const NkString motif = NkString("\"") + nom + "\"";
				NkString::SizeType p = json.Find(motif.CStr());
				if (p == NkString::npos)
					return false;
				p = json.Find(':', p + motif.Length());
				if (p == NkString::npos)
					return false;
				p = json.Find('"', p + 1);
				if (p == NkString::npos)
					return false;
				v.Clear();
				for (NkString::SizeType i = p + 1; i < json.Length(); ++i) {
					const char c = json.CStr()[i];
					if (c == '"')
						return !v.Empty();
					if (c == '\\' && i + 1 < json.Length())
						++i; // « \x » : on garde x (une cle n'a ni guillemet ni barre)
					v.PushBack(json.CStr()[i]);
				}
				return false;
			}
			/**
			 * @brief Écrase de zéros le contenu d'une chaîne, puis la vide, pour ne pas laisser un secret en mémoire.
			 * @param s la chaîne à effacer.
			 */
			inline void Effacer(NkString &s) {
				char *d = const_cast<char *>(s.CStr());
				for (usize i = 0; i < s.Length(); ++i)
					d[i] = 0;
				s.Clear();
			}
		} // namespace oauthdetail

		/**
		 * @brief Échange un code d'autorisation (avec son vérificateur PKCE) contre une clé, auprès de l'adresse du
		 *        jeton.
		 * La réponse du service est effacée de la mémoire après lecture.
		 * @param adresseJeton l'adresse HTTPS du service qui délivre la clé.
		 * @param code le code d'autorisation reçu après la connexion.
		 * @param verificateur le vérificateur PKCE dont le défi a été envoyé à la connexion.
		 * @param cle reçoit la clé (champ « key ») : à ranger au coffre, puis à effacer.
		 * @param pourquoi en cas d'échec, la raison (service muet, statut refusé, réponse sans clé), sans rien du
		 *                 secret.
		 * @return true si une clé a été reçue.
		 */
		inline bool NkOAuthEchangerCodePkce(const NkString &adresseJeton, const NkString &code, const NkString &verificateur,
											NkString &cle, NkString &pourquoi) {
			NkRequeteHttpIA rq;
			rq.post = true;
			rq.url = adresseJeton;
			rq.delaiMs = 20000u;
			rq.entetes.PushBack({NkString("Content-Type"), NkString("application/json")});
			rq.corps = "{\"code\":\"";
			oauthdetail::Echapper(code, rq.corps);
			rq.corps += "\",\"code_verifier\":\"";
			oauthdetail::Echapper(verificateur, rq.corps);
			rq.corps += "\",\"code_challenge_method\":\"S256\"}";
			NkResultatHttpIA res;
			const bool joint = NkHttpIA(rq, res);
			oauthdetail::Effacer(rq.corps); // le verificateur y etait
			if (!joint || res.statut == 0u) {
				pourquoi = NkString("Le service ne répond pas : ") + res.erreur;
				return false;
			}
			if (res.statut != 200u) {
				char b[16] = {};
				uint32 s = res.statut, n = 0;
				char r[16] = {};
				do {
					r[n++] = static_cast<char>('0' + s % 10u);
					s /= 10u;
				} while (s && n < 15u);
				for (uint32 i = 0; i < n; ++i)
					b[i] = r[n - 1u - i];
				pourquoi = NkString("Code refusé par le service (statut ") + b + ").";
				return false;
			}
			if (!oauthdetail::Champ(res.corps, "key", cle)) {
				oauthdetail::Effacer(res.corps);
				pourquoi = "Réponse sans clé.";
				return false;
			}
			oauthdetail::Effacer(res.corps);
			return true;
		}

	} // namespace converse
} // namespace nkentseu
