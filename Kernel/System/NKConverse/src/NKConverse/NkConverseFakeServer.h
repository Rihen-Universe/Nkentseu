/**
 * @file NkConverseFakeServer.h
 * @brief Un faux serveur local qui parle Ollama, OpenAI et Anthropic, pour les bancs.
 * @details UN FAUX SERVEUR DE MODELES, LOCAL, QUI PARLE LES VRAIS PROTOCOLES :
 *                   Ollama (/api/tags, /api/show, /api/chat en NDJSON), OpenAI
 *                   (/v1/models, /v1/chat/completions en SSE) et Anthropic (/v1/messages
 *                   en SSE). Pour les bancs.
 *
 *          ⚠️ CE N'EST PAS UN BOUCHON DE CONFORT -- c'est l'instrument qui permet de
 *             prouver toute la chaine (liste des modeles, flux morceau par morceau,
 *             appels d'outils, refus nommes) SANS installer Ollama, SANS modele, SANS
 *             reseau, et de facon REPRODUCTIBLE : un banc cale sur un vrai modele
 *             dependrait de ce que le modele a envie de repondre ce jour-la. Il passe par
 *             de VRAIS sockets sur 127.0.0.1 : le client HTTP, le decoupage `chunked`, la
 *             lecture en flux et le decodeur sont ceux de la production.
 *             Condition de retrait : aucune. Il reste a cote des vrais fournisseurs,
 *             comme `NkConverseBackendCanned` a cote des vrais dorsaux.
 *
 *          CE QU'IL FAIT
 *            - Les MODELES declares (nom, outils oui/non) : /api/tags et /v1/models les
 *              listent ; /api/show dit la capacite « tools ».
 *            - Des TOURS scriptes, rendus dans l'ordre (une file) : des morceaux de
 *              texte, envoyes un par un avec une pause (le flux se VOIT), puis des
 *              appels d'outils -- chez OpenAI, les arguments coupes en DEUX fragments,
 *              comme le font les vrais serveurs.
 *            - Les REFUS des vrais services : modele inconnu (404), cle refusee (401),
 *              outils refuses par un modele qui ne les sait pas (400, le texte exact
 *              d'Ollama).
 *            - Il RETIENT chaque corps de conversation recu : le banc lit ce qui est
 *              REELLEMENT parti (le message systeme, les outils, les resultats).
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEFAKESERVER_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEFAKESERVER_H__

#include "NKConverse/NkConverseProviders.h"
#include "NKCore/NkAtomic.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

#include <cstdio>
#include <cstring>

namespace nkentseu::converse {

	/**
	 * @class NkFakeAIServer
	 * @brief Un faux serveur local qui parle comme Ollama, un serveur compatible OpenAI et l'API Anthropic, pour les
	 *        bancs.
	 * Il écoute sur 127.0.0.1, rejoue des tours préparés (texte en morceaux, appels d'outils, refus) et garde ce
	 * qu'il a reçu (corps, chemins, en-têtes) pour que le banc le relise. Rien à installer.
	 * @ingroup ConverseModule
	 */
	class NkFakeAIServer {
		public:
			/**
			 * @struct Model
			 * @brief Un modèle que le faux serveur annonce : nom, outils, vision, taille et quantification.
			 */
			struct Model {
					NkString name;		///< le nom annoncé par /api/tags
					bool tools = true;	///< la capacité « tools » de /api/show
					bool vision = false; ///< (16/12/2026) la capacite « vision » de /api/show
					/**
					 * @brief La taille et la quantification que /api/tags dit de CE modèle.
					 *        Avant : « 7.6B » et « Q4_K_M » pour tous (d'où « 7.6B · Q4_K_M » sur chaque ligne des
					 *        vues) ; le défaut reste celui d'avant.
					 */
					NkString parameters = NkString("7.6B");
					NkString quant = NkString("Q4_K_M"); ///< la quantification annoncée (voir parameters)
					/// @brief (24/12/2026) LA LIMITE DU SERVICE : les `limit` prochaines conversations de CE modèle sont
					/// refusées en 429 (« rate_limit_error »), comme un vrai service au bout de son quota ; 0 : jamais
					/// (le défaut, celui d'avant), 0xFFFFFFFF : toujours. Les requêtes refusées sont comptées dans
					/// Requests().
					nkentseu::uint32 limit = 0u;
			};

			/**
			 * @struct Turn
			 * @brief Une réponse préparée : des morceaux de texte, des appels d'outils, ou un refus du modèle
			 *        (Anthropic).
			 */
			struct Turn {
					nkentseu::NkVector<NkString> chunks; ///< les morceaux de texte du flux, dans l'ordre
					nkentseu::NkVector<NkToolCall> calls; ///< les appels d'outils du tour
					/**
					 * @brief Anthropic : le tour finit par « stop_reason: refusal » (un
					 *        refus des garde-fous du modèle, HTTP 200), après les morceaux éventuels.
					 */
					bool refusal = false;
			};

			nkentseu::NkVector<Model> models; ///< les modèles annoncés
			/**
			 * @brief Non vide : OpenAI exige « Authorization: Bearer <cle> », Anthropic « x-api-key: <cle> ». Ollama
			 *        n'en demande jamais (comme le vrai).
			 */
			NkString expectedKey;
			/**
			 * @brief Vrai : /api/tags et /api/show rendent un JSON AÉRÉ (`"name": "x"`,
			 *        des retours à la ligne), comme un faux Ollama en Python : le lecteur de NkConverseModels doit
			 *        le lire.
			 */
			bool pretty = false;
			nkentseu::uint32 pauseMs = 30u; ///< entre deux morceaux du flux

			/// @brief Un faux serveur arrêté : rien n'écoute avant Start.
			NkFakeAIServer() = default;
			/// @brief Non copiable : le serveur possède son écoute et son fil.
			NkFakeAIServer(const NkFakeAIServer &) = delete;
			/// @brief Non copiable : le serveur possède son écoute et son fil.
			NkFakeAIServer &operator=(const NkFakeAIServer &) = delete;

			/// @brief Arrête le serveur s'il tourne (voir Stop).
			~NkFakeAIServer() {
				Stop();
			}

			/**
			 * @fn Start
			 * @brief Ouvre l'écoute sur 127.0.0.1, au premier port libre à partir de premier (40 essais), et lance le
			 *        fil du serveur.
			 * @param first le premier port essayé.
			 * @return false si aucun port n'est libre.
			 */
			bool Start(nkentseu::uint16 first = 39410u) {
				Stop();
				(void)nkentseu::net::NkSocket::PlatformInit();
				for (nkentseu::uint16 p = first; p < first + 40u; ++p) {
					if (mListener.Create(nkentseu::net::NkAddress::Loopback(p),
										 nkentseu::net::NkSocket::Type::NK_Socket_TCP) !=
						nkentseu::net::NkNetResult::NK_NetResult_OK)
						continue;
					if (mListener.Listen(8u) != nkentseu::net::NkNetResult::NK_NetResult_OK) {
						mListener.Close();
						continue;
					}
					(void)mListener.SetNonBlocking(true);
					mPort = p;
					break;
				}
				if (mPort == 0u)
					return false;
				mStop.Store(false);
				mThread = new nkentseu::threading::NkThread([this](void *) {
					// Le fil du faux serveur tourne sur sa boucle.
					Loop();
				});
				return true;
			}

			/**
			 * @fn Stop
			 * @brief Arrête le fil du serveur (en l'attendant) et ferme l'écoute.
			 */
			void Stop() {
				if (mThread) {
					mStop.Store(true);
					mThread->Join();
					delete mThread;
					mThread = nullptr;
				}
				mListener.Close();
				mPort = 0u;
			}

			/**
			 * @fn Port
			 * @brief Le port d'écoute.
			 * @return le port, ou 0 si le serveur est arrêté.
			 */
			nkentseu::uint16 Port() const {
				return mPort;
			}

			/**
			 * @fn Address
			 * @brief L'adresse de base du serveur : « http://127.0.0.1:<port> ».
			 * @return l'adresse.
			 */
			NkString Address() const {
				char b[48];
				std::snprintf(b, sizeof(b), "http://127.0.0.1:%u", static_cast<unsigned>(mPort));
				return NkString(b);
			}

			/**
			 * @fn Push
			 * @brief Ajoute un tour à la file des réponses ; chaque requête de conversation en consomme un.
			 * @param t le tour à rejouer.
			 */
			void Push(const Turn &t) {
				threading::NkLockGuard g(mLock);
				mTurns.PushBack(t);
			}

			/**
			 * @fn PushText
			 * @brief Raccourci : ajoute un tour de texte, livré en morceaux.
			 * @param chunks les morceaux de texte, dans l'ordre.
			 * @param n leur nombre.
			 */
			void PushText(const char *const *chunks, nkentseu::uint32 n) {
				Turn t;
				for (nkentseu::uint32 i = 0; i < n; ++i)
					t.chunks.PushBack(NkString(chunks[i]));
				Push(t);
			}

			/**
			 * @fn PushTool
			 * @brief Raccourci : ajoute un tour qui appelle un outil, précédé d'un texte si on le donne.
			 * @param name le nom de l'outil appelé.
			 * @param argumentsJson les arguments en JSON (« {} » si nul).
			 * @param textBefore le texte dit avant l'appel, ou nul.
			 */
			void PushTool(const char *name, const char *argumentsJson, const char *textBefore = nullptr) {
				Turn t;
				if (textBefore)
					t.chunks.PushBack(NkString(textBefore));
				NkToolCall a;
				a.name = NkString(name);
				a.arguments = NkString(argumentsJson ? argumentsJson : "{}");
				t.calls.PushBack(a);
				Push(t);
			}

			/**
			 * @fn RemainingTurns
			 * @brief Le nombre de tours préparés qui n'ont pas encore servi.
			 * @return la taille de la file.
			 */
			nkentseu::uint32 RemainingTurns() {
				threading::NkLockGuard g(mLock);
				return static_cast<nkentseu::uint32>(mTurns.Size());
			}

			/**
			 * @fn Requests
			 * @brief Le nombre de requêtes de conversation reçues.
			 * @return le nombre de corps gardés.
			 */
			nkentseu::uint32 Requests() {
				threading::NkLockGuard g(mLock);
				return static_cast<nkentseu::uint32>(mBody.Size());
			}

			/**
			 * @fn Request
			 * @brief Le corps d'une requête de conversation reçue.
			 * @param i son rang, dans l'ordre d'arrivée.
			 * @return le corps, ou une chaîne vide si i est hors limites.
			 */
			NkString Request(nkentseu::uint32 i) {
				threading::NkLockGuard g(mLock);
				return i < mBody.Size() ? mBody[i] : NkString();
			}

			/**
			 * @fn LastRequest
			 * @brief Le corps de la dernière requête de conversation reçue.
			 * @return le corps, ou une chaîne vide s'il n'y en a pas.
			 */
			NkString LastRequest() {
				threading::NkLockGuard g(mLock);
				return mBody.Empty() ? NkString() : mBody[mBody.Size() - 1];
			}

			/**
			 * @fn Calls
			 * @brief Le nombre de requêtes reçues, tous chemins confondus (« GET /api/tags »...).
			 * @return le nombre de chemins gardés.
			 */
			nkentseu::uint32 Calls() {
				threading::NkLockGuard g(mLock);
				return static_cast<nkentseu::uint32>(mPaths.Size());
			}

			/**
			 * @fn Paths
			 * @brief Tous les chemins demandés, un par ligne (« DELETE /api/delete »...).
			 * @return le texte des chemins.
			 */
			NkString Paths() {
				threading::NkLockGuard g(mLock);
				NkString t;
				for (nkentseu::usize i = 0; i < mPaths.Size(); ++i)
					t += mPaths[i] + "\n";
				return t;
			}

			/**
			 * @fn Headers
			 * @brief Les en-têtes de chaque requête reçue, pour que le banc vérifie ce qui est réellement parti.
			 * Pour chaque requête : « METHODE /chemin », puis une ligne par en-tête, puis « ==== » sur sa ligne.
			 * @return le texte de toutes les requêtes, dans l'ordre.
			 */
			NkString Headers() {
				threading::NkLockGuard g(mLock);
				NkString t;
				for (nkentseu::usize i = 0; i < mHeaders.Size(); ++i)
					t += mHeaders[i] + "\n====\n";
				return t;
			}

			/**
			 * @brief Vrai : /v1/messages exige l'en-tête « anthropic-version » (400 sinon),
			 *        comme le vrai.
			 */
			bool requireVersion = false;

			/**
			 * @fn ModelNames
			 * @brief Les noms des modèles encore servis (après un DELETE /api/delete), séparés par des virgules.
			 * @return la liste des noms.
			 */
			NkString ModelNames() {
				threading::NkLockGuard g(mLock);
				NkString t;
				for (nkentseu::usize i = 0; i < models.Size(); ++i)
					t += (i ? "," : "") + models[i].name;
				return t;
			}

		private:
			nkentseu::net::NkSocket mListener;
			nkentseu::uint16 mPort = 0u;
			nkentseu::threading::NkThread *mThread = nullptr;
			nkentseu::NkAtomicBool mStop{false};
			threading::NkMutex mLock;
			nkentseu::NkVector<Turn> mTurns;
			nkentseu::NkVector<NkString> mBody;
			nkentseu::NkVector<NkString> mPaths;
			nkentseu::NkVector<NkString> mHeaders; ///< (22/12/2026) « METHODE /chemin » puis les en-tetes recus
			nkentseu::uint32 mCallNumber = 0u;

			void Loop() {
				while (!mStop.Load()) {
					nkentseu::net::NkSocket client;
					nkentseu::net::NkAddress from;
					if (mListener.Accept(client, from) == nkentseu::net::NkNetResult::NK_NetResult_OK &&
						client.IsValid()) {
						(void)client.SetNonBlocking(false);
						Serve(client);
						client.Close();
						continue;
					}
					nkentseu::NkChrono::Sleep(static_cast<nkentseu::int64>(2));
				}
			}

			static bool Send(nkentseu::net::NkSocket &s, const NkString &t) {
				return t.Empty() || s.Send(t.CStr(), static_cast<nkentseu::uint32>(t.Length())) ==
										nkentseu::net::NkNetResult::NK_NetResult_OK;
			}

			/**
			 * @brief Le JSON aéré : une espace après « : », un retour et deux espaces
			 *        après « { » et « , » (hors des chaînes).
			 */
			static NkString Prettify(const NkString &j) {
				NkString o;
				bool string = false, escaped = false;
				for (NkString::SizeType i = 0; i < j.Length(); ++i) {
					const char c = j[i];
					o.Append(c);
					if (string) {
						if (escaped)
							escaped = false;
						else if (c == '\\')
							escaped = true;
						else if (c == '"')
							string = false;
						continue;
					}
					if (c == '"')
						string = true;
					else if (c == ':')
						o.Append(' ');
					else if (c == ',' || c == '{')
						o.Append("\n  ");
				}
				return o;
			}

			static void Reply(nkentseu::net::NkSocket &s, nkentseu::uint32 status, const char *type,
							  const NkString &body) {
				char b[256];
				std::snprintf(b, sizeof(b),
							  "HTTP/1.1 %u %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
							  static_cast<unsigned>(status), status == 200u ? "OK" : "Erreur", type,
							  static_cast<unsigned>(body.Length()));
				Send(s, NkString(b));
				Send(s, body);
			}

			void StreamStart(nkentseu::net::NkSocket &s, const char *type) {
				char b[200];
				std::snprintf(
					b, sizeof(b),
					"HTTP/1.1 200 OK\r\nContent-Type: %s\r\nTransfer-Encoding: chunked\r\nConnection: close\r\n\r\n",
					type);
				Send(s, NkString(b));
			}

			void Chunk(nkentseu::net::NkSocket &s, const NkString &d) {
				char b[24];
				std::snprintf(b, sizeof(b), "%X\r\n", static_cast<unsigned>(d.Length()));
				NkString m(b);
				m.Append(d);
				m.Append("\r\n");
				Send(s, m);
				if (pauseMs)
					nkentseu::NkChrono::Sleep(static_cast<nkentseu::int64>(pauseMs));
			}

			void StreamEnd(nkentseu::net::NkSocket &s) {
				Send(s, NkString("0\r\n\r\n"));
			}

			static NkString Header(const NkString &headers, const char *name) {
				// recherche sans casse de « \r\nnom: »
				NkString low = headers;
				low.ToLower();
				NkString key("\r\n");
				key.Append(name);
				key.Append(":");
				const NkString::SizeType i = low.Find(key.CStr());
				if (i == NkString::npos)
					return NkString();
				NkString::SizeType a = i + key.Length();
				NkString::SizeType f = headers.Find("\r\n", a);
				NkString v = headers.SubStr(a, (f == NkString::npos ? headers.Length() : f) - a);
				v.Trim();
				return v;
			}

			bool IsKnownModel(const NkString &name, bool &tools) const {
				for (nkentseu::usize i = 0; i < models.Size(); ++i)
					if (models[i].name == name) {
						tools = models[i].tools;
						return true;
					}
				return false;
			}

			/// @brief (24/12/2026) Vrai si la conversation de `name` doit être refusée en 429 ; en consomme une.
			bool LimitReached(const NkString &name) {
				threading::NkLockGuard g(mLock);
				for (nkentseu::usize i = 0; i < models.Size(); ++i)
					if (models[i].name == name && models[i].limit != 0u) {
						if (models[i].limit != 0xFFFFFFFFu)
							--models[i].limit;
						return true;
					}
				return false;
			}

			Turn Next() {
				threading::NkLockGuard g(mLock);
				if (mTurns.Empty()) {
					Turn t;
					t.chunks.PushBack(NkString("D'accord."));
					return t;
				}
				Turn t = mTurns[0];
				mTurns.Erase(mTurns.Begin());
				return t;
			}

			NkString CallId() {
				char b[32];
				std::snprintf(b, sizeof(b), "call_%u", static_cast<unsigned>(++mCallNumber));
				return NkString(b);
			}

			void Serve(nkentseu::net::NkSocket &s) {
				// ── LIRE la requete : en-tetes, puis Content-Length octets ──
				NkString raw;
				char buf[4096];
				NkString::SizeType headersEnd = NkString::npos;
				nkentseu::uint32 length = 0u;
				nkentseu::NkChrono clock;
				for (;;) {
					nkentseu::uint32 n = 0u;
					if (s.Recv(buf, sizeof(buf), n) != nkentseu::net::NkNetResult::NK_NetResult_OK || n == 0u)
						break;
					raw.Append(buf, static_cast<NkString::SizeType>(n));
					if (headersEnd == NkString::npos) {
						const NkString::SizeType p = raw.Find("\r\n\r\n");
						if (p != NkString::npos) {
							headersEnd = p + 4u;
							const NkString cl = Header(raw.SubStr(0, p + 2), "content-length");
							length = static_cast<nkentseu::uint32>(std::atoi(cl.CStr()));
						}
					}
					if (headersEnd != NkString::npos && raw.Length() - headersEnd >= length)
						break;
					if (clock.Elapsed().ToSeconds() > 5.0)
						break;
				}
				if (headersEnd == NkString::npos)
					return;
				const NkString headers = NkString("\r\n") + raw.SubStr(0, headersEnd - 2);
				const NkString body = raw.SubStr(headersEnd);
				const NkString::SizeType sp1 = raw.Find(' ');
				const NkString::SizeType sp2 = raw.Find(' ', sp1 + 1);
				const NkString method = raw.SubStr(0, sp1);
				const NkString path = raw.SubStr(sp1 + 1, sp2 - sp1 - 1);
				{
					threading::NkLockGuard g(mLock);
					mPaths.PushBack(method + " " + path);
					mHeaders.PushBack(method + " " + path + headers); // (22/12/2026) les en-tetes recus
				}
				// (22/12/2026) Comme le vrai service : /v1/messages sans « anthropic-version » est refuse (400).
				if (requireVersion && path.StartsWith("/v1/messages") && Header(headers, "anthropic-version").Empty()) {
					// clang-format off
					Reply(s, 400u, "application/json",
							 NkString("{\"type\":\"error\",\"error\":{\"type\":\"invalid_request_error\",\"message\":\"anthropic-version: header is required\"}}"));
					// clang-format on
					return;
				}

				// ── LES CLES ──
				const bool openAIPath = path.StartsWith("/v1/chat") || path == "/v1/models";
				const bool anthropicPath = path.StartsWith("/v1/messages");
				if (!expectedKey.Empty() && (openAIPath || anthropicPath)) {
					const NkString bearer = Header(headers, "authorization");
					const NkString xkey = Header(headers, "x-api-key");
					const bool ok = bearer == NkString("Bearer ") + expectedKey || xkey == expectedKey;
					if (!ok) {
						if (!xkey.Empty() || anthropicPath)
							// clang-format off
							Reply(s, 401u, "application/json",
									 NkString("{\"type\":\"error\",\"error\":{\"type\":\"authentication_error\",\"message\":\"invalid x-api-key\"}}"));
						else
							Reply(s, 401u, "application/json",
									 NkString("{\"error\":{\"message\":\"Incorrect API key provided\",\"type\":\"invalid_request_error\"}}"));
						// clang-format on
						return;
					}
				}

				// ── LES LISTES ──
				if (method == "GET" && path == "/api/tags") {
					NkString j("{\"models\":[");
					for (nkentseu::usize i = 0; i < models.Size(); ++i) {
						if (i)
							j.Append(',');
						j.Append("{\"name\":");
						NkJsonString(models[i].name, j);
						j.Append(",\"model\":");
						NkJsonString(models[i].name, j);
						// (22/12/2026) la taille et la quantification de CE modele. Avant, pour tous :
						// j.Append(",\"size\":4683087332,\"details\":{\"family\":\"qwen2\",\"parameter_size\":\"7.6B\","
						// 		 "\"quantization_level\":\"Q4_K_M\"}}");
						j.Append(",\"size\":4683087332,\"details\":{\"family\":\"qwen2\",\"parameter_size\":");
						NkJsonString(models[i].parameters, j);
						j.Append(",\"quantization_level\":");
						NkJsonString(models[i].quant, j);
						j.Append("}}");
					}
					j.Append("]}");
					Reply(s, 200u, "application/json", pretty ? Prettify(j) : j);
					return;
				}
				if (method == "POST" && path == "/api/show") {
					NkJsonDoc d;
					bool tools = false;
					if (!d.Read(body) || !IsKnownModel(d.TextOf(d.Root(), "model"), tools)) {
						Reply(s, 404u, "application/json", NkString("{\"error\":\"model not found\"}"));
						return;
					}
					NkString cap(tools ? "{\"capabilities\":[\"completion\",\"tools\"]}"
									   : "{\"capabilities\":[\"completion\"]}");
					for (nkentseu::usize i = 0; i < models.Size();
						 ++i) // (16/12/2026) « vision » seulement si on la declare
						if (models[i].vision && models[i].name == d.TextOf(d.Root(), "model"))
							cap = NkString(tools ? "{\"capabilities\":[\"completion\",\"vision\",\"tools\"]}"
												 : "{\"capabilities\":[\"completion\",\"vision\"]}");
					Reply(s, 200u, "application/json", pretty ? Prettify(cap) : cap);
					return;
				}
				// (22/12/2026) « Supprimer du disque » : DELETE /api/delete {"model":...} retire le modele de la
				// liste du faux service (200), un nom inconnu rend 404 comme Ollama. Rien d'autre n'est efface : c'est
				// un faux.
				if (method == "DELETE" && path == "/api/delete") {
					NkJsonDoc d;
					NkString name;
					if (d.Read(body)) {
						name = d.TextOf(d.Root(), "model");
						if (name.Empty())
							name = d.TextOf(d.Root(), "name");
					}
					bool found = false;
					{
						threading::NkLockGuard g(mLock);
						nkentseu::NkVector<Model> remain;
						for (nkentseu::usize i = 0; i < models.Size(); ++i) {
							if (!name.Empty() && models[i].name == name)
								found = true;
							else
								remain.PushBack(models[i]);
						}
						models = remain;
					}
					if (found)
						Reply(s, 200u, "application/json", NkString("{}"));
					else
						Reply(s, 404u, "application/json", NkString("{\"error\":\"model not found\"}"));
					return;
				}
				if (method == "GET" && path == "/v1/models") {
					NkString j("{\"object\":\"list\",\"data\":[");
					for (nkentseu::usize i = 0; i < models.Size(); ++i) {
						if (i)
							j.Append(',');
						j.Append("{\"id\":");
						NkJsonString(models[i].name, j);
						j.Append(",\"object\":\"model\",\"display_name\":");
						NkJsonString(models[i].name, j);
						j.Append('}');
					}
					j.Append("]}");
					Reply(s, 200u, "application/json", j);
					return;
				}

				// ── LES CONVERSATIONS ──
				const bool ollama = method == "POST" && path == "/api/chat";
				const bool openai = method == "POST" && path == "/v1/chat/completions";
				const bool anthropic = method == "POST" && anthropicPath;
				if (!ollama && !openai && !anthropic) {
					Reply(s, 404u, "text/plain", NkString("404 page not found"));
					return;
				}
				{
					threading::NkLockGuard g(mLock);
					mBody.PushBack(body);
				}
				NkJsonDoc d;
				if (!d.Read(body)) {
					Reply(s, 400u, "application/json", NkString("{\"error\":\"invalid JSON body\"}"));
					return;
				}
				const NkString model = d.TextOf(d.Root(), "model");
				bool tools = false;
				if (!IsKnownModel(model, tools)) {
					NkString e;
					if (ollama) {
						e = NkString("{\"error\":\"model \\\"");
						NkJsonEscape(model, e);
						e.Append("\\\" not found, try pulling it first\"}");
					} else {
						e = NkString("{\"error\":{\"message\":\"The model `");
						NkJsonEscape(model, e);
						e.Append("` does not exist\",\"type\":\"invalid_request_error\"}}");
					}
					Reply(s, 404u, "application/json", e);
					return;
				}
				// (24/12/2026) la limite du service atteinte pour ce modele : 429, le corps d'erreur de chaque
				// protocole
				if (LimitReached(model)) {
					if (anthropic)
						// clang-format off
						Reply(s, 429u, "application/json",
								 NkString("{\"type\":\"error\",\"error\":{\"type\":\"rate_limit_error\",\"message\":\"rate limit reached for this model\"}}"));
					else if (openai)
						Reply(s, 429u, "application/json",
								 NkString("{\"error\":{\"message\":\"Rate limit reached for this model\",\"type\":\"rate_limit_error\"}}"));
					// clang-format on
					else
						Reply(s, 429u, "application/json",
							  NkString("{\"error\":\"rate limit reached for this model\"}"));
					return;
				}
				if (ollama && !tools && d.Member(d.Root(), "tools") >= 0) {
					NkString e("{\"error\":\"registry.ollama.ai/library/");
					NkJsonEscape(model, e);
					e.Append(" does not support tools\"}");
					Reply(s, 400u, "application/json", e);
					return;
				}
				const Turn t = Next();
				if (ollama) {
					StreamStart(s, "application/x-ndjson");
					for (nkentseu::usize i = 0; i < t.chunks.Size(); ++i) {
						NkString l("{\"model\":");
						NkJsonString(model, l);
						l.Append(",\"message\":{\"role\":\"assistant\",\"content\":");
						NkJsonString(t.chunks[i], l);
						l.Append("},\"done\":false}\n");
						Chunk(s, l);
					}
					if (!t.calls.Empty()) {
						NkString l("{\"model\":");
						NkJsonString(model, l);
						l.Append(",\"message\":{\"role\":\"assistant\",\"content\":\"\",\"tool_calls\":[");
						for (nkentseu::usize k = 0; k < t.calls.Size(); ++k) {
							if (k)
								l.Append(',');
							l.Append("{\"function\":{\"name\":");
							NkJsonString(t.calls[k].name, l);
							l.Append(",\"arguments\":");
							l.Append(t.calls[k].arguments);
							l.Append("}}");
						}
						l.Append("]},\"done\":false}\n");
						Chunk(s, l);
					}
					NkString f("{\"model\":");
					NkJsonString(model, f);
					f.Append(
						",\"message\":{\"role\":\"assistant\",\"content\":\"\"},\"done\":true,\"done_reason\":\"stop\","
						"\"prompt_eval_count\":120,\"eval_count\":24}\n");
					Chunk(s, f);
					StreamEnd(s);
					return;
				}
				if (openai) {
					StreamStart(s, "text/event-stream");
					for (nkentseu::usize i = 0; i < t.chunks.Size(); ++i) {
						NkString l("data: {\"choices\":[{\"index\":0,\"delta\":{\"content\":");
						NkJsonString(t.chunks[i], l);
						l.Append("}}]}\n\n");
						Chunk(s, l);
					}
					for (nkentseu::usize k = 0; k < t.calls.Size(); ++k) {
						// LES ARGUMENTS EN DEUX FRAGMENTS, comme les vrais serveurs.
						const NkString &a = t.calls[k].arguments;
						const NkString::SizeType mi = a.Length() / 2u;
						char idx[16];
						std::snprintf(idx, sizeof(idx), "%u", static_cast<unsigned>(k));
						NkString l1("data: {\"choices\":[{\"index\":0,\"delta\":{\"tool_calls\":[{\"index\":");
						l1.Append(idx);
						l1.Append(",\"id\":");
						NkJsonString(CallId(), l1);
						l1.Append(",\"type\":\"function\",\"function\":{\"name\":");
						NkJsonString(t.calls[k].name, l1);
						l1.Append(",\"arguments\":");
						NkJsonString(a.SubStr(0, mi), l1);
						l1.Append("}}]}}]}\n\n");
						Chunk(s, l1);
						NkString l2("data: {\"choices\":[{\"index\":0,\"delta\":{\"tool_calls\":[{\"index\":");
						l2.Append(idx);
						l2.Append(",\"function\":{\"arguments\":");
						NkJsonString(a.SubStr(mi), l2);
						l2.Append("}}]}}]}\n\n");
						Chunk(s, l2);
					}
					// clang-format off
					Chunk(s, NkString(t.calls.Empty() ? "data: {\"choices\":[{\"index\":0,\"delta\":{},\"finish_reason\":\"stop\"}]}\n\n"
														   : "data: {\"choices\":[{\"index\":0,\"delta\":{},\"finish_reason\":\"tool_calls\"}]}\n\n"));
					// clang-format on
					Chunk(s, NkString("data: [DONE]\n\n"));
					StreamEnd(s);
					return;
				}
				// ANTHROPIC
				StreamStart(s, "text/event-stream");
				// clang-format off
				Chunk(s, NkString("event: message_start\ndata: {\"type\":\"message_start\",\"message\":{\"usage\":{\"input_tokens\":120}}}\n\n"));
				// clang-format on
				nkentseu::uint32 block = 0u;
				if (!t.chunks.Empty()) {
					Chunk(s, NkString("event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":0,"
									  "\"content_block\":{\"type\":\"text\",\"text\":\"\"}}\n\n"));
					for (nkentseu::usize i = 0; i < t.chunks.Size(); ++i) {
						NkString l("event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,"
								   "\"delta\":{\"type\":\"text_delta\",\"text\":");
						NkJsonString(t.chunks[i], l);
						l.Append("}}\n\n");
						Chunk(s, l);
					}
					Chunk(s, NkString(
								 "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":0}\n\n"));
					block = 1u;
				}
				for (nkentseu::usize k = 0; k < t.calls.Size(); ++k, ++block) {
					char idx[16];
					std::snprintf(idx, sizeof(idx), "%u", static_cast<unsigned>(block));
					NkString l("event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":");
					l.Append(idx);
					l.Append(",\"content_block\":{\"type\":\"tool_use\",\"id\":");
					NkJsonString(CallId(), l);
					l.Append(",\"name\":");
					NkJsonString(t.calls[k].name, l);
					l.Append(",\"input\":{}}}\n\n");
					Chunk(s, l);
					const NkString &a = t.calls[k].arguments;
					const NkString::SizeType mi = a.Length() / 2u;
					for (int part = 0; part < 2; ++part) {
						NkString p("event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":");
						p.Append(idx);
						p.Append(",\"delta\":{\"type\":\"input_json_delta\",\"partial_json\":");
						NkJsonString(part == 0 ? a.SubStr(0, mi) : a.SubStr(mi), p);
						p.Append("}}\n\n");
						Chunk(s, p);
					}
				}
				NkString md("event: message_delta\ndata: {\"type\":\"message_delta\",\"delta\":{\"stop_reason\":\"");
				// (22/12/2026) un refus des garde-fous : HTTP 200, « stop_reason: refusal » et ses details
				// clang-format off
				md.Append(t.refusal ? "refusal\",\"stop_details\":{\"type\":\"refusal\",\"category\":\"cyber\",\"explanation\":\"banc\"}"
								  : (t.calls.Empty() ? "end_turn\"" : "tool_use\""));
				// clang-format on
				md.Append("},\"usage\":{\"output_tokens\":24}}\n\n");
				Chunk(s, md);
				Chunk(s, NkString("event: message_stop\ndata: {\"type\":\"message_stop\"}\n\n"));
				StreamEnd(s);
			}
	};

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEFAKESERVER_H__
