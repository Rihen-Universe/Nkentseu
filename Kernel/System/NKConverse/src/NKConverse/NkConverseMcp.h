#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkConverseMcp.h — LE CLIENT MCP : BRANCHER N'IMPORTE QUEL SERVEUR MCP (OUTILS, RESSOURCES) (11/12/2026, connexion-ia-3).
//
// Rodolf (11/12) : « se connecter à n'importe quel fournisseur et n'importe quel logiciel qui peut être manipulé par
// IA, de manière flexible ». Le Model Context Protocol est la prise commune de ces logiciels. Chez nous, avant ce
// fichier : NKCode était un SERVEUR MCP (Shell/NkIdeBridge.h, pour Claude Code) ; aucun CLIENT. Le voici.
//
// LA SPÉCIFICATION SUIVIE (lue le 11/12, modelcontextprotocol.io/specification/2026-07-28) :
//   - ère MODERNE (2026-07-28) : SANS poignée de main ; CHAQUE requête porte dans params._meta
//     « io.modelcontextprotocol/protocolVersion » et « io.modelcontextprotocol/clientCapabilities » (requis),
//     « io.modelcontextprotocol/clientInfo » (conseillé) ;
//   - ère ANCIENNE (≤ 2025-11-25) : « initialize », puis « notifications/initialized », puis les requêtes ; en HTTP,
//     la session « Mcp-Session-Id » rendue par le serveur ;
//   - la détection (spécification, « Backward Compatibility ») : stdio, sonder par « server/discover » et retomber
//     sur l'ancienne ère pour toute erreur qui n'est pas une erreur moderne reconnue ; HTTP, tenter une requête
//     moderne et lire le corps d'un 400 avant de retomber. Une erreur moderne (-32022 version non prise, -32020
//     en-têtes, -32021 capacité) dit « serveur moderne » : on NE retombe PAS ;
//   - HTTP : chaque message est un POST ; « Accept: application/json, text/event-stream » ; les en-têtes miroirs
//     « MCP-Protocol-Version », « Mcp-Method », « Mcp-Name » (tools/call, resources/read, prompts/get), en base64
//     « =?base64?...?= » si la valeur n'est pas de l'ASCII sûr ; « Mcp-Param-<Nom> » pour chaque paramètre d'outil
//     annoté « x-mcp-header » ; la réponse est un objet JSON OU un flux SSE dont le dernier message est la réponse ;
//   - stdio : JSON-RPC, un message par ligne, sur l'entrée et la sortie d'un processus que NOUS lançons.
//
// CE QUE CE CLIENT FAIT : lister les outils (pagination « nextCursor »), en appeler un, lister et lire les
// ressources. Ce qu'il ne fait PAS (dette déclarée) : les requêtes à plusieurs tours (« input_required » : il le
// dit et s'arrête), les abonnements (« subscriptions/listen »), l'OAuth MCP (un jeton porteur se colle ; le coffre
// le garde) ; en stdio, un processus PAR échange (l'ère moderne est sans état, c'est permis ; un processus gardé
// ouvert viendra si un serveur lent à démarrer le demande).
// LE LANCEUR stdio est posé par l'application (NkConverseLanceurApp, comme le coffre de NkIaPoserCoffre) : NKConverse
// ne crée aucun processus fenêtré ; NKEditorKit pose NkProcessusAvecEntree (sans fenêtre, entrée par tuyau).
// ⚠️ Le jeton porteur n'est JAMAIS journalisé. Contre-épreuve du banc : NK_CONVERSE_MUTATION=mcp-sans-meta (le
// _meta oublié : un serveur moderne doit refuser, le banc doit rougir).
// =============================================================================

/**
 * @file NkConverseMcp.h
 * @brief Le client MCP : brancher un serveur MCP (HTTP ou commande), lister et appeler ses outils, lire ses ressources.
 * @ingroup ConverseModule
 */
#include "NKConverse/NkConverseTransport.h"
#include "NKConverse/NkConverseJson.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu::converse {

	/**
	 * @brief Le lanceur d'une commande avec son entrée standard (posé par l'application) : `sortie` reçoit ce qu'elle écrit.
	 */
	using NkLanceurEntree = bool (*)(const NkString &commande, const char *entree, usize n, NkString &sortie, int32 &code);
	/**
	 * @brief Le lanceur de commandes posé par l'application (nul tant qu'elle n'en a pas posé).
	 * Les outils CLI, « ant » et les serveurs MCP par commande ne lancent rien eux-mêmes : ils passent par ce lanceur.
	 * @return une référence vers le pointeur du lanceur.
	 */
	inline NkLanceurEntree &NkConverseLanceurApp() {
		static NkLanceurEntree f = nullptr;
		return f;
	}
	/**
	 * @brief Pose le lanceur de commandes de l'application, une fois au démarrage.
	 * @param f le lanceur (nul pour le retirer).
	 */
	inline void NkConversePoserLanceur(NkLanceurEntree f) {
		NkConverseLanceurApp() = f;
	}

	/**
	 * @brief Un outil d'un serveur MCP : nom, description et schéma des arguments (JSON compact).
	 * @ingroup ConverseModule
	 */
	struct NkMcpOutil {
			NkString nom, description;
			NkString schema; ///< inputSchema, réécrit en JSON compact
	};
	/**
	 * @brief Une ressource d'un serveur MCP : adresse (uri), nom et type MIME.
	 * @ingroup ConverseModule
	 */
	struct NkMcpRessource {
			NkString uri, nom, type;
	};

	namespace mcpdetail {
		inline constexpr const char *kModerne = "2026-07-28";
		inline constexpr const char *kAncienne = "2025-11-25";

		/**
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString Nombre(int64 v) {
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
		 * @brief Une copie en minuscules (les noms d'en-têtes se comparent sans la casse).
		 * @param s le texte.
		 * @return la copie en minuscules.
		 */
		inline NkString Min(NkString s) {
			s.ToLower();
			return s;
		}
		/**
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
		 * @brief La valeur d'un en-tête miroir : telle quelle si elle est sûre, sinon encodée « =?base64?...?= ».
		 * Sûre : non vide, en ASCII visible (ou tabulation), sans espace au bord, et pas déjà de la forme encodée.
		 * @param v la valeur.
		 * @return la valeur à écrire dans l'en-tête.
		 */
		inline NkString ValeurEntete(const NkString &v) {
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
		 * @brief Dit si un texte est un nom d'en-tête valide (« token » de la RFC 9110).
		 * @param s le texte.
		 * @return true s'il est non vide et ne contient que des caractères permis.
		 */
		inline bool JetonHttp(const NkString &s) {
			if (s.Empty())
				return false;
			for (usize i = 0; i < s.Length(); ++i) {
				const char c = s.CStr()[i];
				const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '!' || c == '#' ||
								c == '$' || c == '%' || c == '&' || c == '\'' || c == '*' || c == '+' || c == '-' || c == '.' || c == '^' ||
								c == '_' || c == '`' || c == '|' || c == '~';
				if (!ok)
					return false;
			}
			return true;
		}
		/**
		 * @brief Lit le corps d'une réponse MCP : du JSON direct, ou un flux SSE dont on garde le message qui porte
		 *        l'id.
		 * @param corps le corps de la réponse.
		 * @param id l'identifiant de la requête attendue.
		 * @param d reçoit le document JSON lu.
		 * @return true si un objet JSON a été lu.
		 */
		inline bool LireReponse(const NkString &corps, int64 id, NkJsonDoc &d) {
			if (d.Lire(corps) && d.EstObjet(d.Racine()))
				return true;
			// SSE : des événements séparés par une ligne vide ; leurs lignes « data: » mises bout à bout.
			NkString donnees;
			usize p = 0;
			const NkString cherche = NkString("\"id\":") + Nombre(id);
			while (p <= corps.Length()) {
				usize fin = corps.Find('\n', p);
				if (fin == NkString::npos)
					fin = corps.Length();
				NkString ligne = corps.SubStr(p, fin - p);
				if (!ligne.Empty() && ligne.CStr()[ligne.Length() - 1u] == '\r')
					ligne = ligne.SubStr(0, ligne.Length() - 1u);
				if (ligne.StartsWith("data:")) {
					NkString v = ligne.SubStr(5);
					if (!v.Empty() && v.CStr()[0] == ' ')
						v = v.SubStr(1);
					if (!donnees.Empty())
						donnees.PushBack('\n');
					donnees += v;
				} else if (ligne.Empty() && !donnees.Empty()) {
					NkJsonDoc e;
					if (e.Lire(donnees) && e.EstObjet(e.Racine()) && (e.Membre(e.Racine(), "result") >= 0 || e.Membre(e.Racine(), "error") >= 0)) {
						NkString compact;
						e.Ecrire(e.Racine(), compact);
						if (compact.Contains(cherche.CStr()) || e.Nombre(e.Membre(e.Racine(), "id"), -1.0) == static_cast<double>(id))
							return d.Lire(donnees);
					}
					donnees.Clear();
				}
				if (fin >= corps.Length())
					break;
				p = fin + 1;
			}
			if (!donnees.Empty()) {
				NkJsonDoc e;
				if (e.Lire(donnees) && e.Nombre(e.Membre(e.Racine(), "id"), -1.0) == static_cast<double>(id))
					return d.Lire(donnees);
			}
			return false;
		}
		/**
		 * @brief Dit si la réponse est une erreur que seul un serveur MCP moderne rend (codes -32020 à -32022).
		 * Dans ce cas on ne retombe pas sur le protocole de l'ancienne ère.
		 * @param d la réponse lue.
		 * @return true pour une de ces erreurs.
		 */
		inline bool ErreurModerne(const NkJsonDoc &d) {
			const int32 e = d.Membre(d.Racine(), "error");
			if (e < 0)
				return false;
			const double c = d.Nombre(d.Membre(e, "code"), 0.0);
			return c == -32022.0 || c == -32020.0 || c == -32021.0;
		}
		/**
		 * @brief Relève les annotations « x-mcp-header » d'un schéma d'outil : le nom de l'en-tête et le chemin de la
		 *        propriété.
		 * La recherche suit la seule chaîne des « properties », sur 8 niveaux au plus.
		 * @param d le document qui contient le schéma.
		 * @param schema le nœud du schéma.
		 * @param prefixe le chemin des propriétés parentes (vide à la racine).
		 * @param noms reçoit, à la suite, les noms d'en-têtes.
		 * @param chemins reçoit, à la suite, les chemins des propriétés.
		 * @param profondeur le niveau courant (0 à l'appel).
		 * @return false si une annotation est invalide : l'outil est alors écarté.
		 */
		inline bool EntetesParametres(const NkJsonDoc &d, int32 schema, const NkString &prefixe, NkVector<NkString> &noms,
									  NkVector<NkString> &chemins, uint32 profondeur = 0u) {
			if (profondeur > 8u)
				return true;
			const int32 props = d.Membre(schema, "properties");
			if (!d.EstObjet(props))
				return true;
			for (uint32 k = 0; k < d.Taille(props); ++k) {
				const char *cle = d.Cle(props, k);
				const int32 p = d.Element(props, k);
				const NkString chemin = prefixe.Empty() ? NkString(cle) : prefixe + "." + cle;
				const int32 x = d.Membre(p, "x-mcp-header");
				if (x >= 0) {
					const NkString nom = d.Texte(x);
					const NkString type = d.TexteDe(p, "type");
					if (!JetonHttp(nom) || !(type == "string" || type == "integer" || type == "boolean"))
						return false;
					for (usize i = 0; i < noms.Size(); ++i)
						if (Min(noms[i]) == Min(nom))
							return false;
					noms.PushBack(nom);
					chemins.PushBack(chemin);
				}
				if (!EntetesParametres(d, p, chemin, noms, chemins, profondeur + 1u))
					return false;
			}
			return true;
		}
	} // namespace mcpdetail

	/**
	 * @brief UN serveur MCP : `cible` est une adresse « http(s)://... » (HTTP) ou une ligne de commande (stdio).
	 * @ingroup ConverseModule
	 */
	class NkMcpClient {
		public:
			NkString cible;
			NkString jeton;		  ///< facultatif : « Authorization: Bearer » (HTTP seulement) ; jamais journalisé
			NkString erreur;	  ///< la dernière raison d'échec, lisible
			NkString version;	  ///< la version parlée, une fois l'ère connue
			bool moderne = true;  ///< l'ère, une fois connue
			bool ereConnue = false;
			uint32 delaiMs = 30000u;

			/**
			 * @brief Dit si la cible est un serveur HTTP (sinon c'est une commande à lancer).
			 * @return true si la cible commence par « http:// » ou « https:// ».
			 */
			bool EstHttp() const {
				return cible.StartsWith("http://") || cible.StartsWith("https://");
			}

			/**
			 * @brief Liste les outils du serveur, toutes les pages (20 au plus).
			 * Un outil dont l'annotation « x-mcp-header » est invalide est écarté.
			 * @param out vidé, puis reçoit les outils.
			 * @return false si une requête échoue (erreur dit pourquoi).
			 */
			bool Outils(NkVector<NkMcpOutil> &out) {
				out.Clear();
				mEntetesOutils.Clear();
				NkString curseur;
				for (int32 page = 0; page < 20; ++page) {
					NkString params;
					if (!curseur.Empty()) {
						params = "\"cursor\":";
						NkJsonChaine(curseur, params);
					}
					NkJsonDoc d;
					if (!Requete("tools/list", params, NkString(), d))
						return false;
					const int32 res = d.Membre(d.Racine(), "result");
					const int32 liste = d.Membre(res, "tools");
					for (uint32 i = 0; i < d.Taille(liste); ++i) {
						const int32 t = d.Element(liste, i);
						NkMcpOutil o;
						o.nom = d.TexteDe(t, "name");
						o.description = d.TexteDe(t, "description");
						const int32 sc = d.Membre(t, "inputSchema");
						if (sc >= 0)
							d.Ecrire(sc, o.schema);
						NkVector<NkString> noms, chemins;
						if (o.nom.Empty() || !mcpdetail::EntetesParametres(d, sc, NkString(), noms, chemins))
							continue; // spécification : l'outil invalide est retiré de la liste
						for (usize j = 0; j < noms.Size(); ++j)
							mEntetesOutils.PushBack({o.nom, noms[j], chemins[j]});
						out.PushBack(o);
					}
					curseur = d.TexteDe(res, "nextCursor");
					if (curseur.Empty())
						break;
				}
				return true;
			}

			/**
			 * @brief Appelle un outil du serveur.
			 * @param nom le nom de l'outil.
			 * @param argumentsJson les arguments, un objet JSON (« {} » si vide).
			 * @param texte vidé, puis reçoit les morceaux de texte du résultat.
			 * @param erreurOutil reçoit true si l'outil a répondu « isError ».
			 * @return false si l'appel n'a pas abouti (arguments illisibles, requête échouée ; erreur dit pourquoi).
			 */
			bool Appeler(const NkString &nom, const NkString &argumentsJson, NkString &texte, bool &erreurOutil) {
				texte.Clear();
				erreurOutil = false;
				NkJsonDoc a;
				if (!a.Lire(argumentsJson.Empty() ? NkString("{}") : argumentsJson) || !a.EstObjet(a.Racine())) {
					erreur = "Les arguments de l'outil ne sont pas un objet JSON.";
					return false;
				}
				NkString params("\"name\":");
				NkJsonChaine(nom, params);
				params += ",\"arguments\":";
				a.Ecrire(a.Racine(), params);
				// les en-têtes « Mcp-Param-<Nom> » des paramètres annotés (HTTP)
				NkString extra;
				for (usize i = 0; i < mEntetesOutils.Size(); ++i) {
					if (mEntetesOutils[i].outil != nom)
						continue;
					const int32 v = a.Chemin(a.Racine(), mEntetesOutils[i].chemin.CStr());
					if (v < 0 || a.GenreDe(v) == NkJsonDoc::NUL)
						continue;
					NkString val = a.GenreDe(v) == NkJsonDoc::BOOLEEN ? NkString(a.Booleen(v) ? "true" : "false") : a.Texte(v);
					if (a.GenreDe(v) == NkJsonDoc::NOMBRE)
						val = a.N(v)->texte; // le lexème tel qu'écrit (« 42 »), pas un double reformaté
					extra += NkString("Mcp-Param-") + mEntetesOutils[i].entete + "\n" + mcpdetail::ValeurEntete(val) + "\n";
				}
				NkJsonDoc d;
				if (!Requete("tools/call", params, nom, d, extra))
					return false;
				const int32 res = d.Membre(d.Racine(), "result");
				if (d.TexteDe(res, "resultType", "complete") != "complete") {
					erreur = "Le serveur demande une information de plus (input_required) : pas encore pris en charge.";
					return false;
				}
				erreurOutil = d.Booleen(d.Membre(res, "isError"));
				const int32 contenu = d.Membre(res, "content");
				for (uint32 i = 0; i < d.Taille(contenu); ++i) {
					const int32 c = d.Element(contenu, i);
					if (d.TexteDe(c, "type") == "text") {
						if (!texte.Empty())
							texte.PushBack('\n');
						texte += d.TexteDe(c, "text");
					}
				}
				return true;
			}

			/**
			 * @brief Liste les ressources du serveur, toutes les pages (20 au plus).
			 * @param out vidé, puis reçoit les ressources.
			 * @return false si une requête échoue.
			 */
			bool Ressources(NkVector<NkMcpRessource> &out) {
				out.Clear();
				NkString curseur;
				for (int32 page = 0; page < 20; ++page) {
					NkString params;
					if (!curseur.Empty()) {
						params = "\"cursor\":";
						NkJsonChaine(curseur, params);
					}
					NkJsonDoc d;
					if (!Requete("resources/list", params, NkString(), d))
						return false;
					const int32 res = d.Membre(d.Racine(), "result");
					const int32 liste = d.Membre(res, "resources");
					for (uint32 i = 0; i < d.Taille(liste); ++i) {
						const int32 r = d.Element(liste, i);
						out.PushBack({d.TexteDe(r, "uri"), d.TexteDe(r, "name"), d.TexteDe(r, "mimeType")});
					}
					curseur = d.TexteDe(res, "nextCursor");
					if (curseur.Empty())
						break;
				}
				return true;
			}

			/**
			 * @brief Lit une ressource du serveur et met bout à bout ses textes.
			 * @param uri l'adresse de la ressource.
			 * @param texte vidé, puis reçoit le texte.
			 * @return false si la requête échoue.
			 */
			bool Lire(const NkString &uri, NkString &texte) {
				texte.Clear();
				NkString params("\"uri\":");
				NkJsonChaine(uri, params);
				NkJsonDoc d;
				if (!Requete("resources/read", params, uri, d))
					return false;
				const int32 liste = d.Chemin(d.Racine(), "result.contents");
				for (uint32 i = 0; i < d.Taille(liste); ++i)
					texte += d.TexteDe(d.Element(liste, i), "text");
				return true;
			}

		private:
			struct EnteteOutil {
					NkString outil, entete, chemin;
			};
			NkVector<EnteteOutil> mEntetesOutils;
			NkString mSession; ///< ancienne ère, HTTP : « Mcp-Session-Id »
			int64 mId = 0;

			/** @brief Le message JSON-RPC complet. `moderneMeta` : ajoute le _meta de l'ère moderne. */
			NkString Message(int64 id, const char *methode, const NkString &params, bool moderneMeta) const {
				NkString m("{\"jsonrpc\":\"2.0\",");
				if (id >= 0)
					m += NkString("\"id\":") + mcpdetail::Nombre(id) + ",";
				m += "\"method\":";
				NkJsonChaine(methode, m);
				const char *mut = env::GetEnvVar("NK_CONVERSE_MUTATION");
				const bool sansMeta = mut && NkString(mut) == "mcp-sans-meta"; // CONTRE-EPREUVE : le _meta oublié
				NkString p = params;
				if (moderneMeta && !sansMeta) {
					if (!p.Empty())
						p += ",";
					p += NkString("\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"") + mcpdetail::kModerne +
						 "\",\"io.modelcontextprotocol/clientInfo\":{\"name\":\"Nkentseu\",\"version\":\"1.0\"},"
						 "\"io.modelcontextprotocol/clientCapabilities\":{}}";
				}
				m += ",\"params\":{" + p + "}}";
				return m;
			}
			NkString Initialize(int64 id) const {
				return Message(id, "initialize",
							   NkString("\"protocolVersion\":\"") + mcpdetail::kAncienne +
								   "\",\"capabilities\":{},\"clientInfo\":{\"name\":\"Nkentseu\",\"version\":\"1.0\"}",
							   false);
			}

			// ── HTTP ──
			bool Poster(const NkString &corps, const char *methode, const NkString &nom, const NkString &extra, bool moderneEntetes,
						NkResultatHttpIA &res) {
				NkRequeteHttpIA rq;
				rq.post = true;
				rq.url = cible;
				rq.delaiMs = delaiMs;
				rq.corps = corps;
				rq.entetes.PushBack({NkString("Accept"), NkString("application/json, text/event-stream")});
				rq.entetes.PushBack({NkString("MCP-Protocol-Version"), NkString(moderneEntetes ? mcpdetail::kModerne : mcpdetail::kAncienne)});
				if (moderneEntetes) {
					rq.entetes.PushBack({NkString("Mcp-Method"), NkString(methode)});
					if (!nom.Empty())
						rq.entetes.PushBack({NkString("Mcp-Name"), mcpdetail::ValeurEntete(nom)});
					// extra : « nom\nvaleur\n » répétés
					usize p = 0;
					while (p < extra.Length()) {
						const usize a = extra.Find('\n', p);
						const usize b = a == NkString::npos ? NkString::npos : extra.Find('\n', a + 1);
						if (b == NkString::npos)
							break;
						rq.entetes.PushBack({extra.SubStr(p, a - p), extra.SubStr(a + 1, b - a - 1)});
						p = b + 1;
					}
				} else if (!mSession.Empty()) {
					rq.entetes.PushBack({NkString("Mcp-Session-Id"), mSession});
				}
				if (!jeton.Empty())
					rq.entetes.PushBack({NkString("Authorization"), NkString("Bearer ") + jeton});
				const bool ok = NkHttpIA(rq, res);
				for (usize i = 0; i < rq.entetes.Size(); ++i)
					if (rq.entetes[i].cle == "Authorization")
						rq.entetes[i].valeur.Clear();
				if (!ok)
					erreur = NkString("Le serveur MCP ne répond pas : ") + res.erreur;
				return ok;
			}
			bool InitialiserHttp() {
				NkResultatHttpIA res;
				const int64 id = ++mId;
				mSession.Clear();
				if (!Poster(Initialize(id), "initialize", NkString(), NkString(), false, res))
					return false;
				NkJsonDoc d;
				if (res.statut != 200u || !mcpdetail::LireReponse(res.corps, id, d) || d.Membre(d.Racine(), "result") < 0) {
					erreur = NkString("Le serveur MCP refuse « initialize » (statut ") + mcpdetail::Nombre(res.statut) + ").";
					return false;
				}
				version = d.TexteDe(d.Membre(d.Racine(), "result"), "protocolVersion", mcpdetail::kAncienne);
				for (usize i = 0; i < res.entetesReponse.Size(); ++i)
					if (mcpdetail::Min(res.entetesReponse[i].cle) == "mcp-session-id")
						mSession = res.entetesReponse[i].valeur;
				NkResultatHttpIA r2;
				(void)Poster(Message(-1, "notifications/initialized", NkString(), false), "notifications/initialized", NkString(), NkString(),
							 false, r2);
				return true;
			}
			bool RequeteHttp(const char *methode, const NkString &params, const NkString &nom, NkJsonDoc &d, const NkString &extra) {
				if (!ereConnue || moderne) {
					const int64 id = ++mId;
					NkResultatHttpIA res;
					if (!Poster(Message(id, methode, params, true), methode, nom, extra, true, res))
						return false;
					const bool lu = mcpdetail::LireReponse(res.corps, id, d);
					if (res.statut == 200u && lu) {
						ereConnue = moderne = true;
						version = mcpdetail::kModerne;
						return Conclure(d);
					}
					if (lu && mcpdetail::ErreurModerne(d)) {
						ereConnue = moderne = true; // serveur moderne : on ne retombe pas, on dit pourquoi
						return Conclure(d);
					}
					if (ereConnue || res.statut < 400u || res.statut >= 500u) {
						erreur = NkString("Réponse MCP inattendue (statut ") + mcpdetail::Nombre(res.statut) + ").";
						return false;
					}
					// 4xx sans erreur moderne : serveur de l'ancienne ère
					ereConnue = true;
					moderne = false;
					if (!InitialiserHttp())
						return false;
				}
				if (mSession.Empty() && version.Empty() && !InitialiserHttp())
					return false;
				const int64 id = ++mId;
				NkResultatHttpIA res;
				if (!Poster(Message(id, methode, params, false), methode, nom, extra, false, res))
					return false;
				if (!mcpdetail::LireReponse(res.corps, id, d)) {
					erreur = NkString("Réponse MCP illisible (statut ") + mcpdetail::Nombre(res.statut) + ").";
					return false;
				}
				return Conclure(d);
			}

			// ── stdio : un processus par échange, les messages par lignes ──
			bool Lancer(const NkString &lignes, NkString &sortie) {
				NkLanceurEntree f = NkConverseLanceurApp();
				if (!f) {
					erreur = "Cette application ne sait pas lancer un serveur MCP local (aucun lanceur posé).";
					return false;
				}
				int32 code = 0;
				if (!f(cible, lignes.CStr(), lignes.Length(), sortie, code)) {
					erreur = "Le serveur MCP local n'a pas pu être lancé.";
					return false;
				}
				return true;
			}
			/** @brief La ligne de `sortie` qui porte la réponse `id`. */
			static bool Ligne(const NkString &sortie, int64 id, NkJsonDoc &d) {
				usize p = 0;
				while (p < sortie.Length()) {
					usize fin = sortie.Find('\n', p);
					if (fin == NkString::npos)
						fin = sortie.Length();
					const NkString l = sortie.SubStr(p, fin - p);
					NkJsonDoc e;
					if (l.StartsWith("{") && e.Lire(l) && e.Nombre(e.Membre(e.Racine(), "id"), -1.0) == static_cast<double>(id))
						return d.Lire(l);
					p = fin + 1;
				}
				return false;
			}
			bool RequeteStdio(const char *methode, const NkString &params, NkJsonDoc &d) {
				if (!ereConnue || moderne) {
					const int64 idD = ++mId, id = ++mId;
					const NkString lignes = Message(idD, "server/discover", NkString(), true) + "\n" + Message(id, methode, params, true) + "\n";
					NkString sortie;
					if (!Lancer(lignes, sortie))
						return false;
					NkJsonDoc dd;
					const bool vu = Ligne(sortie, idD, dd);
					if (vu && (dd.Membre(dd.Racine(), "result") >= 0 || mcpdetail::ErreurModerne(dd))) {
						ereConnue = moderne = true;
						version = mcpdetail::kModerne;
						if (!Ligne(sortie, id, d)) {
							erreur = "Le serveur MCP n'a pas répondu à la requête.";
							return false;
						}
						return Conclure(d);
					}
					ereConnue = true;
					moderne = false; // toute autre réponse (ou aucune) : l'ancienne ère
				}
				const int64 idI = ++mId, id = ++mId;
				const NkString lignes = Initialize(idI) + "\n" + Message(-1, "notifications/initialized", NkString(), false) + "\n" +
										Message(id, methode, params, false) + "\n";
				NkString sortie;
				if (!Lancer(lignes, sortie))
					return false;
				NkJsonDoc di;
				if (!Ligne(sortie, idI, di) || di.Membre(di.Racine(), "result") < 0) {
					erreur = "Le serveur MCP local ne répond ni à « server/discover » ni à « initialize ».";
					return false;
				}
				version = di.TexteDe(di.Membre(di.Racine(), "result"), "protocolVersion", mcpdetail::kAncienne);
				if (!Ligne(sortie, id, d)) {
					erreur = "Le serveur MCP n'a pas répondu à la requête.";
					return false;
				}
				return Conclure(d);
			}

			bool Requete(const char *methode, const NkString &params, const NkString &nom, NkJsonDoc &d, const NkString &extra = NkString()) {
				erreur.Clear();
				return EstHttp() ? RequeteHttp(methode, params, nom, d, extra) : RequeteStdio(methode, params, d);
			}
			/** @brief Une réponse lue : un résultat (vrai) ou une erreur JSON-RPC (faux, nommée). */
			bool Conclure(const NkJsonDoc &d) {
				const int32 e = d.Membre(d.Racine(), "error");
				if (e >= 0) {
					erreur = NkString("Erreur MCP ") + mcpdetail::Nombre(static_cast<int64>(d.Nombre(d.Membre(e, "code"), 0.0))) + " : " +
							 d.TexteDe(e, "message");
					return false;
				}
				if (d.Membre(d.Racine(), "result") < 0) {
					erreur = "Réponse MCP sans résultat.";
					return false;
				}
				return true;
			}
	};

	/**
	 * @brief Branche un serveur MCP et liste ses outils (service mcpEssayer du kit).
	 * @param cible l'adresse HTTP ou la commande du serveur.
	 * @param jeton le jeton d'accès, ou vide.
	 * @param rapport reçoit « n outils : a, b, c (MCP version) », 8 noms au plus ; jamais le jeton.
	 * @param pourquoi en cas d'échec, la raison.
	 * @return true si la liste des outils a été lue.
	 */
	inline bool NkMcpEssayer(const NkString &cible, const NkString &jeton, NkString &rapport, NkString &pourquoi) {
		NkMcpClient c;
		c.cible = cible;
		c.jeton = jeton;
		NkVector<NkMcpOutil> o;
		if (!c.Outils(o)) {
			pourquoi = c.erreur;
			return false;
		}
		rapport = mcpdetail::Nombre(static_cast<int64>(o.Size())) + (o.Size() > 1u ? " outils" : " outil");
		for (usize i = 0; i < o.Size() && i < 8u; ++i)
			rapport += (i == 0 ? NkString(" : ") : NkString(", ")) + o[i].nom;
		rapport += NkString(" (MCP ") + c.version + ")";
		return true;
	}

} // namespace nkentseu::converse
