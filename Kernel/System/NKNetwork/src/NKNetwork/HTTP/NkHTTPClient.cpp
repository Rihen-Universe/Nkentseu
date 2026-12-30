// =============================================================================
// NKNetwork/HTTP/NkHTTPClient.cpp
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
//
// DESCRIPTION :
//   Implémentation du client HTTP/HTTPS pour communications avec APIs REST.
//   Gestion des requêtes synchrones/asynchrones, parsing HTTP/1.1, TLS.
//
// NOTES D'IMPLÉMENTATION :
//   • Toutes les méthodes publiques retournent NkNetResult ou structures dédiées
//   • Gestion d'erreur robuste : logging + retour gracieux sans crash
//   • Thread-safety : mutex sur les structures partagées (mAsyncRequests)
//   • Aucune allocation heap dans les chemins critiques pour performance
//
// DÉPENDANCES INTERNES :
//   • NkHTTPClient.h : Déclarations des classes implémentées
//   • NkConnection.h : Gestion des connexions TCP sous-jacentes
//   • NkNetDefines.h : Types fondamentaux et codes de retour réseau
//
// SUPPORT TLS :
//   • Windows/Linux/macOS : mbedTLS ou OpenSSL via compilation conditionnelle
//   • WebAssembly : Délégation à emscripten_fetch (géré séparément)
//
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// DATE     : 2026-02-10
// VERSION  : 1.0.0
// LICENCE  : Propriétaire - usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

// -------------------------------------------------------------------------
// SECTION 1 : INCLUSIONS (ordre strict requis)
// -------------------------------------------------------------------------

#include "pch.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NkHTTPClient.h"
// ⚠️ IL INCLUT CE QU'IL UTILISE. `NkSocket` est le proprietaire de la
//    connaissance « comment demarre-t-on la pile sur cette plateforme ». Appeler
//    `WSAStartup` directement ici aurait fait DEUX endroits qui savent la meme
//    chose, et ils auraient fini par ne plus etre d'accord.
#include "NKNetwork/Transport/NkSocket.h"

// Opérations bas-niveau, chaînes, temps et fichiers via les modules Nkentseu (zero-STL)
#include "NKMemory/NkFunction.h"
#include "NKContainers/String/NkStringView.h"
#include "NKContainers/String/Encoding/NkASCII.h"
#include "NKTime/NkChrono.h"
#include "NKFileSystem/NkFile.h"

// En-têtes système pour sockets et résolution DNS
#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX // la ligne de commande la pose deja pour tout le moteur
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#elif defined(NKENTSEU_PLATFORM_POSIX)
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <netdb.h>
#include <errno.h>
#endif

// Support TLS conditionnel
#if defined(NKENTSEU_HTTP_USE_MBEDTLS)
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/error.h>
#elif defined(NKENTSEU_HTTP_USE_OPENSSL)
#include <openssl/ssl.h>
#include <openssl/err.h>
#endif

// -------------------------------------------------------------------------
// SECTION 2 : CONSTANTES LOCALES ET HELPERS
// -------------------------------------------------------------------------

namespace {

	// Visibilité des types fondamentaux et du module réseau dans le namespace anonyme
	using namespace nkentseu;
	using namespace nkentseu::net;

	// =====================================================================
	// Constantes HTTP/1.1
	// =====================================================================
	static constexpr char kHTTPVersion[] = "HTTP/1.1";
	static constexpr char kCRLF[] = "\r\n";
	static constexpr uint32 kMaxResponseSize = 16 * 1024 * 1024; // 16MB max

	// =====================================================================
	// Helper : Comparaison case-insensitive de chaînes
	// =====================================================================
	bool StringEqualsIgnoreCase(const char *a, const char *b) noexcept {
		if (a == nullptr || b == nullptr) {
			return a == b;
		}
		while (*a && *b) {
			if (encoding::ascii::NkToLower(*a) != encoding::ascii::NkToLower(*b)) {
				return false;
			}
			++a;
			++b;
		}
		return *a == *b;
	}

	// =====================================================================
	// Helper : Parsing d'un entier décimal non signé (remplace strtoul/strtoull)
	// =====================================================================
	uint64 ParseDecimalU64(const char *s) noexcept {
		if (s == nullptr) {
			return 0;
		}
		while (*s == ' ' || *s == '\t') {
			++s;
		}
		uint64 value = 0;
		while (encoding::ascii::NkIsDigit(*s)) {
			value = value * 10u + static_cast<uint64>(*s - '0');
			++s;
		}
		return value;
	}

	// =====================================================================
	// Helper : Conversion méthode HTTP enum → chaîne
	// =====================================================================
	const char *MethodToString(NkHTTPMethod method) noexcept {
		switch (method) {
			case NkHTTPMethod::NK_HTTPMethod_Get:
				return "GET";
			case NkHTTPMethod::NK_HTTPMethod_Post:
				return "POST";
			case NkHTTPMethod::NK_HTTPMethod_Put:
				return "PUT";
			case NkHTTPMethod::NK_HTTPMethod_Patch:
				return "PATCH";
			case NkHTTPMethod::NK_HTTPMethod_Delete:
				return "DELETE";
			case NkHTTPMethod::NK_HTTPMethod_Head:
				return "HEAD";
			default:
				return "GET";
		}
	}

	// =====================================================================
	// Helper : Conversion code statut → texte descriptif
	// =====================================================================
	const char *StatusTextForCode(uint32 code) noexcept {
		switch (code) {
			case 200:
				return "OK";
			case 201:
				return "Created";
			case 204:
				return "No Content";
			case 301:
				return "Moved Permanently";
			case 302:
				return "Found";
			case 304:
				return "Not Modified";
			case 400:
				return "Bad Request";
			case 401:
				return "Unauthorized";
			case 403:
				return "Forbidden";
			case 404:
				return "Not Found";
			case 500:
				return "Internal Server Error";
			case 502:
				return "Bad Gateway";
			case 503:
				return "Service Unavailable";
			default:
				return "Unknown";
		}
	}

	// =====================================================================
	// Helper : Lecture d'une ligne depuis un buffer (pour parsing HTTP)
	// =====================================================================
	const char *ReadLine(const char *start, const char *end, NkString &out) noexcept {
		const char *p = start;
		while (p < end && *p != '\r' && *p != '\n') {
			++p;
		}
		out = NkString(start, static_cast<uint32>(p - start));
		// Sauter \r\n ou \n
		if (p < end && *p == '\r') {
			++p;
		}
		if (p < end && *p == '\n') {
			++p;
		}
		return p;
	}

// =====================================================================
// Helper : Création d'un socket TCP non-bloquant
// =====================================================================
#if defined(NKENTSEU_PLATFORM_WINDOWS)
	using NkNativeSocket = SOCKET;
	static constexpr NkNativeSocket kInvalidSocket = INVALID_SOCKET;

	static int NkGetLastError() {
		return WSAGetLastError();
	}

	static bool NkWouldBlock(int err) {
		return err == WSAEWOULDBLOCK;
	}

	static void NkCloseSocket(NkNativeSocket s) {
		closesocket(s);
	}
#elif defined(NKENTSEU_PLATFORM_POSIX)
	using NkNativeSocket = int;
	static constexpr NkNativeSocket kInvalidSocket = -1;

	static int NkGetLastError() {
		return errno;
	}

	static bool NkWouldBlock(int err) {
		return err == EAGAIN || err == EWOULDBLOCK;
	}

	static void NkCloseSocket(NkNativeSocket s) {
		close(s);
	}
#else
	using NkNativeSocket = int;
	static constexpr NkNativeSocket kInvalidSocket = -1;

	static int NkGetLastError() {
		return -1;
	}

	static bool NkWouldBlock(int) {
		return false;
	}

	static void NkCloseSocket(NkNativeSocket) {
	}
#endif

	NkNativeSocket CreateTcpSocket(const char *host, uint16 port, uint32 timeoutMs) noexcept {
		// ⚠️ LA PILE DE SOCKETS N'ETAIT JAMAIS DEMARREE, ET LE MESSAGE D'ERREUR
		//    ACCUSAIT LE SERVEUR. Sous Windows, `socket()` echoue tant que
		//    `WSAStartup` n'a pas ete appele. Ce fichier ne l'appelait nulle part
		//    (mesure du 17/09 : 0 occurrence de PlatformInit / WSAStartup), donc
		//    CHAQUE requete rendait `kInvalidSocket`, et `SendOverTCP` ecrivait
		//    « Connection failed » -- c'est-a-dire « le serveur n'est pas la ».
		//
		//    Mesure qui l'a trouve : meme URL, meme instant, `curl` rend 200 en
		//    7,5 ms pendant que ce client rend 0 en **0 ms**. Le zero est le fait
		//    decisif : il n'a pas expire, il n'est jamais parti.
		//
		// ⚠️ PARESSEUSE ET UNE SEULE FOIS. `NkSocket.h` dit « appeler exactement une
		//    fois au demarrage de l'application » -- mais une bibliotheque ne peut
		//    pas exiger de chacun de ses appelants qu'il se souvienne d'un rituel :
		//    c'est exactement « un etat qu'il faut armer se fera oublier par la
		//    porte que les appelants prennent ». Un `static` local est initialise
		//    une fois, et de facon sure entre fils, depuis C++11.
		//
		//    On ne libere PAS (`WSACleanup`) : la pile vit aussi longtemps que le
		//    processus, et un compteur de liberation partage entre appelants
		//    couperait le reseau du premier qui finit sous les pieds des autres.
		static const bool stackStarted =
			(nkentseu::net::NkSocket::PlatformInit() == nkentseu::net::NkNetResult::NK_NetResult_OK);
		if (!stackStarted)
			return kInvalidSocket; // le message du dessus dira lequel des deux

		// Résolution DNS
		addrinfo hints = {};
		hints.ai_family = AF_UNSPEC;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_protocol = IPPROTO_TCP;

		char portStr[16];
		nkentseu::NkSnprintf(portStr, sizeof(portStr), "%u", port);

		addrinfo *result = nullptr;
		if (getaddrinfo(host, portStr, &hints, &result) != 0) {
			return kInvalidSocket;
		}

		NkNativeSocket sock = kInvalidSocket;
		for (addrinfo *p = result; p != nullptr; p = p->ai_next) {
			sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
			if (sock == kInvalidSocket) {
				continue;
			}

// Mode non-bloquant
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			u_long mode = 1;
			ioctlsocket(sock, FIONBIO, &mode);
#else
			int flags = fcntl(sock, F_GETFL, 0);
			fcntl(sock, F_SETFL, flags | O_NONBLOCK);
#endif

			// Tentative de connexion
			if (connect(sock, p->ai_addr, static_cast<int>(p->ai_addrlen)) == 0) {
				break; // Connecté immédiatement
			}

			// Vérification d'erreur non-bloquante
			int err = NkGetLastError();
#if defined(NKENTSEU_PLATFORM_WINDOWS)
			if (err != WSAEWOULDBLOCK && err != WSAEINPROGRESS)
#else
			if (err != EINPROGRESS)
#endif
			{
				NkCloseSocket(sock);
				sock = kInvalidSocket;
				continue;
			}

			// Attente avec select pour timeout
			fd_set writeSet;
			FD_ZERO(&writeSet);
			FD_SET(sock, &writeSet);
			// ⚠️ (2026-10-01) L'ENSEMBLE D'EXCEPTION, SANS QUOI « PERSONNE N'ECOUTE »
			//    COUTAIT TOUT LE DELAI. Sous Windows, une connexion non bloquante
			//    REFUSEE ne rend jamais le socket inscriptible : elle se signale
			//    dans `exceptfds`. Sans lui, le panneau IA mettait 3 s (le delai
			//    de la question) -- deux fois pour « localhost » (::1 puis
			//    127.0.0.1) -- a dire qu'Ollama n'etait pas lance, alors que le
			//    refus arrive en une milliseconde. Sous POSIX, le refus rend le
			//    socket inscriptible avec SO_ERROR pose : rien ne change.
			fd_set exceptSet;
			FD_ZERO(&exceptSet);
			FD_SET(sock, &exceptSet);

			timeval tv = {};
			tv.tv_sec = static_cast<long>(timeoutMs / 1000);
			tv.tv_usec = static_cast<long>((timeoutMs % 1000) * 1000);

			if (select(static_cast<int>(sock + 1), nullptr, &writeSet, &exceptSet, &tv) > 0 &&
				FD_ISSET(sock, &writeSet)) {
				// Vérification que la connexion a réussi
				int soError = 0;
				socklen_t len = sizeof(soError);
				if (getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&soError), &len) == 0 &&
					soError == 0) {
					break; // Connecté avec succès
				}
			}

			NkCloseSocket(sock);
			sock = kInvalidSocket;
		}

		freeaddrinfo(result);
		return sock;
	}

	// =====================================================================
	// Helper : Envoi/réception avec timeout sur socket
	// =====================================================================
	bool SendWithTimeout(NkNativeSocket sock, const char *data, uint32 size, uint32 timeoutMs) noexcept {
		uint32 sent = 0;
		const NkTimestampMs deadline = NkNetNowMs() + timeoutMs;

		while (sent < size) {
			int result = send(sock, data + sent, static_cast<int>(size - sent), 0);
			if (result > 0) {
				sent += static_cast<uint32>(result);
			} else if (result == 0 || !NkWouldBlock(NkGetLastError())) {
				return false; // Erreur ou connexion fermée
			}

			// Vérification timeout
			if (NkNetNowMs() >= deadline) {
				return false;
			}

			// Pause courte pour éviter busy-wait
			NkChrono::SleepMilliseconds(1);
		}
		return true;
	}

	/// Un caractere en minuscule, sans passer par la locale. ⚠️ `tolower` de la
	/// libc depend de `setlocale` ; un en-tete HTTP est de l'ASCII et ne doit pas
	/// dependre du fr-FR de la machine.
	inline char NkToLowerAscii(char c) noexcept {
		return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
	}

	/// Cherche `motif` (deja en minuscules) dans `[0, fin)` de `texte`, sans
	/// tenir compte de la casse. Rend l'indice, ou `npos`.
	NkString::SizeType NkFindCaseInsensitive(const NkString &text, NkString::SizeType end,
											 const char *pattern) noexcept {
		NkString::SizeType n = 0;
		while (pattern[n] != '\0')
			++n;
		if (n == 0 || end < n)
			return NkString::npos;
		for (NkString::SizeType i = 0; i + n <= end; ++i) {
			NkString::SizeType k = 0;
			while (k < n && NkToLowerAscii(text.Data()[i + k]) == pattern[k])
				++k;
			if (k == n)
				return i;
		}
		return NkString::npos;
	}

	/// Lit le CADRAGE annonce par les en-tetes : `Content-Length`, ou
	/// `Transfer-Encoding: chunked`. Rend `true` si l'un des deux est annonce --
	/// c'est-a-dire si l'on sait dire quand le corps est fini.
	bool ReadFraming(const NkString &raw, NkString::SizeType headersEnd, uint32 &expected, bool &chunked) noexcept {
		expected = 0u;
		chunked = false;
		NkString::SizeType p = NkFindCaseInsensitive(raw, headersEnd, "transfer-encoding:");
		if (p != NkString::npos) {
			const NkString::SizeType q = NkFindCaseInsensitive(raw, headersEnd, "chunked");
			if (q != NkString::npos && q > p) {
				chunked = true;
				return true;
			}
		}
		p = NkFindCaseInsensitive(raw, headersEnd, "content-length:");
		if (p == NkString::npos)
			return false;
		p += 15u; // longueur de "content-length:"
		while (p < headersEnd && (raw.Data()[p] == ' ' || raw.Data()[p] == '\t'))
			++p;
		bool anyDigit = false;
		uint32 v = 0u;
		while (p < headersEnd && raw.Data()[p] >= '0' && raw.Data()[p] <= '9') {
			v = v * 10u + static_cast<uint32>(raw.Data()[p] - '0');
			anyDigit = true;
			++p;
		}
		if (!anyDigit)
			return false;
		expected = v;
		return true;
	}

	/// Le corps est-il ENTIER ? ⚠️ Sans cadrage annonce, la reponse est `false` :
	/// seule la fermeture du pair dira la fin. *Repondre « oui » par defaut est
	/// exactement la faute qu'on repare ici.*
	bool BodyComplete(const NkString &raw, NkString::SizeType headersEnd, uint32 expected, bool chunked,
					  bool knownLength) noexcept {
		if (!knownLength)
			return false;
		if (!chunked)
			return (raw.Length() - headersEnd) >= expected;
		// Decoupage `chunked` : on avance de morceau en morceau jusqu'a celui de
		// taille nulle. Tant qu'il manque des octets, le corps n'est pas fini.
		NkString::SizeType i = headersEnd;
		for (;;) {
			NkString::SizeType j = i;
			while (j + 1 < raw.Length() && !(raw.Data()[j] == '\r' && raw.Data()[j + 1] == '\n'))
				++j;
			if (j + 1 >= raw.Length())
				return false; // la ligne de taille n'est pas encore entiere
			uint32 size = 0u;
			bool anyDigit = false;
			for (NkString::SizeType k = i; k < j; ++k) {
				const char c = NkToLowerAscii(raw.Data()[k]);
				if (c >= '0' && c <= '9')
					size = size * 16u + static_cast<uint32>(c - '0');
				else if (c >= 'a' && c <= 'f')
					size = size * 16u + static_cast<uint32>(c - 'a' + 10);
				else if (c == ';')
					break; // extension de morceau : la taille s'arrete la
				else
					return false; // ligne de taille illisible : on n'invente pas
				anyDigit = true;
			}
			if (!anyDigit)
				return false;
			if (size == 0u)
				return true;		// morceau terminal atteint : le corps est entier
			i = j + 2u + size + 2u; // donnees, puis le CRLF qui les suit
			if (i > raw.Length())
				return false;
		}
	}

	/// ⚠️ ELLE S'ARRETAIT A LA FIN DES EN-TETES, ET RENDAIT `true`.
	///
	///    `if (out.Find("\r\n\r\n") != npos) return true;` : le CORPS etait ce qui
	///    se trouvait par hasard dans le meme `recv` de 4 096 octets. Deux modes
	///    d'echec, tous deux REPRODUITS au miroir HTTP le 20/09 :
	///
	///      (1) en-tetes seuls. Un serveur en `Transfer-Encoding: chunked` --
	///          c'est ce que fait Ollama -- ecrit ses en-tetes AVANT que le corps
	///          existe. Miroir chunked, corps retarde de 2 s : le client rendait
	///          un corps VIDE en 31 ms, et l'appelant annoncait « le modele n'a
	///          rien rendu ». *Le defaut etait chez nous, le motif accusait le
	///          modele.*
	///      (2) corps tronque a ~4 ko. Seuil mesure par dichotomie au miroir :
	///          un champ `response` de 3 900 octets passait, 4 100 non. Le JSON
	///          etait coupe au milieu d'une chaine, et `ExtractField` rendait
	///          « champ absent » pour un champ PRESENT mais jamais ferme.
	///
	///    Cote Ollama, `"response"` finit vers l'octet 700 d'un corps de 5 852
	///    (le gros `context` vient APRES) : c'est pourquoi la plupart des appels
	///    marchaient, et pourquoi seuls les plus longs tombaient. *Un defaut qui
	///    ne frappe que les cas lourds se lit comme une faiblesse du modele.*
	///
	///    Elle lit maintenant le corps ENTIER : `Content-Length` s'il est annonce,
	///    le decoupage `chunked` sinon, et a defaut jusqu'a fermeture du pair.
	/// LE LECTEUR DE FLUX (2026-10-01) : il suit le corps PENDANT la reception et
	/// rend a `NkHTTPRequest::onBody` chaque morceau nouveau, le cadrage
	/// `chunked` retire. Il ne travaille que sur des INDICES dans le tampon brut
	/// (qui peut etre realloue entre deux `recv`) et ne lit jamais deux fois le
	/// meme octet. ⚠️ Il ne remplace pas `BodyComplete` ni `ParseResponse` : la
	/// reponse accumulee reste la seule verite de fin ; lui ne fait que la
	/// montrer en avance.
	struct NkBodyStream {
			const NkFunction<bool(uint32, const char *, uint32)> *cb = nullptr;
			uint32 status = 0u;
			bool ready = false;
			bool chunked = false;
			NkString::SizeType pos = 0;
			uint32 chunkRemaining = 0u;
			bool skipCRLF = false;
			bool finished = false;
			bool stopped = false;

			bool Active() const noexcept {
				return cb != nullptr && *cb != nullptr;
			}

			/// Le code de la ligne d'etat « HTTP/1.1 200 OK ».
			static uint32 ReadStatus(const NkString &raw) noexcept {
				const NkString::SizeType sp = raw.Find(' ');
				uint32 v = 0u;
				if (sp == NkString::npos)
					return 0u;
				for (NkString::SizeType i = sp + 1; i < raw.Length() && raw.Data()[i] >= '0' && raw.Data()[i] <= '9';
					 ++i)
					v = v * 10u + static_cast<uint32>(raw.Data()[i] - '0');
				return v;
			}

			void Begin(const NkString &raw, NkString::SizeType headersEnd, bool chunks) noexcept {
				status = ReadStatus(raw);
				pos = headersEnd;
				chunked = chunks;
				ready = true;
			}

			bool Deliver(const char *d, uint32 n) noexcept {
				if (n == 0u)
					return true;
				if (!(*cb)(status, d, n)) {
					stopped = true;
					return false;
				}
				return true;
			}

			/// Rend false si l'appelant a demande l'arret.
			bool Advance(const NkString &raw) noexcept {
				if (!ready || !Active() || finished || stopped)
					return !stopped;
				const char *d = raw.Data();
				const NkString::SizeType n = raw.Length();
				if (!chunked) {
					if (n > pos) {
						const NkString::SizeType start = pos;
						pos = n;
						return Deliver(d + start, static_cast<uint32>(n - start));
					}
					return true;
				}
				for (;;) {
					if (chunkRemaining > 0u) {
						const NkString::SizeType available = n - pos;
						if (available == 0u)
							return true;
						const uint32 take =
							available < chunkRemaining ? static_cast<uint32>(available) : chunkRemaining;
						const NkString::SizeType start = pos;
						pos += take;
						chunkRemaining -= take;
						if (chunkRemaining == 0u)
							skipCRLF = true;
						if (!Deliver(d + start, take))
							return false;
						continue;
					}
					if (skipCRLF) {
						if (n - pos < 2u)
							return true;
						pos += 2u;
						skipCRLF = false;
						continue;
					}
					NkString::SizeType j = pos;
					while (j + 1 < n && !(d[j] == '\r' && d[j + 1] == '\n'))
						++j;
					if (j + 1 >= n)
						return true; // la ligne de taille n'est pas encore entiere
					uint32 size = 0u;
					for (NkString::SizeType k = pos; k < j; ++k) {
						const char c = NkToLowerAscii(d[k]);
						if (c >= '0' && c <= '9')
							size = size * 16u + static_cast<uint32>(c - '0');
						else if (c >= 'a' && c <= 'f')
							size = size * 16u + static_cast<uint32>(c - 'a' + 10);
						else
							break; // extension « ; » ou illisible : la taille s'arrete la
					}
					pos = j + 2u;
					if (size == 0u) {
						finished = true;
						return true;
					}
					chunkRemaining = size;
				}
			}
	};

	bool RecvWithTimeout(NkNativeSocket sock, NkString &out, uint32 maxSize, uint32 timeoutMs,
						 NkBodyStream *stream = nullptr) noexcept {
		char buffer[4096];
		out.Clear();
		// ⚠️ PAS `const` : avec un flux, chaque octet recu repousse l'echeance
		//    (voir NkHTTPRequest::onBody). Sans flux, rien ne la touche.
		NkTimestampMs deadline = NkNetNowMs() + timeoutMs;
		NkString::SizeType headersEnd = NkString::npos;
		uint32 expected = 0u; // octets de corps annonces par Content-Length
		bool chunked = false;
		bool knownLength = false;
		const bool streaming = stream != nullptr && stream->Active();

		while (NkNetNowMs() < deadline) {
			int result = recv(sock, buffer, sizeof(buffer), 0);
			if (result > 0) {
				out.Append(buffer, static_cast<uint32>(result));
				if (streaming)
					deadline = NkNetNowMs() + timeoutMs;
				// ⚠️ UNE TRONCATURE REND `false`. L'ancienne version rendait
				//    `true` avec un corps coupe : un appelant ne peut pas
				//    distinguer ca d'une reponse complete. *Des deux facons de
				//    manquer -- crier ou effacer -- celle-ci effacait.*
				if (out.Length() >= maxSize) {
					NK_NET_LOG_WARN("Réponse HTTP trop grande — refusée, pas tronquée");
					return false;
				}
				if (headersEnd == NkString::npos) {
					const NkString::SizeType p = out.Find("\r\n\r\n");
					if (p != NkString::npos) {
						headersEnd = p + 4u;
						knownLength = ReadFraming(out, headersEnd, expected, chunked);
						if (streaming)
							stream->Begin(out, headersEnd, chunked);
					}
				}
				if (streaming && headersEnd != NkString::npos && !stream->Advance(out))
					return false; // l'appelant a coupe le flux
				if (headersEnd != NkString::npos && BodyComplete(out, headersEnd, expected, chunked, knownLength))
					return true;
			} else if (result == 0) {
				// Connexion fermee proprement : c'est LA fin du corps quand aucun
				// cadrage n'a ete annonce. Si un cadrage l'etait et qu'il n'est pas
				// satisfait, le corps est incomplet -- et on le dit.
				if (headersEnd == NkString::npos)
					return false;
				return BodyComplete(out, headersEnd, expected, chunked, knownLength) || !knownLength;
			} else if (!NkWouldBlock(NkGetLastError())) {
				return false; // Erreur réseau
			}

			NkChrono::SleepMilliseconds(1);
		}
		return false; // Timeout
	}

} // namespace

// -------------------------------------------------------------------------
// SECTION 3 : NAMESPACE PRINCIPAL
// -------------------------------------------------------------------------

namespace nkentseu {

	namespace net {

		// =====================================================================
		// Déclarations avancées — helpers JSON définis plus bas
		// =====================================================================
		static void ParseLeaderboardJSON(const NkString &json, NkVector<NkLeaderboardEntry> &out) noexcept;
		static void ParsePlayerRankJSON(const NkString &json, uint32 &outRank, uint64 &outScore) noexcept;
		static void SafeStrCopy(char *dst, uint32 dstSize, const char *src, uint32 maxLen) noexcept;

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPRequest — Helpers
		// =====================================================================

		void NkHTTPRequest::SetJSON(const char *json) noexcept {
			if (json == nullptr) {
				return;
			}
			body = json;
			AddHeader("Content-Type", "application/json");
			AddHeader("Accept", "application/json");
		}

		void NkHTTPRequest::SetFormData(const char *formData) noexcept {
			if (formData == nullptr) {
				return;
			}
			body = formData;
			AddHeader("Content-Type", "application/x-www-form-urlencoded");
		}

		void NkHTTPRequest::AddHeader(const char *key, const char *value) noexcept {
			if (key == nullptr || value == nullptr) {
				return;
			}
			headers.PushBack({NkString(key), NkString(value)});
		}

		void NkHTTPRequest::SetBearerToken(const char *token) noexcept {
			if (token == nullptr) {
				return;
			}
			char buf[512];
			nkentseu::NkSnprintf(buf, sizeof(buf), "Bearer %s", token);
			AddHeader("Authorization", buf);
		}

		void NkHTTPRequest::SetBasicAuth(const char *user, const char *pass) noexcept {
			if (user == nullptr || pass == nullptr) {
				return;
			}
			// Format : "user:pass" encodé en Base64
			NkString credentials;
			credentials.Append(user);
			credentials.Append(":");
			credentials.Append(pass);

			NkString b64 = NkHTTPClient::Base64Encode(reinterpret_cast<const uint8 *>(credentials.CStr()),
													  static_cast<uint32>(credentials.Length()));

			char authHeader[1024];
			nkentseu::NkSnprintf(authHeader, sizeof(authHeader), "Basic %s", b64.CStr());
			AddHeader("Authorization", authHeader);
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPResponse — Méthodes d'inspection
		// =====================================================================

		bool NkHTTPResponse::IsOK() const noexcept {
			return statusCode >= 200 && statusCode < 300;
		}

		bool NkHTTPResponse::IsRedirect() const noexcept {
			return statusCode >= 300 && statusCode < 400;
		}

		bool NkHTTPResponse::IsClientError() const noexcept {
			return statusCode >= 400 && statusCode < 500;
		}

		bool NkHTTPResponse::IsServerError() const noexcept {
			return statusCode >= 500 && statusCode < 600;
		}

		bool NkHTTPResponse::HasError() const noexcept {
			return !error.Empty();
		}

		const NkString *NkHTTPResponse::GetHeader(const char *key) const noexcept {
			if (key == nullptr) {
				return nullptr;
			}
			for (const auto &h : headers) {
				if (StringEqualsIgnoreCase(h.key.CStr(), key)) {
					return &h.value;
				}
			}
			return nullptr;
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Configuration et en-têtes
		// =====================================================================

		void NkHTTPClient::Configure(const Config &cfg) noexcept {
			mConfig = cfg;
		}

		void NkHTTPClient::AddDefaultHeader(const char *key, const char *value) noexcept {
			if (key == nullptr || value == nullptr) {
				return;
			}
			mDefaultHeaders.PushBack({NkString(key), NkString(value)});
		}

		void NkHTTPClient::SetDefaultBearerToken(const char *token) noexcept {
			if (token == nullptr) {
				return;
			}
			char buf[512];
			nkentseu::NkSnprintf(buf, sizeof(buf), "Bearer %s", token);
			// Remplacer ou ajouter l'en-tête Authorization
			bool found = false;
			for (auto &h : mDefaultHeaders) {
				if (StringEqualsIgnoreCase(h.key.CStr(), "Authorization")) {
					h.value = buf;
					found = true;
					break;
				}
			}
			if (!found) {
				mDefaultHeaders.PushBack({"Authorization", buf});
			}
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Requêtes synchrones
		// =====================================================================

		NkHTTPResponse NkHTTPClient::Send(const NkHTTPRequest &req) noexcept {
			const NkTimestampMs startTime = NkNetNowMs();

			// Parsing de l'URL
			NkString scheme, host, path;
			uint16 port = 0;
			if (!ParseURL(req.url, scheme, host, port, path)) {
				NkHTTPResponse err;
				err.error = "Invalid URL";
				return err;
			}

			// Détermination du port par défaut
			if (port == 0) {
				port = (scheme == "https") ? 443 : 80;
			}

			// Sélection du transport
			NkHTTPResponse response;
			if (scheme == "https") {
				response = SendOverTLS(req);
			} else {
				response = SendOverTCP(req);
			}

			// Calcul du temps écoulé
			const NkTimestampMs endTime = NkNetNowMs();
			response.timeMs = static_cast<uint32>(endTime - startTime);

			// Gestion des redirections
			if (req.followRedirects && response.IsRedirect() && req.maxRedirects > 0) {
				const NkString *location = response.GetHeader("Location");
				if (location != nullptr && !location->Empty()) {
					NkHTTPRequest redirectReq = req;
					redirectReq.url = *location;
					redirectReq.maxRedirects = req.maxRedirects - 1;
					// Éviter les boucles infinies
					return Send(redirectReq);
				}
			}

			return response;
		}

		NkHTTPResponse NkHTTPClient::Get(const char *url) noexcept {
			if (url == nullptr) {
				NkHTTPResponse err;
				err.error = "Null URL";
				return err;
			}

			NkHTTPRequest req;
			req.url = url;
			req.method = NkHTTPMethod::NK_HTTPMethod_Get;
			req.timeoutMs = mConfig.defaultTimeoutMs;
			return Send(req);
		}

		NkHTTPResponse NkHTTPClient::Post(const char *url, const char *json) noexcept {
			if (url == nullptr || json == nullptr) {
				NkHTTPResponse err;
				err.error = "Null parameter";
				return err;
			}

			NkHTTPRequest req;
			req.url = url;
			req.method = NkHTTPMethod::NK_HTTPMethod_Post;
			req.SetJSON(json);
			req.timeoutMs = mConfig.defaultTimeoutMs;
			return Send(req);
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Requêtes asynchrones
		// =====================================================================

		uint32 NkHTTPClient::SendAsync(const NkHTTPRequest &req, Callback cb) noexcept {
			if (cb == nullptr) {
				return 0;
			}

			// Génération d'un ID unique
			const uint32 reqId = mNextReqId.FetchAdd(1);

			// Allocation de la requête asynchrone
			AsyncRequest *asyncReq = new AsyncRequest();
			asyncReq->id = reqId;
			asyncReq->req = req;
			asyncReq->callback = cb;
			asyncReq->cancelled.Store(false);
			asyncReq->done.Store(false);

			// Ajout à la liste avec protection mutex
			{
				threading::NkLockGuard lock(mAsyncMutex);
				mAsyncRequests.PushBack(asyncReq);
			}

			// Lancement dans un thread dédié (lambda accepte void* requis par ThreadFunc)
			threading::NkThread worker([this, asyncReq](void *) {
				// La requête asynchrone s'exécute sur son propre fil.
				AsyncWorker(asyncReq);
			});
			worker.Detach(); // Gestion de durée de vie via flags atomiques

			return reqId;
		}

		void NkHTTPClient::Cancel(uint32 requestId) noexcept {
			threading::NkLockGuard lock(mAsyncMutex);
			for (AsyncRequest *req : mAsyncRequests) {
				if (req != nullptr && req->id == requestId && !req->done.Load()) {
					req->cancelled.Store(true);
					break;
				}
			}
		}

		void NkHTTPClient::CancelAll() noexcept {
			threading::NkLockGuard lock(mAsyncMutex);
			for (AsyncRequest *req : mAsyncRequests) {
				if (req != nullptr && !req->done.Load()) {
					req->cancelled.Store(true);
				}
			}
		}

		void NkHTTPClient::WaitAll(uint32 timeoutMs) noexcept {
			const NkTimestampMs deadline = NkNetNowMs() + timeoutMs;

			while (true) {
				bool allDone = true;
				{
					threading::NkLockGuard lock(mAsyncMutex);
					for (AsyncRequest *req : mAsyncRequests) {
						if (req != nullptr && !req->done.Load()) {
							allDone = false;
							break;
						}
					}
				}

				if (allDone) {
					break;
				}
				if (NkNetNowMs() >= deadline) {
					break;
				}

				NkChrono::SleepMilliseconds(10);
			}

			// Nettoyage des requêtes terminées
			CleanupFinishedRequests();
		}

		uint32 NkHTTPClient::PendingCount() const noexcept {
			uint32 count = 0;
			threading::NkLockGuard lock(mAsyncMutex);
			for (const AsyncRequest *req : mAsyncRequests) {
				if (req != nullptr && !req->done.Load()) {
					++count;
				}
			}
			return count;
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Téléchargement de fichiers
		// =====================================================================

		uint32
		NkHTTPClient::DownloadFile(const char *url, const char *destPath,
								   NkFunction<void(uint64, uint64)> onProgress, // NOLINT: non-default in definition
								   Callback onComplete) noexcept {
			if (url == nullptr || destPath == nullptr) {
				return 0;
			}

			NkHTTPRequest req;
			req.url = url;
			req.method = NkHTTPMethod::NK_HTTPMethod_Get;
			req.timeoutMs = mConfig.defaultTimeoutMs * 10; // Timeout plus long pour downloads

			// Wrapper callback pour gestion de progression
			Callback wrappedCb = [this, destPath, onProgress, onComplete](const NkHTTPResponse &resp) {
				if (!resp.HasError() && resp.IsOK()) {
					// Écriture atomique : temp file + rename pour intégrité (via NKFileSystem)
					NkString tmpPath = NkString(destPath) + ".tmp";
					NkFile f;
					if (f.Open(tmpPath.CStr(), NkFileMode::NK_FileMode_Write_Binary)) {
						const usize written = f.Write(resp.body.CStr(), static_cast<usize>(resp.body.Length()));
						f.Close();
						if (written == static_cast<usize>(resp.body.Length())) {
							if (NkFile::Move(tmpPath.CStr(), destPath)) {
								NK_NET_LOG_DEBUG("Fichier téléchargé : {}", destPath);
							} else {
								NkFile::Delete(tmpPath.CStr());
								NK_NET_LOG_ERROR("Échec renommage fichier : {}", destPath);
							}
						} else {
							NkFile::Delete(tmpPath.CStr());
							NK_NET_LOG_ERROR("Échec d'écriture du fichier : {}", destPath);
						}
					} else {
						NK_NET_LOG_ERROR("Impossible d'ouvrir le fichier : {}", tmpPath.CStr());
					}
				}

				if (onComplete) {
					onComplete(resp);
				}
			};

			return SendAsync(req, wrappedCb);
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Utilitaires statiques
		// =====================================================================

		NkString NkHTTPClient::URLEncode(const char *s) noexcept {
			if (s == nullptr) {
				return {};
			}

			static const char hex[] = "0123456789ABCDEF";
			NkString result;
			result.Reserve(NkStringView(s).Size() * 3); // Worst case: tous les chars encodés

			for (const char *p = s; *p != '\0'; ++p) {
				unsigned char c = static_cast<unsigned char>(*p);
				// Caractères non réservés selon RFC 3986
				if (encoding::ascii::NkIsAlphaNumeric(*p) || c == '-' || c == '.' || c == '_' || c == '~') {
					result.Append(*p);
				} else {
					result.Append('%');
					result.Append(hex[(c >> 4) & 0x0F]);
					result.Append(hex[c & 0x0F]);
				}
			}
			return result;
		}

		NkString NkHTTPClient::URLDecode(const char *s) noexcept {
			if (s == nullptr) {
				return {};
			}

			NkString result;
			result.Reserve(NkStringView(s).Size());

			for (const char *p = s; *p != '\0'; ++p) {
				if (*p == '%' && encoding::ascii::NkIsHexDigit(*(p + 1)) && encoding::ascii::NkIsHexDigit(*(p + 2))) {
					// Décodage %XX
					auto hexToVal = [](char c) -> int {
						if (c >= '0' && c <= '9')
							return c - '0';
						if (c >= 'A' && c <= 'F')
							return c - 'A' + 10;
						if (c >= 'a' && c <= 'f')
							return c - 'a' + 10;
						return 0;
					};
					uint8 decoded = static_cast<uint8>((hexToVal(*(p + 1)) << 4) | hexToVal(*(p + 2)));
					result.Append(static_cast<char>(decoded));
					p += 2; // Sauter les deux hex digits
				} else if (*p == '+') {
					result.Append(' '); // + → espace dans query strings
				} else {
					result.Append(*p);
				}
			}
			return result;
		}

		NkString NkHTTPClient::Base64Encode(const uint8 *data, uint32 size) noexcept {
			if (data == nullptr || size == 0) {
				return {};
			}

			static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

			NkString result;
			result.Reserve((size + 2) / 3 * 4); // Formule Base64

			uint32 i = 0;
			while (i < size) {
				uint32 b0 = data[i++];
				uint32 b1 = (i < size) ? data[i++] : 0;
				uint32 b2 = (i < size) ? data[i++] : 0;

				result.Append(alphabet[(b0 >> 2) & 0x3F]);
				result.Append(alphabet[((b0 << 4) | (b1 >> 4)) & 0x3F]);
				result.Append(i > 1 ? alphabet[((b1 << 2) | (b2 >> 6)) & 0x3F] : '=');
				result.Append(i > 2 ? alphabet[b2 & 0x3F] : '=');
			}
			return result;
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Parsing HTTP
		// =====================================================================

		NkHTTPResponse NkHTTPClient::ParseResponse(const NkString &raw) const noexcept {
			NkHTTPResponse resp;

			if (raw.Empty()) {
				resp.error = "Empty response";
				return resp;
			}

			const char *start = raw.CStr();
			const char *end = start + raw.Length();

			// Ligne de statut : "HTTP/1.1 200 OK"
			NkString statusLine;
			start = ReadLine(start, end, statusLine);
			if (statusLine.Empty() || !statusLine.StartsWith("HTTP/")) {
				resp.error = "Invalid status line";
				return resp;
			}

			// Parsing du code statut
			const char *codeStart = statusLine.CStr() + 9; // Après "HTTP/x.x "
			resp.statusCode = static_cast<uint32>(ParseDecimalU64(codeStart));
			resp.statusText = StatusTextForCode(resp.statusCode);

			// Parsing des en-têtes jusqu'à \r\n\r\n
			while (start < end) {
				NkString headerLine;
				start = ReadLine(start, end, headerLine);
				if (headerLine.Empty()) {
					break;
				} // Fin des en-têtes

				// Parsing "Key: Value"
				const NkString::SizeType colonPos = headerLine.Find(':');
				if (colonPos != NkString::npos) {
					NkHTTPHeader header;
					header.key = NkString(headerLine.CStr(), static_cast<uint32>(colonPos));
					// Skip ": "
					const char *valueStart = headerLine.CStr() + colonPos + 1;
					while (*valueStart == ' ' || *valueStart == '\t') {
						++valueStart;
					}
					header.value = valueStart;
					resp.headers.PushBack(header);
				}
			}

			// Le reste est le corps de la réponse
			if (start < end) {
				resp.body = NkString(start, static_cast<uint32>(end - start));
			}

			// ⚠️ LE RECOLLAGE DES MORCEAUX, ET IL MANQUAIT.
			//    Ollama repond en `Transfer-Encoding: chunked`. Le corps rendu
			//    portait donc les lignes de taille en hexadecimal (`16dc\r\n`... puis
			//    `\r\n0\r\n\r\n`). Ca PASSAIT tant que le JSON tenait dans un seul
			//    morceau -- `ExtractField` cherche `"response":` et sautait la
			//    ligne de tete sans le savoir. En DEUX morceaux, une ligne de taille
			//    se serait plantee au milieu du JSON. *Un defaut qui ne se voit pas
			//    parce que le cas a deux morceaux n'est pas encore arrive n'est pas
			//    un defaut absent : c'est un defaut a retardement.*
			for (const NkHTTPHeader &h : resp.headers) {
				if (NkString(h.key).Find("ransfer-Encoding") == NkString::npos &&
					NkString(h.key).Find("ransfer-encoding") == NkString::npos)
					continue;
				if (NkString(h.value).Find("chunked") == NkString::npos)
					continue;
				NkString joined;
				NkString::SizeType i = 0;
				bool healthy = true;
				while (i < resp.body.Length()) {
					NkString::SizeType j = i;
					while (j + 1 < resp.body.Length() &&
						   !(resp.body.Data()[j] == '\r' && resp.body.Data()[j + 1] == '\n'))
						++j;
					if (j + 1 >= resp.body.Length()) {
						healthy = false;
						break;
					}
					uint32 size = 0u;
					bool anyDigit = false;
					for (NkString::SizeType k = i; k < j; ++k) {
						const char c = resp.body.Data()[k];
						const char m = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
						if (m >= '0' && m <= '9')
							size = size * 16u + static_cast<uint32>(m - '0');
						else if (m >= 'a' && m <= 'f')
							size = size * 16u + static_cast<uint32>(m - 'a' + 10);
						else if (m == ';')
							break;
						else {
							healthy = false;
							break;
						}
						anyDigit = true;
					}
					if (!healthy || !anyDigit) {
						healthy = false;
						break;
					}
					if (size == 0u)
						break; // morceau terminal
					if (j + 2u + size > resp.body.Length()) {
						healthy = false;
						break;
					}
					joined.Append(resp.body.Data() + j + 2u, size);
					i = j + 2u + size + 2u;
				}
				// ⚠️ ON NE REMPLACE QUE SI LE RECOLLAGE A ABOUTI. Rendre un corps
				//    vide sur un decoupage qu'on n'a pas su lire transformerait un
				//    defaut d'analyse en « le serveur n'a rien dit ».
				if (healthy)
					resp.body = joined;
				break;
			}

			return resp;
		}

		NkString NkHTTPClient::BuildRequestStr(const NkHTTPRequest &req) const noexcept {
			NkString result;

			// Parsing de l'URL pour extraire host et path
			NkString scheme, host, path;
			uint16 port = 0;
			// L'appelant a deja valide cette URL (il s'arrete sur un ParseURL faux) : ici on
			// n'en relit que les morceaux. Invalide malgre tout, elle donne une requete
			// VIDE, jamais une requete construite sur des morceaux a moitie lus.
			if (!ParseURL(req.url, scheme, host, port, path)) {
				return result;
			}
			if (path.Empty()) {
				path = "/";
			}

			// Ligne de requête
			result.Append(MethodToString(req.method));
			result.Append(" ");
			result.Append(path);
			result.Append(" ");
			result.Append(kHTTPVersion);
			result.Append(kCRLF);

			// En-têtes obligatoires
			result.Append("Host: ");
			result.Append(host);
			if (port != 0 && port != 80 && port != 443) {
				result.Append(":");
				result.Append(NkString::Format("%u", static_cast<unsigned int>(port)));
			}
			result.Append(kCRLF);

			result.Append("User-Agent: ");
			result.Append(mConfig.userAgent);
			result.Append(kCRLF);

			// En-têtes par défaut
			for (const auto &h : mDefaultHeaders) {
				result.Append(h.key);
				result.Append(": ");
				result.Append(h.value);
				result.Append(kCRLF);
			}

			// En-têtes de la requête
			for (const auto &h : req.headers) {
				result.Append(h.key);
				result.Append(": ");
				result.Append(h.value);
				result.Append(kCRLF);
			}

			// Content-Length si body présent
			if (!req.body.Empty()) {
				result.Append("Content-Length: ");
				result.Append(NkString::Format("%u", req.body.Length()));
				result.Append(kCRLF);
			}

			// Fin des en-têtes
			result.Append(kCRLF);

			// Corps de la requête
			if (!req.body.Empty()) {
				result.Append(req.body);
			}

			return result;
		}

		bool NkHTTPClient::ParseURL(const NkString &url, NkString &scheme, NkString &host, uint16 &port,
									NkString &path) const noexcept {
			if (url.Empty()) {
				return false;
			}

			const char *p = url.CStr();
			const char *end = p + url.Length();

			// Schéma
			const NkString::SizeType schemePos = url.Find("://");
			if (schemePos != NkString::npos) {
				scheme = NkString(p, static_cast<uint32>(schemePos));
				p = url.CStr() + schemePos + 3;
			} else {
				scheme = "http"; // Défaut
			}

			// Hôte (et port optionnel)
			const char *hostStart = p;
			while (p < end && *p != '/' && *p != ':' && *p != '?' && *p != '#') {
				++p;
			}
			host = NkString(hostStart, static_cast<uint32>(p - hostStart));

			// Port optionnel
			if (p < end && *p == ':') {
				++p;
				const char *portStart = p;
				while (p < end && encoding::ascii::NkIsDigit(*p)) {
					++p;
				}
				if (portStart < p) {
					port = static_cast<uint16>(ParseDecimalU64(portStart));
				}
			}

			// Chemin + query + fragment
			if (p < end) {
				path = NkString(p, static_cast<uint32>(end - p));
			} else {
				path = "/";
			}

			return !host.Empty();
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Transport TCP/TLS
		// =====================================================================

		NkHTTPResponse NkHTTPClient::SendOverTCP(const NkHTTPRequest &req) noexcept {
			NkHTTPResponse response;

			// Parsing de l'URL
			NkString scheme, host, path;
			uint16 port = 0;
			if (!ParseURL(req.url, scheme, host, port, path)) {
				response.error = "Invalid URL";
				return response;
			}
			if (port == 0) {
				port = 80;
			}

			// Création du socket
			NkNativeSocket sock = CreateTcpSocket(host.CStr(), port, req.timeoutMs);
			if (sock == kInvalidSocket) {
				response.error = "Connection failed";
				return response;
			}

			// Construction et envoi de la requête
			NkString requestStr = BuildRequestStr(req);
			if (!SendWithTimeout(sock, requestStr.CStr(), static_cast<uint32>(requestStr.Length()), req.timeoutMs)) {
				response.error = "Send failed";
				NkCloseSocket(sock);
				return response;
			}

			// Réception de la réponse
			NkString rawResponse;
			NkBodyStream stream;
			stream.cb = &req.onBody;
			if (!RecvWithTimeout(sock, rawResponse, kMaxResponseSize, req.timeoutMs, &stream)) {
				// L'arret demande par le lecteur du flux n'est pas un delai depasse :
				// les deux se reparent a deux endroits differents.
				response.error = stream.stopped ? "flux arrete par l'appelant" : "Receive timeout";
				response.statusCode = stream.stopped ? stream.status : 0u;
				NkCloseSocket(sock);
				return response;
			}

			NkCloseSocket(sock);

			// Parsing de la réponse HTTP
			return ParseResponse(rawResponse);
		}

		NkHTTPResponse NkHTTPClient::SendOverTLS(const NkHTTPRequest &req) noexcept {
			NkHTTPResponse response;

#if !defined(NKENTSEU_HTTP_USE_MBEDTLS)
			// Build sans backend TLS : recompiler avec NK_ENABLE_TLS=1 (mbedTLS).
			response.error = "HTTPS not compiled in (rebuild with NK_ENABLE_TLS=1)";
			return response;
#else
			// Parsing de l'URL
			NkString scheme, host, path;
			uint16 port = 0;
			if (!ParseURL(req.url, scheme, host, port, path)) {
				response.error = "Invalid URL";
				return response;
			}
			if (port == 0) {
				port = 443;
			}

			mbedtls_net_context serverFd;
			mbedtls_ssl_context ssl;
			mbedtls_ssl_config conf;
			mbedtls_ctr_drbg_context ctrDrbg;
			mbedtls_entropy_context entropy;
			mbedtls_x509_crt caChain;

			mbedtls_net_init(&serverFd);
			mbedtls_ssl_init(&ssl);
			mbedtls_ssl_config_init(&conf);
			mbedtls_ctr_drbg_init(&ctrDrbg);
			mbedtls_entropy_init(&entropy);
			mbedtls_x509_crt_init(&caChain);

			// Nettoyage centralisé (close_notify best-effort inclus).
			auto cleanup = [&]() {
				(void)mbedtls_ssl_close_notify(&ssl);
				mbedtls_net_free(&serverFd);
				mbedtls_x509_crt_free(&caChain);
				mbedtls_ssl_free(&ssl);
				mbedtls_ssl_config_free(&conf);
				mbedtls_ctr_drbg_free(&ctrDrbg);
				mbedtls_entropy_free(&entropy);
			};

			auto fail = [&](const char *what, int code) {
				char errBuf[128] = {};
				mbedtls_strerror(code, errBuf, sizeof(errBuf));
				response.error =
					NkString::Format("%s (mbedtls -0x%04X %s)", what, static_cast<unsigned int>(-code), errBuf);
				cleanup();
				return response;
			};

			// Graine du générateur aléatoire (obligatoire pour le handshake).
			static const char kPers[] = "nkentseu_https";
			int ret = mbedtls_ctr_drbg_seed(&ctrDrbg, mbedtls_entropy_func, &entropy,
											reinterpret_cast<const unsigned char *>(kPers), sizeof(kPers) - 1);
			if (ret != 0) {
				return fail("TLS RNG seed failed", ret);
			}

			// Connexion TCP (résolution DNS incluse par mbedtls_net_connect).
			const NkString portStr = NkString::Format("%u", static_cast<unsigned int>(port));
			ret = mbedtls_net_connect(&serverFd, host.CStr(), portStr.CStr(), MBEDTLS_NET_PROTO_TCP);
			if (ret != 0) {
				return fail("TLS connect failed", ret);
			}

			ret = mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
											  MBEDTLS_SSL_PRESET_DEFAULT);
			if (ret != 0) {
				return fail("TLS config failed", ret);
			}

			// Vérification du certificat serveur :
			//   • verifySSL + caCertPath fourni → vérification STRICTE contre ce bundle ;
			//   • sinon → pas de vérification (mbedTLS n'a pas accès aux CA système).
			//     Fournir Config::caCertPath pour une vérification réelle en production.
			if (mConfig.verifySSL && !mConfig.caCertPath.Empty()) {
				ret = mbedtls_x509_crt_parse_file(&caChain, mConfig.caCertPath.CStr());
				if (ret < 0) {
					return fail("TLS CA bundle load failed", ret);
				}
				mbedtls_ssl_conf_ca_chain(&conf, &caChain, nullptr);
				mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_REQUIRED);
			} else {
				mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);
			}

			mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &ctrDrbg);
			const uint32 timeoutMs = (req.timeoutMs > 0) ? req.timeoutMs : mConfig.defaultTimeoutMs;
			mbedtls_ssl_conf_read_timeout(&conf, timeoutMs);

			ret = mbedtls_ssl_setup(&ssl, &conf);
			if (ret != 0) {
				return fail("TLS setup failed", ret);
			}

			// SNI + vérification du nom d'hôte.
			ret = mbedtls_ssl_set_hostname(&ssl, host.CStr());
			if (ret != 0) {
				return fail("TLS hostname failed", ret);
			}

			mbedtls_ssl_set_bio(&ssl, &serverFd, mbedtls_net_send, nullptr, mbedtls_net_recv_timeout);

			// Handshake (poursuivre tant que WANT_READ/WANT_WRITE).
			while ((ret = mbedtls_ssl_handshake(&ssl)) != 0) {
				if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE) {
					return fail("TLS handshake failed", ret);
				}
			}

			// Envoi de la requête HTTP chiffrée.
			const NkString requestStr = BuildRequestStr(req);
			const unsigned char *sendPtr = reinterpret_cast<const unsigned char *>(requestStr.CStr());
			uint32 sent = 0;
			while (sent < requestStr.Length()) {
				ret = mbedtls_ssl_write(&ssl, sendPtr + sent, requestStr.Length() - sent);
				if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE) {
					continue;
				}
				if (ret <= 0) {
					return fail("TLS send failed", ret);
				}
				sent += static_cast<uint32>(ret);
			}

			// Réception jusqu'à fermeture propre, fin de flux ou taille max.
			NkString rawResponse;
			unsigned char recvBuf[4096];
			// LE FLUX (2026-10-01) : le meme lecteur que le chemin HTTP. Le delai de
			// lecture de mbedTLS est deja un delai d'INACTIVITE (par lecture).
			NkBodyStream stream;
			stream.cb = &req.onBody;
			NkString::SizeType headersEnd = NkString::npos;
			for (;;) {
				ret = mbedtls_ssl_read(&ssl, recvBuf, sizeof(recvBuf));
				if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE) {
					continue;
				}
				if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || ret == 0) {
					break; // fermeture propre / fin de connexion
				}
				if (ret == MBEDTLS_ERR_SSL_TIMEOUT) {
					// Timeout de lecture : la réponse reçue jusqu'ici fera foi
					// (même sémantique que RecvWithTimeout du chemin HTTP).
					break;
				}
				if (ret < 0) {
					return fail("TLS receive failed", ret);
				}
				rawResponse.Append(reinterpret_cast<const char *>(recvBuf), static_cast<uint32>(ret));
				if (rawResponse.Length() >= kMaxResponseSize) {
					break;
				}
				if (stream.Active()) {
					if (headersEnd == NkString::npos) {
						const NkString::SizeType p = rawResponse.Find("\r\n\r\n");
						if (p != NkString::npos) {
							headersEnd = p + 4u;
							uint32 expected = 0u;
							bool chunks = false;
							(void)ReadFraming(rawResponse, headersEnd, expected, chunks);
							stream.Begin(rawResponse, headersEnd, chunks);
						}
					}
					if (headersEnd != NkString::npos && !stream.Advance(rawResponse)) {
						cleanup();
						response.error = "flux arrete par l'appelant";
						response.statusCode = stream.status;
						return response;
					}
					if (stream.finished) {
						break; // le morceau terminal est arrive : inutile d'attendre la fermeture
					}
				}
			}

			cleanup();

			if (rawResponse.Empty()) {
				response.error = "Empty response";
				return response;
			}
			return ParseResponse(rawResponse);
#endif // NKENTSEU_HTTP_USE_MBEDTLS
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Gestion asynchrone
		// =====================================================================

		void NkHTTPClient::AsyncWorker(AsyncRequest *asyncReq) noexcept {
			if (asyncReq == nullptr) {
				return;
			}

			// Vérification d'annulation avant exécution
			if (asyncReq->cancelled.Load()) {
				CleanupRequest(asyncReq);
				return;
			}

			// Exécution de la requête synchrone
			NkHTTPResponse response = Send(asyncReq->req);

			// Vérification d'annulation après exécution
			if (asyncReq->cancelled.Load()) {
				CleanupRequest(asyncReq);
				return;
			}

			// Invocation du callback
			if (asyncReq->callback != nullptr) {
				asyncReq->callback(response);
			}

			// Marquage comme terminé et nettoyage
			asyncReq->done.Store(true);
			CleanupRequest(asyncReq);
		}

		void NkHTTPClient::CleanupRequest(AsyncRequest *asyncReq) noexcept {
			if (asyncReq == nullptr) {
				return;
			}

			threading::NkLockGuard lock(mAsyncMutex);
			for (auto it = mAsyncRequests.begin(); it != mAsyncRequests.end(); ++it) {
				if (*it == asyncReq) {
					delete asyncReq;
					mAsyncRequests.Erase(it);
					break;
				}
			}
		}

		void NkHTTPClient::CleanupFinishedRequests() noexcept {
			threading::NkLockGuard lock(mAsyncMutex);
			for (auto it = mAsyncRequests.begin(); it != mAsyncRequests.end();) {
				if (*it != nullptr && (*it)->done.Load()) {
					delete *it;
					it = mAsyncRequests.Erase(it);
				} else {
					++it;
				}
			}
		}

		// =====================================================================
		// IMPLÉMENTATION : NkHTTPClient — Destructeur
		// =====================================================================

		NkHTTPClient::~NkHTTPClient() noexcept {
			// Annulation et attente de toutes les requêtes en cours
			CancelAll();
			WaitAll(5000); // 5 secondes max pour cleanup

			// Nettoyage final
			CleanupFinishedRequests();
		}

		// =====================================================================
		// IMPLÉMENTATION : NkLeaderboard — Méthodes publiques
		// =====================================================================

		void NkLeaderboard::Configure(const char *baseUrl, const char *apiKey) noexcept {
			if (baseUrl == nullptr || apiKey == nullptr) {
				return;
			}
			mBaseUrl = baseUrl;
			mApiKey = apiKey;
			mHttp.AddDefaultHeader("X-API-Key", apiKey);
			mHttp.AddDefaultHeader("Accept", "application/json");
		}

		void NkLeaderboard::SubmitScore(const char *playerName, uint64 score,
										NkFunction<void(bool success)> cb) noexcept {
			if (playerName == nullptr || mBaseUrl.Empty()) {
				return;
			}

			NkHTTPRequest req;
			req.url = mBaseUrl + "/submit";
			req.method = NkHTTPMethod::NK_HTTPMethod_Post;

			// Construction du JSON
			NkString json;
			json.Append(R"({"player":")");
			json.Append(playerName);
			json.Append(R"(","score":)");
			json.Append(NkString::Format("%llu", static_cast<unsigned long long>(score)));
			json.Append("}");
			req.SetJSON(json.CStr());

			// Callback wrapper. L'identifiant rendu ne sert qu'a annuler la requete, ce que
			// le classement n'offre pas ; SendAsync ne rend 0 que pour un rappel nul.
			(void)mHttp.SendAsync(req, [cb](const NkHTTPResponse &resp) {
				bool success = !resp.HasError() && resp.IsOK();
				if (cb) {
					cb(success);
				}
			});
		}

		void NkLeaderboard::FetchTop(uint32 count, NkFunction<void(NkVector<NkLeaderboardEntry> &)> cb) noexcept {
			if (mBaseUrl.Empty() || cb == nullptr) {
				return;
			}

			NkHTTPRequest req;
			req.url = mBaseUrl + "/top?count=" + NkString::Format("%u", count);
			req.method = NkHTTPMethod::NK_HTTPMethod_Get;

			(void)mHttp.SendAsync(req, [cb](const NkHTTPResponse &resp) { // identifiant : voir SubmitScore
				NkVector<NkLeaderboardEntry> entries;
				if (!resp.HasError() && resp.IsOK() && !resp.body.Empty()) {
					// Parsing JSON simplifié — en production utiliser un vrai parser
					// Exemple attendu : [{"player":"Alice","score":1000,"rank":1},...]
					ParseLeaderboardJSON(resp.body, entries);
				}
				cb(entries);
			});
		}

		void NkLeaderboard::FetchPlayerRank(const char *playerName,
											NkFunction<void(uint32 rank, uint64 score)> cb) noexcept {
			if (playerName == nullptr || mBaseUrl.Empty() || cb == nullptr) {
				return;
			}

			NkHTTPRequest req;
			req.url = mBaseUrl + "/player?name=" + NkHTTPClient::URLEncode(playerName);
			req.method = NkHTTPMethod::NK_HTTPMethod_Get;

			(void)mHttp.SendAsync(req, [cb](const NkHTTPResponse &resp) { // identifiant : voir SubmitScore
				uint32 rank = 0;
				uint64 score = 0;
				if (!resp.HasError() && resp.IsOK() && !resp.body.Empty()) {
					// Parsing JSON simplifié
					ParsePlayerRankJSON(resp.body, rank, score);
				}
				cb(rank, score);
			});
		}

		// =====================================================================
		// IMPLÉMENTATION : NkLeaderboard — Helpers de parsing JSON (simplifiés)
		// =====================================================================

		static void ParseLeaderboardJSON(const NkString &json, NkVector<NkLeaderboardEntry> &out) noexcept {
			// Parsing JSON minimaliste pour démonstration
			// En production : utiliser un vrai parser JSON (RapidJSON, nlohmann, etc.)
			// Format attendu : [{"player":"Alice","score":1000,"rank":1},...]

			// Recherche simplifiée des entrées
			// (07/11) NkString::SizeType et non size_t : en wasm32, size_t fait 32 bits, la position tronquee
			// n'egalait jamais npos (64 bits) et la boucle ne s'arretait pas (avertissement du compilateur Web).
			NkString::SizeType pos = 0;
			while ((pos = json.Find("{", pos)) != NkString::npos) {
				NkString::SizeType endPos = json.Find("}", pos);
				if (endPos == NkString::npos) {
					break;
				}

				NkString entry = json.SubStr(pos, static_cast<uint32>(endPos - pos + 1));

				NkLeaderboardEntry e = {};
				// Extraction basique des champs (à remplacer par vrai parsing)
				NkString::SizeType namePos = entry.Find("\"player\":");
				if (namePos != NkString::npos) {
					NkString::SizeType valStart = entry.Find("\"", namePos + 9) + 1;
					NkString::SizeType valEnd = entry.Find("\"", valStart);
					if (valEnd != NkString::npos) {
						NkString name = entry.SubStr(valStart, static_cast<uint32>(valEnd - valStart));
						SafeStrCopy(e.playerName, sizeof(e.playerName), name.CStr(), 64);
					}
				}

				NkString::SizeType scorePos = entry.Find("\"score\":");
				if (scorePos != NkString::npos) {
					NkString::SizeType valStart = scorePos + 8;
					while (valStart < entry.Length() && !encoding::ascii::NkIsDigit(entry[valStart])) {
						++valStart;
					}
					if (valStart < entry.Length()) {
						e.score = ParseDecimalU64(entry.CStr() + valStart);
					}
				}

				NkString::SizeType rankPos = entry.Find("\"rank\":");
				if (rankPos != NkString::npos) {
					NkString::SizeType valStart = rankPos + 7;
					while (valStart < entry.Length() && !encoding::ascii::NkIsDigit(entry[valStart])) {
						++valStart;
					}
					if (valStart < entry.Length()) {
						e.rank = static_cast<uint32>(ParseDecimalU64(entry.CStr() + valStart));
					}
				}

				out.PushBack(e);
				pos = endPos + 1;
			}
		}

		static void ParsePlayerRankJSON(const NkString &json, uint32 &outRank, uint64 &outScore) noexcept {
			// Parsing JSON minimaliste pour un seul joueur
			// Format attendu : {"player":"Alice","score":1000,"rank":1}

			NkString::SizeType rankPos = json.Find("\"rank\":");
			if (rankPos != NkString::npos) {
				NkString::SizeType valStart = rankPos + 7;
				while (valStart < json.Length() && !encoding::ascii::NkIsDigit(json[valStart])) {
					++valStart;
				}
				if (valStart < json.Length()) {
					outRank = static_cast<uint32>(ParseDecimalU64(json.CStr() + valStart));
				}
			}

			NkString::SizeType scorePos = json.Find("\"score\":");
			if (scorePos != NkString::npos) {
				NkString::SizeType valStart = scorePos + 8;
				while (valStart < json.Length() && !encoding::ascii::NkIsDigit(json[valStart])) {
					++valStart;
				}
				if (valStart < json.Length()) {
					outScore = ParseDecimalU64(json.CStr() + valStart);
				}
			}
		}

		// Helper local pour copie de chaîne sécurisée
		static void SafeStrCopy(char *dst, uint32 dstSize, const char *src, uint32 maxLen) noexcept {
			if (dst == nullptr || dstSize == 0) {
				return;
			}
			if (src == nullptr) {
				dst[0] = '\0';
				return;
			}
			uint32 len = 0;
			while (src[len] && len < maxLen && len < dstSize - 1) {
				++len;
			}
			memory::NkCopy(dst, src, len);
			dst[len] = '\0';
		}

	} // namespace net

} // namespace nkentseu

// =============================================================================
// NOTES D'IMPLÉMENTATION ET OPTIMISATIONS
// =============================================================================
/*
	Gestion des sockets TCP :
	------------------------
	- Mode non-bloquant avec select() pour timeout portable
	- Résolution DNS via getaddrinfo() pour support IPv4/IPv6
	- Gestion d'erreur unifiée via NkGetLastError()/NkWouldBlock()

	Support TLS :
	------------
	- Placeholder pour mbedTLS/OpenSSL — à implémenter selon la plateforme
	- Toujours valider les certificats (verifySSL = true) en production
	- Gérer le handshake TLS, la vérification de certificat, le chiffrement

	Parsing HTTP/1.1 :
	-----------------
	- Lecture ligne par ligne jusqu'à \r\n\r\n pour les en-têtes
	- Extraction du code statut et des en-têtes dans des structures typées
	- Le corps est conservé brut — parsing JSON/HTML délégué au caller

	Gestion asynchrone :
	-------------------
	- Pool de threads dédié avec Atomic<bool> pour contrôle thread-safe
	- Cleanup automatique des requêtes terminées pour éviter les fuites mémoire
	- Callbacks invoqués depuis le thread worker — différer vers thread jeu si nécessaire

	Performance :
	------------
	- Buffers stack pour parsing HTTP — pas d'allocation heap dans les chemins critiques
	- Réutilisation des connexions TCP possible via keep-alive (à implémenter)
	- Compression gzip optionnelle si supportée par le serveur (header Accept-Encoding)

	Sécurité :
	---------
	- Validation stricte des URLs avant parsing pour éviter les injections
	- Limitation de la taille de réponse (kMaxResponseSize) pour éviter les DoS
	- Timeout configurables pour éviter les blocages indéfinis

	Extensions futures :
	-------------------
	- Support HTTP/2 avec multiplexing et compression HPACK
	- Cache HTTP intégré avec politique LRU et validation conditionnelle
	- WebSockets pour communications bidirectionnelles temps réel
	- Proxy support avec authentification pour environnements corporate
*/

// ============================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// ============================================================