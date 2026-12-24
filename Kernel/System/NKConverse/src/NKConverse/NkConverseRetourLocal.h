#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseRetourLocal.h — L'ADRESSE DE RETOUR LOCALE D'UNE CONNEXION PAR LE NAVIGATEUR (11/12/2026, connexion-ia-3).
//
// Rodolf (11/12) : « on clique sur un lien, ça nous conduit sur la page web pour valider ». Quand le fournisseur
// accepte une adresse de retour locale (RFC 8252 : http sur 127.0.0.1, tout port), la page renvoie le navigateur sur
// `http://127.0.0.1:<port>/callback?code=...&state=...` : le code revient TOUT SEUL, sans copier-coller.
// Qui l'accepte (vérifié le 11/12, sources dans Tests/agents_14-10/ETAT_connexion-ia-3.md) : OpenRouter (tout port),
// Hugging Face (tout port, application inscrite), OpenAI « Sign in with ChatGPT » (127.0.0.1 seulement, jamais
// « localhost »). D'où 127.0.0.1, jamais une autre interface : rien du réseau ne peut nous parler.
//
// L'ORDRE IMPOSE (OpenAI le dit, c'est vrai pour tous) : l'écoute D'ABORD, le navigateur ENSUITE.
// LA GARDE : le `state` revenu doit être celui qu'on a tiré ; sinon le code est REFUSÉ (une page tierce qui
// forgerait un retour ne connecte rien). Contre-épreuve du banc : NK_CONVERSE_MUTATION=retour-sans-etat.
// NON BLOQUANT : `Sonder()` s'appelle à chaque image ; un navigateur qui pré-ouvre une connexion sans rien envoyer
// (Chrome le fait) ne fige donc rien. Le code reçu n'est JAMAIS journalisé.
// =============================================================================

/**
 * @file NkConverseRetourLocal.h
 * @brief L'écoute locale du retour OAuth (127.0.0.1) qui reçoit le code d'autorisation du navigateur.
 * @ingroup ConverseModule
 */
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKPlatform/NkEnv.h"
#include "NKTime/NkChrono.h"

namespace nkentseu::converse {

	namespace retourdetail {
		/**
		 * @brief Décode un composant d'URL : « %XX » devient l'octet, « + » devient une espace.
		 * @param s le texte encodé.
		 * @return le texte décodé.
		 */
		inline NkString Decoder(const NkString &s) {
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
		 * @brief Lit la valeur d'un paramètre dans une chaîne de requête « a=1&b=2 », décodée.
		 * @param requete la chaîne de requête, sans le « ? ».
		 * @param nom le nom du paramètre.
		 * @param v reçoit la valeur décodée.
		 * @return true si le paramètre est présent.
		 */
		inline bool Parametre(const NkString &requete, const char *nom, NkString &v) {
			const NkString motif = NkString(nom) + "=";
			usize p = 0;
			while (p < requete.Length()) {
				usize fin = requete.Find('&', p);
				if (fin == NkString::npos)
					fin = requete.Length();
				const NkString paire = requete.SubStr(p, fin - p);
				if (paire.StartsWith(motif.CStr())) {
					v = Decoder(paire.SubStr(motif.Length()));
					return true;
				}
				p = fin + 1;
			}
			return false;
		}
		/**
		 * @brief Écrit un entier non signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString Nombre(uint32 v) {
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
	} // namespace retourdetail

	/**
	 * @brief L'écoute d'UN retour de navigateur sur 127.0.0.1.
	 * @ingroup ConverseModule
	 */
	class NkOAuthRetourLocal {
		public:
			NkOAuthRetourLocal() = default;
			NkOAuthRetourLocal(const NkOAuthRetourLocal &) = delete;
			NkOAuthRetourLocal &operator=(const NkOAuthRetourLocal &) = delete;
			~NkOAuthRetourLocal() {
				Arreter();
			}

			/**
			 * @brief Ouvre l'écoute sur 127.0.0.1, au premier port libre à partir de premier (40 essais).
			 * Une écoute précédente est d'abord fermée.
			 * @param etatAttendu le « state » tiré pour cette tentative ; un retour qui porte un autre état est
			 *                    refusé.
			 * @param premier le premier port essayé.
			 * @param chemin le chemin attendu du retour (« /callback » si nul).
			 * @return false si aucun port n'est libre.
			 */
			bool Demarrer(const NkString &etatAttendu, uint16 premier = 47610u, const char *chemin = "/callback") {
				Arreter();
				mEtat = etatAttendu;
				mChemin = chemin ? chemin : "/callback";
				(void)net::NkSocket::PlatformInit();
				for (uint16 p = premier; p < premier + 40u; ++p) {
					if (mEcoute.Create(net::NkAddress::Loopback(p), net::NkSocket::Type::NK_TCP) != net::NkNetResult::NK_NET_OK)
						continue;
					if (mEcoute.Listen(4u) != net::NkNetResult::NK_NET_OK) {
						mEcoute.Close();
						continue;
					}
					(void)mEcoute.SetNonBlocking(true);
					mPort = p;
					break;
				}
				return mPort != 0u;
			}
			/**
			 * @brief Ferme l'écoute et toutes les connexions en cours.
			 */
			void Arreter() {
				for (usize i = 0; i < mClients.Size(); ++i)
					mClients[i].s.Close();
				mClients.Clear();
				mEcoute.Close();
				mPort = 0u;
			}
			/**
			 * @brief Dit si l'écoute est ouverte.
			 * @return true si un port est tenu.
			 */
			bool Actif() const {
				return mPort != 0u;
			}
			/**
			 * @brief L'adresse de retour à donner au fournisseur : « http://127.0.0.1:<port><chemin> ».
			 * @return l'adresse complète.
			 */
			NkString Adresse() const {
				return NkString("http://127.0.0.1:") + retourdetail::Nombre(mPort) + mChemin;
			}

			/**
			 * @brief Regarde, sans bloquer, si le navigateur est revenu avec un code.
			 * Après un retour, l'écoute est fermée : un seul retour par tentative.
			 * @param code vidé, puis reçoit le code d'autorisation (vide en cas de refus).
			 * @param erreur vidé, puis reçoit la raison d'un refus (état qui ne correspond pas, refus du fournisseur,
			 *               retour sans code).
			 * @return true quand un retour est arrivé, accepté ou refusé.
			 */
			bool Sonder(NkString &code, NkString &erreur) {
				code.Clear();
				erreur.Clear();
				if (!Actif())
					return false;
				// ── accepter les nouveaux venus (non bloquant) ──
				for (int32 k = 0; k < 4; ++k) {
					Client c;
					net::NkAddress de;
					if (mEcoute.Accept(c.s, de) != net::NkNetResult::NK_NET_OK || !c.s.IsValid())
						break;
					(void)c.s.SetNonBlocking(true);
					mClients.PushBack(static_cast<Client &&>(c));
				}
				// ── lire ce qu'ils ont envoyé ──
				for (usize i = 0; i < mClients.Size();) {
					Client &c = mClients[i];
					char b[2048];
					uint32 lu = 0u;
					const net::NkNetResult r = c.s.Recv(b, sizeof(b), lu);
					if (r == net::NkNetResult::NK_NET_OK && lu > 0u)
						c.brut.Append(b, static_cast<NkString::SizeType>(lu));
					// NkSocket : « rien à lire » (non bloquant) rend OK et 0 octet ; le pair qui ferme rend NOT_CONNECTED.
					// Avant (faux : un client lent était fermé dès qu'il n'avait rien envoyé pendant un sondage) :
					// const bool ferme = (r == net::NkNetResult::NK_NET_OK && lu == 0u);
					const bool ferme = r != net::NkNetResult::NK_NET_OK;
					const bool vieux = c.horloge.Elapsed().ToSeconds() > 15.0;
					// La requête ENTIÈRE (jusqu'à la ligne vide) avant de répondre : fermer une connexion dont des
					// en-têtes restent à lire envoie un RST sous Windows, et le navigateur affiche « connexion
					// réinitialisée » au lieu de notre page (banc L2, 11/12). Un GET n'a pas de corps.
					// Avant : const usize finLigne = c.brut.Find("\r\n"); if (finLigne != NkString::npos) {
					const usize finLigne = c.brut.Find("\r\n");
					if (finLigne != NkString::npos && c.brut.Find("\r\n\r\n") != NkString::npos) {
						const bool fini = Traiter(c, c.brut.SubStr(0, finLigne), code, erreur);
						c.s.Close();
						mClients.Erase(mClients.Begin() + i);
						if (fini) {
							Arreter();
							return true;
						}
						continue;
					}
					if (ferme || vieux || c.brut.Length() > 16384u) {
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
					NkString brut;
					NkChrono horloge;
			};
			net::NkSocket mEcoute;
			uint16 mPort = 0u;
			NkString mEtat, mChemin;
			NkVector<Client> mClients;

			static void Repondre(net::NkSocket &s, const char *statut, const char *message) {
				const NkString corps = NkString("<!DOCTYPE html><html lang=\"fr\"><head><meta charset=\"utf-8\"><title>Connexion</title></head>"
												"<body style=\"font-family:sans-serif;margin:3em\"><p>") +
									   message + "</p></body></html>";
				const NkString t = NkString("HTTP/1.1 ") + statut + "\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: " +
								   retourdetail::Nombre(static_cast<uint32>(corps.Length())) + "\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n" + corps;
				(void)s.SetNonBlocking(false);
				(void)s.Send(t.CStr(), static_cast<uint32>(t.Length()));
			}

			/**
			 * @brief La ligne « GET /callback?code=...&state=... HTTP/1.1 ». Vrai si la tentative est conclue (code
			 *        ou refus).
			 */
			bool Traiter(Client &c, const NkString &ligne, NkString &code, NkString &erreur) {
				const usize sp1 = ligne.Find(' ');
				const usize sp2 = sp1 == NkString::npos ? NkString::npos : ligne.Find(' ', sp1 + 1);
				if (sp2 == NkString::npos || !ligne.StartsWith("GET ")) {
					Repondre(c.s, "400 Bad Request", "Requête inattendue.");
					return false;
				}
				const NkString cible = ligne.SubStr(sp1 + 1, sp2 - sp1 - 1);
				const usize q = cible.Find('?');
				const NkString chemin = q == NkString::npos ? cible : cible.SubStr(0, q);
				if (chemin != mChemin) {
					Repondre(c.s, "404 Not Found", "Adresse inconnue."); // une icône, un autre onglet : on attend encore
					return false;
				}
				const NkString req = q == NkString::npos ? NkString() : cible.SubStr(q + 1);
				NkString etat, err;
				(void)retourdetail::Parametre(req, "state", etat);
				const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
				const bool sansEtat = mut && NkString(mut) == "retour-sans-etat"; // CONTRE-EPREUVE : la garde est levée
				if (!sansEtat && etat != mEtat) {
					Repondre(c.s, "400 Bad Request", "Ce retour ne correspond à aucune connexion en cours : il est ignoré.");
					erreur = "Retour refusé : l'état ne correspond pas (une autre page a tenté de répondre).";
					return true;
				}
				if (retourdetail::Parametre(req, "error", err)) {
					Repondre(c.s, "200 OK", "Connexion refusée. Tu peux fermer cet onglet.");
					erreur = NkString("Le fournisseur a refusé : ") + err;
					return true;
				}
				if (!retourdetail::Parametre(req, "code", code) || code.Empty()) {
					Repondre(c.s, "400 Bad Request", "Aucun code reçu.");
					erreur = "Le retour ne porte aucun code.";
					return true;
				}
				Repondre(c.s, "200 OK", "C'est fait : tu peux fermer cet onglet et revenir dans l'application.");
				return true;
			}
	};

	/**
	 * @brief L'écoute unique de l'application, pour les services posés dans le kit (une connexion à la fois).
	 * @return une référence vers l'instance unique.
	 */
	inline NkOAuthRetourLocal &NkOAuthRetourApp() {
		static NkOAuthRetourLocal r;
		return r;
	}
	/**
	 * @brief Démarre l'écoute de l'application et donne l'adresse de retour (service NkAiConnexionServices du kit).
	 * @param etat le « state » tiré pour cette tentative.
	 * @param adresse reçoit l'adresse de retour à donner au fournisseur.
	 * @return false si aucun port n'est libre.
	 */
	inline bool NkOAuthRetourDemarrer(const NkString &etat, NkString &adresse) {
		if (!NkOAuthRetourApp().Demarrer(etat))
			return false;
		adresse = NkOAuthRetourApp().Adresse();
		return true;
	}
	/**
	 * @brief Sonde l'écoute de l'application (voir NkOAuthRetourLocal::Sonder).
	 * @param code reçoit le code d'autorisation.
	 * @param erreur reçoit la raison d'un refus.
	 * @return true quand un retour est arrivé.
	 */
	inline bool NkOAuthRetourSonder(NkString &code, NkString &erreur) {
		return NkOAuthRetourApp().Sonder(code, erreur);
	}
	/**
	 * @brief Ferme l'écoute de l'application.
	 */
	inline void NkOAuthRetourArreter() {
		NkOAuthRetourApp().Arreter();
	}

} // namespace nkentseu::converse
