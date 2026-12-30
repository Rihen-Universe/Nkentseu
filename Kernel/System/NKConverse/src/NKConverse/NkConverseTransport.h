/**
 * @file NkConverseTransport.h
 * @brief Le transport HTTP des fournisseurs : NKNetwork, ou curl quand HTTPS n'est pas compilé, en flux ou non.
 * @details UNE REQUETE HTTP VERS UN FOURNISSEUR DE MODELES, LUE EN FLUX -- par
 *                   NKNetwork, ou par `curl` quand le depot n'a pas compile HTTPS.
 *
 *          POURQUOI DEUX CHEMINS (2026-10-01)
 *            - http:// (Ollama, LM Studio, llama.cpp server, vLLM sur ce PC ou sur un PC
 *              du reseau) : NkHTTPClient, avec le FLUX ajoute le meme jour
 *              (`NkHTTPRequest::onBody`). Rien ne sort de la maison.
 *            - https:// (l'API d'Anthropic, un service compatible OpenAI en ligne) :
 *              NkHTTPClient SI le depot a ete construit avec NK_ENABLE_TLS=1. Ce n'est
 *              pas le defaut, et c'est mesure : `NKNetwork.jenga` dit que mbed-TLS a
 *              fait DISPARAITRE la lecture des PDF le 11/08, et l'option est restee a
 *              l'arret. Sans elle, toute requete https rendait « HTTPS not compiled in ».
 *              Le second chemin est `curl`, livre avec Windows 10 et 11
 *              (System32\curl.exe), lance comme un processus -- et LU EN FLUX par son
 *              tuyau de sortie.
 *
 *          ⚠️⚠️ LA CLE NE PASSE JAMAIS SUR LA LIGNE DE COMMANDE.
 *            NKCode le fait (`curl ... -H "x-api-key: <cle>"`, NkAiPanel.h l. 6217) : la
 *            cle est alors LISIBLE dans la table des processus de la machine par tout
 *            programme du meme utilisateur. Ici, les en-tetes partent dans un FICHIER
 *            TEMPORAIRE (`-H @fichier`, curl >= 7.55) et le corps aussi
 *            (`--data-binary @fichier`) ; les deux sont EFFACES des que curl a fini. La
 *            ligne de commande ne porte que l'adresse et deux chemins.
 *
 *          LE FLUX
 *            `flux(statut, octets, n)` recoit le CORPS au fil de l'eau, deja debarrasse
 *            du cadrage `chunked` (NKNetwork) ou des en-tetes (curl -i). Rendre false
 *            arrete tout : la requete NKNetwork est coupee, curl est termine.
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSETRANSPORT_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSETRANSPORT_H__

#include "NKConverse/NkConverse.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkAtomic.h"
#include "NKNetwork/HTTP/NkHTTPClient.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#if !defined(_WIN32)
#include <unistd.h>
#endif

namespace nkentseu::converse {

	/**
	 * @struct NkAIHeader
	 * @brief Un en-tête HTTP : son nom et sa valeur.
	 * @ingroup ConverseModule
	 */
	struct NkAIHeader {
			NkString key;	///< le nom de l'en-tête
			NkString value; ///< sa valeur
	};

	/**
	 * @struct NkAIHttpRequest
	 * @brief Une requête HTTP vers un fournisseur : méthode (POST ou GET), adresse, en-têtes, corps et délai.
	 * Le délai est un délai d'inactivité en flux, un délai total sinon (300 s par défaut : le premier appel d'un
	 * modèle local le charge depuis le disque).
	 * @ingroup ConverseModule
	 * @note Les en-têtes peuvent porter une clé : ils ne se journalisent jamais.
	 */
	struct NkAIHttpRequest {
			bool post = true; ///< vrai : POST ; faux : GET
			NkString url;	  ///< l'adresse complète
			NkVector<NkAIHeader> headers; ///< ⚠️ peut porter une CLÉ : jamais journalisé
			NkString body;	  ///< le corps envoyé (POST)
			/**
			 * @brief Délai d'INACTIVITÉ en flux, délai total sinon. Le premier appel d'un modèle local le charge
			 *        depuis le disque : 34,7 s mesurées le 17/09.
			 */
			nkentseu::uint32 timeoutMs = 300000u;
	};

	/**
	 * @struct NkAIHttpResult
	 * @brief Le résultat d'une requête : statut (0 si personne n'a répondu), corps entier, erreur et en-têtes de
	 *        réponse.
	 * viaCurl dit que la requête est passée par curl ; annule, que le lecteur du flux a demandé l'arrêt.
	 * @ingroup ConverseModule
	 */
	struct NkAIHttpResult {
			nkentseu::uint32 status = 0u; ///< 0 = personne n'a répondu
			NkString body;				  ///< le corps ENTIER (aussi en flux)
			NkString error;				  ///< ce qui a manqué, quand `status == 0`
			bool viaCurl = false;		  ///< vrai si la requête est passée par curl
			bool cancelled = false; ///< le lecteur du flux a demandé l'arrêt
			/**
			 * @brief Les en-têtes de la réponse (chemin NKNetwork ; vide par curl) : un
			 *        serveur MCP de l'ancienne ère y rend sa session « Mcp-Session-Id ».
			 */
			NkVector<NkAIHeader> responseHeaders;
	};

	/**
	 * @typedef NkAIHttpStream
	 * @brief Le lecteur d'une réponse en flux : il reçoit le statut puis chaque morceau (début, longueur), et rend
	 *        false pour arrêter.
	 * @ingroup ConverseModule
	 */
	using NkAIHttpStream = nkentseu::NkFunction<bool(nkentseu::uint32, const char *, nkentseu::uint32)>;

	namespace transportdetail {

		/**
		 * @fn StartsWith
		 * @brief Dit si un texte commence par un préfixe.
		 * @param s le texte.
		 * @param p le préfixe.
		 * @return true s'il commence par p.
		 */
		inline bool StartsWith(const NkString &s, const char *p) {
			return s.StartsWith(p);
		}

		/**
		 * @fn TemporaryFile
		 * @brief Un nom de fichier temporaire unique (processus, compteur, horloge), dans TEMP ou TMP.
		 * @param suffix la fin du nom, par exemple « corps.json ».
		 * @return le chemin complet ; le fichier n'est pas créé.
		 */
		inline NkString TemporaryFile(const char *suffix) {
			static nkentseu::NkAtomic<nkentseu::uint32> sCounter{0u};
			const nkentseu::uint32 n = sCounter.FetchAdd(1u);
			const char *tmp = std::getenv("TEMP");
			if (!tmp || !*tmp)
				tmp = std::getenv("TMP");
#if defined(_WIN32)
			const unsigned long pid = static_cast<unsigned long>(GetCurrentProcessId());
			const unsigned long t = static_cast<unsigned long>(GetTickCount());
			if (!tmp || !*tmp)
				tmp = ".";
#else
			const unsigned long pid = static_cast<unsigned long>(getpid());
			const unsigned long t = static_cast<unsigned long>(std::rand());
			if (!tmp || !*tmp)
				tmp = "/tmp";
#endif
			char b[512];
			std::snprintf(b, sizeof(b), "%s/nkconverse_%lu_%lu_%u_%s", tmp, pid, t, static_cast<unsigned>(n),
						  suffix ? suffix : "tmp");
			return NkString(b);
		}

		/**
		 * @fn CurlExe
		 * @brief L'exécutable curl : celui de Windows d'abord (System32, présent depuis 1803), sinon celui du PATH.
		 * @return le chemin ou le nom de l'exécutable.
		 */
		inline NkString CurlExe() {
#if defined(_WIN32)
			if (const char *sr = std::getenv("SystemRoot")) {
				NkString c(sr);
				c.Append("\\System32\\curl.exe");
				if (nkentseu::NkFile::Exists(c.CStr()))
					return c;
			}
			return NkString("curl.exe");
#else
			return NkString("curl");
#endif
		}

		/**
		 * @fn LaunchStreaming
		 * @brief Lance une ligne de commande et livre sa sortie (stdout et stderr) au fil de l'eau.
		 * @param line la ligne de commande complète.
		 * @param onRead reçoit chaque morceau de sortie ; s'il rend false, le processus est arrêté.
		 * @param code reçoit le code de sortie du processus (-1 au départ).
		 * @param cut reçoit true si onRead a demandé l'arrêt.
		 * @return false si le lancement lui-même échoue.
		 */
		inline bool LaunchStreaming(const NkString &line,
									const nkentseu::NkFunction<bool(const char *, nkentseu::uint32)> &onRead,
									nkentseu::int32 &code, bool &cut) {
			code = -1;
			cut = false;
#if defined(_WIN32)
			SECURITY_ATTRIBUTES sa;
			std::memset(&sa, 0, sizeof(sa));
			sa.nLength = sizeof(sa);
			sa.bInheritHandle = TRUE;
			HANDLE readEnd = nullptr, writeEnd = nullptr;
			if (!CreatePipe(&readEnd, &writeEnd, &sa, 0))
				return false;
			SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);
			const int n = MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, nullptr, 0);
			if (n <= 0) {
				CloseHandle(readEnd);
				CloseHandle(writeEnd);
				return false;
			}
			wchar_t *w = new wchar_t[static_cast<nkentseu::usize>(n)];
			MultiByteToWideChar(CP_UTF8, 0, line.CStr(), -1, w, n);
			STARTUPINFOW si;
			PROCESS_INFORMATION pi;
			std::memset(&si, 0, sizeof(si));
			std::memset(&pi, 0, sizeof(pi));
			si.cb = sizeof(si);
			si.dwFlags = STARTF_USESTDHANDLES;
			si.hStdOutput = writeEnd;
			si.hStdError = writeEnd;
			si.hStdInput = nullptr;
			const BOOL ok =
				CreateProcessW(nullptr, w, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
			delete[] w;
			CloseHandle(writeEnd);
			if (!ok) {
				CloseHandle(readEnd);
				return false;
			}
			char buf[4096];
			DWORD bytesRead = 0;
			while (ReadFile(readEnd, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0) {
				if (!onRead(buf, static_cast<nkentseu::uint32>(bytesRead))) {
					cut = true;
					TerminateProcess(pi.hProcess, 1);
					break;
				}
			}
			WaitForSingleObject(pi.hProcess, 10000);
			DWORD ec = static_cast<DWORD>(-1);
			GetExitCodeProcess(pi.hProcess, &ec);
			code = static_cast<nkentseu::int32>(ec);
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
			CloseHandle(readEnd);
			return true;
#else
			NkString l = line;
			l.Append(" 2>&1");
			std::FILE *f = popen(l.CStr(), "r");
			if (!f)
				return false;
			char buf[4096];
			nkentseu::usize bytesRead;
			while ((bytesRead = std::fread(buf, 1, sizeof(buf), f)) > 0) {
				if (!onRead(buf, static_cast<nkentseu::uint32>(bytesRead))) {
					cut = true;
					break;
				}
			}
			code = static_cast<nkentseu::int32>(pclose(f));
			return true;
#endif
		}

		/**
		 * @fn HasContentType
		 * @brief Dit si l'appelant a posé son propre en-tête « Content-Type » (un formulaire OAuth, par exemple).
		 * Dans ce cas le « application/json » par défaut n'est pas ajouté : avec deux Content-Type, le serveur lit le
		 * premier.
		 * @param rq la requête.
		 * @return true si un Content-Type est déjà présent (sans tenir compte de la casse).
		 */
		inline bool HasContentType(const NkAIHttpRequest &rq) {
			for (nkentseu::usize i = 0; i < rq.headers.Size(); ++i) {
				NkString c = rq.headers[i].key;
				c.ToLower();
				if (c == "content-type")
					return true;
			}
			return false;
		}

		/**
		 * @fn ViaNKNetwork
		 * @brief Envoie la requête par NKNetwork (http, ou https quand TLS est compilé).
		 * @param rq la requête.
		 * @param res reçoit le résultat.
		 * @param stream le lecteur du flux, ou nul pour une réponse entière.
		 */
		inline void ViaNKNetwork(const NkAIHttpRequest &rq, NkAIHttpResult &res, const NkAIHttpStream *stream) {
			nkentseu::net::NkHTTPClient http;
			nkentseu::net::NkHTTPClient::Config cfg;
			cfg.defaultTimeoutMs = rq.timeoutMs;
			cfg.userAgent = NkString("NKConverse/1.0");
			http.Configure(cfg);
			nkentseu::net::NkHTTPRequest r;
			r.url = rq.url;
			r.method = rq.post ? nkentseu::net::NkHTTPMethod::NK_HTTPMethod_Post
							   : nkentseu::net::NkHTTPMethod::NK_HTTPMethod_Get;
			r.timeoutMs = rq.timeoutMs;
			if (rq.post) {
				r.body = rq.body;
				if (!HasContentType(
						rq)) // (11/12/2026) OAuth parle en formulaire : un SEUL Content-Type
					r.AddHeader("Content-Type", "application/json");
			}
			for (nkentseu::usize i = 0; i < rq.headers.Size(); ++i)
				r.AddHeader(rq.headers[i].key.CStr(), rq.headers[i].value.CStr());
			if (stream && *stream != nullptr) {
				const NkAIHttpStream *f = stream;
				r.onBody = [f](nkentseu::uint32 st, const char *d, nkentseu::uint32 n) {
					// Passer chaque morceau reçu au rappel de l'appelant.
					return (*f)(st, d, n);
				};
			}
			const nkentseu::net::NkHTTPResponse resp = http.Send(r);
			res.status = resp.statusCode;
			res.body = resp.body;
			for (nkentseu::usize i = 0; i < resp.headers.Size(); ++i)
				res.responseHeaders.PushBack({resp.headers[i].key, resp.headers[i].value});
			res.error = resp.error;
			res.cancelled = resp.error == "flux arrete par l'appelant";
		}

		/**
		 * @fn ViaCurl
		 * @brief Envoie la requête par curl, en-têtes et corps passés par des fichiers temporaires.
		 * La clé n'apparaît donc jamais sur la ligne de commande.
		 * @param rq la requête.
		 * @param res reçoit le résultat (viaCurl à true).
		 * @param stream le lecteur du flux, ou nul pour une réponse entière.
		 */
		inline void ViaCurl(const NkAIHttpRequest &rq, NkAIHttpResult &res, const NkAIHttpStream *stream) {
			res.viaCurl = true;
			const NkString fHeaders = TemporaryFile("entetes.txt");
			const NkString fBody = TemporaryFile("corps.json");
			NkString headers;
			if (rq.post && !HasContentType(rq))
				headers.Append("Content-Type: application/json\n");
			for (nkentseu::usize i = 0; i < rq.headers.Size(); ++i) {
				headers.Append(rq.headers[i].key);
				headers.Append(": ");
				headers.Append(rq.headers[i].value);
				headers.Append("\n");
			}
			if (!nkentseu::NkFile::WriteAllText(fHeaders.CStr(), headers.CStr())) {
				res.error = NkString("impossible d'ecrire le fichier d'en-tetes temporaire de curl");
				return;
			}
			if (rq.post && !nkentseu::NkFile::WriteAllText(fBody.CStr(), rq.body.CStr())) {
				nkentseu::NkFile::Delete(fHeaders.CStr());
				res.error = NkString("impossible d'ecrire le corps temporaire de curl");
				return;
			}
			NkString line("\"");
			line.Append(CurlExe());
			line.Append("\" -sS -N -i");
			char d[64];
			std::snprintf(d, sizeof(d), " --connect-timeout 10 --max-time %u",
						  static_cast<unsigned>(rq.timeoutMs / 1000u + 30u));
			line.Append(d);
			line.Append(rq.post ? " -X POST" : " -X GET");
			line.Append(" -H @\"");
			line.Append(fHeaders);
			line.Append("\"");
			if (rq.post) {
				line.Append(" --data-binary @\"");
				line.Append(fBody);
				line.Append("\"");
			}
			line.Append(" \"");
			line.Append(rq.url);
			line.Append("\"");

			// LA LECTURE : les en-tetes d'abord (sautant un « 100 Continue » ou un
			// « Connection established » de mandataire), le corps ensuite.
			NkString raw;
			nkentseu::usize headersEnd = 0u;
			bool inBody = false;
			nkentseu::usize delivered = 0u;
			const nkentseu::NkFunction<bool(const char *, nkentseu::uint32)> read = [&](const char *p,
																						nkentseu::uint32 n) {
				raw.Append(p, static_cast<NkString::SizeType>(n));
				while (!inBody) {
					const NkString::SizeType end = raw.Find("\r\n\r\n", static_cast<NkString::SizeType>(headersEnd));
					if (end == NkString::npos)
						return true;
					NkString block(raw.CStr() + headersEnd, static_cast<NkString::SizeType>(end - headersEnd));
					nkentseu::uint32 st = 0u;
					const NkString::SizeType sp = block.Find(' ');
					if (StartsWith(block, "HTTP/") && sp != NkString::npos)
						for (NkString::SizeType k = sp + 1; k < block.Length() && block[k] >= '0' && block[k] <= '9';
							 ++k)
							st = st * 10u + static_cast<nkentseu::uint32>(block[k] - '0');
					headersEnd = static_cast<nkentseu::usize>(end + 4u);
					if (st == 0u || (st >= 100u && st < 200u) || block.Find("onnection established") != NkString::npos)
						continue; // un bloc intermediaire : le vrai suit
					res.status = st;
					inBody = true;
					delivered = headersEnd;
				}
				if (inBody && raw.Length() > delivered) {
					const nkentseu::usize start = delivered;
					delivered = static_cast<nkentseu::usize>(raw.Length());
					if (stream && *stream != nullptr &&
						!(*stream)(res.status, raw.CStr() + start, static_cast<nkentseu::uint32>(delivered - start)))
						return false;
				}
				return true;
			};
			nkentseu::int32 code = -1;
			bool cut = false;
			const bool launched = LaunchStreaming(line, read, code, cut);
			nkentseu::NkFile::Delete(fHeaders.CStr()); // ⚠️ la cle ne reste pas sur le disque
			if (rq.post)
				nkentseu::NkFile::Delete(fBody.CStr());
			res.cancelled = cut;
			if (!launched) {
				res.error = NkString("curl ne s'est pas lance (ni HTTPS compile, ni curl sur cette machine)");
				return;
			}
			if (inBody) {
				res.body =
					NkString(raw.CStr() + headersEnd, static_cast<NkString::SizeType>(raw.Length() - headersEnd));
				return;
			}
			// Aucun en-tete : tout ce que curl a ecrit est son message d'erreur
			// (« curl: (6) Could not resolve host... »).
			res.status = 0u;
			res.error = raw.Length() ? raw : NkString("curl n'a rien rendu");
			while (res.error.Length() &&
				   (res.error[res.error.Length() - 1] == '\n' || res.error[res.error.Length() - 1] == '\r'))
				res.error.PopBack();
			char c[48];
			std::snprintf(c, sizeof(c), " (code %d)", static_cast<int>(code));
			res.error.Append(c);
		}

	} // namespace transportdetail

	/**
	 * @fn NkAIHttp
	 * @brief Envoie une requête HTTP à un fournisseur, en flux si un lecteur est donné.
	 * Le chemin NKNetwork passe d'abord ; une adresse https sans TLS compilé passe ensuite par curl, et le résultat
	 * le dit.
	 * @param rq la requête.
	 * @param res remis à zéro, puis reçoit le résultat.
	 * @param stream le lecteur du flux, ou nul pour attendre la réponse entière.
	 * @return true si un serveur a répondu (un statut quelconque, même une erreur HTTP).
	 */
	inline bool NkAIHttp(const NkAIHttpRequest &rq, NkAIHttpResult &res, const NkAIHttpStream *stream = nullptr) {
		res = NkAIHttpResult();
		const bool https = transportdetail::StartsWith(rq.url, "https://");
		transportdetail::ViaNKNetwork(rq, res, stream);
		if (https && res.status == 0u && !res.cancelled && res.error.Find("HTTPS not compiled") != NkString::npos) {
			res = NkAIHttpResult();
			transportdetail::ViaCurl(rq, res, stream);
		}
		return res.status != 0u;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSETRANSPORT_H__
