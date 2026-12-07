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
#include "NKConverse/NkConverseTransport.h"

namespace nkentseu {
	namespace converse {

		namespace oauthdetail {
			/// Une valeur JSON sure : les guillemets et barres obliques inverses echappes, les controles retires.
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
			/// La valeur texte du champ `nom` (premier niveau, sans echappement complexe) ; faux s'il manque.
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
			inline void Effacer(NkString &s) {
				char *d = const_cast<char *>(s.CStr());
				for (usize i = 0; i < s.Length(); ++i)
					d[i] = 0;
				s.Clear();
			}
		} // namespace oauthdetail

		/// Echange `code` (+ `verificateur`) contre une cle a `adresseJeton`. Vrai : `cle` la porte (a ranger au coffre,
		/// puis a effacer). Faux : `pourquoi` dit le statut, sans rien du secret.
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
