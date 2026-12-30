/**
 * @file NkConverseLocalCallback.h
 * @brief L'écoute locale du retour OAuth (127.0.0.1) qui reçoit le code d'autorisation du navigateur.
 * @details L'ADRESSE DE RETOUR LOCALE D'UNE CONNEXION PAR LE NAVIGATEUR (11/12/2026).
 *
 *          Demande (11/12) : « on clique sur un lien, ça nous conduit sur la page web pour valider ». Quand le fournisseur
 *          accepte une adresse de retour locale (RFC 8252 : http sur 127.0.0.1, tout port), la page renvoie le navigateur sur
 *          `http://127.0.0.1:<port>/callback?code=...&state=...` : le code revient TOUT SEUL, sans copier-coller.
 *          Qui l'accepte (vérifié le 11/12/2026) : OpenRouter (tout port),
 *          Hugging Face (tout port, application inscrite), OpenAI « Sign in with ChatGPT » (127.0.0.1 seulement, jamais
 *          « localhost »). D'où 127.0.0.1, jamais une autre interface : rien du réseau ne peut nous parler.
 *
 *          L'ORDRE IMPOSE (OpenAI le dit, c'est vrai pour tous) : l'écoute D'ABORD, le navigateur ENSUITE.
 *          LA GARDE : le `state` revenu doit être celui qu'on a tiré ; sinon le code est REFUSÉ (une page tierce qui
 *          forgerait un retour ne connecte rien). Contre-épreuve du banc : NK_CONVERSE_MUTATION=retour-sans-etat.
 *          NON BLOQUANT : `Probe()` s'appelle à chaque image ; un navigateur qui pré-ouvre une connexion sans rien envoyer
 *          (Chrome le fait) ne fige donc rien. Le code reçu n'est JAMAIS journalisé.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSELOCALCALLBACK_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSELOCALCALLBACK_H__

#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	namespace callbackdetail {
		/**
		 * @fn Decode
		 * @brief Décode un composant d'URL : « %XX » devient l'octet, « + » devient une espace.
		 * @param s le texte encodé.
		 * @return le texte décodé.
		 */
		inline NkString Decode(const NkString &s) {
			NkString o;
			for (usize i = 0; i < s.Length(); ++i) {
				const char c = s.CStr()[i];
				if (c == '+') {
					o.PushBack(' ');
				} else if (c == '%' && i + 2 < s.Length()) {
					auto h = [](char x) -> int32 {
						if (x >= '0' && x <= '9')
							return x - '0';
						if (x >= 'a' && x <= 'f')
							return 10 + x - 'a';
						if (x >= 'A' && x <= 'F')
							return 10 + x - 'A';
						return -1;
					};
					const int32 a = h(s.CStr()[i + 1]), b = h(s.CStr()[i + 2]);
					if (a < 0 || b < 0) {
						o.PushBack(c);
						continue;
					}
					o.PushBack(static_cast<char>(a * 16 + b));
					i += 2;
				} else {
					o.PushBack(c);
				}
			}
			return o;
		}

		/**
		 * @fn Parameter
		 * @brief Lit la valeur d'un paramètre dans une chaîne de requête « a=1&b=2 », décodée.
		 * @param request la chaîne de requête, sans le « ? ».
		 * @param name le nom du paramètre.
		 * @param v reçoit la valeur décodée.
		 * @return true si le paramètre est présent.
		 */
		inline bool Parameter(const NkString &request, const char *name, NkString &v) {
			const NkString pattern = NkString(name) + "=";
			usize p = 0;
			while (p < request.Length()) {
				usize end = request.Find('&', p);
				if (end == NkString::npos)
					end = request.Length();
				const NkString pair = request.SubStr(p, end - p);
				if (pair.StartsWith(pattern.CStr())) {
					v = Decode(pair.SubStr(pattern.Length()));
					return true;
				}
				p = end + 1;
			}
			return false;
		}

		/**
		 * @fn Number
		 * @brief Écrit un entier non signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString Number(uint32 v) {
			char r[12] = {};
			char b[12] = {};
			uint32 n = 0;
			do {
				r[n++] = static_cast<char>('0' + v % 10u);
				v /= 10u;
			} while (v && n < 11u);
			for (uint32 i = 0; i < n; ++i)
				b[i] = r[n - 1u - i];
			return NkString(b);
		}
	} // namespace callbackdetail

	/**
	 * @class NkOAuthLocalCallback
	 * @brief L'écoute d'UN retour de navigateur sur 127.0.0.1.
	 * @ingroup ConverseModule
	 */
	class NkOAuthLocalCallback {
		public:
			/// @brief Construit une écoute fermée ; Start() l'ouvre.
			NkOAuthLocalCallback() = default;
			/// @brief Copie supprimée : l'écoute possède son socket.
			NkOAuthLocalCallback(const NkOAuthLocalCallback &) = delete;
			/// @brief Affectation par copie supprimée, pour la même raison.
			NkOAuthLocalCallback &operator=(const NkOAuthLocalCallback &) = delete;

			/// @brief Ferme l'écoute (Stop()).
			~NkOAuthLocalCallback() {
				Stop();
			}

			/**
			 * @fn Start
			 * @brief Ouvre l'écoute sur 127.0.0.1, au premier port libre à partir de premier (40 essais).
			 * Une écoute précédente est d'abord fermée.
			 * @param expectedState le « state » tiré pour cette tentative ; un retour qui porte un autre état est
			 *                    refusé.
			 * @param first le premier port essayé.
			 * @param path le chemin attendu du retour (« /callback » si nul).
			 * @return false si aucun port n'est libre.
			 */
			bool Start(const NkString &expectedState, uint16 first = 47610u, const char *path = "/callback") {
				Stop();
				mState = expectedState;
				mPath = path ? path : "/callback";
				(void)net::NkSocket::PlatformInit();
				for (uint16 p = first; p < first + 40u; ++p) {
					if (mListener.Create(net::NkAddress::Loopback(p), net::NkSocket::Type::NK_Socket_TCP) !=
						net::NkNetResult::NK_NetResult_OK)
						continue;
					if (mListener.Listen(4u) != net::NkNetResult::NK_NetResult_OK) {
						mListener.Close();
						continue;
					}
					(void)mListener.SetNonBlocking(true);
					mPort = p;
					break;
				}
				return mPort != 0u;
			}

			/**
			 * @fn Stop
			 * @brief Ferme l'écoute et toutes les connexions en cours.
			 */
			void Stop() {
				for (usize i = 0; i < mClients.Size(); ++i)
					mClients[i].s.Close();
				mClients.Clear();
				mListener.Close();
				mPort = 0u;
			}

			/**
			 * @fn Active
			 * @brief Dit si l'écoute est ouverte.
			 * @return true si un port est tenu.
			 */
			bool Active() const {
				return mPort != 0u;
			}

			/**
			 * @fn Address
			 * @brief L'adresse de retour à donner au fournisseur : « http://127.0.0.1:<port><chemin> ».
			 * @return l'adresse complète.
			 */
			NkString Address() const {
				return NkString("http://127.0.0.1:") + callbackdetail::Number(mPort) + mPath;
			}

			/**
			 * @fn Probe
			 * @brief Regarde, sans bloquer, si le navigateur est revenu avec un code.
			 * Après un retour, l'écoute est fermée : un seul retour par tentative.
			 * @param code vidé, puis reçoit le code d'autorisation (vide en cas de refus).
			 * @param error vidé, puis reçoit la raison d'un refus (état qui ne correspond pas, refus du fournisseur,
			 *               retour sans code).
			 * @return true quand un retour est arrivé, accepté ou refusé.
			 */
			bool Probe(NkString &code, NkString &error) {
				code.Clear();
				error.Clear();
				if (!Active())
					return false;
				// ── accepter les nouveaux venus (non bloquant) ──
				for (int32 k = 0; k < 4; ++k) {
					Client c;
					net::NkAddress from;
					if (mListener.Accept(c.s, from) != net::NkNetResult::NK_NetResult_OK || !c.s.IsValid())
						break;
					(void)c.s.SetNonBlocking(true);
					mClients.PushBack(static_cast<Client &&>(c));
				}
				// ── lire ce qu'ils ont envoyé ──
				for (usize i = 0; i < mClients.Size();) {
					Client &c = mClients[i];
					char b[2048];
					uint32 read = 0u;
					const net::NkNetResult r = c.s.Recv(b, sizeof(b), read);
					if (r == net::NkNetResult::NK_NetResult_OK && read > 0u)
						c.raw.Append(b, static_cast<NkString::SizeType>(read));
					// NkSocket : « rien à lire » (non bloquant) rend OK et 0 octet ; le pair qui ferme rend
					// NOT_CONNECTED. Avant (faux : un client lent était fermé dès qu'il n'avait rien envoyé pendant un
					// sondage) : const bool ferme = (r == net::NkNetResult::NK_NetResult_OK && lu == 0u);
					const bool closed = r != net::NkNetResult::NK_NetResult_OK;
					const bool old = c.clock.Elapsed().ToSeconds() > 15.0;
					// La requête ENTIÈRE (jusqu'à la ligne vide) avant de répondre : fermer une connexion dont des
					// en-têtes restent à lire envoie un RST sous Windows, et le navigateur affiche « connexion
					// réinitialisée » au lieu de notre page (banc L2, 11/12). Un GET n'a pas de corps.
					// Avant : const usize lineEnd = c.raw.Find("\r\n"); if (lineEnd != NkString::npos) {
					const usize lineEnd = c.raw.Find("\r\n");
					if (lineEnd != NkString::npos && c.raw.Find("\r\n\r\n") != NkString::npos) {
						const bool finished = Handle(c, c.raw.SubStr(0, lineEnd), code, error);
						c.s.Close();
						mClients.Erase(mClients.Begin() + i);
						if (finished) {
							Stop();
							return true;
						}
						continue;
					}
					if (closed || old || c.raw.Length() > 16384u) {
						c.s.Close();
						mClients.Erase(mClients.Begin() + i);
						continue;
					}
					++i;
				}
				return false;
			}

		private:
			struct Client {
					net::NkSocket s;
					NkString raw;
					NkChrono clock;
			};

			net::NkSocket mListener;
			uint16 mPort = 0u;
			NkString mState, mPath;
			NkVector<Client> mClients;

			static void Reply(net::NkSocket &s, const char *status, const char *message) {
				const NkString body =
					NkString(
						"<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"><title>Connexion</title></head>"
						"<body style=\"font-family:sans-serif;margin:3em\"><p>") +
					message + "</p></body></html>";
				const NkString t = NkString("HTTP/1.1 ") + status +
								   "\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: " +
								   callbackdetail::Number(static_cast<uint32>(body.Length())) +
								   "\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n" + body;
				(void)s.SetNonBlocking(false);
				(void)s.Send(t.CStr(), static_cast<uint32>(t.Length()));
			}

			/**
			 * @brief La ligne « GET /callback?code=...&state=... HTTP/1.1 ». Vrai si la tentative est conclue (code
			 *        ou refus).
			 */
			bool Handle(Client &c, const NkString &line, NkString &code, NkString &error) {
				const usize sp1 = line.Find(' ');
				const usize sp2 = sp1 == NkString::npos ? NkString::npos : line.Find(' ', sp1 + 1);
				if (sp2 == NkString::npos || !line.StartsWith("GET ")) {
					Reply(c.s, "400 Bad Request", "Requête inattendue.");
					return false;
				}
				const NkString target = line.SubStr(sp1 + 1, sp2 - sp1 - 1);
				const usize q = target.Find('?');
				const NkString path = q == NkString::npos ? target : target.SubStr(0, q);
				if (path != mPath) {
					Reply(c.s, "404 Not Found", "Adresse inconnue."); // une icône, un autre onglet : on attend encore
					return false;
				}
				const NkString req = q == NkString::npos ? NkString() : target.SubStr(q + 1);
				NkString state, err;
				(void)callbackdetail::Parameter(req, "state", state);
				const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
				const bool withoutState =
					mut && NkString(mut) == "retour-sans-etat"; // CONTRE-EPREUVE : la garde est levée
				if (!withoutState && state != mState) {
					Reply(c.s, "400 Bad Request",
						  "Ce retour ne correspond à aucune connexion en cours : il est ignoré.");
					error = "Retour refusé : l'état ne correspond pas (une autre page a tenté de répondre).";
					return true;
				}
				if (callbackdetail::Parameter(req, "error", err)) {
					Reply(c.s, "200 OK", "Connexion refusée. Tu peux fermer cet onglet.");
					error = NkString("Le fournisseur a refusé : ") + err;
					return true;
				}
				if (!callbackdetail::Parameter(req, "code", code) || code.Empty()) {
					Reply(c.s, "400 Bad Request", "Aucun code reçu.");
					error = "Le retour ne porte aucun code.";
					return true;
				}
				Reply(c.s, "200 OK", "C'est fait : tu peux fermer cet onglet et revenir dans l'application.");
				return true;
			}
	};

	/**
	 * @fn NkOAuthAppCallback
	 * @brief L'écoute unique de l'application, pour les services posés dans le kit (une connexion à la fois).
	 * @return une référence vers l'instance unique.
	 */
	inline NkOAuthLocalCallback &NkOAuthAppCallback() {
		static NkOAuthLocalCallback r;
		return r;
	}

	/**
	 * @fn NkOAuthStartCallback
	 * @brief Démarre l'écoute de l'application et donne l'adresse de retour (service NkAiConnectionServices du kit).
	 * @param state le « state » tiré pour cette tentative.
	 * @param address reçoit l'adresse de retour à donner au fournisseur.
	 * @return false si aucun port n'est libre.
	 */
	inline bool NkOAuthStartCallback(const NkString &state, NkString &address) {
		if (!NkOAuthAppCallback().Start(state))
			return false;
		address = NkOAuthAppCallback().Address();
		return true;
	}

	/**
	 * @fn NkOAuthProbeCallback
	 * @brief Sonde l'écoute de l'application (voir NkOAuthLocalCallback::Probe).
	 * @param code reçoit le code d'autorisation.
	 * @param error reçoit la raison d'un refus.
	 * @return true quand un retour est arrivé.
	 */
	inline bool NkOAuthProbeCallback(NkString &code, NkString &error) {
		return NkOAuthAppCallback().Probe(code, error);
	}

	/**
	 * @fn NkOAuthStopCallback
	 * @brief Ferme l'écoute de l'application.
	 */
	inline void NkOAuthStopCallback() {
		NkOAuthAppCallback().Stop();
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSELOCALCALLBACK_H__
