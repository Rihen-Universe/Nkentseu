// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkTlsClient.cpp — LE TLS D'UN CLIENT PAR SCHANNEL (Windows), REFUSE AILLEURS (23/10/2026).
//
// Le schema de Schannel (SSPI), cote client :
//   AcquireCredentialsHandle (UNISP_NAME, sortant, TLS 1.2) ;
//   InitializeSecurityContext en boucle : chaque jeton produit part au serveur, chaque reponse revient en entree,
//   jusqu'a SEC_E_OK (SEC_E_INCOMPLETE_MESSAGE : lire encore ; SECBUFFER_EXTRA : des octets deja recus qui
//   appartiennent a la suite) ;
//   EncryptMessage / DecryptMessage : [en-tete][donnees][queue] par enregistrement ;
//   ApplyControlToken(SCHANNEL_SHUTDOWN) + InitializeSecurityContext : le close_notify.
// Le certificat : verifie par Windows (SCH_CRED_AUTO_CRED_VALIDATION, le nom d'hote en cible) ; avec une epingle,
// verifie A LA MAIN (SCH_CRED_MANUAL_CRED_VALIDATION) : les octets DER du certificat recu doivent etre l'epingle.
// =============================================================================
#include "pch.h"
#include "NKNetwork/Transport/NkTlsClient.h"
#include "NKNetwork/Transport/NkTlsAuthorities.h" // les autorites d'Android 14 et plus
#include "NKMemory/NkFunction.h"
#include "NKContainers/String/NkFormat.h"
#include "NKPlatform/NkEnv.h" // la contre-epreuve du banc T6 (NK_WS_MUTATION)

#if defined(NKENTSEU_PLATFORM_WINDOWS)
#ifndef SECURITY_WIN32
#define SECURITY_WIN32
#endif
#include <windows.h>
#include <wincrypt.h>
#include <security.h>
#include <schannel.h>
#elif defined(NKENTSEU_HTTP_USE_MBEDTLS)
// (23/12/2026) Le second moteur, hors Windows : mbed-TLS 3.6 (Externals/Libs/NKMbedTLS), present
// quand NKNetwork est construit avec NK_ENABLE_TLS=1 (le define vient de NKNetwork.jenga ; son nom dit HTTP, il dit en
// fait « mbed-TLS est lie »).
#include "NKTime/NkChrono.h"
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>
#endif

namespace nkentseu {
	namespace net {

		bool NkTlsClient::Fail(const char *what, int32 status, bool cert) noexcept {
			mCertRejected = cert;
			mError = status ? NkPrintf("%s (0x%08X)", what, (unsigned)status) : NkString(what);
			return false;
		}

		// (23/12/2026) Voir NkTlsAuthorities.h. La liste est la meme partout (elle n'est LUE que par le
		// moteur mbed-TLS) : le banc T6 la verifie aussi sous Windows.
		const char *const *NkTlsAndroidAuthorityFolders(usize &count) noexcept {
			static const char *const kFolders[] = {"/apex/com.android.conscrypt/cacerts",
												   "/system/etc/security/cacerts"};
			// Contre-epreuve du banc T6 : l'ordre d'avant, /system seul.
			const char *m = env::GetEnvVar("NK_WS_MUTATION");
			if (m != nullptr && NkString(m) == NkString("tls-sans-apex")) {
				count = 1u;
				return kFolders + 1;
			}
			count = 2u;
			return kFolders;
		}

		int32 NkTlsAuthoritiesInFolder(const char *folder) noexcept {
#if !defined(NKENTSEU_PLATFORM_WINDOWS) && defined(NKENTSEU_HTTP_USE_MBEDTLS)
			if (folder == nullptr)
				return 0;
			(void)psa_crypto_init(); // les cles des certificats (mbed-TLS 3.6) ; sans effet si deja fait
			mbedtls_x509_crt c;
			mbedtls_x509_crt_init(&c);
			int32 n = 0;
			if (mbedtls_x509_crt_parse_path(&c, folder) >= 0)
				for (const mbedtls_x509_crt *p = &c; p != nullptr && p->version != 0; p = p->next)
					++n;
			mbedtls_x509_crt_free(&c);
			return n;
#else
			(void)folder;
			return -1; // Schannel (Windows) lit le magasin du systeme ; ou NKNetwork construit sans NK_ENABLE_TLS
#endif
		}

#if defined(NKENTSEU_PLATFORM_WINDOWS)

		namespace {
			inline CredHandle *Cred(uint64 *p) noexcept {
				return reinterpret_cast<CredHandle *>(p);
			}

			inline CtxtHandle *Ctx(uint64 *p) noexcept {
				return reinterpret_cast<CtxtHandle *>(p);
			}

			static_assert(sizeof(CredHandle) <= 2 * sizeof(uint64), "CredHandle tient dans mCred");
			static_assert(sizeof(CtxtHandle) <= 2 * sizeof(uint64), "CtxtHandle tient dans mCtx");

			/// Les refus de Schannel qui viennent du CERTIFICAT du serveur (et non du reseau ou du protocole).
			inline bool CertificateStatus(SECURITY_STATUS s) noexcept {
				return s == SEC_E_UNTRUSTED_ROOT || s == SEC_E_WRONG_PRINCIPAL || s == SEC_E_CERT_EXPIRED ||
					   s == SEC_E_CERT_UNKNOWN || s == (SECURITY_STATUS)CERT_E_UNTRUSTEDROOT ||
					   s == (SECURITY_STATUS)CERT_E_CN_NO_MATCH || s == (SECURITY_STATUS)CERT_E_EXPIRED ||
					   s == (SECURITY_STATUS)CERT_E_CHAINING || s == (SECURITY_STATUS)CERT_E_REVOKED;
			}

			/// Envoie tout (la socket est bloquante).
			inline bool SendAll(NkSocket &s, const void *d, uint32 n) noexcept {
				return n == 0 || s.Send(d, n) == NkNetResult::NK_NetResult_OK;
			}
		} // namespace

		bool NkTlsClient::IsSupported() noexcept {
			return true;
		}

		NkNetResult NkTlsClient::Handshake(NkSocket &socket, const char *host, const uint8 *pinnedDer, usize pinnedSize,
										   uint32 timeoutMs) noexcept {
			// (23/12/2026) Avant : un seul corps ici. Le MEME code, coupe en deux (Commencer,
			// Avancer) pour que HandshakeStep le partage ; ici chaque lecture attend `timeoutMs` comme avant, et un
			// silence finit en refus.
			const NkNetResult r = Begin(socket, host, pinnedDer && pinnedSize > 0);
			bool finished = false;
			return r != NkNetResult::NK_NetResult_OK
					   ? r
					   : Advance(socket, host, pinnedDer, pinnedSize, timeoutMs, false, finished);
		}

		NkNetResult NkTlsClient::HandshakeStep(NkSocket &socket, const char *host, const uint8 *pinnedDer,
											   usize pinnedSize, bool &done) noexcept {
			done = mOpen && mSocket == &socket;
			if (done)
				return NkNetResult::NK_NetResult_OK;
			if (!mCredOk || mSocket != &socket) { // le premier appel
				const NkNetResult r = Begin(socket, host, pinnedDer && pinnedSize > 0);
				if (r != NkNetResult::NK_NetResult_OK)
					return r;
			}
			return Advance(socket, host, pinnedDer, pinnedSize, 0, true, done);
		}

		NkNetResult NkTlsClient::Begin(NkSocket &socket, const char *host, bool pin) noexcept {
			(void)host; // Schannel recoit le nom a chaque InitializeSecurityContext (Avancer)
			Close();
			mSocket = &socket;
			mError = NkString();
			mCertRejected = false;
			mIn.Clear();
			mPlain.Clear();
			mPlainPos = 0;
			SCHANNEL_CRED sc = {};
			sc.dwVersion = SCHANNEL_CRED_VERSION;
			sc.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
			sc.dwFlags =
				SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO |
				((pin || mutationNoVerification) ? SCH_CRED_MANUAL_CRED_VALIDATION : SCH_CRED_AUTO_CRED_VALIDATION);
			TimeStamp ts = {};
			SECURITY_STATUS st =
				::AcquireCredentialsHandleA(nullptr, const_cast<char *>(UNISP_NAME_A), SECPKG_CRED_OUTBOUND, nullptr,
											&sc, nullptr, nullptr, Cred(mCred), &ts);
			if (st != SEC_E_OK) {
				Fail("TLS : Schannel refuse les identifiants du client", (int32)st, false);
				return NkNetResult::NK_NetResult_Socket_Error;
			}
			mCredOk = true;
			return NkNetResult::NK_NetResult_OK;
		}

		NkNetResult NkTlsClient::Advance(NkSocket &socket, const char *host, const uint8 *pinnedDer, usize pinnedSize,
										 uint32 waitMs, bool steps, bool &finished) noexcept {
			finished = false;
			const bool pin = pinnedDer && pinnedSize > 0;
			TimeStamp ts = {};
			SECURITY_STATUS st = SEC_E_OK;
			const DWORD requests = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY |
								   ISC_REQ_EXTENDED_ERROR | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM;
			char target[256] = {};
			for (usize i = 0; host && host[i] && i + 1 < sizeof(target); ++i)
				target[i] = host[i];
			// Une reprise (par etapes) part toujours de la lecture : c'est la seule attente qui rend
			// la main. Le premier tour, lui, produit le ClientHello.
			bool first = !mCtxOk;
			bool read = mCtxOk;
			bool opened = false;
			NkVector<uint8> &in = mIn;
			for (int32 turns = 0; turns < 64; ++turns) {
				if (read) {
					read = false;
					// lire la suite du serveur (avant le 23/12 : dans le bloc « lire encore » plus bas, d'un seul
					// tenant)
					NkSocket *tab[1] = {&socket};
					NkVector<uint32> ready;
					const NkNetResult sel = NkSocket::Select(NkSpan<NkSocket *>(tab, 1), waitMs, ready);
					// Select rend NK_NetResult_Timeout quand rien n'est pret (NkSocket.cpp) ; 17
					// n'attendait que « OK et vide », et le premier pas tombait en « le serveur ne repond pas ». Avant
					// : if (etapes && sel == NkNetResult::NK_NetResult_OK && prets.Empty())
					if (steps && (sel == NkNetResult::NK_NetResult_Timeout ||
								  (sel == NkNetResult::NK_NetResult_OK && ready.Empty())))
						return NkNetResult::NK_NetResult_OK; // par etapes : rien encore, l'appelant rappellera
					if (sel != NkNetResult::NK_NetResult_OK || ready.Empty()) {
						Fail("TLS : poignee de main, le serveur ne repond pas", 0, false);
						Close();
						return NkNetResult::NK_NetResult_Timeout;
					}
					uint8 b[16384];
					uint32 read = 0;
					if (socket.Recv(b, sizeof(b), read) != NkNetResult::NK_NetResult_OK || read == 0) {
						Fail("TLS : poignee de main, le serveur a ferme la connexion", 0, false);
						Close();
						return NkNetResult::NK_NetResult_Not_Connected;
					}
					for (uint32 i = 0; i < read; ++i)
						in.PushBack(b[i]);
				}
				SecBuffer input[2] = {};
				input[0].BufferType = SECBUFFER_TOKEN;
				input[0].pvBuffer = in.Empty() ? nullptr : in.Data();
				input[0].cbBuffer = (unsigned long)in.Size();
				input[1].BufferType = SECBUFFER_EMPTY;
				SecBufferDesc descInput = {SECBUFFER_VERSION, 2, input};
				SecBuffer output[1] = {};
				output[0].BufferType = SECBUFFER_TOKEN;
				SecBufferDesc descOutput = {SECBUFFER_VERSION, 1, output};
				DWORD attributes = 0;
				st = ::InitializeSecurityContextA(Cred(mCred), first ? nullptr : Ctx(mCtx), target, requests, 0, 0,
												  first ? nullptr : &descInput, 0, Ctx(mCtx), &descOutput, &attributes,
												  &ts);
				if (first && (st == SEC_E_OK || st == SEC_I_CONTINUE_NEEDED || st == SEC_E_INCOMPLETE_MESSAGE))
					mCtxOk = true;
				first = false;
				// un jeton a envoyer (le ClientHello, puis les reponses)
				if (output[0].cbBuffer && output[0].pvBuffer) {
					const bool ok = SendAll(socket, output[0].pvBuffer, output[0].cbBuffer);
					::FreeContextBuffer(output[0].pvBuffer);
					if (!ok) {
						Fail("TLS : poignee de main, envoi impossible", 0, false);
						Close();
						return NkNetResult::NK_NetResult_Socket_Error;
					}
				}
				if (st == SEC_E_INCOMPLETE_MESSAGE || (st == SEC_I_CONTINUE_NEEDED && in.Empty()) ||
					(st == SEC_I_CONTINUE_NEEDED && input[1].BufferType != SECBUFFER_EXTRA)) {
					if (st == SEC_I_CONTINUE_NEEDED)
						in.Clear(); // tout a ete consomme : lire la suite
					// lire la suite du serveur : au tour suivant (le bloc « lire » en tete de boucle, deplace le 23/12)
					read = true;
					continue;
				}
				if (st == SEC_I_CONTINUE_NEEDED) { // des octets en trop : le debut de la reponse suivante
					const usize extra = input[1].cbBuffer;
					NkVector<uint8> rest;
					for (usize i = in.Size() - extra; i < in.Size(); ++i)
						rest.PushBack(in[i]);
					in = rest;
					continue;
				}
				if (st == SEC_E_OK) {
					NkVector<uint8> rest; // des donnees deja chiffrees apres la poignee de main
					if (input[1].BufferType == SECBUFFER_EXTRA && input[1].cbBuffer > 0)
						for (usize i = in.Size() - input[1].cbBuffer; i < in.Size(); ++i)
							rest.PushBack(in[i]);
					in = rest;
					opened = true;
					break;
				}
				const bool cert = CertificateStatus(st);
				// le refus, nomme : ce que Rodolf lira dans le panneau du direct
				const char *why =
					st == SEC_E_UNTRUSTED_ROOT	  ? "TLS : certificat du serveur refuse par Windows (autorite inconnue)"
					: st == SEC_E_WRONG_PRINCIPAL ? "TLS : certificat du serveur refuse par Windows (pas ce nom d'hote)"
					: st == SEC_E_CERT_EXPIRED	  ? "TLS : certificat du serveur refuse par Windows (expire)"
					: cert						  ? "TLS : certificat du serveur refuse par Windows"
												  : "TLS : poignee de main refusee";
				Fail(why, (int32)st, cert);
				Close();
				return cert ? NkNetResult::NK_NetResult_Auth_Failed : NkNetResult::NK_NetResult_Socket_Error;
			}
			if (!opened) { // avant le 23/12 : if (st != SEC_E_OK) ; un tour rate a la lecture laissait st a OK
				Fail("TLS : poignee de main sans fin", (int32)st, false);
				Close();
				return NkNetResult::NK_NetResult_Socket_Error;
			}
			// L'epingle : le certificat recu doit etre EXACTEMENT celui attendu (bancs : un certificat de test).
			if (pin) {
				PCCERT_CONTEXT c = nullptr;
				st = ::QueryContextAttributesA(Ctx(mCtx), SECPKG_ATTR_REMOTE_CERT_CONTEXT, &c);
				bool equal = st == SEC_E_OK && c && (usize)c->cbCertEncoded == pinnedSize;
				for (usize i = 0; equal && i < pinnedSize; ++i)
					equal = c->pbCertEncoded[i] == pinnedDer[i];
				if (c)
					::CertFreeCertificateContext(c);
				if (!equal && !mutationPinIgnored) {
					Fail("TLS : certificat du serveur refuse (ce n'est pas le certificat epingle)", 0, true);
					Close();
					return NkNetResult::NK_NetResult_Auth_Failed;
				}
			}
			SecPkgContext_StreamSizes sizes = {};
			st = ::QueryContextAttributesA(Ctx(mCtx), SECPKG_ATTR_STREAM_SIZES, &sizes);
			if (st != SEC_E_OK) {
				Fail("TLS : tailles d'enregistrement illisibles", (int32)st, false);
				Close();
				return NkNetResult::NK_NetResult_Socket_Error;
			}
			mHeader = sizes.cbHeader, mTrailer = sizes.cbTrailer, mMaxMessage = sizes.cbMaximumMessage;
			mOpen = true;
			finished = true;
			return NkNetResult::NK_NetResult_OK;
		}

		NkNetResult NkTlsClient::Send(const void *data, uint32 size) noexcept {
			if (!mOpen || !mSocket)
				return NkNetResult::NK_NetResult_Not_Connected;
			const uint8 *d = static_cast<const uint8 *>(data);
			NkVector<uint8> packet;
			for (uint32 done = 0; done < size;) {
				const uint32 n = (size - done) < mMaxMessage ? (size - done) : mMaxMessage;
				packet.Resize((usize)mHeader + n + mTrailer);
				memory::NkCopy(packet.Data() + mHeader, d + done, n);
				SecBuffer b[4] = {};
				b[0].BufferType = SECBUFFER_STREAM_HEADER, b[0].pvBuffer = packet.Data(), b[0].cbBuffer = mHeader;
				b[1].BufferType = SECBUFFER_DATA, b[1].pvBuffer = packet.Data() + mHeader, b[1].cbBuffer = n;
				b[2].BufferType = SECBUFFER_STREAM_TRAILER, b[2].pvBuffer = packet.Data() + mHeader + n,
				b[2].cbBuffer = mTrailer;
				b[3].BufferType = SECBUFFER_EMPTY;
				SecBufferDesc desc = {SECBUFFER_VERSION, 4, b};
				const SECURITY_STATUS st = ::EncryptMessage(Ctx(mCtx), 0, &desc, 0);
				if (st != SEC_E_OK) {
					Fail("TLS : chiffrement impossible", (int32)st, false);
					return NkNetResult::NK_NetResult_Socket_Error;
				}
				if (!SendAll(*mSocket, packet.Data(), b[0].cbBuffer + b[1].cbBuffer + b[2].cbBuffer))
					return NkNetResult::NK_NetResult_Socket_Error;
				done += n;
			}
			return NkNetResult::NK_NetResult_OK;
		}

		namespace {
			/// Un enregistrement TLS ENTIER attend dans `in` (son en-tete de 5 octets dit sa longueur).
			inline bool WholeRecord(const NkVector<uint8> &in) noexcept {
				if (in.Size() < 5)
					return false;
				const usize n = ((usize)in[3] << 8) | (usize)in[4];
				return in.Size() >= 5 + n;
			}
		} // namespace

		bool NkTlsClient::Pending() const noexcept {
			// Rendra sans toucher la socket : des octets clairs, ou un enregistrement chiffre deja entier.
			return mPlainPos < mPlain.Size() || WholeRecord(mIn);
		}

		NkNetResult NkTlsClient::Recv(void *buffer, uint32 capacity, uint32 &outSize) noexcept {
			outSize = 0;
			if (!mOpen || !mSocket)
				return NkNetResult::NK_NetResult_Not_Connected;
			uint8 *dst = static_cast<uint8 *>(buffer);
			auto deliver = [&]() {
				const usize available = mPlain.Size() - mPlainPos;
				const uint32 n = (uint32)(available < capacity ? available : capacity);
				memory::NkCopy(dst, mPlain.Data() + mPlainPos, n);
				mPlainPos += n;
				if (mPlainPos >= mPlain.Size()) {
					mPlain.Clear();
					mPlainPos = 0;
				}
				outSize = n;
			};
			if (mPlainPos < mPlain.Size()) {
				deliver();
				return NkNetResult::NK_NetResult_OK;
			}
			bool socketRead = false; // UNE lecture de la socket au plus par appel : l'appelant l'a vue prete
			for (int32 turns = 0; turns < 8; ++turns) {
				if (!WholeRecord(mIn)) {
					if (socketRead)
						return NkNetResult::NK_NetResult_OK; // pas encore entier : rappeler quand la socket sera prete
					socketRead = true;
					uint8 b[16384];
					uint32 read = 0;
					const NkNetResult r = mSocket->Recv(b, sizeof(b), read);
					if (r != NkNetResult::NK_NetResult_OK || read == 0)
						return r == NkNetResult::NK_NetResult_OK ? NkNetResult::NK_NetResult_Not_Connected : r;
					for (uint32 i = 0; i < read; ++i)
						mIn.PushBack(b[i]);
					continue;
				}
				SecBuffer b[4] = {};
				b[0].BufferType = SECBUFFER_DATA, b[0].pvBuffer = mIn.Data(), b[0].cbBuffer = (unsigned long)mIn.Size();
				b[1].BufferType = b[2].BufferType = b[3].BufferType = SECBUFFER_EMPTY;
				SecBufferDesc desc = {SECBUFFER_VERSION, 4, b};
				const SECURITY_STATUS st = ::DecryptMessage(Ctx(mCtx), &desc, 0, nullptr);
				if (st == SEC_E_INCOMPLETE_MESSAGE)
					return NkNetResult::NK_NetResult_OK;
				if (st == SEC_I_CONTEXT_EXPIRED) { // close_notify du serveur
					mIn.Clear();
					return NkNetResult::NK_NetResult_Not_Connected;
				}
				if (st != SEC_E_OK) {
					Fail(st == SEC_I_RENEGOTIATE ? "TLS : le serveur demande une renegociation (non prise en charge)"
												 : "TLS : dechiffrement impossible",
						 (int32)st, false);
					return NkNetResult::NK_NetResult_Socket_Error;
				}
				NkVector<uint8> rest;
				for (int32 i = 1; i < 4; ++i) {
					if (b[i].BufferType == SECBUFFER_DATA && b[i].cbBuffer)
						for (unsigned long k = 0; k < b[i].cbBuffer; ++k)
							mPlain.PushBack(static_cast<const uint8 *>(b[i].pvBuffer)[k]);
					if (b[i].BufferType == SECBUFFER_EXTRA && b[i].cbBuffer)
						for (usize k = mIn.Size() - b[i].cbBuffer; k < mIn.Size(); ++k)
							rest.PushBack(mIn[k]);
				}
				mIn = rest;
				if (mPlainPos < mPlain.Size()) {
					deliver();
					return NkNetResult::NK_NetResult_OK;
				}
			}
			return NkNetResult::NK_NetResult_OK;
		}

		void NkTlsClient::Close() noexcept {
			if (mOpen && mSocket && mCtxOk) { // le close_notify
				DWORD token = SCHANNEL_SHUTDOWN;
				SecBuffer b0 = {sizeof(token), SECBUFFER_TOKEN, &token};
				SecBufferDesc d0 = {SECBUFFER_VERSION, 1, &b0};
				if (::ApplyControlToken(Ctx(mCtx), &d0) == SEC_E_OK) {
					SecBuffer b1 = {0, SECBUFFER_TOKEN, nullptr};
					SecBufferDesc d1 = {SECBUFFER_VERSION, 1, &b1};
					DWORD attributes = 0;
					TimeStamp ts = {};
					const SECURITY_STATUS st = ::InitializeSecurityContextA(
						Cred(mCred), Ctx(mCtx), nullptr,
						ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY |
							ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM,
						0, 0, nullptr, 0, Ctx(mCtx), &d1, &attributes, &ts);
					if ((st == SEC_E_OK || st == SEC_I_CONTEXT_EXPIRED) && b1.pvBuffer && b1.cbBuffer)
						(void)SendAll(*mSocket, b1.pvBuffer, b1.cbBuffer);
					if (b1.pvBuffer)
						::FreeContextBuffer(b1.pvBuffer);
				}
			}
			if (mCtxOk)
				::DeleteSecurityContext(Ctx(mCtx));
			if (mCredOk)
				::FreeCredentialsHandle(Cred(mCred));
			mCtxOk = mCredOk = mOpen = false;
			mCred[0] = mCred[1] = mCtx[0] = mCtx[1] = 0;
			mIn.Clear();
			mPlain.Clear();
			mPlainPos = 0;
		}

#elif defined(NKENTSEU_HTTP_USE_MBEDTLS) // ── hors Windows, avec mbed-TLS (23/12/2026) ──

		// Le schema de mbed-TLS, cote client : psa_crypto_init (TLS 1.3) ; alea (entropie du systeme + CTR-DRBG) ;
		// configuration client (autorites du systeme et nom d'hote ; ou l'epingle, comparee a la main apres la poignee
		// de main, comme Schannel en validation manuelle) ; mbedtls_ssl_handshake en boucle ; mbedtls_ssl_write / read
		// ; mbedtls_ssl_close_notify. Les octets passent par NOTRE socket (NkSocket), par deux fonctions de rappel.
		namespace {
			struct NkMbedState {
					mbedtls_ssl_context ssl;
					mbedtls_ssl_config conf;
					mbedtls_entropy_context entropy;
					mbedtls_ctr_drbg_context drbg;
					mbedtls_x509_crt authorities;
					NkSocket *socket = nullptr;
					uint32 waitMs = 10000;	///< poignee de main : le temps laisse a chaque lecture
					bool dataPhase = false; ///< apres la poignee de main
					bool readDone = false;	///< Recv : UNE lecture de la socket au plus par appel (comme Schannel)
					bool stepwise = false;	///< HandshakeStep : une socket muette rend WANT_READ
			};

			inline NkMbedState *Mbed(void *p) noexcept {
				return static_cast<NkMbedState *>(p);
			}

			int MbedSend(void *ctx, const unsigned char *bytes, size_t size) {
				NkMbedState &e = *static_cast<NkMbedState *>(ctx);
				uint32 partis = 0;
				const uint32 n = size > 65536u ? 65536u : static_cast<uint32>(size);
				const NkNetResult r = e.socket->SendSome(bytes, n, partis);
				if (r == NkNetResult::NK_NetResult_Buffer_Full || (r == NkNetResult::NK_NetResult_OK && partis == 0))
					return MBEDTLS_ERR_SSL_WANT_WRITE;
				return r == NkNetResult::NK_NetResult_OK ? static_cast<int>(partis) : MBEDTLS_ERR_NET_SEND_FAILED;
			}

			int MbedReceive(void *ctx, unsigned char *bytes, size_t size) {
				NkMbedState &e = *static_cast<NkMbedState *>(ctx);
				if (e.dataPhase) {
					if (e.readDone)
						return MBEDTLS_ERR_SSL_WANT_READ; // l'appelant rappellera quand la socket sera prete
					e.readDone = true;
				} else {
					NkSocket *tab[1] = {e.socket};
					NkVector<uint32> ready;
					const NkNetResult sel = NkSocket::Select(NkSpan<NkSocket *>(tab, 1), e.waitMs, ready);
					// rien de pret = NK_NetResult_Timeout (NkSocket.cpp), comme sous Windows. Avant
					// : if (e.stepwise && sel == NkNetResult::NK_NetResult_OK && prets.Empty())
					if (e.stepwise && (sel == NkNetResult::NK_NetResult_Timeout ||
									   (sel == NkNetResult::NK_NetResult_OK && ready.Empty())))
						return MBEDTLS_ERR_SSL_WANT_READ; // par etapes : rien encore, on rendra la
														  // main
					if (sel != NkNetResult::NK_NetResult_OK || ready.Empty())
						return MBEDTLS_ERR_SSL_TIMEOUT;
				}
				uint32 read = 0;
				const uint32 n = size > 16384u ? 16384u : static_cast<uint32>(size);
				const NkNetResult r = e.socket->Recv(bytes, n, read);
				if (r == NkNetResult::NK_NetResult_Not_Connected)
					return 0; // fermeture ordonnee du serveur : mbed-TLS en fait MBEDTLS_ERR_SSL_CONN_EOF
				if (r != NkNetResult::NK_NetResult_OK)
					return MBEDTLS_ERR_NET_RECV_FAILED;
				return read == 0 ? MBEDTLS_ERR_SSL_WANT_READ : static_cast<int>(read);
			}

			/// Les autorites du systeme : Linux (Debian, Ubuntu ; Fedora ; d'autres), puis Android. Vrai : au moins
			/// une.
			bool LoadAuthorities(mbedtls_x509_crt &c) noexcept {
				const char *files[] = {"/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt",
									   "/etc/ssl/cert.pem"};
				for (const char *f : files)
					if (mbedtls_x509_crt_parse_file(&c, f) >= 0 && c.version != 0)
						return true;
				// (23/12/2026) Android : l'APEX de Conscrypt (Android 14 et plus, autorites a jour)
				// D'ABORD, puis /system (NkTlsAuthorities.h). Avant, /system seul : return
				// mbedtls_x509_crt_parse_path(&c, "/system/etc/security/cacerts") >= 0 && c.version != 0;
				usize n = 0;
				const char *const *folders = NkTlsAndroidAuthorityFolders(n);
				for (usize i = 0; i < n; ++i)
					if (mbedtls_x509_crt_parse_path(&c, folders[i]) >= 0 && c.version != 0)
						return true;
				return false;
			}
		} // namespace

		bool NkTlsClient::IsSupported() noexcept {
			return true;
		}

		NkNetResult NkTlsClient::Handshake(NkSocket &socket, const char *host, const uint8 *pinnedDer, usize pinnedSize,
										   uint32 timeoutMs) noexcept {
			// (23/12/2026) Comme sous Windows : le meme code qu'avant, coupe en Commencer et Avancer.
			const NkNetResult r = Begin(socket, host, pinnedDer && pinnedSize > 0);
			if (r != NkNetResult::NK_NetResult_OK)
				return r;
			Mbed(mMbed)->waitMs = timeoutMs;
			bool finished = false;
			return Advance(socket, host, pinnedDer, pinnedSize, timeoutMs, false, finished);
		}

		NkNetResult NkTlsClient::HandshakeStep(NkSocket &socket, const char *host, const uint8 *pinnedDer,
											   usize pinnedSize, bool &done) noexcept {
			done = mOpen && mSocket == &socket;
			if (done)
				return NkNetResult::NK_NetResult_OK;
			if (!mMbed || mSocket != &socket) { // le premier appel
				const NkNetResult r = Begin(socket, host, pinnedDer && pinnedSize > 0);
				if (r != NkNetResult::NK_NetResult_OK)
					return r;
			}
			Mbed(mMbed)->waitMs = 0;
			Mbed(mMbed)->stepwise = true;
			return Advance(socket, host, pinnedDer, pinnedSize, 0, true, done);
		}

		NkNetResult NkTlsClient::Begin(NkSocket &socket, const char *host, bool pin) noexcept {
			Close();
			mSocket = &socket;
			mError = NkString();
			mCertRejected = false;
			auto failWith = [&](const char *what, int code, bool cert, NkNetResult r) {
				Fail(what, -code, cert); // les codes de mbed-TLS sont negatifs : on ecrit leur valeur absolue
				Close();
				return r;
			};
			if (psa_crypto_init() != PSA_SUCCESS)
				return failWith("TLS : la cryptographie (PSA) de mbed-TLS ne demarre pas", 0, false,
								NkNetResult::NK_NetResult_Socket_Error);
			NkMbedState *e = new NkMbedState();
			mMbed = e;
			e->socket = &socket;
			// avant le 23/12 : e->waitMs = timeoutMs ; Handshake et HandshakeStep la posent apres Commencer
			mbedtls_ssl_init(&e->ssl);
			mbedtls_ssl_config_init(&e->conf);
			mbedtls_entropy_init(&e->entropy);
			mbedtls_ctr_drbg_init(&e->drbg);
			mbedtls_x509_crt_init(&e->authorities);
			const char *personalization = "NkTlsClient";
			int ret = mbedtls_ctr_drbg_seed(&e->drbg, mbedtls_entropy_func, &e->entropy,
											reinterpret_cast<const unsigned char *>(personalization), 11);
			if (ret != 0)
				return failWith("TLS : le systeme ne donne pas d'alea a mbed-TLS", ret, false,
								NkNetResult::NK_NetResult_Socket_Error);
			ret = mbedtls_ssl_config_defaults(&e->conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
											  MBEDTLS_SSL_PRESET_DEFAULT);
			if (ret != 0)
				return failWith("TLS : configuration de mbed-TLS refusee", ret, false,
								NkNetResult::NK_NetResult_Socket_Error);
			mbedtls_ssl_conf_rng(&e->conf, mbedtls_ctr_drbg_random, &e->drbg);
			// (23/12/2026) AUCUN ALPN, VOULU : un 443 partagé avec un site en http2 fait proposer h2
			// par nginx à tous ; sans liste du client, il reste en HTTP/1.1, le seul où il fait du websocket
			// (nginx 1.24). Ne pas ajouter « h2 » ici. Contre-épreuve du banc mandataire : NK_WS_MUTATION=tls-alpn-h2
			// (le client propose h2 en premier : la partie échoue net).
#if defined(MBEDTLS_SSL_ALPN)
			{
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				static const char *kAlpnH2[] = {"h2", "http/1.1", nullptr};
				if (m != nullptr && NkString(m) == NkString("tls-alpn-h2") &&
					mbedtls_ssl_conf_alpn_protocols(&e->conf, kAlpnH2) != 0)
					return failWith("TLS : liste ALPN refusee", 0, false, NkNetResult::NK_NetResult_Socket_Error);
			}
#endif
			if (pin || mutationNoVerification) {
				// L'epingle est comparee a la main apres la poignee de main (validation manuelle, comme Schannel).
				mbedtls_ssl_conf_authmode(&e->conf, pin ? MBEDTLS_SSL_VERIFY_OPTIONAL : MBEDTLS_SSL_VERIFY_NONE);
			} else {
				if (!LoadAuthorities(e->authorities))
					return failWith("TLS : aucune autorite de confiance trouvee sur ce systeme", 0, true,
									NkNetResult::NK_NetResult_Auth_Failed);
				mbedtls_ssl_conf_ca_chain(&e->conf, &e->authorities, nullptr);
				mbedtls_ssl_conf_authmode(&e->conf, MBEDTLS_SSL_VERIFY_REQUIRED);
			}
			ret = mbedtls_ssl_setup(&e->ssl, &e->conf);
			if (ret == 0 && host && host[0])
				ret = mbedtls_ssl_set_hostname(&e->ssl, host); // le nom attendu, et le SNI
			if (ret != 0)
				return failWith("TLS : contexte de mbed-TLS refuse", ret, false,
								NkNetResult::NK_NetResult_Socket_Error);
			mbedtls_ssl_set_bio(&e->ssl, e, MbedSend, MbedReceive, nullptr);
			return NkNetResult::NK_NetResult_OK;
		}

		NkNetResult NkTlsClient::Advance(NkSocket &socket, const char *host, const uint8 *pinnedDer, usize pinnedSize,
										 uint32 waitMs, bool steps, bool &finished) noexcept {
			(void)socket;
			(void)host; // mbed-TLS garde le nom (mbedtls_ssl_set_hostname, Commencer)
			finished = false;
			const bool pin = pinnedDer && pinnedSize > 0;
			auto failWith = [&](const char *what, int code, bool cert, NkNetResult r) {
				Fail(what, -code, cert);
				Close();
				return r;
			};
			NkMbedState *e = Mbed(mMbed);
			int ret = 0;
			const NkChrono sinceStart;
			while ((ret = mbedtls_ssl_handshake(&e->ssl)) != 0) {
				const bool mustWait = ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE;
				if (mustWait && steps)
					return NkNetResult::NK_NetResult_OK; // par etapes : rien encore, l'appelant
														 // rappellera
				if (mustWait && sinceStart.Elapsed().ToMilliseconds() < static_cast<float64>(waitMs)) {
					NkChrono::SleepMilliseconds(1);
					continue;
				}
				if (mustWait || ret == MBEDTLS_ERR_SSL_TIMEOUT)
					return failWith("TLS : poignee de main, le serveur ne repond pas", ret, false,
									NkNetResult::NK_NetResult_Timeout);
				if (ret == MBEDTLS_ERR_SSL_CONN_EOF)
					return failWith("TLS : poignee de main, le serveur a ferme la connexion", ret, false,
									NkNetResult::NK_NetResult_Not_Connected);
				if (ret == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED) {
					// le refus, nomme, avec les memes mots que sous Windows
					const uint32 drapeaux = mbedtls_ssl_get_verify_result(&e->ssl);
					const char *why = (drapeaux & MBEDTLS_X509_BADCERT_NOT_TRUSTED)
										  ? "TLS : certificat du serveur refuse (autorite inconnue)"
									  : (drapeaux & MBEDTLS_X509_BADCERT_CN_MISMATCH)
										  ? "TLS : certificat du serveur refuse (pas ce nom d'hote)"
									  : (drapeaux & MBEDTLS_X509_BADCERT_EXPIRED)
										  ? "TLS : certificat du serveur refuse (expire)"
										  : "TLS : certificat du serveur refuse";
					return failWith(why, ret, true, NkNetResult::NK_NetResult_Auth_Failed);
				}
				return failWith("TLS : poignee de main refusee", ret, false, NkNetResult::NK_NetResult_Socket_Error);
			}
			// L'epingle : le certificat recu doit etre EXACTEMENT celui attendu (bancs : un certificat de test).
			if (pin) {
				const mbedtls_x509_crt *c = mbedtls_ssl_get_peer_cert(&e->ssl);
				bool equal = c && static_cast<usize>(c->raw.len) == pinnedSize;
				for (usize i = 0; equal && i < pinnedSize; ++i)
					equal = c->raw.p[i] == pinnedDer[i];
				if (!equal && !mutationPinIgnored)
					return failWith("TLS : certificat du serveur refuse (ce n'est pas le certificat epingle)", 0, true,
									NkNetResult::NK_NetResult_Auth_Failed);
			}
			e->dataPhase = true;
			mOpen = true;
			finished = true;
			return NkNetResult::NK_NetResult_OK;
		}

		NkNetResult NkTlsClient::Send(const void *data, uint32 size) noexcept {
			if (!mOpen || !mMbed)
				return NkNetResult::NK_NetResult_Not_Connected;
			NkMbedState &e = *Mbed(mMbed);
			e.readDone = true; // ecrire ne lit pas la socket
			const uint8 *d = static_cast<const uint8 *>(data);
			int32 retries = 0;
			for (uint32 done = 0; done < size;) {
				const int ret = mbedtls_ssl_write(&e.ssl, d + done, size - done);
				if (ret > 0) {
					done += static_cast<uint32>(ret);
					continue;
				}
				if ((ret == MBEDTLS_ERR_SSL_WANT_WRITE || ret == MBEDTLS_ERR_SSL_WANT_READ) && ++retries < 10000) {
					NkChrono::SleepMilliseconds(
						1); // une socket non bloquante pleine : attendre qu'elle se vide (10 s au plus)
					continue;
				}
				Fail("TLS : chiffrement ou envoi impossible", -ret, false);
				return NkNetResult::NK_NetResult_Socket_Error;
			}
			return NkNetResult::NK_NetResult_OK;
		}

		bool NkTlsClient::Pending() const noexcept {
			// Rendra sans attendre la socket : des octets clairs, ou un enregistrement deja commence dans mbed-TLS.
			const NkMbedState *e = static_cast<const NkMbedState *>(mMbed);
			return mOpen && e && (mbedtls_ssl_get_bytes_avail(&e->ssl) > 0 || mbedtls_ssl_check_pending(&e->ssl) != 0);
		}

		NkNetResult NkTlsClient::Recv(void *buffer, uint32 capacity, uint32 &outSize) noexcept {
			outSize = 0;
			if (!mOpen || !mMbed)
				return NkNetResult::NK_NetResult_Not_Connected;
			NkMbedState &e = *Mbed(mMbed);
			e.readDone = false;
			for (int32 turns = 0; turns < 8; ++turns) {
				const int ret = mbedtls_ssl_read(&e.ssl, static_cast<unsigned char *>(buffer), capacity);
				if (ret > 0) {
					outSize = static_cast<uint32>(ret);
					return NkNetResult::NK_NetResult_OK;
				}
				if (ret == 0 || ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY || ret == MBEDTLS_ERR_SSL_CONN_EOF)
					return NkNetResult::NK_NetResult_Not_Connected; // le serveur a ferme
				if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
					return NkNetResult::NK_NetResult_OK; // un enregistrement pas encore entier : rappeler
#if defined(MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
				if (ret == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET)
					continue; // TLS 1.3 : un billet de session du serveur, pas des donnees
#endif
				Fail("TLS : dechiffrement impossible", -ret, false);
				return NkNetResult::NK_NetResult_Socket_Error;
			}
			return NkNetResult::NK_NetResult_OK;
		}

		void NkTlsClient::Close() noexcept {
			if (mMbed) {
				NkMbedState *e = Mbed(mMbed);
				if (mOpen) {
					e->readDone = true;
					(void)mbedtls_ssl_close_notify(&e->ssl); // le close_notify ; la socket reste a l'appelant
				}
				mbedtls_ssl_free(&e->ssl);
				mbedtls_ssl_config_free(&e->conf);
				mbedtls_x509_crt_free(&e->authorities);
				mbedtls_ctr_drbg_free(&e->drbg);
				mbedtls_entropy_free(&e->entropy);
				delete e;
				mMbed = nullptr;
			}
			mOpen = false;
			mIn.Clear();
			mPlain.Clear();
			mPlainPos = 0;
		}

#else // ── hors Windows, sans mbed-TLS (construit sans NK_ENABLE_TLS) : pas de TLS, et on le dit ──

		bool NkTlsClient::IsSupported() noexcept {
			return false;
		}

		NkNetResult NkTlsClient::Handshake(NkSocket &, const char *, const uint8 *, usize, uint32) noexcept {
			Fail("TLS : disponible sous Windows seulement pour l'instant (Schannel)", 0, false);
			return NkNetResult::NK_NetResult_Platform_Unsupported;
		}

		NkNetResult NkTlsClient::HandshakeStep(NkSocket &, const char *, const uint8 *, usize, bool &done) noexcept {
			done = false; // le meme refus que Handshake
			Fail("TLS : disponible sous Windows seulement pour l'instant (Schannel)", 0, false);
			return NkNetResult::NK_NetResult_Platform_Unsupported;
		}

		NkNetResult NkTlsClient::Send(const void *, uint32) noexcept {
			return NkNetResult::NK_NetResult_Platform_Unsupported;
		}

		NkNetResult NkTlsClient::Recv(void *, uint32, uint32 &outSize) noexcept {
			outSize = 0;
			return NkNetResult::NK_NetResult_Platform_Unsupported;
		}

		bool NkTlsClient::Pending() const noexcept {
			return false;
		}

		void NkTlsClient::Close() noexcept {
			mOpen = false;
		}

#endif

		NkTlsClient::~NkTlsClient() noexcept {
			Close();
		}

	} // namespace net
} // namespace nkentseu
