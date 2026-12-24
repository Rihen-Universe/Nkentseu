// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkTlsClient.h — LE TLS D'UN CLIENT, SUR UNE SOCKET TCP DEJA CONNECTEE (23/10/2026).
//
// Pour le RTMPS qu'exige Facebook (le Direct de NKCode), et pour tout client de NKNetwork qui en aura besoin.
// Decision de Rodolf (23/10) : « oui » a Schannel, le TLS de WINDOWS -- aucune bibliotheque ajoutee, mbed-TLS
// (Externals/Libs/NKMbedTLS, l'option de NkHTTPClient) n'est pas touche. Hors Windows, IsSupported() est faux et
// Handshake() le dit (NK_NET_PLATFORM_UNSUPPORTED) : rien n'est promis.
// (23/12/2026, nkora-enligne-16) SECOND MOTEUR, mbed-TLS, HORS Windows (Linux, Android ; le wss de NKORA) : quand
// NKNetwork est construit avec NK_ENABLE_TLS=1 (il lie alors NKMbedTLS, licence Apache-2.0 retenue). Memes promesses
// que Schannel : certificat verifie (autorites du systeme et nom d'hote), ou l'epingle ; TLS 1.2 et 1.3. Sans
// NK_ENABLE_TLS, hors Windows, rien ne change (IsSupported() faux). Windows garde Schannel et sa disposition a l'octet.
//
//   NkSocket s;  s.Create(...); s.Connect(adresse);          // le TCP d'abord
//   NkTlsClient tls;
//   if (tls.Handshake(s, "live-api-s.facebook.com") != NkNetResult::NK_NET_OK)  tls.LastError() ...
//   tls.Send(octets, n);  tls.Recv(tampon, taille, lus);  tls.Close();
//
// LE CERTIFICAT DU SERVEUR est verifie par Windows (son magasin de confiance, le nom d'hote attendu, les dates).
// Un refus est DIT : LastError() le nomme, CertificateRejected() est vrai.
// L'EPINGLE (pin) : si `pinnedDer` est donne, le certificat du serveur doit etre EXACTEMENT ces octets DER, et rien
// d'autre n'est cru -- c'est ainsi que les bancs eprouvent le TLS contre un certificat de test cree pour eux, sans
// jamais toucher au magasin de confiance de la machine.
// TLS 1.2 (Facebook, YouTube et Twitch le servent ; TLS 1.3 viendra avec SCH_CREDENTIALS).
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h" // (nkora-enligne-16) NKENTSEU_PLATFORM_WINDOWS : le membre du moteur mbed-TLS
#include "NKNetwork/NkNetworkApi.h"
#include "NKNetwork/Core/NkNetDefines.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace net {

		class NKENTSEU_NETWORK_CLASS_EXPORT NkTlsClient {
			public:
				NkTlsClient() noexcept = default;
				~NkTlsClient() noexcept;
				NkTlsClient(const NkTlsClient &) = delete;
				NkTlsClient &operator=(const NkTlsClient &) = delete;

				/// Vrai la ou ce client sait faire du TLS (Windows : Schannel).
				static bool IsSupported() noexcept;

				/// La poignee de main TLS sur `socket` (TCP, connectee, bloquante). `host` : le nom attendu dans le
				/// certificat (et envoye en SNI). `pinnedDer` / `pinnedSize` : l'epingle (voir l'en-tete), ou nul.
				[[nodiscard]] NkNetResult Handshake(NkSocket &socket, const char *host,
													const uint8 *pinnedDer = nullptr, usize pinnedSize = 0,
													uint32 timeoutMs = 10000) noexcept;

				/// (nkora-enligne-17, 23/12/2026) LA MEME POIGNEE DE MAIN, PAR ETAPES (le jeu : son image ne s'arrete pas
				/// pendant la connexion). Chaque appel avance avec les octets DEJA arrives (Select a 0 ms) et rend la main :
				/// NK_NET_OK et `done` faux : rappeler plus tard (le meme socket, les memes host et epingle) ; NK_NET_OK et
				/// `done` vrai : ouverte ; autre chose : refus (LastError, CertificateRejected). Le premier appel commence ;
				/// le temps total est borne par l'appelant (NkWebSocketClient : openingMs). Seuls les calculs du TLS et
				/// l'envoi de ses petits messages (socket bloquante, quelques centaines d'octets) prennent du temps.
				[[nodiscard]] NkNetResult HandshakeStep(NkSocket &socket, const char *host, const uint8 *pinnedDer,
														usize pinnedSize, bool &done) noexcept;

				/// Chiffre et envoie TOUT `size` octets.
				[[nodiscard]] NkNetResult Send(const void *data, uint32 size) noexcept;

				/// Des octets dechiffres : d'abord ceux deja en attente ; sinon UNE lecture de la socket (bloquante :
				/// l'appeler quand elle est prete, ou quand Pending() est vrai). `outSize` = 0 et NK_NET_OK : un
				/// enregistrement TLS n'est pas encore entier, rappeler. NK_NET_NOT_CONNECTED : le serveur a ferme.
				[[nodiscard]] NkNetResult Recv(void *buffer, uint32 capacity, uint32 &outSize) noexcept;

				/// Des octets deja dechiffres (ou des octets chiffres deja recus) attendent : Recv rendra sans attendre
				/// la socket.
				bool Pending() const noexcept;

				/// Le close_notify, puis le contexte libere (la socket reste a l'appelant).
				void Close() noexcept;

				bool IsOpen() const noexcept {
					return mOpen;
				}

				/// Le dernier refus, en clair (« certificat refuse : ... », « poignee de main : ... »).
				const NkString &LastError() const noexcept {
					return mError;
				}

				/// Vrai si le dernier refus vient du certificat du serveur (non reconnu, mauvais nom, epingle).
				bool CertificateRejected() const noexcept {
					return mCertRejected;
				}

				/// Contre-epreuve des bancs (tls-epingle-ignoree) : l'epingle n'est plus comparee.
				bool mutationEpingleIgnoree = false;
				/// Contre-epreuve des bancs (tls-sans-verification) : sans epingle, AUCUNE verification du certificat.
				bool mutationSansVerification = false;

			private:
				NkSocket *mSocket = nullptr;
				bool mOpen = false;
				bool mCertRejected = false;
				NkString mError;
				NkVector<uint8> mIn;	///< octets CHIFFRES recus, pas encore dechiffres
				NkVector<uint8> mPlain; ///< octets dechiffres, pas encore rendus
				usize mPlainPos = 0;
				// Le contexte Schannel (CredHandle, CtxtHandle, SecPkgContext_StreamSizes), opaque ici : il est decrit
				// dans le .cpp, qui seul inclut les en-tetes de securite de Windows.
				uint64 mCred[2] = {0, 0};
				uint64 mCtx[2] = {0, 0};
				bool mCredOk = false, mCtxOk = false;
				uint32 mHeader = 0, mTrailer = 0, mMaxMessage = 0;
#if !defined(NKENTSEU_PLATFORM_WINDOWS)
				// (nkora-enligne-16, 23/12/2026) L'etat du moteur mbed-TLS (contexte, configuration, alea, autorites),
				// opaque ici, decrit dans le .cpp ; nul hors poignee de main. Hors Windows SEULEMENT : sous Windows la
				// disposition de la classe ne change pas.
				void *mMbed = nullptr;
#endif
				bool Fail(const char *what, int32 status, bool cert) noexcept;
				// (nkora-enligne-17) Les deux moities de la poignee de main, partagees par Handshake (d'un seul tenant,
				// attente `attenteMs` a chaque lecture) et HandshakeStep (par etapes, aucune attente) : un seul code.
				NkNetResult Commencer(NkSocket &socket, const char *host, bool epingle) noexcept;
				NkNetResult Avancer(NkSocket &socket, const char *host, const uint8 *pinnedDer, usize pinnedSize,
									uint32 attenteMs, bool etapes, bool &fini) noexcept;
		};

	} // namespace net
} // namespace nkentseu
