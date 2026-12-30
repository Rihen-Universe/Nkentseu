/**
 * @file NkConverseMcp.h
 * @brief Le client MCP : brancher un serveur MCP (HTTP ou commande), lister et appeler ses outils, lire ses ressources.
 * @details Demande (11/12) : « se connecter à n'importe quel fournisseur et n'importe quel logiciel qui peut être manipulé par
 *          IA, de manière flexible ». Le Model Context Protocol est la prise commune de ces logiciels. Chez nous, avant ce
 *          fichier : NKCode était un SERVEUR MCP (Shell/NkIdeBridge.h, pour Claude Code) ; aucun CLIENT. Le voici.
 *
 *          LA SPÉCIFICATION SUIVIE (lue le 11/12, modelcontextprotocol.io/specification/2026-07-28) :
 *            - ère MODERNE (2026-07-28) : SANS poignée de main ; CHAQUE requête porte dans params._meta
 *              « io.modelcontextprotocol/protocolVersion » et « io.modelcontextprotocol/clientCapabilities » (requis),
 *              « io.modelcontextprotocol/clientInfo » (conseillé) ;
 *            - ère ANCIENNE (≤ 2025-11-25) : « initialize », puis « notifications/initialized », puis les requêtes ; en HTTP,
 *              la session « Mcp-Session-Id » rendue par le serveur ;
 *            - la détection (spécification, « Backward Compatibility ») : stdio, sonder par « server/discover » et retomber
 *              sur l'ancienne ère pour toute erreur qui n'est pas une erreur moderne reconnue ; HTTP, tenter une requête
 *              moderne et lire le corps d'un 400 avant de retomber. Une erreur moderne (-32022 version non prise, -32020
 *              en-têtes, -32021 capacité) dit « serveur moderne » : on NE retombe PAS ;
 *            - HTTP : chaque message est un POST ; « Accept: application/json, text/event-stream » ; les en-têtes miroirs
 *              « MCP-Protocol-Version », « Mcp-Method », « Mcp-Name » (tools/call, resources/read, prompts/get), en base64
 *              « =?base64?...?= » si la valeur n'est pas de l'ASCII sûr ; « Mcp-Param-<Nom> » pour chaque paramètre d'outil
 *              annoté « x-mcp-header » ; la réponse est un objet JSON OU un flux SSE dont le dernier message est la réponse ;
 *            - stdio : JSON-RPC, un message par ligne, sur l'entrée et la sortie d'un processus que NOUS lançons.
 *
 *          CE QUE CE CLIENT FAIT : lister les outils (pagination « nextCursor »), en appeler un, lister et lire les
 *          ressources. Ce qu'il ne fait PAS (dette déclarée) : les requêtes à plusieurs tours (« input_required » : il le
 *          dit et s'arrête), les abonnements (« subscriptions/listen »), l'OAuth MCP (un jeton porteur se colle ; le coffre
 *          le garde) ; en stdio, un processus PAR échange (l'ère moderne est sans état, c'est permis ; un processus gardé
 *          ouvert viendra si un serveur lent à démarrer le demande).
 *          LE LANCEUR stdio est posé par l'application (NkConverseAppLauncher, comme le coffre de NkAISetVault) : NKConverse
 *          ne crée aucun processus fenêtré ; NKEditorKit pose NkProcessusAvecEntree (sans fenêtre, entrée par tuyau).
 *          ⚠️ Le jeton porteur n'est JAMAIS journalisé. Contre-épreuve du banc : NK_CONVERSE_MUTATION=mcp-sans-meta (le
 *          _meta oublié : un serveur moderne doit refuser, le banc doit rougir).
 * @ingroup ConverseModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCONVERSE_NKCONVERSEMCP_H__
#define __NKENTSEU_NKCONVERSE_NKCONVERSEMCP_H__

#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @typedef NkLauncherEntry
	 * @brief Le lanceur d'une commande avec son entrée standard (posé par l'application) : `output` reçoit ce qu'elle
	 * écrit.
	 */
	using NkLauncherEntry = bool (*)(const NkString &command, const char *input, usize n, NkString &output,
									 int32 &code);

	/**
	 * @fn NkConverseAppLauncher
	 * @brief Le lanceur de commandes posé par l'application (nul tant qu'elle n'en a pas posé).
	 * Les outils CLI, « ant » et les serveurs MCP par commande ne lancent rien eux-mêmes : ils passent par ce lanceur.
	 * @return une référence vers le pointeur du lanceur.
	 */
	inline NkLauncherEntry &NkConverseAppLauncher() {
		static NkLauncherEntry f = nullptr;
		return f;
	}

	/**
	 * @fn NkConverseSetLauncher
	 * @brief Pose le lanceur de commandes de l'application, une fois au démarrage.
	 * @param f le lanceur (nul pour le retirer).
	 */
	inline void NkConverseSetLauncher(NkLauncherEntry f) {
		NkConverseAppLauncher() = f;
	}

	/**
	 * @struct NkMcpTool
	 * @brief Un outil d'un serveur MCP : nom, description et schéma des arguments (JSON compact).
	 * @ingroup ConverseModule
	 */
	struct NkMcpTool {
			NkString name, description; ///< le nom de l'outil et ce qu'il fait, tels que le serveur les donne
			NkString schema; ///< inputSchema, réécrit en JSON compact
	};

	/**
	 * @struct NkMcpResource
	 * @brief Une ressource d'un serveur MCP : adresse (uri), nom et type MIME.
	 * @ingroup ConverseModule
	 */
	struct NkMcpResource {
			NkString uri, name, type; ///< l'adresse, le nom et le type MIME de la ressource
	};

	namespace mcpdetail {
		/// @brief La version récente du protocole MCP (en-tête MCP-Protocol-Version et _meta).
		inline constexpr const char *kModern = "2026-07-28";
		/// @brief L'ancienne version du protocole, offerte à l'initialize d'un serveur d'avant.
		inline constexpr const char *kOld = "2025-11-25";

		/**
		 * @fn Number
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString Number(int64 v) {
			char r[24] = {};
			char b[24] = {};
			uint32 n = 0;
			const bool neg = v < 0;
			uint64 u = neg ? static_cast<uint64>(-v) : static_cast<uint64>(v);
			do {
				r[n++] = static_cast<char>('0' + u % 10u);
				u /= 10u;
			} while (u && n < 22u);
			uint32 k = 0;
			if (neg)
				b[k++] = '-';
			for (uint32 i = 0; i < n; ++i)
				b[k++] = r[n - 1u - i];
			return NkString(b);
		}

		/**
		 * @fn Min
		 * @brief Une copie en minuscules (les noms d'en-têtes se comparent sans la casse).
		 * @param s le texte.
		 * @return la copie en minuscules.
		 */
		inline NkString Min(NkString s) {
			s.ToLower();
			return s;
		}

		/**
		 * @fn Base64
		 * @brief Encode un texte en base64 standard (RFC 4648, avec bourrage), pour l'en-tête « =?base64?...?= ».
		 * @param s le texte.
		 * @return le texte encodé.
		 */
		inline NkString Base64(const NkString &s) {
			static const char *k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
			NkString o;
			const uint8 *d = reinterpret_cast<const uint8 *>(s.CStr());
			const usize n = s.Length();
			usize i = 0;
			for (; i + 2 < n; i += 3) {
				const uint32 v = (uint32(d[i]) << 16) | (uint32(d[i + 1]) << 8) | uint32(d[i + 2]);
				o.PushBack(k[(v >> 18) & 63]);
				o.PushBack(k[(v >> 12) & 63]);
				o.PushBack(k[(v >> 6) & 63]);
				o.PushBack(k[v & 63]);
			}
			if (n - i == 1) {
				const uint32 v = uint32(d[i]) << 16;
				o.PushBack(k[(v >> 18) & 63]);
				o.PushBack(k[(v >> 12) & 63]);
				o.Append("==");
			} else if (n - i == 2) {
				const uint32 v = (uint32(d[i]) << 16) | (uint32(d[i + 1]) << 8);
				o.PushBack(k[(v >> 18) & 63]);
				o.PushBack(k[(v >> 12) & 63]);
				o.PushBack(k[(v >> 6) & 63]);
				o.PushBack('=');
			}
			return o;
		}

		/**
		 * @fn HeaderValue
		 * @brief La valeur d'un en-tête miroir : telle quelle si elle est sûre, sinon encodée « =?base64?...?= ».
		 * Sûre : non vide, en ASCII visible (ou tabulation), sans espace au bord, et pas déjà de la forme encodée.
		 * @param v la valeur.
		 * @return la valeur à écrire dans l'en-tête.
		 */
		inline NkString HeaderValue(const NkString &v) {
			bool sure = !v.Empty() && v.CStr()[0] != ' ' && v.CStr()[v.Length() - 1u] != ' ';
			for (usize i = 0; sure && i < v.Length(); ++i) {
				const uint8 c = static_cast<uint8>(v.CStr()[i]);
				sure = (c >= 0x20u && c <= 0x7Eu) || c == 0x09u;
			}
			if (sure && v.StartsWith("=?base64?") && v.EndsWith("?="))
				sure = false;
			return sure ? v : NkString("=?base64?") + Base64(v) + "?=";
		}

		/**
		 * @fn HttpToken
		 * @brief Dit si un texte est un nom d'en-tête valide (« token » de la RFC 9110).
		 * @param s le texte.
		 * @return true s'il est non vide et ne contient que des caractères permis.
		 */
		inline bool HttpToken(const NkString &s) {
			if (s.Empty())
				return false;
			for (usize i = 0; i < s.Length(); ++i) {
				const char c = s.CStr()[i];
				const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
								c == '!' || c == '#' || c == '$' || c == '%' || c == '&' || c == '\'' || c == '*' ||
								c == '+' || c == '-' || c == '.' || c == '^' || c == '_' || c == '`' || c == '|' ||
								c == '~';
				if (!ok)
					return false;
			}
			return true;
		}

		/**
		 * @fn ReadResponse
		 * @brief Lit le corps d'une réponse MCP : du JSON direct, ou un flux SSE dont on garde le message qui porte
		 *        l'id.
		 * @param body le corps de la réponse.
		 * @param id l'identifiant de la requête attendue.
		 * @param d reçoit le document JSON lu.
		 * @return true si un objet JSON a été lu.
		 */
		inline bool ReadResponse(const NkString &body, int64 id, NkJsonDoc &d) {
			if (d.Read(body) && d.IsObject(d.Root()))
				return true;
			// SSE : des événements séparés par une ligne vide ; leurs lignes « data: » mises bout à bout.
			NkString data;
			usize p = 0;
			const NkString search = NkString("\"id\":") + Number(id);
			while (p <= body.Length()) {
				usize end = body.Find('\n', p);
				if (end == NkString::npos)
					end = body.Length();
				NkString line = body.SubStr(p, end - p);
				if (!line.Empty() && line.CStr()[line.Length() - 1u] == '\r')
					line = line.SubStr(0, line.Length() - 1u);
				if (line.StartsWith("data:")) {
					NkString v = line.SubStr(5);
					if (!v.Empty() && v.CStr()[0] == ' ')
						v = v.SubStr(1);
					if (!data.Empty())
						data.PushBack('\n');
					data += v;
				} else if (line.Empty() && !data.Empty()) {
					NkJsonDoc e;
					if (e.Read(data) && e.IsObject(e.Root()) &&
						(e.Member(e.Root(), "result") >= 0 || e.Member(e.Root(), "error") >= 0)) {
						NkString compact;
						e.Write(e.Root(), compact);
						if (compact.Contains(search.CStr()) ||
							e.Number(e.Member(e.Root(), "id"), -1.0) == static_cast<double>(id))
							return d.Read(data);
					}
					data.Clear();
				}
				if (end >= body.Length())
					break;
				p = end + 1;
			}
			if (!data.Empty()) {
				NkJsonDoc e;
				if (e.Read(data) && e.Number(e.Member(e.Root(), "id"), -1.0) == static_cast<double>(id))
					return d.Read(data);
			}
			return false;
		}

		/**
		 * @fn ModernError
		 * @brief Dit si la réponse est une erreur que seul un serveur MCP moderne rend (codes -32020 à -32022).
		 * Dans ce cas on ne retombe pas sur le protocole de l'ancienne ère.
		 * @param d la réponse lue.
		 * @return true pour une de ces erreurs.
		 */
		inline bool ModernError(const NkJsonDoc &d) {
			const int32 e = d.Member(d.Root(), "error");
			if (e < 0)
				return false;
			const double c = d.Number(d.Member(e, "code"), 0.0);
			return c == -32022.0 || c == -32020.0 || c == -32021.0;
		}

		/**
		 * @fn ParameterHeaders
		 * @brief Relève les annotations « x-mcp-header » d'un schéma d'outil : le nom de l'en-tête et le chemin de la
		 *        propriété.
		 * La recherche suit la seule chaîne des « properties », sur 8 niveaux au plus.
		 * @param d le document qui contient le schéma.
		 * @param schema le nœud du schéma.
		 * @param prefix le chemin des propriétés parentes (vide à la racine).
		 * @param names reçoit, à la suite, les noms d'en-têtes.
		 * @param paths reçoit, à la suite, les chemins des propriétés.
		 * @param depth le niveau courant (0 à l'appel).
		 * @return false si une annotation est invalide : l'outil est alors écarté.
		 */
		inline bool ParameterHeaders(const NkJsonDoc &d, int32 schema, const NkString &prefix,
									 NkVector<NkString> &names, NkVector<NkString> &paths, uint32 depth = 0u) {
			if (depth > 8u)
				return true;
			const int32 props = d.Member(schema, "properties");
			if (!d.IsObject(props))
				return true;
			for (uint32 k = 0; k < d.Size(props); ++k) {
				const char *key = d.Key(props, k);
				const int32 p = d.Element(props, k);
				const NkString path = prefix.Empty() ? NkString(key) : prefix + "." + key;
				const int32 x = d.Member(p, "x-mcp-header");
				if (x >= 0) {
					const NkString name = d.Text(x);
					const NkString type = d.TextOf(p, "type");
					if (!HttpToken(name) || !(type == "string" || type == "integer" || type == "boolean"))
						return false;
					for (usize i = 0; i < names.Size(); ++i)
						if (Min(names[i]) == Min(name))
							return false;
					names.PushBack(name);
					paths.PushBack(path);
				}
				if (!ParameterHeaders(d, p, path, names, paths, depth + 1u))
					return false;
			}
			return true;
		}
	} // namespace mcpdetail

	/**
	 * @class NkMcpClient
	 * @brief UN serveur MCP : `target` est une adresse « http(s)://... » (HTTP) ou une ligne de commande (stdio).
	 * @ingroup ConverseModule
	 */
	class NkMcpClient {
		public:
			NkString target;	///< l'adresse http(s) du serveur, ou sa ligne de commande (stdio)
			NkString token;		///< facultatif : « Authorization: Bearer » (HTTP seulement) ; jamais journalisé
			NkString error;		///< la dernière raison d'échec, lisible
			NkString version;	///< la version parlée, une fois l'ère connue
			bool modern = true; ///< l'ère, une fois connue
			bool eraKnown = false;	   ///< vrai une fois l'ère (modern) établie par le premier échange
			uint32 timeoutMs = 30000u; ///< le délai d'une requête HTTP, en millisecondes

			/**
			 * @fn IsHttp
			 * @brief Dit si la cible est un serveur HTTP (sinon c'est une commande à lancer).
			 * @return true si la cible commence par « http:// » ou « https:// ».
			 */
			bool IsHttp() const {
				return target.StartsWith("http://") || target.StartsWith("https://");
			}

			/**
			 * @fn Tools
			 * @brief Liste les outils du serveur, toutes les pages (20 au plus).
			 * Un outil dont l'annotation « x-mcp-header » est invalide est écarté.
			 * @param out vidé, puis reçoit les outils.
			 * @return false si une requête échoue (erreur dit pourquoi).
			 */
			bool Tools(NkVector<NkMcpTool> &out) {
				out.Clear();
				mToolHeaders.Clear();
				NkString cursor;
				for (int32 page = 0; page < 20; ++page) {
					NkString params;
					if (!cursor.Empty()) {
						params = "\"cursor\":";
						NkJsonString(cursor, params);
					}
					NkJsonDoc d;
					if (!Request("tools/list", params, NkString(), d))
						return false;
					const int32 res = d.Member(d.Root(), "result");
					const int32 list = d.Member(res, "tools");
					for (uint32 i = 0; i < d.Size(list); ++i) {
						const int32 t = d.Element(list, i);
						NkMcpTool o;
						o.name = d.TextOf(t, "name");
						o.description = d.TextOf(t, "description");
						const int32 sc = d.Member(t, "inputSchema");
						if (sc >= 0)
							d.Write(sc, o.schema);
						NkVector<NkString> names, paths;
						if (o.name.Empty() || !mcpdetail::ParameterHeaders(d, sc, NkString(), names, paths))
							continue; // spécification : l'outil invalide est retiré de la liste
						for (usize j = 0; j < names.Size(); ++j)
							mToolHeaders.PushBack({o.name, names[j], paths[j]});
						out.PushBack(o);
					}
					cursor = d.TextOf(res, "nextCursor");
					if (cursor.Empty())
						break;
				}
				return true;
			}

			/**
			 * @fn Call
			 * @brief Appelle un outil du serveur.
			 * @param name le nom de l'outil.
			 * @param argumentsJson les arguments, un objet JSON (« {} » si vide).
			 * @param text vidé, puis reçoit les morceaux de texte du résultat.
			 * @param toolError reçoit true si l'outil a répondu « isError ».
			 * @return false si l'appel n'a pas abouti (arguments illisibles, requête échouée ; erreur dit pourquoi).
			 */
			bool Call(const NkString &name, const NkString &argumentsJson, NkString &text, bool &toolError) {
				text.Clear();
				toolError = false;
				NkJsonDoc a;
				if (!a.Read(argumentsJson.Empty() ? NkString("{}") : argumentsJson) || !a.IsObject(a.Root())) {
					error = "Les arguments de l'outil ne sont pas un objet JSON.";
					return false;
				}
				NkString params("\"name\":");
				NkJsonString(name, params);
				params += ",\"arguments\":";
				a.Write(a.Root(), params);
				// les en-têtes « Mcp-Param-<Nom> » des paramètres annotés (HTTP)
				NkString extra;
				for (usize i = 0; i < mToolHeaders.Size(); ++i) {
					if (mToolHeaders[i].tool != name)
						continue;
					const int32 v = a.Path(a.Root(), mToolHeaders[i].path.CStr());
					if (v < 0 || a.KindOf(v) == NkJsonDoc::NK_JsonDoc_Null)
						continue;
					NkString val = a.KindOf(v) == NkJsonDoc::NK_JsonDoc_Boolean
									   ? NkString(a.Boolean(v) ? "true" : "false")
									   : a.Text(v);
					if (a.KindOf(v) == NkJsonDoc::NK_JsonDoc_Number)
						val = a.N(v)->text; // le lexème tel qu'écrit (« 42 »), pas un double reformaté
					extra +=
						NkString("Mcp-Param-") + mToolHeaders[i].header + "\n" + mcpdetail::HeaderValue(val) + "\n";
				}
				NkJsonDoc d;
				if (!Request("tools/call", params, name, d, extra))
					return false;
				const int32 res = d.Member(d.Root(), "result");
				if (d.TextOf(res, "resultType", "complete") != "complete") {
					error = "Le serveur demande une information de plus (input_required) : pas encore pris en charge.";
					return false;
				}
				toolError = d.Boolean(d.Member(res, "isError"));
				const int32 content = d.Member(res, "content");
				for (uint32 i = 0; i < d.Size(content); ++i) {
					const int32 c = d.Element(content, i);
					if (d.TextOf(c, "type") == "text") {
						if (!text.Empty())
							text.PushBack('\n');
						text += d.TextOf(c, "text");
					}
				}
				return true;
			}

			/**
			 * @fn Resources
			 * @brief Liste les ressources du serveur, toutes les pages (20 au plus).
			 * @param out vidé, puis reçoit les ressources.
			 * @return false si une requête échoue.
			 */
			bool Resources(NkVector<NkMcpResource> &out) {
				out.Clear();
				NkString cursor;
				for (int32 page = 0; page < 20; ++page) {
					NkString params;
					if (!cursor.Empty()) {
						params = "\"cursor\":";
						NkJsonString(cursor, params);
					}
					NkJsonDoc d;
					if (!Request("resources/list", params, NkString(), d))
						return false;
					const int32 res = d.Member(d.Root(), "result");
					const int32 list = d.Member(res, "resources");
					for (uint32 i = 0; i < d.Size(list); ++i) {
						const int32 r = d.Element(list, i);
						out.PushBack({d.TextOf(r, "uri"), d.TextOf(r, "name"), d.TextOf(r, "mimeType")});
					}
					cursor = d.TextOf(res, "nextCursor");
					if (cursor.Empty())
						break;
				}
				return true;
			}

			/**
			 * @fn Read
			 * @brief Lit une ressource du serveur et met bout à bout ses textes.
			 * @param uri l'adresse de la ressource.
			 * @param text vidé, puis reçoit le texte.
			 * @return false si la requête échoue.
			 */
			bool Read(const NkString &uri, NkString &text) {
				text.Clear();
				NkString params("\"uri\":");
				NkJsonString(uri, params);
				NkJsonDoc d;
				if (!Request("resources/read", params, uri, d))
					return false;
				const int32 list = d.Path(d.Root(), "result.contents");
				for (uint32 i = 0; i < d.Size(list); ++i)
					text += d.TextOf(d.Element(list, i), "text");
				return true;
			}

		private:
			struct ToolHeader {
					NkString tool, header, path;
			};

			NkVector<ToolHeader> mToolHeaders;
			NkString mSession; ///< ancienne ère, HTTP : « Mcp-Session-Id »
			int64 mId = 0;

			/** @brief Le message JSON-RPC complet. `modernMeta` : ajoute le _meta de l'ère moderne. */
			NkString Message(int64 id, const char *method, const NkString &params, bool modernMeta) const {
				NkString m("{\"jsonrpc\":\"2.0\",");
				if (id >= 0)
					m += NkString("\"id\":") + mcpdetail::Number(id) + ",";
				m += "\"method\":";
				NkJsonString(method, m);
				const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
				const bool withoutMeta = mut && NkString(mut) == "mcp-sans-meta"; // CONTRE-EPREUVE : le _meta oublié
				NkString p = params;
				if (modernMeta && !withoutMeta) {
					if (!p.Empty())
						p += ",";
					p += NkString("\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"") + mcpdetail::kModern +
						 "\",\"io.modelcontextprotocol/clientInfo\":{\"name\":\"Nkentseu\",\"version\":\"1.0\"},"
						 "\"io.modelcontextprotocol/clientCapabilities\":{}}";
				}
				m += ",\"params\":{" + p + "}}";
				return m;
			}

			NkString Initialize(int64 id) const {
				return Message(id, "initialize",
							   NkString("\"protocolVersion\":\"") + mcpdetail::kOld +
								   "\",\"capabilities\":{},\"clientInfo\":{\"name\":\"Nkentseu\",\"version\":\"1.0\"}",
							   false);
			}

			// ── HTTP ──
			bool Post(const NkString &body, const char *method, const NkString &name, const NkString &extra,
					  bool modernHeaders, NkAIHttpResult &res) {
				NkAIHttpRequest rq;
				rq.post = true;
				rq.url = target;
				rq.timeoutMs = timeoutMs;
				rq.body = body;
				rq.headers.PushBack({NkString("Accept"), NkString("application/json, text/event-stream")});
				rq.headers.PushBack(
					{NkString("MCP-Protocol-Version"), NkString(modernHeaders ? mcpdetail::kModern : mcpdetail::kOld)});
				if (modernHeaders) {
					rq.headers.PushBack({NkString("Mcp-Method"), NkString(method)});
					if (!name.Empty())
						rq.headers.PushBack({NkString("Mcp-Name"), mcpdetail::HeaderValue(name)});
					// extra : « nom\nvaleur\n » répétés
					usize p = 0;
					while (p < extra.Length()) {
						const usize a = extra.Find('\n', p);
						const usize b = a == NkString::npos ? NkString::npos : extra.Find('\n', a + 1);
						if (b == NkString::npos)
							break;
						rq.headers.PushBack({extra.SubStr(p, a - p), extra.SubStr(a + 1, b - a - 1)});
						p = b + 1;
					}
				} else if (!mSession.Empty()) {
					rq.headers.PushBack({NkString("Mcp-Session-Id"), mSession});
				}
				if (!token.Empty())
					rq.headers.PushBack({NkString("Authorization"), NkString("Bearer ") + token});
				const bool ok = NkAIHttp(rq, res);
				for (usize i = 0; i < rq.headers.Size(); ++i)
					if (rq.headers[i].key == "Authorization")
						rq.headers[i].value.Clear();
				if (!ok)
					error = NkString("Le serveur MCP ne répond pas : ") + res.error;
				return ok;
			}

			bool InitializeHttp() {
				NkAIHttpResult res;
				const int64 id = ++mId;
				mSession.Clear();
				if (!Post(Initialize(id), "initialize", NkString(), NkString(), false, res))
					return false;
				NkJsonDoc d;
				if (res.status != 200u || !mcpdetail::ReadResponse(res.body, id, d) ||
					d.Member(d.Root(), "result") < 0) {
					error = NkString("Le serveur MCP refuse « initialize » (statut ") + mcpdetail::Number(res.status) +
							").";
					return false;
				}
				version = d.TextOf(d.Member(d.Root(), "result"), "protocolVersion", mcpdetail::kOld);
				for (usize i = 0; i < res.responseHeaders.Size(); ++i)
					if (mcpdetail::Min(res.responseHeaders[i].key) == "mcp-session-id")
						mSession = res.responseHeaders[i].value;
				NkAIHttpResult r2;
				(void)Post(Message(-1, "notifications/initialized", NkString(), false), "notifications/initialized",
						   NkString(), NkString(), false, r2);
				return true;
			}

			bool HttpRequest(const char *method, const NkString &params, const NkString &name, NkJsonDoc &d,
							 const NkString &extra) {
				if (!eraKnown || modern) {
					const int64 id = ++mId;
					NkAIHttpResult res;
					if (!Post(Message(id, method, params, true), method, name, extra, true, res))
						return false;
					const bool read = mcpdetail::ReadResponse(res.body, id, d);
					if (res.status == 200u && read) {
						eraKnown = modern = true;
						version = mcpdetail::kModern;
						return Conclude(d);
					}
					if (read && mcpdetail::ModernError(d)) {
						eraKnown = modern = true; // serveur moderne : on ne retombe pas, on dit pourquoi
						return Conclude(d);
					}
					if (eraKnown || res.status < 400u || res.status >= 500u) {
						error = NkString("Réponse MCP inattendue (statut ") + mcpdetail::Number(res.status) + ").";
						return false;
					}
					// 4xx sans erreur moderne : serveur de l'ancienne ère
					eraKnown = true;
					modern = false;
					if (!InitializeHttp())
						return false;
				}
				if (mSession.Empty() && version.Empty() && !InitializeHttp())
					return false;
				const int64 id = ++mId;
				NkAIHttpResult res;
				if (!Post(Message(id, method, params, false), method, name, extra, false, res))
					return false;
				if (!mcpdetail::ReadResponse(res.body, id, d)) {
					error = NkString("Réponse MCP illisible (statut ") + mcpdetail::Number(res.status) + ").";
					return false;
				}
				return Conclude(d);
			}

			// ── stdio : un processus par échange, les messages par lignes ──
			bool Launch(const NkString &lines, NkString &output) {
				NkLauncherEntry f = NkConverseAppLauncher();
				if (!f) {
					error = "Cette application ne sait pas lancer un serveur MCP local (aucun lanceur posé).";
					return false;
				}
				int32 code = 0;
				if (!f(target, lines.CStr(), lines.Length(), output, code)) {
					error = "Le serveur MCP local n'a pas pu être lancé.";
					return false;
				}
				return true;
			}

			/** @brief La ligne de `output` qui porte la réponse `id`. */
			static bool Line(const NkString &output, int64 id, NkJsonDoc &d) {
				usize p = 0;
				while (p < output.Length()) {
					usize end = output.Find('\n', p);
					if (end == NkString::npos)
						end = output.Length();
					const NkString l = output.SubStr(p, end - p);
					NkJsonDoc e;
					if (l.StartsWith("{") && e.Read(l) &&
						e.Number(e.Member(e.Root(), "id"), -1.0) == static_cast<double>(id))
						return d.Read(l);
					p = end + 1;
				}
				return false;
			}

			bool StdioRequest(const char *method, const NkString &params, NkJsonDoc &d) {
				if (!eraKnown || modern) {
					const int64 idD = ++mId, id = ++mId;
					const NkString lines = Message(idD, "server/discover", NkString(), true) + "\n" +
										   Message(id, method, params, true) + "\n";
					NkString output;
					if (!Launch(lines, output))
						return false;
					NkJsonDoc dd;
					const bool seen = Line(output, idD, dd);
					if (seen && (dd.Member(dd.Root(), "result") >= 0 || mcpdetail::ModernError(dd))) {
						eraKnown = modern = true;
						version = mcpdetail::kModern;
						if (!Line(output, id, d)) {
							error = "Le serveur MCP n'a pas répondu à la requête.";
							return false;
						}
						return Conclude(d);
					}
					eraKnown = true;
					modern = false; // toute autre réponse (ou aucune) : l'ancienne ère
				}
				const int64 idI = ++mId, id = ++mId;
				const NkString lines = Initialize(idI) + "\n" +
									   Message(-1, "notifications/initialized", NkString(), false) + "\n" +
									   Message(id, method, params, false) + "\n";
				NkString output;
				if (!Launch(lines, output))
					return false;
				NkJsonDoc di;
				if (!Line(output, idI, di) || di.Member(di.Root(), "result") < 0) {
					error = "Le serveur MCP local ne répond ni à « server/discover » ni à « initialize ».";
					return false;
				}
				version = di.TextOf(di.Member(di.Root(), "result"), "protocolVersion", mcpdetail::kOld);
				if (!Line(output, id, d)) {
					error = "Le serveur MCP n'a pas répondu à la requête.";
					return false;
				}
				return Conclude(d);
			}

			bool Request(const char *method, const NkString &params, const NkString &name, NkJsonDoc &d,
						 const NkString &extra = NkString()) {
				error.Clear();
				return IsHttp() ? HttpRequest(method, params, name, d, extra) : StdioRequest(method, params, d);
			}

			/** @brief Une réponse lue : un résultat (vrai) ou une erreur JSON-RPC (faux, nommée). */
			bool Conclude(const NkJsonDoc &d) {
				const int32 e = d.Member(d.Root(), "error");
				if (e >= 0) {
					error = NkString("Erreur MCP ") +
							mcpdetail::Number(static_cast<int64>(d.Number(d.Member(e, "code"), 0.0))) + " : " +
							d.TextOf(e, "message");
					return false;
				}
				if (d.Member(d.Root(), "result") < 0) {
					error = "Réponse MCP sans résultat.";
					return false;
				}
				return true;
			}
	};

	/**
	 * @fn NkMcpTry
	 * @brief Branche un serveur MCP et liste ses outils (service mcpEssayer du kit).
	 * @param target l'adresse HTTP ou la commande du serveur.
	 * @param token le jeton d'accès, ou vide.
	 * @param report reçoit « n outils : a, b, c (MCP version) », 8 noms au plus ; jamais le jeton.
	 * @param why en cas d'échec, la raison.
	 * @return true si la liste des outils a été lue.
	 */
	inline bool NkMcpTry(const NkString &target, const NkString &token, NkString &report, NkString &why) {
		NkMcpClient c;
		c.target = target;
		c.token = token;
		NkVector<NkMcpTool> o;
		if (!c.Tools(o)) {
			why = c.error;
			return false;
		}
		report = mcpdetail::Number(static_cast<int64>(o.Size())) + (o.Size() > 1u ? " outils" : " outil");
		for (usize i = 0; i < o.Size() && i < 8u; ++i)
			report += (i == 0 ? NkString(" : ") : NkString(", ")) + o[i].name;
		report += NkString(" (MCP ") + c.version + ")";
		return true;
	}

} // namespace nkentseu::converse

#endif // __NKENTSEU_NKCONVERSE_NKCONVERSEMCP_H__
